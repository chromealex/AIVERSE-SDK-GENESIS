// node bench.mjs PORT VERSION OUT ROUND: real Chrome, own profile. Frame times under water, standing and swimming, JSON lines on stdout.
import { chromium } from '../node_modules/playwright-core/index.mjs';
import os from 'os'; import fs from 'fs';
const [,, port, ver, out, round = '1'] = process.argv; fs.mkdirSync(out, { recursive: true });
const profile = new URL(`../profile-${ver}`, import.meta.url).pathname;
const b = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: process.env.HEAD !== '1', viewport: { width: 1600, height: 1000 }, deviceScaleFactor: 1,
  args: ['--window-size=1620,1140', '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding', '--disable-background-timer-throttling', '--disable-features=CalculateNativeWinOcclusion', '--mute-audio', ...(process.env.UNCAP ? ['--disable-frame-rate-limit', '--disable-gpu-vsync'] : [])] });
const p = b.pages()[0] || await b.newPage(), seen = {};
const note = t => { t = t.slice(0, 600); seen[t] = (seen[t] || 0) + 1; };
p.on('console', m => { if (m.type() === 'error' || m.type() === 'warning' || /gl|shader|world:/i.test(m.text())) note(`[${m.type()}] ${m.text()}`); });
p.on('pageerror', e => note('[pageerror] ' + e.message)); p.on('response', r => { if (r.status() >= 400) note(`[http ${r.status()}] ${new URL(r.url()).pathname}`); });
// STUB=1: the page's synchronous questions to WebGL are answered at once, to see what they cost. Counts calls either way.
await p.addInitScript(stub => { const P = WebGL2RenderingContext.prototype; window.asked = {}; const yes = { getError: () => 0, checkFramebufferStatus: () => 0x8CD5 };
  for (const k of ['getError', 'checkFramebufferStatus', 'getParameter', 'readPixels', 'finish', 'clientWaitSync', 'drawElements', 'drawArrays', 'drawElementsInstanced', 'drawArraysInstanced', 'bindFramebuffer']) { const was = P[k]; P[k] = function (...a) { asked[k] = (asked[k] || 0) + 1; return stub && yes[k] ? yes[k]() : was.apply(this, a); }; } }, !!process.env.STUB);
const say = o => console.log(JSON.stringify({ ver, round, load: +os.loadavg()[0].toFixed(1), ...o }));
await p.goto(`http://127.0.0.1:${port}/${ver}/index.html`); await p.waitForFunction('window.view', null, { timeout: 240000 });
await p.evaluate(() => { document.querySelector('nav')?.remove();
  const gl = document.createElement('canvas').getContext('webgl2'), x = gl && gl.getExtension('WEBGL_debug_renderer_info'); window.gpu = gl ? gl.getParameter(x ? x.UNMASKED_RENDERER_WEBGL : gl.RENDERER) : 'no webgl2';
  // Frame intervals for `s` seconds; swim: the camera swims ahead, a stroke each frame.
  window.lap = (s, swim) => new Promise(r => { const t = []; let l = 0, e = 0; const f = n => { if (l) t.push(n - l); else e = n + s * 1000; l = n; if (swim) view.stroke(1, 0, false); if (n < e) return requestAnimationFrame(f); if (swim) view.stroke(0, 0, false);
    const q = t.slice().sort((a, b) => a - b), at = k => +q[Math.min(q.length - 1, q.length * k | 0)].toFixed(1); r({ frames: t.length, median: at(.5), p95: at(.95), worst: +q.at(-1).toFixed(1), over33: t.filter(x => x > 34).length }); }; requestAnimationFrame(f); }); });
say({ gpu: await p.evaluate('gpu'), chrome: b.browser()?.version(), size: await p.evaluate('[document.querySelector("canvas").width,document.querySelector("canvas").height,devicePixelRatio]') });
const places = { deep: { body: 'earth', lat: 41.7, lon: -49.9, depth: 3795 }, reef: { body: 'earth', lat: -16.6051, lon: 145.9116, depth: 3 } };
for (const [name, q] of Object.entries(places)) {
  try {
    await p.evaluate(q => { view.dive(q); }, q); const t0 = Date.now(); let ready = 0;
    while (Date.now() - t0 < 90000) { await p.waitForTimeout(500); const s = await p.evaluate('({share:view.state().share,under:!!view.under,flying:view.state().flying,lost:view.lost})'); if (s.lost) throw new Error('lost: ' + s.lost); if (s.share >= 1 && s.under && !s.flying) { if (++ready >= 6) break; } else ready = 0; }
    const loadMs = Date.now() - t0; await p.waitForTimeout(4000);
    for (const swim of [false, true]) {
      const before = await p.evaluate('(asked={},view.under)'); const l = await p.evaluate(`lap(10, ${swim})`), u = await p.evaluate('view.under');
      const asked = await p.evaluate('asked'); for (const k in asked) asked[k] = +(asked[k] / l.frames).toFixed(1);
      say({ stub: !!process.env.STUB, perFrame: asked, place: name, mode: swim ? 'swim' : 'still', ready: ready >= 6, loadMs, ...l, depth: u && +u.depthM.toFixed(1), bed: u && +u.bedM.toFixed(1), moved: u && before && +(Math.hypot((u.lat - before.lat) * 111194.9, (u.lon - before.lon) * 111194.9 * Math.cos(u.lat * Math.PI / 180))).toFixed(1) });
      await p.screenshot({ path: `${out}/${ver}-${name}-${swim ? 'swim' : 'still'}.jpg`, type: 'jpeg', quality: 85, scale: 'css' });
    }
  } catch (e) { say({ place: name, failed: e.message.slice(0, 300) }); }
}
say({ messages: seen }); await b.close();
