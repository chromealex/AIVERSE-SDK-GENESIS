"""The searchlight (examples/atlas/lamp.js): where the beam points, how far it is set for, when it is off, and that every page and shader has it.

    python3 tests/lamp.py
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EX = ROOT / "examples"
SUMS = """
globalThis.window = globalThis; globalThis.document = { querySelector: () => null };
const L = require(process.argv[1]), near = (a, b, e, what) => { if (!(Math.abs(a - b) <= e)) { console.error(what, a, b); process.exit(1); } };
const view = { x: [1, 0, 0], y: [0, 1, 0], z: [0, 0, 1], th: Math.tan(.31), asp: 1.6, ox: 0, oy: 0 }, len = v => Math.hypot(...v);
// Two radii up: straight down the way is one radius, past the rim it is the way to the horizon.
near(L.reach([0, 0, 2], 1, [0, 0, -1]), 1, 1e-12, "down"); near(L.reach([0, 0, 2], 1, [0, 1, 0]), Math.sqrt(3), 1e-12, "horizon");
// A metre over the Moon in numbers of its radius: rounding must not lose the ground.
near(L.reach([0, 0, 1737401], 1737400, [0, 0, -1]), 1, 1e-3, "a metre up");
let b = L.beam({ power: 1, x: .5, y: .5 }, view, 3, d => { near(d[2], -1, 1e-12, "the middle"); return 10; });
near(b.uTorch[0], 3, 1e-12, "strength"); near(b.uTorchCut[1], 10, 0, "distance"); near(len(b.uTorchTo.slice(0, 3)), 1, 1e-12, "a direction");
if (!(b.uTorchCut[0] > b.uTorchTo[3] && b.uTorchTo[3] > 0)) { console.error("the full light must end inside the rim"); process.exit(1); }
if (!(len(b.uTorchAt) < 5 && b.uTorchAt[1] > 0)) { console.error("the lamp hangs near the eye, above it"); process.exit(1); }
// The right edge of the picture is the right edge of the view; a shifted middle shifts the beam.
b = L.beam({ power: 1, x: 1, y: .5 }, view, 1, () => 1); near(b.uTorchTo[0] / -b.uTorchTo[2], view.th * view.asp, 1e-12, "right edge");
b = L.beam({ power: 1, x: .75, y: .5 }, { ...view, ox: .5 }, 1, () => 1); near(b.uTorchTo[0], 0, 1e-12, "shifted middle");
near(L.beam({ power: .5, x: 0, y: 0 }, view, 1, () => 1).uTorch[0], .25, 1e-12, "fades in");
for (const off of [null, { power: 0, x: .5, y: .5 }]) near(len(L.beam(off, view, 1, () => 1).uTorch), 0, 0, "off");
"""
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


lamp = (EX / "atlas/lamp.js").read_text(encoding="utf-8")
for page, src in (("site/index.html", "atlas/"), ("atlas/index.html", "")):
    t = (EX / page).read_text(encoding="utf-8")
    check(t.count(f'src="{src}lamp.js"') == 1 and t.index(f'src="{src}glass.js"') < t.index(f'src="{src}lamp.js"'), f"{page}: lamp.js must come once, after glass.js")
# Everything that is lit like the ground takes the light of the lamp too.
for f in ("atlas/orbit.js", "atlas/forest.js", "atlas/ground.js", "atlas/fauna.js", "atlas/water.js", "craft/craft.js", "solar/solar.js", "solar/rock.js", "solar/dive.js", "solar/probe.js"):
    check(re.search(r"torch(On|Beam)\(", (EX / f).read_text(encoding="utf-8")), f"{f}: no light of the lamp")
words = set(re.findall(r"T\((?:\w+\?)?'([^']+)'(?::'([^']+)')?", lamp))
words = {w for pair in words for w in pair if w}
check(len(words) == 3, f"words of the button: {words}")
for lang in sorted((EX / "atlas/lang").glob("*.js")):
    t = lang.read_text(encoding="utf-8")
    for w in words:
        check(f'"{w}":' in t, f"{lang.name}: no «{w}»")
if shutil.which("node"):
    r = subprocess.run(["node", "-e", SUMS, str(EX / "atlas/lamp.js")], capture_output=True, text=True)
    check(r.returncode == 0, r.stderr.strip())
print("\n".join(bad) if bad else f"lamp.js: the beam points where it should, {len(words)} words in every language")
sys.exit(bool(bad))
