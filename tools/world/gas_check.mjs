// Every gas planet of systems.json through gas.js: numbers must make sense, and Jupiter and Saturn must come out near what was measured.
//   node tools/world/gas_check.mjs [FOLDER]      FOLDER: ID.json and ID.bmp of each, for GAS=FOLDER genesis_giant_check
import { readFileSync, writeFileSync, mkdirSync } from 'fs'; import { createRequire } from 'module';
const here = new URL('../../examples/world/', import.meta.url), load = {}; new Function('module', readFileSync(new URL('gas.js', here), 'utf8'))(load);
const out = process.argv[2], sun = { kelvin: 5772 }, list = []; let bad = 0; if (out) mkdirSync(out, { recursive: true });
for (const s of JSON.parse(readFileSync(new URL('systems.json', here))).systems) for (const p of s.planets) if (p.gas) list.push([p, s.star]);
list.push([{ id: 'jupiter-computed', radiusEarth: 11.2, gas: { massEarth: 317.8, gravityG: 2.53, fluxEarth: .037, teqK: 110, locked: false, hours: 9.9 } }, sun, 166, .75], [{ id: 'saturn-computed', radiusEarth: 9.4, gas: { massEarth: 95.2, gravityG: 1.065, fluxEarth: .011, teqK: 81, locked: false, hours: 10.7 } }, sun, 135, 1.8]);
function bmp({ width: w, height: h, rgba }) {
  const b = Buffer.alloc(54 + w * h * 3); b.write('BM'); b.writeUInt32LE(b.length, 2); b.writeUInt32LE(54, 10); b.writeUInt32LE(40, 14); b.writeInt32LE(w, 18); b.writeInt32LE(h, 22); b.writeUInt16LE(1, 26); b.writeUInt16LE(24, 28);
  for (let y = 0, o = 54; y < h; y++) for (let x = 0; x < w; x++, o += 3) { const i = ((h - 1 - y) * w + x) * 4; b[o] = rgba[i + 2]; b[o + 1] = rgba[i + 1]; b[o + 2] = rgba[i]; } return b;
}
const need = (id, ok, what) => { if (!ok) { bad++; console.log('  WRONG ' + id + ': ' + what); } };
for (const [p, star, kelvin, base] of list) {
  const { map, ...q } = load.exports.of(p, star), g = q.giant, T = g.profile.find(r => r[0] >= 1)[1], l = g.layers;
  console.log(p.id.padEnd(18), Math.round(T) + ' K at 1 bar', q.notes.scaleKm + ' km', l.map(d => `${d.en} ${d.topBar.toPrecision(2)}..${d.baseBar.toPrecision(2)}`).join(', '));
  need(p.id, JSON.stringify(q).indexOf('null', JSON.stringify(q).indexOf('detail')) < 0, 'not a number'); need(p.id, g.profile.every((r, i) => r[1] > 20 && (!i || r[0] > g.profile[i - 1][0] && r[1] >= g.profile[i - 1][1] - .1)), 'profile');
  need(p.id, l.length > 1 && l.length < 6 && l.every((d, i) => d.topBar < d.baseBar && (!i || d.topBar >= l[i - 1].topBar)), 'decks'); need(p.id, l.every(d => d.basis === 'computed'), 'label');
  if (kelvin) { const a = l.find(d => d.en === 'Ammonia clouds'); need(p.id, Math.abs(T / kelvin - 1) < .15, 'temperature'); need(p.id, a && a.baseBar / base < 2 && base / a.baseBar < 2, 'ammonia'); }
  if (out) { writeFileSync(`${out}/${p.id}.json`, JSON.stringify({ ...q, radiusKm: p.radiusEarth * 6371 })); writeFileSync(`${out}/${p.id}.bmp`, bmp(map)); }
}
console.log(bad ? bad + ' wrong' : list.length + ' planets fine'); process.exit(bad ? 1 : 0);
