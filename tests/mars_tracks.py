#!/usr/bin/env python3
"""Paths of the Mars rovers (examples/craft/mars/tracks.json, docs/craft-mars.md): unbroken from the lander to the parked machine, of the length NASA gives."""
import json, math, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/craft"
M = 3396190 * math.pi / 180
KM = {"perseverance": (43, 48), "curiosity": (35, 41), "opportunity": (43, 46.5), "spirit": (7, 8.2), "sojourner": (.07, .13), "zhurong": (1.91, 1.93), "ingenuity": (15, 18.5)}
bad = []
def check(ok, text): None if ok else bad.append(text)
def gap(a, b): return math.hypot((b[0] - a[0]) * M, (b[1] - a[1]) * M * math.cos(math.radians(a[0])))

craft = {c["id"]: c for c in json.loads((ROOT / "mars.json").read_text("utf-8"))["craft"]}
routes = {r["id"]: r for r in json.loads((ROOT / "mars/tracks.json").read_text("utf-8"))["routes"]}
check(set(routes) == set(KM), f"routes: {sorted(routes)}")
for k, r in routes.items():
    y, x, pts = 0, 0, []
    for a, b in zip(r["pts"][::2], r["pts"][1::2]): y += a; x += b; pts.append((r["lat"] + y * 1e-7, r["lon"] + x * 1e-7))
    km = sum(gap(a, b) for a, b in zip(pts, pts[1:])) / 1000; lo, hi = KM[k]; check(lo <= km <= hi, f"{k}: {km:.2f} km, expected {lo} to {hi}")
    made = {i for a, b in r["made"] for i in range(a, b)}; check(all(0 <= a < b < len(pts) for a, b in r["made"]), f"{k}: a reconstructed stretch outside the path")
    long = [i for i in range(len(pts) - 1) if gap(pts[i], pts[i + 1]) > 400 and i not in made and not r.get("air")]; check(not long, f"{k}: jumps of more than 400 m that do not say they are reconstructed, at {long[:5]}")
    at = craft[k]["at"]; check(at and gap(pts[-1], (at["lat"], at["lon"])) < 1, f"{k}: the path does not end under the machine"); check(gap(pts[-1], (r["end"]["lat"], r["end"]["lon"])) < .1, f"{k}: end")
    check(r.get("air") or .05 < r["wheel"] < r["gauge"] < 3, f"{k}: wheels")
print("\n".join(bad) or f"{len(routes)} paths are whole"); sys.exit(bool(bad))
