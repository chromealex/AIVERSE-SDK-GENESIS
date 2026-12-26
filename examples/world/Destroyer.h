#pragma once
// A layer of the world viewer: a warship 2.6 km long, the star destroyer of "Star Wars", which keeps beside the station (docs/film-planets.md).
//
// Its large form comes from a file (destroyer.bin, tools/world/destroyer.py): some 57 000 triangles without a texture. What is finer is counted here from numbers:
// armour plates, seams, tones and windows by the shader, down to what a pixel sees, and on the large flat faces round the eye blocks that stand there as
// bodies, small ones on the roofs of large ones. Axes of the model: bow +X, port +Y, up +Z; of the body: bow +X, up +Y, starboard +Z.
//
// Its faces are up to a kilometre long, so the depth is not that of their corners: every pixel works out its own (lensDepth() of Volume.h does the same).
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <numeric>
#include <string>
#include <vector>

namespace genesis::world {

/// The form of the ship as numbers, for the camera and the picture.
class DestroyerForm {
public:
    enum Part { Hull, Super, Bridge, Bays, Frames, Turret, Gun, Parts };       // Bays: ceilings that stand in for the rooms; Frames: round the openings of the rooms, drawn with them
    struct Facet { float at[3], u[3], v[3], n[3], dark, corners, corner[24][2]; };
    struct Range { std::uint32_t first=0, count=0; };
    static constexpr std::size_t kVertex=20;
    static constexpr double kRadius=1331;                    // of the ball round all of it
    static constexpr double kStands=2.5;                     // metres: no block is higher over the form

    static Vec body(Vec p) { return {p.x,p.z,-p.y}; }
    static Vec model(Vec p) { return {p.x,-p.z,p.y}; }

    /// False when it is not such a file; nothing is kept then.
    bool read(const std::uint8_t* p, std::size_t size) {
        std::uint32_t h[20]; if (size<sizeof h) return false; std::memcpy(h,p,sizeof h);
        const std::size_t nv=h[1], ni=h[2], nf=h[3], nt=h[4], ng=h[5], few=nt+ng; if (std::memcmp(p,"SHP1",4) || nv>1000000 || ni>4000000 || ni%3 || nf>4096 || few>kFew || size!=sizeof h+few*16+nf*sizeof(Facet)+nv*kVertex+ni*4) return false;
        for (int i=0;i<Parts;++i) if (std::size_t(h[6+2*i])+h[7+2*i]>ni) return false;
        p+=sizeof h; std::vector<std::array<float,4>> places(few); std::memcpy(places.data(),p,few*16); p+=few*16;
        std::vector<Facet> facets(nf); std::memcpy(facets.data(),p,nf*sizeof(Facet)); p+=nf*sizeof(Facet); for (const auto& f:facets) if (!(f.corners>=3 && f.corners<=24)) return false;
        std::vector<std::uint8_t> vertex(p,p+nv*kVertex); p+=nv*kVertex; std::vector<std::uint32_t> index(ni); std::memcpy(index.data(),p,ni*4); for (auto i:index) if (i>=nv) return false;
        for (int i=0;i<Parts;++i) part[i]={h[6+2*i],h[7+2*i]};
        turrets=int(nt); guns=int(ng); places_=std::move(places); facets_=std::move(facets); vertex_=std::move(vertex); index_=std::move(index); tree(); return true;
    }
    bool there() const { return !node_.empty(); }
    const std::vector<Facet>& facets() const { return facets_; }
    const std::vector<std::array<float,4>>& places() const { return places_; }
    const std::vector<std::uint8_t>& vertices() const { return vertex_; }
    const std::vector<std::uint32_t>& indices() const { return index_; }
    /// What only the card needs is not kept twice.
    void given() { drain(vertex_); drain(index_); }

    /// Metres to the nearest face, axes of the model, and the way from it.
    double distance(Vec p, Vec* way=nullptr) const {
        double best=1e300; Vec at; if (node_.empty()) return best;
        int stack[64], n=0; stack[n++]=0;
        while (n) {
            const Node& q=node_[std::size_t(stack[--n])]; if (far(q,p)>=best) continue;
            if (q.count) { for (int i=q.first;i<q.first+q.count;++i) { const Vec c=near(tri_[std::size_t(i)],p), d=p-c; if (const double l=planet::dot(d,d);l<best) { best=l; at=c; } } continue; }
            const double a=far(node_[std::size_t(q.first)],p), b=far(node_[std::size_t(q.first+1)],p); stack[n++]=a<b ? q.first+1 : q.first; stack[n++]=a<b ? q.first : q.first+1;
        }
        best=std::sqrt(best); if (way) *way=best>1e-6 ? (p-at)*(1/best) : Vec{0,0,1};
        return best;
    }
    /// Metres along a ray to the first face; -1: none within `reach`.
    double hit(Vec e, Vec d, double reach) const {
        double best=reach; bool any=false; if (node_.empty()) return -1; const Vec in{1/some(d.x),1/some(d.y),1/some(d.z)};
        int stack[64], n=0; stack[n++]=0;
        while (n) {
            const Node& q=node_[std::size_t(stack[--n])]; if (!meets(q,e,in,best)) continue;
            if (!q.count) { stack[n++]=q.first; stack[n++]=q.first+1; continue; }
            for (int i=q.first;i<q.first+q.count;++i) {
                const Tri& t=tri_[std::size_t(i)]; const Vec a=of(t.a), u=of(t.b)-a, v=of(t.c)-a, h=planet::cross(d,v); const double det=planet::dot(u,h); if (std::fabs(det)<1e-12) continue;
                const Vec s=e-a; const double x=planet::dot(s,h)/det; if (x<-1e-6 || x>1.000001) continue; const Vec k=planet::cross(s,u); const double y=planet::dot(d,k)/det; if (y<-1e-6 || x+y>1.000001) continue;
                if (const double l=planet::dot(v,k)/det;l>0 && l<best) { best=l; any=true; }
            }
        }
        return any ? best : -1;
    }
    Range part[Parts]; int turrets=0, guns=0;
    static constexpr std::size_t kFew=96;

private:
    struct Tri { float a[3], b[3], c[3]; };
    struct Node { float lo[3], hi[3]; int first=0, count=0; };       // count 0: two more nodes from `first`
    static Vec of(const float* p) { return {p[0],p[1],p[2]}; }
    static double some(double v) { return std::fabs(v)<1e-12 ? std::copysign(1e-12,v) : v; }
    static double far(const Node& q, Vec p) { const double v[3]={p.x,p.y,p.z}; double s=0; for (int k=0;k<3;++k) { const double d=std::max({q.lo[k]-v[k],v[k]-q.hi[k],0.}); s+=d*d; } return s; }
    static bool meets(const Node& q, Vec e, Vec in, double best) {
        const double a[3]={e.x,e.y,e.z}, b[3]={in.x,in.y,in.z}; double from=0, to=best;
        for (int k=0;k<3;++k) { double x=(q.lo[k]-a[k])*b[k], y=(q.hi[k]-a[k])*b[k]; if (x>y) std::swap(x,y); from=std::max(from,x); to=std::min(to,y); }
        return from<=to+1e-6;
    }
    static Vec near(const Tri& t, Vec p) {
        const Vec a=of(t.a), b=of(t.b), c=of(t.c), u=b-a, v=c-a, w=p-a; using planet::dot;
        const double d1=dot(u,w), d2=dot(v,w); if (d1<=0 && d2<=0) return a;
        const Vec x=p-b; const double d3=dot(u,x), d4=dot(v,x); if (d3>=0 && d4<=d3) return b;
        const double vc=d1*d4-d3*d2; if (vc<=0 && d1>=0 && d3<=0) return a+u*(d1/std::max(d1-d3,1e-12));
        const Vec y=p-c; const double d5=dot(u,y), d6=dot(v,y); if (d6>=0 && d5<=d6) return c;
        const double vb=d5*d2-d1*d6; if (vb<=0 && d2>=0 && d6<=0) return a+v*(d2/std::max(d2-d6,1e-12));
        const double va=d3*d6-d5*d4; if (va<=0 && d4-d3>=0 && d5-d6>=0) return b+(c-b)*((d4-d3)/std::max((d4-d3)+(d5-d6),1e-12));
        const double s=1/std::max(va+vb+vc,1e-12); return a+u*(vb*s)+v*(vc*s);
    }
    void tree() {
        tri_.clear(); node_.clear();
        const auto take=[&](Range r, const std::array<float,4>& at) {
            const int m=int(at[3]+.5f); const float s[3]={m&1 ? -1.f : 1.f,m&2 ? -1.f : 1.f,m&4 ? -1.f : 1.f};
            for (std::uint32_t i=r.first;i+2<r.first+r.count;i+=3) { Tri t; float* q[3]={t.a,t.b,t.c}; for (int k=0;k<3;++k) { float p[3]; std::memcpy(p,vertex_.data()+std::size_t(index_[i+std::uint32_t(k)])*kVertex,12); for (int j=0;j<3;++j) q[k][j]=p[j]*s[j]+at[std::size_t(j)]; } tri_.push_back(t); } };
        for (int p:{int(Hull),int(Super),int(Bridge),int(Bays)}) take(part[p],{0,0,0,0});
        for (int i=0;i<turrets+guns;++i) take(part[i<turrets ? Turret : Gun],places_[std::size_t(i)]);
        node_.reserve(tri_.size()); node_.push_back({}); split(0,0,int(tri_.size()));
    }
    void split(int at, int from, int to) {
        Node q; float lo[3]={1e30f,1e30f,1e30f}, hi[3]={-1e30f,-1e30f,-1e30f}; for (int k=0;k<3;++k) { q.lo[k]=1e30f; q.hi[k]=-1e30f; }
        for (int i=from;i<to;++i) { const Tri& t=tri_[std::size_t(i)]; for (int k=0;k<3;++k) { const float a=std::min({t.a[k],t.b[k],t.c[k]}), b=std::max({t.a[k],t.b[k],t.c[k]}), m=a+b; q.lo[k]=std::min(q.lo[k],a); q.hi[k]=std::max(q.hi[k],b); lo[k]=std::min(lo[k],m); hi[k]=std::max(hi[k],m); } }
        int k=0; for (int i=1;i<3;++i) if (hi[i]-lo[i]>hi[k]-lo[k]) k=i;
        if (to-from<=4 || hi[k]-lo[k]<1e-4f) { q.first=from; q.count=to-from; node_[std::size_t(at)]=q; return; }
        const int mid=(from+to)/2; std::nth_element(tri_.begin()+from,tri_.begin()+mid,tri_.begin()+to,[k](const Tri& a, const Tri& b) { return std::min({a.a[k],a.b[k],a.c[k]})+std::max({a.a[k],a.b[k],a.c[k]})<std::min({b.a[k],b.b[k],b.c[k]})+std::max({b.a[k],b.b[k],b.c[k]}); });
        q.first=int(node_.size()); q.count=0; node_[std::size_t(at)]=q; node_.push_back({}); node_.push_back({}); split(q.first,from,mid); split(q.first+1,mid,to);
    }
    std::vector<std::array<float,4>> places_; std::vector<Facet> facets_; std::vector<std::uint8_t> vertex_; std::vector<std::uint32_t> index_; std::vector<Tri> tri_; std::vector<Node> node_;
};

class Destroyer final : public Layer {
public:
    /// sun: puts the maps of the sun into their slot, bindSun() of Shade.h.
    Destroyer(std::function<void()> sun, std::function<const Air*(int)> air, bool phone=false) : sun_(std::move(sun)), air_(std::move(air)), phone_(phone) {}
    const char* name() const override { return "destroyer"; }
    void set(int body) { body_=body; }
    int body() const { return body_; }
    bool there() const { return form_.there(); }
    const std::string& error() const { return error_; }
    const DestroyerForm& form() const { return form_; }
    /// Reads its form without a card, for the checks.
    bool look(const std::uint8_t* p, std::size_t size) { return form_.read(p,size); }
    /// What stands beside it throws the sun's light back at it. way: to it, axes of the body; share: of the sun's light on a face that looks there.
    void beside(Vec way, double share) { host_=way; share_=share; }
    /// The rooms are drawn: their openings are left out and the ceilings that stood in for them go. within: the eye is in one of them.
    void open(bool on, bool within=false) { open_=on; within_=on && within; }

    /// Metres over the ball of its radius, along a line to its middle.
    double heightAt(Vec up) const { const double R=DestroyerForm::kRadius, t=form_.there() ? form_.hit(DestroyerForm::model(up*(R*1.1)),DestroyerForm::model(up*-1),R*1.2) : -1; return t<0 ? 0 : R*.1-t+DestroyerForm::kStands; }
    /// Metres to its nearest thing for the camera, with the way from it: to the form, less what may stand on it.
    double gap(Vec eye, Vec* out=nullptr) const { if (!form_.there()) return 1e300; Vec n; const double d=form_.distance(DestroyerForm::model(eye),&n); if (out) *out=DestroyerForm::body(n); return d-DestroyerForm::kStands; }
    double nearest(int body, Vec eye, double) override { return body!=body_ ? 1e300 : std::max(gap(eye),.004); }
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_ || !form_.there()) return -1;
        const double t=form_.hit(DestroyerForm::model(eye),DestroyerForm::model(dir),far+DestroyerForm::kStands); return t<0 ? -1 : std::max(t-DestroyerForm::kStands,0.);
    }
    /// From one place to another without going through anything: along what is in the way, `wide` from it. Where it ends.
    Vec pass(Vec from, Vec to, double wide) const {
        if (!form_.there()) return to;
        Vec p=from, n; for (int i=0;i<12;++i) { const double d=gap(p,&n); if (d>=wide) break; p=p+n*(wide-d+.0005); }
        Vec left=to-from;
        for (int i=0;i<200;++i) {
            const double l=planet::length(left); if (l<1e-6) break;
            const double d=gap(p,&n)-wide; if (d*.95>=l) return p+left;
            const double in=planet::dot(left,n); if (d>.01 || in>=0) { const double s=std::min(std::max(d*.95,.01),l); p=p+left*(s/l); left=left*(1-s/l); continue; }
            left=left-n*(in-1e-4*l); if (planet::length(left)<l*1e-3) break;       // beside a face: what leads into it is gone
        }
        for (int i=0;i<6;++i) { const double d=gap(p,&n); if (d>=wide*.9) break; p=p+n*(wide-d); }
        return p;
    }

    bool init(gfx::Device& dev) override {
        const std::string frame=AIVERSE_GLSL_FRAME, light=frame+kHead+"};\n"+airGlsl(4)+kShadowGlsl+kHash+kPaint+kLight;
        const std::string blocky=std::string(kHead)+kBlockTail, light2=frame+blocky+airGlsl(4)+kShadowGlsl+kHash+kPaint+kLight;
        const auto make=[&](const std::string& v, const std::string& f, int kind, bool box, const char* label) {      // kind 1: only its depth
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=kind ? 0 : 7; s.uniformSlots=kind ? 1 : 3; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.cull=gfx::CullMode::None; d.label=label;
            if (box) { d.attrs[0]={0,gfx::VertexFormat::Float4,0}; d.attrCount=1; d.stride=16; }
            else { d.indexType=gfx::IndexType::UInt32; d.attrs[0]={0,gfx::VertexFormat::Float3,0}; d.attrs[1]={1,gfx::VertexFormat::UByte4,12}; d.attrs[2]={2,gfx::VertexFormat::UByte4,16}; d.attrCount=3; d.stride=std::uint32_t(DestroyerForm::kVertex); }
            if (kind) { d.depthOnly=true; d.depthBiasConstant=2; d.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        shape_=make(std::string(kHead)+kFormTail+kClip+kFormV,frame+kHead+kFormTail+airGlsl(4)+kShadowGlsl+kHash+kPaint+kLight+kFormF,0,false,"destroyer");
        cast_=make(std::string(kHead)+kFormTail+kClip+kFormV,"void main(){}\n",1,false,"destroyer, shadows");
        blocks_=make(blocky+kClip+kHash+kBlock+kBlocksV,light2+kBlocksF,0,true,"destroyer, blocks");
        std::vector<float> v; std::vector<std::uint16_t> k;      // a block without its lower side: x and y -1..1, z 0..1, the side
        for (int s=0;s<5;++s) { const auto at=std::uint16_t(v.size()/4); for (int q=0;q<4;++q) { const float g=q==1 || q==2 ? 1.f : -1.f, h=q>1 ? 1.f : 0.f; const float p[5][3]={{g,h*2-1,1},{1,g,h},{-1,-g,h},{-g,1,h},{g,-1,h}}; v.insert(v.end(),{p[s][0],p[s][1],p[s][2],float(s)}); } for (int q:{0,1,2,0,2,3}) k.push_back(std::uint16_t(at+q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="destroyer, blocks"; box_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); boxOrder_=dev.createBuffer(b);
        return shape_.valid() && cast_.valid() && blocks_.valid() && box_.valid() && boxOrder_.valid();
    }
    bool file(gfx::Device& dev, const std::uint8_t* p, std::size_t size) override {
        if (!form_.read(p,size)) return false;
        drop(dev);
        gfx::BufferDesc b; b.size=form_.vertices().size(); b.data=form_.vertices().data(); b.label="destroyer"; mesh_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=form_.indices().size()*4; b.data=form_.indices().data(); order_=dev.createBuffer(b);
        std::vector<float> at; for (const auto& f:form_.facets()) at.insert(at.end(),{f.at[0],f.at[1],f.at[2],0}); gfx::TextureDesc t; t.width=int(form_.facets().size()); t.height=1; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.data=at.data(); t.label="destroyer"; middles_=dev.createTexture(t);
        form_.given(); return mesh_.valid() && order_.valid() && middles_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        drawn_=false; sets_.clear(); if (f.pixels<1.5 || !mesh_.valid()) return;
        drawn_=true; auto& u=head_; u={};
        const Vec own[3]={{1,0,0},{0,0,-1},{0,1,0}}; for (int k=0;k<3;++k) { const auto a=f.toSceneAxis(own[k]); u.axis[k]={a.x,a.y,a.z,0}; }
        const Vec e=DestroyerForm::model(f.eye); u.eye={float(e.x),float(e.y),float(e.z),float(f.unit)};
        const auto v=f.camera.view(); u.look={-v.at(2,0),-v.at(2,1),-v.at(2,2),float(2*std::tan(double(f.camera.fovY)*.5)/f.height)}; const double n=f.camera.zNear, r=f.camera.zFar; u.lens={float(n*r/(r-n)),float(n/(r-n)),float(n),0};
        u.door={-938,10,10.6f,open_ ? 1.f : 0.f}; u.doorZ={404,408.6f,0,0}; u.bay[0]={134.87f,126.44f,61.82f,-28.1f}; u.bay[1]={429.9f,77.27f,35.12f,-39.34f}; { const auto h=f.toSceneAxis(host_); u.host={h.x,h.y,h.z,float(share_)}; }
        if (f.pixels>f.height*.05) crowd(f,e);
    }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && f.column.still() && drawn_) shape(dev,f.sunClip,cast_,nullptr); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(body_) : nullptr; if (!a || !a->sheets || !drawn_) return;
        const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); boxes=0;
        if (!sets_.empty()) {      // first: what they cover the form need not paint
            dev.setPipeline(blocks_); sun_(); a->bind(dev,4); dev.setVertexBuffer(box_,0); dev.setIndexBuffer(boxOrder_);
            struct { Head h; Set s; } u; u.h=head_; std::copy(clip.m,clip.m+16,u.h.clip); for (const auto& s:sets_) { u.s=s.u; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(30,0,0,s.count); boxes+=s.count; }
        }
        shape(dev,clip,shape_,a);
    }
    bool drawn() const { return drawn_; }
    std::size_t boxes=0;
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    void shutdown(gfx::Device& dev) override {
        drop(dev); for (auto* p:{&shape_,&cast_,&blocks_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&box_,&boxOrder_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr int kLevels=4; static constexpr double kCell[kLevels]={48,12,3,.75}, kReach[kLevels]={3500,480,120,28};      // of blocks: their squares, how far they stand round the eye
    struct Head { float clip[16]; float4 axis[3], eye, look, lens, door, doorZ, bay[2], host; };
    struct Set { float4 at, u, v, n, how, grid, corner[12]; };
    struct Sets { Set u; std::uint32_t count; };

    void drop(gfx::Device& dev) { for (auto* b:{&mesh_,&order_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } if (middles_.valid()) dev.destroyTexture(middles_); middles_={}; }
    void shape(gfx::Device& dev, const aiverse::render::mat4& clip, gfx::PipelineHandle pipe, const Air* air) {
        struct { Head h; float4 at[DestroyerForm::kFew]; } u{}; u.h=head_; std::copy(clip.m,clip.m+16,u.h.clip); if (!air) u.h.lens.w=1;
        dev.setPipeline(pipe); if (air) { sun_(); dev.setTexture(1,middles_); air->bind(dev,4); } dev.setVertexBuffer(mesh_); dev.setIndexBuffer(order_);
        const auto draw=[&](DestroyerForm::Part p, int from, int many) { if (many) for (int i=0;i<many;++i) { const auto& q=form_.places()[std::size_t(from+i)]; u.at[i]={q[0],q[1],q[2],q[3]}; } else u.at[0]={0,0,0,0};
            dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(form_.part[p].count,form_.part[p].first,0,std::uint32_t(std::max(many,1))); };
        using F=DestroyerForm; for (auto p:{F::Hull,F::Super,F::Bridge,open_ ? F::Frames : F::Bays}) draw(p,0,0);
        draw(F::Turret,0,form_.turrets); draw(F::Gun,form_.turrets,form_.guns);
    }
    /// Blocks on the facets round the eye, each level as far as it reaches.
    void crowd(const Frame& f, Vec e) {
        const double tall=std::tan(double(f.camera.fovY)*.5), wide=tall*f.width/f.height; const auto v=f.camera.view(); Vec row[3]; for (int k=0;k<3;++k) row[k]=DestroyerForm::model(f.toBodyAxis({v.at(k,0),v.at(k,1),v.at(k,2)}));
        const Vec planes[4]={planet::normalize(row[0]-row[2]*wide),planet::normalize(row[0]*-1-row[2]*wide),planet::normalize(row[1]-row[2]*tall),planet::normalize(row[1]*-1-row[2]*tall)}; const auto of=[](const float* p) { return Vec{p[0],p[1],p[2]}; };
        int id=0; for (const auto& t:form_.facets()) {
            ++id; const Vec o=of(t.at), U=of(t.u), V=of(t.v), N=of(t.n), d=e-o; const double h=planet::dot(d,N); if (h<(within_ ? 0 : -12)) continue;
            const double a=planet::dot(d,U), b=planet::dot(d,V), scale=std::fabs(N.z)<.6 ? .3 : 1; double x0=1e30, y0=1e30, x1=-1e30, y1=-1e30; const int n=int(t.corners); for (int i=0;i<n;++i) { x0=std::min(x0,double(t.corner[i][0])); x1=std::max(x1,double(t.corner[i][0])); y0=std::min(y0,double(t.corner[i][1])); y1=std::max(y1,double(t.corner[i][1])); }
            const double off=std::sqrt(planet::dot(Vec{std::max({x0-a,a-x1,0.}),std::max({y0-b,b-y1,0.}),h},Vec{std::max({x0-a,a-x1,0.}),std::max({y0-b,b-y1,0.}),h})); if (off>kReach[0]) continue;
            const Vec m=o+U*((x0+x1)*.5)+V*((y0+y1)*.5)-e; const double r=std::hypot(x1-x0,y1-y0)*.5+12; if (std::any_of(std::begin(planes),std::end(planes),[&](Vec p) { return planet::dot(m,p)<-r; })) continue;
            Sets s; bool made=false;
            for (int l=0;l<(phone_ ? 3 : kLevels);++l) {
                const double reach=(l || scale==1 ? kReach[l] : 1600)*(phone_ ? .5 : 1), w=std::sqrt(std::max(reach*reach-std::pow(std::max(h-30,0.),2),0.)), k=kCell[l]*scale; if (off>reach || w<=0) break;
                const int i0=int(std::floor(std::max(x0,a-w)/k)), i1=int(std::floor(std::min(x1,a+w)/k)), j0=int(std::floor(std::max(y0,b-w)/k)), j1=int(std::floor(std::min(y1,b+w)/k)); if (i1<i0 || j1<j0) continue;
                if (!made) { made=true; s.u={}; s.u.at={t.at[0],t.at[1],t.at[2],t.corners}; s.u.u={t.u[0],t.u[1],t.u[2],t.dark}; s.u.v={t.v[0],t.v[1],t.v[2],float(scale)}; s.u.n={t.n[0],t.n[1],t.n[2],0}; for (int i=0;i<n;++i) { float* c=&s.u.corner[i/2].x+(i%2)*2; c[0]=t.corner[i][0]; c[1]=t.corner[i][1]; } }
                s.u.how={float(id),float(l),float(reach),0}; s.u.grid={float(i0),float(j0),float(i1-i0+1),0}; s.count=std::uint32_t(i1-i0+1)*std::uint32_t(j1-j0+1); sets_.push_back(s);
            }
        }
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; bool phone_, open_=false, within_=false, drawn_=false; int body_=-1; Vec host_{1,0,0}; double share_=0; std::string error_;
    DestroyerForm form_; Head head_{}; std::vector<Sets> sets_; gfx::PipelineHandle shape_, cast_, blocks_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle mesh_, order_, box_, boxOrder_; gfx::TextureHandle middles_;

    // dAxis: the model's axes in the scene. dEye: the eye, axes of the model; metres in a scene unit. dLook: where the camera looks; a pixel at a metre. dLens: depth from the
    // distance along the view, the near end; 1: a map of the sun. dDoor, dDoorZ: the windows of the bridge, 1: cut out. dBay: middle and half length, half width, ceiling. dHost: beside().
    static constexpr const char* kHead="layout(std140) uniform U0 { mat4 dClip; vec4 dAxis[3],dEye,dLook,dLens,dDoor,dDoorZ,dBay[2],dHost;\n";
    static constexpr const char* kFormTail="vec4 dAt[96]; };\n";
    static constexpr const char* kBlockTail="vec4 dO,dU,dV,dN,dHow,dGrid,dPoly[12]; };\n";      // the facet: middle and corners, axis and machinery, axis and scale, normal. dHow: its number, level, reach
    // A place from the eye, scene axes, metres. The planes of the view are those of the true place, so a face that goes past the eye is cut where it should be.
    static constexpr const char* kClip=R"(
vec3 fromEye(vec3 p){ vec3 d=p-dEye.xyz; return dAxis[0].xyz*d.x+dAxis[1].xyz*d.y+dAxis[2].xyz*d.z; }
vec3 turned(vec3 n){ return dAxis[0].xyz*n.x+dAxis[1].xyz*n.y+dAxis[2].xyz*n.z; }
vec4 clipOf(vec3 p){ vec4 c=dClip*vec4(p/dEye.w,1.); if(dLens.w<.5) c.z=c.w-2.*dLens.z; return c; }
)";
    static constexpr const char* kFormV=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec4 aF;
out vec3 vP,vN,vL,vLN; flat out ivec4 vM;
void main(){ vec4 at=dAt[gl_InstanceID]; int m=int(at.w+.5); vec3 f=vec3((m&1)>0?-1.:1.,(m&2)>0?-1.:1.,(m&4)>0?-1.:1.), n=(aN.xyz-128.)/127.;
  vP=fromEye(aP*f+at.xyz); vN=turned(n*f); vL=aP; vLN=n; vM=ivec4(int(aF.x+aF.y*256.+.5),int(aF.z+.5),int(aN.w+.5),gl_InstanceID); gl_Position=clipOf(vP); }
)";
    static constexpr const char* kHash=R"(
uint sMix(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
float sPart(uint h,int k){ return float(sMix(h+uint(k)*0x9e3779b9u)>>16)/65536.; }
uint sSeed(int id,int lev,ivec2 c){ return sMix(sMix(uint(id)*73856093u^uint(lev+1)*83492791u)+uint(c.x+32768)*2654435761u+uint(c.y+32768)*40503u); }
)";
    // Which block stands in a square, the same on every level. On walls all is a third as large, and deeper.
    static constexpr const char* kBlock=R"(
float cell(int l){ return (l==0?48.:l==1?12.:l==2?3.:.75)*dV.w; }
bool one(int id,int lev,ivec2 c,float dark,out vec4 q,out float high,out uint h){
  float k=cell(lev), deep=(.4+.6*dark)*step(dV.w,.7); h=sSeed(id,lev,c); q=vec4(0.); high=0.; if(sPart(h,0)>(lev==0?.93:dark>.5?(lev==1?.92:.62):dV.w<.7?(lev==1?.60:.30):lev==1?.50:.24)) return false;
  float a0=floor(sPart(h,1)*3.)*.25, a1=1.-floor(sPart(h,2)*3.)*.25, b0=floor(sPart(h,5)*3.)*.25, b1=1.-floor(sPart(h,6)*3.)*.25, t=sPart(h,3);
  if(a1<=a0) a1=a0+.25; if(b1<=b0) b1=b0+.25; if(lev==0){ a0*=.5; a1=.5+a1*.5; b0*=.5; b1=.5+b1*.5; }
  float gap=lev==0?.010:.02; q=vec4((vec2(c)+vec2(a0+a1,b0+b1)*.5)*k,(vec2(a1-a0,b1-b0)*.5-gap)*k);
  high=k*(lev==0?(.010+.022*t*t)*(1.+5.*deep):lev==1?(dark>.5?.10+.55*t*t:.02+.10*t*t):(dark>.5?.10+.45*t*t:.05+.22*t*t)); return true; }
)";
    static constexpr const char* kBlocksV=R"(
layout(location=0) in vec4 aBox;
out vec3 vP,vN,vTa,vTb,vAt; flat out ivec4 vB;
vec2 corner(int i){ vec4 p=dPoly[i/2]; return i%2==0?p.xy:p.zw; }
bool inside(vec2 p){ bool c=false; int n=int(dO.w+.5); vec2 a=corner(n-1); for(int i=0;i<n;i++){ vec2 b=corner(i); if((a.y>p.y)!=(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x) c=!c; a=b; } return c; }
bool stands(vec4 q){ return inside(q.xy+q.zw)&&inside(q.xy-q.zw)&&inside(q.xy+vec2(q.z,-q.w))&&inside(q.xy+vec2(-q.z,q.w)); }
void main(){
  vP=vN=vTa=vTb=vAt=vec3(0.); vB=ivec4(0); gl_Position=vec4(0.,0.,-9.,1.); int id=int(dHow.x+.5), lev=int(dHow.y+.5), row=int(dGrid.z+.5);
  ivec2 c=ivec2(floor(dGrid.xy+.5))+ivec2(gl_InstanceID%row,gl_InstanceID/row); vec4 q; float high; uint h; if(!one(id,lev,c,dU.w,q,high,h)) return;
  vec3 at=dO.xyz+dU.xyz*q.x+dV.xyz*q.y; float grow=1.-smoothstep(.62,.97,length(at-dEye.xyz)/dHow.z); if(grow<=0.||!stands(q)) return;
  float base=0.; vec2 o=q.xy; for(int l=lev-1;l>=0;l--){ vec4 Q; float H; uint g; if(one(id,l,ivec2(floor(o/cell(l))),dU.w,Q,H,g)&&all(lessThanEqual(abs(o-Q.xy),Q.zw))&&stands(Q)){ base+=H; o=Q.xy; } }
  high*=grow; int f=int(aBox.w+.5); vec2 e=q.xy+aBox.xy*q.zw; float z=base+aBox.z*high-(1.-aBox.z)*.05; vP=fromEye(dO.xyz+dU.xyz*e.x+dV.xyz*e.y+dN.xyz*z); vec3 n,ta,tb;
  if(f==0){ n=dN.xyz; ta=dU.xyz; tb=dV.xyz; vAt=vec3(e,high); } else if(f<3){ n=f==1?dU.xyz:-dU.xyz; ta=dV.xyz; tb=dN.xyz; vAt=vec3(e.y,aBox.z*high,high); } else { n=f==3?dV.xyz:-dV.xyz; ta=dU.xyz; tb=dN.xyz; vAt=vec3(e.x,aBox.z*high,high); }
  vN=turned(n); vTa=turned(ta); vTb=turned(tb); vB=ivec4(int(h&0x7fffffffu),f,lev,0); gl_Position=clipOf(vP); }
)";
    // Each square of 48 m is cut into sixteen, down to what a pixel sees. Windows: storeys of 4.5 m, rooms of 26 m, a few lit panes in a row; from afar a pane keeps its light and spreads over a pixel.
    static constexpr const char* kPaint=R"(
float edge(float d,float w,float px){ return (1.-smoothstep(w*.5,w*.5+px,d))*min(w/px,1.); }
vec3 windows(vec2 p,float px,int id,float busy,out float pane){
  pane=0.; vec2 room=vec2(26.,4.5), c=floor(p/room), q=p-c*room; uint h=sSeed(id,9,ivec2(c)); float on=1.-smoothstep(3.,14.,px);
  vec3 warm=mix(vec3(1.,.80,.52),vec3(.86,.93,1.),step(.78,sPart(h,3))); vec3 mean=vec3(1.,.84,.6)*busy*.055*(1.-on); if(sPart(h,0)>busy) return mean;
  float n=3.+floor(sPart(h,1)*8.), x0=1.5+sPart(h,2)*(22.-n*1.9), x=(q.x-x0)/1.9, i=floor(x); if(i<0.||i>=n||sPart(h,int(i)+5)>.8) return mean;
  vec2 d=abs(vec2((x-i-.5)*1.9,q.y-2.4)), half_=vec2(.62,.30), r=max(half_,vec2(px*.6)), k=1.-smoothstep(r-px*.5,r+px*.5,d); pane=k.x*k.y*min(half_.x/r.x,1.);
  float glass=.65+.35*step(.06,abs(d.x-.31)); return mean+warm*k.x*k.y*(half_.x*half_.y)/(r.x*r.y)*glass*(1.5+1.5*sPart(h,4))*on; }
struct Look { vec3 base; float rough,spec,ao; vec2 bend; vec3 lamp; };
// p: metres on the face, px: metres in a pixel, dark: machinery instead of armour, wall: has windows, size: the first square.
Look paint(vec2 p,float px,uint seed,int id,float dark,float wall,float size,float busy){
  float tint=0., seam=0., gloss=0.; vec2 bend=vec2(0.), q0=p; p/=size;
  for(int l=0;l<6;l++){
    float seen=1.-smoothstep(.10,.42,px/size); if(seen<=0.) break; vec2 c=floor(p), q=p-c; uint h=sMix(seed+uint(int(c.x)+32768)*2654435761u+uint(int(c.y)+32768)*40503u);
    vec2 lo=floor(vec2(sPart(h,1),sPart(h,2))*3.)*.125, hi=1.-floor(vec2(sPart(h,3),sPart(h,4))*3.)*.125, e=min(q-lo,hi-q)*size; float m=min(e.x,e.y), soft=max(px*.7,size*.002), in_=smoothstep(-soft,soft,m), much=l==0?1.1:l==1?1.:l==2?.62:.34;
    tint+=((sPart(h,5)-.5)*in_*.40+(sPart(h,6)-.5)*.16)*seen*much*(1.+dark); gloss+=(sPart(h,7)-.5)*in_*seen;
    float w=max(size*.0075,.012), r=max(w*2.,px*1.2), on=(1.-smoothstep(r*.5,r,abs(m)))*min(w*2./px,1.)*seen*much; bend+=(e.x<e.y?vec2(q.x-lo.x<hi.x-q.x?-1.:1.,0.):vec2(0.,q.y-lo.y<hi.y-q.y?-1.:1.))*on*sign(sPart(h,8)-.35)*.55;
    vec2 g=min(q,1.-q)*size; ivec2 G=ivec2(floor(q0/size)), E=G+ivec2(step(.5,q)); float ex=sPart(sSeed(id,20+l,ivec2(E.x,G.y)),1)<.5?1e3:g.x, ey=sPart(sSeed(id,30+l,ivec2(G.x,E.y)),1)<.5?1e3:g.y;      // half of the lines are left out: no regular grid
    seam=max(seam,max(edge(min(ex,ey),w*1.6,px)*.75,edge(abs(m),w,px)*.55)*seen*much);
    if(size<4.&&dark<.5&&px<.03){ vec2 b=min(q-lo,hi-q)*size-size*.04; float k=length(vec2(min(b.x,b.y),(fract(max(b.x,b.y)/(size*.11))-.5)*size*.11)); seam=max(seam,(1.-smoothstep(size*.006,size*.006+px,k))*.5*step(0.,m)); }
    seed=h; p=q*4.; size*=.25; }
  Look o; float pane=0.; o.lamp=vec3(0.); if(wall>0.){ o.lamp=windows(q0,px,id,busy*wall,pane); tint-=pane*.4; }
  float a=mix(.40,.155,dark)*(1.+tint*1.15); o.base=clamp(a,.03,.8)*(1.-.82*seam)*vec3(.965,.99,1.03); o.rough=clamp(mix(.50,.62,dark)-gloss*.22,.25,.9); o.spec=mix(.055,.04,dark)*(1.-seam); o.ao=1.-.5*seam; o.bend=bend; return o; }
)";
    // vP: metres from the eye, h: the same place in the ship. No air and no sky: what the sun does not reach has the light the station throws back, the light of the open bays and lamps.
    static constexpr const char* kLight=R"(
in vec3 vP,vN; layout(location=0) out vec4 o;
vec3 turned(vec3 n){ return dAxis[0].xyz*n.x+dAxis[1].xyz*n.y+dAxis[2].xyz*n.z; }
vec3 inShip(vec3 v){ return vec3(dot(v,dAxis[0].xyz),dot(v,dAxis[1].xyz),dot(v,dAxis[2].xyz)); }
float bayLight(vec3 h){ float l=0.; for(int i=0;i<2;i++){ vec4 b=dBay[i]; vec3 c=vec3(b.x,0.,b.w-6.), s=vec3(b.y,b.z,0.), d=clamp(h,c-s,c+s)-h; if(h.z<b.w+4.&&abs(h.x-b.x)<b.y+12.&&abs(h.y)<b.z+12.) l+=1./(1.+dot(d,d)*.004); } return l; }
void depth(){ float t=length(vP), s=t/dEye.w; if(s>50.) s=50.*(1.+log(s/50.)); gl_FragDepth=clamp(1.-(dLens.x/max(s*dot(vP/t,dLook.xyz),1e-6)-dLens.y),0.,.9999999); }
void finish(vec3 N,vec3 flat_,Look k){
  vec3 V=-normalize(vP), S=aTo.xyz, E=aSun.rgb, h=inShip(vP)+dEye.xyz; float e1=dot(E,vec3(.3333)), ns=max(dot(N,S),0.), sun=ns>0.&&dot(flat_,S)>0.?sunMaps(vP/dEye.w,flat_,1.):0., a=k.rough*k.rough, e=2./(a*a+1e-3);
  vec3 H=normalize(V+S), L=k.base*.3183*E*ns*sun+E*pow(max(dot(N,H),0.),e)*(e+8.)*.0085*k.spec*ns*sun;
  L+=k.base*.3183*E*(dHost.w*(.18+.82*max(dot(N,dHost.xyz),0.))+.004)*k.ao+k.base*vec3(1.,.93,.80)*e1*.20*bayLight(h);
  L+=k.lamp*e1*(.05+.09*(1.-sun))+k.base*torchLight(vP,N);
  if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=vec3(0.);
  o=vec4(rtsEncodeScene(L),1.); }
)";
    static constexpr const char* kFormF=R"(
in vec3 vL,vLN; flat in ivec4 vM; uniform highp sampler2D tex1;
void axes(vec3 n,out vec3 u,out vec3 v){ u=abs(n.z)>.6?normalize(vec3(1.,0.,0.)-n*n.x):normalize(cross(vec3(0.,0.,1.),n)+vec3(0.,1e-6,0.)); v=cross(n,u); }
void main(){
  depth(); vec3 N=normalize(vN), V=-normalize(vP), n=normalize(vLN); float px=length(vP)*dLook.w/sqrt(max(abs(dot(N,V)),.04)), e1=dot(aSun.rgb,vec3(.3333)); int m=vM.y, id=vM.x;
  if(m==2){ float f=max(dot(N,V),0.); o=vec4(rtsEncodeScene(vec3(.20,.50,1.)*(1.2+3.2*f*f)*e1*.16),1.); return; }
  if(m==3){ o=vec4(rtsEncodeScene(vec3(1.,.86,.6)*e1*.25),1.); return; }
  if(abs(vL.x-dDoor.x)<dDoor.y&&abs(vL.y)<dDoor.z&&vL.z>dDoorZ.x&&vL.z<dDoorZ.y){ if(dDoor.w>0.) discard; float a=abs(fract(vL.y/3.+.5)-.5)*3.; o=vec4(rtsEncodeScene(mix(vec3(.01),vec3(1.,.90,.70)*.2,smoothstep(.12,.12+px,a))*e1),1.); return; }
  float dark=float(m); vec3 u,v; Look k;
  if(vM.z==1){ vec3 a=abs(n); u=a.x>a.y&&a.x>a.z?vec3(0.,1.,0.):vec3(1.,0.,0.); v=a.z>=a.x&&a.z>=a.y?vec3(0.,1.,0.):vec3(0.,0.,1.); k=paint(vec2(dot(vL,u),dot(vL,v)),px,77u+uint(m),1,dark,0.,12.,0.); k.bend*=.4; }
  else { axes(n,u,v); vec3 c=id>0&&id<=textureSize(tex1,0).x?texelFetch(tex1,ivec2(id-1,0),0).xyz:vec3(0.); float wall=1.-smoothstep(.45,.75,abs(n.z)); k=paint(vec2(dot(vL-c,u),dot(vL-c,v)),px,sMix(uint(id)),id,dark,wall,48.,dark>.5?.30:.26); }
  finish(normalize(N+turned(u*k.bend.x+v*k.bend.y)*.6*(dot(n,vLN)>.99&&vM.z==0?1.:0.)),N,k); }
)";
    static constexpr const char* kBlocksF=R"(
in vec3 vTa,vTb,vAt; flat in ivec4 vB;
void main(){
  depth(); vec3 N=normalize(vN), V=-normalize(vP); float px=length(vP)*dLook.w/sqrt(max(abs(dot(N,V)),.04)); uint h=uint(vB.x); int f=vB.y, lev=vB.z; float side=f>0?1.:0., own=lev==0?0.:sPart(h,20)-.5;
  float dark=lev>0&&sPart(h,21)<.22?1.-dU.w:dU.w; dark=mix(dark,.6,side*.35); Look k=paint(vAt.xy,px,sMix(h+uint(f)),int(h&65535u)+f,dark,side*step(3.,vAt.z),lev==0?12.:lev==1?6.:1.5,.4);
  k.base*=1.+own*.5; float foot=side>0.?smoothstep(0.,min(vAt.z,2.)*.8+.02,vAt.y):1.; k.ao*=mix(.45,1.,foot); k.base*=mix(.72,1.,foot);
  finish(normalize(N+(vTa*k.bend.x+vTb*k.bend.y)*.6),N,k); }
)";
};

} // namespace genesis::world
