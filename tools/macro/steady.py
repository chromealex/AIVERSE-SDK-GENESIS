#!/usr/bin/env python3
"""How much brighter every material has to be drawn for its mean light to stay what it is for pixels of 128 mm: `steady` and `steadyLean` of layers.json, which
mcSame() of examples/world/Macro.h reads, for pixels of 32, 8, 2, 1/2, 1/8, 1/16, 1/32 and 1/64 mm.

    python3 tools/macro/steady.py GENESIS_MACRO_CHECK [--only NAME,NAME] [--check]

GENESIS_MACRO_CHECK: the built genesis_macro_check (needs a GLES 3 context; without a screen set EGL_PLATFORM=surfaceless). It draws one piece of ground in ever
smaller pixels with what layers.json says now; what is left of the difference is multiplied in, so a second run confirms the first. --check only measures and
fails where a material changes by more than 15%, one of fallen leaves by more than 30%; glass, whose light is all reflection, is let off. Run it after any change to the grains, the skin or the profiles of the materials."""
import argparse, json, math, os, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SHEETS = ROOT / "examples/world/materials"
KNOTS = [32, 8, 2, 1 / 2, 1 / 8, 1 / 16, 1 / 32, 1 / 64]
GLOBE = {"name": "Steady", "radiusKm": 6000, "surfaceC": 15, "pressurePa": 100000, "rainMm": 900, "sea": "water", "volcanic": True,
         "ground": {"soil": [.16, .12, .085], "rock": [.20, .19, .17], "sand": [.33, .26, .17]},
         "plants": {"canopy": {"leaf": "broad", "leafColor": [.05, .10, .02]}, "ground": {"leafColor": [.06, .12, .03]}}}
FLOWS = ["lava", "lava_aa", "lava_glass", "lava_pillow"]


def place(name, slot):
    """Slot to put it in, shares of the ground, environment."""
    if name in FLOWS: return None, "1 1 0 0 0 0", {"FLOW": str(FLOWS.index(name)), **({"SEA": "5"} if name == "lava_pillow" else {})}
    if slot == "forest": return slot, "0 0 0 0 0 1", {"UNDER": {"moss": "1", "twigs": "2"}.get(name, "0")}
    return {"hand": "plain"}.get(slot, slot), {"loose": "1 0 0 0 0 0", "bare": "0 1 0 0 0 0", "snow": "0 0 1 0 0 0", "meadow": "0 0 0 0 1 0"}.get(slot, "0 0 0 0 0 0"), {}


def measure(binary, table, name, lean, folder):
    slot, shares, more = place(name, table[name]["where"].get("slot"))
    own = folder / f"{name}-{lean}"; own.mkdir()
    layers = {k: dict(m) for k, m in table.items()}
    if slot:
        for k, m in layers.items():
            if m["where"].get("slot") == slot and not (slot == "forest" and k in ("moss", "twigs")): m["where"] = {"slot": "none"}
        layers[name]["where"] = {"slot": slot}
    for f in SHEETS.glob("*.webp"): (own / f.name).symlink_to(f)
    (own / "layers.json").write_text(json.dumps({"layers": layers})); (own / "globe.json").write_text(json.dumps(GLOBE))
    out = subprocess.run([str(binary), str(own), str(own), str(own / "x.jpg"), "1", "65", shares, "64", "64", "lean" if lean else "full"], env=os.environ | more | {"STEADY": "1"}, capture_output=True, text=True)
    if out.returncode or name not in out.stdout.split("\n")[0].split(): raise SystemExit(f"{name}: {out.stdout}{out.stderr}")
    rows = [[float(v) for v in l.split()] for l in out.stdout.split("\n")[2:] if l]
    return {round(r[0], 4): r[4] for r in rows}


def at(rows, knot):
    x = min(rows, key=lambda v: abs(math.log(v / knot))); return rows[x]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("binary", type=Path); p.add_argument("--only", default=""); p.add_argument("--check", action="store_true"); a = p.parse_args()
    path = SHEETS / "layers.json"; whole = json.loads(path.read_text(encoding="utf-8")); table = whole["layers"]
    names = [n for n, m in table.items() if m.get("where", {}).get("slot") not in (None, "plant", "bark") and (not a.only or n in a.only.split(","))]
    bad = []
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor(os.cpu_count()) as pool:
        jobs = {(n, lean): pool.submit(measure, a.binary.resolve(), table, n, lean, Path(t)) for n in names for lean in (False, True)}
        for (n, lean), job in jobs.items():
            rows = job.result(); key = "steadyLean" if lean else "steady"; now = [at(rows, k) for k in KNOTS]; spread = max(rows.values()) / min(rows.values())
            print(f"{n:14}{'lean' if lean else 'full'}  " + " ".join(f"{v:5.2f}" for v in now) + f"   {spread:.2f}")
            if n != "lava_glass" and spread > (1.3 if "leaves" in table[n] else 1.15): bad.append(f"{n} {key}")
            if not a.check: table[n][key] = [round(o / v, 3) for o, v in zip(table[n].get(key, [1] * 8), now)]
    if a.check:
        if bad: raise SystemExit("not steady: " + ", ".join(bad))
        return
    path.write_text(json.dumps(whole, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
