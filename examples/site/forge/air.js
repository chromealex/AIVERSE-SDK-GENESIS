// The atmosphere of a world: what its pressure is, which gases the world can hold, and what condenses in it and falls. Only numbers, no page:
// the tab (forge.js, nature.js), any other page and tests/air.mjs use it.
//
//   GenesisAir.pressure(times, m, r)     Pa at the ground under `times` the mass of the Earth's atmosphere on a world of m Earth masses and r Earth radii
//   GenesisAir.holds(gas, world)         whether the gas stays for billions of years: {holds, ratio}
//   GenesisAir.most(gas, world)          the largest share (0..1) this gas may have there, and why: {share, why}
//   GenesisAir.mixed(set, base)          shares of all gases, their sum 1: what is set stays, the rest is filled as in `base`
//   GenesisAir.rain(world)               {clouds: [...], falls: the layer that rains, precipitation: for the scene, or null, why: a key of WHY, ph}
//   GenesisAir.LIKE                      ready mixtures: Earth, Venus, Mars, Titan
//
// world: {pa, k: K at the ground, g: gravity of the Earth's, mix: {n2, o2, co2, h2o, ch4, nh3, so2, h2, he, ar}, sea: open water there, flux: light, the Earth's, xuv: the
// hard light of the star, the Earth's, escape: km/s, teq: K}. The shares are of the dry gas, h2o apart from them: over a sea it follows from the warmth.
//
// Simplified, and said so in docs/own-system.md: one mean column for the whole world, a lapse rate a quarter below the dry one, close to it under an atmosphere as heavy as that of Venus, no chemistry but the rules below.
(root => {
'use strict';
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), R = 8.314462618, G0 = 9.80665, EARTH = 98500;      // Pa: 5.148e18 kg over the whole globe (Trenberth & Smith 2005), land and hills in it
// g/mol, and the heat of a mole at constant pressure, J/K, near 250 K (NIST Chemistry WebBook).
const GAS = { n2: [28.013, 29.1], o2: [31.999, 29.2], co2: [44.01, 36], h2o: [18.015, 33.6], ch4: [16.043, 34], nh3: [17.031, 34.5], so2: [64.066, 38], h2: [2.016, 28.5], he: [4.003, 20.8], ar: [39.948, 20.8] }, ALL = Object.keys(GAS);
const mean = (mix, k) => { let s = 0, w = 0; for (const g of ALL) { const x = mix[g] || 0; s += x * GAS[g][k]; w += x; } return w ? s / w : GAS.n2[k]; }, molar = mix => mean(mix, 0), heat = mix => mean(mix, 1);
/// The weight of a thin layer of gas over a square metre: M g / (4 pi r^2). Venus 93 bar, Mars 6.6 mbar, Titan 1.45 bar from the masses of their atmospheres.
const pressure = (times, m, r) => EARTH * times * m / r ** 4, times = (pa, m, r) => pa * r ** 4 / (EARTH * m);

// ---- what a world can hold -----------------------------------------------------------------------------------------------------
// Where the air ends it is much hotter than below: the hard light of the star heats it, carbon dioxide cools it. Fitted on the Earth (1000 K), Mars (210), Venus (275) and Titan (150).
const topK = w => (w.teq || 255) * (1 + (w.mix && w.mix.co2 > .5 ? .2 : 2.9) * (w.xuv ?? w.flux ?? 1) ** .25);
/// A gas stays when the speed of its molecules there is less than a fifth of the speed of escape (Jeans; the usual rule of a sixth would take methane from Titan). Hydrogen and
/// helium leave in a wind as well: an eighth, so that Venus has lost both.
function holds(gas, w) { const v = Math.sqrt(3 * R * topK(w) / (GAS[gas][0] / 1e3)) / 1e3, ratio = w.escape / v; return { holds: ratio > (gas === 'h2' || gas === 'he' ? 8 : 5), ratio }; }
function most(gas, w) {
  if (gas === 'n2') return { share: 1 }; const mix = w.mix || {};
  if (gas !== 'h2o' && !holds(gas, w).holds) return { share: gas === 'h2' || gas === 'he' ? 2e-5 : 1e-6, why: gas === 'h2' || gas === 'he' ? 'light' : 'flies' };
  if (gas === 'co2' && w.k) { const most = clamp(frostPa(w.k) / Math.max(w.pa, 1), 0, 1); if (most < .97) return { share: most, why: 'frost' }; }
  if (gas === 'ch4') { const lid = methanePa(w.k || 300) / Math.max(w.pa, 1), burn = (mix.o2 || 0) > .01 ? .003 : 1; return burn < lid ? { share: burn, why: burn < 1 ? 'burns' : undefined } : { share: Math.min(1, lid), why: 'liquid' }; }
  if (gas === 'o2') return (mix.h2 || 0) > .04 ? { share: .01, why: 'bang' } : { share: w.sea ? .35 : .9, why: 'fire' };      // over a third of oxygen even wet woods burn (Lenton & Watson 2000); a dry world may have lost the hydrogen of its sea and kept the oxygen
  if (gas === 'h2' && (mix.o2 || 0) > .01) return { share: .04, why: 'bang' };                                    // the least hydrogen that burns in air
  if (gas === 'nh3') { const lid = ammoniaPa(w.k || 300) / Math.max(w.pa, 1); if (w.sea) return { share: 1e-5, why: 'solves' }; if ((mix.h2 || 0) < .1) return { share: Math.min(1e-4, lid), why: 'light-breaks' }; return { share: Math.min(.01, lid), why: 'liquid' }; }
  if (gas === 'so2') return w.sea ? { share: 1e-5, why: 'solves' } : { share: .05, why: 'dust' };
  if (gas === 'h2o') return { share: clamp(vapourPa(w.k || 288) / Math.max(w.pa, 1), 0, .5), why: 'liquid' };
  if (gas === 'ar') return { share: .05, why: 'rocks' };
  return { share: 1 };
}
/// All shares, sum 1. set: what somebody has asked for; base: what is there otherwise. When the asked ones are more than the whole they shrink together.
function mixed(set, base = LIKE.earth) {
  const out = {}; let asked = 0; for (const g of ALL) if (g !== 'h2o' && set[g] != null) { out[g] = Math.max(0, set[g]); asked += out[g]; }
  if (asked > 1) for (const g in out) out[g] /= asked; const left = Math.max(0, 1 - asked); let rest = 0; for (const g of ALL) if (g !== 'h2o' && set[g] == null) rest += base[g] || 0;
  for (const g of ALL) if (g !== 'h2o' && set[g] == null) out[g] = rest ? left * (base[g] || 0) / rest : g === 'n2' ? left : 0;
  return out;
}
// Shares of the dry gas: NASA planetary fact sheets; Venus: de Bergh et al. 2006 (SO2 150 ppm, water 30 ppm); Titan at the ground: Niemann et al. 2010. times: the mass of the atmosphere, the Earth's.
const LIKE = {
  earth: { times: 1, n2: .7808, o2: .2095, ar: .0093, co2: 4.2e-4, ch4: 1.9e-6, h2: 5e-7, he: 5.2e-6 }, venus: { times: 93, co2: .965, n2: .035, so2: 1.5e-4, ar: 7e-5, he: 1.2e-5, h2o: 3e-5 },
  mars: { times: .0049, co2: .951, n2: .0259, ar: .0194, o2: .0016, h2o: 2e-4 }, titan: { times: 1.73, n2: .942, ch4: .0565, h2: 1e-3, ar: 4e-5 },
};

// ---- what condenses ------------------------------------------------------------------------------------------------------------------
// Pressure of the vapour over its liquid or ice, Pa. Water and carbon dioxide and methane as in src/ExoplanetColumn.h; sulphuric acid: Kulmala & Laaksonen 1990; ammonia ice: Atreya 1986.
const vapourPa = t => 611 * Math.exp(2.5e6 / 461.5 * (1 / 273.16 - 1 / Math.min(t, 647))), frostPa = t => 5.18e5 * Math.exp(Math.min(26100 / R * (1 / 216.58 - 1 / Math.max(t, 20)), 50));
const methanePa = t => 11696 * Math.exp((t >= 90.69 ? 8190 : 9130) / R * (1 / 90.69 - 1 / Math.max(t, 20))), ammoniaPa = t => 1e5 * Math.exp(10.53 - 2161 / t - 86596 / t ** 2);
const nitrogenPa = t => 12520 * Math.exp((t >= 63.15 ? 5900 : 6900) / R * (1 / 63.15 - 1 / Math.max(t, 20)));      // 1.4 Pa over the frost of Triton at 38 K, 1 bar at 77
const acidPa = t => 101325 * Math.exp(-10156 / 360.15 + 16.259 + 10156 * (1 / 360.15 - 1 / t + .38 / (905 - 360.15) * (1 + Math.log(360.15 / t) - 360.15 / t)));
// of: the name for the scene; melts: K, colder it falls as ice; gone: K where falling drops of acid break up into vapour (Venus's haze ends at 31 km, 495 K);
// colour of drops and haze, linear; dropMm: rain on the Earth; Venus: Knollenberg & Hunten 1980; Titan: Lorenz 1993; snow and crystals are of our choice.
const KIND = {
  h2o: { of: 'water', psat: vapourPa, melts: 273, dropMm: 2, seeKm: 4, color: [.8, .84, .9] }, acid: { of: 'acid', psat: acidPa, melts: 230, gone: 495, dropMm: .008, seeKm: 1, color: [.93, .86, .66] },
  ch4: { of: 'methane', psat: methanePa, melts: 90.7, dropMm: 9, seeKm: 5, color: [.86, .62, .34] }, nh3: { of: 'ammonia', psat: ammoniaPa, melts: 195, dropMm: .1, seeKm: 3, color: [.95, .92, .84] }, co2: { of: 'carbonDioxide', psat: frostPa, melts: 1e4, dropMm: .1, seeKm: 3, color: [.95, .95, .97] },
};
/// Height and pressure where the air has the temperature t, going up from the ground; the lapse rate comes to 7.3 K/km on the Earth (6.5 measured), 7.8 on Venus (7.7), .94 on Titan (about 1).
function column(w) {
  const mu = molar(w.mix) / 1e3, cp = heat(w.mix) * (w.k > 500 ? 1.3 : 1), lapse = (w.pa > 1e6 ? .94 : .75) * mu * w.g * G0 / cp, power = mu * w.g * G0 / (R * lapse), skin = Math.min(w.k * .98, Math.max(20, (w.teq || w.k * .88) * .84));
  return { lapse, top: (w.k - skin) / lapse, skin, height: R * w.k / (mu * w.g * G0), at: t => (w.k - t) / lapse, t: z => Math.max(skin, w.k - lapse * z), pa: z => w.pa * Math.max(1 - lapse * z / w.k, 1e-6) ** power };
}
function rain(w) {
  if (!(w.pa > 100) || !(w.k > 20)) return { clouds: [], falls: null, precipitation: null, why: 'thin', ph: null };
  const mix = w.mix, c = column(w), clouds = [], damp = w.sea ? Math.min(.77 * vapourPa(w.k) / w.pa, .9) : Math.min(mix.h2o || 0, vapourPa(w.k) / w.pa);
  // Light makes acid of sulphur dioxide and water high in the air, as much as there is of the scarcer one; below the clouds of Venus there are some 10 ppm of it (Oschlisniok et al. 2012).
  const acid = !w.sea && (w.flux ?? 1) > .01 ? Math.min(mix.so2 || 0, damp, 1e-5) : 0, share = { h2o: damp, acid: acid > 1e-7 ? acid : 0, ch4: mix.ch4 || 0, nh3: mix.nh3 || 0, co2: mix.co2 || 0 };
  for (const k in KIND) {
    const q = KIND[k], x = share[k]; if (x < (k === 'h2o' ? 1e-4 : 1e-7)) continue;
    const over = z => c.pa(z) * x / q.psat(c.t(z)); let base = -1; const n = 240; for (let i = 0; i <= n; i++) if (over(c.top * i / n) >= 1) { base = c.top * i / n; break; } if (base < 0) continue;
    let lid = base; for (let i = 0; i <= n; i++) { const z = base + (c.top - base) * i / n; if (over(z) >= 1 && q.psat(c.t(z)) > q.psat(c.t(base)) * .02) lid = z; }
    const at = c.t(base), hot = q.gone ? Math.max(0, c.at(q.gone)) : 0;
    // Drops dry up in the air below the clouds. Those that fall from less than .6 of the scale height come down (rain on the Earth from 4 km, on Titan from 10); acid falls until the heat breaks it.
    const end = q.gone ? hot : base < .6 * c.height ? 0 : base * .45, cold = (end > 0 ? c.t(end) : w.k) < q.melts;
    clouds.push({ kind: k, of: q.of, baseM: Math.round(base), topM: Math.round(Math.max(lid, base + .15 * c.height)), endM: Math.round(end), frozen: k === 'co2' || cold && at < q.melts, dropMm: cold && k === 'h2o' ? 3 : q.dropMm, seeKm: q.seeKm, color: q.color, share: x });
  }
  // What one sees and feels below: a rain that comes down before one that does not, then the lowest.
  const falls = clouds.slice().sort((a, b) => (a.endM > 0) - (b.endM > 0) || (a.kind === 'acid' ? -1 : b.kind === 'acid' ? 1 : 0) || a.baseM - b.baseM)[0] || null;
  // Rain of water takes up what the air holds: the strength of dissolved SO2 and CO2 (Seinfeld & Pandis 2016: Henry's constants 1.23 and .034 M/atm, first dissociation .013 and 4.3e-7). Clean rain on the Earth: 5.6.
  const ph = falls && falls.kind === 'h2o' && !falls.frozen ? -Math.log10(Math.sqrt((1.23 * .013 * (mix.so2 || 0) + .034 * 4.3e-7 * (mix.co2 || 0)) * w.pa / 101325 + 1e-14)) : null;
  const why = !clouds.length ? 'none' : falls.kind === 'acid' ? falls.endM ? 'acid-high' : 'acid' : falls.kind === 'h2o' ? ph !== null && ph < 5 ? (mix.so2 || 0) * 1.6e-2 > (mix.co2 || 0) * 1.5e-8 ? 'sour' : 'soda' : falls.endM ? 'virga' : falls.frozen ? 'snow' : 'water' : falls.of;
  const one = l => ({ of: l.of, baseM: Math.max(l.baseM, l.endM + 100), topM: Math.max(l.topM, l.baseM + 300), endM: l.endM, dropMm: l.dropMm, seeKm: l.seeKm, color: l.color, ...(l.frozen && { frozen: true }) });
  return { clouds, falls, precipitation: falls && one(falls), why, ph: ph === null ? null : +ph.toFixed(1) };
}
/// Haze of tar as on Titan: light makes it of methane where carbon dioxide and oxygen do not burn it (Trainer et al. 2006: from a tenth as much methane as carbon dioxide). The share of the light it takes, Titan's .5 at most.
const haze = mix => (mix.o2 || 0) > 1e-3 || (mix.ch4 || 0) < 1e-3 || mix.ch4 < .1 * (mix.co2 || 0) ? 0 : +(.5 * Math.min(1, mix.ch4 / .02)).toFixed(3);
/// The thick deck of acid the climate knows (src/ExoplanetCloud.h): only under an atmosphere as heavy as that of Venus.
const deck = w => w.pa > 1e6 && (w.mix.co2 || 0) > .5 && rain(w).clouds.some(l => l.kind === 'acid');
const out = { GAS, ALL, EARTH, LIKE, KIND, molar, heat, pressure, times, topK, holds, most, mixed, column, rain, haze, deck, vapourPa, frostPa, methanePa, ammoniaPa, nitrogenPa, acidPa };
root.GenesisAir = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
