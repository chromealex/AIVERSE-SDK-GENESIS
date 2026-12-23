// The history of the Universe in numbers: how space grew, how hot the light was, and which picture of examples/world/Cosmos.h stands at a moment.
//
//   GenesisCosmos.at(s)              second of the film -> years since the beginning; back: second(years); END the length, SUN the second of the Sun's birth, WEB from where on there is a choice of pictures
//   GenesisCosmos.space(years)       {a: scale factor, kelvin: of the relic light, z, growth: of the waves in matter}
//   GenesisCosmos.moment(s, view)    what view.moment() of world.js takes; view: 'web', 'galaxy' or null, as in the film; .system: the Solar System, SIZE numbers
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
const PRE = 14, FLASH = 7;
// After the Galaxy the film is one flight without a cut: down into it, to the cloud, the Sun, its disc, the eight planets in the order they gathered, and the Earth from
// melted rock to our day. The age of the Solar System in billions of years against the seconds: births by BORN of era.js, the Earth by rocks and docs/planet-time.md.
const S = Math.log10(1 / YEAR), KNOTS = [[-PRE, S - 43.27], [0, S - 32], [6, S - 6], [12, S + 2.25], [19, 3.3], [26, 5.35], [32, 5.7], [39, 6.35], [44, 7.1], [50, 8], [62, 8.72], [72, 9.2], [80, Math.log10(3.4e9)]];
const BIRTH = NOW - 4.57e9, OURS = [[0, 0], [13, .0024], [18, .0030], [23, .0045], [28, .0060], [33, .0075], [39.5, .0115], [45, .030], [50.5, .050], [56, .0585], [59, .060], [65, .072], [71, .18], [77, .57], [83, 1.15], [89, 2.25], [94, 3.78], [98, 3.92], [101, 4.03], [107, 4.32], [112, 4.47], [114, 4.504], [118, 4.545], [122, 4.57]];
const T1 = 122, SUN = PRE + T1, END = SUN + 122, WEB = PRE + 58, EVEN = [[80, 3.4e9], [100, 9.0e9], [113, BIRTH - 5e6], ...OURS.map(([s, t]) => [T1 + s, BIRTH + t * 1e9])], line = (k, x, i, j) => { let n = 0; while (n < k.length - 2 && x > k[n + 1][i]) n++; const a = k[n], b = k[n + 1]; return a[j] + (b[j] - a[j]) * clamp((x - a[i]) / (b[i] - a[i]), 0, 1); };
const at = s => (s -= PRE) <= 80 ? 10 ** line(KNOTS, s, 0, 1) : line(EVEN, s, 0, 1), second = y => PRE + (y <= 3.4e9 ? line(KNOTS, Math.log10(Math.max(y, 1e-60)), 1, 0) : line(EVEN, y, 1, 0));
const film = s => smooth(77, 80, s - PRE) * (s - PRE < 116 ? 1 : 0);      // the share of the one galaxy in the picture

// ---- the Solar System: places and sizes are drawn (true ones would leave nothing to see), the order and the ages are not -------------
// Orbit, size, where it stands when the Sun is born, when it begins to gather and is whole (seconds after the Sun), map (-1: none), tilt of its axis is in the shader.
const WORLDS = [['jupiter', 13, .62, 2.5, 11.5, 17, 0], ['saturn', 19, .50, 3.35, 17, 22.5, 1], ['uranus', 26, .33, 4.05, 22, 27.5, 2], ['neptune', 33, .32, 4.62, 27, 32.5, 3], ['mars', 8, .125, 5.35, 33, 39, 5], ['mercury', 3, .10, 1.1, 39, 44.5, 4], ['venus', 4.4, .17, 5.9, 44.5, 50, -1], ['earth', 6, .18, .35, 50, 55.5, -2]];
const NAMES = ['sun', ...WORLDS.map(w => w[0]), 'moon', 'theia'], BALLS = NAMES.length, SIZE = 9 + 8 * BALLS + 12;
// The camera: second, what it looks at, distance in sizes of it, angle from the Sun's side round it, height over the plane, degrees. Between two worlds it draws back.
const WAY = [[-22, 'sun', 9, 60, 20], [-4, 'sun', 8, 50, 17], [2, 'sun', 7, 42, 14], [9, 'sun', 62, 20, 34], [12.5, 'sun', 58, 5, 30], [15, 'jupiter', 6.4, 62, 13], [18, 'jupiter', 5.2, 44, 9], [20.5, 'saturn', 8.2, 58, 20], [23, 'saturn', 6.6, 40, 16], [25.5, 'uranus', 6.4, 58, 12], [28, 'uranus', 5.2, 42, 8], [30.5, 'neptune', 6.4, 56, 12], [33.2, 'neptune', 5.2, 40, 6],
  [37, 'mars', 6.4, 62, 13], [39.8, 'mars', 5.2, 42, 8], [42.5, 'mercury', 6.4, 60, 13], [45.2, 'mercury', 5.2, 42, 8], [48, 'venus', 6.4, 58, 13], [50.7, 'venus', 5.2, 42, 8], [53.5, 'earth', 6.6, 58, 14], [56, 'earth', 6.4, 46, 13], [59, 'earth', 9.5, 38, 15], [66, 'earth', 8.4, 42, 12], [71, 'earth', 6.2, 48, 8], [83, 'earth', 5.5, 36, 6], [98, 'earth', 5.4, 0, 5], [108, 'earth', 5.4, -30, 10], [114, 'earth', 5.3, -38, 16], [122, 'earth', 5.3, 40, 20]];
const PAST = [...Array(55).keys()].map(i => i * 10).concat(600, 700, 800, 1000, 1300, 1600, 2000, 2400);      // the ages of cosmos/past.webp
// The Earth turns so that the asteroid strikes in full view, and the last picture stands over Africa and Europe.
const RAD = Math.PI / 180, spin = (s, w) => WORLDS[w][3] + s * .055 / Math.sqrt(WORLDS[w][1] / 6);
function place(id, s) {      // where a body stands, its size when it is whole
  if (id === 'sun') return [0, 0, 0, .9]; const n = WORLDS.findIndex(w => w[0] === id); if (n >= 0) { const a = spin(s, n), r = WORLDS[n][1]; return [r * Math.cos(a), r * Math.sin(a), 0, WORLDS[n][2]]; }
  const e = place('earth', s); if (id === 'moon') { const r = mix(.52, 1.55, smooth(61, 100, s)), a = 2.3 + (s - 60) * .16; return [e[0] + r * Math.cos(a), e[1] + r * Math.sin(a), r * .09 * Math.sin(a + 1), .049]; }
  const k = clamp(58.6 - s, -1, 60), a = spin(s, 7) + 2.1; return [e[0] + k * .42 * Math.cos(a), e[1] + k * .42 * Math.sin(a), k * .06, .098];      // Theia: she comes and strikes
}
/// Everything the scene of the Solar System is told, in the order of Cosmos::kSystem. s: seconds since the Sun.
function system(s) {
  const o = new Float64Array(SIZE), n = Math.max(0, WAY.findIndex((k, i) => i < WAY.length - 1 && s < WAY[i + 1][0])), a = WAY[s >= WAY[WAY.length - 1][0] ? WAY.length - 2 : n], b = WAY[WAY.indexOf(a) + 1], x = smooth(a[0], b[0], s), A = place(a[1], s), B = place(b[1], s);
  const way = (k, P) => k[1] === 'sun' ? 1.2 + k[3] * RAD : Math.atan2(P[1], P[0]) + Math.PI + k[3] * RAD; let ya = way(a, A), yb = way(b, B); yb += Math.round((ya - yb) / 2 / Math.PI) * 2 * Math.PI;
  const apart = Math.hypot(A[0] - B[0], A[1] - B[1]), hop = Math.sin(Math.PI * clamp((s - a[0]) / (b[0] - a[0]), 0, 1)) ** 2; for (let i = 0; i < 3; i++) o[i] = mix(A[i], B[i], x);
  o[3] = Math.exp(mix(Math.log(a[2] * A[3]), Math.log(b[2] * B[3]), x)) + (a[1] === b[1] ? 0 : .30 * apart * hop); o[4] = mix(ya, yb, x); o[5] = mix(a[4], b[4], x) * RAD + (a[1] === b[1] ? 0 : .16 * hop); o[6] = smooth(-9, -2, s) * (1 - .86 * smooth(26, 42, s)) * (1 - smooth(44, 62, s)); o[7] = mix(1.3, 3.6, smooth(20, 42, s)); o[8] = s;
  let focus = -1, best = 0; NAMES.forEach((id, i) => {
    const p = place(id, s), m = 9 + 4 * i, q = 9 + 4 * BALLS + 4 * i, w = WORLDS[i - 1]; for (let c = 0; c < 4; c++) o[m + c] = p[c]; let grown = 1, heat = 0, map = -1, turn = s * .10;
    if (id === 'sun') { grown = smooth(-10, 0, s); heat = 1 - smooth(0, 10, s); o[m + 3] = p[3] * mix(.04, 1, smooth(-7, -.5, s)) * mix(1.25, 1, smooth(-1, 6, s)); }
    else if (w) { const u = clamp((s - w[4]) / (w[5] - w[4]), 0, 1); grown = u; heat = s < w[4] ? 0 : (1 - smooth(w[5] - 1.2, w[5] + 2.2, s)); o[m + 3] = u <= 0 ? 0 : p[3] * mix(.16, 1, u ** .75); map = w[6]; const near = Math.hypot(p[0] - o[0], p[1] - o[1]); const v = s > w[4] ? (1 - smooth(w[5] - .6, w[5] + 2, s)) * (1 - smooth(1.5, 5, near)) * smooth(w[4], w[4] + 1, s) : 0; if (v > best) { best = v; focus = i; } }
    else if (id === 'moon') { grown = smooth(60.5, 65, s); o[m + 3] = grown <= 0 ? 0 : p[3] * mix(.3, 1, grown); heat = 1 - smooth(65, 71, s); map = 6; } else { heat = .35 + .6 * smooth(57, 58.6, s); o[m + 3] = s > 55.8 && s < 58.75 ? p[3] : 0; map = 4; }
    if (id === 'earth') turn = Math.PI + spin(114, 7) + (-38 + 62) * RAD - .10 * Math.max(0, 106 - s) + .02 * (s - 114);
    // Sizes are drawn so large that a giant far off would hang in the sky of the Earth: away from the camera they are smaller.
    if (i && id !== 'moon' && id !== 'theia') o[m + 3] *= 1 - .84 * smooth(1.5, 7, Math.hypot(p[0] - o[0], p[1] - o[1])) * (1 - smooth(25, 50, o[3]));
    o[q] = grown; o[q + 1] = heat; o[q + 2] = map; o[q + 3] = turn;
  });
  const g = 9 + 8 * BALLS, ring = smooth(58.7, 59.3, s) * (1 - smooth(63, 67, s)), ago = Math.max(0, 4570 - 1000 * line(OURS, s, 0, 1)); if (ring > best) { best = ring; focus = 8; } o[g] = focus; o[g + 1] = focus < 0 ? 0 : o[9 + 4 * BALLS + 4 * focus]; o[g + 2] = best; o[g + 3] = ring > 0 ? 1 : 0;
  // The Earth: the cell of past.webp, melted rock, clouds and steam, how near to the equator the ice comes (sine of the latitude; over 1: none).
  let c = PAST.findIndex(v => v > ago); c = c < 0 ? PAST.length - 1 : c - 1 + (ago - PAST[c - 1]) / (PAST[c] - PAST[c - 1]);
  o[g + 4] = c; o[g + 5] = 1 - smooth(66, 74, s) * .9 - smooth(74, 78, s) * .1; o[g + 6] = mix(mix(smooth(68, 72, s) * 1.5, .50, smooth(74, 78.5, s)), .28, smooth(92.5, 95, s) * (1 - smooth(96.5, 98.5, s))) * mix(1, .8, smooth(114, 119, s));
  o[g + 7] = mix(mix(mix(1.25, -.2, smooth(91.8, 94.4, s) * (1 - smooth(96.6, 98.8, s))), 1.2, smooth(99, 101, s)), .93, smooth(115.5, 119, s)) + .0; if (s > 112 && s < 114.1) o[g + 7] = 1.2;
  o[g + 8] = smooth(118.2, 121.5, s); o[g + 9] = smooth(86, 91, s); o[g + 10] = s - 113.6; o[g + 11] = Math.max(1 - smooth(75.5, 78.5, s), 0) * -4000 - 700 * smooth(2400, 4000, ago);      // photograph of today, oxygen in the air, the asteroid, sea over the land
  return o;
}
function moment(second, view = null, part = null) {
  const s = second - PRE, years = at(second), q = space(years), g = part ?? (view === 'web' ? 0 : view === 'galaxy' ? smooth(56, 58, s) : film(second)), l = Math.log10(years), K = q.kelvin, own = view ? 0 : 1;
  const down = view === 'web' ? 0 : smooth(73, 79.5, s) * (1 - smooth(80, 81, s)), dive = own * smooth(100, 115, s), deep = own * clamp((s - 100) / 15, 0, 1);      // down to the galaxy, then into it
  return { s: second, years, ...q, bang: s < 0 ? second - FLASH : 99, fog: 3 * (1 - smooth(5.36, 5.68, l)), relic: smooth(600, 2500, K) ** 1.4 * smooth(5.3, 5.6, l), web: smooth(6.25, 7.4, l) * (own && s > 90 ? 0 : 1), galaxy: g, cloud: own * smooth(106.5, 110.5, s) * (1 - smooth(118.8, 122.5, s)),
    measured: smooth(12.6e9, 13.7e9, years), early: 1 - smooth(S - 13, S - 7, l), far: mix(mix(1.05, .72, smooth(50, 72, s)), .035, down), farGalaxy: mix(22, 47, smooth(60, 98, s)) * Math.exp(-9.2 * (deep * deep * (3 - 2 * deep))),
    slide: own * smooth(99, 107, s), near: 2 + 30 * Math.exp(-(s - 107) * .55) - 1.35 * smooth(115.5, 121, s), stars: own * smooth(101, 105, s) * (1 - smooth(114, 117, s)), sky: own * smooth(107, 114, s), lead: own * dive, solar: own * smooth(116.5, 121, s), system: own && s > 95 ? system(s - T1) : null };
}
const api = { space, at, second, moment, film, system, NOW, END, SUN, BIRTH, PRE, WEB, FLASH, SIZE }; if (typeof module !== 'undefined') module.exports = api; else window.GenesisCosmos = api;
})();
