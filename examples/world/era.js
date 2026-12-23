// The Solar System at any age, t: billions of years after the birth of the Sun. Numbers only, no picture: the scene takes them with view.era().
//
//   const e = GenesisEra.solar(3.1);        // {t, today, size, kelvin, light, lum, mass, dust, hole, rings, bodies: {moon: [size, orbit]}, au: {earth: 1}}
//   GenesisEra.toX(t); GenesisEra.toT(x);   // the scale of the slider, 0..1: birth and death are stretched, and so is the time of animals
//   GenesisEra.other(story, t);             // the star of another system by its own story (atlas/time.js)
//
// Where the numbers are from. The young Sun: tracks of Baraffe et al. 2015 (A&A 577, A42), the row of one solar mass in src/ExoplanetTracks.h.
// The main sequence, the giant, the loss of mass: table 1 of Schroeder & Smith 2008 (MNRAS 386, 155). The white dwarf: a cooling of about 20 000 K
// at 100 million years and 10 000 K at a billion (Li, Mustill & Davies 2021, arXiv:2110.12660), between them a line in logarithms.
// The Moon: places of table D.1 and D.2 of Farhat et al. 2022 (A&A 665, L1); before 3.2 billion years ago a drawn line down to the place it was born at.
(function () {
'use strict';
const NOW = 4.57, END = 14, TIP = 12.17, FLASH = 12.1702, AGB = 12.30, DWARF = 12.3005, RSUN = 1 / 215.032;
const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), lerp = (a, b, k) => a + (b - a) * k, smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
/// rows by their first number; log: 'x' along its logarithm, 'y' the values by theirs
const along = (rows, x, n, log = '') => { let i = 0; while (i < rows.length - 2 && rows[i + 1][0] <= x) i++; const a = rows[i], b = rows[i + 1], f = log.includes('x') ? q => Math.log(Math.max(q, 1e-9)) : q => q, k = clamp((f(x) - f(a[0])) / (f(b[0]) - f(a[0])), 0, 1); return log.includes('y') ? Math.exp(lerp(Math.log(a[n]), Math.log(b[n]), k)) : lerp(a[n], b[n], k); };

// t, luminosity, temperature
const YOUNG = [[.001, 1.93, 4377], [.002, 1.19, 4350], [.00316, .861, 4327], [.005, .637, 4310], [.0079, .5, 4325], [.0126, .443, 4434], [.0158, .457, 4560], [.02, .529, 4788], [.0251, .703, 5147], [.0316, .948, 5601], [.0398, .71, 5578], [.05, .677, 5536]];
const GIANT = 10.0;
// t, luminosity, temperature, mass
const OLD = [[TIP, 2730, 2602, .668], [FLASH, 53.7, 4667, .668], [12.27, 110, 4600, .667], [12.29, 400, 4000, .65], [AGB, 4170, 3467, .544]];
// after the birth of the dwarf: Gyr, temperature
const COOL = [[1e-5, 100000], [.01, 45000], [.1, 20000], [1, 10000], [2, 7300]];
function sun(t) {
  let L, K, M = 1;
  if (t < .05) { L = along(YOUNG, Math.max(t, .001), 1, 'xy'); K = along(YOUNG, Math.max(t, .001), 2, 'x'); }
  else if (t < GIANT) { L = 1 / (1 + .4 * (1 - t / NOW)); if (t < .2) L = lerp(YOUNG[YOUNG.length - 1][1], L, smooth(.05, .2, t)); if (t > NOW) L = Math.exp(Math.log(1.84) * Math.pow((t - NOW) / (GIANT - NOW), 1.12)); K = t < NOW ? lerp(5596, 5772, smooth(.05, NOW, t)) : t < 7.13 ? lerp(5772, 5820, (t - NOW) / (7.13 - NOW)) : lerp(5820, 5751, (t - 7.13) / (GIANT - 7.13)); }
  else if (t <= TIP) {        // the curve of examples/evolution.py between the same two ends
    const x = t / GIANT, soft = .000065, g = q => Math.pow((TIP / GIANT - 1 + soft) / (Math.max(TIP / GIANT - q, 0) + soft), .9), f = Math.log(g(x)) / Math.log(g(TIP / GIANT));
    L = Math.exp(lerp(Math.log(1.84), Math.log(2730), f)); K = 5751 * Math.pow(2602 / 5751, f); M = 1 - .332 * Math.pow(f, 8);
  } else if (t <= AGB) { L = along(OLD, t, 1, 'y'); K = along(OLD, t, 2); M = along(OLD, t, 3); }
  else { M = .544; K = along(COOL, Math.max(t - AGB, 1e-5), 1, 'xy'); const R = .0134; if (t < DWARF) { const k = (t - AGB) / (DWARF - AGB), r = Math.exp(lerp(Math.log(179), Math.log(R), smooth(0, 1, k))), q = Math.exp(lerp(Math.log(3467), Math.log(80000), k)); return { L: r * r * Math.pow(q / 5772, 4), K: q, R: r, M }; } return { L: R * R * Math.pow(K / 5772, 4), K, R, M }; }
  return { L, K, R: Math.sqrt(L) * Math.pow(5772 / K, 2), M };
}

// When each body has gathered. Gas giants must be ready while there is gas (a few million years); the Earth, the Moon and Mars are dated by rocks; the rest is assumed.
const BORN = { jupiter: .003, saturn: .004, uranus: .006, neptune: .007, mercury: .03, venus: .05, earth: .06, mars: .005, moon: .06, vesta: .003, ceres: .005, pluto: .03, charon: .04, 'kuiper-belt': .005 }, HOST = { jupiter: 5.2, saturn: 9.54 };
const AU = { mercury: .387, venus: .723, earth: 1, mars: 1.524, jupiter: 5.203, saturn: 9.537, uranus: 19.19, neptune: 30.07, pluto: 39.5 };
// The Moon: Gyr ago, radii of the Earth.
const MOON = [[0, 60.14], [.268, 58.57], [.62, 58.22], [1.4, 53.27], [2.46, 50.24], [3.2, 46.45], [4.2, 30], [4.45, 12], [4.51, 4.5]];
// Giants cool and shrink: radius against today's at 0.3 and 1 Gyr, tables 2-4 of Fortney, Marley & Barnes 2007 (ApJ 659, 1661), 9.5 au, for one mass of
// Jupiter with a core of 10 Earths, 0.24 with 25 and 28 Earths with 25. Before 0.3 Gyr the same line in log t is drawn on: less than they really were.
const WIDE = { jupiter: [1.105, 1.048], saturn: [1.101, 1.040], uranus: [1.042, 1.021], neptune: [1.042, 1.021] };
const wide = (id, t) => { const w = WIDE[id]; if (!w || t >= NOW) return 1; if (t >= 1) return 1 + (w[1] - 1) * (1 - Math.log(t) / Math.log(4.5)) * (t < 4.5 ? 1 : 0); return w[1] + (w[0] - w[1]) * Math.log(Math.max(t, .003)) / Math.log(.3); };
const STORIES = ['venus', 'earth', 'mars'];
// When the swollen Sun reaches a planet: its orbit widens as the Sun grows lighter, not fast enough for these.
const EATEN = {}; for (const id of ['mercury', 'venus']) { for (let t = GIANT; t <= TIP; t += .0002) { const s = sun(t); if (s.R * RSUN >= AU[id] / s.M) { EATEN[id] = t; break; } } EATEN[id] ??= TIP; } EATEN.earth = TIP + 1e-6;      // Schroeder & Smith: tides drag the Earth in at the very tip
/// ids: rows [id, parent] of the scene; without them only the planets and the Moon are told.
function solar(t, ids = Object.keys(AU).concat('moon').map(id => [id, id === 'moon' ? 'earth' : 'sun'])) {
  const s = sun(t), today = Math.abs(t - NOW) < 1e-6, bodies = {}, au = {}, parent = Object.fromEntries(ids);
  const there = id => { const host = parent[id], b = BORN[id] ?? (host && host !== 'sun' ? BORN[host] ?? .005 : .004); if (id === 'moon') return t >= BORN.moon && t < EATEN.earth ? 1 : 0;
    if (STORIES.includes(id)) return t < (EATEN[id] ?? 1e9) ? 1 : 0;        // their stories show the growth
    if (host && host !== 'sun' && !there(host)) return 0; if (id === 'phobos' && t > NOW + .04) return 0; if (id === 'triton' && t > NOW + 3.6) return 0;        // tides bring them down: Black & Mittal 2015; Chyba et al. 1989
    return t >= (EATEN[id] ?? 1e9) ? 0 : t < b * .4 ? 0 : lerp(.3, 1, smooth(b * .4, b, t)) * wide(id, t); };
  for (const [id, host] of ids) if (id !== 'sun') {
    const far = id === 'moon' ? along(MOON, Math.max(0, NOW - t), 1) / MOON[0][1] : !host || host === 'sun' ? 1 / s.M : 1, size = there(id); if (AU[id]) au[id] = AU[id] / s.M; if (size !== 1 || Math.abs(far - 1) > 1e-9) bodies[id] = [size, far]; }
  const S = window.GenesisStar, w = S && S.linear(s.K), v = w ? (b => w.map((x, i) => x * b[i]))(S.balance(w)) : [1, 1, 1], y = .2126 * v[0] + .7152 * v[1] + .0722 * v[2];
  // Discs live three million years on the average, few reach ten (Mamajek 2009); the hole in the middle opens last.
  return { t, today, ago: NOW - t, size: today ? 1 : s.R, kelvin: today ? 5772 : s.K, light: today ? [1, 1, 1] : v.map(q => q / y), lum: s.L, mass: s.M, dust: (1 - smooth(.002, .009, t)) + .10 * (1 - smooth(.01, .05, t)), hole: lerp(.05, 2.5, smooth(.003, .009, t)),
    rings: t > NOW - .3 && t < NOW + .2, bodies: today ? {} : bodies, au };
}
/// Hours of the Earth's day by the distance of its Moon: what the Moon's orbit has gained the spin has lost (angular momenta of today in 1e34 kg m2/s).
const dayOf = ago => ago > 0 ? 23.934 * .586 / (.586 + 2.878 * (1 - Math.sqrt(along(MOON, ago, 1) / MOON[0][1]))) : 24;
// Heat of their own against what they take from the Sun, today: Li et al. 2018 (Nature Communications 9, 3709) for Jupiter, Pearl & Conrath 1991 for the
// others. It runs out about as age to the power -1.25 (Fortney et al. 2007).
const INNER = { jupiter: 1.13, saturn: .78, uranus: .06, neptune: 1.61 };
/// What the panel of a body says at that age, by sunlight alone: w = {id, kind, parent, meanC, pressurePa, layers, ...} of today. `times`: kelvins against today's.
/// Null: nobody can tell from these numbers, and today's would be a lie. A planet with a story of its own (atlas/time.js) knows better.
function body(w, t) {
  const s = sun(t), flux = s.L * s.M * s.M, own = INNER[w.id] || 0, times = Math.pow((flux + own * Math.pow(Math.max(t, .005) / NOW, -1.25)) / (1 + own), .25), hot = c => c == null ? null : (c + 273.15) * times - 273.15;
  const icy = !!w.parent && !/^(earth|mars)$/.test(w.parent) && w.id !== 'io' || w.kind === 'dwarf' || w.kind === 'comet', giant = !!own, off = Math.abs(times - 1), o = { times, meanC: hot(w.meanC), minC: hot(w.minC), maxC: hot(w.maxC) };
  // Air: a vacuum over dry rock stays one; frosts and lakes give much more gas from a little warmth, and what is lost by then nobody knows.
  if (w.pressurePa != null && !giant && !(w.pressurePa < 1e-3 && !icy) && off > (w.pressurePa > 1e4 ? .1 : .03)) Object.assign(o, { pressurePa: null, gases: [] });
  o.melts = icy && (o.meanC ?? 278 * Math.pow(flux, .25) / Math.sqrt(w.au || AU[w.parent] || 40) - 273.15) > 0; if (o.melts) o.layers = null;
  return o;
}
/// The star of another system: its size, heat and light from the story of the planet.
function other(story, t) {
  const f = story.at(t), d = story.data, S = window.GenesisStar, w = S.linear(f.starK), b = S.balance(w), v = w.map((x, i) => x * b[i]), y = .2126 * v[0] + .7152 * v[1] + .0722 * v[2], today = Math.abs(t - d.nowGyr) < 1e-6;
  return { t, today, size: f.starRad / d.radNow, kelvin: f.starK, light: v.map(q => q / y), lum: f.lum, mass: 1, dust: f.disc, hole: .02, rings: true, bodies: {}, au: {} };
}

const SCALE = [[0, 0], [.01, .06], [.1, .13], [NOW - .56, .33], [NOW, .5], [GIANT, .79], [12, .84], [12.165, .88], [TIP, .905], [AGB, .94], [12.31, .955], [END, 1]];
const toX = t => along(SCALE, t, 1), toT = x => { let i = 0; while (i < SCALE.length - 2 && SCALE[i + 1][1] <= x) i++; const a = SCALE[i], b = SCALE[i + 1]; return clamp(lerp(a[0], b[0], (x - a[1]) / (b[1] - a[1])), 0, END); };
window.GenesisEra = { NOW, END, TIP, GIANT, AGB, sun, solar, other, body, day: dayOf, toX, toT, EATEN, BORN, STORIES, wide, moon: ago => along(MOON, ago, 1) * 6378.137 };
})();
