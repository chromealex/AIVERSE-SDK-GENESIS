"""The sound of the site (examples/site/sound.js): its words in every language, its files, and what it says and plays where.

    python3 tests/sound.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "examples/site"
LOGIC = r"""
const S = require(process.argv[1]), bodies = JSON.parse(require("fs").readFileSync(process.argv[2])).bodies;
let bad = 0; const ok = (x, what) => { if (!x) { bad = 1; console.error("wrong:", what); } }, about = (a, b, part, what) => ok(Math.abs(a / b - 1) < part, `${what}: ${a}, not ${b}`);
const world = id => { const b = bodies.find(x => x.id === id), f = b.facts || {}; return { id, kind: b.kind, parent: b.parent === "sun" ? null : b.parent, set: "solar", radiusKm: f.radiusKm, gravity: f.gravityMs2 / 9.80665, pressurePa: f.pressurePa, meanC: (f.temperatureC || [])[1], gases: (b.air || []).map(g => [g.gas, g.share]) }; };
const far = { id: "far", set: "far", kind: "planet", radiusKm: 10000, gravity: 2.3, pressurePa: 5.5e5, meanC: 44, gases: [["N₂", 1]], starK: 5757, starL: 1.2, starM: 1.04, atlas: { environment: { oceanPermille: 900 } } }, dwarf = { ...far, starK: 2566, starL: 5.53e-4, starM: .0898, pressurePa: 3 };
// The air: measured speeds of sound (Perseverance: about 240 m/s; Huygens: 195 m/s) and the wind of Mars, silent above some hundreds of hertz.
about(S.air(world("earth")).speed, 340, .01, "speed of sound on the Earth"); about(S.air(world("mars")).speed, 240, .06, "on Mars"); about(S.air(world("titan")).speed, 195, .04, "on Titan");
const mars = S.wind(S.air(world("mars")), 7); ok(mars.cut > 100 && mars.cut < 600, "the wind of Mars ends at " + mars.cut); ok(mars.db < -20, "the wind of Mars is quiet"); about(1 + S.wind(S.air(world("earth")), 5).db, 1, .2, "the Earth is the measure");
about(S.star(world("sun")).tones.length, 52, 1e-9, "tones of the Sun"); const same = S.star({ ...far, starK: 5772, starL: 1, starM: 1 }); about(same.peak, 3090, .01, "a star like the Sun");
about(same.tones.filter(t => t[1] === 0).sort((a, b) => Math.abs(a[0] - 3090) - Math.abs(b[0] - 3090))[0][0], 3033.8, .025, "its tone");
// What sounds where, and under which label.
const is = (w, s, kind, key) => { const p = S.pick(w, s); ok(p.kind === kind && (!key || p.key === key), `${w.id} ${JSON.stringify(s)}: ${p.kind} ${p.key}, not ${kind} ${key || ""}`); ok(p.title && p.text && S.KINDS[p.kind], w.id + " has no words"); ok(!/[{}]|NaN|undefined|Infinity/.test(p.text), p.text);
  ok((kind === "none") === !p.layers.length, w.id + ": silence plays nothing"); for (const l of p.layers) { ok(l.gain > 0 && l.gain < 1.7, w.id + " gain " + l.gain); if (l.file) ok(p.credit && p.link, w.id + " without a source"); } return p; };
const up = { orbit: true, altitude: 1e8 }, low = { altitude: 2, sea: false };
is(world("sun"), up, "data", "star"); is(world("earth"), up, "none"); is(world("jupiter"), up, "data", "jupiter"); is(world("io"), up, "data", "jupiter"); is(world("titan"), up, "data", "saturn");
is(world("mars"), up, "none"); is(world("mars"), low, "record", "mars-wind"); ok(S.pick(world("mars"), low, "mars-rover").key === "mars-rover", "the choice on Mars");
is(world("venus"), low, "model", "wind"); is(world("titan"), low, "model", "wind"); is(world("earth"), low, "model", "wind"); is(world("earth"), { altitude: 2, sea: true }, "model", "sea"); is(world("earth"), { altitude: -40, dive: { depthM: 40, pressurePa: 5e5 } }, "model", "deep");
// The Earth's radio only beside a satellite, fainter with every step away; other worlds quietly.
const iss = { id: "iss", kind: "craft", parent: "earth", set: "solar" }, loud = d => { const p = S.pick(world("earth"), { orbit: false, altitude: 4.2e5, craft: d }); return p.layers.length ? p.layers[0].gain : 0; };
is(iss, { orbit: true, altitude: 480, distance: 480 }, "data", "earth"); is(world("earth"), { orbit: false, altitude: 4.2e5, craft: 60 }, "data", "earth"); is(world("earth"), { orbit: false, altitude: 4.2e5 }, "none");
let was = loud(10); ok(was === loud(900) && was < .5, "beside a satellite " + was); for (const d of [2e3, 1e4, 4e4, 7e4]) { const k = loud(d); ok(k < was && k > 0, "fades at " + d); was = k; } ok(was < .05 && loud(1.2e5) === 0, "gone far off: " + was);
for (const id of ["sun", "jupiter", "saturn", "io", "titan"]) ok(S.pick(world(id), up).layers[0].gain < .5, id + " is a quiet background");
// The same from both viewers: the common scene gives the distance to a craft as the altitude, the older one has craft as guests.
const scene = (craft, distance, altitude) => S.place({ engine: true, state: () => ({ craft, distance, altitude: craft ? distance : altitude, orbit: false }), view: { state: () => ({ craft, distance, altitude }) } });
ok(S.pick(world("earth"), scene("hubble", 40, 5.4e5)).key === "earth", "scene: beside Hubble"); ok(S.pick(world("earth"), scene(null, 5e5, 5e5)).kind === "none", "scene: empty orbit"); ok(S.pick(world("earth"), scene("flight-4ca7b5", 90, 1.1e4)).key === "wind", "scene: beside an airliner");
ok(S.pick(world("mars"), scene("odyssey", 12, 4e5)).kind === "none", "scene: beside an orbiter of Mars"); ok(S.pick(world("mars"), scene("curiosity", 8, 2)).kind === "record", "scene: beside a rover");
const guest = (held, dist) => { const v = { state: () => ({ orbit: false, altitude: 5e5 }) }; v.live = { cam: { dist }, guest: { held, unit: 1 } }; return S.pick(world("earth"), S.place(v)); };
ok(guest({ group: "orbit" }, 30).key === "earth" && guest({ group: "orbit" }, 4e5).kind === "none" && guest(null, 30).kind === "none", "the older viewer: a guest in orbit");
is(world("moon"), up, "none"); is(world("moon"), low, "none"); is(world("io"), low, "none"); is(world("triton"), low, "none"); is(world("jupiter"), { altitude: -5e4, dive: { pressurePa: 3e5, temperatureC: -40, windMs: 100 } }, "model", "dive");
is(far, up, "model"); is(far, { altitude: 2, sea: true }, "model", "sea"); is(far, { altitude: 2, mire: 1 }, "model", "bog"); is(far, { altitude: 500, mire: 1 }, "model", "wind"); is(dwarf, up, "model"); is(dwarf, low, "none"); for (const b of bodies) is(world(b.id), up, S.pick(world(b.id), up).kind);
// Weather: rain over the wind, softer from above, none in snow; thunder keeps the speed of sound at hand; a storm of dust or acid that never lands brings no rain.
const wet = (o, id = "earth", s = low) => S.pick(world(id), { ...s, weather: { kind: "water", fall: .6, mmH: 4, snow: 0, storm: 0, wind: 8, ...o } }), drip = p => (p.layers.find(l => l.make === "rain") || { gain: 0 }).gain;
ok(wet({}).key === "wind:rain" && wet({ storm: .8 }).key === "wind:storm" && drip(wet({ mmH: 20 })) > drip(wet({ mmH: 1 })), "rain and storm"); ok(drip(wet({}, "earth", { altitude: 900 })) < .5 * drip(wet({})), "rain from above");
ok(drip(wet({ snow: 1 })) === 0 && drip(wet({ kind: "acid" }, "venus")) === 0 && wet({ kind: "dust", fall: 0 }, "mars").kind === "record", "no rain there"); ok(wet({ kind: "methane" }, "titan").layers.find(l => l.make === "rain").with.low > 1, "drops of methane are lower"); about(wet({ storm: 1 }).speed, 340, .01, "for the thunder");
for (const km of [.3, 2, 14]) { const x = S.make.thunder({ km, speed: 340 }); let top = 0; for (const v of x) top = Math.max(top, Math.abs(v)); ok(top > .5 && top <= .9 && x.length < 45 * S.RATE && Math.abs(x[x.length - 1]) < .02, "thunder at " + km); }
// Voices of animals: the larger the lower, lower in dense air, higher rings in fast gas, weaker, duller and later from afar; the sum is finite and shuts without a click.
{ const e = S.air(world("earth")), beast = (mass, length, o) => ({ mass, length, distance: 20, side: 0, force: 1, seconds: 1.4, mouth: true, ...o }), big = S.voice(beast(8000, 8), e), cat = S.voice(beast(190, 2.4), e), hare = S.voice(beast(3, .5), e);
  ok(big.hz < cat.hz && cat.hz < hare.hz && big.db > cat.db && cat.db > hare.db, "the larger the lower and louder"); about(S.voice(beast(100, 1.8), e).hz, 600 * 100 ** -.4 * 1.25, .01, "a deer roars"); ok(S.voice(beast(100, 1.8), { ...e, rho: e.rho * 5 }).hz < .9 * S.voice(beast(100, 1.8), e).hz, "dense air");
  const at = d => S.carried(beast(190, 2.4, { distance: d }), e); ok(at(5).gain > 3 * at(80).gain && at(80).low < at(5).low, "from afar"); about(at(340).late, 1, .02, "a second for 340 m"); ok(at(3).gain < 1.6, "not too loud");
  for (const mouth of [true, false]) for (const c of [beast(9000, 8.2), beast(190, 2.4), beast(.4, .3, { force: .35, seconds: .5 })]) { const v = S.voice(c, e), x = S.make.cry({ ...v, seconds: c.seconds, rough: 1, mouth }); let top = 0, sum = 0; for (const s of x) { top = Math.max(top, Math.abs(s)); sum += s * s; } const rms = Math.sqrt(sum / x.length);
    ok(top > .5 && top <= .81 && rms > .04 && Math.abs(x[0]) < .05 && Math.abs(x[x.length - 1]) < .01, `a call of ${c.mass} kg, mouth ${mouth}: top ${top}, rms ${rms}`);
    if (mouth) { const r = Math.exp(-2 * Math.PI * 250 / S.RATE); let y = 0, was = 0, high = 0; for (const s of x) { y = r * (y + s - was); was = s; high += y * y; } ok(high / sum > .25, `a small speaker plays a call of ${c.mass} kg: ${high / sum}`); } } }
// A settlement: every blow is finite, as loud as it may be and shut without a click; a word of a child is higher than that of a grown one; loops go round; far away nothing goes on.
{ const e = S.air(world("earth")), b = (sort, o) => S.heard({ sort, distance: 6, side: 0, force: 1, pitch: .5, tall: 1.7, ...o }, e); for (const sort of ["hammer", "tool", "spade", "word", "knock", "hum"]) { const h = b(sort), x = S.make.blow({ sort, hz: h.hz, rings: h.rings }); let top = 0; for (const v of x) top = Math.max(top, Math.abs(v)); ok(top > .5 && top <= .81 && Math.abs(x[x.length - 1]) < .02, `${sort}: top ${top}`); ok(h.gain > 3 * b(sort, { distance: 90 }).gain, sort + " from afar"); }
  ok(b("word", { tall: 1 }).hz > 1.4 * b("word").hz, "a child speaks higher"); for (const k of ["hearth", "roll", "drive"]) { const x = S.make[k]({}); let sum = 0; for (const v of x) sum += v * v; ok(Math.abs(Math.sqrt(sum / x.length) - .075) < .02 && Math.abs(x[0] - x[x.length - 1]) < .3, k + " goes round"); }
  ok(S.homely({ fire: 0, wheels: .001, engines: 0 }).length === 0 && S.homely({ fire: 1, wheels: 0, engines: 0 })[0].make === "hearth", "what goes on"); }
// Miller's planet: a knock a day of the Earth, by the clocks of the page (61888 times), louder as the great wave comes; whole knocks in a loop.
const mill = m => S.pick({ id: "film-miller", radiusKm: 7008, gravity: 1.3, pressurePa: 110000, gases: [["N₂", .8], ["O₂", .2]], meanC: 11 }, { altitude: 30, sea: true, wave: { metres: m, times: 1, spin: 1 - 1.3e-14 } }), knock = p => p.layers.find(l => l.make === "tick"); about(knock(mill(9000)).with.period, 86400 / 61888, .001, "a knock a day");
ok(mill(9000).kind === "model" && knock(mill(1500)).gain > 1.5 * knock(mill(9000)).gain && knock(mill(9000)).gain > 1.5 * knock(mill(2e5)).gain && knock(mill(-9000)).gain < knock(mill(9000)).gain, "louder as the wave comes"); { const x = S.make.tick(knock(mill(1)).with), n = x.length / S.RATE / (86400 / 61888); about(n, 16, 1e-3, "whole knocks"); ok(Math.abs(x[x.length - 1]) < 1e-3, "quiet at the seam"); }
// Black holes: one at rest rings at 12.07 kHz over its mass, all of the list land where people hear; one who falls hears it lower, half at the horizon.
const list = require("fs").existsSync(process.argv[3]) ? JSON.parse(require("fs").readFileSync(process.argv[3])).holes : [["sgr-a", 4.297e6], ["m87", 6.5e9], ["cen-a", 5.5e7], ["m31", 1.4e8], ["ton-618", 4.07e10], ["cyg-x-1", 21.2], ["gaia-bh13", 6.03], ["gaia-bh15", 37.4]].map(([id, massSun]) => ({ id, massSun, gas: "hot" }));
const holes = list.map(h => ({ id: h.id, kind: "hole", set: "holes", massSun: h.massSun, gas: h.gas })), space = { orbit: true, altitude: 1e9 };
about(S.hole({ massSun: 62 }).hz, 194.7, .01, "ring of 62 suns"); for (const h of holes) { const q = S.hole(h); ok(q.hz > 80 && q.hz < 3000, h.id + " rings at " + q.hz); is(h, space, ...(h.id === "perseus-a" ? ["data", "perseus"] : h.id === "gw150914" ? ["data", "gw150914"] : ["model", "hole:" + h.id])); }
// Two of them were heard: the recording first, the calculated ring by choice and on the way down.
for (const [id, massSun, name] of [["perseus-a", 8e8, "perseus"], ["gw150914", 63, "gw150914"]]) { const h = { id, kind: "hole", set: "holes", massSun, gas: "none" }; ok(is(h, space, "data", name).choices.length === 2, id + " has two sounds");
  ok(S.pick(h, space, "hole:" + id).kind === "model", id + " rings by choice"); is(h, { ...space, fall: { mode: "fall", r: 3, v: 0, dark: 0 } }, "model", "hole:" + id); const hz = S.hole(h).hz; ok(hz > 80 && hz < 3000, id + " rings at " + hz); }
about(S.caught({ r: 2, v: 0 }), .5, 1e-9, "falling through the horizon"); about(S.caught({ r: 4, v: Math.sqrt(.5) }), Math.SQRT2, 1e-9, "hanging"); ok(S.caught({ r: .1, v: 0 }) < .2, "inside it goes on down");
const drop = f => is(holes[0], { ...space, fall: f }, "model").layers[0]; ok(drop({ mode: "fall", r: 3, v: 0, dark: 0 }).rate < 1 && drop({ mode: "fall", r: 1, v: 0, dark: .1, inside: true }).rate < .5, "the fall"); ok(S.pick(holes[0], { ...space, fall: { mode: "fall", r: .05, v: 0, dark: 1, inside: true } }).layers[0].gain === 0, "silence at the centre"); ok(S.pick(holes[0], { ...space, fall: { mode: "hang", r: 2.00001, v: Math.sqrt(2 / 2.00001), dark: 0 } }).layers[0].gain === 0, "over the edge it is out of hearing");
is({ id: "mate", kind: "companion", set: "holes" }, space, "none");
{ const x = S.make.hole({ m: 9.6, busy: false }); let top = 0, sum = 0; for (const v of x) { top = Math.max(top, Math.abs(v)); sum += v * v; } ok(Math.abs(top - .8) < 1e-3 && sum > 0 && isFinite(sum), "knocks of a quiet hole"); }
// Neutron stars: every one that turns is heard in its true time, the page never calls it the Sun; so are a mate and a planet beside it.
const sky = S.pick({ id: "o", set: "far", kind: "star", starK: 4800, starL: 69, starM: 1.5 }, up); ok(sky.kind === "model" && sky.key === "star:o" && sky.title !== S.pick(world("sun"), up).title, "another star is not the Sun"); for (const [starK, R, starM] of [[2566, .12, .09], [4800, 12, 1.5], [4000, 40, 1.2], [3600, 400, 12]]) { const q = S.star({ set: "far", starK, starL: R * R * (starK / 5772) ** 4, starM }), hz = q.peak * 1e-6 * q.faster; ok(hz > 70 && hz < 9000, `a star of ${R} suns trembles at ${hz} Hz`); }
for (const q of JSON.parse(require("fs").readFileSync(process.argv[4])).neutrons) { const w = { id: q.id, set: "far", kind: "star", neutron: q, dead: "pulsar", starK: q.kelvin, radiusKm: 12 };
  if (!q.ms) { is(w, up, "none"); continue; } const l = is(w, up, "model", "pulsar:" + q.id).layers[0], x = S.make.pulsar(l.with), turns = x.length / S.RATE / (q.ms / 1e3); about(turns, Math.round(turns), 1e-4, q.id + " turns whole"); about(l.with.turn, q.ms / 1e3, 1e-9, q.id + " keeps its time");
  let sum = 0, top = 0; for (const v of x) { sum += v * v; top = Math.max(top, Math.abs(v)); } sum = Math.sqrt(sum / x.length); ok(sum > .02 && sum < .11 && top <= .951, `${q.id}: rms ${sum}, top ${top}`);
  if (q.mate) is({ id: q.mate.id, set: "far", kind: "star", beside: q, mate: q.mate, radiusKm: 9000 }, up, "model", "pulsar:" + (q.mate.ms ? q.mate.id : q.id)); for (const p of q.planets || []) is({ id: p.id, set: "far", kind: "planet", pulsar: q, starK: q.kelvin, radiusKm: 3000 }, up, "model", "pulsar:" + q.id); }
// Stars unlike the Sun: those that boil are heard, the dwarfs say why they are silent.
for (const q of JSON.parse(require("fs").readFileSync(process.argv[5])).suns) for (const b of q.bodies) { const small = b.radiusSun < .05 || b.massSun < .075, w = { id: b.id, set: "far", kind: "star", sun: q, member: b, starK: b.kelvin, starR: b.radiusSun, starL: b.radiusSun ** 2 * (b.kelvin / 5772) ** 4, starM: b.massSun, radiusKm: b.radiusSun * 695700 };
  is(w, up, small ? "none" : "model"); if (!small) { const v = S.star(w), hz = v.peak * 1e-6 * v.faster; ok(hz > 70 && hz < 9000, `${b.id} trembles at ${hz} Hz`); } }
// A launch place: each way has its own sound, late by the time it takes to come, and none where there is no air.
{ const w = { id: "x", kind: "planet", radiusKm: 5000, pressurePa: 9e4, meanC: 15, gravity: .6 }, at = (way, seconds, away, high = 0) => S.pick(w, { altitude: 50, start: { way, seconds, away, high } }, "");
  ok(at("thread", -500, 300).key === "start:thread" && at("river", -500, 300).layers.length === 2 && at("river", 20, 300).layers.length === 3, "a thread and a river hum by themselves"); ok(at("beam", 60, 300).key === "start:beam" && at("beam", 2000, 300).key !== "start:beam", "a bladder is heard while it is near");
  ok(at("rocket", 5, 3400).key !== "start:rocket" && at("rocket", 15, 3400).key === "start:rocket", "the roar comes late"); ok(at("rocket", 15, 9e4).key !== "start:rocket", "not from afar"); }
// The sums: finite, never clipped hard, as loud as each other, and the loop closes without a step.
for (const [n, w] of [["wind", { cut: 2900, u: 5 }], ["wind", { cut: 60, u: .35 }], ["wind", { cut: 6000, u: 90 }], ["waves", { period: 3.7, foam: 900 }], ["deep", {}], ["rain", { heavy: 1, low: 1 }], ["rain", { heavy: 64, low: 2.2 }], ["star", S.star(world("sun"))], ["star", S.star(dwarf)], ["hole", { m: 21.2, busy: true }], ["hole", { m: 40.7, busy: true }], ["hum", { hz: 68, rough: .5 }], ["hum", { hz: 125, rough: .15 }]]) {
  const x = S.make[n](w); let sum = 0, top = 0, jump = 0; for (let i = 0; i < x.length; i++) { sum += x[i] * x[i]; top = Math.max(top, Math.abs(x[i])); if (i) jump = Math.max(jump, Math.abs(x[i] - x[i - 1])); }
  const rms = Math.sqrt(sum / x.length); ok(rms > .02 && rms < .11 && top <= .951, `${n}: rms ${rms}, top ${top}`); ok(Math.abs(x[0] - x[x.length - 1]) <= jump, n + ": a click where the loop closes");
}
process.exit(bad);
"""


def main():
    text = (SITE / "sound.js").read_text(encoding="utf-8")
    keys = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", text))
    assert len(keys) > 40, len(keys)
    for code in ("en", "es", "pt", "fr", "de", "zh", "ja"):
        book = (SITE / f"sound/lang/{code}.js").read_text(encoding="utf-8")
        have = dict(json.loads("{" + book.split("{", 1)[1].rsplit("}", 1)[0] + "}"))
        assert not keys ^ set(have), (code, sorted(keys ^ set(have)))
        for k, v in have.items():
            assert set(re.findall(r"\{\w+\}", k)) == set(re.findall(r"\{\w+\}", v)), (code, k)
    files = set(re.findall(r"^  '?([\w-]+)'?:\{(?:cut:true,)?credit:", text, re.M))
    assert files == {f.stem for f in (SITE / "sound").glob("*.mp3")}, files
    credits = (SITE / "sound/CREDITS.md").read_text(encoding="utf-8")
    assert all(f"`{f}.mp3`" in credits for f in files)
    node = shutil.which("node")
    if not node:
        print("words and files checked; the rest needs node")
        return 77
    subprocess.run([node, "-e", LOGIC, str(SITE / "sound.js"), str(ROOT / "examples/solar/bodies.json"), str(ROOT / "examples/world/holes.json"), str(ROOT / "examples/world/neutrons.json"), str(ROOT / "examples/world/suns.json")], check=True)
    print("words in every language, every sound under its label")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
