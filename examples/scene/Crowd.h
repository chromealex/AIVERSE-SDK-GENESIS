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
// Limitations: primitive bodies, no skinning; the skinned GLB bodies of the bake cache are the
// next step (index-only LODs + bakeAnimations). Plants are a trunk and a crown, no grass.
#pragma once
#include "Critters.h"
#include "Herd.h"
#include "Living.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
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

// ------------------------------------------------------------------ drawing animals

struct DrawStats { I submitted=0; std::array<I,4> lod{}; double us=0; };

class Painter {
public:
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
    void release(gfx::Device& dev) { for (auto& b:bodies_) releaseBody(dev,b); bodies_.clear(); coats_.clear(); }

    DrawStats draw(render::Renderer3D& r,const std::vector<living::Instance>& all,const std::vector<living::Species>& species) {
        const auto t0=std::chrono::steady_clock::now();
        DrawStats st;
        poses_.resize(std::max(poses_.size(),all.size()));
        std::size_t used=0;
        for (const auto& in:all) {
            if (in.species>=bodies_.size()) continue;
            const auto& b=bodies_[in.species];
            const auto& sp=species[in.species];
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

private:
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
};

// ------------------------------------------------------------------ terrain tiles and trees

class Land {
public:
    static constexpr float kTile=128.f;
    float viewM=900.f;
    int buildPerFrame=6;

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
    void buildTrees(gfx::Device& dev) {
        for (const auto& p:spec_.plants) {
            if (p.layer!="canopy" && p.layer!="shrub") continue;
            const float h=std::max(float(p.heightMm)*.001f,.5f), crown=std::max(float(p.crownMm)*.001f,h*.3f);
            const float stem=std::max(float(p.stemMm)*.001f,.03f);
            render::MeshBuilder b;
            b.color(rgbOf(shown(p.stemColor))).cylinder({0,-.2f,0},stem*.5f,h*.6f+.2f,8,true,stem*.35f);
            const float3 leaf=shown(p.leafColor,.95f);
            b.color(rgbOf(leaf)).transform(mat4::translate({0,h*.62f,0})*mat4::scale({crown*.5f,std::max(h*.42f,crown*.35f),crown*.5f})).sphere({0,0,0},1,8,12);
            b.color(rgbOf(leaf*.85f)).transform(mat4::translate({crown*.18f,h*.8f,-crown*.1f})*mat4::scale({crown*.32f,h*.25f,crown*.32f})).sphere({0,0,0},1,7,10);
            render::Material mat; mat.roughness=.9f;
            Tree t;
            t.model=upload(dev,render::modelFromParts("tree-"+p.layer,{{"tree",&b,mat,{}}}));
            t.perHa=std::clamp(float(p.coverPermille)/1000.f*10000.f/std::max(crown*crown*3.f,1.f),0.f,p.layer=="canopy" ? 120.f : 260.f);
            t.height=h;
            trees_.push_back(std::move(t));
        }
    }

    void release(gfx::Device& dev) {
        for (auto& [k,t]:tiles_) releaseMesh(dev,t.mesh);
        tiles_.clear();
        for (auto& t:trees_) if (t.model) render::releaseModel(dev,*t.model);
        trees_.clear();
    }

    // Keep tiles around (x, z) at the spacing their distance asks for, a few rebuilt per frame.
    void update(gfx::Device& dev,float x,float z) {
        const int span=int(std::ceil(viewM/kTile));
        const int cx0=int(std::floor(x/kTile)), cz0=int(std::floor(z/kTile));
        std::vector<std::tuple<float,int,int,int>> want;
        for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
            const int cx=cx0+dx, cz=cz0+dz;
            const float d=std::hypot((cx+.5f)*kTile-x,(cz+.5f)*kTile-z);
            if (d>viewM+kTile) continue;
            const int step=d<220 ? 1 : d<420 ? 2 : d<650 ? 4 : 8;
            auto it=tiles_.find(living::detail::key(cx,cz));
            if (it==tiles_.end() || it->second.step!=step) want.push_back({d,cx,cz,step});
        }
        std::sort(want.begin(),want.end());
        for (std::size_t i=0;i<want.size() && int(i)<buildPerFrame;++i) {
            auto [d,cx,cz,step]=want[i];
            auto& t=tiles_[living::detail::key(cx,cz)];
            releaseMesh(dev,t.mesh);
            t.mesh=tileMesh(dev,cx,cz,step);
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

    I draw(render::Renderer3D& r,float x,float z,float treeM,float3 eye) {
        I trees=0;
        for (auto& [k,t]:tiles_) {
            r.drawMesh(t.mesh,{},{1,1,1,1},render::kDrawStatic);
            const float d=std::hypot((t.cx+.5f)*kTile-x,(t.cz+.5f)*kTile-z);
            if (d>treeM) continue;
            for (const auto& p:t.trees) {
                // Cut away trees the camera would sit inside.
                const float reach=trees_[std::size_t(p.layer)].height*p.scale;
                if (std::hypot(p.x-eye.x,p.z-eye.z)<reach*.6f && eye.y<p.y+reach*1.1f) continue;
                render::ModelDraw m;
                m.model=trees_[std::size_t(p.layer)].model.get();
                m.world=mat4::translate({p.x,p.y,p.z})*mat4::rotateY(p.yaw)*mat4::scale({p.scale,p.scale,p.scale});
                m.flags=d>250 ? render::kDrawNoCastShadow : 0;
                r.drawModel(m);
                ++trees;
            }
        }
        return trees;
    }
    std::size_t tiles() const { return tiles_.size(); }
    I built() const { return built_; }

private:
    struct Placed { float x, y, z, yaw, scale; int layer; };
    struct Tile { render::Mesh mesh; int step=0, cx=0, cz=0; std::vector<Placed> trees; bool scattered=false; };
    struct Tree { std::unique_ptr<render::Model> model; float perHa=0, height=1; };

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

    render::Mesh tileMesh(gfx::Device& dev,int cx,int cz,int step) {
        const int n=int(kTile)/step;
        const float x0=float(cx)*kTile, z0=float(cz)*kTile, st=float(step);
        std::vector<float> ys(std::size_t((n+3)*(n+3)));
        auto at=[&](int i,int j) -> float& { return ys[std::size_t((j+1)*(n+3)+(i+1))]; };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) at(i,j)=ground_.height(x0+float(i)*st,z0+float(j)*st);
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
        for (int layer=0;layer<int(trees_.size());++layer) {
            std::uint64_t h=living::detail::mix(living::detail::key(t.cx,t.cz)*977+std::uint64_t(layer));
            const int n=int(trees_[std::size_t(layer)].perHa*area);
            for (int i=0;i<n;++i) {
                h=living::detail::mix(h+0x9e3779b97f4a7c15ULL);
                const float x=(float(t.cx)+living::detail::unit(h))*kTile, z=(float(t.cz)+living::detail::unit(living::detail::mix(h^0xabcdef)))*kTile;
                // Groves: thin trees out where a low-frequency hash says meadow.
                const auto g=living::detail::mix(living::detail::key(int(std::floor(x/24)),int(std::floor(z/24)))^0x51);
                if (living::detail::unit(g)<.45f) continue;
                const float y=ground_.height(x,z);
                if (y<ground_.sea+.8f) continue;
                t.trees.push_back({x,y,z,6.283f*living::detail::unit(living::detail::mix(h^7)),.75f+.5f*living::detail::unit(living::detail::mix(h^13)),layer});
            }
        }
        t.scattered=true;
    }

    Spec spec_;
    living::Ground ground_;
    float3 grass_, dry_, sand_, rock_;
    std::unordered_map<std::uint64_t,Tile> tiles_;
    std::vector<Tree> trees_;
    I built_=0;
};

} // namespace aiverse::genesis::scene::crowd
