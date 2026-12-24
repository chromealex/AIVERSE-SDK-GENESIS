// The site opened by Chrome and Edge of Windows through Direct3D 11 without a card (WARP): how long each program is built by the compiler of
// HLSL, what a call holds the page for, whether the browser takes the picture away. The compiler is the one of a real machine, the drawing is not.
// node tools/bench/windows_start.mjs URL chrome|msedge SECONDS OUT [d3d11-warp]
import { chromium } from 'playwright'; import fs from 'node:fs';
const [, , url, channel, secs, out, angle = 'd3d11-warp'] = process.argv; fs.mkdirSync(out, { recursive: true });
const browser = await chromium.launch({ channel, headless: false, args: [`--use-angle=${angle}`, '--ignore-gpu-blocklist', '--enable-logging=stderr'], logger: { isEnabled: n => n === 'browser', log: (n, s, m) => { if (/gpu|context|d3d|angle/i.test(m) && !/<launching>|--/.test(m)) console.log('#', String(m).slice(0, 300)); } } });
const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
page.on('console', m => { if (/warn|error/.test(m.type())) console.log('>', m.text().slice(0, 400)); }); page.on('pageerror', e => console.log('!', e.message.slice(0, 300)));
page.on('framenavigated', f => { if (f === page.mainFrame()) console.log('page', f.url()); });
await page.addInitScript(() => {
  const P = WebGL2RenderingContext.prototype, T = window.T_ = { programs: [], holds: [], lost: [], none: 0, card: '' }, text = new WeakMap(), of = new WeakMap(), now = () => performance.now(), wrap = (n, f) => { const o = P[n]; P[n] = function (...a) { return f.call(this, o, a); }; };
  wrap('shaderSource', function (o, a) { text.set(a[0], a[1]); return o.apply(this, a); }); wrap('attachShader', function (o, a) { const l = of.get(a[0]) || []; l.push(text.get(a[1]) || ''); of.set(a[0], l); return o.apply(this, a); });
  const open = new Map(), par = new WeakMap(); wrap('linkProgram', function (o, a) { const q = { at: now(), ms: null, src: of.get(a[0]) }; T.programs.push(q); open.set(a[0], [this, q]); const r = o.apply(this, a); q.link = now() - q.at; return r; });
  setInterval(() => { for (const [p, [g, q]] of open) { let k = par.get(g); if (k === undefined) par.set(g, k = g.getExtension('KHR_parallel_shader_compile')); if (!k) { open.delete(p); continue; } if (g.isContextLost()) { q.ms = -1; open.delete(p); } else if (g.getProgramParameter(p, k.COMPLETION_STATUS_KHR)) { q.ms = now() - q.at; open.delete(p); } } }, 20);
  for (const n of Object.getOwnPropertyNames(P)) { let f; try { f = P[n]; } catch (e) { continue; } if (typeof f !== 'function' || n === 'getExtension') continue; P[n] = function (...a) { const t = now(), r = f.apply(this, a), d = now() - t; if (d > 100) T.holds.push([n, Math.round(t), Math.round(d)]); return r; }; }
  const get = HTMLCanvasElement.prototype.getContext; HTMLCanvasElement.prototype.getContext = function (...a) { const g = get.apply(this, a); if (a[0] === 'webgl2') { if (!g) T.none++; else if (!T.card) { const x = g.getExtension('WEBGL_debug_renderer_info'); T.card = x ? g.getParameter(x.UNMASKED_RENDERER_WEBGL) : '?'; T.par = !!g.getExtension('KHR_parallel_shader_compile'); } } return g; };
  addEventListener('webglcontextlost', e => T.lost.push([Math.round(now()), e.target.id, e.statusMessage]), true); addEventListener('webglcontextcreationerror', e => T.lost.push([Math.round(now()), 'creation', e.statusMessage]), true);
});
const came = await page.goto(url, { waitUntil: 'commit', timeout: 60000 }); if (!came || !came.ok()) throw new Error(url + ': ' + (came && came.status())); const t0 = Date.now(); let last;
while (Date.now() - t0 < secs * 1000) {
  await new Promise(r => setTimeout(r, 15000)); const s = await page.evaluate(() => { const T = window.T_, v = window.GenesisWorld && GenesisWorld.view, h = document.querySelector('#halt'); let q = null; try { q = v && v.state(); } catch (e) { q = { why: e.message }; }
    return { card: T.card, par: T.par, sent: T.programs.length, done: T.programs.filter(p => p.ms !== null).length, lost: T.lost, none: T.none, holds: T.holds.length, halt: h && h.innerText, frames: q && q.frames, share: q && q.share, on: !!document.querySelector('#sky.on'), t: Math.round(performance.now() / 1000), cores: navigator.hardwareConcurrency }; }).catch(e => ({ e: e.message.slice(0, 200) }));
  console.log(JSON.stringify(s)); last = s;
}
const all = await page.evaluate(() => ({ programs: T_.programs, holds: T_.holds, lost: T_.lost })).catch(() => null);
if (all) {
  console.log('holds', JSON.stringify(all.holds.sort((a, b) => b[2] - a[2]).slice(0, 40)));
  all.programs.sort((a, b) => (b.ms ?? 1e9) - (a.ms ?? 1e9)).slice(0, 40).forEach((p, i) => { const f = p.src?.at(-1) || ''; console.log(i, p.ms === null ? 'NOT READY' : Math.round(p.ms) + ' ms', 'sent', Math.round(p.at), 'link', Math.round(p.link), 'length', (p.src || []).map(s => s.length).join('+'), f.slice(-160).replace(/\s+/g, ' ')); (p.src || []).forEach((s, k) => fs.writeFileSync(`${out}/${i}.${k}.glsl`, s)); });
}
await page.screenshot({ path: `${out}/page.png`, timeout: 20000 }).catch(e => console.log(e.message.slice(0, 100))); await browser.close();
