// The search for houses in a real browser: how long it takes on so many cores, whether pictures go on meanwhile, and whether the houses are the same to the bit however many cores there are.
//   node tools/world/homes.mjs FOLDER PLANETS.json 'life-vihor:-3500,life-aera:1500' [--webkit] [--counts 1,3] [--tries 3] [--trials 600]
// FOLDER: where build.sh put the viewer, or only homes.js, homes.wasm. PLANETS: a systems.json with their numbers. --webkit: the engine of Safari, by WebKitWebDriver (webkit2gtk-driver; under xvfb-run without a screen).
import { createRequire } from 'node:module'; import { spawn } from 'node:child_process'; import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const args = process.argv.slice(2), given = (name, or) => { const i = args.indexOf('--' + name); return i < 0 ? or : args.splice(i, 2)[1]; }, flag = name => { const i = args.indexOf('--' + name); return i >= 0 && !!args.splice(i, 1); };
const webkit = flag('webkit'), counts = given('counts', '1,3').split(',').map(Number), tries = +given('tries', 3), trials = +given('trials', 600), [folder, planets, places] = args, src = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../examples/world');
const all = JSON.parse(fs.readFileSync(planets, 'utf8')).systems.flatMap(s => s.planets), asked = places.split(',').map(s => { const [id, year] = s.split(':'), p = all.find(p => p.id === id); if (!p || !p.numbers) throw new Error('no such planet: ' + id); return { id, numbers: JSON.stringify(p.numbers), year: +year }; });
const mime = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html' }, page = `<!doctype html><title>homes</title><canvas id=c width=600 height=300></canvas><script src="homes-pool.js"></script>`;
const server = http.createServer((q, a) => { const f = q.url.split('?')[0].slice(1); if (!f) return a.writeHead(200, { 'content-type': 'text/html' }).end(page); const at = [src, folder].map(d => path.join(d, path.basename(f))).find(p => fs.existsSync(p)); if (!at) return a.writeHead(404).end(); a.writeHead(200, { 'content-type': mime[path.extname(at)] || 'application/octet-stream' }).end(fs.readFileSync(at)); });
await new Promise(ok => server.listen(0, '127.0.0.1', ok)); const url = `http://127.0.0.1:${server.address().port}/`;
// Runs in the page. Every count begins with an empty store, so nothing is taken from the one before.
const run = async (asked, count, tries, trials) => {
  await new Promise(ok => { const q = indexedDB.deleteDatabase('genesis.homes'); q.onsuccess = q.onerror = q.onblocked = ok; }); const wasm = await WebAssembly.compileStreaming(fetch('homes.wasm')), pool = GenesisHomesPool({ wasm, count: count || undefined, tries, trials }), from = performance.now();
  const c = document.getElementById('c').getContext('2d'); let last = 0, worst = 0, frames = 0, on = true; const gaps = [], draw = t => { if (last) { gaps.push(t - last); worst = Math.max(worst, t - last); } last = t; ++frames; c.fillRect(Math.random() * 600, Math.random() * 300, 9, 9); if (on) requestAnimationFrame(draw); }; requestAnimationFrame(draw);
  const hash = b => { let h = 0xcbf29ce484222325n; for (const x of b) h = (h ^ BigInt(x)) * 0x100000001b3n & 0xffffffffffffffffn; return h.toString(16).padStart(16, '0'); };
  const out = await Promise.all(asked.map(o => new Promise(ok => { const r = { id: o.id, year: o.year }; pool.ask({ numbers: o.numbers, who: 'test', year: o.year }, m => { const t = (performance.now() - from) / 1000; if (m.plot) r.plot ??= t; if (m.houses) { r.first ??= t; if (m.stage !== 'early') r.whole ??= t; } if (['done', 'none', 'nobody'].includes(m.stage)) ok({ ...r, stage: m.stage, why: m.why, done: t, bytes: m.houses ? m.houses.length : 0, hash: m.houses ? hash(m.houses) : '' }); }); })));
  on = false; const took = (performance.now() - from) / 1000; await new Promise(ok => setTimeout(ok, 500)); const rows = await new Promise(ok => { const q = indexedDB.open('genesis.homes'); q.onsuccess = () => { const b = q.result, g = b.transaction('homes').objectStore('homes').getAll(); g.onsuccess = () => { b.close(); ok(g.result); }; }; q.onerror = () => ok([]); });
  const forms = rows.flatMap(r => r.tries.sort((a, b) => a.k - b.k).map(t => `${r.key.split('.').slice(3).join('.')} #${t.k} ${Math.round(t.found)} h ${t.house ? t.house.length + ' bytes ' + hash(t.house) : 'none'}`)); pool.close(); gaps.sort((a, b) => a - b); return { count: pool.count, heap: pool.heap / 1048576, seconds: took, forms, worst, usual: gaps[gaps.length >> 1], frames, out };
};
let close, go;
if (webkit) {
  const port = 4500 + process.pid % 1000, w = spawn('WebKitWebDriver', ['--port=' + port], { stdio: 'inherit' }), ask = async (way, body, method = 'POST') => { const r = await (await fetch(`http://127.0.0.1:${port}/session${way}`, { method, body: body && JSON.stringify(body) })).json(); if (r.value && r.value.error) throw new Error(r.value.message); return r.value; };
  for (let k = 0; ; k++) try { await fetch(`http://127.0.0.1:${port}/status`); break; } catch (e) { if (k > 50) throw e; await new Promise(ok => setTimeout(ok, 100)); }
  const s = '/' + (await ask('', { capabilities: { alwaysMatch: { 'webkitgtk:browserOptions': { binary: process.env.MINIBROWSER || '/usr/lib/x86_64-linux-gnu/webkit2gtk-4.1/MiniBrowser', args: ['--automation'] } } } })).sessionId;
  await ask(s + '/timeouts', { script: 3600000 }); await ask(s + '/url', { url });
  go = async (...a) => { await ask(s + '/execute/sync', { script: `window.told = null; (${run})(...arguments).then(r => told = r, e => told = { why: String(e) });`, args: a }); for (;;) { await new Promise(ok => setTimeout(ok, 500)); const r = await ask(s + '/execute/sync', { script: 'return window.told', args: [] }); if (r) return r; } }; close = async () => { await ask(s, null, 'DELETE').catch(() => {}); w.kill(); };
} else {
  const { chromium } = createRequire(import.meta.url)('playwright'), b = await chromium.launch(), p = await b.newPage(); p.on('console', m => console.log(m.text())); await p.goto(url); go = (...a) => p.evaluate(`(${run})(...${JSON.stringify(a)})`); close = () => b.close();
}
let bad = false, before = null; try {
  for (const count of counts) {
    const r = await go(asked, count, tries, trials); if (r.why) throw new Error(r.why); console.log(`${webkit ? 'WebKit' : 'Chromium'}, ${r.count} cores: ${r.seconds.toFixed(1)} s, ${r.heap.toFixed(0)} MB each; a picture every ${r.usual?.toFixed(0)} ms, the longest ${r.worst.toFixed(0)}`);
    for (const o of r.out) console.log(`  ${o.id} ${o.year}: ground ${o.plot?.toFixed(1)} s, a house ${o.first?.toFixed(1)}, a try over ${o.whole?.toFixed(1)}, all ${o.done.toFixed(1)}; ${o.stage}, ${o.bytes} bytes, ${o.hash}${o.why ? ', ' + o.why : ''}`);
    for (const f of r.forms) console.log('    ' + f);
    const now = r.out.map(o => o.hash).join(); if (before !== null && now !== before || r.out.some(o => o.stage !== 'done')) bad = true; before = now;
  }
} finally { await close(); server.close(); }
console.log(bad ? 'FAIL: not the same houses, or none' : 'the same houses each time'); process.exit(bad ? 1 : 0);
