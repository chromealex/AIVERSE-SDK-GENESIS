/* GENESIS. What a planet without a ground looks like, worked out from its numbers: nobody has taken a picture of one round another star.
 *
 *   GenesisGas.face(planet, star, size) -> a canvas with the planet as seen from afar, for lists and cards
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
  { ru: 'Метановые облака', en: 'Methane clouds', note: 'Иней из метана. Он ложится только там, где холоднее минус 180 градусов.', T: ice(5e-4, 90.7, .117, 1167), tau: 5, cover: .7, tint: [1.02, 1.02, 1], absorb: [.012, .004, .004], colour: [.62, .80, .88] },
  { ru: 'Аммиачные облака', en: 'Ammonia clouds', note: 'Кристаллы аммиачного льда, белые, как облака Юпитера.', T: ice(1.35e-4, 195.4, .0609, 3753), tau: 14, cover: .62, tint: [1, .96, .87], absorb: [.001, .003, .01], colour: [.80, .72, .59] },
  { ru: 'Облака гидросульфида аммония', en: 'Ammonium hydrosulphide clouds', note: 'Соединение аммиака и сероводорода, бурый слой.', T: sulphide, tau: 11, cover: .5, tint: [.84, .58, .36], absorb: [.008, .022, .055], colour: [.62, .46, .33] },
  { ru: 'Водяные облака', en: 'Water clouds', note: 'Вода и лёд. Грозовые башни высотой в десятки километров.', T: ice(8e-4, 273.16, .00612, 6141), tau: 34, cover: .6, kind: 'tower', lightning: true, tint: [.97, .98, 1], absorb: [.002, .002, .002], colour: [.86, .88, .90] },
  { ru: 'Облака хлорида калия', en: 'Potassium chloride clouds', note: 'Крупинки соли, той же, что в удобрениях. Газ здесь горячее печи.', T: fit(12.479, .879, .879), tau: 3, cover: .5, tint: [.92, .92, .95], absorb: [.004, .004, .004], colour: [.66, .68, .72] },
  { ru: 'Облака сульфида цинка', en: 'Zinc sulphide clouds', note: 'Пыль сульфида цинка, тонкая и сероватая.', T: fit(12.527, .63, 1.26), tau: 2, cover: .5, tint: [.88, .87, .80], absorb: [.01, .012, .02], colour: [.60, .60, .56] },
  { ru: 'Облака сульфида натрия', en: 'Sodium sulphide clouds', note: 'Пыль сульфида натрия в раскалённом газе.', T: fit(10.045, .72, 1.08), tau: 8, cover: .55, tint: [.80, .74, .66], absorb: [.012, .018, .028], colour: [.50, .45, .40] },
  { ru: 'Облака сульфида марганца', en: 'Manganese sulphide clouds', note: 'Тёмная пыль сульфида марганца.', T: fit(7.447, .42, .84), tau: 6, cover: .55, tint: [.66, .72, .62], absorb: [.03, .022, .034], colour: [.36, .39, .33] },
  { ru: 'Облака из силикатной пыли', en: 'Silicate clouds', note: 'Каменная пыль: то, что на Земле стало бы песком, здесь висит облаком.', T: fit(6.26, .35, .70), tau: 26, cover: .6, tint: [.93, .85, .74], absorb: [.004, .008, .016], colour: [.62, .54, .45] },
  { ru: 'Облака из железных капель', en: 'Iron clouds', note: 'Капли расплавленного железа. Ниже они испаряются.', T: fit(5.44, .48, .48), tau: 18, cover: .55, tint: [.56, .52, .50], absorb: [.10, .11, .12], colour: [.30, .27, .25] },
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
  if (!seen.length) seen.push({ q: { ru: 'Горячая дымка', en: 'Hot haze', note: 'Слишком жарко, чтобы что-то сгустилось в облака. Газ просто мутный.', tau: 3, cover: .5, tint: [.7, .6, .55], absorb: [.03, .04, .05], colour: [.2, .16, .15] }, base: 2 });
  let above = 0; const out = seen.map((f, i) => { const top = Math.max(f.base / 2.1, above * 1.25); above = f.base; return { q: f.q, name: f.q.ru, en: f.q.en, note: f.q.note, topBar: top, baseBar: f.base, tau: f.q.tau * clamp(Math.sqrt(f.base / .4), .2, 1.2), kind: f.q.kind || 'cumulus', cover: f.q.cover, tint: f.q.tint, absorb: f.q.absorb, lightning: !!f.q.lightning, basis: 'computed' }; });
  if (seen[0].q.en === 'Hot haze' && g.teqK < 1000) Object.assign(out[0], { name: 'Плотная дымка', en: 'Thick haze', note: 'Свет звезды дробит метан, и из обломков собирается бурый смог.', tint: [.95, .78, .56], absorb: [.006, .018, .05], tau: 8 });
  // Light of the star breaks methane up, and the pieces make a brown haze; above 1000 K carbon is in carbon monoxide.
  const soot = smooth(60, 120, g.teqK) * (1 - smooth(850, 1050, g.teqK)), first = out[0].topBar;
  const under = Math.min(first * .92, 1); out.unshift({ name: 'Дымка', en: 'Haze', note: 'Тонкая дымка над облаками.', topBar: under * .24, baseBar: under, tau: .5 + 2.2 * soot, drawn: .06, kind: 'haze', tint: [1, 1, 1], absorb: blend([.002, .004, .008], [.006, .016, .045], soot), basis: 'computed' });
  return { list: out, soot };
}

/* Below the clouds, to the middle: a ball of gas whose pressure grows as the square of its density (polytrope of index 1), which Jupiter keeps to within a few
 * parts in ten. Pressure: Pc = .393 G M^2 / R^4, P = Pc (sin x / x)^2, x = pi r / R. Heat: T ~ P^.24, the slope Jupiter and Saturn have in dive.json, less
 * where it starts hot. Hydrogen turns to metal from about 1 Mbar on, as there: it puts Jupiter's border at .85 of the radius and its middle at 36 Mbar, dive.json has .85 and 40. Light giants are mostly water and rock with a coat of hydrogen, as Uranus. All of it is a model. */
function inside(g, a, R0) {
  const M = g.massEarth * 5.972e24, Pc = Math.max(.393 * 6.674e-11 * M * M / R0 ** 4 / 1e5, 1e6), at = r => { const x = Math.PI * Math.max(r, 1e-6); return Pc * (Math.sin(x) / x) ** 2; }, T0 = a.rows[a.rows.length - 1], end = T0[1] * (1e4 / T0[0]) ** .28, slope = mix(.24, .15, smooth(2000, 6000, end));
  const share = bar => { let lo = 0, hi = 1; for (let i = 0; i < 40; i++) { const m = (lo + hi) / 2; if (at(m) > bar) lo = m; else hi = m; } return +lo.toFixed(3); }, rows = [];
  for (const r of [.97, .94, .9, .85, .8, .7, .6, .5, .4, .3, .2, .1, 0]) { const p = at(r); if (p > 1.5e4) rows.push([r, +p.toPrecision(3), Math.round(end * (p / 1e4) ** slope)]); }
  const l = (name, en, note, from, to) => ({ name, en, note, from, to, basis: 'computed' }), light = g.massEarth < 50 || Pc < 3e6;
  if (light) {
    const coat = clamp(1 - .2 * (R0 / 6.371e6 / 4) - (g.massEarth < 12 ? .15 : 0), .55, .9), core = +clamp(.2 + .5 * (12 / Math.max(g.massEarth, 4)) * .3, .2, .4).toFixed(2), deep = +((coat * .62 + core * .38)).toFixed(2), top = +coat.toFixed(2);
    return { rows, metal: top, core, windEndsKm: 1000, ice: true, layers: [l('Горячий водород', 'Hot hydrogen', 'Водород с гелием и метаном сжат и раскалён. Газ понемногу становится жидкостью, поверхности у неё нет.', 1, top), l('Водяная мантия', 'Watery mantle', 'Горячая плотная жидкость из воды с водородом. Она проводит ток, и в ней рождается магнитное поле.', top, deep), l('Сжатый лёд и углерод', 'Squeezed ice and carbon', 'Вода, аммиак и метан под миллионами атмосфер. Возможно, лёд здесь горячий и проводит ток, а углерод падает алмазами.', deep, core), l('Каменное ядро', 'Rocky core', 'Камень и железо. Насколько оно велико, известно только из расчёта.', core, 0)] };
  }
  const metal = clamp(share(1e6), .3, .985), rain = clamp(share(2.6e6), .25, metal - .015), core = +Math.min(clamp(.5 * (318 / g.massEarth) ** .3, .12, .6), rain - .06).toFixed(3), hot = end > 6000;      // in the hottest helium stays dissolved
  return { rows, metal, core, windEndsKm: 3000, layers: [l('Жидкий водород', 'Liquid hydrogen', 'Водород сжат так, что из газа понемногу становится жидкостью. Поверхности у неё нет.', 1, metal), ...(hot ? [] : [l('Гелиевый дождь', 'Helium rain', 'Водород превращается в металл, а гелий в нём не растворяется и падает каплями.', metal, rain)]), l('Металлический водород', 'Metallic hydrogen', 'Жидкий металл проводит ток. Здесь рождается магнитное поле планеты.', hot ? metal : rain, core), l('Размытое ядро', 'Dilute core', 'Камень и лёд растворены в водороде. Чёткой границы у ядра, скорее всего, нет.', core, 0)] };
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

/// Smooth noise in space, -1..1, for a map that has no seam and no poles. One lattice for all planets: each asks it from a place of its own.
let weave = null;
function cloth(at) {
  const v = weave = weave || (() => { const q = new Float32Array(1 << 18), roll = dice(20231); for (let i = 0; i < q.length; i++) q[i] = roll() * 2 - 1; return q; })(), [ox, oy, oz] = at;
  return (x, y, z) => {
    x += ox; y += oy; z += oz; const i = Math.floor(x), j = Math.floor(y), k = Math.floor(z); x -= i; y -= j; z -= k; x *= x * (3 - 2 * x); y *= y * (3 - 2 * y); z *= z * (3 - 2 * z);
    const a = (k & 63) << 12 | (j & 63) << 6, b = (k & 63) << 12 | (j + 1 & 63) << 6, c = (k + 1 & 63) << 12 | (j & 63) << 6, d = (k + 1 & 63) << 12 | (j + 1 & 63) << 6, p = i & 63, q = i + 1 & 63;
    const e = v[a | p] + (v[a | q] - v[a | p]) * x, f = v[b | p] + (v[b | q] - v[b | p]) * x, g = v[c | p] + (v[c | q] - v[c | p]) * x, h = v[d | p] + (v[d | q] - v[d | p]) * x, m = e + (f - e) * y; return m + (g + (h - g) * y - m) * z;
  };
}

/* What colours the clouds besides themselves: next to nothing is needed, and which of it a planet has nobody can tell from afar. So the seed takes one of
 * those that chemistry allows there: phosphorus, sulphur and hydrocarbons in the cold, alkali metals and soot in the warm, oxides of metals in the hot.
 * What a kind of cloud is multiplied by, linear. */
const STAINS = {
  ice: [[1.05, .98, .82], [1.02, .86, .66], [1, .70, .42], [1.02, .62, .44], [.92, .84, .92], [.80, .94, 1.04], [1.04, .92, .58]],
  warm: [[1, .95, .86], [.84, .92, 1.05], [1, .84, .76], [.90, .98, .86], [.96, .86, 1], [1.05, .88, .60]],
  hot: [[1, .86, .68], [1.04, .72, .50], [.80, .90, 1.06], [.98, .78, .82], [.88, .94, .80]],
};
/// The character of a planet, drawn from its seed within what its numbers allow. Two planets with the same numbers still differ in all of this.
function character(g, id, soot, c) {
  const seed = hash(id), roll = dice(seed ^ 0x51ab7e11), from = (a, b) => mix(a, b, roll()), T = Math.max(g.teqK, g.ownK || 0);
  const own = !!g.ownK && g.ownK > 500, kind = g.locked ? 'locked' : own && roll() < .55 ? 'patchy' : soot > .3 && roll() < .5 || roll() < .16 ? 'hazy' : 'banded';
  const veil = clamp((kind === 'hazy' ? from(.35, .62) : kind === 'patchy' ? from(0, .2) : kind === 'locked' ? from(0, .4) : from(0, .3)) + (soot > .3 ? .1 * soot : 0), 0, .72);
  const stains = STAINS[T < 450 ? 'ice' : T < 1300 ? 'warm' : 'hot'], pick = k => blend([1, 1, 1], stains[Math.floor(roll() * stains.length)], k * (1 - .75 * c.bare)), shade = from(.86, 1.12);
  const light = c.light.map(v => v * shade), deep = from(.5, 1.05), pal = [light, c.dark.map(v => v * deep), null, null];
  { const a = pick(from(.5, 1)), b = pick(from(.6, 1)), d = pick(from(.3, .9)), cold = from(0, 1); pal[0] = light.map((v, i) => v * a[i]); pal[1] = pal[1].map((v, i) => v * b[i]); pal[2] = blend(pal[0], pal[1], from(.3, .7)).map((v, i) => v * d[i]); pal[3] = blend(pal[1], pal[0], from(.1, .6)).map((v, i) => v * mix(1, [.8, .92, 1.1][i], cold)); }
  const flat = pal.map(q => q.map(v => clamp(v, .004, .97)));      // light, dark, a third kind of band, the poles
  return { seed, roll, from, kind, veil, pal: flat, lean: +from(-.30, .22).toFixed(3) };
}

/// Bands from the equator to each pole, as wide as the winds and the turning of the planet let them be (Rhines), but no two alike.
function belts(n, q) {
  const { roll, from, kind } = q, like = from(.15, .8), out = [], wide = [], first = roll() < .68 ? 0 : 1, uneven = from(.3, .85), zone = from(.35, .95) / n * (kind === 'locked' ? 1.5 : 1), off = from(-.3, .3) * zone;
  const band = i => ({ dark: (i + first) % 2, tone: from(0, .38), odd: roll() < .24 ? from(.4, 1) : 0, soft: from(.05, .5), wave: roll() < .35 ? from(.1, .5) * (kind === 'locked' ? .25 : 1) : 0, many: 3 + Math.floor(roll() * 22), phase: from(0, 6.28), skew: from(-1.2, 1.2), torn: from(.25, 1.3) });
  const middle = band(0); out.push({ ...middle, lo: -zone + off, hi: zone + off });
  for (let i = 1, x = zone; x < 1.05; i++) { const w = mix(1, from(.25, 2.1), uneven) / n; wide.push(w); out.push({ ...band(i), lo: x + off, hi: x + w + off }); x += w; }
  for (let i = 1, x = zone; x < 1.05; i++) { const w = mix(mix(1, from(.25, 2.1), uneven) / n, wide[i - 1] || 1 / n, like); out.unshift({ ...band(i), lo: -x - w + off, hi: -x + off }); x += w; }
  return out;
}

/// Storms large enough to be told apart, each at a place of its own; how many, how large and of what colour hangs on the seed.
function spots(R0, wind, q, list, swirl) {
  const { from, roll, pal, kind } = q, out = [], many = Math.round((kind === 'locked' ? from(0, 1.4) : kind === 'hazy' ? from(0, 2.6) : from(0, 7)) * clamp(swirl + .3, .3, 1)), white = blend(pal[0], [.9, .9, .88], .5), rust = pal[1].map((v, i) => clamp(v * [1.25, .82, .66][i], .004, .9)), deep = pal[1].map((v, i) => v * [.62, .66, .76][i]);
  const calm = list.filter(b => b.lo > -.86 && b.hi < .86);
  for (let i = 0; i < many * 3 && out.length < many; i++) {
    const b = calm[Math.floor(roll() * calm.length)]; if (!b) break; const lat = mix(b.lo, b.hi, from(.3, .7)) * 90, tall = clamp((b.hi - b.lo) * Math.PI / 2 * from(.45, .95), .025, i ? .13 : .24) * (i ? from(.35, 1) : 1), wide = tall * from(1.15, 2.3); if (Math.abs(lat) < 6) continue;
    const lon = from(-180, 180); if (out.some(s => Math.abs(s.lat - lat) < 14 && Math.abs((s.lon - lon + 540) % 360 - 180) < 34)) continue;
    const look = roll(), tint = look < .4 ? white : look < .7 ? rust : look < .85 ? pal[2] : deep;
    out.push({ kind: look >= .85 ? 'dark' : 'oval', lat: +lat.toFixed(2), lon: +lon.toFixed(2), km: [Math.round(wide * R0 / 1e3), Math.round(tall * R0 / 1e3)], wallKm: look >= .85 ? 3 : 8, depthKm: look >= .85 ? 12 : 0, spin: +((lat < 0 ? 1 : -1) * from(.8, 3.2)).toFixed(2), windMs: Math.round(clamp(wind * .8, 40, 300)), tint: [...tint.map(v => +v.toFixed(4)), +from(.28, .58).toFixed(2)] });
  }
  if (kind !== 'locked') for (const s of [1, -1]) if (roll() < .4) { const w = from(.05, .13) * R0 / 1e3; out.push({ kind: 'eye', lat: s * 89.5, lon: 0, km: [Math.round(w), Math.round(w)], eyeKm: Math.round(w * .24), wallKm: 18, depthKm: 14, spin: s * from(4, 8), windMs: Math.round(clamp(wind, 60, 250)), tint: [...pal[3].map(v => +(v * .3).toFixed(4)), .75] }); }
  return out;
}

/// The map: its bands, torn at their edges and drawn out by the wind; the shader folds it by ever finer eddies. 180 W on the left, north on top, sRGB.
function map(q, list, storms, R0, tears, W, H) {
  const rgba = new Uint8ClampedArray(W * H * 4), { from, kind, veil, pal } = q, at = [from(0, 64), from(0, 64), from(0, 64)], noise = cloth(at), N = 1024, tone = new Float32Array(N + 1), odd = new Float32Array(N + 1), torn = new Float32Array(N + 1);
  // Along a meridian: 0 dark, 1 light; how much of the third colour; how ragged.
  const fine = from(.04, .26), often = from(9, 34), soft = kind === 'hazy' ? 2.2 : 1;
  for (let i = 0; i <= N; i++) {
    const y = i / N * 2.2 - 1.1; let a = 0, b = 0, c = 0, w = 0;
    for (const l of list) { const s = clamp(l.soft * soft, .05, .95) * (l.hi - l.lo) * .55 + .004, k = smooth(l.lo - s, l.lo + s, y) * (1 - smooth(l.hi - s, l.hi + s, y)); if (k <= 0) continue; a += k * (l.dark ? l.tone : 1 - l.tone); b += k * l.odd; c += k * l.torn; w += k; }
    w = w || 1; tone[i] = a / w + fine * (noise(y * often, 3.7, 1.3) + .6 * noise(y * often * 2.7, 9.1, 4.2)); odd[i] = b / w; torn[i] = c / w;
  }
  const waves = list.filter(l => l.wave), rag = from(.5, 1.5) / Math.sqrt(list.length / 2) * tears, long = from(1.3, 3.4), streak = from(.05, .22), level = new Uint8Array(2049), polar = from(.62, .9), pale = blend(pal[0], pal[1], .42), blotch = kind === 'patchy' ? from(.35, .75) : 0, chevron = kind === 'locked' ? from(.25, .95) : 0, hot = from(.15, .75);
  for (let i = 0; i <= 2048; i++) level[i] = srgb(i / 2048);
  const X = new Float32Array(W), Z = new Float32Array(W), lon = new Float32Array(W); for (let x = 0; x < W; x++) { lon[x] = ((x + .5) / W * 2 - 1) * Math.PI; X[x] = Math.cos(lon[x]); Z[x] = -Math.sin(lon[x]); }
  for (let y = 0; y < H; y++) {
    const lat = Math.PI * (.5 - (y + .5) / H), v = lat / (Math.PI / 2), r = Math.cos(lat), s = Math.sin(lat), pole = smooth(polar, 1, Math.abs(v)), near = waves.filter(l => v > l.lo - .12 && v < l.hi + .12), sharp = 1 - .55 * veil;
    for (let x = 0; x < W; x++) {
      const px = X[x] * r, pz = Z[x] * r, big = noise(px * long, s * 7, pz * long), mid = noise(px * long * 2.8 + 11, s * 19 + big, pz * long * 2.8), thin = noise(px * 3.6 + 23, s * 70 + mid * 1.4, pz * 3.6); let to = v, plume = 0;
      for (const l of near) { const k = Math.exp(-(((v - l.hi) / Math.max(l.hi - l.lo, .05)) ** 2) * 3), u = lon[x] * l.many + l.phase + (v - l.hi) * l.skew * 14 + big * 2.2; plume += k * l.wave * Math.sin(u) * (l.hi - l.lo) * .5 * (.6 + big); }
      if (chevron) to += chevron * .12 * Math.cos(lon[x] - hot) * (Math.abs(v) - .3) * (1 - Math.abs(v));      // the wind of a locked planet bends its bands to the point the star stands over
      const i0 = clamp((to + 1.1) / 2.2, 0, 1) * N | 0, ragged = torn[i0] * rag, i = clamp((to + plume + (big * .05 + mid * .028) * ragged + 1.1) / 2.2, 0, .9999) * N, k = i | 0, f = i - k;
      let t = tone[k] + (tone[k + 1] - tone[k]) * f, o = odd[k] + (odd[k + 1] - odd[k]) * f; t += mid * .13 * ragged + thin * streak + big * .07;
      if (blotch) t = mix(t, .5 + 1.1 * big + .7 * mid, blotch); if (chevron) t += .22 * chevron * smooth(.1, -.9, Math.cos(lon[x] + .5 + hot * .4)) * r;      // clouds of the night, driven past the morning line
      t = mix(t, .5 + mid * .3 + thin * .2, pole * .6); t = clamp(mix(t, .58, veil * .72), 0, 1); o = clamp(o * (.8 + mid) * sharp, 0, 1);
      const p = (y * W + x) * 4; for (let c = 0; c < 3; c++) { let col = pal[1][c] + (pal[0][c] - pal[1][c]) * t; col += (pal[2][c] * (.75 + .5 * t) - col) * o; col += (pal[3][c] * (.7 + .6 * t) - col) * pole * .75; col += (pale[c] - col) * veil * .3; rgba[p + c] = level[2048 * clamp(col, 0, 1) | 0]; } rgba[p + 3] = 255;
    }
  }
  // The great storms, for those who look at the map alone: the scene winds them up by itself at the same places.
  for (const q of storms) {
    const h = q.km[1] * 500 / R0, w = q.km[0] * 500 / R0, la = q.lat * Math.PI / 180, lo = q.lon * Math.PI / 180, c0 = Math.cos(la); if (q.kind === 'eye') continue;
    for (let y = Math.max(0, Math.floor((.5 - (la + h * 1.1) / Math.PI) * H)), y1 = Math.min(H - 1, Math.ceil((.5 - (la - h * 1.1) / Math.PI) * H)); y <= y1; y++) {
      const v = (Math.PI * (.5 - (y + .5) / H) - la) / h, a = Math.ceil(w * 1.1 / c0 / (2 * Math.PI) * W), m = Math.round((lo / (2 * Math.PI) + .5) * W);
      for (let d = -a; d <= a; d++) { const u = d / W * 2 * Math.PI * c0 / w, k = (1 - smooth(.6, 1.05, Math.hypot(u, v))) * q.tint[3]; if (k <= 0) continue; const p = (y * W + (m + d + W) % W) * 4; for (let c = 0; c < 3; c++) rgba[p + c] = mix(rgba[p + c], srgb(q.tint[c]), k); }
    }
  }
  return { width: W, height: H, rgba };
}

/* A giant with a layer one can breathe in, which nature does not make: nitrogen and oxygen are heavier than hydrogen and would sink (docs/eola.md).
 * gas.breath: { bar, kelvin } of the height where people live. The air is the Earth's from there up and down, warmer below by the dry adiabat, never colder than 210 K. */
function breathing(g) {
  const { bar, kelvin } = g.breath, rows = [], from = Math.log(2e-4), to = Math.log(1000), n = 300;
  for (let i = 0; i < n; i++) { const p = Math.exp(mix(from, to, i / (n - 1))); rows.push([p, Math.max(kelvin * (p / bar) ** (p < bar ? .19 : .24), 210)]); }
  const q = (k, colour) => ({ ...MATTER[k], colour }), l = (k, colour, name, en, note, topBar, baseBar, tau, cover, kind, more) => ({ q: q(k, colour), name, en, note, topBar, baseBar, tau, kind, cover, tint: [1, .985, .96], absorb: [.0005, .001, .002], lightning: false, basis: 'computed', ...more });
  const list = [
    { name: 'Дымка', en: 'Haze', note: 'Тонкая дымка над облаками.', topBar: .06, baseBar: .30, tau: .12, drawn: .5, kind: 'haze', tint: [1, 1, 1], absorb: [.001, .002, .004], basis: 'computed' },
    l(3, [.80, .72, .66], 'Перистые облака', 'Cirrus', 'Тонкие полосы льда высоко над городом.', .36, .50, .5, .35, 'cirrus'),
    l(3, [.78, .68, .58], 'Облачная палуба', 'Cloud deck', 'Вода, как на Земле. Из палубы поднимаются башни до высоты города.', bar * 1.10, bar * 1.75, 30, .72, 'cumulus'),
    l(3, [.44, .30, .24], 'Грозовые башни', 'Storm towers', 'Глубже жарко и темно, там идут дожди и бьют молнии.', bar * 2.6, bar * 7, 40, .6, 'tower', { lightning: true, tint: [.96, .84, .72], absorb: [.002, .006, .014] })];
  return { a: { rows, mu: 28.9, m: 0, G: g.gravityG * 9.80665, inner: 120, deep: true }, list, soot: 0, pal: [[.80, .74, .70], [.24, .34, .45], [.40, .55, .52], [.44, .40, .55]] };
}

function of(planet, star, wide = 512) {
  const g = planet.gas, name = planet.id + (g.seed ?? ''), own = g.breath && breathing(g), a = own ? own.a : air(g, planet.id), { list, soot } = own || decks(a, g), R0 = planet.radiusEarth * 6.371e6, luck = dice(hash(name) ^ 0x2c1b3c6d), scale = R * a.rows.find(r => r[0] >= 1)[1] / (a.mu * 1e-3 * a.G);
  // Heavy planets turn faster (Snellen and others 2014); by how much one differs from the next is a guess.
  const hours = g.hours || +clamp(10.5 * (g.massEarth / 318) ** -.12 * mix(.62, 1.7, luck()), 5, 24).toFixed(1);
  // Cold giants: tens of metres a second to four hundred; where one side always looks at the star, kilometres a second (Showman and others).
  const wind = g.locked ? mix(150, 2400, smooth(300, 1500, g.teqK)) * mix(.75, 1.2, luck()) : mix(45, 420, luck() ** 1.8), c = colours(a, list, soot, g, star), omega = 2 * Math.PI / (hours * 3600), n = clamp(Math.sqrt(2 * omega * R0 / wind) * .62, 1.3, 11);
  const q = character(g, name, soot, c); if (own) q.pal = own.pal;
  const swirl = clamp((1.25 - hours / 60) * mix(.45, 1.1, luck()) * (1 - .6 * q.veil), g.locked && hours > 60 ? 0 : .1, 1), bold = clamp((.25 + .6 * swirl) * mix(.6, 1.15, luck()) * (1 - .55 * q.veil), .08, .95);
  const bands = belts(n, q), storms = spots(R0, wind, q, bands, swirl), rows = []; for (let i = 0; i < a.rows.length; i += 6) rows.push(a.rows[i].map(v => +v.toPrecision(5)));
  const deck = list.map(({ q, ...l }) => l), unlike = (v, k) => v.map((x, i) => clamp(x * k[i], .02, 1)), [light, dark, , cold] = q.pal;
  return {
    dayHours: g.locked ? null : hours, detail: [.007, (.06 + .07 * swirl) * (1 - .5 * q.veil), 1.6 + 1.6 * (1 - swirl)], haze: blend([.45, .58, .85], [.8, .7, .5], clamp(soot * .7 + q.veil * .25, 0, 1)), rim: clamp(2.2 * scale / R0, .0006, .013), mapGain: 1.05, ringGain: 1,
    storm: [swirl, bold], tones: [unlike(dark, [.42, .36, .3]), unlike(cold, [.32, .4, .5]), unlike(light, [1.08, 1.05, 1]), unlike(blend(cold, light, .6), [1, 1.02, 1.06])], seed: (1 + q.seed % 16000) * 1024, lean: q.lean, spots: storms,
    ...(c.own && { glow: [...c.own, g.locked ? .02 + .5 * smooth(2600, 4500, g.teqK) : 1] }),
    giant: { ...(own && { breath: true }), profile: rows, measuredTo: 0, mu: a.mu, helium: .15, gravity: a.G, endBar: 10000, wind: [[.5, Math.round(wind)]], windNote: 'computed', methane: own ? 0 : clamp(5e-4 * 10 ** a.m, 0, g.teqK > 200 ? .006 : .015) * (1 - smooth(900, 1200, g.teqK)), sunlight: g.fluxEarth, layers: deck, inside: inside(g, a, R0) },
    map: map(q, bands, storms, R0, .6 + swirl, wide, wide), notes: { innerK: Math.round(a.inner), heavy: +(10 ** a.m).toFixed(1), scaleKm: Math.round(scale / 1000), windMs: Math.round(wind), hours, bands: bands.length, look: q.kind, veil: +q.veil.toFixed(2), storms: storms.length, basis: 'computed' }
  };
}
/// The planet as a small picture for a list or a card, painted from the same map as the ball in the scene, so that both are one planet. A canvas, 10 to 20 ms.
function face(planet, star, n = 192, fill = .92) {
  const { map: { width: W, height: H, rgba }, glow } = shaded(planet, star, 160), canvas = document.createElement('canvas'), g = canvas.getContext('2d'); canvas.width = canvas.height = n;
  const im = g.createImageData(n, n), r = n / 2 * fill, L = [-.52, .36, .775], tilt = .2, ct = Math.cos(tilt), st = Math.sin(tilt), back = new Float32Array(256); for (let i = 0; i < 256; i++) back[i] = (i / 255) ** 2.2;
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
    const u = (x + .5 - n / 2) / r, v = (n / 2 - y - .5) / r, d = Math.hypot(u, v), alpha = clamp((1 - d) * r + .5, 0, 1); if (!alpha) continue; const z = Math.sqrt(Math.max(1 - d * d, 0)), Y = v * ct + z * st, Z = z * ct - v * st;
    const a = (Math.atan2(u, Z) / (2 * Math.PI) + .5) * W - .5, b = clamp((.5 - Math.asin(clamp(Y, -1, 1)) / Math.PI) * H - .5, 0, H - 1.001), i = Math.floor(a), j = Math.floor(b), p = a - i, q = b - j, at = (k, l) => ((l * W + (k + W) % W) * 4), o = (y * n + x) * 4;
    const m0 = u * L[0] + v * L[1] + z * L[2], day = Math.max(m0, 0) ** .85 * 1.12 + .012;
    for (let c = 0; c < 3; c++) { const t = mix(mix(back[rgba[at(i, j) + c]], back[rgba[at(i + 1, j) + c]], p), mix(back[rgba[at(i, j + 1) + c]], back[rgba[at(i + 1, j + 1) + c]], p), q); im.data[o + c] = srgb(t * day + (glow ? glow[c] * mix(glow[3], 1, smooth(-.35, .75, m0)) * (.45 + .4 * z) : 0)); }
    im.data[o + 3] = 255 * alpha;
  }
  g.putImageData(im, 0, 0); return canvas;
}
/// gas.dark 0..1: how much of the usual brightness is left of a planet under dark haze, as TrES-2 b and its like, which send back a few hundredths of the light.
function shaded(planet, star, wide) {
  const v = of(planet, star, wide), k = planet.gas && planet.gas.dark; if (!k) return v;
  const m = k ** (1 / 2.2), d = v.map.rgba; for (let i = 0; i < d.length; i++) if (i % 4 < 3) d[i] *= m; return { ...v, haze: v.haze.map(x => x * k), tones: v.tones.map(t => t.map(x => x * k)) };
}
/// For who could live in it: the temperature at one bar, K, the pressure where water is as warm as 15 C (1e6: nowhere) and the mean weight of a molecule of its gas.
const level = (gas, id) => { const a = air(gas, id), at = a.rows.find(r => r[1] >= 288); return { barK: a.rows.find(r => r[0] >= 1)[1], bar: at ? Math.max(at[0], .01) : 1e6, mu: a.mu }; };
const api = { of: shaded, face, level }; if (typeof window !== 'undefined') window.GenesisGas = api; if (typeof module !== 'undefined') module.exports = api;
})();
