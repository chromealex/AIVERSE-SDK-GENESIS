#pragma once
// Black holes: the sky bent around the shadow, the stars in it, the gas that falls in and the star that stands beside. The numbers are
// those of Hole.h for a hole that does not turn and those of KerrLight.h, followed ray by ray, for one that does. One for the whole frame, like the sky it draws instead of Sky::draw():
//
//   holes.init(dev); holes.add(body, spec);
//   holes.watch(r, v)                          // GM/c2 and shares of c, see Hole.h; every frame of a fall. rest(): hangs where the camera is
//   each frame, no pass open:   holes.look(dev, body, eye, turn, lamps, seconds)     // eye: metres, axes of the body, +Y the axis of the disc; seconds: of the gas, pace()
//   inside the main pass, after the opaque ground:  if (holes.on()) { holes.draw(dev, camera, w, h, sky, from); sky.draw(..., true); } else sky.draw(...);
//
// What is measured and what is drawn: docs/black-holes.md.
#include "Hole.h"
#include "KerrLight.h"
#include "Sky.h"
#include <chrono>
#include <cstring>
#include <map>

namespace genesis::world {

struct HoleSpec {
    enum Gas { None, Thin, Hot };       // Thin: a flat disc that shines by its heat; Hot: a thick clear cloud, seen by radio telescopes
    double metre=1477;                  // GM/c2, m
    Gas gas=None;
    double watts=0;                     // of a thin disc: its heat follows from it
    double peak=0, even=0;              // of a thin disc drawn after a film: K of its hottest ring instead of watts; 0..1, how much is taken off what its motion does to its light
    double inner=6, outer=30;           // of the gas, GM/c2
    double spin=0;                      // 0..1; it turns about +Y the way the gas goes, as the right hand does. inner is then set by add() for a thin disc
    double crowd=0;                     // 0: the sky of the Sun's neighbourhood; above: the drawn sky of the middle of a galaxy, light of its stars
    std::uint32_t seed=1;
};

/// A star near a hole, as its light arrives: body axes of the hole.
struct HoleLamp { Vec at; double radius=0; float light[3]{1,1,1}; };

class Holes {
public:
    static constexpr double kFar=2e5;           // GM/c2: from here on light is bent by less than a pixel and no gas is in sight

    /// What a video card can do. A ray through the gas is dear: a phone draws the bent sky into a small picture of `points` and stretches it.
    struct Quality {
        int steps=30, rim=6;                    // samples along a ray through a hot cloud; rays of a pixel at the rim of the shadow
        double points=0, clear=0;               // clear: where there is no gas
        std::uint32_t crowd=14000; bool fine=true;
        static Quality phone() { Quality q; q.steps=9; q.rim=5; q.points=100e3; q.clear=180e3; q.crowd=4000; q.fine=false; return q; }
    };
    bool init(gfx::Device& dev) { return init(dev,Quality{}); }
    bool init(gfx::Device& dev, const Quality& quality) { while (!prepare(dev,quality,1e9)) {} return ok_; }
    /// The same behind a scene that goes on: call it every frame, it takes about `ms` of each. True when all is there or has failed (ok()).
    /// The driver builds the programs meanwhile; init() in the middle of it does the rest at once.
    bool prepare(gfx::Device& dev, const Quality& quality, double ms) {
        if (stage_==kReady) return true;
        const auto begun=std::chrono::steady_clock::now(); const auto late=[&] { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count()>=ms; };
        const bool behind=ms<1e6;
        if (!stage_) {
            if (behind) dev.setDeferredShaderBuild(true);
            ok_=programs(dev,quality); if (behind) dev.setDeferredShaderBuild(false);
            stage_=ok_ ? 1 : kReady; return !ok_;
        }
        for (;stage_==1;) { if (rows_.step()) stage_=2; else if (late()) return false; }
        for (;stage_==2;) { if (smoke_.valid()) stage_=3; else if (puffs_>=512) { ok_=false; stage_=kReady; return true; } else { smoke(dev); if (late()) return false; } }
        if (stage_==3) {
            ways_=table(dev,hole::Ways::kWidth,hole::Ways::kRows*2,rows_.texels.data()); rays_=table(dev,hole::Rays::kWidth,2,nullptr); images_=table(dev,hole::Images::kWidth,1,nullptr);
            rows_={}; ok_=ways_.valid() && rays_.valid() && images_.valid(); stage_=ok_ ? 4 : kReady; if (behind) return !ok_;
        }
        if (behind) {
            using S=gfx::Device::PipelineColorWarmStatus; bool waits=false; dev.setDeferredShaderBuild(true);
            for (const auto p:{lensPipe_,starPipe_,sheetPipe_,smallPipe_,lensTurnsPipe_,starTurnsPipe_,smallTurnsPipe_}) waits=waits || (p.valid() && dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA16F)==S::Pending);
            dev.setDeferredShaderBuild(false); if (waits) return false;
        }
        stage_=kReady; return true;
    }
    bool ok() const { return ok_; }
private:
    static constexpr int kReady=5;
    int stage_=0, puffs_=0; bool ok_=false; hole::Ways rows_; std::vector<std::uint8_t> puff_;
    bool programs(gfx::Device& dev, const Quality& quality) {
        quality_=quality;
        const std::string rays=std::string(kBlock)+kRaysGlsl, full=rays+Sky::milky()+"#define STEPS "+std::to_string(quality.steps)+"\n#define RIM "+std::to_string(quality.rim)+"\n"+(quality.fine ? "#define FINE\n#define LAYERS 3\n" : "#define LAYERS 1\n")+kGasGlsl+kHeavenGlsl+kLensF, star=rays+(quality.fine ? "#define TWO 1\n" : "#define TWO 0\n")+kStarV;       // every star has a second image on the other side of the hole, mostly too faint to see: a phone leaves it out
        const auto shader=[&](const std::string& v, const std::string& f, int textures, const char* name) {
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=1; d.label=name;
            const auto h=dev.createShader(d); if (!h.valid()) error_=std::string(name)+": "+std::string(dev.lastError()); return h;
        };
        lensShader_=shader(std::string(kBlock)+kLensV,full,5,"Hole sky"); starShader_=shader(star,kStarF,4,"Hole stars");
        const std::string light=std::string(quality.fine ? "#define FINE\n#define WAYS 110\n#define PACE .13\n#define AGAIN 8\n" : "#define WAYS 72\n#define PACE .2\n#define AGAIN 4\n")+kKerrGlsl;
        lensTurns_=shader(std::string(kBlock)+kLensV,rays+light+Sky::milky()+"#define RIM "+std::to_string(quality.rim)+(quality.fine ? "\n#define LAYERS 3\n" : "\n#define LAYERS 1\n")+kGasGlsl+kHeavenGlsl+kLensTurnsF,5,"Hole sky that turns");
        starTurns_=shader(rays+light+(quality.fine ? "#define TWO 1\n" : "#define TWO 0\n")+kStarV,kStarF,4,"Hole stars that turn"); if (!lensTurns_.valid() || !starTurns_.valid()) return false;
        if (quality.points>0) { sheetShader_=shader(kSheetV,kSheetF,1,"Hole sheet"); if (!sheetShader_.valid()) return false; }
        if (!lensShader_.valid() || !starShader_.valid()) return false;
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true;
        p.shader=lensShader_; p.indexType=gfx::IndexType::None; p.label="Hole sky"; lensPipe_=dev.createPipeline(p); p.shader=lensTurns_; p.label="Hole sky that turns"; lensTurnsPipe_=dev.createPipeline(p); p.shader=lensShader_;
        if (quality.points>0) {
            p.shader=sheetShader_; p.label="Hole sheet"; sheetPipe_=dev.createPipeline(p);
            auto q=p; q.shader=lensShader_; q.blend=gfx::BlendMode::Opaque; q.depthTest=false; q.label="Hole sky, small"; smallPipe_=dev.createPipeline(q); q.shader=lensTurns_; q.label="Hole sky that turns, small"; smallTurnsPipe_=dev.createPipeline(q); if (!sheetPipe_.valid() || !smallPipe_.valid()) return false;
        }
        p.shader=starShader_; p.indexType=gfx::IndexType::UInt16; p.label="Hole stars"; starPipe_=dev.createPipeline(p); p.shader=starTurns_; p.label="Hole stars that turn"; starTurnsPipe_=dev.createPipeline(p);
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="Hole"; quad_=dev.createBuffer(b);
        return lensPipe_.valid() && starPipe_.valid() && lensTurnsPipe_.valid() && starTurnsPipe_.valid() && quad_.valid();
    }
public:
    const std::string& error() const { return error_; }
    void add(int body, HoleSpec s) { whole_[body]=s.spin; deep_[body]=kerr::horizon(std::min(s.spin,kerr::kMost))-kerr::horizon(s.spin); s.spin=std::clamp(s.spin,0.,kerr::kMost); if (s.spin>0 && s.gas==HoleSpec::Thin) s.inner=kerr::steady(s.spin); specs_[body]=s; }
    void remove(int body) { specs_.erase(body); whole_.erase(body); deep_.erase(body); }
    const HoleSpec* spec(int body) const { const auto i=specs_.find(body); return i==specs_.end() ? nullptr : &i->second; }

    /// As it was given: the picture goes no further than kerr::kMost, the clocks of Fall.h do.
    double spin(int body) const { const auto i=whole_.find(body); return i==whole_.end() ? 0 : i->second; }

    void watch(double r, double v) { watched_=true; r_=r; v_=v; }
    void rest() { watched_=false; }

    /// Works out the light for this frame. body -1 or too far: the hole draws nothing and the sky is Sky's.
    void look(gfx::Device& dev, int body, Vec eye, const Vec turn[3], const std::vector<HoleLamp>& lamps, double seconds) {
        const auto* s=spec(body); on_=false; if (!s) return;
        const double far=length(eye)/s->metre; if (!watched_ && far>std::max(kFar,s->gas==HoleSpec::None ? 0 : s->outer*400)) return;
        const double a=s->spin, y=length(eye)>0 ? std::clamp(normalize(eye).y,-1.,1.) : 0, r=watched_ ? r_+deep_[body] : std::max(far,kerr::horizon(a)*1.00025), v=watched_ ? v_ : a>0 ? kerr::Eye::hover(a,r,y) : hole::hover(r);
        if (std::fabs(r-madeR_)>1e-7*r || v!=madeV_ || a!=madeA_ || (a>0 && std::fabs(y-madeY_)>1e-7)) {      // from a planet every step of the eye changes r by a hair, and no ray with it
            // Beside a hole that turns the tables are only a first guess of where a star is seen: those of a hole at rest that pulls as hard here.
            double like=r; if (a>0) { turned_=kerr::Eye(a,r,y,v); turned_.edge(); like=2/(turned_.beta()*turned_.beta()); } madeA_=a; madeY_=y;
            const hole::Eye e(like,v); shadow_.make(e); if (a>0) for (int i=0;i<kerr::Eye::kRim;++i) shadow_.texels[std::size_t(i)*4+3]=float(turned_.rim()[std::size_t(i)]); image_.make(shadow_); base_=e.base(); slope_=e.slope(); madeR_=r; madeV_=v;
            dev.updateTexture(rays_,0,0,hole::Rays::kWidth,2,shadow_.texels.data(),hole::Rays::kWidth*16); dev.updateTexture(images_,0,0,hole::Images::kWidth,1,image_.texels.data(),hole::Images::kWidth*16);
        }
        if (s->crowd>0 && crowdOf_!=body) crowd(dev,body,*s);
        on_=true; now_=s; body_=body; out_=length(eye)>0 ? normalize(eye) : Vec{0,1,0}; from_=far; for (int i=0;i<3;++i) turn_[i]=turn[i];
        lamp_=HoleLamp{}; double best=0;        // the one that looks largest
        for (const auto& l:lamps) { const double d=length(l.at), a=l.radius/std::max(d,l.radius); if (a>best) { best=a; lamp_=l; } }
        clock_=seconds*299792458./s->metre;
    }
    bool on() const { return on_; }
    /// The far galaxies as points (Galaxies::points): bent with the rest of the sky, hidden by the hole and its gas. key: another one asks for another list.
    bool knows(double key) const { return key==awayKey_; }
    void away(gfx::Device& dev, double key, std::vector<float> all) {
        awayKey_=key; if (away_.valid()) dev.destroyTexture(away_); away_={}; aways_=std::uint32_t(all.size()/4); if (!aways_) return;
        const int h=int((aways_+511)/512); all.resize(std::size_t(h)*512*4); away_=table(dev,512,h,all.data());
    }
    std::size_t aways() const { return quality_.fine ? 6000 : 1500; }
    /// A thing at v from the eye, m, in the axes of the hole: behind the shadow or behind a thick disc. Bodies, names and lines are drawn straight and must ask.
    bool hides(Vec v) const {
        if (!on_) return false;
        const Vec e=out_*(from_*now_->metre); const double d=length(v), t=-dot(e,v)/std::max(d*d,1e-9); const bool beyond=t>0 && t<1;
        if (beyond && std::acos(std::clamp(-dot(out_,v)/std::max(d,1e-9),-1.,1.))<shadow()) return true;
        if (now_->gas!=HoleSpec::Thin) return false;
        // The far half of a disc is seen bent up over the hole, about as high as the disc is wide.
        const double wide=now_->outer*now_->metre; if (beyond && now_->outer<100 && length(e+v*t)<wide*.5) return true;
        const double s=std::fabs(v.y)>1e-9 ? -e.y/v.y : -1; return s>0 && s<1 && length(e+v*s)<wide*.7;
    }
    int body() const { return on_ ? body_ : -1; }
    /// Half the angle of the shadow, radians; the mean all round for a hole that turns.
    double shadow() const { return madeA_>0 ? turned_.half() : shadow_.edge; }
    /// Seconds at the hole in one of ours, and the page must say so: the way round a giant takes hours and years, so its gas is shown faster;
    /// at the edge of a disc round a hole left by a star it takes hundredths of a second, so that one is shown slower. 1: true.
    double pace(int body) const { const auto* s=spec(body); if (!s || s->gas==HoleSpec::None) return 1; const double k=s->metre/299792458./.4; return s->metre>1e8 ? std::max(k,1.) : k; }
    /// The gas is seen moving: frames are needed.
    bool alive() const { return on_ && now_->gas!=HoleSpec::None; }

    /// After look(), no pass open: a phone draws the bent sky here. The same arguments as of draw().
    void prepare(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, const Sky& sky, const Axes& own, Vec eye) {
        small_=false; if (!on_ || quality_.points<=0 || !sky.picture(Sky::MilkyWay).valid()) return;
        const double k=std::sqrt((now_->gas==HoleSpec::None ? quality_.clear : quality_.points)/std::max(double(width)*height,1.)); if (k>=.9) return;
        const int w=std::max(int(width*k),16), h=std::max(int(height*k),16);
        if (w!=sheetW_ || h!=sheetH_) {
            if (sheet_.valid()) dev.destroyTexture(sheet_);
            gfx::TextureDesc t; t.width=sheetW_=w; t.height=sheetH_=h; t.renderTarget=true; if (dev.supports(gfx::PixelFormat::RGBA16F)) t.format=gfx::PixelFormat::RGBA16F; t.label="Hole sheet"; sheet_=dev.createTexture(t);
        }
        if (!sheet_.valid()) return;
        const Uniforms u=numbers(dev,camera,w,h,own,eye); gfx::PassDesc p; p.colorTarget=sheet_; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=p.clearColor[3]=0; dev.beginPass(p); lens(dev,now_->spin>0 ? smallTurnsPipe_ : smallPipe_,u,sky); dev.endPass(); small_=true;
    }
    /// own: rows, the hole's axes in space. eye: from the Sun, m.
    /// dark: 1 in space, less under the lit sky of a planet, where stars drown. away: the same for the galaxies of away().
    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, const Sky& sky, const Axes& own, Vec eye, double dark=1, double away=0) {
        if (!on_ || !sky.picture(Sky::MilkyWay).valid()) return;
        Uniforms u=numbers(dev,camera,width,height,own,eye); const float dense=now_->crowd>0 ? u.size[2]/float(now_->crowd) : 0, home=u.galaxy[0][3];
        const auto stars=[&](gfx::TextureHandle places, std::uint32_t count, Vec from, const Axes& axes, float strength) {
            if (!places.valid() || !count || strength<=.003f) return;
            put(u.home,from,strength); const Vec e[3]{{1,0,0},{0,1,0},{0,0,1}}; for (int i=0;i<3;++i) put(u.space[i],axes.in(e[i]),0);
            dev.setPipeline(now_->spin>0 ? starTurnsPipe_ : starPipe_); dev.setUniforms(0,&u,sizeof u); dev.setTexture(0,places); dev.setTexture(1,rays_); dev.setTexture(2,ways_); dev.setTexture(3,images_); dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,quality_.fine ? count*2 : count);
        };
        stars(sky.places(),std::uint32_t(sky.count()*sky.keep),eye*(1/Sky::kPc),own,home*float(dark)); if (now_->crowd>0) stars(crowd_,crowds_,{},Axes{},dense*float(dark));
        stars(away_,aways_,{},own,float(away*dark));
        // Over the stars: a disc hides those behind it.
        if (small_) { dev.setPipeline(sheetPipe_); dev.setTexture(0,sheet_); dev.draw(3); } else lens(dev,now_->spin>0 ? lensTurnsPipe_ : lensPipe_,u,sky);
    }
    void shutdown(gfx::Device& dev) {
        for (auto* p:{&lensPipe_,&starPipe_,&sheetPipe_,&smallPipe_,&lensTurnsPipe_,&starTurnsPipe_,&smallTurnsPipe_}) if (p->valid()) dev.destroyPipeline(*p);
        for (auto* s:{&lensShader_,&starShader_,&sheetShader_,&lensTurns_,&starTurns_}) if (s->valid()) dev.destroyShader(*s);
        for (const auto& t:{ways_,rays_,images_,crowd_,smoke_,sheet_,away_}) if (t.valid()) dev.destroyTexture(t);
        if (quad_.valid()) dev.destroyBuffer(quad_);
        *this=Holes{};
    }

private:
    static constexpr double kCycle=56;         // GM/c3: a pattern of the gas winds up for so long before the next one takes its place
    struct Uniforms { float right[4], up[4], back[4], eye[4], ray[4], size[4], gas[4], heat[4], lamp[4], light[4], galaxy[3][4], clip[3][4], space[3][4], home[4], spin[4], way[4]; };
    static void put(float* f, Vec a, double w) { f[0]=float(a.x); f[1]=float(a.y); f[2]=float(a.z); f[3]=float(w); }
    void lens(gfx::Device& dev, gfx::PipelineHandle pipe, const Uniforms& u, const Sky& sky) {
        dev.setPipeline(pipe); dev.setUniforms(0,&u,sizeof u); dev.setTexture(0,sky.picture(Sky::MilkyWay)); dev.setTexture(1,rays_); dev.setTexture(2,ways_); dev.setTexture(3,images_); dev.setTexture(4,smoke_); dev.draw(3);
    }
    Uniforms numbers(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, const Axes& own, Vec eye) const {

        const float asp=float(width)/float(std::max(height,1)), th=std::tan(camera.fovY*.5f); const mat4 clip=camera.proj(asp,dev.info().clipDepthZeroToOne)*camera.view(), v=camera.view();
        Uniforms u{};
        // Rows of the camera in the axes of the hole: the picture's rays start there.
        const auto row=[&](int k) { return turn_[0]*double(v.m[k])+turn_[1]*double(v.m[k+4])+turn_[2]*double(v.m[k+8]); };
        const Vec x=row(0), y=row(1), b=row(2), mid=b*-1-x*((camera.lensShift.x+camera.jitter.x)*th*asp)-y*((camera.lensShift.y+camera.jitter.y)*th);       // the smoothing takes the jitter back
        put(u.right,x*(th*asp),clock_>0 ? std::fmod(clock_/kCycle,1.) : 0); put(u.up,y*th,std::fmod(std::floor(clock_/kCycle),64.)); put(u.back,mid,2*th/height); put(u.eye,out_,madeR_);
        u.ray[0]=float(base_); u.ray[1]=float(slope_); u.ray[2]=float(shadow_.edge); u.ray[3]=float(shadow_.narrow); u.size[0]=float(shadow_.reach[0]); u.size[1]=float(shadow_.reach[1]);
        const auto& s=*now_; const double heat=s.peak>0 ? s.peak/(.488*std::pow(s.inner,-.75)) : s.watts>0 ? std::pow(3*s.watts/(8*hole::kPi*5.670374e-8*(s.spin>0 ? 1-kerr::circle(s.spin,s.inner).energy : .057)*s.metre*s.metre),.25) : 0;
        if (s.spin>0) { const auto& t=turned_; const float spin[4]{float(s.spin),float(1/kerr::horizon(s.spin)),float(kerr::steady(s.spin)),float(t.pace0())}, way[4]{float(t.pace1()),float(t.polar()),float(t.round()),float(t.drag())};
            std::copy_n(spin,4,u.spin); std::copy_n(way,4,u.way); u.ray[0]=float(t.base()); u.ray[1]=float(t.slope()); }
        u.size[2]=float(s.crowd*(1-course::smooth(std::log(3e4),std::log(kFar),std::log(std::max(from_,1.))))); u.size[3]=asp;
        u.gas[0]=float(s.gas); u.gas[1]=float(s.inner); u.gas[2]=float(s.outer);
        const double open=s.metre>1e11 ? 1 : std::clamp(std::pow(std::max(madeR_,1.)/60,.3),.55,6.);      // the eye opens far out on a wide disc, where the gas is cooler and dimmer
        u.gas[3]=s.gas==HoleSpec::Thin ? float(1.3*open/warm(s.peak>0 ? s.peak : heat*.488*std::pow(s.inner/6,-.75))) : 1; u.light[3]=float(s.even); u.heat[0]=float(heat); u.heat[1]=s.metre>1e11 ? 1.f : 0.f; u.heat[2]=float(eyes()); u.heat[3]=float(kCycle);
        const float dense=s.crowd>0 ? u.size[2]/float(s.crowd) : 0; const double d=length(lamp_.at); if (d>0) { put(u.lamp,normalize(lamp_.at),std::asin(std::min(lamp_.radius/d,1.))); std::copy_n(lamp_.light,3,u.light); }
        const Vec axis[3]{{1,0,0},{0,1,0},{0,0,1}};
        // In another galaxy there is no Milky Way, only the stars of its middle.
        const float home=length(eye)<3e21 ? 1-dense : 0;
        for (int i=0;i<3;++i) { put(u.galaxy[i],Sky::toGalaxy(own.out(axis[i])),i ? 1 : home); const float4 c=clip*float4{float(at(turn_[0],i)),float(at(turn_[1],i)),float(at(turn_[2],i)),0}; u.clip[i][0]=c.x; u.clip[i][1]=c.y; u.clip[i][2]=c.z; u.clip[i][3]=c.w; }
        return u;
    }
    gfx::TextureHandle smoke_;
    std::map<int,HoleSpec> specs_; std::map<int,double> deep_, whole_;       // deep_: how much higher the drawn horizon lies than one of a hole that turns still faster than can be drawn; whole_: its own spin
    const HoleSpec* now_=nullptr;
    int body_=-1, crowdOf_=-1;
    bool on_=false, watched_=false;
    kerr::Eye turned_{0,1e3,0,0}; double r_=0, v_=0, madeR_=-1, madeV_=0, madeA_=-1, madeY_=2, base_=1, slope_=0, from_=0, clock_=0;
    hole::Rays shadow_; hole::Images image_;
    HoleLamp lamp_;
    Vec out_{0,1,0}, turn_[3];
    Quality quality_; bool small_=false; int sheetW_=0, sheetH_=0; gfx::TextureHandle sheet_;
    gfx::ShaderHandle lensShader_, starShader_, sheetShader_, lensTurns_, starTurns_;
    gfx::PipelineHandle lensPipe_, starPipe_, sheetPipe_, smallPipe_, lensTurnsPipe_, starTurnsPipe_, smallTurnsPipe_;
    gfx::BufferHandle quad_;
    gfx::TextureHandle ways_, rays_, images_, crowd_;
    std::uint32_t crowds_=0, aways_=0; gfx::TextureHandle away_; double awayKey_=0;
    std::string error_;

    static double at(Vec v, int i) { return i==0 ? v.x : i==1 ? v.y : v.z; }
    /// Green light of a body this hot against one of 6500 K.
    static double warm(double kelvin) { return std::expm1(26160/6500.)/std::expm1(26160/std::max(kelvin,300.)); }
    /// An eye gets used to a sky that is all blue and bright; beside a hole without gas it opens up, there is nothing else to look at.
    double eyes() const { const double dark=now_->gas==HoleSpec::None ? 1+2.4*(1-course::smooth(std::log(2e3),std::log(kFar),std::log(std::max(from_,1.)))) : 1;
        const double g=1/std::max(base_+slope_*std::cos((shadow_.edge+hole::kPi)/2),1e-3); return dark/std::max(1.,std::pow(warm(5500*g)/warm(5500),.45)); }
    /// Smoke that repeats: r soft clouds, g sharp threads.
    /// Eight rows more of the picture of gas; the last ones make the texture.
    void smoke(gfx::Device& dev) {
        constexpr int N=512; auto& all=puff_; all.resize(N*N*4);
        const auto noise=[](double x, double y, int cells, std::uint32_t seed) {
            const int i=int(x), j=int(y); const double u=x-i, v=y-j, a=u*u*u*(u*(u*6-15)+10), b=v*v*v*(v*(v*6-15)+10);
            const auto g=[&](int p, int q, double dx, double dy) { std::uint32_t h=std::uint32_t(p%cells)*374761393u+std::uint32_t(q%cells)*668265263u+seed*2246822519u; h=(h^h>>13)*1274126177u; h^=h>>16; const double w=h*(2*hole::kPi/4294967296.); return std::cos(w)*dx+std::sin(w)*dy; };
            return std::lerp(std::lerp(g(i,j,u,v),g(i+1,j,u-1,v),a),std::lerp(g(i,j+1,u,v-1),g(i+1,j+1,u-1,v-1),a),b);
        };
        for (int y=puffs_;y<puffs_+8;++y) for (int x=0;x<N;++x) {
            double soft=0, sharp=0, k=.5; for (int o=0,c=4;o<5;++o,c*=2,k*=.55) { const double n=noise(double(x)/N*c,double(y)/N*c,c,std::uint32_t(o+1)), m=noise(double(x)/N*c,double(y)/N*c,c,std::uint32_t(o+31)); soft+=n*k; sharp+=(1-std::min(std::fabs(m)*2.6,1.))*k; }
            all[std::size_t(y*N+x)*4]=std::uint8_t(std::clamp(.5+soft*.95,0.,1.)*255); all[std::size_t(y*N+x)*4+1]=std::uint8_t(std::clamp(sharp*.95,0.,1.)*255);
        }
        if ((puffs_+=8)<N) return;
        gfx::TextureDesc t; t.width=t.height=N; t.data=all.data(); t.mipmaps=true; t.repeat=true; t.label="Hole smoke"; smoke_=dev.createTexture(t); if (!smoke_.valid()) error_="Hole smoke"; std::vector<std::uint8_t>().swap(all);
    }
    static gfx::TextureHandle table(gfx::Device& dev, int w, int h, const float* data) {
        gfx::TextureDesc t; t.width=w; t.height=h; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.data=data; t.label="Hole"; return dev.createTexture(t);
    }
    /// The stars of the middle of a galaxy, parsecs from the hole. Drawn: nobody has seen them one by one from there.
    void crowd(gfx::Device& dev, int body, const HoleSpec& q) {
        std::uint32_t s=q.seed*2654435761u|1; const auto rnd=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
        crowds_=quality_.crowd; std::vector<float> all(512*28*4);
        for (std::uint32_t i=0;i<crowds_;++i) {
            const double z=rnd()*2-1, a=rnd()*2*hole::kPi, d=.05+std::pow(rnd(),.6)*1.4, k=std::sqrt(1-z*z); auto* p=&all[i*4];
            p[0]=float(k*std::cos(a)*d); p[1]=float(z*d); p[2]=float(k*std::sin(a)*d);
            const double seen=std::clamp(5.6-1.25*std::pow(-std::log(std::max(rnd(),1e-9)),1.1),-2.2,6.);       // so bright here: absolute = seen - 5 lg(d/10)
            p[3]=float(std::floor((seen-5*std::log10(d/10)+12)*8)+(rnd()<.12 ? .24+rnd()*.08 : .48+rnd()*.3));
        }
        if (crowd_.valid()) dev.destroyTexture(crowd_);
        crowd_=table(dev,512,28,all.data()); crowdOf_=body;
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uRight,uUp,uBack,uEye,uRay,uSize,uGas,uHeat,uLamp,uLight,uGalaxy[3],uClip[3],uSpace[3],uHome,uSpin,uWay; };\n"
        // HLSL: Direct3D (world.js puts 1 here). Its compiler writes out every call of a function and every loop whose number of turns it knows: there each long function is called in one place, and TIMES() asks the block how often.
        "#define HLSL 0\n#if HLSL\n#define TIMES(n) ((n)*int(uGalaxy[1].w))\n#else\n#define TIMES(n) (n)\n#endif\n";
    // The tables of Hole.h read back. tex1: Rays, tex2: Ways, tex3: Images.
    static constexpr const char* kRaysGlsl=R"(
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2D tex3;
vec2 hermite(vec2 p,vec2 q,float t,float h){ float s=1.-t; return vec2(p.x*(1.+2.*t)*s*s+q.x*t*t*(3.-2.*t)+h*(p.y*t*s*s-q.y*t*t*s),mix(p.y,q.y,t)); }
// Turn of the ray over the angle a, its slope, and the angle back from the eye.
vec3 turned(float a,float row){ float k=row>.5?uSize.y:uSize.x, off=abs(a-uRay.z), c=clamp(log(1.+off/uRay.w)/k,0.,1.)*383.; int i=min(int(c),382), j=int(row+.5); vec3 p=texelFetch(tex1,ivec2(i,j),0).xyz, q=texelFetch(tex1,ivec2(i+1,j),0).xyz; c-=float(i); vec2 r=hermite(p.xy,q.xy,c,1./383.); return vec3(r.x,r.y/((off+uRay.w)*k),mix(p.z,q.z,c)); }
// Where a ray is on its way: 1/r at the angle s from infinity; and before, once a ray, its rows of the table and its whole angle.
struct Path { float b,y,whole,near; int j; bool leaves; };
Path path(float b){ Path p; p.b=b; p.leaves=b>=5.19615242; float d=p.leaves?1.-5.19615242/b:1.-b/5.19615242, y=clamp(log(1.+d*1095.6332)/7.,0.,1.)*95.; int j=min(int(y),94); p.y=y-float(j); p.j=j+(p.leaves?96:0);
  p.near=smoothstep(1.2,.6,b); p.whole=mix(mix(texelFetch(tex2,ivec2(0,p.j),0).y,texelFetch(tex2,ivec2(0,p.j+1),0).y,p.y),b*.5+b*b*b/192.,p.near); return p; }     // almost straight down: no table is as good as the line itself
float way(Path p,float s){ float x=clamp(s/max(p.whole,1e-6),0.,1.)*191.; int i=min(int(x),190); x-=float(i);
  float u=mix(mix(texelFetch(tex2,ivec2(i,p.j),0).x,texelFetch(tex2,ivec2(i+1,p.j),0).x,x),mix(texelFetch(tex2,ivec2(i,p.j+1),0).x,texelFetch(tex2,ivec2(i+1,p.j+1),0).x,x),p.y); return mix(p.leaves?u/p.b:u,min(s/max(p.b,1e-6),.5),p.near); }
// 1/r at the angle f from the eye: counted from the end of the way that is nearer, for far out a hair of angle is a long way. w: of turned().
float spot(Path p,vec3 w,float f,bool sky){ return way(p,sky?min(w.x-f,w.z+f):w.x+f); }
// Light of a body so hot, 6500 K is white 1; and what becomes of starlight when its frequency grows g times.
vec3 heat(float k){ return vec3(36.6664,54.9588,115.7639)/(exp(min(vec3(23587.,26160.,30941.)/max(k,150.),vec3(60.)))-1.); }
vec3 shifted(float g){ vec3 c=heat(5500.*g)/heat(5500.); float l=c.g*uHeat.z; return c*uHeat.z*(l>1.?pow(l,-.6):1.); }
)";
    // The same rays as in KerrLight.h, followed from the eye. uSpin: a, 1/r of the horizon, the last steady circle, pace of u; uWay: its part of the way one looks, along the meridian, along the parallel, the pull of the turn.
    static constexpr const char* kKerrGlsl=R"(
struct Ray { float E,L,K,u,du,turn; vec3 n,dn; };
Ray sent(vec3 d){ Ray s; vec3 e=uEye.xyz, x=vec3(e.z,0.,-e.x); float f=length(x); x=f>1e-6?x/f:vec3(1.,0.,0.); vec3 y=cross(e,x); float along=-dot(d,e), up=dot(d,y), on=dot(d,x), a=uSpin.x;
  s.L=-uWay.z*f*on; s.E=uRay.x+uRay.y*along-uWay.w*on; s.K=0.; s.u=1./uEye.w; s.du=uSpin.w+uWay.x*along; s.turn=0.; s.n=e; s.dn=y*(uWay.y*up)+x*(uWay.z*on); s.K=dot(s.dn,s.dn)-a*a*s.E*s.E*e.y*e.y-2.*a*s.L*s.E+a*a*s.E*s.E; return s; }
void bent(Ray s,float u,float du,vec3 n,vec3 dn,out float ddu,out vec3 ddn,out float t){ float a=uSpin.x, v=max(u,0.), q=1.+a*a*u*u, p=s.E*q-a*s.L*u*u, w=sqrt(2.*v/q), g=a*a*s.E*s.E*n.y;
  ddu=2.*u*a*(a*s.E-s.L)*p-s.K*u*(1.-3.*u+2.*a*a*u*u); ddn=-n*(dot(dn,dn)+g*n.y); ddn.y+=g;
  t=a*s.E-(du<0.?a*(p*p+2.*u*u*u*s.K)/(q*(p-w*du)):a*(p+w*du)/max(1.-2.*u+a*a*u*u,1e-6)); }
#if HLSL
Ray onward(Ray s,float h){ float u=s.u, du=s.du, a, t, su=0., sa=0., st=0.; vec3 n=s.n, dn=s.dn, b, sn=vec3(0.), sb=vec3(0.);
  for(int i=0;i<TIMES(4);++i){ bent(s,u,du,n,dn,a,b,t); float w=i==0||i==3?1.:2., g=i==2?h:h*.5; su+=w*du; sa+=w*a; sn+=w*dn; sb+=w*b; st+=w*t; u=s.u+g*du; n=s.n+g*dn; du=s.du+g*a; dn=s.dn+g*b; }
  h/=6.; s.u+=h*su; s.n+=h*sn; s.du+=h*sa; s.dn+=h*sb; s.turn+=h*st; return s; }
#else
Ray onward(Ray s,float h){ float a1,a2,a3,a4,t1,t2,t3,t4; vec3 b1,b2,b3,b4; float g=h*.5; bent(s,s.u,s.du,s.n,s.dn,a1,b1,t1); float d2=s.du+g*a1; vec3 v2=s.dn+g*b1; bent(s,s.u+g*s.du,d2,s.n+g*s.dn,v2,a2,b2,t2); float d3=s.du+g*a2; vec3 v3=s.dn+g*b2;
  bent(s,s.u+g*d2,d3,s.n+g*v2,v3,a3,b3,t3); float d4=s.du+h*a3; vec3 v4=s.dn+h*b3; bent(s,s.u+h*d3,d4,s.n+h*v3,v4,a4,b4,t4); h/=6.;
  s.u+=h*(s.du+2.*(d2+d3)+d4); s.n+=h*(s.dn+2.*(v2+v3)+v4); s.du+=h*(a1+2.*(a2+a3)+a4); s.dn+=h*(b1+2.*(b2+b3)+b4); s.turn+=h*(t1+2.*(t2+t3)+t4); return s; }
#endif
float stride(Ray s){ return PACE/(length(s.dn)+3.*abs(s.du)+1e-9); }
vec3 carried(vec3 n,float t){ float c=cos(t), k=sin(t); return vec3(n.x*c+n.z*k,n.y,n.z*c-n.x*k); }
bool ends(Ray s){ return s.du>0. && s.u>=uSpin.y*.999; }
// Out at infinity: the last bit is a straight line.
vec3 far_(Ray s){ return normalize(carried(normalize(s.n-s.dn*(s.u/min(s.du,-1e-9))),s.turn)); }
bool goes(vec3 d,out vec3 far,out float E){ Ray s=sent(d); E=s.E; far=s.n; if(E<=1e-6)return false;
  for(int i=0;i<TIMES(WAYS);++i){ float h=stride(s); bool last=s.du<0. && -s.u>=h*s.du; if(last)h=-s.u/s.du; s=onward(s,h); if(s.u<=0. || last){ far=far_(s); return true; } if(ends(s))return false; } return false; }
float rim_(vec3 d){ vec3 e=uEye.xyz, x=vec3(e.z,0.,-e.x); float f=length(x); x=f>1e-6?x/f:vec3(1.,0.,0.); float t=fract(atan(dot(d,cross(e,x)),dot(d,x))*.159154943+1.)*256.; int i=int(t); return mix(texelFetch(tex1,ivec2(i&255,0),0).w,texelFetch(tex1,ivec2((i+1)&255,0),0).w,t-float(i)); }
)";
    static constexpr const char* kSheetV="out vec2 vT; void main(){ vT=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vT*2.-1.,.99996,1.); }\n";
    static constexpr const char* kSheetF="uniform sampler2D tex0; in vec2 vT; layout(location=0) out vec4 o; void main(){ vec2 p=.4/vec2(textureSize(tex0,0)); o=.25*(textureLod(tex0,vT+p,0.)+textureLod(tex0,vT-p,0.)+textureLod(tex0,vT+vec2(p.x,-p.y),0.)+textureLod(tex0,vT+vec2(-p.x,p.y),0.)); }\n";
    static constexpr const char* kLensV=R"(
out vec3 vD;
void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=uRight.xyz*q.x+uUp.xyz*q.y+uBack.xyz; gl_Position=vec4(q,.99996,1.); }
)";
    static constexpr const char* kGasGlsl=R"(
uniform sampler2D tex4;
float wave(vec2 p,float cells){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); vec4 y=vec4(i.y,i.y,i.y+1.,i.y+1.), x=mod(vec4(i.x,i.x+1.,i.x,i.x+1.),cells); vec4 h; for(int k=0;k<4;++k)h[k]=float(mixed(uvec2(ivec2(int(x[k]),int(y[k])+4096)),uint(uGas.w*977.)+7u)&65535u)/65535.; return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y); }
// Threads of gas drawn out by the turning: two patterns, each fades before it is wound up into rings. Mean about 1.
float threads(float r,float a,float z,float px){ float s=0., turn=uHeat.w*.159154943/(pow(r,1.5)+uSpin.x), y=log(r); for(int k=0;k<TIMES(2);++k){ float x=uRight.w+float(k)*.5, t=fract(x), n=uUp.w+(x>=1.?1.:0.)+float(k)*.43, w=1.-abs(2.*t-1.);
    float q=a*.159154943+turn*(t-.5)-.33*y, l=log2(max(px*512./r,1e-3)); vec2 c=vec2(q*2.,y*.8+n*.37+z*.13); float big=textureLod(tex4,c,l-1.).r; vec4 f=textureLod(tex4,vec2(q*5.+big*.12,y*2.1-n*.61+z*.4),l+.6);
#ifdef FINE
    s+=w*(.45*big+.35*f.g+.2*textureLod(tex4,vec2(q*11.,y*4.3+n*.23-z),l+1.7).g); }
#else
    s+=w*(.45*big+.55*f.g); }
#endif
    return exp(8.5*(s-.57)); }
// Frequency far away over that of the gas, see hole::gas().
float gas(float r,float b,float side,bool outward){ if(r>=6.)return sqrt(1.-3./r)/(1.-side*pow(r,-1.5));
  float f=1.-2./r, e=.94280904, l=3.46410162, v=sqrt(max(e*e-f*(1.+l*l/(r*r)),0.)), p=sqrt(max(1.-f*b*b/(r*r),0.)); return f/max(e-side*l/(r*r)*f+(outward?1.:-1.)*p*v,1e-4); }
)";
    static constexpr const char* kHeavenGlsl=R"(
// The middle of a galaxy: old stars without number, clouds of gas and dust before them. Drawn; the lens draws them out into arcs.
float veil(vec3 d,float k,float l){ vec3 w=d*d; w*=w; return dot(vec3(textureLod(tex4,d.yz*k+.31,l).r,textureLod(tex4,d.zx*k+.57,l).r,textureLod(tex4,d.xy*k+.83,l).r),w)/(w.x+w.y+w.z); }
vec3 clouds(vec3 d,float px){ float l=log2(max(px*512.,1e-3)), a=veil(d,.33,l-1.6), b=veil(d.zxy,.9,l), dust=smoothstep(.42,.7,a*.7+b*.35), gas=smoothstep(.5,.85,veil(d.yzx,.5,l-1.)*.75+b*.3); return vec3(1.,.72,.46)*(.03+.3*dust*dust)+vec3(1.,.34,.2)*gas*.35; }
// The sky from `far`, as wide as a pixel is there; across, along: how much the lens shrinks it both ways.
vec3 heaven(vec3 far,float E,float wide,float across,float along,float px){
    vec3 m=vec3(0.); if(uGalaxy[0].w>0.)m=milky(normalize(uGalaxy[0].xyz*far.x+uGalaxy[1].xyz*far.y+uGalaxy[2].xyz*far.z),clamp(wide,1e-6,.5),smoothstep(.45,.9,min(across,along)/max(max(across,along),1e-6))-1.)*uGalaxy[0].w; 
    m*=mix(vec3(1.),vec3(1.12,.9,.62),smoothstep(.035,.062,min(m.r,m.b)));       // the photograph is burnt out in the bulge of the Galaxy and the lens makes that large: the colour of its old stars is put back
    if(uSize.z>0.)m+=clouds(far,wide)*uSize.z;
    vec3 bend=shifted(1./E), l=m*bend;
    if(uLamp.w>0.){ float x=2.*asin(min(length(far-uLamp.xyz)*.5,1.)), R=max(uLamp.w,uBack.w*.8), y=x/R, soft=max(px*max(across,along),1e-7)/R, mu=sqrt(max(1.-y*y,0.));       // the star beside: darker at its rim; around it what a lens adds
      l+=bend*uLight.rgb/(1.+soft*soft)*(mix(2.,.55,smoothstep(.02,.25,R))*smoothstep(1.+soft,1.-soft,y)*(1.-.6*(1.-mu))+.5*exp(-max(x-R,0.)*1.6/min(R,.02))+.012*exp(-max(x-R,0.)*7.)); }
    return l; }
)";
    static constexpr const char* kLensF=R"(
in vec3 vD; layout(location=0) out vec4 o;
// 1/r at the angle f from the eye, on the ray so far beyond the rim.
float beside(float off,float f){ float a=uRay.z+off, E=max(uRay.x+uRay.y*cos(a),1e-6); return spot(path(uEye.w*sin(a)/E),turned(a,off>0.?1.:0.),f,off>0.); }
// Light and cover along the ray that is `aside` pixels farther from the centre of the shadow than the middle of this pixel. px: radians.
vec4 ray(float aside,float fine,float px){
  vec3 d=normalize(vD), e=uEye.xyz; float ca=-dot(d,e); vec3 t=d+e*ca; float sa=length(t), a=atan(sa,ca); t=sa>1e-7?t/sa:normalize(cross(e,vec3(.3,.5,.81)));
  if(fine<1.){ a=max(a+aside*px,1e-6); sa=sin(a); ca=cos(a); }
  if(abs(a-uRay.z)<px*.45*fine){ a=uRay.z+(a>uRay.z?.45:-.45)*px*fine; sa=sin(a); ca=cos(a); }      // light that goes round and round is finer than a pixel
  float E=uRay.x+uRay.y*ca, rim=a-uRay.z, b=uEye.w*sa/max(E,1e-6); bool sky=rim>0.; vec3 c=vec3(0.); float cover=0.;
  vec3 w=turned(a,sky?1.:0.); float turn=w.x, end=turn, whole=0.; bool deep=!sky && uEye.w<3., seen=E>1e-6 && (sky || (uEye.w>2. && (deep || b<5.19615242)));
  Path way_; if(seen && !deep)way_=path(b);
  if(!sky && seen && !deep){ whole=way_.whole; turn=mix(b/uEye.w,turn,smoothstep(.6,1.2,b)); end=max(whole-turn,0.); }
  // The gas in front, from the eye outwards. An eye that sees everything too bright narrows.
  float open=pow(1./max(E,1e-3),2.6); open=1./(.6+.4*open);
  if(seen && uGas.x>.5 && !(deep && uGas.x<1.5)){ float first=atan(-e.y,t.y), side=-b*(e.z*t.x-e.x*t.z); if(first<0.)first+=3.14159265;
    if(uGas.x<1.5){
      // What lies on this side of the hole knows nothing of the rim, where the tables are least sure: there it is taken between the rays on both sides.
      float band=max(4.*px,.03*sin(uRay.z)); bool brim=abs(rim)<band;
      // The gas stands over the middle of the disc in shreds: layers one under another on the side the ray comes from, the last is dense. up: height over r.
      float lean=max(length(vec2(e.y,t.y)),1e-4);
      for(int k=0;k<TIMES(3*LAYERS);++k){ int layer=k%LAYERS; float up=.022*float(LAYERS-1-layer), x=up/lean; if(x>.98)continue; float f=first+3.14159265*float(k/LAYERS)-asin(x); if(f>=end || cover>.995)break; if(f<=0.)continue;
        float s=sky?turn-f:turn+f, q=spot(way_,w,f,sky); if(brim && f<1.9)q=mix(beside(-band,f),beside(band,f),rim/(2.*band)+.5); float r=1./max(q,1e-9); if(r<uGas.y || r>uGas.z || (!sky && r>uEye.w*1.01))continue;
        bool outward=!sky || (b>=5.19615242 && s>way_.whole*.5); float still=sqrt(1.-3./r)/E, g=gas(r,b,side,outward)/E, T=uHeat.x*pow(r,-.75)*pow(max(1.-sqrt(uGas.y/r),0.),.25); vec3 p=e*cos(f)+t*sin(f);
        float away=sqrt(max(r*r+uEye.w*uEye.w-2.*r*uEye.w*cos(f),0.)), n=threads(r,atan(p.z,p.x),float(LAYERS-1-layer)*.37,px*max(max(away,1.2*r*r*abs(sin(f))/(uEye.w*max(sa*sa,1e-7)*(1.-x))),k>=LAYERS?r/max(abs(rim)*lean,px):0.));      // a pixel along the disc, far off it is long
        float m=smoothstep(uGas.y,uGas.y*1.03,r)*smoothstep(uGas.z,uGas.z*.6,r*(1.25-.25*min(n,2.))); if(layer<LAYERS-1)m*=smoothstep(.75,.2,x)*smoothstep(.5,2.6,n)*.75;
        g=mix(g,1.,uLight.w);
        // The eye gets used to the heat of the gas, not to its motion: the side that comes nearer stays as much brighter as it is.
        vec3 l=heat(T*g)*uGas.w*(.25+.75*n); float top=max(heat(T*still).g*uGas.w,1e-5); l*=(uHeat.y>.5?pow(top,-.42):pow(top,-.12))*min(open*1.5,1.);
        float lum=l.g; l=mix(l,vec3(lum),.8*smoothstep(.7,3.,lum)); c+=(1.-cover)*m*l; cover+=(1.-cover)*m; } }
    else { float j=.5, ds=min(end,9.4)/float(STEPS), thick=0.; vec3 l=vec3(0.);
      // Closer than 3 the light in the shadow comes up from the very edge, some of it falls back again: its way is followed from the eye step by step.
      float u=1./uEye.w, w1=sa>1e-6?(uRay.y+uRay.x*ca)/(uEye.w*sa):1e6, fall=0., h0=1.;
      for(int k=0;k<TIMES(STEPS);++k){ float f=(float(k)+j)*ds, s=sky?turn-f:turn+f, step_=ds, r; bool outward;
        if(deep){ step_=min(.2,.012/max(abs(w1),1e-6)); if(k==0)h0=j; float d=step_*h0; h0=1.; w1+=.5*d*u*(3.*u-1.); u+=d*w1; w1+=.5*d*u*(3.*u-1.); fall+=d; f=fall; if(u>=.4999)break; r=1./u; outward=w1>0.; }
        else { r=1./max(spot(way_,w,f,sky),1e-9); outward=!sky || (b>=5.19615242 && s>way_.whole*.5); }
        if(r>uGas.z*1.5 || r<2.002 || (!sky && !deep && r>uEye.w*1.01))continue;
        vec3 p=e*cos(f)+t*sin(f); float z=p.y/.34, h=exp(-z*z)*smoothstep(uGas.z*1.4,uGas.z*.5,r); if(h<.004)continue;
        float g=clamp(gas(max(r,2.01),b,side,outward)/E,.02,1e3), n=threads(r,atan(p.z,p.x),z,max(px*uEye.w,.09*step_*r)), v=h*n*(deep?smoothstep(2.002,2.1,r):1.)*pow(r,-2.6)*r*r/max(b,1e-3)*step_*pow(g,2.6); thick+=h*pow(r,-1.6)*r*r/max(b,1e-3)*step_*.02; l+=v*exp(-thick)*mix(vec3(1.,.33,.05),vec3(1.,.62,.28),smoothstep(.5,2.,g)); }
      l*=4.5*open; float top=max(l.r,1e-5); c+=l*(top>1.?pow(top,-.45):1.); cover=1.-exp(-thick)/(1.+3.*min(top,1.)+.6*max(top-1.,0.)); } }      // bright gas also blinds the eye to what is behind it
  if(sky && seen){ vec3 far=e*cos(turn)+t*sin(turn); float across=abs(sin(turn))/max(sa,1e-6), along=abs(w.y), wide=px*clamp(max(sqrt(across*along),fine<1.?along*fine:0.),.4,1e5); vec3 l=heaven(far,E,wide,across,along,px);
    c+=(1.-cover)*l*smoothstep(0.,1.,rim/max(px*.7*fine,1e-9)); }
  return vec4(c,cover); }
void main(){
  vec3 d=normalize(vD); float px=uBack.w/dot(vD,vD)*length(uBack.xyz), off=abs(atan(length(cross(d,uEye.xyz)),-dot(d,uEye.xyz))-uRay.z)/px;
  // At the rim the whole sky and all of the gas are drawn again and again, each time thinner: there a pixel takes the mean of several rays.
  int n=off<(RIM>5?14.:3.)?(RIM>5 && off<4.?4*RIM:RIM):1; vec4 s=vec4(0.); for(int i=0;i<n;++i){ vec4 q=ray(((float(i)+.5)/float(n)-.5)*1.5,1./float(n),px); s+=vec4(min(q.rgb,vec3(12.)),q.a); }
  s/=float(n); o=vec4(rtsEncodeScene(s.rgb),s.a); }
)";
    static constexpr const char* kLensTurnsF=R"(
in vec3 vD; layout(location=0) out vec4 o;
// Frequency far away over that of the gas, see kerr::gas().
float glows(float r,Ray s){ float a=uSpin.x, q=pow(r,-1.5), l=uSpin.z; if(r>=l)return sqrt(max(1.-3./r+2.*a*q,1e-6))/max(s.E*(1.+a*q)-q*s.L,1e-6)*s.E;
  float w=pow(l,-1.5), k=sqrt(1.-3./l+2.*a*w), e=(1.-2./l+a*w)/k, m=sqrt(l)*(1.-2.*a*w+a*a/(l*l))/k, A=r*r+a*a, D=max(A-2.*r,1e-3), P=s.E*A-a*s.L, G=e*A-a*m, c=m-a*e, R=sqrt(max(P*P-D*s.K,0.)), S=sqrt(max(G*G-D*(c*c+r*r),0.));
  return s.E*r*r/max((s.du<0.?(P*P*(c*c+r*r)+G*G*s.K-D*s.K*(c*c+r*r))/max(P*G+R*S,1e-6):(P*G+R*S)/D)-(s.L-a*s.E)*c,1e-6); }
// A step through hot gas: a ray straight down goes round nothing, and still passes through all of the cloud.
float step_(Ray s){ return min(stride(s),1.4*PACE*max(s.u,.6/uGas.z)/max(abs(s.du),1e-9)); }
// Hot gas where the ray is: its light in rgb and how much it hides, both for a unit of Mino time.
// h: the step to the next such place. Threads finer than that step along the ray are blurred, or each place would show as a ring.
vec4 cloud(Ray s,float E,float px,float h){
  float r=1./max(s.u,1e-9); if(r>=uGas.z*1.5 || s.u>=uSpin.y*.995)return vec4(0.); vec3 n=normalize(s.n), p=carried(n,s.turn); float z=n.y/.34, m=exp(-z*z)*smoothstep(uGas.z*1.4,uGas.z*.5,r); if(m<=.004)return vec4(0.);
  float g=clamp(glows(r,s)/E,.02,1e3), way=r*r*E*m, f=threads(r,atan(p.z,p.x),z,max(px*uEye.w,r*max(.09*PACE,.35*h*abs(s.du)/max(s.u,1e-9))));
  return vec4(mix(vec3(1.,.33,.05),vec3(1.,.62,.28),smoothstep(.5,2.,g))*f*smoothstep(uSpin.y*.995,uSpin.y*.95,s.u)*pow(r,-2.6)*way*pow(g,2.6),pow(r,-1.6)*way*.02); }
// Everything on the way of one ray: light and cover of the gas; the place in the sky it ends at, w: 1 when it does. slack: how far beside the rim, rad.
vec4 follow(vec3 d,float px,float slack,out vec4 far,out float E){
  Ray s=sent(d); E=s.E; far=vec4(s.n,0.); vec3 c=vec3(0.); float cover=0., a=uSpin.x, thick=0.; vec3 l=vec3(0.); bool hot=uGas.x>1.5, thin=uGas.x>.5 && !hot; if(E<=1e-6)return vec4(0.);
  float open=pow(1./max(E,1e-3),2.6), wound=0.; open=1./(.6+.4*open); vec4 was=vec4(0.);
#if !HLSL
  if(hot)was=cloud(s,E,px,step_(s));
#endif
  for(int i=0;i<TIMES(WAYS);++i){
    float h=hot?step_(s):stride(s); // a ray straight down goes round nothing, and still passes through all of the cloud
    bool last=s.du<0. && -s.u>=h*s.du; if(last)h=-s.u/s.du; Ray q=onward(s,h);
    if(thin && cover<.995){ float side=s.n.y<0.?-1.:1., y0=side*s.n.y, y1=side*q.n.y;
      for(int k=0;k<TIMES(LAYERS);++k){ float up=.022*float(LAYERS-1-k); if(!(y0>up && y1<=up))continue; if(k==LAYERS-1)wound+=1.;
        // Where within the step: the curve through both ends with their slopes.
        float t=(y0-up)/max(y0-y1,1e-9), m0=side*s.dn.y*h, m1=side*q.dn.y*h; for(int j=0;j<TIMES(2);++j){ float w=1.-t, y=(1.+2.*t)*w*w*y0+t*t*(3.-2.*t)*y1+t*w*w*m0-t*t*w*m1, dy=6.*t*w*(y1-y0)+w*(1.-3.*t)*m0+t*(3.*t-2.)*m1; t=clamp(t-(y-up)/min(dy,-1e-6),0.,1.); }
        float w=1.-t, u=(1.+2.*t)*w*w*s.u+t*t*(3.-2.*t)*q.u+h*(t*w*w*s.du-t*t*w*q.du), r=1./max(u,1e-9); if(r<uGas.y || r>uGas.z)continue;
        vec3 n=normalize((1.+2.*t)*w*w*s.n+t*t*(3.-2.*t)*q.n+h*(t*w*w*s.dn-t*t*w*q.dn)), v=mix(s.dn,q.dn,t), p=carried(n,mix(s.turn,q.turn,t)); Ray z=s; z.du=mix(s.du,q.du,t);
        float g=mix(glows(r,z)/E,1.,uLight.w), x=pow(r,-1.5), still=mix(sqrt(max(1.-3./r+2.*a*x,0.))/(1.+a*x)/E,1.,uLight.w), T=uHeat.x*pow(r,-.75)*pow(max(1.-sqrt(uGas.y/r),0.),.25), lean=abs(v.y)/max(length(vec2(length(v),z.du*r)),1e-6), away=sqrt(max(r*r+uEye.w*uEye.w-2.*r*uEye.w*dot(n,uEye.xyz),0.));
        // Close to the horizon the turn of space draws neighbouring rays apart: a pixel there is wide along the circle, or its threads would fall into dots.
        float pull=abs(q.turn-s.turn)/max(h*(abs(z.du)+.3*u*length(v)),1e-9);
        float f=threads(r,atan(p.z,p.x),float(LAYERS-1-k)*.37,px*max(away,wound>1.?r/max(slack,px):0.)/max(lean,.02)*max(1.,.4*pull*u)), m=smoothstep(uGas.y,uGas.y*1.03,r)*smoothstep(uGas.z,uGas.z*.6,r*(1.25-.25*min(f,2.))); if(k<LAYERS-1)m*=smoothstep(.75,.2,up/max(lean,1e-3))*smoothstep(.5,2.6,f)*.75;
        vec3 b=heat(T*g)*uGas.w*(.25+.75*f); float top=max(heat(T*still).g*uGas.w,1e-5); b*=(uHeat.y>.5?pow(top,-.42):pow(top,-.12))*min(open*1.5,1.); float lum=b.g; b=mix(b,vec3(lum),.8*smoothstep(.7,3.,lum)); c+=(1.-cover)*m*b; cover+=(1.-cover)*m; } }
    s=q; if(s.u<=0. || last){ far=vec4(far_(s),1.); break; }
    if(hot){ vec4 now=cloud(s,E,px,h); if(HLSL==1 && i==0)was=now; vec4 mean=.5*h*(was+now); thick+=mean.w; l+=mean.rgb*exp(-thick); was=now; }       // the mean of both ends: a sum of single points shows its steps as rings
    if(ends(s))break; }
  if(hot){ l*=4.5*open; float top=max(l.r,1e-5); c=l*(top>1.?pow(top,-.45):1.); cover=1.-exp(-thick)/(1.+3.*min(top,1.)+.6*max(top-1.,0.)); }
  return vec4(c,cover); }
void main(){
  vec3 d=normalize(vD), e=uEye.xyz; float px=uBack.w/dot(vD,vD)*length(uBack.xyz), rim=acos(clamp(-dot(d,e),-1.,1.)); { vec3 k=cross(d,e); rim=atan(length(k),-dot(d,e)); } rim-=rim_(d); float E; vec4 far, g; int n=abs(rim)/px<(RIM>5?14.:3.)?(RIM>5 && abs(rim)<4.*px?4*RIM:RIM):1; vec4 s=vec4(0.);
#if !HLSL
  g=follow(d,px,abs(rim),far,E);
#endif
#if HLSL
  // One place for the ray and one for the sky, whether a pixel takes one ray or many: at the rim the sky is seen three times, at the ends and in the middle of the rays that reach it.
  vec3 gone=vec3(0.), axis=d+dot(-d,e)*e+vec3(1e-7), aside=normalize(axis), place=e, near=e; float ring=max(length(cross(d,e)),1e-6), open=0., pull=1., spread=0.; aside-=d*dot(aside,d);
  for(int i=0;i<n;++i){ float t=n>1?((float(i)+.5)/float(n)-.5)*1.5:0.; g=follow(normalize(d+aside*t*px),px,abs(rim+t*px),far,E); s+=vec4(min(g.rgb,vec3(12.)),g.a);
    if(far.w>.5){ if(open>0.)spread+=length(far.xyz-gone); else near=far.xyz; gone=far.xyz; open+=1.-g.a; if(i<=n/2 || place==e){ place=far.xyz; pull=E; } } }
  vec3 dx=dFdx(place), dy=dFdy(place); float m0=length(dx), m1=length(dy), across=clamp(max(m0,m1)/px,.05,1e5), along=clamp(length(cross(dx,dy))/max(max(m0,m1)*px,1e-9),.05,1e5), wide=px*clamp(sqrt(across*along),.4,1e5);
  if(n>1){ m0=max(spread/(1.5*px),across); m1=length(cross(place,e))/ring; across=clamp(max(m0,m1),.05,1e5); along=clamp(min(m0,m1),.05,1e5); wide=px*clamp(sqrt(across*along),1.,1e5); }
  int looks=n>1?3:1; if(open>0.)for(int k=0;k<looks;++k)s.rgb+=open/float(looks)*min(heaven(k==0?place:k==1?near:gone,pull,wide,across,along,px),vec3(12.));
#else
  vec3 dx=dFdx(far.xyz), dy=dFdy(far.xyz); float m0=length(dx), m1=length(dy), across=clamp(max(m0,m1)/px,.05,1e5), along=clamp(length(cross(dx,dy))/max(max(m0,m1)*px,1e-9),.05,1e5), wide=px*clamp(sqrt(across*along),.4,1e5);
  // At the rim a pixel holds many images of the whole sky and of the disc: the mean of several rays, side by side.
  for(int i=0;i<n;++i){ if(n>1){ float t=((float(i)+.5)/float(n)-.5)*1.5; vec3 k=normalize(d+dot(-d,e)*e+vec3(1e-7)); vec3 q=normalize(d+(k-d*dot(k,d))*t*px); g=follow(q,px,abs(rim+t*px),far,E); }
    if(far.w>.5)g.rgb+=(1.-g.a)*heaven(far.xyz,E,n>1?max(wide,px):wide,across,along,px); s+=vec4(min(g.rgb,vec3(12.)),g.a); }
#endif
  s/=float(n); o=vec4(rtsEncodeScene(s.rgb),s.a); }
)";
    static constexpr const char* kStarV=R"(
uniform highp sampler2D tex0;
out vec2 vQ; out vec3 vC;
void main(){ int id=gl_InstanceID>>TWO, other=gl_InstanceID&TWO; vec4 a=texelFetch(tex0,ivec2(id&511,id>>9),0); vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 p=a.xyz-uHome.xyz; float d=max(length(p),1e-6), m=floor(a.w)*.125-12.+5.*log(d)/2.302585-5.;
  float x=fract(a.w)*2.99573-1.05987; p/=d; vec3 s=uSpace[0].xyz*p.x+uSpace[1].xyz*p.y+uSpace[2].xyz*p.z, e=uEye.xyz;
#ifdef PACE
  vec3 real=s; float energy=1., miss=9.;
#endif
  float cs=dot(s,e); vec3 t=s-e*cs; float sn=max(length(t),1e-5), f=atan(sn,cs); t/=sn; if(other==1){ t=-t; f=6.28318531-f; }
  float y=f*.159154943*511.; int i=min(int(y),510); vec4 u=texelFetch(tex3,ivec2(i,0),0), v=texelFetch(tex3,ivec2(i+1,0),0); vec2 h=hermite(u.xy,v.xy,y-float(i),1./511.); float off=uRay.w*(exp(h.x)-1.), g=uRay.z+off;
#ifdef PACE
  // The table guesses; the ray sent that way tells how far the guess is off, and every next one also how the picture is stretched here (Broyden 1965).
  // way: ln of the distance from the rim, the angle round the hole. back: what a step in the sky, away from the eye and round, does to them.
  vec3 R=t*cos(f)-e*sin(f), P=cross(e,t), o=t, far; float sf=sin(f); vec2 way=vec2(h.x,0.), was=vec2(0.), step_=vec2(0.); mat2 back=mat2(h.y*.159154943,0.,0.,1./(sf<0.?min(sf,-.03):max(sf,.03))); bool had=false;
  for(int k=0;k<TIMES(AGAIN+1);++k){ vec3 q=t*cos(way.y)+P*sin(way.y); off=uRay.w*(exp(way.x)-1.); g=min(rim_(q)+off,3.1415); o=q*sin(g)-e*cos(g);
    if(!goes(o,far,energy)){ if(had){ step_*=.5; way-=step_; } else way.x+=.35; miss=9.; continue; }
    vec3 lack=far-real; vec2 now=vec2(dot(lack,R),dot(lack,P)); miss=length(lack);
    if(had){ vec2 dr=now-was, w=step_-back*dr; vec2 l=step_*back; float n=dot(l,dr); if(abs(n)>1e-9)back+=outerProduct(w,l)/n; }
    if(miss<5e-4 || k==AGAIN)break; step_=clamp(-(back*now),vec2(-.7),vec2(.7)); was=now; had=true; way+=step_; }
#endif
  // The lens draws a star out and makes it brighter as much as it makes it larger.
#ifdef PACE
  float grown=abs(sin(g)*(off+uRay.w)*(back[0][0]*back[1][1]-back[1][0]*back[0][1])), E=max(energy,1e-4);
#else
  float grown=abs(sin(g)*(off+uRay.w)*h.y*.159154943/sn), E=max(uRay.x+uRay.y*cos(g),1e-4);
#endif
  vec3 tint=min(vec3(exp(-.95*x),exp(-.75*abs(x)),exp(1.9*x)),1.)*shifted(1./E);
  float light=1.5*exp(-.56*m)*uHome.w*smoothstep(.01,.04,d)*min(grown,40.), size=1.+.34*clamp(3.-m,0.,5.)*min(1.,sqrt(grown));
#ifdef PACE
  light*=smoothstep(.06,.02,miss);
#else
  vec3 o=t*sin(g)-e*cos(g);
#endif
  vec4 c=uClip[0]*o.x+uClip[1]*o.y+uClip[2]*o.z; if(light<.002 || off<=0.){ c=vec4(0.,0.,-2.,1.); light=0.; }
  gl_Position=vec4(c.xy+q*2.6*size*max(uBack.w/length(uUp.xyz),2./1080.)*vec2(1./uSize.w,1.)*c.w,c.w*.99997,c.w); vQ=q*2.6; vC=tint*min(light,2.4); }
)";
    static constexpr const char* kStarF=R"(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o;
void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.15)*smoothstep(6.8,4.,r)),0.); }
)";
};
} // namespace genesis::world
