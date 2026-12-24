// How long Direct3D's compiler takes for each program of holes.json, and whether the first drawing with it works.
import { chromium } from 'playwright'; import fs from 'node:fs'; import http from 'node:http';
const all = JSON.parse(fs.readFileSync(new URL('holes.json', import.meta.url))), part = +process.argv[2], parts = +process.argv[3], arg = process.argv[4] || '--use-angle=d3d11-warp';
http.createServer((q, r) => { r.writeHead(200, { 'content-type': 'text/html' }); r.end('<canvas width=4 height=4></canvas>'); }).listen(8011);
for (let i = part; i < all.length; i += parts) {
  const b = await chromium.launch({ ...(process.argv[4] ? {} : { channel: 'chrome', headless: false }), args: [arg, '--ignore-gpu-blocklist', '--enable-unsafe-swiftshader', '--disable-gpu-watchdog'] }), p = await b.newPage(); await p.goto('http://localhost:8011/');
  const r = await Promise.race([p.evaluate(async ([V, F]) => {
    const g = document.querySelector('canvas').getContext('webgl2'); g.getExtension('WEBGL_debug_shaders');
    const sh = (t, s) => { const x = g.createShader(t); g.shaderSource(x, s); g.compileShader(x); return x; }, t = performance.now(), v = sh(g.VERTEX_SHADER, V), f = sh(g.FRAGMENT_SHADER, F), q = g.createProgram(); g.attachShader(q, v); g.attachShader(q, f); g.linkProgram(q);
    const good = g.getProgramParameter(q, g.LINK_STATUS), ms = Math.round(performance.now() - t), log = [g.getProgramInfoLog(q), g.getShaderInfoLog(v), g.getShaderInfoLog(f)].join(' ').slice(0, 300); if (!good) return { good, ms, log };
    g.useProgram(q); const u = g.createBuffer(); g.bindBufferBase(g.UNIFORM_BUFFER, 0, u); g.bufferData(g.UNIFORM_BUFFER, 4096, g.DYNAMIC_DRAW); for (let i = 0; i < 5; ++i) { g.activeTexture(g.TEXTURE0 + i); g.bindTexture(g.TEXTURE_2D, g.createTexture()); g.texImage2D(g.TEXTURE_2D, 0, g.RGBA8, 1, 1, 0, g.RGBA, g.UNSIGNED_BYTE, new Uint8Array(4)); g.texParameteri(g.TEXTURE_2D, g.TEXTURE_MIN_FILTER, g.NEAREST); const l = g.getUniformLocation(q, 'tex' + i); if (l) g.uniform1i(l, i); }
    const d = performance.now(); g.drawArrays(g.TRIANGLES, 0, 3); const e = g.getError(); g.readPixels(0, 0, 1, 1, g.RGBA, g.UNSIGNED_BYTE, new Uint8Array(4)); return { good, ms, draw: Math.round(performance.now() - d), error: e, lost: g.isContextLost(), log };
  }, all[i].slice(1)), new Promise(ok => setTimeout(ok, 500000, { ms: 500000 }))]).catch(e => ({ log: 'ERR ' + e.message }));
  console.log('VAR', all[i][0], JSON.stringify(r)); await Promise.race([b.close(), new Promise(ok => setTimeout(ok, 5000))]).catch(() => {});
}
process.exit(0);
