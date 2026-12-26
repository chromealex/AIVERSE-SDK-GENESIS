#pragma once
// A layer of the world viewer: the machines a town has at work (docs/labour.md), in its fields, its pit, at its mill, smithy and workshop and on its building grounds. What they are,
// where they stand and how they move has come from the worker with the town (LabourAt.h, LabourPost.h); this only draws them, with the shaders of Bustle.h. Who tends one is a Beast of Herd.h.
//
//   auto t=std::make_unique<Toil>(sun, air, height); t->set(body, radius, up, east, north, &town.tools);
//   t->worked[i]=seconds;                    once a frame: how long each has been at work
#include "Air.h"
#include "LabourPost.h"
#include "Layer.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Toil final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;      // of the ground over the radius, m; NaN while nobody knows
    std::vector<double> worked;                                       // seconds, one for each of Works::posts
    static constexpr double kSeen=5000;                               // metres from which on nothing of this is drawn
    Toil(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), paged_(paged) {}
    const char* name() const override { return "toil"; }
    const std::string& error() const { return error_; }
    int host() const override { return body_; }
    /// all: kept by the caller until the next call; null: none.
    void set(int body, double radius, Vec up, Vec east, Vec north, const works::Works* all) { body_=body; radius_=radius; up_=planet::normalize(up); x_=east; y_=north; all_=all; worked.assign(all ? all->posts.size() : 0,0); stale_=true; }
    std::size_t triangles() const { return drawn_; }

    bool init(gfx::Device& dev) override {
        const bool many=paged_ || Suns::many>0; at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? kSunTextures : 4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="toil"; shader_=dev.createShader(d); if (!shader_.valid()) return fail(dev,"toil");
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main(){}\n"; d.label="toil, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return fail(dev,"toil, shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="toil"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; pipe_=dev.createPipeline(p);
        p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="toil, shadow"; castPipe_=dev.createPipeline(p); if (!pipe_.valid() || !castPipe_.valid()) return fail(dev,"toil: pipelines"); stale_=true; return true;
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }
    void shutdown(gfx::Device& dev) override { drop(dev); }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { release(dev); stale_=true; } }

    void prepare(gfx::Device& dev, const Frame& f) override {
        list_.clear(); drawn_=0; if (stale_ && !points_.empty()) release(dev); if (f.body!=body_ || !all_ || all_->posts.empty()) return; if (planet::length(f.eye-up_*radius_)>kSeen+radius_*.02) return; pixel_=2*std::tan(f.camera.fovY*.5)/f.height;
        if (stale_) { release(dev); for (const auto& m:all_->models) { gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=m.points.size()*sizeof(hamlet::Point); b.data=m.points.data(); b.label="toil"; points_.push_back(dev.createBuffer(b)); b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); index_.push_back(dev.createBuffer(b)); } stale_=false; }
        for (std::size_t i=0;i<all_->posts.size();++i) { const auto& p=all_->posts[i]; if (std::size_t(p.model)>=points_.size()) continue; const auto now=works::pose(p,i<worked.size() ? worked[i] : 0); const double s=std::sin(now.turn), c=std::cos(now.turn), y=ground(now.x,now.z); if (!std::isfinite(y)) continue;
            One o; o.post=&p; o.now=now; o.size=all_->models[std::size_t(p.model)].reach; o.turn=about({0,0,1},planet::kPi/2-now.turn); double low=y;
            if (p.lanes>0) { const double l=std::max(p.front-p.back,1.)/2, w=std::max(std::min(p.side,2.),.4), a=ground(now.x+s*l,now.z+c*l), b=ground(now.x-s*l,now.z-c*l), e=ground(now.x-c*w,now.z+s*w), g=ground(now.x+c*w,now.z-s*w); if (std::isfinite(a+b+e+g)) { o.turn=times(times(o.turn,about({0,1,0},-std::atan2(a-b,2*l))),about({1,0,0},std::atan2(e-g,2*w))); low=(a+b+e+g)/4; } }      // it goes with the slope; what stands has been set level
            o.at=planet::normalize(up_*radius_+x_*now.x+y_*now.z)*(radius_+low); o.away=std::max(planet::length(o.at-f.eye)-o.size,0.); if (2*o.size/std::max(o.away,1.)/pixel_<2) continue; o.seen=f.needed(o.at,o.size)>=1; if (!o.seen && o.away>400) continue; o.seed=float(hamlet::dice(unsigned(i),p.plot)); list_.push_back(o); }
    }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_) for (const auto& o:list_) if (o.away<900) out.moving.push_back({o.at,o.size}); }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body!=body_ || !f.column.moves()) return; draw(dev,f,castPipe_,f.sunClip,[&](const One& o) { return o.size>f.column.texel*.75 && f.column.meets(o.at-f.eye,o.size); },[] {}); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body!=body_) return; const Air* a=air_(body_); if (!a || !a->sheets) return; drawn_+=draw(dev,f,pipe_,{},[](const One& o) { return o.seen; },[&] { sun_(); a->bind(dev,at_); }); }
    double nearest(int body, Vec eye, double) override { if (body!=body_) return 1e300; double d=1e300; for (const auto& o:list_) d=std::min(d,planet::length(o.at-eye)-o.size); return std::max(d,.25); }

private:
    static constexpr int kBatch=96; static constexpr double kCells[works::Piece::kLevels]{0,60,18};
    struct Turn { double w=1, x=0, y=0, z=0; }; using V=camp::V;
    struct One { const works::Post* post=nullptr; works::Pose now; Vec at; Turn turn; double size=1, away=0; float seed=0; bool seen=true; };
    struct Block { float right[4], ahead[4], up[4], at[4], more[4], clip[16], one[kBatch][4], two[kBatch][4], three[kBatch][4]; };
    static Turn times(Turn a, Turn b) { return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w}; }
    static Turn about(V axis, double a) { const double s=std::sin(a/2); return {std::cos(a/2),axis.x*s,axis.y*s,axis.z*s}; }
    static V spun(Turn q, V p) { using namespace camp; const V u{q.x,q.y,q.z}, t=cross(u,p)*2.; return p+t*q.w+cross(u,t); }
    bool fail(gfx::Device& dev, const char* what) { error_=std::string(what)+": "+std::string(dev.lastError()); return false; }
    void release(gfx::Device& dev) { for (auto* v:{&points_,&index_}) { for (auto& b:*v) if (b.valid()) dev.destroyBuffer(b); v->clear(); } }
    void drop(gfx::Device& dev) { release(dev); for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    double ground(double x, double z) const { return height_(body_,planet::normalize(up_*radius_+x_*x+y_*z)); }
    int level(const One& o) const { const double wide=2*o.size/std::max(o.away,.1)/pixel_; int k=0; while (k+1<works::Piece::kLevels && wide<2*kCells[k+1]) ++k; return k; }

    template<class Take, class Begin> std::size_t draw(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Take& take, const Begin& begin) {
        using P=works::Piece; std::size_t drawn=0; bool any=false; Block b{}; const auto axis=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; axis(b.right,x_); axis(b.ahead,y_); axis(b.up,up_); b.at[3]=float(f.unit); b.more[0]=float(pixel_); b.more[2]=float(std::fmod(f.seconds,3600.)); std::memcpy(b.clip,clip.m,sizeof b.clip);
        for (std::size_t m=0;m<points_.size();++m) for (int k=0;k<P::kLevels;++k) { some_.clear(); for (const auto& o:list_) if (std::size_t(o.post->model)==m && level(o)==k && take(o)) some_.push_back(&o); if (some_.empty()) continue; if (!any) { any=true; dev.setPipeline(pipe); begin(); } dev.setVertexBuffer(points_[m]); dev.setIndexBuffer(index_[m]); const auto& model=all_->models[m];
            for (const auto& p:model.pieces) for (int film=0;film<(p.how==P::Flips ? P::kFlips : 1);++film) { std::uint32_t n=0; const auto flush=[&] { if (!n) return; dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(p.count[k],p.from[k]+std::uint32_t(film)*p.count[k],0,n); drawn+=std::size_t(n)*p.count[k]/3; n=0; }; if (!p.count[k]) continue;
                for (const auto* o:some_) { const double t=p.way ? o->now.rolled : o->now.work, whole=p.way ? (model.stride>0 ? model.stride : 1) : 2*planet::kPi, part=t/whole-std::floor(t/whole); if (p.how==P::Flips && int(part*P::kFlips)%P::kFlips!=film) continue;
                    V off; Turn q=o->turn; if (p.how==P::Turns) { const Turn r=about({double(p.axis==0),double(p.axis==1),double(p.axis==2)},std::fmod(t*p.rate,2*planet::kPi)); const V at{p.at[0],p.at[1],p.at[2]}; using namespace camp; off=at-spun(r,at); q=times(q,r); } else if (p.how==P::Shifts) { const double u=part*P::kFrames; const int i=int(u)%P::kFrames, j=(i+1)%P::kFrames; const double e=p.way && j==0 ? 0 : u-std::floor(u); off={p.shift[i][0]+(p.shift[j][0]-p.shift[i][0])*e,p.shift[i][1]+(p.shift[j][1]-p.shift[i][1])*e,p.shift[i][2]+(p.shift[j][2]-p.shift[i][2])*e}; }      // a belt begins its link anew
                    const V d=spun(o->turn,off); const auto s=f.toScene(o->at+x_*d.x+y_*d.y+up_*d.z); const float one[4]{s.x,s.y,s.z,1}, two[4]{float(q.x),float(q.y),float(q.z),float(q.w)}, three[4]{1,o->seed,1,0}; std::copy(one,one+4,b.one[n]); std::copy(two,two+4,b.two[n]); std::copy(three,three+4,b.three[n]); if (++n==kBatch) flush(); } flush(); } }
        return drawn;
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool paged_=false, stale_=true; int at_=1, body_=-1; double radius_=1, pixel_=1e-3; Vec up_{0,1,0}, x_{1,0,0}, y_{0,0,1}; std::size_t drawn_=0; std::string error_; const works::Works* all_=nullptr;
    std::vector<One> list_; std::vector<const One*> some_; std::vector<gfx::BufferHandle> points_, index_; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

#include "BustleLook.inc"
};

} // namespace genesis::world
