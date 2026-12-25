// How much memory the common scene takes on a long journey, what holds it, and whether it comes back.
//   node tools/bench/world_memory.mjs URL|DIR OUT.jsonl [--flights 30] [--limit 2000] [--growth 150] [--soft] [--size 2200x1250] [--jump] [--wait 25] [--only earth,mars] [--webkit] [--near] [--stand 60]
// URL: the site (?scene=new); DIR: what examples/world/build.sh made, with solar/, atlas/ and craft/ in it, served by the script itself.
// After every flight one line of JSON, megabytes: `renderer` and `gpu` are the two processes as the system counts them (footprint on a Mac,
// private pages on Linux), `engine` and `workers` the heaps of WebAssembly, `textures`, `buffers` and `targets` what the page asked the driver for.
// Beside OUT a picture of it, OUT.svg. Ends with 1 when the sum of both processes passes --limit, or when the second half of the journey,
// which visits the places of the first once more, stands more than --growth over it. --soft: no video card (a small picture, for the cloud).
// --webkit: in Safari's engine, on a Mac only (webkit_host.swift); there the peak of the page's process is known too.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { execFileSync } from 'node:child_process'; import { createRequire } from 'node:module'; import { spawn } from 'node:child_process'; import os from 'node:os'; import readline from 'node:readline';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const flights = +opt('--flights', 30), limit = +opt('--limit', 2000), growth = +opt('--growth', 150), wait = +opt('--wait', 25) * 1000, soft = flag('--soft'), webkit = flag('--webkit'), jump = flag('--jump'), near = flag('--near'), stand = +opt('--stand', 0), only = opt('--only', null), [W, H] = opt('--size', soft ? '480x300' : '2200x1250').split('x').map(Number), [where, out = 'memory.jsonl'] = args;
// Fifteen places, each with something of its own; then the same again. What is let go comes back, what leaks adds up.
let ROUTE = [['earth', {}], ['earth', { lat: 47, lon: 8.5, distance: 14e3, tilt: 45 }], ['earth', { lat: -3, lon: -62, distance: 60, tilt: 75 }], ['moon', { lat: 26.13, lon: 3.63, distance: 200, tilt: 60 }], ['mars', { lat: 43.732, lon: 40.863, distance: 90, tilt: 60 }], ['earth', { craft: 'hubble' }],
  ['earth', { lat: 48.8566, lon: 2.3535, distance: 400, tilt: 65 }], ['saturn', {}], ['titan', { lat: -10, lon: 168, distance: 3e3, tilt: 60 }], ['jupiter', { lat: 10, lon: 30, distance: 1e6, tilt: 60 }], ['europa', { lat: 12.08, lon: 14.107, distance: 3, tilt: 70 }], ['earth', { lat: -16.6, lon: 145.9, distance: 30, tilt: 78 }],
  ['venus', { lat: 20, lon: 30, distance: 5e3, tilt: 60 }], ['phobos', { lat: 5, lon: 20, distance: 300, tilt: 50 }], ['sun', {}]].filter(([b]) => !only || only.split(',').includes(b));
// --near: down to the ground of the Earth, where most of it is held: cities, a coast, sea ice from 850 m to 24, a forest, a reef.
if (near) ROUTE = [[48.8566, 2.3535, 400, 65], [48.8566, 2.3535, 60, 78], [19.4326, -99.1332, 300, 65], [20.21, -87.46, 500, 60], [20.21, -87.46, 30, 78], [-66.232949, -176.223791, 852, 60], [-66.232949, -176.223791, 150, 70], [-66.232949, -176.223791, 24, 78], [-3, -62, 60, 75], [-16.6, 145.9, 30, 78]].map(([lat, lon, distance, tilt]) => ['earth', { lat, lon, distance, tilt }]);
const require = createRequire(process.cwd() + '/'); let chromium; if (!webkit) for (const m of ['playwright', 'playwright-core']) try { chromium = require(m).chromium; if (chromium) break; } catch { }
const TYPES = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.webp': 'image/webp' };
let url = where; if (!/^https?:/.test(where)) { const srv = http.createServer((q, r) => { const f = path.join(where, decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html')); fs.readFile(f, (e, d) => { if (e) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': TYPES[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); }); await new Promise(ok => srv.listen(0, ok)); url = `http://localhost:${srv.address().port}/?${process.env.Q || ""}`; }
// Counts what the page asks the driver for, by kind; and listens to the workers of the ground, which tell the size of their heaps.
const count = () => {
  const book = window.__book = { tex: new Map(), buf: new Map(), rb: new Map(), heaps: new Map(), workers: 0 }, P = WebGL2RenderingContext.prototype, cur = new WeakMap(); let n = 0;
  const G = P, size = f => ({ [G.RGBA8]: 4, [G.SRGB8_ALPHA8]: 4, [G.RGBA]: 4, [G.RGB]: 4, [G.RGB8]: 4, [G.RGBA16F]: 8, [G.RGBA32F]: 16, [G.R8]: 1, [G.RED]: 1, [G.RG8]: 2, [G.R16F]: 2, [G.RG16F]: 4, [G.R32F]: 4, [G.RG32F]: 8, [G.R11F_G11F_B10F]: 4, [G.RGB10_A2]: 4, [G.DEPTH_COMPONENT16]: 2, [G.DEPTH_COMPONENT24]: 4, [G.DEPTH_COMPONENT32F]: 4, [G.DEPTH24_STENCIL8]: 4, [G.DEPTH32F_STENCIL8]: 8, [G.R32UI]: 4, [G.RGBA32UI]: 16, [G.R8UI]: 1 }[f] || 4);
  const wrap = (k, f) => { const real = P[k]; P[k] = function (...a) { const r = real.apply(this, a); try { f(this, a, r); } catch { } return r; }; }, state = gl => { let s = cur.get(gl); if (!s) cur.set(gl, s = { unit: 0, tex: {}, buf: {}, rb: null }); return s; };
  const base = t => t >= G.TEXTURE_CUBE_MAP_POSITIVE_X && t <= G.TEXTURE_CUBE_MAP_NEGATIVE_Z ? G.TEXTURE_CUBE_MAP : t, tex = (gl, t) => state(gl).tex[state(gl).unit + ' ' + base(t)];
  wrap('activeTexture', (gl, [u]) => state(gl).unit = u); wrap('bindTexture', (gl, [t, x]) => state(gl).tex[state(gl).unit + ' ' + t] = x);
  const level = (gl, t, l, f, w, h, d) => { const x = tex(gl, t); if (!x) return; let e = book.tex.get(x); if (!e) book.tex.set(x, e = { n: ++n, levels: {}, name: '' }); e.levels[t + ' ' + l] = w * h * d * size(f); if (!l) e.name = `${w}x${h}${d > 1 ? 'x' + d : ''} ${size(f)}`; };
  wrap('texImage2D', (gl, a) => a.length > 6 ? level(gl, a[0], a[1], a[2], a[3], a[4], 1) : level(gl, a[0], a[1], a[2], a[5].width, a[5].height, 1)); wrap('texImage3D', (gl, a) => level(gl, a[0], a[1], a[2], a[3], a[4], a[5]));
  wrap('texStorage2D', (gl, [t, ls, f, w, h]) => { for (let l = 0; l < ls; l++) level(gl, t, l, f, Math.max(1, w >> l), Math.max(1, h >> l), t === G.TEXTURE_CUBE_MAP ? 6 : 1); });
  wrap('texStorage3D', (gl, [t, ls, f, w, h, d]) => { for (let l = 0; l < ls; l++) level(gl, t, l, f, Math.max(1, w >> l), Math.max(1, h >> l), t === G.TEXTURE_3D ? Math.max(1, d >> l) : d); });
  const packed = (gl, t, l, w, h, d, bytes) => { level(gl, t, l, G.R8, w, h, d); book.tex.get(tex(gl, t)).levels[t + ' ' + l] = bytes; };
  wrap('compressedTexImage2D', (gl, a) => packed(gl, a[0], a[1], a[3], a[4], 1, a[8] || (a[6].byteLength ?? a[6]))); wrap('compressedTexImage3D', (gl, a) => packed(gl, a[0], a[1], a[3], a[4], a[5], a[9] || (a[7].byteLength ?? a[7])));
  wrap('generateMipmap', (gl, [t]) => { const e = book.tex.get(tex(gl, t)); if (e) { const l0 = Object.entries(e.levels).filter(([k]) => k.endsWith(' 0')).reduce((s, [, v]) => s + v, 0); e.levels = { [t + ' 0']: l0, mips: l0 / 3 }; } });
  wrap('deleteTexture', (gl, [x]) => book.tex.delete(x));
  wrap('bindBuffer', (gl, [t, b]) => state(gl).buf[t] = b); wrap('bindBufferBase', (gl, [t, , b]) => state(gl).buf[t] = b); wrap('bindBufferRange', (gl, [t, , b]) => state(gl).buf[t] = b); wrap('bindVertexArray', gl => delete state(gl).buf[G.ELEMENT_ARRAY_BUFFER]);
  wrap('bufferData', (gl, a) => { const b = a[0] === G.ELEMENT_ARRAY_BUFFER ? gl.getParameter(gl.ELEMENT_ARRAY_BUFFER_BINDING) : state(gl).buf[a[0]]; if (b) book.buf.set(b, a[4] ? a[4] * (a[1].BYTES_PER_ELEMENT || 1) : typeof a[1] === 'number' ? a[1] : a[1].byteLength - (a[3] || 0) * (a[1].BYTES_PER_ELEMENT || 1)); }); wrap('deleteBuffer', (gl, [b]) => book.buf.delete(b));
  wrap('bindRenderbuffer', (gl, [, r]) => state(gl).rb = r); wrap('renderbufferStorage', (gl, [, f, w, h]) => book.rb.set(state(gl).rb, w * h * size(f))); wrap('renderbufferStorageMultisample', (gl, [, s, f, w, h]) => book.rb.set(state(gl).rb, w * h * size(f) * Math.max(1, s))); wrap('deleteRenderbuffer', (gl, [r]) => book.rb.delete(r));
  const Own = Worker; window.Worker = class extends Own { constructor(...a) { super(...a); const id = this.own = ++book.workers; book.heaps.set(id, 0); this.addEventListener('message', e => { if (e.data && e.data.heap) book.heaps.set(id, e.data.heap); }); } terminate() { book.heaps.delete(this.own); super.terminate(); } };
  window.__memory = top => {
    const MB = 1e6, sum = m => [...m.values()].reduce((a, b) => a + b, 0), bytes = e => Object.values(e.levels).reduce((a, b) => a + b, 0), kinds = new Map(), v = (window.GenesisWorld && GenesisWorld.view) || window.view, own = v && v.memory ? v.memory() : null; let all = 0;
    for (const e of book.tex.values()) { const b = bytes(e), k = kinds.get(e.name) || [0, 0]; all += b; kinds.set(e.name, [k[0] + 1, k[1] + b]); }
    const r = x => Math.round(x / MB), M = window.__engine || window.Module;
    return { engine: M && M.HEAPU8 ? r(M.HEAPU8.length) : null, js: performance.memory ? r(performance.memory.usedJSHeapSize) : null, workers: own && own.workers ? r(own.workers.reduce((a, b) => a + b, 0)) : r(sum(book.heaps)), each: own && own.workers.map(r) || [...book.heaps.values()].map(r), textures: r(all), count: book.tex.size, buffers: r(sum(book.buf)), targets: r(sum(book.rb)), top: top ? [...kinds].sort((a, b) => b[1][1] - a[1][1]).slice(0, top).map(([k, [c, b]]) => `${k} ×${c} ${r(b)}`) : undefined };
  };
};
let bad = 0, ev, weighs, close; const rows = [];
/// Megabytes of a process as the system's own monitor shows them.
const weigh = pid => { try { if (process.platform === 'darwin') { const m = /Footprint:\s*([\d.]+)\s*(KB|MB|GB)/i.exec(execFileSync('footprint', ['-p', String(pid)], { encoding: 'utf8', maxBuffer: 1 << 26 })); return Math.round(m[1] * { KB: 1 / 1024, MB: 1, GB: 1024 }[m[2].toUpperCase()] * 1.048576); }
  return Math.round([...fs.readFileSync(`/proc/${pid}/smaps_rollup`, 'utf8').matchAll(/Private_\w+:\s+(\d+)/g)].reduce((s, m) => s + +m[1], 0) * 1024 / 1e6); } catch { return 0; } };
if (webkit) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'world-memory-')), before = path.join(dir, 'count.js'); fs.writeFileSync(before, `(${count})()`);
  const host = spawn('swift', [new URL('webkit_host.swift', import.meta.url).pathname, url, before, String(W), String(H)], { stdio: ['pipe', 'pipe', 'inherit'] }), wait = []; let gone = null;
  readline.createInterface({ input: host.stdout }).on('line', l => { let m; try { m = JSON.parse(l); } catch { return; } if (m.crashed) console.log('the page has crashed'); const w = wait.shift(); if (w) m.error ? w[1](new Error(m.error)) : w[0](m.value); });
  host.on('exit', () => { gone = new Error('the window is gone'); for (const w of wait) w[1](gone); }); const next = () => new Promise((ok, no) => gone ? no(gone) : wait.push([ok, no])), ask = l => { const p = next(); host.stdin.write(l.replace(/\n\s*/g, ' ') + '\n'); return p; };
  close = async () => { host.kill(); fs.rmSync(dir, { recursive: true, force: true }); }; await next(); ev = ask; weighs = async () => { const w = await ask(':weigh'); return { renderer: w.renderer.now || 0, gpu: w.gpu.now || 0, peak: w.renderer.peak }; };
} else {
  const browser = await chromium.launch(soft ? { args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] } : { channel: 'chrome', headless: false, args: [`--window-size=${W + 20},${H + 140}`, '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] });
  close = () => browser.close(); const page = await browser.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: 1 }); await page.addInitScript(count); page.on('pageerror', e => console.log('!', e.message)); page.on('crash', () => { console.log('the page has crashed'); process.exit(1); });
  await page.goto(url); ev = x => page.evaluate(x); const root = await browser.newBrowserCDPSession();
  weighs = async () => { const all = (await root.send('SystemInfo.getProcessInfo')).processInfo, most = t => Math.max(0, ...all.filter(p => p.type === t).map(p => weigh(p.id))); return { renderer: most('renderer'), gpu: most('GPU') }; };
}
process.on('SIGTERM', async () => { await close(); process.exit(1); });
try {
  const V = '((window.GenesisWorld&&GenesisWorld.view)||window.view)', t0 = Date.now(); while (!await ev(`!!(${V}||{}).state`)) { if (Date.now() - t0 > 90000) throw new Error('the scene did not start'); await new Promise(r => setTimeout(r, 300)); }
  fs.writeFileSync(out, '');
  // --stand: the page as it opens, seconds later, before anybody touches it. Not counted among the flights.
  if (stand) { await new Promise(r => setTimeout(r, stand * 1000)); const row = { flight: 0, at: 'opened', s: stand, share: +(await ev(`${V}.state().share`)).toFixed(2), ...await weighs(), ...await ev('__memory(24)') }; row.sum = row.renderer + row.gpu; console.log(JSON.stringify(row)); fs.appendFileSync(out, JSON.stringify(row) + '\n'); }
  for (let i = 0; i < flights; i++) {
    const [body, q] = ROUTE[i % ROUTE.length], t0 = Date.now(); let made = true;
    if (q.craft) made = await ev(`!!${V}.craft(${JSON.stringify(q.craft)},undefined,${!jump})`); else if (!q.distance) await ev(`void ${V}.show('${body}',${!jump})`); else await ev(`void ${V}.go(${JSON.stringify({ body, ...q, fly: !jump })})`);
    let s; do { await new Promise(r => setTimeout(r, 500)); s = await ev(`${V}.state()`); } while ((s.flying || s.share < .98 || Date.now() - t0 < 2500) && Date.now() - t0 < wait);
    await new Promise(r => setTimeout(r, 500));
    const row = { flight: i + 1, at: q.craft || `${near ? q.lat.toFixed(0) + ' ' + q.lon.toFixed(0) : body} ${q.distance || ''}`.trim(), made, s: +((Date.now() - t0) / 1000).toFixed(1), share: +s.share.toFixed(2), tiles: s.tiles, ...await weighs(), ...await ev(`__memory(${i === flights - 1 || process.env.TOP ? 24 : 0})`) };
    row.sum = row.renderer + row.gpu; rows.push(row); console.log(JSON.stringify(row)); fs.appendFileSync(out, JSON.stringify(row) + '\n');
  }
  const n = ROUTE.length, top = Math.max(...rows.map(r => r.sum)), grown = rows.length >= 2 * n ? rows.slice(n, 2 * n).reduce((a, r, k) => a + r.sum - rows[k].sum, 0) / n : 0;
  if (top > limit) { bad++; console.log(`FAIL: ${top} MB, the limit is ${limit}`); } if (grown > growth) { bad++; console.log(`FAIL: the second round stands ${Math.round(grown)} MB over the first, allowed ${growth}`); }
  console.log(`${rows.length} flights, at most ${top} MB, second round ${grown >= 0 ? '+' : ''}${Math.round(grown)} MB: ${bad ? 'too much' : 'good'}`);
  const X = k => 60 + k * 880 / Math.max(1, rows.length - 1), high = Math.max(top, limit) * 1.08, Y = v => 360 - v / high * 320, line = (k, c, dash = '') => `<polyline fill="none" stroke="${c}" stroke-width="2.5" ${dash} points="${rows.map((r, j) => `${X(j).toFixed(1)},${Y(r[k]).toFixed(1)}`).join(' ')}"/><text x="945" y="${(Y(rows.at(-1)[k]) + 4).toFixed(0)}" fill="${c}">${k} ${rows.at(-1)[k]}</text>`;
  fs.writeFileSync(out.replace(/\.jsonl$/, '') + '.svg', `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 480" font-family="sans-serif" font-size="12"><rect width="1080" height="480" fill="#fff"/>${[0, .25, .5, .75, 1].map(k => `<path d="M60 ${Y(k * limit)}H940" stroke="#ddd"/><text x="52" y="${Y(k * limit) + 4}" text-anchor="end" fill="#555">${Math.round(k * limit)}</text>`).join('')}<path d="M60 ${Y(limit)}H940" stroke="#c00" stroke-dasharray="6 5"/><text x="64" y="${Y(limit) - 5}" fill="#c00">limit, MB</text>${line('sum', '#111')}${line('renderer', '#2a6fdb')}${line('workers', '#c46a00')}${line('gpu', '#1d8a4a')}${rows.map((r, j) => `<text transform="translate(${X(j) + 3} 372) rotate(60)" fill="#555">${r.at}</text>`).join('')}</svg>`);
} catch (e) { bad++; console.log('stopped:', e.message); } finally { await close(); } process.exit(bad ? 1 : 0);
