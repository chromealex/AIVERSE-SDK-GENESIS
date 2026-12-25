#pragma once
// The dawn of Orthros as a wall one stands before: a front of ash with fire in its folds that comes with the edge of the day, hides the star until it has passed
// and leaves a glare behind. Where it is follows from the star, planet/DawnFront.h, so it moves with the time of the scene, whatever speed that has, and nobody has
// to call it. A ray march of its own (Volume.h) in the air of its planet, as DustWall.h; from orbit a dark thread along the line of dawn. docs/alien-systems.md
#include "CloudAir.h"
#include "../planet/DawnFront.h"
#include <functional>

namespace genesis::world {

struct DawnQuality { double scale=.5; int steps=56; bool fine=true; static DawnQuality phone() { return {.25,26,false}; } };

class Daybreak final : public Layer {
public:
    struct Hooks {
        std::function<const CloudAir*(int)> air;                    // of a body, in its own axes; none: nullptr
        std::function<bool(int, Vec, double&)> height;              // of the land over the radius, m; false: not known yet
    };
    explicit Daybreak(Hooks h, DawnQuality q={}) : hooks_(std::move(h)), quality_(q) {}
    const char* name() const override { return "daybreak"; }
    int host() const override { return body_; }
    void instant(bool on) { instant_=on; }

    planet::DawnFront front;
    float3 ash{.46f,.37f,.31f};                     // share of light a flake gives back
    bool hidden=false;                              // the eye is where none of it comes in
    double fire=1;                                  // of its folds, 0: none
    /// Which body has such dawns; tall: metres.
    void set(int body, double tall) { body_=body; front.tall=tall; }
    bool shown() const { return drawn_; }
    const std::string& error() const { return error_; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        drawn_=false; if (f.body!=body_ || !(front.tall>0) || hidden) return;
        const CloudAir* air=hooks_.air ? hooks_.air(body_) : nullptr; const Vec sun=planet::normalize(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z));
        if (!air || broken_ || !seen(f,sun)) { still_=false; return; }
        if (!built_) {
            built_=true; const std::string own=std::string("uniform highp sampler3D tex0; uniform highp sampler2D tex1;\n#define uNoise tex0\n#define uDepth tex1\n")+(quality_.fine ? "#define FINE\n" : "")+kBlock+CloudAir::glsl(2)+planet::DawnFront::kOutlineGlsl;
            Program::Desc d{std::string(kPlaceGlsl)+kNames+kLensGlsl+VolumePass::kAtGlsl+CloudAir::glsl(3)+kPlace,6,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=!instant_;
            if (!noise_.init(dev,64) || !pass_.init(dev,own+kHooks,4,!instant_) || !place_.init(dev,"wall of dawn in the picture",d)) broken_=true;
            if (broken_) { error_="daybreak: "+noise_.error()+pass_.error()+place_.error(); return; }
        }
        const bool a=noise_.step(dev,instant_ ? 1<<20 : 6), b=pass_.ready(dev), c=place_.ready(dev); if (!a || !b || !c) { if (pass_.broken() || place_.broken()) { broken_=true; error_="daybreak: "+pass_.error()+place_.error(); } return; }
        lens_=Lens::of(f); fill(f,sun);
        // What it went since the last picture is taken off the way of the eye: so the past of the march lies on the wall and not on the land.
        const double went=still_ ? at_.in-in_ : 0; const bool jumps=std::fabs(went)>front.tall*.5;
        VolumePass::Shot s; s.lens=lens_; s.move=still_ && !jumps ? f.eye-eye_-at_.sunward*(-went) : Vec{}; s.reset=!still_ || jumps || planet::length(f.eye-eye_)>std::max(f.altitude,200.)*.6;
        s.width=std::max(2,int(std::ceil(f.width*quality_.scale))); s.height=std::max(2,int(std::ceil(f.height*quality_.scale))); s.steps=quality_.steps;
        for (int i=instant_ ? 14 : 1;i>0;--i) { drawn_=pass_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); air->bind(dev,2); dev.setUniforms(1,&block_,sizeof block_); }); s.move={}; s.reset=false; }
        eye_=f.eye; in_=at_.in; still_=drawn_;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const CloudAir* air=drawn_ && f.body==body_ ? hooks_.air(body_) : nullptr; if (!air) return;
        struct { float lens[4]; float4 x, y, z; float clip[4]; } v{};
        std::copy(lens_.wide,lens_.wide+4,v.lens); std::copy(lens_.clip,lens_.clip+4,v.clip); v.x=pack(lens_.x); v.y=pack(lens_.y); v.z=pack(lens_.z);
        place_.use(dev); dev.setTexture(0,pass_.color()); dev.setTexture(1,pass_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); shutdown(dev); return true; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); pass_.shutdown(dev); place_.shutdown(dev); built_=broken_=still_=drawn_=false; }

private:
    struct Block { float4 eye, side, sun, back, size, roll, tint, flame, east; };
    // The wall goes round the whole planet, so part of it is nearly always over the horizon from orbit; from the ground only when it is near.
    bool seen(const Frame& f, Vec sun) const {
        const double r=planet::length(f.eye), up=std::acos(std::min(1.,front_land(f)/r))+std::acos(front_land(f)/(front_land(f)+1.4*front.tall)); const auto p=front.at(f.eye*(1/r),sun,f.radius);
        if (std::fabs(p.in)/f.radius>up+.02 && (p.in<0 || p.in>front.deep*14+up*f.radius)) return false; return p.morning>0 || f.altitude>2e4;
    }
    double front_land(const Frame& f) const { return f.radius; }
    void fill(const Frame& f, Vec sun) {
        const double r=planet::length(f.eye); const Vec up=f.eye*(1/r); double h=0; if (hooks_.height && hooks_.height(body_,up,h)) level_=level_<-1e8 || instant_ ? h : std::lerp(h,level_,std::exp(-double(f.dt)/4));
        const double low=level_<-1e8 ? 0 : level_; at_=front.at(up,sun,f.radius+low); auto& b=block_; const double mu=planet::dot(up,sun), flat=r*std::sqrt(std::max(1-mu*mu,0.)); const Vec away=planet::normalize(up-sun*mu), side=planet::cross(sun,away);
        b.eye=pack(f.eye,r-f.radius-low); b.side=pack(side,at_.s); b.sun=pack(sun,planet::dot(f.eye,sun)); b.back=pack(away,flat);
        b.size={float(front.tall),float(front.deep),float(front.low),float(f.radius+low)};
        // Billows rise in it and roll over its edge; folded here, so that hours later the shader still sees small numbers.
        const auto fold=[](double a) { return float(a-std::floor(a)); }; const double t=f.seconds, H=front.tall;
        b.roll={fold(t*3/42000),fold(t*11/(1.9*H)),fold(t*17/(.52*H)),fold(t*24/(.15*H))}; b.tint={ash.x,ash.y,ash.z,0}; b.flame={float(fire),fold(t*30/(.30*H)),fold(t*9/(3.3*H)),0}; b.east=pack(Vec{-sun.z,0,sun.x},0);
    }

    Hooks hooks_; DawnQuality quality_; Noise noise_; VolumePass pass_; Program place_; Block block_{}; Lens lens_; planet::DawnFront::Place at_; Vec eye_; std::string error_;
    int body_=-1; double level_=-1e9, in_=0; bool built_=false, broken_=false, still_=false, drawn_=false, instant_=false;

    // dEye: from the middle of the planet, w: over its land. dSun: to the star, w: the eye along it. dSide, dBack: across that and away from it, w: metres of the eye round
    // the star's axis, and off that axis. dSize: height, depth, how low the star stands at its foot, radius with the land. dRoll: how far the boxes of noise have risen.
    // dFlame: strength of the fire, its own box. dEast: how far a place turns towards the star.
    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 dEye,dSide,dSun,dBack,dSize,dRoll,dTint,dFlame,dEast; };\n";
    static constexpr const char* kHooks=R"(
#define TALL dSize.x
// A place in the wall: metres round the star's axis, metres behind its smooth foot, over the land. Counted from the eye, or the wall would tremble.
vec3 here(vec3 p){ float a=length(dEye.xyz), r=length(dEye.xyz+p), h=dEye.w+(2.*dot(dEye.xyz,p)+dot(p,p))/(r+a), mu=(dSun.w+dot(p,dSun.xyz))/r, u=abs(mu)<.12?mu*(1.+mu*mu*.166667):asin(clamp(mu,-1.,1.)); return vec3(dSide.w+dSize.w*atan(dot(p,dSide.xyz),dBack.w+dot(p,dBack.xyz)),(u-dSize.z)*dSize.w,h); }
// 1 where the star comes up, 0 where it goes down.
float morning(vec3 p){ vec3 w=dEye.xyz+p; float e=length(w.xz); return e<1.?0.:smoothstep(-.05,.30,dot(w,dEast.xyz)/e); }
// Metres inside the smooth body, below zero before it.
float body(vec3 q,float am,out float in_){ float s=max(q.z,0.)/TALL; in_=q.y+dawnLobes(q.x)*am; float back=TALL*(.10*s+.75*s*s*s*s), roof=TALL*mix(.55,1.,am)*(1.-.45*smoothstep(1.,9.,in_/TALL))-q.z; return min((in_-back)*.9,roof); }
float gap(vec3 q){ float s=clamp(q.z/TALL,0.,1.), lean=.10+3.*s*s*s, a=(TALL*(.10*s+.75*s*s*s*s)-q.y-5500.)*.9; if(q.z<TALL) a/=sqrt(1.+lean*lean); return max(max(a,q.z-TALL)-.62*TALL,q.y-dSize.y*14.); }
float lod(float foot,float box){ return log2(max(foot/box*64.,1.)); }
// Loss of light per metre; x of `more`: how far out of the smooth body a fold stands, y: metres behind the foot.
float ash(vec3 p,vec3 q,float foot,bool fine,out vec2 more){ float in_, am=morning(p), b=body(q,am,in_), A=.62*TALL; more=vec2(0.,in_); if(am<=0.||b<-A||q.z<-3000.) return 0.;
  vec4 w=textureLod(uNoise,vec3(q.x,q.y,q.z*2.)/42000.+vec3(.3,.1,-dRoll.x),lod(foot,42000.)), n=textureLod(uNoise,q.xyz/(1.9*TALL)+vec3(0.,.05*w.a,-dRoll.y),lod(foot,1.9*TALL));
  float x=(w.a-.5)*.75+(n.r-.42)*1.25;
  if(foot<TALL*.12){ vec3 m=textureLod(uNoise,q.yxz/(.52*TALL)+vec3(.4,.2,-dRoll.z)+(n.arg-.5)*.12,lod(foot,.52*TALL)).rga; x+=(m.x-.42)*.50;
#ifdef FINE
    if(fine&&foot<TALL*.03) x+=(textureLod(uNoise,q.xyz/(.15*TALL)+vec3(0.,0.,-dRoll.w)+(m-.5)*.15,lod(foot,.15*TALL)).g-.45)*.12;
#endif
  }
  float d=b+x*A*(.35+.65*smoothstep(0.,.45,q.z/TALL)); more.x=d; if(d<=0.) return 0.; float s=clamp(q.z/TALL,0.,1.);
  // The wall itself is thick; behind it the ash falls out and leaves a haze that thins all morning.
  float rest=1.-.965*smoothstep(.12*dSize.y,dSize.y,in_+(w.a-.5)*dSize.y*.9), late=1.-smoothstep(4.*dSize.y,14.*dSize.y,in_);
  return smoothstep(0.,mix(90.,380.,s)+foot*2.,d)*mix(.019,.006,s)*rest*late*am*(.5+n.r); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(uDepth,0)), q=uv*n-.5; ivec2 i=ivec2(floor(q)), e=ivec2(n)-1; float z=0.; for(int k=0;k<4;k++) z=max(z,1.-texelFetch(uDepth,clamp(i+ivec2(k&1,k>>1),ivec2(0),e),0).r); return lensFar(z,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){ float H=TALL*1.35; vec2 a=hit(dEye.xyz,d,dSize.w+H); s=vec2(0.); if(a.y<=0.) return false; float t=max(a.x,0.), out_=min(a.y,end); if(a.x<=0.){ vec2 g=hit(dEye.xyz,d,dSize.w-2500.); if(g.x>0.&&g.x<1e29) out_=min(out_,g.x); }
  bool met=false; vec3 q; for(int i=0;i<44;i++){ if(t>=out_) return false; q=here(d*t); float g=gap(q); if(g<=0.){ met=true; break; } t+=max(g*.95,60.+t*.002); } if(!met) return false;
  float rise=max(abs(dot(d,normalize(dEye.xyz+d*t))),.035), over=smoothstep(.55,1.1,q.z/TALL), old=smoothstep(.2,1.,q.y/dSize.y); s=vec2(max(t,1.),min(out_,t+mix(mix(3.4*H,3.4*H/rise,over),1.6e5,old))); return s.y>s.x; }
float volumeStep(vec3 p,float t,float foot,float last){ float g=gap(here(p)); if(g>TALL*.05) return max(g*.9,60.); return max(last>1e-8?min(.8/last,TALL*.05):min(TALL*.035,8.+t*.5),foot*.7); }
vec4 volumeMatter(vec3 p,float foot){ vec2 m; return vec4(dTint.rgb,ash(p,here(p),foot,true,m)); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 w=dEye.xyz+p, S=aTo.xyz; float r=length(w), mu=dot(w,S)/r, in_; vec3 q=here(p); float am=morning(p), b=max(body(q,am,in_)+.2*TALL,0.), s=clamp(q.z/TALL,0.,1.2);
  // The star stands low behind it: rays graze its roof and shine through the thin edges of the folds.
  float od=0., h=.045*TALL, t=0.; vec2 more; for(int k=0;k<4;k++){ vec3 e=p+S*(t+h*.6); od+=ash(e,here(e),max(foot,h*.5),false,more)*h; t+=h; h*=2.6; }
  float deep=exp(-b/(.55*TALL)), open=(.16+.84*smoothstep(0.,1.,s))*mix(.35,1.,deep); vec3 sky=airSky(mu)*.3183*open;
  float dip=sqrt(max(1.-dSize.w*dSize.w/(r*r),0.)); vec3 sun=airSun(max(r,aSize.x+2.),max(mu+dip*.7,0.))*smoothstep(-dip-.022,-dip*.55+.012,mu), c=dTint.rgb;
  vec3 L=sun*volumeMany(od,dot(d,S))*1.25+sky*1.15+sun*c*.05*deep; L+=vec3(1.,.40,.13)*aSun.r*dFlame.x*.020*(1.-deep)*(1.-smoothstep(2.*TALL,8.*TALL,b)*.7)*(1.+.8*s);      // never quite dark in it: the fires shine through the ash
  if(aTorch.x>0.) L+=aTorch.rgb*torchBeam(p)*.12; return L*mix(vec3(1.),c/max(c.r,.01),.6)*mix(.6,1.,smoothstep(-.05,.6,s)); }
// Gas and flakes that burn: in the clefts between the billows and along the ground, tongues that climb. Hotter ones are whiter.
vec3 volumeGlow(vec3 p,vec4 m){ if(dFlame.x<=0.) return vec3(0.); vec3 q=here(p); vec2 more; float s=clamp(q.z/TALL,0.,1.), in_=q.y+dawnLobes(q.x); float foot=length(p)*.0015;
  vec4 n=textureLod(uNoise,vec3(q.xy,q.z*.42)/(.62*TALL)+vec3(.1,.6,-dFlame.y*.48),lod(foot,.62*TALL)), k=textureLod(uNoise,vec3(q.yx,q.z*.5)/(.17*TALL)+vec3((n.a-.5)*.5,.2,-dFlame.y),lod(foot,.17*TALL));
  vec4 g=textureLod(uNoise,vec3(q.x,q.y*.6,q.z*.8)/(3.3*TALL)+vec3(.7,.2,-dFlame.z),lod(foot,3.3*TALL));
  // Fires stand in broods, some of them wide and high, with dark ash between.
  float brood=smoothstep(.40,.72,g.r+.30*(g.a-.5)), cleft=smoothstep(.60,.24,n.r+.22*(k.g-.5)), tongue=smoothstep(.36,.82,k.r*.6+k.a*.5), low=exp(-q.z/(TALL*(.05+.20*brood))), edge=1.-smoothstep(.2*TALL,3.*TALL,in_);
  float f=clamp((cleft*tongue*(.35+1.6*brood)*(1.-.75*s)+low*(.10+1.4*brood)*(.25+1.1*tongue)*(.35+.8*cleft))*edge,0.,1.6); f*=f; vec3 hot=mix(vec3(1.,.17,.015),vec3(1.,.62,.20),smoothstep(.35,1.5,f)); return hot*f*dFlame.x*aSun.r*.115; }
)";
    static constexpr const char* kNames="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv; uniform sampler2D tex0,tex1; uniform highp sampler2D tex2; layout(location=0) out vec4 o;\n";
    static constexpr const char* kPlace=R"(
void main(){ vec3 d=lensRay(vUv); float along=lensAlong(d), t, end=lensFar(1.-textureLod(tex2,vUv,0.).r,along); vec2 n=.75/vec2(textureSize(tex2,0)); for(int k=0;k<4;k++) end=max(end,lensFar(1.-textureLod(tex2,vUv+n*vec2((k&1)*2-1,(k>>1)*2-1),0.).r,along));
  vec4 c=volumeAt(tex0,tex1,vUv,end,t); if(c.a>.998||t<=0.) discard;
  vec3 hazeL, hazeT; airHaze(d,t,hazeL,hazeT); o=vec4(rtsEncodeScene(c.rgb*hazeT+hazeL*(1.-c.a)),1.-c.a); gl_FragDepth=lensDepth(min(t,end*.985),along); }
)";
};

} // namespace genesis::world
