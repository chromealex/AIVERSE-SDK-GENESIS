#pragma once
// A layer of the world viewer: islands that float over a valley and a wide land of floating mountains, pillars and arches round it, a fiction of one planet
// (docs/film-planets.md, Pandora). Bodies, streams and creepers come from planet/Isles.h by the workers, where they stand from planet/IsleLand.h; the wood on them is the forest's own (Forest::guests). Here they are drawn: rock with its beds and cracks, moss, the water that
// falls and turns to spray, the mist below. The camera goes round them.
#include "../planet/IsleLand.h"
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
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
        body_=body; radius_=radius; place_=p; std::copy(soil,soil+3,soil_); std::copy(rock,rock+3,rock_); axis_=planet::isleFrame(p,{},radius); middle_=planet::direction(p.lat,p.lon)*(radius+p.floor+700); land_.emplace(p,radius); fixed_.clear(); cells_.clear(); ropes_.clear(); planted_.clear(); laid_.clear(); stale_=true;
        int crowd=-1; for (const auto& i:planet::islesOver(p)) fixed_.push_back({i,planet::isleFrame(p,i,radius),i.up,crowd}); gather();
    }
    int body() const { return body_; }
    /// Metres over the mean level that most of the wide land stays under, its peaks and rocks; it goes down to 0 beyond the border.
    double crest(int body, Vec eye) const { if (body!=body_ || place_.wide<=0) return 0; const double off=planet::length(planet::normalize(eye)-planet::normalize(middle_))*radius_/(place_.wide*1000), t=std::clamp((1.6-off)/.6,0.,1.); return (place_.floor+3700)*t*t*(3-2*t); }
    const planet::IslePlace& place() const { return place_; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& [k,b]:book_) { for (const auto& m:b->mesh) n+=m.bytes; n+=b->hung.bytes; } for (const auto& [k,q]:ropes_) n+=q.mesh.bytes; return n; }
    /// The wood that is on the planet now: groves are laid out for it once all backs are known, and again after it was away.
    std::function<const planet::Wood*()> kinds;
    void replant() { planted_.clear(); laid_.clear(); stale_=true; }

    bool init(gfx::Device& dev) override {
        if (!sheets(dev)) return false;
        // Bare rock and what hangs from it have a shader each: one with a `discard` anywhere in it makes a video card work out every pixel of a rock behind another one.
        const std::string air=airGlsl(1), block=kBlock(), head=std::string(AIVERSE_GLSL_FRAME), v=head+kPlaceGlsl+air+block+kVertex, f=head+air+kShadowGlsl+block+(lean_ ? "#define SIZES 3\n" : "#define SIZES 6\n")+kNoise+kLit, green="#define GREEN\n";
        if (!make(dev,shader_,"isles",v,f+kFragment,3) || !make(dev,green_,"isles, green",green+v,f+kGreenFragment,3) || !make(dev,cast_,"isles, shadow",block+kCast,"void main(){}\n",1) || !make(dev,castGreen_,"isles, shadow of the green",green+block+kCast,std::string(kNoise)+kCastFragment,1)) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(planet::IslePoint); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="isles"; p.attrCount=3;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16};
        p.cull=gfx::CullMode::Back; pipe_=dev.createPipeline(p); p.cull=gfx::CullMode::None; p.shader=green_; p.label="isles, green"; greenPipe_=dev.createPipeline(p); p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="isles, shadow"; castPipe_=dev.createPipeline(p); p.shader=castGreen_; castGreenPipe_=dev.createPipeline(p);
        const std::string hard="#define SHADE_HARD\n", wv=head+kPlaceGlsl+air+kVeil+kWaterVertex, wf=hard+head+air+kShadowGlsl+kVeil+kNoise+kWaterFragment, mv=hard+head+kPlaceGlsl+air+kShadowGlsl+kVeil+kMistVertex, mf=head+air+kVeil+kMistFragment;
        if (!make(dev,water_,"isles, water",wv,wf,3) || !make(dev,mist_,"isles, mist",mv,mf,3) || !make(dev,bow_,"isles, rainbow",head+kPlaceGlsl+air+kVeil+kNoise+kBowVertex,head+air+kVeil+kBowFragment,3)) return false;
        gfx::PipelineDesc q; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.shader=water_; q.label="isles, water"; waterPipe_=dev.createPipeline(q); q.shader=mist_; q.label="isles, mist"; mistPipe_=dev.createPipeline(q); q.shader=bow_; q.label="isles, rainbow"; bowPipe_=dev.createPipeline(q);
        return pipe_.valid() && greenPipe_.valid() && castPipe_.valid() && castGreenPipe_.valid() && waterPipe_.valid() && mistPipe_.valid() && bowPipe_.valid();
    }

    void wants(std::vector<Want>& out) override { out.insert(out.end(),needs_.begin(),needs_.end()); needs_.clear(); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_) return;
        if (t.level>3) { const auto c=cells_.find(name(t)); if (c==cells_.end()) return; planet::IsleGround g; if (g.read(bytes,size)) { c->second.stands=land_->stands(t,g); c->second.low=float(*std::min_element(g.h.begin(),g.h.end())); } c->second.here=true; stale_=true; return; }
        if (t.face<0 || t.face>=planet::kIsleLevels) return; const auto k=book_.find({t.level,t.x,t.y}); if (k==book_.end()) return;
        auto& b=*k->second; auto& m=b.mesh[t.face+kOwn]; planet::IsleMesh q; if (!q.read(bytes,size) || q.index.empty()) { m.none=true; return; }
        if (t.face>1 || !b.carved || !m.count) fill(dev,m,q); if (t.face==2) { auto o=afar(q,b.step[kOwn+1]); fill(dev,b.mesh[kOwn+1],o); for (int l=kOwn;l>=0;--l) { o=afar(o,b.step[l]); fill(dev,b.mesh[l],o); } b.carved=true; fill(dev,b.hung,thinned(q)); b.bald=!b.hung.count; b.hungUsed=b.used[kOwn+1]; } if (t.face==0) { if (!b.carved) for (int l=0;l<kOwn;++l) fill(dev,b.mesh[l],afar(q,b.step[l])); b.roof=std::move(q.roof); b.ledge=std::move(q.ledge); for (auto& i:one_) if (i.body==&b) streams(i); planting_=std::min(planting_,0.); }
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        draw_.clear(); share_=1; needs_.clear(); if (planet::length(f.eye-middle_)>kSeen+place_.wide*1000*planet::IsleLand::kReach) return;
        cells(f); if (stale_) gather(); if (one_.empty()) return;
        const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; const double edge=pixel*std::max(f.height/900.,1.); int have=0, wanted=0, fine=0; auto& near=near_; near.clear();        // edge: a picture of more lines shows finer grain, not finer corners
        for (std::size_t k=0;k<one_.size();++k) { const auto& i=one_[k]; const double d=std::max(planet::length(i.frame.at-f.eye)-i.body->shape.reach(),1.); if (i.body->size/d<pixel*4 || d>kSeen) continue; near.push_back({k,d,0,f.needed(i.frame.at,i.body->size*.75)>=1}); }
        std::sort(near.begin(),near.end(),[](const Drawn& a, const Drawn& b) { return a.distance<b.distance; });
        for (auto& [k,b]:book_) { b->asked=0; b->fine=false; }
        for (auto& n:near) {
            // Each rock is as fine as its own distance asks for, whatever finer meshes of its form are there. The first kOwn meshes are made here, mesh[l] by the workers as level l-kOwn.
            auto& i=one_[n.isle]; auto& b=*i.body; const double off=n.distance+b.shape.reach()*.4; int level=0; for (int l=1;l<(lean_ ? kAll-1 : kAll);++l) if (b.step[l-1]/off/edge>(l<=kOwn ? lean_ ? 3. : 2.2 : lean_ ? 5. : l==kAll-1 ? 6. : 3.)) level=l;      // the finest only close by: the shader draws the same lumps
            if (level==kAll-1 && !b.fine) { if (fine>=3) level=kAll-2; else { b.fine=true; ++fine; } }
            int best=-1; for (int l=level;l<kAll && best<0;++l) if (b.mesh[l].count) best=l; for (int l=level-1;l>=0 && best<0;--l) if (b.mesh[l].count) best=l;
            for (const int l:{kOwn,std::max(level,kOwn)}) if (!(b.asked>>l&1)) { b.asked|=1u<<l; const bool there=b.mesh[l].count || b.mesh[l].none, counts=n.distance<16000 && n.seen && (l==kOwn || best<level); wanted+=counts; have+=counts && there; if (!there) needs_.push_back({body_,planet::isleTile(b.of,l-kOwn),(l>kOwn ? 1 : 4)*b.of.radius/(n.distance+100)*(n.seen ? 3 : 1)*(best>level ? .2 : 1)}); }
            if (level>kOwn && n.seen && !lean_ && !b.bald) { if (b.hung.count) b.hungUsed=f.seconds; else if (level==kOwn+1 && !(b.asked>>(kOwn+2)&1)) { b.asked|=1u<<(kOwn+2); if (!b.mesh[kOwn+2].none) needs_.push_back({body_,planet::isleTile(b.of,2),.5*b.of.radius/(n.distance+100)}); } }
            if (best>=0) { b.used[best]=f.seconds; n.level=best; draw_.push_back(n); } b.used[level]=f.seconds;
        }
        rows_.resize(draw_.size()); for (std::size_t k=0;k<draw_.size();++k) { const auto& i=one_[draw_[k].isle]; if (draw_[k].seen || draw_[k].distance<14000) rows_[k]=row(f,i); }
        for (auto& [k,b]:book_) for (int l=kOwn+1;l<kAll;++l) if (b->mesh[l].count && f.seconds-b->used[l]>Frame::kIdle) drop(dev,b->mesh[l]);
        for (auto& [k,b]:book_) if (b->hung.count && f.seconds-b->hungUsed>Frame::kIdle) drop(dev,b->hung);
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
        if (f.body!=body_ || draw_.empty() || f.column.moving) return; const auto& c=f.column; const bool all=c.half>1e299;
        // A mesh as fine as the map can show, rougher for a rock that nobody sees (a kept piece may be seen later), none whose shadow is less than a dot there. Leaves cast one where a dot is less than their curtain.
        const auto mesh=[&](const Body& b, const Drawn& d) { if (!all) for (int k=0;k<d.level;++k) if (b.mesh[k].count && b.step[k]<c.texel*(d.seen || c.pages ? 3.5 : 6)) return k; return d.level; };
        begin(); for (std::size_t k=0;k<draw_.size();++k) { const auto& d=draw_[k]; if (d.distance>=14000) break; const auto& i=one_[d.isle]; const double size=i.body->size*.7; if ((!all && size<c.texel*.75) || !c.meets(i.frame.at-f.eye,size)) continue; bring(*i.body,mesh(*i.body,d),k); }
        dev.setPipeline(castPipe_); lay(dev,f,false,f.sunClip); if (all || c.texel<1) { dev.setPipeline(castGreenPipe_); dev.setTexture(4,table_); lay(dev,f,true,f.sunClip); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        begin(); for (std::size_t k=0;k<draw_.size();++k) if (const auto& d=draw_[k]; d.seen) bring(*one_[d.isle].body,d.level,k);
        const auto use=[&](gfx::PipelineHandle p) { dev.setPipeline(p); sun_(); a->bind(dev,1); dev.setTexture(4,table_); };
        use(pipe_); lay(dev,f,false,{}); use(greenPipe_); lay(dev,f,true,{});
        for (const auto& [k,q]:ropes_) if (q.mesh.count) if (const auto* i=find(k.first); i && f.needed(i->frame.out(q.middle),q.reach)>=1) { Block b=head(f,*i->body,{}); b.row[0]=row(f,*i); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(q.mesh.points); dev.setIndexBuffer(q.mesh.index); dev.drawIndexed(q.mesh.count,0); }
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        Veil v{}; const auto up=f.toSceneAxis(axis_.y); v.up[0]=up.x; v.up[1]=up.y; v.up[2]=up.z; v.up[3]=float(f.unit); v.misc[0]=float(std::fmod(f.seconds,3600.)); v.misc[1]=float(2*std::tan(f.camera.fovY*.5)/f.height);
        const auto use=[&](gfx::PipelineHandle p, gfx::TextureHandle t) { dev.setPipeline(p); sun_(); a->bind(dev,1); dev.setTexture(4,t); }; use(waterPipe_,table_);
        for (auto d=draw_.rbegin();d!=draw_.rend();++d) { const auto& i=one_[d->isle]; if (d->distance>9000 || !d->seen) continue; for (const auto& s:i.stream) { for (int k=0;k<kPath;++k) { const auto q=f.toScene(i.frame.out({s.at[k][0],s.at[k][1],s.at[k][2]})); v.path[k]={q.x,q.y,q.z,s.at[k][3]}; } v.misc[3]=float(s.lip); dev.setUniforms(0,&v,sizeof v); dev.draw((kPath-1)*6); } }
        // Where many streams come apart the air is full of fine drops, and the bow stands whole; what is nearer than they are hides it.
        { int wet=0; for (const auto& d:draw_) { if (d.distance>7000) break; wet+=int(one_[d.isle].stream.size()); } v.misc[2]=2600; v.misc[3]=std::min(wet/10.f,1.f); if (wet>2 && !lean_) { use(bowPipe_,table_); dev.setUniforms(0,&v,sizeof v); dev.draw(kBow*6); } }
        // Mist under them and banks of it along the floor, far ones first.
        struct Puff { float4 at; float own, low; double d; }; double floor=place_.floor; std::vector<Puff> all; const auto puff=[&](Vec at, double r, double thick, double own) { const double d=planet::length(at-f.eye); if (d<14000+r && d>r*.15 && f.needed(at,r)>=1) { const double in=std::clamp((d/r-.15)/.35,0.,1.); thick*=in*in*(3-2*in);      // one the eye is in is thin all over: it goes
            const auto q=f.toScene(at); const auto g=f.toScene(planet::normalize(at)*(radius_+floor)); all.push_back({{q.x,q.y,q.z,float(r)},float(std::floor(own*997)+std::min(thick,.99)),float((g.x*up.x+g.y*up.y+g.z*up.z)*f.unit),d}); } };
        for (const auto& d:draw_) { if (d.distance>9000) break; const auto& i=one_[d.isle]; const auto& s=i.body->shape; floor=i.crowd<0 ? place_.floor : planet::length(i.frame.at)-radius_-i.room; if (s.rock()==planet::Rock::Arch) continue; const double a_=s.radius(); if (a_<(s.rock()==planet::Rock::Stack ? 26 : 60)) continue;
            if (s.rock()==planet::Rock::Stack) { puff(i.frame.out({0,-s.deep()*(.40+.12*s.part(40)),0}),a_*2.6,.26,s.part(70)); continue; }
            const double low=s.rock()==planet::Rock::Mount ? s.deep()*.75 : a_*1.25; for (int k=0;k<3;++k) { const double t=s.part(40+k)*2*planet::kPi, r=a_*(.25+.35*k*.5); puff(i.frame.out({std::cos(t)*r,-low-a_*.55*s.part(50+k),std::sin(t)*r}),a_*(.55+.35*s.part(60+k)),.30,s.part(70+k)); }
            for (const auto& s_:i.stream) for (int k=0;k<2;++k) { const auto& e=s_.at[kPath-1-k*2]; puff(i.frame.out({e[0],e[1]+e[3]*k,e[2]}),e[3]*(5.6-1.6*k),.30,s.part(80+k)); } }
        // Haze lies in the low ground under a crowd, wide and thin.
        for (const auto& [k,c]:cells_) if (c.here && c.off<14000) for (std::size_t n=0;n<c.stands.size();++n) if (const auto& s=c.stands[n]; s.room>0 && s.of.radius>=90 && (!n || c.stands[n-1].crowd!=s.crowd)) for (int e=0;e<2;++e) { const auto t=[&](std::uint32_t q) { return planet::bergPart(s.of.seed+std::uint32_t(k)+std::uint32_t(n),(q+7u*std::uint32_t(e))*0x9E3779B1u); }; floor=planet::length(s.frame.at)-radius_-s.room; puff(planet::normalize(s.frame.at+(s.frame.x*(t(1)-.5)+s.frame.z*(t(2)-.5))*s.of.radius*4.)*(radius_+floor+130+120*t(3)),620+s.of.radius*(.9+t(4)),.30,t(5)); }
        floor=place_.floor;
        for (int k=0;k<18;++k) { const auto r=[&](std::uint32_t s) { return planet::bergPart(place_.seed*7919u+std::uint32_t(k),s*0x9E3779B1u); }; puff(planet::normalize(axis_.y*radius_+axis_.x*((k+r(1)-9)*560)+axis_.z*((r(2)-.5)*1000))*(radius_+place_.floor+70+60*r(3)),260+190*r(4),.24,r(5)); }
        std::sort(all.begin(),all.end(),[](const Puff& p, const Puff& q) { return p.d>q.d; }); if (const std::size_t most=lean_ ? 60 : 150; all.size()>most) all.erase(all.begin(),all.end()-std::ptrdiff_t(most)); use(mistPipe_,fog_);
        for (std::size_t from=0;from<all.size();from+=kPath) { const std::size_t n=std::min(all.size()-from,std::size_t(kPath)); for (std::size_t k=0;k<n;++k) { v.path[k]=all[from+k].at; (&v.own[k/4].x)[k%4]=all[from+k].own; (&v.low[k/4].x)[k%4]=all[from+k].low; } dev.setUniforms(0,&v,sizeof v); dev.draw(std::uint32_t(n*24)); }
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
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; draw_.clear(); needs_.clear(); empty(dev); cells_.clear(); laid_.clear(); stale_=true; }
    void shutdown(gfx::Device& dev) override {
        empty(dev);
        for (auto* p:{&pipe_,&greenPipe_,&castPipe_,&castGreenPipe_,&waterPipe_,&mistPipe_,&bowPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* t:{&table_,&fog_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; }
        for (auto* s:{&shader_,&green_,&cast_,&castGreen_,&water_,&mist_,&bow_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
    }

private:
    using float4=aiverse::render::float4;
    static constexpr int kPath=32, kBow=96, kMany=32, kOwn=3, kAll=planet::kIsleLevels+kOwn;     // kMany: rocks of one form in one call; kOwn: meshes coarser than those of the workers
    struct Mesh { gfx::BufferHandle points, index; std::uint32_t count=0, rock=0; std::size_t bytes=0; bool none=false; };        // rock: of `count` the first are bare rock, after them comes what hangs
    struct Stream { std::array<std::array<float,4>,kPath> at; int lip=0; };      // places in the axes of the island and half the width; where it leaves the edge
    /// A form of rock and its meshes; many stand from one.
    struct Body { planet::Isle of; planet::IsleShape shape; double size=1; Mesh mesh[kAll]; double used[kAll]{}, step[kAll]{}; unsigned asked=0, stamp[kAll]{}; int batch[kAll]{}; bool fine=false; Mesh hung; double hungUsed=0; bool bald=false, carved=false;       // hung: thinned() of the second finest mesh; carved: the rougher ones are made of that one, which knows the ledges and cracks that a rough mesh of its own leaves out
        std::vector<float> roof, ledge; };
    struct One { Body* body=nullptr; planet::IsleFrame frame; double room=0; std::uint64_t name=0; int crowd=0; std::vector<Stream> stream; };
    struct Cell { planet::Tile tile; bool here=false; double off=0; float low=0; std::vector<planet::Stand> stands; };
    struct Rope { Mesh mesh; double used=0, reach=0; Vec middle; };
    struct Drawn { std::size_t isle; double distance; int level; bool seen; };
    struct Row { float at[4], x[4], y[4], z[4]; };
    struct Block { float form[4], soil[4], rock[4], more[4], clip[16]; Row row[kMany]; };
    struct Batch { const Body* body; int level; std::vector<std::uint32_t> of; };
    struct Veil { float up[4], misc[4]; float4 path[kPath], own[kPath/4], low[kPath/4]; };

    bool make(gfx::Device& dev, gfx::ShaderHandle& s, const char* label, const std::string& v, const std::string& f, int blocks) {
        gfx::ShaderDesc d; d.uniformSlots=blocks; d.textureSlots=5; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label=label; s=dev.createShader(d); if (!s.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return s.valid();
    }
    static void drop(gfx::Device& dev, Mesh& m) { for (auto* b:{&m.points,&m.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } m.count=m.rock=0; m.bytes=0; }
    static std::uint64_t name(const planet::Tile& t) { return ((std::uint64_t(t.face)<<28|std::uint64_t(t.x))<<28)|std::uint64_t(t.y); }
    static void fill(gfx::Device& dev, Mesh& m, const planet::IsleMesh& q) {
        drop(dev,m); if (q.index.empty()) return; gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.points.size()*sizeof(planet::IslePoint); b.data=q.points.data(); b.label="isles"; m.points=dev.createBuffer(b); m.bytes=b.size;
        b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index=dev.createBuffer(b); m.bytes+=b.size; m.count=std::uint32_t(q.index.size());
        std::size_t low=0, high=q.index.size()/3; while (low<high) { const auto k=(low+high)/2; if (q.points[q.index[k*3]].look[3]) high=k; else low=k+1; } m.rock=std::uint32_t(low*3);
    }
    /// A rougher mesh of a rock: corners that share a cube of `wide` metres become one. What hangs is left out.
    static planet::IsleMesh afar(const planet::IsleMesh& q, double wide) {
        planet::IsleMesh o; float low[3]={1e9f,1e9f,1e9f}, high[3]={-1e9f,-1e9f,-1e9f}; for (const auto& p:q.points) if (!p.look[3]) for (int e=0;e<3;++e) { low[e]=std::min(low[e],p.place[e]); high[e]=std::max(high[e],p.place[e]); } if (low[0]>high[0]) return o;
        const float k=float(1/wide); std::size_t side[3]; for (int e=0;e<3;++e) side[e]=std::size_t((high[e]-low[e])*k)+1; if (side[0]*side[1]*side[2]>20000000) return o; constexpr std::uint32_t none=~0u;
        std::vector<std::uint32_t> cube(side[0]*side[1]*side[2],none), to(q.points.size(),none); std::vector<std::array<float,10>> sum;
        for (std::size_t i=0;i<q.points.size();++i) { const auto& p=q.points[i]; if (p.look[3]) continue; std::size_t c=0; for (int e=0;e<3;++e) c=c*side[e]+std::min(std::size_t((p.place[e]-low[e])*k),side[e]-1); auto& at=cube[c]; if (at==none) { at=std::uint32_t(sum.size()); sum.push_back({}); } to[i]=at; auto& s=sum[at]; for (std::size_t e=0;e<3;++e) { s[e]+=p.place[e]; s[3+e]+=p.normal[e]; s[6+e]+=p.look[e]; } s[9]+=1; }
        o.points.reserve(sum.size()); for (const auto& s:sum) { planet::IslePoint p{}; const float l=std::max(std::sqrt(s[3]*s[3]+s[4]*s[4]+s[5]*s[5]),1e-3f); for (std::size_t e=0;e<3;++e) { p.place[e]=s[e]/s[9]; p.normal[e]=std::int8_t(s[3+e]/l*127); p.look[e]=std::uint8_t(s[6+e]/s[9]); } o.points.push_back(p); }
        for (std::size_t i=0;i+2<q.index.size();i+=3) { const auto a=to[q.index[i]], b=to[q.index[i+1]], c=to[q.index[i+2]]; if (a!=none && a!=b && b!=c && c!=a) o.index.insert(o.index.end(),{a,b,c}); } return o;
    }
    /// What hangs from a rock a little too far for the mesh that brings it: every second of its strips on the rougher rock.
    static planet::IsleMesh thinned(const planet::IsleMesh& q) {
        planet::IsleMesh o; constexpr std::uint32_t none=~0u; std::vector<std::uint32_t> to(q.points.size(),none); std::size_t n=0; std::uint32_t end=0; bool take=false;
        for (std::size_t i=0;i+2<q.index.size();i+=3) { if (!q.points[q.index[i]].look[3]) continue; const auto low=std::min({q.index[i],q.index[i+1],q.index[i+2]}), high=std::max({q.index[i],q.index[i+1],q.index[i+2]}); if (low>=end) take=n++%4<2; end=std::max(end,high+1); if (!take) continue;      // a strip shares no corner with the next, two of them stand crosswise
            for (int e=0;e<3;++e) { auto& k=to[q.index[i+std::size_t(e)]]; if (k==none) { k=std::uint32_t(o.points.size()); o.points.push_back(q.points[q.index[i+std::size_t(e)]]); } o.index.push_back(k); } }
        return o;
    }
    /// Two small sheets in the place of sums. table: numbers of the lattice by its corners, four of a square in each dot. fog: noise that repeats, r wide, g fine.
    bool sheets(gfx::Device& dev) {
        const auto luck=[](int x, int y, std::uint32_t s) { std::uint32_t h=(std::uint32_t(x)*1597334673u^std::uint32_t(y)*3812015801u^s*2798796415u)*1597334673u; h^=h>>15; h*=2246822519u; h^=h>>13; return h; };
        std::vector<std::uint8_t> b(256*256*4); for (int y=0;y<256;++y) for (int x=0;x<256;++x) for (int k=0;k<4;++k) b[std::size_t((y*256+x)*4+k)]=std::uint8_t(luck((x+(k&1))&255,(y+(k>>1))&255,1)>>24);
        gfx::TextureDesc t; t.width=t.height=256; t.filter=gfx::Filter::Nearest; t.repeat=true; t.data=b.data(); t.label="isles, numbers"; table_=dev.createTexture(t);
        const int side=lean_ ? 256 : 512; std::vector<float> n(std::size_t(side*side*2)); const auto add=[&](int cells, int to, float k) {
            const auto at=[&](int x, int y) { return float(luck(x%cells,y%cells,std::uint32_t(cells)+7)>>8)*1.1920929e-7f-1; }; const auto ease=[](float f) { return f*f*f*(f*(f*6-15)+10); };
            for (int y=0;y<side;++y) { const float v=float(y)*float(cells)/float(side); const int j=int(v); const float w=ease(v-float(j)); for (int x=0;x<side;++x) { const float u=float(x)*float(cells)/float(side); const int i=int(u); const float q=ease(u-float(i)); n[std::size_t((y*side+x)*2+to)]+=k*std::lerp(std::lerp(at(i,j),at(i+1,j),q),std::lerp(at(i,j+1),at(i+1,j+1),q),w); } } };
        add(8,0,.625f); add(18,0,.375f); add(42,1,.654f); add(86,1,.346f); b.assign(std::size_t(side*side*4),255); for (std::size_t i=0;i<n.size();++i) b[i/2*4+i%2]=std::uint8_t(std::clamp(n[i]*127.5f+128,0.f,255.f));
        t.width=t.height=side; t.filter=gfx::Filter::Linear; t.mipmaps=true; t.data=b.data(); t.label="isles, mist"; fog_=dev.createTexture(t); if (!table_.valid() || !fog_.valid()) error_="isles: no room for the noise"; return table_.valid() && fog_.valid();
    }
    void empty(gfx::Device& dev) { for (auto& [k,b]:book_) { for (auto& m:b->mesh) drop(dev,m); drop(dev,b->hung); } for (auto& [k,q]:ropes_) drop(dev,q.mesh); ropes_.clear(); }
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
            const auto t=planet::isleTile(s.of,0); auto& b=book_[{t.level,t.x,t.y}]; if (!b) { b=std::make_unique<Body>(Body{s.of,planet::IsleShape(s.of.seed,t.y/16.,s.of.rock)}); b->size=std::max({b->shape.length(),(b->shape.top()-b->shape.bottom())*1.1}); if (s.of.rock==planet::Rock::Mount) b->size=std::max(b->size,-b->shape.bottom()*1.4); if (s.of.rock==planet::Rock::Stack) b->size=-b->shape.bottom()*1.4; for (int l=kOwn;l<kAll;++l) b->step[l]=planet::isleStep(b->shape,l-kOwn); b->step[0]=b->step[kOwn]*6; b->step[1]=b->step[kOwn]*2.8; b->step[2]=b->step[kOwn]*1.6; }
            where_[name]=one_.size(); One o; o.body=b.get(); o.frame=s.frame; o.room=s.room; o.name=name; o.crowd=s.crowd; streams(o); one_.push_back(std::move(o)); };
        for (std::size_t i=0;i<fixed_.size();++i) add(fixed_[i],i+1); for (const auto& [k,c]:cells_) for (std::size_t i=0;i<c.stands.size();++i) add(c.stands[i],(k*0x9E3779B97F4A7C15ull>>12<<10)+i+1000); planting_=0;
    }
    /// The wood of the rocks near the eye. Groves that stay are the forest's to keep (Forest::guests).
    void plant(const Frame& f) {
        const double room=std::clamp((f.seconds-pictured_)*80,1.5,150.); pictured_=f.seconds;      // ms, a twelfth of a picture
        const auto* w=kinds ? kinds() : nullptr; if (!w || f.seconds<planting_ || (planet::length(f.eye-stood_)<500 && planting_>0)) return; stood_=f.eye; planting_=f.seconds+1.5;
        std::vector<const One*> of; std::size_t great=0; for (const auto& d:draw_) { const auto& i=one_[d.isle]; if (d.distance>(lean_ ? 3500 : 7000)+i.body->size*3) continue; if (i.body->roof.empty()) continue; if (++great>(lean_ ? 60u : 220u)) break; of.push_back(&i); }
        // Laying out the wood of one rock takes up to a few milliseconds, and while they load new ones come in every picture: each is laid out once and kept, a few in a picture, the nearest first.
        if (w!=laidFor_) { laid_.clear(); laidFor_=w; } const auto from=std::chrono::steady_clock::now(); bool all=true, any=false;
        for (const auto* i:of) if (!laid_.contains(i->name)) { if (any && std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count()>room) { all=false; break; } any=true; laid_.emplace(i->name,planet::isleGrove(i->body->shape,i->body->roof,i->body->ledge,i->frame,*w,{26,1,-1})); }
        if (!all) { planting_=0; share_=std::min(share_,.99); if (f.seconds<handed_+.7 && f.seconds>=handed_) return; }      // the forest gets them in few lists: each takes the place of the one before
        std::vector<planet::Grove> g; std::vector<std::uint64_t> now; for (const auto* i:of) if (const auto q=laid_.find(i->name); q!=laid_.end()) { now.push_back(i->name); if (!q->second.trees.empty()) g.push_back(q->second); }
        std::sort(now.begin(),now.end()); if (now==planted_) return; planted_=std::move(now); handed_=f.seconds; wood_(body_,std::move(g));
        if (laid_.size()>of.size()+300) { std::erase_if(laid_,[&](const auto& q) { return !std::binary_search(planted_.begin(),planted_.end(),q.first); }); }
    }
    /// Creepers between neighbours of one crowd near the eye, one pair in a frame.
    void creep(gfx::Device& dev, const Frame& f) {
        if (f.seconds<creeping_ && creeping_<f.seconds+1) return; bool made=false; const double reach=lean_ ? 1500 : 3500; std::vector<std::size_t> close; for (const auto& d:draw_) { if (d.distance>reach || close.size()>70) break; if (one_[d.isle].body->shape.rock()!=planet::Rock::Arch) close.push_back(d.isle); }
        for (std::size_t i=0;i<close.size();++i) for (std::size_t j=i+1;j<close.size();++j) {
            const auto *a=&one_[close[i]], *b=&one_[close[j]]; if (a->crowd!=b->crowd) continue; if (a->name>b->name) std::swap(a,b); const auto &p=a->body->shape, &q=b->body->shape; const Vec to=a->frame.in(b->frame.at); const double small=std::min(p.radius(),q.radius()); if (std::hypot(to.x,to.z)-p.radius()-q.radius()>small*2+90 || std::fabs(to.y)>small*2.5+80) continue;
            const auto k=std::make_pair(a->name,b->name); auto r=ropes_.find(k); if (r==ropes_.end()) { if (made) continue; made=true; r=ropes_.emplace(k,Rope{}).first; const auto m=planet::isleRopes(p,a->frame,q,b->frame,std::uint32_t(a->name*31+b->name)); fill(dev,r->second.mesh,m); r->second.middle=to*.5; for (const auto& v:m.points) r->second.reach=std::max(r->second.reach,planet::length(Vec{v.place[0],v.place[1],v.place[2]}-to*.5)); } r->second.used=f.seconds; }
        for (auto i=ropes_.begin();i!=ropes_.end();) if (f.seconds-i->second.used>Frame::kIdle*2) { drop(dev,i->second.mesh); i=ropes_.erase(i); } else ++i;
        creeping_=made ? 0 : f.seconds+.3;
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
    // Rocks of one form and level go to the card in one call: begin(), bring() each, lay(). The nearest come first, so that they hide what stands behind.
    void begin() { ++turn_; batches_=0; }
    void bring(Body& b, int l, std::size_t k) {
        if (b.stamp[l]!=turn_) { b.stamp[l]=turn_; b.batch[l]=int(batches_); if (batches_==batch_.size()) batch_.emplace_back(); auto& q=batch_[batches_++]; q.body=&b; q.level=l; q.of.clear(); }
        batch_[std::size_t(b.batch[l])].of.push_back(std::uint32_t(k));
    }
    Row row(const Frame& f, const One& i) const {
        Row r{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; const auto o=f.toScene(i.frame.at); r.at[0]=o.x; r.at[1]=o.y; r.at[2]=o.z; set(r.x,i.frame.x); set(r.y,i.frame.y); set(r.z,i.frame.z); return r;
    }
    /// A rougher mesh lacks lumps that a finer one has: the shader begins with them, so a rock keeps its face from far away.
    static double lump(const Body& b, int l) { const double most=b.shape.thick()*.33; double o=std::max(b.shape.thick()*.055,1.6); while (o<b.step[l]*(b.carved ? .75 : 1.4) && o/.41<=most) o/=.41; return o; }
    Block head(const Frame& f, const Body& of, const aiverse::render::mat4& clip) const {
        Block b{}; const auto& s=of.shape; b.form[0]=float(s.thick()); b.form[1]=float(s.part(90)*50); b.form[2]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.form[3]=float(f.unit);
        std::copy(soil_,soil_+3,b.soil); std::copy(rock_,rock_+3,b.rock); b.rock[3]=float(int(s.rock())); b.soil[3]=float(s.deep()); std::memcpy(b.clip,clip.m,sizeof b.clip); return b;
    }
    void lay(gfx::Device& dev, const Frame& f, bool green, const aiverse::render::mat4& clip) {
        for (std::size_t q=0;q<batches_;++q) {
            const auto& o=batch_[q]; const Mesh& m=green && o.level==kOwn+1 ? o.body->hung : o.body->mesh[o.level]; const std::uint32_t from=green ? m.rock : 0, n=green ? m.count-m.rock : m.rock; if (!n) continue; Block b=head(f,*o.body,clip); b.more[0]=float(lump(*o.body,o.level)); dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.index);
            for (std::size_t k=0;k<o.of.size();k+=kMany) { const std::size_t many=std::min(o.of.size()-k,std::size_t(kMany)); for (std::size_t e=0;e<many;++e) b.row[e]=rows_[o.of[k+e]]; dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(n,from,0,std::uint32_t(many)); }
        }
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; std::function<void(int, std::vector<planet::Grove>)> wood_; bool lean_=false, stale_=false; int body_=-1; double radius_=1, share_=1; planet::IslePlace place_; planet::IsleFrame axis_; Vec middle_; float soil_[3]{}, rock_[3]{}; std::string error_;
    std::optional<planet::IsleLand> land_; std::map<std::array<int,3>,std::unique_ptr<Body>> book_; std::unordered_map<std::uint64_t,Cell> cells_; std::vector<planet::Stand> fixed_; std::unordered_map<std::uint64_t,std::size_t> where_;
    std::map<std::pair<std::uint64_t,std::uint64_t>,Rope> ropes_; std::vector<std::uint64_t> planted_; std::unordered_map<std::uint64_t,planet::Grove> laid_; const planet::Wood* laidFor_=nullptr; double handed_=-1, pictured_=0; Vec asked_, stood_; double far_=0, planting_=0, creeping_=0;
    std::vector<One> one_; std::vector<Drawn> draw_, near_; std::vector<Row> rows_; std::vector<Batch> batch_; std::size_t batches_=0; unsigned turn_=0; std::vector<Want> needs_; CastLog log_;
    gfx::TextureHandle table_, fog_; gfx::ShaderHandle shader_, green_, cast_, castGreen_, water_, mist_, bow_; gfx::PipelineHandle pipe_, greenPipe_, castPipe_, castGreenPipe_, waterPipe_, mistPipe_, bowPipe_;

    // iForm: thickness, a number of its own, size of a dot at one metre, metres of a scene unit; iSoil.w: metres from the edge down to the end, iRock.w: which rock (planet::Rock); iMore.x: metres of the widest lumps that the mesh leaves to the shader; iRow: of each rock its place and axes.
    static std::string kBlock() { return "layout(std140) uniform U0 { vec4 iForm, iSoil, iRock, iMore; mat4 iClip; mat4 iRow["+std::to_string(kMany)+"]; };\n#define METRE iForm.w\n"; }
    // Noise of a lattice of whole numbers and its slope: xyz the slope, w the value -1..1. The numbers come from table_ and not from a sum: a rock looks a dozen times a pixel, at eight corners each.
    static constexpr const char* kNoise=R"(
uniform highp sampler2D tex4;
vec4 corners(ivec3 c){ return texelFetch(tex4,(c.xy+c.z*ivec2(37,149))&255,0)*2.-1.; }
float knot(ivec3 c){ return corners(c).x; }
vec4 knots(vec3 p){ vec3 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec3 c=ivec3(i); vec4 a=corners(c), b=corners(c+ivec3(0,0,1))-a, q=a+b*u.z;
  vec2 r=mix(q.xz,q.yw,u.x), s=mix(b.xz,b.yw,u.x), t=q.yw-q.xz; return vec4(d*vec3(mix(t.x,t.y,u.y),r.y-r.x,mix(s.x,s.y,u.y)),mix(r.x,r.y,u.y)); }
// A creeper: leaves on both sides of a stem, thinner to the end. q: across -1..1, down 0..1; n: its number.
float leaves(vec2 q,float n,float tall){ float row=q.y*tall*2.6+n*40., k=floor(row), f=row-k, s=knot(ivec3(int(k),int(n*255.),1)), t=knot(ivec3(int(k),int(n*255.),2)); float x=q.x-s*.45; vec2 e=vec2(x/(.42+.18*t),(f-.5)/.62); return max(1.-dot(e,e),.6-abs(q.x)*9.)*smoothstep(1.,.92,q.y); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_look;
#ifdef GREEN
out vec4 v_leaf;
#endif
void main(){ mat4 m=iRow[gl_InstanceID]; gl_Position=iClip*vec4(m[0].xyz+mat3(m[1].xyz,m[2].xyz,m[3].xyz)*a_at,1.);
#ifdef GREEN
  v_leaf=vec4(a_n.w>127.5?a_n.w/127.-256./127.:a_n.w/127.,a_look.w*255.,a_look.y,0.);
#endif
}
)";
    static constexpr const char* kCastFragment="in vec4 v_leaf;\nvoid main(){ if(v_leaf.y<254.&&leaves(vec2(v_leaf.x,(v_leaf.y-1.)/252.),v_leaf.z,14.)<0.) discard; }\n";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_look;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec3 v_look; flat out mat3 v_turn;
#ifdef GREEN
out vec4 v_leaf;
#endif
void main(){ mat4 m=iRow[gl_InstanceID]; mat3 turn=mat3(m[1].xyz,m[2].xyz,m[3].xyz); vec3 s=m[0].xyz+turn*a_at, n=a_n.xyz/127.; n-=step(vec3(1.004),n)*(256./127.);
#ifdef GREEN
  if(a_look.w>.998) s=m[0].xyz+turn*(a_at+n*max(length(s)*METRE*iForm.z*.55-a_look.y*2.,0.));      // a creeper is never thinner than a dot
  v_leaf=vec4(a_n.w>127.5?a_n.w/127.-256./127.:a_n.w/127.,a_look.w*255.,a_look.y,0.);
#endif
  float dist=length(s)*METRE; vec3 up=normalize(m[0].xyz*METRE+aEye.xyz); v_pos=s; v_own=a_at; v_n=n; v_look=a_look.xyz; v_turn=turn*METRE;
  float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(s*METRE+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(s),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // What both fragment shaders begin with.
    static constexpr const char* kLit=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec3 v_look; flat in mat3 v_turn;
layout(location=0) out vec4 o_color;
vec3 toScene(vec3 n){ return normalize(v_turn*n); }
)";
    static constexpr const char* kGreenFragment=R"(
in vec4 v_leaf;
void main(){
  float foot=length(v_pos)*METRE*iForm.z; vec3 n=normalize(v_n), up=normalize(v_pos*METRE+aEye.xyz), v=-normalize(v_pos); float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), dark=1.8*lifeDark(mu);
  if(v_leaf.y<254.){ vec2 q=vec2(v_leaf.x,(v_leaf.y-1.)/252.); float a=leaves(q,v_leaf.z,14.); if(a<0.&&foot<.25) discard; if(foot>=.25&&fract(dot(floor(gl_FragCoord.xy),vec2(.7548,.5698)))>.55*smoothstep(1.4,.3,foot)) discard;
    vec3 N=toScene(n+vec3(0.,.35,0.)); float nl=dot(N,aTo.xyz), s=sunShade(v_pos,N); vec3 b=mix(vec3(.030,.072,.014),vec3(.075,.105,.022),fract(v_leaf.z*7.3))*(.65+.5*clamp(a,0.,1.));
    vec3 c=b*(v_sun*day*s*(max(nl,0.)*.8+.35*max(-dot(v,aTo.xyz),0.)+.10)+v_sky*(.55+.45*v_look.x)); if(dark>0.) c+=dark*(lifeTone(.10+.6*fract(v_leaf.z*13.7))*smoothstep(.55,1.,q.y+.35*knot(ivec3(int(q.y*40.),int(v_leaf.z*255.),5)))*.30+b*lifeTone(.35)*.7);
    if(aTorch.x>0.) c+=b*torchOn(v_pos,N,N,METRE); o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); return; }
  vec3 N=toScene(n); float nl=dot(N,aTo.xyz), s=sunShade(v_pos,N), k=knots((v_own+iForm.y*vec3(3.1,1.7,2.3))*vec3(1.3,.5,1.3)).w; vec3 b=mix(vec3(.085,.062,.040),vec3(.050,.075,.022),smoothstep(-.25,.35,k+.35*n.y)); vec3 c=b*(v_sun*day*s*(max(nl,0.)*.9+.05)+v_sky*(.55+.35*dot(N,up))*(.4+.6*v_look.x)); if(dark>0.) c+=dark*lifeTone(.25+.3*k)*smoothstep(.2,.6,k)*.10; if(aTorch.x>0.) c+=b*torchOn(v_pos,N,N,METRE); o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    static constexpr const char* kFragment=R"(
void main(){
  float foot=length(v_pos)*METRE*iForm.z; vec3 n=normalize(v_n), p=v_own+iForm.y*vec3(3.1,1.7,2.3); vec3 up=normalize(v_pos*METRE+aEye.xyz), v=-normalize(v_pos); float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), dark=1.8*lifeDark(mu);
  // Relief finer than the mesh, down to what a dot shows; beds lie flat, cracks stand.
  vec3 g=vec3(0.); float grain=0., l=iMore.x, steep=1.-smoothstep(.45,.80,n.y);
  for(int i=0;i<SIZES;i++,l*=.41){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec3 s=i%2==0?vec3(1.,.38,1.):vec3(.72,1.55,.72); vec4 k=knots(p*s/l+float(i)*17.); g+=k.xyz*s*(.30*w); grain+=k.w*w*(i==0?.45:.28); }
  float bedAt=p.y+(foot<25.?3.*knots(p/27.).w:0.); float bed=knots(vec3(.3,bedAt/(iForm.x*.045+1.5),.8)).w*.5+(foot<1.2?knots(vec3(.3,bedAt/1.9,5.8)).w*.4*smoothstep(1.2,.3,foot):0.);
  vec3 m=n; n=normalize(n-(g-n*dot(g,n))*mix(.55,.85,steep)); float wide=knots(p/(iForm.x*.28+6.)).w, mid=foot<14.?knots(p/9.).w*smoothstep(14.,6.,foot):0., fine=foot<.8?knots(p/1.3).w:0.;
  vec3 stone=iRock.rgb*mix(vec3(1.),vec3(1.28,1.08,.86),smoothstep(-.4,.6,bed+.35*wide))*(.82+.30*bed+.34*grain), soil=iSoil.rgb*.55*(.8+.4*fine);
  // Water has run down the walls from above: dark streaks with green at their edges.
  float streak=steep*smoothstep(-iForm.x*.9,0.,v_own.y); if(streak>0.) streak*=smoothstep(.12,.62,knots(vec3(p.x,p.y*.07,p.z)/(iForm.x*.03+1.6)).w+.25*wide); stone=mix(stone,stone*vec3(.46,.48,.44),streak*.75);
  // Moss on whatever looks up, and down the walls as far as the damp of the back reaches.
  float drape=smoothstep(-iForm.x*(.22+.18*wide),iForm.x*.02,v_own.y), moss=smoothstep(.30,.62,n.y*.75+m.y*.35+.28*mid+.20*fine+.10)*mix(.35,1.,drape); moss=max(moss,drape*smoothstep(.15,.65,.45*mid+.5*wide+.25*fine+.55*drape-.20)*.85); moss*=smoothstep(-.55,-.1,m.y);
  vec3 green=mix(vec3(.034,.066,.013),vec3(.082,.118,.026),clamp(.5+.6*mid+.4*fine,0.,1.)); if(iRock.w>.5){ float tall=clamp(-v_own.y/iSoil.w,0.,1.), hold=smoothstep(.05,.55,m.y*.8+.55*wide+.55*mid+.30*fine+.35*bed-.35*tall-(iRock.w>2.5?.22:-.46)); moss=max(moss,hold*.94*smoothstep(-.98,-.45,m.y)); if(iRock.w>2.5) stone=mix(stone,vec3(dot(stone,vec3(.4)))*vec3(1.75,1.66,1.46),.8); } { float tuft=clamp(.5+.9*knots(p/(.9+foot*2.)).w+.5*mid,0.,1.), hole=smoothstep(.0,.45,tuft); green=mix(green*vec3(.30,.38,.30),mix(green,vec3(.120,.150,.034),tuft*tuft*.55),hole); }      // it is leaves, not paint: dark between, light on their tips
  float back=smoothstep(.55,.85,m.y); vec3 base=mix(mix(stone,soil,back*(1.-moss)*.8),green,moss); float wet=v_look.y*step(.2,m.y+.4); base=mix(base,base*.45,wet);
  vec3 N=toScene(n), F=toScene(m); float nl=dot(N,aTo.xyz), nv=clamp(dot(N,v),.02,1.), shade=dot(F,aTo.xyz)>-.05?sunShade(v_pos,F):0.; shade*=smoothstep(-.05,.10,dot(F,aTo.xyz)); float open=v_look.x*(.55+.45*v_look.z)*(1.-.35*smoothstep(.0,-.7,grain));
  // From below comes the light of the valley: a wood in the sun is a tenth as bright as it.
  vec3 under=vec3(.055,.085,.035)*(v_sun*max(mu,0.)*day+v_sky)*(1.-.35*smoothstep(-.2,.9,m.y)); float lift=dot(N,up);
  vec3 light=v_sun*max(nl,0.)*shade*day+v_sky*(.42+.58*lift*.5+.29)*mix(.35,1.,open)+under*(1.2-.8*lift);
  vec3 c=base*light; vec3 h=normalize(v+aTo.xyz); float rough=mix(.75,.35,max(wet,streak*.5)), a2=pow(rough,4.), nh=max(dot(N,h),0.), D=a2/(3.14159*pow(nh*nh*(a2-1.)+1.,2.)); c+=v_sun*3.14159*min(D,30.)*.04*max(nl,0.)*shade*day*(1.-moss)*.25/max(nv,.2);
  if(dark>0.){ // threads of light in the moss, as on the ground of the wood; the wet streaks shine faintly
    float t=abs(knots(p/2.1).w+.45*fine), net=smoothstep(max(.10,foot*.25),0.,t)*smoothstep(3.,.4,foot); vec3 tone=lifeTone(.30+.62*clamp(.5+wide,0.,1.)); c+=dark*(tone*moss*(.13*net+.012+.022*max(mid,0.))+tone*streak*.006+base*lifeTone(.35)*.07); }
  if(aTorch.x>0.) c+=base*torchOn(v_pos,N,F,METRE);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    // wUp.w: metres of a scene unit; wMisc: seconds, size of a dot at one metre, nothing, where the water leaves the edge; wLow: the ground under a puff along the upright from the eye, m.
    // bow(): the rainbow in drops, 41 to 42.7 degrees round the point the shadows run to; spray shows it where the sun reaches.
    static constexpr const char* kVeil=R"(layout(std140) uniform U0 { vec4 wUp, wMisc, wPath[32], wOwn[8], wLow[8]; };
vec3 bow(vec3 to){ float x=(acos(clamp(-dot(to,aTo.xyz),-1.,1.))-.7156)/.030; vec3 q=(vec3(x)-vec3(1.02,.58,.14))/vec3(.27,.25,.25); return x<-.6||x>1.7?vec3(0.):exp(-q*q); }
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
    // A strip round the point the shadows run to; wMisc: seconds, size of a dot, how far it stands, how strong it is. Pale, and only as far as there is haze behind to show it: it fades out into the clear sky above and into the valley below.
    // No bow where a cloud keeps the sun off.
    static constexpr const char* kBowVertex=R"(
out vec3 v_pos; out vec3 v_sun;
void main(){ int k=gl_VertexID/6, c=gl_VertexID%6; float t=float(k+((c==1||c==2||c==4)?1:0))/96.*6.2831853, r=(c==2||c==4||c==5)?.767:.697; vec3 w=-aTo.xyz, x=normalize(cross(w,abs(w.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.))), y=cross(w,x);
  vec3 d=w*cos(r)+(x*cos(t)+y*sin(t))*sin(r), up=normalize(aEye.xyz), H, T; vec2 q=vec2(cos(t),sin(t)); v_pos=d*wMisc.z/wUp.w; float mu=dot(up,aTo.xyz), n=knots(vec3(q*1.6,wMisc.x*.01)).w+.4*knots(vec3(q*4.1,3.+wMisc.x*.015)).w;
  airThrough(d,9000.,H,T); float haze=smoothstep(0.,.17,1.-T.g)*smoothstep(.30,.03,dot(d,up))*smoothstep(-.21,-.05,dot(d,up));      // far below the eye the ground is nearer than the drops and would cut it off
  v_sun=airSunAt(max(length(aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu)*(.085*aMist.w*wMisc.w*haze*mix(.55,1.,smoothstep(-.7,.5,n)))*pow(cloudLit(v_pos,1.),3.); gl_Position=u_viewProj*vec4(place(v_pos),1.); }
)";
    static constexpr const char* kBowFragment=R"(
in vec3 v_pos; in vec3 v_sun; layout(location=0) out vec4 o_color;
void main(){ o_color=vec4(rtsEncodeScene(v_sun*bow(normalize(v_pos))),0.); }
)";
    // An eight-cornered card round each puff. The shadows on it are looked up at its corners and its middle, a little inside: mist has no edges to show more.
    static constexpr const char* kMistVertex=R"(
out vec3 v_pos; out vec4 v_q; flat out vec2 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_glow; flat out vec3 v_sky;
void main(){ int k=gl_VertexID/24, c=gl_VertexID%24, e=c%3; float t=float(c/3+(e==2?1:0))*.78539816; vec2 q=e==0?vec2(0.):vec2(cos(t),sin(t))*1.0824; vec4 a=wPath[k]; vec3 to=normalize(a.xyz), x=normalize(cross(to,wUp.xyz)), y=cross(x,to), s=a.xyz+(x*q.x*1.35+y*q.y*.8)*a.w/wUp.w; v_pos=s; float own=wOwn[k/4][k%4]; v_own=vec2(floor(own),fract(own));
  v_q=vec4(q,a.w,dot(s,wUp.xyz)*wUp.w-wLow[k/4][k%4]); vec3 up=normalize(s*wUp.w+aEye.xyz); float mu=dot(up,aTo.xyz), wide=.92*smoothstep(120.,420.,a.w), shade=mix(sunShade(a.xyz+(s-a.xyz)*.7,up),.80*cloudLit(s,1.),wide);
  v_sun=airSunAt(max(length(s*wUp.w+aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu)*shade*.9; v_sky=airSky(mu)*.31830989*.9*vec3(.78,.98,.96); float dark=1.8*lifeDark(mu); v_glow=dark>0.?dark*lifeTone(.18)*.0108:vec3(0.); airThrough(to,length(a.xyz)*wUp.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kMistFragment=R"(
uniform sampler2D tex4; in vec3 v_pos; in vec4 v_q; flat in vec2 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_glow; flat in vec3 v_sky; layout(location=0) out vec4 o_color;
void main(){ float r2=dot(v_q.xy,v_q.xy); if(r2>=1.) discard; vec2 p=v_q.xy*vec2(.34,.2)+v_own.x*vec2(.137,.291); float t=wMisc.x, n=(texture(tex4,p+t*vec2(.0024,.0008)).r*2.-1.)*.66+(texture(tex4,p.yx+t*vec2(-.0016,.0031)).g*2.-1.)*.22;
  float far=length(v_pos), a=smoothstep(0.,.75,1.-sqrt(r2)+n*.75)*(1.-r2)*v_own.y*1.55*clamp(.55+n,0.,1.)*smoothstep(0.,.7,far*wUp.w/v_q.z)*smoothstep(-20.,v_q.z*.35,v_q.w); a=min(a,.85);
  float c=max(dot(v_pos,aTo.xyz)/far,0.); c*=c; c*=c; vec3 L=v_sun*(.55+.8*c*c+.18*(v_q.y+n))+v_sky*(.90+.1*v_q.y)+v_glow; o_color=vec4(rtsEncodeScene((L*v_left+v_haze)*a),a); }
)";
};

} // namespace genesis::world
