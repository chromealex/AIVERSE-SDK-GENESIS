// Procedural models of the spacecraft left on the Moon.
// GPU-TWIN: exempt — one-time cosmetic mesh authoring, no simulation.
//
// Each model is an illustration built from boxes, cylinders and spheres at
// the published overall dimensions (metres). Y is up, +Z is the front, the
// origin is the ground contact. Detail below about 5 cm is omitted.
#pragma once
#include "engine/render/Renderer3D.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace lunar::craft {
namespace r=aiverse::render;

enum class Kind : uint8_t {
    Lm,Lrv,Alsep,Pse,Lrrr,Sep,Lunokhod,Surveyor,LunaReturn,LunaRover,
    ChangeLander,ChangeReturn,Yutu,Vikram,Slim,NovaC,BlueGhost,Count
};
inline bool parse(std::string_view s,Kind& k) {
    constexpr std::array<std::string_view,size_t(Kind::Count)> names{
        "lm","lrv","alsep","pse","lrrr","sep","lunokhod","surveyor","luna_return","luna_rover",
        "change_lander","change_return","yutu","vikram","slim","nova_c","blue_ghost"};
    for (size_t i=0;i<names.size();++i) if (names[i]==s) { k=Kind(i); return true; }
    return false;
}

// Surface finishes. Kapton foil is a warm, glossy metal; the rest are
// rough paints and anodised aluminium.
enum Finish : int { Foil,Silver,White,Dark,Cells,Grey,Black,Finishes };

class Builder {
    struct Part { std::vector<r::ModelVertex> v; std::vector<uint32_t> i; };
    std::array<Part,Finishes> parts;
    r::mat4 frame{};
public:
    // Every primitive added below is transformed by the current frame.
    void place(const r::mat4& m) { frame=m; }
    void reset() { frame={}; }
    void quad(Finish f,r::float3 a,r::float3 b,r::float3 c,r::float3 d) {
        a=frame.transformPoint(a); b=frame.transformPoint(b);
        c=frame.transformPoint(c); d=frame.transformPoint(d);
        const auto n=r::normalize(r::cross(b-a,d-a));
        const auto t=r::normalize(b-a);
        auto& p=parts[f];
        const auto k=uint32_t(p.v.size());
        for (const auto& q:{a,b,c,d}) {
            r::ModelVertex v;
            v.pos=q; v.nrm=n; v.tangent={t.x,t.y,t.z,1};
            v.uv={q.x,q.z};
            p.v.push_back(v);
        }
        p.i.insert(p.i.end(),{k,k+1,k+2,k,k+2,k+3});
    }
    void tri(Finish f,r::float3 a,r::float3 b,r::float3 c) {
        a=frame.transformPoint(a); b=frame.transformPoint(b); c=frame.transformPoint(c);
        const auto n=r::normalize(r::cross(b-a,c-a));
        const auto t=r::normalize(b-a);
        auto& p=parts[f];
        const auto k=uint32_t(p.v.size());
        for (const auto& q:{a,b,c}) {
            r::ModelVertex v;
            v.pos=q; v.nrm=n; v.tangent={t.x,t.y,t.z,1};
            v.uv={q.x,q.z};
            p.v.push_back(v);
        }
        p.i.insert(p.i.end(),{k,k+1,k+2});
    }
    // Axis-aligned box in the current frame: centre and half extents.
    void box(Finish f,r::float3 c,r::float3 h) {
        const r::float3 p[8]={{c.x-h.x,c.y-h.y,c.z-h.z},{c.x+h.x,c.y-h.y,c.z-h.z},{c.x+h.x,c.y+h.y,c.z-h.z},{c.x-h.x,c.y+h.y,c.z-h.z},
                              {c.x-h.x,c.y-h.y,c.z+h.z},{c.x+h.x,c.y-h.y,c.z+h.z},{c.x+h.x,c.y+h.y,c.z+h.z},{c.x-h.x,c.y+h.y,c.z+h.z}};
        quad(f,p[0],p[3],p[2],p[1]); quad(f,p[4],p[5],p[6],p[7]);
        quad(f,p[0],p[4],p[7],p[3]); quad(f,p[1],p[2],p[6],p[5]);
        quad(f,p[3],p[7],p[6],p[2]); quad(f,p[0],p[1],p[5],p[4]);
    }
    // Frustum between two points with radii ra and rb; n sides, optional caps.
    void tube(Finish f,r::float3 a,r::float3 b,float ra,float rb,int n=12,bool caps=true,float phase=0) {
        const auto axis=r::normalize(b-a);
        const r::float3 ref=std::abs(axis.y)<.9f ? r::float3{0,1,0} : r::float3{1,0,0};
        const auto u=r::normalize(r::cross(axis,ref)),w=r::cross(axis,u);
        auto ring=[&](r::float3 c,float rad,int i) {
            const float t=phase+6.2831853f*float(i)/n;
            return c+u*(rad*std::cos(t))+w*(rad*std::sin(t));
        };
        for (int i=0;i<n;++i) {
            const auto p0=ring(a,ra,i),p1=ring(a,ra,i+1),q0=ring(b,rb,i),q1=ring(b,rb,i+1);
            quad(f,p0,p1,q1,q0);
            if (caps) {
                if (ra>0) tri(f,a,p1,p0);
                if (rb>0) tri(f,b,q0,q1);
            }
        }
    }
    void rod(Finish f,r::float3 a,r::float3 b,float radius) { tube(f,a,b,radius,radius,6,false); }
    void disc(Finish f,r::float3 c,float radius,float h,int n=16) { tube(f,c,c+r::float3{0,h,0},radius,radius,n); }
    void ball(Finish f,r::float3 c,float radius,int n=12) {
        for (int j=0;j<n/2;++j) for (int i=0;i<n;++i) {
            auto at=[&](int a,int b) {
                const float t=6.2831853f*a/n,p=3.14159265f*b/(n/2)-1.5707963f;
                return c+r::float3{radius*std::cos(p)*std::cos(t),radius*std::sin(p),radius*std::cos(p)*std::sin(t)};
            };
            quad(Finish(f),at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j));
        }
    }
    // Landing leg from a body hinge to a footpad on the ground.
    void leg(Finish f,r::float3 hinge,r::float3 knee,r::float3 pad,float padRadius,float strut=.06f) {
        rod(f,hinge,pad+r::float3{0,.12f,0},strut);
        rod(f,knee,pad+r::float3{0,.30f,0},strut*.7f);
        disc(Silver,{pad.x,0,pad.z},padRadius,.10f);
    }
    std::unique_ptr<r::Model> finish(const char* name) {
        auto m=std::make_unique<r::Model>();
        m->path=name;
        m->batching.autoLod=false;
        m->meshes.emplace_back();
        const r::float4 colour[Finishes]={{.80f,.55f,.18f,1},{.62f,.62f,.63f,1},{.78f,.78f,.76f,1},
                                          {.10f,.10f,.11f,1},{.04f,.05f,.09f,1},{.36f,.36f,.37f,1},{.03f,.03f,.03f,1}};
        const float metal[Finishes]={.85f,.75f,0,0,.3f,.3f,0};
        const float rough[Finishes]={.33f,.38f,.62f,.7f,.25f,.55f,.85f};
        for (int f=0;f<Finishes;++f) {
            if (parts[f].i.empty()) continue;
            r::Material mat;
            mat.name=name;
            mat.baseColor=colour[f];
            mat.metallic=metal[f];
            mat.roughness=rough[f];
            mat.doubleSided=true;
            r::Primitive prim;
            prim.material=int(m->materials.size());
            prim.firstVertex=uint32_t(m->vertices.size());
            prim.firstIndex=uint32_t(m->indices.size());
            for (auto i:parts[f].i) m->indices.push_back(i+prim.firstVertex);
            m->vertices.insert(m->vertices.end(),parts[f].v.begin(),parts[f].v.end());
            prim.vertexCount=uint32_t(parts[f].v.size());
            prim.indexCount=uint32_t(parts[f].i.size());
            m->materials.push_back(mat);
            m->meshes[0].primitives.push_back(prim);
        }
        m->nodes.emplace_back().mesh=0;
        m->finalize();
        return m;
    }
};

namespace detail {
inline r::float3 polar(float radius,float angle,float y) {
    return {radius*std::sin(angle),y,radius*std::cos(angle)};
}
// Apollo LM descent stage: 4.2 m octagonal body, legs on the four faces,
// footpads 9.4 m apart, ladder and porch on the front (+Z) leg.
inline void lm(Builder& b) {
    b.tube(Foil,{0,.95f,0},{0,2.60f,0},2.27f,2.27f,8,true,.3927f);
    b.box(Grey,{0,2.64f,0},{1.5f,.04f,1.5f});
    b.tube(Dark,{0,.95f,0},{0,.35f,0},.25f,.74f,16,false);
    for (int i=0;i<4;++i) {
        const float a=1.5707963f*i;
        b.leg(Silver,polar(2.1f,a,2.3f),polar(2.0f,a,1.0f),polar(4.7f,a,0),.47f,.08f);
    }
    for (int k=0;k<9;++k) {
        const float t=k/9.f;
        const auto c=polar(2.3f+2.2f*t,0,2.3f-1.9f*t);
        b.box(Silver,c,{.35f,.02f,.03f});
    }
    b.box(Silver,{0,2.62f,2.45f},{.45f,.03f,.25f});
    b.box(White,{1.3f,1.6f,2.2f},{.35f,.35f,.06f});   // MESA stowage
}
// Lunar Roving Vehicle: 3.1 m long, 1.83 m track, 0.81 m wire wheels.
inline void lrv(Builder& b) {
    b.box(Silver,{0,.48f,0},{.60f,.06f,1.30f});
    for (int i=0;i<4;++i) {
        const float x=(i&1) ? .915f : -.915f,z=(i&2) ? 1.15f : -1.15f;
        b.tube(Grey,{x-.115f,.41f,z},{x+.115f,.41f,z},.41f,.41f,16);
        b.box(Grey,{x,.86f,z},{.15f,.02f,.48f});
    }
    for (float z:{-.25f,.35f}) for (float x:{-.35f,.35f}) {
        b.box(Grey,{x,.62f,z},{.22f,.04f,.22f});
        b.box(Grey,{x,.86f,z-.22f},{.22f,.22f,.03f});
    }
    b.rod(Silver,{0,.55f,.85f},{0,1.05f,.95f},.03f);
    b.box(Dark,{0,1.08f,.95f},{.25f,.12f,.08f});
    b.rod(Silver,{.25f,.55f,1.15f},{.25f,1.55f,1.15f},.025f);
    b.tube(Silver,{.25f,1.55f,1.15f},{.25f,1.75f,1.3f},.48f,.05f,16);
    b.box(Dark,{-.25f,1.05f,1.25f},{.12f,.10f,.15f});
}
// Apollo surface experiments.
inline void alsep(Builder& b) {
    b.box(Silver,{0,.22f,0},{.35f,.15f,.22f});
    b.box(White,{0,.55f,0},{.40f,.01f,.30f});
    for (float x:{-.35f,.35f}) b.rod(Silver,{x,.37f,0},{x,.55f,0},.015f);
    b.rod(Silver,{.2f,.37f,.1f},{.2f,1.2f,.1f},.02f);
    b.tube(Silver,{.2f,1.2f,.1f},{.2f,1.25f,.18f},.06f,.02f,8);
}
inline void pse(Builder& b) {
    b.disc(Silver,{0,0,0},.75f,.01f,20);
    b.tube(Foil,{0,0,0},{0,.38f,0},.23f,.20f,16);
}
inline void lrrr(Builder& b) {
    b.box(Silver,{0,.15f,0},{.05f,.15f,.05f});
    b.place(r::mat4::translate({0,.40f,0})*r::mat4::rotateX(.35f));
    b.box(Grey,{0,0,0},{.23f,.03f,.23f});
    for (int i=0;i<5;++i) for (int j=0;j<5;++j)
        b.box(Black,{-.18f+.09f*i,.032f,-.18f+.09f*j},{.035f,.003f,.035f});
    b.reset();
}
inline void sep(Builder& b) {
    b.box(White,{0,.2f,0},{.25f,.2f,.20f});
    b.box(Cells,{0,.42f,0},{.30f,.01f,.24f});
}
// Lunokhod: 2.2 m tub on eight 0.51 m wheels, lid open as a solar panel.
inline void lunokhod(Builder& b) {
    b.tube(Silver,{0,.52f,0},{0,1.20f,0},.72f,.95f,16,true);
    b.box(Silver,{0,.45f,0},{.62f,.10f,1.0f});
    for (float x:{-.80f,.80f}) for (float z:{-.95f,-.32f,.32f,.95f})
        b.tube(Grey,{x-.10f,.255f,z},{x+.10f,.255f,z},.255f,.255f,12);
    b.place(r::mat4::translate({0,1.22f,-.95f})*r::mat4::rotateX(-1.05f));
    b.box(Grey,{0,0,.95f},{.95f,.02f,.95f});
    b.box(Cells,{0,.025f,.95f},{.90f,.005f,.90f});
    b.reset();
    b.box(Dark,{-.25f,.95f,1.0f},{.08f,.08f,.10f});
    b.box(Dark,{.25f,.95f,1.0f},{.08f,.08f,.10f});
    b.box(Silver,{0,.85f,1.05f},{.18f,.06f,.04f});   // retroreflector
    b.rod(Silver,{.5f,1.2f,.5f},{.5f,1.9f,.5f},.012f);
    b.tube(Silver,{-.5f,1.2f,.6f},{-.5f,1.55f,.75f},.03f,.22f,12,false);
    b.ball(Silver,{0,1.0f,-1.05f},.12f,8);
}
// Luna descent stage: four spherical tanks under a deck, four legs.
inline void lunaStage(Builder& b) {
    for (int i=0;i<4;++i) b.ball(Silver,polar(.75f,.7854f+1.5707963f*i,.95f),.48f,12);
    b.box(Grey,{0,1.45f,0},{1.05f,.06f,1.05f});
    b.tube(Dark,{0,.9f,0},{0,.45f,0},.12f,.30f,12,false);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        b.leg(Silver,polar(1.25f,a,1.4f),polar(1.0f,a,.8f),polar(2.2f,a,0),.32f,.05f);
    }
}
inline void lunaRover(Builder& b) {
    lunaStage(b);
    for (float side:{1.f,-1.f}) for (float x:{-.55f,.55f})
        b.rod(Silver,{x,1.48f,side*1.05f},{x,.03f,side*3.0f},.04f);
}
inline void lunaReturn(Builder& b) {
    lunaStage(b);
    b.tube(White,{0,1.5f,0},{0,2.2f,0},.55f,.55f,10);
    b.rod(Silver,{.9f,1.5f,.9f},{1.8f,.4f,1.9f},.03f);   // sample arm
    b.tube(Silver,{-.6f,1.5f,-.6f},{-.6f,2.6f,-.6f},.02f,.02f,6,false);
}
// Surveyor: 3 m triangular frame with a mast, legs 4.3 m apart.
inline void surveyor(Builder& b) {
    for (int i=0;i<3;++i) {
        const float a=2.0943951f*i,c=a+2.0943951f;
        b.rod(Silver,polar(.95f,a,.85f),polar(.95f,c,.85f),.035f);
        b.leg(Silver,polar(.95f,a,.85f),polar(.55f,a,1.3f),polar(2.15f,a,0),.30f,.05f);
        b.rod(Silver,polar(.95f,a,.85f),{0,3.0f,0},.025f);
    }
    b.rod(Silver,{0,.6f,0},{0,3.3f,0},.04f);
    b.box(White,{.55f,1.05f,-.2f},{.28f,.20f,.22f});
    b.box(White,{-.45f,1.05f,.35f},{.22f,.20f,.22f});
    b.place(r::mat4::translate({0,3.3f,0})*r::mat4::rotateX(.6f));
    b.box(Cells,{0,0,.45f},{.43f,.02f,.43f});
    b.box(Silver,{0,0,-.4f},{.30f,.02f,.30f});
    b.reset();
    b.box(White,{0,1.0f,.75f},{.12f,.18f,.12f});   // TV camera
}
// Chang'e: 2.5 m octagonal gold body on four legs, two solar wings.
inline void changeStage(Builder& b) {
    b.tube(Foil,{0,.9f,0},{0,2.1f,0},1.4f,1.4f,8,true,.3927f);
    b.tube(Dark,{0,.9f,0},{0,.35f,0},.2f,.45f,12,false);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        b.leg(Silver,polar(1.3f,a,1.9f),polar(1.25f,a,1.0f),polar(2.6f,a,0),.40f,.07f);
    }
}
inline void changeLander(Builder& b) {
    changeStage(b);
    for (float s:{-1.f,1.f}) {
        b.box(Cells,{s*1.55f,2.75f,0},{.02f,.70f,.95f});
        b.rod(Silver,{s*1.3f,2.0f,0},{s*1.55f,2.1f,0},.03f);
    }
    b.rod(Silver,{0,2.1f,-.6f},{0,3.2f,-.6f},.04f);
    b.box(White,{0,3.3f,-.6f},{.25f,.12f,.12f});
    for (float x:{-.5f,.5f}) b.rod(Silver,{x,2.0f,1.35f},{x,.03f,3.2f},.035f);   // rover ramp
}
inline void changeReturn(Builder& b) {
    changeStage(b);
    for (float s:{-1.f,1.f}) b.box(Cells,{s*2.3f,2.0f,0},{.85f,.02f,.75f});
    b.tube(Silver,{0,2.1f,0},{0,2.5f,0},.9f,.7f,8,true,.3927f);
    b.rod(Silver,{.9f,2.1f,.8f},{1.5f,2.9f,1.3f},.03f);
    b.box(White,{1.5f,3.0f,1.3f},{.02f,.30f,.45f});   // flag panel
}
// Yutu: 1.5 x 1 m gold body on six 0.3 m wheels with a camera mast.
inline void yutu(Builder& b) {
    b.box(Foil,{0,.62f,0},{.50f,.25f,.75f});
    for (float x:{-.58f,.58f}) for (float z:{-.55f,0.f,.55f})
        b.tube(Silver,{x-.07f,.15f,z},{x+.07f,.15f,z},.15f,.15f,12);
    for (float s:{-1.f,1.f}) {
        b.place(r::mat4::translate({s*.5f,.88f,0})*r::mat4::rotateZ(s*.35f));
        b.box(Cells,{s*.45f,0,0},{.45f,.01f,.70f});
        b.reset();
    }
    b.rod(Silver,{0,.87f,.6f},{0,1.45f,.6f},.03f);
    b.box(White,{0,1.5f,.6f},{.22f,.07f,.08f});
}
inline void vikram(Builder& b) {
    b.box(Foil,{0,1.45f,0},{1.0f,.6f,1.0f});
    b.box(Cells,{0,1.45f,1.02f},{.85f,.5f,.01f});
    b.tube(Dark,{0,.85f,0},{0,.45f,0},.15f,.3f,12,false);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        b.leg(Silver,polar(1.25f,a,1.2f),polar(1.2f,a,.9f),polar(1.95f,a,0),.30f,.06f);
    }
}
// SLIM: 2.4 m tall box with five small landing feet.
inline void slim(Builder& b) {
    b.box(Foil,{0,1.2f,0},{.85f,1.2f,.80f});
    b.box(Cells,{0,2.42f,0},{.80f,.02f,.75f});
    b.tube(Dark,{0,0,0},{0,.25f,0},.35f,.15f,12,false);
}
// Nova-C: 4 m tall hexagonal body on six legs.
inline void novaC(Builder& b) {
    b.tube(Foil,{0,1.0f,0},{0,4.1f,0},1.55f,1.55f,6,true);
    b.tube(Cells,{0,3.0f,0},{0,4.0f,0},1.57f,1.57f,6,false);
    b.tube(Dark,{0,1.0f,0},{0,.5f,0},.25f,.45f,12,false);
    for (int i=0;i<6;++i) {
        const float a=1.0471976f*i;
        b.leg(Silver,polar(1.4f,a,1.5f),polar(1.4f,a,1.05f),polar(2.4f,a,0),.25f,.05f);
    }
}
inline void blueGhost(Builder& b) {
    b.tube(Foil,{0,.6f,0},{0,1.8f,0},1.75f,1.6f,8,true,.3927f);
    b.tube(Cells,{0,1.82f,0},{0,1.86f,0},1.6f,1.6f,8,true,.3927f);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        b.leg(Silver,polar(1.6f,a,1.2f),polar(1.6f,a,.7f),polar(2.3f,a,0),.30f,.06f);
    }
}
} // namespace detail

inline std::unique_ptr<r::Model> build(Kind k) {
    Builder b;
    using namespace detail;
    switch (k) {
        case Kind::Lm: lm(b); break;
        case Kind::Lrv: lrv(b); break;
        case Kind::Alsep: alsep(b); break;
        case Kind::Pse: pse(b); break;
        case Kind::Lrrr: lrrr(b); break;
        case Kind::Sep: sep(b); break;
        case Kind::Lunokhod: lunokhod(b); break;
        case Kind::Surveyor: surveyor(b); break;
        case Kind::LunaReturn: lunaReturn(b); break;
        case Kind::LunaRover: lunaRover(b); break;
        case Kind::ChangeLander: changeLander(b); break;
        case Kind::ChangeReturn: changeReturn(b); break;
        case Kind::Yutu: yutu(b); break;
        case Kind::Vikram: vikram(b); break;
        case Kind::Slim: slim(b); break;
        case Kind::NovaC: novaC(b); break;
        case Kind::BlueGhost: blueGhost(b); break;
        case Kind::Count: return nullptr;
    }
    return b.finish("genesis/lunar/craft");
}
} // namespace lunar::craft
