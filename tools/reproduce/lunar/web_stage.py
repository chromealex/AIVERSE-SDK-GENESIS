"""Package the single-threaded AIVERSE player for an ordinary static host."""
import argparse
import base64
import gzip
import hashlib
import json
import math
import struct
import os
from pathlib import Path
import re
import runpy
import shutil
import tempfile
from web_craft import export_craft
from web_apollo import exhibit
from web_suit import suit

HERE = Path(__file__).resolve().parent
SDK = HERE.parents[2]
ENGINE = Path(os.environ["AIVERSE_ROOT"])
split_data = runpy.run_path(str(ENGINE / "tools/web/stage_static.py"))["split_data"]


def inspect(data):
    if re.search(rb"/(?:Users|Volumes|private|home|tmp|var|Library)/", data, re.I):
        raise SystemExit("Local path in a build artifact, fix compiler path maps first")


def asset(output, payload, suffix):
    digest = hashlib.sha256(payload)
    name = digest.hexdigest() + suffix
    (output / name).write_bytes(payload)
    return dict(path=name, integrity="sha256-" + base64.b64encode(digest.digest()).decode())


def route_pack(tracks):
    """Little-endian section count, then kind | flags << 8, source and point
    count, then latitude and longitude in units of 1e-7 degree."""
    kinds = {"boots": 1, "lrv": 2, "lunokhod": 3, "yutu": 4, "pragyan": 5}
    sources = {"mapped": 1, "stations": 2, "reconstructed": 3, "navigation": 4, "chart": 5}
    blob = bytearray(struct.pack("<I", len(tracks)))
    # Representative reconstructed prints, not measured print positions: metres
    # along the first vehicle section of a mission, metres to the right, range.
    # The boot index refers to the order of the mapped walks in sites.json.
    walk = 259, ("boots", .31, .084, .79)
    stops = {"Apollo 17": ("lrv", 95., .915, 3.8), "Luna 17": ("lunokhod", 4., .8, 3.5),
             "Chang'e 3": ("yutu", 4.65, .62, 2.4)}
    targets = {}
    counts = dict.fromkeys(sources, 0)
    for index, row in enumerate(tracks):
        kind, source, points = row["kind"], row["source"], row["points"]
        if kind not in kinds or source not in sources or not 2 <= len(points) <= 65535:
            raise ValueError(f"Invalid track section {index}")
        counts[source] += 1
        flags = bool(row.get("leaves")) | bool(row.get("parks")) << 1
        blob.extend(struct.pack("<III", kinds[kind] | flags << 8, sources[source], len(points)))
        for lat, lon in points:
            if not (-90 <= lat <= 90 and -180 <= lon <= 180):
                raise ValueError(f"Invalid lunar coordinates in track {index}")
            blob.extend(struct.pack("<ii", round(lat*1e7), round(lon*1e7)))
        stop = walk[1] if index == walk[0] else stops.pop(row["mission"], None) if kind != "boots" else None
        if not stop:
            continue
        expected, along, right, distance = stop
        if kind != expected:
            raise ValueError(f"Track bookmark no longer matches section {index}")
        radius = 1737400.
        for (lat, lon), (end_lat, end_lon) in zip(points, points[1:]):
            cos_lat = math.cos(math.radians(lat))
            x = math.radians(end_lon - lon)*cos_lat*radius
            z = math.radians(lat - end_lat)*radius
            length = math.hypot(x, z)
            if length >= along:
                break
            along -= length
        else:
            raise ValueError(f"Track bookmark outside section {index}")
        dx, dz = x/length, z/length
        lat -= math.degrees((dz*along + dx*right)/radius)
        lon += math.degrees((dx*along - dz*right)/(radius*cos_lat))
        targets[kind] = dict(lat=lat, lon=lon, yaw=math.atan2(-dx, -dz)-(.25 if kind == "boots" else 0),
                             tilt=.55 if kind == "boots" else 0, distance=distance,
                             mission=row["mission"], source=source, section=index)
    if set(targets) != {"boots", "lrv", "lunokhod", "yutu"}:
        raise ValueError("Missing lunar track bookmarks")
    return bytes(blob), targets, counts


def check_build(build, assets):
    # A Makefiles /fast build can miss the first update to a new header.
    # Inspect the current local include graph, even if a stale .d file lacks
    # the edge. Never carry the previous Web.cpp object into a staged site.
    pending = [HERE / "Web.cpp"]
    seen = set()
    while pending:
        source = pending.pop()
        if source in seen:
            continue
        seen.add(source)
        for name in re.findall(r'^\s*#\s*include\s*"([^"]+)"', source.read_text(), re.M):
            dependency = (source.parent / name).resolve()
            if dependency.parent == HERE and dependency.is_file():
                pending.append(dependency)
    newest = max(seen, key=lambda source: source.stat().st_mtime_ns)
    obj = build / "CMakeFiles/genesis_lunar_web.dir/Web.cpp.o"
    if not obj.is_file() or obj.stat().st_mtime_ns < newest.stat().st_mtime_ns:
        raise SystemExit(f"Rebuild genesis_lunar_web with dependencies before staging ({newest.name})")
    if (build / "lunar.wasm").stat().st_mtime_ns < obj.stat().st_mtime_ns:
        raise SystemExit("Relink genesis_lunar_web before staging")
    if (assets / "globe.glb").read_bytes() not in (build / "lunar.data").read_bytes():
        raise SystemExit("Rebuild genesis_lunar_web with the current globe preview")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("dest", type=Path)
    parser.add_argument("--assets", type=Path)
    args = parser.parse_args()
    root = args.assets or args.build.parent / "lunar-web-assets"
    check_build(args.build, root)
    output = args.dest
    output.mkdir(parents=True, exist_ok=True)
    js, wasm, data = (args.build / ("lunar." + ext) for ext in ("js", "wasm", "data"))
    for source in (js, wasm, data):
        # Emscripten creates its standard virtual user directory on startup.
        content = source.read_bytes()
        if source == js:
            content = content.replace(b"/home" + b"/web_user", b"virtual-home")
        inspect(content)
    # The engine's multi-threaded shell requests isolation and reloads the
    # page. Keep its pack layout and Emscripten hooks for this single thread.
    manifest = split_data(data, output, 8 << 20)
    for part in manifest["parts"]:
        chunk = output / part["path"]
        compressed = gzip.compress(chunk.read_bytes(), compresslevel=9, mtime=0)
        if len(compressed) < part["length"]:
            part.update(asset(output, compressed, ".pack"))
            part["gzip"] = True
            chunk.unlink()
    manifest["script"] = asset(output, js.read_bytes(), ".js")
    manifest["wasm"] = asset(output, gzip.compress(wasm.read_bytes(), compresslevel=9, mtime=0), ".pack")
    manifest["wasm"]["gzip"] = True
    # Orbit details are separately cacheable. Do not feed them into the
    # startup archive or request them before the first interactive frame.
    manifest["orbit"] = []
    for y in range(4):
        for x in range(8):
            payload = (root / "orbit" / f"{x}_{y}.jpg").read_bytes()
            inspect(payload)
            if not payload.startswith(b"\xff\xd8") or not payload.endswith(b"\xff\xd9"):
                raise SystemExit(f"Invalid orbital tile {x},{y}")
            item = asset(output, payload, ".jpg")
            item.update(length=len(payload))
            color = (root / "orbit" / f"color_{x}_{y}.jpg").read_bytes()
            inspect(color)
            if not color.startswith(b"\xff\xd8") or not color.endswith(b"\xff\xd9"):
                raise SystemExit(f"Invalid orbital colour tile {x},{y}")
            item["color"] = dict(asset(output, color, ".jpg"), length=len(color))
            manifest["orbit"].append(item)
    print("Orbit bytes", sum(item["length"] + item["color"]["length"] for item in manifest["orbit"]))
    catalog = SDK / "docs/lunar"
    survey = json.loads((catalog / "sites.json").read_text())
    routes, manifest["tracks"], manifest["trackCounts"] = route_pack(survey["tracks"])
    manifest["craters"] = {}
    for row in (HERE/"craters.tsv").read_text().splitlines():
        lat,lon,diameter,name = row.split("\t")
        if name in ("Tycho","Copernicus","Little West","Titov"):
            manifest["craters"][name] = dict(lat=float(lat),lon=(float(lon)+180)%360-180,
                yaw=.08,tilt=0,distance=70000 if name=="Titov" else round(float(diameter)*1480),mission=name)
    inspect(routes)
    packed_routes = gzip.compress(routes, compresslevel=9, mtime=0)
    route_file = asset(output, packed_routes, ".pack")
    route_file.update(name="tracks.bin", gzip=True, length=len(routes))
    manifest["surface"] = [route_file]
    for name in ("atlas.bin", "landing.glb", "landing.bin", "craters.tsv"):
        payload = ((HERE if name == "craters.tsv" else root)/name).read_bytes()
        inspect(payload)
        item = asset(output, gzip.compress(payload, compresslevel=9, mtime=0), ".pack")
        item.update(name=name, gzip=True, length=len(payload))
        manifest["surface"].append(item)
    print("Surface bytes",sum((output / a["path"]).stat().st_size for a in manifest["surface"]))
    # Keep optional meshes out of the landing pack. One file per family.
    manifest["hardware"] = {}
    for obj in survey["objects"]:
        if obj["id"] == "A11_LM":
            obj["kind"] = "lm11"
    extra = json.loads((catalog / "extra-sites.json").read_text())
    kinds = {o["kind"] for o in survey["objects"]} | {o["kind"] for o in extra if "kind" in o}
    with tempfile.TemporaryDirectory(dir=args.build) as tmp:
        export_craft(Path(tmp))
        for kind in sorted(kinds | {"suit","lro"}):
            if kind == "lro":
                payload = (HERE / "orbiter.glb").read_bytes()
            elif kind == "suit":
                payload = suit()
            elif kind in ("lm", "lm11"):
                payload = exhibit((root / "craft/lm.glb").read_bytes(), kind == "lm11")
            else:
                payload = (Path(tmp) / (kind+".glb")).read_bytes()
            inspect(payload)
            if payload[:4] != b"glTF" or struct.unpack_from("<I", payload, 8)[0] != len(payload):
                raise SystemExit("Invalid spacecraft mesh "+kind)
            item = asset(output, gzip.compress(payload, compresslevel=9, mtime=0), ".pack")
            item.update(gzip=True, length=len(payload))
            manifest["hardware"][kind] = item
    html = (HERE / "web/index.html").read_text().replace(
        "__LUNAR_ASSETS__", json.dumps(manifest, separators=(",", ":")))
    html = html.replace("__HELMET__", (HERE / "web/helmet.js").read_text())
    html = html.replace("__STRATA_WORKER__", (HERE / "web/strata.js").read_text())
    objects = survey["objects"]
    objects += extra
    objects.sort(key=lambda o: o["id"] != "A11_LM")
    from web_cards import card
    sites = [[o["id"], o["name"], o["lat"], o["lon"], int(o.get("approx", False)), o.get("kind", ""), o.get("uncertainty", 0), None, *card(o), o.get("tilt", 0)] for o in objects]
    packed = json.dumps(sites, separators=(",", ":"), allow_nan=False).replace("<", r"\u003c")
    markers = (HERE / "web/markers.js").read_text().replace("__LUNAR_MARKERS__", packed)
    html = html.replace("__MARKER_LAYER__", markers)
    (output / "index.html").write_text(html)
    (output / ".nojekyll").touch()
    for source, name in [(SDK / "NOTICE", "NOTICE.txt"), (SDK / "LICENSE", "LICENSE.txt"),
                         *((SDK / n, n) for n in ("LICENSE-NONCOMMERCIAL.txt", "LICENSE-CC-BY-NC.txt", "LICENSE-CC-BY.txt", "LICENSE-APACHE.txt")),
                         (ENGINE / "LICENSE", "AIVERSE.txt"),
                         (args.build / "THIRD_PARTY_NOTICES.txt", "THIRD_PARTY_NOTICES.txt")]:
        inspect(source.read_bytes())
        shutil.copyfile(source, output / name)
    print("Startup bytes", len(html.encode()) + sum((output / a["path"]).stat().st_size
          for a in [manifest["script"], manifest["wasm"], *manifest["parts"]]))


if __name__ == "__main__":
    main()
