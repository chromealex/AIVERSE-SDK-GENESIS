#pragma once
// Famous buildings with models of their own, docs/landmarks.md. Where they stand is the table of planet/Landmarks.h: the city leaves their
// place empty. A model has five details, tools/landmarks/pack.py; one melts into the next through a net of dots, so nothing jumps.
// Twenty-one stuffs (Stuffs.h) carry the look close by: brick, plaster, scales, gold; they are fetched when the first building is near.
//
//   Wants: face 0, level the detail, x the building: eight bytes, the height of the ground as a double, then the opened file of pack.py
//          face 1, level 0, x the stuff, y side / 256:  every level of `look`, then of `form`, from the largest to one dot, RGBA
#include "Etc.h"
#include "../planet/Landmarks.h"
#include "Air.h"
#include "Ground.h"
#include "Stuffs.h"
#include "Volume.h"
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {

class Landmarks final : public Layer {
public:
    int side=1024;              // of a stuff, dots; 512 on a phone
    bool packed=false;          // stuffs come as Etc.h says
    int finest=0;               // the first detail there is; 1 on a phone
    double near=1;              // the distances of the details are this many times as long

    Landmarks(int body, aiverse::render::Renderer3D& r, std::function<const Air*(int)> air) : body_(body), renderer_(r), air_(std::move(air)) {}
    const char* name() const override { return "landmarks"; }
    /// Which of the bodies is the Earth.
    void body(int b) { body_=b; }
    const std::string& error() const { return error_; }
    std::size_t triangles() const { std::size_t n=0; for (const auto& d:draw_) n+=d.mesh->count/3; return n; }

    bool init(gfx::Device& dev) override {
        const auto fail=[&](const char* what) { error_=std::string("landmarks: ")+what+": "+std::string(dev.lastError()); return false; };
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1), v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kBlock+kVertex, f=head+kShadowGlsl+kBlock+kStuffGlsl+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=3; d.textureSlots=6; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="Landmarks"; shader_=dev.createShader(d); if (!shader_.valid()) return fail("shader");
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="Landmarks, shadow"; castShader_=dev.createShader(d); if (!castShader_.valid()) return fail("shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=20; p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="Landmarks"; p.attrCount=5;
        for (int i=0;i<5;++i) p.attrs[i]={std::uint32_t(i),i==3 ? gfx::VertexFormat::UByte4N : gfx::VertexFormat::UByte4,std::uint32_t(4*i)};
        pipe_=dev.createPipeline(p); p.shader=castShader_; p.attrCount=2; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="Landmarks, shadow"; castPipe_=dev.createPipeline(p);
        if (!pipe_.valid() || !castPipe_.valid()) return fail("pipelines");
        gfx::SamplerDesc s; s.addressU=s.addressV=gfx::SamplerAddressMode::Repeat; s.maxAnisotropy=8; sampler_=dev.createSampler(s);
        return stuffs(dev,1) || fail("textures");
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        draw_.clear(); open_.clear(); now_=f.seconds; share_=1; close_=1e300; if (!air_(body_) || f.altitude>kHigh*1.2 || f.altitude<-20) { if (stuffSide_>1 && now_>usedStuffs_+20) rest(dev,body_); return; }
        const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; std::size_t all=0, have=0; bool wantStuffs=false;
        for (std::size_t i=0;i<one_.size();++i) {
            auto& o=one_[i]; const auto& w=town::kLandmarks[i]; const Vec up=planet::direction(w.lat,w.lon), at=up*(f.radius+(o.known ? o.high : planet::length(f.eye)-f.altitude-f.radius)); const Vec to=at-f.eye; const double flat=planet::length(to);
            if (flat>kHigh*1.3) continue;
            // From the eye to the box of the model.
            const Vec turned=axis(w,0), north=axis(w,1); const double x=-planet::dot(to,turned), y=-planet::dot(to,north), z=-planet::dot(to,up); const float* m=o.box; double d;
            if (o.known) { const double dx=std::max(std::fabs(x-m[0])-m[3],0.), dy=std::max(std::fabs(y-m[1])-m[4],0.), dz=std::max(std::fabs(z-m[2])-m[5],0.); d=std::sqrt(dx*dx+dy*dy+dz*dz); } else d=std::max(flat-w.clear,0.);
            const double tall=o.known ? 2*std::max(m[5],m[3]) : 60, seen=tall/std::max(d,1.)/pixel; if (seen<.7) continue;
            const double need=f.needed(o.known ? at+turned*double(m[0])+north*double(m[1])+up*double(m[2]) : at,o.known ? std::sqrt(double(m[3])*m[3]+double(m[4])*m[4]+double(m[5])*m[5]) : w.clear+400.);
            if (need>0) o.view=now_; const bool idle=now_-o.view>Frame::kIdle && o.mesh[std::size_t(kDetails-1)].points.valid();       // behind the camera the coarsest one stands
            // Which details this distance needs and how much of each: `a` is the finer one.
            int a=kDetails-1; double mix=0; for (int k=0;k<kDetails-1 && !idle;++k) { const double e=kUpTo[k]*near; if (d<e) { a=k; mix=std::clamp((d/e-.8)/.2,0.,1.); break; } }
            const int fine=std::max(a,finest), coarse=std::max(a+(mix>0 ? 1 : 0),finest); if (fine==coarse) mix=0;
            if (idle) for (int k=0;k<kDetails-1;++k) if (k!=fine && o.mesh[std::size_t(k)].points.valid()) drop(dev,o.mesh[std::size_t(k)]);
            for (const int k:{kDetails-1,coarse,fine}) { if (need<=0 && k!=kDetails-1 && !o.mesh[std::size_t(k)].points.valid()) continue; auto& s=o.mesh[std::size_t(k)]; s.used=now_; if (&s==&o.mesh[std::size_t(kDetails-1)] || k!=kDetails-1) ++all; if (s.points.valid()) ++have; else if (now_>=s.failed) open_.push_back({body_,{0,k,int(i),0},(k==kDetails-1 ? 60 : 30)/(1+d*.002)}); }
            // Until a detail comes the nearest one that is here stands for it.
            const auto stand=[&](int k) { for (int j=k;j<kDetails;++j) if (o.mesh[std::size_t(j)].points.valid()) return j; for (int j=k-1;j>=0;--j) if (o.mesh[std::size_t(j)].points.valid()) return j; return -1; };
            const int p=stand(fine), q=stand(coarse); const float whole=float(std::clamp((seen-.7)/1.6,0.,1.));
            if (p>=0 && o.known) { if (p==q || mix<=0) draw_.push_back({&o,&o.mesh[std::size_t(p)],at,d,0,whole,p,int(i)}); else { draw_.push_back({&o,&o.mesh[std::size_t(p)],at,d,float(mix),1,p,int(i)}); draw_.push_back({&o,&o.mesh[std::size_t(q)],at,d,0,float(mix),q,int(i)}); } }
            if (d<3500*near && !idle) { wantStuffs=true; usedStuffs_=now_; for (const auto s:o.stuffs) needs_|=1u<<s; } close_=std::min(close_,std::max(d,.15));
        }
        for (auto& o:one_) for (int k=0;k<kDetails-1;++k) if (auto& s=o.mesh[std::size_t(k)]; s.points.valid() && s.used<now_-(k<2 ? 20 : 90)) drop(dev,s);
        if (wantStuffs) { if (stuffSide_!=side || (side>1 && room_<kStuffs && needs_>>room_)) { if (!stuffs(dev,side)) { error_="landmarks: textures"; side=1; } }
            // Packed layers go into arrays made anew. Once all are in, their bytes are let go; for a new stuff the others come again, and until then the old arrays stay.
            if (packed && side>1) { if (!stack_.on() && needs_&~has_) { stack_.start(side,room_); has_=0; } const bool whole=!(needs_&~has_); if (stack_.on() && stack_.due(now_,whole) && (whole || !dressed_)) { for (auto& v:view_) { if (v.valid()) dev.destroyTextureView(v); v={}; } if (stack_.build(dev,now_,sheet_,"stuffs, packed")) { if (whole) stack_.stop(), dressed_=true; bare_=false; } else { error_="landmarks: textures"; side=1; } } }
            for (int i=0;i<kStuffs && side>1;++i) if (needs_>>i&1) { ++all; if (has_>>i&1) ++have; else if (now_>=stuffFailed_) open_.push_back({body_,{1,packed,i,side/256},25.}); } }
        else if (stuffSide_>1 && now_>usedStuffs_+20) stuffs(dev,1);
        share_=all ? double(have)/double(all) : 1;
    }
    void wants(std::vector<Want>& list) override { list.insert(list.end(),open_.begin(),open_.end()); }
    int ahead(gfx::Device&, const Frame& f, std::vector<Want>& out) override {
        if (f.body!=body_ || !air_(body_) || f.altitude>kHigh || f.altitude<-20) return 0; int all=0;
        for (std::size_t i=0;i<one_.size();++i) {
            auto& o=one_[i]; const auto& w=town::kLandmarks[i]; const Vec at=planet::direction(w.lat,w.lon)*(planet::length(f.eye)-f.altitude); const double d=std::max(planet::length(at-f.eye)-w.clear,0.);
            if (d>kHigh || f.needed(at,w.clear+400.)<=0) continue;
            int a=kDetails-1; for (int k=0;k<kDetails-1;++k) if (d<kUpTo[k]*near) { a=k; break; }
            a=std::max(a,finest); for (const int k:{kDetails-1,a}) { if (k==a && all && a==kDetails-1) continue; auto& s=o.mesh[std::size_t(k)]; ++all; s.used=f.seconds; if (!s.points.valid() && now_>=s.failed) out.push_back({body_,{0,k,int(i),0},(k==kDetails-1 ? 60 : 30)/(1+d*.002)}); }
        }
        return all;
    }
    void give(gfx::Device& dev, int, const planet::Tile& t, const std::uint8_t* b, std::size_t size) override {
        if (t.face==1) { if (!stuff(dev,t.x,t.y*256,b,size)) stuffFailed_=now_+20; return; }
        if (t.x<0 || t.x>=int(one_.size()) || t.level<0 || t.level>=kDetails) return;
        auto& o=one_[std::size_t(t.x)]; auto& s=o.mesh[std::size_t(t.level)]; if (s.points.valid()) return; s.failed=now_+20;
        std::uint32_t n[2]; double high=0; constexpr std::size_t head=8+4+8+28; if (size<head || std::memcmp(b+8,"GLMK",4)) return; std::memcpy(&high,b,8); std::memcpy(n,b+12,8); std::memcpy(s.box,b+20,28); b+=head; const std::size_t N=n[0]; if (size!=head+N*20+std::size_t(n[1])*4 || !N) return;
        // Five streams go back into points of twenty bytes.
        std::vector<std::uint8_t> v(N*20); static constexpr std::size_t at[]{0,8,12,16,20}; const auto* from=b; std::array<bool,32> met{};
        for (int k=0;k<4;++k) { const auto w=at[k+1]-at[k]; for (std::size_t i=0;i<N;++i) std::memcpy(&v[i*20+at[k]],from+i*w,w); from+=N*w; }
        for (std::size_t i=0;i<N;++i) met[std::min<std::size_t>(v[i*20+6],kStuffs-1)]=true;
        gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=v.size(); q.data=v.data(); s.points=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.size=std::size_t(n[1])*4; q.data=from; s.index=dev.createBuffer(q); s.count=n[1];
        if (!o.known) { o.known=true; o.high=high; } o.stuffs.clear(); for (int i=0;i<kStuffs;++i) if (met[std::size_t(i)]) o.stuffs.push_back(i);
        o.box[0]=s.box[0]; o.box[1]=s.box[1]; o.box[2]=s.box[2]; for (int k=0;k<3;++k) o.box[3+k]=s.box[3+k]; }

    void casts(const Frame& f, Casts& out) override {
        if (f.body==body_) for (const auto& d:draw_) if (d.lo<=0 && d.distance<4000 && log_.tell(std::uint64_t(d.place)<<4|std::uint64_t(d.detail),f.eye)) { const auto* m=d.of->box; out.changed.push_back({d.at,std::hypot(std::fabs(double(m[0]))+m[3],std::fabs(double(m[1]))+m[4],std::fabs(double(m[2]))+m[5])}); }
        log_.sweep();
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty() || f.altitude>9000 || f.column.moving) return;
        dev.setPipeline(castPipe_);
        for (std::size_t i=0;i<draw_.size();++i) { const auto& d=draw_[i]; if (d.lo>0 || d.distance>4000 || !falls(f,d)) continue;     // the coarser of two, and never the finest: the map of the sun has no dots for it
            Drawn e=d; if (d.detail==0 && d.of->mesh[1].points.valid()) e.mesh=&d.of->mesh[1];      // not a still coarser one: its pavements lie higher and would shade these
            put(dev,f,e,f.sunClip); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* air=air_(body_); if (!air || !air->sheets) return;
        dev.setPipeline(pipe_); bindSun(renderer_); air->bind(dev,1); for (int i=0;i<2;++i) etcBind(dev,4+i,sheet_[i],view_[i],sampler_);
        for (const auto& d:draw_) if (inView(f,d)) put(dev,f,d,{});
    }
    double nearest(int body, Vec, double) override { return body==body_ ? close_ : 1e300; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    void rest(gfx::Device& dev, int body) override {
        if (body!=body_) return;
        draw_.clear(); open_.clear(); for (auto& o:one_) for (auto& s:o.mesh) drop(dev,s); if (stuffSide_>1) stuffs(dev,1);
    }
    void shutdown(gfx::Device& dev) override {
        for (auto& o:one_) for (auto& s:o.mesh) drop(dev,s); clear(dev); if (sampler_.valid()) dev.destroySampler(sampler_); sampler_={};
        for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&castShader_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
    }

private:
    static constexpr int kDetails=5; static constexpr double kUpTo[kDetails-1]{55,220,800,3000}, kHigh=130000;      // metres to the box of the model
    struct Mesh { gfx::BufferHandle points, index; std::uint32_t count=0; float box[7]{}; double used=0, failed=0; };
    struct One { bool known=false; double high=0, view=-1e9; float box[6]{}; std::array<Mesh,kDetails> mesh; std::vector<int> stuffs; };
    CastLog log_;
    struct Drawn { One* of; Mesh* mesh; Vec at; double distance; float lo, hi; int detail, place; };
    struct Block { float east[4], north[4], up[4], at[4], middle[4], half[4], more[4], clip[16]; };

    static Vec axis(const town::Landmark& w, int which) {        // east and north of the model
        const double la=w.lat*planet::kPi/180, lo=w.lon*planet::kPi/180, t=w.turn*planet::kPi/180; const Vec e{-std::sin(lo),0,-std::cos(lo)}, n{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        return which==0 ? e*std::cos(t)-n*std::sin(t) : e*std::sin(t)+n*std::cos(t); }
    void put(gfx::Device& dev, const Frame& f, const Drawn& d, const aiverse::render::mat4& clip) {
        const auto& w=town::kLandmarks[std::size_t(d.place)]; Block b{}; const auto set=[&](float* o, Vec v, double last) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); o[3]=float(last); };
        const auto o=f.toScene(d.at); const float* m=d.mesh->box; set(b.east,axis(w,0),0); set(b.north,axis(w,1),0); set(b.up,planet::direction(w.lat,w.lon),std::fmod(f.seconds,4096.));
        b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); for (int k=0;k<3;++k) b.middle[k]=m[k], b.half[k]=m[3+k]; b.middle[3]=d.lo; b.half[3]=d.hi;
        b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.more[1]=d.detail==kDetails-1 || stuffSide_<2 || bare_ ? 0.f : 1.f; b.more[2]=w.flood; b.more[3]=float(f.radius); std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(d.mesh->points); dev.setIndexBuffer(d.mesh->index); dev.drawIndexed(d.mesh->count,0);
    }
    static bool inView(const Frame& f, const Drawn& d) {
        const auto& w=town::kLandmarks[std::size_t(d.place)]; const float* m=d.mesh->box; const auto c=f.toScene(d.at+axis(w,0)*double(m[0])+axis(w,1)*double(m[1])+planet::direction(w.lat,w.lon)*double(m[2])); const auto v=f.camera.view();
        const float r=float(std::sqrt(m[3]*m[3]+m[4]*m[4]+m[5]*m[5])/f.unit), z=-(v.at(2,0)*c.x+v.at(2,1)*c.y+v.at(2,2)*c.z); if (z<-r) return false;
        const float th=std::tan(f.camera.fovY*.5f)*1.1f, as=float(f.width)/float(f.height), x=std::fabs(v.at(0,0)*c.x+v.at(0,1)*c.y+v.at(0,2)*c.z), y=std::fabs(v.at(1,0)*c.x+v.at(1,1)*c.y+v.at(1,2)*c.z), tx=th*as*(1+std::fabs(f.camera.lensShift.x)), ty=th*(1+std::fabs(f.camera.lensShift.y));
        return x<z*tx+r*std::sqrt(1+tx*tx) && y<z*ty+r*std::sqrt(1+ty*ty);
    }
    /// Into the map of the sun that is drawn now.
    static bool falls(const Frame& f, const Drawn& d) {
        const auto& w=town::kLandmarks[std::size_t(d.place)]; const float* m=d.mesh->box; const Vec c=d.at+axis(w,0)*double(m[0])+axis(w,1)*double(m[1])+planet::direction(w.lat,w.lon)*double(m[2]);
        return f.column.meets(c-f.eye,std::sqrt(double(m[3])*m[3]+double(m[4])*m[4]+double(m[5])*m[5])); }
    static void drop(gfx::Device& dev, Mesh& s) { for (auto* b:{&s.points,&s.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } s.count=0; s.failed=0; }
    void clear(gfx::Device& dev) { for (int i=0;i<2;++i) { if (view_[i].valid()) dev.destroyTextureView(view_[i]); view_[i]={}; if (sheet_[i].valid()) dev.destroyTexture(sheet_[i]); sheet_[i]={}; } has_=0; }
    /// The two arrays of the stuffs, empty. One dot a side: nothing is near.
    bool stuffs(gfx::Device& dev, int n) {
        clear(dev); stack_.stop(); dressed_=false; bare_=packed; stuffSide_=n; if (packed) n=1; if (stuffSide_<2) needs_=0; room_=needs_>>kUsual ? kStuffs : kUsual; int levels=1; while (n>>levels) ++levels;
        for (int i=0;i<2;++i) { gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture2DArray; t.width=t.height=n; t.arrayLayers=room_; t.mipLevels=levels; t.label=i ? "stuffs, form" : "stuffs"; sheet_[i]=dev.createTexture(t); gfx::TextureViewDesc v; v.dimension=t.dimension; v.mipLevelCount=levels; v.arrayLayerCount=room_; view_[i]=dev.createTextureView(sheet_[i],v); if (!view_[i].valid()) return false; }
        return true;
    }
    bool stuff(gfx::Device& dev, int layer, int n, const std::uint8_t* b, std::size_t size) {
        if (layer>=room_ && layer<kStuffs) return true; if (layer<0 || layer>=kStuffs || n!=stuffSide_ || n<2) return n!=stuffSide_; if (packed) { if (!stack_.on()) return true; if (!stack_.put(layer,b,size)) return false; has_|=1u<<layer; return true; } std::size_t all=0; for (int k=n;k;k/=2) all+=std::size_t(k)*std::size_t(k)*4; if (size!=2*all) return false;
        for (int i=0;i<2;++i) { int level=0; for (int k=n;k;k/=2,++level) { gfx::TextureUploadDesc u; u.mipLevel=level; u.arrayLayer=layer; u.width=u.height=k; u.rowPitchBytes=k*4; u.data=b; if (!dev.updateTextureRegion(sheet_[i],u)) return false; b+=std::size_t(k)*std::size_t(k)*4; } }
        has_|=1u<<layer; return true;
    }

    int body_; aiverse::render::Renderer3D& renderer_; std::function<const Air*(int)> air_; std::string error_; double now_=0, share_=1, close_=1e300, usedStuffs_=0, stuffFailed_=0; std::array<One,town::kLandmarks.size()> one_; std::vector<Drawn> draw_; std::vector<Want> open_;
    gfx::ShaderHandle shader_, castShader_; gfx::PipelineHandle pipe_, castPipe_; gfx::TextureHandle sheet_[2]; gfx::TextureViewHandle view_[2]; gfx::SamplerHandle sampler_; static constexpr int kUsual=17; int stuffSide_=0, room_=kStuffs;       // cities use the first seventeen stuffs, the rest are for places of disasters: eleven megabytes each
    std::uint32_t has_=0, needs_=0; EtcStack stack_; bool dressed_=false, bare_=false;      // arrays of all that was wanted stand; there are none yet

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 lEast, lNorth, lUp, lAt, lMiddle, lHalf, lMore; mat4 lClip; };
// Metres in the axes of the building.
vec3 metres(vec4 a,vec4 b){ return lMiddle.xyz+lHalf.xyz*(vec3(a.x+a.y*256.,a.z+a.w*256.,b.x+b.y*256.)/32767.5-1.); }
vec3 scene(vec3 p){ return lAt.xyz+lEast.xyz*p.x+lNorth.xyz*p.y+lUp.xyz*p.z; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec4 a_a; layout(location=1) in vec4 a_b;
void main(){ gl_Position=lClip*vec4(scene(metres(a_a,a_b)),1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 a_a; layout(location=1) in vec4 a_b; layout(location=2) in vec4 a_n; layout(location=3) in vec4 a_c; layout(location=4) in vec4 a_uv;
out vec3 v_pos; out vec3 v_n; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec3 v_c; out vec2 v_uv; out float v_gloss; out float v_z; flat out float v_stuff;
void main(){ vec3 p=metres(a_a,a_b), s=scene(p), n=a_n.xyz/127.-128./127.; float dist=length(s)*lAt.w; vec3 up=normalize(lUp.xyz);
  v_pos=s; v_n=normalize(lEast.xyz*n.x+lNorth.xyz*n.y+lUp.xyz*n.z); v_c=a_c.rgb*a_c.rgb; v_uv=(a_uv.xz+a_uv.yw*256.)/512.; v_gloss=a_b.w/255.; v_stuff=a_b.z; v_z=p.z;
  float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(s*lAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; v_sky=mix(v_sky,vec3(dot(v_sky,vec3(.2126,.7152,.0722))),.38); airThrough(normalize(s),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kFragment=R"(
uniform highp sampler2DArray tex4; uniform highp sampler2DArray tex5;
in vec3 v_pos; in vec3 v_n; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec3 v_c; in vec2 v_uv; in float v_gloss; in float v_z; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float speck(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); vec4 h=fract(sin(mod(vec4(dot(i,vec2(127.1,311.7)),dot(i+vec2(1.,0.),vec2(127.1,311.7)),dot(i+vec2(0.,1.),vec2(127.1,311.7)),dot(i+1.,vec2(127.1,311.7))),6283.1853))*43758.547); return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y); }
// A square pit under the lid with a smaller one in its floor: water falls down all the walls. q: metres from the middle on the lid; the eye's ray goes on
// below the ground, which the ground itself could not show. The pools of the World Trade Center: 52.8 m, 9.1 m deep, then 9.6 m and 6 m more.
vec3 well(vec2 q,vec3 v,vec3 up,float foot,float night){
  const float A=26.4, D=9.1, a=4.8; vec3 E=normalize(lEast.xyz), N=normalize(lNorth.xyz), r=-vec3(dot(v,E),dot(v,N),dot(v,up)), s=vec3(dot(aTo.xyz,E),dot(aTo.xyz,N),dot(aTo.xyz,up)); r.z=min(r.z,-1e-3); r+=vec3(1e-5,1e-5,0.);
  vec3 p=vec3(q,0.); float w=A, low=-D, inner=0.; float hit=min((sign(r.x)*w-p.x)/r.x,(sign(r.y)*w-p.y)/r.y), fall=(low-p.z)/r.z; vec3 h=p+r*min(hit,fall);
  if(fall<hit&&max(abs(h.x),abs(h.y))<a){ p=h; w=a; low=-D-6.; inner=1.; hit=min((sign(r.x)*w-p.x)/r.x,(sign(r.y)*w-p.y)/r.y); fall=(low-p.z)/r.z; h=p+r*min(hit,fall); }
  float t=lUp.w, high=inner>.5?-D:0., deep=(high-h.z)/(high-low); vec3 c; float sun=0.; if(s.z>.02){ vec2 o=h.xy+s.xy*(high-h.z)/s.z; vec2 e=smoothstep(vec2(w+.3),vec2(w-.3),abs(o)); sun=e.x*e.y; if(inner>.5){ o=h.xy+s.xy*(-h.z)/s.z; e=smoothstep(vec2(A+.3),vec2(A-.3),abs(o)); sun*=e.x*e.y; } }
  float open=inner>.5?.10:mix(.55,.38,deep);
  if(hit<=fall){ bool side=abs(h.x)>abs(h.y); vec2 n=side?vec2(-sign(h.x),0.):vec2(0.,-sign(h.y)); float u=(side?h.y:h.x)+(side?70.:0.), y=-h.z, speed=t*4.5; // threads that part at the teeth of the weir and break up as they fall
    float far=smoothstep(.10,.6,foot+.02*0.), thread=speck(vec2(u*5.2,y*.35-speed*.35)), fine=speck(vec2(u*19.+speck(vec2(u*2.,y*.6-speed*.5))*2.,y*1.3-speed*1.2)), k=smoothstep(.25,.95,thread*.55+fine*.6); k=mix(k,.42,far); k*=mix(.55,1.,smoothstep(0.,.35,deep));
    vec3 rock=vec3(.030,.032,.035), foam=vec3(.62,.66,.68); float nl=max(dot(vec3(n,0.),s),0.); vec3 light=v_sky*open+v_sun*sun*(nl*.7+.25); c=mix(rock,foam,k*.55)*light+v_sky*.03*(1.-k); c+=foam*(1.-smoothstep(0.,.9,h.z-low))*light*.35;
    c+=vec3(1.,.90,.72)*night*mix(.02,.30,smoothstep(.2,1.,deep))*(.25+.75*k)*.35; }
  else { float edge=w-max(abs(h.x),abs(h.y)), rim=inner>.5?9.:max(abs(h.x),abs(h.y))-a; float wave=(speck(h.xy*1.7+vec2(t*.5,-t*.35))+speck(h.xy*3.9-vec2(t*.6,t*.5))-1.)*(1.-smoothstep(.05,.4,foot)); vec3 n=normalize(vec3(wave*.10,(speck(h.yx*2.1+t*.4)-.5)*.10*(1.-smoothstep(.05,.4,foot)),1.));
    vec3 re=reflect(r,n); float F=.03+.97*pow(1.-clamp(dot(-r,n),0.,1.),5.); // what the water mirrors is the falls across, and over them the sky
    float up2=min((sign(re.x)*w-h.x)/(re.x+sign(re.x)*1e-4),(sign(re.y)*w-h.y)/(re.y+sign(re.y)*1e-4))*re.z+h.z; vec3 seen=mix(vec3(.16)*v_sky*open*1.6,v_sky*1.2,smoothstep(-.6,.6,up2)); vec3 light=v_sky*open*1.3+v_sun*max(s.z,0.)*sun;
    float foam=exp(-max(edge-.2,0.)*.9)*(.6+.8*speck(h.xy*3.+vec2(t*1.5,t)))+exp(-max(rim,0.)*6.)*.25; vec3 bed=vec3(.036,.040,.042)*(.8+.4*speck(h.xy*.9)); c=mix(bed,vec3(.6,.64,.66),clamp(foam,0.,.8))*light+seen*F; if(inner>.5) c*=.35;
    float lamp=exp(-edge*.35); c+=vec3(1.,.90,.72)*night*lamp*.06; }
  return c; }
void main(){
  float net=fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715)))); if(net<lMiddle.w||net>=lHalf.w) discard;
  vec3 up=normalize(lUp.xyz), v=-normalize(v_pos), face=cross(dFdx(v_pos),dFdy(v_pos)), n=normalize(v_n); vec2 uv=v_uv, ux=dFdx(uv), uy=dFdy(uv); vec3 px=dFdx(v_pos)*lAt.w, py=dFdy(v_pos)*lAt.w;
  if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n; float foot=length(v_pos)*lAt.w*lMore.x, mu=dot(up,aTo.xyz), night=smoothstep(.05,-.07,mu); int s=int(v_stuff+.5);
  if(v_gloss>.002&&v_gloss<.006){ o_color=vec4(rtsEncodeScene(well(uv-27.,v,up,foot,night)*v_left+v_haze),1.); return; }      // gloss 1/255: the lid of a pit
  vec4 look=stuffLook[s]; vec2 more=stuffMore[s]; float rough=more.x, metal=more.y, deep=1.;
  if(lMore.y>.5){
    float size=1./stuffSize[s]; vec3 at=vec3(uv*size,v_stuff); vec2 gx=ux*size, gy=uy*size; look=textureGrad(tex4,at,gx,gy); vec4 form=textureGrad(tex5,at,gx,gy); vec2 b=form.xy*2.-1.; rough=form.z; deep=form.a;
    // Closer than the dots of a stuff the grain of plaster goes on, eleven times as small.
    float fine=smoothstep(.0022,.0006,foot)*(1.-metal)*(s==8?0.:1.);
    if(fine>0.){ vec3 g=vec3(uv*3.7+.31,1.); vec4 q=textureGrad(tex5,g,ux*3.7,uy*3.7); b+=(q.xy*2.-1.)*fine*.8; look.rgb*=1.+(q.a-.5)*.25*fine; }
    // Along the stuff's own axes on this face.
    vec3 r1=cross(py,n), r2=cross(n,px); float det=dot(px,r1); vec3 T=(r1*ux.x+r2*uy.x)*sign(det), B=(r1*ux.y+r2*uy.y)*sign(det); float big=max(dot(T,T),dot(B,B)); if(big>0.) n=normalize(n*sqrt(max(1.-dot(b,b),.05))+(T*b.x+B*b.y)*inversesqrt(big)); }
  if(s<2&&v_gloss<.5){ look.a=mix(look.a,1.,.85); if(s==1) look.rgb=mix(look.rgb,vec3(.707),.35); }        // painted bricks, their joints too, and plaster under fresh paint
  vec3 base=look.rgb*look.rgb; base=mix(base,base*2.*v_c,look.a); rough=clamp(rough*mix(1.35,.65,v_gloss),.06,1.);
  // Soot and rain: darker in the hollows, dust near the pavement.
  float dust=lMore.z>=0.?smoothstep(1.4,0.,v_z)*.35:0.;      // ruins count their heights from the middle of a square, not from the ground
  base*=mix(1.,.8+.4*deep,1.-metal); base=mix(base,vec3(.16,.145,.125),dust*(1.-metal));
  if(aSeason.x>0.){ float lies=clamp(aSeason.x*1.3*smoothstep(.5,.85,dot(n,up)),0.,1.); base=snowed(base,n,up,1.); metal*=1.-lies; rough=mix(rough,.9,lies); }
  float nl=max(dot(n,aTo.xyz),0.), nv=clamp(dot(n,v),.02,1.), shade=nl>0.?sunShade(v_pos,normalize(face)):0., day=smoothstep(-.02,.04,mu), lift=dot(n,up); shade*=smoothstep(0.,.08,dot(normalize(face),aTo.xyz)+.04);
  vec3 low=v_sky*.22+v_sun*vec3(1.06,1.,.90)*max(mu,0.)*(lMore.z<0.?.30:.21), light=v_sun*nl*shade*day+v_sky*(.5+.5*lift)+low*(.5-.5*lift);
  vec3 F0=mix(vec3(s==8?.11:.04),base,metal), h=normalize(v+aTo.xyz); float a=rough*rough, a2=a*a, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=a*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  vec3 re=reflect(-v,n); float t=dot(re,up), wide=.04+rough*.9; vec3 seen=airRound(re,rough,mix(low,v_sky*mix(1.5,1.05,smoothstep(0.,.7,t)),smoothstep(-wide,wide,t))); vec3 Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*light*(s==8?.4:1.)+seen*Fs*mix(.35+.65*deep,1.,metal)+v_sun*3.14159265*min(D*vis,60.)*F*nl*shade*day;
  // At night lamps at the foot light the walls from below.
  if(night>0.){ vec3 lamp=vec3(1.,.72,.42)*night*max(lMore.z,0.)*(.35+.65*clamp(.55-lift*.6,0.,1.))*mix(1.,.45,clamp(v_z/max(lMiddle.z+lHalf.z,1.),0.,1.)); c+=lamp*(base*(1.-metal)+F0*.7*metal); c+=vec3(1.,.66,.36)*night*.05*base*smoothstep(12.,0.,v_z); }
  if(v_gloss<.002) c=v_c*.31830989*(light*.6+night*22.);      // gloss 0: glass of a lamp or a garland, it shines at night
  if(aTorch.x>0.) c+=(base*(1.-metal)+F0*.4*metal)*torchOn(v_pos,n,normalize(face),lAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world
