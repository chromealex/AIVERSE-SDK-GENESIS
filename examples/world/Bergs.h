#pragma once
// Icebergs of a sea as solid bodies: a layer of the world viewer. The shapes and their places come from examples/planet/Iceberg.h,
// here is what stands around the eye, how fine each part of it is, and the light on it. No engine edits, only its public RHI.
//
//   places    four sizes of cells on the planet; what the map of the sea ice, the known ways of bergs and the depth allow. The same place always holds the same berg
//   parts     each berg is a tree of cubes, finer towards the eye: a triangle is about four pixels at any distance, the shader draws the rest
//   work      parts are made by the workers (wants(), then give(); a tile there is a part, bergTile()), or with instant() here and at once
//
// Under the water the bergs are ordinary bodies too: they go into the sheet of the ground, so the sea refracts them (Sea.h).
#include "../planet/Bergways.h"
#include "../planet/Iceberg.h"
#include "Ice.h"
#include "Volume.h"
#include <cstring>
#include <functional>
#include <list>
#include <unordered_map>

namespace genesis::world {

class Bergs final : public Layer {
public:
    struct Water { double bed=-4000, ice=0; planet::Haunt haunt{}; };      // height of the bed over the sea, share of the sea under ice, bergs that come here without any (Bergways.h)
    struct Hooks {
        /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h, textures from slot `first`) and
        /// float bergShade(vec3 place, vec3 up): 1 in the sun. bind() sets its textures and blocks; U0 is ours.
        std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind;
        std::function<Water(Vec direction)> water;
    };
    explicit Bergs(Hooks h) : h_(std::move(h)) {}
    const char* name() const override { return "bergs"; }
    void instant(bool on) { instant_=on; }
    void set(int body, double sea=0, std::uint32_t seed=planet::kBergsOfEarth) { if (body==body_ && sea==sea_) return; body_=body; sea_=sea; seed_=seed; drop_=true; }
    int bergs() const { return int(shown_.size()); }
    int parts() const { return int(draw_.size()); }
    /// The nearest berg at least so long: where it floats, from the planet's centre, and its length. length 0: none around.
    struct Found { Vec at; double length=0; };
    Found closest(double least) const { for (const Body* b:near_) if (b->place.seed.length>=least) return {b->at,b->place.seed.length}; return {}; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(kPlaceGlsl)+kBlock, vs=head+h_.glsl+kVertex, fs=std::string(kBlock)+h_.glsl+kIceGlsl+kFragment;
        const std::string sheetV=head+kBare, sheetF=std::string(kBlock)+kIceGlsl+kSheet;
        const auto make=[&](const std::string& v, const std::string& f, int textures, int blocks, const char* label, int kind) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc p; p.shader=dev.createShader(s); if (!p.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(p.shader);
            p.stride=sizeof(planet::BergPoint); p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.label=label; p.attrCount=3;
            p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16};
            if (kind==1) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind==2) { p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(p); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        lit_=make(vs,fs,h_.textures,3,"icebergs",0); bare_=make(sheetV,sheetF,0,1,"icebergs sheet",1); cast_=make(std::string(kBlock)+kCast,"void main() {}\n",0,1,"icebergs shadow",2);
        return lit_.valid() && bare_.valid() && cast_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        if (drop_) { for (auto& [k,b]:all_) free(dev,b); all_.clear(); made_.clear(); near_.clear(); drop_=false; stale_=-1e9; }
        radius_=f.radius+sea_; now_+=std::max(double(f.dt),1e-3); wish_.clear(); shown_.clear(); wanted_=have_=0;
        if (f.pixels<40 || !h_.water) return;
        const Lens lens=Lens::of(f); const double pixel=2*lens.wide[1]/f.height;
        gather(f,pixel);
        for (Body* b:near_) shown_.push_back(b);
        for (int round=0;round<30;++round) {
            wish_.clear(); draw_.clear(); wanted_=have_=0;
            for (Body* b:shown_) choose(f,lens,pixel,*b);
            if (wish_.empty() || !instant_) break;
            for (const auto& w:wish_) {
                const planet::BergPart part{w.body->place.seed,w.level,w.x,w.y,w.z};
                const auto m=planet::meshPart(shape(part.berg),part); put(dev,*w.body,part,m.points.data(),m.points.size(),m.index.data(),m.index.size());
            }
        }
        trim(dev);
    }
    void wants(std::vector<Want>& out) override {
        if (!instant_) for (const auto& w:wish_) out.push_back({body_,planet::bergTile({w.body->place.seed,w.level,w.x,w.y,w.z},w.body->size,w.body->shelves),w.weight});
        wish_.clear();
    }
    /// A part from a worker. Nothing in it is an answer too: no ice there.
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_ || drop_) return;
        const auto part=planet::bergPartOf(t); std::uint32_t n=0; if (size>4) std::memcpy(&n,bytes,4);
        const std::size_t points=4+n*sizeof(planet::BergPoint); if (points>size) return;
        for (Body* b:near_) if (b->place.seed.seed==part.berg.seed && b->place.seed.length==part.berg.length) { put(dev,*b,part,bytes+4,n,bytes+points,n ? (size-points)/2 : 0); return; }
    }

    /// Every berg around the eye as a whole, also what is out of the picture, with Frame::sunClip into a map of depths.
    void cast(gfx::Device& dev, const Frame& f, double within) {
        if (f.body!=body_) return;
        std::vector<Shown> whole; for (const Body* b:shown_) if (planet::length(b->at-f.eye)-b->half<within) if (const auto i=b->nodes.find(key(0,0,0,0));i!=b->nodes.end() && i->second.count) whole.push_back({b,&i->second,{},planet::bergStep(b->place.seed.length,0)});
        whole.swap(draw_); all(dev,f,cast_,f.sunClip,within,false); whole.swap(draw_);
    }
    bool around(const Frame& f, double reach) const { for (const Body* b:near_) if (planet::length(b->at-f.eye)-b->half<reach) return true; return false; }
    /// No way through the ice: the place (from the planet's centre), moved out of it and `room` metres off its walls.
    Vec push(Vec place, double room) {
        for (Body* b:near_) {
            const double reach=b->half*1.6+room; Vec d=place-b->at; if (planet::dot(d,d)>reach*reach) continue;
            const auto& s=shape(b->place.seed); const double step=std::max(.25,b->place.seed.length*.004), e=step*1.5;
            for (int round=0;round<6;++round) {
                d=place-b->at; const double q[3]={planet::dot(d,b->x),planet::dot(d,b->y),planet::dot(d,b->z)}; planet::Vec3<planet::Real> P;
                for (int l=0;l<planet::kLanes;++l) { const int a=l>>1; P.x[l]=float(q[0]+(a==0 ? l&1 ? -e : e : 0)); P.y[l]=float(q[1]+(a==1 ? l&1 ? -e : e : 0)); P.z[l]=float(q[2]+(a==2 ? l&1 ? -e : e : 0)); }
                const auto f=s.solid(P,step); const double here=double(f[6]); if (here>=room) break;
                Vec out=b->x*double(f[0]-f[1])+b->y*double(f[2]-f[3])+b->z*double(f[4]-f[5]); const double n=planet::length(out); out=n>1e-9 ? out*(1/n) : planet::normalize(d);
                place=place+out*((room-here)*1.05+.01);
            }
        }
        return place;
    }
    /// Height over the still sea of the ice that stands in a direction; -1e9: none.
    double top(Vec direction) {
        const double R=radius_; for (Body* b:near_) {
            const Vec d=direction*R-b->at; if (planet::dot(d,d)>b->half*b->half*2) continue;
            const auto& s=shape(b->place.seed); const double step=std::max(.25,b->place.seed.length*.004), x=planet::dot(d,b->x), z=planet::dot(d,b->z), high=s.top(); double was=high;
            for (int k=0;k<6;++k) { planet::Vec3<planet::Real> P; for (int l=0;l<planet::kLanes;++l) { P.x[l]=float(x); P.z[l]=float(z); P.y[l]=float(high*(1-(k*planet::kLanes+l)/(6.*planet::kLanes))); }
                const auto f=s.solid(P,step); for (int l=0;l<planet::kLanes;++l) { if (f[l]<0) return was; was=double(P.y[l]); } }
        }
        return -1e9;
    }

    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) all(dev,f,bare_,clip,1e30,false); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body==body_) all(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),1e30,true);
    }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && f.column.still()) all(dev,f,cast_,f.sunClip,4000,false); }
    void casts(const Frame& f, Casts& out) override {
        if (f.body==body_) for (const auto& s:draw_) if (planet::length(s.body->at-f.eye)-s.body->half<4000 && log_.tell(std::uint64_t(reinterpret_cast<std::uintptr_t>(s.node)),f.eye)) out.changed.push_back({s.body->at,s.body->half});
        log_.sweep();
    }
    int host() const override { return body_; }
    double ready() const override { return wanted_ ? double(have_)/wanted_ : 1; }
    void shutdown(gfx::Device& dev) override {
        for (auto& [k,b]:all_) free(dev,b);
        all_.clear(); near_.clear(); shown_.clear(); draw_.clear(); made_.clear();
        for (auto* p:{&lit_,&bare_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear();
    }

private:
    static constexpr double kPixels=4, kFinest=.02, kLeast=2.2;     // of a triangle; metres of a cell; pixels of the smallest berg shown
    struct Node { gfx::BufferHandle points, index; std::uint32_t count=0; bool ready=false; double seen=0; };
    struct Body {
        planet::BergPlace place; Vec at, x, y, z; double half=0, checked=-1e9; bool here=false, shelves=false; int size=0;
        std::unordered_map<std::uint64_t,Node> nodes;
    };
    struct Wish { Body* body; int level, x, y, z; double weight; };
    struct Shown { const Body* body; const Node* node; Vec middle; double step; };
    struct Uniforms { float clip[16]; float4 x, y, z, at, middle, up; };      // axes of the berg in the scene; w of x, y, z: step of the mesh, a pixel at one metre, metres in a scene unit

    static std::uint64_t key(int l, int x, int y, int z) { return std::uint64_t(l)<<57|std::uint64_t(x)<<38|std::uint64_t(y)<<19|std::uint64_t(z); }
    static void free(gfx::Device& dev, Body& b) { for (auto& [k,n]:b.nodes) { if (n.points.valid()) dev.destroyBuffer(n.points); if (n.index.valid()) dev.destroyBuffer(n.index); } b.nodes.clear(); }

    /// The bergs near enough to be seen. Asked anew when the eye has gone a part of a cell, and in turn, because tiles of the ground arrive.
    void gather(const Frame& f, double pixel) {
        const double high=std::max(f.altitude,0.0); if (std::fabs(now_-stale_)<.5 && planet::length(f.eye-from_)<std::max(20.0,high*.1)) return;
        stale_=now_; from_=f.eye; near_.clear(); const Vec up=planet::normalize(f.eye); const double R=f.radius+sea_, horizon=std::sqrt(2*R*high+high*high)+30000; std::vector<const Body*> large;
        for (const int s:{3,0,1,2}) {        // the great ones first: the others keep clear of them
            const auto& c=planet::kBergCells[s]; const int level=planet::bergLevel(c,R); const double side=planet::Tile{0,level,0,0}.side(R), far=std::min({c.most/(pixel*kLeast),side*(s ? 14 : 20),horizon}); if (high>far) continue;
            const int r=int(std::ceil(far/side))+1; const double across=2*std::ldexp(1.0,-level); double a, b; const int face=planet::faceOf(up,a,b); const int n=1<<level; const std::size_t first=large.size();
            const auto one=[&](int fc, int x, int y) {
                Body& k=all_[std::uint64_t(s)<<60|std::uint64_t(fc)<<56|std::uint64_t(x)<<28|std::uint64_t(y)];
                if (k.checked<-1e8) { k.place=planet::bergAt(s,{fc,level,x,y},seed_,k.shelves=planet::Tile{fc,level,x,y}.at(.5,.5).y<0); k.size=s; k.checked=-1e8+1; }
                if (k.place.chance>=c.share) return;
                k.at=k.place.up*R; const double d=planet::length(k.at-f.eye), length=k.place.seed.length; if (d-length>far || length/std::max(d-length,1.0)<pixel*kLeast) return;
                if (now_-k.checked>2) { const Water w=h_.water(k.place.up); k.checked=now_; const double ice=std::clamp((w.ice-.01)/.14,0.0,1.0);
                    const double deep=s==3 ? planet::bergDraught(k.place.seed) : length*(s ? .6 : .45);
                    k.here=k.place.chance<c.share*(s==3 ? std::max(ice*.3,w.haunt.great) : std::max(ice,w.haunt.many)) && w.bed<-deep-3;
                    for (const Body* o:large) if (k.here && planet::length(o->at-k.at)<(o->place.seed.length+length)*.62) k.here=false;
                    const Vec east=planet::normalize(planet::cross({0,1,0},k.place.up)), north=planet::cross(k.place.up,east); k.y=k.place.up; k.x=east*std::cos(k.place.turn)+north*std::sin(k.place.turn); k.z=planet::cross(k.x,k.y); k.half=planet::bergHalf(length); }
                if (k.here) { near_.push_back(&k); large.push_back(&k); }
            };
                        // Cells around the eye; past the edge of its face a cell is found again on the neighbour.
            const int x0=int(std::floor((a+1)/across)), y0=int(std::floor((b+1)/across));
            for (int y=y0-r;y<=y0+r;++y) for (int x=x0-r;x<=x0+r;++x) {
                if (x>=0 && y>=0 && x<n && y<n) { one(face,x,y); continue; }
                double p, q; const int other=planet::faceOf(planet::onFace(face,-1+(x+.5)*across,-1+(y+.5)*across),p,q); if (other==face) continue;
                one(other,std::clamp(int((p+1)/across),0,n-1),std::clamp(int((q+1)/across),0,n-1));
            }
        }
        std::sort(near_.begin(),near_.end()); near_.erase(std::unique(near_.begin(),near_.end()),near_.end());
        std::sort(near_.begin(),near_.end(),[&](const Body* a, const Body* b) { return planet::length(a->at-f.eye)<planet::length(b->at-f.eye); });
        if (all_.size()>60000) std::erase_if(all_,[](const auto& k) { return k.second.nodes.empty() && !k.second.here; });
    }

    void choose(const Frame& f, const Lens& lens, double pixel, Body& b) {
        const Vec to=f.eye-b.at, eye{planet::dot(to,b.x),planet::dot(to,b.y),planet::dot(to,b.z)};
        const auto seen=[&](Vec mid, double reach) {
            const Vec d=b.at+b.x*mid.x+b.y*mid.y+b.z*mid.z-f.eye; const double back=-planet::dot(lens.z,d); if (back<-reach) return false;
            for (int i=0;i<2;++i) { const double w=lens.wide[i], v=planet::dot(i ? lens.y : lens.x,d)-double(lens.wide[2+i])*w*back; if (std::fabs(v)-w*back>reach*std::sqrt(1+w*w)) return false; }
            return true;
        };
        const auto want=[&](int l, int x, int y, int z, double weight) -> bool {
            Node& n=b.nodes[key(l,x,y,z)]; n.seen=now_; if (n.ready) return true;
            wish_.push_back({&b,l,x,y,z,weight}); return false;
        };
        const auto walk=[&](auto&& self, int l, int x, int y, int z) -> void {
            const double size=2*b.half*std::ldexp(1.0,-l), step=planet::bergStep(b.place.seed.length,l); const Vec mid{-b.half+(x+.5)*size,-b.half+(y+.5)*size,-b.half+(z+.5)*size};
            const Node& n=b.nodes[key(l,x,y,z)]; if (n.ready && !n.count) return;
            const bool view=seen(mid,size*.95); if (l>0 && !view) return;
            const auto off=[&](double e, double m) { return std::max(std::fabs(e-m)-size*.5,0.0); }; const double d=std::hypot(off(eye.x,mid.x),off(eye.y,mid.y),off(eye.z,mid.z));
            if (l<planet::kBergLevels && step>kFinest && step>std::max(d,.05)*pixel*kPixels && view) {
                bool all=true; ++wanted_; for (int c=0;c<8;++c) all&=want(l+1,2*x+(c&1),2*y+(c>>1&1),2*z+(c>>2),1/(d+1));
                have_+=all; if (all) { for (int c=0;c<8;++c) self(self,l+1,2*x+(c&1),2*y+(c>>1&1),2*z+(c>>2)); return; }
            }
            draw_.push_back({&b,&n,mid,step});
        };
        ++wanted_; if (want(0,0,0,0,b.place.seed.length*.05/(planet::length(to)+1))) { ++have_; walk(walk,0,0,0,0); }
    }

    const planet::IcebergShape& shape(const planet::BergSeed& s) {
        for (auto i=made_.begin();i!=made_.end();++i) if (i->seed()==s.seed && i->length()==s.length) { made_.splice(made_.begin(),made_,i); return made_.front(); }
        made_.emplace_front(s.kind,s.seed,s.length); if (made_.size()>64) made_.pop_back();
        return made_.front();
    }
    void put(gfx::Device& dev, Body& b, const planet::BergPart& p, const void* points, std::size_t many, const void* index, std::size_t count) {
        Node& n=b.nodes[key(p.level,p.x,p.y,p.z)]; if (n.ready) return;
        n.ready=true; n.seen=now_; n.count=std::uint32_t(count); if (!count) return;
        gfx::BufferDesc d; d.size=many*sizeof(planet::BergPoint); d.data=points; d.label="iceberg"; n.points=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=count*2; d.data=index; n.index=dev.createBuffer(d); ++held_;
        if (!n.points.valid() || !n.index.valid()) n.count=0;
    }
    void trim(gfx::Device& dev) {
        if (held_<2500) return;
        for (auto& [k,b]:all_) for (auto i=b.nodes.begin();i!=b.nodes.end();) {
            Node& n=i->second; if (now_-n.seen<4) { ++i; continue; }
            if (n.count) --held_;
            if (n.points.valid()) dev.destroyBuffer(n.points);
            if (n.index.valid()) dev.destroyBuffer(n.index);
            i=b.nodes.erase(i);
        }
        draw_.erase(std::remove_if(draw_.begin(),draw_.end(),[&](const Shown& s) { return now_-s.node->seen>=4; }),draw_.end());
    }

    void all(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, double within, bool lit) const {
        if (draw_.empty() || !pipe.valid()) return;
        dev.setPipeline(pipe); if (lit && h_.bind) h_.bind(dev,f);
        const double pixel=2*std::tan(double(f.camera.fovY)*.5)/f.height; Uniforms u{}; std::copy(clip.m,clip.m+16,u.clip); const Body* was=nullptr;
        for (const auto& s:draw_) {
            const Body& b=*s.body; if (planet::length(b.at-f.eye)-b.half>within || (!lit && !f.column.meets(b.at-f.eye,b.half))) continue;
            if (&b!=was) { const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; }; u.x=axis(b.x,0); u.y=axis(b.y,pixel); u.z=axis(b.z,f.unit); was=&b; }
            u.x.w=float(s.step); const auto at=f.toScene(b.at+b.x*s.middle.x+b.y*s.middle.y+b.z*s.middle.z); u.at={at.x,at.y,at.z,0}; u.middle=pack(s.middle);
            dev.setUniforms(0,&u,sizeof(u)); dev.setVertexBuffer(s.node->points); dev.setIndexBuffer(s.node->index); dev.drawIndexed(s.node->count);
        }
    }

    CastLog log_; Hooks h_; int body_=-1; double sea_=0, radius_=1; std::uint32_t seed_=11; bool instant_=false, drop_=true;
    double now_=0, stale_=-1e9; Vec from_; int wanted_=0, have_=0, held_=0;
    std::unordered_map<std::uint64_t,Body> all_; std::vector<Body*> near_, shown_; std::vector<Wish> wish_; std::vector<Shown> draw_; std::list<planet::IcebergShape> made_;
    gfx::PipelineHandle lit_, bare_, cast_; std::vector<gfx::ShaderHandle> shaders_; std::string error_;

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 bClip; vec4 bX,bY,bZ,bAt,bMiddle,bUp; };\n#define B_STEP bX.w\n#define B_PIXEL bY.w\n#define B_UNIT bZ.w\n";
    static constexpr const char* kBare=R"(
layout(location=0) in vec3 aPlace; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aLook; out vec3 vAt,vNormal,vLook,vPos;
void main(){ vAt=bMiddle.xyz+aPlace; vNormal=aNormal.xyz*255./127.; vNormal-=step(1.0001,vNormal)*(256./127.); vLook=aLook.xyz; vPos=bAt.xyz+(bX.xyz*aPlace.x+bY.xyz*aPlace.y+bZ.xyz*aPlace.z)/B_UNIT; gl_Position=bClip*vec4(place(vPos),1.); }
)";
    static constexpr const char* kSheet=R"(
in vec3 vAt,vNormal,vLook,vPos; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ vec3 c, N=normalize(vNormal); float ice, rough; bergSurface(vAt,vec3(0.,1.,0.),B_STEP,length(vPos)*B_UNIT*B_PIXEL*2.,vLook.x,vLook.y,vLook.z*2.-1.,N,c,ice,rough); o=vec4(c,vAt.y); oMarks=vec4(0.,smoothstep(-.1,.4,normalize(vNormal).y),vLook.x*step(0.,vAt.y),0.); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 aPlace; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aLook;
void main(){ gl_Position=bClip*vec4(bAt.xyz+(bX.xyz*aPlace.x+bY.xyz*aPlace.y+bZ.xyz*aPlace.z)/B_UNIT,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 aPlace; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aLook; out vec3 vAt,vNormal,vLook,vPos,vHaze,vLeft,vSun,vSky;
void main(){ vAt=bMiddle.xyz+aPlace; vNormal=aNormal.xyz*255./127.; vNormal-=step(1.0001,vNormal)*(256./127.); vLook=aLook.xyz; vPos=bAt.xyz+(bX.xyz*aPlace.x+bY.xyz*aPlace.y+bZ.xyz*aPlace.z)/B_UNIT; gl_Position=bClip*vec4(place(vPos),1.);
  float mu=dot(bY.xyz,aTo.xyz); airThrough(normalize(vPos),length(vPos)*B_UNIT,vHaze,vLeft); vSun=airSunAt(aSize.x+max(vAt.y,1.),mu); vSky=airSky(mu)*.31830989; }
)";
    static constexpr const char* kFragment=R"(
// Hollows that the sea melts into a wall: bowls side by side with rims between them. Gives the way from the middle of the nearest one, in its sizes.
vec3 meltHollow(vec3 p){ vec3 i=floor(p-.5), to=vec3(0.); float all=1e-5;
  for(int k=0;k<8;k++){ vec3 g=i+vec3(float(k&1),float(k>>1&1),float(k>>2)), h=fract(sin(vec3(dot(g,vec3(12.9,78.2,37.7)),dot(g,vec3(26.9,18.3,24.6)),dot(g,vec3(11.3,83.1,54.5))))*4375.85), d=p-g-.2-.6*h; float w=exp(-dot(d,d)*13.)*(.5+h.x); to+=d*w*(.35+.9*h.y); all+=w; }
  return to/all; }
in vec3 vAt,vNormal,vLook,vPos,vHaze,vLeft,vSun,vSky; layout(location=0) out vec4 o;
void main(){ mat3 m=mat3(bX.xyz,bY.xyz,bZ.xyz); vec3 S=aTo.xyz*m, V=-normalize(vPos)*m, up=vec3(0.,1.,0.), G=normalize(vNormal), N=G, c; float dist=length(vPos)*B_UNIT, ice, rough;
  bergSurface(vAt,up,B_STEP,dist*B_PIXEL/max(dot(G,V),.25),vLook.x,vLook.y,vLook.z*2.-1.,N,c,ice,rough);
  float wet=smoothstep(.3,-.7,vAt.y);
  if(wet>0.) for(int k=0;k<2;k++){ float size=k==0?1.1:.21, clear=smoothstep(.35,.12,dist*B_PIXEL/size); if(clear<=0.) continue; vec3 h=meltHollow((vAt+.12*sin(vAt.zxy*(k==0?1.7:7.)))*vec3(1.,.72,1.)*mat3(.48,.60,.64,-.80,.60,.0,-.36,-.52,.768)/size); N=normalize(N-(h-G*dot(h,G))*(k==0?.55:.75)*wet*clear); }
  float mu=dot(N,S), shade=dot(G,S)>-.1?bergShade(vPos+bY.xyz*0.,m*G):0.; vec3 E=vSun*shade;
  // A wall sees the horizon, where the sky is brightest, vSky is the mean of all of it.
  // What reaches a wall that looks away from the sun has come through the ice, or from the sea and the snow around.
  vec3 L=c*(E*max(mu,0.)*.31830989+vSky*mix(vec3(1.7,1.62,1.55),vec3(1.),max(N.y,0.))*(1.+.6*min(N.y,0.))+vSun*max(S.y,0.)*.31830989*vec3(.05,.065,.075)*(1.-.6*N.y))+vSun*.31830989*vec3(.014,.05,.07)*max(.35-mu,0.)*(.45+.55*ice);
  // Under the water: the sun bent and spread, daylight from above, the glow of the sea from the sides and from below, and light that has gone
  // through the ice, most of all where it is thin against the eye. The loss on the way down and to the eye is the sea's (Sea.h).
  if(wet>0.){ vec3 R=S*.75, day=vSky+vSun*max(S.y,0.)*.31830989; R=normalize(vec3(R.x,sqrt(max(1.-dot(R.xz,R.xz),.05)),R.z)); float rim=1.-abs(dot(G,V)), inside=iceInside(vAt,up,dist*B_PIXEL);
    vec3 W=mix(c,vec3(.84,.87,.86),.7)*(1.+.22*(inside-.3)*ice)*(E*max(S.y,.12)*.31830989*(.85*max(dot(N,R),0.)+.12*max(dot(N,R)*.5+.5,0.))+vSky*(.34+.36*N.y)+day*vec3(.05,.12,.15)*(1.-.5*N.y));
    W+=day*vec3(.04,.11,.14)*(rim*rim*(.35+.65*ice)+.25*max(dot(-V,R),0.)); L=mix(L,W,wet); }
  if(vAt.y>-.3) L+=iceLight(vAt,N,V,S,E*step(0.,mu),vSky*mix(vec3(.55,.8,1.1),vec3(1.3,1.2,1.1),smoothstep(.6,0.,reflect(-V,N).y)),ice,dist);
  if(aTorch.x>0.) L+=c*(torchLight(vPos*B_UNIT,m*N)+torchBack(vPos*B_UNIT,m*N))+torchShine(vPos*B_UNIT,m*N,40.)*.5;
  o=vec4(rtsEncodeScene(L*vLeft+vHaze),1.); }
)";
};

} // namespace genesis::world
