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
    const N = this.N = 1024, d = this.d, t = this.table = new Float32Array(N * 3 * 4), dz = (this.top - this.end) / (N - 1), column = 1e5 / (d.mu * 1.66054e-27 * d.gravity), ray = [6.1e-32, 9.4e-32, 18.7e-32].map(s => s * column), ch4 = [11, 1.2, .1].map(k => k * (d.methane || .003)), F = [0, 0, 0]; let tau = 0, soft = 0;
    for (let i = 0; i < N; i++) { const z = this.top - i * dz, a = this.at(z), H = GAS * a.K / (d.mu * 1e-3 * d.gravity), gas = ray.map(r => r * a.bar / H), eat = ch4.map((k, c) => (k + [.007, .010, .016][c]) * a.bar / H); let s = 0, haze = 0; const own = [0, 0, 0];
      for (const l of this.layers) { const u = (z - l.z0) / (l.z1 - l.z0); if (u < 0 || u > 1) continue; const f = l.kind === "haze" ? l.tau / (l.z1 - l.z0) * 1.62 * smooth(0, .15, u) * Math.pow(1 - u, .55) : l.tau * (l.cover || 1) / (l.z1 - l.z0); s += f; if (l.kind === "haze") haze += f; for (let c = 0; c < 3; c++) own[c] += f * l.absorb[c]; }
      tau += (s + gas[1]) * dz; soft += (s * .2 + gas[1]) * dz; const w = this.shine(a.K, sunlight), k = i * 4;
      for (let c = 0; c < 3; c++) { const ab = own[c] + eat[c], sc = s * .2 + gas[c]; F[c] += Math.sqrt(3 * ab * (ab + sc)) * dz; t[k + c] = Math.exp(-F[c]) / (1 + .62 * soft); t[k + c + N * 4] = t[k + c] * .72 * (1 - Math.exp(-(this.top - z) / 6e4)); t[k + c + N * 8] = w[c]; }
      t[k + 3] = tau; t[k + 3 + N * 4] = gas[1] + 1e-9; t[k + 3 + N * 8] = haze; }
  }
  read(row, z) { const x = clamp((this.top - z) / (this.top - this.end), 0, 1) * (this.N - 1), i = Math.min(this.N - 2, Math.floor(x)), f = x - i, o = row * this.N * 4; return [0, 1, 2, 3].map(c => mix(this.table[o + i * 4 + c], this.table[o + i * 4 + 4 + c], f)); }
  shine(T, sunlight) { return [610e-9, 550e-9, 465e-9].map((l, i) => { const b = 1.19104e-16 / l ** 5 / (Math.exp(.0143878 / (l * T)) - 1), sun = 1.19104e-16 / l ** 5 / (Math.exp(.0143878 / (l * 5772)) - 1) * 2.1646e-5 * sunlight; return b / sun; }); }
  wind(bar) { return along(this.d.wind.length > 1 ? this.d.wind : [[0, this.d.wind[0][1]], [1e6, this.d.wind[0][1]]], bar); }
}

const half = v => { if (v <= 6e-8) return 0; if (v < 6.1e-5) return Math.round(v / 5.96e-8); if (v > 65504) return 31743; const e = Math.floor(Math.log2(v)); return (e + 15 << 10) + Math.round((v / 2 ** e - 1) * 1024); };

/* ----- shaders ----- */
const FUNCS = GIANT.slice(HEAD.length, GIANT.indexOf("void main(){"));
const NOISED = HEAD.slice(HEAD.indexOf("vec4 noised(vec3 x,uint s){"), HEAD.indexOf("vec3 stars(")).replace("vec4 noised(vec3 x,uint s){", "vec4 noisedAt(ivec3 b,vec3 x,uint s){").replace(/hash\(i/g, "hash(b+i");   // the same noise, its cell named in whole numbers
const RINGS = `
uniform vec4 uSlab;uniform vec2 uRadial,uPitch;uniform float uM,uWakes;uniform ivec3 uCellB[5];uniform vec3 uCellF[5];uniform ivec3 uWakeB[2];uniform vec3 uWakeF[2];   // uSlab: eye over the plane, its radius, on, seconds
const vec4 KIND[5]=vec4[5](vec4(16.,3.3,8.,.05),vec4(6.4,1.5,6.4,.14),vec4(2.4,.58,6.,.34),vec4(.9,.21,5.85,.9),vec4(.32,.075,5.76,2.4));   // cell, radius, half the slab, most opacity a class can hold
float wake(vec2 q,float r,float foot){                    // clumps 60 m apart that the ring's own gravity pulls together, trailing
  float a=0.;for(int k=0;k<2;k++){vec2 l=k==0?vec2(60.,340.):vec2(23.,95.);float f=smoothstep(.75*l.x,.2*l.x,foot);if(f<=0.)break;vec2 s=vec2(q.x*uPitch.x+q.y*uPitch.y,-q.x*uPitch.y+q.y*uPitch.x)/l;a+=f*noisedAt(uWakeB[k],uWakeF[k]+vec3(s,0.),uint(90+k)).x*(k==0?1.5:.8);}return a;}
float lump(vec3 q,float a,uint id,float px){float n=noised(q/a*.9+float(id&63u),3u).x*.34;if(px<.35*a)n+=noised(q/a*2.6+float(id&31u),4u).x*.13;if(px<.1*a)n+=noised(q/a*8.,5u).x*.035;if(px<.03*a)n+=noised(q/a*27.,6u).x*.009;return length(q)-a*(.76+n);}
float held=1.;                                             // measured transparency of the ring here
float veil(float W,float foot){return clamp(pow(clamp(held,.0012,.9999),exp(1.7*W-.5*uWakes*smoothstep(45.,12.,foot))),.0008,.9999);}
float share(int k,float W){float rest=-log(veil(W,0.)),part=0.;for(int j=0;j<=k;j++){part=min(rest/float(5-j),KIND[j].w);rest-=part;}vec4 K=KIND[k];return min(part*K.x*K.x*K.x/(1.62*K.y*K.y*2.*K.z),.75);}   // how many cells of a class are full
uint self=0u;                                             // a body does not shade itself as a ball
bool strike(int k,vec3 o,vec3 d,float t0,float t1,float p,float pix,int steps,bool rough,out float tHit,out vec3 N,out uint id,out float gone){   // walks the cells of one class of bodies
  float c=KIND[k].x,a=KIND[k].y,H=KIND[k].z;vec3 e=uCellF[k]*c+d*t0+o;vec3 s=sign(d+1e-20),di=c/max(abs(d),1e-6);vec3 f=e/c;ivec3 i=ivec3(floor(f));f-=vec3(i);vec3 tn=mix(f,1.-f,step(0.,d))*di;float t=0.,L=t1-t0;gone=0.;                                             // gone: metres of the way whose bodies were left out
  for(int j=0;j<steps;j++){
    vec3 ce=(vec3(i)+.5)*c;uint h=hash(i+uCellB[k],uint(200+k));if(r01(h)<p){uint h2=h*0x9E3779B1u;h2^=h2>>15;float A=a*mix(.45,1.,r01(h2));vec3 j3=vec3(float(h2&255u),float(h2>>8&255u),float(h2>>16&255u))/127.5-1.;vec3 q=e-ce-j3*max(c*.5-A*1.24,0.);
      float b=dot(q,d),g=b*b-dot(q,q)+A*A*1.5;vec3 to=ce-uCellF[k]*c;float w=1.;if(g>0.&&!rough){float D=length(to);w=1.-smoothstep(.2,1.,D*(1.-min(max(abs(uSlab.x)-H,0.)/max(abs(to.y),1e-3),1.))/(c*.66*float(steps)));w*=w*smoothstep(.6,1.8,a/(uPix*D));}
      if(g>0.&&!(rough&&h2==self)&&r01(h)<w*p&&r01(h)<w*share(k,wake(vec2(dot(to.xz,uRadial),dot(to.xz,vec2(-uRadial.y,uRadial.x))),uSlab.y,.1)*uWakes)){float s0=max(-b-sqrt(g),0.),s1=-b+sqrt(g);if(s1>0.){float px=pix*(t0+s0);bool on=false;
        if(rough||px>.22*A){on=g>A*A*.62;s0=max(-b-sqrt(max(b*b-dot(q,q)+A*A*.8,0.)),0.);}else for(int m=0;m<18;m++){float v=lump(q+d*s0,A,h2,max(px,.12*A));if(v<max(px*.4,A*.004)){on=true;break;}s0+=v*.62;if(s0>s1)break;}
        if(on&&s0<L){if(rough){tHit=t0+s0;id=h2;return true;}vec3 x=q+d*s0;float z=max(px,A*.012);vec2 y=vec2(z,0);float v=lump(x,A,h2,px);N=normalize(vec3(lump(x+y.xyy,A,h2,px),lump(x+y.yxy,A,h2,px),lump(x+y.yyx,A,h2,px))-v);tHit=t0+s0;id=h2;return true;}}}}
    float m=min(tn.x,min(tn.y,tn.z)),was=t;t=m;gone+=(min(t,L)-was)*smoothstep(0.,.9,was/(c*.6*float(steps)));if(t>L)return false;if(m==tn.x){tn.x+=di.x;i.x+=int(s.x);}else if(m==tn.y){tn.y+=di.y;i.y+=int(s.y);}else{tn.z+=di.z;i.z+=int(s.z);}
  }gone+=max(L-t,0.);return false;}
// The ring where the ray crosses it, at true thickness: bodies as far as they can be told apart, their average beyond.
vec4 slab(vec3 d,float tr,float dark,float same,float ph,vec4 g,vec4 tone){
  float y=uSlab.x,H=8.,inv=1./(abs(d.y)<1e-5?(d.y<0.?-1e-5:1e-5):d.y),ta=(-H-y)*inv,tb=(H-y)*inv,t0=max(min(ta,tb),0.),t1=min(max(ta,tb),4e4);if(t1<=0.||t0>=t1)return vec4(0,0,0,1);
  float tm=clamp(tr>0.?tr:t0,t0,t1),foot=uPix*tm/max(sqrt(abs(d.y)),.1);vec2 tang=vec2(-uRadial.y,uRadial.x);
  vec2 q=vec2(dot(d.xz,uRadial),dot(d.xz,tang))*tm;float W=wake(q,uSlab.y,foot)*uWakes;held=g.a;float T=veil(W,foot),tau=-log(T),rest=tau,fog=0.,late=0.;
  float best=t1,seen=0.;bool hit=false;vec3 N=vec3(0);uint id=0u;float size=1.;
  for(int k=0;k<5;k++){vec4 K=KIND[k];float part=min(rest/float(5-k),K.w);rest-=part;float f=smoothstep(.6,1.8,K.y/(uPix*max(t0,1e-3)));if(f<=0.||part<1e-4){fog+=part;continue;}
    float th,gone;vec3 n;uint i2;vec2 z=vec2(-K.z-y,K.z-y)*inv;float a0=max(min(z.x,z.y),0.),a1=min(max(z.x,z.y),best);
    if(a1>a0&&strike(k,vec3(0),d,a0,a1,share(k,uWakes*1.1),uPix,k<2?32:36,false,th,n,i2,gone)){if(th<best){best=th;seen=th/K.x*(abs(d.x)+abs(d.y)+abs(d.z))/(k<2?32.:36.);hit=true;N=n;id=i2;size=K.y;}}fog+=part*(1.-f);late+=part*gone/(2.*K.z);}
  fog+=rest;float through=exp(-fog*max(best-t0,0.)/(2.*H)-late);
  float av=mix(.42*pow(T,.6),.72+.2*ph*ph,same);vec3 light=g.rgb*av*(dark*.985+.015),c=light*(1.-through)*mix(.62,1.,smoothstep(2.,11.,abs(y)));
  if(hit){vec3 p=d*best;float yy=y+p.y,up=uSun.y>0.?1.:-1.,deep=clamp((6.-yy*up)/12.,0.,1.),cover=exp(-tau*deep/max(abs(uSun.y),.12)*.55);float nl=max(dot(N,uSun),0.);
    if(nl>0.&&cover>.03&&size>.3&&uPix*best<size*.4){self=id;for(int k=0;k<3;k++){vec4 K=KIND[k];float part=min(tau*.2,K.w),pr=share(k,uWakes*1.1),th,go;vec3 n;uint i2;if(strike(k,p+N*size*.05,uSun,size*.02,min(30.,(K.z-yy*up)/max(abs(uSun.y),.1)),pr,.05,6,true,th,n,i2,go)){cover*=.12;break;}}}
    float grain=.72+.42*r01(id*7919u);vec3 ice=mix(g.rgb*.92,vec3(dot(g.rgb,vec3(.33)))*1.05,r01(id*31u)*.45)*grain;float back=max(dot(-d,uSun),0.);
    vec3 s=ice*(nl*cover*1.25*(1.+.35*pow(back,8.))+.13+.18*(.5+.5*N.y*up)*exp(-tau*deep*.35));                                     // light passed on by the neighbours fills the shadows
    s=mix(s,light,smoothstep(.4,.95,seen)*step(2.,size));vec3 toBody=normalize(-(uEye+p/uM));s+=ice*tone.rgb*tone.a*max(dot(N,toBody)*.6+.4,0.);c+=through*s*(dark*.985+.015);return vec4(c,0.);}
  return vec4(c,through);}
`;
const VIEW = GIANT.slice(0, HEAD.length) + FUNCS + NOISED + RINGS + `
uniform float uVolume,uExpose,uFade,uDim,uHot;uniform vec3 uWhite;uniform vec2 uRes;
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
  if(uVolume>0.){vec2 uv=gl_FragCoord.xy/uRes;float t;vec4 v=cloudAt(uCloudColor,uCloudFar,uv,1e30,t);if(uHot>0.){vec2 e=1./vec2(textureSize(uCloudColor,0));vec4 m=vec4(0);for(int k=0;k<16;k++){float a=float(k)*2.39996;m+=texture(uCloudColor,uv+vec2(cos(a),sin(a))*sqrt(float(k)+.5)*1.5*e);}v=mix(v,m/16.,uHot);}v.a=max(v.a-.012,0.)*1.0122;if(tb<=0.)c-=min(c,back)*(1.-exp(-14.*dot(v.rgb,vec3(.33))));vec3 deep=c*v.a*uExpose+v.rgb*uWhite*uExpose;deep=mix(deep,vec3(dot(deep,vec3(.25,.6,.15)))*vec3(.92,1.,1.08),uDim);c=mix(c,deep,uVolume);}
#endif
  O=vec4(show(c),1.);
}`;

/* The volumes: haze, ices and gas of dive.json, shaped by the map near the eye. p is metres from the eye, along the planet's axes. */
const PERIOD = [260e3, 74e3, 21e3, 6100, 1750, 500], TILT = [[[.8, .6, 0], [-.6, .8, 0], [0, 0, 1]], [[1, 0, 0], [0, .8, .6], [0, -.6, .8]], [[.6, 0, .8], [0, 1, 0], [-.8, 0, .6]]], HALF = [16384e3, 4096e3, 1024e3, 256e3, 64e3];
const HOOKS = `
uniform highp sampler2D uAirT;uniform highp sampler2DArray uPatch;uniform sampler2D uBand;uniform vec3 uUp,uEast,uNorth,uStar,uHub;uniform vec2 uBow,uPo[5],uLid;uniform float uAlt,uDepth,uClock;uniform vec3 uPe[5],uPn[5],uNo[6];uniform vec4 uL[5],uLt[5],uBolt,uBand4;uniform int uNL;
const mat3 TA=mat3(.8,.6,0,-.6,.8,0,0,0,1),TB=mat3(1,0,0,0,.8,.6,0,-.6,.8),TC=mat3(.6,0,.8,0,1,0,-.8,0,.6);
float high(vec3 p){float x=dot(p,uEast),y=dot(p,uNorth);return uAlt+dot(p,uUp)+.5*(uBow.x*x*x+uBow.y*y*y);}
vec4 airAt(float h,float row){return textureLod(uAirT,vec2(clamp((uLid.x-h)/(uLid.x-uLid.y),0.,1.)*(1023./1024.)+.5/1024.,(row+.5)/3.),0.);}
vec4 patchAt(vec3 p){vec4 c=vec4(0);float w=1.;for(int i=4;i>=0;i--){float s=i==4?64e3:i==3?256e3:i==2?1024e3:i==1?4096e3:16384e3;vec2 u=uPo[i]+vec2(dot(p,uPe[i]),dot(p,uPn[i]))/s;float m=max(abs(u.x),abs(u.y));float k=i==0?1.:1.-smoothstep(.72,.95,m);if(k>0.){c+=w*k*textureLod(uPatch,vec3(clamp(u,-.995,.995)*.5+.5,float(i)),0.);w*=1.-k;if(w<.01)break;}}return c;}
float clear(float gas){return gas/(1.+gas*1.1e5);}                      // hydrogen is drawn clearer than it is: at 10 bar one would see 40 km and nothing of the clouds
float rain(vec3 p,float h){                                             // curtains under the water clouds
  vec4 L=uL[uNL-1];float u=(L.x-h)/6.5e4;if(u<=-.06||u>=1.)return 0.;vec3 q=p-uUp*dot(p,uUp)*.93;float a=textureLod(uNoise,TA*q/9.1e4+uNo[1],0.).r,b=textureLod(uNoise,TC*q/1.9e4+uNo[2],0.).a;
  return smoothstep(.56,.80,a+(b-.5)*.5)*smoothstep(-.06,.05,u)*pow(1.-max(u,0.),1.4)*7e-5;}
float sheets(vec3 p,float h,float mid){return .10+1.9*smoothstep(.44,.70,textureLod(uNoise,vec3(dot(p,uEast)/9e5,dot(p,uNorth)/6e5,h/9e4)+uNo[0].yzx,0.).a+(mid-.5)*.22);}   // haze lies in sheets
float lay(int i,float h,vec4 P,float big,float mid,float fine){      // how much of the layer's matter is here
  vec4 L=uL[i];float u=(h-L.x)/(L.y-L.x);if(u<=0.||u>=1.)return 0.;float H=clamp(.5+.42*P.a*((i&1)==1?1.:-1.),0.,1.),kind=uLt[i].w;
  float c=L.w+(H-.5)*.75+(big-.5)*1.15;float top=mix(.22,1.,smoothstep(.30,.95,c+(mid-.5)*.8));if(kind>1.5)top=mix(top*.7,1.,smoothstep(.62,.80,big+(mid-.5)*.35));
  float prof=smoothstep(0.,.10,u)*smoothstep(top,top*.62,u);if(kind>2.5)prof=smoothstep(0.,.4,u)*smoothstep(1.,.5,u);
  float d=clamp((c+(mid-.5)*1.1-.36)*2.1,0.,1.)*prof;if(kind>2.5)d=smoothstep(.12,.75,P.a*1.1+(mid-.5)*.7+(L.w-.34))*prof;return clamp(d-fine*(1.-.55*d),0.,1.)*1.7;}
vec4 cloudMatter(vec3 p,float foot){
  float h=high(p);if(h>uLid.x)return vec4(0);vec4 P=patchAt(p);float big=texture(uNoise,TA*p/${PERIOD[0].toFixed(1)}+uNo[0]).r,mid=textureLod(uNoise,TB*p/${PERIOD[1].toFixed(1)}+uNo[1],0.).r;
  float rise=clamp(P.a,-1.,1.)*1.5e4+(big-.5)*1.3e4+(mid-.5)*4e3;float haze=airAt(h-rise*smoothstep(uL[0].x-2e4,uL[0].y,h),2.).a,gas=clear(airAt(h,1.).a),wet=rain(p,h);
  bool any=false;for(int i=0;i<uNL;i++)if(uLt[i].w>.5&&h>uL[i].x&&h<uL[i].y)any=true;
  float fine=0.;if(any||haze>1e-6||wet>0.){float a=textureLod(uNoise,TC*p/${PERIOD[2].toFixed(1)}+uNo[2],0.).g;fine=(1.-a)*.34;if(foot<900.)fine+=(1.-textureLod(uNoise,TA*p/${PERIOD[3].toFixed(1)}+uNo[3],0.).g)*.20*smoothstep(900.,300.,foot);if(foot<260.)fine+=(1.-textureLod(uNoise,TB*p/${PERIOD[4].toFixed(1)}+uNo[4],0.).b)*.12*smoothstep(260.,80.,foot);if(foot<75.)fine+=(1.-textureLod(uNoise,TC*p/${PERIOD[5].toFixed(1)}+uNo[5],0.).b)*.07*smoothstep(75.,25.,foot);}
  haze*=(1.1-fine*.7+(mid-.5)*.3)*sheets(p,h,mid);haze=mix(haze,haze/(1.+haze*5e4),uVeil);haze=max(haze,0.);float s=haze+gas;vec3 c=P.rgb*haze+mix(P.rgb,vec3(.56,.72,1.),.75)*gas*.9;
  if(any)for(int i=0;i<uNL;i++)if(uLt[i].w>.5){float d=lay(i,h,P,big,mid,fine)*uL[i].z;if(d>0.){vec3 own=uLt[i].rgb*mix(vec3(.9),P.rgb/max(dot(P.rgb,vec3(.333)),.05)*.62,i<=1?.75:.25);c+=own*d;s+=d;}}
  if(wet>0.){wet*=1.2-fine;c+=vec3(.62,.70,.80)*wet;s+=wet;}
  return vec4(c/max(s,1e-12),s);}
float coarse(vec3 p){float h=high(p);if(h>uLid.x)return 0.;float s=airAt(h,2.).a;for(int i=0;i<uNL;i++)if(uLt[i].w>.5&&h>uL[i].x&&h<uL[i].y){vec4 P=patchAt(p);s+=uL[i].z*lay(i,h,P,texture(uNoise,TA*p/${PERIOD[0].toFixed(1)}+uNo[0]).r,textureLod(uNoise,TB*p/${PERIOD[1].toFixed(1)}+uNo[1],0.).r,.17);}return s;}
float cloudEnd(vec2 uv,vec3 d){return 1e30;}
vec2 meet(vec3 d,float z){float x=dot(d,uEast),y=dot(d,uNorth),a=.5*(uBow.x*x*x+uBow.y*y*y)+1e-16,b=dot(d,uUp),c=uAlt-z,q=b*b-4.*a*c;if(q<0.)return vec2(1e30,-1e30);q=sqrt(q);float m=-.5*(b+(b<0.?-q:q));float r0=m/a,r1=c/(abs(m)<1e-20?1e-20:m);return vec2(min(r0,r1),max(r0,r1));}
bool cloudSpan(vec3 d,float end,out vec2 span){float lid=uL[0].y+2.6e4;vec2 a=meet(d,lid);if(a.y<=0.||a.x>1e29)return false;span=vec2(max(a.x,0.),min(a.y,end));float under=uAlt>uL[1].x?uL[uNL-1].x-5e4:min(uAlt,uL[uNL-1].x)-9e5;vec2 b=meet(d,max(under,uLid.y-2e5));if(b.x>0.&&b.x<1e29)span.y=min(span.y,b.x);span.y=min(span.y,span.x+(uAlt<lid?1.5e6:5e6));return span.y>span.x;}
float cloudStep(vec3 p,float t,float foot,float last){float h=high(p),v=1e30,g=1e30;bool in_=false,plain=true;for(int i=0;i<uNL;i++){vec4 L=uL[i];if(h<=L.y+1.5e4*step(float(i),.5)&&h>=L.x){in_=true;if(uLt[i].w>.5)plain=false;v=min(v,(L.y-L.x)*(i==0?.10:.075));}else g=min(g,h>L.y?h-L.y:L.x-h);}if(!in_&&h<uL[uNL-1].x&&h>uL[uNL-1].x-6.5e4)g=min(g,2500.);
  float slope=max(length(p)>1.?abs(dot(normalize(p),uUp)):1.,.07),far=t*.022+220.;float r=fract(52.9829189*fract(dot(gl_FragCoord.xy+vec2(t*.013,t*.0071),vec2(.06711056,.00583715)))+uJit);   // uneven steps: even ones draw contour lines on the clouds
  if(in_)return max(min(v/slope,far*(plain?mix(1.,2.6,smoothstep(uL[0].y,uL[0].y-3e4,h)):last>0.?1.:1.7))*(.65+.7*r),foot*2.);float s=clamp(g/slope+300.+far*r,600.,max(far*2.,1.2e4)*(.7+.6*r));return last>1e-7?min(s,max(.7/last*(.65+.7*r),foot)):s;}
float ringShade(vec3 p){if(uBand4.y<=0.||abs(uStar.y)<.002)return 1.;vec3 w=uHub+p*uBand4.z;float s=-w.y/uStar.y;if(s<=0.)return 1.;float r=length(w.xz+uStar.xz*s),u=(r-uBand4.x)/(uBand4.y-uBand4.x);if(u<0.||u>1.)return 1.;float a=1.-(1.-textureLod(uBand,vec2(u,.5),5.).a)*uBand4.w;return mix(1.,pow(a,1./max(abs(uStar.y),.08)),.96);}
vec3 cloudLight(vec3 p,vec3 d,vec4 m,float foot){
  vec3 n=normalize(uUp+uEast*dot(p,uEast)*uBow.x+uNorth*dot(p,uNorth)*uBow.y);float mu=dot(n,uStar),h=high(p),up=max(mu,.16),reach=0.,od=0.,ds=max(700.,foot*3.);vec3 to=normalize(mix(uStar,n,smoothstep(3.,12.,airAt(h,0.).a)));up=mix(up,1.,smoothstep(3.,12.,airAt(h,0.).a));
  for(int k=0;k<4;k++){float s=ds*(.5+1.2*float(k)*float(k)*.55+float(k)*.6),w=ds*(k==0?1.:k==1?1.7:k==2?2.9:4.4);reach=s;od+=coarse(p+to*s)*w;}
  vec4 a=airAt(h,0.),b=airAt(h,1.);float over=airAt(h+reach*up,0.).a,beam=min(exp(-over*.17/up),a.g*2.5),c=dot(d,uStar),day=smoothstep(-.10,.16,mu);
  vec3 star=vec3(1.)*day*ringShade(p)*pow(max(mu,.02),.35);float open=exp(-od*mix(.16,.24,uDeep));
  vec3 L=star*(beam*min(cloudMany(od,c),4.)*uShare.x+a.rgb*mix(mix(.34,.07,uDeep),mix(1.15,1.75,uDeep),open)*uShare.y+b.rgb*uShare.z);
  if(uBolt.w>0.){float r=length(p-uBolt.xyz);L+=vec3(.62,.72,1.)*uBolt.w*exp(-r/1.6e4)*(uBoltR/(r*r+uBoltR)+.02);}
  return L;}
vec3 cloudGlow(vec3 p,vec4 m){float h=high(p);vec3 g=airAt(h,2.).rgb;if(g.r<1e-7)return g;float a=textureLod(uNoise,TB*p/${PERIOD[1].toFixed(1)}+uNo[1],0.).a,b=textureLod(uNoise,TC*p/${PERIOD[2].toFixed(1)}+uNo[2],0.).a;return airAt(h-((a-.5)*9e4+(b-.5)*3.5e4),2.).rgb;}   // hot gas rises, cold gas sinks
`.replace("uniform int uNL;", "uniform int uNL;uniform vec3 uShare;uniform float uDeep,uVeil,uBoltR;");
// The planet's own map and eddies around the eye, five sheets, each four times finer: colour, and in alpha the height of the eddies.
const SHEET = GIANT.slice(0, HEAD.length) + FUNCS + `uniform vec3 uA,uAu,uAe,uAn;uniform float uHalf;
void main(){vec3 o=uA+(uAe*vP.x+uAn*vP.y)*uHalf,e=vec3(o.x,o.y/uFlat,o.z),g=vec3(uAu.x,uAu.y/uFlat,uAu.z);float a=dot(g,g),b=dot(e,g),c=dot(e,e)-1.,q=max(b*b-a*c,0.);vec3 p=o+uAu*((-b+sqrt(q))/a),n=normalize(vec3(p.x,p.y/(uFlat*uFlat),p.z)),s;vec4 k=clouds(p,n,uHalf/256.,s);O=vec4(k.rgb*(1.+uDetail.y*k.w)*uGain,k.w);}`;


/* ----- the view ----- */
const RING_NAMES = [[91980, "Кольцо C", "Редкие глыбы, сквозь кольцо видно планету"], [117570, "Кольцо B", "Самое плотное кольцо"], [122170, "Щель Кассини", "Почти пустой промежуток"], [136780, "Кольцо A", "Глыбы собираются в гряды через каждые 60 м"], [1e9, "Кольцо F", "Тонкая внешняя нить"]];
const OVER = 1.6e6, BEND = 25000, RINGS_OUT = .9;                                    // metres: below this height the clouds are volumes; where wheel steps turn from shares to metres
class Dive extends Far {
  async show(body, base) {
    this.leaveAll(); const all = this.book = this.book || await fetch(base + "dive.json").then(r => { if (!r.ok) throw new Error("dive.json: " + r.status); return r.json(); }); this.data = body.view.type === "giant" ? all[body.id] : null; this.bodies = (all.ringBodies || {})[body.id]; this.air = this.data ? new Air(this.data, (1.496e8 / body.facts.distanceKm) ** 2) : null; this.sunWidth = 695700 / body.facts.distanceKm;
    this.reset = true; if (this.air && !window.GenesisClouds) await tools.script(base + "../atlas/clouds.js").catch(e => console.warn("volumes are off:", e.message)); await super.show(body, base); if (this.body !== body) return this; if (this.air) this.prepare(); this.drawPanel(true); return this;
  }
  leaveAll() { this.mode = "far"; this.flight = null; this.easing = null; this.lookP = 0; }
  home() { this.leaveAll(); this.reset = true; super.home(); }
  prepare() { /* compiled while the planet is still far, so that the way down does not stop for it */ if (this.view) return; if (window.GenesisClouds) this.prepareVolume(); this.view = this.view || this.build("view", VIEW); }
  build(name, fs) { // compiles without stopping the page where the browser can
    const gl = this.gl, p = gl.createProgram(), par = gl.getExtension("KHR_parallel_shader_compile"), s = []; for (const [t, x] of [[gl.VERTEX_SHADER, tools.VS], [gl.FRAGMENT_SHADER, fs]]) { const h = gl.createShader(t); gl.shaderSource(h, x); gl.compileShader(h); gl.attachShader(p, h); s.push(h); } gl.linkProgram(p);
    return { p, u: null, name, get ready() { if (this.u) return true; if (par && !gl.getProgramParameter(p, par.COMPLETION_STATUS_KHR)) return false; if (!gl.getProgramParameter(p, gl.LINK_STATUS)) { if (gl.isContextLost()) return false; throw new Error(name + ": " + s.map(h => gl.getShaderInfoLog(h)).join("\n") + gl.getProgramInfoLog(p)); }
      this.u = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name.replace(/\[0\]$/, ""); this.u[n] = gl.getUniformLocation(p, n); } return true; } };
  }
  // A pose is an eye in radii from the centre and three axes; every mode makes its own, and a change of mode glides from one to the other.
  frameAt(dir) { const q = 1 / this.flat / this.flat, n = unit([dir[0], dir[1] * q, dir[2]]), e = Math.abs(n[1]) > .99999 ? [0, 0, 1] : unit(cross([0, 1, 0], n)); return { up: n, east: e, north: cross(n, e) }; }
  loop(now) { // two frames may wait for the GPU, not more: a longer queue answers the hand late and looks like a hang
    const gl = this.gl, run = this.running = this.running || []; while (run.length && gl.getSyncParameter(run[0], gl.SYNC_STATUS) === gl.SIGNALED) gl.deleteSync(run.shift());
    if (run.length > 1 && this.visible && !this.dead && !document.hidden && !gl.isContextLost()) { gl.flush(); this.raf = requestAnimationFrame(t => this.loop(t)); return; } super.loop(now); run.push(gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0));
  }
  setup() {
    this.cap = (this.mode === "rings" && this.ringCam.dist < 4e3 ? 1.2e6 : this.mode === "dive" ? 3e6 : 4.2e6) * (this.mobile ? .3 : 1);   // pixels: single bodies cost the most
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
  pitch() { const s = this.dv, a = s.alt; return clamp(mix(0, 1.36, smooth(Math.log(1.3e6), Math.log(9e4), Math.log(Math.max(a, 1)))) + s.look * smooth(1.5e6, 7e5, a) + .42 * this.under(a), .02, 2.7); }   // the nearer the clouds, the higher the eyes, unless the hand turns them
  under(a) { const l = this.air.layers, w = l[l.length - 1]; return smooth(w.z0 + 2e4, w.z0 - 2e4, a) * smooth(w.z0 - 4e5, w.z0 - 2e5, a); }   // below the last clouds the eyes go up to their base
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
      { secs: 17, begin: () => { this.from = { ...this.ringCam }; }, run: u => { const c = this.ringCam, q = smooth(0, 1, u); c.dist = this.from.dist * Math.pow(95 / this.from.dist, Math.pow(q, .85)); c.tilt = mix(.9, 1.38, smooth(.45, 1, u)); c.head = .5 - q * .9; } },
      { secs: 6, begin: () => {}, run: (u, dt) => { this.ringCam.lon += dt * 9e-6 * Math.sin(Math.PI * clamp(u, 0, 1)) / RAD * .03; this.ringCam.tilt = 1.38 + .05 * smooth(0, 1, u); } },
      { secs: 6, begin: () => { this.from = { ...this.ringCam }; }, run: u => { const c = this.ringCam; c.dist = this.from.dist * Math.pow(.5 * this.R / this.from.dist, smooth(0, 1, u)); c.tilt = mix(this.from.tilt, 1.0, smooth(.2, 1, u)); } });
    const lat = this.data.diveLat ?? 18, lon = sunLon + 38;
    steps.push({ secs: 5, begin: () => { this.ease(4.9, true); this.mode = "far"; this.orbit = false; this.spinning = false; const c = this.cam; c.dir = dirOf(lat, lon); c.dist = .5; c.tilt = 0; c.head = 0; }, run: () => {} },
      { secs: 9, begin: () => {}, run: u => { this.cam.dist = .5 * Math.pow(OVER * .98 / this.R / .5, u * u * (3 - 2 * u) * .5 + u * .5); if (u >= 1) { super.setup(); this.toDive(2.5); } } },
      { secs: 78, begin: () => { if (this.mode !== "dive") this.toDive(2.5); this.from = this.course(); }, run: u => { const c = this.from, x = u * (c.length - 1), k = Math.min(Math.floor(x), c.length - 2), s = mix(c[k], c[k + 1], x - k); this.dv.alt = BEND * Math.sinh(s); this.dv.head += this.step * .012; } });
    this.flight = { steps, i: -1, t: 0 }; this.next(); this.wake(); return this;
  }
  worth(z) { // how long to look at a height: tops of clouds and the rain under the last ones; not the inside of a cloud, nor the dark
    const l = this.air.layers, w = l[l.length - 1]; if (z < w.z0) return z > w.z0 - 8e4 ? 1.7 : this.air.at(z).K > 850 ? .55 : .3; if (z > l[0].z1 && l[0].kind === "haze") return .8;
    for (const q of l) { if (q.kind === "haze") continue; const u = (z - q.z0) / (q.z1 - q.z0); if (u > .45 && z < q.z1 + 2.5e4) return 1.8; if (u > 0 && u < .45) return .5; } return .7;
  }
  course() { // the way down, evenly in time: slow past the clouds, quick through what has nothing to show
    const a = Math.asinh(this.dv.alt / BEND), b = Math.asinh(this.air.end / BEND), n = 240, raw = [], sum = [0], out = []; for (let i = 0; i < n; i++) { const z = BEND * Math.sinh(mix(a, b, (i + .5) / n)); raw.push(this.worth(z)); }
    for (let i = 0; i < n; i++) { let w = 0, m = 0; for (let k = Math.max(0, i - 9); k <= Math.min(n - 1, i + 9); k++) { w += raw[k]; m++; } sum.push(sum[i] + w / m * Math.min(1, (i + 2) / 14, (n + 1 - i) / 14) ** -.6); }
    for (let i = 0, k = 0; i <= n; i++) { const t = sum[n] * i / n; while (k < n - 1 && sum[k + 1] < t) k++; out.push(mix(a, b, (k + (t - sum[k]) / (sum[k + 1] - sum[k])) / n)); } return out;
  }
  next() { const f = this.flight; f.i++; f.t = 0; if (f.i >= f.steps.length) { this.flight = null; return; } f.steps[f.i].begin(); }
  stopFlight() { if (this.flight && !this.flying) { this.flight = null; if (this.easing) this.easing = null; } }
  advance(dt) { this.step = dt; this.frameNo = (this.frameNo || 0) + 1; if (this.air && this.pass) this.baked(); const e = this.easing; if (e) { e.t += dt / e.secs; if (e.t >= 1) this.easing = null; } const f = this.flight; if (f) { this.flying = true; f.t += dt; const s = f.steps[f.i], u = clamp(f.t / s.secs, 0, 1); s.run(u, dt); if (u >= 1 && this.flight) this.next(); this.flying = false; } this.busy = !!this.flight || !!this.easing || (this.mode === "dive" && (!this.calm.matches || this.settling())); }
  settling() { const k = [...this.eye || [], ...(this.axes ? [...this.axes.z, this.axes.asp] : [])].join(); if (k !== this.pose) { this.pose = k; this.rest = 24; } return this.rest-- > 0; }   // a still picture gathers a few more frames
  dispose() { if (this.panel) this.panel.remove(); super.dispose(); }

  /* ----- drawing ----- */
  draw() {
    const near = this.air && (this.mode !== "far" || this.easing); if (!near || !this.view || !this.view.ready) { if (this.panel) this.panel.style.opacity = 0; return super.draw(); }
    const gl = this.gl, v = this.v, a = this.axes, R = this.R, e = this.eye, volume = this.volume ? this.volume() : 0; const q = this.view, u = q.u, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x), t = (n, i, x) => { if (!u[n]) return; gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, x); gl.uniform1i(u[n], i); };
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, this.w, this.h); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.useProgram(q.p); gl.bindVertexArray(this.vao);
    f("uEye", ...e); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...this.sun); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uFlat", this.flat); f("uC", e[0] * e[0] + e[1] * e[1] / this.flat / this.flat + e[2] * e[2] - 1); f("uPix", 2 * a.th / this.h); f("uTime", this.time); f("uBack", this.o.back === undefined ? -1 : this.o.back);
    t("uMap", 0, this.map); t("uRing", 1, this.ring || this.black); f("uGain", v.gain || 1); f("uDetail", ...(v.detail || [.006, .1, 2])); f("uHaze", ...(v.haze || [.5, .5, .5])); f("uAir", v.air || .0006); const r = v.rings; if (r) f("uRings", r[0], r[1], (r[1] - r[0]) / 8192, 0); else f("uRings", 0, 0, 1, 0); f("uRingGain", v.ringGain || 1);
    f("uVolume", this.force ?? volume); f("uExpose", this.exposure || 1); f("uFade", this.sunWidth); f("uDim", this.dim || 0); f("uHot", this.hot || 0); f("uWhite", ...(this.white || [1, 1, 1])); f("uRes", this.w, this.h); f("uM", R); this.ringUniforms(q, f); if (this.volumeUniforms) this.volumeUniforms(q, f, t);
    gl.drawArrays(gl.TRIANGLES, 0, 3); this.drawPanel();
  }
  ringUniforms(q, f) {
    const gl = this.gl, u = q.u, e = this.eye, R = this.R, r = Math.hypot(e[0], e[2]), on = this.bodies && Math.abs(e[1]) * R < 3e7 ? 1 : 0; f("uSlab", clamp(e[1] * R, -1e9, 1e9), r * R, on, 0); if (!on || !u.uCellB) return;
    const h = [e[0] / r, e[2] / r]; f("uRadial", ...h); const w = this.bodies, p = w.wakePitchDeg * RAD; f("uPitch", Math.cos(p), Math.sin(p)); let k = 0; for (const [a, b, s] of w.wakes) k = Math.max(k, s * smooth(a - .004, a + .004, r) * (1 - smooth(b - .004, b + .004, r))); f("uWakes", k);
    const B = new Int32Array(15), F = new Float32Array(15); [16, 6.4, 2.4, .9, .32].forEach((c, i) => { const y = [8, 6.4, 6, 5.85, 5.76][i]; [e[0] * R, e[1] * R + y, e[2] * R].forEach((x, j) => { const n = Math.floor(x / c); B[i * 3 + j] = n; F[i * 3 + j] = x / c - n; }); }); gl.uniform3iv(u.uCellB, B); gl.uniform3fv(u.uCellF, F);
    const ang = Math.atan2(e[2], e[0]), x = r * R, y = ang * 1.2e8, B2 = new Int32Array(6), F2 = new Float32Array(6); [[60, 340], [23, 95]].forEach((l, i) => { const s = [(x * Math.cos(p) + y * Math.sin(p)) / l[0], (-x * Math.sin(p) + y * Math.cos(p)) / l[1]]; s.forEach((v, j) => { const n = Math.floor(v); B2[i * 3 + j] = n; F2[i * 3 + j] = v - n; }); }); gl.uniform3iv(u.uWakeB, B2); gl.uniform3fv(u.uWakeF, F2);
  }

  /* ----- the volumes ----- */
  get eyeAlt() { return (len(this.eye) - this.ground(unit(this.eye))) * this.R; }
  prepareVolume() {
    if (this.sheet) return; const gl = this.gl; if (!gl.getExtension("EXT_color_buffer_float") && !gl.getExtension("EXT_color_buffer_half_float")) { this.flatOnly = true; return; } gl.getExtension("OES_texture_float_linear");
    this.sheet = this.build("sheet", SHEET); this.pass = new window.GenesisClouds.Pass(gl, { hooks: HOOKS, steps: this.mobile ? 64 : 128 }); this.view = this.build("view", VIEW.replace("#version 300 es", "#version 300 es\n#define VOLUME").replace("/*CLOUDS*/", "uniform sampler2D uCloudColor;uniform highp sampler2D uCloudFar;\n" + window.GenesisClouds.GLSL));
    const t = this.sheets = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, 1, gl.RGBA16F, 512, 512, 5); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D_ARRAY, k, v); this.fbo = gl.createFramebuffer(); this.airTex = gl.createTexture();
  }
  loadAir() { const gl = this.gl, a = this.air, h = new Uint16Array(a.table.length); for (let i = 0; i < h.length; i++) h[i] = half(a.table[i]); gl.bindTexture(gl.TEXTURE_2D, this.airTex); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA16F, a.N, 3, 0, gl.RGBA, gl.HALF_FLOAT, h); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); this.anchors = [null, null, null, null, null]; }
  spread(all) { // redraws the sheets the eye has left, at most two a frame
    const gl = this.gl, q = this.sheet, u = q.u, v = this.v, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x), dir = unit(this.eye), g = this.frameAt(dir), at = mul(dir, this.ground(dir)); let left = all ? 5 : 2;
    for (let i = 0; i < 5 && left; i++) { const a = this.anchors[i], l = HALF[i] / this.R; if (a && len(add(a.at, at, -1)) < l * .16) continue; left--; this.anchors[i] = { at, ...g }; gl.useProgram(q.p); gl.bindVertexArray(this.vao); gl.bindFramebuffer(gl.FRAMEBUFFER, this.fbo); gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, this.sheets, 0, i); gl.viewport(0, 0, 512, 512); gl.disable(gl.BLEND); gl.disable(gl.DEPTH_TEST);
      f("uA", ...at); f("uAu", ...g.up); f("uAe", ...g.east); f("uAn", ...g.north); f("uHalf", l); f("uFlat", this.flat); f("uGain", v.gain || 1); f("uDetail", ...(v.detail || [.006, .1, 2])); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, this.map); gl.uniform1i(u.uMap, 0); gl.drawArrays(gl.TRIANGLES, 0, 3); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
  }
  volume() {
    const z = this.eyeAlt; if (this.flatOnly || !this.pass || !this.sheet.ready || !this.baked() || !(z < OVER)) { this.eyeWas = null; return 0; }
    const gl = this.gl, e = this.eye, a = this.axes, R = this.R, d = unit(e), g = this.frameAt(d), air = this.air, sees = z + 3e4 * this.under(z), r = air.read(0, sees), r2 = air.read(2, z), up = air.read(1, sees), y = c => .2126 * c[0] + .7152 * c[1] + .0722 * c[2], bright = Math.max((y(r) * .75 + y(up) * .35) + y(r2), 1e-12); const hot = y(r2) / bright, x = bright / mix(.85, .42, hot); this.exposure = Math.min(Math.pow(x, x < 1 ? -.84 : -1), 2e4); if (z > air.layers[0].z1) this.exposure = 1;
    const lit = [0, 1, 2].map(c => r[c] * .75 + up[c] * .35 + 1e-14), k = .88 * smooth(air.layers[0].z1, air.layers[1].z0, z) * (1 - hot) * smooth(-6, -4, Math.log10(r[1] + 1e-12)); this.white = lit.map(c => Math.pow(clamp(y(lit) / c, .3, 4), k));   // eyes get used to the colour of the light, though not entirely
    this.hot = smooth(.02, .4, hot);                                                     // glowing gas has no edges: its grain is smoothed away
    this.dim = smooth(Math.log(4), Math.log(400), Math.log(this.exposure)) * (1 - hot) * .7;
    if (this.airOf !== air) { this.loadAir(); this.airOf = air; this.reset = true; } this.spread(this.reset);
    const n = Math.hypot(g.up[1] * this.flat, Math.hypot(g.up[0], g.up[2])), bow = [n, n * n * n / this.flat / this.flat], move = this.eyeWas ? mul(add(e, this.eyeWas, -1), R) : [0, 0, 0], layers = air.layers, slow = this.time * 12;
    const bolt = this.lightning(z, g), set = (p, unit) => { const un = n => p.u[n] === undefined ? null : p.u[n], F = (n2, ...x) => un(n2) && gl["uniform" + x.length + "f"](un(n2), ...x), V = (n2, k, x) => un(n2) && gl["uniform" + k + "fv"](un(n2), new Float32Array(x));
      unit("uAirT", this.airTex); unit("uBand", this.ring || this.black); if (un("uPatch")) { gl.activeTexture(gl.TEXTURE0 + 9); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.sheets); gl.uniform1i(un("uPatch"), 9); } F("uUp", ...g.up); F("uEast", ...g.east); F("uNorth", ...g.north); F("uStar", ...this.sun); F("uHub", ...e); F("uBow", bow[0] / R, bow[1] / R); F("uLid", air.top, air.end); F("uAlt", z); F("uDeep", smooth(layers[1].z0, layers[layers.length - 1].z1, z)); F("uVeil", 1 - smooth(layers[0].z1 - 1e4, layers[0].z1 + 9e4, z)); F("uShare", ...(this.data.share || [.62, .62, .24])); const rr = this.v.rings; F("uBand4", rr ? rr[0] : 0, rr ? rr[1] : 0, 1 / R, this.v.ringGain || 1);
      const an = this.anchors; V("uPo", 2, an.flatMap((q, i) => { const o = add(e, q.at, -1); return [dot(o, q.east) * R / HALF[i], dot(o, q.north) * R / HALF[i]]; })); V("uPe", 3, an.flatMap(q => q.east)); V("uPn", 3, an.flatMap(q => q.north));
      V("uNo", 3, PERIOD.flatMap((l, k) => { const m = TILT[k % 3], w = add(mul(e, R), g.up, -slow * (k > 1 ? 1 : 0)); return [0, 1, 2].map(i => mod((m[0][i] * w[0] + m[1][i] * w[1] + m[2][i] * w[2]) / l, 1)); }));
      V("uL", 4, layers.flatMap(l => [l.z0, l.z1, l.tau / (l.z1 - l.z0) / .55, l.cover || 1])); V("uLt", 4, layers.flatMap(l => [...l.tint, { haze: 0, cumulus: 1, tower: 2, cirrus: 3 }[l.kind]])); if (un("uNL")) gl.uniform1i(un("uNL"), layers.length); F("uBolt", ...bolt); F("uBoltR", mix(9e6, 3e8, 1 - smooth(-5, -3, Math.log10(r[1] + 1e-12)))); };
    if (!this.pass.draw({ x: a.x, y: a.y, z: a.z, lens: [a.th * a.asp, a.th, a.ox, a.oy], move, width: this.w, height: this.h, scale: this.cloudScale || Math.min(.5, Math.sqrt((this.mobile ? .16e6 : .5e6) / (this.w * this.h)) * this.scale), reset: !!this.reset || !this.eyeWas, instant: this.o.manual }, set)) { this.eyeWas = null; return 0; }
    this.eyeWas = e; this.reset = false; return 1 - smooth(7e5, 1.45e6, z);
  }
  lightning(z, g) { // the water clouds flash: every few seconds, somewhere in sight
    const l = this.air.layers.find(q => q.lightning), off = [0, 0, 0, 0]; if (!l || z > l.z1 + 1.2e5 || z < l.z0 - 1.5e5 || this.calm.matches) return off; /* where the Sun does not reach, only they show the clouds */ const s = this.flash, dark = 1 - smooth(-5, -3, Math.log10(this.air.read(0, z)[1] + 1e-12)); if (!s || this.time > s.until) { const a = Math.random() * TAU, r = mix(3e4, 2.2e4, dark) + Math.random() * mix(1.1e5, 5e4, dark); this.flash = { from: this.time + mix(1.5, .35, dark) + Math.random() * mix(5, 1.3, dark), until: 0, xy: [Math.cos(a) * r, Math.sin(a) * r], h: mix(l.z0, l.z1, .15 + Math.random() * .4), eye: this.eye }; this.flash.until = this.flash.from + mix(.55, .9, dark); return off; }
    const t = this.time - s.from; if (t < 0) return off; const k = Math.exp(-t * mix(9, 5, dark)) + .7 * Math.exp(-Math.max(t - .16, 0) * 14) * (t > .16 ? 1 : 0), o = mul(add(s.eye, this.eye, -1), this.R), p = add(add(add(o, g.east, s.xy[0]), g.north, s.xy[1]), g.up, s.h - z + dot(o, g.up) * -1); return [...p, k * mix(54, 7, dark) / Math.max(this.exposure, .5)]; }
  baked() { // the noise is drawn and the programs are compiled a little every frame, long before they are needed
    const gl = this.gl, p = this.pass; if (this.o.manual || p.baked || this.bakedAt === this.frameNo) return !!p.baked || !!this.o.manual; this.bakedAt = this.frameNo; const par = gl.getExtension("KHR_parallel_shader_compile"); if (!p.noise.step(4)) return false; return p.baked = !par || [p.march.p, p.gather.p].every(q => gl.getProgramParameter(q, par.COMPLETION_STATUS_KHR));
  }
  volumeUniforms(q, f, t) { if (!this.pass) return; t("uCloudColor", 4, this.pass.color); t("uCloudFar", 5, this.pass.far); }

  get caption() { const c = this.body ? word(this.body.caption || "") : ""; return this.air ? c + " " + word("Погружение: температура, давление и ветер измерены там, где под числом стоит «измерено», глубже это расчёт. Высоты облаков взяты из статей, их формы нарисованы.") + " " + word("Газ и дымка внутри прозрачнее настоящих, иначе облаков не было бы видно, а дождь и вспышки молний нарисованы.") : c; }

  /* ----- the section of the air on the left: layers, where the eye is, and what it is like there ----- */
  drawPanel(fresh) {
    const el = this.panel || this.makePanel(), on = this.air && (this.mode === "dive" && this.eyeAlt < 6e5 || this.mode === "rings" && this.ringCam.dist < 3e7) && !this.o.bare; if (!this.air) { el.style.opacity = 0; return; }
    if (fresh || this.panelOf !== this.air || this.panelH !== el.clientHeight) { this.panelOf = this.air; this.panelH = el.clientHeight; this.section(); }
    el.style.opacity = on ? 1 : 0; if (!on) return; const rings = this.mode === "rings", q = this.parts; q.strip.style.display = q.names.style.display = q.bead.style.display = rings ? "none" : ""; if (!rings) q.bead.style.transform = `translateY(${(this.stripAt(this.dv.alt) * q.strip.clientHeight).toFixed(1)}px)`;
    const now = performance.now(); if (now - (this.told || 0) < 90) return; this.told = now; const set = (e, t) => { if (e.textContent !== t) e.textContent = t; };
    if (rings) { const km = this.ringCam.r * this.R / 1000, z = RING_NAMES.find(r => km < r[0]) || RING_NAMES[RING_NAMES.length - 1]; set(q.big, word(z[1])); set(q.small, word(z[2])); set(q.basis, word("Прозрачность измерена, глыбы нарисованы по измеренным размерам")); return; }
    const r = this.reading(), bar = r.pressurePa / 1e5; set(q.big, `${num(r.temperatureC)} °C`); set(q.small, `${num(bar, Math.max(0, 1 - Math.floor(Math.log10(bar))))} ${word("бар")}`); set(q.basis, word(r.basis === "measured" ? "измерено" : "расчёт"));
    const l = this.air.layers.find(q2 => q2.name === r.layer); for (const [i, n] of [...q.names.children].entries()) n.style.color = this.air.layers[i] === l ? "#fff" : "#d5dcec";
    set(q.note, l ? word(l.note) : r.temperatureC > 600 ? word("Газ раскалён и светится сам. Ни один аппарат сюда не добирался.") : r.light < 1e-5 ? word("Солнечный свет сюда не доходит.") : "");
  }
  stripAt(z) { const a = Math.asinh(1.6e5 / BEND), b = Math.asinh(this.air.end / BEND); return clamp((a - Math.asinh(z / BEND)) / (a - b), 0, 1); }
  makePanel() {
    const el = this.panel = document.createElement("div"), add2 = (n, css, to = el) => { const e = document.createElement(n); e.style.cssText = css; to.append(e); return e; }; el.className = "dive-panel"; if (!document.getElementById("dive-css")) { const c = document.createElement("style"); c.id = "dive-css"; c.textContent = `.dive-panel{position:absolute;left:max(20px,2.6vw);top:84px;bottom:92px;width:min(330px,42vw);opacity:0;transition:opacity .6s;pointer-events:none;color:#fff;font-size:14px;line-height:1.3;font-weight:500;-webkit-text-stroke:3px #0a0c12a6;paint-order:stroke fill;text-shadow:0 0 14px #000c,0 0 5px #0009}.dive-panel b{display:block;font-size:34px;font-weight:500;line-height:1.05;letter-spacing:-.02em;font-variant-numeric:tabular-nums}.dive-panel i{font-style:normal}.dive-read{position:absolute;left:0;right:0;top:0}.dive-read .p{font-size:20px;font-variant-numeric:tabular-nums}.dive-read .s{color:#fff;font-size:14px}.dive-strip{position:absolute;left:0;top:150px;bottom:20px;width:26px;border-radius:13px;overflow:hidden}.dive-strip canvas{width:100%;height:100%;display:block}.dive-names{position:absolute;left:44px;right:0;top:150px;bottom:20px}.dive-names span{position:absolute;left:0;transform:translateY(-50%);transition:color .3s;color:#d5dcec}.dive-bead{position:absolute;left:-5px;top:150px;width:36px;height:0}.dive-bead::before{content:"";position:absolute;left:0;top:-1.5px;width:36px;height:3px;border-radius:2px;background:#fff;box-shadow:0 0 6px #000}.dive-note{position:absolute;left:0;right:0;top:78px;height:58px;overflow:hidden}@media(max-width:820px){.dive-panel{left:20px;top:104px;bottom:auto;height:auto;width:62vw}.dive-panel b{font-size:26px}.dive-read{position:static}.dive-strip,.dive-names,.dive-bead,.dive-note{display:none!important}}`; document.head.append(c); }
    const read = add2("div", ""); read.className = "dive-read"; const big = add2("b", "", read), small = add2("div", "", read), basis = add2("div", "", read); small.className = "p"; basis.className = "s"; const strip = add2("div", ""); strip.className = "dive-strip"; const canvas = add2("canvas", "", strip), names = add2("div", ""), bead = add2("div", ""), note = add2("div", ""); names.className = "dive-names"; bead.className = "dive-bead"; note.className = "dive-note"; this.parts = { big, small, basis, strip, canvas, names, bead, note }; (this.o.panel || this.canvas.parentElement || document.body).append(el); return el;
  }
  section() { // the same table of light and layers, as a picture
    const { canvas: c, names, strip } = this.parts, h = Math.max(120, strip.clientHeight), g = c.getContext("2d"), air = this.air, a = Math.asinh(1.6e5 / BEND), b = Math.asinh(air.end / BEND); c.width = 52; c.height = h * 2; const im = g.createImageData(52, h * 2), tone = this.v.haze || [.7, .7, .7]; let s = 7; const rnd = () => (s = s * 16807 % 2147483647) / 2147483647, bumps = air.layers.map(() => [rnd() * 6, rnd() * 6]);
    for (let y = 0; y < h * 2; y++) { const z = BEND * Math.sinh(mix(a, b, y / (h * 2 - 1))), l = air.read(0, z), w = air.read(2, z), haze = clamp(w[3] * 1.6e4, 0, 1), dark = Math.pow(clamp((l[0] + l[1] + l[2]) / 3, 0, 1), .42), hot = Math.pow((w[0] + w[1] + w[2]) / 3, .3); for (let x = 0; x < 52; x++) { let q = [.10, .13, .22].map((v, i) => mix(v, .9 * tone[i], z < air.layers[0].z1 ? Math.max(haze, .35) : haze * .5)); air.layers.forEach((k, i) => { if (k.kind === "haze") return; const top = mix(k.z0, k.z1, .62 + .38 * Math.sin(x * .16 + bumps[i][0]) * Math.sin(x * .27 + bumps[i][1])); if (z < top && z > k.z0) q = k.tint.map(v => Math.min(1, v * .95)); }); const o = (y * 52 + x) * 4, m = Math.max(...w.slice(0, 3), 1e-12); for (let i = 0; i < 3; i++) im.data[o + i] = 255 * clamp(q[i] * dark + Math.pow(w[i] / m, .6) * clamp(hot * .9, 0, 1), 0, 1); im.data[o + 3] = 235; } } g.putImageData(im, 0, 0);
    names.innerHTML = ""; for (const l of air.layers) { const n = document.createElement("span"); n.textContent = word(l.name); n.style.top = 100 * this.stripAt((l.z0 + l.z1) / 2) + "%"; names.append(n); }
  }
}
window.GenesisDive = Dive;
})();
