// GPU-TWIN: exempt — catalogue I/O and lifetime of optional Renderer3D models.
#pragma once
#include "WebLocation.h"
#include "WebGround.h"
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
            {"lm",4.45f},{"surveyor",2.46f},{"blue_ghost",2.62f},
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
                ground.footprints.push_back({float(x),float(z),radius(site.family->kind),site.family->kind=="lm"});
            }
        }
    }

    void anchor(const WebGround& ground) {
        for(size_t i=0;i<sites.size();++i) {
            auto& site=sites[i];
            auto& [x,y,z]=site.position;
            if(y==0 && std::hypot(x,z)<1000000.) y=float(ground.height(x,z));
            else y=float(-2*WebLocation::moon);
            if(site.pad>=0) site.attitude=ground.footprints[site.pad].pose();
            EM_ASM({Module['sites'][$0][7]=$1;},i,y);
        }
    }

    // One resident mesh per family, shared by all nearby entities.
    // Called after the previous submission fence completes.
    template<class Load>
    bool update(gfx::Device& dev,render::float3 eye,bool active,Load load) {
        for(auto& [key,f]:families) f.wanted=false;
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
            // Upload releases CPU vertices. Retain just the contact samples.
            f.contacts.clear();
            const auto r=radius(key);
            if(model) for(const auto& v:model->vertices)
                if(v.pos.y<=.001f && std::hypot(v.pos.x,v.pos.z)<=r)
                    f.contacts.push_back(v.pos);
            if(!model || (key=="lm" && !lunar::pleatLander(*model)) || !render::uploadModel(dev,*model)) {
                EM_ASM({Module['failedCraft'](UTF8ToString($0));},key.c_str());
                continue;
            }
            f.mesh=std::move(model);
            changed=true;
        }
        return changed;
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
