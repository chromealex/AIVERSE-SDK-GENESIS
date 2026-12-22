/* GENESIS. What a planet without a ground looks like, worked out from its numbers: nobody has taken a picture of one round another star.
 *
 *   GenesisGas.of(planet, star) -> { dayHours, detail, haze, rim, storm, tones, mapGain, ringGain, giant, map: { width, height, rgba }, notes }
 *
 * planet and star are entries of systems.json. `giant` is an entry of giants.json (examples/solar/dive.json): profile, decks of clouds, wind.
 * All of it is computed, and pages have to say so. Order of the work, sources in docs/giants.md:
 *   own heat -> temperature against pressure -> where each matter freezes or drips out -> decks of clouds -> colour, winds, bands -> map.
 */
(function () {
'use strict';
const R = 8.314462, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const mix = (a, b, t) => a + (b - a) * t, blend = (a, b, t) => a.map((v, i) => mix(v, b[i], t));

/* Matter clouds are made of. T(p, m): the temperature it condenses at, p in bar, m = log10 of the share of heavy elements, the Sun's is 0.
 * Fits of 10^4/T: Visscher, Lodders, Fegley 2010 (iron, silicate), Morley and others 2012 (the salts and sulphides).
 * Ices: vapour pressure over the ice against the share of the gas (Clausius and Clapeyron). */
const fit = (a, b, c) => (p, m) => 1e4 / Math.max(a - b * Math.log10(p) - c * m, .5);
const ice = (share, triple, bar, heat) => (p, m) => 1 / Math.max(1 / triple - Math.log(Math.min(share * 10 ** m, .3) * p / bar) / heat, 1 / 700);
const sulphide = (p, m) => 4705 / Math.max(14.82 - Math.log10(1.35e-4 * 2.6e-5 * 10 ** (2 * m) * p * p), 1);      // NH4SH: Lewis 1969
const MATTER = [
  { ru: 'Метановые облака', en: 'Methane clouds', T: ice(5e-4, 90.7, .117, 1167), tau: 5, cover: .7, tint: [1.02, 1.02, 1], absorb: [.012, .004, .004], colour: [.62, .80, .88] },
  { ru: 'Аммиачные облака', en: 'Ammonia clouds', T: ice(1.35e-4, 195.4, .0609, 3753), tau: 14, cover: .62, tint: [1, .96, .87], absorb: [.001, .003, .01], colour: [.80, .72, .59] },
  { ru: 'Облака гидросульфида аммония', en: 'Ammonium hydrosulphide clouds', T: sulphide, tau: 11, cover: .5, tint: [.84, .58, .36], absorb: [.008, .022, .055], colour: [.62, .46, .33] },
  { ru: 'Водяные облака', en: 'Water clouds', T: ice(8e-4, 273.16, .00612, 6141), tau: 34, cover: .6, kind: 'tower', lightning: true, tint: [.97, .98, 1], absorb: [.002, .002, .002], colour: [.86, .88, .90] },
  { ru: 'Облака хлорида калия', en: 'Potassium chloride clouds', T: fit(12.479, .879, .879), tau: 3, cover: .5, tint: [.92, .92, .95], absorb: [.004, .004, .004], colour: [.66, .68, .72] },
  { ru: 'Облака сульфида цинка', en: 'Zinc sulphide clouds', T: fit(12.527, .63, 1.26), tau: 2, cover: .5, tint: [.88, .87, .80], absorb: [.01, .012, .02], colour: [.60, .60, .56] },
  { ru: 'Облака сульфида натрия', en: 'Sodium sulphide clouds', T: fit(10.045, .72, 1.08), tau: 8, cover: .55, tint: [.80, .74, .66], absorb: [.012, .018, .028], colour: [.50, .45, .40] },
  { ru: 'Облака сульфида марганца', en: 'Manganese sulphide clouds', T: fit(7.447, .42, .84), tau: 6, cover: .55, tint: [.66, .72, .62], absorb: [.03, .022, .034], colour: [.36, .39, .33] },
  { ru: 'Облака из силикатной пыли', en: 'Silicate clouds', T: fit(6.26, .35, .70), tau: 26, cover: .6, tint: [.93, .85, .74], absorb: [.004, .008, .016], colour: [.62, .54, .45] },
  { ru: 'Облака из железных капель', en: 'Iron clouds', T: fit(5.44, .48, .48), tau: 18, cover: .55, tint: [.56, .52, .50], absorb: [.10, .11, .12], colour: [.30, .27, .25] },
];

/// Heat from within, K: what keeps coming out of a planet that has cooled for as long as Jupiter, or is kept warm by its star.
const TIDES = { 'wasp-107-b': 460, 'gj-436-b': 320 };      // the star kneads them: seen in their spectra (Sing 2024, Welbanks 2024; Morley 2017)
function inner(g, id) {
  if (g.ownK || TIDES[id]) return g.ownK || TIDES[id];
  const cooled = Math.max(100 * Math.sqrt(g.massEarth / 317.8), 40), flux = 4 * 5.6704e-5 * g.teqK ** 4 / 1e9;      // the latter in 10^9 erg/s/cm2
  return Math.max(cooled, g.massEarth > 60 && flux > .2 ? .39 * g.teqK * Math.exp(-((Math.log10(flux) - .14) ** 2) / 1.095) : 0);      // Thorngren, Gao, Fortney 2019
}
/// Share of what is heavier than helium, log10, the Sun's is 0: small giants have more of it, as here (Jupiter 3.5, Saturn 10, Uranus 80).
const heavy = mass => Math.log10(clamp(3.5 * 318 / mass, 1, 120));

/// Temperature against pressure. Light of the star sinks in, own heat comes out (Guillot 2010); where that would fall faster than rising gas cools, gas rises.
function air(g, id) {
  const m = heavy(g.massEarth), x = 1.7e-3 * 10 ** m, mu = (2.287 + 17 * x) / (1 + x), G = g.gravityG * 9.80665, Ti = inner(g, id), Te = g.teqK, k = .28 / (mu / 2.3), rows = [];
  const gamma = .45 * Math.sqrt(Math.max(Te, 60) / 1500), s = Math.sqrt(3), from = Math.log(2e-4), to = Math.log(1000), n = 300; let T = 0, deep = false;
  for (let i = 0; i < n; i++) {
    const l = mix(from, to, i / (n - 1)), p = Math.exp(l), cool = smooth(900, 300, Math.max(Te, Ti));
    const tau = p * 1e5 / G * 1e-3 * 10 ** (.5 * Math.min(m, 1)) * (1 - cool * .9) + cool * (p / .42) ** 2 * (24.8 / G) ** 1;       // gas that is cold is dark by pairs of molecules, the more the denser it is
    const own = .75 * Ti ** 4 * (2 / 3 + tau), star = .75 * Te ** 4 * (2 / 3 + 1 / (gamma * s) + (gamma / s - 1 / (gamma * s)) * Math.exp(-gamma * tau * s)), still = (own + star) ** .25;
    if (i) { const rise = T * Math.exp(k * (to - from) / (n - 1)); deep = still > rise; T = deep ? rise : Math.max(still, T); } else T = still;
    rows.push([p, T]);
  }
  return { rows, mu, m, G, inner: Ti, deep };
}

/// Decks of clouds, the highest first: each matter condenses where the rising gas gets as cold as that.
function decks(a, g) {
  const found = [];
  for (const q of MATTER) {
    if (q.en === 'Methane clouds' && a.m < 1) continue;
    for (let i = a.rows.length - 1; i > 0; i--) {
      const [p, T] = a.rows[i], [o, S] = a.rows[i - 1]; if (T < q.T(p, a.m) || S >= q.T(o, a.m)) continue;
      const u = clamp((T - q.T(p, a.m)) / Math.max(T - q.T(p, a.m) + q.T(o, a.m) - S, 1e-6), 0, 1), base = Math.exp(mix(Math.log(p), Math.log(o), u)); if (base > .004 && base < 400) found.push({ q, base }); break;
    }
  }
  found.sort((x, y) => x.base - y.base);
  const seen = []; for (const f of found) { const last = seen[seen.length - 1]; if (last && f.base < last.base * 1.75) { if (f.q.tau > last.q.tau) last.q = f.q; continue; } if (seen.length < 4) seen.push(f); }
  while (seen.length && seen[0].base > 30) seen.shift();
  if (!seen.length) seen.push({ q: { ru: 'Горячая дымка', en: 'Hot haze', tau: 3, cover: .5, tint: [.7, .6, .55], absorb: [.03, .04, .05], colour: [.2, .16, .15] }, base: 2 });
  let above = 0; const out = seen.map((f, i) => { const top = Math.max(f.base / 2.1, above * 1.25); above = f.base; return { q: f.q, name: f.q.ru, en: f.q.en, topBar: top, baseBar: f.base, tau: f.q.tau * clamp(Math.sqrt(f.base / .4), .2, 1.2), kind: f.q.kind || 'cumulus', cover: f.q.cover, tint: f.q.tint, absorb: f.q.absorb, lightning: !!f.q.lightning, basis: 'computed' }; });
  if (seen[0].q.en === 'Hot haze' && g.teqK < 1000) Object.assign(out[0], { name: 'Плотная дымка', en: 'Thick haze', tint: [.95, .78, .56], absorb: [.006, .018, .05], tau: 8 });
  // Light of the star breaks methane up, and the pieces make a brown haze; above 1000 K carbon is in carbon monoxide.
  const soot = smooth(60, 120, g.teqK) * (1 - smooth(850, 1050, g.teqK)), first = out[0].topBar;
  const under = Math.min(first * .92, 1); out.unshift({ name: 'Дымка', en: 'Haze', topBar: under * .24, baseBar: under, tau: .5 + 2.2 * soot, drawn: .06, kind: 'haze', tint: [1, 1, 1], absorb: blend([.002, .004, .008], [.006, .016, .045], soot), basis: 'computed' });
  return { list: out, soot };
}

function hash(s) { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h >>> 0; }
const dice = seed => () => { seed = Math.imul(seed ^ seed >>> 15, seed | 1); seed ^= seed + Math.imul(seed ^ seed >>> 7, seed | 61); return ((seed ^ seed >>> 14) >>> 0) / 4294967296; };
const srgb = v => Math.round(255 * clamp(v <= .0031308 ? v * 12.92 : 1.055 * v ** (1 / 2.4) - .055, 0, 1));

/// Colour of the bright and of the dark bands, linear: the clouds, and over them gas that scatters blue and swallows red.
function colours(a, layers, soot, g, star) {
  const top = layers[1], below = layers[2], T = g.teqK, clear = 1 - Math.exp(-top.topBar * 1.1), blue = [.035, .085, .20], brown = [1, .74, .48];
  // Between the clouds of water and those of sulphides, and in the hottest air by day, there is nothing white to see: only the gas.
  let light = top.q.colour, dark = below ? blend(below.q.colour, [.1, .1, .1], .25) : top.q.colour.map(v => v * .7);
  const bare = clamp(clear + .55 * smooth(5, 2, top.tau) + smooth(1900, 2300, T), 0, 1), gas = blend(blue, [.045, .035, .035], smooth(1250, 1800, T) * .7);
  light = blend(light, gas, bare * .8); dark = blend(dark, gas, clamp(bare + .15, 0, 1) * .85);
  if (top.q.en === 'Hot haze') { const fog = soot * .6; light = blend(light, [.56, .46, .33], fog); dark = blend(dark, [.40, .30, .19], fog); }
  const tan = i => blend([1, 1, 1], brown, soot * i); light = light.map((v, i) => v * tan(.25)[i]); dark = dark.map((v, i) => v * tan(.75)[i]);
  dark = dark.map(v => v * .74);      // more air over the lower bands
  // Own glow of the hot side, as the eye sees it beside the light of the star.
  const glow = c => { const l = [610e-9, 550e-9, 465e-9][c], b = t => 1 / (Math.exp(.0143878 / (l * t)) - 1), hot = Math.max(T * 1.19, a.inner); return b(hot) / (b(star.kelvin) * g.fluxEarth * 2.1646e-5 * (5772 / star.kelvin) ** 4); };
  const bright = [0, 1, 2].map(glow), most = Math.max(...bright), own = bright.map(v => v * Math.min(1, .9 / most));      // the eye would not see more than white
  return { light, dark, own: most > .004 ? own : null, bare };
}

/// Smooth noise in space, -1..1, for a map that has no seam and no poles.
function cloth(seed) {
  const N = 64, v = new Float32Array(N * N * N), roll = dice(seed); for (let i = 0; i < v.length; i++) v[i] = roll() * 2 - 1;
  return (x, y, z) => {
    const i = Math.floor(x), j = Math.floor(y), k = Math.floor(z); x -= i; y -= j; z -= k; x *= x * (3 - 2 * x); y *= y * (3 - 2 * y); z *= z * (3 - 2 * z);
    const a = (k & 63) << 12 | (j & 63) << 6, b = (k & 63) << 12 | (j + 1 & 63) << 6, c = (k + 1 & 63) << 12 | (j & 63) << 6, d = (k + 1 & 63) << 12 | (j + 1 & 63) << 6, p = i & 63, q = i + 1 & 63, e = (o) => v[o | p] + (v[o | q] - v[o | p]) * x;
    const m = e(a) + (e(b) - e(a)) * y, n = e(c) + (e(d) - e(c)) * y; return m + (n - m) * z;
  };
}

/// The map: bands as wide as the winds and the turning of the planet let them be (Rhines), torn at their edges, with streaks along the wind.
function map(g, R0, hours, wind, c, seed) {
  const W = 1024, H = 512, rgba = new Uint8ClampedArray(W * H * 4), omega = 2 * Math.PI / (hours * 3600), n = clamp(Math.sqrt(2 * omega * R0 / wind) * .8, 1.2, 13), noise = cloth(seed), row = new Float32Array(1025);
  for (let i = 0; i <= 1024; i++) { const x = (i / 512 - 1) * n; row[i] = smooth(-.42, .42, noise(x * .9 + 9.3, 3.7, seed % 61 + .4) * .75 + noise(x * 2.1, 17.2, 5.1) * .38 + noise(x * 5.3, 31.7, 2.2) * .16); }
  const broad = 1 / Math.sqrt(n), level = new Uint8Array(2049); for (let i = 0; i <= 2048; i++) level[i] = srgb(i / 2048);
  for (let y = 0; y < H; y++) {
    const lat = Math.PI * (.5 - (y + .5) / H), s = Math.sin(lat), r = Math.cos(lat), pole = smooth(.70, .96, Math.abs(s));
    for (let x = 0; x < W; x++) {
      const w = x / W * 2 * Math.PI, X = Math.cos(w) * r, Z = Math.sin(w) * r;
      const big = noise(X * 2.3 + 20, s * 9, Z * 2.3 + 20), mid = noise(X * 6.1 + 40, s * 21 + big, Z * 6.1 + 40), fine = noise(X * 15 + 30 + mid, s * 48, Z * 15 + 30), thin = noise(X * 4 + 10, s * 90 + mid * 1.5, Z * 4 + 10);
      const at = clamp(s + (big * .035 + mid * .022 + fine * .011) * broad * 1.7, -1, 1) * 512 + 512, i = Math.min(1023, Math.floor(at)); let t = mix(row[i], row[i + 1], at - i);
      t = clamp(t + mid * .16 + fine * .12 + thin * .13 + big * .08, 0, 1); t = mix(t, .4 + mid * .22 + fine * .18, pole * .7);
      const o = (y * W + x) * 4; for (let k = 0; k < 3; k++) rgba[o + k] = level[Math.round(2048 * clamp(mix(c.dark[k], c.light[k], t) * (1 - .15 * pole), 0, 1))]; rgba[o + 3] = 255;
    }
  }
  return { width: W, height: H, rgba };
}

function of(planet, star) {
  const g = planet.gas, a = air(g, planet.id), { list, soot } = decks(a, g), R0 = planet.radiusEarth * 6.371e6, hours = g.hours || 10, scale = R * 1 && R * a.rows.find(r => r[0] >= 1)[1] / (a.mu * 1e-3 * a.G);
  // Cold giants: tens of metres a second to four hundred; where one side always looks at the star, kilometres a second (Showman and others).
  const wind = g.locked ? mix(150, 2400, smooth(300, 1500, g.teqK)) : 110, c = colours(a, list, soot, g, star), seed = hash(planet.id);
  const swirl = clamp(1.25 - hours / 60, .12, 1) * (soot > .6 && a.G < 14 ? .5 : 1), rows = []; for (let i = 0; i < a.rows.length; i += 6) rows.push(a.rows[i].map(v => +v.toPrecision(5)));
  const deck = list.map(({ q, ...l }) => l), unlike = (v, k) => v.map((x, i) => clamp(x * k[i], .02, 1));
  return {
    dayHours: g.locked ? null : hours, detail: [.007, .06 + .07 * swirl, 1.6 + 1.6 * (1 - swirl)], haze: blend([.45, .58, .85], [.8, .7, .5], soot * .7), rim: clamp(2.2 * scale / R0, .0006, .013), mapGain: 1.05, ringGain: 1,
    storm: [swirl, .25 + .6 * swirl], tones: [unlike(c.dark, [.42, .36, .3]), unlike(c.dark, [.32, .4, .5]), unlike(c.light, [1.08, 1.05, 1]), unlike(c.light, [1, 1.02, 1.06])],
    ...(c.own && { glow: [...c.own, g.locked ? .02 + .5 * smooth(2600, 4500, g.teqK) : 1] }),
    giant: { profile: rows, measuredTo: 0, mu: a.mu, helium: .15, gravity: a.G, endBar: 10000, wind: [[.5, Math.round(wind)]], windNote: 'computed', methane: clamp(5e-4 * 10 ** a.m, 0, g.teqK > 200 ? .006 : .05) * (1 - smooth(900, 1200, g.teqK)), sunlight: g.fluxEarth, layers: deck },
    map: map(g, R0, hours, wind, c, seed), notes: { innerK: Math.round(a.inner), heavy: +(10 ** a.m).toFixed(1), scaleKm: Math.round(scale / 1000), windMs: Math.round(wind), basis: 'computed' }
  };
}
const api = { of }; if (typeof window !== 'undefined') window.GenesisGas = api; if (typeof module !== 'undefined') module.exports = api;
})();
