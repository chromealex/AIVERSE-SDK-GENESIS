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
    double front=640, back=2300;// m: in so many the slope before the crest, and the one behind it, falls e times
};

class Surge final : public Layer {
public:
    explicit Surge(std::function<const Air*(int)> air, bool phone=false) : air_(std::move(air)), phone_(phone), nx_(phone ? 88 : 100), ny_(phone ? 160 : 640) {}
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
    /// No crest is as high all along as in the film: each has one great stretch, and falls to a third beyond its ends. Share of the height, by its number.
    static double big(int id, double lat) { const Way w(id); return .3+.7*(1-ease(w.half-.1,w.half+.14,std::fabs(lat-w.middle))); }
    /// A place on the great stretch of a wave near a longitude, not far from the equator: latitude and longitude of the crest, radians.
    std::pair<double,double> great(double longitude, double jd) const {
        const double step=2*planet::kPi/spec_.ridges; std::pair<double,double> best{.12,crest(longitude,.12,jd)}; double least=1e9;
        for (int k=-8;k<=8;++k) for (int i=-6;i<=6;++i) { const double lat=.12+i*.05; int id=0; const double at=crest(longitude+k*step,lat,jd,&id), cost=std::fabs(at-longitude)/step+std::fabs(i)*.35; if (big(id,lat)>.985 && cost<least) { least=cost; best={lat,at}; } }
        return best;
    }
    /// Metres the sea has drawn back by, below zero, before the crest that comes: shoals fall dry. The same as waveEbb() below.
    double ebb(Vec up, double jd) const { const double s=-before(up,jd), lat=std::asin(std::clamp(up.y,-1.,1.)); return s>0 ? 0 : -4*ease(-13000,-6000,s)*(1-ease(.87,1.26,std::fabs(lat))); }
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
        const std::string shape=std::string(kPlaceGlsl)+"#define COLUMNS "+std::to_string(nx_/4+1)+"\n#define ROWS "+std::to_string(ny_/4+1)+"\n"+kBlock+kShape, air=shape+airGlsl(0)+(phone_ ? "#define OCTAVES 7\n#define WALK 8\n#define FOAMS 4\n#define BUBBLES 3\n" : "#define OCTAVES 14\n#define WALK 22\n#define FOAMS 7\n#define BUBBLES 6\n")+kLightGlsl;
        enum class Kind { Lit, Sheet, Blend, Floor, Full };
        std::string last; const auto make=[&](const std::string& v, const std::string& f, int textures, int blocks, Kind kind, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; if (v+f==last) d.shader=shaders_.back(); else { d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader); last=v+f; }
            d.stride=8; d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,gfx::VertexFormat::Float2,0}; d.attrCount=1;
            if (kind==Kind::Sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind>=Kind::Floor) { d.stride=0; d.attrCount=0; d.indexType=gfx::IndexType::None; d.depthTest=kind==Kind::Floor; }
            if (kind>=Kind::Blend) { d.blend=gfx::BlendMode::Premultiplied; d.depthWrite=false; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        const std::string wave=shape+"#define CHOP waveChop(s,y,max(sRidge.z*length(vec2(t,s-sRidge.y)),min(sRidge.w*length(vec2(s-sRidge.y,max(sZ.w-waveTall(y)*waveBell(s),0.))),14.+.1*abs(s))))\n"+kVertex;
        const std::string whole=shape+kWhole; lit_=make(wave,air+kWater+kLit,CloudAir::kTextures,3,Kind::Lit,"giant wave"); thin_=make(wave,air+kWater+kLit,CloudAir::kTextures,3,Kind::Blend,"giant wave, back"); bare_=make(wave,shape+kSheet,0,1,Kind::Sheet,"giant wave, sheet");
        still_=make(whole,air+"uniform sampler2D tex"+std::to_string(CloudAir::kTextures)+";\n#define tBed tex"+std::to_string(CloudAir::kTextures)+"\n"+kWater+kStill,CloudAir::kTextures+1,3,Kind::Floor,"giant wave in the sea before it"); 
        spray_=make(whole,air+kSpray,CloudAir::kTextures,3,Kind::Floor,"giant wave, spray"); inside_=make(whole,air+kInside,CloudAir::kTextures,3,Kind::Full,"inside a giant wave"); far_=make(whole,air+kFar,CloudAir::kTextures,3,Kind::Full,"giant waves from space");
        std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny_;++j) for (int i=0;i<=nx_;++i) { v.push_back(float(i)); v.push_back(float(j)); }
        for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) { const int a=j*(nx_+1)+i; for (int q:{a,a+1,a+nx_+2,a,a+nx_+2,a+nx_+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="giant wave"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); index_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        return inside_.valid() && lit_.valid() && thin_.valid() && bare_.valid() && still_.valid() && spray_.valid() && far_.valid() && points_.valid() && index_.valid();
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
        u.place={float(e-std::floor(e/kCell)*kCell),float(n-std::floor(n/kCell)*kCell),float(std::fmod(live_,36000.)),0};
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
        for (auto& o:over_) { if (o.before && !laid_) { dev.setTexture(CloudAir::kTextures,f.groundSheet); whole(dev,still_,a,o.still); } if (spray && !torn_) whole(dev,spray_,a,o.spray); }
        laid_=true; torn_=torn_ || spray;
    }
    int host() const override { return body_; }
    bool moves() const { return !shown_.empty() || globe_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&lit_,&thin_,&bare_,&still_,&spray_,&far_,&inside_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&points_,&index_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr double kFast=600, kGone=3e5, kSink=1.5, kCell=512;      // times faster from space; m: from here up a wave is no mesh any more, its foot lies so deep in the sea, the longest ripple
    static constexpr int kMost=4;
    struct Uniforms { float clip[16]; float4 x, y, z, at, form, ridge, drift[5], place, lens, bend; float columns[34*4], rows[161*4]; };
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
    static double aside(double y) { return 1500*std::sin(y/47000)+420*std::sin(y/13000+2)+130*std::sin(y/2900+1)+60*std::sin(y/1070+4)+26*std::sin(y/330+1.4*std::sin(y/900)); }
    static double peak(double u) { const double s=std::sin(u); return 1.07-std::sqrt(s*s+.02); }
    /// Seas on the back of the wave, sharp at the top, longer along the crest than across, five sizes from 280 m to 8. The same as waveChop below.
    double chop(double s, double y) const {
        const double t=std::fmod(live_,36000.), e=bell(s)*bell(s)*spec_.height/1200; if (e<.004) return 0;
        return e*(34*(peak(s/90+1.6*std::sin(y/187)+.7*std::sin(y/210)+t*.05)*(.4+.6*peak(y/110+1.6*std::sin(s/180)-t*.03))-.24)
            +20*(peak(s/35+1.5*std::sin(y/136)+.7*std::sin(y/190)-t*.13)*(.4+.6*peak(y/80+1.5*std::sin(s/70)+t*.078))-.24)
            +8.5*(peak(s/15+1.4*std::sin(y/56.1)+.7*std::sin(y/77)+t*.21)*(.4+.6*peak(y/33+1.4*std::sin(s/30)-t*.126))-.24)
            +3.6*(peak(s/6.3+1.3*std::sin(y/23.8)+.7*std::sin(y/31)-t*.33)*(.4+.6*peak(y/14+1.3*std::sin(s/12.6)+t*.198))-.24)
            +1.5*(peak(s/2.6+1.2*std::sin(y/9.5)+.7*std::sin(y/13)+t*.52)*(.4+.6*peak(y/5.6+1.2*std::sin(s/5.2)-t*.312))-.24))+lip(s,y,t);
    }
    /// The torn top itself: heaps of thrown water some tens of metres long that come and go.
    static double lip(double s, double y, double t) {
        const double a=std::exp(-(s-6)*(s-6)/4900), b=std::exp(-(s+4)*(s+4)/900); if (a<.004) return 0;
        return a*24*(peak(y/41+1.5*std::sin(y/97)+.8*std::sin(s/45)+t*.13)*peak(y/67-s/60-t*.19)-.16)+b*(17*(peak(y/15+1.3*std::sin(y/37)+s/24-t*.31)*peak(y/23+t*.41)-.16)+8*(peak(y/5.3+1.2*std::sin(y/11)-s/11+t*.7)-.35));
    }
    double tall(double lat) const { const double y=lat*radius_; return spec_.height*(1-ease(.87,1.26,std::fabs(lat)))*(.74+.03*std::sin(y/31000)+.035*std::sin(y/9300+1)+.065*std::sin(y/2600+2.1*std::sin(y/7100))+.075*std::sin(y/870+1.7*std::sin(y/2300)+3)+.036*std::sin(y/310+1.9*std::sin(y/810))+.014*std::sin(y/118+1.6*std::sin(y/290))); }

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
    static void whole(gfx::Device& dev, gfx::PipelineHandle pipe, const Air* air, Uniforms& u) { if (!pipe.valid()) return; dev.setPipeline(pipe); air->bind(dev,0); dev.setUniforms(0,&u,sizeof u); dev.draw(3); }
    void one(gfx::Device& dev, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air, Uniforms& u) {
        if (!pipe.valid()) return;
        dev.setPipeline(pipe); if (air) air->bind(dev,0); dev.setVertexBuffer(points_,0); dev.setIndexBuffer(index_);
        std::copy(clip.m,clip.m+16,u.clip); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(count_);
    }

    std::function<const Air*(int)> air_; bool phone_; int nx_, ny_, body_=-1; double radius_=1, jd_=0; SurgeSpec spec_; std::vector<Uniforms> shown_; std::vector<Over> over_; std::vector<std::pair<double,double>> way_; std::string error_;
    Uniforms all_{}; bool globe_=false, laid_=false, torn_=false, drowned_=false; double gone_=0, live_=0, pace_=1, wait_=0; bool passed_=false, rides_=false; double deep_=kDeep, under_=-1e9;       // seconds the waves have gone and those of the page
    gfx::PipelineHandle lit_, thin_, bare_, still_, spray_, far_, inside_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle points_, index_; std::uint32_t count_=0;

    // sX, sY, sZ: east, north, up at the eye in the scene; w: radius, metres in a scene unit, height of the eye. sAt: sine and cosine of its latitude, metres
    // from the equator, metres to the north and south that are drawn. sForm: height, front, back, a pixel at one metre. sRidge: the crest from the eye, radians of
    // longitude; the eye from the crest, m. sDrift: the ripples. sColumns, sRows: metres from the crest and from the eye's own parallel of the points of the mesh.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sX,sY,sZ,sAt,sForm,sRidge,sDrift[5],sPlace,sLens,sBend,sColumns[34],sRows[161]; };\n";
    static constexpr const char* kShape=R"(
float waveAside(float y){ return 1500.*sin(y/47000.)+420.*sin(y/13000.+2.)+130.*sin(y/2900.+1.)+60.*sin(y/1070.+4.)+26.*sin(y/330.+1.4*sin(y/900.)); }
// The wave's own bends, metres at the equator from where it is at the latitude of the eye, and how steeply it runs aside; its great stretch. See Way.
float waveBend(float y){ float a=(y-sAt.z)/1.1e6*.5, b=(y-sAt.z)/4.2e5*.5; return 1.2e5*cos(sBend.x+a)*sin(a)+6.8e4*cos(sBend.y+b)*sin(b); }
float waveTurn(float y){ float k=y-sAt.z; return .0545455*cos(sBend.x+k/1.1e6)+.0809524*cos(sBend.y+k/4.2e5); }
float bigOf(float lat,float middle,float part){ return 1.-.7*smoothstep(part-.1,part+.14,abs(lat-middle)); }
float waveBig(float y){ return bigOf(y/sX.w,sBend.z,sBend.w); }
float waveTallest(float y){ return sForm.x*(1.-smoothstep(.87,1.26,abs(y)/sX.w))*(.74+.03*sin(y/31000.)+.035*sin(y/9300.+1.)+.065*sin(y/2600.+2.1*sin(y/7100.))+.075*sin(y/870.+1.7*sin(y/2300.)+3.)+.036*sin(y/310.+1.9*sin(y/810.))+.014*sin(y/118.+1.6*sin(y/290.))); }
float waveTall(float y){ return waveTallest(y)*waveBig(y); }
float waveBell(float s){ float r=s<0.?110.:420.; return exp(-(sqrt(s*s+r*r)-r)/(s<0.?sForm.y:sForm.z)); }
// The sea draws back before a crest, as before a tsunami: its level, m.
float waveEbb(float s){ return -4.*smoothstep(-13000.,-6000.,s); }
float peak(float u){ u=sin(u); return 1.07-sqrt(u*u+.02); }
// fine: metres between the points it is asked for; what is too short for them is left out.
float waveChop(float s,float y,float fine){ float t=sPlace.z, e=waveBell(s); e*=e*sForm.x/1200.; if(e<.004) return 0.; float v=0., k=0.;
  k=1.-smoothstep(.2,.45,fine/280.); if(k>0.) v+=k*34.*(peak(s/90.+1.6*sin(y/187.)+.7*sin(y/210.)+t*.05)*(.4+.6*peak(y/110.+1.6*sin(s/180.)-t*.03))-.24);
  k=1.-smoothstep(.2,.45,fine/110.); if(k>0.) v+=k*20.*(peak(s/35.+1.5*sin(y/136.)+.7*sin(y/190.)-t*.13)*(.4+.6*peak(y/80.+1.5*sin(s/70.)+t*.078))-.24);
  k=1.-smoothstep(.2,.45,fine/47.); if(k>0.) v+=k*8.5*(peak(s/15.+1.4*sin(y/56.1)+.7*sin(y/77.)+t*.21)*(.4+.6*peak(y/33.+1.4*sin(s/30.)-t*.126))-.24);
  k=1.-smoothstep(.2,.45,fine/20.); if(k>0.) v+=k*3.6*(peak(s/6.3+1.3*sin(y/23.8)+.7*sin(y/31.)-t*.33)*(.4+.6*peak(y/14.+1.3*sin(s/12.6)+t*.198))-.24);
  k=1.-smoothstep(.2,.45,fine/8.); if(k>0.) v+=k*1.5*(peak(s/2.6+1.2*sin(y/9.5)+.7*sin(y/13.)+t*.52)*(.4+.6*peak(y/5.6+1.2*sin(s/5.2)-t*.312))-.24);
  float a=exp(-(s-6.)*(s-6.)/4900.), b=exp(-(s+4.)*(s+4.)/900.); a*=1.-smoothstep(.2,.45,fine/130.); return v*e+a*24.*(peak(y/41.+1.5*sin(y/97.)+.8*sin(s/45.)+t*.13)*peak(y/67.-s/60.-t*.19)-.16)+b*(17.*(1.-smoothstep(.2,.45,fine/47.))*(peak(y/15.+1.3*sin(y/37.)+s/24.-t*.31)*peak(y/23.+t*.41)-.16)+8.*(1.-smoothstep(.2,.45,fine/17.))*(peak(y/5.3+1.2*sin(y/11.)-s/11.+t*.7)-.35)); }
// The back of a wave runs out into the sea over kilometres: how much of it covers what lies under it. Below 1 it is no part of the solid picture, but laid over the sea.
float waveThin(float s,float h,float y){ return s<0.?1.:smoothstep(.3,clamp(.3*waveTall(y),1.,45.),h); }
float waveHigh(float s,float y){ return waveTall(y)*waveBell(s)-1.5; }
)";
    // Metres from the eye without big numbers: half angles.
    static constexpr const char* kVertex=R"(
layout(location=0) in vec2 aAt; out vec3 vPos; out vec4 vWave;
void main(){
  int i=int(aAt.x+.5), j=int(aAt.y+.5); float s=sColumns[i>>2][i&3], t=sRows[j>>2][j&3], y=clamp(sAt.z+t,-1.28*sX.w,1.28*sX.w), h=waveHigh(s,y)+CHOP*waveBig(y), dp=(y-sAt.z)/sX.w, cp=cos(y/sX.w), dl=sRidge.x+(s+waveAside(y))/(sX.w*cp)+waveBend(y)/sX.w;
  float r=sX.w+h, a=sin(dp*.5), b=sin(dl*.5), k=2.*cp*b*b; vec3 q=vec3(r*cp*sin(dl),r*(sin(dp)+sAt.x*k),-r*(2.*a*a+sAt.y*k)+h-sZ.w);
  vWave=vec4(s,y-sAt.z,h,dl*sX.w*sAt.y); vPos=(sX.xyz*q.x+sY.xyz*q.y+sZ.xyz*q.z)/sY.w; gl_Position=sClip*vec4(place(vPos),1.); }
)";
    static constexpr const char* kSheet=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ if(vWave.z<.3||waveThin(vWave.x,vWave.z,vWave.y+sAt.z)<1.) discard; o=vec4(.03,.04,.04,vWave.z); oMarks=vec4(0.); }
)";
    static constexpr const char* kLightGlsl=R"(
vec3 S0(){ return aTo.xyz; }
// Light of the sky at a place of the scene: under a closed cover it is grey, else foam and spray are blue beneath grey clouds.
vec3 skyAt_(float mu,vec3 p){ vec3 k=airSky(mu); return aRoofMap.x<=0.?k:mix(vec3(1.02,1.,.97)*dot(k,vec3(.25,.5,.25)),k,.15+.85*cloudOpen(p*aRoof.w).x); }
// So is the light the air adds on the way to something high, k of it: the sheet of haze knows nothing of the clouds over it.
vec3 dull_(vec3 L,vec3 p,float k){ return aRoofMap.x<=0.?L:mix(L,vec3(1.02,1.,.97)*dot(L,vec3(.25,.5,.25)),k*.85*(1.-cloudOpen(p*aRoof.w).x)); }
// Share of the star's rays that pass the crest on their way to a place s before it, h over the still sea: the top hangs in spray, so the edge of the shadow is soft.
float waveClear(float s,float h,float y,vec3 up,vec3 east){ if(s>=20.) return 1.; float mu=dot(S0(),up), e=dot(S0(),east); if(e<=.01) return 1.; float over=h-min(s,0.)/e*mu, T=waveTall(y); return mix(smoothstep(T-15.,T+95.,over),1.,smoothstep(-190.,20.,s)); }
// How much of what a ray along `to`, from a place s before the crest and h over the sea, meets is the slope of the wave; soft: slopes too small to see. waveWall: what comes from there.
float waveMet(vec3 to,float s,float h,float y,vec3 up,vec3 east,float soft){ float z=dot(to,up), l=max(length(to-up*z),1e-3), way=dot(to,east)/l; if(s>-60.||way<.02) return 0.; return smoothstep(-soft,soft,(waveTall(y)-h)*way/(60.-s)-z/l-soft*.4); }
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
// Foam and torn water: noise of seven sizes, folded by itself. About -.6 to .6.
float foamy(vec2 at,float pixel){ vec2 w=vec2(drawn(vec2(64.),at+31.),drawn(vec2(64.),at+vec2(97.,13.)))*26.+vec2(drawn(vec2(16.),at),drawn(vec2(16.),at+71.))*7.; float v=0., a=.62, c=64.;
  for(int i=0;i<FOAMS;i++){ float k=1.-smoothstep(.12,.42,pixel/c); if(k<=0.) break; v+=a*k*drawn(vec2(c),at+w+float(i)*37.3); c*=.5; a*=.66; } return v*1.12; }
// The same foam under the eye: heaps of bubbles from a metre down to three centimetres, open holes between them. About -.6 to .6, 0 from afar.
float bubbled(vec2 at,float pixel){ float v=0., a=.55, c=1.; vec2 w=vec2(drawn(vec2(2.),at+3.),drawn(vec2(2.),at+vec2(41.,8.)))*.9; for(int i=0;i<BUBBLES;i++){ float k=1.-smoothstep(.12,.42,pixel/c); if(k<=0.) break; float n=drawn(vec2(c),at+w+float(i)*17.7); v+=a*k*(i<2?n:.35-1.6*abs(n)); c*=.5; a*=.86; } return v; }
// Threads between the bubbles, meshes of `c` metres.
float laced(vec2 at,float c,float pixel){ float k=1.-smoothstep(.12,.4,pixel/c); if(k<=0.) return 0.; vec2 w=vec2(drawn(vec2(c*.5),at+17.),drawn(vec2(c*.5),at+vec2(5.,43.)))*c*.35; return k*(1.-smoothstep(.0,.085+.5*pixel/c,abs(drawn(vec2(c),at+w)))); }
uint mixed(uvec3 q){ uint h=q.x*374761393u+q.y*668265263u+q.z*2246822519u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
float grain(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); uvec3 q=uvec3(ivec3(i)); vec4 a, b; for(int k=0;k<4;k++){ uvec3 c=uvec3(uint(k&1),uint(k>>1),0u); a[k]=float(mixed(q+c)&65535u); b[k]=float(mixed(q+c+uvec3(0u,0u,1u))&65535u); }
  vec4 m=mix(a,b,f.z)/65535.; vec2 n=mix(m.xz,m.yw,f.x); return mix(n.x,n.y,f.y); }
// The first tongue of water that runs over the bed before a wave. Metres behind its ragged edge, below zero: not there yet. c0: the frame of the wave.
float washed(vec2 c0,float s,float y,float low,float pixel){ float v=sForm.x*.74*waveBig(y)*waveBell(s); return sForm.y*log(max(v,1e-3)/.95)+420.*(grain(vec3(y/900.,s/1500.,51.))-.5)+300.*(grain(vec3(y/260.+s/900.,s/420.,52.))-.5)+150.*(grain(vec3(y/97.,s/190.+y/700.,53.))-.5)*smoothstep(60.,20.,pixel)+95.*drawn(vec2(64.,128.),c0+9.)*smoothstep(14.,5.,pixel)+44.*drawn(vec2(32.),c0+21.)*smoothstep(9.,3.,pixel)+20.*drawn(vec2(8.,16.),c0)*smoothstep(4.,1.2,pixel)+8.*drawn(vec2(4.),c0+3.)*smoothstep(1.4,.5,pixel)+3.*drawn(vec2(1.,2.),c0)*smoothstep(.5,.15,pixel)+low*60.; }
// Its foam: thick at the edge, then lace, x; how thick, y.
vec2 froth(vec2 c0,float y,float s,float behind,float pixel){ vec2 q0=vec2(c0.x+c0.y,c0.y-c0.x)+14.*vec2(drawn(vec2(32.),c0+5.),drawn(vec2(32.),c0+77.)); float F=foamy(c0,pixel), far=abs(behind), edge=exp(-far/(14.+2.5*pixel))*mix(1.,.55,smoothstep(3.,14.,pixel));
  float wide=.46*grain(vec3(y/900.,s/2100.,11.))+.28*grain(vec3(y/230.,s/600.,12.))+.16*mix(.5,grain(vec3(y/64.,s/170.,13.)),smoothstep(30.,8.,pixel))+.10*mix(.5,grain(vec3(y/19.,s/46.,14.)),smoothstep(9.,2.,pixel)), some=smoothstep(.47,.74,wide+.16*exp(-far/240.))*mix(exp(-far/160.),1.,smoothstep(16.,5.,pixel));
  float k=smoothstep(-.10,.34,F*.9+edge*.95+some*.72-.56), n=ripple((q0+31.)/vec2(16.),vec2(32.)).x+.7*ripple((q0+7.)/vec2(4.,8.),vec2(128.,64.)).x; k*=mix(mix(.62,smoothstep(-.42,.30,n),smoothstep(4.,.8,pixel)),1.,edge*.8);
  // Lace only round the patches, its meshes from two metres to fourteen, torn.
  float torn=smoothstep(-.12,.30,drawn(vec2(32.,64.),c0+3.)+.6*drawn(vec2(8.,16.),c0+19.)), size=grain(vec3(y/75.,s/120.,15.)), web=laced(c0,16.,pixel)*smoothstep(.45,.75,size)*.7+laced(c0+5.,4.,pixel)*smoothstep(.65,.35,size)*.55+laced(c0+9.,2.,pixel)*.30;
  return vec2(max(k*.92,web*torn*smoothstep(.10,.60,some)*.75),F); }
)";
    // One water for all of it, from the flat sea before the wave to its back: slope, ripples, mirror, foam. way, s, h: where, metres from the crest and over the still sea; rags: how much of the foam of the first water.
    static constexpr const char* kWater=R"(
vec3 waveWater(vec3 at_,vec2 way,float s,float h,float dist,vec3 d,vec3 up,vec3 north,vec3 east,float rags){ float y=way.x, Y=y+sAt.z; vec3 V=-d, S=S0();
  float T=waveTall(Y), B=waveBell(s), w=s<0.?sForm.y:sForm.z, r0=s<0.?110.:420., hs=-T*B*s/(sqrt(s*s+r0*r0)*w), my=(1500./47000.)*cos(Y/47000.)+(420./13000.)*cos(Y/13000.+2.)+(130./2900.)*cos(Y/2900.+1.)+(60./1070.)*cos(Y/1070.+4.)+26.*cos(Y/330.+1.4*sin(Y/900.))*(1./330.+1.4/900.*cos(Y/900.))+waveTurn(Y)*sAt.y,
    ty=sForm.x*waveBig(Y)*((.03/31000.)*cos(Y/31000.)+(.035/9300.)*cos(Y/9300.+1.)+.065*cos(Y/2600.+2.1*sin(Y/7100.))*(1./2600.+2.1/7100.*cos(Y/7100.))+.075*cos(Y/870.+1.7*sin(Y/2300.)+3.)*(1./870.+1.7/2300.*cos(Y/2300.))+.036*cos(Y/310.+1.9*sin(Y/810.))*(1./310.+1.9/810.*cos(Y/810.))+.014*cos(Y/118.+1.6*sin(Y/290.))*(1./118.+1.6/290.*cos(Y/290.))), hy=B*ty-hs*my;
  { float e=max(.5,dist*sForm.w*1.2/clamp(dot(V,normalize(up-east*hs-north*hy)),.22,1.)), c=waveChop(s,Y,e), k=mix(waveBig(Y),0.,smoothstep(13.,26.,dist*sForm.w)); if(k>0.){ hs+=k*(waveChop(s+e,Y,e)-c)/e; hy+=k*(waveChop(s,Y+e,e)-c)/e; } }
  float steep=clamp(abs(hs)/1.1,0.,1.), pixel=dist*sForm.w/max(abs(dot(V,normalize(up-east*hs-north*hy))),.15);
  vec2 g=vec2(0.), at=vec2(way.y,y); float cell=512., rough=0., lost=0., amp=.010;
  for(int i=0;i<OCTAVES;i++){ float n=512./cell, k=(1.-smoothstep(.2,.65,pixel/cell))*smoothstep(20.,8.,pixel); int m=min(i,9); vec2 D=m%2==0?sDrift[m/2].xy:sDrift[m/2].zw; if(k<=0.){ lost+=amp*amp*.5; cell*=.5; amp*=1.27; continue; }
    vec3 r=ripple((at+D)/cell,vec2(n)); g+=r.yz*amp*k*1.6; lost+=(1.-k)*amp*amp*.5; if(i>1&&i<8) rough+=r.x*k*(i<5?.9:.6); cell*=.5; amp*=1.27; }
  // Close to its top the slope is a sea of its own: every size of ripple is steeper there.
  vec2 a0=vec2(y,way.y), c0=vec2(y+sPlace.y,s+mod(sPlace.z*3.,512.))+60.*(vec2(grain(vec3(Y/1300.,s/1700.,21.)),grain(vec3(Y/1100.,s/1500.,22.)))-.5)*smoothstep(4.,12.,pixel); float T1=max(T,1.), q=clamp(h/T1,0.,1.), wild=smoothstep(.12,.8,q); g*=1.+1.5*wild;
  vec3 N=normalize(up-east*(hs+g.x)-north*(hy+g.y)); { float k=dot(N,V); N=normalize(N+V*max(.10-k,0.)); } float nv=clamp(dot(N,V),.02,1.);      // a slope that looks away is not seen: it would be a black dot
  float r=length(at_*sY.w+aEye.xyz), mu=dot(up,S), lit=cloudLit(at_,waveClear(s,h,Y,up,east)); vec3 E=airSunAt(r,mu)*lit, sky=skyAt_(mu,at_);
  // The slope before the crest leans over what lies under it and sees half of the sky at most.
  float open=.5+.5*dot(normalize(up-east*hs),up); vec3 Ed=E*max(dot(N,S),0.)*.95+sky*open;
  // The mirror of the sky, brighter to the horizon; what looks down is the sea before the wave.
  vec3 R=reflect(d,N); float rise=dot(R,up), fr=.02+.98*pow(1.-nv,5.)/(1.+30.*lost); vec3 mirror=mix(sky,vec3(dot(sky,vec3(.33))),.4)*.3183*mix(1.35,.75,smoothstep(0.,.8,rise))*mix(.25,1.,smoothstep(-.35,.05,rise));
  float met=waveMet(R,s,h,Y,up,east,.12); mirror=mix(mirror,waveWall(airSunAt(r,mu)*cloudLit(at_,1.),sky,up,east),met);
  // The star on it: a broad sheen of all the ripples together, sparks only under the eye. Each ripple by itself would make a net of flat bright spots.
  vec3 H=normalize(V+S), Ng=normalize(mix(normalize(up-east*hs-north*hy),N,mix(.22,.45,smoothstep(.02,.6,pixel)))), glit; { float a2=.075+lost*.9, ch=max(dot(Ng,H),1e-3), c2=ch*ch, Dg=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.), ns=max(dot(Ng,S),0.), g0=F*Dg/(4.*max(nv,.2)*max(ns,.1)+.02)*ns*(.75+.35*drawn(vec2(128.,64.),a0+sDrift[1].yx));
    g0*=.42; g0+=pow(max(dot(N,H),0.),900.)*.8*smoothstep(.25,.03,pixel); glit=E*g0*.12/(g0+.12); }
  float ns=max(dot(N,S),0.);
  // Cold grey-green water that carries the silt it has torn off the bed; only the last metres under the crest are thin enough to glow with the star behind them.
  float back=max(dot(d,S),0.), sun=cloudLit(at_,1.); vec3 Es=airSunAt(r,mu)*sun, body=vec3(.020,.034,.036)/3.14159*Ed;
  body+=Es*.3183*vec3(.012,.055,.050)*smoothstep(.965,1.,q)*(s<90.?1.:0.)*(.15+.85*back*back)*(1.-.5*ns);
  // Foam. The top breaks all along: it hangs over the front in ragged tongues, some short, some a quarter of the slope, and lies behind the crest in rags and lace. Lower down the seas on the slope break here and there.
  float Fd=bubbled(c0,pixel), Fi=foamy(c0,pixel);
  // Behind the crest it tears into rags of every size with bare water between: no two alike, none in rows.
  if(s>-40.) { vec2 q=c0+34.*vec2(drawn(vec2(128.),c0+67.),drawn(vec2(128.),c0+vec2(9.,88.))); float big=1.1*(grain(vec3(Y/620.,s/1300.,61.))-.5)+.8*(grain(vec3(Y/210.,s/380.,62.))-.5)+.6*(grain(vec3(Y/83.,s/150.,63.))-.5)*smoothstep(30.,10.,pixel);
    float rags=big*mix(.62,.36,smoothstep(3.,12.,pixel))+.42*drawn(vec2(32.,64.),q)*smoothstep(12.,4.,pixel)+.42*drawn(vec2(16.),q+33.)*smoothstep(6.,2.,pixel)+.40*drawn(vec2(8.,16.),q+7.)*smoothstep(3.5,1.2,pixel)+.36*drawn(vec2(4.),q+3.)*smoothstep(1.6,.5,pixel)+.3*drawn(vec2(2.),q+19.)*smoothstep(.8,.25,pixel); Fi=mix(Fi,rags,smoothstep(-40.,160.,s)); }
  // Before the crest the sea is drawn up the slope: its foam lies in long streaks along the way of the water, not in patches like snow on a mountain.
  vec2 c1=vec2(c0.x,(s+mod(sPlace.z*3.,1024.))*.5); float Fs=0.; if(s<60.) { c1.x+=7.*drawn(vec2(64.,128.),c1+23.); Fs=.55*foamy(c1,pixel)+.75*drawn(vec2(8.,64.),c1+5.)*smoothstep(3.6,1.2,pixel)+.75*drawn(vec2(16.,128.),c1+9.)*smoothstep(7.,2.5,pixel)+.55*drawn(vec2(4.,32.),c1+3.)*smoothstep(1.8,.6,pixel)+.4*drawn(vec2(2.,16.),c1+31.)*smoothstep(.9,.3,pixel); }
  // The tongues reach a quarter of the slope at most: below them nobody asks how they are torn.
  float Fm=mix(Fs,Fi,smoothstep(-160.,60.,s)), high1=T*B, down=T-high1, high0=smoothstep(7.,18.,pixel), comb=-1., torn=0.; if(s>-60.||down<900.) { comb=1.5*(grain(vec3(Y/330.,s/1900.,2.))-.5)+.5*(grain(vec3(Y/1500.,s/3000.,7.))-.5)+.8*(grain(vec3(Y/120.,s/700.,6.))-.5)*smoothstep(50.,20.,pixel)+.5*drawn(vec2(64.,256.),c0+vec2(11.,50.))*smoothstep(16.,6.,pixel)+.8*drawn(vec2(32.,128.),c0+vec2(71.,9.))*smoothstep(8.,3.,pixel)+.6*drawn(vec2(16.,64.),c0+29.)*smoothstep(5.,2.,pixel); torn=high0*(.9*(grain(vec3(Y/420.+s/900.,s/1100.,41.))-.5)+.8*(grain(vec3(Y/170.-s/400.,s/480.,42.))-.5)+.6*(grain(vec3(Y/75.,s/260.,43.))-.5)); } comb*=1.-.45*high0;
  float wide=clamp(pixel-6.,0.,14.), tongue=16.+330.*smoothstep(-.55,.85,comb)*smoothstep(-.7,.1,comb), white=0.; { float before=smoothstep(-.16-.02*wide,.40+.03*wide,(1.-down/tongue)*.62+Fm*1.15+Fd*.35+torn*.8), after=smoothstep(-.06-.006*wide,.30+.013*wide,.25*exp(-max(s,-200.)/(60.+420.*smoothstep(-.2,.5,comb)))+.20*exp(-max(s,-200.)/1400.)-.10+Fm*.95+Fd*.30+torn*(.12+.40*exp(-max(s,0.)/1100.))-.10*high0*smoothstep(0.,1500.,s)); white=mix(before,after,smoothstep(-55.,55.,s+130.*Fm)); }
  float web=mix(exp(-down/(tongue*1.7)),exp(-max(s,0.)/1500.),smoothstep(-40.,40.,s)); if(web>.01) web*=laced(c0,32.,pixel)*.55+laced(c0+vec2(40.,7.),16.,pixel)*.6+laced(c0,4.,pixel)*.45;
  // Seas that break on the slope: white at the top of the chop and of the ripples, a tail below.
  float fine=smoothstep(4.5,1.,pixel), caps=drawn(vec2(32.,8.),a0+sDrift[2].yx)*.7+.55*drawn(vec2(16.,4.),a0+sDrift[3].yx)*fine+.45*drawn(vec2(4.,2.),a0+sDrift[4].yx)*smoothstep(3.,.8,pixel), some=1.6*(grain(vec3(Y/410.,(s+sPlace.z*20.)/350.,1.))-.5)+.9*(grain(vec3(Y/150.,(s+sPlace.z*14.)/130.,4.))-.5);
  float cap=smoothstep(.30,.74,caps*.62+some*.62+Fm*.75+Fd*.40+.06*wild)*mix(.25,1.,wild); white=max(white,max(web*.8,mix(.05*wild,cap*.9,fine)));
  if(s<0.&&h<90.) { float behind=washed(c0,s,Y,0.,pixel); vec2 fr0=froth(c0,Y,s,behind,pixel); white=max(white,fr0.x*smoothstep(90.,8.,h)*rags*mix(1.,.6,smoothstep(6.,30.,pixel))); }
  white=clamp(white*(.92-.45*smoothstep(.10,-.40,Fm)-.12*laced(c0+vec2(3.,8.),8.,pixel)-.55*smoothstep(.02,-.30,Fd)*smoothstep(1.05,.45,white)),0.,.95); float top=smoothstep(.93,1.,q)*(s<0.?1.:smoothstep(400.,40.,s));
  // Foam is heaps and hollows: the hollows are grey.
  float heap=clamp(.80+1.0*Fm+.55*Fd+.25*rough,.30,1.25); vec3 Nf=normalize(up-east*(hs+g.x*.45)-north*(hy+g.y*.45));
  vec3 L=mix(body*(1.-fr)+mirror*fr+glit,vec3(.66,.70,.71)*heap*.3183*(E*max(dot(Nf,S)*.62+.30,0.)*smoothstep(-.35,.15,dot(normalize(up-east*hs),S))+Es*.16*back*back*top+sky*open),white);
  return L; }
)";
    static constexpr const char* kLit=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
void main(){
  vec2 way=wavePlace(vPos); float dist=length(vPos)*sY.w, s=waveFrom(way), h=vWave.z, thin=waveThin(vWave.x,h,vWave.y+sAt.z); if(h<.3) discard; if(sLens.z>.5?thin>=1.||thin<.004:thin<1.) discard; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz);
  vec3 north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  vec3 L=waveWater(vPos,way,s,h,dist,d,up,north,east,1.);
  vec3 hL,hT; airThrough(d,dist,hL,hT); hL=dull_(hL,vPos,.35*smoothstep(20.,400.,h)); L=L*hT+hL; if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=airSky(dot(up,S0()))*.02;
  o=vec4(rtsEncodeScene(L)*thin,thin); }
)";
    // What the wave does to the flat sea before it: that sea knows of nothing but the sky. Its mirror shows the dark slope, and the shadow takes the rays off water and bed.
    static constexpr const char* kStill=R"(
in vec3 vRay; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vRay); float R=sX.w, H=max(sZ.w,.02), b=dot(d,sZ.xyz)*(R+H), q0=b*b-H*(2.*R+H); if(b>=0.||q0<0.) discard; float dist=H*(2.*R+H)/(-b+sqrt(q0)); vec3 vPos=d*dist/sY.w;
  vec2 way=wavePlace(vPos); float s=waveFrom(way), Y=way.x+sAt.z; if(s>-100.||s<-22.*sForm.x||abs(way.x)>sAt.w||waveHigh(s,Y)>.45) discard;
  // The water of the scene has waves of its own: this lies a little before it, the lower the eye the more.
  { float l=length(place(vPos*mix(.70,.97,smoothstep(2.,60.,H)))); gl_FragDepth=clamp(1.-(sLens.z/max(l*max(dot(d,sColumns[3].xyz),1e-4),1e-6)-sLens.w),0.,.9999999); }
  vec3 up=normalize(vPos*sY.w+aEye.xyz), north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  float z=max(-dot(d,up),1e-4), share=waveMet(d+2.*up*z,s,0.,Y,up,east,.10);
  float nv=clamp(z+.05,0.,1.), fr=.02+.98*pow(1.-nv,5.), mu=dot(S0(),up); float open=cloudLit(vPos,1.); vec3 E=airSunAt(aSize.x,mu)*open*max(mu,0.), sky=skyAt_(mu,vPos);
  float dir=dot(E,vec3(.33)), dif=dot(sky,vec3(.33)), mirror=fr*dif*.38, bed=(1.-fr)*.028*(dir+dif), a=share*mirror/max(mirror+bed,1e-6), dark=(1.-waveClear(s,0.,Y,up,east))*(1.-fr*.55)*dir/max(dir+dif,1e-6);
  vec3 hL,hT; airThrough(d,dist,hL,hT); float fade=smoothstep(-22.,-15.,s/sForm.x*1.), k=(1.-(1.-a)*(1.-dark))*fade; vec3 L=waveWall(airSunAt(aSize.x,mu)*open,sky,up,east)*share*fr*fade; k*=dot(hT,vec3(.33)); 
  // Where the sea has drawn back the bed lies bare: near the eye that is the ground of the scene itself (Sea.h leaves it free), made wet here; farther off it is painted from the sheet.
  // What is left of the water ends in thin tongues, with a line of foam where it stood a moment ago. bare: how much of the sea in this pixel is covered; real: the ground shows through.
  vec4 bed0=texture(tBed,gl_FragCoord.xy*sLens.xy); float level=waveEbb(s)*(1.-smoothstep(.87,1.26,abs(Y)/sX.w)), raw=bed0.a-level; vec4 c=vec4(rtsEncodeScene(L*hT),k);
  float pixel=dist*sForm.w/max(z,.03), under=max((sZ.w-min(bed0.a,0.))/max(sZ.w,.5),1.); vec2 on=mix(way,wavePlace(vPos*min(under,4.)),smoothstep(1500.,700.,dist)), a0=vec2(on.x+sPlace.y,on.y+sPlace.x);
  if(bed0.a<1.&&level<-.01&&raw>-3.9){
    vec2 flow=vec2(0.,sPlace.z*.35); float big=drawn(vec2(32.,64.),a0)*smoothstep(18.,6.,pixel), mid=drawn(vec2(8.),a0+big*5.), small=drawn(vec2(2.),a0+mid*1.5), tiny=drawn(vec2(.5),a0), near=smoothstep(2.,.4,pixel), over=raw+.16*big+.11*mid*smoothstep(8.,2.,pixel)+.05*small*near+.018*tiny*smoothstep(.5,.1,pixel);
    float real=smoothstep(2300.,1500.,dist)*smoothstep(-.24,-.03,over), clear=waveClear(s,0.,Y,up,east), wide1=.35*smoothstep(1.,14.,pixel), wet=1.-smoothstep(-.02-wide1,wide1*.7,over);
    // Rills that still run down to it, thin and winding, and pools in the hollows between the ripples.
    vec2 bend=vec2(drawn(vec2(16.),a0+7.),drawn(vec2(16.),a0+61.))*9.; float rill=smoothstep(.075+.3*pixel/16.,.0,abs(drawn(vec2(16.,64.),a0+bend)))*smoothstep(-.25,.15,big)*smoothstep(6.,1.,pixel), pool=smoothstep(.20,.34,mid*.8+small*.4-over*.15)*near;
    float film=clamp(max(max(rill,pool),smoothstep(.16+wide1,.0,over+.03*small)),0.,1.); film=max(film,wet); float damp=.55+.45*smoothstep(-.3,.4,big+mid*.5);
    vec3 rp=ripple((a0-flow*2.)/vec2(1.,2.),vec2(512.,256.))*smoothstep(.5,.12,pixel)*.05+ripple((a0+flow)/vec2(4.,8.),vec2(128.,64.))*smoothstep(2.,.5,pixel)*.03; vec3 N=normalize(up-(north*rp.y+east*rp.z)*wet*(1.+8.*max(-over,0.)));
    vec3 Rr=reflect(d,N), light=E*clear+sky*(1.-.3*share); float cn=clamp(-dot(d,N),.02,1.), f1=.02+.98*pow(1.-cn,5.);
    vec3 mir=mix(mix(sky,vec3(dif),.4)*.3183*mix(1.35,.75,smoothstep(0.,.8,dot(Rr,up))),waveWall(airSunAt(aSize.x,mu)*open,sky,up,east),share); vec3 hs=normalize(S0()-d); float ch=max(dot(hs,N),0.), glint=mix(1.4*pow(ch,50.),20.*pow(ch,1200.),film)*(.02+.98*pow(1.-max(dot(S0(),hs),0.),5.));
    float thick=max(-over,0.); vec3 loss=exp(-thick*vec3(3.4,2.0,2.2)), alb=bed0.rgb*mix(1.,mix(.74,.52,max(film,.0)),damp)*mix(vec3(1.),loss,wet)+vec3(.030,.043,.042)*(1.-loss)*wet, base=alb*light*.3183*(1.-f1*mix(.22,1.,film));
    vec3 shine=mir*f1*mix(.22,1.,film)+E*clear*min(glint,1.2); base+=shine;
    // Foam that the falling water leaves: lines along its edge, rags in the pools.
    float Fm=foamy(a0*1.7-flow,pixel*1.7), edge=exp(-pow((over-.015)/(.03+wide1*.5),2.))*(1.-.35*smoothstep(1.,14.,pixel))+.55*exp(-pow((over-.10)/.022,2.))+.35*exp(-pow((over+.10)/.05,2.)), white=smoothstep(.10,.55,edge*(.34+.5*smoothstep(-.3,.3,big+mid))+Fm*.7-.12)*edge*mix(.35,.85,near);
    white=clamp(white+laced(a0-flow,2.,pixel)*.35*wet*smoothstep(-.3,-.05,over)*smoothstep(-.1,.25,big),0.,.9); vec3 foam=vec3(.66,.69,.69)*.3183*light*(.8+.5*Fm);
    base=mix(base,foam,white); vec4 full=vec4(rtsEncodeScene(base*hT+hL),1.);
    // Over the ground of the scene: its own light stays, the wet takes a share of it and the shadow of the wave the rest.
    float keep=(1.-(1.-clear)*dir/max(dir+dif,1e-6))*mix(1.,mix(.80,.60,film),damp)*(1.-f1*film)*(1.-white); vec4 glaze=vec4(rtsEncodeScene((shine*(1.-white)+foam*white)*hT/max(1.-keep,.02))*(1.-keep),1.-keep);
    float bare=smoothstep(-3.4,-.45,raw+.5*big)*mix(smoothstep(-.02,-.75,level),1.,real);      // where the sea only begins to draw back it is still the sea: no line between the two
     vec4 q=mix(full,glaze,real); c=mix(c,q,bare); }
  // The wave comes first as a thin sheet, its edge torn by every hollow of the bed, foam thick at the rim. Where there still is a sea, no edge: over kilometres that water becomes the water of the wave.
  { vec2 c0=vec2(way.x+sPlace.y,s+mod(sPlace.z*3.,512.)); float deep=smoothstep(-.35,-1.6,bed0.a<1.?raw:-9.), behind=washed(c0,s,Y,clamp(-(bed0.a<1.?bed0.a:0.)-.5,-.4,2.),pixel), slow=smoothstep(-6500.,-800.,behind+900.*(grain(vec3(Y/1700.,s/2600.,31.))-.5)), over1=mix(smoothstep(-1.-pixel*2.,2.+pixel*2.,behind)*max(froth(c0,Y,s,behind,pixel).x,smoothstep(0.,40.,behind)*.96),slow*slow,deep);
    if(over1>.003){ vec3 W=waveWater(vPos,way,s,max(waveHigh(s,Y),0.),dist,d,up,north,east,mix(1.,.45*smoothstep(.75,1.,slow),deep)); vec4 q=vec4(rtsEncodeScene(W*hT+hL),1.); c=mix(c,q,over1); } }
  if(c.a<.003) discard; o=c; }
)";
    static constexpr const char* kWhole=R"(
out vec3 vRay; void main(){ vec2 n=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vRay=sColumns[0].xyz*n.x+sColumns[1].xyz*n.y+sColumns[2].xyz; gl_Position=vec4(n,0.,1.); }
)";
    // Drops hang where the wave has thrown them while it goes on at a hundred metres a second: a banner behind the crest, long streaks in it. A walk along the ray through the strip of the crest.
    static constexpr const char* kSpray=R"(
in vec3 vRay; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vRay), up=sZ.xyz; float ds=dot(d,sX.xyz), dy=dot(d,sY.xyz), dz=dot(d,up), Y0=sAt.z, my=(130./2900.)*cos(Y0/2900.+1.)+(60./1070.)*cos(Y0/1070.+4.)+(420./13000.)*cos(Y0/13000.+2.)+waveTurn(Y0)*sAt.y, S1=ds-my*dy, H0=sZ.w, s0=sRidge.y;
  vec2 a=vec2(0.,16000.); { float v=abs(S1)<1e-4?1e-4:S1; vec2 t=(vec2(-420.,2400.)-s0)/v; a=vec2(max(a.x,min(t.x,t.y)),min(a.y,max(t.x,t.y))); v=abs(dz)<1e-4?1e-4:dz; t=(vec2(min(200.,.12*sForm.x),1750.)-H0)/v; a=vec2(max(a.x,min(t.x,t.y)),min(a.y,max(t.x,t.y))); }
  if(a.y<=a.x) discard;
  float gone=1e9, tau=0., t0=a.x, far0=0., jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+sPlace.z*7.7), slow=mod(sPlace.z*9.,512.);
  for(int i=0;i<WALK;i++){ float u=(float(i)+1.)/float(WALK), t1=a.x+(a.y-a.x)*u*mix(u,1.,smoothstep(3000.,200.,a.y-a.x)), t=mix(t0,t1,mix(.5,jit,.4)), dt=t1-t0; t0=t1; float y=Y0+dy*t, s=s0+ds*t-(waveAside(y)-waveAside(Y0))-waveBend(y)*sAt.y, H=H0+dz*t+t*t*(1.-dz*dz)*.5/sX.w, h=H-waveHigh(s,y); if(h<-30.){ gone=t; break; } float h0=h; h=max(h,0.); if(s>3600.||s<-260.||h>420.) continue;
    float foot=t*sForm.w; vec2 c=vec2(y-Y0+sPlace.y,s-slow); float gust=1.5*(grain(vec3(y/460.,(s-sPlace.z*9.)/1500.,3.))-.5)+.8*(grain(vec3(y/140.,(s-sPlace.z*9.)/600.,8.))-.5), behind=max(s,0.), rise=20.+.055*behind+48.*smoothstep(0.,.7,gust);
    float env=smoothstep(-120.,20.,s)*smoothstep(2400.,1500.,s)*exp(-behind/(420.+700.*smoothstep(-.1,.6,gust)))*exp(-h/rise); if(env<.004) continue;
    float n=grain(vec3((y-Y0+sPlace.y)/52.,(s-slow)/150.,H/44.)); n=mix(n,n*.55+.45*grain(vec3((y-Y0+sPlace.y)/13.,(s-slow)/38.,H/12.)),smoothstep(22.,5.,foot));
#if WALK>8
    n=mix(n,n*.66+.34*grain(vec3((y-Y0+sPlace.y)/3.4,(s-slow)/9.,H/3.)),smoothstep(5.,1.2,foot));
#endif
    float k=dt*env*.030*smoothstep(20.,90.,waveTall(y))*smoothstep(-14.,2.,h0)*smoothstep(-.25,.35,gust)*smoothstep(.36,.78,n); far0+=k*t; tau+=k; }
  // The rim itself is torn into lumps and drops, thrown up some tens of metres: one look where the ray goes over the crest.
  if(waveTall(Y0)>20.){ float t=-s0/(abs(S1)<1e-4?1e-4:S1); float off=1e9; for(int i=0;i<4;i++){ float y=Y0+dy*t, e=ds-dy*((130./2900.)*cos(y/2900.+1.)+(60./1070.)*cos(y/1070.+4.)+(420./13000.)*cos(y/13000.+2.)+(1500./47000.)*cos(y/47000.)+26./330.*cos(y/330.+1.4*sin(y/900.))+waveTurn(y)*sAt.y); off=s0+ds*t-(waveAside(y)-waveAside(Y0))-waveBend(y)*sAt.y; t-=clamp(off/(abs(e)<.02?(e<0.?-.02:.02):e),-3000.,3000.); } if(t>0.&&t<16000.&&abs(S1)>.02&&abs(off)<25.&&t<gone+60.){ float y=Y0+dy*t, H=H0+dz*t+t*t*(1.-dz*dz)*.5/sX.w, h=H-waveTall(y)+1.5, foot=t*sForm.w; if(h>-40.&&h<90.){
    float c=y-Y0+sPlace.y, rise=H-sPlace.z*7., tall=8.+52.*smoothstep(.42,.80,grain(vec3(y/46.,sPlace.z*.11,1.)))+16.*smoothstep(.45,.8,grain(vec3(y/13.,sPlace.z*.23,5.)));
    float n=.52*grain(vec3(c/15.,rise/19.,sPlace.z*.3))+.30*mix(.5,grain(vec3(c/5.,rise/6.5,9.)),smoothstep(6.,2.,foot))+.18*mix(.5,grain(vec3(c/1.7,rise/2.1,3.)),smoothstep(1.6,.5,foot)); float k=smoothstep(0.,.16+foot*.02,n-.30-.42*max(h,0.)/tall)*smoothstep(-26.,-8.,h)*smoothstep(.02,.12,abs(S1))*smoothstep(25.,5.,abs(off))*smoothstep(120.,420.,t)*smoothstep(20.,90.,waveTall(y)); k=-log(1.-.93*k); far0+=k*t; tau+=k; } } }
  float al=1.-exp(-tau); if(al<.004) discard; float dist=max(far0/max(tau,1e-6),1.); vec3 p=d*dist;
  // What a slope hides is not seen: rags of it hung in the sky and lay on the wave.
  { float l=length(place(p*.93/sY.w)); gl_FragDepth=clamp(1.-(sLens.z/max(l*max(dot(d,sColumns[3].xyz),1e-4),1e-6)-sLens.w),0.,.9999999); }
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
    float y=p.y+sAt.z, s=sRidge.y+p.x-(waveAside(y)-waveAside(sAt.z))-waveBend(y)*sAt.y; vec2 c0=vec2(p.y+sPlace.y,s+mod(sPlace.z*3.,512.)); float px=t1*sForm.w, roof=smoothstep(-.05,.45,foamy(c0,px)+.5*bubbled(c0,px)+.9*exp(-abs(s)/160.)-.22)*.85; seen=mix(mix(seen,back,F),(E*.35+sky*.5)*.3183*.55,roof); L+=T*seen; }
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
  float u=s/w, aa=max(wide/w*.7,60.), crest=smoothstep(-350.-aa,-100.,u)*smoothstep(900.+aa,250.,u), slope=smoothstep(-2300.-aa,-1500.,u)*smoothstep(-100.+aa*.5,-500.,u), foam=smoothstep(0.,500.,u)*exp(-max(u,0.)/2600.), bare=smoothstep(-9500.-aa,-6500.,u)*smoothstep(-1500.,-2600.,u);
  // No crest breaks all along: stretches of thick foam, stretches where only the slope is seen; wider ones where a pixel is wide.
  float cut=max(1.,wide/900.); vec3 along=vec3(Y/(52000.*cut),wave0*1.7,sPlace.z*.004); float part=.55*grain(along)+.30*grain(along*vec3(3.1,1.,1.)+7.)+.15*grain(along*vec3(9.7,1.,1.)+3.); part=mix(.12,1.25,smoothstep(.32,.64,part))*smoothstep(0.,.5,T);
  vec3 up=n, east=normalize(cross(pole,n)); float m=dot(up,S0()), open=cloudLit(d*(t/sY.w),1.); vec3 Es=airSunAt(R,m)*open, sky=airSky(m), hL, hT; airThrough(d,t,hL,hT);
  float face=max(dot(normalize(up-east*.75),S0()),0.); vec3 white=vec3(.74,.78,.80)*.3183*(Es*max(m,0.)+sky), wall=vec3(.055,.085,.095)*.3183*(Es*face*1.6+sky), silt=vec3(.215,.180,.128)*.3183*(Es*max(m,0.)+sky);
  float show=sColumns[5].w*mix(.15,1.,smoothstep(4.,17.,gap/wide)), rough=max(wide*3.,5000.), blot=mix(.52,1.,smoothstep(14000.,5000.,wide))*(.6*grain(vec3(Y/(rough*1.5),s/rough+wave0*9.,2.))+.4*grain(vec3(Y/(rough*.45),s/(rough*.4)+wave0*5.,4.)))+.52*(1.-mix(.52,1.,smoothstep(14000.,5000.,wide))),
    // white: a pixel from afar holds more than the crest, and brighter than a cloud it would shine through one.
    // seen: from tens of thousands of kilometres every other wave is left out, else the planet looks scratched all over; they come back on the way down.
    // Hollows keep their water, so the bed shows in patches with a ragged edge; the foam trails behind in rags, longer where the crest has broken.
    reach=max(26000.*min(w,1.6),3.2*wide)/w, seen=mix(1.,smoothstep(.56,.44,dice(id,6u)),smoothstep(5000.,14000.,wide)), power=smoothstep(.40,.88,high)*seen, rag=smoothstep(-reach,-min(2000.,reach*.3),u)*smoothstep(.36,.60,blot+.16*smoothstep(-reach*.6,-reach*.15,u)), tail=smoothstep(-100.,900.,u)*exp(-max(s,0.)/(7000.*min(w,2.2)))*smoothstep(.45,.72,blot*.7+.3*part), aB=max(bare*(.62+.38*smoothstep(.30,.50,blot)),rag*smoothstep(-1500.,-2600.,u)*.9)*mix(.94,.45,smoothstep(2.5,7.,w))*smoothstep(.05,.4,T), aS=slope*.85, aW=clamp(crest*.95*(.30+.62*part)+foam*(.12+.55*part)+tail*.45,0.,.95);
  silt*=mix(.55,1.1,smoothstep(.34,.62,blot)); white*=mix(1.,.62,smoothstep(500.,4000.,wide)); aB*=power; aS*=mix(.22,1.,power); aW*=mix(.10*smoothstep(9000.,2500.,wide),1.,power)*mix(1.,.74,smoothstep(8000.,20000.,wide)); vec3 L=silt*aB; float al=aB; L=mix(L,wall,aS); al=mix(al,1.,aS); L=L*(1.-aW)+white*aW; al=al*(1.-aW)+aW; show*=mix(seen,1.,.12); al*=show; L*=show; if(al<.004) discard;
  o=vec4(rtsEncodeScene((L/al)*hT+hL)*al,al); }
)";
};

} // namespace genesis::world
