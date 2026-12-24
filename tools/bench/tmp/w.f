#version 300 es
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp samplerCube;
#define AIVERSE_HDR 0
#define AIVERSE_V3 vec3
#define AIVERSE_V4 vec4
#define AIVERSE_FN

AIVERSE_FN AIVERSE_V3 rtsSrgbDecode(AIVERSE_V3 c) {
    c = max(c, AIVERSE_V3(0.0));
    AIVERSE_V3 lo = c / 12.92;
    AIVERSE_V3 hi = pow((c + 0.055) / 1.055, AIVERSE_V3(2.4));
    return AIVERSE_V3(c.r <= 0.04045 ? lo.r : hi.r, c.g <= 0.04045 ? lo.g : hi.g, c.b <= 0.04045 ? lo.b : hi.b);
}
AIVERSE_FN AIVERSE_V3 rtsSrgbEncode(AIVERSE_V3 c) {
    c = max(c, AIVERSE_V3(0.0));
    AIVERSE_V3 lo = c * 12.92;
    AIVERSE_V3 hi = 1.055 * pow(c, AIVERSE_V3(1.0 / 2.4)) - 0.055;
    return AIVERSE_V3(c.r <= 0.0031308 ? lo.r : hi.r, c.g <= 0.0031308 ? lo.g : hi.g, c.b <= 0.0031308 ? lo.b : hi.b);
}
AIVERSE_FN AIVERSE_V3 rtsDecodeScene(AIVERSE_V3 c) {
#if AIVERSE_HDR
    return rtsSrgbDecode(c);
#else
    return c * c;
#endif
}
AIVERSE_FN AIVERSE_V3 rtsEncodeScene(AIVERSE_V3 c) {
#if AIVERSE_HDR
    return max(c, AIVERSE_V3(0.0));
#else
    return sqrt(c);
#endif
}
AIVERSE_FN AIVERSE_V3 rtsToneScene(AIVERSE_V3 c, bool tonemap) {
#if AIVERSE_HDR
    return max(c, AIVERSE_V3(0.0));
#else
    return tonemap ? clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0) : clamp(c, 0.0, 1.0);
#endif
}
// Display-authored sprites/overlays: decode RGB, keep coverage linear.
AIVERSE_FN AIVERSE_V4 rtsDisplay(AIVERSE_V4 c) {
#if AIVERSE_HDR
    return AIVERSE_V4(rtsSrgbDecode(c.rgb), c.a);
#else
    return c;
#endif
}

layout(std140) uniform U1 {
  vec4 cEye;       // the eye from the centre, height above the radius
  vec4 cDeck;      // bottom, top, optical depth against Earth's, thickness against 12 km
  vec4 cGale;      // wind at the clouds, circulation cells in a hemisphere (0: locked), seconds since the whole planet was drawn, radius
  vec4 cBlow;      // for how long the wind has carried two generations of clouds and how much of each is seen
  vec4 cSheet[3];  // middle and axes of the squares around the eye; are they drawn, seconds since
  vec4 cWide;      // half widths of the squares; while drawing: half width of this one or minus the pixel of the planet's, detail
  vec4 cAt[6];     // the eye in the boxes of noise
  vec4 cGone;      // how far fair and foul weather has gone round in the middle latitudes and near the equator, its change; is the ground told by the sphere
  vec4 cMore;      // towards the star; is the air itself so thick that nothing shows through it
  vec4 cStorm[20]; // by twos: middle of a storm and its radius; how grown, how fast it turns, its angle, its sense
  vec4 cWish;      // middle of a place whose weather somebody has chosen, its radius
  vec4 cWant;      // the cloud wanted there: amount, height of the tops, how much of that, how torn
  vec4 cGyre;      // a hurricane, the first of the storms: how grown, radius of its eye in radii of the planet
  vec4 cFlash;     // lightning in a cloud: metres from the eye, strength
  vec4 cDust;      // light a bit of cloud sends on, against one of water; is it sand
};

vec2 mapUv(vec3 n){ return vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265); }
float galeAt(float y){ if(cGale.y<=0.) return cGale.x*(1.-y*y); float v=-sin(asin(clamp(y,-1.,1.))*2.*sign(y)*cGale.y); return cGale.x*v*(v>0.?1.2:.6); }
// Where the air that is at n now was s seconds ago: along the belt of its latitude, and round the storms.
vec3 spun(vec3 n,vec3 c,float a){ float q=cos(a); return n*q+cross(c,n)*sin(a)+c*dot(c,n)*(1.-q); }
vec3 belt(vec3 n,float s){ float a=galeAt(n.y)*s/cGale.w, q=cos(a), p=sin(a); return vec3(n.x*q-n.z*p,n.y,n.z*q+n.x*p); }
vec3 drift(vec3 n,float s){ for(int k=0;k<20;k+=2){ vec4 c=cStorm[k], e=cStorm[k+1]; vec3 v=n-c.xyz; float r=dot(v,v)/(c.w*c.w); if(e.x>0.&&r<3.61) n=spun(n,c.xyz,-e.y*s*(1.-smoothstep(.5,1.9,sqrt(r)))); } return belt(n,s); }
// A storm turns as one piece and gives way at its rim to the air around: turning its rings at speeds of their own would wind
// them into the grooves of a record in a day. The place n in the storm above it, and how much of the storm there is (w).
vec4 stormy(vec3 n){ vec4 o=vec4(n,0.); float best=0., next=0.; for(int k=0;k<20;k+=2){ vec4 c=cStorm[k], e=cStorm[k+1]; vec3 v=n-c.xyz; float r=dot(v,v)/(c.w*c.w); if(e.x<=0.||r>2.9) continue; r=sqrt(r);
    float w=min(e.x*2.,1.)*(1.-smoothstep(.7,1.7,r)), f=1.-r/1.9; if(w>best){ next=best; best=w; o.xyz=spun(n,c.xyz,-e.z-e.w*1.7*f*f); } else next=max(next,w); }
  o.w=best-next; return o; }
// Amount -1..2 and height 0..1 in four bytes. High and low byte are both linear in the number, so filtering keeps it exact.
vec4 weatherPut(vec2 w){ vec2 v=clamp(vec2((w.x+1.)/3.,w.y),0.,.99999)*255., h=floor(v); return vec4(h.x/255.,v.x-h.x,h.y/255.,v.y-h.y); }
vec2 weatherGet(vec4 c){ return vec2((c.x+c.y/255.)*3.-1.,c.z+c.w/255.); }
// Height of the top as a share of the layer and optical depth of the whole column: thin sheets let the ground through, towers do not.
float cloudTop(vec2 w){ return w.x<=0.?0.:max(w.y,.05)*(1.-exp(-1.7*pow(w.x,.75))); }
float cloudDepth(vec2 w){ float x=clamp(w.x*1.1,0.,1.); return cDeck.z*(x*1.2+x*x*mix(15.,70.,w.y)); }
#define uCloud tex0
#define uFluff tex1
uniform sampler2D tex0; uniform highp sampler3D tex1;

in vec2 vUv; layout(location=0) out vec4 o;
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec2 smoothCover(vec3 n,int l){ float m=float(l); vec2 z=vec2(textureSize(uCloud,l)), u=mapUv(n)*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w), hx=vec2(x.y/gx.x-.5,x.w/gx.y+1.5), hy=vec2(y.y/gy.x-.5,y.w/gy.y+1.5);
  vec4 c=vec4(b+vec2(hx.x,hy.x),b+vec2(hx.y,hy.y)); vec4 t=vec4((c.xy)/z,(c.zw)/z); return (textureLod(uCloud,t.xy,m).rb*gx.x+textureLod(uCloud,t.zy,m).rb*gx.y)*gy.x+(textureLod(uCloud,t.xw,m).rb*gx.x+textureLod(uCloud,t.zw,m).rb*gx.y)*gy.y; }
void torn(vec3 q,vec3 up1,float old,float foot,float much,inout float e,inout float up,inout float lost){ float s=1.7e6, a=.5; const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); lost=0.;
  for(int k=0;k<8;k++){ float w=smoothstep(1.2,4.,s*.125/foot); lost+=a*(1.-w); if(w<=0.){ a*=.66; continue; } vec2 v=textureLod(uFluff,q/s+up1*old*pow(s/1.7e6,-.67),0.).rg-.5; e+=much*a*w*(k<3?.3:1.)*mix(v.g*1.5,v.r*.75+v.g*1.1,smoothstep(1.,4.,float(k))); up+=much*w*v.g*(k<3?.35:.7); q=M*(q+vec3(v.g,-v.r,v.g*.6)*s*(k<1?.055:.022)); up1=M*up1; s*=.46; a*=.66; } }
float passing(vec3 n,float a,float other){ float q=cos(a), p=sin(a); return textureLod(uFluff,vec3(n.x*q-n.z*p,n.y,n.z*q+n.x*p)*.62+vec3(other,cGone.z,0.),0.).g; }
// The climate, coarse as a sea or a half of a continent, stays where it is; what stands out of it goes with the wind, and the
// noise is read ever higher over the ground, so that clouds grow and melt on their way.
vec2 weather(vec3 n,float foot){ float e=0., lost=0., up=0.; vec4 turn=stormy(n), m=vec4(cBlow.zw*(1.-turn.w),cBlow.zw*turn.w); m/=length(m); int l=int(max(log2(float(textureSize(uCloud,0).x)/12.),0.)); vec2 c=smoothCover(n,l);
  for(int j=0;j<4;j++) if(m[j]>.01){ int k=j&1; vec3 v=belt(j<2?n:turn.xyz,cBlow[k]), q=v*cGale.w; c+=m[j]*(smoothCover(v,0)-smoothCover(v,l)); float old=cBlow[k]*1.1e-6; if(k<1) torn(q,v,old,foot,m[j],e,up,lost); else torn(q.yzx+3.1e5,v.yzx,old,foot,m[j],e,up,lost); }
  float wet=smoothstep(.04,.22,c.x), foul=mix(passing(n,cGone.y,.3),passing(n,cGone.x,0.),smoothstep(.36,.60,abs(n.y)));
  c+=wet*(foul-.5)*vec2(.62,.3);
  for(int k=cGyre.x>0.?2:0;k<20;k+=2){ vec4 s=cStorm[k], g=cStorm[k+1]; vec3 d=n-s.xyz; float r=length(d)/s.w; if(g.x<=0.||r>1.9) continue;
    vec3 x=normalize(vec3(s.z,0.,-s.x)), y=cross(s.xyz,x); float h=atan(dot(d,y),dot(d,x))-g.z+g.w*2.3*log(r+.06)+e*.9, arm=.5+.32*cos(h)+.18*cos(2.*h+.8), rim=1.-smoothstep(.75,1.9,r), core=1.-smoothstep(.10,.34,r);
    c+=wet*g.x*rim*(vec2(.52,.45)*max(smoothstep(.42,.9,arm),core)-vec2(.20,.05)*(1.-core)*(1.-arm)); c.x-=wet*g.x*.8*(1.-smoothstep(.012,.05,r))*step(s.w,.1); }   // arms, the dry air between them, and an eye in the small strong ones
  float x=(c.x-.27)*1.25+e*1.25, w=.05+lost*.5; c.y=clamp(c.y*(1.+clamp(.85*up,-.5,.5)),0.,1.);
  if(cWant.z>0.){ float away=length(n-cWish.xyz)/cWish.w, k=cWant.z*(1.-smoothstep(.50,1.15,away-clamp(e*1.6,-.5,.5)*smoothstep(.12,.5,away))); x=mix(x,cWant.x+e*mix(cWant.w,1.5,smoothstep(.2,.8,away)),k); c.y=mix(c.y,clamp(cWant.y*(1.+clamp(.6*up,-.3,.3)-.45*smoothstep(.35,1.,away)),0.,1.),k); }   // its rim is torn by the same noise as every cloud, or it is a disc from orbit
  // A hurricane: a clear eye, a wall round it that opens upwards like a stadium, a thick shield, and bands of towers with dry air between them.
  if(cGyre.x>0.){ vec3 s=cStorm[0].xyz, d=n-s, X=normalize(vec3(s.z,0.,-s.x)), Y=cross(s,X); float r=length(d)/cGyre.y, G=cStorm[1].w; if(r<27.){ float h=atan(dot(d,Y),dot(d,X))-cStorm[1].z+G*2.7*log(r+.35), arm=.5+.5*cos(2.*h+e*1.5), thin=.5+.5*cos(5.*h+1.+e*3.);
    float wall=smoothstep(.90,1.16,r+e*.10), ridge=.5+.5*cos(9.*h-6.*log(r+.35)*G+e*5.), core=1.-smoothstep(4.5,11.,r+e*4.-arm*4.), b=max(smoothstep(.34,.80,arm*.62+thin*.38+e*.75),.85*smoothstep(.62,.95,thin+e*.9))*(1.-.6*smoothstep(12.,25.,r)), a=mix(mix(-.22,1.2,b)+e*1.4,1.6+e*.7,core), t=mix(mix(.16,.78,b)*(.8+.3*ridge),.78+.21*ridge,core)*mix(.50,1.,smoothstep(1.,2.1,r));
    a=mix(-.62+e*1.5+.18*smoothstep(.3,.8,r),a,wall); t=mix(.06,t,wall); float k=cGyre.x*(1.-smoothstep(20.,27.,r)); x=mix(x,a,k); c.y=mix(c.y,clamp(t*(1.+clamp(.35*up,-.2,.2)),0.,1.),k); } }
  return vec2(x>w?x:x<-w?x+w:(x+w)*(x+w)/(4.*w),c.y); }   // what is too fine to see still softens the edge
void main(){ vec3 n; float f;
  if(cWide.z>0.){ vec2 g=(vUv*2.-1.)*cWide.z/cGale.w; n=normalize(cSheet[0].xyz+cSheet[1].xyz*g.x+cSheet[2].xyz*g.y); f=cWide.z*cWide.w; } else { float a=(vUv.x-.5)*6.2831853, b=(.5-vUv.y)*3.14159265; n=vec3(cos(b)*cos(a),sin(b),-cos(b)*sin(a)); f=-cWide.z; }
  o=weatherPut(weather(n,f)); }
