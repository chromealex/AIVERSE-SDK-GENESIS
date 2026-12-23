// The animals of the Earth's past (examples/world/bygone.js, bygone.json): places of finds ride with their plates, a kind lives in its own millions of
// years and nowhere else, every kind has its model and says what is known and what is a guess. No browser: node tests/bygone.js [TABLE]
// TABLE: where to write the table of 67 million years ago, for world_fauna_past.
'use strict';
require('../examples/world/bygone.js');
const assert = require('assert'), fs = require('fs'), path = require('path'), { table, carried } = globalThis.GenesisBygone, dir = path.join(__dirname, '../examples/world/');
const list = JSON.parse(fs.readFileSync(dir + 'bygone.json', 'utf8')), W = 720, H = 360;
// Two plates: the west stays, the east is carried a quarter of a turn to the east round the axis; a strip between them belongs to nobody.
const at = new Uint8Array(W * H).fill(255); for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const lon = (x + .5) / 2 - 180; at[y * W + x] = lon < -1 ? 0 : lon > 1 ? 1 : 255; }
const drift = { plates: 2, id: { w: W, h: H, at }, turns: new Float32Array([0, 0, 0, 1, 0, Math.SQRT1_2, 0, Math.SQRT1_2]) }, close = (a, b) => assert(a && Math.hypot(a[0] - b[0], a[1] - b[1]) < 1e-4, a + ' is not ' + b);
close(carried(drift, 47, -106), [47, -106]); close(carried(drift, 10, 40), [10, 130]); close(carried(drift, 0, .2), [0, 90.2]);
assert.equal(carried(null, 47, -106), null); assert.equal(carried({ ...drift, id: { w: W, h: H, at: new Uint8Array(W * H).fill(255) } }, 10, 40), null, 'no plate, no place');
const when = ma => table(list, { id: 'earth', nowGyr: 4.57, state: { t: 4.57 - ma / 1000 }, drift }), names = ma => { const t = when(ma); return t ? t.planets.earth.kinds.map(k => k.id || k.file) : []; };
assert(names(67).includes('tyrannosaurus') && names(67).includes('triceratops')); assert(!names(67).includes('stegosaurus'), 'a hundred thousand centuries apart');
for (const ma of [0, 30, 65, 235, 260, 330, 500, 3000]) assert.equal(when(ma), null, ma + ' million years ago is empty in the list');
assert.equal(table(list, { id: 'mars', nowGyr: 4.57, state: { t: 4.503 }, drift }), null);
const now = when(67).planets.earth; assert(now.past && now.real); for (const k of now.kinds) for (const [s, n, w, e] of k.lands) assert(s < n && w < e && s >= -90 && n <= 90 && k.sites === undefined);
const seen = new Set();
for (const k of list.kinds) {
  const id = k.id || k.file; assert(!seen.has(id), id + ' twice'); seen.add(id);
  for (const w of ['name', 'latin', 'known', 'guess']) assert(k[w] && k[w].length > 3, id + ': no ' + w); assert(list.grounds[k.ground], id + ': ground');
  assert(k.ma[0] > k.ma[1] && k.ma[0] <= 300 && k.ma[1] >= 66, id + ': its time'); assert(k.speed > .4 && k.speed < 3 && k.length > 1 && k.length < 30 && k.tall > .4 && k.tall < 14, id + ': its size');
  for (const [la, lo, r, a = k.ma[0], b = k.ma[1]] of k.sites) assert(Math.abs(la) <= 90 && Math.abs(lo) <= 180 && r > 0 && r <= 6 && a > b && a <= k.ma[0] && b >= k.ma[1], id + ': a place of finds');
  for (const e of ['.glb.gz', '.webp', '.n.webp', '.m.webp']) assert(fs.existsSync(dir + 'bygone/' + k.file + e), k.file + e);
}
const empty = []; for (let ma = 214; ma > 66; ma--) if (!names(ma).length) empty.push(ma); assert.deepEqual(empty, [], 'somebody lives in every million years from the first herds to the last');
if (process.argv[2]) fs.writeFileSync(process.argv[2], JSON.stringify(when(67)));
console.log('bygone: ' + list.kinds.length + ' kinds');
