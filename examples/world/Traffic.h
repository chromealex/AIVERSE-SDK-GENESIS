#pragma once
// Airliners in the sky and trains on the rails of the Earth. Where the airliners are is measured (Flights.h: a snapshot of adsb.lol, carried on along
// the course), the rails are measured too, the trains on them are worked out (Trains.h): the page has to say so. Models: tools/traffic/models.py.
// docs/world-viewer.md, "Поезда и самолёты".
//
// Near by everything has its true size. The higher the camera, the more an airliner is enlarged, up to a sign of a few pixels that points along its course;
// from 160 to 490 km up the signs fade away.
#include "Air.h"
#include "Bc7.h"
#include "Flights.h"
#include "Ground.h"
#include "Layer.h"
#include "Trains.h"
#include "../planet/Town.h"
#include "engine/render/Model.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace genesis::world {

struct TrafficQuality {
    int sheets=5;           // models whose own pictures are kept on the GPU, 28 MB each
    bool half=false;        // pictures of half the size
    int trains=260;
    static TrafficQuality phone() { return {3,true,120}; }
};

class Traffic final : public Layer {
public:
    /// Is the file there: 1 yes, 0 on its way, -1 never. Called often, must not wait. `name` is relative to examples/world/traffic.
    using Wanted=std::function<int(const std::string& name)>;
    using Read=std::function<bool(const std::string& name, std::string& bytes)>;
    /// Height of the ground over the radius, m; NaN while nobody knows.
    using Height=std::function<double(int body, Vec direction)>;
    static constexpr const char* kCredit="Самолёты: adsb.lol (ODbL). Пути: © OpenStreetMap contributors";

    Traffic(int body, Wanted w, Read r, Height h, std::function<const Air*(int)> air, TrafficQuality q={}) : body_(body), wanted_(std::move(w)), read_(std::move(r)), height_(std::move(h)), air_(std::move(air)), quality_(q) {
        trains.limits.most=q.trains; trains.height=[this](Vec up) { const double v=height_(body_,up); return std::isfinite(v) ? v : 0.; };
        trains.size=[this](Stock s) { const auto& m=models_[std::size_t(s)]; return m.length>1 ? std::pair{double(m.length),double(m.beam[0])} : std::pair{20.,14.}; };
    }
    const char* name() const override { return "traffic"; }
    /// Which of the bodies is the Earth.
    void body(int b) { body_=b; }
    bool planes=true, railways=true;            // boxes of the page
    Flights flights; Trains trains;
    /// Unix seconds. The airliners are those of this moment, whatever hour of the day the page shows.
    std::function<double()> clock=[] { return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count(); };

    /// aircraft.bin, again and again. False: broken, the old one stays.
    bool snapshot(const std::uint8_t* b, std::size_t n) { if (!flights.read(b,n,clock(),radius_)) return false; state_.assign(flights.all.size(),State{}); rest_.clear(); picks_.clear(); return true; }
    bool file(gfx::Device&, const std::uint8_t* b, std::size_t n) override { return snapshot(b,n); }
    /// What Cities::onTracks tells: zoom 14 near the eye with true heights, zoom 8 on the sphere, none: the cell is gone.
    template<class Line> void rails(int z, int x, int y, const std::vector<Line>& lines) {
        std::vector<Rail> r; r.reserve(lines.size());
        for (const auto& l:lines) r.push_back({l.line,l.way==town::Tram,l.metro,l.siding,l.tunnel,z<14});
        trains.tile(std::uint64_t(z)<<48|std::uint64_t(x)<<24|std::uint64_t(y),r);
    }

    /// True when something has moved by a third of a pixel since the last frame: the viewer draws again even if the camera stands.
    bool lively() const { return making_ || (drawn_ && clock()>=next_); }
    /// What is under a point of the picture, shares of the page: an airliner or a train, the nearest within `most`, a share of the height. Everything that is seen
    /// counts, also the lamps or the trail of an airliner that is too small itself; an airliner goes before a train.
    struct Hit { const Flight* flight=nullptr; const Train* train=nullptr; };
    Hit hit(double x, double y, double most) const {
        const Pick* best=nullptr; double d=most*height2_;
        for (const auto& p:picks_) if (const double q=std::hypot((p.x-x)*width_,(p.y-y)*height2_)-p.size*.5+(p.flight<0 ? most*height2_*.4 : 0); q<d) { d=q; best=&p; }
        if (!best) return {};
        if (best->flight<0) return {nullptr,train(best->train)};
        return {std::size_t(best->flight)<flights.all.size() ? &flights.all[std::size_t(best->flight)] : nullptr,nullptr};
    }
    /// Whom one hears: call(1 an aircraft, 2 a train; its number; where from the eye, m; metres long; m/s) for all within `near` metres.
    template <class F> void heard(Vec eye, double near, F&& call) const { const double now=clock ? clock() : 0;
        for (std::size_t n=0;n<state_.size() && n<flights.all.size();++n) { const auto& s=state_[n]; if (s.is.sure<=0 || s.stamp<0) continue; const Vec d=s.at+s.speed*std::clamp(now-s.stamp,0.,60.)-eye; if (planet::length(d)<near) call(1,double(n),d,double(models_[std::size_t(flights.all[n].model)].length),s.is.speed); }
        for (const auto& t:trains.all) { const Vec d=t.at(t.head-t.length*.5)-eye; if (planet::length(d)<std::min(near,3e3)+t.length*.5) call(2,double(t.seed),d,t.length,t.speed); } }
    const Train* train(std::uint32_t seed) const { for (const auto& t:trains.all) if (t.seed==seed) return &t; return nullptr; }
    /// For its card. age: seconds since a receiver last heard it, everything after that is an estimate.
    std::string card(const Flight& f) const {
        const double now=clock(); const auto p=Flights::place(f,now,radius_); char b[400];
        const auto word=[](const std::string& s) { std::string o; for (char c:s) if ((c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') || c=='-') o+=c; return o; };
        std::snprintf(b,sizeof b,"{\"icao\":\"%06x\",\"call\":\"%s\",\"type\":\"%s\",\"lat\":%.4f,\"lon\":%.4f,\"altitude\":%.0f,\"speed\":%.0f,\"course\":%.0f,\"climb\":%.1f,\"ground\":%s,\"age\":%.0f,\"taken\":%.0f}",unsigned(f.icao),word(f.call).c_str(),word(f.type).c_str(),
            std::asin(std::clamp(p.up.y,-1.,1.))*180/planet::kPi,std::atan2(-p.up.z,p.up.x)*180/planet::kPi,p.altitude,p.speed,f.fixes[0].course,p.climb,p.ground ? "true" : "false",f.age(now),flights.taken);
        return where(b,[&](const Pick& q) { return q.flight>=0 && &flights.all[std::size_t(q.flight)]==&f; });
    }
    /// The same of a train. kind: fast, local, long (distance), freight, metro, tram.
    std::string card(const Train& t) const {
        const Vec up=planet::normalize(t.here); const bool goods=!t.cars.empty() && t.cars.back().stock>=Stock::Van; char b[300];
        std::snprintf(b,sizeof b,"{\"train\":\"%08x\",\"kind\":\"%s\",\"cars\":%d,\"length\":%.0f,\"speed\":%.1f,\"lat\":%.5f,\"lon\":%.5f,\"tunnel\":%s}",unsigned(t.seed),goods ? "freight" : t.kind==0 ? "fast" : t.kind==1 ? "local" : t.kind==3 ? "metro" : t.kind==4 ? "tram" : "long",int(t.cars.size()),t.length,t.speed,
            std::asin(std::clamp(up.y,-1.,1.))*180/planet::kPi,std::atan2(-up.z,up.x)*180/planet::kPi,t.buried(t.head-t.length*.5) ? "true" : "false");
        return where(b,[&](const Pick& q) { return q.flight<0 && q.train==t.seed; });
    }
    const Flight* find(std::uint32_t icao) const {
        if (std::size_t(held_)<flights.all.size() && flights.all[std::size_t(held_)].icao==icao) return &flights.all[std::size_t(held_)];
        for (std::size_t i=0;i<flights.all.size();++i) if (flights.all[i].icao==icao) { held_=int(i); return &flights.all[i]; }
        return nullptr;
    }
    /// Where an airliner is now, metres in the body's axes, for a camera that flies beside it: z along the flight, y up, x to the left. One that is no longer heard
    /// of stays where it was seen last; false: never seen.
    struct Stand { Vec at, x, y, z; double size=40; };
    bool stand(std::uint32_t icao, double radius, Stand& s) const {
        const auto* f=find(icao); if (!f) { if (gone_.first!=icao) return false; s=gone_.second; return true; }
        const auto p=Flights::place(*f,clock(),radius); if (p.sure<=0 && gone_.first==icao) { s=gone_.second; return true; }
        double h=p.altitude; const auto& m=models_[std::size_t(f->model)]; if (p.ground) { const double g=height_(body_,p.up); h=(std::isfinite(g) ? g : 0)+m.mid; }
        s.at=p.up*(radius+h); s.y=p.up; s.x=planet::normalize(planet::cross(p.up,p.ahead)); s.z=planet::cross(s.x,s.y); s.size=m.length>1 ? m.length : 40; gone_={icao,s}; return true;
    }
    /// The same of a train, its middle car. It is worked out up to the last picture: the way since then is added, or it would tremble before the camera.
    bool ride(std::uint32_t seed, Stand& s) {
        const auto* t=train(seed); if (!t || t->cars.empty()) { if (rode_.first!=seed) return false; s=rode_.second; return true; }
        const double on=t->speed*std::clamp(clock()-last_,0.,1.); const auto& c=t->cars[t->cars.size()/2]; const auto& m=models_[std::size_t(c.stock)];
        Trains::place(*t,c,m.beam[0]>0 ? m.beam[0] : 14,s.at,s.x,s.y,s.z,on); trains.keep(seed); s.at=s.at+s.y*double(m.mid>0 ? m.mid : 2); s.size=std::min(t->length,60.); rode_={seed,s}; return true;
    }
    struct Drawn { int models=0, signs=0, lights=0, trails=0; };
    const Drawn& drawn() const { return count_; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string air=std::string(AIVERSE_GLSL_FRAME)+kBlock+airGlsl(4);
        const auto shader=[&](gfx::ShaderHandle& s, const std::string& v, const std::string& f, const char* label) { gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=3; d.textureSlots=7; d.label=label; s=dev.createShader(d); if (!s.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return s.valid(); };
        if (!shader(shader_,air+kPlaceGlsl+kModel+kVertex,air+kShadowGlsl+kFragment,"traffic") || !shader(cast_,std::string(kBlock)+kModel+"void main() { vec3 n; vec3 p=body(n); gl_Position=t_clip*vec4(p,1.0); }\n","void main() {}\n","traffic, shadow")
            || !shader(signs_,air+kPlaceGlsl+kSignVertex,air+kSignFragment,"traffic, signs") || !shader(trails_,air+kPlaceGlsl+kTrailVertex,air+kTrailFragment,"traffic, trails")) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="traffic";
        p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::Float2,16}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,24}; p.attrCount=3; pipe_=dev.createPipeline(p);
        p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; castPipe_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.stride=8; q.indexType=gfx::IndexType::UInt16; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.attrs[0]={0,gfx::VertexFormat::Float2,0}; q.attrCount=1;
        q.shader=signs_; q.label="traffic, signs"; signPipe_=dev.createPipeline(q); q.shader=trails_; q.label="traffic, trails"; trailPipe_=dev.createPipeline(q);
        std::vector<float> v; std::vector<std::uint16_t> x;            // one square, then a ribbon of kSteps
        for (int i=0;i<=kSteps;++i) for (float s:{-1.f,1.f}) { v.push_back(s); v.push_back(float(i)/kSteps); }
        for (int i=0;i<kSteps;++i) for (int k:{0,1,2,2,1,3}) x.push_back(std::uint16_t(2*i+k));
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="traffic, ribbon"; ribbon_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=x.size()*2; b.data=x.data(); ribbonIndex_=dev.createBuffer(b);
        if (!pipe_.valid() || !castPipe_.valid() || !signPipe_.valid() || !trailPipe_.valid() || !ribbon_.valid() || !ribbonIndex_.valid()) { error_="traffic: "+std::string(dev.lastError()); return false; }
        return true;
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        for (auto& l:lists_) l.clear();
        marks_.clear(); lamps_.clear(); tails_.clear(); picks_.clear(); count_={}; drawn_=making_=false; next_=1e300; radius_=f.radius; width_=f.width; height2_=f.height;
        const double now=clock(), dt=std::clamp(now-last_,0.,1.); const bool pause=now-last_>20; last_=now;
        if (f.pixels<40 || f.altitude>kLow || f.altitude<-20) { leave(dev); if (farColor_.valid() && now-low_>30) rest(dev,body_); return; }
        low_=now; if (!load(dev)) return;      // nothing is drawn from higher, and the pictures take 43 MB
        frame_=&f; lens_=Lens::of(f); pixel_=2*lens_.wide[1]/f.height; ++turn_;
        nearest_=1e300;
        // Of ten thousand planes most are behind the planet, and stay there for the next second unless the eye jumps.
        if (rest_.size()!=flights.all.size() || planet::length(f.eye-restEye_)>2000+f.altitude*.02 || pause) { rest_.assign(flights.all.size(),0); restEye_=f.eye; }
        if (planes) for (std::size_t i=0;i<flights.all.size();++i) if (now>=rest_[i]) plane(i,now);
        if (railways && f.altitude<kTrainTop) run(dt,pause); else ran_=false; lastEye_=f.eye;
        // Largest first: their own pictures are worth most.
        dress(dev);
        std::vector<Instance> all;
        for (std::size_t i=0;i<lists_.size();++i) { first_[i]=int(all.size()); all.insert(all.end(),lists_[i].begin(),lists_[i].end()); }
        count_={int(all.size()),int(marks_.size()),int(lamps_.size()),int(tails_.size())}; lampFirst_=int(marks_.size()); marks_.insert(marks_.end(),lamps_.begin(),lamps_.end());
        upload(dev,bodies_,all); upload(dev,quads_,marks_); upload(dev,ribbons_,tails_);
        drawn_=!all.empty() || !marks_.empty() || !tails_.empty();
        block_.sun[0]=f.sun.x; block_.sun[1]=f.sun.y; block_.sun[2]=f.sun.z; block_.sun[3]=float(f.unit); block_.view[0]=float(pixel_); block_.view[2]=float(std::fmod(now,4096.)); frame_=nullptr;
    }
    void submit(aiverse::render::Renderer3D& r, const Frame&) override { renderer_=&r; }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !count_.models || !f.column.moves()) return;
        Block u=block_; std::memcpy(u.clip,f.sunClip.m,sizeof u.clip); dev.setPipeline(castPipe_); draw(dev,u,true);
    }
    void casts(const Frame& f, Casts& out) override { movers(f,out.moving); }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override {
        if (f.body==body_ && count_.models) for (std::size_t i=0;i<lists_.size();++i) for (const auto& q:lists_[i]) {
            const float3 at{q.at[0],q.at[1],q.at[2]}; const double r=models_[i/kLevels].length*.75; if (length(at)*f.unit<SunShade::kReach) out.push_back({f.eye+f.toBodyAxis(at)*f.unit,r});
        }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(f.body) : nullptr; if (!count_.models || !a || !a->sheets || !renderer_) return;
        dev.setPipeline(pipe_); bindSun(*renderer_); a->bind(dev,4); draw(dev,block_,false);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(f.body) : nullptr; if (!a || !a->sheets || !renderer_) return;
        const auto pass=[&](gfx::PipelineHandle p, const Table& t, int first, int n, int index) {
            if (n<=0) return;
            Block u=block_; u.view[1]=float(first); dev.setPipeline(p); bindSun(*renderer_); a->bind(dev,4); dev.setTexture(1,t.sheet); dev.setVertexBuffer(ribbon_,0); dev.setIndexBuffer(ribbonIndex_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(std::uint32_t(index),0,0,std::uint32_t(n));
        };
        pass(trailPipe_,ribbons_,0,count_.trails,kSteps*6); pass(signPipe_,quads_,0,count_.signs+count_.lights,6);
    }
    bool roams(int body) const override { return body==body_; }
    double nearest(int body, Vec eye, double) override {
        if (body!=body_) return 1e300;
        // The camera may fly with an airliner, a hundred metres a frame on a slow machine, and be no nearer to it.
        return planet::length(eye-lastEye_)<2000 ? std::max({nearest_-planet::length(eye-lastEye_),nearest_*.2,.5}) : 1e300;
    }
    int host() const override { return body_; }
    double ready() const override { return wants_ ? double(has_)/wants_ : 1; }
    void rest(gfx::Device& dev, int body) override {
        if (body!=body_) return;
        for (auto& l:lists_) l.clear();
        leave(dev); for (auto& m:models_) for (auto* t:{&m.color,&m.finish}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        for (auto* t:{&farColor_,&farFinish_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        drawn_=false;
    }
    void shutdown(gfx::Device& dev) override {
        leave(dev); for (auto& m:models_) for (auto* t:{&m.color,&m.finish}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        for (auto* t:{&farColor_,&farFinish_,&bodies_.sheet,&quads_.sheet,&ribbons_.sheet}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        for (auto* b:{&points_,&index_,&ribbon_,&ribbonIndex_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&pipe_,&castPipe_,&signPipe_,&trailPipe_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&shader_,&cast_,&signs_,&trails_}) if (s->valid()) { dev.destroyShader(*s); *s={}; }
        loaded_=false;
    }

private:
    static constexpr int kModels=24, kLevels=4, kRow=256, kSteps=16;
    double low_=0;                                 // when the eye was last where planes are seen
    static constexpr double kLow=5e5;              // the eye higher than this: nothing at all
    static constexpr double kTrainTop=90000;        // the eye higher than this: no trains
    struct Point { float at[4], uv[2]; std::uint8_t normal[4]; };       // metres; material + openness
    struct Model {
        std::string name; float width=0, height=0, length=0, mid=0, hub[3]{}, tip[3]{}, tail[2]{}, top=0, belly=0, beam[4]{};
        struct { std::uint32_t point=0, index=0, count=0; } level[kLevels];
        gfx::TextureHandle color, finish; bool failed=false; double pixels=0, seen=-1e9;
    };
    struct Instance { float at[4], x[4], y[4], look[4]; };      // scene: place, scale; axis x, wheels out; axis y, phase; operator's colour, night
    struct Block { float sun[4], view[4], sheet[4], hub[4], clip[16]; };   // sun, unit; pixel, first, time; place on the sheet; hub, whether a screw turns
    struct Table { gfx::TextureHandle sheet; int rows=0; };
    struct State { double stamp=-1e9, ground=0, asked=-1e9; Vec at, speed; Flying is; };
    struct Pick { int flight; double x, y, size; std::uint32_t train=0; };       // flight below zero: a car of a train

    int body_; Wanted wanted_; Read read_; Height height_; std::function<const Air*(int)> air_; TrafficQuality quality_;
    std::array<Model,kModels> models_; std::array<std::vector<Instance>,std::size_t(kModels*kLevels)> lists_; std::array<int,std::size_t(kModels*kLevels)> first_{};
    std::vector<Instance> marks_, lamps_, tails_; std::vector<State> state_; std::vector<double> rest_; Vec restEye_; std::vector<Pick> picks_;
    gfx::ShaderHandle shader_, cast_, signs_, trails_; gfx::PipelineHandle pipe_, castPipe_, signPipe_, trailPipe_;
    gfx::BufferHandle points_, index_, ribbon_, ribbonIndex_; gfx::TextureHandle farColor_, farFinish_; Table bodies_, quads_, ribbons_;
    aiverse::render::Renderer3D* renderer_=nullptr; const Frame* frame_=nullptr; Lens lens_; Block block_{}; Drawn count_; std::string error_;
    mutable int held_=0; mutable std::pair<std::uint32_t,Stand> gone_{}, rode_{};
    double radius_=6371000, pixel_=1e-3, last_=0, next_=0, nearest_=1e300; Vec lastEye_; int width_=1, height2_=1, lampFirst_=0, wants_=0, has_=0; std::uint32_t turn_=0;
    bool drawn_=false, ran_=false, loaded_=false, broken_=false, making_=false; int dressing_=-1;

    static double smooth(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }
    static std::uint32_t mix(std::uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }

    // ---- files
    bool load(gfx::Device& dev) {
        if (loaded_ && farColor_.valid()) return true;
        if (broken_) return false;
        bool all=true; for (const char* n:{"models.bin","far_c.jpg","far_f.jpg"}) { const int k=wanted_(n); all&=k==1; if (k<0) { error_=std::string("traffic: no ")+n; broken_=true; } }
        if (!all) return false;
        if (!loaded_) { std::string b; if (!read_("models.bin",b) || !models(dev,b)) { error_="traffic: models.bin is broken"; broken_=true; return false; } loaded_=true; making_=true; return false; }
        const int k=pair(dev,"far",0,0,farColor_,farFinish_); if (k<0) { error_="traffic: no far pictures"; broken_=true; }
        return k>0;
    }
    bool models(gfx::Device& dev, const std::string& b) {
        std::size_t at=12; const auto u32=[&](std::size_t p) { std::uint32_t v=0; if (p+4<=b.size()) std::memcpy(&v,b.data()+p,4); return v; };
        if (b.size()<12 || b.compare(0,4,"GTRM") || u32(4)!=1 || u32(8)!=kModels) return false;
        std::vector<Point> points; std::vector<std::uint32_t> index;
        for (auto& m:models_) {
            if (at+88>b.size()) return false;
            m.name=std::string(b.data()+at,strnlen(b.data()+at,16)); float v[18]; std::memcpy(v,b.data()+at+16,72); at+=88;
            m.width=v[0]; m.height=v[1]; m.length=v[2]; m.mid=v[3]; std::copy(v+4,v+7,m.hub); std::copy(v+7,v+10,m.tip); std::copy(v+10,v+12,m.tail); m.top=v[12]; m.belly=v[13]; std::copy(v+14,v+18,m.beam);
            const float size=std::max({m.width,m.height,m.length})/32767;
            for (auto& l:m.level) {
                const std::size_t nv=u32(at), nf=u32(at+4), wide=nv>65535 ? 4 : 2; at+=8; if (nv>400000 || nf>800000 || at+nv*16+nf*3*wide>b.size()) return false;
                l.point=std::uint32_t(points.size()); l.index=std::uint32_t(index.size()); l.count=std::uint32_t(nf*3);
                for (std::size_t i=0;i<nv;++i) {
                    const char* q=b.data()+at+i*16; std::int16_t p[3]; std::uint16_t t[2]; std::memcpy(p,q,6); std::memcpy(t,q+12,4); Point o;
                    for (int k=0;k<3;++k) o.at[k]=p[k]*size;
                    o.at[3]=float(std::uint8_t(q[7]))+float(std::uint8_t(q[6]))/256; for (int k=0;k<4;++k) o.normal[k]=std::uint8_t(q[8+k])^0x80; o.uv[0]=t[0]/65535.f; o.uv[1]=t[1]/65535.f; points.push_back(o);
                }
                at+=nv*16; for (std::size_t i=0;i<nf*3;++i) { std::uint32_t k=0; std::memcpy(&k,b.data()+at+i*wide,wide); if (k>=nv) return false; index.push_back(k); }
                at+=nf*3*wide; at=(at+3)&~std::size_t(3);
            }
        }
        gfx::BufferDesc d; d.size=points.size()*sizeof(Point); d.data=points.data(); d.label="traffic"; points_=dev.createBuffer(d); d.type=gfx::BufferType::Index; d.size=index.size()*4; d.data=index.data(); index_=dev.createBuffer(d);
        return points_.valid() && index_.valid();
    }
    struct Freed { void operator()(std::uint8_t* p) const { std::free(p); } };
public:
    /// A picture the page has opened beside itself, as large as it is wanted; here that took a third of a second of a flight. Without it the file is opened here.
    struct Opened { std::unique_ptr<std::uint8_t[],Freed> pixels; int w=0, h=0, packed=0; };      // packed: not pixels but so many bytes of all levels as the card wants them (Bc7::ready)
    std::function<Opened(const std::string&)> take;
private:
    /// A picture on its way to the card. Opening and packing one takes 80 ms and more, so it goes on for a few in every frame.
    struct Work { std::string name; Opened raw; std::vector<std::uint8_t> rgba; int w=0, h=0, halves=0, next=0; std::unique_ptr<Bc7> pack; gfx::TextureHandle first; };
    Work work_;
    /// 1: `to` is there, 0: not yet, -1: never.
    int picture(gfx::Device& dev, const std::string& name, int halves, gfx::TextureHandle& to) {
        making_=true; auto& k=work_; const auto t0=std::chrono::steady_clock::now(); constexpr int S=256;
        if (k.name!=name) {
            if (take) if (Opened o=take(name); o.pixels) {
                if (o.w<2 || o.h<2) return -1;
                if (o.packed) { Bc7::ready(o.w,o.h,o.pixels.get(),std::size_t(o.packed)); to=Bc7::taken(dev,o.w,o.h,"traffic"); Bc7::ready(0,0,nullptr,0); return to.valid() ? 1 : -1; }
                k.name=name; k.w=o.w; k.h=o.h; k.raw=std::move(o); drain(k.rgba); k.halves=0; k.next=0; k.pack.reset(); return 0;
            }
            std::string b; if (!read_(name,b)) return -1;
            aiverse::render::Image im; if (!aiverse::render::decodeImage(b,im) || im.width<2) return -1;
            k.name=name; k.raw={}; k.rgba=std::move(im.rgba); k.w=im.width; k.h=im.height; k.halves=halves; k.next=0; k.pack.reset(); return 0;
        }
        int& w=k.w; int& h=k.h; const auto* pixels=k.raw.pixels ? k.raw.pixels.get() : k.rgba.data();
        if (k.halves>0 && w>255) { auto& p=k.rgba; for (int y=0;y<h/2;++y) for (int x=0;x<w/2;++x) for (int c=0;c<4;++c) { const auto q=[&](int i, int j) { return int(p[std::size_t(((2*y+j)*w+2*x+i)*4+c)]); }; p[std::size_t((y*(w/2)+x)*4+c)]=std::uint8_t((q(0,0)+q(1,0)+q(0,1)+q(1,1)+2)/4); } w/=2; h/=2; --k.halves; return 0; }
        if (w>=2048 && Bc7::fits(dev)) {
            if (!k.pack) k.pack=std::make_unique<Bc7>(w,h);
            std::vector<std::uint8_t> square; const int across=(w+S-1)/S, all=across*((h+S-1)/S);
            while (k.next<all) {
                const int x=k.next%across*S, y=k.next/across*S, a=std::min(S,w-x), b=std::min(S,h-y); square.resize(std::size_t(a)*std::size_t(b)*4);
                for (int i=0;i<b;++i) std::memcpy(square.data()+std::size_t(i)*std::size_t(a)*4,pixels+(std::size_t(y+i)*std::size_t(w)+std::size_t(x))*4,std::size_t(a)*4);
                k.pack->add(x,y,a,b,square.data()); ++k.next;
                if (std::chrono::steady_clock::now()-t0>std::chrono::milliseconds(4)) return 0;
            }
            to=k.pack->texture(dev,"traffic");
        }
        if (!to.valid()) { gfx::TextureDesc t; t.width=w; t.height=h; t.mipmaps=true; t.data=pixels; t.label="traffic"; to=dev.createTexture(t); }
        k.name.clear(); k.raw={}; drain(k.rgba); k.pack.reset(); return to.valid() ? 1 : -1;
    }
    void leave(gfx::Device& dev) { if (work_.first.valid()) dev.destroyTexture(work_.first); work_={}; dressing_=-1; making_=false; }
    /// The colour and the finish of a thing, both or none.
    int pair(gfx::Device& dev, const std::string& name, int halfColor, int halfFinish, gfx::TextureHandle& color, gfx::TextureHandle& finish) {
        if (!work_.first.valid()) { gfx::TextureHandle t; const int k=picture(dev,name+"_c.jpg",halfColor,t); if (k<0) { leave(dev); return -1; } work_.first=t; return 0; }
        gfx::TextureHandle t; const int k=picture(dev,name+"_f.jpg",halfFinish,t); if (k<0) { leave(dev); return -1; } if (!k) return 0;
        color=work_.first; finish=t; work_.first={}; return 1;
    }
    /// Own pictures for the models that are large in the picture, one a frame; those not seen for longest go.
    void dress(gfx::Device& dev) {
        Model* next=nullptr; int have=0; wants_=has_=0;
        for (auto& m:models_) {
            const bool there=m.color.valid(); have+=there; if (m.pixels>90) m.seen=last_;
            if (m.pixels>90 && !m.failed) { ++wants_; has_+=there; if (!there && (!next || m.pixels>next->pixels)) next=&m; }
        }
        if (dressing_>=0) next=&models_[std::size_t(dressing_)];      // one that has been begun is finished
        if (next) {
            const int a=wanted_(next->name+"_c.jpg"), b=wanted_(next->name+"_f.jpg"); if (a<0 || b<0) next->failed=true;
            if (a==1 && b==1) {
                Model* old=nullptr; if (have>=quality_.sheets) { for (auto& m:models_) if (m.color.valid() && m.pixels<=90 && (!old || m.seen<old->seen)) old=&m; if (!old && dressing_<0) return; }
                dressing_=int(next-models_.data()); gfx::TextureHandle color, finish; const int k=pair(dev,next->name,quality_.half,1,color,finish);
                if (k<0) next->failed=true;
                if (k>0) { if (old) { dev.destroyTexture(old->color); dev.destroyTexture(old->finish); old->color=old->finish={}; } next->color=color; next->finish=finish; }
                if (k) dressing_=-1;
            }
            next_=0;
        }
        for (auto& m:models_) m.pixels=0;
    }

    // ---- what is in the picture
    bool inside(Vec from, double r) const {
        const double z=-planet::dot(from,lens_.z), x=std::fabs(planet::dot(from,lens_.x)), y=std::fabs(planet::dot(from,lens_.y));
        return z>-r && x<std::max(z,0.)*lens_.wide[0]*(1+std::fabs(lens_.wide[2]))+r*1.5 && y<std::max(z,0.)*lens_.wide[1]*(1+std::fabs(lens_.wide[3]))+r*1.5;
    }
    /// Behind the round of the Earth.
    bool beyond(Vec from) const { const Vec e=frame_->eye; const double q=planet::dot(from,from), t=-planet::dot(e,from)/q; return t>0 && t<1 && planet::length(e+from*t)<radius_-300; }
    /// Its place in the picture, shares of it; false: outside.
    bool spot(Vec from, double& x, double& y) const {
        const double c=-planet::dot(from,lens_.z); if (c<=0) return false;
        x=planet::dot(from,lens_.x)/(c*lens_.wide[0])+lens_.wide[2]; y=planet::dot(from,lens_.y)/(c*lens_.wide[1])+lens_.wide[3]; if (std::fabs(x)>=1 || std::fabs(y)>=1) return false;
        x=x*.5+.5; y=.5-y*.5; return true;
    }
    /// Adds to a card where in the picture the thing is, shares of it, and its size, a share of the height.
    template<class Is> std::string where(std::string card, Is is) const {
        const Pick* best=nullptr; for (const auto& p:picks_) if (is(p) && (!best || p.size>best->size)) best=&p;
        if (best) { char b[90]; std::snprintf(b,sizeof b,",\"x\":%.5f,\"y\":%.5f,\"size\":%.5f}",best->x,best->y,best->size/height2_); card.pop_back(); card+=b; }
        return card;
    }
    void moves(double speed, double d) { next_=std::min(next_,last_+std::clamp(pixel_*d*.35/std::max(speed,.1),0.,60.)); }
    static void put(float* to, aiverse::render::float3 v, double w) { to[0]=v.x; to[1]=v.y; to[2]=v.z; to[3]=float(w); }
    Instance quad(Vec at, Vec x, Vec y, double shape, double alpha, const float* color, double glow) const {
        const auto& f=*frame_; Instance i; put(i.at,f.toScene(at),shape); put(i.x,f.toSceneAxis(x*(1/f.unit)),alpha); put(i.y,f.toSceneAxis(y*(1/f.unit)),glow); for (int k=0;k<3;++k) i.look[k]=color[k]; i.look[3]=0; return i;
    }
    void lamp(Vec at, double pixels, double strength, std::array<float,3> color) {
        const double d=planet::length(at-frame_->eye), r=std::max(pixels*pixel_*d,.12); if (strength>.01) lamps_.push_back(quad(at,lens_.x*r,lens_.y*r,2,std::min(strength,1.),color.data(),1));
    }
    double dark(Vec up) const { const auto s=frame_->toSceneAxis(up); return 1-smooth(-.06,.09,double(s.x*frame_->sun.x+s.y*frame_->sun.y+s.z*frame_->sun.z)); }
    static int level(double px) { return px>420 ? 0 : px>130 ? 1 : px>42 ? 2 : 3; }

    void plane(std::size_t n, double now) {
        const auto& f=*frame_; const auto& w=flights.all[n]; auto& s=state_[n]; const auto& m=models_[std::size_t(w.model)];
        double d=planet::length(s.at-f.eye); const double wait=d<40000 ? 0 : d<400000 ? .8 : 5+double(n%64)*.05;
        if (now-s.stamp>wait) {
            s.is=Flights::place(w,now,radius_); const auto& o=s.is;
            if (o.sure<=0) { s.at={}; s.speed={}; s.stamp=now; rest_[n]=now+1; return; }
            s.at=o.up*(radius_+o.altitude); s.speed=o.ahead*o.speed+o.up*o.climb; s.stamp=now;
        } else if (s.is.sure<=0) return;
        const auto& o=s.is; Vec at=s.at+s.speed*(now-s.stamp), from=at-f.eye; d=planet::length(from);
        if (o.ground && (d>40000 || f.altitude>12000)) return;
        if (d>60000 && beyond(from)) { rest_[n]=now+1+double(n%64)/64; return; }
        if (!inside(from,d<60000 ? 14000 : m.length) || beyond(from)) return;
        double low=0; if (d<40000) { if (now-s.asked>1) { const double h=height_(body_,o.up); s.ground=std::isfinite(h) ? h : 0; s.asked=now; } low=s.ground; }
        if (o.ground) { at=o.up*(radius_+low+m.mid); from=at-f.eye; d=planet::length(from); }
        else if (o.altitude<low+150) return;       // it is about to land and nobody has told where
        // True size near the ground, a sign from high above.
        const double true_=m.length/(pixel_*d), high=std::log10(std::max(f.altitude,1.)), sign=smooth(3.5,4.5,high)*std::lerp(8.5,2.8,smooth(6,7.2,high))*std::min(1.,f.height/700.+.35), px=std::max(true_,sign), risen=1-smooth(5.2,5.69,high), night=dark(o.up);      // from orbit thousands of signs are white grit and say nothing
        moves(o.speed,d);
        const Vec z=planet::normalize(o.ahead*std::max(o.speed,1.)+o.up*o.climb), side=planet::cross(o.up,z), left=planet::normalize(side), up0=planet::cross(z,left), y=up0*std::cos(o.bank)-left*std::sin(o.bank), x=planet::cross(y,z);     // bank > 0 to the right
        const float white[3]{.8f,.81f,.82f}, warm[3]{1.f,.74f,.42f}; const auto paint=operatorColor(w);
        if (true_>=9) {
            if (inside(from,m.length)) {
                Instance i; const bool wheels=o.ground || o.altitude-low<650; put(i.at,f.toScene(at-y*double(m.mid)),1/f.unit); put(i.x,f.toSceneAxis(x),wheels); put(i.y,f.toSceneAxis(y),std::fmod(now*(o.ground ? 0. : 17.3)+n*.37,1.)); for (int k=0;k<3;++k) i.look[k]=paint[std::size_t(k)]; i.look[3]=float(night);
                lists_[std::size_t(w.model*kLevels+level(true_))].push_back(i); auto& q=models_[std::size_t(w.model)]; q.pixels=std::max(q.pixels,true_);
                if (d<f.altitude+3000) nearest_=std::min(nearest_,std::max(d-m.length*.6,1.));
            }
        } else if (inside(from,m.length)) {
            const double k=std::max(px,1.6)/std::max(true_,1e-6), shown=std::max(std::min(1.,px/1.6),.0), alpha=o.sure*shown*risen*(true_<sign ? 1 : smooth(.25,1.6,true_));
            if (alpha>.02) marks_.push_back(quad(at,left*(m.width*.5*k),z*(m.length*.5*k),0,alpha,night>.5 ? warm : white,night));
        }
        if (o.ground && d>4000) return;
        // Lamps: red on the left, green on the right, white behind; a red one that blinks and white flashes at the tips.
        if (const double glow=(1-smooth(12000,60000,d))*o.sure; glow>.01 && inside(from,m.length)) {
            const auto p=[&](double a, double b, double c) { return at+x*a+y*(b-m.mid)+z*c; }; const double big=1.5+10/(1+d/60), t=std::fmod(now+n*.217,1.2), dim=glow*(.15+.85*night);
            lamp(p(m.tip[0],m.tip[1],m.tip[2]),big,dim*.9,{1.f,.05f,.03f}); lamp(p(-m.tip[0],m.tip[1],m.tip[2]),big,dim*.9,{.04f,1.f,.25f}); lamp(p(0,m.tail[0],m.tail[1]),big*.9,dim*.8,{1.f,.95f,.85f});
            if (t<.05 || (t>.12 && t<.17)) for (int k:{-1,1}) lamp(p(k*m.tip[0],m.tip[1],m.tip[2]),big*2.2,glow,{2.4f,2.4f,2.6f});
            if (t>.6 && t<.75) for (double h:{double(m.top),double(m.belly)}) lamp(p(0,h,0),big*1.5,glow*(.4+.6*night),{1.8f,.10f,.05f});
            if (!o.ground && o.altitude<3200) for (int k:{-1,1}) lamp(p(k*m.beam[0],m.beam[1],m.beam[2]),big*2.4*std::max(0.,-planet::dot(from,z)/d),glow,{2.6f,2.5f,2.2f});
        }
        // Trails: whether the air up there lets one last nobody has measured here, two of three get one.
        if (o.altitude>8500 && w.icao%3 && d<260000 && w.model!=11) {
            const double fade=o.sure*smooth(8500,9300,o.altitude)*(1-smooth(160000,260000,d)); const float pale[3]{.92f,.94f,.97f};
            Instance i=quad(at-z*(m.length*.5),z*(6000+double(mix(w.icao)%9000)),y,0,fade,pale,m.hub[0]>0 ? m.hub[0] : m.width*.17); i.look[3]=float(mix(w.icao)%1000); tails_.push_back(i);
        }
        // Small ones too: what is seen of them are the lamps or the trail.
        const bool trail=o.altitude>8500 && w.icao%3 && d<120000 && w.model!=11;
        if (double u, v; ((px>2 && risen>.3) || (d<45000 && (px>.8 || night>.3)) || trail) && spot(from,u,v)) picks_.push_back({int(n),u,v,px});
    }
    /// Not the real livery: one colour for all flights of an operator, taken from the letters of its code.
    static std::array<float,3> operatorColor(const Flight& f) {
        static constexpr std::array<std::array<float,3>,12> tone{{{.02f,.07f,.30f},{.55f,.02f,.03f},{.03f,.20f,.45f},{.75f,.22f,.01f},{.02f,.22f,.10f},{.80f,.55f,.03f},{.10f,.02f,.18f},{.00f,.28f,.34f},{.35f,.36f,.38f},{.60f,.05f,.20f},{.06f,.06f,.07f},{.10f,.38f,.70f}}};
        std::uint32_t h=7; for (std::size_t i=0;i<3;++i) h=h*31+(i<f.call.size() ? std::uint8_t(f.call[i]) : 0); return tone[mix(h)%tone.size()];
    }

    void run(double dt, bool pause) {
        const auto& f=*frame_; const double reach=std::clamp(f.altitude*3+9000,9000.,120000.), jump=planet::length(f.eye-lastEye_);
        if (pause || jump>reach*1.5 || !ran_) trains.anew();
        ran_=true;
        const auto hidden=[&](Vec p, double r) { const Vec v=p-f.eye; return !inside(v,r+60) || 2*r/(pixel_*planet::length(v))<5 || beyond(v); };
        for (double left=std::max(dt,1e-3);left>0;left-=.25) trains.step(std::min(left,.25),f.eye,reach,hidden);
        const double sign=smooth(3.4,3.9,std::log10(std::max(f.altitude,1.)))*(1-smooth(5e4,kTrainTop*.95,f.altitude));
        for (const auto& t:trains.all) {
            const Vec mid=t.at(t.head-t.length*.5)-f.eye; const double far=planet::length(mid);
            if (!inside(mid,t.length*.5+30) || beyond(mid)) continue;
            moves(t.speed,std::max(far-t.length*.5,3.));
            const double night=dark(planet::normalize(t.here)), px=25/(pixel_*far); static constexpr std::array<std::array<float,3>,8> tone{{{.55f,.03f,.03f},{.03f,.12f,.38f},{.03f,.28f,.13f},{.62f,.24f,.02f},{.32f,.33f,.34f},{.02f,.24f,.36f},{.45f,.36f,.05f},{.20f,.05f,.10f}}};
            const auto& line=tone[t.seed%8];
            for (std::size_t n=0;n<t.cars.size();++n) {
                const auto& c=t.cars[n]; const auto& m=models_[std::size_t(c.stock)]; Vec p, x, y, z; Trains::place(t,c,m.beam[0],p,x,y,z); if (trains.gone(t,c,p)) continue;
                const Vec from=p-f.eye; const double d=planet::length(from), own=m.length/(pixel_*d);
                const bool freight=c.stock>=Stock::Van; const auto& paint=freight ? tone[c.seed%8] : line;
                if (inside(from,m.length)) {
                    if (double u, v; (own>=3 || (sign>.3 && t.length>5*pixel_*d)) && spot(from,u,v)) picks_.push_back({-1,u,v,own,t.seed});
                    if (own>=14) {
                        Instance i; put(i.at,f.toScene(p),1/f.unit); put(i.x,f.toSceneAxis(x),1); put(i.y,f.toSceneAxis(y),0); for (int k=0;k<3;++k) i.look[k]=paint[std::size_t(k)]; i.look[3]=float(freight ? 0 : night);
                        lists_[std::size_t(int(c.stock)*kLevels+level(own))].push_back(i); auto& q=models_[std::size_t(c.stock)]; q.pixels=std::max(q.pixels,own); nearest_=std::min(nearest_,std::max(d-m.length*.6,.5));
                    } else {        // a line of its true length; the width is a pixel at least, thinner ones are paler
                        const double wide=m.width/(pixel_*d), alpha=std::max(std::min(1.,wide/1.3),.85*sign); float q[3]; for (int k=0;k<3;++k) q[k]=night>.5 && !freight ? std::array{1.f,.78f,.48f}[std::size_t(k)] : .35f+.5f*paint[std::size_t(k)];
                        if (alpha>.03 && px>.4) marks_.push_back(quad(p+y*double(m.height),x*(m.width*.5*std::max(1.,1.3/wide)),z*(m.length*.5),1,alpha,q,freight ? 0 : night*.8));
                    }
                }
                if (d<30000 && (n==0 || n+1==t.cars.size())) {
                    const double glow=(1-smooth(9000,30000,d))*(.25+.75*night), big=1.4+9/(1+d/30), look=-planet::dot(from,z)/d*(c.back ? -1. : 1.); const double e=c.back ? -1 : 1;       // e: which end of the car leads
                    if (n==0) for (int k:{-1,1}) lamp(p+x*double(k*m.tip[0])+y*double(m.tip[1])+z*(e*(m.tip[2]+.1)),big*1.6*smooth(-.1,.5,look),glow,{2.2f,2.1f,1.8f});
                    if (n+1==t.cars.size()) { const double s=c.back ? 1 : -1; for (int k:{-1,1}) lamp(p+x*double(k)*(m.width*.33)+y*double(m.tip[1]+.1)+z*(s*(m.length*.5+.05)),big*smooth(-.1,.5,-look),glow*.9,{1.4f,.04f,.03f}); }
                }
            }
        }
    }

    // ---- drawing
    void upload(gfx::Device& dev, Table& t, std::vector<Instance>& all) {
        if (all.empty()) return;
        const int rows=int((all.size()+kRow-1)/kRow);
        if (!t.sheet.valid() || t.rows<rows) { if (t.sheet.valid()) dev.destroyTexture(t.sheet); t.rows=rows*3/2+1; gfx::TextureDesc d; d.width=kRow*4; d.height=t.rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="traffic in sight"; t.sheet=dev.createTexture(d); }
        all.resize(std::size_t(rows)*kRow); dev.updateTexture(t.sheet,0,0,kRow*4,rows,all.data(),kRow*int(sizeof(Instance)));
    }
    void draw(gfx::Device& dev, Block& u, bool shade) {
        dev.setTexture(1,bodies_.sheet); dev.setIndexBuffer(index_);
        for (int i=0;i<kModels*kLevels;++i) {
            const auto n=lists_[std::size_t(i)].size(); if (!n) continue;
            const auto& m=models_[std::size_t(i/kLevels)]; const auto& l=m.level[shade ? std::min(i%kLevels+1,kLevels-1) : i%kLevels]; const bool own=m.color.valid(); const int cell=i/kLevels;
            if (!shade) { dev.setTexture(2,own ? m.color : farColor_); dev.setTexture(3,own ? m.finish : farFinish_); }
            u.sheet[0]=own ? 1.f : .125f; u.sheet[1]=own ? 0 : float(cell%8)*.125f; u.sheet[2]=own ? 0 : float(cell/8)*.125f; u.sheet[3]=cell<12 ? 1 : 0;
            for (int k=0;k<3;++k) u.hub[k]=m.hub[k];
            u.view[1]=float(first_[std::size_t(i)]); dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(points_,l.point*sizeof(Point)); dev.drawIndexed(l.count,l.index,0,std::uint32_t(n));
        }
    }

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 t_sun; vec4 t_view; vec4 t_sheet; vec4 t_hub; mat4 t_clip; };
)";
    static constexpr const char* kModel=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec4 a_point; layout(location=1) in vec2 a_uv; layout(location=2) in vec4 a_normal;
vec4 i_at,i_x,i_y,i_look; float i_made;
vec3 body(out vec3 n) {
    int k=gl_InstanceID+int(t_view.y+0.5); ivec2 t=ivec2((k&255)*4,k>>8);
    i_at=texelFetch(tex1,t,0); i_x=texelFetch(tex1,t+ivec2(1,0),0); i_y=texelFetch(tex1,t+ivec2(2,0),0); i_look=texelFetch(tex1,t+ivec2(3,0),0);
    vec3 p=a_point.xyz; n=normalize(a_normal.xyz*255.0-128.0); i_made=floor(a_point.w);
    if((i_made==4.0||i_made==5.0)&&i_x.w<0.5) p=vec3(0.0,t_hub.y,0.0);            // the wheels are in
    if(i_made==6.0) { float a=i_y.w*6.2831853,c=cos(a),s=sin(a); vec2 h=vec2(sign(p.x)*t_hub.x,t_hub.y); mat2 r=mat2(c,s,-s,c); p.xy=h+r*(p.xy-h); n.xy=r*n.xy; }
    mat3 r=mat3(i_x.xyz,i_y.xyz,cross(i_x.xyz,i_y.xyz)); n=r*n; return i_at.xyz+r*p*i_at.w;
}
)";
    static constexpr const char* kVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec3 v_up; out vec2 v_uv; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out float v_open; flat out float v_made; flat out vec4 v_look;
void main() {
    v_pos=body(v_n); v_made=i_made; v_open=fract(a_point.w)*1.00392; v_look=i_look; v_uv=t_sheet.yz+a_uv*t_sheet.x;
    vec3 far=v_pos*t_sun.w; v_up=normalize(far+aEye.xyz); float mu=dot(v_up,aTo.xyz);
    airThrough(normalize(v_pos),length(far),v_haze,v_left);
    v_sun=airSunAt(max(length(far+aEye.xyz),aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
    gl_Position=u_viewProj*vec4(place(v_pos),1.0);
}
)";
    static constexpr const char* kFragment=R"(
uniform mediump sampler2D tex2; uniform mediump sampler2D tex3;
in vec3 v_pos; in vec3 v_n; in vec3 v_up; in vec2 v_uv; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in float v_open; flat in float v_made; flat in vec4 v_look;
layout(location=0) out vec4 o_color;
void main() {
    vec3 N=normalize(v_n),up=normalize(v_up),v=-normalize(v_pos),sun=aTo.xyz; if(dot(N,v)<-0.15) N=-N;
    vec3 base=texture(tex2,v_uv).rgb,f=texture(tex3,v_uv).rgb; base*=base;
    base=mix(base,v_look.rgb*(0.35+0.75*dot(base,vec3(0.34))/0.62),f.b);
    float rough=clamp(f.r,0.07,1.0),metal=0.0;
    if(v_made==1.0) { metal=0.85; rough=min(rough,0.35); } else if(v_made==3.0) { base=vec3(0.012); rough=0.07; } else if(v_made==2.0||v_made==5.0) rough=0.9;
    float nl=max(dot(N,sun),0.0),nv=max(dot(N,v),1e-3),shade=nl>0.0?sunShade(v_pos,N)*smoothstep(-0.03,0.02,dot(up,sun)+0.02):0.0;
    vec3 f0=mix(vec3(0.04),base,metal),h=normalize(v+sun); float nh=max(dot(N,h),0.0),a=rough*rough,a2=a*a,d=nh*nh*(a2-1.0)+1.0,k=(rough+1.0)*(rough+1.0)*0.125;
    vec3 F=f0+(1.0-f0)*pow(1.0-max(dot(h,v),0.0),5.0); float spec=min(a2/(d*d+1e-6)/(4.0*(nl*(1.0-k)+k)*(nv*(1.0-k)+k)),30.0);
    // What it mirrors: the sky, paler at the horizon, and the ground, which is taken for grey-green.
    vec3 R=reflect(-v,N); float ru=dot(R,up),blur=0.06+rough*0.7; vec3 ground=vec3(0.13,0.13,0.10)*(v_sun*max(dot(up,sun),0.0)+v_sky),sky=v_sky*mix(1.7,0.8,smoothstep(0.0,0.6,ru));
    vec3 env=airRound(R,rough,mix(ground,sky,smoothstep(-blur,blur,ru))),Fe=f0+(max(vec3(1.0-rough),f0)-f0)*pow(1.0-nv,5.0);
    float open=mix(0.3,1.0,clamp(v_open,0.0,1.0));
    vec3 around=mix(ground,v_sky,0.5+0.5*dot(N,up));
    vec3 c=base*(1.0-metal)*(v_sun*nl*shade*mix(1.0,open,0.3)+around*open)+F*spec*v_sun*nl*shade+Fe*env*open*(1.0-0.6*rough);
    c+=(base*(1.0-metal)+f0*0.5)*torchOn(v_pos,N,N,t_sun.w)+torchShine(v_pos*t_sun.w,N,mix(200.0,12.0,rough));
    c+=f.g*v_look.w*vec3(1.0,0.80,0.52)*1.1+base*v_look.w*vec3(0.012,0.014,0.020)*(1.0+0.6*dot(N,up));      // lit windows, light of the stars
    o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0);
}
)";
    static constexpr const char* kSignVertex=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec2 a_spot;
out vec2 v_spot; out vec3 v_haze; out vec3 v_left; out vec3 v_lit; flat out vec4 v_look; flat out float v_shape; flat out float v_alpha; flat out float v_glow;
void main() {
    int k=gl_InstanceID+int(t_view.y+0.5); ivec2 t=ivec2((k&255)*4,k>>8);
    vec4 at=texelFetch(tex1,t,0),x=texelFetch(tex1,t+ivec2(1,0),0),y=texelFetch(tex1,t+ivec2(2,0),0); v_look=texelFetch(tex1,t+ivec2(3,0),0);
    v_spot=vec2(a_spot.x,a_spot.y*16.0*2.0-1.0)*1.12; v_shape=at.w; v_alpha=x.w; v_glow=y.w;
    vec3 p=at.xyz+x.xyz*v_spot.x+y.xyz*v_spot.y,far=at.xyz*t_sun.w,up=normalize(far+aEye.xyz); float mu=dot(up,aTo.xyz);
    airThrough(normalize(at.xyz),length(far),v_haze,v_left);
    v_lit=airSunAt(max(length(far+aEye.xyz),aSize.x),mu)*0.31830989*clamp(mu*1.4+0.35,0.0,1.0)*smoothstep(-0.03,0.03,mu)+airSky(mu)*0.31830989;
    // Not into the ground under it: a sign is moved towards the eye by its own size.
    if(v_shape<0.5) p*=1.0-min(max(length(x.xyz),length(y.xyz))/length(p),0.3);
    gl_Position=u_viewProj*vec4(place(p),1.0);
}
)";
    static constexpr const char* kSignFragment=R"(
in vec2 v_spot; in vec3 v_haze; in vec3 v_left; in vec3 v_lit; flat in vec4 v_look; flat in float v_shape; flat in float v_alpha; flat in float v_glow;
layout(location=0) out vec4 o_color;
float bar(float d,float w,float e) { return clamp((w-abs(d))/max(e,1e-4)+0.5,0.0,1.0); }
void main() {
    vec2 p=v_spot,e=max(fwidth(p),vec2(1e-4)); float a=0.0,u=abs(p.x); vec3 c;
    if(v_shape<0.5) {           // from above: body, swept wings, tail
        float soft=1.0-smoothstep(0.35,0.9,max(e.x,e.y));
        a=bar(p.x,0.085,e.x)*bar(p.y,0.98,e.y);
        a=max(a,bar(p.y-(0.16-0.52*u),0.15-0.09*u,e.y)*bar(u,0.98,e.x)); a=max(a,bar(p.y-(-0.78-0.30*u),0.09,e.y)*bar(u,0.36,e.x));
        a=mix(max(1.0-dot(p,p),0.0),a,soft);
    } else if(v_shape<1.5) a=bar(p.x,0.98,e.x)*bar(p.y,0.97,e.y);
    else { float r=dot(p,p); a=max(exp(-r*5.0)-0.0067,0.0)+0.8*smoothstep(0.30,0.05,r); a=min(a,1.0); }
    a*=v_alpha; if(a<0.004) discard;
    if(v_shape>1.5) { o_color=vec4(rtsEncodeScene(v_look.rgb*1.6*v_left)*a,a*0.5); return; }
    c=v_look.rgb*mix(v_lit,vec3(0.9),v_glow)*v_left+v_haze;
    o_color=vec4(rtsEncodeScene(c)*a,a);
}
)";
    static constexpr const char* kTrailVertex=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec2 a_spot;
out vec2 v_spot; out vec3 v_haze; out vec3 v_left; out vec3 v_lit; out float v_wide; out float v_run; flat out float v_alpha; flat out float v_seed; flat out float v_apart;
void main() {
    int k=gl_InstanceID+int(t_view.y+0.5); ivec2 t=ivec2((k&255)*4,k>>8);
    vec4 at=texelFetch(tex1,t,0),z=texelFetch(tex1,t+ivec2(1,0),0),y=texelFetch(tex1,t+ivec2(2,0),0),q=texelFetch(tex1,t+ivec2(3,0),0);
    float s=a_spot.y*a_spot.y,all=length(z.xyz)*t_sun.w,run=s*all; vec3 c=at.xyz-z.xyz*s; float d=length(c);
    // Metres: two ropes that grow into one band.
    v_apart=y.w; float wide=y.w+3.0+run*0.0052,seen=max(wide,0.8*t_view.x*d*t_sun.w); v_wide=wide/seen; v_run=run; v_seed=q.w;
    vec3 a=normalize(z.xyz),side=normalize(cross(a,c));
    vec3 p=c+side*a_spot.x*seen/t_sun.w,far=c*t_sun.w,up=normalize(far+aEye.xyz); float mu=dot(up,aTo.xyz); v_spot=vec2(a_spot.x,s);
    v_alpha=z.w; airThrough(normalize(c),length(far),v_haze,v_left);
    float fwd=max(dot(normalize(c),aTo.xyz),0.0);
    v_lit=airSunAt(max(length(far+aEye.xyz),aSize.x),mu)*0.31830989*(0.75+1.2*fwd*fwd*fwd*fwd)+airSky(mu)*0.6*0.31830989;
    gl_Position=u_viewProj*vec4(place(p),1.0);
}
)";
    static constexpr const char* kTrailFragment=R"(
in vec2 v_spot; in vec3 v_haze; in vec3 v_left; in vec3 v_lit; in float v_wide; in float v_run; flat in float v_alpha; flat in float v_seed; flat in float v_apart;
layout(location=0) out vec4 o_color;
float hash(vec2 p) { p=fract(p*vec2(0.1031,0.1030)); p+=dot(p,p.yx+33.33); return fract((p.x+p.y)*p.x); }
float noise(vec2 p) { vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y); }
void main() {
    float w=v_apart+3.0+v_run*0.0052,x=v_spot.x*w,r=1.2+v_run*0.0030,u=(abs(x)-v_apart*exp(-v_run*0.0009))/r;       // metres across
    float n=noise(vec2(x*0.12/(1.0+v_run*0.0004)+v_seed,v_run*0.02))*0.6+noise(vec2(x*0.4,v_run*0.07+v_seed))*0.4;
    float a=exp(-u*u*1.6)*(0.55+0.7*n)*(1.0-smoothstep(0.5,1.0,v_spot.y))*smoothstep(8.0,60.0,v_run)/(1.0+v_run*0.00018)*(1.0-smoothstep(0.8,1.0,abs(v_spot.x)));
    a=clamp(a*v_alpha*v_wide,0.0,0.9); if(a<0.003) discard;
    o_color=vec4(rtsEncodeScene(v_lit*0.95*v_left+v_haze)*a,a);
}
)";
};

} // namespace genesis::world
