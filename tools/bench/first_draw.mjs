// What a program of the scene costs before it draws: how long building it holds the picture, and how long its first drawing does. Can that be done behind a running picture, and how long may a program be so that nobody feels it?
//   node tools/bench/first_draw.mjs --capture PROGRAMS.json SITE [--from 445] [--to 497] [--rest DIR]      the programs the film draws first in these seconds, longest first (Playwright, no card needed)
//   node tools/bench/first_draw.mjs PROGRAMS.json OUT.json [--safari] [--card] [--most 6]
// A small animation runs, and the wait of its picture (readPixels) is taken every frame. Every program gets a number of its own each time, so that no cache of the driver knows it.
//   built: built in the background, asked whether ready; first: drawn once onto 4 by 4 points; again: the second time; worker: built and drawn in another thread with its own canvas; after: the same program then in the page.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { page } from './page.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; }, wait = ms => new Promise(ok => setTimeout(ok, ms));
const capture = opt('--capture', null), from = +opt('--from', 445), to = +opt('--to', 497), rest = opt('--rest', null), safari = flag('--safari'), card = flag('--card'), most = +opt('--most', 6);
const TYPES = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.css': 'text/css', '.json': 'application/json', '.svg': 'image/svg+xml' };
const serve = get => new Promise(ok => { const srv = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split('?')[0]).replace(/\.\./g, '').replace(/\/$/, '/index.html'), d = get(u); if (!d) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': TYPES[path.extname(u)] || 'application/octet-stream' }); r.end(d); }); srv.listen(0, '127.0.0.1', () => ok({ url: `http://127.0.0.1:${srv.address().port}/`, stop: () => srv.close() })); });

/// Runs in front of the page: the sources of every program, once it draws.
function keep() {
  const P = WebGL2RenderingContext.prototype, text = new WeakMap(), parts = new WeakMap(), seen = new WeakSet(), wrap = (k, f) => { const was = P[k]; P[k] = function (...a) { f(this, ...a); return was.apply(this, a); }; }; let now = null; window.DRAWN = [];
  wrap('shaderSource', (g, s, t) => text.set(s, t)); wrap('attachShader', (g, p, s) => parts.set(p, [...parts.get(p) || [], text.get(s) || ''])); wrap('useProgram', (g, p) => { now = p; });
  for (const k of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced', 'drawRangeElements']) wrap(k, () => { if (!now || seen.has(now)) return; seen.add(now); const f = window.GenesisUniverse; DRAWN.push([f && f.on ? +f.s.toFixed(1) : -1, ...parts.get(now) || []]); });
}
/// For the page of the trial and for its worker.
function trial() {
  self.make = (gl, vs, fs) => { const p = gl.createProgram(); for (const [k, t] of [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]]) { const s = gl.createShader(k); gl.shaderSource(s, t); gl.compileShader(s); gl.attachShader(p, s); } gl.linkProgram(p); return p; };
  self.target = gl => { const f = gl.createFramebuffer(), t = gl.createTexture(), d = gl.createRenderbuffer(); gl.getExtension('EXT_color_buffer_float'); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA16F, 4, 4); gl.bindRenderbuffer(gl.RENDERBUFFER, d); gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT32F, 4, 4); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t, 0); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, d); gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.bindTexture(gl.TEXTURE_2D, null); const u = gl.createBuffer(); gl.bindBuffer(gl.UNIFORM_BUFFER, u); gl.bufferData(gl.UNIFORM_BUFFER, 65536, gl.STATIC_DRAW); gl.bindBuffer(gl.UNIFORM_BUFFER, null); return { f, u }; };
  // Nothing is bound but empty blocks: every sampler has a unit of its own, for two kinds on one unit are an error.
  self.dress = (gl, p, o) => { gl.useProgram(p); let unit = 0; for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i < n; i++) { const a = gl.getActiveUniform(p, i), l = gl.getUniformLocation(p, a.name); if (l && [gl.SAMPLER_2D, gl.SAMPLER_3D, gl.SAMPLER_CUBE, gl.SAMPLER_2D_SHADOW, gl.SAMPLER_2D_ARRAY, gl.SAMPLER_2D_ARRAY_SHADOW, gl.SAMPLER_CUBE_SHADOW, gl.INT_SAMPLER_2D, gl.INT_SAMPLER_3D, gl.INT_SAMPLER_CUBE, gl.INT_SAMPLER_2D_ARRAY, gl.UNSIGNED_INT_SAMPLER_2D, gl.UNSIGNED_INT_SAMPLER_3D, gl.UNSIGNED_INT_SAMPLER_CUBE, gl.UNSIGNED_INT_SAMPLER_2D_ARRAY].includes(a.type)) { const v = []; for (let k = 0; k < a.size; k++) v.push(unit++); gl.uniform1iv(l, v); } }
    for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORM_BLOCKS); i < n; i++) { gl.uniformBlockBinding(p, i, i); gl.bindBufferBase(gl.UNIFORM_BUFFER, i, o.u); }
    for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_ATTRIBUTES); i < n; i++) { const a = gl.getActiveAttrib(p, i), l = gl.getAttribLocation(p, a.name); if (l < 0) continue; if ([gl.INT, gl.INT_VEC2, gl.INT_VEC3, gl.INT_VEC4].includes(a.type)) gl.vertexAttribI4i(l, 0, 0, 0, 0); else if ([gl.UNSIGNED_INT, gl.UNSIGNED_INT_VEC2, gl.UNSIGNED_INT_VEC3, gl.UNSIGNED_INT_VEC4].includes(a.type)) gl.vertexAttribI4ui(l, 0, 0, 0, 0); else gl.vertexAttrib4f(l, 0, 0, 0, 1); } };
  self.once = (gl, o) => { gl.bindFramebuffer(gl.FRAMEBUFFER, o.f); gl.viewport(0, 0, 4, 4); gl.enable(gl.DEPTH_TEST); gl.drawArrays(gl.TRIANGLES, 0, 3); const e = gl.getError(); gl.bindFramebuffer(gl.FRAMEBUFFER, null); return e; };
  self.ready = async (gl, p) => { const x = gl.getExtension('KHR_parallel_shader_compile'); while (x && !gl.getProgramParameter(p, x.COMPLETION_STATUS_KHR)) await new Promise(ok => setTimeout(ok, 8)); if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p) || 'not linked'); };
  self.done = gl => gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(4));
  self.salted = t => { const i = t.lastIndexOf('}'); return t.slice(0, i) + ` if (gl_FragCoord.x < -${(2 + Math.random() * 1e5).toFixed(4)}) discard; ` + t.slice(i); };
}
function helper() {
  let gl, o; onmessage = async e => { try {
    if (!gl) { gl = new OffscreenCanvas(8, 8).getContext('webgl2'); if (!gl) throw new Error('no webgl2 in a worker'); o = target(gl); }
    const a = performance.now(), p = make(gl, ...e.data); await ready(gl, p); const b = performance.now(); dress(gl, p, o); const bad = once(gl, o); done(gl); postMessage({ built: Math.round(b - a), drawn: Math.round(performance.now() - b), bad });
  } catch (x) { postMessage({ error: String(x.message || x) }); } };
}
function show(threads) {
  const waited = ms => new Promise(ok => setTimeout(ok, ms)), V = '#version 300 es\n', gl = document.querySelector('canvas').getContext('webgl2'), o = target(gl); let longest = 0, last = 0, busy = null;
  const easy = make(gl, V + 'void main(){ gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.); }', V + 'precision highp float; uniform float t; out vec4 o; void main(){ o=vec4(fract(t),gl_FragCoord.xy/300.,1.); }'), t = gl.getUniformLocation(easy, 't');
  // From the points of one picture being here to those of the next: a card that is held shows there.
  const turn = () => { requestAnimationFrame(turn); if (busy) { const f = busy; busy = null; f(); } gl.useProgram(easy); gl.disable(gl.DEPTH_TEST); gl.viewport(0, 0, 300, 200); gl.uniform1f(t, performance.now() / 1000); gl.drawArrays(gl.TRIANGLES, 0, 3); done(gl); const now = performance.now(); if (last) longest = Math.max(longest, now - last); last = now; }; requestAnimationFrame(turn);
  /// f begins inside a picture: the longest wait from then until a fifth of a second after its end.
  const felt = async f => { await waited(150); longest = 0; const from = performance.now(); let out, took; await new Promise((ok, no) => { busy = async () => { try { out = await f(); took = performance.now() - from; ok(); } catch (x) { no(x); } }; }); await waited(200); return { longest: Math.round(longest), took: Math.round(took), out }; };
  const work = new Worker(threads), over = m => new Promise(ok => { work.onmessage = e => ok(e.data); work.onerror = e => ok({ error: e.message }); work.postMessage(m); });
  window.OUT = { rows: [], parallel: !!gl.getExtension('KHR_parallel_shader_compile') }; const x = gl.getExtension('WEBGL_debug_renderer_info'); OUT.renderer = String(gl.getParameter(x ? x.UNMASKED_RENDERER_WEBGL : gl.RENDERER));
  (async () => { try {
    const list = await (await fetch('programs.json')).json(); await over([V + 'void main(){ gl_Position=vec4(0.); }', V + 'precision highp float; out vec4 o; void main(){ o=vec4(1.); }']); OUT.still = (await felt(() => waited(400))).longest;
    for (const [, vs, fs] of list) { const r = { size: vs.length + fs.length, end: fs.slice(-50).replace(/\s+/g, ' ') }; OUT.rows.push(r); try {
      const a = salted(fs); let p; r.built = await felt(async () => { p = make(gl, vs, a); await ready(gl, p); }); await felt(() => dress(gl, p, o)); const draw = () => { gl.useProgram(p); return once(gl, o); }; r.first = await felt(draw); r.again = await felt(draw);
      const b = salted(fs); r.worker = await felt(() => over([vs, b])); let q; r.rebuilt = await felt(async () => { q = make(gl, vs, b); await ready(gl, q); }); await felt(() => dress(gl, q, o)); r.after = await felt(() => { gl.useProgram(q); return once(gl, o); });
    } catch (x) { r.error = String(x.message || x); } } OUT.over = true; } catch (x) { OUT.failed = String(x.stack || x); } })();
}
const PAGE = `<!DOCTYPE html><canvas width=300 height=200></canvas><script>(${trial})(); (${show})(URL.createObjectURL(new Blob([${JSON.stringify(`(${trial})(); (${helper})();`)}], { type: 'text/javascript' })));</script>`;

if (capture) {
  const [site] = args, srv = await serve(u => { const f = [site + u, rest && rest + u].find(f => f && fs.existsSync(f)); return f && fs.readFileSync(f); }), p = await page(srv.url, { W: 480, H: 300, before: `(${keep})()` });
  try {
    while (!await p.ask('!!(window.GenesisWorld && GenesisWorld.view && window.GENESIS_UNIVERSE && window.GENESIS_EXPLORE && GENESIS_EXPLORE.at)')) await wait(500);
    await p.ask(`(GENESIS_UNIVERSE(${from}), 1)`); for (let i = 0; i < 300 && await p.ask('window.GenesisUniverse ? GenesisUniverse.s : 0') < to; i++) await wait(1000);
    const all = (await p.ask('DRAWN')).filter(d => d[0] >= 0 && d.length === 3).sort((a, b) => b[1].length + b[2].length - a[1].length - a[2].length); fs.writeFileSync(capture, JSON.stringify(all)); console.log(`${all.length} programs, the longest ${all.slice(0, 5).map(d => d[1].length + d[2].length).join(', ')}`);
  } finally { await p.stop(); srv.stop(); }
} else {
  const [list, out] = args, all = JSON.parse(fs.readFileSync(list, 'utf8')), step = Math.max(1, (all.length - 1) / Math.max(1, most - 1)), some = [...new Set(Array.from({ length: Math.min(most, all.length) }, (_, i) => Math.round(i * step)))].map(i => all[i]);      // from the longest to the shortest
  const srv = await serve(u => u === '/index.html' ? PAGE : u === '/programs.json' ? JSON.stringify(some) : null), p = await page(srv.url, { safari, card, W: 640, H: 400, out }); let r;
  try { for (let i = 0; i < 280; i++) { await wait(1000); r = JSON.parse(await p.ask('JSON.stringify(window.OUT || {})')); if (r.over || r.failed) break; } } finally { await p.stop(); srv.stop(); }
  fs.writeFileSync(out, JSON.stringify(r)); const v = x => x ? `${x.longest}` : '';
  console.log(`${r.renderer}; Safari: ${safari}; background building: ${r.parallel}; at rest ${r.still} ms${r.failed ? '; failed: ' + r.failed : ''}\n\nLongest wait of the picture, ms.\n| Signs | built (all of it) | first drawing | second | whole in a worker (built, drawn there) | built after the worker | first drawing after the worker | |\n|---|---|---|---|---|---|---|---|`);
  for (const x of r.rows) console.log(`| ${x.size} | ${v(x.built)} (${x.built?.took}) | ${v(x.first)}${x.first?.out ? ' GL ' + x.first.out : ''} | ${v(x.again)} | ${v(x.worker)} (${x.worker?.out?.error || `${x.worker?.out?.built}, ${x.worker?.out?.drawn}`}) | ${v(x.rebuilt)} (${x.rebuilt?.took}) | ${v(x.after)} | ${x.error || x.end.replace(/\|/g, '/')} |`);
  process.exit(r.over ? 0 : 2);
}
