#pragma once
// Whatever a people makes, seen from close by: machines and tools with all their small parts (docs/fittings.md). Each surface has the stuff it is of (goods::Make): threads lie in their weave, metal has the
// marks of its working, film is seen through; the sky stands in what is smooth, dust lies where it falls and is thrown, hands and feet have worn what they touch. Farther off Bustle.h draws them.
//
//   Wares w(sun, air);  w.init(dev);   w.put(mesh, at, up, ahead);      // mesh: hamlet::Mesh whose stuffs are made(goods::Make), metres, x its way, z up;  light: sky seen, lamp, dirt, worn
#include "../../src/Goods.h"
#include "Air.h"
#include "HamletKit.h"
#include "Layer.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <memory>

namespace genesis::world {
namespace ware {
using hamlet::Colour; using hamlet::Mesh; using hamlet::V; using Make=aiverse::genesis::goods::Make;
/// The stuff of a point: one of goods::Make, or what gives light, or bare dark.
enum More : std::uint8_t { kGlows=20, kSole, kPainted };      // kPainted: a coat of colour over what lies below
constexpr hamlet::Stuff made(int m) { return hamlet::Stuff(std::uint8_t(m)); } constexpr hamlet::Stuff made(Make m) { return made(int(m)); }

/// How much of the sky every point sees past all the rest of the thing: rays among its triangles. Takes a second for a hundred thousand.
class Shut {
    struct Box { V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; int from=0, many=0, left=-1; }; std::vector<Box> all_; std::vector<std::array<V,3>> tri_;
    static void grow(Box& b, V p) { b.lo={std::min(b.lo.x,p.x),std::min(b.lo.y,p.y),std::min(b.lo.z,p.z)}; b.hi={std::max(b.hi.x,p.x),std::max(b.hi.y,p.y),std::max(b.hi.z,p.z)}; }
    static double of(V v, int a) { return a==0 ? v.x : a==1 ? v.y : v.z; }
    void split(int at) { Box b=all_[std::size_t(at)]; if (b.many<=6) return; const V d=b.hi-b.lo; const int a=d.x>d.y && d.x>d.z ? 0 : d.y>d.z ? 1 : 2; const auto first=tri_.begin()+b.from; const int half=b.many/2; std::nth_element(first,first+half,first+b.many,[a](const auto& p, const auto& q) { return of(p[0],a)+of(p[1],a)+of(p[2],a)<of(q[0],a)+of(q[1],a)+of(q[2],a); });
        const int left=int(all_.size()); all_[std::size_t(at)].left=left; for (int k=0;k<2;++k) { Box c; c.from=b.from+(k ? half : 0); c.many=k ? b.many-half : half; for (int i=0;i<c.many;++i) for (const V& p:tri_[std::size_t(c.from+i)]) grow(c,p); all_.push_back(c); } split(left); split(left+1); }
public:
    explicit Shut(const Mesh& m) { for (std::size_t i=0;i+2<m.index.size();i+=3) { std::array<V,3> t; for (std::size_t k=0;k<3;++k) { const auto& p=m.points[m.index[i+k]]; t[k]={p.x,p.y,p.z}; } tri_.push_back(t); } Box b; b.many=int(tri_.size()); for (const auto& t:tri_) for (const V& p:t) grow(b,p); all_.push_back(b); split(0); }
    /// How far a ray goes, no farther than `most`.
    double ray(V o, V d, double most) const { using camp::cross; using camp::dot; const V in{1/(d.x==0 ? 1e-12 : d.x),1/(d.y==0 ? 1e-12 : d.y),1/(d.z==0 ? 1e-12 : d.z)}; int stack[64], n=0; stack[n++]=0; while (n) { const Box& b=all_[std::size_t(stack[--n])]; double a=0, z=most; const auto slab=[&](double lo, double hi, double p, double i) { double q=(lo-p)*i, r=(hi-p)*i; if (q>r) std::swap(q,r); a=std::max(a,q); z=std::min(z,r); }; slab(b.lo.x,b.hi.x,o.x,in.x); slab(b.lo.y,b.hi.y,o.y,in.y); slab(b.lo.z,b.hi.z,o.z,in.z); if (a>z) continue; if (b.left>=0) { stack[n++]=b.left; stack[n++]=b.left+1; continue; }
            for (int i=0;i<b.many;++i) { const auto& t=tri_[std::size_t(b.from+i)]; const V e=t[1]-t[0], f=t[2]-t[0], h=cross(d,f); const double q=dot(e,h); if (std::fabs(q)<1e-14) continue; const V s=o-t[0]; const double u=dot(s,h)/q; if (u<0 || u>1) continue; const V k=cross(s,e); const double v=dot(d,k)/q; if (v<0 || u+v>1) continue; const double l=dot(f,k)/q; if (l>1e-6 && l<most) most=l; } } return most; }
};
/// Bakes it into the light of the mesh; `seen`: the thing whose parts stand in the way (without what one sees through); the ground is at 0.
inline void shut(Mesh& m, const Shut& seen, double reachM=1.2, int rays=40) {
    m.settle(); using camp::cross; using camp::unit; for (std::size_t i=0;i<m.points.size();++i) { const auto& p=m.points[i]; const V n=unit(V{p.n[0]/127.5-1,p.n[1]/127.5-1,p.n[2]/127.5-1}), x=unit(cross(std::fabs(n.z)<.9 ? V{0,0,1} : V{1,0,0},n)), y=cross(n,x), o=V{p.x,p.y,p.z}+n*.0015; double open=0; for (int k=0;k<rays;++k) { const double r=std::sqrt((k+.5)/rays), a=k*2.399963+double(i%7); const V d=unit(x*(r*std::cos(a))+y*(r*std::sin(a))+n*std::sqrt(1-r*r)); double far=seen.ray(o,d,reachM); if (d.z<0) far=std::min(far,std::max(p.z,.001f)/-d.z+.4*reachM); open+=std::min(1.,std::pow(far/reachM,.6)); } m.light[i][0]=std::uint8_t(m.light[i][0]*open/rays); }
}
} // namespace ware

class Wares : public Layer {
public:
    Wares(std::function<void()> sun, std::function<const Air*(int)> air) : sun_(std::move(sun)), air_(std::move(air)) {}
    const char* name() const override { return "wares"; } const std::string& error() const { return error_; } int host() const override { return body_; }
    std::array<float,3> soil{.3f,.22f,.15f}; double dusty=.4, years=2, wet=.3;      // of the place: the colour of its dust, how much of it lies, how old the things are, how much water the air holds
    /// One more of them; `sheer`: what is seen through.
    void put(ware::Mesh solid, ware::Mesh sheer, int body, Vec at, Vec up, Vec ahead) { body_=body; One o; o.solid=std::move(solid); o.sheer=std::move(sheer); o.at=at; o.z=planet::normalize(up); o.y=planet::normalize(planet::cross(o.z,ahead)); o.x=planet::cross(o.y,o.z); const auto far=[](const ware::Mesh& m) { return m.points.empty() ? 0. : std::max({std::fabs(m.low.x),std::fabs(m.low.y),std::fabs(m.low.z),std::fabs(m.high.x),std::fabs(m.high.y),std::fabs(m.high.z)})*1.4; }; o.size=std::max(far(o.solid),far(o.sheer)); all_.push_back(std::move(o)); }
    void clear(gfx::Device& dev) { for (auto& o:all_) for (auto* b:{&o.p[0],&o.p[1],&o.i[0],&o.i[1]}) if (b->valid()) dev.destroyBuffer(*b); all_.clear(); }
    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl, v=head+airGlsl(1)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kBlock+kShadowGlsl+kFragment, c=std::string(kBlock)+kCast; gfx::ShaderDesc d; d.uniformSlots=3; d.textureSlots=4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="wares"; const auto solid=dev.createShader(d); const std::string g=std::string(AIVERSE_GLSL_FRAME)+"#define SHEER\n"+airGlsl(1)+kBlock+kShadowGlsl+kFragment; d.glslFragment=g.c_str(); d.label="wares, clear"; const auto clear=dev.createShader(d);
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main(){}\n"; const auto cast=dev.createShader(d); if (!solid.valid() || !clear.valid() || !cast.valid()) { error_="wares: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=solid; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="wares"; p.attrCount=5; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; pipe_=dev.createPipeline(p);
        p.shader=clear; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; sheer_=dev.createPipeline(p); p.blend=gfx::BlendMode::Opaque; p.depthWrite=true; p.shader=cast; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.f; cast_=dev.createPipeline(p); if (!pipe_.valid() || !sheer_.valid() || !cast_.valid()) { error_="wares: pipelines"; return false; } return true;
    }
    void shutdown(gfx::Device& dev) override { clear(dev); }
    void prepare(gfx::Device& dev, const Frame& f) override { if (f.body==body_) for (auto& o:all_) if (!o.p[0].valid()) for (int k=0;k<2;++k) { auto& m=k ? o.sheer : o.solid; if (m.index.empty()) continue; const auto q=m.packed(); gfx::BufferDesc b; b.size=q.size()*sizeof(q[0]); b.data=q.data(); b.label="wares"; o.p[k]=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); o.i[k]=dev.createBuffer(b); o.n[k]=std::uint32_t(m.index.size()); } }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_) for (const auto& o:all_) if (f.column.still() && f.column.meets(o.at-f.eye,o.size)) { dev.setPipeline(cast_); draw(dev,f,o,0,f.sunClip); } }
    void opaque(gfx::Device& dev, const Frame& f) override { go(dev,f,0); }
    void blend(gfx::Device& dev, const Frame& f) override { go(dev,f,1); }
    double nearest(int body, Vec eye, double) override { double d=1e300; if (body==body_) for (const auto& o:all_) d=std::min(d,planet::length(o.at-eye)-o.size); return std::max(d,.25); }
private:
    struct One { ware::Mesh solid, sheer; Vec at, x, y, z; double size=1; gfx::BufferHandle p[2], i[2]; std::uint32_t n[2]{}; };
    struct Block { float x[4], y[4], z[4], at[4], soil[4], more[4], clip[16]; };
    void go(gfx::Device& dev, const Frame& f, int k) { if (f.body!=body_ || all_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return; bool any=false; for (const auto& o:all_) if (o.n[k]) { if (!any) { any=true; dev.setPipeline(k ? sheer_ : pipe_); sun_(); a->bind(dev,1); } draw(dev,f,o,k,{}); } }
    void draw(gfx::Device& dev, const Frame& f, const One& o, int k, const aiverse::render::mat4& clip) const {
        if (!o.n[k]) return; Block b{}; const auto set=[&](float* q, Vec v, double w) { const auto s=f.toSceneAxis(v); q[0]=float(s.x/f.unit); q[1]=float(s.y/f.unit); q[2]=float(s.z/f.unit); q[3]=float(w); }; set(b.x,o.x,dusty); set(b.y,o.y,years); set(b.z,o.z,wet); set(b.at,o.at-f.eye,f.unit); for (int i=0;i<3;++i) b.soil[i]=soil[std::size_t(i)]; b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.more[1]=float(std::fmod(f.seconds,3600.)); std::memcpy(b.clip,clip.m,64); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(o.p[k]); dev.setIndexBuffer(o.i[k]); dev.drawIndexed(o.n[k]); }
#include "WaresLook.inc"
    std::function<void()> sun_; std::function<const Air*(int)> air_; std::vector<One> all_; gfx::PipelineHandle pipe_, sheer_, cast_; std::string error_; int body_=-1;
};
} // namespace genesis::world
