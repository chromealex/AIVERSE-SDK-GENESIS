"""The sticks for fingers (examples/atlas/touch.js): how far a thumb pulls, where they come and go, and that every viewer answers them.

    python3 tests/touch.py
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
const S = require(process.argv[1]), ok = (x, what) => { if (!x) { console.error(what); process.exit(1); } }, near = (a, b) => Math.abs(a - b) < 1e-9;
const zero = S.stroke(2, 3, 50); ok(zero[0] === 0 && zero[1] === 0, "a resting thumb does not fly");
const up = S.stroke(0, -50, 50); ok(near(up[0], 0) && near(up[1], 1), "up is ahead, the rim is a full stroke");
const past = S.stroke(300, 0, 50); ok(near(past[0], 1) && near(past[1], 0), "past the rim it is no more than full");
const slant = S.stroke(80, -80, 50); ok(near(Math.hypot(...slant), 1), "a slant is no faster than straight");
let last = 0; for (let r = 6; r <= 50; r++) { const v = S.stroke(r, 0, 50)[0]; ok(v > last, "farther is faster"); last = v; } ok(S.stroke(25, 0, 50)[0] < .35, "gentle near the middle");
const R = 6371000, at = (altitude, more) => ({ altitude, orbit: false, ...more });
ok(S.low(at(1000), R, false) && !S.low(at(R), R, true) && !S.low(null, R, true) && !S.low(at(NaN), R, true), "near the ground only");
ok(!S.low(at(R * .4), R, false) && S.low(at(R * .4), R, true), "no flicker at the border");
ok(!S.low(at(10, { orbit: true }), R, true) && S.low(at(9 * R, { dive: {} }), R, false), "never in orbit, always inside a sea or a giant");
"""
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


touch = (EX / "atlas/touch.js").read_text(encoding="utf-8")
page = (EX / "site/index.html").read_text(encoding="utf-8")
check(page.count('src="atlas/touch.js"') == 1 and page.index("atlas/glass.js") < page.index("atlas/touch.js"), "site/index.html: touch.js must come once, after glass.js")
for f in ("atlas/orbit.js", "solar/solar.js"):
    t = (EX / f).read_text(encoding="utf-8")
    for m in ("drive", "gaze"):
        check(re.search(rf"^  {m}\(x, y, dt\)", t, re.M), f"{f}: no {m}()")
words = re.findall(r"(?:go|look):'([А-Я][^']+)'", touch)
check(len(words) == 2, f"names of the sticks: {words}")
for lang in sorted((EX / "atlas/lang").glob("*.js")):
    t = lang.read_text(encoding="utf-8")
    for w in words:
        check(f'"{w}":' in t, f"{lang.name}: no «{w}»")
pinch = (EX / "site/pinch.js").read_text(encoding="utf-8")
check(page.count('src="pinch.js"') == 1 and page.index("pinch.js") < page.index("<link"), "site/index.html: pinch.js must come first: the page keeps its size from the first touch")
check(all(w in pinch for w in ("pan-x pan-y", "gesturestart", "touchmove", "font-size:16px")), "pinch.js: Safari on a phone would enlarge the page")
if shutil.which("node"):
    r = subprocess.run(["node", "-e", SUMS, str(EX / "atlas/touch.js")], capture_output=True, text=True)
    check(r.returncode == 0, r.stderr.strip())
print("\n".join(bad) if bad else "touch.js: the sticks pull as they should and every viewer answers them")
sys.exit(bool(bad))
