// GPU-TWIN: exempt — static presentation mesh authoring, no simulation.
#pragma once
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>

namespace lunar::flight {
// One stable field on the local tangent plane. A few chips lie near a
// parent stone, with fewer and smaller fragments on the cleared pad.
// The samples are cosmetic and do not locate actual Apollo rocks.
template<class Height>
std::unique_ptr<aiverse::render::Model> gravel(Height height,bool extended=false) {
    namespace r=aiverse::render;
    auto model=std::make_unique<r::Model>();
    auto& m=*model;
    m.path="genesis/lunar/gravel";
    m.batching.autoLod=false;
    auto& mat=m.materials.emplace_back();
    mat.name="Regolith fragments";
    mat.baseColor={.275f,.267f,.254f,1};
    mat.roughness=.94f;
    m.vertices.reserve(95000);
    m.indices.reserve(240000);
    uint32_t state=97169431;
    auto sample=[&] {
        state^=state<<13;
        state^=state>>17;
        state^=state<<5;
        return float(state>>8)*(1.f/16777216);
    };
    unsigned count=0;
    for (int i=0;i<(extended?15500:10500);++i) {
        const float reach=i<7600 ? 20.f : i<10500 ? 57.f : 155.f;
        const float cx=reach*(2*sample()-1),cz=reach*(2*sample()-1);
        const float radius=std::hypot(cx,cz);
        const float k=sample();
        const float size=(.012f+.056f*k*k*k+3.4f*std::max(0.f,k-.974f))*(radius<5 ? .55f : radius<20 ? 1.f : radius<57 ? 2.8f : 5.5f);
        const int group=sample()<.19f ? 3 : 1;
        for (int j=0;j<group;++j) {
            const float a=sample()*6.2831853f;
            const float delta=j ? (2.f+7.f*sample())*size : 0;
            const float x=cx+delta*std::cos(a),z=cz+delta*std::sin(a);
            const float y=float(height(x,z));
            const float w=size*(j ? .2f+.4f*sample() : 1.f);
            const float h=w*(.22f+.81f*sample()),scale=.55f+.44f*sample();
            const float tint=.65f+.35f*sample();
            const uint32_t start=uint32_t(m.vertices.size());
            const uint32_t sides=4+state%3;
            auto emit=[&](r::float3 pos,r::float3 n,float light) {
                r::ModelVertex v{};
                v.pos=pos;
                v.nrm=r::normalize(n);
                const auto t=r::normalize(r::cross({0,0,1},v.nrm));
                v.tangent={t.x,t.y,t.z,1};
                v.color=0xff000000u|0x010101u*uint32_t(255*tint*light);
                m.vertices.push_back(v);
            };
            const float tiltX=sample()-.5f,tiltZ=sample()-.5f;
            // Cut a shoulder below larger crests without moving any neighbours.
            const bool ridge=w>.044f;
            emit({x+w*tiltX,y+h,z+w*tiltZ},{tiltX,1,tiltZ},1);
            for (uint32_t s=0;s<sides;++s) {
                const float theta=a+6.2831853f*(s+.22f*sample())/sides;
                const float dx=std::cos(theta),dz=std::sin(theta);
                const float width=w*(.75f+.35f*sample());
                const auto edge=start+1+s*(ridge?2:1);
                const auto next=start+1+(s+1)%sides*(ridge?2:1);
                if (ridge) {
                    const float cut=.55f+.18f*std::sin(theta*2+a);
                    emit({x+dx*width*.71f,y+h*cut,z+dz*width*scale*.71f},
                         {dx,.78f+cut,dz},.94f);
                    m.indices.insert(m.indices.end(),{edge,next,next+1,edge,next+1,edge+1});
                }
                emit({x+dx*width,y-w*.24f,z+dz*width*scale},{dx,.15f+.3f*sample(),dz},.73f);
                m.indices.insert(m.indices.end(),{start,next,edge});
            }
            ++count;
        }
    }
    auto& p=m.meshes.emplace_back().primitives.emplace_back();
    p.indexCount=uint32_t(m.indices.size());
    p.vertexCount=uint32_t(m.vertices.size());
    p.material=0;
    m.nodes.emplace_back().mesh=0;
    m.finalize();
    std::printf("Lunar gravel: %u fragments, %zu triangles\n",count,m.indices.size()/3);
    return model;
}
}
