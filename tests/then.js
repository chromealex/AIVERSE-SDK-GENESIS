// The ground of another age (examples/world/then.js): the files it writes read back as the viewer reads them, continents stand where their plates were
// carried, a frozen sea is ground to stand on. No browser: node tests/then.js
'use strict';
require('../examples/world/then.js');
const assert = require('assert'), { globe } = globalThis.GenesisThen, code = h => 255 * (Math.sign(h) * Math.sqrt(Math.abs(h) / 7000) + 1.00392) / 2;
async function heights(r) {      // as heights() of examples/atlas/time.js
  const raw = new Uint8Array(await r.relief.arrayBuffer()), w = r.info.width, h = w / 2, n = w * h, v = new Float32Array(n); assert.equal(raw.length, 2 * n);
  for (let y = 0, i = 0; y < h; y++) { let a = 0; for (let x = 0; x < w; x++, i++) { const q = raw[i] | raw[n + i] << 8; a = a + (q >> 1 ^ -(q & 1)) << 16 >> 16; v[i] = a > 0 ? a * 2 : a * 8; } }
  return { at: (lat, lon) => v[Math.floor((90 - lat) / 180 * h) * w + Math.floor((lon + 180) / 360 * w)], v };
}
const cell = [64, 32], N = 64 * 32, id = { w: 256, h: 128, at: new Uint8Array(256 * 128).fill(255) };
for (let y = 0; y < 128; y++) for (let x = 0; x < 256; x++) { const lat = 90 - (y + .5) * 180 / 128, lon = (x + .5) * 360 / 256 - 180; if (Math.abs(lat) < 20 && Math.abs(lon) < 20) id.at[y * 256 + x] = 0; }
const now = new Float32Array(N * 8); for (let i = 0; i < N; i++) { now[i * 8] = 200; now[i * 8 + 3] = code(1500); now[i * 8 + 4] = 128; }
const state = more => ({ t: 4.2, wet: 1, firn: 0, level: 0, warm: [-30, 30], stage: 'animals', climate: 'temperate', surfaceC: 15, pressurePa: 1e5, soil: [.2, .2, .2], rock: [.1, .1, .1], sand: [.3, .3, .3], leafC: [0, .1, 0], herbC: [0, .1, 0], ...more });
const parts = (s, more) => ({ state: state(s), nowGyr: 4.57, cell, now, z: { w: 256, h: 128, v: new Float32Array(256 * 128).fill(300) }, tone: { w: 64, h: 32, at: new Uint8Array(N).fill(128) }, globe: { name: 'Earth', pressurePa: 101325, seed: 1, air: {}, plants: { canopy: {}, ground: {} } },
  air: [1000, 8000, 1000, 1200, 1000, 1000, 1000], drift: { plates: 1, id, turns: new Float32Array([0, Math.SQRT1_2, 0, Math.SQRT1_2]), fine: new Float32Array(256 * 128), share: .06 }, ...more });
(async () => {
  let r = globe(parts(), 512), h = await heights(r);
  assert(h.at(0, 90) > 800 && h.at(0, 90) < 3500, 'the plate was carried a quarter of a turn: ' + h.at(0, 90)); assert(h.at(0, 0) < -3000, 'its place of today is sea bed'); assert(h.at(0, 109) > 0 && h.at(0, 112) < 0, 'its coast');
  assert.equal(r.info.sea, 'water'); assert(r.info.shares.ocean > .95 && r.info.shares.ocean < .97); assert(r.info.plants && r.info.clouds); assert(r.info.photo === false && r.info.relief === 'drawn', 'nothing of it is measured');
  assert.equal(r.pictures[0].blob.size, 256 * 128 * 3); let low = 1e9, top = -1e9; for (const v of h.v) { low = Math.min(low, v); top = Math.max(top, v); } assert(Math.abs(low - r.info.heightM[0]) < 9 && Math.abs(top - r.info.heightM[1]) < 3);
  h = await heights(globe(parts({ firn: 1 }), 512)); assert(h.at(0, 0) > 0, 'a frozen sea carries');
  r = globe(parts({ level: 500 }, { drift: null }), 512); h = await heights(r); assert(h.at(0, 0) < -150, 'the sea of Mars stands over its low plains: ' + h.at(0, 0));
  r = globe(parts({ wet: 0, level: 500 }, { drift: null }), 512); h = await heights(r); assert.equal(h.at(0, 0), 300); assert.equal(r.info.sea, 'none');
  // Where animals of that moment are found something grew for them, however dry the map; far from there nothing changes.
  const waste = Float32Array.from(now, (x, i) => i % 8 === 0 ? 0 : i % 8 === 6 ? 255 : x), covers = async r => { const b = new Uint8Array(await r.pictures[0].blob.arrayBuffer()), w = r.info.width / 2; return (lat, lon) => b.subarray((Math.floor((90 - lat) / 180 * w / 2) * w + Math.floor((lon + 180) / 360 * w)) * 3).subarray(0, 2); };
  let c = await covers(globe(parts({}, { now: waste }), 512)); assert.equal(c(0, 90)[1], 0, 'a desert');
  c = await covers(globe(parts({}, { now: waste, finds: [[0, 90, 6]] }), 512)); assert(c(0, 90)[0] > 10 && c(0, 90)[1] > 120, 'food at the finds'); assert.equal(c(0, 78)[1], 0, 'a desert further on'); assert.equal(c(0, 0)[1], 0, 'nothing on the sea bed');
  // The hills of today do not tear a low plain of then into islands; what is nearly today keeps them.
  const plain = Float32Array.from(now, (x, i) => i % 8 === 3 ? code(12) : x), hills = Float32Array.from({ length: 256 * 128 }, (_, i) => i % 3 ? 90 : -300), torn = async share => { const h = await heights(globe(parts({}, { now: plain, drift: { ...parts().drift, fine: hills, share } }), 512)); let n = 0; for (let la = -8; la <= 8; la++) for (let lo = 82; lo <= 98; lo++) n += h.at(la, lo) < 0; return n; };
  assert.equal(await torn(.3), 0, 'a whole plain'); assert(await torn(1) > 20, 'the valleys of today');
  console.log('then: ok');
})().catch(e => { console.error(e); process.exit(1); });
