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
// The site keeps the models packed under their own names (examples/site.py); some servers unpack them themselves.
const inflate = async b => { const h = new Uint8Array(b, 0, 2); return h[0] === 31 && h[1] === 139 ? new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer() : b; };
const fetched = {}, get = (u, how = "json") => fetched[u] = fetched[u] || fetch(window.SITE && SITE.models && /^models\/[^/]*\.glb$/.test(u) ? SITE.models + "craft/" + u.slice(7) : HERE + u + V).then(r => { if (!r.ok) throw new Error(u + ": " + r.status); return r[how](); });
const calm = matchMedia("(prefers-reduced-motion: reduce)"), phone = matchMedia("(pointer: coarse)").matches;

/* ---------- models ------------------------------------------------------------------------------------ */
// A GLB as triangles by material. Quantised or plain numbers, node matrices, and the maps of a skin (tools/craft/skin.py):
// colour, relief, and occlusion, roughness and metal in one picture.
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
      parts.push({ P, N, C, UV: map && p.attributes["TEXCOORD_" + (map.texCoord || 0)] !== undefined ? read(p.attributes["TEXCOORD_" + (map.texCoord || 0)]) : null, ix, finish: x.finish ?? -1, tint: (x.tint || b.baseColorFactor || [.8, .8, .8]).slice(0, 3), metal: b.metallicFactor ?? 1, rough: b.roughnessFactor ?? 1, map: map ? j.textures[map.index] : null, relief: M.normalTexture ? j.textures[M.normalTexture.index] : null, orm: b.metallicRoughnessTexture ? j.textures[b.metallicRoughnessTexture.index] : null, both: !!M.doubleSided, glow: M.emissiveFactor || [0, 0, 0] });
    }
    for (const k of q.children || []) walk(k, m);
  };
  for (const i of j.scenes[j.scene || 0].nodes) walk(i, I);
  const images = {}, open = async t => { const x = t.extensions && t.extensions.EXT_texture_webp, i = x ? x.source : t.source, im = j.images[i], v = j.bufferViews[im.bufferView], how = { colorSpaceConversion: "none", premultiplyAlpha: "none" };
    return images[i] = images[i] || createImageBitmap(new Blob([new Uint8Array(buffer, bin + (v.byteOffset || 0), v.byteLength)], { type: im.mimeType }), how).then(b => phone && b.width > 2048 ? createImageBitmap(b, { ...how, resizeWidth: 2048, resizeHeight: 2048, resizeQuality: "high" }) : b); };
  for (const p of parts) { if (p.map) p.image = await open(p.map); if (p.UV && p.relief && p.orm) { p.bumps = await open(p.relief); p.stuff = await open(p.orm); } }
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

// "name@30": a craft that has fallen lies 30 degrees over towards its heading, its lowest point on the ground and its middle over the spot.
function lean(m, tilt) {
  const c = Math.cos(tilt * RAD), s = Math.sin(tilt * RAD), lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9], turn = A => { for (let i = 0; i < A.length; i += 3) { const y = A[i + 1], z = A[i + 2]; A[i + 1] = y * c - z * s; A[i + 2] = y * s + z * c; } };
  for (const A of new Set(m.parts.map(p => p.N))) turn(A);
  const all = new Set(m.parts.map(p => p.P)); for (const A of all) { turn(A); for (let i = 0; i < A.length; i++) { lo[i % 3] = Math.min(lo[i % 3], A[i]); hi[i % 3] = Math.max(hi[i % 3], A[i]); } }
  const off = [(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]; for (const A of all) for (let i = 0; i < A.length; i++) A[i] -= off[i % 3]; m.lo = lo.map((v, i) => v - off[i]); m.hi = hi.map((v, i) => v - off[i]);
}

// Whether the wide sides, the panels most of all, look forward (+Z) and not up: that side is then turned to the Sun.
function broadside(m) { let up = 0, on = 0; for (const { P, ix } of m.parts) for (let t = 0; t < ix.length; t += 3) { const [a, b, c] = [0, 1, 2].map(k => ix[t + k] * 3), u = [0, 1, 2].map(i => P[b + i] - P[a + i]), v = [0, 1, 2].map(i => P[c + i] - P[a + i]); up += Math.abs(u[2] * v[0] - u[0] * v[2]); on += Math.abs(u[0] * v[1] - u[1] * v[0]); } return on > 2 * up; }

/* ---------- drawing ----------------------------------------------------------------------------------- */
const VS = head => head + `layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; layout(location=3) in vec4 aC;
uniform mat4 uVP; uniform mat3 uM; uniform vec3 uRel; uniform float uK; out vec3 vP,vN,vO,vNo; out vec2 vU; out vec4 vC;
void main(){ vO=aP; vNo=aN; vN=uM*aN; vP=uM*aP+uRel; vU=aU; vC=aC; gl_Position=uVP*vec4(vP*uK,1); }`;
const BODY = `in vec3 vN,vO,vNo; in vec2 vU; in vec4 vC; layout(location=0) out vec4 o;
uniform mat3 uM; uniform int uFin; uniform vec3 uTint,uLight; uniform float uMetal,uRough,uDust,uHas; uniform sampler2D uMap,uBumps,uStuff;
float D(float nh,float a){ float a2=a*a, k=nh*nh*(a2-1.)+1.; return a2/(3.14159*k*k); }
vec3 bump(vec3 n,vec3 p,float f,float amount,float foot,uint s){ float w=amount*smoothstep(.45,.12,f*foot); if(w<=0.) return n; vec3 g=noised(ivec3(0),p*f+17.,s).yzw; return normalize(n-(g-n*dot(g,n))*w); }
// What a mirror sees: the ground or the body below, the sky above it.
vec3 around(vec3 d,vec3 up,vec3 low,vec3 high,float hor,float rough){ float h=dot(d,up); return mix(low,high*mix(1.5,.75,sqrt(clamp(h,0.,1.))),smoothstep(hor-rough-.02,hor+rough+.02,h)); }
void main(){
  vec3 V=normalize(-vP), n=normalize(vNo); if(!gl_FrontFacing) n=-n; float dist=length(vP), foot=dist*uPixel;
  vec3 alb=uTint; float metal=uMetal, rough=uRough; if(uHas>.5){ vec4 t=texture(uMap,vU); alb*=pow(t.rgb,vec3(2.2)); if(t.a<.35) discard; }
  float ao=vC.r; if(uHas>1.5){ // a painted skin: its own relief, shade, gloss and dust
    vec3 q0=dFdx(vO),q1=dFdy(vO),m=texture(uBumps,vU).xyz*2.-1.,k=texture(uStuff,vU).rgb; vec2 s0=dFdx(vU),s1=dFdy(vU); ao*=k.r; rough=clamp(k.g,.05,1.); metal=k.b;
    vec3 a=cross(q1,n),b=cross(n,q0),T=a*s0.x+b*s1.x,B=-a*s0.y-b*s1.y; float d=max(dot(T,T),dot(B,B)),f=dot(cross(q0,q1),n)<0.?-1.:1.; if(!gl_FrontFacing) f=-f; if(d>0.) n=normalize((T*m.x+B*m.y)*f*inversesqrt(d)+n*max(m.z,.05)); }
  vec4 cl=noised(ivec3(0),vO*3.1+5.,71u);
  if(uFin==0||uFin==7){ metal=.8; rough=.30; alb=uTint*.92; n=bump(n,vO,7.,.13,foot,3u); n=bump(n,vO*vec3(1.,1.6,.8),21.,.12,foot,4u); n=bump(n,vO,63.,.06,foot,5u); rough+=.10*smoothstep(0.,.3,21.*foot); }
  else if(uFin==1){ metal=.82; rough=.36+.08*cl.x; alb=uTint*vec3(.86,.87,.88); n=bump(n,vO,150.,.015,foot,6u); }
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
  if(uTorch.x>0.) L+=torchOn(vP,N,alb*(1.-metal))+uTorch*torchBeam(vP)*Fr*mix(.10,.5,pow(nv,2./max(a,.05)))*mix(ao,1.,.25);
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
  float hemi=.5+.5*dot(N,up); amb=(grey*(3.6+2.4*smoothstep(3.,.05,length(vP)))*mix(.35,1.,hemi))/3.14159+low*3.14159/3.14159*(1.-hemi)*(1.+hor)+glow*mix(.45,1.,hemi); if(out_){ amb+=vec3(.065); high+=vec3(.03); } }
vec3 finish(vec3 c){ return c; }
`;
const FOOT_VS = head => head + `void main(){ gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.); }`;
const FOOT_FS = head => head + `uniform sampler2D uDepth,uFoot; uniform mat4 uInv; uniform mat3 uM; uniform vec3 uRel; uniform vec2 uRes; uniform float uK,uS; out vec4 o;
void main(){ vec2 u=gl_FragCoord.xy/uRes; float z=texture(uDepth,u).r; if(z>=1.) discard; vec4 p=uInv*vec4(u*2.-1.,z*2.-1.,1.); vec3 q=transpose(uM)*(p.xyz/p.w/uK-uRel); if(abs(q.x)>uS||abs(q.z)>uS||abs(q.y)>.6*uS) discard;
  float a=texture(uFoot,q.xz/uS*.5+.5).r*smoothstep(1.,.86,max(abs(q.x),abs(q.z))/uS)*smoothstep(.6,.2,abs(q.y)/uS); o=vec4(0,0,0,a*.86); }`;

const BODY_FS = (G, light) => G.HEAD + G.NOISE + "uniform vec3 uGround; uniform float uPixel;\n" + light + BODY;
class Painter {
  constructor(view) { this.v = view; this.gl = view.gl; this.models = new Map(); this.programs = {}; const G = window.GenesisOrbit && window.GenesisOrbit.GLSL; this.orbit = !!(G && view.air);
    if (!this.orbit) return; this.program("craft", VS(G.HEAD), BODY_FS(G, ORBIT(G)));
    this.program("depth", VS(G.HEAD), G.HEAD + "void main(){}"); this.program("foot", FOOT_VS(G.HEAD), FOOT_FS(G.HEAD)); this.white = this.texture(1, 1, new Uint8Array([255, 255, 255, 255])); this.none = this.gl.createVertexArray(); }
  program(name, vs, fs) { const gl = this.gl, p = gl.createProgram(), s = [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]].map(([t, src]) => { const h = gl.createShader(t); gl.shaderSource(h, src); gl.compileShader(h); gl.attachShader(p, h); return h; }); gl.linkProgram(p); this.programs[name] = { p, s, u: null }; }
  // The programs are shared with the view's own helpers: they set whatever uniform the current program has.
  use(name) { const gl = this.gl, q = this.programs[name]; if (!q.u) { if (!gl.getProgramParameter(q.p, gl.LINK_STATUS)) throw new Error("craft.js " + name + ": " + (q.s.map(h => gl.getShaderInfoLog(h)).join("\n") || gl.getProgramInfoLog(q.p)));
      q.u = {}; q.unit = {}; let unit_ = 0; gl.useProgram(q.p); for (let i = 0, n = gl.getProgramParameter(q.p, gl.ACTIVE_UNIFORMS); i < n; i++) { const a = gl.getActiveUniform(q.p, i), k = a.name.replace(/\[0\]$/, ""), l = gl.getUniformLocation(q.p, a.name); q.u[k] = l; if ([gl.SAMPLER_2D, gl.SAMPLER_3D, gl.SAMPLER_2D_SHADOW].includes(a.type)) { q.unit[k] = unit_; gl.uniform1i(l, unit_++); } } }
    gl.useProgram(q.p); return this.v.cur = q; }
  m3(k, m) { const l = this.v.cur.u[k]; if (l) this.gl.uniformMatrix3fv(l, false, m); }
  texture(w, h, data, one) { const gl = this.gl, t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 14); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); if (one) gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, w, h, 0, gl.RED, gl.UNSIGNED_BYTE, data); else if (data instanceof Uint8Array) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, data); else { gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, data); gl.generateMipmap(gl.TEXTURE_2D); const x = gl.getExtension("EXT_texture_filter_anisotropic"); if (x) gl.texParameterf(gl.TEXTURE_2D, x.TEXTURE_MAX_ANISOTROPY_EXT, 8); }
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, one || data instanceof Uint8Array ? gl.LINEAR : gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR); const e = one ? gl.CLAMP_TO_EDGE : gl.REPEAT; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, e); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, e); return t; }
  tries = new Map();
  again(name) { if (this.tries.get(name) > 2) { this.tries.delete(name); this.models.delete(name); } }
  model(name) { // null until it has come; the frame is asked for again then, three times when it does not come
    if (this.models.has(name)) return this.models.get(name); this.models.set(name, null);
    const [file, tilt] = name.split("@"); get("models/" + file + ".glb", "arrayBuffer").then(inflate).then(parse).then(m => { if (tilt) lean(m, +tilt); if (this.dead) return; const gl = this.gl, pics = new Map(), buf = (d, at, n, type, norm) => { gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, d, gl.STATIC_DRAW); gl.enableVertexAttribArray(at); gl.vertexAttribPointer(at, n, type, !!norm, 0, 0); };
      const parts = m.parts.map(p => { const vao = gl.createVertexArray(); gl.bindVertexArray(vao); buf(p.P, 0, 3, gl.FLOAT); buf(p.N, 1, 3, gl.FLOAT); if (p.UV) buf(p.UV, 2, 2, gl.FLOAT); buf(p.C, 3, 4, gl.UNSIGNED_BYTE, true); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, p.ix, gl.STATIC_DRAW); gl.bindVertexArray(null);
        const put = i => { if (i && !pics.has(i)) { pics.set(i, this.texture(0, 0, i)); i.close(); } return i ? pics.get(i) : null; }; return { vao, n: p.ix.length, finish: p.finish, tint: p.tint, metal: p.metal, rough: p.rough, both: p.both, glow: p.glow, map: put(p.image), bumps: put(p.bumps), stuff: put(p.stuff) }; });
      const f = footing(m); this.models.set(name, { parts, lo: m.lo, hi: m.hi, size: Math.max(...m.hi.map((h, i) => h - m.lo[i])), radius: Math.max(...m.hi, ...m.lo.map(l => -l)), broad: broadside(m), foot: this.texture(f.n, f.n, f.out, true), footS: f.S }); if (this.onload) this.onload(name);
    this.tries.delete(name); }).catch(e => { console.warn("craft.js:", name, e.message); if (this.dead) return; const n = (this.tries.get(name) || 0) + 1; this.tries.set(name, n); if (n < 3) setTimeout(() => { this.models.delete(name); if (this.onload) this.onload(name); }, n * 2000); else if (this.onfail) this.onfail(name); }); return null;
  }
  // `list`: [{model, rel (metres from the eye), M (columns: right, up, front), dust, stands}]
  draw(list) {
    const v = this.v, gl = this.gl, g = v.g; if (!list.length) return; const ground = list.filter(q => q.stands);
    if (ground.length) { if (this.colour !== v.sceneC) { if (this.flat) gl.deleteFramebuffer(this.flat); this.flat = v.target([this.colour = v.sceneC]); } gl.bindFramebuffer(gl.FRAMEBUFFER, this.flat); gl.viewport(0, 0, v.w, v.h); this.use("foot"); gl.bindVertexArray(this.none); gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.enable(gl.BLEND); gl.blendFunc(gl.ZERO, gl.ONE_MINUS_SRC_ALPHA);
      v.m4("uInv", v.inv); v.f("uK", v.K); v.f("uRes", v.w, v.h); v.tex("uDepth", v.sceneD); for (const q of ground) { if (len(q.rel) > q.model.footS * 90) continue; this.m3("uM", q.M); v.v3("uRel", q.rel); v.f("uS", q.model.footS); v.tex("uFoot", q.model.foot); this.quad(q); } gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.bindFramebuffer(gl.FRAMEBUFFER, v.sceneF); gl.viewport(0, 0, v.w, v.h); }
    this.use("craft"); v.air(); v.cloudUniforms(); v.m4("uVP", v.VP); v.f("uK", v.K); v.v3("uSun", v.sunDir); v.v3("uCam", v.eye); v.tex("uSkyE", v.skyE); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR); v.v3("uSB", v.SB); if (v.SM.length && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM); v.f("uPixel", 1 / v.focal);
    const up = unit(v.eye), mu = dot(up, v.sunDir), w = g.overcast ? Math.max(.03, smooth(-.25, .5, mu)) * 14 : 0, c = g.air.ground; v.f("uGlow", ...(v.glow || [c[0] / 1000 * 3.2, c[1] / 1000 * 3.2, c[2] / 1000 * 3.2, w])); v.f("uOver", g.overcast ? 1 : 0); v.v3("uDeckCol", g.deckColor || [.86, .76, .55]); v.v3("uGround", g.ground && g.ground.soil || [.2, .18, .15]);
    this.solid(list);
  }
  solid(list) { const v = this.v, gl = this.gl; gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.CULL_FACE); for (const q of list) { v.v3("uRel", q.rel); this.m3("uM", q.M); for (const p of q.model.parts) { gl.uniform1i(v.cur.u.uFin, p.finish); v.v3("uTint", p.tint); v.v3("uLight", p.glow); v.f("uMetal", p.metal); v.f("uRough", p.rough); v.f("uHas", p.stuff ? 2 : p.map ? 1 : 0); v.f("uDust", p.stuff ? 0 : q.dust || 0); v.tex("uMap", p.map || this.white); v.tex("uBumps", p.bumps || this.white); v.tex("uStuff", p.stuff || this.white); gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, gl.UNSIGNED_INT, 0); } } gl.bindVertexArray(null); }
  quad(q) { // one screen's worth of the box around the feet: a scissor round it, then a triangle over everything
    const gl = this.gl, v = this.v, S = q.model.footS; let x0 = 1, x1 = -1, y0 = 1, y1 = -1, cut = false; for (let i = 0; i < 8; i++) { const p = [i & 1 ? S : -S, i & 2 ? .6 * S : -.6 * S, i & 4 ? S : -S], a = add(add(add(q.rel, q.M.slice(0, 3), p[0]), q.M.slice(3, 6), p[1]), q.M.slice(6, 9), p[2]), m = v.VP, k = v.K, w = (m[3] * a[0] + m[7] * a[1] + m[11] * a[2]) * k + m[15]; if (w <= 1e-6) { cut = true; break; } const X = ((m[0] * a[0] + m[4] * a[1] + m[8] * a[2]) * k + m[12]) / w, Y = ((m[1] * a[0] + m[5] * a[1] + m[9] * a[2]) * k + m[13]) / w; x0 = Math.min(x0, X); x1 = Math.max(x1, X); y0 = Math.min(y0, Y); y1 = Math.max(y1, Y); }
    if (cut) [x0, x1, y0, y1] = [-1, 1, -1, 1]; const X0 = Math.floor((clamp(x0, -1, 1) * .5 + .5) * v.w), Y0 = Math.floor((clamp(y0, -1, 1) * .5 + .5) * v.h), W = Math.ceil((clamp(x1, -1, 1) * .5 + .5) * v.w) - X0, H = Math.ceil((clamp(y1, -1, 1) * .5 + .5) * v.h) - Y0; if (W <= 0 || H <= 0) return; gl.enable(gl.SCISSOR_TEST); gl.scissor(X0, Y0, W, H); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.disable(gl.SCISSOR_TEST);
  }
  shadow(list, m) { const v = this.v, gl = this.gl; if (!list.length) return; this.use("depth"); v.m4("uVP", m); v.f("uK", 1); for (const q of list) { v.v3("uRel", q.rel); this.m3("uM", q.M); for (const p of q.model.parts) { gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, gl.UNSIGNED_INT, 0); } } gl.bindVertexArray(null); }
  dispose() { this.dead = true; }
}

/* ---------- a sheet of our own over the viewers of rocks and giants ------------------------------------ */
// Rock and Far keep their own depth, so craft there are drawn on a clear canvas above, lit by the sun and by the body.
const PLAIN = G => G.TORCH + `uniform vec3 uSun,uCam,uSunE; uniform float uR,uFill;
in vec3 vP;
vec2 hitb(vec3 o,vec3 d,float r){ float b=dot(o,d),c=dot(o,o)-r*r,q=b*b-c; return q<0.?vec2(1e30):vec2(-b-sqrt(q),-b+sqrt(q)); }
void lit(vec3 up,vec3 N,out vec3 E,out float sh,out vec3 low,out vec3 high,out vec3 amb,out float hor){
  float r=length(vP+uCam), mu=dot(up,uSun); vec2 e=hitb((vP+uCam)/uR,uSun,.998); bool dark=e.x>0.&&e.x<1e29; E=uSunE*(dark?0.:1.); sh=1.; float q=min(uR/r,1.); hor=-sqrt(max(0.,1.-q*q));
  low=uGround/3.14159*uSunE*max(mu,0.); high=vec3(.012); amb=low*(.5-.5*dot(N,up))*(1.+hor)+vec3(uFill); }
vec3 finish(vec3 c){ c*=.62; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); return pow(clamp(c,0.,1.),vec3(1./2.2)); }
`;
class Sheet {
  constructor(sky) { const c = this.canvas = document.createElement("canvas"); c.className = "craft-sheet"; sky.append(c); const gl = this.gl = c.getContext("webgl2", { alpha: true, antialias: true, premultipliedAlpha: true }); if (!gl) return; this.programs = {}; this.sheet = true; }
  f(k, ...v) { const l = this.cur.u[k]; if (l) this.gl["uniform" + v.length + "f"](l, ...v); }
  v3(k, v) { const l = this.cur.u[k]; if (l) this.gl.uniform3f(l, v[0], v[1], v[2]); }
  m4(k, m) { const l = this.cur.u[k]; if (l) this.gl.uniformMatrix4fv(l, false, m); }
  tex(k, t) { const gl = this.gl, n = this.cur.unit[k]; if (n === undefined) return; gl.activeTexture(gl.TEXTURE0 + n); gl.bindTexture(gl.TEXTURE_2D, t); }
  aim(q, near) { // the camera of the viewer below
    const c = this.canvas, d = Math.min(devicePixelRatio || 1, 2), w = Math.round(c.clientWidth * d), h = Math.round(c.clientHeight * d), { x, y, z, th, asp, ox, oy } = q.axes; if (c.width !== w || c.height !== h) { c.width = w; c.height = h; } this.w = w; this.h = h; this.eye = q.eye; this.focal = h / 2 / th; this.K = 1 / near; const ff = 4e4;
    const P = [1 / (th * asp), 0, 0, 0, 0, 1 / th, 0, 0, -ox, -oy, -(ff + 1) / (ff - 1), -1, 0, 0, -2 * ff / (ff - 1), 0], W = [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, 0, 0, 0, 1], o = this.VP = new Array(16).fill(0); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) for (let k = 0; k < 4; k++) o[c * 4 + r] += P[k * 4 + r] * W[c * 4 + k]; }
  clear() { const gl = this.gl; gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, this.canvas.width, this.canvas.height); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); this.full = false; }
  dispose() { this.canvas.remove(); const x = this.gl && this.gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); }
}
class SheetPainter extends Painter {
  constructor(v) { super(v); const G = window.GenesisOrbit.GLSL; this.program("craft", VS(G.HEAD), BODY_FS(G, PLAIN(G))); this.white = this.texture(1, 1, new Uint8Array([255, 255, 255, 255])); }
  paint(list, q) { const v = this.v, gl = this.gl; if (!list.length) { if (v.full) v.clear(); return; } v.aim(q, Math.max(.02, Math.min(...list.map(m => len(m.rel) - m.model.radius)) * .5)); v.clear(); v.full = true; this.use("craft"); v.m4("uVP", v.VP); v.f("uK", v.K); v.v3("uSun", q.sun); v.v3("uSunE", [3.14, 3.14, 3.14]); v.v3("uCam", q.eye); v.f("uR", q.R); v.f("uFill", q.fill || .02); v.f("uPixel", 1 / v.focal); v.v3("uGround", q.soil); const L = window.GenesisLamp; if (L) { const t = L.beam(q.lamp, q.axes, 2.6, () => Math.min(...list.map(m => len(m.rel)))); for (const k in t) v.f(k, ...t[k]); } this.solid(list); }
}

/* ---------- where a craft is ---------------------------------------------------------------------------- */
const rnd = s => { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return (h >>> 0) / 4294967296; };
// The path past or around a body: P to the lowest point, Q along the motion there, metres.
const axesOf = pole => { const k = pole.map(v => v * RAD), z = [Math.cos(k[1]) * Math.cos(k[0]), Math.cos(k[1]) * Math.sin(k[0]), Math.sin(k[1])], x = [-Math.sin(k[0]), Math.cos(k[0]), 0], y = cross(z, x); return v => [dot(v, x), dot(v, z), -dot(v, y)]; };   // ICRF to the body's axes
function conic(c, R, pole, gm, now) {   // now: the day to carry a silent craft of the Sun to
  const p = c.path, own = p && pole && axesOf(pole); if (own && p.line) { const P = own(p.line.slice(0, 3)), W = unit(own(p.line.slice(3))), q = add(P, W, -dot(P, W)); return { rp: len(q) * 1000, e: Infinity, P: unit(q), Q: W, f: 0, real: true }; }
  if (own && p.els) { const [a, e, i, N, w, M] = p.els, r = v => v * RAD, X = [Math.cos(r(N)), Math.sin(r(N)), 0], Y = [-Math.sin(r(N)) * Math.cos(r(i)), Math.cos(r(N)) * Math.cos(r(i)), Math.sin(r(i))], P = add(mul(X, Math.cos(r(w))), Y, Math.sin(r(w))), Q = add(mul(X, -Math.sin(r(w))), Y, Math.cos(r(w)));
    let f, m = r(M); if (now && gm) m += Math.sqrt(gm / Math.abs(a * 1000) ** 3) * (now - p.jd) * 86400; if (e < 1) { let E = m; for (let j = 0; j < 30; j++) E -= (E - e * Math.sin(E) - m) / (1 - e * Math.cos(E)); f = 2 * Math.atan(Math.sqrt((1 + e) / (1 - e)) * Math.tan(E / 2)); } else { let H = Math.asinh(m / e); for (let j = 0; j < 40; j++) H -= (e * Math.sinh(H) - H - m) / (e * Math.cosh(H) - 1); f = 2 * Math.atan(Math.sqrt((e + 1) / (e - 1)) * Math.tanh(H / 2)); }
    return { rp: a * (1 - e) * 1000, e, P: own(P), Q: own(Q), f, real: !p.shape }; }
  const h = rnd(c.id), g = rnd(c.id + "g"); if (c.orbit) { const rp = R + c.orbit.periKm * 1000, ra = R + c.orbit.apoKm * 1000, i = c.orbit.inc * RAD, N = h * TAU, n = [Math.cos(N), 0, -Math.sin(N)], u = [Math.sin(N) * Math.cos(i), Math.sin(i), Math.cos(N) * Math.cos(i)], w = (g - .5) * 1.4; return { rp, e: (ra - rp) / (ra + rp), P: add(mul(n, Math.cos(w)), u, Math.sin(w)), Q: add(mul(n, -Math.sin(w)), u, Math.cos(w)), f: (g - .5) * .5 }; }
  if (c.pass) { const rp = R + c.pass.km * 1000, e = c.pass.kmS && gm ? Math.max(1.02, rp * (c.pass.kmS * 1000) ** 2 / gm - 1) : 3, P = c.pass.lat != null ? dirOf(c.pass.lat, c.pass.lon) : dirOf((h - .5) * 40, g * 360), E = unit(cross([0, 1, 0], P)), Q = unit(add(mul(E, h > .5 ? 1 : -1), cross(P, E), (g - .5) * .8)); return { rp, e, P, Q, f: 0 }; }
  return null;
}
const on = (o, f) => { if (o.e === Infinity) return add(mul(o.P, o.rp), o.Q, o.rp * Math.tan(f)); const r = o.rp * (1 + o.e) / (1 + o.e * Math.cos(f)); return add(mul(o.P, r * Math.cos(f)), o.Q, r * Math.sin(f)); };

/* ---------- the fleet of one body ----------------------------------------------------------------------- */
const GROUPS = [["ground", "На поверхности"], ["air", "В атмосфере"], ["orbit", "На орбите"], ["pass", "Пролетели мимо"]];
const KIND = { lander: "посадочный аппарат", rover: "самоходный аппарат", helicopter: "вертолёт", balloon: "аэростат", probe: "атмосферный зонд", impactor: "ударный аппарат", sample: "аппарат для забора грунта", orbiter: "орбитальный аппарат", flyby: "пролётный аппарат", instrument: "научный прибор", stage: "ракетная ступень или двигатель" };
const STATE = { stands: "Стоит на месте", wreck: "Разбился", gone: "Разрушен", unknown: "Что с ним, неизвестно", active: "Работает сейчас", left: "Улетел дальше", silent: "Молчит, но летит" };
const nameOf = c => (T.code || "ru") === "ru" ? c.name.ru : c.name.en, say = o => o == null ? "" : typeof o === "string" ? T(o) : o[T.code || "ru"] || o.en;
function when(s) { if (!s) return ""; const [y, m, d] = s.split("-").map(Number), t = new Date(Date.UTC(y, (m || 1) - 1, d || 1)); return m ? new Intl.DateTimeFormat(T.locale, { year: "numeric", month: "long", ...(d ? { day: "numeric" } : {}), timeZone: "UTC" }).format(t) : String(y); }
const metres = m => m >= 1e6 ? T("{x} тыс. км", { x: T.num(m / 1e6, m < 1e7 ? 1 : 0) }) : m >= 1000 ? T("{x} км", { x: T.num(m / 1000, m < 1e4 ? 1 : 0) }) : T("{x} м", { x: T.num(m, m < 10 ? 1 : 0) });
const angle = (v, a, b) => T(v < 0 ? b : a, { x: T.num(Math.abs(v), 2) });

// A craft at work has a world of its own on the main screen, with its true place today (examples/solar/probe.js).
// The box "Искусственные спутники" of the page (docs/solar.md) hides the marks of what flies; craft on the ground, the list and the cards stay.
const manmade = () => !window.GENESIS_SATELLITES || window.GENESIS_SATELLITES.on;
const look = c => c.model || c.live;       // the picture of a card: craft flying now have no `model` here, the common scene draws them by `live`
const abroad = c => { const e = c.live && window.GENESIS_EXPLORE; return !!e && e.worlds.some(w => w.id === c.live); };
class Fleet {
  constructor(d, data) {
    if (d.view.engine) { this.aboard(d, data); return; } this.world = d.world; this.facade = d.view; const v = this.v = d.view.live || d.view; this.data = data; this.sky = d.sky; this.spots = d.spots; this.moving = false; this.feet = new Map(); this.orbit = !!(v.air && v.follow && window.GenesisOrbit.GLSL);
    const f = d.view.body && d.view.body.facts || {}; this.gm = f.massKg ? f.massKg * 6.6743e-11 : 0; const R = v.R; this.list = data.craft; this.box = d.sky.closest(".explore") || d.sky.parentNode;
    this.over = d.view.over || null; this.extra = []; for (const c of this.list) this.ready(c, R);
    addEventListener("genesis:satellites", this.turned = () => this.wake()); this.layer = document.createElement("div"); this.layer.className = "craft-layer"; this.ink = document.createElement("canvas"); this.layer.append(this.ink); d.sky.append(this.layer); this.tags = new Map();
    for (const c of this.list) if (c.dir || c.conic) { const b = document.createElement("button"); b.type = "button"; b.className = "craft-tag"; b.hidden = true; b.onclick = () => this.open(c.id, true); b.onpointerenter = () => { this.hot = c; this.wake(); }; b.onpointerleave = () => { this.hot = null; this.wake(); }; this.layer.append(b); this.tags.set(c, b); }
    this.panel = document.createElement("aside"); this.panel.className = "craft-panel"; this.panel.hidden = true; this.panel.onclick = e => this.click(e); this.box.append(this.panel);
    this.button = document.createElement("button"); this.button.type = "button"; this.button.className = "craft-button"; this.button.onclick = () => this.panel.hidden ? this.browse() : this.close(); this.words();
    const own = this; this.saved = {}; const over = (k, fn) => { const was = v[k]; this.saved[k] = Object.prototype.hasOwnProperty.call(v, k) ? was : null; v[k] = function (...a) { return fn.call(this, was, ...a); }; };
    over("pan", function (was, dx, dy) { if (own.steer(dx, dy)) return; own.free(); if (!own.held) { own.halt(); return was.call(this, dx, dy); } own.halt(); this.cam.head += dx * .006; this.cam.tilt = clamp(this.cam.tilt - dy * .006, .02, own.held.at && !own.held.at.altitudeKm ? 1.53 : 2.9); this.still = false; this.wake(); });
    over("turn", function (was, dx, dy) { if (own.steer(dx, dy)) return; own.halt(); return own.held ? this.pan(dx, dy) : was.call(this, dx, dy); });
    over("zoom", function (was, f, x, y) { if (own.rush(f)) return; own.halt(); own.free(); if (!own.held) return was.call(this, f, x, y); const m = own.reach(own.held) * .45; if (f < 1 && this.cam.dist * own.unit <= m) return; was.call(this, f); this.cam.dist = Math.max(this.cam.dist, m / own.unit); });
    over("home", function (was) { own.halt(); own.held = null; own.facade.sunny = true; return was.call(this); }); over("go", function (was, o) { own.halt(); own.held = null; return was.call(this, o); });
    this.unit = this.orbit ? 1 : R;
    if (this.orbit) this.paint = new Painter(v);
    else { this.sheet = new Sheet(d.sky); this.layer.before(this.sheet.canvas); this.paint = new SheetPainter(this.sheet); over("draw", function (was) { was.call(this); own.frame(); }); over("focus", function (was, q) { const g = was.call(this, q); return own.lift(this, (g - 1) * R) / R + 1; }); this.floor = v.min; Object.defineProperty(v, "min", { configurable: true, get: () => own.held || own.flight ? Math.min(own.floor, .2 / R) : own.floor }); }
    v.guest = this; this.paint.onload = () => this.wake(); this.paint.onfail = name => { if (this.shown && this.shown.pose === name) this.card(this.shown); }; this.wake();
  }
  // On AIVERSE (site/scene.js) models, points, orbits and the flight are the scene's: here stay the list and the cards.
  aboard(d, data) {
    this.scene = d.view; this.world = d.world; this.data = data; this.spots = d.spots; this.list = data.craft; this.extra = []; this.tags = new Map(); this.box = d.sky.closest(".explore") || d.sky.parentNode;
    const f = this.world, R = (f.radiusKm || 1) * 1000; this.gm = 0; for (const c of this.list) this.ready(c, R);
    this.panel = document.createElement("aside"); this.panel.className = "craft-panel"; this.panel.hidden = true; this.panel.onclick = e => this.click(e); this.box.append(this.panel);
    this.button = document.createElement("button"); this.button.type = "button"; this.button.className = "craft-button"; this.button.onclick = () => this.panel.hidden ? this.browse() : this.close(); this.words();
  }
  ready(c, R) { c.pose = c.model && c.at && c.at.tilt ? c.model + "@" + c.at.tilt : c.model; c.group = c.kind === "orbiter" ? "orbit" : c.kind === "flyby" || this.data.body === "sun" && !c.at ? "pass" : c.at && c.at.altitudeKm ? "air" : "ground"; c.conic = c.group === "orbit" || c.group === "pass" ? conic(c, R, this.data.pole, this.gm, this.data.body === "sun" && Date.now() / 864e5 + 2440587.5) : null; c.dir = c.at ? dirOf(c.at.lat, c.at.lon) : null; c.tall = c.sizeM || 3; return c; }
  find(id) { return this.list.concat(this.extra).find(c => c.id === id || c.live === id); }
  // A craft at work flies where the layer of the orbits (solar.js) has it now. `row` is its line there, `track` turns
  // that into the same kind of orbit the others have, in the axes of the turning map; the time is the layer's.
  row(c) { const o = this.over; return c.live && o && o.host && o.host.id === this.data.body && o.rows.find(r => r.kind === "craft" && r.id === c.live) || null; }
  track(c) {
    const r = this.row(c), o = this.over; if (!r) return null; if (c.stamp === o.t && c.conic) return r; c.stamp = o.t; const S = o.spin(), own = p => [0, 1, 2].map(i => S[i] * p[0] + S[i + 3] * p[1] + S[i + 6] * p[2]), p = o.at(r);
    c.conic = { rp: Math.abs(r.a) * Math.abs(1 - r.e) * this.v.R, e: r.e, P: own(r.P), Q: own(r.Q), f: Math.atan2(dot(p, r.Q), dot(p, r.P)), real: !r.old }; return r;
  }
  // Before the camera of a frame: it stays with the craft that moves on.
  follow() {
    const q = this.flight, c = q ? q.c : this.held; if (!c || !this.track(c)) return; const to = unit(this.place(c)), w = this.v.cam;
    if (q) { q.to = to; q.th = Math.acos(clamp(dot(q.from, to), -1, 1)); q.axis = q.th > 1e-9 ? unit(cross(q.from, to)) : [0, 1, 0]; w.dir = q.far >= 1 ? to : unit(turned(q.from, q.axis, q.th * (q.far || 0))); } else w.dir = to;
    clearTimeout(this.again); this.again = setTimeout(() => { if (!this.gone) this.wake(); }, this.over.rate === 1 ? 160 : 30);
  }
  wake() { if (this.scene) return; this.v.still = false; this.v.wake(); }
  dispose() { this.gone = true; if (this.scene) { this.panel.remove(); this.button.remove(); this.box.classList.remove("crafts"); return; } const v = this.v; removeEventListener("genesis:satellites", this.turned); clearTimeout(this.again); if (this.over) this.over.close = null; for (const k in this.saved) { if (this.saved[k]) v[k] = this.saved[k]; else delete v[k]; } if (v.guest === this) v.guest = null; if (!this.orbit) delete v.min; if (this.module && this.module.dispose) this.module.dispose(this.ctx); this.paint.dispose(); if (this.sheet) this.sheet.dispose(); this.layer.remove(); this.panel.remove(); this.button.remove(); this.box.classList.remove("crafts"); }
  words() { this.button.textContent = T("Аппараты") + " · " + T.num(this.list.length); this.button.setAttribute("aria-pressed", !this.panel.hidden); let d = this.spots && this.spots.querySelector("div"); if (this.spots && !d) { d = document.createElement("div"); this.spots.append(d); } if (d) { d.prepend(this.button); this.spots.hidden = false; } for (const [c, b] of this.tags) { b.textContent = nameOf(c); b.wide = 0; } if (!this.panel.hidden) this.shown ? this.card(this.shown) : this.catalog(); this.wake(); }
  // Height of the map until the ground itself has answered.
  rough(dir) { const v = this.v; if (!this.orbit) return (v.ground(dir) - 1) * v.R; if (!v.z) return 0; const w = v.g.width, h = w / 2, x = Math.floor((Math.atan2(-dir[2], dir[0]) / TAU + .5) * w) % w, y = clamp(Math.floor((.5 - Math.asin(clamp(dir[1], -1, 1)) / Math.PI) * h), 0, h - 1), z = v.z[y * w + x]; return v.wet ? Math.max(z, 0) : z; }
  // The ground under the feet: four points round the craft and one below it, asked once.
  foot(key, dir, reach) {
    let f = this.feet.get(key); if (f) return f.ready ? f : null; const v = this.v, N = this.north(dir), E = cross(N, dir), r = clamp(reach * .3, .1, 4); if (!this.orbit) { const h = this.rough(dir), e = .01, at = (a, b) => v.ground(unit(add(add(dir, N, a * e), E, b * e))) * v.R; const up = unit(add(add(dir, N, -(at(1, 0) - at(-1, 0)) / (2 * e * v.R)), E, -(at(0, 1) - at(0, -1)) / (2 * e * v.R))); this.feet.set(key, f = { ready: true, h, up }); return f; }
    f = { ready: false, v: [] }; this.feet.set(key, f); const pts = [[0, 0], [r, 0], [-r, 0], [0, r], [0, -r]], g = v.g, done = () => { const [, n, s, e, w] = f.v, m = (n + s + e + w) / 4; f.h = Math.min(m, f.v[0] + .04 * r); f.up = unit(add(add(dir, N, clamp((s - n) / (2 * r), -.45, .45)), E, clamp((w - e) / (2 * r), -.45, .45))); f.ready = true; this.wake(); };
    // Asked in the middle of a frame, from the shadow pass too: a probe draws into a target of its own, so the one in hand is put back.
    const gl = v.gl, target = gl.getParameter(gl.FRAMEBUFFER_BINDING), box = gl.getParameter(gl.VIEWPORT), deep = gl.isEnabled(gl.DEPTH_TEST), cur = v.cur;
    let left = 5; pts.forEach(([a, b], i) => { const d = unit(add(add(dir, N, a / v.R), E, b / v.R)); if (v.instant || v.o.manual) { f.v[i] = v.height(d, FINE); if (!--left) done(); } else { v.probe(d, FINE); v.later(h => { if (this.gone || v.g !== g) return; f.v[i] = v.wet ? Math.max(h[0] + h[1], 0) : h[0] + h[1]; if (!--left) done(); }); } }); gl.bindFramebuffer(gl.FRAMEBUFFER, target); gl.viewport(...box); if (deep) gl.enable(gl.DEPTH_TEST); if (cur && cur.p) gl.useProgram((v.cur = cur).p); return f.ready ? f : null;
  }
  north(d) { const e = Math.abs(d[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], d)); return cross(d, e); }
  frameOf(dir, up, heading) { const n = this.north(dir), e = cross(n, dir), a = (heading || 0) * RAD, f0 = add(mul(n, Math.cos(a)), e, Math.sin(a)), y = up || dir, z = unit(add(f0, y, -dot(f0, y))), x = cross(y, z); return [...x, ...y, ...z]; }
  height(c) { return c.at && c.at.altitudeKm ? c.at.altitudeKm * 1000 : 0; }
  place(c) { // metres from the centre
    this.track(c); if (c.conic) return on(c.conic, c.conic.f); const h = this.height(c), f = this.feet.get(c.id); return mul(c.dir, this.v.R + (h || (f && f.ready ? f.h : this.rough(c.dir)))); }
  pose(c) { // the model's place and axes in this frame, or null while the ground has not answered
    const m = c.model && this.paint.model(c.pose); if (!m) return null; const p = this.place(c); if (c.conic) { const o = c.conic, r = mul(unit(p), this.data.body === "sun" ? -1 : 1), t = o.e === Infinity ? o.Q : unit(add(mul(o.P, -Math.sin(o.f)), o.Q, Math.cos(o.f) + o.e)), y = unit(add(r, t, -dot(r, t))); if (this.data.body === "sun" && m.broad) return { model: m, at: p, M: [...cross(t, y), ...t, ...y] }; return { model: m, at: p, M: [...cross(y, t), ...y, ...t] }; }
    if (this.height(c)) return { model: m, at: p, M: this.frameOf(c.dir, null, c.at.heading) }; const f = this.foot(c.id, c.dir, m.size); if (!f) return null; return { model: m, at: mul(c.dir, this.v.R + f.h), M: this.frameOf(c.dir, f.up, c.at.heading), stands: true, dust: this.airless() ? .25 : .5 }; }
  airless() { const f = this.facade.body && this.facade.body.facts; return !f || !(f.pressurePa > 100); }
  reach(c) { const m = c.model && this.paint.models.get(c.pose); return c.viewM || (m ? Math.min(m.size, c.tall) : c.tall); }   // thin booms and tethers may be longer than the craft itself
  // The camera looks at the craft, not at the ground under it; further off it lets go little by little.
  lift(view, ground) { return this.lifted = this.raise(view, ground); }
  raise(view, ground) {
    if (view.orbit) { if (this.held && !this.flight) this.held = null; return ground; } const c = this.held; if (!c) return ground; const s = this.reach(c), d = view.cam.dist * this.unit, H = len(this.place(c)) - view.R, high = c.conic || this.height(c), target = high ? H + (c.model && this.paint.models.get(c.pose) ? this.middle(c) : 0) : null;
    if (high && this.flight) return view.R * (Math.exp(mix(Math.log(1 + this.flight.lift / view.R), Math.log(1 + target / view.R), smooth(0, .8, this.flight.s || 0))) - 1);
    if (high) { const k = 1 - smooth(Math.log(Math.max(H * .4, s * 20)), Math.log(Math.max(H * 6, s * 400)), Math.log(d)); return mix(ground, target, k); }
    const f = this.feet.get(c.id), g = f && f.ready ? f.h : ground, k = 1 - smooth(Math.log(s * 15), Math.log(s * 120), Math.log(d)); return mix(ground, g + this.middle(c), k);
  }
  free() { const c = this.held; if (c && !this.flight && this.v.cam.dist * this.unit > Math.max(this.reach(c) * 420, c.conic || this.height(c) ? 6.2 * (len(this.place(c)) - this.v.R) : 0)) this.held = null; }   // far enough away the hands move the planet again
  // The craft stands in the middle of what the arcs and the card leave free; `above`: over the sheet of a phone.
  aim(view) { this.follow(); const dial = innerWidth > 1100 && this.box.querySelector(".dial"), to = !view.orbit && !this.panel.hidden && !(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches ? ((dial ? dial.offsetWidth : 0) - this.panel.offsetWidth) / Math.max(1, this.sky.clientWidth) : 0, low = !view.orbit && !this.panel.hidden && (window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches && this.panel.offsetHeight ? Math.max(0, this.sky.getBoundingClientRect().bottom - this.panel.getBoundingClientRect().top) / Math.max(1, this.sky.clientHeight) : 0; this.above = calm.matches || view.instant || Math.abs(low - (this.above || 0)) < .002 ? low : mix(this.above || 0, low, .1); this.side = calm.matches || view.instant ? to : mix(this.side || 0, to, .1); if (Math.abs(this.side - to) > .002 || this.above !== low) view.fading = view.busy = true; else { this.side = to; if (!this.orbit) view.busy = this.moving; } return this.side; }
  middle(c) { const m = this.paint.models.get(c.pose); return m ? (m.lo[1] + m.hi[1]) / 2 : 0; }
  // The last turns of a trackpad or a drag do not stop the way to a chosen craft half way: a drag turns the view the flight ends with, a clear pull back ends the flight.
  steer(dx, dy) { const q = this.flight; if (!q || !q.by) return false; q.head1 += dx * .006; q.tilt1 = clamp(q.tilt1 - dy * .006, .02, q.c.at && !q.c.at.altitudeKm ? 1.53 : 2.9); return true; }
  rush(f) { const q = this.flight; if (!q || !q.by) return false; q.back = Math.max(0, (q.back || 0) + Math.log(f)); return q.back < 1.2; }
  halt() { this.goal = null; if (this.flight && this.flight.by) { this.flight = null; this.moving = false; } }

  /* ----- a flight: speed goes with the height, so far ways are flown high and fast ----- */
  fly(id) {
    if (this.scene) {      // at a link the card comes before the scene knows its craft: asked again until it does, while the card is open
      const c = this.find(id), me = this.asked = (this.asked || 0) + 1; if (!c) return false; if (this.scene.craft(c.id)) return true;
      let left = 60; const again = () => setTimeout(() => { if (me === this.asked && this === fleet && this.shown === c && !this.scene.craft(c.id) && --left) again(); }, 500); again(); return false;
    }
    const c = this.find(id), v = this.v; if (!c) return; const live = this.track(c), star = this.data.body === "sun"; if (abroad(c)) { window.GENESIS_EXPLORE.go(c.live); return; } if (!(c.dir || c.conic)) return; if (c.model) { this.paint.again(c.pose); this.paint.model(c.pose); } const site = this.data.body === "moon" && c.group === "ground"; if (site) dispatchEvent(new CustomEvent("genesis:craft", { detail: { open: true, world: this.world, at: { lat: c.at.lat, lon: c.at.lon, distance: this.reach(c) * 2.7 } } })); else this.tell(true); if (v.orbit) v.leave(); this.halt(); this.held = c; const s = this.reach(c); this.goal = { c, s }; const to = c.conic ? unit(this.place(c)) : c.dir, d0 = v.cam.dist * this.unit, d1 = s * 2.7, from = v.cam.dir, th = Math.acos(clamp(dot(from, to), -1, 1)), rise = this.lifted || 0, top = Math.max(Math.min(th * v.R * 1.3, v.R * 1.8), c.conic ? len(add(this.place(c), mul(from, -v.R - rise))) * .5 : 0), hump = Math.max(0, Math.log(top + 1) - Math.max(Math.log(d0), Math.log(d1))), L = u => mix(Math.log(d0), Math.log(d1), u) + hump * 4 * u * (1 - u);
    const way = [0]; for (let i = 1; i <= 128; i++) way[i] = way[i - 1] + Math.exp(L((i - .5) / 128)); const axis = th > 1e-9 ? unit(cross(from, to)) : [0, 1, 0]; const sun0 = star ? mul(to, -1) : this.sun(), high = c.conic || this.height(c), want = !live && !star && dot(sun0, to) < (this.v.g && this.v.g.overcast && !high ? .45 : .3) && !(v.g && v.g.locked), side = unit(cross([0, 1, 0], to)), sun1 = want ? unit(add(add(mul(to, .62), side, .66), this.north(to), .22)) : sun0; c.moved = want; if (want) this.facade.sunny = false;   // else solar.js puts the Sun back where it is now
    const w = v.cam, N = this.north(to), E = cross(N, to), h2 = high || !(v.g && v.g.overcast) ? Math.atan2(-dot(sun1, E), -dot(sun1, N)) + .75 : 35 * RAD, h1 = w.head + (((h2 - w.head + Math.PI) % TAU + TAU) % TAU - Math.PI);   // the sun behind the shoulder
    const ball = high ? Math.asin(v.R / Math.max(len(this.place(c)), v.R)) : 0; this.flight = { c, t: 0, T: calm.matches ? 0 : 2.4 + .3 * (Math.abs(Math.log(d0 / d1)) + 2 * hump), L, way, from, axis, th, to, tilt: w.tilt, lift: rise, tilt1: star ? 2.45 : high ? clamp(ball > .35 ? ball - .05 : ball + .14, .1, 1.22) : 1.27, head: w.head, head1: h1, sun0, sun1, by: true }; this.moving = true; this.last = performance.now(); this.wake();
  }
  sun() { return this.v.sunDir || this.v.sun; }
  shine(s) { if (this.v.sunDir) this.v.sunDir = s; else this.v.sun = s; }
  step() {
    const q = this.flight, v = this.v, a = this.goal;
    if (a && !q && a.c === this.held) { const r = this.reach(a.c) / a.s, f = calm.matches || Math.abs(Math.log(r)) < .01 ? r : Math.pow(r, .12); if (r !== 1) { v.cam.dist *= f; a.s *= f; v.still = false; this.wake(); } }   // the model has come after the camera: its true size now sets the distance
    if (!q) return; const now = performance.now(), dt = clamp((now - this.last) / 1000, 0, .2); this.last = now; q.t = q.T ? Math.min(1, q.t + dt / q.T * (v.pending > 8 ? .45 : 1)) : 1; const s = q.t * q.t * (3 - 2 * q.t), i = s * 128, k = Math.min(127, Math.floor(i)), far = q.far = mix(q.way[k], q.way[k + 1], i - k) / q.way[128], c = v.cam; q.s = s;
    c.dir = unit(turned(q.from, q.axis, q.th * far)); if (q.t >= 1) c.dir = q.to; c.dist = Math.exp(q.L(s) + (a ? s * Math.log(this.reach(q.c) / a.s) : 0)) / this.unit; const e = smooth(.45, 1, s); c.tilt = mix(q.tilt * (1 - smooth(0, .3, s)), q.tilt1, e); c.head = mix(q.head, q.head1, smooth(.15, .9, s)); if (q.sun0 !== q.sun1) this.shine(unit(add(mul(q.sun0, 1 - far), q.sun1, far + 1e-6)));
    if (q.t >= 1) { this.flight = null; this.moving = false; if (a) a.s = this.reach(q.c); } if (!this.orbit) this.v.busy = this.moving; this.wake();
  }

  /* ----- a frame of the planet ----- */
  gather() { // what is near enough to be more than a point
    const v = this.v, eye = mul(v.eye, this.unit), px = (this.sheet ? this.sheet.canvas.clientHeight || 800 : v.h) / 2 / v.axes.th, out = []; const put = (q, key) => { const rel = add(q.at, eye, -1), d = len(rel); if (q.model.size / d * px > 1.2 && dot(rel, v.axes.z) < q.model.radius) out.push({ ...q, rel, key }); };
    for (const c of this.list.concat(this.extra)) { if (c.group === "pass" && c !== this.shown) continue; if (c.model && (c.dir || c.conic)) { const d = len(add(this.place(c), eye, -1)); if (c.tall / d * px > .6 || c === this.held && d < 3e5) { const q = this.pose(c); if (q) put(q, c.id); } }
      for (const p of c.parts || []) { const dir = p.dir = p.dir || dirOf(p.lat, p.lon), at = mul(dir, v.R + this.rough(dir)); if (len(add(at, eye, -1)) > 6e3) continue; const m = this.paint.model(p.model), key = c.id + "/" + p.name; if (!m) continue; const f = this.foot(key, dir, m.size); if (f) { p.seen = mul(dir, v.R + f.h); put({ model: m, at: p.seen, M: this.frameOf(dir, f.up, p.heading), stands: true, dust: .4 }, key); } } }
    return out;
  }
  shadow(view, m, i) { if (!i) this.near = this.gather(); this.paint.shadow(this.near, m); if (this.module && this.module.shadow) this.module.shadow(this.ctx, m, i); }
  draw() { this.step(); if (!this.v.shadowOn) this.near = this.gather(); if (this.module && this.module.draw) this.module.draw(this.ctx); this.paint.draw(this.near || []); this.marks(); }
  frame() { this.step(); const v = this.v; this.near = this.gather(); this.paint.paint(this.near, { eye: mul(v.eye, v.R), axes: v.axes, sun: this.data.body === "sun" ? unit(mul(v.eye, -1)) : v.sun, R: this.data.body === "sun" ? 1e15 : v.R,   // so large that the Sun never shades its own craft
      soil: [.16, .15, .14], fill: this.data.body === "sun" ? .06 : 0 }); this.marks(); }

  /* ----- marks above the picture ----- */
  see(p) { // metres from the centre -> css pixels, or null behind the body or the eye
    const v = this.v, a = v.axes, eye = this.eyeM, r = add(p, eye, -1), w = -dot(r, a.z); if (w <= 0) return null; const x = dot(r, a.x) / (w * a.th * a.asp) + a.ox, y = dot(r, a.y) / (w * a.th) + a.oy; return { x: (x * .5 + .5) * this.W, y: (.5 - y * .5) * this.H, d: len(r) }; }
  // Behind the body, below the horizon, or in thick clouds. The ball that hides is as low as the lower end of the line, so two places on the ground lose each other at the horizon.
  behind(p) { const v = this.v, k = v.flat || 1, low = q => k === 1 ? q : [q[0], q[1] / k, q[2]], e = low(this.eyeM), g = low(p), d = add(g, e, -1), l = len(d), u = mul(d, 1 / l), h = len(e), t = len(g);
    if (v.mode === "dive" && h < v.R ? l > 3e4 : v.g && v.g.overcast && h - v.R < 4.5e4 && l > 6e4) return true;
    const G = h - v.altitude, R = Math.min(h, t, Math.abs(G - v.R) < v.R * .02 ? G : v.R) - Math.min(100, v.R * .003), b = dot(e, u), q = b * b - (h * h - R * R), at = -b - Math.sqrt(Math.max(q, 0)); return q > 0 && at > 0 && at < l; }
  line(g, pts, style, wide, dash) { g.strokeStyle = style; g.lineWidth = wide; g.setLineDash(dash || []); g.beginPath(); let up = true, last = null; for (const p of pts) { const s = p && !this.behind(p) ? this.see(p) : null; if (!s || Math.abs(s.x) > 2e4 || Math.abs(s.y) > 2e4) { up = true; continue; } if (up) g.moveTo(s.x, s.y); else g.lineTo(s.x, s.y); up = false; } g.stroke(); g.setLineDash([]); }
  marks() {
    const v = this.v, c = this.ink, W = this.W = c.clientWidth, H = this.H = c.clientHeight, dpr = Math.min(2, devicePixelRatio || 1), g = c.getContext("2d"); if (!W || !v.axes) return; if (c.width !== Math.round(W * dpr) || c.height !== Math.round(H * dpr)) { c.width = Math.round(W * dpr); c.height = Math.round(H * dpr); } g.setTransform(dpr, 0, 0, dpr, 0, 0); g.clearRect(0, 0, W, H); this.eyeM = mul(v.eye, this.unit);
    const pick = this.shown || this.hot, R = v.R, near = v.cam.dist * this.unit < R * .02; const close = this.held && this.row(this.held); if (this.over) this.over.close = close && this.reach(this.held) / Math.max(1, v.cam.dist * this.unit) * H / v.axes.th > 8 ? close.id : null;   // its point gives way to the model
    for (const q of this.shown && this.hot && this.hot !== this.shown ? [this.shown, this.hot] : [pick]) if (q && !this.row(q)) this.trace(g, q);
    const kept = [], out = [], px = H / 2 / v.axes.th; for (const [q, b] of this.tags) { const main = q === this.shown || q === this.hot; let s = null; if (this.row(q)) { b.hidden = true; continue; } if (main || q.group !== "pass" && (q.group !== "orbit" || manmade())) { const p = this.place(q); if (!this.behind(p)) s = this.see(p); if (s) s.size = this.reach(q) / s.d * px; } if (s && (s.x < -20 || s.y < -20 || s.x > W + 20 || s.y > H + 20)) s = null; if (s && near && !main && s.d > 4e5) s = null; out.push([q, b, s, main]); }
    out.sort((a, b) => b[3] - a[3] || (a[0].group > b[0].group ? 1 : a[0].group < b[0].group ? -1 : 0)); if (!(this.count = (this.count || 0) + 1 & 15) || !this.gap) { const l = this.box.querySelector(".lift"), r = this.sky.getBoundingClientRect(); this.gap = l && !l.hidden && l.offsetWidth ? l.getBoundingClientRect().left - r.left - 6 : W; const f = this.box.querySelector("label.crafts span"); this.from = f && f.offsetWidth && !(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches && !this.box.matches(".near,.crafts") ? f.getBoundingClientRect().right - r.left + 6 : 0; this.taken = [...this.box.querySelectorAll(".bar>*,.here")].filter(e => e.offsetWidth).map(e => { const q = e.getBoundingClientRect(); return [q.left - r.left, q.top - r.top, q.right - r.left, q.bottom - r.top]; }); } kept.push(...this.taken); const gap = Math.min(W, this.gap);
    for (const [q, b, s, main] of out) { let ok = !!s; if (s) { if (s.size < 26) { const live = q.state === "active", air = q.group !== "ground"; g.beginPath(); g.arc(s.x, s.y, main ? 5.5 : 3.6, 0, TAU); if (air) { g.lineWidth = 1.8; g.strokeStyle = main ? "#fff" : "#cfe0ff"; g.stroke(); } else { g.fillStyle = live ? "#7dffb0" : main ? "#fff" : "#ffe2a8"; g.fill(); g.lineWidth = 1; g.strokeStyle = "#000a"; g.stroke(); } }
        if (!b.wide) { b.hidden = false; b.style.visibility = "hidden"; b.wide = b.offsetWidth; b.style.visibility = ""; } const w = b.wide, lift = s.size > 26 ? s.size * .55 + 16 : 0, left = s.x + w + 14 > gap, x = lift ? s.x - w / 2 : left ? s.x - w - 9 : s.x + 9, y = lift ? s.y - lift - 14 : s.y - 14; if (s.size > 60 && main) ok = false; const box = [x, y + 3, x + w, y + 25]; if (ok && !main) for (const k of kept) if (box[0] < k[2] && box[2] > k[0] && box[1] < k[3] && box[3] > k[1]) { ok = false; break; } if (x < this.from || x + w > gap) ok = false; if (ok) { kept.push(box); b.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`; b.classList.toggle("on", main); } } if (b.hidden === ok) b.hidden = !ok; }
    g.font = "500 13px Geologica,sans-serif"; g.textAlign = "center"; g.fillStyle = "#fff"; g.shadowColor = "#000"; g.shadowBlur = 6; for (const q of this.list) for (const p of q.parts || []) if (p.seen) { const s = this.see(p.seen); if (s && s.d < 600 && s.d > 3) g.fillText(T(p.name), s.x, s.y - clamp(px * 1.6 / s.d, 12, 90)); } g.shadowBlur = 0;
  }
  trace(g, c) { // the orbit, the way past or the circle the craft is in
    const R = this.v.R; if (c.conic) { const o = c.conic, top = o.e === Infinity ? Math.atan(Math.max(R * 14, o.rp * 4) / o.rp) : o.e < 1 ? Math.PI : Math.min(Math.acos(-1 / o.e) * .97, Math.acos(clamp((o.rp * (1 + o.e) / (R * 14) - 1) / o.e, -1, 1))), n = 240; this.line(g, Array.from({ length: n + 1 }, (_, i) => on(o, o.e === Infinity ? Math.atan(Math.tan(top) * (i / n * 2 - 1)) : mix(-top, top, i / n))), "#cfe0ffb0", 1.6, o.real ? null : [7, 6]); return; }
    if (!c.dir) return; const h = this.height(c), dist = len(add(this.place(c), this.eyeM, -1)), e = (c.at.errorKm || 0) * 1000, N = this.north(c.dir), E = cross(N, c.dir); if (c.drift) { let a = c.at.lon, b = c.drift.lon; if (b > a) b -= 360; this.line(g, Array.from({ length: 121 }, (_, i) => mul(dirOf(mix(c.at.lat, c.drift.lat, i / 120), mix(a, b, i / 120)), R + h)), "#ffe2a8d0", 2, [2, 5]); }
    if (e > 0 && e * 40 > dist && dist > e * .12) { const a = e / R; this.line(g, Array.from({ length: 97 }, (_, i) => mul(add(mul(c.dir, Math.cos(a)), add(mul(N, Math.cos(i / 96 * TAU)), E, Math.sin(i / 96 * TAU)), Math.sin(a)), R + h + this.rough(c.dir) * !h)), "#ffe2a8c0", 1.4, [5, 5]); }
  }

  /* ----- the panel: all craft as pictures, then one card ----- */
  show(html, keep) { window.GenesisSheet.put(this.panel, html, keep); this.box.classList.add("crafts"); this.button.setAttribute("aria-pressed", true); this.wake(); }
  // The Moon shows another page over this view (site/explore.js): it steps aside for a craft and comes back after.
  tell(open) { if (this.near_ !== open) { this.near_ = open; dispatchEvent(new CustomEvent("genesis:craft", { detail: { open, world: this.world } })); } }
  close() { this.tell(false); this.says(null); this.shown = null; this.panel.hidden = true; this.box.classList.remove("crafts"); this.button.setAttribute("aria-pressed", false); this.wake(); }
  browse() { this.shown = null; this.says(null, true); this.catalog(); }
  says(id, list) { dispatchEvent(new CustomEvent("genesis:card", { detail: { id, list: !!list } })); }      // which craft is chosen now: site/explore.js turns the arcs to it
  catalog() {
    const has = GROUPS.filter(([k]) => this.list.some(c => c.group === k)); if (!has.some(([k]) => k === this.tab)) this.tab = has[0][0]; const rows = this.list.filter(c => c.group === this.tab).sort((a, b) => a.arrival < b.arrival ? -1 : 1);
    this.show(`${window.GenesisSheet.head({ title: T("Аппараты") })}<nav>${has.map(([k, t]) => `<button type="button" data-tab="${k}" aria-pressed="${k === this.tab}">${esc(T(t))}</button>`).join("")}</nav><div class="craft-grid">${rows.map(c => `<button type="button" data-id="${c.id}">${this.picture(c)}<b>${esc(nameOf(c))}</b><small>${esc((c.arrival || c.launch).slice(0, 4))} · ${esc(c.country.split(/, | и /).map(x => T(x)).join(", "))}</small></button>`).join("")}</div>`);
  }
  picture(c) { return look(c) ? `<img src="${HERE}models/${look(c)}.webp${V}" alt="" loading="lazy" onerror="this.style.visibility='hidden'">` : `<i></i>`; }
  open(id, go) { const c = this.find(id); if (c) this.track(c); if (!c) return false; this.tab = c.group; this.card(c); if (go) this.fly(id); return true; }
  card(c) {
    const same = this.shown === c; this.shown = c; if (!same) this.says(c.id); const at = c.at, notes = []; if (c.model && this.paint && this.paint.tries.get(c.pose) > 2) notes.push(T("Модель не загрузилась. Проверьте связь и нажмите «Подлететь» ещё раз."));
    const place = at ? angle(at.lat, "{x}° с. ш.", "{x}° ю. ш.") + ", " + angle(at.lon > 180 ? at.lon - 360 : at.lon, "{x}° в. д.", "{x}° з. д.") : "";
    if (at && at.errorKm > 0) notes.push(T(this.height(c) || !c.model ? "Место известно с ошибкой до {r}." : "Место известно с ошибкой до {r}: аппарат может стоять где угодно в этом круге, модель поставлена в его центр.", { r: metres(at.errorKm * 1000) })); if (c.conic && !c.conic.real) notes.push(T(c.group === "orbit" || c.path ? "Высота и наклон орбиты настоящие, поворот орбиты и точка на ней условные." : "Расстояние настоящее, направление пролёта условное.")); if (c.path && c.conic && c.conic.real && c.state !== "active" && this.data.body === "sun") notes.push(T("Место посчитано по последней известной орбите.")); if (c.model && !/wreck|impact/.test(c.model) && (c.state === "wreck" || c.state === "gone" || c.group === "ground" && c.state === "unknown")) notes.push(T("Модель показывает аппарат целым, каким он был до посадки.")); if (c.modelNote) notes.push(T(c.modelNote)); if (c.moved) notes.push(T("Солнце передвинуто, чтобы место было видно."));
    const S = window.GenesisSheet, rows = this.list.filter(x => x.group === c.group).sort((a, b) => a.arrival < b.arrival ? -1 : 1), i = rows.indexOf(c), side = (d, t) => { const n = rows[i + d]; return i >= 0 && n ? { id: n.id, word: T(t), name: nameOf(n), img: n.model && `${HERE}models/${n.model}.webp${V}` } : null; };
    const go = c.dir || c.conic || abroad(c), [first, rest] = S.split(T(c.found)), height = this.height(c) ? metres(this.height(c)) : c.orbit ? T("от {a} до {b}", { a: metres(c.orbit.periKm * 1000), b: metres(c.orbit.apoKm * 1000) }) : c.pass ? metres(c.pass.km * 1000) : "";
    this.show(S.head({ title: nameOf(c), state: c.state, sub: T(c.state === "stands" && c.group === "orbit" ? "Лежит на поверхности" : STATE[c.state]), back: T("Все аппараты") }) + (look(c) ? `<img class="craft-look" src="${HERE}models/${look(c)}.webp${V}" alt="">` : "") + S.acts(go ? [{ do: "fly", icon: "fly", main: true, name: T("Подлететь") }] : []) + `<p class="sheet-lead">${esc(first)}</p>`
      + S.tiles([{ name: "Запуск", value: when(c.launch) }, { name: c.group === "pass" ? "Пролёт" : c.group === "ground" && c.state === "wreck" ? "Падение" : c.group === "orbit" ? "На орбите с" : "Прибытие", value: when(c.arrival) }, { name: "Проработал", value: c.worked && T(c.worked) }, { name: "Размер", value: c.sizeM && metres(c.sizeM) }, { name: "Высота", value: height }])
      + S.more({ text: [rest, T(c.fate)], rows: [["Аппарат", c.country.split(/, | и /).map(x => T(x)).join(", ") + " · " + T(KIND[c.kind])], ["Последняя связь", c.end ? when(c.end) : c.state === "active" ? T("на связи") : ""], ["Место", place]], notes, sources: c.sources }) + S.sides(side(-1, "Раньше"), side(1, "Позже")), same);
  }
  click(e) { const b = e.target.closest("button"); if (!b) return; const d = b.dataset; if (d.id) this.open(d.id, true); else if (d.tab) { this.tab = d.tab; this.catalog(); } else if (d.do === "close") this.close(); else if (d.do === "list") this.browse(); else if (d.do === "fly") this.fly(this.shown.id); }
}

/* ---------- the world on the screen ---------------------------------------------------------------------- */
let fleet = null, turn = 0, waiting = null; const modules = window.GenesisCraftModules = window.GenesisCraftModules || {};
const script = src => new Promise((ok, no) => { const s = document.createElement("script"); s.src = src; s.onload = ok; s.onerror = () => no(new Error(src)); document.head.append(s); });
async function show(d) {
  hide(); const me = ++turn, id = d.world.id, index = await get("index.json").catch(() => ({})); if (!window.GenesisSheet) await script(HERE + "sheet.js" + V); if (me !== turn || !index[id]) return null; const data = await get(id + ".json"); if (!d.view.engine && !(window.GenesisOrbit && window.GenesisOrbit.GLSL)) await script(HERE + "../atlas/orbit.js" + V); if (!d.view.engine && data.module && !modules[id]) await script(HERE + data.module + V); if (me !== turn) return null;
  const f = fleet = new Fleet(d, data); if (!d.view.engine && data.module && modules[id]) { const ctx = f.ctx = { view: f.v, gl: f.v.gl, body: id, craft: data.craft, base: HERE, fleet: f, model: n => f.paint.model(n), ground: i => { const c = data.craft.find(x => x.id === i), q = c && f.feet.get(i); return q && q.ready ? q.h : c && c.dir ? (f.foot(i, c.dir, f.reach(c)) || {}).h ?? null : null; }, drawModel: (n, lat, lon, heading) => { const m = f.paint.model(n), dir = dirOf(lat, lon), q = m && f.foot(n + lat + "," + lon, dir, m.size); if (q) f.paint.draw([{ model: m, rel: add(mul(dir, f.v.R + q.h), f.v.eye, -1), M: f.frameOf(dir, q.up, heading), stands: true, dust: .4 }]); } }; await modules[id].load(ctx); if (me === turn) f.module = modules[id]; }
  if (waiting && f.open(waiting, true)) waiting = null; f.wake(); return f;
}
function hide() { turn++; if (fleet) fleet.dispose(); fleet = null; }
addEventListener("genesis:land", e => show(e.detail).catch(x => console.warn("craft.js:", x.message))); addEventListener("genesis:leave", hide);
addEventListener("keydown", e => { if (e.key === "Escape" && fleet && !fleet.panel.hidden) fleet.close(); }); T.onchange(() => fleet && fleet.words(), 2);
{ const l = document.createElement("link"); l.rel = "stylesheet"; l.href = HERE + "craft.css" + V; document.head.append(l); }
// Which body holds the card of a craft; known as soon as the index has come.
let index_ = {}; get("index.json").then(d => { index_ = d; }).catch(() => {}); const homeOf = id => Object.keys(index_).find(b => index_[b].includes(id));
// card(id) works at once for a craft of the body in sight, and for any craft that flies past here now: its card is
// borrowed from the body it belongs to. Otherwise it waits for that body.
async function card(id) {
  const f = fleet, home = homeOf(id); if (f && f.open(id, true)) return; if (f && home && f.row({ live: id })) { const d = await get(home + ".json").catch(() => null), c = d && d.craft.find(x => x.id === id); if (f !== fleet) return; if (c && !f.find(id)) f.extra.push(f.ready({ ...c, live: id }, f.v.R)); if (f.open(id, true)) return; }
  waiting = id; if (home && window.GENESIS_EXPLORE && window.GENESIS_EXPLORE.at !== home) window.GENESIS_EXPLORE.go(home);
}
window.GenesisCraft = { modules, parse, show, hide, card, has: id => !!(fleet && fleet.find(id) || homeOf(id)), fly: id => fleet && fleet.fly(id), get fleet() { return fleet; } };
})();
