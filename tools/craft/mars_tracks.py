#!/usr/bin/env python3
"""Paths of the Mars rovers and of Ingenuity for the site: NASA files -> examples/craft/mars/tracks.json.

    python3 tools/craft/mars_tracks.py <folder with the NASA files> [--stats out.json]

Files (where each comes from: docs/craft-mars.md): M20_traverse.json, M20_waypoints.json, MSL_traverse.json, MSL_waypoints.json,
m20_heli_flight_path.json, m20_heli_waypoints.json, M20_SAMPLE_v3.json, MERA_traverse.csv, MERB_traverse_5130.csv, sojourner/rveindex.tab. Only the standard library is needed.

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
SAME = .3  # metres: two places closer than this are one stop
JUMP = 5.0  # metres: a longer step of a MER table that the wheels made less than half of is a correction of the map, not a drive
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


def chain(lines):
    """Lines in the order and direction of driving. The files hold lines written twice, swapped, drawn backwards, and drives that
    begin again from an earlier stop and repeat the way already driven. Each is put right by its ends; `fixed` says what was done."""
    left, out, fixed = list(lines), [], []
    while left:
        line = left.pop(0)
        if out and line == out[-1]:
            fixed.append(("repeated", len(out)))
            continue
        if out and gap(out[-1][-1], line[0]) > SAME:
            end = out[-1][-1]
            later = next((i for i, q in enumerate(left[:3]) if gap(end, q[0]) < SAME), None)
            near = min(range(len(line)), key=lambda i: gap(end, line[i]))
            if gap(end, line[-1]) < SAME and left and gap(line[0], left[0][0]) < SAME:
                line = line[::-1]
                fixed.append(("backwards", len(out)))
            elif gap(end, line[near]) < SAME:
                fixed.append(("driven part cut", len(out), round(sum(gap(a, b) for a, b in zip(line, line[1:near + 1])), 1)))
                line = line[near:]
            elif later is not None:
                left.insert(0, line)
                line = left.pop(later + 1)
                fixed.append(("swapped", len(out)))
        out.append(line)
    return out, fixed


def last_stop(path):
    """The last place in a file of stops."""
    c = json.loads(path.read_text())["features"][-1]["geometry"]["coordinates"]
    return c[1], c[0] % 360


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


def reach(pts, made, stop):
    """The path is led on to a later stop if the lines do not get there."""
    return (pts + [stop], made + [(len(pts) - 1, len(pts))]) if gap(pts[-1], stop) > HOLE else (pts, made)


def mer(rows, lat, lon):
    """Lines of a MER table. CORRECTED_X, CORRECTED_Y: metres east and north. The label of MERA says equirectangular, true at the
    equator, but there x is as long as the same drives by the wheels (RAW_X), not 1/cos(latitude) longer, so x is true metres here.
    MERB counts from the landing site. MERA is 0.2 km off it, so both are laid with the first row on the lander.
    A new line begins, that is a hole, where the wheels did not make the step or whole sols of driving are not in the table."""
    at = [(pick(r, "corrected_x"), pick(r, "corrected_y")) for r in rows]
    raw = [(pick(r, "raw_x"), pick(r, "raw_y")) for r in rows]
    c = math.cos(math.radians(lat))
    here = [(lat + (y - at[0][1]) / M, (lon + (x - at[0][0]) / M / c) % 360) for x, y in at]
    lines = [[here[0]]]
    for i in range(1, len(rows)):
        step, wheels = math.dist(at[i - 1], at[i]), math.dist(raw[i - 1], raw[i])
        lost = rows[i]["site"] != rows[i - 1]["site"] and pick(rows[i], "start_sol") > pick(rows[i - 1], "end_sol") + 1
        if step > JUMP and wheels < step / 2 or step > HOLE and lost:
            lines.append([])
        lines[-1].append(here[i])
    return here, lines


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

    for name, file, stops in (("perseverance", "M20_traverse.json", "M20_waypoints.json"), ("curiosity", "MSL_traverse.json", "MSL_waypoints.json")):
        lines, fixed = chain([line for _, line in geojson(a.data / file)])
        pts, made = join(lines)
        stop = last_stop(a.data / stops)
        add(name, *reach(pts, made, stop))
        stats[name].update(linesPutRight=fixed, lineEndToLastStop=round(gap(pts[-1], stop), 3))
    for name, file in (("spirit", "MERA_traverse.csv"), ("opportunity", "MERB_traverse_5130.csv")):
        rows = table(a.data / file)
        here, lines = mer(rows, *LAND[name])
        add(name, *join(lines))
        if name == "opportunity":  # it stood by its own heat shield then
            at = [p for p, r in zip(here, rows) if 325 <= pick(r, "end_sol") and pick(r, "start_sol") <= 357]
            stats[name]["heatShieldSols"] = [at[0], at[len(at) // 2], at[-1]] if at else None
    lat, lon = LAND["sojourner"]
    spots = []
    for row in csv.reader((a.data / "sojourner/rveindex.tab").read_text(errors="replace").splitlines()):
        spots.append([c.strip().strip('"') for c in row])
    stats["sojournerRows"] = spots[:3] + spots[-2:]  # the columns are read by number: see NORTH, EAST
    ne = [(float(r[NORTH]), float(r[EAST])) for r in spots]
    ne = [q for q in ne if q != (0, 0)]  # both zero: the position was not sent with the picture
    pts, _ = join([[(lat, lon)] + [(lat + n / M, lon + e / M / math.cos(math.radians(lat))) for n, e in ne]])
    add("sojourner", pts, [(0, len(pts) - 1)], note="Между точками путь восстановлен по прямым")
    add("zhurong", *zhurong(), note="Путь «Чжужуна» восстановлен: точных координат нет")
    flights = geojson(a.data / "m20_heli_flight_path.json")
    pts, made = join([line for _, line in flights])
    stop = last_stop(a.data / "m20_heli_waypoints.json")
    add("ingenuity", *reach(pts, made, stop), air=True)
    stats["ingenuity"]["lineEndToLastStop"] = round(gap(pts[-1], stop), 3)
    stats["ingenuity"]["flights"] = len(flights)
    stats["ingenuity"]["flight26"] = [(p, line[:: max(1, len(line) // 12)]) for p, line in flights if p["Flight"] == 26]
    samples = [{"lat": round(f["geometry"]["coordinates"][1], 8), "lon": round(f["geometry"]["coordinates"][0] % 360, 8), "p": f["properties"]}
               for f in json.loads((a.data / "M20_SAMPLE_v3.json").read_text())["features"]]
    stats["samples"] = samples
    out = Path(__file__).resolve().parents[2] / "examples/craft/mars/tracks.json"
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps({"routes": routes}, ensure_ascii=False, separators=(",", ":")) + "\n")
    stats["bytes"] = out.stat().st_size
    text = json.dumps(stats, ensure_ascii=False, indent=1)
    (a.stats.write_text(text) if a.stats else print(text))


NORTH, EAST = 22, 23  # ROVER_POSITION_X, _Y: columns of rveindex.tab from 0, metres from the lander, see rveindex.lbl

if __name__ == "__main__":
    main()
