/* GENESIS sea: under the surface of a planet with liquid water, down to the bed. No dependencies.
 *
 * orbit.js loads this file above a sea and hands the picture over when the camera goes through the surface:
 *
 *   view.zoom(.8)                                             // over water: further down, through the surface
 *   view.go({lat: -16.4, lon: 145.9, depth: 8, heading: 40, look: -10});
 *   view.state().dive     // {depthM, pressurePa, temperatureC, salinity, light, layer, basis, bedM, near: [names]}
 *   view.sea.clear(true)  // the bed as if the water were air: the relief far away (a drawing, not a view)
 *
 *   bed       the tiles of orbit.js baked a second time without the water, by the same shaders, so every shore and
 *             island is where the picture from above has it; what only a sea has is added here: ripples, reefs,
 *             pillows of lava, mud with its mounds, nodules
 *   light     the star's light refracted at the surface, absorbed colour by colour (Kd and c of clear and of green water),
 *             ripples of light, shafts, the round window of the sky overhead; below it a lamp
 *   life      sea-life.js: who lives here, by place, depth and bed
 *   depths    where a wreck lies the map of the sea floor, a point every two kilometres, may be wrong by hundreds of
 *             metres: view.places.deeps = [{dir, depthM}] sets the bed there to the depth that was measured
 */
(function () {
"use strict";
const { HEAD, NOISE, LIGHT, SHADE, QUAD_VS, HEIGHT_FS, COLOR_FS, MESH_VS, L0, INNER, EDGE, TEX, HERE, dot, add, cross, len, unit, mulS, clamp, mix, smooth, dirOf, latOf, lonOf, rotate, mul, invert, word, weave } = window.GenesisOrbit.parts;
const TILE = 9.6, SNOW = 12, REEF = 24.5, DEEPS = 16;                                 // metres: the repeat of the ripples of light, the box of drifting flakes; warmest month a reef asks for, C

/* ---------- the bed --------------------------------------------------------------------------------- */
// Joins HEIGHT_FS where the land is finished: coarse and fine hold the height, z is how deep it lies. Nothing here moves the shore.
const BED_HEIGHT = `
  float still=1.;
  for(int i=0;i<DEEPS;i++){ float D=uDeep[i].w; if(D<=0.) break; float a=length(n-uDeep[i].xyz)*uR; if(a>14000.) continue; if(level<-9e3) level=0.;     // level and calm around a wreck, back to the map over ten kilometres; the shore keeps its place. Fine heights know a river's mouth or a bay as dry land: there is water here
    float z=level-(coarse+fine), w=smoothstep(12000.,1500.,a); w*=mix(smoothstep(.25,.9,z/D),1.,smoothstep(2500.,1500.,a)); coarse=mix(coarse,level-D,w); fine*=1.-w; still=min(still,mix(.3,1.,smoothstep(900.,2600.,a))); }
  if(uSeaOn>0.&&coarse+fine<level){
    float z=level-(coarse+fine), on=smoothstep(.4,7.,z), far=smoothstep(60.,900.,z);
    vec3 up=n; float broad=noised(uCell[4],uFrac[4]+rot(4)*P/(L0/16.),uSeed+901u).x, patchy=noised(uCell[7],uFrac[7]+rot(7)*P/(L0/128.),uSeed+902u).x;
    float rocky=clamp(smoothstep(120.,900.,sd)*.75+smoothstep(.05,.55,broad+.45*patchy)*mix(.55,.35,far)+smoothstep(.10,.45,steep)*.5,0.,1.);   // the slope of hills: that of pebbles made every big wave jump
    rocky*=smoothstep(.3,1.,still); mt=rocky;
    float warmSea=smoothstep(uReef-.03,uReef+.03,gr.g)*(1.-ice)*smoothstep(uReefLat+.05,uReefLat-.05,abs(n.y)), reef=warmSea*smoothstep(.3,1.,still)*smoothstep(1.5,4.,z)*smoothstep(55.,25.,z)*smoothstep(-.80,-.25,patchy+.5*broad+.25*noised(uCell[10],uFrac[10]+rot(10)*P/40.,uSeed+903u).x);
    float add=0., bare=smoothstep(.35,.7,rocky)*(1.-reef);
    float sharp=smoothstep(.03,.01,uTexel);         // the last tiles are looked at from closer than their pixels: waves of two pixels would be a weave there, BED_FS draws the grain
    for(int k=2;k<uOct;k++){ float lam=L0/exp2(float(k)), w=smoothstep(mix(1.9,3.6,sharp),mix(3.6,8.,sharp),lam/uTexel); if(w<=0.) break; if(known>0.) w*=1.-smoothstep(1.6,3.2,lam/known); w*=mix(smoothstep(250.,25.,lam),1.,smoothstep(.3,1.,still)); if(w<=0.) continue; mat3 r=rot(k); vec3 x=uFrac[k]+r*P/lam; vec4 nz=noised(uCell[k],x,uSeed+910u+uint(k));
      float small=smoothstep(200.,2.,lam), v=mix(nz.x,.42-1.5*sqrt(nz.x*nz.x+.01),bare*.75), slope=mix(mix(.022,.006,small),mix(.17,.13,small),max(rocky,reef*.55)), amp=min(lam*slope*w*mix(.25,1.,max(far,small)),z*.3)*on; add+=amp*v; cav+=v*w*.10*rocky*smoothstep(60.,4.,lam);
      if(lam<2.6&&lam>.04){ vec3 o=domes(uCell[k],x,normalize(r*up),uSeed+930u,(.10+.35*rocky)*smoothstep(-.35,.4,patchy*.5+nz.x)*(1.-reef),.10,.34,.55); if(o.x>0.){ add+=min(o.x*lam*(.45+.3*o.y)*mix(1.,.55,smoothstep(.7,2.4,lam)),z*.5)*w*on; rockM=max(rockM,w*smoothstep(0.,.05,o.x)); tint=o.y; } }   // blocks fallen from the ledges
      if(reef>.02&&k>=13&&k<=17){ vec3 o=domes(uCell[k],x,normalize(r*up),uSeed+950u,(k<14?.40:.55)*reef,.20,.46,0.); if(o.x>0.){ float a=min(o.x*o.z*lam*(k<14?1.25:.9),z*.45)*w*on; add+=a; cav+=(o.z-.4)*w*.5; tint=mix(tint,o.y,.6); } }      // heads of coral grown over each other
      if(far>.5&&bare>.2&&(k==14||k==15||k==16)){ vec3 o=domes(uCell[k],x,normalize(r*up),uSeed+960u,.92,.34,.52,0.); if(o.x>0.){ add+=o.x*mix(o.z,1.,.4)*lam*.75*w*bare; cav+=(o.z-.5)*w*.6; tint=o.y; } }                                               // pillows of lava
      if(z>3900.&&rocky<.4&&(k==18||k==19)){ vec3 o=domes(uCell[k],x,normalize(r*up),uSeed+970u,.42*smoothstep(-.1,.4,patchy)*(1.-rocky*2.),.16,.36,0.); if(o.x>0.){ add+=max(o.x*lam-.02,0.)*w; rockM=max(rockM,w*step(.02,o.x*lam)*.99); tint=.02; } }   // nodules of manganese
      if(k==15&&far>.3&&rocky<.5){ vec3 o=domes(uCell[k],x,normalize(r*up),uSeed+980u,.14,.12,.30,0.); add+=o.x*o.z*o.z*lam*.42*w; }                                                                                                    // mounds of those who dig
      if((k==16||k==17)&&z<70.){ vec3 wd=normalize(east+north*(patchy*1.5)); vec2 st=stripes(uCell[k],x,r*wd,1.6,uSeed+990u); add+=lam*.055*(st.x*.5+.18*st.y)*w*(1.-rocky)*(1.-reef)*smoothstep(70.,25.,z)*on; cav+=st.x*.18*w*(1.-rocky)*(1.-reef)*smoothstep(70.,25.,z); }   // ripples the waves leave on sand
    }
    fine+=min(add,z*.8)*still; keep=reef; rockM*=on; }
`;
// Joins COLOR_FS in place of its water.
const BED_COLOR = `if(uSeaOn>0.&&h<=wl){
    float z=wl-h, reef=B.x, rocky=C.z, far=smoothstep(80.,900.,z), red=smoothstep(4300.,5300.,z), cold=1.-smoothstep(uReef-.18,uReef,C.x);
    vec3 shell=mix(vec3(.60,.52,.38),vec3(.33,.28,.20),cold), mud=mix(vec3(.34,.30,.235),vec3(.25,.155,.10),red); vec3 loose=mix(shell,mud,far)*(1.+n3*.10+n4*.10+mott*.12);
    vec3 stone=mix(uRock*.8,vec3(.045,.043,.043),far)*(1.+.5*(B.w-.5)+n3*.25+n4*.22);
    float settled=smoothstep(.62,.94,up+n3*.05+curv*-.12), bare=clamp(rocky*1.25-settled*mix(.85,.62,far),0.,1.); bare=max(bare,B.y*smoothstep(.35,.0,settled-.62));
    col=mix(loose,stone,bare); col=mix(col,vec3(.035,.028,.024),step(.9,B.y)*step(B.w,.03)*(1.-settled*.35));
    { // a reef: a skin of coralline pink, brown and ochre colonies with sand between
      float a=oct(13,P,71u)+.6*oct(15,P,72u), b=oct(14,P,73u)+.6*oct(16,P,74u); vec3 grown=mix(vec3(.20,.125,.06),vec3(.27,.20,.085),smoothstep(-.3,.4,a)); grown=mix(grown,vec3(.30,.13,.15),smoothstep(.15,.6,b)); grown=mix(grown,vec3(.12,.15,.07),smoothstep(.2,.7,-b)*.8); grown=mix(grown,vec3(.42,.36,.26),smoothstep(.45,.8,a*b*2.+n4*.3)*.5);
      col=mix(col,grown*(1.+.45*n4+.25*curv)*(.72+.5*B.w),reef*smoothstep(.30,.55,reef+(B.z-.5)*.9+n3*.25)); }
    float weed=(1.-far)*cold*smoothstep(40.,8.,z)*rocky; col=mix(col,vec3(.075,.062,.018)*(1.+.6*n4),weed*smoothstep(-.2,.5,n3+n2)*.85);   // brown algae on cold rock
    col*=1.+curv*.20+(B.z-.5)*.7; mat=.5; grown=reef;
  } else `;

/* ---------- light under water ------------------------------------------------------------------------- */
// p from the eye, metres. uEcam: light on a level plane at the eye's depth, uKd its loss per metre of depth, uC loss along a ray.
const LIT = `
#ifndef LAMP_NEAR
#define LAMP_NEAR(r) vec3(mix(.42,1.,smoothstep(.6,5.,r)))      // the one who holds the lamp turns it down over what is right before him
#endif
uniform vec3 uEcam,uKd,uC,uSunW,uUp,uEa,uNo,uLampP,uLampD,uLampI; uniform float uDepth,uBeam,uCausA; uniform vec2 uCO; uniform sampler2D uCaus;
vec2 surf(vec3 p){ float z=max(uDepth-dot(p,uUp),0.); vec3 q=p+uSunW*(z/max(dot(uSunW,uUp),.35)); return (vec2(dot(q,uEa),dot(q,uNo))+uCO)/${TILE.toFixed(1)}; }
float dapple(vec3 p,float foot){ float z=max(uDepth-dot(p,uUp),0.); vec2 u=surf(p); float lod=log2(max(foot,.006+z*.0045)*${(256 / TILE).toFixed(2)}); return textureLod(uCaus,u,max(lod,0.)).r*.62+textureLod(uCaus,u*.37+.3,max(lod-1.4,0.)).r*.38; }
vec3 lit(vec3 alb,vec3 N,vec3 p,float ao,float sh,float gloss){
  float dy=dot(p,uUp); vec3 E=uEcam*exp(uKd*min(dy,uDepth)), V=normalize(-p); float nl=max(dot(N,uSunW),0.)/max(dot(uUp,uSunW),.35), hemi=.5+.5*dot(N,uUp);
  float k=uCausA>.001?mix(1.,dapple(p,length(p)*.0012),uCausA*1.25):1.;
  vec3 L=E*1.35*(uBeam*nl*k*sh+(1.-uBeam*.85)*mix(.16,1.,hemi)*ao+uBeam*.10*(1.-hemi)*ao);
  // The lamp is warm and the eye allows for the water it looks through: most of the red that is lost on the way comes back, or rust would be green.
  vec3 l=uLampP-p; float r=length(l); l/=r; float cone=smoothstep(.62,.96,dot(-l,uLampD))*.94+.06; vec3 I=uLampI*LAMP_NEAR(r)*cone/(1.+r*r*.016)*exp(max(uC-uC.g,vec3(0.))*min(r,16.)*.66-uC.g*r*.18); L+=I*max((dot(N,l)+.09)/1.09,0.)*mix(.6,1.,ao);
  vec3 o=alb*L/3.14159; if(gloss>0.){ vec3 H=normalize(V+uSunW); float f=pow(1.-max(dot(N,V),0.),4.); o+=gloss*(E*uBeam*k*sh*pow(max(dot(N,H),0.),36.)*.5*step(0.,dot(N,uSunW))+E*f*hemi*.06+I*pow(max(dot(N,normalize(V+l)),0.),42.)*.22); } return o; }
`;
const BED_FS = HEAD + NOISE + `
in vec2 vT; in vec3 vP; in vec3 vN; layout(location=0) out vec4 o; uniform sampler2D uTN,uTC,uPN,uPC; uniform float uFade; uniform vec3 uPar; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn;
${SHADE}${LIT}
void main(){ vec2 u=(vT*${INNER}.+${EDGE}.+.5)/${TEX}.; vec4 nn=texture(uTN,u), cc=texture(uTC,u);
  if(uFade<1.){ vec2 v=((uPar.xy+vT*uPar.z)*${INNER}.+${EDGE}.+.5)/${TEX}.; nn=mix(texture(uPN,v),nn,uFade); cc=mix(texture(uPC,v),cc,uFade); }
  vec3 N=normalize(nn.xyz*2.-1.), c=cc.rgb*cc.rgb; float d=length(vP);
  if(d<7.){ // the grain of the ground, finer than any tile; it lies still under the swimmer
    vec2 q=vec2(dot(vP,uEa),dot(vP,uNo))+uCO; float foot=max(length(dFdx(q)),length(dFdy(q))), g=0.; vec2 s=vec2(0);
    for(int k=0;k<4;k++){ float lam=.046/pow(2.3,float(k)), w=smoothstep(2.,5.,lam/foot)*smoothstep(7.,4.,d); if(w<=0.) break; vec3 x=vec3(q/lam,float(k)*7.3), f=floor(x); vec4 z=noised(ivec3(f),x-f,uint(610+k)); s+=z.yz*w; g+=z.x*w; }
    N=normalize(N-(uEa*s.x+uNo*s.y)*.055); c*=1.+g*.10; }
  o=vec4(lit(c,N,vP,1.,shade(N),0.),1); }`;
// Ripples of light on a repeating sheet: how waves bend the light together (after J. Hoskins' turbulence of 2013, which has the period built in).
const CAUS_FS = HEAD + `in vec2 vUv; out vec4 o; uniform float uTime; void main(){ vec2 p=mod(vUv*6.2831853*2.,6.2831853)-250.; vec2 i=p; float c=1., s=.005, t0=uTime*.55+23.;
  for(int n=0;n<5;n++){ float t=t0*(1.-3.5/float(n+1)); i=p+vec2(cos(t-i.x)+sin(t+i.y),sin(t-i.y)+cos(t+i.x)); c+=1./length(vec2(p.x/(sin(i.x+t)/s),p.y/(cos(i.y+t)/s))); }
  c=1.17-pow(c/5.,1.4); o=vec4(min(pow(abs(c),8.),6.)*1.9+.42,0,0,1); }`;
const ACES = `vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }`;
const WATER_FS = HEAD + NOISE + LIGHT + LIT + ACES + `
in vec2 vUv; out vec4 o; uniform sampler2D uColor,uDepthT,uSkyE; uniform mat4 uInv; uniform float uK,uTime,uExposure,uBand,uPlunge,uWaves,uIce,uClear,uAsp,uShafts,uPixel; uniform vec3 uCam,uSun,uB,uWhite; uniform vec2 uCOw;
/*WAVES*/
uniform float uBedZ;
vec3 waves(vec2 q,float pix){ vec2 s=vec2(0); float t=uTime; for(int k=0;k<6;k++){ float lam=42./pow(2.25,float(k)); if(lam<pix*2.) break; float w=smoothstep(2.,6.,lam/pix); vec4 z=noised(ivec3(k*17),vec3(q/lam,t*sqrt(9.8/lam)*.30+float(k)*3.1),uint(61+k)); s+=z.yz*w*(k<2?.045:.075); } return vec3(s*uWaves,0); }
// Light scattered to the eye along a ray: closed form, for light that fades with depth.
vec3 haze(vec3 d,float t,vec3 E,float sun){ vec3 e=max(uC-uKd*dot(d,uUp),uC*.12); float g=.86, c=dot(d,uSunW), k=1.+g*g-2.*g*c, ph=(1.-g*g)/(k*sqrt(k))*.24; return E*uB*(1.+uBeam*ph*sun)*(1.-exp(-e*t))/e*.0796; }
void main(){
  vec4 q=uInv*vec4(vUv*2.-1.,1.,1.); vec3 d=normalize(q.xyz/q.w); float z=texture(uDepthT,vUv).r, tEnd=1e5, mu=dot(d,uUp); vec3 L=vec3(0);
  if(z<1.){ vec4 p=uInv*vec4(vUv*2.-1.,z*2.-1.,1.); tEnd=length(p.xyz/p.w)/uK; L=texture(uColor,vUv).rgb; }
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  if(mu>.004){ float ts=uDepth/mu; if(ts<tEnd&&min(uC.x,min(uC.y,uC.z))*ts<14.){ // the surface from below, while any light of it comes this far: beyond, its brightness is past what a float holds
    vec3 p=d*ts; vec2 at=vec2(dot(p,uEa),dot(p,uNo))+uCOw; float pix=ts*uPixel/max(mu,.15); 
#ifdef SHARED
    float foam; vec4 w=seaSlope(seaQ(p),uBedZ,pix,foam); vec3 N=normalize(uUp-uWE*w.x-uWN*w.y);
#else
    vec3 w=waves(at,pix); vec3 N=normalize(uUp-uEa*w.x-uNo*w.y);
#endif
    float far=smoothstep(120.,20.,pix*60.);
    vec3 r=refract(d,-N,1.333), es=uEcam*exp(min(uKd*uDepth,vec3(60.))); float m=dot(uUp,uSun); vec3 sky=texture(uSkyE,vec2(m*.5+.5,.5)).rgb/3.14159; float c0=max(dot(d,N),0.), F=1.;
    vec3 m0=reflect(d,N); m0-=uUp*max(dot(m0,uUp)+.02,0.); vec3 under=haze(normalize(m0),1e3,es,.0)*1.15;
    if(dot(r,r)>.5){ float ci=c0, ct=dot(r,N), a=(1.333*ci-ct)/(1.333*ci+ct), b=(1.333*ct-ci)/(1.333*ct+ci); F=clamp(.5*(a*a+b*b),0.,1.); float up2=max(dot(r,uUp),0.), cs=max(dot(r,uSun),0.);
      vec3 S=sky*mix(3.,1.3,pow(up2,.45))+es*.3183*(pow(cs,900.)*60.+pow(cs,60.)*2.6+pow(cs,8.)*.5); L=mix(S*2.6,under,F); } else L=under;
    if(uIce>0.){ float cr=abs(noised(ivec3(0),vec3(at/7.,1.),71u).x+.5*noised(ivec3(0),vec3(at/2.3,2.),72u).x); vec3 ice=es*.3183*vec3(.36,.62,.72)*(.55+.45*noised(ivec3(0),vec3(at/1.1,3.),73u).x+.5*smoothstep(.10,.0,cr)); L=mix(L,ice,uIce); }
    tEnd=ts; } }
  vec3 T=exp(-uC*tEnd*uClear); float shaft=1.;
  if(uShafts>0.){ float s=0., n=0., e=min(tEnd,min(26.,uDepth/max(mu,.02))); for(int i=0;i<9;i++){ float t=e*(float(i)+jit)/9.; vec3 p=d*t; float z=uDepth-dot(p,uUp); vec2 u=surf(p); float w=exp(-.05*t); s+=w*(textureLod(uCaus,u*.31,3.2+z*.02).r*.6+textureLod(uCaus,u*.83+.4,3.6+z*.03).r*.4); n+=w; } s/=n; shaft=1.+(s-1.)*uShafts; }
  vec3 S=haze(d,tEnd*uClear,uEcam,max(shaft,0.))*mix(1.,max(shaft,.25),.35*step(.001,uShafts));
  { vec3 w=uLampP; float c=dot(d,uLampD); S+=uLampI*vec3(.22,.8,1.)*.0004*pow(smoothstep(.45,1.,c),3.)*(1.-exp(-.16*min(tEnd,30.))); }        // the lamp's own haze
  L=L*T+S;
  if(uPlunge>0.) L=mix(L,uEcam*.31,smoothstep(.45,1.,uPlunge)*.7);          // froth of the plunge: a pale veil that clears within a second
  L*=uWhite*uExposure; L=mix(L,vec3(L.r+.05*L.b,L.g+.36*L.b,.86*L.b),uBand); vec2 c=vUv-.5;   // what is left deep down is light of 475 nm: the eye sees azure, not the blue lamp of a screen
  L*=1.-.55*dot(c,c); L=aces(L); L=mix(L,L*L*(3.-2.*L),.45); { float y=dot(L,vec3(.2126,.7152,.0722)); L=clamp(mix(vec3(y),L,1.08),0.,1.); } L=pow(L,vec3(1./2.2)); L+=(jit-.5)/255.*1.6; o=vec4(L,1); }`;
// Flakes that sink through every sea: they show that there is water between the eye and the dark.
const SNOW_VS = HEAD + NOISE + LIT + `uniform mat4 uVP; uniform float uK,uTime,uPx,uExposure,uGlow; uniform vec3 uFl,uWhite; uniform sampler2D uDepthT; uniform vec2 uRes; out vec4 vC; out float vSoft;
void main(){ uint h=hsh(ivec3(gl_VertexID,3,5),19u); vec3 r=h3(h); float a=h1(h); vec3 q=fract(r+uFl+vec3(sin(uTime*.2+a*40.)*.01,-uTime*(.002+.004*a),cos(uTime*.17+a*31.)*.01))-.5; vec3 p=(uEa*q.x+uUp*q.y+uNo*q.z)*${SNOW}.; float d=length(p); gl_Position=uVP*vec4(p*uK,1); gl_PointSize=1.; vC=vec4(0);
  float mm=.0006+.0022*a*a*a, s=mm*uPx/max(d,.05); vec2 u=gl_Position.xy/gl_Position.w*.5+.5; if(gl_Position.w<=0.||texture(uDepthT,u).r<gl_Position.z/gl_Position.w*.5+.5||dot(p,uUp)>uDepth) { gl_Position=vec4(2,2,2,1); return; }
  float big=clamp(s,1.2,9.), blur=smoothstep(1.2,.25,d); big+=blur*7.; vec3 L=lit(vec3(.75),normalize(uUp*.4-p),p,1.,1.,0.)*exp(-uC*d); float lum=min(1.,s*s/(1.2*1.2)); vec3 c=L*uWhite*uExposure*lum*2.2*(1.-smoothstep(4.,${SNOW / 2}.,d))*smoothstep(.12,.4,d)/(1.+blur*7.);
  if(uGlow>0.&&fract(a*77.7)>.965){ float f=pow(max(0.,sin(uTime*(.35+a)+a*90.)),14.); c+=vec3(.05,.42,1.)*f*uGlow*.9; big=max(big,2.5+f*3.); }
  vC=vec4(min(c,vec3(1.)),1); vSoft=blur; gl_PointSize=big; }`;
const SNOW_FS = HEAD + `in vec4 vC; in float vSoft; out vec4 o; void main(){ float r=length(gl_PointCoord-.5)*2.; o=vec4(vC.rgb*smoothstep(1.,mix(.35,.75,vSoft),r),1); }`;

/* ---------- the numbers of the water -------------------------------------------------------------------- */
const ZONES = [[0, "Солнечная зона"], [200, "Сумеречная зона"], [1000, "Полуночная зона"], [4000, "Абиссаль"], [6000, "Ультраабиссаль"]];
const CLEAR = { kd: [.30, .050, .0215], c: [.36, .082, .043] }, GREEN = { kd: [.42, .105, .140], c: [.66, .27, .33] };   // clear ocean and rich coastal water at 620, 545 and 465 nm (Jerlov 1976, Morel 1988, rounded)
const surfaceOf = (b, u, v, w, h) => { const x = (u % 1 + 1) % 1 * w - .5, y = clamp(v * h - .5, 0, h - 1), i = Math.floor(x), j = Math.min(h - 2, Math.floor(y)), f = x - i, g = y - j, at = (a, c) => b[c * w + (a + w) % w]; return mix(mix(at(i, j), at(i + 1, j), f), mix(at(i, j + 1), at(i + 1, j + 1), f), g); };

const num = (x, d = 0) => x.toLocaleString(document.documentElement.lang || undefined, { minimumFractionDigits: d, maximumFractionDigits: d });
let lifeAsked; const life3d = () => lifeAsked = lifeAsked || new Promise(ok => { if (window.GenesisSeaLife) return ok(); const s = document.createElement("script"); s.src = HERE + "sea-life.js"; s.onload = ok; s.onerror = () => { console.warn("sea.js: no sea-life.js"); ok(); }; document.head.append(s); });
class Sea {
  constructor(view) {
    this.v = view; this.on = false; this.roots = null; this.t = 0;
    const own = src => weave(src, view.layers || []), H = own(HEIGHT_FS).replace("uniform sampler2D uHeight", `const int DEEPS=${DEEPS}; uniform vec4 uDeep[DEEPS]; uniform float uReef,uReefLat; uniform sampler2D uHeight`).replace("/*SEA:height*/", BED_HEIGHT), C = own(COLOR_FS).replace("uniform sampler2D uSeen;", "uniform float uReef; uniform sampler2D uSeen;").replace("/*SEA:wet*/", "&&false").replace("/*SEA:color*/", BED_COLOR);
    if (H.indexOf("uSeed+901u") < 0 || C.indexOf("uReef-.18") < 0) throw new Error("orbit.js has lost the marks of sea.js");
    view.program("heightDry", QUAD_VS, H); view.program("colorDry", QUAD_VS, C); view.program("bed", MESH_VS, BED_FS); view.program("caustic", QUAD_VS, CAUS_FS);
    // The waves of water.js, where the page has them: the sea is one from both sides.
    this.shared = !!(view.water && window.GenesisLayers && window.GenesisLayers.water); view.program("undersea", QUAD_VS, this.shared ? WATER_FS.replace("/*WAVES*/", `#define SHARED\n${window.GenesisLayers.water.glsl.waves}\n`) : WATER_FS); view.program("snow", SNOW_VS, SNOW_FS);
    const gl = view.gl; this.causT = view.texture(256, 256, gl.R16F, 0, 0, null, { mips: 7, wrap: true, tile: true }); this.causF = view.target([this.causT]);
  }
  get ready() { const v = this.v, k = v.parallel; if (this.built) return true; if (k && !["heightDry", "colorDry", "bed", "caustic", "undersea", "snow"].every(n => v.gl.getProgramParameter(v.programs[n].p, k.COMPLETION_STATUS_KHR))) return false; return this.built = true; }
  get R() { return this.v.R; }

  /* ----- in and out ----- */
  bedAt(dir, fine = 2) { this.deeps(); const v = this.v, was = v.dry, p = v.probes; v.dry = true; v.probes = this.probes = this.probes || new Map(); const h = v.height(dir, fine); v.dry = was; v.probes = p; return h; }
  async enter(o) { const v = this.v; while (!this.ready) await new Promise(r => setTimeout(r, 30)); await this.known(); const dir = v.cam.dir, bed = this.bedAt(dir); if (bed > -1.2) return; this.start(dir, -clamp(o.depth === undefined ? 4 : o.depth, .4, -bed - .3), o.heading === undefined ? v.cam.head : o.heading * Math.PI / 180, (o.look === undefined ? -8 : o.look) * Math.PI / 180, !o.depth); }
  start(dir, y, head, el, splash) {
    const v = this.v; this.deeps(); v.leave && v.orbit && v.leave(); this.on = true; this.dir = dir; this.y = y; this.head = head; this.el = el; this.goalEl = splash === true ? -.22 : el; this.wide = splash ? 0 : 1; this.out = false; this.air = null; v.ride = null; this.plunge = splash ? 1 : 0; this.vy = 0; this.speed = 0; v.speed = 0; v.flick = null; v.slots = {};
    this.wet = { roots: v.roots, probes: v.probes }; this.at = [0, 0]; this.o = dir; this.oe = Math.abs(dir[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], dir)); this.on0 = cross(dir, this.oe); this.known(); v.still = false; v.wake(); if (this.life) this.life.enter();
  }
  leave(back) { // up into the air again: orbit.js goes on from here
    if (this.air) { this.air = null; this.v.ride = null; } if (!this.on) return; const v = this.v; this.on = false; if (this.roots) this.roots.forEach(t => v.release(t)); this.roots = null; v.dry = false; v.roots = this.wet.roots; v.probes = this.wet.probes; v.slots = {}; if (this.panel) this.panel.style.opacity = 0; if (this.life) this.life.leave();
    if (back) { const c = v.cam; c.dir = this.dir; c.head = this.head; c.tilt = 1.2; c.dist = 2.2; v.orbit = false; v.spinning = false; } v.still = false;
  }
  dropped() { if (this.on) { if (this.roots) this.roots.forEach(t => this.v.release(t)); this.roots = null; this.v.roots = this.wet.roots; } }
  dispose() { if (this.panel) this.panel.remove(); if (this.life) this.life.dispose(); }
  // The measured depths of known wrecks: into the shader of the bed, before its first tile.
  deeps() { const v = this.v, l = v.places && v.places.deeps || [], a = new Float32Array(DEEPS * 4); if (this.deep === l) return; this.deep = l; l.slice(0, DEEPS).forEach((q, i) => a.set([...q.dir, q.depthM], i * 4)); v.use("heightDry"); v.gl.uniform4fv(v.cur.u.uDeep, a); if (this.probes) this.probes.clear(); }
  clear(on) { this.see = on ? 1 : 0; this.v.still = false; this.v.wake(); }

  /* ----- hands ----- */
  zoom(f) {
    const v = this.v, c = v.cam; if (this.air) this.settle(); if (!this.on) { // over the water, close to it: the next step goes through
      if (f >= 1 || v.orbit || v.altitude > 1.6 || c.dist * f > 1.6 || v.g.sea !== "water" || !this.ready) return false;
      const base = v.slots.base; if (base && base.raw > .5) return false;   // dry land: the first question to the shader of the bed waits for its build, up to seconds
      const bed = this.bedAt(c.dir); if (bed > -1.2) return false; this.start(c.dir, -.35, c.head, clamp(c.tilt - Math.PI / 2, -1.5, .2), true); return true; }
    this.vy += Math.log(f) * (1.1 + .85 * Math.abs(this.y)); v.still = false; v.wake(); return true;
  }
  sink(to) { const deep = Math.asinh(-(this.bed || -100) / 5), d = to * deep - Math.asinh(-this.y / 5); this.vy = 0; const y = -Math.sinh(Math.asinh(-this.y / 5) + clamp(d, -.25, .25) * .5) * 5; this.y = y; this.v.still = false; this.v.wake(); }
  look(dx, dy) { const k = .0032; if (this.air) { this.air.head -= dx * k; this.air.el = clamp(this.air.el + dy * k, -1.5, 1.5); this.carry(); return true; } if (!this.on) return false; this.head -= dx * k; this.el = clamp(this.el + dy * k, -1.5, 1.5); this.goalEl = null; this.v.still = false; this.v.wake(); return true; }
  swim(k, dt) { let on = false; const y0 = this.y, gap = this.gap === undefined ? 9 : this.gap, s = (k.has("shift") ? mix(2.4, 9, smooth(.5, 4, gap)) : 2.4) * dt * (1 + 6 * (this.see || 0)), go = (a, b) => { this.move(a, b); on = true; }; if (k.has("KeyW")) { go(s * Math.cos(this.el), 0); this.y += s * Math.sin(this.el); } if (k.has("KeyS")) { go(-s * Math.cos(this.el), 0); this.y -= s * Math.sin(this.el); } if (k.has("KeyD")) go(0, s); if (k.has("KeyA")) go(0, -s); if (k.has("Equal") || k.has("NumpadAdd")) { this.zoom(Math.exp(-1.2 * dt)); on = true; } if (k.has("Minus") || k.has("NumpadSubtract")) { this.zoom(Math.exp(1.2 * dt)); on = true; } this.out = this.y > y0 + 1e-5; return on; }
  /* ----- over the water: W A S D fly where the eye looks, through the surface and back ----- */
  fly(k, dt) {
    const v = this.v, keys = ["KeyW", "KeyS", "KeyA", "KeyD"].some(q => k.has(q)); if (!keys || !this.ready) return false;
    if (!this.air) { if (v.ride || v.orbit || v.g.sea !== "water" || v.altitude > 40 || this.bedAt(v.cam.dir) > -1.2) return false; const r = len(v.eye); v.leave(); v.turnTo = null; this.air = { dir: mulS(v.eye, 1 / r), h: r - v.R, head: v.cam.head, el: v.cam.tilt - Math.PI / 2, wide: 0 }; }
    const a = this.air, s = clamp(v.altitude * .9, 2.4, 300) * (k.has("shift") ? 3.75 : 1) * dt, f = (k.has("KeyW") ? 1 : 0) - (k.has("KeyS") ? 1 : 0), side = (k.has("KeyD") ? 1 : 0) - (k.has("KeyA") ? 1 : 0), was = this.dir, head = this.head;
    this.dir = a.dir; this.head = a.head; this.move(f * s * Math.cos(a.el), side * s); a.dir = this.dir; this.dir = was; this.head = head; a.h += f * s * Math.sin(a.el);
    const g = v.follow("hover", a.dir, .1); if (a.h < Math.max(g, 0) + .3) { if (g < .5 && this.bedAt(a.dir) < -1.2) { if (a.h < .12) { this.start(a.dir, -.15, a.head, a.el, "fly"); return true; } } else a.h = g + .3; }
    this.carry(); return true;
  }
  carry() { // the camera of orbit.js is held where the flight is
    const v = this.v, a = this.air, up = a.dir, e = Math.abs(up[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], up)), n = cross(up, e), q = add(mulS(n, Math.cos(a.head)), e, Math.sin(a.head)), z = mulS(add(mulS(q, Math.cos(a.el)), up, Math.sin(a.el)), -1), x = unit(cross(q, up)), c = v.cam;
    v.ride = { eye: mulS(up, v.R + a.h), x, y: cross(z, x), z, ox: 0, oy: 0, th: Math.tan(mix(.62, .92, a.wide) / 2) }; c.dir = up; c.head = a.head; c.tilt = clamp(a.el + Math.PI / 2, 0, 1.5); c.dist = Math.max(a.h, .3); v.still = false; v.wake();
  }
  settle() { // the wheel takes the camera back: it circles the place it looks at
    const v = this.v, a = this.air, c = v.cam, up = a.dir, tilt = clamp(a.el + Math.PI / 2, 0, 1.45), h = Math.max(a.h - (v.ground || 0), .2), way = h * Math.tan(tilt), was = this.dir, head = this.head; this.dir = up; this.head = a.head; this.move(way, 0); c.dir = this.dir; this.dir = was; this.head = head; c.head = a.head; c.tilt = tilt; c.dist = h / Math.cos(tilt); this.air = null; v.ride = null;
  }
  frameAt(d = this.dir) { const e = Math.abs(d[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], d)); return { up: d, e, n: cross(d, e) }; }
  move(f, s) { const { up, e, n } = this.frameAt(), a = add(mulS(n, Math.cos(this.head)), e, Math.sin(this.head)), b = cross(a, up); const to = unit(add(add(up, a, f / this.R), b, s / this.R)); this.dir = to; }

  /* ----- what the water is like here ----- */
  async known() { // measured on Earth: temperature of the surface; elsewhere the model's climate
    const v = this.v; if (this.of === v.g) return; this.of = v.g; this.sst = null; this.salt = null; if (this.life) { this.life.dispose(); this.life = null; }
    const g = v.g, c = document.createElement("canvas"); c.width = 512; c.height = 256; const x = c.getContext("2d", { willReadFrequently: true }), read = i => { x.drawImage(i, 0, 0, 512, 256); return x.getImageData(0, 0, 512, 256).data; }, G = read(v.pics.ground), L = read(v.pics.life);
    this.warm = new Float32Array(512 * 256).map((_, i) => mix(g.warmC[0], g.warmC[1], G[i * 4 + 1] / 255)); this.iceMap = new Float32Array(512 * 256).map((_, i) => L[i * 4 + 2] / 255);
    for (const n of ["heightDry", "colorDry"]) { v.use(n); v.f("uReef", (REEF - g.warmC[0]) / Math.max(1, g.warmC[1] - g.warmC[0])); v.f("uReefLat", g.name === "Earth" ? .5 : 1.2); }
    if (g.name === "Earth") { try { const r = await fetch(HERE + "../world/sea/surface.json"); if (r.ok) { const j = await r.json(), b = Uint8Array.from(atob(j.t), c => c.charCodeAt(0)); this.sst = { w: j.w, h: j.h, v: Float32Array.from(b, x => x * j.scale + j.low) }; } } catch (e) { console.warn("sea.js:", e.message); } }
    await life3d(); if (window.GenesisSeaLife && this.of === g && !this.life) { this.life = new window.GenesisSeaLife.Life(this); if (this.on) this.life.enter(); }
  }
  temperature(z = -this.y) {
    const u = lonOf(this.dir) / 360 + .5, w = .5 - latOf(this.dir) / 180, g = this.v.g; let s = 15; if (this.sst) s = surfaceOf(this.sst.v, u, w, this.sst.w, this.sst.h); else if (this.warm) s = surfaceOf(this.warm, u, w, 512, 256) - 3; s = Math.max(s, -1.8);
    const cold = Math.min(s, this.sst ? 1.4 : clamp(g.warmC[0] * .2 + 1, -1.5, Math.max(1.5, g.surfaceC - 12))), f = z < 50 ? 1 : .72 * Math.exp(-(z - 50) / 230) + .28 * Math.exp(-(z - 50) / 1050); this.surfaceC = s; return cold + (s - cold) * f + Math.max(0, z - 4000) * 1.5e-4 * g.gravityG;
  }
  pressure(z = -this.y) { const g = this.v.g; return g.pressurePa + g.gravityG * 9.80665 * (1025 * z + .0023 * g.gravityG * z * z); }
  water() { // how clear: open tropical ocean, or green water rich in plankton near cold shores
    const lat = Math.abs(latOf(this.dir)), b = -(this.bed || -4000), g = this.v.g, earth = g.name === "Earth"; let m = earth ? clamp(.70 * smooth(28, 58, lat) + .30 * smooth(120, 15, b) * smooth(20, 40, lat) + .04, 0, 1) : g.stage === "none" ? 0 : .22; m *= mix(1, .12, smooth(40, 220, -this.y)); this.murk = m = this.murk === undefined ? m : mix(this.murk, m, .05);
    const kd = [0, 1, 2].map(i => mix(CLEAR.kd[i], GREEN.kd[i], m)), c = [0, 1, 2].map(i => mix(CLEAR.c[i], GREEN.c[i], m)); return { kd, c };
  }
  reading() {
    const z = Math.max(0, -this.y), kd = this.kd || CLEAR.kd, layer = this.zones().filter(q => q[0] <= z).pop()[1], measured = !!this.sst;
    return { orbit: false, altitude: this.y, level: this.level, lat: latOf(this.dir), lon: lonOf(this.dir), heading: this.head * 180 / Math.PI, look: this.el * 180 / Math.PI, bed: this.bed, dive: { depthM: z, pressurePa: this.pressure(z), temperatureC: this.temperature(z), light: Math.exp(-kd[2] * z), layer: word(layer), basis: measured ? "measured surface temperature, computed with depth" : "computed", bedM: this.bed === undefined ? null : -this.bed, near: this.life ? this.life.near() : [] } };
  }
  get level() { return clamp(Math.asinh(-this.y / 5) / Math.asinh(Math.max(-(this.bed || -100) - .4, 1) / 5), 0, 1); }

  /* ----- a frame ----- */
  camera(dt) {
    const v = this.v, still = v.instant || v.o.manual;
    this.wide = still ? 1 : mix(this.wide === undefined ? 1 : this.wide, 1, 1 - Math.exp(-dt * 3)); if (still) { this.plunge = 0; if (this.goalEl != null) this.el = this.goalEl; } else { this.plunge = Math.max(0, this.plunge - dt / 1.5); if (this.goalEl != null) { this.el = mix(this.el, this.goalEl, 1 - Math.exp(-dt * 1.6)); if (Math.abs(this.el - this.goalEl) < .01) this.goalEl = null; } }
    const bed = this.bed = v.follow("bed", this.dir, clamp((this.y - (this.bed || -4000)) * .02, .02, 60)), k = Math.min(1, dt * 5), step = this.vy * k; this.vy -= step; const room = this.y - bed; this.y += step < 0 ? -Math.min(-step, Math.max(0, (room - .45) * .5)) : step;
    if (this.y > -.12) { if (this.out) { const a = { dir: this.dir, h: .15, head: this.head, el: this.el, wide: this.wide }; this.leave(); v.orbit = false; v.spinning = false; this.air = a; this.carry(); return false; } if (this.vy > .02 || bed > -.8) { this.leave(true); return false; } this.y = -.12; }
    let floor = bed; if (this.life && this.life.ground) { const h = Math.sin(this.head), c = Math.cos(this.head), x = this.at ? this.at[0] : 0, z = this.at ? this.at[1] : 0; for (const q of [0, .5, 1]) { const b = this.life.bedNear(x + h * q, z + c * q); if (b !== undefined && Math.abs(b - bed) < 12) floor = Math.max(floor, b - q * .5); } }   // the picks of the bed that are here already say what comes in the next steps
    if (this.y < floor + .4) this.y = v.instant || v.o.manual ? floor + .4 : Math.max(bed + .25, mix(this.y, floor + .4, 1 - Math.exp(-dt * 25))); if (bed > -.75) { this.leave(true); return false; }
    this.gap = this.y - bed; return true;
  }
  matrices() {
    const v = this.v, asp = v.w / v.h, th = Math.tan(mix(.62, .92, this.wide === undefined ? 1 : this.wide) / 2) * (asp < 1 ? 1.15 : 1), { up, e, n } = this.frameAt(), a = add(mulS(n, Math.cos(this.head)), e, Math.sin(this.head)), look = add(mulS(a, Math.cos(this.el)), up, Math.sin(this.el)), z = mulS(look, -1), x = cross(look, up), X = len(x) < 1e-5 ? cross(a, up) : unit(x), y = cross(z, X);
    v.eye = mulS(up, v.R + this.y); v.base = mulS(up, v.R + this.bed); v.altitude = Math.max(this.gap, .3); v.ground = this.bed; v.close = Math.max(.12, this.gap * .5); v.sight = this.sight; const near = .06, far = this.sight * 1.3, K = v.K = 1 / near, nn = 1, ff = far * K; v.focal = v.h / 2 / th; v.near0 = near; const [ox, oy] = v.places ? v.places.aim() : [0, 0];
    const P = [1 / (th * asp), 0, 0, 0, 0, 1 / th, 0, 0, -ox, -oy, -(ff + nn) / (ff - nn), -1, 0, 0, -2 * ff * nn / (ff - nn), 0], W = [X[0], y[0], z[0], 0, X[1], y[1], z[1], 0, X[2], y[2], z[2], 0, 0, 0, 0, 1]; v.VP = mul(P, W); v.inv = invert(v.VP); v.axes = { x: X, y, z, th, asp, ox, oy }; this.look0 = look;
    const pl = (sx, sy) => { const q = add(mulS(sx ? X : y, (sx || sy) / (sx ? th * asp : th)), z, -1 - sx * ox - sy * oy), l = len(q); return [...mulS(q, 1 / l), 0]; }; v.planes = [pl(1, 0), pl(-1, 0), pl(0, 1), pl(0, -1)];
    const d = add(this.dir, this.o, -1); this.at = [dot(d, this.oe) * v.R, dot(d, this.on0) * v.R];                       // metres walked from where the dive began: the sheet of ripples hangs on it
    if (Math.hypot(...this.at) > 4e4) { this.o = this.dir; const f = this.frameAt(); this.oe = f.e; this.on0 = f.n; this.at = [0, 0]; }
  }
  light() {
    const v = this.v, g = v.g, up = this.dir, mu = dot(up, v.sunDir), { kd, c } = this.water(), z = -this.y, day = smooth(-.06, .1, mu), high = clamp(mu, .06, 1), ice = this.iceMap ? smooth(.45, .8, surfaceOf(this.iceMap, lonOf(up) / 360 + .5, .5 - latOf(up) / 180, 512, 256)) : 0; this.ice = g.shares.ice > 0 ? ice : 0; this.kd = kd;
    const s = v.sunE, air = [.92, .88, .80], E0 = [0, 1, 2].map(i => s[i] * (air[i] * Math.pow(high, 1.15) + .08) * day * mix(1, .12, this.ice)), E = E0.map((q, i) => q * Math.exp(-kd[i] * z)), f = Math.max(E[1], E[2] * .8);
    this.day = day; this.dark = this.see ? 0 : 1 - smooth(-5.2, -3.1, Math.log10(Math.max(f, 1e-12)) - Math.log10(3)); const floor = 3e-4; this.exposure = 5.6 / Math.pow(Math.max(f, floor), .93) * (1 + .25 * smooth(.0, 40, z));
    const side = add(v.sunDir, up, -mu), ref = add(mulS(side, 1 / 1.333), up, Math.sqrt(1 - Math.min(1, dot(side, side)) / 1.777)); this.sunW = unit(mu > 0 ? ref : up); this.E = this.see ? E0.map(q => q * .55) : E; this.k = this.see ? kd.map(() => 1e-5) : kd; this.c = c;
    this.white = this.see ? [1, 1, 1] : [clamp(Math.pow(E[2] / Math.max(E[0], 1e-9), .45), 1, 3.2) * mix(1, .5, this.dark), 1, clamp(Math.pow(E[1] / Math.max(E[2], 1e-9), .72), .96, 3)]; if (this.see) this.exposure = 1.05; if (this.dark > 0) this.white = this.white.map((q, i) => mix(q, [2.1, 1, .82][i], this.dark));   // a camera set for its own lamp
    this.sight = this.see ? 6e4 : clamp(4.6 / Math.min(...c), 14, 130) * mix(1, .5, this.dark); this.beam = clamp(.78 * Math.exp(-z * .018), 0, 1) * smooth(.02, .3, mu) * (1 - this.ice * .9); this.caus = this.see ? 0 : Math.exp(-z / 26) * smooth(.05, .4, mu) * (1 - this.ice);
    this.scatter = this.see ? [2e-6, 4e-6, 7e-6] : this.c.map((q, i) => q * [.16, .40, .66][i] * 1.4);
    const lit = this.see ? 0 : Math.max(this.dark, .4 * smooth(90, 210, z)); this.lamp = 26 * lit * (this.torch || 1) / this.exposure;      // a diver's lamp goes on in the twilight already
    if (lit > this.dark) { const k = smooth(0, .4, lit) * (1 - this.dark); this.white = this.white.map((q, i) => mix(q, [2, 1, .9][i], k)); }
    const k = this.veil || 0; if (k > 0) { const at = this.frameAt(); // water made thin and lit from above, to see a whole wreck: a drawing too, half of `clear`
      const to = (a, b) => Math.exp(mix(Math.log(Math.max(a, 1e-9)), Math.log(b), k)); this.E = this.E.map((q, i) => to(q, [2.9, 3.2, 3.3][i])); this.exposure = to(this.exposure, 1.5); this.k = this.k.map(q => q * (1 - k) + 1e-5); this.c = this.c.map((q, i) => to(q, [.0135, .0068, .0054][i])); this.scatter = this.scatter.map((q, i) => to(q, [.0016, .0040, .0052][i]));
      this.white = this.white.map(q => mix(q, 1, k)); this.beam = mix(this.beam, .62, k); this.caus *= 1 - k; this.lamp *= (1 - k) ** 3; this.dark *= 1 - k; this.sight = to(this.sight, 800); this.sunW = unit(add(mulS(this.sunW, 1 - k), unit(add(add(mulS(up, .78), at.e, -.52), at.n, .3)), k)); }
  }
  common() { // what every shader of the sea asks for
    const v = this.v, { up, e, n } = this.frameAt(), a = v.axes, lampAt = add(add(mulS(a.x, .55), a.y, .35), a.z, .1), aim = unit(add(mulS(a.z, -7), lampAt, -1)), mod = (x, m) => x - Math.floor(x / m) * m;
    v.v3("uEcam", this.E); v.v3("uKd", this.k); v.v3("uC", this.see ? [1e-5, 1e-5, 1e-5] : this.c); v.v3("uSunW", this.sunW); v.v3("uUp", up); v.v3("uEa", e); v.v3("uNo", n); v.f("uDepth", -this.y); v.f("uBeam", this.beam); v.f("uCausA", this.caus); v.f("uCO", mod(this.at[0], TILE * 100), mod(this.at[1], TILE * 100)); v.tex("uCaus", this.causT); v.v3("uLampP", lampAt); v.v3("uLampD", aim); v.v3("uLampI", [this.lamp, this.lamp * .97, this.lamp * .9]);
  }
  frame(budget) {
    if (!this.on) { if (this.air) { const a = this.air, now = this.v.time, dt = clamp(now - (this.last || now), 0, .1); this.last = now; a.wide = a.wide > .002 ? a.wide * Math.exp(-dt * 3) : 0; this.carry(); } return false; } const v = this.v, gl = v.gl, now = v.time, dt = clamp(now - (this.last || now), 0, .1); this.last = now;
    if (!this.roots) { this.wet.roots = v.roots; v.dry = true; this.roots = [0, 1, 2, 3, 4, 5].map(f => v.tile(f, 0, 0, 0, null)); this.probes = this.probes || new Map(); v.slots = {}; } v.dry = true; v.roots = this.roots; v.probes = this.probes;
    v.fading = true; v.collect(); v.fit(); if (!this.camera(dt)) return false; this.light(); this.matrices(); if (!this.of) this.known();
    if (this.shared && -this.y < 900) window.GenesisLayers.water.begin(v);
    const deepSun = this.beam > .08, list = v.refresh(budget); v.woods = []; v.wood = []; v.lawns = []; const sun = v.sunDir; if (deepSun && !this.see) { v.sunDir = this.sunW; const d = v.cam.dist; v.cam.dist = this.gap; v.shadows(list); v.cam.dist = d; v.sunDir = sun; } else v.shadowOn = false; if (this.life) { this.life.gather(dt); this.life.shadows(); }
    gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.bindVertexArray(v.empty); if (this.caus > .004) { gl.bindFramebuffer(gl.FRAMEBUFFER, this.causF); gl.viewport(0, 0, 256, 256); v.use("caustic"); v.f("uTime", now % 2000); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.activeTexture(gl.TEXTURE15); gl.bindTexture(gl.TEXTURE_2D, this.causT); gl.generateMipmap(gl.TEXTURE_2D); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, v.sceneF); gl.viewport(0, 0, v.w, v.h); gl.clearColor(0, 0, 0, 1); gl.clearDepth(1); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    v.use("bed"); this.common(); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR || [0, 0, 0]); v.v3("uSB", v.SB || [0, 0, 0]); if (v.shadowOn && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM); v.drawTiles(list, v.VP, v.K, true);
    if (this.life) this.life.draw(); if (v.places) v.places.under(this);
    gl.bindFramebuffer(gl.FRAMEBUFFER, v.lastF); gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.bindVertexArray(v.empty); v.use("undersea"); v.air(); this.common(); if (this.shared && -this.y < 900) { window.GenesisLayers.water.waves(v); v.f("uBedZ", -(this.bed || -4000)); } v.tex("uColor", v.sceneC); v.tex("uDepthT", v.sceneD); v.tex("uSkyE", v.skyE); v.m4("uInv", v.inv); v.f("uK", v.K); v.f("uTime", now % 4096); v.f("uExposure", this.exposure); v.v3("uWhite", this.white); v.f("uBand", this.see ? 0 : smooth(8, 90, -this.y) * (1 - (this.veil || 0))); v.f("uPlunge", this.plunge); v.f("uWaves", v.g.pressurePa > 600 ? clamp(Math.sqrt(v.g.pressurePa / 101325), .4, 1.3) : .2); v.f("uIce", this.ice); v.f("uClear", 1); v.f("uAsp", v.w / v.h); v.f("uPixel", 1 / v.focal); v.v3("uCam", v.eye); v.v3("uSun", v.sunDir); v.f("uCOw", this.at[0], this.at[1]);
    v.v3("uB", this.scatter); v.f("uShafts", this.see ? 0 : this.caus * .9 * smooth(.3, 2, -this.y)); gl.drawArrays(gl.TRIANGLES, 0, 3);
    if (!this.see) { gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE); v.use("snow"); this.common(); v.tex("uDepthT", v.sceneD); v.m4("uVP", v.VP); v.f("uK", v.K); v.f("uTime", now % 4096); v.f("uPx", v.focal); v.f("uExposure", this.exposure); v.v3("uWhite", this.white); v.f("uGlow", this.dark * (this.glows === undefined ? 1 : this.glows)); const m = x => x / SNOW - Math.floor(x / SNOW); v.f("uFl", m(-this.at[0]), m(-this.y), m(-this.at[1])); gl.drawArrays(gl.POINTS, 0, v.mobile ? 1100 : 3200); gl.disable(gl.BLEND); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); v.use("edge"); v.tex("uColor", v.lastC); gl.drawArrays(gl.TRIANGLES, 0, 3); v.frames++; this.instrument(); if (this.life) this.life.labels(); return true;
  }
  zones() { return this.v.g.name === "Earth" ? ZONES : [[0, "Освещённая зона"], ...ZONES.slice(1)]; }      // at another star the light is not the Sun's
  /* ----- the instrument: a cut through the water from the surface to the bed, with a bead where you are ----- */
  instrument() {
    const v = this.v; if (v.o.bare || v.bare) { if (this.panel) this.panel.style.opacity = 0; return; } const el = this.panel || this.makePanel(), q = this.parts; el.style.opacity = 1; const bed = Math.max(4, -(this.bed || -100)), key = Math.round(Math.asinh(bed) * 14) + "|" + el.clientHeight + "|" + Math.round((this.murk || 0) * 8); if (this.cutOf !== key) { this.cutOf = key; this.section(bed); }
    q.bead.style.transform = `translateY(${(this.level * q.strip.clientHeight).toFixed(1)}px)`; const now = performance.now(); if (now - (this.told || 0) < 90 && !v.o.manual) return; this.told = now;
    const set = (e, t) => { if (e.textContent !== t) e.textContent = t; }, r = this.reading().dive, z = r.depthM, atm = r.pressurePa / 101325, li = r.light;
    set(q.big, `${num(z, z < 10 ? 1 : 0)} ${word("м")}`); set(q.small, `${num(r.temperatureC, 1)} °C · ${num(atm, atm < 10 ? 1 : 0)} ${word("атм")}`); set(q.basis, word(r.basis.startsWith("measured") ? "Температура у поверхности измерена, глубже расчёт" : "Расчёт модели")); 
    for (const n of q.names.children) n.style.color = n.dataset.k === r.layer ? "#fff" : "#b8c2d8"; set(q.note, li > .0001 ? `${word("Дневного света осталось")} ${num(li * 100, li < .01 ? 2 : li < .1 ? 1 : 0)} %. ${word("До дна")} ${num(bed - z)} ${word("м")}.` : `${word("Дневной свет сюда не доходит, светит фонарь.")} ${word("До дна")} ${num(bed - z)} ${word("м")}.`);
  }
  makePanel() {
    if (!document.getElementById("sea-css")) { const c = document.createElement("style"); c.id = "sea-css"; c.textContent = `.sea-panel{position:absolute;left:max(20px,2.6vw);top:84px;bottom:92px;width:min(300px,42vw);opacity:0;transition:opacity .6s;pointer-events:none;color:#fff;font-size:14px;line-height:1.3;text-shadow:0 0 8px #000a,0 0 2px #0008}.sea-panel b{display:block;font-size:34px;font-weight:500;line-height:1.05;letter-spacing:-.02em;font-variant-numeric:tabular-nums}.sea-panel .p{font-size:20px;font-variant-numeric:tabular-nums}.sea-panel .s{color:#dbe3f3;font-size:13px}.sea-strip{position:absolute;left:0;top:116px;bottom:78px;width:26px;border-radius:13px;overflow:hidden}.sea-strip canvas{width:100%;height:100%;display:block}.sea-names{position:absolute;left:44px;right:0;top:116px;bottom:78px}.sea-names span{position:absolute;left:0;transform:translateY(-50%);transition:color .3s;color:#b8c2d8;white-space:nowrap}.sea-names small{font-size:12px;opacity:.8;margin-left:8px}.sea-bead{position:absolute;left:-5px;top:116px;width:36px;height:0}.sea-bead::before{content:"";position:absolute;left:0;top:-1.5px;width:36px;height:3px;border-radius:2px;background:#fff;box-shadow:0 0 6px #000}.sea-note{position:absolute;left:0;right:0;bottom:0;height:64px}@media(max-width:820px){.sea-panel{left:20px;top:64px;bottom:auto;width:62vw}.sea-panel b{font-size:26px}.sea-strip,.sea-names,.sea-bead,.sea-note{display:none}}`; document.head.append(c); }
    const el = this.panel = document.createElement("div"), put = (n, c, to = el) => { const e = document.createElement(n); e.className = c; to.append(e); return e; }; el.className = "sea-panel"; const big = put("b", ""), small = put("div", "p"), basis = put("div", "s"), strip = put("div", "sea-strip"), canvas = put("canvas", "", strip), names = put("div", "sea-names"), bead = put("div", "sea-bead"), note = put("div", "sea-note"); this.parts = { big, small, basis, strip, canvas, names, bead, note }; (this.v.canvas.parentElement || document.body).append(el); return el;
  }
  section(bed) { // the colour the water has at each depth, and the bed under it
    const { canvas: c, names, strip } = this.parts, h = Math.max(100, strip.clientHeight), g = c.getContext("2d"), top = Math.asinh(Math.max(bed - .4, 1) / 5), kd = this.kd || CLEAR.kd; c.width = 1; c.height = h; const im = g.createImageData(1, h);
    for (let y = 0; y < h; y++) { const z = 5 * Math.sinh(top * y / (h - 1)), E = kd.map(k => Math.exp(-k * z)), f = Math.pow(Math.max(...E), .33), m = Math.max(...E); [0, 1, 2].forEach(i => im.data[y * 4 + i] = y > h - 7 ? [118, 98, 70][i] * (.35 + .65 * f) : 255 * Math.pow(E[i] / m, .5) * f * [.45, .78, .92][i] + 6); im.data[y * 4 + 3] = 240; } g.putImageData(im, 0, 0);
    names.innerHTML = ""; const at = z => Math.asinh(z / 5) / top; let last = -1; this.zones().forEach(([z, n], i) => { if (z >= bed) return; const a = at(z), b = Math.min(1, at(ZONES[i + 1] ? ZONES[i + 1][0] : 2e4)), y = (a + b) / 2; if ((b - a) * h < 12 || (y - last) * h < 19) return; last = y; const s = document.createElement("span"), d = document.createElement("small"); s.textContent = word(n); s.dataset.k = word(n); d.textContent = z ? `${word("от")} ${num(z)} ${word("м")}` : ""; s.append(d); s.style.top = y * 100 + "%"; names.append(s); });
  }
}
window.GenesisSea = { Sea, LIT };
})();
