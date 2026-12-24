// Speed of the black holes of the world viewer: frames a second at each hole while its gas turns, and in the fall to its centre.
//   node tools/bench/world_holes.mjs --page FOLDER [--size 2180x1230 --dpr 2] [--bodies sgr-a,m87] [--shots FOLDER] [--headless]
//   node tools/bench/world_holes.mjs --page FOLDER --phone      Chrome of a phone on the cable: adb forward tcp:9333 localabstract:chrome_devtools_remote, adb reverse tcp:8099 tcp:8099
// FOLDER is written by examples/world/build.sh, with solar/ beside its files.
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module';
const { chromium } = createRequire(process.cwd() + '/')('playwright');
const arg = (n, d) => { const i = process.argv.indexOf('--' + n); return i < 0 ? d : process.argv[i + 1]; }, on = n => process.argv.includes('--' + n);
const root = path.resolve(arg('page', 'page')), phone = on('phone'), [w, h] = arg('size', '2180x1230').split('x').map(Number), bodies = arg('bodies', 'earth,sgr-a,m87,ton-618,cyg-x-1,v404-cyg,gaia-bh1').split(','), shots = arg('shots');
const TYPE = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.jpg': 'image/jpeg', '.webp': 'image/webp', '.png': 'image/png' };
const srv = http.createServer((q, r) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0])); if (!f.startsWith(root)) { r.writeHead(403); return r.end(); } fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'content-type': TYPE[path.extname(f)] || 'application/octet-stream' }); r.end(e ? '' : d); }); });
await new Promise(ok => srv.listen(phone ? 8099 : 0, ok)); const at = `http://localhost:${srv.address().port}/index.html`;
const browser = phone ? await chromium.connectOverCDP('http://127.0.0.1:9333') : await chromium.launch({ headless: on('headless'), channel: 'chrome', args: ['--disable-gpu-vsync', '--disable-frame-rate-limit'] });
const context = phone ? browser.contexts()[0] : await browser.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: +arg('dpr', 2) });
const measure = ms => new Promise(ok => { const v = window.view, t = [], n0 = v.state().frames, s = performance.now(); let last = s; (function f(now) { t.push(now - last); last = now; if (now - s < ms) requestAnimationFrame(f); else { t.sort((a, b) => a - b); ok({ drawn: +((v.state().frames - n0) / (now - s) * 1e3).toFixed(1), page: +(t.length / (now - s) * 1e3).toFixed(1), p95ms: +t[Math.floor(t.length * .95)].toFixed(1) }); } })(s); });
for (const id of bodies) {
  const p = await context.newPage(); p.on('pageerror', e => console.log(id, 'error', e.message)); p.on('crash', () => console.log(id, 'the page has crashed'));
  try {
    const t0 = Date.now(); await p.goto(`${at}?heights=0&instant=1&body=${id}`); await p.waitForFunction(b => window.view && window.view.state().body === b && !window.view.state().flying && !(window.view.loading && window.view.loading.share < 1), id, { timeout: 180000 }); const ready = (Date.now() - t0) / 1e3;
    await p.waitForTimeout(3000); const still = await p.evaluate(measure, 6000); if (shots) await p.screenshot({ path: `${shots}/${id}.jpg`, type: 'jpeg', quality: 88 }); let fall = null;
    if (id === 'sgr-a') {          // the whole way: down, the stand at the edge, the sky that closes
      await p.evaluate(() => window.view.fall()); fall = [];
      for (let i = 0; i < 40; ++i) {
        const f = await p.evaluate(() => { const f = window.view.falling; return f && { r: f.r, mode: f.mode, inside: f.inside }; }); if (!f) break;
        fall.push({ ...f, r: +f.r.toFixed(4), ...await p.evaluate(measure, 1500) }); if (shots) await p.screenshot({ path: `${shots}/fall-${String(i).padStart(2, 0)}.jpg`, type: 'jpeg', quality: 80 });
      }
    }
    if (fall) { const t1 = Date.now(), over = await p.waitForFunction(() => !window.view.falling, null, { timeout: 240000 }).then(() => true, () => false); await p.waitForTimeout(3000); const s = await p.evaluate(() => ({ body: window.view.state().body, radii: window.view.state().distance / 6.35e9 })); console.log(over ? `the fall is over after ${((Date.now() - t1) / 1e3).toFixed(0)} s more, back at ${s.body}, ${s.radii.toFixed(0)} GM/c2` : 'the fall has not ended'); if (shots) await p.screenshot({ path: `${shots}/after.jpg`, type: 'jpeg', quality: 88 }); }
    console.log(JSON.stringify({ id, ready: +ready.toFixed(1), still, ...(fall ? { fall } : {}) }));
  } catch (e) { console.log(id, 'failed:', e.message.split('\n')[0]); }
  await p.close();
}
await (phone ? Promise.resolve() : browser.close()); srv.close(); process.exit(0);
