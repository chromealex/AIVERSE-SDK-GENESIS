#!/usr/bin/env python3
"""Paths of the Mars rovers and of Ingenuity for the site: NASA files -> examples/craft/mars/tracks.json.

    python3 tools/craft/mars_tracks.py <folder with the NASA files> [--stats out.json]

Files (where each comes from: docs/craft-mars.md): M20_traverse.json, MSL_traverse.json, m20_heli_flight_path.json, M20_SAMPLE_v3.json,
MERA_traverse.csv, MERB_traverse_5130.csv, sojourner/rveindex.tab. Only the standard library is needed.

A route: origin `lat`, `lon` (degrees, east), `pts` = differences of latitude and longitude in 1e-7 degree, `made` = pairs of point numbers
between which the path is a reconstruction, `end` = where and how the machine stands. Nothing here is guessed silently: a hole between
two measured drives is joined by a straight line and listed in `made`.
"""
import argparse
import csv
import json
import math
import random
from pathlib import Path

R = 3396190.0  # the sphere of NASA's Mars maps
M = R * math.pi / 180  # metres in a degree
HOLE = 1.5  # metres: a longer jump between two drives is a reconstructed stretch
TOLERANCE = 0.05
LAND = {"perseverance": (18.44462715, 77.45088572), "curiosity": (-4.589467, 137.441633), "spirit": (-14.5692, 175.4729),
        "opportunity": (-1.9462, 354.4734), "sojourner": (19.13, 326.78), "zhurong": (25.066, 109.925)}
# gauge: between the middles of the two ruts; wheel: width of one; depth of the rut; cleat: distance between the prints; metres
WHEELS = {"perseverance": (2.35, .27, .022, .035), "curiosity": (2.35, .40, .025, .065), "spirit": (1.06, .16, .015, .030),
          "opportunity": (1.06, .16, .018, .030), "sojourner": (.42, .08, .008, .015), "zhurong": (1.35, .20, .018, .045)}


def geojson(path):
    """Lines of a GeoJSON file in the order of driving: [(properties, [(lat, lon), ...])]."""
    lines = []
    for f in json.loads(path.read_text())["features"]:
        g = f["geometry"]
        if not g:
            continue
        parts = {"LineString": [g["coordinates"]], "MultiLineString": g["coordinates"]}.get(g["type"], [])
        lines += [(f.get("properties") or {}, [(c[1], c[0] % 360) for c in p]) for p in parts if len(p) > 1]
    if lines and all("sol" in p for p, _ in lines):
        lines.sort(key=lambda q: float(q[0]["sol"]))  # stable: drives of one sol keep the order of the file
    return lines


def table(path):
    """Rows of a PDS table with its header line; names in lower case."""
    rows = list(csv.reader(path.read_text(errors="replace").splitlines()))
    head = [h.strip().strip('"').lower() for h in rows[0]]
    return [dict(zip(head, (c.strip().strip('"') for c in r))) for r in rows[1:] if len(r) >= len(head)]


def pick(row, *names):
    for n in names:
        if n in row:
            return float(row[n])
    raise SystemExit(f"none of {names} in the columns {list(row)}")


def gap(a, b):
    return math.hypot((b[0] - a[0]) * M, (b[1] - a[1]) * M * math.cos(math.radians(a[0])))


def join(lines):
    """One unbroken path: points and the reconstructed joints."""
    pts, made = [], []
    for line in lines:
        for i, p in enumerate(line):
            d = gap(pts[-1], p) if pts else 9e9
            if d < .01:
                continue
            if i == 0 and pts and d > HOLE:
                made.append((len(pts) - 1, len(pts)))
            pts.append(p)
    return pts, made


def simplify(pts, made):
    keep = {0, len(pts) - 1} | {i for m in made for i in m}
    c = math.cos(math.radians(pts[0][0]))
    xy = [((p[1] - pts[0][1]) * M * c, (p[0] - pts[0][0]) * M) for p in pts]
    fixed = sorted(keep)
    stack = list(zip(fixed, fixed[1:]))
    while stack:
        a, b = stack.pop()
        (ax, ay), (bx, by) = xy[a], xy[b]
        vx, vy = bx - ax, by - ay
        l2, far, at = vx * vx + vy * vy or 1e-12, TOLERANCE, None
        for i in range(a + 1, b):
            px, py = xy[i][0] - ax, xy[i][1] - ay
            t = min(1, max(0, (px * vx + py * vy) / l2))
            d = math.hypot(px - vx * t, py - vy * t)
            if d > far:
                far, at = d, i
        if at:
            keep.add(at)
            stack += [(a, at), (at, b)]
    order = sorted(keep)
    new = {o: n for n, o in enumerate(order)}
    return [pts[i] for i in order], [(new[a], new[b]) for a, b in made]


def route(name, pts, made, **more):
    measured = sum(gap(a, b) for a, b in zip(pts, pts[1:]))
    holes = [round(gap(pts[a], pts[b]), 1) for a, b in made]
    pts, made = simplify(pts, made)
    lat, lon = pts[0]
    y0 = x0 = 0
    out = []
    for p in pts:
        y, x = round((p[0] - lat) * 1e7), round((p[1] - lon) * 1e7)
        out += [y - y0, x - x0]
        y0, x0 = y, x
    e, back = pts[-1], len(pts) - 2
    while back > 0 and gap(pts[back], e) < .5:
        back -= 1
    b = pts[back]
    head = math.degrees(math.atan2((e[1] - b[1]) * math.cos(math.radians(e[0])), e[0] - b[0])) % 360
    r = {"id": name, "lat": round(lat, 9), "lon": round(lon, 9), "end": {"lat": round(e[0], 8), "lon": round(e[1], 8), "heading": round(head, 1)}, **more, "made": made, "pts": out}
    if name in WHEELS:
        r["gauge"], r["wheel"], r["depth"], r["cleat"] = WHEELS[name]
    stat = {"points": len(pts), "metres": round(measured, 1), "holes": holes[:60], "nHoles": len(holes), "holesMetres": round(sum(holes), 1), "end": r["end"]}
    if name in LAND:
        stat["fromLandingMetres"] = round(gap(LAND[name], pts[0]), 2)
    return r, stat


def zhurong():
    """No table of its drives is published. Known: the lander, 1921 m driven, the way led south, 1.5 km of tracks are seen on
    HiRISE pictures. The curve between is ours."""
    lat, lon = LAND["zhurong"]
    rnd, pts, x, y, left, wander = random.Random(1921), [], 0.0, -4.0, 1921.0 - 4, 0.0
    pts.append((lat, lon))
    while left > 0:
        step = min(8.0, left)
        pts.append((lat + y / M, lon + x / M / math.cos(math.radians(lat))))
        wander = wander * .93 + rnd.gauss(0, .17)
        x, y, left = x + math.sin(wander) * step, y - math.cos(wander) * step, left - step
    pts.append((lat + y / M, lon + x / M / math.cos(math.radians(lat))))
    return pts, [(0, len(pts) - 1)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("data", type=Path)
    ap.add_argument("--stats", type=Path)
    a = ap.parse_args()
    routes, stats = [], {}

    def add(name, pts, made, **more):
        r, stats[name] = route(name, pts, made, **more)
        routes.append(r)

    for name, file in (("perseverance", "M20_traverse.json"), ("curiosity", "MSL_traverse.json")):
        add(name, *join([line for _, line in geojson(a.data / file)]))
    rows = table(a.data / "MERA_traverse.csv")
    add("spirit", *join([[(pick(r, "y", "northing") / M, (175.5 + pick(r, "x", "easting") / M) % 360) for r in rows]]))
    rows, (lat, lon) = table(a.data / "MERB_traverse_5130.csv"), LAND["opportunity"]
    here = [(lat + pick(r, "y", "northing") / M, lon + pick(r, "x", "easting") / M / math.cos(math.radians(lat))) for r in rows]
    add("opportunity", *join([here]))
    at = [p for p, r in zip(here, rows) if "sol" in r and 325 <= float(r["sol"]) <= 357]  # it stood by its own heat shield then
    stats["opportunity"]["heatShieldSols"] = [at[0], at[len(at) // 2], at[-1]] if at else None
    lat, lon = LAND["sojourner"]
    spots = []
    for row in csv.reader((a.data / "sojourner/rveindex.tab").read_text(errors="replace").splitlines()):
        spots.append([c.strip().strip('"') for c in row])
    stats["sojournerRows"] = spots[:3] + spots[-2:]  # the columns are read by number: see NORTH, EAST
    ne = [(float(r[NORTH]), float(r[EAST])) for r in spots]
    add("sojourner", *join([[(lat, lon)] + [(lat + n / M, lon + e / M / math.cos(math.radians(lat))) for n, e in ne]]), note="Между точками путь восстановлен по прямым")
    add("zhurong", *zhurong(), note="Путь «Чжужуна» восстановлен: точных координат нет")
    flights = geojson(a.data / "m20_heli_flight_path.json")
    add("ingenuity", *join([line for _, line in flights]), air=True)
    stats["ingenuity"]["flights"] = len(flights)
    stats["ingenuity"]["flight26"] = [(p, line[:: max(1, len(line) // 12)]) for p, line in flights if "26" in map(str, p.values())]
    samples = [{"lat": round(f["geometry"]["coordinates"][1], 8), "lon": round(f["geometry"]["coordinates"][0] % 360, 8), "p": f["properties"]}
               for f in json.loads((a.data / "M20_SAMPLE_v3.json").read_text())["features"]]
    stats["samples"] = samples
    out = Path(__file__).resolve().parents[2] / "examples/craft/mars/tracks.json"
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps({"routes": routes}, ensure_ascii=False, separators=(",", ":")) + "\n")
    stats["bytes"] = out.stat().st_size
    text = json.dumps(stats, ensure_ascii=False, indent=1)
    (a.stats.write_text(text) if a.stats else print(text))


NORTH, EAST = 0, 1  # columns of rveindex.tab, set from rveindex.lbl

if __name__ == "__main__":
    main()
