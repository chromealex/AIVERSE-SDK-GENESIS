// Asteroids, small moons and a comet: a measured shape with craters, grit and boulders that are only ever added
// on the way down. Loaded by solar.js for the bodies of view type "rock". Files: tools/solar/rocks.py, docs/solar.md.
//
// Units: the largest radius of the body is 1. Every drawn detail belongs to a size on the ground, not to a step
// of the zoom: coming closer never moves a crater, it only brings the smaller ones out.
(() => {
"use strict";
const TAU = Math.PI * 2, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), mix = (a, b, t) => a + (b - a) * t, smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], len = a => Math.hypot(a[0], a[1], a[2]), unit = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

const SKY = `void main(){vec3 d=ray();O=vec4(sunny(show(stars(d)),d,1.),1.);}`;
const COPY = `#version 300 es
precision mediump float;uniform sampler2D uMap;out vec4 O;void main(){O=vec4(texelFetch(uMap,ivec2(gl_FragCoord.xy),0).rgb,1.);}`;
// The place of a vertex: of the body itself, or of a boulder set on it.
const PLACE = `#version 300 es
precision highp float;layout(location=0)in vec4 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 iC;layout(location=3)in vec4 iQ;layout(location=4)in vec4 iU;uniform float uStone;
vec3 turn(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 place(){return uStone>0.?iC.xyz+turn(iQ,aP.xyz)*iC.w:aP.xyz;}`;
const BODY_V = PLACE + `
uniform vec3 uEye,uX,uY,uZ;uniform vec4 uLens;uniform vec2 uClip;out vec3 vP,vN,vC;out vec4 vL;
void main(){vP=place();vN=uStone>0.?turn(iQ,aN.xyz):aN.xyz;vC=uStone>0.?iC.xyz:vP;
  vL=uStone>0.?vec4(aP.xyz,mix(.45,1.,smoothstep(-.7,.5,dot(turn(iQ,aP.xyz),iU.xyz)))):vec4(0.,0.,0.,aP.w);
  vec3 r=vP-uEye;float w=-dot(r,uZ);gl_Position=vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,(w*(uClip.y+uClip.x)-2.*uClip.x*uClip.y)/(uClip.y-uClip.x),w);}`;
const DEPTH_V = PLACE + `
uniform vec3 uSX,uSY,uSun;uniform vec4 uCast;void main(){vec3 p=place()-uCast.xyz;gl_Position=vec4(dot(p,uSX)/uCast.w,dot(p,uSY)/uCast.w,-dot(place(),uSun)/1.25,1.);}`;
const DEPTH_F = `#version 300 es
precision mediump float;void main(){}`;
const BODY_F = `
precision highp sampler2DShadow;in vec3 vP,vN,vC;in vec4 vL;
uniform sampler2D uMap,uNorm;uniform sampler2DShadow uNear,uFar;uniform vec3 uSX,uSY,uFlatCol;uniform vec4 uCast,uLook;uniform float uStone,uHasMap,uHasNorm,uGain,uStart,uSeed;   // uLook: craters, grit, spots, softness
float lit(sampler2DShadow m,vec4 box,vec3 p,vec3 n,float size){vec3 q=p+n*box.w*(uStone>0.?.0036:.0014);q-=box.xyz;vec3 s=vec3(dot(q,uSX)/box.w,dot(q,uSY)/box.w,-dot(q+box.xyz,uSun)/1.25)*.5+.5;if(any(lessThan(s.xy,vec2(.004)))||any(greaterThan(s.xy,vec2(.996))))return -1.;
  float a=0.;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)a+=texture(m,vec3(s.xy+vec2(i,j)*1.1/size,s.z-.0004));return a/9.;}
// Craters of one size: uneven bowls round points scattered in space, where they meet the ground.
vec4 craters(vec3 x,vec3 n,uint s){vec4 a=vec4(0);ivec3 b=ivec3(floor(x-.5));for(int k=0;k<8;k++){ivec3 c=b+ivec3(k&1,k>>1&1,k>>2);uint h=hash(c,s);vec3 at=vec3(float(h&1023u),float(h>>10&1023u),float(h>>20&1023u))/1023.;uint g=h*0x9E3779B1u;float u=float(g>>16)/65535.;
    float r=mix(.10,.49,u*u);vec3 d=x-(vec3(c)+at);float up=dot(d,n),q=1.-smoothstep(.2,.62,abs(up)/r);if(q<=0.)continue;vec3 t=d-up*n;float l=length(t),e=l/r;if(e>2.2)continue;
    e*=1.+.16*noised(t/max(l,1e-5)*1.2+u*61.,h).x+.10*noised(t/r*2.4+u*37.,h+3u).x;if(e>1.7)continue;   // a rim gives way unevenly: it is never a circle
    float old=float(g&255u)/255.;q*=mix(1.,.25,old);float rim=exp(-(e-1.)*(e-1.)*mix(26.,11.,old)),in1=smoothstep(1.06,.86,e);
    a.xyz+=t/max(l,1e-5)*q*(.72*e*in1-rim*(e-1.)*2.4);a.w+=q*(.09*rim-.30*(1.-min(e*e,1.)));}return a;}
void main(){
  float far=length(vP-uEye),px=far*uPix;vec3 V=(uEye-vP)/far,N0=normalize(vN),N=N0,d=normalize(vC),c=uFlatCol;float sky=vL.w;
  vec2 uv=vec2(atan(-d.z,d.x)*.15915494+.5,acos(clamp(d.y,-1.,1.))*.31830989);vec2 gx=dFdx(uv),gy=dFdy(uv);gx.x-=round(gx.x);gy.x-=round(gy.x);if(uStone>0.){gx=vec2(1e-3);gy=vec2(1e-3);}
  if(uHasMap>0.)c=lin(textureGrad(uMap,uv,gx,gy).rgb);
  if(uHasNorm>0.&&uStone<1.)N=N0=normalize(textureGrad(uNorm,uv,gx,gy).xyz*2.-1.);
  vec3 g=vec3(0);float cav=0.,tone=0.;
  if(uStone<1.){float s=uStart;for(int k=0;k<13;k++,s*=.5){float w=smoothstep(2.2,7.,s/px);if(w<=0.)break;uint sd=uint(uSeed)+uint(k)*17u;
      if(uLook.x>0.){vec4 q=craters(vP/s,N0,sd)*w*uLook.x;g+=q.xyz;cav+=q.w;}
      vec4 m=noised(vP/s*1.9+3.7,sd+5u);g+=m.yzw*w*uLook.y*.30;tone+=m.x*w*(k<4?1.:.5);cav+=m.x*w*uLook.y*.12;}}
  else{vec3 q=vL.xyz;float s=.5;for(int k=0;k<6;k++,s*=.5){float w=smoothstep(2.5,7.,s*length(vP-vC)/px);if(w<=0.)break;vec4 m=noised(q/s*1.3+vC*91.,uint(k)+77u);g+=m.yzw*w*.34*smoothstep(-.1,.7,dot(N0,uSun));tone+=m.x*w*.7;cav+=m.x*w*.10;}tone+=fract(vC.x*913.7+vC.y*517.3)*2.4-1.0;}
  g-=N0*dot(g,N0);N=normalize(N0-g);
  c*=clamp(1.+tone*uLook.z,.45,1.8);float ao=sky*clamp(1.+cav*1.1,.35,1.12);
  float m0=dot(N,uSun),flatten=smoothstep(-.03,.07,dot(N0,uSun)),mu=max(dot(N,V),.04),sh=flatten;
  if(m0>0.&&sh>0.){float a=uCast.w>0.?lit(uNear,uCast,vP,N0,2048.):-1.;if(a<0.)a=lit(uFar,vec4(0,0,0,1.03),vP,N0,2048.);sh*=max(a,0.);}
  float m=max(m0,0.),I=.62*2.*m/(m+mu+.02)+.38*m;I*=1.+.35*pow(max(dot(uSun,V),0.),6.);   // dust throws light back to where it came from
  vec3 col=c*uGain*(I*sh*mix(1.,ao,.55)+vec3(.010,.011,.014)*ao)+torchOn(vP-uEye,N,c*uGain*3.1416)*mix(.5,1.,ao);
  O=vec4(show(col),1.);
}`;

window.GenesisRock = (Far, HEAD) => class Rock extends Far {
  async show(body, base) {
    const token = this.token = {}, v = body.view, dir = base + body.id + "/", raw = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ": " + r.status); return r.arrayBuffer(); };
    this.stones = this.stones || raw(base + "rocks.bin"); const [shape, kit, map, norm] = await Promise.all([raw(dir + "shape.bin"), this.stones, v.map === false ? null : this.image(dir + "color.jpg"), v.normal ? this.image(dir + "normal.webp") : null]); if (this.token !== token || this.dead) return this;
    const gl = this.gl; for (const t of this.maps || []) gl.deleteTexture(t); if (this.mesh) this.drop(this.mesh); this.body = body; this.v = v; this.flat = 1; this.map = map ? this.texture(map, 0, 0, true) : null; this.norm = norm ? this.texture(norm, 0, 0, true) : null; this.maps = [this.map, this.norm].filter(Boolean);
    const m = this.mesh = this.load(shape); this.field(m); this.R = body.facts.radiusKm * 1000 / m.mean; this.scatter(m); if (!this.kit) { const d = new DataView(kit); this.kit = []; for (let i = 0, at = 4; i < d.getUint32(0, true); i++) { const n = d.getUint32(at, true); this.kit.push(this.load(kit.slice(at + 4, at + 4 + n), true)); at += 4 + n; } }
    this.cast = null; this.home(); this.wake(); return this;
  }
  drop(m) { const gl = this.gl; gl.deleteVertexArray(m.vao); m.buffers.forEach(b => gl.deleteBuffer(b)); }
  // shape.bin to the GPU: normals are the mean of the triangles round a vertex, weighted by their areas.
  load(b, many) {
    const gl = this.gl, [n, t] = new Uint32Array(b, 0, 2), q = new Uint16Array(b, 8, n * 3), sky = new Uint8Array(b, 8 + n * 6, n), ix = new Uint16Array(b, 8 + n * 7 + (n & 1), t * 3), p = new Float32Array(n * 4), N = new Float32Array(n * 3); let vol = 0;
    for (let i = 0; i < n; i++) { for (let k = 0; k < 3; k++) p[i * 4 + k] = q[i * 3 + k] / 32767.5 - 1; p[i * 4 + 3] = sky[i] / 255; }
    for (let i = 0; i < t * 3; i += 3) { const a = ix[i] * 4, b = ix[i + 1] * 4, c = ix[i + 2] * 4, ux = p[b] - p[a], uy = p[b + 1] - p[a + 1], uz = p[b + 2] - p[a + 2], vx = p[c] - p[a], vy = p[c + 1] - p[a + 1], vz = p[c + 2] - p[a + 2], x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx; vol += (p[a] * x + p[a + 1] * y + p[a + 2] * z) / 6; for (const j of [a, b, c]) { const k = j / 4 * 3; N[k] += x; N[k + 1] += y; N[k + 2] += z; } }
    const nn = new Int16Array(n * 4); for (let i = 0; i < n; i++) { const l = Math.hypot(N[i * 3], N[i * 3 + 1], N[i * 3 + 2]) || 1; for (let k = 0; k < 3; k++) nn[i * 4 + k] = (N[i * 3 + k] /= l) * 32767; }
    const vao = gl.createVertexArray(), buffers = [p, nn, ix].map((d, i) => { const h = gl.createBuffer(); gl.bindVertexArray(vao); const to = i < 2 ? gl.ARRAY_BUFFER : gl.ELEMENT_ARRAY_BUFFER; gl.bindBuffer(to, h); gl.bufferData(to, d, gl.STATIC_DRAW); if (i < 2) { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, 4, i ? gl.SHORT : gl.FLOAT, !!i, 0, 0); } return h; });
    if (many) { const h = gl.createBuffer(); buffers.push(h); gl.bindBuffer(gl.ARRAY_BUFFER, h); for (let i = 0; i < 3; i++) { gl.enableVertexAttribArray(2 + i); gl.vertexAttribPointer(2 + i, 4, gl.FLOAT, false, 48, i * 16); gl.vertexAttribDivisor(2 + i, 1); } } gl.bindVertexArray(null);
    return { vao, buffers, count: t * 3, p, N, ix, mean: Math.cbrt(vol * 3 / 4 / Math.PI) };
  }
  // The outermost radius in every direction, for the camera.
  field(m) { const W = this.W = 96, H = this.H = 48, f = new Float32Array(W * H), n = m.p.length / 4; for (let i = 0; i < n; i++) { const x = m.p[i * 4], y = m.p[i * 4 + 1], z = m.p[i * 4 + 2], r = Math.hypot(x, y, z), u = Math.floor((Math.atan2(-z, x) / TAU + .5) * W) % W, v = Math.min(H - 1, Math.floor(Math.acos(clamp(y / r, -1, 1)) / Math.PI * H)); f[v * W + u] = Math.max(f[v * W + u], r); }
    for (let k = 0; k < 12; k++) { const g = f.slice(); let hole = false; for (let v = 0; v < H; v++) for (let u = 0; u < W; u++) if (!g[v * W + u]) { let s = 0, c = 0; for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const q = g[clamp(v + b, 0, H - 1) * W + (u + a + W) % W]; if (q) { s += q; c++; } } if (c) f[v * W + u] = s / c; else hole = true; } if (!hole) break; } this.f = f; }
  ground(d) { if (!this.f) return 1; const W = this.W, H = this.H, x = (Math.atan2(-d[2], d[0]) / TAU + .5) * W - .5, y = Math.acos(clamp(d[1], -1, 1)) / Math.PI * H - .5, i = Math.floor(x), j = Math.floor(y), a = x - i, b = y - j, g = (u, v) => this.f[clamp(v, 0, H - 1) * W + (u + W) % W]; return mix(mix(g(i, j), g(i + 1, j), a), mix(g(i, j + 1), g(i + 1, j + 1), a), b); }
  focus(d) { return mix(this.ground(d), 1, smooth(.35, 1.5, this.cam.dist)); }
  get min() { return this.v.near || .02; }
  home() { super.home(); const at = this.v.from || [8, 0], a = (at[0] + 14) * Math.PI / 180, o = (at[1] + 50) * Math.PI / 180; if (!this.v.sun) this.sun = [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; this.wake(); }
  // A place to look at is shown by day: no body here has a known hour.
  go(o) { super.go(o); if (o.hour === undefined && !o.sun && dot(this.sun, this.cam.dir) < .5) this.sun = unit(cross([0, 1, 0], this.cam.dir).map((x, i) => x * -.62 + this.cam.dir[i] * .72 + (i === 1 ? .22 : 0))); return this; }
  // Boulders: the same ones every time; the sizes follow the measured rule, many small ones for every large one.
  scatter(m) {
    const s = this.v.stones, out = this.rocks = []; if (!s) return; let h = 7; for (const c of this.body.id) h = Math.imul(h ^ c.charCodeAt(0), 16777619); const rnd = () => { h = Math.imul(h ^ h >>> 15, 0x2c1b3c6d) + 0x6D2B79F5 | 0; let t = Math.imul(h ^ h >>> 12, 0x297a2d39); t ^= t >>> 15; return (t >>> 0) / 4294967296; };
    const { p, N, ix } = m, n = ix.length / 3, sum = new Float64Array(n); let S = 0; for (let i = 0; i < n; i++) { const a = ix[i * 3] * 4, b = ix[i * 3 + 1] * 4, c = ix[i * 3 + 2] * 4, x = [p[b] - p[a], p[b + 1] - p[a + 1], p[b + 2] - p[a + 2]], y = [p[c] - p[a], p[c + 1] - p[a + 1], p[c + 2] - p[a + 2]], low = 1 - len([p[a], p[a + 1], p[a + 2]]); S += len(cross(x, y)) * Math.max(.1, 1 + (s.low || 0) * low); sum[i] = S; }
    const count = this.mobile ? s.count >> 1 : s.count; for (let i = 0; i < count; i++) {
      const r = Math.min(s.max, s.min * Math.pow((i + .5) / s.count, -1 / (s.rule || 2.6))), w = rnd() * S; let lo = 0, hi = n - 1; while (lo < hi) { const k = lo + hi >> 1; if (sum[k] < w) lo = k + 1; else hi = k; } let u = rnd(), v = rnd(); if (u + v > 1) { u = 1 - u; v = 1 - v; } const e = [1 - u - v, u, v], at = [0, 0, 0], up = [0, 0, 0]; for (let k = 0; k < 3; k++) { const j = ix[lo * 3 + k]; for (let c = 0; c < 3; c++) { at[c] += p[j * 4 + c] * e[k]; up[c] += N[j * 3 + c] * e[k]; } }
      const o = unit(up), sink = mix(-.1, .45, rnd()), a = rnd() * TAU, b = rnd() * TAU, c = rnd(), q = [Math.sqrt(1 - c) * Math.sin(a), Math.sqrt(1 - c) * Math.cos(a), Math.sqrt(c) * Math.sin(b), Math.sqrt(c) * Math.cos(b)]; out.push([...at.map((x, k) => x + o[k] * r * sink), r, ...q, ...o, 0]); }
  }
  // Which boulders are worth drawing: large enough on the screen, on this side and near the view.
  gather(full) {
    const a = this.axes, e = this.eye, px = 2 * a.th / this.h, lists = this.kit.map(() => []), wide = Math.hypot(a.th * a.asp * (1 + Math.abs(a.ox)), a.th * (1 + Math.abs(a.oy))) * 1.15;
    for (let i = 0; i < this.rocks.length; i++) { const s = this.rocks[i], x = s[0] - e[0], y = s[1] - e[1], z = s[2] - e[2], d = Math.hypot(x, y, z), r = s[3]; if (r / d < px * .9) { if (d < this.cam.dist * 1.2 && r / this.cam.dist < px * .5) break; continue; } if (-(x * s[8] + y * s[9] + z * s[10]) < -.25 * d) continue; const w = -(x * a.z[0] + y * a.z[1] + z * a.z[2]); if (w < -r * 4 || Math.sqrt(Math.max(0, d * d - w * w)) > wide * Math.max(w, 0) + r * 8) continue; lists[i % lists.length].push(s); }
    const gl = this.gl; this.kit.forEach((k, i) => { const l = lists[i], b = new Float32Array(l.length * 12); l.forEach((s, j) => b.set(s, j * 12)); k.n = l.length; if (l.length) { gl.bindBuffer(gl.ARRAY_BUFFER, k.buffers[3]); gl.bufferData(gl.ARRAY_BUFFER, b, gl.STREAM_DRAW); } });
  }
  meshes(u) { const gl = this.gl; gl.uniform1f(u.uStone, 0); gl.bindVertexArray(this.mesh.vao); gl.vertexAttrib4f(2, 0, 0, 0, 0); gl.drawElements(gl.TRIANGLES, this.mesh.count, gl.UNSIGNED_SHORT, 0); gl.uniform1f(u.uStone, 1); for (const k of this.kit) if (k.n) { gl.bindVertexArray(k.vao); gl.drawElementsInstanced(gl.TRIANGLES, k.count, gl.UNSIGNED_SHORT, 0, k.n); } }
  target() {
    const gl = this.gl; if (!this.shadows) this.shadows = [0, 1].map(() => { const t = gl.createTexture(), f = gl.createFramebuffer(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, 2048, 2048); for (const [k, v] of [[gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE], [gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL], [gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, t, 0); gl.drawBuffers([gl.NONE]); return { t, f }; });
    if (this.tw === this.w && this.thh === this.h) return; this.tw = this.w; this.thh = this.h; const q = this.t = this.t || { ms: gl.createFramebuffer(), one: gl.createFramebuffer(), c: gl.createRenderbuffer(), d: gl.createRenderbuffer() }, n = Math.min(4, gl.getParameter(gl.MAX_SAMPLES)); if (q.x) gl.deleteTexture(q.x); q.x = gl.createTexture();
    gl.bindRenderbuffer(gl.RENDERBUFFER, q.c); gl.renderbufferStorageMultisample(gl.RENDERBUFFER, n, gl.RGBA8, this.w, this.h); gl.bindRenderbuffer(gl.RENDERBUFFER, q.d); gl.renderbufferStorageMultisample(gl.RENDERBUFFER, n, gl.DEPTH_COMPONENT24, this.w, this.h); gl.bindFramebuffer(gl.FRAMEBUFFER, q.ms); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.RENDERBUFFER, q.c); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, q.d);
    gl.bindTexture(gl.TEXTURE_2D, q.x); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA8, this.w, this.h); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.bindFramebuffer(gl.FRAMEBUFFER, q.one); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, q.x, 0);
  }
  draw() {
    const gl = this.gl, v = this.v, a = this.axes, e = this.eye, S = this.sun, sx = unit(cross(Math.abs(S[1]) > .99 ? [1, 0, 0] : [0, 1, 0], S)), sy = cross(S, sx); this.target(); this.gather();
    const set = q => { const u = q.u, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x); gl.useProgram(q.p); f("uEye", ...e); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...S); f("uSX", ...sx); f("uSY", ...sy); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uPix", 2 * a.th / this.h); f("uSunR", this.sunR); f("uBack", this.o.back === undefined ? -1 : this.o.back); f("uFlat", 1); return f; };
    // Two shadow maps: of the whole body, and of the ground in view when the camera is low.
    gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.viewport(0, 0, 2048, 2048); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 3); const dq = this.program("depth", DEPTH_F, DEPTH_V); let near = [0, 0, 0, 0];
    if (this.cam.dist < .6) { const size = Math.pow(2, Math.ceil(Math.log2(clamp(this.cam.dist * 1.5, .01, .7)) * 2) / 2), g = this.ground(this.cam.dir), c = this.cam.dir.map(x => x * g), k = 2 * size / 2048, X = Math.round(dot(c, sx) / k) * k, Y = Math.round(dot(c, sy) / k) * k; near = [0, 1, 2].map(i => sx[i] * X + sy[i] * Y).concat(size); }
    for (const [i, c] of [[0, near], [1, [0, 0, 0, 1.03]]]) { if (!c[3]) continue; if (i && this.cast && dot(this.cast, S) > .9999999) continue; gl.bindFramebuffer(gl.FRAMEBUFFER, this.shadows[i].f); gl.clear(gl.DEPTH_BUFFER_BIT); set(dq)("uCast", ...c); this.meshes(dq.u); if (i) this.cast = S.slice(); } gl.disable(gl.POLYGON_OFFSET_FILL);
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.t.ms); gl.viewport(0, 0, this.w, this.h); gl.clear(gl.DEPTH_BUFFER_BIT); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.vao); set(this.program("sky", HEAD + SKY)); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.enable(gl.DEPTH_TEST);
    const q = this.program("body", HEAD.replace("in vec2 vP;", "").replace(/vec3 ray\(\)\{.*\n/, "") + BODY_F, BODY_V), f = set(q), t = (n, i, x) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, x); gl.uniform1i(q.u[n], i); }, dist = this.cam.dist;
    this.beam(f); f("uClip", clamp(dist * .08, .0008, .5), len(e) + 1.1); t("uMap", 0, this.map || this.black); t("uNorm", 1, this.norm || this.black); t("uNear", 2, this.shadows[0].t); t("uFar", 3, this.shadows[1].t); f("uHasMap", this.map ? 1 : 0); f("uHasNorm", this.norm ? 1 : 0); f("uFlatCol", ...(v.color || [.3, .3, .3])); f("uCast", ...near); f("uGain", v.gain || 1.25); f("uStart", v.start || .12); f("uLook", v.craters === undefined ? .8 : v.craters, v.grit === undefined ? .5 : v.grit, v.spots === undefined ? .10 : v.spots, 0); f("uSeed", this.body.id.length * 131 + this.body.id.charCodeAt(0));
    this.meshes(q.u); gl.bindFramebuffer(gl.READ_FRAMEBUFFER, this.t.ms); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, this.t.one); gl.blitFramebuffer(0, 0, this.w, this.h, 0, 0, this.w, this.h, gl.COLOR_BUFFER_BIT, gl.NEAREST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.vao); const c = this.program("copy", COPY); gl.useProgram(c.p); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, this.t.x); gl.uniform1i(c.u.uMap, 0); gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  // Where a ray meets the ground: steps along it until it is below the outermost radius.
  pick(px, py) { const a = this.axes, r = this.canvas.getBoundingClientRect(), x = ((px - r.left) / r.width * 2 - 1 - a.ox) * a.th * a.asp, y = (1 - (py - r.top) / r.height * 2 - a.oy) * a.th, d = unit([0, 1, 2].map(i => a.x[i] * x + a.y[i] * y - a.z[i])), e = this.eye, b = dot(e, d), q = b * b - dot(e, e) + 1; if (q < 0) return null; const t0 = Math.max(0, -b - Math.sqrt(q)), t1 = -b + Math.sqrt(q); for (let i = 0; i <= 160; i++) { const p = e.map((v, k) => v + d[k] * (t0 + (t1 - t0) * i / 160)); if (len(p) < this.ground(unit(p))) return p; } return null; }
};
})();
