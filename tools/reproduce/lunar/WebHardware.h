// GPU-TWIN: exempt — catalogue I/O and lifetime of optional Renderer3D models.
#pragma once
#include "WebLocation.h"
#include "WebGround.h"
#include "engine/render/ModelSurfacePicking.h"
#include "LanderFoil.h"
#include <emscripten.h>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace lunar::flight {
struct WebHardware {
    struct Family {
        std::string kind;
        std::unique_ptr<render::Model> mesh;
        std::vector<render::float3> contacts;
        bool wanted=false;
    };
    struct Site {
        double lat,lon;
        Family* family;
        render::float3 position{};
        bool near=false;
        int pad=-1;
        float markerHeight=0;
        render::mat4 attitude=render::mat4::identity();
    };
    std::map<std::string,Family> families;
    std::vector<Site> sites;
    int selected=-1;
    double initialRange=0;

    void init() {
        const int count=EM_ASM_INT({return Module['sites'].length;});
        for(int i=0;i<count;++i) {
            char name[32]{};
            EM_ASM({
                const key=Module['sites'][$0][5];
                if(Module['hardware'][key]) for(let j=0;j<key.length && j<31;++j) HEAPU8[$1+j]=key.charCodeAt(j);
            },i,name);
            Family* family=nullptr;
            if (*name) {
                family=&families[name];
                family->kind=name;
            }
            sites.push_back({EM_ASM_DOUBLE({return Module['sites'][$0][2];},i)*WebLocation::rad,
                             EM_ASM_DOUBLE({return Module['sites'][$0][3];},i)*WebLocation::rad,family});
        }
        selected=EM_ASM_INT({return Module['startSite'];});
        if(selected>=0) initialRange=EM_ASM_DOUBLE({return Module['siteRange'];});
    }

    // Radius of the support polygon including foot plates or treads.
    // Antennas, probes and cables do not define the landing plane.
    static float radius(const std::string& kind) {
        static const std::map<std::string,float> radii{
            {"impact",3.7f},{"lm",4.45f},{"lm11",4.45f},{"surveyor",2.46f},{"blue_ghost",2.62f},
            {"change_lander",3.f},{"change_return",3.f},{"nova_c",2.66f},
            {"luna_return",2.53f},{"luna_rover",2.53f},{"vikram",2.3f},
            {"lrv",1.56f},{"lunokhod",1.55f},{"yutu",.98f},{"slim",1.1f},
            {"alsep",2.45f},{"pse",.76f},{"sep",.35f},{"lrrr",.31f}};
        return radii.at(kind);
    }

    void project(const WebLocation& patch,WebGround& ground) {
        ground.footprints.clear();
        const double sl=std::sin(patch.lat),cl=std::cos(patch.lat);
        for(size_t i=0;i<sites.size();++i) {
            auto& site=sites[i];
            const double a=site.lon-patch.lon,along=std::cos(site.lat)*std::cos(a);
            const double north=std::sin(site.lat);
            const double x=WebLocation::moon*std::cos(site.lat)*std::sin(a);
            const double z=WebLocation::moon*(sl*along-cl*north);
            const bool front=cl*along+sl*north>0;
            site.pad=-1;
            site.attitude=render::mat4::identity();
            site.position={float(x),front?0.f:float(-2*WebLocation::moon),float(z)};
            if(front && site.family && std::max(std::abs(x),std::abs(z))<52.) {
                site.pad=int(ground.footprints.size());
                ground.footprints.push_back({float(x),float(z),radius(site.family->kind),(site.family->kind=="lm" || site.family->kind=="lm11"),site.family->kind=="impact"});
                ground.footprints.back().rover=site.family->kind=="lunokhod" || site.family->kind=="yutu";
                ground.footprints.back().phase=float(std::remainder(site.lat*1729.+site.lon*3011.,6.283185307));
            }
        }
    }

    void anchor(const WebGround& ground) {
        for(size_t i=0;i<sites.size();++i) {
            auto& site=sites[i];
            auto& [x,y,z]=site.position;
            if(y==0 && std::hypot(x,z)<1000000.) y=float(ground.height(x,z));
            else y=float(-2*WebLocation::moon);
            if(site.pad>=0) {
                const auto& base=ground.footprints[site.pad];
                // The centre can contain a bootprint or displaced rim. The four
                // protected pads share the fitted plane, not that centre sample.
                if(base.fourPads)y=base.y;
                site.attitude=base.pose();
                const bool platform=site.family->kind=="luna_rover" || site.family->kind=="change_lander";
                if(platform || base.rover)
                    site.attitude=site.attitude*render::mat4::rotateY(ground.wheelYaw(x,z,platform));
                if(base.rover) {
                    const bool six=site.family->kind=="yutu";
                    const float gauge=six?.62f:.8f;
                    float drop=0;
                    for(float side:{-gauge,gauge})for(int j=0;j<(six?3:4);++j) {
                        auto v=site.attitude.transformPoint({side,0,six?.55f*(j-1):.74f*(j-1.5f)});
                        drop=std::min(drop,float(ground.height(x+v.x,z+v.z))-y-v.y);
                    }
                    y+=drop;
                }
                // Pin the marker to the floor, place the debris at rim grade.
                if(base.impact)site.attitude=render::mat4::translate({0,base.y-y,0})*
                    site.attitude*render::mat4::rotateY(base.phase);
            }
            site.markerHeight=site.pad>=0 && ground.footprints[site.pad].rover?.45f:0.f;
            EM_ASM({Module['sites'][$0][7]=$1;},i,y+site.markerHeight);
        }
    }

    // One resident mesh per family, shared by all nearby entities.
    // Called after the previous submission fence completes.
    template<class Load>
    bool update(gfx::Device& dev,render::float3 eye,bool active,Load load,bool suit=false,bool tracking=false) {
        for(auto& [key,f]:families) f.wanted=false;
        families["suit"].wanted=suit;
        families["lro"].wanted=tracking;
        for(auto& s:sites) {
            s.near=active && s.family && render::length(eye-s.position)<(s.near?3000.f:2000.f);
            if(s.near) s.family->wanted=true;
        }
        bool changed=false;
        for(auto& [key,f]:families) {
            if(f.mesh && !f.wanted) {
                render::releaseModel(dev,*f.mesh);
                f.mesh.reset();
                changed=true;
            }
            if(f.mesh) continue;
            const int ready=EM_ASM_INT({return Module['requireCraft'](UTF8ToString($0),$1);},
                                        key.c_str(),int(f.wanted));
            if(!ready) continue;
            auto model=load("craft/"+key+".glb");
            EM_ASM({Module['consumeCraft'](UTF8ToString($0));},key.c_str());
            // Retain picking geometry only for resident families. Release image pixels at upload.
            f.contacts.clear();
            const auto r=(key=="suit" || key=="lro")?0.f:radius(key);
            if(model && key!="lro") for(const auto& v:model->vertices)
                if(v.pos.y<=.001f && std::hypot(v.pos.x,v.pos.z)<=r)
                    f.contacts.push_back(v.pos);
            if(model && key=="suit")for(auto& node:model->nodes)node.runtimeMutable=true;
            if(!model || ((key=="lm" || key=="lm11") && !lunar::pleatLander(*model)) || !render::uploadModel(dev,*model,false,true,true)) {
                EM_ASM({Module['failedCraft'](UTF8ToString($0));},key.c_str());
                continue;
            }
            f.mesh=std::move(model);
            changed=true;
        }
        return changed;
    }

    // HUD only. Reuse the collision surface and engine rigid picking. Only
    // test in-frame sites on a changed view, never read back the GPU depth.
    bool inSight(const WebGround& ground,render::float3 eye,size_t i) const {
        if(i>=sites.size()) return false;
        const auto& target=sites[i];
        const auto delta=target.position+render::float3{0,target.markerHeight,0}-eye;
        const float range=render::length(delta);
        if(!(range>.001f)) return false;
        // Walk from both ends, where a small near-field ridge matters most.
        // Ground samples are on the same triangles as the marker's anchor.
        const double span=std::hypot(double(delta.x),double(delta.z));
        for(double step=.01;step<span*.55;step=step*1.065+.012) {
            for(double t:{step/span,1.-step/span}) {
                const double y=ground.height(eye.x+t*delta.x,eye.z+t*delta.z);
                if(y>eye.y+t*delta.y+.002) return false;
            }
        }
        const auto dir=delta*(1.f/range);
        for(const auto& site:sites) {
            // Seeing the target's own body counts as seeing the target.
            if((site.lat==target.lat && site.lon==target.lon) || !site.near || !site.family->mesh) continue;
            const auto& model=*site.family->mesh;
            const auto world=render::mat4::translate(site.position)*site.attitude;
            if(render::rayModelBounds(eye,dir,model.boundsMin,model.boundsMax,world,range) &&
               render::pickModelSurface(model,world,eye,dir).distance<range) return false;
        }
        return true;
    }

    // Inspect the decoded contact vertices against the same triangles
    // used for ground collision. Only on selection or model arrival.
    void checkContact(const WebGround& ground) const {
        if(selected<0) return;
        const auto& s=sites[selected];
        if(s.pad<0 || !s.family->mesh) return;
        int count=0;
        float gap=0,depth=0;
        for(const auto& v:s.family->contacts) {
            const auto p=s.position+s.attitude.transformPoint(v);
            const float delta=p.y-float(ground.height(p.x,p.z));
            gap=std::max(gap,delta);
            depth=std::max(depth,-delta);
            ++count;
        }
        EM_ASM({Module['canvas'].dataset.contact=JSON.stringify([$0,$1,$2,$3]);},selected,count,gap,depth);
    }

    void release(gfx::Device& dev) {
        for(auto& [key,f]:families) if(f.mesh) render::releaseModel(dev,*f.mesh);
    }
};
}
