// How evenly the common scene moves at every world and height: pictures a second and the longest standstills.
//   node tools/bench/world_pace.mjs URL OUT.jsonl [bodies] [--phone | --webkit] [--steps orbit,10km,...] [--fix 1] [--calls] [--parts] [--swap 'FROM=>TO' ...] [--shots DIR] [--variants FILE.json]
// URL: the site (?scene=new) or examples/world/index.html. A computer: Chrome with a window of 2200x1250 (needs playwright or
// playwright-core in the folder it is started from). --phone: Chrome of a phone over adb (CDP=9333), a tab of its own, nothing else touched.
// --webkit: Safari's engine in a window of its own (macOS; world_webkit.swift is built on the first run). --calls: the drawing calls the page
// itself stood in longest, and its own work of a frame.
// --parts: at every place the drawing programs are left out one after another; a frame gets shorter by the price of each (use --fix 1).
// --swap: changes the text of the shaders in the page, to see without a build what a piece of one costs; may stand several times.
// --variants: {name: [[FROM, TO], ...], ...}: other texts of one program, drawn in turns in the same page three times over, ms a frame of each:
// the surest price of a piece of a shader on a machine that others use too. What the browser made of the first one goes to FILE.json.txt.
// --shots: a picture of every place, in motion and at rest, as the canvas holds it.
// --limit: seconds a place may take to load.
// --fix: hold the share of the picture that is drawn (view.sharp). Lines of JSON; `--table a.jsonl b.jsonl` prints them side by side.
import fs from 'node:fs'; import { createRequire } from 'node:module'; import { spawn, execFileSync } from 'node:child_process'; import os from 'node:os'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const args = process.argv.slice(2), opt = k => { const i = args.indexOf(k); return i < 0 ? null : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const row = r => `${r.fps} к/с, хуже ${r.p95} мс, замер ${r.max} мс`;
if (flag('--table')) {
  const files = args.map(f => fs.readFileSync(f, 'utf8').split('\n').filter(l => l.startsWith('{')).map(l => JSON.parse(l))), keys = [...new Set(files.flat().filter(r => r.at).map(r => r.at))];
  console.log(`| Место | ${args.map(f => f.replace(/.*\/|\.jsonl$/g, '')).join(' | ')} |\n|---|${args.map(() => '---').join('|')}|`);
  for (const k of keys) console.log(`| ${k} | ${files.map(f => { const r = f.find(x => x.at === k); return !r ? '' : r.error ? r.error : `${row(r)}; подлёт: ${r.load.max} мс, ${(r.wait / 1000).toFixed(1)} с; точек ${Math.round(r.sharp * 100)} %`; }).join(' | ')} |`);
  process.exit(0);
}
const phone = flag('--phone'), webkit = flag('--webkit'), parts = flag('--parts'), swaps = [], limit = opt('--limit'), shots = opt('--shots'), variants = opt('--variants'); for (let q; (q = opt('--swap'));) swaps.push(q.split('=>')); const calls = flag('--calls') || parts || swaps.length > 0 || !!shots || !!variants, fix = opt('--fix'), only = opt('--steps'), [url, out, list] = args;
const LAND = [['orbit', { distance: 0 }], ['10km', { distance: 14e3, tilt: 45 }], ['100m', { distance: 200, tilt: 60 }], ['1m', { distance: 3, tilt: 70 }], ['1cm', { distance: .03, tilt: 70 }]];
const GAS = [['orbit', { distance: 0 }], ['1000km', { distance: 1e6, tilt: 60 }], ['30km', { distance: 60e3, tilt: 70 }]];
const land = (lat, lon) => LAND.map(([n, q]) => [n, { ...q, lat, lon }]), gas = (lat, lon) => GAS.map(([n, q]) => [n, { ...q, lat, lon }]);
const WORLDS = {
  europa: [...land(12.080013, 14.107239)], mars: land(-14, -170), moon: land(26.13, 3.63), mercury: land(5, 20), venus: land(20, 30), titan: land(-10, 168), io: land(13, -50), enceladus: land(-60, 20), triton: land(-20, 30), pluto: land(20, 175), ganymede: land(10, 30),
  ceres: [['belt', { distance: 23430e3, lat: 10, lon: 20 }], ...land(10, 20)], phobos: land(5, 20), 'churyumov-gerasimenko': land(10, 20).slice(0, 4),
  earth: [...land(47, 8.5), ['forest', { lat: -3, lon: -62, distance: 60, tilt: 75 }], ['city', { lat: 48.8566, lon: 2.3535, distance: 60, tilt: 80 }], ['clouds', { lat: 5, lon: -30, distance: 9000, tilt: 80 }], ['sea', { lat: -16.6, lon: 145.9, distance: 30, tilt: 78 }],
    ['floes', { lat: -66.232949, lon: -176.223791, distance: 48, tilt: 60 }],
    ['reef', { dive: { lat: 43.1, lon: 6.2, depth: 12, heading: 60, look: 0 } }], ['bed4700', { dive: { lat: 32.103256, lon: -125.065215, depth: 4700, heading: 60, look: -20 } }]],
  jupiter: gas(10, 30), saturn: [...gas(15.06, 109.78), ['rings', { show: 'saturn-rings' }]], uranus: gas(10, 30), neptune: gas(10, 30), sun: [['orbit', { distance: 0 }], ['1000km', { lat: 10, lon: 30, distance: 1.5e6, tilt: 50 }]], 'proxima-b': land(5, 10), 'sgr-a': [['orbit', { distance: 0 }]],
};
// Before the page's own scripts: how long the page stood in each drawing call and worked in each tick. Clocks of a browser are coarse, sums are not.
const probe = `(() => { const now = () => performance.now(), G = WebGL2RenderingContext.prototype, all = window.__calls = { by: {}, tick: 0, ticks: 0 };
  for (const k of Object.getOwnPropertyNames(G)) { const d = Object.getOwnPropertyDescriptor(G, k); if (typeof d.value !== 'function') continue; const f = d.value, c = all.by[k] = [0, 0, 0]; G[k] = function (...a) { const t = now(), r = f.apply(this, a), e = now() - t; c[0] += e; c[1]++; if (e > c[2]) c[2] = e; return r; }; }
  // The programs of a frame: what they draw, and a switch for each.
  const src = new WeakMap(), prog = new Map(); let cur = null; const f0 = { shaderSource: G.shaderSource, useProgram: G.useProgram }, wrap = (k, make) => { G[k] = make(G[k]); };
  wrap('shaderSource', f => function (s, t) { for (const [a, b] of ${JSON.stringify(swaps)}) if (t.includes(a)) { t = t.split(a).join(b); all.swapped = (all.swapped || 0) + 1; } src.set(s, t); return f.call(this, s, t); }); wrap('attachShader', f => function (p, s) { const q = prog.get(p) || { text: '', draws: 0, corners: 0, off: false }; prog.set(p, q); const t = src.get(s) || ''; if (/gl_Position/.test(t)) { q.v = t.length; q.vs = t; } else { q.f = t.length; q.fs = t; q.text = t.slice(t.lastIndexOf('void main')).replace(/\\s+/g, ' ').slice(0, 110); } return f.call(this, p, s); });
  wrap('useProgram', f => function (p) { cur = prog.get(p); return f.call(this, cur && cur.now || p); });
  for (const [k, n, m] of [['drawArrays', 2], ['drawElements', 1], ['drawArraysInstanced', 2, 3], ['drawElementsInstanced', 1, 4], ['drawRangeElements', 3]]) wrap(k, f => function (...a) { if (cur) { if (cur.off) return; cur.draws++; cur.corners += a[n] * (m ? a[m] : 1); } return f.apply(this, a); });
  all.parts = async v => { const wait = ms => new Promise(r => setTimeout(r, ms)), it = setInterval(() => v.turn(.4, 0), 16), pace = async ms => { await wait(300); const a = v.state().frames, t = now(); await wait(ms); return (now() - t) / Math.max(1, v.state().frames - a); };
    for (const q of prog.values()) q.draws = q.corners = 0; const f0 = v.state().frames; await wait(1000); const f = Math.max(1, v.state().frames - f0), used = [...prog.values()].filter(q => q.draws).map(q => ({ q, draws: +(q.draws / f).toFixed(1), kTris: Math.round(q.corners / f / 3000), v: q.v, f: q.f, text: q.text })).sort((x, y) => y.draws * 1e3 + y.kTris - x.draws * 1e3 - x.kTris).slice(0, 48), out = []; let base = await pace(1500), i = 0; const first = base;
    for (const u of used) { u.q.off = true; const ms = await pace(1000); u.q.off = false; if (++i % 6 === 0) base = (base + await pace(1200)) / 2; delete u.q; out.push({ saves: +(base - ms).toFixed(1), ...u }); }
    clearInterval(it); return { frame: +first.toFixed(1), last: +base.toFixed(1), parts: out.sort((x, y) => y.saves - x.saves) }; };
  all.variants = async (v, table) => { const g = v.canvas.getContext('webgl2'), wait = ms => new Promise(r => setTimeout(r, ms)), names = Object.keys(table), first = table[names.find(n => table[n].length)][0][0], used = [...prog].filter(([p, q]) => q.draws && q.fs && q.fs.includes(first)); if (!used.length) return { error: 'no program with this text' };
    const [p, q] = used[0], P = G, raw = {}, made = {}; let text = '';
    for (const n of names) { let t = q.fs; for (const [a, b] of table[n]) { if (!t.includes(a)) return { error: n + ': no such text: ' + a }; t = t.split(a).join(b); }
      const x = P.createProgram.call(g), S = (k, t) => { const s = P.createShader.call(g, k); f0.shaderSource.call(g, s, t); P.compileShader.call(g, s); P.attachShader.call(g, x, s); return s; }, a = S(g.VERTEX_SHADER, q.vs), b = S(g.FRAGMENT_SHADER, t); const t0 = now(); P.linkProgram.call(g, x); if (!P.getProgramParameter.call(g, x, g.LINK_STATUS)) return { error: n + ': ' + P.getShaderInfoLog.call(g, b) + P.getProgramInfoLog.call(g, x) }; raw[n] = Math.round(now() - t0);
      if (!text) { const e = P.getExtension.call(g, 'WEBGL_debug_shaders'); text = e ? e.getTranslatedShaderSource(b) : 'no WEBGL_debug_shaders'; }
      for (let i = 0; i < P.getProgramParameter.call(g, p, g.ACTIVE_UNIFORM_BLOCKS); i++) { const j = P.getUniformBlockIndex.call(g, x, P.getActiveUniformBlockName.call(g, p, i)); if (j !== g.INVALID_INDEX) P.uniformBlockBinding.call(g, x, j, P.getActiveUniformBlockParameter.call(g, p, i, g.UNIFORM_BLOCK_BINDING)); }
      f0.useProgram.call(g, x); for (let i = 0; i < P.getProgramParameter.call(g, p, g.ACTIVE_UNIFORMS); i++) { const u = P.getActiveUniform.call(g, p, i), l = P.getUniformLocation.call(g, p, u.name), k = P.getUniformLocation.call(g, x, u.name); if (l && k) P.uniform1i.call(g, k, P.getUniform.call(g, p, l)); } made[n] = x; }
    f0.useProgram.call(g, null); const it = setInterval(() => v.turn(.4, 0), 16), ms = {}; for (const n of names) ms[n] = [];
    for (let round = 0; round < 4; round++) for (const n of round % 2 ? [...names].reverse() : names) { q.now = made[n]; await wait(round ? 350 : 900); const a = v.state().frames, t = now(); await wait(1100); ms[n].push(Math.round((now() - t) / Math.max(1, v.state().frames - a))); }
    q.now = null; clearInterval(it); return { ms: Object.fromEntries(names.map(n => [n, { best: Math.min(...ms[n]), all: ms[n], link: raw[n] }])), text }; };
  all.shot = async moving => { const v = (window.GenesisWorld && GenesisWorld.view) || window.view, it = setInterval(() => v.turn(moving ? .4 : 1e-7, 0), 16); await new Promise(r => setTimeout(r, moving ? 1500 : 100)); const p = await new Promise(r => { all.want = r; }); clearInterval(it); return p; };
  const raf = window.requestAnimationFrame.bind(window); window.requestAnimationFrame = f => raf(t => { const V = (window.GenesisWorld && GenesisWorld.view) || window.view, n = all.want && V.state().frames, a = now(); f(t); if (all.want && V.state().frames !== n) { const c = V.canvas, w = all.want; all.want = null; w(c.toDataURL('image/jpeg', .93)); } all.tick += now() - a; all.ticks++; }); all.clear = () => { for (const c of Object.values(all.by)) c.fill(0); all.tick = all.ticks = 0; };
  all.top = n => ({ work: +(all.tick / Math.max(n, 1)).toFixed(1), calls: Object.entries(all.by).filter(x => x[1][0] > 0).sort((x, y) => y[1][0] - x[1][0]).slice(0, 7).map(([k, c]) => k + ' ' + (c[0] / Math.max(n, 1)).toFixed(2) + ' ms x' + (c[1] / Math.max(n, 1)).toFixed(1) + ' max ' + c[2].toFixed(0)) }); })()`;
const page = `(() => { if (window.__pace) return; const V = () => (window.GenesisWorld && GenesisWorld.view) || window.view, t = []; let n0 = 0, last = 0;
  const tick = now => { const v = V(); if (v && v.state) { const n = v.state().frames; if (n !== n0) { t.push([now, last ? now - last : 0]); last = now; n0 = n; if (t.length > 20000) t.splice(0, 8000); } } requestAnimationFrame(tick); }; requestAnimationFrame(tick);
  const sum = (a, z) => { const g = t.filter(x => x[0] > a && x[0] <= z).map(x => x[1]).sort((x, y) => x - y), q = k => +(g[Math.min(g.length - 1, g.length * k | 0)] || 0).toFixed(0); return { fps: +(g.length / (z - a) * 1000).toFixed(1), p95: q(.95), max: q(1), over50: g.filter(x => x > 50).length, n: g.length }; }, wait = ms => new Promise(r => setTimeout(r, ms));
  window.__pace = async (body, q, limit) => { window.__calls && __calls.clear(); const v = V(), a = performance.now();
    if (q.dive) v.dive({ body, ...q.dive }); else if (q.show || !q.distance) v.show(q.show || body, false); else { if (v.sunOver && body !== 'sun') v.sunOver(q.lat > 0 ? 10 : -10, q.lon - 25); v.go({ body, ...q, fly: false }); }
    let s; do { await wait(150); v.turn(.2, 0); s = v.state(); } while ((s.share < .98 || s.flying) && performance.now() - a < limit); const b = performance.now(), load = sum(a, b); await wait(1200);
    const C = window.__calls, near = C && C.top(load.n); if (C) C.clear(); const c = performance.now(), it = setInterval(() => v.turn(.4, 0), 16); await wait(3000); clearInterval(it); const d = performance.now(); const now = sum(c, d); return { ...now, load, near, own: C ? C.top(now.n) : undefined, swapped: C && C.swapped, wait: Math.round(b - a), share: +s.share.toFixed(2), alt: +v.state().altitude.toPrecision(3), tiles: s.tiles, sharp: v.sharp ? +v.sharp().toFixed(3) : 1, canvas: v.canvas.width + 'x' + v.canvas.height, heap: performance.memory ? Math.round(performance.memory.usedJSHeapSize / 1e6) : null, lost: v.lost || undefined }; }; })()`;
const sleep = ms => new Promise(r => setTimeout(r, ms)); let ev, close;
if (phone) {
  const CDP = process.env.CDP || 9333, ws0 = (await (await fetch(`http://127.0.0.1:${CDP}/json/version`)).json()).webSocketDebuggerUrl;
  const link = async at => { const w = new WebSocket(at), wait = new Map(); let n = 0; await new Promise((ok, no) => { w.onopen = ok; w.onerror = () => no(new Error('no socket')); }); w.onmessage = e => { const m = JSON.parse(e.data), k = wait.get(m.id); if (m.method === 'Inspector.targetCrashed') console.log('the page has crashed'); if (m.method === 'Runtime.exceptionThrown') console.log('!', m.params.exceptionDetails.text); if (k) { wait.delete(m.id); m.error ? k[1](new Error(m.error.message)) : k[0](m.result); } };
    return { send: (method, params = {}, ms = 90000) => new Promise((ok, no) => { const i = ++n, t = setTimeout(() => { wait.delete(i); no(new Error(method + ': no answer')); }, ms); wait.set(i, [r => { clearTimeout(t); ok(r); }, e => { clearTimeout(t); no(e); }]); w.send(JSON.stringify({ id: i, method, params })); }), close: () => w.close() }; };
  const all = await link(ws0), { targetId } = await all.send('Target.createTarget', { url: 'about:blank' }); await sleep(1500); const tab = await link(`ws://127.0.0.1:${CDP}/devtools/page/${targetId}`); await tab.send('Runtime.enable'); await tab.send('Inspector.enable').catch(() => 0); await tab.send('Page.enable'); await tab.send('Page.bringToFront'); await tab.send('Page.navigate', { url });
  ev = async x => { const r = await tab.send('Runtime.evaluate', { expression: x, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error((r.exceptionDetails.exception?.description || r.exceptionDetails.text).split('\n')[0]); return r.result.value; };
  close = async () => { tab.close(); await all.send('Target.closeTarget', { targetId }).catch(() => 0); all.close(); };
} else if (webkit) {
  const src = path.join(path.dirname(fileURLToPath(import.meta.url)), 'world_webkit.swift'), bin = path.join(os.tmpdir(), 'genesis-world-webkit'); if (!fs.existsSync(bin) || fs.statSync(bin).mtimeMs < fs.statSync(src).mtimeMs) execFileSync('swiftc', ['-O', src, '-o', bin], { stdio: 'inherit' });
  const kid = spawn(bin, [url, '2200', '1250', ...(calls ? [probe] : [])], { stdio: ['pipe', 'pipe', 'ignore'] }), wait = []; let rest = '', gone = null;
  kid.stdout.on('data', d => { rest += d; for (let i; (i = rest.indexOf('\n')) >= 0; rest = rest.slice(i + 1)) { const m = JSON.parse(rest.slice(0, i)), k = wait.shift(); if (!k) console.log('!', m.error); else m.error ? k[1](new Error(m.error)) : k[0](JSON.parse(m.ok)); } });
  kid.on('exit', c => { gone = new Error('the window has closed ' + c); for (const k of wait.splice(0)) k[1](gone); }); kid.stdin.on('error', () => 0); process.on('SIGTERM', () => kid.kill());
  ev = x => new Promise((ok, no) => { if (gone) return no(gone); wait.push([ok, no]); kid.stdin.write(JSON.stringify(x) + '\n'); }); close = async () => { kid.stdin.end(); await sleep(300); kid.kill(); };
} else {
  const require = createRequire(process.cwd() + '/'); let chromium; for (const m of ['playwright', 'playwright-core']) try { chromium = require(m).chromium; if (chromium) break; } catch { }
  const b = await chromium.launch({ channel: 'chrome', headless: false, args: ['--window-size=2220,1390', '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] }), p = await b.newPage({ viewport: { width: 2200, height: 1250 }, deviceScaleFactor: 1 });
  p.on('pageerror', e => console.log('!', e.message)); if (calls) await p.addInitScript(probe); await p.goto(url); ev = x => p.evaluate(x); close = () => b.close(); process.on('SIGTERM', () => b.close());
}
try {
  const t0 = Date.now(); let up = false; while (!up && Date.now() - t0 < (phone ? 180000 : 60000)) { up = await ev('!!((window.GenesisWorld&&GenesisWorld.view||window.view||{}).state)').catch(() => false); await sleep(200); } if (!up) throw new Error('the scene did not start');
  await ev(page); const say = o => { const l = JSON.stringify(o); console.log(l); fs.appendFileSync(out, l + '\n'); }; say({ start: Date.now() - t0, phone, webkit, url, fix, swaps }); if (fix) await ev(`(GenesisWorld.view||view).sharp&&(GenesisWorld.view||view).sharp(${+fix})`);
  for (const body of (list || Object.keys(WORLDS).join()).split(',')) for (const [name, q] of WORLDS[body] || []) {
    if (only && !only.split(',').includes(name)) continue;
    try { say({ at: `${body} ${name}`, ...await ev(`__pace(${JSON.stringify(body)},${JSON.stringify(q)},${limit ? limit * 1000 : phone ? 40000 : 12000})`) }); if (shots) { fs.mkdirSync(shots, { recursive: true }); for (const m of [true, false]) { if (!m) await sleep(2500); fs.writeFileSync(path.join(shots, `${body}-${name}-${m ? 'moving' : 'still'}.jpg`), Buffer.from((await ev(`__calls.shot(${m})`)).split(',')[1], 'base64')); } }
      if (variants) { const r = await ev(`__calls.variants((window.GenesisWorld && GenesisWorld.view) || window.view, ${fs.readFileSync(variants, 'utf8')})`); if (r.text) fs.writeFileSync(variants + '.txt', r.text); delete r.text; say({ variants: `${body} ${name}`, ...r }); }
      if (parts) say({ parts: `${body} ${name}`, ...await ev('__calls.parts((window.GenesisWorld && GenesisWorld.view) || window.view)') }); } catch (e) { say({ at: `${body} ${name}`, error: e.message.slice(0, 160) }); if (/no answer|crashed|closed/.test(e.message)) throw e; }
  }
} catch (e) { console.log('stopped:', e.message); } finally { await close(); } process.exit(0);
