// How fast the history of the Universe is drawn, and that it gives its memory back (docs/cosmos.md).
//   node tools/bench/world_cosmos.mjs URL OUT [--size 1440x900] [--density 2] [--webkit]        needs playwright; URL: tools/bench/site_serve.mjs
// For moments of the film: the time of a picture with the card finished (readPixels after it, ms, middle and worst of 60), a still OUT/<second>.jpg.
import { mkdirSync } from 'node:fs'; import { createRequire } from 'node:module';
const { chromium, webkit } = createRequire(process.cwd() + '/')('playwright'), [url, out, ...rest] = process.argv.slice(2), opt = (k, d) => rest.includes(k) ? rest[rest.indexOf(k) + 1] : d; mkdirSync(out, { recursive: true });
const [width, height] = opt('--size', '1440x900').split('x').map(Number), kind = rest.includes('--webkit') ? webkit : chromium, b = await kind.launch(kind === chromium && process.platform === 'darwin' ? { channel: 'chrome', headless: false } : {});
const p = await b.newPage({ viewport: { width, height }, deviceScaleFactor: +opt('--density', 2) }); p.on('pageerror', e => console.log('error: ' + e.message)); p.on('console', m => { if (/shader|GL_INVALID|cosmos/i.test(m.text())) console.log(m.text()); });
await p.goto(url); await p.waitForFunction(() => window.GENESIS_EXPLORE && GENESIS_EXPLORE.flight && document.querySelector('#sky.on'), null, { timeout: 120000 }); await p.waitForTimeout(8000);
console.log('card: ' + await p.evaluate(() => { const g = document.querySelector('#sky canvas').getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); }));
console.log('opened in ' + await p.evaluate(async () => { const t = performance.now(); await GENESIS_UNIVERSE(.01); return Math.round(performance.now() - t); }) + ' ms'); await p.evaluate(() => GENESIS_EXPLORE.flight.view.webbed);
for (const s of [4, 7.5, 26, 45, 74, 89, 96, 109, 119, 126, 134, 144, 153, 157, 161, 170, 173, 188, 195, 201, 213, 225, 229, 233, 240, 254, 270, 283, 290, 297.4]) {
  await p.evaluate(s => GenesisUniverse.seek(s), s); await p.waitForTimeout(700);
  const r = await p.evaluate(() => new Promise(ok => { const g = document.querySelector('#sky canvas').getContext('webgl2'), px = new Uint8Array(4), gaps = [], waits = []; let last = 0; const step = now => { const t = performance.now(); g.readPixels(0, 0, 1, 1, g.RGBA, g.UNSIGNED_BYTE, px); waits.push(performance.now() - t); if (last) gaps.push(now - last); last = now; if (gaps.length < 60) requestAnimationFrame(step); else { const q = (l, k) => +l.sort((a, b) => a - b)[Math.floor(l.length * k)].toFixed(1); ok({ picture: q(gaps, .5), worst: q(gaps, .99), card: q(waits, .5) }); } }; requestAnimationFrame(step); }));
  console.log(s, JSON.stringify(r)); await p.screenshot({ path: `${out}/${s}.jpg`, type: 'jpeg', quality: 90 });
}
await p.evaluate(() => GenesisUniverse.close()); await p.waitForTimeout(2000); console.log('back: ' + await p.evaluate(() => JSON.stringify({ on: GenesisUniverse.on, body: GENESIS_EXPLORE.flight.view.state().body, heap: GENESIS_EXPLORE.flight.view.memory().engine >> 20 }))); await b.close();
