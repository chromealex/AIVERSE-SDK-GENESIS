// GPU-TWIN: exempt — static cartographic artwork authored on patch load.
#pragma once
#include "WebGround.h"
#include <fstream>
#include <string>

namespace lunar::flight {
struct CraterLabels {
    struct Label { float x,z,width; std::string name; };
    std::vector<Label> labels;
    aiverse::render::Model mesh;
    bool uploaded=false;

    void clear(aiverse::gfx::Device& dev) {
        if(uploaded)aiverse::render::releaseModel(dev,mesh);
        uploaded=false;
        mesh={};
        labels.clear();
    }
    void build(aiverse::gfx::Device& dev,const WebGround& ground,double lat,double lon) {
        namespace r=aiverse::render;
        constexpr double rad=std::numbers::pi/180.,R=1737400.;
        std::ifstream in("craters.tsv");
        std::vector<Label> candidates;
        double p,l,d;
        std::string name;
        while(in>>p>>l>>d && std::getline(in,name)) {
            p*=rad;l=l*rad-lon;
            const double a=std::cos(p)*std::cos(l);
            const double facing=std::cos(lat)*a+std::sin(lat)*std::sin(p);
            if(facing<.96)continue;
            const float x=float(R*std::cos(p)*std::sin(l));
            const float z=float(R*(std::sin(lat)*a-std::cos(lat)*std::sin(p)));
            const float width=float(d*680);
            if(std::hypot(x,z)<width*5)candidates.push_back({x,z,width,name.substr(1)});
        }
        auto score=[](const Label& a){return std::hypot(a.x,a.z)/a.width;};
        std::sort(candidates.begin(),candidates.end(),[&](auto& a,auto& b){return score(a)<score(b);});
        for(auto& c:candidates) {
            if(std::any_of(labels.begin(),labels.end(),[&](auto& a){
                return std::abs(c.x-a.x)<.54f*(c.width+a.width) &&
                       std::abs(c.z-a.z)<.12f*(c.width+a.width);
            }))continue;
            labels.push_back(c);
            if(labels.size()==12)break;
        }
        if(labels.empty())return;
        mesh.path="genesis/lunar/crater-labels";
        mesh.batching.autoLod=false;
        mesh.nodes.emplace_back().mesh=0;
        auto& parts=mesh.meshes.emplace_back().primitives;
        for(auto& c:labels) {
            auto& image=mesh.images.emplace_back();
            image.width=512; image.height=96;
            image.rgba.resize(512*96*4);
            EM_ASM({
                const tile=document.createElement("canvas");
                tile.width=512; tile.height=96;
                const ctx=tile.getContext("2d");
                const text=UTF8ToString($0);
                ctx.font="500 62px system-ui";
                ctx.textAlign="center";ctx.textBaseline="middle";
                ctx.lineWidth=4;ctx.strokeStyle="rgba(0,0,0,0.65)";
                ctx.strokeText(text,256,48,480);
                ctx.fillStyle="#fff6de";ctx.fillText(text,256,48,480);
                HEAPU8.set(ctx.getImageData(0,0,512,96).data,$1);
            },c.name.c_str(),image.rgba.data());
            auto& part=parts.emplace_back();
            part.material=int(mesh.materials.size());
            auto& mat=mesh.materials.emplace_back();
            mat.shading=r::ShadingModel::Unlit;
            mat.alpha=r::AlphaMode::Blend;
            mat.baseTex=part.material;
            mat.doubleSided=true;
            mat.vertexColors=mat.castShadow=mat.receiveShadow=false;
            mat.baseColor={1,1,1,.4f};
            part.firstVertex=uint32_t(mesh.vertices.size());
            part.firstIndex=uint32_t(mesh.indices.size());
            constexpr unsigned nx=96,nz=18;
            for(unsigned j=0;j<=nz;++j)for(unsigned i=0;i<=nx;++i) {
                const float u=float(i)/nx,v=float(j)/nz;
                const float x=c.x+c.width*(u-.5f),z=c.z+c.width*(v-.5f)*nz/nx;
                const auto k=uint32_t(mesh.vertices.size());
                auto& node=mesh.vertices.emplace_back();
                node.pos={x,float(ground.height(x,z))+c.width*.0012f,z};
                node.nrm={0,1,0};node.tangent={1,0,0,1};node.uv={u,v};
                if(i&&j)mesh.indices.insert(mesh.indices.end(),{k-nx-2,k-1,k,k-nx-2,k,k-nx-1});
            }
            part.indexCount=nx*nz*6;
            part.vertexCount=(nx+1)*(nz+1);
        }
        mesh.finalize();
        uploaded=r::uploadModel(dev,mesh);
    }
    bool visible(aiverse::render::float3 eye,float units,double distance,float fov,int pixels) {
        if(!uploaded||distance>=WebLocation::localOnly)return false;
        bool any=false;
        for(size_t i=0;i<labels.size();++i) {
            const auto& c=labels[i];
            const float ratio=std::hypot(eye.x/units-c.x,eye.y/units,eye.z/units-c.z)/c.width;
            // Project the inscription (68% of diameter) into the viewport.
            // Suppress unreadable glyphs and text extending beyond the view.
            const float span=1.f/(2*std::tan(fov*.5f)*std::max(.001f,ratio));
            const float minimum=std::max(.115f,88.f/pixels);
            const float alpha=.46f*std::clamp((span-minimum)/.09f,0.f,1.f)*
                std::clamp((1.5f-span)*2.f,0.f,1.f)*
                std::clamp(float((WebLocation::localOnly-distance)/18000),0.f,1.f);
            mesh.materials[i].baseColor.w=alpha;
            any|=alpha>.001f;
        }
        return any;
    }
};
}
