/* GENESIS water: the surface of a sea, from orbit down to ripples of a centimetre. A layer of orbit.js (LAYERS there).
 *
 *   waves      a spectrum of wind waves and swell (Elfouhaily et al. 1997) under the planet's own gravity, summed by an
 *              FFT in five bands of wavelength, 2.3 km to 1 cm. Every band moves all the time; a band shows as soon as its
 *              waves are wider than a pixel, and until then the light sees it as roughness. So coming closer only adds.
 *   light      mirror of the sky as it stands (a small table of the sky around the camera), glitter of the star from the
 *              slopes too small to see (Cox & Munk 1954, Bruneton et al. 2010), the colour of the water below
 *   shore      the bed of the tile is drawn as ground, the water over it bends and absorbs what comes through; waves
 *              slow down over the shoal, break, run up the beach and leave it wet
 *   foam       where the surface folds over itself, and in the surf; it lives on for some seconds
 *
 * For others: GenesisLayers.water.glsl.waves (GLSL: seaMove, seaSlope) and .bind(view, "waves") set the same surface in any
 * program, .height(view) is the height of the sea at the camera, metres.
 */
(function () {
"use strict";
const TAU = Math.PI * 2, BANDS = 5, LONG = [2311, 367, 58.7, 9.31, 1.483], TURN = [0, .42, -.31, .83, -.67], SHOAL = [3.2, 1.3, .35, .10, .03], LOOP = 1024, WIDE = [[1900, 900], [430, 270], [137, 137], [41, 41], [71, 71], [19, 19], [1, 1], [1, 1]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = a => { const l = Math.hypot(...a) || 1; return a.map(v => v / l); };
const clamp = (v, a, b) => Math.min(b, Math.max(a, v)), smooth = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };

/* ---------- the surface, for every program that needs it ------------------------------------------------- */
const WAVES = `
uniform highp sampler2DArray uWD,uWS; uniform vec3 uWE,uWN; uniform vec2 uWO[${BANDS}],uWAt[8]; uniform ivec2 uWCell[8]; uniform vec4 uWR[${BANDS}]; uniform float uWT,uWG,uWOn,uWRest,uWBeach;
vec2 seaQ(vec3 p){ return vec2(dot(p,uWE),dot(p,uWN)); }                                       // metres east and north of the camera
vec2 seaUv(vec2 q,int i){ vec4 r=uWR[i]; return uWO[i]+vec2(r.x*q.x+r.y*q.y,r.x*q.y-r.y*q.x); }
// Noise fixed to the planet: i says how wide it is (WIDE), t is its third way.
vec4 seaNoise(vec2 q,int i,float wx,float wy,float t,uint s){ return noised(ivec3(uWCell[i],0),vec3(uWAt[i]+q/vec2(wx,wy),t),s); }
float seaShoal(int i,float d){ return 1.-exp(-max(d,0.)/uWR[i].w); }
float seaGust(vec2 q,float pix){ float a=smoothstep(400.,130.,pix), b=smoothstep(90.,30.,pix); float g=0.; if(a>0.) g+=.30*a*seaNoise(q,0,1900.,900.,uWT*.004,401u).x; if(b>0.) g+=.35*b*seaNoise(q,1,430.,270.,uWT*.012,402u).x; return clamp(1.+g,.5,1.5); }   // a wind is never even
// The surf. x: height, y: foam, z: how much of it there is, w: how the height grows towards deeper water. dc: depth without the small forms of the bed, d: the depth.
vec4 seaSurf(vec2 q,float dc,float d){
  float in1=smoothstep(8.,3.,d)*smoothstep(-2.5,-.4,d)*uWOn; if(in1<=0.||dc>14.) return vec4(0);
  float n=seaNoise(q,2,137.,137.,.5,411u).x+.4*seaNoise(q,3,41.,41.,.5,413u).x;
  float ph=(uWT+2.*sqrt(max(dc,0.)/uWG)/uWBeach)/${(LOOP / 114).toFixed(5)}+n*.55, u=fract(ph), low=max(d,0.);
  float set=clamp(.80+1.15*seaNoise(q,4,71.,71.,ph*.61,412u).x+.6*seaNoise(q,5,19.,19.,ph*.83,414u).x,.06,1.4);   // no two waves alike, none the same along the beach
  float H=min(.62*low+.13,1.15)*set*in1, face=smoothstep(.88,1.,u), back=exp(-u*4.6), br=smoothstep(2.3,1.,low)*smoothstep(.2,.6,set);
  float e=clamp((u-.88)/.12,0.,1.), grow=dc>.02?H*(6.*e*(1.-e)/.12-4.6*back)/(sqrt(uWG*dc)*uWBeach*${(LOOP / 114).toFixed(5)}):0.;
  return vec4(H*(face+back-.22),br*in1*min(set*1.25,1.2)*(max(face*face,exp(-u*6.5))+.05),br*in1,grow); }
// The way a point of the still sea goes: east, north and up, metres. spacing: of the vertices.
vec3 seaMove(vec2 q,float d,float dc,float spacing){ vec3 m=vec3(0); float g=seaGust(q,spacing);
  for(int i=0;i<${BANDS};i++){ float lod=log2(max(spacing*uWR[i].z,1e-3))+1.; if(lod>8.) continue; m+=textureLod(uWD,vec3(seaUv(q,i),float(i)),max(lod,0.)).xyz*seaShoal(i,d)*(i>1?g:1.); }
  m*=uWOn; if(spacing<8.) m.z+=seaSurf(q,dc,d).x*smoothstep(8.,2.5,spacing); return m; }
// Slopes that can be seen (xy) and the variance of those that can not (zw); foam.
vec4 seaSlope(vec2 q,float d,float pix,out float foam){ vec2 s=vec2(0), v=vec2(uWRest); foam=0.; float g=seaGust(q,pix);
  for(int i=0;i<${BANDS};i++){ float a=seaShoal(i,d)*(i>1?g:1.); vec2 u=seaUv(q,i); vec4 t=texture(uWS,vec3(u,float(i))); s+=t.xy*a; v+=max(t.zw-t.xy*t.xy,0.)*a*a; if(i<3) foam+=texture(uWD,vec3(u,float(i))).w*a*a*g; }
  return vec4(s*uWOn,v*uWOn+2e-5); }`;

/* ---------- making the waves ---------------------------------------------------------------------------- */
// The spectrum at a moment: height, the sideways way of the water and their slopes, two real fields in a complex one.
const MOMENT_FS = `
uniform sampler2D uH0; uniform float uT,uG,uKm; uniform int uN; uniform vec2 uRot[${BANDS}]; uniform float uLen[${BANDS}]; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
vec2 im(vec2 v){ return vec2(-v.y,v.x); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy); int i=p.x/uN; ivec2 c=ivec2(p.x%uN,p.y); vec2 n=vec2(c.x<uN/2?c.x:c.x-uN,c.y<uN/2?c.y:c.y-uN)*6.2831853/uLen[i]; vec2 r=uRot[i], k=vec2(r.x*n.x-r.y*n.y,r.y*n.x+r.x*n.y);
  float l=length(k); vec4 h=texelFetch(uH0,p,0); if(l<=0.){ a=b=vec4(0); return; }
  float w=sqrt(uG*l*(1.+l*l/(uKm*uKm))), q=${(TAU / LOOP).toFixed(10)}; w=floor(w/q+.5); w=6.2831853*fract(w*(uT/${LOOP}.)); float cs=cos(w), sn=sin(w);
  vec2 z=vec2(h.x*cs+h.y*sn,h.y*cs-h.x*sn)+vec2(h.z*cs-h.w*sn,h.w*cs+h.z*sn), iz=im(z);
  a=vec4(z+im(iz*k.x/l),iz*k.y/l+im(iz*k.x)); b=vec4(iz*k.y+im(-z*k.x*k.x/l),-z*k.y*k.y/l+im(-z*k.x*k.y/l)); }`;
// One step of the transform (Stockham), all bands side by side.
const STEP_FS = `
uniform sampler2D uA,uB; uniform int uN,uHalf,uDown; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
vec4 turn(vec4 v,vec2 w){ return vec4(v.x*w.x-v.y*w.y,v.x*w.y+v.y*w.x,v.z*w.x-v.w*w.y,v.z*w.y+v.w*w.x); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy); int x=uDown>0?p.y:p.x%uN, base=p.x-p.x%uN, j=(x/(2*uHalf))*uHalf+x%uHalf; float g=6.2831853*float(x%(2*uHalf))/float(2*uHalf); vec2 w=vec2(cos(g),sin(g));
  ivec2 s=uDown>0?ivec2(p.x,j):ivec2(base+j,p.y), t=uDown>0?ivec2(p.x,j+uN/2):ivec2(base+j+uN/2,p.y);
  a=texelFetch(uA,s,0)+turn(texelFetch(uA,t,0),w); b=texelFetch(uB,s,0)+turn(texelFetch(uB,t,0),w); }`;
// A band by itself: the way of the water and foam; slopes and their squares, whose mean over a pixel says how rough it is.
const BAND_FS = `
uniform sampler2D uA,uB; uniform highp sampler2DArray uOld; uniform int uN,uBand; uniform float uDt,uFold; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
void main(){ ivec2 p=ivec2(gl_FragCoord.xy), q=p+ivec2(uBand*uN,0); vec4 A=texelFetch(uA,q,0), B=texelFetch(uB,q,0); float xx=1.+B.y, yy=1.+B.z, J=xx*yy-B.w*B.w;
  float f=clamp((uFold-J)*2.6,0.,1.), old=texelFetch(uOld,ivec3(p,uBand),0).w; a=vec4(A.y,A.z,A.x,max(f,old*exp(-uDt/(uBand==0?5.:uBand==1?3.2:1.2))));
  vec2 s=vec2(A.w/max(xx,.35),B.x/max(yy,.35)); b=vec4(s,s*s); }`;
// Foam: walls between bubbles of three sizes; thin foam keeps only the walls.
const FOAM_FS = `in vec2 vUv; out vec4 o; uint h2(ivec2 p,int m,uint s){ p=ivec2((p.x%m+m)%m,(p.y%m+m)%m); return hsh(ivec3(p,m),s); }
vec2 cells(vec2 u,int m,uint s){ vec2 f=u*float(m), c=floor(f); f-=c; float a=9., b=9.; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec3 r=h3(h2(ivec2(c)+ivec2(x,y),m,s)); float d=length(vec2(x,y)+r.xy-f); if(d<a){ b=a; a=d; } else if(d<b) b=d; } return vec2(a,b-a); }
void main(){ vec2 w=vec2(cells(vUv,5,1u).x,cells(vUv+.37,5,2u).x)-.4, u=vUv+w*.035; vec2 a=cells(u,9,3u), b=cells(u+w*.02,23,4u), c=cells(u,61,5u), d=cells(u,130,6u); float l=1.-smoothstep(0.,.30,a.y), m=1.-smoothstep(0.,.34,b.y), n=1.-smoothstep(0.,.45,c.y), e=1.-smoothstep(.0,.5,d.y), big=1.-smoothstep(.1,.8,cells(vUv,4,7u).x);
  o=vec4(clamp(l*.34+m*.27+n*.20+e*.10+big*.22,0.,1.),n*.6+e*.4,0,1); }`;
// The sky around the camera: azimuth from the star across, height up.
const SKY_FS = `in vec2 vUv; out vec4 o; uniform float uMu,uAlt; void main(){ float az=vUv.x*3.14159265, el=vUv.y*vUv.y*1.5707963; vec3 s=vec3(sqrt(max(0.,1.-uMu*uMu)),uMu,0), p=vec3(0,uRg+uAlt,0), d=vec3(cos(el)*cos(az),sin(el),cos(el)*sin(az)); float e=hit(p,d,uRt).y, c=dot(d,s); vec3 T=vec3(1),L=vec3(0);
  for(int k=0;k<24;k++){ float u0=float(k)/24., u1=float(k+1)/24.; u0*=u0; u1*=u1; vec3 x=p+d*e*(u0+u1)*.5; float dt=e*(u1-u0), r=length(x); vec3 q=dens(r-uRg), ex=uBr*q.x+uBme*q.y+uBo*q.z, st=exp(-ex*dt); vec3 S=(uBr*q.x*phR(c)+uBms*q.y*phM(c))*transAt(r,dot(x,s)/r)+(uBr*q.x+uBms*q.y)*multiAt(r,dot(x,s)/r); L+=T*S*(1.-st)/max(ex,vec3(1e-12)); T*=st; }
  o=vec4(L*uSunE,1); }`;
// How high and how low a tile goes: its points into one pixel, the least wins.
const RANGE_VS = `uniform sampler2D uH,uA; out vec3 vH; void main(){ ivec2 p=ivec2(gl_VertexID%87,gl_VertexID/87)*3; vec3 c=texelFetch(uH,p,0).rgb; c.x=c.z<-9e3?max(c.x,2.):c.x-c.z; vH=vec3(c.x+c.y,-(c.x+c.y),-texelFetch(uA,p,0).b); gl_Position=vec4(0,0,0,1); gl_PointSize=1.; }`;
const RANGE_FS = `in vec3 vH; out vec4 o; void main(){ o=vec4(vH,1); }`;
// Heights over the water of the place: a lake has its own level, dry land below the sea level (c.z far down) stays dry.
const BED_FS = `uniform sampler2D uH; out vec4 o; void main(){ vec3 c=texelFetch(uH,ivec2(gl_FragCoord.xy),0).rgb; c.x=c.z<-9e3?max(c.x,2.):c.x-c.z; o=vec4(clamp(vec2(c.x+c.y,c.x),-6e4,6e4),0,0); }`;
const HERE_FS = `out vec4 o; uniform float uDepth; void main(){ vec2 q=vec2(0); vec3 m; for(int i=0;i<4;i++){ m=seaMove(q,uDepth,uDepth,.002); q=-m.xy; } o=vec4(m.z,0,0,0); }`;

/* ---------- drawing it ----------------------------------------------------------------------------------- */
const surfaceVS = P => P.HEAD + P.NOISE + P.PLACE + WAVES + `
layout(location=0) in vec3 aT; uniform sampler2D uTB,uPB,uTC; uniform mat4 uVP; uniform vec3 uRel; uniform float uSkirt,uFade,uK,uPixel,uLevel; uniform vec3 uPar; out vec2 vT; out vec3 vP; out vec3 vN; out vec3 vW;
void main(){ vec3 n; vec3 d=offs(aT.xy,n), p=uRel+d*uR+n*uLevel; vec2 e=vec2(${P.EDGE}.5), b=textureLod(uTB,(aT.xy*${P.INNER}.+e)/${P.TEX}.,0.).rg; if(uFade<1.) b=mix(textureLod(uPB,((uPar.xy+aT.xy*uPar.z)*${P.INNER}.+e)/${P.TEX}.,0.).rg,b,uFade);
  float l=length(p), mat=textureLod(uTC,(aT.xy*${P.INNER}.+e)/${P.TEX}.,0.).a, free=1.-max(smoothstep(.1,.5,mat)*step(b.x,0.),mat<.12?smoothstep(0.,.1,mat):smoothstep(.9,.93,mat));   // ice stills the waves: ice.js writes how far, 0 to .1
   vec2 q=seaQ(p); vec3 m=l<2e4?seaMove(q,-b.x,-b.y,max(l*uPixel*5.,uSpan*uR/90.))*free*smoothstep(2e4,8e3,l):vec3(0);
  vW=p; vP=p+uWE*m.x+uWN*m.y+n*m.z; vT=aT.xy; vN=n; gl_Position=uVP*vec4((vP-n*(aT.z*uSkirt))*uK,1); gl_Position.z-=gl_Position.w*2e-5*smoothstep(400.,3000.,l); }`;
const SURFACE_HEAD = `
in vec3 vW; uniform sampler2D uTB,uPB,uScene,uSceneD,uSkyV,uFoamT; uniform mat4 uVPw,uInv; uniform float uK,uNearBed; uniform vec2 uRes; uniform vec3 uClearK;
vec2 bedAt(sampler2D m,vec2 t){ vec2 q=t*INNER_+EDGE_, f=floor(q); ivec2 i=ivec2(f); q-=f; return mix(mix(texelFetch(m,i,0).rg,texelFetch(m,i+ivec2(1,0),0).rg,q.x),mix(texelFetch(m,i+ivec2(0,1),0).rg,texelFetch(m,i+ivec2(1,1),0).rg,q.x),q.y); }   // the card blends in steps of 1/256, too coarse for a slope
vec3 skyAt(vec3 R,vec3 up,float lod){ float z=dot(R,up); vec3 h=R-up*z, s=uSun-up*dot(uSun,up); float a=acos(clamp(dot(h,s)/max(length(h)*length(s),1e-6),-1.,1.))/3.14159265; return textureLod(uSkyV,vec2(a,sqrt(asin(clamp(z,.0004,1.))/1.5707963)),lod).rgb; }
vec3 seen(vec2 uv,out vec3 at){ float z=textureLod(uSceneD,uv,0.).r; vec4 p=uInv*vec4(uv*2.-1.,z*2.-1.,1.); at=z<1.?p.xyz/p.w/uK:vec3(0); return textureLod(uScene,uv,0.).rgb; }`;
const SURFACE = `
    float dist=length(vW), pix=dist*uPixel; vec2 bed=bedAt(uTB,vT); if(uFade<1.) bed=mix(bedAt(uPB,uPar.xy+vT*uPar.z),bed,uFade);
    float dep=-bed.x, foam; vec2 q=seaQ(vW); vec4 sl=seaSlope(q,max(dep,.02),pix,foam); vec4 sf=seaSurf(q,-bed.y,dep);
    { vec2 qx=dFdx(q), qy=dFdy(q); float D=qx.x*qy.y-qx.y*qy.x, near=smoothstep(3.,.6,pix); ivec2 c=clamp(ivec2(vT*INNER_)+2,ivec2(12),ivec2(248)); vec2 gt=vec2(texelFetch(uTB,c-ivec2(12,0),0).g-texelFetch(uTB,c+ivec2(12,0),0).g,texelFetch(uTB,c-ivec2(0,12),0).g-texelFetch(uTB,c+ivec2(0,12),0).g)*INNER_/24.; float hx=dot(gt,dFdx(vT)), hy=dot(gt,dFdy(vT));  if(abs(D)>1e-12&&near>0.) sl.xy+=clamp(vec2(hx*qy.y-hy*qx.y,hy*qx.x-hx*qy.x)/D*sf.w,-.7,.7)*near; foam+=sf.y; }
    vec3 M=normalize(up-uWE*sl.x-uWN*sl.y); float var=sl.z+sl.w, sg=sqrt(var*.5), nv=dot(M,V), nu=max(dot(up,V),.002);
    // Seen edge-on, the slopes that lean to the eye fill the view: the mirror looks higher into the sky than flat water would.
    vec3 Vh=V-up*dot(V,up); Vh/=max(length(Vh),1e-4); float lean=var*.5/(max(nv,0.)+sg*.8+1e-4); vec3 W=normalize(M+Vh*(lean+max(.01-nv,0.)*1.1)); nv=clamp(dot(W,V),.004,1.);
    float fr=.02+.98*pow(1.-nv,5.*exp(-2.69*sg))/(1.+22.7*pow(sg,1.5)); vec3 R=reflect(-V,W); R=normalize(R+up*max(0.,.01-dot(R,up))*1.4);
    vec3 mir=skyAt(R,up,clamp(log2(1.+sg*28.),0.,4.));
    float a2=var+3e-5; vec3 H=normalize(V+uSun); float ch=max(dot(M,H),1e-3), c2=ch*ch, D=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), ns=max(dot(M,uSun),0.), F=.02+.98*pow(1.-max(dot(V,H),0.),5.);
    float gl0=max(nu,sg*.75), gs=max(mu,sg*.75); vec3 glit=E*min(F*D*step(0.,dot(M,uSun)+sg*2.)/(4.*gl0*gs+.004)*max(ns,sg*.35),24.)*sh;
    // Under the surface: the glow of the water itself, and the bed where light still comes back from it.
    vec3 Ed=E*max(mu,0.)*.95+skyE*uSunE*1.0, k=uClearK, deepC=vec3(.0028,.0125,.0245)*mix(vec3(1),vec3(1.5,1.6,.95),smoothstep(120.,8.,dep));
    float crest=clamp((dot(vP-vW,up)+.25)*1.1,0.,1.6)*uWOn; vec3 thin=vec3(.004,.034,.026)*crest*(pow(max(dot(-V,normalize(uSun-up*mu+1e-4)),0.),3.)*1.1+.12)*(1.-.6*nv);
    vec3 body=(deepC+vec3(.02,.075,.07)*clamp(foam,0.,1.)*.45)/3.14159*Ed+thin*(E+skyE*uSunE)/3.14159; vec3 Lw=body; float cov=smoothstep(-max(pix*.7,.03),max(pix*.7,.03),dep+sf.x), film=1.;
    if(dep<90.){ float d1=max(dep,0.); vec3 lit=alb/3.14159*Ed*exp(-k*2.1*d1), farL=lit+body*(1.-exp(-(k*2.+.03)*d1)); Lw=farL;
      if(uNearBed>0.){ float nearB=smoothstep(2600.,1200.,dist); if(nearB>0.){ vec3 Rr=refract(-V,M,.75); float ct=max(-dot(Rr,up),.25); vec3 B=vP+Rr*min(max(d1+dot(vP-vW,up),0.)/ct,60.), at; vec4 c=uVPw*vec4(B*uK,1.); vec2 u0=gl_FragCoord.xy/uRes, ur=c.xy/c.w*.5+.5, u1=clamp(ur,.002,.998), in1=min(ur,1.-ur); float inside=smoothstep(.002,.05,min(in1.x,in1.y));   // what lies outside the picture gives way to the bed straight behind
        vec3 s=seen(u1,at); if(dot(at,at)<dot(vP,vP)*.9999||dot(at,at)==0.) s=seen(u0,at); else if(inside<1.){ vec3 a0, s0=seen(u0,a0); if(dot(a0,a0)>dot(vP,vP)*.9999){ s=mix(s0,s,inside); at=mix(a0,at,inside); } else nearB*=inside; } if(dot(at,at)==0.){ nearB=0.; at=B; } float dv=max(dot(vP-at,up),0.), way=dv/ct; nearB*=smoothstep(3.,1.6,dv/(max(d1+dot(vP-vW,up),0.)+.4));   // a crest against the sky, or against the far deep, has no bed of its own behind it
        film=smoothstep(0.,.03,dv); foam+=smoothstep(.10,.015,dv)*sf.z*.55; Lw=mix(Lw,s*exp(-(k+.02)*way)+body*(1.-exp(-(k*2.+.03)*dv)),nearB); } } }
    vec3 Lf=mir*fr; L=Lw*(1.-fr)+(Lf*mix(1.,.85,1.-cs)+glit)*mix(.35,1.,film);
    float fo=min(max(foam,0.),mix(.86,1.,smoothstep(.01,.2,pix))); if(fo>.004){ vec2 p=q+uWAt[6]; float t1=texture(uFoamT,p/3.+sl.xy*.03).r, t2=texture(uFoamT,p.yx/12.+.3).r, t3=texture(uFoamT,p/.75).g, near=smoothstep(.02,.004,pix); float w=mix(t1*.62+t2*.38,(t1*.5+t2*.3)+t3*.28,near); float c=smoothstep(.95-fo,1.25-fo*.85,w+.10)*smoothstep(0.,.12,fo); c=mix(c,fo*fo*.8*(.45+t2),smoothstep(.6,3.,pix)); vec3 Nf=normalize(mix(up,M,1.3)); float thick=mix(.85,.22+1.05*w*w+.30*t2*t3+.12*t1,smoothstep(.15,.03,pix)); L=mix(L,vec3(.50,.52,.53)*thick*(E*max(dot(Nf,uSun),0.)*sh+skyE*uSunE)/3.14159,c*.94); }
    if(uTorch.x>0.) L+=torchOn(vP,M,deepC*2.+vec3(.45)*clamp(foam,0.,1.))+torchShine(vP,M,clamp(1.4/a2,8.,900.));
    seaA=mix(1.,cov,smoothstep(500.,2600.,dist));`;

// The ground under the sea and along it, in the tile's own programs.
const BED_COLOR = `
    if(cover<.4){ float weed=smoothstep(.05,.55,n1*.8+n0*.35+n2*.25)*smoothstep(.8,3.,dep)*uPlants, stone=clamp(B.y*.9+smoothstep(.10,.3,1.-dot(normalize(cross(du,dv)),n)),0.,1.);
      col=mix(mix(uSand,vec3(.50,.45,.35),.4)*(1.+n3*.12+n2*.10+n4*.10),uRock*(1.+n3*.25)*.8,stone); col=mix(col,vec3(.030,.040,.016)*(1.+n3*.4),weed*.85); N=normalize(cross(du,dv)); if(dot(N,n)<0.) N=-N; mat=0.; }`;
const GROUND_HEAD = `
uniform sampler2D uTB; uniform float uBed; uniform vec3 uClearK;`;
const GROUND = `
  if(uBed>0.){ float hb=texture(uTB,u).r, pw=length(vP)*uPixel; if(hb<0.&&mat<.38){ mat=.5; float dw=-hb, cs0=sqrt(1.-(1.-pow(max(dot(up,uSun),0.),2.))*.5625); alb*=exp(-uClearK*dw/max(cs0,.4));
      if(pw<.25&&dw<25.){ vec2 cq=seaQ(vP)+seaQ(uSun)*dw*.75, c0=cq; float bend=.25*min(dw*2.,7.)*uWOn; vec2 lod=vec2(log2(max(pw*uWR[2].z,dw*.05+.5)),log2(max(pw*uWR[3].z,dw*.4+.5))); mat2 G=mat2(1.);
        for(int k=0;k<3;k++) cq=c0+bend*(textureLod(uWS,vec3(seaUv(cq,2),2.),lod.x).xy+textureLod(uWS,vec3(seaUv(cq,3),3.),lod.y).xy);   // where on the surface the light of this place came through
        for(int i=2;i<4;i++){ float e=LONG_[i]/256.*1.5, l=lod[i-2]; vec2 a=textureLod(uWS,vec3(seaUv(cq,i),float(i)),l).xy, b=textureLod(uWS,vec3(seaUv(cq+vec2(e,0),i),float(i)),l).xy, c=textureLod(uWS,vec3(seaUv(cq+vec2(0,e),i),float(i)),l).xy; G-=mat2(b-a,c-a)/e*bend; }
        float J=abs(G[0][0]*G[1][1]-G[0][1]*G[1][0]); alb*=mix(1.,.42+.62*min(1./(J+.13),5.),smoothstep(.25,.08,pw)*smoothstep(0.,.25,dw)*exp(-dw*.06)); } }
    else if(hb>=0.&&mat>=.45&&mat<.85){ float wet=smoothstep(.55,.12,hb)*uWOn; alb*=1.-.48*wet; } }`;

const layer = {
  order: 90, glsl: { waves: WAVES, "color.water": BED_COLOR, "mesh.head": "", "mesh.surface": "", "mesh.sea": "" },
  ready(v) {
    const gl = v.gl, P = window.GenesisOrbit.parts, W = v.water = { on: false, n: v.mobile ? 128 : 256, age: 0, flip: 0 }, fs = s => P.HEAD + s;
    v.program("waterMoment", P.QUAD_VS, fs(MOMENT_FS)); v.program("waterStep", P.QUAD_VS, fs(STEP_FS)); v.program("waterBand", P.QUAD_VS, fs(BAND_FS)); v.program("waterFoam", P.QUAD_VS, fs(P.NOISE + FOAM_FS)); v.program("waterSky", P.QUAD_VS, fs(P.LIGHT + SKY_FS));
    v.program("waterRange", P.HEAD + RANGE_VS, fs(RANGE_FS)); v.program("waterBed", P.QUAD_VS, fs(BED_FS)); v.program("waterHere", P.QUAD_VS, fs(P.NOISE + WAVES + HERE_FS)); v.program("water", surfaceVS(P), P.sea(v));
    W.aniso = gl.getExtension("EXT_texture_filter_anisotropic");
  },
  // A planet: its gravity, its wind. Air as dense as ours blows 7 m/s over the sea on average; thinner air pushes less.
  show(v, g) { const W = v.water; W.on = !!v.wet; W.g = Math.max(g.gravityG, .05) * 9.81; W.wind = g.pressurePa > 600 ? 7 * clamp(Math.pow(g.pressurePa / 101325, .25), .5, 1.45) : 0; W.at = null; W.here = null; W.last = null; if (W.on && !W.h0) this.make(v); },
  make(v) {
    const gl = v.gl, W = v.water, n = W.n; W.h0 = v.texture(n * BANDS, n, gl.RGBA32F, 0, 0, null, { nearest: true });
    W.steps = [0, 1].map(() => { const t = [0, 1].map(() => v.texture(n * BANDS, n, gl.RGBA32F, 0, 0, null, { nearest: true })); return { t, f: v.target(t) }; });
    const mips = Math.log2(n) + 1, stack = () => { const t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, mips, gl.RGBA16F, n, n, BANDS); for (const [k, x] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.REPEAT], [gl.TEXTURE_WRAP_T, gl.REPEAT]]) gl.texParameteri(gl.TEXTURE_2D_ARRAY, k, x);
      if (W.aniso) gl.texParameterf(gl.TEXTURE_2D_ARRAY, W.aniso.TEXTURE_MAX_ANISOTROPY_EXT, v.mobile ? 4 : 8); return t; };
    W.move = [stack(), stack()]; W.slope = stack(); W.bands = W.move.map(m => Array.from({ length: BANDS }, (_, i) => { const f = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, m, 0, i); gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT1, W.slope, 0, i); gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]); return f; }));
    W.sky = v.texture(64, 32, gl.RGBA16F, 0, 0, null, { mips: 5 }); W.skyF = v.target([W.sky]); W.one = v.texture(1, 1, gl.RGBA16F, 0, 0, null, { nearest: true }); W.oneF = v.target([W.one]); W.point = v.texture(1, 1, gl.RGBA32F, 0, 0, null, { nearest: true }); W.pointF = v.target([W.point]); W.bedF = gl.createFramebuffer();
    W.foam = v.texture(512, 512, gl.RGBA8, 0, 0, null, { mips: 9, tile: true }); const f = v.target([W.foam]); this.quad(v, f, 512, 512); v.use("waterFoam"); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.deleteFramebuffer(f); gl.bindTexture(gl.TEXTURE_2D, W.foam); gl.generateMipmap(gl.TEXTURE_2D);
  },
  quad(v, f, w, h) { const gl = v.gl; gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.viewport(0, 0, w, h); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(v.empty); },
  // Where the waves are counted from. It moves only while they are too small to see.
  settle(v) {
    const W = v.water, up = unit(v.eye); if (W.at && (v.altitude < 2.5e5 ? dot(up, W.at) > .985 : dot(up, W.at) > .9995)) return; W.at = up; W.E = unit(Math.abs(up[1]) > .9999 ? [0, 0, 1] : cross([0, 1, 0], up)); W.N = cross(up, W.E);
    // Trade winds, westerlies, polar winds; a planet that turns slowly has one cell to the pole.
    const lat = Math.asin(clamp(up[1], -1, 1)), a = Math.abs(lat) * 180 / Math.PI, s = Math.sign(lat) || 1, slow = v.g.locked || v.g.dayHours > 200, west = slow || a < 30 || a > 62, blow = (west ? Math.PI : 0) + s * (west ? .45 : .4) * (a < 30 || a > 62 || slow ? 1 : 1);
    if (W.blow === undefined || Math.abs(Math.atan2(Math.sin(blow - W.blow), Math.cos(blow - W.blow))) > .3 || W.key !== W.g + "|" + W.wind) { W.blow = blow; W.key = W.g + "|" + W.wind; this.spectrum(v); }
  },
  spectrum(v) {
    const gl = v.gl, W = v.water, n = W.n, g = W.g, U = Math.max(W.wind, .5), km = 370 * Math.sqrt(g / 9.81), om = k => Math.sqrt(g * k * (1 + (k / km) ** 2)); let seed = 1234567 + (v.g.seed % 100003 | 0); const rnd = () => { seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
    // Elfouhaily et al. 1997, waves in balance with the wind; gravity enters through the dispersion.
    const O = .84, kp = g * (O / U) ** 2, cp = om(kp) / kp, z0 = 3.7e-5 * U * U / g * (U / cp) ** .9, us = .41 * U / Math.log(10 / z0), cm = Math.sqrt(2 * g / km), am = .01 * Math.max(.05, us < cm ? 1 + Math.log(us / cm) : 1 + 3 * Math.log(us / cm)), sg = .08 * (1 + 4 / O ** 3);
    const curve = k => { const c = om(k) / k, l = Math.exp(-1.25 * (kp / k) ** 2), r = Math.sqrt(k / kp) - 1, low = .5 * .006 * Math.sqrt(O) * cp / c * l * Math.pow(1.7, Math.exp(-r * r / (2 * sg * sg))) * Math.exp(-O / Math.sqrt(10) * r), high = .5 * am * cm / c * Math.exp(-.25 * (k / km - 1) ** 2) * l; return [low + high, Math.tanh(Math.LN2 / 4 + 4 * (c / cp) ** 2.5 + .13 * us / cm * (cm / c) ** 2.5)]; };
    const ks = kp * .36, sw = W.blow + .75, rms = U * U / g * .035, wide = ks * .16, dir = (x, m) => Math.cos(clamp(Math.atan2(Math.sin(x), Math.cos(x)) * m, -Math.PI / 2, Math.PI / 2)) ** 2;   // a swell from a wind far away: long, even, from another side
    const S = (kx, ky) => { const k = Math.hypot(kx, ky), f = Math.atan2(ky, kx) - W.blow, [B, D] = curve(k), c = Math.cos(f); return B * (1 + D * Math.cos(2 * f)) / (TAU * k ** 4) * (1 + clamp(c * 1.6, -.94, .94)) + rms * rms * Math.exp(-(((k - ks) / wide) ** 2) / 2) / (wide * 2.5066 * ks) * dir(Math.atan2(ky, kx) - sw, 4) * 4 / Math.PI * 2 / 2; };
    const cut = i => TAU / LONG[i] * n * (i === 0 ? .25 : .21), edge = [0, cut(0), cut(1), cut(2), cut(3), 1e9], h = new Float32Array(n * n * BANDS * 4), one = new Float32Array(n * n * 2); W.varH = 0;
    for (let b = 0; b < BANDS; b++) {
      const d = TAU / LONG[b], c = Math.cos(TURN[b]), s = Math.sin(TURN[b]);
      for (let y = 0, j = 0; y < n; y++) for (let x = 0; x < n; x++, j += 2) { const X = (x < n / 2 ? x : x - n) * d, Y = (y < n / 2 ? y : y - n) * d, k = Math.hypot(X, Y), r = Math.sqrt(-2 * Math.log(1 - rnd() * .9999)), t = TAU * rnd(); let a = 0; if (k > edge[b] && k <= edge[b + 1] && x !== n / 2 && y !== n / 2) { const p = S(c * X - s * Y, s * X + c * Y) * d * d; a = Math.sqrt(p) / 2; W.varH += p; } one[j] = a * r * Math.cos(t); one[j + 1] = a * r * Math.sin(t); }
      for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const j = (y * n + x) * 2, m = (((n - y) % n) * n + (n - x) % n) * 2, o = (y * n * BANDS + b * n + x) * 4; h[o] = one[j]; h[o + 1] = one[j + 1]; h[o + 2] = one[m]; h[o + 3] = -one[m + 1]; }
    }
    gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D, W.h0); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, n * BANDS, n, gl.RGBA, gl.FLOAT, h);
    // Slopes of the waves shorter than the last band: always roughness.
    let rest = 0; const top = TAU / LONG[BANDS - 1] * n / 2; for (let k = top; k < 4000; k *= 1.03) rest += curve(k)[0] / k * k * .03 / 2; W.rest = rest; W.km = km; W.time = null; W.age = 0;
  },
  // One moment of the sea.
  run(v, t, dt) {
    const gl = v.gl, W = v.water, n = W.n, lens = LONG, draw = () => gl.drawArrays(gl.TRIANGLES, 0, 3);
    this.quad(v, W.steps[0].f, n * BANDS, n); let u = v.use("waterMoment").u; v.tex("uH0", W.h0); v.f("uT", t % LOOP); v.f("uG", W.g); v.f("uKm", W.km); gl.uniform1i(u.uN, n); gl.uniform1fv(u.uLen, lens); gl.uniform2fv(u.uRot, TURN.flatMap(a => [Math.cos(a), Math.sin(a)])); draw();
    let a = 0; u = v.use("waterStep").u; gl.uniform1i(u.uN, n); for (let down = 0; down < 2; down++) for (let half = 1; half < n; half *= 2) { gl.bindFramebuffer(gl.FRAMEBUFFER, W.steps[1 - a].f); v.tex("uA", W.steps[a].t[0]); v.tex("uB", W.steps[a].t[1]); gl.uniform1i(u.uHalf, half); gl.uniform1i(u.uDown, down); draw(); a = 1 - a; }
    const old = W.flip; W.flip = 1 - W.flip; u = v.use("waterBand").u; v.tex("uA", W.steps[a].t[0]); v.tex("uB", W.steps[a].t[1]); v.tex("uOld", W.move[old], gl.TEXTURE_2D_ARRAY); gl.uniform1i(u.uN, n); v.f("uDt", dt); gl.viewport(0, 0, n, n);
    for (let i = 0; i < BANDS; i++) { gl.bindFramebuffer(gl.FRAMEBUFFER, W.bands[W.flip][i]); gl.uniform1i(u.uBand, i); v.f("uFold", [.62, .50, .38, -9, -9][i]); draw(); }
    gl.activeTexture(gl.TEXTURE0 + 15); for (const x of [W.move[W.flip], W.slope]) { gl.bindTexture(gl.TEXTURE_2D_ARRAY, x); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); } gl.bindTexture(gl.TEXTURE_2D_ARRAY, null);
  },
  // Before a frame, when the camera stands: the waves of this moment, the sky they mirror.
  begin(v) {
    const W = v.water; if (!W || !W.on) return; const gl = v.gl; this.settle(v);
    const calm = v.calm.matches, t = v.time, first = W.time === null; if (first || v.altitude < 7e4 && (!calm || v.instant) && t !== W.time) { if (first || v.instant && W.age < 3) { for (let i = 8; i > 0; i--) this.run(v, t - i * .22, .22); W.age++; } this.run(v, t, clamp(t - (first ? t : W.time), 0, .25)); W.time = t; }
    const mu = dot(unit(v.eye), v.sunDir), key = mu.toFixed(4) + "|" + Math.round(Math.log2(v.altitude + 50) * 8); if (W.skyKey !== key || W.skyOf !== v.g) { W.skyKey = key; W.skyOf = v.g; this.quad(v, W.skyF, 64, 32); v.use("waterSky"); v.air(); v.f("uMu", mu); v.f("uAlt", Math.min(v.altitude, 3000) + 2); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D, W.sky); gl.generateMipmap(gl.TEXTURE_2D); gl.bindTexture(gl.TEXTURE_2D, null); }
  },
  // Uniforms of WAVES for the program in use.
  waves(v) {
    const W = v.water, gl = v.gl, u = v.cur.u; if (!u.uWR) return; const e = dot(v.eye, W.E), n = dot(v.eye, W.N), o = [], r = []; LONG.forEach((l, i) => { const c = Math.cos(TURN[i]), s = Math.sin(TURN[i]), a = (c * e + s * n) / l, b = (c * n - s * e) / l; o.push(a - Math.floor(a), b - Math.floor(b)); r.push(c / l, s / l, W.n / l, SHOAL[i]); });
    v.tex("uWD", W.move[W.flip], gl.TEXTURE_2D_ARRAY); v.tex("uWS", W.slope, gl.TEXTURE_2D_ARRAY); v.v3("uWE", W.E); v.v3("uWN", W.N); if (u.uWO) gl.uniform2fv(u.uWO, o); gl.uniform4fv(u.uWR, r); { const at = [], cell = []; for (const [x, y] of WIDE) { const a = e / x, b = n / y; cell.push(Math.floor(a), Math.floor(b)); at.push(a - Math.floor(a), b - Math.floor(b)); } at[12] = e - Math.floor(e / 12) * 12; at[13] = n - Math.floor(n / 12) * 12; if (u.uWAt) gl.uniform2fv(u.uWAt, at); if (u.uWCell) gl.uniform2iv(u.uWCell, cell); } v.f("uWT", W.time % LOOP); v.f("uWG", W.g); v.f("uWOn", W.wind > 0 ? 1 : 0); v.f("uWRest", W.rest); v.f("uWBeach", .017);
  },
  bind(v, stage) { const W = v.water; if (stage === "waves" || stage === "mesh" && W.on) { this.waves(v); v.v3("uClearK", CLEAR); } },
  tile(v, t) { if (v.cur === v.programs.mesh) this.bed(v, t); },
  bed(v, t) { const b = v.water.on && t.bed; v.f("uBed", b ? 1 : 0); v.tex("uTB", b || v.water.none || (v.water.none = v.texture(1, 1, v.gl.RG16F, 0, 0, null, {}))); const p = t.parent && t.parent.bed || b; v.tex("uPB", p || v.water.none); },
  // A new tile near the sea keeps its bed and learns how deep it lies.
  baked(v, t) {
    const W = v.water, gl = v.gl, p = t.parent; t.low = undefined; t.top = undefined; if (!W.on || p && p.low !== undefined && p.tex && p.low > 6 + p.texel * .4) { t.low = 1e9; return; }
    t.bed = (W.free = W.free || []).pop() || v.texture(v.parts.TEX, v.parts.TEX, gl.getExtension("OES_texture_float_linear") ? gl.RG32F : gl.RG16F, 0, 0, null, {}); this.quad(v, W.bedF, v.parts.TEX, v.parts.TEX); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t.bed, 0); v.use("waterBed"); v.tex("uH", v.scratch[0]); gl.drawArrays(gl.TRIANGLES, 0, 3);
    this.quad(v, W.oneF, 1, 1); gl.clearColor(6e4, 6e4, 6e4, 0); gl.clear(gl.COLOR_BUFFER_BIT); gl.enable(gl.BLEND); gl.blendEquation(gl.MIN); v.use("waterRange"); v.tex("uH", v.scratch[0]); v.tex("uA", v.scratch[1]); gl.drawArrays(gl.POINTS, 0, 87 * 87); gl.blendEquation(gl.FUNC_ADD); gl.disable(gl.BLEND);
    const bed = t.bed, got = a => { if (t.bed !== bed) return; t.low = a[0]; t.top = -a[1]; t.ice = -a[2]; if (t.low > 1 + t.texel * .15) { W.free.push(t.bed); t.bed = null; } }; if (v.instant || v.o.manual) { const a = new Float32Array(4); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, a); got(a); } else v.later(got);
  },
  // Open sea over a deep bed is the same everywhere: the parts of such a tile need no pictures of their own.
  lend(v, t) {
    const p = t.parent, W = v.water; if (!W || !W.on || !p || t.level < 6 || !(p.top < -1000) || p.ice > .012) return null; const gl = v.gl;
    if (!W.open) { const N = v.parts.TEX, fill = (inner, c, near) => { const x = v.texture(N, N, inner, 0, 0, null, { nearest: near }), f = v.target([x]); gl.viewport(0, 0, N, N); gl.clearColor(...c); gl.clear(gl.COLOR_BUFFER_BIT); gl.deleteFramebuffer(f); return x; }; W.open = [fill(gl.R32F, [0, 0, 0, 0], true), fill(gl.RGB10_A2, [.5, 1, .5, 0], false), fill(gl.RGBA8, [.05, .12, .16, 0], false), fill(gl.R8, [0, 0, 0, 0], true)]; W.deep = fill(gl.RG16F, [-4000, -4000, 0, 0], false); }
    t.bed = W.deep; t.low = t.top = -4000; t.ice = 0; t.h0 = 0; t.hr = Math.min(t.rad * t.rad / v.R, 3000) + 12; t.texel = v.R * t.span / v.parts.INNER * .82; return W.open;
  },
  forget(v, t) { if (t.bed === v.water.deep) t.bed = null; if (t.bed) { const W = v.water; if ((W.free = W.free || []).length < 40) W.free.push(t.bed); else v.gl.deleteTexture(t.bed); t.bed = null; } },
  // A tile so deep that no light comes back from its bed: only the water is drawn.
  hidden(v, t) { return v.water.on && t.bed && t.top !== undefined && t.top < -95 && !(t.parent && t.fadeing); },
  // How the sea stands at the camera, metres; it rides on the waves.
  height(v) {
    const W = v.water; if (!W || !W.on || !W.wind || W.time === null || W.time === undefined || !W.E || v.altitude > 80 || !(v.bedAt < 0)) { if (W) W.here = null; return 0; }
    const gl = v.gl, now = v.time, ask = () => { this.quad(v, W.pointF, 1, 1); v.use("waterHere"); this.waves(v); v.f("uDepth", -v.bedAt); gl.drawArrays(gl.TRIANGLES, 0, 3); }, s = W.here = W.here || { a: 0, b: 0, ta: now, tb: now, busy: false, first: true };
    if (v.instant || v.o.manual) { ask(); const a = new Float32Array(4); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, a); return a[0] * smooth(80, 25, v.altitude); }
    if (!s.busy) { s.busy = true; ask(); const at = W.time; v.later(a => { s.busy = false; if (W.here !== s) return; s.a = s.first ? a[0] : s.b; s.ta = s.tb; s.b = a[0]; s.tb = at; s.first = false; }); }
    const k = s.tb > s.ta ? clamp((now - s.tb) / (s.tb - s.ta), 0, 2.5) : 0, goal = s.b + clamp((s.b - s.a) * k, -.12, .12); W.up = W.up === undefined ? goal : W.up + (goal - W.up) * .5; return W.up * smooth(80, 25, v.altitude);
  },
  // The surface itself, over the finished ground.
  over(v, list) {
    const W = v.water, gl = v.gl; if (!W.on) return; const wet = list.filter(t => t.bed && !(t.low > 1.2)); if (!wet.length) return; const near = v.altitude < 12000 && wet.some(t => !(t.top < -90) && t.d < 3000);
    if (near) { if (!W.copyF || W.cw !== v.w || W.ch !== v.h) { if (W.copyF) { gl.deleteFramebuffer(W.copyF); gl.deleteTexture(W.copyC); gl.deleteTexture(W.copyD); } W.cw = v.w; W.ch = v.h; W.copyC = v.texture(v.w, v.h, gl.RGBA16F, 0, 0, null, {}); W.copyD = v.texture(v.w, v.h, gl.DEPTH_COMPONENT32F, 0, 0, null, { nearest: true }); W.copyF = v.target([W.copyC], W.copyD); }
      gl.bindFramebuffer(gl.READ_FRAMEBUFFER, v.sceneF); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, W.copyF); gl.blitFramebuffer(0, 0, v.w, v.h, 0, 0, v.w, v.h, gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT, gl.NEAREST); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, v.sceneF); gl.viewport(0, 0, v.w, v.h); gl.enable(gl.DEPTH_TEST); gl.enable(gl.BLEND); gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ONE, gl.ONE); v.use("water"); v.light(); this.waves(v); v.v3("uClearK", CLEAR);
    W.black = W.black || v.texture(1, 1, gl.R32F, 0, 0, null, { nearest: true }); v.tex("uScene", near ? W.copyC : W.black); v.tex("uSceneD", near ? W.copyD : W.black); v.tex("uSkyV", W.sky); v.tex("uFoamT", W.foam); v.f("uNearBed", near ? 1 : 0); v.m4("uVPw", v.VP); v.m4("uInv", v.inv); v.f("uRes", v.w, v.h);
    v.drawTiles(wet, v.VP, v.K, "water", t => { this.bed(v, t); v.f("uLevel", v.levelAt(t)); v.f("uSkirt", Math.min(t.size * .02, 200)); }); gl.disable(gl.BLEND);
  },
};
const CLEAR = [.34, .055, .022];                      // clear water absorbs red first, 1/m
layer.surface = P => { const c = s => s.replace(/INNER_/g, P.INNER + ".").replace(/EDGE_/g, P.EDGE + ".").replace(/TEX_/g, P.TEX + "."); return { head: WAVES + c(SURFACE_HEAD), sea: c(SURFACE) }; };
layer.glsl["mesh.head"] = WAVES + GROUND_HEAD + `\nconst float LONG_[${BANDS}]=float[${BANDS}](${LONG.map(v => v.toFixed(3)).join()});`;
layer.glsl["mesh.surface"] = GROUND;
(window.GenesisLayers = window.GenesisLayers || {}).water = layer;
})();
