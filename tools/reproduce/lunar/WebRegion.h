// GPU-TWIN: exempt — static presentation mesh authoring for the lunar fly-in.
#pragma once
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace lunar::flight {
// The two grids have different spacing. Sample the same field on both
// sides of the overlap, including impacts whose rims straddle the join.
inline float mareRelief(float x,float z) {
    const float edge=std::max(std::abs(x),std::abs(z));
    if (edge<=380 || edge>=1560) return 0;
    const float w=std::clamp(std::min((edge-380)/320,(1560-edge)/700),0.f,1.f);
    float h=3.1f*std::sin(.019f*x+.013f*z+std::sin(.017f*z))
           +2.5f*std::cos(.016f*x-.022f*z)+1.4f*std::sin(.045f*z+.037f*x);
    for (float scale:{125.f,310.f}) {
        const float u=x/scale,v=z/scale;
        const int a=int(std::floor(u)),b=int(std::floor(v));
        for (int i=a-1;i<=a+1;++i) for (int j=b-1;j<=b+1;++j) {
            uint32_t bits=uint32_t(i)*0xd192ed03u+uint32_t(j)*0x94d049bbu+37u;
            bits^=bits>>16; bits*=0x7feb352du; bits^=bits>>15;
            const float dx=u-i-float(bits&1023)/1024;
            const float dz=v-j-float((bits>>10)&1023)/1024;
            const float r=.22f+.34f*float(bits>>20)/4096;
            const float q=((dx+.13f*dz)*(dx+.13f*dz)+dz*dz)/(r*r);
            if (q>=2.25f) continue;
            const float rim=std::max(0.f,1-2.5f*std::abs(std::sqrt(q)-1.04f));
            h+=.17f*r*scale*(.29f*rim*rim-std::max(0.f,1-q));
        }
    }
    return h*w*w*(3-2*w);
}

inline std::unique_ptr<aiverse::render::Model> webRegion() {
    namespace r=aiverse::render;
    constexpr int spokes=576, bands=280;
    constexpr double radius=1737400.,tau=6.283185307179586;
    auto model=std::make_unique<r::Model>();
    auto& m=*model;
    m.path="genesis/lunar/mare";
    m.batching.autoLod=false;
    auto& dust=m.materials.emplace_back();
    dust.baseColor={.31f,.304f,.298f,1};
    dust.roughness=.97f;
    m.vertices.resize((bands+1)*spokes);
    m.indices.reserve(6*bands*spokes);
    auto at=[](int i,int j) {return uint32_t(i*spokes+(j+spokes)%spokes);};
    auto smooth=[](float x) {
        const float u=std::clamp(x,0.f,1.f);
        return u*u*(3-2*u);
    };
    uint32_t seed=0x9ca8391u;
    auto sample=[&] {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>8)/16777216.f;
    };
    // Ease a square skirt into circles. Logarithmic spacing keeps a similar
    // sampling density during the fly-in. All heights are site-local metres.
    for (int j=0;j<spokes;++j) {
        const double x=std::cos(j*tau/spokes),z=std::sin(j*tau/spokes);
        const double square=1/std::max(std::abs(x),std::abs(z));
        for (int i=0;i<=bands;++i) {
            const double span=i<3 ? 740+14*i : 768*std::pow(1050000./768,(i-2.)/(bands-2));
            const double d=span*(1+(square-1)*(1-smooth(float(i-2)/50)));
            const double drop=d*d/(radius+std::sqrt(radius*radius-d*d));
            auto& v=m.vertices[at(i,j)];
            v.pos={float(x*d),float(-drop),float(z*d)};
            if (i==0) v.pos.y-=3.f;
            if (i==bands) v.pos.y-=12000.f;
            if (i) {
                const auto a=at(i-1,j),b=at(i-1,j+1),c=at(i,j),e=at(i,j+1);
                m.indices.insert(m.indices.end(),{a,b,c,c,b,e});
            }
        }
    }
    // Stamp finite-support craters in world metres. Random centres, rim
    // skew and overlapping ages avoid a repeated material or crater tile.
    std::vector<float> pigment(m.vertices.size(),.80f);
    for (int n=0;n<1250;++n) {
        const int row=3+int(sample()*(bands-3)),col=int(sample()*spokes);
        const auto center=m.vertices[at(row,col)].pos;
        const float dist=std::hypot(center.x,center.z);
        const float f=sample(),w=dist*(.031f+.097f*f*f*f);
        const float skew=.24f*(sample()-.5f),stretch=.85f+.3f*sample();
        const float age=sample(),depth=std::min(3100.f,w*(.105f-.083f*age));
        const int extent=3+int(220*w/dist);
        for (int i=std::max(3,row-extent);i<=std::min(bands-1,row+extent);++i)
            for (int j=col-extent;j<=col+extent;++j) {
                const auto id=at(i,j);
                auto& p=m.vertices[id].pos;
                const float u=(p.x-center.x)/w,v=(p.z-center.z)/w;
                const float q=(u+skew*v)*(u+skew*v)+v*v*stretch*stretch;
                if (q>=2.56f) continue;
                const float t=std::sqrt(q),rim=std::max(0.f,1-std::abs(t-1.04f)*2.1f);
                const float bowl=std::max(0.f,1-q);
                const float h=.34f*rim*rim-bowl;
                p.y+=depth*h;
                pigment[id]+=.09f*h+.04f*(age-.5f)*(1-q/2.56f);
            }
    }
    for (int i=0;i<=bands;++i) for (int j=0;j<spokes;++j) {
        const auto id=at(i,j);
        auto& v=m.vertices[id];
        const float fade=smooth((i-2)/15.f)*smooth((bands-1-i)/20.f);
        const float d2=v.pos.x*v.pos.x+v.pos.z*v.pos.z;
        const float y=float(-d2/(radius+std::sqrt(radius*radius-d2)));
        if (i>0 && i<bands)
            v.pos.y=y+fade*(v.pos.y-y+.00063f*std::sqrt(d2)*(sample()-.5f));
        v.pos.y+=mareRelief(v.pos.x,v.pos.z);
        const float gray=.8f+fade*(pigment[id]-.80f+.065f*(sample()-.5f));
        v.color=0xff000000u|0x010101u*uint32_t(255*std::clamp(gray,.42f,1.f));
    }
    for (int i=0;i<=bands;++i) for (int j=0;j<spokes;++j) {
        auto& v=m.vertices[at(i,j)];
        const auto across=m.vertices[at(i,j+1)].pos-m.vertices[at(i,j-1)].pos;
        const auto radial=m.vertices[at(std::min(i+1,bands-1),j)].pos-
                          m.vertices[at(std::max(i-1,1),j)].pos;
        v.nrm=(i==0 || i==bands) ? r::float3{0,1,0} : r::normalize(r::cross(across,radial));
        // Shared detail spans progressively larger terrain features out
        // toward the limb. Coordinates stay anchored through the descent.
        const float x=v.pos.x,z=v.pos.z;
        const float tile=950.f*std::pow(std::hypot(x,z)/1000.f,.63f);
        v.uv={(x+.24f*z)/tile+.17f*std::sin(z/tile),
              (z-.24f*x)/tile+.15f*std::cos(x/tile)};
        const auto t=r::normalize(r::cross(v.nrm,r::float3{-.24f,0,1}));
        v.tangent={t.x,t.y,t.z,-1};
    }
    auto& prim=m.meshes.emplace_back().primitives.emplace_back();
    prim.material=0;
    prim.indexCount=uint32_t(m.indices.size());
    prim.vertexCount=uint32_t(m.vertices.size());
    m.nodes.emplace_back().mesh=0;
    m.finalize();
    return model;
}
}
