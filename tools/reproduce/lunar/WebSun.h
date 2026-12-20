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
        constexpr int sides=128;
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
                // An isotropic point spread keeps the limb smooth at every
                // exposure without baking a diffraction star into the sky.
                vertex(radius*std::cos(a),radius*std::sin(a),intensity);
                const auto p=first+i,q=first+(i+1)%sides;
                if(first==1) mesh.indices.insert(mesh.indices.end(),{0,p,q});
                else mesh.indices.insert(mesh.indices.end(),{p-sides,p,q,p-sides,q,q-sides});
            }
        };
        ring(.82f,252); ring(.97f,233); ring(1.06f,156);
        ring(1.3f,97); ring(1.7f,55); ring(2.3f,33);
        ring(3.1f,19); ring(4.3f,11); ring(6.f,6);
        ring(8.f,3); ring(10.f,2); ring(13.f,1); ring(20.f,0);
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

// GPU-TWIN: exempt — infrequent colour refresh of a small sky prop.
struct WebEarth {
    aiverse::render::Model mesh;
    double hour=-100;
    bool init(aiverse::gfx::Device& dev) {
        namespace r=aiverse::render;
        mesh.path="genesis/lunar/earth";
        mesh.batching.autoLod=false;
        auto& m=mesh.materials.emplace_back();
        m.shading=r::ShadingModel::Unlit;
        m.doubleSided=m.vertexColors=true;
        m.castShadow=m.receiveShadow=false;
        for(int j=0;j<=64;++j)for(int i=0;i<128;++i) {
            const float p=(32-j)*.049087385f,l=i*.049087385f;
            auto& v=mesh.vertices.emplace_back();
            v.pos=v.nrm={std::cos(p)*std::sin(l),std::cos(p)*std::cos(l),std::sin(p)};
            v.tangent={std::cos(l),-std::sin(l),0,1};
            const unsigned k=j*128+i,h=j*128+(i+1)%128;
            if(j)mesh.indices.insert(mesh.indices.end(),{k-128,h-128,k,k,h-128,h});
        }
        auto& p=mesh.meshes.emplace_back().primitives.emplace_back();
        p.material=0;p.vertexCount=mesh.vertices.size();p.indexCount=mesh.indices.size();
        mesh.nodes.emplace_back().mesh=0;
        mesh.finalize();
        mesh.batching.geometryPoolPolicy=r::Model::Batching::GeometryPoolPolicy::Dedicated;
        return r::uploadModel(dev,mesh,true);
    }
    void phase(aiverse::gfx::Device& dev,double offset,aiverse::render::float3 sun) {
        if(std::abs(hour-offset)<.015)return;
        hour=offset;
        constexpr static unsigned map[]={
#include "EarthSamples.inc"
        };
        for(unsigned k=0;k<mesh.vertices.size();++k) {
            auto& v=mesh.vertices[k];
            const float light=std::sqrt(std::max(0.f,aiverse::render::dot(v.pos,sun)));
            auto channel=[&](int shift) {
                const float f=float((map[k]>>shift)&255)/255;
                return unsigned(255.f*f*f*light);
            };
            v.color=0xff000000u|channel(16)|(channel(8)<<8)|(channel(0)<<16);
        }
        dev.updateBuffer(mesh.vb,mesh.vertices.data(),mesh.vertices.size()*sizeof(mesh.vertices[0]));
    }
};
}
