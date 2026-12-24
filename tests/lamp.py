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
near(b.uTorch[0], 3 * L.pale(10), 1e-12, "strength"); near(b.uTorchCut[1], 10, 0, "distance"); near(len(b.uTorchTo.slice(0, 3)), 1, 1e-12, "a direction");
if (!(b.uTorchCut[0] > b.uTorchTo[3] && b.uTorchTo[3] > 0)) { console.error("the full light must end inside the rim"); process.exit(1); }
if (!(len(b.uTorchAt) < .7 && b.uTorchAt[0] > 0 && b.uTorchAt[1] < 0)) { console.error("the lamp is held beside the eye, in the right hand"); process.exit(1); }
// The right edge of the picture is the right edge of the view; a shifted middle shifts the beam.
const hit = (l, v, r) => { const b = L.beam(l, v, 1, () => r), p = [0, 1, 2].map(i => -b.uTorchAt[i]), k = b.uTorchAt.reduce((s, x, i) => s + x * b.uTorchTo[i], 0), far = -k + Math.sqrt(k * k + r * r - len(p) ** 2); return b.uTorchAt.map((x, i) => x + b.uTorchTo[i] * far); };
let h = hit({ power: 1, x: 1, y: .5 }, view, 20); near(h[0] / -h[2], view.th * view.asp, 1e-9, "right edge");
h = hit({ power: 1, x: .75, y: .5 }, { ...view, ox: .5 }, 20); near(h[0], 0, 1e-9, "shifted middle");
near(L.beam({ power: .5, x: 0, y: 0 }, view, 1, () => 1).uTorch[0], .25 * L.pale(1), 1e-12, "fades in");
// Full at the ground, paler with the height, nothing from orbit; a unit of the view may be a whole radius.
near(L.pale(2), 1, 1e-3, "at the ground"); if (!(L.pale(300) < .7 && L.pale(3000) < .05 && L.pale(3000) > 0)) { console.error("pale"); process.exit(1); }
near(L.pale(2 * L.NEAR), 0, 0, "from orbit"); near(len(L.beam({ power: 1, x: .5, y: .5 }, view, 1, () => 1, 1737400).uTorch), 0, 0, "a whole Moon");
// By itself: near the ground in the dark, not high up, not in a town; it lets go later than it takes.
const by = (q, lit, want, what) => near(+L.alone({ high: -1, low: 2, town: 0, ...q }, lit), want, 0, what);
by({}, false, 1, "night"); by({ high: -.05 }, false, 0, "dusk"); by({ high: -.05 }, true, 1, "dawn, still lit"); by({ high: 0 }, true, 0, "sunrise");
by({ low: 2300 }, false, 0, "high up"); by({ low: 2300 }, true, 1, "going up"); by({ low: 3000 }, true, 0, "far up"); by({ low: Infinity }, true, 0, "a craft"); by({ town: .5 }, true, 0, "a town"); by({ town: undefined }, false, 1, "no towns here"); by({ shines: true }, false, 0, "a wood that shines by itself");
// The button: the lamp lights, the visitor puts it out, a new night does not light it; the visitor lights it, the next night lights it again.
const names = new Set(), box = { style: {}, setAttribute() {}, append() {}, blur() {}, classList: { contains: c => names.has(c), toggle: (c, v) => v ? names.add(c) : names.delete(c) } }; let beat, now = 0, given = 0, frame = null;
document.getElementById = () => box; document.createElement = () => box; globalThis.matchMedia = () => ({ matches: false }); globalThis.setInterval = f => (beat = f, 1); globalThis.requestAnimationFrame = f => (frame = f, 1); performance.now = () => now;
const s = { near: true, altitude: 2, lat: 0, lon: 180, sun: { lat: 0, lon: 0 }, town: 0 }, v = { state: () => s, searchlight: p => { given = p; } }, lamp = L.mount(box, { view: () => v });
const run = ms => { for (const end = now + ms; now < end;) { now += 50; if (now % 200 === 0) beat(); const f = frame; frame = null; if (f) f(now); } }, day = on => { s.lon = on ? 0 : 180; run(3000); };
lamp.show(); run(600); if (!(given > 0 && given < .5)) { console.error("must light up softly", given); process.exit(1); }
run(3000); near(given, 1, 0, "lights by itself"); day(true); near(given, 0, 0, "goes out by day"); day(false); near(given, 1, 0, "the next night");
box.onclick(); run(3000); near(given, 0, 0, "put out"); day(true); day(false); near(given, 0, 0, "stays out"); box.onclick(); run(3000); near(given, 1, 0, "lit by hand"); day(true); day(false); near(given, 1, 0, "by itself again");
s.town = .6; run(3000); near(given, 0, 0, "a town has its own lamps"); box.onclick(); run(3000); near(given, 1, 0, "but the button works there"); s.town = 0; v.under = {}; box.onclick(); box.onclick(); run(3000); near(given, 1, 0, "by hand anywhere");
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
