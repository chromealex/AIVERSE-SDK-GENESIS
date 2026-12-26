// What the things of a household cost whoever looks at a house or stands in its room (src/Things.h, docs/things.md): one build, one settlement of eighteen houses with their things and without them, in turns.
//   node tools/bench/world_rooms.mjs BUILD OUT.json [--rest SITE] [--card] [--phone] [--rounds 6] [--size 1600x1000] [--shots DIR] [--limit 300]
// BUILD: a whole site, or what examples/world/build.sh made; then --rest is a whole site for its maps and planets. Needs playwright. The clock, the turns and the rounds are those of world_release.mjs.
// The settlement: rooms/vihor.bin.gz, houses the people of Vihor came to (world_found). Their things come last in the file, so without that end they are the same houses, empty.
// Two places: before a house, twelve metres off, and in its room. Things are drawn only from 14 m on, so both places have them.
// Ends with 0: things cost at most a tenth of the time and the memory, 1: they cost more, 2: something did not measure, or the things are not in the picture.
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib'; import { createRequire } from 'node:module'; import { arrive, compare, layers, measure, open, price } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), rest = opt('--rest'), shots = opt('--shots'), limit = +opt('--limit', 300) * 1000, [W, H] = opt('--size', card ? '1600x1000' : '480x300').split('x').map(Number), MOST = 10;      // percent things may cost
const [build, out] = args; if (!out) { console.error('BUILD OUT.json'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const { chromium } = createRequire(process.cwd() + '/')('playwright'), id = 'life-vihor', full = zlib.gunzipSync(fs.readFileSync(new URL('rooms/vihor.bin.gz', import.meta.url))), end = full.indexOf('HELD'); if (end < 0) throw new Error('no things in the file');
const files = { with: full.toString('base64'), without: full.subarray(0, end).toString('base64') };
// Metres east and north of the middle of the first house, which stands in the middle of the settlement.
const places = { house: { at: [0, 0], distance: 12, tilt: 72, heading: 20 }, room: { at: [-1.6, 2], distance: 3, tilt: 55, heading: 318 } };
const result = { build: path.basename(path.resolve(build)), card, phone, size: `${W}x${H}`, places: [] }; let bad = false, dear = false;

const seen = {}; for (const k of ['without', 'with']) {      // each on a page of its own, so memory is that of one of them
  const side = seen[k] = await open(chromium, layers(build, rest ? [[rest, '']] : []), { card, phone, W, H });
  try {
    side.town = await side.do(async ([id, file]) => {
      const { systems } = await (await fetch('alien/systems.json')).json(), s = systems.find(s => s.planets.some(p => p.id === id)); __bench.free = true; await view.system(s); await view.show(id, false); for (let i = 0; i < 1200 && view.state().body !== id; i++) await new Promise(r => setTimeout(r, 100)); if (view.state().body !== id) throw new Error('nobody comes to ' + id);
      const t = await view.folktown(id, { year: 0, found: Uint8Array.from(atob(file), c => c.charCodeAt(0)) }); if (!t) throw new Error('nobody lives there'); return { ...t, km: s.planets.find(p => p.id === id).numbers.radiusKm };
    }, [id, files[k]]);
  } catch (e) { bad = true; result.error = `${k}: ${e.message.split('\n')[0].slice(0, 200)}`; console.log(result.error); }
}
if (!bad) for (const [name, p] of Object.entries(places)) {
  const row = { name, with: { f: [] }, without: { f: [] } }; result.places.push(row);
  try {
    const small = {}; for (const k in seen) {
      const side = seen[k], t = side.town, degree = t.km * 1000 * Math.PI / 180, lat = t.lat + p.at[1] / degree, lon = t.lon + p.at[0] / degree / Math.cos(t.lat * Math.PI / 180);
      row[k].load = +((await arrive(side, { clear: true, go: { body: id, lat, lon, distance: p.distance, tilt: p.tilt, heading: p.heading }, sun: [lat + 30, lon - 40] }, limit)).load / 1000).toFixed(1);
      await side.do(async limit => { const B = __bench, from = Date.now(); B.free = false; while (view.townState().ready < 1 && Date.now() - from < limit) { await B.frames(1, () => view.turn(.01, 0)); await new Promise(r => setTimeout(r, 20)); } if (view.townState().ready < 1) throw new Error('not all forms are there'); }, limit);
      await measure(side, 12); small[k] = await side.shot(shots && path.join(shots, `${name}-${k}.jpg`));
    }
    row.differs = +(small.with.reduce((s, x, i) => s + Math.abs(x - small.without[i]), 0) / small.with.length).toFixed(2); const n = 12 * Math.min(10, Math.max(1, Math.round(4000 / 12 / price([(await measure(seen.with, 12)).f.map(x => x[0])]))));
    for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['with', 'without'] : ['without', 'with']) { const m = await measure(seen[k], n); row[k].f.push(m.f.map(x => x[0])); Object.assign(row[k], { draws: m.draws, kTris: m.kTris }); }
    Object.assign(row, compare(row.without.f, row.with.f)); for (const k in seen) { row[k].ms = +price(row[k].f).toFixed(1); delete row[k].f; const w = await seen[k].weigh(); row[k].given = w.given; row[k].town = +(await seen[k].do(() => view.townState().bytes / 1e6)).toFixed(1); if (seen[k].errors.length) throw new Error(seen[k].errors[0]); }
    if (name === 'room' && (row.with.kTris === row.without.kTris && row.with.draws === row.without.draws || row.differs < .2)) throw new Error(`the things are not in the picture: ${row.differs} of 255`);
    if (row.by - row.spread > MOST || row.with.given > row.without.given * (1 + MOST / 100) + 10) dear = true;
    console.log(`${name === 'room' ? 'в комнате' : 'у дома, 12 м'}: кадр ${row.without.ms} мс без вещей, ${row.with.ms} с вещами, ${row.by >= 0 ? '+' : '−'}${Math.abs(row.by).toFixed(0)} % ± ${row.spread.toFixed(0)}; команд ${row.without.draws}/${row.with.draws}, тысяч треугольников ${row.without.kTris}/${row.with.kTris}; на карте ${row.without.given}/${row.with.given} МБ; картинки отличаются на ${row.differs}`);
  } catch (e) { bad = true; row.error = e.message.split('\n')[0].slice(0, 200); console.log(`${name}: ${row.error}`); }
  fs.writeFileSync(out, JSON.stringify(result, null, 1));
}
result.renderer = await seen.with.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); }).catch(() => '');
for (const k in seen) await seen[k].close(); fs.writeFileSync(out, JSON.stringify(result, null, 1)); console.log(`${result.renderer}, ${result.size}${phone ? ', настройки телефона' : ''}`); process.exit(bad ? 2 : dear ? 1 : 0);
