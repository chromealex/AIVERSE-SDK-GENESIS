/* Animals of the living planet: herds that graze, walk and stand on the ground of orbit.js, a layer of it (LAYERS there).
 *
 * Where a herd is belongs to the place, not to the camera: the planet is divided into cells of about a kilometre, the
 * number of a cell says whether a herd lives there, of which kind and how many. The kinds of a planet and the land they
 * keep to stand in WHO: on the Earth real species in the lands where they live, on other planets the bodies the model
 * works out for them. A planet whose air or heat does not let animals live (stage in globe.json) stays empty.
 *
 * The bodies come from examples/herds.py (fauna/): three levels of detail and the poses of every bone, so that one draw
 * call shows many animals, each in its own step. They stand on the tile the viewer draws, tilted with the slope.
 *
 *   view.fauna.near()    herds in sight: [{name, latin, real, count, distance, x, y}], nearest first; x, y on the canvas
 *   view.fauna.find()    a view of the nearest herd for view.go(), or null where nobody lives
 */
(function () {
"use strict";
const P = window.GenesisOrbit ? window.GenesisOrbit.parts : null, FILES = document.currentScript.src.replace(/[^/]*$/, "") + "fauna/", V = window.GENESIS_V || "";
const CELL = 1300, RANGE = 4500, TOP = 20000;          // metres: a cell of the planet, how far herds are kept, the height they appear below

/* Lands: [south, north, west, east] in degrees, or a list of them. Ground: what the maps must say about a place:
 * trees, grass, ice, sand from 0 to 1, warm the mean temperature in degrees. herd: from, to. */
const AFRICA = [[-26, -16, 13, 33], [-16, 5, 28, 40], [-20, -10, 21, 33], [5, 13, 8, 34], [8, 14, -14, 8]];
const steppe = c => c.trees < .75 && c.grass > .15 && c.ice < .3 && c.high < 3500;
const savanna = c => c.grass > .12 && c.sand < .6 && c.warm > 12 && c.high < 2600;
const tundra = c => c.trees < .7 && c.ice < .35 && c.warm < 17 && c.high < 1800;
const desert = c => c.trees < .35 && c.ice < .1 && c.high < 2200;
const woods = c => c.trees < .97 && c.ice < .15 && c.sand < .5 && c.warm > 10 && c.high < 2200;
const puna = c => c.trees < .6 && c.ice < .25 && c.high < 4500;
const air = c => c.ice < .2 && c.warm > 10 && c.high < 4000;
const open = c => c.trees < .8 && c.grass > .25 && c.ice < .2 && c.sand < .7;
const WHO = {
  "Earth": [
    { body: "zebra", name: "Бурчеллова зебра", lands: [[-26, -16, 13, 33], [-16, 6, 28, 40]], ground: savanna, herd: [6, 13], share: 4 },
    { body: "elephant", name: "Саванный слон", lands: AFRICA, ground: savanna, herd: [4, 9], share: 2 },
    { body: "giraffe", name: "Масайский жираф", lands: [[-9, 0, 30, 40]], ground: savanna, herd: [3, 7], share: 2 },
    { body: "bison", name: "Американский бизон", tone: .72, lands: [[31, 60, -116, -95]], ground: steppe, herd: [8, 16], share: 3 },
    { body: "horse", name: "Лошадь Пржевальского", lands: [[41, 51, 86, 119]], ground: steppe, herd: [5, 10], share: 2 },
    { body: "reindeer", name: "Северный олень", lands: [[60, 81, 5, 180], [60, 76, -168, -60], [60, 72, -55, -44]], ground: tundra, herd: [9, 18], share: 3 },
    { body: "deer", name: "Благородный олень", lands: [[36, 61, -10, 42], [44, 54, 42, 105]], ground: woods, herd: [4, 9], share: 2 },
    { body: "dromedary", name: "Одногорбый верблюд", lands: [[13, 34, -16, 60], [20, 30, 60, 76], [-31, -19, 118, 141]], ground: desert, herd: [5, 11], share: 2 },
    { body: "guanaco", name: "Гуанако", lands: [[-55, -36, -74, -63], [-36, -12, -72, -66]], ground: puna, herd: [5, 12], share: 2 },
    { body: "kite", name: "Чёрный коршун", lands: [[-34, 62, -17, 145], [-34, -10, 113, 150]], ground: air, herd: [3, 8], share: 1, fly: [6, 32] },
    { body: "vulture", name: "Гриф-индейка", lands: [[-54, 50, -125, -35]], ground: air, herd: [3, 7], share: 1, fly: [6, 32] },
  ],
  "Planet of an F star (hypothetical)": [
    { body: "planet-of-an-f-star-hypothetical.grazer", name: "Крупный травоядный", ground: open, herd: [6, 12], share: 5 },
    { body: "planet-of-an-f-star-hypothetical.predator", name: "Крупный хищник", hunts: true, ground: open, herd: [1, 2], share: 1 },
    { body: "planet-of-an-f-star-hypothetical.flyer", name: "Летающее животное", tone: .7, ground: air, herd: [5, 12], share: 1, fly: [6, 30] },
  ],
  "Super-Earth of a K star (hypothetical)": [
    { body: "super-earth-of-a-k-star-hypothetical.grazer", name: "Крупный травоядный", tone: .65, ground: open, herd: [6, 12], share: 5 },
    { body: "super-earth-of-a-k-star-hypothetical.predator", name: "Крупный хищник", tone: .65, hunts: true, ground: open, herd: [1, 2], share: 1 },
    { body: "super-earth-of-a-k-star-hypothetical.flyer", name: "Летающее животное", tone: .5, ground: air, herd: [5, 12], share: 1, fly: [6, 30] },
  ],
  "Kepler-452 b": [
    { body: "kepler-452b.grazer", name: "Крупный травоядный", ground: open, herd: [6, 12], share: 5 },
    { body: "kepler-452b.predator", name: "Крупный хищник", hunts: true, ground: open, herd: [1, 2], share: 1 },
    { body: "kepler-452b.flyer", name: "Летающее животное", tone: .7, ground: air, herd: [5, 12], share: 1, fly: [6, 30] },
  ],
};

/* ---------- shaders ---------------------------------------------------------------------------------- */
const VS = P && P.HEAD + P.PLACE + `
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aT; layout(location=3) in vec4 aC; layout(location=4) in vec4 aJ; layout(location=5) in float aM; layout(location=6) in vec4 aW;
layout(location=7) in vec4 aAt; layout(location=8) in vec4 aStep; layout(location=9) in vec4 aRow; layout(location=10) in vec4 aMix;   // place in the tile, heading, size; a metre east and north in the tile; rows of the pose now and before; how far between them, lift
uniform sampler2D uTH,uPH,uBones; uniform mat4 uVP; uniform vec3 uRel,uPar,uMiddle; uniform float uK,uFade,uHalf,uLong,uFine,uBase,uBaseP;
out vec3 vP; out vec3 vN; out vec3 vUp; out vec2 vT; out vec4 vC; out float vPart; out float vLow;
float bil(sampler2D m,vec2 q){ q=clamp(q,vec2(-${"" + 1}.),vec2(${P.INNER + 1}.))+${P.EDGE}.; vec2 f=floor(q); ivec2 i=ivec2(f); q-=f; return mix(mix(texelFetch(m,i,0).r,texelFetch(m,i+ivec2(1,0),0).r,q.x),mix(texelFetch(m,i+ivec2(0,1),0).r,texelFetch(m,i+ivec2(1,1),0).r,q.x),q.y); }
float ground(vec2 t){ float h=bil(uTH,t*${P.INNER}.); return uFade<1.?mix(bil(uPH,(uPar.xy+t*uPar.z)*${P.INNER}.)+uBaseP,h,uFade):h; }
mat4x3 bone(int j,float row){ int y=int(row+.5); vec4 a=texelFetch(uBones,ivec2(j*3,y),0),b=texelFetch(uBones,ivec2(j*3+1,y),0),c=texelFetch(uBones,ivec2(j*3+2,y),0); return mat4x3(a.x,b.x,c.x,a.y,b.y,c.y,a.z,b.z,c.z,a.w,b.w,c.w); }
mat4x3 pose(float row){ mat4x3 m=mat4x3(0.); for(int k=0;k<4;k++) if(aW[k]>0.) m+=bone(int(aJ[k]+.5),row)*aW[k]; return m; }
void main(){
  mat4x3 m=pose(aRow.x); if(uFine>0.){ m=m*(1.-aMix.x)+pose(aRow.y)*aMix.x; if(aMix.y>0.) m=m*(1.-aMix.y)+pose(aRow.z)*aMix.y; }
  vec3 q=m*vec4(aP*uHalf+uMiddle,1.)*aAt.w, g=mat3(m)*aN.xyz;
  vec3 up; vec3 d=offs(aAt.xy,up); vec3 e=normalize(abs(up.y)<.9999?vec3(up.z,0,-up.x):vec3(1,0,0)), f=cross(up,e), w=e*sin(aAt.z)+f*cos(aAt.z), s=cross(up,w);
  float h=ground(aAt.xy); if(aMix.z<=0.){ // the legs stay upright, the body follows the slope
    float l=uLong*.35*aAt.w; vec2 dw=(aStep.xy*sin(aAt.z)+aStep.zw*cos(aAt.z))*l, ds=(aStep.xy*cos(aAt.z)-aStep.zw*sin(aAt.z))*l*.5;
    float gz=clamp((ground(aAt.xy+dw)-ground(aAt.xy-dw))/(2.*l),-.7,.7), gx=clamp((ground(aAt.xy+ds)-ground(aAt.xy-ds))/l,-.7,.7); q.y+=gz*q.z+gx*q.x; g=vec3(g.x-gx*g.y,g.y,g.z-gz*g.y); }
  vP=uRel+d*(uR+uBase)+up*(h+q.y+aMix.z)+s*q.x+w*q.z; vN=s*g.x+up*g.y+w*g.z; vUp=up; vT=aT; vC=vec4(aC.rgb*aC.rgb,aMix.w); vPart=aM; vLow=clamp(q.y/(uHalf*aAt.w),0.,1.);
  gl_Position=uVP*vec4(vP*uK,1.);
  /*depth*/
}`;
const FS = P && P.HEAD + P.NOISE + P.LIGHT + P.CLOUD + `
in vec3 vP; in vec3 vN; in vec3 vUp; in vec2 vT; in vec4 vC; in float vPart; in float vLow; layout(location=0) out vec4 o;
uniform vec3 uSun,uCam; uniform sampler2D uSkin,uSkyE; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn;
${P.SHADE}
void main(){
  vec3 up=normalize(vUp), G=normalize(vN), V=normalize(-vP), N=G, alb=vC.rgb; if(!gl_FrontFacing&&vPart>.5) N=G=-G;
  vec2 u=vec2(clamp(vT.x,.002,.998)*.5,vT.y), gx=dFdx(vT)*vec2(.5,1.), gy=dFdy(vT)*vec2(.5,1.); vec3 px=dFdx(vP), py=dFdy(vP);
  vec3 skin=textureGrad(uSkin,u,gx,gy).rgb, m=textureGrad(uSkin,u+vec2(.5,0.),gx,gy).rgb*2.-1.;
  if(vPart<.5){ alb*=skin*skin; // the picture is close to a square root of light
    vec3 a=cross(py,G), b=cross(G,px); vec2 du=dFdx(vT), dv=dFdy(vT); vec3 t=a*du.x+b*dv.x, c=a*du.y+b*dv.y; float k=inversesqrt(max(max(dot(t,t),dot(c,c)),1e-20)); N=normalize(t*k*m.x-c*k*m.y+G*max(m.z,.3)); }
  alb*=vC.a; float r=length(vP+uCam), mu=dot(up,uSun); vec3 T=transAt(max(r,uRg+1.),mu), skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb;
  float cs=1.; if(uDeck.w>0.&&mu>-.05){ vec3 w=vP+uCam; float e=hit(w,uSun,uRg+mix(uDeck.x,uDeck.y,.4)).y; vec2 cv=coverAt(normalize(w+uSun*max(e,0.)),1.); cs=1.-(.72*smoothstep(.38,.85,cv.x)+.06*cv.y)*uCover; }
  float nl=dot(N,uSun), day=smoothstep(-.02,.03,mu), sh=day>0.&&dot(G,uSun)>-.2?shade(G):0.; vec3 E=uSunE*T*day*cs;
  float hemi=.5+.5*dot(N,up), ao=mix(.45,1.,smoothstep(0.,.55,vLow))*mix(.6,1.,hemi);   // the belly and the legs see less sky
  vec3 L=alb/3.14159*(E*max(nl*.92+.08*step(0.,nl),0.)*sh+mix(skyE,vec3(dot(skyE,vec3(.33))),.4)*3.4*mix(.4,1.,hemi)*ao+E*max(mu,0.)*vec3(.17,.155,.10)*(1.-hemi)*mix(1.,.6,sh)+E*max(mu,0.)*.10*ao);
  vec3 H=normalize(V+uSun); float nh=max(dot(N,H),0.), rim=pow(1.-max(dot(G,V),0.),4.);
  if(vPart>1.5) L+=E*sh*pow(nh,240.)*1.6+skyE*.02; else L+=E*sh*pow(nh,12.)*.012*max(nl,0.)+alb*(skyE*.35+E*sh*max(dot(-V,uSun),0.)*.35)*rim*ao;   // short hair shines a little at the edge
  L+=torchOn(vP,N,alb)*mix(.6,1.,ao); if(vPart>1.5) L+=torchShine(vP,N,240.);
  o=vec4(L,1); }`;
const DEPTH = P && P.HEAD + `void main(){}`;

/* ---------- herds ------------------------------------------------------------------------------------ */
const chance = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const within = (l, lat, lon) => (Array.isArray(l[0]) ? l : [l]).some(([s, n, w, e]) => lat >= s && lat <= n && (w <= e ? lon >= w && lon <= e : lon >= w || lon <= e));
const { dot, add, cross, len, unit, mulS, clamp, smooth, latOf, lonOf } = P || {};

class Fauna {
  constructor(view) {
    this.v = view; this.bodies = new Map(); this.cells = new Map(); this.kinds = []; this.asks = []; this.shown = []; this.at = -1;
    view.program("fauna", VS, FS); view.program("faunaDepth", VS.replace("/*depth*/", "gl_Position.z=max(gl_Position.z,-gl_Position.w);"), DEPTH);   // what stands nearer to the sun than the box is pressed onto its lid
  }
  show(g) {
    this.cells.clear(); this.shown = []; this.asks = []; this.life = null; this.reading = null; this.index = null; this.at = -1; this.level = Math.max(6, Math.round(Math.log2(2 * this.v.R / CELL)));
    this.kinds = g.stage === "animals" && g.rocky ? WHO[g.name] || [] : [];
  }
  /* The maps of life and ground on the CPU, read when the camera comes down for the first time. */
  read() {
    if (this.reading || !this.kinds.length) return this.reading || Promise.resolve(); const v = this.v, g = v.g, kinds = this.kinds;
    const pixels = async n => { const r = await fetch(v.path + n); if (!r.ok) throw new Error(n + ": " + r.status); const b = await createImageBitmap(await r.blob(), { colorSpaceConversion: "none", premultiplyAlpha: "none" }), c = new OffscreenCanvas(b.width, b.height), x = c.getContext("2d", { willReadFrequently: true }); x.drawImage(b, 0, 0); return { w: b.width, h: b.height, at: x.getImageData(0, 0, b.width, b.height).data }; };
    return this.reading = Promise.all([pixels("life.jpg"), pixels("ground.jpg"), fetch(FILES + "fauna.json" + V).then(r => r.json())]).then(([life, ground, index]) => { if (v.g !== g || v.dead) return; this.index = index; this.life = life; this.sand = ground; this.kinds = kinds.filter(k => index[k.body]); v.still = false; v.wake(); })
      .catch(e => console.warn("fauna.js: no animals:", e.message));
  }
  place(dir) { // what the maps say about a place
    const L = this.life, S = this.sand, g = this.v.g, lat = latOf(dir), lon = lonOf(dir), at = (m, k) => m.at[(clamp(Math.floor((90 - lat) / 180 * m.h), 0, m.h - 1) * m.w + clamp(Math.floor((lon + 180) / 360 * m.w), 0, m.w - 1)) * 4 + k] / 255;
    const w = g.width, h = w / 2, high = this.v.z[clamp(Math.floor((90 - lat) / 180 * h), 0, h - 1) * w + clamp(Math.floor((lon + 180) / 360 * w), 0, w - 1)];
    return { lat, lon, trees: at(L, 0), grass: at(L, 1), ice: at(L, 2), sand: at(S, 0), warm: g.warmC[0] + (g.warmC[1] - g.warmC[0]) * at(S, 1), high };
  }
  /* The cell of a direction: a square of the viewer's cube, always the same one. */
  cell(dir) {
    let f = 0, best = -9; P.FACES.forEach((F, i) => { const d = dot(F[0], dir); if (d > best) { best = d; f = i; } }); const F = P.FACES[f], n = 2 ** this.level, x = clamp(Math.floor((dot(dir, F[1]) / best + 1) / 2 * n), 0, n - 1), y = clamp(Math.floor((dot(dir, F[2]) / best + 1) / 2 * n), 0, n - 1);
    return { key: f + "/" + x + "/" + y, f, x, y, n };
  }
  herd(c, air = false) { // who lives in a cell, or null; the birds over it are a group of their own
    const v = this.v, seed = (Math.imul(c.x, 73856093) ^ Math.imul(c.y, 19349663) ^ Math.imul(c.f + 1, 83492791) ^ v.g.seed % 100003 ^ (air ? 0x5bd1e995 : 0)) | 0, rnd = chance(seed); const luck = rnd();
    const F = P.FACES[c.f], u = -1 + (c.x + .2 + .6 * rnd()) * 2 / c.n, w = -1 + (c.y + .2 + .6 * rnd()) * 2 / c.n, dir = unit(add(add(F[0], F[1], u), F[2], w)), here = this.place(dir); if (v.wet && here.high < 4 || luck > (air ? .45 : .66 * (1 - .75 * here.trees))) return null;   // herds keep to open land
    const list = this.kinds.filter(k => !k.fly !== air && (!k.lands || within(k.lands, here.lat, here.lon)) && k.ground(here)), sum = list.reduce((s, k) => s + k.share, 0); if (!sum) return null;
    let pick = rnd() * sum, kind = list[0]; for (const k of list) { pick -= k.share; if (pick <= 0) { kind = k; break; } }
    const e = Math.abs(dir[1]) > .9999 ? [1, 0, 0] : unit(cross([0, 1, 0], dir)), n = cross(dir, e), size = kind.herd[0] + Math.floor(rnd() * (kind.herd[1] - kind.herd[0] + 1)), b = this.index[kind.body], room = b.long * (kind.room || 1.9) * Math.sqrt(size);
    const h = { kind, dir, e, n, goal: [0, 0], wait: 20 + 60 * rnd(), rnd, reach: 130, checked: 0, dry: null, room, face: rnd() * P.TAU, all: [], base: here.high };
    for (let i = 0; i < size; i++) { const young = i > 1 && rnd() < .2, r = room * Math.sqrt((i + .5) / size), a = i * 2.39996 + rnd(), grazes = rnd() < .62 && !kind.hunts;
      h.all.push({ x: r * Math.cos(a) + rnd() * 2, y: r * Math.sin(a) * .8 + rnd() * 2, yaw: h.face + (rnd() - .5) * 2.2, size: (young ? .52 + .2 * rnd() : .92 + .14 * rnd()), tint: (.88 + .24 * rnd()) * (kind.tone || 1), does: grazes ? "graze" : "idle", t: rnd() * 14, left: 3 + rnd() * 18, was: null, mix: 0, beat: .9 + .2 * rnd(), lift: 0 }); }
    if (kind.fly) for (const m of h.all) { const a = rnd() * P.TAU; m.round = (22 + 26 * rnd()) * Math.max(1, b.speed / 9) ** 1.5; m.x = m.round * Math.cos(a) + 40 * (rnd() - .5); m.y = m.round * Math.sin(a) + 40 * (rnd() - .5); m.yaw = -a; m.does = "soar"; m.size = .94 + .1 * rnd(); m.left = 4 + 30 * rnd(); m.lift = kind.fly[0] + rnd() * (kind.fly[1] - kind.fly[0]); }
    return h;
  }
  spot(h, x, y) { return unit(add(add(h.dir, h.e, x / this.v.R), h.n, y / this.v.R)); }
  /* Is there dry, even ground for the whole herd? One height at a time comes back from the GPU, a few frames later. */
  survey(h) {
    const ask = [[0, 0], [70, 0], [-70, 0], [0, 70], [0, -70], [130, 130], [-130, 130], [130, -130], [-130, -130]], v = this.v, g = v.g; h.heights = h.heights || [];
    // birds only need to know how high they are
    const judge = z => { h.heights.push(z); if (h.kind.fly) { h.base = Math.max(z, v.wet ? 0 : z); h.dry = true; return; } if (v.wet && z < 1.5 && h.heights.length < 6) h.dry = false; if (h.heights.length === 1) h.base = z; else if (h.heights.length < 6 && Math.abs(z - h.heights[0]) > 28) h.dry = false; if (h.heights.length === ask.length && h.dry === null) { h.dry = true; if (v.wet && Math.min(...h.heights) < 1.5) h.reach = 45; } };
    while (h.dry === null && h.checked < ask.length) { const [x, y] = ask[h.checked++], d = this.spot(h, x, y); if (v.instant || v.o.manual) { judge(v.height(d, 2)); continue; }
      v.probe(d, 2); v.later(q => { if (v.g === g) { judge(q[0] + q[1]); v.still = false; } }); return true; }
    return h.dry === null;
  }

  /* ----- models ----- */
  body(name) {
    let b = this.bodies.get(name); if (b) return b.levels ? b : null; b = {}; this.bodies.set(name, b); const v = this.v, gl = v.gl, i = this.index[name], get = async n => { const r = await fetch(FILES + n + V); if (!r.ok) throw new Error(n + ": " + r.status); return r.blob(); };
    Promise.all([get(name + ".bin").then(q => new Response(q.stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer()), get(name + ".webp").then(q => createImageBitmap(q, { colorSpaceConversion: "none", premultiplyAlpha: "none" }))]).then(([bin, pic]) => {
      if (v.dead) return; const d = new DataView(bin), n = d.getUint32(0, true), rows = d.getUint32(4, true), bones = d.getUint32(8, true), levels = []; let at = 16 + n * 8;
      for (let l = 0; l < n; l++) { const nv = d.getUint32(16 + l * 8, true), ni = d.getUint32(20 + l * 8, true), vao = gl.createVertexArray(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(bin, at, nv * 28), gl.STATIC_DRAW); at += nv * 28;
        [[0, 3, gl.SHORT, true, 0], [5, 1, gl.SHORT, false, 6], [1, 4, gl.BYTE, true, 8], [2, 2, gl.UNSIGNED_SHORT, true, 12], [3, 4, gl.UNSIGNED_BYTE, true, 16], [4, 4, gl.UNSIGNED_BYTE, false, 20], [6, 4, gl.UNSIGNED_BYTE, true, 24]].forEach(([k, c, t, norm, o]) => { gl.enableVertexAttribArray(k); gl.vertexAttribPointer(k, c, t, norm, 28, o); });
        for (let k = 7; k < 11; k++) { gl.enableVertexAttribArray(k); gl.vertexAttribDivisor(k, 1); } gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint8Array(bin, at, ni * 2), gl.STATIC_DRAW); at += ni * 2 + (ni * 2) % 4; levels.push({ vao, count: ni }); }
      gl.bindVertexArray(null); b.bones = v.texture(bones * 3, rows, gl.RGBA16F, gl.RGBA, gl.HALF_FLOAT, new Uint16Array(bin, at, bones * 12 * rows), { nearest: true }); b.skin = v.texture(pic.width, pic.height, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, pic, { mips: 9 });
      Object.assign(b, { facts: i, levels }); v.still = false; v.wake();
    }).catch(e => console.warn("fauna.js:", e.message)); return null;
  }

  /* ----- a frame ----- */
  gather() { // the herds around the camera
    const v = this.v, R = v.R; this.shown = []; if (!this.kinds.length || v.orbit || v.altitude > 3e5) return; if (!this.life) { this.read(); return; } if (v.altitude > TOP) return;
    const foot = unit(v.eye), look = unit(v.base), seen = new Set(), from = len(add(look, foot, -1)) * R < RANGE * 1.5 ? unit(add(foot, look)) : look, e = unit(cross(Math.abs(from[1]) > .99 ? [1, 0, 0] : [0, 1, 0], from)), n = cross(from, e), step = CELL * .6, k = Math.ceil(RANGE / step);
    for (let y = -k; y <= k; y++) for (let x = -k; x <= k; x++) { if (x * x + y * y > k * k) continue; const c = this.cell(unit(add(add(from, e, x * step / R), n, y * step / R))); if (seen.has(c.key)) continue; seen.add(c.key);
      for (const air of [false, true]) { const key = air ? c.key + "^" : c.key; seen.add(key); let h = this.cells.get(key); if (h === undefined) this.cells.set(key, h = this.herd(c, air)); if (!h) continue; h.d = len(add(mulS(h.dir, R + h.base), v.eye, -1)); if (h.dry === false) continue; this.body(h.kind.body); if (h.d < RANGE + 400 || h.dry === null) this.shown.push(h); } }     // from high up: models and places are made ready
    if (this.cells.size > 3000) for (const key of this.cells.keys()) if (!seen.has(key)) this.cells.delete(key);
    this.shown.sort((a, b) => a.d - b.d); if (this.stood && len(add(look, this.stood, -1)) * R > 20000 && !(v.goal || v.guest && v.guest.flight || v.places && v.places.flight)) this.cut = v.time; this.stood = look;     // put down at once: the ground is still coming too
  }
  live(h, dt) { // what every animal does
    const b = this.index[h.kind.body], rnd = h.rnd, all = h.all; if ((h.wait -= dt) < 0) { h.wait = 50 + 70 * rnd(); const a = h.face += (rnd() - .5) * 2; h.goal = [h.goal[0] + Math.sin(a) * 30, h.goal[1] + Math.cos(a) * 30]; const l = Math.hypot(...h.goal), most = Math.max(5, h.reach - h.room); if (l > most) { h.goal = h.goal.map(q => q * most / l); h.face += Math.PI * .8; } }
    if (h.kind.fly) { // circles to the left on a rising stream of air, now and then a few beats back towards its middle
      for (const m of all) { m.t += dt * m.beat; m.left -= dt; if (m.mix > 0) m.mix = Math.max(0, m.mix - dt / .7); const off = Math.hypot(m.x - h.goal[0], m.y - h.goal[1]);
        if (m.left < 0 || m.does === "soar" && off > 260) { m.was = [m.does, m.t]; m.mix = 1; m.does = m.does === "soar" ? "flap" : "soar"; m.t = 0; m.left = m.does === "soar" ? 14 + 30 * rnd() : 2 + 3 * rnd() + off / 90; }
        if (m.does === "soar") m.yaw -= dt * b.speed / (m.round || 30) * (1 - m.mix * .7); else { let turn = Math.atan2(h.goal[0] - m.x, h.goal[1] - m.y) - m.yaw; turn = Math.atan2(Math.sin(turn), Math.cos(turn)); if (off > 60) m.yaw += clamp(turn, -.7 * dt, .7 * dt); }
        m.x += Math.sin(m.yaw) * b.speed * dt; m.y += Math.cos(m.yaw) * b.speed * dt; m.lift = clamp(m.lift + dt * (m.does === "soar" ? .35 : -1.1), h.kind.fly[0], h.kind.fly[1]); }
      return; }
    const go = (m, does, left) => { m.was = [m.does, m.t]; m.mix = does === "lower" || does === "raise" || m.does === "lower" || m.does === "raise" ? 0 : 1; m.does = does; m.t = does === "walk" ? 0 : does === "graze" ? 0 : m.does === "idle" ? 0 : 0; m.left = left; };
    const feed = m => h.kind.hunts ? go(m, "idle", 3 + 6 * rnd()) : go(m, "lower", 1.25 / m.beat);
    for (const m of all) {
      m.t += dt * m.beat; m.left -= dt; if (m.mix > 0) m.mix = Math.max(0, m.mix - dt / .45);
      if (m.does === "walk") {
        const dx = m.to[0] - m.x, dy = m.to[1] - m.y, far = Math.hypot(dx, dy); let want = Math.atan2(dx, dy);
        for (const o of all) if (o !== m) { const x = m.x - o.x, y = m.y - o.y, l = Math.hypot(x, y), near = b.long * .6 * (m.size + o.size); if (l < near && (x * Math.sin(m.yaw) + y * Math.cos(m.yaw)) < 0) want += Math.sign(x * Math.cos(m.yaw) - y * Math.sin(m.yaw) || 1) * 1.1 * (1 - l / near); }
        let turn = want - m.yaw; turn = Math.atan2(Math.sin(turn), Math.cos(turn)); m.yaw += clamp(turn, -.55 * dt, .55 * dt); const v = b.speed * m.size * m.beat * dt; m.x += Math.sin(m.yaw) * v; m.y += Math.cos(m.yaw) * v;
        if (far < b.long * .5 || m.left < 0) go(m, "idle", 1.5 + 4 * rnd());
      } else if (m.left < 0) {
        if (m.does === "graze") go(m, "raise", 1.25 / m.beat);
        else if (m.does === "raise") go(m, "idle", 1 + 5 * rnd());
        else if (m.does === "lower") go(m, "graze", 7 + 20 * rnd());
        else { const off = Math.hypot(m.x - h.goal[0], m.y - h.goal[1]); if (off > h.room * 1.25 || rnd() < .34) { let to = null; for (let k = 0; k < 8 && !to; k++) { const a = rnd() * P.TAU, r = h.room * Math.sqrt(rnd()); to = [h.goal[0] + r * Math.cos(a), h.goal[1] + r * Math.sin(a)]; const ahead = Math.atan2(to[0] - m.x, to[1] - m.y) - m.yaw; if (Math.cos(ahead) < -.3 && k < 6 || all.some(o => o !== m && Math.hypot(o.x - to[0], o.y - to[1]) < b.long * 1.15) || this.trunk(h, to)) to = null; } if (to) { m.to = to; go(m, "walk", 45); } else feed(m); } else feed(m); }
      }
    }
  }
  trunk(h, to) { // does a tree of the viewer stand there?
    const v = this.v; if (!v.woods || !v.woods.length || !v.trees) return false; const d = this.spot(h, ...to), q = this.tile(d, t => v.woods.includes(t)); if (!q) return false; const s = v.trees.get(q.t); if (!s) return false; const size = v.R * q.t.span;
    for (let i = 0; i < s.n; i++) if (Math.hypot((s.at[i * 4] - q.u) * size, (s.at[i * 4 + 1] - q.v) * size) < 2.2) return true; return false;
  }
  /* The tile a direction falls on: the finest one that is on the screen, but wide enough for the whole animal. */
  tile(dir, good, least = 0) {
    const v = this.v; let f = 0, best = -9; P.FACES.forEach((F, i) => { const d = dot(F[0], dir); if (d > best) { best = d; f = i; } }); const F = P.FACES[f], a = dot(dir, F[1]) / best, b = dot(dir, F[2]) / best; let t = v.roots[f], hit = null;
    while (t && t.tex) { const u = (a + 1) / t.span - t.x, w = (b + 1) / t.span - t.y; hit = { t, u, v: w, a, b }; if (good && good(t) || !t.kids || t.span * v.R * .5 < least) break; const k = t.kids[(u >= .5 ? 1 : 0) + (w >= .5 ? 2 : 0)]; if (!k.tex) break; t = k; }
    return good && hit && !good(hit.t) && !least ? null : hit;
  }
  /* Where an animal stands: its direction, its place in the tile, how far a metre to the east and to the north go there.
   * Kept while the animal and the tile stay, or hundreds of them would cost more than the picture. */
  stand(h, m, mark, least) {
    const dir = this.spot(h, m.x, m.y), q = this.tile(dir, t => t.last === mark, least); if (!q) return null; const t = q.t;
    const F = P.FACES[t.face], w = dot(dir, F[0]) * this.v.R * t.span, go = x => { const c = dot(x, F[0]); return [(dot(x, F[1]) - q.a * c) / w, (dot(x, F[2]) - q.b * c) / w]; }, e = Math.abs(dir[1]) > .9999 ? [1, 0, 0] : unit(cross([0, 1, 0], dir));
    return { x: m.x, y: m.y, dir, q, e: go(e), n: go(cross(dir, e)) };
  }
  /* Every animal in sight in rows of 16 numbers, sorted by body, detail and tile. */
  rows(mark) {
    const v = this.v, R = v.R, runs = new Map(), size = v.focal;
    for (const h of this.shown) {
      if (h.dry !== true) continue; const f = this.index[h.kind.body], b = this.body(h.kind.body); if (!b) continue; h.seen = 0;
      const row = (does, t) => { const c = f.clips[does === "raise" ? "lower" : does], n = c[1], one = does === "lower" || does === "raise"; if (one) { const q = clamp(t / 1.25, 0, 1) * (n - 1), k = does === "raise" ? n - 1 - q : q, i = Math.min(Math.floor(k), n - 2); return [c[0] + i, c[0] + i + 1, k - i]; } const q = t / (does === "walk" ? f.beat : does === "flap" ? f.beat : does === "graze" ? 6.5 : 7.5) % 1 * n, i = Math.floor(q); return [c[0] + i % n, c[0] + (i + 1) % n, q - i]; };
      for (const m of h.all) {
        let at = m.at; if (!at || at.x !== m.x || at.y !== m.y || at.q.t.last !== mark) at = m.at = this.stand(h, m, mark, f.long * 5); if (!at) continue; const { dir, q } = at, t = q.t, rel = add(mulS(dir, R + (t.h0 === undefined ? h.base : t.h0) + m.lift), v.eye, -1), d = len(rel), tall = Math.max(f.top, f.long, f.wide || 0) * m.size, px = tall * size / d; if (px < 1.5 || d > RANGE + 500) { m.on = m.on || px < 3; continue; }
        m.out = false; for (const p of v.planes) if (dot(p, rel) + p[3] < -tall * 1.2 - (t.hr || 0) * .5) { m.out = true; break; } if (!m.on && !m.out && px > 6 && !v.instant && !v.o.manual && h.d < RANGE) { if (!(v.time - this.cut < 12)) continue; } m.on = true; if (!m.out) h.seen++;     // nobody appears before the eye: it waits until its place is out of the picture
        const l = px > (v.mobile ? 420 : 230) ? 0 : px > 46 ? 1 : 2, key = h.kind.body + "|" + l + "|" + t.face + "/" + t.level + "/" + t.x + "/" + t.y; let r = runs.get(key); if (!r) runs.set(key, r = { b, f, l, t, d, h, at: [], casts: [] });
        const now = row(m.does, m.t), was = m.mix > 0 && m.was ? row(...m.was) : null;
        (m.out ? r.casts : r.at).push(q.u, q.v, m.yaw, m.size, at.e[0], at.e[1], at.n[0], at.n[1], now[0], now[1], was ? was[0] : 0, 0, now[2], was ? m.mix * m.mix * (3 - 2 * m.mix) : 0, m.lift, m.tint);
      }
    }
    const all = []; this.runs = [...runs.values()].sort((a, b) => a.l - b.l || a.b.facts.top - b.b.facts.top); for (const r of this.runs) { r.first = all.length / 16; r.n = r.at.length / 16; r.whole = r.n + r.casts.length / 16; for (const x of r.at) all.push(x); for (const x of r.casts) all.push(x); }
    const gl = v.gl; this.buf = this.buf || gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, this.buf); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(all), gl.DYNAMIC_DRAW); this.count = all.length / 16;
  }
  step() { // once a frame
    const v = this.v; if (this.at === v.frames) return; this.at = v.frames; this.gather(); const dt = v.instant || v.calm.matches ? 0 : clamp(v.time - (this.time === undefined ? v.time : this.time), 0, .1); this.time = v.time;
    for (const h of this.shown) if (h.dry && dt) this.live(h, h.d < 1500 ? dt : dt); this.rows(v.frames - 1);
  }
  paint(VP, K, main, cascade) {
    const v = this.v, gl = v.gl; if (!this.runs || !this.runs.length) return; const q = v.use(main ? "fauna" : "faunaDepth"); v.m4("uVP", VP); v.f("uK", K); v.f("uR", v.R);
    if (main) { v.air(); v.cloudUniforms(); v.v3("uSun", v.sunDir); v.v3("uCam", v.eye); v.tex("uSkyE", v.skyE); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR); v.v3("uSB", v.SB); if (v.SM.length && q.u.uSM) gl.uniformMatrix4fv(q.u.uSM, false, v.SM); }
    gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); const texel = main ? 0 : 2 * v.SR[cascade] / v.shadowSize;
    for (const r of this.runs) {      // a tile may have been dropped since the herds were counted
      const n = main ? r.n : r.whole, t = r.t; if (!n || !t.tex || !main && (texel > r.f.top * .7 || r.d > v.SR[cascade] * 2.5 + 300)) continue; const m = r.b.levels[main ? r.l : Math.max(r.l, 1)], p = t.parent && t.parent.tex ? t.parent : null, fade = p && t.last >= v.frames - 1 && t.from >= 0 && !v.instant ? clamp((v.time - t.from) / .35, 0, 1) : 1;
      v.where(t); v.v3("uRel", add(mulS(t.n0, v.R + t.base), v.eye, -1)); v.f("uBaseP", (p || t).base - t.base); v.tex("uTH", t.tex[0]); v.tex("uPH", (p || t).tex[0]); v.f("uFade", fade); v.f("uPar", p ? (t.x & 1) * .5 : 0, p ? (t.y & 1) * .5 : 0, p ? .5 : 1);
      v.tex("uBones", r.b.bones); if (main) v.tex("uSkin", r.b.skin); v.v3("uMiddle", r.f.middle); v.f("uHalf", r.f.half); v.f("uLong", r.f.long); v.f("uFine", r.l < 2 ? 1 : 0);
      gl.bindVertexArray(m.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.buf); for (let k = 0; k < 4; k++) gl.vertexAttribPointer(7 + k, 4, gl.FLOAT, false, 64, r.first * 64 + k * 16); gl.drawElementsInstanced(gl.TRIANGLES, m.count, gl.UNSIGNED_SHORT, 0, n);
    }
    gl.bindVertexArray(null);
  }
  ask() { let left = this.v.instant || this.v.o.manual ? 99 : 6; for (const h of this.shown) if (h.dry === null) { this.survey(h); if (!--left) break; } }

  /* ----- for the page ----- */
  near() {
    const v = this.v, M = v.VP, K = v.K; if (!this.shown || v.orbit || this.at < v.frames - 2) return [];
    return this.shown.filter(h => h.dry && h.seen).map(h => { const f = this.index[h.kind.body], screen = m => { const p = add(mulS(this.spot(h, m.x, m.y), v.R + h.base + f.top * 1.15 + m.lift), v.eye, -1).map(q => q * K), w = M[3] * p[0] + M[7] * p[1] + M[11] * p[2] + M[15]; return [(M[0] * p[0] + M[4] * p[1] + M[8] * p[2] + M[12]) / w * .5 + .5, .5 - (M[1] * p[0] + M[5] * p[1] + M[9] * p[2] + M[13]) / w * .5, w]; };
      const at = h.all.filter(m => !m.out).map(screen).filter(q => q[2] > 0), x = at.reduce((a, q) => a + q[0], 0) / at.length, y = Math.min(...at.map(q => q[1]));   // over the middle of the herd, above the highest head
      return { name: h.kind.name, latin: f.latin || null, id: h.kind.id || null, real: v.g.name === "Earth", count: h.all.length, distance: h.d, x, y, front: at.length > 0 }; }).filter(h => h.front);
  }
  async find(body) { // the nearest herd on dry ground, looked for in widening rings
    const v = this.v, R = v.R; await this.read(); if (!this.life || !this.kinds.length) return null; const kind = this.kinds.find(k => k.body === body), L = kind && kind.lands, land = L && (Array.isArray(L[0]) ? L : [L]); let c = v.cam.dir;
    if (land && !within(land, latOf(c), lonOf(c))) c = land.map(([s, n, w, e]) => P.dirOf((s + n) / 2, (w + e) / 2)).sort((a, b) => dot(b, v.cam.dir) - dot(a, v.cam.dir))[0];   // a far land: from its middle
    const e = Math.abs(c[1]) > .99 ? [1, 0, 0] : unit(cross([0, 1, 0], c)), n = cross(c, e); let tries = 60; const flies = this.kinds.some(k => k.body === body && k.fly);
      for (let r = 0; r < Math.PI * R; r += r < 6000 ? 900 : r * .06) { const k = r ? Math.min(90, Math.max(8, Math.round(6.28 * r / 1100))) : 1;
        for (let i = 0; i < k; i++) { const a = i / k * P.TAU + r, s = Math.sin(r / R), dir = unit(add(add(mulS(c, Math.cos(r / R)), e, Math.cos(a) * s), n, Math.sin(a) * s)), q = this.cell(dir); let h = this.herd(q, flies); if (!h || h.dry === false || body && h.kind.body !== body) continue; if (flies && this.place(h.dir).trees > .12 + r / 2e6) continue;   // birds are looked at from a glade
          if (flies) { h.base = v.height(h.dir, 2); if (v.wet && h.base < 1.5) continue; h.dry = true; } if (h.dry === null) { if (!tries--) return null; const z = [[0, 0], [70, 0], [-70, 0], [0, 70], [0, -70]].map(([x, y]) => v.height(this.spot(h, x, y), 2)); if (v.wet && Math.min(...z) < 1.5 || Math.max(...z.map(q => Math.abs(q - z[0]))) > 28) { h.dry = false; this.cells.set(q.key, h); continue; } }
          if (flies) this.cells.set(q.key + "^", h).get(q.key + "^").all.forEach((m, i) => { m.lift = h.kind.fly[0] + i * 1.3; m.x = 15 * Math.sin(i * 2.4 + 1); m.y = i * 6 - 14; m.yaw = i % 2 ? 1.2 : -.9; });   // somebody comes to look: the flock is low and in front of them
          for (let i = 0; i < 80 && !this.body(h.kind.body); i++) await new Promise(r => setTimeout(r, 100));     // the model first, then the way there
          const f = this.index[h.kind.body], far = flies ? 45 : h.room * 1.5 + f.top * 5; return { lat: latOf(h.dir), lon: lonOf(h.dir), distance: far, tilt: flies ? 88 : 80, heading: 0, name: h.kind.name, latin: f.latin || null }; } }
      return null;
  }
  has() { return this.kinds.length > 0; }
}

(window.GenesisLayers = window.GenesisLayers || {}).fauna = {
  order: 50,
  ready(v) { v.fauna = new Fauna(v); if (v.g) v.fauna.show(v.g); },
  show(v, g) { if (v.fauna) v.fauna.show(g); },
  shadow(v, m, i) { v.fauna.step(); v.fauna.paint(m, 1, false, i); },
  draw(v) { v.fauna.step(); v.fauna.paint(v.VP, v.K, true); v.fauna.ask(); },
  moving(v) { const f = v.fauna; return f && !v.calm.matches && f.count > 0 || f && f.shown.some(h => h.dry === null); },
};
})();
