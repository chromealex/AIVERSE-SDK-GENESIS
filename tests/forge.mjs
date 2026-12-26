// The tab «Собрать свою систему» without a page: examples/site/forge/orbits.js and system.js (docs/own-system.md).
import { createRequire } from 'module'; import { fileURLToPath } from 'url'; import path from 'path';
const here = path.join(path.dirname(fileURLToPath(import.meta.url)), '../examples/site/forge/'), need = createRequire(import.meta.url), O = need(here + 'orbits.js'), S = need(here + 'system.js'), L = need(here + 'moons.js'), A = need(here + 'life.js');
let bad = 0; const is = (ok, what) => { if (!ok) { bad++; console.log('FAIL', what); } }, near = (a, b, share, what) => is(Math.abs(a / b - 1) <= share, `${what}: ${a}, expected ${b}`);

// Stars, planets, moons against known values
near(O.star(1).light, 1, .01, 'light of the Sun'); is(O.star(1).kind === 'G2V' && O.star(.08).kind[0] === 'M' && O.star(30).kind[0] === 'O', 'classes');
near(O.star({ m: 1, age: 4.57 }).light, 1, .01, 'the Sun today'); is(O.star({ m: 1, age: .1 }).light < .75, 'the young Sun is fainter');
near(O.period(1, 1), 365.25, .001, 'year'); near(O.period(5.203, 1), 4333, .003, 'year of Jupiter');
const sun = S.clean({ v: 1, ...S.STARTS.sun }), [, , earth, , jupiter, saturn] = sun.planets;
near(S.moonDays(earth, earth.moons[0]), 27.32, .01, 'month'); near(S.moonDays(jupiter, jupiter.moons[0]), 1.769, .02, 'Io');
is(O.roche(earth) > 15000 && O.roche(earth) < 20000, 'Roche limit of the Earth'); is(O.leash(earth, 1) > 6e5 && O.leash(earth, 1) < 8e5, 'the farthest moon of the Earth');
is(O.made(1, 1) === 'rock' && O.made(317.8, 10.97) === 'gas' && O.made(3.2, 1.72) === 'water', 'what planets are made of');

// Rules that answer at once
const P = (m, a, more = {}) => ({ m, a, ...more }), of = (...planets) => S.clean({ v: 1, name: 'x', star: { m: 1 }, planets }), what = q => O.check(q).map(f => f.what).join();
is(!/burnt|ring|lost|cross|close|moons/.test(what(sun)), 'the Solar System holds: ' + what(sun)); is(what(of(P(1, .005))) === 'burnt', 'burnt');
is(what(of(P(1, 1, { moons: [{ r: 1000, a: 12000 }] }))) === 'ring', 'ring'); is(what(of(P(1, 1, { moons: [{ r: 1000, a: 9e5 }] }))) === 'lost', 'lost'); is(what(of(P(1, 1, { e: .4 }), P(1, 1.3))) === 'cross', 'crossing orbits');

// The pulls: a wide system holds and keeps its energy, a tight one falls apart
const run = (q, orbits) => { const it = O.future(q, { orbits }); for (let i = 0; i < 400 && !it.done && it.fate !== 'breaks'; i++) it.run(50); return it; };
const calm = O.future(sun, { orbits: 4000 }), e0 = calm.energy(); while (!calm.done) calm.run(50); is(calm.fate === 'holds', 'the Solar System after ' + calm.years + ' years'); near(calm.energy(), e0, 1e-4, 'energy');
is(run(of(P(300, 1, { f: 0 }), P(500, 1.25, { f: 2 }), P(300, 1.6, { f: 4 })), 1e5).fate !== 'holds', 'three giants side by side');

// Links and files
const same = (a, b) => a.planets.length === b.planets.length && a.planets.every((p, i) => ['m', 'r', 'a', 'e', 'water', 'air'].every(k => Math.abs(p[k] - b.planets[i][k]) <= 1e-3 * Math.abs(p[k])) && p.moons.length === b.planets[i].moons.length && p.n === b.planets[i].n);
for (const k of Object.keys(S.STARTS)) { const q = S.clean({ v: 1, ...S.STARTS[k] }), t = await S.encode(q); is(t.length < 1500 && /^[\w-]+$/.test(t), k + ': link of ' + t.length); is(same(q, await S.decode(t)), k + ': the link brings the same system'); }
let seed = 1; const dice = () => (seed = seed * 16807 % 2147483647) / 2147483647;
for (let i = 0; i < 300; i++) { const q = S.random(dice); is(JSON.stringify(S.clean(q)) === JSON.stringify(q), 'random system ' + i); is(q.planets.length >= 2 && !/burnt|ring|lost|cross|moons/.test(what(q)), 'random system ' + i + ': ' + what(q)); }
// Invented moons (moons.js): what is known comes out, and what comes out holds
const terra = { m: 1, r: 1, a: 1, e: 0, day: 24 }, jove = { m: 317.8, r: 10.97, a: 5.2, e: 0, day: 10 };
near(L.tides(terra, { r: 1737, a: 25000 }, 4.5) / 6371, 60.3, .03, 'the Moon where the tides have carried it'); is(L.faces({ m: .055, r: .383, a: .02 }, 1, 4.5) && !L.faces(terra, 1, 4.5), 'which planets show their star one side');
near(L.kneaded(jove, { r: 1822, a: 421800, e: .0041 }), 1, .02, 'heat of Io'); is(L.kneaded(jove, { r: 1561, a: 671100, e: .009 }) > .02 && L.kneaded(jove, { r: 2410, a: 1882700, e: .007 }) < .001, 'Europa is warmed, Callisto is not');
const count = { terra: 0, jove: 0, near: 0 }; for (let i = 0; i < 400; i++) for (const [k, p] of Object.entries({ terra, jove, near: { m: 1, r: 1, a: .05, e: 0, day: 24 } })) {
  const go = () => L.invent({ star: { m: k === 'near' ? .15 : 1, age: 4.5 }, planet: p, dice: L.dice(k + i) }), l = go(), far = O.leash(p, k === 'near' ? .15 : 1); count[k] += l.length;
  is(JSON.stringify(l) === JSON.stringify(go()), 'the same dice, the same moons'); is(l.every((o, j) => o.a > O.roche(p) && o.a < far && (!j || o.a > l[j - 1].a) && o.r >= 50 && o.r < p.r * 6371 * .45 && Object.values(o.tone).flat().every(v => v > 0 && v <= .85)), k + ' ' + i + ': a moon that cannot be');
}
is(count.terra > 300 && count.terra < 700 && count.jove > 800 && count.near === 0, 'how many moons: ' + JSON.stringify(count));
// What only some bodies have: kept, limited, carried by a link, asked of the model; a system without it is written down as before
const rich = S.clean({ v: 1, name: 'x', star: { m: 1 }, planets: [{ m: 1, a: 1, water: 1, air: 1000, tilt: 177, seed: 3, co2: 4e5, o2: 9e5, ch4: 9e5, cloud: .3, kept: 1, core: .6, so2: 5, nh3: 1, h2: 1, he: 1, ar: 1, h2o: 9, rock: 'rust', rise: 9, craters: 1, fire: 2.5, lock: 1, tip: 20, ringw: .4, moons: [{ r: 1500, a: 3e5, rho: 7000, e: .3, tip: 170, rock: 'constructor', craters: 0 }] }] }), [rp] = rich.planets, [rm] = rp.moons;
is(rp.tilt === 177 && rp.rise === 2 && !('craters' in rp) && !('ringd' in rp) && !('kept' in rp) && rp.core === .6 && rp.co2 + rp.o2 + rp.ch4 <= 1.001e6 && !('rock' in rm) && rm.craters === .3 && rm.rho === 7000, 'settings within limits: ' + JSON.stringify(rp));
const again = (await S.decode(await S.encode(rich))).planets[0]; is(Object.keys(S.OWN.planet).concat('rock').every(k => typeof rp[k] === 'number' ? Math.abs(rp[k] / again[k] - 1) < 1e-3 || rp[k] === again[k] : rp[k] === again[k]) && again.moons[0].tip === 170 && again.moons[0].craters === .3, 'the link brings the settings');
const simple = S.clean({ v: 1, ...S.STARTS.first }), plainLink = JSON.stringify(S.pack(simple)); is(S.pack(simple)[3].every(p => p.length === 14 && p[13].every(m => m.length === 7)) && !/rock|co2/.test(plainLink), 'without settings the link is as it was');
const old = S.unpack([1, 'old', [1, 0, 0, 4.5], [['A', 1, 1, 1, 0, 0, 0, 1, 1000, 0, 24, 23, 5, [['b', 1700, 384000, 0, 0, 0, 6]]]]]); is(old.planets[0].moons[0].a === 384000 && S.posed(old.planets[0]) === null && !('carbonDioxidePpm' in S.climate(old, old.planets[0])), 'a link of before opens');
const asked = S.climate(rich, rp); is(asked.locked && !asked.rotationHours && asked.volcanismEarth === 2.5 && asked.cloudCover === .3 && asked.pressurePa === 98500 && asked.oxygenPpm > 4e5 && asked.surfaceAlbedo > .1 && asked.surfaceAlbedo < .2 && S.posed(rp).rise === 2 && S.posed(rp).soil.length === 3, 'the model hears of them: ' + JSON.stringify(asked));
near(S.climate(rich, rp, rm).massEarth, O.moonMass(1500) * 7 / 3, .001, 'a heavier moon'); near(O.breakup(terra), 1.41, .02, 'the shortest day of the Earth');
is(O.check(of({ m: 1, a: 1, moons: [{ r: 1000, a: 3e4, e: .5 }] }))[0]?.what === 'ring' && O.check(of({ m: 1, a: 1, moons: [{ r: 1000, a: 5e5, e: .6 }] }))[0]?.what === 'lost', 'the ends of a drawn out orbit decide');
// A friend opens the very same worlds: every number the climate and the ground are counted from comes whole, and each body keeps its name in the system.
for (let i = 0; i < 100; i++) {
  const q = S.random(dice); if (q.planets.length > 2) q.planets.splice(i % 2, 1); const t = await S.encode(q), d = await S.decode(t); is(S.alike(q, d) && t.length < 2000, 'the link brings another system ' + i);
  q.planets.forEach((p, k) => { const o = d.planets[k]; is(o.id === p.id && o.seed === p.seed && JSON.stringify(S.climate(q, p)) === JSON.stringify(S.climate(d, o)) && p.moons.every((m, j) => o.moons[j].id === m.id && JSON.stringify(S.climate(q, p, m)) === JSON.stringify(S.climate(d, o, o.moons[j]))), 'another climate by the link: ' + i + ' ' + p.id); });
}
is(S.alike(simple, S.advance(S.clean(simple), 77)) && !S.alike(simple, S.clean({ ...simple, name: 'x' })), 'alike: whatever the day, not whatever the system');
const most = S.clean({ v: 1, name: 'я'.repeat(40), star: { m: 1.0123456789 }, planets: Array.from({ length: 12 }, (_, i) => ({ ...rp, id: 'p' + (50 - i), n: 'Щ'.repeat(24), a: 1 + dice(), r: 1 + dice(), m: 1 + dice(), moons: Array.from({ length: 8 }, (_, k) => ({ ...rm, id: 'm' + (900 - i * 8 - k), n: 'Ж'.repeat(24), r: 900 + dice(), a: 1e5 * (1 + dice()), water: dice() })) })) });
{ const t = await S.encode(most); is(t.length < 2e4 && S.alike(most, await S.decode(t)), 'the largest system there can be: ' + t.length); }
// A link of the site of 25 December 2026: links of before go on opening, whatever the format becomes. Never change this line.
const before = await S.decode('zRVFbasNADLxK8fcgJO2uY5_F-C5JLtDSn0Jp-tEThBKDIY8zaG9UJNvNGhaDZmZnRoOgsZM97NfO9fWlHmyuh3q0yW52bjAwdS0YjEw6Yhgae6v7uvcZUwJTm9cfLo6jPtD-aYIIhnHE0Ni7TXa1x8IUEgixbnRWCAplCIR5ZQuyxoNfNq-0wozkCIYGqIyL-imU53pokEghtPMrXCVkKGUk5qd4j91m7COMXexh9waaGSKkUM9BnKFI5AUEVTyQZqTw9WmzXcJXz4yivEBcvwvpHzvXvd0dotlnYZ3hkRWizOjXAN-L_VBrkaOM6IUD-2_dhwxZiolO63HN3bVQLf5OiuSSosXNid1s2joqqUPpsriXwCbfnWpgfb_HZ59FOkhbdlE6iYMlljv6-QM');
is(S.alike(before, simple) && before.planets[1].n === 'Велора' && before.planets[1].seed === 42, 'a link of before opens the same system');
{ const bomb = Buffer.from(new Uint8Array(await new Response(new Blob(['[' + ' '.repeat(5e6) + ']']).stream().pipeThrough(new CompressionStream('deflate-raw'))).arrayBuffer())).toString('base64url'); is(await S.decode('z' + bomb).then(() => '', e => e.message) === 'too long', 'a link made to choke the page'); }
for (const x of ['', 'z', 'zAAAA', 'j!!', 'q123', 'jW10', 'x'.repeat(3e4)]) is(await S.decode(x).then(() => false, () => true), 'broken link ' + x.slice(0, 8));
for (const x of [null, 5, {}, { planets: [] }, { v: 99, star: {}, planets: [] }]) { let refused = false; try { S.clean(x); } catch (e) { refused = true; } is(refused, 'not a system: ' + JSON.stringify(x)); }
const odd = S.clean({ star: { m: 'NaN' }, name: '<img src=x>'.repeat(20), planets: Array(40).fill({ id: 'p1', m: -5, r: 1e9, a: 1e9, e: 7, n: '<b>', moons: Array(30).fill({ id: 'm1', r: 1e9, a: -1 }) }) }), ids = odd.planets.flatMap(p => [p.id, ...p.moons.map(m => m.id)]);
is(odd.planets.length === S.MOST && new Set(ids).size === ids.length && !/[<>]/.test(JSON.stringify(odd)) && odd.name.length <= 40 && odd.star.m === 1 && odd.planets.every(p => p.m >= .01 && p.r <= 22 && p.a <= 80 && p.e <= .9 && p.moons.length <= S.MOONS), 'anything foreign is brought within limits');
const day = O.period(1, 1), moved = S.advance(S.clean({ v: 1, ...S.STARTS.sun }), day); near(moved.planets[2].f + 1, earth.f + 1, 1e-3, 'a year later the Earth is where it was');
const ask = S.climate(sun, earth, { ...earth.moons[0], r: 60 }); is(ask.massEarth >= .001 && ask.radiusEarth >= .1, 'the model is asked within its limits');
is(ask.inventoryNow === true && ask.waterOceans >= 0, 'the water and the air of the sliders are those of today');
// Who lives there: how far life goes and what to change where it does not
const told = (climate, stage, d = {}, surface = 'rocky') => A.story({ verdict: { climate, stage, surface }, derived: Object.fromEntries(Object.entries({ ageGyr: 4.5, surfaceK: 288, pressurePa: 1e5, oxygenPermille: 0, carbonDioxidePpm: 400, ...d }).map(([k, value]) => [k, { value }])) });
for (const [c, s, d, u] of [['envelope', 'none', {}, 'envelope'], ['runaway', 'none'], ['airless', 'subsurface'], ['frozen', 'subsurface'], ['dry', 'none'], ['temperate', 'none', { ageGyr: .3 }], ['temperate', 'none', { surfaceK: 400 }], ['temperate', 'microbial', { ageGyr: 1 }], ['temperate', 'microbial'], ['temperate', 'plants', { oxygenPermille: 10 }], ['temperate', 'plants', { carbonDioxidePpm: 1e5 }]]) { const q = told(c, s, d, u); is(q.lines.length && q.advice, 'no life without a reason and an advice: ' + [c, s]); }
is(told('temperate', 'animals', { oxygenPermille: 210 }).advice === null, 'nothing to change where animals live');
is(A.plants({ plants: { canopy: { heightM: 22 }, ground: { habit: 'grass', heightM: .43 }, aquatic: null }, shares: { trees: .1 } }).length === 2 && !A.plants({ plants: {}, shares: {} }).length, 'what grows');
// Molten rock (lava.js): known worlds have what they have, and the orbit, the age and the star bring it or take it away
const D = need(here + 'lava.js'), reply = (d = {}, v = {}) => ({ verdict: { surface: 'rocky', climate: 'airless', stage: 'none', ...v }, derived: Object.fromEntries(Object.entries({ surfaceK: 300, warmestK: 320, equilibriumK: 280, heatFluxMilliW: 87, magmaOcean: 0, locked: 0, ...d }).map(([k, value]) => [k, { value }])) });
const jup = sun.planets[4], io = { ...jup.moons[0], e: .0041 }, hot = D.of(sun, jup, io, reply()), moon = D.of(sun, earth, earth.moons[0], reply());
near(hot.heat, 2500, .03, 'heat of Io, mW/m2'); is(hot.melt === 'rivers' && hot.cause === 'tide' && hot.sea === null && D.story(hot, jup, io).advice === null, 'Io melts'); is(moon.heat > 10 && moon.heat < 20 && !moon.melt, 'the Moon is cold: ' + moon.heat);
is(!D.of(sun, jup, { ...io, e: 0 }, reply()).melt && !D.of(sun, jup, { ...io, a: io.a * 1.5 }, reply()).melt, 'a round or a wider orbit lets Io set'); is(!D.of(sun, jup, { ...io, water: 5 }, reply()).melt && /водой/.test(D.story(D.of(sun, jup, { ...io, water: 5 }, reply()), jup, io).lines[0][0]), 'water covers it');
is(D.of(sun, jup, { ...io, e: .3 }, reply()).heat < 15000, 'no more than a mantle can carry away'); is(D.of(sun, earth, null, reply({}, { climate: 'temperate', liquidWater: true })).melt === null, 'the Earth has volcanoes, no sea of lava');
const cancri = D.of(sun, { m: 8, r: 1.88, a: .0154, e: 0, water: 0 }, null, reply({ locked: 1, warmestK: 3537, surfaceK: 2500, equilibriumK: 1950, magmaOcean: 1 })); is(cancri.melt === 'day' && cancri.sea > .03 && cancri.sea < .1 && cancri.underC > 2300 && cancri.underC < 2600, '55 Cnc e: a sea over the day side: ' + JSON.stringify(cancri));
{ const air = { densityPermille: 1500, rayleighPermille: 3000, columnPermille: 8000, hazeMicroPerM: 200, miePermille: 100 }, thick = D.lay({ air, overcast: true }, cancri, 3e5), bare = D.lay({ air }, cancri, 100); is(thick.meltSea === cancri.sea && thick.vistas === 'melt,cone' && thick.air.densityPermille === 150 && !thick.overcast && air.densityPermille === 1500 && bare.air === air, 'the sea is laid, thick air over it is cleared, thin air stays'); }
is(D.of(sun, { m: 1, r: 1, a: .08, e: 0, water: 0 }, null, reply({ locked: 1, warmestK: 1300, surfaceK: 920, equilibriumK: 920 })).melt === null, 'a little farther out the rock holds');
const born = (age, a, water = 1) => { const q = S.clean({ v: 1, star: { m: 1, age }, planets: [P(1, a, { water, air: 1000 })] }); return [D.of(q, q.planets[0], null, reply()), S.climate(q, q.planets[0])]; };
is(born(.003, 1)[0].melt === 'all' && born(.003, 1)[1].temperatureC > 1120 && born(.003, 1)[1].ageGyr === .01 && !born(.006, 1)[0].melt && !('temperatureC' in born(.006, 1)[1]), 'the young Earth sets in some million years'); is(born(.05, .6)[0].melt === 'all' && born(.05, .6)[0].steam && !born(.15, .6)[0].melt && !born(.05, .6, 0)[0].melt, 'steam near the star keeps it molten as long as there is water');
for (const d of [hot, moon, cancri, born(.05, .6)[0], born(1, 1)[0]]) for (const [t, q] of [...D.story(d, earth, null).lines, D.story(d, earth, null).advice].filter(Boolean)) is((t.match(/\{(\w)\}/g) || []).every(k => q && Number.isFinite(q[k[1]])), 'numbers for: ' + t);
// Where the system stands: universe.js.
const W = need(here + 'universe.js'), stood = place => S.clean({ v: 1, ...S.STARTS.first, place }), back = q => S.unpack(JSON.parse(JSON.stringify(S.pack(q))));
is(!('place' in stood(undefined)) && S.pack(stood(undefined)).length === 4 && !('place' in stood({ k: 'nowhere' })) && !('place' in stood({ x: 'a', y: 1 })), 'no place or a broken one: the usual one, and the link is as it was');
for (const p of [...W.LIST.map(q => ({ k: q.key })), { x: 4, y: -3.25 }]) is(JSON.stringify(back(stood(p)).place) === JSON.stringify(p), 'a link keeps the place ' + JSON.stringify(p));
is(Math.abs(Math.hypot(...Object.values(W.clean({ x: 90, y: 0 }))) - W.RIM) < .01, 'no farther than the rim');
for (const [x, y] of [[0, 0], [9, -12.5], [-8, 2]]) { const m = W.map({ x, y }); is(Math.hypot(m.x - x, m.y - y) < .02, 'a point of the map is the point of the sky'); }
{ const c = W.of({ x: 0, y: 0 }); is(Math.abs(c.ra - 266.4) < .3 && Math.abs(c.dec + 28.94) < .3 && Math.abs(c.pc - 8150) < 5, 'the centre stands in Sagittarius'); }
is(Math.abs(W.density({ x: 0, y: -W.SUN, z: 0 }) - .1) < .001 && W.density({ x: 0, y: -1, z: 0 }) > 1 && W.density({ x: 0, y: -16, z: 0 }) < .01, 'stars thin out from the centre to the rim');
is(W.passes({ dense: .1, speed: 40 }, 30, 1) > 1e4 && W.passes({ dense: 500, speed: 18 }, 30, 1) < 200 && W.passes({ dense: 0, speed: 0 }, 30, 1) === Infinity, 'near the Sun Neptune is safe, in a globular cluster it is not');
for (const q of W.LIST) { const p = { k: q.key }, f = W.facing(p), t = W.story(p, stood(p)); is(Number.isFinite(W.far(p)) && f && Math.abs(f.lat) >= 12 && Math.abs(f.lat) <= 70 && Number.isFinite(f.lon) && W.of(p).crowd >= 0, 'where to look from: ' + q.key); is(t.lines.length && t.lines.every(([s, n]) => (s.match(/\{(\w+)\}/g) || []).every(k => Number.isFinite(n[k.slice(1, -1)]))), 'numbers for: ' + q.key); }
is(W.story({ k: 'pleiades' }, stood({ k: 'pleiades' })).age === .12 && W.story(null, stood(null)).age === null, 'the age of a cluster is offered, near the Sun there is none');
console.log(bad ? bad + ' failed' : 'own systems: laws, links and limits hold'); process.exit(bad ? 1 : 0);
