// GPU-TWIN: exempt — catalogue I/O and lifetime of optional Renderer3D models.
#pragma once
#include "WebLocation.h"
#include "WebGround.h"
#include "engine/render/ModelSurfacePicking.h"
#include "engine/render/ModelTextureCache.h"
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
        // A model on its way to the GPU: one step a frame, see arrive().
        std::unique_ptr<render::Model> pending;
        int step=0;
    };
    struct Site {
        double lat,lon;
        Family* family;
        render::float3 position{};
        bool near=false;
        int pad=-1;
        float markerHeight=0;
        render::mat4 attitude=render::mat4::identity();
        // A lander that came to rest on its side, relative to its model.
        float tilt=0;
        bool leaned=false;
        render::mat4 lean=render::mat4::identity();
        std::vector<render::float3> rest;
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
            sites.back().tilt=float(EM_ASM_DOUBLE({return Module['sites'][$0][14]||0;},i)*WebLocation::rad);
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
            {"pragyan",.52f},{"alsep",2.45f},{"pse",.76f},{"sep",.35f},{"lrrr",.31f}};
        return radii.at(kind);
    }

    // Distance between the axles and their number per side.
    struct Axles { float pitch=0; int count=0; };
    static Axles axles(const std::string& kind) {
        if(kind=="lrv")return {2.29f,2};
        if(kind=="lunokhod")return {.74f,4};
        if(kind=="yutu")return {.55f,3};
        if(kind=="pragyan")return {.29f,3};
        return {};
    }
    // Lay a model over by its reported tilt and centre it on its position.
    static void lean(Site& site,const render::Model& model) {
        using M=render::mat4;
        const bool side=site.tilt>1.2f;
        const float top=model.boundsMax.y;
        const auto lowest=[&](float angle,int part) {
            const auto turn=M::rotateX(angle);
            float low=1e9f;
            for(const auto& v:model.vertices)
                if(part==2 ? std::hypot(v.pos.x,v.pos.z)<1.62f && v.pos.y>.9f : (v.pos.y>.5f*top)==bool(part))
                    low=std::min(low,turn.transformPoint(v.pos).y);
            return low;
        };
        float angle=site.tilt;
        if(side) {
            // The feet reach out further than the hull. Turn on until the
            // upper edge comes down too and the craft rests on both.
            float a=angle,b=angle+.75f;
            for(int i=0;i<18;++i) {
                const float m=.5f*(a+b);
                (lowest(m,1)>lowest(m,0) ? a : b)=m;
            }
            angle=.5f*(a+b);
        }
        // Short of its side the craft sits on the hull, over the broken leg.
        const float low=side ? std::min(lowest(angle,0),lowest(angle,1)) : lowest(angle,2);
        const auto turn=M::rotateX(angle);
        float lo=1e9f,hi=-1e9f;
        for(const auto& v:model.vertices) {
            const float z=turn.transformPoint(v.pos).z;
            lo=std::min(lo,z);hi=std::max(hi,z);
        }
        site.lean=M::translate({0,-low,side?-.5f*(lo+hi):0.f})*turn;
        site.rest.clear();
        for(const auto& v:model.vertices)
            if(std::abs(turn.transformPoint(v.pos).y-low)<.0008f)site.rest.push_back(v.pos);
        site.leaned=true;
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
                ground.footprints.back().rover=axles(site.family->kind).count>0;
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
                const bool platform=site.family->kind=="luna_rover" || site.family->kind=="change_lander" || site.family->kind=="vikram";
                if(platform || base.rover)
                    site.attitude=site.attitude*render::mat4::rotateY(ground.wheelYaw(x,z,platform));
                if(base.rover) {
                    const auto [pitch,count]=axles(site.family->kind);
                    const float gauge=WebTracks::gauge(site.family->kind=="lrv"?2:site.family->kind=="lunokhod"?3:site.family->kind=="yutu"?4:5);
                    float drop=0;
                    for(float side:{-gauge,gauge})for(int j=0;j<count;++j) {
                        auto v=site.attitude.transformPoint({side,0,pitch*(j-.5f*(count-1))});
                        drop=std::min(drop,float(ground.height(x+v.x,z+v.z))-y-v.y);
                    }
                    y+=drop;
                }
                if(site.leaned)site.attitude=site.attitude*site.lean;
                // Pin the marker to the floor, place the debris at rim grade.
                if(base.impact)site.attitude=render::mat4::translate({0,base.y-y,0})*
                    site.attitude*render::mat4::rotateY(base.phase);
            }
            site.markerHeight=site.pad>=0 && ground.footprints[site.pad].rover?.45f:0.f;
            EM_ASM({Module['sites'][$0][7]=$1;},i,y+site.markerHeight);
        }
    }

    // A lander takes 0.3 s to decode, pleat, simplify and upload. In one frame
    // that stops the flight, so every call does one step: 0 more to do, 1 ready, -1 failed.
    template<class Load>
    int arrive(gfx::Device& dev,const std::string& key,Family& f,Load& load) {
        if(!f.pending) {
            f.step=1;
            f.pending=load("craft/"+key+".glb");
            return f.pending?0:-1;
        }
        auto& model=*f.pending;
        const int step=f.step++;
        if(step==1) {
            // Retain picking geometry only for resident families. Release image pixels at upload.
            f.contacts.clear();
            const auto r=(key=="suit" || key=="lro")?0.f:radius(key);
            if(key!="lro") for(const auto& v:model.vertices)
                if(v.pos.y<=.001f && std::hypot(v.pos.x,v.pos.z)<=r)
                    f.contacts.push_back(v.pos);
            for(auto& s:sites)if(s.family==&f && s.tilt>0 && !s.leaned) {
                lean(s,model);
                if(s.pad>=0)s.attitude=s.attitude*s.lean;
            }
            if(key=="suit")for(auto& node:model.nodes)node.runtimeMutable=true;
            return (key!="lm" && key!="lm11") || lunar::pleatLander(model) ? 0 : -1;
        }
        if(step==2) {
            // At most 63 thousand triangles and only within 3 km: coarser copies cost a long frame and save nothing.
            model.batching.autoLod=false;
            render::prepareModelUpload(model);
            return 0;
        }
        // Then the images one by one. A cut-out depends on its material, so it waits for uploadModel.
        for(size_t i=0;i<model.images.size();++i) {
            auto& image=model.images[i];
            if(image.tex.valid() || image.width<=0 || image.height<=0 || image.nearest)continue;
            bool plain=true;
            for(const auto& m:model.materials)
                if(m.baseTex==int(i) && m.alpha!=render::AlphaMode::Opaque)plain=false;
            if(!plain)continue;
            if(image.textureCache)image.textureCache->upload(dev,image);
            else render::uploadStandaloneImage(dev,image);
            return image.tex.valid()?0:-1;
        }
        return render::uploadModel(dev,model,false,true,true)?1:-1;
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
        bool changed=false,busy=false;
        for(auto& [key,f]:families) {
            if(f.pending && !f.wanted) {
                render::releaseModel(dev,*f.pending);
                f.pending.reset();
            }
            if(f.mesh && !f.wanted) {
                render::releaseModel(dev,*f.mesh);
                f.mesh.reset();
                changed=true;
            }
            if(f.mesh || busy) continue;
            const int ready=EM_ASM_INT({return Module['requireCraft'](UTF8ToString($0),$1);},
                                        key.c_str(),int(f.wanted));
            if(!ready) continue;
            busy=true;
            const double start=emscripten_get_now();
            const int step=f.step;
            const int state=arrive(dev,key,f,load);
            EM_ASM({
                const t=(Module['craftTimes']=Module['craftTimes']||{});
                const k=UTF8ToString($0);
                if(!$1)t[k]=[];
                t[k].push(Math.round($2*10)/10);
                Module['craftWake']=true;
            },key.c_str(),step,emscripten_get_now()-start);
            if(state<0) {
                if(f.pending)render::releaseModel(dev,*f.pending);
                f.pending.reset();
                EM_ASM({Module['failedCraft'](UTF8ToString($0));},key.c_str());
            } else if(state>0) {
                EM_ASM({Module['consumeCraft'](UTF8ToString($0));},key.c_str());
                f.mesh=std::move(f.pending);
                changed=true;
            }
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
        for(const auto& v:s.leaned?s.rest:s.family->contacts) {
            const auto p=s.position+s.attitude.transformPoint(v);
            const float delta=p.y-float(ground.height(p.x,p.z));
            gap=std::max(gap,delta);
            depth=std::max(depth,-delta);
            ++count;
        }
        EM_ASM({Module['canvas'].dataset.contact=JSON.stringify([$0,$1,$2,$3]);},selected,count,gap,depth);
    }

    void release(gfx::Device& dev) {
        for(auto& [key,f]:families) for(auto* mesh:{&f.mesh,&f.pending}) if(*mesh) render::releaseModel(dev,**mesh);
    }
};
}
