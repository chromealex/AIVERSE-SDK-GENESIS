#pragma once
// A layer of the world viewer: islands that float over a valley and a wide land of floating mountains, pillars and arches round it, a fiction of one planet
// (docs/film-planets.md, Pandora). Bodies, streams and creepers come from planet/Isles.h by the workers, where they stand from planet/IsleLand.h; the wood on them is the forest's own (Forest::guests). Here they are drawn: rock with its beds and cracks, moss, the water that
// falls and turns to spray, the mist below. The camera goes round them.
#include "../planet/IsleLand.h"
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Isles final : public Layer {
public:
    static constexpr double kSeen=70000;                // metres: from here on they are left out
    /// sun: puts the maps of the sun into their slot, bindSun() of Shade.h. wood: takes the trees that stand on them, as soon as their backs are known.
    Isles(std::function<void()> sun, std::function<const Air*(int)> air, std::function<void(int, std::vector<planet::Grove>)> wood, bool lean=false) : sun_(std::move(sun)), air_(std::move(air)), wood_(std::move(wood)), lean_(lean) {}
    const char* name() const override { return "isles"; }
    void set(int body, double radius, const planet::IslePlace& p, const float soil[3], const float rock[3]) {
        body_=body; radius_=radius; place_=p; std::copy(soil,soil+3,soil_); std::copy(rock,rock+3,rock_); axis_=planet::isleFrame(p,{},radius); middle_=planet::direction(p.lat,p.lon)*(radius+p.floor+700); land_.emplace(p,radius); fixed_.clear(); cells_.clear(); ropes_.clear(); planted_.clear(); stale_=true;
        int crowd=-1; for (const auto& i:planet::islesOver(p)) fixed_.push_back({i,planet::isleFrame(p,i,radius),i.up,crowd}); gather();
    }
    int body() const { return body_; }
    const planet::IslePlace& place() const { return place_; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& [k,b]:book_) for (const auto& m:b->mesh) n+=m.bytes; for (const auto& [k,q]:ropes_) n+=q.mesh.bytes; return n; }
    /// The wood that is on the planet now: groves are laid out for it once all backs are known, and again after it was away.
    std::function<const planet::Wood*()> kinds;
    void replant() { planted_.clear(); stale_=true; }

    bool init(gfx::Device& dev) override {
        const std::string air=airGlsl(1), v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+air+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+air+kShadowGlsl+kBlock+(lean_ ? "#define SIZES 3\n" : "#define SIZES 6\n")+kNoise+kFragment, c=std::string(kBlock)+kCast;
        if (!make(dev,shader_,"isles",v,f,3) || !make(dev,cast_,"isles, shadow",c,std::string(kNoise)+kCastFragment,1)) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(planet::IslePoint); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="isles"; p.attrCount=3;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="isles, shadow"; castPipe_=dev.createPipeline(p);
        const std::string wv=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+air+kVeil+kWaterVertex, wf=std::string(AIVERSE_GLSL_FRAME)+air+kShadowGlsl+kVeil+kNoise+kWaterFragment, mv=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+air+kVeil+kMistVertex, mf=std::string(AIVERSE_GLSL_FRAME)+air+kShadowGlsl+kVeil+kNoise+kMistFragment;
        if (!make(dev,water_,"isles, water",wv,wf,3) || !make(dev,mist_,"isles, mist",mv,mf,3) || !make(dev,bow_,"isles, rainbow",std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+air+kVeil+kBowVertex,std::string(AIVERSE_GLSL_FRAME)+air+kVeil+kNoise+kBowFragment,3)) return false;
        gfx::PipelineDesc q; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.shader=water_; q.label="isles, water"; waterPipe_=dev.createPipeline(q); q.shader=mist_; q.label="isles, mist"; mistPipe_=dev.createPipeline(q); q.shader=bow_; q.label="isles, rainbow"; bowPipe_=dev.createPipeline(q);
        return pipe_.valid() && castPipe_.valid() && waterPipe_.valid() && mistPipe_.valid() && bowPipe_.valid();
    }

    void wants(std::vector<Want>& out) override { out.insert(out.end(),needs_.begin(),needs_.end()); needs_.clear(); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_) return;
        if (t.level>3) { const auto c=cells_.find(name(t)); if (c==cells_.end()) return; planet::IsleGround g; if (g.read(bytes,size)) { c->second.stands=land_->stands(t,g); c->second.low=float(*std::min_element(g.h.begin(),g.h.end())); } c->second.here=true; stale_=true; return; }
        if (t.face<0 || t.face>=planet::kIsleLevels) return; const auto k=book_.find({t.level,t.x,t.y}); if (k==book_.end()) return;
        auto& b=*k->second; auto& m=b.mesh[t.face]; planet::IsleMesh q; if (!q.read(bytes,size) || q.index.empty()) { m.none=true; return; }
        fill(dev,m,q); if (t.face==0) { b.roof=std::move(q.roof); b.ledge=std::move(q.ledge); for (auto& i:one_) if (i.body==&b) streams(i); planting_=std::min(planting_,0.); }
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        draw_.clear(); share_=1; needs_.clear(); if (planet::length(f.eye-middle_)>kSeen+place_.wide*1000*planet::IsleLand::kReach) return;
        cells(f); if (stale_) gather(); if (one_.empty()) return;
        const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; int have=0, wanted=0, fine=0; std::vector<Drawn> near;
        for (std::size_t k=0;k<one_.size();++k) { const auto& i=one_[k]; const double d=std::max(planet::length(i.frame.at-f.eye)-i.body->shape.reach(),1.); if (i.body->size/d<pixel*4 || d>kSeen) continue; near.push_back({k,d,0,f.needed(i.frame.at,i.body->size*.75)>=1}); }
        std::sort(near.begin(),near.end(),[](const Drawn& a, const Drawn& b) { return a.distance<b.distance; });
        for (auto& [k,b]:book_) b->level=-1;
        for (auto& n:near) {
            auto& i=one_[n.isle]; auto& b=*i.body; int level=0; for (int l=1;l<(lean_ ? 3 : 4);++l) if (planet::isleStep(b.shape,l-1)/n.distance/pixel>(lean_ ? 5. : 3.)) level=l;
            if (b.level>=level) level=b.level; else if (level==3 && fine>=3) level=2;     // the nearest of a form asks for the finest mesh, the others take it as it is
            if (b.level<level) { if (level==3) ++fine; for (int l=0;l<=level;l+=std::max(1,level)) { const bool counts=n.distance<16000 && n.seen; wanted+=counts; if (b.mesh[l].count || b.mesh[l].none) { have+=counts; continue; } needs_.push_back({body_,planet::isleTile(b.of,l),(l ? 1 : 4)*b.of.radius/(n.distance+100)*(n.seen ? 3 : 1)}); } b.level=level; }
            int best=-1; for (int l=level;l>=0 && best<0;--l) if (b.mesh[l].count) best=l; for (int l=level+1;l<4 && best<0;++l) if (b.mesh[l].count) best=l;
            if (best>=0) { b.used[best]=f.seconds; n.level=best; draw_.push_back(n); } b.used[level]=f.seconds;
        }
        for (auto& [k,b]:book_) for (int l=1;l<4;++l) if (b->mesh[l].count && f.seconds-b->used[l]>Frame::kIdle) drop(dev,b->mesh[l]);
        share_=wanted ? double(have)/wanted : 1; for (const auto& [k,c]:cells_) if (!c.here && c.off<15000) share_=std::min(share_,.5);
        // Few at a time: a mesh takes a worker for up to a second, and the ground waits for the same ones.
        if (const std::size_t most=lean_ ? 2 : 4; needs_.size()>most) { std::partial_sort(needs_.begin(),needs_.begin()+std::ptrdiff_t(most),needs_.end(),[](const Want& a, const Want& b) { return a.weight>b.weight; }); needs_.resize(most); }
        plant(f); creep(dev,f);
    }
    void casts(const Frame& f, Casts& out) override {
        if (f.body==body_) for (const auto& d:draw_) if (const auto& i=one_[d.isle]; d.distance<14000 && log_.tell(i.name*4+std::uint64_t(d.level),f.eye,2000)) out.changed.push_back({i.frame.at,i.body->size*.7});
        log_.sweep();
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty() || f.column.moving) return;
        dev.setPipeline(castPipe_); for (const auto& d:draw_) if (d.distance<14000 && f.column.meets(one_[d.isle].frame.at-f.eye,one_[d.isle].body->size*.7)) put(dev,f,one_[d.isle],one_[d.isle].body->mesh[d.level],f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        dev.setPipeline(pipe_); sun_(); a->bind(dev,1); for (const auto& d:draw_) if (d.seen) put(dev,f,one_[d.isle],one_[d.isle].body->mesh[d.level],{});
        for (const auto& [k,q]:ropes_) if (q.mesh.count) if (const auto* i=find(k.first)) put(dev,f,*i,q.mesh,{});
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        Veil v{}; const auto up=f.toSceneAxis(axis_.y); v.up[0]=up.x; v.up[1]=up.y; v.up[2]=up.z; v.up[3]=float(f.unit); v.misc[0]=float(std::fmod(f.seconds,3600.)); v.misc[1]=float(2*std::tan(f.camera.fovY*.5)/f.height);
        dev.setPipeline(waterPipe_); sun_(); a->bind(dev,1);
        for (auto d=draw_.rbegin();d!=draw_.rend();++d) { const auto& i=one_[d->isle]; if (d->distance>9000 || !d->seen) continue; for (const auto& s:i.stream) { for (int k=0;k<kPath;++k) { const auto q=f.toScene(i.frame.out({s.at[k][0],s.at[k][1],s.at[k][2]})); v.path[k]={q.x,q.y,q.z,s.at[k][3]}; } v.misc[3]=float(s.lip); dev.setUniforms(0,&v,sizeof v); dev.draw((kPath-1)*6); } }
        // Where many streams come apart the air is full of fine drops, and the bow stands whole; what is nearer than they are hides it.
        { int wet=0; for (const auto& d:draw_) { if (d.distance>7000) break; wet+=int(one_[d.isle].stream.size()); } v.misc[2]=2600; v.misc[3]=std::min(wet/10.f,1.f); if (wet>2 && !lean_) { dev.setPipeline(bowPipe_); sun_(); a->bind(dev,1); dev.setUniforms(0,&v,sizeof v); dev.draw(kBow*6); } dev.setPipeline(waterPipe_); }
        // Mist under them and banks of it along the floor, far ones first.
        struct Puff { float4 at; float own, low; double d; }; double floor=place_.floor; std::vector<Puff> all; const auto puff=[&](Vec at, double r, double thick, double own) { const double d=planet::length(at-f.eye); if (d<14000+r && f.needed(at,r)>=1) { const auto q=f.toScene(at); const auto g=f.toScene(planet::normalize(at)*(radius_+floor)); all.push_back({{q.x,q.y,q.z,float(r)},float(std::floor(own*997)+std::min(thick,.99)),float((g.x*up.x+g.y*up.y+g.z*up.z)*f.unit),d}); } };
        for (const auto& d:draw_) { if (d.distance>9000) break; const auto& i=one_[d.isle]; const auto& s=i.body->shape; floor=i.crowd<0 ? place_.floor : planet::length(i.frame.at)-radius_-i.room; if (s.rock()==planet::Rock::Arch) continue; const double a_=s.radius(); if (a_<(s.rock()==planet::Rock::Stack ? 26 : 60)) continue;
            if (s.rock()==planet::Rock::Stack) { puff(i.frame.out({0,-s.deep()*(.40+.12*s.part(40)),0}),a_*2.6,.26,s.part(70)); continue; }
            const double low=s.rock()==planet::Rock::Mount ? s.deep()*.75 : a_*1.25; for (int k=0;k<3;++k) { const double t=s.part(40+k)*2*planet::kPi, r=a_*(.25+.35*k*.5); puff(i.frame.out({std::cos(t)*r,-low-a_*.55*s.part(50+k),std::sin(t)*r}),a_*(.55+.35*s.part(60+k)),.30,s.part(70+k)); }
            for (const auto& s_:i.stream) for (int k=0;k<2;++k) { const auto& e=s_.at[kPath-1-k*2]; puff(i.frame.out({e[0],e[1]+e[3]*k,e[2]}),e[3]*(4.4-1.6*k),.42,s.part(80+k)); } }
        // Haze lies in the low ground under a crowd, wide and thin.
        for (const auto& [k,c]:cells_) if (c.here && c.off<14000) for (std::size_t n=0;n<c.stands.size();++n) if (const auto& s=c.stands[n]; s.room>0 && s.of.radius>=90 && (!n || c.stands[n-1].crowd!=s.crowd)) for (int e=0;e<2;++e) { const auto t=[&](std::uint32_t q) { return planet::bergPart(s.of.seed+std::uint32_t(k)+std::uint32_t(n),(q+7u*std::uint32_t(e))*0x9E3779B1u); }; floor=planet::length(s.frame.at)-radius_-s.room; puff(planet::normalize(s.frame.at+(s.frame.x*(t(1)-.5)+s.frame.z*(t(2)-.5))*s.of.radius*4.)*(radius_+floor+130+120*t(3)),480+s.of.radius*(.8+t(4)),.23,t(5)); }
        floor=place_.floor;
        for (int k=0;k<18;++k) { const auto r=[&](std::uint32_t s) { return planet::bergPart(place_.seed*7919u+std::uint32_t(k),s*0x9E3779B1u); }; puff(planet::normalize(axis_.y*radius_+axis_.x*((k+r(1)-9)*560)+axis_.z*((r(2)-.5)*1000))*(radius_+place_.floor+70+60*r(3)),260+190*r(4),.24,r(5)); }
        std::sort(all.begin(),all.end(),[](const Puff& p, const Puff& q) { return p.d>q.d; }); if (const std::size_t most=lean_ ? 60 : 150; all.size()>most) all.erase(all.begin(),all.end()-std::ptrdiff_t(most)); dev.setPipeline(mistPipe_); sun_(); a->bind(dev,1);
        for (std::size_t from=0;from<all.size();from+=kPath) { const std::size_t n=std::min(all.size()-from,std::size_t(kPath)); for (std::size_t k=0;k<n;++k) { v.path[k]=all[from+k].at; (&v.own[k/4].x)[k%4]=all[from+k].own; (&v.low[k/4].x)[k%4]=all[from+k].low; } dev.setUniforms(0,&v,sizeof v); dev.draw(std::uint32_t(n*6)); }
    }
    double nearest(int body, Vec eye, double) override {
        if (body!=body_) return 1e300; double best=1e300;
        for (const auto& i:one_) { const auto& s=i.body->shape; const Vec p=i.frame.in(eye); double d=planet::length(p)-i.body->size*.75; if (d<s.radius()*.5) d=std::max(double(s.solid(planet::Vec3<planet::Real>{planet::Real(float(p.x)),planet::Real(float(p.y)),planet::Real(float(p.z))},s.thick()/40)[0])*.6-2,.3); best=std::min(best,d); }
        return best;
    }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    /// The camera goes round them.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1; double best=-1;
        for (const auto& i:one_) { const Vec p=i.frame.in(eye), d=i.frame.way(dir); const double r=i.body->size*.75, along=-planet::dot(p,d), off=planet::dot(p,p)-along*along; if (off>r*r) continue; const double h=std::sqrt(r*r-off), end=std::min(along+h,best>0 ? best : far), from=std::max(along-h,0.); if (end<=from) continue;
            const double t=i.body->shape.drop(p+d*from,d,end-from); if (t>=0 && (best<0 || from+t<best)) best=std::max(from+t,.01); }
        return best;
    }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; draw_.clear(); needs_.clear(); empty(dev); cells_.clear(); stale_=true; }
    void shutdown(gfx::Device& dev) override {
        empty(dev);
        for (auto* p:{&pipe_,&castPipe_,&waterPipe_,&mistPipe_,&bowPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&shader_,&cast_,&water_,&mist_,&bow_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
    }

private:
    using float4=aiverse::render::float4;
    static constexpr int kPath=32, kBow=96;
    struct Mesh { gfx::BufferHandle points, index; std::uint32_t count=0; std::size_t bytes=0; bool none=false; };
    struct Stream { std::array<std::array<float,4>,kPath> at; int lip=0; };      // places in the axes of the island and half the width; where it leaves the edge
    /// A form of rock and its meshes; many stand from one.
    struct Body { planet::Isle of; planet::IsleShape shape; double size=1; Mesh mesh[planet::kIsleLevels]; double used[planet::kIsleLevels]{}; int level=-1; std::vector<float> roof, ledge; };
    struct One { Body* body=nullptr; planet::IsleFrame frame; double room=0; std::uint64_t name=0; int crowd=0; std::vector<Stream> stream; };
    struct Cell { planet::Tile tile; bool here=false; double off=0; float low=0; std::vector<planet::Stand> stands; };
    struct Rope { Mesh mesh; double used=0; };
    struct Drawn { std::size_t isle; double distance; int level; bool seen; };
    struct Block { float x[4], y[4], z[4], at[4], soil[4], rock[4], clip[16]; };
    struct Veil { float up[4], misc[4]; float4 path[kPath], own[kPath/4], low[kPath/4]; };

    bool make(gfx::Device& dev, gfx::ShaderHandle& s, const char* label, const std::string& v, const std::string& f, int blocks) {
        gfx::ShaderDesc d; d.uniformSlots=blocks; d.textureSlots=blocks>1 ? 4 : 0; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label=label; s=dev.createShader(d); if (!s.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return s.valid();
    }
    static void drop(gfx::Device& dev, Mesh& m) { for (auto* b:{&m.points,&m.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } m.count=0; m.bytes=0; }
    static std::uint64_t name(const planet::Tile& t) { return ((std::uint64_t(t.face)<<28|std::uint64_t(t.x))<<28)|std::uint64_t(t.y); }
    static void fill(gfx::Device& dev, Mesh& m, const planet::IsleMesh& q) {
        drop(dev,m); if (q.index.empty()) return; gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.points.size()*sizeof(planet::IslePoint); b.data=q.points.data(); b.label="isles"; m.points=dev.createBuffer(b); m.bytes=b.size;
        b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index=dev.createBuffer(b); m.bytes+=b.size; m.count=std::uint32_t(q.index.size());
    }
    void empty(gfx::Device& dev) { for (auto& [k,b]:book_) for (auto& m:b->mesh) drop(dev,m); for (auto& [k,q]:ropes_) drop(dev,q.mesh); ropes_.clear(); }
    const One* find(std::uint64_t name) const { const auto i=where_.find(name); return i==where_.end() ? nullptr : &one_[i->second]; }
    /// Which cells of the wide land are near enough; the ground of new ones is asked for.
    void cells(const Frame& f) {
        if (place_.wide<=0) return; const Vec down=planet::normalize(f.eye); const double high=planet::length(f.eye)-radius_, far=std::min(kSeen,(lean_ ? 16000. : 26000.)+high*2); if (high>kSeen) return; const int level=planet::isleCellLevel(radius_);
        const auto off=[&](const planet::Tile& t) { return planet::length(t.at(.5,.5)-down)*radius_; };
        if (planet::length(down-asked_)*radius_>1500 || std::fabs(far-far_)>4000 || cells_.empty()) {
            asked_=down; far_=far; std::vector<planet::Tile> open; for (int q=0;q<6;++q) open.push_back({q,0,0,0});
            while (!open.empty()) { const auto t=open.back(); open.pop_back(); if (off(t)>far+t.side(radius_)*1.1) continue; if (t.level<level) { for (int q=0;q<4;++q) open.push_back({t.face,t.level+1,t.x*2+(q&1),t.y*2+(q>>1)}); continue; }
                bool any=false; for (int q=0;q<9 && !any;++q) any=land_->crowded(t.at((q%3)*.5,(q/3)*.5))>.01; if (any && !cells_.contains(name(t))) { Cell c; c.tile=t; cells_[name(t)]=std::move(c); } }
            const auto n=cells_.size(); std::erase_if(cells_,[&](const auto& c) { return off(c.second.tile)>far*1.3+12000; }); stale_|=n!=cells_.size();
        }
        for (auto& [k,c]:cells_) { c.off=off(c.tile); if (!c.here) needs_.push_back({body_,c.tile,2000/(c.off+3000)}); }
    }
    /// All that stands now. Rocks of one form share a body; what was there keeps its name.
    void gather() {
        stale_=false; one_.clear(); where_.clear(); const auto add=[&](const planet::Stand& s, std::uint64_t name) {
            const auto t=planet::isleTile(s.of,0); auto& b=book_[{t.level,t.x,t.y}]; if (!b) { b=std::make_unique<Body>(Body{s.of,planet::IsleShape(s.of.seed,t.y/16.,s.of.rock)}); b->size=std::max({b->shape.length(),(b->shape.top()-b->shape.bottom())*1.1}); if (s.of.rock==planet::Rock::Mount) b->size=std::max(b->size,-b->shape.bottom()*1.4); if (s.of.rock==planet::Rock::Stack) b->size=-b->shape.bottom()*1.4; }
            where_[name]=one_.size(); One o; o.body=b.get(); o.frame=s.frame; o.room=s.room; o.name=name; o.crowd=s.crowd; streams(o); one_.push_back(std::move(o)); };
        for (std::size_t i=0;i<fixed_.size();++i) add(fixed_[i],i+1); for (const auto& [k,c]:cells_) for (std::size_t i=0;i<c.stands.size();++i) add(c.stands[i],(k*0x9E3779B97F4A7C15ull>>12<<10)+i+1000); planting_=0;
    }
    /// The wood of the rocks near the eye. Groves that stay are the forest's to keep (Forest::guests).
    void plant(const Frame& f) {
        const auto* w=kinds ? kinds() : nullptr; if (!w || f.seconds<planting_ || (planet::length(f.eye-stood_)<500 && planting_>0)) return; stood_=f.eye; planting_=f.seconds+1.5;
        std::vector<std::uint64_t> want; std::vector<const One*> of; std::size_t great=0; for (const auto& d:draw_) { const auto& i=one_[d.isle]; if (d.distance>(lean_ ? 3500 : 7000)+i.body->size*3) continue; if (i.body->roof.empty()) continue; if (++great>(lean_ ? 60u : 220u)) break; want.push_back(i.name); of.push_back(&i); }
        std::sort(want.begin(),want.end()); if (want==planted_) return; planted_=want;
        std::vector<planet::Grove> g; for (const auto* i:of) { auto q=planet::isleGrove(i->body->shape,i->body->roof,i->body->ledge,i->frame,*w,{26,1,-1}); if (!q.trees.empty()) g.push_back(std::move(q)); } wood_(body_,std::move(g));
    }
    /// Creepers between neighbours of one crowd near the eye, one pair in a frame.
    void creep(gfx::Device& dev, const Frame& f) {
        bool made=false; const double reach=lean_ ? 1500 : 3500; std::vector<std::size_t> close; for (const auto& d:draw_) { if (d.distance>reach || close.size()>70) break; if (one_[d.isle].body->shape.rock()!=planet::Rock::Arch) close.push_back(d.isle); }
        for (std::size_t i=0;i<close.size();++i) for (std::size_t j=i+1;j<close.size();++j) {
            const auto *a=&one_[close[i]], *b=&one_[close[j]]; if (a->crowd!=b->crowd) continue; if (a->name>b->name) std::swap(a,b); const auto &p=a->body->shape, &q=b->body->shape; const Vec to=a->frame.in(b->frame.at); const double small=std::min(p.radius(),q.radius()); if (std::hypot(to.x,to.z)-p.radius()-q.radius()>small*2+90 || std::fabs(to.y)>small*2.5+80) continue;
            const auto k=std::make_pair(a->name,b->name); auto r=ropes_.find(k); if (r==ropes_.end()) { if (made) continue; made=true; r=ropes_.emplace(k,Rope{}).first; fill(dev,r->second.mesh,planet::isleRopes(p,a->frame,q,b->frame,std::uint32_t(a->name*31+b->name))); } r->second.used=f.seconds; }
        for (auto i=ropes_.begin();i!=ropes_.end();) if (f.seconds-i->second.used>Frame::kIdle*2) { drop(dev,i->second.mesh); i=ropes_.erase(i); } else ++i;
    }
    /// Down the bed to the edge, then free fall: water comes apart into drops, which the air holds to some 20 m/s.
    void streams(One& i) const {
        const auto& shape=i.body->shape; const auto& roof=i.body->roof; i.stream.clear(); if (roof.empty() || !shape.falls()) return; const double a=shape.radius(), reach=shape.reach();
        for (int k=0;k<shape.falls();++k) {
            const double c=std::cos(shape.fall(k)), s=std::sin(shape.fall(k)); double lip=0; for (double r=a*.3;r<reach;r+=a/80) if (!std::isnan(planet::isleRoof(roof,reach,reach,c*r,s*r))) lip=r; if (lip<a*.4) continue;
            Stream q; q.lip=10; const double wide=1.2+a*.010; double y=planet::isleRoof(roof,reach,reach,c*lip,s*lip); for (int n=0;n<=q.lip;++n) { const double r=a*.35+(lip-a*.35)*n/q.lip, h=planet::isleRoof(roof,reach,reach,c*r,s*r); if (!std::isnan(h)) y=h; q.at[std::size_t(n)]={float(c*r),float(y+.5),float(s*r),float(wide*(.5+.5*n/q.lip))}; }
            double r=lip, v=2.4, fall=0; const double end=std::min(i.room*.92,shape.rock()==planet::Rock::Mount ? 260+a*3.2 : 120+a*1.9)/(kPath-1-q.lip); for (int n=q.lip+1;n<kPath;++n) { double left=end; while (left>0) { const double dt=.05; fall=std::min(fall+7.85*dt,20.); y-=fall*dt; r+=v*dt; v*=1-.10*dt; left-=fall*dt; } const double down=double(n-q.lip)/(kPath-1-q.lip); q.at[std::size_t(n)]={float(c*r),float(y),float(s*r),float(wide*(1+3*down)+a*.075*down*down)}; }
            i.stream.push_back(q);
        }
    }
    void put(gfx::Device& dev, const Frame& f, const One& i, const Mesh& m, const aiverse::render::mat4& clip) {
        if (!m.count) return; Block b{};
        const auto set=[&](float* o, Vec v, double last) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); o[3]=float(last); };
        const auto o=f.toScene(i.frame.at); const auto& s=i.body->shape; set(b.x,i.frame.x,s.thick()); set(b.y,i.frame.y,s.part(90)*50); set(b.z,i.frame.z,2*std::tan(f.camera.fovY*.5)/f.height); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
        std::copy(soil_,soil_+3,b.soil); std::copy(rock_,rock_+3,b.rock); b.rock[3]=float(int(s.rock())); b.soil[3]=float(s.deep()); std::memcpy(b.clip,clip.m,sizeof b.clip); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.index); dev.drawIndexed(m.count,0);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; std::function<void(int, std::vector<planet::Grove>)> wood_; bool lean_=false, stale_=false; int body_=-1; double radius_=1, share_=1; planet::IslePlace place_; planet::IsleFrame axis_; Vec middle_; float soil_[3]{}, rock_[3]{}; std::string error_;
    std::optional<planet::IsleLand> land_; std::map<std::array<int,3>,std::unique_ptr<Body>> book_; std::unordered_map<std::uint64_t,Cell> cells_; std::vector<planet::Stand> fixed_; std::unordered_map<std::uint64_t,std::size_t> where_;
    std::map<std::pair<std::uint64_t,std::uint64_t>,Rope> ropes_; std::vector<std::uint64_t> planted_; Vec asked_, stood_; double far_=0, planting_=0;
    std::vector<One> one_; std::vector<Drawn> draw_; std::vector<Want> needs_; CastLog log_;
    gfx::ShaderHandle shader_, cast_, water_, mist_, bow_; gfx::PipelineHandle pipe_, castPipe_, waterPipe_, mistPipe_, bowPipe_;

    // iX.w: thickness, iSoil.w: metres from the edge down to the end, iRock.w: which rock (planet::Rock), iY.w: a number of its own, iZ.w: size of a dot at one metre, iAt.w: metres of a scene unit.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 iX, iY, iZ, iAt, iSoil, iRock; mat4 iClip; };
vec3 scene(vec3 p){ return iAt.xyz+iX.xyz*p.x+iY.xyz*p.y+iZ.xyz*p.z; }
)";
    // Noise of a lattice of whole numbers and its slope: xyz the slope, w the value -1..1.
    static constexpr const char* kNoise=R"(
float knot(ivec3 c){ uvec3 q=uvec3(c)*uvec3(1597334673u,3812015801u,2798796415u); uint h=(q.x^q.y^q.z)*1597334673u; h^=h>>15; h*=2246822519u; h^=h>>13; return float(h>>8)*1.1920929e-7-1.; }
vec4 knots(vec3 p){ vec3 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec3 c=ivec3(i);
  float a=knot(c), b=knot(c+ivec3(1,0,0)), e=knot(c+ivec3(0,1,0)), g=knot(c+ivec3(1,1,0)), h=knot(c+ivec3(0,0,1)), l=knot(c+ivec3(1,0,1)), m=knot(c+ivec3(0,1,1)), n=knot(c+1);
  float k1=b-a, k2=e-a, k3=h-a, k4=a-b-e+g, k5=a-e-h+m, k6=a-b-h+l, k7=-a+b+e-g+h-l-m+n;
  return vec4(d*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y),a+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z); }
// A creeper: leaves on both sides of a stem, thinner to the end. q: across -1..1, down 0..1; n: its number.
float leaves(vec2 q,float n,float tall){ float row=q.y*tall*2.6+n*40., k=floor(row), f=row-k, s=knot(ivec3(int(k),int(n*255.),1)), t=knot(ivec3(int(k),int(n*255.),2)); float x=q.x-s*.45; vec2 e=vec2(x/(.42+.18*t),(f-.5)/.62); return max(1.-dot(e,e),.6-abs(q.x)*9.)*smoothstep(1.,.92,q.y); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_look; out vec4 v_leaf;
void main(){ v_leaf=vec4(a_n.w>127.5?a_n.w/127.-256./127.:a_n.w/127.,a_look.w*255.,a_look.y,0.); gl_Position=iClip*vec4(scene(a_at),1.); }
)";
    static constexpr const char* kCastFragment="in vec4 v_leaf;\nvoid main(){ if(v_leaf.y>.5&&v_leaf.y<254.&&leaves(vec2(v_leaf.x,(v_leaf.y-1.)/252.),v_leaf.z,14.)<0.) discard; }\n";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_look;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec3 v_look; out vec4 v_leaf;
void main(){ vec3 s=scene(a_at), n=a_n.xyz/127.; n-=step(vec3(1.004),n)*(256./127.);
  if(a_look.w>.998) s=scene(a_at+n*max(length(s)*iAt.w*iZ.w*.55-a_look.y*2.,0.));      // a creeper is never thinner than a dot
  float dist=length(s)*iAt.w; vec3 up=normalize(iAt.xyz*iAt.w+aEye.xyz);
  v_pos=s; v_own=a_at; v_n=n; v_look=a_look.xyz; v_leaf=vec4(a_n.w>127.5?a_n.w/127.-256./127.:a_n.w/127.,a_look.w*255.,a_look.y,0.);
  float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(s*iAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(s),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec3 v_look; in vec4 v_leaf;
layout(location=0) out vec4 o_color;
vec3 toScene(vec3 n){ return normalize(iX.xyz*n.x+iY.xyz*n.y+iZ.xyz*n.z); }
void main(){
  float foot=length(v_pos)*iAt.w*iZ.w; vec3 n=normalize(v_n), p=v_own+iY.w*vec3(3.1,1.7,2.3); vec3 up=normalize(iAt.xyz*iAt.w+aEye.xyz), v=-normalize(v_pos); float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), dark=1.8*lifeDark(mu); bool leaf=v_leaf.y>.5&&v_leaf.y<254., root=v_leaf.y>=254.;
  if(leaf){ vec2 q=vec2(v_leaf.x,(v_leaf.y-1.)/252.); float a=leaves(q,v_leaf.z,14.); if(a<0.&&foot<.25) discard; if(foot>=.25&&fract(dot(floor(gl_FragCoord.xy),vec2(.7548,.5698)))>.55*smoothstep(1.4,.3,foot)) discard;
    vec3 N=toScene(n+vec3(0.,.35,0.)); float nl=dot(N,aTo.xyz), s=sunShade(v_pos,N); vec3 b=mix(vec3(.030,.072,.014),vec3(.075,.105,.022),fract(v_leaf.z*7.3))*(.65+.5*clamp(a,0.,1.));
    vec3 c=b*(v_sun*day*s*(max(nl,0.)*.8+.35*max(-dot(v,aTo.xyz),0.)+.10)+v_sky*(.55+.45*v_look.x)); if(dark>0.) c+=dark*(lifeTone(.10+.6*fract(v_leaf.z*13.7))*smoothstep(.55,1.,q.y+.35*knot(ivec3(int(q.y*40.),int(v_leaf.z*255.),5)))*.30+b*lifeTone(.35)*.7);
    if(aTorch.x>0.) c+=b*torchOn(v_pos,N,N,iAt.w); o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); return; }
  if(root){ vec3 N=toScene(n); float nl=dot(N,aTo.xyz), s=sunShade(v_pos,N), k=knots(p*vec3(1.3,.5,1.3)).w; vec3 b=mix(vec3(.085,.062,.040),vec3(.050,.075,.022),smoothstep(-.25,.35,k+.35*n.y)); vec3 c=b*(v_sun*day*s*(max(nl,0.)*.9+.05)+v_sky*(.55+.35*dot(N,up))*(.4+.6*v_look.x)); if(dark>0.) c+=dark*lifeTone(.25+.3*k)*smoothstep(.2,.6,k)*.10; if(aTorch.x>0.) c+=b*torchOn(v_pos,N,N,iAt.w); o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); return; }
  // Relief finer than the mesh, down to what a dot shows; beds lie flat, cracks stand.
  vec3 g=vec3(0.); float grain=0., l=max(iX.w*.055,1.6), steep=1.-smoothstep(.45,.80,n.y);
  for(int i=0;i<SIZES;i++,l*=.41){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec3 s=i%2==0?vec3(1.,.38,1.):vec3(.72,1.55,.72); vec4 k=knots(p*s/l+float(i)*17.); g+=k.xyz*s*(.30*w); grain+=k.w*w*(i==0?.45:.28); }
  float bedAt=p.y+3.*knots(p/27.).w; float bed=knots(vec3(.3,bedAt/(iX.w*.045+1.5),.8)).w*.6+knots(vec3(.3,bedAt/1.9,5.8)).w*.4*smoothstep(1.2,.3,foot);
  vec3 m=n; n=normalize(n-(g-n*dot(g,n))*mix(.55,.85,steep)); float wide=knots(p/(iX.w*.28+6.)).w, mid=knots(p/9.).w, fine=foot<.8?knots(p/1.3).w:0.;
  vec3 stone=iRock.rgb*mix(vec3(1.),vec3(1.28,1.08,.86),smoothstep(-.4,.6,bed+.35*wide))*(.82+.30*bed+.34*grain), soil=iSoil.rgb*.55*(.8+.4*fine);
  // Water has run down the walls from above: dark streaks with green at their edges.
  float streak=smoothstep(.12,.62,knots(vec3(p.x,p.y*.07,p.z)/(iX.w*.03+1.6)).w+.25*wide)*steep*smoothstep(-iX.w*.9,0.,v_own.y); stone=mix(stone,stone*vec3(.46,.48,.44),streak*.75);
  // Moss on whatever looks up, and down the walls as far as the damp of the back reaches.
  float drape=smoothstep(-iX.w*(.22+.18*wide),iX.w*.02,v_own.y), moss=smoothstep(.30,.62,n.y*.75+m.y*.35+.28*mid+.20*fine+.10)*mix(.35,1.,drape); moss=max(moss,drape*smoothstep(.15,.65,.45*mid+.5*wide+.25*fine+.55*drape-.20)*.85); moss*=smoothstep(-.55,-.1,m.y);
  vec3 green=mix(vec3(.034,.066,.013),vec3(.082,.118,.026),clamp(.5+.6*mid+.4*fine,0.,1.)); if(iRock.w>.5){ float tall=clamp(-v_own.y/iSoil.w,0.,1.), hold=smoothstep(.05,.55,m.y*.8+.55*wide+.55*mid+.30*fine+.35*bed-.45*tall-(iRock.w>2.5?.36:-.16)); moss=max(moss,hold*.92*smoothstep(-.75,-.25,m.y)); if(iRock.w>2.5) stone=mix(stone,vec3(dot(stone,vec3(.4)))*vec3(1.75,1.66,1.46),.8); } float back=smoothstep(.55,.85,m.y); vec3 base=mix(mix(stone,soil,back*(1.-moss)*.8),green,moss); float wet=v_look.y*step(.2,m.y+.4); base=mix(base,base*.45,wet);
  vec3 N=toScene(n), F=toScene(m); float nl=dot(N,aTo.xyz), nv=clamp(dot(N,v),.02,1.), shade=dot(F,aTo.xyz)>-.05?sunShade(v_pos,F):0.; shade*=smoothstep(-.05,.10,dot(F,aTo.xyz)); float open=v_look.x*(.55+.45*v_look.z)*(1.-.35*smoothstep(.0,-.7,grain));
  // From below comes the light of the valley: a wood in the sun is a tenth as bright as it.
  vec3 under=vec3(.055,.085,.035)*(v_sun*max(mu,0.)*day+v_sky)*(1.-.35*smoothstep(-.2,.9,m.y)); float lift=dot(N,up);
  vec3 light=v_sun*max(nl,0.)*shade*day+v_sky*(.42+.58*lift*.5+.29)*mix(.35,1.,open)+under*(1.2-.8*lift);
  vec3 c=base*light; vec3 h=normalize(v+aTo.xyz); float rough=mix(.75,.35,max(wet,streak*.5)), a2=pow(rough,4.), nh=max(dot(N,h),0.), D=a2/(3.14159*pow(nh*nh*(a2-1.)+1.,2.)); c+=v_sun*3.14159*min(D,30.)*.04*max(nl,0.)*shade*day*(1.-moss)*.25/max(nv,.2);
  if(dark>0.){ // threads of light in the moss, as on the ground of the wood; the wet streaks shine faintly
    float t=abs(knots(p/2.1).w+.45*fine), net=smoothstep(max(.10,foot*.25),0.,t)*smoothstep(3.,.4,foot); vec3 tone=lifeTone(.30+.62*clamp(.5+wide,0.,1.)); c+=dark*(tone*moss*(.13*net+.012+.022*max(mid,0.))+tone*streak*.006+base*lifeTone(.35)*.07); }
  if(aTorch.x>0.) c+=base*torchOn(v_pos,N,F,iAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    // wUp.w: metres of a scene unit; wMisc: seconds, size of a dot at one metre, nothing, where the water leaves the edge; wLow: the ground under a puff along the upright from the eye, m.
    // bow(): the rainbow in drops, 41 to 42.7 degrees round the point the shadows run to; spray shows it where the sun reaches.
    static constexpr const char* kVeil=R"(layout(std140) uniform U0 { vec4 wUp, wMisc, wPath[32], wOwn[8], wLow[8]; };
vec3 bow(vec3 to){ float x=(acos(clamp(-dot(to,aTo.xyz),-1.,1.))-.7156)/.030; return x<-.3||x>1.4?vec3(0.):vec3(smoothstep(.45,.85,x)*smoothstep(1.35,1.,x),smoothstep(.15,.5,x)*smoothstep(.95,.6,x),smoothstep(-.25,.10,x)*smoothstep(.55,.25,x)); }
)";
    static constexpr const char* kWaterVertex=R"(
out vec3 v_pos; out vec4 v_q; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ int k=gl_VertexID/6, c=gl_VertexID%6; int far=(c==1||c==2||c==4)?1:0; float e=(c==2||c==4||c==5)?1.:-1.; int i=k+far; vec4 a=wPath[i]; vec3 way=normalize(wPath[min(i+1,31)].xyz-wPath[max(i-1,0)].xyz), side=normalize(cross(way,normalize(a.xyz)+wUp.xyz*1e-3)); if(float(i)<=wMisc.w) side=normalize(cross(way,wUp.xyz));
  vec3 s=a.xyz+side*e*a.w/wUp.w; v_pos=s; float run=0.; for(int j=0;j<i;j++) run+=length(wPath[j+1].xyz-wPath[j].xyz)*wUp.w; v_q=vec4(e,run,(float(i)-wMisc.w)/(31.-wMisc.w),a.w); vec3 up=normalize(s*wUp.w+aEye.xyz); float mu=dot(up,aTo.xyz);
  v_sun=airSunAt(max(length(s*wUp.w+aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu); v_sky=airSky(mu)*.31830989; airThrough(normalize(s),length(s)*wUp.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kWaterFragment=R"(
in vec3 v_pos; in vec4 v_q; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; layout(location=0) out vec4 o_color;
void main(){ float down=max(v_q.z,0.), x=v_q.x*v_q.w, t=wMisc.x, foot=length(v_pos)*wUp.w*wMisc.y; vec3 up=normalize(v_pos*wUp.w+aEye.xyz);
  float a=0.; if(v_q.z<0.){ a=smoothstep(1.,.7,abs(v_q.x)+.2*knots(vec3(x,v_q.y*.4,3.)).w)*.80; }
  else { float y=v_q.y-t*17.; // curtains that fall with the water; the thin ones come apart first
    float n=knots(vec3(x*.9,y*.10,1.)).w*.5+knots(vec3(x*2.6,y*.22,7.)).w*.32*smoothstep(1.,.2,foot)+knots(vec3(x*7.,y*.55,3.)).w*.22*smoothstep(.3,.05,foot), edge=1.-smoothstep(.25,1.,abs(v_q.x)*(1.+.35*n)); a=edge*clamp(.95-.95*down+(.55+.5*down)*n,0.,1.)*mix(1.,.30,down)*smoothstep(1.,.72,down); }
  if(a<.004) discard; float mu=dot(up,aTo.xyz), c=dot(normalize(v_pos),aTo.xyz), s=sunShade(v_pos,up); vec3 L=v_sun*s*(.62+.9*pow(max(c,0.),6.))+v_sky*.95+v_sun*s*bow(normalize(v_pos))*.45*smoothstep(.1,.5,down); float dark=1.8*lifeDark(mu); if(dark>0.) L+=dark*lifeTone(.22)*.030; if(aTorch.x>0.) L+=torchOn(v_pos,-normalize(v_pos),-normalize(v_pos),wUp.w);
  o_color=vec4(rtsEncodeScene((L*.86*v_left+v_haze)*a),a); }
)";
    // A strip round the point the shadows run to; wMisc: seconds, size of a dot, how far it stands, how strong it is.
    static constexpr const char* kBowVertex=R"(
out vec3 v_pos; out vec2 v_q; out vec3 v_sun;
void main(){ int k=gl_VertexID/6, c=gl_VertexID%6; float t=float(k+((c==1||c==2||c==4)?1:0))/96.*6.2831853, r=(c==2||c==4||c==5)?.765:.700; vec3 w=-aTo.xyz, x=normalize(cross(w,abs(w.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.))), y=cross(w,x);
  vec3 d=w*cos(r)+(x*cos(t)+y*sin(t))*sin(r); v_pos=d*wMisc.z/wUp.w; v_q=vec2(cos(t),sin(t)); float mu=dot(normalize(aEye.xyz),aTo.xyz); v_sun=airSunAt(max(length(aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu); gl_Position=u_viewProj*vec4(place(v_pos),1.); }
)";
    static constexpr const char* kBowFragment=R"(
in vec3 v_pos; in vec2 v_q; in vec3 v_sun; layout(location=0) out vec4 o_color;
void main(){ float n=knots(vec3(v_q*1.6,wMisc.x*.01)).w+.4*knots(vec3(v_q*4.1,3.+wMisc.x*.015)).w; o_color=vec4(rtsEncodeScene(v_sun*bow(normalize(v_pos))*(.16*aMist.w*wMisc.w*smoothstep(-.7,.5,n))),0.); }
)";
    static constexpr const char* kMistVertex=R"(
out vec3 v_pos; out vec4 v_q; flat out vec2 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ int k=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2((c==1||c==2||c==4)?1.:-1.,(c==2||c==4||c==5)?1.:-1.); vec4 a=wPath[k]; vec3 to=normalize(a.xyz), x=normalize(cross(to,wUp.xyz)), y=cross(x,to); vec3 s=a.xyz+(x*q.x*1.35+y*q.y*.8)*a.w/wUp.w; v_pos=s; float own=wOwn[k/4][k%4]; v_own=vec2(floor(own),fract(own));
  v_q=vec4(q,a.w,dot(s,wUp.xyz)*wUp.w-wLow[k/4][k%4]); vec3 up=normalize(s*wUp.w+aEye.xyz); float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(s*wUp.w+aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu); v_sky=airSky(mu)*.31830989; airThrough(to,length(a.xyz)*wUp.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kMistFragment=R"(
in vec3 v_pos; in vec4 v_q; flat in vec2 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; layout(location=0) out vec4 o_color;
void main(){ float r=length(v_q.xy); if(r>=1.) discard; vec3 p=vec3(v_q.xy*vec2(1.7,1.),v_own.x*3.7)+vec3(wMisc.x*.012,0.,wMisc.x*.02); float n=knots(p*1.6).w*.5+knots(p*3.7+4.).w*.3+knots(p*8.3+9.).w*.17+knots(p*17.+2.).w*.09;
  float a=smoothstep(0.,.75,1.-r+n*.75)*(1.-r*r)*v_own.y*1.55*clamp(.55+n,0.,1.); a*=smoothstep(0.,.7,length(v_pos)*wUp.w/v_q.z)*smoothstep(-20.,v_q.z*.35,v_q.w); a=min(a,.85); if(a<.004) discard;
  vec3 up=normalize(v_pos*wUp.w+aEye.xyz); float c=dot(normalize(v_pos),aTo.xyz), s=mix(sunShade(v_pos,up),.80,.92*smoothstep(120.,420.,v_q.z)), mu=dot(up,aTo.xyz); vec3 L=v_sun*s*(.55+.8*pow(max(c,0.),8.)+.18*(v_q.y+n))+v_sky*vec3(.78,.98,.96)*(.90+.1*v_q.y); float dark=1.8*lifeDark(mu); if(dark>0.) L+=dark*lifeTone(.18)*.012;
  o_color=vec4(rtsEncodeScene((L*.9*v_left+v_haze)*a),a); }
)";
};

} // namespace genesis::world
