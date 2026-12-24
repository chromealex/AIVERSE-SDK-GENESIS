// What nature allows on the tab «Собрать свою систему» (docs/own-system.md): insides, atmosphere and rain, limits. examples/site/forge/{interior,air,nature}.js against known worlds.
import { createRequire } from 'module'; import { fileURLToPath } from 'url'; import path from 'path';
const here = path.join(path.dirname(fileURLToPath(import.meta.url)), '../examples/site/forge/'), need = createRequire(import.meta.url), [O, I, A, N, S] = ['orbits', 'interior', 'air', 'nature', 'system'].map(f => need(here + f + '.js'));
let bad = 0; const is = (ok, what) => { if (!ok) { bad++; console.log('FAIL', what); } }, near = (a, b, share, what) => is(Math.abs(a / b - 1) <= share, `${what}: ${a}, expected ${b}`), copy = q => JSON.parse(JSON.stringify(q));

// Insides: mass from size, core and water; cores as seismic waves and moments of inertia have them, ice of the big moons about half
for (const [n, m, r, core, water] of [['Earth', 1, 1, .546, 1], ['Mercury', .0553, .383, .83, 0], ['Venus', .815, .95, .53, 0], ['Mars', .107, .532, .5, .01], ['the Moon', .0123, .2727, .2, 0], ['Io', .01496, .286, .4, 0], ['Europa', .00804, .245, .4, 2], ['Titan', .0225, .404, .1, 38], ['Callisto', .018, .378, .1, 31]]) near(I.mass(r, core, water), m, .13, 'mass of ' + n);
for (const [m, r, w] of [[1, 1, 1], [.0553, .383, 0], [.0225, .404, 25], [5, 1.6, 0]]) { const o = I.of(m, r, w); near(I.mass(r, o.core, o.water), m, .01, 'inside and back ' + m); }
is(I.mass(1, .8, 0) > I.mass(1, .5, 0) && I.mass(1, .5, 1) > I.mass(1, .5, 800), 'iron makes heavy, ice light'); near(I.shares(I.mass(1, .5, I.waterFor(1, .5, .3)), .5, I.waterFor(1, .5, .3)).ice, .3, .01, 'water for a share of ice');

// Atmospheres: pressure from mass and pull, clouds and rain from what they are of
const W = (like, m, r, k, teq, flux, sea, more = {}) => { const { times, ...mix } = A.LIKE[like]; return { pa: A.pressure(times, m, r), k, g: m / r ** 2, mix: { ...mix, ...more }, sea, flux, xuv: flux, escape: 11.186 * Math.sqrt(m / r), teq }; };
const earth = W('earth', 1, 1, 288, 255, 1, true), venus = W('venus', .815, .95, 735, 230, 1.9, false), mars = W('mars', .107, .532, 213, 210, .43, false), titan = W('titan', .0225, .404, 94, 82, .011, false);
near(earth.pa, 98500, .001, 'the Earth, Pa'); near(venus.pa, 92e5, .03, 'Venus, Pa'); near(mars.pa, 636, .05, 'Mars, Pa'); near(titan.pa, 146700, .05, 'Titan, Pa');
const e = A.rain(earth), v = A.rain(venus), t = A.rain(titan); is(e.why === 'water' && e.precipitation.of === 'water' && e.precipitation.endM === 0, 'rain on the Earth'); near(e.ph, 5.6, .02, 'clean rain'); is(A.rain(mars).why === 'virga', 'snow of Mars dries up');
is(v.why === 'acid-high' && v.precipitation.of === 'acid', 'acid of Venus'); near(v.falls.baseM, 47500, .05, 'foot of the clouds of Venus'); near(v.falls.endM, 31000, .05, 'where the acid of Venus breaks up'); is(A.deck(venus) && !A.deck(earth), 'the deck');
is(t.why === 'methane' && t.precipitation.endM === 0 && !t.precipitation.frozen, 'methane comes down on Titan'); near(A.haze(A.LIKE.titan), .5, .01, 'haze of Titan'); const sour = A.rain(W('earth', 1, 1, 288, 255, 1, true, { so2: 1e-5 })); is(sour.why === 'sour' && sour.ph < 4, 'sulphur dioxide over a sea: sour rain, pH ' + sour.ph);
for (const w of [earth, venus, mars, titan]) for (let k = 40; k < 800; k += 20) for (const pa of [2e2, 5e3, 2e5, 1e7]) { const p = A.rain({ ...w, k, pa }).precipitation; is(!p || (p.topM > p.baseM && p.endM < p.baseM && p.endM >= 0 && p.dropMm > 0 && p.dropMm <= 9), `heights the scene can draw: ${k} K, ${pa} Pa ${JSON.stringify(p)}`); }
is(A.rain({ ...venus, pa: 3e5, k: 420 }).why === 'acid', 'under a thin air the acid comes down');
is(!A.holds('h2', earth).holds && !A.holds('he', venus).holds && A.holds('n2', titan).holds && A.holds('ch4', titan).holds, 'who holds what'); is(A.most('ch4', earth).why === 'burns' && A.most('nh3', earth).why === 'solves' && A.most('o2', { ...earth, mix: { h2: .5 } }).why === 'bang', 'what cannot be together');
near(Object.values(A.mixed({ co2: .3, so2: .01 })).reduce((a, b) => a + b, 0), 1, 1e-9, 'all shares');

// Limits: known systems stay as they are, anything else becomes possible, and settled twice is settled once
for (const k of ['sun', 'trappist', 'first']) { const q = S.clean({ v: 1, ...S.STARTS[k] }), was = copy(q), n = N.settle(q); is(!n.length, k + ' may be as it is: ' + JSON.stringify(n)); q.planets.forEach((p, i) => { near(p.m, was.planets[i].m, .003, p.n); near(p.r, was.planets[i].r, .001, p.n); }); }
let seed = 5; const dice = () => (seed = seed * 48271 % 2147483647) / 2147483647, seen = new Set();
for (let i = 0; i < 80; i++) {
  const q = S.random(dice); for (const p of q.planets) { if (dice() < .3) p.a *= .3 + dice() * 2; if (dice() < .3) p.e = dice() * .9; if (dice() < .2) p.core = dice(); if (dice() < .2) p.r *= .4 + dice() * 2; if (dice() < .2) p.day = dice() * 10; if (dice() < .2) p.lock = 1; if (dice() < .3) { p.h2 = dice() * 1e6; p.so2 = dice() * 1e6; } if (dice() < .2) p.air = 1e7; if (dice() < .2) p.rock = 'sulphur'; for (const m of p.moons) { if (dice() < .4) m.a *= dice() * 3; if (dice() < .3) m.e = dice() * .6; if (dice() < .2) m.r *= 1 + 9 * dice(); } }
  for (const n of N.settle(q)) seen.add(n.why); const was = JSON.stringify(q); const more = N.settle(q); is(!more.length && JSON.stringify(q) === was, 'settled once is settled: ' + i + JSON.stringify(more)); is(!O.check(q).some(f => f.what !== 'doubt'), 'orbits hold: ' + i);
  for (const p of q.planets) for (const b of [p, ...p.moons]) { is(N.GASES.reduce((s, g) => s + (g === 'h2o' ? 0 : b[g] || 0), 0) <= 1.0011e6, 'gases of ' + i); if (b !== p || !N.isGas(p)) is(b.core >= 0 && b.core <= I.MOST_CORE, 'core of ' + i); }
}
is(['crowd', 'moon-far', 'fast', 'far-lock', 'near-lock', 'heavy', 'gas-light', 'air-heavy', 'rock-sulphur'].every(w => seen.has(w)), 'reasons met: ' + [...seen]);
// What the climate says comes after: gases that freeze, more air than the star leaves
const cold = S.clean({ v: 1, star: { m: 1 }, planets: [{ m: 1, r: 1, a: 8, water: 0, air: 1000, co2: 9e5 }] }), n = N.settle(cold, { known: () => ({ k: 100, teq: 95, sea: false, held: 200 }) }); is(n.some(x => x.why === 'gas-frost') && n.some(x => x.why === 'air-held') && cold.planets[0].air <= 400, 'a cold world: ' + JSON.stringify(n));
const ask = S.climate(S.clean({ v: 1, star: { m: 1 }, planets: [{ m: .815, r: .95, a: .723, water: 0, air: 114110, core: .53, co2: 965000, so2: 150, h2o: 30 }] }), { m: .815, r: .95, a: .723, e: 0, tilt: 0, water: 0, air: 114110, co2: 965000, so2: 150, h2o: 30 }); is(ask.acidClouds === 1 && ask.waterVapourPpm === 30 && Math.abs(ask.pressurePa / 91.7e5 - 1) < .01, 'the model hears of Venus: ' + JSON.stringify(ask));
console.log(bad ? bad + ' failed' : 'own systems: insides, atmospheres and limits agree with known worlds'); process.exit(bad ? 1 : 0);
