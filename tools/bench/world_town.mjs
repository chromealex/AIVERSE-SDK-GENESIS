// What the settlement of the button «Посёлок» costs whoever flies there (examples/site/towns.js, view.folktown() of world.js): pictures and jerks while its houses are looked for in the background, seconds
// until each step of them, then a picture beside it with the houses and without, and memory. Needs playwright. The clock, the turns and the rounds are those of world_release.mjs.
//   node tools/bench/world_town.mjs BUILD OUT.json [--rest SITE] [--planets life-vihor,life-aera] [--card] [--phone] [--rounds 6] [--size 1600x1000] [--shots DIR] [--limit 300] [--who ''] [--parts]
// BUILD: a whole site, or what examples/world/build.sh made; then --rest is a whole site for its maps and planets.
// --who: with the search for houses of their own in the background (homes-pool.js), '' for the first people of the planet; the button does without.
// --parts: only what a picture beside the houses is made of, without the rides before it: without the houses, without who lives there, and each with a quarter of the pixels. What goes down with the pixels is colouring, the rest is
// geometry, shadows and the processor.
// Ends with 0: may go out, 1: beside the houses less than 30 pictures a second on a card, or over a tenth of a second between two pictures more often than before the search, 2: something did not measure.
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module'; import { arrive, layers, measure, open } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const parts = flag('--parts'), card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), rest = opt('--rest'), planets = opt('--planets', 'life-vihor,life-aera').split(','), shots = opt('--shots'), who = opt('--who', null), limit = +opt('--limit', 300) * 1000, [W, H] = opt('--size', card ? '1600x1000' : '320x200').split('x').map(Number);
const [build, out] = args; if (!out) { console.error('BUILD OUT.json'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const { chromium } = createRequire(process.cwd() + '/')('playwright'), result = { build: path.basename(path.resolve(build)), card, phone, size: `${W}x${H}`, places: [] }, mid = a => [...a].sort((x, y) => x - y)[a.length >> 1]; let bad = false, slow = false;

/// Real time between pictures while the page draws by itself and the camera turns, until `B.over` or for `ms`: what a visitor sees, no faster than the screen.
const ride = (side, ms) => side.do(ms => new Promise(ok => { const B = __bench, gaps = [], from = performance.now(); let last = from; B.over = false; B.free = true; const step = () => { const t = performance.now(); gaps.push(t - last); last = t; view.turn(.5, 0); if (B.over || t - from > ms) { B.free = false; ok(gaps.slice(1)); } else requestAnimationFrame(step); }; requestAnimationFrame(step); }), ms);
const said = g => { const s = [...g].sort((a, b) => a - b), at = q => +s[Math.min(s.length - 1, Math.floor(s.length * q))].toFixed(1); return { seconds: +(g.reduce((x, y) => x + y, 0) / 1000).toFixed(1), frames: g.length, mid: at(.5), late: at(.99), worst: at(1), jerks: g.filter(x => x > 100).length }; };

for (const id of planets) {
  const row = { name: id }; result.places.push(row); let side;
  try {
    side = await open(chromium, layers(build, rest ? layers(rest, []) : []), { card, phone, W, H });
    result.renderer = await side.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
    await side.do(async id => { const { systems } = await (await fetch('alien/systems.json')).json(), s = systems.find(s => s.planets.some(p => p.id === id)); if (!s) throw new Error('no planet ' + id); await view.system(s); await view.show(id, false); for (let i = 0; i < 1200 && view.state().body !== id; i++) await new Promise(r => setTimeout(r, 100)); if (view.state().body !== id) throw new Error('nobody comes to ' + id); }, id);
    // Where a visitor is while the houses are looked for: over the planet, everything loaded.
    await arrive(side, { clear: true, go: { body: id, lat: 10, lon: 20, distance: 20000, tilt: 60 } }, limit);
    // Somebody else's work passes: the same stretch is watched before the search and after it.
    const before = await ride(side, parts ? 300 : card ? 15000 : 30000); row.before = said(before); row.engine0 = await side.do(() => Math.round(view.memory().engine / 1e6));
    await side.do(([id, who]) => {
      const B = __bench, from = performance.now(), T = window.town = { steps: [] }, step = name => T.steps.push([name, +((performance.now() - from) / 1000).toFixed(1)]), end = () => setTimeout(() => { B.over = true; }, 3000); let sought = who === null, stood = false;
      const more = { year: 0 }; if (who !== null) Object.assign(more, { who, homes: m => { step(m.stage); if (m.stage === 'done' || m.stage === 'none' || m.stage === 'nobody') { sought = true; if (stood) end(); } } });
      view.folktown(id, more).then(async t => { T.town = t; step('answer'); if (!t) return void (B.over = true); while (view.townState().ready < 1) await new Promise(r => setTimeout(r, 100)); step('stands'); stood = true; if (sought) end(); }, e => { T.error = e.message; B.over = true; });
    }, [id, who]);
    const during = await ride(side, limit); row.during = said(during); const T = await side.do(() => ({ ...town })); row.steps = T.steps; if (T.error) throw new Error(T.error); if (!T.town || !T.town.people) throw new Error('nobody lives there');
    if (!T.steps.some(s => s[0] === 'stands') || who !== null && !T.steps.some(s => s[0] === 'done')) throw new Error(`the houses are not there in ${limit / 1000} s: ${T.steps.map(s => s.join(' ')).join(', ') || 'nothing'}`);
    // The view of the button.
    const t = T.town, big = t.people > 3000, go = { body: id, lat: t.lat, lon: t.lon, distance: t.tall ? 160 : big ? 170 : 72, tilt: t.tall ? 64 : big ? 52 : 66, heading: Number.isFinite(t.outlook) ? t.outlook : 335 }; row.people = t.people;
    const came = await arrive(side, { clear: true, go }, limit); row.load = +(came.load / 1000).toFixed(1);
    await side.do(async limit => { const B = __bench, from = Date.now(); B.free = false; while (view.townState().ready < 1 && Date.now() - from < limit) { await B.frames(1, () => view.turn(.01, 0)); await new Promise(r => setTimeout(r, 20)); } if (view.townState().ready < 1) throw new Error('not all forms are there'); }, limit);
    if (parts) {
      const set = (abodes, herd, sharp, bits) => side.do(([a, h, s, t]) => { view.layer('abodes', a); view.layer('herd', h); __bench.sharp = s; if (view.trial) view.trial(t); }, [abodes, herd, sharp, bits]), count = card ? 36 : 6, got = {}, can = await side.do(() => !!view.trial); row.parts = {};
      const ways = { whole: [true, true, 1, 0], 'no houses': [false, true, 1, 0], 'no beings': [true, false, 1, 0], 'whole, quarter': [true, true, .5, 0], 'no houses, quarter': [false, true, .5, 0], ...(can && { 'colour at once': [true, true, 1, 1], 'plain walls': [true, true, 1, 2], 'coarser houses': [true, true, 1, 4], 'no shadows': [true, true, 1, 8], 'no ground': [true, true, 1, 16], 'no glass': [true, true, 1, 32], 'no walls': [true, true, 1, 64] }) };
      for (let i = 0; i < rounds; i++) for (const k of i % 2 ? Object.keys(ways).reverse() : Object.keys(ways)) { await set(...ways[k]); await measure(side, 12); const m = await measure(side, count); (got[k] ||= []).push(...m.f.map(x => x[0])); row.parts[k] = { size: m.size, draws: m.draws, kTris: m.kTris }; }
      for (const k in ways) { row.parts[k].ms = +mid(got[k]).toFixed(1); console.log(`  ${k}: ${row.parts[k].ms} ms, ${row.parts[k].size}, ${row.parts[k].draws} draws, ${row.parts[k].kTris} thousand triangles`); }
      if (shots) { await set(true, true, 1, 0); await measure(side, 12); await side.shot(path.join(shots, `${id}-whole.jpg`)); } console.log(`${id}: ${row.people} people`); await side.close(); side = null; fs.writeFileSync(out, JSON.stringify(result, null, 1)); continue;
    }
    const layer = async on => { await side.do(on => view.layer('abodes', on), on); await measure(side, 12); }, f = { on: [], off: [] }, small = {};
    for (const k of ['off', 'on']) { await layer(k === 'on'); small[k] = await side.shot(shots && path.join(shots, `${id}-${k}.jpg`)); } row.differs = +(small.on.reduce((s, x, i) => s + Math.abs(x - small.off[i]), 0) / small.on.length).toFixed(1);
    const n = 12 * Math.min(10, Math.max(1, Math.round(4000 / 12 / mid((await measure(side, 12)).f.map(x => x[0])))));
    for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['off', 'on'] : ['on', 'off']) { await layer(k === 'on'); const m = await measure(side, n); f[k].push(...m.f.map(x => x[0])); row[k] = { draws: m.draws, kTris: m.kTris }; }
    for (const k of ['on', 'off']) Object.assign(row[k], { ms: +mid(f[k]).toFixed(1), late: +[...f[k]].sort((a, b) => a - b)[Math.floor(f[k].length * .95)].toFixed(1) }); await layer(true);
    row.after = said(await ride(side, card ? 10000 : 20000)); Object.assign(row, await side.do(() => { const s = view.townState(); return { engine: Math.round(view.memory().engine / 1e6), town: +(s.bytes / 1e6).toFixed(1) }; })); const { given, memory } = await side.weigh(); Object.assign(row, { given, memory }); if (side.errors.length) throw new Error(side.errors[0]);
    if (row.differs < 1) throw new Error(`the houses are not in the picture: ${row.differs} of 255`);
    slow ||= card && (row.on.ms > 1000 / 30 || row.during.jerks / row.during.seconds > row.before.jerks / row.before.seconds + .1);
  } catch (e) { bad = true; row.error = e.message.split('\n')[0].slice(0, 200); }
  if (side) await side.close(); fs.writeFileSync(out, JSON.stringify(result, null, 1));
  const g = q => q ? `обычно ${q.mid} мс, один из ста ${q.late}, самый долгий ${q.worst}, дольше 100 мс ${q.jerks} за ${q.seconds} с` : 'нет';
  console.log(`${id}${row.error ? `: ${row.error}` : ''}\n  до посёлка: ${g(row.before)}\n  пока строится: ${g(row.during)}\n  ступени, с: ${(row.steps || []).map(s => s.join(' ')).join(', ')}`);
  if (row.on) console.log(`  у посёлка (${row.people} жителей): кадр ${row.on.ms} мс с домами (5 % дольше ${row.on.late}), ${row.off.ms} без; команд ${row.on.draws}/${row.off.draws}, тысяч треугольников ${row.on.kTris}/${row.off.kTris}; движок ${row.engine0} МБ до, ${row.engine} там; дома на карте ${row.town} МБ, всего на карте ${row.given} МБ; картинка с домами отличается на ${row.differs}`);
}
console.log(`${result.renderer}, ${result.size}${phone ? ', настройки телефона' : ''}`); process.exit(bad ? 2 : slow ? 1 : 0);
