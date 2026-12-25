/* GENESIS macro materials: sand, soil, rock, snow, plants on the ground and bark, from a metre down to a tenth of a
 * millimetre. The grains, fibres, pores, cells and crystals are the MACRO materials of the AIVERSE engine: the same
 * profiles (macro/library.json) and the same shader (macro/engine.js, written by tools/macro/Export.cpp). The shapes
 * larger than a millimetre are pictures of modelled geometry (tools/blender/ground.py and cover.py).
 *
 *   const lib = await GenesisMacro.load();           // {materials, packed}
 *   GenesisMacro.pick(globe, lib)                    // names of materials for a planet: {loose, plain, bare, hand, snow, forest, meadow, bark}
 *   GenesisMacro.GLSL(3)                             // shader with macroSkin() for three materials at once, GLSL ES 3.00, highp
 *   GenesisMacro.uniforms(lib, ["sand", "soil", "basalt"])   // values for the uniforms of that shader
 *   GenesisMacro.palette(lib.materials.moss, globe)  // three linear colours, tied to the colours of the planet
 *
 * macroSkin works in the chart of the surface: x and y along it in metres, z out of it. p is a place within a block of
 * GenesisMacroEngine.block metres and `block` its number, so nothing swims and no digits are lost far from the origin.
 */
(function (root) {
"use strict";
const HERE = typeof document !== "undefined" && document.currentScript && document.currentScript.src.replace(/[^/]*$/, "") || "";
const LAYERS = 3;                                     // nodes of the Texture Graph a material may have
// `grit` of a material: steepness of its broken surface and the size in metres where it begins.

const SKIN = n => `
uniform vec4 uMcA[${n}],uMcB[${n}],uMcG[${n}],uMcS[${n}],uMcT[${n}],uMcL[${n * LAYERS * 3}]; uniform uvec4 uMcK[${n}];
// Broken surface between the picture and the grains: slopes of the same steepness at every size, on the engine's lattice noise. xy: slope, z: height, -1 to 1.
#ifndef MC_POPULATIONS
#define MC_POPULATIONS 3
#endif
int macroMost=3; float macroShade=1.;   // a card that is behind: fewer populations, no shadows of grains
uvec4 macroStir(uvec4 x){ x^=x>>16u; x*=0x7feb352du; x^=x>>15u; x*=0x846ca68bu; return x^(x>>16u); }
// Slopes at the corners, not heights: noise of heights is level along every line of its lattice, and light from the side drew them as the threads of a cloth.
// Every other size lies on a lattice turned by the angle of a triangle 3, 4, 5, which meets the blocks again (mcPileTurned of examples/world/Grains.h).
vec3 macroGrit(uint seed,ivec2 block,vec2 p,float first,float px){ vec3 sum=vec3(0); float size=first, much=1.; const mat2 T=mat2(.6,-.8,.8,.6);
  int most=first>0.?9:0;      // always 9, but no compiler knows: Direct3D's would write them all out
  for(int j=0;j<most;j++){ float fade=1.-smoothstep(.18,.5,px/size); if(fade<=0.) break; bool turned=(j&1)==1; float whole=turned?${root.GenesisMacroEngine.block}./5.:${root.GenesisMacroEngine.block}.,n=floor(whole/size+.5);
    vec2 q=(turned?T*p:p)*(n/whole), c=floor(q), f=q-c, w=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec2 at=ivec2(c)+(turned?ivec2(3*block.x+4*block.y,3*block.y-4*block.x):block)*int(n); uint h=seed+uint(j)*977u;
    // The four corners at once, the numbers of macroHash(h,at,0u).
    uvec4 k=uvec4(at.x,at.x+1,uvec2(at.y,at.y+1)^0xa942d51bu); k=macroStir(k); k=macroStir(h^k.xyxy^k.zzww^macroMix32(0u)); vec4 X=vec4(k>>16u)*(2./65535.)-1., Y=vec4(k&65535u)*(2./65535.)-1., v=X*(f.x-vec4(0,1,0,1))+Y*(f.y-vec4(0,0,1,1));
    vec4 e=vec4((1.-w.x)*(1.-w.y),w.x*(1.-w.y),(1.-w.x)*w.y,w.x*w.y); float m=v.x-v.y-v.z+v.w; vec2 g=vec2(dot(X,e),dot(Y,e))+(vec2(v.y-v.x,v.z-v.x)+m*w.yx)*d;
    sum+=vec3(turned?g*T:g,dot(v,e)*.68)*(1.7*much*fade); size*=.5; much*=.78; }
  return sum; }
// i: which of the materials; dx, dy: metres of the chart a pixel covers; toward: to the eye; sun: to the star.
// close: 0 leaves the grains to a picture of them, 1 draws them. alb, n, rough: what the larger relief gives, changed in place; lit: share of starlight left by neighbouring grains.
void macroSkin(int i,ivec2 block,vec2 p,vec2 dx,vec2 dy,float close,vec3 toward,vec3 sun,inout vec3 alb,inout vec3 n,inout float rough,out float lit){
  lit=1.; float px=max(max(length(dx),length(dy)),1e-7); if(px>.006) return; vec4 A=uMcA[i], T=uMcT[i], metric=vec4(1,1,A.xy); uvec4 keys=uMcK[i]; vec2 s=vec2(0); float tone=0.;
  int three=int(min(A.x*1e9,3.));   // always 3, but only the uniform knows: a loop the compiler cannot unroll holds one copy of a long function, and Metal builds it in seconds, not minutes
  for(int l=0;l<int(T.z);l++){ vec4 a=uMcL[(i*${LAYERS}+l)*3], b=uMcL[(i*${LAYERS}+l)*3+1]; float c=uMcL[(i*${LAYERS}+l)*3+2].x; int kind=int(a.x)&7, u=int(a.y), v=int(a.z); bool along=a.x>7.5;
    float size=min(1./a.y,1./a.z), fade=smoothstep(1.,3.,2.*a.w*size/px); if(fade<=0.) continue; float e=max(px*.7,size*.04); uint seed=uint(b.z);
    vec2 way=p; if(kind==5) way+=macroGrit(seed+9u,block,p,size*6.,size*1.8).xy*(size*.48);      // the rows of the pores, bent as those of the grains below
    vec3 f=vec3(0); for(int j=0;j<three;j++) f=vec3(f.yz,mgMorphField(way+vec2(j==1?e:0.,j==2?e:0.),kind,u,v,a.w,b.x,b.y,seed,along,fade));
    s+=b.w*vec2(f.y-f.x,f.z-f.x)/e; tone+=c*(f.x-.4*fade); }
  vec2 grit=uMcL[i*${LAYERS * 3}+2].yz; if(grit.x>0.){ vec3 r=macroGrit(keys.x,block,p,grit.y,px); s+=r.xy*grit.x*n.z; tone+=r.z*grit.x*.9; }
  vec3 h=vec3(-s,1); alb=clamp(alb*(1.+tone),0.,1.);
  MacroRayHit hit; hit.grainHit=false; hit.hit=false; hit.uv=p; hit.visibility=0.; hit.localMetric=vec2(0); hit.localFootprint=0.; hit.grainCell=ivec2(0); hit.sunVisibility=1.; vec2 gx=dx, gy=dy;
  // Loose matter is a mixture: up to three populations of grains of the engine lie in one another, the higher one is seen. Snow (T.w) is of
  // rounded grains frozen together: light goes through them, so their sides differ little.
  float soft=T.w, blend=0.; bool mixed=(keys.w&255u)==10u;
  if(A.w>0.&&close>0.&&px<uMcG[i].x*1.5){ vec2 q=vec2(px,0); float top=-1.;
    // One wave of eight grains bends their rows: unbent they read as a knitted cloth. A footprint of three tenths of it leaves the other sizes out.
    float wave=8.*${root.GenesisMacroEngine.block}./A.w; vec2 bent=p+macroGrit(keys.x+9u,block,p,wave,wave*.3).xy*(wave*.08);
    for(int k=0;k<(mixed?min(min(three,macroMost),MC_POPULATIONS):1);k++){ float cells=mixed?floor(A.w/(k==0?1.:soft>0.?(k==1?1.35:.72):(k==1?1.35:.62))+.5):A.w, big=A.w/cells; if(px>uMcG[i].x*big*1.5) continue; uvec4 K=keys; if(k>0) K.x+=uint(k)*7919u; macroPlanes=mixed&&k>0?0u:5u;
      macroStart=block*int(cells);
      MacroRayHit one=macroTraceGrains(vec3(bent,0),vec3(0,0,1),bent,vec3(q,0),vec3(q.yx,0),q,q.yx,vec3(0),true,1e9,mat4(1),metric,K,uMcG[i]*big,vec4(uMcS[i].x,k==1&&soft==0.?.4:uMcS[i].y,1,0),vec4(toward,1),sun,T.x*macroShade);
      if(one.grainHit&&one.rayMetres>top){ top=one.rayMetres; hit=one; blend=smoothstep(2.,7.,uMcG[i].x*big/px); } }
    if(hit.grainHit){ h=vec3(hit.normal.xy+h.xy*(1.-hit.visibility)*hit.normal.z,hit.normal.z); float seen=close*(mixed?smoothstep(.8,3.,uMcG[i].x/px):1.); hit.visibility*=seen; h=mix(vec3(-s,1),h,seen*(1.-soft)); float w=max(1.,hit.localFootprint/px); gx*=w; gy*=w;
      if(mixed){ vec3 r=macroGrit(keys.x+5u,block,p,.0005,px); if(soft<=0.){ h.xy+=r.xy*.3*seen*h.z; alb*=1.+r.z*.3*seen; }   // worn grains are pitted, not polished
        else { h.xy=(h.xy+r.xy*.22*seen)*mix(1.,.75,seen); alb*=mix(vec3(1),mix(vec3(.80,.88,.96),vec3(1.03),smoothstep(0.,uMcG[i].w*1.2,top)+r.z*.25),seen*blend); } } }
    else if(soft>0.) alb*=mix(vec3(1),vec3(.74,.84,.95),close*smoothstep(2.,7.,uMcG[i].x/px));
    lit=mix(1.,hit.sunVisibility,(1.-soft)*.72*close*blend); }   // the shadow of a grain of one pixel would be a black dot
  alb=macroGrainAlbedo(alb,hit,gx,gy,metric,uMcB[i],keys,vec4(uMcS[i].zw,T.x,0));
  float metal=0.; macroApplyCoating(alb,rough,metal,keys.z>>24u,macroCoatingWeight(p,dx,dy,metric,keys)); rough=macroRefineRoughness(rough,macroMicrofacetField(p,dx,dy,metric,keys).x);
  h=normalize(h); vec3 t=normalize(vec3(n.z,0,-n.x)), b=cross(n,t); n=normalize(t*h.x+b*h.y+n*h.z);   // onto the larger relief
  // A few crystals of snow lie so that they throw the star at the eye.
  if(soft>0.){ float e=ceil(log2(max(px*1.4/.0004,1.))), size=.0004*exp2(e); if(size<.0066){ vec2 q=p/size,c=floor(q); ivec2 at=ivec2(c)+block*int(${root.GenesisMacroEngine.block}./size+.5); uint k=keys.x+uint(e)*131u; float a=6.2831853*macroHash(k,at,31u), l=.75*sqrt(macroHash(k,at,32u));
    vec3 f=normalize(t*(l*cos(a))+b*(l*sin(a))+cross(t,b)), half_=normalize(toward+sun); float g=smoothstep(.985,.995,dot(f,half_))*(1.-smoothstep(.12,.3,length(q-c-.5)))*step(macroHash(k,at,33u),.6); n=normalize(mix(n,half_,g)); rough=mix(rough,.12,g); alb=mix(alb,vec3(1),g*.6); } }
}`;

const lum = c => c[0] * .3 + c[1] * .59 + c[2] * .11;
/* Which colours a palette takes from the planet: its soil, sand, rock and plants. The steps between the three colours stay those of the material. */
function palette(material, globe) {
  const P = material.palette, G = globe && globe.ground, plant = globe && globe.plants && (globe.plants.ground || globe.plants.canopy); if (!material.tied || !G) return P;
  const want = material.tied === "plant" || material.tied === "fallen" ? plant && plant.leafColor : G[material.tied]; if (!want) return P;
  if (material.tied === "fallen") { const m = Math.max(...want), hue = want.map(c => c / m); return P.map((c, i) => c.map((v, k) => v * (i ? Math.min(1.7, .55 + .45 * hue[k] / [.3, 1, .1][k]) : 1))); }   // dead leaves keep a trace of the living colour: brown where the leaf is green as on Earth
  const mid = P[1]; return P.map(c => { const share = lum(c) / lum(mid); return want.map((v, k) => Math.min(.95, v * share * (.75 + .25 * (c[k] / lum(c)) / (mid[k] / lum(mid))))); });
}

/* Where a material belongs (library.json, `where`): slot of the ground, and conditions a planet must meet. */
function pick(g, lib) {
  const G = g.ground, warm = g.surfaceC, dark = 1 - Math.min(1, lum(G.rock) / .30), rust = Math.max(0, Math.min(1, (G.soil[0] / Math.max(G.soil[2], .004) - 1.6) / 5)), P = g.plants || {}, life = P.canopy || P.ground ? 1 : 0;
  const is = { air: g.pressurePa >= 60 ? 1 : 0, life, wet: g.sea === "water" ? 1 : 0, shore: g.sea === "water" ? 1 : 0, dry: g.sea !== "water" && !life ? 1 : 0, hot: warm > 300 ? 1 : 0, cold: warm < -20 ? 1 : 0, volcanic: g.volcanic ? 1 : 0, drysea: g.sea !== "water" && g.pressurePa >= 60 && warm > -20 && warm < 120 ? 1 : 0 };
  const inside = { rain: g.rainMm || 0, warm, dark, rust }, top = P.canopy || {}, leaf = /needle|scale|spine/.test(top.leaf || "") || top.habit === "columnar" && top.leaf !== "frond" ? "needle" : "broad", out = {};
  for (const [name, m] of Object.entries(lib.materials)) {
    let fit = 1; for (const [k, v] of Object.entries(m.where)) { if (k === "slot") continue; if (k === "leaf") { if (v !== leaf) fit = 0; else fit += 2; continue; } if (Array.isArray(v)) { const x = inside[k]; if (x < v[0] || x > v[1]) fit = 0; else if (fit) fit += 1.5; } else if (is[k] !== v) fit = 0; else if (fit) fit += k === "shore" ? -.5 : 1;   // the sea shore is a small part of a planet
      if (!fit) break; }
    if (fit) (out[m.where.slot] = out[m.where.slot] || []).push([fit, name]);
  }
  // Of materials that fit equally well the planet's own number chooses.
  const own = n => { let h = (g.seed || 0) * 7919 + 17; for (const c of n + g.name) h = Math.imul(h ^ c.charCodeAt(0), 16777619) >>> 0; return h % 997 / 1994; };
  for (const k in out) out[k] = out[k].map(a => [a[0] + own(a[1]), a[1]]).sort((a, b) => b[0] - a[0]).map(a => a[1]);
  return out;
}

function uniforms(lib, names) {
  const n = names.length, A = new Float32Array(n * 4), B = A.slice(), G = A.slice(), S = A.slice(), T = A.slice(), L = new Float32Array(n * LAYERS * 12), K = new Uint32Array(n * 4);
  names.forEach((name, i) => { const p = lib.packed[name], m = lib.materials[name]; if (!p) return; A.set([...p.scales, p.grain[0], p.grains], i * 4); B.set(p.detail, i * 4); G.set(p.grain, i * 4); S.set([...p.shape, p.pigment[0], p.pigment[1]], i * 4); T.set([p.pigment[2], m.roughness, p.surface.length, m.soft || 0], i * 4); K.set(p.keys, i * 4);
    const at = (i * LAYERS) * 12 + 8;
    p.surface.slice(0, LAYERS).forEach((f, l) => L.set([f[0] + 8 * f[7], f[1], f[2], f[3], f[4], f[5], f[6], f[8], f[9], 0, 0, 0], (i * LAYERS + l) * 12));
    if (m.grit) L.set([m.grit[0], root.GenesisMacroEngine.block / Math.round(root.GenesisMacroEngine.block / m.grit[1])], at + 1); });
  return { uMcA: A, uMcB: B, uMcG: G, uMcS: S, uMcT: T, uMcL: L, uMcK: K };
}
function bind(gl, at, values) { for (const k in values) if (at[k]) values[k] instanceof Uint32Array ? gl.uniform4uiv(at[k], values[k]) : gl.uniform4fv(at[k], values[k]); }

let loaded = null;
root.GenesisMacro = {
  // dense: only grains of layout 10, as all materials of the ground have; the other shapes of the engine fall out of the shader.
  GLSL: (n, dense) => root.GenesisMacroEngine.glsl.replace(/keys\.w&=255u;/g, dense ? "keys.w=10u;" : "$&") + SKIN(n), uniforms, bind, palette, pick,
  load(base) { base = base || HERE + "macro/"; const get = async n => { const r = await fetch(base + n); if (!r.ok) throw new Error(n + ": " + r.status); return r.json(); };
    const engine = root.GenesisMacroEngine ? null : new Promise((ok, no) => { const s = document.createElement("script"); s.src = base + "engine.js"; s.onload = ok; s.onerror = () => no(new Error("engine.js")); document.head.append(s); });
    return loaded = loaded || Promise.all([get("library.json"), get("materials.json"), engine]).then(([l, packed]) => ({ materials: l.materials, packed })).catch(e => { loaded = null; throw e; }); }
};
})(typeof globalThis !== "undefined" ? globalThis : this);
