"""The manometer of the site (examples/atlas/manometer.js): its words in every language and its numbers against known places.

    python3 tests/manometer.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "examples/atlas/manometer.js"
LOGIC = """
globalThis.window = globalThis; globalThis.atob = globalThis.atob || (s => Buffer.from(s, "base64").toString("binary"));
const [, page, climate, heat, bodies] = process.argv; require("vm").runInThisContext(require("fs").readFileSync(climate, "utf8")); const H = require(heat), M = require(page);
const near = (a, b, share, what) => { if (!(Math.abs(a / b - 1) <= share)) { console.error(what, a, b); process.exit(1); } }, is = (ok, what) => { if (!ok) { console.error(what); process.exit(1); } };
const W = Object.fromEntries(JSON.parse(require("fs").readFileSync(bodies, "utf8")).bodies.map(b => { const f = b.facts || {}, t = f.temperatureC || []; return [b.id, { id: b.id, kind: b.kind, gravity: f.gravityMs2 && f.gravityMs2 / 9.80665, radiusKm: f.radiusKm, meanC: t[1], pressurePa: f.pressurePa, gases: (b.air || []).map(g => [g.gas, g.share]) }]; }));
const at = (id, altitude, s = {}, w = {}) => M.read({ state: () => ({ lat: 45, lon: 10, altitude, ground: 0, ...s }) }, { ...W[id], ...w }), pa = (...a) => at(...a).pa;
// The Earth: U.S. Standard Atmosphere 1976, the yearly mean on Everest (337 hPa, West 1999), the shore of the Dead Sea (about 1060 hPa).
near(pa("earth", 2), 101325, .001, "the sea"); near(pa("earth", 5500), 50500, .03, "5.5 km"); near(pa("earth", 11000), 22600, .03, "11 km"); near(pa("earth", 20000), 5530, .05, "20 km"); near(pa("earth", 50000), 79.8, .08, "50 km"); near(pa("earth", 80000), 1.05, .15, "80 km");
near(pa("earth", 0, { ground: 8849, lat: 28, lon: 86.9 }), 33700, .02, "Everest"); near(pa("earth", 1, { ground: -430, lat: 31.5, lon: 35.5 }), 106500, .01, "the Dead Sea");
// Probes: VIRA for Venus, Huygens at the tropopause of Titan (115 hPa), the plain of Hellas and the top of Olympus Mons.
near(pa("venus", 50000), 106600, .03, "Venus, 50 km"); near(pa("venus", 70000), 3690, .05, "Venus, 70 km"); near(pa("titan", 44000), 11500, .06, "Titan, 44 km"); near(pa("mars", 0, { ground: -7150 }), 1155, .08, "Hellas"); near(pa("mars", 0, { ground: 21200 }), 72, .35, "Olympus Mons");
// It only falls on the way up, with no step but the end of the air, and the ground's own mark stays.
for (const id of ["earth", "venus", "mars", "titan", "pluto", "triton"]) { let was = Infinity; for (let z = 0; z < 6e5; z += 2500) { const r = at(id, z); is(r.pa <= was && !(was < Infinity && was > 1 && r.pa < was / 3), id + " at " + z); was = r.pa; } const top = at(id, 6e5); is(top.kind === "out" && top.pa === 0 && top.ground > .9, id + " from space"); }
for (const id of ["moon", "mercury", "io", "phobos", "rhea"]) { const r = at(id, 5); is(r.kind === "none" && M.amount(r.pa) === "вакуум", id); } is(at("moon", 5).basis === "mean" && at("phobos", 5).basis === "weight", "who measured"); is(!at("sun", 5) && !at("iss", 5) && !at("saturn", 5, { rings: true }), "nothing to say");
// Beside a craft: a lander stands in the air of its ground, a station flies above the air, a viewer that knows no height says nothing.
const lander = at("venus", 8, { craft: "venera-13", height: 6 }), station = at("earth", 60, { craft: "iss", height: 420000 }); near(lander.pa, 9.2e6, .01, "Venera"); is(lander.kind === "near" && station.kind === "out" && station.ground > 1e5 && !at("venus", 8, { craft: "venera-13" }), "beside a craft");
// Water, the inside of a giant and a source with its own gauge are believed; another age has another air; an age without a known air says nothing.
const deep = at("earth", -10900, { dive: { depthM: 10900, pressurePa: 1.12e8, basis: "computed" } }); is(deep.kind === "water" && deep.basis === "depth" && M.amount(deep.pa) === "1\\u00a0100 атм", "the Mariana Trench " + M.amount(deep.pa));
is(at("jupiter", -1.3e5, { dive: { pressurePa: 2.2e6, basis: "measured" } }).basis === "probe", "Galileo's probe"); near(pa("jupiter", 0), 1e5, .001, "one bar"); is(M.read({ state: () => ({ pressure: { pa: 5, basis: "model" } }) }, W.earth).pa === 5, "own answer");
near(pa("earth", 1, {}, { then: { pressurePa: 5e4 } }), 5e4, .001, "another age"); is(at("earth", 1, {}, { then: { pressurePa: null } }) === null, "an unknown air");
// A planet of the model: from its globe.json or, where the scene gives none, from the card's own numbers.
const g = { pressurePa: 2e5, gravityG: 1.2, surfaceC: 10, air: { molarMg: 29000 }, star: { fluxEarth: .8 } }, far = { id: "x", kind: "planet", atlas: {}, gravity: 1.2, radiusKm: 7500, meanC: 10, pressurePa: 2e5, gases: [["N₂", 1]] }, two = M.read({ g, state: () => ({ altitude: 5000, ground: 0 }) }, far), one = M.read({ state: () => ({ altitude: 5000 }) }, far); near(two.pa, one.pa, .08, "card and globe"); is(two.basis === "model" && one.basis === "model", "the model's");
// The dial: the Earth on top, a vacuum on the left stop, all deeper and higher in between.
is(M.turn(0) === -135 && Math.abs(M.turn(101325)) < 1e-9 && M.turn(9.2e6) > 60 && M.turn(9.2e6) < 70 && M.turn(1e13, true) > 134 && M.wide(4e12) && !M.wide(1.2e8), "the hand");
is(M.times(101325) === "как на Земле у моря" && M.times(5 * 101325).startsWith("в 5 раз больше") && M.times(101325 / 3).startsWith("в 3 раза меньше") && M.times(1.5 * 101325).startsWith("в 1,5 раза больше") && M.times(12 * 101325).startsWith("в 12 раз ") && M.times(22 * 101325).startsWith("в 22 раза "), "words " + M.times(12 * 101325)); is(M.amount(636) === "640 Па" && M.amount(9.2e6) === "91 атм", "units");
"""


def main():
    keys = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", PAGE.read_text(encoding="utf-8")))
    assert len(keys) == 18, (len(keys), sorted(keys))
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = dict((json.loads(k), json.loads(v)) for k, v in re.findall(r'^("(?:[^"\\]|\\.)*"):("(?:[^"\\]|\\.)*")', lang.read_text(encoding="utf-8"), re.M))
        assert not keys - set(have), (lang.name, sorted(keys - set(have)))
        assert all("{" in have[k] for k in keys if "{" in k), (lang.name, "a number is lost")
    node = shutil.which("node")
    if not node:
        print("words checked; the numbers need node")
        return 77
    subprocess.run([node, "-e", LOGIC, str(PAGE), str(PAGE.with_name("climate.js")), str(PAGE.with_name("thermometer.js")), str(ROOT / "examples/solar/bodies.json")], check=True)
    print("words in every language, the numbers hold")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
