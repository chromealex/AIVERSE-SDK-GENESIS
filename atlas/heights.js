/* GENESIS heights: the measured height of any place on the Earth, land and sea floor, no dependencies.
 *
 *   const earth = GenesisHeights.open({base: "heights/"});       // the folder tools/globe/earth_heights.py wrote
 *   await earth.at(27.988, 86.925);                              // {height: 8788, water: null, step: 30, survey: {name: "Everest", height: 8849}}
 *   await earth.patch({q0, U, V, span}, spacing);                // the same for a tile of orbit.js
 *
 * Heights are metres above the sea level, the sea floor below zero. `water`: the level of the water that
 * stands there (0 for the sea, -27 for the Caspian), null on land, also where the land lies below the sea. `survey`: a surveyed
 * summit or deep close by; the grid of measurements has its top cut off and a little aside.
 * `step`: how far apart the measurements are, metres; anything finer is interpolated or drawn.
 *
 * The heights come in tiles, coarse to fine, from the open data set "Terrain Tiles" on AWS (no key; sources and
 * licences: GenesisHeights.CREDITS and docs/globe.md). What it lacks is in the folder: the surface of the
 * polar ice, dry land below the sea level, surveyed heights of sharp summits. All work happens in a worker.
 */
(function () {
"use strict";
const HERE = typeof document !== "undefined" && document.currentScript && document.currentScript.src.replace(/[^/]*$/, "") || "";

function core(send) {
  const SERVERS = ["https://s3.amazonaws.com/elevation-tiles-prod/terrarium/", "https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/terrarium/"];
  const TAU = Math.PI * 2, RE = 6371000, DEG = RE * Math.PI / 180, NONE = -32768, DRY = -20000, SEA = 1850, N = 128, SIDE = N + 5;   // a patch: samples -2 .. N + 2
  // How far apart the measurements of each source are, metres.
  const STEPS = [[/^ned19/, 3], [/^(ned13|ned_topobathy)/, 10], [/^uk_lidar/, 2], [/^(pgdc_5m|arcticdem|au_)/, 5], [/^(austria|kartverket|norway|nzlinz|at_)/, 10], [/^(nrcan|cdem)/, 20], [/^(srtm|ned|eudem|mx_|inegi)/, 30], [/mea075/, 225], [/^gmted/, 900], [/^etopo1/, SEA]];
  const clamp = (v, a, b) => v < a ? a : v > b ? b : v, conf = { base: "", limit: 160, index: null, ice: null, low: new Map(), coarse: null, wide: 0, geoid: null };
  let server = 0, failed = 0, quiet = 0, loaded = 0, bytes = 0;

  /* ----- files ----- */
  let running = 0; const line = [];
  const turn = job => new Promise((ok, no) => { line.push([job, ok, no]); next(); });
  function next() { while (running < 12 && line.length) { const [job, ok, no] = line.shift(); running++; job().then(ok, no).finally(() => { running--; next(); }); } }
  const inflate = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer());
  async function file(url) { const stop = new AbortController(), t = setTimeout(() => stop.abort(), 15000); try { const r = await fetch(url, { signal: stop.signal }); if (!r.ok) throw Object.assign(new Error(url + ": " + r.status), { status: r.status }); const b = await r.arrayBuffer(); bytes += b.byteLength; return [b, r.headers.get("x-amz-meta-x-imagery-sources")]; } finally { clearTimeout(t); } }
  // PNG by hand: a canvas may round, manage colours or add noise against fingerprinting, and every unit here is metres.
  async function png(buffer) {
    const d = new DataView(buffer), parts = []; let p = 8, w = 0, h = 0, ch = 3;
    while (p < buffer.byteLength) { const n = d.getUint32(p), k = d.getUint32(p + 4); if (k === 0x49484452) { w = d.getUint32(p + 8); h = d.getUint32(p + 12); const type = d.getUint8(p + 17); if (d.getUint8(p + 16) !== 8 || (type !== 2 && type !== 6) || d.getUint8(p + 20)) throw new Error("PNG kind"); ch = type === 6 ? 4 : 3; } else if (k === 0x49444154) parts.push(new Uint8Array(buffer, p + 8, n)); else if (k === 0x49454e44) break; p += n + 12; }
    const raw = await inflate(new Blob(parts)), row = w * ch, out = new Float32Array(w * h); let up = new Uint8Array(row), at = 0, i = 0;
    if (w !== 256 || h !== 256 || raw.length < h * (row + 1)) throw new Error("PNG size");
    for (let y = 0; y < h; y++) {
      const f = raw[at++], line = raw.subarray(at, at + row); at += row;
      if (f === 1) for (let x = ch; x < row; x++) line[x] += line[x - ch];
      else if (f === 2) for (let x = 0; x < row; x++) line[x] += up[x];
      else if (f === 3) for (let x = 0; x < row; x++) line[x] += ((x < ch ? 0 : line[x - ch]) + up[x]) >> 1;
      else if (f === 4) for (let x = 0; x < row; x++) { const a = x < ch ? 0 : line[x - ch], b = up[x], c = x < ch ? 0 : up[x - ch], q = a + b - c, pa = Math.abs(q - a), pb = Math.abs(q - b), pc = Math.abs(q - c); line[x] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
      up = line; for (let x = 0; x < row; x += ch) out[i++] = line[x] * 256 + line[x + 1] + line[x + 2] / 256 - 32768;
    }
    return out;
  }
  const tiles = new Map();
  function tile(z, x, y) {
    const key = z + "/" + x + "/" + y; let t = tiles.get(key); if (t) { tiles.delete(key); tiles.set(key, t); return t; }
    t = turn(async () => {
      if (performance.now() < quiet) throw new Error("offline"); let got;
      const first = server; try { got = await file(SERVERS[first] + key + ".png"); } catch (e) { try { got = await file(SERVERS[1 - first] + key + ".png"); server = 1 - first; } catch (e2) { if (++failed > 5) { quiet = performance.now() + 15000; failed = 0; } throw e2; } }
      failed = 0; loaded++; const names = got[1] ? got[1].split(",").map(s => s.trim()) : []; let step = names.length ? 1e9 : 30, rock = false; for (const n of names) { const s = STEPS.find(q => q[0].test(n)); step = Math.min(step, s ? s[1] : 30); rock = rock || /^etopo1/.test(n); }
      const arctic = names.some(n => /^pgdc/.test(n)), shore = names.some(n => /^(ned_topobathy|uk_lidar)/.test(n)), h = await png(got[0]); return { h, step, rock, names, arctic, shore };
    }).then(t => t.arctic && z > 9 ? level(t, z, x, y) : t);
    tiles.set(key, t); t.catch(() => tiles.delete(key)); while (tiles.size > conf.limit) tiles.delete(tiles.keys().next().value); return t;
  }
  // ArcticDEM came into the tiles over the ellipsoid instead of the sea level: up to 70 m too high, the sea included.
  // In a tile of several sources the coarser tile above tells which of them a block of 32 pixels is from.
  async function level(t, z, x, y) {
    await begin(); const k = 2 ** (z - 9), ref = await tile(9, Math.floor(x / k), Math.floor(y / k)), S = 256 * 2 ** z, x0 = x % k * 256 / k, y0 = y % k * 256 / k, h = t.h, mixed = t.names.some(n => !/^(pgdc|gmted|etopo)/.test(n));
    const over = (i, j) => { const lon = (x * 256 + i) / S * 360, lat = clamp(Math.atan(Math.sinh(Math.PI * (1 - 2 * (y * 256 + j) / S))) * 360 / TAU, 50, 89.99), a = Math.floor(lon), b = Math.floor(90 - lat), u = lon - a, v = 90 - lat - b, g = (p, q) => conf.geoid[Math.min(q, 40) * 360 + p % 360] / 10; return (g(a, b) * (1 - u) + g(a + 1, b) * u) * (1 - v) + (g(a, b + 1) * (1 - u) + g(a + 1, b + 1) * u) * v; };
    const low = (i, j) => ref.h[Math.min(255, y0 + j / k | 0) * 256 + Math.min(255, x0 + i / k | 0)];
    for (let by = 0; by < 256; by += 32) for (let bx = 0; bx < 256; bx += 32) {
      const N = over(bx + 16, by + 16); if (mixed && !ref.rock) { let sum = 0; for (let j = by; j < by + 32; j += 2) for (let i = bx; i < bx + 32; i += 2) sum += h[j * 256 + i] - low(i, j); sum /= 256; if (Math.abs(sum - N) > Math.abs(sum)) continue; }
      for (let j = by; j < by + 32; j++) for (let i = bx; i < bx + 32; i++) { const q = j * 256 + i, v = h[q]; if (v === 0 || v < Math.min(N, 0) - 12) continue; h[q] = v - N < 4 && low(i, j) < 0 ? 0 : v - N; }
    }
    return t;
  }
  function unzig(raw, w, h) { const n = w * h, out = new Int16Array(n); for (let y = 0, i = 0; y < h; y++) { let a = 0; for (let x = 0; x < w; x++, i++) { const q = raw[i] | raw[n + i] << 8; a = a + ((q >> 1) ^ -(q & 1)) << 16 >> 16; out[i] = a; } } return out; }
  const sheets = new Map();
  const sheet = key => { let s = sheets.get(key); if (!s) { s = turn(async () => unzig(await inflate((await file(conf.base + "ice/" + key + ".bin"))[0]), conf.ice.size, conf.ice.size)); sheets.set(key, s); s.catch(() => sheets.delete(key)); } return s; };
  let begun = null;
  const begin = () => begun = begun || (async () => {
    const [j, d, e] = await Promise.all(["heights.json", "dry.bin", "geoid.bin"].map(n => file(conf.base + n))); conf.geoid = unzig(await inflate(e[0]), 360, 41); const q = JSON.parse(new TextDecoder().decode(j[0])), n = new DataView(d[0]).getUint32(0, true), k = new Uint8Array(d[0], 4, n * 2), raw = await inflate(d[0].slice(4 + n * 2));
    for (let i = 0; i < n; i++) conf.low.set(k[i * 2] * 256 + k[i * 2 + 1], raw.subarray(i * 65536, i * 65536 + 65536)); conf.index = q; conf.ice = q.ice; conf.ice.have = new Set(q.ice.chunks);
  })().catch(e => { begun = null; throw e; });

  /* ----- heights at a list of places ----- */
  const codeAt = (X, Y) => { const a = X * 256 | 0, b = Y * 256 | 0, m = conf.low.get(a * 256 + b); return m ? m[((Y * 65536 | 0) & 255) * 256 + ((X * 65536 | 0) & 255)] : 0; };
  // lat, lon: degrees; s: how far apart the places are, metres. Writes height and water level; returns the step of the data.
  async function sample(lat, lon, s, out) {
    await begin(); const n = lat.length, X = new Float64Array(n), Y = new Float64Array(n); let far = 0, north = false, land = false, best = 1e9, polar = true;
    for (let i = 0; i < n; i++) { const q = Math.sin(clamp(lat[i], -85.05, 85.05) * TAU / 360); X[i] = ((lon[i] + 180) / 360 % 1 + 1) % 1; Y[i] = .5 - Math.log((1 + q) / (1 - q)) / (2 * TAU); far = Math.max(far, Math.abs(lat[i])); north = north || lat[i] > 59; polar = polar && lat[i] < -60; }
    // The ice first: where it lies the tiles know only the rock below it.
    const ice = new Float32Array(n).fill(NaN);
    if (far > 59) {
      const I = conf.ice, W = I.size, want = new Map(), px = new Float64Array(n), py = new Float64Array(n);
      for (let i = 0; i < n; i++) if (Math.abs(lat[i]) > 59) { const r = (90 - Math.abs(lat[i])) * DEG / I.step, a = lon[i] * TAU / 360; px[i] = r * Math.sin(a); py[i] = r * Math.cos(a); for (let k = 0; k < 4; k++) { const key = (lat[i] < 0 ? "s_" : "n_") + Math.floor((Math.floor(px[i]) + (k & 1)) / W) + "_" + Math.floor((Math.floor(py[i]) + (k >> 1)) / W); if (I.have.has(key)) want.set(key, null); } }
      await Promise.all([...want.keys()].map(async k => want.set(k, await sheet(k))));
      if (want.size) for (let i = 0; i < n; i++) if (Math.abs(lat[i]) > 59) { const x0 = Math.floor(px[i]), y0 = Math.floor(py[i]), fx = px[i] - x0, fy = py[i] - y0, tag = lat[i] < 0 ? "s_" : "n_"; let sum = 0, w = 0, top = 0, hit = false;
        for (let k = 0; k < 4; k++) { const x = x0 + (k & 1), y = y0 + (k >> 1), cx = Math.floor(x / W), cy = Math.floor(y / W), c = want.get(tag + cx + "_" + cy), v = c ? c[(y - cy * W) * W + x - cx * W] : NONE, q = (k & 1 ? fx : 1 - fx) * (k >> 1 ? fy : 1 - fy); if (q > top) { top = q; hit = v !== NONE; } if (v !== NONE) { sum += v * q; w += q; } } if (hit) ice[i] = sum / w; }
    }
    // The tiles: the zoom whose pixels are as far apart as the places.
    let z = clamp(Math.ceil(Math.log2(TAU * 6378137 * Math.cos(clamp(Math.abs(lat[n >> 1]), 0, 85) * TAU / 360) / 256 / s) - .7), 0, 15); if (polar) z = Math.min(z, 8);
    const grid = async (zoom, pick) => { // the four pixels around each place
      const M = 2 ** zoom, L = M * 256, need = new Map(), K = (x, y) => (y >> 8) * M + ((x + L) % L >> 8);
      for (let i = 0; i < n; i++) if (pick(i)) { const x = Math.floor(X[i] * L - .5), y = clamp(Math.floor(Y[i] * L - .5), 0, L - 2); for (let k = 0; k < 4; k++) need.set(K(x + (k & 1), y + (k >> 1)), null); }
      await Promise.all([...need.keys()].map(async k => need.set(k, await tile(zoom, k % M, Math.floor(k / M)))));
      return i => { const u = X[i] * L - .5, v = clamp(Y[i] * L - .5, 0, L - 1.001), x = Math.floor(u), y = Math.floor(v), fx = u - x, fy = v - y; const t = need.get(K(x, y)), at = (a, b) => { const q = need.get(K(a, b)); return q.h[(b & 255) * 256 + ((a + L) % L & 255)]; }; const a = at(x, y), b = at(x + 1, y), c = at(x, y + 1), d = at(x + 1, y + 1); return [(a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy, a === 0 && b === 0 && c === 0 && d === 0, t]; };
    };
    const dryIce = i => ice[i] === ice[i] && (lat[i] < 0 || z < 11), hi = await grid(z, i => !dryIce(i) && lat[i] < 85.05), H = new Float32Array(n), holes = [];
    for (let i = 0; i < n; i++) {
      if (dryIce(i)) { H[i] = ice[i]; best = Math.min(best, 2000); continue; } if (lat[i] >= 85.05) { H[i] = SEA * 0 - 4000; continue; }
      const [h, empty, t] = hi(i), low = codeAt(X[i], Y[i]) === 1; if (ice[i] === ice[i] && t.rock && !t.arctic) { H[i] = ice[i]; best = Math.min(best, 2000); continue; }
      H[i] = lat[i] < -60 ? Math.min(h, -10) : h; const flat = z > 10 && t.rock && !t.shore && h < -.5, torn = z > 8 && !t.rock && !t.shore && h < -30;   // the finest tiles have the coarse floor as squares of a kilometre, and at some seams of their sources pits of 16 km
      if (((empty || Math.abs(h) < .5) && (z > 10 || t.arctic) || flat || torn) && !low) holes.push(i); else if (h > 0 || low) best = Math.min(best, t.step);
    }
    // The finest tiles leave the sea at zero: its floor comes from coarser ones.
    if (holes.length) { const pick = new Uint8Array(n); for (const i of holes) pick[i] = 1; const lo = await grid(8, i => pick[i]); for (const i of holes) H[i] = Math.min(lo(i)[0], (Math.max(H[i], 0) - .5) * 4); }   // resampling smears the shore line over a few pixels just above zero: that is still water
    if (far > 84 && north && conf.coarse) for (let i = 0; i < n; i++) if (lat[i] > 84) { // no tiles around the pole: the coarse map
      const w = conf.wide, h = w / 2, u = (lon[i] / 360 + .5) * w - .5, v = clamp((.5 - lat[i] / 180) * h - .5, 0, h - 1.001), x = Math.floor(u), y = Math.floor(v), fx = u - x, fy = v - y, c = conf.coarse, at = (a, b) => c[b * w + (a + w) % w], q = (at(x, y) * (1 - fx) + at(x + 1, y) * fx) * (1 - fy) + (at(x, y + 1) * (1 - fx) + at(x + 1, y + 1) * fx) * fy, k = clamp(lat[i] - 84, 0, 1); H[i] = H[i] * (1 - k) + q * k; }
    for (let i = 0; i < n; i++) { const code = lat[i] < -60 ? 0 : codeAt(X[i], Y[i]), level = code ? conf.index.levels[code] : 0; out[i * 2 + 1] = level === null ? DRY : level; if (code === 2 && H[i] < level + 1 && H[i] > level - 12 || code === 3 && H[i] < level + 15) H[i] = level - 6; }   // a lake is measured as its surface: some depth under it. The floor of the Dead Sea in ETOPO1 lies beside its shores
    // Surveyed summits and deeps: what the grid cut off comes back, once the places are close enough to show it.
    let la0 = 91, la1 = -91; for (let i = 0; i < n; i++) { la0 = Math.min(la0, lat[i]); la1 = Math.max(la1, lat[i]); }
    for (const p of conf.index.points) { const [, la, lo, , add, r] = p, k = clamp(r / s / 1.5 - .4, 0, 1), m = r / DEG; if (!k || la < la0 - m || la > la1 + m) continue; const c = Math.cos(la * TAU / 360);
      for (let i = 0; i < n; i++) { const dy = (lat[i] - la) * DEG, dx = (((lon[i] - lo + 540) % 360 + 360) % 360 - 180) * DEG * c, q = 1 - (dx * dx + dy * dy) / (r * r); if (q > 0) H[i] += add * k * q * q; } }
    for (let i = 0; i < n; i++) { out[i * 2] = H[i]; land = land || H[i] > out[i * 2 + 1]; }
    if (!land) best = SEA; else if (polar) best = 2000; else if (s > 60 && best > 30) best = 30;   // coarse tiles name coarse sources; near the ground there is better
    return { step: best, land, finer: z < 15 && (s > 900 || (land && !polar && s > 60) || best < s * .75) && !(polar && s < 1200) };
  }
  async function patch(m) {
    const n = SIDE * SIDE, lat = new Float64Array(n), lon = new Float64Array(n), out = new Float32Array(n * 2), { q0, U, V, span } = m.t;
    for (let j = 0, i = 0; j < SIDE; j++) for (let k = 0; k < SIDE; k++, i++) { const u = (k - 2) / N * span, v = (j - 2) / N * span, x = q0[0] + U[0] * u + V[0] * v, y = q0[1] + U[1] * u + V[1] * v, z = q0[2] + U[2] * u + V[2] * v; lat[i] = Math.atan2(y, Math.hypot(x, z)) * 360 / TAU; lon[i] = Math.atan2(-z, x) * 360 / TAU; }
    const r = await sample(lat, lon, m.s, out); return { data: out, step: r.step, land: r.land, finer: r.finer };
  }
  async function at(m) {
    const out = new Float32Array(2), ask = s => sample([m.lat], [m.lon], s, out); let r = await ask(30); if (r.land && r.step < 25) r = await ask(6);
    const p = conf.index.points.find(q => { const d = Math.max(q[5], 500), c = Math.cos(q[1] * TAU / 360); return Math.hypot((m.lat - q[1]) * DEG, (((m.lon - q[2] + 540) % 360 + 360) % 360 - 180) * DEG * c) < d; }); return { height: out[0], water: out[1] > DRY && out[0] <= out[1] ? out[1] : null, step: r.step, survey: p ? { name: p[0], height: p[3] } : null };
  }
  // Few patches at a time, the last asked first: that is where the camera is now.
  const wait = []; let busy = 0;
  function pump() { while (busy < 6 && wait.length) { const m = wait.pop(); busy++; patch(m).then(r => send({ id: m.id, ...r }, [r.data.buffer]), e => send({ id: m.id, error: String(e && e.message || e) })).finally(() => { busy--; pump(); }); } while (wait.length > 48) send({ id: wait.shift().id, late: true }); }
  return m => {
    if (m.what === "open") { conf.base = m.base; conf.limit = m.limit; return; } if (m.what === "coarse") { conf.coarse = m.map; conf.wide = m.width; return; }
    if (m.what === "patch") { wait.push(m); pump(); } else if (m.what === "at") at(m).then(r => send({ id: m.id, ...r }), e => send({ id: m.id, error: String(e && e.message || e) })); else if (m.what === "stats") send({ id: m.id, loaded, bytes, kept: tiles.size });
  };
}

class Heights {
  constructor(o = {}) {
    this.asked = new Map(); this.n = 0; const get = m => { const q = this.asked.get(m.id); if (!q) return; this.asked.delete(m.id); m.error ? q[1](new Error(m.error)) : q[0](m); };
    const base = new URL(o.base || HERE + "heights/", typeof location !== "undefined" ? location.href : undefined).href;
    try { const u = URL.createObjectURL(new Blob(["const run=(" + core + ")((m,t)=>postMessage(m,t||[]));onmessage=e=>run(e.data);"], { type: "text/javascript" })); this.worker = new Worker(u); URL.revokeObjectURL(u); this.worker.onmessage = e => get(e.data); this.post = (m, t) => this.worker.postMessage(m, t || []); }
    catch (e) { const run = core(m => get(m)); this.post = m => run(m); }
    this.post({ what: "open", base, limit: o.limit || 160 });
  }
  ask(m) { return new Promise((ok, no) => { m.id = ++this.n; this.asked.set(m.id, [ok, no]); this.post(m); }); }
  coarse(map, width) { const c = map.slice(); this.post({ what: "coarse", map: c, width }, [c.buffer]); }
  // Heights on the grid of a cube tile: 133 x 133 pairs (height, water level), samples -2 .. 130 of 128 steps. `late`: too many others were asked, ask again.
  patch(t, spacing) { return this.ask({ what: "patch", t: { q0: t.q0, U: t.U, V: t.V, span: t.span }, s: spacing }); }
  at(lat, lon) { return this.ask({ what: "at", lat, lon }); }
  stats() { return this.ask({ what: "stats" }); }
  close() { if (this.worker) this.worker.terminate(); this.asked.clear(); }
}
const CREDITS = "Terrain Tiles (Mapzen, AWS Open Data): 3DEP, SRTM, GMTED2010 courtesy of the U.S. Geological Survey; ETOPO1 — NOAA; ArcticDEM — Polar Geospatial Center, DigitalGlobe, NSF awards 1043681, 1559691, 1542736; EU-DEM — produced using Copernicus data and information funded by the European Union; Kartverket (CC BY 4.0); Geoscience Australia (CC BY 4.0); LINZ (CC BY 3.0 NZ); offene Daten Österreichs (CC BY 3.0 AT); Environment Agency (OGL v3); Open Government Licence – Canada; INEGI. Ice: produced using Copernicus WorldDEM-90 © DLR e.V. 2010–2014 and © Airbus Defence and Space GmbH 2014–2018, provided under COPERNICUS by the European Union and ESA; all rights reserved. Coastline: Natural Earth.";
const api = { open: o => new Heights(o), Heights, CREDITS, SIDE: 133, STEPS: 128, DRY: -20000 };
if (typeof window !== "undefined") window.GenesisHeights = api; if (typeof module !== "undefined" && module.exports) module.exports = api;
})();
