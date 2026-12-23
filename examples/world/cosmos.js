// The history of the Universe in numbers: how space grew, how hot the light was, and which picture of examples/world/Cosmos.h stands at a moment.
//
//   GenesisCosmos.at(s)              second of the film -> years since the beginning; back: second(years); END the length, SUN the second of the Sun's birth, WEB from where on there is a choice of pictures
//   GenesisCosmos.space(years)       {a: scale factor, kelvin: of the relic light, z, growth: of the waves in matter}
//   GenesisCosmos.moment(s, view)    what view.cosmos.set() of world.js takes; view: 'web', 'galaxy' or null, as in the film
//
// A flat Universe with the numbers of Planck 2018 (VI, table 2): matter .3153, H0 67.36, relic light 2.7255 K, three light neutrinos.
// Before the first second particles gave their heat to the light one kind after another; that is left out, so there the numbers are of the right order only.
(() => {
'use strict';
const OM = .3153, H0 = 67.36, T0 = 2.7255, OR = 4.18e-5 / (H0 / 100) ** 2, OL = 1 - OM - OR, YEAR = 3.15576e7, HUBBLE = 977.79222 / H0;      // HUBBLE: 1/H0 in billions of years
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, mix = (a, b, t) => a + (b - a) * t;
const E = a => Math.sqrt(OR / a ** 4 + OM / a ** 3 + OL);
// Age and growth over ln a, from a = 1e-12; before that light alone rules and age goes as the square of the size.
const N = 3000, L0 = Math.log(1e-12), step = -L0 / N, age = new Float64Array(N + 1), grow = new Float64Array(N + 1);
age[0] = .5 * 1e-24 / Math.sqrt(OR); { let g = 0; for (let i = 1; i <= N; i++) { const a = Math.exp(L0 + (i - .5) * step), b = Math.exp(L0 + i * step); age[i] = age[i - 1] + step / E(a); const M = Math.sqrt(OM / a ** 3 + OL); g += step / (a * a * M ** 3); grow[i] = g * Math.sqrt(OM / b ** 3 + OL); } }
const NOW = age[N] * HUBBLE * 1e9;
function space(years) {
  const t = years / HUBBLE / 1e9; let a, growth = 0; if (t <= age[0]) a = 1e-12 * Math.sqrt(t / age[0]);
  else { let l = 0, r = N; while (r - l > 1) { const m = l + r >> 1; if (age[m] < t) l = m; else r = m; } const k = clamp((Math.log(t) - Math.log(age[l])) / (Math.log(age[r]) - Math.log(age[l])), 0, 1); a = Math.exp(L0 + (l + k) * step); growth = mix(grow[l], grow[r], k) / grow[N]; }
  return { a, kelvin: T0 / a, z: 1 / a - 1, growth };
}
// ---- the film: seconds against years. Powers of ten at first, even steps from the third billion on -------------------
// The first PRE seconds are a picture people know: a point in the dark, seen from afar, and a blast that comes over the camera. Nobody could have seen it so,
// the page says that. The clock goes on through it from Planck's time; everything after it is counted from its end.
const PRE = 10, FLASH = 3.2;
const S = Math.log10(1 / YEAR), KNOTS = [[0, S - 32], [6, S - 6], [12, S + 2.25], [19, 3.3], [26, 5.35], [32, 5.7], [39, 6.35], [44, 7.1], [50, 8], [62, 8.72], [72, 9.2], [80, Math.log10(3.4e9)]], EVEN = [[80, 3.4e9], [104, 9.05e9], [110, 9.23e9], [122, NOW]];
const SUN = PRE + 110, END = PRE + 122, WEB = PRE + 58, line = (k, x, i, j) => { let n = 0; while (n < k.length - 2 && x > k[n + 1][i]) n++; const a = k[n], b = k[n + 1]; return a[j] + (b[j] - a[j]) * clamp((x - a[i]) / (b[i] - a[i]), 0, 1); };
KNOTS.unshift([-PRE, S - 43.27]);
const at = s => (s -= PRE) <= 80 ? 10 ** line(KNOTS, s, 0, 1) : line(EVEN, s, 0, 1), second = y => PRE + (y <= 3.4e9 ? line(KNOTS, Math.log10(Math.max(y, 1e-60)), 1, 0) : line(EVEN, y, 1, 0));
const film = s => smooth(77, 80, s - PRE) * (1 - smooth(116, 119, s - PRE));      // the share of the one galaxy in the picture
function moment(second, view = null, part = null) {
  const s = second - PRE, years = at(second), q = space(years), g = part ?? (view === 'web' ? 0 : view === 'galaxy' ? smooth(56, 58, s) : film(second)), l = Math.log10(years), K = q.kelvin;
  // The camera goes down to the galaxy as the film turns to it, and up again at the end.
  const down = view === 'web' ? 0 : Math.max(smooth(73, 79.5, s) * (1 - smooth(80, 81, s)), smooth(115.5, 116.5, s) * (1 - smooth(116.5, 121, s)));
  return { s: second, years, ...q, bang: s < 0 ? second - FLASH : 99, fog: 3 * (1 - smooth(5.36, 5.68, l)), relic: smooth(600, 2500, K) ** 1.4 * smooth(5.3, 5.6, l), web: smooth(6.25, 7.4, l), galaxy: g, cloud: view === 'web' ? 0 : smooth(105.5, 109.8, s) * (1 - smooth(110.2, 111.5, s)),
    measured: smooth(12.6e9, 13.7e9, years), early: 1 - smooth(S - 13, S - 7, l), far: mix(mix(1.05, .72, smooth(50, 72, s)), .035, down), farGalaxy: mix(mix(22, 47, smooth(60, 98, s)), 30, smooth(103, 109, s) * (1 - smooth(110, 112, s))) };
}
const api = { space, at, second, moment, film, NOW, END, SUN, PRE, WEB, FLASH }; if (typeof module !== 'undefined') module.exports = api; else window.GenesisCosmos = api;
})();
