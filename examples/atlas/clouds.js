/* Volumetric clouds for WebGL 2: the part every sky shares. No dependencies; `window.GenesisClouds`.
 *
 *   noise(gl, n, fine)   a repeating n^3 texture, drawn a few slices at a time: call `.step(k)` until `.ready`; fine:
 *                  half floats instead of bytes, whose steps show as terraces on a slope several kilometres high
 *   Pass           a ray march at a part of the resolution, gathered over frames
 *   GLSL           for the shader that puts the clouds into the full picture: cloudAt()
 *
 * The caller says what the clouds are. All places are in metres from the camera, so nothing trembles on a planet
 * 60 000 km wide; offsets of the noise belong in uniforms worked out in double precision:
 *
 *   float cloudEnd(vec2 uv, vec3 d)                      distance to what hides the clouds, 1e30 when nothing does
 *   bool  cloudSpan(vec3 d, float end, out vec2 span)    the piece of the ray to walk
 *   float cloudStep(vec3 p, float t, float foot, float last)   a step; foot: size of a pixel there, last: extinction met before
 *   vec4  cloudMatter(vec3 p, float foot)                albedo and extinction per metre
 *   vec3  cloudLight(vec3 p, vec3 d, vec4 m, float foot) radiance scattered towards the camera, before the albedo
 *   vec3  cloudGlow(vec3 p, vec4 m)                      radiance of its own
 *
 * Ready for them: `uniform sampler3D uNoise`, `uFoot` (a pixel at one metre), `uJit` (0..1, another every frame), cloudPhase(c), cloudMany(od, c).
 */
(function () {
"use strict";
const QUAD = `#version 300 es
out vec2 vUv; void main(){ vUv=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(vUv*2.-1.,0,1); }`;
const TOP = `#version 300 es
precision highp float; precision highp int; precision highp sampler2D; precision highp sampler3D;
in vec2 vUv;
`;
// R: billows (soft noise cut by cells), G: cells of middle size, B: fine cells, A: soft noise.
const NOISE = TOP + `out vec4 o; uniform float uZ;
uint hs(ivec3 p,uint s){ uvec3 q=uvec3(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h=(h^q.z)*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
vec3 h3(uint h){ return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
float cells(vec3 p,int n,uint s){ p*=float(n); ivec3 b=ivec3(floor(p)); vec3 f=fract(p); float m=9.; for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec3 c=ivec3(x,y,z); vec3 q=vec3(c)+h3(hs((b+c+n)%n,s))-f; m=min(m,dot(q,q)); } return 1.-min(sqrt(m),1.); }
float soft(vec3 p,int n,uint s){ p*=float(n); ivec3 b=ivec3(floor(p)); vec3 f=fract(p), u=f*f*f*(f*(f*6.-15.)+10.); float v=0.; for(int i=0;i<8;i++){ ivec3 c=ivec3(i&1,i>>1&1,i>>2); vec3 w=mix(1.-u,u,vec3(c)); v+=w.x*w.y*w.z*dot(h3(hs((b+c)%n,s))*2.-1.,f-vec3(c)); } return v; }
void main(){ vec3 p=vec3(vUv,uZ); float w4=cells(p,4,1u), w8=cells(p,8,2u), w16=cells(p,16,3u), w32=cells(p,32,4u);
  float a=soft(p,4,5u)*.55+soft(p,8,6u)*.28+soft(p,16,7u)*.14+soft(p,32,8u)*.07; float big=w4*.6+w8*.27+w16*.13, mid=w8*.6+w16*.27+w32*.13, fine=w16*.62+w32*.38;
  o=clamp(vec4((a*1.1+.5)*.45+big*.80-.12,mid*1.25-.12,fine*1.25-.12,a*1.5+.5),0.,1.); }`;
const SHARED = `
uniform sampler3D uNoise; uniform float uFoot,uJit;
// Two lobes: the bright rim towards the star and the soft glow away from it.
float cloudPhase(float c){ const float g=.80, h=-.22; float a=1.+g*g-2.*g*c, b=1.+h*h-2.*h*c; return .0795775*((1.-g*g)/(a*sqrt(a))*.62+(1.-h*h)/(b*sqrt(b))*.38); }
// Light that has scattered many times forgets its direction and goes deeper (after Wrenninge 2013); what is left
// under a thick layer falls as in diffusion, not as an exponent.
float cloudMany(float od,float c){ return exp(-od)*cloudPhase(c)*1.5+exp(-od*.32)*(.085+.35*cloudPhase(c*.5))+.062/(1.+.075*od); }
`;
const RAY = `uniform vec4 uLens; uniform vec3 uX,uY,uZ;   // half width and height of the view at one metre, shift of its middle
vec3 ray(vec2 uv){ vec2 s=(uv*2.-1.-uLens.zw)*uLens.xy; return normalize(uX*s.x+uY*s.y-uZ); }
`;
const MARCH = hooks => TOP + SHARED + RAY + `layout(location=0) out vec4 o; layout(location=1) out vec4 oF; uniform float uSteps;
` + hooks + `
void main(){ vec3 d=ray(vUv); float end=cloudEnd(vUv,d); vec2 s; o=vec4(0,0,0,1); oF=vec4(-1e30,min(end,1e30),0,0); if(!cloudSpan(d,end,s)||s.y<=s.x) return; oF.x=-max(mix(s.x,s.y,.4),1.);
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uJit), t=s.x, T=1., wt=0., w=0., last=0., was=0., walk=0.; vec3 S=vec3(0); bool first=true;
  for(float i=0.;i<uSteps;i++){ float foot=max(t*uFoot,1e-3), h=cloudStep(d*t,t,foot,t<walk?max(last,2e-8):last), far=max(t,(s.y-s.x)*.004); h=max(h,min(far*(pow(max(s.y/far,1.),1./(uSteps-i))-1.),(s.y-t)*.5)); h=min(h,(s.y-s.x)*.14); if(first){ t+=h*jit; first=false; } if(t>=s.y) break;
    vec3 p=d*t; vec4 m=cloudMatter(p,foot);
    if(m.a>0.){ if(last<=0.&&was>0.){ float f=cloudStep(p,t,foot,m.a); if(was>f*1.6){ walk=t; t-=min(was,f*9.)-f*jit; was=0.; last=1e-9; continue; } }   // met it in a long stride: go back, not further than nine steps, and walk up to this place
      float dt=min(h,s.y-t+h*.5), a=1.-exp(-m.a*dt); S+=T*a*(cloudLight(p,d,m,foot)*m.rgb+cloudGlow(p,m)); wt+=T*a*t; w+=T*a; T*=1.-a; if(T<.006){ T=0.; break; } }
    last=m.a>0.?m.a:t<walk?1e-9:0.; was=h; t+=h; }
  if(any(isnan(S))||any(isinf(S))) return; o=vec4(S,T); if(w>0.) oF.x=wt/w; }`;
// Frames are gathered where the cloud was seen before; what the neighbours do not confirm is let go.
const GATHER = TOP + RAY + `layout(location=0) out vec4 o; layout(location=1) out vec4 oF; uniform sampler2D uNow,uFar,uOld; uniform vec4 uLens0; uniform vec3 uX0,uY0,uZ0,uMove; uniform float uKeep,uSoft;
void main(){ ivec2 i=ivec2(gl_FragCoord.xy), z=textureSize(uNow,0)-1; vec4 c=texelFetch(uNow,i,0), f=texelFetch(uFar,i,0), a=vec4(0), b=vec4(0), m=vec4(0); float n=0.; float t=f.x;
  for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec2 j=clamp(i+ivec2(x,y),ivec2(0),z); vec4 q=texelFetch(uNow,j,0); a+=q; b+=q*q; vec2 g=texelFetch(uFar,j,0).xy; if(t<=0.&&g.x>0.) t=g.x; if(uSoft>0.&&abs(log2(max(g.y,1e-3)/max(f.y,1e-3)))<.1){ float k=x==0&&y==0?1.:uSoft; m+=q*k; n+=k; } }
  if(n>0.) c=m/n;   // the grain of the uneven steps evens out over three by three pixels that look equally far
  oF=f; o=c; if(uKeep<=0.) return; a/=9.; vec4 v=sqrt(max(b/9.-a*a,0.))*1.5+.004;
  vec3 p=ray(vUv)*min(abs(t),1e12)+uMove; float k=-dot(p,uZ0); if(k<=0.) return; vec2 u=(vec2(dot(p,uX0),dot(p,uY0))/k/uLens0.xy+uLens0.zw)*.5+.5; if(any(lessThan(u,vec2(0)))||any(greaterThan(u,vec2(1)))) return;
  vec4 h=clamp(texture(uOld,u),a-v,a+v); o=mix(c,h,uKeep); }`;
const GLSL = `
// Light and transmittance of the clouds at a full pixel; end: how far that pixel looks. Neighbours that look past an edge do not count.
vec4 cloudAt(sampler2D color,sampler2D far,vec2 uv,float end,out float t){ vec2 z=vec2(textureSize(color,0)), q=uv*z-.5, b=floor(q); q-=b; vec4 s=vec4(0); float w=0., wt=0.; t=-1.; end=min(end,1e30);
  for(int k=0;k<4;k++){ ivec2 e=ivec2(k&1,k>>1), i=clamp(ivec2(b)+e,ivec2(0),ivec2(z)-1); vec2 m=mix(1.-q,q,vec2(e)); vec2 f=texelFetch(far,i,0).xy; float a=m.x*m.y*exp(-min(abs(log2(max(f.y,1e-3)/max(end,1e-3)))*6.,16.))+1e-7*m.x*m.y+1e-12; s+=texelFetch(color,i,0)*a; w+=a; if(f.x>0.){ t=wt>0.?mix(t,f.x,a/(wt+a)):f.x; wt+=a; } }
  return s/w; }
`;

function build(gl, name, fs) {
  const p = gl.createProgram(); for (const [t, src] of [[gl.VERTEX_SHADER, QUAD], [gl.FRAGMENT_SHADER, fs]]) { const s = gl.createShader(t); gl.shaderSource(s, src); gl.compileShader(s); gl.attachShader(p, s); if (t === gl.FRAGMENT_SHADER) p.fs = s; }
  gl.linkProgram(p); return { p, name, u: null };
}
function use(gl, q) {   // looks at the result only when it is needed: the driver builds meanwhile
  if (!q.u) { if (!gl.getProgramParameter(q.p, gl.LINK_STATUS)) throw new Error("clouds.js " + q.name + ": " + (gl.getShaderInfoLog(q.p.fs) || gl.getProgramInfoLog(q.p)));
    q.u = {}; q.unit = {}; let n = 0; gl.useProgram(q.p); for (let i = 0; i < gl.getProgramParameter(q.p, gl.ACTIVE_UNIFORMS); i++) { const a = gl.getActiveUniform(q.p, i), k = a.name.replace(/\[0\]$/, ""), l = q.u[k] = gl.getUniformLocation(q.p, a.name); if (a.type === gl.SAMPLER_2D || a.type === gl.SAMPLER_3D) { q.unit[k] = n; gl.uniform1i(l, n++); } } }
  gl.useProgram(q.p); return q;
}
const bind = (gl, q, k, t, how) => { if (q.unit[k] === undefined) return; gl.activeTexture(gl.TEXTURE0 + q.unit[k]); gl.bindTexture(how || gl.TEXTURE_2D, t); };

function noise(gl, n = 128, fine = false) {
  const tex = gl.createTexture(), levels = Math.log2(n) - 1; gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_3D, tex); gl.texStorage3D(gl.TEXTURE_3D, levels, fine ? gl.RGBA16F : gl.RGBA8, n, n, n);
  gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
  const q = build(gl, "noise", NOISE), f = gl.createFramebuffer(), vao = gl.createVertexArray(); let z = 0;
  const it = { tex, n, ready: false, step(k = 8) {
    if (it.ready) return true; use(gl, q); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.viewport(0, 0, n, n); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(vao);
    for (; k > 0 && z < n; k--, z++) { gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, tex, 0, z); gl.uniform1f(q.u.uZ, (z + .5) / n); gl.drawArrays(gl.TRIANGLES, 0, 3); }
    if (z === n) { gl.deleteFramebuffer(f); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_3D, tex); gl.generateMipmap(gl.TEXTURE_3D); gl.deleteProgram(q.p); it.ready = true; } return it.ready; } };
  return it;
}

class Pass {
  // o.hooks: GLSL with the functions above; o.noise: a noise() to share, otherwise one is made (o.size: its side, o.fine).
  constructor(gl, o) { this.gl = gl; this.steps = o.steps || 64; this.noise = o.noise || noise(gl, o.size || 128, o.fine); this.march = build(gl, "march", MARCH(o.hooks)); this.gather = build(gl, "gather", GATHER); this.vao = gl.createVertexArray(); this.n = 0; this.calm = 0; this.w = 0; this.old = null; }
  get ready() { return this.noise.ready; }
  room(w, h) {
    if (this.w === w && this.h === h) return; const gl = this.gl; this.free(); this.w = w; this.h = h; this.calm = 0;
    const tex = (f, how) => { const t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, f, w, h); for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, how); for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE); return t; };
    this.sets = [0, 1, 2].map(() => { const c = tex(gl.RGBA16F, gl.LINEAR), d = tex(gl.RG32F, gl.NEAREST), f = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); [c, d].forEach((t, i) => gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0 + i, gl.TEXTURE_2D, t, 0)); gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]); return { c, d, f }; });
  }
  free() { const gl = this.gl; for (const s of this.sets || []) { gl.deleteTexture(s.c); gl.deleteTexture(s.d); gl.deleteFramebuffer(s.f); } this.sets = null; this.w = 0; }
  /* One frame. v: x, y, z — axes of the camera (z backwards); lens [half width, half height, shift x, shift y] at one
   * metre; move — how far the camera went since the last frame, metres; width, height — the full picture; scale;
   * steps; soft — 0..1, how much the neighbours of a pixel smooth it; reset — forget what was gathered. set(program, unit) fills the caller's own uniforms: program.u, unit(name, texture, target).
   * Afterwards `color` holds light and transmittance, `far` the distance to the cloud (below 0: none) and to what is behind. */
  draw(v, set) {
    const gl = this.gl; if (!this.noise.step(v.instant ? 1e9 : 8)) return false; const s = v.scale || .5; this.room(Math.max(2, Math.ceil(v.width * s)), Math.max(2, Math.ceil(v.height * s))); if (v.reset) this.calm = 0;
    gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(this.vao); gl.viewport(0, 0, this.w, this.h);
    const now = this.sets[0], old = this.sets[1 + (this.n & 1)], out = this.sets[2 - (this.n & 1)], p = this.past, view = (q, k, a) => { gl.uniform4f(q.u["uLens" + k], ...a.lens); for (const e of ["x", "y", "z"]) gl.uniform3f(q.u["u" + e.toUpperCase() + k], ...a[e]); };
    let q = use(gl, this.march); gl.bindFramebuffer(gl.FRAMEBUFFER, now.f); view(q, "", v); gl.uniform1f(q.u.uSteps, v.steps || this.steps); gl.uniform1f(q.u.uJit, this.n * .61803399 % 1); if (q.u.uFoot) gl.uniform1f(q.u.uFoot, 2 * v.lens[1] / this.h); bind(gl, q, "uNoise", this.noise.tex, gl.TEXTURE_3D); set(q, (k, t, how) => bind(gl, q, k, t, how)); gl.drawArrays(gl.TRIANGLES, 0, 3);
    q = use(gl, this.gather); gl.bindFramebuffer(gl.FRAMEBUFFER, out.f); view(q, "", v); if (p) { view(q, "0", p); gl.uniform3f(q.u.uMove, ...v.move); } gl.uniform1f(q.u.uSoft, v.soft || 0); gl.uniform1f(q.u.uKeep, p && this.calm ? Math.min(1 - 1 / (this.calm + 1), .92) : 0); bind(gl, q, "uNow", now.c); bind(gl, q, "uFar", now.d); bind(gl, q, "uOld", old.c); gl.drawArrays(gl.TRIANGLES, 0, 3);
    this.past = { x: [...v.x], y: [...v.y], z: [...v.z], lens: [...v.lens] }; this.calm++; this.n++; this.color = out.c; this.far = out.d; return true;
  }
  dispose() { this.free(); this.gl.deleteProgram(this.march.p); this.gl.deleteProgram(this.gather.p); }
}
window.GenesisClouds = { noise, Pass, GLSL };
})();
