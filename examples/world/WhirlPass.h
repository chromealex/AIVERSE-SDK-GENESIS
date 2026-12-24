#pragma once
// What stands over a whirlpool and what hangs under it (Whirl.h): the spray that goes round over its throat, and the bubbles it draws down into the deep.
// Two marches in the words of the sea, one for an eye in the air and one for an eye in the water; each is made when the eye first needs it.
#include "Sea.h"

namespace genesis::world {

class WhirlPass {
public:
    explicit WhirlPass(bool phone=false) : phone_(phone) {}
    /// After the sea, in the same pass. bed: metres of water at the place; under: the eye is in the water; white: what the eye calls white there. instant: for stills.
    void draw(gfx::Device& dev, const Sea& sea, const Frame& f, const Whirl& w, double bed, bool under, Vec white={1,1,1}) {
        if (!wants(f,w) || !sea.shown() || !noise_.ready()) return;
        const int n=sea.textures(); Program& p=under ? below_ : above_; bool& tried=under ? triedBelow_ : triedAbove_;
        if (!std::exchange(tried,true)) p.init(dev,under ? "whirl bubbles" : "whirl spray",{sea.optics()+"uniform highp sampler3D tex"+std::to_string(n)+";\n#define FLUFF tex"+std::to_string(n)+"\n#define STEPS "+(phone_ ? "14" : "40")+"\n"+(under ? "#define UNDER\n" : "")+kBlock+kMarch,n+1,4,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (!p.valid()) return;
        struct { float4 much, white; } u{{float(std::max(bed,1.)),float(std::clamp(w.pool.pit()/w.pool.place().core*2.2,0.,1.)),0,0},pack(white)};
        p.use(dev); sea.bind(dev,f); dev.setTexture(n,noise_.body()); dev.setUniforms(3,&u,sizeof u); dev.draw(3);
    }
    /// Before the picture, no pass open: some of the noise.
    void prepare(gfx::Device& dev, const Frame& f, const Whirl& w, bool instant=false) {
        if (!wants(f,w)) { if (made_ && planet::length(f.eye-w.up*w.radius)>w.pool.place().core*2000+2e4) shutdown(dev); return; }
        if (!std::exchange(made_,true)) noise_.init(dev,64);
        if (!noise_.ready()) noise_.step(dev,instant ? 1<<20 : phone_ ? 8 : 12);
    }
    std::string error() const { return above_.error()+below_.error(); }
    void shutdown(gfx::Device& dev) { above_.shutdown(dev); below_.shutdown(dev); if (std::exchange(made_,false)) noise_.shutdown(dev); triedAbove_=triedBelow_=false; }
private:
    /// It is more than a few pixels wide.
    static bool wants(const Frame& f, const Whirl& w) { return w.on() && w.body==f.body && w.pool.pit()>0 && planet::length(f.eye-w.up*w.radius)<w.pool.place().core*260; }
    bool phone_=false, triedAbove_=false, triedBelow_=false, made_=false; Noise noise_; Program above_, below_;

    static constexpr const char* kBlock="layout(std140) uniform U3 { vec4 mMuch,mWhite; };\nin vec2 vUv;\n";      // metres of water, how strong it is
    static constexpr const char* kMarch=R"(
// As lensDepth() of Volume.h, which the words of the sea do not have.
float whirlDepth(float t,float along){ float s=length(place(vec3(0.,0.,t/uClip.w))); return clamp(1.-(uClip.x/max(s*along,1e-6)-uClip.y),0.,.9999999); }
vec2 spun(vec2 v,float a){ float c=cos(a), s=sin(a); return vec2(c*v.x-s*v.y,s*v.x+c*v.y); }
// Of a place in cores from the middle, y up from the still water: what the noise says there. The water is drawn twice, each taken anew while the other shows, as on the surface.
vec2 fluff(vec2 v,float y,float s,float turn,float rise,float foot){ float p=aWhirl[8].y, m=abs(2.*p-1.), w=inversesqrt(1.+s*s*s*s), l=log2(max(foot*27.,1.)); vec2 r=vec2(0.);
  for(int k=0;k<2;k++){ float at=k==0?p:(p<.5?p+.5:p-.5), n=k==0?0.:.37; vec2 q=spun(v,-aWhirl[4].y*w*at+turn); vec3 c=vec3(q.x,y-rise*at,q.y)*.42+n+aWhirl[8].z*.173; vec4 a=textureLod(FLUFF,c,l), b=textureLod(FLUFF,c.zxy*3.3+.31,l+1.7);
#ifdef UNDER
    b.g=b.g*.45+textureLod(FLUFF,c.yzx*11.+.67,l+3.4).g*.55;
#endif
    r+=vec2(a.g*.62+b.r*.38,b.g)*(k==0?1.-m:m); }
  return r; }
void main(){ vec3 d=lensRay(vUv), up=uUp.xyz; float a=aWhirl[0].w, H=aWhirl[4].x, sg=sign(aWhirl[4].y), along=max(-dot(d,uZ.xyz),1e-4), end=min(groundFar(seaRows(vUv),d),1e6)/a; if(a<=0.) discard;
  // From here on in cores: the ray against an upright cylinder round it.
  vec3 C=(aWhirl[0].xyz+up*aWhirl[8].x)/a; vec2 m=seaQ(C), e=seaQ(d); float rise=dot(d,up), y0=-dot(C,up), pit=H/a;
#ifdef UNDER
  float low=-min(mMuch.x/a,8.+pit*1.6), top=.05, W=3.;
#else
  float low=-pit*1.62, top=1.5, W=3.2;
#endif
  float A=dot(e,e), B=-dot(m,e), Q=B*B-A*(dot(m,m)-W*W); if(Q<=0.||A<1e-9) discard; Q=sqrt(Q); float t0=max((-B-Q)/A,0.), t1=min((-B+Q)/A,end);
  if(abs(rise)>1e-5){ float u=(low-y0)/rise, v=(top-y0)/rise; t0=max(t0,min(u,v)); t1=min(t1,max(u,v)); } else if(y0<low||y0>top) discard; if(t1<=t0) discard;
  // First where the ray meets the water's skin: the steps then all lie on this side of it. Else the last one is in or out by chance, and that shows as a net on the wall.
#ifdef UNDER
#define PAST(q) (y0+rise*(q)+pit*(1.5707963-atan(dot(e*(q)-m,e*(q)-m)))>0.)
#else
#define PAST(q) (y0+rise*(q)+pit*(1.5707963-atan(dot(e*(q)-m,e*(q)-m)))<0.)
#endif
  { float at=t0, was=t0; bool hit=false; for(int i=1;i<=20;i++){ at=mix(t0,t1,float(i)/20.); if(PAST(at)){ hit=true; break; } was=at; }
    if(hit){ for(int i=0;i<7;i++){ float c=(was+at)*.5; if(PAST(c)) at=c; else was=c; } t1=was*.997; if(t1<=t0) discard; } }
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), T=1., tm=0., wm=0., tf=0.; vec3 L=vec3(0.), E=daylight(uA.w,uSun.w), sun=vec3(0.);
#ifdef UNDER
  vec3 s0=sunUnder(up); float gl=dot(d,s0), face=.75+.9*pow(max(gl,0.),4.);
#else
  vec3 star=airSun(uA.w,uSun.w), sky=airSky(uSun.w); float gl=dot(d,uSun.xyz), face=.13+.75*pow(max(gl,0.),7.)+.12*gl*gl;
#endif
  for(int i=0;i<STEPS;i++){ float k0=float(i)/float(STEPS), k=(float(i)+jit)/float(STEPS), h=(t1-t0)/float(STEPS), t=t0+(t1-t0)*k; vec2 v=e*t-m; float y=y0+rise*t, s=length(v), skin=-pit*(1.5707963-atan(s*s)), z=y-skin, x=0.; if(T<.02) break;
    float foot=t*uB.w+h*.06;
#ifdef UNDER
    if(z>0.){ if(rise>0.) break; continue; } z=-z; float R=.62*exp(-z*.7)+.30+.05*z, g=s/R; if(g>2.4) continue;
    // A rope of bubbles, wound the way the water turns, thinner and torn the deeper it is; about it single threads go down with the stream.
    vec2 f=fluff(v,y,s,-sg*z*.55,-2.2,foot); float th=atan(v.y,v.x), wind=.5+.5*sin(2.*th+sg*(z*2.1+3.*log(s+.2))-aWhirl[4].z*2.+f.x*3.);
    float torn=smoothstep(.34,.66,f.y+.35*(f.x-.5)); x=(1.-smoothstep(.45,1.15,g+(.5-f.x)*2.))*(.12+1.5*torn)+.9*wind*wind*wind*(1.-smoothstep(1.,2.4,g))*smoothstep(.45,.72,f.x)*torn; x*=exp(-z*.30)*smoothstep(-low,-low-1.2,-y)*mMuch.y*2.3/min(a,14.)*a;
#else
    if(z<0.) break; float ring=exp(-z*2.3)*(1.-smoothstep(.7,2.6,s))*(.35+.65*smoothstep(.05,.7,s)); if(ring<.004) continue;
    vec2 f=fluff(v,z*1.4,s,-sg*z*.9,1.3,foot); x=ring*smoothstep(.50,.90,f.x+.45*(f.y-.5)+.09*exp(-z*6.))*mMuch.y*1.7;
#endif
    if(x<1e-4) continue; float al=1.-exp(-x*h); vec3 l;
#ifdef UNDER
    l=E*exp(-uKd.rgb*(z*a))*.95*face*(.35+.65*smoothstep(.2,1.3,g)+.5*torn)*exp(-uLost.rgb*t*a)+waterGlow(d,t*a,uKd.w,up,E);
#else
    float deep=exp(min(y,0.)*.75); l=(star*max(uSun.w+.12,0.)*face*1.5*mix(.35,1.,deep)+sky*.36)*mix(.55,1.,deep);
    if(aTorch.x>0.) l+=aTorch.rgb*torchBeam(d*t*a)*.2;
#endif
    L+=T*al*l; tm+=T*al*t; wm+=T*al; T*=1.-al; if(wm<.1||tf==0.) tf=t; }
  // Its depth is that of the first of it: a ray which only grazes the wall has its middle behind it, and would be missing there as a dark line.
  if(wm<.004) discard; tm=min(tm/wm,end*.985)*a;
#ifndef UNDER
  vec3 hL,hT; airHaze(d,tm,hL,hT); L=L*hT+hL*wm;
#endif
  L*=mWhite.rgb; if(any(isnan(L))) discard; gl_FragDepth=whirlDepth(tf*a,along); o=vec4(seaOut(L),wm); }
)";
};

} // namespace genesis::world
