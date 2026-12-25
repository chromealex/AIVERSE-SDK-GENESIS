// GPU-TWIN: exempt — static presentation mesh authoring, no simulation.
#pragma once
#include "LunarRocks.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <type_traits>

namespace lunar::flight {
struct GravelBatch {
    uint32_t state=97169431;
    unsigned count=0;
    int next=0;
    int step=1800;   // candidates per call
    // Metres of the landing frame on a chart that outlives it. Stones then
    // belong to cells of the chart and keep their places in the next frame.
    bool fixed=false;
    double x=0,z=0;
    std::unique_ptr<aiverse::render::Model> mesh;
};
// Four populations with one candidate per chart cell. The coarser ones hold
// larger stones and reach further from the landing point.
struct FixedGravel {
    struct Layer { float cell,reach,size; };
    static constexpr Layer layers[]{{.46f,21.f,.85f},{2.1f,60.f,2.8f},{4.4f,155.f,5.5f},{17.f,430.f,11.f}};
    static int side(const Layer& l) { return 2*int(std::ceil(l.reach/l.cell))+1; }
    static int total() {
        int n=0;
        for(const auto& l:layers)n+=side(l)*side(l);
        return n;
    }
    static uint32_t mix(uint32_t x) {
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
        return x^(x>>16);
    }
    // Sets the stream of the stone and its centre in the landing frame.
    static bool pick(int i,double ax,double az,uint32_t& state,float& x,float& z,float& reach,float& size) {
        uint32_t k=0;
        while(i>=side(layers[k])*side(layers[k])) { i-=side(layers[k])*side(layers[k]);++k; }
        const auto& l=layers[k];
        const int n=side(l);
        const double cell=l.cell,a=std::floor(ax/cell)+i%n-n/2,b=std::floor(az/cell)+i/n-n/2;
        state=mix(uint32_t(int64_t(a))*0xd192ed03u^uint32_t(int64_t(b))*0x94d049bbu^(k+1)*0x9e3779b9u)|1u;
        const uint32_t p=mix(state),q=mix(p);
        x=float((a+double(p>>8)/16777216.)*cell-ax);
        z=float((b+double(q>>8)/16777216.)*cell-az);
        reach=l.reach;size=l.size;
        // Thin out towards the end of the reach.
        const float edge=(std::hypot(x,z)/reach-.7f)/.3f;
        return float(q&255u)/255.f>=edge;
    }
};
struct RockBound {
    aiverse::render::float3 centre;
    float radius;
};
// Index range of one stone, for layouts that draw a part of the field.
struct GravelPiece {
    float x,z,size;
    uint32_t first,count;
};
// One stable field on the local tangent plane. A few chips lie near a
// parent stone, with fewer and smaller fragments on the cleared pad.
// The samples are cosmetic and do not locate actual Apollo rocks.
template<class Height,class Exclude=std::nullptr_t>
std::unique_ptr<aiverse::render::Model> gravel(Height height,bool extended=false,
        Exclude exclude=nullptr,std::vector<aiverse::render::float3>* blockers=nullptr,
        std::vector<RockBound>* bounds=nullptr,GravelBatch* batch=nullptr,
        std::vector<GravelPiece>* pieces=nullptr) {
    namespace r=aiverse::render;
    auto model=batch && batch->mesh ? std::move(batch->mesh) : std::make_unique<r::Model>();
    auto& m=*model;
    m.path="genesis/lunar/gravel";
    m.batching.autoLod=false;
    if(m.materials.empty())m.materials.emplace_back();
    auto& mat=m.materials.front();
    mat.name="Regolith fragments";
    mat.baseColor={.275f,.267f,.254f,1};
    mat.roughness=.94f;
    // A caller that asks for the ranges gets the lean stones of the phone.
    m.vertices.reserve(pieces?260000:extended?425000:95000);
    m.indices.reserve(pieces?1050000:extended?2150000:240000);
    uint32_t state=batch ? batch->state : 97169431;
    auto sample=[&] {
        state^=state<<13;
        state^=state>>17;
        state^=state<<5;
        return float(state>>8)*(1.f/16777216);
    };
    unsigned count=batch ? batch->count : 0;
    const int first=batch ? batch->next : 0,total=batch && batch->fixed ? FixedGravel::total() : extended?15500:10500;
    const int stop=batch ? std::min(first+batch->step,total) : total;
    for (int i=first;i<stop;++i) {
        const bool fixed=batch && batch->fixed;
        float reach=i<7600 ? 20.f : i<10500 ? 57.f : 155.f,cx,cz,scaleUp=0;
        if(fixed) {
            if(!FixedGravel::pick(i,batch->x,batch->z,state,cx,cz,reach,scaleUp))continue;
        } else { cx=reach*(2*sample()-1);cz=reach*(2*sample()-1); }
        const float radius=std::hypot(cx,cz);
        const float k=sample();
        const float size=(.012f+.056f*k*k*k+3.4f*std::max(0.f,k-.974f))*
            (fixed ? scaleUp : radius<5 ? .55f : radius<20 ? 1.f : radius<57 ? 2.8f : 5.5f);
        const int group=sample()<.19f ? 3 : 1;
        for (int j=0;j<group;++j) {
            const float a=sample()*6.2831853f;
            const float delta=j ? (2.f+7.f*sample())*size : 0;
            const float x=cx+delta*std::cos(a),z=cz+delta*std::sin(a);
            const float y=float(height(x,z));
            const float w=size*(j ? .2f+.4f*sample() : 1.f);
            const float h=w*(.22f+.81f*sample()),scale=.55f+.44f*sample();
            if(blockers && h>.18f)blockers->push_back({x,w+.28f,z});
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
            if (extended) {
                // Placement and mesh detail use independent streams. Advance
                // the placement stream by the native fan's exact draw count.
                uint32_t key=state^0x9e3779b9u;
                for(uint32_t q=0;q<3*sides;++q) (void)sample();
                if constexpr (!std::is_same_v<Exclude,std::nullptr_t>) {
                    if(exclude(x,z,1.65f*w))continue;
                }
                if(bounds && w>.012f)bounds->push_back({{x,y+.32f*h,z},w});
                auto roll=[&]() {
                    key^=key<<13; key^=key>>17; key^=key<<5;
                    return float(key>>8)*(1.f/16777216);
                };
                // Fixed at generation, independent of lens, tilt and zoom.
                // Only the nearest or largest fragments need a dense rim.
                const float sizeHint=w/std::max(1.f,radius);
                const int detail=sizeHint>.020f||radius<1.6f||(radius<20 && w>.093f) ? 4 :
                    sizeHint>.007f||radius<3.5f||(radius<20 && w>.051f) ? 3 :
                    sizeHint>.0035f||radius<7.f ? 2 : sizeHint>.0018f ? 1 : 0;
                constexpr int segments[]={6,8,10,16,28},layers[]={2,2,4,7,14};
                constexpr int leanSegments[]={5,6,8,12,18},leanLayers[]={2,2,3,5,8};
                const int steps=(pieces?leanSegments:segments)[detail],rows=(pieces?leanLayers:layers)[detail];
                const auto firstIndex=uint32_t(m.indices.size());
                if(fixed) {
                    // A stone modelled in Blender, turned and stretched.
                    constexpr int shown[]={0,1,2,3,4},leanShown[]={0,0,1,2,3};
                    const int kind=int(roll()*LunarRocks::stones)%LunarRocks::stones;
                    const auto& part=LunarRocks::parts[kind][(pieces?leanShown:shown)[detail]];
                    const float cs=std::cos(a),sn=std::sin(a),tall=w*(.62f+.5f*roll()),deep=.72f+.28f*scale;
                    for(uint32_t q=0;q<part.vertices;++q) {
                        const int16_t* p=LunarRocks::points+7*(part.vertex+q);
                        const float X=w*LunarRocks::unit*p[0],Y=LunarRocks::unit*p[1],Z=w*deep*LunarRocks::unit*p[2];
                        const float nx=p[3],ny=p[4]*w/tall,nz=p[5]/deep;
                        auto& v=m.vertices.emplace_back();
                        v.pos={x+cs*X-sn*Z,y+(Y>0?tall:w)*Y,z+sn*X+cs*Z};
                        v.nrm=r::normalize(r::float3{cs*nx-sn*nz,ny,sn*nx+cs*nz});
                        const auto t=r::normalize(r::cross(std::abs(v.nrm.z)>.9f?r::float3{0,1,0}:r::float3{0,0,1},v.nrm));
                        v.tangent={t.x,t.y,t.z,-1};
                        v.uv={v.pos.x,v.pos.z};
                        v.color=0xff000000u|0x010101u*uint32_t(255*std::min(1.f,p[6]/127.f*(.51f+.49f*tint)));
                    }
                    for(uint32_t q=0;q<3*part.triangles;++q)m.indices.push_back(start+LunarRocks::indices[3*part.triangle+q]);
                    if(pieces)pieces->push_back({x,z,w,firstIndex,uint32_t(m.indices.size())-firstIndex});
                    ++count;
                    continue;
                }
                const float phase=roll()*6.2831853f;
                const float cut=.57f+.27f*roll();
                const float skew=.58f+.4f*roll();
                const float lean=.12f+.17f*roll();
                const float cs=std::cos(a),sn=std::sin(a);
                const auto tri=[&](uint32_t A,uint32_t B,uint32_t C) {
                    const auto a=m.vertices[A].pos;
                    const auto ab=m.vertices[B].pos-a,ac=m.vertices[C].pos-a;
                    const auto n=r::cross(ab,ac);
                    const auto dV=m.vertices[A].uv.y;
                    const auto tangent=ac*(m.vertices[B].uv.y-dV)-ab*(m.vertices[C].uv.y-dV);
                    for(auto k:{A,B,C}) {
                        auto& v=m.vertices[k];
                        v.nrm=v.nrm+n;
                        v.tangent.x+=tangent.x;
                        v.tangent.y+=tangent.y;
                        v.tangent.z+=tangent.z;
                    }
                    m.indices.insert(m.indices.end(),{A,B,C});
                };
                // Blunt fractured cap and weathered, embedded skirt. Cutting
                // a plane across the shoulder gives each chip a broken side.
                for (int j=0;j<=rows;++j) {
                    const float u=float(j)/rows;
                    const float ring=std::sin(1.69f*u);
                    for (int i=0;i<(j?steps:1);++i) {
                        const float angle=6.2831853f*(i+.22f*roll())/steps;
                        const float dx=std::cos(angle),dz=std::sin(angle);
                        const float p=std::sin(3*angle+phase),q=std::cos(5*angle-phase);
                        const float fleck=roll()-.5f;
                        float reach=ring*(.93f+.095f*p+.053f*q+.069f*fleck);
                        if (dx>.1f) reach=std::min(reach,(cut+.17f*u)/dx);
                        const float X=dx*reach+tiltX*(1-u)*lean;
                        const float Z=dz*reach+tiltZ*(1-u)*lean;
                        const float vein=std::abs(std::sin(7*X+11*Z+phase));
                        const float height=std::min(.83f+skew*.13f,
                            std::cos(u*1.52f)+.065f*p*ring)+.11f*(tiltX*X+tiltZ*Z)
                            +(.078f*fleck-.115f*std::max(0.f,1-4*vein))*ring;
                        // Taper into the bed over a curved shoulder instead of a
                        // straight drop from the last exposed ring.
                        const float Y=h*height-.31f*w*std::pow(u,8.f);
                        auto& v=m.vertices.emplace_back();
                        v.pos={x+w*(cs*X-sn*Z*scale),y+Y,z+w*(sn*X+cs*Z*scale)};
                        v.nrm={};
                        // Arc length stays monotonic over the shoulder even
                        // where a vertical face folds back below the crest.
                        // A planar chart would stretch grains into streaks.
                        const float arc=std::min(.54f,w*1.6f)*u*(.72f+.25f*scale)+std::max(0.f,-Y);
                        v.uv={x+dx*arc,z+dz*arc*(.54f+.46f*scale)};
                        v.tangent={};
                        const float light=(.99f-.11f*u*u+.15f*fleck-.095f*(1-vein))*(.51f+.49f*tint);
                        auto pigment=[&](float k){return uint32_t(255*std::clamp(k*light,0.f,1.f));};
                        v.color=0xff000000u|pigment(.98f+.03f*p)|(pigment(1)<<8)|(pigment(1.02f-.02f*p)<<16);
                    }
                    if (!j) continue;
                    for (int i=0;i<steps;++i) {
                        const auto a=start+1+(j-1)*steps+i;
                        const auto b=start+1+(j-1)*steps+(i+1)%steps;
                        if (j==1) tri(start,b,a);
                        else { tri(a-steps,b-steps,b); tri(a-steps,b,a); }
                    }
                }
                for(size_t k=start;k<m.vertices.size();++k) {
                    auto& v=m.vertices[k];
                    v.nrm=r::normalize(v.nrm);
                    const r::float3 axis{v.tangent.x,v.tangent.y,v.tangent.z};
                    const auto t=r::normalize(axis-v.nrm*r::dot(axis,v.nrm));
                    v.tangent={t.x,t.y,t.z,-1};
                }
                if(pieces)pieces->push_back({x,z,w,firstIndex,uint32_t(m.indices.size())-firstIndex});
                ++count;
                continue;
            }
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
    if(stop<total) {
        batch->state=state;batch->count=count;batch->next=stop;batch->mesh=std::move(model);
        return {};
    }
    if(batch) { batch->state=GravelBatch{}.state;batch->count=0;batch->next=0;batch->mesh.reset(); }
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
