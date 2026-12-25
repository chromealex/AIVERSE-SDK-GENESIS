// What a solid world is made of, and what follows from it: mass, density and gravity from its size, its iron core and its water and ice.
//
//   GenesisInterior.mass(r, core, water)   Earth masses of a world of r Earth radii whose core takes `core` of the radius (0..1), water in the Earth's oceans
//   GenesisInterior.radius(m, core, water) the other way
//   GenesisInterior.of(m, r, water)        the core (and more water, where even bare rock is too heavy) that explains a mass and a radius: {core, water}
//   GenesisInterior.shares(m, core, water) {iron, rock, ice} of the mass;  mostWater(r, core) the most oceans it can have
//   GenesisInterior.waterFor(r, core, x)   the oceans that make the share x of its mass
//
// From an eighth of the Earth's mass up: the tables of Zeng et al. 2016 as in src/ExoplanetInterior.h. Below it pressure hardly squeezes anything: the densities go to those of
// loose matter with the pressure inside, m^(2/3): rock 3300 kg/m3, iron with sulphur 7500, ice 950. Mercury, Mars, the Moon and Ganymede have their true masses within 8 %, their radii within 3 % (tests/air.mjs).
(root => {
'use strict';
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), OCEAN = 2.3e-4, MOST_ICE = .5, MOST_CORE = .87;      // the Earth's oceans are 2.3e-4 of its mass; ices are half of what condenses far from a star; the core: Marcus et al. 2010, no blow takes more of the mantle
const IRON = [0, .2, .25, .3, .5, 1], IR = [[.58, .711, .872, 1.067, 1.3, 1.57, 1.88, 2.22, 2.58], [.558, .685, .84, 1.026, 1.25, 1.5, 1.79, 2.11, 2.45], [.553, .679, .832, 1.016, 1.23, 1.49, 1.77, 2.08, 2.42], [.547, .672, .823, 1.005, 1.22, 1.47, 1.75, 2.06, 2.38],
  [.523, .645, .789, .961, 1.164, 1.4, 1.66, 1.94, 2.25], [.445, .55, .676, .823, .99, 1.176, 1.38, 1.59, 1.82]];
const WATER = [0, .25, .5, 1], WR = [IR[0], [.649, .793, .969, 1.182, 1.44, 1.74, 2.07, 2.45, 2.85], [.697, .851, 1.039, 1.27, 1.54, 1.85, 2.21, 2.61, 3.04], [.776, .952, 1.163, 1.41, 1.71, 2.05, 2.45, 2.9, 3.36]];
function curve(t, shares, x, m) {
  const a = Math.log2(m) + 3, i = clamp(Math.floor(a), 0, 7); let k = 0; while (k + 2 < shares.length && x > shares[k + 1]) k++;
  const w = clamp((x - shares[k]) / (shares[k + 1] - shares[k]), 0, 1), at = r => Math.exp(Math.log(t[r][i]) + (a - i) * Math.log(t[r][i + 1] / t[r][i])); return at(k) + w * (at(k + 1) - at(k));
}
const SMALL = .125, tabled = (m, iron, ice) => Math.cbrt(curve(WR, WATER, ice, m) ** 3 - (1 - ice) * (curve(IR, IRON, 0, m) ** 3 - curve(IR, IRON, iron, m) ** 3));
const LOOSE = [7500, 3300, 950], FIRM = [IR[5][0], IR[0][0], WR[3][0]].map(r => 5514 * SMALL / r ** 3);
function loose(m, iron, ice) { const k = (m / SMALL) ** (2 / 3), [f, r, w] = LOOSE.map((d, i) => d + (FIRM[i] - d) * k), v = (1 - ice) * (iron / f + (1 - iron) / r) + ice / w; return Math.cbrt(5514 * m * v); }
// The two meet at an eighth of the Earth: between it and a quarter one goes over into the other.
const size = (m, iron, ice) => { if (m >= 2 * SMALL) return tabled(m, iron, ice); const a = loose(Math.min(m, SMALL), iron, ice); if (m <= SMALL) return a; const f = Math.log2(m / SMALL); return tabled(m, iron, ice) * (a / tabled(SMALL, iron, ice)) ** (1 - f); };
const iron = core => core * core;      // the radius of a core goes with the root of its share of the mass (Zeng & Jacobsen 2017): the Earth .57 of .325, Mercury .83 of .7, the Moon .14 of .02
const parts = (m, water) => clamp(water * OCEAN / m, 0, MOST_ICE), radius = (m, core, water) => size(m, iron(core), parts(m, water));
const solve = (f, a, b, n = 50) => { for (let i = 0; i < n; i++) { const c = Math.sqrt(a * b); if (f(c)) a = c; else b = c; } return Math.sqrt(a * b); };
const mass = (r, core, water) => solve(m => radius(m, core, water) < r, 1e-9, 300);
/// The most water a world of this size and core can have, the Earth's oceans: half of its mass.
const mostWater = (r, core) => solve(m => size(m, iron(core), MOST_ICE) < r, 1e-9, 300) * MOST_ICE / OCEAN;
/// The water that makes this share of the mass.
const waterFor = (r, core, share) => solve(m => size(m, iron(core), share) < r, 1e-9, 300) * share / OCEAN;
function of(m, r, water = 0) {
  const top = m * MOST_ICE / OCEAN; water = Math.min(water, top); if (radius(m, 0, water) < r) {
    if (radius(m, 0, water) > .985 * r) return { core: 0, water };      // as light as rock is: no ocean for the last percent
    if (radius(m, .3, top) < r) return { core: .3, water: top }; let a = water, b = top; for (let i = 0; i < 40; i++) { const w = (a + b) / 2; if (radius(m, .3, w) < r) a = w; else b = w; } return { core: .3, water: (a + b) / 2 };
  }
  let a = 0, b = MOST_CORE; for (let i = 0; i < 40; i++) { const c = (a + b) / 2; if (radius(m, c, water) > r) a = c; else b = c; } return { core: (a + b) / 2, water };
}
const shares = (m, core, water) => { const w = parts(m, water), f = (1 - w) * iron(core); return { iron: f, rock: 1 - w - f, ice: w }; };
const out = { OCEAN, MOST_ICE, MOST_CORE, mass, radius, of, shares, mostWater, waterFor };
root.GenesisInterior = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
