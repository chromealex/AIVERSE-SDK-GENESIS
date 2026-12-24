import { chromium } from 'playwright'; import fs from 'node:fs'; import http from 'node:http'; import { execFileSync } from 'node:child_process';
const D = new URL('.', import.meta.url), V = fs.readFileSync(new URL('w.v', D), 'utf8'), F = fs.readFileSync(new URL('w.f', D), 'utf8');
const cut = (s, a, b, by = '') => { const i = s.indexOf(a), j = s.indexOf(b, i); if (i < 0 || j < 0) throw new Error('no ' + a); return s.slice(0, i) + by + s.slice(j); };
const at = s => s.replace('vec2 weather(vec3 n', 'float nth(vec4 v,int j){ return j<1?v.x:j<2?v.y:j<3?v.z:v.w; }\nvec2 weather(vec3 n').replace('if(m[j]>.01)', 'if(nth(m,j)>.01)').replaceAll('m[j]', 'nth(m,j)');
const blow = s => s.replaceAll('cBlow[k]', '(k<1?cBlow.x:cBlow.y)');
const noGyre = s => cut(s, 'if(cGyre.x>0.){ vec3 s=', '  return vec2(x>w'), noStorm = s => cut(s, 'for(int k=cGyre.x>0.?2:0', '  float x=(c.x-.27)'), noWind = s => cut(s, 'for(int j=0;j<4;j++)', '  float wet=');
const noStormy = s => s.replace('vec4 turn=stormy(n)', 'vec4 turn=vec4(n,0.)');
const tornFlat = s => s.replace('if(w<=0.){ a*=.66; continue; }', 'if(w>0.){').replace('up1=M*up1; s*=.46; a*=.66; } }', 'up1=M*up1; s*=.46; } a*=.66; } }');
const stormFlat = s => s.replace('if(g.x<=0.||r>1.9) continue;', 'if(g.x>0.&&r<=1.9){').replace('*step(s.w,.1); }', '*step(s.w,.1); } }');
const gust = s => s.replace('for(int k=cGyre.x>0.?2:0;k<20;k+=2){', 'for(int k=0;k<20;k+=2){ if(k<2&&cGyre.x>0.) continue;');
const list = { orig: s => s, at, blow, atblow: s => blow(at(s)), noGyre, noStorm, noWind, noStormy, tornFlat, stormFlat, gust, noAll: s => noGyre(noStorm(noWind(s))), onlyWind: s => noGyre(noStorm(noStormy(s))), atflat: s => stormFlat(tornFlat(blow(at(s)))) };
const srv = http.createServer((q, r) => { r.writeHead(200, { 'content-type': 'text/html' }); r.end('<canvas></canvas>'); }).listen(8020);
const b = await chromium.launch({ channel: 'chrome', headless: false, args: ['--use-angle=d3d11-warp', '--ignore-gpu-blocklist', '--disable-domain-blocking-for-3d-apis', '--enable-privileged-webgl-extension'] });
let kit = 'C:/Program Files (x86)/Windows Kits/10/bin'; const fxc = fs.readdirSync(kit).filter(d => /^10/.test(d)).map(d => `${kit}/${d}/x64/fxc.exe`).filter(f => fs.existsSync(f)).at(-1); console.log(fxc);
let shown = 0;
for (const [name, f] of Object.entries(list)) {
  const p = await b.newPage(); p.on('console', m => { if (/Error|error/.test(m.text())) console.log('  >', m.text().slice(0, 300)); }); await p.goto('http://localhost:8020/');
  const r = await p.evaluate(async ([V, F]) => {
    const g = document.querySelector('canvas').getContext('webgl2'); if (!g) return { why: 'no context' }; const mk = (t, s) => { const x = g.createShader(t); g.shaderSource(x, s); g.compileShader(x); return x; }, v = mk(g.VERTEX_SHADER, V), f = mk(g.FRAGMENT_SHADER, F), pr = g.createProgram(); g.attachShader(pr, v); g.attachShader(pr, f); const t = performance.now(); g.linkProgram(pr);
    const good = g.getProgramParameter(pr, g.LINK_STATUS), link = Math.round(performance.now() - t), log = (g.getProgramInfoLog(pr) || '') + (g.getShaderInfoLog(f) || ''), dbg = g.getExtension('WEBGL_debug_shaders'), hlsl = dbg ? dbg.getTranslatedShaderSource(f) : ''; if (!good) return { good, link, log, hlsl };
    g.useProgram(pr); const n = g.getProgramParameter(pr, g.ACTIVE_UNIFORM_BLOCKS); for (let i = 0; i < n; i++) { g.uniformBlockBinding(pr, i, i); const u = g.createBuffer(); g.bindBuffer(g.UNIFORM_BUFFER, u); g.bufferData(g.UNIFORM_BUFFER, new Float32Array(4096).fill(.5), g.STATIC_DRAW); g.bindBufferBase(g.UNIFORM_BUFFER, i, u); }
    let unit = 0; for (let i = 0; i < g.getProgramParameter(pr, g.ACTIVE_UNIFORMS); i++) { const a = g.getActiveUniform(pr, i), l = g.getUniformLocation(pr, a.name); if (l && [g.SAMPLER_2D, g.SAMPLER_3D].includes(a.type)) g.uniform1i(l, unit++); }
    const x = g.createTexture(); g.activeTexture(g.TEXTURE15); g.bindTexture(g.TEXTURE_2D, x); g.texStorage2D(g.TEXTURE_2D, 1, g.RGBA8, 8, 8); const fb = g.createFramebuffer(); g.bindFramebuffer(g.FRAMEBUFFER, fb); g.framebufferTexture2D(g.FRAMEBUFFER, g.COLOR_ATTACHMENT0, g.TEXTURE_2D, x, 0); g.viewport(0, 0, 8, 8); g.bindVertexArray(g.createVertexArray());
    const t2 = performance.now(); g.drawArrays(g.TRIANGLES, 0, 3); const e = g.getError(); await new Promise(ok => setTimeout(ok, 300)); return { good, link, draw: Math.round(performance.now() - t2 - 300), error: e.toString(16), lost: g.isContextLost(), log, hlsl };
  }, [V, f(F)]).catch(e => ({ why: e.message.slice(0, 200) }));
  const { hlsl = '', ...rest } = r; console.log('TRY', name, JSON.stringify(rest).slice(0, 700), 'hlsl', hlsl.length);
  if (name === 'orig') {
    const m = [...hlsl.matchAll(/COMPILER INPUT HLSL BEGIN([\s\S]*?)\/\/ COMPILER INPUT HLSL END/g)]; console.log('inputs', m.length); let src = m.length ? m.at(-1)[1] : hlsl;
    src = src.replace('@@ PIXEL OUTPUT @@', 'struct PS_OUTPUT { float4 c0 : SV_TARGET0; }; PS_OUTPUT generateOutput(){ PS_OUTPUT o; o.c0=out_o; return o; }').replace('@@ MAIN PROLOGUE @@', '');
    fs.writeFileSync('x.hlsl', src); for (const o of [[], ['/Od'], ['/O1'], ['/Gfa'], ['/Gfp'], ['/Vd']]) { try { const t = Date.now(); execFileSync(fxc, ['/nologo', '/T', 'ps_5_0', '/E', 'main', '/Fo', 'x.o', ...o, 'x.hlsl'], { stdio: 'pipe' }); console.log('fxc', o.join(), 'fine', Date.now() - t); } catch (e) { console.log('fxc', o.join(), String(e.stderr).slice(0, 1500), String(e.stdout).slice(0, 300)); } }
    const i = src.indexOf('PS_OUTPUT main'); console.log('MAIN', src.slice(i - 200, i + 700));
  }
  await p.close();
}
await b.close(); srv.close();
