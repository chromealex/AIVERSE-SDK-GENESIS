// The worker of the tab «Собрать свою систему»: the climate of a planet, its ground and the future of the orbits, all counted beside the page.
//   {id, ask: request}                      -> {id, reply}           docs/exoplanet.md, 0.1-0.2 s
//   {id, ground: request, size, globe, seed, width} -> {id, info, files}   the files of examples/Globe.cpp, 2-9 s; size: the true one of a small body; globe: what is posed of the ground (GenesisSystem.posed)
//   {id, drift: numbers, height}            -> {id, drift: {n, id, ages, turns} or null}   the plates of a planet (drift.js) from its height.bin; kept for `paint`
//   {id, paint: {t, level, cover}, ground, size, globe, seed} -> {id, info, pixels}        the map of another age (past.js) for world/age.js, packed; about 2 s; cover: of a world being remade (remade.js);
//                                                                                   with info and maps {life, clouds, ground} these are taken in place of the model's
//   {future: system, orbits}                -> {years, goal, fate, events, done}, several times; the next one stops the last
'use strict';
importScripts('orbits.js', 'places.js');
const core = {}, load = (name, make) => core[name] = core[name] || (importScripts(name + '.js'), self[make]({ locateFile: f => f }));
// The heights in metres as examples/Globe.cpp packs them: rows from the north, columns from 180 W, differences along a row, low bytes and then high ones.
async function heights(packed, w) {
  const raw = new Uint8Array(await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()), n = raw.length / 2, z = new Float32Array(n);
  for (let i = 0, last = 0; i < n; i++) { if (i % w === 0) last = 0; const u = raw[i] | raw[n + i] << 8, v = last = (last + (u >> 1 ^ -(u & 1))) << 16 >> 16; z[i] = v > 0 ? v * 2 : v * 8; }
  return z;
}
// The planet as it looks from afar without clouds, for a ball that stands in while the ground loads: rock, soil and sand, then what grows, the sea and the ice.
async function face(files, info, z) {
  const open = async n => { const b = await createImageBitmap(new Blob([files[n]])), c = new OffscreenCanvas(b.width, b.height), x = c.getContext('2d'); x.drawImage(b, 0, 0); return x.getImageData(0, 0, b.width, b.height); };
  const [life, ground] = await Promise.all([open('life.jpg'), open('ground.jpg')]), w = life.width, h = life.height, o = new ImageData(w, h), W = info.width, mix = (a, b, t) => a + (b - a) * t;
  const leaf = (p, c) => p && p.leafColor || c, wood = leaf(info.plants.canopy, [.03, .06, .02]), herb = leaf(info.plants.ground, [.07, .11, .035]), deep = [.012, .035, .075], shoal = [.04, .13, .15], G = info.ground, wet = info.sea !== 'none' && info.shares.ocean > 0;
  for (let i = 0; i < w * h; i++) {
    const at = (i / w | 0) * 2 * W + i % w * 2, high = (z[at] + z[at + 1] + z[at + W] + z[at + W + 1]) / 4, L = k => life.data[4 * i + k] / 255, S = k => ground.data[4 * i + k] / 255, edge = Math.exp(high / 60);
    for (let k = 0; k < 3; k++) {
      let c = mix(mix(mix(mix(G.rock[k], G.soil[k], S(2)), G.sand[k], S(0)), herb[k], L(1) * .9), wood[k], L(0) * .95); if (wet && high <= 0) c = mix(deep[k], shoal[k], edge);
      o.data[4 * i + k] = 255 * Math.pow(mix(c, .82, L(2)), 1 / 2.2);
    }
    o.data[4 * i + 3] = 255;
  }
  const c = new OffscreenCanvas(w, h); c.getContext('2d').putImageData(o, 0, 0); return new Uint8Array(await (await c.convertToBlob({ type: 'image/jpeg', quality: .9 })).arrayBuffer());
}
// How much ice lies on the ground at a place, 0..1 (blue of life.jpg).
async function white(files) {
  const b = await createImageBitmap(new Blob([files['life.jpg']])), w = b.width, h = b.height, x = new OffscreenCanvas(w, h).getContext('2d'); x.drawImage(b, 0, 0); const d = x.getImageData(0, 0, w, h).data;
  return (lat, lon) => d[4 * (Math.min(h - 1, (90 - lat) / 180 * h | 0) * w + Math.min(w - 1, (lon + 180) / 360 * w | 0)) + 2] / 255;
}
// Where to come down: a low shore with hills behind it, not far from the equator; on a dry world the foot of the highest slope near.
function shore(z, w) {
  const n = z.length, h = n / w;
  let best = null, wet = 0; for (let i = 0; i < n; i++) wet += z[i] <= 0; const seas = wet > n * .01 && wet < n * .995;
  for (let y = Math.floor(h * .27); y < h * .73; y++) for (let x = 0; x < w; x++) {
    const here = z[y * w + x]; if (seas && here <= 0) continue; let water = 0, high = -1e9, to = 0;
    for (let b = -4; b <= 4; b++) for (let a = -4; a <= 4; a++) { const v = z[(y + b) * w + (x + a + w) % w]; if (v <= 0 && Math.max(Math.abs(a), Math.abs(b)) < 3) water++; if (v > high) { high = v; to = Math.atan2(a, -b); } }
    const lat = 90 - (y + .5) / h * 180, score = Math.min(high - here, 2500) - (seas ? Math.max(0, here - 150) * 2 : 0) + (seas && water > 2 && water < 16 ? 1500 : 0) - Math.abs(Math.abs(lat) - 22) * 25;
    if (!best || score > best.score) best = { score, lat, lon: (x + .5) / w * 360 - 180, heading: (to * 180 / Math.PI + 360) % 360 };
  }
  return best && { lat: best.lat, lon: best.lon, heading: best.heading };
}
// The relief as height.bin has it, for genesis_globe --drawn.
async function packed(z, w) {
  const n = z.length, raw = new Uint8Array(2 * n); for (let i = 0, last = 0; i < n; i++) { if (i % w === 0) last = 0; const v = Math.max(-32768, Math.min(32767, Math.round(z[i] > 0 ? Math.max(z[i] / 2, 1) : z[i] / 8))), d = (v - last) << 16 >> 16, q = (d << 1 ^ d >> 15) & 65535; last = v; raw[i] = q & 255; raw[n + i] = q >> 8; }
  return new Uint8Array(await new Response(new Blob([raw]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());
}
const planet = m => JSON.stringify({ exoplanet: m.ground, ...m.size, ...(m.globe && { globe: m.globe }) });
async function globe(m, width, relief = '') {      // the files of examples/Globe.cpp in /globe
  const M = await load('surface-core', 'GenesisSurface'), F = M.FS; if (!F.analyzePath('/globe').exists) F.mkdir('/globe'); for (const n of F.readdir('/globe')) if (n[0] !== '.') F.unlink('/globe/' + n); if (relief) F.writeFile('/relief.bin', relief);
  const lost = M.ccall('genesis_globe_run', 'string', ['string', 'string', 'string', 'string'], [planet(m), String(m.seed), String(width), relief ? '/relief.bin' : '']); if (lost) throw new Error(lost); return F;
}
let plates = null, still = null;      // of the planet whose past is worked out; still: its relief of today, 512 x 256, where nothing moves
async function shift(m) {
  if (!self.GenesisDrift) importScripts('drift.js'); const w = m.width, z = await heights(m.height, w), D = GenesisDrift, k = w / D.W; still = new Float32Array(D.W * D.H); for (let y = 0, i = 0; y < D.H; y++) for (let x = 0; x < D.W; x++, i++) { let s = 0; for (let b = 0; b < k; b++) for (let a = 0; a < k; a++) s += z[(y * k + b) * w + x * k + a]; still[i] = s / (k * k); }
  plates = m.drift ? D.make({ ...m.drift, z, w, h: w / 2 }) : null; return plates && { n: plates.n, id: plates.id, ages: plates.ages, turns: plates.turns };
}
async function paint(m) {
  const D = GenesisDrift, world = plates ? plates.world(m.paint.t) : { high: still, at: null }; let { info, maps } = m;      // maps: the ground is there already, only its cover changes
  if (!maps) {
    const F = await globe(m, D.W, await packed(world.high.map(h => h - m.paint.level), D.W));
    const open = async n => { const b = await createImageBitmap(new Blob([F.readFile('/globe/' + n)]), { colorSpaceConversion: 'none' }), c = new OffscreenCanvas(b.width, b.height), x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(b, 0, 0); return { w: b.width, h: b.height, data: x.getImageData(0, 0, b.width, b.height).data }; };
    info = JSON.parse(F.readFile('/globe/globe.json', { encoding: 'utf8' })); const [life, clouds, ground] = await Promise.all(['life.jpg', 'clouds.jpg', 'ground.jpg'].map(open)); maps = { life, clouds, ground };
  }
  const { data, w, h } = D.cell(world, maps); if (m.paint.cover) { if (!self.GenesisRemade) importScripts('remade.js'); GenesisRemade.cover(data, w, h, world.high.map(v => v - m.paint.level), m.paint.cover); }
  return { info, pixels: await new Response(new Blob([data]).stream().pipeThrough(new CompressionStream('deflate'))).blob() };
}
let turn = 0;
async function follow(q, orbits) {
  const me = ++turn, it = GenesisOrbits.future(q, { orbits }); let told = 0;
  const began = performance.now(), over = () => it.fate === 'breaks' || it.fate === 'shaken' && performance.now() - began > 15e3;      // after a close meeting: what comes of it
  for (;;) {
    it.run(40); if (me !== turn) return; const now = performance.now();
    if (it.done || over() || now - told > 250) { told = now; postMessage({ future: true, years: it.years, goal: it.goal / 365.25, fate: it.fate, events: it.events.slice(0, 40), done: it.done || over() }); }
    if (it.done || over()) return;
    await new Promise(r => setTimeout(r, 4));      // questions about the climate go first
  }
}
onmessage = async e => {
  const m = e.data; if (m.future) { follow(m.future, m.orbits).catch(x => postMessage({ future: true, error: String(x.message || x) })); return; } if (m.stop) { turn++; return; }
  try {
    if (m.ask) { const M = await load('model-core', 'GenesisModel'), reply = JSON.parse(M.ccall('genesis_ask', 'string', ['string'], [JSON.stringify(m.ask)])); if (reply.error) throw new Error(reply.error); postMessage({ id: m.id, reply }); return; }
    if (m.height) { const drift = await shift(m); postMessage({ id: m.id, drift }); return; }
    if (m.paint) { postMessage({ id: m.id, ...await paint(m) }); return; }
    const F = await globe(m, m.width);
    const files = {}; for (const n of F.readdir('/globe')) if (/\.(bin|jpg)$/.test(n)) files[n] = F.readFile('/globe/' + n).slice();
    const info = JSON.parse(F.readFile('/globe/globe.json', { encoding: 'utf8' })), z = await heights(files['height.bin'], info.width), spot = shore(z, info.width);
    try { info.grottos = GenesisPlaces.of(info, z, info.width, await white(files)); } catch (x) { console.warn('places: ' + x.message); }
    try { files['face.jpg'] = await face(files, info, z); } catch (_) { delete files['face.jpg']; }      // an old browser: the small ball stays plain
    postMessage({ id: m.id, info, spot, files }, Object.values(files).map(f => f.buffer));
  } catch (x) { postMessage({ id: m.id, error: String(x && x.message || x) }); }
};
