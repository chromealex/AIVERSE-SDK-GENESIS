// What a whole city costs: seconds until all its houses are there, memory, and a picture with them and without them. Needs playwright.
//   node tools/bench/world_city.mjs BUILD OUT.json [--city PLANET=FILE ...] [--card] [--phone] [--rounds 6] [--size 390x700] [--shots DIR] [--year 0]
// BUILD: what examples/world/build.sh made. --city PLANET=FILE: a planet of examples/site/alien/systems.json and the houses of its people, a file of Found.h with a place of its own, .br: packed. Without it the two in cities/, of Nox and Aera.
// --card: the installed Chrome on the real card; without it SwiftShader draws, and only the difference with and without houses means something. --phone: the light settings of a phone, on whatever machine this is.
// Ends with 0: measured, 1: a picture with the city takes over 1/30 s on a card, or the city takes more than 60 MB of the engine, 2: something did not measure.
// The clock, the turns and the rounds are those of world_release.mjs: houses on, off, off, on, so whoever else uses the machine disturbs both.
import fs from 'node:fs'; import path from 'node:path'; import { brotliDecompressSync } from 'node:zlib'; import { createRequire } from 'node:module'; import { arrive, compare, layers, measure, open, price } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), shots = opt('--shots'), year = +opt('--year', 0), limit = +opt('--limit', 600) * 1000, [W, H] = opt('--size', phone ? '390x700' : card ? '1600x1000' : '640x400').split('x').map(Number), cities = []; for (let c; (c = opt('--city'));) cities.push(c.split('='));
const stock = new URL('cities/', import.meta.url).pathname; if (!cities.length) cities.push(...['life-nox', 'life-aera'].map(id => [id, `${stock}${id}.bin.br`]));
const [build, out] = args; if (!out) { console.error('BUILD OUT.json'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const { chromium } = createRequire(process.cwd() + '/')('playwright'), here = new URL('../../examples/', import.meta.url).pathname, mean = a => a.reduce((s, x) => s + x, 0) / a.length;
// From above, from its edge, and from a street: metres of the eye from where it looks, degrees from straight down.
const VIEWS = { 'сверху': { distance: 1000, tilt: 62, heading: 160 }, 'с края': { distance: 300, tilt: 78, heading: 160 }, 'с улицы': { distance: 40, tilt: 85, heading: 200 } }, SEEN = 2;      // SEEN: how much the houses must change the picture, of 255, or they are not in it
const result = { build: path.basename(path.resolve(build)), card, phone, size: `${W}x${H}`, places: [] }; let slow = false, bad = false;

// `city`: the ground the city was laid out on (world.js). The numbers go through the page's own JSON, as they do for a visitor.
const come = (side, id) => side.do(async id => { const { systems } = await (await fetch('alien/systems.json')).json(), s = systems.find(s => s.planets.some(p => p.id === id)); if (!s) throw new Error('no planet ' + id); s.planets.find(p => p.id === id).city = true; await view.system(s); await view.show(id, false); for (let i = 0; i < 1200 && view.state().body !== id; i++) await new Promise(r => setTimeout(r, 100)); if (view.state().body !== id) throw new Error('nobody comes to ' + id); }, id);
/// What the ground alone takes there, megabytes of the engine by view: a page of its own, for its memory never shrinks.
const bare = async (id, town) => { const side = await open(chromium, layers(build, [[path.join(here, 'site'), ''], [here, '']]), { card, phone, W, H }), o = {}; try { await come(side, id); for (const [name, v] of Object.entries(VIEWS)) { await arrive(side, { clear: true, go: { body: id, lat: town.lat, lon: town.lon, ...v } }, limit); await measure(side, 12); o[name] = await side.do(() => view.memory().engine / 1e6); } } finally { await side.close(); } return o; };

for (const [id, file] of cities) {
  let at = null; const rows = [], side = await open(chromium, layers(build, [[path.join(here, 'site'), ''], [here, '']]), { card, phone, W, H });
  try {
    result.renderer = await side.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
    await come(side, id);
    const town = await side.do(async ([id, file, year]) => {
      const t = await view.folktown(id, { year, index: 0, way: -1, found: Uint8Array.from(atob(file), c => c.charCodeAt(0)) }); if (!t) return null; const from = performance.now(), c = window.city = { ready: 0, engine: 0 };
      let begun = false; c.watch = setInterval(() => { const n = view.townState().ready; begun ||= n < 1; c.engine = Math.max(c.engine, view.memory().engine / 1e6); if (begun && n >= 1 && !c.ready) c.ready = (performance.now() - from) / 1000; }, 100); return t;
    }, [id, (file.endsWith('.br') ? brotliDecompressSync(fs.readFileSync(file)) : fs.readFileSync(file)).toString('base64'), year]); if (!town) throw new Error('no city'); at = town;
    for (const [name, view_] of Object.entries(VIEWS)) {
      const row = { name: `${id}, ${name}` }; result.places.push(row); rows.push(row);
      const there = { clear: true, go: { body: id, lat: town.lat, lon: town.lon, ...view_ } }, came = await arrive(side, there, limit); row.load = +(came.load / 1000).toFixed(1); row.share = came.share;
      // Without a card a picture takes seconds and the forms wait for pictures: they are asked for here until nothing is left.
      await side.do(async limit => { const B = __bench, from = Date.now(); B.free = false; while (!city.ready && Date.now() - from < limit) { await B.frames(1, () => view.turn(.01, 0)); await new Promise(r => setTimeout(r, 20)); } if (!city.ready) throw new Error(`only ${(view.townState().ready * 100).toFixed(0)} % of the forms are there`); }, limit);
      const layer = async on => { await side.do(on => { view.layer('abodes', on); view.layer('herd', on); }, on); await measure(side, 6); }, pictures = {}, f = { on: [], off: [] };      // six pictures draw every shadow anew
      for (const k of ['off', 'on']) { await layer(k === 'on'); pictures[k] = await side.shot(shots && path.join(shots, `${id}-${Object.keys(VIEWS).indexOf(name)}-${k}.jpg`)); } row.differs = +mean(pictures.on.map((x, i) => Math.abs(x - pictures.off[i]))).toFixed(1); if (row.differs < SEEN) throw new Error(`the city is not in the picture: ${row.differs} of 255`);
      const n = 12 * (card ? Math.min(10, Math.max(1, Math.round(4000 / 12 / mean((await measure(side, 12)).f.map(x => x[0]))))) : 1);
      for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['off', 'on'] : ['on', 'off']) { await layer(k === 'on'); const m = await measure(side, n); f[k].push(m.f.map(x => x[0])); row[k] = { draws: m.draws, kTris: m.kTris }; }
      const c = compare(f.off, f.on); row.on.ms = +price(f.on).toFixed(2); row.off.ms = +price(f.off).toFixed(2); row.by = +c.by.toFixed(1); row.spread = +c.spread.toFixed(1); await layer(true);
      Object.assign(row, await side.do(() => ({ ready: +city.ready.toFixed(1), engine: Math.round(city.engine), town: +(view.townState().bytes / 1e6).toFixed(1) }))); const { given, memory } = await side.weigh(); Object.assign(row, { given, memory }); if (side.errors.length) throw new Error(side.errors[0]);
      slow ||= card && row.on.ms > 1000 / 30; fs.writeFileSync(out, JSON.stringify(result, null, 1));
    }
  } catch (e) { bad = true; const why = e.message.split('\n')[0].slice(0, 200); result.places.push({ name: id, error: why }); console.log(`${id}: ${why}`); }
  await side.close();
  try { const grounds = at ? await bare(id, at) : {}; for (const row of rows) if (row.memory) { row.empty = Math.round(grounds[row.name.slice(id.length + 2)]); slow ||= row.engine - row.empty > 60; } } catch (e) { bad = true; console.log(`${id}: ${e.message.split('\n')[0].slice(0, 200)}`); }
  for (const row of rows) if (row.memory) console.log(`${row.name}: кадр ${row.on.ms} мс с домами, ${row.off.ms} без (${row.by} ± ${row.spread} %), команд ${row.on.draws}/${row.off.draws}, тысяч треугольников ${row.on.kTris}/${row.off.kTris}; готов за ${row.ready} с; движок ${row.empty} МБ без города, ${row.engine} с ним, дома на карте ${row.town} МБ, всего на карте ${row.given} МБ; картинка с домами отличается на ${row.differs}`);
  fs.writeFileSync(out, JSON.stringify(result, null, 1));
}
console.log(`${result.renderer}, ${result.size}${phone ? ', настройки телефона' : ''}`); process.exit(bad ? 2 : slow ? 1 : 0);
