// The moons of an invented planet: how many, how large, how far, of what, from its numbers and its seed. The same planet and seed give the same moons.
// Only numbers, no page: the tab «Собрать свою систему» (system.js), tools/world/moons.mjs and tests/forge.mjs use it.
//
//   GenesisMoons.invent({star: {m, age, k?, r?}, planet: {m, r, a, e, day, locked?}, dice, most})
//     => [{r, a, e, f, water, air, kind, heat, from, tone}], the nearest first: r and a in km, f in radians, water in the Earth's oceans, air in thousandths of
//        what the Earth got; kind: 'rock', 'sulphur', 'ice', 'fresh' (ice renewed by tides), 'dark' (ice under old dust), 'haze', 'sea'; from: 'disc', 'impact', 'caught'
//        tone: how much light its {soil, rock, sand} give back, linear red, green and blue: drawn within what the moons of the Solar System show
//        locked: always one side to the star; without it that is worked out
//   GenesisMoons.dice(text)          a die thrown the same way for the same text
//   GenesisMoons.tides(planet, moon, gyr)   where tides have carried it, km: 0 fell onto the planet, Infinity never happens
//
// By what laws. A giant grows its moons in its own disc of gas and ice, together about 1e-4 of its mass (Canup & Ward 2006, Nature 441, 834). A rocky
// planet gets one from a great blow, up to a hundredth of its mass; above six Earths the debris is vapour and falls back (Nakajima et al. 2022, Nat. Commun.
// 13, 568). Strangers can be caught by any planet, they are small and their orbits are long. Then the tides: a moon that lags behind the turning planet is
// driven away, one that outruns it falls (Murray & Dermott 1999, 4.9; Barnes & O'Brien 2002, ApJ 575, 1087), and what crosses Roche's limit or the
// leash of the star is no moon any more. A planet that always shows its star one side keeps none for long, unless it is far from the star.
(root => {
'use strict';
const O = root.GenesisOrbits || require('./orbits.js'), TAU = 2 * Math.PI, KM = O.RE, GM = 398600.4, GYR = 3.15576e16;       // km^3/s^2 of the Earth, seconds
const between = (a, b, d) => a * (b / a) ** d(), bell = d => d() + d() + d() - 1.5;      // -1.5 to 1.5, mostly near 0
const radiusOf = m => Math.cbrt(m * 5.9722e24 / (4 / 3 * Math.PI * 3000)) / 1e3;       // of a moon of m Earth masses, km: the density of orbits.js
const month = (p, a) => TAU * Math.sqrt(a ** 3 / (GM * p.m)) / 3600;                      // hours
const giant = p => O.made(p.m, p.r) === 'gas';
function dice(text) { let h = 2166136261; for (const c of String(text)) h = Math.imul(h ^ c.codePointAt(0), 16777619); return () => { h = h + 0x6D2B79F5 | 0; let t = Math.imul(h ^ h >>> 15, 1 | h); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }

// k2/Q, how much a planet gives way to a tide: a rocky one as the Earth on the average of its whole life (so that the Moon comes to where it is), a giant as Jupiter (Lainey et al. 2009, Nature 459, 957).
const YIELD = { rock: .0092, gas: 1.1e-5 };
// Newborn planets turn fast, a rocky one in about five hours, so their moons are driven outwards from the first day.
function tides(p, o, gyr) {
  const R = p.r * KM, away = !p.locked && month(p, o.a) > Math.min(p.day || 24, giant(p) ? 10 : 5), way = 6.5 * 3 * YIELD[giant(p) ? 'gas' : 'rock'] * Math.sqrt(GM / p.m) * R ** 5 * O.moonMass(o.r) * gyr * GYR, x = o.a ** 6.5 + (away ? way : -way);
  return x <= 0 ? 0 : x ** (1 / 6.5);
}
/// Heat of the tides in a moon against that of Io: a neighbour in step keeps its orbit a little drawn out.
const kneaded = (p, o) => (p.m / 317.8) ** 2.5 * (o.r / 1822) ** 3 * ((o.e || 0) / .0041) ** 2 * (o.a / 421800) ** -7.5;

/// Does the star hold one side of this planet by now (Kasting et al. 1993, Icarus 101, 108; a day of 13.5 hours at birth, Q of 100)? Of a giant, far less given to tides, only close by.
const faces = (p, mass, gyr) => p.a < .027 * (13.5 * 3600 * gyr * GYR / (giant(p) ? 1e6 : 100)) ** (1 / 6) * mass ** (1 / 3) * .008407;      // au
// Ground by kind: the grey of our Moon (Clementine), Io's sulphur and its dark lava, frost of Europa and Rhea, the dust on Callisto, the sands of Titan.
const TONES = { rock: [[.12, .108, .094], [.15, .138, .124], [.10, .09, .078]], sulphur: [[.52, .42, .17], [.20, .13, .07], [.60, .54, .36]], ice: [[.52, .505, .475], [.40, .375, .34], [.58, .57, .55]], fresh: [[.68, .665, .63], [.50, .40, .31], [.72, .71, .69]],
  dark: [[.15, .125, .10], [.34, .315, .285], [.13, .108, .086]], haze: [[.30, .20, .10], [.36, .30, .22], [.16, .10, .055]], sea: [[.16, .12, .085], [.17, .15, .13], [.30, .25, .18]] };
function tone(kind, d) { const light = Math.exp(.18 * bell(d)), warm = .05 * bell(d); return Object.fromEntries(TONES[kind].map((c, i) => [['soil', 'rock', 'sand'][i], c.map((v, k) => +Math.min(.85, v * light * (1 + warm * (1 - k))).toFixed(3))])); }
function invent({ star, planet, dice: d = Math.random, most = 8 }) {
  const s = O.star(star), age = Math.min(star.age || 4.57, s.lives), p = { ...planet, locked: planet.locked ?? faces(planet, s.mass, age) }, near = O.roche(p), far = O.leash(p, s.mass), R = p.r * KM, warm = 278.6 * (s.light / p.a ** 2) ** .25, cold = warm < 170, big = giant(p), l = [];
  const put = (o, from) => {      // where the tides leave it; there it must still be a moon, and clear of the others
    const a = tides(p, o, age); if (!(a > near * 1.1 && a < far * .9)) return false; o = { ...o, a, from }; const M = O.moonMass(o.r);
    if (l.some(n => Math.abs(n.a - a) / (Math.cbrt((O.moonMass(n.r) + M) / (3 * p.m)) * (n.a + a) / 2) < 8 || n.a * (1 + n.e) > a * (1 - o.e) && n.a < a || a * (1 + o.e) > n.a * (1 - n.e) && a < n.a)) return false;
    l.push(o); return true;
  };
  if (big) {
    let n = 2 + Math.floor(d() * 4), a = Math.max(R * between(5, 9, d), near * 1.7); const all = p.m * 1e-4 * Math.exp(.7 * bell(d)), share = Array.from({ length: n }, () => between(.15, 1, d)), sum = share.reduce((x, y) => x + y, 0);
    for (const q of share) {
      if (a > far * .5) break; const o = { r: radiusOf(all * q / sum), a, e: 0 }, pair = d() < .5;      // half of the pairs keep step, two turns to one
      o.e = pair ? between(.002, .01, d) : between(.0002, .002, d); if (o.r > 150) put(o, 'disc'); a *= pair ? 2.02 ** (2 / 3) : between(1.6, 2.4, d);
    }
  } else if (p.m < 6 && d() < .8) {      // a blow; its largest moon is a hundredth of the planet, like ours
    const q = between(4e-5, .012, d), r = radiusOf(p.m * q); if (r > 120) put({ r, a: R * between(3.6, 5, d), e: between(.005, .06, d) }, 'impact');
    if (q < 3e-3 && d() < .5) put({ r: Math.max(120, r * between(.3, .7, d)), a: R * between(7, 14, d), e: between(.002, .03, d) }, 'impact');
  }
  if (d() < (big ? .6 : .45)) put({ r: between(big ? 90 : 60, big ? 320 : 180, d), a: far * between(.12, .5, d), e: between(.08, .35, d) }, 'caught');
  return l.sort((x, y) => x.a - y.a).slice(0, most).map(o => {
    const heat = kneaded(p, o), ice = cold && o.from !== 'impact' || warm < 150, held = o.r > 2100, M = O.moonMass(o.r);
    const kind = held && warm > 225 && warm < 285 && big ? 'sea' : held && warm < 130 && d() < .7 ? 'haze' : ice ? heat > .25 ? 'sulphur' : heat > .004 ? 'fresh' : o.from === 'caught' || d() < .45 ? 'dark' : 'ice' : heat > .1 ? 'sulphur' : 'rock';
    // A third of an icy moon is water; the Earth's oceans are .000234 of its mass.
    const water = kind === 'sea' ? .2 : /ice|fresh|dark|haze/.test(kind) ? M / 3 / .000234 : 0;
    return { r: Math.round(o.r), a: +o.a.toPrecision(4), e: +o.e.toPrecision(2), f: +(d() * TAU).toFixed(4), water: +water.toPrecision(3), air: kind === 'sea' ? 1200 : kind === 'haze' ? 3e4 : 0, kind, heat: +heat.toPrecision(2), from: o.from, tone: tone(kind, dice(kind + o.r + o.a)) };
  });
}
const out = { invent, dice, tides, faces, kneaded, month, radiusOf };
root.GenesisMoons = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
