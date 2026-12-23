#pragma once
// Black holes: the sky bent around the shadow, the stars in it, the gas that falls in and the star that stands beside. The numbers are
// those of Hole.h, for a hole that does not turn. One for the whole frame, like the sky it draws instead of Sky::draw():
//
//   holes.init(dev); holes.add(body, spec);
//   holes.watch(r, v)                          // GM/c2 and shares of c, see Hole.h; every frame of a fall. rest(): hangs where the camera is
//   each frame, no pass open:   holes.look(dev, body, eye, turn, lamps, seconds)     // eye: metres, axes of the body, +Y the axis of the disc; seconds: of the gas, pace()
//   inside the main pass, after the opaque ground:  if (holes.on()) { holes.draw(dev, camera, w, h, sky, from); sky.draw(..., true); } else sky.draw(...);
//
// What is measured and what is drawn: docs/black-holes.md.
#include "Hole.h"
#include "Sky.h"
#include <chrono>
#include <cstring>
#include <map>

namespace genesis::world {

struct HoleSpec {
    enum Gas { None, Thin, Hot };       // Thin: a flat disc that shines by its heat; Hot: a thick clear cloud, seen by radio telescopes
    double metre=1477;                  // GM/c2, m
    double spin=0;                      // 0..1 of the greatest, about +Y
    Gas gas=None;
    double watts=0;                     // of a thin disc: its heat follows from it
    double peak=0, even=0;              // of a thin disc drawn after a film: K of its hottest ring instead of watts; 0..1, how much is taken off what its motion does to its light
    double inner=6, outer=30;           // of the gas, GM/c2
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
            for (const auto p:{lensPipe_,starPipe_,sheetPipe_,smallPipe_}) waits=waits || (p.valid() && dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA16F)==S::Pending);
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
        const std::string rays=std::string(kBlock)+kRaysGlsl, full=rays+Sky::milky()+"#define STEPS "+std::to_string(quality.steps)+"\n#define RIM "+std::to_string(quality.rim)+"\n"+(quality.fine ? "#define FINE\n#define LAYERS 3\n#define JITTER .2\n" : "#define LAYERS 1\n#define JITTER 0.\n")+kGasGlsl+kLensF, star=rays+(quality.fine ? "#define TWO 1\n" : "#define TWO 0\n")+kStarV;       // every star has a second image on the other side of the hole, mostly too faint to see: a phone leaves it out
        const auto shader=[&](const std::string& v, const std::string& f, int textures, const char* name) {
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=1; d.label=name;
            const auto h=dev.createShader(d); if (!h.valid()) error_=std::string(name)+": "+std::string(dev.lastError()); return h;
        };
        lensShader_=shader(std::string(kBlock)+kLensV,full,5,"Hole sky"); starShader_=shader(star,kStarF,4,"Hole stars");
        if (quality.points>0) { sheetShader_=shader(kSheetV,kSheetF,1,"Hole sheet"); if (!sheetShader_.valid()) return false; }
        if (!lensShader_.valid() || !starShader_.valid()) return false;
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true;
        p.shader=lensShader_; p.indexType=gfx::IndexType::None; p.label="Hole sky"; lensPipe_=dev.createPipeline(p);
        if (quality.points>0) {
            p.shader=sheetShader_; p.label="Hole sheet"; sheetPipe_=dev.createPipeline(p);
            auto q=p; q.shader=lensShader_; q.blend=gfx::BlendMode::Opaque; q.depthTest=false; q.label="Hole sky, small"; smallPipe_=dev.createPipeline(q); if (!sheetPipe_.valid() || !smallPipe_.valid()) return false;
        }
        p.shader=starShader_; p.indexType=gfx::IndexType::UInt16; p.label="Hole stars"; starPipe_=dev.createPipeline(p);
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="Hole"; quad_=dev.createBuffer(b);
        return lensPipe_.valid() && starPipe_.valid() && quad_.valid();
    }
public:
    const std::string& error() const { return error_; }
    void add(int body, const HoleSpec& s) { specs_[body]=s; }
    const HoleSpec* spec(int body) const { const auto i=specs_.find(body); return i==specs_.end() ? nullptr : &i->second; }

    void watch(double r, double v) { watched_=true; r_=r; v_=v; }
    void rest() { watched_=false; }

    /// Works out the light for this frame. body -1 or too far: the hole draws nothing and the sky is Sky's.
    void look(gfx::Device& dev, int body, Vec eye, const Vec turn[3], const std::vector<HoleLamp>& lamps, double seconds) {
        const auto* s=spec(body); on_=false; if (!s) return;
        const double far=length(eye)/s->metre; if (!watched_ && far>std::max(kFar,s->gas==HoleSpec::None ? 0 : s->outer*400)) return;
        const double r=watched_ ? r_ : std::max(far,2.0005), v=watched_ ? v_ : hole::hover(r);
        if (std::fabs(r-madeR_)>1e-7*r || v!=madeV_) {      // from a planet every step of the eye changes r by a hair, and no ray with it
            const hole::Eye e(r,v); shadow_.make(e); image_.make(shadow_); base_=e.base(); slope_=e.slope(); madeR_=r; madeV_=v;
            dev.updateTexture(rays_,0,0,hole::Rays::kWidth,2,shadow_.texels.data(),hole::Rays::kWidth*16); dev.updateTexture(images_,0,0,hole::Images::kWidth,1,image_.texels.data(),hole::Images::kWidth*16);
        }
        if (s->crowd>0 && crowdOf_!=body) crowd(dev,body,*s);
        on_=true; now_=s; body_=body; out_=length(eye)>0 ? normalize(eye) : Vec{0,1,0}; from_=far; for (int i=0;i<3;++i) turn_[i]=turn[i];
        lamp_=HoleLamp{}; double best=0;        // the one that looks largest
        for (const auto& l:lamps) { const double d=length(l.at), a=l.radius/std::max(d,l.radius); if (a>best) { best=a; lamp_=l; } }
        clock_=seconds*299792458./s->metre;
    }
    bool on() const { return on_; }
    int body() const { return on_ ? body_ : -1; }
    /// Half the angle of the shadow, radians.
    double shadow() const { return shadow_.edge; }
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
        const Uniforms u=numbers(dev,camera,w,h,own,eye); gfx::PassDesc p; p.colorTarget=sheet_; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=p.clearColor[3]=0; dev.beginPass(p); lens(dev,smallPipe_,u,sky); dev.endPass(); small_=true;
    }
    /// own: rows, the hole's axes in space. eye: from the Sun, m.
    /// dark: 1 in space, less under the lit sky of a planet, where stars drown.
    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, const Sky& sky, const Axes& own, Vec eye, double dark=1) {
        if (!on_ || !sky.picture(Sky::MilkyWay).valid()) return;
        Uniforms u=numbers(dev,camera,width,height,own,eye); const float dense=now_->crowd>0 ? u.size[2]/float(now_->crowd) : 0, home=u.galaxy[0][3];
        const auto stars=[&](gfx::TextureHandle places, std::uint32_t count, Vec from, const Axes& axes, float strength) {
            if (!places.valid() || !count || strength<=.003f) return;
            put(u.home,from,strength); const Vec e[3]{{1,0,0},{0,1,0},{0,0,1}}; for (int i=0;i<3;++i) put(u.space[i],axes.in(e[i]),0);
            dev.setPipeline(starPipe_); dev.setUniforms(0,&u,sizeof u); dev.setTexture(0,places); dev.setTexture(1,rays_); dev.setTexture(2,ways_); dev.setTexture(3,images_); dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,quality_.fine ? count*2 : count);
        };
        stars(sky.places(),std::uint32_t(sky.count()*sky.keep),eye*(1/Sky::kPc),own,home*float(dark)); if (now_->crowd>0) stars(crowd_,crowds_,{},Axes{},dense*float(dark));
        // Over the stars: a disc hides those behind it.
        if (small_) { dev.setPipeline(sheetPipe_); dev.setTexture(0,sheet_); dev.draw(3); } else lens(dev,lensPipe_,u,sky);
    }
    void shutdown(gfx::Device& dev) {
        for (auto* p:{&lensPipe_,&starPipe_,&sheetPipe_,&smallPipe_}) if (p->valid()) dev.destroyPipeline(*p);
        for (auto* s:{&lensShader_,&starShader_,&sheetShader_}) if (s->valid()) dev.destroyShader(*s);
        for (const auto& t:{ways_,rays_,images_,crowd_,smoke_,sheet_}) if (t.valid()) dev.destroyTexture(t);
        if (quad_.valid()) dev.destroyBuffer(quad_);
        *this=Holes{};
    }

private:
    static constexpr double kCycle=56;         // GM/c3: a pattern of the gas winds up for so long before the next one takes its place
    struct Uniforms { float right[4], up[4], back[4], eye[4], ray[4], size[4], gas[4], heat[4], lamp[4], light[4], galaxy[3][4], clip[3][4], space[3][4], home[4]; };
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
        const auto& s=*now_; const double heat=s.peak>0 ? s.peak/.1273 : s.watts>0 ? std::pow(3*s.watts/(8*hole::kPi*5.670374e-8*.057*s.metre*s.metre),.25) : 0;
        u.size[2]=float(s.crowd*(1-course::smooth(std::log(3e4),std::log(kFar),std::log(std::max(from_,1.))))); u.size[3]=asp;
        u.gas[0]=float(s.gas); u.gas[1]=float(s.inner); u.gas[2]=float(s.outer);
        const double open=s.metre>1e11 ? 1 : std::clamp(std::pow(std::max(madeR_,1.)/60,.3),.55,6.);      // the eye opens far out on a wide disc, where the gas is cooler and dimmer
        u.gas[3]=s.gas==HoleSpec::Thin ? float(1.3*open/warm(s.peak>0 ? s.peak : heat*.488)) : 1; u.light[3]=float(s.even); u.heat[0]=float(heat); u.heat[1]=s.metre>1e11 ? 1.f : 0.f; u.heat[2]=float(eyes()); u.heat[3]=float(kCycle);
        const float dense=s.crowd>0 ? u.size[2]/float(s.crowd) : 0; const double d=length(lamp_.at); if (d>0) { put(u.lamp,normalize(lamp_.at),std::asin(std::min(lamp_.radius/d,1.))); std::copy_n(lamp_.light,3,u.light); }
        const Vec axis[3]{{1,0,0},{0,1,0},{0,0,1}};
        // In another galaxy there is no Milky Way, only the stars of its middle.
        const float home=length(eye)<3e21 ? 1-dense : 0;
        for (int i=0;i<3;++i) { put(u.galaxy[i],Sky::toGalaxy(own.out(axis[i])),home); const float4 c=clip*float4{float(at(turn_[0],i)),float(at(turn_[1],i)),float(at(turn_[2],i)),0}; u.clip[i][0]=c.x; u.clip[i][1]=c.y; u.clip[i][2]=c.z; u.clip[i][3]=c.w; }
        return u;
    }
    gfx::TextureHandle smoke_;
    std::map<int,HoleSpec> specs_;
    const HoleSpec* now_=nullptr;
    int body_=-1, crowdOf_=-1;
    bool on_=false, watched_=false;
    double r_=0, v_=0, madeR_=-1, madeV_=0, base_=1, slope_=0, from_=0, clock_=0;
    hole::Rays shadow_; hole::Images image_;
    HoleLamp lamp_;
    Vec out_{0,1,0}, turn_[3];
    Quality quality_; bool small_=false; int sheetW_=0, sheetH_=0; gfx::TextureHandle sheet_;
    gfx::ShaderHandle lensShader_, starShader_, sheetShader_;
    gfx::PipelineHandle lensPipe_, starPipe_, sheetPipe_, smallPipe_;
    gfx::BufferHandle quad_;
    gfx::TextureHandle ways_, rays_, images_, crowd_;
    std::uint32_t crowds_=0;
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

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uRight,uUp,uBack,uEye,uRay,uSize,uGas,uHeat,uLamp,uLight,uGalaxy[3],uClip[3],uSpace[3],uHome; };\n";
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
float threads(float r,float a,float z,float px){ float s=0., turn=pow(r,-1.5)*uHeat.w*.159154943, y=log(r); for(int k=0;k<2;++k){ float x=uRight.w+float(k)*.5, t=fract(x), n=uUp.w+(x>=1.?1.:0.)+float(k)*.43, w=1.-abs(2.*t-1.);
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
    static constexpr const char* kLensF=R"(
// The middle of a galaxy: old stars without number, clouds of gas and dust before them. Drawn; the lens draws them out into arcs.
float veil(vec3 d,float k,float l){ vec3 w=d*d; w*=w; return dot(vec3(textureLod(tex4,d.yz*k+.31,l).r,textureLod(tex4,d.zx*k+.57,l).r,textureLod(tex4,d.xy*k+.83,l).r),w)/(w.x+w.y+w.z); }
vec3 clouds(vec3 d,float px){ float l=log2(max(px*512.,1e-3)), a=veil(d,.33,l-1.6), b=veil(d.zxy,.9,l), dust=smoothstep(.42,.7,a*.7+b*.35), gas=smoothstep(.5,.85,veil(d.yzx,.5,l-1.)*.75+b*.3); return vec3(1.,.72,.46)*(.03+.3*dust*dust)+vec3(1.,.34,.2)*gas*.35; }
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
      for(int k=0;k<3*LAYERS;++k){ int layer=k%LAYERS; float up=.022*float(LAYERS-1-layer), x=up/lean; if(x>.98)continue; float f=first+3.14159265*float(k/LAYERS)-asin(x); if(f>=end || cover>.995)break; if(f<=0.)continue;
        float s=sky?turn-f:turn+f, q=spot(way_,w,f,sky); if(brim && f<1.9)q=mix(beside(-band,f),beside(band,f),rim/(2.*band)+.5); float r=1./max(q,1e-9); if(r<uGas.y || r>uGas.z || (!sky && r>uEye.w*1.01))continue;
        bool outward=!sky || (b>=5.19615242 && s>way_.whole*.5); float still=sqrt(1.-3./r)/E, g=gas(r,b,side,outward)/E, T=uHeat.x*pow(r,-.75)*pow(max(1.-sqrt(uGas.y/r),0.),.25); vec3 p=e*cos(f)+t*sin(f);
        float away=sqrt(max(r*r+uEye.w*uEye.w-2.*r*uEye.w*cos(f),0.)), n=threads(r,atan(p.z,p.x),float(LAYERS-1-layer)*.37,px*max(away,1.2*r*r*abs(sin(f))/(uEye.w*max(sa*sa,1e-7)*(1.-x))));      // a pixel along the disc, far off it is long
        float m=smoothstep(uGas.y,uGas.y*1.03,r)*smoothstep(uGas.z,uGas.z*.6,r*(1.25-.25*min(n,2.))); if(layer<LAYERS-1)m*=smoothstep(.75,.2,x)*smoothstep(.5,2.6,n)*.75;
        g=mix(g,1.,uLight.w);
        // The eye gets used to the heat of the gas, not to its motion: the side that comes nearer stays as much brighter as it is.
        vec3 l=heat(T*g)*uGas.w*(.25+.75*n); float top=max(heat(T*still).g*uGas.w,1e-5); l*=(uHeat.y>.5?pow(top,-.42):pow(top,-.12))*min(open*1.5,1.);
        float lum=l.g; l=mix(l,vec3(lum),.8*smoothstep(.7,3.,lum)); c+=(1.-cover)*m*l; cover+=(1.-cover)*m; } }
    else { float j=.5+JITTER*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5*JITTER, ds=min(end,9.4)/float(STEPS), thick=0.; vec3 l=vec3(0.);
      // Closer than 3 the light in the shadow comes up from the very edge, some of it falls back again: its way is followed from the eye step by step.
      float u=1./uEye.w, w1=sa>1e-6?(uRay.y+uRay.x*ca)/(uEye.w*sa):1e6, fall=0., h0=1.;
      for(int k=0;k<STEPS;++k){ float f=(float(k)+j)*ds, s=sky?turn-f:turn+f, step_=ds, r; bool outward;
        if(deep){ step_=min(.2,.012/max(abs(w1),1e-6)); if(k==0)h0=j; float d=step_*h0; h0=1.; w1+=.5*d*u*(3.*u-1.); u+=d*w1; w1+=.5*d*u*(3.*u-1.); fall+=d; f=fall; if(u>=.4999)break; r=1./u; outward=w1>0.; }
        else { r=1./max(spot(way_,w,f,sky),1e-9); outward=!sky || (b>=5.19615242 && s>way_.whole*.5); }
        if(r>uGas.z*1.5 || r<2.002 || (!sky && !deep && r>uEye.w*1.01))continue;
        vec3 p=e*cos(f)+t*sin(f); float z=p.y/.34, h=exp(-z*z)*smoothstep(uGas.z*1.4,uGas.z*.5,r); if(h<.004)continue;
        float g=clamp(gas(max(r,2.01),b,side,outward)/E,.02,1e3), n=threads(r,atan(p.z,p.x),z,max(px*uEye.w,.09*step_*r)), v=h*n*(deep?smoothstep(2.002,2.1,r):1.)*pow(r,-2.6)*r*r/max(b,1e-3)*step_*pow(g,2.6); thick+=h*pow(r,-1.6)*r*r/max(b,1e-3)*step_*.02; l+=v*exp(-thick)*mix(vec3(1.,.33,.05),vec3(1.,.62,.28),smoothstep(.5,2.,g)); }
      l*=4.5*open; float top=max(l.r,1e-5); c+=l*(top>1.?pow(top,-.45):1.); cover=1.-exp(-thick)/(1.+3.*min(top,1.)+.6*max(top-1.,0.)); } }      // bright gas also blinds the eye to what is behind it
  if(sky && seen){ vec3 far=e*cos(turn)+t*sin(turn); float across=abs(sin(turn))/max(sa,1e-6), along=abs(w.y), wide=px*clamp(max(sqrt(across*along),fine<1.?along*fine:0.),.4,1e5); vec3 l=vec3(0.);
    vec3 m=vec3(0.); if(uGalaxy[0].w>0.)m=milky(normalize(uGalaxy[0].xyz*far.x+uGalaxy[1].xyz*far.y+uGalaxy[2].xyz*far.z),clamp(wide,1e-6,.5),smoothstep(.45,.9,min(across,along)/max(max(across,along),1e-6))-1.)*uGalaxy[0].w; 
    m*=mix(vec3(1.),vec3(1.12,.9,.62),smoothstep(.035,.062,min(m.r,m.b)));       // the photograph is burnt out in the bulge of the Galaxy and the lens makes that large: the colour of its old stars is put back
    if(uSize.z>0.)m+=clouds(far,wide)*uSize.z;
    vec3 bend=shifted(1./E); l=m*bend;
    if(uLamp.w>0.){ float x=2.*asin(min(length(far-uLamp.xyz)*.5,1.)), R=max(uLamp.w,uBack.w*.8), y=x/R, soft=max(px*max(across,along),1e-7)/R, mu=sqrt(max(1.-y*y,0.));       // the star beside: darker at its rim; around it what a lens adds
      l+=bend*uLight.rgb/(1.+soft*soft)*(mix(2.,.55,smoothstep(.02,.25,R))*smoothstep(1.+soft,1.-soft,y)*(1.-.6*(1.-mu))+.5*exp(-max(x-R,0.)*1.6/min(R,.02))+.012*exp(-max(x-R,0.)*7.)); }
    c+=(1.-cover)*l*smoothstep(0.,1.,rim/max(px*.7*fine,1e-9)); }
  return vec4(c,cover); }
void main(){
  vec3 d=normalize(vD); float px=uBack.w/dot(vD,vD)*length(uBack.xyz), off=abs(atan(length(cross(d,uEye.xyz)),-dot(d,uEye.xyz))-uRay.z)/px;
  // At the rim the whole sky and all of the gas are drawn again and again, each time thinner: there a pixel takes the mean of several rays.
  int n=off<(RIM>5?4.:2.)?RIM:1; vec4 s=vec4(0.); for(int i=0;i<n;++i){ vec4 q=ray((float(i)+.5)/float(n)-.5,1./float(n),px); s+=vec4(min(q.rgb,vec3(12.)),q.a); }
  s/=float(n); o=vec4(rtsEncodeScene(s.rgb),s.a); }
)";
    static constexpr const char* kStarV=R"(
uniform highp sampler2D tex0;
out vec2 vQ; out vec3 vC;
void main(){ int id=gl_InstanceID>>TWO, other=gl_InstanceID&TWO; vec4 a=texelFetch(tex0,ivec2(id&511,id>>9),0); vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 p=a.xyz-uHome.xyz; float d=max(length(p),1e-6), m=floor(a.w)*.125-12.+5.*log(d)/2.302585-5.;
  float x=fract(a.w)*2.99573-1.05987; p/=d; vec3 s=uSpace[0].xyz*p.x+uSpace[1].xyz*p.y+uSpace[2].xyz*p.z, e=uEye.xyz; float cs=dot(s,e); vec3 t=s-e*cs; float sn=max(length(t),1e-5), f=atan(sn,cs); t/=sn; if(other==1){ t=-t; f=6.28318531-f; }
  float y=f*.159154943*511.; int i=min(int(y),510); vec4 u=texelFetch(tex3,ivec2(i,0),0), v=texelFetch(tex3,ivec2(i+1,0),0); vec2 h=hermite(u.xy,v.xy,y-float(i),1./511.); float off=uRay.w*(exp(h.x)-1.), g=uRay.z+off;
  // The lens draws a star out and makes it brighter as much as it makes it larger.
  float grown=abs(sin(g)*(off+uRay.w)*h.y*.159154943/sn), E=max(uRay.x+uRay.y*cos(g),1e-4); vec3 tint=min(vec3(exp(-.95*x),exp(-.75*abs(x)),exp(1.9*x)),1.)*shifted(1./E);
  float light=1.5*exp(-.56*m)*uHome.w*smoothstep(.01,.04,d)*min(grown,40.), size=1.+.34*clamp(3.-m,0.,5.)*min(1.,sqrt(grown));
  vec3 o=t*sin(g)-e*cos(g); vec4 c=uClip[0]*o.x+uClip[1]*o.y+uClip[2]*o.z; if(light<.002 || off<=0.){ c=vec4(0.,0.,-2.,1.); light=0.; }
  gl_Position=vec4(c.xy+q*2.6*size*max(uBack.w/length(uUp.xyz),2./1080.)*vec2(1./uSize.w,1.)*c.w,c.w*.99997,c.w); vQ=q*2.6; vC=tint*min(light,2.4); }
)";
    static constexpr const char* kStarF=R"(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o;
void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.15)*smoothstep(6.8,4.,r)),0.); }
)";
};
} // namespace genesis::world
