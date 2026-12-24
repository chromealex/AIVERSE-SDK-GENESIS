/* GENESIS: the places of known disasters on the Earth, and what is left of them on the sea floor.
 *
 *   The site tells which world is on the screen: 'genesis:land' {world: {id}, view, sky, spots} and 'genesis:leave'.
 *   GenesisPlaces.open(id);  GenesisPlaces.dive(id, part);  GenesisPlaces.show({world, view, sky, spots});  GenesisPlaces.hide();
 *
 * Data, models and their fields: docs/places.md. The planet's viewer calls view.places in every frame (atlas/orbit.js):
 * step() moves the camera, under(sea) draws the wrecks into the water of sea.js with its light, after() sets the marks.
 * `deeps` are the measured depths: the bed under a wreck lies there and not where the coarse map has it.
 * The panel looks like the one of the spacecraft and takes its style from craft/craft.css.
 */
(() => {
"use strict";
const TAU = Math.PI * 2, RAD = Math.PI / 180;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), mix = (a, b, t) => a + (b - a) * t, smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s], add = (a, b, s = 1) => [a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], len = a => Math.hypot(a[0], a[1], a[2]), unit = a => mul(a, 1 / (len(a) || 1));
const turned = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), d = dot(k, v) * (1 - c), x = cross(k, v); return [v[0] * c + x[0] * s + k[0] * d, v[1] * c + x[1] * s + k[1] * d, v[2] * c + x[2] * s + k[2] * d]; };
const dirOf = (lat, lon) => { const a = lat * RAD, o = lon * RAD; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
const northOf = d => cross(d, Math.abs(d[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], d))), nearer = (from, to) => from + ((to - from + Math.PI) % TAU + TAU) % TAU - Math.PI;
const HERE = (document.currentScript && document.currentScript.src || "").replace(/[^/]*$/, ""), V = window.GENESIS_V || "";
const T = window.T || Object.assign((t, v) => v ? t.replace(/\{(\w+)\}/g, (m, k) => v[k] ?? m) : t, { num: (x, d = 0) => Number(x).toLocaleString("ru-RU", { maximumFractionDigits: d }), locale: "ru-RU", onchange() {} });
const esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const calm = matchMedia("(prefers-reduced-motion: reduce)");
const KINDS = [["ship", "Корабли"], ["sub", "Подводные лодки"], ["air", "Воздух и космос"], ["tech", "Аварии"], ["volcano", "Вулканы"], ["seamount", "Подводные вулканы"], ["quake", "Землетрясения"], ["impact", "Удары из космоса"]];

/* ---------- words ---------------------------------------------------------------------------------------- */
function when(p) { if (p.when) return T(p.when); const [y, m, d] = p.date.split("-").map(Number); return new Intl.DateTimeFormat(T.locale, { year: "numeric", month: "long", ...(d ? { day: "numeric" } : {}), timeZone: "UTC" }).format(new Date(Date.UTC(y, m - 1, d || 1))); }
const year = p => p.when ? T(p.when) : p.date.slice(0, 4);
const people = p => { const d = p.dead; if (!d) return ""; if (d.length > 1) return T("от {a} до {b}", { a: T.num(d[0]), b: T.num(d[1]) }); return !d[0] ? T("никто") : T(p.more ? "больше {n}" : p.about ? "около {n}" : "{n}", { n: T.num(d[0]) }); };
const metres = m => m >= 1e3 ? T("{x} км", { x: T.num(m / 1e3, m < 1e4 ? 1 : 0) }) : T("{x} м", { x: T.num(m) });
const angle = (v, a, b) => T(v < 0 ? b : a, { x: T.num(Math.abs(v), 2) });

/* ---------- a wreck in the water ------------------------------------------------------------------------- */
const WRECK_VS = `layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; uniform mat4 uVP; uniform mat3 uM; uniform vec3 uRel; uniform float uK; out vec3 vP,vO,vNo; out vec4 vC;
void main(){ vO=aP; vNo=aN; vC=aC; vP=uM*aP+uRel; gl_Position=uVP*vec4(vP*uK,1); }`;
// What the sea does to steel, paint and wood: rust in layers and in runs down the sides, mud on whatever looks up,
// a skin of life where there is light and food. The numbers of the finishes are those of tools/places/wrecks.py.
const WRECK_FS = `layout(location=0) out vec4 o; uniform mat3 uM; uniform int uFin; uniform vec3 uTint; uniform float uSilt,uGrow,uPixel;
float nz(vec3 p,uint s){ return noised(ivec3(0),p,s).x; }
float fb(vec3 p,uint s,float foot){ float a=0.,w=.55,f=1.; for(int i=0;i<5;i++){ float k=smoothstep(.7,.2,f*foot); if(k<=0.) break; a+=w*k*nz(p*f+float(i)*7.3,s+uint(i)); w*=.55; f*=2.13; } return a; }
vec3 bump(vec3 n,vec3 p,float f,float amount,float foot,uint s){ float w=amount*smoothstep(.45,.12,f*foot); if(w<=0.) return n; vec3 g=noised(ivec3(0),p*f+17.,s).yzw; return normalize(n-(g-n*dot(g,n))*w); }
void main(){
  vec3 n=normalize(vNo); if(!gl_FrontFacing) n=-n; float foot=length(vP)*uPixel, up=n.y, ao=vC.r*mix(.45,1.,smoothstep(-.5,2.5,vO.y)); vec3 p=vO, alb=uTint; float gloss=0.;
  float broad=fb(p*.13,11u,foot*.13), mid=fb(p*.9,23u,foot*.9), fine=fb(p*6.,37u,foot*6.), runs=fb(p*vec3(1.7,.16,1.7),41u,foot*1.7)*(1.-abs(up));
  vec3 rust=mix(vec3(.060,.021,.010),vec3(.205,.080,.028),smoothstep(-.45,.5,mid+.6*broad)); rust=mix(rust,vec3(.36,.150,.045),smoothstep(.10,.55,runs+.5*fine)*.75); rust=mix(rust,vec3(.030,.016,.012),smoothstep(.12,.5,-runs-.35*fine)*.6); rust*=1.+.55*fine;
  if(uFin==10||uFin==17||uFin==19){ alb=rust*(uFin==17?.72:1.); n=bump(n,p,1.6,.20,foot,3u); n=bump(n,p*vec3(1.,.35,1.),7.,.22,foot,4u); n=bump(n,p,26.,.20,foot,5u); }
  else if(uFin==11){ float worn=smoothstep(-.05,.22,mid*.8+runs*.8+fine*.45+broad*.5-.10); alb=mix(uTint*(.78+.5*fine+.25*runs),rust,worn*.92); n=bump(n,p,5.,.10+.16*worn,foot,4u); n=bump(n,p,26.,.05+.16*worn,foot,5u); }
  else if(uFin==12){ float b=p.x/.13, l=abs(fract(b)-.5), k=smoothstep(.6,.25,foot/.13); alb=mix(vec3(.105,.075,.050),vec3(.17,.13,.09),.5+.6*nz(vec3(floor(b)*3.1,p.y*.2,p.z*.35),51u))*(1.+.5*fine); alb*=1.-.75*k*smoothstep(.40,.47,l); alb=mix(alb,rust*.8,smoothstep(.18,.40,mid)); n=bump(n,p*vec3(1.,1.,.15),18.,.20,foot,6u); }
  else if(uFin==13){ alb=mix(vec3(.085,.052,.028),vec3(.20,.135,.075),.5+.55*mid+.35*nz(p*vec3(9.,9.,.5),52u))*(1.+.4*fine); n=bump(n,p*vec3(1.,1.,.12),14.,.18,foot,6u); }
  else if(uFin==14){ alb=mix(uTint*.55,uTint*.30,smoothstep(-.1,.4,mid))*(1.+.4*fine); gloss=.5; n=bump(n,p,9.,.10,foot,4u); }
  else if(uFin==15){ alb=mix(vec3(.10,.17,.13),vec3(.24,.17,.07),smoothstep(-.1,.35,mid+fine*.5)); gloss=.35; }
  else if(uFin==16){ alb=vec3(.0025); }
  else if(uFin==18){ alb=vec3(.10,.075,.05)*(1.+.6*fine); }
  else if(uFin==20){ alb=uTint*(1.25+.25*fine); ao=vC.r; }
  vec3 N=normalize(uM*n), V=normalize(-vP); if(dot(N,V)<0.) N=normalize(N-V*dot(N,V)*1.02);
  if(uFin!=16){ float g=uGrow*smoothstep(.02,.30,mid*.7+fine*.4+broad*.6+.12); vec3 life=mix(vec3(.20,.17,.10),vec3(.30,.13,.09),smoothstep(-.1,.3,nz(p*1.7,61u))); life=mix(life,vec3(.42,.38,.30),smoothstep(.18,.42,nz(p*4.1,62u))); alb=mix(alb,life*(1.+.8*fine),g*.8);
    float s=uSilt*smoothstep(.42,.93,N.y*0.+n.y+.30*mid+.16*fine); alb=mix(alb,vec3(.235,.200,.150)*(1.+.25*fine),s*.88); gloss*=1.-s; }
  o=vec4(lit(max(alb,vec3(.002)),N,vP,ao,shade(N),gloss),1); }`;
class Wrecks {
  constructor(view, places) { this.v = view; this.gl = view.gl; this.places = places; this.models = new Map(); this.near = []; }
  get ready() { const v = this.v, k = v.parallel, P = window.GenesisOrbit.parts; if (!window.GenesisSea) return false;
    if (!v.programs.wreck) v.program("wreck", P.HEAD + WRECK_VS, P.HEAD + P.NOISE + "in vec3 vP,vO,vNo; in vec4 vC; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn;\n" + P.SHADE + window.GenesisSea.LIT + WRECK_FS), v.program("wreckDepth", P.HEAD + WRECK_VS, P.HEAD + "void main(){}");
    return this.built = this.built || !k || ["wreck", "wreckDepth"].every(n => this.gl.getProgramParameter(v.programs[n].p, k.COMPLETION_STATUS_KHR)); }
  model(name) { // null until it has come
    if (!name) return null;   // a place without a hull of ours: a layer of its own draws it
    if (this.models.has(name)) return this.models.get(name); this.models.set(name, null);
    Promise.all([fetch(window.SITE && SITE.models ? SITE.models + "places/" + name + ".glb" : HERE + "models/" + name + ".glb" + V).then(r => { if (!r.ok) throw new Error(r.status); return r.arrayBuffer(); }).then(b => { const h = new Uint8Array(b, 0, 2); return h[0] === 31 && h[1] === 139 ? new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer() : b; }), parser()]).then(([b, parse]) => parse(b)).then(m => { if (this.dead) return; const gl = this.gl, buf = (d, at, n, type, norm) => { gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, d, gl.STATIC_DRAW); gl.enableVertexAttribArray(at); gl.vertexAttribPointer(at, n, type, !!norm, 0, 0); };
      const skin = []; for (const p of m.parts) for (let i = 0; i < p.P.length; i += 3 * 41) if (p.P[i + 1] > .6) skin.push([p.P[i], p.P[i + 1], p.P[i + 2]]);   // enough of its points to tell how near one is
      this.models.set(name, { lo: m.lo, hi: m.hi, skin, radius: Math.max(...m.hi, ...m.lo.map(l => -l)), parts: m.parts.map(p => { const vao = gl.createVertexArray(); gl.bindVertexArray(vao); buf(p.P, 0, 3, gl.FLOAT); buf(p.N, 1, 3, gl.FLOAT); buf(p.C, 2, 4, gl.UNSIGNED_BYTE, true); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, p.ix, gl.STATIC_DRAW); gl.bindVertexArray(null); return { vao, n: p.ix.length, finish: p.finish, tint: p.tint }; }) }); this.v.still = false; this.v.wake();
    }).catch(e => console.warn("places.js:", name, e.message)); return null; }
  gather(sea) { const v = this.v, out = []; for (const p of this.places) for (const q of p.parts || []) { const rel = add(mul(q.dir, v.R - p.depthM), v.eye, -1), d = len(rel); if (d > 2500) continue; const m = this.model(q.model); if (m && d - m.radius * 1.7 < sea.sight) out.push({ m, rel, M: q.M, place: p }); } return this.near = out; }
  solid(list, how) { const v = this.v, gl = this.gl; for (const q of list) { v.v3("uRel", q.rel); gl.uniformMatrix3fv(v.cur.u.uM, false, q.M); if (how) { const z = q.place.depthM; v.f("uSilt", mix(.85, .75, smooth(100, 1500, z))); v.f("uGrow", smooth(420, 60, z)); } for (const p of q.m.parts) { if (how) { gl.uniform1i(v.cur.u.uFin, p.finish); v.v3("uTint", p.tint); } gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, gl.UNSIGNED_INT, 0); } } gl.bindVertexArray(null); }
  draw(sea) { const v = this.v, gl = this.gl, list = this.gather(sea); if (!list.length || !this.ready) return; gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.CULL_FACE); gl.disable(gl.BLEND);
    v.use("wreck"); sea.common(); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR || [0, 0, 0]); v.v3("uSB", v.SB || [0, 0, 0]); if (v.shadowOn && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM); v.m4("uVP", v.VP); v.f("uK", v.K); v.f("uPixel", 1 / v.focal); this.solid(list, true); }
  shadow(m) { if (!this.near.length || !this.ready) return; const v = this.v; v.use("wreckDepth"); v.m4("uVP", m); v.f("uK", 1); this.solid(this.near.map(q => q.rel ? q : q)); }
}
// The reader of GLB files is the one of the spacecraft.
const script = src => new Promise((ok, no) => { const s = document.createElement("script"); s.src = src; s.onload = ok; s.onerror = () => no(new Error(src)); document.head.append(s); });
const parser = async () => { if (!window.GenesisCraft) await script(HERE + "../craft/craft.js" + V); return window.GenesisCraft.parse; };

/* ---------- the places of one planet ---------------------------------------------------------------------- */
class Atlas {
  constructor(d, data) {
    this.facade = d.view; const v = this.v = d.view.live || d.view; this.sky = d.sky; this.spots = d.spots; this.box = d.sky.closest(".explore") || d.sky.parentNode; this.list = data.places; this.side = [0, 0]; this.lit = true;
    // What a layer of the viewer draws can be dived to only where the viewer has it.
    for (const p of this.list) if (p.layer && !(v.layers && v.layers[p.layer])) p.parts = null;
    for (const p of this.list) { p.dir = dirOf(p.at.lat, p.at.lon); for (const q of p.parts || []) { q.dir = q.lat === undefined ? p.dir : dirOf(q.lat, q.lon); const n = northOf(q.dir), e = cross(n, q.dir), a = q.heading * RAD, z = add(mul(n, Math.cos(a)), e, Math.sin(a)); q.M = [...cross(q.dir, z), ...q.dir, ...z]; } }
    this.sunk = this.list.filter(p => p.parts && !p.layer); this.deeps = []; this.chosen = []; this.wrecks = new Wrecks(v, this.sunk);
    const make = (tag, c, to) => { const e = document.createElement(tag); e.className = c; if (to) to.append(e); if (tag === "button") e.type = "button"; return e; };
    this.layer = make("div", "place-layer", d.sky); this.ink = make("canvas", "", this.layer); this.tags = new Map(); this.hints = [];
    for (const p of this.list) { const b = make("button", "place-tag", this.layer); b.dataset.kind = p.parts ? "wreck" : p.kind; b.append(document.createElement("span")); b.hidden = true; b.onclick = () => this.open(p.id, true); b.onpointerenter = () => { this.hot = p; this.wake(); }; b.onpointerleave = () => { this.hot = null; this.wake(); }; this.tags.set(p, b); }
    this.panel = make("aside", "craft-panel place-panel", this.box); this.panel.hidden = true; this.panel.onclick = e => this.click(e);
    this.button = make("button", "craft-button place-button"); this.button.onclick = () => this.panel.hidden ? this.browse() : this.close();
    const stop = e => { if (!this.panel.contains(e.target) && !this.layer.contains(e.target)) this.halt(); }; this.off = [["pointerdown", this.box, stop], ["wheel", this.box, stop], ["click", this.box, e => { if (e.target.closest(".craft-button:not(.place-button),.craft-tag")) this.close(); }], ["genesis:craft", window, e => { if (e.detail.open) this.close(); }],
      ["keydown", window, e => { if (e.key === "Escape" && !this.panel.hidden) this.close(); else if (/^(Key[WASD]|Arrow|Equal|Minus|Numpad)/.test(e.code)) this.halt(); }]].map(([n, el, f]) => { el.addEventListener(n, f, { capture: true, passive: true }); return () => el.removeEventListener(n, f, { capture: true }); });
    v.places = this; this.words(); this.wake();
  }
  dispose() { const v = this.v; this.gone = this.wrecks.dead = true; this.off.forEach(f => f()); if (v.places === this) v.places = null; this.layer.remove(); this.panel.remove(); this.button.remove(); if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); this.box.classList.remove("sunken"); }
  get fleet() { return window.GenesisCraft && window.GenesisCraft.fleet; }
  get sea() { const s = this.v.sea; return s && s.on ? s : null; }
  get moving() { return !!(this.flight || this.round); }
  find(id) { return this.list.find(p => p.id === id); }
  wake() { this.v.still = false; this.v.wake(); }
  words() { this.button.textContent = T("Места") + " · " + T.num(this.list.length); this.button.setAttribute("aria-pressed", !this.panel.hidden); let d = this.spots && this.spots.querySelector("div"); if (this.spots && !d) { d = document.createElement("div"); this.spots.append(d); } if (d) { const other = d.querySelector(".craft-button:not(.place-button)"); other ? other.after(this.button) : d.prepend(this.button); this.spots.hidden = false; }
    for (const [p, b] of this.tags) { b.firstChild.textContent = T(p.name); b.title = T(p.name) + ", " + year(p); b.wide = 0; } if (!this.panel.hidden) this.shown ? this.card(this.shown) : this.catalog(); this.wake(); }

  /* ----- the camera ----- */
  // Where the diver looks at a piece from: `eye` and `look` are metres in the model's own axes, port, up, bow.
  pose(p, q, eye = q.eye, look = q.look) { const R = this.v.R, X = q.M.slice(0, 3), Z = q.M.slice(6, 9), at = a => unit(add(add(mul(q.dir, R), X, a[0]), Z, a[2])), dir = at(eye), to = at(look), t = mul(add(to, dir, -1), R), n = northOf(dir), e = cross(n, dir), f = Math.hypot(dot(t, n), dot(t, e)); return { dir, y: -(q.depthM || p.depthM) + eye[1], head: Math.atan2(dot(t, e), dot(t, n)), el: Math.atan2(look[1] - eye[1], f) }; }
  halt() { if (this.flight || this.round) { this.flight = this.round = null; this.refresh(); } }
  free() { const f = this.fleet; if (f) { f.halt(); f.held = null; } const v = this.v; v.speed = 0; v.flick = v.climb = v.turnTo = null; this.round = null; this.last = performance.now(); }
  // Through the air: the speed goes with the height, so far ways are flown high and fast.
  fly(p, then, to = p.dir, d1, tilt1, head1 = 0) {
    this.free(); if (this.sea) this.sea.leave(true); const v = this.v; if (v.orbit) v.leave(); const c = v.cam, d0 = c.dist, from = c.dir, th = Math.acos(clamp(dot(from, to), -1, 1)); d1 = d1 || (p.seeKm || 3) * 1000; if (tilt1 === undefined) tilt1 = mix(1.05, .12, smooth(Math.log(4e4), Math.log(6e5), Math.log(d1)));
    const top = Math.min(th * v.R * 1.3, v.R * 1.8), hump = Math.max(0, Math.log(top + 1) - Math.max(Math.log(d0), Math.log(d1))), L = u => mix(Math.log(d0), Math.log(d1), u) + hump * 4 * u * (1 - u), way = [0]; for (let i = 1; i <= 128; i++) way[i] = way[i - 1] + Math.exp(L((i - .5) / 128));
    const s0 = v.sunDir, want = dot(s0, to) < .4, e = unit(cross([0, 1, 0], to)), s1 = want ? unit(add(add(mul(to, .72), e, .55), northOf(to), .3)) : s0; if (want) { this.facade.sunny = false; this.lent = true; }     // else solar.js puts the Sun back where it is now
    this.flight = { kind: "air", p, t: 0, T: calm.matches || v.instant ? 0 : 2.2 + .28 * (Math.abs(Math.log(d0 / d1)) + 2 * hump), L, way, from, to, th, axis: th > 1e-9 ? unit(cross(from, to)) : [0, 1, 0], tilt0: c.tilt, tilt1, head0: c.head, head1: nearer(c.head, head1), s0, s1, then }; this.wake();
  }
  dive(id, i = 0) {
    const p = this.find(id), q = p && p.parts && p.parts[i]; if (!q) return; const s = this.sea, a = this.pose(p, q); this.part = i; this.wrecks.model(q.model); if (s && len(add(s.dir, p.dir, -1)) * this.v.R < 2e4) { this.swim(a); return this.refresh(); }
    this.fly(p, () => { this.flight = { kind: "wait", p, a }; this.v.dip(); }, a.dir, 46, 1.12, a.head); this.refresh();
  }
  swim(a, from) { this.free(); const s = this.sea, way = len(add(s.dir, a.dir, -1)) * this.v.R, down = Math.abs(a.y - s.y); this.flight = { kind: "swim", t: 0, T: calm.matches || this.v.instant ? 0 : from ? 3.5 + 1.05 * Math.log(1 + down / 12) : clamp(1.6 + .55 * Math.log(1 + (way + down) / 5), 1.8, 6), d0: s.dir, y0: s.y, h0: s.head, e0: s.el, a: { ...a, head: nearer(s.head, a.head) }, hump: from ? 0 : clamp(way * .1, 0, 34) * smooth(30, 160, way), from }; this.wake(); }
  around() { const s = this.sea, p = this.shown, q = p && p.parts && p.parts[this.part || 0]; if (this.round) { this.round = null; return this.refresh(); } if (!s || !q) return; this.free(); const m = this.wrecks.model(q.model), X = q.M.slice(0, 3), Z = q.M.slice(6, 9), t = mul(add(s.dir, q.dir, -1), this.v.R), h = m ? m.hi[1] : 10, a = m ? Math.max(m.hi[0], -m.lo[0]) + 22 : 40, b = m ? Math.max(m.hi[2], -m.lo[2]) + 20 : 60; this.round = { p, q, a, b, h, u: Math.atan2(dot(t, X) / a, dot(t, Z) / b), t: 0, from: { dir: s.dir, y: s.y, head: s.head, el: s.el } }; this.refresh(); this.wake(); }
  up() { const p = this.shown, s = this.sea; if (!s || !p) return; this.fly(p, null, p.dir, 900, 1.0); this.refresh(); }
  // The shader of the bed holds sixteen measured depths: the nearest places. A new array only when the choice changes, sea.js goes by that.
  sound() {
    const s = this.sea, e = s ? s.dir : this.v.cam.dir, near = this.sunk.map(p => [dot(e, p.dir), p]).sort((a, b) => b[0] - a[0]).slice(0, 16).map(q => q[1]).sort((a, b) => this.sunk.indexOf(a) - this.sunk.indexOf(b));
    if (near.some((p, i) => p !== this.chosen[i])) { this.chosen = near; this.deeps = near.map(p => ({ dir: p.dir, depthM: p.depthM })); }
  }
  // Before a frame of the planet.
  step() {
    const v = this.v, q = this.flight, now = performance.now(), dt = clamp((now - (this.last || now)) / 1000, 0, .15); this.last = now; if (this.lent && v.orbit && !q) { this.lent = false; this.facade.sunny = true; this.facade.dawn = true; }
    this.sound(); const s = this.sea; if (this.round && s) { const o = this.round; o.t += dt; o.u += dt * 5.5 / Math.max(o.a, o.b); const eye = [Math.sin(o.u) * o.a, o.h * .75 + 6, Math.cos(o.u) * o.b], a = this.pose(o.p, o.q, eye, [0, o.h * .35, clamp(eye[2] * .55, -o.b, o.b)]), k = smooth(0, 5, o.t), f = o.from; s.dir = unit(add(mul(f.dir, 1 - k), a.dir, k)); s.y = mix(f.y, a.y, k); s.head = mix(nearer(a.head, f.head), a.head, k); s.el = mix(f.el, a.el, k); s.goalEl = null; s.vy = 0; } else if (this.round) this.round = null;
    if (s && !(q && q.from)) { const near = this.list.some(p => p.parts && len(add(s.dir, p.dir, -1)) * v.R < 2e4), to = this.lit && near ? 1 : 0; s.torch = near ? 3.5 : 1; s.veil = v.instant ? to : clamp((s.veil || 0) + Math.sign(to - (s.veil || 0)) * dt * .8, 0, 1); }
    if (!q) return; if (q.kind === "wait") { const w = v.sea; if (w && w.ready && !w.on) { this.flight = null; w.veil = 0; const part = q.p.parts[this.part || 0], to = this.lit ? q.a : this.pose(q.p, part, this.close(part)); w.start(to.dir, -.35, to.head, -.3, true); this.swim(to, true); this.refresh(); } else if (!w) v.dip(); return; }
    q.t = q.T ? Math.min(1, q.t + dt / q.T * (v.pending > 8 ? .5 : 1)) : 1; const u = q.t * q.t * (3 - 2 * q.t);
    if (q.kind === "swim") { if (!s) { this.flight = null; return; } const a = q.a, deep = y => Math.asinh(-y / 9), k = q.from ? smooth(.55, 1, q.t) : u; s.dir = unit(add(mul(q.d0, 1 - u), a.dir, u)); s.y = q.from ? -9 * Math.sinh(mix(deep(q.y0), deep(a.y), u)) : mix(q.y0, a.y, u) + q.hump * 4 * u * (1 - u); s.head = mix(q.h0, a.head, k); s.el = mix(q.from ? mix(q.e0, -.42, smooth(0, .3, q.t)) : q.e0, a.el, k); s.goalEl = null; s.vy = 0; if (q.from) s.veil = this.lit ? smooth(.6, .95, q.t) : 0; if (q.t >= 1) { this.flight = null; this.refresh(); } return; }
    const i = u * 128, j = Math.min(127, Math.floor(i)), far = mix(q.way[j], q.way[j + 1], i - j) / q.way[128], c = v.cam; c.dir = q.t >= 1 ? q.to : unit(turned(q.from, q.axis, q.th * far)); c.dist = Math.exp(q.L(u)); const e = smooth(.45, 1, u); c.tilt = mix(q.tilt0 * (1 - smooth(0, .3, u)), q.tilt1, e); c.head = mix(q.head0, q.head1, smooth(.15, .9, u)); if (q.s0 !== q.s1) v.sunDir = unit(add(mul(q.s0, 1 - far), q.s1, far + 1e-6));
    if (q.t >= 1) { this.flight = null; if (q.then) q.then(); }
  }
  // A panel over one side: the target moves to the middle of what is left, across and up in halves of the picture.
  // On a phone the card stands over the lower edge of the picture: how much of it is hidden.
  covered() { return clamp(this.sky.getBoundingClientRect().bottom - this.panel.getBoundingClientRect().top, 0, this.sky.clientHeight); }
  aim() { const w = !(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches, on = !this.v.orbit && !this.panel.hidden, to = on ? w ? [-this.panel.offsetWidth / Math.max(1, this.sky.clientWidth), 0] : [0, this.covered() / Math.max(1, this.sky.clientHeight)] : [0, 0], k = calm.matches || this.v.instant ? 1 : .1; this.side = this.side.map((x, i) => Math.abs(to[i] - x) < .002 ? to[i] : mix(x, to[i], k)); if (this.side.some((x, i) => x !== to[i])) this.v.fading = true; return this.side; }
  shadow(view, m) { if (this.sea) this.wrecks.shadow(m); }
  under(sea) { this.wrecks.draw(sea); }

  /* ----- marks above the picture ----- */
  see(p) { const a = this.v.axes, r = add(p, this.v.eye, -1), w = -dot(r, a.z), x = dot(r, a.x) / (Math.abs(w) * a.th * a.asp) + a.ox, y = dot(r, a.y) / (Math.abs(w) * a.th) + a.oy; return { x: (x * .5 + .5) * this.W, y: (.5 - y * .5) * this.H, d: len(r), back: w <= 0 }; }
  // The ball that hides is as low as the lower end of the line: places beyond the horizon are gone also from the ground and under water.
  behind(p) { const e = this.v.eye, d = add(p, e, -1), l = len(d), u = mul(d, 1 / l), G = len(e) - this.v.altitude, R = Math.min(len(e), len(p), Math.abs(G - this.v.R) < this.v.R * .02 ? G : this.v.R) - 100, b = dot(e, u), q = b * b - (dot(e, e) - R * R), at = -b - Math.sqrt(Math.max(q, 0)); return q > 0 && at > 0 && at < l; }
  rough(dir) { const v = this.v; if (!v.z) return 0; const w = v.g.width, h = w / 2, x = Math.floor((Math.atan2(-dir[2], dir[0]) / TAU + .5) * w) % w, y = clamp(Math.floor((.5 - Math.asin(clamp(dir[1], -1, 1)) / Math.PI) * h), 0, h - 1); return Math.max(v.z[y * w + x], 0); }
  after() {
    const v = this.v, W = this.W = this.layer.clientWidth, H = this.H = this.layer.clientHeight, s = this.sea; if (!W || !v.axes) return; if (this.wet !== !!s) { this.wet = !!s; this.box.classList.toggle("sunken", this.wet); this.refresh(); }
    const c = this.ink, k = Math.min(2, devicePixelRatio || 1), g = c.getContext("2d"); if (c.width !== Math.round(W * k) || c.height !== Math.round(H * k)) { c.width = Math.round(W * k); c.height = Math.round(H * k); } g.setTransform(k, 0, 0, k, 0, 0); g.clearRect(0, 0, W, H); this.point(s, W, H); if (s) { for (const b of this.tags.values()) if (!b.hidden) b.hidden = true; return; }
    const R = v.R, alt = v.altitude, near = v.cam.dist < R * .02, main = this.shown || this.hot, rank = alt < R * .7 ? alt < R * .18 ? 2 : 1 : 0, shelf = !this.panel.hidden && !this.shown && this.tab; for (const p of new Set([this.shown, this.hot])) if (p) this.ring(g, p);
    if (!(this.count = (this.count || 0) + 1 & 15) || !this.gap) { const l = this.box.querySelector(".lift"), r = this.sky.getBoundingClientRect(); this.gap = l && !l.hidden && l.offsetWidth ? l.getBoundingClientRect().left - r.left - 6 : W; } const gap = Math.min(W, this.gap, this.panel.hidden || (window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches ? W : W - this.panel.offsetWidth), kept = [];
    for (const p of this.order || (this.order = [...this.list].sort((a, b) => a.rank - b.rank))) { const b = this.tags.get(p), on = p === this.shown || p === this.hot, at = mul(p.dir, R + this.rough(p.dir)), q = this.behind(at) ? null : this.see(at), ok = q && !q.back && q.x > 4 && q.y > 4 && q.x < gap && q.y < H - 4 && !(near && !on && q.d > 4e5); if (b.hidden === !!ok) b.hidden = !ok; if (!ok) continue;
      if (!b.wide) { b.classList.add("named"); b.wide = b.firstChild.offsetWidth; } const w = b.wide, left = q.x + w + 14 > gap, box = [left ? q.x - w - 12 : q.x + 12, q.y - 11, left ? q.x - 12 : q.x + w + 12, q.y + 11]; let named = on || (shelf ? p.kind === shelf : p.rank <= rank); if (named && !on) named = box[0] > 0 && !kept.some(k => box[0] < k[2] && box[2] > k[0] && box[1] < k[3] && box[3] > k[1]); if (named) kept.push(box);
      b.classList.toggle("named", !!named); b.classList.toggle("left", left); b.classList.toggle("on", on); b.style.transform = `translate(${q.x.toFixed(1)}px,${q.y.toFixed(1)}px)`; }
  }
  // Under water: where the pieces lie and how far, held at the edge of the picture when they are out of it.
  point(s, W, H) {
    const v = this.v, out = []; if (s && !this.flight) for (const p of this.list) for (const q of p.parts || []) { const foot = mul(q.dir, v.R - p.depthM), d = len(add(foot, v.eye, -1)), at = add(foot, q.dir, 5 + d * .17); if (d < 3e4) out.push({ p, q, d, at }); } out.sort((a, b) => a.d - b.d); out.length = Math.min(out.length, 5);
    while (this.hints.length < out.length) { const b = document.createElement("button"); b.type = "button"; b.className = "place-hint"; b.append(document.createElement("i"), document.createElement("span")); b.onclick = () => { const o = b.of; this.shown = o.p; this.card(o.p); this.dive(o.p.id, o.p.parts.indexOf(o.q)); }; this.layer.append(b); this.hints.push(b); }
    // The gauge of the depth stands on the left.
    const right = this.panel.hidden || (window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches ? W : W - this.panel.offsetWidth, low = this.panel.hidden || !(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches ? H : H - this.covered(), left = right > 900 ? 330 : 0, used = []; this.hints.forEach((b, i) => { const o = out[i], m = o && this.wrecks.models.get(o.q.model), close = o && m && o.d < Math.max(m.hi[2], m.hi[0]) + 45; if (b.hidden === (!!o && !close)) b.hidden = !o || close; if (!o || close) return; b.of = o; const t = `${T(o.q.name || o.p.name)} · ${metres(Math.round(o.d))}`; if (b.lastChild.textContent !== t) { b.lastChild.textContent = t; b.wide = b.offsetWidth; }
      const a = this.see(o.at), cx = (left + right) / 2, cy = low / 2; let x = a.x - cx, y = a.y - cy; const X = (right - left) / 2 - b.wide / 2 - 16, Y = cy - 86, out_ = a.back || Math.abs(x) > X || Math.abs(y) > Y; if (a.back && Math.hypot(x, y) < 1) x = 1; const f = out_ ? Math.min(X / Math.max(1e-6, Math.abs(x)), Y / Math.max(1e-6, Math.abs(y))) : 1; x = cx + x * f; y = cy + y * f; const aside = y > cy ? -36 : 36; while (used.some(u => Math.abs(u[1] - y) < 34 && Math.abs(u[0] - x) < (u[2] + b.wide) / 2 + 8)) y += aside; used.push([x, y, b.wide]);
      b.firstChild.style.transform = `rotate(${out_ ? Math.atan2(y - cy, x - cx) : Math.PI / 2}rad)`; b.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px) translate(-50%,-50%)`; });
  }
  // The land a disaster took, or how well its place is known: a circle on the ground.
  ring(g, p) { const R = this.v.R, dist = len(add(mul(p.dir, R), this.v.eye, -1)); for (const [km, name] of [[p.circle && p.circle.km, p.circle && p.circle.name], [p.at.errorKm]]) { const r = (km || 0) * 1000; if (!r || r * 40 < dist || dist < r * .12) continue; const a = r / R, N = northOf(p.dir), E = cross(N, p.dir); g.strokeStyle = name ? "#ffd0bcd8" : "#ffffffa0"; g.lineWidth = 1.6; g.setLineDash(name ? [] : [5, 5]); g.beginPath(); let up = true, best = null; for (let i = 0; i <= 120; i++) { const u = i / 120 * TAU, d = unit(add(mul(p.dir, Math.cos(a)), add(mul(N, Math.cos(u)), E, Math.sin(u)), Math.sin(a))), at = mul(d, R + this.rough(d)), q = this.behind(at) ? null : this.see(at); if (!q || q.back) { up = true; continue; } up ? g.moveTo(q.x, q.y) : g.lineTo(q.x, q.y); up = false; if (!best || q.y > best.y) best = q; } g.stroke(); g.setLineDash([]);
      if (name && best) { g.font = "500 13px Geologica,sans-serif"; g.textAlign = "center"; g.fillStyle = "#fff"; g.shadowColor = "#000"; g.shadowBlur = 6; g.fillText(T(name), best.x, Math.min(best.y + 20, this.H - 12)); g.shadowBlur = 0; } } }

  /* ----- the panel: all places, then one card ----- */
  show(html, keep) { const f = this.fleet; if (f && !f.panel.hidden) f.close(); window.GenesisSheet.put(this.panel, html, keep); this.box.classList.add("crafts"); if ((window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches) scrollTo(0, 0); this.button.setAttribute("aria-pressed", true); this.wake(); }
  close() { if (this.panel.hidden) return; this.shown = null; this.round = null; this.panel.hidden = true; if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); this.button.setAttribute("aria-pressed", false); this.wake(); }
  refresh() { if (!this.panel.hidden && this.shown) this.card(this.shown, true); }
  browse() { this.shown = null; this.catalog(); }
  rows(kind) { return this.list.filter(p => p.kind === kind); }
  catalog() {
    this.tab = this.tab || KINDS[0][0]; const rows = this.rows(this.tab), icon = p => p.parts && p.parts[0].model ? `<img src="${HERE}models/${p.parts[0].model}.webp${V}" alt="" loading="lazy" onerror="this.style.visibility='hidden'">` : "<i></i>";
    this.show(`${window.GenesisSheet.head({ title: T("Места") })}<nav>${KINDS.map(([k, t]) => `<button type="button" data-tab="${k}" aria-pressed="${k === this.tab}">${esc(T(t))}</button>`).join("")}</nav><div class="place-list${rows.some(p => p.parts) ? " seen" : ""}">${rows.map(p => `<button type="button" data-id="${p.id}">${icon(p)}<span><b>${esc(T(p.name))}</b><small>${esc([year(p), p.dead && (p.dead[0] ? T("погибло: {n}", { n: people(p) }) : T("никто не погиб")), p.depthM && T("глубина {x}", { x: T("{x} м", { x: T.num(p.depthM) }).replace(" ", "\u00a0") })].filter(Boolean).join(" · "))}</small></span></button>`).join("")}</div>`);
  }
  open(id, go) { const p = this.find(id); if (!p) return false; this.tab = p.kind; this.part = 0; const s = this.sea; if (go && !(s && p.parts && len(add(s.dir, p.dir, -1)) * this.v.R < 2e4)) { this.card(p); p.parts && p.parts.length ? this.dive(id) : this.fly(p, null, p.dir, 0); } this.card(p); return true; }
  card(p, keep) {
    const S = window.GenesisSheet, same = keep || this.shown === p; this.shown = p; const s = this.sea, here = s && p.parts && len(add(s.dir, p.dir, -1)) * this.v.R < 2e4, at = p.at, notes = (p.layer && !p.parts ? [] : p.notes || []).map(n => T(n)), m = p.magnitude, deep = p.depthM && T("{x} м", { x: T.num(p.depthM) });
    if (at.errorKm) notes.unshift(T(p.parts && p.parts[0].model ? "Место известно с ошибкой до {r}, модель поставлена в центр этого круга." : "Место известно с ошибкой до {r}.", { r: metres(at.errorKm * 1000) })); if (p.parts && p.parts[0].model) notes.push(T("Модель сделана по описаниям и съёмкам экспедиций, мелкие детали условные.")); if (!p.parts) notes.push(p.layer ? T("Сам вулкан под водой здесь не нарисован, отмечено только его место.") : T("Постройки и следы разрушений на поверхности не нарисованы, только само место.")); if (this.lent && !here) notes.push(T("Солнце передвинуто, чтобы место было видно."));
    const [first, rest] = S.split(T(p.text)), rows = this.rows(p.kind), i = rows.indexOf(p), pic = (q, k) => `${HERE}views/${q.id}-${k}.webp${V}`, spare = q => q && q.model && `${HERE}models/${q.model}.webp${V}`, side = (d, t) => { const n = rows[(i + d + rows.length) % rows.length]; return n === p ? null : { id: n.id, word: T(t), name: T(n.name), img: pic(n, n.parts ? 0 : "s0") }; };
    const acts = here ? [{ do: "round", icon: "round", name: T("Облететь"), on: !!this.round }, { do: "light", icon: "light", name: T("Показать целиком"), on: this.lit }, { do: "up", icon: "up", name: T("Всплыть") }] : p.parts ? [{ do: "dive", icon: "down", main: true, name: T("Погрузиться на {x}", { x: deep }) }] : [{ do: "fly", icon: "fly", main: true, name: T("Подлететь") }];
    this.show(S.head({ title: T(p.name), sub: when(p), back: T("Все места") }) + S.reel((p.parts || []).map((q, k) => ({ name: T(q.name || p.name), img: pic(p, k), spare: spare(q), data: { part: k }, on: here && k === this.part }))) + S.acts(acts)
      + (here && this.lit ? `<p class="sheet-aside">${esc(T("Вода показана прозрачной и светлой, чтобы было видно целиком. На самом деле там темно, а видно на десяток метров."))}</p>` : "") + `<p class="sheet-lead">${esc(first)}</p>` + S.share(p.dead, p.saved, people(p)) + S.depth(p.parts && p.depthM, p.found)
      + S.tiles([{ name: "Магнитуда", value: m && m.map(x => T.num(x, 1)).join("–") }, { name: "Глубина", value: !p.parts && deep }])
      + S.more({ text: [rest], rows: [["Место", angle(at.lat, "{x}° с. ш.", "{x}° ю. ш.") + ", " + angle(at.lon, "{x}° в. д.", "{x}° з. д.")]], notes, sources: p.sources }) + S.sides(side(-1, "Назад"), side(1, "Дальше")), same);
  }
  close(q) { const m = this.wrecks.model(q.model); let eye = q.eye; if (m) for (let t = 0; t < 1; t += .02) { const e = q.eye.map((x, i) => mix(x, q.look[i], t)), d = Math.min(...m.skin.map(a => Math.hypot(a[0] - e[0], a[1] - e[1], a[2] - e[2]))); if (d < 6.5) break; eye = e; } return eye; }
  light() { // in the real dark one has to come close: along the line of sight, up to a few metres from the piece
    this.lit = !this.lit; const s = this.sea, p = this.shown, q = p && p.parts && p.parts[this.part || 0], m = q && this.wrecks.model(q.model); if (s && m) { this.swim(this.pose(p, q, this.lit ? q.eye : this.close(q))); } this.wake(); this.refresh(); }
  click(e) { const b = e.target.closest("button"); if (!b) return; const d = b.dataset, p = this.shown; if (d.id) this.open(d.id, true); else if (d.tab) { this.tab = d.tab; this.catalog(); } else if (d.part) this.dive(p.id, +d.part); else ({ close: () => this.close(), list: () => this.browse(), fly: () => this.open(p.id, true), dive: () => this.dive(p.id), round: () => this.around(), light: () => this.light(), up: () => this.up() })[d.do](); }
}

/* ---------- the world on the screen ------------------------------------------------------------------------ */
let atlas = null, turn = 0, book = null;
const sheet = window.GenesisSheet || new Promise((ok, no) => { const e = document.createElement("script"); e.src = HERE + "../craft/sheet.js" + V; e.onload = ok; e.onerror = () => no(new Error("sheet.js")); document.head.append(e); });
async function show(d) { hide(); const me = ++turn; if (d.world.id !== "earth") return null; book = book || fetch(HERE + "earth.json" + V).then(r => { if (!r.ok) throw new Error("earth.json: " + r.status); return r.json(); }).catch(e => { book = null; throw e; }); const data = await book; await sheet; const v = d.view.live || d.view; if (me !== turn || !v.air || !window.GenesisOrbit) return null; return atlas = new Atlas(d, data); }
function hide() { turn++; if (atlas) atlas.dispose(); atlas = null; }
addEventListener("genesis:land", e => show(e.detail).catch(x => console.warn("places.js:", x.message))); addEventListener("genesis:leave", hide); T.onchange(() => setTimeout(() => atlas && atlas.words(), 0));
for (const f of [document.querySelector('link[href*="craft/craft.css"]') ? "" : "../craft/craft.css", "places.css"]) if (f) { const l = document.createElement("link"); l.rel = "stylesheet"; l.href = HERE + f + V; document.head.append(l); }
window.GenesisPlaces = { show, hide, open: (id, go = true) => !!atlas && atlas.open(id, go), dive: (id, i) => atlas && atlas.dive(id, i), get atlas() { return atlas; } };
})();
