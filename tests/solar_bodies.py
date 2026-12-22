#!/usr/bin/env python3
"""The Solar System's data (examples/solar, docs/solar.md): every body has what the page needs, and orbits stand where the sky has them."""
import json, math, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/solar"
bad = []
def check(ok, text): None if ok else bad.append(text)

bodies = {b["id"]: b for b in json.loads((ROOT / "bodies.json").read_text(encoding="utf8"))["bodies"]}
atlas = {"earth", "mars", "venus"}                       # their maps come with the atlas
for k, b in bodies.items():
    v = b["view"]; check(b["blurb"] and b["name"]["ru"] and b["name"]["en"], f"{k}: no words"); check(not b["parent"] or b["parent"] in bodies, f"{k}: unknown parent")
    if k in atlas: continue
    check(b["caption"], f"{k}: does not say what is drawn"); check((ROOT / k / "thumb.webp").exists(), f"{k}: no thumb")
    if v["type"] == "globe":
        g = json.loads((ROOT / k / "globe/globe.json").read_text(encoding="utf8")); check(abs(g["radiusKm"] / b["facts"]["radiusKm"] - 1) < .005, f"{k}: radius {g['radiusKm']} on the map, {b['facts']['radiusKm']} in the facts")
        for f in ("height.bin", "color.jpg", "life.jpg", "ground.jpg", "clouds.jpg"): check((ROOT / k / "globe" / f).exists(), f"{k}: no {f}")
        check((g["relief"] == "measured") == (b["source"]["relief"] == "measured"), f"{k}: the relief is {g['relief']} on the map and {b['source']['relief']} on the page")
    elif "as" not in v: check((ROOT / k / "color.jpg").exists(), f"{k}: no map"); check("rings" not in v or (ROOT / k / "rings.png").exists(), f"{k}: no rings")
    f = b["facts"]
    if all(x in f for x in ("massKg", "radiusKm", "gravityMs2")) and k not in ("jupiter", "saturn", "uranus", "neptune"): check(abs(6.6743e-11 * f["massKg"] / (f["radiusKm"] * 1e3) ** 2 / f["gravityMs2"] - 1) < .03, f"{k}: gravity does not follow from mass and radius")
    if all(x in f for x in ("massKg", "radiusKm", "densityKgM3")): check(abs(f["massKg"] / (4 / 3 * math.pi * (f["radiusKm"] * 1e3) ** 3) / f["densityKgM3"] - 1) < .03, f"{k}: density does not follow from mass and radius")
    for h in b["highlights"]: check("lat" not in h or (-90 <= h["lat"] <= 90 and -180 <= h["lon"] <= 180 and h["distanceKm"] > 0), f"{k}: place of «{h['title']}»")

d = json.loads((ROOT / "orbits.json").read_text(encoding="utf8")); rows = {r[0]: r for h in d["hosts"].values() for r in h}; dot = lambda a, b: sum(x * y for x, y in zip(a, b)); cross = lambda a, b: [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
for r in rows.values(): P, Q = r[6:9], r[9:12]; check(abs(dot(P, P) - 1) < 1e-3 and abs(dot(Q, Q) - 1) < 1e-3 and abs(dot(P, Q)) < 1e-3 and 0 <= r[3] < 1 and r[2] > 1, f"orbit of {r[1]}")
tilt = lambda k: math.degrees(math.acos(max(-1, min(1, cross(rows[k][6:9], rows[k][9:12])[1]))))
for k, want in dict(io=0, europa=.5, titan=.3, rhea=.4, titania=180, miranda=175.7, triton=157, charon=0, phobos=1.1, iapetus=15, phoebe=152).items(): check(abs(tilt(k) - want) < 4, f"{k}: plane {tilt(k):.1f} deg from the equator, expected {want}")   # Uranus: IAU north, its moons run backwards
AU = 149597870.7 / 695700
for host, names in d["hosts"].items():                                                              # Kepler's third law within one family
    k = [r[5] ** 2 * r[2] ** 3 for r in names if r[13] in ("major", "planet")]; check(not k or max(k) / min(k) < 1.03, f"{host}: periods and distances disagree")
for k, b in bodies.items():
    if k in rows and "distanceKm" in b["facts"]: R = 695700 if not b["parent"] else bodies[b["parent"]]["view"].get("radiusKm", {"earth": 6378.137, "pluto": 1188.3}.get(b["parent"], 0)); check(abs(rows[k][2] * R / b["facts"]["distanceKm"] - 1) < .01, f"{k}: distance {rows[k][2] * R:.0f} in the orbit, {b['facts']['distanceKm']} in the facts")
def cloud(name): raw = (ROOT / name).read_bytes(); check(len(raw) % 16 == 0, name); return list(struct.iter_unpack("<f5H2B", raw))
main, kuiper, sats = cloud("main.bin"), cloud("kuiper.bin"), cloud("satellites.bin"); names = (ROOT / "satellites.txt").read_text(encoding="utf8").split("\n")
belt = [r[0] / AU for r in main if r[6] == 0]; near = lambda a: sum(abs(x - a) < .012 for x in belt); check(near(2.50) < .35 * (near(2.44) + near(2.56)) / 2 and near(2.825) < .5 * (near(2.77) + near(2.88)) / 2, "Kirkwood gaps are missing"); check(sum(38 < r[0] / AU < 49 for r in kuiper) > .5 * len(kuiper), "the Kuiper belt is not where it should be")
check(len(sats) == len(names) > 30000, "satellites and their names differ in number"); check(all(r[0] > 1 for r in sats), "a satellite inside the Earth")
def longitude(name):
    a, e, i, node, w, m, *_ = sats[next(k for k, n in enumerate(names) if n.startswith(name))]; return ((node + w + m) / 65536 * 360 - (280.46061837 + 360.98564736629 * (d["satellitesJd"] - 2451545)) + 180) % 360 - 180
for n, lon in {"ASTRA 1KR": 19.2, "INTELSAT 10-02": -1, "GOES 18": -137}.items(): check(abs(longitude(n) - lon) < .7, f"{n} stands at {longitude(n):.1f}, its slot is {lon}")
print(f"{len(bodies)} bodies, {len(rows)} orbits, {len(main)} + {len(kuiper)} small bodies, {len(sats)} satellites"); print("\n".join(bad)); sys.exit(bool(bad))
