// Procedural models of the spacecraft left on the Moon.
// GPU-TWIN: exempt — one-time cosmetic mesh authoring, no simulation.
//
// Each model is built from boxes, tubes, rings, dishes and rods at the
// published dimensions (metres): wheels with spokes and treads, landing legs
// with shock absorbers and secondary struts, solar arrays with their string
// gaps, antennas, nozzles and cameras. Y is up, +Z is the front, the origin is
// the ground contact. Detail below about 1 cm is omitted.
#pragma once
#include "CraftTextures.h"
#include "LanderFoil.h"
#include "engine/render/Renderer3D.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace lunar::craft {
namespace r=aiverse::render;

enum class Kind : uint8_t {
    Lm,Lrv,Alsep,Pse,Lrrr,Sep,Lunokhod,Surveyor,LunaReturn,LunaRover,
    ChangeLander,ChangeReturn,Yutu,Vikram,Slim,NovaC,BlueGhost,Pragyan,Count
};
inline bool parse(std::string_view s,Kind& k) {
    constexpr std::array<std::string_view,size_t(Kind::Count)> names{
        "lm","lrv","alsep","pse","lrrr","sep","lunokhod","surveyor","luna_return","luna_rover",
        "change_lander","change_return","yutu","vikram","slim","nova_c","blue_ghost","pragyan"};
    for (size_t i=0;i<names.size();++i) if (names[i]==s) { k=Kind(i); return true; }
    return false;
}

// Surface finishes. Kapton foil is a warm, glossy metal; the rest are
// rough paints and anodised aluminium.
enum Finish : int { Foil,Silver,White,Dark,Cells,Grey,Black,Mylar,Finishes };

class Builder {
    struct Part { std::vector<r::ModelVertex> v; std::vector<uint32_t> i; };
    std::array<Part,Finishes> parts;
    r::mat4 frame{};
    // Triplanar chart: each face maps the two axes across its dominant normal
    // axis, one tile per tex::tileMetres.
public:
    static auto project(r::float3 q,r::float3 n) {
        const float ax=std::abs(n.x),ay=std::abs(n.y),az=std::abs(n.z);
        constexpr float k=1.f/tex::tileMetres;
        struct UV { float x,y; };
        return ay>=ax && ay>=az ? UV{q.x*k,q.z*k} : ax>=az ? UV{q.z*k,q.y*k} : UV{q.x*k,q.y*k};
    }
    // Tangent along increasing projected U, with the V orientation in w.
    static r::float4 chartTangent(r::float3 face,r::float3 normal,int turns=0) {
        const float ax=std::abs(face.x),ay=std::abs(face.y),az=std::abs(face.z);
        const r::float3 x{1,0,0},y{0,1,0},z{0,0,1};
        const bool horizontal=ay>=ax && ay>=az;
        auto u=horizontal || ax<az ? x : z;
        auto v=horizontal ? z : y;
        for (int q=0;q<turns;++q) { auto old=u; u=v*(-1.f); v=old; }
        auto t=r::cross(v,normal);
        auto dot=[](r::float3 a,r::float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;};
        if (dot(t,t)<1e-10f) t=r::cross(v,face);
        const float sign=dot(t,u)<0 ? -1.f : 1.f;
        t=r::normalize(t)*sign;
        return {t.x,t.y,t.z,sign};
    }
    static r::float4 tint(int finish) {
        if (finish==Foil) return {1.f,.50f,.065f,1};
        if (finish==Mylar) return {.90f,.92f,.98f,1};
        return {1,1,1,1};
    }
    // Every primitive added below is transformed by the current frame.
    void place(const r::mat4& m) { frame=m; }
    void reset() { frame={}; }
    void quad(Finish f,r::float3 a,r::float3 b,r::float3 c,r::float3 d) {
        a=frame.transformPoint(a); b=frame.transformPoint(b);
        c=frame.transformPoint(c); d=frame.transformPoint(d);
        const auto n=r::normalize(r::cross(b-a,d-a));
        const auto t=chartTangent(n,n);
        auto& p=parts[f];
        const auto k=uint32_t(p.v.size());
        for (const auto& q:{a,b,c,d}) {
            r::ModelVertex v;
            v.pos=q; v.nrm=n; v.tangent=t;
            { const auto c=project(q,n); v.uv={c.x,c.y}; }
            p.v.push_back(v);
        }
        p.i.insert(p.i.end(),{k,k+1,k+2,k,k+2,k+3});
    }
    void tri(Finish f,r::float3 a,r::float3 b,r::float3 c) {
        a=frame.transformPoint(a); b=frame.transformPoint(b); c=frame.transformPoint(c);
        const auto n=r::normalize(r::cross(b-a,c-a));
        const auto t=chartTangent(n,n);
        auto& p=parts[f];
        const auto k=uint32_t(p.v.size());
        for (const auto& q:{a,b,c}) {
            r::ModelVertex v;
            v.pos=q; v.nrm=n; v.tangent=t;
            { const auto c=project(q,n); v.uv={c.x,c.y}; }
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
            if (ra==0) tri(f,a,q1,q0);
            else if (rb==0) tri(f,p0,p1,b);
            else {
                quad(f,p0,p1,q1,q0);
                if(n==64 && f==Silver && axis.y>.999f) {
                    auto& verts=parts[f].v;
                    for(int j=0;j<4;j++) {
                        const int k=i+(j==1||j==2);
                        auto& v=verts[verts.size()-4+j];
                        const auto radial=ring({},1,k);
                        v.nrm=r::normalize(radial-axis*((rb-ra)/r::length(b-a)));
                        const auto t=r::cross(axis,radial);
                        v.tangent={t.x,t.y,t.z,1};
                        v.uv={4.f*k/n,j>=2?r::length(b-a):0.f};
                    }
                }
            }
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
            if (j==0) tri(f,c-r::float3{0,radius,0},at(i,j+1),at(i+1,j+1));
            else if (j+1==n/2) tri(f,at(i,j),c+r::float3{0,radius,0},at(i+1,j));
            else quad(f,at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j));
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
        append(*m,name);
        m->nodes.emplace_back().mesh=0;
        m->finalize();
        return m;
    }
    void append(r::Model& model,const char* name) {
        auto* m=&model;
        for (int f=0;f<Finishes;++f) {
            if (parts[f].i.empty()) continue;
            r::Material mat;
            mat.name=name;
            mat.doubleSided=true;
            // Photographic-style PBR maps; they carry the albedo, relief and
            // the metal and roughness of the finish.
            mat.baseTex=int(m->images.size()); m->images.push_back(tex::shared(f,tex::Colour));
            mat.normalTex=int(m->images.size()); m->images.push_back(tex::shared(f,tex::Normal));
            mat.mrTex=int(m->images.size()); m->images.push_back(tex::shared(f,tex::MetalRough));
            mat.baseColor=tint(f);
            mat.metallic=1;
            mat.roughness=1;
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
    }
};

namespace detail { inline void descentHardware(Builder& b); }

// The NASA descent stage supplies three colour maps, but no surface
// response for the nozzle or the two decals. Keep those three UV charts
// and share the same finishes as the added fittings on every other part.
inline void texturize(r::Model& m) {
    struct Set { int base=-1,normal=-1,mr=-1; };
    std::array<Set,Finishes> sets;
    std::vector<bool> originalMaps;
    std::vector<int> finish;
    for (auto& mat:m.materials) {
        const auto c=mat.baseColor;
        const float luma=.3f*c.x+.59f*c.y+.11f*c.z;
        const bool imported=mat.baseTex>=0;
        originalMaps.push_back(imported);
        const bool decal=imported && m.images.at(mat.baseTex).width==900;
        const bool gold=mat.metallic>.5f && c.x>c.z*1.8f;
        const int f=decal || gold ? Foil : imported ? Grey :
                    mat.metallic>.5f || (luma>.40f && luma<.55f) ? Silver :
                    luma>=.55f ? White : luma<.10f ? Dark : Grey;
        finish.push_back(f);
        auto& set=sets[f];
        auto bind=[&](int& slot,tex::Map channel) {
            if (slot<0) {
                slot=int(m.images.size());
                m.images.push_back(tex::shared(f,channel));
            }
            return slot;
        };
        mat.normalTex=bind(set.normal,tex::Normal);
        mat.mrTex=bind(set.mr,tex::MetalRough);
        mat.metallic=mat.roughness=1;
        if (!imported) {
            mat.baseTex=bind(set.base,tex::Colour);
            mat.baseColor=gold && c.y<.45f ? r::float4{.91f,.35f,.036f,1} : Builder::tint(f);
        }
    }
    // Trim each rigid label to its printed bounds as in web_assets.py.
    // Leaving the ink opaque avoids an extra temporal reactive mask pass.
    for (auto& mesh:m.meshes) for (auto& prim:mesh.primitives) {
        if (prim.material<0 || size_t(prim.material)>=finish.size() ||
            !originalMaps[prim.material] || finish[prim.material]!=Foil || prim.indexCount!=6) continue;
        const auto& image=m.images.at(m.materials[prim.material].baseTex);
        const int w=image.width,h=image.height;
        if (image.rgba.size()!=size_t(w)*h*4) continue;
        int left=w,top=h,right=0,bottom=0;
        for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
            const auto* px=&image.rgba[4*(size_t(j)*w+i)];
            if (px[0]==196 && px[1]==135 && px[2]==14) continue;
            left=std::min(left,i-3); top=std::min(top,j-3);
            right=std::max(right,i+4); bottom=std::max(bottom,j+4);
        }
        if (left>=right || top>=bottom) continue;
        auto at=[&](int i)->r::ModelVertex& { return m.vertices.at(m.indices.at(prim.firstIndex+i)); };
        const auto a=at(0),b=at(1),c=at(2);
        const float u=b.uv.x-a.uv.x,v=b.uv.y-a.uv.y,s=c.uv.x-a.uv.x,t=c.uv.y-a.uv.y;
        const float det=u*t-v*s;
        if (std::abs(det)<1e-8f) continue;
        const auto du=((b.pos-a.pos)*t-(c.pos-a.pos)*v)*(1.f/det);
        const auto dv=((c.pos-a.pos)*u-(b.pos-a.pos)*s)*(1.f/det);
        for (int i=0;i<6;++i) {
            auto& x=at(i);
            x.uv.x=std::clamp(x.uv.x,float(left)/w,float(right)/w);
            x.uv.y=std::clamp(x.uv.y,float(top)/h,float(bottom)/h);
            x.pos=a.pos+du*(x.uv.x-a.uv.x)+dv*(x.uv.y-a.uv.y);
        }
    }
    const auto source=std::move(m.vertices);
    m.vertices.clear();
    m.vertices.reserve(source.size()*2);
    std::vector<uint32_t> last(source.size(),UINT32_MAX);
    // Keep primitives contiguous, copying each original vertex only once
    // unless a chart seam genuinely changes its UV or tangent.
    for (auto& mesh:m.meshes) for (auto& prim:mesh.primitives) {
        const uint32_t first=uint32_t(m.vertices.size());
        auto store=[&](uint32_t src,const r::ModelVertex& v) {
            auto& prev=last.at(src);
            if (prev>=first && prev<m.vertices.size()) {
                const auto& prior=m.vertices[prev];
                const auto a=prior.tangent,b=v.tangent;
                if (prior.uv.x==v.uv.x && prior.uv.y==v.uv.y &&
                    a.x==b.x && a.y==b.y && a.z==b.z && a.w==b.w) return prev;
            }
            prev=uint32_t(m.vertices.size());
            m.vertices.push_back(v);
            return prev;
        };
        if (prim.material<0 || size_t(prim.material)>=m.materials.size() || originalMaps[size_t(prim.material)]) {
            for (size_t i=0;i<prim.indexCount;++i) {
                auto& index=m.indices[prim.firstIndex+i];
                index=store(index,source.at(index));
            }
            prim.firstVertex=first;
            prim.vertexCount=uint32_t(m.vertices.size())-first;
            continue;
        }
        // Finer charts keep the paint wear and brushing legible on
        // narrow landing struts without increasing texture resolution.
        const float frequency=finish[prim.material]==Foil ? 1.f : 3.f;
        // Project with the face normal to keep foil off bevel seams.
        for (uint32_t i=0;i+2<prim.indexCount;i+=3) {
            const uint32_t id[3]={m.indices[prim.firstIndex+i],m.indices[prim.firstIndex+i+1],m.indices[prim.firstIndex+i+2]};
            const auto p0=source[id[0]].pos,p1=source[id[1]].pos,p2=source[id[2]].pos;
            auto face=r::cross(p1-p0,p2-p0);
            const float len=std::sqrt(face.x*face.x+face.y*face.y+face.z*face.z);
            if (len>1e-12f) face=face*(1.f/len); else face=source[id[0]].nrm;
            // Break the repetition: each ~1 m patch of the surface samples the
            // tile at its own offset and quarter-turn.
            const auto ctr=(p0+p1+p2)*(1.f/3.f);
            const int ax=std::abs(face.x)>=std::abs(face.y)&&std::abs(face.x)>=std::abs(face.z) ? 0 : std::abs(face.y)>=std::abs(face.z) ? 1 : 2;
            // Key: the flat face itself (rounded normal and plane distance), so the
            // triangles of one face agree and neighbouring faces differ.
            const auto q=[](float v,float k) { return uint32_t(int(std::lround(v*k))); };
            const float plane=ctr.x*face.x+ctr.y*face.y+ctr.z*face.z;
            uint32_t hh=q(face.x,8)*0x9E3779B1u^q(face.y,8)*0x85EBCA77u^q(face.z,8)*0xC2B2AE3Du^q(plane,6)*0x27D4EB2Fu^uint32_t(ax)*0x165667B1u;
            hh^=hh>>15; hh*=0x2C1B3C6Du; hh^=hh>>12; hh*=0x297A2D39u; hh^=hh>>15;
            const bool big=.5f*len>.03f;   // only flat panels are shifted; small curved facets keep one shared mapping
            const int quarter=big ? int(hh&3u) : 0;
            const float offU=big ? float((hh>>2)&1023u)/1024.f : 0.f,offV=big ? float((hh>>12)&1023u)/1024.f : 0.f;
            for (int k=0;k<3;++k) {
                auto vert=source[id[k]];
                const auto uv=Builder::project(vert.pos,face);
                float u=uv.x*frequency,w=uv.y*frequency;
                for (int q=0;q<quarter;++q) { const float t=u; u=-w; w=t; }
                vert.uv={u+offU,w+offV};
                if (len>1e-12f) vert.tangent=Builder::chartTangent(face,vert.nrm,quarter);
                m.indices[prim.firstIndex+i+uint32_t(k)]=store(id[k],vert);
            }
        }
        prim.firstVertex=first;
        prim.vertexCount=uint32_t(m.vertices.size())-first;
    }
    // The supplied NASA descent-stage bake has one Y-up mesh in metres.
    if (m.meshes.size()==1 && m.nodes.size()==1 && m.nodes.front().mesh==0) {
        pleatLander(m,tex::tileMetres);
        Builder hardware;
        detail::descentHardware(hardware);
        hardware.append(m,"LM descent hardware");
        m.finalize();
    }
}

namespace detail {
inline r::float3 polar(float radius,float angle,float y) {
    return {radius*std::sin(angle),y,radius*std::cos(angle)};
}
inline void basis(r::float3 axis,r::float3& u,r::float3& w) {
    const r::float3 ref=std::abs(axis.y)<.9f ? r::float3{0,1,0} : r::float3{1,0,0};
    u=r::normalize(r::cross(axis,ref)); w=r::cross(axis,u);
}
// Ring tube of major radius R and tube radius t around an axis.
inline void torus(Builder& b,Finish f,r::float3 c,r::float3 axis,float R,float t,int n=24,int m=6) {
    axis=r::normalize(axis);
    r::float3 u,w; basis(axis,u,w);
    auto at=[&](int i,int j) {
        const float a=6.2831853f*float(i)/n,p=6.2831853f*float(j)/m;
        const auto d=u*std::cos(a)+w*std::sin(a);
        return c+d*(R+t*std::cos(p))+axis*(t*std::sin(p));
    };
    for (int i=0;i<n;++i) for (int j=0;j<m;++j) b.quad(f,at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1));
}
// Paraboloid reflector opening along `axis` from its vertex `c`.
inline void dish(Builder& b,Finish f,r::float3 c,r::float3 axis,float radius,float depth,int n=16,int rings=4) {
    axis=r::normalize(axis);
    r::float3 u,w; basis(axis,u,w);
    auto at=[&](int i,int k) {
        const float a=6.2831853f*float(i)/n,s=float(k)/rings;
        return c+(u*std::cos(a)+w*std::sin(a))*(radius*s)+axis*(depth*s*s);
    };
    for (int i=0;i<n;++i) b.tri(f,c,at(i,1),at(i+1,1));
    for (int k=1;k<rings;++k) for (int i=0;i<n;++i) b.quad(f,at(i,k),at(i,k+1),at(i+1,k+1),at(i+1,k));
    torus(b,Silver,c+axis*depth,axis,radius,.008f,n,4);
}
// Open frame of rods along the edges of an axis-aligned box.
inline void frame(Builder& b,Finish f,r::float3 c,r::float3 h,float radius) {
    for (int k=0;k<4;++k) {
        const float sa=(k&1)?1.f:-1.f,sb=(k&2)?1.f:-1.f;
        b.rod(f,c+r::float3{-h.x,sa*h.y,sb*h.z},c+r::float3{h.x,sa*h.y,sb*h.z},radius);
        b.rod(f,c+r::float3{sa*h.x,-h.y,sb*h.z},c+r::float3{sa*h.x,h.y,sb*h.z},radius);
        b.rod(f,c+r::float3{sa*h.x,sb*h.y,-h.z},c+r::float3{sa*h.x,sb*h.y,h.z},radius);
    }
}
// Solar array in the XZ plane of the current frame: cells, a frame and
// the gaps between strings.
inline void array(Builder& b,r::float3 c,float hx,float hz,int cols,int rows) {
    b.box(Cells,c,{hx,.008f,hz});
    b.box(Grey,c-r::float3{0,.012f,0},{hx,.004f,hz});
    for (int i=0;i<=cols;++i) {
        const float x=c.x-hx+2*hx*float(i)/cols;
        b.box(Silver,{x,c.y+.009f,c.z},{.006f,.002f,hz});
    }
    for (int j=0;j<=rows;++j) {
        const float z=c.z-hz+2*hz*float(j)/rows;
        b.box(Silver,{c.x,c.y+.009f,z},{hx,.002f,.006f});
    }
}
// Wheel turning about X: rims, hub, spokes and grousers or chevrons.
inline void wheel(Builder& b,Finish tyre,r::float3 c,float radius,float width,int spokes,int treads,bool mesh) {
    const r::float3 x{1,0,0};
    for (float s:{-.5f,.5f}) torus(b,Silver,c+x*(s*width),x,radius-.01f,.012f,28,5);
    if (mesh) b.tube(tyre,c-x*(width*.5f),c+x*(width*.5f),radius-.015f,radius-.015f,28,false);
    else b.tube(tyre,c-x*(width*.45f),c+x*(width*.45f),radius*.55f,radius*.55f,20,true);
    b.tube(Grey,c-x*(width*.55f),c+x*(width*.55f),radius*.16f,radius*.16f,10,true);
    for (int i=0;i<spokes;++i) {
        const float a=6.2831853f*float(i)/spokes;
        const r::float3 d{0,std::cos(a),std::sin(a)};
        for (float s:{-.42f,.42f}) b.rod(Silver,c+x*(s*width*.6f)+d*(radius*.16f),c+x*(s*width)+d*(radius-.02f),.007f);
    }
    for (int i=0;i<treads;++i) {
        const float a=6.2831853f*(float(i)+.5f)/treads;
        const r::float3 d{0,std::cos(a),std::sin(a)},e{0,-std::sin(a),std::cos(a)};
        if (mesh) {   // titanium chevrons over half the width each side
            b.rod(Silver,c+d*radius+x*(-width*.5f),c+d*radius+e*.03f,.006f);
            b.rod(Silver,c+d*radius+e*.03f,c+d*radius+x*(width*.5f),.006f);
        } else b.rod(Silver,c+d*radius+x*(-width*.5f),c+d*radius+x*(width*.5f),.012f);
    }
}
// Landing leg with a primary strut, two secondary struts and a footpad.
inline void strutLeg(Builder& b,Finish f,r::float3 hinge,r::float3 a,r::float3 c,r::float3 pad,
                     float padRadius,float strut) {
    const r::float3 up{0,1,0};
    const auto foot=pad+up*.14f,axis=r::normalize(hinge-foot);
    const auto joint=foot+(hinge-foot)*.45f;
    b.tube(f,hinge,joint,strut*1.25f,strut*1.25f,12,false);
    b.tube(Silver,joint,foot,strut*.78f,strut*.78f,12,false);
    b.tube(Dark,joint-axis*strut,joint+axis*strut,strut*1.42f,strut*1.42f,12,true);
    for (auto end:{a,c}) {
        b.rod(f,end,joint,strut*.48f);
        b.tube(Grey,end,end+(joint-end)*.28f,strut*.68f,strut*.68f,8,true);
    }
    b.ball(Grey,hinge,strut*1.55f,8);
    b.ball(Dark,foot,strut*1.43f,8);
    // One continuous section from the buried sole to the rolled lip,
    // inner bowl and pivot socket. No overlapping cylinder end caps.
    const float h=.26f*padRadius,sole=-.002f,flange=strut*2.35f;
    constexpr int n=20;
    for (int i=0;i<n;++i) {
        const float u=6.2831853f*i/n,v=6.2831853f*((i+1)%n)/n;
        auto at=[&](float r,float y,float a){ return pad+polar(r,a,y); };
        const float base=.96f*padRadius;
        b.tri(Grey,pad+up*sole,at(base,sole,v),at(base,sole,u));
        float r=base,y=sole;
        auto next=[&](Finish finish,float radius,float height) {
            b.quad(finish,at(r,y,u),at(r,y,v),at(radius,height,v),at(radius,height,u));
            r=radius; y=height;
        };
        next(Silver,padRadius,h-.009f);
        next(Grey,padRadius+.009f,h);
        next(Grey,padRadius,h+.009f);
        next(Grey,padRadius-.009f,h);
        next(Silver,.84f*padRadius,.34f*h);
        next(Grey,flange,.34f*h);
        next(Mylar,strut*1.15f,.14f);
    }
    for (int k=0;k<6;++k) {
        const float angle=k*1.04719755f;
        b.rod(Grey,pad+polar(flange,angle,h*.38f),
                   pad+polar(padRadius*.95f,angle,h*.90f),.009f);
    }
}
inline void nozzle(Builder& b,r::float3 c,float throat,float exit,float length) {
    b.tube(Dark,c,c-r::float3{0,length,0},throat,exit,16,false);
    torus(b,Grey,c-r::float3{0,length,0},{0,1,0},exit,.01f,16,4);
}
inline void ladder(Builder& b,r::float3 top,r::float3 bottom,float half,int rungs) {
    const r::float3 x{half,0,0};
    b.rod(Silver,top-x,bottom-x,.018f);
    b.rod(Silver,top+x,bottom+x,.018f);
    for (int k=1;k<rungs;++k) {
        const auto p=top+(bottom-top)*(float(k)/rungs);
        b.box(Silver,p,{half,.012f,.03f});
    }
}

// Positions measured on the NASA bake. Small fittings approximate the
// Apollo News Reference landing gear diagram, not a reconstruction of wear.
inline void descentHardware(Builder& b) {
    constexpr r::float3 up{0,1,0};
    // Apollo News Reference LV-9. A closed titanium blast deflector sits
    // under the ascent engine, with four separation fittings on the beams.
    // Approximate the remaining thermal blankets after ascent. The source
    // mesh has a flat octagonal cap at 3.365 m with 2.185 m apothem.
    constexpr float deck=3.365f;
    const r::float3 hub{0,deck,0};
    for (int side=0;side<8;++side) {
        const float a=side*.78539816f;
        const auto axis=polar(1,a,0), across=polar(1,a+1.57079633f,0);
        auto at=[&](float radius,float fraction,float lift) {
            return hub+axis*radius+across*(.41421356f*radius*fraction)+up*lift;
        };
        // Lapped edge bands and an inverted lip on the outer skin.
        b.quad(Mylar,at(2.192f,-1,-.068f),at(2.192f,1,-.068f),at(2.192f,1,.045f),at(2.192f,-1,.045f));
        b.quad(Grey,at(2.192f,-1,.045f),at(2.192f,1,.045f),at(2.06f,1,.047f),at(2.06f,-1,.047f));
        b.rod(Dark,at(2.19f,-1,.049f),at(2.19f,1,.049f),.012f);
        // Slightly lofted sections break up the reflection on each blanket.
        for (int k=0;k<4;++k) {
            const float lo=-1+.5f*k,hi=lo+.5f;
            const Finish skin=side%2 ? Foil : (k==1 || k==2) ? Grey : Mylar;
            // Each blanket has a shallow longitudinal roll. A single raised
            // apex would split it into four hard triangular reflections.
            const float loft=.012f+.002f*((k+3*side)%4);
            auto rib=[&](int section,float fraction) {
                const float t=section*.125f;
                return at(1.04f+1.068f*t,fraction,.039f-.003f*t+4*t*(1-t)*loft);
            };
            for (int j=0;j<8;++j)
                b.quad(skin,rib(j,lo),rib(j+1,lo),rib(j+1,hi),rib(j,hi));
            for (int j=0;j<8;++j)
                b.rod(k==0 ? Dark : Silver,rib(j,lo),rib(j+1,lo),k==0 ? .022f : .011f);
            b.rod(Silver,at(2.15f,lo,.05f),at(2.15f,hi,.05f),.009f);
        }
        // Layered inner skirt and scorched deflector. Keep the centre sealed.
        b.quad(Dark,at(.60f,-1,.054f),at(1.06f,-1,.066f),at(1.06f,1,.066f),at(.60f,1,.054f));
        b.quad(Grey,at(1.06f,-1,.066f),at(1.06f,-1,.019f),at(1.06f,1,.019f),at(1.06f,1,.066f));
        b.rod(Silver,at(1.06f,-1,.071f),at(1.06f,1,.071f),.018f);
        b.rod(Grey,at(.61f,-1,.055f),at(1.06f,-1,.066f),.016f);
        for (float f:{-.76f,0.f,.76f}) b.disc(Silver,at(.97f,f,.064f),.024f,.014f,6);
    }
    b.disc(Black,hub+up*.02f,.692f,.057f,32);
    torus(b,Grey,hub+up*.078f,up,.69f,.026f,32,5);
    b.tube(Dark,hub+up*.081f,hub+up*.182f,.566f,.228f,32,true);
    for (float x:{-.88f,.88f}) for (float z:{-1.42f,1.42f}) {
        const auto p=hub+r::float3{x,.054f,z};
        b.box(Dark,p,{.154f,.049f,.184f});
        b.box(Silver,p+up*.061f,{.127f,.013f,.156f});
        b.tube(Grey,p+up*.075f,p+up*.214f,.105f,.068f,12);
        b.disc(Silver,p+up*.214f,.091f,.035f,12);
        b.disc(Black,p+up*.249f,.041f,.005f,10);
        for (float s:{-1.f,1.f}) {
            b.rod(Grey,p+r::float3{0,.073f,.14f*s},p+up*.18f,.024f);
            for (float t:{-1.f,1.f}) b.disc(Dark,p+r::float3{.1f*t,.074f,.125f*s},.016f,.013f,6);
        }
    }
    const r::float3 feet[]={{-.057f,0,4.136f},{-.058f,0,-4.143f},
                           {-4.141f,0,.063f},{4.139f,0,.063f}};
    for (auto pad:feet) {
        const auto out=r::normalize(pad);
        // Close the open centre of the dish. Seal the socket and roll the rim.
        b.tube(Mylar,pad+up*.022f,pad+up*.061f,.36f,.371f,32,true);
        torus(b,Silver,pad+up*.229f,up,.518f,.009f,32,5);
        torus(b,Dark,pad+up*.066f,up,.137f,.012f,16,5);
        const auto socket=pad+up*.13f;
        const auto axis=r::normalize(up-out*.454f);
        b.tube(Mylar,socket,socket+axis*.29f,.117f,.066f,12);
        // Folded insulating cuffs and compression bands on each primary.
        for (float h:{.30f,.93f,1.90f,2.77f}) {
            const auto c=socket+axis*h;
            const float radius=h<.5f ? .068f : .096f;
            b.tube(Mylar,c-axis*.068f,c+axis*.068f,radius,radius,12,true);
            b.tube(Dark,c-axis*.014f,c+axis*.014f,radius+.004f,radius+.004f,12,false);
        }
    }
    // Rail sockets at the existing nine treads, and two standoff brackets.
    for (float y:{.81f,1.028f,1.247f,1.46f,1.662f,1.885f,2.104f,2.323f,2.535f}) {
        const float z=4.353f-.459f*y;
        for (float x:{-.309f,.184f}) {
            b.tube(Grey,{x,y,z-.03f},{x,y,z+.03f},.036f,.036f,8,true);
            b.disc(Silver,{x,y+.03f,z},.014f,.01f,6);
        }
    }
    for (float y:{1.028f,2.323f}) for (float x:{-.309f,.184f})
        b.rod(Silver,{x,y,4.353f-.459f*y},{-.048f,y,4.20f-.454f*y},.014f);
    // Keep the nozzle mouth open. Add a rolled lip and a reinforcement band.
    torus(b,Grey,{0,.445f,0},up,.719f,.009f,40,5);
    torus(b,Dark,{0,.491f,0},up,.707f,.008f,40,5);
}

// Apollo LM descent stage (used when docs/lunar/craft/lm.glb is missing):
// 4.2 m octagonal body, legs on the four faces, footpads 9.4 m apart,
// ladder and porch on the front (+Z) leg.
inline void lm(Builder& b) {
    b.tube(Foil,{0,.95f,0},{0,2.60f,0},2.27f,2.27f,8,true,.3927f);
    b.box(Grey,{0,2.64f,0},{1.5f,.04f,1.5f});
    nozzle(b,{0,.95f,0},.30f,.74f,.60f);
    for (int i=0;i<4;++i) {
        const float a=1.5707963f*i;
        strutLeg(b,Silver,polar(2.1f,a,2.3f),polar(2.0f,a+.45f,1.0f),polar(2.0f,a-.45f,1.0f),polar(4.25f,a,0),.47f,.07f);
    }
    ladder(b,{0,2.3f,2.45f},{0,.45f,4.1f},.25f,9);
    b.box(Silver,{0,2.62f,2.45f},{.45f,.03f,.25f});
    b.box(White,{1.3f,1.6f,2.2f},{.35f,.35f,.06f});   // MESA stowage
}

// Lunar Roving Vehicle: 3.1 m long, 2.29 m wheelbase, 1.83 m track,
// 0.81 m wire-mesh wheels with titanium chevrons, fenders, two seats,
// console and hand controller, LCRU, high-gain umbrella, TV camera and
// the tool pallet at the back.
inline void lrv(Builder& b) {
    // Three-part chassis of 2219 aluminium tube.
    frame(b,Silver,{0,.50f,0},{.56f,.04f,1.20f},.018f);
    for (float z:{-.42f,.42f}) b.rod(Silver,{-.56f,.50f,z},{.56f,.50f,z},.016f);
    b.box(Grey,{0,.47f,0},{.54f,.012f,.40f});                  // floor panel
    for (int i=0;i<4;++i) {
        const float x=(i&1) ? .915f : -.915f,z=(i&2) ? 1.145f : -1.145f,s=(i&1)?1.f:-1.f;
        wheel(b,Grey,{x,.41f,z},.41f,.23f,8,18,true);
        // Double wishbone and traction drive.
        // Locate both inboard pivots on the side rails, including the
        // outboard end of the wishbone at the front and rear of the frame.
        for (float dz:{.03f,.30f}) {
            const float mount=z-std::copysign(dz,z);
            b.rod(Silver,{s*.56f,.38f,mount},{s*.56f,.56f,mount},.021f);
            for (float y:{.38f,.56f})
                b.rod(Silver,{s*.56f,y,mount},{x-s*.12f,.45f,z},.014f);
        }
        b.tube(Dark,{x-s*.16f,.41f,z},{x-s*.09f,.41f,z},.11f,.11f,12,true);
        // Fender over the top half of the wheel.
        for (int k=0;k<6;++k) {
            const float a0=-.3f+3.7f*k/6,a1=-.3f+3.7f*(k+1)/6;
            auto at=[&](float a,float dx) { return r::float3{x+dx,.41f+.47f*std::sin(a),z+.47f*std::cos(a)}; };
            if (std::sin(a0)<-.05f && std::sin(a1)<-.05f) continue;
            b.quad(Silver,at(a0,-.14f),at(a0,.14f),at(a1,.14f),at(a1,-.14f));
        }
    }
    // Seats: tubular frames with webbing, backs, footrests and armrests.
    for (float x:{-.33f,.33f}) {
        frame(b,Silver,{x,.66f,.10f},{.22f,.02f,.22f},.012f);
        b.box(Grey,{x,.67f,.10f},{.20f,.006f,.20f});
        b.place(r::mat4::translate({x,.66f,-.12f})*r::mat4::rotateX(-.25f));
        frame(b,Silver,{0,.22f,0},{.22f,.22f,.012f},.012f);
        b.box(Grey,{0,.22f,0},{.20f,.20f,.004f});
        b.reset();
        b.rod(Silver,{x-.22f,.66f,.32f},{x-.22f,.50f,.62f},.012f);
        b.box(Grey,{x,.50f,.64f},{.20f,.01f,.08f});
        b.rod(Silver,{x+.22f,.66f,-.10f},{x+.22f,.82f,.15f},.010f);
    }
    // Control and display console with the T-handle hand controller.
    b.rod(Silver,{0,.52f,.55f},{0,1.00f,.70f},.025f);
    b.place(r::mat4::translate({0,1.04f,.72f})*r::mat4::rotateX(-.5f));
    b.box(Dark,{0,0,0},{.24f,.15f,.035f});
    for (int i=0;i<4;++i) b.disc(White,{-.15f+.10f*i,.06f,.036f},.025f,.004f,10);
    b.reset();
    b.rod(Grey,{0,.68f,.30f},{0,.84f,.30f},.015f);
    b.box(Dark,{0,.86f,.30f},{.07f,.02f,.02f});
    // Forward chassis: batteries under a dust cover, LCRU, antennas, camera.
    b.box(White,{0,.62f,1.00f},{.40f,.10f,.18f});
    b.box(White,{0,.80f,1.32f},{.20f,.12f,.14f});                 // LCRU
    b.box(Silver,{0,.93f,1.32f},{.20f,.004f,.14f});               // radiator mirror
    b.rod(Silver,{-.25f,.70f,1.25f},{-.25f,1.50f,1.25f},.02f);
    b.place(r::mat4::translate({-.25f,1.50f,1.25f})*r::mat4::rotateX(-.8f));
    dish(b,Silver,{0,0,0},{0,1,0},.46f,.14f,16,3);
    for (int i=0;i<8;++i) b.rod(Silver,{0,0,0},polar(.46f,.7854f*i,.14f),.004f);
    b.rod(Silver,{0,0,0},{0,.38f,0},.006f);
    b.reset();
    b.rod(Silver,{.25f,.70f,1.30f},{.25f,1.45f,1.30f},.012f);     // low-gain helix
    for (int k=0;k<8;++k) torus(b,Silver,{.25f,1.10f+.04f*k,1.30f},{0,1,0},.035f,.004f,10,3);
    b.rod(Silver,{0,.92f,1.40f},{0,1.30f,1.48f},.02f);            // GCTA mast
    b.box(White,{0,1.37f,1.50f},{.10f,.08f,.15f});
    b.tube(Dark,{0,1.37f,1.65f},{0,1.37f,1.72f},.045f,.05f,10,true);
    // Aft chassis: pallet with tongs, rake, scoop and sample bags.
    frame(b,Silver,{0,.78f,-1.30f},{.45f,.25f,.12f},.012f);
    b.box(Grey,{0,.60f,-1.30f},{.44f,.01f,.11f});
    for (int k=0;k<5;++k) b.rod(Silver,{-.35f+.17f*k,.60f,-1.30f},{-.38f+.17f*k,1.25f,-1.36f},.008f);
    b.box(White,{.25f,.85f,-1.30f},{.12f,.12f,.08f});
}

// Apollo surface experiments: ALSEP central station with its sunshade and
// helical antenna, RTG, passive seismometer, laser reflector, SEP.
inline void alsep(Builder& b) {
    b.box(White,{0,.17f,0},{.35f,.17f,.22f});
    // Segmented thermal blankets, aluminium corner rails and harness sockets.
    for(float side:{-1.f,1.f}) {
        for(int i=-1;i<=1;++i) {
            b.box(Mylar,{i*.222f,.17f,side*.222f},{.104f,.132f,.003f});
            b.box(White,{i*.222f,.196f,side*.227f},{.098f,.094f,.003f});
            for(float x:{-.067f,.067f})
                b.rod(Dark,{i*.222f+x,.069f,side*.224f},{i*.222f+x,.069f,side*.246f},.015f);
        }
        for(float z:{-.218f,.218f}) b.box(Silver,{side*.348f,.17f,z},{.009f,.17f,.01f});
        b.box(Foil,{side*.352f,.168f,0},{.003f,.14f,.181f});
        b.box(White,{side*.357f,.195f,0},{.003f,.088f,.148f});
        b.box(Silver,{0,.638f,side*.298f},{.4f,.004f,.005f});
        for(int i=-3;i<=3;++i)b.disc(Grey,{i*.118f,.637f,side*.277f},.006f,.002f,8);
    }
    for(float x:{-.39f,-.13f,.13f,.39f}) b.box(Silver,{x,.638f,0},{.003f,.002f,.294f});
    b.box(Silver,{0,.35f,0},{.36f,.004f,.23f});                    // radiator
    for (float x:{-.30f,.30f}) for (float z:{-.18f,.18f}) b.rod(Silver,{x,.34f,z},{x,.62f,z},.008f);
    b.box(White,{0,.63f,0},{.40f,.006f,.30f});                     // sunshade
    b.rod(Silver,{.2f,.36f,.1f},{.2f,1.25f,.1f},.018f);
    for (int k=0;k<6;++k) torus(b,Silver,{.2f,.95f+.05f*k,.1f},{0,1,0},.045f,.004f,10,3);
    b.ball(Grey,{.2f,1.25f,.1f},.03f,8);
    // SNAP-27 RTG a few metres away on its own stand, cooling fins.
    const r::float3 g{2.2f,0,.4f};
    for (auto offset:{r::float3{-.15f,0,-.15f},r::float3{.15f,0,-.15f},r::float3{0,0,.2f}}) {
        b.disc(Grey,g+offset,.025f,.012f,10);
        b.rod(Silver,g+offset+r::float3{0,.01f,0},g+r::float3{0,.12f,0},.01f);
    }
    b.tube(Dark,g+r::float3{0,.12f,0},g+r::float3{0,.58f,0},.10f,.10f,12,true);
    for (int i=0;i<8;++i) {
        const float a=.7854f*i;
        b.quad(Dark,g+polar(.10f,a,.14f),g+polar(.20f,a,.14f),g+polar(.20f,a,.56f),g+polar(.10f,a,.56f));
    }
    for (float z:{-.6f,-.3f,0.f,.3f}) b.rod(Black,{.36f,.03f,z*.1f},g+r::float3{-.2f,.03f,z*.1f},.004f);
}
inline void pse(Builder& b) {
    b.disc(Mylar,{0,0,0},.75f,.01f,48);
    for (int i=0;i<12;++i) b.quad(Silver,polar(.20f,.5236f*i,.012f),polar(.75f,.5236f*i,.012f),
                                  polar(.75f,.5236f*(i+.5f),.016f),polar(.20f,.5236f*(i+.5f),.016f));
    b.tube(Foil,{0,0,0},{0,.38f,0},.23f,.20f,20);
    b.disc(White,{0,.38f,0},.21f,.01f,32);
    for(float h:{.03f,.34f,.39f})
        torus(b,Silver,{0,h,0},{0,1,0},.232f-.075f*h,.009f,32,5);
    for(int i=0;i<12;++i) {
        const float a=.5235988f*i;
        b.rod(White,polar(.235f,a,.018f),polar(.737f,a,.014f),.005f);
        b.disc(Dark,polar(.17f,a,.39f),.008f,.004f,8);
    }
    b.rod(Black,{.2f,.02f,0},{1.6f,.02f,.3f},.004f);
}
inline void lrrr(Builder& b) {
    for (int i=0;i<3;++i) b.rod(Silver,polar(.25f,2.0943951f*i,0),{0,.30f,0},.012f);
    b.box(Silver,{0,.15f,0},{.04f,.15f,.04f});
    b.place(r::mat4::translate({0,.40f,0})*r::mat4::rotateX(.35f));
    // Apollo 11/14 panel. Bevel each sleeve around a recessed aperture.
    b.box(Grey,{0,0,0},{.23f,.03f,.23f});
    for (float s:{-1.f,1.f}) {
        b.box(Silver,{s*.231f,.012f,0},{.003f,.025f,.234f});
        b.box(Silver,{0,.012f,s*.231f},{.228f,.025f,.003f});
    }
    for (int i=0;i<10;++i) for (int j=0;j<10;++j) {
        const r::float3 c{-.205f+.0455f*i,.031f,-.205f+.0455f*j};
        b.disc(Dark,c,.019f,.002f,10);
        b.tube(Silver,c+r::float3{0,.008f,0},c+r::float3{0,.002f,0},.020f,.018f,10,false);
        b.tube(Grey,c,c+r::float3{0,.008f,0},.021f,.020f,10,false);
    }
    b.reset();
}
inline void sep(Builder& b) {
    b.box(White,{0,.2f,0},{.25f,.2f,.20f});
    b.place(r::mat4::translate({0,.42f,0}));
    array(b,{0,0,0},.30f,.24f,6,5);
    b.reset();
    for (int i=0;i<4;++i) {   // crossed dipole antennas laid on the ground
        const float a=1.5707963f*i;
        b.rod(White,polar(.3f,a,.01f),polar(35.f,a,.01f),.004f);
    }
}

// Lunokhod 1/2: magnesium tub on eight 0.51 m wheels (2.22 m wheelbase,
// 1.60 m track), the lid opened back as a solar array, two forward TV
// cameras, panorama cameras, the French retroreflector, the conical
// directional antenna, a whip antenna and the polonium heat source.
inline void lunokhod(Builder& b) {
    // Bowl and convex sides of the instrument tub.
    b.tube(Silver,{0,.62f,0},{0,1.20f,0},.92f,1.06f,64,false);
    b.tube(Silver,{0,.45f,0},{0,.62f,0},.70f,.92f,64,true);
    torus(b,Grey,{0,1.20f,0},{0,1,0},1.06f,.025f,32,5);
    b.disc(Grey,{0,1.20f,0},1.05f,.03f,32);
    b.box(Silver,{0,.42f,0},{.66f,.08f,1.12f});                     // chassis
    for (float x:{-.80f,.80f}) for (float z:{-1.11f,-.37f,.37f,1.11f}) {
        wheel(b,Grey,{x,.255f,z},.255f,.20f,8,12,false);
        b.tube(Dark,{x*.875f,.255f,z},{x*.78f,.255f,z},.07f,.07f,10,true);   // hub motor
        b.rod(Silver,{x*.78f,.255f,z},{x*.66f,.40f,z},.02f);
    }
    // Hinged lid opened back over the rear: solar cells inside.
    b.place(r::mat4::translate({0,1.24f,-1.0f})*r::mat4::rotateX(-1.05f));
    b.tube(Grey,{0,-.05f,1.0f},{0,.02f,1.0f},1.06f,1.0f,24,true);
    array(b,{0,.03f,1.0f},.68f,.68f,8,8);
    b.reset();
    // Forward face: cameras behind ports, reflector, odometer wheel.
    for (float x:{-.28f,.28f}) {
        b.tube(Dark,{x,.98f,.98f},{x,.98f,1.10f},.07f,.06f,12,true);
        b.tube(Grey,{x,.98f,1.10f},{x,.98f,1.12f},.075f,.075f,12,false);
    }
    b.box(Silver,{0,.80f,1.08f},{.22f,.07f,.04f});
    for (int i=0;i<7;++i) b.tube(Black,{-.18f+.06f*i,.80f,1.12f},{-.18f+.06f*i,.80f,1.125f},.025f,.025f,6,true);
    for (float x:{-.72f,.72f}) for (float z:{-.55f,.55f})            // panorama cameras
        b.tube(Grey,{x,1.0f,z},{x,1.1f,z},.04f,.04f,10,true);
    wheel(b,Silver,{0,.13f,-1.48f},.13f,.04f,6,0,false);
    b.rod(Silver,{0,.13f,-1.48f},{0,.42f,-1.1f},.012f);
    // Antennas: directional cone on a two-axis mount and a whip.
    b.rod(Silver,{-.45f,1.22f,.55f},{-.45f,1.55f,.55f},.02f);
    b.tube(Silver,{-.45f,1.55f,.55f},{-.45f,1.70f,.80f},.04f,.20f,16,false);
    b.rod(Silver,{-.45f,1.62f,.68f},{-.45f,1.92f,1.10f},.006f);
    b.rod(Silver,{.55f,1.22f,.45f},{.55f,2.30f,.45f},.008f);
    b.rod(Silver,{.30f,1.22f,.70f},{.30f,1.75f,.70f},.008f);
    // Polonium-210 heat source at the back.
    b.tube(Dark,{0,1.0f,-1.06f},{0,1.0f,-1.30f},.13f,.13f,12,true);
    for (int i=0;i<6;++i) b.box(Dark,polar(.16f,1.0472f*i,1.0f)+r::float3{0,0,-1.18f},{.012f,.06f,.10f});
}

// Luna descent stage: four spherical tanks under a deck, four legs.
inline void lunaStage(Builder& b,bool carrier=false) {
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        b.ball(Silver,polar(.75f,a,.95f),.48f,16);
        torus(b,Grey,polar(.75f,a,.95f),{0,1,0},.48f,.012f,20,4);
        b.tube(Grey,polar(1.15f,a+.5f,.9f),polar(1.15f,a+.5f,1.25f),.12f,.12f,10,true);   // small tanks
    }
    if(!carrier)b.box(Grey,{0,1.45f,0},{1.05f,.06f,1.05f});
    frame(b,Silver,{0,1.15f,0},{1.0f,.28f,1.0f},.02f);
    nozzle(b,{0,.95f,0},.10f,.30f,.45f);
    for (int k=0;k<2;++k) nozzle(b,{k?.45f:-.45f,.95f,0},.04f,.09f,.25f);   // verniers
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        strutLeg(b,Silver,polar(1.25f,a,1.4f),polar(1.0f,a+.35f,.8f),polar(1.0f,a-.35f,.8f),polar(2.2f,a,0),.32f,.05f);
    }
    b.box(White,{1.1f,1.25f,0},{.06f,.2f,.35f});                       // instrument bays
    b.box(White,{-1.1f,1.25f,0},{.06f,.2f,.35f});
}
inline void lunaRover(Builder& b) {
    lunaStage(b,true);
    // E-8 carrier. Open launch frame over the tanks, paired folding
    // wheelways on either end. Their gauge matches the eight wheel hubs.
    for(float side:{-1.f,1.f}) {
        b.rod(Grey,{-1.f,1.41f,side},{1.f,1.41f,side},.045f);
        b.box(Mylar,{side*1.14f,1.10f,.51f},{.16f,.19f,.17f});
        b.rod(Silver,{side*1.14f,1.12f,.51f},{side*1.38f,1.68f,.51f},.018f);
        b.ball(White,{side*1.38f,1.68f,.51f},.048f,8);
        for(float x:{-.80f,.80f}) {
            b.box(Grey,{x,1.46f,0},{.17f,.035f,1.05f});
            for(int j=-7;j<=7;++j)b.box(Silver,{x,1.50f,j*.137f},{.17f,.009f,.02f});
            auto rail=[&](float u,float t) {
                return r::float3{x+u,1.50f-1.49f*t,side*(1.05f+1.95f*t)};
            };
            for(float u:{-.18f,.18f}) {
                b.rod(Grey,rail(u,0),rail(u,1),.027f);
                for(float t:{0.f,.5f})b.ball(Silver,rail(u,t),.053f,8);
            }
            for(int k=0;k<=24;++k) {
                const float t=k/24.f;
                b.rod(Silver,rail(-.18f,t),rail(.18f,t),.017f);
            }
            for(float t:{.08f,.50f,.92f})
                if(x<0)b.rod(Grey,rail(.18f,t),rail(1.42f,t),.015f);
        }
    }
}
inline void lunaReturn(Builder& b) {
    lunaStage(b);
    b.tube(White,{0,1.5f,0},{0,2.2f,0},.55f,.55f,16);
    b.ball(Silver,{0,2.2f,0},.35f,12);
    // Drill boom on its arm and the sample arm folded to the return stage.
    b.rod(Silver,{.9f,1.5f,.9f},{1.8f,.4f,1.9f},.03f);
    b.tube(Grey,{1.8f,.4f,1.9f},{1.8f,.05f,1.9f},.05f,.03f,10,true);
    b.tube(Silver,{-.6f,1.5f,-.6f},{-.6f,2.6f,-.6f},.02f,.02f,6,false);
    for (int i=0;i<4;++i) b.rod(Silver,polar(.75f,.7854f+1.5707963f*i,1.5f),polar(.45f,.7854f+1.5707963f*i,2.0f),.015f);
}

// Surveyor: tubular aluminium tripod 3 m tall, legs 4.3 m apart with
// crushable footpads and shock absorbers, two thermal compartments, the
// planar antenna and solar panel on the mast, omni antennas on booms, the
// mirror-scanning TV camera and three vernier engines.
inline void surveyor(Builder& b) {
    for (int i=0;i<3;++i) {
        const float a=2.0943951f*i,c=a+2.0943951f;
        // Spaceframe: lower ring, apex struts and diagonals.
        b.rod(Silver,polar(.95f,a,.85f),polar(.95f,c,.85f),.03f);
        b.rod(Silver,polar(.95f,a,.85f),{0,3.0f,0},.025f);
        b.rod(Silver,polar(.95f,a,.85f),polar(.55f,c,1.9f),.018f);
        b.rod(Silver,polar(.55f,a,1.9f),polar(.55f,c,1.9f),.018f);
        // The two stays terminate on the adjacent lower frame rails.
        const auto hinge=polar(.95f,a,.85f);
        auto mount=[&](float angle){ return hinge+(polar(.95f,angle,.85f)-hinge)*.23f; };
        strutLeg(b,Silver,hinge,mount(c),mount(a-2.0943951f),polar(2.15f,a,0),.30f,.045f);
        b.rod(Grey,hinge,polar(1.f,a,.62f),.025f);
        b.box(Grey,polar(1.0f,a,.62f),{.06f,.06f,.06f});                // crushable block
        nozzle(b,polar(.75f,a+1.0472f,.80f),.03f,.07f,.22f);            // vernier
        const auto tank=polar(.55f,a+1.0472f,1.05f);
        b.ball(Silver,tank,.16f,14);
        torus(b,Grey,tank,{0,1,0},.16f,.011f,16,4);
        b.rod(Mylar,tank,polar(.75f,a+1.0472f,.80f),.038f);
        b.rod(Silver,tank,polar(.35f,a+1.0472f,.85f),.016f);
        b.rod(Dark,polar(.95f,a,.85f),polar(.55f,a,1.90f),.017f);
        b.tube(White,polar(.95f,a,.85f),polar(.95f,a,1.f),.065f,.065f,10);
    }
    b.rod(Silver,{0,.6f,0},{0,3.3f,0},.04f);
    // Thermal compartments: white boxes with louvred mirror tops.
    for (auto [c,h]:{std::pair{r::float3{.55f,1.05f,-.2f},r::float3{.28f,.20f,.22f}},
                    std::pair{r::float3{-.45f,1.05f,.35f},r::float3{.22f,.20f,.22f}}}) {
        b.box(White,c,h);
        for (float y:{-.16f,.16f}) {
            b.box(Mylar,c+r::float3{0,y,0},{h.x+.005f,.016f,h.z+.005f});
            for (float x:{-1.f,1.f}) b.box(Grey,c+r::float3{x*(h.x-.038f),y,h.z+.01f},{.021f,.031f,.013f});
        }
        b.rod(Grey,c,{0,1.12f,0},.034f);
        for (int k=0;k<5;++k) b.box(Silver,c+r::float3{-h.x+.06f+k*(2*h.x-.12f)/4,h.y+.004f,0},{.025f,.003f,h.z*.9f});
    }
    // Planar array antenna and solar panel at the top of the mast.
    b.place(r::mat4::translate({0,3.3f,0})*r::mat4::rotateX(.6f));
    array(b,{0,0,.45f},.43f,.43f,6,6);
    b.box(Silver,{0,0,-.4f},{.30f,.015f,.30f});
    for (int i=0;i<6;++i) for (int j=0;j<6;++j) b.box(Grey,{-.25f+.1f*i,.016f,-.65f+.1f*j},{.035f,.002f,.035f});
    b.reset();
    for (float s:{-1.f,1.f}) {   // omni antennas on folding booms
        b.rod(Silver,{0,2.4f,0},{s*1.05f,2.15f,-.35f},.012f);
        b.tube(Silver,{s*1.05f,2.15f,-.35f},{s*1.05f,2.45f,-.35f},.03f,.0f,10,true);
    }
    // TV camera: vertical body with the hooded mirror assembly.
    b.tube(White,{0,.95f,.75f},{0,1.45f,.75f},.10f,.10f,14,true);
    b.tube(Silver,{0,1.45f,.75f},{0,1.62f,.80f},.10f,.07f,14,true);
    b.box(Dark,{0,1.52f,.86f},{.06f,.05f,.02f});
    b.box(White,{0,1.59f,.88f},{.09f,.012f,.070f});
    for (float y:{1.02f,1.31f,1.43f}) b.disc(Grey,{0,y,.75f},.106f,.021f,14);
    b.rod(Silver,{0,1.04f,.75f},{0,1.17f,0},.022f);
    // Surface sampler (Surveyor 3 and 7): pantograph arm with its scoop.
    b.rod(Silver,{.3f,.9f,.6f},{.9f,.5f,1.4f},.015f);
    b.rod(Silver,{.36f,.95f,.6f},{.95f,.55f,1.4f},.015f);
    b.box(Grey,{.95f,.45f,1.45f},{.06f,.04f,.08f});
}

// Chang'e 3/4/6: gold body with four legs, two solar wings, a camera mast
// and (with a rover) the twin transfer rails.
inline void changeStage(Builder& b) {
    b.tube(Foil,{0,.9f,0},{0,2.1f,0},1.4f,1.4f,8,true,.3927f);
    for (int i=0;i<8;++i) {   // blanket seams and black radiator strips
        const float a=.3927f+.7854f*i;
        b.rod(Mylar,polar(1.40f,a,.9f),polar(1.40f,a,2.1f),.016f);
        if (i%2) b.quad(Black,polar(1.34f,a+.18f,1.3f),polar(1.34f,a+.6f,1.3f),polar(1.34f,a+.6f,1.9f),polar(1.34f,a+.18f,1.9f));
    }
    b.box(White,{0,2.12f,0},{.905f,.02f,.905f});
    for (float x:{-.50f,.50f}) {
        b.box(Grey,{x,2.155f,0},{.049f,.018f,1.25f});
        for (float z:{-.76f,-.35f,.35f,.76f}) b.box(Mylar,{x,2.19f,z},{.07f,.021f,.045f});
    }
    for (float z:{-.70f,.70f}) b.box(Grey,{0,2.15f,z},{.86f,.01f,.018f});
    nozzle(b,{0,.9f,0},.15f,.45f,.55f);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        strutLeg(b,Silver,polar(1.3f,a,1.9f),polar(1.25f,a+.4f,1.0f),polar(1.25f,a-.4f,1.0f),polar(2.6f,a,0),.40f,.07f);
    }
    for (int i=0;i<4;++i) b.ball(Grey,polar(.75f,1.5707963f*i,.75f),.2f,10);   // tanks below the deck
}
inline void changeLander(Builder& b) {
    changeStage(b);
    for (float s:{-1.f,1.f}) {
        b.place(r::mat4::translate({s*1.55f,2.75f,0})*r::mat4::rotateZ(s*1.5707963f));
        array(b,{0,0,0},.70f,.95f,6,8);
        b.reset();
        b.rod(Silver,{s*1.3f,2.0f,0},{s*1.55f,2.1f,0},.03f);
    }
    b.rod(Silver,{0,2.1f,-.6f},{0,3.2f,-.6f},.04f);
    b.box(White,{0,3.3f,-.6f},{.25f,.12f,.12f});
    b.box(Grey,{0,3.43f,-.58f},{.263f,.012f,.165f});
    b.disc(Mylar,{0,3.09f,-.6f},.105f,.09f,14);
    b.disc(Dark,{0,2.14f,-.6f},.14f,.10f,14);
    for (float s:{-1.f,1.f}) {
        b.rod(Grey,{0,2.68f,-.6f},{s*.29f,2.15f,-.69f},.016f);
        b.box(Silver,{s*.26f,3.3f,-.6f},{.012f,.082f,.1f});
    }
    for (float x:{-.12f,.12f}) b.tube(Dark,{x,3.3f,-.48f},{x,3.3f,-.44f},.04f,.04f,10,true);
    b.place(r::mat4::translate({.7f,2.12f,-.5f}));
    dish(b,Silver,{0,0,0},{0,1,0},.35f,.10f,16,3);
    b.reset();
    // Lowered fork carriage and twin wheelways.
    for(float x:{-.62f,.62f}) {
        b.rod(Grey,{x,2.1f,1.27f},{x,.56f,1.74f},.047f);
        b.rod(Silver,{x,1.32f,1.24f},{x,.56f,1.74f},.032f);
        auto fork=[&](float u,float t){return r::float3{x+u,.56f-.55f*t,1.74f+1.66f*t};};
        for(float u:{-.14f,.14f})b.rod(Grey,fork(u,0),fork(u,1),.023f);
        for(int j=0;j<=18;++j)b.rod(Silver,fork(-.14f,j/18.f),fork(.14f,j/18.f),.018f);
    }
    b.rod(Silver,{-.78f,.56f,1.74f},{.78f,.56f,1.74f},.035f);
    b.tube(Dark,{-.9f,2.12f,.6f},{-.9f,2.55f,.6f},.12f,.12f,12,true);   // RTG / instruments
}
inline void changeReturn(Builder& b) {
    changeStage(b);
    for (float s:{-1.f,1.f}) {
        b.place(r::mat4::translate({s*2.3f,2.0f,0}));
        array(b,{0,0,0},.85f,.75f,8,6);
        b.reset();
    }
    b.tube(Silver,{0,2.1f,0},{0,2.5f,0},.9f,.7f,8,true,.3927f);
    for (int i=0;i<4;++i) b.rod(Silver,polar(.9f,.7854f+1.5707963f*i,2.5f),polar(.4f,.7854f+1.5707963f*i,2.9f),.02f);
    b.rod(Silver,{.9f,2.1f,.8f},{1.5f,2.9f,1.3f},.03f);
    b.box(White,{1.5f,3.0f,1.3f},{.02f,.30f,.45f});   // flag panel
    b.rod(Silver,{-.9f,2.1f,-.6f},{-1.7f,2.4f,-1.4f},.03f);              // sampling arm
    b.box(Grey,{-1.75f,2.35f,-1.45f},{.08f,.06f,.08f});
}
// Yutu: 1.5 x 1 m gold body on six 0.3 m wheels, rocker-bogie, two solar
// wings, the camera mast and the high-gain dish.
inline void yutu(Builder& b) {
    b.box(Foil,{0,.62f,0},{.50f,.25f,.75f});
    b.box(White,{0,.88f,0},{.48f,.01f,.72f});
    for (float x:{-.62f,.62f}) {
        for (float z:{-.55f,0.f,.55f}) wheel(b,Silver,{x,.15f,z},.15f,.14f,6,14,false);
        b.rod(Silver,{x,.15f,.55f},{x*.85f,.45f,.15f},.02f);          // rocker
        b.rod(Silver,{x*.85f,.45f,.15f},{x,.15f,-.25f},.02f);
        b.rod(Silver,{x,.15f,0},{x,.15f,-.55f},.02f);                 // bogie
        b.rod(Silver,{x*.85f,.45f,.15f},{.5f*(x>0?1:-1),.5f,.15f},.025f);
    }
    for (float s:{-1.f,1.f}) {
        b.place(r::mat4::translate({s*.5f,.88f,0})*r::mat4::rotateZ(s*.35f));
        array(b,{s*.45f,0,0},.45f,.70f,4,6);
        b.reset();
    }
    b.rod(Silver,{0,.89f,.6f},{0,1.45f,.6f},.03f);
    b.box(White,{0,1.5f,.6f},{.22f,.07f,.08f});
    for (float x:{-.15f,.15f}) b.tube(Dark,{x,1.5f,.68f},{x,1.5f,.72f},.035f,.035f,10,true);
    b.rod(Silver,{-.3f,.89f,-.3f},{-.3f,1.25f,-.3f},.02f);
    b.place(r::mat4::translate({-.3f,1.25f,-.3f})*r::mat4::rotateX(-.4f));
    dish(b,Silver,{0,0,0},{0,1,0},.15f,.05f,12,2);
    b.reset();
    b.rod(Silver,{.35f,.89f,.75f},{.35f,.6f,1.05f},.015f);               // robotic arm
}
// Pragyan: 0.9 x 0.75 m body on six small wheels, one solar panel raised on
// its long side, two navigation cameras in front.
inline void pragyan(Builder& b) {
    b.box(Foil,{0,.36f,0},{.21f,.11f,.34f});
    b.box(White,{0,.475f,0},{.20f,.006f,.33f});
    for (float x:{-.29f,.29f}) {
        const float s=x>0?1.f:-1.f;
        for (float z:{-.29f,0.f,.29f}) wheel(b,Silver,{x,.085f,z},.085f,.08f,5,12,false);
        const r::float3 pivot{s*.24f,.34f,.06f};
        b.rod(Silver,{s*.235f,.085f,.29f},{s*.24f,.27f,.24f},.012f);        // rocker
        b.rod(Silver,{s*.24f,.27f,.24f},pivot,.012f);
        b.rod(Silver,pivot,{s*.24f,.22f,-.145f},.012f);
        b.rod(Silver,{s*.235f,.085f,0},{s*.24f,.22f,-.145f},.012f);         // bogie
        b.rod(Silver,{s*.235f,.085f,-.29f},{s*.24f,.22f,-.145f},.012f);
        b.rod(Silver,pivot,{s*.20f,.34f,.06f},.018f);
    }
    b.place(r::mat4::translate({-.21f,.48f,0})*r::mat4::rotateZ(1.30f));
    array(b,{.21f,0,0},.21f,.36f,3,6);
    b.reset();
    b.rod(Silver,{-.17f,.48f,.30f},{-.10f,.72f,.30f},.008f);                // panel strut
    for (float x:{-.12f,.12f}) {
        b.box(Dark,{x,.52f,.32f},{.03f,.03f,.03f});
        b.tube(Black,{x,.52f,.35f},{x,.52f,.37f},.016f,.016f,10,true);
    }
    b.rod(Silver,{.15f,.48f,-.28f},{.15f,.80f,-.28f},.007f);                // antennas
    b.rod(Silver,{.05f,.48f,-.30f},{.05f,.70f,-.30f},.007f);
    b.box(Grey,{0,.25f,-.30f},{.07f,.05f,.05f});                            // LIBS and APXS
}
// Vikram: 2 m box with solar panels on the faces, four legs, the Pragyan ramp.
inline void vikram(Builder& b) {
    b.box(Foil,{0,1.45f,0},{1.0f,.6f,1.0f});
    for (int f=0;f<4;++f) {
        b.place(r::mat4::rotateY(1.5707963f*f)*r::mat4::translate({0,1.45f,1.01f})*r::mat4::rotateX(1.5707963f));
        array(b,{0,0,0},.85f,.50f,6,4);
        b.reset();
    }
    b.box(White,{0,2.06f,0},{.95f,.01f,.95f});
    b.place(r::mat4::translate({.4f,2.07f,.3f}));
    dish(b,Silver,{0,0,0},{0,1,0},.30f,.08f,16,3);
    b.reset();
    nozzle(b,{0,.85f,0},.12f,.30f,.40f);
    for (int i=0;i<4;++i) nozzle(b,polar(.65f,.7854f+1.5707963f*i,.85f),.05f,.12f,.25f);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        strutLeg(b,Silver,polar(1.25f,a,1.2f),polar(1.2f,a+.4f,.9f),polar(1.2f,a-.4f,.9f),polar(1.95f,a,0),.30f,.06f);
    }
    for (float x:{-.35f,.35f}) b.rod(Silver,{x,.9f,1.0f},{x,.02f,2.6f},.03f);     // ramp
    b.box(Grey,{0,.46f,1.8f},{.35f,.01f,.75f});
}
// SLIM: 2.4 m tall box resting on its nose after the tip-over, five
// crushable feet, solar cells on the top face, two main engines.
inline void slim(Builder& b) {
    // Leave room beneath the hull for both bells and their rolled lips.
    constexpr float base=.20f+.01f;
    b.box(Foil,{0,(2.4f+base)*.5f,0},{.85f,(2.4f-base)*.5f,.80f});
    b.place(r::mat4::translate({0,2.42f,0}));
    array(b,{0,0,0},.80f,.75f,8,8);
    b.reset();
    for (float x:{-.35f,.35f}) nozzle(b,{x,base,0},.06f,.16f,.20f);
    for (int i=0;i<4;++i) {
        const auto c=r::float3{(i&1)?.7f:-.7f,.35f,(i&2)?.65f:-.65f};
        b.rod(Silver,c,c-r::float3{0,.30f,0},.03f);
        b.box(Grey,{c.x,.04f,c.z},{.08f,.04f,.08f});           // lattice feet
    }
    b.box(Grey,{0,.12f,.82f},{.10f,.12f,.10f});
    b.tube(Dark,{.5f,2.42f,.4f},{.5f,2.6f,.4f},.05f,.05f,10,true);    // camera
}
// Nova-C (IM-1, IM-2): 4 m hexagonal prism on six legs, solar cells on the
// upper faces, a downward-facing high-gain antenna and its methalox engine.
inline void novaC(Builder& b) {
    b.tube(Foil,{0,1.0f,0},{0,4.1f,0},1.55f,1.55f,6,true);
    b.tube(Cells,{0,3.0f,0},{0,4.0f,0},1.57f,1.57f,6,false);
    for (int i=0;i<6;++i) {
        const float a=1.0471976f*i;
        b.rod(Silver,polar(1.57f,a,3.0f),polar(1.57f,a,4.0f),.01f);
    }
    torus(b,Silver,{0,4.1f,0},{0,1,0},1.55f,.02f,6,4);
    b.ball(Grey,{0,4.12f,0},.6f,12);
    b.place(r::mat4::translate({.8f,3.2f,.8f})*r::mat4::rotateX(.6f));
    dish(b,Silver,{0,0,0},{0,1,0},.40f,.10f,16,3);
    b.reset();
    nozzle(b,{0,1.0f,0},.12f,.45f,.5f);
    for (int i=0;i<6;++i) {
        const float a=1.0471976f*i;
        strutLeg(b,Silver,polar(1.4f,a,1.5f),polar(1.35f,a+.35f,1.05f),polar(1.35f,a-.35f,1.05f),polar(2.4f,a,0),.25f,.05f);
    }
}
// Blue Ghost: wide octagonal deck on four legs with payloads on top.
inline void blueGhost(Builder& b) {
    b.tube(Foil,{0,.6f,0},{0,1.8f,0},1.75f,1.6f,8,true,.3927f);
    b.place(r::mat4::translate({0,1.83f,0}));
    array(b,{0,0,0},1.0f,1.0f,8,8);
    b.reset();
    for (int i=0;i<4;++i) b.box(White,polar(1.25f,.7854f+1.5707963f*i,2.0f),{.18f,.15f,.18f});
    b.rod(Silver,{-.6f,1.85f,-.6f},{-.6f,2.7f,-.6f},.03f);
    b.place(r::mat4::translate({-.6f,2.7f,-.6f})*r::mat4::rotateX(-.5f));
    dish(b,Silver,{0,0,0},{0,1,0},.30f,.08f,16,3);
    b.reset();
    nozzle(b,{0,.6f,0},.1f,.3f,.35f);
    for (int i=0;i<4;++i) {
        const float a=.7854f+1.5707963f*i;
        strutLeg(b,Silver,polar(1.6f,a,1.2f),polar(1.55f,a+.35f,.7f),polar(1.55f,a-.35f,.7f),polar(2.3f,a,0),.30f,.06f);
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
        case Kind::Pragyan: pragyan(b); break;
        case Kind::Count: return nullptr;
    }
    return b.finish("genesis/lunar/craft");
}
} // namespace lunar::craft
