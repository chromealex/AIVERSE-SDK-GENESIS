import { chromium } from 'playwright'; import fs from 'node:fs'; import http from 'node:http'; import zlib from 'node:zlib';
const all = JSON.parse(zlib.gunzipSync(fs.readFileSync(new URL('var.json.gz', import.meta.url)))), [, , part, parts, port] = process.argv.map(Number), LIMIT = 240000;
http.createServer((q, r) => { r.writeHead(200, { 'content-type': 'text/html' }); r.end('<canvas></canvas>'); }).listen(port);
for (let i = part; i < all.length; i += parts) {
  const b = await chromium.launch({ channel: 'chrome', headless: false, args: ['--use-angle=d3d11-warp', '--ignore-gpu-blocklist', '--disable-gpu-watchdog'] }), p = await b.newPage(); await p.goto(`http://localhost:${port}/`);
  const r = await Promise.race([p.evaluate(async ([V, F]) => {
    const g = document.querySelector('canvas').getContext('webgl2'); for (const e of ['EXT_color_buffer_float', 'OES_texture_float_linear', 'WEBGL_provoking_vertex', 'WEBGL_debug_shaders']) g.getExtension(e);
    const mk = (t, s) => { const x = g.createShader(t); g.shaderSource(x, s); g.compileShader(x); return x; }, make = (V, F) => { const v = mk(g.VERTEX_SHADER, V), f = mk(g.FRAGMENT_SHADER, F), q = g.createProgram(), t = performance.now(); g.attachShader(q, v); g.attachShader(q, f); g.linkProgram(q); const good = g.getProgramParameter(q, g.LINK_STATUS); return { good, ms: Math.round(performance.now() - t), log: [g.getProgramInfoLog(q), g.getShaderInfoLog(v), g.getShaderInfoLog(f)].join('\n').slice(0, 300), hlsl: g.getExtension('WEBGL_debug_shaders').getTranslatedShaderSource(f).length }; };
    make('#version 300 es\nvoid main(){gl_Position=vec4(0.);}', '#version 300 es\nprecision highp float;out vec4 o;void main(){o=vec4(1.);}'); const f = make(V, '#version 300 es\nprecision highp float;out vec4 o;void main(){o=vec4(1.);}'); const w = make(V, F); w.vertex = f.ms; return w; }, all[i].slice(1)), new Promise(ok => setTimeout(ok, LIMIT, { ms: LIMIT }))]).catch(e => ({ log: 'ERR ' + e.message }));
  console.log('VAR', all[i][0], r.ms, 'ms good', r.good, 'vertex', r.vertex, 'hlsl', r.hlsl, (r.log || '').replace(/\s+/g, ' ').slice(0, 260)); await Promise.race([b.close(), new Promise(ok => setTimeout(ok, 5000))]).catch(() => {});
}
process.exit(0);
