// What a picture of the common scene costs the processor, without a video card: every drawing call is counted and left out, all the rest is done as always.
//   node tools/bench/world_cpu.mjs SITE OUT.jsonl [places] [--slow 4] [--seconds 6] [--phone] [--size 1600x900] [--top 40] [--limit 90] [--env NAME=1,...] [--query '?packs=1'] [--calls] [--shots DIR] [--web URL] [--cache DIR]
//   node tools/bench/world_cpu.mjs --table A.jsonl B.jsonl
// SITE: what `PROFILE=ON examples/world/build.sh SITE` made: functions keep their names. What it does not hold (maps of planets) comes from the published site into --cache.
// --slow: the processor is held back so many times (a phone, an old laptop). A line for each place: ms of work a picture (middle, one in twenty, worst),
// drawing calls, other calls of the card, who was in the picture, and the functions it went to: `own` by themselves, `with` all they call.
// --env: the environment of the engine, --query: words of the address, for what the code switches by them. --calls: every call of the card is counted too, which itself takes time: the clock is then no use.
// --shots: draws for real, slowly, and leaves a picture of every place.
// The numbers belong to one machine: compare builds on the same one, one after the other.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import os from 'node:os'; import { createRequire } from 'node:module';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const lines = f => fs.readFileSync(f, 'utf8').split('\n').filter(l => l.startsWith('{')).map(l => JSON.parse(l));
if (flag('--table')) { const all = args.map(f => new Map(lines(f).map(r => [r.at, r]))); console.log(`| Место | ${args.map(f => path.basename(f, '.jsonl')).join(' | ')} |\n|---|${args.map(() => '---').join('|')}|`);
  for (const k of new Set(all.flatMap(m => [...m.keys()]))) console.log(`| ${k} | ${all.map(m => { const r = m.get(k); return !r ? '' : r.error || `${r.ms} мс (${r.p95}); рисований ${r.draws}, вызовов ${r.calls}; зверей ${r.beasts}`; }).join(' | ')} |`); process.exit(0); }
const slow = +opt('--slow', 1), seconds = +opt('--seconds', 6), phone = flag('--phone'), calls = flag('--calls'), shots = opt('--shots', ''), [W, H] = opt('--size', phone ? '412x915' : '1600x900').split('x').map(Number), top = +opt('--top', 40), limit = +opt('--limit', 90), web = opt('--web', 'https://chromealex.github.io/AIVERSE-SDK-GENESIS'), query = opt('--query', ''), envs = Object.fromEntries((opt('--env', '') || '').split(',').filter(Boolean).map(x => x.split('='))), cache = opt('--cache', path.join(os.tmpdir(), 'genesis-site')), [site, out, list] = args;
const on = (lat, lon, distance, tilt, more) => ({ body: 'earth', lat, lon, distance, tilt, ...more });
const PLACES = { savanna: on(-2.65, 37.25, 60, 80), serengeti: on(-2.33, 34.83, 120, 78), 'serengeti above': on(-2.33, 34.83, 900, 65), okavango: on(-19.3, 22.9, 60, 80), prairie: on(44.6, -110.5, 60, 80), forest: on(-3, -62, 60, 75), wood: on(48.6, 8.2, 40, 78), paris: on(48.8566, 2.3535, 60, 80), alps: on(46.55, 7.98, 1500, 65), orbit: { body: 'earth', distance: 0 }, walk: { walk: 'amboseli' } };

const TYPES = { html: 'text/html', js: 'text/javascript', json: 'application/json', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', wasm: 'application/wasm' }, coming = new Map();
const kept = async p => { const f = path.join(cache, p.replace(/[^\w./-]/g, '_')); if (fs.existsSync(f)) return fs.readFileSync(f); if (fs.existsSync(f + '.none')) return null; const r = await fetch(web + p).catch(() => null); if (!r || (!r.ok && r.status !== 404)) return null; fs.mkdirSync(path.dirname(f), { recursive: true }); if (!r.ok) { fs.writeFileSync(f + '.none', ''); return null; } const b = Buffer.from(await r.arrayBuffer()); fs.writeFileSync(f + '.part', b); fs.renameSync(f + '.part', f); return b; };
const server = http.createServer(async (q, r) => { const p = path.posix.normalize(decodeURIComponent(q.url.split('?')[0])).replace(/\/$/, '/index.html'), f = path.join(site, p); let b = null;
  if (fs.existsSync(f) && fs.statSync(f).isFile()) b = fs.readFileSync(f); else { if (!coming.has(p)) coming.set(p, kept(p).finally(() => coming.delete(p))); b = await coming.get(p); }
  if (b && p === '/engine.js' && Object.keys(envs).length) b = b.toString().replace('var ENV={}', 'var ENV=' + JSON.stringify(envs));
  if (!b) { r.statusCode = 404; return r.end(); } r.setHeader('content-type', TYPES[p.split('.').pop()] || 'application/octet-stream'); r.end(b); });
await new Promise(ok => server.listen(0, '127.0.0.1', ok));

// Before the page's own scripts: the clock of its pictures, and drawing left out.
const probe = `(() => { const G = WebGL2RenderingContext.prototype, C = window.__cpu = { draws: 0, calls: 0, ticks: [] }; Error.stackTraceLimit = 60;
  for (const k of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced', 'drawRangeElements']) { const f = G[k]; G[k] = function (...a) { C.draws++; if (C.by) C.who('draw'); if (${!!shots}) return f.apply(this, a); }; }
  // Who called: the nearest function of the scene itself under the engine's own, from the names in the stack.
  C.who = k => { const l = new Error().stack.split('\\n').slice(3).map(x => (x.match(/at (.*) \\(/) || [])[1] || '').filter(x => /genesis::world|World::/.test(x) && !/GLDevice|Program::/.test(x)); const w = (l[0] || 'engine').replace(/genesis::(world|planet)::|\\(anonymous namespace\\)::|aiverse::(gfx|render)::/g, '').replace(/\\(.*/, ''), o = C.by[w] = C.by[w] || { draws: 0, calls: 0, bytes: 0 }; k === 'draw' ? o.draws++ : o.calls++; };
  if (${calls}) for (const k of Object.getOwnPropertyNames(G)) { const d = Object.getOwnPropertyDescriptor(G, k); if (typeof d.value !== 'function' || k.startsWith('draw')) continue; const f = d.value; G[k] = function (...a) { C.calls++; if (C.by) C.who(k); return f.apply(this, a); }; }
  const raf = window.requestAnimationFrame.bind(window); window.requestAnimationFrame = f => raf(t => { const v = window.view, n = v && v.state().frames, a = performance.now(); f(t); if (v && v.state().frames !== n) C.ticks.push(performance.now() - a); }); })()`;
const { chromium } = createRequire(process.cwd() + '/')('playwright'), browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await browser.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: 1, ...(phone ? { hasTouch: true, isMobile: true } : {}) }), cdp = await page.context().newCDPSession(page); page.on('pageerror', e => console.log('!', e.message.slice(0, 300)));
await page.addInitScript(probe); await page.goto(`http://127.0.0.1:${server.address().port}/index.html${query}`); const sleep = ms => new Promise(r => setTimeout(r, ms));
await page.waitForFunction('window.view&&view.state', null, { timeout: 120000 }); await page.evaluate('view.sharp&&view.sharp(1),1'); await cdp.send('Profiler.enable'); await cdp.send('Profiler.setSamplingInterval', { interval: 250 });

// Time of every function of the profile: by itself, and with all it calls, each once however deep it comes back to itself.
const read = p => { const by = new Map(p.nodes.map(n => [n.id, n])), own = new Map(), all = new Map(), up = new Map(), t = new Map(); for (const n of p.nodes) for (const c of n.children || []) up.set(c, n.id);
  p.samples.forEach((s, i) => t.set(s, (t.get(s) || 0) + p.timeDeltas[i] / 1000)); const name = n => (n.callFrame.functionName || '?').replace(/genesis::world::|aiverse::render::|aiverse::gfx::|std::__2::/g, '').slice(0, 110);
  for (const [id, ms] of t) { const k = name(by.get(id)); own.set(k, (own.get(k) || 0) + ms); const seen = new Set(); for (let i = id; i !== undefined; i = up.get(i)) seen.add(name(by.get(i))); for (const q of seen) all.set(q, (all.get(q) || 0) + ms); } return { own, all }; };
for (const at of (list || Object.keys(PLACES).join()).split(',')) {
  const q = PLACES[at]; if (!q) { console.log('no such place: ' + at); continue; }
  try {
    await cdp.send('Emulation.setCPUThrottlingRate', { rate: 1 });
    if (q.walk) await page.evaluate(`fetch('walk/${q.walk}.json').then(r=>r.json()).then(w=>view.walk(w)).then(()=>1)`); else if (!q.distance) await page.evaluate(`view.show('${q.body}',false),1`); else await page.evaluate(`view.sunOver(${q.lat > 0 ? 10 : -10},${q.lon - 25}),view.go({...${JSON.stringify(q)},fly:false}),1`);
    const t0 = Date.now(); let s, loaded = 0; // First the place itself, then a look round, so that the ground on all sides is there.
    do { if (loaded) await page.evaluate('view.turn(.9,0),1'); await sleep(250); s = await page.evaluate('view.state()'); if (!loaded && s.share >= .98 && !s.flying && Date.now() - t0 > 1500) loaded = Date.now() - t0; } while ((!loaded || Date.now() - t0 < loaded + 6000) && Date.now() - t0 < limit * 1000); await sleep(2500); s = await page.evaluate('view.state()');
    await cdp.send('Emulation.setCPUThrottlingRate', { rate: slow }); await page.evaluate('window.__it=setInterval(()=>view.turn(.2,0),16),1'); await sleep(700); await page.evaluate('__cpu.ticks=[],__cpu.draws=__cpu.calls=0,1');
    await cdp.send('Profiler.start'); await sleep(seconds * 1000); const { profile } = await cdp.send('Profiler.stop'); const r = await page.evaluate('({ticks:__cpu.ticks,draws:__cpu.draws})'), n = Math.max(1, r.ticks.length), t = r.ticks.sort((a, b) => a - b), { own, all } = read(profile), list = m => Object.fromEntries([...m].filter(([k]) => !/^\((idle|program|root)\)$/.test(k)).sort((a, b) => b[1] - a[1]).slice(0, top).map(([k, ms]) => [k, +(ms / n).toFixed(3)]));
    const c = await page.evaluate('__cpu.calls') / n; await page.evaluate('__cpu.by={},__cpu.ticks=[],1'); await sleep(1500); const by = await page.evaluate('(()=>{const n=Math.max(1,__cpu.ticks.length),b=__cpu.by;__cpu.by=null;return Object.entries(b).map(([k,o])=>[k,Math.round(o.draws/n),Math.round(o.calls/n)]).filter(x=>x[1]+x[2]>1).sort((x,y)=>y[1]+y[2]-x[1]-x[2])})()'); await page.evaluate('clearInterval(window.__it),1'); const beasts = await page.evaluate('view.herds?view.herds().reduce((s,h)=>s+h.count,0):-1').catch(() => -1);
    if (shots) { fs.mkdirSync(shots, { recursive: true }); await sleep(1500); await page.screenshot({ path: path.join(shots, at + '.png'), timeout: 120000 }); }
    const row = { at, ms: +t[n >> 1].toFixed(2), p95: +t[n * .95 | 0].toFixed(2), worst: +t[n - 1].toFixed(1), pictures: n, draws: Math.round(r.draws / n), calls: Math.round(c), beasts, share: +s.share.toFixed(2), altitude: Math.round(s.altitude), loaded: +(loaded / 1000).toFixed(1), slow, by, own: list(own), with: list(all) };
    fs.appendFileSync(out, JSON.stringify(row) + '\n'); const { own: _, with: __, by: ___, ...short } = row; console.log(JSON.stringify(short));
  } catch (e) { console.log(at, e.message.slice(0, 300)); fs.appendFileSync(out, JSON.stringify({ at, error: e.message.slice(0, 200) }) + '\n'); }
}
await browser.close(); server.close(); process.exit(0);
