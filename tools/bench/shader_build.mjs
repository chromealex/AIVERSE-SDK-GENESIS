// How long the browser builds one fragment shader, alone, without the site: on Windows that is the compiler of Direct3D, and it alone tells whether a long shader can go out.
// Here:     node tools/bench/shader_build.mjs a.fs b.fs
// Windows:  node tools/bench/shader_build.mjs --pack a.fs b.fs > packed.txt; gh api -X POST repos/O/R/actions/workflows/windows-start.yml/dispatches -f ref=BRANCH -F 'inputs[shaders]=@packed.txt'
// The text is the whole one that goes to the card (natively MESA_SHADER_DUMP_PATH=dir writes it), drawn as one triangle over the picture; it may read a varying vUv, blocks and textures, all of them empty.
// SECONDS: how long to wait for one, 150; HLSL=1 writes out what Direct3D is given, packed with brotli, in base64.
import fs from 'node:fs'; import zlib from 'node:zlib'; import path from 'node:path';
const args = process.argv.slice(2), name = f => path.basename(f).replace(/\.\w+$/, '');
if (args[0] === '--pack') { const all = Object.fromEntries(args.slice(1).map(f => [name(f), fs.readFileSync(f, 'utf8')])); process.stdout.write(zlib.brotliCompressSync(JSON.stringify(all), { params: { [zlib.constants.BROTLI_PARAM_LGWIN]: 24, [zlib.constants.BROTLI_PARAM_QUALITY]: 11 } }).toString('base64')); process.exit(); }
const { chromium } = await import('playwright').catch(async () => (await import('node:module')).createRequire(import.meta.url)('playwright'));
const texts = process.env.SHADERS ? JSON.parse(zlib.brotliDecompressSync(Buffer.from(process.env.SHADERS, 'base64')).toString()) : Object.fromEntries(args.map(f => [name(f), fs.readFileSync(f, 'utf8')]));
const angle = process.env.ANGLE || (process.platform === 'win32' ? 'd3d11-warp' : 'swiftshader'), secs = +(process.env.SECONDS || 150);
const build = async (id, text) => {
  const b = await chromium.launch({ ...(process.env.CHANNEL ? { channel: process.env.CHANNEL } : {}), args: [`--use-angle=${angle}`, '--ignore-gpu-blocklist', '--enable-unsafe-swiftshader', '--disable-gpu-watchdog'] }), p = await b.newPage(); await p.setContent('<canvas width=64 height=64></canvas>');
  const work = p.evaluate(async ([text, hlsl]) => {
    const g = document.querySelector('canvas').getContext('webgl2'), card = g.getExtension('WEBGL_debug_renderer_info'), later = g.getExtension('KHR_parallel_shader_compile'), o = { card: g.getParameter(card.UNMASKED_RENDERER_WEBGL) }, pr = g.createProgram(), start = performance.now();
    const add = (k, s) => { const x = g.createShader(k); g.shaderSource(x, s); g.compileShader(x); g.attachShader(pr, x); return x; }; add(g.VERTEX_SHADER, '#version 300 es\nout vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }');
    const f = add(g.FRAGMENT_SHADER, text), tell = g.getExtension('WEBGL_debug_shaders'), told = tell ? tell.getTranslatedShaderSource(f) : ''; o.given = told.length; if (hlsl) console.log('HLSL ' + told); o.fault = (g.getShaderInfoLog(f) || '').slice(0, 400); g.linkProgram(pr);
    if (later) while (!g.getProgramParameter(pr, later.COMPLETION_STATUS_KHR)) await new Promise(ok => setTimeout(ok, 50)); o.good = g.getProgramParameter(pr, g.LINK_STATUS); o.build = Math.round(performance.now() - start); o.log = (g.getProgramInfoLog(pr) || '').slice(0, 600); if (!o.good) return o;
    const u = g.createBuffer(); g.bindBuffer(g.UNIFORM_BUFFER, u); g.bufferData(g.UNIFORM_BUFFER, 65536, g.STATIC_DRAW); for (let i = 0; i < g.getProgramParameter(pr, g.ACTIVE_UNIFORM_BLOCKS); i++) { g.uniformBlockBinding(pr, i, i); g.bindBufferBase(g.UNIFORM_BUFFER, i, u); }
    const at = performance.now(); g.useProgram(pr); g.enable(g.SCISSOR_TEST); g.scissor(0, 0, 1, 1); g.drawArrays(g.TRIANGLES, 0, 3); g.readPixels(0, 0, 1, 1, g.RGBA, g.UNSIGNED_BYTE, new Uint8Array(4)); o.first = Math.round(performance.now() - at); o.err = g.getError(); o.lost = g.isContextLost(); return o;
  }, [text, !!process.env.HLSL]);
  if (process.env.HLSL) p.on('console', m => { const t = m.text(); if (t.startsWith('HLSL ')) console.log('HLSL', id, zlib.brotliCompressSync(t.slice(5)).toString('base64')); });
  let clock; const r = await Promise.race([work.catch(e => ({ why: e.message.slice(0, 300) })), new Promise(ok => { clock = setTimeout(() => ok({ late: `not built in ${secs} s` }), secs * 1000); })]); clearTimeout(clock);
  console.log(id, text.length, JSON.stringify(r)); await Promise.race([b.close(), new Promise(ok => setTimeout(ok, 5000))]); return r;
};
// Three at a time: each build takes one core.
const queue = Object.entries(texts); let bad = 0; await Promise.all([0, 1, 2].map(async () => { while (queue.length) { const r = await build(...queue.shift()); if (!r.good || r.lost || r.err) bad++; } })); process.exit(bad ? 1 : 0);
