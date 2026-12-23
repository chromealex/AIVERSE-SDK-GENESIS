// node cpu.mjs PORT VERSION: how much of a frame the page's main thread is busy (CDP Performance), deep, still and swimming; top functions.
import { chromium } from '../node_modules/playwright-core/index.mjs'; import os from 'os';
const [,, port, ver] = process.argv, profile = new URL(`../profile-${ver}`, import.meta.url).pathname;
const b = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: true, viewport: { width: 1600, height: 1000 }, deviceScaleFactor: 1, args: ['--disable-renderer-backgrounding', '--disable-background-timer-throttling'] });
const p = b.pages()[0]; await p.goto(`http://127.0.0.1:${port}/${ver}/index.html`); await p.waitForFunction('window.view', null, { timeout: 240000 });
await p.evaluate(() => { window.run = (s, swim) => new Promise(r => { let n = 0, e = performance.now() + s * 1000; const f = t => { n++; if (swim) view.stroke(1, 0, false); if (t < e) requestAnimationFrame(f); else { if (swim) view.stroke(0, 0, false); r(n); } }; requestAnimationFrame(f); }); view.dive({ body: 'earth', lat: 41.7, lon: -49.9, depth: 3795 }); });
await p.waitForTimeout(25000); const c = await b.newCDPSession(p); await c.send('Performance.enable'); await c.send('Profiler.enable');
const m = async () => Object.fromEntries((await c.send('Performance.getMetrics')).metrics.map(x => [x.name, x.value]));
for (const swim of [false, true]) {
  const a = await m(), n = await p.evaluate(`run(8, ${swim})`), z = await m();
  await c.send('Profiler.start'); await p.evaluate(`run(4, ${swim})`); const { profile: q } = await c.send('Profiler.stop'), self = {}, at = Object.fromEntries(q.nodes.map(x => [x.id, x]));
  q.samples.forEach((id, i) => { const k = at[id].callFrame.functionName || '(anon)'; self[k] = (self[k] || 0) + q.timeDeltas[i] / 1000; }); const all = Object.values(self).reduce((x, y) => x + y, 0);
  console.log(JSON.stringify({ ver, load: +os.loadavg()[0].toFixed(1), mode: swim ? 'swim' : 'still', frames: n, frameMs: +((z.Timestamp - a.Timestamp) * 1000 / n).toFixed(1), mainThreadMsPerFrame: +((z.TaskDuration - a.TaskDuration) * 1000 / n).toFixed(2), top: Object.entries(self).sort((x, y) => y[1] - x[1]).slice(0, 10).map(([k, v]) => [k, +(v / all * 100).toFixed(1)]) }));
}
await b.close();
