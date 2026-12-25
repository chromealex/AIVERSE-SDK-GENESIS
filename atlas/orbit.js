/* GENESIS orbit: a whole planet from orbit down to the ground, in one WebGL 2 canvas, no dependencies.
 *
 *   const view = GenesisOrbit.mount(canvas, {maps: "earth/globe/", anchor: {x: .5, y: .5, radius: .4}});
 *   view.show("mars/globe/");  view.layout({x, y, radius});  view.go({lat, lon, distance, tilt, heading, hour});
 *   view.state();  view.caption;  view.dispose();
 *   view.places = {step(), after(), aim(), shadow(view, matrix, cascade), under(sea), moving, deeps};   // places marked on the planet and wrecks on its sea floor: examples/places/places.js
 *   view.guest = {draw(view), shadow(view, matrix, cascade), lift(view, ground), aim(view), moving};   // things that stand on the planet: examples/craft/craft.js
 *
 * The maps come from genesis_globe (src/Globe.h, examples/Globe.cpp, docs/globe.md): relief, ice, plants,
 * ground, clouds and globe.json with the planet's air, star and colours. The maps stop at about 20 km a
 * pixel. The Earth's heights go on from there by measurement, tile by tile (heights.js); everywhere else, and
 * below 30 m on the Earth, finer ground is grown here, on the GPU, from noise fixed to the planet:
 *
 *   tiles      a cube of quadtrees; every tile bakes its own height, normal and colour once
 *   detail     each octave of the ground belongs to a wavelength, not to a zoom level: coming closer only
 *              adds shorter octaves, nothing already seen moves or disappears; a new tile fades in over its parent
 *   precision  tiles are placed relative to the camera in doubles, heights count from the tile's own level and noise is looked up from an integer
 *              lattice cell per tile, so centimetres stay exact on a planet of 6,000 km
 *   light      single and multiple scattering (Hillaire 2020 tables) from the model's Rayleigh, haze and dust,
 *              cascaded shadows of the ground, clouds marched through the model's cloud map
 *   layers     ice, stones, seas and the like live in files of their own (LAYERS below), woven into the shaders
 */
(function () {
"use strict";
const TAU = Math.PI * 2, OCT = 25, BIG = 2, L0 = 40960;       // octave k has wavelength L0 / 2^k metres
const HERE = typeof document !== "undefined" && document.currentScript && document.currentScript.src.replace(/[^/]*$/, "") || "";
const STRIPS = 6, TEX = 261, INNER = 256, EDGE = 2, GRID = 64;

/* ---------- layers: parts of the ground in files of their own ------------------------------------------
 * A file next to orbit.js that is named in LAYERS puts itself in place when it loads:
 *
 *   (window.GenesisLayers = window.GenesisLayers || {}).ice = {
 *     order: 10,                                            // layers go in this order, 0 when left out
 *     glsl: { "height.head": "...", "height.end": "..." },  // GLSL by slot; heads hold uniforms and functions
 *     weave(view, kit) {},                                  // before the shaders are put together; kit: parts below, to build on
 *     ready(view, shaders) {},                              // the programs are compiled: own programs, models; shaders: the
 *                                                           // pieces of GLSL here (HEAD, NOISE, LIGHT, CLOUD, SHADE, QUAD_VS, HEIGHT_FS)
 *     show(view, globe) {},                                 // another planet: globe is its globe.json
 *     bind(view, stage, tile) {},                           // stage height, color (tile given), mesh (once a frame): set own uniforms
 *     tile(view, tile) {},                                  // the same for every tile the mesh stage draws
 *     aim(view) {},                                         // the eye stands where it will be drawn from, nothing is drawn yet
 *     top(view, dir) { return 0; },                         // metres its models rise above the ground there: the eye stays out
 *     shadow(view, m, i) {}, draw(view) {},                 // own models: into cascade i of the shadows, into the picture
 *     moving(view) { return false; },                       // true while the picture has to go on by itself
 *     warm(view) { return false; },                         // draw nothing once with one own program that is linked (view.linked(name)), into the
 *                                                           // target it is for; true while there are more: asked once a frame far from the ground
 *     begin(view) {}, over(view, tiles) {},                 // before a frame; over the finished ground, under the air
 *     baked(view, tile) {}, forget(view, tile) {},          // a tile got its heights (view.scratch), a tile goes away
 *     lend(view, tile) { return null; },                    // shared pictures instead of baking the tile (t.lent)
 *     form(view, tile) { return ""; },                      // name of an own program for the heights of this tile (HEIGHT_FS woven with a
 *                                                           // #define of its own): what is long to build and rare stays out of `height`
 *     stale(view, tile) { return false; },                  // true: this tile was made without something that is there now, it is made again
 *     hidden(view, tile) { return false; },                 // the ground of this tile can not be seen
 *     height(view) { return 0; },                           // metres the camera rides over the still ground or sea
 *   };
 *
 * Slots and what they may change (names of a layer's own begin with the layer's name: iceCrack, uIceDrift):
 *   height.head
 *   height.start   before the octaves: change sand, ice, arid, mt, all 0..1
 *   height.octave  once per octave k, wavelength lam, weight w (0 where the tile is too coarse), lattice place x (turned
 *                  by r; its cell is `cell`, not uCell[k]), noise nz, slope g: change add, the metres of this octave, and rockM, cav, tint
 *   height.land    after the octaves, land and shore: coarse (waves over 100 m) and fine, metres
 *   height.end     last, everywhere, the open sea too (coarse below 0); kind and wall say what lies here (near the ground)
 *   color.head, color.water (col, mat, N of a sea pixel), color.land (col, mat, before the snow), color.end
 *   mesh.vertex    a corner of the ground: h metres over the sea at d (from the corner of the tile), n up; its uniforms stand in
 *                  mesh.head too, which goes into the fragment shader, so declare them in mesh.vertex.head
 *   mesh.head, mesh.surface (NEAR_GRAINS: defined below 12 m, for shaders that take long to build; per pixel of the screen: N, alb, mat, vP metres from the camera, vT place in the tile;
 *                  ao, openness to the sky, and lit, share of the star's light, are 1 and go down)
 *   mesh.light (add to L: E light of the star, sh its shadow, V to the eye, skyL() the sky a mirror shows)
 * The sea has a tile's height 0; its bed is t.bed (water.js), drawn as ground, with the water over it in a program of its own.
 * A step in a height is a wall: fade things out, never cut them. tools/bench/orbit_ground.mjs finds walls.
 */
const LAYERS = ["landforms.js", "forest.js", "ground.js", "water.js", "ice.js", "fauna.js", "sites.js"]; // files of layers, as "ice.js"; view option layers: [...] instead
// A phone that cannot build shaders aside (Adreno 610: ice alone makes `height` take 20 s, the page stands still) goes without ice.js and
// without stones (`view.weak`); after a lost context (GENESIS_LITE, set by the page) without the ground close up, trees and animals too.
// Not yet here: macro/engine.js and macro.js. With them the first build of `mesh` holds the page for minutes on Metal.

function weave(src, on) { return src.replace(/^[ \t]*\/\*@([\w.]+)\*\/\n/gm, (m, slot) => on.map(([name, l]) => l.glsl && l.glsl[slot] ? "// " + name + "\n" + l.glsl[slot] + "\n" : "").join("")); }
const scripts = {};
const Star = () => window.GenesisStar;                                             // star.js, fetched by the first planet
function script(file) { return scripts[file] = scripts[file] || new Promise(done => { const e = document.createElement("script"); e.src = HERE + file; e.onload = done; e.onerror = () => { console.warn("orbit.js: no " + file); done(); }; document.head.append(e); }); }

/* ---------- shaders ---------------------------------------------------------------------------------- */
const HEAD = `#version 300 es
precision highp float; precision highp int; precision highp sampler2D; precision highp sampler3D; precision highp sampler2DShadow;
`;
const NOISE = `
uint hsh(ivec3 p, uint s){ uvec3 q=uvec3(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h=(h^q.z)*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
vec3 h3(uint h){ return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
float h1(uint h){ h=(h^(h>>13))*0x5bd1e995u; return float((h>>8)&0xffffu)/65535.; }
// Gradient noise and its derivative; b: lattice cell, f: position from it.
vec4 noised(ivec3 b, vec3 f, uint s){
  vec3 fl=floor(f); ivec3 i=b+ivec3(fl); vec3 w=f-fl;
  vec3 u=w*w*w*(w*(w*6.-15.)+10.), du=30.*w*w*(w*(w-2.)+1.);
  vec3 g0=h3(hsh(i,s))*2.-1., g1=h3(hsh(i+ivec3(1,0,0),s))*2.-1., g2=h3(hsh(i+ivec3(0,1,0),s))*2.-1., g3=h3(hsh(i+ivec3(1,1,0),s))*2.-1.;
  vec3 g4=h3(hsh(i+ivec3(0,0,1),s))*2.-1., g5=h3(hsh(i+ivec3(1,0,1),s))*2.-1., g6=h3(hsh(i+ivec3(0,1,1),s))*2.-1., g7=h3(hsh(i+ivec3(1,1,1),s))*2.-1.;
  float a=dot(g0,w), b1=dot(g1,w-vec3(1,0,0)), c=dot(g2,w-vec3(0,1,0)), d=dot(g3,w-vec3(1,1,0));
  float e=dot(g4,w-vec3(0,0,1)), ff=dot(g5,w-vec3(1,0,1)), g=dot(g6,w-vec3(0,1,1)), h=dot(g7,w-vec3(1));
  float v=a+u.x*(b1-a)+u.y*(c-a)+u.z*(e-a)+u.x*u.y*(a-b1-c+d)+u.y*u.z*(a-c-e+g)+u.z*u.x*(a-b1-e+ff)+u.x*u.y*u.z*(-a+b1+c-d+e-ff-g+h);
  vec3 der=g0+u.x*(g1-g0)+u.y*(g2-g0)+u.z*(g4-g0)+u.x*u.y*(g0-g1-g2+g3)+u.y*u.z*(g0-g2-g4+g6)+u.z*u.x*(g0-g1-g4+g5)+(-g0+g1+g2-g3+g4-g5-g6+g7)*u.x*u.y*u.z
    +du*(vec3(b1,c,e)-a+u.yzx*vec3(a-b1-c+d,a-c-e+g,a-b1-e+ff)+u.zxy*vec3(a-b1-e+ff,a-b1-c+d,a-c-e+g)+u.yzx*u.zxy*(-a+b1+c-d+e-ff-g+h));
  return vec4(v,der)*1.5;
}
// Stripes across 'dir' with a wandering phase: gullies, dunes and ripples. x: cosine, y: sine.
vec2 stripes(ivec3 b, vec3 f, vec3 dir, float freq, uint s){
  f-=.5; vec3 fl=floor(f); ivec3 i=b+ivec3(fl); vec3 w=f-fl; vec2 sum=vec2(0); float n=.01;   // .8 is the reach of a cell: none drops out of the eight while it still counts
  for(int k=0;k<8;k++){ ivec3 o=ivec3(k&1,(k>>1)&1,k>>2); vec3 r=h3(hsh(i+o,s)); vec3 q=w-vec3(o)-(r-.5)*.4;
    float d=dot(q,q), m=max(0.,1.-d*1.56); m*=m*m; float ph=dot(q,dir)*freq*6.2831853; sum+=m*vec2(cos(ph),sin(ph)); n+=m; }
  return sum/n;
}`;
/* Everything a tile knows about where it is. */
const PLACE = `
uniform vec3 uQ0,uU,uV; uniform float uSpan; uniform vec3 uN0; uniform float uR;   // cube point, axes, size on the cube
vec3 offs(vec2 t, out vec3 n){ vec3 d=(uU*t.x+uV*t.y)*uSpan, q=uQ0+d; float l0=length(uQ0), l=length(q);
  n=q/l; return d/l-uQ0*(dot(d,uQ0+q)/(l*l0*(l+l0))); }`;
const MAP = `
uniform float uWide;
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec4 fetchW(sampler2D m, ivec2 p, ivec2 z){ p.x=(p.x+z.x*4)%z.x; p.y=clamp(p.y,0,z.y-1); return texelFetch(m,p,0); }
vec4 cubic(sampler2D m, ivec2 b, vec2 f){ ivec2 z=textureSize(m,0); vec2 fl=floor(f); b+=ivec2(fl); f-=fl; vec4 wx=bs(f.x), wy=bs(f.y), r=vec4(0);
  for(int j=0;j<4;j++) for(int i=0;i<4;i++) r+=fetchW(m,b+ivec2(i-1,j-1),z)*wx[i]*wy[j]; return r; }
// The two-argument atan of some drivers turns a zero into half a circle.
float ang(float y,float x){ return x>0.?atan(y/x):y>=0.?3.14159265-atan(y/max(-x,1e-20)):-3.14159265+atan(-y/max(-x,1e-20)); }
// Map coordinates, exact near the tile's corner; from the direction itself for large tiles and for a corner on a pole.
vec2 mapAt(vec3 d,vec3 n){
  vec3 a=uN0; float c0=length(a.xz), c1=length(n.xz), dl=ang(d.x*a.z-d.z*a.x,n.x*a.x+n.z*a.z);
  float dphi=ang(d.y*c0+a.y*d.y*(2.*a.y+d.y)/(c0+c1+1e-9),c0*c1+a.y*n.y);
  if(uWide>0.){ dl=ang(-n.z,n.x)-(c0<1e-9?0.:ang(-a.z,a.x)); dphi=ang(n.y,c1)-ang(a.y,c0); }
  return vec2(dl/6.2831853,-dphi/3.14159265);
}`;
const HEIGHT_FS = HEAD + NOISE + PLACE + MAP + `
uniform sampler2D uHeight,uLife,uGround; uniform ivec2 uBaseH,uBaseL; uniform vec2 uFracH,uFracL; uniform vec2 uSize;
uniform ivec3 uCell[${OCT}]; uniform vec3 uFrac[${OCT}]; uniform ivec3 uBigC[${BIG}]; uniform vec3 uBigF[${BIG}]; uniform int uBig; uniform int uOct; uniform float uTexel; uniform vec2 uTile;
uniform ivec3 uCellW[${OCT}]; uniform vec3 uFracW[${OCT}]; uniform vec3 uWarp[9]; uniform float uWarpOn;   // the same places moved by the warp, and what is left of the warp over a small tile
uniform float uG,uWet,uCrater,uDc,uDmin,uSeaOn,uPlants,uTreeM,uAirless,uBend; uniform vec4 uProbe; uniform uint uSeed;
// Measured ground (heights.js): height and water level on the grid of this tile or of one above it.
uniform sampler2D uLand; uniform ivec2 uLandB; uniform vec2 uLandF; uniform float uLandOn,uLandK,uLandM,uLandStep,uShore,uLapse; uniform vec2 uTemp;
vec4 cr(float t){ return vec4(((2.-t)*t-1.)*t,(3.*t-5.)*t*t+2.,((4.-3.*t)*t+1.)*t,(t-1.)*t*t)*.5; }          // through the samples: a summit keeps its height
vec4 dcr(float t){ return vec4((4.-3.*t)*t-1.,(9.*t-10.)*t,(8.-9.*t)*t+1.,(3.*t-2.)*t)*.5; }
layout(location=0) out vec4 oH; layout(location=1) out vec4 oA; layout(location=2) out vec4 oB; layout(location=3) out vec4 oC;
const float L0=${L0}.;
mat3 rot(int k){ int m=k%3; return m==0?mat3(.8,.6,0,-.6,.8,0,0,0,1):m==1?mat3(1,0,0,0,.8,.6,0,-.6,.8):mat3(.6,0,.8,0,1,0,-.8,0,.6); }
vec4 ds(float t){ float s=1.-t; return vec4(-s*s,3.*t*t-4.*t,-3.*s*s+4.*s,t*t)*.5; }
float oct(int k,vec3 P,uint s){ float lam=L0/exp2(float(k)); if(lam<uTexel*2.) return 0.; return noised(uCell[k],uFrac[k]+rot(k)*P/lam,uSeed+s).x*smoothstep(2.,4.,lam/uTexel); }
// The patches of the ground, the same in the height and in the colour; y: their widest waves.
vec2 mottle(vec3 P){ float n1=oct(4,P,31u)+.5*oct(5,P,32u)+.3*oct(6,P,33u), n2=oct(8,P,34u)+.6*oct(9,P,35u)+.4*oct(10,P,36u), n3=oct(12,P,37u)+.7*oct(13,P,38u)+.5*oct(14,P,39u), n0=oct(0,P,28u)+.7*oct(1,P,29u)+.6*oct(2,P,30u)+.5*oct(3,P,31u); return vec2(n0*.30+n1*.30+n2*.32+n3*.28,n0); }
/*@height.head*/
float gn(vec3 p,uint s){ return noised(ivec3(0),p,s).x; }
float smin(float a,float b,float k){ float m=max(k-abs(a-b),0.)/k; return min(a,b)-m*m*k*.25; }
// Craters of one octave, 0.2 to 0.4 of a cell across; there are four times more of half the size, as on the Moon.
// Each has its own age: a fresh one is deep, with a sharp uneven rim, streaked walls, hummocky ejecta and rays; an old one is
// worn down to a shallow dish. Past uDc metres (18 km on the Moon, less under stronger gravity and in ice) walls slump into
// terraces round a flat floor with a central peak. x: height in cells, y: tone, z: how freshly the ground was laid here.
vec3 craters(ivec3 b, vec3 f, vec3 n, uint s, float keep, float lam){
  f-=.5; vec3 fl=floor(f); ivec3 i=b+ivec3(fl); vec3 w=f-fl, sum=vec3(0);
  for(int k=0;k<8;k++){ ivec3 o=ivec3(k&1,(k>>1)&1,k>>2); uint q=hsh(i+o,s); float a=h1(q); if(a>keep) continue; vec3 r=h3(q);
    vec3 c=w-vec3(o)-(r-.5)*.7; float off=dot(c,n); if(abs(off)>.36) continue; c-=n*off; float d=length(c); if(d>.54) continue;   // past .54 the crater may lie in a cell that is not looked at
    vec3 e=h3(hsh(i+o,s+101u)), sd=vec3(a*61.7,e.z*43.,e.x*37.); float rad=.2/sqrt(1.+3.*e.x), px=rad*lam/uTexel, seen=smoothstep(.45,1.3,px)*smoothstep(.36,.27,abs(off))*smoothstep(0.,.08*keep+.004,keep-a); if(seen<=0.) continue;
    float age=pow(e.y,lam>1000.?.8:.5), x=2.*rad*lam/uDc, cx=smoothstep(.6,1.7,x), f1=smoothstep(1.5,4.,px), f2=smoothstep(5.,12.,px);
    vec3 v=c/max(d,1e-5), p=c/rad; float t=d/rad;
    if(e.z<.10){ vec3 ax=normalize(cross(n,r-.5+1e-3)); t=length(p+ax*dot(p,ax)*.35); }                        // a flat hit leaves an oval
    t*=1.+.10*gn(v*1.15+sd,3u)+.05*gn(v*2.7+sd,4u)*f1;                                                       // no rim is a circle: blocks of the crust give way at different places
    float edge=smoothstep(.25,.9,t)*smoothstep(2.4,1.2,t); if(edge>0.&&f1>0.) t+=edge*(mix(.045,.11,cx)*gn(p*2.3+sd,5u)*f1+(f2>0.?.025*gn(p*6.1+sd,6u)*f2:0.));
    float worn=age*age*(3.-2.*age), low=pow(max(x,1.),-.7), dep=.33*low*mix(1.,.20,worn), rim=.075*low*mix(1.,.30,worn), tf=mix(mix(.16,.40,worn),.64,cx), tw=t;
    if(cx>0.&&t>tf&&t<1.){ float st=(t-tf)/(1.-tf), y=st*2.6+1.7*gn(p*1.6+sd,7u)+.5*gn(p*4.1+sd,17u); st-=sin(6.2831853*y)*.050*clamp(.75+1.3*gn(p*2.1+sd,18u),.1,1.)*cx*(1.-worn)*st*(1.-st)*4.*f1; tw=tf+(1.-tf)*st; }   // terraces
    float in1=rim-(rim+dep)*(1.-pow(tw,1.7))/(1.-pow(tf,1.7)), bed=-dep, out1=rim*pow(max(t,.7),-3.1)*smoothstep(.54,.34,d);
    if(f1>0.&&t<1.2){ // walls: chutes and slides run down them; the floor is hummocky; a peak of raised rock
      float wall=smoothstep(tf,mix(tf,1.,.5),t)*smoothstep(1.08,.92,t); if(wall>0.) in1+=wall*(1.-.7*worn)*f1*low*(.030*gn(p*3.7+sd,8u)+(f2>0.?((1.-worn)*.022*gn(v*11.+p*1.6+sd,9u)*max(gn(p*1.7+sd,16u)+.25,0.)+.010*gn(p*9.+sd,15u))*f2:0.));
      bed+=dep*.14*gn(p*3.4+sd,10u)*f1; if(cx>0.) bed+=cx*mix(1.,.4,worn)*dep*.62*exp(-t*t*30.)*(1.+1.1*gn(p*5.+sd,11u)*f1); }
    if(f1>0.&&t>.8){ float ej=gn(v*4.3+n*t*.8+sd,12u)+(f2>0.?.7*gn(p*5.3+sd,13u)*f2:0.); out1+=rim*(1.-.7*worn)*.55*ej*smoothstep(.85,1.15,t)*pow(max(t,1.),-2.2)*smoothstep(.54,.34,d)*f1; }
    float h=smin(-smin(-in1,-bed,(.05+.10*worn)*low),out1,mix(.02,.16,worn)*low+.12/max(px,1.)), inside=smoothstep(1.06,.80,t), young=smoothstep(.38,.08,age);
    float ray=young*uAirless*smoothstep(.54,.20,d)*(.30*smoothstep(1.9,.8,t)+.55*max(gn(v*3.7+sd,14u)+.12,0.)*smoothstep(.7,1.2,t));
    sum.x=mix(sum.x,0.,inside*seen*.8)+h*rad*seen; sum.y+=(ray-.42*inside*dep*(1.-t*t*.6))*seen; sum.z=max(sum.z,young*smoothstep(2.2,1.1,t)*seen); }
  return sum; }
// Domes in cells: boulders, pebbles, tree crowns. x: height in cells, y: which one.
vec3 domes(ivec3 b, vec3 f, vec3 n, uint s, float keep, float r0, float r1, float square){
  f-=.5; vec3 fl=floor(f); ivec3 i=b+ivec3(fl); vec3 w=f-fl; vec3 best=vec3(0);
  for(int k=0;k<8;k++){ ivec3 o=ivec3(k&1,(k>>1)&1,k>>2); uint q=hsh(i+o,s); vec3 r=h3(q); float a=h1(q); if(a>keep) continue;
    vec3 c=vec3(o)+(r-.5)*.6-w; float off=dot(c,n); if(abs(off)>.42) continue; c-=n*off;
    float rad=mix(r0,r1,fract(a*53.3)); vec3 e=normalize(vec3(r.y-.5,r.z-.5,r.x-.5)+.001); float st=.88+.24*r.z; c+=e*dot(c,e)*(st-1.);
    float d=length(c), h;
    if(square>0.){ // a stone: a block with five uneven sides and a slanted top, its edges worn round
      vec3 t1=normalize(e-n*dot(e,n)+n*1e-4), t2=cross(n,t1); vec2 q=vec2(dot(c,t1),dot(c,t2)); float g=0.;
      for(int j=0;j<5;j++){ float v=fract(a*(91.7+37.3*float(j))+r.x), w=(float(j)+.40*(v-.5))*1.2566; g=max(g,dot(q,vec2(cos(w),sin(w)))/(.70+.34*fract(v*7.3))); }
      d=mix(d,g,square*.8)/rad; if(d>=1.) continue; float body=(.72+.45*r.x)*pow(1.-d*d*d,.9), top=.50+.34*r.y+(r.z-.35)*q.x/rad*.8+.25*q.y/rad, k=.16; float m=clamp(.5+.5*(top-body)/k,0.,1.); h=rad*max(mix(top,body,m)-k*m*(1.-m),0.)*mix(1.,body,.15)*smoothstep(.42,.30,abs(off)); }
    else { d/=rad; if(d>=1.) continue; h=rad*sqrt(1.-d*d)*smoothstep(.42,.30,abs(off)); }
    h*=smoothstep(0.,.12*keep+.004,keep-a);   // where they thin out they shrink: cut in two, they were walls
    if(h>best.x) best=vec3(h,fract(a*17.9),h/rad); }
  return best; }
void main(){
  vec2 t=uProbe.z>0.?uProbe.xy:(gl_FragCoord.xy-.5-${EDGE}.)/${INNER}.;
  vec3 n; vec3 d=offs(t,n);
  float c1=length(n.xz); vec2 dm=mapAt(d,n);
  // A drawn map is as smooth as its pixels of 20 km: its lines are bent by slow noise, so shores get bays and capes, ranges spurs.
  if(uBend>0.){ vec3 b0=vec3(0), Q=d*uR; for(int k=0;k<6;k++){ float lam=L0/exp2(float(k)), w=smoothstep(1.9,3.6,lam/uTexel); if(w<=0.) break; b0+=w*lam*(k==0?.07:.10)*noised(uCell[k],uFrac[k]+rot(k)*Q/lam,uSeed+uint(k)*7u+601u).yzw; }
    float per=1./(6.2831853*uR); dm+=uBend*vec2(b0.x*per/max(c1,.12),b0.y*per*2.)*smoothstep(.10,.30,c1); }
  vec2 f=uFracH+dm*uSize; vec2 fl=floor(f); ivec2 b=uBaseH+ivec2(fl); f-=fl;
  ivec2 z=textureSize(uHeight,0); vec4 wx=bs(f.x),wy=bs(f.y),dx=ds(f.x),dy=ds(f.y); float h=0.,hh=0.,h0=fetchW(uHeight,b,z).r; vec2 g2=vec2(0);   // from the nearest height: squares of kilometres would leave no digits for metres
  for(int j=0;j<4;j++) for(int i=0;i<4;i++){ float v=fetchW(uHeight,b+ivec2(i-1,j-1),z).r-h0; float w=wx[i]*wy[j]; h+=v*w; hh+=v*v*w; g2+=v*vec2(dx[i]*wy[j],wx[i]*dy[j]); }
  float sd=sqrt(max(hh-h*h,0.)); h+=h0;
  vec4 life=cubic(uLife,uBaseL,uFracL+dm*uSize*.5), gr=cubic(uGround,uBaseL,uFracL+dm*uSize*.5);
  float px=uR*6.2831853/uSize.x;
  vec3 east=normalize(vec3(n.z,0,-n.x)+vec3(1e-9,0,0)), north=cross(n,east);
  vec3 g=east*(g2.x/(px*max(c1,.05)))-north*(g2.y/px);         // slope of the map, metres per metre
  float hMap=h, level=0., known=0.;                             // the coarse map, the water's level, how far apart the measurements are
  if(uLandOn>0.){
    vec2 q=uLandF+t*uLandK, qf=floor(q); ivec2 i=uLandB+ivec2(qf)+2, e=textureSize(uLand,0)-1; q-=qf; vec4 cx=cr(q.x),cy=cr(q.y),ex=dcr(q.x),ey=dcr(q.y); vec2 sl=vec2(0); h=0.;
    for(int y=0;y<4;y++) for(int x=0;x<4;x++){ float v=texelFetch(uLand,clamp(i+ivec2(x-1,y-1),ivec2(0),e),0).r; h+=v*cx[x]*cy[y]; sl+=v*vec2(ex[x]*cy[y],cx[x]*ey[y]); }
    level=texelFetch(uLand,clamp(i+ivec2(step(.5,q)),ivec2(0),e),0).g;
    float m=uLandM/length(uQ0+(uU*t.x+uV*t.y)*uSpan); vec3 A=(uU-n*dot(uU,n))*m, B=(uV-n*dot(uV,n))*m, bn=cross(B,n), na=cross(n,A); g=bn*(sl.x/dot(A,bn))+na*(sl.y/dot(B,na));
    known=mix(uLandStep,max(uLandStep,1850.),smoothstep(0.,40.,level-h)); }
  // Woods and meadows were placed on the coarse map: a real slope that stands well above it is colder.
  if(uLandOn>0.){ float up=h-max(hMap,0.), T=mix(uTemp.x,uTemp.y,gr.g)-uLapse*up/1000., k=smoothstep(300.,1200.,up); life.r*=mix(1.,smoothstep(3.,10.,T),k); life.g*=mix(1.,smoothstep(-3.,4.,T),k); }
  float rise=min(h-level,9000.);
  float inland=uSeaOn>0.?smoothstep(-20.,260.,rise):1., deep=uSeaOn>0.?smoothstep(-60.,-900.,rise):0.;
  float mt=max(smoothstep(35.,520./max(uG,.4),sd),.45*smoothstep(500.,2200.,h)*uWet)*inland;       // how mountainous the map is here
  float coarse=h, fine=0., cav=0., laid=0., rockM=0., tint=.5, keep=0., steep=0., dug=0.;   // dug: what craters add to the height, for layers that shape the land without them
  vec3 P=d*uR, warp=vec3(0);
  float relief=1./max(uG,.35);
  float ice=life.b, sand=gr.r*(1.-life.b), arid=1.-clamp(life.g+life.r,0.,1.);
  /*@height.start*/
  if(deep<1.){
    float high=1., fold=smoothstep(35.,520./max(uG,.4),sd)*inland; vec3 ga=g, gb=g;                              // high: near the crests of the ranges so far; fold: a range on the map, not just high land; slopes one and two octaves back: they turn more slowly
    // Craters between the pixels of the map and the first octave, where no spacecraft has measured the ground.
    if(uCrater>0.) for(int k=0;k<uBig;k++){ float lam=L0*exp2(float(uBig-k)); mat3 r=rot(k); vec3 cr=craters(uBigC[k],uBigF[k]+r*P/lam,normalize(r*n),uSeed+uint(k)*7u+401u,uCrater*(1.-ice),lam); float on=(1.-.85*laid)*(1.-deep); coarse+=cr.x*lam*on; dug+=cr.x*lam*on; cav+=cr.y*on; laid=max(laid,cr.z); }
    for(int k=0;k<uOct;k++){
      float lam=L0/exp2(float(k)); float w=smoothstep(1.9,3.6,lam/uTexel); if(w<=0.) break;
      if(k==2&&uWarpOn>0.){ vec3 a=vec3((t.x*2.-1.)*(t.x-1.),4.*t.x*(1.-t.x),t.x*(2.*t.x-1.)), b=vec3((t.y*2.-1.)*(t.y-1.),4.*t.y*(1.-t.y),t.y*(2.*t.y-1.)); warp=vec3(0); for(int i=0;i<9;i++) warp+=uWarp[i]*a[i%3]*b[i/3]; }
      if(known>0.) w*=1.-smoothstep(1.6,3.2,lam/known);            // longer waves are measured: nothing is drawn over them
      if(w<=0.&&k>1){ gb=ga; ga=g; continue; }
      ivec3 cell=uCellW[k]; mat3 r=rot(k); vec3 x=uFracW[k]+r*(P+warp)/lam; uint s=uSeed+uint(k)*7u;
      vec4 nz=noised(cell,x,s); vec3 dn=transpose(r)*nz.yzw;
      // The plain rolls, the range is rough; fields of dunes and ice are smooth at small scales.
      float small=smoothstep(400.,20.,lam);
      // Ranges: the big folds carry the height, their flanks get finer and calmer; crests are broken rock, valleys are filled.
      float range=(k<4?.215:k==4?.18:k==5?.145:k==6?.12:k<9?.10:.09+.05*small)*mix(1.,.30+.80*high,smoothstep(1.,5.,float(k)));
      float slope=mix(mix(.0085,.017,small*(1.-.6*sand)),range,k<4?mix(fold,mt,float(k)*.25):mt)*mix(1.,.45,ice*(1.-.8*mt))*(uAirless>0.?1.25:1.);
      if(lam<1.) slope=.022*lam*(1.-.75*ice)+.004;   // finer ground is ground.js
      float light=pow(relief,mix(.12,.65,smoothstep(800.,20000.,lam)));      // weak gravity holds higher mountains, but rubble rests at the same angle
      float amp=lam*slope*light*w*mix(.45,1.,inland)*(1.-deep);
      float v=nz.x; vec3 dv=dn;
      if(mt>0.&&lam>30.){ float sv=sqrt(v*v+.004), q=1.-sv*1.9; dv=mix(dn,-v/sv*dn*1.5,mt*.8); v=mix(v,q*.8-.35,mt*.8);   // a crest a little worn: the gullies need a slope without jumps
        high=mix(high,clamp(q*1.35,0.,1.)*(.35+.65*high),smoothstep(24000.,9000.,lam)*w);
      }
      float add=amp*v; g+=(dv-n*dot(dv,n))*amp/lam;
      if(k<2) warp+=dn*lam*.05;
      // Gullies: water (or falling rock) carves stripes down the slope; the next octave follows the new slope.
      if(lam<24000.&&lam>24.&&uWet+mt>.15){
        float sl=length(g); float turn=length(gb); vec3 side=cross(n,gb/(turn+1e-5));
        float cut=smoothstep(.012,.32,sl)*smoothstep(0.,.03,turn)*smoothstep(.15,.45,uWet+mt)*mix(.35,1.,uWet)*(1.-.7*ice*(1.-.7*mt))*(1.-.8*sand)*mix(1.,.25+1.1*smoothstep(-.30,.35,nz.x),mt)*mix(1.,.45,smoothstep(1500.,150.,lam)*mt);   // some flanks are cut to ribs, some are one wall
        if(uLandOn>0.) cut*=.6*smoothstep(-.05,.45,nz.x);      // a measured flank turns too little to break the stripes up: here and there, not a comb
        if(cut>0.){ vec2 st=stripes(cell,x,r*side,1.35,s+3u); float am=lam*.052*cut*w*light*inland; add+=am*(st.x-.35); g-=side*st.y*am*8.5/lam*.8; cav+=cut*w*(st.x*.5)*smoothstep(12000.,300.,lam)*.32; } }
      if(uCrater>0.&&lam>1.5&&lam*.2>uTexel*.45){ float keep=uCrater*smoothstep(uDmin,uDmin*6.,lam)*(1.-.75*sand)*(1.-ice); if(keep>.004){ vec3 cr=craters(cell,x,normalize(r*n),s+5u,keep,lam); float on=1.-.85*laid; add+=cr.x*lam*on; dug+=cr.x*lam*on; cav+=cr.y*on; laid=max(laid,cr.z); } }
      /*@height.octave*/
      gb=ga; ga=g; if(lam>20.) steep=length(g);
      if(lam>100.) coarse+=add; else fine+=add;
    }
  }
  /*@height.land*/
  // A measured shore stays where it is: what is drawn may roughen the sea floor and the plain, not swap them.
  if(uShore>0.){ float u=(h-level)*(h<level?.8:.25), q=coarse+fine-level; if(u<0.) coarse+=(level<0.?h-level:clamp(q,u*1.75-1.,u))-q; else if(q<u) coarse+=u-q; }
  // Rivers drain the land: hollows above the sea fill up to a flat floor, they are not holes down to it.
  if(uSeaOn>0.&&uLandOn<=0.){ float fl=smoothstep(12.,90.,h)*min(h*.45,h-8.), q=coarse-fl, m=6.+.10*abs(h-fl); if(fl>0.) coarse=mix(coarse,fl+.5*(q+sqrt(q*q+m*m)),smoothstep(0.,12.,fl)); }   // slowly: a step here was a wall across the meadow
  /*SEA:height*/                                                  // sea.js bakes the bed from these same lines
  // What lies here, 0 loose sand, .47 plain ground, 1 bare rock, and where it is too steep for loose things: the colour asks
  // the same, so relief and colour of small things agree. Only near the ground; from afar COLOR_FS decides by itself.
  float kind=.47, wall=0.;
  if(uTexel<.6&&(uSeaOn<=0.||coarse+fine>level)){ vec3 gt=g-n*dot(g,n); float st=1.-1./sqrt(1.+dot(gt,gt)); vec2 mt2=mottle(P); float tone=(gr.b-.5)*1.3+mt2.y*.22, bare=uPlants>0.||life.g>0.?0.:1.;
    float rocky=clamp(smoothstep(.10,.34,st+mt2.x*.10)+mt*.18+smoothstep(.1,.6,mt2.x+tone)*.22*bare,0.,1.), sandy=smoothstep(.36,.62,sand*.80+mt2.x*.42+tone*.45)*(1.-smoothstep(.12,.40,st));
    kind=mix(mix(.47,0.,sandy),1.,rocky*(1.-.6*sandy)); wall=smoothstep(.20,.36,st); kind=mix(kind,1.,smoothstep(.10,.20,st)); }
  /*@height.end*/
  if(uSeaOn<=0.||coarse+fine>level) rockM=kind*.75+wall*.25;   // the bed of the sea keeps its own
  oH=vec4(coarse,fine,level,keep);
  oA=vec4(life.rgb,sand);
  oB=vec4(keep,rockM,clamp(cav*.5+.5,0.,1.),tint);
  oC=vec4(gr.g,gr.b,mt,hMap);
}`;
const COLOR_FS = HEAD + NOISE + PLACE + MAP + `
uniform sampler2D uSeen; uniform ivec2 uBaseC; uniform vec2 uFracC; uniform float uMeasured;
uniform sampler2D uH,uA,uB,uC; uniform float uTexel,uBase; uniform vec2 uTemp; uniform float uLapse,uEarth,uSeaOn,uSeaIce,uSnow,uPlants,uAirless,uG,uTreeM,uBare;
uniform vec3 uSoil,uRock,uSand,uLeaf,uHerb,uSea; uniform ivec3 uCell[${OCT}]; uniform vec3 uFrac[${OCT}]; uniform uint uSeed;
layout(location=0) out float oHeight; layout(location=1) out vec4 oNormal; layout(location=2) out vec4 oColor; layout(location=3) out float oKeep;
vec2 hAt(ivec2 p){ return texelFetch(uH,clamp(p,ivec2(0),ivec2(${TEX - 1})),0).rg; }
mat3 rot(int k){ int m=k%3; return m==0?mat3(.8,.6,0,-.6,.8,0,0,0,1):m==1?mat3(1,0,0,0,.8,.6,0,-.6,.8):mat3(.6,0,.8,0,1,0,-.8,0,.6); }
// The long waves over a small tile, counted from the tile's own level: a float knows a height of kilometres to a
// quarter of a millimetre, so they are a parabola through nine points. Neighbours share the points of their edge.
vec3 longWaves(ivec2 p){ vec2 q=vec2(p-${EDGE})/${INNER / 2}.; vec3 r=vec3(0);
  vec3 x=vec3((q.x-1.)*(q.x-2.)*.5,q.x*(2.-q.x),q.x*(q.x-1.)*.5), y=vec3((q.y-1.)*(q.y-2.)*.5,q.y*(2.-q.y),q.y*(q.y-1.)*.5), dx=vec3(q.x-1.5,2.-2.*q.x,q.x-.5)/${INNER / 2}., dy=vec3(q.y-1.5,2.-2.*q.y,q.y-.5)/${INNER / 2}.;
  for(int j=0;j<3;j++) for(int i=0;i<3;i++){ float h=texelFetch(uH,ivec2(i,j)*${INNER / 2}+${EDGE},0).r-uBase; r+=h*vec3(x[i]*y[j],dx[i]*y[j],x[i]*dy[j]); } return r; }
float oct(int k,vec3 P,uint s){ float lam=${L0}./exp2(float(k)); if(lam<uTexel*2.) return 0.; return noised(uCell[k],uFrac[k]+rot(k)*P/lam,uSeed+s).x*smoothstep(2.,4.,lam/uTexel); }
/*@color.head*/
void main(){
  ivec2 p=ivec2(gl_FragCoord.xy); vec2 t=(gl_FragCoord.xy-.5-${EDGE}.)/${INNER}.;
  vec2 c=hAt(p); float h=c.x+c.y;
  float wl=texelFetch(uH,clamp(p,ivec2(0),ivec2(${TEX - 1})),0).b; bool water=uSeaOn>0.&&h<=wl/*SEA:wet*/;
  // Slopes: the long waves over a stencil wide enough for float heights, the short ones pixel by pixel.
  int s=int(clamp(.4/uTexel,1.,48.));
  ivec2 xa=max(p-ivec2(s,0),ivec2(0)), xb=min(p+ivec2(s,0),ivec2(${TEX - 1})), ya=max(p-ivec2(0,s),ivec2(0)), yb=min(p+ivec2(0,s),ivec2(${TEX - 1}));
  float hx=(hAt(xb).x-hAt(xa).x)/float(xb.x-xa.x), hy=(hAt(yb).x-hAt(ya).x)/float(yb.y-ya.y);
  float level=c.x-uBase; if(uTexel*${INNER}.<3.){ vec3 l=longWaves(p); level=l.x; hx=l.y; hy=l.z; }
  float hill=1.-1./sqrt(1.+(hx*hx+hy*hy)/(uTexel*uTexel));   // how steep the land is without the crowns on it
  hx+=(hAt(p+ivec2(1,0)).y-hAt(p-ivec2(1,0)).y)*.5; hy+=(hAt(p+ivec2(0,1)).y-hAt(p-ivec2(0,1)).y)*.5;
  { float ex=1.+1.3*smoothstep(400.,9000.,uTexel)+uAirless*.8*smoothstep(400.,9000.,uTexel); hx*=ex; hy*=ex; }   // shaded relief: seen from space, heights are drawn steeper, as on a map
  vec3 n,m; vec3 o=offs(t,n); vec3 ou=offs(t+vec2(1./${INNER}.,0),m), ov=offs(t+vec2(0,1./${INNER}.),m);
  vec3 du=(ou-o)*uR+n*hx, dv=(ov-o)*uR+n*hy; vec3 N=normalize(cross(du,dv)); if(dot(N,n)<0.) N=-N;
  float lap=(hAt(p+ivec2(1,0)).x+hAt(p-ivec2(1,0)).x+hAt(p+ivec2(0,1)).x+hAt(p-ivec2(0,1)).x-4.*c.x)*smoothstep(.02,.2,uTexel)+   // finer than that they are only the last digits of a float
    (hAt(p+ivec2(1,0)).y+hAt(p-ivec2(1,0)).y+hAt(p+ivec2(0,1)).y+hAt(p-ivec2(0,1)).y-4.*c.y);
  float curv=clamp(-lap/uTexel*2.2,-1.,1.);
  vec4 A=texelFetch(uA,p,0),B=texelFetch(uB,p,0),C=texelFetch(uC,p,0);
  vec3 P=o*uR; float up=dot(N,n), steep=1.-up;
  float n1=oct(4,P,31u)+.5*oct(5,P,32u)+.3*oct(6,P,33u), n2=oct(8,P,34u)+.6*oct(9,P,35u)+.4*oct(10,P,36u), n3=oct(12,P,37u)+.7*oct(13,P,38u)+.5*oct(14,P,39u), n4=oct(16,P,40u)+.7*oct(18,P,41u);
  float n0=oct(0,P,28u)+.7*oct(1,P,29u)+.6*oct(2,P,30u)+.5*oct(3,P,31u);
  float mott=n0*.30+n1*.30+n2*.32+n3*.28, tone=(C.y-.5)*1.3+n0*.22;
  vec3 col; float mat=.5, grown=0., keep=0.;                                 // what stands here: 1 a tree, .67 and .33 thick and thin grass
  float hbase=C.w;
  float temp=mix(uTemp.x,uTemp.y,C.x)-uLapse*max(h-max(hbase,0.),-3000.)/1000.;
  // Snow on the Earth lies as low as it does: annual mean by latitude (North 1975), 9 C of summer above it, warmer over high plateaus.
  if(uEarth>0.) temp=min(temp,23.9-28.6*(1.5*n.y*n.y-.5)+(1.6*max(hbase,0.)-6.5*max(h,0.))/1000.);
  /*SEA:color*/if(water){
    float dep=wl-h; vec3 k=vec3(.34,.055,.022)*1.0;                                     // clear water absorbs red first
    vec3 bed=mix(uSand,uSoil,.35)*.8; col=uSea+(bed-uSea)*exp(-k*2.*dep)*exp(-dep*.03);
    mat=0.; float ice=smoothstep(.3,.6,A.b*uSeaIce+mott*.2), cover=ice; col=mix(col,vec3(.74,.785,.83),ice); mat=step(.4,ice);   // ice.js draws the floes over this
    N=n;
    /*@color.water*/
  } else {
    // Bare ground: soil on the flats, rock on slopes and crests, loose sand in its fields.
    float rocky=clamp(smoothstep(.10,.34,steep+mott*.10+max(curv,0.)*.05)+C.z*.18+smoothstep(.1,.6,mott+tone)*.22*uBare,0.,1.);
    float sandy=smoothstep(.36,.62,A.a*.80+mott*.42+tone*.45)*(1.-smoothstep(.12,.40,steep));
    float kind=min(B.y/.75,1.), wall=max(B.y*4.-3.,0.), told=smoothstep(.55,.25,uTexel); rocky=mix(rocky,max(kind-.47,0.)/.53,told); sandy=mix(sandy,max(1.-kind/.47,0.),told);
    vec3 sandC=mix(uSand,uSoil,.35*uBare), soil=uSoil*(1.+tone*mix(.75,1.05,uBare)+mott*.48+n4*.14), rock=uRock*(1.+tone*.45+mott*.34+n4*.20);
    float bed=sin((h+n1*90.+n2*22.)/19.)*.5+.5; rock*=mix(1.,.80+.4*bed,smoothstep(.16,.42,steep)*(uEarth>0.?.15:.6));   // beds of rock on cliffs
    mat=mix(mix(.60,.44,sandy),.78,rocky*(1.-.6*sandy))+.055*wall*told; col=mix(soil,rock,rocky); col=mix(col,sandC*(1.+mott*.24+tone*.22+n4*.08),sandy);
    if(uSeaOn>0.){ float beach=smoothstep(4.5,1.2,h-wl+n2*2.)*smoothstep(.22,.05,steep)*(1.-.55*max(A.r,A.g)); col=mix(col,mix(uSand,vec3(.36,.32,.25),.4)*mix(.62,1.05,smoothstep(.2,2.,h-wl)),beach*.85); A.rg*=1.-beach; }
    if(uMeasured>0.){ // the colour a spacecraft saw; below its pixels the drawn ground gives the pattern
      vec2 z=vec2(textureSize(uSeen,0)), dm=mapAt(o,n), f=uFracC+dm*z; float px=uR*6.2831853/z.x, lod=log2(uTexel/px)+.4;
      vec3 seen=lod>0.?textureLod(uSeen,(vec2(uBaseC)+f+.5)/z,lod).rgb:cubic(uSeen,uBaseC,f).rgb; seen*=seen;
      const vec3 Y=vec3(.3,.59,.11); float near=smoothstep(8000.,200.,uTexel), k=dot(col,Y)/dot(uSoil,Y);
      col=mix(seen,mix(seen,col*dot(seen,Y)/max(dot(col,Y),.01),.3*near)*clamp(k,.45,1.7),mix(.12,.8,near)); }
    // Life: herbs between the stones, crowns above them.
    float dry=smoothstep(.85,.15,A.g+mott*.45+tone*.3);
    dry=max(dry,.85*smoothstep(12.,21.,temp+mott*3.)*smoothstep(.34,.04,A.r+mott*.10));                // hot open country is straw most of the year
    float herb=clamp(A.g*1.2+(mott*.62+tone*.3)*(1.-A.g*.5),0.,1.)*smoothstep(.46,.20,steep)*(1.-rocky*.8)*uPlants;
    vec3 grass=mix(mix(uHerb,uSoil,.24)+.006,mix(uHerb,uSoil,.70)*1.15,dry)*(1.+n3*.28+n4*.34+tone*.25);
    col=mix(col,grass,herb*.93);
    /*@color.land*/
    // Snow and glaciers.
    float ice=A.b; ice=clamp(ice+mix(1.2,4.,C.z)*ice*(1.-ice)*clamp((h-max(hbase,0.))/900.,-.5,.6),0.,1.);   // where the map says partly, the heights have it
    float wide=smoothstep(150.,3000.,uTexel);                     // a pixel of kilometres holds both snow and ground
    float thaw=max(mix(2.6,.7,C.z),2.6*wide), cold=smoothstep(-1.3+thaw,-1.3-thaw,temp+n1*1.6+n2*1.1+n3*.9+n4*.7+curv*1.5-(1.-up)*4.)*uSnow*(1.-A.a);
    float herbs=herb*(1.-sandy); float snow=clamp(max(smoothstep(.38-.20*wide,.56+.24*wide,ice+n1*.16+n2*.10+n3*.07-max(curv,0.)*.10),cold),0.,1.)*smoothstep(mix(.42,.62,ice),mix(.24,.40,ice),steep+n3*.03);
    col=mix(col,vec3(.74,.785,.83)*(1.+n2*.05+n4*.03),snow); mat=mix(mat,1.,step(.5,snow));
    keep=snow>.4?0.:B.x; grown=snow>.4?0.:herbs>.6?.67:herbs>.25?.33:0.;
    col*=1.+curv*mix(.22,.05,snow)+(B.z-.5)*mix(.75,.10,snow);
  }
  /*@color.end*/
  oHeight=water?wl-uBase:level+c.y; { vec2 q=gl_FragCoord.xy; N+=(fract(52.9829189*fract(vec3(dot(q,vec2(.06711056,.00583715)),dot(q+47.,vec2(.00583715,.06711056)),dot(q+91.,vec2(.0531,.0397)))))-.5)/512.; }   // ten bits a side: under a low light their steps drew a weave
  oNormal=vec4(N*.5+.5,grown); oColor=vec4(sqrt(clamp(col,0.002,1.)),mat); oKeep=keep;
}`;
const Lamp = window.GenesisLamp, TORCH = Lamp ? Lamp.GLSL : `
const vec3 uTorch=vec3(0); float torchBeam(vec3 p){ return 0.; } vec3 torchOn(vec3 p,vec3 n,vec3 alb){ return vec3(0); } vec3 torchShine(vec3 p,vec3 n,float sharp){ return vec3(0); }
`;   // the searchlight, when the page has lamp.js
const LIGHT = TORCH + `
uniform float uRg,uRt,uHr,uHm; uniform vec3 uBr,uBms,uBme,uBo; uniform vec3 uSunE;
uniform sampler2D uTrans,uMulti;
vec2 hit(vec3 o,vec3 d,float r){ float b=dot(o,d), c=(length(o)-r)*(length(o)+r), q=b*b-c; if(q<0.) return vec2(1e30,-1e30); q=sqrt(q); return vec2(-b-q,-b+q); }
vec3 dens(float a){ return vec3(exp(-max(a,0.)/uHr),exp(-max(a,0.)/uHm),max(0.,1.-abs(a-3.1*uHr)/(1.9*uHr))); }
vec3 transAt(float r,float mu){ float x=clamp((r-uRg)/(uRt-uRg),0.,1.); return texture(uTrans,vec2(mu*.5+.5<0.?0.:(.5+.5*sign(mu)*sqrt(abs(mu))),sqrt(x))).rgb; }
vec3 multiAt(float r,float mu){ return texture(uMulti,vec2(mu*.5+.5,clamp((r-uRg)/(uRt-uRg),0.,1.))).rgb; }
float phR(float c){ return .0596831*(1.+c*c); }
float phM(float c){ const float g=.78; float k=1.+g*g-2.*g*c; return .0795775*((1.-g*g)/(k*sqrt(k))*.9+.1); }`;
const QUAD_VS = HEAD + `out vec2 vUv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); vUv=p; gl_Position=vec4(p*2.-1.,0,1); }`;
const TRANS_FS = HEAD + LIGHT + `in vec2 vUv; out vec4 o; void main(){ float r=uRg+vUv.y*vUv.y*(uRt-uRg), q=vUv.x*2.-1., mu=sign(q)*q*q; vec3 p=vec3(0,r,0), d=vec3(sqrt(1.-mu*mu),mu,0);
  if(hit(p,d,uRg).x>0.&&hit(p,d,uRg).x<1e29){ o=vec4(0,0,0,1); return; } float e=hit(p,d,uRt).y; vec3 t=vec3(0); for(int i=0;i<48;i++){ vec3 x=p+d*e*(float(i)+.5)/48.; t+=dens(length(x)-uRg); } t*=e/48.;
  o=vec4(exp(-(uBr*t.x+uBme*t.y+uBo*t.z)),1); }`;
const MULTI_FS = HEAD + LIGHT + `in vec2 vUv; out vec4 o; void main(){ float mu=vUv.x*2.-1., r=uRg+max(vUv.y,.002)*(uRt-uRg); vec3 s=vec3(sqrt(max(0.,1.-mu*mu)),mu,0), L=vec3(0),F=vec3(0);
  for(int i=0;i<48;i++){ float z=1.-(2.*float(i)+1.)/48., a=float(i)*2.39996; vec3 d=vec3(sqrt(1.-z*z)*cos(a),z,sqrt(1.-z*z)*sin(a)), p=vec3(0,r,0); float g=hit(p,d,uRg).x, e=g>0.&&g<1e29?g:hit(p,d,uRt).y; bool gr=g>0.&&g<1e29; vec3 T=vec3(1);
    for(int k=0;k<16;k++){ vec3 x=p+d*e*(float(k)+.5)/16.; float rr=length(x); vec3 q=dens(rr-uRg); vec3 sc=uBr*q.x+uBms*q.y, ex=uBr*q.x+uBme*q.y+uBo*q.z, st=exp(-ex*e/16.), in1=(1.-st)/max(ex,vec3(1e-12)); L+=T*sc*in1*transAt(rr,dot(x,s)/rr)*.0795775; F+=T*sc*in1; T*=st; }
    if(gr){ vec3 x=p+d*e; float c=max(dot(normalize(x),s),0.); L+=T*transAt(uRg,c)*c*.25/3.14159; } }
  L/=48.; F/=48.; o=vec4(L/(1.-min(F,vec3(.97)))*1.,1); }`;
const SKYE_FS = HEAD + LIGHT + `in vec2 vUv; out vec4 o; void main(){ float mu=vUv.x*2.-1.; vec3 s=vec3(sqrt(max(0.,1.-mu*mu)),mu,0), p=vec3(0,uRg+2.,0), E=vec3(0);
  for(int i=0;i<64;i++){ float z=sqrt((float(i)+.5)/64.), a=float(i)*2.39996; vec3 d=vec3(sqrt(1.-z*z)*cos(a),z,sqrt(1.-z*z)*sin(a)); float e=hit(p,d,uRt).y; vec3 T=vec3(1),L=vec3(0); float c=dot(d,s);
    for(int k=0;k<20;k++){ float u0=float(k)/20., u1=float(k+1)/20.; u0*=u0; u1*=u1; vec3 x=p+d*e*(u0+u1)*.5; float dt=e*(u1-u0), r=length(x); vec3 q=dens(r-uRg), ex=uBr*q.x+uBme*q.y+uBo*q.z, st=exp(-ex*dt); vec3 S=(uBr*q.x*phR(c)+uBms*q.y*phM(c))*transAt(r,dot(x,s)/r)+(uBr*q.x+uBms*q.y)*multiAt(r,dot(x,s)/r); L+=T*S*(1.-st)/max(ex,vec3(1e-12)); T*=st; }
    E+=L; }
  // Starlight, far brighter than it is beside the star: an eye used to the dark sees the ground at night.
  o=vec4(E/64.*uSunE+vec3(.0022,.0028,.004)*smoothstep(.02,-.14,mu),1); }`;   // in the star's own colour: the sky of a red dwarf is not the blue of ours
const CLOUD = `
uniform sampler2D uCloud; uniform sampler3D uFluff; uniform vec4 uDeck; uniform float uCover; uniform vec4 uClear; uniform float uDrift;   // bottom, top, density per metre, on
vec2 mapUv(vec3 n){ return vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265); }
vec2 coverAt(vec3 n,float lod){ vec2 u=mapUv(n); u.x+=uDrift; return textureLod(uCloud,u,lod).rg; }`;
const MESH_VS = HEAD + PLACE + `
layout(location=0) in vec3 aT; uniform float uBase,uBaseP; uniform sampler2D uTH,uPH; uniform mat4 uVP; uniform vec3 uRel; uniform float uSkirt,uFade; uniform vec3 uPar; uniform float uK,uBed; uniform sampler2D uTB,uPB;
/*@mesh.vertex.head*/
out vec2 vT; out vec3 vP; out vec3 vN;
float tent(sampler2D m,ivec2 i){ float s=0.; for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++) s+=texelFetch(m,i+ivec2(x,y),0).r*float((3-abs(x))*(3-abs(y))); return s/81.; }
float bil(sampler2D m,vec2 q){ q+=${EDGE}.; vec2 f=floor(q); ivec2 i=ivec2(f); q-=f; return mix(mix(texelFetch(m,i,0).r,texelFetch(m,i+ivec2(1,0),0).r,q.x),mix(texelFetch(m,i+ivec2(0,1),0).r,texelFetch(m,i+ivec2(1,1),0).r,q.x),q.y); }
void main(){ vec3 n; vec3 d=offs(aT.xy,n); float h=tent(uTH,ivec2(aT.xy*${INNER}.+.5)+${EDGE});
  if(uFade<1.) h=mix(bil(uPH,(uPar.xy+aT.xy*uPar.z)*${INNER}.)+uBaseP,h,uFade);
  if(uBed>0.){ float b=0., w=0.; ivec2 c=ivec2(aT.xy*${INNER}.+.5)+${EDGE}; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ float k=float((2-abs(x))*(2-abs(y))); b+=min(texelFetch(uTB,c+ivec2(x,y),0).r,0.)*k; } b/=16.;
    if(uFade<1.) b=mix(min(textureLod(uPB,((uPar.xy+aT.xy*uPar.z)*${INNER}.+${EDGE}.5)/${TEX}.,0.).r,0.),b,uFade); h+=b; }                // the bed of the sea
  /*@mesh.vertex*/
  vP=uRel+d*(uR+uBase)+n*h; vT=aT.xy; vN=n; gl_Position=uVP*vec4((vP-n*(aT.z*uSkirt))*uK,1); }   // a skirt is lit as the edge it hangs from`;
const SHADE = `
#ifndef TAPS
#define TAPS 8
#endif
uniform vec3 uSB;                                               // how far a surface may sink before it shades itself, in depth
float shade(vec3 N){ if(uShadowOn<.5) return 1.; float d=length(vP);
  for(int i=0;i<3;i++){ if(i==0&&uSR.x<=0.) continue; vec4 q=uSM[i]*vec4(vP+N*uSR[i]*.0022,1); vec3 c=q.xyz*.5+.5; if(any(lessThan(c,vec3(.02)))||any(greaterThan(c,vec3(.98)))) continue;
    float s=0.; float px=1./float(textureSize(uShadow,0).x); vec2 tx=vec2(px,px*3.); float a=h1(uint(gl_FragCoord.x)*73856093u^uint(gl_FragCoord.y)*19349663u)*6.283; mat2 R=mat2(cos(a),sin(a),-sin(a),cos(a));
    for(int k=0;k<TAPS;k++){ float r=sqrt((float(k)+.5)/float(TAPS))*1.9, t=float(k)*2.39996; vec2 u=c.xy+R*vec2(cos(t),sin(t))*r*tx.x; s+=texture(uShadow,vec3((u.x+float(i))/3.,u.y,c.z-uSB[i])); }
    return s/float(TAPS); }
  return 1.; }
`;
const DEPTH_FS = HEAD + `void main(){}`;
// Into the shadow map: what stands nearer to the sun than the box of a cascade still throws its shadow, from the box's lid.
let serial = 0;
const flat = vs => vs.replace("void main(){", "void place(){") + "\nvoid main(){ place(); gl_Position.z=max(gl_Position.z,-gl_Position.w); }";
const MESH_FS = HEAD + NOISE + LIGHT + CLOUD + `
in vec2 vT; in vec3 vP; in vec3 vN; layout(location=0) out vec4 o;
uniform sampler2D uTN,uTC,uPN,uPC,uSkyE; uniform float uFade; uniform vec3 uPar; uniform vec3 uSun,uCam; uniform float uTime,uAirless,uWaves,uPixel;
uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn; uniform vec4 uGlow; uniform vec3 uAnchorF; uniform float uTopo;
vec3 skyL(vec3 d,vec3 up){ // the sky a wave mirrors: horizon to zenith from the table of sky light
  float m=dot(up,uSun); vec3 e=texture(uSkyE,vec2(m*.5+.5,.5)).rgb/3.14159; float z=max(dot(d,up),0.); return e*mix(2.1,.62,pow(z,.45)); }
${SHADE}
/*@mesh.head*/
void main(){ float seaA=1.;
  vec2 u=(vT*${INNER}.+${EDGE}.+.5)/${TEX}.; vec4 nn=texture(uTN,u), cc=texture(uTC,u);
  if(uFade<1.){ vec2 v=((uPar.xy+vT*uPar.z)*${INNER}.+${EDGE}.+.5)/${TEX}.; nn=mix(texture(uPN,v),nn,uFade); cc=mix(texture(uPC,v),cc,uFade); }
  vec3 up=normalize(vN), N=normalize(nn.xyz*2.-1.), V=normalize(-vP); vec3 alb=cc.rgb*cc.rgb; float mat=cc.a;
  float ao=1., lit=1.; vec3 N0=N;
  /*@mesh.surface*/
  float r=length(vP+uCam), mu=dot(up,uSun); vec3 T=transAt(max(r,uRg+1.),mu); vec3 skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb;
  float cs=1.; if(uDeck.w>0.&&mu>-.05){ vec3 w=vP+uCam; float e=hit(w,uSun,uRg+mix(uDeck.x,uDeck.y,.4)).y; vec2 cv=coverAt(normalize(w+uSun*max(e,0.)),1.); cs=1.-(.72*smoothstep(.38,.85,cv.x)+.06*cv.y)*uCover; }
  float nl=dot(N,uSun), day=smoothstep(-.02,.03,mu+max(r-uRg,0.)/uRg*2.); vec3 L;
  float sh=nl>0.&&day>0.?shade(N0)*lit:0.; vec3 E=uSunE*T*day*cs;
  float water=1.-smoothstep(.12,.38,mat);
  if(water>.5){
#ifdef SEA
/*@mesh.sea*/
#else
    // Sea: roughness grows with the area a pixel covers (Cox & Munk 1954), waves appear when they are wide enough to see.
    float dist=length(vP), pix=dist*uPixel; vec3 wn=vec3(0); vec3 q=vP+uAnchorF; float slope2=.026*uWaves; float used=0.;
    if(uWaves>0.) for(int k=0;k<7;k++){ float lam=220./pow(2.6,float(k)); float w=smoothstep(2.,8.,lam/pix); if(w<=0.) break; vec3 x=q/lam+vec3(.13,.31,.17)*uTime*sqrt(9.8/lam)*.35; vec4 z=noised(ivec3(k*17),x,uint(61+k)); wn+=z.yzw*w*.045; used+=w*.0032; }
    vec3 M=normalize(up-(wn-up*dot(wn,up))*uWaves); float a2=clamp((slope2-used)*2.,.0006,.2); vec3 H=normalize(V+uSun); float nh=max(dot(M,H),1e-3), nv=max(dot(M,V),.03), nls=max(dot(M,uSun),0.);
    float c2=nh*nh, D=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.); float vis=1./(4.*max(nv,.12)*max(nls,.12)+.02);
    float fr=.02+.98*pow(1.-nv,5.)/(1.+14.*a2); vec3 R=reflect(-V,M); R=normalize(R+up*max(0.,-dot(R,up))*1.02);
    L=alb/3.14159*(E*max(mu,0.)*.96+skyE)+min(E*F*D*vis*nls,uSunE*40.)*sh+skyL(R,up)*fr*mix(1.,.8,1.-cs)+torchOn(vP,M,alb)+torchShine(vP,M,90.);
#endif
  } else {
    float k=max(nl,0.); float nv=max(dot(N,V),.02);
    // Airless dust throws light back towards the star (Lommel-Seeliger share, as on the Moon).
    if(uAirless>0.) k=mix(k,2.*k/(k+nv+1e-3)*.72,.6*uAirless);
    float hemi=.5+.5*dot(N,up); vec3 bounce=alb*(E*max(mu,0.)*.5+skyE*.4)*(1.-hemi);
    L=alb/3.14159*(E*k*sh+mix(skyE,vec3(dot(skyE,vec3(.33))),.4)*(3.6+2.4*smoothstep(3.,.05,length(vP)))*mix(.35,1.,hemi)*mix(.72,1.,cs)*ao+bounce*ao+E*max(mu,0.)*vec3(.115,.125,.075)*(1.-sh)*(1.-uAirless)*ao);
    if(mat>.85){ vec3 H=normalize(V+uSun); L+=E*sh*pow(max(dot(N,H),0.),40.)*.05+torchShine(vP,N,40.)*.3; }
    L+=torchOn(vP,N,alb)*mix(.6,1.,ao);
  }
  /*@mesh.light*/
  L+=alb*uGlow.rgb*uGlow.a*mix(.45,1.,.5+.5*dot(N,up))*ao;
#ifdef SEA
  if(seaA<.004) discard;
#endif
  o=vec4(L,seaA);
}`;
// Smooths the edges the mesh and the horizon leave (FXAA, Lottes 2009, the short form).
const EDGE_FS = HEAD + `in vec2 vUv; out vec4 o; uniform sampler2D uColor;
float lum(vec3 c){ return dot(c,vec3(.299,.587,.114)); }
void main(){ ivec2 z=textureSize(uColor,0); vec2 p=1./vec2(z); vec4 own=texture(uColor,vUv); vec3 m=own.rgb;
  if(own.a+texture(uColor,vUv+p*vec2(-2,-2)).a+texture(uColor,vUv+p*vec2(2,-2)).a+texture(uColor,vUv+p*vec2(-2,2)).a+texture(uColor,vUv+p*2.).a<.01){ o=vec4(m,1); return; }   // it made crosses of stars
  float M=lum(m), a=lum(texture(uColor,vUv+p*vec2(-1,-1)).rgb), b=lum(texture(uColor,vUv+p*vec2(1,-1)).rgb), c=lum(texture(uColor,vUv+p*vec2(-1,1)).rgb), d=lum(texture(uColor,vUv+p).rgb);
  float lo=min(M,min(min(a,b),min(c,d))), hi=max(M,max(max(a,b),max(c,d))); if(hi-lo<max(.04,hi*.10)){ o=vec4(m,1); return; }
  vec2 g=vec2(-((a+b)-(c+d)),(a+c)-(b+d)); g=clamp(g/(min(abs(g.x),abs(g.y))+max((a+b+c+d)*.03,.0078)),-8.,8.)*p;
  vec3 A=.5*(texture(uColor,vUv-g/6.).rgb+texture(uColor,vUv+g/6.).rgb), B=A*.5+.25*(texture(uColor,vUv-g*.5).rgb+texture(uColor,vUv+g*.5).rgb); float l=lum(B); o=vec4(l<lo||l>hi?A:B,1); }`;
const FINAL_FS = HEAD + NOISE + LIGHT + CLOUD + `
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
in vec2 vUv; out vec4 o; uniform sampler2D uColor,uDepth,uSkyE,uMilky; uniform mat4 uInv; uniform vec3 uCam,uSun; uniform float uK,uFar,uExposure,uSunR,uOver,uStars,uSteps; uniform vec3 uDeckCol,uFogCol; uniform vec4 uFog; uniform vec2 uRes; uniform float uRocky,uMarks; uniform float uPix,uDither,uVeil,uReach,uNear; uniform vec3 uWhite,uStarCol; uniform float uDazzle; uniform sampler2D uStarFace;
float glare(float R){return max(R,.0075*pow(min(R/.00465,1.),.3));}   // a small Sun dazzles too: its glow shrinks less than its disc
float halo(float x){x=max(x,1.);return (.5*exp(-(x-1.)*2.)+.12*exp(-(x-1.)*.45))*clamp((9.-x)/4.,0.,1.);}   // the line of star.js
float blaze(float x){return halo(x)+.42*pow(max(1.-x,0.),1.4);}   // within the glow of a small Sun the light rises to its disc
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
float fluff(vec3 p,float s){ return texture(uFluff,p/s).r; }
float cloudD(vec3 p,float r,float far,out float hf){ vec3 n=p/r; float a=r-uRg; hf=clamp((a-uDeck.x)/(uDeck.y-uDeck.x),0.,1.); vec2 cv=coverAt(n,far>4e6?.6:0.);
  float c=cv.x; if(uClear.w>0.) c*=smoothstep(uClear.w*.6,uClear.w*2.4,length(p-uClear.xyz)); if(c<.01) return 0.;
  float d1=fluff(p+vec3(0,uDrift*uRg,0),190000.), d2=fluff(p.zxy,53000.); float e=(d1-.5)*.75+(d2-.5)*.55; if(far<3e6) e+=(fluff(p.yzx,15000.)-.5)*.42; if(far<2.5e5) e+=(fluff(p,3900.)-.5)*.30;
  float top=mix(.35,1.,smoothstep(.1,.9,c+e*.4)); float prof=smoothstep(0.,.12,hf)*smoothstep(top,top*.55,hf);
  float q=clamp(c*1.02+e*smoothstep(0.,.3,c)*(.62-.25*c)-.17,0.,1.); return q*q*(.35+.65*q)*mix(1.,.35+1.3*d2*d1*2.,smoothstep(.3,.9,q))*prof*uCover; }
// Clouds from space: a sheet with the smooth cover of the map and eight octaves of torn detail, each turned so that no pattern repeats.
float smoothCover(vec3 n){ vec2 z=vec2(textureSize(uCloud,0)), u=mapUv(n)*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w), hx=vec2(x.y/gx.x-.5,x.w/gx.y+1.5), hy=vec2(y.y/gy.x-.5,y.w/gy.y+1.5);
  vec4 c=vec4(b+vec2(hx.x,hy.x),b+vec2(hx.y,hy.y)); vec4 t=vec4((c.xy)/z,(c.zw)/z); return (textureLod(uCloud,t.xy,0.).r*gx.x+textureLod(uCloud,t.zy,0.).r*gx.y)*gy.x+(textureLod(uCloud,t.xw,0.).r*gx.x+textureLod(uCloud,t.zw,0.).r*gx.y)*gy.y; }
float sheet(vec3 p,float c,float foot,int oct){ float s=1.7e6, a=.5, e=0.; vec3 q=p; const mat3 M=mat3(.36,.48,-.8,-.8,.6,0,.48,.64,.6);
  for(int k=0;k<oct;k++){ float w=smoothstep(1.2,4.,s*.125/foot); if(w<=0.) break; vec2 v=textureLod(uFluff,q/s,0.).rg-.5; e+=a*w*mix(v.g*1.5,v.r*1.25+v.g*.5,smoothstep(1.,4.,float(k))); q=M*(q+vec3(v.g,-v.r,v.g*.6)*s*(k<1?.055:.022)); s*=.46; a*=.66; }
  float x=max((c-.55)*1.8+e*1.3,0.); return 34.*x*x; }   // optical depth
// Stars are points of the screen, not of the sky: a bright one is a little wider. The Milky Way is the sky of Gaia (milkyway.jpg,
// tools/world/sky.py); it shows only from the ground at night: an exposure for a sunlit planet does not catch it.
vec3 stars(vec3 d){ vec3 c=vec3(0); for(int k=0;k<3;k++){ float s=k==0?26.:k==1?70.:170.; vec3 q=d*s; ivec3 i=ivec3(floor(q)); uint h=hsh(i,uint(400+k)); float m=h1(h); if(m<.72) continue; vec3 r=h3(h), z=normalize(vec3(i)+.25+.5*r), u=z*s-vec3(i); float g=3.5*s*uPix; if(min(u.x,min(u.y,u.z))<g||max(u.x,max(u.y,u.z))>1.-g) continue;   // whole within its cell, or it would be cut
    float b=(k==0?.9:k==1?.16:.035)*exp2(3.4*pow((m-.72)/.28,5.)-1.2), e=length(z-d)/max(uPix,1e-5), w=1.+.35*smoothstep(.5,4.,b); c+=b*3.8/max(uExposure,2.2)*exp(-e*e*.95/(w*w))*mix(vec3(1.,.76,.56),vec3(.68,.82,1.2),r.y*r.y*(3.-2.*r.y)); }
  float dim=(uStars-.75)*4.; if(dim>0.){ vec3 n=vec3(.4206,.7811,-.4607), x=normalize(vec3(.78,-.42,0.)), y=cross(n,x); float g=dot(d,n); vec3 m=textureLod(uMilky,vec2(.5-atan(dot(d,y),dot(d,x))*.159154943,.5-asin(clamp(g,-1.,1.))*.318309886),0.).rgb; c+=dim*.02*m*m*mix(vec3(1.),m,.2); } return c; }
void main(){
  float z=texture(uDepth,vUv).r; vec3 d=normalize((uInv*vec4(vUv*2.-1.,-1.,1.)).xyz); bool sky=z>=1.;   // from the near plane: at the far one w is lost in rounding a hand above the ground, and the picture went black
  float tEnd=1e30; vec3 L=vec3(0);
  if(!sky){ vec4 p=uInv*vec4(vUv*2.-1.,z*2.-1.,1.); tEnd=length(p.xyz)/max(p.w,1e-12)/uK; L=texture(uColor,vUv).rgb; }
  vec3 cam=uCam; float rc=length(cam); vec2 at=hit(cam,d,uRt); float c=dot(d,uSun);
  bool deck=uOver>0.; float g=hit(cam,d,uRg).x; if(sky&&g>0.&&g<1e29&&uRocky>0.) { tEnd=g; }
  vec3 T=vec3(1), S=vec3(0), Sw=vec3(0);
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy+uDither,vec2(.06711056,.00583715))));
  if(deck){ // a planet-wide deck: its top is what space sees; under it only its glow
    float rd=uRg+uDeck.y; vec2 h=hit(cam,d,rd);
    if(rc>rd){ if(h.x>0.&&h.x<1e29&&h.x<tEnd){ vec3 x=cam+d*h.x, n=normalize(x); vec2 cv=coverAt(n,0.); float w=(cv.x-.5), y=(cv.y-.5); float e=(fluff(x,210000.)-.5)*.5+(fluff(x.zxy,60000.)-.5)*.4+(fluff(x.yzx,17000.)-.5)*.25;
        float mu=dot(n,uSun), nv=max(-dot(d,n),.05), l=max(mu+.04,0.)/1.04; vec3 col=uDeckCol*(1.+vec3(.10,.17,.42)*w+vec3(.03,.05,.12)*y+e*.035);
        if(uMarks>0.){ // sulfuric clouds that race around the planet in days: dark arms open away from the equator, streaks trail behind, a pale collar at the poles
          float la=asin(clamp(n.y,-1.,1.)), al=sqrt(la*la+.006), a=2.1*al; vec3 q=vec3(n.x*cos(a)-n.z*sin(a),n.y,n.x*sin(a)+n.z*cos(a));
          vec3 st=vec3(q.x,q.y*3.4,q.z)*uRg; float s1=fluff(st,5.2e6), s2=fluff(st.zxy,1.9e6), s3=fluff(st.yzx,7.e5); float body=1.-smoothstep(.70,1.12,al);
          float arm=smoothstep(-.35,.95,q.x/max(length(q.xz),.01)+(s1-.5)*1.5), dark=clamp((arm*.95+(s1-.5)*.6+(s2-.5)*.45+(s3-.5)*.3)*body,0.,1.);
          col*=(1.-vec3(.13,.18,.29)*dark)*(1.+.07*smoothstep(.75,1.15,al)); }
        L=col/3.14159*uSunE*l*mix(1.,1.7*nv/(nv+l+.05),.45)+torchOn(d*h.x,n,col); tEnd=h.x; sky=false; } }
    else { float t=min(tEnd,h.y); vec3 a=vec3(1)-exp(-uFogCol*0.-vec3(uFog.w)*t); vec3 up=cam/rc; vec3 gl=uFog.rgb*(sky?mix(1.,1.35,max(dot(d,up),0.)):1.)*max(.03,smoothstep(-.25,.5,dot(up,uSun))); if(sky) L=gl; else L=mix(L,gl,a); o=vec4(L,1); sky=false; at=vec2(1e30,-1e30); }
  }
  float t0=max(at.x,0.), t1=min(at.y,tEnd);
  if(t1>t0){
    // Clouds first: where they are and how they are lit, then the air in front of and behind them.
    float tc=0., Tc=1.; vec3 Sc=vec3(0);
    if(uDeck.w>0.&&!deck){ vec2 a=hit(cam,d,uRg+uDeck.y), b=hit(cam,d,uRg+uDeck.x); float s0=max(a.x,0.), s1=min(a.y,tEnd); if(b.x<1e29){ if(rc>uRg+uDeck.x&&b.x>0.) s1=min(s1,b.x); else if(rc<=uRg+uDeck.x) s0=max(s0,b.y); }
      s1=min(s1,s0+6e5);
      float wide=smoothstep(5e4,1.3e5,rc-uRg);
      if(wide<1.&&s1>s0){ float N=uSteps; float dt=(s1-s0)/N, wsum=0.; vec3 up=normalize(cam+d*s0); float ph=mix(phM(c)*1.0,.0795775,.55)*1.6+.02;
        for(float i=0.;i<N;i++){ float t=s0+(i+mix(jit,.5,smoothstep(8e5,3e6,rc-uRg)))*dt; vec3 p=cam+d*t; float r=length(p), hf; float ds=cloudD(p,r,rc-uRg+t*.2,hf); if(ds<=.003) continue; float ext=ds*uDeck.z;
          vec3 n=p/r; float mu=dot(n,uSun); float od=0.; float st=(uDeck.y-uDeck.x)*.35/max(mu,.22), hh; for(int k=1;k<=3;k++) od+=cloudD(p+uSun*st*(float(k)-.4),length(p+uSun*st*(float(k)-.4)),1e7,hh); od*=st*uDeck.z;
          vec3 Ts=transAt(r,mu)*smoothstep(-.12,-.02,mu); vec3 light=uSunE*Ts*(exp(-od)*ph*2.6+exp(-od*.22)*.115+.022)*(mix(.72,1.,1.-exp(-ext*600.)));
          light*=.85+.55*smoothstep(0.,.5,ds); light+=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb/3.14159*(.35+.45*hf); if(uTorch.x>0.) light+=uTorch*torchBeam(d*t)*.22;
          float a=1.-exp(-ext*dt); Sc+=Tc*a*light; tc+=Tc*a*t; wsum+=Tc*a; Tc*=1.-a; if(Tc<.01) break; }
        if(wsum>0.) tc/=wsum; }
      if(wide>0.){ float lie=uRg+mix(uDeck.x,uDeck.y,.6), t=hit(cam,d,lie).x, over=0.; if(tEnd<1e29&&t>tEnd){ t=tEnd; over=length(cam+d*t)-lie; }   // land above the clouds is not cut out of them: they thin out up its slopes
        if(t>0.&&t<1e29&&t<=tEnd){ vec3 x=cam+d*t, n=normalize(x); float mu=dot(n,uSun), nv=max(-dot(n,d),.03), foot=t*uPix/sqrt(nv), cv=smoothCover(n); if(uClear.w>0.) cv*=smoothstep(uClear.w*.6,uClear.w*2.4,length(x-uClear.xyz)); cv*=uCover*smoothstep(9000.,300.,over);
          float od=sheet(x,cv,foot,8); vec3 side=uSun-n*mu; float rise=od-sheet(x+side*9000.,cv,max(foot,3000.),6);   // what stands between this place and the star
          float R=od*.32/(1.+od*.32), l=max(mu+.03,0.)/1.03; vec3 light=uSunE*transAt(length(x),mu)*smoothstep(-.1,.02,mu)*(l*(1.+.42*rise/(abs(rise)+6.)*(1.-.5*l))+.03)/3.14159+texture(uSkyE,vec2(mu*.5+.5,.5)).rgb/3.14159*.5+torchOn(d*t,n,vec3(1));
          float a=R*mix(1.,1.25,1.-nv); a=min(a,.985); float t2=1.-a; vec3 S2=light*a*(.55+.75*od/(od+9.)); Sc=mix(Sc,S2,wide); Tc=mix(Tc,t2,wide); tc=mix(tc>0.?tc:t,t,wide); } else if(wide>=1.) { Sc=vec3(0); Tc=1.; } }
      vec2 h=hit(cam,d,uRg+uDeck.y*1.55); float tt=h.x>0.&&h.x<1e29?h.x:h.y; if(tt>0.&&tt<tEnd&&h.y>0.){ vec3 p=cam+d*tt, n=normalize(p); float ci=coverAt(n,0.).y; float e=texture(uFluff,p*vec3(1,2.5,1)/9e5).g*.7+texture(uFluff,p.yzx*vec3(1,1,3.)/2.7e5).g*.5; ci=smoothstep(.12,1.1,ci*(.35+1.1*e))*uCover; if(uClear.w>0.) ci*=smoothstep(uClear.w*.6,uClear.w*3.,length(p-uClear.xyz)); float mu=dot(n,uSun);
        ci*=min(1.,.35/max(abs(dot(d,n)),.2)+.4); float a=ci*.42; vec3 l=uSunE*transAt(length(p),mu)*smoothstep(-.1,.0,mu)*.20; if(rc>uRg+uDeck.y*1.5){ Sc=l*a+Sc*(1.-a); tc=mix(tc,tt,a); } else Sc+=Tc*l*a; Tc*=1.-a; } }
    float n=18., e=t1-t0; vec3 St=vec3(0); float low=rc<uRt?1.:0.; bool did=false; if(tc<=0.) tc=1e30;
    for(float i=0.;i<n;i++){ float u0=i/n,u1=(i+1.)/n; if(low>0.){ u0*=u0; u1*=u1; } float t=t0+e*mix(u0,u1,.5+.35*(jit-.5)), dt=e*(u1-u0);
      if(!did&&t>tc){ Sw+=T*Sc; T*=Tc; did=true; }
      vec3 x=cam+d*t; float r=length(x), mu=dot(x,uSun)/r; vec3 q=dens(r-uRg), ex=uBr*q.x+uBme*q.y+uBo*q.z, st=exp(-ex*dt); vec3 s=(uBr*q.x*phR(c)+uBms*q.y*phM(c))*transAt(r,mu)+(uBr*q.x+uBms*q.y)*multiAt(r,mu); S+=T*s*uSunE*(1.-st)/max(ex,vec3(1e-12)); T*=st; }
    if(!did){ Sw+=T*Sc; T*=Tc; }
  }
  if(sky) L+=stars(d)*uStars*uDazzle*(1.-smoothstep(0.,.02,max(S.r+Sw.r,max(S.g+Sw.g,S.b+Sw.b))));
  float cut=sky?0.:(1.-uVeil)*exp(-tEnd/uReach); L=L*pow(max(T,vec3(1e-4)),vec3(1.-cut*.6))+S*(1.-cut)+Sw*mix(.72,.46,smoothstep(2e4,2e5,rc-uRg)); L*=uWhite; L*=uExposure; L*=1.+1.2*uNear*exp(-dot(L,vec3(.2126,.7152,.0722))*9.); L=aces(L); L=mix(L,L*L*(3.-2.*L),.4-.45*uNear); { float y=dot(L,vec3(.2126,.7152,.0722)); L=clamp(mix(vec3(y),L,1.16-.2*uNear),0.,1.); } L=pow(L,vec3(1./2.2));
  // The star as star.js draws it on the page: over the finished picture, in screen colours, reddened by the air in front.
  if(sky&&!(g>0.&&g<1e29)){ float R=max(uSunR,uPix*1.3), G=glare(uSunR), a=2.*asin(min(length(d-uSun)*.5,1.)); vec3 air=pow(clamp(T,0.,1.),vec3(1./2.2));
    vec3 X=normalize(cross(abs(uSun.y)>.9?vec3(1,0,0):vec3(0,1,0),uSun)), Y=cross(uSun,X); vec2 w=vec2(dot(d,X),dot(d,Y))/R; vec3 f=texture(uStarFace,w*.5+.5).rgb;
    L=1.-(1.-L)*(1.-uStarCol*air*blaze(a/G)*.9); L=mix(L,max(L,f*air),clamp((R-a)/uPix+.5,0.,1.)); }
  L+=(jit-.5)/255.*1.4; o=vec4(L,sky?0.:1.);   // the last pass leaves open sky alone
}`;

/* ---------- small helpers --------------------------------------------------------------------------- */
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], add = (a, b, s = 1) => [a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const len = a => Math.hypot(a[0], a[1], a[2]), unit = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const mulS = (a, s) => [a[0] * s, a[1] * s, a[2] * s], clamp = (v, a, b) => Math.min(b, Math.max(a, v)), mix = (a, b, t) => a + (b - a) * t;
const smooth = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const bend = a => Math.atan2(Math.sin(a), Math.cos(a));   // an angle the short way round
const dirOf = (lat, lon) => { const a = lat * TAU / 360, o = lon * TAU / 360; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
const latOf = d => Math.asin(clamp(d[1] / len(d), -1, 1)) * 360 / TAU, lonOf = d => Math.atan2(-d[2], d[0]) * 360 / TAU;
const rotate = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), q = cross(k, v), d = dot(k, v) * (1 - c); return [v[0] * c + q[0] * s + k[0] * d, v[1] * c + q[1] * s + k[1] * d, v[2] * c + q[2] * s + k[2] * d]; };
const ROT = [[[.8, .6, 0], [-.6, .8, 0], [0, 0, 1]], [[1, 0, 0], [0, .8, .6], [0, -.6, .8]], [[.6, 0, .8], [0, 1, 0], [-.8, 0, .6]]];   // columns, as in GLSL
// The derivative of noised() in the shader, in doubles.
function slopeOf(x, s) {
  const c = x.map(Math.floor), w = x.map((v, i) => v - c[i]), u = w.map(v => v * v * v * (v * (v * 6 - 15) + 10)), du = w.map(v => 30 * v * v * (v * (v - 2) + 1)), out = [0, 0, 0];
  for (let n = 0; n < 8; n++) { const o = [n & 1, n >> 1 & 1, n >> 2]; let h = Math.imul(s, 0x9E3779B1); h = Math.imul(h ^ c[0] + o[0], 0x85EBCA77); h ^= h >>> 15; h = Math.imul(h ^ c[1] + o[1], 0xC2B2AE3D); h ^= h >>> 13; h = Math.imul(h ^ c[2] + o[2], 0x27D4EB2F); h ^= h >>> 16; h = Math.imul(h, 0x165667B1) ^ h >>> 11;
    const g = [h & 1023, h >>> 10 & 1023, h >>> 20 & 1023].map(v => v / 1023 * 2 - 1), v = g[0] * (w[0] - o[0]) + g[1] * (w[1] - o[1]) + g[2] * (w[2] - o[2]), f = o.map((b, i) => b ? u[i] : 1 - u[i]), e = o.map((b, i) => b ? du[i] : -du[i]);
    out[0] += g[0] * f[0] * f[1] * f[2] + v * e[0] * f[1] * f[2]; out[1] += g[1] * f[0] * f[1] * f[2] + v * f[0] * e[1] * f[2]; out[2] += g[2] * f[0] * f[1] * f[2] + v * f[0] * f[1] * e[2]; }
  return out.map(v => v * 1.5);
}
const rotK = (k, p) => { const m = ROT[k % 3]; return [0, 1, 2].map(i => m[0][i] * p[0] + m[1][i] * p[1] + m[2][i] * p[2]); };
function mul(a, b) { const o = new Array(16).fill(0); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) for (let k = 0; k < 4; k++) o[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k]; return o; }
function invert(m) { // general 4x4
  const a = [...m], o = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1];
  for (let c = 0; c < 4; c++) { let p = c; for (let r = c; r < 4; r++) if (Math.abs(a[c * 4 + r]) > Math.abs(a[c * 4 + p])) p = r;
    for (let k = 0; k < 4; k++) { [a[k * 4 + c], a[k * 4 + p]] = [a[k * 4 + p], a[k * 4 + c]]; [o[k * 4 + c], o[k * 4 + p]] = [o[k * 4 + p], o[k * 4 + c]]; }
    const d = a[c * 4 + c]; for (let k = 0; k < 4; k++) { a[k * 4 + c] /= d; o[k * 4 + c] /= d; }
    for (let r = 0; r < 4; r++) if (r !== c) { const f = a[c * 4 + r]; for (let k = 0; k < 4; k++) { a[k * 4 + r] -= f * a[k * 4 + c]; o[k * 4 + r] -= f * o[k * 4 + c]; } } }
  return o; }
const FACES = [[[1, 0, 0], [0, 0, -1], [0, 1, 0]], [[-1, 0, 0], [0, 0, 1], [0, 1, 0]], [[0, 1, 0], [1, 0, 0], [0, 0, -1]], [[0, -1, 0], [1, 0, 0], [0, 0, 1]], [[0, 0, 1], [1, 0, 0], [0, 1, 0]], [[0, 0, -1], [-1, 0, 0], [0, 1, 0]]];

const word = t => window.T ? window.T(t) : t;   // i18n.js of the site, when the page has it
function distanceText(m) {
  const f = (v, d) => v.toLocaleString(window.T ? window.T.locale : "ru-RU", { maximumFractionDigits: d });
  return m >= 1e5 ? f(Math.round(m / 1e4) * 10, 0) + " " + word("км") : m >= 1e4 ? f(m / 1e3, 0) + " " + word("км") : m >= 1e3 ? f(m / 1e3, 1) + " " + word("км") : m >= 10 ? f(m, 0) + " " + word("м") : m >= 1 ? f(m, 1) + " " + word("м") : f(m * 100, 0) + " " + word("см");
}

let fluff = null;                                     // the clouds' noise: a quarter of a second to make, the same for every view

let seaAsked = null;
// The packing of the pictures puts blue, which means ice, along every coast where green ends. No ice outlives a warm month above 13 C.
async function thaw(life, ground, warmC) {
  const w = life.width, h = life.height, c = Object.assign(document.createElement("canvas"), { width: w, height: h }), x = c.getContext("2d", { willReadFrequently: true });
  const read = b => { x.drawImage(b, 0, 0, w, h); return x.getImageData(0, 0, w, h); }, gr = read(ground).data, li = read(life), a = li.data;
  for (let i = 0; i < a.length; i += 4) { const warm = mix(warmC[0], warmC[1], gr[i + 1] / 255); a[i + 2] = Math.max(a[i + 2] - 8, 0) * 255 / 247 * (1 - smooth(8, 13, warm)); }
  return createImageBitmap(li, { colorSpaceConversion: "none", premultiplyAlpha: "none" });
}
const sea3d = () => seaAsked = seaAsked || (window.GenesisSea ? Promise.resolve() : new Promise((ok, no) => { const s = document.createElement("script"); s.src = HERE + "sea.js"; s.onload = ok; s.onerror = () => { seaAsked = null; no(new Error("sea.js")); }; document.head.append(s); }));

/* ---------- the view -------------------------------------------------------------------------------- */
// The water level of a patch of heights: that of its lake, if it has no piece of the ocean.
const levelOf = a => { let lake = 0; for (let i = 0; i < a.length; i += 2) if (a[i] < a[i + 1]) { if (a[i + 1] === 0) return 0; lake = a[i + 1]; } return lake; };
// Turns the head of a camera that circles a point of the ground, and puts the point where the eye now looks: the new point and the way to it.
function lookAround(c, was, turn, up, R, forward) { const a = c.dist * Math.sin(c.tilt) / R, h = c.dist * Math.cos(c.tilt), top = Math.max(c.tilt, 1.45); c.head += turn; c.tilt = clamp(c.tilt + up, 0, top); const d = h / Math.cos(c.tilt); return [unit(add(add(c.dir, was, -a), forward(), d * Math.sin(c.tilt) / R)), d]; }
class View {
  constructor(canvas, o) {
    this.canvas = canvas; this.o = Object.assign({ interactive: true, spin: true, quality: 1 }, o);
    this.anchor = Object.assign({ x: .5, y: .5, radius: .4 }, o.anchor);
    const gl = this.gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance", preserveDrawingBuffer: !!o.preserve });
    if (!gl) throw new Error("WebGL 2 is not available");
    if (!gl.getExtension("EXT_color_buffer_float")) throw new Error("float render targets are not available");
    gl.getExtension("OES_texture_float_linear"); this.parallel = gl.getExtension("KHR_parallel_shader_compile");
    this.mobile = o.mobile !== undefined ? o.mobile : /Android|iPhone|iPad|Mobile/i.test(navigator.userAgent);
    this.weak = !!(this.mobile && !this.parallel || window.GENESIS_LITE);
    this.maxTiles = this.mobile ? 170 : 600; this.sharp = (this.weak ? 2.8 : this.mobile ? 2.1 : 1.15) / this.o.quality; this.scale = 1;
    this.programs = {}; this.free = []; this.slots = {}; this.packs = []; this.asked = []; this.running = []; this.room = this.mobile ? 2 : 4; this.beat = 1 / 60; this.dead = false; this.time = 0; this.frames = 0; this.good = 0; this.hold = 0; this.top = 1; this.since = 1e3; this.ease = 1;
    this.layers = [];
    const files = this.o.layers || LAYERS.filter(f => !(this.weak && f === "ice.js" || window.GENESIS_LITE && ["ground.js", "forest.js", "fauna.js"].includes(f)));
    this.begun = Promise.all([window.GenesisStar ? 0 : script("star.js"), ...files.map(script)]).then(() => { if (this.dead) return;
      const all = window.GenesisLayers || {}; this.layers = files.map(f => f.replace(/\.js$/, "")).filter(n => all[n]).map(n => [n, all[n]]).sort((a, b) => (a[1].order || 0) - (b[1].order || 0));
      this.each("weave", parts); const own = src => weave(src, this.layers); this.program("height", QUAD_VS, own(HEIGHT_FS)); this.program("color", QUAD_VS, own(COLOR_FS)); this.program("mesh", own(MESH_VS), own(MESH_FS)); this.parts = parts;
      this.each("ready", { HEAD, NOISE, LIGHT, CLOUD, SHADE, QUAD_VS, HEIGHT_FS: own(HEIGHT_FS) }); });
    this.program("depth", flat(MESH_VS), DEPTH_FS);
    this.program("trans", QUAD_VS, TRANS_FS); this.program("multi", QUAD_VS, MULTI_FS); this.program("skye", QUAD_VS, SKYE_FS); this.program("final", QUAD_VS, FINAL_FS); this.program("edge", QUAD_VS, EDGE_FS);
    this.buffers(); this.interact(this.o.interactive);
    this.watch = new IntersectionObserver(e => { this.visible = e[e.length - 1].isIntersecting; this.wake(); }); this.visible = true; this.watch.observe(canvas);
    this.onVis = () => this.wake(); document.addEventListener("visibilitychange", this.onVis);
    this.resize = new ResizeObserver(() => { this.still = false; this.wake(); }); this.resize.observe(canvas);
    canvas.addEventListener("webglcontextlost", this.onLost = e => { e.preventDefault(); this.dead = true; if (this.o.onLost) this.o.onLost(); });
    this.calm = matchMedia("(prefers-reduced-motion: reduce)");
  }
  each(what, ...a) { let r = false; for (const [, l] of this.layers) if (l[what]) r = l[what](this, ...a) || r; return r; }
  program(name, vs, fs) {
    const gl = this.gl, p = gl.createProgram(), s = [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]].map(([t, src]) => { const h = gl.createShader(t); gl.shaderSource(h, this.weak ? src.replace("#version 300 es", "#version 300 es\n#define TAPS 4") : src); gl.compileShader(h); gl.attachShader(p, h); return h; });
    gl.linkProgram(p); this.programs[name] = { p, s, u: null };
  }
  // Everything begun so far is linked, but for what a layer builds `aside` and asks about itself. The first question about a program that
  // is still being built stops the page until it is done, on a phone for most of a minute; asked this way the page goes on and shows its
  // still picture.
  async built() { for (let i = 0; i < 6000 && !this.dead && !Object.keys(this.programs).every(n => this.programs[n].aside || this.linked(n)); i++) await new Promise(r => setTimeout(r, 20)); }
  linked(name) { const k = this.parallel; return !k || this.gl.getProgramParameter(this.programs[name].p, k.COMPLETION_STATUS_KHR); }
  // The grains of the ground make a long shader. The planet must not wait for it: it is built aside on the way down, and until it is ready
  // the ground stands without grains. A browser that cannot build aside goes without them.
  meshNear() {
    const gl = this.gl, k = this.parallel, h = this.altitude; if (!this.near || !this.near.macros || h > 3e4 || !k && !this.instant) return false; let q = this.programs.meshNear;
    if (!q) { const own = src => weave(src, this.layers); this.program("meshNear", own(MESH_VS), own(MESH_FS).replace("\n", "\n#define NEAR_GRAINS 1\n")); q = this.programs.meshNear; }
    if (!q.warm) { if (!this.instant && !gl.getProgramParameter(q.p, k.COMPLETION_STATUS_KHR)) return false; q.warm = true; return true; }   // one frame with it at once: some drivers finish the work at the first draw
    return h < 12;
  }
  use(name) {
    const gl = this.gl, q = this.programs[name];
    if (!q.u) {
      if (!gl.getProgramParameter(q.p, gl.LINK_STATUS)) throw new Error("orbit.js " + name + ": " + (q.s.map(h => gl.getShaderInfoLog(h)).join("\n") || gl.getProgramInfoLog(q.p)));
      q.u = {}; q.unit = {}; let unit = 0; gl.useProgram(q.p);
      for (let i = 0, n = gl.getProgramParameter(q.p, gl.ACTIVE_UNIFORMS); i < n; i++) { const a = gl.getActiveUniform(q.p, i), k = a.name.replace(/\[0\]$/, ""), l = gl.getUniformLocation(q.p, a.name); q.u[k] = l;
        if (a.type === gl.SAMPLER_2D || a.type === gl.SAMPLER_3D || a.type === gl.SAMPLER_2D_ARRAY || a.type === gl.SAMPLER_2D_SHADOW) { q.unit[k] = unit; gl.uniform1i(l, unit++); } }
    }
    gl.useProgram(q.p); return this.cur = q;
  }
  f(k, ...v) { const l = this.cur.u[k]; if (l) this.gl["uniform" + v.length + "f"](l, ...v); }
  v3(k, v) { const l = this.cur.u[k]; if (l) this.gl.uniform3f(l, v[0], v[1], v[2]); }
  m4(k, m) { const l = this.cur.u[k]; if (l) this.gl.uniformMatrix4fv(l, false, m); }
  tex(k, t, target) { const gl = this.gl, n = this.cur.unit[k]; if (n === undefined) return; gl.activeTexture(gl.TEXTURE0 + n); gl.bindTexture(target || gl.TEXTURE_2D, t); }
  // The Milky Way is asked for the first time a night sky may need it.
  band() { const gl = this.gl; if (!this.milky) { this.milky = this.texture(1, 1, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array([0, 0, 0, 255])); }
    if (!this.milkyAsked && this.altitude < this.R * .6) { this.milkyAsked = true; const im = new Image(); im.crossOrigin = "anonymous"; im.onload = () => { if (this.dead) return; gl.deleteTexture(this.milky); const t = this.milky = gl.createTexture(); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, im); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.REPEAT], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); this.still = false; this.wake(); }; im.src = HERE + "milkyway.jpg"; }
    return this.milky; }
  texture(w, h, inner, fmt, type, data, o = {}) {
    const gl = this.gl, t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, o.mips || 1, inner, w, h);
    if (data) gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, w, h, fmt, type, data);
    const f = o.nearest ? gl.NEAREST : gl.LINEAR; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, o.mips ? gl.LINEAR_MIPMAP_LINEAR : f); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, f);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, o.wrap ? gl.REPEAT : gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, o.tile ? gl.REPEAT : gl.CLAMP_TO_EDGE); if (o.tile) gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.REPEAT); if (o.mips) gl.generateMipmap(gl.TEXTURE_2D); return t;
  }
  target(textures, depth) {
    const gl = this.gl, f = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); textures.forEach((t, i) => gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0 + i, gl.TEXTURE_2D, t, 0));
    if (depth) gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, depth, 0); gl.drawBuffers(textures.length ? textures.map((_, i) => gl.COLOR_ATTACHMENT0 + i) : [gl.NONE]); return f;
  }
  buffers() {
    const gl = this.gl;
    // A tile's mesh: GRID x GRID quads and a skirt that hides the seams between levels.
    const v = [], ix = [], n = GRID + 3, at = i => clamp((i - 1) / GRID, 0, 1);
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) v.push(at(x), at(y), x === 0 || y === 0 || x === n - 1 || y === n - 1 ? 1 : 0);
    for (let y = 0; y < n - 1; y++) for (let x = 0; x < n - 1; x++) { const a = y * n + x; ix.push(a, a + 1, a + n, a + 1, a + n + 1, a + n); }
    this.count = ix.length; this.vao = gl.createVertexArray(); gl.bindVertexArray(this.vao);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(v), gl.STATIC_DRAW); gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array(ix), gl.STATIC_DRAW); gl.bindVertexArray(null);
    this.empty = gl.createVertexArray();
    this.scratch = [this.texture(TEX, TEX, gl.RGBA32F, 0, 0, null, { nearest: true }), ...[0, 1, 2].map(i => this.texture(TEX, TEX, i < 2 ? gl.RGBA8 : gl.RGBA16F, 0, 0, null, { nearest: true }))]; this.scratchF = this.target(this.scratch);
    this.probeT = [this.texture(1, 1, gl.RGBA32F, 0, 0, null, { nearest: true }), ...[0, 1, 2].map(i => this.texture(1, 1, i < 2 ? gl.RGBA8 : gl.RGBA16F, 0, 0, null, { nearest: true }))]; this.probeF = this.target(this.probeT);
    this.bakeF = gl.createFramebuffer();
    const s = this.shadowSize = this.mobile ? 1024 : 2048; this.shadowT = this.texture(s * 3, s, gl.DEPTH_COMPONENT24, 0, 0, null, {}); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL); this.shadowF = this.target([], this.shadowT);
    this.trans = this.texture(256, 64, gl.RGBA16F, 0, 0, null, {}); this.multi = this.texture(32, 32, gl.RGBA16F, 0, 0, null, {}); this.skyE = this.texture(128, 1, gl.RGBA16F, 0, 0, null, {});
    // Cloud fluff: inverted cells in a repeating box.
    const N = 64, make = () => { const px = new Uint8Array(N * N * N), rnd = (a => () => { a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; })(5);
    const layer = c => { const pts = new Float32Array(c * c * c * 3).map(() => rnd()), s2 = N / c, out = new Float32Array(N * N * N); let i = 0;
      for (let z = 0; z < N; z++) for (let y = 0; y < N; y++) for (let x = 0; x < N; x++, i++) { const fx = x / s2, fy = y / s2, fz = z / s2, cx = Math.floor(fx), cy = Math.floor(fy), cz = Math.floor(fz); let m = 9;
        for (let a = -1; a < 2; a++) for (let b = -1; b < 2; b++) for (let e = -1; e < 2; e++) { const j = (((cz + a + c) % c) * c + (cy + b + c) % c) * c + (cx + e + c) % c, dx = cx + e + pts[j * 3] - fx, dy = cy + b + pts[j * 3 + 1] - fy, dz = cz + a + pts[j * 3 + 2] - fz, d = dx * dx + dy * dy + dz * dz; if (d < m) m = d; }
        out[i] = 1 - Math.sqrt(m); } return out; };
    const a = layer(4), b = layer(9), c = layer(19); for (let i = 0; i < px.length; i++) px[i] = clamp((a[i] * .55 + b[i] * .3 + c[i] * .15 - .12) * 1.45, 0, 1) * 255;
    // The second channel: soft noise of three octaves for clouds seen from space.
    const soft = c => { const v = new Float32Array(c * c * c).map(() => rnd()), e = t => t * t * (3 - 2 * t), out = new Float32Array(N * N * N); let i = 0; for (let z = 0; z < N; z++) for (let y = 0; y < N; y++) for (let x = 0; x < N; x++, i++) { const q = [x, y, z].map(w => w * c / N), b = q.map(Math.floor), f = q.map((w, k) => e(w - b[k])), at = (a, d, g) => v[(((b[2] + g) % c) * c + (b[1] + d) % c) * c + (b[0] + a) % c]; out[i] = mix(mix(mix(at(0, 0, 0), at(1, 0, 0), f[0]), mix(at(0, 1, 0), at(1, 1, 0), f[0]), f[1]), mix(mix(at(0, 0, 1), at(1, 0, 1), f[0]), mix(at(0, 1, 1), at(1, 1, 1), f[0]), f[1]), f[2]); } return out; };
    const s1 = soft(8), s2 = soft(16), s3 = soft(32), two = new Uint8Array(px.length * 2); for (let i = 0; i < px.length; i++) { two[i * 2] = px[i]; two[i * 2 + 1] = clamp(.5 + (s1[i] * .56 + s2[i] * .29 + s3[i] * .15 - .5) * 1.7, 0, 1) * 255; } return two; };
    const two = fluff = fluff || make();
    this.fluff = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_3D, this.fluff); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); gl.texStorage3D(gl.TEXTURE_3D, 4, gl.RG8, N, N, N); gl.texSubImage3D(gl.TEXTURE_3D, 0, 0, 0, 0, N, N, N, gl.RG, gl.UNSIGNED_BYTE, two); gl.generateMipmap(gl.TEXTURE_3D);
    gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_3D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
  }

  /* ----- trees and grass: forest.js puts its own in place of these ----- */
  grow() { this.trees = new Map(); this.treeLevel = this.farLevel = this.grassLevel = 99; this.treeTop = 0; }
  plants() {}
  stand() { this.woods = []; }
  drawPlants() {}
  drawFar() {}

  /* ----- a planet ----- */
  async show(maps) {
    const token = this.token = {}; maps = this.from = maps.replace(/\/?$/, "/");
    const get = async (n, how) => { let r = await fetch(maps + n).catch(() => null); if (!r || r.status > 499) { await new Promise(ok => setTimeout(ok, 1200)); r = await fetch(maps + n); }      // the host sometimes answers 503: one more try
      if (!r.ok) throw new Error(maps + n + ": " + r.status); return r[how](); };
    const image = async n => createImageBitmap(await get(n, "blob"), { colorSpaceConversion: "none", premultiplyAlpha: "none" });
    const [g, bin, life0, ground, clouds] = await Promise.all([get("globe.json", "json"), get("height.bin", "blob"), image("life.jpg"), image("ground.jpg"), image("clouds.jpg")]); const life = await thaw(life0, ground, g.warmC); const seen = g.color === "measured" ? await image("color.jpg") : null;
    await this.begun; await this.built();
    const raw = new Uint8Array(await new Response(bin.stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer());
    if (this.token !== token || this.dead) return this;
    const w = g.width, h = w / 2, n = w * h, z = new Float32Array(n);
    for (let y = 0, i = 0; y < h; y++) { let a = 0; for (let x = 0; x < w; x++, i++) { const q = raw[i] | raw[n + i] << 8; a = a + ((q >> 1) ^ -(q & 1)) << 16 >> 16; z[i] = a > 0 ? a * 2 : a * 8; } }
    const gl = this.gl, img = (b, mips) => { const t = this.texture(b.width, b.height, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, b, { wrap: true, mips }); return t; };
    this.pics = { ground, life }; if (this.maps) this.maps.forEach(t => gl.deleteTexture(t));
    this.hTex = this.texture(w, h, gl.R32F, gl.RED, gl.FLOAT, z, { nearest: true, wrap: true }); this.lTex = img(life); this.gTex = img(ground); this.cTex = img(clouds, 6); this.sTex = seen ? img(seen, 8) : this.gTex; this.seen = seen ? seen.width : 0; this.maps = [this.hTex, this.lTex, this.gTex, this.cTex, ...(seen ? [this.sTex] : [])];
    this.g = g; this.wet = g.sea !== "none" && g.shares.ocean > 0; this.z = z; this.R = g.radiusKm * 1000; this.grow(); this.drop(); this.survey(); this.physics(); this.caption = this.describe();
    this.path = maps; this.each("show", g); this.slots = {}; this.home(); this.still = false; this.wake(); if (this.o.onShow) this.o.onShow(this); await this.steady(token); return this;
  }
  // A driver finishes a program at its first draw, up to two seconds for a long one, and the whole page stands still. The first planet
  // draws with all of them before show() ends (option steady), while the page still has its own picture up; the next ones find them built.
  async steady(token, most = this.mobile ? 4000 : 9000) {
    if (!this.o.steady || this.primed || this.o.manual) return; const end = performance.now() + most, on = () => this.token === token && !this.dead; let calm = 0, seen = -1;
    while (on() && calm < 9 && performance.now() < end && this.visible && !document.hidden) { if (this.frames !== seen) { seen = this.frames; calm = this.prepared() ? calm + 1 : 0; } await new Promise(r => setTimeout(r, 20)); }
    if (on() && (calm > 8 || performance.now() >= end)) this.primed = api.primed = true;   // hidden half way: the next show waits again
  }
  prepared() { const I = this.ice; return this.frames > 5 && !this.pending && !(I && I.wanted && !I.on) && (!this.g.rocky || !!this.warmed); }
  drop() { if (this.sea) this.sea.dropped(); const gl = this.gl; if (this.roots) this.roots.forEach(t => { const f = t => { this.each("forget", t); if (t.tex && !t.lent) t.tex.forEach(x => gl.deleteTexture(x)); if (t.land) gl.deleteTexture(t.land.tex); t.gone = true; if (t.kids) t.kids.forEach(f); }; f(t); }); this.live = 0; this.roots = FACES.map((_, f) => this.tile(f, 0, 0, 0, null)); this.probes = new Map(); }
  physics() {
    const g = this.g, a = g.air, k = a.rayleighPermille / 1000, over = g.overcast, sc = this.sky = {};
    sc.Hr = a.rayleighHeightM; sc.Hm = a.mieHeightM; const mie = a.miePermille / 1000 * 4.4e-6;
    sc.Br = [5.75e-6, 13.5e-6, 33.1e-6].map(v => v * k); sc.Bms = a.mieTint.map(t => mie * t / 1000 * .95); sc.Bme = a.mieTint.map(() => mie);
    sc.Bo = g.stage === "animals" || (g.name === "Earth") ? [.65e-6, 1.88e-6, .085e-6] : [0, 0, 0];
    if (over || !g.rocky) { // only the air above the deck is seen from space
      sc.deckAlt = g.deckAltM || (over ? 62000 : 40000); const above = .055 * 9.8 / (g.gravityG * 9.8); sc.Hr = Math.min(sc.Hr, 6500); sc.Hm = 4200; const lift = Math.exp(sc.deckAlt / sc.Hr); sc.Br = [5.75e-6, 13.5e-6, 33.1e-6].map(v => v * above * lift * 1.6); sc.Bme = [1, 1, 1].map(() => 2.2e-6 * Math.exp(sc.deckAlt / sc.Hm)); sc.Bms = over ? [.98, .94, .80].map((v, i) => v * sc.Bme[i]) : [...sc.Bme]; }
    this.airless = g.pressurePa < 60; if (this.airless) sc.Br = sc.Bms = sc.Bme = sc.Bo = [0, 0, 0];
    sc.Rt = this.R + (over || !g.rocky ? sc.deckAlt + sc.Hr * 7 : clamp(Math.max(sc.Hr, sc.Hm) * 8.5, 12000, 160000));
    const s = Star().linear(g.star.temperatureK); this.sunE = s.map(v => v * Math.PI);
    const thick = !over && g.rocky && g.shares.cloud > .01, top = clamp(sc.Hr * .95, 3500, 14000); this.deck = [clamp(sc.Hr * .16, 700, 2500), over || !g.rocky ? sc.deckAlt : top, .0030 * 7000 / top, thick || over || !g.rocky ? 1 : 0];
    // A camera balanced for daylight under this air: white clouds look white. The star keeps most of its own colour.
    { const s0 = sc, t = [0, 1, 2].map(i => Math.exp(-(s0.Br[i] * s0.Hr + s0.Bme[i] * s0.Hm * .1 + s0.Bo[i] * s0.Hr * 1.9) * 1.6)), y = t[1]; this.white = over || !g.rocky ? [1, 1, 1] : t.map(v => clamp(Math.pow(y / v, .7), .8, 1.3)); const eye = Star().balance(s); this.white = this.white.map((v, i) => v * eye[i]); }
    { const k = g.star.temperatureK || 5772, p = Star().pixels(k); if (this.starFace) this.gl.deleteTexture(this.starFace); this.starFace = this.texture(p.size, p.size, this.gl.RGBA8, this.gl.RGBA, this.gl.UNSIGNED_BYTE, p.data, { mips: 9 }); this.starCol = Star().colour(k); }
    this.exposure = 2.35 / (s[0] * .25 + s[1] * .65 + s[2] * .1); this.lapse = clamp(6.5 * g.gravityG, 0, 10);
    const gl = this.gl; gl.bindVertexArray(this.empty); gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.disable(gl.BLEND);
    for (const [n, t, w, h] of [["trans", this.trans, 256, 64], ["multi", this.multi, 32, 32], ["skye", this.skyE, 128, 1]]) { const f = this.target([t]); gl.viewport(0, 0, w, h); this.use(n); this.air(); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.deleteFramebuffer(f); }
    const lit = this.g.locked ? 1 : 0; this.sun0 = lit ? [1, 0, 0] : unit([Math.cos(.35), .16, Math.sin(.35)]); this.sunDir = this.sun0;
  }
  air() { const s = this.sky; this.f("uRg", this.R); this.f("uRt", s.Rt); this.f("uHr", s.Hr); this.f("uHm", s.Hm); this.v3("uBr", s.Br); this.v3("uBms", s.Bms); this.v3("uBme", s.Bme); this.v3("uBo", s.Bo); this.v3("uSunE", this.sunE); this.tex("uTrans", this.trans); this.tex("uMulti", this.multi); if (this.torch) { const t = this.torch; for (const k in t) this.f(k, ...t[k]); } }
  describe() {
    const g = this.g, m = [], c = []; if (g.caption) return g.caption;
    m.push(word("размер"), word("атмосфера"), word("свет звезды")); if (g.sea !== "none") m.push(g.sea === "ice" ? word("лёд") : word("доля моря и льда")); if (g.shares.cloud > .01) m.push(word("облачность")); m.push(word("климат")); if (g.color !== "measured") m.push(word("цвет грунта")); if (g.plants.ground || g.plants.canopy) m.push(g.cover === "measured" ? word("вид и цвет растений") : word("растения и их цвет"));
    if (g.relief !== "measured") c.push(g.rocky ? word("расположение материков и гор") : word("рисунок облаков"));  const near = g.name === "Earth" && g.relief === "measured" && this.o.heights !== false; if (g.rocky) c.push(near ? word("детали мельче 30 м на суше и 2 км на дне") : word("детали мельче 20 км")); if (g.shares.cloud > .01 && g.rocky) c.push(word("рисунок облаков"));
    const seen = g.relief !== "measured" ? "" : near ? word("По измерениям: высоты суши (SRTM, 3DEP, EU-DEM, ArcticDEM), льдов (Copernicus) и дна (ETOPO1); без сети видны только высоты через 20 км.") + " " + (g.cover === "measured" ? word("Со спутников: леса, травы и льды (ESA WorldCover 2021), цвет пустынь (Copernicus Sentinel).") + " " : "") : g.cover === "measured" ? word("По измерениям: рельеф (NASA), леса, травы и льды (ESA WorldCover 2021), цвет пустынь (Copernicus Sentinel).") + " " : g.color === "measured" ? word("По измерениям: рельеф (MOLA) и цвет поверхности (Viking).") + " " : g.name === "Venus" ? word("По измерениям: рельеф под облаками (Magellan).") + " " : word("По измерениям: рельеф (NASA).") + " ";
    return seen + word("Из модели:") + " " + m.join(", ") + word(". Условно:") + " " + c.join(", ") + ".";
  }

  /* ----- camera: a point on the ground, a distance to it, a tilt and a heading ----- */
  home() {
    if (this.sea) this.sea.leave();
    const g = this.g, s = this.sunDir; this.spinning = true;
    const at = this.o.start && this.o.start[g.name] || (g.name === "Earth" ? { lat: 14, lon: 12 } : g.name === "Mars" && g.relief === "measured" ? { lat: 4, lon: -78 } : null);
    let dir; if (at) { dir = dirOf(at.lat, at.lon); this.sunDir = g.locked ? this.sun0 : unit(add(add(mulS(unit(dir), .74), unit(cross([0, 1, 0], dir)), -.62), [0, 1, 0], .10)); }
    else dir = unit(rotate(s, [0, 1, 0], g.locked ? .95 : .85)); if (!at) dir = unit(add(dir, [0, 1, 0], .22));
    this.cam = { dir, dist: this.R * 3.2, tilt: 0, head: 0 }; this.ground = 0; this.orbit = true; this.goal = null; this.north = 0; this.settled();
  }
  settled() { this.shift = null; this.slack = 0; this.turnTo = this.climb = null; this.toDay = false; this.rates = {}; }
  /* The way out to the overview, without a jump. A step outwards says how much of the heading and the tilt may stay at the
     new distance (nothing at the overview); settle() turns the camera there no faster than the eye follows. `slack` is how
     far the camera still is from the overview's distance, as a logarithm. rise() is the whole way by itself. */
  outward(was) {
    const c = this.cam, far = this.far || this.R * 5, left = d => 1 - smooth(Math.log(far * .02), Math.log(far * .6), Math.log(d)), a = left(was), k = a > 1e-3 ? clamp(left(c.dist) / a, 0, 1) : 0; if (k >= 1 && !this.turnTo) return;
    const t = this.turnTo || c; this.turnTo = { head: Math.abs(c.dir[1]) > .966 ? c.head : this.north + bend(t.head - this.north) * k, tilt: t.tilt * k, quick: !!(this.climb && this.climb.quick) };
  }
  settle(dt) {
    const c = this.cam, q = this.rates, go = (n, left, top) => { const v = clamp(left * 4, -top, top), w = q[n] || 0; q[n] = w + (v - w) * Math.min(1, dt * 7); const s = q[n] * dt; return Math.abs(s) > Math.abs(left) && s * left > 0 ? left : s; }; let on = false;
    if (this.climb) { const g = this.climb; g.t += dt; const far = this.far || this.R * 5, left = Math.log(far / c.dist); if (this.orbit || this.guest && this.guest.flight || this.places && this.places.flight) this.climb = null; else { on = true; g.on = true; this.zoom(Math.exp(Math.min(g.top * smooth(0, .6, g.t) * mix(1, g.quick ? .6 : .45, smooth(Math.log(far * .01), Math.log(far * .1), Math.log(c.dist))), left * 3) * dt)); g.on = false; } }
    if (this.orbit) { if (this.slack) { this.slack *= Math.exp(-3 * dt); if (Math.abs(this.slack) < 2e-4) this.slack = 0; on = true; } const top = Math.abs(c.dir[1]) > .966; if (c.tilt || !top && bend(c.head - this.north)) this.turnTo = { head: top ? c.head : this.north, tilt: 0 }; }      // over a pole no side is the right one
    if (this.guest && this.guest.flight || this.places && this.places.flight) this.turnTo = null; const t = this.turnTo; if (t) { const h = bend(t.head - c.head), l = t.tilt - c.tilt; if (Math.abs(h) < 2e-4 && Math.abs(l) < 2e-4) { c.head = t.head; c.tilt = t.tilt; this.turnTo = null; q.head = q.tilt = 0; } else { c.head += go("head", h, t.quick ? 3.2 : 1.6); c.tilt += go("tilt", l, t.quick ? 2.4 : 1.2); on = true; } }
    if (this.toDay && (this.orbit || c.dist > (this.far || this.R * 5) * .2)) { const x = bend((lonOf(c.dir) - lonOf(this.sunDir)) * TAU / 360), l = clamp(x, -.9, .9) - x; if (Math.abs(l) < 1e-3) { q.day = 0; if (this.orbit) this.toDay = false; } else { c.dir = unit(rotate(c.dir, [0, 1, 0], go("day", l, 1))); on = true; } }
    return on;
  }
  rise(quick) {   // back to the overview from wherever the camera is, over the lit side; quick: straight up, on the way to another world
    if (!this.g) return this; if (this.calm.matches || this.o.manual || this.orbit && !this.slack) { this.home(); this.still = false; this.wake(); return this; }
    if (this.sea) this.sea.leave(true); this.speed = 0; this.flick = null; const far = this.far || this.R * 5; this.climb = { t: 0, top: clamp(Math.log(far / this.cam.dist) / (quick ? 1.1 : 2.2), 1.2, quick ? 12 : 6), quick }; this.toDay = !quick && !this.g.locked; this.still = false; this.wake(); return this;
  }
  go(o) {
    this.cut = this.time;     // put down at once, not flown: animals may come with the ground
    this.settled(); if (this.sea) this.sea.leave(); if (o.depth !== undefined) { this.dive(o); return this; }
    this.slots = {};
    const c = this.cam; if (o.lat !== undefined || o.lon !== undefined) { c.dir = dirOf(o.lat !== undefined ? o.lat : latOf(c.dir), o.lon !== undefined ? o.lon : lonOf(c.dir)); this.orbit = false; }
    if (o.distance) { c.dist = o.distance; this.orbit = false; } if (o.tilt !== undefined) c.tilt = o.tilt * TAU / 360; if (o.heading !== undefined) c.head = o.heading * TAU / 360;
    if (o.hour !== undefined) { const lon = lonOf(c.dir) + (12 - o.hour) * 15; this.sunDir = dirOf(o.sunLat || 0, lon); } if (o.sun) this.sunDir = unit(o.sun);
    this.spinning = false; this.still = false; this.wake(); return this;
  }
  state() { const c = this.cam; return { lat: latOf(c.dir), lon: lonOf(c.dir), distance: c.dist, tilt: c.tilt * 360 / TAU, heading: c.head * 360 / TAU, altitude: this.altitude, ground: this.ground, text: distanceText(c.dist), tiles: this.live, orbit: this.orbit, ...(this.sea && this.sea.on ? this.sea.reading() : {}) }; }
  layout(a) { Object.assign(this.anchor, a); this.still = false; this.wake(); }
  // Height of the finished ground at a direction: the same shader, one pixel.
  // `follow` is for every frame: it answers from the last known height and asks again without waiting for the GPU.
  follow(slot, dir, fine) {
    const s = this.slots[slot] = this.slots[slot] || { v: null, goal: 0, busy: false }; if (this.instant || this.o.manual || s.v === null) { s.busy = false; s.v = s.goal = this.height(dir, fine); s.raw = this.raw; return s.v; }
    const at = [...dir, fine, this.dry].join(); if (at === s.at && s.age++ < 20 && !s.busy) { s.v = mix(s.v, s.goal, .35); if (Math.abs(s.v - s.goal) > this.cam.dist * 1e-4) this.fading = true; return s.v; }   // the answer is known
    if (!s.busy) { s.busy = true; s.at = at; s.age = 0; const g = this.g, dry = this.dry; this.probe(dir, fine); this.later(h => { if (this.g === g) { s.raw = this.over(h); s.goal = this.solid(h, dry); s.busy = false; } }); }
    s.v = mix(s.v, s.goal, .35); if (Math.abs(s.v - s.goal) > this.cam.dist * 1e-4) this.fading = true; return s.v;
  }
  // One pixel of the bound target, delivered some frames later.
  later(then) { const gl = this.gl, b = this.packs.pop() || gl.createBuffer(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, b); gl.bufferData(gl.PIXEL_PACK_BUFFER, 16, gl.STREAM_READ); gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.readPixels(this.px || 0, this.px || 0, 1, 1, gl.RGBA, gl.FLOAT, 0); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); this.asked.push({ b, then, sync: gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0) }); }
  collect() { const gl = this.gl; while (this.asked.length) { const q = this.asked[0]; if (gl.getSyncParameter(q.sync, gl.SYNC_STATUS) !== gl.SIGNALED) break; this.asked.shift(); gl.deleteSync(q.sync); const v = new Float32Array(4); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, q.b); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, v); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); this.packs.push(q.b); q.then(v); } }
  probe(dir, fine) { const gl = this.gl, t = this.place(this.probeTile(dir)); gl.bindFramebuffer(gl.FRAMEBUFFER, this.probeF); gl.viewport(0, 0, 1, 1); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.empty); this.heightPass(t, Math.max(fine, .004)); this.f("uProbe", 0, 0, 1, 0); gl.drawArrays(gl.TRIANGLES, 0, 3); }
  // The height one stands on, from a probe (coarse, fine, water level). With `dry` it is the bed of the sea; a lake or dry land below the sea level is not a sea.
  over(p) { return p[2] < -9e3 ? 1 : p[0] + p[1] - p[2]; }                                       // and how far it stands over the water
  solid(p, dry) { const h = p[0] + p[1]; return dry ? p[2] ? 0 : h : this.wet ? Math.max(h, p[2]) : h; }
  height(dir, fine) {
    const key = dir.map(v => Math.round(v * this.R * (fine > 1 ? 2 / fine : 20))).join() + "|" + Math.round(Math.log2(fine)); if (this.probes.has(key)) { const q = this.probes.get(key); this.raw = q[1]; return q[0]; }
    const gl = this.gl; this.probe(dir, fine); const px = new Float32Array(4); gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, px);
    const h = this.solid(px, this.dry); if (this.probes.size > 400) this.probes.clear(); this.raw = this.over(px); this.probes.set(key, [h, this.raw]); return h;
  }
  probeTile(dir) { let f = 0, best = -9; FACES.forEach((F, i) => { const d = dot(F[0], dir); if (d > best) { best = d; f = i; } }); const F = FACES[f], q = mulS(dir, 1 / best); return { q0: q, U: F[1], V: F[2], span: 1e-7, face: f }; }

  /* ----- measured ground: heights.js brings the Earth's real heights, tile by tile -----
     A tile waits for its own up to 1.5 s, then it is made from what is there and made again when they come. */
  survey() {
    if (this.lands) this.lands.close(); this.lands = null; const g = this.g; if (this.o.heights === false || g.name !== "Earth" || g.relief !== "measured") return;
    script("heights.js").then(() => { if (this.g !== g || this.dead || !window.GenesisHeights) return; this.lands = window.GenesisHeights.open({ base: this.o.heights || HERE + "heights/", limit: this.mobile ? 60 : 200 }); this.lands.coarse(this.z, g.width); g.heightM = [Math.min(g.heightM[0], -10950), Math.max(g.heightM[1], 8860)]; this.still = false; this.wake(); });
  }
  // Is it worth waiting for this tile's own heights? Asks for them on the way.
  landWait(t, early) {
    if (!this.lands || t.level < 5 || t.land || t.landEnd) return false; const p = t.parent, now = performance.now();
    if (t.level > 5) { if (p.land ? !p.land.finer : p.landEnd) { t.landEnd = true; return false; } if (!p.land && !(p.asked && p.edge * 2 > 900)) return false; }
    if (!t.asked || !t.asking && now > t.again) { if (early) return true; const e = this.lands; if (!t.asked) t.asked = now; t.asking = true; t.again = 1 / 0;
      e.patch(t, t.edge * 2).then(m => { t.asking = false; if (this.lands !== e || t.gone || this.dead) return; if (m.late) t.again = 0; else t.land = { t, tex: this.texture(window.GenesisHeights.SIDE, window.GenesisHeights.SIDE, this.gl.RG32F, this.gl.RG, this.gl.FLOAT, m.data, { nearest: true }), step: m.step, finer: m.finer, level: levelOf(m.data) }; if (t.land) { this.probes.clear(); if (this.sea) for (const p of [this.sea.probes, this.sea.wet && this.sea.wet.probes]) p && p.clear(); this.still = false; this.wake(); } }, () => { t.asking = false; t.again = performance.now() + 12000; }); }
    return t.asking && now - t.asked < 1500 && !this.instant;
  }
  landOf(t) { // the closest heights to a tile; to a place given as a tile without a size those the picture there is made of: one stands on what one sees
    if (!this.lands) return null; if (t.level !== undefined && t.parent) { while (t && !t.land) t = t.parent; return t ? t.land : null; }
    const F = FACES[t.face], u = (dot(t.q0, F[1]) + 1) / 2, v = (dot(t.q0, F[2]) + 1) / 2; let at = this.roots[t.face], best = null;
    for (let k = 1; at; k++) { if (at.tex && !at.lent && at.on !== undefined) best = at.on; else if (at.land) best = at.land; const n = 2 ** k, x = clamp(Math.floor(u * n), 0, n - 1), y = clamp(Math.floor(v * n), 0, n - 1); at = at.kids && at.kids[(x & 1) + (y & 1) * 2]; } return best;
  }
  landUniforms(t) {
    const L = this.landOf(t); t.on = L; this.f("uLandOn", L ? 1 : 0); this.f("uShore", this.wet && this.g.relief === "measured" ? 1 : 0); this.tex("uLand", L ? L.tex : this.hTex); if (!L) return;
    const o = L.t, S = window.GenesisHeights.STEPS, F = FACES[o.face], a = ((dot(t.q0, F[1]) + 1) / o.span - o.x) * S, b = ((dot(t.q0, F[2]) + 1) / o.span - o.y) * S, x = Math.floor(a), y = Math.floor(b);
    this.gl.uniform2i(this.cur.u.uLandB, x, y); this.f("uLandF", a - x, b - y); this.f("uLandK", t.span / o.span * S); this.f("uLandM", this.R * o.span / S); this.f("uLandStep", L.step);
  }
  // How high the water of a tile stands: the Caspian and the Dead Sea lie below the ocean.
  levelAt(t) { const L = this.lands && this.landOf(t); return L ? L.level : 0; }
  // The measured height at a place: {height, water, step, survey}. Null without heights.js or on another planet.
  heightAt(lat, lon) { return this.lands ? this.lands.at(lat, lon) : Promise.resolve(null); }

  /* ----- tiles ----- */
  tile(face, level, x, y, parent) {
    const F = FACES[face], span = 2 / 2 ** level, u = -1 + x * span, v = -1 + y * span; const t = { face, level, x, y, parent, span, U: F[1], V: F[2], q0: add(add(F[0], F[1], u), F[2], v), used: 0, born: 0 };
    const c = unit(add(add(t.q0, F[1], span / 2), F[2], span / 2)); t.c = c; t.size = this.R * span * .85; t.rad = Math.max(...[[0, 0], [1, 0], [0, 1], [1, 1]].map(([a, b]) => len(add(unit(add(add(t.q0, F[1], a * span), F[2], b * span)), c, -1)))) * this.R; t.edge = this.R * span / INNER * .8; return t;
  }
  place(t) { // lattice cells and map pixels under the tile's corner, in doubles
    if (t.n0) return t; const n = t.n0 = unit(t.q0), w = this.g.width, h = w / 2, u = ((Math.hypot(n[0], n[2]) < 1e-9 ? 0 : Math.atan2(-n[2], n[0])) / TAU + .5) * w - .5, v = (.5 - Math.asin(clamp(n[1], -1, 1)) / Math.PI) * h - .5;
    t.bh = [Math.floor(u), Math.floor(v)]; t.fh = [u - t.bh[0], v - t.bh[1]]; const u2 = (u + .5) / 2 - .5, v2 = (v + .5) / 2 - .5; t.bl = [Math.floor(u2), Math.floor(v2)]; t.fl = [u2 - t.bl[0], v2 - t.bl[1]];
    t.cell = new Int32Array(OCT * 3); t.frac = new Float32Array(OCT * 3); const p = mulS(n, this.R);
    for (let k = 0; k < OCT; k++) { const q = rotK(k, p), l = L0 / 2 ** k; for (let i = 0; i < 3; i++) { const a = q[i] / l, b = Math.floor(a); t.cell[k * 3 + i] = b | 0; t.frac[k * 3 + i] = a - b; } }
    t.bigC = new Int32Array(BIG * 3); t.bigF = new Float32Array(BIG * 3); for (let k = 0; k < BIG; k++) rotK(k, p).forEach((v, i) => { const a = v / (L0 * 2 ** (BIG - k)), b = Math.floor(a); t.bigC[k * 3 + i] = b; t.bigF[k * 3 + i] = a - b; });
    this.warp(t, p); return t;
  }
  // The first two octaves push the finer ones about by kilometres. A float keeps half a millimetre of that, and the
  // side of a stone turned it into ripples: a small tile gets the push of its corner in doubles, and its change over the tile.
  warp(t, p) {
    t.cellW = t.cell; t.fracW = t.frac; t.push = null; if (t.span * this.R > 100) return; const s = (this.g.seed % 100003) >>> 0;
    const push = p => { let w = [0, 0, 0]; for (let k = 0; k < 2; k++) { const l = L0 / 2 ** k, d = slopeOf(rotK(k, add(p, w)).map(v => v / l), s + k * 7), m = ROT[k % 3]; w = w.map((v, i) => v + (m[i][0] * d[0] + m[i][1] * d[1] + m[i][2] * d[2]) * l * .05); } return w; };
    const w0 = push(p), q = add(p, w0); t.push = new Float32Array(27); t.cellW = t.cell.slice(); t.fracW = t.frac.slice();
    for (let j = 0; j < 3; j++) for (let i = 0; i < 3; i++) push(mulS(unit(add(add(t.q0, t.U, i / 2 * t.span), t.V, j / 2 * t.span)), this.R)).forEach((v, a) => { t.push[(j * 3 + i) * 3 + a] = v - w0[a]; });
    for (let k = 2; k < OCT; k++) rotK(k, q).forEach((v, i) => { const a = v / L0 * 2 ** k, b = Math.floor(a); t.cellW[k * 3 + i] = b | 0; t.fracW[k * 3 + i] = a - b; });
  }
  where(t) { this.v3("uQ0", t.q0); this.v3("uU", t.U); this.v3("uV", t.V); this.f("uSpan", t.span); this.f("uR", this.R); this.v3("uN0", t.n0); this.f("uBase", t.base || 0); }
  lattice(t) { const gl = this.gl, u = this.cur.u; if (u.uCell) gl.uniform3iv(u.uCell, t.cell); if (u.uFrac) gl.uniform3fv(u.uFrac, t.frac); if (u.uCellW) gl.uniform3iv(u.uCellW, t.cellW); if (u.uFracW) gl.uniform3fv(u.uFracW, t.fracW); this.f("uWarpOn", t.push ? 1 : 0); if (t.push && u.uWarp) gl.uniform3fv(u.uWarp, t.push); gl.uniform1ui(u.uSeed, (this.g.seed % 100003) >>> 0); }
  heightPass(t, texel, program = this.dry ? "heightDry" : this.each("form", t) || "height") {
    const gl = this.gl, g = this.g, u = this.use(program).u; this.where(t); this.lattice(t); this.tex("uHeight", this.hTex); this.tex("uLife", this.lTex); this.tex("uGround", this.gTex);
    gl.uniform2i(u.uBaseH, ...t.bh); gl.uniform2i(u.uBaseL, ...t.bl); this.f("uFracH", ...t.fh); this.f("uFracL", ...t.fl); this.f("uSize", g.width, g.width / 2); gl.uniform1i(u.uOct, OCT); this.f("uTexel", texel);
    this.f("uG", g.gravityG); this.f("uWet", clamp(g.rainMm / 300, 0, 1)); this.craters(g); gl.uniform3iv(u.uBigC, t.bigC); gl.uniform3fv(u.uBigF, t.bigF); this.f("uSeaOn", this.wet ? 1 : 0); this.f("uPlants", g.plants.canopy ? 1 : 0); this.f("uTreeM", g.plants.canopy ? clamp(g.plants.canopy.crownM, 2, 20) : 8); this.f("uBend", g.relief === "measured" ? 0 : 1); this.f("uAirless", g.pressurePa < 2000 ? 1 : 0); this.f("uProbe", 0, 0, 0, 0); this.f("uTemp", ...g.warmC); this.f("uLapse", this.lapse); this.wide(t); this.landUniforms(t); this.each("bind", "height", t);
  }
  // How many cells hold a crater, where bowls give way to terraces and peaks, and the smallest crater the air lets through.
  craters(g) {
    const p = g.pressurePa, thin = clamp(1.15 - p / 1e5, .12, 1); this.f("uCrater", g.cratered ? thin * (g.rainMm > 20 || p > 2e4 ? .4 : 1) * (g.craters || 1) : 0);
    this.f("uDc", 18000 * .165 / Math.max(g.gravityG, .02) * (g.ground.kind === "ice" ? .15 : 1)); this.f("uDmin", 3000 * (p / 9.2e6) ** .6 + .4); this.gl.uniform1i(this.cur.u.uBig, g.relief === "measured" || g.color === "measured" ? 0 : BIG);
  }
  wide(t) { this.f("uWide", t.level < 5 || Math.hypot(t.n0[0], t.n0[2]) < 1e-9 ? 1 : 0); }
  bake(t) {
    const gl = this.gl, g = this.g; this.place(t); const lent = this.lend(t); if (lent) { t.tex = lent; t.lent = true; t.base = 0; t.born = this.time; return; } t.lent = false; if (!this.sewn) t.base = this.footing(t); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(this.empty); gl.viewport(0, 0, TEX, TEX);
    const texel = t.texel = this.R * t.span / INNER * .82; gl.bindFramebuffer(gl.FRAMEBUFFER, this.scratchF); if (!this.sewn) { this.heightPass(t, texel); gl.drawArrays(gl.TRIANGLES, 0, 3); }
    t.tex = this.free.pop() || [this.texture(TEX, TEX, gl.R32F, 0, 0, null, { nearest: true }), this.texture(TEX, TEX, gl.RGB10_A2, 0, 0, null, {}), this.texture(TEX, TEX, gl.RGBA8, 0, 0, null, {}), this.texture(TEX, TEX, gl.R8, 0, 0, null, {})];
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.bakeF); t.tex.forEach((x, i) => gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0 + i, gl.TEXTURE_2D, x, 0)); gl.drawBuffers(t.tex.map((_, i) => gl.COLOR_ATTACHMENT0 + i));
    this.use(this.dry ? "colorDry" : "color"); this.where(t); this.lattice(t); this.tex("uH", this.scratch[0]); this.tex("uA", this.scratch[1]); this.tex("uB", this.scratch[2]); this.tex("uC", this.scratch[3]); this.tex("uSeen", this.sTex); this.f("uMeasured", this.seen ? 1 : 0); this.wide(t);
    if (this.seen) { const s = this.seen / g.width, u = (t.bh[0] + t.fh[0] + .5) * s - .5, v = (t.bh[1] + t.fh[1] + .5) * s - .5, a = Math.floor(u), b = Math.floor(v), c = this.cur.u; gl.uniform2i(c.uBaseC, a, b); this.f("uFracC", u - a, v - b); }
    const c = g.plants.canopy, gr = g.plants.ground || c; this.f("uTexel", texel); this.f("uTemp", ...g.warmC); this.f("uLapse", this.lapse); this.f("uSeaOn", this.wet ? 1 : 0); this.f("uSeaIce", g.shares.ice > 0 ? 1 : 0); this.f("uEarth", g.name === "Earth" && g.relief === "measured" ? 1 : 0); this.f("uSnow", g.rainMm > 20 ? 1 : 0); this.f("uPlants", gr ? 1 : 0); this.f("uTreeM", c ? clamp(c.crownM, 2, 20) : 8); this.f("uBare", gr ? 0 : 1); this.f("uAirless", g.pressurePa < 2000 ? 1 : 0);
    this.v3("uSoil", g.ground.soil); this.v3("uRock", g.ground.rock); this.v3("uSand", g.ground.sand); this.v3("uLeaf", c ? c.leafColor : [0, 0, 0]); this.v3("uHerb", gr ? gr.leafColor : [0, 0, 0]); this.v3("uSea", [.0025, .011, .024]); this.each("bind", "color", t); gl.drawArrays(gl.TRIANGLES, 0, 3);
    if (!this.dry) this.each("baked", t); this.live++; t.born = this.time; t.fresh = true;
  }
  footing(t) { let q = t; while (q && q.h0 === undefined) q = q.parent; return q ? Math.round(q.h0) : 0; }
  // One tile takes a slow phone most of a second: there its heights are drawn in strips, one a frame, and the picture goes on meanwhile.
  make(t) { if (!this.weak || this.instant || this.o.manual || this.dry) return this.ready(t); if (!this.half) { this.half = { t, k: 0 }; this.strip(); } }
  strip() {
    const q = this.half, t = q.t, gl = this.gl; if (t.gone || t.tex || this.dry || this.g !== (q.g = q.g || this.g)) { this.half = null; return; } if (!q.k) { this.place(t); if (this.lend(t)) { this.half = null; return this.ready(t); } t.base = this.footing(t); }
    gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(this.empty); gl.viewport(0, 0, TEX, TEX); gl.bindFramebuffer(gl.FRAMEBUFFER, this.scratchF); this.heightPass(t, t.texel = this.R * t.span / INNER * .82);
    const a = Math.round(TEX * q.k / STRIPS), b = Math.round(TEX * ++q.k / STRIPS); gl.enable(gl.SCISSOR_TEST); gl.scissor(0, a, TEX, b - a); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.disable(gl.SCISSOR_TEST);
    if (q.k === STRIPS) { this.half = null; this.sewn = true; try { this.ready(t); } finally { this.sewn = false; } }
  }
  // A layer may know a tile without baking it: {tex} that all such tiles share.
  lend(t) { if (this.dry) return null; for (const [, l] of this.layers) { const x = l.lend && l.lend(this, t); if (x) return x; } return null; }
  // Bakes a tile. Its height comes back later; until then it stands where its parent does.
  ready(t) {
    const hr = Math.min(t.rad * .7, 4500) + .3 + this.treeTop, slow = this.instant || this.o.manual; this.bake(t); if (t.level <= 5 || t.lent) return;
    const x = t.tex, gl = this.gl, put = v => { if (t.tex !== x) return; t.h0 = v[0] + t.base; t.hr = hr; this.heir(t); }; gl.bindFramebuffer(gl.FRAMEBUFFER, this.bakeF);
    if (slow) { const v = new Float32Array(4); gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.readPixels(EDGE + INNER / 2, EDGE + INNER / 2, 1, 1, gl.RGBA, gl.FLOAT, v); put(v); } else { this.px = EDGE + INNER / 2; this.later(put); this.px = 0; }
  }
  heir(t) { if (t.kids) for (const k of t.kids) if (!k.tex) { k.h0 = t.h0; k.hr = t.hr; this.heir(k); } }           // those not made yet stand where their parent does
  // Forgets the tiles finer than so many metres a pixel: a layer has something new to put on them.
  forget(texel) { const f = t => { if (t.kids) { if (t.texel < texel) { t.kids.forEach(k => this.release(k)); t.kids = null; } else t.kids.forEach(f); } }; this.roots.forEach(f); this.probes.clear(); this.still = false; }
  release(t) { if (t.kids) t.kids.forEach(k => this.release(k)); t.kids = null; this.each("forget", t); if (t.tex) { if (!t.lent) { this.free.push(t.tex); this.live--; } t.tex = null; } if (t.land) { this.gl.deleteTexture(t.land.tex); t.land = null; } t.gone = true; }
  // `sharpness`: the drawn ground against its final detail, 1 when every tile is as fine as the screen can show (detail.js tells it).
  // The tiles to draw and the tiles still missing. With `ahead` the same question for a camera that is closer and turned aside.
  select(ahead = 1) {
    const cam = this.eye, R = this.R, out = [], want = [], redo = this.redo = [], rc = len(cam), low = Math.min(this.g.heightM[0], 0), top = Math.max(this.g.heightM[1] * 1.15 + 400, this.dry ? -low * 1.15 : 0), rl = R + Math.min(0, low) * (this.wet ? 0 : 1) - 200; let horizon = Math.sqrt(Math.max(rc * rc - rl * rl, 0)) + Math.sqrt(Math.max((R + top) ** 2 - rl * rl, 0));
    if (this.dry) horizon = this.sight; const fr = this.planes, k = this.focal / this.sharp / this.ease * ahead, wide = ahead > 1 ? .22 : 0; this.tick = (this.tick || 0) + 1; let held = 0;
    // Ground beside the picture that stands between the sun and the picture: it throws shadows into it.
    const sun = this.sunDir, side = this.casts() && ahead === 1 ? 27 * Math.max(this.altitude, this.cam.dist * .35) : 0, cast = [], late = []; let lack = 0;
    const aside = (t, rel, d, rad) => { if (!side || t.level < 6) return; const a = dot(rel, sun); if (a < -rad - side || Math.sqrt(Math.max(d * d - a * a, 0)) > rad + side) return; t.used = this.tick; if (t.tex) cast.push(t); else late.push(t); };
    const visit = t => {
      const old = t.tex && t.on !== undefined && this.lands && t.on !== this.landOf(t), dim = t.h0 === undefined || old;   // measured heights came after the tile was made: where it stood says nothing any more. Taken at its word it would be out of the picture for good, a black hole in the ground
      const rel = add(mulS(t.c, R + (t.h0 === undefined ? 0 : t.h0)), cam, -1), d = len(rel), rad = t.rad + (dim ? top : Math.min(top, t.hr)); t.d = Math.max(d - t.rad * .75 - (dim ? top : 0), this.close); t.used = this.tick;   // a large tile has no height of its own yet: on Ceres the ground is 40 km above the sphere
      if (d - rad > horizon) return true; for (const p of fr) if (dot(p, rel) + p[3] < -rad - wide * d) { aside(t, rel, d, rad); return true; }
      if (this.landWait(t, ahead > 1 && len(rel) > t.size * 1.5 + this.altitude * .2) && !t.tex) { held++; return false; } if (!t.tex) { want.push(t); return false; } if (old || this.each("stale", t)) redo.push(t);
      const px = t.edge / t.d * k * clamp(Math.sqrt(2.2 * this.altitude / t.d), .5, 1);   // ground seen edge-on needs fewer texels
      if (px > 1 && t.level < 24 && t.edge > .0012) {
        if (!t.kids) t.kids = [[0, 0], [1, 0], [0, 1], [1, 1]].map(([a, b]) => { const n = this.tile(t.face, t.level + 1, t.x * 2 + a, t.y * 2 + b, t); n.h0 = t.h0; n.hr = t.hr; return n; });
        const mark = out.length, shade = cast.length, less = lack; let ok = true; for (const c of t.kids) ok = visit(c) && ok; if (ok) return true; out.length = mark; cast.length = shade; lack = less + 1 - 1 / px;
      }
      out.push(t); return true;
    };
    this.roots.forEach(t => { if (!t.tex) { this.bake(t); } visit(t); });
    want.sort((a, b) => a.level - b.level || a.d - b.d); if (ahead > 1) { const b = add(this.base, this.eye, -1), far = t => len(add(add(mulS(t.c, R + (t.h0 || 0)), cam, -1), b, -1)) / t.size; want.sort((a, b) => far(a) - far(b)); } else { this.pending = want.length + (this.held = held); this.sharpness = out.length ? 1 - lack / out.length : 0; this.casters = cast; this.late = late; } return [out, want];
  }
  refresh(budget) {
    const deadline = performance.now() + budget; let sel, baked = 0;
    if (this.weak) { const e = [...this.eye, ...this.axes.z], o = this.stood, rest = o && e.every((x, i) => Math.abs(x - o[i]) < (i < 3 ? this.altitude * 1e-3 : 1e-3)); this.stood = e; if (this.half) { this.strip(); if (rest) for (let i = 0; i < 2 && this.half; i++) this.strip(); baked = 1e3; } }   // nobody turns the picture: more of the tile in one frame
    for (let pass = 0; pass < 40; pass++) {
      sel = this.select(); if (!sel[1].length) break; let stop = false;
      for (const t of sel[1]) { if (baked >= 1e3) { stop = true; break; } this.make(t); baked++; if (performance.now() > deadline || (budget < 1e3 && baked >= this.room)) { stop = true; break; } }
      if (stop) { sel = this.select(); break; }
    }
    if (this.half) this.fading = true;
    // Heights that came late: the tile is made again and fades in over its parent.
    const redo = this.redo; if (redo.length && this.lands) this.probes.clear(); for (const t of redo) { if (!t.tex || t.gone) continue; if (!this.instant && (performance.now() > deadline || baked >= this.room)) { this.fading = true; break; } this.each("forget", t); if (!t.lent) { this.free.push(t.tex); this.live--; } t.tex = null; this.ready(t); t.from = this.time; baked++; }
    // What only throws shadows comes after what is seen.
    if (!this.pending && this.late.length) { let n = 0; for (const t of this.late) { if (this.half) break; this.make(t); n++; baked++; if (this.instant ? false : performance.now() > deadline || baked >= this.room) break; } if (n < this.late.length) this.fading = true; sel = this.select(); if (this.instant && this.late.length) this.pending = 1; }
    // Time left: what the next step down or a turn will show is made before it is asked for, so nothing arrives late.
    this.ahead = 0; if (!this.pending && !this.instant && this.live < this.maxTiles * .8 && this.beat < .03) { const next = this.select(1.9)[1]; this.ahead = next.length; for (const t of next) { if (performance.now() > deadline || this.half || baked >= Math.max(1, this.room >> 1)) break; this.make(t); baked++; this.ahead--; } }
    if (this.live > this.maxTiles) { const all = []; const walk = t => { if (t.kids) { t.kids.forEach(walk); if (t.kids.every(k => k.used < this.tick - 30 || (this.live > this.maxTiles * 1.5 && k.used < this.tick))) all.push(t); } }; this.roots.forEach(walk); all.sort((a, b) => Math.max(...a.kids.map(k => k.used)) - Math.max(...b.kids.map(k => k.used))); for (const t of all) { if (this.live < this.maxTiles * .85) break; if (t.kids) { t.kids.forEach(k => this.release(k)); t.kids = null; } } }
    if (!this.instant) this.ease = mix(this.ease, clamp(Math.sqrt(this.live / this.maxTiles), 1, 1.7), .02); else this.ease = 1;   // memory is finite: past the limit tiles are a little coarser
    this.baked = baked; return sel[0];
  }

  /* ----- under water: sea.js, asked for above a sea ----- */
  dip() { if (!this.dipping) this.dipping = sea3d().then(() => { if (!this.dead) { this.sea = new window.GenesisSea.Sea(this); this.still = false; this.wake(); } }).catch(e => console.warn("orbit.js: no way under water:", e.message)); return false; }
  sink(to) { if (this.sea && this.sea.on) this.sea.sink(to); }                                   // the page's own slider of depth: 0 the surface, 1 the bed
  // Down to a depth in metres: view.dive({depth: 30}) at this place; go({lat, lon, depth, heading, look}) at another.
  async dive(o = {}) { if (o.lat !== undefined) this.go({ ...o, depth: undefined, distance: 40, tilt: 60 }); this.dip(); await this.dipping; if (this.sea) await this.sea.enter(o); return this; }

  /* ----- a frame ----- */
  fit() { // the canvas and its targets follow the page
    const c = this.canvas, full = Math.min(window.devicePixelRatio || 1, this.mobile ? 1.6 : 2), dpr = Math.min(full, Math.sqrt((this.mobile ? 1.1e6 : 4.2e6) / Math.max(1, c.clientWidth * c.clientHeight))) * this.scale, w = Math.max(2, Math.round(c.clientWidth * dpr)), h = Math.max(2, Math.round(c.clientHeight * dpr)), gl = this.gl;
    if (this.o.size) [this.w, this.h] = this.o.size; else { this.w = w; this.h = h; }
    if (c.width !== this.w || c.height !== this.h || !this.sceneF) { c.width = this.w; c.height = this.h; if (this.sceneF) { gl.deleteFramebuffer(this.sceneF); gl.deleteTexture(this.sceneC); gl.deleteTexture(this.sceneD); gl.deleteFramebuffer(this.lastF); gl.deleteTexture(this.lastC); }
      this.sceneC = this.texture(this.w, this.h, gl.RGBA16F, 0, 0, null, {}); this.sceneD = this.texture(this.w, this.h, gl.DEPTH_COMPONENT32F, 0, 0, null, { nearest: true }); this.sceneF = this.target([this.sceneC], this.sceneD); this.lastC = this.texture(this.w, this.h, gl.RGBA8, 0, 0, null, {}); this.lastF = this.target([this.lastC]); }
  }
  setup() {
    this.fit();
    // In orbit the planet sits where the page wants it; coming down, the target moves to the middle.
    const cam = this.cam, R = this.R, a = this.anchor, asp = this.w / this.h, fov = .62, th = this.ride && this.ride.th || Math.tan(fov / 2); let ox = 0, oy = 0;
    if (this.orbit) { const rad = Math.max(a.radius * 2 * th, .02), s = Math.sin(Math.atan(rad)); this.far = R / s - R; cam.dist = this.far * Math.exp(this.o.manual ? 0 : this.slack); }
{ const far = this.far || R * 5, to = this.orbit ? 1 : smooth(Math.log(far * .12), Math.log(far * .6), Math.log(cam.dist)), d = this.shift === null || this.o.manual ? 0 : to - this.shift; this.drift = Math.abs(d) > .002; this.shift = this.drift ? this.shift + d * .12 : to; }
    ox = (a.x - .5) * 2 * this.shift; oy = (.5 - a.y) * 2 * this.shift;
    if (this.guest && this.guest.aim) { ox += this.guest.aim(this); oy += this.guest.above || 0; } if (this.places) { const s = this.places.aim(); ox += s[0]; oy += s[1]; }                         // a panel over one side: the target moves to the middle of what is left
    const free = this.ride; if (free) { ox = free.ox; oy = free.oy; }                      // a camera carried by something that flies: {eye, x, y, z, ox, oy}
    const up = cam.dir, detail = clamp(cam.dist * .002, .01, 3000), stone = dir => this.orbit ? 0 : this.each("top", dir) || 0; this.ground = this.g.rocky && !this.orbit ? this.follow("base", up, detail) + (this.lift = mix(this.lift || 0, stone(up), this.o.manual ? 1 : .2)) : 0; if (!this.g.rocky || this.g.overcast && cam.dist > this.sky.deckAlt * 3) this.ground = this.g.overcast ? 0 : this.sky.deckAlt; if (this.guest && this.guest.lift) this.ground = this.guest.lift(this, this.ground);
    const s0 = this.slots.base; this.bedAt = this.wet && !this.orbit && s0 && s0.raw !== undefined ? s0.raw : 0; const swell = this.swell = this.orbit || this.ride ? 0 : this.layers.reduce((a, [, l]) => a + (l.height ? l.height(this) : 0), 0); this.ground += swell;   // a camera at sea rides on the waves
    let e0 = Math.abs(up[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], up)), n0 = cross(up, e0); const fwdH = unit(add(mulS(n0, Math.cos(cam.head)), e0, Math.sin(cam.head)));
    const back = unit(add(mulS(up, Math.cos(cam.tilt)), fwdH, -Math.sin(cam.tilt))); let base = mulS(up, R + this.ground), eye = add(base, back, cam.dist); if (free) { eye = free.eye; base = add(eye, free.z, -cam.dist); }
    let r = len(eye), clear = r - R; if (this.g.rocky && !this.orbit && clear < 20000 + Math.max(this.ground, 0)) { const ed = mulS(eye, 1 / r), g = this.follow("eye", ed, Math.max(cam.dist * .01, .02)) + swell + (this.lift2 = mix(this.lift2 || 0, stone(ed), this.o.manual ? 1 : .2)), m = Math.max(.012, Math.min(cam.dist * .12, 60)); if (clear < g + m) { eye = mulS(ed, R + g + m); r = R + g + m; } clear = r - R - g; }
    this.altitude = Math.max(clear, .01); this.eye = eye; this.base = base; const z = unit(add(eye, base, -1)), upv = free ? free.y : cam.tilt < .001 ? fwdH : up; let x = unit(cross(upv, z)); const y = cross(z, x);
    this.close = Math.max(.006, Math.min(cam.dist, this.altitude) * .55); const near = this.near0 = Math.max(.004, Math.min(cam.dist, this.altitude) * (cam.dist > R ? .5 : .16)), hz = Math.sqrt(Math.max(r * r - R * R, 0)), farZ = (cam.dist > R * .2 ? r + R * .1 : hz + Math.sqrt(2 * R * Math.max(this.g.heightM[1] * 1.2, 100)) + 2000) * 1.02;
    const K = this.K = 1 / Math.max(near, 1e-3), nn = near * K, ff = farZ * K; this.focal = this.h / 2 / th;
    const P = [1 / (th * asp), 0, 0, 0, 0, 1 / th, 0, 0, -ox, -oy, -(ff + nn) / (ff - nn), -1, 0, 0, -2 * ff * nn / (ff - nn), 0], Vw = [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, 0, 0, 0, 1]; this.VP = mul(P, Vw); this.inv = invert(this.VP); this.axes = { x, y, z, th, asp, ox, oy };
    const pl = (sx, sy) => { const k = sx ? 1 / (th * asp) : 1 / th, o = sx ? ox : oy, s = sx || sy, v = sx ? x : y; const n = add(mulS(v, s * k), z, -s * o - 1); const l = len(n); return [...mulS(n, 1 / l), 0]; }; this.planes = [pl(1, 0), pl(-1, 0), pl(0, 1), pl(0, -1)];
  }
  drawTiles(list, VP, K, main, own) {
    const gl = this.gl; gl.bindVertexArray(this.vao); this.m4("uVP", VP); this.f("uK", K); this.f("uR", this.R);
    for (const t of list) {
      this.where(t); const rel = add(mulS(t.n0, this.R + (own ? 0 : t.base)), this.eye, -1); this.v3("uRel", rel); const p = t.parent && t.parent.tex ? t.parent : null; if (main) { if (own) ; else if (t.last !== this.frames - 1) t.from = p && p.last === this.frames - 1 ? this.time : -1; if (!own) t.last = this.frames; } let fade = p && t.from >= 0 ? clamp((this.time - t.from) / .35, 0, 1) : 1; if (this.instant) fade = 1; if (fade < 1) this.fading = true; this.f("uFade", fade); this.f("uSkirt", main ? Math.min(t.size * .045, 6000) + (t.level < this.farLevel && t.level > this.farLevel - 6 ? this.treeTop : 0) : 0);
      this.tex("uTH", t.tex[0]); const q = p || t; this.tex("uPH", q.tex[0]); this.f("uBaseP", q.base - t.base); this.f("uPar", p ? (t.x & 1) * .5 : 0, p ? (t.y & 1) * .5 : 0, p ? .5 : 1); if (main) { this.tex("uTN", t.tex[1]); this.tex("uTC", t.tex[2]); this.tex("uPN", q.tex[1]); this.tex("uPC", q.tex[2]); this.tex("uTK", t.tex[3]); this.tex("uPK", q.tex[3]); if (own) own(t); else this.each("tile", t); } if (!own) { this.tex("uTB", t.bed || t.tex[0]); this.tex("uPB", q.bed || t.bed || t.tex[0]); this.f("uBed", t.bed ? 1 : 0); }
      gl.drawElements(gl.TRIANGLES, this.count, gl.UNSIGNED_SHORT, 0);
    }
  }
  casts() { return this.cam.dist < 1.2e6 && dot(unit(this.eye), this.sunDir) > -.05 && !this.g.overcast && this.g.rocky; }
  // A weak phone draws one box of shadows in a frame (a bit for each), and none while nothing moves; a box that no longer fits is drawn at once.
  boxesDue(list) {
    const k = this.kept = this.kept || [], view = Math.max(this.altitude, this.cam.dist * .35); let due = 0, sum = list.length; for (const t of list) sum = (sum * 31 + (t.serial = t.serial || ++serial)) % 1e9;
    for (let i = 0; i < 3; i++) if (!k[i] || Math.abs(Math.log(view / k[i].view)) > .3 || len(add(this.eye, k[i].eye, -1)) > k[i].r * .2 || dot(k[i].s, this.sunDir) < 1 - 1e-6) due |= 1 << i;
    const e = [...this.eye, sum], o = this.lastEye; this.lastEye = e; this.owed = o && e.every((v, i) => v === o[i]) ? Math.max(0, this.owed - 1) : 3;
    if (!due && (this.owed || this.frames % 12 === 0)) due = 1 << (this.box = ((this.box || 0) + 1) % 3); return due;
  }
  shadows(list) {
    if (this.casters) list = list.concat(this.casters); const c = this.cam, gl = this.gl; this.SM = []; this.SR = [0, 0, 0]; this.SB = [0, 0, 0]; this.shadowOn = this.casts(); if (!this.shadowOn) return;
    const s = this.sunDir, sx = unit(cross(Math.abs(s[1]) > .9 ? [1, 0, 0] : [0, 1, 0], s)), sy = cross(s, sx), N = this.shadowSize, lazy = this.weak && !this.instant && !this.o.manual && !this.dry; if (!lazy) this.kept = null; const due = lazy ? this.boxesDue(list) : 7;
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.shadowF); if (due === 7) gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.6, 2.5); this.use("depth");
    const mid = add(this.base, this.eye, -1), view = Math.max(this.altitude, c.dist * .35);
    [1.1, 5, 26].forEach((f, i) => {
      if (!(due >> i & 1)) { const k = this.kept[i], d = add(this.eye, k.eye, -1), m = k.m.slice(); for (let j = 0; j < 3; j++) m[12 + j] += m[j] * d[0] + m[4 + j] * d[1] + m[8 + j] * d[2]; this.SR[i] = k.r; this.SB[i] = k.b; this.SM.push(...m); return; }   // the same box, seen from where the eye is now
      const r = this.SR[i] = Math.max(view * f, .15), deep = r * 16, snap = 2 * r / N; this.SB[i] = snap * .8 / deep;   // a box as deep as low light needs, no deeper: its depth has 24 bits
      const cen = i < 1 ? mid : add(mulS(mid, 1 / Math.max(len(mid), 1e-6)), [0, 0, 0]).map(v => v * Math.min(len(mid), r * .5));
      const eyeS = [dot(this.eye, sx), dot(this.eye, sy)], cx = Math.round((dot(cen, sx) + eyeS[0]) / snap) * snap - eyeS[0], cy = Math.round((dot(cen, sy) + eyeS[1]) / snap) * snap - eyeS[1], cz = dot(cen, s);
      const m = [sx[0] / r, sy[0] / r, -s[0] / deep, 0, sx[1] / r, sy[1] / r, -s[1] / deep, 0, sx[2] / r, sy[2] / r, -s[2] / deep, 0, -cx / r, -cy / r, cz / deep, 1]; this.SM.push(...m); if (lazy) this.kept[i] = { m, eye: this.eye, r, b: this.SB[i], s, view };
      const near = list.filter(t => { const p = add(mulS(t.c, this.R + (t.h0 || 0)), this.eye, -1), a = dot(p, sx) - cx, b = dot(p, sy) - cy; return Math.abs(a) < r + t.rad * 1.4 && Math.abs(b) < r + t.rad * 1.4; });
      gl.viewport(i * N, 0, N, N); gl.scissor(i * N, 0, N, N); gl.enable(gl.SCISSOR_TEST); if (due !== 7) gl.clear(gl.DEPTH_BUFFER_BIT); this.drawTiles(near, m, 1, false); if (this.woods.length && i < 2) this.drawPlants(m, 1, false); this.drawFar(m, 1, false, r * 1.5); this.each("shadow", m, i); if (this.guest && this.guest.shadow) this.guest.shadow(this, m, i); if (this.places) this.places.shadow(this, m, i); this.use("depth"); gl.disable(gl.SCISSOR_TEST);
    });
    gl.disable(gl.POLYGON_OFFSET_FILL);
  }
  // Under a closed sky the eye gets used to what light there is: the ground of Venus is not black, that of Titan is not white.
  dim(c, bright) { const k = this.g.overcast ? bright / Math.max(...c, 5) : 1; return c.map(v => v * k); }
  cloudUniforms() {
    const gl = this.gl, c = this.cam; this.tex("uCloud", this.cTex); this.tex("uFluff", this.fluff, gl.TEXTURE_3D); this.f("uDeck", ...this.deck); this.f("uDrift", 0);
    // The whole layer melts on the way down to it and is there again from below, with the sky open over the place: never a round hole seen from above.
    const [low, top] = this.deck, high = this.altitude, rocky = this.g.rocky && !this.orbit, k = rocky ? Math.max(smooth(top * 1.15, top * 8, high), smooth(top * .95, low, high)) : 1, p = this.base;
    this.f("uCover", (this.o.cover === undefined ? 1 : this.o.cover) * k); this.f("uClear", p[0], p[1], p[2], rocky && high < top ? 14000 : 0);
  }
  // What every program that is lit like the ground needs: star, air, shadows.
  light() {
    const gl = this.gl, g = this.g, mu = dot(unit(this.eye), this.sunDir); this.air(); this.cloudUniforms(); this.v3("uSun", this.sunDir); this.v3("uCam", this.eye); this.f("uTime", this.time); this.f("uAirless", g.pressurePa < 2000 ? 1 : 0); this.f("uWaves", g.pressurePa > 600 ? clamp(Math.sqrt(g.pressurePa / 101325), .35, 1.4) : 0); this.f("uPixel", 1 / this.focal); this.tex("uSkyE", this.skyE); this.tex("uShadow", this.shadowT); this.f("uShadowOn", this.shadowOn ? 1 : 0); this.v3("uSR", this.SR); this.v3("uSB", this.SB); if (this.SM.length) { const l = this.cur.u.uSM; if (l) gl.uniformMatrix4fv(l, false, this.SM); }
      const a = this.eye.map(v => v - Math.floor(v / 4096) * 4096); this.v3("uAnchorF", a); const gw = g.overcast ? 1 : 0, gl2 = this.dim(g.air.ground, 2.6 / Math.max(.05, dot(g.ground.soil, [.3, .59, .11]))); this.glow = [gl2[0] / 1000 * 3.2, gl2[1] / 1000 * 3.2, gl2[2] / 1000 * 3.2, gw * Math.max(.03, smooth(-.25, .5, mu)) * 14]; this.f("uGlow", ...this.glow);
  }
  // Eyes adapt: near the ground the exposure follows the light there; in the light of the lamp they no longer see by the stars.
  eyes(mu) { const low = smooth(4e6, 2e5, this.altitude), adapt = this.g.overcast ? 1.6 : 1 / clamp(Math.pow(Math.max(mu, 0) * .85 + .15 * smooth(-.15, .15, mu), .55), .16, 1) * (1 + 5 * smooth(-.08, -.26, mu)); return mix(1, adapt * (this.airless ? .8 : 1.2) * (this.lamp ? 1 - .85 * this.lamp.power * Lamp.pale(this.altitude) * smooth(-.03, -.12, mu) : 1), low); }
  // The searchlight: near the ground as bright as the day for the eye as it is now.
  beam() { if (!Lamp || !this.lamp && !this.torch) return; const E = this.sunE, R = len(this.eye) - this.altitude, guest = this.ride ? this.cam.dist : 0; this.torch = Lamp.beam(this.lamp, this.axes, (.21 * E[0] + .72 * E[1] + .07 * E[2]) * .8 * this.eyes(.7) / this.eyes(dot(unit(this.eye), this.sunDir)), d => guest || Math.min(Lamp.reach(this.eye, R, d), this.altitude * 9 + this.cam.dist * 2)); }
  frame(budget) { const p = this.places; if (p) p.step(); this.picture(budget); if (p) p.after(); }
  picture(budget) {
    if (this.sea ? this.sea.frame(budget) : this.wet && this.g.sea === "water" && this.altitude < 2e5 && this.dip()) return;   // under water sea.js draws
    const gl = this.gl, g = this.g; this.fading = false; this.collect(); this.setup(); this.beam(); this.each("begin"); const list = g.rocky && !(g.overcast && len(this.eye) > this.R + this.sky.deckAlt) ? this.refresh(budget) : (this.pending = 0, []);
    if (this.altitude < 9e4) this.plants(); this.stand(list); this.each("aim"); this.shadows(list); gl.bindFramebuffer(gl.FRAMEBUFFER, this.sceneF); gl.viewport(0, 0, this.w, this.h); gl.clearColor(0, 0, 0, 1); gl.clearDepth(1); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    const up = unit(this.eye), mu = dot(up, this.sunDir);
    if (list.length) { this.use(this.meshNear() ? "meshNear" : "mesh"); this.light(); this.each("bind", "mesh"); const dry = this.layers.some(([, l]) => l.hidden) ? list.filter(t => !this.each("hidden", t)) : list.slice(); for (const t of dry) t.way = len(add(mulS(t.c, this.R + (t.h0 || 0)), this.eye, -1)) - t.rad; dry.sort((a, b) => a.way - b.way);   // near first: what stands behind costs nothing
      this.drawTiles(dry, this.VP, this.K, true); this.drawPlants(this.VP, this.K, true); this.drawFar(this.VP, this.K, true); this.each("over", list); }
    this.each("draw"); if (this.guest) this.guest.draw(this);
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.lastF); gl.viewport(0, 0, this.w, this.h); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.empty); this.use("final"); this.air(); this.cloudUniforms(); this.tex("uColor", this.sceneC); this.tex("uDepth", this.sceneD); this.tex("uSkyE", this.skyE);
    this.m4("uInv", this.inv); this.v3("uCam", this.eye); this.v3("uSun", this.sunDir); this.f("uK", this.K); this.f("uSunR", Star().size(g.star.fluxEarth, g.star.temperatureK, 1)); this.f("uOver", g.overcast || !g.rocky ? 1 : 0); this.f("uRocky", g.rocky && this.altitude > 3e4 ? 1 : 0); this.f("uStars", mix(1, .75, this.shift)); this.f("uDazzle", mix(1, .15, smooth(4e6, 2e5, this.altitude) * Math.max(smooth(-.01, .06, mu), smooth(-.01, .03, mu + Math.sqrt(Math.max(0, 1 - (this.R / len(this.eye)) ** 2))) * smooth(.85, .95, -dot(this.axes.z, this.sunDir))))); this.f("uSteps", this.mobile ? 7 : 14); this.f("uDither", 0); this.f("uPix", 1 / this.focal); this.f("uVeil", mix(1, .14, smooth(20, 4e3, this.altitude))); this.f("uNear", smooth(3000, 100, this.altitude)); this.f("uReach", this.altitude * 9); this.v3("uWhite", this.white); this.v3("uStarCol", this.starCol); this.tex("uStarFace", this.starFace); this.tex("uMilky", this.band());
    this.f("uMarks", g.deckMarks !== undefined ? g.deckMarks : g.overcast ? 1 : 0); this.v3("uDeckCol", g.deckColor || (g.overcast ? [.86, .76, .55] : [.62, .80, .86])); const gg = this.dim(g.air.ground, 24); this.f("uFog", gg[0] / 1000 * 4.5, gg[1] / 1000 * 4.5, gg[2] / 1000 * 4.5, 9e-6 * Math.min(4, Math.sqrt(g.pressurePa / 1e6 + .1)));
    const facing = this.airless ? 0 : smooth(.8, .97, -dot(this.axes.z, this.sunDir)) * smooth(-.05, .02, mu) * smooth(4e6, 2e5, this.altitude);   // looking into the light of the air round the star
    this.f("uExposure", this.exposure * this.eyes(mu) * (1 - .78 * facing) * (1 + .75 * (this.woods.length ? smooth(1, 6, this.under || 0) : 0) * smooth(60, 15, this.altitude))); gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); this.use("edge"); this.tex("uColor", this.lastC); gl.drawArrays(gl.TRIANGLES, 0, 3); this.frames++;
  }
  // Everything the picture needs, at once; for stills and tests.
  capture() { this.instant = true; for (let i = 0; i < 12; i++) { this.frame(1e9); if (!this.pending) break; } this.frame(1e9); this.instant = false; return this.canvas; }
  wake() { if (!this.raf && !this.dead && this.g && this.visible && !document.hidden && !this.o.manual) { this.last = performance.now(); this.raf = requestAnimationFrame(t => this.loop(t)); } }
  // Keep it moving: a slow machine gets fewer pixels and fewer new tiles in a frame, never less ground.
  warm() { // the programs the ground needs are built while the planet still turns far away, one per frame; one that is not linked yet is waited for
    const wood = this.warmWood ? ["plantDepth", "plant", "farDepth", "far", "snap", "hollow"] : [], q = this.cold = this.cold || ["depth", ...wood], n = q[0]; if (!this.g.rocky || this.frames < 4) return; if (!n) { this.warmed = !this.layers.some(([, l]) => l.warm && l.warm(this)); return; } const gl = this.gl; if (!this.linked(n)) return;
    q.shift(); gl.bindFramebuffer(gl.FRAMEBUFFER, n === "plant" || n === "far" ? this.sceneF : this.shadowF); gl.enable(gl.DEPTH_TEST); this.use(n); for (let i = 0; i < 15; i++) { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, null); } if (n === "plant" || n === "far") this.tex("uShadow", this.shadowT);
    if (n === "depth") { gl.bindVertexArray(this.empty); gl.drawArrays(gl.TRIANGLES, 0, 3); } else this.warmWood(n); gl.disable(gl.DEPTH_TEST);
  }
  pace(dt) {
    if (dt > 1 || dt < .002 || this.frames < 90) return; const late = dt > this.beat * 1.7; this.lates = late ? (this.lates || 0) + 1 : 0; if (late && this.lates < 4) return;   // one slow frame is a hitch, four in a row are a load
    const b = this.beat = mix(this.beat, Math.min(dt, .25), .12); this.room = clamp(b > .032 ? this.room - 1 : b < .02 ? this.room + .2 : this.room, 1, this.mobile ? 3 : 20); this.since++;
    if (this.trial) { if (--this.trial.left) return; if (b > this.trial.beat * .9 && b < .045) { this.scale = this.trial.scale; this.hold = 900; } this.trial = null; return; }   // fewer pixels did not help: the screen itself is slow
    if (this.hold > 0) { this.hold--; return; }
    if (b > .024 && this.scale > .4) { if (this.since < 150) this.top = this.scale; this.trial = { scale: this.scale, beat: b, left: 20 }; this.scale = Math.max(.4, this.scale * clamp(Math.sqrt(.0165 / b), .65, .9)); this.good = 0; }
    else if (b < .0195 && this.scale < 1) { if (++this.good > (this.scale * 1.05 > this.top * .95 ? 1200 : 40)) { const next = Math.min(1, this.scale * 1.2); this.scale = this.scale < this.top * .95 && next > this.top * .95 && this.top < 1 ? this.top * .95 : next; if (next > this.top) this.top = 1; this.good = 0; this.since = 0; } } else this.good = 0;
  }
  loop(now) { // while it runs, raf is busy: a wake() from inside must not start a second loop
    this.raf = 0; if (this.dead || !this.visible || document.hidden) return; this.raf = -1;
    // Two frames may wait for the GPU, not more: a longer queue answers the hand seconds late and looks like a hang.
    const gl = this.gl, run = this.running; while (run.length && gl.getSyncParameter(run[0], gl.SYNC_STATUS) === gl.SIGNALED) gl.deleteSync(run.shift()); if (run.length > 1) { gl.flush(); this.raf = requestAnimationFrame(t => this.loop(t)); return; }
    const gone = (now - this.last) / 1000, dt = clamp(gone, 0, .1); this.last = now; this.time += dt; const calm = this.calm.matches, moved = [this.keysMove(dt), this.glide(dt), this.coast(dt), this.settle(dt)].some(Boolean);
    if (this.orbit && this.spinning && this.o.spin && !calm) { this.cam.dir = unit(rotate(this.cam.dir, [0, 1, 0], dt * .02)); if (!this.g.locked) this.sunDir = unit(rotate(this.sunDir, [0, 1, 0], dt * .02)); }
    const t0 = performance.now(); try { this.frame(this.mobile ? 6 : 9); } catch (e) { this.dead = true; console.error(e); if (this.o.onError) this.o.onError(e); return; }
    run.push(gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0)); this.warm(); this.pace(gone);
    if (this.o.onFrame) this.o.onFrame(this, dt, performance.now() - t0);
    const moving = moved || this.each("moving") || this.guest && this.guest.moving || this.places && this.places.moving || this.pending || this.ahead || this.fading || this.drift || (this.g.sea === "water" && !calm) || (this.orbit && this.spinning && this.o.spin && !calm); if (moving || !this.still) { this.still = !moving; this.raf = requestAnimationFrame(t => this.loop(t)); } else this.raf = 0;
  }

  /* ----- input ----- */
  pick(px, py) { // the ground under a canvas point, or null
    const a = this.axes, r = this.canvas.getBoundingClientRect(), x = ((px - r.left) / r.width * 2 - 1 - a.ox) * a.th * a.asp, y = (1 - (py - r.top) / r.height * 2 - a.oy) * a.th, d = unit(add(add(mulS(a.x, x), a.y, y), a.z, -1)), R = this.R + this.ground, e = this.eye, b = dot(e, d), c = (len(e) - R) * (len(e) + R), q = b * b - c; if (q < 0 || -b - Math.sqrt(q) < 0) return null; return add(e, d, -b - Math.sqrt(q));
  }
  leave() { this.orbit = false; if (this.climb && !this.climb.on) { this.climb = null; this.toDay = false; } this.spinning = false; this.still = false; this.wake(); }
  zoom(f, px, py) {
    if (!this.g || this.sea && this.sea.zoom(f, px, py)) return; const c = this.cam, min = this.g.rocky ? .02 : this.sky.deckAlt * .6, far = this.far || this.R * 5, max = Math.max(this.R * 5, far, this.reach || 0), was = c.dist; const p = px !== undefined && f < 1 ? this.pick(px, py) : null; this.leave(); const d = clamp(c.dist * f, min, max), k = 1 - d / c.dist; c.dist = d;
    if (p && k > 0) this.carry(unit(add(mulS(c.dir, 1 - k), unit(p), k))); if (f > 1) this.outward(was); else this.turnTo = null; this.still = false; this.wake(); if (f > 1 && c.dist > far * .68 && was < far) {   // `reach` lets a page go on outwards, past the overview
      this.orbit = true; this.slack = Math.log(c.dist / far); this.spinning = true; }
  }
  carry(n) {      // to another place with the same view: the heading is counted from the north, and beside a pole the north itself turns
    const c = this.cam, f = this.forward(), e = Math.abs(n[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)); c.dir = n; c.head = Math.atan2(dot(f, e), dot(f, cross(n, e)));
  }
  pan(dx, dy) { if (this.sea && this.sea.look(dx, dy)) return; const c = this.cam, a = this.axes; this.spinning = false; this.turnTo = this.climb = null; this.toDay = false; const k = (this.orbit ? this.altitude : c.dist) / (this.canvas.clientHeight / 2) * a.th / this.R, up = c.dir, s = 1 / Math.max(Math.cos(c.tilt), .35); if (this.orbit && Math.abs(bend(c.head)) < .2) { this.globe(dx * k, dy * k); return; } const fwd = unit(add(a.y, up, -dot(a.y, up))), fw = len(fwd) > .5 ? fwd : a.y; const t = add(mulS(a.x, -dx * k), fw, dy * k * s), l = len(t); if (l > 0) { const ax = cross(up, mulS(t, 1 / l)), n = unit(rotate(up, ax, Math.min(l, .5))); // carry the heading along
      const e = Math.abs(n[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)), no = cross(n, e), f = rotate(this.forward(), ax, Math.min(l, .5)); c.dir = n; c.head = Math.atan2(dot(f, e), dot(f, no)); } this.still = false; this.wake(); }
  globe(x, y) {   // in the overview the body turns as a globe on its axis: a pole comes to the middle, not beyond, or north would jump to the other side
    const c = this.cam, d = c.dir, lat = Math.asin(clamp(d[1], -1, 1)), top = Math.max(1.48, Math.abs(lat)), to = clamp(lat + clamp(y, -.5, .5), -top, top), lon = Math.atan2(-d[2], d[0]) - clamp(x / Math.max(Math.cos(lat), .35), -.5, .5);
    c.dir = [Math.cos(to) * Math.cos(lon), Math.sin(to), -Math.cos(to) * Math.sin(lon)]; this.still = false; this.wake();
  }
  forward() { const c = this.cam, u = c.dir, e = Math.abs(u[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], u)), n = cross(u, e); return unit(add(mulS(n, Math.cos(c.head)), e, Math.sin(c.head))); }
  turn(dx, dy) { if (this.sea && this.sea.look(dx, dy)) return; const c = this.cam; this.leave(); this.turnTo = null; c.head += dx * .005; c.tilt = clamp(c.tilt - dy * .005, 0, c.dist > this.R ? .6 : 1.56); }
  // The way down waits a little for the ground it leads to.
  glide(dt) { const c = this.cam; if (!this.speed || Math.abs(this.speed) < 1e-3) { this.speed = 0; return false; } const m = 6 * dt * clamp(1.3 - (this.pending || 0) / 90, .3, 1), f = Math.exp(clamp(this.speed * Math.min(1, dt * 9), -m, 6 * dt)); this.speed -= this.speed * Math.min(1, dt * 9); this.zoom(f, ...(this.at || [])); return true; }
  coast(dt) { const f = this.flick; if (!f || !f.free) return false; const k = Math.exp(-dt * 3.2); if (Math.hypot(f.x, f.y) < 12 || !this.g) { this.flick = null; return false; } this.pan(f.x * dt, f.y * dt); f.x *= k; f.y *= k; return true; }   // the planet keeps turning after the hand lets go
  keysMove(dt) { const k = this.keys; if (!k || !k.size || !this.g) return false; if (this.sea && (this.sea.on ? true : this.sea.fly(k, dt))) return this.sea.on ? this.sea.swim(k, dt) : true; const fast = k.has("shift") ? 5 : 1, s = 520 * dt * fast; let on = false; const go = (a, b) => { this.leave(); this.pan(a, b); on = true; };
    if (k.has("KeyW")) go(0, s); if (k.has("KeyS")) go(0, -s); if (k.has("KeyA")) go(s, 0); if (k.has("KeyD")) go(-s, 0); if (k.has("Equal") || k.has("NumpadAdd")) { this.zoom(Math.exp(-1.4 * dt * fast)); on = true; } if (k.has("Minus") || k.has("NumpadSubtract")) { this.zoom(Math.exp(1.4 * dt * fast)); on = true; }
    for (const [q, a] of [["KeyJ", 1], ["KeyL", -1]]) if (k.has(q) && !this.g.locked) { this.sunDir = unit(rotate(this.sunDir, [0, 1, 0], a * dt * .5)); on = true; } return on; }
  // The two sticks of touch.js, -1..1: the left one is W A S D by degrees, the right one turns the head and leaves the eye where it is.
  drive(x, y, dt) {
    const keys = this.keys; if (!keys || !this.g) return; const c = this.cam, h = Math.max(this.altitude, .5), a = this.axes, usual = a ? 520 * c.dist * a.th / (this.canvas.clientHeight / 2) / Math.max(Math.cos(c.tilt), .35) : 1;
    const k = this.sea && this.sea.on ? 2.2 : Math.min(2.2, (h * 2 + 1.5) / usual);      // a low look at the horizon would else fly far too fast
    for (const [v, more, less] of [[y, "KeyW", "KeyS"], [x, "KeyD", "KeyA"]]) if (v) { this.keys = new Set([v > 0 ? more : less]); this.keysMove(dt * k * Math.abs(v)); } this.keys = keys;
    const s = this.sea; if (s && s.on && y > 0 && s.y > -.25 && s.el > .12) this.zoom(Math.exp(1.4 * dt)); this.still = false; this.wake();      // swimming up through the surface
  }
  gaze(x, y, dt) {
    if (!this.g) return; if (this.sea && this.sea.on) { this.sea.look(-x * 420 * dt, y * 330 * dt); return; } const c = this.cam; if (this.orbit || c.dist > this.R * .1) return this.turn(x * 260 * dt, -y * 180 * dt);
    this.leave(); this.turnTo = null; [c.dir, c.dist] = lookAround(c, this.forward(), x * 1.3 * dt, y * .9 * dt, this.R, () => this.forward()); this.still = false; this.wake();
  }
  // Hands on or off. Off, the planet only turns: wheel, swipes and clicks belong to the page.
  interact(on = true) {
    const had = !!this.off, c = this.canvas; if (this.off) { this.off.forEach(f => f()); this.off = null; this.keys = null; c.style.touchAction = ""; c.style.cursor = ""; if (document.activeElement === c) c.blur(); c.removeAttribute("tabindex"); }
    if (on) this.input(); else if (had && this.g) { this.home(); this.speed = 0; this.wake(); } return this;
  }
  input() {
    const c = this.canvas, on = (n, f, o) => { c.addEventListener(n, f, o); (this.off = this.off || []).push(() => c.removeEventListener(n, f, o)); }, ptr = new Map(); let pinch = null; this.keys = new Set(); c.style.touchAction = this.o.touch || "none"; if (!c.hasAttribute("tabindex")) c.tabIndex = 0; c.style.outline = "none";
    on("wheel", e => { if (!this.g || ((this.o.wheel ? this.o.wheel === "focus" : c.clientHeight < innerHeight * .9) && document.activeElement !== c && !e.ctrlKey)) return; e.preventDefault(); this.at = [e.clientX, e.clientY]; this.speed = clamp((this.speed || 0) + clamp(e.deltaY * (e.deltaMode ? 30 : 1), -160, 160) * (e.ctrlKey ? .008 : .0024), -2.4, 2.4); this.wake(); }, { passive: false });
    on("pointerdown", e => { c.focus({ preventScroll: true }); c.setPointerCapture(e.pointerId); ptr.set(e.pointerId, [e.clientX, e.clientY]); pinch = null; this.flick = null; this.speed = 0; });
    on("pointermove", e => { const p = ptr.get(e.pointerId); if (!p || !this.g) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; if (ptr.size === 1) { ptr.set(e.pointerId, [e.clientX, e.clientY]); if (e.buttons & 6 || e.ctrlKey || e.altKey) this.turn(dx, dy); else { this.pan(dx, dy); const f = this.flick || (this.flick = { x: 0, y: 0, t: e.timeStamp }), q = Math.max((e.timeStamp - f.t) / 1000, .004), w = Math.min(1, q * 18); f.x = mix(f.x, dx / q, w); f.y = mix(f.y, dy / q, w); f.t = e.timeStamp; } return; }
      ptr.set(e.pointerId, [e.clientX, e.clientY]); const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]), an = Math.atan2(b[1] - a[1], b[0] - a[0]), m = [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]; if (pinch) { this.zoom(clamp(pinch.d / d, .5, 2), m[0], m[1]); let w = an - pinch.an; w = Math.atan2(Math.sin(w), Math.cos(w)); if (!this.orbit) { this.cam.head -= w; this.turn(0, m[1] - pinch.m[1]); } } pinch = { d, an, m }; });
    const up = e => { ptr.delete(e.pointerId); pinch = null; const f = this.flick; if (f && !ptr.size && e.timeStamp - f.t < 80 && !this.calm.matches) { const v = Math.hypot(f.x, f.y), m = Math.min(1, 2600 / (v + 1)); f.x *= m; f.y *= m; f.free = true; this.wake(); } else this.flick = null; }; on("pointerup", up); on("pointercancel", up); on("contextmenu", e => e.preventDefault()); on("dblclick", e => { this.at = [e.clientX, e.clientY]; this.speed = -2; this.wake(); });
    on("keydown", e => { if (e.metaKey || !this.g) return; if (e.key === "Shift") this.keys.add("shift"); else if (e.code === "Home" || e.code === "KeyO") this.rise(); else if (e.code === "KeyH") { this.leave(); this.cam.tilt = this.cam.tilt > 1.3 ? .3 : 1.45; } else if (/^(Key[WASDJL]|Equal|Minus|Numpad(Add|Subtract))$/.test(e.code)) this.keys.add(e.code); else return; e.preventDefault(); this.still = false; this.wake(); });
    on("keyup", e => { this.keys.delete(e.key === "Shift" ? "shift" : e.code); }); on("blur", () => this.keys.clear());
  }
  dispose() { if (this.sea) this.sea.dispose(); this.dead = true; cancelAnimationFrame(this.raf); this.lands && this.lands.close(); this.watch.disconnect(); this.resize.disconnect(); document.removeEventListener("visibilitychange", this.onVis); (this.off || []).forEach(f => f()); this.canvas.removeEventListener("webglcontextlost", this.onLost); const x = this.gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); }
}
// What sea.js and the layers build on: the shaders of the ground and the small tools.
const parts = { HEAD, NOISE, PLACE, MAP, LIGHT, CLOUD, SHADE, QUAD_VS, HEIGHT_FS, COLOR_FS, MESH_VS, flat, ROT, FACES, TAU, rotK, L0, OCT, INNER, EDGE, TEX, GRID, HERE, dot, add, cross, len, unit, mulS, clamp, mix, smooth, dirOf, latOf, lonOf, rotate, mul, invert, word, weave,
  // The ground's own program with the sea in it: ice on the water stays what the ground makes of it.
  sea(v) { const w = v.layers.find(([n]) => n === "water")[1].surface(parts); return weave(MESH_FS, [["water", { glsl: { "mesh.head": w.head, "mesh.surface": "  if(mat<.38) N=up;", "mesh.sea": w.sea } }]]).replace("\n", "\n#define SEA 1\n"); } };
const api = { mount(canvas, o = {}) { const v = new View(canvas, o); if (o.onMake) o.onMake(v); return o.maps ? v.show(o.maps) : v; }, distanceText, parts, GLSL: { HEAD, NOISE, LIGHT, CLOUD, SHADE, TORCH } };
if (typeof window !== "undefined") window.GenesisOrbit = api; if (typeof module !== "undefined") module.exports = api;
})();
