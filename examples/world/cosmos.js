// The history of the Universe in numbers: how space grew, how hot the light was, and which picture of examples/world/Cosmos.h stands at a moment.
//
//   GenesisCosmos.at(s)              second of the film -> years since the beginning; back: second(years); END the length, SUN the second of the Sun's birth, HOME from where on the Milky Way is what the camera goes to
//   GenesisCosmos.space(years)       {a: scale factor, kelvin: of the relic light, z, growth: of the waves in matter}
//   GenesisCosmos.moment(s)          what view.moment() of world.js takes; .system: the Solar System, SIZE numbers
//
// A flat Universe with the numbers of Planck 2018 (VI, table 2): matter .3153, H0 67.36, relic light 2.7255 K, three light neutrinos.
// Before the first second particles gave their heat to the light one kind after another; that is left out, so there the numbers are of the right order only.
(() => {
'use strict';
const OM = .3153, H0 = 67.36, T0 = 2.7255, OR = 4.18e-5 / (H0 / 100) ** 2, OL = 1 - OM - OR, YEAR = 3.15576e7, HUBBLE = 977.79222 / H0;      // HUBBLE: 1/H0 in billions of years
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, mix = (a, b, t) => a + (b - a) * t;
const gently = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t ** 3 * (10 - 15 * t + 6 * t * t); };      // sets off and comes to rest without a jolt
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
const BIRTH = NOW - 4.57e9, OURS = [[0, 0.0000], [13, 0.0024], [17.5, 0.0030], [26, 0.0036], [32, 0.0045], [38.5, 0.0050], [43.8, 0.0060], [49, 0.0075], [57, 0.0084], [63.5, 0.01], [69, 0.013], [74.5, 0.03], [80, 0.05], [85.5, 0.0585], [92.5, 0.06], [114, 0.066], [120.5, 0.072], [126.5, 0.18], [132.5, 0.57], [138.5, 1.15], [144.5, 2.25], [149.5, 3.78], [153.5, 3.92], [156.5, 4.03], [161.9, 4.291], [162.6, 4.39], [163.7, 4.47], [164.75, 4.5030], [166, 4.5033], [169, 4.5036], [195.5, 4.5048], [201.5, 4.545], [205.5, 4.5699], [266, 4.56998], [271, 4.57]];
// From the cloud to the disc is one fall without a cut: how far the camera is from the young Sun, in lengths of the cloud, shrinks by equal shares every second, and the picture of the cloud and that of the
// Solar System are drawn from the same place. CORE: units of system() in a length of the cloud (the disc is some seventieth of the cloud; a true one is a few hundredth). FALL: from second to second after PRE; it ends where WAY sets off from the Sun.
const CORE = 2200, FALL = [110, 124], REACHED = 9.9, cloudFar = s => 2 + 30 * Math.exp(-(s - 107) * .55), sinking = (() => {
  const dt = .02, n = Math.round((FALL[1] - FALL[0]) / dt), first = .55 * (1 - 2 / cloudFar(FALL[0])), turn = t => smooth(0, 4.5, t), calm = t => 1 - smooth(8, FALL[1] - FALL[0], t), a = [0], b = [0];      // the pace it comes with goes over into a steady one, found so that the end is met
  for (let i = 0; i < n; i++) { const t = (i + .5) * dt; a.push(a[i] + dt * first * (1 - turn(t)) * calm(t)); b.push(b[i] + dt * turn(t) * calm(t)); } const pace = (Math.log(cloudFar(FALL[0]) * CORE / REACHED) - a[n]) / b[n];
  return s => { const q = clamp((s - FALL[0]) / dt, 0, n - 1e-6), i = Math.floor(q), at = i => a[i] + pace * b[i]; return cloudFar(FALL[0]) * Math.exp(-mix(at(i), at(i + 1), q - i)); };
})(), nearing = s => s < FALL[0] ? cloudFar(s) : sinking(s);
// The moons, the birth of ours and the fall of the asteroid are told between the planets: there the story of the planets stands still for so long. told(s): the second of that story; later(t): the way back.
const MOONS = [[17.2, 9], [21.9, 7], [33, 8], [39.2, 5.5], [58, 4], [60, 22], [113.5, 18], [113.7, 10]], later = t => { let s = t; for (let i = 0; i < MOONS.length; i++) if (t > MOONS[i][0]) s += MOONS[i][1]; return s; }, told = s => { for (let i = 0; i < MOONS.length; i++) { const m = MOONS[i]; if (s <= m[0]) return s; s = Math.max(m[0], s - m[1]); } return s; };
const T1 = 122, SUN = PRE + T1, LEAVE = SUN + 222, LOGO = SUN + 266, EDGE = LOGO - 9, END = SUN + 271, HOME = PRE + 71, EVEN = [[80, 3.4e9], [100, 9.0e9], [113, BIRTH - 5e6], ...OURS.map(([s, t]) => [T1 + s, BIRTH + t * 1e9])], line = (k, x, i, j) => { let n = 0; while (n < k.length - 2 && x > k[n + 1][i]) n++; const a = k[n], b = k[n + 1]; return a[j] + (b[j] - a[j]) * clamp((x - a[i]) / (b[i] - a[i]), 0, 1); };
const at = s => (s -= PRE) <= 80 ? 10 ** line(KNOTS, s, 0, 1) : line(EVEN, s, 0, 1), second = y => PRE + (y <= 3.4e9 ? line(KNOTS, Math.log10(Math.max(y, 1e-60)), 1, 0) : line(EVEN, y, 1, 0));
// The way from the web to the Milky Way is one fall without a cut: the distance in kiloparsecs, thirty thousand at first and thirty at the end, shrinks by equal shares.
const BOX = 118.7648;      // megaparsecs of today across web.bin
const wide = (s, a) => mix(.60, .50, smooth(46, 72, s)) * BOX * 1e3 * a, fall = (s, a) => Math.exp(mix(Math.log(wide(s, a)), Math.log(mix(22, 47, smooth(60, 98, s))), smooth(67, 86, s)));

// ---- the Solar System: the order and the ages are true; sizes and distances are, too, as an eye would see them -------------
// While the disc is there (true distances would leave nothing of it to see) the places of the planets are drawn closer together. But what stands in the sky of a planet the camera is near to has the width it
// has in truth: the Sun half a degree over the Earth, the other planets points. A planet itself is drawn large only while the camera is by it. When the disc is gone, from SPREAD on, the distances are the true ones, too.
// Orbit, size, where it stands when the Sun is born, when it begins to gather and is whole (seconds after the Sun), map (-1: none), tilt of its axis is in the shader.
const WORLDS = [['jupiter', 13, .62, 2.5, 11.5, 17, 0], ['saturn', 19, .50, 3.35, 26, 31.5, 1], ['uranus', 26, .33, 4.05, 38, 43.5, 2], ['neptune', 33, .32, 4.62, 43, 48.5, 3], ['mars', 8, .125, 5.35, 57, 63, 5], ['mercury', 3, .10, 1.1, 68.5, 74, 4], ['venus', 4.4, .17, 5.9, 74, 79.5, -1], ['earth', 6, .18, .35, 79.5, 85, -2]];
// Moons: whose, orbit in sizes of the planet (drawn, as the disc they come from; the true ones are two to six times wider), size (true against the planet but for those of Mars), turns, begins to gather, is whole, map, where it stands (angle from the Sun's side) at a second. Io, Titan and the Moon stand so that
// their planet is behind them when the camera comes near.
const SMALL = [['io', 0, 1.95, .0162, .46, 18.4, 23.6, 8, .62, 25], ['europa', 0, 2.65, .0138, .32, 18.4, 22.6, 9, 2.6, 21], ['ganymede', 0, 3.45, .0234, .22, 18.8, 23.2, 10, -.9, 21], ['callisto', 0, 4.4, .0214, .15, 19.2, 23.8, 11, 1.25, 21], ['titan', 1, 3.35, .0221, .17, 32.6, 37.6, -3, .55, 37], ['triton', 3, 2.7, .0176, 0, 0, 0, 12, 0, 0], ['mate', 3, 0, .0122, 0, 0, 0, -4, 0, 0], ['phobos', 4, 2.0, .013, .9, 64.6, 67.6, -5, .9, 66], ['deimos', 4, 3.3, .009, .42, 65, 68, -5, -.7, 66]];
// Half the great axis in astronomical units and the radius in kilometres, in the order of WORLDS; AU: scene units to one, once the distances are true; DOT: a body is never drawn narrower than a point one can see (half its width, radians).
const TRUE = [[5.203, 69911], [9.537, 58232], [19.19, 25362], [30.07, 24622], [1.524, 3390], [.387, 2440], [.723, 6052], [1, 6371]], KM = 1.495979e8, SUNKM = 695700, AU = 120, DOT = .00044, SPREAD = [117, 121], spread = s => smooth(SPREAD[0], SPREAD[1], s);
const orbit = (n, s) => Math.exp(mix(Math.log(WORLDS[n][1]), Math.log(TRUE[n][0] * AU), spread(s)));
// Scene units to an astronomical unit at a distance from the Sun, while the places are drawn: between two planets by equal shares.
const ORDER = WORLDS.map((w, n) => [Math.log(w[1]), Math.log(w[1] / TRUE[n][0])]).sort((a, b) => a[0] - b[0]), unitAt = (r, s) => Math.exp(mix(line(ORDER, Math.log(Math.max(r, 1e-6)), 0, 1), Math.log(AU), spread(s)));
const NAMES = ['sun', ...WORLDS.map(w => w[0]), 'moon', 'theia', ...SMALL.map(m => m[0])], BALLS = NAMES.length, SIZE = 9 + 8 * BALLS + 12 + 108;
// The camera: second, what it looks at, distance in sizes of it, angle from the Sun's side round it, height over the plane, degrees. Between two worlds it draws back.
const WAY = [[-22, 'sun', 13, 60, 24], [-4, 'sun', 12, 50, 26], [2, 'sun', 11, 42, 28], [9, 'sun', 62, 20, 40], [12.5, 'sun', 58, 5, 35], [15, 'jupiter', 6.4, 62, 13], [17.4, 'jupiter', 6, 50, 11], [19.2, 'jupiter', 11.5, 47, 25], [21.4, 'io', 24, 41, 16], [23.2, 'io', 12, 37, 9], [26.2, 'io', 8.4, 30, 5], [29, 'saturn', 8.2, 58, 20], [31.6, 'saturn', 7.2, 46, 17], [33.4, 'saturn', 11, 41, 19], [35.4, 'titan', 24, 36, 5], [37, 'titan', 13, 32, -6], [39, 'titan', 8.6, 27, -12],
  [41.2, 'uranus', 6.4, 58, 12], [43.8, 'uranus', 5.2, 42, 8], [46.3, 'neptune', 6.4, 56, 12], [48.8, 'neptune', 7, 46, 14], [51, 'neptune', 9.5, 40, 22], [56.8, 'neptune', 8.6, 22, 20], [60.8, 'mars', 6.4, 62, 13], [63.4, 'mars', 6, 48, 12], [65.4, 'mars', 10.5, 40, 20], [68.4, 'mars', 9, 28, 15], [71.8, 'mercury', 6.4, 60, 13], [74.6, 'mercury', 5.2, 42, 8], [77.4, 'venus', 6.4, 58, 13], [80.2, 'venus', 5.2, 42, 8], [83, 'earth', 6.6, 58, 14], [85.5, 'earth', 6.4, 46, 13],
  [89.6, 'earth', 5.4, 44, 17], [93.6, 'earth', 5.2, 40, 23], [98, 'earth', 9, 36, 30], [102.5, 'earth', 11, 33, 25], [107, 'moon', 15, 34, 13], [111.6, 'moon', 8.6, 28, 7], [115.6, 'moon', 8.2, 24, 6], [120.4, 'earth', 11.5, 40, 14], [126.5, 'earth', 6.2, 48, 8], [138.5, 'earth', 5.5, 36, 6], [153.5, 'earth', 5.4, 0, 5], [163.5, 'earth', 5.4, -30, 10], [169.2, 'earth', 5.3, -38, 14], [198, 'earth', 5.3, -38, 16], [208, 'earth', 5.0, 32, 20], [222, 'earth', 5.9, 8, 13]];
const PAST = [...Array(55).keys()].map(i => i * 10).concat(600, 700, 800, 1000, 1300, 1600, 2000, 2400);      // the ages of cosmos/past.webp
// The Earth turns so that the asteroid strikes in full view (STRIKE), and the last picture stands over Africa and Europe.
const HIT = later(58.7), STRIKE = later(113.6), RAD = Math.PI / 180, spin = (s, w) => WORLDS[w][3] + told(s) * .055 / Math.sqrt(WORLDS[w][1] / 6);
// Planes of the moons, their axes as in Cosmos.h: kAxes; Triton goes round the wrong way and aslant.
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = v => { const l = Math.hypot(...v); return v.map(x => x / l); }, plane = z => { const ax = unit(z), x = unit(cross([.12, .99, .02], ax)); return [x, cross(ax, x)]; };
const FLAT = plane([.10, -.07, 1]), RINGS = plane([.03, .42, .905]), SLANT = plane([.34, .22, .914]);
// Triton comes with a mate from beyond, swings close past Neptune, the mate flies off and Triton stays: both ways follow the law of areas, r = q(1+e)/(1+e cos f). Rows of [r, f] by the second.
const SWING = 51.6, FROM = 46, STEP = .02, way = stays => { const n = Math.round((70 - FROM) / STEP), row = new Array(n + 1), mid = Math.round((SWING - FROM) / STEP), e = t => stays ? mix(1.12, 0, smooth(SWING, SWING + 6, t)) : 1.12, r = (t, f) => { const q = e(t); return mix(1.75, stays ? 2.7 : 1.75, smooth(SWING, SWING + 6, t)) * (1 + q) / Math.max(1 + q * Math.cos(f), .06); };
  for (const d of [1, -1]) for (let i = mid, f = 0; i >= 0 && i <= n; i += d) { const t = FROM + i * STEP, x = r(t, f); row[i] = [x, f]; f += d * STEP * 4.9 / (x * x); } return s => { const x = clamp((s - FROM) / STEP, 0, n - 1e-6), i = Math.floor(x), k = x - i; return s > 70 ? [2.7, row[n][1] + (s - 70) * .67] : [mix(row[i][0], row[i + 1][0], k), mix(row[i][1], row[i + 1][1], k)]; }; };
const TRITON = way(true), MATE = way(false);
// ---- the birth of the Moon: a body of the size of Mars comes aslant, at 45 degrees, and tears along the Earth; what flies up goes round, runs together into clods, and those fall on each other.
// Lengths in radii of the Earth, angles in the plane FLAT. Inner things go round faster than outer ones, so a clod on a lower way catches the Moon up and one on a higher way is caught.
const inPlane = (c, r, a, up = 0) => { const n = cross(FLAT[0], FLAT[1]); return [0, 1, 2].map(i => c[i] + r * (FLAT[0][i] * Math.cos(a) + FLAT[1][i] * Math.sin(a)) + up * n[i]); };
const phase = t => .7 * t + 13.2 * (1 - Math.exp(-Math.max(t, 0) / 4)), GATHERED = HIT + 18.2, STAND = HIT + 17.3, HITA = spin(HIT, 7) + Math.PI - .36;
// Then the tides drive her away: [billions of years ago, radii of the Earth]. Today 60.3; 2.46 billion years ago 50.5 (Lantink 2022), 3.2: about 70 % of today's (Eulenfeld and Heubeck 2023); before that the way there is a guess.
const TIDES = [[0, 60.3], [1, 56], [2.46, 50.5], [3.2, 42], [4, 34], [4.4, 24], [4.5, 9]], moonR = s => Math.exp(mix(Math.log(mix(2.75, 5.1, smooth(GATHERED - 1, 123, s))), Math.log(line(TIDES, 4.57 - line(OURS, s, 0, 1), 0, 1)), smooth(118, 125, s))), moonA = s => s > GATHERED ? moonA(GATHERED) + (s - GATHERED) * .15 : spin(STAND, 7) + Math.PI + 1.12 + (phase(s - HIT) - phase(STAND - HIT)) / 4.6;
const CLODS = [...Array(14)].map((_, j) => ({ meets: HIT + 8.6 + 8.8 * (j / 13) ** .85, r: [.155, .07, .12, .06, .15, .055, .10, .14, .05, .115, .065, .13, .08, .13][j], side: j % 2 ? 1 : -1, pace: .10 + .05 * ((j * 7) % 5) / 4, wide: [1.05, .8, 1.25, 1.5, .95, 1.7, 1.2, .85, 1.6, 1.1, 1.4, 1, 1.3, .9][j], up: (((j * 5) % 7) / 6 - .5) * .50, start: .12 + .085 * j }));
const grownBy = (list, s, seed) => { let v = seed, all = seed; for (const c of list) { v += c.r ** 3 * smooth(c.meets - .15, c.meets + .45, s); all += c.r ** 3; } return Math.cbrt(v / all); };
function clods(s) {      // where they are, [x, y, z, r] each, the Moon that grows first
  const out = [[...inPlane([0, 0, 0], moonR(s), moonA(s)), .272 * grownBy(CLODS, s, 9e-4) * smooth(HIT + 3, HIT + 7, s)]], t = s - HIT; if (t < 0 || s > GATHERED + .4) return out;
  for (const c of CLODS) { const left = Math.max(0, c.meets - s), go = Math.max(0, t - c.start), orbit = moonR(s) * (1 + c.side * Math.min(.45, (.03 + .035 * c.wide) * left)), a1 = moonA(s) + c.side * left * c.pace * -1, a0 = HITA + .05 + 1.35 * go / (1 + .10 * go); const n = Math.round((HITA + .05 + 1.35 * 4 / 1.4 - (moonA(HIT + 4 + c.start) + c.side * -(c.meets - HIT - 4) * c.pace)) / 2 / Math.PI) * 2 * Math.PI, k = smooth(1.2, 8, go);
    const gone = 1 - smooth(c.meets - .1, c.meets + .45, s); out.push([...inPlane([0, 0, 0], mix(1.18 + 1.35 * (1 - Math.exp(-go * .7)) * c.wide, orbit, smooth(1, 7, go)), mix(a0, a1 + n, k), c.up * smooth(0, 3, go) * (.25 + .75 * smooth(0, 3, left))), c.r * smooth(0, .35, go) * mix(.55, 1, smooth(0, 4, go)) * gone]); }
  return out;
}
function theia(s) {      // [place, size, the way she tears along, how much she is drawn out]
  const t = s - HIT, Q = inPlane([0, 0, 0], 1, HITA), W = inPlane([0, 0, 0], 1, HITA + Math.PI / 2), V = [0, 1, 2].map(i => .70 * W[i] - .71 * Q[i]), far = t < 0 ? .85 * t : .85 * 1.05 * (1 - Math.exp(-t / 1.05)); let p = [0, 1, 2].map(i => Q[i] * 1.54 + V[i] * far); const sink = smooth(.7, 3.6, t), l = Math.hypot(...p); p = p.map(v => v * mix(1, .50 / l, sink));
  return { p, r: .54 * (1 - .30 * sink - .22 * smooth(3, 6, t)), V: W, long: .75 * smooth(.05, 1.8, t), Q };
}
// Moons of the other planets come from clods of the disc in the same way: seconds before each meets its moon.
const small = (m, i) => { const n = m[0] === 'io' ? 7 : m[1] === 0 ? 3 : m[1] === 1 ? 12 : 6; return [...Array(n)].map((_, j) => ({ meets: mix(m[5] + (m[1] === 4 ? .9 : 1), m[6] - .3, n > 1 ? j / (n - 1) : 1), r: .55 + .3 * (((j * 5 + i) % 4) / 3), side: (j + i) % 2 ? 1 : -1, pace: .30 + .12 * ((j * 7 + i) % 5) / 4, up: ((j * 5 + i) % 7) / 6 - .5 })); };
const PARTS = SMALL.map(small), BIRTHS = HIT - 7, STILL = GATHERED + 3;
// A picture asks for the same places some fifty times. They are kept for its second, and nobody writes into them: anew each time they were half of all the small lists the film throws away.
const HOSTS = new Map(WORLDS.map((w, n) => [w[0], n])), LITTLE = new Map(SMALL.map(m => [m[0], m])), seats = new Map(); let seated = NaN;
function place(id, s, near = 1) { if (near !== 1) return stood(id, s, near); if (s !== seated) { seats.clear(); seated = s; } let p = seats.get(id); if (!p) seats.set(id, p = stood(id, s, 1)); return p; }
function stood(id, s, near) {      // where a body stands, its size when it is whole; near: how much smaller a planet far off is drawn with all its moons
  if (id === 'sun') return [0, 0, 0, .9]; const n = HOSTS.get(id); if (n !== undefined) { const a = spin(s, n), r = orbit(n, s); return [r * Math.cos(a), r * Math.sin(a), 0, WORLDS[n][2]]; }
  const m = LITTLE.get(id); if (m) { const P = place(WORLDS[m[1]][0], s), out = (E, r, a) => [0, 1, 2].map(i => P[i] + P[3] * near * r * (E[0][i] * Math.cos(a) + E[1][i] * Math.sin(a))); if (m[1] !== 3) return [...out(m[1] === 1 ? RINGS : FLAT, m[2], spin(m[9], m[1]) + Math.PI + m[8] + (s - m[9]) * m[4]), m[3]];
    const [r, f] = (id === 'mate' ? MATE : TRITON)(s), side = spin(SWING, 3) + 4.1, p = out(SLANT, r, side - f), k = .42 * P[3] * (id === 'mate' ? 1 : 0) * near; return [p[0] + k * Math.cos(s * 1.3), p[1] + k * Math.sin(s * 1.3), p[2] + k * .4, m[3]]; }
  const e = place('earth', s); if (id === 'moon') return [...inPlane(e, .18 * near * moonR(s), moonA(s)), .049]; return [e[0], e[1], e[2], .098];      // Theia is drawn with the blow, see birth()
}
// Discs round the planets the moons gather in: number of the planet, from, till.
const DISCS = [[1, 14.6, 25.8], [2, 30.4, 39.2], [5, 63.3, 69.4]], MARS = 63.3, moonly = id => id === 'jupiter' || id === 'saturn' || id === 'mars';
/// Everything the scene of the Solar System is told, in the order of Cosmos::kSystem. s: seconds since the Sun.
// ---- the fall of the asteroid: a stone of eleven kilometres comes at twenty kilometres a second, aslant, sixty degrees to the ground. The camera leaves the Earth for a place out in space on its way; small stones and dust fly past it first, the stone itself comes out from behind the camera (PASS) and goes on ahead, and the camera falls beside it,
// hangs over the clouds while it goes through the air (that at its true pace), and draws back before the fire. Lengths in radii of the Earth from its middle.
const turned = s => Math.PI + spin(197.5, 7) + 24 * RAD - .10 * Math.max(0, later(106) - s) + .02 * Math.max(0, s - 197.5) - .055 * Math.max(0, s - 204) ** 2 / (Math.max(0, s - 204) + 4);
const POLE = plane([.32, -.24, .917]), POLE3 = cross(POLE[0], POLE[1]), STRUCK = [.317, -.871, .375], STONE = .0009, EVE = -21, REST = 14.5, CLOSE = 1.36;      // where it struck, on the map of its day
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], add = (a, b, k) => a.map((v, i) => v + b[i] * k), toward = (a, b, t) => unit(a.map((v, i) => mix(v, b[i], t)));
function spot(s) { return mapped(STRUCK, s); }
function mapped(from, s) { const w = turned(s), S = Math.sin(w), K = Math.cos(w), [x, y, z] = from, a = K * x - S * y, b = S * x + K * y; return unit([0, 1, 2].map(i => POLE[0][i] * a + POLE[1][i] * b + POLE3[i] * z)); }
const height = T => { if (T > -2.5) return .00314 * Math.max(0, -T); const a = -15.5, b = -2.5; if (T < a) return Math.exp(2.6 + (a - T) * .12); const u = (T - a) / (b - a), h = b - a, u2 = u * u, u3 = u2 * u; return Math.exp((2 * u3 - 3 * u2 + 1) * 2.6 + (u3 - 2 * u2 + u) * h * -.12 + (-2 * u3 + 3 * u2) * Math.log(.00785) + (u3 - u2) * h * -.4); };
// How far the camera is behind the stone, in sizes of it: at first the stone is behind the camera. What flies about it: 0..1 of the stones and the dust before it, and how much it shakes.
const PASS = -12.6, COMES = [[-16.6, -15, 0], [PASS, 0, 1.15], [-10.3, 2.7, 1.3], [-8, 5.6, 0]], behind = T => { if (T <= -16.6) return -15; const n = COMES.findIndex((q, i) => i && T < q[0]); if (n < 0) return 5.6; const [a, p, v] = COMES[n - 1], [b, q, w] = COMES[n], h = b - a, u = (T - a) / h, u2 = u * u, u3 = u2 * u; return (2 * u3 - 3 * u2 + 1) * p + (u3 - 2 * u2 + u) * h * v + (3 * u2 - 2 * u3) * q + (u3 - u2) * h * w; }, BURN = -4.45, dusty = T => smooth(-18.2, -14.6, T) * (1 - .45 * smooth(-10, -5.5, T)) * (1 - smooth(-4.6, -3.4, T));
const quake = T => .0016 * smooth(-17.4, -15, T) * (1 - smooth(-9, -7, T)) + .017 * smooth(-15.6, PASS + .1, T) ** 2 * (1 - smooth(PASS + .3, PASS + 3.4, T)), tremble = (T, a, b, c) => .5 * Math.sin(T * 39 + a) + .32 * Math.sin(T * 61.7 + b) + .26 * Math.sin(T * 17.3 + c);
// With the glade at hand (whole) the fall is seen once and from there: the camera lets the stone go ahead, comes to stand over the glade with all of the Earth before it (HANGS, radii), and after the blow it comes up out of the dust there (RISES).
// LETS: the seconds before the blow in which it leaves the stone (evenly on the clock of the film, whose story comes to a stand meanwhile: GAPS.eyes), OUT: those after it in which it finds back to the way of the film. Without the glade all of it is seen from beside the stone and from space.
const LETS = [-11, -9.65], OUT = [3.4, 9.6], HANGS = 2.7, RISES = 1.02, aside_ = (T, whole) => !whole ? 0 : T < 0 ? smooth(0, .88, 1 - Math.cbrt(1 - clamp((T - LETS[0]) / (LETS[1] - LETS[0]), 0, 1))) : 1 - smooth(...OUT, T);
function chase(s, eye, up, whole) {      // eye, up: those of the film when nothing falls
  const T = s - STRIKE, P = spot(s), east = unit(cross([0, 0, 1], P)), north = cross(P, east), t = unit(add(add([0, 0, 0], east, .9), north, .45)), w = unit(add(add([0, 0, 0], P, .866), t, .5)), D = height(T), A = add(P, w, D);
  const hold = .019 * Math.exp(4.78 * (1 - Math.exp(-Math.max(0, T - .15) / 2.6))), gap = behind(T), near = gap * STONE, back = (((D + near) ** 4 + hold ** 4) ** .25), aside = mix(mix(1.9, CLOSE, smooth(-15.5, PASS, T)), 3.47, smooth(-11.2, -8, T)) * STONE + .95 * Math.max(0, back - D - near); let E = add(add(P, w, back), t, aside);
  // To the stone the way shrinks by equal shares, so it grows out of a dot; from the fire the camera goes home round the Earth.
  const length = v => Math.hypot(...v), blend = (O, a, b, k) => { const x = add(a, O, -1), y = add(b, O, -1), X = length(x), Y = length(y); return add(O, toward(x.map(v => v / X), y.map(v => v / Y), k), Math.exp(mix(Math.log(X), Math.log(Y), k))); };
  if (T < -15.8) E = blend(A, eye, E, smooth(EVE, -15.8, T)); else if (T > 3.5) E = blend([0, 0, 0], E, eye, smooth(3.5, REST, T));
  const off = aside_(T, whole); if (off > 0) { const h = Math.exp(mix(Math.log(HANGS), Math.log(RISES), smooth(-9, 2, T))), G = mapped(HERD, s).map(v => v * h); E = blend(T < 0 ? A : [0, 0, 0], E, G, off); }
  const down = off * (1 - smooth(-6, 0, T)), to = (x, y) => unit(add(x, y, -1)), see = toward(to(A, E), to(P, E), T > 0 ? 1 : mix(.52, .46, smooth(PASS + 1, -8.8, T))), centre = unit(E.map(v => -v)), look = toward(centre, see, smooth(PASS - .7, PASS + 1.5, T) * (1 - smooth(2.5, REST - 2, T)) * (1 - smooth(.35, 1, down))), high = toward(up, P, smooth(-14, -7, T) * (1 - smooth(4, REST, T)));
  const q = quake(T) * (1 - off); if (q > 1e-6) { const r = unit(cross(high, look)), v = cross(look, r), a = q * tremble(T, 0, 1.3, 4), b = q * tremble(T, 2.1, 5.2, .7), c = q * .6 * tremble(T, 3.3, .4, 2.2); return { P, w, A, D, E, off, down, look: unit(look.map((x, i) => x + r[i] * a + v[i] * b)), up: unit(high.map((x, i) => x + r[i] * c)) }; }
  return { P, w, A, D, E, off, down, look, up: high };
}
// ---- the way out: one straight flight without a stop, from the Earth to all of the Universe that can be seen. The distance grows by equal shares: some threefold every second, faster where there is nothing between
// the planets and the stars, a little slower past the Galaxy. The Earth stays in the middle of the picture, all else comes in from the sides and draws together there.
// SCALE: kiloparsecs in a length of the Solar System (AU). SEEN: how far the relic light has come to us (z 1090), kiloparsecs of today. AWAY: how many times the way has grown, its logarithm; six seconds before the logo all is in the picture, and the camera only creeps on.
const FROM_ = LEAVE - SUN, SCALE = 4.84814e-9 / AU, SEEN = (() => { let d = 0; for (let i = 0; i < N; i++) { const a = Math.exp(L0 + (i + .5) * step); if (a > 1 / 1091) d += step / (a * E(a)); } return d * 299792.458 / H0 * 1e3; })();
const NEAR = WAY[WAY.length - 1][2] * WORLDS[7][2], among_ = (l, a, b, c, d) => smooth(Math.log(a), Math.log(b), l) * (1 - smooth(Math.log(c), Math.log(d), l));
const AWAY = (() => {
  const T = LOGO - LEAVE - 6, dt = .02, n = Math.round((END - LEAVE) / dt) + 1, n1 = Math.round(T / dt), begin = Math.log(NEAR * SCALE), whole = Math.log(3.55 * SEEN) - begin, run = t => smooth(-.6, 4.2, t) * (1 - .978 * smooth(T - 8.5, T + .5, t)), pace = l => 1 + .7 * among_(l, 4e-10, 2e-9, 3e-8, 4e-6) + 1.2 * among_(l, 8e-8, 4e-6, 1e-5, 3e-4) + .35 * among_(l, 1e-6, 1e-4, 3e-3, .3) - .30 * among_(l, 3, 14, 90, 600);
  const way_ = v => { const x = [0]; for (let i = 0; i < n; i++) x.push(x[i] + v * dt * run((i + .5) * dt) * pace(begin + x[i])); return x; }; let a = .5, b = 4; for (let i = 0; i < 40; i++) { const v = (a + b) / 2; if (way_(v)[n1] < whole) a = v; else b = v; }
  const x = way_(a); return t => { const q = clamp(t / dt, 0, n - 1e-6), i = Math.floor(q); return mix(x[i], x[i + 1], q - i); };
})();
// EDGE: the second from which the page says what the ball is.
// Where the flight goes: up out of the plane of the planets and past the Sun at a distance; seen along this way the Galaxy lies aslant.
const WAY_OUT = [-125 * RAD, 23 * RAD];
function leaving(o, s) {
  const t = s - FROM_, k = smooth(0, 9.5, t), to = WAY_OUT[0], e = place('earth', s); for (let i = 0; i < 3; i++) o[i] = e[i]; o[3] *= Math.exp(AWAY(t)); o[4] = mix(o[4], to + Math.round((o[4] - to) / 2 / Math.PI) * 2 * Math.PI, k); o[5] = mix(o[5], WAY_OUT[1], k);
}
const TURNS = {};
function system(s, whole = true) {
  const u = told(s), o = new Float64Array(SIZE), n = Math.max(0, WAY.findIndex((k, i) => i < WAY.length - 1 && s < WAY[i + 1][0])), a = WAY[s >= WAY[WAY.length - 1][0] ? WAY.length - 2 : n], b = WAY[WAY.indexOf(a) + 1], go = clamp((s - a[0]) / (b[0] - a[0]), 0, 1), far = a[1] !== b[1], x = (far ? gently : smooth)(0, 1, go), A = place(a[1], s), B = place(b[1], s);      // from world to world it sets off and arrives softer still
  const round = (k, P) => k[1] === 'sun' ? 1.2 + k[3] * RAD : Math.atan2(P[1], P[0]) + Math.PI + k[3] * RAD; let ya = round(a, A), yb = round(b, B); yb += Math.round((ya - yb) / 2 / Math.PI) * 2 * Math.PI;
  const apart = Math.hypot(A[0] - B[0], A[1] - B[1]), hop = far ? (4 * go * (1 - go)) ** 3 : 0; for (let i = 0; i < 3; i++) o[i] = mix(A[i], B[i], x);
  o[3] = Math.exp(mix(Math.log(a[2] * A[3]), Math.log(b[2] * B[3]), x)) + (a[1] === b[1] ? 0 : .30 * apart * hop); o[4] = mix(ya, yb, x); o[5] = mix(a[4], b[4], x) * RAD + (a[1] === b[1] ? 0 : .16 * hop); if (s < FALL[1] - T1) o[3] = nearing(s + T1) * CORE; o[6] = smooth(-11, -5, s) * (1 - .86 * smooth(26, 42, u)) * (1 - smooth(44, 62, u)); o[7] = mix(2.0, 3.6, smooth(20, 42, u)); o[8] = s; if (s > FROM_) leaving(o, s);
  // How wide a body is drawn. By it as told in WORLDS; seen from elsewhere as in truth, but not less than a point. While the places are drawn, "by it" goes by what the camera looks at, and a view of the whole disc shows the planets large, too.
  const Z = spread(s), out = Math.hypot(o[0], o[1]), unit_ = unitAt(out, s), eye_ = [Math.cos(o[5]) * Math.cos(o[4]), Math.cos(o[5]) * Math.sin(o[4]), Math.sin(o[5])].map((v, k) => o[k] + v * o[3]), close = 1 - smooth(25, 50, o[3]);
  const seen = (p, km, drawn, k) => Math.exp(mix(Math.log(drawn), Math.log(Math.max(km / KM * unit_, DOT * Math.hypot(p[0] - eye_[0], p[1] - eye_[1], p[2] - eye_[2]))), k));
  const whose = id => { const m = LITTLE.get(id); return m ? m[1] : id === 'moon' ? 7 : HOSTS.get(id) ?? -1; }, mine = [whose(a[1]), whose(b[1])], sunward = mix(+(a[1] === 'sun'), +(b[1] === 'sun'), x);
  const away = (p, n) => { const reach = Math.max(.18 * 5.1 * (n === 7), ...SMALL.filter(m => m[1] === n).map(m => m[2] * WORLDS[n][2])); return mix((mine.includes(n) ? smooth(reach + .1, reach + Math.max(.8, .75 * apart), Math.hypot(p[0] - o[0], p[1] - o[1])) : 1) * close, smooth(12, 30, Math.hypot(p[0] - eye_[0], p[1] - eye_[1], p[2] - eye_[2])), Z); };
  const falls = []; NAMES.forEach((id, i) => {
    const moon = SMALL[i - 11], w = WORLDS[i - 1], m = 9 + 4 * i, q = 9 + 4 * BALLS + 4 * i, home = moon ? moon[1] : w ? i - 1 : id === 'moon' ? 7 : -1, host = home >= 0 ? place(WORLDS[home][0], s) : null;
    const less = host ? seen(host, TRUE[home][1], host[3], away(host, home)) / host[3] : 1, p = place(id, s, less); for (let c = 0; c < 4; c++) o[m + c] = p[c]; let grown = 1, heat = 0, map = -1, turn = s * .10;
    if (id === 'sun') { grown = smooth(-10, 0, s); heat = 1 - smooth(0, 10, s); o[m + 3] = p[3] * mix(.5, 1, smooth(-7, -.5, s)) * mix(1.25, 1, smooth(-1, 6, s)); o[m + 3] = seen(p, SUNKM, o[m + 3], Math.max((1 - sunward) * close, Z)); }
    else if (w) { const u = clamp((s - w[4]) / (w[5] - w[4]), 0, 1); grown = u; heat = s < w[4] ? 0 : (id === 'uranus' || id === 'neptune' ? 1 - smooth(w[5] - 2.2, w[5] + .35, s) : 1 - smooth(w[5] - 1.2, w[5] + 2.2, s)); o[m + 3] = u <= 0 ? 0 : p[3] * mix(.16, 1, u ** .75); map = w[6]; const seed = smooth(w[4] - 2.5, w[4], s); if (u <= 0) o[m + 3] = p[3] * .16 * seed;
      // Seen from afar as a few sparks, thicker as the camera comes: how much of it falls, 0..1.
      const near = Math.hypot(p[0] - o[0], p[1] - o[1]), v = (1 - smooth(w[5] - .6, w[5] + (moonly(w[0]) ? .8 : 2), s)) * (1 - .72 * smooth(2, 12, near)) * smooth(w[4] - 2.5, w[4] + .7, s); if (v > .003) falls.push([i, u > 0 ? u : -Math.max(seed, 1e-3), v, 0]); }
    else if (id === 'moon') { grown = s > GATHERED + .8 ? 1 : 0; o[m + 3] = grown * p[3] * less; heat = 1 - smooth(GATHERED + 1, GATHERED + 12.5, s); map = 6; turn = s * .10; }      // until then she is one of the clods
    else if (moon) { map = moon[7]; turn = Math.atan2(p[1] - host[1], p[0] - host[0]); if (moon[1] === 3) { grown = s > FROM && (id !== 'mate' || s < 62) ? 1 : 0; heat = id === 'mate' ? 0 : .55 * smooth(SWING - 1, SWING + 1, s) * (1 - smooth(SWING + 4, SWING + 9, s)); o[m + 3] = grown * p[3] * less * smooth(FROM, FROM + 1, s) * (id === 'mate' ? 1 - smooth(57, 61, s) : 1); }      // the pull of Neptune kneads and heats it
      else { const list = PARTS[i - 11]; grown = smooth(moon[5], moon[6], s); heat = (1 - smooth(moon[6] - .5, moon[6] + 2.5, s)) * (moon[1] === 4 ? .35 : .8); o[m + 3] = grown <= 0 ? 0 : p[3] * less * grownBy(list, s, .02) * smooth(moon[5], moon[5] + .4, s); } } else { o[m + 3] = 0; map = 4; }
    if (id === 'earth') turn = turned(s); const set = TURNS[id]; if (set) turn = .10 * (s - clamp(s - set.from, 0, .5)) + set.by;      // the neighbours show the same side as in the scene
    if (w) o[m + 3] *= less;
    o[q] = grown; o[q + 1] = heat; o[q + 2] = map; o[q + 3] = turn;
  });
  // From the stars the planets are lost in the light of the Sun.
  if (s > FROM_) { const k = 1 - smooth(Math.log(3e4), Math.log(3e5), Math.log(o[3])); if (k < 1) for (let i = 1; i < BALLS; i++) o[12 + 4 * i] *= k; }
  const g = 9 + 8 * BALLS, ring = smooth(HIT, HIT + .15, s) * (1 - smooth(GATHERED - 3, GATHERED + 3, s)), ago = Math.max(0, 4570 - 1000 * line(OURS, s, 0, 1)); if (ring > .003) falls.push([8, 1, ring, 1]);
  for (const [i, from, to] of DISCS) { const v = smooth(from, from + (i === 5 ? .6 : 3), s) * (1 - smooth(to - 2.6, to, s)) * (i === 5 ? .7 : 1); if (v > .003) falls.push([i, 1, v, 2]); }
  // Two bodies at most gather at once: the disc of moons is told first, for the balls are drawn with it.
  falls.sort((a, b) => b[2] - a[2]); const two = falls.slice(0, 2).sort((a, b) => b[3] - a[3]); (two[0] || [-1, 0, 0, 0]).forEach((v, k) => { o[g + k] = v; }); if (two[1]) two[1].forEach((v, k) => { o[SIZE - 4 + k] = v; });
  // The Earth: the cell of past.webp, melted rock, clouds and steam, how near to the equator the ice comes (sine of the latitude; over 1: none).
  let c = PAST.findIndex(v => v > ago); c = c < 0 ? PAST.length - 1 : c - 1 + (ago - PAST[c - 1]) / (PAST[c] - PAST[c - 1]);
  o[g + 4] = c; o[g + 5] = (1 - smooth(66, 74, u) * .9 - smooth(74, 78, u) * .1) * (1 - .62 * smooth(HIT - 7, HIT - 3, s) * (1 - smooth(HIT, HIT + 1, s))); o[g + 6] = mix(mix(smooth(68, 72, u) * 1.5, .50, smooth(74, 78.5, u)), .28, smooth(92.5, 95, u) * (1 - smooth(96.5, 98.5, u))) * mix(1, .8, smooth(114, 119, u));
  o[g + 7] = mix(mix(mix(1.25, -.2, smooth(91.8, 94.4, u) * (1 - smooth(96.6, 98.8, u))), 1.2, smooth(99, 101, u)), .93, smooth(115.5, 119, u)) + .0; 
  o[g + 8] = smooth(118.2, 121.5, u); o[g + 9] = smooth(86, 91, u); o[g + 10] = s - STRIKE; o[g + 11] = Math.max(1 - smooth(75.5, 78.5, u), 0) * -4000 - 700 * smooth(2400, 4000, ago);      // photograph of today, oxygen in the air, the asteroid, sea over the land
  // The birth of the Moon, and the clods other moons come from: seconds since the blow, the turn of the disc; the body that strikes; the clods and whose they are.
  const h = g + 12, z = h + 20; o[h] = s > BIRTHS && s < STILL ? s - HIT : -99;
  if (o[h] > -99) { const T = theia(s); o[h + 1] = phase(s - HIT); o[h + 2] = HITA; o[h + 3] = 1 - smooth(GATHERED - 5, GATHERED + 3, s); T.p.forEach((v, i) => { o[h + 4 + i] = v; o[h + 8 + i] = T.V[i]; o[h + 12 + i] = T.Q[i]; }); o[h + 7] = s < HIT + 6 ? T.r : 0; o[h + 11] = T.long;
    const list = clods(s); o[h + 16] = s < HIT || s > GATHERED + .8 ? 0 : list.length; o[h + 17] = 1 - .62 * smooth(HIT + 2, HIT + 13, s); o[h + 18] = .05; o[h + 19] = 8; list.forEach((v, i) => v.forEach((x, k) => { o[z + 4 * i + k] = x; })); }
  else for (const [host, from, to] of DISCS) if (s > from - (host === 5 ? 3 : 0) && s < to) { let n = 0; const R = o[9 + 4 * host + 3]; o[h + 17] = host === 5 ? .35 : .75; o[h + 18] = .006; o[h + 19] = host;
    SMALL.forEach((m, i) => { if (m[1] !== host - 1) return; const c = 9 + 4 * (11 + i), E = host === 2 ? RINGS : FLAT, up = cross(E[0], E[1]), v = [0, 1, 2].map(k => o[c + k] - o[9 + 4 * host + k]), a = Math.atan2(v[0] * E[1][0] + v[1] * E[1][1] + v[2] * E[1][2], v[0] * E[0][0] + v[1] * E[0][1] + v[2] * E[0][2]), all = Math.cbrt(PARTS[i].reduce((x, q) => x + q.r ** 3, 0));
      for (const q of PARTS[i]) { const left = q.meets - s; if (left < -.4 || n >= 16) continue; const l = Math.max(0, left), ro = Math.hypot(...v) / R * (1 + q.side * Math.min(.14, .06 * l)), an = a - q.side * l * q.pace; for (let k = 0; k < 3; k++) o[z + 4 * n + k] = ro * (E[0][k] * Math.cos(an) + E[1][k] * Math.sin(an)) + up[k] * q.up * .12 * Math.min(1, l); o[z + 4 * n + 3] = m[3] / WORLDS[host - 1][2] * q.r / all * smooth(host === 5 ? MARS : from + 1.5, host === 5 ? MARS + .5 : from + 3, s) * (1 - smooth(q.meets - .05, q.meets + .35, s)); n++; } });
    // Mars is struck first: the body that comes, aslant, and the place it hits.
    if (host === 5) { const a = spin(MARS, 4) + Math.PI - .30, Q = inPlane([0, 0, 0], 1, a, .10), W = inPlane([0, 0, 0], 1, a + Math.PI / 2), t = s - MARS; for (let k = 0; k < 3; k++) { o[h + 12 + k] = Q[k]; if (t < 0) o[z + 4 * n + k] = Q[k] * 1.12 + (W[k] * .72 - Q[k] * .69) * 1.5 * t; } o[h + 15] = t; o[h + 2] = a; if (t < 0) { o[z + 4 * n + 3] = .20; n++; } } o[h + 16] = n; }
  // How much wider an upright screen sees, so that both bodies are in the picture. The camera beside the asteroid: what it looks along and its up, given as they are; the stone, the place of the blow, the way it came.
  const T = s - STRIKE, c0 = z + 64; o[c0 + 18] = Math.max(smooth(HIT - 6, HIT - 3, s) * (1 - smooth(GATHERED - 2, GATHERED + 3, s)), smooth(EVE + 2, -15, T) * (1 - smooth(4, 12, T))); if (T > EVE && T < REST) {
    const cp = Math.cos(o[5]), B = [cp * Math.cos(o[4]), cp * Math.sin(o[4]), Math.sin(o[5])], C = o.slice(9 + 32, 9 + 35), R = o[9 + 35], eye = [0, 1, 2].map(i => (o[i] + B[i] * o[3] - C[i]) / R), up = [-Math.sin(o[5]) * Math.cos(o[4]), -Math.sin(o[5]) * Math.sin(o[4]), cp], F = chase(s, eye, up, whole), off = F.off, near_ = T < -5 ? STONE * 5.6 : Math.max(.02, Math.hypot(...add(F.E, F.P, -1))), dist = Math.exp(mix(Math.log(near_), Math.log(Math.hypot(...F.E)), F.down)); o[c0 + 18] *= 1 - off;
    for (let i = 0; i < 3; i++) { o[i] = C[i] + R * (F.E[i] + F.look[i] * dist); o[c0 + i] = -F.look[i]; o[c0 + 3 + i] = F.up[i]; o[c0 + 7 + i] = F.A[i]; o[c0 + 11 + i] = F.P[i]; o[c0 + 15 + i] = F.w[i]; } o[3] = R * dist; o[c0 + 6] = 1 + (T < 0 ? dusty(T) * (1 - off) : 0); o[c0 + 10] = T < 0 ? STONE : 0; o[c0 + 14] = F.D;
    if (T <= BURN && T > -18.4) { o[g] = 8; o[g + 1] = 1; o[g + 2] = dusty(T) * (1 - off); o[g + 3] = 5; }      // small stones and dust that fly past the camera and trail behind the stone
    if (T < 0 && T > BURN) { o[g] = 8; o[g + 1] = 1; o[g + 2] = smooth(.0175, .009, height(T) * .866); o[g + 3] = 4; }      // drops and splinters that stay behind
    if (T > 0) { o[g] = 8; o[g + 1] = 1; o[g + 2] = smooth(0, .1, T) * (1 - smooth(9, 13, T)); o[g + 3] = 3; } }
  return o;
}
// ---- down to the dinosaurs: LONG seconds put into the film before the asteroid comes. All above counts without them; s: the second of the film, plain(s): that of the story above -------
// The hundred million years up to the time of Hell Creek go by while the film comes down to the clouds.
const DIVE = SUN + STRIKE - 22.3, LONG = 24.2, RUN = 1.2, NET = LONG - RUN, STEPS = [[0, 0], [3.2, 1.198], [LONG, RUN]], plain = s => s <= DIVE ? s : s < DIVE + LONG ? DIVE + line(STEPS, s - DIVE, 0, 1) : s - NET, shown = s => s <= DIVE ? s : s < DIVE + RUN ? DIVE + line(STEPS, s - DIVE, 1, 0) : s + NET;
// Part of the dive: 0..1 how low the eye of the film is, 0..1 the way down to the ground and on it (the scene of world.js is seen, not the film). CLOUD: when one picture melts into the other and back; both stand over the same place then.
const CLOUD = [3.4, LONG - 3.4], HERD = unit([.241, -.541, .806]);      // Hell Creek on the map of its day
const low = s => smooth(0, CLOUD[0], s - DIVE) * (1 - smooth(CLOUD[1], LONG, s - DIVE)), ground = s => { const t = s - DIVE; return t > CLOUD[0] && t < CLOUD[1] ? (t - CLOUD[0]) / (CLOUD[1] - CLOUD[0]) : -1; };
function dived(s, whole = true) {
  const o = system(plain(s + SUN) - SUN, whole), k = low(s + SUN); if (k <= 0) return o;
  // The eye comes over the place itself, down to a quarter of the Earth's radius over the ground; from there the scene goes on down. Without the scene below (whole: false) it only comes nearer.
  const e = 9 + 32, C0 = [o[e], o[e + 1], o[e + 2]], R = o[e + 3], cp = Math.cos(o[5]), back = [cp * Math.cos(o[4]), cp * Math.sin(o[4]), Math.sin(o[5])], eye = [0, 1, 2].map(i => o[i] + back[i] * o[3] - C0[i]), far = Math.hypot(...eye), over = mapped(HERD, plain(s + SUN) - SUN);
  const way = toward(unit(eye), over, smooth(0, .8, k)), r = Math.exp(mix(Math.log(far), Math.log((whole ? 1.25 : 3.4) * R), k * k)); for (let i = 0; i < 3; i++) o[i] = C0[i]; o[3] = r; o[5] = Math.asin(clamp(way[2], -1, 1)); const a = Math.atan2(way[1], way[0]); o[4] = a + Math.round((o[4] - a) / 2 / Math.PI) * 2 * Math.PI; return o;
}
// The lumps of the first fog. Space doubled some forty times in the six seconds after the blast: drawn at that rate every picture would have another pattern, a flicker. So as long as the fog
// is seen its lumps grow at a pace of their own, all in all to twice the size: past a whole doubling the noise of kFogF starts anew. What the page writes stays the true number.
const lumps = (u, l, a) => l > 5.7 ? a : 2 ** (-60 + .02 + .95 * (1 - Math.exp(-Math.max(0, u + 2) / 9)));
// What is seen on the way out, by the distance alone. Each picture has come before the one it is seen in goes, so nothing blinks: the Sun is a star among others, the band of the Milky Way opens into the disc, the disc is a galaxy of the web.
// wide: how much fits into the height, megaparsecs; close to the Earth, which is drawn larger than it is, the true number is given.
function outwards(s, a) {
  const o = NEAR * Math.exp(AWAY(s - FROM_)), kpc = o * SCALE, l = Math.log(kpc), by = (x, y) => smooth(Math.log(x), Math.log(y), l), true_ = mix(Math.log(WAY[WAY.length - 1][2] * 6371 / 3.0857e16), l, smooth(Math.log(1), Math.log(60), Math.log(o)));
  return { drawn: a, bang: 99, fog: 0, relic: 0, web: by(120, 2000), galaxy: kpc < .05 ? 0 : 1 - by(2600, 9000), cloud: 0, early: 0, far: kpc / (BOX * 1e3 * a), farGalaxy: kpc, slide: 1, near: 9, stars: by(1.2e-5, 2e-4) * (1 - by(.5, 3)), sky: 1 - by(.15, 1.6), lead: 1, solar: 1 - by(3e-4, 4e-3), wide: Math.exp(true_) * .6498 / 1e3 };
}
// The matter of the web, l: logarithm of the years. It is seen faintly while the light of the fog still goes out, so that the dark ages are dark and not a black screen, and the camera stands among it from the first.
const gathers = l => .6 * smooth(5.5, 6.5, l) + .4 * smooth(7.2, 8.9, l);
function moment(moment_, whole) {
  const second = plain(moment_);
  const u = second - PRE, years = at(second), q = space(years), l = Math.log10(years), K = q.kelvin;
  const s = u, kpc = fall(s, q.a);
  const dive = smooth(100, 115, s), deep = clamp((s - 100) / 15, 0, 1), within = Math.log(kpc / (BOX * 1e3 * q.a));      // into the Galaxy; how near it is, in sizes of the box of the web
  if (second >= LEAVE) return { s: moment_, years, ...q, ...outwards(second - SUN, q.a), system: dived(moment_ - SUN, whole) };
  const sys = u > 95 ? dived(moment_ - SUN, whole) : null;
  return { s: moment_, years, ...q, drawn: lumps(u, l, q.a), bang: u < 0 ? second - FLASH : 99, fog: 3 * Math.exp(-7 * smooth(5.32, 5.80, l)) * (1 - smooth(5.72, 5.82, l)), relic: smooth(600, 2500, K) ** 1.4 * smooth(5.3, 5.6, l), web: gathers(l) * smooth(Math.log(.055), Math.log(.36), within), galaxy: smooth(Math.log(.33), Math.log(.06), within) * (s < 116 ? 1 : 0), cloud: smooth(106.5, 110.5, u) * (1 - smooth(122.5, 129, u)),
    early: 1 - smooth(1.8, 8.5, u), far: kpc / (BOX * 1e3 * q.a), farGalaxy: kpc * Math.exp(-9.2 * (deep * deep * (3 - 2 * deep))),
    slide: smooth(99, 107, s), near: s < FALL[1] ? nearing(s) : Math.min(7, sys[3] / CORE), stars: smooth(101, 105, s) * (1 - smooth(114, 117, s)), sky: smooth(107, 114, s), lead: dive, solar: smooth(112.5, 115.5, s), system: sys };
}
// ---- seconds put in later: visits to what is there today (universe.js, the scene of world.js), and room for the teller. All above counts without them. ------------------------------------
// GAPS: [the second of the story above where it begins, seconds of the story that go by, seconds of the film they take, steps]. s: the second of the film, bare(s): that of the story, full(b): the way back.
// to...: the flight from one planet to the next takes its time, or the camera would swing round by fifty degrees a second.
// The story comes to a stand and sets off again without a jerk: at both ends of a gap its pace is that of the film beside it, EASE seconds long it falls to next to nothing. The page darkens the picture for a cut meanwhile.
const EASE = .7, slowly = (run, long) => { const n = 24, rest = (run - 2 * EASE / 3) / (long - 2 * EASE / 3), at = t => rest * t + (1 - rest) * EASE / 3 * (1 - (1 - Math.min(1, t / EASE)) ** 3), go = [...Array(n + 1)].map((_, i) => [EASE * i / n, at(EASE * i / n)]); return [...go, ...go.map(([t, v]) => [long - t, run - v]).reverse()]; }, GAPS = {
  galaxies: [PRE + 69.6, .5, 37.5], stars: [PRE + 100.6, .5, 41.5], toJupiter: [SUN + 12.4, 2.8, 5], toIo: [SUN + 19.1, 2.5, 4], toSaturn: [SUN + 26.1, 3.1, 6.2], toTitan: [SUN + 33.3, 2.3, 3.8], rings: [SUN + 38.8, .5, 42.9], toUranus: [SUN + 39.4, 2.1, 5.4], uranus: [SUN + 43.9, .5, 20], toNeptune: [SUN + 44.5, 2.1, 5.4], neptune: [SUN + 49, .5, 20], toMars: [SUN + 56.7, 4.4, 8], mars: [SUN + 65, 3.1, 5, [[0, 0], [1, .8], [5, 3.1]]],
  marsToday: [SUN + 68.12, .5, 48], toMercury: [SUN + 68.7, 3.4, 7.8], mercuryToday: [SUN + 74.25, .5, 42], toVenus: [SUN + 74.85, 2.9, 7], venusToday: [SUN + 79.65, .5, 42], toEarth: [SUN + 80.25, 3.1, 7.2] };      // each right after its birth, while the camera still looks at it
// The fall as the triceratops see it (universe.js: watch()). DROPS: seconds till the film stands over the glade and the scene takes over; COMES_: one of them comes to set its foot down before the camera, by TROD the camera is with the herd; FLARE: until the sky lights up,
// BLAST: until the blast is over the camera (Omen.h, kArrives); EYED: till the film has the picture again. The story stands as long as the glade is seen and catches up in the last seconds, at its own pace: there the blow of the film
// is the blast of the glade. Where there is no glade (universe.js: leap()) the film goes on right there, and the blow is seen from space.
const DROPS = 3.7, TREADS = 10.2, TROD = 18.4, FLARE = TROD + 9.2, BLAST = FLARE + 9, EYED = BLAST + OUT[0]; GAPS.eyes = [SUN + STRIKE + NET + LETS[0], OUT[0] - LETS[0], EYED, (() => { const go = LETS[1] - LETS[0], tail = OUT[0] - LETS[1], n = 24, rows = [...Array(n + 1)].map((_, i) => [DROPS * i / n, go * (1 - (1 - i / n) ** 3) * .999]); return [...rows, [EYED - tail, go], [EYED, go + tail]]; })()];
const HOLES = Object.values(GAPS).map(([at, run, long, steps]) => ({ at, run, long, steps: steps || slowly(run, long) }));
const bare = s => { for (const h of HOLES) { if (s <= h.at) return s; if (s < h.at + h.long) return h.at + line(h.steps, s - h.at, 0, 1); s -= h.long - h.run; } return s; };
const full = b => { let more = 0; for (const h of HOLES) { if (b <= h.at) break; if (b < h.at + h.run) return h.at + more + line(h.steps, b - h.at, 1, 0); more += h.long - h.run; } return b + more; };
const TODAY = Object.fromEntries(['mars', 'mercury', 'venus'].map(id => [id, [full(GAPS[id + 'Today'][0]), GAPS[id + 'Today'][2]]]));      // the neighbours of the Earth as they are today: [second of the film, for how long]
const GALAXIES = full(GAPS.galaxies[0]), STARS = full(GAPS.stars[0]), RING = full(GAPS.rings[0]), URANUS = full(GAPS.uranus[0]), NEPTUNE = full(GAPS.neptune[0]), RLONG = GAPS.rings[2], SUNF = full(SUN);
/// Where the stone stands over the glade T seconds before the blow (T < 0), true to its way in chase(): degrees from north, over the horizon, and the way to the blow. It is under the horizon from 55 s before on.
function sighted(T) {
  const G = mapped(HERD, STRIKE), P = spot(STRIKE), w = chase(STRIKE - 1, [3, 0, 0], [0, 0, 1], false).w, at_ = add(P, w, .00314 * Math.max(0, -T)), east = unit(cross(POLE3, G)), north = cross(G, east), of = p => { const v = unit(add(p, G, -1)); return [Math.atan2(dot(v, east), dot(v, north)) / RAD, Math.asin(dot(v, G)) / RAD]; };
  const [azimuth, high] = of(at_), [toward] = of(P); return { azimuth: (azimuth + 360) % 360, high, toward: (toward + 360) % 360 };
}
// ---- through the giants: one flight without a cut, down out of the film into the clouds of the Saturn, Uranus and Neptune of today and up again; at Saturn it comes out by the rings, goes through them between the stones and on to the next planet -------
// The way is told in the axes of the planet, y its pole and x under the Sun, in radii of its equator: {eye, look, up}. The film and the scene of world.js (view.rail) stand on the same way, so where one picture gives way to the other
// (AIR, seconds from the beginning and the end) both show the same.
// high: [second, metres over the level of 1 bar]; over: where the way touches the clouds, degrees north and east of the Sun; way: from there towards this place; pace: how fast the ground goes by for the height (lengths of height + LIFT a second), till `rest`.
const VISIT = GAPS.uranus[2], LIFT = 3.5e4, POLES = { saturn: unit([.03, .42, .905]), uranus: [Math.sin(1.62) * .8, -Math.sin(1.62) * .6, Math.cos(1.62)], neptune: [Math.sin(.494) * .8, -Math.sin(.494) * .6, Math.cos(.494)] };
const GIANTS = {
  saturn: { at: RING, long: RLONG, air: [2.1, 3.5], km: 60268, flat: .09796, over: [24, -38], way: [8, -84], rest: [17, 20.5], high: [[0, 1.6e8], [2.1, 4.2e7], [4, 1.1e6], [6, 2.4e4], [8.5, 1.1e4], [11, 1.4e4], [13, 1.6e5], [15.3, 3.2e6], [17.6, 1.05e7], [21, 1.5e7]] },
  uranus: { at: URANUS, long: VISIT, air: [2.1, .8], km: 25559, flat: .0229, over: [-22, -8], way: [4, -20], rest: [15.5, 19], high: [[0, 1.1e8], [2.1, 2.4e7], [3.8, 6e5], [5.4, 1.2e4], [7.5, -4.6e3], [10.5, -5.4e3], [12.6, 1.4e4], [14.6, 6e5], [17, 1.2e7], [20, 7e7]] },
  neptune: { at: NEPTUNE, long: VISIT, air: [2.1, .8], km: 24764, flat: .0171, over: [-24, -34], way: [-12, -62], rest: [15.5, 19], high: [[0, 1.4e8], [2.1, 2.6e7], [3.8, 6.5e5], [5.4, 2e4], [7.5, -3.6e3], [10.5, -5.4e3], [12.6, 1.6e4], [14.6, 6e5], [17, 1.2e7], [20, 7e7]] } };
// The rings: how far from the axis (km, among the stones of ring C, with sky between them) and how many degrees round from the clouds; the second in which their plane is crossed, how fast (m/s), and how the way grows by equal shares before and after, up to `far` radii.
const THROUGH = { km: 86300, on: -34, at: 30.6, pace: 2.6, seed: .0073, in: 1.83, out: 2.3, far: 9, to: unit([-.13, -.32, .94]) };
const place_ = (lat, lon) => [Math.cos(lat * RAD) * Math.cos(lon * RAD), Math.sin(lat * RAD), -Math.cos(lat * RAD) * Math.sin(lon * RAD)], times = (v, k) => v.map(x => x * k), swing = (a, b, t) => { const c = clamp(dot(a, b), -1, 1), w = Math.acos(c); return w < 1e-6 ? b : w > 3.1 ? toward(a, b, t) : a.map((v, i) => (Math.sin((1 - t) * w) * v + Math.sin(t * w) * b[i]) / Math.sin(w)); };
// Through rows of [x, y] without a corner and without going past them (Fritsch and Carlson). Heights go by their asinh, so they may be below the level.
function softly(rows) {
  const n = rows.length, d = [], m = []; for (let i = 0; i < n - 1; i++) d.push((rows[i + 1][1] - rows[i][1]) / (rows[i + 1][0] - rows[i][0])); m.push(d[0]); for (let i = 1; i < n - 1; i++) m.push(d[i - 1] * d[i] <= 0 ? 0 : 2 / (1 / d[i - 1] + 1 / d[i])); m.push(d[n - 2]);
  return x => { if (x <= rows[0][0]) return rows[0][1] + m[0] * (x - rows[0][0]); if (x >= rows[n - 1][0]) return rows[n - 1][1] + m[n - 1] * (x - rows[n - 1][0]); let i = 0; while (x > rows[i + 1][0]) i++; const h = rows[i + 1][0] - rows[i][0], u = (x - rows[i][0]) / h, v = u * u, w = v * u; return (2 * w - 3 * v + 1) * rows[i][1] + (w - 2 * v + u) * h * m[i] + (3 * v - 2 * w) * rows[i + 1][1] + (w - v) * h * m[i + 1]; };
}
for (const g of Object.values(GIANTS)) {
  const R = g.km * 1e3, soft = 2e4, up = softly(g.high.map(([t, h]) => [t, Math.asinh(h / soft)])), dt = .02, n = Math.round(g.long / dt) + 200, sums = [0]; g.height = t => Math.sinh(up(t)) * soft;
  for (let i = 0; i < n; i++) { const t = (i + .5) * dt, h = Math.max(g.height(t), -1e4); sums.push(sums[i] + dt * (h + LIFT) / (R + h) * (1 - smooth(...g.rest, t))); }
  const mid = Math.round(8.5 / dt), A = place_(...g.over), B = place_(...g.way), T = unit(add(B, A, -dot(A, B))); g.round = t => { const q = clamp(t / dt, 0, n - 1e-6), i = Math.floor(q); return mix(sums[i], sums[i + 1], q - i) - sums[mid]; };
  // The ball is flattened: a height stands over the oval, not over a sphere. a: along the way, 0 where it touches the clouds.
  g.point = (a, h) => { const d = add(times(A, Math.cos(a)), T, Math.sin(a)), k = 1 - g.flat, l = 1 / Math.hypot(d[0], d[1] / k, d[2]); return times(d, l + h / R); }; g.along = a => add(times(T, Math.cos(a)), A, -Math.sin(a)); g.turn = 1.15;
}
/// The way itself at t seconds of the visit, without the film.
function course(id, t) {
  const g = GIANTS[id], a = g.round(t) * g.turn, h = g.height(t), R = g.km * 1e3; let eye = g.point(a, h); const near = unit(eye), on = g.along(a), low = smooth(7.2, 4.8, Math.log10(Math.max(h, 1) + LIFT)), dip = t < 8.5 ? mix(74, 4, low) : mix(-24, 4, low);
  let look = add(times(on, Math.cos(dip * RAD)), near, -Math.sin(dip * RAD)), up = near; look = unit(look); if (id !== 'saturn') { const back = smooth(12.6, 17.5, t); if (back > 0) look = unit(swing(look, unit(add(times(on, .75), near, .66)), back)); up = toward(up, g.high_, smooth(12.6, 18.5, t)); return { eye, look, up }; }
  const q = THROUGH, u = t - q.at, C = eye, lon = Math.atan2(-g.point(g.round(q.at) * g.turn, 0)[2], g.point(g.round(q.at) * g.turn, 0)[0]) / RAD + q.on, B = times(place_(0, lon), q.km / g.km), D_ = q.pace * u + q.seed * Math.sinh((u < 0 ? q.in : q.out) * u), D = D_ > 0 ? D_ / (1 + D_ / (q.far * R)) : D_, L = Math.hypot(...add(C, B, -1)) * R, V = times(add(C, B, -1), -R / L);
  if (u < 0) eye = add(B, V, D / (1 - D / L) / R); else eye = add(B, u > 0 ? swing(V, q.to, smooth(Math.log(3e3), Math.log(4e7), Math.log(D + 1))) : V, D / R);
  // Up to the rings with the eyes on the place they are crossed at, then flat over the stones, so that they come out of the depth towards the camera, and out into the open.
  const flat = unit([V[0], 0, V[2]]), side = cross(flat, [0, 1, 0]), over = unit(add(add(times(flat, .80), side, -.52), [0, 1, 0], -.15)), beside = unit(add(add(times(flat, .74), side, -.66), [0, 1, 0], .05)), aim = unit(add(B, eye, -1));
  if (t > 10.5) { if (u < -.05) look = swing(look, aim, smooth(10.8, 16.5, t)); const k = smooth(q.at - 8.5, q.at - 3.6, t); if (k > 0) look = swing(u < -3.6 ? look : over, over, k); if (u > -2.5) look = swing(look, beside, smooth(-2.5, 3, u)); if (u > 2.6) look = swing(look, q.to, smooth(2.6, 9.5, u)); up = toward(toward(up, [0, 1, 0], smooth(12.5, 18, t)), g.high_, smooth(q.at + 6, q.at + 11.5, t)); }
  return { eye, look: unit(look), up };
}
// ---- Mars, Mercury and Venus as they are today: one flight, too ----------------------------------------------------------
// Each is shown right after its birth. The film leads its camera onto the way of the scene (view.ride) and clears the space round the planet; then both pictures show the same planet from the same place, and the one goes over into the other. sun: over which place it stands;
// way: rows of [second of the visit, latitude, longitude, km (null: as far as the film stands), tilt, heading]. SEES: what the page adds: how much further off an upright screen stands, and the hand.
const SEES = { wide: 1, near: 1, tilt: 0, turn: 0, earth: null }, SEAMS = { near: [1.9, 4.3, 2.5, .3] }, NEIGHBOURS = {
  mars: { R: 3389.5, sun: [8, -112], way: [[0, 8, -80, null, 0, 0], [6.5, 6, -87, 2400, 14, -14], [12, -5.4, -84.5, 420, 40, -10], [16.5, -7.1, -84.05, 34, 62, -10], [21, -7.3, -84, .06, 82, -8], [29, -7.3, -84, .045, 84, 14], [33, -4, -88, 260, 58, 2], [39, 13, -120, 1500, 44, -12], [48, 8, -100, null, 0, 0]] },
  mercury: { R: 2439.7, sun: [0, -70], way: [[0, 10, -28, null, 0, 0], [6.5, 26, -36, 2300, 18, -14], [11.5, 50, -47, 340, 50, -50], [16, 57.5, -52.5, .06, 82, -96], [23, 57.5, -52.5, .045, 84, -80], [27.5, 61, -50, 420, 54, -50], [33, 72, -40, 1500, 42, -20], [42, 30, -28, null, 0, 0]] },
  venus: { R: 6051.8, sun: [20, 270], way: [[0, 5, 312, null, 0, 0], [6, -4, 306, 5000, 30, 20], [10, -7.5, 303, 220, 66, 60], [13.2, -7.5, 303, 9, 66, 105], [16.8, -7.5, 303, .35, 74, 145], [21, -7.5, 303, .013, 74, 182], [28.5, -7.5, 303, .011, 74, 212], [33.5, -7, 304, 700, 42, 280], [42, -7.5, 303, null, 0, 360]] } };
for (const id in NEIGHBOURS) Object.assign(NEIGHBOURS[id], { at: TODAY[id][0], long: TODAY[id][1], km: NEIGHBOURS[id].R });
/// The way between the rows: even, never past a row, logarithms for the distance.
function flown(id, t) {
  const { R, way, at, long } = NEIGHBOURS[id], level = far => R * (Math.hypot(1, Math.sqrt(Math.max(far * far - 1, 1e-6)) * .3249 / .3202) - 1), far = k => level(seems(id, k ? at + long : at, SEES.wide)), v = n => i => n === 3 ? Math.log(way[i][3] ?? far(i)) : way[i][n]; t = clamp(t, 0, long);      // the lenses of the film and of the scene differ
  let i = 0; while (i < way.length - 2 && t > way[i + 1][0]) i++; const h = way[i + 1][0] - way[i][0], k = (t - way[i][0]) / h;
  const [lat, lon, far_, tilt, heading] = [1, 2, 3, 4, 5].map(n => { const y = v(n), rise = j => (y(j + 1) - y(j)) / (way[j + 1][0] - way[j][0]), slope = j => { if (j <= 0 || j >= way.length - 1) return 0; const a = rise(j - 1), b = rise(j); return a * b > 0 ? 2 * a * b / (a + b) : 0; };
    return y(i) * (1 + 2 * k) * (1 - k) ** 2 + y(i + 1) * k * k * (3 - 2 * k) + h * (slope(i) * k * (1 - k) ** 2 - slope(i + 1) * k * k * (1 - k)); });
  return { body: id, lat: clamp(lat + (tilt < 5 ? SEES.tilt : 0), -89, 89), lon, distance: Math.exp(far_) * 1e3 * SEES.near, tilt: clamp(tilt + (tilt < 5 ? 0 : SEES.tilt), 0, 88), heading: heading + SEES.turn };
}
/// The same in the axes of the planet: y its pole, x under the Sun, in radii.
function ridden(id, t) {
  const g = NEIGHBOURS[id], q = flown(id, t), lon = (q.lon - g.sun[1]) * RAD, n = place_(q.lat, q.lon - g.sun[1]), east = [-Math.sin(lon), 0, -Math.cos(lon)], north = cross(n, east), H = q.heading * RAD, T = q.tilt * RAD, f = add(times(north, Math.cos(H)), east, Math.sin(H)), back = add(times(n, Math.cos(T)), f, -Math.sin(T));
  return { eye: add(n, back, q.distance / (g.R * 1e3)), look: times(back, -1), up: add(times(f, Math.cos(T)), n, Math.sin(T)) };
}
// The axes of a planet among those of the film: x under the Sun of the middle of the visit, y the pole.
for (const [id, g] of Object.entries(GIANTS)) g.seat = (() => { const s = bare(g.at) + .25 - SUN, P = place(id, s), y = POLES[id], S = unit([-P[0], -P[1], -P[2]]), x = unit(add(S, y, -dot(S, y))); g.sun = Math.asin(dot(S, y)) / RAD; g.size = P[3]; const z = cross(x, y); g.high_ = [x[2], y[2], z[2]]; return [x, y, z]; })();      // high_: what is up for the film
const inward = (M, v) => M.map(e => dot(e, v)), outward = (M, v) => [0, 1, 2].map(i => M[0][i] * v[0] + M[1][i] * v[1] + M[2][i] * v[2]);
// The pole is that of the film (kBallsF), so the height of the Sun over the equator is its own, too; only over which meridian it stands is ours to choose (sun), and the planet of the film is turned to it (TURNS): both pictures show the same side.
for (const id in NEIGHBOURS) { const g = NEIGHBOURS[id], m = 9 + 4 * NAMES.indexOf(id), from = bare(g.at) - SUN, P = place(id, from + .25), S = unit([-P[0], -P[1], -P[2]]), tilt = id === 'mars' ? .44 : .03, y = [Math.sin(tilt) * .8, -Math.sin(tilt) * .6, Math.cos(tilt)], x = unit(add(S, y, -dot(S, y))); g.seat = [x, y, cross(x, y)]; g.size = P[3]; g.sun[0] = Math.asin(dot(S, y)) / RAD;
  const X = unit(cross([.12, .99, .02], y)), Y = cross(y, X); TURNS[id] = { from, by: Math.atan2(dot(S, Y), dot(S, X)) - g.sun[1] * RAD - .10 * from };
  const films = [0, g.long].map(t => { const o = dived(bare(g.at + t) - SUN), cp = Math.cos(o[5]), back = [cp * Math.cos(o[4]), cp * Math.sin(o[4]), Math.sin(o[5])]; return [unit([0, 1, 2].map(i => o[i] + back[i] * o[3] - o[m + i])), [-Math.sin(o[5]) * Math.cos(o[4]), -Math.sin(o[5]) * Math.sin(o[4]), cp]]; });
  // The first and the last place are those the film stands over by itself, so nothing has to turn there.
  films.forEach(([E, U], end) => { const n = inward(g.seat, E), u = inward(g.seat, U), lat = Math.asin(clamp(n[1], -1, 1)) / RAD, l = Math.atan2(-n[2], n[0]), east = [-Math.sin(l), 0, -Math.cos(l)], row = g.way[end ? g.way.length - 1 : 0], by = g.way[end ? g.way.length - 2 : 1], close = (v, to) => v + Math.round((to - v) / 360) * 360; row[1] = lat; row[2] = close(l / RAD + g.sun[1], by[2]); row[5] = close(Math.atan2(dot(u, east), dot(u, cross(n, east))) / RAD, by[5]); }); }
const VISITS = { ...GIANTS, ...NEIGHBOURS };
/// How the two pictures of a visit go over into each other: how much of the film lies over the scene t seconds after its beginning, 1: the film alone. [a, b]: it goes, [c, d] before the end: it comes back.
const seam = g => g.air ? [g.air[0], g.air[0] + 2, g.air[1] + 2.1, g.air[1] + .1] : SEAMS.near;
function veil(id, t) { const g = VISITS[id], [a, b, c, d] = seam(g); return 1 - smooth(a, b, t) + smooth(g.long - c, g.long - d, t); }
/// Before that the film goes on to our day: the dust clears, what falls and the discs are gone, the rock is cold, the stars are as small as they are. env: 0..1 for all of the picture; a planet that has been visited stays as it is today.
function todays(m, s) {
  const o = m.system || m, q = 9 + 4 * BALLS, g0 = 9 + 8 * BALLS, h = g0 + 12; let env = 0; const done = new Map();
  for (const id in VISITS) { const g = VISITS[id], t = s - g.at; if (t <= 0) continue; const k = smooth(0, seam(g)[0] + 1, t); const [, , c, d] = seam(g); env = Math.max(env, k * (1 - smooth(g.long - c - .3, g.long - d + .8, t))); done.set(NAMES.indexOf(id), k); }
  if (!done.size) return; const of = i => 1 - (done.get(i) || 0); for (const [i, k] of done) { o[q + 4 * i + 1] *= 1 - k; if (NAMES[i] === 'venus') o[9 + 4 * i + 3] *= 1 + .0115 * k; } SMALL.forEach((w, i) => { o[q + 4 * (11 + i) + 1] *= of(w[1] + 1); });
  o[6] *= 1 - env; for (const f of [g0, SIZE - 4]) if (o[f + 2] > 0 && o[f + 3] < 3) o[f + 2] *= (1 - env) * of(o[f]);
  if (o[h] < -90 && o[h + 16] > 0) for (let n = 0; n < o[h + 16]; n++) o[h + 20 + 4 * n + 3] *= of(o[h + 19]); if (m.system) { m.sky *= 1 - env; m.stars *= 1 - env; }
}
/// The flight that is on at a second of the film, or null; how much of the picture is led by it: at both ends it goes over into the way of the film. LAST: so long after the visit it still leads.
const LATER = { saturn: 2.2, uranus: 2, neptune: 1.8, mars: 4.6, mercury: 4.4, venus: 4.6 }, passing = s => { for (const id in VISITS) { const g = VISITS[id], t = s - g.at; if (t > 0 && t < g.long + LATER[id]) return { id, body: id, sun: g.sun, t, share: gently(0, 1.9, t) * (1 - gently(g.long - (id === 'neptune' ? 2.6 : -.25), g.long + LATER[id], t)) }; } return null; };
// From one camera to another by the shortest turn: [look, up] each, k: 0..1.
function between(a, b, k) {
  const frame = ([look, up]) => { const z = times(look, -1), x = unit(cross(up, z)); return [x, cross(z, x), z]; }, A = frame(a), B = frame(b), M = [0, 1, 2].map(i => [0, 1, 2].map(j => A[0][i] * B[0][j] + A[1][i] * B[1][j] + A[2][i] * B[2][j]));      // what turns B into A
  const w = Math.acos(clamp((M[0][0] + M[1][1] + M[2][2] - 1) / 2, -1, 1)), n = [M[2][1] - M[1][2], M[0][2] - M[2][0], M[1][0] - M[0][1]], l = Math.hypot(...n); if (l < 1e-6) return { look: b[0], up: b[1] };
  const e = times(n, 1 / l), c = Math.cos(w * (1 - k)), q = Math.sin(w * (1 - k)), turn = v => { const s = cross(e, v), d = dot(e, v) * (1 - c); return v.map((x, i) => x * c + s[i] * q + e[i] * d); }; return { look: turn(times(B[2], -1)), up: turn(B[1]) };
}
/// The camera at a second of the film near a giant: {id, body, sun, t, eye, look, up}, in the axes of the planet. o: what system() says.
function railed(s, o) {
  const p = passing(s); if (!p) return null; const g = VISITS[p.id], m = 9 + 4 * NAMES.indexOf(p.id), M = g.seat, cp = Math.cos(o[5]), back = [cp * Math.cos(o[4]), cp * Math.sin(o[4]), Math.sin(o[5])], E = inward(M, [0, 1, 2].map(i => (o[i] + back[i] * o[3] - o[m + i]) / g.size)), way = GIANTS[p.id] ? course(p.id, p.t) : ridden(p.id, p.t), F = inward(M, times(back, -1)), U = inward(M, [-Math.sin(o[5]) * Math.cos(o[4]), -Math.sin(o[5]) * Math.sin(o[4]), cp]), k = p.share;
  const j = GIANTS[p.id] && p.t < 6 ? smooth(0, 4.2, p.t) : k; if (k >= 1 && j >= 1) return { ...p, ...way }; const r = Math.hypot(...E), q = Math.hypot(...way.eye); return { ...p, eye: times(swing(times(E, 1 / r), times(way.eye, 1 / q), k), Math.exp(mix(Math.log(r), Math.log(q), k))), ...between([F, U], [way.look, way.up], j) };
}
/// Written over what system() says of the camera: the film draws from there, too. The planet keeps its size meanwhile.
function led(o, s) {
  const c = railed(s, o); if (!c) return o; const g = VISITS[c.id], m = 9 + 4 * NAMES.indexOf(c.id), a = SIZE - 24, E = outward(g.seat, c.eye), L = outward(g.seat, c.look), U = outward(g.seat, c.up), d = Math.max(mix(o[3], Math.hypot(...E) * g.size * .5, c.share), 1e-3), up = unit(add(U, L, -dot(U, L)));
  for (let i = 0; i < 3; i++) { o[i] = o[m + i] + E[i] * g.size + L[i] * d; o[a + i] = -L[i]; o[a + 3 + i] = up[i]; } o[3] = d; const w = Math.atan2(-L[1], -L[0]); o[4] = w + Math.round((o[4] - w) / 2 / Math.PI) * 2 * Math.PI; o[5] = Math.asin(clamp(-L[2], -1, 1)); o[a + 6] = -Math.max(c.share, 1e-6); o[m + 3] = mix(o[m + 3], g.size, c.share); return o;
}
/// For the scene of world.js: where its camera stands, while its picture is the one that is seen; null outside of it.
function rail(s) { const p = passing(s); if (!p || !GIANTS[p.id]) return null; const g = GIANTS[p.id]; return p.t < g.air[0] || p.t > g.long - g.air[1] ? null : { ...railed(s, dived(bare(s) - SUN)) }; }
const whole_ = moment, pictured = (s, whole = true) => whole ? led(dived(bare(s + SUNF) - SUN), s + SUNF) : dived(bare(s + SUNF) - SUN, false);
function film(s, whole) { const m = whole_(bare(s), whole); m.s = s; if (m.system) { m.system = pictured(s - SUNF, whole); if (whole !== false) todays(m, s); } return m; }
/// How far the film stands from a planet at a second of the film, in sizes of it.
// From where the film sees the Earth at a second of it, on the map of its day: degrees of the place under the eye, how far it stands from the middle in radii, which way is up in the picture (degrees from north), over which place the Sun stands.
// wide: how much further off an upright screen stands (Cosmos::frame).
function beheld(s, wide = 1) {
  const o = film(s).system, e = 9 + 32, w = turned(plain(bare(s)) - SUN), S = Math.sin(w), K = Math.cos(w), cp = Math.cos(o[5]), sp = Math.sin(o[5]), cy = Math.cos(o[4]), sy = Math.sin(o[4]), C = [o[e], o[e + 1], o[e + 2]], a_ = SIZE - 24, given = o[a_ + 6] > 0;
  const eye = (given ? [...o.slice(a_, a_ + 3)] : [cp * cy, cp * sy, sp]).map((b, i) => o[i] + b * o[3] * wide - C[i]), E = unit(eye), up = given ? [...o.slice(a_ + 3, a_ + 6)] : [-sp * cy, -sp * sy, cp], east = unit(cross(POLE3, E)), north = cross(E, east);
  const place = v => { const a = dot(v, POLE[0]), b = dot(v, POLE[1]), x = K * a + S * b, y = K * b - S * a; return { lat: Math.asin(clamp(dot(v, POLE3), -1, 1)) / RAD, lon: Math.atan2(y, x) / RAD }; };
  return { ...place(E), far: Math.hypot(...eye) / o[e + 3], heading: Math.atan2(dot(up, east), dot(up, north)) / RAD, sun: place(unit(C.map(v => -v))) };
}
function seems(id, s, wide = 1) { const o = dived(bare(s) - SUN), k = 9 + 4 * NAMES.indexOf(id), cp = Math.cos(o[5]), B = [cp * Math.cos(o[4]), cp * Math.sin(o[4]), Math.sin(o[5])]; return Math.hypot(...B.map((b, i) => o[i] + b * o[3] * wide - o[k + i])) / o[k + 3]; }
const put = t => full(shown(SUN + t)) - SUNF;      // seconds after the Sun, on the clock of the film
/// On the way down to the glade the scene leads (SEES.earth: its ride at this second), and the film draws the Earth from the same place.
function seen_(s, whole) {
  const m = film(s, whole), q = SEES.earth; if (!q || !m.system) return m; const o = m.system, e = 9 + 32, a = SIZE - 24, w = plain(bare(s)) - SUN, la = q.lat * RAD, lo = q.lon * RAD, H = q.heading * RAD, T = q.tilt * RAD, on = v => mapped(v, w);
  const n = on([Math.cos(la) * Math.cos(lo), Math.cos(la) * Math.sin(lo), Math.sin(la)]), east = on([-Math.sin(lo), Math.cos(lo), 0]), north = cross(n, east), f = add(times(north, Math.cos(H)), east, Math.sin(H)), back = add(times(n, Math.cos(T)), f, -Math.sin(T)), up = add(times(f, Math.cos(T)), n, Math.sin(T)), D = q.distance / 6.371e6 * o[e + 3];
  for (let i = 0; i < 3; i++) { o[i] = o[e + i] + n[i] * o[e + 3]; o[a + i] = back[i]; o[a + 3 + i] = up[i]; } o[3] = D; const y = Math.atan2(back[1], back[0]); o[4] = y + Math.round((o[4] - y) / 2 / Math.PI) * 2 * Math.PI; o[5] = Math.asin(clamp(back[2], -1, 1)); o[a + 6] = -1; o[a + 18] = 0; return m;
}
// quake: 0..1, how much the camera shakes as the asteroid comes past it, t: seconds before the blow, below 0.
const api = { beheld, quake: t => Math.min(1, quake(t) / .0186), later: t => put(later(t)), told: s => { const b = bare(SUNF + s); return told((b <= DIVE ? b : plain(b)) - SUN); }, WHOLE: WORLDS.map(w => put(w[5])), HIT: put(HIT), STRIKE: put(STRIKE), GATHERED: put(GATHERED), MARS: put(MARS), CLODS: CLODS.map(q => ({ ...q, meets: put(q.meets) })), SWING: put(SWING), space, at: s => at(plain(bare(s))), second: y => full(shown(second(y))), moment: seen_, system: pictured, NOW, SEEN, SCALE, END: full(END + NET), LOGO: full(LOGO + NET), EDGE: full(EDGE + NET), LEAVE: full(LEAVE + NET), SUN: SUNF, BIRTH, PRE, HOME: full(HOME), BOX, FLASH, SIZE, DIVE: full(DIVE), LONG, CLOUD, ground: s => ground(bare(s)), GALAXIES, GLONG: GAPS.galaxies[2], STARS, SLONG: GAPS.stars[2], RING, RLONG, ROUT: 16, URANUS, NEPTUNE, PASS: VISIT, GIANTS, NEIGHBOURS, flown, veil, SEES, later_: LATER, rail, railed: s => railed(s, dived(bare(s) - SUN)), TODAY, seems, put, full, bare, EYES: full(GAPS.eyes[0]), EYED, DROPS, TREADS, TROD, FLARE, BLAST, CATCHES: EYED - (OUT[0] - LETS[1]), falls: s => { const b = bare(s); return b > DIVE && b < DIVE + LONG ? -99 : plain(b) - SUN - STRIKE; }, sighted };
if (typeof module !== 'undefined') module.exports = api; else window.GenesisCosmos = api;
})();
