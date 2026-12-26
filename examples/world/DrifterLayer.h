#pragma once
// A layer of the world viewer: floaters, huge animals like jellyfish under a roof of stone (docs/drifters.md). Who they are, where they drift and what they do at a
// moment says planet/Drifter.h, their body DrifterBody.h. Here: which of them are near the eye, how fine each is drawn, the soft parts in motion, the light.
//
//   above the water   the stone is an ordinary body of the main pass; what is under the water goes into the sheet of the ground, so the sea refracts it (as Bergs.h)
//   under the water   its shape goes into the sheet, and it is drawn after the light of the sea, by its words (Deep below, which goes into the layers after Undersea.h)
//   far off           a mesh of three thousand triangles; past kSeen or a few pixels nothing
//
// Add it before the sea. Nothing is made until the first of them is in reach, and it is given back when the sea is left.
#include "DrifterBody.h"
#include "Layer.h"
#include "Undersea.h"
#include "Volume.h"
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>

namespace genesis::world {

class DrifterLayer final : public Layer {
public:
    using Kind=planet::Drifter::Kind; using One=planet::Drifter::One; using Pose=planet::Drifter::Pose;
    struct Water { double bed=-4000, ice=0, plankton=0; };      // height of the bed over the sea (NAN: not known yet), share of it under ice, 0..1
    struct Hooks {
        /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h from slot 0) and float drifterShade(vec3 place): 1 in the sun, less under clouds. bind() sets its textures and blocks; U0 is ours.
        std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind;
        std::function<Water(Vec direction)> water; std::function<bool()> submerged;
    };
    static constexpr double kSeen=9000, kLow=3000, kSettled=4000;      // metres to the farthest; the eye no higher than this; whether a herd is there is settled so near

    DrifterLayer(Hooks h, bool lean=false) : h_(std::move(h)), lean_(lean) {}
    const char* name() const override { return "drifters"; }
    int host() const override { return body_; }
    const std::string& error() const { return error_; }
    /// The planet with the sea and who lives in it; none: nobody.
    void set(int body, std::optional<Kind> k) { if (body==body_ && k.has_value()==kind_.has_value() && (!k || k->seed==kind_->seed)) return; body_=body; kind_=k; herds_.clear(); near_.clear(); called_.reset(); asked_=-1e9; }
    const std::optional<Kind>& kind() const { return kind_; }
    /// One herd drifts at this very place from now on; its largest sets out for a dive in so many seconds, 200 at most. False: nobody lives in this sea.
    bool call(Vec direction, double dives=40) { if (!kind_) return false; called_=direction; dives_=std::clamp(dives,0.,200.); herds_.erase(kCalled); asked_=-1e9; return true; }
    void instant(bool on) { instant_=on; }
    /// Some are in the picture: it does not stand still.
    bool moves() const { return !near_.empty(); }
    bool around(double reach) const { return std::any_of(near_.begin(),near_.end(),[&](const Near& n) { return n.away<reach; }); }

    /// For the page and for whoever asks what is near: metres to its skin, the place of its crown, what it does.
    enum State { Afloat, Closes, Dives, Below, Rises };
    struct Seen { bool on=false; double metres=0, wide=0, down=0; Vec at; State state=Afloat; int count=0; };
    const Seen& seen() const { return seen_; }

    /// The one nearest to a place: its middle and half its width. False: none is in the picture.
    bool where(Vec from, Vec& at, double& radius) const { double best=1e300; for (const auto& n:near_) if (const double d=planet::length(n.at-from);d<best) { best=d; at=n.at; radius=kind_->radius*n.one.size; } return best<1e300; }
    /// Height over the still sea of the stone in a direction; -1e9: none.
    double top(Vec d) const {
        double best=-1e9; for (const auto& n:near_) { const Vec o=d*radius_-n.at; if (planet::dot(o,o)>square(kind_->radius*1.3*n.one.size)) continue;
            const double x=planet::dot(o,n.x)/n.one.size/n.wide, z=planet::dot(o,n.z)/n.one.size*n.wide, h=DrifterBody::top(*kind_,x,z); if (h>-1e8) best=std::max(best,h*n.one.size-n.pose.sink); }
        return best;
    }
    /// No way through the stone: the place (from the planet's centre) moved out of it.
    Vec push(Vec place, double room) const {
        for (const auto& n:near_) { const double s=n.one.size, R=kind_->radius*1.12*s+room, down=kind_->keel*2.2*s+room, up=kind_->rise*1.05*s+room; const Vec o=place-n.at; const double y=planet::dot(o,n.y), v=y>0 ? y/up : y/down; const Vec flat=o-n.y*y; const double q=std::hypot(planet::length(flat)/R,v);
            if (q<1 && y<-room*.5) place=n.at+o*(1/std::max(q,.05)); }
        return place;
    }

    bool init(gfx::Device&) override { return true; }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        near_.clear(); seen_={}; radius_=f.radius; now_=f.seconds; if (!kind_ || broken_ || std::fabs(f.altitude)>kLow || f.pixels<40 || !h_.water) { if (made() && (idle_+=std::max(double(f.dt),1e-3))>25) drop(dev); return; }
        if (now_-asked_>1.5 || now_<asked_ || planet::length(f.eye-from_)>300) gather(f);
        const Lens lens=Lens::of(f); const double pixel=2*lens.wide[1]/f.height; const Kind& k=*kind_; double least=1e300;
        for (auto& [key,h]:herds_) if (h.here) for (const auto& o:h.all) {
            Near n; n.one=o; n.pose=planet::Drifter::pose(k,o,now_); const Vec e=planet::normalize(planet::cross(std::fabs(o.up.y)>.999 ? Vec{0,0,1} : Vec{0,1,0},o.up)), u=planet::cross(o.up,e);
            const Vec up=planet::normalize(o.up+(e*n.pose.east+u*n.pose.north)*(1/radius_)); const double w=n.pose.stroke*0+o.turn; const Vec a=e*std::cos(w)+u*std::sin(w); n.y=planet::normalize(up+a*n.pose.tilt+planet::cross(a,up)*n.pose.lean); n.x=planet::normalize(a-n.y*planet::dot(a,n.y)); n.z=planet::cross(n.x,n.y);
            n.at=up*(radius_-n.pose.sink); n.wide=1+.13*(planet::Drifter::part(o.seed,12)-.5)*2; const double R=k.radius*o.size, reach=R*std::max(k.skirt*1.15,k.arms+1); const Vec d=n.at-f.eye; n.away=std::max(planet::length(d)-R*1.2,.5);
            const double far=planet::length(d), size=R/std::max(far-R,1.)/pixel; if (far>kSeen || size<2.2) continue;
            // Behind the bend of the sea.
            const double high=std::max(f.altitude,0.)+1, hide=std::sqrt(2*radius_*high)+std::sqrt(2*radius_*k.rise*o.size); if (far>hide+R) continue;
            n.level=lean_ ? size>45 ? 1 : 2 : size>170 ? 0 : size>32 ? 1 : 2; n.drawn=f.needed(n.at,reach)>=1; if (far<least) { least=far; tell(n,k); }
            near_.push_back(n);
        }
        seen_.count=int(near_.size()); if (near_.empty()) { if (made() && (idle_+=std::max(double(f.dt),1e-3))>25) drop(dev); return; }
        idle_=0; if (!made()) { dev.setDeferredShaderBuild(!instant_); const bool good=make(dev); dev.setDeferredShaderBuild(false); if (!good) { broken_=true; near_.clear(); drop(dev); return; } }
        // The browser builds the shaders beside the picture; until all are there nobody is drawn. The herd is far off by then.
        if (!ready_ && !warm(dev)) { near_.clear(); if (broken_) drop(dev); return; }
        for (const auto& n:near_) if (n.drawn && !mesh(dev,n.level)) { broken_=true; near_.clear(); drop(dev); return; }
        std::sort(near_.begin(),near_.end(),[](const Near& a, const Near& b) { return a.away<b.away; });
    }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) all(dev,f,sheet_,clip,false,1e30); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && !below()) all(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),true,1e30); }
    /// Into a map of depths with Frame::sunClip, for the shade it throws into the water below it (Sea::ice()).
    void cast(gfx::Device& dev, const Frame& f, double within) { if (f.body==body_) all(dev,f,cast_,f.sunClip,false,within); }
    /// What is drawn after the sea: the whole of it with the eye under water; from above, in the dark, its own lights on the waves.
    struct Deep final : Layer {
        explicit Deep(DrifterLayer& o) : of(o) {} DrifterLayer& of; const char* name() const override { return "drifters, under water"; } int host() const override { return of.body_; }
        bool init(gfx::Device&) override { return true; } void shutdown(gfx::Device&) override {}
        void blend(gfx::Device& dev, const Frame& f) override { if (f.body!=of.body_) return; if (of.below()) of.all(dev,f,of.deep_,{},true,1e30,true); else if (of.dark(f)) of.all(dev,f,of.glow_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),true,1e30); }
    };
    void water(Undersea* u) { water_=u; }
    double nearest(int body, Vec, double) override { return body==body_ && seen_.on ? std::max(seen_.metres,.5) : 1e300; }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev); herds_.clear(); near_.clear(); asked_=-1e9; } }
    void shutdown(gfx::Device& dev) override { drop(dev); }

private:
    static constexpr std::uint64_t kCalled=~std::uint64_t(0);
    struct Herd { std::vector<One> all; bool here=false, asked=false; };
    bool dark(const Frame& f) const { const auto up=f.toSceneAxis(planet::normalize(f.eye)); return up.x*f.sun.x+up.y*f.sun.y+up.z*f.sun.z<.10; }
    bool below() const { return water_ && h_.submerged && h_.submerged(); }
    struct Near { One one; Pose pose; Vec at, x, y, z; double away=0, wide=1; int level=2; bool drawn=false; };
    struct Mesh { gfx::BufferHandle points, index; std::uint32_t count=0; };
    struct Block { float clip[16]; float4 x, y, z, at, move, look, stone, crust, flesh, leaf, glow; };
    Hooks h_; bool lean_=false, broken_=false, instant_=false, ready_=false; int body_=-1; std::optional<Kind> kind_; std::unordered_map<std::uint64_t,Herd> herds_; std::vector<Near> near_; Seen seen_; std::optional<Vec> called_; double dives_=40, now_=0, asked_=-1e9, radius_=6.4e6, idle_=0; Vec from_;
    Mesh mesh_[3]; gfx::PipelineHandle lit_, sheet_, cast_, deep_, glow_; Undersea* water_=nullptr; std::vector<gfx::ShaderHandle> shaders_; std::string error_;
    static double square(double x) { return x*x; }

    void tell(const Near& n, const Kind& k) {
        const double T=planet::Drifter::round_(n.one), t=now_+n.one.shift, x=t-std::floor(t/T)*T-planet::Drifter::leaves(n.one); using D=planet::Drifter;
        const State s=x<0 || x>D::kClose+D::kDown+D::kStay+D::kUp ? Afloat : x<D::kClose ? Closes : x<D::kClose+D::kDown ? Dives : x<D::kClose+D::kDown+D::kStay ? Below : Rises;
        seen_={true,n.away,2*k.radius*n.one.size,std::max(n.pose.sink-k.rise*n.one.size,0.),n.at+n.y*(k.rise*n.one.size),s,0};
    }
    /// The herds of the cells around the eye. Whether one is there is settled while it is far, so none comes or goes before the eye.
    void gather(const Frame& f) {
        asked_=now_; from_=f.eye; using D=planet::Drifter; const Kind& k=*kind_; const Vec up=planet::normalize(f.eye); const int level=D::level(radius_), n=1<<level; const double side=planet::Tile{0,level,0,0}.side(radius_), across=2*std::ldexp(1.,-level), keep=kSeen+side*1.6;
        std::erase_if(herds_,[&](const auto& h) { return h.second.all.empty() || planet::length(h.second.all[0].up*radius_-f.eye)>keep*1.3; });
        // The largest needs the most water under it, so where it has too little none of them is.
        const auto fits=[&](Herd& h, bool lives) { const auto w=h_.water(h.all[0].up); if (std::isnan(w.bed)) return; h.asked=true; h.here=lives && w.ice<=.02; for (const auto& o:h.all) { const double bed=h_.water(o.up).bed; h.here=h.here && !(bed>-k.room()*o.size); } };
        if (called_ && planet::length(*called_*radius_-f.eye)<kSeen) {
            auto& h=herds_[kCalled]; if (h.all.empty() || !h.asked) { h.all=D::around(k,*called_,D::mark({0,level,7,7},k.seed),radius_); auto& o=h.all[0]; const double T=D::round_(o), x=now_; o.shift=D::leaves(o)-dives_-x+std::ceil(x/T)*T; fits(h,true); } }
        double a, b; const int face=planet::faceOf(up,a,b), r=int(std::ceil(kSeen/side)), x0=int(std::floor((a+1)/across)), y0=int(std::floor((b+1)/across));
        const auto one=[&](const planet::Tile& t) {
            auto& h=herds_[std::uint64_t(t.face)<<56|std::uint64_t(t.x)<<28|std::uint64_t(t.y)]; if (h.all.empty()) h.all=D::herd(k,t,radius_); const Vec at=h.all[0].up;
            // The bed and the water are known better the nearer the eye is; close by nothing changes any more.
            if (h.asked && planet::length(at*radius_-f.eye)<kSettled) return; if (called_ && planet::length((at-*called_)*radius_)<2200) { h.asked=true; h.here=false; return; }
            const auto w=h_.water(at); fits(h,D::chance(t,k.seed)<D::share(w.plankton,w.ice)); };
        for (int y=y0-r;y<=y0+r;++y) for (int x=x0-r;x<=x0+r;++x) {
            if (x>=0 && y>=0 && x<n && y<n) { one({face,level,x,y}); continue; }
            double p, q; const int other=planet::faceOf(planet::onFace(face,-1+(x+.5)*across,-1+(y+.5)*across),p,q); if (other!=face) one({other,level,std::clamp(int((p+1)/across),0,n-1),std::clamp(int((q+1)/across),0,n-1)}); }
    }

    bool made() const { return lit_.valid(); }
    bool mesh(gfx::Device& dev, int level) {
        Mesh& m=mesh_[level]; if (m.points.valid()) return true; const auto b=DrifterBody::make(*kind_,level); gfx::BufferDesc d; d.size=b.points.size()*sizeof(DrifterPoint); d.data=b.points.data(); d.label="floater"; m.points=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=b.index.size()*4; d.data=b.index.data(); m.index=dev.createBuffer(d); m.count=std::uint32_t(b.index.size()); if (!m.points.valid() || !m.index.valid()) error_="floaters: "+std::string(dev.lastError()); return m.points.valid() && m.index.valid();
    }
    gfx::PipelineHandle pipe(gfx::Device& dev, const std::string& v, const std::string& p, int textures, int blocks, int kind, const char* label) {
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=p.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label; gfx::PipelineDesc q; q.shader=dev.createShader(s); if (!q.shader.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return {}; } shaders_.push_back(q.shader);
        q.stride=sizeof(DrifterPoint); q.indexType=gfx::IndexType::UInt32; q.cull=gfx::CullMode::None; q.label=label; q.attrCount=3; q.attrs[0]={0,gfx::VertexFormat::Float3,0}; q.attrs[1]={1,gfx::VertexFormat::Float3,12}; q.attrs[2]={2,gfx::VertexFormat::Float4,24};
        if (kind==1) { q.colorFormat=gfx::PixelFormat::RGBA16F; q.colorAttachmentCount=2; q.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (kind==2) { q.depthOnly=true; q.depthBiasConstant=2; q.depthBiasSlope=2.5f; } if (kind==3) { q.blend=gfx::BlendMode::Additive; q.depthWrite=false; }
        const auto h=dev.createPipeline(q); if (!h.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return h;
    }
    std::string sizes() const { return lean_ ? "#define SIZES 3\n" : "#define SIZES 6\n"; }
    static std::string block(int slot) { return "layout(std140) uniform U"+std::to_string(slot)+kBlock; }
    bool make(gfx::Device& dev) {
        const std::string own=block(0), head=std::string(kPlaceGlsl)+own;
        lit_=pipe(dev,head+h_.glsl+kMove+kVertex,own+h_.glsl+sizes()+kNoise+kSkin+kLit,h_.textures,3,0,"floater"); sheet_=pipe(dev,head+kMove+kBare,own+sizes()+kNoise+kSkin+kSheet,0,1,1,"floater, sheet"); cast_=pipe(dev,own+kMove+kCast,"void main(){}\n",0,1,2,"floater, shade");
        glow_=pipe(dev,head+h_.glsl+kMove+kGlowVertex,own+h_.glsl+sizes()+kNoise+kSkin+kGlow,h_.textures,3,3,"floater, lights");
        if (water_) deep_=pipe(dev,std::string(kPlaceGlsl)+Undersea::words()+block(4)+kMove+kDeepVertex,water_->optics()+block(4)+sizes()+kNoise+kSkin+kDeep,water_->textures(),5,0,"floater, under water");
        return lit_.valid() && sheet_.valid() && cast_.valid() && glow_.valid() && (!water_ || deep_.valid());
    }
    bool warm(gfx::Device& dev) {
        using S=gfx::Device::PipelineColorWarmStatus; bool all=true;
        for (auto p:{lit_,sheet_,cast_,glow_,deep_}) if (p.valid()) { const auto s=dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA16F); if (s==S::Failed) { error_="floaters: "+std::string(dev.lastError()); std::fprintf(stderr,"%s\n",error_.c_str()); broken_=true; return false; } all&=s==S::Ready; }
        return ready_=all;
    }
    void drop(gfx::Device& dev) {
        for (auto& m:mesh_) { if (m.points.valid()) dev.destroyBuffer(m.points); if (m.index.valid()) dev.destroyBuffer(m.index); m={}; } for (auto* p:{&lit_,&sheet_,&cast_,&deep_,&glow_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto s:shaders_) dev.destroyShader(s); shaders_.clear(); idle_=0; ready_=false;
    }
    void all(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, bool lit, double within, bool deep=false) const {
        if (near_.empty() || !pipe.valid()) return; bool any=false; const Kind& k=*kind_; Block b{}; std::copy(clip.m,clip.m+16,b.clip); const double pixel=2*std::tan(double(f.camera.fovY)*.5)/f.height; const bool under=below();
        const auto put=[](const std::array<float,3>& c, double w) { return float4{c[0],c[1],c[2],float(w)}; }; const auto axis=[&](Vec v, double w) { const auto q=deep ? aiverse::render::float3{float(v.x),float(v.y),float(v.z)} : f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        for (const auto& n:near_) {
            if (within<1e29 ? n.away>within : !n.drawn) continue; const Mesh& m=mesh_[within<1e29 ? (mesh_[1].points.valid() ? 1 : 2) : n.level]; if (!m.points.valid()) continue;
            if (!any) { dev.setPipeline(pipe); if (deep) water_->bind(dev,f); else if (lit && h_.bind) h_.bind(dev,f); any=true; }
            b.x=axis(n.x,k.radius); b.y=axis(n.y,pixel); b.z=axis(n.z,deep ? 1 : f.unit); const Vec o=n.at-f.eye; const auto at=deep ? aiverse::render::float3{float(o.x),float(o.y),float(o.z)} : f.toScene(n.at); b.at={at.x,at.y,at.z,float(n.pose.sink)}; b.move={float(std::fmod(now_+n.one.shift,4096.)),float(std::fmod(n.pose.stroke,1024.)),float(n.pose.strength),float(n.pose.open)};
            b.look={float(k.radius*(k.skirt-1)),float(k.lobes),float(n.pose.wet),float(n.one.seed%997)}; b.stone=put(k.stone,n.one.size); b.crust=put(k.crust,n.wide); b.flesh=put(k.flesh,k.rise); b.leaf=put(k.leaf,under ? 1 : 0); b.glow=put(k.glow,k.keel);
            dev.setUniforms(deep ? 4 : 0,&b,sizeof b); dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.index); dev.drawIndexed(m.count);
        }
    }

    // dX, dY, dZ: axes of the body in the scene; w: radius of the stone, a pixel at one metre, metres of a scene unit. dAt: its water line's middle in the scene, metres that lies under the sea.
    // dMove: seconds, strokes, their strength, how far the skirt is open. dLook: metres the skirt reaches past the stone, lappets, wetness, a number of its own. w of the colours: size, width across, rise, 1 with the eye under water, keel.
    static constexpr const char* kBlock=" { mat4 dClip; vec4 dX,dY,dZ,dAt,dMove,dLook,dStone,dCrust,dFlesh,dLeaf,dGlow; };\n";
    static constexpr const char* kMove=R"(
layout(location=0) in vec3 aAt; layout(location=1) in vec3 aN; layout(location=2) in vec4 aOwn;
float squeeze(float b){ b=fract(b); return smoothstep(0.,.26,b)*(1.-smoothstep(.30,.96,b)); }        // it closes fast and opens slowly
// The skirt rolls about the edge of the stone: from: where it begins, u: 0..1 along it.
vec3 rolled(vec3 p,float from,float u,inout vec3 n){ float r=length(p.xz), s=max(r-from,0.), S=dLook.x, t=dMove.x; vec2 out_=p.xz/max(r,1e-3); float a=atan(p.x,p.z);
  float all=.05+1.75*(1.-dMove.w)+.95*dMove.z*squeeze(dMove.y-u*.10)+.10*sin(t*.37+a*3.)*dMove.w, w=all*s/S, k=abs(w)<1e-3?1.:sin(w)/w, d=abs(w)<1e-3?w*.5:(1.-cos(w))/w;
  float y=p.y-s*d+u*dX.w*(.016*sin(a*5.-t*.55+u*5.)+.010*sin(a*9.+t*.8+u*9.)); p=vec3(out_.x*(min(r,from)+s*k),y,out_.y*(min(r,from)+s*k)); float nr=dot(n.xz,out_); vec2 side=n.xz-out_*nr; n=vec3(side.x,0.,side.y)+vec3(out_.x,0.,out_.y)*(nr*cos(w)+n.y*sin(w))+vec3(0.,n.y*cos(w)-nr*sin(w),0.); return p; }
// The place of a point in the axes of the body, metres.
vec3 moved(out vec3 n){ vec3 p=aAt; n=aN; int part=int(aOwn.x+.5); float t=dMove.x, R=dX.w, q=squeeze(dMove.y)*dMove.z;
  if(part==2) p=rolled(p,aOwn.y,aOwn.z,n);
  else if(part==4){ vec3 z=vec3(0.,1.,0.), root=vec3(p.x,p.y+0.,p.z), was=root; float u=aOwn.z, a=atan(p.x,p.z); root=rolled(vec3(p.x,-.16*dFlesh.w-R*.055,p.z),aOwn.w,.93,z); p.xz=root.xz+(was.xz-was.xz); p.y=aAt.y+root.y+.16*dFlesh.w+R*.055;
    vec2 e=vec2(sin(a),cos(a)); p.xz+=(e*(sin(t*.31+aOwn.y*40.-u*3.)*.13-.10*q)+vec2(e.y,-e.x)*sin(t*.23+aOwn.y*70.-u*4.)*.16)*R*u*(.35+.65*u); }
  else if(part==3){ float u=aOwn.z, i=aOwn.y, a=i*.7854; vec2 e=vec2(sin(a),cos(a)); p.xz+=(e*(.10*sin(t*.27+i*1.9-u*2.6)+.16*u*dMove.w-.20*q*u)+vec2(e.y,-e.x)*.12*sin(t*.21+i*2.7-u*3.1))*R*u*(.3+.7*u); p.y+=R*.05*q*(1.-u); }
  else if(part==1&&aOwn.z<=1.){ float s=length(p.xz)-aOwn.w; if(s>0.) p=rolled(p,aOwn.w,s/dLook.x,n); }
  else if(part==1&&aOwn.z>1.){ float u=aOwn.z-1.; p.xz*=1.-.16*q*u; p.y-=R*.05*q*u; }
  p.x*=dCrust.w; p.z/=dCrust.w; return p*dStone.w; }
vec3 stood(vec3 p){ return dAt.xyz+(dX.xyz*p.x+dY.xyz*p.y+dZ.xyz*p.z)/dZ.w; }
)";
    static constexpr const char* kCast="void main(){ vec3 n; gl_Position=dClip*vec4(stood(moved(n)),1.); }\n";
    static constexpr const char* kBare="out vec3 vRest,vAt,vN,vPos; out vec4 vOwn; void main(){ vec3 n; vAt=moved(n); vN=n; vRest=aAt; vOwn=aOwn; vPos=stood(vAt); gl_Position=dClip*vec4(place(vPos),1.); }\n";
    static constexpr const char* kVertex=R"(
out vec3 vRest,vAt,vN,vPos,vHaze,vLeft,vSun,vSky; out vec4 vOwn;
void main(){ vec3 n; vAt=moved(n); vN=n; vRest=aAt; vOwn=aOwn; vPos=stood(vAt); gl_Position=dClip*vec4(place(vPos),1.);
  float mu=dot(dY.xyz,aTo.xyz); airThrough(normalize(vPos),length(vPos)*dZ.w,vHaze,vLeft); vSun=airSunAt(aSize.x+max(vAt.y-dAt.w,1.),mu); vSky=airSky(mu)*.31830989; }
)";
    static constexpr const char* kNoise=R"(
float knot(ivec3 c){ uvec3 q=uvec3(c)*uvec3(1597334673u,3812015801u,2798796415u); uint h=(q.x^q.y^q.z)*1597334673u; h^=h>>15; h*=2246822519u; h^=h>>13; return float(h>>8)*1.1920929e-7-1.; }
vec4 knots(vec3 p){ vec3 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec3 c=ivec3(i);
  float a=knot(c), b=knot(c+ivec3(1,0,0)), e=knot(c+ivec3(0,1,0)), g=knot(c+ivec3(1,1,0)), h=knot(c+ivec3(0,0,1)), l=knot(c+ivec3(1,0,1)), m=knot(c+ivec3(0,1,1)), n=knot(c+1);
  float k1=b-a, k2=e-a, k3=h-a, k4=a-b-e+g, k5=a-e-h+m, k6=a-b-h+l, k7=-a+b+e-g+h-l-m+n;
  return vec4(d*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y),a+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z); }
)";
    // What it is made of at a point: colour, bent normal, how open to the sky, gloss, how much light goes through it, its own light.
    static constexpr const char* kSkin=R"(
in vec3 vRest,vAt,vN,vPos; in vec4 vOwn;
// Small lights, one in every square of side 1; round: how many squares go round before they come again, 0 none. At a distance their mean.
float dots(vec2 q,float round_,float salt,float foot){ vec2 i=floor(q), f=q-i; if(round_>0.) i.x=mod(i.x,round_); vec2 j=.5+.26*vec2(knot(ivec3(i,salt)),knot(ivec3(i,salt+31.))); float s=.17+.12*knot(ivec3(i,salt+63.)), e=max(foot,.07);
  return mix(smoothstep(s+e,s-e,length(f-j))*max(.45+.75*knot(ivec3(i,salt+95.)),0.),.05,smoothstep(.35,.9,foot)); }
// One of the eight rings under the stone, by q, a place about its middle in radii of the stone: height over the bell. near.x: 1 where its folds can be told apart, near.y the fine ones.
float organ(vec2 q,float id,vec2 near,out float x,out float turn){ q.y*=1.12; float s=id*2.4+dLook.w; turn=atan(q.x,q.y); x=(length(q)-.135*(1.+.13*sin(id*2.4+1.))-.005*sin(turn*5.+s)-.003*sin(turn*11.-s))/.038;
  float fold=cos(turn*34.+1.7*sin(turn*3.+s)+x*1.3), out_=smoothstep(-.6,1.1,x), ring=exp(-x*x), in_=smoothstep(-.7,-1.3,x)*smoothstep(-3.6,-1.4,x);
  return .010*ring+near.x*ring*(.0095*fold*(.35+.65*out_)-.0075*exp(-pow((x+.15+.12*fold)*3.4,2.)))+near.y*(.0016*ring*cos(turn*102.+x*2.5+3.*fold)+.0022*in_*cos(turn*60.+1.5*sin(turn*7.+s)+x*2.)); }
// The bell under the stone: canals to its edge that fork and are joined by a net, folds of muscle round it, warts, and round the middle eight rings, where it carries its brood.
void bell(vec3 p,float a,float q,float foot,float grain,inout vec3 g,inout vec3 c,inout float open,out float thin,out vec3 own){
  float time=dMove.x, e=a*1.2732395, id=mod(floor(e),8.), k=(fract(e)-.5)*.7853982, L=dLook.y, wob=.05*sin(q*17.+2.*sin(a*3.))+.03*sin(q*41.+dLook.w); vec3 side=vec3(cos(a),0.,-sin(a)), out_=vec3(sin(a),0.,cos(a)); vec2 at=vec2(k*q,q-.56), near=vec2(smoothstep(.016,.006,foot),smoothstep(.0055,.0020,foot));
  // Canals: one to a lappet, two from the half of the way, four near the edge. Every one a ridge with a pale wall.
  float w1=max(q,.08), h1=(abs(fract(a*L*.15915494+wob)-.5)-.5)*6.2831853/L*w1, h2=(abs(fract(a*L*.31830989+wob*1.7)-.5)-.5)*3.1415927/L*w1, h3=(abs(fract(a*L*.63661977+wob*2.6)-.5)-.5)*1.5707963/L*w1, thick=max(.0065,foot*.8);
  float vein=max(exp(-h1*h1/(thick*thick)),max(.8*exp(-h2*h2/(thick*thick*.45))*smoothstep(.40,.52,q),.65*exp(-h3*h3/(thick*thick*.25))*smoothstep(.66,.78,q)))*smoothstep(.10,.22,q);
  vec4 n=knots(p/(dX.w*.055)); float net=exp(-pow(n.w/.055,2.))*near.x*smoothstep(.18,.30,q), rough=grain+.35*n.w, muscle=cos((q+.006*sin(a*L))*170.), wart=smoothstep(.45,.75,knots(p/(dX.w*.021)+9.).w)*near.x;
  g+=side*(vein*.28*sign(sin(a*L+wob*6.2831853)))*near.x+out_*(.13*muscle*near.x*smoothstep(.35,.9,q))+n.xyz*.10*near.x*(net+.4);
  c*=(.42+.34*rough)*(1.+.10*muscle*near.x); c=mix(c,dLeaf.rgb*.55,.45*smoothstep(-.1,.6,n.w+.4*sin(q*23.+n.w*3.))); c=mix(c,dFlesh.rgb*1.45+.05,clamp(.70*vein+.35*net+.28*wart,0.,1.)); thin=.22;
  float run=.35+.65*pow(.5+.5*sin(q*26.-time*.8+2.*sin(a*2.)),3.), tiny=dots(vec2(a*L*6.,q*70.),L*12./2.,3.,foot*70.)*smoothstep(.12,.3,q); own=dGlow.rgb*(vein*(.10+.32*run)+.10*net+.55*tiny*run);
  float x, turn, r=length(at); if(r<.26){
    float h=organ(at,id,near,x,turn), z=max(foot*.6,.0011), x2, t2; vec2 d=vec2(organ(at+vec2(z,0.),id,near,x2,t2)-h,organ(at+vec2(0.,z),id,near,x2,t2)-h)/z; g+=(side*d.x+out_*d.y)*1.15;
    float ring=smoothstep(1.55,.75,abs(x)), core=smoothstep(-.8,-1.5,x), fold=.5+.5*cos(turn*34.+1.7*sin(turn*3.+id*2.4+dLook.w)+x*1.3), cleft=exp(-pow((x+.15+.24*(fold-.5))*3.4,2.)), hair=.5+.5*cos(turn*60.+1.5*sin(turn*7.+id*2.4+dLook.w)+x*2.);
    vec3 pulp=mix(dLeaf.rgb*.85+dGlow.rgb*.10,dFlesh.rgb*1.35+.05,near.x*(.65*fold*smoothstep(-.4,.9,x)+.10)); pulp*=1.45-near.x*(.70*cleft+.62*(1.-fold)); c=mix(c,pulp*(1.+.35*grain),ring); 
    c=mix(c,mix(dFlesh.rgb*.30,dFlesh.rgb*1.1,near.y*pow(hair,5.)*smoothstep(-3.6,-1.2,x)),core*.85*(1.-ring)); open*=1.-near.x*ring*(.45*cleft+.25*(1.-fold))-.40*core*(1.-ring);
    // The brood glows, every egg for itself; a brighter wave goes slowly round, in each ring with its own pace and sense.
    float way=mod(id,2.)<.5?1.:-1., wave=pow(.5+.5*cos(turn-way*time*(.22+.05*sin(id*3.7))+id*2.1),3.), eggs=dots(vec2((turn*.15915494+.5)*96.,x*4.6),96.,id+7.,foot*110.)*smoothstep(1.35,.6,abs(x)), bright=.65+1.7*wave;
    own=mix(own,vec3(0.),ring*.8+core*.5)+dGlow.rgb*(ring*bright*mix(.42,.16+.10*fold,near.x)+near.x*2.3*eggs*bright+.30*near.x*cleft*ring*bright+.22*near.y*pow(hair,8.)*core*(1.-ring)*smoothstep(-3.6,-1.2,x)*bright);
  } }
void skin(float foot,inout vec3 N,out vec3 c,out float open,out float gloss,out float thin,out vec3 own){
  int part=int(vOwn.x+.5); float R=dX.w, over=vAt.y-dAt.w, time=dMove.x; vec3 p=vRest+dLook.w*3.1, g=vec3(0.); float grain=0., l=R*.16; own=vec3(0.); thin=0.; gloss=.12; open=1.;
  if(part==0){
    for(int i=0;i<SIZES+2;i++,l*=.38){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec4 e=knots(p*vec3(1.,1.9,1.)/l+float(i)*13.); float s=e.w<0.?1.5:.7; g+=e.xyz*vec3(1.,1.9,1.)*w*.17*s; grain+=e.w*w*(i<2?.42:.26); }
    open=vOwn.y; float seam=1.-vOwn.w, mid=vOwn.z, bed=.5+.5*sin(vRest.y/dFlesh.w*34.+grain*2.2+knots(p/(R*.4)).w*3.), h=vRest.y/dFlesh.w;
    c=dStone.rgb*(1.+.55*grain)*mix(.78,1.18,bed*smoothstep(.35,.0,foot/R*30.)+.25)*mix(.80,1.12,mid); c=mix(c,dStone.rgb*1.7+.03,.45*smoothstep(.35,.8,grain+.45*N.y)); 
    // Its own growth: a crust of algae in the seams and wherever the sea wets the stone; pale lime at the tide line; a brown fringe under it.
    float wild=knots(p/(R*.085)).w, tide=smoothstep(.34,.06,h+.10*wild), green=clamp(seam*.75+tide*.95+.55*smoothstep(.25,.7,wild+.4*knots(p/(R*.3)+7.).w)*smoothstep(.45,.9,N.y),0.,1.); c=mix(c,dCrust.rgb*(.8+.5*grain+.3*wild),green*.82);
    float lime=smoothstep(.05,.02,abs(h-.095-.02*wild)); c=mix(c,vec3(.46,.44,.38)*(.8+.4*grain),lime*.55*smoothstep(.3,-.3,wild)); c=mix(c,dLeaf.rgb*.30,smoothstep(.02,-.08,h)*.75);
    float wet=max(dLook.z*(.65+.35*smoothstep(-.3,.4,wild+.8*seam)),smoothstep(1.6,.2,over-.5*wild)); if(over<0.) wet=1.; c*=mix(1.,.46,wet); gloss=mix(.10,.85,wet); open*=mix(1.,.55,seam*.6); }
  else {
    float a=atan(vRest.x,vRest.z), u=vOwn.z; l=R*.07; for(int i=0;i<SIZES-1;i++,l*=.40){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec4 e=knots(p/l+float(i)*17.); g+=e.xyz*w*.10; grain+=e.w*w*.4; } gloss=.7;
    if(part==1){ float ribs=.5+.5*cos(a*dLook.y*2.); c=mix(dFlesh.rgb*.75,dFlesh.rgb*1.15,ribs)*(1.+.3*grain); if(u>1.) bell(p,a,vOwn.w,foot/(R*dStone.w),grain,g,c,open,thin,own);
      else { c=mix(c,dCrust.rgb,.5*smoothstep(.3,.0,u)); thin=.15; own=dGlow.rgb*.10*pow(ribs,6.)*smoothstep(.2,.7,u); } }
    else if(part==2){
      // Veins run out from the stone and fork; between them, where the light is, the small algae live in spots that crowd toward the edge.
      float cell=a*dLook.y/6.2831853, x=abs(fract(cell)-.5)*2., ray=pow(1.-x,10.)+.8*pow(1.-abs(fract(cell*2.+.08*sin(u*9.))-.5)*2.,16.)*smoothstep(.2,.4,u)+.6*pow(1.-abs(fract(cell*4.+.12*sin(u*13.+cell))-.5)*2.,14.)*smoothstep(.5,.7,u);
      vec4 s=knots(vec3(vRest.x,0.,vRest.z)/(R*.038)); float spot=smoothstep(-.05,.30,s.w+.25*knots(p/(R*.014)).w), leaf=smoothstep(.02,.35,u)*(.55+.45*spot); c=mix(dFlesh.rgb*(1.+.25*grain),dLeaf.rgb*(1.15+.8*spot+.3*grain),leaf*.88); c=mix(c,dFlesh.rgb*1.25+.06,clamp(ray,0.,1.)*(vOwn.w<0.?.0:.62));
      float near=smoothstep(.016,.006,foot/(R*dStone.w)), low=vOwn.w<0.?1.:0., rib=sin(u*95.+1.2*sin(a*dLook.y)+.8*s.w); c*=1.+near*(.05+.09*low)*rib*smoothstep(.02,.12,u); g+=vec3(sin(a),0.,cos(a))*(near*(.05+.10*low)*cos(u*95.+1.2*sin(a*dLook.y)+.8*s.w)*smoothstep(.02,.12,u))+s.xyz*.05*near;
      float edge=smoothstep(.93,.985,u); c=mix(c,dFlesh.rgb*1.5+.10,edge*.8); thin=mix(.35,.9,u)*(1.-low*(.72*clamp(1.6*ray,0.,1.)+.16*smoothstep(-.1,.35,s.w))); c*=1.-.25*low; g+=vec3(cos(a),0.,-sin(a))*(ray*.2); own=dGlow.rgb*(.42*clamp(ray,0.,1.)*smoothstep(.0,.3,u)*(.55+.45*sin(u*16.-time*.9))+.9*edge*(.6+.4*sin(a*dLook.y+time*.5))+.30*spot*smoothstep(.3,.9,u)); }
    else if(part==3){ float b=vOwn.w, frill=pow(.5+.5*cos(b*3.+u*11.+vOwn.y),2.); c=mix(dFlesh.rgb*.62,mix(dFlesh.rgb*1.35+.05,dLeaf.rgb*1.3,.30),frill)*(1.+.45*grain); open=mix(.45,1.,frill); thin=.30+.5*frill; own=dGlow.rgb*(.55*pow(frill,3.)*(.4+.6*pow(.5+.5*sin(u*24.-time*1.1+vOwn.y*2.),3.))+.04);
      // The frills are pleated across and set with small mouths, each with a light of its own.
      float f=foot/(R*dStone.w), near=smoothstep(.014,.005,f), fine=smoothstep(.005,.0018,f), way=u*210.+2.2*sin(b*3.+u*11.+vOwn.y)+1.5*sin(u*37.+vOwn.y*3.), pleat=cos(way), hem=cos(b*30.+u*40.+3.*pleat); vec3 round_=vec3(sin(b),0.,cos(b)), side=vec3(cos(b),0.,-sin(b));
      g+=vec3(0.,1.,0.)*(near*.42*sin(way)*(.3+.7*frill))+side*(fine*.30*sin(b*30.+u*40.+3.*pleat)); c*=1.+near*.38*pleat*(.4+.6*frill)+fine*.16*hem; open*=1.-near*.30*(.5-.5*pleat); float mouth=dots(vec2(b*3.8197186,u*105.),24.,vOwn.y+17.,f*55.); c=mix(c,dFlesh.rgb*1.6+.08,.6*near*mouth); own+=dGlow.rgb*near*mouth*(.35+.9*pow(.5+.5*sin(u*24.-time*1.1+vOwn.y*2.),3.)); }
    else { c=dFlesh.rgb*1.1; thin=.9; own=dGlow.rgb*(.35+.65*pow(.5+.5*sin(vOwn.z*22.-time*1.4+vOwn.y*30.),6.)); g=vec3(0.); } }
  N=normalize(N-(g-N*dot(g,N))*(part==0?.85:.7)); }
)";
    // The body without light, for the water that lies over it. With the eye under water the second sheet holds the normal instead of what clouds the water.
    static constexpr const char* kSheet=R"(
layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ mat3 m=mat3(dX.xyz,dY.xyz,dZ.xyz); vec3 N=normalize(vN), c, own; if(dot(m*N,vPos)>0.) N=-N; float open, gloss, thin; skin(length(vPos)*dZ.w*dY.w*2.,N,c,open,gloss,thin,own); o=vec4(clamp(c*mix(.55,1.,open),0.,1.),vAt.y-dAt.w); oMarks=dLeaf.w>.5?vec4(m*N*.5+.5,1.):vec4(0.); }
)";
    static constexpr const char* kLit=R"(
#define DRIFTER_GLOW 1.6
in vec3 vHaze,vLeft,vSun,vSky; layout(location=0) out vec4 o;
void main(){ mat3 m=mat3(dX.xyz,dY.xyz,dZ.xyz); vec3 S=aTo.xyz*m, V=-normalize(vPos)*m, F=normalize(vN), N, c, own; if(dot(F,V)<0.) F=-F; N=F; float dist=length(vPos)*dZ.w, open, gloss, thin, over=vAt.y-dAt.w; skin(dist*dY.w/max(dot(F,V),.3),N,c,open,gloss,thin,own);
  float mu=S.y, nl=dot(N,S), day=smoothstep(-.02,.04,mu), shade=drifterShade(vPos)*day; vec3 E=vSun*shade, L;
  vec3 dry=c*(E*max(nl,0.)*.31830989*mix(.45,1.,open)+vSky*open*(.62+.38*N.y)+(vSun*max(S.y,0.)*.31830989+vSky)*vec3(.03,.045,.05)*(1.-.7*N.y));
  if(gloss>.2){ vec3 H=normalize(V+S); float r=mix(.55,.22,gloss), a2=r*r*r*r, nh=max(dot(N,H),0.), D=a2/(3.14159*pow(nh*nh*(a2-1.)+1.,2.)), fr=.02+.98*pow(1.-max(dot(V,H),0.),5.), rim=.02+.98*pow(1.-max(dot(N,V),0.),5.); dry+=gloss*(E*min(D,30.)*fr*max(nl,0.)*.25/max(dot(N,V),.2)+vSky*rim*.55*open); }
  L=dry; float deep=smoothstep(.25,-.6,over);
  if(deep>0.){
    // Under the waves: the sun bent and spread, light of the whole surface from above, a little from the depth. The roof of stone throws its shade on all that hangs below it.
    // What the water takes on the way down and to the eye is the sea's (Sea.h).
    vec3 B=S*.75; B=normalize(vec3(B.x,sqrt(max(1.-dot(B.xz,B.xz),.05)),B.z)); vec3 whole=vSky+vSun*max(S.y,0.)*.31830989*day; float R=dX.w*dStone.w, roof=1.;
    if(vOwn.x>.5){ float y=-.10*dFlesh.w*dStone.w; if(vAt.y<y){ vec2 q=vAt.xz+B.xz*((y-vAt.y)/B.y); roof=smoothstep(.86,1.06,length(q)/R); float below=clamp((y-vAt.y)/R,0.,2.), r=length(vAt.xz)/R; open*=mix(1.,.35+.65*smoothstep(.55,1.35,r+.30*below),smoothstep(0.,.05,below)); } }
    float up=dot(N,B), rim=1.-abs(dot(F,V)); vec3 through=c*(.6+.8*c/max(max(c.r,max(c.g,c.b)),.01)), W=c*(E*max(S.y,.12)*.31830989*(.90*max(up,0.)+.10)*roof+vSky*open*(.40+.42*N.y)+whole*vec3(.06,.13,.16)*(1.-.5*N.y)*(.4+.6*open));
    W+=through*thin*(E*max(S.y,.12)*.31830989*(.75*max(-up,0.)+.35*pow(max(dot(-V,B),0.),3.))*roof+vSky*.35*max(-N.y,0.)*open); W+=whole*vec3(.05,.10,.12)*rim*rim*gloss*.6*open; L=mix(L,W,deep); }
  // Its lights: nothing by day, in the dusk and under a deep sea they are what is left to see.
  float dark=1.-smoothstep(-.16,.10,mu); L+=own*dark*DRIFTER_GLOW*(vOwn.x<.5?0.:1.);
  if(aTorch.x>0.) L+=c*(torchLight(vPos*dZ.w,m*N)+torchBack(vPos*dZ.w,m*N));
  o=vec4(rtsEncodeScene(L*vLeft+vHaze),1.); }
)";
    // The sheet the sea refracts knows no light of its own, so in the dark the lights are laid on the waves: every point where its ray leaves the water.
    static constexpr const char* kGlowVertex=R"(
out vec3 vRest,vAt,vN,vPos,vLeft; out vec4 vOwn;
void main(){ vec3 n, haze; vAt=moved(n); vN=n; vRest=aAt; vOwn=aOwn; vPos=stood(vAt); float over=vAt.y-dAt.w, eye=dAt.w-dot(dAt.xyz,dY.xyz)*dZ.w; vec3 at=vPos; if(over<1.5&&eye>2.) at*=(eye-1.5)/(eye-over);
  gl_Position=vOwn.x<.5?vec4(0.,0.,2.,1.):dClip*vec4(place(at),1.); airThrough(normalize(at),length(at)*dZ.w,haze,vLeft); }
)";
    static constexpr const char* kGlow=R"(
#define DRIFTER_NIGHT .26
in vec3 vLeft; layout(location=0) out vec4 o;
void main(){ mat3 m=mat3(dX.xyz,dY.xyz,dZ.xyz); vec3 V=-normalize(vPos)*m, N=normalize(vN), c, own; float open, gloss, thin, deep=max(dAt.w-vAt.y,0.); if(dot(N,V)<0.) N=-N; skin(length(vPos)*dZ.w*dY.w*2.,N,c,open,gloss,thin,own);
  float dark=1.-smoothstep(-.16,.10,dot(dY.xyz,aTo.xyz)), way=deep/max(V.y,.45); o=vec4(rtsEncodeScene(own*dark*DRIFTER_NIGHT*exp(-vec3(.20,.050,.025)*way)*vLeft),1.); }
)";
    static constexpr const char* kDeepVertex=R"(
out vec3 vRest,vAt,vN,vPos; out vec4 vOwn;
void main(){ vec3 n; vAt=moved(n); vN=n; vRest=aAt; vOwn=aOwn; vPos=stood(vAt); vec3 g=vPos/lUnit.x; gl_Position=lClip*vec4(lUnit.y>.5?place(g):g,1.); }
)";
    // With the eye in the water: the light is that of Undersea.h, the lamp too. A body a hundred metres across drowns in water one sees thirty metres through, so for this
    // body alone the water between it and the eye is half as thick and never thicker than that of a clear sea, or a bloom of plankton, which it lives on, would hide it at five metres: a licence of the drawing, docs/drifters.md says so.
    static constexpr const char* kDeep=R"(
void main(){ mat3 m=mat3(dX.xyz,dY.xyz,dZ.xyz); float t=length(vPos), open, gloss, thin, over=vAt.y-dAt.w; if(over>.6) discard; vec3 V=-(vPos/t)*m, F=normalize(vN), N, c, own; if(dot(F,V)<0.) F=-F; N=F; skin(t*dY.w/max(dot(F,V),.3),N,c,open,gloss,thin,own);
  // The roof of stone keeps the sun from all that hangs below it.
  vec3 B=sunUnder(uUp.xyz)*m; float R=dX.w*dStone.w, roof=1., y=-.10*dFlesh.w*dStone.w; if(vOwn.x>.5&&vAt.y<y){ vec2 q=vAt.xz+B.xz*((y-vAt.y)/max(B.y,.3)); float below=clamp((y-vAt.y)/R,0.,2.), r=length(vAt.xz)/R; roof=smoothstep(.86,1.06,length(q)/R); open*=mix(1.,.35+.65*smoothstep(.55,1.35,r+.30*below),smoothstep(0.,.05,below)); }
  vec3 day, lamp, day2, lamp2; lNet=vOwn.x<.5?1.:roof*smoothstep(-.1,.4,N.y); lit(c,m*N,vPos,open,gloss,day,lamp); day*=.30+.70*roof; vec3 thro=c*(.6+.8*c/max(max(c.r,max(c.g,c.b)),.01)); lNet=.22*roof; lit(thro,-(m*N),vPos,open,0.,day2,lamp2); day+=day2*thin*(.25+.75*roof)*1.25; lamp+=lamp2*thin*.6;
  own*=(.55+2.4*lAim.w)*(vOwn.x<.5?0.:1.); float w=t*.5; vec3 T=exp(-min(uLost.rgb,vec3(.36,.080,.055))*w), glow=waterGlow(vPos/t,t*.62,uKd.w,uUp.xyz,daylight(uA.w,uSun.w));
  o=vec4(seaOut((day*T+glow)*eyeAt()+(lamp+own)*T),1.); }
)";
};

} // namespace genesis::world
