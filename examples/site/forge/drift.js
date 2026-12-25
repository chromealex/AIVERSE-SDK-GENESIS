// Moving plates of a made planet, for the slider of ages (docs/own-system.md): examples/drift.py has the measured ones of the Earth, here all is assumed.
// Nobody can work out where the continents of another planet were. The crust of today is cut into plates, they wander at a centimetre or two a year, gather and
// part again; the farther from today, the less is left of today's relief. The young planet has little crust: it grows from the hearts of the plates.
//
//   const d = GenesisDrift.make({z, w, h, seed, radiusKm, now, from, to})      z: today's heights over the sea, m; from, to: Gyr after birth, while the plates move
//   d === null                       no continents to move
//   d.n, d.id {w, h, at}             the plates and which of them every place of today belongs to, 255: none
//   d.ages, d.turns                  turns of the plates by age, x, y, z, w each
//   d.world(t)                       {high: heights of the world of then, there: heights in the places of today, at: where a place of today was then}
//   GenesisDrift.cell(world, maps)   the map of an age as examples/world/age.js reads it
'use strict';
const GenesisDrift = (() => {
const W = 512, H = 256, N = W * H, CUT = -2600, BED = -4300, STEP = .05, EARTH = 6371;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), lerp = (a, b, k) => a + (b - a) * k, smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const random = seed => { let s = seed >>> 0 || 1; return () => { s = s + 0x6D2B79F5 >>> 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; };
const code = m => clamp(Math.round(128 + 127.5 * Math.sign(m) * Math.sqrt(Math.abs(m) / 7000)), 1, 255);      // code() of Epoch.h

// ---- the ball: directions as x, y, z in the axes of the viewer ------------------------------------------------------------------------
const spheres = new Map();
function sphere(w, h) {
  const key = w + ',' + h; if (spheres.has(key)) return spheres.get(key); const v = new Float32Array(w * h * 3), area = new Float32Array(h);
  for (let y = 0, i = 0; y < h; y++) { const la = Math.PI * (.5 - (y + .5) / h), c = Math.cos(la), s = Math.sin(la); area[y] = c; for (let x = 0; x < w; x++, i += 3) { const lo = ((x + .5) / w - .5) * 2 * Math.PI; v[i] = c * Math.cos(lo); v[i + 1] = s; v[i + 2] = -c * Math.sin(lo); } }
  const s = { v, area }; spheres.set(key, s); return s;
}
const place = (x, y, z, w, h) => Math.min(h - 1, Math.floor(Math.acos(clamp(y, -1, 1)) / Math.PI * h)) * w + Math.min(w - 1, Math.floor((Math.atan2(-z, x) / (2 * Math.PI) + .5) * w));
function spin(q, p, x, y, z, back) { const o = p * 4, k = back ? -1 : 1, a = q[o] * k, b = q[o + 1] * k, c = q[o + 2] * k, w = q[o + 3], tx = b * z - c * y + w * x, ty = c * x - a * z + w * y, tz = a * y - b * x + w * z; return [x + 2 * (b * tz - c * ty), y + 2 * (c * tx - a * tz), z + 2 * (a * ty - b * tx)]; }
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], unit = a => { const l = Math.hypot(...a) || 1; return a.map(x => x / l); };

/// Smooth waves in random directions, 0..1 about .5.
function noise(rnd, size) {
  const rows = []; let total = 0; for (let o = 0; o < 4; o++) for (let i = 0; i < 5; i++) { const d = unit([rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1]), k = size * 1.9 ** o, a = .6 ** o; rows.push([d[0] * k, d[1] * k, d[2] * k, rnd() * 2 * Math.PI, a]); total += a; }
  return (x, y, z) => { let s = 0; for (const r of rows) s += r[4] * Math.sin(x * r[0] + y * r[1] + z * r[2] + r[3]); return clamp(.5 + s / total * 1.5, 0, 1); };
}
const field = (f, w = W, h = H) => { const { v } = sphere(w, h), o = new Float32Array(w * h); for (let i = 0, j = 0; i < o.length; i++, j += 3) o[i] = f(v[j], v[j + 1], v[j + 2]); return o; };
/// For every place the nearest one where `on` holds, -1: there is none. Each place asks its neighbours whom they know, there and back over the map.
function nearest(on, w, h) {
  const { v } = sphere(w, h), who = new Int32Array(w * h).fill(-1), best = new Float32Array(w * h).fill(-2); for (let i = 0; i < who.length; i++) if (on[i]) { who[i] = i; best[i] = 1; }
  const ask = (i, n) => { const s = who[n]; if (s < 0 || s === who[i]) return; const d = v[i * 3] * v[s * 3] + v[i * 3 + 1] * v[s * 3 + 1] + v[i * 3 + 2] * v[s * 3 + 2]; if (d > best[i]) { best[i] = d; who[i] = s; } };
  for (let turn = 0; turn < 2; turn++) for (const way of [1, -1]) for (let r = 0; r < h; r++) {
    const y = way > 0 ? r : h - 1 - r, row = y * w, up = y - way;
    for (const side of [1, -1]) for (let k = 0; k < w + 8; k++) { const x = side > 0 ? k % w : (w * 2 - 1 - k) % w, i = row + x; ask(i, row + (x - side + w) % w); if (up >= 0 && up < h) { const u = up * w; ask(i, u + x); ask(i, u + (x + 1) % w); ask(i, u + (x + w - 1) % w); } }
  }
  return { who, km: i => Math.acos(clamp(best[i], -1, 1)) * EARTH };
}
const blur = (a, w, h, c, step, r) => { const o = new Float32Array(w * h); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let s = 0, n = 0; for (let j = -r; j <= r; j++) { const yy = clamp(y + j, 0, h - 1) * w; for (let i = -r; i <= r; i++) { s += a[(yy + (x + i + w) % w) * step + c]; n++; } } o[y * w + x] = s / n; } return o; };

/// The share of today's crust that stood at an age: little of it in the first billion years, nearly all by three (Dhuime et al. 2012, for the Earth).
const crust = t => 1 - Math.exp(-((Math.max(t, 0) / 1.6) ** 1.3));

function make({ z, w, h, seed = 1, radiusKm = EARTH, now, from, to }) {
  const rnd = random(seed * 7919 + 17), { v, area } = sphere(W, H), k = w / W, today = new Float32Array(N);
  for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) { let s = 0; for (let b = 0; b < k; b++) for (let a = 0; a < k; a++) s += z[(y * k + b) * w + x * k + a]; today[i] = s / (k * k); }
  let firm = 0, all = 0; for (let i = 0; i < N; i++) { const a = area[i / W | 0]; all += a; if (today[i] > CUT) firm += a; } const share = firm / all; if (share < .01 || share > .96) return null;

  // ---- plates: pieces of the crust round hearts that keep apart, with crooked seams ----
  const n = Math.round(clamp(4 + share * 20, 5, 15)), hearts = [], land = []; for (let i = 0; i < N; i += 7) if (today[i] > CUT && rnd() < area[i / W | 0]) land.push(i);
  if (land.length < n) return null;
  while (hearts.length < n) { let best = null, far = -1; for (let j = 0; j < 14; j++) { const i = land[Math.floor(rnd() * land.length)] * 3, p = [v[i], v[i + 1], v[i + 2]], d = Math.min(2, ...hearts.map(q => 1 - dot(p, q))) * (.6 + .4 * rnd()); if (d > far) { far = d; best = p; } } hearts.push(best); }
  const bend = [0, 1, 2].map(() => noise(rnd, 3.5)), whose = (x, y, z) => { const a = x + .55 * (bend[0](x, y, z) - .5), b = y + .55 * (bend[1](x, y, z) - .5), c = z + .55 * (bend[2](x, y, z) - .5); let p = 0, d = 9; for (let i = 0; i < n; i++) { const q = hearts[i], e = (a - q[0]) ** 2 + (b - q[1]) ** 2 + (c - q[2]) ** 2; if (e < d) { d = e; p = i; } } return p; };
  // A plate carries the strip of sea round its crust with it: 260 km on the Earth, by the angle on another planet.
  const IW = 1024, IH = 512, big = sphere(IW, IH).v, solid = new Uint8Array(IW * IH), id = new Uint8Array(IW * IH).fill(255), at2 = (x, y) => z[Math.min(h - 1, Math.floor((y + .5) * h / IH)) * w + Math.min(w - 1, Math.floor((x + .5) * w / IW))];
  for (let y = 0, i = 0; y < IH; y++) for (let x = 0; x < IW; x++, i++) if (at2(x, y) > CUT) { solid[i] = 1; id[i] = whose(big[i * 3], big[i * 3 + 1], big[i * 3 + 2]); }
  { const near = nearest(solid, IW, IH); for (let i = 0; i < id.length; i++) if (!solid[i] && near.km(i) < 260) id[i] = id[near.who[i]]; }
  const own = new Uint8Array(N); for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) own[i] = id[y * 2 * IW + x * 2];
  const held = own.map(p => p < 255 ? 1 : 0), beside = nearest(held, W, H), near = new Uint8Array(N), out = new Uint8Array(N); for (let i = 0; i < N; i++) { near[i] = own[Math.max(0, beside.who[i])]; out[i] = beside.km(i) > 420 ? 1 : 0; }      // colours do not bleed in from nowhere
  const middle = Array.from({ length: n }, () => [0, 0, 0]), size = new Float64Array(n); for (let i = 0; i < N; i++) if (own[i] < 255 && today[i] > CUT) { const a = area[i / W | 0], m = middle[own[i]]; for (let c = 0; c < 3; c++) m[c] += v[i * 3 + c] * a; size[own[i]] += a / all; }
  for (let p = 0; p < n; p++) middle[p] = unit(middle[p]); const wide = [...size].map(s => Math.acos(clamp(1 - 2 * s, -1, 1))), reach = new Float32Array(n).fill(1); for (let i = 0; i < N; i++) if (own[i] < 255) { const m = middle[own[i]]; reach[own[i]] = Math.min(reach[own[i]], v[i * 3] * m[0] + v[i * 3 + 1] * m[1] + v[i * 3 + 2] * m[2]); }

  // ---- the way of the plates, from today back and on: they wander, gather and part about once in a billion years, and make room for each other ----
  const waves = Array.from({ length: n }, () => [0, 1, 2, 3].map(() => [0, 1].map(() => [2 * Math.PI / (1.1 + 1.6 * rnd()), rnd() * 7, .5 + rnd()]))), wander = (p, c, t) => { let s = 0; for (const [f, o, a] of waves[p][c]) s += a * Math.sin(f * t + o); return s; }, beat = 1.0 + .5 * rnd(), first = rnd() * 7;
  function walk(way, end) {
    const rows = [], dt = STEP / 5; let q = new Float64Array(n * 4); for (let p = 0; p < n; p++) q[p * 4 + 3] = 1; let t = now, next = now + way * STEP;
    while (way * (end - t) > 1e-9) {
      const step = Math.min(dt, way * (end - t)), c = middle.map((m, p) => spin(q, p, ...m)), all = unit(c.reduce((s, m, p) => s.map((x, i) => x + m[i] * wide[p]), [0, 0, 0])), tide = Math.sin(2 * Math.PI * (t - now) * way / beat + first), l = q.slice();
      for (let p = 0; p < n; p++) {
        const push = [0, 1, 2].map(i => wander(p, i, t) * .55 + all[i] * tide * 1.1); let press = 1;
        for (let o = 0; o < n; o++) if (o !== p) { const e = Math.acos(clamp(dot(c[p], c[o]), -1, 1)), room = .92 * (wide[p] + wide[o]), over = clamp(1 - e / room, 0, 1); if (over > 0) { press += 2 * over; const g = unit(c[p].map((x, i) => x - c[o][i])); for (let i = 0; i < 3; i++) push[i] += g[i] * over * 9 * Math.min(1, Math.sqrt(size[o] / size[p])); } }
        const turn = cross(c[p], push), roll = .22 * wander(p, 3, t); let w = turn.map((x, i) => x + c[p][i] * roll); const fast = Math.hypot(...w), most = 1.5 * press; if (fast > most) w = w.map(x => x * most / fast);
        const a = Math.hypot(...w), half = a * step * 1000 * .11 * Math.PI / 360; if (half < 1e-9) continue;      // .11 degrees in a million years: 1.2 cm a year on the Earth
        const u = w.map(x => x / a * Math.sin(half)), s = Math.cos(half), i = p * 4, [x, y, zz, r] = [q[i], q[i + 1], q[i + 2], q[i + 3]], m = cross(u, [x, y, zz]);
        l[i] = s * x + r * u[0] + m[0]; l[i + 1] = s * y + r * u[1] + m[1]; l[i + 2] = s * zz + r * u[2] + m[2]; l[i + 3] = s * r - (u[0] * x + u[1] * y + u[2] * zz); const g = Math.hypot(l[i], l[i + 1], l[i + 2], l[i + 3]); for (let j = 0; j < 4; j++) l[i + j] /= g;
      }
      q = l; t += way * step; if (way * (t - next) > -1e-9 || way * (end - t) <= 1e-9) { rows.push([+t.toFixed(6), [...q]]); next += way * STEP; }
    }
    return rows;
  }
  const still = Array.from({ length: n * 4 }, (_, i) => i % 4 === 3 ? 1 : 0), rows = [...(from < now ? walk(-1, Math.max(0, from)) : []).reverse(), [now, still], ...(to > now ? walk(1, to) : [])]; if (rows.length < 2) rows.push([now + STEP, still]);
  const ages = rows.map(r => r[0]), turns = rows.map(r => r[1]);
  function turned(t) { let i = 0; while (i < ages.length - 2 && ages[i + 1] <= t) i++; const k = clamp((t - ages[i]) / (ages[i + 1] - ages[i]), 0, 1), a = turns[i], b = turns[i + 1], q = new Float64Array(n * 4); for (let p = 0; p < n * 4; p += 4) { const s = a[p] * b[p] + a[p + 1] * b[p + 1] + a[p + 2] * b[p + 2] + a[p + 3] * b[p + 3] < 0 ? -1 : 1; let l = 0; for (let c = 0; c < 4; c++) { q[p + c] = lerp(a[p + c], s * b[p + c], k); l += q[p + c] ** 2; } l = Math.sqrt(l); for (let c = 0; c < 4; c++) q[p + c] /= l; } return q; }

  // ---- heights: which crust is the oldest, and shallow seas and uplands that come and go ----
  const rank = new Float32Array(N).fill(2), hearty = field(noise(rnd, 5)), shore = nearest(today.map(q => q > CUT ? 0 : 1), W, H);
  { const list = []; for (let i = 0; i < N; i++) if (today[i] > CUT) { const m = middle[near[i]], d = Math.acos(clamp(v[i * 3] * m[0] + v[i * 3 + 1] * m[1] + v[i * 3 + 2] * m[2], -1, 1)) / Math.max(wide[near[i]], .05); list.push([d * .55 + 1.1 * hearty[i] - Math.min(shore.km(i), 700) / 1400, i]); } list.sort((a, b) => a[0] - b[0]); let sum = 0; for (const [, i] of list) { sum += area[i / W | 0]; rank[i] = sum / firm; } }
  const shapes = new Map(), shape = j => { if (!shapes.has(j)) { const f = noise(random(seed * 131 + j * 977 + 5), 4.5), r = noise(random(seed * 137 + j * 983 + 7), 13); shapes.set(j, field((x, y, z) => .7 * f(x, y, z) + .3 * r(x, y, z))); } return shapes.get(j); }, rough = field(noise(rnd, 22)), bed = field(noise(rnd, 3.1));
  let dryToday = 0; for (let i = 0; i < N; i++) if (today[i] > 0) dryToday += area[i / W | 0] / firm;

  function world(t) {
    const q = turned(t), gone = Math.abs(t - now), keep = Math.exp(-gone / .35), stood = Math.min(1, crust(t) / crust(now)) * 1.07, there = new Float32Array(N), e = (t - now) / .7, j = Math.floor(e), A = shape(j), B = shape(j + 1), mix = smooth(0, 1, e - j);
    if (gone < 1e-6) there.set(today); else {
      const own = new Float32Array(N), list = []; for (let i = 0; i < N; i++) if (rank[i] < stood) { own[i] = 3000 * (lerp(A[i], B[i], mix) - .5) + 900 * (rough[i] - .5) + 700 * (1 - Math.exp(-shore.km(i) / 350)); list.push(i); }
      // About as much of the crust stands over the sea as today, now a little more, now less.
      list.sort((a, b) => own[b] - own[a]); let sum = 0, sea = 0; const total = list.reduce((s, i) => s + area[i / W | 0], 0), dry = clamp(dryToday * (1 + .12 * Math.sin(t * 9 + first)), .02, .98); for (const i of list) { sum += area[i / W | 0]; if (sum > total * dry) { sea = own[i]; break; } }
      for (let i = 0; i < N; i++) { if (today[i] <= CUT) { there[i] = today[i]; continue; } if (rank[i] >= stood) { there[i] = BED; continue; } const o = own[i] - sea, high = keep * today[i] + (1 - keep) * (o > 0 ? o * .8 : Math.max(o * .6, -1800)); there[i] = lerp(-3400, high, clamp((stood - rank[i]) / .06, 0, 1)); }
    }
    // The world of then: which plate lies where, the later one on top as in Epoch.h.
    const plate = new Uint8Array(N).fill(255), from = new Int32Array(N), at = new Int32Array(N);
    for (let p = 0; p < n; p++) { const c = spin(q, p, ...middle[p]), least = Math.cos(Math.min(Math.PI, Math.acos(clamp(reach[p], -1, 1)) + .02)); for (let i = 0, o = 0; i < N; i++, o += 3) { if (v[o] * c[0] + v[o + 1] * c[1] + v[o + 2] * c[2] < least) continue; const b = spin(q, p, v[o], v[o + 1], v[o + 2], true), f = place(b[0], b[1], b[2], W, H); if (own[f] === p && there[f] > CUT) { plate[i] = p; from[i] = f; } } }
    for (let i = 0, o = 0; i < N; i++, o += 3) { const b = spin(q, near[i], v[o], v[o + 1], v[o + 2]); at[i] = place(b[0], b[1], b[2], W, H); }
    // Rounding may put the edge of a plate into the sea or on its neighbour: then it is asked about beside it, or a dark thread runs along every seam.
    for (let i = 0; i < N; i++) if (plate[at[i]] !== near[i] && today[i] > CUT) { const y = at[i] / W | 0, x = at[i] % W; for (const [a, b] of [[0, 1], [0, -1], [1, 0], [-1, 0], [1, 1], [1, -1], [-1, 1], [-1, -1], [0, 2], [0, -2], [2, 0], [-2, 0]]) { const n = clamp(y + a, 0, H - 1) * W + (x + b + W) % W; if (plate[n] === near[i]) { at[i] = n; break; } } }
    const high = new Float32Array(N); for (let i = 0; i < N; i++) high[i] = plate[i] < 255 ? there[from[i]] : gone < 1e-6 ? today[i] : BED + 900 * (bed[i] - .5);
    // Where two plates press on each other, mountains.
    if (keep < .98) {
      const seam = new Uint8Array(N); let any = false; for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const i = y * W + x, p = plate[i]; if (p === 255) continue; const a = plate[y * W + (x + 1) % W], b = y + 1 < H ? plate[i + W] : p; if (a < 255 && a !== p || b < 255 && b !== p) { seam[i] = 1; any = true; } }
      if (any) { const belt = nearest(seam, W, H), lift = new Float32Array(N); for (let i = 0; i < N; i++) if (plate[i] < 255) { const km = belt.km(i); if (km < 900) lift[i] = (1 - keep) * (.25 + 1.1 * rough[i]) * 2600 * Math.exp(-((km / 260) ** 2)); high[i] += high[i] > -1500 ? lift[i] : 0; } for (let i = 0; i < N; i++) if (own[i] < 255 && plate[at[i]] === own[i] && there[i] > -1500) there[i] += lift[at[i]]; }
    }
    // Crust that has gone under another plate shows the heights of the upper one: from orbit two sheets in one place flicker through each other, and so nobody sees which is which.
    for (let i = 0; i < N; i++) { const p = plate[at[i]]; if (own[i] < 255 && p < 255 && p !== own[i]) there[i] = high[at[i]]; }
    return { t, high, there, at, far: out, plate };
  }
  return { n, id: { w: IW, h: IH, at: id }, ages, turns, turned, world, today };
}

/// maps: {life, clouds, ground}, each {w, h, data: RGBA} of genesis_globe for world.high. Three panels: woods, grass and land ice in the places of today; thick and thin clouds and sand
/// where they were; heights in the places of today and the ice of the seas where it was. world.at null: the relief stands still, two panels as examples/evolution.py has them.
function cell(world, maps) {
  const wide = world.at ? 3 : 2, o = new Uint8ClampedArray(W * wide * H * 4).fill(255), get = (m, c) => { const a = new Float32Array(N); for (let y = 0, i = 0; y < H; y++) { const v = clamp((y + .5) * m.h / H - .5, 0, m.h - 1), y0 = Math.floor(v), y1 = Math.min(y0 + 1, m.h - 1), f = v - y0; for (let x = 0; x < W; x++, i++) { const u = (x + .5) * m.w / W - .5, x0 = Math.floor(u), g = u - x0, p = (x0 + m.w) % m.w, q = (x0 + 1) % m.w, r = (a, b) => m.data[(a * m.w + b) * 4 + c]; a[i] = lerp(lerp(r(y0, p), r(y0, q), g), lerp(r(y1, p), r(y1, q), g), f); } } return a; };
  const life = [0, 1, 2].map(c => get(maps.life, c)), sky = [blur(get(maps.clouds, 0), W, H, 0, 1, 2), blur(get(maps.clouds, 1), W, H, 0, 1, 2), get(maps.ground, 0)], sea = world.at && blur(life[2], W, H, 0, 1, 1);
  for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) {
    const a = (y * W * wide + x) * 4, b = a + W * 4, c = b + W * 4, from = world.at ? world.at[i] : i, none = world.at && world.far[i]; for (let k = 0; k < 3; k++) { o[a + k] = none ? 0 : life[k][from]; o[b + k] = sky[k][i]; }
    if (world.at) { o[c] = none ? code(BED) : code(world.there[i]); o[c + 1] = sea[i]; o[c + 2] = 0; }
  }
  return { w: W * wide, h: H, data: o };
}
return { W, H, CUT, BED, make, cell, code, crust };
})();
if (typeof module === 'object') module.exports = GenesisDrift; else self.GenesisDrift = GenesisDrift;
