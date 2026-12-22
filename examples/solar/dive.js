/* GENESIS: into the giant planets. solar.js loads this file next to itself and draws every body of type "giant" with it.
 *
 *   view.go({ring: 105000, lon: 40, distance: 60, tilt: 70});   // metres above the ring plane, radius in km
 *   view.go({lat: 12, lon: 30, altitude: -40000});              // metres from the 1 bar level, negative: below it
 *   view.dive();                                                // the whole way by itself: rings, haze, clouds, glowing gas
 *   view.state().dive                                           // {pressurePa, temperatureC, windMs, light, layer, basis}
 *
 * From afar the picture is the one of solar.js. Below 1600 km the same map, folded by the same eddies, becomes the
 * height and colour of volumes (atlas/clouds.js marches them), and near the ring plane the same measured opacity is
 * dealt out to single bodies of ice. Nothing hangs on the zoom step: closer adds detail, what was there stays.
 * Pressure, temperature and layers: dive.json, which says what was measured and what is computed.
 */
(() => {
"use strict";
const { Far, HEAD, GIANT, tools } = window.GenesisSolar.parts, { TAU, RAD, clamp, mix, dot, mul, add, cross, len, unit, turned, dirOf, latOf, lonOf } = tools;
const smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, mod = (x, m) => x - Math.floor(x / m) * m, word = t => window.T ? window.T(t) : t;
const num = (x, d = 0) => Number(x).toLocaleString(window.T ? window.T.locale : "ru-RU", { maximumFractionDigits: d }).replace("-", "\u2212");

/* ----- the air: pressure, temperature and light against height ----- */
const GAS = 8.314462, HOT = [[60, 2.7], [100, 2.9], [150, 3.1], [200, 3.3], [300, 3.47], [500, 3.52], [800, 3.55], [1000, 3.63], [1500, 3.85], [2000, 4.1], [3000, 4.5]];   // heat capacity of hydrogen over R
const along = (t, x, i = 0, j = 1) => { let k = 1; while (k < t.length - 1 && t[k][i] < x) k++; const a = t[k - 1], b = t[k]; return mix(a[j], b[j], clamp((x - a[i]) / (b[i] - a[i]), 0, 1)); };
class Air {
  constructor(d, sunlight) {
    this.d = d; const top = d.profile[0][0], n = 1400, L0 = Math.log(top), L1 = Math.log(d.endBar), lnT = d.profile.map(p => [Math.log(p[0]), Math.log(p[1])]), end = lnT[lnT.length - 1][0], step = (L1 - L0) / (n - 1), rows = []; let T = 0;
    for (let i = 0; i < n; i++) { const l = L0 + i * step; if (l <= end || !i) T = Math.exp(along(lnT, l)); else { const he = d.helium, cp = (1 - he) * along(HOT, T) + he * 2.5; T *= Math.exp(step / cp); } rows.push([0, Math.exp(l), T]); }
    for (let i = 1; i < n; i++) rows[i][0] = rows[i - 1][0] - GAS * (rows[i][2] + rows[i - 1][2]) / 2 / (d.mu * 1e-3 * d.gravity) * step;
    const zero = along(rows, 1, 1, 0); for (const r of rows) r[0] -= zero; this.rows = rows; this.top = rows[0][0]; this.end = rows[n - 1][0];
    this.layers = d.layers.map(l => ({ ...l, z0: this.height(l.baseBar), z1: this.height(l.topBar) })); this.light(sunlight);
  }
  height(bar) { return along(this.rows, bar, 1, 0); }
  at(z) { let a = 0, b = this.rows.length - 1; while (b - a > 1) { const m = a + b >> 1; if (this.rows[m][0] > z) a = m; else b = m; } const p = this.rows[a], q = this.rows[b], t = clamp((p[0] - z) / (p[0] - q[0]), 0, 1); return { bar: Math.exp(mix(Math.log(p[1]), Math.log(q[1]), t)), K: mix(p[2], q[2], t) }; }
  /* Light on the way down, two streams per colour: clouds and haze scatter, hydrogen scatters (Rayleigh), methane and coloured haze absorb.
     Deep gas shines by itself as a black body. Unit: a white cloud in full sun at this planet. */
  light(sunlight) {
    const N = this.N = 1024, d = this.d, t = this.table = new Float32Array(N * 3 * 4), dz = (this.top - this.end) / (N - 1), column = 1e5 / (d.mu * 1.66054e-27 * d.gravity), ray = [6.1e-32, 9.4e-32, 18.7e-32].map(s => s * column), ch4 = [30, 4, .6].map(k => k * (d.methane || .003)), F = [0, 0, 0]; let tau = 0, soft = 0;
    for (let i = 0; i < N; i++) { const z = this.top - i * dz, a = this.at(z), H = GAS * a.K / (d.mu * 1e-3 * d.gravity), gas = ray.map(r => r * a.bar / H), eat = ch4.map(k => k * a.bar / H); let s = 0, haze = 0; const own = [0, 0, 0];
      for (const l of this.layers) { const u = (z - l.z0) / (l.z1 - l.z0); if (u < 0 || u > 1) continue; const f = l.kind === "haze" ? l.tau / (l.z1 - l.z0) * 2.4 * smooth(0, .15, u) * Math.pow(1 - u, 1.4) : l.tau * (l.cover || 1) / (l.z1 - l.z0); s += f; if (l.kind === "haze") haze += f; for (let c = 0; c < 3; c++) own[c] += f * l.absorb[c]; }
      tau += (s + gas[1]) * dz; soft += (s * .2 + gas[1]) * dz; const w = this.shine(a.K, sunlight), k = i * 4;
      for (let c = 0; c < 3; c++) { const ab = own[c] + eat[c], sc = s * .2 + gas[c]; F[c] += Math.sqrt(3 * ab * (ab + sc)) * dz; t[k + c] = Math.exp(-F[c]) / (1 + .62 * soft); t[k + c + N * 4] = t[k + c] * .72 * (1 - Math.exp(-(this.top - z) / 6e4)); t[k + c + N * 8] = w[c]; }
      t[k + 3] = tau; t[k + 3 + N * 4] = gas[1] + 1e-9; t[k + 3 + N * 8] = haze; }
  }
  read(row, z) { const x = clamp((this.top - z) / (this.top - this.end), 0, 1) * (this.N - 1), i = Math.min(this.N - 2, Math.floor(x)), f = x - i, o = row * this.N * 4; return [0, 1, 2, 3].map(c => mix(this.table[o + i * 4 + c], this.table[o + i * 4 + 4 + c], f)); }
  shine(T, sunlight) { return [610e-9, 550e-9, 465e-9].map((l, i) => { const b = 1.19104e-16 / l ** 5 / (Math.exp(.0143878 / (l * T)) - 1), sun = 1.19104e-16 / l ** 5 / (Math.exp(.0143878 / (l * 5772)) - 1) * 2.1646e-5 * sunlight; return b / sun; }); }
  wind(bar) { return along(this.d.wind.length > 1 ? this.d.wind : [[0, this.d.wind[0][1]], [1e6, this.d.wind[0][1]]], bar); }
}

/* ----- shaders ----- */
const FUNCS = GIANT.slice(HEAD.length, GIANT.indexOf("void main(){"));
const NOISED = HEAD.slice(HEAD.indexOf("vec4 noised(vec3 x,uint s){"), HEAD.indexOf("vec3 stars(")).replace("vec4 noised(vec3 x,uint s){", "vec4 noisedAt(ivec3 b,vec3 x,uint s){").replace(/hash\(i/g, "hash(b+i");   // the same noise, its cell named in whole numbers
const RINGS = `
uniform vec4 uSlab;uniform vec2 uRadial,uPitch;uniform float uM,uWakes;uniform ivec3 uCellB[5];uniform vec3 uCellF[5];uniform ivec3 uWakeB[2];uniform vec3 uWakeF[2];   // uSlab: eye over the plane, its radius, on, seconds
const vec4 KIND[5]=vec4[5](vec4(16.,3.3,8.,.05),vec4(6.4,1.5,6.4,.14),vec4(2.4,.58,6.,.34),vec4(.9,.21,5.85,.9),vec4(.32,.075,5.76,2.4));   // cell, radius, half the slab, most opacity a class can hold
float wake(vec2 q,float r,float foot){                    // clumps 60 m apart that the ring's own gravity pulls together, trailing
  float a=0.;for(int k=0;k<2;k++){vec2 l=k==0?vec2(60.,340.):vec2(23.,95.);float f=smoothstep(.75*l.x,.2*l.x,foot);if(f<=0.)break;vec2 s=vec2(q.x*uPitch.x+q.y*uPitch.y,-q.x*uPitch.y+q.y*uPitch.x)/l;a+=f*noisedAt(uWakeB[k],uWakeF[k]+vec3(s,0.),uint(90+k)).x*(k==0?1.5:.8);}return a;}
float lump(vec3 q,float a,uint id,float px){float n=noised(q/a*.9+float(id&63u),3u).x*.40;if(px<.35*a)n+=noised(q/a*2.6+float(id&31u),4u).x*.13;if(px<.1*a)n+=noised(q/a*8.,5u).x*.035;if(px<.03*a)n+=noised(q/a*27.,6u).x*.009;return length(q)-a*(.76+n);}
bool strike(int k,vec3 o,vec3 d,float t0,float t1,float p,float pix,int steps,out float tHit,out vec3 N,out uint id,out float gone){   // walks the cells of one class of bodies
  float c=KIND[k].x,a=KIND[k].y,H=KIND[k].z;vec3 e=uCellF[k]*c+d*t0+o;vec3 s=sign(d+1e-20),di=c/max(abs(d),1e-6);vec3 f=e/c;ivec3 i=ivec3(floor(f));f-=vec3(i);vec3 tn=mix(f,1.-f,step(0.,d))*di;float t=0.,L=t1-t0;gone=1e30;
  for(int j=0;j<steps;j++){
    vec3 ce=(vec3(i)+.5)*c;uint h=hash(i+uCellB[k],uint(200+k));float w=1.-smoothstep(.55,1.,float(j)/float(steps));
    if(r01(h)<p*w){uint h2=h*0x9E3779B1u;h2^=h2>>15;float A=a*mix(.45,1.,r01(h2));vec3 j3=vec3(float(h2&255u),float(h2>>8&255u),float(h2>>16&255u))/127.5-1.;vec3 q=e-ce-j3*max(c*.5-A*1.12,0.);
      float b=dot(q,d),g=b*b-dot(q,q)+A*A*1.3;if(g>0.){float s0=max(-b-sqrt(g),0.),s1=-b+sqrt(g);if(s1>0.){float px=pix*(t0+s0);bool on=false;
        for(int m=0;m<14;m++){float v=lump(q+d*s0,A,h2,px);if(v<max(px*.4,A*.004)){on=true;break;}s0+=v*.8;if(s0>s1)break;}
        if(on&&s0<L){vec3 x=q+d*s0;float z=max(px,A*.012);vec2 y=vec2(z,0);float v=lump(x,A,h2,px);N=normalize(vec3(lump(x+y.xyy,A,h2,px),lump(x+y.yxy,A,h2,px),lump(x+y.yyx,A,h2,px))-v);tHit=t0+s0;id=h2;return true;}}}}
    float m=min(tn.x,min(tn.y,tn.z));t=m;if(t>L)return false;if(m==tn.x){tn.x+=di.x;i.x+=int(s.x);}else if(m==tn.y){tn.y+=di.y;i.y+=int(s.y);}else{tn.z+=di.z;i.z+=int(s.z);}
  }gone=t0+t;return false;}
// The ring where the ray crosses it, at true thickness: bodies as far as they can be told apart, their average beyond.
vec4 slab(vec3 d,float tr,float dark,float same,float ph,vec4 g,vec4 tone){
  float y=uSlab.x,H=8.,inv=1./(abs(d.y)<1e-5?(d.y<0.?-1e-5:1e-5):d.y),ta=(-H-y)*inv,tb=(H-y)*inv,t0=max(min(ta,tb),0.),t1=min(max(ta,tb),4e4);if(t1<=0.||t0>=t1)return vec4(0,0,0,1);
  float tm=clamp(tr>0.?tr:t0,t0,t1),foot=uPix*tm/max(sqrt(abs(d.y)),.1);vec2 tang=vec2(-uRadial.y,uRadial.x);
  vec2 q=vec2(dot(d.xz,uRadial),dot(d.xz,tang))*tm;float W=wake(q,uSlab.y,foot)*uWakes;float T=clamp(pow(clamp(g.a,.0012,.9999),exp(1.7*W-.5*uWakes*smoothstep(45.,12.,foot))),.0008,.9999),tau=-log(T),rest=tau,fog=0.,late=0.;
  float best=t1;bool hit=false;vec3 N=vec3(0);uint id=0u;float size=1.;
  for(int k=0;k<5;k++){vec4 K=KIND[k];float part=min(rest/float(5-k),K.w);rest-=part;float f=smoothstep(.6,1.8,K.y/(uPix*max(t0,1e-3)));if(f<=0.||part<1e-4){fog+=part;continue;}
    float p=part*K.x*K.x*K.x/(1.62*K.y*K.y*2.*K.z),th,gone;vec3 n;uint i2;vec2 z=vec2(-K.z-y,K.z-y)*inv;float a0=max(min(z.x,z.y),0.),a1=min(max(z.x,z.y),best);
    if(a1>a0&&strike(k,vec3(0),d,a0,a1,min(p,.75)*f,uPix,k<2?34:44,th,n,i2,gone)){if(th<best){best=th;hit=true;N=n;id=i2;size=K.y;}}fog+=part*(1.-f);if(gone<best)late+=part*max(best-gone,0.)/(2.*K.z);}
  fog+=rest;float through=exp(-fog*max(best-t0,0.)/(2.*H)-late);
  float av=mix(.42*pow(T,.6),.72+.2*ph*ph,same);vec3 light=g.rgb*av*(dark*.985+.015),c=light*(1.-through);
  if(hit){vec3 p=d*best;float yy=y+p.y,up=uSun.y>0.?1.:-1.,deep=clamp((6.-yy*up)/12.,0.,1.),cover=exp(-tau*deep/max(abs(uSun.y),.12)*.55);float nl=max(dot(N,uSun),0.);
    if(nl>0.&&cover>.03&&size>.3&&uPix*best<size*.4){for(int k=0;k<3;k++){vec4 K=KIND[k];float part=min(tau*.2,K.w),pr=min(part*K.x*K.x*K.x/(1.62*K.y*K.y*2.*K.z),.75),th,go;vec3 n;uint i2;if(strike(k,p+N*size*.05,uSun,size*.02,min(30.,(K.z-yy*up)/max(abs(uSun.y),.1)),pr,.05,7,th,n,i2,go)){cover*=.12;break;}}}
    float grain=.72+.42*r01(id*7919u);vec3 ice=mix(g.rgb*.92,vec3(dot(g.rgb,vec3(.33)))*1.05,r01(id*31u)*.45)*grain;float back=max(dot(-d,uSun),0.);
    vec3 s=ice*(nl*cover*1.25*(1.+.35*pow(back,8.))+.10+.16*(.5+.5*N.y*up)*exp(-tau*deep*.6));                                     // light passed on by the neighbours fills the shadows
    vec3 toBody=normalize(-(uEye+p/uM));s+=ice*tone.rgb*tone.a*max(dot(N,toBody)*.6+.4,0.);c+=through*s*(dark*.985+.015);return vec4(c,0.);}
  return vec4(c,through);}
`;
const VIEW = GIANT.slice(0, HEAD.length) + FUNCS + NOISED + RINGS + `
uniform float uVolume,uExpose,uFade;uniform vec2 uRes;
/*CLOUDS*/
void main(){
  vec3 d=ray(),c=vec3(0);vec2 b=body(d);float tr=abs(d.y)<1e-7?-1.:-uEye.y/d.y;float edge=clamp(b.y*uFlat/(uPix*max(length(uEye)-.9,.0)+1e-9)+.5,0.,1.);
  vec3 back=stars(d);float tb=b.x,fr=max(abs(dFdx(length(uEye.xz+d.xz*tr))),abs(dFdy(length(uEye.xz+d.xz*tr))));
  float sa=acos(clamp(dot(d,uSun),-1.,1.));vec3 disc=vec3(1.,.97,.92)*(smoothstep(uFade*1.05+uPix*.7,uFade*.95-uPix*.1,sa)*14.+.55*exp(-sa/.006)+.10*exp(-sa/.03));   // the Sun, as small as it is out here
  if(uVolume<1.){vec3 e=vec3(uEye.x,uEye.y/uFlat,uEye.z),g=normalize(vec3(d.x,d.y/uFlat,d.z));float t=max(-dot(e,g),0.);vec3 m=e+g*t;float h=length(m)-1.,s=dot(normalize(m),uSun);float k=h>0.?exp(-h/uAir):1.;if(t>0.){k*=1.-uVolume;back=back*(1.-k*.9)+uHaze*k*smoothstep(-.12,.35,s)*.55;}}
  if(tb>0.&&uVolume<1.){
    vec3 p=uEye+d*tb,n=normalize(vec3(p.x,p.y/(uFlat*uFlat),p.z)),sl;float mu=max(-dot(n,d),.0),m0=dot(n,uSun),w=uPix*tb/max(sqrt(mu),.12);
    vec4 k=clouds(p,n,w,sl);vec3 a=k.rgb*(1.+uDetail.y*k.w);float relief=dot(sl,uSun-n*m0)*uDetail.y*.55;
    float lit=max(m0+relief*smoothstep(0.,.3,m0),0.),day=pow(lit,.92)*pow(max(mu,.04),-.06)*smoothstep(-.02,.10,m0);
    if(uRings.y>0.&&abs(uSun.y)>.002){float ts=-p.y/uSun.y;if(ts>0.){float r=length(p.xz+uSun.xz*ts);vec4 g=rings(r,max(w,ts*.0011));day*=mix(1.,pow(g.a,1./max(abs(uSun.y),.08)),.96);}}
    vec3 col=a*day*uGain;float fog=1.-exp(-.10*(1./max(mu,.03)-1.));col=mix(col,uHaze*max(m0,0.)*.8,fog*.55);
    float shine=uRings.y>0.?.012*smoothstep(-.6,.0,m0+.4):.0;col+=a*shine;c=mix(back,col,edge);
  }else c=back+disc;
  if(uRings.y>0.&&(tr>0.||abs(uSlab.x)<8.)&&(tb<0.||tr<tb||uVolume>.5)){
    bool near=uSlab.z>0.&&(abs(uSlab.x)<8.||tr*uM*uPix<4.);if(tr<0.)tr=0.;
    vec3 p=uEye+d*tr;float r=length(p.xz),sl=max(abs(d.y),.012),w=max(min(fr,uPix*tr*60.),uPix*tr*.5);
    vec4 g=rings(r,w);float same=step(0.,d.y*uSun.y*-1.);
    vec3 e=vec3(p.x,0.,p.z),s=vec3(uSun.x,uSun.y/uFlat,uSun.z);float sb=dot(e,s)/dot(s,s);vec3 m=e-s*sb;float dark=sb<0.?smoothstep(-.0012*max(1.,w*300.),.0012*max(1.,w*300.),length(m)-1.):1.;
    float ph=max(dot(d,-uSun),0.);
    if(near){vec4 s4=slab(d,tr*uM,dark,abs(uSlab.x)<8.?step(0.,uSlab.x*uSun.y):same,ph,g,vec4(uHaze,.10));c=c*s4.a+s4.rgb;}
    else{float T=pow(max(g.a,1e-4),min(1./sl,12.));vec3 col=g.rgb*(1.-T)*mix(.42*pow(g.a,.6),.72+.2*ph*ph,same);c=c*T+col*(dark*.985+.015);}
  }
#ifdef VOLUME
  if(uVolume>0.){vec2 uv=gl_FragCoord.xy/uRes;float t;vec4 v=cloudAt(uCloudColor,uCloudFar,uv,1e30,t);vec3 deep=c*v.a*uExpose+v.rgb*uExpose;c=mix(c,deep,uVolume);}
#endif
  O=vec4(show(c),1.);
}`;
/*HOOKS*/

/* ----- the view ----- */
const OVER = 1.6e6, BEND = 25000, RINGS_OUT = .9;                                    // metres: below this height the clouds are volumes; where wheel steps turn from shares to metres
class Dive extends Far {
  async show(body, base) {
    this.leaveAll(); const all = this.book = this.book || await fetch(base + "dive.json").then(r => { if (!r.ok) throw new Error("dive.json: " + r.status); return r.json(); }); this.data = body.view.type === "giant" ? all[body.id] : null; this.bodies = (all.ringBodies || {})[body.id]; this.air = this.data ? new Air(this.data, (1.496e8 / body.facts.distanceKm) ** 2) : null; this.sunWidth = 695700 / body.facts.distanceKm;
    this.reset = true; await super.show(body, base); if (this.body !== body) return this; if (this.air) this.prepare(); this.drawPanel(true); return this;
  }
  leaveAll() { this.mode = "far"; this.flight = null; this.easing = null; this.lookP = 0; }
  home() { this.leaveAll(); this.reset = true; super.home(); }
  prepare() { /* compiled while the planet is still far, so that the way down does not stop for it */ this.view = this.view || this.build("view", VIEW); }
  build(name, fs) { // compiles without stopping the page where the browser can
    const gl = this.gl, p = gl.createProgram(), par = gl.getExtension("KHR_parallel_shader_compile"), s = []; for (const [t, x] of [[gl.VERTEX_SHADER, tools.VS], [gl.FRAGMENT_SHADER, fs]]) { const h = gl.createShader(t); gl.shaderSource(h, x); gl.compileShader(h); gl.attachShader(p, h); s.push(h); } gl.linkProgram(p);
    return { p, u: null, name, get ready() { if (this.u) return true; if (par && !gl.getProgramParameter(p, par.COMPLETION_STATUS_KHR)) return false; if (!gl.getProgramParameter(p, gl.LINK_STATUS)) { if (gl.isContextLost()) return false; throw new Error(name + ": " + s.map(h => gl.getShaderInfoLog(h)).join("\n") + gl.getProgramInfoLog(p)); }
      this.u = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name.replace(/\[0\]$/, ""); this.u[n] = gl.getUniformLocation(p, n); } return true; } };
  }
  /* A pose is an eye in radii from the centre and three axes; every mode makes its own, and a change of mode glides from one to the other. */
  frameAt(dir) { const q = 1 / this.flat / this.flat, n = unit([dir[0], dir[1] * q, dir[2]]), e = Math.abs(n[1]) > .99999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)); return { up: n, east: e, north: cross(n, e) }; }
  setup() {
    super.setup(); if (!this.air) return; const keep = this.axes; let eye = this.eye, x, y, z;
    if (this.mode === "rings") {
      const c = this.ringCam, f = this.ringPoint(c.r, c.lon), out = unit([f[0], 0, f[2]]), up = [0, c.side, 0], side = cross(up, out), fwd = add(mul(out, -Math.cos(c.head)), side, Math.sin(c.head)), back = unit(add(mul(up, Math.cos(c.tilt)), fwd, -Math.sin(c.tilt))); eye = add(f, back, c.dist / this.R);
      z = back; x = unit(cross(c.tilt < .001 ? fwd : up, z)); y = cross(z, x); this.altitude = Math.min(c.dist * Math.max(Math.cos(c.tilt), .02), this.altitude);
    } else if (this.mode === "dive") {
      const s = this.dv, g = this.frameAt(s.dir), pitch = this.pitch(), fwd = add(mul(g.north, Math.cos(s.head)), g.east, Math.sin(s.head)), look = add(mul(g.up, -Math.cos(pitch)), fwd, Math.sin(pitch)); eye = add(mul(s.dir, this.ground(s.dir)), g.up, s.alt / this.R);
      z = mul(look, -1); x = unit(cross(fwd, g.up)); y = cross(z, x); this.altitude = s.alt;
    } else ({ x, y, z } = keep);
    const e = this.easing; if (e) { const t = smooth(0, 1, e.t), a = len(e.eye), b = len(eye); if (e.move) { const k = add(mul(unit(e.eye), 1 - t), unit(eye), t); eye = mul(unit(k), a * Math.pow(b / a, t)); const from = unit(add(mul(e.z, 1 - t), z, t)), u = add(mul(e.y, 1 - t), y, t); z = from; x = unit(cross(u, z)); y = cross(z, x); } else { z = unit(add(mul(e.z, 1 - t), z, t)); x = unit(cross(add(mul(e.y, 1 - t), y, t), z)); y = cross(z, x); } }
    if (this.mode !== "far") { this.axes = { ...keep, x, y, z, ox: keep.ox * (this.orbit ? 1 : 0), oy: 0 }; } else this.axes = { ...keep, x, y, z }; this.eye = eye;
  }
  ringPoint(r, lon) { const d = dirOf(0, lon); return [d[0] * r, 0, d[2] * r]; }
  pitch() { const s = this.dv, a = s.alt; return clamp(mix(0, 1.36, smooth(Math.log(1.3e6), Math.log(9e4), Math.log(Math.max(a, 1)))) + s.look * smooth(1.5e6, 7e5, a), .02, 2.7); }   // the nearer the clouds, the higher the eyes, unless the hand turns them
  ease(secs, move = false) { if (!this.axes) return; this.easing = { t: 0, secs, move, eye: this.eye, x: this.axes.x, y: this.axes.y, z: this.axes.z }; }
  toRings(p, secs = 1.4) { // p: point of the plane, in radii
    const e = this.eye, side = e[1] >= 0 ? 1 : -1, out = unit([p[0], 0, p[2]]), up = [0, side, 0], s = cross(up, out), v = add(e, p, -1), dist = len(v), back = unit(v); this.ease(secs); this.leave(); this.mode = "rings";
    const h = [-dot(back, out), 0, dot(back, s)]; this.ringCam = { r: Math.hypot(p[0], p[2]), lon: lonOf(out), side, dist: dist * this.R, tilt: Math.acos(clamp(back[1] * side, -1, 1)), head: Math.atan2(-dot(back, s), dot(back, out)) };
  }
  toDive(secs = 1.6) { const e = this.eye, d = unit(e), c = this.cam, z = this.axes.z; this.ease(secs); this.leave(); this.mode = "dive"; const g = this.frameAt(d), f = add(this.axes.y, z, -1), u = add(f, g.up, -dot(f, g.up)); this.dv = { dir: d, alt: (len(e) - this.ground(d)) * this.R, head: Math.atan2(dot(u, g.east), dot(u, g.north)), look: 0, s: 0 }; }
  toFar(secs = 1.6, move = false) { const e = this.eye, d = unit(e); this.ease(secs, move); this.mode = "far"; this.orbit = false; const c = this.cam; c.dir = d; c.dist = Math.max(len(e) - this.ground(d), this.min); c.tilt = 0; const u = this.axes.y, n = Math.abs(d[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], d)); c.head = Math.atan2(dot(u, n), dot(u, cross(d, n))); }
  get level() { // 0 far away, 1 at the end of the way down
    if (!this.air) return undefined; const top = Math.log(Math.max(this.R * 2.2, (this.far || 2) * this.R) / BEND * 2), low = Math.asinh(this.air.end / BEND), s = this.mode === "dive" ? Math.asinh(this.dv.alt / BEND) : Math.log(Math.max(this.cam.dist * this.R, OVER) / BEND * 2); return clamp((top - s) / (top - low), 0, 1); }
  sink(to) { const top = Math.log(Math.max(this.R * 2.2, (this.far || 2) * this.R) / BEND * 2), low = Math.asinh(this.air.end / BEND), d = (this.level - to) * (top - low); this.stopFlight(); if (this.mode === "rings") this.toFar(2, true); if (Math.abs(d) > .004) this.zoom(Math.exp(clamp(d, -.3, .3) * .5)); }
  zoom(f, px, py) {
    if (!this.air || !this.axes) return super.zoom(f, px, py); this.stopFlight();
    if (this.mode === "rings") { const c = this.ringCam, was = c.dist; c.dist = clamp(was * f, 3, 3 * this.R); if (f < 1 && px !== undefined) { const p = this.pickRing(px, py); if (p) this.pullRing(p, 1 - c.dist / was); } if (f > 1 && c.dist > RINGS_OUT * this.R) this.toFar(2, true); this.wake(); return; }
    if (this.mode === "dive") { const s = this.dv; s.alt = Math.max(BEND * Math.sinh(Math.asinh(s.alt / BEND) + Math.log(f)), this.air.end); if (s.alt > OVER * 1.08) this.toFar(); this.wake(); return; }
    if (f < 1 && this.ring && px !== undefined && !this.easing) { const p = this.pickRing(px, py); if (p && !this.blocked(p)) { this.toRings(p); this.wake(); return; } }
    super.zoom(f, px, py); if (!this.orbit && this.cam.dist * this.R < OVER && this.view && this.view.ready) { super.setup(); this.toDive(); }
  }
  rayAt(px, py) { const a = this.axes, r = this.canvas.getBoundingClientRect(), x = ((px - r.left) / r.width * 2 - 1 - a.ox) * a.th * a.asp, y = (1 - (py - r.top) / r.height * 2 - a.oy) * a.th; return unit(add(add(mul(a.x, x), a.y, y), a.z, -1)); }
  pickRing(px, py) { const r = this.v.rings; if (!r) return null; const d = this.rayAt(px, py), t = -this.eye[1] / d[1]; if (!(t > 0)) return null; const p = add(this.eye, d, t), l = Math.hypot(p[0], p[2]); return l < r[0] || l > r[1] || (this.body.id !== "saturn") ? null : p; }
  blocked(p) { const s = v => [v[0], v[1] / this.flat, v[2]], e = s(this.eye), g = add(s(p), e, -1), A = dot(g, g), b = dot(e, g), q = b * b - A * (dot(e, e) - 1); return q > 0 && b < 0 && (-b - Math.sqrt(q)) / A < 1; }
  pullRing(p, k) { const c = this.ringCam, f = this.ringPoint(c.r, c.lon), q = add(mul(f, 1 - k), p, k), out = unit([q[0], 0, q[2]]), turn = (lonOf(out) - c.lon) * RAD; c.r = clamp(Math.hypot(q[0], q[2]), this.v.rings[0], this.v.rings[1]); c.lon = lonOf(out); }
  pan(dx, dy) {
    if (this.mode === "far" || !this.axes) return super.pan(dx, dy); this.stopFlight(); const h = this.canvas.clientHeight / 2 / this.axes.th;
    if (this.mode === "rings") { const c = this.ringCam, f = this.ringPoint(c.r, c.lon), k = c.dist / this.R / h, z = this.axes.z, fw = unit([-z[0] + this.axes.y[0] * 1e-3, 0, -z[2] + this.axes.y[2] * 1e-3]), fwd = c.tilt < .02 ? unit([this.axes.y[0], 0, this.axes.y[2]]) : fw; this.pullRing(add(add(f, this.axes.x, -dx * k), fwd, dy * k / Math.max(Math.cos(c.tilt), .2)), 1); }
    else { const s = this.dv, g = this.frameAt(s.dir), l = (Math.abs(s.alt) * .8 + 9000) / this.R / h, f = add(mul(g.north, Math.cos(s.head)), g.east, Math.sin(s.head)), r = cross(f, g.up), m = add(mul(r, -dx * l), f, dy * l), a = len(m); if (a > 0) s.dir = unit(turned(s.dir, unit(cross(s.dir, m)), Math.min(a, .3))); }
    this.wake();
  }
  turn(dx, dy) { if (this.mode === "far") return super.turn(dx, dy); this.stopFlight(); if (this.mode === "rings") { const c = this.ringCam; c.head -= dx * .005; c.tilt = clamp(c.tilt - dy * .005, 0, 1.553); } else { const s = this.dv; s.head += dx * .004; s.look = clamp(s.look - dy * .004, -1.4, 1.35); } this.wake(); }
  held(dt) { if (this.keys.size > (this.keys.has("shift") ? 1 : 0)) this.stopFlight(); return super.held(dt); }
  leave() { super.leave(); }
  go(o) {
    if (!this.air || (o.ring === undefined && o.altitude === undefined)) { if (this.air && this.mode !== "far") { this.toFar(.01); this.easing = null; } this.flight = null; if (o.sun) this.sun = unit(o.sun); return super.go(o); }
    this.stopFlight(); this.orbit = false; this.spinning = false; this.shift = 0; this.reset = true; this.easing = null; if (o.sun) this.sun = unit(o.sun);
    if (o.ring !== undefined) { this.mode = "rings"; this.ringCam = { r: o.ring * 1000 / this.R, lon: o.lon || 0, side: o.side || (this.sun[1] >= 0 ? 1 : -1), dist: o.distance || 100, tilt: (o.tilt ?? 60) * RAD, head: (o.heading || 0) * RAD }; }
    else { this.mode = "dive"; this.dv = { dir: dirOf(o.lat || 0, o.lon || 0), alt: clamp(o.altitude, this.air.end, OVER), head: (o.heading || 0) * RAD, look: 0 }; if (o.tilt !== undefined) this.dv.look = o.tilt * RAD - this.pitch(); }
    this.wake(); return this;
  }
  state() { const s = super.state(); if (!this.air) return s; s.mode = this.mode; s.level = this.level; if (this.mode === "rings") { s.orbit = false; s.altitude = this.ringCam.dist * Math.cos(this.ringCam.tilt); s.rings = true; } if (this.mode === "dive") { s.orbit = false; s.lat = latOf(this.dv.dir); s.lon = lonOf(this.dv.dir); s.altitude = this.dv.alt; s.dive = this.reading(); } return s; }
  reading() { const z = this.dv.alt, a = this.air.at(Math.min(z, this.air.top)), l = this.air.layers.find(q => z <= q.z1 && z >= q.z0); return { pressurePa: a.bar * 1e5, temperatureC: a.K - 273.15, windMs: this.air.wind(a.bar), light: this.air.read(0, z)[1], layer: l ? l.name : null, basis: a.bar > this.data.measuredTo ? "computed" : "measured" }; }

  /* ----- the way by itself ----- */
  dive() {
    if (!this.air) return this; const v = this.v, steps = [], sunLon = lonOf(this.sun);
    if (v.rings && this.body.id === "saturn") steps.push({ secs: 3.5, begin: () => { this.ease(3.4, true); this.mode = "rings"; this.orbit = false; this.spinning = false; this.shift = 0; this.ringCam = { r: 1.78, lon: sunLon + 62, side: this.sun[1] >= 0 ? 1 : -1, dist: .55 * this.R, tilt: .9, head: .5 }; }, run: () => {} },
      { secs: 17, begin: () => { this.from = { ...this.ringCam }; }, run: u => { const c = this.ringCam, q = smooth(0, 1, u); c.dist = this.from.dist * Math.pow(26 / this.from.dist, Math.pow(q, .85)); c.tilt = mix(.9, 1.42, smooth(.45, 1, u)); c.head = .5 - q * .9; } },
      { secs: 6, begin: () => {}, run: (u, dt) => { this.ringCam.lon += dt * 9e-6 * Math.sin(Math.PI * clamp(u, 0, 1)) / RAD * .03; this.ringCam.tilt = 1.42 + .07 * smooth(0, 1, u); } },
      { secs: 6, begin: () => { this.from = { ...this.ringCam }; }, run: u => { const c = this.ringCam; c.dist = this.from.dist * Math.pow(.5 * this.R / this.from.dist, smooth(0, 1, u)); c.tilt = mix(this.from.tilt, 1.0, smooth(.2, 1, u)); } });
    const lat = this.data.diveLat ?? 18, lon = sunLon + 38;
    steps.push({ secs: 5, begin: () => { this.ease(4.9, true); this.mode = "far"; this.orbit = false; this.spinning = false; const c = this.cam; c.dir = dirOf(lat, lon); c.dist = .5; c.tilt = 0; c.head = 0; }, run: () => {} },
      { secs: 9, begin: () => {}, run: u => { this.cam.dist = .5 * Math.pow(OVER * .98 / this.R / .5, u * u * (3 - 2 * u) * .5 + u * .5); if (u >= 1) { super.setup(); this.toDive(2.5); } } },
      { secs: 78, begin: () => { if (this.mode !== "dive") this.toDive(2.5); this.from = { s: Math.asinh(this.dv.alt / BEND) }; }, run: u => { const a = this.from.s, l = this.air.layers, last = Math.asinh(l[l.length - 1].z0 * 1.25 / BEND), end = Math.asinh(this.air.end / BEND); const s = u < .13 ? mix(a, 2.1, u / .13) : u < .80 ? mix(2.1, last, (u - .13) / .67) : mix(last, end, (u - .80) / .20); this.dv.alt = BEND * Math.sinh(s); this.dv.head += this.step * .012; } });
    this.flight = { steps, i: -1, t: 0 }; this.next(); this.wake(); return this;
  }
  next() { const f = this.flight; f.i++; f.t = 0; if (f.i >= f.steps.length) { this.flight = null; return; } f.steps[f.i].begin(); }
  stopFlight() { if (this.flight && !this.flying) { this.flight = null; if (this.easing) this.easing = null; } }
  advance(dt) { this.step = dt; const e = this.easing; if (e) { e.t += dt / e.secs; if (e.t >= 1) this.easing = null; } const f = this.flight; if (f) { this.flying = true; f.t += dt; const s = f.steps[f.i], u = clamp(f.t / s.secs, 0, 1); s.run(u, dt); if (u >= 1 && this.flight) this.next(); this.flying = false; } this.busy = !!this.flight || !!this.easing || (this.mode === "dive" && !this.calm.matches); }
  loopStep(dt) { this.advance(dt); }

  /* ----- drawing ----- */
  draw() {
    const near = this.air && (this.mode !== "far" || this.easing); if (!near || !this.view || !this.view.ready) return super.draw();
    const gl = this.gl, v = this.v, a = this.axes, R = this.R, e = this.eye, volume = this.volume ? this.volume() : 0; const q = this.view, u = q.u, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x), t = (n, i, x) => { if (!u[n]) return; gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, x); gl.uniform1i(u[n], i); };
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, this.w, this.h); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.useProgram(q.p); gl.bindVertexArray(this.vao);
    f("uEye", ...e); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...this.sun); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uFlat", this.flat); f("uC", e[0] * e[0] + e[1] * e[1] / this.flat / this.flat + e[2] * e[2] - 1); f("uPix", 2 * a.th / this.h); f("uTime", this.time); f("uBack", this.o.back === undefined ? -1 : this.o.back);
    t("uMap", 0, this.map); t("uRing", 1, this.ring || this.black); f("uGain", v.gain || 1); f("uDetail", ...(v.detail || [.006, .1, 2])); f("uHaze", ...(v.haze || [.5, .5, .5])); f("uAir", v.air || .0006); const r = v.rings; if (r) f("uRings", r[0], r[1], (r[1] - r[0]) / 8192, 0); else f("uRings", 0, 0, 1, 0); f("uRingGain", v.ringGain || 1);
    f("uVolume", volume); f("uExpose", this.exposure || 1); f("uFade", this.sunWidth); f("uRes", this.w, this.h); f("uM", R); this.ringUniforms(q, f); if (this.volumeUniforms) this.volumeUniforms(q, f, t);
    gl.drawArrays(gl.TRIANGLES, 0, 3); this.drawPanel();
  }
  ringUniforms(q, f) {
    const gl = this.gl, u = q.u, e = this.eye, R = this.R, r = Math.hypot(e[0], e[2]), on = this.bodies && Math.abs(e[1]) * R < 3e7 ? 1 : 0; f("uSlab", clamp(e[1] * R, -1e9, 1e9), r * R, on, 0); if (!on || !u.uCellB) return;
    const h = [e[0] / r, e[2] / r]; f("uRadial", ...h); const w = this.bodies, p = w.wakePitchDeg * RAD; f("uPitch", Math.cos(p), Math.sin(p)); let k = 0; for (const [a, b, s] of w.wakes) k = Math.max(k, s * smooth(a - .004, a + .004, r) * (1 - smooth(b - .004, b + .004, r))); f("uWakes", k);
    const B = new Int32Array(15), F = new Float32Array(15); [16, 6.4, 2.4, .9, .32].forEach((c, i) => { const y = [8, 6.4, 6, 5.85, 5.76][i]; [e[0] * R, e[1] * R + y, e[2] * R].forEach((x, j) => { const n = Math.floor(x / c); B[i * 3 + j] = n; F[i * 3 + j] = x / c - n; }); }); gl.uniform3iv(u.uCellB, B); gl.uniform3fv(u.uCellF, F);
    const ang = Math.atan2(e[2], e[0]), x = r * R, y = ang * 1.2e8, B2 = new Int32Array(6), F2 = new Float32Array(6); [[60, 340], [23, 95]].forEach((l, i) => { const s = [(x * Math.cos(p) + y * Math.sin(p)) / l[0], (-x * Math.sin(p) + y * Math.cos(p)) / l[1]]; s.forEach((v, j) => { const n = Math.floor(v); B2[i * 3 + j] = n; F2[i * 3 + j] = v - n; }); }); gl.uniform3iv(u.uWakeB, B2); gl.uniform3fv(u.uWakeF, F2);
  }
  drawPanel() {}
}
window.GenesisDive = Dive;
})();
