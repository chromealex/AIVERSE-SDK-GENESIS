/* GENESIS, Mars: the tracks of the rovers, unbroken from the lander to the place where each one stands (docs/craft-mars.md).
 *
 * Data: mars/tracks.json, written by tools/craft/mars_tracks.py. The tracks lie on the finished ground of orbit.js: every pixel of
 * the ground looks up the few pieces of path near it in a small grid that follows the camera. Close by they are ruts with
 * crumbled edges and prints of the cleats, from a height a thin line. A dashed line is a reconstructed stretch; pale dots are flights.
 */
(() => {
"use strict";
const N = 64, CELL = [8, 48, 288, 1728], WIDE = 1024, MOST = 28, RAD = Math.PI / 180;
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = a => Math.hypot(a[0], a[1], a[2]);
const dirOf = (lat, lon) => { const a = lat * RAD, o = lon * RAD; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
const VS = "void main(){ gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.); }";
const FS = `
uniform highp usampler2D uGrid; uniform sampler2D uSegs,uDepth; uniform mat4 uInv; uniform vec2 uRes; uniform float uK,uR,uPix; uniform vec3 uSun,uCam;
uniform vec3 uOff[4],uE[4],uN[4],uU[4]; uniform float uOn[4]; out vec4 o;
float cell(int i){ return i==0?${CELL[0]}.:i==1?${CELL[1]}.:i==2?${CELL[2]}.:${CELL[3]}.; }
float n2(vec2 p,uint s){ vec2 f=floor(p); return noised(ivec3(ivec2(f),0),vec3(p-f,.37),s).x; }
// The ground pressed by one wheel; u: from the middle of the rut in half widths, s: along the way, q: place on the ground. x: height in rut depths, y: how trodden.
vec2 rut(float u,float s,vec2 q,float foot,float cleat){
  float fine=smoothstep(.05,.008,foot), e=(n2(q*17.,3u)*.20+n2(q*46.,4u)*.13+n2(q*121.,5u)*.07)*fine, a=abs(u)+e;
  float floor_=1.-smoothstep(.80,1.02,a), berm=exp(-pow((a-1.20)/.17,2.))*(.42+.55*n2(q*9.,6u)*fine);
  float crumbs=max(0.,n2(q*83.,7u)-.18)*smoothstep(1.75,1.05,a)*smoothstep(.75,1.,a)*1.1*fine;
  float k=smoothstep(.02,.004,foot)*smoothstep(.95,.7,abs(u)), print=k*(.5+.5*cos(s*6.2831853/cleat))*(.24+.12*n2(q*11.,8u));
  return vec2(-floor_*(1.-print)+max(berm,0.)+crumbs+floor_*n2(q*60.,9u)*.10*fine,clamp(floor_+berm*.55,0.,1.)); }
void main(){
  vec2 uv=gl_FragCoord.xy/uRes; float z=texture(uDepth,uv).r; if(z>=1.) discard;
  vec4 c=uInv*vec4(uv*2.-1.,z*2.-1.,1.); vec3 p=c.xyz/c.w/uK; float dist=length(p), foot=dist*uPix; vec3 up=normalize(p+uCam);
  float slant=foot/max(dot(-p/dist,up),.12);                                    // a pixel is long where the ground is seen edge on
  for(int i=0;i<4;i++){
    if(uOn[i]<.5||cell(i)<7.*foot) continue; vec3 w=p+uOff[i]; float h=uR/(uR+dot(w,uU[i])); vec2 q=vec2(dot(w,uE[i]),dot(w,uN[i]))*h, g=q/cell(i)+${N / 2}.;
    if(any(lessThan(g,vec2(0)))||any(greaterThanEqual(g,vec2(${N}.)))) continue;
    uvec2 e=texelFetch(uGrid,ivec2(g)+ivec2(0,i*${N}),0).rg; int n=int(e.y); if(n==0) discard;
    float best=1e9,U=0.,S=0.,W=.1,deep=.01,near=1e9,sNear=0.,kind=0.,cleat=.06; vec2 side=vec2(1,0),toLine=vec2(1,0); vec4 nearB=vec4(0),nearC=vec4(0);
    for(int k=0;k<${MOST};k++){ if(k>=n) break; int at=int(e.x)+k*3; vec4 A=texelFetch(uSegs,ivec2(at%${WIDE},at/${WIDE}),0), B=texelFetch(uSegs,ivec2((at+1)%${WIDE},(at+1)/${WIDE}),0), C=texelFetch(uSegs,ivec2((at+2)%${WIDE},(at+2)/${WIDE}),0);
      vec2 v=A.zw-A.xy, r=q-A.xy; float l2=max(dot(v,v),1e-8), T=dot(r,v)/l2, t=clamp(T,0.,1.); vec2 near2=r-v*t; float a=length(near2), s=B.x+sqrt(l2)*t;
      if(a<near){ near=a; sNear=s; kind=B.y; toLine=near2; nearB=B; nearC=C; }
      // Neighbours meet in the plane that halves the bend; where the rover turned on the spot (C.z, C.w = 9) the wheels drew a circle.
      if(B.y<1.5&&(C.z>8.?a<B.z+B.w*2.:dot(r,vec2(cos(C.z),sin(C.z)))>=0.)&&(C.w>8.?a<B.z+B.w*2.:dot(q-A.zw,vec2(cos(C.w),sin(C.w)))<0.)){
        if((T>0.||C.z<8.)&&(T<1.||C.w<8.)){ r-=v*T; a=length(r); s=B.x+sqrt(l2)*T; } else r=near2;
        float x=a-B.z, u=x/(B.w*.5); if(abs(u)<best){ best=abs(u); U=u; S=s; W=B.w; deep=C.x; cleat=C.y; side=a>1e-5?r/a:vec2(1,0); } } }
    // Inside a tight bend no piece owns the pixel: there the rut keeps its distance from the whole path.
    if(best>2.&&kind<1.5){ float x=near-nearB.z, u=x/(nearB.w*.5); if(abs(u)<best){ best=abs(u); U=u; S=sNear; W=nearB.w; deep=nearC.x; cleat=nearC.y; side=near>1e-5?toLine/near:vec2(1,0); } }
    vec4 res=vec4(0,0,0,1);
    // Ruts: light of the pressed ground against the light of the flat one, a little darker where the bright dust is gone.
    float seen=smoothstep(1.5,.4,slant/W)*step(best,3.);
    if(seen>0.){
      vec2 along=vec2(-side.y,side.x); float d=max(.0035,foot*.9); vec2 h0=rut(U,S,q,foot,cleat);
      float hx=rut(U+d/(W*.5),S,q+side*d,foot,cleat).x-h0.x, hs=rut(U,S+d,q+along*d,foot,cleat).x-h0.x; vec2 gr=-(side*hx+along*hs)*deep/d;
      vec3 E=uE[i],F=uN[i]; float mu=max(dot(up,uSun),.02); vec3 nn=normalize(up+(E*gr.x+F*gr.y)*1.25);
      vec2 sd=vec2(dot(uSun,E),dot(uSun,F)); float tn=mu/max(length(sd),1e-3), dark=0.; vec2 dir=sd/max(length(sd),1e-3); float across=dot(dir,side);
      for(int j=1;j<=4;j++){ float m=W*.11*float(j); float hh=rut(U+across*m/(W*.5),S,q+dir*m,max(foot,.012),cleat).x; dark=max(dark,smoothstep(0.,.55,(hh-h0.x)-m*tn/deep)); }
      float lit=(.30+max(dot(nn,uSun),0.)*(1.-.85*dark))/(.30+mu); res.a=mix(1.,clamp(lit,.25,1.9)*mix(1.,.74,h0.y),seen);
    }
    // Seen from a height the ruts are finer than a pixel: a line one can follow stands for them.
    float line=smoothstep(.5,1.6,slant/.3)*step(near,cell(i)*.25);
    if(line>0.){ vec3 e=(uE[i]*toLine.x+uN[i]*toLine.y)/max(near,1e-5), V=p/dist; float px=near*length(e-V*dot(e,V))/foot, wide=max(1.,uRes.y/900.), a=smoothstep(wide+.6,wide-.6,px), period=exp2(ceil(log2(11.*foot*wide)));
      if(kind>.5) a*=smoothstep(kind>1.5?.27:.36,kind>1.5?.20:.29,abs(fract(sNear/period)-.5)); a*=line*.8;
      vec3 col=kind>1.5?vec3(.20,.34,.46):vec3(.50,.29,.10); col*=mix(.04,1.,smoothstep(-.12,.25,dot(up,uSun))); res=vec4(res.rgb*(1.-a)+col*a,res.a*(1.-a)); }
    if(res.a==1.&&dot(res.rgb,vec3(1))==0.) discard; o=res; return; }
  discard;
}`;

// Douglas-Peucker on metres; `keep` marks points that stay (ends of reconstructed stretches).
function thin(x, y, keep, tolerance) {
  const n = x.length, on = new Uint8Array(n), stack = []; let last = 0; on[0] = on[n - 1] = 1; for (let i = 1; i < n; i++) if (keep[i] || i === n - 1) { on[i] = 1; stack.push([last, i]); last = i; }
  while (stack.length) { const [a, b] = stack.pop(); if (b - a < 2) continue; const vx = x[b] - x[a], vy = y[b] - y[a], l = vx * vx + vy * vy || 1e-12; let far = 0, at = -1;
    for (let i = a + 1; i < b; i++) { const t = Math.max(0, Math.min(1, ((x[i] - x[a]) * vx + (y[i] - y[a]) * vy) / l)), dx = x[i] - x[a] - vx * t, dy = y[i] - y[a] - vy * t, d = dx * dx + dy * dy; if (d > far) { far = d; at = i; } }
    if (far > tolerance * tolerance) { on[at] = 1; stack.push([a, at], [at, b]); } }
  const out = []; for (let i = 0; i < n; i++) if (on[i]) out.push(i); return out;
}

// A rover does not turn in a corner: bends up to 60 degrees become arcs, sharper ones stay (it turned on the spot).
const SPOT = Math.cos(60 * RAD);
function bend(x, y, made) {
  const X = [x[0]], Y = [y[0]], F = [made[0]], n = x.length;
  for (let i = 1; i < n - 1; i++) { const ax = x[i] - x[i - 1], ay = y[i] - y[i - 1], bx = x[i + 1] - x[i], by = y[i + 1] - y[i], a = Math.hypot(ax, ay), b = Math.hypot(bx, by), c = (ax * bx + ay * by) / (a * b || 1), k = Math.min(3, a * .45, b * .45), steps = Math.min(6, Math.ceil(Math.acos(Math.max(-1, Math.min(1, c))) / (8 * RAD)));
    if (c < SPOT || steps < 2) { X.push(x[i]); Y.push(y[i]); F.push(made[i]); continue; }
    for (let j = 0; j <= steps; j++) { const t = j / steps, u = 1 - t; X.push(x[i] + u * u * -ax / a * k + t * t * bx / b * k); Y.push(y[i] + u * u * -ay / a * k + t * t * by / b * k); F.push(t < .5 ? made[i - 1] : made[i]); } }
  X.push(x[n - 1]); Y.push(y[n - 1]); F.push(0); return [X, Y, F];
}

class Tracks {
  constructor(ctx, data) {
    const v = this.v = ctx.view, gl = this.gl = ctx.gl || v.gl, G = window.GenesisOrbit.GLSL, R = this.R = v.R; this.ctx = ctx; this.levels = CELL.map(() => ({ on: false, dir: null })); this.notes = [];
    v.program("marsTracks", G.HEAD + VS, G.HEAD.replace("precision highp float;", "precision highp float; precision highp usampler2D;") + G.NOISE + FS); this.none = gl.createVertexArray();
    this.grid = this.sheet(gl.NEAREST); this.segs = this.sheet(gl.NEAREST);
    this.routes = data.routes.map(r => {
      const n = r.pts.length / 2, lat = new Float64Array(n), lon = new Float64Array(n), x = new Float64Array(n), y = new Float64Array(n), s = new Float64Array(n), made = new Uint8Array(n), keep = new Uint8Array(n), k = R * RAD, c = Math.cos(r.lat * RAD); let a = 0, b = 0;
      for (let i = 0; i < n; i++) { a += r.pts[i * 2]; b += r.pts[i * 2 + 1]; lat[i] = r.lat + a * 1e-7; lon[i] = r.lon + b * 1e-7; x[i] = b * 1e-7 * k * c; y[i] = a * 1e-7 * k; if (i) s[i] = s[i - 1] + Math.hypot(x[i] - x[i - 1], y[i] - y[i - 1]); }
      for (const [i0, i1] of r.made || []) { for (let i = i0; i < i1; i++) made[i] = 1; keep[i0] = keep[i1] = 1; const m = (i0 + i1) >> 1; this.notes.push({ dir: dirOf(lat[m], lon[m]), size: Math.max(s[i1] - s[i0], 20), route: r }); }
      const fine = { s: [0] }; { const ix = thin(x, y, keep, .12), [X, Y, F] = bend(ix.map(i => x[i]), ix.map(i => y[i]), ix.map(i => made[i])), m = X.length; fine.made = F; fine.dirs = X.map((q, i) => dirOf(r.lat + Y[i] / k, r.lon + q / k / c)); for (let i = 1; i < m; i++) fine.s.push(fine.s[i - 1] + Math.hypot(X[i] - X[i - 1], Y[i] - Y[i - 1]));
        const way = X.map((q, i) => i < m - 1 ? Math.atan2(Y[i + 1] - Y[i], X[i + 1] - q) : 0); way[m - 1] = way[m - 2]; fine.cut = way.map((w, i) => { if (!i || i === m - 1) return w; const d = Math.atan2(Math.sin(w - way[i - 1]), Math.cos(w - way[i - 1])); return Math.cos(d) < SPOT ? 9 : way[i - 1] + d / 2; }); }
      const at = CELL.map((q, l) => l ? thin(x, y, keep, q / 70) : fine.dirs.map((_, i) => i)), step = 64, boxes = []; // every 64 points one centre and reach, to skip what is far
      const dirs = Array.from({ length: n }, (_, i) => dirOf(lat[i], lon[i])), sets = CELL.map((_, l) => l ? { s, made, dirs } : fine), lists = at.map((ix, l) => { const dirs = sets[l].dirs; const out = []; for (let i = 0; i < ix.length - 1; i += step) { const e = Math.min(i + step, ix.length - 1), m = dirs[ix[(i + e) >> 1]]; let reach = 0; for (let j = i; j <= e; j++) { const d = dirs[ix[j]]; reach = Math.max(reach, Math.hypot(d[0] - m[0], d[1] - m[1], d[2] - m[2]) * R); } out.push([i, e, m, reach]); } return out; });
      return { ...r, made: null, sets, at, lists, length: s[n - 1] };
    });
  }
  sheet(f) { const gl = this.gl, t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 14); gl.bindTexture(gl.TEXTURE_2D, t); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, f); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, f); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE); return t; }
  /* The grid round the place under the camera: each level is rebuilt when the camera has left the middle of it. */
  place(dir) {
    let changed = false; const R = this.R; this.levels.forEach((L, l) => {
      if (L.dir && Math.hypot(L.dir[0] - dir[0], L.dir[1] - dir[1], L.dir[2] - dir[2]) * R < CELL[l] * N * .12) return; changed = true;
      L.dir = dir; const e = Math.hypot(dir[0], dir[2]) || 1; L.E = [dir[2] / e, 0, -dir[0] / e]; L.F = [dir[1] * L.E[2] - dir[2] * L.E[1], dir[2] * L.E[0] - dir[0] * L.E[2], dir[0] * L.E[1] - dir[1] * L.E[0]];
      const cells = L.cells = Array.from({ length: N * N }, () => null), size = CELL[l], half = size * N / 2; L.on = false;
      for (const r of this.routes) { const set = r.sets[l], flat = i => { const d = set.dirs[i], q = R / dot(d, dir); return [dot(d, L.E) * q, dot(d, L.F) * q]; };
        for (const [i0, i1, m, reach] of r.lists[l]) { if (Math.hypot(m[0] - dir[0], m[1] - dir[1], m[2] - dir[2]) * R > reach + half * 1.5 + size) continue; let a = flat(r.at[l][i0]);
          for (let i = i0; i < i1; i++) { const j = r.at[l][i], b = flat(r.at[l][i + 1]), pad = size * .27 + (l ? 0 : .2), lo = [0, 1].map(k => Math.max(0, Math.floor((Math.min(a[k], b[k]) - pad) / size + N / 2))), hi = [0, 1].map(k => Math.min(N - 1, Math.floor((Math.max(a[k], b[k]) + pad) / size + N / 2)));
            if (lo[0] <= hi[0] && lo[1] <= hi[1]) { const seg = [a[0], a[1], b[0], b[1], set.s[j], r.air ? 2 : set.made[j], r.gauge / 2 || 0, r.wheel || .1, r.depth || .01, r.cleat || .06, l ? 0 : set.cut[j], l ? 0 : set.cut[j + 1]], vx = b[0] - a[0], vy = b[1] - a[1], l2 = vx * vx + vy * vy || 1e-9;
              for (let y = lo[1]; y <= hi[1]; y++) for (let x = lo[0]; x <= hi[0]; x++) { const cx = (x + .5 - N / 2) * size, cy = (y + .5 - N / 2) * size, t = Math.max(0, Math.min(1, ((cx - a[0]) * vx + (cy - a[1]) * vy) / l2)); if (Math.hypot(cx - a[0] - vx * t, cy - a[1] - vy * t) > size * .7072 + pad) continue;
                const c = cells[y * N + x] = cells[y * N + x] || []; c.push(seg); L.on = true; } }
            a = b; } } }
    });
    if (!changed) return; const grid = new Uint32Array(N * N * CELL.length * 2), all = []; let n = 0;
    this.levels.forEach((L, l) => L.cells.forEach((c, i) => { if (!c) return; if (c.length > MOST) { const step = c.length / MOST; c = Array.from({ length: MOST }, (_, k) => c[Math.floor(k * step)]); } const at = (l * N * N + i) * 2; grid[at] = n; grid[at + 1] = c.length; n += c.length * 3; for (const s of c) all.push(s); }));
    const rows = Math.max(1, Math.ceil(n / WIDE)), data = new Float32Array(rows * WIDE * 4); all.forEach((s, i) => data.set(s, i * 12)); const gl = this.gl; gl.activeTexture(gl.TEXTURE0 + 14); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 4); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    gl.bindTexture(gl.TEXTURE_2D, this.grid); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RG32UI, N, N * CELL.length, 0, gl.RG_INTEGER, gl.UNSIGNED_INT, grid); gl.bindTexture(gl.TEXTURE_2D, this.segs); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA32F, WIDE, rows, 0, gl.RGBA, gl.FLOAT, data);
  }
  draw() {
    const v = this.v, gl = this.gl, base = v.base, r = len(base); if (v.orbit || v.cam.dist > 4e5) return this.label(null); const dir = base.map(q => q / r); this.place(dir); this.label(dir); if (!this.levels.some(L => L.on)) return;
    if (this.colour !== v.sceneC) { if (this.flat) gl.deleteFramebuffer(this.flat); this.flat = v.target([this.colour = v.sceneC]); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.flat); gl.viewport(0, 0, v.w, v.h); gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.enable(gl.BLEND); gl.blendFuncSeparate(gl.ONE, gl.SRC_ALPHA, gl.ZERO, gl.ONE); gl.bindVertexArray(this.none);
    const u = v.use("marsTracks").u; this.sampler(v.cur, "uGrid", this.grid);
    v.tex("uSegs", this.segs); v.tex("uDepth", v.sceneD); v.m4("uInv", v.inv); v.f("uRes", v.w, v.h); v.f("uK", v.K); v.f("uR", this.R); v.f("uPix", 1 / v.focal); v.v3("uSun", v.sunDir); v.v3("uCam", v.eye);
    const flat = k => new Float32Array(this.levels.flatMap(k)), off = this.levels.flatMap(L => v.eye.map((e, i) => e - L.dir[i] * this.R)); gl.uniform3fv(u.uOff, new Float32Array(off)); gl.uniform3fv(u.uE, flat(L => L.E)); gl.uniform3fv(u.uN, flat(L => L.F)); gl.uniform3fv(u.uU, flat(L => L.dir)); gl.uniform1fv(u.uOn, flat(L => [L.on ? 1 : 0]));
    gl.drawArrays(gl.TRIANGLES, 0, 3); gl.disable(gl.BLEND); gl.bindVertexArray(null); gl.bindFramebuffer(gl.FRAMEBUFFER, v.sceneF); gl.enable(gl.DEPTH_TEST);
  }
  // An unsigned sampler is not in the view's own list of samplers: it gets the last unit for itself.
  sampler(q, name, t) { const gl = this.gl, n = 13; if (q.own !== n) { gl.uniform1i(q.u[name], n); q.own = n; } gl.activeTexture(gl.TEXTURE0 + n); gl.bindTexture(gl.TEXTURE_2D, t); }
  /* One line of words beside the reconstructed stretch that is nearest to the middle of the picture. */
  label(dir) {
    const v = this.v, el = this.el; let best = null, d = 1e9; if (dir && v.cam.dist < 3e4) for (const n of this.notes) { const q = Math.hypot(n.dir[0] - dir[0], n.dir[1] - dir[1], n.dir[2] - dir[2]) * this.R; if (q < Math.max(v.cam.dist * .8, n.size * .6) && q < d && n.size > v.cam.dist * .04) { d = q; best = n; } }
    if (!best) { if (el) el.hidden = true; return; } const h = this.R + v.ground, p = best.dir.map((q, i) => (q * h - v.eye[i]) * v.K), m = v.VP, w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15]; const x = (m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12]) / w, y = (m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13]) / w;
    if (!el) { this.el = document.createElement("div"); this.el.className = "craft-note"; this.el.style.cssText = "position:absolute;left:0;top:0;pointer-events:none;font:500 12px/1.3 inherit;font-family:inherit;color:#ffe2b8;background:rgba(24,12,6,.62);padding:4px 9px;border-radius:6px;max-width:240px;z-index:2"; (v.canvas.parentElement || document.body).append(this.el); }
    if (w <= 0 || Math.abs(x) > .95 || Math.abs(y) > .95) { this.el.hidden = true; return; } const T = window.T || (t => t), text = T(best.route.note || "Участок пути восстановлен"); if (this.el.textContent !== text) this.el.textContent = text; this.el.hidden = false;
    this.el.style.transform = `translate(${Math.round((x * .5 + .5) * v.canvas.clientWidth + 14)}px,${Math.round((.5 - y * .5) * v.canvas.clientHeight - 12)}px)`;
  }
  dispose() { const gl = this.gl; [this.grid, this.segs].forEach(t => gl.deleteTexture(t)); if (this.flat) gl.deleteFramebuffer(this.flat); gl.deleteVertexArray(this.none); if (this.el) this.el.remove(); }
}

const all = window.GenesisCraft && window.GenesisCraft.modules || (window.GenesisCraftModules = window.GenesisCraftModules || {});
all.mars = {
  async load(ctx) { const r = await fetch((ctx.base || "") + "mars/tracks.json" + (window.GENESIS_V || "")); if (!r.ok) throw new Error("mars/tracks.json: " + r.status); this.tracks = new Tracks(ctx, await r.json()); },
  draw() { if (this.tracks) this.tracks.draw(); },
  shadow() {},
  dispose() { if (this.tracks) this.tracks.dispose(); this.tracks = null; }
};
})();
