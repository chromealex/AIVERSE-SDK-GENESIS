"""The gases of the air on the site (examples/atlas/gases.js): their words in every language and their shares against known places.

    python3 tests/gases.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "examples/atlas/gases.js"
LOGIC = """
globalThis.window = globalThis; globalThis.atob = globalThis.atob || (s => Buffer.from(s, "base64").toString("binary"));
const [, page, climate, heat, press, bodies] = process.argv; require("vm").runInThisContext(require("fs").readFileSync(climate, "utf8")); require(heat); const M = require(press), G = require(page);
const near = (a, b, off, what) => { if (!(Math.abs(a - b) <= off)) { console.error(what, a, b); process.exit(1); } }, is = (ok, what) => { if (!ok) { console.error(what); process.exit(1); } };
const W = Object.fromEntries(JSON.parse(require("fs").readFileSync(bodies, "utf8")).bodies.map(b => { const f = b.facts || {}, t = f.temperatureC || []; return [b.id, { id: b.id, set: "solar", kind: b.kind, gravity: f.gravityMs2 && f.gravityMs2 / 9.80665, radiusKm: f.radiusKm, meanC: t[1], pressurePa: f.pressurePa, gases: (b.air || []).map(g => [g.gas, g.share]) }]; }));
const at = (id, altitude, s = {}, w = {}, v = {}) => { const view = { ...v, state: () => ({ lat: 45, lon: 10, altitude, ground: 0, ...s }) }, world = { ...W[id], ...w }; return G.read(view, world, M.read(view, world)); };
const part = (r, n) => (r.gases.find(g => g[0] === n) || [n, 0])[1], sum = r => r.gases.reduce((a, g) => a + g[1], 0);
// The Earth: vapour of the wet tropics, of a desert and of the ice of Antarctica, less of it higher up; dry air keeps its mixture up to 86 km.
const wet = at("earth", 2, { lat: 1, lon: 104 }), dry = at("earth", 2, { lat: 24, lon: 10, ground: 900 }), cold = at("earth", 2, { lat: -75, lon: 123, ground: 3200 }), high = at("earth", 12000);
near(part(wet, "H₂O"), .032, .012, "Singapore"); near(part(dry, "H₂O"), .009, .005, "the Sahara"); is(part(cold, "H₂O") < .0015 && part(high, "H₂O") < 4e-4, "dry cold " + part(cold, "H₂O") + " " + part(high, "H₂O")); near(part(high, "N₂"), .7808, .001, "nitrogen"); near(part(high, "O₂"), .2095, .001, "oxygen"); is(wet.kind === "air" && wet.basis === "climate", "measured");
near(part(at("earth", 5e5), "O"), .847, .02, "500 km"); is(at("earth", 5e5).kind === "rest" && at("earth", 9e5).gases[0][0] === "He" && at("earth", 5e6).kind === "below", "the way out");
let was = 1; for (let z = 0; z < 85e3; z += 500) { const x = part(at("earth", z, { lat: 1, lon: 104 }), "H₂O"); is(x <= was + 1e-9, "vapour grows at " + z); was = x; } for (const z of [85.9e3, 95e3]) { const q = at("earth", z), r = at("earth", z + 200); near(part(q, "N₂"), part(r, "N₂"), .01, "no step at " + z); }
// Probes: Huygens, Galileo, Voyager 2; clouds of Venus; methane frozen out over the clouds of Uranus.
near(part(at("titan", 100), "CH₄"), .0565, .001, "Titan, ground"); near(part(at("titan", 1e5), "CH₄"), .0148, .001, "Titan, 100 km"); near(part(at("mars", 100), "CO₂"), .95, .01, "Mars"); near(part(at("venus", 100), "CO₂"), .965, .001, "Venus");
is(at("venus", 55000).note === "acid" && !at("venus", 1e4).note && at("saturn", 0).note === "helium", "notes"); near(part(at("jupiter", 0), "He"), .136, .001, "Galileo's probe"); is(part(at("uranus", 0), "CH₄") > .015 && part(at("uranus", 2e5), "CH₄") < .002, "Uranus");
for (const id of ["earth", "venus", "mars", "titan", "jupiter", "saturn", "uranus", "neptune", "pluto", "triton"]) for (const z of [0, 3e4, 3e5, 3e6]) { const r = at(id, z); is(r && r.gases.length, id + " at " + z); near(sum(r), 1, 1e-9, id); }
// No air: only traces and no shares, or nothing. Water and the liquid hydrogen of a giant have no air either.
is(at("moon", 5).kind === "none" && !at("moon", 5).gases.length && at("io", 5).traces.join() === "SO₂" && at("phobos", 5) === null && at("sun", 5) === null, "no air"); is(at("earth", -100, { dive: { depthM: 100, pressurePa: 1.1e6 } }) === null, "under water");
is(at("jupiter", -1e5, { dive: { pressurePa: 5e5, layer: "Облака сероводорода", basis: "measured" } }) && at("jupiter", -1e6, { dive: { pressurePa: 1e10, layer: "Жидкий водород", basis: "computed" } }) === null, "the depths of a giant");
// Another age and other stars: the model's gases, none where it has none; a giant nobody has seen tells its own mixture; a scene may answer itself.
const far = { id: "x", kind: "planet", set: "stars", radiusKm: 7000, gravity: 1, meanC: 10, pressurePa: 1e5, atlas: {} }; is(at("x", 5, {}, { ...far, gases: [["N2", .7], ["CO2", .3]] }).basis === "model" && at("x", 5, {}, far) === null, "a computed planet");
near(part(at("earth", 5, {}, { then: { pressurePa: 1e5, gases: [["CO₂", .9], ["N₂", .1]] } }), "CO₂"), .9, 1e-9, "another age"); is(at("earth", 5, {}, { then: { pressurePa: 1e5, gases: null } }) === null, "an age without a word");
const giant = at("g", 0, { dive: { pressurePa: 1e5, basis: "computed" } }, { ...far, id: "g", radiusKm: 7e4, atlas: null, pressurePa: null }, { strata: { helium: .15, methane: .002 } }); near(part(giant, "H₂"), .848, 1e-9, "a red giant"); is(giant.basis === "model", "nobody was there");
is(G.read({ state: () => ({ atmosphere: { gases: [["Ar", 2], ["He", 2]] } }) }, far, null).gases[0][1] === .5, "own answer");
is(G.part(.965) === "96,5 %" && G.part(.7808) === "78 %" && G.part(.0093) === "0,93 %" && G.part(.99996) === "99,9 %" && G.part(1) === "100 %" && G.part(1e-6) === "следы", "digits");
"""


def main():
    keys = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", PAGE.read_text(encoding="utf-8")))
    assert len(keys) == 29, (len(keys), sorted(keys))
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = dict((json.loads(k), json.loads(v)) for k, v in re.findall(r'^("(?:[^"\\]|\\.)*"):("(?:[^"\\]|\\.)*")', lang.read_text(encoding="utf-8"), re.M))
        assert not keys - set(have), (lang.name, sorted(keys - set(have)))
    for page in ("examples/atlas/index.html", "examples/site/index.html"):
        text = (ROOT / page).read_text(encoding="utf-8")
        assert -1 < text.index("manometer.js") < text.index("gases.js") < text.index("thermometer.js"), page
    node = shutil.which("node")
    if not node:
        print("words checked; the numbers need node")
        return 77
    subprocess.run([node, "-e", LOGIC, *map(str, (PAGE, PAGE.with_name("climate.js"), PAGE.with_name("thermometer.js"), PAGE.with_name("manometer.js"), ROOT / "examples/solar/bodies.json"))], check=True)
    print("words in every language, the shares hold")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
