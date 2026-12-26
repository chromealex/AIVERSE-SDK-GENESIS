// What the locks of fur on grown bodies cost in the whole scene (examples/world/Herd.h shag(), view.layer('fur')): the same picture with them and without, by turns, beside somebody of a grown people. Needs playwright.
//   node tools/bench/world_fur.mjs BUILD OUT.json [--rest SITE] [--card] [--phone] [--rounds 6] [--size 1600x1000] [--shots DIR] [--limit 300] [--planet life-verna] [--who a5] [--kind ID] [--only beside]
// BUILD: a whole site, or what examples/world/build.sh made; then --rest is a whole site for its maps and planets. The numbers of the planet get "grown" and "treefolk"; --kind: whom to stand beside, else that people; whether they wear fur is up to the planet, and without a lock in the picture the bench says so.
// Ends with 0: not over a tenth longer anywhere, 1: longer somewhere, 2: something did not measure.
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module'; import { arrive, layers, measure, open } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), rest = opt('--rest'), shots = opt('--shots'), limit = +opt('--limit', 300) * 1000, id = opt('--planet', 'life-verna'), who = opt('--who', 'a5'), kind = opt('--kind'), only = opt('--only'), [W, H] = opt('--size', card ? '1600x1000' : '320x200').split('x').map(Number);
const [build, out] = args; if (!out) { console.error('BUILD OUT.json'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const { chromium } = createRequire(process.cwd() + '/')('playwright'), result = { build: path.basename(path.resolve(build)), card, phone, size: `${W}x${H}`, planet: id, who, places: [] }, mid = a => [...a].sort((x, y) => x - y)[a.length >> 1]; let bad = false, slow = false, side;
const FOLK = 'Народ этой земли';      // their name in examples/world/Descended.h
const VIEWS = { far: { distance: 30, tilt: 78 }, near: { distance: 10, tilt: 76 }, beside: { distance: 3, tilt: 70 } };
try {
  side = await open(chromium, layers(build, rest ? layers(rest, []) : []), { card, phone, W, H });
  result.renderer = await side.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
  // The locks grow on what is loaded after they were asked for.
  result.kinds = await side.do(async ([id, who, FOLK]) => { view.layer('fur', true); const { systems } = await (await fetch('alien/systems.json')).json(), s = systems.find(s => s.planets.some(p => p.id === id)); if (!s) throw new Error('no planet ' + id); const p = s.planets.find(p => p.id === id); p.animals = true; Object.assign(p.numbers, { who, grown: true, treefolk: true }); await view.system(s); await view.show(id, false);
    for (let i = 0; i < 1200 && view.state().body !== id; i++) await new Promise(r => setTimeout(r, 100)); if (view.state().body !== id) throw new Error('nobody comes to ' + id);
    for (let i = 0; i < 300; i++) { if (view.settled) await view.settled(); const t = view.living && view.living.table.planets[id]; if (t && t.kinds.some(k => k.name === FOLK)) return t.kinds.map(k => ({ id: k.id || k.file, name: k.name, folk: !!k.folk })); await new Promise(r => setTimeout(r, 1000)); } throw new Error('no grown people on ' + id + ': ' + ((view.living && view.living.table.planets[id] || { kinds: [] }).kinds.map(k => k.name).slice(0, 5).join(', '))); }, [id, who, FOLK]);
  const herd = result.kind = kind || result.kinds.find(k => k.name === FOLK).id;
  for (const [name, go] of Object.entries(VIEWS).filter(([n]) => !only || only.split(',').includes(n))) {
    const row = { name }; result.places.push(row);
    try {
      await arrive(side, { clear: true, herd, go: { body: id, lat: 10, lon: 20, ...go } }, limit);
      const layer = async on => { await side.do(on => view.layer('fur', on), on); await measure(side, 12); }, f = { on: [], off: [] }, small = {};
      for (const k of ['off', 'on']) { await layer(k === 'on'); small[k] = await side.shot(shots && path.join(shots, `fur-${name}-${k}.jpg`)); } row.differs = +(small.on.reduce((s, x, i) => s + Math.abs(x - small.off[i]), 0) / small.on.length).toFixed(2);
      const n = card ? 12 * Math.min(10, Math.max(1, Math.round(4000 / 12 / mid((await measure(side, 12)).f.map(x => x[0]))))) : 6;
      for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['off', 'on'] : ['on', 'off']) { await layer(k === 'on'); const m = await measure(side, n); f[k].push(...m.f.map(x => x[0])); row[k] = { size: m.size, draws: m.draws, kTris: m.kTris }; }
      for (const k of ['on', 'off']) Object.assign(row[k], { ms: +mid(f[k]).toFixed(1), late: +[...f[k]].sort((a, b) => a - b)[Math.floor(f[k].length * .95)].toFixed(1) }); row.longer = +(100 * (row.on.ms / row.off.ms - 1)).toFixed(1); slow ||= row.longer > 10;
      if (row.on.size !== row.off.size) throw new Error(`not one size of picture: ${row.on.size} with fur, ${row.off.size} without`);
      row.locks = row.on.kTris > row.off.kTris;
    } catch (e) { bad = true; row.error = e.message.split('\n')[0].slice(0, 200); }
    fs.writeFileSync(out, JSON.stringify(result, null, 1)); console.log(`${name}${row.error ? `: ${row.error}` : ''}${row.longer === undefined ? '' : `: ${row.on.ms} ms with fur (one of twenty over ${row.on.late}, ${row.on.kTris} thousand triangles), ${row.off.ms} without (${row.off.kTris}), ${row.longer} % longer${row.locks ? '' : ', no lock is in the picture'}`}`);
  }
  if (!result.places.some(p => p.locks)) throw new Error('no lock is in any picture');
  if (side.errors.length) throw new Error(side.errors[0]);
} catch (e) { bad = true; result.error = e.message.split('\n')[0].slice(0, 200); console.log(result.error); }
if (side) await side.close(); fs.writeFileSync(out, JSON.stringify(result, null, 1));
console.log(`${result.renderer}, ${result.size}${phone ? ', settings of a telephone' : ''}`); process.exit(bad ? 2 : slow ? 1 : 0);
