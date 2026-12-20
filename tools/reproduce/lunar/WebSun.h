// GPU-TWIN: exempt — static celestial mesh and camera-relative placement.
#pragma once
#include "LunarSky.h"
#include "engine/render/Renderer3D.h"

namespace lunar::flight {
inline auto webSky(double latitude,double units,bool visible) {
    auto sky=lunarSky(latitude,units,visible);
    // PRISMA's atmospheric disk is only evaluated on rays that intersect
    // the atmosphere. Use one solar image for surface and space instead.
    sky.sunRadiance=0;
    return sky;
}

struct WebSun {
    aiverse::render::Model mesh;
    bool init(aiverse::gfx::Device& dev) {
        namespace r=aiverse::render;
        mesh.path="genesis/lunar/sun";
        mesh.batching.autoLod=false;
        auto& m=mesh.materials.emplace_back();
        m.shading=r::ShadingModel::Unlit;
        m.baseColor={3.8f,3.54f,3.42f,1.f};
        m.doubleSided=m.vertexColors=true;
        m.castShadow=m.receiveShadow=false;
        // An opaque radiance profile writes depth so the later PRISMA sky
        // does not replace the corona. Actual scene depth clips each ray.
        // Match the angular radius of PRISMA's Sun. The dim outer rings
        // represent camera glare, not light diffusion in a lunar atmosphere.
        constexpr int sides=384;
        auto vertex=[&](float x,float y,uint32_t intensity) {
            auto& v=mesh.vertices.emplace_back();
            v.pos={x,y,0};
            v.nrm={0,0,1};
            v.tangent={1,0,0,1};
            v.color=0xff000000u|0x010101u*intensity;
        };
        vertex(0,0,255);
        auto ring=[&](float radius,uint32_t intensity) {
            const auto first=uint32_t(mesh.vertices.size());
            for(int i=0;i<sides;++i) {
                const float a=6.28318530718f*i/sides;
                // Irregular, opposing optical spikes. Keep the disk circular.
                const unsigned k=unsigned(i%(sides/2));
                const unsigned hash=(k*747796405u+2891336453u)^(k*277803737u);
                const float spike=k%16==0 ? 1.f : k%3==0 ? .22f+.52f*float(hash%97)/97.f : 0.f;
                const float reach=radius+std::max(0.f,radius-1.1f)*spike*1.35f;
                vertex(reach*std::cos(a),reach*std::sin(a),intensity);
                const auto p=first+i,q=first+(i+1)%sides;
                if(first==1) mesh.indices.insert(mesh.indices.end(),{0,p,q});
                else mesh.indices.insert(mesh.indices.end(),{p-sides,p,q,p-sides,q,q-sides});
            }
        };
        ring(.82f,244); ring(.97f,188); ring(1.05f,62);
        ring(1.28f,43); ring(1.75f,23); ring(2.55f,11);
        ring(4.f,5); ring(6.f,2); ring(9.f,0);
        auto& primitive=mesh.meshes.emplace_back().primitives.emplace_back();
        primitive.material=0;
        primitive.vertexCount=uint32_t(mesh.vertices.size());
        primitive.indexCount=uint32_t(mesh.indices.size());
        mesh.nodes.emplace_back().mesh=0;
        mesh.finalize();
        return r::uploadModel(dev,mesh);
    }
    bool place(aiverse::render::ModelDraw& draw,const aiverse::render::Camera3D& camera,
               aiverse::render::float3 direction) const {
        namespace r=aiverse::render;
        const auto sun=r::normalize(direction);
        const auto eye=camera.eye();
        if (r::dot(camera.target-eye,sun)<=0.f) return false;
        const auto axis=std::abs(sun.y)<.98f ? r::float3{0,1,0}:r::float3{1,0,0};
        const auto right=r::normalize(r::cross(sun,axis));
        const auto up=r::cross(right,sun);
        const float reach=.78f*camera.zFar;
        const float radius=reach*std::tan(.00465f);
        const auto centre=eye+sun*reach;
        auto& t=draw.world;
        t=r::mat4::identity();
        auto column=[&](int i,r::float3 v){ t.at(0,i)=v.x;t.at(1,i)=v.y;t.at(2,i)=v.z; };
        column(0,right*radius); column(1,up*radius);
        column(2,sun*(-radius)); column(3,centre);
        draw.flags=r::kDrawUnlit|r::kDrawNoCastShadow|r::kDrawNoReceiveShadow;
        return true;
    }
    void release(aiverse::gfx::Device& dev) { aiverse::render::releaseModel(dev,mesh); }
};
}
