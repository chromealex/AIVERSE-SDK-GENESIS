#pragma once
#include "WebLocation.h"
#include "WebGround.h"
#include "WebBlocks.h"
#include "WebBudget.h"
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
    bool carved=false;   // the mesh is ready and goes to the GPU in the next frame
    aiverse::render::Model mesh;
    void stamp(const WebLocation& patch,Navigation nav,int foot) {
        const double yaw=nav.yaw();
        nav.east+=foot*.115*std::cos(yaw);
        nav.south-=foot*.115*std::sin(yaw);
        if(trail.size()==192)trail.pop_front();
        trail.push_back({patch.target(nav),yaw-.09*foot});
        dirty=true;
    }
    WebGround sculpt;
    double focusX=0,focusZ=0,focusReach=2.;
    bool focused=false;
    int level=0;
    double aimX=0,aimZ=0;
    int held=0;
    bool update(aiverse::gfx::Device& dev,const WebLocation& patch,WebGround& bed,const aiverse::render::Model& ground,
                double x,double z,bool close,double range=.02) {
        if(carved) {
            carved=false;
            if(patch.lat==lat && patch.lon==lon) {
                resident=aiverse::render::uploadModel(dev,mesh);
                if(resident)bed.pressed=&sculpt;
                return true;
            }
            dirty=!trail.empty();
        }
        // Reuse the contact mesh while the aim point stays inside its fine band.
        const bool same=patch.lat==lat && patch.lon==lon && (!resident || bed.pressed);
        // A rebuild takes several phone frames. Wait until the camera settles.
        const double drift=std::hypot(x-aimX,z-aimZ);
        aimX=x;aimZ=z;
        if(WebBudget::phone() && close && !dirty && (same || !resident) && drift>.01 && ++held<15)return false;
        // Wheel ruts refine with every halving of the range to the camera.
        const int next=close && bed.nearWheel(x,z) ? int(std::floor(std::log2(std::clamp(range,.02,4.)))) : level;
        const bool finer=focused && resident && next<level,coarser=next>level+1;
        if(!dirty && !finer && !coarser && same && close && focused && resident && std::hypot(x-focusX,z-focusZ)<focusReach)return false;
        const bool onTrack=close && bed.nearTrack(x,z);
        if(!dirty && !onTrack && !focused && (same || (trail.empty() && !resident)))return false;
        focused=onTrack;
        held=0;
        level=next;
        // Rebuild before the camera leaves the finest part of a rut.
        focusReach=onTrack && bed.nearBoot(x,z) ? .45 : onTrack && bed.nearWheel(x,z) ? std::clamp(1.5*range,.035,1.) : 2.;
        focusX=x;focusZ=z;
        using namespace aiverse::render;
        lat=patch.lat;lon=patch.lon;dirty=false;
        bed.pressed=nullptr;
        const bool first=!resident;
        if(resident)releaseModel(dev,mesh);
        resident=false;
        mesh.vertices.clear();mesh.indices.clear();
        std::vector<WebTracks::Boot> boots;
        for(const auto& step:trail) {
            const double a=step.point.lon-lon,c=std::cos(step.point.lat);
            const double x=WebLocation::moon*c*std::sin(a);
            const double z=WebLocation::moon*(std::sin(lat)*c*std::cos(a)-std::cos(lat)*std::sin(step.point.lat));
            if(std::abs(step.point.lat-lat)>.001 || std::cos(a)<0 || std::hypot(x,z)>58.)continue;
            boots.push_back({x,z,step.yaw});
        }
        if(boots.empty() && !onTrack)return true;
        mesh.path="genesis/eva/terrain";
        mesh.materials=ground.materials;
        mesh.images=ground.images;
        for(auto& image:mesh.images){image.borrowedTexture=true;image.virtualAlphaMask={};}
        mesh.batching.autoLod=false;
        mesh.meshes.resize(1);
        mesh.nodes.resize(1);mesh.nodes[0].mesh=0;
        sculpt.carve(mesh,bed,boots,onTrack?x:boots.back().x,onTrack?z:boots.back().z,std::exp2(level));
        if(WebBudget::phone())WebBlocks::split(mesh);
        // There is nothing to replace on arrival, so the upload may wait a frame.
        if(first) {
            carved=true;
            EM_ASM({Module['craftWake']=true;});
            return false;
        }
        resident=uploadModel(dev,mesh);
        if(resident)bed.pressed=&sculpt;
        return true;
    }
};
}
