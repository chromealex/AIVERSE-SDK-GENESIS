"""Prepare the spacecraft and track list for the lunar flight.

Sources (all public, downloaded by URL and pinned by SHA-256):

* LROC "Anthropogenic Objects" shapefile (LROC RDR, Mean Earth frame): every
  lander, rover, surface experiment and impact site LROC has located, with
  latitude, longitude and radius.
* LROC Apollo 11, 12 and 14 spatio-temporal shapefiles (Gonzales et al.,
  LPSC 2019, #3089): the mapped walking paths of both astronauts on every EVA.
* Haase et al. (2019), Earth and Space Science 6, doi:10.1029/2018EA000408,
  tables 5-13: the measured LRV parking position at each Apollo 17 station.

Tracks carry a "source" field:

* "mapped": astronaut paths traced by LROC on the NAC orthophotos.
* "stations": measured stops joined in visiting order by straight segments.
  The drive between two stops is not mapped.
* "schematic": only the start (the lander) and the end (the rover's final
  position) are measured; the route between them is an illustration.

Output: docs/lunar/sites.json.
"""
# GPU-TWIN: exempt — optional offline data preparation.
import argparse
import hashlib
import io
import json
import math
import urllib.request
import zipfile
from pathlib import Path

import shapefile  # pyshp

PDS = "https://pds.lroc.im-ldi.com/data/LRO-L-LROC-5-RDR-V1.0/LROLRC_2001/EXTRAS/SHAPEFILE/"
SOURCES = {
    "objects": (PDS + "ANTHROPOGENIC_OBJECTS/ANTHROPOGENIC_OBJECTS_180.ZIP",
                "f0145e0b8871053f3358c599d356a5af05db70e4da2fe8c91264e84b98e4408b"),
    "apollo11": (PDS + "APOLLO_11/APOLLO_11.ZIP",
                 "b1f63da2a1764cb17d99c73206f3448a7cb8d36d70323563a80c200ec852f767"),
    "apollo12": (PDS + "APOLLO_12/APOLLO_12.ZIP",
                 "f37d068ccc628226bff6068a48555722de659bedfc64b3fb994039a61f727591"),
    "apollo14": (PDS + "APOLLO_14/APOLLO_14.ZIP",
                 "08d30bc5abdfc4c53f0b51fcaf41b1cd1ed3a1895002a235cf5ca6b5e0bcda8d"),
}
RADIUS = 1737400.0

# Object kinds the flight models. Anything else (impact craters, booster and
# retro-rocket impacts, crashed landers) is listed but not drawn.
KINDS = {
    "LM": "lm", "LRV": "lrv", "ALSEP": "alsep", "PSE": "pse", "LRRR": "lrrr", "SEP": "sep",
    "Lunokhod1": "lunokhod", "Lunokhod2": "lunokhod",
    "Surveyor1": "surveyor", "Surveyor3": "surveyor", "Surveyor5": "surveyor",
    "Surveyor6": "surveyor", "Surveyor7": "surveyor",
    "Luna16": "luna_return", "Luna20": "luna_return", "Luna23": "luna_return", "Luna24": "luna_return",
    "Luna17": "luna_rover", "Luna21": "luna_rover",
    "ChangE3": "change_lander", "ChangE4": "change_lander",
    "ChangE5": "change_return", "ChangE6": "change_return",
    "Yutu1": "yutu", "Vikram2": "vikram", "SLIM": "slim",
    "IM1": "nova_c", "IM2": "nova_c", "BlueGhost1": "blue_ghost",
}
# Final attitude, where LROC and the mission teams reported a lander on its side.
TILT = {"IM1": 30.0, "IM2": 90.0, "SLIM": 90.0, "Luna23": 90.0}
# Groups that share one navigation site, keyed by the object that anchors it.
# Rovers that ended kilometres from their lander get a site of their own;
# both sites draw every object and track of the mission.
SITE = {"Yutu1": "ChangE3", "Surveyor3": "A12_LM", "Lunokhod1": "Lunokhod1", "Lunokhod2": "Lunokhod2"}

# Haase et al. (2019), tables 5-13: LRV at each Apollo 17 station (lon, lat).
A17_STATIONS = {
    1: (30.78653, 20.15690), 2: (30.53033, 20.09916), 3: (30.56556, 20.17402),
    4: (30.62427, 20.21532), 5: (30.72611, 20.18572), 6: (30.79997, 20.28993),
    7: (30.81714, 20.29104), 8: (30.87753, 20.27663), 9: (30.83264, 20.23141),
}
A17_EVAS = [["LM", "ALSEP", 1, "SEP", "LM"], ["LM", 2, 3, 4, 5, "LM"], ["LM", 6, 7, 8, 9, "LM"]]


def fetch(name, cache):
    url, digest = SOURCES[name]
    path = cache / Path(url).name if cache else None
    raw = path.read_bytes() if path and path.exists() else urllib.request.urlopen(url).read()
    if hashlib.sha256(raw).hexdigest() != digest:
        raise SystemExit(f"{name}: checksum mismatch")
    if path and not path.exists():
        path.write_bytes(raw)
    return zipfile.ZipFile(io.BytesIO(raw))


def reader(archive, stem):
    files = {Path(n).name.upper(): n for n in archive.namelist()}
    open_ = lambda ext: io.BytesIO(archive.read(files[stem + ext]))
    return shapefile.Reader(shp=open_(".SHP"), shx=open_(".SHX"), dbf=open_(".DBF")), \
        archive.read(files[stem + ".PRJ"]).decode()


def parallel(prj):
    # Equirectangular, central meridian 180, standard parallel per mission.
    key = 'PARAMETER["Standard_Parallel_1",'
    return float(prj[prj.index(key) + len(key):].split("]")[0])


def mapped(archive, mission):
    tracks = []
    for stem in sorted(Path(n).name.upper()[:-4] for n in archive.namelist()
                       if n.upper().endswith("_PATHS.SHP")):
        shp, prj = reader(archive, stem)
        assert 'PARAMETER["Central_Meridian",180.0]' in prj
        k = RADIUS * math.cos(math.radians(parallel(prj)))
        eva, who = stem.split("-")[1].split("_")[:2]
        for shape in shp.shapes():
            points = []
            for x, y in shape.points:
                lon = 180 + math.degrees(x / k)
                points.append([round(math.degrees(y / RADIUS), 7), round(lon - 360 if lon > 180 else lon, 7)])
            if len(points) > 1:
                tracks.append({"mission": mission, "kind": "boots", "source": "mapped",
                               "eva": int(eva), "crew": who, "points": points})
    return tracks


def schematic(a, b, seed, wiggle=.18):
    # Gentle meander between two measured points; a route illustration only.
    (la, oa), (lb, ob) = a, b
    n = 48
    out = []
    for i in range(n + 1):
        t = i / n
        s = math.sin(math.pi * t)
        side = wiggle * s * (math.sin(2.3 * math.pi * t + seed) + .45 * math.sin(5.1 * math.pi * t + 2 * seed))
        lat = la + (lb - la) * t - (ob - oa) * side * math.cos(math.radians(la))
        lon = oa + (ob - oa) * t + (lb - la) * side / math.cos(math.radians(la))
        out.append([round(lat, 7), round(lon, 7)])
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, help="Folder for the downloaded ZIP files")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.cache:
        args.cache.mkdir(parents=True, exist_ok=True)

    shp, _ = reader(fetch("objects", args.cache), "ANTHROPOGENIC_OBJECTS_180")
    names = [f[0] for f in shp.fields[1:]]
    objects = []
    for rec in shp.records():
        r = dict(zip(names, rec))
        short = r["OBJECT_ID"]
        kind = KINDS.get(short) or KINDS.get(short.split("_")[-1] if short.startswith("A1") else "", "")
        objects.append({
            "id": short, "name": r["SHORT_NAME"], "vehicle": r["VEHCL_NAME"], "mission": r["MISSION"],
            "object": r["OBJECT"], "kind": kind or "impact",
            "lat": round(r["LATITUDE"], 7), "lon": round(r["LONGITUDE"], 7),
            "radius": round(r["RADIUS"], 3), "uncertainty": r["UNCERTAIN"],
            "date": r["DATE"].isoformat() if r["DATE"] else None,
            "tilt": TILT.get(short, 0.0),
        })
    by_id = {o["id"]: o for o in objects}

    tracks = []
    for n in (11, 12, 14):
        tracks += mapped(fetch(f"apollo{n}", args.cache), f"Apollo {n}")
    for eva, stops in enumerate(A17_EVAS, 1):
        points = []
        for s in stops:
            if isinstance(s, int):
                lon, lat = A17_STATIONS[s]
            else:
                o = by_id["A17_" + s]
                lat, lon = o["lat"], o["lon"]
            points.append([lat, lon])
        tracks.append({"mission": "Apollo 17", "kind": "lrv", "source": "stations", "eva": eva,
                       "stations": [str(s) for s in stops], "points": points})
    for lander, rover, seed in (("Luna17", "Lunokhod1", 1.0), ("Luna21", "Lunokhod2", 2.0),
                                ("ChangE3", "Yutu1", 3.0)):
        a, b = by_id[lander], by_id[rover]
        tracks.append({"mission": a["mission"], "kind": "yutu" if rover == "Yutu1" else "lunokhod",
                       "source": "schematic", "points": schematic((a["lat"], a["lon"]), (b["lat"], b["lon"]), seed)})

    # One navigation site per landing: every modelled object joins the lander
    # (or LM) of its mission, or an explicit neighbour.
    sites = {}
    for o in objects:
        if o["kind"] in ("", "impact"):
            continue
        anchor = SITE.get(o["id"])
        if not anchor:
            anchor = next((p["id"] for p in objects if p["mission"] == o["mission"] and
                           p["kind"] in ("lm", "luna_rover", "luna_return", "change_lander", "change_return",
                                         "surveyor", "vikram", "slim", "nova_c", "blue_ghost")), o["id"])
        a = by_id[anchor]
        site = sites.setdefault(anchor, {"id": anchor, "name": a["mission"], "lat": a["lat"], "lon": a["lon"],
                                         "objects": []})
        site["objects"].append(o["id"])
    for s in sites.values():
        s["missions"] = sorted({by_id[i]["mission"] for i in s["objects"]})
        a = by_id[s["id"]]
        if a["kind"] == "lunokhod":
            s["name"] = f'{a["vehicle"]} ({a["mission"]})'
        else:
            s["name"] = " / ".join(s["missions"] + [by_id[i]["vehicle"] for i in s["objects"] if by_id[i]["kind"] == "yutu"])

    doc = {
        "frame": "Mean Earth/Polar Axis; latitude and longitude in degrees, east positive; radius in metres.",
        "sources": {k: v[0] for k, v in SOURCES.items()} | {
            "apollo17Stations": "Haase et al. 2019, Earth and Space Science, doi:10.1029/2018EA000408, tables 5-13"},
        "sites": sorted(sites.values(), key=lambda s: s["lon"]),
        "objects": objects,
        "tracks": tracks,
    }
    text = json.dumps(doc, ensure_ascii=False, separators=(",", ":"))
    args.out.write_text(text + "\n")
    print("Sites", len(sites), "objects", len(objects), "tracks", len(tracks),
          "points", sum(len(t["points"]) for t in tracks), hashlib.sha256(text.encode()).hexdigest()[:16])


if __name__ == "__main__":
    main()
