// Flies into the hurricanes of the giants on a real video card (docs/hurricanes.md): pictures and frame times.
//   SITE=dir node tools/bench/hurricanes.mjs OUT
// SITE: what examples/world/build.sh made, with solar/ (examples/solar) beside the page. PW: a folder whose node_modules has playwright.
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module';
const require = createRequire((process.env.PW || process.cwd()) + '/'), { chromium } = require('playwright');
const root = path.resolve(process.env.SITE), out = process.argv[2] || 'out'; fs.mkdirSync(out, { recursive: true });
const T = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.webp': 'image/webp' };
const srv = http.createServer((q, r) => fs.readFile(path.join(root, decodeURIComponent(q.url.split('?')[0])), (e, d) => { r.writeHead(e ? 404 : 200, { 'content-type': T[path.extname(q.url.split('?')[0])] || 'application/octet-stream' }); r.end(d); }));
await new Promise(k => srv.listen(0, k));
const b = await chromium.launch({ channel: 'chrome', headless: false, args: ['--window-size=1600,1000'] }), p = await b.newPage({ viewport: { width: 1600, height: 900 }, deviceScaleFactor: 2 });
p.on('console', m => /error|fail|giants|world:/i.test(m.text()) && console.log('>', m.text().slice(0, 200)));
await p.goto(`http://localhost:${srv.address().port}/index.html?heights=0`); await p.waitForFunction('window.view', null, { timeout: 60000 });
console.log(await p.evaluate(() => { const g = document.createElement('canvas').getContext('webgl2'), x = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(x.UNMASKED_RENDERER_WEBGL); }));
await p.addStyleTag({ content: 'body > *:not(#canvas):not(:has(#canvas)) { visibility: hidden }' });
const rate = s => p.evaluate(s => new Promise(k => { const t = []; let a = performance.now(), e = a + s * 1000; const f = n => { t.push(n - a); a = n; n < e ? requestAnimationFrame(f) : (t.shift(), t.sort((x, y) => x - y), k({ frames: t.length, median: +t[t.length >> 1].toFixed(1), p95: +t[t.length * .95 | 0].toFixed(1), worst: +t.at(-1).toFixed(0) })); }; requestAnimationFrame(f); }), s);
const settle = () => p.waitForFunction('(()=>{const s=view.state();return !s.flying&&s.share>=1})()', null, { timeout: 60000 }).catch(() => console.log('not settled'));
const shot = n => p.screenshot({ path: `${out}/${n}.jpg`, type: 'jpeg', quality: 90 });
for (const [body, id] of [['saturn', 'south-polar-hurricane'], ['saturn', 'north-polar-hurricane'], ['jupiter', 'north-cyclone-1'], ['jupiter', 'south-polar-cyclone'], ['jupiter', 'great-red-spot'], ['uranus', 'north-polar-cyclone'], ['neptune', 'great-dark-spot']]) {
  await p.evaluate(([b, i]) => view.hurricane(i, b, { fly: true }), [body, id]); const way = await rate(9); await settle(); await p.waitForTimeout(2500); const there = await rate(4); await shot(`${body}-${id}`);
  const s = await p.evaluate('({...view.state(),depth:view.depth})'); console.log(body, id, 'flight', JSON.stringify(way), 'there', JSON.stringify(there), 'lat', s.lat.toFixed(2), 'alt km', (s.altitude / 1000).toFixed(0), 'sun', JSON.stringify(s.sun));
}
await p.evaluate(() => view.hurricane('north-polar-hurricane', 'saturn', { fly: false })); await settle();      // moves the Sun over the pole
await p.evaluate(() => view.go({ body: 'saturn', lat: 88, lon: 0, distance: 7e7, tilt: 0, heading: 0 })); await settle(); await p.waitForTimeout(1500); await shot('saturn-hexagon');
await p.evaluate(() => view.hurricane('north-polar-cyclone', 'jupiter', { fly: false })); await settle();      // moves the Sun over the pole
await p.evaluate(() => view.go({ body: 'jupiter', lat: 88, lon: 0, distance: 3e7, tilt: 0, heading: 0 })); await settle(); await p.waitForTimeout(1500); await shot('jupiter-north');
await b.close(); srv.close();
