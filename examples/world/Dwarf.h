#pragma once
// Brown dwarfs: Luhman 16 A and B, WISE 0855-0714. Balls as wide as Jupiter and tens of times heavier that shine only with the heat of their
// birth. Clouds of melted rock and iron lie over the glow in belts and patches, and through the gaps the heat from below is seen: that is
// how the brightness of Luhman 16 B changes from hour to hour. One layer of the common scene; docs/odd-stars.md says what is measured
// (heat, size, turning, that there are belts and patches) and what is drawn (where they lie).
//
//   layer.add(body, spec);   the turning is the body's own, the winds are run faster than in nature (pace())
#include "Volume.h"
#include <map>
#include <numbers>

namespace genesis::world {

struct DwarfSpec {
    double radius=7.1e7, kelvin=1300;
    double gaps=.35;                // share of the ball where the clouds are open, 0..1
    double belts=6;                 // from pole to pole
    double wind=300;                // m/s; Apai et al. (2021) measured such winds from the periods of Luhman 16 B
    bool ice=false;                 // pale clouds of water ice instead of rock: the coldest ones
    std::uint32_t seed=1;
};
struct DwarfQuality { int fine=6; static DwarfQuality phone() { return {4}; } };

class Dwarfs final : public Layer {
public:
    explicit Dwarfs(DwarfQuality q={}) : quality_(q) {}
    const char* name() const override { return "dwarfs"; }
    static constexpr double kPass=60;           // seconds here in which a cloud is born, drifts and is gone

    bool init(gfx::Device& dev) override {
        const std::string head="#define FINE "+std::to_string(quality_.fine)+"\n"+kPlaceGlsl+kBlocks+kLensGlsl;
        ok_=surface_.init(dev,"brown dwarf",{head+kSurface,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Opaque,true,true}) &&
            around_.init(dev,"brown dwarf rim",{head+kRim,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true}) && noise_.init(dev,64);
        if (!ok_) error_="dwarfs: "+surface_.error()+around_.error()+noise_.error()+std::string(dev.lastError());
        return ok_;
    }
    void add(int body, const DwarfSpec& s) { Star q; q.spec=s; stars_[body]=q; }
    void remove(int body) { stars_.erase(body); }
    bool shown(int body) const { return ready_ && stars_.count(body); }
    const DwarfSpec* spec(int body) const { const auto i=stars_.find(body); return i==stars_.end() ? nullptr : &i->second.spec; }
    /// How many times faster than in nature the clouds drift: here a cloud goes kDrift radii in kPass seconds.
    double pace(int body) const { const auto* s=spec(body); return s ? s->radius*kDrift/kPass/s->wind : 1; }
    void exposure(float e) { exposure_=e; }
    void instant(bool on) { instant_=on; }
    void run(double seconds) { ahead_=seconds; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        const auto i=stars_.find(f.body); if (!ok_ || i==stars_.end() || f.pixels<kLeast) return;
        asked_=true; ready_=noise_.step(dev,instant_ ? 1<<30 : 6); Star& s=i->second; s.age+=std::min(double(f.dt),.1)+std::exchange(ahead_,0);
        const auto& q=s.spec; Block& b=s.block; const auto turn=[](double v) { return float(v-std::floor(v)); }; const double t=s.age/kPass;
        b.eye=pack(f.eye,q.radius); b.size={float(q.gaps),float(q.belts),float(q.seed%97)*.137f,float(length(f.eye)-q.radius)}; b.time={turn(t),turn(t*2),turn(t*.2),q.ice ? 1.f : 0.f};
        // Bodies this cool glow a dull red; the light is shown as an eye opened for the dark would see it, each one brightened for itself.
        const double warm=std::clamp((q.kelvin-250)/1200,0.,1.); b.glow={1,float(.16-.02*warm),float(.05-.015*warm),exposure_*float(.10-.01*warm)};
    }
    void opaque(gfx::Device& dev, const Frame& f) override { draw(dev,f,surface_); }
    void blend(gfx::Device& dev, const Frame& f) override { draw(dev,f,around_); }
    double ready() const override { return std::exchange(asked_,false) ? noise_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); surface_.shutdown(dev); around_.shutdown(dev); stars_.clear(); ok_=ready_=false; }

private:
    static constexpr double kLeast=3, kDrift=.35;
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 eye, size, time, glow; };     // as kBlocks
    struct Star { DwarfSpec spec; Block block{}; double age=0; };
    void draw(gfx::Device& dev, const Frame& f, const Program& p) {
        const auto i=stars_.find(f.body); if (!ok_ || !ready_ || i==stars_.end() || f.pixels<kLeast) return;
        const Lens l=Lens::of(f); View v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); v.more={2*l.wide[1]/float(f.height),0,0,0};
        p.use(dev); dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&i->second.block,sizeof(Block)); dev.draw(3);
    }
    DwarfQuality quality_; bool ok_=false, ready_=false, instant_=false; mutable bool asked_=false; float exposure_=1; double ahead_=0;
    std::string error_; std::map<int,Star> stars_; Noise noise_; Program surface_, around_;

    static constexpr const char* kBlocks=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
layout(std140) uniform U3 {
  vec4 dEye;      // from the centre, m; the radius
  vec4 dSize;     // share of gaps, belts, seed, altitude
  vec4 dTime;     // circling phases: clouds, fine clouds, belts; is it ice
  vec4 dGlow;     // colour of the heat, its light in the picture
};
in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler3D tex0,tex1;
#define uGas tex0
#define uWide tex1
)";
    static constexpr const char* kSurface=R"(
const float DRIFT=.35;
// Belts: which way the wind blows at a latitude and how cloudy it is there.
float wave(float y,float k){ return sin(y*k*3.14159265+dSize.z*7.+1.3*sin(y*5.1+dSize.z*3.)); }
// Clouds carried by the winds: two copies take turns, so the shear never winds them up. r billows, g finer, b finest, a soft; all about 0.
vec4 carried(vec3 p,vec3 flow,float phase,float lod){ float a=phase, b=fract(phase+.5), w=abs(2.*a-1.); vec4 x=textureLod(uGas,p-flow*(a-.5),lod)-.5, y=textureLod(uGas,p.zxy+.41-flow.zxy*(b-.5),lod)-.5; return (x*(1.-w)+y*w)/sqrt((1.-w)*(1.-w)+w*w); }
// How thick the clouds are over a place, about 0 at the edge of a gap; the last number: how high they stand.
vec2 clouds(vec3 n,float foot){
  vec3 q=n+dSize.z; float a=6.2831853*dTime.z; vec3 bend=textureLod(uGas,q*.45+vec3(cos(a),sin(a),0.)*.05,1.).gab-.5; float y=n.y+bend.x*.16+bend.y*.05, jet=wave(y,dSize.y*.5), calm=1.-n.y*n.y;
  vec3 east=vec3(n.z,0.,-n.x), flow=east*jet*DRIFT*sqrt(max(calm,.0));
  // Drawn out along the belts near the equator, round near the poles.
  vec3 s=vec3(1.,mix(1.1,2.6,calm),1.); float big=0., amp=1., f=.62; vec3 turn=bend*.22;
  for(int i=0;i<FINE;i++){ float see=1.-smoothstep(.10,.5,foot*f*8.); if(see<=0.) break; vec4 x=carried((q+turn)*s*f,flow*f,fract(dTime[i>1?1:0]+float(i)*.29),0.); big+=amp*see*(x.r*.75+x.a*.75); turn+=(x.gab)*(.10/f)*vec3(1.,.5,1.); f*=2.3; amp*=.60; s=mix(s,vec3(1.),.45); }
  // Round storms at borders of belts.
  float belt=.30*wave(y+bend.z*.03,dSize.y);
  float c=big*.62+belt-(dSize.x-.5)*1.1; return vec2(c,big); }
void main(){
  vec3 d=lensRay(vUv), e=dEye.xyz; float R=dEye.w, b=dot(e,d), q=b*b-dSize.w*(dSize.w+2.*R); if(q<0.||b>0.) discard; float t=dSize.w*(dSize.w+2.*R)/(-b+sqrt(q));
  vec3 n=normalize(e+d*t); float mu=clamp(-dot(n,d),0.,1.), foot=t*uMore.x/R/max(sqrt(mu),.15);
  vec2 c=clouds(n,foot); float cover=smoothstep(-.10,.13,c.x), thick=smoothstep(.0,.75,c.x);
  // The deck below, seen past the edges of the upper one: moved aside by the slant of the look.
  vec3 side=(d+n*mu)/max(mu,.25); vec2 low=clouds(normalize(n+side*.022+.0),foot*1.5); float deep=smoothstep(.18,-.34,low.x+.10);
  // Light falls to the edge as the look goes through more of the cooler gas above.
  float limb=mix(.30,1.,pow(mu,.55)), gap=(1.-cover)*limb;
  deep=clamp(deep-1.1*max(low.y-.05,-.1),0.,1.); vec3 hot=(dGlow.rgb*mix(.22,1.25,deep)+vec3(.0,.06,.0)*deep*deep)*clamp(1.-1.9*(low.y+.12),.45,1.8); float rim=cover*(1.-cover)*4.;
  vec3 rock=mix(dGlow.rgb*vec3(.24,.22,.40)*(1.+.5*rim),vec3(.15,.026,.022),thick*.85), ice=mix(vec3(.13,.075,.055),vec3(.24,.20,.19),thick); vec3 top=mix(rock,ice,dTime.w)*clamp(1.+1.5*c.y+.8*(low.y-c.y),.25,2.2)*mix(.35,1.,pow(mu,.7));
  vec3 I=mix(hot*gap/max(1.-cover,1e-3),top,cover);
  gl_FragDepth=lensDepth(max(t,.01),lensAlong(d)); o=vec4(rtsEncodeScene(I*dGlow.w),1.);
}
)";
    // Haze above the clouds: a thin glow around the disc.
    static constexpr const char* kRim=R"(
void main(){
  o=vec4(0.); gl_FragDepth=0.; vec3 d=lensRay(vUv), e=dEye.xyz; float R=dEye.w, b=-dot(e,d), over=dSize.w*(dSize.w+2.*R); if(b<=0.) discard; float h=(over-b*b); if(h<=0.) discard; h/=sqrt(R*R+h)+R;
  float w=max(R*.002,b*uMore.x*1.2), k=exp(-h/w)*.55; if(k<.004) discard;
  gl_FragDepth=min(lensDepth(b,lensAlong(d)),.99999); o=vec4(rtsEncodeScene(dGlow.rgb*mix(vec3(.55),vec3(.4,.8,1.2),dTime.w)*k*dGlow.w),k*.6);
}
)";
};

} // namespace genesis::world
