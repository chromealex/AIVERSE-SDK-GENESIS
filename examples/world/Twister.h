#pragma once
// A tornado, or a waterspout over the sea, as a body in space: a funnel of cloud that hangs from the clouds of Clouds.h, bends, turns and reaches the ground,
// and the dust or the spray it tears up there. Rain.h owns it and says where it stands; seen from every side and from inside. docs/weather.md
#include "Clouds.h"

namespace genesis::world {

class Twister {
public:
    /// Where the foot stands: metres from the eye in the axes of the scene, y up. ceiling: from the foot to the clouds. grown 0..1: how far the funnel has come down. sense: 1 against the clock on a map, -1 with it.
    struct Pose { Vec foot; double ceiling=900, grown=0, time=0, radius=55; bool sea=false; int sense=1; };

    void draw(gfx::Device& dev, const Frame& f, const Lens& lens, const Pose& p, const Clouds& clouds, const std::function<void(gfx::Device&, const Frame&)>& air, int steps) {
        const auto& noise=clouds.noise(); if (p.grown<.01 || !noise.ready()) return;
        if (!program_.valid() && !std::exchange(tried_,true)) program_.init(dev,"tornado",{std::string(kPlaceGlsl)+airGlsl(0)+kBlock+kLensGlsl+"#define STEPS "+std::to_string(steps)+"\n"+kFunnel,6,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (!program_.valid()) return;
        struct { float lens[4]; float4 x,y,z; float clip[4]; float4 more, foot, how, lean; } v{}; std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip);
        const auto axis=[&](Vec a) { const auto s=f.toSceneAxis(a); return float4{s.x,s.y,s.z,0}; }; v.x=axis(lens.x); v.y=axis(lens.y); v.z=axis(lens.z); v.more.x=2*lens.wide[1]/float(f.height);
        // Everything that repeats is folded here, in double precision: the shader sees small numbers even after hours.
        const double t=p.time, spin=1.05*t*55/p.radius*p.sense; const auto lap=[](double a, double by) { return float(a-by*std::floor(a/by)); };
        v.foot=pack(p.foot,p.ceiling); v.how={float(p.radius),float(p.grown),p.sea ? 1.f : 0.f,lap(spin,2*planet::kPi)};
        v.lean={float(std::sin(t*.021)*.45+.25),float(std::cos(t*.016)*.40),lap(t*.31,2*planet::kPi),lap(t*22/kBox,1)};
        program_.use(dev); air(dev,f); dev.setTexture(3,noise.body()); dev.setTexture(4,noise.soft()); dev.setTexture(5,f.groundDepth); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    const std::string& error() const { return program_.error(); }
    void shutdown(gfx::Device& dev) { program_.shutdown(dev); tried_=false; }

private:
    static constexpr double kBox=460;       // metres in which the coarse noise of the funnel repeats; as BOX below
    Program program_; bool tried_=false;
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,wFoot,wHow,wLean; }; in vec2 vUv; layout(location=0) out vec4 o;
)";
    static constexpr const char* kFunnel=R"(
uniform highp sampler3D tex3, tex4; uniform highp sampler2D tex5;
#define BOX 460.
// The middle of the funnel at a height s, 0 on the ground, 1 in the clouds: it leans, and waves run up along it.
vec2 axis(float s){ return wLean.xy*wFoot.w*pow(s,1.5)+wHow.x*(vec2(sin(s*5.2-wLean.z),cos(s*4.1-wLean.z*1.0+1.))*1.5*s*(1.-s*.6)+vec2(sin(s*13.+wLean.z*2.),cos(s*11.+wLean.z*2.))*.22*s); }
float wide(float s){ return wHow.x*(.50+.42*exp(-s*11.)+1.15*s)+wFoot.w*.44*pow(s,4.2); }
// x: cloud, y: dust or spray, extinction per metre; z: how near the surface, for the light.
vec3 matter(vec3 p,float foot,bool fine){ float h=p.y, B=wFoot.w, s=clamp(h/B,0.,1.); vec2 r=p.xz-axis(s); float q=length(r), R=wide(s), c=cos(wHow.w), n=sin(wHow.w); vec3 m=vec3(0.);
  vec3 w=vec3(r.x*c-r.y*n,h*.42,r.x*n+r.y*c);        // it turns as one piece: rings with speeds of their own would wind the noise up into threads
  float a=0., b=0.; if(q<R*2.6+260.){ vec4 k=textureLod(tex3,(w+vec3(0.,-wLean.w*BOX,0.))/BOX,log2(max(foot/5.,1.))); a=k.g*.6+k.r*.4; if(fine&&foot<14.) b=textureLod(tex3,(w.zxy+vec3(0.,0.,-wLean.w*BOX))/(BOX*.25),log2(max(foot/1.3,1.))).g-.5; }
  // The cloud: a skin that is torn outwards, thinner towards the lower end while it comes down.
  float down=1.-smoothstep(1.-wHow.y*1.12-.10,1.-wHow.y*1.12+.02,s), rough=mix(.72,.80,smoothstep(.5,1.,s)), e=q/R+(a-.5)*rough*1.6+b*.55;
  float skin=1.-smoothstep(.78,1.08,e); m.z=clamp((1.1-e)*1.6,0.,1.); m.x=skin*(1.-down)*mix(.050,.020,smoothstep(.6,1.,s))*(1.-smoothstep(.97,1.03,h/B));
  // Under the cloud a dark lid turns with it, lower than the rest.
  if(s>.62){ float lid=1.-smoothstep(.55,1.1,q/(B*.95)+(a-.5)*.9), low=B*(1.-.16*lid*(.5+a)); m.x=max(m.x,.012*lid*smoothstep(low-40.,low+30.,h)*min(wHow.y*2.,1.)); }
  // What it tears off the ground flies round in a bowl that opens upwards.
  float H=wHow.x*mix(3.2,2.2,wHow.z), g=h/H; if(g<1.6){ float bowl=wHow.x*mix(1.35,1.1,wHow.z)*(1.+1.5*sqrt(max(g,0.))), z=q/bowl+(a-.5)*1.5+b*.5; m.y=(1.-smoothstep(.72,1.18,z))*exp(-g*1.9)*(.5+a)*mix(.030,.026,wHow.z)*smoothstep(.55,.95,wHow.y)*(1.-smoothstep(1.1,1.6,g)); }
  return m; }
void main(){ vec3 d=lensRay(vUv), F=wFoot.xyz; float along=lensAlong(d), end=lensFar(1.-textureLod(tex5,vUv,0.).r,along), B=wFoot.w, W=B*.95+wHow.x*8.;
  // The piece of the ray inside a cylinder round it, leaning as it does.
  vec2 mid=F.xz+wLean.xy*B*.4, dir=d.xz; float a=dot(dir,dir), b=-dot(mid,dir), c=dot(mid,mid)-W*W, q=b*b-a*c; if(q<=0.||a<1e-9) discard; q=sqrt(q); float t0=max((-b-q)/a,0.), t1=min((-b+q)/a,end);
  if(abs(d.y)>1e-5){ float u=(F.y-20.)/d.y, v=(F.y+B*1.03)/d.y; t0=max(t0,min(u,v)); t1=min(t1,max(u,v)); } else if(F.y>0.||F.y+B<0.) discard; if(t1<=t0) discard;
  float R0=length(aEye.xyz), mu=aTo.y; vec3 up=vec3(0.,1.,0.), sun=airSunAt(max(R0,aSize.x),dot(normalize(aEye.xyz),aTo.xyz)), sky=airSky(dot(normalize(aEye.xyz),aTo.xyz));
  // The clouds over it take the direct light; it comes from the side where the sky is open, brightest below the sun.
  vec3 key=normalize(vec3(aTo.x,.35,aTo.z)+vec3(1e-3)), open=(sun*max(dot(normalize(aEye.xyz),aTo.xyz),.05)*(.07+.30*aMist.w)+sky*.56)*.3183; float side=dot(d,key), glow=.75+.65*side*side*step(0.,side);
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), t=t0, T=1., tm=0., wm=0.; vec3 L=vec3(0.); vec3 brown=wHow.z>.5?vec3(.80,.85,.88):vec3(.40,.30,.205); bool begun=false;
  for(int i=0;i<STEPS;i++){ if(t>=t1||T<.02) break; vec3 p=d*t-F; float s=clamp(p.y/B,0.,1.), R=wide(s), off=length(p.xz-axis(s)), foot=t*uMore.x; if(p.y<-3.){ t+=8.; continue; }
    // Far from it the stride is the way to its skin; the bowl of dust and the lid are wider than the funnel.
    float reach=max(R*1.75,p.y<wHow.x*7.?wHow.x*5.2:0.); if(p.y>B*.60) reach=max(reach,B*1.05); float gap=off-reach; if(gap>6.){ t+=max(gap*.75,6.); continue; }
    float h=clamp(max(R*.13,max(off-R*1.45,0.)*.4),3.5,80.)*(1.+t*2.5e-4); if(!begun){ t+=h*(jit-.5); begun=true; p=d*t-F; } vec3 m=matter(p,foot,true); float k=m.x+m.y;
    if(k>1e-5){ float x=1.-exp(-k*h); vec3 g=p+key*max(R*.55,14.), n=p+up*max(R*.7,25.); float shade=exp(-dot(matter(g,foot*3.,false).xy,vec2(1.))*max(R*.75,20.)*1.1), roof=exp(-dot(matter(n,foot*3.,false).xy,vec2(1.))*max(R*.7,25.)*.6); float under=1.-.72*smoothstep(.45,1.,s);
      vec3 lit=open*(shade*1.05*glow+roof*.34+.17)*under, tone=mix(vec3(.86,.87,.88),brown,m.y/k); if(aTorch.x>0.) lit+=aTorch.rgb*torchBeam(d*t)*.2; lit+=aTint.w*vec3(.72,.82,1.)*.25; L+=T*x*lit*tone; tm+=T*x*t; wm+=T*x; T*=1.-x; }
    t+=h; }
  if(wm<.004) discard; tm/=wm; vec3 hL,hT; airThrough(d,tm,hL,hT); L=L*hT+hL*wm; if(any(isnan(L))) discard; gl_FragDepth=lensDepth(min(tm,end*.985),along); o=vec4(rtsEncodeScene(L),wm); }
)";
};

} // namespace genesis::world
