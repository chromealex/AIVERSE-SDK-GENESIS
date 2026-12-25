// The laws of a system somebody has put together: what a star of this mass is, how large a planet of this mass, and whether the orbits hold.
// Only numbers, no page: the tab (forge.js), the worker (model.js) and tests/forge.mjs use it.
//
//   GenesisOrbits.star(1)            {mass, kelvin, radius, light, kind: 'G2V'}, the Sun's units
//   GenesisOrbits.radius(m, 'rock')  Earth radii of `iron`, `rock`, `water` or `gas` of m Earth masses
//   GenesisOrbits.check(system)      at once, by known rules: [{at: planet, moon, what, ...}]
//   GenesisOrbits.future(system)     the bodies pull each other: call .run(ms) until .done; .events, .years, .frame()
//
// A system: {star: {m}, planets: [{m, r, a, e, f, w, moons: [{r, a, e, rho}]}]}: Earth masses and radii, au; moons in km, rho in kg/m3; f, w in radians.
// tip: degrees from the common plane of the orbits, seed: which way it leans (node).
(root => {
'use strict';
const G = 0.0002959122082855911, EARTH = 3.0034893e-6, AU = 149597870.7, RE = 6371, SUN = 695700, YEAR = 365.25, TAU = 2 * Math.PI;      // au^3 / (Sun day^2)
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), hypot = Math.hypot;

// ---- stars -----------------------------------------------------------------------------------------------------------
// The mean dwarf of each class: mass, K, radius (Pecaut & Mamajek 2013, ApJS 208, 9; table of 2022.04.16). Light is R^2 T^4.
const DWARFS = [['M9V', .079, 2380, .102], ['M8V', .085, 2570, .114], ['M7V', .09, 2680, .12], ['M6V', .102, 2810, .137], ['M5.5V', .123, 2930, .156], ['M5V', .162, 3060, .196], ['M4V', .23, 3210, .274], ['M3V', .37, 3430, .361], ['M2V', .44, 3560, .446],
  ['M1V', .5, 3660, .501], ['M0V', .57, 3850, .588], ['K7V', .64, 4100, .63], ['K5V', .7, 4440, .701], ['K2V', .82, 5100, .783], ['K0V', .88, 5270, .813], ['G8V', .94, 5480, .914], ['G5V', .98, 5660, .977], ['G2V', 1, 5772, 1],
  ['G0V', 1.06, 5930, 1.1], ['F8V', 1.18, 6180, 1.221], ['F5V', 1.33, 6550, 1.473], ['F2V', 1.46, 6820, 1.622], ['F0V', 1.61, 7220, 1.728], ['A7V', 1.77, 7760, 1.75], ['A5V', 1.88, 8100, 1.785], ['A2V', 1.98, 8800, 2.117], ['A0V', 2.18, 9700, 2.193],
  ['B8V', 3.38, 12300, 2.86], ['B5V', 4.7, 15700, 3.36], ['B2V', 7.3, 20600, 4.06], ['B0V', 18.7, 31400, 7.16], ['O8V', 23.6, 35100, 8.47], ['O5V', 43, 41400, 11.45], ['O3V', 59, 44900, 13.43]];      // G2V is the Sun itself
const LIGHTEST = DWARFS[0][1], HEAVIEST = DWARFS[DWARFS.length - 1][1];
function star(q) {
  const s = typeof q === 'number' ? { m: q } : q, m = clamp(s.m || 1, LIGHTEST, HEAVIEST); let i = 0; while (i < DWARFS.length - 2 && DWARFS[i + 1][1] < m) i++;
  const a = DWARFS[i], b = DWARFS[i + 1], t = Math.log(m / a[1]) / Math.log(b[1] / a[1]), mix = k => a[k] * (b[k] / a[k]) ** t;
  // A star brightens while it burns its hydrogen: 1 / (1 + .4 (1 - t)), t against the Sun's place in its life (Gough 1981, Solar Physics 74, 21). Its size carries that here.
  const lives = Math.min(2e4, 10 * m ** -2.5), grows = s.age ? 1 / (1 + .4 * (1 - Math.min(s.age / lives, 1) / .457)) : 1;
  const kelvin = s.k || mix(2), radius = (s.r || mix(3)) * Math.sqrt(grows), near = DWARFS.reduce((p, d) => Math.abs(Math.log(d[2] / kelvin)) < Math.abs(Math.log(p[2] / kelvin)) ? d : p);
  return { mass: m, kelvin, radius, light: radius ** 2 * (kelvin / 5772) ** 4, kind: near[0], lives };      // Gyr on the main sequence, as src/Exoplanet.h
}

// ---- planets ---------------------------------------------------------------------------------------------------------
// Solid ones: Zeng, Sasselov & Jacobsen 2016 (ApJ 819, 127) and the curves of Zeng et al. 2019 for water; gas: Chen & Kipping 2017 (ApJ 834, 17).
const SOLID = { iron: .77, rock: 1, water: 1.41 };
const gas = m => m < 130 ? Math.max(.808 * m ** .589, 1.6 * m ** .27) : 17.74 * m ** -.044;
const radius = (m, of = 'rock') => of === 'gas' ? gas(m) : SOLID[of] * m ** (1 / 3.7);
const limits = m => [radius(m, 'iron'), Math.min(22, Math.max(gas(m) * 1.6, radius(m, 'water') * 1.1))];
function made(m, r) { const k = r / m ** (1 / 3.7); return m > 130 || k > 1.55 ? 'gas' : k > 1.2 ? 'water' : k < .88 ? 'iron' : 'rock'; }
const period = (a, m) => TAU * Math.sqrt(a ** 3 / (G * m));                       // days
const MOON = 3000, density = p => 5514 * p.m / p.r ** 3;                          // kg/m3 of a moon of rock and some ice, between Io and Europa
const moonMass = (r, rho) => 4 / 3 * Math.PI * (r * 1e3) ** 3 * (rho || MOON) / 5.9722e24;         // Earth masses
/// The shortest day, hours: turning faster a body throws its own equator off, whatever its size.
const breakup = p => Math.sqrt(3 * Math.PI / (6.674e-11 * density(p))) / 3600;
/// How long the star needs to stop the turning of a planet, 10^9 years: the formula and the numbers of src/Exoplanet.h (Gladman et al. 1996, Icarus 122, 166).
const locking = (p, m) => 2 * Math.PI / 43200 * (p.a * AU * 1e3) ** 6 * .33 * p.m * 5.972e24 * 100 / (3 * 6.674e-11 * (m * 1.989e30) ** 2 * .3 * (p.r * 6.371e6) ** 3) / 3.15576e16;
/// Where the orbit of a leaning planet crosses the common plane, radians: the scene and the pulls take the same.
const node = p => hash((p.seed || 1) % 9973, 9) * TAU;
/// Nearer than this a planet pulls a moon apart: Roche's limit of a body that flows, km.
const roche = (p, rho) => 2.44 * p.r * RE * Math.cbrt(density(p) / (rho || MOON));
const hill = (p, m) => p.a * (1 - (p.e || 0)) * Math.cbrt(p.m * EARTH / (3 * m));  // au
/// Farther than this the star takes a moon away, km: .49 of the sphere of Hill (Domingos, Winter & Yokoyama 2006, MNRAS 373, 1227).
const leash = (p, m) => .4895 * hill(p, m) * AU;
/// Nearer than this the star itself pulls a planet apart, au.
const torn = (p, s) => 2.44 * s.radius * SUN / AU * Math.cbrt(1410 * s.mass / s.radius ** 3 / density(p));

// ---- rules that answer at once -------------------------------------------------------------------------------------
// Two planets stay apart for ever when more than 2 sqrt(3) mutual radii of Hill lie between them (Gladman 1993, Icarus 106, 247); three and more
// need about ten for a life of billions of years (Chambers et al. 1996, Icarus 119, 261; Pu & Wu 2015, ApJ 807, 44).
function gaps(q) {
  const s = star(q.star), l = q.planets.map((p, i) => ({ p, i })).sort((x, y) => x.p.a - y.p.a), out = [];
  for (let k = 0; k + 1 < l.length; k++) {
    const { p, i } = l[k], { p: o, i: j } = l[k + 1], h = Math.cbrt((p.m + o.m) * EARTH / (3 * s.mass)) * (p.a + o.a) / 2, room = o.a * (1 - (o.e || 0)) - p.a * (1 + (p.e || 0));
    out.push({ at: i, with: j, hills: room / h, state: room <= 0 ? 'cross' : room / h < 3.46 ? 'close' : l.length > 2 && room / h < 10 ? 'doubt' : 'far' });
  }
  return out;
}
function check(q) {
  const s = star(q.star), out = [];
  q.planets.forEach((p, i) => {
    if (p.a * (1 - (p.e || 0)) < Math.max(torn(p, s), s.radius * SUN / AU)) out.push({ at: i, what: 'burnt' });
    const far = leash(p, s.mass);
    const l = (p.moons || []).map((m, k) => ({ m, k })).sort((x, y) => x.m.a - y.m.a);
    l.forEach(({ m, k }, n) => {
      const near = roche(p, m.rho), e = m.e || 0;      // the nearest and the farthest point of its orbit decide
      if (m.a * (1 - e) < near) out.push({ at: i, moon: k, what: 'ring', near });
      else if (m.a * (1 + e) > far) out.push({ at: i, moon: k, what: 'lost', far });
      else { const o = l[n + 1]; if (o) { const h = Math.cbrt((moonMass(m.r, m.rho) + moonMass(o.m.r, o.m.rho)) / (3 * p.m)) * (m.a + o.m.a) / 2; if ((o.m.a * (1 - (o.m.e || 0)) - m.a * (1 + e)) / h < 3.46) out.push({ at: i, moon: k, with: o.k, what: 'moons' }); } }
    });
  });
  for (const g of gaps(q)) if (g.state !== 'far') out.push({ at: g.at, with: g.with, what: g.state, hills: g.hills });
  return out;
}

// ---- the bodies pull each other --------------------------------------------------------------------------------------
// While they keep apart: a map that follows each ellipse exactly and adds the pulls between them in kicks (Wisdom & Holman 1991 in the
// coordinates of Duncan, Levison & Lee 1998). In a meeting: Dormand & Prince 5(4) with steps as small as it takes.
const A = [[], [1 / 5], [3 / 40, 9 / 40], [44 / 45, -56 / 15, 32 / 9], [19372 / 6561, -25360 / 2187, 64448 / 6561, -212 / 729], [9017 / 3168, -355 / 33, 46732 / 5247, 49 / 176, -5103 / 18656], [35 / 384, 0, 500 / 1113, 125 / 192, -2187 / 6784, 11 / 84]];
const ERR = [71 / 57600, 0, -71 / 16695, 71 / 1920, -17253 / 339200, 22 / 525, -1 / 40];
const nodeOf = node;
function hash(i, k) { const x = Math.sin(i * 127.1 + k * 311.7 + 74.7) * 43758.5453; return x - Math.floor(x); }

function future(q, { orbits = 1e5, frames = 0 } = {}) {
  const s = star(q.star), M = s.mass, bodies = q.planets.map((p, i) => {
    const a = p.a, e = p.e || 0, f = p.f ?? hash(i, 1) * TAU, w = p.w ?? hash(i, 2) * TAU, tilt = p.tip != null ? p.tip * Math.PI / 180 : p.i ?? (.2 + 1.2 * hash(i, 3)) * Math.PI / 180, node = p.tip != null ? nodeOf(p) : hash(i, 4) * TAU, mu = G * (M + p.m * EARTH);      // nobody builds orbits in one plane to the arc second: up to 1.4 degrees
    let E = f; for (let k = 0; k < 30; k++) E -= (E - e * Math.sin(E) - f) / (1 - e * Math.cos(E));
    const n = Math.sqrt(mu / a ** 3), r = 1 - e * Math.cos(E), x = a * (Math.cos(E) - e), y = a * Math.sqrt(1 - e * e) * Math.sin(E), u = -a * n * Math.sin(E) / r, v = a * n * Math.sqrt(1 - e * e) * Math.cos(E) / r;
    const o = w - node, c = Math.cos(o), z = Math.sin(o), C = Math.cos(node), S = Math.sin(node), I = Math.cos(tilt), J = Math.sin(tilt), turn = (x, y) => { const X = x * c - y * z, Y = x * z + y * c; return [X * C - Y * I * S, X * S + Y * I * C, Y * J]; };
    return { id: i, ids: [i], m: p.m * EARTH, r: p.r * RE / AU, x: turn(x, y), v: turn(u, v) };
  });
  const it = { t: 0, years: 0, done: !bodies.length, events: [], bodies, goal: 0, meetings: 0, run, frame, fate: 'holds' };
  if (!bodies.length) return it;
  const far = 60 * Math.max(...bodies.map(b => hypot(...b.x))), least = Math.max(s.radius * SUN / AU, 1e-5), first = Math.min(...q.planets.map(p => period(p.a, M)));
  it.goal = first * orbits; const event = (what, b, o) => it.events.push({ t: it.t / YEAR, what, at: b.id, with: o ? o.id : undefined });
  let calm = false, dt = 0, h = 0, vs = null;      // vs: velocities from the middle of mass, for the map

  const elements = b => { const mu = G * (M + b.m), r = hypot(...b.x), v2 = b.v[0] ** 2 + b.v[1] ** 2 + b.v[2] ** 2, a = 1 / (2 / r - v2 / mu), rv = b.x[0] * b.v[0] + b.x[1] * b.v[1] + b.x[2] * b.v[2];
    const k = b.x.map((x, i) => ((v2 - mu / r) * x - rv * b.v[i]) / mu), e = hypot(...k); return { a, e, k, r, rv, mu }; };
  function rest() {      // may the map go on: everybody bound, nobody close to anybody
    for (const b of bodies) { const { a, e } = elements(b); if (!(a > 0) || e > .9 || a * (1 - e) < 4 * least) return false; b.h = Math.cbrt(b.m / (3 * M)) * a; }
    for (let i = 0; i < bodies.length; i++) for (let j = 0; j < i; j++) { const p = bodies[i], o = bodies[j]; if (hypot(p.x[0] - o.x[0], p.x[1] - o.x[1], p.x[2] - o.x[2]) < 4 * (p.h + o.h)) return false; }
    return true;
  }
  function settle() {
    calm = rest(); if (!calm) { h = h || first / 400; return; }
    dt = Infinity; for (const b of bodies) { const { a, e } = elements(b); dt = Math.min(dt, period(a, M) * (1 - e) ** 1.5 / 18); }
    const all = M + bodies.reduce((n, b) => n + b.m, 0), c = [0, 1, 2].map(k => bodies.reduce((n, b) => n + b.m * b.v[k], 0) / all); vs = bodies.map(b => b.v.map((v, k) => v - c[k]));
  }
  const helio = () => { const p = [0, 1, 2].map(k => bodies.reduce((n, b, i) => n + b.m * vs[i][k], 0) / M); bodies.forEach((b, i) => { for (let k = 0; k < 3; k++) b.v[k] = vs[i][k] + p[k]; }); };      // the star's own velocity is -p
  function kick(d) {
    let near = false; const n = bodies.length;
    for (let i = 1; i < n; i++) for (let j = 0; j < i; j++) {
      const p = bodies[i], o = bodies[j], x = o.x[0] - p.x[0], y = o.x[1] - p.x[1], z = o.x[2] - p.x[2], r2 = x * x + y * y + z * z, g = G * d / (r2 * Math.sqrt(r2)), l = 3 * (p.h + o.h); if (r2 < l * l) near = true;
      const u = vs[i], w = vs[j]; u[0] += g * o.m * x; u[1] += g * o.m * y; u[2] += g * o.m * z; w[0] -= g * p.m * x; w[1] -= g * p.m * y; w[2] -= g * p.m * z;
    }
    return near;
  }
  function slide(d) { let x = 0, y = 0, z = 0; for (let i = 0; i < bodies.length; i++) { const m = bodies[i].m * d / M, v = vs[i]; x += m * v[0]; y += m * v[1]; z += m * v[2]; } for (const b of bodies) { b.x[0] += x; b.x[1] += y; b.x[2] += z; } }
  function drift(b, v, d) {      // along the ellipse
    const mu = G * M, X = b.x, r = Math.sqrt(X[0] * X[0] + X[1] * X[1] + X[2] * X[2]), v2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2], a = 1 / (2 / r - v2 / mu); if (!(a > 0)) return false;
    const n = Math.sqrt(mu / (a * a * a)), ec = 1 - r / a, es = (X[0] * v[0] + X[1] * v[1] + X[2] * v[2]) / (n * a * a), m = n * d; let D = m + es * (Math.cos(m) - 1) + ec * Math.sin(m), c = 1, q = 0, f = 1;
    for (let k = 0; k < 12; k++) { c = Math.cos(D); q = Math.sin(D); f = 1 - ec * c + es * q; const g = (D - ec * q + es * (1 - c) - m) / f; D -= g; if (Math.abs(g) < 1e-13) break; }
    c = Math.cos(D); q = Math.sin(D); f = 1 - ec * c + es * q; const F = 1 + a / r * (c - 1), H = d + (q - D) / n, fd = -a / (r * f) * n * q, gd = 1 + (c - 1) / f;
    for (let k = 0; k < 3; k++) { const x = X[k], u = v[k]; X[k] = F * x + H * u; v[k] = fd * x + gd * u; }
    return true;
  }
  // The exact way, about the star: heliocentric, with the pull the star itself feels.
  function pull(y, out) {
    const n = bodies.length; let ax = 0, ay = 0, az = 0;
    for (let i = 0; i < n; i++) { const k = 6 * i, x = y[k], Y = y[k + 1], z = y[k + 2], r2 = x * x + Y * Y + z * z, g = G / (r2 * Math.sqrt(r2)); out[k] = y[k + 3]; out[k + 1] = y[k + 4]; out[k + 2] = y[k + 5]; out[k + 3] = -g * M * x; out[k + 4] = -g * M * Y; out[k + 5] = -g * M * z; ax += g * bodies[i].m * x; ay += g * bodies[i].m * Y; az += g * bodies[i].m * z; }
    for (let i = 0; i < n; i++) { const k = 6 * i; out[k + 3] -= ax; out[k + 4] -= ay; out[k + 5] -= az;
      for (let j = 0; j < i; j++) { const l = 6 * j, x = y[l] - y[k], Y = y[l + 1] - y[k + 1], z = y[l + 2] - y[k + 2], r2 = x * x + Y * Y + z * z, g = G / (r2 * Math.sqrt(r2)), p = g * bodies[j].m, o = g * bodies[i].m; out[k + 3] += p * x; out[k + 4] += p * Y; out[k + 5] += p * z; out[l + 3] -= o * x; out[l + 4] -= o * Y; out[l + 5] -= o * z; } }
  }
  function exact() {
    const n = 6 * bodies.length, y = new Float64Array(n), K = Array.from({ length: 7 }, () => new Float64Array(n)), u = new Float64Array(n); bodies.forEach((b, i) => { for (let k = 0; k < 3; k++) { y[6 * i + k] = b.x[k]; y[6 * i + 3 + k] = b.v[k]; } }); pull(y, K[0]);
    for (let tries = 0; tries < 40; tries++) {
      for (let s = 1; s < 7; s++) { for (let k = 0; k < n; k++) { let v = 0; for (let j = 0; j < s; j++) v += A[s][j] * K[j][k]; u[k] = y[k] + h * v; } pull(u, K[s]); }
      let e = 0; for (let i = 0; i < bodies.length; i++) { const r = hypot(y[6 * i], y[6 * i + 1], y[6 * i + 2]), v = hypot(y[6 * i + 3], y[6 * i + 4], y[6 * i + 5]); for (let k = 0; k < 6; k++) { let d = 0; for (let j = 0; j < 7; j++) d += ERR[j] * K[j][6 * i + k]; e = Math.max(e, Math.abs(h * d) / ((k < 3 ? r : v) * 1e-9)); } }
      const step = h; h *= clamp(.9 * (e || 1e-9) ** -.2, .15, 4); if (e > 1) continue;
      // Who touched whom on the way: the straight line between two ends of a step is close enough
      it.t += step; const hit = []; for (let i = 0; i < bodies.length; i++) { const b = bodies[i], from = b.x; b.was = from; b.x = [u[6 * i], u[6 * i + 1], u[6 * i + 2]]; b.v = [u[6 * i + 3], u[6 * i + 4], u[6 * i + 5]]; }
      const least2 = (p, o) => { let a = 0, b = 0, c = 0; for (let k = 0; k < 3; k++) { const d = p.was[k] - (o ? o.was[k] : 0), g = p.x[k] - (o ? o.x[k] : 0) - d; a += d * d; b += d * g; c += g * g; } const t = c ? clamp(-b / c, 0, 1) : 0; return a + 2 * b * t + c * t * t; };
      for (const b of bodies) { if (least2(b) < least * least) hit.push([b]); else { const l = elements(b); if (l.r > far && !(l.a > 0 && l.a * (1 + l.e) < far)) hit.push([b, null]); } }
      for (let i = 0; i < bodies.length; i++) for (let j = 0; j < i; j++) if (least2(bodies[i], bodies[j]) < (bodies[i].r + bodies[j].r) ** 2) hit.push([bodies[i], bodies[j]]);
      for (const [b, o] of hit) {
        if (!bodies.includes(b) || o && !bodies.includes(o)) continue;
        if (o === undefined) { event('star', b); bodies.splice(bodies.indexOf(b), 1); } else if (o === null) { event('out', b); bodies.splice(bodies.indexOf(b), 1); }
        else { const [p, l] = b.m >= o.m ? [b, o] : [o, b], m = p.m + l.m; event('merge', p, l); for (let k = 0; k < 3; k++) { p.x[k] = (p.x[k] * p.m + l.x[k] * l.m) / m; p.v[k] = (p.v[k] * p.m + l.v[k] * l.m) / m; } p.r = Math.cbrt(p.r ** 3 + l.r ** 3); p.m = m; p.ids.push(...l.ids); bodies.splice(bodies.indexOf(l), 1); }
      }
      return;
    }
  }
  settle(); let n = 0, wild = 0;
  /// Goes on for so many milliseconds. A meeting is counted once, when the map gives way.
  function run(ms = 30, until = it.goal) {
    const end = performance.now() + ms, last = Math.min(until, it.goal);
    while (it.t < last && bodies.length) {
      if (calm) {
        let near = false; const d = dt / 2; near = kick(d); slide(d); for (let i = 0; i < bodies.length; i++) if (!drift(bodies[i], vs[i], dt)) near = true; slide(d); near = kick(d) || near; it.t += dt;
        if (near) { helio(); calm = false; h = dt / 50; it.meetings++; if (it.meetings === 1) { let m = [0, 1, Infinity]; for (let i = 1; i < bodies.length; i++) for (let j = 0; j < i; j++) { const l = hypot(...bodies[i].x.map((x, k) => x - bodies[j].x[k])); if (l < m[2]) m = [i, j, l]; } if (m[2] < Infinity) event('meet', bodies[m[0]], bodies[m[1]]); } }
      } else { exact(); if (++wild % 40 === 0) settle(); }
      if (!(++n & 63) && performance.now() > end) break;
    }
    if (calm) helio(); it.years = it.t / YEAR; it.done = it.t >= it.goal || !bodies.length || bodies.length === 1 && it.events.length > 0;
    it.fate = it.events.some(e => e.what !== 'meet') ? 'breaks' : it.meetings ? 'shaken' : 'holds'; return it;
  }
  /// Where the orbits are now: [{ids, m, a, e, x}], a < 0 for one that flies away
  function frame() { return bodies.map(b => { const { a, e, k } = elements(b); return { ids: b.ids, m: b.m / EARTH, a, e, k, x: [...b.x], v: [...b.v] }; }); }
  it.energy = () => { if (calm) helio(); const all = M + bodies.reduce((n, b) => n + b.m, 0), c = [0, 1, 2].map(k => bodies.reduce((n, b) => n + b.m * b.v[k], 0) / all); let E = .5 * M * (c[0] ** 2 + c[1] ** 2 + c[2] ** 2); bodies.forEach((b, i) => { E += .5 * b.m * ((b.v[0] - c[0]) ** 2 + (b.v[1] - c[1]) ** 2 + (b.v[2] - c[2]) ** 2) - G * M * b.m / hypot(...b.x); for (let j = 0; j < i; j++) E -= G * b.m * bodies[j].m / hypot(...b.x.map((x, k) => x - bodies[j].x[k])); }); return E; };
  return it;
}
const out = { AU, RE, SUN, EARTH, G, DWARFS, LIGHTEST, HEAVIEST, star, radius, limits, made, density, period, roche, hill, leash, torn, moonMass, breakup, locking, node, MOON, gaps, check, future };
root.GenesisOrbits = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
