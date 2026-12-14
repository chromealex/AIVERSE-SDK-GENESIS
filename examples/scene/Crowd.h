// Drawing the living world (src/Living.h) at game scale with the engine's model instancing.
//
// Every species gets three models built from primitives of its plan, one per render LOD:
//   LOD 0/1  body + one node per leg, wing or tail: the nodes swing with the stride phase, and
//            identical models are drawn instanced by Renderer3D even with per-instance node poses
//   LOD 2    one merged low-poly mesh, bind pose: plain rigid instancing
//   LOD 3    a small box in the coat colour
// Coat colour is the per-instance tint, so a herd of one species is one batch per part.
// Terrain is cut into 128 m tiles around the camera at 1, 2, 4 or 8 m vertex spacing by distance,
// each with a skirt that hides the cracks between spacings; trees of the planet's canopy and shrub
// layers are scattered per tile and drawn instanced (the engine generates their LOD chain on upload).
//
// Real bodies: when the bake cache (Creatures.h, the C++ mesher) has a breed's GLB, that breed is drawn
// skinned instead: LOD 0 with CPU skinning and the individual's leg scale (drawBody), LOD 1 and 2 from
// the engine's baked crowd animation (bakeAnimations: the skin is sampled from a texture, so identical
// models instance) on index-only LOD meshes that addSkinnedLods adds before upload (the engine's
// automatic LOD skips skinned meshes), LOD 3 stays the box. Until a breed is baked, its primitives draw.
//
// Limitations: primitive plants are a trunk and a crown, no grass; skinned LODs simplify positions and
// normals only, so a far LOD can pull a few vertices across a joint.
#pragma once
#include "Creatures.h"
#include "Flora.h"
#include "Critters.h"
#include "Lineage.h"
#include "engine/render/Animation.h"
#include "meshoptimizer.h"
#include "Herd.h"
#include "Living.h"
#include "Residency.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include <functional>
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
                if (p.morphTargets==0 && p.indexCount>=384) {
                    std::vector<uint32_t> out(p.indexCount);
                    const std::size_t target=std::max<std::size_t>(3,std::size_t(float(p.indexCount)*ratio)/3*3);
                    float error=0;
                    const std::size_t n=meshopt_simplifyWithAttributes(out.data(),m.indices.data()+p.firstIndex,p.indexCount,
                        &m.vertices[0].pos.x,m.vertices.size(),sizeof(ModelVertex),attrs.data(),3*sizeof(float),weights,3,nullptr,
                        target,ratio<.05f ? .12f : ratio<.2f ? .05f : .02f,meshopt_SimplifyLockBorder,&error);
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
inline render::Model skinnedLodModel(const render::Model& m,int level) {
    render::Model out=m;
    for (auto& mesh:out.meshes) {
        if (!mesh.lods.empty()) {
            const auto& lod=mesh.lods[std::size_t(std::min<int>(level,int(mesh.lods.size()))-1)];
            mesh.primitives=m.meshes[std::size_t(lod.mesh)].primitives;
        }
        mesh.lods.clear();
    }
    out.finalize();
    return out;
}

// ------------------------------------------------------------------ drawing animals

struct DrawStats { I submitted=0, skinned=0; std::array<I,4> lod{}; double us=0; };

class Painter {
public:
    int maxSkinned=1<<30;   // CPU-skinned full bodies per frame (quality profile); the rest draw baked
    // Breeds of this world (Lineage.h): grazer lines first, one per other plan. A species' instance
    // line indexes its grazer breeds; the other niches have one breed each.
    void setBreeds(std::vector<Breed> b) {
        breeds_=std::move(b); skinned_.clear(); skinned_.resize(breeds_.size());
        residency_=residency::Residency(residency_.config());
        residency_.resize(breeds_.size());
    }
    // Mesh residency (src/Residency.h): real bodies load when wanted on screen, within a memory budget.
    void configureResidency(residency::Config c) { residency_.configure(c); }
    const residency::Stats& residencyStats() const { return residency_.stats(); }
    const std::vector<Breed>& breeds() const { return breeds_; }

    // Residency step, once per frame before draw(): release bodies nobody needs, then load at most one
    // wanted breed (upload, skinned LODs, baked animation) whose bake is ready.
    void adopt(gfx::Device& dev,Bakery& bakery) {
        for (std::size_t i=0;i<breeds_.size();++i) {
            auto& k=skinned_[i];
            if (k.ready) continue;
            const auto st=bakery.state(breeds_[i].key);
            if (st==Bakery::State::ready) {
                k.ready=true;
                // Expected memory: the GLB with its textures, the 30 % and 8 % copies and baked animation.
                std::error_code ec;
                const auto bytes=std::filesystem::file_size(bakery.glb(breeds_[i].key),ec);
                residency_.setBytes(i,ec ? (8ll<<20) : std::int64_t(bytes)*3);
            }
        }
        const auto plan=residency_.frame();
        for (std::size_t id:plan.evict) unloadBreed(dev,id);
        for (std::size_t id:plan.load) pending_.push_back(id);
        while (!pending_.empty()) {
            const std::size_t i=pending_.front();
            pending_.pop_front();
            if (residency_.state(i)!=residency::State::loading) continue;   // evicted while waiting
            residency_.loaded(i,loadBreed(dev,bakery,i));
            return;
        }
    }
    void unloadBreed(gfx::Device& dev,std::size_t i) {
        auto& k=skinned_[i];
        for (auto& m:k.lods) render::releaseModel(dev,*m);
        k.lods.clear();
        if (k.body) scene::releaseBody(dev,k.body);
        k.baked=false;
    }
    bool loadBreed(gfx::Device& dev,Bakery& bakery,std::size_t i) {
        int levels=0;
        std::vector<render::Model> coarse;
        auto body=loadBody(dev,bakery.glb(breeds_[i].key),[&](render::Model& m) {
            levels=addSkinnedLods(m);
            for (int l=1;l<=levels;++l) coarse.push_back(skinnedLodModel(m,l));
        });
        if (!body) return false;
        auto& k=skinned_[i];
        k.baked=render::bakeAnimations(dev,*body->model,30.f);
        for (auto& c:coarse) {
            render::uploadModel(dev,c);
            if (!render::bakeAnimations(dev,c,30.f)) { render::releaseModel(dev,c); break; }
            k.lods.push_back(std::make_unique<render::Model>(std::move(c)));
        }
        if (!k.loggedOnce) {
            I tris[4]={0,0,0,0};
            for (std::size_t l=0;l<=k.lods.size() && l<4;++l) {
                const auto& mm=l==0 ? *body->model : *k.lods[l-1];
                for (const auto& node:mm.nodes) if (node.mesh>=0) for (const auto& pr:mm.meshes[std::size_t(node.mesh)].primitives) tris[l]+=pr.indexCount/3;
            }
            std::printf("crowd body %s line %d: %lld / %lld / %lld / %lld triangles (LOD0 / 1 / 2 / 3), baked animation %s\n",
                bodyplan::name(breeds_[i].niche),breeds_[i].line,(long long)tris[0],(long long)tris[1],(long long)tris[2],(long long)tris[3],k.baked ? "yes" : "no");
            std::fflush(stdout);
            k.loggedOnce=true;
        }
        k.body=std::move(body);
        return true;
    }
    int skinnedReady() const { int n=0; for (const auto& s:skinned_) n+=s.body!=nullptr; return n; }

    void build(gfx::Device& dev,const Spec& s,const std::vector<living::Species>& species,const std::vector<eco::Genome>& lines) {
        release(dev);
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
        for (auto& s:skinned_) {
            for (auto& m:s.lods) render::releaseModel(dev,*m);
            scene::releaseBody(dev,s.body);
        }
        skinned_.clear(); breeds_.clear();
    }

    // `dt`: seconds since the last draw, for the clip each real body plays (src/Animate.h).
    DrawStats draw(render::Renderer3D& r,const std::vector<living::Instance>& all,const std::vector<living::Species>& species,
                   float dt=1.f/60) {
        const auto t0=std::chrono::steady_clock::now();
        DrawStats st;
        anim_.tick(std::clamp(dt,0.f,.25f));
        poses_.resize(std::max(poses_.size(),all.size()));
        samples_.resize(std::max(samples_.size(),all.size()));
        std::size_t used=0, sampled=0;
        int full=0;
        for (const auto& in:all) {
            if (in.species>=bodies_.size()) continue;
            const auto& b=bodies_[in.species];
            const auto& sp=species[in.species];
            if (in.lod<=3) {
                const int bi=breedFor(sp.niche,in.line);
                if (bi>=0 && skinned_[std::size_t(bi)].ready) residency_.want(std::size_t(bi),in.px);
            }
            if (in.lod<=3) if (const auto* k=skinnedFor(sp.niche,in.line)) {
                // CPU-skinned full bodies are the costly ones: past the quality cap, baked crowd animation.
                const bool allowFull=full<maxSkinned || !k->baked;
                if (in.lod==0 && allowFull) ++full;
                drawSkinned(r,*k,in,sp,poses_[used],samples_[sampled],allowFull);
                ++used; ++sampled;
                ++st.submitted; ++st.lod[in.lod]; ++st.skinned;
                continue;
            }
            render::ModelDraw d;
            d.world=mat4::translate({in.x,in.y,in.z})*mat4::rotateY(-in.yaw)*mat4::scale({in.scale,in.scale,in.scale});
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
        st.us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();
        return st;
    }
    std::size_t tracked() const { return anim_.tracked(); }
    Animator& animator() { return anim_; }

private:
    Animator anim_;

    // The clip a real body plays now, from the animal's speed, turn, climb, medium and act.
    animate::Sample choose(const BakedBody& b,const living::Instance& in,const living::Species& sp) {
        const auto medium=sp.niche==Niche::swimmer ? animate::Medium::water
                        : sp.niche==Niche::flyer && in.speed>.05f ? animate::Medium::air : animate::Medium::ground;
        return anim_.choose(b,in.id,in.speed,in.yaw,in.y,medium,animate::moodOf(int(in.act)),
                            float(sp.behave.cruiseMmS)*.001f*in.scale,in.scale);
    }
    struct Skinned {
        std::unique_ptr<BakedBody> body;
        std::vector<std::unique_ptr<render::Model>> lods;   // skinnedLodModel copies, each with its baked animation
        bool baked=false, ready=false, loggedOnce=false;   // ready: the bake is in the cache
    };

    int breedFor(Niche n,int line) const {
        int first=-1, count=0;
        for (std::size_t i=0;i<breeds_.size();++i) if (breeds_[i].niche==n) { if (first<0) first=int(i); ++count; }
        if (first<0) return -1;
        return first+(n==Niche::grazer ? line%count : 0);
    }
    const Skinned* skinnedFor(Niche n,int line) const {
        const int i=breedFor(n,line);
        if (i<0) return nullptr;
        const auto& s=skinned_[std::size_t(i)];
        return s.body ? &s : nullptr;
    }

    void drawSkinned(render::Renderer3D& r,const Skinned& k,const living::Instance& in,const living::Species& sp,
                     std::vector<mat4>& scratch,render::BakedSample& sample,bool allowFull=true) {
        const auto& b=*k.body;
        const bool centred=sp.niche==Niche::flyer || sp.niche==Niche::swimmer;
        const animate::Sample a=choose(b,in,sp);
        const mat4 root=mat4::translate({in.x,in.y,in.z})*mat4::rotateY(-in.yaw);
        // A little brightness variation per animal so a herd of one line does not read as clones.
        const float v=.9f+.2f*living::detail::unit(living::detail::mix(in.id));
        if ((in.lod==0 && allowFull) || !k.baked) {
            Look look; look.scale=in.scale;
            drawBody(r,b,root,a,look,centred ? Anchor::centre : Anchor::ground,scratch,{v,v,v,1});
            return;
        }
        const std::size_t level=std::max<std::size_t>(std::size_t(in.lod),allowFull ? 0 : 1);
        const auto& m=k.lods.empty() || level==0 ? *b.model : *k.lods[std::min(level,k.lods.size())-1];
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
        d.world=root*mat4::scale({in.scale,in.scale,in.scale})*mat4::rotateY(1.5707963f)*mat4::translate({-b.centreX,y,-b.centreZ});
        d.tint={v,v,v,1};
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
    std::vector<Breed> breeds_;
    std::vector<Skinned> skinned_;
    residency::Residency residency_;
    std::deque<std::size_t> pending_;
};

// ------------------------------------------------------------------ terrain tiles and trees

class Land {
public:
    static constexpr float kTile=128.f;
    float viewM=900.f;
    int buildPerFrame=6;
    std::array<float,3> ringM{220,420,650};   // vertex spacing 1, 2, 4 m inside these distances, 8 m beyond
    // Vegetation relative to the planet's balance at a point (living::World::vegetation): trees
    // thin out where grazers ate the forest down and the tile regrows them when it recovers.
    std::function<float(float,float)> vegetation;

    void setup(const Spec& s,living::Ground g) {
        spec_=s; ground_=std::move(g);
        const float3 soil=tone(s,{.52f,.45f,.36f});
        grass_=tone(s,{.28f,.47f,.2f}); dry_=tone(s,{.5f,.52f,.3f});
        if (s.planned) {
            const auto* p=s.plant("ground");
            const float cover=p ? std::clamp(float(p->coverPermille)/1000.f,0.f,1.f) : 0.f;
            grass_=p ? mixc(soil,shown(p->leafColor,.9f),cover) : soil;
            dry_=mixc(grass_,soil,.6f);
        }
        sand_=tone(s,{.76f,.7f,.52f}); rock_=tone(s,{.45f,.42f,.4f});
    }
    // Plants of the canopy and shrub layers grown from their plans (Flora.h): a few seeded variants,
    // three detail levels each, trunk and crown as separate models. Ground plants become grass patches.
    void buildTrees(gfx::Device& dev) {
        for (const auto& p:spec_.plants) {
            if (p.layer=="ground") { buildGrass(dev,p); continue; }
            if (p.layer!="canopy" && p.layer!="shrub") continue;
            const float h=std::max(float(p.heightMm)*.001f,.5f), crown=std::max(float(p.crownMm)*.001f,h*.3f);
            Tree t;
            for (int v=0;v<kVariants;++v) {
                const auto sk=flora::Grower(p,std::uint64_t(v)*7919+std::hash<std::string>{}(p.layer),p.layer=="canopy").grow();
                Variant var;
                var.crownBase=sk.crownBase;
                for (int l=0;l<3;++l) {
                    auto m=flora::build(sk,p,l);
                    render::Material bark; bark.roughness=.95f;
                    render::Material leaf; leaf.roughness=.8f;
                    leaf.baseColor={std::clamp(p.leafColor[0],0.f,1.f),std::clamp(p.leafColor[1],0.f,1.f),std::clamp(p.leafColor[2],0.f,1.f),1};
                    if (!m.trunk.empty()) var.trunk[std::size_t(l)]=upload(dev,render::modelFromParts("trunk-"+p.layer,{{"trunk",&m.trunk,bark,{}}}));
                    if (!m.crown.empty()) var.crown[std::size_t(l)]=upload(dev,render::modelFromParts("crown-"+p.layer,{{"crown",&m.crown,leaf,{}}}));
                    var.triangles[std::size_t(l)]=I((m.trunk.indices().size()+m.crown.indices().size())/3);
                }
                t.variants.push_back(std::move(var));
            }
            t.perHa=std::clamp(float(p.coverPermille)/1000.f*10000.f/std::max(crown*crown*3.f,1.f),0.f,p.layer=="canopy" ? 120.f : 260.f);
            t.height=h;
            tallest_=std::max(tallest_,h*1.25f+crown);
            std::printf("plant %s (%s, %s): %.1f m, %lld / %lld / %lld triangles\n",p.layer.c_str(),p.habit.c_str(),p.leaf.c_str(),h,
                (long long)t.variants[0].triangles[0],(long long)t.variants[0].triangles[1],(long long)t.variants[0].triangles[2]);
            trees_.push_back(std::move(t));
        }
    }

    void buildGrass(gfx::Device& dev,const Plant& p) {
        grassCover_=std::clamp(float(p.coverPermille)/1000.f,0.f,1.f);
        render::Material m; m.roughness=.85f;
        m.baseColor={std::clamp(p.leafColor[0],0.f,1.f),std::clamp(p.leafColor[1],0.f,1.f),std::clamp(p.leafColor[2],0.f,1.f),1};
        for (int v=0;v<2;++v) {
            auto b=flora::grassPatch(p,std::uint64_t(v)+11,48);
            grass_models_.push_back(upload(dev,render::modelFromParts("grass",{{"grass",&b,m,{}}})));
        }
    }

    void release(gfx::Device& dev) {
        for (auto& [k,t]:tiles_) releaseMesh(dev,t.mesh);
        tiles_.clear();
        for (auto& t:trees_) for (auto& v:t.variants) for (int l=0;l<3;++l) {
            if (v.trunk[std::size_t(l)]) render::releaseModel(dev,*v.trunk[std::size_t(l)]);
            if (v.crown[std::size_t(l)]) render::releaseModel(dev,*v.crown[std::size_t(l)]);
        }
        trees_.clear();
        tallest_=0;
        for (auto& g:grass_models_) if (g) render::releaseModel(dev,*g);
        grass_models_.clear();
    }

    // Keep tiles around (x, z) at the spacing their distance asks for, a few rebuilt per frame.
    // Re-scatter the trees of a few tiles whose vegetation changed by more than 5 %.
    void refreshTrees(int perFrame=2) {
        if (!vegetation) return;
        int n=0;
        for (auto& [k,t]:tiles_) {
            if (n>=perFrame) break;
            const float v=std::clamp(vegetation((float(t.cx)+.5f)*kTile,(float(t.cz)+.5f)*kTile),0.f,1.f);
            if (std::fabs(v-t.veg)<.05f) continue;
            t.trees.clear();
            scatter(t);
            ++n;
        }
    }
    void update(gfx::Device& dev,float x,float z) {
        refreshTrees();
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
            releaseMesh(dev,t.mesh);
            t.mesh=tileMesh(dev,cx,cz,step,t.yMin,t.yMax);
            t.step=step; t.cx=cx; t.cz=cz;
            if (t.trees.empty()) scatter(t);
            ++built_;
        }
        // Drop tiles out of range.
        for (auto it=tiles_.begin();it!=tiles_.end();) {
            const float d=std::hypot((it->second.cx+.5f)*kTile-x,(it->second.cz+.5f)*kTile-z);
            if (d>viewM+2*kTile) { releaseMesh(dev,it->second.mesh); it=tiles_.erase(it); } else ++it;
        }
    }

    // viewProj (column-major, optional): the trees of a tile outside the view are skipped, so the renderer
    // is not handed thousands of trees behind the camera only to cull them one by one. The tile box grows
    // by the tallest tree on every side: a tree just outside can still cast its shadow into view (the sun
    // stands higher than 45 degrees here, so a shadow is shorter than its tree).
    I draw(render::Renderer3D& r,float x,float z,float treeM,float3 eye,const float* viewProj=nullptr) {
        I trees=0;
        lodCount_={};
        drawGrass(r,eye);
        for (auto& [k,t]:tiles_) {
            r.drawMesh(t.mesh,{},{1,1,1,1},render::kDrawStatic);
            const float d=std::hypot((t.cx+.5f)*kTile-x,(t.cz+.5f)*kTile-z);
            if (d>treeM || t.trees.empty()) continue;
            const float x0=float(t.cx)*kTile, z0=float(t.cz)*kTile, pad=tallest_;
            if (viewProj && !boxVisible(viewProj,{x0-pad,t.yMin,z0-pad},{x0+kTile+pad,t.yMax+pad,z0+kTile+pad})) continue;
            for (const auto& p:t.trees) {
                // Cut away trees the camera would sit inside.
                const float reach=trees_[std::size_t(p.layer)].height*p.scale;
                if (std::hypot(p.x-eye.x,p.z-eye.z)<reach*.6f && eye.y<p.y+reach*1.1f) continue;
                const auto& tree=trees_[std::size_t(p.layer)];
                const auto& var=tree.variants[std::size_t(p.variant)%tree.variants.size()];
                const float dp=std::hypot(p.x-eye.x,p.z-eye.z);
                const int level=dp<55 ? 0 : dp<170 ? 1 : 2;
                const mat4 w=mat4::translate({p.x,p.y,p.z})*mat4::rotateY(p.yaw)*mat4::scale({p.scale,p.scale,p.scale});
                render::ModelDraw m;
                m.flags=d>250 ? render::kDrawNoCastShadow : 0;
                if (const auto* t=var.trunk[std::size_t(level)].get()) { m.model=t; m.world=w; r.drawModel(m); }
                if (const auto* c=var.crown[std::size_t(level)].get()) { m.model=c; m.world=w*mat4::translate({0,var.crownBase,0}); r.drawModel(m); }
                ++lodCount_[std::size_t(level)];
                ++trees;
            }
        }
        return trees;
    }
    // An axis-aligned box against the clip volume of viewProj (column-major): false only when all eight
    // corners are outside one clip plane.
    static bool boxVisible(const float* m,float3 lo,float3 hi) {
        int out[5]={0,0,0,0,0};
        for (int c=0;c<8;++c) {
            const float px=c&1 ? hi.x : lo.x, py=c&2 ? hi.y : lo.y, pz=c&4 ? hi.z : lo.z;
            const float cx=m[0]*px+m[4]*py+m[8]*pz+m[12], cy=m[1]*px+m[5]*py+m[9]*pz+m[13];
            const float cw=m[3]*px+m[7]*py+m[11]*pz+m[15];
            out[0]+=cx<-cw; out[1]+=cx>cw; out[2]+=cy<-cw; out[3]+=cy>cw; out[4]+=cw<=0;
        }
        for (int k=0;k<5;++k) if (out[k]==8) return false;
        return true;
    }
    std::size_t tiles() const { return tiles_.size(); }
    const std::array<I,3>& treeLods() const { return lodCount_; }
    I grassPatches() const { return grassDrawn_; }
    I built() const { return built_; }

private:
    struct Placed { float x, y, z, yaw, scale; int layer, variant; };

    // Grass patches on a 1.5 m grid around the camera, cached until the camera moves a cell.
    void drawGrass(render::Renderer3D& r,float3 eye) {
        grassDrawn_=0;
        if (grass_models_.empty() || grassCover_<=0) return;
        constexpr float cell=1.5f, radius=35.f;
        const int cx=int(std::floor(eye.x/cell)), cz=int(std::floor(eye.z/cell));
        if (cx!=grassX_ || cz!=grassZ_ || grassSpots_.empty()) {
            grassX_=cx; grassZ_=cz; grassSpots_.clear();
            const int span=int(radius/cell);
            for (int j=-span;j<=span;++j) for (int i=-span;i<=span;++i) {
                if (float(i*i+j*j)*cell*cell>radius*radius) continue;
                const auto h=living::detail::mix(living::detail::key(cx+i,cz+j)^0x6772617373ULL);
                if (living::detail::unit(h)>grassCover_) continue;
                const float x=(float(cx+i)+living::detail::unit(living::detail::mix(h^1)))*cell;
                const float z=(float(cz+j)+living::detail::unit(living::detail::mix(h^2)))*cell;
                const float y=ground_.height(x,z);
                if (y<ground_.sea+.6f) continue;
                grassSpots_.push_back({x,y,z,6.283f*living::detail::unit(living::detail::mix(h^3)),.8f+.5f*living::detail::unit(living::detail::mix(h^4)),0,int(h%grass_models_.size())});
            }
        }
        for (const auto& g:grassSpots_) {
            render::ModelDraw m;
            m.model=grass_models_[std::size_t(g.variant)].get();
            m.world=mat4::translate({g.x,g.y-.02f,g.z})*mat4::rotateY(g.yaw)*mat4::scale({g.scale*1.4f,g.scale,g.scale*1.4f});
            m.flags=render::kDrawNoCastShadow;
            r.drawModel(m);
            ++grassDrawn_;
        }
    }
    std::vector<Placed> grassSpots_;
    int grassX_=1<<30, grassZ_=1<<30;
    I grassDrawn_=0;
    std::array<I,3> lodCount_{};
    struct Tile { render::Mesh mesh; int step=0, cx=0, cz=0; float yMin=0, yMax=0; std::vector<Placed> trees; bool scattered=false; float veg=1; };
    static constexpr int kVariants=4;
    struct Variant {
        std::array<std::unique_ptr<render::Model>,3> trunk, crown;
        std::array<I,3> triangles{};
        float crownBase=0;
    };
    struct Tree { std::vector<Variant> variants; float perHa=0, height=1; };
    std::vector<std::unique_ptr<render::Model>> grass_models_;
    float grassCover_=0;

    static void releaseMesh(gfx::Device& dev,render::Mesh& m) {
        if (m.vb.valid()) dev.destroyBuffer(m.vb);
        if (m.ib.valid()) dev.destroyBuffer(m.ib);
        m={};
    }

    float3 colour(float y,float3 nrm,std::uint64_t h) const {
        const float above=y-ground_.sea;
        float3 c=above<0 ? float3{.42f,.38f,.3f} : above<.7f ? sand_ : mixc(grass_,dry_,(above-.7f)/40.f);
        if (above>=0) c=mixc(c,rock_,(.86f-nrm.y)/.12f);
        return c*(.93f+.14f*living::detail::unit(h));
    }

    render::Mesh tileMesh(gfx::Device& dev,int cx,int cz,int step,float& yMin,float& yMax) {
        const int n=int(kTile)/step;
        const float x0=float(cx)*kTile, z0=float(cz)*kTile, st=float(step);
        std::vector<float> ys(std::size_t((n+3)*(n+3)));
        auto at=[&](int i,int j) -> float& { return ys[std::size_t((j+1)*(n+3)+(i+1))]; };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) at(i,j)=ground_.height(x0+float(i)*st,z0+float(j)*st);
        // Bounds for culling: the samples plus the skirt drop below them.
        yMin=1e9f; yMax=-1e9f;
        for (float y:ys) { yMin=std::min(yMin,y); yMax=std::max(yMax,y); }
        yMin-=st*1.5f+.5f;
        render::MeshBuilder b;
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            const float dx=(at(i+1,j)-at(i-1,j))/(2*st), dz=(at(i,j+1)-at(i,j-1))/(2*st);
            const float3 nrm=render::normalize({-dx,1,-dz});
            const float x=x0+float(i)*st, z=z0+float(j)*st;
            b.addVertex({x,at(i,j),z},nrm,rgbOf(colour(at(i,j),nrm,living::detail::mix(std::uint64_t(std::int64_t(x)*73856093)^std::uint64_t(std::int64_t(z)*19349663)))));
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const uint32_t a=uint32_t(j*(n+1)+i), bb=a+1, c=a+uint32_t(n+1), d=c+1;
            b.addTriangle(a,c,bb); b.addTriangle(bb,c,d);
        }
        // Skirt: a strip hanging from the border hides cracks against coarser or finer neighbours.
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

    void scatter(Tile& t) {
        const float area=kTile*kTile/10000.f;
        t.veg=vegetation ? std::clamp(vegetation((float(t.cx)+.5f)*kTile,(float(t.cz)+.5f)*kTile),0.f,1.f) : 1.f;
        for (int layer=0;layer<int(trees_.size());++layer) {
            std::uint64_t h=living::detail::mix(living::detail::key(t.cx,t.cz)*977+std::uint64_t(layer));
            const int n=int(trees_[std::size_t(layer)].perHa*area);
            for (int i=0;i<n;++i) {
                h=living::detail::mix(h+0x9e3779b97f4a7c15ULL);
                const float x=(float(t.cx)+living::detail::unit(h))*kTile, z=(float(t.cz)+living::detail::unit(living::detail::mix(h^0xabcdef)))*kTile;
                // Groves: thin trees out where a low-frequency hash says meadow.
                const auto g=living::detail::mix(living::detail::key(int(std::floor(x/24)),int(std::floor(z/24)))^0x51);
                if (living::detail::unit(g)<.45f) continue;
                // Eaten down: the same trees go first and come back first (a stable hash per tree).
                if (living::detail::unit(living::detail::mix(h^0x76656765ULL))>=t.veg) continue;
                const float y=ground_.height(x,z);
                if (y<ground_.sea+.8f) continue;
                t.trees.push_back({x,y,z,6.283f*living::detail::unit(living::detail::mix(h^7)),.75f+.5f*living::detail::unit(living::detail::mix(h^13)),layer,int(living::detail::mix(h^17)%kVariants)});
            }
        }
        t.scattered=true;
    }

    Spec spec_;
    living::Ground ground_;
    float3 grass_, dry_, sand_, rock_;
    std::unordered_map<std::uint64_t,Tile> tiles_;
    std::vector<Tree> trees_;
    float tallest_=0;   // highest tree top above its root (largest scale), for tile bounds
    I built_=0;
};

} // namespace aiverse::genesis::scene::crowd
