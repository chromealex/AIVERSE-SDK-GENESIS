// What the living cover round a village costs (src/Mat.h, examples/world/MatLayer.h, view.layer('mat')): the same picture with it and without, by turns, from four places. Needs playwright.
//   node tools/bench/world_mat.mjs BUILD OUT.json [--rest SITE] [--card] [--phone] [--rounds 6] [--size 1600x1000] [--shots DIR] [--limit 300] [--planet life-lethe] [--who v19] [--year -3000]
// BUILD: a whole site, or what examples/world/build.sh made; then --rest is a whole site for its maps and planets. The people is that of one visitor (examples/site/own.js): one mother to a house, so the
// cover comes out of the reckoning; the test world_township_hive_village holds them to it.
// Ends with 0: not over a tenth longer anywhere, 1: longer somewhere, 2: something did not measure.
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module'; import { arrive, layers, measure, open } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), rest = opt('--rest'), shots = opt('--shots'), limit = +opt('--limit', 300) * 1000, id = opt('--planet', 'life-lethe'), who = opt('--who', 'v19'), year = +opt('--year', -3000), [W, H] = opt('--size', card ? '1600x1000' : '320x200').split('x').map(Number);
const [build, out] = args; if (!out) { console.error('BUILD OUT.json'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const { chromium } = createRequire(process.cwd() + '/')('playwright'), result = { build: path.basename(path.resolve(build)), card, phone, size: `${W}x${H}`, planet: id, who, year, places: [] }, mid = a => [...a].sort((x, y) => x - y)[a.length >> 1]; let bad = false, slow = false, side;
const VIEWS = { above: { distance: 900, tilt: 50, heading: 20 }, edge: { distance: 190, tilt: 72, heading: 200 }, street: { distance: 60, tilt: 80, heading: 20 }, feet: { distance: 15, tilt: 60, heading: 200 } };
try {
  side = await open(chromium, layers(build, rest ? layers(rest, []) : []), { card, phone, W, H });
  result.renderer = await side.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
  await side.do(async ([id, who]) => { const { systems } = await (await fetch('alien/systems.json')).json(), s = systems.find(s => s.planets.some(p => p.id === id)); if (!s) throw new Error('no planet ' + id); Object.assign(s.planets.find(p => p.id === id).numbers, { who, upright: true, strange: true, lives: true }); await view.system(s); await view.show(id, false); for (let i = 0; i < 1200 && view.state().body !== id; i++) await new Promise(r => setTimeout(r, 100)); if (view.state().body !== id) throw new Error('nobody comes to ' + id); }, [id, who]);
  const town = result.town = await side.do(async ([id, year]) => { const t = await view.folktown(id, { year, index: 0 }); return t && { people: t.people, lat: t.lat, lon: t.lon }; }, [id, year]); if (!town || !town.people) throw new Error('nobody lives there');
  result.cover = await side.do(() => { const m = view.townMat(); return m && { any: m.any, net: m.net, reachM: m.reachM }; }); if (!result.cover || !result.cover.any) throw new Error('there is no cover there');
  for (const [name, go] of Object.entries(VIEWS)) {
    const row = { name }; result.places.push(row);
    try {
      await arrive(side, { clear: true, go: { body: id, lat: town.lat, lon: town.lon, ...go } }, limit);
      await side.do(async limit => { const B = __bench, from = performance.now(); B.free = false; while (view.townState().ready < 1 && performance.now() - from < limit) { await B.frames(1, () => view.turn(.01, 0)); await new Promise(r => setTimeout(r, 20)); } if (view.townState().ready < 1) throw new Error('not all houses are there'); }, limit);
      // A telephone draws a smaller picture while it is busy and lets it grow again step by step: both sides wait until it is whole, or they are not the same picture.
      if (phone && !await side.do(async () => { const v = window.view, B = window.__bench, full = () => v.canvas.width >= Math.floor(v.canvas.clientWidth * devicePixelRatio * Math.min(1, Math.sqrt(1.2e6 / (v.canvas.clientWidth * v.canvas.clientHeight * devicePixelRatio ** 2))) * B.sharp) - 2; B.free = false; v.sharp(B.sharp); B.skip = B.soft; for (let i = 0; i < 90 && !full(); i++) await B.frames(10, () => v.turn(.01, 0)); B.skip = false; return full(); })) throw new Error('the picture stays small');
      const layer = async on => { await side.do(on => view.layer('mat', on), on); await measure(side, 12); }, f = { on: [], off: [] }, small = {};
      for (const k of ['off', 'on']) { await layer(k === 'on'); small[k] = await side.shot(shots && path.join(shots, `mat-${name}-${k}.jpg`)); } row.differs = +(small.on.reduce((s, x, i) => s + Math.abs(x - small.off[i]), 0) / small.on.length).toFixed(1);
      const n = card ? 12 * Math.min(10, Math.max(1, Math.round(4000 / 12 / mid((await measure(side, 12)).f.map(x => x[0]))))) : 6;
      for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['off', 'on'] : ['on', 'off']) { await layer(k === 'on'); const m = await measure(side, n); f[k].push(...m.f.map(x => x[0])); row[k] = { size: m.size, draws: m.draws, kTris: m.kTris }; }
      for (const k of ['on', 'off']) Object.assign(row[k], { ms: +mid(f[k]).toFixed(1), late: +[...f[k]].sort((a, b) => a - b)[Math.floor(f[k].length * .95)].toFixed(1) }); await layer(true); row.longer = +(100 * (row.on.ms / row.off.ms - 1)).toFixed(1); slow ||= row.longer > 10;
      if (row.on.size !== row.off.size) throw new Error(`not one size of picture: ${row.on.size} with the cover, ${row.off.size} without`);
      if (row.differs < .5) throw new Error(`the cover is not in the picture: ${row.differs} of 255`);
    } catch (e) { bad = true; row.error = e.message.split('\n')[0].slice(0, 200); }
    fs.writeFileSync(out, JSON.stringify(result, null, 1)); console.log(`${name}${row.error ? `: ${row.error}` : ''}${row.longer === undefined ? '' : `: ${row.on.ms} ms with the cover (one of twenty over ${row.on.late}), ${row.off.ms} without, ${row.longer} % longer; the picture differs by ${row.differs}`}`);
  }
  if (side.errors.length) throw new Error(side.errors[0]);
} catch (e) { bad = true; result.error = e.message.split('\n')[0].slice(0, 200); console.log(result.error); }
if (side) await side.close(); fs.writeFileSync(out, JSON.stringify(result, null, 1));
console.log(`${result.renderer}, ${result.size}${phone ? ', settings of a telephone' : ''}`); process.exit(bad ? 2 : slow ? 1 : 0);
