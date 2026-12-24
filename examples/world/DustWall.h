#pragma once
// A storm of dust one can stand before: a wall of brown billows with a ragged edge that comes nearer, dark within, seen from its foot and from orbit. Where it is
// and where it goes: planet/DustFront.h. A ray march of its own (Volume.h) in the air of its planet. Inside, Rain.h fills the air round the eye with dust and
// the march ends. The same body for every dry world: Mars, Tatooine, Arrakis. docs/weather.md
#include "CloudAir.h"
#include "../planet/DustFront.h"
#include <functional>

namespace genesis::world {

inline constexpr float3 kDustSand{.70f,.49f,.30f}, kDustMars{.80f,.43f,.22f};      // share of light a grain gives back

struct DustQuality { double scale=.4; int steps=44; bool fine=true; static DustQuality phone() { return {.25,24,false}; } };

class DustWall final : public Layer {
public:
    struct Hooks {
        std::function<const CloudAir*(int)> air;                    // of a body, in its own axes; none: nullptr
        std::function<bool(int, Vec, double&)> height;              // of the land over the radius, m; false: not known yet
    };
    explicit DustWall(Hooks h, DustQuality q={}) : hooks_(std::move(h)), quality_(q) {}
    const char* name() const override { return "dust wall"; }
    int host() const override { return body_; }
    void instant(bool on) { instant_=on; }

    planet::DustFront front;
    /// A new storm before the one who looks; the picture that comes next knows where that is.
    void call(int body, double gravity, double tall, double speed, float3 tint) { body_=body; asked_=true; gravity_=gravity; tall_=tall; speed_=speed; tint_=tint; }
    void end() { asked_=false; front.end(); }
    /// For checks: `front` stands where it was put.
    void settled() { asked_=false; }
    bool on(int body) const { return body==body_ && (front.on || asked_) && !front.ends; }
    bool shown() const { return drawn_; }
    const std::string& error() const { return error_; }
    /// How far from the eye its foot is to stand: as far as the whole wall fits under the upper edge of a level look.
    static double ahead(double tall, double altitude) { return 2.2*tall+1.3*std::max(altitude,0.); }

    /// Once a frame, before the weather of the place is worked out. True while it moves where one can see that.
    bool step(double dt, int near, double altitude) { const bool moved=front.step(dt); if (!front.on && !asked_) return false; return asked_ || (moved && near==body_ && drawn_ && (altitude<6e4 || front.grown<1 || front.ends)); }

    /// What the weather at a place has to know of it: share of its dust there, metres behind its edge, what it leaves of the light of the sun, its height. sun: unit, axes of the body.
    void place(Vec dir, double altitude, Vec sun, double& share, double& within, double& lit, double& tall) const {
        tall=std::max(tall_,1.); share=front.share(dir,altitude); within=std::max(front.on ? front.inside(dir) : 0,0.); lit=std::lerp(front.lit(dir,altitude,sun),1.,planet::WeatherRules::ramp(0,.6,share));      // within it Rain::gloom() tells how dark it is
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        drawn_=false; if (asked_) begin(f); if (!front.on) return;
        const CloudAir* air=hooks_.air ? hooks_.air(body_) : nullptr; if (!air || broken_ || !seen(f)) { still_=false; return; }
        if (!built_) {
            built_=true; const std::string own=std::string("uniform highp sampler3D tex0; uniform highp sampler2D tex1;\n#define uNoise tex0\n#define uDepth tex1\n")+(quality_.fine ? "#define FINE\n" : "")+kBlock+CloudAir::glsl(2)+planet::DustFront::kOutlineGlsl;
            Program::Desc d{std::string(kPlaceGlsl)+kNames+kLensGlsl+VolumePass::kAtGlsl+CloudAir::glsl(3)+kPlace,6,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=!instant_;
            if (!noise_.init(dev,64) || !pass_.init(dev,own+kHooks,4,!instant_) || !place_.init(dev,"wall of dust in the picture",d)) broken_=true;
            if (broken_) { error_="dust wall: "+noise_.error()+pass_.error()+place_.error(); return; }
        }
        const bool a=noise_.step(dev,instant_ ? 1<<20 : 6), b=pass_.ready(dev), c=place_.ready(dev); if (!a || !b || !c) { if (pass_.broken() || place_.broken()) { broken_=true; error_="dust wall: "+pass_.error()+place_.error(); } return; }
        lens_=Lens::of(f); fill(f);
        VolumePass::Shot s; s.lens=lens_; s.move=still_ ? f.eye-eye_-front.way*(front.speed*double(f.dt)) : Vec{}; s.reset=!still_ || planet::length(s.move)>std::max(f.altitude,200.)*.6;
        s.width=std::max(2,int(std::ceil(f.width*quality_.scale))); s.height=std::max(2,int(std::ceil(f.height*quality_.scale))); s.steps=quality_.steps;
        for (int i=instant_ ? 14 : 1;i>0;--i) { drawn_=pass_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); air->bind(dev,2); dev.setUniforms(1,&block_,sizeof block_); }); s.move={}; s.reset=false; }
        eye_=f.eye; still_=drawn_;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const CloudAir* air=drawn_ && f.body==body_ ? hooks_.air(body_) : nullptr; if (!air) return;
        struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{};
        std::copy(lens_.wide,lens_.wide+4,v.lens); std::copy(lens_.clip,lens_.clip+4,v.clip); v.more={float(planet::WeatherRules::ramp(.45,.99,front.share(f.eye,f.altitude))),0,0,0}; v.x=pack(lens_.x); v.y=pack(lens_.y); v.z=pack(lens_.z);
        place_.use(dev); dev.setTexture(0,pass_.color()); dev.setTexture(1,pass_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); shutdown(dev); return true; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); pass_.shutdown(dev); place_.shutdown(dev); built_=broken_=still_=drawn_=false; }

private:
    struct Block { float4 eye, side, way, size, roll, tint, up; };
    void begin(const Frame& f) {
        asked_=false; const Lens l=Lens::of(f); const Vec up=planet::normalize(f.eye); Vec look=l.z*-1.0; look=look-up*planet::dot(look,up); if (planet::length(look)<.2) look=l.y-up*planet::dot(l.y,up);
        front=planet::DustFront::before(up,look,ahead(tall_,f.altitude),f.radius,tall_,speed_); if (instant_) front.grown=1; level_=-1e9; still_=false;
    }
    // Not behind the planet, not smaller than two dots, and the eye not so deep in it that only the dust round it is to be seen.
    bool seen(const Frame& f) const {
        const double r=planet::length(f.eye), most=std::max(front.wide,front.deep)+front.tall, away=planet::length(front.at*front.radius-f.eye);
        if (planet::dot(front.at,f.eye)/r<front.radius/r-most/front.radius-.02) return false;
        if (away>most && most/away*f.height<2) return false;
        return front.share(f.eye,f.altitude)<.995;
    }
    void fill(const Frame& f) {
        // It lies on the land: as high as the ground under the eye when that is near, else as the ground of its middle. Slowly, for hills pass under it.
        double h=0; const Vec up=planet::normalize(f.eye); const bool near=f.altitude<3e4 && front.inside(up)>-6e4; if (hooks_.height && hooks_.height(body_,near ? up : front.at,h)) level_=level_<-1e8 || instant_ ? h : std::lerp(h,level_,std::exp(-double(f.dt)/4));
        const double low=level_<-1e8 ? 0 : level_, r=planet::length(f.eye), H=front.tall*std::max(front.grown,.02), t=front.age; const Vec side=front.side(); auto& b=block_;
        b.eye=pack(f.eye,r-f.radius-low); b.side=pack(side,planet::dot(f.eye,side)); b.way=pack(front.way,planet::dot(f.eye,front.way));
        b.size={float(front.wide),float(front.deep),float(H),float(f.radius+low)};
        // The billows rise and roll over the edge; folded here, so that hours later the shader still sees small numbers. Boxes: BOX of the shader.
        const auto fold=[](double a) { return float(a-std::floor(a)); }; const double k=front.speed/17;
        b.roll={fold(t*1.5*k/42000),fold(t*5*k/(1.9*front.tall)),fold(t*7*k/(.52*front.tall)),fold(t*8*k/(.15*front.tall))}; b.tint={tint_.x,tint_.y,tint_.z,float(front.tall)}; b.up=pack(front.at,0);
    }

    Hooks hooks_; DustQuality quality_; Noise noise_; VolumePass pass_; Program place_; Block block_{}; Lens lens_; Vec eye_; std::string error_; float3 tint_{.78f,.6f,.4f};
    int body_=-1; double gravity_=9.81, tall_=2500, speed_=17, level_=-1e9; bool asked_=false, built_=false, broken_=false, still_=false, drawn_=false, instant_=false;

    // dEye: from the middle of the planet, w: over the land the storm lies on. dSide, dWay: axes of the storm, w: the eye along them. dSize: half its width and depth, height
    // now, radius of the planet with that land. dRoll: how far the four boxes of noise have risen. dTint: colour of the dust, full height. dUp: its middle.
    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 dEye,dSide,dWay,dSize,dRoll,dTint,dUp; };\n";
    static constexpr const char* kHooks=R"(
// A place in the storm: across its way, along it, over the land.
vec3 here(vec3 p){ float a=length(dEye.xyz), r=length(dEye.xyz+p), h=dEye.w+(2.*dot(dEye.xyz,p)+dot(p,p))/(r+a), k=dSize.w/(dSize.w+h); return vec3((dSide.w+dot(p,dSide.xyz))*k,(dWay.w+dot(p,dWay.xyz))*k,h); }
// Metres inside the smooth body, below zero outside. The wall is steep and leans back only near its top; behind its head the storm is lower.
float body(vec3 q,out float in_){ float H=dSize.z, s=max(q.z,0.)/H; in_=stormInside(q.xy,dSize.xy); float back=dTint.w*(.16*s+.95*s*s*s*s), roof=H*(1.-.28*smoothstep(1.,7.,in_/H))-q.z; return min((in_-back)*.86,roof); }
// Not further than this one may go and still meet no billow. For who comes from above the round head falls away far quicker than the numbers of body().
float gap(vec3 q){ float H=dSize.z, s=clamp(q.z/H,0.,1.), lean=.16+3.8*s*s*s; float a=(dTint.w*(.16*s+.95*s*s*s*s)-stormInside(q.xy,dSize.xy))*.86; if(q.z<H) a/=sqrt(1.+lean*lean*dTint.w*dTint.w/(H*H)); return max(a,q.z-H)-.62*H; }
float lod(float foot,float box){ return log2(max(foot/box*64.,1.)); }
#define TALL dTint.w
// Loss of light per metre. fine: with the small billows.
float dust(vec3 q,float foot,bool fine){ float in_, b=body(q,in_), A=.62*dSize.z; if(b<-A||q.z<-3000.) return 0.;
  // Behind its head and at its sides it is torn into long streaks, and thins out until one sees the land through it from orbit.
  float y=q.y/dSize.y, far=1., big=.5; if(y<.75){ vec4 g=textureLod(uNoise,vec3((.94*q.x+.34*q.y)/118000.,(.94*q.y-.34*q.x)/390000.,.37),lod(foot,118000.)); big=g.a; float k=g.a*.65+g.r*.35-.45, rear=1.-smoothstep(-.1,.75,y); b=min(b,(in_-rear*(26000.+150000.*k))*.5); if(b<-A) return 0.; far=smoothstep(-.95,.45,y+k*2.4*rear+.25*(1.-rear)); }
  vec4 w=textureLod(uNoise,vec3(q.x,q.y,q.z*2.)/42000.+vec3(.3,.1,-dRoll.x),lod(foot,42000.)), n=textureLod(uNoise,q.xyz/(1.9*TALL)+vec3(0.,.05*w.a,-dRoll.y),lod(foot,1.9*TALL)); w.a=mix(w.a,big,smoothstep(.1,.5,foot/TALL));      // from afar the box must not be seen to repeat
  float x=(w.a-.5)*.75+(n.r-.42)*.95;
 
  if(foot<TALL*.12){ vec3 m=textureLod(uNoise,q.yxz/(.52*TALL)+vec3(.4,.2,-dRoll.z)+(n.arg-.5)*.12,lod(foot,.52*TALL)).rga; x+=(m.x-.42)*.34;
#ifdef FINE
    if(fine&&foot<TALL*.03) x+=(textureLod(uNoise,q.xyz/(.15*TALL)+vec3(0.,0.,-dRoll.w)+(m-.5)*.15,lod(foot,.15*TALL)).g-.45)*.11;
#endif
  }
  float d=b+x*A*(.35+.65*smoothstep(0.,.45,q.z/dSize.z)); if(d<=0.) return 0.; float s=clamp(q.z/dSize.z,0.,1.);
  return smoothstep(0.,mix(110.,420.,s)+foot*2.,d)*mix(.021,.007,s)*mix(.006,1.,far*far*far)*(.55+.9*w.a); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(uDepth,0)), q=uv*n-.5; ivec2 i=ivec2(floor(q)), e=ivec2(n)-1; float z=0.; for(int k=0;k<4;k++) z=max(z,1.-texelFetch(uDepth,clamp(i+ivec2(k&1,k>>1),ivec2(0),e),0).r); return lensFar(z,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){ float H=dSize.z*1.35; vec2 a=hit(dEye.xyz,d,dSize.w+H); s=vec2(0.); if(a.y<=0.) return false; float t=max(a.x,0.), out_=min(a.y,end); if(a.x<=0.){ vec2 g=hit(dEye.xyz,d,dSize.w-2500.); if(g.x>0.&&g.x<1e29) out_=min(out_,g.x); } if(dot(dEye.xyz+d*t,dUp.xyz)<dSize.w*.3) return false;
  // Straight to where the first billow may stand.
  bool met=false; vec3 q; for(int i=0;i<40;i++){ if(t>=out_) return false; q=here(d*t); float g=gap(q); if(g<=0.){ met=true; break; } t+=max(g*.95,60.+t*.002); } if(!met&&t>=out_) return false;
  // A look at the wall ends in it; one that passes over the roof goes on for long.
  float rise=max(abs(dot(d,normalize(dEye.xyz+d*t))),.035), over=smoothstep(.55,1.1,q.z/dSize.z); s=vec2(max(t,1.),min(out_,t+mix(3.2*H,3.2*H/rise,over))); return s.y>s.x; }
float volumeStep(vec3 p,float t,float foot,float last){ float g=gap(here(p)); if(g>dSize.z*.05) return max(g*.9,60.); return max(last>1e-8?min(.8/last,TALL*.05):min(TALL*.035,8.+t*.5),foot*.7); }
vec4 volumeMatter(vec3 p,float foot){ return vec4(dTint.rgb,dust(here(p),foot,true)); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 w=dEye.xyz+p, S=aTo.xyz; float r=length(w), mu=dot(w,S)/r, day=smoothstep(-.10,.02,mu), in_; vec3 q=here(p); float b=max(body(q,in_)+.2*dSize.z,0.), s=clamp(q.z/dSize.z,0.,1.2);
  float od=0., h=.045*TALL, t=0.; for(int k=0;k<3;k++){ od+=dust(here(p+S*(t+h*.6)),max(foot,h*.5),false)*h; t+=h; h*=2.7; }
  // Light that has gone from grain to grain takes the colour of the dust each time; at the foot little of it is left.
  float deep=exp(-b/(.55*TALL)), open=(.16+.84*smoothstep(0.,1.,s))*mix(.35,1.,deep); vec3 sky=airSky(mu)*.3183*open;
  vec3 sun=airSun(max(r,aSize.x+2.),max(mu,0.))*day, c=dTint.rgb;
#ifdef SUNS
  for(int i=0;i<SUNS;i++) if(aMoreSun[i].w>0.) sun+=moreSun(i,max(r,aSize.x+2.),max(dot(w,aMore[i].xyz)/r,0.))*day;      // they stand side by side: one way through the dust does for all
#endif
  vec3 L=sun*volumeMany(od,dot(d,S))*1.25+sky*1.15+sun*c*.05*max(mu,0.)*(1.-s*.5)*deep; if(aTorch.x>0.) L+=aTorch.rgb*torchBeam(p)*.12; return L*mix(vec3(1.),c/max(c.r,.01),(.55+.35*(1.-exp(-od*.4)))*(1.-.6*smoothstep(.03,.15,foot/TALL)))*mix(.5,1.,smoothstep(-.05,.6,s)); }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kNames="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };\nin vec2 vUv; uniform sampler2D tex0,tex1; uniform highp sampler2D tex2; layout(location=0) out vec4 o;\n";
    static constexpr const char* kPlace=R"(
void main(){ vec3 d=lensRay(vUv); float along=lensAlong(d), t, end=lensFar(1.-textureLod(tex2,vUv,0.).r,along); // Beside the crest of a hill the coarse depth still says hill where the sky is; the depth test knows better, so the farthest one near by counts.
  vec2 n=.75/vec2(textureSize(tex2,0)); for(int k=0;k<4;k++) end=max(end,lensFar(1.-textureLod(tex2,vUv+n*vec2((k&1)*2-1,(k>>1)*2-1),0.).r,along));
  vec4 c=volumeAt(tex0,tex1,vUv,end,t); c=mix(c,vec4(0.,0.,0.,1.),uMore.x); if(c.a>.998||t<=0.) discard;
  vec3 hazeL, hazeT; airHaze(d,t,hazeL,hazeT); o=vec4(rtsEncodeScene(c.rgb*hazeT+hazeL*(1.-c.a)),1.-c.a); gl_FragDepth=lensDepth(min(t,end*.985),along); }
)";
};

} // namespace genesis::world
