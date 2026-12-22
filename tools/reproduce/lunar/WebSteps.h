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
    int stage=0;   // the next mesh is on its way, one part a frame; the old one stays on the screen
    aiverse::render::Model mesh;
    void stamp(const WebLocation& patch,Navigation nav,int foot) {
        const double yaw=nav.yaw();
        nav.east+=foot*.115*std::cos(yaw);
        nav.south-=foot*.115*std::sin(yaw);
        if(trail.size()==192)trail.pop_front();
        trail.push_back({patch.target(nav),yaw-.09*foot});
        dirty=true;
    }
    WebGround sculpt,draft;
    aiverse::render::Model next;
    double focusX=0,focusZ=0,focusReach=2.;
    bool focused=false;
    int level=0;
    double aimX=0,aimZ=0;
    int held=0;
    bool update(aiverse::gfx::Device& dev,const WebLocation& patch,WebGround& bed,const aiverse::render::Model& ground,
                double x,double z,bool close,double range=.02) {
        if(stage) {
            if(patch.lat==lat && patch.lon==lon)return advance(dev,bed);
            stage=0;
            dirty=!trail.empty();
        }
        // Reuse the contact mesh while the aim point stays inside its fine band.
        const bool same=patch.lat==lat && patch.lon==lon && (!resident || bed.pressed);
        // A rebuild takes several phone frames. Wait until the camera settles.
        const double drift=std::hypot(x-aimX,z-aimZ);
        aimX=x;aimZ=z;
        if(WebBudget::phone() && close && !dirty && (same || !resident) && drift>.01 && ++held<15)return false;
        // Wheel ruts refine with every halving of the range to the camera.
        const int fine=close && bed.nearWheel(x,z) ? int(std::floor(std::log2(std::clamp(range,.02,4.)))) : level;
        const bool finer=focused && resident && fine<level,coarser=fine>level+1;
        if(!dirty && !finer && !coarser && same && close && focused && resident && std::hypot(x-focusX,z-focusZ)<focusReach)return false;
        const bool onTrack=close && bed.nearTrack(x,z);
        if(!dirty && !onTrack && !focused && (same || (trail.empty() && !resident)))return false;
        focused=onTrack;
        held=0;
        level=fine;
        // Rebuild before the camera leaves the finest part of a rut.
        focusReach=onTrack && bed.nearBoot(x,z) ? .45 : onTrack && bed.nearWheel(x,z) ? std::clamp(1.5*range,.035,1.) : 2.;
        focusX=x;focusZ=z;
        using namespace aiverse::render;
        lat=patch.lat;lon=patch.lon;dirty=false;
        // A new patch has lost its prints: replace them in this frame, or the trail would blink.
        const bool now=resident && !bed.pressed;
        std::vector<WebTracks::Boot> boots;
        for(const auto& step:trail) {
            const double a=step.point.lon-lon,c=std::cos(step.point.lat);
            const double x=WebLocation::moon*c*std::sin(a);
            const double z=WebLocation::moon*(std::sin(lat)*c*std::cos(a)-std::cos(lat)*std::sin(step.point.lat));
            if(std::abs(step.point.lat-lat)>.001 || std::cos(a)<0 || std::hypot(x,z)>58.)continue;
            boots.push_back({x,z,step.yaw});
        }
        if(boots.empty() && !onTrack) {
            bed.pressed=nullptr;
            if(resident)releaseModel(dev,mesh);
            resident=false;
            return true;
        }
        next={};
        next.path="genesis/eva/terrain";
        next.materials=ground.materials;
        next.images=ground.images;
        for(auto& image:next.images){image.borrowedTexture=true;image.virtualAlphaMask={};}
        next.batching.autoLod=false;
        next.meshes.resize(1);
        next.nodes.resize(1);next.nodes[0].mesh=0;
        const double start=emscripten_get_now();
        draft.press(bed,boots,onTrack?x:boots.back().x,onTrack?z:boots.back().z,std::exp2(level));
        stage=1;
        lap(0,start);
        while(now && stage)advance(dev,bed);
        return now;
    }
    // Milliseconds of each part, for the benches (Module.craftTimes).
    static void lap(int part,double start) {
        EM_ASM({
            const t=(Module['craftTimes']=Module['craftTimes']||{});
            if(!$0)t['tracks']=[];
            t['tracks'].push(Math.round($1*10)/10);
            Module['craftWake']=true;
        },part,emscripten_get_now()-start);
    }
    // True once the new mesh is on the screen.
    bool advance(aiverse::gfx::Device& dev,WebGround& bed) {
        using namespace aiverse::render;
        const double start=emscripten_get_now();
        const int part=stage;
        if(stage==1)draft.shape(next,bed);
        else if(stage==2) {
            draft.chart(next,bed);
            if(WebBudget::phone())WebBlocks::split(next);
        } else {
            stage=0;
            // The renderer knows a mesh by its revision: it must never go back.
            const auto shape=mesh.geometryRevision,look=mesh.materialRevision;
            if(resident)releaseModel(dev,mesh);
            next.geometryRevision=std::max(next.geometryRevision,shape)+1;
            next.materialRevision=std::max(next.materialRevision,look)+1;
            mesh=std::move(next);
            std::swap(sculpt,draft);
            resident=uploadModel(dev,mesh);
            bed.pressed=resident?&sculpt:nullptr;
        }
        if(stage)++stage;
        lap(part,start);
        return !stage;
    }
};
}
