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
// After the Galaxy the film is one flight without a cut: down into it, to the cloud, the Sun, its disc, the eight planets in the order they gathered with their moons, and the Earth from
// melted rock to our day. The age of the Solar System in billions of years against the seconds: births by BORN of era.js, the Earth by rocks and docs/planet-time.md.
const S = Math.log10(1 / YEAR), KNOTS = [[-PRE, S - 43.27], [0, S - 32], [6, S - 6], [12, S + 2.25], [19, 3.3], [26, 5.35], [32, 5.7], [39, 6.35], [44, 7.1], [50, 8], [62, 8.72], [72, 9.2], [80, Math.log10(3.4e9)]];
const BIRTH = NOW - 4.57e9, OURS = [[0, 0], [13, .0024], [17.5, .0030], [26, .0036], [32, .0045], [38.5, .0050], [43.8, .0060], [49, .0075], [57, .0084], [63.5, .0100], [69, .013], [74.5, .030], [80, .050], [85.5, .0585], [88.5, .060], [98, .066], [104.5, .072], [110.5, .18], [116.5, .57], [122.5, 1.15], [128.5, 2.25], [133.5, 3.78], [137.5, 3.92], [140.5, 4.03], [146.5, 4.32], [151.5, 4.47], [153.5, 4.504], [157.5, 4.545], [161.5, 4.57]];
// The moons are told between the planets: there the story of the planets stands still for so long. told(s): the second of that story; later(t): the way back.
const MOONS = [[17.2, 9], [21.9, 7], [33, 8], [39.2, 5.5], [60, 10]], later = t => MOONS.reduce((s, [at, long]) => s + (t > at ? long : 0), t), told = s => { for (const [at, long] of MOONS) { if (s <= at) return s; s = Math.max(at, s - long); } return s; };
const T1 = 122, SUN = PRE + T1, END = SUN + 161.5, WEB = PRE + 58, EVEN = [[80, 3.4e9], [100, 9.0e9], [113, BIRTH - 5e6], ...OURS.map(([s, t]) => [T1 + s, BIRTH + t * 1e9])], line = (k, x, i, j) => { let n = 0; while (n < k.length - 2 && x > k[n + 1][i]) n++; const a = k[n], b = k[n + 1]; return a[j] + (b[j] - a[j]) * clamp((x - a[i]) / (b[i] - a[i]), 0, 1); };
const at = s => (s -= PRE) <= 80 ? 10 ** line(KNOTS, s, 0, 1) : line(EVEN, s, 0, 1), second = y => PRE + (y <= 3.4e9 ? line(KNOTS, Math.log10(Math.max(y, 1e-60)), 1, 0) : line(EVEN, y, 1, 0));
const film = s => smooth(77, 80, s - PRE) * (s - PRE < 116 ? 1 : 0);      // the share of the one galaxy in the picture

// ---- the Solar System: places and sizes are drawn (true ones would leave nothing to see), the order and the ages are not -------------
// Orbit, size, where it stands when the Sun is born, when it begins to gather and is whole (seconds after the Sun), map (-1: none), tilt of its axis is in the shader.
const WORLDS = [['jupiter', 13, .62, 2.5, 11.5, 17, 0], ['saturn', 19, .50, 3.35, 26, 31.5, 1], ['uranus', 26, .33, 4.05, 38, 43.5, 2], ['neptune', 33, .32, 4.62, 43, 48.5, 3], ['mars', 8, .125, 5.35, 57, 63, 5], ['mercury', 3, .10, 1.1, 68.5, 74, 4], ['venus', 4.4, .17, 5.9, 74, 79.5, -1], ['earth', 6, .18, .35, 79.5, 85, -2]];
// Moons: whose, orbit in sizes of the planet, size, turns, begins to gather, is whole, map, where it stands (angle from the Sun's side) at a second. Io, Titan and the Moon stand so that
// their planet is behind them when the camera comes near.
const SMALL = [['io', 0, 1.95, .034, .46, 18, 22, 8, .62, 25], ['europa', 0, 2.65, .030, .32, 18.4, 22.6, 9, 2.6, 21], ['ganymede', 0, 3.45, .048, .22, 18.8, 23.2, 10, -.9, 21], ['callisto', 0, 4.4, .045, .15, 19.2, 23.8, 11, 1.25, 21], ['titan', 1, 3.35, .044, .17, 32.4, 35.6, -3, .55, 37], ['triton', 3, 2.7, .052, 0, 0, 0, 12, 0, 0], ['mate', 3, 0, .036, 0, 0, 0, -4, 0, 0], ['phobos', 4, 2.0, .013, .9, 64.3, 66.6, -5, .9, 66], ['deimos', 4, 3.3, .009, .42, 64.6, 67, -5, -.7, 66]];
const NAMES = ['sun', ...WORLDS.map(w => w[0]), 'moon', 'theia', ...SMALL.map(m => m[0])], BALLS = NAMES.length, SIZE = 9 + 8 * BALLS + 12;
// The camera: second, what it looks at, distance in sizes of it, angle from the Sun's side round it, height over the plane, degrees. Between two worlds it draws back.
const WAY = [[-22, 'sun', 9, 60, 20], [-4, 'sun', 8, 50, 17], [2, 'sun', 7, 42, 14], [9, 'sun', 62, 20, 34], [12.5, 'sun', 58, 5, 30], [15, 'jupiter', 6.4, 62, 13], [17.4, 'jupiter', 6, 50, 11], [19.6, 'jupiter', 12, 46, 25], [21.8, 'jupiter', 11, 40, 20], [24.2, 'io', 10, 36, 7], [26.2, 'io', 8.4, 30, 5], [29, 'saturn', 8.2, 58, 20], [31.6, 'saturn', 7.2, 46, 17], [33.6, 'saturn', 11.5, 40, 19], [36, 'titan', 10, 34, -9], [38.2, 'titan', 8.4, 28, -13],
  [41.2, 'uranus', 6.4, 58, 12], [43.8, 'uranus', 5.2, 42, 8], [46.3, 'neptune', 6.4, 56, 12], [48.8, 'neptune', 7, 46, 14], [51, 'neptune', 9.5, 40, 22], [56.8, 'neptune', 8.6, 22, 20], [60.8, 'mars', 6.4, 62, 13], [63.4, 'mars', 6, 48, 12], [65.4, 'mars', 10.5, 40, 20], [68.4, 'mars', 9, 28, 15], [71.8, 'mercury', 6.4, 60, 13], [74.6, 'mercury', 5.2, 42, 8], [77.4, 'venus', 6.4, 58, 13], [80.2, 'venus', 5.2, 42, 8], [83, 'earth', 6.6, 58, 14], [85.5, 'earth', 6.4, 46, 13],
  [88.5, 'earth', 9.5, 38, 15], [92.6, 'earth', 10.5, 34, 21], [95.8, 'moon', 11, 34, 9], [99.6, 'moon', 8.4, 26, 6], [104.4, 'earth', 11.5, 40, 14], [110.5, 'earth', 6.2, 48, 8], [122.5, 'earth', 5.5, 36, 6], [137.5, 'earth', 5.4, 0, 5], [147.5, 'earth', 5.4, -30, 10], [153.5, 'earth', 5.3, -38, 16], [161.5, 'earth', 5.3, 40, 20]];
const PAST = [...Array(55).keys()].map(i => i * 10).concat(600, 700, 800, 1000, 1300, 1600, 2000, 2400);      // the ages of cosmos/past.webp
// The Earth turns so that the asteroid strikes in full view, and the last picture stands over Africa and Europe.
const HIT = later(58.7), RAD = Math.PI / 180, spin = (s, w) => WORLDS[w][3] + told(s) * .055 / Math.sqrt(WORLDS[w][1] / 6);
// Planes of the moons, their axes as in Cosmos.h: kAxes; Triton goes round the wrong way and aslant.
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = v => { const l = Math.hypot(...v); return v.map(x => x / l); }, plane = z => { const ax = unit(z), x = unit(cross([.12, .99, .02], ax)); return [x, cross(ax, x)]; };
const FLAT = plane([.10, -.07, 1]), RINGS = plane([.03, .42, .905]), SLANT = plane([.34, .22, .914]);
// Triton comes with a mate from beyond, swings close past Neptune, the mate flies off and Triton stays: both ways follow the law of areas, r = q(1+e)/(1+e cos f). Rows of [r, f] by the second.
const SWING = 51.6, FROM = 46, STEP = .02, way = stays => { const n = Math.round((70 - FROM) / STEP), row = new Array(n + 1), mid = Math.round((SWING - FROM) / STEP), e = t => stays ? mix(1.12, 0, smooth(SWING, SWING + 6, t)) : 1.12, r = (t, f) => { const q = e(t); return mix(1.75, stays ? 2.7 : 1.75, smooth(SWING, SWING + 6, t)) * (1 + q) / Math.max(1 + q * Math.cos(f), .06); };
  for (const d of [1, -1]) for (let i = mid, f = 0; i >= 0 && i <= n; i += d) { const t = FROM + i * STEP, x = r(t, f); row[i] = [x, f]; f += d * STEP * 4.9 / (x * x); } return s => { const x = clamp((s - FROM) / STEP, 0, n - 1e-6), i = Math.floor(x), k = x - i; return s > 70 ? [2.7, row[n][1] + (s - 70) * .67] : [mix(row[i][0], row[i + 1][0], k), mix(row[i][1], row[i + 1][1], k)]; }; };
const TRITON = way(true), MATE = way(false);
function place(id, s, near = 1) {      // where a body stands, its size when it is whole; near: how much smaller a planet far off is drawn with all its moons
  if (id === 'sun') return [0, 0, 0, .9]; const n = WORLDS.findIndex(w => w[0] === id); if (n >= 0) { const a = spin(s, n), r = WORLDS[n][1]; return [r * Math.cos(a), r * Math.sin(a), 0, WORLDS[n][2]]; }
  const m = SMALL.find(q => q[0] === id); if (m) { const P = place(WORLDS[m[1]][0], s), out = (E, r, a) => [0, 1, 2].map(i => P[i] + P[3] * near * r * (E[0][i] * Math.cos(a) + E[1][i] * Math.sin(a))); if (m[1] !== 3) return [...out(m[1] === 1 ? RINGS : FLAT, m[2], spin(m[9], m[1]) + Math.PI + m[8] + (s - m[9]) * m[4]), m[3]];
    const [r, f] = (id === 'mate' ? MATE : TRITON)(s), side = spin(SWING, 3) + 4.1, p = out(SLANT, r, side - f), k = .42 * P[3] * (id === 'mate' ? 1 : 0) * near; return [p[0] + k * Math.cos(s * 1.3), p[1] + k * Math.sin(s * 1.3), p[2] + k * .4, m[3]]; }
  const e = place('earth', s); if (id === 'moon') { const r = mix(mix(.50, .92, smooth(97, 107, s)), 1.55, smooth(104, 139.5, s)), a = spin(97, 7) + Math.PI + .50 + (s - 97.5) * .15; return [e[0] + r * Math.cos(a), e[1] + r * Math.sin(a), r * .09 * Math.sin(a + 1), .049]; }
  const k = clamp(HIT - .1 - s, -1, 60), a = spin(s, 7) + 2.1; return [e[0] + k * .42 * Math.cos(a), e[1] + k * .42 * Math.sin(a), k * .06, .098];      // Theia: she comes and strikes
}
// Discs round the planets the moons gather in: number of the planet, from, till.
const DISCS = [[1, 17.5, 25.5], [2, 31.9, 37.4], [5, 63.4, 68]], moonly = id => id === 'jupiter' || id === 'saturn' || id === 'mars';
/// Everything the scene of the Solar System is told, in the order of Cosmos::kSystem. s: seconds since the Sun.
function system(s) {
  const u = told(s), o = new Float64Array(SIZE), n = Math.max(0, WAY.findIndex((k, i) => i < WAY.length - 1 && s < WAY[i + 1][0])), a = WAY[s >= WAY[WAY.length - 1][0] ? WAY.length - 2 : n], b = WAY[WAY.indexOf(a) + 1], x = smooth(a[0], b[0], s), A = place(a[1], s), B = place(b[1], s);
  const round = (k, P) => k[1] === 'sun' ? 1.2 + k[3] * RAD : Math.atan2(P[1], P[0]) + Math.PI + k[3] * RAD; let ya = round(a, A), yb = round(b, B); yb += Math.round((ya - yb) / 2 / Math.PI) * 2 * Math.PI;
  const apart = Math.hypot(A[0] - B[0], A[1] - B[1]), hop = Math.sin(Math.PI * clamp((s - a[0]) / (b[0] - a[0]), 0, 1)) ** 2; for (let i = 0; i < 3; i++) o[i] = mix(A[i], B[i], x);
  o[3] = Math.exp(mix(Math.log(a[2] * A[3]), Math.log(b[2] * B[3]), x)) + (a[1] === b[1] ? 0 : .30 * apart * hop); o[4] = mix(ya, yb, x); o[5] = mix(a[4], b[4], x) * RAD + (a[1] === b[1] ? 0 : .16 * hop); o[6] = smooth(-9, -2, s) * (1 - .86 * smooth(26, 42, u)) * (1 - smooth(44, 62, u)); o[7] = mix(1.3, 3.6, smooth(20, 42, u)); o[8] = s;
  let focus = -1, best = 0; NAMES.forEach((id, i) => {
    const moon = SMALL[i - 11], w = WORLDS[i - 1], m = 9 + 4 * i, q = 9 + 4 * BALLS + 4 * i, host = moon || w ? place(moon ? WORLDS[moon[1]][0] : id, s) : null;
    // Sizes are drawn so large that a giant far off would hang in the sky of the Earth: away from the camera it and its moons are smaller.
    const less = host ? 1 - .84 * smooth(1.5, 7, Math.hypot(host[0] - o[0], host[1] - o[1])) * (1 - smooth(25, 50, o[3])) : 1, p = moon ? place(id, s, less) : place(id, s); for (let c = 0; c < 4; c++) o[m + c] = p[c]; let grown = 1, heat = 0, map = -1, turn = s * .10;
    if (id === 'sun') { grown = smooth(-10, 0, s); heat = 1 - smooth(0, 10, s); o[m + 3] = p[3] * mix(.04, 1, smooth(-7, -.5, s)) * mix(1.25, 1, smooth(-1, 6, s)); }
    else if (w) { const u = clamp((s - w[4]) / (w[5] - w[4]), 0, 1); grown = u; heat = s < w[4] ? 0 : (1 - smooth(w[5] - 1.2, w[5] + 2.2, s)); o[m + 3] = u <= 0 ? 0 : p[3] * mix(.16, 1, u ** .75); map = w[6]; const near = Math.hypot(p[0] - o[0], p[1] - o[1]); const v = s > w[4] ? (1 - smooth(w[5] - .6, w[5] + (moonly(w[0]) ? .8 : 2), s)) * (1 - smooth(1.5, 5, near)) * smooth(w[4], w[4] + 1, s) : 0; if (v > best) { best = v; focus = i; } }
    else if (id === 'moon') { grown = smooth(90.5, 97.5, s); o[m + 3] = grown <= 0 ? 0 : p[3] * mix(.22, 1, grown); heat = 1 - smooth(98.5, 107, s); map = 6; }
    else if (moon) { map = moon[7]; turn = Math.atan2(p[1] - host[1], p[0] - host[0]); if (moon[1] === 3) { grown = s > FROM && (id !== 'mate' || s < 62) ? 1 : 0; heat = id === 'mate' ? 0 : .55 * smooth(SWING - 1, SWING + 1, s) * (1 - smooth(SWING + 4, SWING + 9, s)); o[m + 3] = grown * p[3] * less * smooth(FROM, FROM + 1, s) * (id === 'mate' ? 1 - smooth(57, 61, s) : 1); }      // the pull of Neptune kneads and heats it
      else { grown = smooth(moon[5], moon[6], s); heat = (1 - smooth(moon[6] - .5, moon[6] + 2.5, s)) * (moon[1] === 4 ? 0 : .8); o[m + 3] = grown <= 0 ? 0 : p[3] * less * mix(.2, 1, grown); } } else { heat = .35 + .6 * smooth(HIT - 1.7, HIT - .1, s); o[m + 3] = s > HIT - 2.9 && s < HIT + .05 ? p[3] : 0; map = 4; }
    if (id === 'earth') turn = Math.PI + spin(153.5, 7) + (-38 + 62) * RAD - .10 * Math.max(0, 145.5 - s) + .02 * (s - 153.5);
    if (w) o[m + 3] *= less;
    o[q] = grown; o[q + 1] = heat; o[q + 2] = map; o[q + 3] = turn;
  });
  const g = 9 + 8 * BALLS, ring = smooth(HIT, HIT + .6, s) * (1 - smooth(94, 100.5, s)), ago = Math.max(0, 4570 - 1000 * line(OURS, s, 0, 1)); if (ring > best) { best = ring; focus = 8; } o[g] = focus; o[g + 1] = focus < 0 ? 0 : o[9 + 4 * BALLS + 4 * focus]; o[g + 2] = best; o[g + 3] = ring > 0 ? 1 : 0;
  for (const [i, from, to] of DISCS) { const v = smooth(from, from + 1.2, s) * (1 - smooth(to - 2.6, to, s)) * (i === 5 ? .7 : 1); if (v > best) { best = v; o[g] = i; o[g + 1] = 1; o[g + 2] = v; o[g + 3] = 2; } }
  // The Earth: the cell of past.webp, melted rock, clouds and steam, how near to the equator the ice comes (sine of the latitude; over 1: none).
  let c = PAST.findIndex(v => v > ago); c = c < 0 ? PAST.length - 1 : c - 1 + (ago - PAST[c - 1]) / (PAST[c] - PAST[c - 1]);
  o[g + 4] = c; o[g + 5] = 1 - smooth(66, 74, u) * .9 - smooth(74, 78, u) * .1; o[g + 6] = mix(mix(smooth(68, 72, u) * 1.5, .50, smooth(74, 78.5, u)), .28, smooth(92.5, 95, u) * (1 - smooth(96.5, 98.5, u))) * mix(1, .8, smooth(114, 119, u));
  o[g + 7] = mix(mix(mix(1.25, -.2, smooth(91.8, 94.4, u) * (1 - smooth(96.6, 98.8, u))), 1.2, smooth(99, 101, u)), .93, smooth(115.5, 119, u)) + .0; if (u > 112 && u < 114.1) o[g + 7] = 1.2;
  o[g + 8] = smooth(118.2, 121.5, u); o[g + 9] = smooth(86, 91, u); o[g + 10] = u - 113.6; o[g + 11] = Math.max(1 - smooth(75.5, 78.5, u), 0) * -4000 - 700 * smooth(2400, 4000, ago);      // photograph of today, oxygen in the air, the asteroid, sea over the land
  return o;
}
function moment(second, view = null, part = null) {
  const s = second - PRE, years = at(second), q = space(years), g = part ?? (view === 'web' ? 0 : view === 'galaxy' ? smooth(56, 58, s) : film(second)), l = Math.log10(years), K = q.kelvin, own = view ? 0 : 1;
  const down = view === 'web' ? 0 : smooth(73, 79.5, s) * (1 - smooth(80, 81, s)), dive = own * smooth(100, 115, s), deep = own * clamp((s - 100) / 15, 0, 1);      // down to the galaxy, then into it
  return { s: second, years, ...q, bang: s < 0 ? second - FLASH : 99, fog: 3 * (1 - smooth(5.36, 5.68, l)), relic: smooth(600, 2500, K) ** 1.4 * smooth(5.3, 5.6, l), web: smooth(6.25, 7.4, l) * (own && s > 90 ? 0 : 1), galaxy: g, cloud: own * smooth(106.5, 110.5, s) * (1 - smooth(118.8, 122.5, s)),
    measured: smooth(12.6e9, 13.7e9, years), early: 1 - smooth(S - 13, S - 7, l), far: mix(mix(1.05, .72, smooth(50, 72, s)), .035, down), farGalaxy: mix(22, 47, smooth(60, 98, s)) * Math.exp(-9.2 * (deep * deep * (3 - 2 * deep))),
    slide: own * smooth(99, 107, s), near: 2 + 30 * Math.exp(-(s - 107) * .55) - 1.35 * smooth(115.5, 121, s), stars: own * smooth(101, 105, s) * (1 - smooth(114, 117, s)), sky: own * smooth(107, 114, s), lead: own * dive, solar: own * smooth(116.5, 121, s), system: own && s > 95 ? system(s - T1) : null };
}
const api = { later, told, WHOLE: WORLDS.map(w => w[5]), HIT, SWING, space, at, second, moment, film, system, NOW, END, SUN, BIRTH, PRE, WEB, FLASH, SIZE }; if (typeof module !== 'undefined') module.exports = api; else window.GenesisCosmos = api;
})();
