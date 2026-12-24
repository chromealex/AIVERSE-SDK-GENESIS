import { chromium } from 'playwright'; import fs from 'node:fs'; import http from 'node:http'; import zlib from 'node:zlib';
const all = JSON.parse(zlib.gunzipSync(fs.readFileSync(new URL('var.json.gz', import.meta.url)))), [name, V, F] = all[+process.argv[2]];
http.createServer((q, r) => { r.writeHead(200, { 'content-type': 'text/html' }); r.end('<canvas></canvas>'); }).listen(8011);
const b = await chromium.launch({ channel: process.argv[3] || 'chrome', headless: false, args: ['--use-angle=d3d11-warp', '--ignore-gpu-blocklist', '--enable-logging=stderr', '--v=0'], logger: { isEnabled: n => n === 'browser', log: (n, s, m) => { m = String(m); if (/gpu|angle|d3d|error/i.test(m) && !/<launching>/.test(m)) console.log('#', m.slice(0, 3000)); } } }), p = await b.newPage(); p.on('console', m => console.log('>', m.text().slice(0, 2000))); await p.goto('http://localhost:8011/');
const r = await p.evaluate(async ([V, F]) => {
  const g = document.querySelector('canvas').getContext('webgl2'), par = g.getExtension('KHR_parallel_shader_compile'), dbg = g.getExtension('WEBGL_debug_shaders'), first = g.getExtension('WEBGL_provoking_vertex'); for (const e of ['EXT_color_buffer_float', 'OES_texture_float_linear']) g.getExtension(e);
  first.provokingVertexWEBGL(first.FIRST_VERTEX_CONVENTION_WEBGL); const say = [], t0 = performance.now(), T = () => Math.round(performance.now() - t0), wait = ms => new Promise(ok => setTimeout(ok, ms));
  const mk = (t, s) => { const x = g.createShader(t); g.shaderSource(x, s); g.compileShader(x); return x; }, v = mk(g.VERTEX_SHADER, V), f = mk(g.FRAGMENT_SHADER, F), q = g.createProgram(); g.attachShader(q, v); g.attachShader(q, f); g.linkProgram(q);
  while (!g.getProgramParameter(q, par.COMPLETION_STATUS_KHR) && T() < 400000 && !g.isContextLost()) await wait(50);
  say.push('ready ' + T() + ' ms, link ' + g.getProgramParameter(q, g.LINK_STATUS) + ' lost ' + g.isContextLost() + ' log [' + g.getProgramInfoLog(q) + '] [' + g.getShaderInfoLog(f) + ']');
  const hlsl = dbg.getTranslatedShaderSource(f);
  // every sampler a texture of its kind, every block a buffer
  g.useProgram(q); const n = g.getProgramParameter(q, g.ACTIVE_UNIFORMS), names = []; let unit = 0; for (let i = 0; i < n; i++) { const u = g.getActiveUniform(q, i); if (![g.SAMPLER_2D, g.SAMPLER_3D, g.SAMPLER_CUBE, g.SAMPLER_2D_ARRAY, g.SAMPLER_2D_SHADOW, g.SAMPLER_2D_ARRAY_SHADOW, g.INT_SAMPLER_2D, g.UNSIGNED_INT_SAMPLER_2D, g.UNSIGNED_INT_SAMPLER_2D_ARRAY].includes(u.type)) continue; names.push(u.name + ':' + u.type.toString(16)); g.uniform1i(g.getUniformLocation(q, u.name), unit++); }
  const m = g.getProgramParameter(q, g.ACTIVE_UNIFORM_BLOCKS); for (let i = 0; i < m; i++) { g.uniformBlockBinding(q, i, i); const x = g.createBuffer(); g.bindBufferBase(g.UNIFORM_BUFFER, i, x); g.bufferData(g.UNIFORM_BUFFER, g.getActiveUniformBlockParameter(q, i, g.UNIFORM_BLOCK_DATA_SIZE), g.STATIC_DRAW); }
  say.push('samplers ' + names.length + ' ' + names.join(' ')); say.push('blocks ' + m);
  const tex = () => { const t = g.createTexture(); g.activeTexture(g.TEXTURE31); g.bindTexture(g.TEXTURE_2D, t); g.texStorage2D(g.TEXTURE_2D, 1, g.RGBA16F, 64, 64); return t; };
  for (const [what, set] of [['one', [1]], ['two', [1, 1]], ['none and depth', []], ['canvas', null]]) {
    if (g.isContextLost()) break; let fb = null; if (set) { fb = g.createFramebuffer(); g.bindFramebuffer(g.FRAMEBUFFER, fb); set.forEach((_, i) => g.framebufferTexture2D(g.FRAMEBUFFER, g.COLOR_ATTACHMENT0 + i, g.TEXTURE_2D, tex(), 0)); const rb = g.createRenderbuffer(); g.bindRenderbuffer(g.RENDERBUFFER, rb); g.renderbufferStorage(g.RENDERBUFFER, g.DEPTH_COMPONENT24, 64, 64); g.framebufferRenderbuffer(g.FRAMEBUFFER, g.DEPTH_ATTACHMENT, g.RENDERBUFFER, rb); g.drawBuffers(set.length ? set.map((_, i) => g.COLOR_ATTACHMENT0 + i) : [g.NONE]); } else g.bindFramebuffer(g.FRAMEBUFFER, null);
    while (g.getError() && !g.isContextLost()) ; const t = performance.now(); g.drawArrays(g.TRIANGLES, 0, 3); const e = g.getError(); say.push(what + ': ' + Math.round(performance.now() - t) + ' ms error ' + e.toString(16) + ' lost ' + g.isContextLost()); await wait(500);
  }
  return { say, hlsl };
}, [V, F]).catch(e => ({ say: ['ERR ' + e.message], hlsl: '' }));
for (const s of r.say) console.log('SAY', name, s); fs.writeFileSync('ps.hlsl', r.hlsl || ''); console.log('SAY hlsl', (r.hlsl || '').length, ((r.hlsl || '').match(/@@[^@]*@@/g) || []).join()); process.exit(0);
