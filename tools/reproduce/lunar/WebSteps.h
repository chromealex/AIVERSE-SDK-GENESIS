#pragma once
#include "WebLocation.h"
#include "WebGround.h"
#include <deque>

namespace lunar::flight {
// GPU-TWIN: exempt — bounded presentation mesh authored on foot contact.
// Store spherical positions so a tangent-frame rebase cannot move the trail.
struct WebSteps {
    struct Step { WebLocation::Target point; double yaw; };
    std::deque<Step> trail;
    double lat=10,lon=10,travel=0;
    int side=1;
    bool dirty=false,resident=false;
    aiverse::render::Model mesh;
    void stamp(const WebLocation& patch,Navigation nav,int foot) {
        const double yaw=nav.yaw();
        nav.east+=foot*.115*std::cos(yaw);
        nav.south-=foot*.115*std::sin(yaw);
        if(trail.size()==192)trail.pop_front();
        trail.push_back({patch.target(nav),yaw-.09*foot});
        dirty=true;
    }
    void update(aiverse::gfx::Device& dev,const WebLocation& patch,const WebGround& bed) {
        if(trail.empty() || (!dirty && patch.lat==lat && patch.lon==lon))return;
        using namespace aiverse::render;
        lat=patch.lat;lon=patch.lon;dirty=false;
        if(resident)releaseModel(dev,mesh);
        resident=false;
        mesh.vertices.clear();mesh.indices.clear();
        // Drape the shared sole profile over the real collision triangles.
        for(const auto& step:trail) {
            const double a=step.point.lon-lon,c=std::cos(step.point.lat);
            const double x=WebLocation::moon*c*std::sin(a);
            const double z=WebLocation::moon*(std::sin(lat)*c*std::cos(a)-std::cos(lat)*std::sin(step.point.lat));
            if(std::abs(step.point.lat-lat)>.001 || std::cos(a)<0 || std::hypot(x,z)>58.)continue;
            const double dx=-std::sin(step.yaw),dz=-std::cos(step.yaw);
            for(int j=0;j<=40;j++)for(int i=0;i<=16;i++) {
                const double u=(j-20)*.00825,v=(i-8)*.010;
                const auto p=WebTracks::boot(u,v);
                const double X=x+dx*u-dz*v,Z=z+dz*u+dx*v;
                const auto k=uint32_t(mesh.vertices.size());
                ModelVertex vert{};
                vert.pos={float(X),float(bed.height(X,Z))+.0025f+std::max(0.f,p.lift+.016f)*.16f,float(Z)};
                vert.nrm={0,1,0};vert.tangent={1,0,0,1};
                const unsigned tint=unsigned(std::clamp(90.f*p.shade,24.f,170.f));
                vert.color=0xff000000u|0x010101u*tint;
                mesh.vertices.push_back(vert);
                if(i && j && WebTracks::boot(u-.004125,v-.005).lift<0)
                    mesh.indices.insert(mesh.indices.end(),{k-18,k-1,k,k-18,k,k-17});
            }
        }
        if(mesh.indices.empty())return;
        mesh.path="genesis/eva/steps";
        mesh.materials.resize(1);
        auto& m=mesh.materials[0];
        m.doubleSided=true;m.castShadow=false;m.vertexColors=true;
        m.baseColor={.25f,.245f,.24f,1};
        mesh.meshes.resize(1);
        auto& parts=mesh.meshes[0].primitives;
        parts.clear();auto& p=parts.emplace_back();
        p.material=0;p.indexCount=mesh.indices.size();p.vertexCount=mesh.vertices.size();
        mesh.nodes.resize(1);mesh.nodes[0].mesh=0;
        mesh.markGeometryChanged();mesh.finalize();
        resident=uploadModel(dev,mesh);
    }
};
}
