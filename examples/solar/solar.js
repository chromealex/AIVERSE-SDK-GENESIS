/* GENESIS: the Solar System's bodies, from the whole body down to its surface or cloud tops.
 *
 *   const view = await GenesisSolar.mount(div, {body: "saturn", anchor: {x: .5, y: .5, radius: .4}, onPick: id => view.show(id)});
 *   view.show("io"); view.go({lat, lon, distance}); view.zoom(.8); view.home(); view.state(); view.layout(anchor); view.dispose();
 *
 * Bodies, their numbers and every word shown to people live in bodies.json; this file holds no prose.
 * Solid round bodies go through GenesisOrbit (atlas/orbit.js). Giant planets with their rings, the Sun, irregular
 * bodies and belts are drawn here. Moons, orbits and artificial satellites are a layer over either picture.
 * Artificial satellites fly where they are now, by the orbits tools/solar/live.py refreshes each day; view.timing says
 * how fresh they are, view.rate(60) runs the time ahead, view.rate(1) returns to now, onLive(timing) tells of changes.
 * Detail finer than a map's pixel is drawn, and it hangs on the body's own coordinates at a fixed wavelength,
 * so coming closer adds detail and never moves what was already there.
 */
(() => {
"use strict";
const TAU = Math.PI * 2, RAD = Math.PI / 180, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), mix = (a, b, t) => a + (b - a) * t;
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s], add = (a, b, s = 1) => [a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], len = a => Math.hypot(a[0], a[1], a[2]), unit = a => mul(a, 1 / (len(a) || 1));
const turned = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), d = dot(k, v) * (1 - c), x = cross(k, v); return [v[0] * c + x[0] * s + k[0] * d, v[1] * c + x[1] * s + k[1] * d, v[2] * c + x[2] * s + k[2] * d]; };
const turnBy = (m, p) => [m[0] * p[0] + m[3] * p[1] + m[6] * p[2], m[1] * p[0] + m[4] * p[1] + m[7] * p[2], m[2] * p[0] + m[5] * p[1] + m[8] * p[2]];
const smooth = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, bend = a => Math.atan2(Math.sin(a), Math.cos(a));   // bend: an angle the short way round
const dirOf = (lat, lon) => { const a = lat * RAD, o = lon * RAD; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
const latOf = d => Math.asin(clamp(d[1], -1, 1)) / RAD, lonOf = d => Math.atan2(-d[2], d[0]) / RAD;
const HERE = (typeof document !== "undefined" && document.currentScript && document.currentScript.src || "").replace(/[^/]*$/, "");
const LOW = .06;                                                                             // radii over the ground: below this the orbits are not drawn
const word = t => window.T ? window.T(t) : t;                                       // the site's translations, when the page has them
const once = {}; const script = src => once[src] = once[src] || new Promise((ok, no) => { const s = document.createElement("script"); s.src = src + (window.GENESIS_V || ""); s.onload = ok; s.onerror = () => no(new Error(src)); document.head.append(s); });
const fetched = {}; const json = u => fetched[u] = fetched[u] || fetch(u + (window.GENESIS_V || "")).then(r => { if (!r.ok) throw new Error(u + ": " + r.status); return r.json(); });

/* ----- shaders ----- */
const VS = `#version 300 es
out vec2 vP;void main(){vP=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(vP,0.,1.);}`;
const Lamp = window.GenesisLamp, TORCH = Lamp ? Lamp.GLSL : `
const vec3 uTorch=vec3(0); float torchBeam(vec3 p){ return 0.; } vec3 torchOn(vec3 p,vec3 n,vec3 alb){ return vec3(0); } vec3 torchShine(vec3 p,vec3 n,float sharp){ return vec3(0); }
`;   // the searchlight of when the page has lamp.js
const HEAD = `#version 300 es
precision highp float;precision highp int;precision highp sampler2D;
in vec2 vP;out vec4 O;
uniform vec3 uEye,uX,uY,uZ,uSun;uniform vec4 uLens;uniform float uC,uFlat,uPix,uTime,uBack;   // uLens: th*aspect, th, offset
vec3 ray(){return normalize(uX*((vP.x-uLens.z)*uLens.x)+uY*((vP.y-uLens.w)*uLens.y)-uZ);}
uint hash(ivec3 p,uint s){uint h=s*0x9E3779B1u;h=(h^uint(p.x))*0x85EBCA77u;h^=h>>15;h=(h^uint(p.y))*0xC2B2AE3Du;h^=h>>13;h=(h^uint(p.z))*0x27D4EB2Fu;h^=h>>16;return h*0x165667B1u^h>>11;}
float r01(uint h){return float(h&0xffffffu)/16777215.;}
vec3 grad(uint h){float z=float(h&0xffffu)/32767.5-1.,a=float(h>>16)*9.58738e-5,r=sqrt(max(0.,1.-z*z));return vec3(r*cos(a),r*sin(a),z);}
vec4 noised(vec3 x,uint s){                              // gradient noise and its slope
  ivec3 i=ivec3(floor(x));vec3 f=x-vec3(i),u=f*f*f*(f*(f*6.-15.)+10.),du=30.*f*f*(f*(f-2.)+1.);
  vec3 ga=grad(hash(i,s)),gb=grad(hash(i+ivec3(1,0,0),s)),gc=grad(hash(i+ivec3(0,1,0),s)),gd=grad(hash(i+ivec3(1,1,0),s)),ge=grad(hash(i+ivec3(0,0,1),s)),gf=grad(hash(i+ivec3(1,0,1),s)),gg=grad(hash(i+ivec3(0,1,1),s)),gh=grad(hash(i+ivec3(1,1,1),s));
  float va=dot(ga,f),vb=dot(gb,f-vec3(1,0,0)),vc=dot(gc,f-vec3(0,1,0)),vd=dot(gd,f-vec3(1,1,0)),ve=dot(ge,f-vec3(0,0,1)),vf=dot(gf,f-vec3(1,0,1)),vg=dot(gg,f-vec3(0,1,1)),vh=dot(gh,f-vec3(1,1,1));
  return vec4(va+u.x*(vb-va)+u.y*(vc-va)+u.z*(ve-va)+u.x*u.y*(va-vb-vc+vd)+u.y*u.z*(va-vc-ve+vg)+u.z*u.x*(va-vb-ve+vf)+(-va+vb+vc-vd+ve-vf-vg+vh)*u.x*u.y*u.z,
    ga+u.x*(gb-ga)+u.y*(gc-ga)+u.z*(ge-ga)+u.x*u.y*(ga-gb-gc+gd)+u.y*u.z*(ga-gc-ge+gg)+u.z*u.x*(ga-gb-ge+gf)+(-ga+gb+gc-gd+ge-gf-gg+gh)*u.x*u.y*u.z
    +du*(vec3(vb,vc,ve)-va+u.yzx*vec3(va-vb-vc+vd,va-vc-ve+vg,va-vb-ve+vf)+u.zxy*vec3(va-vb-ve+vf,va-vb-vc+vd,va-vc-ve+vg)+u.yzx*u.zxy*(-va+vb+vc-vd+ve-vf-vg+vh)));}
vec3 stars(vec3 d){vec3 c=vec3(0);if(uBack>=0.)return vec3(uBack);for(int k=0;k<2;k++){float s=k==0?90.:230.;vec3 q=d*s;ivec3 i=ivec3(floor(q));uint h=hash(i,uint(k+7));if((h&255u)>(k==0?5u:3u))continue;vec3 p=(vec3(float(h>>8&255u),float(h>>16&255u),float(h>>24))/255.*.4+.3+vec3(i));
  float r=length(normalize(p)-d)/max(uPix,.0004),m=pow(r01(h*7919u),7.)*(k==0?1.3:.5)+.05;c+=m*exp(-r*r*.9)*mix(vec3(1.,.78,.6),vec3(.72,.84,1.),r01(h*31u));}return c*.75;}
vec3 lin(vec3 c){return pow(c,vec3(2.2));}
vec3 show(vec3 c){c=max(c,0.);vec3 k=max(c-.7,0.);c=min(c,.7)+k/(1.+k*2.2);float g=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));return pow(c,vec3(1./2.2))+(g-.5)/255.;}
// The Sun over the finished picture, as atlas/star.js draws every star; open: how much of the sky is free there.
${TORCH}uniform float uSunR;
float glare(float R){return max(R,.0075*pow(min(R/.00465,1.),.3));}   // a small Sun dazzles too: its glow shrinks less than its disc
float halo(float x){x=max(x,1.);return (.5*exp(-(x-1.)*2.)+.12*exp(-(x-1.)*.45))*clamp((9.-x)/4.,0.,1.);}
float blaze(float x){return halo(x)+.42*pow(max(1.-x,0.),1.4);}   // within the glow of a small Sun the light rises to its disc
vec3 sunny(vec3 c,vec3 d,float open){if(uSunR<=0.||open<=0.)return c;float R=max(uSunR,uPix*1.3),G=max(glare(uSunR),R),a=2.*asin(min(length(d-uSun)*.5,1.));if(a>G*9.)return c;c=1.-(1.-c)*(1.-blaze(a/G)*.9*open);return mix(c,vec3(1.),clamp((R-a)/uPix+.5,0.,1.)*open);}
// Nearest distance along the ray to an ellipsoid of equatorial radius 1; x: t or -1, y: how far inside the rim the ray runs, in radii.
vec2 body(vec3 d){vec3 e=vec3(uEye.x,uEye.y/uFlat,uEye.z),g=vec3(d.x,d.y/uFlat,d.z);float a=dot(g,g),b=dot(e,g),q=b*b-a*uC,m=sqrt(max(0.,dot(e,e)-b*b/a));
  return vec2(q<0.||b>0.?-1.:uC/(-b+sqrt(q)),b>0.?-1.:1.-m);}
`;
const GIANT = HEAD + `
uniform sampler2D uMap,uRing;uniform vec4 uRings;uniform vec3 uDetail,uHaze;uniform float uGain,uRingGain,uAir;
vec4 rings(float r,float w){                              // colour and how much light passes straight down, over a width w
  float u=(r-uRings.x)/(uRings.y-uRings.x);if(uRings.y<=0.||u<0.||u>1.)return vec4(0,0,0,1);
  float g=w/(uRings.y-uRings.x);vec4 c=textureGrad(uRing,vec2(u,.5),vec2(g*1.2,0),vec2(0,g*1.2));c.rgb=lin(c.rgb);float t=c.a;
  float amp=smoothstep(0.,.15,1.-t)*smoothstep(0.,.25,t+.12);float l=uRings.z*3.;for(int k=0;k<9;k++){float f=smoothstep(1.2*w,3.*w,l);if(f<=0.)break;float n=noised(vec3(r/l,3.3,7.7),uint(40+k)).x;t=clamp(t+n*f*amp*.20,0.,1.);c.rgb*=1.+n*f*.10;l*=.5;}
  return vec4(c.rgb,1.-(1.-t)*uRingGain);}
vec4 clouds(vec3 p,vec3 n,float w,out vec3 slope){        // the map, folded by ever finer eddies
  vec3 q=p;float l=uDetail.x,h=0.,a=1.;slope=vec3(0);vec3 st=vec3(1.,uDetail.z,1.);
  float busy=.45+1.1*smoothstep(-.25,.45,noised(p*vec3(1.,2.6,1.)/(l*9.),77u).x);
  for(int k=0;k<11;k++){float f=smoothstep(1.4*w,3.5*w,l)*busy;if(f<=0.)break;vec4 e=noised(q*st/l,uint(k+11));vec3 g=e.yzw*st;q+=cross(n,g)*l*.17*f;h+=e.x*a*f;slope+=(g-n*dot(g,n))*a*f;l*=.53;a*=.74;}
  q=normalize(q);float lat=asin(clamp(q.y,-1.,1.));lat=atan(tan(lat)/(uFlat*uFlat));vec2 uv=vec2(atan(-q.z,q.x)/6.2831853+.5,.5-lat/3.14159265);
  vec3 q2=normalize(p);float u0=atan(-q2.z,q2.x)/6.2831853+.5;vec2 dx=vec2(dFdx(u0),dFdx(uv.y)),dy=vec2(dFdy(u0),dFdy(uv.y));dx.x-=floor(dx.x+.5);dy.x-=floor(dy.x+.5);float cap=max(w*.3,.0002);dx=clamp(dx,-vec2(cap*4.),vec2(cap*4.));dy=clamp(dy,-vec2(cap*4.),vec2(cap*4.));
  return vec4(lin(textureGrad(uMap,uv,dx,dy).rgb),h);}
void main(){
  vec3 d=ray(),c=vec3(0);vec2 b=body(d);float tr=abs(d.y)<1e-7?-1.:-uEye.y/d.y;float edge=clamp(b.y*uFlat/(uPix*max(length(uEye)-.9,.0)+1e-9)+.5,0.,1.);
  vec3 back=stars(d);float open=b.x>0.?1.-edge:1.;float tb=b.x,fr=max(abs(dFdx(length(uEye.xz+d.xz*tr))),abs(dFdy(length(uEye.xz+d.xz*tr))));
  // Air above the rim.
  {vec3 e=vec3(uEye.x,uEye.y/uFlat,uEye.z),g=normalize(vec3(d.x,d.y/uFlat,d.z));float t=max(-dot(e,g),0.);vec3 m=e+g*t;float h=length(m)-1.,s=dot(normalize(m),uSun);float k=h>0.?exp(-h/uAir):1.;if(t>0.)back=back*(1.-k*.9)+uHaze*k*smoothstep(-.12,.35,s)*.55;}
  if(tb>0.){
    vec3 p=uEye+d*tb,n=normalize(vec3(p.x,p.y/(uFlat*uFlat),p.z)),sl;float mu=max(-dot(n,d),.0),m0=dot(n,uSun),w=uPix*tb/max(sqrt(mu),.12);
    vec4 k=clouds(p,n,w,sl);vec3 a=k.rgb*(1.+uDetail.y*k.w);float relief=dot(sl,uSun-n*m0)*uDetail.y*.55;
    float lit=max(m0+relief*smoothstep(0.,.3,m0),0.),day=pow(lit,.92)*pow(max(mu,.04),-.06)*smoothstep(-.02,.10,m0);
    if(uRings.y>0.&&abs(uSun.y)>.002){float ts=-p.y/uSun.y;if(ts>0.){float r=length(p.xz+uSun.xz*ts);vec4 g=rings(r,max(w,ts*.0011));day*=mix(1.,pow(g.a,1./max(abs(uSun.y),.08)),.96);}}
    vec3 col=a*day*uGain;float fog=1.-exp(-.10*(1./max(mu,.03)-1.));col=mix(col,uHaze*max(m0,0.)*.8,fog*.55);
    float shine=uRings.y>0.?.012*smoothstep(-.6,.0,m0+.4):.0;col+=a*shine+torchOn(d*tb,n,a*uGain*3.1416);c=mix(back,col,edge);
  }else c=back;
  if(uRings.y>0.&&tr>0.&&(tb<0.||tr<tb)){
    vec3 p=uEye+d*tr;float r=length(p.xz),sl=max(abs(d.y),.012),w=max(fr,uPix*tr*.5);
    vec4 g=rings(r,w);float T=pow(max(g.a,1e-4),min(1./sl,12.)),same=step(0.,d.y*uSun.y*-1.);
    vec3 e=vec3(p.x,0.,p.z),s=vec3(uSun.x,uSun.y/uFlat,uSun.z);float sb=dot(e,s)/dot(s,s);vec3 m=e-s*sb;float dark=sb<0.?smoothstep(-.0012*max(1.,w*300.),.0012*max(1.,w*300.),length(m)-1.):1.;
    float ph=max(dot(d,-uSun),0.);vec3 col=g.rgb*(1.-T)*mix(.42*pow(g.a,.6),.72+.2*ph*ph,same);
    c=c*T+col*(dark*.985+.015);if(uTorch.x>0.)c+=g.rgb*(1.-T)*uTorch*torchBeam(d*tr)*.7;open*=T;
  }
  O=vec4(sunny(show(c),d,open),1.);
}`;
const STAR = HEAD + `
uniform sampler2D uMap;uniform float uGain;
float gran(vec3 p,float l,uint s,out float edge){vec3 q=p/l;ivec3 i=ivec3(floor(q));vec3 f=q-vec3(i);float a=9.,b=9.;uint id=0u;for(int z=-1;z<2;z++)for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){ivec3 o=ivec3(x,y,z);uint h=hash(i+o,s);vec3 c=vec3(o)+vec3(float(h&1023u),float(h>>10&1023u),float(h>>20&1023u))/1023.*.8+.1-f;float t=dot(c,c);if(t<a){b=a;a=t;id=h;}else b=min(b,t);}edge=sqrt(b)-sqrt(a);return r01(id);}
void main(){
  vec3 d=ray(),c=vec3(0);vec2 b=body(d);float R=length(uEye);
  if(b.x>0.){
    vec3 p=uEye+d*b.x,n=normalize(p);float mu=max(-dot(n,d),.0),w=uPix*b.x/max(mu,.15);
    vec3 q=p;float l=.02;for(int k=0;k<5;k++){vec4 e=noised(q/l,uint(k+3));q+=cross(n,e.yzw)*l*.10*smoothstep(w,3.*w,l);l*=.5;}q=normalize(q);
    vec2 uv=vec2(atan(-q.z,q.x)/6.2831853+.5,.5-asin(clamp(q.y,-1.,1.))/3.14159265);float g=max(w/6.28,.00005);float s=dot(textureGrad(uMap,uv,vec2(g/max(sqrt(1.-q.y*q.y),.05),0),vec2(0,g*2.)).rgb,vec3(.33));
    float spot=clamp((s-.10)/.80,0.,1.);                                                       // 1: quiet surface, 0: umbra
    float t=1.;{float e,l2=.0022,f=smoothstep(.5*l2,.12*l2,w);if(f>0.){vec3 z=p;z+=noised(p/.0016,71u).yzw*.00022+noised(p/.0006,72u).yzw*.00008;float id=gran(z,l2,5u,e);t+=f*((id-.5)*.16+smoothstep(-.02,.42,e)*.42-.33)*mix(.35,1.,spot);}f=smoothstep(.0009,.0002,w);if(f>0.)t+=f*noised(p/.0006,9u).x*.10;}
    vec4 sg=noised(p/.045,21u);t*=1.+.03*sg.x*smoothstep(.02,.004,w);
    float fac=smoothstep(.55,.15,mu)*smoothstep(.12,.5,noised(p/.05,31u).x+.6*noised(p/.017,32u).x)*exp(-pow(abs(n.y)/.55,4.));   // faculae show at the limb
    vec3 dark=vec3(1.)-vec3(.42,.58,.74)*(1.-mu)-vec3(.10,.16,.14)*(1.-mu)*(1.-mu);
    vec3 col=dark*pow(vec3(max(t,.0)),vec3(.8,1.3,2.1))*pow(vec3(max(spot,.02)),vec3(.95,1.25,1.6))*(1.+.22*fac);
    float edge=clamp(b.y/(uPix*max(R-.9,0.))+.5,0.,1.);c=col*1.45*uGain*edge;
  }
  {vec3 e=uEye;float t=max(-dot(e,d),0.);vec3 m=e+d*t;float h=max(length(m)-1.,0.);vec3 u=normalize(m);
    float eq=1.-abs(u.y);float ray=.5+.5*noised(u*3.1,51u).x+.45*noised(u*9.,52u).x*exp(-h*.5)+.25*noised(u*23.,53u).x;ray=mix(ray,1.,exp(-h*9.));
    float k=(.34*exp(-h*14.)+.12*exp(-h*3.2)+.035/(1.+h*h*5.))*mix(.55,1.25,eq*eq)*max(ray,.1);if(b.x<0.){c+=vec3(1.,.95,.90)*k*smoothstep(0.,.004,h+.0015)+stars(d)*(1.-exp(-h*1.2));
      float a=atan(u.z,u.x);float pr=smoothstep(.40,.62,noised(u*6.,61u).x+.5*noised(u*17.,62u).x)*exp(-h/.018)*smoothstep(.95,.5,abs(u.y));c+=vec3(1.,.24,.14)*pr*.9;}}
  {float z=max(R*uPix,1e-9),g=acos(clamp(-dot(d,normalize(uEye)),-1.,1.))/uPix;c+=(1.3*exp(-g*g*.12)+.28*exp(-g*.16))*smoothstep(.12,1.5,z);}   // from afar the Sun is a glare, not a disc
  O=vec4(show(c),1.);
}`;

/* ----- a camera like GenesisOrbit's, over a body of radius 1, drawn on its own canvas ----- */
class Far {
  constructor(canvas, o) {
    this.canvas = canvas; this.o = o; this.anchor = { x: .5, y: .5, radius: .4, ...o.anchor }; this.calm = matchMedia("(prefers-reduced-motion:reduce)"); this.time = 0; this.scale = 1; this.slow = 0; this.visible = true;
    const gl = this.gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance", preserveDrawingBuffer: !!o.preserve }); if (!gl) throw new Error("WebGL 2");
    this.queue = new Queue(gl); this.mobile = o.mobile === undefined ? matchMedia("(pointer:coarse)").matches : o.mobile; this.programs = {}; this.vao = gl.createVertexArray(); this.black = this.texture(new Uint8Array([0, 0, 0, 255]), 1, 1);
    this.aniso = gl.getExtension("EXT_texture_filter_anisotropic"); this.resize = new ResizeObserver(() => this.wake()); this.resize.observe(canvas);
    this.watch = new IntersectionObserver(e => { this.visible = e[e.length - 1].isIntersecting; this.wake(); }); this.watch.observe(canvas);
    document.addEventListener("visibilitychange", this.onVis = () => this.wake());
  }
  begin(name, fs, vs = VS) { // hands a program to the compiler and asks nothing yet: a question would wait for the answer
    const b = this.begun = this.begun || {}; if (b[name]) return b[name]; const gl = this.gl, p = gl.createProgram(), s = [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]].map(([t, src]) => { const x = gl.createShader(t); gl.shaderSource(x, src); gl.compileShader(x); gl.attachShader(p, x); return x; }); gl.linkProgram(p); return b[name] = { p, s };
  }
  async compiled(name, fs, vs) { // the first visit compiles for a third of a second; the page goes on meanwhile
    if (this.programs[name]) return; const gl = this.gl, k = gl.getExtension("KHR_parallel_shader_compile"), { p } = this.begin(name, fs, vs); gl.flush(); if (k) for (let i = 0; i < 600 && !this.dead && !gl.isContextLost() && !gl.getProgramParameter(p, k.COMPLETION_STATUS_KHR); i++) await new Promise(r => setTimeout(r, 16));
  }
  program(name, fs, vs = VS) {
    if (this.programs[name]) return this.programs[name]; const gl = this.gl, { p, s } = this.begin(name, fs, vs);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS) && !gl.isContextLost()) throw new Error(name + ": " + (s.map(x => gl.getShaderInfoLog(x)).filter(Boolean).join("\n") || gl.getProgramInfoLog(p)));
    const u = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name.replace(/\[0\]$/, ""); u[n] = gl.getUniformLocation(p, n); } return this.programs[name] = { p, u };
  }
  texture(src, w, h, wrap, sharp = !w) {
    const gl = this.gl, t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    if (w) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, src); else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, src);
    gl.generateMipmap(gl.TEXTURE_2D); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, wrap ? gl.REPEAT : gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    if (this.aniso && sharp) gl.texParameterf(gl.TEXTURE_2D, this.aniso.TEXTURE_MAX_ANISOTROPY_EXT, 8); return t;
  }
  async image(url) { const r = await fetch(url); if (!r.ok) throw new Error(url + ": " + r.status); let b = await createImageBitmap(await r.blob(), { colorSpaceConversion: "none", premultiplyAlpha: "none" });
    const max = this.gl.getParameter(this.gl.MAX_TEXTURE_SIZE); if (b.width > max) b = await createImageBitmap(b, { resizeWidth: max, resizeHeight: Math.max(1, Math.round(b.height * max / b.width)), resizeQuality: "high", premultiplyAlpha: "none", colorSpaceConversion: "none" }); return b; }
  async show(body, base) {
    const token = this.token = {}, v = body.view, dir = base + body.id + "/"; const [map, ring] = await Promise.all([this.image(dir + "color.jpg"), v.rings ? this.image(dir + "rings.png") : null, v.type === "star" ? this.compiled("star", STAR) : this.compiled("giant", GIANT)]); if (this.token !== token || this.dead) return this;
    const gl = this.gl; for (const t of this.maps || []) gl.deleteTexture(t); this.body = body; this.v = v; this.R = (v.radiusKm || body.facts.radiusKm) * 1000; this.flat = 1 - (v.flattening || 0); this.map = this.texture(map, 0, 0, true); this.ring = ring ? this.texture(ring, 0, 0, false, false) : null; this.maps = [this.map, this.ring].filter(Boolean);
    this.home(); this.wake(); return this;
  }
  home() { const v = this.v; this.sun = dirOf(v.sun ? v.sun[0] : 4, v.sun ? v.sun[1] : 40); const at = v.from || [8, 0]; this.cam = { dir: dirOf(at[0], at[1]), dist: 3, tilt: 0, head: -(v.roll || 0) * RAD }; this.orbit = true; this.north = this.cam.head; this.settled(); this.speed = 0; this.spinning = true; this.wake(); }
  get sunR() { return this.v.type === "star" || (this.o.back ?? -1) >= 0 ? 0 : .00465 / (this.au || 1); }                 // the Sun's radius in this sky
  settled() { this.shift = null; this.slack = 0; this.turnTo = this.climb = null; this.toDay = false; this.rates = {}; }
  /* The way out to the overview, without a jump. A step outwards says how much of the heading and the tilt may stay at the
     new distance (nothing at the overview); settle() turns the camera there no faster than the eye follows. `slack` is how
     far the camera still is from the overview's distance, as a logarithm. rise() is the whole way by itself. */
  outward(was) {
    const c = this.cam, far = this.far || 2, left = d => 1 - smooth(Math.log(far * .02), Math.log(far * .6), Math.log(d)), a = left(was), k = a > 1e-3 ? clamp(left(c.dist) / a, 0, 1) : 0; if (k >= 1 && !this.turnTo) return;
    const t = this.turnTo || c; this.turnTo = { head: Math.abs(c.dir[1]) > .966 ? c.head : this.north + bend(t.head - this.north) * k, tilt: t.tilt * k, quick: !!(this.climb && this.climb.quick) };
  }
  settle(dt) {
    const c = this.cam, q = this.rates, go = (n, left, top) => { const v = clamp(left * 4, -top, top), w = q[n] || 0; q[n] = w + (v - w) * Math.min(1, dt * 7); const s = q[n] * dt; return Math.abs(s) > Math.abs(left) && s * left > 0 ? left : s; }; let on = false;
    if (this.climb) { const g = this.climb; g.t += dt; const far = this.far || 2, left = Math.log(far / c.dist); if (this.orbit || this.guest && this.guest.flight) this.climb = null; else { on = true; g.on = true; this.zoom(Math.exp(Math.min(g.top * smooth(0, .6, g.t) * mix(1, g.quick ? .6 : .45, smooth(Math.log(far * .01), Math.log(far * .1), Math.log(c.dist))), left * 3) * dt)); g.on = false; } }
    if (this.orbit) { if (this.slack) { this.slack *= Math.exp(-3 * dt); if (Math.abs(this.slack) < 2e-4) this.slack = 0; on = true; } const top = Math.abs(c.dir[1]) > .966; if (c.tilt || !top && bend(c.head - this.north)) this.turnTo = { head: top ? c.head : this.north, tilt: 0 }; }      // over a pole no side is the right one
    if (this.guest && this.guest.flight) this.turnTo = null; const t = this.turnTo; if (t) { const h = bend(t.head - c.head), l = t.tilt - c.tilt; if (Math.abs(h) < 2e-4 && Math.abs(l) < 2e-4) { c.head = t.head; c.tilt = t.tilt; this.turnTo = null; q.head = q.tilt = 0; } else { c.head += go("head", h, t.quick ? 3.2 : 1.6); c.tilt += go("tilt", l, t.quick ? 2.4 : 1.2); on = true; } }
    if (this.toDay && (this.orbit || c.dist > (this.far || 2) * .2)) { const x = bend((lonOf(c.dir) - lonOf(this.sun)) * RAD), l = clamp(x, -.9, .9) - x; if (Math.abs(l) < 1e-3) { q.day = 0; if (this.orbit) this.toDay = false; } else { c.dir = unit(turned(c.dir, [0, 1, 0], go("day", l, 1))); on = true; } }
    return on;
  }
  rise(quick) {   // back to the overview from wherever the camera is, over the lit side; quick: straight up, on the way to another world
    if (!this.body) return this; if (this.calm.matches || this.o.manual || this.orbit && !this.slack) { this.home(); this.wake(); return this; }
    this.speed = 0; const far = this.far || 2; this.climb = { t: 0, top: clamp(Math.log(far / this.cam.dist) / (quick ? 1.1 : 2.2), 1.2, quick ? 12 : 6), quick }; this.toDay = !quick && this.v.type !== "star"; this.wake(); return this;
  }
  get min() { return this.v.near || .004; }
  get max() { return this.v.far || 40; }
  setup() {
    const c = this.canvas, dpr = Math.min(devicePixelRatio || 1, this.mobile ? 1.6 : 2, Math.sqrt((this.cap || (this.mobile ? 1.1e6 : 4.2e6)) / Math.max(1, c.clientWidth * c.clientHeight))) * this.scale;   // a large Retina window has 11 Mpx
    [this.w, this.h] = this.o.size || [Math.max(2, Math.round(c.clientWidth * dpr)), Math.max(2, Math.round(c.clientHeight * dpr))]; if (c.width !== this.w || c.height !== this.h) { c.width = this.w; c.height = this.h; }
    const cam = this.cam, a = this.anchor, asp = this.w / this.h, th = Math.tan(.31); if (this.orbit) { const rad = Math.max(a.radius * (this.v.frame || 1) * 2 * th, .01); this.far = 1 / Math.sin(Math.atan(rad)) - 1; cam.dist = this.far * Math.exp(this.o.manual ? 0 : this.slack); }
    { const far = this.far || 2, to = this.orbit ? 1 : smooth(Math.log(far * .12), Math.log(far * .6), Math.log(cam.dist)), d = this.shift === null || this.o.manual ? 0 : to - this.shift; this.drift = Math.abs(d) > .002; this.shift = this.drift ? this.shift + d * .12 : to; }
    const k = this.shift, ox = (a.x - .5) * 2 * k + (this.guest ? this.guest.aim(this) : 0), oy = (.5 - a.y) * 2 * k + (this.guest && this.guest.above || 0), up = cam.dir, e = Math.abs(up[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], up)), n = cross(up, e), fwd = unit(add(mul(n, Math.cos(cam.head)), e, Math.sin(cam.head)));
    const g = this.focus(up), back = unit(add(mul(up, Math.cos(cam.tilt)), fwd, -Math.sin(cam.tilt))); let eye = add(mul(up, g), back, cam.dist); const lift = len(eye) - this.ground(unit(eye)); if (lift < this.min * .5) eye = mul(unit(eye), this.ground(unit(eye)) + this.min * .5);
    const z = unit(add(eye, mul(up, g), -1)), x = unit(cross(cam.tilt < .001 ? fwd : up, z)), y = cross(z, x); this.eye = eye; this.altitude = (len(eye) - this.ground(unit(eye))) * this.R; this.axes = { x, y, z, th, asp, ox, oy };
  }
  ground(d) { return 1 / Math.hypot(d[0], d[1] / this.flat, d[2]); }                    // distance from the centre to the spheroid
  focus(d) { return this.ground(d); }                                                   // the height the camera looks at
  draw() {
    const gl = this.gl, v = this.v, a = this.axes, star = v.type === "star", q = star ? this.program("star", STAR) : this.program("giant", GIANT), u = q.u, e = this.eye, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x), t = (n, i, x) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, x); gl.uniform1i(u[n], i); };
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, this.w, this.h); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.useProgram(q.p); gl.bindVertexArray(this.vao);
    f("uEye", ...e); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...this.sun); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uFlat", this.flat); f("uC", e[0] * e[0] + e[1] * e[1] / this.flat / this.flat + e[2] * e[2] - 1); f("uPix", 2 * a.th / this.h); f("uTime", this.time); f("uSunR", this.sunR); f("uBack", this.o.back === undefined ? -1 : this.o.back);
    t("uMap", 0, this.map); f("uGain", (v.gain || 1) * (star ? mix(.6, 1, clamp(this.cam.dist / 1.4, 0, 1)) : 1)); if (!star) { const d = v.detail || [.006, .1, 2]; t("uRing", 1, this.ring || this.black); f("uDetail", ...d); f("uHaze", ...(v.haze || [.5, .5, .5])); f("uAir", v.air || .0006); const r = v.rings; if (r) f("uRings", r[0], r[1], (r[1] - r[0]) / 8192, 0); else f("uRings", 0, 0, 1, 0); f("uRingGain", v.ringGain || 1); }
    this.beam(f); gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  frame() { this.setup(); this.draw(); }
  // The searchlight in the units of this view, radii from the eye.
  beam(f) { if (Lamp) { const e = this.eye, rings = this.mode === "rings" && this.ringCam.dist / this.R, t = Lamp.beam(this.lamp, this.axes, 1, d => rings || Math.min(Lamp.reach(e, len(e) - this.altitude / this.R, d), Math.max(this.altitude, 1) * 9 / this.R), this.R); for (const k in t) f(k, ...t[k]); } }
  capture() { this.frame(); return this.canvas; }
  wake() { this.still = false; if (!this.raf && !this.dead && this.body && this.visible && !document.hidden && !this.o.manual) { this.last = performance.now(); this.raf = requestAnimationFrame(t => this.loop(t)); } }
  loop(now) {
    this.raf = 0; if (this.dead || !this.visible || document.hidden) return; if (this.queue.full) { this.raf = requestAnimationFrame(t => this.loop(t)); return; } this.raf = -1;                       // busy: a wake() from inside must not start a second loop
    const dt = clamp((now - this.last) / 1000, 0, .1), calm = this.calm.matches; this.last = now; this.time += dt; let moved = false;
    if (Math.abs(this.speed || 0) > 1e-3) { const s = clamp(this.speed * Math.min(1, dt * 9), -6 * dt, 6 * dt); this.speed -= s; this.zoom(Math.exp(s), ...(this.at || [])); moved = true; } else this.speed = 0;
    moved = this.settle(dt) || moved;
    if (this.keys && this.keys.size) moved = this.held(dt) || moved;
    if (this.advance) this.advance(dt); const spin = this.orbit && this.spinning && !calm; if (spin) { const a = dt * .02; this.cam.dir = turned(this.cam.dir, [0, 1, 0], a); this.sun = turned(this.sun, [0, 1, 0], a); }
    this.frame(); this.queue.push(); if (dt > .036) this.slow++; else if (dt < .02) this.slow -= .25; this.slow = clamp(this.slow, -40, 20); if (this.slow > 14 && this.scale > .4) { this.scale *= .85; this.slow = 0; } else if (this.slow < -38 && this.scale < 1) { this.scale = Math.min(1, this.scale * 1.08); this.slow = 0; }
    if (this.o.onFrame) this.o.onFrame(this, dt); const busy = spin || moved || this.drift || this.busy; if (busy || !this.still) { this.still = !busy; this.raf = requestAnimationFrame(t => this.loop(t)); } else this.raf = 0;
  }
  state() { const c = this.cam; return { lat: latOf(c.dir), lon: lonOf(c.dir), distance: c.dist * this.R, tilt: c.tilt / RAD, heading: c.head / RAD, altitude: this.altitude, orbit: this.orbit }; }
  layout(a) { Object.assign(this.anchor, a); this.wake(); }
  leave() { this.orbit = false; if (this.climb && !this.climb.on) { this.climb = null; this.toDay = false; } this.spinning = false; this.wake(); }
  go(o) { const c = this.cam; if (o.lat !== undefined || o.lon !== undefined) c.dir = dirOf(o.lat ?? latOf(c.dir), o.lon ?? lonOf(c.dir)); this.orbit = false; this.spinning = false; this.settled(); if (o.distance) c.dist = clamp(o.distance / this.R, this.min, this.max); if (o.tilt !== undefined) c.tilt = o.tilt * RAD; if (o.heading !== undefined) c.head = o.heading * RAD; if (o.hour !== undefined) this.sun = dirOf(latOf(this.sun), lonOf(c.dir) + (12 - o.hour) * 15); if (o.sun) this.sun = unit(o.sun); this.wake(); return this; }
  pick(px, py) { const a = this.axes, r = this.canvas.getBoundingClientRect(), x = ((px - r.left) / r.width * 2 - 1 - a.ox) * a.th * a.asp, y = (1 - (py - r.top) / r.height * 2 - a.oy) * a.th, d = unit(add(add(mul(a.x, x), a.y, y), a.z, -1)), s = v => [v[0], v[1] / this.flat, v[2]], e = s(this.eye), g = s(d), A = dot(g, g), b = dot(e, g), q = b * b - A * (dot(e, e) - 1); if (q < 0 || b > 0) return null; return add(this.eye, d, (-b - Math.sqrt(q)) / A); }
  zoom(f, px, py) {
    if (!this.body) return; const c = this.cam, was = c.dist, far = this.far || 2, p = px !== undefined && f < 1 && this.axes ? this.pick(px, py) : null; this.leave(); c.dist = clamp(was * f, this.min, this.max); const k = 1 - c.dist / was; if (p && k > 0) { const n = unit(add(mul(c.dir, 1 - k), unit(p), k)), q = this.forward(), e = Math.abs(n[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)); c.dir = n; c.head = Math.atan2(dot(q, e), dot(q, cross(n, e))); }      // with the same view: beside a pole the north itself turns if (f > 1) this.outward(was); else this.turnTo = null;
    if (f > 1 && was < far && c.dist >= far * .68) { this.orbit = true; this.slack = Math.log(c.dist / far); this.spinning = true; } this.wake();
  }
  pan(dx, dy) { const c = this.cam, a = this.axes; if (!a) return; this.spinning = false; this.turnTo = this.climb = null; this.toDay = false; const k = (this.orbit ? this.altitude / this.R : c.dist) / (this.canvas.clientHeight / 2) * a.th * (c.dist > 4 ? 4 / c.dist : 1) * (c.dist > 1 ? 1.4 : 1), up = c.dir; if (this.orbit && Math.abs(bend(c.head)) < .2) { this.globe(dx * k, dy * k); return; } const fw = unit(add(a.y, up, -dot(a.y, up))), t = add(mul(a.x, -dx * k), fw, dy * k / Math.max(Math.cos(c.tilt), .35)), l = len(t); if (l > 0) { const ax = cross(up, mul(t, 1 / l)), n = unit(turned(up, ax, Math.min(l, .5))), f = turned(this.forward(), ax, Math.min(l, .5)), e = Math.abs(n[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)); c.dir = n; c.head = Math.atan2(dot(f, e), dot(f, cross(n, e))); } this.wake(); }
  globe(x, y) {   // in the overview the body turns as a globe on its axis: a pole comes to the middle, not beyond, or north would jump to the other side
    const c = this.cam, d = c.dir, lat = Math.asin(clamp(d[1], -1, 1)), top = Math.max(1.48, Math.abs(lat)), to = clamp(lat + clamp(y, -.5, .5), -top, top), lon = Math.atan2(-d[2], d[0]) - clamp(x / Math.max(Math.cos(lat), .35), -.5, .5);
    c.dir = [Math.cos(to) * Math.cos(lon), Math.sin(to), -Math.cos(to) * Math.sin(lon)]; this.wake();
  }
  forward() { const c = this.cam, u = c.dir, e = Math.abs(u[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], u)); return unit(add(mul(cross(u, e), Math.cos(c.head)), e, Math.sin(c.head))); }
  turn(dx, dy) { const c = this.cam; this.leave(); this.turnTo = null; c.head += dx * .005; c.tilt = clamp(c.tilt - dy * .005, 0, c.dist > 1 ? .6 : 1.5); }
  held(dt) { const k = this.keys, s = 520 * dt * (k.has("shift") ? 3 : 1); let on = false; for (const [q, a, b] of [["KeyW", 0, s], ["KeyS", 0, -s], ["KeyA", s, 0], ["KeyD", -s, 0]]) if (k.has(q)) { this.leave(); this.pan(a, b); on = true; } for (const [q, a] of [["Equal", -1.4], ["NumpadAdd", -1.4], ["Minus", 1.4], ["NumpadSubtract", 1.4]]) if (k.has(q)) { this.zoom(Math.exp(a * dt)); on = true; } for (const [q, a] of [["KeyJ", .5], ["KeyL", -.5]]) if (k.has(q)) { this.sun = turned(this.sun, [0, 1, 0], a * dt); on = true; } return on; }
  // The two sticks of touch.js, -1..1: W A S D by degrees, and a turn of the head with the eye where it is.
  drive(x, y, dt) {
    const keys = this.keys; if (!keys || !this.body) return; const c = this.cam, free = this.mode && this.mode !== "far", a = this.axes, usual = a && !free ? 520 * c.dist * this.R * a.th / (this.canvas.clientHeight / 2) / Math.max(Math.cos(c.tilt), .35) : 1, k = free ? 2.2 : Math.min(2.2, (Math.max(this.altitude, .5) * 2 + 1.5) / usual);
    for (const [v, more, less] of [[y, "KeyW", "KeyS"], [x, "KeyD", "KeyA"]]) if (v) { this.keys = new Set([v > 0 ? more : less]); this.held(dt * k * Math.abs(v)); } this.keys = keys; this.wake();
  }
  gaze(x, y, dt) {
    if (!this.body) return; const c = this.cam; if (this.mode && this.mode !== "far" || this.orbit || c.dist > .1) return this.turn(x * 260 * dt, -y * 180 * dt);
    this.leave(); this.turnTo = null; const was = this.forward(), a = c.dist * Math.sin(c.tilt), h = c.dist * Math.cos(c.tilt); c.head += x * 1.3 * dt; c.tilt = clamp(c.tilt + y * .9 * dt, 0, Math.max(c.tilt, 1.45)); c.dist = h / Math.cos(c.tilt); c.dir = unit(add(add(c.dir, was, -a), this.forward(), c.dist * Math.sin(c.tilt))); this.wake();
  }
  interact(on = true) { const had = !!this.off, c = this.canvas; (this.off || []).forEach(f => f()); this.off = null; this.keys = null; c.style.touchAction = c.style.cursor = ""; if (on) this.input(); else if (had && this.body) this.home(); return this; }
  input() {
    const c = this.canvas, off = this.off = [], on = (n, f, o) => { c.addEventListener(n, f, o); off.push(() => c.removeEventListener(n, f, o)); }, ptr = new Map(); let pinch = null; this.keys = new Set(); c.style.touchAction = this.o.touch || "none"; if (!c.hasAttribute("tabindex")) c.tabIndex = 0; c.style.outline = "none";
    on("wheel", e => { if (!this.body || (this.o.wheel === "focus" && document.activeElement !== c && !e.ctrlKey)) return; e.preventDefault(); this.at = [e.clientX, e.clientY]; this.speed = clamp((this.speed || 0) + clamp(e.deltaY * (e.deltaMode ? 30 : 1), -160, 160) * (e.ctrlKey ? .008 : .0024), -2.4, 2.4); this.wake(); }, { passive: false });
    on("pointerdown", e => { c.focus({ preventScroll: true }); c.setPointerCapture(e.pointerId); ptr.set(e.pointerId, [e.clientX, e.clientY]); pinch = null; });
    on("pointermove", e => { const p = ptr.get(e.pointerId); if (!p || !this.body) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; ptr.set(e.pointerId, [e.clientX, e.clientY]); if (ptr.size === 1) { if (e.buttons & 6 || e.ctrlKey || e.altKey) this.turn(dx, dy); else this.pan(dx, dy); return; }
      const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]), m = [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]; if (pinch) { this.zoom(clamp(pinch.d / d, .5, 2), ...m); if (!this.orbit) this.turn(0, m[1] - pinch.m[1]); } pinch = { d, m }; });
    const up = e => { ptr.delete(e.pointerId); pinch = null; }; on("pointerup", up); on("pointercancel", up); on("contextmenu", e => e.preventDefault()); on("dblclick", e => { this.at = [e.clientX, e.clientY]; this.speed = -2; this.wake(); });
    on("keydown", e => { if (e.metaKey || !this.body) return; if (e.key === "Shift") this.keys.add("shift"); else if (e.code === "Home" || e.code === "KeyO") this.rise(); else if (e.code === "KeyH") { this.leave(); this.cam.tilt = this.cam.tilt > 1.3 ? .3 : 1.4; } else if (/^(Key[WASDJL]|Equal|Minus|Numpad(Add|Subtract))$/.test(e.code)) this.keys.add(e.code); else return; e.preventDefault(); this.wake(); });
    on("keyup", e => { this.keys.delete(e.key === "Shift" ? "shift" : e.code); }); on("blur", () => this.keys.clear());
  }
  dispose() { this.dead = true; cancelAnimationFrame(this.raf); this.watch.disconnect(); this.resize.disconnect(); document.removeEventListener("visibilitychange", this.onVis); (this.off || []).forEach(f => f()); const x = this.gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); }
}

/* The page may hide the spacecraft: window.GENESIS_SATELLITES = {on}, event "genesis:satellites" on window after a change
   (examples/site/satellites.js). */
const manmade = () => !window.GENESIS_SATELLITES || window.GENESIS_SATELLITES.on, alone = () => !!window.GENESIS_SATELLITES && window.GENESIS_SATELLITES.alone;   // one craft is chosen: no clouds of points, no orbits of small bodies
/* ----- orbits: planets, moons, belts and satellites over the picture ----- */
const KEPLER = `#version 300 es
precision highp float;uniform vec3 uEye,uX,uY,uZ,uSun;uniform vec4 uLens;uniform mat3 uSpin;uniform vec2 uView;
float kepler(float M,float e){M=mod(M+3.14159265,6.2831853)-3.14159265;float E=e<.8?M+e*sin(M):sign(M)*3.;for(int i=0;i<7;i++)E-=(E-e*sin(E)-M)/(1.-e*cos(E));return E;}
vec4 place(vec3 r){float w=-dot(r,uZ);return vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,0.,w);}`;
const HIDE = `#version 300 es
precision highp float;uniform vec3 uEye;uniform float uFlat;in vec3 vR;
bool hidden(){vec3 d=normalize(vR),e=vec3(uEye.x,uEye.y/uFlat,uEye.z),g=vec3(d.x,d.y/uFlat,d.z);float a=dot(g,g),b=dot(e,g),q=b*b-a*(dot(e,e)-1.);return q>0.&&b<0.&&(-b-sqrt(q))/a<length(vR);}`;
const LINE_V = KEPLER + `
layout(location=0)in vec4 iA;layout(location=1)in vec3 iP;layout(location=2)in vec3 iQ;layout(location=3)in vec4 iC;uniform float uN;out vec3 vR;out vec4 vC;     // iA: a, e, E now, radius
void main(){float s=float(gl_VertexID)/uN,E=iA.z-6.2831853*s,b=sqrt(1.-iA.y*iA.y);vec3 p=uSpin*(iA.x*((cos(E)-iA.y)*iP+b*sin(E)*iQ));vR=p-uEye;gl_Position=place(vR);vC=vec4(iC.rgb,iC.a*mix(1.,.16,pow(s,.45)));}`;
const LINE_F = HIDE + `in vec4 vC;out vec4 O;void main(){if(hidden())discard;O=vec4(vC.rgb*vC.a,vC.a);}`;
const DOT_V = KEPLER + `
layout(location=0)in vec4 iA;layout(location=1)in vec3 iP;layout(location=2)in vec3 iQ;layout(location=3)in vec4 iC;uniform float uMin;out vec3 vR;out vec4 vC;out float vS,vB;
void main(){float b=sqrt(1.-iA.y*iA.y);vec3 p=uSpin*(iA.x*((cos(iA.z)-iA.y)*iP+b*sin(iA.z)*iQ));vR=p-uEye;gl_Position=place(vR);float s=2.*iA.w/max(gl_Position.w,1e-6)/uLens.y*uView.y*.5;vB=s;vS=max(s,uMin*(iC.a>.5?1.5:1.))+2.;gl_PointSize=min(vS,512.);vC=iC;}`;
const DOT_F = HIDE + `in vec4 vC;in float vS,vB;uniform vec3 uX,uY,uZ,uSun;uniform float uGlow;out vec4 O;
void main(){if(hidden())discard;vec2 q=(gl_PointCoord*2.-1.)*vec2(1,-1)*vS/(vS-2.);float r=length(q),a=clamp((1.-r)*vS*.5+.5,0.,1.);if(a<=0.)discard;vec3 n=normalize(uX*q.x+uY*q.y+uZ*sqrt(max(0.,1.-min(r*r,1.))));float l=mix(1.,.03+.97*max(dot(n,uSun),0.),smoothstep(3.,9.,vB)*(1.-uGlow));O=vec4(vC.rgb*l*a,a);}`;
const CLOUD_V = KEPLER + `
layout(location=0)in float iA;layout(location=1)in vec4 iE;layout(location=2)in float iM;layout(location=3)in uvec2 iK;uniform mat3 uFrame;uniform float uT,uMu,uJ2,uSize,uFade;uniform vec4 uTint[8];out vec3 vR;out vec4 vC;
void main(){float e=iE.x,i=iE.y*3.14159265,n=uMu*pow(iA,-1.5),ci=cos(i),p=1.-e*e,k=1.5*uJ2/(iA*iA*p*p)*n,N=iE.z*6.2831853-k*ci*uT,w=iE.w*6.2831853+k*(2.-2.5*(1.-ci*ci))*uT,E=kepler(iM*6.2831853+n*uT,e);
  vec2 o=iA*vec2(cos(E)-e,sqrt(p)*sin(E));o=vec2(o.x*cos(w)-o.y*sin(w),o.x*sin(w)+o.y*cos(w));vec3 q=vec3(o.x*cos(N)-o.y*ci*sin(N),o.x*sin(N)+o.y*ci*cos(N),o.y*sin(i));vR=uSpin*(uFrame*q)-uEye;gl_Position=place(vR);
  vec4 c=uTint[int(iK.x)];float big=float(iK.y)/255.;vC=vec4(c.rgb,c.a*uFade*(uJ2>0.?.45+.8*big:clamp(1.5-1.6*big,.2,1.)));gl_PointSize=uSize*(uJ2>0.?.8+big:1.7-1.4*big);if(c.a<=0.)gl_Position=vec4(2,2,2,1);}`;
const CLOUD_F = HIDE + `in vec4 vC;out vec4 O;void main(){if(hidden())discard;float r=length(gl_PointCoord*2.-1.),a=vC.a*smoothstep(1.,.35,r);O=vec4(vC.rgb*a,a);}`;
const TONE = { planet: [.72, .80, 1, .8], dwarf: [.92, .74, .56, .55], asteroid: [.52, .47, .40, .12], comet: [.52, .58, .60, .14], craft: [1, .95, .75, .5], major: [.78, .86, 1, .75], regular: [.72, .80, 1, .55], inner: [.68, .78, .95, .40], back: [.95, .55, .42, .13], out: [.50, .75, .85, .13] };
const SATS = [[1, .93, .70, 1], [.45, .75, 1, .55], [.55, 1, .70, 1], [1, .62, .36, .9], [.72, .72, .80, .5], [.80, .48, .42, .45], [.62, .42, .42, .32], [0, 0, 0, 0]];

// Real time. Poles and turns of the IAU (degrees on the ICRF equator, days from J2000), attraction in km3/s2.
// The Earth turns by sidereal time: the elements of its satellites count from the equinox of the date.
const HOSTS = { sun: [286.13, 63.87, 84.176, 14.1844, 1.32712440018e11], mercury: [281.0103, 61.4155, 329.5988, 6.1385108, 22031.87], venus: [272.76, 67.16, 160.2, -1.4813688, 324858.6], earth: [0, 90, 190.46061837, 360.98564736629, 398600.4418], moon: [269.9949, 66.5392, 38.3213, 13.17635815, 4902.8], mars: [317.681, 52.887, 176.63, 350.89198226, 42828.375], jupiter: [268.057, 64.495, 284.95, 870.536, 126686531.9], saturn: [40.589, 83.537, 38.9, 810.7939024, 37931206], uranus: [257.311, -15.175, 203.81, -501.1600928, 5793951], neptune: [299.36, 43.46, 249.978, 541.1397757, 6835100], pluto: [132.993, -6.163, 302.695, 56.3625225, 869.6] };
const REAL = new Set(["earth", "moon", "mars", "mercury"]), J2 = 1.08262668e-3, FEED = "https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/gh-pages/live/", today = () => Date.now() / 864e5 + 2440587.5;
function pole(id, jd) { let [a, d, w, n] = HOSTS[id]; const t = jd - 2451545; w += n * t; if (id === "moon") { const e = (125.045 - .0529921 * t) * RAD; a -= 3.8787 * Math.sin(e); d += 1.5419 * Math.cos(e); w += 3.561 * Math.sin(e); } a *= RAD; d *= RAD; const N = [-Math.sin(a), Math.cos(a), 0], Z = [Math.cos(d) * Math.cos(a), Math.cos(d) * Math.sin(a), Math.sin(d)]; return { N, Z, T: cross(Z, N), w: (w % 360) * RAD }; }
const inBody = (p, v) => [dot(v, p.N), dot(v, p.Z), -dot(v, p.T)], fromBody = (p, v) => add(add(mul(p.N, v[0]), p.Z, v[1]), p.T, -v[2]);                  // ICRF and back to the axes of the orbits here
let feed = null; const fresh = url => feed = feed || (async () => { const stop = new AbortController(), t = setTimeout(() => stop.abort(), 9000); try { const r = await fetch(url + "live.json", { cache: "no-cache", signal: stop.signal }); if (!r.ok) return null; const d = await r.json(); return { ...d, url }; } catch { return null; } finally { clearTimeout(t); } })();

// Two frames may wait for the GPU, not more: a longer queue answers the hand seconds late and hangs the page.
class Queue {
  constructor(gl) { this.gl = gl; this.run = []; }
  get full() { const gl = this.gl, q = this.run; while (q.length && gl.getSyncParameter(q[0], gl.SYNC_STATUS) === gl.SIGNALED) gl.deleteSync(q.shift()); if (q.length < 2 || gl.isContextLost()) return false; gl.flush(); return true; }
  push() { const gl = this.gl; this.run.push(gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0)); }
}

class Orbits {
  constructor(el, o) {
    this.o = o; const c = this.canvas = document.createElement("canvas"); c.style.cssText = "position:absolute;inset:0;width:100%;height:100%;pointer-events:none"; this.words = document.createElement("div"); this.words.style.cssText = "position:absolute;inset:0;overflow:hidden;pointer-events:none"; el.append(c, this.words);
    const gl = this.gl = c.getContext("webgl2", { antialias: true, alpha: true, premultipliedAlpha: true, preserveDrawingBuffer: !!o.preserve }); if (!gl) throw new Error("WebGL 2"); this.programs = {}; this.calm = matchMedia("(prefers-reduced-motion:reduce)").matches; this.t = 0; this.tags = []; this.clouds = [];
    this.begin = Far.prototype.begin; this.lineF = Far.prototype.program.call(this, "line", LINE_F, LINE_V); this.dotF = Far.prototype.program.call(this, "dot", DOT_F, DOT_V); this.cloudF = Far.prototype.program.call(this, "cloud", CLOUD_F, CLOUD_V); this.vao = gl.createVertexArray(); this.buf = gl.createBuffer(); this.queue = new Queue(gl);
  }
  shader(name, fs, vs) { return Far.prototype.program.call(this, name, fs, vs); }
  async show(host, base, lang) {
    const token = this.token = {}; for (const q of this.clouds) { this.gl.deleteVertexArray(q.vao); this.gl.deleteBuffer(q.buf); } if (this.small) this.small.close(); this.rows = []; this.clouds = []; this.host = null; this.clear(); const [d, w, now] = await Promise.all([json(base + "orbits.json"), json(base + "names.json").catch(() => ({})), HOSTS[host.id] && this.o.live !== false ? fresh(this.o.live || FEED) : null]); if (token !== this.token) return;
    const probes = now && now.craft[host.id] || [], sats = host.id === "earth" && now && now.satellites && today() - now.satellites.jd < 6 ? now.satellites : null, rows = (d.hosts[host.id] || []).filter(r => r[3] < 1 && !probes.some(p => p.id === r[0])); if (!rows.length && !probes.length) return; this.host = host; this.feed = now; this.sats = sats; this.warp = 0; this.data = d; this.names = w[lang] || {}; const R = host.view.radiusKm || host.facts.radiusKm;
    this.t = today() - d.jd; this.turn = this.t;
    this.rows = rows.map(r => { const irregular = !/planet|dwarf|asteroid|comet|craft|major|regular|inner/.test(r[13] || ""), normal = cross([r[6], r[7], r[8]], [r[9], r[10], r[11]]);
      return { id: r[0], name: this.names[r[0]] || r[1], a: r[2], e: r[3], M: r[4] * RAD, n: r[5] * RAD, P: r.slice(6, 9), Q: r.slice(9, 12), r: (r[12] || 0) / R, km: r[12], kind: r[13], tone: TONE[r[13]] || (irregular ? normal[1] < 0 ? TONE.back : TONE.out : TONE.inner), rank: (r[13] === "planet" ? 1e6 : r[13] === "major" || r[13] === "craft" ? 1e5 : 0) + (r[12] || (r[13] === "dwarf" ? 900 : 1)) }; });
    for (const p of probes) if (p.els.length) this.rows.push({ id: p.id, name: (this.names[p.id] || (lang === "ru" ? p.ru : p.en)) + (p.off ? ` (${word("не работает")})` : ""), probe: p, r: 0, km: null, kind: "craft", tone: p.off ? TONE.back : TONE.craft, rank: host.id === "sun" ? 800 : 1e5 });
    if (host.id === "earth") for (const r of this.rows) if (r.kind === "craft" && !r.probe) r.old = true;                                               // elements of the snapshot: the place is a guess
    this.rows.sort((a, b) => b.rank - a.rank); this.flat = 1 - (host.view.flattening || 0); const quick = Math.max(...this.rows.filter(r => !r.probe && (r.rank > 200 || this.rows.length < 6)).map(r => r.n), .01); this.quick = TAU / quick / 90 * 86400; this.rate = REAL.has(host.id) ? 1 : this.quick;   // seconds of the sky a second
    const cloud = async (file, mu, j2, frame, tint, jd, names) => { const r = await fetch(file); if (!r.ok) return; const b = await r.arrayBuffer(); if (token !== this.token) return; this.put(b, { file, mu, j2, frame, tint, names, t0: jd }); if (this.o.onReady) this.o.onReady(); };
    const jobs = []; if (host.id === "earth") { const mu = 86400 * Math.sqrt(398600.4418 / 6378.137 ** 3); if (sats) jobs.push(cloud(now.url + "satellites.bin", mu, J2, d.equator, SATS, sats.jd, now.url + "satellites.txt")); jobs.push(cloud(base + "satellites.bin", mu, J2, d.equator, sats ? SATS.map((t, i) => i < 4 ? [0, 0, 0, 0] : t) : SATS, d.satellitesJd, base + "satellites.txt")); }
    if (host.id === "sun") jobs.push((async () => { if (!window.GenesisSmall) await script(base + "small.js"); if (token !== this.token) return; this.small = this.small || new window.GenesisSmall.Small(this, base + "small/"); await this.small.open(d); if (this.o.onReady) this.o.onReady(); })().catch(e => console.warn(e))); await Promise.all(jobs);
  }
  // A cloud of bodies, 16 bytes each (tools/solar/orbits.py); t0: the date of its elements. fill() moves them, show limits how many are drawn.
  put(b, q) {
    const gl = this.gl, vao = gl.createVertexArray(), buf = gl.createBuffer(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, buf); gl.bufferData(gl.ARRAY_BUFFER, b, gl.STATIC_DRAW);
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 1, gl.FLOAT, false, 16, 0); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 4, gl.UNSIGNED_SHORT, true, 16, 4); gl.enableVertexAttribArray(2); gl.vertexAttribPointer(2, 1, gl.UNSIGNED_SHORT, true, 16, 12); gl.enableVertexAttribArray(3); gl.vertexAttribIPointer(3, 2, gl.UNSIGNED_BYTE, 16, 14); gl.bindVertexArray(null);
    q = { ...q, vao, buf, n: b.byteLength / 16, raw: new DataView(b), t0: q.t0 - this.data.jd, fill: x => { gl.bindBuffer(gl.ARRAY_BUFFER, buf); gl.bufferData(gl.ARRAY_BUFFER, x, gl.DYNAMIC_DRAW); } }; this.clouds.push(q); return q;
  }
  get reach() { return this.rows && this.rows.length ? Math.max(...this.rows.map(r => r.probe && this.host.id === "sun" || r.kind === "comet" || r.kind === "asteroid" || r.id === "sedna" ? 0 : r.a * (1 + r.e))) : 0; }
  get jd() { return this.data.jd + this.t; }
  spin() { // the map turns under the orbits; sped up past an hour a second it would only flicker, so it stands
    if (!this.host || !HOSTS[this.host.id]) return [1, 0, 0, 0, 1, 0, 0, 0, 1]; const a = -pole(this.host.id, this.data.jd + this.turn).w, c = Math.cos(a), s = Math.sin(a); return [c, 0, -s, 0, 1, 0, s, 0, c];
  }
  tick(dt) { if (!this.host) return; if (this.rate === 1 && !this.warp) this.t = today() - this.data.jd; else if (!this.calm) this.t += dt * this.rate / 86400; if (this.rate <= 3600) this.turn = this.t; }
  // Where the Sun is over the turning map now.
  sunlight() {
    const id = this.host && this.host.id; if (!id || id === "sun" || !HOSTS[id]) return null; const jd = this.jd, key = id === "moon" ? "earth" : id, r = this.data.hosts.sun.find(q => q[0] === key); if (!r) return null; const row = { a: r[2], e: r[3], M: r[4] * RAD, n: r[5] * RAD, P: r.slice(6, 9), Q: r.slice(9, 12) }, icrf = fromBody(pole("sun", jd), mul(this.at(row), -1)); return unit(turnBy(this.spin(), inBody(pole(id, jd), icrf)));
  }
  // The nearest set of elements of a craft, Kepler's orbit in between.
  aim(r) {
    const p = r.probe, jd = this.jd, i = clamp(Math.round((jd - p.from) / p.step), 0, p.els.length - 1), dt = jd - p.from - i * p.step, [a, e, inc, node, peri, M] = p.els[i], id = this.host.id, mu = HOSTS[id][4], R = this.host.view.radiusKm || this.host.facts.radiusKm, n = Math.sqrt(mu / Math.abs(a) ** 3) * 86400, ci = Math.cos(inc * RAD), k = id === "earth" ? 1.5 * J2 * (6378.137 / (a * (1 - e * e))) ** 2 * n : 0;
    const N = node * RAD - k * ci * dt, w = peri * RAD + k * (2 - 2.5 * (1 - ci * ci)) * dt, si = Math.sin(inc * RAD), cN = Math.cos(N), sN = Math.sin(N), cw = Math.cos(w), sw = Math.sin(w), f = pole(id, jd); r.P = inBody(f, [cN * cw - sN * sw * ci, sN * cw + cN * sw * ci, sw * si]); r.Q = inBody(f, [-cN * sw - sN * cw * ci, -sN * sw + cN * cw * ci, cw * si]); r.a = a / R; r.e = e; r.n = n; r.M = M * RAD + n * (dt - this.t); r.late = jd - p.from - p.step * (p.els.length - 1); return r;
  }
  at(r) { if (r.probe) this.aim(r); if (r.e >= 1) { const m = r.M + r.n * this.t; let H = Math.asinh(m / r.e); for (let i = 0; i < 30; i++) H -= (r.e * Math.sinh(H) - H - m) / (r.e * Math.cosh(H) - 1); return add(mul(r.P, r.a * (Math.cosh(H) - r.e)), r.Q, -r.a * Math.sqrt(r.e * r.e - 1) * Math.sinh(H)); }
    const M = ((r.M + r.n * this.t + Math.PI) % TAU + TAU) % TAU - Math.PI; let E = r.e < .8 ? M + r.e * Math.sin(M) : Math.sign(M) * 3; for (let i = 0; i < 12; i++) E -= (E - r.e * Math.sin(E) - M) / (1 - r.e * Math.cos(E)); r.E = E; const b = Math.sqrt(1 - r.e * r.e); return add(mul(r.P, r.a * (Math.cos(E) - r.e)), r.Q, r.a * b * Math.sin(E)); }
  draw(v, dt) { // v: {eye (radii), axes, sun, altitude (radii), glow}
    const c = this.canvas, gl = this.gl, dpr = Math.min(devicePixelRatio || 1, 2, Math.max(1, Math.sqrt(5.5e6 / Math.max(1, c.clientWidth * c.clientHeight)))), [w, h] = this.o.size || [Math.round(c.clientWidth * dpr), Math.round(c.clientHeight * dpr)]; if (!w || !h) return; if (c.width !== w || c.height !== h) { c.width = w; c.height = h; }
    gl.viewport(0, 0, w, h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); const show = this.host && v.altitude > LOW; this.tick(dt); if (!show || this.solid && this.solid.lost) { for (const r of this.rows || []) r.xy = null; this.label([], v); if (this.solid) this.solid.draw(this); return; }
    const a = v.axes, spin = this.spin(), use = p => { const u = p.u, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x); gl.useProgram(p.p); f("uEye", ...v.eye); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...v.sun); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uFlat", this.flat); f("uView", w, h); gl.uniformMatrix3fv(u.uSpin, false, spin); return f; };
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.disable(gl.DEPTH_TEST);
    const n = this.rows.length, near = clamp((v.altitude - .06) / .3, 0, 1), far = len(v.eye), data = new Float32Array(n * 14), all = manmade(), one = alone(); this.rows.forEach((r, i) => { r.p = this.at(r); if (r.e >= 1) r.a = Math.abs(r.a); const fade = clamp(Math.min(r.a * (1 + r.e) / far * 14 - .35, 1), 0, 1) * near * clamp(1.6 - r.a / far * .16, r.rank > 5e4 ? .35 : 0, 1), big = r.rank > 5e4 || r === this.hot; r.fade = fade; const open = r.e >= 1 || r.probe && this.host.id === "sun" && r.a > 3e4, l = open ? len(r.p) : 0; data.set([...(open ? [l, 0, 0, 0, ...mul(r.p, 1 / l), ...r.Q] : [r.a, r.e, r.E, r.r, ...r.P, ...r.Q]), r.tone[0], r.tone[1], r.tone[2], (r === this.hot ? .95 : r.tone[3] * (big ? .75 : .8)) * (open ? 0 : r.old ? .5 : 1) * fade], i * 14); if (r.id === this.self || r.id === this.close || r !== this.hot && (!all && r.kind === "craft" || one && /asteroid|comet|dwarf/.test(r.kind))) {   /* a model stands there, or the page hides craft */ r.fade = 0; data.fill(0, i * 14, i * 14 + 14); }; });
    gl.bindVertexArray(this.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.buf); gl.bufferData(gl.ARRAY_BUFFER, data, gl.DYNAMIC_DRAW); [[4, 0], [3, 16], [3, 28], [4, 40]].forEach(([k, o], i) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, k, gl.FLOAT, false, 56, o); gl.vertexAttribDivisor(i, 1); });
    use(this.lineF)("uN", 240); gl.drawArraysInstanced(gl.LINE_STRIP, 0, 241, n);
    if (this.small) this.small.frameOf(v, dt);
    for (const q of this.clouds) { if (q.j2 ? !all : one) continue; const f = use(this.cloudF), u = this.cloudF.u, near2 = q.j2 ? clamp(1.6 - far / 90, .25, 1) * near : clamp(far / 260, .0, 1); if (near2 <= 0) continue; gl.uniformMatrix3fv(u.uFrame, false, q.frame); f("uT", this.t - q.t0); f("uMu", q.mu); f("uJ2", q.j2); f("uSize", (q.j2 ? 2.1 : 3.) * h / 900 + .5); f("uFade", near2); gl.uniform4fv(u.uTint, (this.filter && q.j2 ? q.tint.map((t, i) => this.filter.includes(i) ? t : [0, 0, 0, 0]) : [...q.tint, ...Array(8).fill([0, 0, 0, 0])].slice(0, 8)).flat()); gl.bindVertexArray(q.vao); gl.drawArrays(gl.POINTS, 0, q.show ?? q.n); }
    gl.bindVertexArray(this.vao); const f = use(this.dotF); f("uMin", 2.6 * h / 900 + .8); f("uGlow", this.host.id === "sun" ? 1 : 0); gl.drawArraysInstanced(gl.POINTS, 0, 1, n); gl.bindVertexArray(null);
    this.label(this.rows, v, spin); if (this.small) this.small.mark(v); if (this.solid) this.solid.draw(this);
  }
  screen(p, v, spin) { const q = [spin[0] * p[0] + spin[3] * p[1] + spin[6] * p[2], spin[1] * p[0] + spin[4] * p[1] + spin[7] * p[2], spin[2] * p[0] + spin[5] * p[1] + spin[8] * p[2]], r = add(q, v.eye, -1), a = v.axes, w = -dot(r, a.z); if (w <= 0) return null; const d = unit(r), s = x => [x[0], x[1] / this.flat, x[2]], e = s(v.eye), g = s(d), A = dot(g, g), b = dot(e, g), k = b * b - A * (dot(e, e) - 1); if (k > 0 && b < 0 && (-b - Math.sqrt(k)) / A < len(r)) return null;
    return [(dot(r, a.x) / (a.th * a.asp * w) + a.ox) * .5 + .5, .5 - (dot(r, a.y) / (a.th * w) + a.oy) * .5, w]; }
  clear() { for (const t of this.tags || []) t.remove(); this.tags = []; this.note(null); }
  tag() { const t = document.createElement("span"); t.className = "solar-tag"; t.style.cssText = "position:absolute;left:0;top:0;font-size:12px;line-height:1;font-weight:500;letter-spacing:.01em;color:#dfe7fa;text-shadow:0 0 6px #000,0 0 2px #000;white-space:nowrap;padding:6px 8px;will-change:transform"; this.words.append(t); return t; }
  note(s) { if (!s) { if (this.mark) this.mark.style.display = "none"; return; } const t = this.mark = this.mark || this.tag(); t.style.display = ""; t.style.color = "#fff"; t.textContent = `${s.name} · ${s.old ? "≈ " : ""}${Math.round(s.altitudeKm).toLocaleString(window.T ? window.T.locale : undefined)} ${word("км")}`; t.style.transform = `translate(${(s.xy[0] + 3).toFixed(1)}px,${(s.xy[1] - 12).toFixed(1)}px)`; }
  label(rows, v, spin) {
    const W = this.words.clientWidth, H = this.words.clientHeight, taken = []; let k = 0; const most = W < 700 ? 9 : 22; if (!((this.looked = (this.looked || 0) + 1) & 15) || !this.busy) { const o = this.words.getBoundingClientRect(); this.busy = [...document.querySelectorAll(".sky~.here,.bar>*")].filter(e => e.offsetWidth).map(e => { const q = e.getBoundingClientRect(); return [q.left - o.left, q.top - o.top, q.right - o.left, q.bottom - o.top]; }); }   // what of the page lies over the picture
    for (const r of rows) { r.xy = null; if (r.id === this.close || r.fade < .12 && r !== this.hot) continue; const s = this.screen(r.p, v, spin); if (!s) continue; const x = s[0] * W, y = s[1] * H; r.xy = [x, y]; if (x < 4 || y < 4 || x > W - 8 || y > H - 8) continue; if (k >= most && r !== this.hot) continue; if (/^S\//.test(r.name) && r !== this.hot) continue; const wide = r.name.length * 7 + 16; if (r !== this.hot && taken.some(t => Math.abs(t[1] - y) < 17 && x < t[0] + t[2] && t[0] < x + wide) || r !== this.hot && this.busy.some(b => x < b[2] && x + wide > b[0] && y - 12 < b[3] && y + 10 > b[1])) continue; taken.push([x, y, wide]);
      let t = this.tags[k++]; if (!t) this.tags.push(t = this.tag());
      if (t.textContent !== r.name) t.textContent = r.name; const live = this.o.known(r.id); t.style.opacity = r === this.hot ? 1 : clamp(r.fade, .25, .92) * (live ? 1 : .72); t.style.color = r === this.hot ? "#fff" : live ? "#eaf0ff" : "#b9c3da"; t.style.display = ""; t.style.transform = `translate(${(x + 3).toFixed(1)}px,${(y - 12).toFixed(1)}px)`; }
    for (; k < this.tags.length; k++) this.tags[k].style.display = "none";
  }
  // The artificial satellite under a point of the canvas: the shader's orbit in doubles, for all of them.
  satellite(x, y, v, d = 9) {
    if (!v || v.altitude <= LOW || !manmade()) return null; const W = this.words.clientWidth, H = this.words.clientHeight, spin = this.spin(); let best = null, m = d;
    for (const q of this.clouds) if (q.j2) { const T = this.t - q.t0, F = q.frame; for (let i = 0; i < q.n; i++) { const o = i * 16, k = q.raw.getUint8(o + 14); if (!q.tint[k][3] || (this.filter && !this.filter.includes(k))) continue; const a = q.raw.getFloat32(o, true), u = j => q.raw.getUint16(o + 4 + j * 2, true) / 65535, e = u(0), inc = u(1) * Math.PI, n = q.mu * a ** -1.5, ci = Math.cos(inc), p = 1 - e * e, K = 1.5 * q.j2 / (a * a * p * p) * n, N = u(2) * TAU - K * ci * T, w = u(3) * TAU + K * (2 - 2.5 * (1 - ci * ci)) * T, M = (u(4) * TAU + n * T) % TAU; let E = M + e * Math.sin(M); for (let j = 0; j < 4; j++) E -= (E - e * Math.sin(E) - M) / (1 - e * Math.cos(E));
      const X = a * (Math.cos(E) - e), Y = a * Math.sqrt(p) * Math.sin(E), A = X * Math.cos(w) - Y * Math.sin(w), B = X * Math.sin(w) + Y * Math.cos(w), g = [A * Math.cos(N) - B * ci * Math.sin(N), A * Math.sin(N) + B * ci * Math.cos(N), B * Math.sin(inc)], pos = [0, 1, 2].map(c => F[c] * g[0] + F[c + 3] * g[1] + F[c + 6] * g[2]), s = this.screen(pos, v, spin); if (!s) continue; const l = Math.hypot(s[0] * W - x, s[1] * H - y); if (l < m) { m = l; best = { index: i, names: q.names, old: T > 6, kind: ["active", "starlink", "navigation", "geostationary", "retired", "rocket", "debris"][k], altitudeKm: (len(pos) - 1) * 6378.137, periodMin: TAU / n * 1440, inclinationDeg: inc / RAD, xy: [s[0] * W, s[1] * H] }; } } }
    return best;
  }
  near(x, y, d = 16) { let best = null, m = d; for (const r of this.rows || []) if (r.xy && r.fade > .1) { const wide = !/^S\//.test(r.name) && x > r.xy[0] && x < r.xy[0] + r.name.length * 7 + 12 && Math.abs(y - r.xy[1]) < 9 ? 6 : 99, q = Math.min(Math.hypot(r.xy[0] - x, r.xy[1] - y), wide); if (q < m) { m = q; best = r; } } return best; }
  dispose() { this.clear(); this.canvas.remove(); this.words.remove(); const x = this.gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); }
}

/* ----- one view for every body ----- */
class Solar {
  constructor(el, o) {
    this.el = el; this.o = o; this.base = o.base || HERE; this.lang = (o.lang || document.documentElement.lang || "en").slice(0, 2); this.anchor = { x: .5, y: .5, radius: .4, ...o.anchor }; if (getComputedStyle(el).position === "static") el.style.position = "relative"; this.canvas = {};
    this.over = new Orbits(el, { ...o, known: id => this.opens(id), onReady: () => this.wake() }); el.addEventListener("pointerdown", this.down = e => { this.from = [e.clientX, e.clientY]; }, true); el.addEventListener("pointermove", this.move = e => this.hover(e));
    el.addEventListener("click", this.tap = e => { if (!this.on || (this.from && Math.hypot(e.clientX - this.from[0], e.clientY - this.from[1]) > 6)) return; const r = el.getBoundingClientRect(), h = this.over.near(e.clientX - r.left, e.clientY - r.top, e.pointerType === "touch" ? 26 : 16); if (h && this.opens(h.id) && o.onPick) o.onPick(h.id); else if (this.body && this.body.id === "sun" && this.over.small) this.stone(h, e.clientX - r.left, e.clientY - r.top); });
    this.seen = true; this.watch = new IntersectionObserver(e => { this.seen = e[e.length - 1].isIntersecting; this.wake(); }); this.watch.observe(el); addEventListener("genesis:satellites", this.turned = () => { this.craft = null; this.over.note(null); this.wake(); if (this.live && this.live.wake) this.live.wake(); });
  }
  async show(id) {
    const token = this.token = {}; if (!this.bodies) { const d = await json(this.base + "bodies.json"); this.bodies = new Map((d.bodies || d).filter(b => b.ready !== false).map(b => [b.id, b])); } const b = this.bodies.get(id); if (!b) throw new Error("no body " + id); const craft = b.view.type === "craft" ? b : null, at = craft ? this.bodies.get(b.view.over) : b.view.as ? { ...this.bodies.get(b.view.as), view: { ...this.bodies.get(b.view.as).view, ...b.view } } : b;
    const kind = at.view.type === "globe" || at.view.type === "rock" ? at.view.type : "space"; if (!this[kind]) await this.make(kind); if (token !== this.token) return this; const v = this[kind]; v.rest = false; const host = this.bodies.get(at.parent), far = (host && host.id !== "sun" ? host : at).facts; v.au = far && far.distanceKm ? far.distanceKm / 1.495979e8 : 1; v.anchor = { ...v.anchor, ...this.anchor }; const stay = craft && this.stage === v && this.body === at && this.over.host, orbits = stay ? Promise.resolve() : this.over.show(at, this.base, this.lang).then(() => { if (token !== this.token) return; this.widen(); if (!craft) this.face(); if (this.o.onLive) this.o.onLive(this.timing); }); if (!craft) { this.over.solid = null; this.over.self = null; if (this.probe) this.probe.interact(false); }
    if (craft && !this.probe) { if (!window.GenesisProbe) await script(this.base + "probe.js"); this.probe = new (window.GenesisProbe({ add, mul, dot, cross, len, unit, clamp, turnBy, RAD }))(this); }
    const place = craft ? at.id : id; if (stay) await this.probe.load(craft, this.base); else await Promise.all([kind === "globe" ? v.show((this.o.maps || {})[place] || at.view.maps || this.base + place + "/globe/") : v.show(at, this.base), craft && this.probe.load(craft, this.base), craft && orbits]); if (token !== this.token) return this;
    this.body = at; this.stage = v; this.live = craft ? this.probe : v; this.craftBody = craft; this.sunny = true; this.swing = null; if (craft) { v.interact(false); this.over.solid = this.probe; this.over.self = id; this.over.rate = 1; this.over.warp = 0; this.over.tick(0); this.probe.anchor = { ...this.anchor }; this.probe.home0(); this.probe.place(); } for (const k of ["globe", "space", "rock"]) if (this[k]) { this[k].canvas.style.visibility = k === kind ? "" : "hidden"; this[k].rest = k !== kind; } this.caption = this.words(); this.widen(); if (b.view.go) this.go(b.view.go); this.layout(this.anchor); this.interact(this.on); if (!craft) this.face(); else if (this.o.onLive) this.o.onLive(this.timing); this.wake(); return this;
  }
  // An asteroid or a comet was pressed: its orbit is lit, on the main screen its card opens.
  async stone(h, x, y) { const s = this.over.small; try { const row = h && /asteroid|comet|dwarf/.test(h.kind) ? (await s.find(h.name, 1))[0] : null, b = row ? await s.reach(row) : await s.pick(x, y, this.eye()); if (b || !h) s.choose(b); } catch (e) { console.warn(e); } }
  // Whether a world is drawn by the globe of atlas/orbit.js, the one with the long programs.
  globular(id) { let b = this.bodies && this.bodies.get(id); if (b && b.view.type === "craft") b = this.bodies.get(b.view.over); if (b && b.view.as) b = this.bodies.get(b.view.as); return !!b && b.view.type === "globe"; }
  // What a click can open: a world of its own, or a craft that has a card (examples/craft/craft.js).
  opens(id) { return !!(this.o.listed && this.o.listed(id) || this.bodies && this.bodies.get(id) || window.GenesisCraft && window.GenesisCraft.has(id)); }
  hover(e) {
    if (e.buttons || e.pointerType === "touch" || !this.live || this.live === this.probe || this.low) return; const r = this.el.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top, h = this.over.near(x, y) || this.over.pin || null, tell = this.o.onHover || (() => {});
    if (h !== this.over.hot) { this.over.hot = h; this.stage.canvas.style.cursor = h && this.opens(h.id) ? "pointer" : ""; tell(h && { id: h.id, name: h.name, radiusKm: h.km, distanceKm: h.a * this.live.R / 1000, periodDays: TAU / h.n, known: this.opens(h.id) }); }
    clearTimeout(this.looking); if (this.body.id !== "earth" || h) return; if (!this.craft || Math.hypot(this.craft.xy[0] - x, this.craft.xy[1] - y) > 9) { this.craft = null; this.over.note(null); } this.looking = setTimeout(() => this.look(x, y, tell), 110);
  }
  look(x, y, tell) {                                                                    // going through 30,000 orbits takes a few frames: only when the pointer rests
    if (this.dead || !this.body || this.body.id !== "earth" || this.live === this.probe || this.low) return; const s = this.over.satellite(x, y, this.eye()); if (!s) { if (this.craft) { this.craft = null; this.over.note(null); tell(null); } return; }
    this.lists = this.lists || {}; (this.lists[s.names] = this.lists[s.names] || fetch(s.names).then(q => q.text()).then(t => t.split("\n"))).then(n => { if (this.low) return; s.name = n[s.index]; this.craft = s; this.over.note(s); tell(s); });
  }
  async make(kind) {
    const c = document.createElement("canvas"); c.style.cssText = "position:absolute;inset:0;width:100%;height:100%;display:block"; this.el.insertBefore(c, this.over.canvas); const o = { ...this.o, anchor: this.anchor, interactive: false, wheel: this.o.wheel || "always", maps: undefined, onMake: undefined, onFrame: (v, dt) => { if (v === this.stage) { this.trace(dt); if (this.o.onFrame) this.o.onFrame(this, dt); } } };
    if (kind === "space") { if (!window.GenesisDive) await script(this.base + "dive.js"); this.space = this.carry(new window.GenesisDive(c, o)); return; } if (kind === "rock") { if (!window.GenesisRock) await script(this.base + "rock.js"); this.rock = new (window.GenesisRock(Far, HEAD))(c, o); this.carry(this.rock); return; } if (!window.GenesisOrbit) await script(this.o.orbit || this.base + "../atlas/orbit.js"); const start = {}; for (const b of this.bodies.values()) if (b.view.type === "globe" && b.view.from) start[b.name.en] = { lat: b.view.from[0], lon: b.view.from[1] }; this.globe = this.carry(await window.GenesisOrbit.mount(c, { ...o, start }));
  }
  // Before each frame of a planet: the Sun where it is now, or the camera of the craft that flies here.
  carry(v) {
    // A view behind another one rests: the sea of a hidden Earth would go on drawing its clouds for ever.
    const wake = v.wake.bind(v), loop = v.loop.bind(v); v.wake = () => { if (!v.rest) wake(); }; v.loop = t => { if (v.rest) v.raf = 0; else loop(t); };
    const setup = v.setup.bind(v), key = v instanceof Far ? "sun" : "sunDir"; v.setup = () => {
      const c = this.probe, flying = this.live === c && c && this.stage === v && c.place(); v.ride = null;
      if (flying) { const a = c.axes, eye = mul(c.eye, key === "sunDir" ? v.R : 1); v.ride = { eye, x: a.x, y: a.y, z: a.z, ox: a.ox, oy: a.oy }; v[key] = c.sun; v.orbit = false; v.spinning = false; v.shift = 0; v.cam = { dir: unit(c.eye), dist: (len(c.eye) - 1) * (key === "sunDir" ? v.R : 1), tilt: 0, head: 0 }; }
      else if (this.stage === v && this.live === v && this.real) { if (v.keys && (v.keys.has("KeyJ") || v.keys.has("KeyL"))) this.sunny = false; const s = this.sunny && this.over.sunlight(); if (s) { const w = this.dawn ? unit(add(mul(v[key], .94), s, .0601)) : s; if (this.dawn && dot(w, s) > .99999) this.dawn = false; v[key] = this.dawn ? w : s; } }
      setup(); if (flying && key === "sun") { v.eye = c.eye; v.axes = c.axes; v.altitude = (len(c.eye) - 1) * v.R; } }; return v;
  }
  get real() { const o = this.over; return !!(o.host && this.body && o.host.id === this.body.id && REAL.has(o.host.id) && o.rate === 1 && !o.warp); }
  // The overview starts over the day side, as near to the usual side as the hour allows.
  face() { const v = this.stage; if (!v || this.live !== v || !this.real || !v.orbit || !this.sunny) return; const s = this.over.sunlight(); if (!s) return; let d = v.cam.dir, t = lonOf(d) - lonOf(s); t = ((t + 540) % 360) - 180; const m = clamp(t, -48, 48); if (m !== t) d = dirOf(latOf(d), lonOf(s) + m); v.cam.dir = d; v.spinning = false; this.swing = null; v.wake(); }
  sway(dt) { const v = this.stage; if (!v || this.live !== v || !this.real || !v.orbit || this.over.calm) return; v.spinning = false; if (v.speed) return; let w = this.swing; if (!w || w.last !== v.cam.dir) w = this.swing = { base: v.cam.dir, t: 0 }; w.t += dt; w.last = v.cam.dir = turned(w.base, [0, 1, 0], .45 * Math.sin(w.t * .04)); v.wake(); }
  // Seconds of the sky in a second here: 1 is now, as it is; more runs ahead from this moment.
  rate(x) { const o = this.over; o.rate = x || 1; o.warp = o.rate === 1 ? 0 : 1; if (o.rate === 1) o.tick(0); this.sunny = true; if (this.o.onLive) this.o.onLive(this.timing); this.wake(); return this; }
  // What the layer of orbits shows: {rate, usual, real, date, data, exact, text}.
  get timing() {
    const o = this.over; if (this.probe && this.live === this.probe && this.probe.lost) return { rate: 1, real: false, exact: false, lost: true, text: word("Где аппарат сейчас, неизвестно: свежие орбиты не загрузились") + "." }; if (!o.host || this.low) return null; const id = o.host.id, craft = id === "earth" ? !!o.sats : o.rows.some(r => r.probe), any = craft || id === "earth", place = window.T && window.T.locale || this.lang, say = d => d.toLocaleString(place, { day: "numeric", month: "long", hour: "2-digit", minute: "2-digit" }), at = jd => new Date((jd - 2440587.5) * 864e5), data = any ? at(craft ? o.feed.jd : o.data.satellitesJd) : null;
    const text = o.rate !== 1 ? word("Время ускорено, раз:") + " " + Math.round(o.rate).toLocaleString(place) : !any ? "" : craft ? word("Орбиты на") + " " + say(data) : word("Орбиты примерные, на") + " " + say(data); const dark = this.live && this.live === this.probe && this.probe.lit < .5 ? " " + word("Сейчас аппарат в тени планеты.") : ""; return { rate: o.rate, usual: o.quick, real: o.rate === 1, date: at(o.jd), data, exact: craft, text: text && text + (dark && "." + dark) };
  }
  // Near the ground and under water no orbit is drawn: none answers the pointer, and what was said of one is taken back.
  settle(low) {
    if (low === !!this.low) return; this.low = low; if (low) { clearTimeout(this.looking); this.craft = null; this.over.note(null); if (this.over.hot !== this.over.pin) this.over.hot = this.over.pin || null; if (this.stage) this.stage.canvas.style.cursor = ""; if (this.o.onHover) this.o.onHover(null); }
    if (this.o.onLive) this.o.onLive(this.timing);
  }
  widen() { if (this.live === this.probe && this.probe) return; const v = this.live, r = this.over.reach; if (!v || !this.body) return; const reach = r ? r * 3.6 : 0; if (v === this.globe) v.reach = reach * v.R; else v.v = { ...v.v, far: Math.max(v.v.far || 6, reach) }; }
  eye() { const v = this.stage, c = this.probe; if (this.live === c && c && c.axes) return { eye: c.eye, axes: c.axes, sun: c.sun, altitude: len(c.eye) - 1 }; const k = v === this.globe ? 1 / v.R : 1; return { eye: mul(v.eye, k), axes: v.axes, sun: v === this.globe ? v.sunDir : v.sun, altitude: v.altitude / v.R }; }
  trace(dt = 0, now = this.o.manual) { if (!this.stage || !this.stage.axes) return; const q = this.over.queue; this.owed = (this.owed || 0) + dt; if (!now && q.full) return; this.traced = performance.now(); const e = this.eye(); this.settle(e.altitude <= LOW && this.live !== this.probe); this.over.draw(e, this.owed); this.owed = 0; if (!now) q.push(); }
  wake() { if (this.live) this.live.wake(); if (!this.raf && !this.dead && !this.o.manual) { this.raf = requestAnimationFrame(t => this.beat(t)); } }
  beat(now) { this.raf = 0; if (this.dead || !this.seen || document.hidden) { if (!this.dead && this.seen) setTimeout(() => this.wake(), 700); return; } const moving = this.over.host && !this.over.calm; if (moving && now - (this.beaten || 0) > 28) { const dt = Math.min(.1, (now - (this.beaten || now)) / 1000); this.beaten = now; if (this.live === this.probe && this.probe) { this.probe.step(dt); this.stage.wake(); } else this.sway(dt); } if (moving && now - (this.traced || 0) > (this.over.rate === 1 ? 160 : 30)) this.trace(Math.min(.2, (now - (this.traced || now)) / 1000)); if (moving) this.raf = requestAnimationFrame(t => this.beat(t)); }
  get far() { return this.live ? this.live.far * (this.live === this.probe ? this.probe.R : this.live === this.globe ? 1 : this.live.R) : 0; }   // metres to the body in the overview
  state() { return this.live ? { ...this.live.state(), body: (this.craftBody || this.body).id } : { altitude: NaN, orbit: true }; }
  layout(a) { Object.assign(this.anchor, a); if (this.live) this.live.layout({ ...this.anchor }); this.wake(); }
  interact(on = true) { this.on = !!on; for (const v of [this.globe, this.space, this.rock, this.probe]) if (v && v !== this.live) v.interact(false); if (this.live && !!this.live.off !== this.on) this.live.interact(this.on); return this; }
  go(o) { if (o.hour !== undefined || o.sun) this.sunny = false; this.live.go(o); this.wake(); return this; }
  zoom(f, x, y) { this.live.zoom(f, x, y); this.wake(); }
  get steers() { return !!(this.live && this.live.drive); }                            // a craft is only looked at, there is nowhere to fly beside it
  drive(x, y, dt) { if (this.steers) this.live.drive(x, y, dt); this.wake(); }
  gaze(x, y, dt) { if (this.steers) this.live.gaze(x, y, dt); this.wake(); }
  home() { this.live.home(); this.sunny = true; this.dawn = false; this.face(); this.wake(); }
  rise(quick) { if (!this.live.rise || this.live.orbit) return this.home(); this.live.rise(quick); if (!quick && !this.sunny) this.sunny = this.dawn = true; this.wake(); }   // the same without a jump; the Sun of this hour comes back gradually
  async speak(lang) { this.lang = lang; if (!this.body) return; this.caption = this.words(); const pin = this.over.pin && this.over.pin.id, k = this.over.filter; this.over.clear(); await this.over.show(this.body, this.base, lang); this.over.filter = k; if (this.live === this.probe && this.probe) this.over.rate = 1; if (this.o.onLive) this.o.onLive(this.timing); this.mark(pin); }   // the moons' names in another language
  mark(id) { this.over.pin = this.over.hot = id ? (this.over.rows || []).find(r => r.id === id) || null : null; this.wake(); }   // keep one moon's orbit lit
  dive() { if (this.live.dive) this.live.dive(); this.wake(); return this; }           // the way into a giant planet by itself (dive.js)
  sink(level) { this.live.sink(level); this.wake(); }
  words() { const b = this.craftBody || this.body; return b === this.body && this.stage === this.space ? this.space.caption : word(b.caption || ""); }   // what is measured and what is drawn
  filter(kinds) { this.over.filter = kinds; this.wake(); }                          // which classes of satellites to show, null for all
  capture() { this.stage.capture(); this.trace(0, true); }
  // Are there spacecraft round this world (for the box that hides them)?
  // What has a name in the scene now, and the names the page gives it: the same as in its list.
  get rows() { return this.over.host ? this.over.rows.map(r => ({ id: r.id, name: r.name, kind: r.kind })) : []; }
  name(of) { for (const r of this.over.rows || []) { const n = of(r.id); if (n) r.name = n + (r.probe && r.probe.off ? ` (${word("не работает")})` : ""); } this.wake(); }
  get manned() { return !!this.over.host && (this.over.rows.some(r => r.kind === "craft") || this.over.clouds.some(q => q.j2)); }
  dispose() { this.dead = true; removeEventListener("genesis:satellites", this.turned); cancelAnimationFrame(this.raf); if (this.probe) this.probe.dispose(); this.watch.disconnect(); for (const v of [this.globe, this.space, this.rock]) if (v) { v.dispose(); v.canvas.remove(); } this.over.dispose(); for (const [n, f, c] of [["pointerdown", this.down, true], ["pointermove", this.move], ["click", this.tap]]) this.el.removeEventListener(n, f, c); }
}
window.GenesisSolar = { sky: { pole, inBody, fromBody }, parts: { Far, HEAD, GIANT, tools: { VS, script, TAU, RAD, clamp, mix, dot, mul, add, cross, len, unit, turned, dirOf, latOf, lonOf } }, async mount(el, o = {}) { const v = new Solar(el, o); v.on = o.interactive !== false; if (o.onMake) o.onMake(v); await v.show(o.body || "saturn"); return v; },
  // a spacecraft alone on a transparent canvas, for its small picture
  async still(el, body, size, base = HERE) {
    await script(base + "probe.js"); const o = { size: [size, size], preserve: true, known: () => false }, over = new Orbits(el, o), host = { over, o, anchor: { x: .5, y: .5, radius: .38 } }, c = new (window.GenesisProbe({ add, mul, dot, cross, len, unit, clamp, turnBy, RAD }))(host); over.host = { id: "earth", view: { radiusKm: 6378 }, facts: {} }; over.data = { jd: 2461330.5, hosts: { sun: [] } }; over.turn = 0; over.rate = 0; over.rows = [{ id: body.id, a: 1.07, e: 0, M: 0, n: 90, P: [.8, .5, .33], Q: unit([-.5, .8, 0]) }];
    await c.load({ ...body, view: { ...body.view, fill: Math.max(body.view.fill || 0, .1) } }, base); over.canvas.width = over.canvas.height = size; c.place(); const gl = over.gl; gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); c.draw(over); return over.canvas; } };
})();
