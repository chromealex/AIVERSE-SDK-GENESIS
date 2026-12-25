// Drawing the living world (src/Living.h) at game scale with the engine's model instancing.
//
// Every species gets three models built from primitives of its plan, one per render LOD:
//   LOD 0/1  body + one node per leg, wing or tail: the nodes swing with the stride phase, and
//            identical models are drawn instanced by Renderer3D even with per-instance node poses
//   LOD 2    one merged low-poly mesh, bind pose: plain rigid instancing
//   LOD 3    a small box in the coat colour
// Coat colour is the per-instance tint, so a herd of one species is one batch per part.
// Terrain is cut into 128 m tiles around the camera at 1, 2, 4 or 8 m vertex spacing by distance,
// each with a skirt that hides the cracks between spacings, textured with the engine's terrain-pbr
// materials; trees, shrubs and grass of the planet's plans are the engine's TerraWeave (Terra.h).
//
// Real bodies: when the bake cache (Creatures.h, the C++ mesher) has a breed's GLB, that breed is drawn
// skinned instead: LOD 0 with CPU skinning and the individual's leg scale (drawBody), LOD 1 and 2 from
// the engine's baked crowd animation (bakeAnimations: the skin is sampled from a texture, so identical
// models instance) on index-only LOD meshes that addSkinnedLods adds before upload (the engine's
// automatic LOD skips skinned meshes), LOD 3 stays the box. Until a breed is baked, its primitives draw.
//
// Limitations: plant shapes are limited to the engine's Arbor presets; skinned LODs simplify positions and
// normals only, so a far LOD can pull a few vertices across a joint.
#pragma once
#include "Craft.h"
#include "Creatures.h"
#include "Footing.h"
#include "Terra.h"
#include "Critters.h"
#include "Lineage.h"
#include "RegionalForms.h"
#include "engine/render/Animation.h"
#include "meshoptimizer.h"
#include "Herd.h"
#include "Wild.h"
#include "Living.h"
#include "Residency.h"
#include "engine/render/Model.h"
#include "engine/render/GpuOwnedMemory.h"
#include "engine/render/Renderer3D.h"
#include <functional>
#include <optional>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <thread>
#include <cmath>
#include <deque>
#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::scene::crowd {
using render::float3;
using render::float4;
using render::mat4;
using bodyplan::Niche;

inline float3 mixc(float3 a,float3 b,float t) { return a+(b-a)*std::clamp(t,0.f,1.f); }
inline uint32_t rgbOf(float3 c) { return render::rgbaf({c.x,c.y,c.z,1}); }
inline float3 tone(const Spec& s,float3 c) {
    const float t=std::clamp(float(s.temperatureC-15)/30.f,-1.f,1.f);
    return t<0 ? mixc(c,{.78f,.8f,.8f},-t*.6f) : mixc(c,{.78f,.68f,.36f},t*.5f);
}
inline float3 shown(const std::array<float,3>& c,float k=1) {
    return {std::pow(std::clamp(c[0]*k,0.f,1.f),1/2.2f),std::pow(std::clamp(c[1]*k,0.f,1.f),1/2.2f),
            std::pow(std::clamp(c[2]*k,0.f,1.f),1/2.2f)};
}
inline float4 linearOf(const std::array<I,3>& rgb) {
    return {float(rgb[0])*.001f,float(rgb[1])*.001f,float(rgb[2])*.001f,1};
}

// ------------------------------------------------------------------ species bodies

// The plan's coat colour; replies without one get the colour the planet's own plan would have.
inline std::array<I,3> coatOf(const Spec& s,Niche n) {
    const auto& c=s.plan(n).color;
    if (c[0]+c[1]+c[2]>0) return c;
    return bodyplan::design(n,s.environment).color;
}

struct Limb { int node=0; float3 pivot; int kind=0; float side=1; float phase=0; };   // kind 0 leg, 1 wing, 2 tail
struct Body {
    std::unique_ptr<render::Model> full, low, dot;
    std::vector<Limb> limbs;
    float4 tint{1,1,1,1};
    bool tinted=false;   // grazers: per-instance coat colour from the genes of the line
};

// Shape of one niche, in metres, from the scene's anatomy (grazer, predator) or the plan.
struct Shape { float L=1, D=.5f, W=.4f, leg=.8f, head=.3f, neck=.4f, tail=.2f, wing=0; int legs=4; bool fish=false, fly=false; };
inline Shape shape(const Spec& s,Niche n) {
    Shape h;
    const auto& p=s.plan(n);
    auto m=[](I mm) { return float(mm)*.001f; };
    if (n==Niche::grazer || n==Niche::predator) {
        const auto& a=n==Niche::grazer ? s.anatomy : s.predatorAnatomy;
        h.L=std::max(m(a.trunkMm),.2f); h.D=std::max(m(a.depthMm),.1f); h.W=std::max(m(a.widthMm),.08f);
        h.leg=std::max(m(a.legMm),.1f); h.head=std::max(m(a.headMm),.06f); h.neck=std::max(m(a.neckMm),.05f); h.tail=m(a.tailMm);
        h.legs=4;
        return h;
    }
    h.L=std::max(m(p.lengthMm),.005f); h.W=std::max(m(p.widthMm),h.L*.15f); h.D=std::max(m(p.depthMm),h.L*.15f);
    h.leg=std::max(m(p.legMm),h.L*.1f); h.head=std::max(m(p.headMm),h.L*.15f); h.neck=m(p.neckMm); h.tail=m(p.tailMm);
    h.legs=std::clamp(p.legPairs*2,0,8);
    h.wing=m(p.wingMm);
    h.fish=n==Niche::swimmer;
    h.fly=n==Niche::flyer;
    if (h.fish) { h.legs=0; h.leg=0; }
    if (h.fly) h.leg=std::max(h.leg,h.L*.15f);
    return h;
}

// Body (trunk, neck, head, tail) into one builder at the given detail.
inline void trunk(render::MeshBuilder& b,const Shape& h,uint32_t col,int seg) {
    const float cy=h.fish ? 0.f : h.leg+h.D*.42f;
    b.color(col).transform(mat4::translate({0,cy,0})*mat4::scale({h.L*.5f,h.D*.5f,h.W*.5f})).sphere({0,0,0},1,seg/2+2,seg);
    if (h.neck>.01f && !h.fish) {
        b.transform(mat4::translate({h.L*.38f,cy+h.D*.18f,0})*mat4::rotateZ(-.6f)).cylinder({0,0,0},h.W*.25f,h.neck,seg,true,h.W*.17f);
    }
    const float3 hc=h.fish ? float3{h.L*.45f,0,0} : float3{h.L*.38f+std::sin(.6f)*h.neck+h.head*.3f,cy+h.D*.18f+std::cos(.6f)*h.neck,0};
    b.transform(mat4::translate(hc)*mat4::scale({h.head*.55f,h.head*.3f,h.head*.27f})).sphere({0,0,0},1,seg/2+2,seg);
    b.transform({});
}

// One appendage at the origin: legs hang down -Y, wings reach +Z, a tail fin points -X.
inline void appendage(render::MeshBuilder& b,const Shape& h,int kind,uint32_t col,int seg) {
    b.color(col);
    if (kind==0) b.cylinder({0,-h.leg,0},std::max(h.W*.07f,h.leg*.04f),h.leg,std::max(seg/2,4),true,std::max(h.W*.1f,h.leg*.05f));
    else if (kind==1) b.box({0,0,h.wing*.5f},{h.L*.45f,std::max(h.L*.03f,.004f),h.wing});
    else b.box({-h.L*.12f,0,0},{h.L*.25f,h.D*.7f,std::max(h.W*.08f,.003f)});
}

inline std::unique_ptr<render::Model> upload(gfx::Device& dev,std::unique_ptr<render::Model> m) {
    if (m) render::uploadModel(dev,*m);
    return m;
}

inline Body buildBody(gfx::Device& dev,const Spec& s,Niche n) {
    Body out;
    const Shape h=shape(s,n);
    const auto& p=s.plan(n);
    const bool deer=n==Niche::grazer || n==Niche::predator;
    out.tinted=n==Niche::grazer;
    out.tint=n==Niche::predator ? float4{.16f,.14f,.13f,1} : n==Niche::grazer ? float4{1,1,1,1} : planColor(coatOf(s,n));
    // Grazers are tinted per individual, so their vertex colour is white; others carry their plan colour.
    const uint32_t col=render::rgba(235,235,235);
    render::Material mat;
    mat.roughness=.85f;
    // Pivots of the appendages.
    std::vector<std::pair<int,float3>> pivots;   // kind, pivot
    const float cy=h.fish ? 0.f : h.leg+h.D*.42f;
    if (h.legs>0) {
        const int pairs=h.legs/2;
        for (int i=0;i<pairs;++i) {
            const float x=pairs==1 ? 0.f : h.L*(.34f-.68f*float(i)/float(pairs-1));
            for (float side:{-1.f,1.f}) pivots.push_back({0,{x,h.leg,side*h.W*.3f}});
        }
    }
    if (h.wing>0) for (float side:{-1.f,1.f}) pivots.push_back({1,{h.L*.05f,cy+h.D*.2f,side*h.W*.4f}});
    if (h.fish) pivots.push_back({2,{-h.L*.45f,0,0}});
    // Full model: body + one part per appendage.
    render::MeshBuilder bodyB;
    trunk(bodyB,h,col,12);
    std::vector<render::MeshBuilder> parts(pivots.size());
    std::vector<render::ModelPart> list;
    list.push_back({"body",&bodyB,mat,{}});
    for (std::size_t i=0;i<pivots.size();++i) {
        appendage(parts[i],h,pivots[i].first,col,10);
        if (pivots[i].first==1 && pivots[i].second.z<0) {   // mirror the left wing
            render::MeshBuilder w; w.color(col).transform(mat4::scale({1,1,-1})); appendage(w,h,1,col,10); parts[i]=w;
        }
        list.push_back({"limb"+std::to_string(i),&parts[i],mat,mat4::translate(pivots[i].second)});
    }
    out.full=upload(dev,render::modelFromParts(std::string("crowd-")+bodyplan::name(n),list));
    for (std::size_t i=0;i<pivots.size();++i) {
        Limb l;
        l.node=out.full->findNode("limb"+std::to_string(i));
        l.pivot=pivots[i].second;
        l.kind=pivots[i].first;
        l.side=pivots[i].second.z<0 ? -1.f : 1.f;
        // Walk: diagonal pairs in phase (trot-like); legs further back lag half a cycle.
        l.phase=float(i/2)*.5f+(l.side>0 ? .5f : 0.f);
        out.limbs.push_back(l);
    }
    // Low: everything in one mesh at bind pose, coarse.
    render::MeshBuilder lowB;
    trunk(lowB,h,col,6);
    for (auto& [kind,pv]:pivots) {
        render::MeshBuilder a; appendage(a,h,kind,col,5);
        const mat4 xf=mat4::translate(pv)*(kind==1 && pv.z<0 ? mat4::scale({1,1,-1}) : mat4{});
        for (auto& v:a.vertices()) lowB.addVertex(xf.transformPoint(v.pos),v.nrm,v.rgba);
        const uint32_t base=uint32_t(lowB.vertexCount()-a.vertexCount());
        for (std::size_t k=0;k+2<a.indices().size();k+=3) lowB.addTriangle(base+a.indices()[k],base+a.indices()[k+1],base+a.indices()[k+2]);
    }
    out.low=upload(dev,render::modelFromParts(std::string("crowd-low-")+bodyplan::name(n),{{"body",&lowB,mat,{}}}));
    // Dot: a box the size of the body.
    render::MeshBuilder dotB;
    const float tall=h.fish ? h.D : h.leg+h.D;
    dotB.color(col).box({0,h.fish ? 0.f : tall*.5f,0},{h.L,tall,std::max(h.W,h.L*.3f)});
    out.dot=upload(dev,render::modelFromParts(std::string("crowd-dot-")+bodyplan::name(n),{{"body",&dotB,mat,{}}}));
    (void)deer;
    return out;
}

inline void releaseBody(gfx::Device& dev,Body& b) {
    for (auto* m:{&b.full,&b.low,&b.dot}) if (*m) { render::releaseModel(dev,**m); m->reset(); }
}

// ------------------------------------------------------------------ skinned LODs

// Index-only LOD levels for skinned meshes: the coarse index streams reuse the original vertices,
// so joints, weights, UVs and the baked animation texture stay valid. Call before uploadModel.
// Returns the number of levels added; MeshDef::lods gets them with projected-size limits.
inline int addSkinnedLods(render::Model& m,const std::array<float,3>& ratios={.3f,.08f,.025f}) {
    using namespace render;
    int levels=0;
    const std::size_t count=m.meshes.size();
    m.meshes.reserve(count*(ratios.size()+1));
    std::vector<float> attrs;
    attrs.reserve(m.vertices.size()*3);
    for (const auto& v:m.vertices) attrs.insert(attrs.end(),{v.nrm.x,v.nrm.y,v.nrm.z});
    const float weights[3]={.5f,.5f,.5f};
    // The baked GLBs split vertices along UV seams and hard edges, so with the border locked almost
    // nothing could collapse (no LOD level at all). Simplify a copy of the indices welded by position:
    // seams become interior edges, while open borders and the borders between primitives (materials)
    // stay locked. A coarse triangle takes the welded vertex's UV and normal; at LOD distances that is
    // not visible, and its joints are the same (same position, same skin).
    std::vector<uint32_t> welded(m.indices.size());
    if (!m.indices.empty())
        meshopt_generateShadowIndexBuffer(welded.data(),m.indices.data(),m.indices.size(),&m.vertices[0].pos.x,m.vertices.size(),
                                          sizeof(float)*3,sizeof(ModelVertex));
    for (std::size_t mi=0;mi<count;++mi) {
        if (!m.meshes[mi].lods.empty() || m.meshes[mi].primitives.empty()) continue;
        std::size_t previous=0;
        for (const auto& p:m.meshes[mi].primitives) previous+=p.indexCount;
        const std::size_t source=previous;
        if (source<384) continue;
        float pixels=120;
        for (float ratio:ratios) {
            const MeshDef& src=m.meshes[mi];
            MeshDef coarse;
            coarse.name=src.name+"-skin-lod"+std::to_string(levels+1);
            coarse.deformable=src.deformable;
            coarse.boundsMin=src.boundsMin; coarse.boundsMax=src.boundsMax;
            std::vector<uint32_t> appended;
            std::size_t total=0;
            for (const auto& p:src.primitives) {
                Primitive d;
                d.firstIndex=p.firstIndex; d.indexCount=p.indexCount; d.material=p.material;
                d.jointPalette=p.jointPalette; d.variantMaterial=p.variantMaterial;
                d.boundsMin=p.boundsMin; d.boundsMax=p.boundsMax;
                d.firstVertex=p.firstVertex; d.vertexCount=p.vertexCount;
                // Faces have blendshapes (MorphFace.h); a coarse level drops them (d.morphTargets stays 0):
                // at LOD distances an expression is a few pixels. Skipping morph primitives left the
                // bodies without any LOD since faces came in.
                if (p.indexCount>=384) {
                    std::vector<uint32_t> out(p.indexCount);
                    const std::size_t target=std::max<std::size_t>(3,std::size_t(float(p.indexCount)*ratio)/3*3);
                    float error=0;
                    std::size_t n=meshopt_simplifyWithAttributes(out.data(),welded.data()+p.firstIndex,p.indexCount,
                        &m.vertices[0].pos.x,m.vertices.size(),sizeof(ModelVertex),attrs.data(),3*sizeof(float),weights,3,nullptr,
                        target,ratio<.05f ? .3f : ratio<.2f ? .1f : .03f,ratio<.2f ? 0u : unsigned(meshopt_SimplifyLockBorder),&error);
                    // Small closed pieces (fur cards, feathers, teeth) cannot collapse and keep the far
                    // levels at ~40 %; there vertex clustering (sloppy) reaches the target.
                    std::size_t n2=n;
                    if (ratio<.2f && n>target*2) {
                        float e2=0;
                        n2=meshopt_simplifySloppy(out.data(),welded.data()+p.firstIndex,p.indexCount,&m.vertices[0].pos.x,m.vertices.size(),
                            sizeof(ModelVertex),nullptr,target,ratio<.05f ? .3f : .1f,&e2);
                        if (n2<3) { n2=meshopt_simplifyWithAttributes(out.data(),welded.data()+p.firstIndex,p.indexCount,
                            &m.vertices[0].pos.x,m.vertices.size(),sizeof(ModelVertex),attrs.data(),3*sizeof(float),weights,3,nullptr,
                            target,ratio<.05f ? .3f : .1f,0,&error); }
                    }
                    n=n2;
                    if (n>=3 && n%3==0 && n<std::size_t(double(p.indexCount)*.8)) {
                        d.firstIndex=uint32_t(m.indices.size()+appended.size());
                        d.indexCount=uint32_t(n);
                        appended.insert(appended.end(),out.begin(),out.begin()+std::ptrdiff_t(n));
                    }
                }
                total+=d.indexCount;
                coarse.primitives.push_back(std::move(d));
            }
            if (total>=std::size_t(double(previous)*.8)) continue;
            m.meshes[mi].lods.push_back({int(m.meshes.size()),pixels});
            m.indices.insert(m.indices.end(),appended.begin(),appended.end());
            m.meshes.push_back(std::move(coarse));
            previous=total;
            pixels*=.35f;
            ++levels;
        }
        (void)source;
    }
    if (levels) m.finalize();
    return levels;
}

// A copy of `m` drawn at skinned LOD `level` (1-based): every mesh takes the primitives of its level
// (or its coarsest one) and drops its chain. The renderer keeps baked (GPU-animated) skinned draws at
// LOD0, so crowds draw these copies, each with its own baked animation, instead of setting lodLevel.
// Index-only LODs share the full model's vertices; a copy that keeps them all costs nearly the full
// model's memory however few triangles it draws. compactVertices() keeps only the vertices the drawn
// primitives use (each primitive stays one contiguous span, as the renderer needs) and drops the
// primitives of meshes no node draws. Models with morph targets are left as they are (their deltas
// are laid out per source vertex). Returns false when it left the model unchanged.
inline bool compactVertices(render::Model& m) {
    std::vector<char> drawn(m.meshes.size(),0);
    for (const auto& n:m.nodes) if (n.mesh>=0 && std::size_t(n.mesh)<m.meshes.size()) drawn[std::size_t(n.mesh)]=1;
    for (std::size_t mi=0;mi<m.meshes.size();++mi) if (drawn[mi])
        for (const auto& p:m.meshes[mi].primitives) if (p.morphTargets>0 || p.morphAliasMesh>=0) return false;
    std::vector<render::ModelVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<uint32_t> remap(m.vertices.size(),UINT32_MAX);
    for (std::size_t mi=0;mi<m.meshes.size();++mi) {
        auto& mesh=m.meshes[mi];
        mesh.shadowBatch={};
        if (!drawn[mi]) { mesh.primitives.clear(); continue; }
        for (auto& p:mesh.primitives) {
            const uint32_t base=uint32_t(vertices.size()), first=uint32_t(indices.size());
            for (uint32_t k=0;k<p.indexCount;++k) {
                const uint32_t v=m.indices[std::size_t(p.firstIndex+k)];
                if (remap[v]==UINT32_MAX || remap[v]<base) { remap[v]=uint32_t(vertices.size()); vertices.push_back(m.vertices[v]); }
                indices.push_back(remap[v]);
            }
            p.firstIndex=first;
            p.firstVertex=base;
            p.vertexCount=uint32_t(vertices.size())-base;
            p.shadowBatched=false;
        }
    }
    m.vertices=std::move(vertices);
    m.indices=std::move(indices);
    return true;
}

inline render::Model skinnedLodModel(const render::Model& m,int level) {
    render::Model out=m;
    for (auto& mesh:out.meshes) {
        if (!mesh.lods.empty()) {
            const auto& lod=mesh.lods[std::size_t(std::min<int>(level,int(mesh.lods.size()))-1)];
            mesh.primitives=m.meshes[std::size_t(lod.mesh)].primitives;
        }
        mesh.lods.clear();
    }
    compactVertices(out);
    out.finalize();
    return out;
}

// ------------------------------------------------------------------ loading bodies off the frame

// Reads breeds on a loading thread: GLB parse, skinned LODs, the LOD copies and the animation bake
// are CPU work (tens to hundreds of milliseconds per breed on a phone), so the frame only uploads
// what is ready (Painter::adopt). One thread: loads are rare, and the frame owns the other cores.
// async=false reads in the calling thread (A/B: GENESIS_WILD_ASYNC_LOAD=0).
class BodyLoader {
public:
    struct Job { std::size_t id=0; std::filesystem::path glb; };
    struct Done {
        std::size_t id=0;
        footing::Rig rig;
        std::unique_ptr<BakedBody> body;     // CPU model, animation bake prepared
        std::vector<render::Model> lods;     // skinnedLodModel copies, textures left to the full model
        double ms=0;                         // reading time on the loading thread
    };
    bool async=true;

    BodyLoader()=default;
    BodyLoader(const BodyLoader&)=delete;
    BodyLoader& operator=(const BodyLoader&)=delete;
    ~BodyLoader() { stop(); }

    static Done read(const Job& j) {
        const auto t0=std::chrono::steady_clock::now();
        Done d;
        d.id=j.id;
        int levels=0;
        d.body=readBody(j.glb,[&](render::Model& m) {
            craft::Covers::dress(m);
            levels=addSkinnedLods(m);
            render::prepareAnimationBake(m,30.f);
            for (int l=1;l<=levels;++l) {
                auto c=skinnedLodModel(m,l);
                c.baked=render::Model::Baked{};   // the copies sample the full model's baked texture
                for (auto& img:c.images) { std::vector<uint8_t>{}.swap(img.rgba); img.compressed.reset(); img.sharedRgba.reset(); }
                render::prepareModelUpload(c);
                d.lods.push_back(std::move(c));
            }
        });
        if (d.body) d.rig=footing::inspect(*d.body);
        d.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        return d;
    }
    void push(Job j) {
        if (!async) { std::lock_guard l(m_); done_.push_back(read(j)); return; }
        {
            std::lock_guard l(m_);
            jobs_.push_back(std::move(j));
            if (!thread_.joinable()) { stop_=false; thread_=std::thread([this] { run(); }); }
        }
        cv_.notify_one();
    }
    bool poll(Done& out) {
        std::lock_guard l(m_);
        if (done_.empty()) return false;
        out=std::move(done_.front());
        done_.pop_front();
        return true;
    }
    int queued() const { std::lock_guard l(m_); return int(jobs_.size())+busy_; }
    // Joins the thread and drops pending work (CPU only: nothing on the GPU yet).
    void stop() {
        { std::lock_guard l(m_); stop_=true; jobs_.clear(); }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
        std::lock_guard l(m_);
        done_.clear();
    }

private:
    void run() {
        for (;;) {
            Job j;
            {
                std::unique_lock l(m_);
                cv_.wait(l,[&] { return stop_ || !jobs_.empty(); });
                if (stop_) return;
                j=std::move(jobs_.front());
                jobs_.pop_front();
                busy_=1;
            }
            Done d=read(j);
            std::lock_guard l(m_);
            busy_=0;
            if (!stop_) done_.push_back(std::move(d));
        }
    }
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::deque<Job> jobs_;
    std::deque<Done> done_;
    std::thread thread_;
    bool stop_=false;
    int busy_=0;
};

// What loading real bodies cost: reading on the loading thread, uploading in the frame.
struct LoadStats {
    int uploads=0, queued=0;
    double readMsMax=0, readMsTotal=0, uploadMsMax=0, uploadMsTotal=0;
    std::int64_t gpuBytes=0;             // measured GPU memory of the resident bodies (textures, buffers, baked animation)
};

// ------------------------------------------------------------------ drawing animals

struct DrawStats { I submitted=0, skinned=0; std::array<I,4> lod{}; double us=0; };

class Painter {
public:
    std::optional<std::uint64_t> watch;   // capture script only
    footing::Height footGround;
    float footLodPx=0;
    // What the water above a swimmer leaves of its colour at (x, z, y); empty where there is no sea.
    std::function<float3(float,float,float)> water;
    float waterY=0;
    bool logForms=false;
    bool logFeet=false, turnStride=true, outerStride=true, bankTurns=true;
    bool walkRecovery=true,terrainSupport=true;
    float gravityG=1;
    int maxSkinned=1<<30;   // CPU-skinned full bodies per frame (quality profile); the rest draw baked
    // Breeds of this world (Lineage.h): grazer lines first, one per other plan. A species' instance
    // line indexes its grazer breeds; the other niches have one breed each.
    void setBreeds(std::vector<Breed> b,const Spec& spec,const biome::Atlas* atlas,
                   const backdrop::Backdrop* sea=nullptr,const std::vector<int>& seas={}) {
        baseCount_=b.size();
        forms_={};
        if (atlas) forms_.append(b,spec,*atlas);
        if (atlas && sea) forms_.appendSea(b,spec,*atlas,*sea,seas);
        breeds_=std::move(b); skinned_.clear(); skinned_.resize(breeds_.size());
        residency_=residency::Residency(residency_.config());
        residency_.resize(breeds_.size());
    }
    // Mesh residency (src/Residency.h): real bodies load when wanted on screen, within a memory budget.
    void configureResidency(residency::Config c) { residency_.configure(c); }
    const residency::Stats& residencyStats() const { return residency_.stats(); }
    const std::vector<Breed>& breeds() const { return breeds_; }
    int regional(Niche n,int biome) const { return forms_.slot(n,biome); }
    int seaBiome(int biome,int layer) const { return forms_.seaBiome(biome,layer); }

    // Residency step, once per frame before draw(): release bodies nobody needs, send wanted breeds whose
    // bake is ready to the loading thread, and upload at most one breed it has finished.
    void adopt(gfx::Device& dev,Bakery& bakery) {
        auto source=[&](std::size_t i) {
            const auto& b=breeds_[i];
            return b.worldGlb.empty() ? bakery.glb(b.key) : std::filesystem::path(b.worldGlb);
        };
        for (std::size_t i=0;i<breeds_.size();++i) {
            auto& k=skinned_[i];
            if (k.ready || k.failed) continue;
            if (i>=baseCount_) {
                if (!k.wanted) continue;  // never bake a palette entry nobody has seen
                if (!k.requested) { bakery.want(breeds_[i]); k.requested=true; }
            }
            const auto st=breeds_[i].worldGlb.empty() ? bakery.state(breeds_[i].key) : Bakery::State::ready;
            if (st==Bakery::State::failed) k.failed=true;
            if (st==Bakery::State::ready) {
                k.ready=true;
                // Expected memory until the first load measures it: the GLB with its textures, the
                // compacted 30 % and 8 % copies and the baked animation.
                std::error_code ec;
                const auto bytes=std::filesystem::file_size(source(i),ec);
                residency_.setBytes(i,ec ? (8ll<<20) : std::int64_t(bytes)*2);
            }
        }
        const auto plan=residency_.frame();
        for (std::size_t id:plan.evict) unloadBreed(dev,id);
        for (std::size_t id:plan.load) loader_.push({id,source(id)});
        BodyLoader::Done d;
        while (loader_.poll(d)) {
            const std::size_t i=d.id;
            // Evicted while it was read, or read twice: the CPU copy just goes.
            if (i>=skinned_.size() || residency_.state(i)!=residency::State::loading || skinned_[i].body) continue;
            load_.readMsMax=std::max(load_.readMsMax,d.ms); load_.readMsTotal+=d.ms;
            const auto t0=std::chrono::steady_clock::now();
            const std::int64_t bytes=uploadBreed(dev,d);
            const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
            load_.uploadMsMax=std::max(load_.uploadMsMax,ms); load_.uploadMsTotal+=ms; ++load_.uploads;
            residency_.loaded(i,bytes>=0,std::max<std::int64_t>(bytes,0));
            break;   // one upload per frame
        }
        load_.queued=loader_.queued();
        load_.gpuBytes=0;
        for (std::size_t i=0;i<skinned_.size();++i) if (skinned_[i].body) load_.gpuBytes+=skinned_[i].bytes;
    }
    const LoadStats& loadStats() const { return load_; }
    void setAsyncLoading(bool on) { loader_.async=on; }

    void unloadBreed(gfx::Device& dev,std::size_t i) {
        auto& k=skinned_[i];
        releaseCopies(dev,k);
        if (k.body) scene::releaseBody(dev,k.body);
        k.baked=false;
        k.bytes=0;
    }
    // Uploads a breed the loading thread read: the full model with its textures and baked animation,
    // then the LOD copies, which borrow both. Returns the measured GPU bytes, or -1 when it failed.
    std::int64_t uploadBreed(gfx::Device& dev,BodyLoader::Done& d) {
        const std::size_t i=d.id;
        if (d.body && d.body->model) covers_.lend(dev,*d.body->model);
        if (!d.body || !uploadBody(dev,*d.body)) {
            if (d.body && d.body->model) render::releaseModel(dev,*d.body->model);
            return -1;
        }
        auto& k=skinned_[i];
        auto& full=*d.body->model;
        k.baked=render::bakeAnimations(dev,full,30.f);
        for (auto& c:d.lods) {
            for (std::size_t j=0;j<c.images.size() && j<full.images.size();++j) {
                c.images[j].tex=full.images[j].tex;
                c.images[j].borrowedTexture=true;
            }
            if (!render::uploadModel(dev,c) || !k.baked) { render::releaseModel(dev,c); break; }
            c.baked=full.baked;   // the same texture: released with the full model only
            k.lods.push_back(std::make_unique<render::Model>(std::move(c)));
        }
        render::GpuOwnedMemoryCounter counter(dev);
        render::appendModelOwnedGpuMemory(full,counter);
        for (const auto& m:k.lods) render::appendModelOwnedGpuMemory(*m,counter);
        k.bytes=std::int64_t(counter.stats().knownBytes());
        if (!k.loggedOnce) {
            I tris[4]={0,0,0,0};
            for (std::size_t l=0;l<=k.lods.size() && l<4;++l) {
                const auto& mm=l==0 ? full : *k.lods[l-1];
                for (const auto& node:mm.nodes) if (node.mesh>=0) for (const auto& pr:mm.meshes[std::size_t(node.mesh)].primitives) tris[l]+=pr.indexCount/3;
            }
            std::printf("crowd body %s line %d: %lld / %lld / %lld / %lld triangles (LOD0 / 1 / 2 / 3), baked animation %s, "
                "%.1f MB on the GPU, read %.0f ms in the background\n",
                bodyplan::name(breeds_[i].niche),breeds_[i].line,(long long)tris[0],(long long)tris[1],(long long)tris[2],(long long)tris[3],
                k.baked ? "yes" : "no",double(k.bytes)/1048576.0,d.ms);
            std::fflush(stdout);
            k.loggedOnce=true;
        }
        k.rig=d.rig;
        k.body=std::move(d.body);
        k.body->anim.setActions(gravityG,k.body->hip,k.body->speed);
        footing::fitClimb(*k.body,k.rig);
        return k.bytes;
    }
    int skinnedReady() const { int n=0; for (const auto& s:skinned_) n+=s.body!=nullptr; return n; }

    void build(gfx::Device& dev,const Spec& s,const std::vector<living::Species>& species,const std::vector<eco::Genome>& lines) {
        release(dev);
        gravityG=.001f*float(s.gravityMilliG);
        for (std::size_t i=0;i<species.size();++i) bodies_.push_back(buildBody(dev,s,species[i].niche));
        // Grazer coat: the plan's colour for this planet, shifted toward each line's gene colour.
        const auto lin=linearOf(coatOf(s,Niche::grazer));
        const float4 base{std::min(lin.x*1.5f,1.f),std::min(lin.y*1.5f,1.f),std::min(lin.z*1.5f,1.f),1};
        for (const auto& g:lines) {
            const auto c=coatRgb(g);
            const float k=.75f+.5f*float(g[eco::pattern])/255.f;   // lighter and darker lines
            coats_.push_back({(base.x*.85f+c[0]*.15f)*k,(base.y*.85f+c[1]*.15f)*k,(base.z*.85f+c[2]*.15f)*k,1});
        }
    }
    void release(gfx::Device& dev) {
        for (auto& b:bodies_) releaseBody(dev,b);
        bodies_.clear(); coats_.clear();
        loader_.stop();
        for (auto& s:skinned_) {
            releaseCopies(dev,s);
            scene::releaseBody(dev,s.body);
        }
        covers_.release(dev);
        skinned_.clear(); breeds_.clear(); strides_.clear(); tilts_.clear(); anim_.clearTracks();
    }

    // `dt`: seconds since the last draw, for the clip each real body plays (src/Animate.h).
    DrawStats draw(render::Renderer3D& r,const std::vector<living::Instance>& all,const std::vector<living::Species>& species,
                   float dt=1.f/60) {
        const auto t0=std::chrono::steady_clock::now();
        DrawStats st;
        dt=std::clamp(dt,0.f,.25f);
        anim_.tick(dt);
        ++drawFrame_;
        poses_.resize(std::max(poses_.size(),all.size()));
        samples_.resize(std::max(samples_.size(),all.size()));
        std::size_t used=0, sampled=0;
        int full=0;
        for (const auto& in:all) {
            if (in.species>=bodies_.size()) continue;
            const auto& b=bodies_[in.species];
            const auto& sp=species[in.species];
            int bi=regional(sp.niche,in.biome);
            if (bi>=0 && in.px>=residency_.config().minPx) skinned_[bi].wanted=true;
            if (bi>=0 && in.lod<=3 && skinned_[bi].ready)
                residency_.want(std::size_t(bi),in.px);
            // A deep swimmer waits for its body: the stand-in is the land's ordinary fish, many times its size.
            const bool deep=forms_.deep(in.biome);
            if (deep && (bi<0 || !skinned_[bi].body)) continue;
            if (bi<0 || !skinned_[bi].body) {
                // Keep an already resident base while a local bake is pending.
                // Don't compete for a new upload until the local bake has failed.
                const bool fallback=bi<0 || skinned_[bi].failed || residency_.state(bi)==residency::State::failed;
                bi=breedFor(sp.niche,in.line);
                if (bi>=0 && in.lod<=3 && skinned_[bi].ready && (fallback || skinned_[bi].body))
                    residency_.want(std::size_t(bi),in.px);
            }
            if (in.lod<=3 && bi>=0 && skinned_[bi].body) {
                const auto* k=&skinned_[bi];
                if (anim_.selectRig(in.id,bi)) strides_.erase(in.id);
                if (logForms) std::printf("wild-form %llu %d %s %lld %d\n",(unsigned long long)in.id,
                    in.biome,breeds_[bi].key.c_str(),(long long)breeds_[bi].regionalLengthMm,k->body->faces);
                // CPU-skinned full bodies are the costly ones: past the quality cap, baked crowd animation.
                const bool allowFull=full<maxSkinned || !k->baked;
                if (in.lod==0 && allowFull) ++full;
                drawSkinned(r,*k,in,sp,poses_[used],samples_[sampled],dt,allowFull);
                ++used; ++sampled;
                ++st.submitted; ++st.lod[in.lod]; ++st.skinned;
                continue;
            }
            render::ModelDraw d;
            d.world=mat4::translate({in.x,in.y+in.hop,in.z})*mat4::rotateY(-in.yaw)*mat4::rotateZ(std::atan(in.grade))*
                    mat4::scale({in.scale,in.scale,in.scale});
            d.tint=b.tinted && !coats_.empty() ? coats_[in.line%coats_.size()] : b.tint;
            d.flags=in.lod>=2 ? render::kDrawNoCastShadow : 0;
            if (in.lod<=1) {
                d.model=b.full.get();
                auto& pose=poses_[used++];
                poseLimbs(*b.full,b,in,sp,pose);
                d.nodeWorld=&pose;
            } else d.model=in.lod==2 ? b.low.get() : b.dot.get();
            r.drawModel(d);
            ++st.submitted;
            ++st.lod[in.lod];
        }
        std::erase_if(strides_,[this](const auto& entry) { return entry.second.frame!=drawFrame_; });
        std::erase_if(tilts_,[this](const auto& entry) { return entry.second.frame!=drawFrame_; });
        st.us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();
        return st;
    }
    std::size_t tracked() const { return anim_.tracked(); }
    Animator& animator() { return anim_; }
    // A real body is baked for this animal and loads when it is on screen (else primitives).
    bool bodyReady(const living::World& w,const living::Instance& in) const {
        const auto n=w.species()[in.species].niche;
        int bi=regional(n,in.biome);
        if (bi<0 || !skinned_[std::size_t(bi)].ready) bi=breedFor(n,in.line);
        return bi>=0 && skinned_[std::size_t(bi)].ready;
    }

private:
    Animator anim_;
    std::uint64_t drawFrame_=0;
    std::unordered_map<std::uint64_t,footing::Stride> strides_;
    // Nose-up angle of a walker's body, eased between the pose planted on a slope and those that
    // are not (a leap, digging, climbing far away).
    struct Tilt { float angle=0; std::uint64_t frame=0; };
    std::unordered_map<std::uint64_t,Tilt> tilts_;

    // The clip a real body plays now, from the animal's speed, turn, climb, medium and act.
    animate::Sample choose(const BakedBody& b,const living::Instance& in,const living::Species& sp) {
        const auto medium=sp.niche==Niche::swimmer ? animate::Medium::water
                        : sp.niche==Niche::flyer && in.speed>.05f ? animate::Medium::air : animate::Medium::ground;
        return anim_.choose(b,in.id,in.speed,in.yaw,in.y,medium,animate::moodOf(int(in.act)),
                            float(sp.behave.cruiseMmS)*.001f*in.scale,in.scale,
                            animate::Action(in.motion),in.motionT);
    }
    struct Skinned {
        footing::Rig rig;
        std::unique_ptr<BakedBody> body;
        std::vector<std::unique_ptr<render::Model>> lods;   // skinnedLodModel copies; textures and baked animation are the full model's
        bool wanted=false,requested=false,failed=false;
        bool baked=false, ready=false, loggedOnce=false;   // ready: the bake is in the cache
        std::int64_t bytes=0;                               // measured GPU memory, full model and copies
    };
    // The copies borrow the full model's textures and baked animation: release only what is theirs.
    static void releaseCopies(gfx::Device& dev,Skinned& k) {
        for (auto& m:k.lods) { m->baked.tex={}; render::releaseModel(dev,*m); }
        k.lods.clear();
    }

    int breedFor(Niche n,int line) const {
        int first=-1, count=0;
        for (std::size_t i=0;i<baseCount_;++i) if (breeds_[i].niche==n) { if (first<0) first=int(i); ++count; }
        if (first<0) return -1;
        return first+(n==Niche::grazer ? line%count : 0);
    }

    // Record the actual FK tips submitted to the renderer, including
    // non-quadrupeds and long chains without live terrain IK.
    static void traceLimbs(const BakedBody& b,const std::vector<mat4>& pose,const mat4& root,float scale) {
        const auto& nodes=b.model->nodes;
        const auto model=footing::placement(b,root,scale);
        for (std::size_t i=0;i<b.legNodes.size();++i) {
            int n=b.legNodes[i];
            for (std::size_t j=0;j<nodes.size() && std::size_t(n)<nodes.size() && nodes[n].children.size()==1;++j)
                n=nodes[n].children.front();
            if (std::size_t(n)>=pose.size()) continue;
            const auto p=footing::point(pose,n), w=model.transformPoint(p);
            std::printf("wild-limb %zu %.6f %.6f %.6f %.6f %.6f %.6f\n",i,p.x,p.y,p.z,w.x,w.y,w.z);
        }
    }

    void drawSkinned(render::Renderer3D& r,const Skinned& k,const living::Instance& in,const living::Species& sp,
                     std::vector<mat4>& scratch,render::BakedSample& sample,float dt,bool allowFull) {
        const auto& b=*k.body;
        const bool centred=sp.niche==Niche::flyer || sp.niche==Niche::swimmer;
        const animate::Sample a=choose(b,in,sp);
        const bool climbing=in.motion==traverse::Motion::climb;
        // The Jump clip carries the arc; a body without it is lifted along the arc instead.
        const float hop=a.clipA>=0 && a.clipA==b.anim.jump ? 0.f : in.hop;
        const mat4 upright=mat4::translate({in.x,in.y+hop,in.z})*mat4::rotateY(-in.yaw);
        mat4 root=upright;
        Tilt* tilt=nullptr;
        if (!centred) {
            const auto [it,fresh]=tilts_.try_emplace(in.id);
            tilt=&it->second;
            tilt->frame=drawFrame_;
            const float goal=std::atan(in.grade);
            tilt->angle=fresh ? goal : tilt->angle+(goal-tilt->angle)*(1.f-std::exp(-dt/.1f));
            root=upright*mat4::rotateZ(tilt->angle);
        }
        // A little brightness variation per animal so a herd of one line does not read as clones.
        const float v=.9f+.2f*living::detail::unit(living::detail::mix(in.id));
        const float3 lit=water && in.y<waterY ? water(in.x,in.z,in.y) : float3{1,1,1};
        const float4 coat{v*lit.x,v*lit.y,v*lit.z,1};
        const bool cpu=(in.lod==0 && allowFull) || !k.baked;
        const std::size_t level=cpu ? 0 : std::min(k.lods.size(),std::max<std::size_t>(in.lod,1));
        if (watch==in.id) {
            const auto* clip=a.clipA<0 ? "none" : b.model->clips[std::size_t(a.clipA)].name.c_str();
            std::printf("wild-track %llu %s %zu %s %s %.5f %.3f %.3f %.3f %.1f\n",
                        (unsigned long long)in.id,b.heading==0 ? "world" : "native",level,cpu ? "cpu" : "gpu",
                        clip,a.timeA,in.x,in.z,in.speed,in.px);
        }
        if (cpu) {
            Look look; look.scale=in.scale;
            const bool walking=sp.niche==Niche::grazer || sp.niche==Niche::predator;
            if (walking && in.lod==0 && allowFull && k.rig.ready && footGround && in.px>footLodPx &&
                footing::supported(b,a.clipA) && (a.clipB<0 || footing::supported(b,a.clipB))) {
                auto& stride=strides_[in.id];
                // A planted foot may span the last key of one gait and the first of its link.
                stride.frame=drawFrame_;
                const float weight=footing::smooth((in.px-footLodPx)/std::max(1.f,.25f*footLodPx));
                render::Pose pose;
                poseBody(b,a,pose);
                const bool trace=logFeet && watch==in.id;
                std::array<float3,footing::kMaxLegs> before,soleBefore;
                if (trace) {
                    render::worldMatrices(*b.model,pose,scratch);
                    const auto model=footing::placement(b,root,in.scale);
                    for (int i=0;i<k.rig.legs.count;++i) {
                        const auto& leg=k.rig.legs[i];
                        before[i]=model.transformPoint(footing::point(scratch,leg.tip));
                        if (leg.hasSole) soleBefore[i]=footing::contactPoint(leg,model*scratch[leg.tip],footGround);
                    }
                }
                footing::Motion motion{in.speed,dt,gravityG,outerStride,bankTurns};
                motion.support(b,k.rig,a,walkRecovery && turnStride,terrainSupport);
                motion.climbing=climbing;
                // Planting tilts the body to the ground by its weight; carry on from that angle later.
                const float c=std::cos(in.yaw), n=std::sin(in.yaw), span=std::max(.2f,k.rig.legs[0].height*in.scale);
                const float slope=std::atan((footGround(in.x+c*span,in.z+n*span)-footGround(in.x-c*span,in.z-n*span))/(2*span));
                tilt->angle=climbing ? slope : weight*std::clamp(slope,-.55f,.55f);
                const mat4 stand=climbing && weight<1 ? upright*mat4::rotateZ((1-weight)*slope) : upright;
                const auto adjusted=footing::plant(b,k.rig,stride,footGround,stand,in.scale,weight,pose,scratch,
                                                   turnStride,motion);
                drawPosed(r,b,adjusted,pose,look,Anchor::ground,scratch,coat);
                if (trace) {
                    std::printf("wild-bank %.6f %.6f %.6f\n",stride.turn.applied,stride.turn.curvature,in.speed);
                    const auto model=footing::placement(b,adjusted,in.scale);
                    for (int i=0;i<k.rig.legs.count;++i) {
                        const auto& leg=k.rig.legs[i];
                        const auto p=before[i], q=model.transformPoint(footing::point(scratch,leg.tip));
                        const float sole=(leg.restY-b.ground)*in.scale;
                        std::printf("wild-foot %d %d %.5f %.6f %.6f %.6f %.6f %.6f %.6f\n",
                            i,int(stride.feet[i].planted),weight,p.x,p.z,p.y-footGround(p.x,p.z)-sole,
                            q.x,q.z,q.y-footGround(q.x,q.z)-sole);
                        if (leg.hasSole) {
                            const auto s=soleBefore[i], t=footing::contactPoint(leg,model*scratch[leg.tip],footGround);
                            std::printf("wild-sole %d %d %.5f %.6f %.6f %.6f %.6f %.6f %.6f\n",
                                i,int(stride.feet[i].planted),weight,s.x,s.z,s.y,t.x,t.z,t.y);
                        }
                    }
                }
                if (trace) traceLimbs(b,scratch,adjusted,in.scale);
            } else {
                drawBody(r,b,root,a,look,centred ? Anchor::centre : Anchor::ground,scratch,coat);
                if (walking && logFeet && watch==in.id) traceLimbs(b,scratch,root,in.scale);
            }
            return;
        }
        const auto& m=level==0 ? *b.model : *k.lods[level-1];
        // The engine blends row A into row B by `mix` (the shader's mix(A, B, mix)); a lone clip
        // goes in both slots so no bind-pose row leaks in.
        sample=render::BakedSample{};
        sample.clipB=a.clipA; sample.timeB=a.timeA; sample.loopB=a.loopA;
        if (a.clipB>=0 && a.mix<1) { sample.clipA=a.clipB; sample.timeA=a.timeB; sample.loopA=a.loopB; sample.mix=a.mix; }
        else { sample.clipA=a.clipA; sample.timeA=a.timeA; sample.loopA=a.loopA; sample.mix=1; }
        render::ModelDraw d;
        d.model=&m;
        d.baked=&sample;
        d.flags=in.lod>=2 ? render::kDrawNoCastShadow : 0;
        const float y=centred ? -b.centreY : -b.ground;
        d.world=root*mat4::scale({in.scale,in.scale,in.scale})*mat4::rotateY(b.heading)*mat4::translate({-b.centreX,y,-b.centreZ});
        d.tint=coat;
        r.drawModel(d);
    }

    static void poseLimbs(const render::Model& m,const Body& b,const living::Instance& in,const living::Species& sp,std::vector<mat4>& out) {
        out.assign(m.nodes.size(),mat4{});
        // Node 0 is the root; every part hangs off it with its own pivot.
        const float moving=std::clamp(in.speed/std::max(float(sp.behave.cruiseMmS)*.001f,.05f),0.f,2.f);
        const float tau=6.2831853f;
        for (std::size_t i=1;i<m.nodes.size();++i) out[i]=mat4::translate(m.nodes[i].t);
        for (const auto& l:b.limbs) {
            if (l.node<0) continue;
            const float ph=(in.phase+l.phase)*tau;
            mat4 rot;
            if (l.kind==0) rot=mat4::rotateZ(.45f*std::min(moving,1.3f)*std::sin(ph));
            else if (l.kind==1) rot=mat4::rotateX(l.side*(.15f+.7f*std::sin(in.phase*tau*3.f)));
            else rot=mat4::rotateY(.5f*std::sin(in.phase*tau*2.f));
            out[std::size_t(l.node)]=mat4::translate(l.pivot)*rot;
        }
    }
    std::vector<Body> bodies_;
    std::vector<float4> coats_;
    std::vector<std::vector<mat4>> poses_;
    std::vector<render::BakedSample> samples_;
    RegionalForms forms_;
    std::size_t baseCount_=0;
    std::vector<Breed> breeds_;
    std::vector<Skinned> skinned_;
    residency::Residency residency_;
    craft::Covers covers_;   // hair, feathers, scales made in Blender, shared by every breed
    BodyLoader loader_;
    LoadStats load_;
};

// ------------------------------------------------------------------ terrain tiles and plants (Terra.h)

class Land {
public:
    static constexpr float kTile=128.f;
    float viewM=900.f;
    float farM=0;                              // relief beyond the drawn tiles, to the horizon (0: none): coarse, no plants
    int buildPerFrame=6;
    std::array<float,3> ringM{220,420,650};   // vertex spacing 1, 2, 4 m inside these distances, 8 m beyond
    float treeM=320.f;                         // forest detail scale (quality::Look::treeM), read when the world is built
    int grassRing=5, grassPermille=1000;       // meadow ring and density (quality::Look), applied every frame
    int grassBlades=3072, grassSegments=3;     // meadow blades per patch and bends (quality::Look), read when the world is built
    bool blendGround=true;                     // surfaces blended per pixel (GroundBlend.h), read when the world is built
    // Vegetation relative to the planet's balance at a point (living::World::vegetation): plants
    // thin out and shrink where grazers ate them down and grow back when the cell recovers.
    std::function<float(float,float)> vegetation;
    // The year of the biome the scene stands in (PlantLife.h calendar), read when the world is built.
    plantlife::Calendar calendar;

    void setup(const Spec& s,living::Ground g) {
        spec_=s; ground_=std::move(g);
        ice_=iceLevel(s);
        // The planet's bare land (src/Surface.h): soil where life made it, else rust, regolith,
        // basalt, ice. Only living soil takes the climate's tone (frost, dry heat).
        const auto& lk=s.look;
        const auto c=[](const std::array<I,3>& v) { return float3{float(v[0])*1e-3f,float(v[1])*1e-3f,float(v[2])*1e-3f}; };
        const bool living=lk.ground==surface::Ground::soil;
        const auto shade=[&](float3 v) { return living ? tone(s,v) : v; };
        const float3 soil=shade(c(lk.soil));
        soil_=soil;
        grass_=tone(s,{.28f,.47f,.2f}); dry_=tone(s,{.5f,.52f,.3f});
        cover_=1000;
        if (s.planned) {
            const auto* p=s.plant("ground");
            const float cover=p ? std::clamp(float(p->coverPermille)/1000.f,0.f,1.f) : 0.f;
            cover_=p ? float(p->coverPermille) : 0.f;
            grass_=p ? mixc(soil,shown(p->leafColor,.9f),cover) : soil;
            dry_=mixc(grass_,soil,.6f);
        }
        sand_=shade(c(lk.sand)); rock_=shade(c(lk.rock));
        if (!s.trees && !s.planned) { grass_=soil; dry_=mixc(soil,rock_,.3f); }
        // A frozen sea: its flat ice reads as the shore surface (sand material) in the ice's colour.
        if (lk.sea==surface::Sea::ice) sand_=c(lk.water);
    }
    // Plants of the planet's plans and the ground materials, through TerraWeave (Terra.h).
    void buildTrees(gfx::Device& dev) {
        terrain_=terrainSettings(spec_);
        seaCm_=seaLevelCm(spec_,terrain_);
        const auto t=terrain_;
        heightCm_=[t](int64_t x,int64_t z) { return tw::heightAtCm(t,x,z); };
        plants_=terra::buildPlants(spec_,terrain_,seaCm_,heightCm_,viewM,treeM,calendar,grassBlades,grassSegments);
        const auto* cover=spec_.plant("ground");
        green_=cover ? std::clamp(float(cover->coverPermille)*.001f,0.f,1.f) : 0.f;
        materials_.bare=cover_<=0 && !spec_.trees;
        materials_.blended=blendGround;
        materials_.load(dev);
        if (materials_.blended) { white_=-1; paintGround(0,false); }
        else if (materials_.textured) {
            // The planet's colours over the textures' own: base colour = wanted / texture mean.
            for (int k=0;k<4;++k)
                materials_.materials[std::size_t(k)].uvScale={3.f/materials_.repeatM[std::size_t(k)],3.f/materials_.repeatM[std::size_t(k)]};
            white_=-1;
            paintGround(0,false);
        }
        std::printf("terra ground %s, %d plant models in %zu layers, grass %s\n",materials_.textured ? "textured (terrain-pbr)" : "vertex colour",
            plants_.species,plants_.layers.size(),plants_.grass ? (plants_.meadow ? "plan meadow" : "terraweave classic") : "none");
    }

    // The plants' year and the weather over the land, every frame. year: planet years from midwinter
    // (living::World::yearPhase plus whole years); windMmS < 0: no weather, the planet's mean wind.
    void live(float dt,double year,I windMmS=-1,I windTenths=0) {
        terra::seasonPlants(plants_,year);
        terra::blowPlants(plants_,dt,windMmS,windTenths);
    }

    // The ground's colour now: the ground plants' month, and white over it: frost (Weather.h
    // `frostPermille`, water or CO2 ice) or the season's snow. Needs the terrain textures; the
    // vertex-colour fallback follows the plants' month only.
    I snowPermille() const { return std::max(plants_.groundPhase.snowPermille,I(std::lround(std::max(white_,0.f)*1000.f))); }
    I waterIceMm() const { return plants_.groundPhase.iceMm; }   // the season's ice on still water
    void frost(I permille,bool carbonDioxide) {
        // A thin frost on grain tops brightens the ground far more than its share of the area
        // (Viking Lander 2's frost was microns thick yet plainly white): square root of the cover.
        // Even an all-day frost is microns thin and lies in patches, so the soil shows between them.
        // Under a sward it stays between the blades. Snow lies thicker and covers in proportion.
        const float rime=std::sqrt(std::clamp(float(permille)*.001f,0.f,1.f))*(.48f-.23f*green_), snow=float(plants_.groundPhase.snowPermille)*.00092f;
        const float f=std::round(std::max(rime,snow)*20.f)/20.f;
        const bool month=plants_.hasGround && plants_.meadowStep!=groundStep_;
        if (!month && std::fabs(f-white_)<.01f && carbonDioxide==frostCo2_) return;
        if (month) {
            groundStep_=plants_.meadowStep;
            const auto& c=plants_.groundPhase.color;
            const float3 soil=soil_;
            if (spec_.planned) {
                grass_=mixc(soil,shown({float(c[0])*.001f,float(c[1])*.001f,float(c[2])*.001f},.9f),green_);
                dry_=mixc(grass_,soil,.6f);
            }
            if (!materials_.textured) for (auto& [k,t]:tiles_) t.step=0;   // a few tiles a frame (update)
        }
        paintGround(f,carbonDioxide && rime>=snow);
    }

    void release(gfx::Device& dev) {
        for (auto& [k,t]:tiles_) releaseTile(dev,t);
        tiles_.clear();
        for (auto& [k,t]:far_) releaseTile(dev,t);
        far_.clear();
        terra::releasePlants(plants_,dev);
        materials_.release(dev);
    }

    // Keep tiles around (x, z) at the spacing their distance asks for, a few rebuilt per frame;
    // stream the forest and the grass around the same point.
    void update(gfx::Device& dev,float x,float z) {
        const int span=int(std::ceil(viewM/kTile));
        const int cx0=int(std::floor(x/kTile)), cz0=int(std::floor(z/kTile));
        std::vector<std::tuple<float,int,int,int>> want;
        for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
            const int cx=cx0+dx, cz=cz0+dz;
            const float d=std::hypot((cx+.5f)*kTile-x,(cz+.5f)*kTile-z);
            if (d>viewM+kTile) continue;
            const int step=d<ringM[0] ? 1 : d<ringM[1] ? 2 : d<ringM[2] ? 4 : 8;
            auto it=tiles_.find(living::detail::key(cx,cz));
            if (it==tiles_.end() || it->second.step!=step) want.push_back({d,cx,cz,step});
        }
        std::sort(want.begin(),want.end());
        for (std::size_t i=0;i<want.size() && int(i)<buildPerFrame;++i) {
            auto [d,cx,cz,step]=want[i];
            auto& t=tiles_[living::detail::key(cx,cz)];
            releaseTile(dev,t);
            buildTile(dev,t,cx,cz,step);
            t.step=step; t.cx=cx; t.cz=cz;
            ++built_;
        }
        for (auto it=tiles_.begin();it!=tiles_.end();) {
            const float d=std::hypot((it->second.cx+.5f)*kTile-x,(it->second.cz+.5f)*kTile-z);
            if (d>viewM+2*kTile) { releaseTile(dev,it->second); it=tiles_.erase(it); } else ++it;
        }
        updateFar(dev,x,z);
        terra::updateVegetation(plants_,{x,0,z},viewM,vegetation);
        plants_.grassRing=grassRing; plants_.grassPermille=grassPermille;
        if (heightCm_) terra::updatePlants(plants_,dev,{x,0,z},seaCm_,cover_,heightCm_);
    }

    // viewProj is accepted for the callers' sake; the TerraWeave forest culls its own chunks.
    I draw(render::Renderer3D& r,float /*x*/,float /*z*/,float /*treeM*/,float3 /*eye*/,const float* /*viewProj*/=nullptr) {
        static const bool ground=terra::envNumber("GENESIS_WILD_GROUND",1)!=0;   // GPU A/B only
        for (auto& [k,t]:tiles_) {
            if (!ground) break;
            if (t.model) {
                render::ModelDraw m;
                m.model=t.model.get();
                m.materials=groundNow_.get();
                m.flags=render::kDrawStatic;
                r.drawModel(m);
            } else r.drawMesh(t.mesh,{},{1,1,1,1},render::kDrawStatic);
        }
        if (ground) for (auto& [k,t]:far_) if (t.model) {
            render::ModelDraw m;
            m.model=t.model.get();
            m.materials=groundNow_.get();
            m.flags=render::kDrawStatic|render::kDrawNoCastShadow;
            r.drawModel(m);
        }
        terra::drawPlants(plants_,r);
        return plants_.instances();
    }
    std::size_t tiles() const { return tiles_.size(); }
    // Plants standing in each woody or formed layer of the plans, in their order (canopy, shrub, ground).
    std::array<I,3> layerPlants() const {
        std::array<I,3> n{};
        for (std::size_t k=0;k<plants_.layers.size() && k<3;++k) n[k]=I(plants_.layers[k].forest->stats().instances);
        return n;
    }
    const terra::Plants& plants() const { return plants_; }
    I grassPatches() const { return I(plants_.patches.size()); }
    I built() const { return built_; }

private:
    float green_=0;                 // share of the ground under its plants
    float white_=-1;
    int groundStep_=-1;
    bool frostCo2_=false;
    // Every tile draws with these (render::ModelDraw::materials), so a new colour needs no new tiles. A
    // change allocates a new set and keeps the last one for the frame still in flight.
    std::shared_ptr<const std::vector<render::Material>> groundNow_, groundBefore_;
    static float3 linear(float3 c) { return {std::pow(c.x,2.2f),std::pow(c.y,2.2f),std::pow(c.z,2.2f)}; }   // shown colours are gamma 2.2
    void paintGround(float f,bool carbonDioxide) {
        const bool program=white_<0 || carbonDioxide!=frostCo2_;
        white_=f; frostCo2_=carbonDioxide;
        if (!materials_.textured) return;
        if (materials_.blended) {
            if (program) {
                const auto ice=mineral::frostReflect(carbonDioxide);
                groundblend::Look k;
                k.sea=ground_.sea; if (std::isfinite(ice_)) k.ice=ice_;
                k.soil=linear(soil_); k.sand=linear(sand_); k.rock=linear(rock_);
                k.frost={float(ice[0])*1e-3f,float(ice[1])*1e-3f,float(ice[2])*1e-3f};
                k.green=green_;
                k.wet=spec_.look.sea==surface::Sea::water;
                materials_.setProgram(groundblend::program(k));
            }
            // The month's colour and the frost are the material's base colour: no shader is compiled for them.
            const float3 g=linear(grass_);
            for (auto& m:materials_.materials) m.baseColor={g.x,g.y,g.z,1-f};
            groundBefore_=groundNow_;
            groundNow_=std::make_shared<const std::vector<render::Material>>(materials_.materials.begin(),materials_.materials.end());
            return;
        }
        const float3 want[4]={grass_*.85f,mixc(grass_,soil_,.65f)*.6f,sand_,rock_};
        const auto ice=mineral::frostReflect(carbonDioxide);
        const float3 frost{float(ice[0])*1e-3f,float(ice[1])*1e-3f,float(ice[2])*1e-3f};
        for (int k=0;k<4;++k) {
            auto& m=materials_.materials[std::size_t(k)];
            // Rock faces hold less frost than flat ground.
            const float fk=k==3 ? f*.4f : f;
            const float3 linear{std::pow(want[k].x,2.2f),std::pow(want[k].y,2.2f),std::pow(want[k].z,2.2f)};   // shown colours are gamma 2.2
            const float3 w=linear*(1-fk)+frost*fk;
            const auto mean=materials_.mean[std::size_t(k)];
            m.baseColor={std::clamp(w.x/std::max(mean[0],.01f),0.f,3.f),std::clamp(w.y/std::max(mean[1],.01f),0.f,3.f),
                         std::clamp(w.z/std::max(mean[2],.01f),0.f,3.f),1};
        }
        groundBefore_=groundNow_;
        groundNow_=std::make_shared<const std::vector<render::Material>>(materials_.materials.begin(),materials_.materials.end());
    }
    struct Tile { render::Mesh mesh; std::unique_ptr<render::Model> model; int step=0, cx=0, cz=0; float x=0, z=0; bool edge=false; };

    // The land from the last tile to the horizon: kFar squares at 32 m vertex spacing, 128 m past 2.5 km.
    // Where the drawn tiles lie over it, it sinks out of the way; squares on that edge follow the camera.
    static constexpr float kFar=1024.f;
    std::unordered_map<std::uint64_t,Tile> far_;
    void updateFar(gfx::Device& dev,float x,float z) {
        if (farM<=viewM || !materials_.blended) return;
        const int span=int(std::ceil(farM/kFar)), cx0=int(std::floor(x/kFar)), cz0=int(std::floor(z/kFar));
        std::vector<std::tuple<float,int,int,int>> want;
        for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
            const int cx=cx0+dx, cz=cz0+dz;
            const float mx=(float(cx)+.5f)*kFar, mz=(float(cz)+.5f)*kFar, d=std::hypot(mx-x,mz-z);
            if (d>farM) continue;
            const int step=d<2500.f ? 32 : 128;
            const auto it=far_.find(living::detail::key(cx,cz));
            const bool moved=it!=far_.end() && (it->second.edge || d<viewM+kFar) && std::hypot(it->second.x-x,it->second.z-z)>96.f;
            if (it==far_.end() || it->second.step!=step || moved) want.push_back({d,cx,cz,step});
        }
        std::sort(want.begin(),want.end());
        for (std::size_t i=0;i<want.size() && i<(far_.size()<40 ? 24u : 2u);++i) {
            const auto [d,cx,cz,step]=want[i];
            auto& t=far_[living::detail::key(cx,cz)];
            releaseTile(dev,t);
            t.step=step; t.cx=cx; t.cz=cz; t.x=x; t.z=z;
            t.edge=d<viewM+kFar;
            buildFar(dev,t);
        }
        for (auto it=far_.begin();it!=far_.end();) {
            const float d=std::hypot((float(it->second.cx)+.5f)*kFar-x,(float(it->second.cz)+.5f)*kFar-z);
            if (d>farM+2*kFar) { releaseTile(dev,it->second); it=far_.erase(it); } else ++it;
        }
    }
    void buildFar(gfx::Device& dev,Tile& t) {
        const int n=int(kFar)/t.step;
        const float st=float(t.step), x0=float(t.cx)*kFar, z0=float(t.cz)*kFar;
        auto m=std::make_unique<render::Model>();
        m->path="genesis-far-ground";
        std::vector<float> ys(std::size_t((n+3)*(n+3)));
        const auto at=[&](int i,int j) -> float& { return ys[std::size_t((j+1)*(n+3)+i+1)]; };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) at(i,j)=ground_.height(x0+float(i)*st,z0+float(j)*st);
        std::vector<char> under(std::size_t((n+1)*(n+1)));
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            render::ModelVertex v;
            v.pos={x0+float(i)*st,at(i,j),z0+float(j)*st};
            v.nrm=render::normalize({-(at(i+1,j)-at(i-1,j))/(2*st),1,-(at(i,j+1)-at(i,j-1))/(2*st)});
            v.color=0xffffffffu;
            const float over=viewM-std::hypot(v.pos.x-t.x,v.pos.z-t.z);   // metres inside the drawn tiles
            under[std::size_t(j*(n+1)+i)]=over>200.f;
            v.pos.y-=std::clamp(over*.2f+12.f,0.f,40.f)*(over>-60.f ? 1.f : 0.f)+(t.step>32 ? 4.f : 0.f);
            m->vertices.push_back(v);
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const uint32_t a=uint32_t(j*(n+1)+i), b=a+1, c=a+uint32_t(n+1), d=c+1;
            if (under[a] && under[b] && under[c] && under[d]) continue;
            m->indices.insert(m->indices.end(),{a,c,b,b,c,d});
        }
        if (m->indices.empty()) return;
        render::Primitive p;
        p.firstIndex=0; p.indexCount=uint32_t(m->indices.size()); p.material=0;
        p.firstVertex=0; p.vertexCount=uint32_t(m->vertices.size());
        render::MeshDef md; md.name="far-ground"; md.primitives.push_back(std::move(p));
        render::Node root; root.name="root";
        render::Node node; node.name="ground"; node.parent=0; node.mesh=0;
        m->nodes.push_back(root); m->nodes.push_back(node);
        m->meshes.push_back(std::move(md));
        materials_.attach(*m);
        m->finalize();
        render::uploadModel(dev,*m);
        t.model=std::move(m);
    }

    static void releaseMesh(gfx::Device& dev,render::Mesh& m) {
        if (m.vb.valid()) dev.destroyBuffer(m.vb);
        if (m.ib.valid()) dev.destroyBuffer(m.ib);
        m={};
    }
    static void releaseTile(gfx::Device& dev,Tile& t) {
        releaseMesh(dev,t.mesh);
        if (t.model) { render::releaseModel(dev,*t.model); t.model.reset(); }
    }

public:
    // The light and colour of the water over a bed point (Backdrop.h), 1 on land; tiles take it when built.
    std::function<float3(float x,float z,float y)> water;
private:
    float3 underwater(float x,float z,float y) const { return water && y<ground_.sea ? water(x,z,y) : float3{1,1,1}; }
    static float3 times(float3 a,float3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }

    float3 colour(float y,float3 nrm,std::uint64_t h) const {
        const float above=y-ground_.sea;
        float3 c=above<0 ? float3{.42f,.38f,.3f} : above<.7f || y<ice_+.05f ? sand_ : mixc(grass_,dry_,(above-.7f)/40.f);
        if (above>=0) c=mixc(c,rock_,(.86f-nrm.y)/.12f);
        return c*(.93f+.14f*living::detail::unit(h));
    }

    // Smooth world noise in [0,1) for the forest-floor patches.
    static float noise(float x,float z,float period) {
        const float fx=x/period, fz=z/period;
        const int ix=int(std::floor(fx)), iz=int(std::floor(fz));
        const float tx=fx-float(ix), tz=fz-float(iz);
        const auto at=[](int i,int j) { return living::detail::unit(living::detail::mix(living::detail::key(i,j)^0x666c6f6f72ULL)); };
        const float sx=tx*tx*(3-2*tx), sz=tz*tz*(3-2*tz);
        return (at(ix,iz)*(1-sx)+at(ix+1,iz)*sx)*(1-sz)+(at(ix,iz+1)*(1-sx)+at(ix+1,iz+1)*sx)*sz;
    }

    // Heights of a tile's vertices and one ring around them, (n+3)^2. A wider spacing averages the ground
    // over its own cell (a tent of samples 1 or 2 m apart): a gully narrower than the cell grows shallow
    // with distance instead of catching some vertices and missing others, which drew its walls as teeth.
    void tileHeights(float x0,float z0,int n,int step,std::vector<float>& ys) const {
        const int s=step<=2 ? 1 : 2, r=step/s, side=n+3, m=(side+1)*r-1;   // samples from r-1 before the ring to r-1 after
        const auto coord=[&](float o,int k) { return o+float((k-(2*r-1))*s); };
        std::vector<float> raw(std::size_t(m*m)), row(std::size_t(m*side));
        for (int j=0;j<m;++j) for (int i=0;i<m;++i) raw[std::size_t(j*m+i)]=ground_.height(coord(x0,i),coord(z0,j));
        const auto tent=[&](auto&& value,int v) {
            float sum=0;
            for (int k=1-r;k<r;++k) sum+=float(r-std::abs(k))*value((v+1)*r-1+k);
            return sum/float(r*r);
        };
        for (int j=0;j<m;++j) for (int i=0;i<side;++i)
            row[std::size_t(j*side+i)]=tent([&](int k) { return raw[std::size_t(j*m+k)]; },i);
        for (int j=0;j<side;++j) for (int i=0;i<side;++i)
            ys[std::size_t(j*side+i)]=tent([&](int k) { return row[std::size_t(k*side+i)]; },j);
    }

    void buildTile(gfx::Device& dev,Tile& t,int cx,int cz,int step) {
        const int n=int(kTile)/step;
        const float x0=float(cx)*kTile, z0=float(cz)*kTile, st=float(step);
        std::vector<float> ys(std::size_t((n+3)*(n+3)));
        auto at=[&](int i,int j) -> float& { return ys[std::size_t((j+1)*(n+3)+(i+1))]; };
        tileHeights(x0,z0,n,step,ys);
        if (!materials_.textured) { t.mesh=tileMesh(dev,n,x0,z0,st,at); return; }
        // Textured: one vertex grid, one primitive per surface (grass, forest floor, sand, rock).
        auto m=std::make_unique<render::Model>();
        m->path="genesis-ground";
        const float uvM=3.f;
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            const float dx=(at(i+1,j)-at(i-1,j))/(2*st), dz=(at(i,j+1)-at(i,j-1))/(2*st);
            render::ModelVertex v;
            v.pos={x0+float(i)*st,at(i,j),z0+float(j)*st};
            v.nrm=render::normalize({-dx,1,-dz});
            if (!materials_.blended) v.uv={v.pos.x/uvM,v.pos.z/uvM};   // the blended material maps by world position
            const float k=materials_.blended ? 1.f : .9f+.2f*living::detail::unit(living::detail::mix(living::detail::key(int(v.pos.x),int(v.pos.z))));
            const float3 lit=underwater(v.pos.x,v.pos.z,v.pos.y);
            const auto byte=[&](float c) { return uint32_t(std::lround(std::clamp(k*c,0.f,1.f)*255.f)); };
            v.color=byte(lit.x)|(byte(lit.y)<<8)|(byte(lit.z)<<16)|0xff000000u;
            m->vertices.push_back(v);
        }
        std::array<std::vector<uint32_t>,4> tris;
        const auto surface=[&](float3 a,float3 b,float3 c) {
            const float3 centre=(a+b+c)*(1.f/3.f);
            const float3 nrm=render::normalize(render::cross(b-a,c-a));
            const float above=centre.y-ground_.sea;
            const float jitter=.08f*(noise(centre.x,centre.z,3.f)-.5f);
            if (materials_.blended) return 0;   // the material decides per pixel
            if (above<.7f+jitter*6.f || centre.y<ice_+.05f) return 2;
            if (std::fabs(nrm.y)<.8f+jitter) return 3;
            if (noise(centre.x,centre.z,29.f)+jitter>.7f) return 1;
            return 0;
        };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const uint32_t a=uint32_t(j*(n+1)+i), bb=a+1, c=a+uint32_t(n+1), d=c+1;
            const auto& V=m->vertices;
            // The quad folds along its flatter diagonal: a fixed one saws the walls of gullies that cross it.
            if (std::fabs(V[a].pos.y-V[d].pos.y)<std::fabs(V[bb].pos.y-V[c].pos.y)) {
                const int s1=surface(V[a].pos,V[c].pos,V[d].pos), s2=surface(V[a].pos,V[d].pos,V[bb].pos);
                tris[std::size_t(s1)].insert(tris[std::size_t(s1)].end(),{a,c,d});
                tris[std::size_t(s2)].insert(tris[std::size_t(s2)].end(),{a,d,bb});
                continue;
            }
            const int s1=surface(V[a].pos,V[c].pos,V[bb].pos), s2=surface(V[bb].pos,V[c].pos,V[d].pos);
            tris[std::size_t(s1)].insert(tris[std::size_t(s1)].end(),{a,c,bb});
            tris[std::size_t(s2)].insert(tris[std::size_t(s2)].end(),{bb,c,d});
        }
        // Skirt under the border (forest-floor material) hides cracks against other spacings.
        const float drop=st*1.5f+.5f;
        auto edge=[&](int i0,int j0,int di,int dj,bool flip) {
            for (int k=0;k<n;++k) {
                const int ia=i0+di*k, ja=j0+dj*k, ib=ia+di, jb=ja+dj;
                const uint32_t ta=uint32_t(ja*(n+1)+ia), tb=uint32_t(jb*(n+1)+ib);
                auto va=m->vertices[ta], vb=m->vertices[tb];
                va.pos.y-=drop; vb.pos.y-=drop;
                const uint32_t la=uint32_t(m->vertices.size()); m->vertices.push_back(va);
                const uint32_t lb=uint32_t(m->vertices.size()); m->vertices.push_back(vb);
                auto& o=tris[materials_.blended ? 0 : 1];
                if (flip) o.insert(o.end(),{ta,tb,la,tb,lb,la});
                else o.insert(o.end(),{ta,la,tb,tb,la,lb});
            }
        };
        edge(0,0,1,0,false); edge(0,n,1,0,true); edge(0,0,0,1,true); edge(n,0,0,1,false);
        render::MeshDef md; md.name="ground";
        for (int s=0;s<4;++s) {
            if (tris[std::size_t(s)].empty()) continue;
            render::Primitive p;
            p.firstIndex=uint32_t(m->indices.size());
            p.indexCount=uint32_t(tris[std::size_t(s)].size());
            p.material=s;
            p.firstVertex=0; p.vertexCount=uint32_t(m->vertices.size());
            m->indices.insert(m->indices.end(),tris[std::size_t(s)].begin(),tris[std::size_t(s)].end());
            if (!materials_.blended) render::generateTangents(m->vertices,m->indices,p.firstIndex,p.indexCount);
            md.primitives.push_back(std::move(p));
        }
        render::Node root; root.name="root";
        render::Node node; node.name="ground"; node.parent=0; node.mesh=0;
        m->nodes.push_back(root); m->nodes.push_back(node);
        m->meshes.push_back(std::move(md));
        materials_.attach(*m);
        m->finalize();
        render::uploadModel(dev,*m);
        t.model=std::move(m);
    }

    template<class At>
    render::Mesh tileMesh(gfx::Device& dev,int n,float x0,float z0,float st,At& at) {
        render::MeshBuilder b;
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            const float dx=(at(i+1,j)-at(i-1,j))/(2*st), dz=(at(i,j+1)-at(i,j-1))/(2*st);
            const float3 nrm=render::normalize({-dx,1,-dz});
            const float x=x0+float(i)*st, z=z0+float(j)*st;
            b.addVertex({x,at(i,j),z},nrm,rgbOf(times(underwater(x,z,at(i,j)),
                colour(at(i,j),nrm,living::detail::mix(std::uint64_t(std::int64_t(x)*73856093)^std::uint64_t(std::int64_t(z)*19349663))))));
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const uint32_t a=uint32_t(j*(n+1)+i), bb=a+1, c=a+uint32_t(n+1), d=c+1;
            b.addTriangle(a,c,bb); b.addTriangle(bb,c,d);
        }
        const float drop=st*1.5f+.5f;
        auto edge=[&](int i0,int j0,int di,int dj,bool flip) {
            for (int k=0;k<n;++k) {
                const int ia=i0+di*k, ja=j0+dj*k, ib=ia+di, jb=ja+dj;
                const uint32_t ta=uint32_t(ja*(n+1)+ia), tb=uint32_t(jb*(n+1)+ib);
                const auto& va=b.vertices()[ta]; const auto& vb=b.vertices()[tb];
                const uint32_t la=b.addVertex({va.pos.x,va.pos.y-drop,va.pos.z},va.nrm,va.rgba);
                const uint32_t lb=b.addVertex({vb.pos.x,vb.pos.y-drop,vb.pos.z},vb.nrm,vb.rgba);
                if (flip) { b.addTriangle(ta,tb,la); b.addTriangle(tb,lb,la); }
                else { b.addTriangle(ta,la,tb); b.addTriangle(tb,la,lb); }
            }
        };
        edge(0,0,1,0,false); edge(0,n,1,0,true); edge(0,0,0,1,true); edge(n,0,0,1,false);
        return b.upload(dev);
    }

    Spec spec_;
    living::Ground ground_;
    float3 grass_, dry_, sand_, rock_, soil_;
    float ice_=std::nanf("");   // level of a frozen sea's flat ice (Wild.h iceLevel), NaN: none
    float cover_=1000;
    tw::TerrainSettings terrain_{};
    int32_t seaCm_=0;
    std::function<int32_t(int64_t,int64_t)> heightCm_;
    terra::Plants plants_;
    terra::GroundMaterials materials_;
    std::unordered_map<std::uint64_t,Tile> tiles_;
    I built_=0;
};

} // namespace aiverse::genesis::scene::crowd
