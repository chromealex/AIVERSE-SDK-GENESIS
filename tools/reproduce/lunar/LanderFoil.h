// GPU-TWIN: exempt — one-time cosmetic mesh authoring on the NASA bake.
#pragma once
#include "engine/render/Model.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace lunar {
namespace blanket {
namespace r=aiverse::render;
constexpr unsigned cells=32, stride=cells+1;
constexpr unsigned vertexCount=8*stride*stride, indexCount=8*cells*cells*6;
struct Panel { r::float3 left,right,topLeft,topRight; };

// Triangular ridges break highlights along a finite fold rather than making
// a uniformly bumpy surface. Distances and displacements are in metres.
inline float height(float x,float y,float phase) {
    auto crease=[](float angle) {return 1.f-std::abs(std::sin(angle));};
    const float sweep=.34f*std::sin(3.1f*y+phase)+.19f*x;
    const float longFold=crease(7*x+2.6f*y+2*sweep+phase);
    const float tuck=crease(6*y-3.7f*x+.85f*std::cos(5*x+phase));
    const float pleat=crease(17*x+8*y+3*sweep-phase);
    const float ripple=crease(9*x-19*y+3*std::sin(2*x+phase));
    // Folds converge under tension, with different short creases on
    // either side of the major fold. Keep the 75 mm clearance envelope.
    const float crimp=crease(20*x-12*y+phase+1.6f*tuck);
    const float gather=crease(13*y+8*x-2*phase+1.7f*longFold);
    return .003f+.023f*longFold+.013f*tuck+.011f*pleat+.008f*ripple
           +.008f*crimp+.008f*gather;
}

inline void drape(const Panel& panel,unsigned side,r::ModelVertex* v,uint32_t* indices,uint32_t base,
                  float tile) {
    const auto along=r::normalize(panel.right-panel.left);
    const r::float3 up{0,1,0};
    const auto out=r::cross(along,up);
    const float phase=side*2.399963f;
    // A broad blanket carries finer creases than the 1.44 m chart used
    // for other parts. Rotate each panel and distort its UVs slightly
    // under tension to break up repeated highlights without a chart seam.
    const float density=2.5f/tile;
    const float c=std::cos(phase),s=std::sin(phase);
    // Narrow rolled edges at the four attachments. All seam points use
    // undeformed source edges, including corners shared by two panels.
    auto parameter=[](unsigned i) {
        if (!i || i==cells) return float(i)/cells;
        return .01f+.98f*float(i-1)/(cells-2);
    };
    auto mix=[](r::float3 a,r::float3 b,float t) {
        return t==1 ? b : a+(b-a)*t;
    };
    for (unsigned j=0;j<=cells;++j) for (unsigned i=0;i<=cells;++i) {
        const float u=parameter(i),w=parameter(j);
        const auto p=mix(mix(panel.left,panel.right,u),mix(panel.topLeft,panel.topRight,u),w);
        const float x=u*1.81065f,y=w*1.96729f;
        auto& vertex=v[j*stride+i];
        float h=0;
        if (i && i<cells && j && j<cells) {
            const unsigned edge=std::min({i,j,cells-i,cells-j});
            h=edge==1 ? .009f : height(x,y,phase);
            // The two rigid identification plates stand just above the skin.
            if (out.z>.6f && std::abs(out.x)>.6f) {
                const float centre=out.x<0 ? 1.87f : 1.55f;
                const float d=std::max(std::abs(p.x)-2.3f,
                    std::max(std::abs(std::abs(p.x)-centre)-.42f,p.y-2.56f));
                h*=std::clamp(d*8.f,0.f,1.f);
            }
        }
        vertex.pos=p+out*h;
        vertex.nrm={};
        const float uMetres=x+.035f*std::sin(4.5f*y+phase+1.6f*x);
        const float vMetres=y+.027f*std::sin(6.f*x-phase-1.5f*y);
        vertex.uv={density*(c*uMetres-s*vMetres)+phase,
                   density*(s*uMetres+c*vMetres)+phase*.31f};
    }
    auto tri=[&](unsigned a,unsigned b,unsigned c) {
        const auto face=r::normalize(r::cross(v[b].pos-v[a].pos,v[c].pos-v[a].pos));
        for (auto k:{a,b,c}) {
            v[k].nrm=v[k].nrm+face;
            *indices++=base+k;
        }
    };
    for (unsigned j=0;j<cells;++j) for (unsigned i=0;i<cells;++i) {
        const unsigned k=j*stride+i;
        // Put the diagonal along the stronger ridge.
        const auto rise=[&](unsigned a,unsigned b) {
            const auto d=v[k+a].pos-v[k+b].pos;
            return std::abs(out.x*d.x+out.z*d.z);
        };
        if (rise(0,stride+1)<rise(1,stride)) {
            tri(k,k+1,k+stride+1); tri(k,k+stride+1,k+stride);
        } else {
            tri(k,k+1,k+stride); tri(k+1,k+stride+1,k+stride);
        }
    }
    for (unsigned j=0;j<=cells;++j) for (unsigned i=0;i<=cells;++i) {
        const unsigned k=j*stride+i;
        auto& vertex=v[k];
        const auto n=vertex.nrm=r::normalize(vertex.nrm);
        // Invert the local chart Jacobian to follow positive texture U.
        const auto& left=v[k-(i>0)];
        const auto& right=v[k+(i<cells)];
        const auto& bottom=v[k-(j>0)*stride];
        const auto& top=v[k+(j<cells)*stride];
        const auto du=(right.pos-left.pos)*(top.uv.y-bottom.uv.y)
                     -(top.pos-bottom.pos)*(right.uv.y-left.uv.y);
        const auto t=r::normalize(r::cross(n,r::cross(du,n)));
        vertex.tangent={t.x,t.y,t.z,1};
    }
}
} // namespace blanket

// Call once before GPU upload, after assigning the material charts. Only the
// unskinned NASA lm.glb has this contiguous 16-triangle octagonal shell.
inline bool pleatLander(aiverse::render::Model& model,float tileMetres=1.44f) {
    using namespace blanket;
    if (model.meshes.size()!=1 || model.meshes[0].primitives.empty() || !(tileMetres>0)) return false;
    auto& parts=model.meshes[0].primitives;
    auto& body=parts.front();
    if (body.firstIndex || body.firstVertex || body.indexCount!=14832*3 ||
        body.indexCount>model.indices.size() || body.vertexCount>model.vertices.size()) return false;
    const auto start=body.indexCount-48;
    auto& ids=model.indices;
    auto& verts=model.vertices;
    const auto first=*std::min_element(ids.begin()+start,ids.begin()+body.indexCount);
    if (*std::max_element(ids.begin(),ids.begin()+start)>=first ||
        *std::max_element(ids.begin()+start,ids.begin()+body.indexCount)>=body.vertexCount ||
        first+vertexCount<body.vertexCount) return false;
    std::array<Panel,8> panels{};
    unsigned count=0;
    for (unsigned j=start;j<body.indexCount;j+=3) {
        for (unsigned k=0;k<3;++k) {
            const auto a=verts[ids[j+k]].pos,b=verts[ids[j+(k+1)%3]].pos;
            if (std::abs(a.y-1.39783f)>.001f || std::abs(b.y-a.y)>.001f) continue;
            if (count>=8 || std::abs(std::hypot(b.x-a.x,b.z-a.z)-1.81065f)>.002f) return false;
            auto& p=panels[count++];
            p.left=a; p.right=b;
            for (unsigned i=first;i<body.vertexCount;++i) {
                const auto t=verts[i].pos;
                if (std::abs(t.y-3.365125f)>.001f) continue;
                if (t.x==a.x && t.z==a.z) p.topLeft=t;
                if (t.x==b.x && t.z==b.z) p.topRight=t;
            }
            if (!p.topLeft.y || !p.topRight.y) return false;
        }
    }
    if (count!=8) return false;
    const auto extra=first+vertexCount-body.vertexCount;
    verts.insert(verts.begin()+body.vertexCount,extra,{});
    ids.insert(ids.begin()+body.indexCount,indexCount-48,0u);
    body.indexCount=start+indexCount;
    body.vertexCount=first+vertexCount;
    for (unsigned i=body.indexCount;i<ids.size();++i) ids[i]+=extra;
    for (size_t i=1;i<parts.size();++i) {
        parts[i].firstVertex+=extra;
        parts[i].firstIndex+=indexCount-48;
    }
    for (unsigned s=0;s<8;++s) {
        const auto base=first+s*stride*stride;
        drape(panels[s],s,verts.data()+base,ids.data()+start+s*cells*cells*6,base,tileMetres);
    }
    model.finalize();
    return true;
}
} // namespace lunar
