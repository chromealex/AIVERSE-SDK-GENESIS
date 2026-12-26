#pragma once
// A layer of the world viewer: waves as high as mountains that go round a planet of nothing but shallow sea, one after another, along its meridians.
// Miller's planet of "Interstellar" has them (docs/film-planets.md). The film gives how high and how often; how wide, how steep and how fast is ours.
//
// Between two crests the sea is that of Sea.h over the bed of planet/Shoals.h. A wave is a mesh of its own over it, finest under the eye and at the
// crest: it stands in the sheet of the ground too, so the sea ends at its foot and clouds end at its slope, as at a mountain. The air a crest runs into
// tears spray off it, which hangs behind (blend()); what the still sea before it mirrors, and the shadow that lies on it, are laid over that sea there.
// Where a wave is depends on nothing but the date, so the camera, the page and the picture agree: crest(), heightAt().
#include "Air.h"
#include "Layer.h"
#include "SurgeLift.h"
#include "SurgeSkin.h"
#include "Volume.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {

struct SurgeSpec {
    double height=1200;         // m, of the highest crest over the still sea
    double hours=1;             // from one crest to the next at one place
    int ridges=99;              // round the planet
    double front=400, back=2300;// m: in so many the slope before the crest, and the one behind it, falls e times
};

class Surge final : public Layer {
public:
    explicit Surge(std::function<const Air*(int)> air, bool phone=false) : air_(std::move(air)), phone_(phone), nx_(phone ? 88 : 100), ny_(phone ? 240 : 640), skin_(phone ? 256 : 512) {}
    const char* name() const override { return "surge"; }
    void set(int body, double radius, const SurgeSpec& s) { body_=body; radius_=radius; spec_=s; }
    int body() const { return body_; }
    const std::string& error() const { return error_; }

    /// Ways of the crests to the west, in ways from one to the next.
    double turns(double jd) const { return (jd-2451545+gone_/86400)*24/spec_.hours; }
    /// The date of the page stands still, the waves do not: their own seconds, true ones down here. From high up nobody would see 123 metres a second, so there they go faster, and the page says how much.
    void run(double dt, double high) { wait_=std::max(wait_-dt,0.); pace_=wait_>0 ? 1 : paceAt(high); gone_+=dt*pace_; live_+=dt; }
    static double paceAt(double high) { return std::exp(std::log(kFast)*ease(std::log(4e3),std::log(4e6),std::log(std::max(high,1.)))); }
    double pace() const { return pace_; }
    /// Somebody flies to meet a wave: till then true seconds, or it would be gone.
    void meet(double seconds) { wait_=seconds; }
    /// Between two crests lie 445 km and an hour, and a crest shows for some minutes of it: who comes down anywhere would see a level sea. So the wait is
    /// left out: the clock of the waves goes on to where the next one that is high at this latitude is kFrom off, which it then comes in true seconds.
    /// Nothing is moved that could be seen: a wave on its way here stays, and so does one that has just gone by, longer when it went over this very eye.
    static constexpr double kLow=5000, kFrom=24000, kComes=60000, kGoes=25000, kPassed=60000;
    bool skip(Vec up, double high, double jd) {
        if (high>kLow || wait_>0) { passed_=false; return false; }
        const double away=before(up,jd); if (away>0 && away<2000) passed_=true;
        if (away>=0 ? away<kComes : -away<(passed_ ? kPassed : kGoes)) return false;
        const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, step=2*planet::kPi/spec_.ridges, t=turns(jd), m=std::floor(lon/step+t);
        const double to=lon+(kFrom-aside(lat*radius_))/(radius_*std::max(std::cos(lat),.05)); double best=1e9, least=1e9;
        for (int k=-1;k<spec_.ridges-1;++k) { const int id=ident(m+k); const double wait=((m+k-t)*step+Way(id).at(lat*radius_)/radius_-to)/step, cost=wait+(1-big(id,lat))*1000; if (wait>=0 && cost<least) { least=cost; best=wait; } }
        gone_+=best*spec_.hours*3600; passed_=false; return true;
    }
    /// Longitude of the crest nearest to a longitude at a latitude, all radians; which: its number, that stays with it all the way round.
    double crest(double longitude, double lat, double jd, int* which=nullptr) const {
        const double step=2*planet::kPi/spec_.ridges, t=turns(jd), m=std::round(longitude/step+t); double best=0, least=1e9;
        for (int k=-1;k<=1;++k) { const int id=ident(m+k); const double at=(m+k-t)*step+Way(id).at(lat*radius_)/radius_, off=std::fabs(at-longitude); if (off<least) { least=off; best=at; if (which) *which=id; } }
        return best;
    }
    /// Each crest has one great stretch, as high as in the film; beyond its ends it is lower by a fifth and still a mountain. Share of the height, by its number.
    static constexpr double kLeast=.8;
    static double big(int id, double lat) { const Way w(id); return kLeast+(1-kLeast)*(1-ease(w.half-.1,w.half+.14,std::fabs(lat-w.middle))); }
    /// The highest place on the great stretch of a wave near a longitude, not far from the equator: latitude and longitude of the crest, radians.
    std::pair<double,double> great(double longitude, double jd) const {
        const double step=2*planet::kPi/spec_.ridges; std::pair<double,double> best{.12,crest(longitude,.12,jd)}; double least=1e9;
        for (int k=-8;k<=8;++k) for (int i=-90;i<=90;++i) { const double lat=.12+i*.0033; int id=0; const double at=crest(longitude+k*step,lat,jd,&id), cost=std::fabs(at-longitude)/step+std::fabs(i)*.023+(1-tall(lat)/spec_.height)*60; if (big(id,lat)>.985 && cost<least) { least=cost; best={lat,at}; } }
        return best;
    }
    /// Metres of a wave over whoever is this high above the still sea; below zero: he is out of it by so much.
    double over(Vec up, double high, double jd) const { const double h=heightAt(up,jd); return h>.5 ? h-high : -1e9; }
    /// Whoever comes from the air stops at the water as at any ground, and a crest lifts him over; one step more and he is in. One who stands low before a wave is taken in by it.
    /// In the water he goes up and down with it, as whatever floats does, some metres under the surface: deep() of them. Every frame: metres over the still sea.
    void stand(double high, Vec up, double jd, double dt) {
        under_=high<spec_.height*1.5 ? over(up,high,jd) : -1e9; if (high>spec_.height*1.5 || (under_>-1e8 ? under_<-kAir : high>kAir)) rides_=true; else if (under_>-kTouch || under_<-1e8) rides_=false;
        deep_+=((rides_ ? 0 : kDeep)-deep_)*(1-std::exp(-std::min(dt,.1)*1.6));
    }
    double deep() const { return deep_; }
    /// Metres of its water over the eye; below zero it is out of it, -1e9: no wave here.
    double under() const { return under_; }
    static constexpr double kDeep=11, kAir=25, kTouch=1.2;
    int ridges() const { return spec_.ridges; }
    double height() const { return spec_.height; }
    double speed() const { return 2*planet::kPi*radius_/spec_.ridges/(spec_.hours*3600); }        // m/s at the equator
    /// Metres of a wave over the still sea; 0 between them.
    double heightAt(Vec up, double jd) const {
        int id=0; const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, y=lat*radius_, c=crest(lon,lat,jd,&id), s=(lon-c)*radius_*std::cos(lat)-aside(y), k=big(id,lat);
        return std::max(k*(tall(lat)*bell(s)+chop(s,y))-kSink,0.);
    }
    /// Metres to the west of the nearest crest that comes this way; below zero: it has just passed.
    double before(Vec up, double jd) const { const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180; return (crest(lon,lat,jd)-lon)*radius_*std::cos(lat)+aside(lat*radius_); }

    /// What the clouds over an eye have to know of the waves there; from so high that no wave stands any more, nothing.
    SurgeLift lift(Vec eye, double jd) const {
        SurgeLift l; const double r=planet::length(eye), grow=1-ease(std::log(.35*kGone),std::log(kGone),std::log(std::max(r-radius_,1.))); if (grow<=0) return l;
        const Vec up=eye*(1/r); const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, y=lat*radius_, step=2*planet::kPi/spec_.ridges, t=turns(jd), m=std::round(lon/step+t);
        l.east=pack(planet::normalize(planet::cross({0,1,0},up)),spec_.height*SurgeLift::kShare*grow*(1-ease(.87,1.26,std::fabs(lat)))); l.at={float(std::sin(lat)),float(std::cos(lat)),float(radius_),float(y)};
        for (int k=0;k<3;++k) { const int id=ident(m+k-1); const Way w(id); l.wave[k]={float((m+k-1-t)*step+w.early/radius_-lon),float(std::remainder(y/kLong+w.a,2*planet::kPi)),float(std::remainder(y/kShort+w.b,2*planet::kPi)),float(big(id,lat))}; }
        return l;
    }

    bool init(gfx::Device& dev) override {
        const auto shaped=[&](int first) { return std::string(kPlaceGlsl)+"#define WAVE_LEAST "+std::to_string(kLeast)+"\n#define COLUMNS "+std::to_string(nx_/4+1)+"\n#define ROWS "+std::to_string(ny_/4+1)+"\n#define SIDE "+std::to_string(skin_.side())+".\n#define HIGH "+std::to_string(skin_.high())+"\n"+(phone_ ? "#define PHONE\n" : "")+kBlock+SurgeSkin::glsl(first)+kShape; };
        const std::string shape=shaped(CloudAir::kTextures), plain=shaped(0), air=shape+airGlsl(0)+(phone_ ? "#define WALK 9\n#define RIMS 1\n" : "#define WALK 24\n#define RIMS 3\n")+kLightGlsl;
        enum class Kind { Lit, Sheet, Blend, Floor, Full };
        std::string last; const auto make=[&](const std::string& v, const std::string& f, int textures, int blocks, Kind kind, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; if (v+f==last) d.shader=shaders_.back(); else { d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader); last=v+f; }
            d.stride=8; d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,gfx::VertexFormat::Float2,0}; d.attrCount=1;
            if (kind==Kind::Sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind>=Kind::Floor) { d.stride=0; d.attrCount=0; d.indexType=gfx::IndexType::None; d.depthTest=kind==Kind::Floor; }
            if (kind>=Kind::Blend) { d.blend=gfx::BlendMode::Premultiplied; d.depthWrite=false; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        // How far apart the points of the mesh stand there: what is shorter is left out of the height.
        const std::string mesh="#define CHOP waveChop(s,y,max(sRidge.z*length(vec2(t,s-sRidge.y)),min(sRidge.w*length(vec2(s-sRidge.y,max(sZ.w-waveTall(y)*waveBell(s),0.))),14.+.1*abs(s))))\n"+std::string(kVertex);
        const std::string wave=shape+mesh, whole=shape+kWhole; const int own=CloudAir::kTextures+2;
        lit_=make(wave,air+kWater+kLit,own,3,Kind::Lit,"giant wave"); thin_=make(wave,air+kWater+kLit,own,3,Kind::Blend,"giant wave, back"); bare_=make(plain+mesh,plain+kSheet,2,1,Kind::Sheet,"giant wave, sheet");
        still_=make(whole,air+"uniform sampler2D tex"+std::to_string(own)+";\n#define tBed tex"+std::to_string(own)+"\n"+kWater+kStill,own+1,3,Kind::Floor,"giant wave in the sea before it");
        spray_=make(whole,air+kSpray,own,3,Kind::Floor,"giant wave, spray"); inside_=make(whole,air+kInside,own,3,Kind::Full,"inside a giant wave"); far_=make(whole,air+kFar,own,3,Kind::Full,"giant waves from space");
        const auto tile=[&](const std::uint8_t* data, const char* label) { gfx::TextureDesc t; t.width=t.height=skin_.side(); t.repeat=t.mipmaps=true; t.data=data; t.label=label; return dev.createTexture(t); };
        sea_=tile(skin_.waves_(),"giant wave, seas"); foam_=tile(skin_.froth_(),"giant wave, foam");
        std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny_;++j) for (int i=0;i<=nx_;++i) { v.push_back(float(i)); v.push_back(float(j)); }
        for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) { const int a=j*(nx_+1)+i; for (int q:{a,a+1,a+nx_+2,a,a+nx_+2,a+nx_+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="giant wave"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); index_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        return inside_.valid() && lit_.valid() && thin_.valid() && bare_.valid() && still_.valid() && spray_.valid() && far_.valid() && sea_.valid() && foam_.valid() && points_.valid() && index_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        shown_.clear(); over_.clear(); globe_=laid_=torn_=false; const double r=planet::length(f.eye), high=std::max(r-f.radius,0.); if (f.pixels<12) return;
        jd_=f.julianDay; const Vec up=f.eye*(1/r); drowned_=over(up,r-f.radius,jd_)>0; const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, step=2*planet::kPi/spec_.ridges, t=turns(jd_), mid=std::round(lon/step+t);
        const double sight=std::min((std::sqrt(2*f.radius*high+high*high)+std::sqrt(2*f.radius*spec_.height))*1.05,f.radius*1.2), round=f.radius*std::max(std::cos(lat),.2);
        const double grow=1-ease(std::log(.35*kGone),std::log(kGone),std::log(std::max(high,1.)));
        Uniforms u{}; const Vec east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u.x=axis(east,f.radius); u.y=axis(north,f.unit); u.z=axis(up,high); u.at={float(std::sin(lat)),float(std::cos(lat)),float(lat*f.radius),float(sight)};
        u.form={float(spec_.height*grow),float(spec_.front),float(spec_.back),float(2*std::tan(double(f.camera.fovY)*.5)/f.height)};
        // Water stays where it is while a wave goes through it: ripples belong to places, not to the wave. Counted from the eye, or single floats would shake.
        const double e=lon*round, n=lat*f.radius; for (int i=0;i<10;++i) { const double cell=kCell/double(1<<i), run=std::sqrt(9.81*cell/(2*planet::kPi))*std::fmod(f.seconds,36000.), turn=.7+i*2.4; const auto in=[&](double v) { return float(v-std::floor(v/kCell)*kCell); };
            (&u.drift[i/2].x)[i%2*2]=in(e+run*std::cos(turn)); (&u.drift[i/2].x)[i%2*2+1]=in(n+run*std::sin(turn)); }
        u.place={float(e-std::floor(e/kCell)*kCell),float(n-std::floor(n/kCell)*kCell),float(lived()),0};
        { const Flow w=flow(); const auto within=[](double v) { return float(v-std::floor(v/SurgeSkin::kAll)*SurgeSkin::kAll); }; u.flow={within(n),within(e),float(w.step),float(w.share)};
          for (int i=0;i<4;++i) { (&u.carried.x)[i]=float(carried(i)); (&u.slow.x)[i]=within(lived()*kSlow[i]); (&u.born.x)[i]=float(w.born[i]); } }
        // The rays of the picture for what is drawn over all of it; from space also the axes of the planet and where the crests are.
        const auto view=f.camera.view(); const Lens lens=Lens::of(f); const float tx=lens.wide[0], ty=lens.wide[1];
        const auto rays=[&](Uniforms& q) { for (int i=0;i<3;++i) { q.columns[i]=view.m[i*4]*tx; q.columns[4+i]=view.m[i*4+1]*ty; q.columns[8+i]=-view.m[i*4+2]-q.columns[i]*lens.wide[2]-q.columns[4+i]*lens.wide[3]; } };      // the page may show the planet beside the middle of the picture
        if (grow<1) {
            all_=u; globe_=true; rays(all_); all_.form.x=float(spec_.height); const auto put=[&](int k, Vec v, double w) { const auto q=axis(v,w); all_.columns[k]=q.x; all_.columns[k+1]=q.y; all_.columns[k+2]=q.z; all_.columns[k+3]=q.w; };
            const double x=lon/step+t; put(12,east,x-std::floor(x)); put(16,{0,1,0},1/step); put(20,up,1-grow); all_.ridge={float(r),float(std::cos(lat)*r),float(std::sin(lat)*r),float(ident(std::floor(x)))};
        }
        if (high>kGone) return;
        for (int k=-kMost;k<=kMost;++k) {
            const int id=ident(mid+k); const Way w(id); const double off=(mid+k-t)*step+w.at(n)/f.radius-lon, far=std::fabs(off)*round; if (far>sight+spec_.back*8 || std::fabs(off)>1.4) continue;
            const double at=-off*round-aside(n); u.ridge={float(off),float(at),0,0}; u.bend={float(std::fmod(n/kLong+w.a,2*planet::kPi)),float(std::fmod(n/kShort+w.b,2*planet::kPi)),float(w.middle),float(w.half)};
            const double lo=-spec_.front*7, hi=spec_.back*7, away=std::max({lo-at,at-hi,0.}), big=tall(lat)*this->big(id,lat); double dist=1e12;
            // How near the slope comes to the eye, not the sea under it: on the slope itself the points stand as close as on a beach.
            const auto off3=[&](double s) { return std::hypot(s-at,std::max(high-std::max(big*bell(s),0.),0.)); }; for (int i=0;i<=200;++i) dist=std::min(dist,off3(std::clamp(at,lo,hi)+(i-100)*(i-100)*(i<100 ? -.8 : .8))); dist=std::max(std::max(away,dist),.5);
            u.ridge.z=.025f*spread(u.rows,ny_,-sight,sight,[&](double t) { return std::max(.025*std::hypot(t,dist),.3); });
            const auto columns=[&](double a, double b) { u.ridge.w=.03f*spread(u.columns,nx_,a,b,[&](double s) { return std::min(std::max(.03*off3(s),.3),14+.1*std::fabs(s)); }); };
            columns(lo,hi); shown_.push_back(u);
            if (grow<1 || far>1.6e5) continue;
            Over o{u,u,at<lo+4000 || (at<6e4 && high>spec_.height*.5)}; rays(o.still); rays(o.spray); for (auto* q:{&o.still,&o.spray}) { const auto w=lens.clip; q->lens={1.f/float(f.width),1.f/float(f.height),float(w[0]),float(w[1])}; for (int i=0;i<3;++i) q->columns[12+i]=-view.m[i*4+2]; }
            over_.push_back(o);
        }
        std::sort(shown_.begin(),shown_.end(),[](const Uniforms& a, const Uniforms& b) { return std::fabs(a.ridge.x)<std::fabs(b.ridge.x); });
        std::sort(over_.begin(),over_.end(),[](const Over& a, const Over& b) { return std::fabs(a.spray.ridge.x)>std::fabs(b.spray.ridge.x); });
    }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) for (auto& u:shown_) one(dev,bare_,clip,nullptr,u); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (const Air* a=drowned_ ? nullptr : lights(f)) for (auto& u:shown_) one(dev,lit_,clipOf(dev,f),a,u); }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!drowned_) { under(dev,f,true); return; }
        // Within the water nothing else of the wave is to be seen, and this lies over whatever stands in it.
        if (const Air* a=lights(f); a && !over_.empty()) whole(dev,inside_,a,over_.back().spray); laid_=torn_=true;
    }
    /// The waves as space shows them, the thin back of one and what it does to the sea before it lie under the clouds, so the scene asks for them before it draws those: this layer comes after
    /// the clouds, and drawn there the water covered them in a broad band. The spray goes with them for an eye over the clouds; one below them sees it before them.
    void under(gfx::Device& dev, const Frame& f, bool spray) {
        const Air* a=lights(f); if (!a || drowned_) return;
        if (!laid_) {
            if (globe_) whole(dev,far_,a,all_);
            for (auto& u:shown_) { u.lens.z=1; one(dev,thin_,clipOf(dev,f),a,u); u.lens.z=0; }
        }
        for (auto& o:over_) { if (o.before && !laid_) { whole(dev,still_,a,o.still,f.groundSheet); } if (spray && !torn_) whole(dev,spray_,a,o.spray); }
        laid_=true; torn_=torn_ || spray;
    }
    int host() const override { return body_; }
    bool moves() const { return !shown_.empty() || globe_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&lit_,&thin_,&bare_,&still_,&spray_,&far_,&inside_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* t:{&sea_,&foam_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; }
        for (auto* b:{&points_,&index_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr double kFast=600, kGone=3e5, kSink=1.5, kCell=512;      // times faster from space; m: from here up a wave is no mesh any more, its foot lies so deep in the sea, the longest ripple
    static constexpr int kMost=4;
    struct Uniforms { float clip[16]; float4 x, y, z, at, form, ridge, drift[5], place, lens, bend, flow, carried, slow, born; float columns[34*4], rows[161*4]; };
    struct Over { Uniforms still, spray; bool before; };
    // What tells one wave from another, by its number: how far it runs before or behind its hour, how it bends from pole to pole, where its great stretch is. dice(), the four lengths
    // and big() are written again in kShape. Together less than half the way to the next one, so no two ever meet.
    static constexpr double kLong=1.1e6, kShort=4.2e5, kWide=6e4, kNarrow=3.4e4, kEarly=1.7e5;
    static double dice(int id, unsigned k) { std::uint32_t h=std::uint32_t(id)*0x9E3779B9u^k*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return (h&65535u)/65535.; }
    struct Way { double early, a, b, middle, half;
        explicit Way(int id) : early((dice(id,1)-.5)*kEarly), a(dice(id,2)*6.2831853), b(dice(id,3)*6.2831853), middle((dice(id,4)-.5)*1.7), half(.16+.5*dice(id,5)*dice(id,5)) {}
        double at(double y) const { return early+kWide*std::sin(y/kLong+a)+kNarrow*std::sin(y/kShort+b); } };      // metres to the east at the equator, y: from the equator
    int ident(double m) const { return int(m-std::floor(m/spec_.ridges)*spec_.ridges); }
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    // The same three as in kShape below. Steepest just under the crest, hollow towards the foot: a slope that falls e times in so many metres, its top rounded.
    static double bell(double s, double front, double back) { const double w=s<0 ? front : back, r=s<0 ? 110 : 420; return std::exp(-(std::sqrt(s*s+r*r)-r)/w); }
    double bell(double s) const { return bell(s,spec_.front,spec_.back); }
    /// Seconds the crest lives by, as sPlace.z of the shaders has them.
    double lived() const { return std::fmod(live_,36000.); }
    /// Its line seen from above: the two long bends stay (SurgeLift.h has them too), the short ones wander along it. The same as waveAside below, waveLean() is its slope.
    double aside(double y) const { const double t=lived(); return 1500*std::sin(y/47000)+420*std::sin(y/13000+2)+240*std::sin(y/2900+1-t/95)+105*std::sin(y/1070+4+t/52)+34*std::sin(y/330+1.4*std::sin(y/900)-t/23); }
    /// Metres along the slope from the crest, below zero before it: seas and foam lie on the slope as they are, not drawn out down it. The same as waveAlong below.
    double along(double s) const { const double h=.87*spec_.height*(1-bell(s)); return (s<0 ? -1 : 1)*std::sqrt(s*s+h*h); }
    /// Metres the seas of a size have been left behind by the wave, and the two layers of foam that run by turns: each is born, carried for kTurn seconds and fades while the other is in full.
    static constexpr double kTurn=7, kLeft[4]={46,26,38,31}, kSlow[4]={14,-9,5,-2.6};
    double carried(int i) const { return std::fmod(lived()*kLeft[i],SurgeSkin::kAll); }
    struct Flow { double step, share, born[4]; };     // where the first of the two is in its turn, 0 to 1; its share; where in the tile each of them began
    Flow flow() const { const double t=lived()/kTurn, a=t-std::floor(t); const int k=int(std::floor(t)), q=int(std::floor(t+.5)); return {a,1-std::fabs(1-2*a),{dice(k,11)*4096,dice(k,12)*4096,dice(q,13)*4096,dice(q,14)*4096}}; }
    /// Where the crest breaks, and how far down the front the white water has come there, metres along the slope. Some stretches rush down for most of it, others only curl. The same as in kShape.
    double breaks(double y, double t) const { return .62*SurgeSkin::grain(y/1900,t/70,71)+.38*SurgeSkin::grain(y/640,t/38,72); }
    double toe(double y, double t) const { return (22+430*ease(.50,.80,breaks(y,t)))*(.35+1.3*SurgeSkin::grain(y/150,t/17,73)); }
    /// Share of fresh white water at a place, u: metres along the slope. Behind the crest it is as white as the crest was when it left that water.
    double white(double u, double y) const { const double t=lived(); return u<0 ? 1-ease(.55,1.15,-u/toe(y,t)) : std::exp(-u/(120+520*ease(.3,.7,breaks(y,t-u/kDown)))); }
    /// Seas on the slope, and the heaps of white water that go down it. The same as waveChop below.
    double chop(double s, double y) const {
        const double b=bell(s), e=b*b*spec_.height/1200; if (e<.004) return 0;
        const double u=along(s), h=SurgeSkin::kLays[0].wide()*skin_.high(), k=SurgeSkin::kLays[1].wide()*skin_.high(); double v=e*(1.25*h*skin_.wave(0,y,u-carried(0))+.85*k*skin_.wave(1,y,u-carried(1)));
        const double w=white(u,y); if (w>.004) { const Flow f=flow(); const double run=u<0 ? -kDown : kDown, a=f.share, c=1-a, x=u-run*kTurn*(f.step-.5), z=u-run*kTurn*(f.step<.5 ? f.step : f.step-1);
            v+=e*w*(kHeap*(a*skin_.heap(1,y+f.born[0],x+f.born[1])+c*skin_.heap(1,y+f.born[2],z+f.born[3]))+.2*kHeap*(a*skin_.heap(2,y+f.born[0],x+f.born[1])+c*skin_.heap(2,y+f.born[2],z+f.born[3]))-6); }
        return v;
    }
    static constexpr double kDown=30, kHeap=24;      // m/s: how fast white water runs from the crest, to both sides of it; m: how high its heaps are
    /// The crest rises and sags: summits of five sizes run along it both ways, 60 metres a second the long ones, 22 the short. The same as waveTallest below, waveRise() is its slope.
    double tall(double lat) const { const double y=lat*radius_, t=lived(); return spec_.height*(1-ease(.87,1.26,std::fabs(lat)))*(.87+.025*std::sin(y/31000)+.025*std::sin(y/9300+1-t/150)+.035*std::sin(y/2600+2.1*std::sin(y/7100)+t/44)+.025*std::sin(y/870+1.7*std::sin(y/2300)+3-t/20)+.012*std::sin(y/310+1.9*std::sin(y/810)+t/9)+.008*std::sin(y/118+1.6*std::sin(y/290)-t/5.2)); }

    /// n+1 places from a to b, as far apart as `wide` says, all by one factor.
    /// Returns how much wider than `wide` they are.
    template<class F> float spread(float* to, int n, double a, double b, F wide) {
        way_.assign(1,{a,0.}); for (double s=a;s<b;) { const double w=wide(s)*.5; s=std::min(s+w,b); way_.push_back({s,way_.back().second+std::min(w/wide(s),1.)}); }
        const double all=way_.back().second; std::size_t k=1;
        for (int i=0;i<=n;++i) { const double want=all*i/n; while (k+1<way_.size() && way_[k].second<want) ++k; const auto& p=way_[k-1]; const auto& q=way_[k]; to[i]=float(p.first+(q.first-p.first)*std::clamp((want-p.second)/std::max(q.second-p.second,1e-12),0.,1.)); }
        return float(all/n);
    }
    const Air* lights(const Frame& f) const { const Air* a=f.body==body_ ? air_(body_) : nullptr; return a && a->sheets ? a : nullptr; }
    static aiverse::render::mat4 clipOf(gfx::Device& dev, const Frame& f) { return f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); }
    void skin(gfx::Device& dev, int first) const { dev.setTexture(first,sea_); dev.setTexture(first+1,foam_); }
    void whole(gfx::Device& dev, gfx::PipelineHandle pipe, const Air* air, Uniforms& u, gfx::TextureHandle bed={}) const { if (!pipe.valid()) return; dev.setPipeline(pipe); air->bind(dev,0); skin(dev,CloudAir::kTextures); if (bed.valid()) dev.setTexture(CloudAir::kTextures+2,bed); dev.setUniforms(0,&u,sizeof u); dev.draw(3); }
    void one(gfx::Device& dev, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air, Uniforms& u) {
        if (!pipe.valid()) return;
        dev.setPipeline(pipe); if (air) air->bind(dev,0); skin(dev,air ? CloudAir::kTextures : 0); dev.setVertexBuffer(points_,0); dev.setIndexBuffer(index_);
        std::copy(clip.m,clip.m+16,u.clip); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(count_);
    }

    std::function<const Air*(int)> air_; bool phone_; int nx_, ny_; SurgeSkin skin_; int body_=-1; double radius_=1, jd_=0; SurgeSpec spec_; std::vector<Uniforms> shown_; std::vector<Over> over_; std::vector<std::pair<double,double>> way_; std::string error_;
    Uniforms all_{}; bool globe_=false, laid_=false, torn_=false, drowned_=false; double gone_=0, live_=0, pace_=1, wait_=0; bool passed_=false, rides_=false; double deep_=kDeep, under_=-1e9;       // seconds the waves have gone and those of the page
    gfx::PipelineHandle lit_, thin_, bare_, still_, spray_, far_, inside_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle points_, index_; gfx::TextureHandle sea_, foam_; std::uint32_t count_=0;

    // sX, sY, sZ: east, north, up at the eye in the scene; w: radius, metres in a scene unit, height of the eye. sAt: sine and cosine of its latitude, metres
    // from the equator, metres to the north and south that are drawn. sForm: height, front, back, a pixel at one metre. sRidge: the crest from the eye, radians of
    // longitude; the eye from the crest, m. sFlow: the eye in the tiles of SurgeSkin.h, the turn of the foam and the share of its first layer; sCarried: how far the seas are left behind, sSlow: how far those on the still sea have run; sBorn: where the layers began. sDrift: the ripples. sColumns, sRows: metres from the crest and from the eye's own parallel of the points of the mesh.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sX,sY,sZ,sAt,sForm,sRidge,sDrift[5],sPlace,sLens,sBend,sFlow,sCarried,sSlow,sBorn,sColumns[34],sRows[161]; };\n";
    static constexpr const char* kShape=R"(
float waveAside(float y){ float t=sPlace.z; return 1500.*sin(y/47000.)+420.*sin(y/13000.+2.)+240.*sin(y/2900.+1.-t/95.)+105.*sin(y/1070.+4.+t/52.)+34.*sin(y/330.+1.4*sin(y/900.)-t/23.); }
// The wave's own bends, metres at the equator from where it is at the latitude of the eye, and how steeply it runs aside; its great stretch. See Way.
float waveBend(float y){ float a=(y-sAt.z)/1.1e6*.5, b=(y-sAt.z)/4.2e5*.5; return 1.2e5*cos(sBend.x+a)*sin(a)+6.8e4*cos(sBend.y+b)*sin(b); }
float waveTurn(float y){ float k=y-sAt.z; return .0545455*cos(sBend.x+k/1.1e6)+.0809524*cos(sBend.y+k/4.2e5); }
float waveLean(float y){ float t=sPlace.z; return (1500./47000.)*cos(y/47000.)+(420./13000.)*cos(y/13000.+2.)+(240./2900.)*cos(y/2900.+1.-t/95.)+(105./1070.)*cos(y/1070.+4.+t/52.)+34.*cos(y/330.+1.4*sin(y/900.)-t/23.)*(1./330.+1.4/900.*cos(y/900.))+waveTurn(y)*sAt.y; }
float bigOf(float lat,float middle,float part){ return 1.-.7*smoothstep(part-.1,part+.14,abs(lat-middle)); }
float waveBig(float y){ return WAVE_LEAST+(1.-WAVE_LEAST)*(bigOf(y/sX.w,sBend.z,sBend.w)-.3)/.7; }
float waveTallest(float y){ float t=sPlace.z; return sForm.x*(1.-smoothstep(.87,1.26,abs(y)/sX.w))*(.87+.025*sin(y/31000.)+.025*sin(y/9300.+1.-t/150.)+.035*sin(y/2600.+2.1*sin(y/7100.)+t/44.)+.025*sin(y/870.+1.7*sin(y/2300.)+3.-t/20.)+.012*sin(y/310.+1.9*sin(y/810.)+t/9.)+.008*sin(y/118.+1.6*sin(y/290.)-t/5.2)); }
float waveRise(float y){ float t=sPlace.z; return sForm.x*((.025/31000.)*cos(y/31000.)+(.025/9300.)*cos(y/9300.+1.-t/150.)+.035*cos(y/2600.+2.1*sin(y/7100.)+t/44.)*(1./2600.+2.1/7100.*cos(y/7100.))+.025*cos(y/870.+1.7*sin(y/2300.)+3.-t/20.)*(1./870.+1.7/2300.*cos(y/2300.))+.012*cos(y/310.+1.9*sin(y/810.)+t/9.)*(1./310.+1.9/810.*cos(y/810.))+.008*cos(y/118.+1.6*sin(y/290.)-t/5.2)*(1./118.+1.6/290.*cos(y/290.))); }
float waveTall(float y){ return waveTallest(y)*waveBig(y); }
float waveBell(float s){ float r=s<0.?110.:420.; return exp(-(sqrt(s*s+r*r)-r)/(s<0.?sForm.y:sForm.z)); }
float waveAlong(float s){ float h=.87*sForm.x*(1.-waveBell(s)); return (s<0.?-1.:1.)*sqrt(s*s+h*h); }
uint mixed(uvec3 q){ uint h=q.x*374761393u+q.y*668265263u+q.z*2246822519u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
float grain(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); uvec3 q=uvec3(ivec3(i)); vec4 a, b; for(int k=0;k<4;k++){ uvec3 c=uvec3(uint(k&1),uint(k>>1),0u); a[k]=float(mixed(q+c)&65535u); b[k]=float(mixed(q+c+uvec3(0u,0u,1u))&65535u); }
  vec4 m=mix(a,b,f.z)/65535.; vec2 n=mix(m.xz,m.yw,f.x); return mix(n.x,n.y,f.y); }
// White water is born at the crest and runs from it both ways: down the front, and left behind on the back. waveBreaks(): where the crest breaks, 0 to 1; waveToe(): metres along the slope down to its foot.
#define DOWN 30.
#define TURN 7.
#define HEAP 24.
float waveBreaks(float y,float t){ return .62*grain(vec3(y/1900.,t/70.,71.))+.38*grain(vec3(y/640.,t/38.,72.)); }
float waveToe(float y,float t){ return (22.+430.*smoothstep(.50,.80,waveBreaks(y,t)))*(.35+1.3*grain(vec3(y/150.,t/17.,73.))); }
float waveWhite(float u,float y){ float t=sPlace.z; return u<0.?1.-smoothstep(.55,1.15,-u/waveToe(y,t)):exp(-u/(120.+520.*smoothstep(.3,.7,waveBreaks(y,t-u/DOWN)))); }
// Two layers of foam by turns, each carried from where it was born: they stretch where the water parts and never tear.
vec2 flowA(vec2 c,float run){ return vec2(c.x,c.y-run*TURN*(sFlow.z-.5))+sBorn.xy; }
vec2 flowB(vec2 c,float run){ return vec2(c.x,c.y-run*TURN*(sFlow.z<.5?sFlow.z:sFlow.z-1.))+sBorn.zw; }
float lodOf(vec2 m,float fine){ return log2(max(fine*SIDE*length(m)/4096.,1.)); }
float heapAt(vec2 m,vec2 a,vec2 b,float fine){ float l=lodOf(m,fine); return mix(textureLod(tFoam,layAt(m,b),l).r,textureLod(tFoam,layAt(m,a),l).r,sFlow.w); }
float seaAt(vec2 m,vec2 c,float fine){ return (textureLod(tSea,layAt(m,c),lodOf(m,fine)).b-.5)*HIGH*4096./length(m); }
// fine: metres between the points it is asked for; what is too short for them is left out. y counts from the equator, the tiles from sFlow.x at the eye.
float waveChop(float s,float y,float fine){ float e=waveBell(s); e*=e*sForm.x/1200.; if(e<.004) return 0.; float u=waveAlong(s); vec2 c=vec2(y-sAt.z+sFlow.x,u);
  float v=1.25*seaAt(LAY0,c-vec2(0.,sCarried.x),fine)+.85*seaAt(LAY1,c-vec2(0.,sCarried.y),fine), w=waveWhite(u,y);
  if(w>.004){ float run=u<0.?-DOWN:DOWN; vec2 a=flowA(c,run), b=flowB(c,run); v+=w*(HEAP*heapAt(LAY1,a,b,fine)+.2*HEAP*heapAt(LAY2,a,b,fine)-6.); }
  return v*e; }
// The back of a wave runs out into the sea over kilometres: how much of it covers what lies under it. Below 1 it is no part of the solid picture, but laid over the sea.
float waveThin(float s,float h,float y){ return s<0.?1.:smoothstep(.3,clamp(.3*waveTall(y),1.,45.),h); }
float waveHigh(float s,float y){ return waveTall(y)*waveBell(s)-1.5; }
)";
    // Metres from the eye without big numbers: half angles.
    static constexpr const char* kVertex=R"(
layout(location=0) in vec2 aAt; out vec3 vPos; out vec4 vWave;
void main(){
  int i=int(aAt.x+.5), j=int(aAt.y+.5); float s=sColumns[i>>2][i&3], t=sRows[j>>2][j&3], y=clamp(sAt.z+t,-1.28*sX.w,1.28*sX.w), h=waveHigh(s,y)+CHOP*waveBig(y), dp=(y-sAt.z)/sX.w, cp=cos(y/sX.w), dl=sRidge.x+(s+waveAside(y))/(sX.w*cp)+waveBend(y)/sX.w;
  if(s<0.) h=max(h,min(waveHigh(s,y),.32)); float r=sX.w+h, a=sin(dp*.5), b=sin(dl*.5), k=2.*cp*b*b; vec3 q=vec3(r*cp*sin(dl),r*(sin(dp)+sAt.x*k),-r*(2.*a*a+sAt.y*k)+h-sZ.w);
  vWave=vec4(s,y-sAt.z,h,dl*sX.w*sAt.y); vPos=(sX.xyz*q.x+sY.xyz*q.y+sZ.xyz*q.z)/sY.w; gl_Position=sClip*vec4(place(vPos),1.); }
)";
    static constexpr const char* kSheet=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ if(vWave.z<(vWave.x<0.?1.2:.3)||waveThin(vWave.x,vWave.z,vWave.y+sAt.z)<1.) discard; o=vec4(.03,.04,.04,vWave.z); oMarks=vec4(0.); }
)";
    static constexpr const char* kLightGlsl=R"(
vec3 S0(){ return aTo.xyz; }
// Light of the sky at a place of the scene: under a closed cover it is grey, else foam and spray are blue beneath grey clouds.
vec3 skyAt_(float mu,vec3 p){ vec3 k=airSky(mu); return aRoofMap.x<=0.?k:mix(vec3(1.02,1.,.97)*dot(k,vec3(.25,.5,.25)),k,.15+.85*cloudOpen(p*aRoof.w).x); }
// So is the light the air adds on the way to something high, k of it: the sheet of haze knows nothing of the clouds over it.
vec3 dull_(vec3 L,vec3 p,float k){ return aRoofMap.x<=0.?L:mix(L,vec3(1.02,1.,.97)*dot(L,vec3(.25,.5,.25)),k*.85*(1.-cloudOpen(p*aRoof.w).x)); }
// Share of the star's rays that pass the crest on their way to a place s before it, h over the still sea: the top hangs in spray, so the edge of the shadow is soft.
float waveClear(float s,float h,float y,vec3 up,vec3 east){ if(s>=20.) return 1.; float mu=dot(S0(),up), e=dot(S0(),east); if(e<=.01) return 1.; float over=h-min(s,0.)/e*mu, T=waveTall(y); if(starHalf()>0.){ float w=starHalf()*(.25+.7*abs(dot(cross(sY.xyz*sAt.y+sZ.xyz*sAt.x,S0()),up))); return mix(smoothstep(-w,w,atan(mu,e)-atan(T-h,60.-min(s,0.))),1.,smoothstep(-190.,20.,s)); } return mix(smoothstep(T-15.,T+95.,over),1.,smoothstep(-190.,20.,s)); }
// How much of what a ray along `to`, from a place s before the crest and h over the sea, meets is the slope of the wave; soft: slopes too small to see. waveWall: what comes from there.
float waveMet(vec3 to,float s,float h,float y,vec3 up,vec3 east,float soft){ float z=dot(to,up), l=max(length(to-up*z),1e-3), way=dot(to,east)/l; if(s>-60.||way<.02) return 0.; return smoothstep(-soft,soft,(waveTall(y)-h)*way/(60.-s)-z/l-soft*.4); }
// The same as the sea shows it from afar: kilometres of air lie between the wave and the water that mirrors it, and without them that water was black under a grey wave. a, A: the air
// from the eye to the water, what lies before all of it.
vec3 waveFar(vec3 L,vec3 at_,float s,vec3 to,vec3 up,vec3 east,vec3 a,vec3 A){ float len=max(-s-3.*sForm.y,0.)/max(dot(to,east)/max(length(to-up*dot(to,up)),1e-3),.2); if(len<=0.) return L; vec3 q=at_-up*dot(at_,up), b, B; airThrough(normalize(q),length(q)*sY.w+len,b,B); return (L*B+max(b-a,vec3(0.)))/max(A,vec3(1e-3)); }
vec3 waveWall(vec3 E,vec3 sky,vec3 up,vec3 east){ return (vec3(.030,.044,.046)*(E*max(dot(normalize(up-east),S0()),0.)+sky*.75)+sky*.06)*.3183; }
vec2 rnd(ivec2 c){ uvec2 q=uvec2(c); uint h=q.x*374761393u+q.y*668265263u; h=(h^(h>>13))*1274126177u; h^=h>>16; float a=float(h&65535u)*9.5873799e-5; return vec2(cos(a),sin(a)); }
// Metres north and east of the eye along the sea, out of the place itself: what the mesh carries is as coarse as its triangles. Exact, and without big numbers.
vec2 wavePlace(vec3 at){ vec3 q=vec3(dot(at,sX.xyz),dot(at,sY.xyz),dot(at,sZ.xyz))*sY.w; float U=sX.w+sZ.w+q.z, a=U*sAt.y-q.y*sAt.x, b=length(vec2(a,q.x)), n=(q.y-sAt.x*q.x*q.x/(a+b))/length(vec3(q.xy,U)), e=q.x/a, n2=n*n, e2=e*e;
  return sX.w*vec2(n*(1.+n2*(1./6.+n2*(3./40.+n2*15./336.))),sAt.y*e*(1.-e2*(1./3.-e2*(.2-e2*(1./7.-e2/9.))))); }
// Metres from the crest there.
float waveFrom(vec2 way){ float Y=way.x+sAt.z, c=cos(Y/sX.w); return (sRidge.y+waveAside(sAt.z)+way.y)*c/sAt.y-waveAside(Y)-waveBend(Y)*c; }
// Soft noise that repeats after n cells, a power of two, and its slopes. Counted in whole numbers: a card may divide 512 by a cell a hair wrong.
vec3 ripple(vec2 p,vec2 n){ vec2 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); ivec2 I=ivec2(i), m=ivec2(n+.5)-1, i0=I&m, i1=(I+1)&m;
  vec2 a=rnd(i0), b=rnd(ivec2(i1.x,i0.y)), c=rnd(ivec2(i0.x,i1.y)), d=rnd(i1); float A=dot(a,f), B=dot(b,f-vec2(1.,0.)), C=dot(c,f-vec2(0.,1.)), D=dot(d,f-1.), k=A-B-C+D;
  return vec3(A+u.x*(B-A)+u.y*(C-A)+u.x*u.y*k, a+u.x*(b-a)+u.y*(c-a)+u.x*u.y*(a-b-c+d)+du*(vec2(B-A,C-A)+u.yx*k)); }
// The same in cells of `cell` metres, north and east; 512 of both have to be whole cells.
float drawn(vec2 cell,vec2 at){ return ripple(at/cell,512./cell).x; }
// The first tongue of water that runs over the bed before a wave. Metres behind its ragged edge, below zero: not there yet. c0: the frame of the wave.
float washed(vec2 c0,float s,float y,float low,float pixel){ float v=sForm.x*.87*waveBig(y)*waveBell(s); return sForm.y*log(max(v,1e-3)/.95)+420.*(grain(vec3(y/900.,s/1500.,51.))-.5)+300.*(grain(vec3(y/260.+s/900.,s/420.,52.))-.5)+150.*(grain(vec3(y/97.,s/190.+y/700.,53.))-.5)*smoothstep(60.,20.,pixel)+95.*drawn(vec2(64.,128.),c0+9.)*smoothstep(14.,5.,pixel)+44.*drawn(vec2(32.),c0+21.)*smoothstep(9.,3.,pixel)+20.*drawn(vec2(8.,16.),c0)*smoothstep(4.,1.2,pixel)+8.*drawn(vec2(4.),c0+3.)*smoothstep(1.4,.5,pixel)+3.*drawn(vec2(1.,2.),c0)*smoothstep(.5,.15,pixel)+low*60.; }
)";
    // One water for all of it, from the flat sea before the wave to its back: slope, ripples, mirror, foam. way, s, h: where, metres from the crest and over the still sea; rags: how much of the foam of the first water;
    // wx, wy: how much `way` and s change to the next pixels.
    static constexpr const char* kWater=R"(
// Seas of every size at a place, their slopes along the crest and down the slope, height and breaking tops of the larger ones. rise: how far the slope is up the wave.
vec4 seasAt(vec2 c,vec4 run,vec2 gx,vec2 gy,float pixel){ vec4 a=tapSea(LAY0,c-vec2(0.,run.x),gx,gy), b=tapSea(LAY1,c-vec2(0.,run.y),gx,gy), k=tapSea(LAY2,c-vec2(0.,run.z),gx,gy), q=tapSea(LAY3,c-vec2(0.,run.w),gx,gy); vec2 g=a.xy*.42+b.xy*.55+k.xy*.62+q.xy*.62;
#ifndef PHONE
  if(pixel<.7) g+=tapSea(LAY4,c+vec2(0.,run.y),gx,gy).xy*.6*smoothstep(.7,.2,pixel);
#endif
  return vec4(g,a.z*2.+b.z,.5*a.w+.7*b.w+.7*k.w+.35*q.w); }
// White water: height of its heaps, lace, slopes.
vec4 frothAt(vec2 c,vec2 gx,vec2 gy,float pixel){ vec4 a=tapFoam(LAY1,c,gx,gy)*vec4(.50,.42,1.1,1.1), b=tapFoam(LAY2,c,gx,gy)*vec4(.32,.34,.9,.9), k=tapFoam(LAY3,c,gx,gy)*vec4(.18,.24,.6,.6); vec4 v=a+b+k;
  // From far away the same heaps in rows would be a pattern: larger tiles take their place.
  float f=smoothstep(5.,16.,pixel); if(f>0.) v=mix(v,tapFoam(LAY0,c,gx,gy)*vec4(.55,.5,1.,1.)+tapFoam(LAY5,c,gx,gy)*vec4(.45,.5,1.,1.),f); return v; }
vec3 waveWater(vec3 at_,vec2 way,float s,float h,float dist,vec3 d,vec3 up,vec3 north,vec3 east,float rags,vec3 wx,vec3 wy){ float y=way.x, Y=y+sAt.z; vec3 V=-d, S=S0();
  float T=waveTall(Y), B=waveBell(s), w=s<0.?sForm.y:sForm.z, r0=s<0.?110.:420., hs=-T*B*s/(sqrt(s*s+r0*r0)*w), my=waveLean(Y), hy=B*waveBig(Y)*waveRise(Y)-hs*my;
  vec3 N0=normalize(up-east*hs-north*hy), Tu=normalize(east+up*hs), Tn=normalize(north+up*hy);
  float pixel=dist*sForm.w/max(abs(dot(V,N0)),.12), T1=max(T,1.), q=clamp(h/T1,0.,1.), wild=smoothstep(.10,.75,q), u=waveAlong(s), stretch=sqrt(1.+hs*hs);
  // Far up the wave the water goes with it and the seas on it are left behind slowly; at its foot they stand where the sea is, and the wave comes over them.
  vec2 c0=vec2(y+sFlow.x,u), cp=vec2(y+sFlow.x,way.y+sFlow.y), gx=vec2(wx.x,wx.z*stretch)*.6, gy=vec2(wy.x,wy.z*stretch)*.6, px=vec2(wx.x,wx.y)*.6, py=vec2(wy.x,wy.y)*.6; float with=smoothstep(.03,.22,q);
  vec4 sea=vec4(0.); if(with>0.) sea+=with*seasAt(c0,sCarried,gx,gy,pixel); if(with<1.) sea+=(1.-with)*seasAt(cp,sSlow,px,py,pixel);
  float gust=grain(vec3(Y/700.,u/520.,21.+sPlace.z*.02)), strong=(.22+.95*wild)*(.65+.7*gust), lost=.004+.05*strong*clamp(log2(max(pixel,.02)/.02)/12.,0.,1.);
  // How white it is: fresh out of the crest, and what the last break has left.
  float t=sPlace.z, down=max(-u,0.), fresh=waveWhite(u,Y), brk=waveBreaks(Y,t-max(u,0.)/DOWN), left; if(u<0.) left=1.-smoothstep(.5,1.25,down/max(waveToe(Y,t),waveToe(Y,t-24.)*1.2)); else left=exp(-u/(700.+1500.*brk));
  if(u<0.) { float x=down/waveToe(Y,t); fresh*=1.-.48*smoothstep(.10,.38,x)*smoothstep(1.02,.72,x); } float run=u<0.?-DOWN:DOWN; vec4 foam=vec4(.5,0.,0.,0.); if(max(fresh,left)>.01||wild>.05) { vec4 a=frothAt(flowA(c0,run),gx,gy,pixel), b=frothAt(flowB(c0,run),gx,gy,pixel); float k=sFlow.w; foam=mix(b,a,k); foam.xzw=vec3(.5,0.,0.)+(foam.xzw-vec3(.5,0.,0.))/sqrt(k*k+(1.-k)*(1.-k)); }
  float many_=smoothstep(5.,45.,pixel), soft=.10+.02*clamp(log2(max(pixel,1.)),0.,6.)+.34*many_, many=.5+.62*(grain(vec3(Y/330.,u/420.,(t+5.)*.03))-.5), thr=mix(1.04,.20,clamp(fresh+.55*(many-.5),0.,1.));
  float white=smoothstep(thr-soft,thr+soft,foam.x)*smoothstep(0.,.05,fresh);
  float old=left*(.35+.9*many), drawn_=0.; if(u<0.&&q>.02){ const vec2 k=vec2(1.,.22); vec2 c=(c0-vec2(0.,sCarried.w))*k; vec4 a=tapFoam(LAY1,c,gx*k,gy*k), b=tapFoam(LAY2,c*vec2(1.,1.),gx*k,gy*k); drawn_=smoothstep(.62,1.15,.62*a.x+.45*b.x+.30*b.y+.35*(gust-.5)); drawn_*=smoothstep(.02,.35,q)*(.19+.27*left); }
  float web=smoothstep(.22,.75,foam.y*(.45+.8*old)+.40*(foam.x-.5))*smoothstep(.04,.5,old), rag=smoothstep(1.02-.62*old-.30*many_,1.24-.62*old+.30*many_,foam.x+.10*many)*.8;
  // Seas that break on the slope by themselves.
  float cap=0.; if(wild>.02){ vec2 cq=mix(cp,c0,step(.5,with)); vec4 run1=with>.5?sCarried:sSlow; float top=tapSea(LAY1,cq-vec2(0.,run1.y),gx+vec2(3.,0.),gy+vec2(0.,3.)).w*1.5+tapSea(LAY2,cq-vec2(0.,run1.z),gx+vec2(.8,0.),gy+vec2(0.,.8)).w*.8; cap=smoothstep(.70,1.30,top*(.10+1.1*gust)*(.45+1.6*max(sea.z+.25,0.))+.75*foam.x-.10*soft)*wild; } white=max(white,max(max(max(web*.34,drawn_),rag),cap*.8));
  float foot=0.; if(s<0.&&h<90.) { float behind=washed(vec2(y+sPlace.y,way.y+sPlace.x),s,Y,0.,pixel); foot=.42*smoothstep(.45,.8,grain(vec3(Y/260.,s/700.,12.)))*smoothstep(-300.,500.,behind); if(foot>.01){ vec4 f=frothAt(cp,px,py,pixel); white=max(white,smoothstep(.95-foot*.55,1.55-foot*.55,f.x+.35*f.y)*(.45+.55*smoothstep(.25,.8,f.y))*smoothstep(90.,8.,h)*rags*smoothstep(9.,1.5,pixel)*.85); } }
  white=clamp(white,0.,.97);
  vec2 g=sea.xy*strong*mix(1.,.35,white); vec3 N=normalize(N0-Tu*g.y-Tn*g.x), Nf=normalize(N0-Tu*(foam.w*1.5+g.y*.8)-Tn*(foam.z*1.5+g.x*.8)); { float k=dot(N,V); N=normalize(N+V*max(.06-k,0.)); }      // a slope that looks away is not seen: it would be a black dot
  float clear=aRoofMap.x<=0.?1.:cloudOpen(at_*aRoof.w).x, nv=clamp(dot(N,V),.02,1.), r=length(at_*sY.w+aEye.xyz), mu=dot(up,S), open1=cloudLit(at_,1.), lit=cloudLit(at_,waveClear(s,h,Y,up,east)); vec3 E=airSunAt(r,mu)*lit, Es=airSunAt(r,mu)*open1, sky=skyAt_(mu,at_);
  // The slope before the crest leans over what lies under it and sees half of the sky at most.
  float open=.5+.5*dot(N0,up); vec3 Ed=E*max(dot(normalize(mix(N0,N,.14)),S),0.)*.95+sky*open;
  // The mirror of the sky, brighter to the horizon; what looks down is the sea before the wave.
  vec3 R=reflect(d,N); float rise=dot(R,up), fr=.02+.98*pow(1.-nv,5.)/(1.+26.*lost); vec3 mirror=mix(sky,vec3(dot(sky,vec3(.33))),.45*smoothstep(.55,-.05,rise))*.3183*mix(mix(.95,1.75,clear),mix(1.05,.70,clear),smoothstep(0.,.65,rise))*mix(.20,1.,smoothstep(-.35,.05,rise));
  float met=waveMet(R,s,h,Y,up,east,.12); if(met>0.){ vec3 a=vec3(0.), A=vec3(1.); if(s<-3.*sForm.y) airThrough(d,dist,a,A); mirror=mix(mirror,waveFar(waveWall(Es,sky,up,east),at_,s,R,up,east,a,A),met); }
  // The star on it: the mirror of what is seen of the ripples, and a sheen of all those that are not.
  vec3 H=normalize(V+S), glit; { float a2=.012+lost*1.6, ch=max(dot(N,H),1e-3), c2=ch*ch, Dg=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.), ns=max(dot(N,S),0.), g0=F*Dg/(4.*max(nv,.2)*max(ns,.1)+.02)*ns*.35;
    glit=E*g0*.16/(g0+.16)*clear; if(starHalf()>0.) glit=.26*E*clear*starDisc(R,sY.xyz*sAt.y+sZ.xyz*sAt.x,.07+1.3*sqrt(lost))*fr; }
  // Cold grey-green water with the silt it has torn off the bed. Light goes some tens of metres through it: the last of the crest, and the tops of the seas on it, glow with the star behind them.
  float ns=max(dot(N,S),0.), side=dot(S,east), back=pow(max(dot(d,normalize(S-up*mu*.5)),0.),2.); vec3 body=vec3(.017,.050,.057)*.3183*Ed;
  { float into=s<0.?down/max(.30+.9*max(side,0.)+.4*mu,.2):u*.8, tops=max(sea.z+.10,0.)*strong; vec3 thin=exp(-vec3(.085,.026,.030)*(into+6.)*mix(1.,.6,clamp(tops*2.,0.,1.)))*smoothstep(-.25,.35,side)*(.25+1.1*back);
    body+=Es*.3183*(vec3(.10,.50,.44)*thin*1.3+vec3(.004,.022,.021)*tops*wild*(.35+1.5*back)); }
  // White water is heaps and hollows: what is deep between them is in the shade of the rest, and those against the star are lit through.
  float heap=clamp(.50+.62*smoothstep(thr-.05,thr+.55,foam.x)+.12*foam.y,.40,1.10), lean=dot(Nf,S);
  vec3 bright=vec3(.74,.78,.79)*.3183*(E*(max(lean,0.)*.80+.16*smoothstep(-.7,.4,lean))*heap+sky*(.35+.65*open)*heap*(.72+.28*dot(Nf,up))+Es*.10*back*exp(-down/60.)*step(s,40.));
  return mix(body*(1.-fr)+mirror*fr+glit,bright,white); }
)";
    static constexpr const char* kLit=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
void main(){
  vec2 way=wavePlace(vPos); float dist=length(vPos)*sY.w, s=waveFrom(way), h=vWave.z; vec3 wx=dFdx(vec3(way,s)), wy=dFdy(vec3(way,s)); float thin=waveThin(vWave.x,h,vWave.y+sAt.z); if(h<.3) discard; if(sLens.z>.5?thin>=1.||thin<.004:thin<1.) discard; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz);
  vec3 north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  vec3 L=waveWater(vPos,way,s,h,dist,d,up,north,east,1.,wx,wy);
  vec3 hL,hT; airThrough(d,dist,hL,hT); hL=dull_(hL,vPos,.35*smoothstep(20.,400.,h)); L=L*hT+hL; if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=airSky(dot(up,S0()))*.02;
  o=vec4(rtsEncodeScene(L)*thin,thin); }
)";
    // What the wave does to the flat sea before it: that sea knows of nothing but the sky. Its mirror shows the dark slope, and the shadow takes the rays off water and bed.
    static constexpr const char* kStill=R"(
in vec3 vRay; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vRay); float R=sX.w, H=max(sZ.w,.02), b=dot(d,sZ.xyz)*(R+H), q0=b*b-H*(2.*R+H); if(b>=0.||q0<0.) discard; float dist=H*(2.*R+H)/(-b+sqrt(q0)); vec3 vPos=d*dist/sY.w;
  vec2 way=wavePlace(vPos); float s=waveFrom(way), Y=way.x+sAt.z; vec3 wx=dFdx(vec3(way,s)), wy=dFdy(vec3(way,s)); if(s>-100.||s<-22.*sForm.x||abs(way.x)>sAt.w||waveHigh(s,Y)>max(clamp(.02*H,.45,8.),min(.0025*length(vPos),45.))) discard;
  // Up to there it goes over the foot of the wave: the sea of the scene knows the foot from a sheet of half the points only, and its own waves came up over it as a pale strip with steps.
  // The water of the scene has waves of its own: this lies a little before it, the lower the eye the more.
  { float l=length(place(vPos*mix(.70,.97,smoothstep(2.,60.,H)))); gl_FragDepth=clamp(1.-(sLens.z/max(l*max(dot(d,sColumns[3].xyz),1e-4),1e-6)-sLens.w),0.,.9999999); }
  vec3 up=normalize(vPos*sY.w+aEye.xyz), north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  float z=max(-dot(d,up),1e-4), share=waveMet(d+2.*up*z,s,0.,Y,up,east,.10);
  float nv=clamp(z+.05,0.,1.), fr=.02+.98*pow(1.-nv,5.), mu=dot(S0(),up); float open=cloudLit(vPos,1.); vec3 E=airSunAt(aSize.x,mu)*open*max(mu,0.), sky=skyAt_(mu,vPos);
  float dir=dot(E,vec3(.33)), dif=dot(sky,vec3(.33)), mirror=fr*(dif*.38+dot(airSunAt(aSize.x,max(mu,.02)),vec3(.33))*.4*open*starDisc(d+2.*up*z,sY.xyz*sAt.y+sZ.xyz*sAt.x,.14)), bed=(1.-fr)*.028*(dir+dif), a=share*mirror/max(mirror+bed,1e-6), dark=(1.-waveClear(s,0.,Y,up,east))*(1.-fr*.55)*dir/max(dir+dif,1e-6);
  vec3 hL,hT; airThrough(d,dist,hL,hT); float fade=smoothstep(-22.,-15.,s/sForm.x*1.), k=(1.-(1.-a)*(1.-dark))*fade; vec3 L=waveFar(waveWall(airSunAt(aSize.x,mu)*open,sky,up,east),vPos,s,d+2.*up*z,up,east,hL,hT)*share*fr*fade;
  vec4 bed0=texture(tBed,gl_FragCoord.xy*sLens.xy); vec4 c=vec4(rtsEncodeScene(L*hT+hL*k),k);
  float pixel=dist*sForm.w/max(z,.03);
  // Where the water of the wave begins no line is to be seen, neither on the shoals nor over the hollows: over kilometres the one sea becomes the other, in colour, ripples and mirror.
  { vec2 c0=vec2(way.x+sPlace.y,way.y+sPlace.x); float behind=washed(c0,s,Y,clamp(-(bed0.a<1.?bed0.a:0.)-.5,-.4,2.),pixel), slow=smoothstep(-5200.,-300.,behind+900.*(grain(vec3(Y/1700.,s/2600.,31.))-.5)), over1=slow*slow;
    if(over1>.003){ vec3 W=waveWater(vPos,way,s,max(waveHigh(s,Y),0.),dist,d,up,north,east,smoothstep(.75,1.,slow),wx,wy); vec4 q=vec4(rtsEncodeScene(W*hT+hL),1.); c=mix(c,q,over1); } }
  if(c.a<.003) discard; o=c; }
)";
    static constexpr const char* kWhole=R"(
out vec3 vRay; void main(){ vec2 n=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vRay=sColumns[0].xyz*n.x+sColumns[1].xyz*n.y+sColumns[2].xyz; gl_Position=vec4(n,0.,1.); }
)";
    // Drops hang where the wave has thrown them while it goes on at a hundred metres a second: a banner behind the crest, long streaks in it. A walk along the ray through the strip of the crest.
    static constexpr const char* kSpray=R"(
in vec3 vRay; layout(location=0) out vec4 o;
#define WIND 62.
// Noise that is nowhere finer than the walk or the pixel: it goes over to its mean, so neither steps nor dots are seen.
float calm(vec3 p,float size,float step_){ float k=1.-smoothstep(.25,.9,step_/size); return k<=0.?.5:mix(.5,grain(p),k); }
void main(){ vec3 d=normalize(vRay), up=sZ.xyz; float ds=dot(d,sX.xyz), dy=dot(d,sY.xyz), dz=dot(d,up), Y0=sAt.z, my=waveLean(Y0), S1=ds-my*dy, H0=sZ.w, s0=sRidge.y, a0=waveAside(Y0), T=sPlace.z, blown=T*WIND;
  vec2 a=vec2(0.,30000.); { float v=abs(S1)<1e-4?1e-4:S1; vec2 t=(vec2(-560.,3000.)-s0)/v; a=vec2(max(a.x,min(t.x,t.y)),min(a.y,max(t.x,t.y))); v=abs(dz)<1e-4?1e-4:dz; t=(vec2(min(200.,.12*sForm.x),1700.)-H0)/v; a=vec2(max(a.x,min(t.x,t.y)),min(a.y,max(t.x,t.y))); }
  // A ray that is lower than the crest where it passes it has gone into the slope before: a long step went through the top and hung the mist of the far side before the near one, up to a hard line.
  float shut=1e9; if(abs(S1)>.12){ float t=-s0/S1, off=1e9; for(int i=0;i<2;i++){ float y=Y0+dy*t, e=ds-dy*waveLean(y); off=(s0+ds*t-(waveAside(y)-a0)-waveBend(y)*sAt.y)/(abs(e)<.05?(e<0.?-.05:.05):e); t-=clamp(off,-3000.,3000.); } if(abs(off)<150.&&t>0.&&t<a.y&&H0+dz*t+t*t*(1.-dz*dz)*.5/sX.w<waveHigh(0.,Y0+dy*t)) shut=a.y=t; }
  if(a.y<=a.x) discard;
  float gone=shut, tau=0., far0=0., near0=1e9, t0=a.x, h0=1e9; { float y=Y0+dy*t0, s=s0+ds*t0-(waveAside(y)-a0)-waveBend(y)*sAt.y; h0=max(H0+dz*t0+t0*t0*(1.-dz*dz)*.5/sX.w-waveHigh(s,y),0.); }
  // Along the crest the last steps are hundreds of metres long; one look into such a step lay on the slope as arcs, so near the slope it counts for nothing. Four times as many steps show the same.
  // A step is as long as the slope is far: many where the ray comes down to the water. Within one the mist thins out upwards as it does in truth, so the end of the last leaves no line.
  for(int i=0;i<WALK;i++){ float left=float(WALK-i), dt=max(max(h0*.55,3.+t0*.05),(a.y-t0)/left*smoothstep(left*2.,left*.5,float(i))), t1=min(t0+dt,a.y); dt=t1-t0; if(dt<=0.) break;
    float y=Y0+dy*t1, s=s0+ds*t1-(waveAside(y)-a0)-waveBend(y)*sAt.y, h1=H0+dz*t1+t1*t1*(1.-dz*dz)*.5/sX.w-waveHigh(s,y); bool end=h1<0.; if(end){ float k=h0/max(h0-h1,1e-3); dt*=k; t1=t0+dt; h1=0.; gone=t1; }
    float tm=mix(t0,t1,h1<h0?.62:.38), ym=Y0+dy*tm, sm=s0+ds*tm-(waveAside(ym)-a0)-waveBend(ym)*sAt.y, Hm=H0+dz*tm, foot=max(dt*.5,tm*sForm.w), low=min(h0,h1);
    // A long step may go in at the slope and come out behind the crest: what lies there is hidden, the torn water too.
    if(!end&&dt>20.&&Hm+tm*tm*(1.-dz*dz)*.5/sX.w<waveHigh(sm,ym)-2.){ gone=t0; break; }
    if(low<330.&&sm>-620.&&sm<3200.){ float act=waveBreaks(ym,T), b=max(sm,0.), gust=calm(vec3(ym/420.,(sm-blown)/1300.,3.),420.,foot), puff=calm(vec3((ym+.35*sm)/130.,(sm-blown)/330.,(Hm-T*3.)/120.+8.),130.,foot), rise=14.+.055*b+70.*gust*gust*smoothstep(-20.,300.,sm), thick;
      if(sm>-40.) thick=smoothstep(-40.,30.,sm)*exp(-b/(260.+1100.*gust*act))*(.10+1.5*smoothstep(.30,.75,act)); else { float u=waveAlong(sm); thick=.55*waveWhite(u,ym)*smoothstep(.40,.7,act)*smoothstep(-40.,-190.,sm); rise=26.; }
      if(thick>.004){ float n=.40*gust+.36*puff+.24*calm(vec3((ym+.2*sm)/38.,(sm-blown)/85.,(Hm-T*4.)/34.),38.,foot);
#ifndef PHONE
        n=n*.8+.2*calm(vec3(ym/10.,(sm-blown)/21.,(Hm-T*4.)/9.),10.,foot);
#endif
        float dh=h1-h0, all=abs(dh)<.05*rise?dt*exp(-.5*(h0+h1)/rise):dt*rise*(exp(-h0/rise)-exp(-h1/rise))/dh, k=all*thick*.0085*(sm<150.?smoothstep(420.,120.,dt):1.)*smoothstep(.34,.74,n)*smoothstep(20.,90.,waveTall(ym)); far0+=k*tm; tau+=k; if(k>.002) near0=min(near0,t0); } }
    if(end||t1>=a.y) break; t0=t1; h0=h1; }
  // Where the ray ends on the slope close under the crest there is no mist before it: what lay there was what the steps made of it. By the place it ends at, which has no steps.
  if(gone<1e8){ float yh=Y0+dy*gone, sh=s0+ds*gone-(waveAside(yh)-a0)-waveBend(yh)*sAt.y, on=max(smoothstep(-120.,20.,sh),smoothstep(-450.,-900.,sh)); tau*=on; far0*=on; if(on<.02) near0=1e9; }
  // The rim itself: water thrown up where the crest breaks, torn into drops and blown back. A few sheets of it one behind another.
  if(abs(S1)>.015) for(int k=0;k<RIMS;k++){ float at=float(k)*26.-10., t=(at-s0)/S1, off=1e9; for(int i=0;i<3;i++){ float y=Y0+dy*t, e=ds-dy*waveLean(y); off=s0+ds*t-(waveAside(y)-a0)-waveBend(y)*sAt.y-at; t-=clamp(off/(abs(e)<.02?(e<0.?-.02:.02):e),-3000.,3000.); } if(t<8.||t>30000.||abs(off)>20.||t>gone+80.) continue;
    float y=Y0+dy*t, h=H0+dz*t+t*t*(1.-dz*dz)*.5/sX.w-waveTall(y), foot=t*sForm.w; if(h<-60.||h>190.) continue; float act=smoothstep(.36,.72,waveBreaks(y,T)), jet=calm(vec3(y/58.,T*.21,float(k)*7.+1.),58.,foot), tall=10.+150.*act*smoothstep(.40,.95,jet)+22.*act; if(h>tall*1.3) continue;
    float g=foot/max(abs(S1),.25); vec2 c=vec2(y-Y0+sFlow.x+float(k)*411.+h*.35,h*1.15-mod(T*11.,4096.)+float(k)*97.); float n=.46*tapFoam(LAY1,c*vec2(1.,.8),vec2(g+2.,0.),vec2(0.,foot+2.)).x+.30*tapFoam(LAY2,c*vec2(1.,.7),vec2(g+.8,0.),vec2(0.,foot+.8)).x+.24*calm(vec3((c.x+.5*h)/11.,(h-T*12.)/17.,T*.5),11.,foot), v=clamp(h/tall,0.,1.3);
    float m=smoothstep(.20+.45*v,1.05+.35*v,n)*(1.-smoothstep(.7,1.3,v))*smoothstep(-55.,0.,h)*(.25+.75*act)*smoothstep(.015,.10,abs(S1))*smoothstep(20.,8.,abs(off))*smoothstep(8.,60.,t)*smoothstep(20.,90.,waveTall(y))*smoothstep(-.75,-.2,dz); m=-log(1.-.60*clamp(m,0.,1.)); far0+=m*t; tau+=m; if(m>.004) near0=min(near0,t*.985); }
  float al=1.-exp(-tau); if(al<.004) discard; float dist=max(far0/max(tau,1e-6),1.); vec3 p=d*dist;
  // What a slope hides is not seen: rags of it hung in the sky and lay on the wave.
  { float l=length(place(d*max(min(near0,dist)*.97,.5)/sY.w)); gl_FragDepth=clamp(1.-(sLens.z/max(l*max(dot(d,sColumns[3].xyz),1e-4),1e-6)-sLens.w),0.,.9999999); }
  float mu=dot(S0(),up), c=dot(d,S0()), g=.62, q=1.+g*g-2.*g*c, open=cloudLit(p/sY.w,1.); vec3 E=airSunAt(length(p+aEye.xyz),mu)*open, sky=skyAt_(mu,p/sY.w), L=E*(.0796*.62*(1.-g*g)/(q*sqrt(q))+.055)+sky*.29, hL, hT;
  airThrough(d,dist,hL,hT); hL=dull_(hL,p/sY.w,1.); o=vec4(rtsEncodeScene(L*hT+hL)*al,al); }
)";
    // Within the wave: its water takes the light on the way down and on the way to the eye, bubbles and silt drift by, and the surface is seen from beneath: the sky in a round window, beyond it the water's own mirror.
    static constexpr const char* kInside=R"(
in vec3 vRay; layout(location=0) out vec4 o;
const vec3 kDown=vec3(.080,.040,.042), kAlong=vec3(.120,.070,.075);
// Metres of water over a place: north, along, up from the eye. chop: with the seas on the wave.
float above(vec3 p,bool chop){ float y=p.y+sAt.z, s=sRidge.y+p.x-(waveAside(y)-waveAside(sAt.z))-waveBend(y)*sAt.y; return waveHigh(s,y)+(chop?waveChop(s,y,1.5)*waveBig(y):0.)-(sZ.w+p.z); }
// The same for a ray that has gone t metres: no chop where its smooth height is farther than any chop reaches, and none finer than a pixel sees.
float roof_(vec3 p,float t){ float y=p.y+sAt.z, s=sRidge.y+p.x-(waveAside(y)-waveAside(sAt.z))-waveBend(y)*sAt.y, a=waveHigh(s,y)-(sZ.w+p.z), e=waveBell(s); return a>75.*e*e+45.*exp(-s*s/4900.)?a:a+waveChop(s,y,max(1.5,t*.05))*waveBig(y); }
// The light at a depth: shafts wander in it, the narrower the nearer the surface.
vec3 lightAt(vec3 p,float depth,vec3 E,vec3 sky,vec3 To){ vec3 at=p+To*min(depth,60.)/max(To.z,.3); float n=drawn(vec2(16.),at.yx+sPlace.yx+sDrift[2].xy)+.7*drawn(vec2(4.),at.yx+sPlace.yx+sDrift[3].xy); return (E*max(1.+3.*n*exp(-depth/45.),.15)+sky)*exp(-kDown*depth); }
void main(){ vec3 d0=normalize(vRay), d=vec3(dot(d0,sX.xyz),dot(d0,sY.xyz),dot(d0,sZ.xyz)), up=sZ.xyz, To=vec3(dot(S0(),sX.xyz),dot(S0(),sY.xyz),dot(S0(),up)); float mu=To.z, jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  vec3 E=airSunAt(sX.w+waveTall(sAt.z),mu)*cloudLit(vec3(0.),1.)*max(mu,0.)*.95, sky=skyAt_(mu,vec3(0.)); const vec3 tint=vec3(.022,.034,.034);
  // To the surface or to the bed.
  float t0=0., t1=0., hit=0.; for(int i=0;i<23;i++){ t1=.25*pow(1.36,float(i)); if(roof_(d*t1,t1)<0.){ hit=1.; break; } if(sZ.w+d.z*t1<0.){ hit=2.; break; } t0=t1; }
  if(hit==1.) for(int i=0;i<9;i++){ float m=.5*(t0+t1); if(roof_(d*m,m)<0.) t1=m; else t0=m; } if(hit==2.) t1=sZ.w/max(-d.z,1e-4);
  float end=hit==0.?160.:min(t1,160.); vec3 L=vec3(0.), T=vec3(1.); float was=0.;
  for(int i=0;i<12;i++){ float to=end*pow((float(i)+1.)/12.,1.6), dt=to-was, t=was+dt*mix(.5,jit,.18); was=to; vec3 p=d*t; float depth=max(above(p,false),0.); vec3 step_=exp(-kAlong*dt); float c=dot(d,To), g=.55+.9*pow(max(c,0.),6.); L+=T*(1.-step_)*lightAt(p,depth,E*g,sky,To)*tint/(kAlong*4.); T*=step_; }
  float al=1.; if(hit==1.){ vec3 p=d*t1; float e=.6; vec3 N=normalize(vec3(-(above(p+vec3(e,0.,0.),true)-above(p-vec3(e,0.,0.),true))/(2.*e),-(above(p+vec3(0.,e,0.),true)-above(p-vec3(0.,e,0.),true))/(2.*e),1.)); vec2 g=vec2(0.); float a=.075, cell=8.; for(int i=0;i<5;i++){ vec3 r=ripple((p.yx+sPlace.yx+sDrift[i%5].xy)/cell,vec2(512./cell)); g+=r.yz*a*(1.-smoothstep(.1,.4,t1*sForm.w/cell)); cell*=.5; } N=normalize(N+vec3(-g.y,-g.x,0.));
    float c=dot(d,N); vec3 out_=refract(d,-N,1.33); float F=1.; vec3 seen=vec3(0.); if(c>0.&&dot(out_,out_)>.5){ float r0=(1.33*c-dot(out_,N))/(1.33*c+dot(out_,N)), r1=(c-1.33*dot(out_,N))/(c+1.33*dot(out_,N)); F=clamp(.5*(r0*r0+r1*r1),0.,1.); seen=sky*.3183*mix(1.5,.85,clamp(out_.z,0.,1.))*smoothstep(-.3,.1,out_.z)+E*(40.*pow(max(dot(out_,To),0.),3000.)+.5*pow(max(dot(out_,To),0.),24.)); }
    vec3 back=(E+sky)*tint/(kAlong*4.)*1.2*exp(-kDown*2.);
    // Foam over it: from beneath a grey roof with the light coming through its holes.
    float y=p.y+sAt.z, s=sRidge.y+p.x-(waveAside(y)-waveAside(sAt.z))-waveBend(y)*sAt.y; vec2 c0=vec2(p.y+sFlow.x,waveAlong(s)); vec2 px=vec2(t1*sForm.w,0.); vec4 f=mix(tapFoam(LAY2,flowB(c0,-DOWN),px,px.yx),tapFoam(LAY2,flowA(c0,-DOWN),px,px.yx),sFlow.w)*.7+.3*tapFoam(LAY3,c0,px,px.yx); float roof=smoothstep(.62,1.05,f.x+.35*f.y+.7*waveWhite(waveAlong(s),y)-.1)*.85; seen=mix(mix(seen,back,F),(E*.35+sky*.5)*.3183*.55,roof); L+=T*seen; }
  else if(hit==2.) { vec3 k=T*exp(-kDown*max(above(d*t1,false),0.)); al=1.-dot(k,vec3(.2,.5,.3)); }
  // What drifts by: silt everywhere, bubbles where the crest has beaten air into the water. Three shells round the eye, each its own cells.
  float depth0=max(above(vec3(0.),false),0.), air=exp(-depth0/45.)*exp(-abs(sRidge.y)/600.); vec3 near=lightAt(vec3(0.),depth0,E,sky,To);
  for(int i=0;i<7;i++){ float r=.5*pow(1.55,float(i)); if(r>t1) break; vec3 q=vec3(sPlace.x,sPlace.y,mod(sZ.w,64.))+d*r; q.z-=mod(sPlace.z*.22*float(i%2),64.); q.x+=.3*sin(q.z*1.7+sPlace.z*.6); float cell=r*(i%2==0?.085:.05); vec3 k=floor(q/cell), f=q/cell-k-.5; uint h=mixed(uvec3(ivec3(k)+4096)+uint(i)*977u); vec3 of=(vec3(float(h&255u),float((h>>8)&255u),float((h>>16)&255u))/255.-.5)*.8; float big=float(h>>24)/255., some=mix(.06,.34,air); if(big>some) continue;
    vec3 v=f-of; v-=d*dot(v,d); float w=mix(.022,.085,pow(fract(big*37.),3.)), l=length(v), ring=smoothstep(w,w*.3,l)+.9*air*smoothstep(w*.45,w*.75,l)*smoothstep(w,w*.8,l); L+=near*ring*mix(.05,.13,air)*exp(-kAlong*r); }
  if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=vec3(0.); o=vec4(rtsEncodeScene(L/max(al,.02))*al,al); }
)";
    // From space. A crest is a kilometre or two wide there, much less than a pixel: it is drawn at least two pixels wide, and the page says so. Dark before it the bed the sea has left,
    // then the slope, white the crest, the foam it leaves. Where they are is what crest() says.
    static constexpr const char* kFar=R"(
in vec3 vRay; layout(location=0) out vec4 o;
// The angle to the last bits of a float (Cephes, atanf): that of some cards is out by a kilometre on a planet, and edges turn into steps.
float arc(float y,float x){ float a=abs(x), b=abs(y), t=min(a,b)/max(max(a,b),1e-30), first=0.; if(t>.41421356){ t=(t-1.)/(t+1.); first=.78539816; } float z=t*t;
  float r=first+t+t*z*(((8.05374450e-2*z-1.38776856e-1)*z+1.99777106e-1)*z-3.33329492e-1); if(b>a) r=1.57079633-r; if(x<0.) r=3.14159265-r; return y<0.?-r:r; }
float dice(int id,uint k){ uint h=uint(id)*0x9E3779B9u^k*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return float(h&65535u)/65535.; }
void main(){ vec3 d=normalize(vRay), eye=vec3(0.,sRidge.x,0.); float R=sX.w, b=dot(d,sColumns[5].xyz)*sRidge.x, c0=(sRidge.x-R)*(sRidge.x+R), q=b*b-c0; if(q<0.||b>0.) discard; float t=c0/(-b+sqrt(q));
  float E=dot(d,sColumns[3].xyz)*t, N=dot(d,sColumns[4].xyz)*t, U=dot(d,sColumns[5].xyz)*t, z=sRidge.z+N, across=sqrt(max(R*R-z*z,1.)), lat=arc(z,across), Y=lat*R; if(abs(lat)>1.26) discard;
  vec3 n=normalize(sColumns[5].xyz*(sRidge.x+U-0.)+(d*t-sColumns[5].xyz*U)); 
  // the axis of the planet, the east at the eye and the third one: the longitude from that of the eye
  vec3 pole=sColumns[4].xyz, side=sColumns[3].xyz, front=normalize(cross(side,pole)); vec3 P=sColumns[5].xyz*sRidge.x+d*t; float lon=arc(dot(P,side),dot(P,front)), cl=cos(lat);
  float x=sColumns[3].w+lon*sColumns[4].w, m0=floor(x+.5), least=9.; int id=0, all=int(6.2831853*sColumns[4].w+.5);
  // Each wave has its own bends (Way): the nearest of three.
  for(int k=-1;k<=1;k++){ int n0=int(m0)+k, i0=(n0+int(sRidge.w+.5)+all*2)%all; float off=x-float(n0)-((dice(i0,1u)-.5)*1.7e5+6e4*sin(Y/1.1e6+dice(i0,2u)*6.2831853)+3.4e4*sin(Y/4.2e5+dice(i0,3u)*6.2831853))/R*sColumns[4].w; if(abs(off)<abs(least)){ least=off; id=i0; } }
  x=least; float s=x/sColumns[4].w*R*cl, mu=max(-dot(d,n),.08), px=t*sForm.w, wide=px/mix(1.,mu,min(abs(dot(d,normalize(cross(pole,n)))),1.));
  float h5=dice(id,5u), high=bigOf(lat,(dice(id,4u)-.5)*1.7,.16+.5*h5*h5), wave0=float(id); s-=1500.*sin(Y/47000.)+(waveAside(Y)-1500.*sin(Y/47000.))*smoothstep(1500.,300.,wide)+wide*.8*sin(Y/(wide*90.)+wave0*2.4)*smoothstep(300.,1500.,wide);
  float gap=R*cl/sColumns[4].w, w=max(1.,wide*.8/700.), T=waveTallest(Y)/sForm.x*high; w=min(w,gap/26000.); if(T<.02) discard;
  float u=s/w, aa=max(wide/w*.7,60.), crest=smoothstep(-350.-aa,-100.,u)*smoothstep(900.+aa,250.,u), slope=smoothstep(-2300.-aa,-1500.,u)*smoothstep(-100.+aa*.5,-500.,u), foam=smoothstep(0.,500.,u)*exp(-max(u,0.)/2600.);
  // No crest breaks all along: stretches of thick foam, stretches where only the slope is seen; wider ones where a pixel is wide.
  float cut=max(1.,wide/900.); vec3 along=vec3(Y/(52000.*cut),wave0*1.7,sPlace.z*.004); float part=.55*grain(along)+.30*grain(along*vec3(3.1,1.,1.)+7.)+.15*grain(along*vec3(9.7,1.,1.)+3.); part=mix(.12,1.25,smoothstep(.32,.64,part))*smoothstep(0.,.5,T);
  vec3 up=n, east=normalize(cross(pole,n)); float m=dot(up,S0()), open=cloudLit(d*(t/sY.w),1.); vec3 Es=airSunAt(R,m)*open, sky=airSky(m), hL, hT; airThrough(d,t,hL,hT);
  float face=max(dot(normalize(up-east*.75),S0()),0.); vec3 white=vec3(.74,.78,.80)*.3183*(Es*max(m,0.)+sky), wall=vec3(.055,.085,.095)*.3183*(Es*face*1.6+sky);
  // From high up a crest is much less than a pixel and hardly to be seen; what is seen is the water it has beaten white. It thins out behind the wave over tens of kilometres, wide where the crest
  // breaks and narrow where it only runs, and winds have drawn it into soft shreds. So no thread is left of a wave, but a long veil with one soft edge.
  float far=smoothstep(250.,2600.,wide), show=sColumns[5].w*mix(.25,1.,smoothstep(4.,17.,gap/wide)), rough=max(wide*5.,9000.), reach=mix(4200.,min(8000.+34000.*grain(along*.6+3.)*smoothstep(.2,.9,high),gap*.17),smoothstep(100.,1200.,wide))+wide*1.5,
    shred=.55*grain(vec3((Y+.5*s)/(rough*2.6),s/(rough*1.5)+wave0*9.,2.+sPlace.z*.002))+.45*grain(vec3((Y-.7*s)/(rough*.8),s/(rough*.6)+wave0*5.,4.)), edge=600.+wide*2.6,
    veil=smoothstep(-edge,edge*.8,s)*exp(-max(s,0.)/reach)*(.20+.80*smoothstep(.24,.74,shred)), aS=slope*.85*(1.-far), aW=clamp(mix(crest*.95*(.30+.62*part)+foam*(.12+.55*part),0.,far)+veil*mix(.45,.10+.46*grain(along*.8+11.),far)*smoothstep(.05,.55,high),0.,.95);
  white*=mix(1.,.80,far); vec3 L=wall*aS; float al=aS; L=L*(1.-aW)+white*aW; al=al*(1.-aW)+aW; al*=show; L*=show; if(al<.004) discard;
  o=vec4(rtsEncodeScene((L/al)*hT+hL)*al,al); }
)";
};

} // namespace genesis::world
