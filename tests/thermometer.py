"""The thermometer of the site (examples/atlas/thermometer.js): its words in every language and its numbers against known places.

    python3 tests/thermometer.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "examples/atlas/thermometer.js"
LOGIC = """
globalThis.window = globalThis; globalThis.atob = globalThis.atob || (s => Buffer.from(s, "base64").toString("binary"));
require("vm").runInThisContext(require("fs").readFileSync(process.argv[2], "utf8")); const H = require(process.argv[1]);
const near = (a, b, e, what) => { if (!(Math.abs(a - b) <= e)) { console.error(what, a, b); process.exit(1); } };
const RAD = Math.PI / 180, dir = (la, lo) => [Math.cos(la * RAD) * Math.cos(lo * RAD), Math.sin(la * RAD), -Math.cos(la * RAD) * Math.sin(lo * RAD)];
const at = (lat, lon, altitude, sun, s = {}, v = {}) => ({ sunDir: sun, cam: { dir: dir(lat, lon) }, ...v, state: () => ({ lat, lon, altitude, ground: 0, orbit: false, ...s }) });
// The Earth against climate normals of the 24 hours (Concordia in July: ERA5's own, the station has -65, a known warm error of ERA5 there): x is the season, the year's mean is the mean of the hours.
const day = (lat, lon, x, z) => { let t = 0; for (let h = 0; h < 24; h += 6) t += H.earth(lat, lon, x, h, z, z).near / 4; return t; };
near(day(55.75, 37.6, 1, 150), 18.5, 2.5, "Moscow in July"); near(day(55.75, 37.6, -1, 150), -7, 3, "Moscow in January"); near(day(1.35, 103.8, 0, 10), 27.5, 1.5, "Singapore"); near(day(-75.1, 123.3, 1, 3230), -58.8, 2, "Concordia in July"); near(day(-75.1, 123.3, -1, 3230), -31, 6, "Concordia in January"); near(day(24.7, 46.7, 1, 610), 36, 3, "Riyadh in July");
const noon = H.earth(24.7, 46.7, 0, 15, 610, 610).near, night = H.earth(24.7, 46.7, 0, 4, 610, 610).near; if (!(noon - night > 6 && noon - night < 18)) throw new Error("desert, day and night " + [noon, night]);
near(H.earth(45, 10, 0, 12, 0, 11000).c, -56, 5, "a flight at 11 km"); near(H.earth(0, 100, 0, 12, 0, 17000).c, -78, 6, "tropical tropopause"); near(H.earth(45, 10, 0, 12, 0, 50000).c, -2.5, 1, "stratopause"); near(H.earth(28, 86.9, 1, 12, 8800, 8800).near, -19, 7, "Everest in summer");
let was; for (let z = 0; z < 99000; z += 100) { const c = H.earth(50, 30, .3, 9, 120, z).c; if (was !== undefined && Math.abs(c - was) > 1.6) throw new Error("a jump at " + z); was = c; }
// An invented world: the place in its season where the scene knows it, the planet's mean from afar.
const aera = { id: "life-aera", kind: "planet", meanC: 23, gravity: .58, pressurePa: 220000 }, snowed = up => H.read(at(-67.4, 15.5, up, dir(12, 0), {}, { year: { ls: 90, tilt: 18 }, weather: up < 6e4 ? { temperatureC: -9 } : null }), aera);
near(snowed(3).c, -9, 1e-6, "a river in winter"); if (snowed(3).kind !== "near" || snowed(3).basis !== "model") throw new Error("winter " + JSON.stringify(snowed(3))); near(snowed(5000).c, -9 - 6.5 * .58 * 5, .1, "over it"); near(snowed(3e6).c, 23, 1e-6, "from space");
// A planet of the atlas has a map of its warm month, yet near the ground the scene's number is told: snow and plants go by the same one.
const cat = { id: "toi", kind: "planet", atlas: true, meanC: 14, minC: -50, maxC: 32, gravity: 1 }, g_ = { warmC: [-50, 32], surfaceC: 14, tiltDeg: 20, dayHours: 24, pressurePa: 101325, gravityG: 1, star: { fluxEarth: 1 }, air: {} };
near(H.read(at(-45, 127, 14, dir(0, 127), {}, { g: g_, weather: { temperatureC: 5.4, local: true } }), cat).c, 5.4, 1e-6, "the scene's own number");
// Words change with the height, not the place: ground from space, air on the way, air near the ground.
const E = { id: "earth", kind: "planet" }, sun = dir(0, 0); if (H.read(at(10, 0, 3e6, sun), E).kind !== "below" || H.read(at(10, 0, 9000, sun), E).kind !== "air" || H.read(at(10, 0, 3, sun), E).kind !== "near") throw new Error("kinds");
near(H.read(at(10, 0, 3, sun), { ...E, shift: 7 }).c - H.read(at(10, 0, 3, sun), E).c, 7, 1e-6, "another age");
// Without air: noon and night of the Moon (Diviner: 387-397 K and 95 K at the equator), a cold pole, no step at sunset; sunrise is steep there, tens of degrees in two hours.
const moon = { id: "moon", kind: "moon", minC: -173, meanC: -20, maxC: 127 }, M = (lat, lon) => H.read(at(lat, lon, 100, sun), moon).c; near(M(0, 0), 121, 8, "lunar noon"); near(M(0, -91), -173, 12, "before the lunar dawn"); near(M(0, 180), -165, 10, "lunar midnight"); if (M(85, 0) > -40) throw new Error("lunar pole " + M(85, 0));
for (const lat of [0, 40, 70]) for (let o = -180; o < 180; o++) if (Math.abs(M(lat, o + 1) - M(lat, o)) > 55) throw new Error("a step in the lunar day " + [lat, o, M(lat, o), M(lat, o + 1)]);
const mars = { id: "mars", kind: "planet", minC: -153, meanC: -63, maxC: 20 }, R = (lat, lon) => H.read(at(lat, lon, 2, sun), mars).c; near(R(-5, 15), -12, 10, "Gale in the afternoon"); near(R(-5, -95), -80, 8, "Gale before dawn");
near(H.read(at(0, 0, 50000, sun), { id: "venus", kind: "planet" }).c, 75, 1, "Venus at 50 km"); near(H.read(at(0, 0, 1, sun, { ground: 10000 }), { id: "venus", kind: "planet" }).c, 385, 2, "Maxwell Montes");
near(H.read(at(0, 0, 9, sun), { id: "pan", kind: "moon", au: 9.54 }).c, -185, 3, "a small moon of Saturn");
// The model's planet: the year's mean of the map is the planet's; a source with its own thermometer is believed.
const flat = H.field(new Float32Array(64 * 32).fill(20), 64, 32, 10), g = { warmC: [0, 30], surfaceC: 10, tiltDeg: 20, dayHours: 24, pressurePa: 101325, gravityG: 1, star: { fluxEarth: 1 } }; near(flat.over, 10, 1e-4, "warm month over the year"); near(H.computed(g, flat, 0, 0, 0, 14, 0, 0).near, 25, .5, "equator, afternoon"); if (H.computed(g, flat, 0, 0, 0, 14, 0, 9000).c > -20) throw new Error("no cold above");
if (H.computed(g, flat, 60, 0, 20, 12, 0, 0).near <= H.computed(g, flat, 60, 0, -20, 12, 0, 0).near) throw new Error("summer in the north"); if (H.computed(g, flat, -60, 0, 20, 12, 0, 0).near >= H.computed(g, flat, -60, 0, -20, 12, 0, 0).near) throw new Error("summer in the south");
// The Earth of another age has its own warm lands: today's climate of the same parallel does not reach there.
const then = { climate: { g: { ...g, warmC: [0, 40], surfaceC: 24 }, warm: { w: 64, h: 32, t: new Float32Array(64 * 32).fill(26) } } }, old = H.read(at(70, 90, 3, sun, {}, then), E); near(old.c, 26, 9, "a warm age near the pole"); if (old.kind !== "near" || old.basis !== "model") throw new Error("whose climate"); if (H.read(at(70, 90, 3, sun), E).c > 5) throw new Error("and today's");
if (H.read({ state: () => ({ temperature: { c: 5, kind: "air", basis: "model" } }) }, E).c !== 5) throw new Error("own answer"); if (H.read(at(0, 0, -20, sun, { dive: { depthM: 20, temperatureC: 26, basis: "computed" } }), E).kind !== "water") throw new Error("water");
for (const [set, basis] of [["solar", "distance"], ["far", "starward"]]) { const b = H.read(at(0, 0, 2, sun), { id: "x", kind: "planet", set, au: 1 }); if (!b || b.basis !== basis) throw new Error("whose star it is, " + set + " " + JSON.stringify(b)); }
const deep = H.read(at(18, 0, -132000, sun, { dive: { pressurePa: 2.2e6, temperatureC: 153, windMs: 170, basis: "measured" } }), { id: "jupiter", kind: "planet", radiusKm: 69911, meanC: -108 }); if (deep.kind !== "gas" || deep.c !== 153 || deep.basis !== "probe") throw new Error("inside Jupiter " + JSON.stringify(deep));
// The AIVERSE scene has no stage and names the place under its star.
near(H.read({ state: () => ({ lat: 0, lon: 90, altitude: 100, sun: { lat: 0, lon: 90 } }) }, moon).c, M(0, 0), 1e-6, "noon in the scene"); near(H.read({ state: () => ({ lat: 0, lon: 90, altitude: 100, sun: { lat: 0, lon: -90 } }) }, moon).c, M(0, 180), 1e-6, "midnight in the scene");
const lander = q => H.read({ state: () => ({ lat: 0, lon: 0, altitude: 8, ground: 0, craft: "venera-13", ...q }) }, { id: "venus", kind: "planet" }); near(lander({ height: 6 }).c, 462, 1, "beside a lander"); near(lander({ height: 5e4 }).c, 75, 1, "beside a balloon"); if (lander({})) throw new Error("the way to a craft is no height");
for (const w of [{ kind: "belt" }, { kind: "craft" }]) if (H.read(at(0, 0, 5, sun), w)) throw new Error("nothing to measure");
// A star is not a ground: its own words and a scale from zero, also for the one beside a black hole.
for (const kind of ["star", "companion"]) { const s = H.read(at(0, 0, 5e8, sun), { id: "x", kind, meanC: 30827 }); if (s.kind !== "star" || s.basis !== "light" || s.range[0] !== 0 || s.range[1] !== 40000) throw new Error("star " + JSON.stringify(s)); }
// The date tells the season, not the star that a scene has put higher for its light: the Alps in December and in June, 2311 m.
const alps = ls => H.read({ year: { ls, tilt: 23.44 }, state: () => ({ lat: 45.9, lon: 7.3, altitude: 3, ground: 2311, sun: { lat: 23, lon: 7.3 } }) }, E).c; near(alps(271), -6, 3, "the Alps in December"); near(alps(110), 12, 3, "the Alps in July"); if (alps(180) - alps(0) < 5) throw new Error("autumn is warmer than spring");
const r = H.widen([-250, 50], 740); if (r[1] !== 1000) throw new Error("scale " + r);
"""


def main():
    keys = set(re.findall(r"'([А-Яа-яё][^'\n]*)'", PAGE.read_text(encoding="utf-8")))
    assert len(keys) == 18, sorted(keys)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = {json.loads(k) for k in re.findall(r'^("(?:[^"\\]|\\.)*"):"', lang.read_text(encoding="utf-8"), re.M)}
        assert not keys - have, (lang.name, sorted(keys - have))
    node = shutil.which("node")
    if not node:
        print("words checked; the numbers need node")
        return 77
    subprocess.run([node, "-e", LOGIC, str(PAGE), str(PAGE.with_name("climate.js"))], check=True)
    print("words in every language, the numbers hold")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
