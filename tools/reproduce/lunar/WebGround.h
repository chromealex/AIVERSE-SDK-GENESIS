// GPU-TWIN: exempt — static mesh decoding for presentation. Renderer3D
// owns filtered material sampling and all dynamic surface shading.
#pragma once
#include "LunarSoil.h"
#include "WebRegion.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>

namespace lunar::flight {
class WebGround {
    static constexpr int n=513;
    std::vector<float> axis,heights;

    using Finish = std::vector<aiverse::render::Material>;
public:
    // The browser uses baked colour and tangent normals, avoiding expensive
    // analytic grain shader compilation. Fixed integer UV multipliers keep
    // each material locked to the ground during camera motion.
    static int detail(double metres) {
        return metres>120 ? 0 : metres>.85 ? 1 : metres>.105 ? 2 : 3;
    }

    static void finishes(const aiverse::render::Model& m,Finish& bare,Finish& appearance,
                         Finish& closeDust,Finish& grains) {
        appearance=m.materials;
        bare=appearance;
        bare.front().normalTex=-1;
        closeDust=appearance;
        closeDust.front()=m.materials[1];
        closeDust.front().uvScale={16.f,16.f};   // 204.8 mm
        grains=closeDust;
        grains.front().uvScale={128.f,128.f};    // 25.6 mm
    }

    bool build(aiverse::render::Model& m) {
        namespace r=aiverse::render;
        if (m.meshes.size()!=1 || m.materials.size()!=2 || m.nodes.size()!=1) return false;
        // Emscripten is little endian, matching landing_heights().
        std::ifstream input("landing.bin",std::ios::binary);
        axis.resize(n);
        std::vector<int16_t> relief(n*n);
        if (!input.read(reinterpret_cast<char*>(axis.data()),n*sizeof(float)) ||
            !input.read(reinterpret_cast<char*>(relief.data()),n*n*sizeof(int16_t)) ||
            input.peek()!=std::char_traits<char>::eof()) return false;
        if (axis.front()!=-768 || axis.back()!=768) return false;
        for (int i=1;i<n;++i) if (!(axis[i]>axis[i-1])) return false;
        heights.resize(n*n);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float x=axis[i],z=axis[j];
            heights[j*n+i]=.002f*relief[j*n+i]+mareRelief(x,z)-(x*x+z*z)/(2*1737400.f);
        }
        m.batching.autoLod=false;
        const auto profile=regolith::soil();
        for (auto& material:m.materials) {
            if (material.baseTex<0 || material.normalTex<0) return false;
            material.macro={};
        }
        m.vertices.assign(n*n,{});
        m.indices.clear();
        m.indices.reserve(6*(n-1)*(n-1));
        // A continuous map with a gently varying Jacobian. Unlike random
        // per-cell rotations, the chart never cuts across a triangle edge.
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float x=axis[i],z=axis[j];
            const unsigned k=j*n+i;
            auto& v=m.vertices[k];
            v.pos={x,heights[k],z};
            // Turn the last strip under the regional grid. Keep the
            // shading normals on the continuous, undisplaced boundary.
            if (!i || !j || i==n-1 || j==n-1) v.pos.y-=3.f;
            const int a=std::max(i-1,0),b=std::min(i+1,n-1);
            const int c=std::max(j-1,0),d=std::min(j+1,n-1);
            const float dx=(heights[j*n+b]-heights[j*n+a])/(axis[b]-axis[a]);
            const float dz=(heights[d*n+i]-heights[c*n+i])/(axis[d]-axis[c]);
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const float s=.17f*x+.21f*z,t=.19f*z-.23f*x;
            const float u=x+.35f*z+.73f*std::sin(s)+.17f*std::sin(.81f*z);
            const float w=z-.35f*x+.65f*std::sin(t)+.15f*std::sin(.93f*x);
            v.uv={.5f+u/profile.tileMetresU,.5f+w/profile.tileMetresV};
            const float wx=-.35f-.1495f*std::cos(t)+.1395f*std::cos(.93f*x);
            const float wz=1+.1235f*std::cos(t);
            const auto tangent=r::normalize(r::float3{wz,dx*wz-dz*wx,-wx});
            v.tangent={tangent.x,tangent.y,tangent.z,-1};
            // Darken local hollows with the same relief used for lighting.
            const float neighbourhood=.25f*(heights[j*n+b]+heights[j*n+a]+heights[c*n+i]+heights[d*n+i]);
            const float local=(heights[k]-neighbourhood)/std::max(.375f,.25f*(axis[b]-axis[a]+axis[d]-axis[c]));
            const float tint=.836f+.052f*std::sin(s+std::sin(.53f*x))+.035f*std::cos(t)+.63f*local;
            v.color=0xff000000u|0x010101u*uint32_t(255*std::clamp(tint,.52f,1.f));
            if (i<n-1 && j<n-1) m.indices.insert(m.indices.end(),{k,k+n,k+1,k+1,k+n,k+n+1});
        }
        m.meshes[0]={};
        auto& p=m.meshes[0].primitives.emplace_back();
        p.material=0;
        p.indexCount=uint32_t(m.indices.size());
        p.vertexCount=uint32_t(m.vertices.size());
        m.finalize();
        return true;
    }

    // Sample the exact two triangles uploaded above. The camera and gravel
    // use this same surface after upload releases the CPU-side vertex data.
    double height(double x,double z) const {
        if (heights.empty()) return 0;
        auto cell=[&](double v) {
            const int upper=int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin());
            return std::clamp(upper,1,n-1)-1;
        };
        const int i=cell(x),j=cell(z),a=i+n*j;
        const double s=std::clamp((x-axis[i])/(axis[i+1]-axis[i]),0.,1.);
        const double t=std::clamp((z-axis[j])/(axis[j+1]-axis[j]),0.,1.);
        if (s+t<=1) return heights[a]*(1-s-t)+heights[a+1]*s+heights[a+n]*t;
        return heights[a+n+1]*(s+t-1)+heights[a+1]*(1-t)+heights[a+n]*(1-s);
    }
};
}
