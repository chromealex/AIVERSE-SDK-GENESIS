#!/usr/bin/env python3
"""Every moon of the lists is a body one can fly to (examples/solar/moons.json, docs/solar.md): nothing is only a dot on its orbit."""
import json, math, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/solar"
read = lambda name: json.loads((ROOT / name).read_text(encoding="utf8"))
bad = []
def check(ok, text): None if ok else bad.append(text)

big = {b["id"]: b for b in read("bodies.json")["bodies"]}; small = {b["id"]: b for b in read("moons.json")["bodies"]}; rows = {}
for host, list_ in read("orbits.json")["hosts"].items():
    if host == "sun": continue
    for r in list_:
        if r[13] == "craft": continue
        rows[r[0]] = host; check(r[0] in big or r[0] in small, f"{r[0]} of {host}: a dot without a body; run tools/solar/moons.py")
for k, b in small.items():
    f, v = b["facts"], b["view"]
    check(k not in big, f"{k}: has a measured body in bodies.json already"); check(rows.get(k) == b["parent"], f"{k}: no orbit round {b['parent']}")
    check(b["name"]["en"] and b["name"]["ru"] and b["blurb"], f"{k}: no words"); check((ROOT / "moons" / f"{k}.webp").exists(), f"{k}: no picture for the list")
    check(.05 < f["radiusKm"] < 200, f"{k}: radius {f['radiusKm']} km"); check(0 < f["gravityMs2"] < .2, f"{k}: gravity {f['gravityMs2']}")
    check(v["type"] == "rock" and max(v["axes"]) == 1 and min(v["axes"]) > .2, f"{k}: axes {v.get('axes')}")
    r, g, l = v["color"]; check(.02 < l <= r < .7 and g <= max(r, l) + 1e-9, f"{k}: colour {v['color']}: rock is grey, brown or red, never green or blue")
    check(b["source"]["relief"] == "drawn" and ("рассчитан" in b["caption"]), f"{k}: does not say that the ground is worked out")
    if f.get("radiusGuess"): check("оценён" in b["caption"], f"{k}: the size comes from the brightness and the caption hides it")
    n = 360 / f["yearDays"]; check(math.isfinite(n) and n > 0, f"{k}: no period")
pictures = {p.stem for p in (ROOT / "moons").glob("*.webp")}; check(pictures == set(small), f"pictures without a moon: {sorted(pictures - set(small))[:5]}")
if bad: print("\n".join(bad[:40]), file=sys.stderr); sys.exit(1)
print(f"{len(rows)} moons: {len(small)} worked out from size, axes and colour, {sum('radiusGuess' not in b['facts'] for b in small.values())} of them with a measured size")
