// Giants of other stars (examples/world/gas.js): every one has a drawing of its own, its insides are near what Jupiter and Neptune have, and the scale of
// layers (examples/site/depths.js) has its words in every language.
//   node tests/gas_giants.js
'use strict';
const fs = require('fs'), path = require('path'), vm = require('vm'), root = path.join(__dirname, '..'), read = f => fs.readFileSync(path.join(root, f), 'utf8');
const Gas = require('../examples/world/gas.js'), must = (ok, what) => { if (!ok) { console.error('gas giants: ' + what); process.exit(1); } }, sun = { kelvin: 5772 };
const planet = (id, more = {}, radiusEarth = 11) => ({ id, radiusEarth, gas: { massEarth: 250, gravityG: 2, fluxEarth: .04, teqK: 115, locked: false, hours: null, ...more } });
// Bands along a meridian mean of the map, and the likeness of two of them, -1..1.
const bands = ({ width: w, height: h, rgba }) => { const o = []; for (let y = 0; y < h; y++) { let s = 0; for (let x = 0; x < w; x += 4) s += rgba[(y * w + x) * 4 + 1]; o.push(s); } const m = o.reduce((a, b) => a + b) / h; return o.map(v => v - m); };
const like = (a, b) => a.reduce((s, v, i) => s + v * b[i], 0) / Math.sqrt(a.reduce((s, v) => s + v * v, 0) * b.reduce((s, v) => s + v * v, 0));
const looks = 'abcdefghijkl'.split('').map(c => Gas.of(planet('same numbers ' + c), sun)), rows = looks.map(q => bands(q.map)); let sum = 0, n = 0;
for (let i = 0; i < rows.length; i++) for (let j = 0; j < i; j++) { const k = like(rows[i], rows[j]); must(k < .97, `planets ${i} and ${j} have the same bands, ${k.toFixed(2)}`); sum += Math.abs(k); n++; }
must(sum / n < .55, 'bands of planets with the same numbers are alike: ' + (sum / n).toFixed(2));
must(new Set(looks.map(q => q.seed)).size === looks.length && looks.every(q => q.seed > 0 && q.seed < 2 ** 24 && q.seed % 1024 === 0), 'seeds'); must(new Set(looks.map(q => q.notes.bands)).size > 3, 'numbers of bands');
must(new Set(looks.flatMap(q => q.spots.map(s => s.lat + ' ' + s.lon))).size >= looks.flatMap(q => q.spots).length - 12, 'storms at the same places');
for (const q of looks) { const { width: w, height: h, rgba } = q.map; must(w >= 512 && h >= 256 && rgba.length === w * h * 4, 'the map of the page'); must(q.spots.length <= 20 && q.spots.every(s => s.km[0] > 0 && s.tint.every(v => v >= 0 && v <= 1)), 'storms'); }
const again = Gas.of(planet('same numbers a'), sun); must(Buffer.compare(Buffer.from(again.map.rgba), Buffer.from(looks[0].map.rgba)) === 0, 'the same planet is drawn anew');
// Insides: a computed Jupiter against dive.json, and a light giant with a mantle of water.
const book = JSON.parse(read('examples/solar/dive.json')), J = Gas.of(planet('j', { massEarth: 317.8, gravityG: 2.53, fluxEarth: .037, teqK: 110, hours: 9.9 }, 11.2), sun).giant.inside, real = book.jupiter.inside;
must(Math.abs(J.metal - real.metal) < .05, 'where hydrogen turns to metal ' + J.metal); const c = J.rows[J.rows.length - 1], r = real.rows[real.rows.length - 1]; must(c[1] / r[1] > .6 && c[1] / r[1] < 1.6 && c[2] / r[2] > .5 && c[2] / r[2] < 2, 'the middle of Jupiter ' + c);
for (const s of JSON.parse(read('examples/world/systems.json')).systems) for (const p of s.planets) if (p.gas) {
  const g = Gas.of(p, s.star).giant, i = g.inside, l = i.layers; must(l[0].from === 1 && l[l.length - 1].to === 0 && l.every((q, k) => q.to < q.from && (!k || q.from === l[k - 1].to) && q.basis === 'computed'), p.id + ': layers of the inside');
  must(i.rows.every((q, k) => q[1] > g.endBar && (!k || q[0] < i.rows[k - 1][0] && q[1] > i.rows[k - 1][1] && q[2] >= i.rows[k - 1][2])), p.id + ': pressure inside'); must(g.layers.every(q => q.note), p.id + ': a cloud without words');
}
const need = new Set(), ours = /[А-Яа-яё]/; for (const k in book) if (book[k].layers) for (const l of [...book[k].layers, ...book[k].inside.layers]) for (const w of [l.name, l.note]) if (w) need.add(w);
for (const m of read('examples/world/gas.js').matchAll(/(?:ru|note|name): '([^']+)'/g)) if (ours.test(m[1])) need.add(m[1]); for (const m of read('examples/world/gas.js').matchAll(/ l\('([^']+)', '[^']+', '([^']+)'/g)) need.add(m[1]).add(m[2]);
for (const m of read('examples/site/depths.js').matchAll(/'([^'\n]+)'/g)) if (ours.test(m[1])) need.add(m[1]);
for (const f of fs.readdirSync(path.join(root, 'examples/atlas/lang'))) { const d = {}; vm.runInNewContext(read('examples/atlas/lang/' + f), { GENESIS_LANG: q => Object.assign(d, q) }); for (const w of need) must(d[w], f + ' has no words for: ' + w); }
console.log('gas giants ok: likeness ' + (sum / n).toFixed(2) + ', ' + need.size + ' words');
