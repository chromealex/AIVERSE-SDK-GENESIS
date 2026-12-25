#!/usr/bin/env python3
"""Every moon of the lists is a body one can fly to (examples/solar/moons.json, docs/solar.md): nothing is only a dot on its orbit."""
import json, math, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/solar"
read = lambda name: json.loads((ROOT / name).read_text(encoding="utf8"))
bad = []
def check(ok, text): None if ok else bad.append(text)

big = {b["id"]: b for b in read("bodies.json")["bodies"]}; small = {b["id"]: b for b in read("moons.json")["bodies"]}; rows = {}; orbits = read("orbits.json")["hosts"]
for host, list_ in orbits.items():
    for r in list_:
        if r[13] == "craft" or host == "sun" and r[13] not in ("dwarf", "guest") and r[0] not in small: continue
        rows[r[0]] = host; check(r[0] in big or r[0] in small, f"{r[0]} of {host}: a dot without a body; run tools/solar/moons.py")
for k, b in small.items():
    f, v = b["facts"], b["view"]
    check(k not in big, f"{k}: has a measured body in bodies.json already"); check(rows.get(k) == b["parent"], f"{k}: no orbit round {b['parent']}")
    check(b["name"]["en"] and b["name"]["ru"] and b["blurb"], f"{k}: no words"); check((ROOT / "moons" / f"{k}.webp").exists(), f"{k}: no picture for the list")
    world, guest = b["parent"] == "sun" and not b.get("guest"), bool(b.get("guest")); check((.02 if guest else .05) < f["radiusKm"] < (1200 if world else 320), f"{k}: radius {f['radiusKm']} km"); check(0 < f["gravityMs2"] < (1 if world else .2), f"{k}: gravity {f['gravityMs2']}")
    check(v["type"] == "rock" and max(v["axes"]) == 1 and min(v["axes"]) > (.1 if guest else .2), f"{k}: axes {v.get('axes')}")
    r, g, l = v["color"]; check(.02 < l <= r < .7 and g <= max(r, l) + 1e-9, f"{k}: colour {v['color']}: rock is grey, brown or red, never green or blue")
    check(b["source"]["relief"] == "drawn" and ("рассчитан" in b["caption"]), f"{k}: does not say that the ground is worked out")
    if f.get("radiusGuess"): check("оценён" in b["caption"], f"{k}: the size comes from the brightness and the caption hides it")
    if world: check(f["moons"] == len(orbits.get(k, [])), f"{k}: {f['moons']} moons in the facts, {len(orbits.get(k, []))} on orbits")
    if guest: r = next(r for r in orbits["sun"] if r[0] == k); check(r[3] > 1 and r[2] > 0 and f["perihelionKm"] > 0, f"{k}: a guest does not come back"); continue
    n = 360 / f["yearDays"]; check(math.isfinite(n) and n > 0, f"{k}: no period")
# What the IAU recognised on 2026-12-23: JPL's table of planetary satellites (ssd.jpl.nasa.gov/sats/discovery.html), and one page for each dwarf planet.
# When a new moon is announced, change the number here and add its orbit.
KNOWN = dict(earth=1, mars=2, jupiter=115, saturn=293, uranus=29, neptune=16, pluto=5, haumea=2, makemake=1, eris=1, orcus=1, quaoar=1, gonggong=1, ida=1, didymos=1, dinkinesh=1, salacia=1, varda=1)
for host, many in KNOWN.items(): have = sum(r[13] != "craft" for r in orbits.get(host, [])); check(have == many, f"{host}: {have} moons here, {many} are recognised")
check(set(orbits) - {"sun"} == set(KNOWN), f"hosts nobody counted: {set(orbits) - {'sun'} ^ set(KNOWN)}")
pictures = {p.stem for p in (ROOT / "moons").glob("*.webp")}; check(pictures == set(small), f"pictures without a moon: {sorted(pictures - set(small))[:5]}")
if bad: print("\n".join(bad[:40]), file=sys.stderr); sys.exit(1)
moons = [b for b in small.values() if b['kind'] == 'moon']; print(f"{sum(KNOWN.values())} moons of {len(KNOWN)} worlds, all recognised ones; {len(moons)} of them worked out, {sum('radiusGuess' not in b['facts'] for b in moons)} with a measured size; {sum(b['kind'] != 'moon' and not b.get('guest') for b in small.values())} far worlds, {sum(bool(b.get('guest')) for b in small.values())} guests from other stars")
