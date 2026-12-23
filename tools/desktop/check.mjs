// The pages of the desktop application in a browser that has no net but the application's own address.
//
//   node tools/desktop/check.mjs http://127.0.0.1:47151/ OUT [--seconds 60] NAME=#earth@48.858,2.294,900,60,30 [NAME=#moon ...]
//
// For every place: a picture, how long it loaded, whether the line of loading came to rest; then all addresses outside, all missing files and all errors.
import { createRequire } from 'node:module'; import path from 'node:path';
const { chromium } = createRequire('/')('playwright'), args = process.argv.slice(2), at = args.indexOf('--seconds'), most = at < 0 ? 60 : +args.splice(at, 2)[1], [base, out, ...places] = args;
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const c = await b.newContext({ viewport: { width: 1000, height: 640 }, serviceWorkers: 'block' }), outside = new Set(), missing = new Set(), errors = new Map();
await c.route(u => !u.href.startsWith(new URL(base).origin) && !/^(blob|data):/.test(u.href), r => { outside.add(r.request().url().slice(0, 140)); r.abort(); });
const p = await c.newPage(), note = t => errors.set(t, (errors.get(t) || 0) + 1);
p.on('response', r => { if (r.status() >= 400) missing.add(r.status() + ' ' + r.url().replace(base, '')); }); p.on('pageerror', e => note('page: ' + e.message.slice(0, 200))); p.on('console', m => { if (/warn|error/.test(m.type()) && !/GPU stall|Failed to load/.test(m.text())) note(m.text().slice(0, 200)); });
let first = true;
for (const q of places) {
  const [name, hash] = [q.slice(0, q.indexOf('=')), q.slice(q.indexOf('=') + 1)], t = Date.now();
  if (first || !hash.startsWith('#')) await p.goto(base + hash); else await p.evaluate(h => { location.hash = h; }, hash); first = false;
  let came = true; if (hash.startsWith('#')) try {
    await p.waitForFunction(() => { const v = window.GenesisWorld && GenesisWorld.view; if (!v || !v.state) return false; const s = v.state(); return !s.flying && s.share >= .999 && document.querySelector('#sky.on') && !v.loading && (window.rest = (window.rest || 0) + 1) > 8 || (s.flying || v.loading ? (window.rest = 0, false) : false); }, null, { timeout: most * 1000, polling: 500 }); } catch { came = false; } else await p.waitForTimeout(2500);
  const s = await p.evaluate(() => { const v = window.GenesisWorld && GenesisWorld.view; window.rest = 0; return v ? { body: v.state().body, altitude: Math.round(v.state().altitude), ground: Math.round(v.state().ground), loading: v.loading, waits: v.waits() } : null; });
  console.log(name, came ? 'ready' : 'NOT READY', Date.now() - t, 'ms', JSON.stringify(s)); await p.screenshot({ path: path.join(out, name + '.jpg'), type: 'jpeg', quality: 85, timeout: 120000 });
}
console.log('outside:', [...outside]); console.log('missing:', [...missing]); console.log('errors:', [...errors].map(([t, n]) => n + 'x ' + t)); await b.close(); process.exit(0);
