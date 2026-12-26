#pragma once
// A layer of the world viewer: the ridger («гребнеход»), a giant of our own that swims through the sea of sand of one planet (docs/alien-systems.md). Where it is
// says planet/Ridger.h, its body is RidgerBody.h. Here: the body bent along its way, the swell of sand it pushes up and leaves behind, the dust, the sand that pours off it.
//
// Nothing of it is there until the eye is within kSeen of one of its places: buffers and shaders are made then, and given back from kGone on or when the planet is left.
#include "../planet/Ridger.h"
#include "Air.h"
#include "Layer.h"
#include "RidgerBody.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class RidgerLayer final : public Layer {
public:
    static constexpr double kSeen=7000, kGone=10000;        // metres from the eye to the middle of a ring
    static constexpr double kPatience=5;                    // seconds before it comes out, once there is something to see
    /// sun: bindSun() of Shade.h. ground: height of the ground that is drawn, NAN where there is none yet.
    RidgerLayer(std::function<void()> sun, std::function<const Air*(int)> air, std::function<double(int, Vec)> ground, bool lean=false) : sun_(std::move(sun)), air_(std::move(air)), ground_(std::move(ground)), lean_(lean) {}
    const char* name() const override { return "ridger"; }
    void set(int body, double radius, std::vector<std::array<double,2>> places, const float sand[3]) { body_=body; radius_=radius; places_=std::move(places); std::copy(sand,sand+3,sand_); place_=-1; }
    int body() const { return body_; }
    int host() const override { return body_; }
    const std::string& error() const { return error_; }
    /// Something of it is in the picture: it needs one after another.
    bool moves() const { return shown_; }
    bool made() const { return points_.valid(); }
    /// Who was called to meet it and is still on the way, or sees no sand yet, is waited for under the sand.
    void run(double dt) { if (called_>0 && !shown_) { dt=std::min(dt,std::max(called_-kPatience,0.)); called_=std::max(called_-dt,kPatience); } else called_=0; clock_+=dt; }
    double nose() const { return clock_*planet::Ridger::kSpeed; }

    struct Meet { double lat, lon, heading; };
    /// Where to look at it from: the first of its places, the eye beside the ring. It comes out `seconds` from now at the leap nearer to that eye, unless somebody watches it already.
    bool meet(double seconds, Meet& m) {
        if (body_<0 || places_.empty()) return false;
        if (!shown_) clock_+=way_.wrap(way_.leap(1)-planet::Ridger::gate()-seconds*planet::Ridger::kSpeed-nose())/planet::Ridger::kSpeed, called_=seconds;
        // Leaps are at a quarter of the ring and at three quarters, north and south of the middle: from the south both are seen from the side.
        m={places_[0][0],places_[0][1],0}; return true;
    }

    bool init(gfx::Device&) override { return true; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        shown_=false; ready_=1; int best=-1; double near=1e300;
        for (std::size_t i=0;i<places_.size();++i) { const double d=planet::length(planet::direction(places_[i][0],places_[i][1])*planet::length(f.eye)-f.eye); if (d<near) { near=d; best=int(i); } }
        near=std::hypot(near,std::max(f.altitude,0.)); if (near>kGone) drop(dev); if (near>kSeen || best<0 || broken_ || !air_(body_)) return;
        if (!made() && !make(dev)) { broken_=true; drop(dev); return; }
        if (waits_ && !built(dev)) { ready_=0; return; }
        if (best!=place_) { place_=best; up_=planet::direction(places_[std::size_t(best)][0],places_[std::size_t(best)][1]); land_.assign(std::size_t(rows()*kWide),NAN); next_=0; }
        if (!survey()) { ready_=0; return; }
        const double s=nose();
        for (int i=0;i<kSpine;++i) {
            const double back=planet::Ridger::kLong*i/(kSpine-1), tail=back/planet::Ridger::kLong, lift=way_.lift(s-back)+1.5*tail*tail*std::sin(clock_*1.7-tail*2.6);
            spine_[std::size_t(i)]=place(s-back,0,lift); lift_[std::size_t(i)]=lift;
        }
        out_=way_.out(s); middle_=spine_[kSpine/2]; heap(dev,f,s); dust(f); shown_=true;
    }
    void casts(const Frame& f, Casts& out) override { movers(f,out.moving); }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override { if (f.body==body_ && shown_ && out_) out.push_back({middle_,planet::Ridger::kLong*.62}); }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !shown_ || !out_ || !f.column.moves() || !f.column.meets(middle_-f.eye,planet::Ridger::kLong*.62)) return;
        dev.setPipeline(castPipe_); body(dev,f,f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ && shown_ ? air_(body_) : nullptr; if (!a || !a->sheets) return;
        if (out_) { dev.setPipeline(bodyPipe_); sun_(); a->bind(dev,1); body(dev,f,{}); }
        dev.setPipeline(heapPipe_); sun_(); a->bind(dev,1); dev.setTexture(4,f.groundSheet); auto b=block(f); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(heap_); dev.setIndexBuffer(heapIndex_); dev.drawIndexed(heapCount_);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ && shown_ ? air_(body_) : nullptr; if (!a || !a->sheets || puffs_.empty()) return;
        dev.setPipeline(dustPipe_); sun_(); a->bind(dev,1);
        Cloud c{}; const auto up=f.toSceneAxis(up_); c.up[0]=up.x; c.up[1]=up.y; c.up[2]=up.z; c.up[3]=float(f.unit); std::copy(sand_,sand_+3,c.sand); c.sand[3]=float(std::fmod(clock_,3600.));
        for (std::size_t from=0;from<puffs_.size();from+=kPuffs) { const std::size_t n=std::min(puffs_.size()-from,std::size_t(kPuffs)); for (std::size_t k=0;k<n;++k) { const auto& p=puffs_[from+k]; const Vec q=p.at-f.eye; const auto s=f.toSceneAxis(q); c.at[k][0]=s.x; c.at[k][1]=s.y; c.at[k][2]=s.z; c.at[k][3]=float(p.size); c.own[k][0]=float(p.thick); c.own[k][1]=float(p.seed); c.own[k][2]=float(p.high); c.own[k][3]=float(p.falls); } dev.setUniforms(0,&c,sizeof c); dev.draw(std::uint32_t(n*6)); }
    }
    double nearest(int body, Vec eye, double) override { if (body!=body_ || !shown_ || !out_) return 1e300; double d=1e300; for (const auto& p:spine_) d=std::min(d,planet::length(p-eye)-16); return std::max(d,.5); }
    double ready() const override { return ready_; }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev); shown_=false; } }
    void shutdown(gfx::Device& dev) override { drop(dev); }

private:
    using mat4=aiverse::render::mat4;
    static constexpr int kSpine=40, kWide=27, kPuffs=64; static constexpr double kStep=3.5;      // points of the bent middle; of the swell across, metres between them
    static constexpr int kLongRows=170, kAhead=10;
    struct Block { float up[4], misc[4], sand[4], screen[4], spine[kSpine][4], side[kSpine][4]; mat4 clip; };
    struct Cloud { float up[4], sand[4], at[kPuffs][4], own[kPuffs][4]; };
    struct Grain { float at[3], normal[3], more[3]; };      // more: metres over the ground, metres along the way and to its right
    struct Puff { Vec at; double size, thick, seed, high, falls, far; };

    int rows() const { return int(way_.lap()/kStep); }
    double pace() const { return way_.lap()/rows(); }
    /// The ground under the ring, a few places a frame: tiles become finer while one looks. False: not there yet.
    bool survey() {
        const int all=rows()*kWide; bool whole=true; const bool first=std::any_of(land_.begin(),land_.end(),[](double h) { return std::isnan(h); });
        for (int k=0;k<(first ? all : std::min(all,lean_ ? 500 : 1400));++k) { const int i=first ? k : (next_+k)%all; const double h=ground_(body_,towards(i/kWide*pace(),(i%kWide-kWide/2)*kStep)); if (std::isnan(h)) whole=whole && !first; else land_[std::size_t(i)]=h; }
        if (!first) next_=(next_+(lean_ ? 500 : 1400))%all; return whole;
    }
    /// side: metres to the right of the way.
    struct Row { planet::Ridger::Point at, right; };
    Row row(double s) const { const auto a=way_.at(s-2), b=way_.at(s+2); const double x=b.x-a.x, y=b.y-a.y, l=std::hypot(x,y); return {way_.at(s),{y/l,-x/l}}; }
    Vec towards(const Row& r, double side) const { return planet::Ridger::over(up_,radius_,{r.at.x+r.right.x*side,r.at.y+r.right.y*side}); }
    Vec towards(double s, double side) const { return towards(row(s),side); }
    double land(int row, int k) const { const int n=rows(); return land_[std::size_t(((row%n+n)%n)*kWide+k)]; }
    /// The ground under the middle of the way without its small waves, which so large a body does not feel.
    double under(double s) const { const double r=way_.wrap(s)/pace(), i=std::floor(r); double sum=0, all=0; for (int k=-9;k<=10;++k) { const double e=(k-(r-i))/9.5, w=std::max(1-e*e,0.); sum+=w*land(int(i)+k,kWide/2); all+=w; } return sum/all; }
    Vec place(double s, double side, double lift) const { return towards(s,side)*(radius_+under(s)+lift); }

    void heap(gfx::Device& dev, const Frame& f, double nose) {
        // Rows belong to places of the ring: they do not swim with the animal.
        const int lead=int(std::floor(nose/pace()))+kAhead; grains_.resize(std::size_t(kLongRows*kWide)); std::vector<Vec>& at=at_; at.resize(grains_.size());
        for (int j=0;j<kLongRows;++j) { const double s=(lead-j)*pace(); const Row here=row(s); for (int i=0;i<kWide;++i) {
            const double side=(i-kWide/2)*kStep, edge=std::min({1.,(kWide/2-std::abs(i-kWide/2))/3.,j/4.,(kLongRows-1-j)/12.}), own=way_.swell(nose,nose-s,side)*edge; const int line=lead-j; auto& g=grains_[std::size_t(j*kWide+i)];
            const double lump=own>.05 ? .09*own*(std::sin(s*.61+side*.9)*std::sin(side*.53-s*.23)+.5*std::sin(s*1.13-side*.7)) : 0; g.more[0]=float(own); g.more[1]=float(std::fmod(s,way_.lap()*64)); g.more[2]=float(side);
            const Vec d=towards(here,side); at[std::size_t(j*kWide+i)]=d*(radius_+land(line,i)+own+lump)-f.eye; const auto a=f.toSceneAxis(at[std::size_t(j*kWide+i)]-d*(.55*(1-planet::Ridger::ease(own/.7)))); g.at[0]=a.x; g.at[1]=a.y; g.at[2]=a.z; } }      // its rim goes under the ground, and the light does not know of that
        for (int j=0;j<kLongRows;++j) for (int i=0;i<kWide;++i) { const auto q=[&](int a, int b) { return at[std::size_t(std::clamp(a,0,kLongRows-1)*kWide+std::clamp(b,0,kWide-1))]; }; Vec n=planet::cross(q(j,i+1)-q(j,i-1),q(j-1,i)-q(j+1,i)); n=planet::normalize(n); if (planet::dot(n,up_)<0) n=n*-1.;
            auto& g=grains_[std::size_t(j*kWide+i)]; const auto b=f.toSceneAxis(n); g.normal[0]=b.x; g.normal[1]=b.y; g.normal[2]=b.z; }
        dev.updateBuffer(heap_,grains_.data(),grains_.size()*sizeof(Grain));
    }
    static double part(std::int64_t k, std::uint32_t salt) { std::uint64_t h=std::uint64_t(k)*0x9E3779B97F4A7C15ull^(std::uint64_t(salt)*0xD6E8FEB86659FD93ull); h^=h>>31; h*=0xBF58476D1CE4E5B9ull; h^=h>>29; return double(h>>40)/16777216.; }
    /// Every puff is a function of its number and the clock: nothing is remembered from one picture to the next.
    void dust(const Frame& f) {
        using R=planet::Ridger; puffs_.clear(); const Vec e=R::east(up_); const double g=R::gate();
        const auto add=[&](Vec at, double size, double thick, double seed, double high, double falls) { const double d=planet::length(at-f.eye); if (thick>.004 && f.needed(at,size*1.5)>=1) puffs_.push_back({at,size,thick,seed,high,falls,d}); };
        const double each=lean_ ? .22 : .11, life=13;
        for (auto k=std::int64_t(clock_/each);k*each>clock_-life;--k) {
            const double age=clock_-k*each, nose=(k*each)*R::kSpeed, x=way_.from(nose), a=part(k,1), b=part(k,2), c=part(k,3); double s, thick, size, side;
            const bool in=x-g>-6 && x-g<R::kLong, first=x+g>-6 && x+g<R::kLong;
            if ((in || first) && k%5) { const double to=in && (!first || k%2) ? g : -g; s=nose-x+to+(a-.5)*16; side=(b-.5)*22; thick=.34; size=5+4*c; }
            else { s=nose-6-a*46; if (way_.lift(s)>-1) continue; side=(b-.5)*17; thick=.13; size=4+3*c; }
            const double grown=size*(1+.34*age), rise=(1-std::exp(-age/3))*(5+7*c)*(thick>.2 ? 1.3 : .5), out=1-age/life; const Vec at=towards(s,side)*(radius_+under(s)+rise+size*.25)+e*(2.2*age);
            add(at,grown,thick*R::ease(age/.7)*out*std::sqrt(out),part(k,4),rise+size*.25,0);
        }
        // Sand runs off its back and sides while it hangs in the air.
        if (!out_) return; const double every=lean_ ? .05 : .018;
        for (auto k=std::int64_t(clock_/every);k*every>clock_-3;--k) {
            const double age=clock_-k*every, a=part(k,5), b=part(k,6), back=8+a*88, s=k*every*R::kSpeed-back, h=way_.lift(s); if (h<2) continue; const auto cut=RidgerBody::cut(back); const double from=h-cut.low*.4, down=4.3*age*age, high=from-down; if (high<-1) continue;
            const double fresh=1-R::ease((way_.from(s)+g)/(2.3*g)); if (part(k,7)>.25+.75*fresh) continue;
            const double side=(b<.5 ? -1 : 1)*cut.wide*(.72+.35*part(k,8)); add(place(s+R::kSpeed*.45*age,side,high),2.4+2.2*age,.20*(.35+.65*fresh)*R::ease(age/.25)*R::ease((3-age)/1.2),part(k,9),high,1+age);
        }
        std::sort(puffs_.begin(),puffs_.end(),[](const Puff& p, const Puff& q) { return p.far>q.far; });
    }

    Block block(const Frame& f) const {
        Block b{}; const auto up=f.toSceneAxis(up_); b.up[0]=up.x; b.up[1]=up.y; b.up[2]=up.z; b.up[3]=float(f.unit); b.misc[0]=float(std::fmod(clock_,3600.)); b.misc[1]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.misc[2]=float(planet::Ridger::kLong);
        std::copy(sand_,sand_+3,b.sand); b.screen[0]=1.f/float(f.width); b.screen[1]=1.f/float(f.height);
        for (int i=0;i<kSpine;++i) { const auto k=std::size_t(i); const auto q=f.toSceneAxis(spine_[k]-f.eye); const Vec t=spine_[std::size_t(std::max(i-1,0))]-spine_[std::size_t(std::min(i+1,kSpine-1))]; const auto s=f.toSceneAxis(planet::normalize(planet::cross(t,up_)));
            b.spine[i][0]=q.x; b.spine[i][1]=q.y; b.spine[i][2]=q.z; b.spine[i][3]=float(lift_[k]); b.side[i][0]=s.x; b.side[i][1]=s.y; b.side[i][2]=s.z; }
        return b;
    }
    void body(gfx::Device& dev, const Frame& f, const mat4& clip) { auto b=block(f); b.clip=clip; dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(count_); }

    /// The long shaders are built behind the picture; till they are there nobody sees the animal. One that fails ends it.
    bool built(gfx::Device& dev) {
        using S=gfx::Device::PipelineColorWarmStatus; bool all=true; dev.setDeferredShaderBuild(true);
        for (auto p:{bodyPipe_,heapPipe_,dustPipe_}) { const auto s=dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA16F); if (s==S::Failed) { error_="ridger: "+std::string(dev.lastError()); broken_=true; } if (s==S::Pending) all=false; }
        dev.setDeferredShaderBuild(false); if (broken_) { drop(dev); return false; } waits_=!all; return all;
    }
    bool make(gfx::Device& dev) {
        waits_=true; dev.setDeferredShaderBuild(true); const bool good=parts(dev); dev.setDeferredShaderBuild(false); return good;
    }
    bool parts(gfx::Device& dev) {
        const std::string frame=AIVERSE_GLSL_FRAME, air=airGlsl(1), light=frame+air+kShadowGlsl, size=lean_ ? "#define SIZES 2\n" : "#define SIZES 5\n";
        const auto shader=[&](const std::string& v, const std::string& p, int blocks, int textures, const char* label) { gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=p.c_str(); d.uniformSlots=blocks; d.textureSlots=textures; d.label=label; const auto s=dev.createShader(d); if (s.valid()) shaders_.push_back(s); else error_=std::string(label)+": "+std::string(dev.lastError()); return s; };
        const auto lit=shader(frame+kPlaceGlsl+air+kBlock+kBend+kBodyVertex,light+kBlock+size+kNoise+kBodyFragment,3,4,"ridger"), cast=shader(std::string(kBlock)+kBend+kCastVertex,"void main(){}\n",1,0,"ridger, shadow"),
            sand=shader(frame+kPlaceGlsl+air+kBlock+kHeapVertex,light+kBlock+size+kNoise+kHeapFragment,3,5,"ridger, swell"), puff=shader(frame+kPlaceGlsl+air+kCloud+kDustVertex,light+kCloud+kNoise+kDustFragment,3,4,"ridger, dust");
        if (!lit.valid() || !cast.valid() || !sand.valid() || !puff.valid()) return false;
        gfx::PipelineDesc p; p.shader=lit; p.stride=sizeof(RidgerPoint); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="ridger"; p.attrCount=3; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::Float4,24}; bodyPipe_=dev.createPipeline(p);
        p.shader=cast; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="ridger, shadow"; castPipe_=dev.createPipeline(p);
        gfx::PipelineDesc h; h.shader=sand; h.stride=sizeof(Grain); h.indexType=gfx::IndexType::UInt16; h.cull=gfx::CullMode::None; h.label="ridger, swell"; h.attrCount=3; h.attrs[0]={0,gfx::VertexFormat::Float3,0}; h.attrs[1]={1,gfx::VertexFormat::Float3,12}; h.attrs[2]={2,gfx::VertexFormat::Float3,24}; heapPipe_=dev.createPipeline(h);
        gfx::PipelineDesc q; q.shader=puff; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.label="ridger, dust"; dustPipe_=dev.createPipeline(q);
        const auto b=RidgerBody::make(lean_ ? 2 : 1); gfx::BufferDesc d; d.size=b.points.size()*sizeof(RidgerPoint); d.data=b.points.data(); d.label="ridger"; points_=dev.createBuffer(d); d.type=gfx::BufferType::Index; d.size=b.index.size()*4; d.data=b.index.data(); index_=dev.createBuffer(d); count_=std::uint32_t(b.index.size());
        std::vector<std::uint16_t> k; for (int j=0;j+1<kLongRows;++j) for (int i=0;i+1<kWide;++i) { const int a=j*kWide+i; for (int e:{a,a+1,a+kWide+1,a,a+kWide+1,a+kWide}) k.push_back(std::uint16_t(e)); } heapCount_=std::uint32_t(k.size());
        d.size=k.size()*2; d.data=k.data(); d.label="ridger, swell"; heapIndex_=dev.createBuffer(d); d.type=gfx::BufferType::Vertex; d.usage=gfx::Usage::Dynamic; d.size=std::size_t(kLongRows*kWide)*sizeof(Grain); d.data=nullptr; heap_=dev.createBuffer(d);
        const bool good=bodyPipe_.valid() && castPipe_.valid() && heapPipe_.valid() && dustPipe_.valid() && points_.valid() && index_.valid() && heap_.valid() && heapIndex_.valid(); if (!good) error_="ridger: "+std::string(dev.lastError()); return good;
    }
    void drop(gfx::Device& dev) {
        for (auto* b:{&points_,&index_,&heap_,&heapIndex_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } for (auto* p:{&bodyPipe_,&castPipe_,&heapPipe_,&dustPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto s:shaders_) dev.destroyShader(s); shaders_.clear();
        land_=std::vector<double>(); grains_=std::vector<Grain>(); at_=std::vector<Vec>(); puffs_=std::vector<Puff>(); place_=-1;
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; std::function<double(int, Vec)> ground_; bool lean_=false, shown_=false, out_=false, broken_=false, waits_=false; int body_=-1, place_=-1, next_=0; double radius_=1, called_=0, clock_=0, ready_=1; float sand_[3]{.54f,.375f,.205f};
    planet::Ridger way_; std::vector<std::array<double,2>> places_; Vec up_{0,1,0}, middle_; std::array<Vec,kSpine> spine_; std::array<double,kSpine> lift_{}; std::vector<double> land_; std::vector<Grain> grains_; std::vector<Vec> at_; std::vector<Puff> puffs_; std::string error_;
    gfx::BufferHandle points_, index_, heap_, heapIndex_; std::uint32_t count_=0, heapCount_=0; std::vector<gfx::ShaderHandle> shaders_; gfx::PipelineHandle bodyPipe_, castPipe_, heapPipe_, dustPipe_;

    // rUp.w: metres of a scene unit. rMisc: seconds, a pixel at one metre, length. rScreen: one pixel of the picture. rSpine: metres from the eye, w over the sand; rSide: to the right.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 rUp,rMisc,rSand,rScreen,rSpine[40],rSide[40]; mat4 rClip; };\n";
    static constexpr const char* kBend=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec4 a_own;
// The straight body laid along the way: place, metres from the eye, w over the sand; side, up and ahead of the body there.
vec4 bent(vec3 p,out mat3 turn){
  float k=clamp(p.z/rMisc.z,0.,1.)*39., over=p.z-rMisc.z; int i=int(min(floor(k),38.)); float f=k-float(i), f2=f*f, f3=f2*f; int h=max(i-1,0), j=i+1, l=min(i+2,39);
  vec4 a=rSpine[h], b=rSpine[i], c=rSpine[j], d=rSpine[l]; vec4 at=.5*(2.*b+(c-a)*f+(2.*a-5.*b+4.*c-d)*f2+(3.*b-a-3.*c+d)*f3), go=.5*((c-a)+2.*(2.*a-5.*b+4.*c-d)*f+3.*(3.*b-a-3.*c+d)*f2);
  vec3 t=-normalize(go.xyz), s=normalize(mix(rSide[i].xyz,rSide[j].xyz,f)); s=normalize(s-t*dot(s,t)); vec3 u=cross(s,t); turn=mat3(s,u,t);
  if(a_own.x>1.5&&a_own.x<2.5&&a_own.w<1.5) { float r=max(abs(p.x)-5.,0.), q=sin(rMisc.x*1.35+a_own.w*6.2832)*.42-.10; p.y+=r*sin(q); p.x-=sign(p.x)*r*(1.-cos(q)); p.z+=r*.22*cos(rMisc.x*1.35+a_own.w*6.2832); }
  vec3 o=s*p.x+u*p.y-t*max(over,0.); return vec4(at.xyz+o,at.w+dot(o,rUp.xyz)); }
)";
    static constexpr const char* kCastVertex="void main(){ mat3 m; vec4 p=bent(a_at,m); gl_Position=rClip*vec4(p.xyz/rUp.w,1.); }\n";
    static constexpr const char* kBodyVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec3 v_t; out vec3 v_s; out vec4 v_own; out vec4 v_at; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ mat3 m; vec4 p=bent(a_at,m); vec3 s=p.xyz/rUp.w, up=normalize(p.xyz+aEye.xyz); v_pos=s; v_n=m*vec3(a_n.x,a_n.y,-a_n.z); v_t=m[2]; v_s=m[0]; v_own=a_own; v_at=vec4(a_at,p.w); float mu=dot(up,aTo.xyz);
  v_sun=airSunAt(max(length(p.xyz+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(p.xyz),length(p.xyz),v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Noise of a lattice of whole numbers and its slope: xyz the slope, w the value -1..1.
    static constexpr const char* kNoise=R"(
float knot(ivec3 c){ uvec3 q=uvec3(c)*uvec3(1597334673u,3812015801u,2798796415u); uint h=(q.x^q.y^q.z)*1597334673u; h^=h>>15; h*=2246822519u; h^=h>>13; return float(h>>8)*1.1920929e-7-1.; }
vec4 knots(vec3 p){ vec3 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec3 c=ivec3(i);
  float a=knot(c), b=knot(c+ivec3(1,0,0)), e=knot(c+ivec3(0,1,0)), g=knot(c+ivec3(1,1,0)), h=knot(c+ivec3(0,0,1)), l=knot(c+ivec3(1,0,1)), m=knot(c+ivec3(0,1,1)), n=knot(c+1);
  float k1=b-a, k2=e-a, k3=h-a, k4=a-b-e+g, k5=a-e-h+m, k6=a-b-h+l, k7=-a+b+e-g+h-l-m+n;
  return vec4(d*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y),a+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z); }
)";
    static constexpr const char* kBodyFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_t; in vec3 v_s; in vec4 v_own; in vec4 v_at; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; layout(location=0) out vec4 o_color;
// x: how far the plate stands out, y: 1 at its hind edge, z: a number of its own. As plate() of RidgerBody.h.
vec3 plate(float z,float a){ vec3 best=vec3(0.); for(int k=0;k<2;k++){ float row=floor(z/3.1)-float(k), along=(z/3.1-row)/1.55, c=a*7./3.14159265+(mod(row+64.,2.)<.5?0.:.5), x=abs(fract(c)-.5)*2.; if(along>1.) continue;
  float edge=1.-.42*pow(x,2.4)-along; if(edge<=0.) continue; float h=(.30+.70*along)*smoothstep(0.,.07,edge)*(1.-smoothstep(.90,1.,x)*.6); if(h>best.x) best=vec3(h,1.-smoothstep(.02,.20,edge),knot(ivec3(int(row),int(floor(c)),9))); } return best; }
void main(){
  if(v_at.w<-1.5) discard;
  float foot=length(v_pos)*rUp.w*rMisc.y, a=v_own.y, k=cos(a), z=v_at.z, part=v_own.x; vec3 V=-normalize(v_pos), up=rUp.xyz, S=aTo.xyz, F=normalize(v_n), p=v_at.xyz; if(part>.5&&part<2.5&&dot(F,V)<0.) F=-F;
  vec3 U=cross(v_s,v_t); float mu=dot(up,S), day=smoothstep(-.02,.04,mu), rough=.62, open=1., thin=0., n0=knots(p/7.3).w, n1=knots(p/2.1).w; vec3 base, g=vec3(0.); float grain=0., l=1.7;
  for(int i=0;i<SIZES+4;i++,l*=.37){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec3 q=i==1?vec3(1.,1.,.35):vec3(1.); vec4 e=knots(p*q/l+float(i)*13.); g+=e.xyz*q*w*(i==0?.10:.16); grain+=e.w*w*.4; }
  if(part<.5){
    float armour=smoothstep(-.38,-.12,k)*smoothstep(9.,19.,z)*(1.-smoothstep(98.,106.,z)), belly=smoothstep(-.18,-.52,k), head=1.-smoothstep(13.,20.,z); vec3 q=plate(z,a);
    vec3 slate=mix(vec3(.052,.074,.098),vec3(.105,.128,.142),.5+.5*q.z)*(1.+.35*n0), copper=vec3(.33,.125,.040), ivory=vec3(.47,.37,.26)*(1.+.12*n0);
    float ridges=sin((z*2.+3.*abs(sin(a*7.)))*3.)*smoothstep(.5,.15,foot); vec3 shell=mix(slate*(1.+.10*ridges),copper,q.y*.62*smoothstep(-.4,.3,q.z+n1*.5)); shell*=.35+.65*smoothstep(.04,.30,q.x);
    vec3 hide=mix(slate*.95,copper*.7,smoothstep(.15,.6,n1+.4*n0)*.35); base=mix(mix(hide,shell,armour),ivory*(1.-.45*smoothstep(.35,.05,abs(sin(a*26.)))*smoothstep(7.,16.,z)),belly);
    // A band of copper along each flank, broken into marks; the mouth is dark, the lip worn pale by sand.
    float band=exp(-pow((k-.02-.05*n0)/.10,2.))*smoothstep(-.2,.25,sin(z*.55+n0*1.5))*smoothstep(16.,24.,z)*(1.-smoothstep(84.,100.,z)); base=mix(base,copper*1.25,band*.6);
    float gape=exp(-pow((k+.10)/.050,2.))*smoothstep(1.,5.,z)*(1.-smoothstep(13.,16.5,z)); base*=1.-.88*gape; open*=(1.-.6*gape)*v_own.z; base=mix(base,vec3(.40,.33,.25),.55*head*smoothstep(-.1,.5,grain+.3)*smoothstep(8.,0.,z)); rough=mix(.52,.68,belly);
  } else if(part<1.5){ float u=v_own.y, v=v_own.z, rib=smoothstep(.55,1.,abs(sin(u*22.+v*1.5))); base=mix(vec3(.40,.150,.045),vec3(.085,.060,.052),max(rib*.6,smoothstep(.34,.0,v)*.85)); base=mix(base,vec3(.55,.30,.12),smoothstep(.80,1.,v)*.5)*(1.+.2*n1); thin=(1.-rib*.7)*smoothstep(.05,.5,v); rough=.45; }
  else if(part<2.5){ float u=v_own.y, v=v_own.z, ray=smoothstep(.6,1.,abs(sin(v*26.))); base=mix(vec3(.070,.090,.108),vec3(.30,.120,.042),smoothstep(.35,1.,v)*.65+.25*ray*u)*(1.+.25*n0); rough=.55; }
  else { vec2 e=v_own.yz; float slit=smoothstep(.10,.16,abs(e.y)+.05*e.x*e.x), iris=smoothstep(.95,.70,length(e)); base=mix(vec3(.05,.05,.05),mix(vec3(.004),vec3(.62,.30,.04)*(.7+.6*n1),slit),iris); g=vec3(0.); rough=.12; }
  vec3 d=(v_s*g.x+U*g.y-v_t*g.z); vec3 N=normalize(F-(d-F*dot(d,F)));
  // Sand lies on whatever looks up and in the gaps between the plates; low over the ground it is all over.
  float lie=smoothstep(.45,.95,dot(N,up)+.45*n1+.25*grain)*.75, low=smoothstep(7.,0.,v_at.w+2.*n1); if(part>2.5) lie=low=0.; if(part>.5&&part<1.5) lie*=.25; float sand=clamp(max(lie*(.45+.55*(1.-open)),low*(.45+.4*grain)),0.,.95); base=mix(base,rSand.rgb*(.92+.2*grain),sand); rough=mix(rough,.95,sand);
  float nl=dot(N,S), nv=clamp(dot(N,V),.02,1.), face=dot(F,S), shade=face>-.05||thin>0.?sunShade(v_pos,face<0.?-F:F):0., c=dot(N,up); float lift=max(v_at.w,0.);
  // The lit sand below throws its light up; close to it the body itself stands in the way.
  vec3 below=rSand.rgb*(v_sun*max(mu,0.)*day+v_sky)*(.5-.5*c)*(.35+.65*smoothstep(0.,16.,lift)); vec3 light=v_sun*max(nl,0.)*shade*day*smoothstep(-.05,.08,face)+v_sky*(.5+.5*c)*mix(.45,1.,open)*(.55+.45*smoothstep(-1.,6.,lift+4.*c))+below*mix(.5,1.,open);
  vec3 L=base*light; if(thin>0.) L+=vec3(.62,.20,.045)*thin*v_sun*max(-face,0.)*shade*day*.55;
  vec3 H=normalize(V+S); float r2=rough*rough, a2=r2*r2, nh=max(dot(N,H),0.), D=a2/(3.14159*pow(nh*nh*(a2-1.)+1.,2.)), fr=.04+.96*pow(1.-max(dot(V,H),0.),5.); L+=v_sun*3.14159*min(D,40.)*fr*max(nl,0.)*shade*day*.25/max(nv,.15); L+=v_sky*(.02+.5*pow(1.-nv,5.))*(1.-rough)*(.5+.5*c);
  if(aTorch.x>0.) L+=base*torchOn(v_pos,N,F,rUp.w);
  o_color=vec4(rtsEncodeScene(L*v_left+v_haze),1.); }
)";
    static constexpr const char* kHeapVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec3 a_more; out vec3 v_pos; out vec3 v_n; out vec3 v_more; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ vec3 s=a_at/rUp.w, up=normalize(a_at+aEye.xyz); v_pos=s; v_n=a_n; v_more=a_more; float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(a_at+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(a_at),length(a_at),v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Its colour is that of the ground it lies on, out of the sheet: only the shape and the clods are its own.
    static constexpr const char* kHeapFragment=R"(
uniform sampler2D tex4; in vec3 v_pos; in vec3 v_n; in vec3 v_more; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; layout(location=0) out vec4 o_color;
void main(){ float foot=length(v_pos)*rUp.w*rMisc.y; if(v_more.x<.04+min(.45*foot,.8)) discard; vec3 F=normalize(v_n), S=aTo.xyz, up=rUp.xyz; vec4 under=texture(tex4,gl_FragCoord.xy*rScreen.xy); vec3 base=under.a<5e4&&dot(under.rgb,vec3(1.))>.02?under.rgb:rSand.rgb;
  // Clods belong to places of the ring and stay where they lie.
  vec3 w=vec3(v_more.z,v_more.x*.6,v_more.y); float n=0., l=2.6; vec3 g=vec3(0.); for(int i=0;i<SIZES;i++,l*=.4){ float k=smoothstep(1.5,4.,l/max(foot,1e-4)); if(k<=0.) break; vec4 e=knots(w/l+float(i)*7.); g+=e.xyz*k*.05; n+=e.w*k*.3; }
  float loose=smoothstep(.1,1.4,v_more.x); vec3 N=normalize(F-(g-F*dot(g,F))*loose); float mu=dot(up,S), day=smoothstep(-.02,.04,mu), c=dot(N,up), shade=sunShade(v_pos,F); base*=mix(.92,.80+.16*n,loose);
  vec3 L=base*(v_sun*max(dot(N,S),0.)*shade*day*smoothstep(-.03,.06,dot(F,S))+v_sky*(.5+.5*c)*(1.-.25*loose*smoothstep(.1,-.5,n))); if(aTorch.x>0.) L+=base*torchOn(v_pos,N,F,rUp.w); o_color=vec4(rtsEncodeScene(L*v_left+v_haze),1.); }
)";
    // cUp.w: metres of a scene unit; cSand.w: seconds. cAt: metres from the eye, size; cOwn: how thick, a number of its own, metres over the ground, 0 dust or 1 and more: sand that falls so long.
    static constexpr const char* kCloud="layout(std140) uniform U0 { vec4 cUp,cSand,cAt[64],cOwn[64]; };\n";
    static constexpr const char* kDustVertex=R"(
out vec3 v_pos; out vec4 v_q; flat out vec4 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ int k=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2((c==1||c==2||c==4)?1.:-1.,(c==2||c==4||c==5)?1.:-1.); vec4 a=cAt[k]; v_own=cOwn[k]; bool falls=v_own.w>.5; vec3 to=normalize(a.xyz), x=normalize(cross(to,cUp.xyz)), y=falls?cUp.xyz:cross(x,to); vec2 size=falls?vec2(.62,1.+1.3*(v_own.w-1.))*a.w:vec2(1.15,.85)*a.w;
  vec3 m=a.xyz+x*q.x*size.x+y*q.y*size.y, s=m/cUp.w; v_pos=s; v_q=vec4(q,a.w,v_own.z+dot(m-a.xyz,cUp.xyz)); vec3 up=normalize(m+aEye.xyz); float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(m+aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.04,mu); v_sky=airSky(mu)*.31830989; airThrough(to,length(a.xyz),v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kDustFragment=R"(
in vec3 v_pos; in vec4 v_q; flat in vec4 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; layout(location=0) out vec4 o_color;
void main(){ float r=length(v_q.xy); if(r>=1.) discard; bool falls=v_own.w>.5; float t=cSand.w, s0=v_own.y*61.; vec3 p=falls?vec3(v_q.x*2.6,v_q.y*.8+t*1.6,s0):vec3(v_q.xy*vec2(1.5,1.2),s0+t*.05);
  float n=knots(p*1.5).w*.5+knots(p*3.3+4.).w*.3+knots(p*7.1+9.).w*.18, a=smoothstep(0.,.8,1.-r+n*.8)*(1.-r*r)*v_own.x*1.7*clamp(.6+n,0.,1.); a*=smoothstep(-.3,falls?.8:v_q.z*.45,v_q.w)*smoothstep(0.,1.,length(v_pos)*cUp.w/(v_q.z*2.)); a=min(a,.9); if(a<.004) discard;
  vec3 up=cUp.xyz, S=aTo.xyz; float c=dot(normalize(v_pos),S), s=sunShade(v_pos,up); vec3 tone=mix(cSand.rgb,vec3(dot(cSand.rgb,vec3(.4,.4,.2))),.15)*1.25; vec3 L=tone*(v_sun*(falls?mix(.55,1.,s):s)*(.50+1.1*pow(max(c,0.),5.)+.22*(v_q.y+n))+v_sky*(.85+.12*v_q.y)); if(aTorch.x>0.) L+=tone*torchOn(v_pos,-normalize(v_pos),-normalize(v_pos),cUp.w);
  o_color=vec4(rtsEncodeScene((L*v_left+v_haze)*a),a); }
)";
};

} // namespace genesis::world
