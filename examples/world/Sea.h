#pragma once
// A layer of the world viewer: the sea of a body. The sea itself is the engine's (NEREID, engine/render/NereidSea.h); this file
// tells it how the viewer keeps its depth, what the air is and where the ground lies.
//
// Needs from the frame: groundDepth, groundSheet (reflectance, height over the sea), groundMarks (r: small ice). From the host:
// the air (CloudAir's functions airSun, airSky, airHaze, airWalk, hit; block U2) and heights of the ground for the shoal.
#include "Layer.h"
#include "Surf.h"
#include "Volume.h"
#include "Whirl.h"
#include "engine/render/NereidSea.h"

namespace genesis::world {

namespace nereid=aiverse::render::nereidsea;
using nereid::kNoiseGlsl;                 // for the layers drawn in this water
/// The sea of a planet. The wind follows the star's push on the air and the body's turning.
struct SeaModel {
    double radius=6371000, level=0;     // of the body, m; of the sea above it
    double gravity=9.81, pressurePa=101325;
    double windMS=7;                    // mean wind over the sea; without air there is none
    double dayHours=24; bool locked=false;
    std::uint32_t seed=1;
    nereid::SeaModel engine() const {
        nereid::SeaModel m; m.radius=radius; m.level=level; m.gravity=gravity; m.windMS=pressurePa<600 ? 0 : windMS; m.dayHours=dayHours; m.locked=locked; m.seed=seed; return m; }
};

/// What the sea takes from the air: GLSL for textures from slot `first`, and their binding.
struct SeaAir {
    int textures=0;
    std::function<std::string(int first)> glsl;
    std::function<void(gfx::Device&, int first)> bind;
    std::function<CloudAir::Block*()> block;        // the numbers bind() gives, for the whirlpools; may be missing
};

/// Ice on the water. share: 0..1 of the sea under ice at a direction, water among ice is clear. near: something hangs in the water within so
/// many metres of the eye; cast: draws it with Frame::sunClip into a map of depths, so it shades the water below it.
struct SeaIce {
    std::function<double(Vec direction)> share;
    std::function<bool(const Frame&, double reach)> near;
    std::function<void(gfx::Device&, const Frame&)> cast;
};

class Sea final : public Layer {
public:
    /// Height of the ground over the radius at a unit direction, seen in steps of so many metres. May change while tiles arrive.
    using Heights=std::function<double(Vec direction, double step)>;

    Sea(SeaAir air, Heights heights, bool phone=false) : air_(std::move(air)), heights_(std::move(heights)), phone_(phone) {}
    const char* name() const override { return "sea"; }
    void ice(SeaIce i) { ice_=std::move(i); }
    /// Whirlpools of this sea; they stay the caller's.
    void whirls(const Whirl* w) { whirl_=w; }
    bool dry=false;                     // no ground in sight comes down to the water: far from every shore the waves are not worked out
    /// The card does not keep up and the picture has `share` of its sides: the open sea is worked out for fewer points still and laid into it, see draft(). 1: as the picture is.
    void share(double share) { part_=share<1 ? std::clamp(kDraft/share,.5,1.) : 1; }
    void rests(bool on) { rests_=on; }  // all that belongs in the picture is there and the eye stands still
    void instant(bool on) { instant_=on; sea_->instant(on); }         // everything at once, for stills
    /// The body that has a sea; `body` as in Frame.
    void set(int body, const SeaModel& m) { body_=body; model_=still_=m; polar_=brook_=false; frozen_=-1; sea_->set(m.engine()); surf_.reset(); }
    /// The eye is in a river or a lake whose level lies `level` metres over the radius, or at its skin: the water round it is that of this sea, a breath of wind on it. From above the ground
    /// draws such water itself (Fresh.h), so here only what is seen from below. The engine starts anew when its sea changes: a level that goes down with a river is told to it as an eye that rises.
    void brook(bool on, double level=0) {
        if (!on) { if (brook_) set(body_,still_); return; }
        if (!brook_ || std::fabs(level-base_)>25) { brook_=true; polar_=false; base_=level; model_=still_; model_.level=level; model_.windMS=std::min(still_.windMS,1.2); sea_->set(model_.engine()); }
        model_.level=level;
    }
    /// The tide lifts the whole of it by so many metres (Tide.h). As with a river the engine is told of it as an eye that goes down and ground that sinks: its waves run on, and what it knows of the bed
    /// follows a place at a time.
    void tide(double metres) { if (!brook_) model_.level=still_.level+metres; }
    // The picture of a beach lies on a mesh a hand over the sand, drawn nearer to the eye by a share of the way to the still sea. An eye close to the sand lost the mesh over or behind itself, and the wet sand ended
    // round it in a line: there the mesh lies lower, comes nearer by a share of its own way, and what is too near goes away from the eye along its own ray, so that nothing moves in the picture.
    static constexpr const char* kLow=R"(
float sandDrop_(float g,float space){ float lift=.08+space*.05; return clamp(.6*(g+lift)-g,0.,lift*.9); }
float sandNear_(float w){ return w>.004&&w<.21 ? .21/w : 1.; }
#undef place
#define LOW_ (vPos*(1.-min(nearer/max(length(vPos),1e-3),.3))/uClip.w)
#define place(x) (vPos+=up*(whirlSink_(vStill)-(vSand>0.?sandDrop_(-dot(vPos,up),space)*vSand:0.)),place(LOW_)*(vSand>0.?sandNear_((uClipOf*vec4(LOW_,1.)).w):1.))
)";
    bool init(gfx::Device& dev) override {
        nereid::SeaHost h;
        h.ice=[this](nereid::Vec d) { return iced({d.x,d.y,d.z}); };
        h.place=std::string(kPlaceGlsl)+"#ifndef SEA_FRAGMENT\n"+(Suns::many ? sunsBlock() : std::string(kAirBlock))+Whirl::kSink+kLow+"#endif\n"; h.lamp=true; [](auto& s) { if constexpr (requires { s.murk; }) s.murk=true; }(h); h.airTextures=air_.textures; h.bindAir=air_.bind;
        h.air=[glsl=air_.glsl](int first) { return glsl(first)+
            "vec3 seaLamp(vec3 p,vec3 n){ return 3.14159*torchLight(p,n); }\n"
            "vec3 seaLampShine(vec3 p,vec3 n,float k){ return aTorch.x>0.?torchShine(p,n,k):vec3(0.); }\n"
            // A number out of its range would leave a black field in the smoothed picture (Ground.h asks the same): plain water instead.
            "\nvec3 seaOut(vec3 L){ if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=airSky(dot(normalize(aEye.xyz),aTo.xyz))*vec3(.02,.03,.035); return rtsEncodeScene(L); }\n"
            R"(
#ifdef SEA_FRAGMENT
// The last way of a wave, seen from a step away. Its edge goes by the lumps of the sand, from half a metre to a few centimetres; first comes clear water a finger wide, then single bubbles, then foam;
// and what it wetted before dries in patches, not along a line.
float lump_(vec2 q,int k,uint s){ return noisy(ivec3(wCell[7].xy*k,0),vec3((wAt[7].xy+q/6.)*float(k),.5),s); }
vec4 softSwash_(vec2 q,float z,vec2 rise,float surf,float pix,out vec2 slip){
  float a=1.-smoothstep(.10,.40,pix), n1=0., n2=0., n3=0.; if(a>0.) n1=a*lump_(q,9,431u); if(pix<.08) n2=(1.-smoothstep(.02,.08,pix))*lump_(q,37,432u); if(pix<.02) n3=(1.-smoothstep(.004,.02,pix))*lump_(q,150,433u);
  float b=length(rise), reach=seaReach(b,surf); vec4 w=seaSwash(q,z+max(b,.02)*(n1*.26+n2*.10+n3*.03),rise,surf,pix,slip); if(a<=0.||reach<.004) return w;
  float behind=w.x/(max(b,.02)*.32), lip=smoothstep(.05,1.15,behind*(1.+n1*.8+n2*.6)+n2*.10+n3*.06), film=smoothstep(0.,.004,w.x);
  w.y=mix(w.y,min(w.y,1.)*lip,a); float edge=reach*(1.28+.18*seaNoise(q,5,19.,19.,.5,418u)), damp=1.-smoothstep(edge*.72,edge*1.58,z+reach*(n1*.75+n2*.40+n3*.15));
  w.w=mix(w.w,w.w*mix(damp,1.,film),a); w.z=mix(w.z,max(damp,film),a); return w; }
#define seaSwash softSwash_
#endif
)"
            // The light under the clouds: the engine does not say at which place it asks for the star, so it is that of the still sea in this pixel, over the eye when it is under water.
            "\n#ifdef SEA_FRAGMENT\n#define seaSurf(q,dc,d) (aHot.w>.5 ? vec4(0.) : seaSurf(q,dc,d))\nvec3 seaPlace_(){ vec3 p=vec3(0.); if(length(aEye.xyz)>aSize.x){ vec3 d=normalize(aPixel[0].xyz*gl_FragCoord.x+aPixel[1].xyz*gl_FragCoord.y+aPixel[2].xyz); float t=hit(aEye.xyz,d,aSize.x).x; if(t>0.&&t<1e29) p=d*t; } return p; }\nfloat whirlSun_();\nfloat seaOpen_(){ float w=whirlSun_(); if(aRoofMap.x<=0.) return w; vec3 p=seaPlace_(); vec2 o=cloudOpen(p); if(starHalf()>0.){ vec3 x=normalize(aRoofX.xyz), y=normalize(aRoofY.xyz); for(int i=0;i<8;i++){ float a=float(i)*2.39996; o+=cloudOpen(p+(x*cos(a)+y*sin(a))*650.*sqrt(float(i)+1.)); } o/=9.; } return (o.x+o.y)*w; }\n"
            // seaOpen_(): the shade of a cloud has no edge under so wide a lamp, a kilometre or two of twilight instead.
            // The disc of a black hole is no point (CloudAir::disc): no narrow path of light lies on the water, its mirror shows the disc itself, softened by the waves; under clouds a wide dim glow. Its brightest is held to what the picture of the disc shows (Holes.h).
            // seaWidth_(): a sea that is knee-deep all over has no shore to soften. The height of its bed leaps by tens of metres from tile to tile while they load, and there the engine drew half the water or none.
            "float seaWidth_(float a){ return aHot.w>.5?0.:fwidth(a); }\nvec2 seaWidth_(vec2 a){ return fwidth(a); }\n"
            // step(): the engine's glitter of the star is the only one that asks it below.
            "float seaStep_(float a,float b){ return starHalf()>0.?0.:step(a,b); }\n"
            // Waves draw the mirror image out up and down, hardly aside: five looks along the way up.
            "vec3 seaDisc_(vec3 R,vec3 up,float lod){ if(starHalf()<=0.) return vec3(0.); const vec3 P=vec3(0.,1.,0.); float mu=dot(up,aTo.xyz), sg=(exp2(lod)-1.)/28., open=clamp(seaOpen_(),0.,1.), b=.03+min(.15*sg,.05); vec3 t=up*min(.8*sg,.25);\n"
            "  float k=.28*starDisc(R,P,b)+.22*(starDisc(normalize(R+t*.6),P,b)+starDisc(normalize(R-t*.6),P,b))+.14*(starDisc(normalize(R+t*1.4),P,b)+starDisc(normalize(R-t*1.4),P,b));\n"
            "  k=mix(.3*starDisc(R,P,.45),k,open); return airSun(aSize.x,max(mu,.02))*smoothstep(-.3,.05,mu)*.25*k/(1.+k*.35); }\n"
            // The engine knows one star: what the others give to level water comes with the light of the sky.
            "#ifdef SUNS\nvec3 seaStar_(float r,float mu){ airUp=normalize(aEye.xyz+seaPlace_()); vec3 l=airClose(r,mu)*seaOpen_(); airUp=vec3(0.); return l; }\n"
            "vec3 seaSkies_(float mu){ airUp=normalize(aEye.xyz+seaPlace_()); vec3 l=airSky(mu); for(int i=0;i<SUNS;i++) if(airApart(i)){ float m=dot(airUp,aMore[i].xyz); l+=moreSun(i,aSize.x,m)*max(m,0.)*.95; } airUp=vec3(0.); return l; }\n#define airSky seaSkies_\n"
            "#else\nvec3 seaStar_(float r,float mu){ return airSun(r,mu)*seaOpen_(); }\n#endif\n#define airSun seaStar_\n#endif\n"
            "vec3 seaSky(vec3 d,vec3 s,float at){ vec3 p=vec3(0.,aSize.x+at,0.), L, T; airWalk(p,d,s,0.,max(hit(p,d,aSize.y).y,0.),24,L,T); return L+vec3(.0007,.0009,.0013)*smoothstep(.02,-.14,s.y); }\n"
            // Last, for it wraps words the lines above use.
            "\n#ifdef SEA_FRAGMENT\n"+Whirl::kSurface+"#undef skyAt\n#define skyAt(R,u,l) (whirlSky_(R,u,l)+seaDisc_(R,u,l))\n#define step(a,b) seaStep_(a,b)\n#define fwidth(a) seaWidth_(a)\n#endif\n"; };
        if (heights_) h.heights=[this,heights=heights_](nereid::Vec d, double step) { return heights({d.x,d.y,d.z},step)-lifted(); };
        if (!sea_->init(dev,std::move(h),phone_)) return false;
        const std::string map="uniform highp sampler2D tex"+std::to_string(textures())+";\n#define ICE_MAP tex"+std::to_string(textures())+"\n";
        if (phone_ && !afar_.init(dev,"sea from afar",{std::string(kPlaceGlsl)+kView+kLensGlsl+CloudAir::glsl(1)+kAfar,1+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,true})) return false;
        if (!floor_.init(dev,"floor of the small sea",{kFloor,1,1,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Opaque,true,true}) || !lay_.init(dev,"small sea into the picture",{std::string(kPlaceGlsl)+kView+kLensGlsl+kLay,2,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,true})) return false;
        return shaded_.init(dev,"sea under ice",{optics()+map+kShaded,textures()+1,4,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Multiply});
    }
    /// Other words for the air (Suns.h): the sea is made anew, its waves too, as the engine has no way to change the shaders alone.
    bool suns(gfx::Device& dev) override {
        dev.waitIdle(); sea_->shutdown(dev); shaded_.shutdown(dev); afar_.shutdown(dev); floor_.shutdown(dev); lay_.shutdown(dev); sea_=std::make_unique<nereid::NereidSea>(); sea_->instant(instant_); surf_.reset();
        if (!init(dev)) return false;
        if (body_>=0) sea_->set(told());
        return true;
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        shown_=f.body==body_ && f.pixels>=1.5 && !dry; laid_=false;
        if (!shown_) return;
        // The shaders of the waves and their first tables hold a phone for half a second: they are made while the eye rests, at any height. One that comes
        // down before that sees the plain water until it rests or is among the waves.
        const bool ready=sea_->ready(); far_=phone_ && !instant_ && thin_<=0 && (f.altitude>kFar || (!ready && !rests_ && f.altitude>kNear));
        if (far_ && (ready ? f.altitude>kFar*1.5 : !rests_)) return;
        clear(f); const double pit=!brook_ && whirl_ && whirl_->body==body_ ? -whirl_->heightAt(planet::normalize(f.eye)) : 0; drop_=brook_ ? base_-model_.level : pit-lifted(); if (auto* b=air_.block ? air_.block() : nullptr) { if (!brook_ && whirl_ && whirl_->body==body_) whirl_->pack(*b,f.eye+planet::normalize(f.eye)*drop_,pit); else for (auto& v:b->whirl) v={}; }
        sea_->setWaveInterval(unseen_ || within_ ? 1<<20 : phone_ ? 2 : 1);              // a phone moves the water in every second frame
        const bool small=part_<1 && !instant_ && !brook_ && !sea_->under() && !unseen_ && !within_ && f.groundDepth.valid() && f.width>7 && f.height>7 && open(f); auto s=look(f); if (small) { s.width=int(s.width*part_); s.height=int(s.height*part_); }
        sea_->prepare(dev,s); if (shoals_) surf_.settle(f.eye,f.seconds); if (unseen_ || within_) u_={}; else shade(dev,f);
        if (small && sea_->shown()) { if (sea_->under()) sea_->prepare(dev,look(f)); else laid_=draft(dev,s); }
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || unseen_ || within_ || (brook_ && !sea_->under())) return;
        if (far_) { distant(dev,f); return; }
        if (laid_) {
            const Lens l=Lens::of(f); struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z);
            const double R=model_.radius+model_.level-lifted(), high=planet::length(f.eye)+drop_-R; v.clip[2]=float(high>0 ? .3*std::sqrt(high*(2*R+high)) : 1e30);      // farther than this the edge of the water is the horizon
            v.more=pack(planet::normalize(f.eye),high>0 ? std::sqrt(high*(2*R+high))/(R+high) : 0);
            lay_.use(dev); dev.setTexture(0,small_); dev.setTexture(1,smallDepth_); dev.setUniforms(0,&v,sizeof v); dev.draw(3); return; }
        sea_->draw(dev,look(f));
        if (u_.on.x>0 && shown()) { shaded_.use(dev); bind(dev,f); dev.setTexture(textures(),shade_); dev.setUniforms(3,&u_,sizeof(u_)); dev.draw(3); }
    }
    double ready() const override { return shown_ && !far_ && !sea_->ready() ? .5 : 1; }
    void shutdown(gfx::Device& dev) override { sea_->shutdown(dev); shaded_.shutdown(dev); afar_.shutdown(dev); floor_.shutdown(dev); lay_.shutdown(dev); drop(dev,shade_); drop(dev,small_); drop(dev,smallDepth_); }
    std::string error() const { return sea_->error().empty() ? shaded_.error()+afar_.error() : sea_->error(); }

    /// Of the waves alone, without the pit of a whirlpool they run over.
    /// Over a sea that is knee-deep all over with the fronts of its surf, see Surf.h.
    double waveAt(Vec place) const {
        const nereid::Vec p{place.x,place.y,place.z}; const double wave=sea_->heightAt(p); if (!shoals_) return wave;
        const double depth=-sea_->bed(p); return std::max(wave+surf_.height(place,depth,sea_->open(p),model_.gravity),-.6*std::max(depth,0.));
    }
    /// How much lower or higher the engine takes the water to stand than waveAt(): by this it says on which side of it an eye is.
    double apart(Vec place) const { return shoals_ ? sea_->heightAt({place.x,place.y,place.z})-waveAt(place) : 0; }
    /// The bed of this sea is level and near all over.
    void shoals(bool on) { shoals_=on; }
    /// Metres the surface stands over the still sea at a place (from the body's centre); for the eye and for what floats.
    double heightAt(Vec place) const { return sea_->heightAt({place.x,place.y,place.z})+(!brook_ && whirl_ && whirl_->body==body_ ? whirl_->heightAt(planet::normalize(place)) : 0); }
    /// Height of the bed over the still sea at a place, as far as the shoal knows it.
    double bed(Vec place) const { return sea_->bed({place.x,place.y,place.z}); }
    bool under() const { return sea_->under(); }

    // For whoever is drawn in the water of this sea after it (Undersea.h): see NereidSea::optics().
    std::string optics() const { return aiverse::render::portableGlsl(sea_->optics())+Whirl::kPlain+"#undef step\n"; }      // the engine's words for textures, as GLSL has them
    int textures() const { return sea_->textures(); }
    bool shown() const { return shown_ && !far_ && sea_->shown(); }
    /// Is there water to draw, near or from afar? No, while the first tables of the waves are made.
    bool poured() const { return !shown_ || far_ || sea_->shown(); }
    void bind(gfx::Device& dev, const Frame& f) const { sea_->bind(dev,look(f)); }
    double depth() const { return sea_->depth(); }
    void thin(double k) { thin_=k; }              // a drawing, to see a whole wreck: say so beside the picture
    /// So deep that nothing the day lights comes to the eye: the waves stand still and the water is not drawn, all of it would be black.
    void unseen(bool on) { unseen_=on; }
    /// The eye is inside a giant wave (Surge.h), which has its own surface: the still sea far below its top is part of the same water and is not drawn.
    void within(bool on) { within_=on; }
    double litDepth() const { return sea_->litDepth(); }
    Vec lossDown() const { const auto v=sea_->lossDown(); return {v.x,v.y,v.z}; }
    Vec lossAlong() const { const auto v=sea_->lossAlong(); return {v.x,v.y,v.z}; }
    const SeaModel& model() const { return model_; }
    int body() const { return body_; }

private:
    /// Metres of the tide in the level; the engine's own level does not know of them.
    double lifted() const { return brook_ ? 0 : model_.level-still_.level; }
    nereid::SeaModel told() const { auto m=model_.engine(); m.level-=lifted(); return m; }
    static constexpr int kShade=1024;                                         // points of the map of the ice, a side
    static constexpr double kShadeHalf=170, kShadeDeep=700;                   // metres it reaches to the sides, along the light
    // Ice over a place for the waves of the engine. The map of it knows points kilometres apart, and one on land knows none: a frozen coast would
    // have a strip of open sea with surf. So a place without ice beside land takes the ice of its neighbours.
    double iced(Vec d) const {
        if (!ice_.share) return 0;
        const double s=ice_.share(d); if (s>.5 || !heights_) return s;
        const Vec east=planet::normalize(planet::cross(std::fabs(d.y)>.99 ? Vec{1,0,0} : Vec{0,1,0},d)), north=planet::cross(d,east); double most=s; bool land=heights_(d,4000)>model_.level;
        for (int k=0;k<4;++k) { const Vec q=planet::normalize(d+(k&1 ? east : north)*((k&2 ? 5000 : -5000)/model_.radius)); most=std::max(most,ice_.share(q)); land|=heights_(q,4000)>model_.level; }
        return land ? most : s;
    }
    // Among polar ice the water is as clear as in the tropics or clearer, there is little light and food for plankton: a white disc was
    // seen down to 80 m in the Weddell Sea in October 1986. A few percent of ice are enough: bergs drift there. The engine's clearest
    // water is that of a blue ocean; a third of its way to thin water gives a loss of .021 a metre along a ray of blue light. Floes break the short waves and take the wind off the water.
    void clear(const Frame& f) {
        const double t=ice_.share && !brook_ ? std::clamp(ice_.share(planet::normalize(f.eye))/.05,0.0,1.0) : 0, now=t*t*(3-2*t);
        if (frozen_<0 || instant_) frozen_=now; else frozen_+=(now-frozen_)*std::min(1.0,f.dt*.7);
        if (polar_ ? frozen_<.1 : frozen_>.3) { polar_=!polar_; auto m=told(); if (polar_) { m.clarity=1; m.windMS*=.55; } sea_->set(m); }
        sea_->thin(std::max(thin_,.35*frozen_));
        [&](auto& s) { if constexpr (requires { s.water({}); }) s.water({f.water.sight,{f.water.color[0],f.water.color[1],f.water.color[2]}}); }(*sea_);
    }
    // The small picture of the sea. The ground alone hides the water in it, a point farther out than it does in truth, so the edge has water to be mixed from; models, trees and
    // the true shore hide it when it is laid into the picture, by the depth kept beside the colour. Under kDraft of the sides of the whole picture the waves turn into a blur.
    static constexpr double kDraft=.375;
    // Where a beach or a clear shoal is near, foam, wet sand and the net of light on the bed are as fine as the picture: there the water is drawn in full. A second of the same answer before it changes.
    bool open(const Frame& f) {
        bool now=true; const Vec up=planet::normalize(f.eye), east=planet::normalize(planet::cross(std::fabs(up.y)>.99 ? Vec{1,0,0} : Vec{0,1,0},up)), north=planet::cross(up,east); const double R=model_.radius+model_.level;
        for (int i=0;i<40 && now;++i) { const double a=(i%8)*nereid::kPi/4+(i/8)*.4, d=i<8 ? 12 : 12*std::pow(3.,i/8); now=bed(planet::normalize(up+(east*std::cos(a)+north*std::sin(a))*(d/R))*R)<-kShoal; }
        if (now==open_) turning_=0; else if ((turning_+=f.dt)>1) { open_=now; turning_=0; }
        return open_;
    }
    static constexpr double kShoal=12;          // metres of water over whose bed nothing small is to be seen
    bool draft(gfx::Device& dev, const nereid::SeaFrame& s) {
        gfx::TextureDesc d; d.width=s.width; d.height=s.height; d.renderTarget=true;
        if (s.width!=smallW_ || s.height!=smallH_ || !small_.valid() || !smallDepth_.valid()) {
            drop(dev,small_); drop(dev,smallDepth_); smallW_=s.width; smallH_=s.height; small_=target(dev,s.width,s.height,gfx::PixelFormat::RGBA16F,false,"small sea");
            d.format=gfx::PixelFormat::Depth; d.compare=false; d.filter=gfx::Filter::Nearest; d.label="small sea, depth"; smallDepth_=dev.createTexture(d); if (!small_.valid() || !smallDepth_.valid()) return false; }
        gfx::RenderTargetPassDesc p; p.colorCount=1; p.colors[0].texture=small_; p.depth.texture=smallDepth_; for (float& c:p.colors[0].clearColor) c=0;
        if (!dev.beginRenderTargets(p)) return false;
        floor_.use(dev); dev.setTexture(0,s.depth); dev.draw(3); sea_->draw(dev,s); dev.endPass(); return true;
    }
    static constexpr const char* kFloor=R"(
uniform highp sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ ivec2 z=textureSize(tex0,0), c=ivec2(vUv*vec2(z)); float d=0.; for(int j=-1;j<2;j++) for(int i=-1;i<2;i++) d=max(d,texelFetch(tex0,clamp(c+ivec2(i,j),ivec2(0),z-1),0).r); gl_FragDepth=d; o=vec4(0.); }
)";
    // Colour is mixed as it is. Depth is even across the picture where the water is one plane; where one wave stands before another it is that of the nearest point.
    // The horizon is the one hard line of an open sea: it goes by the ray of the point itself, not by the wider points of the small picture. more: the way up, sine of the dip of the horizon; clip.z: metres from which it can be the horizon.
    static constexpr const char* kLay=R"(
uniform highp sampler2D tex0, tex1; layout(location=0) out vec4 o;
void main(){ ivec2 z=textureSize(tex1,0); vec2 q=vUv*vec2(z)-.5, f=floor(q); q-=f; o=vec4(0.); float n=0., b=0., lo=2., hi=0., at=0., most=-1.; vec3 d=lensRay(vUv);
  float line=dot(d,uMore.xyz)+uMore.w, wide=1.5*abs(uLens.y)*2./float(z.y);
  for(int i=0;i<4;i++){ ivec2 k=ivec2(i&1,i>>1), c=clamp(ivec2(f)+k,ivec2(0),z-1); vec4 s=texelFetch(tex0,c,0); float w=(k.x==1?q.x:1.-q.x)*(k.y==1?q.y:1.-q.y); o+=s*w; if(s.a>0.){ float h=1.-texelFetch(tex1,c,0).r; lo=min(lo,h); hi=max(hi,h); b+=h*w; n+=w; if(w>most){ most=w; at=h; } } }
  if(abs(line)<wide){ vec4 s=vec4(0.); int j=0; for(;j<3&&s.a<=0.;j++) s=texelFetch(tex0,clamp(ivec2(vUv*vec2(z))-ivec2(0,j),ivec2(0),z-1),0);
    if(s.a>0.){ float h=1.-texelFetch(tex1,clamp(ivec2(vUv*vec2(z))-ivec2(0,j-1),ivec2(0),z-1),0).r; if(lensFar(h,lensAlong(d))>uClip.z){ if(line>0.) discard; if(o.a<s.a){ o=s; n=1.; b=at=lo=hi=h; } } } }
  if(o.a<.004||n<=0.) discard; gl_FragDepth=1.-(hi>lo*1.15?at:b/n); o.rgb=rtsEncodeScene(o.rgb/o.a)*o.a; }
)";
    // What hangs in the water, seen from where the light comes: a map of depths across the bent rays.
    void shade(gfx::Device& dev, const Frame& f) {
        u_={}; const Vec up=planet::normalize(f.eye), sun=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z); const double high=planet::dot(up,sun);
        if (!sea_->under() || high<.03 || !ice_.cast || !ice_.near || !ice_.near(f,kShadeHalf*1.5)) return;
        if (!shade_.valid()) { gfx::TextureDesc d; d.width=d.height=kShade; d.format=gfx::PixelFormat::Depth; d.renderTarget=true; d.compare=false; d.filter=gfx::Filter::Nearest; d.label="shade of ice in the sea"; shade_=dev.createTexture(d); if (!shade_.valid()) return; }
        const Vec flat=(sun-up*high)*.75, s=planet::normalize(flat+up*std::sqrt(std::max(1-planet::dot(flat,flat),.05)));
        const Vec x=planet::normalize(planet::cross(std::fabs(s.z)>.99 ? Vec{1,0,0} : Vec{0,0,1},s)), y=planet::cross(s,x); const double texel=2*kShadeHalf/kShade;
        const auto step=[&](Vec a) { const double e=planet::dot(a,f.eye); return std::round(e/texel)*texel-e; }; const double cx=step(x), cy=step(y); const bool zero=dev.info().clipDepthZeroToOne;
        Frame g=f; auto& m=g.sunClip; m=aiverse::render::mat4{}; const auto row=[&](int r, Vec a, double k, double w) { const auto v=f.toSceneAxis(a); m.at(r,0)=float(v.x*k); m.at(r,1)=float(v.y*k); m.at(r,2)=float(v.z*k); m.at(r,3)=float(w); };
        row(0,x,f.unit/kShadeHalf,-cx/kShadeHalf); row(1,y,f.unit/kShadeHalf,-cy/kShadeHalf); row(2,s*-1.0,f.unit/kShadeDeep*(zero ? .5 : 1),zero ? .5 : 0); row(3,{0,0,0},0,1);
        gfx::PassDesc p; p.depthTarget=shade_; p.clearColorEnabled=false; p.clearDepthEnabled=true; dev.beginPass(p); ice_.cast(dev,g); dev.endPass();
        u_.x=pack(x*(.5/kShadeHalf),.5-.5*cx/kShadeHalf); u_.y=pack(y*(.5/kShadeHalf),.5-.5*cy/kShadeHalf); u_.z=pack(s*(-.5/kShadeDeep),.5); u_.on={1,dev.info().renderTargetFlipY ? 1.f : 0.f,float(1.5/kShadeDeep),0};
    }
    // The light that ice keeps from the water, taken off the finished picture: from the glow along the ray, which leaves shafts between the floes,
    // and from what the ray ends at. The parts of both are those the engine's water has for a surface of middle brightness.
    static constexpr const char* kShaded=R"(
layout(std140) uniform U3 { vec4 iX,iY,iZ,iOn; };
in vec2 vUv;
float iceShade(vec3 p){ vec3 q=vec3(dot(p,iX.xyz)+iX.w,dot(p,iY.xyz)+iY.w,dot(p,iZ.xyz)+iZ.w); float e=max(abs(q.x-.5),abs(q.y-.5))*2.; if(e>=1.) return 1.; if(iOn.y>.5) q.y=1.-q.y;
  return mix(step(q.z-iOn.z,textureLod(ICE_MAP,q.xy,0.).r),1.,smoothstep(.8,1.,e)); }
void main(){ vec3 d=lensRay(vUv), up=uUp.xyz, E=daylight(uA.w,uSun.w); float t=min(groundFar(seaRows(vUv),d),1e4), rise=dot(d,up), top=rise>1e-4?uKd.w/rise:1e30, noise=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); bool open=top<t; t=min(t,top);
  float k=uLost.y*.75, far=min(t,220.), all=1.-exp(-k*far), s=0., soft=1.;
  for(int i=0;i<16;i++) s+=iceShade(d*(-log(1.-all*(float(i)+noise)/16.)/k));
  s=mix(1.,.42+.58*s/16.,smoothstep(0.,2.,t));                                 // light of the whole sea fills the rest
  if(!open&&t<400.){ vec3 p=d*t, x=normalize(iX.xyz), y=normalize(iY.xyz); soft=0.; for(int i=0;i<8;i++){ float r=2.2*sqrt((float(i)+.5)/8.), a=6.2831853*noise+float(i)*2.39996; soft+=iceShade(p+(x*cos(a)+y*sin(a))*r); } soft=mix(.34,1.,soft/8.); }
  vec3 glow=waterGlow(d,t,uKd.w,up,E), end=E*(open?.35:.2)*exp(-uLost.rgb*t-uKd.rgb*max(uKd.w-rise*t,0.));
  o=vec4((glow*s+end*soft)/max(glow+end,vec3(1e-12)),1.); }
)";
    // From orbit a pixel is wider than any wave: of the water only its colour, the mean mirror of the sky and the glitter of the sun are left, as in the
    // engine's surface at such a distance. A phone paid 20 to 35 ms of a picture for the whole of it, and for a sea of waves nobody saw.
    static constexpr double kFar=40000, kNear=8000;
    void distant(gfx::Device& dev, const Frame& f) {
        const Lens l=Lens::of(f); struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z);
        v.more={float(model_.radius+model_.level),float(.003+.00512*(model_.pressurePa<600 ? 0 : model_.windMS)),0,0};
        afar_.use(dev); dev.setTexture(0,f.groundSheet); air_.bind(dev,1); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    static constexpr const char* kView="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };\nin vec2 vUv;\n";
    static constexpr const char* kAfar=R"(
uniform highp sampler2D tex0; layout(location=0) out vec4 o;
void main(){
  ivec2 z=textureSize(tex0,0); vec2 g=vUv*vec2(z)-.5, e=fract(g); ivec2 b=ivec2(floor(g)); vec4 s=vec4(0.); float shore=0., n=0.;      // by hand, for an empty texel is deep water and not a height
  for(int j=0;j<4;j++){ ivec2 c=ivec2(j&1,j>>1); vec4 q=texelFetch(tex0,clamp(b+c,ivec2(0),z-1),0); float m=(c.x==1?e.x:1.-e.x)*(c.y==1?e.y:1.-e.y); shore+=m*(q.a>5e4?-61.:clamp(q.a,-60.,60.)); if(q.a<=0.){ s+=q*m; n+=m; } }
  bool none=n<.02; if(!none) s/=n; float w=aHot.w>.5?.02:clamp(fwidth(shore)*.6,.02,8.), cov=smoothstep(w,-w,shore); if(cov<=0.) discard;
  vec3 d=lensRay(vUv); vec2 h=hit(aEye.xyz,d,uMore.x); if(h.x<=0.||h.x>1e29) discard;
  float t=h.x, r=aSize.x; vec3 up=normalize(aEye.xyz+d*t), V=-d, S=aTo.xyz; float mu=dot(up,S), nv=clamp(dot(up,V),.004,1.), nu=max(nv,.002), sh=smoothstep(-.02,.02,mu), var=uMore.y, sg=sqrt(var*.5);
#ifdef SUNS
  airUp=up; vec3 E=airClose(r,mu), sky=airSky(mu), Ed=E*max(mu,0.)*.95+sky; for(int i=0;i<SUNS;i++) if(airApart(i)){ float m=dot(up,aMore[i].xyz); Ed+=moreSun(i,r,m)*max(m,0.)*.95; } airUp=vec3(0.);
#else
  vec3 E=airSun(r,mu), sky=airSky(mu), Ed=E*max(mu,0.)*.95+sky;
#endif
  float fr=.02+.98*pow(1.-nv,5.*exp(-2.69*sg))/(1.+22.7*pow(sg,1.5)), a2=var+3e-5; vec3 H=normalize(V+S); float ch=max(dot(up,H),1e-3), c2=ch*ch, D=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.);
  vec3 glit=E*min(F*D/(4.*max(nu,sg*.75)*max(mu,sg*.75)+.004)*max(mu,sg*.35),24.)*sh;
  float dep=none?4e3:max(-s.a,0.); vec3 k=vec3(.34,.055,.022), body=vec3(.0028,.0125,.0245)*mix(vec3(1.),vec3(1.5,1.6,.95),smoothstep(120.,8.,dep))/3.14159*Ed, L=body;
  if(dep<90.) L=s.rgb/3.14159*Ed*exp(-k*2.1*dep)+body*(1.-exp(-(k*2.+.03)*dep));
  L=L*(1.-fr)+sky*.3183*fr+glit; vec3 hL,hT; airHaze(d,t,hL,hT); gl_FragDepth=lensDepth(t,lensAlong(d));
  o=vec4(rtsEncodeScene(L*hT+hL)*cov,cov); }
)";
    nereid::SeaFrame look(const Frame& f) const {
        const auto of=[](Vec v) { return nereid::Vec{v.x,v.y,v.z}; };
        const Lens lens=Lens::of(f); nereid::SeaFrame s; s.eye=of(f.eye+planet::normalize(f.eye)*drop_); s.x=of(lens.x); s.y=of(lens.y); s.z=of(lens.z); std::copy(lens.wide,lens.wide+4,s.wide);
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        s.clip=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view()*turn;
        s.zNear=f.camera.zNear; s.zFar=f.camera.zFar; s.unit=f.unit;
        s.sun=of(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)); s.lightKey=f.sunColor.x*1e-3;
        s.seconds=f.seconds; s.width=f.width; s.height=f.height; s.depth=f.groundDepth; s.sheet=f.groundSheet; s.marks=f.groundMarks;
        return s;
    }
    SeaAir air_; SeaIce ice_; Heights heights_; bool phone_=false, far_=false, rests_=false, shown_=false, instant_=false, polar_=false, unseen_=false, within_=false, brook_=false; int body_=-1; double frozen_=-1, thin_=0, drop_=0, base_=0; SeaModel still_; const Whirl* whirl_=nullptr; Surf surf_; bool shoals_=false;
    struct { float4 x, y, z, on; } u_{}; gfx::TextureHandle shade_; gfx::TextureHandle small_, smallDepth_; int smallW_=0, smallH_=0; double part_=1, turning_=0; bool open_=false, laid_=false; Program shaded_, afar_, floor_, lay_; SeaModel model_; std::unique_ptr<nereid::NereidSea> sea_=std::make_unique<nereid::NereidSea>();
};

} // namespace genesis::world
