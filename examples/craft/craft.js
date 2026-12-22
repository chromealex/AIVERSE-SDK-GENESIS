/* GENESIS: every spacecraft that reached a body, standing where it landed: marks, a flight to it, its model, its card.
 *
 *   The site tells which world is on the screen: 'genesis:land' {world: {id}, view, sky, spots} and 'genesis:leave'.
 *   GenesisCraft.show({view, body, sky, spots});  GenesisCraft.hide();  GenesisCraft.card(id);  GenesisCraft.fly(id);
 *
 * Data, models and their fields: docs/craft.md. The models are drawn into the planet's own frame through view.guest
 * (atlas/orbit.js), with its light, its shadows and its air; marks, orbits and circles of error lie in a layer above.
 */
(() => {
"use strict";
const TAU = Math.PI * 2, RAD = Math.PI / 180, FINE = .02;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), mix = (a, b, t) => a + (b - a) * t, smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s], add = (a, b, s = 1) => [a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], len = a => Math.hypot(a[0], a[1], a[2]), unit = a => mul(a, 1 / (len(a) || 1));
const turned = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), d = dot(k, v) * (1 - c), x = cross(k, v); return [v[0] * c + x[0] * s + k[0] * d, v[1] * c + x[1] * s + k[1] * d, v[2] * c + x[2] * s + k[2] * d]; };
const dirOf = (lat, lon) => { const a = lat * RAD, o = lon * RAD; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
const HERE = (document.currentScript && document.currentScript.src || "").replace(/[^/]*$/, ""), V = window.GENESIS_V || "";
const T = window.T || Object.assign((t, v) => v ? t.replace(/\{(\w+)\}/g, (m, k) => v[k] ?? m) : t, { num: (x, d = 0) => Number(x).toLocaleString("ru-RU", { maximumFractionDigits: d }), locale: "ru-RU", code: "ru", onchange() {} });
const esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const fetched = {}, get = (u, how = "json") => fetched[u] = fetched[u] || fetch(HERE + u + V).then(r => { if (!r.ok) throw new Error(u + ": " + r.status); return r[how](); });
const calm = matchMedia("(prefers-reduced-motion: reduce)");

/* ---------- models ------------------------------------------------------------------------------------ */
// A GLB as triangles by material. Quantised or plain numbers, node matrices, one colour map: what kit.py and NASA's models need.
async function parse(buffer) {
  const d = new DataView(buffer), n = d.getUint32(12, true), j = JSON.parse(new TextDecoder().decode(new Uint8Array(buffer, 20, n))), bin = 28 + n;
  const read = i => {
    const a = j.accessors[i], v = j.bufferViews[a.bufferView], size = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 }[a.type], K = { 5120: ["getInt8", 1, 127], 5121: ["getUint8", 1, 255], 5122: ["getInt16", 2, 32767], 5123: ["getUint16", 2, 65535], 5125: ["getUint32", 4, 1], 5126: ["getFloat32", 4, 1] }[a.componentType];
    const at = bin + (v.byteOffset || 0) + (a.byteOffset || 0), step = v.byteStride || size * K[1], out = a.type === "SCALAR" ? new Uint32Array(a.count) : new Float32Array(a.count * size), k = a.normalized ? 1 / K[2] : 1;
    for (let i = 0, o = 0; i < a.count; i++) for (let c = 0; c < size; c++) out[o++] = d[K[0]](at + i * step + c * K[1], true) * k; return out;
  };
  const parts = [], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9], I = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1];
  const mat = (a, b) => { const o = new Array(16).fill(0); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) for (let k = 0; k < 4; k++) o[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k]; return o; };
  const own = q => { if (q.matrix) return q.matrix; const [x, y, z, w] = q.rotation || [0, 0, 0, 1], s = q.scale || [1, 1, 1], t = q.translation || [0, 0, 0];
    return [(1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y + z * w) * s[0], 2 * (x * z - y * w) * s[0], 0, 2 * (x * y - z * w) * s[1], (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z + x * w) * s[1], 0, 2 * (x * z + y * w) * s[2], 2 * (y * z - x * w) * s[2], (1 - 2 * (x * x + y * y)) * s[2], 0, ...t, 1]; };
  const walk = (i, up) => {
    const q = j.nodes[i], m = mat(up, own(q)); if (q.mesh !== undefined) for (const p of j.meshes[q.mesh].primitives) {
      if (p.mode !== undefined && p.mode !== 4) continue; const P = read(p.attributes.POSITION), count = P.length / 3, ix = p.indices === undefined ? Uint32Array.from({ length: count }, (_, k) => k) : read(p.indices);
      let N = p.attributes.NORMAL === undefined ? null : read(p.attributes.NORMAL); if (!N) { N = new Float32Array(P.length); for (let t = 0; t < ix.length; t += 3) { const [a, b, c] = [0, 1, 2].map(k => [...P.subarray(ix[t + k] * 3, ix[t + k] * 3 + 3)]), f = cross(add(b, a, -1), add(c, a, -1)); for (let k = 0; k < 3; k++) for (let e = 0; e < 3; e++) N[ix[t + k] * 3 + e] += f[e]; } }
      const r = [[m[5] * m[10] - m[6] * m[9], m[6] * m[8] - m[4] * m[10], m[4] * m[9] - m[5] * m[8]], [m[9] * m[2] - m[10] * m[1], m[10] * m[0] - m[8] * m[2], m[8] * m[1] - m[9] * m[0]], [m[1] * m[6] - m[2] * m[5], m[2] * m[4] - m[0] * m[6], m[0] * m[5] - m[1] * m[4]]], flip = dot([m[0], m[1], m[2]], r[0]) < 0 ? -1 : 1;
      for (let k = 0; k < P.length; k += 3) { const [x, y, z] = [P[k], P[k + 1], P[k + 2]], nx = N[k], ny = N[k + 1], nz = N[k + 2], e = unit([0, 1, 2].map(c => (r[0][c] * nx + r[1][c] * ny + r[2][c] * nz) * flip)); for (let c = 0; c < 3; c++) { const v = P[k + c] = m[c] * x + m[4 + c] * y + m[8 + c] * z + m[12 + c]; if (v < lo[c]) lo[c] = v; if (v > hi[c]) hi[c] = v; N[k + c] = e[c]; } }
      const M = (j.materials || [])[p.material] || {}, b = M.pbrMetallicRoughness || {}, x = M.extras || {}, map = b.baseColorTexture, col = p.attributes.COLOR_0 === undefined ? null : read(p.attributes.COLOR_0), wide = col ? col.length / count : 0, C = new Uint8Array(count * 4).fill(255);
      if (col) for (let k = 0; k < count; k++) for (let c = 0; c < 3; c++) C[k * 4 + c] = clamp(col[k * wide + c], 0, 1) * 255;
      parts.push({ P, N, C, UV: map && p.attributes["TEXCOORD_" + (map.texCoord || 0)] !== undefined ? read(p.attributes["TEXCOORD_" + (map.texCoord || 0)]) : null, ix, finish: x.finish ?? -1, tint: (x.tint || b.baseColorFactor || [.8, .8, .8]).slice(0, 3), metal: b.metallicFactor ?? 1, rough: b.roughnessFactor ?? 1, map: map ? j.textures[map.index] : null, both: !!M.doubleSided, glow: M.emissiveFactor || [0, 0, 0] });
    }
    for (const k of q.children || []) walk(k, m);
  };
  for (const i of j.scenes[j.scene || 0].nodes) walk(i, I);
  const images = {}; for (const p of parts) if (p.map) { const i = p.map.extensions && p.map.extensions.EXT_texture_webp ? p.map.extensions.EXT_texture_webp.source : p.map.source, im = j.images[i], v = j.bufferViews[im.bufferView]; p.image = await (images[i] = images[i] || createImageBitmap(new Blob([new Uint8Array(buffer, bin + (v.byteOffset || 0), v.byteLength)], { type: im.mimeType }), { colorSpaceConversion: "none", premultiplyAlpha: "none" })); }
  return { parts, lo, hi };
}
// How much of the sky the model takes from the ground under it: a small map seen from above.
function footing(m) {
  const n = 64, S = Math.max(-m.lo[0], m.hi[0], -m.lo[2], m.hi[2]) * 1.5, step = 2 * S / n, H = new Float32Array(n * n).fill(1e9), at = v => Math.floor((v + S) / step);
  const put = (x, y, z) => { const i = at(x), k = at(z); if (i >= 0 && i < n && k >= 0 && k < n && y < H[k * n + i]) H[k * n + i] = Math.max(y, 0); };
  for (const p of m.parts) for (let t = 0; t < p.ix.length; t += 3) { const [a, b, c] = [0, 1, 2].map(k => p.ix[t + k] * 3), P = p.P, big = Math.max(Math.abs(P[a] - P[b]), Math.abs(P[a] - P[c]), Math.abs(P[a + 2] - P[b + 2]), Math.abs(P[a + 2] - P[c + 2])), s = clamp(Math.ceil(big / step * 1.5), 1, 40);
    for (let u = 0; u <= s; u++) for (let v = 0; v <= s - u; v++) { const x = u / s, y = v / s, w = 1 - x - y; put(P[a] * w + P[b] * x + P[c] * y, P[a + 1] * w + P[b + 1] * x + P[c + 1] * y, P[a + 2] * w + P[b + 2] * x + P[c + 2] * y); } }
  const hit = []; for (let i = 0; i < H.length; i++) if (H[i] < 1e8) hit.push(i); const out = new Uint8Array(n * n), A = step * step / Math.PI;
  for (let k = 0; k < n; k++) for (let i = 0; i < n; i++) { let s = 0; for (const q of hit) { const h = Math.max(H[q], step * .35), dx = (q % n - i) * step, dz = (Math.floor(q / n) - k) * step, e = dx * dx + dz * dz + h * h; s += A * h * h / (e * e); } out[k * n + i] = 255 * (1 - Math.exp(-1.25 * s)); }
  return { n, S, out };
}

/* ---------- drawing ----------------------------------------------------------------------------------- */
const VS = head => head + `layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; layout(location=3) in vec4 aC;
uniform mat4 uVP; uniform mat3 uM; uniform vec3 uRel; uniform float uK; out vec3 vP,vN,vO,vNo; out vec2 vU; out vec4 vC;
void main(){ vO=aP; vNo=aN; vN=uM*aN; vP=uM*aP+uRel; vU=aU; vC=aC; gl_Position=uVP*vec4(vP*uK,1); }`;
const BODY = `in vec3 vP,vN,vO,vNo; in vec2 vU; in vec4 vC; layout(location=0) out vec4 o;
uniform mat3 uM; uniform int uFin; uniform vec3 uTint,uGround,uLight; uniform float uMetal,uRough,uDust,uHas,uPixel; uniform sampler2D uMap;
float D(float nh,float a){ float a2=a*a, k=nh*nh*(a2-1.)+1.; return a2/(3.14159*k*k); }
vec3 bump(vec3 n,vec3 p,float f,float amount,float foot,uint s){ float w=amount*smoothstep(.45,.12,f*foot); if(w<=0.) return n; vec3 g=noised(ivec3(0),p*f+17.,s).yzw; return normalize(n-(g-n*dot(g,n))*w); }
// What a mirror sees: the ground or the body below, the sky above it.
vec3 around(vec3 d,vec3 up,vec3 low,vec3 high,float hor,float rough){ float h=dot(d,up); return mix(low,high*mix(1.5,.75,sqrt(clamp(h,0.,1.))),smoothstep(hor-rough-.02,hor+rough+.02,h)); }
void main(){
  vec3 V=normalize(-vP), n=normalize(vNo); if(!gl_FrontFacing) n=-n; float dist=length(vP), foot=dist*uPixel;
  vec3 alb=uTint; float metal=uMetal, rough=uRough; if(uHas>.5){ vec4 t=texture(uMap,vU); alb*=pow(t.rgb,vec3(2.2)); if(t.a<.35) discard; }
  float ao=vC.r; vec4 cl=noised(ivec3(0),vO*3.1+5.,71u);
  if(uFin==0||uFin==7){ metal=1.; rough=.30; alb=uTint*.92; n=bump(n,vO,7.,.13,foot,3u); n=bump(n,vO*vec3(1.,1.6,.8),21.,.12,foot,4u); n=bump(n,vO,63.,.06,foot,5u); rough+=.10*smoothstep(0.,.3,21.*foot); }
  else if(uFin==1){ metal=1.; rough=.36+.08*cl.x; alb=uTint*vec3(.86,.87,.88); n=bump(n,vO,150.,.015,foot,6u); }
  else if(uFin==2){ metal=0.; rough=.52; alb=uTint*(.74+.05*cl.x); }
  else if(uFin==3){ metal=0.; rough=.86; alb=vec3(.055)*uTint*(1.+.5*cl.x); n=bump(n,vO,90.,.10,foot,7u); }
  else if(uFin==4){ metal=0.; rough=.10; float c=noised(ivec3(0),floor(vO*11.)*1.7,8u).x; alb=mix(vec3(.010,.017,.050),vec3(.016,.028,.085),.5+c); }
  else if(uFin==5){ metal=0.; rough=.6; alb=uTint*(.33+.04*cl.x); }
  else if(uFin==6){ metal=0.; rough=.08; alb=uTint*.014; }
  vec3 up=normalize(vP+uCam), N=normalize(uM*n); if(dot(N,V)<0.) N=normalize(N-V*dot(N,V)*1.02);
  vec3 E,skyE; float sh,hor; vec3 low,high,amb; lit(up,N,E,sh,low,high,amb,hor);
  // Dust of the place on whatever looks up.
  float dust=uDust*smoothstep(.15,.95,dot(N,up)+.35*cl.x+.25*noised(ivec3(0),vO*17.,9u).x)*(uFin==4?.55:1.); alb=mix(alb,uGround*1.25,dust); metal*=1.-dust; rough=mix(rough,.95,dust);
  float a=max(rough*rough,.012), nl=max(dot(N,uSun),0.), nv=max(dot(N,V),.04); vec3 H=normalize(V+uSun), F0=mix(vec3(.04),alb,metal);
  float nh=max(dot(N,H),0.), vh=max(dot(V,H),0.); vec3 F=F0+(1.-F0)*pow(1.-vh,5.); float k=(rough+1.)*(rough+1.)/8., G=1./(4.*(nl*(1.-k)+k)*(nv*(1.-k)+k));
  vec3 L=E*nl*sh*(alb*(1.-metal)/3.14159*(1.-F)+min(F*D(nh,a)*G,vec3(30.)));
  L+=alb*(1.-metal)*amb*ao;
  vec3 R=reflect(-V,N), Fr=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.); L+=around(R,up,low,high,hor,rough)*Fr*mix(ao,1.,.25);
  L+=uLight*uTint; o=vec4(finish(L),1);
}`;
// Light on a craft of a round planet: the same sun, sky, clouds and glow of a deck that the ground has.
const ORBIT = G => G.LIGHT + G.CLOUD + `uniform sampler2D uSkyE; uniform vec3 uSun,uCam; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn; uniform vec4 uGlow; uniform vec3 uDeckCol; uniform float uOver;
in vec3 vP;
` + G.SHADE + `void lit(vec3 up,vec3 N,out vec3 E,out float sh,out vec3 low,out vec3 high,out vec3 amb,out float hor){
  float r=length(vP+uCam), mu=dot(up,uSun), alt=max(r-uRg,0.); bool out_=r>uRt; float eclipse=hit(vP+uCam,uSun,uRg).x; bool dark=eclipse>0.&&eclipse<1e29;
  vec3 T=out_?vec3(dark?0.:1.):transAt(max(r,uRg+1.),mu); float day=out_?1.:smoothstep(-.02,.03,mu+alt/uRg*2.); bool under=uOver>.5&&alt<uDeck.y;
  float cs=1.; ${/cloudShade/.test(G.CLOUD) ? "if(uDeck.w>0.&&mu>-.05&&!out_&&!under) cs=cloudShade(vP+uCam,uSun,length(vP)*uPixel);" : ""}
  E=uSunE*T*day*cs*(under?.25:1.); sh=shade(N); hor=-sqrt(max(0.,1.-pow(uRg/max(r,uRg),2.)));
  float air=uOver>.5?(under?1.:0.):exp(-alt/uHr); vec3 skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb*air; vec3 grey=mix(skyE,vec3(dot(skyE,vec3(.33))),.4), glow=uGlow.rgb*uGlow.a*(under?1.:0.);
  vec3 floor_=uOver>.5&&!under?uDeckCol:uGround; float near=1.-hor*hor*.0; low=floor_/3.14159*(uSunE*max(mu,0.)*(uOver>.5&&under?.25:cs)+skyE)*near+uGround*glow*.8; high=grey/3.14159*2.4+glow*.42;
  float hemi=.5+.5*dot(N,up); amb=(grey*(3.6+2.4*smoothstep(3.,.05,length(vP)))*mix(.35,1.,hemi))/3.14159+low*3.14159/3.14159*(1.-hemi)*(1.+hor)+glow*mix(.45,1.,hemi); }
vec3 finish(vec3 c){ return c; }
`;
const FOOT_VS = head => head + `void main(){ gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.); }`;
const FOOT_FS = head => head + `uniform sampler2D uDepth,uFoot; uniform mat4 uInv; uniform mat3 uM; uniform vec3 uRel; uniform vec2 uRes; uniform float uK,uS; out vec4 o;
void main(){ vec2 u=gl_FragCoord.xy/uRes; float z=texture(uDepth,u).r; if(z>=1.) discard; vec4 p=uInv*vec4(u*2.-1.,z*2.-1.,1.); vec3 q=transpose(uM)*(p.xyz/p.w/uK-uRel); if(abs(q.x)>uS||abs(q.z)>uS||abs(q.y)>.6*uS) discard;
  float a=texture(uFoot,q.xz/uS*.5+.5).r*smoothstep(1.,.86,max(abs(q.x),abs(q.z))/uS)*smoothstep(.6,.2,abs(q.y)/uS); o=vec4(0,0,0,a*.86); }`;

class Painter {
  constructor(view) { this.v = view; this.gl = view.gl; this.models = new Map(); this.programs = {}; const G = window.GenesisOrbit && window.GenesisOrbit.GLSL; this.orbit = !!(G && view.air);
    if (!this.orbit) return; this.program("craft", VS(G.HEAD), G.HEAD + G.NOISE + "uniform vec3 uGround; uniform float uPixel;\n" + ORBIT(G) + BODY.replace("in vec3 vP,vN,vO,vNo;", "in vec3 vN,vO,vNo;").replace("uniform vec3 uTint,uGround,uLight;", "uniform vec3 uTint,uLight;").replace(",uHas,uPixel;", ",uHas;"));
    this.program("depth", VS(G.HEAD), G.HEAD + "void main(){}"); this.program("foot", FOOT_VS(G.HEAD), FOOT_FS(G.HEAD)); this.white = this.texture(1, 1, new Uint8Array([255, 255, 255, 255])); this.none = this.gl.createVertexArray(); }
  program(name, vs, fs) { const gl = this.gl, p = gl.createProgram(), s = [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]].map(([t, src]) => { const h = gl.createShader(t); gl.shaderSource(h, src); gl.compileShader(h); gl.attachShader(p, h); return h; }); gl.linkProgram(p); this.programs[name] = { p, s, u: null }; }
  // The programs are shared with the view's own helpers: they set whatever uniform the current program has.
  use(name) { const gl = this.gl, q = this.programs[name]; if (!q.u) { if (!gl.getProgramParameter(q.p, gl.LINK_STATUS)) throw new Error("craft.js " + name + ": " + (q.s.map(h => gl.getShaderInfoLog(h)).join("\n") || gl.getProgramInfoLog(q.p)));
      q.u = {}; q.unit = {}; let unit_ = 0; gl.useProgram(q.p); for (let i = 0, n = gl.getProgramParameter(q.p, gl.ACTIVE_UNIFORMS); i < n; i++) { const a = gl.getActiveUniform(q.p, i), k = a.name.replace(/\[0\]$/, ""), l = gl.getUniformLocation(q.p, a.name); q.u[k] = l; if ([gl.SAMPLER_2D, gl.SAMPLER_3D, gl.SAMPLER_2D_SHADOW].includes(a.type)) { q.unit[k] = unit_; gl.uniform1i(l, unit_++); } } }
    gl.useProgram(q.p); return this.v.cur = q; }
  m3(k, m) { const l = this.v.cur.u[k]; if (l) this.gl.uniformMatrix3fv(l, false, m); }
  texture(w, h, data, one) { const gl = this.gl, t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 14); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); if (one) gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, w, h, 0, gl.RED, gl.UNSIGNED_BYTE, data); else if (data instanceof Uint8Array) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, data); else { gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, data); gl.generateMipmap(gl.TEXTURE_2D); }
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, one || data instanceof Uint8Array ? gl.LINEAR : gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR); const e = one ? gl.CLAMP_TO_EDGE : gl.REPEAT; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, e); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, e); return t; }
  model(name) { // null until it has come; the frame is asked for again then
    if (this.models.has(name)) return this.models.get(name); this.models.set(name, null);
    get("models/" + name + ".glb", "arrayBuffer").then(parse).then(m => { if (this.dead) return; const gl = this.gl, pics = new Map(), buf = (d, at, n, type, norm) => { gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, d, gl.STATIC_DRAW); gl.enableVertexAttribArray(at); gl.vertexAttribPointer(at, n, type, !!norm, 0, 0); };
      const parts = m.parts.map(p => { const vao = gl.createVertexArray(); gl.bindVertexArray(vao); buf(p.P, 0, 3, gl.FLOAT); buf(p.N, 1, 3, gl.FLOAT); if (p.UV) buf(p.UV, 2, 2, gl.FLOAT); buf(p.C, 3, 4, gl.UNSIGNED_BYTE, true); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, p.ix, gl.STATIC_DRAW); gl.bindVertexArray(null);
        if (p.image && !pics.has(p.image)) pics.set(p.image, this.texture(0, 0, p.image)); return { vao, n: p.ix.length, finish: p.finish, tint: p.tint, metal: p.metal, rough: p.rough, both: p.both, glow: p.glow, map: p.image ? pics.get(p.image) : null }; });
      const f = footing(m); this.models.set(name, { parts, lo: m.lo, hi: m.hi, size: Math.max(...m.hi.map((h, i) => h - m.lo[i])), radius: Math.max(...m.hi, ...m.lo.map(l => -l)), foot: this.texture(f.n, f.n, f.out, true), footS: f.S }); if (this.onload) this.onload(name);
    }).catch(e => console.warn("craft.js:", name, e.message)); return null;
  }
  // `list`: [{model, rel (metres from the eye), M (columns: right, up, front), dust, stands}]
  draw(list) {
    const v = this.v, gl = this.gl, g = v.g; if (!list.length) return; const ground = list.filter(q => q.stands);
    if (ground.length) { if (this.colour !== v.sceneC) { if (this.flat) gl.deleteFramebuffer(this.flat); this.flat = v.target([this.colour = v.sceneC]); } gl.bindFramebuffer(gl.FRAMEBUFFER, this.flat); gl.viewport(0, 0, v.w, v.h); this.use("foot"); gl.bindVertexArray(this.none); gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.enable(gl.BLEND); gl.blendFunc(gl.ZERO, gl.ONE_MINUS_SRC_ALPHA);
      v.m4("uInv", v.inv); v.f("uK", v.K); v.f("uRes", v.w, v.h); v.tex("uDepth", v.sceneD); for (const q of ground) { if (len(q.rel) > q.model.footS * 90) continue; this.m3("uM", q.M); v.v3("uRel", q.rel); v.f("uS", q.model.footS); v.tex("uFoot", q.model.foot); this.quad(q); } gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.bindFramebuffer(gl.FRAMEBUFFER, v.sceneF); gl.viewport(0, 0, v.w, v.h); }
    this.use("craft"); v.air(); v.cloudUniforms(); v.m4("uVP", v.VP); v.f("uK", v.K); v.v3("uSun", v.sunDir); v.v3("uCam", v.eye); v.tex("uSkyE", v.skyE); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR); v.v3("uSB", v.SB); if (v.SM.length && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM); v.f("uPixel", 1 / v.focal);
    const up = unit(v.eye), mu = dot(up, v.sunDir), w = g.overcast ? Math.max(.03, smooth(-.25, .5, mu)) * 14 : 0, c = g.air.ground; v.f("uGlow", c[0] / 1000 * 3.2, c[1] / 1000 * 3.2, c[2] / 1000 * 3.2, w); v.f("uOver", g.overcast ? 1 : 0); v.v3("uDeckCol", g.deckColor || [.86, .76, .55]); v.v3("uGround", g.ground && g.ground.soil || [.2, .18, .15]);
    gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.CULL_FACE); for (const q of list) { v.v3("uRel", q.rel); this.m3("uM", q.M); v.f("uDust", q.dust || 0); for (const p of q.model.parts) { gl.uniform1i(v.cur.u.uFin, p.finish); v.v3("uTint", p.tint); v.v3("uLight", p.glow); v.f("uMetal", p.metal); v.f("uRough", p.rough); v.f("uHas", p.map ? 1 : 0); v.tex("uMap", p.map || this.white); gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, gl.UNSIGNED_INT, 0); } }
    gl.bindVertexArray(null);
  }
  quad(q) { // one screen's worth of the box around the feet: a scissor round it, then a triangle over everything
    const gl = this.gl, v = this.v, S = q.model.footS; let x0 = 1, x1 = -1, y0 = 1, y1 = -1, cut = false; for (let i = 0; i < 8; i++) { const p = [i & 1 ? S : -S, i & 2 ? .6 * S : -.6 * S, i & 4 ? S : -S], a = add(add(add(q.rel, q.M.slice(0, 3), p[0]), q.M.slice(3, 6), p[1]), q.M.slice(6, 9), p[2]), m = v.VP, k = v.K, w = (m[3] * a[0] + m[7] * a[1] + m[11] * a[2]) * k + m[15]; if (w <= 1e-6) { cut = true; break; } const X = ((m[0] * a[0] + m[4] * a[1] + m[8] * a[2]) * k + m[12]) / w, Y = ((m[1] * a[0] + m[5] * a[1] + m[9] * a[2]) * k + m[13]) / w; x0 = Math.min(x0, X); x1 = Math.max(x1, X); y0 = Math.min(y0, Y); y1 = Math.max(y1, Y); }
    if (cut) [x0, x1, y0, y1] = [-1, 1, -1, 1]; const X0 = Math.floor((clamp(x0, -1, 1) * .5 + .5) * v.w), Y0 = Math.floor((clamp(y0, -1, 1) * .5 + .5) * v.h), W = Math.ceil((clamp(x1, -1, 1) * .5 + .5) * v.w) - X0, H = Math.ceil((clamp(y1, -1, 1) * .5 + .5) * v.h) - Y0; if (W <= 0 || H <= 0) return; gl.enable(gl.SCISSOR_TEST); gl.scissor(X0, Y0, W, H); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.disable(gl.SCISSOR_TEST);
  }
  shadow(list, m) { const v = this.v, gl = this.gl; if (!list.length) return; this.use("depth"); v.m4("uVP", m); v.f("uK", 1); for (const q of list) { v.v3("uRel", q.rel); this.m3("uM", q.M); for (const p of q.model.parts) { gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, gl.UNSIGNED_INT, 0); } } gl.bindVertexArray(null); }
  dispose() { this.dead = true; }
}
