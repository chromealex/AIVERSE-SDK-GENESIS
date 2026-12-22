// What a planet nobody has seen may look like from space, drawn by the engine from the numbers of the model
// (examples/catalog/view.js, look()): gas with its bands and storms, or solid ground with sea, ice, craters, lava, clouds and air.
// Nothing here is a map: the pattern comes from a seed. Premultiplied, already through a tone curve, for a transparent picture.
#pragma once

namespace genesis::world {

/// Block U0 of kLookGlsl, as the page writes it: 15 vectors.
struct Look {
    float view[4];      // radius / half size, turn in radians, seed, size of a pixel (the picture is 2 wide)
    float kind[4];      // 0 gas, 1 solid, 2 unknown; octaves of the noise
    float star[4], sun[4], c0[4], c1[4], c2[4], c3[4], air[4], cloud[4], glow[4];
    float gas[4];       // bands, turbulence, contrast, haze
    float land[4];      // sea share, craters, molten share, relief
    float heat[4];      // mean, warmest, coldest (C), tidally locked
    float sky[4];       // clouds, air, own light, ice possible
};
static_assert(sizeof(Look)==15*4*sizeof(float));

/// Fragment shader for Program (Volume.h): one planet in the viewport.
inline constexpr const char* kLookGlsl=R"(
layout(std140) uniform U0 { vec4 uView,uKind,uStar,uSun,uC0,uC1,uC2,uC3,uAir,uCloud,uGlow,uGas,uLand,uHeat,uSky; };
#define fill uView.x
#define turn uView.y
#define seed uView.z
#define px uView.w
#define kind int(uKind.x+.5)
#define oct int(uKind.y+.5)
#define star uStar.rgb
#define sun uSun.xyz
#define c0 uC0.rgb
#define c1 uC1.rgb
#define c2 uC2.rgb
#define c3 uC3.rgb
#define airCol uAir.rgb
#define cloudCol uCloud.rgb
#define glowCol uGlow.rgb
#define gas uGas
#define land uLand
#define heat uHeat
#define sky uSky
in vec2 vUv; layout(location=0) out vec4 frag;
uint h3(ivec3 p){uvec3 v=uvec3(p)*uvec3(1664525u,1013904223u,2654435769u)+uint(seed*7919.);v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;v^=v>>16u;v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;return v.x^v.z;}
float h(ivec3 p){return float(h3(p)>>8u)/16777215.;}
float n(vec3 p){ivec3 i=ivec3(floor(p));vec3 f=fract(p);f=f*f*f*(f*(f*6.-15.)+10.);
  return mix(mix(mix(h(i),h(i+ivec3(1,0,0)),f.x),mix(h(i+ivec3(0,1,0)),h(i+ivec3(1,1,0)),f.x),f.y),
             mix(mix(h(i+ivec3(0,0,1)),h(i+ivec3(1,0,1)),f.x),mix(h(i+ivec3(0,1,1)),h(i+ivec3(1,1,1)),f.x),f.y),f.z)*2.-1.;}
const mat3 R=mat3(.0,.8,.6,-.8,.36,-.48,-.6,-.48,.64);
float fbm(vec3 p,int k){float s=0.,a=.5;for(int i=0;i<k;i++){s+=a*n(p);p=R*p*2.03+3.1;a*=.52;}return s;}
float ridge(vec3 p,int k){float s=0.,a=.5;for(int i=0;i<k;i++){float v=1.-abs(n(p));s+=a*v*v;p=R*p*2.1+1.7;a*=.5;}return s;}
vec2 crater(vec3 p,float size){                      // height and fresh ray brightness of bowls scattered over cells
  vec3 g=p*size;ivec3 b=ivec3(floor(g));float z=0.,ray=0.;
  for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int w=-1;w<=1;w++){ivec3 c=b+ivec3(x,y,w);uint k=h3(c+77);if((k&3u)==0u)continue;
    vec3 o=vec3(float(k&1023u),float((k>>10u)&1023u),float((k>>20u)&1023u))/1023.;vec3 at=vec3(c)+o;float on=abs(length(at)/size-1.)*size;if(on>.5)continue;
    float r=.16+.34*pow(o.x*o.y,.8),d=length(g-at)/r;if(d>1.9)continue;
    float bowl=d<1.?(d*d-1.)*.75:0.,rim=.38*exp(-pow((d-1.)/.2,2.));z+=(bowl+rim)*r;if((k&56u)==0u)ray+=smoothstep(1.9,.9,d)*.5;}
  return vec2(z/size,ray);}
float seaLevel(float s){return s<=0.?-9.:s>=1.?9.:.21*log(s/(1.-s))/1.35;}
float relief(vec3 p,int k){vec3 w=vec3(fbm(p*1.3+5.,3),fbm(p*1.3+11.,3),fbm(p*1.3+17.,3));float v=fbm(p*1.55+w*.85,k);return v+.22*ridge(p*3.1+w,max(k-3,2))*smoothstep(-.1,.35,v)-.06;}
vec3 spin(vec3 p,float a){float c=cos(a),s=sin(a);return vec3(c*p.x+s*p.z,p.y,-s*p.x+c*p.z);}
vec3 black(float t){                                 // colour of hot matter, 900..3500 K
  float x=clamp((t-900.)/2600.,0.,1.);return vec3(1.,mix(.16,.78,x),mix(.02,.5,x*x))*smoothstep(800.,1900.,t)*mix(.35,1.6,x);}
vec3 w0(){return vec3(.4,.2,.7);}
vec3 spinBack(vec3 g,float ct,float st){vec3 a=spin(g,-turn);return vec3(ct*a.x-st*a.y,st*a.x+ct*a.y,a.z);}
void main(){
  vec2 uv=vUv*2.-1.,s=uv/fill;float r2=dot(s,s),r=sqrt(r2),edge=px/fill;
  vec3 col=vec3(0);float alpha=0.;
  if(r<1.+edge){
    vec3 N=vec3(s,sqrt(max(0.,1.-min(r2,1.))));if(r2>1.)N=vec3(s/r,0.);
    float ct=.956,st=.292;vec3 T=vec3(ct*N.x+st*N.y,-st*N.x+ct*N.y,N.z),L=vec3(ct*sun.x+st*sun.y,-st*sun.x+ct*sun.y,sun.z);
    bool lock=heat.w>.5;vec3 P=spin(T,turn);
    float day=dot(N,sun),mu=N.z;vec3 nn=N;vec3 base;float gloss=0.,lava=0.,own=0.;
    if(kind==0){
      float tu=gas.y,lat=P.y;vec3 q=P*vec3(1.6,3.6,1.6);
      vec3 w=vec3(fbm(q+3.,4),fbm(q*1.7+9.,4),fbm(q+21.,3));
      float y=lat+tu*.085*w.x+tu*.03*w.y;
      float storms=0.;vec3 S=P;
      for(int i=0;i<4;i++){float a=h(ivec3(i,5,1))*6.283,b=(h(ivec3(i,7,2))-.5)*1.3,z=(.05+.13*h(ivec3(i,3,3)))*(i==0?1.2:.7);
        vec3 c=vec3(cos(b)*cos(a),sin(b),cos(b)*sin(a));vec3 d=P-c;d.y*=1.9;float e=length(d)/z;if(e<2.5){float k=exp(-e*e*1.1)*tu;storms+=k*(i%2==0?1.:-.7);float g=2.6*k;vec3 m=S-c;S=c+m*cos(g)+cross(c,m)*sin(g);y+=(S.y-P.y)*.6;}}
      float f=gas.x,b1=n(vec3(y*f,seed*.13,1.5)),b2=n(vec3(y*f*2.7,4.5,seed*.07)),b3=n(vec3(y*f*7.1,8.5,2.5));
      float band=b1*.62+b2*.32+b3*.16;
      vec3 str=S*vec3(3.,1.,3.);str.y=y*34.;float fine=fbm(str+w*1.6*tu,oct>5?6:4);
      float curl=fbm(S*vec3(7.,17.,7.)+w*3.1,oct>5?6:4);
      float v=.5+gas.z*(band*.95+fine*.34*(.4+tu)+curl*.24*tu);
      base=v<.5?mix(c0,c1,smoothstep(.05,.5,v)):mix(c1,c2,smoothstep(.5,.95,v));
      base=mix(base,c3,clamp(abs(storms)*.75+smoothstep(.62,.95,abs(lat))*.45,0.,1.)*gas.z);
      base*=1.+.16*gas.z*curl;
      base=mix(base,(c1+c2)*.5,gas.w*.7);
      own=.55+.45*band*gas.z-.25*max(curl,0.);
    }else if(kind==1){
      float H=relief(P,oct)*(1.-.45*land.y),lvl=seaLevel(land.x),z=H;vec2 cr=vec2(0);
      if(land.y>0.){cr=crater(P,3.1)*vec2(1.,1.);cr+=crater(P.zxy,7.3)*vec2(1.,.8);if(oct>5){cr+=crater(P.yzx,17.)*vec2(1.1,.5);cr.x+=crater(P,39.).x*1.2;}}
      z+=cr.x*land.y*2.4;
      vec3 e1=normalize(cross(P,vec3(.13,1.,.21))),e2=cross(P,e1);float ep=oct>5?.004:.014;
      float hx=relief(P+e1*ep,oct)*(1.-.45*land.y),hy=relief(P+e2*ep,oct)*(1.-.45*land.y);
      if(land.y>0.){hx+=(crater(P+e1*ep,3.1).x+crater((P+e1*ep).zxy,7.3).x+(oct>5?crater((P+e1*ep).yzx,17.).x*1.1+crater(P+e1*ep,39.).x*1.2:0.))*land.y*2.4;
        hy+=(crater(P+e2*ep,3.1).x+crater((P+e2*ep).zxy,7.3).x+(oct>5?crater((P+e2*ep).yzx,17.).x*1.1+crater(P+e2*ep,39.).x*1.2:0.))*land.y*2.4;}
      vec3 g=(e1*(hx-z)+e2*(hy-z))/ep;
      bool sea=H<lvl;float up=clamp((H-max(lvl,-.5))*1.6,0.,1.);
      // warmth of this place: from the point under the star on a locked planet, from the equator otherwise
      float lit=dot(T,L),place=lock?mix(heat.z,heat.y,smoothstep(-.15,1.,lit)):mix(heat.y,2.*heat.x-heat.y,pow(abs(P.y),1.6)*1.15);
      place+=9.*fbm(P*5.+31.,4)-(sea?0.:26.*up);
      float tone=fbm(P*4.3+40.,min(oct,5));
      vec3 ground=mix(c0,c1,smoothstep(-.35,.4,tone+.6*(H-lvl)*step(-8.,lvl)));
      ground=mix(ground,c2,smoothstep(.12,.5,H+.25*tone)*.75);ground*=1.+.35*fbm(P*17.,oct>5?5:3);ground*=1.+cr.y*.5*land.y;
      float ice=sky.w*smoothstep(1.5,-5.,place);
      if(sea){float deep=smoothstep(0.,.35,lvl-H);base=mix(c3*2.1+vec3(.0,.02,.02),c3,deep);gloss=1.-ice;g*=.0;}
      else base=ground;
      vec3 white=vec3(.86,.91,.96)*(1.-.14*max(0.,fbm(P*7.+3.,4)+.1))*mix(vec3(1),vec3(.74,.86,.95),smoothstep(.55,.8,ridge(P*6.+w0(),4))*.75);
      base=mix(base,white,ice);
      nn=normalize(N-spinBack(g,ct,st)*land.w*(sea&&ice<.5?0.:mix(1.,.45,ice)));
      if(land.z>0.){float v=ridge(P*3.4+fbm(P*2.,3)*.8,oct),hot=lock?smoothstep(-.25,.75,lit):.75;lava=smoothstep(1.02-.75*land.z*hot,1.25-.75*land.z*hot,v+.35*(.5-up));base=mix(base,c0*.4,lava*.7);float skin=ridge(P*9.+fbm(P*6.,3)*1.2,min(oct,6));lava*=mix(.10,1.25,smoothstep(.42,.95,skin))*(.55+.45*hot);}
      // clouds, their shadow and their own relief
      if(sky.x>0.){vec3 w=vec3(fbm(P*2.1+51.,4),fbm(P*2.1+57.,4),fbm(P*2.1+63.,3));vec3 cp=P*vec3(2.1,3.2,2.1)+w*1.5;
        float d=fbm(cp,oct)+.16*sin(P.y*9.+w.x*3.)+(lock?.5*(lit-.45)*min(1.,sky.x*2.):0.),cut=mix(.42,-.62,sky.x),k=smoothstep(cut,cut+.34,d);
        if(sky.x>.985){float m=fbm(P*vec3(1.4,4.6,1.4)+w*2.2,oct);base=cloudCol*(.9+.22*m);nn=N;gloss=0.;}
        else{float sh=smoothstep(cut,cut+.34,fbm(cp+vec3(.10,.07,.0),4)+.16*sin(P.y*9.+w.x*3.)+(lock?.5*(lit-.45)*min(1.,sky.x*2.):0.));base*=1.-.35*sh*(1.-k);base=mix(base,cloudCol*(.86+.16*d),k*.94);nn=normalize(mix(nn,N,k));gloss*=1.-k;lava*=1.-k*.8;}}
    }else base=c1*(1.+.05*fbm(P*3.,4));
    float dl=dot(nn,sun),soft=.02+.10*sky.y,lam=smoothstep(-soft,1.,dl)*max(0.,mix(dl,.5+.5*dl,sky.y*.12))*smoothstep(-soft*1.4,soft*2.,day);
    lam=kind==0?pow(max(0.,day*.94+.06),.86)*mix(1.,.55+.45*mu,.75):lam;
    col=base*star*lam*1.75;
    vec3 Hh=normalize(sun+vec3(0,0,1));if(gloss>0.)col+=star*gloss*(.75*pow(max(0.,dot(N,Hh)),190.)+.12*pow(max(0.,dot(N,Hh)),22.))*smoothstep(0.,.2,day);
    float rim=pow(1.-mu,3.2);col=mix(col,airCol*star*max(0.,day*.85+.2)*1.35,sky.y*(.10+.80*rim)*smoothstep(-.25,.25,day));
    float side=lock?mix(.16,1.,smoothstep(-.7,.7,day)):.8;col+=glowCol*lava*1.35+glowCol*side*(kind==0?sky.z*max(0.,own)*(.35+.65*mu):sky.z*.12*(1.-lava));
    alpha=smoothstep(1.+edge,1.-edge,r);col*=alpha;
  }
  if(r>1.-edge&&sky.y>0.){float w=.016+.03*sky.y,a=exp(-(max(r,1.)-1.)/w)*sky.y*smoothstep(1.28,1.05,r)*smoothstep(-.35,.45,dot(normalize(s),sun.xy)*1.05+.06);vec3 c=airCol*star*a*.85;col+=c*(1.-alpha);alpha=max(alpha,a*.8*(1.-alpha)+alpha);}
  col=col*(1.+col*.10)/(1.+col*.42);col=pow(max(col,0.),vec3(1./2.2));
  col+=(h(ivec3(gl_FragCoord.xy,9))-.5)/255.;frag=vec4(clamp(col,0.,1.)*1.,clamp(alpha,0.,1.));frag.rgb=min(frag.rgb,vec3(max(frag.a,.001)));
}
)";

} // namespace genesis::world
