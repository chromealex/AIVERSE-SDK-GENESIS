// Direct-to-scene HTML5 build of the Apollo 11 landing site.
// GPU-TWIN: exempt — asset I/O, camera placement and existing rendering services.
#include "WebBudget.h"
#include "FlightCamera.h"
#include "WebSun.h"
#include "WebLamps.h"
#include "WebLocation.h"
#include "WebAtlas.h"
#include "WebTerrainUV.h"
#include "WebGrains.h"
#include "WebStrata.h"
#include "WebRegion.h"
#include "WebShadows.h"
#include "LanderFoil.h"
#include "LunarGravel.h"
#include "WebBlocks.h"
#include "WebLean.h"
#include "engine/core/ECS.h"
#include "engine/render/Model.h"
#include "engine/render/Prisma.h"
#ifdef AIVERSE_WITH_WEBGPU
#include "engine/render/SunShadowCasterPages.h"
#endif
#include "engine/render/Renderer3D.h"

#include <emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <cstring>
#include "WebOrbit.h"
#include "WebHardware.h"
#include "WebSuit.h"
#include "WebSteps.h"
#include "WebRoutes.h"
#include "WebCraterLabels.h"
#include <memory>

extern "C" EMSCRIPTEN_KEEPALIVE int lunarSiteVisible(
    const lunar::flight::WebHardware* hardware,const lunar::flight::WebGround* ground,
    float x,float y,float z,int index) {
    return hardware->inSight(*ground,{x,y,z},index);
}

namespace {
using namespace aiverse;
using namespace lunar::flight;
struct Body { render::Model* model; int site=-1; };

struct Apollo {
    World world;
    Entity view,walker;
    bool syncClock=true;
    int clockMinute=-1;
    // The session clock is anchored once, even when a pick changes the tangent frame.
    double clockLongitude=WebLocation::b;
    Pilot pilot{true};
    WebLocation location,patch;
    double trackRange=0;
    WebStrata strata;
    OrbitNormals orbital;
    render::Image previewNormal,previewColor;
    WebGrains field;
    WebSun solar;
    CraterLabels names;
    WebEarth earth;
    struct Tracking {
        Navigation camera;
        double progress=0;
        bool active=false,leaving=false;
    };
    WebHardware hardware;
    WebSteps steps;
    WebRoutes routes;
    std::vector<render::float3> obstacles;
    std::vector<RockBound> rocks;
    GravelBatch gravelBatch;
    std::vector<GravelPiece> pieces;
    WebBlocks tiles,heaps;
    WebLean lean;
    // Target size of a ground cell in half pixels. A slow phone grows it
    // until a frame fits into 30 Hz, a fast one returns to the finest.
    static constexpr float finest=18.f;
    float cell=finest;
    double paced=0,interval=25;
    void pace() {
        const double now=emscripten_get_now(),step=now-std::exchange(paced,now);
        if(step>150)return;
        interval=std::lerp(interval,step,.08);
        cell=std::clamp(cell*(interval>29 ? 1.03f : interval<25 ? .99f : 1.f),finest,2.5f*finest);
    }
    WebLean::Mesh leanGround,leanStones;
    const std::vector<uint32_t>* stoneCasts=nullptr;
    // Camera LOD only. Check the centre ray against nearby fragments.
    float rockDepth=0;
    bool facingRock(render::float3 eye,render::float3 dir) {
        rockDepth=1;
        for(const auto& rock:rocks) {
            const auto v=rock.centre-eye;
            const float t=render::dot(v,dir);
            if(t<=0 || t>.16f+rock.radius || t>6*rock.radius)continue;
            const auto miss=v-dir*t;
            const float chord=.64f*rock.radius*rock.radius-render::dot(miss,miss);
            if(chord>0)rockDepth=std::min(rockDepth,std::max(.002f,t-std::sqrt(chord)));
        }
        return rockDepth<1;
    }
    bool walkingBlocked(double x,double z,double X,double Z,double lift) const {
        const float dx=X-x,dz=Z-z,d=std::hypot(dx,dz);
        if(d<1e-6f)return false;
        for(auto rock:obstacles) {
            const float a=X-rock.x,b=Z-rock.z;
            if(a*a+b*b<rock.y*rock.y && a*dx+b*dz<0)return true;
        }
        const render::float3 dir{dx/d,0,dz/d};
        const float y=groundGrid.height(x,z)+lift;
        for(const auto& site:hardware.sites) {
            if(!site.near || !site.family->mesh)continue;
            const auto& m=*site.family->mesh;
            const auto world=render::mat4::translate(site.position)*site.attitude;
            for(float h:{.27f,.60f,.96f,1.35f,1.68f})for(float w:{0.f,.22f,-.22f}) {
                const render::float3 eye{float(x)-dir.z*w,y+h,float(z)+dir.x*w};
                const float reach=d+(w==0?.34f:.24f);
                if(render::rayModelBounds(eye,dir,m.boundsMin,m.boundsMax,world,reach) &&
                   render::pickModelSurface(m,world,eye,dir).distance<reach)return true;
            }
        }
        return false;
    }
    int activeTool=0;
    SurfaceCharts charts;
    uint32_t seed=0;
    std::vector<render::Material> shell,orbiterGround;
    std::vector<Entity> landscape;
    int lastLo=-2,lastHi=-2;
    double lat=0,lon=0;
    render::Renderer3D renderer;
    render::Prisma prisma;
    float lensDistance=0;
    bool lensActive=false;
    gfx::Device* device=nullptr;
    std::unique_ptr<render::Model> ground,stones,globe;
    bool started=false,renderReady=false,postReady=false,ready=false;
    unsigned frames=0,remaining=0,blocked=0;
    float beamU=0,beamV=0;
    bool lampOn=false;
    uint64_t submitted=0,prior=0;
    double elapsed=0,expire=0;
    int frameWidth=0,frameHeight=0;
    double east=0,south=0,distance=0;

    WebGround groundGrid;
    bool virtualSun=false;
#ifdef AIVERSE_WITH_WEBGPU
    bool firstLanding=true;
    std::unique_ptr<render::Model> localSun;
    uint64_t sunEpoch=1;
    // Separate caster ranges without duplicating any vertices or changing
    // colour coverage. At 128 units/metre the entire walkable square and
    // a margin for the grazing sun fit inside the finite VSM world.
    static void splitCasters(render::Model& m,size_t prefix=0) {
        auto& primitives=m.meshes.front().primitives;
        auto& faces=m.indices;
        size_t end=prefix;
        for (size_t j=prefix;j<faces.size();j+=3) {
            bool near=true;
            for (int c=0;c<3;++c) {
                const auto p=m.vertices[faces[j+c]].pos;
                if (std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})>61.f) { near=false; break; }
            }
            if (!near) continue;
            if (end!=j) for (int c=0;c<3;++c) std::swap(faces[end+c],faces[j+c]);
            end+=3;
        }
        if (!end || end==faces.size()) { m.finalize(); return; }
        primitives.front().indexCount=uint32_t(end);
        auto far=primitives.front();
        far.firstIndex=uint32_t(end);
        far.indexCount=uint32_t(faces.size()-end);
        far.material=1;
        // Separate nodes avoid palette batching: the pinned renderer
        // does not support virtual shadow receivers in a palette batch.
        m.meshes.emplace_back().primitives.push_back(std::move(far));
        m.nodes.emplace_back().mesh=1;
        m.batching.autoLod=false;
        m.materials.resize(2,m.materials.front());
        m.markGeometryChanged();
        m.finalize();
    }
    // The local view has a 2 km far plane. Copy only complete concentric
    // rings out to 3 km, well beyond the view and inside SunVSM's 8 km limit.
    // These are the original triangles, normal field and chart coordinates.
    void prepareSun(const render::Model& src) {
        auto m=std::make_unique<render::Model>();
        // The core includes the adaptive triangles of local tracks. Keep it
        // intact and truncate only the uniform rings that follow it.
        const size_t core=groundGrid.coreSize;
        size_t n=core;
        while (n<src.vertices.size()) {
            auto pos=src.vertices[n].pos;
            if (std::hypot(pos.x,pos.z)>3000.f) break;
            ++n;
        }
        n=core+((n-core)/WebGround::spokes)*WebGround::spokes;
        m->vertices.assign(src.vertices.begin(),src.vertices.begin()+n);
        for (size_t j=0;j<src.indices.size();j+=3) {
            if (std::max({src.indices[j],src.indices[j+1],src.indices[j+2]})>=n) break;
            m->indices.insert(m->indices.end(),src.indices.begin()+j,src.indices.begin()+j+3);
        }
        m->materials=src.materials;
        m->nodes.emplace_back().mesh=0;
        auto& prim=m->meshes.emplace_back().primitives.emplace_back();
        prim.indexCount=m->indices.size(); prim.vertexCount=n; prim.material=0;
        splitCasters(*m,groundGrid.coreIndices);
        localSun=std::move(m);
    }
#endif
    bool surfaceReady=false,uploaded=false;
    int landing=0;   // finished parts of the local ground, one a frame while it loads behind the globe
    int lastTier=-1;
    double previous=orbitM;

    bool fail(const std::string& reason) {
        const std::string message="Apollo 11 initialization failed: "+reason;
        std::fprintf(stderr,"%s\n",message.c_str());
        EM_ASM({ if (Module['onAbort']) Module['onAbort'](UTF8ToString($0)); },message.c_str());
        return false;
    }

    static auto decode(const std::string& path) {
        return render::loadModel(path,[&](const std::string& name,std::string& bytes) {
            if (name!=path) return false;
            std::ifstream stream(path,std::ios::binary);
            if (!stream) return false;
            bytes.assign(std::istreambuf_iterator<char>(stream),{});
            return !stream.bad();
        });
    }

    bool load(const std::string& path,std::unique_ptr<render::Model>& model,bool staged=false) {
        if(!model)model=decode(path);
        if (!model || model->vertices.empty()) return fail(path+" decode");
        if (&model==&globe) orbital.capture(*model);
        if (&model==&ground && !landing) {
            if(!groundGrid.row)hardware.project(patch,groundGrid);
            if (!groundGrid.build(*model,patch.lat,patch.lon,seed ? 0. : WebGround::apolloApproachX,staged)) return fail("terrain grid");
            if(!groundGrid.complete())return true;
            if (groundGrid.coreSize<size_t(WebGround::n)*WebGround::n ||
                groundGrid.coreSize>model->vertices.size()) return fail("terrain core bounds");
            EM_ASM({Module['canvas'].dataset.trackVertices=$0;},
                   groundGrid.coreSize-size_t(WebGround::n)*WebGround::n);
            landing=1;
            if(staged)return true;
        }
        if (&model==&ground && landing==1) {
            settle();
            charts.attach(*device,*model,lean.ready() && !charts.dust.tex.valid() ?
                WebRegolith::create(*device) : gfx::TextureHandle{});
            if(WebBudget::phone())
                tiles.ground(*model,WebGround::n,WebGround::rings,WebGround::spokes,
                    uint32_t(groundGrid.coreSize),groundGrid.coreIndices,groundGrid.joint());
            landing=2;
            if(staged)return true;
        }
#ifdef AIVERSE_WITH_WEBGPU
        if (&model==&ground && landing==2) {
            landing=3;
            if (virtualSun) {
                prepareSun(*model);
                if(staged)return true;
            }
        }
#endif
        // The phone draws the ground through WebLean. Its model keeps the
        // images, materials and block ranges.
        if (&model==&ground && lean.ready() && WebBudget::phone() && !lean.upload(*device,*model,leanGround))
            return fail("terrain vertices");
        if (&model!=&ground || landing<4) {
            if (!strata.upload(*device,*model,&model==&ground?"ground":"globe")) return fail(path+" upload");
#ifdef AIVERSE_WITH_WEBGPU
            if (&model==&ground) {
                landing=4;
                if(staged && localSun)return true;
            }
#endif
        }
#ifdef AIVERSE_WITH_WEBGPU
        if (&model==&ground && localSun) {
            localSun->images=model->images;
            for (auto& im:localSun->images) { im.borrowedTexture=true; im.virtualAlphaMask={}; }
            if (!render::uploadModel(*device,*localSun)) {
                render::releaseModel(*device,*localSun);
                localSun.reset();
            }
            ++sunEpoch;
        }
#endif
        auto entity=world.create();
        world.add<Body>(entity,Body{model.get()});
        if (&model==&ground) { landscape.push_back(entity); uploaded=true; }
        return true;
    }

    bool prepareSurface(gfx::Device& dev,bool staged=false) {
        // Limit startup work to one scene resource per frame.
        if (!WebAtlas::ready() && !WebAtlas::load()) return fail("lunar atlas");
        if (!uploaded) return load("landing.glb",ground,staged);
        {
            if(!gravelBatch.next) {
                hardware.anchor(groundGrid);
                routes.build(dev,groundGrid,patch.lat,patch.lon);
                EM_ASM({Module['canvas'].dataset.routes=JSON.stringify([$0,$1]);},routes.nodes,routes.farthest);
                names.build(dev,groundGrid,patch.lat,patch.lon);
                obstacles.clear();
                rocks.clear();
                pieces.clear();
            }
            gravelBatch.step=staged ? 1800 : 1<<24;
            stones=gravel([this](double x,double z) { return groundGrid.height(x,z); },true,
                [this](double x,double z,float r){return groundGrid.touchesSole(x,z,r);},&obstacles,&rocks,&gravelBatch,
                WebBudget::phone() ? &pieces : nullptr);
            if(gravelBatch.mesh)return true;
#ifdef AIVERSE_WITH_WEBGPU
            if (stones && virtualSun) splitCasters(*stones);
#endif
            if (!stones || stones->vertices.empty()) return fail("empty gravel");
            EM_ASM({Module['canvas'].dataset.gravel=JSON.stringify([$0,$1]);},
                   stones->vertices.size(),stones->indices.size()/3);
            if(WebBudget::phone())heaps.gravel(*stones,std::exchange(pieces,{}));
            if(lean.ready() && WebBudget::phone() && !lean.upload(dev,*stones,leanStones))return fail("gravel vertices");
            if (!render::uploadModel(dev,*stones,false,true,false,WebBudget::phone()))
                return fail("gravel upload");
            WebGrains::bindGravel(*stones,*ground);
            // The same filtered minerals as the surrounding fines, at a
            // stone-local scale. No second atlas or camera-dependent remesh.
            if (charts.first>=0) {
                auto& chip=stones->materials.front();
                chip.baseTex=charts.first;
                chip.normalTex=charts.first+1;
                chip.uvScale={1.f,1.f};
                chip.normalScale=.78f;
            }
#ifdef AIVERSE_WITH_WEBGPU
            if (stones->materials.size()==2) stones->materials[1]=stones->materials.front();
#endif
            landscape.push_back(world.create());
            world.add<Body>(landscape.back(),Body{stones.get()});
            surfaceReady=true;
#ifdef AIVERSE_WITH_WEBGPU
            if (firstLanding) {
                firstLanding=false;
                double bookmark=EM_ASM_DOUBLE({return Number(new URLSearchParams(location.search).get('landing'));});
                if (bookmark>=.02 && bookmark<=450) world.get<Navigation>(view).set(bookmark);
            }
#endif
            EM_ASM({ Module['siteReady'](); });
        }
        return true;
    }

    // Mean linear reflectance of a white vertex.
    static constexpr float reflectance=.62f;
    WebLean::Skin soil(const render::Model& model) const {
        WebLean::Skin skin;
        skin.base=skin.normal=charts.dust.tex;
        const auto c=field.owns(&model) ? model.materials.front().baseColor : render::float4{1,.985f,.97f,1};
        skin.gain[0]=reflectance*c.x;skin.gain[1]=reflectance*c.y;skin.gain[2]=reflectance*c.z;
        return skin;
    }
    // Ground and carved footprints share one surface.
    void leanDust(const render::Model* source,const render::Model& model,WebLean::Mesh mesh,const render::ModelDraw& draw) {
        const bool open=source==ground.get();
        const bool wide=WebBudget::phone() && renderer.shadowWorldTexelMetres()/location.previousUnits>WebBlocks::rib;
        lean.draw(model,mesh,draw.world,soil(model),1,!(draw.flags&render::kDrawNoCastShadow) && (open || !wide),
                  true,false,open && wide ? &tiles.smooth() : nullptr);
    }
    // STRATA may have replaced the geometry of `source` in the draw.
    bool leanBody(const render::Model* source,const render::ModelDraw& draw,float orbit) {
        const auto& model=*draw.model;
        if(source==ground.get()) { leanDust(source,model,leanGround,draw); return true; }
        const bool rocks=source==stones.get(),moon=source==globe.get();
        if(!rocks && !field.owns(source) && (!moon || !WebBudget::phone()))return false;
        auto skin=soil(model);
        if(moon && !lean.skin(model,draw.materials ? draw.materials->front() : model.materials.front(),skin))return false;
        const bool bed=field.powder(source);
        if(bed)for(int i=0;i<3;++i)skin.gain[i]=reflectance*groundGrid.groundTint/.6075f;
        const float alpha=moon && orbit<1 ? orbit : 1.f;
        lean.draw(model,rocks?leanStones:WebLean::Mesh{},draw.world,skin,alpha,
                  !moon && !(draw.flags&render::kDrawNoCastShadow) &&
                  (rocks || field.casts(source,renderer.shadowWorldTexelMetres()/location.previousUnits)),
                  bed,moon,rocks?stoneCasts:nullptr);
        return true;
    }

    // Metres of the landing frame on one continuous chart. A nearby pick
    // carries the chart over, so soil and stones keep their places.
    double anchorX=0,anchorZ=0;
    uint32_t frameId=0;
    // Large phases of a chart do not fit the cell numbers.
    void anchor(const WebLocation& at) {
        anchorX=std::fmod(at.lon*WebLocation::moon*std::cos(at.lat),4096.);
        anchorZ=std::fmod(-at.lat*WebLocation::moon,4096.);
    }
    void carry(const WebLocation& from,const WebLocation& to) {
        const double dl=to.lon-from.lon,radial=WebLocation::moon*std::cos(to.lat);
        const double x=radial*std::sin(dl),y=radial*std::cos(dl)*std::cos(from.lat)+WebLocation::moon*std::sin(to.lat)*std::sin(from.lat);
        const double z=radial*std::cos(dl)*std::sin(from.lat)-WebLocation::moon*std::sin(to.lat)*std::cos(from.lat);
        if(y>0 && std::hypot(x,z)<200000.) { anchorX+=x;anchorZ+=z; }
        else anchor(to);
    }
    void settle() {
        if(!frameId++)anchor(patch);
        gravelBatch.fixed=true;gravelBatch.x=anchorX;gravelBatch.z=anchorZ;
        const double dl=WebLocation::b-patch.lon,radial=WebLocation::moon*std::cos(WebLocation::a);
        const double at[2]{radial*std::sin(dl),radial*std::cos(dl)*std::sin(patch.lat)-WebLocation::moon*std::sin(WebLocation::a)*std::cos(patch.lat)};
        const bool near=std::cos(dl)>0 && std::hypot(at[0],at[1])<400000.;
        lean.settle(patch.lat,patch.lon,anchorX,anchorZ,near?at:nullptr);
    }

    void retarget(gfx::Device& dev,uint32_t next) {
        carry(patch,location);
        for (auto entity:landscape) world.destroy(entity);
        landscape.clear();
        names.clear(dev);
        routes.clear(dev);
#ifdef AIVERSE_WITH_WEBGPU
        if (localSun) { render::releaseModel(dev,*localSun); localSun.reset(); }
#endif
        lean.release(dev,leanGround);
        lean.release(dev,leanStones);
        for (auto* mesh:{&stones,&ground}) if (*mesh) {
            strata.release(dev,**mesh);
            render::releaseModel(dev,**mesh);
            mesh->reset();
        }
        surfaceReady=uploaded=false;
        landing=0;
        groundGrid.restart();
        gravelBatch={};
        patch=location;
        seed=next;
        EM_ASM({Module['surfaceReady']=false;});
    }

    bool init(gfx::Device& dev) {
        device=&dev;
        if(WebBudget::phone()) {
            // One filtered compare instead of a size query and four fetches.
            dev.setGlslPrelude("#define AIVERSE_HW_SHADOW 1\n");
            renderer.setHardwareShadowCompare(true);
        }
        renderReady=renderer.init(dev);
        if (!renderReady) return fail("Renderer3D");
        if(!lean.init(dev))lean.shutdown(dev);   // Renderer3D draws the same meshes
        if (!routes.init(dev)) return fail("route layer");
#ifdef AIVERSE_WITH_WEBGPU
        virtualSun=!lean.ready() && dev.info().backend==gfx::Backend::WebGPU && dev.maxFragmentTextureSlots()>26
            && dev.supportsPersistentDepthAtlas();
        if (virtualSun) {
            renderer.setModelMultiDrawEnabled(false);
            renderer.setGpuAuthoredDrawEnabled(false);
        }
#endif
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA");
#ifdef AIVERSE_WITH_WEBGPU
        // The current SunVSM receiver ABI requires single-sample colour
        // without temporal resolve. Use PRISMA's spatial AA on that route.
        if (virtualSun)
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"fxaa"}]})"),Json());
        else
#endif
        // Resolve motion first, then clean up high-contrast landing struts
        // in display space. PRISMA keeps FXAA as fallback if both fail.
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[
            {"type":"temporalResolve","historyWeight":0.92,"jitterPixels":0.5,
             "reconstructionSharpness":0.0,"minQuality":"high"},
            {"type":"depthOfField","metricFocus":true,"intensity":0.88,"occlusionToleranceMeters":0.075},
            {"type":"smaa","threshold":0.065,"searchSteps":16},
            {"type":"fxaa"}]})"),Json());
        prisma.setQuality(render::PrismaQuality::High);
        if(WebBudget::phone()) {
            // No HDR target, history or post passes: the scene resolves its
            // samples in tile memory and goes straight to the canvas.
            prisma.configure(Json::parse(R"({"hdr":"off","effects":[]})"),Json());
            prisma.setQuality(render::PrismaQuality::Low);
            renderer.setMaterialQuality(render::MaterialQuality::Low);
            renderer.setShadowQuality(render::ShadowQuality::Low);
        }
        prisma.setViewDepthOfField(prisma.viewId(),{false});
        prisma.setPhysicalSky(webSky(WebLocation::a,1,true));
        if (!load("globe.glb",globe)) return false;
        if (!solar.init(dev)) return fail("solar disk");
        world.add<Body>(world.create(),Body{&names.mesh,-4});
        world.add<Body>(world.create(),Body{&solar.mesh});
        if(!earth.init(dev))return fail("earth");
        world.add<Body>(world.create(),Body{&earth.mesh});
        if(orbital.slot>=0) previewNormal=globe->images[orbital.slot];
        if(orbital.colorSlot>=0) previewColor=globe->images[orbital.colorSlot];
        pilot.touch.hit=[](float x,float y) {
            return EM_ASM_INT({
                document.documentElement.classList.add("touch");
                return Module['touchTool']($0,$1);
            },x,y);
        };
        pilot.mouseHit=[](float x,float y){return EM_ASM_INT({return Module['touchTool']($0,$1);},x,y);};
        hardware.init();
        world.add<Body>(world.create(),Body{&steps.mesh,-3});
        walker=world.create();
        world.add<EVA>(walker);
        world.add<Body>(world.create(),Body{nullptr,-5});
        world.add<Body>(walker,Body{nullptr,-2});
        for(int i=0;i<int(hardware.sites.size());++i)
            world.add<Body>(world.create(),Body{nullptr,i});
        view=world.create();
        world.add<Tracking>(view);
        auto& nav=world.add<Navigation>(view);
        for(int i=0;i<WebGrains::slots;++i)
            world.add<Body>(world.create(),Body{field.model(i)});
        shell=globe->materials;
        orbiterGround=shell;
        for(auto& material:shell) material.alpha=render::AlphaMode::Blend;
        nav.set(orbitM);
        // A public track bookmark chooses its tangent frame before the
        // first surface upload. Never download or build a second landing.
        trackRange=EM_ASM_DOUBLE({return Module['trackRange'];});
        if (hardware.selected>=0) {
            const auto& site=hardware.sites[hardware.selected];
            location.set(site.lat,site.lon);
            location.picked=true;
            patch=location;
            seed=location.seed();
        } else if (trackRange>0) {
            location.set(EM_ASM_DOUBLE({return Module['track'].lat;})*WebLocation::rad,
                         EM_ASM_DOUBLE({return Module['track'].lon;})*WebLocation::rad);
            location.picked=true;
            patch=location;
            seed=location.seed();
        }
        auto& light=renderer.lighting;
        const double hour=EM_ASM_DOUBLE({
            const raw=new URLSearchParams(location.search).get("time");
            return raw && raw.trim() ? Number(raw) : -1;
        });
        clockLongitude=location.lon;
        syncClock=!(hour>=0 && hour<24);
        if (!syncClock)
            nav.solarOffset=std::remainder(hour-WebLocation::localHour(clockLongitude,0),24.);
        light.sunDir=WebLocation::lunarSun(nav.solarOffset);
        renderer.lights.setQuality(WebBudget::phone() ?
            render::LightQuality::Low : render::LightQuality::High);
        // Keep one resolution for the session, including repeated zooms.
        // Leave the smaller default on touch devices.
        if (EM_ASM_INT({return matchMedia("(pointer:fine)").matches && navigator.maxTouchPoints===0;}))
            renderer.setShadowMapSize(3072);
        light.sunColor={1.f,.994f,.985f};
        light.sunIntensity=1.03f;
        light.skyColor={.10f,.10f,.105f};
        light.groundColor={.24f,.235f,.225f};
        light.fogColor={};
        light.fogDensity=0;
        light.srgbModels=true;
        started=true;
        return true;
    }

#ifdef AIVERSE_WITH_WEBGPU
    // Empty WebGPU submissions also advance the eight-fence SunVSM
    // feedback age. Wait outside the host frame so depth readback stays
    // usable even when the GPU needs more than eight animation ticks.
    static void pollSubmission(void* context) {
        auto& self=*static_cast<Apollo*>(context);
        auto& dev=*self.device;
        if (dev.gpuHealthy() && dev.gpuCompletedFence()<self.submitted) {
            emscripten_async_call(pollSubmission,context,6);
            return;
        }
        emscripten_resume_main_loop();
    }
#endif
    void frame(gfx::Device& dev,double dt) {
        if (!started || !dev.framebufferWidth() || !dev.framebufferHeight()) return;
        // Keep the host event loop running while limiting actual scene
        // submissions to one outstanding GPU fence. The RHI polls this
        // timeline at beginFrame on both WebGL2 and WebGPU.
        elapsed=std::min(.1,elapsed+dt);
        // A phone may queue one more frame. Waiting for the previous one
        // would round every frame up to the next display refresh.
        const auto gate=lean.ready() ? prior : submitted;
        if (gate && dev.gpuCompletedFence()<gate) { ++blocked; return; }
        dt=elapsed;
        elapsed=0;
        const bool loading=ready && !surfaceReady && EM_ASM_INT({return Module['siteAvailable']?1:0;});
        if (loading)
            if (!prepareSurface(dev,true)) { started=false; return; }
        auto& nav=world.get<Navigation>(view);
        if(surfaceReady && hardware.initialRange>0) {
            if (nav.goal==orbitM && hardware.selected>=0) nav.set(hardware.initialRange);
            hardware.initialRange=0;
        }
        if (surfaceReady && trackRange>0) {
            if (location.lat==patch.lat && location.lon==patch.lon && nav.goal==orbitM) {
                nav.set(trackRange);
                nav.azimuth=EM_ASM_DOUBLE({return Module['track'].yaw;})-.08;
                nav.tilt=EM_ASM_DOUBLE({return Module['track'].tilt;});
            }
            trackRange=0;
        }
        const auto old=nav;
        pilot.scaleX=dev.framebufferWidth()/std::max(1.f,platform::windowWidth());
        pilot.scaleY=dev.framebufferHeight()/std::max(1.f,platform::windowHeight());
        const auto& touch=pilot.touch;
        if(touch.lookX || touch.lookY || touch.pinch || touch.panX || touch.panY || touch.press)
            EM_ASM({Module['closePins']();});
        if(activeTool!=touch.tool) {
            activeTool=touch.tool;
            EM_ASM({Module['highlightTool']($0);},activeTool);
        }
        auto& follow=world.get<Tracking>(view);
        if (!pilot.update(follow.active?follow.camera:nav,std::clamp(dt,0.,.1),false)) pilot.cancel();
        const int w=dev.framebufferWidth(),h=dev.framebufferHeight();
        auto height=[this](double x,double z){ return surfaceReady ? groundGrid.height(x,z) : 0.; };
        auto& eva=world.get<EVA>(walker);
        // SelectSurface resolves the moving pin.
        const bool pickLro=ready && !eva.active && (EM_ASM_INT({
            if(Module['startLro']) {Module['startLro']=false;return 1;}
            return $2 && Module['hitLro']($0,$1)?1:0;
        },pilot.lastX,pilot.lastY,int(pilot.select)));
        if(pickLro && !follow.active) {
            follow.active=true;
            follow.progress=0;
            follow.leaving=false;
            follow.camera=Navigation{};
            follow.camera.set(15.);
            follow.camera.azimuth=-.62;
            follow.camera.tilt=.20;
            pilot.select=false;
            prisma.resetMotionHistory();
            EM_ASM({Module['showLro'](true);});
        }
        if(follow.active) {
            auto& n=follow.camera;
            if(!follow.leaving && (n.goal>36 || pilot.resetSite || pilot.toggleAstronaut)) {
                follow.leaving=true;
                follow.progress=std::max(.38,follow.progress);
            }
            pilot.resetSite=pilot.select=pilot.toggleAstronaut=false;
            follow.progress=std::clamp(follow.progress+dt*(follow.leaving ? -.52 : .48),0.,1.);
            n.goal=std::clamp(n.goal,6.,36.);
            n.distance=std::clamp(n.distance,6.,36.);
            n.horizon=n.cruising=false;
            auto cam=n.camera(1.);
            cam.pitch=float(n.tilt*1.52+.08);
            cam.zNear=.12f;
            cam.zFar=4000;
            WebLocation sub;
            sub.set(EM_ASM_DOUBLE({return Module['lroLat']||0;}),
                    EM_ASM_DOUBLE({return Module['lroLon']||0;}));
            const float range=EM_ASM_DOUBLE({return Module['lroRadius']||0;});
            if(follow.leaving && follow.progress<=.38) {
                follow.active=false;
                nav.set(orbitM);
                nav.recenter();
                nav.horizon=nav.cruising=false;
                nav.tilt=0;
                location.cursor.active=false;
                if(range>0)location.set(sub.lat,sub.lon);
                location.picked=true;
                location.returning=location.rebased=false;
                hardware.update(dev,{},false,decode);
                prisma.resetMotionHistory();
                remaining=16;
                lat=100;
                EM_ASM({Module['showLro'](false);});
                return;
            }
            // In the moving sub-satellite frame, slew above the Moon
            // before closing the final kilometres logarithmically.
            using Q=render::quat;
            const auto poseQ=[](const render::Camera3D& c) {
                return Q::axisAngle({0,1,0},c.yaw)*Q::axisAngle({1,0,0},-c.pitch);
            };
            const auto ease=[](double t) {
                t=std::clamp(t,0.,1.);
                return float(t*t*(3-2*t));
            };
            const float slew=follow.leaving ? 1.f : ease(follow.progress/.38);
            const float dive=ease((follow.progress-.38)/.62);
            const auto q=sub.moonFromLocal();
            const auto relative=Q{-q.x,-q.y,-q.z,q.w}*location.moonFromLocal();
            const float altitude=std::max(0.f,range*1000-1737400.f);
            const float top=float(orbitM)-altitude;
            const auto& from=location.previous;
            const float start=std::max(1.f,render::length(from.eye()*(1.f/location.previousUnits)+
                render::float3{0,1737400.f,0})-1737400.f);
            const auto nadir=Q::axisAngle({0,1,0},float(.08+nav.azimuth))*Q::axisAngle({1,0,0},-1.5706f);
            const auto rotation=follow.leaving ? nadir :
                render::slerp(relative*poseQ(from),nadir,slew);
            const float height=follow.leaving ? float(orbitM) : std::lerp(start,float(orbitM),slew);
            const float radius=std::exp(std::lerp(std::log(top),std::log(float(n.distance)),dive));
            const auto orientation=render::slerp(rotation,poseQ(cam),dive);
            auto eye=orientation.rotate({0,0,radius});
            if(slew<1) {
                auto centre=from.eye()*(1.f/location.previousUnits)+render::float3{0,1737400.f,0};
                const auto turn=render::slerp(relative,Q{0,0,0,1},slew);
                const auto direction=render::normalize(render::normalize(centre)*(1-slew)+render::float3{0,slew,0});
                eye=turn.rotate(direction)*(1737400.f+height)-render::float3{0,range*1000,0};
            }
            // The tracking pass returns before the normal orbit streamer.
            // Use the uncompressed eye relative to the sub-satellite point.
            // Rank the settled inspection frustum during the approach, so
            // visible LROC and LOLA tiles can arrive before the spacecraft.
            if(range>0) {
                EM_ASM({
                    Module['orbitView']($0,$1,$2,$3,$4,$5,$6,$7,$8,1737400,0);
                },sub.lat,sub.lon,cam.yaw,cam.pitch,cam.fovY,double(w)/h,
                    cam.eye().x,altitude+cam.eye().y,cam.eye().z);
                orbital.closeRelief(dev,*globe);
                orbital.update(dev,sub,altitude);
                orbital.bind(*globe);
            }
            // Keep the eye near the origin while flying millions of metres.
            // Match the angular projection of the background, but keep the
            // craft in front of it throughout the approach.
            constexpr float globeScale=.002f;
            const float sceneScale=std::min(1.f,globeScale*(1.f+.6f*altitude/std::max(radius,1.f)));
            cam.distance=radius*sceneScale;
            cam.setPose(eye*sceneScale,orientation);
            cam.zNear=.12f;
            cam.zFar=std::max(20000.f,cam.distance*2.f);
            cam.fovY=std::lerp(from.fovY,cam.fovY,slew);
            EM_ASM({Module['canvas'].dataset.lroRange=$0;},radius);
            hardware.update(dev,{},false,decode,false,true);
            auto& craft=hardware.families.at("lro").mesh;
            EM_ASM({Module['lroLoaded']=!!$0;},int(bool(craft)));
            if(lensActive) { prisma.setViewDepthOfField(prisma.viewId(),{false});lensActive=false; }
            // Start in the same lunar light as the selected marker. Fade
            // inspection lighting and materials in together during the dive.
            const float studio=ease(dive);
            const auto daylight=sub.sunDirection(nav.solarOffset);
            const auto key=render::normalize(render::float3{-.24f,.75f,.88f});
            const auto light=daylight*(1-studio)+key*studio;
            renderer.lighting.sunDir=render::length(light)>.001f ? render::normalize(light) : key;
            renderer.lighting.sunIntensity=std::lerp(1.03f,1.1f,studio)*render::length(light);
            renderer.lighting.skyColor=render::float3{.10f,.10f,.105f}*(1-studio)+render::float3{.32f,.33f,.36f}*studio;
            renderer.lighting.groundColor=render::float3{.24f,.235f,.225f}*(1-studio)+render::float3{.24f,.24f,.26f}*studio;
            for(size_t i=0;i<orbiterGround.size();++i) {
                auto& m=orbiterGround[i];
                const auto& base=globe->materials[i];
                const float tint=1-.34f*studio;
                m.baseColor={base.baseColor.x*tint,base.baseColor.y*tint,base.baseColor.z*tint,base.baseColor.w};
                m.normalScale=base.normalScale*(1+.45f*studio);
                m.roughness=std::lerp(base.roughness,1.f,studio);
            }
            renderer.beginScene(prisma.jitteredCamera(cam,w,h),w,h);
            world.each<Body>([&](Entity id,const Body& body) {
                using M=render::mat4;
                render::ModelDraw draw;
                draw.persistentId=id.packed();
                if(body.site==-5 && craft) {
                    const auto size=craft->boundsMax-craft->boundsMin;
                    const float k=7.f*sceneScale/std::max({.001f,size.x,size.y,size.z});
                    draw.model=craft.get();
                    draw.world=M::rotateX(3.35f)*M::scale({k,k,k})*M::translate((craft->boundsMin+craft->boundsMax)*(-.5f));
                } else if(body.model==globe.get() && range>0) {
                    // Compress only the distant background around the eye.
                    draw.model=globe.get();
                    draw.materials=&orbiterGround;
                    const float r=1737400.f*globeScale;
                    draw.world=M::translate(eye*(sceneScale-globeScale)+render::float3{0,-range*1000.f*globeScale,0})*
                        sub.frame()*M::scale({r,r,r});
                } else return;
                renderer.drawModel(draw);
                if(body.model==globe.get() && !orbital.fines.empty() && dive>0) {
                    // Preserve angular size while separating depth at the limb.
                    constexpr float lift=.012f;
                    draw.world=M::translate(cam.eye()*lift)*M::scale({1-lift,1-lift,1-lift})*draw.world;
                    draw.flags=render::kDrawNoCastShadow;
                    draw.persistentId^=uint64_t(1)<<62;
                    for(auto& m:orbital.fines)m.baseColor.w=.34f*dive;
                    draw.materials=&orbital.fines;
                    renderer.drawModel(draw);
                }
            });
            gfx::PassDesc pass;
            pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
            pass.clearColor[3]=1;
            renderer.render(pass,&prisma);
            renderer.resolvePrisma();
            submitted=dev.gpuSubmissionFence();
            return;
        }
        if(eva.active && pilot.toggleSound)EM_ASM({Module['toggleBreathing']();});
        const bool changedMode=pilot.toggleAstronaut || (eva.active && pilot.resetSite);
        if(changedMode) {
            eva.active=!eva.active;
            location.cursor.active=false;
            eva.lift=eva.jumpTime=eva.stride=0;
            if(eva.active) {
                eva.saved=old;
                nav.set(1.7);
                nav.tilt=.09;
                nav.horizon=nav.cruising=false;
                if(hardware.selected>=0)nav.south+=6.;
            } else if(!pilot.resetSite) {
                nav.set(std::clamp(eva.saved.distance,3.,orbitM));
                nav.tilt=eva.saved.tilt;
                nav.horizon=eva.saved.horizon;
            }
            EM_ASM({Module['setAstronaut'](!!$0);},int(eva.active));
            prisma.resetMotionHistory();
        }
        const bool animated=eva.jumpTime || eva.stride;
        if(eva.active) {
            if(!changedMode) {
                const bool airborne=eva.jumpTime>0;
                eva.step(nav,old,std::clamp(dt,0.,.1),pilot.jump);
                if(surfaceReady && walkingBlocked(old.east,old.south,nav.east,nav.south,eva.lift)) {
                    if(!walkingBlocked(old.east,old.south,old.east,nav.south,eva.lift))nav.east=old.east;
                    else if(!walkingBlocked(old.east,old.south,nav.east,old.south,eva.lift))nav.south=old.south;
                    else {nav.east=old.east;nav.south=old.south;}
                }
                if(surfaceReady && !eva.jumpTime) {
                    if(airborne) {
                        steps.stamp(location,nav,-1);steps.stamp(location,nav,1);
                        steps.travel=0;
                    } else {
                        steps.travel+=std::hypot(nav.east-old.east,nav.south-old.south);
                        if(steps.travel>=.58) {
                            steps.stamp(location,nav,steps.side);
                            steps.side=-steps.side;steps.travel-=.58;
                        }
                    }
                }
            } else steps.travel=0;
            pilot.select=false;
        } else if(!changedMode)location.startZoom(old,nav,pilot,w,h,height);
        if(pilot.resetClock) {syncClock=true;clockMinute=-1;}
        else if(nav.solarOffset!=old.solarOffset)syncClock=false;
        if(syncClock) {
            const int minute=EM_ASM_INT({const now=new Date();return now.getHours()*60+now.getMinutes();});
            if(clockMinute!=minute) {
                clockMinute=minute;
                nav.solarOffset=std::remainder((minute+.01)/60.-WebLocation::localHour(clockLongitude,0),24.);
            }
        }
        // InputFlow resolves SelectSurface before either a catalogue
        // target or the analytic sphere pick can consume it.
        const int marker=!eva.active && pilot.havePointer && (!pilot.touchPointer || pilot.select) ?
            EM_ASM_INT({return Module['siteAt']($0,$1,!!$2);},pilot.lastX,pilot.lastY,int(pilot.touchPointer)) : -1;
        if(marker==-2)pilot.select=false;
        const int previousSite=hardware.selected;
        if(pilot.resetSite || pilot.select) hardware.selected=pilot.resetSite?-1:marker;
        // Selecting an object already on the local patch only opens its
        // card. Preserve the exact pose, including off-axis zoom and pitch.
        const bool localPick=pilot.select && marker>=0 && surfaceReady && old.distance<650000.;
        if(localPick && hardware.sites[marker].pad>=0) {
            location.returning=false;
            if(EM_ASM_INT({return +!!Module['pairedTarget'];})) {
                nav.east=hardware.sites[marker].position.x;
                nav.south=hardware.sites[marker].position.z;
            }
            nav.goal=nav.distance;
        } else if (pilot.select && marker>=0) {
            const double north=EM_ASM_DOUBLE({return Module['sites'][$0][2];},marker);
            const double eastDeg=EM_ASM_DOUBLE({return Module['sites'][$0][3];},marker);
            location.set(north*WebLocation::rad,eastDeg*WebLocation::rad);
            location.picked=true;
            location.returning=location.rebased=false;
            nav.recenter();
            if(!localPick)nav.azimuth=nav.tilt=0;
        } else location.navigate(nav,pilot,w,h,old.azimuth,old.tilt,old.distance);
        if (location.cursor.active && old.distance>=700000. && nav.distance<700000.) {
            location.set(location.cursor.site.lat,location.cursor.site.lon);
            location.picked=true;
            nav.recenter();
        }
        if ((nav.distance<700000. || (!location.cursor.active && nav.goal<=700000.)) &&
            (location.lat!=patch.lat || location.lon!=patch.lon)) {
            const bool walking=localPick || (location.rebased && surfaceReady && old.distance<650000);
            retarget(dev,location.seed());
            if (walking) {
                // Commit the new tangent frame before presenting another frame.
                // Keep the camera at its current distance during a local rebase.
                if (!prepareSurface(dev) || !prepareSurface(dev) || !surfaceReady) {
                    started=false;
                    return;
                }
            }
        }
        // Keep the orbital globe visible and responsive through the cook.
        if (!surfaceReady) nav.distance=std::max(nav.distance,80000.);
        if ((nav.distance>220 && nav.goal>220) || nav.distance<.35) nav.horizon=false;
        const double d=nav.distance;
        const float u=!eva.active && pilot.aiming ? (2*pilot.aimX-w)/h : 0.f;
        const float v=!eva.active && pilot.aiming ? (h-2*pilot.aimY)/h : 0.f;
        const bool aimChanged=lampOn && (beamU!=u || beamV!=v);
        beamU=u; beamV=v;
        const bool moved=changedMode || animated || eva.jumpTime || hardware.selected!=previousSite || !ready || w!=frameWidth || h!=frameHeight || lat!=location.lat ||
            lon!=location.lon || east!=nav.east || south!=nav.south || distance!=d ||
            old.azimuth!=nav.azimuth || old.tilt!=nav.tilt || old.horizon!=nav.horizon ||
            old.showDetail!=nav.showDetail;
        const auto next=orbital.next;
        const auto loaded=orbital.loaded;
        // Poll settled views before the idle gate: completed requests must
        // wake rendering. A moving view first installs its new frustum below.
        const bool updateView=moved || loading;
        if (ready && d>=WebLocation::localOnly && !updateView) orbital.update(dev,location,d);
        const bool page=orbital.next!=next || orbital.loaded!=loaded;
        const bool stream=strata.wake();
        const auto now=emscripten_get_now();
        // One final residency check after cached off-view pages expire.
        const bool expired=expire>0 && now>=expire;
        if (expired) expire=0;
        if (moved) expire=now+800.;
        // Two eight-phase PRISMA jitter cycles after the last visible change.
        unsigned settle=16;
#ifdef AIVERSE_WITH_WEBGPU
        if (virtualSun) settle=d<=24 ? 8 : 2;
#endif
        const bool craftWake=EM_ASM_INT({const wake=Module['craftWake'];Module['craftWake']=false;return wake?1:0;});
        if (moved || loading || page || craftWake || aimChanged || nav.solarOffset!=old.solarOffset) remaining=settle;
        if (!remaining && !stream && !expired) return;
        frameWidth=w; frameHeight=h;
        if (remaining) --remaining;
        if ((frames%60)==0) EM_ASM({
            Module['canvas'].dataset.wasmBytes=HEAPU8.buffer.byteLength;
        });
        float units=float(std::min(1.,1200./d));
        // The shared LightSystem also projects per-pixel lamps into a
        // horizontal map capped at 256 scene units. Fit the night view
        // inside that map so its rectangular boundary cannot cross the
        // illuminated foreground. Restore orbital scale above the beam
        // range and daylight scale only after the lamps are fully off.
        if (d>48. && d<WebLocation::localOnly) {
            const float sun=std::clamp((location.sunDirection(nav.solarOffset).y-.005f)*50.f,0.f,1.f);
            const float release=std::max(sun*sun*(3.f-2.f*sun),
                float(Navigation::blend(d,200000.,WebLocation::localOnly)));
            units=std::lerp(float(48./d),units,release);
        }
        // Renderer3D allows at most 100 scene units of depth padding.
        // Fit a 40 km sunward strip without enlarging the lateral footprint.
        // Keep the entire scene in one scale, including picks and markers.
        const float regional=float(Navigation::blend(d,90.,650.));
        if (regional>0.f)
            units=std::min(units,float(1./std::lerp(1.,400.,double(regional))));
        // Low polar sunlight can project a remote ridge beyond the
        // ordinary 40 km depth strip. Scale the depth budget up to 120 km.
        const float polar=float(1.-Navigation::blend(std::abs(location.sunDirection(nav.solarOffset).y),.025,.10));
        const float longView=polar*float(Navigation::blend(d,600.,2800.));
        if(longView>0.f)units=std::min(units,1.f/(400.f+800.f*longView));
        // Leave the horizontal approach before orbiting through the landing
        // gear. Follow the normal descent path over the displaced ground target.
        const double approach=seed ? Navigation::blend(d,.35,3.) : Navigation::blend(d,6.,14.);
        const double walk=nav.horizon ? approach*(1-Navigation::blend(d,45.,220.)) : 0.;
        auto pose=nav;
        pose.horizon=false;
        pose.azimuth+=1.30*walk;
        auto camera=pose.camera(units);
        camera.pitch=location.pitch(nav,walk);
        camera.fovY=float(std::lerp(double(camera.fovY),1.2,walk));
        camera.zNear=float(d*units*(.10-.094*walk));
        camera.zFar=WebLocation::farPlane(d,units);
        // Keep the whole disk inside a portrait viewport too.
        camera.fovY+=float(Navigation::blend(d,250000,orbitM)*
            (2*std::atan(std::tan(.36)*std::max(1.,double(h)/w))-.70));
        // Move the focal point off the nozzle before passing the landing
        // gear. Remain in the same site frame all the way down to 2 cm.
        if (!seed) pose.east+=WebGround::apolloApproachX*(1-Navigation::blend(d,2.,10.));
        const double groundDatum=surfaceReady && location.seed()==seed ?
            groundGrid.datum()*(1.-WebLocation::globeWeight(d)) : 0.;
        auto inspect=location.zoomSurface(nav,pose,camera,units,walk,groundDatum,height);
        if(eva.active && surfaceReady) {
            const double level=1.70+eva.lift+.022*eva.stride*std::sin(2*eva.phase);
            inspect={level,nav.east,nav.south};
            camera.pitch=float(std::clamp(nav.tilt*1.08,-.785398,.872665));
            camera.fovY=1.34f;
            camera.target={};
            const auto offset=camera.eye();
            camera.target=render::float3{float(nav.east),float(height(nav.east,nav.south)+level),float(nav.south)}*units-offset;
        }
        if (location.cursor.active && d>=700000.) location.zoomOrbit(camera,units,d);
        const double eyeHeight=inspect.height;
        const double detailDistance=eyeHeight,detailX=inspect.x,detailZ=inspect.z;
        if(eyeHeight<.05)EM_ASM({
            Module['canvas'].dataset.macroFocus=JSON.stringify([$0,$1,$2,$3,$4]);
        },detailX,detailZ,camera.eye().x/units,camera.eye().z/units,camera.pitch);
        nav.moveHeight=eyeHeight;
        camera.zNear=std::min(camera.zNear,float(.1*eyeHeight*units));
        // Preserve depth precision at the skyline. For a 2 cm eye the
        // old 2 mm / 1.6 km frustum left the rim close to PRISMA's sky
        // depth cutoff. At grazing incidence the first ground intersection
        // is well ahead of the eye, so recover six times the depth range.
        const float skyline=std::clamp((camera.fovY*.65f-camera.pitch)/.15f,0.f,1.f);
        const float nearFloor=float(std::min(.012,.6*eyeHeight)*units);
        camera.zNear=std::lerp(camera.zNear,std::max(camera.zNear,nearFloor),skyline);
        // PRISMA invalidates jitter history when the near plane changes.
        // At inspection range keep it fixed through tilt, below the 2 cm
        // minimum eye clearance. Preserve the walking and VSM projections.
        if (!virtualSun && !nav.horizon && d<4.) {
            // Do not undo the skyline precision floor at the 2 cm stop.
            const float inspection=WebLocation::inspectionNear(d,units);
            camera.zNear=std::lerp(inspection,camera.zNear,float(Navigation::blend(d,1.5,4.)));
        }
        if(eva.active)camera.zNear=.065f*units;
        const auto localSunDir=location.sunDirection(nav.solarOffset);
        // Fade the direct beam as the solar disc sets. Keep distant terrain
        // lit per normal, since a single frame can straddle the terminator.
        const float limb=std::clamp(.5f+localSunDir.y/.0093f,0.f,1.f);
        const float daylight=limb*limb*(3.f-2.f*limb);
        bool virtualView=false;
#ifdef AIVERSE_WITH_WEBGPU
        virtualView=virtualSun && localSun && d<=24 && surfaceReady &&
            std::max(std::abs(detailX),std::abs(detailZ))<54.;
#endif
        // At centimetre scale an unscaled spot is smaller than one texel
        // of the 16-unit light map. Enlarge the entire scene, never just
        // the light. The nighttime factor depends on radius too so a long
        // grazing view can still fit its projected surface in the map.
        const double sunDetail=virtualView ? 1.-Navigation::blend(detailDistance,.085,1.) : 0.;
        const double beamDetail=1.-Navigation::blend(d,.085,1.);
        const double magnify=std::lerp(beamDetail,sunDetail,double(daylight));
        if (magnify>0.) {
            const float scale=float(std::exp2(7.*magnify));
            units*=scale;
            camera.target=camera.target*scale;
            camera.distance*=scale;
            camera.zNear*=scale;
            camera.zFar*=scale;
        }
        // Aim at the disk centre on entry and at the landing site on descent.
        const float focus=float(1737400.*units*Navigation::blend(d,650000.,orbitM));
        camera.target.y-=focus;
        camera.distance+=focus;
        const float orbit=surfaceReady ? float(WebLocation::globeWeight(d)) : 1.f;
        const bool fixed=d>=WebLocation::globeOnly;
        if (previous>=WebLocation::localOnly && d<WebLocation::localOnly) EM_ASM({Module['orbitView']();});
        if ((previous>=WebLocation::globeOnly)!=fixed || std::abs(std::log(d/previous))>.35 ||
            location.lat!=lat || location.lon!=lon) prisma.resetMotionHistory();
        previous=d;
        // The inverse pick operates in the site's tangent frame. The orbital
        // draw then uses a fixed Moon, with the eye transformed instead.
        location.previous=camera;
        location.radius=1737400.f*units;
        const float datum=float(groundDatum*units);
        location.previousDatum=groundDatum;
        location.previousUnits=units;
        if (d==nav.goal) location.cursor.active=false;
        const auto sunDirection=fixed ? location.lunarSun(nav.solarOffset) : localSunDir;
        if(surfaceReady && (d<100 || steps.focused) &&
           steps.update(dev,location,groundGrid,*ground,detailX,detailZ,d<(WebBudget::phone()?10:35),detailDistance)) {
#ifdef AIVERSE_WITH_WEBGPU
            ++sunEpoch;
#endif
            EM_ASM({Module['canvas'].dataset.steps=$0;},int(steps.trail.size()));
        }
        const bool craftChanged=hardware.update(dev,camera.eye()*(1.f/units),
            surfaceReady && !fixed,decode,eva.active && surfaceReady);
        if(eva.active) {
            EM_ASM({Module['canvas'].dataset.eva=JSON.stringify([$0,$1,$2,$3]);},nav.east,nav.south,eva.lift,eva.stride);
        }
#ifdef AIVERSE_WITH_WEBGPU
        if(craftChanged) ++sunEpoch;
#endif
        if(surfaceReady && (craftChanged || previousSite!=hardware.selected)) hardware.checkContact(groundGrid);
        if (moved || page || loading || craftWake || craftChanged) {
            const auto eye=camera.eye();
            EM_ASM({
                Module['projectSites']($0,$1,$2,$3,$4,$5,$6,$7,$8,$9,$10,$11,$12,
                    i=>Module['_lunarSiteVisible']($13,$14,$5/$10,$6/$10,$7/$10,i));
            },location.lat,location.lon,camera.yaw,camera.pitch,camera.fovY,
                eye.x,eye.y,eye.z,location.radius+datum,d,units,hardware.selected,int(surfaceReady),&hardware,&groundGrid);
        }
        if (updateView && d>=WebLocation::localOnly) {
            const auto eye=camera.eye();
            EM_ASM({
                Module['orbitView']($0,$1,$2,$3,$4,$5,$6,$7,$8,$9,$10);
            },location.lat,location.lon,camera.yaw,camera.pitch,camera.fovY,
                double(w)/h,eye.x,eye.y,eye.z,location.radius,datum);
            if (ready) orbital.update(dev,location,d);
        }
        orbital.bind(*globe);
        if (fixed) location.orbitPose(camera,location.radius+datum);
        const float direct=std::lerp(daylight,1.f,float(Navigation::blend(d,1000.,30000.)));
        renderer.lighting.sunDir=sunDirection;
        // Preserve orbital exposure. High sun on regolith needs no
        // close-range boost or bright ground bounce.
        const float highSun=std::clamp((localSunDir.y-.08f)/.58f,0.f,1.f);
        const float surface=1.f-orbit;
        const float horizonSun=surfaceReady ?
            distantSunVisibility(detailX,detailZ,d,localSunDir,height) : 1.f;
        renderer.lighting.sunIntensity=std::lerp(1.03f,1.00f-.53f*highSun,surface)*direct*horizonSun;
        const float fill=1.f-.62f*surface;
        renderer.lighting.skyColor={.10f*fill,.10f*fill,.105f*fill};
        renderer.lighting.groundColor={.24f*fill,.235f*fill,.225f*fill};
        prisma.setPhysicalSky(webSky(fixed ? WebLocation::a : location.lat,units,true));
        EM_ASM({
            const state=Module['canvas'].dataset;
            state.sunDirection=JSON.stringify([$0,$1,$2]);
            state.daylight=$3;
            state.moonCentred=$4;
            state.orbitWeight=$5;
            state.farMetres=$6;
            if (state.solarMinutes!==String($7)) {
                state.solarMinutes=$7;
                document.getElementById('clock').textContent='☼ '+String(Math.floor($7/60)).padStart(2,'0')+
                    ':'+String($7%60).padStart(2,'0')+' · local';
            }
        },sunDirection.x,sunDirection.y,sunDirection.z,daylight,int(fixed),orbit,camera.zFar/units,
            int(60*WebLocation::localHour(clockLongitude,nav.solarOffset)+.001)%1440);
        webShadows(renderer,camera,surfaceReady && !fixed,hardware.sites,virtualView,units,regional);
        if (surfaceReady && ground) {
            // At inspection height, retain the material of the target as
            // pitch changes. Return to the immediate soil at walking height.
            const double chartDistance=std::lerp(detailDistance,d,Navigation::blend(detailDistance,.45,2.));
            charts.configure(*ground,chartDistance);
            if(stones && charts.first>=0) {
                // Dust averages 153/255, landing albedo about 206/255.
                // Match the linear colour gain through the same crossfade.
                // Retain mineral variation and the vertex contact shading.
                const float survey=float(Navigation::blend(std::log(chartDistance/.019)/std::log(2.37),6.,7.));
                const float gain=std::lerp(1.f,1.78f,survey)*std::lerp(1.f,groundGrid.groundTint,survey);
                for(auto& material:stones->materials)
                    material.baseColor={gain,.985f*gain,.97f*gain,1};
            }
        }
        field.closeRock=eyeHeight<.48 && nav.showDetail && surfaceReady &&
            facingRock(camera.eye()*(1.f/units),render::normalize(camera.target-camera.eye()));
        if (!field.update(dev,groundGrid,charts,detailX,detailZ,detailDistance,frameId,anchorX,anchorZ,nav.showDetail&&surfaceReady)) {
            started=fail("regolith upload"); return;
        }
        if (field.pending()) remaining=settle;
        strata.begin(camera,w,h);
        // Find the first centre-ray crossing in metres, independent of
        // rendering scale. Limit the search for rays above the horizon.
        const int macro=field.level();
        const float lensWeight=macro ? float(1.-Navigation::blend(eyeHeight,.035,4.)) : 0;
        if(lensWeight>0) {
            const auto eye=camera.eye()*(1.f/units);
            const auto dir=render::normalize(camera.target-camera.eye());
            float target=std::min(16.f,float(d));
            float t=0;
            for(int i=0;i<80 && t<16;++i) {
                const float gap=eye.y+t*dir.y-float(height(eye.x+t*dir.x,eye.z+t*dir.z));
                if(gap<=.0003f) {target=t;break;}
                t+=std::clamp(.65f*gap,.00025f,.45f);
            }
            if(field.closeRock)target=std::min(target,rockDepth);
            if(!lensActive || target>lensDistance*2 || target<lensDistance*.5f)
                lensDistance=target;
            else lensDistance=std::lerp(lensDistance,target,float(-std::expm1(-20*dt)));
            const float distance=std::max(.05f,lensDistance*units);
            // PRISMA clamps the focus plane to 5 cm. At 2 cm clearance
            // keep the foreground and the centre hit inside the sharp interval.
            // Fade by clearance so a stone changing the detail tier cannot
            // switch the entire foreground in and out of focus.
            const float close=float(1.-Navigation::blend(eyeHeight,.035,.12));
            const float band=std::max(.01f,distance*(macro==3?.28f:macro==2?.4f:.58f));
            const float sharp=std::lerp(band,2.f*distance,close);
            const float blur=std::lerp(std::lerp(2.5f,7.f,lensWeight),2.f,close)*std::min(1.f,lensWeight*5);
            prisma.setViewDepthOfField(prisma.viewId(),{true,distance,sharp,blur});
        } else if(lensActive)prisma.setViewDepthOfField(prisma.viewId(),{false});
        lensActive=lensWeight>0;
        renderer.beginScene(prisma.jitteredCamera(camera,w,h),w,h);
        render::PointLight beam;
        const float lamps=webLamps(renderer,camera,units,eyeHeight,daylight,beamU,beamV,float(w)/h,eva.active,&beam);
        lean.clearSky(eyeHeight<.4 ? 2.4e-5f : 0.f);
        lean.resolve(eyeHeight*camera.fovY/h);
        if(lean.ready())lean.begin(renderer,lamps>0 ? &beam : nullptr);
        lampOn=lamps>0;
        EM_ASM({Module['canvas'].dataset.lamps=$0;},lamps);
        if (!virtualView) strata.includeSun(renderer);
        renderer.setMacroAutoDetail(false);
#ifdef AIVERSE_WITH_WEBGPU
        const float extent=units>1.f ? 8050.f : 3200.f;
        const bool vsm=virtualView &&
            renderer.setSunVsmSourceBounds({-extent,-extent,-extent},{extent,extent,extent}) &&
            renderer.setSunVsmAudience({1,3,1,UINT32_MAX,0}) && renderer.requestSunVsmLighting(sunEpoch);
#endif
#ifdef AIVERSE_WITH_WEBGPU
        // The contact mesh can submit before the ground. Keep material
        // addresses stable until all queued draws have been consumed.
        if(vsm) {
            charts.fine.resize(2,charts.fine.front());
            charts.fine[1].castShadow=units<=1.f;
            if(charts.weight>.001f) charts.coarse.resize(2,charts.coarse.front());
        }
#endif
        const int tier=field.level();
#ifdef AIVERSE_WITH_WEBGPU
        int refused=0;
#endif
        // Keep the blended layer more than one D24 step closer on
        // receding slopes. Limit separation at nearby contact edges.
        const float chartLift=std::clamp(camera.zFar/(8388608.f*camera.zNear),.00005f,.00032f);
        const bool carved=surfaceReady && d<100 && steps.resident && groundGrid.pressed;
        world.each<Body>([&](Entity id,const Body& body) {
            render::ModelDraw draw;
            if(body.site==-5)return;
            draw.model=body.model;
            // The local light map compares caster depth to one flat
            // groundY. Terrain above that plane would shadow itself in
            // sheets. Retain the actual equipment and stone silhouettes.
            if(lamps>.5f && (body.site==-3 || body.model==ground.get() || field.owns(body.model)))
                draw.flags|=render::kDrawNoCastShadow;
            draw.persistentId=id.packed();
            draw.world=render::mat4::scale({units,units,units});
            if(body.site==-4) {
                if(surfaceReady && names.visible(camera.eye(),units,d,camera.fovY,h)) {
                    draw.flags|=render::kDrawNoCastShadow;
                    renderer.drawModel(draw);
                }
                return;
            }
            if(body.site==-3) {
                if(!carved)return;
                if(lean.ready()) { leanDust(nullptr,steps.mesh,{},draw); return; }
                draw.materials=&charts.fine;
                renderer.drawModel(draw);
                if(charts.weight>.001f) {
                    const float lift=chartLift;
                    const float k=units*(1-lift);
                    draw.world=render::mat4::translate(camera.eye()*lift)*render::mat4::scale({k,k,k});
                    draw.flags=render::kDrawNoCastShadow;
                    draw.materials=&charts.coarse;
                    draw.persistentId^=uint64_t(1)<<62;
                    renderer.drawModel(draw);
                }
                return;
            }
            if (body.site==-2) {
                const auto& suit=hardware.families.at("suit").mesh;
                if(!eva.active || !surfaceReady || !suit)return;
                using M=render::mat4;
                eva.animate(*suit);
                draw.model=suit.get();
                draw.nodeWorld=&eva.joints;
                if(lamps>.5f)draw.flags|=render::kDrawNoCastShadow;
                draw.world=draw.world*M::translate({float(nav.east),float(height(nav.east,nav.south)+eva.lift),float(nav.south)})*
                    M::rotateY(camera.yaw+3.14159265f)*M::translate({0,0,-.17f});
                if(WebBudget::phone() && lean.ready() && lean.equip(*suit,draw.world,&eva.joints,!(draw.flags&render::kDrawNoCastShadow)))return;
                renderer.drawModel(draw);
                return;
            }
            if (body.site>=0) {
                const auto& site=hardware.sites[body.site];
                if (!site.near || !site.family->mesh) return;
                draw.model=site.family->mesh.get();
                draw.world=draw.world*render::mat4::translate(site.position)*site.attitude;
                if(WebBudget::phone() && lean.ready() && lean.equip(*draw.model,draw.world,nullptr,true))return;
                renderer.drawModel(draw);
                return;
            }
            if(body.model==&earth.mesh) {
                using M=render::mat4;
                const auto base=M::rotateX(float(WebLocation::a))*M::rotateZ(float(WebLocation::b));
                const auto frame=fixed?base:location.frame()*base;
                const auto direction=frame.transformPoint({0,1,0});
                if(!fixed && direction.y<-.017f-std::sqrt(2.*eyeHeight/1737400.))return;
                const float distance=camera.zFar*.72f,radius=.0166f*distance;
                const auto inverse=M::rotateZ(float(-WebLocation::b))*M::rotateX(float(-WebLocation::a));
                earth.phase(dev,nav.solarOffset,inverse.transformPoint(location.lunarSun(nav.solarOffset)));
                draw.world=M::translate(camera.eye()+direction*distance)*frame*M::scale({radius,radius,radius});
                draw.flags=render::kDrawUnlit|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow;
                renderer.drawModel(draw);
                return;
            }
            if (body.model==&solar.mesh) {
                if ((fixed || localSunDir.y>-.00465f-std::sqrt(2.*eyeHeight/1737400.)) &&
                    solar.place(draw,camera,sunDirection)) renderer.drawModel(draw);
                return;
            }
            if (field.owns(body.model)) {
                if (!field.prepare(draw)) return;
                draw.world=render::mat4::scale({units,units,units})*draw.world;
            } else if (body.model==globe.get()) {
                if (orbit<=0) return;
                const float radius=location.radius;
                // Project the same disk in front of the regional relief during
                // the overlap, preserving its angular size and texture footprint.
                const float scale=orbit<1 ? .84f : 1.f;
                draw.world=render::mat4::scale({radius*scale,radius*scale,radius*scale});
                if (!fixed) {
                    const auto centre=render::float3{0,-radius-datum,0}*scale+camera.eye()*(1-scale);
                    draw.world=render::mat4::translate(centre)*location.frame()*draw.world;
                }
                if (orbit<1) {
                    for(auto& mat:shell) mat.baseColor.w=orbit;
                    draw.materials=&shell;
                }
            } else {
                if (!surfaceReady || orbit>=1) return;
                if (body.model==ground.get()) {
                    draw.materials=&charts.fine;

                } else if (body.model==stones.get() && d>2000) return;
            }
#ifdef AIVERSE_WITH_WEBGPU
            if (vsm && body.model==ground.get()) {
                draw.model=localSun.get();

            }
            if (body.model==stones.get() && stones->materials.size()==2)
                stones->materials[1].castShadow=units<=1.f;
#endif
            if(WebBudget::phone()) {
                const auto eye=camera.eye()*(1.f/units);
                const float pixel=camera.fovY/h;
                if(body.model==ground.get())
                    tiles.select(*ground,eye,pixel,cell*float(std::lerp(1.,.45,Navigation::blend(d,800.,3000.))),
                        WebGround::spokes,carved);
                if(body.model==stones.get())stoneCasts=&heaps.select(*stones,eye,pixel,2.5f*cell/finest,
                        1.5f*cell/finest*renderer.shadowWorldTexelMetres()/units);
            } else if(body.model==ground.get()) {
                // Keep the radial rings. Exactly one triangulation owns the core.
                auto* surfaceModel=ground.get();
#ifdef AIVERSE_WITH_WEBGPU
                if(vsm)surfaceModel=localSun.get();
#endif
                auto& p=surfaceModel->meshes.front().primitives.front();
                const auto end=p.firstIndex+p.indexCount;
                p.firstIndex=carved?groundGrid.coreIndices:0;
                p.indexCount=end-p.firstIndex;
            }
            // Avoid losing a distant low-sun blocker to a different
            // simplified silhouette when the view changes by one zoom step.
            const bool polarSurvey=polar>.75f && d>3000 && d<90000;
            const bool tread=macro || (d<35 && groundGrid.coreSize>WebGround::n*WebGround::n);
            const bool fullRock=!lean.ready() && stones && body.model==stones.get() && field.macroRocks(*stones,draw);
            if(!fullRock && (body.model!=ground.get() || (!carved && !tread && !polarSurvey)))strata.select(draw);
            if(lean.ready() && leanBody(body.model,draw,orbit))return;
            if(body.model==globe.get() && draw.model!=body.model) orbital.bind(const_cast<render::Model&>(*draw.model));
            renderer.drawModel(draw);
#ifdef AIVERSE_WITH_WEBGPU
            if (vsm && !refused && renderer.sunVsmCasterPages() &&
                renderer.sunVsmCasterPages()->roster().stats().refusal!=render::SunVsmCasterRefusal::None)
                refused=body.model==ground.get()?1:body.model==stones.get()?2:body.site>=0?3:4;
#endif
            if (body.model==ground.get() && charts.weight>.001f) {
                // Bias toward the eye along each projected ray, preserving
                // screen coverage while avoiding coplanar depth flicker.
                const float lift=chartLift;
                const float k=units*(1-lift);
                draw.world=render::mat4::translate(camera.eye()*lift)*render::mat4::scale({k,k,k});
                draw.flags=render::kDrawNoCastShadow;
                draw.materials=&charts.coarse;
                draw.persistentId^=uint64_t(1)<<62;
                renderer.drawModel(draw);
            }
        });
        if(surfaceReady && orbit<1)routes.draw(renderer,camera.eye()*(1.f/units),units,camera.fovY/h,lean.ready()?lean.skyBias():0.f);
        gfx::PassDesc pass;
        if(lean.ready())EM_ASM({Module['canvas'].dataset.lean=JSON.stringify([$0,$1,$2]);},
            double(lean.triangles),double(lean.shadowTriangles),lean.draws);
        pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        pass.clearColor[3]=1;
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
        prior=std::exchange(submitted,dev.gpuSubmissionFence());
        if(lean.ready() && WebBudget::phone())pace();
        if (strata.changed || strata.minDepth!=lastLo || strata.maxDepth!=lastHi) remaining=settle;
        EM_ASM({
            Module['canvas'].dataset.renderStats=JSON.stringify({
                rendered:$0,blocked:$1,remaining:$2,draws:$3,ranges:$4,compactUploads:$5
            });
        },frames+1,blocked,remaining,renderer.drawCalls(),strata.ranges,strata.uploads);
#ifdef AIVERSE_WITH_WEBGPU
        const auto& sun=renderer.sunVsmLightingStats();
        const auto* pages=renderer.sunVsmCasterPages();
        EM_ASM({
            Module['canvas'].dataset.sunVsm=JSON.stringify({requested:!!$0,admitted:!!$1,draws:$2,fallbacks:$3,refusal:$4,casters:$5,jobs:$6,complete:$7,binding:$8,source:$9});
        },int(vsm),int(sun.admitted),int(sun.modelDraws),int(sun.pipelineFallbacks),
          pages?int(pages->stats().refusal):-1,pages?int(pages->stats().encodedCasters):0,
          pages?int(pages->stats().depth.jobsScheduled):0,int(pages && pages->stats().roster.complete),
          int(pages && pages->stats().sampleBindingReady),refused);
#endif
        // Drain completed sun depth targets after zoom/quality transitions.
        // Leave in-flight targets on the engine's retirement queue.
        if (renderer.pendingTargetRetirements()) (void)renderer.collectRetiredTargets();
        if (renderer.pendingProgramRetirements()) (void)renderer.collectRetiredPrograms();
        if (prisma.pendingTargetRetirements()) (void)prisma.collectRetiredTargets();
        if (!virtualSun) {
            const auto& aa=prisma.stats();
            const auto* report=prisma.effectReport(prisma.viewId());
            bool smaa=false;
            if (report) for (const auto& effect:report->effects)
                if (effect.type==render::PrismaType::Smaa) smaa=effect.encoded;
            EM_ASM({
                Module['canvas'].dataset.taa=JSON.stringify({
                    resolved:$0,jittered:$1,x:$2,y:$3,smaa:$4,near:$5
                });
            },int(aa.temporalResolved),int(aa.temporalJittered),aa.jitterPixelX,aa.jitterPixelY,int(smaa),camera.zNear);
        }
        if(lensActive) {
            bool encoded=false;
            if(const auto* report=prisma.effectReport(prisma.viewId()))
                for(const auto& effect:report->effects)
                    if(effect.type==render::PrismaType::DepthOfField)encoded=effect.encoded;
            render::Prisma::DepthOfFieldOverride lens{};
            prisma.viewDepthOfField(prisma.viewId(),lens);
            EM_ASM({Module['canvas'].dataset.lens=JSON.stringify([$0,$1,$2,$3,$4]);},
                lensDistance,int(encoded),lens.focusDistance,lens.focusRangeMeters,lens.maxBlur);
        }
        if (++frames==12) {
            const auto& stats=prisma.stats();
            const auto* report=prisma.effectReport(prisma.viewId());
            bool fxaa=false;
            if (report) for (const auto& effect:report->effects)
                if (effect.type==render::PrismaType::Fxaa) fxaa=effect.encoded;
            std::printf("Apollo 11 frame=12 temporalResolved=%d temporalJittered=%d AA=%s\n",
                        int(stats.temporalResolved),int(stats.temporalJittered),
                        stats.temporalResolved ? "TAA" : fxaa ? "FXAA" : "none");
        }
        if (moved || lastLo!=strata.minDepth || lastHi!=strata.maxDepth || tier!=lastTier || east!=nav.east || south!=nav.south || distance!=nav.distance) {
            lastTier=tier;
            lastLo=strata.minDepth; lastHi=strata.maxDepth;
            lat=location.lat; lon=location.lon;
            east=nav.east; south=nav.south; distance=nav.distance;
            const auto target=location.target(nav);
            const auto eye=camera.eye();
            EM_ASM({
                Module['canvas'].dataset.focusWeight=$14;
                Module['canvas'].dataset.tiltPitch=$15;
                Module['canvas'].dataset.eye=JSON.stringify([$11,$12,$13]);
                if (Module['lunarPose']) Module['lunarPose']($0,$1,$2,$3,$4,$5,$6,$7,$8,$9,$10);
            },
                east,south,distance,tier,lastLo,lastHi,target.lat/WebLocation::rad,target.lon/WebLocation::rad,location.seed(),
                renderer.shadowWorldTexelMetres()/units,eyeHeight,eye.x/units,eye.y/units,eye.z/units,lensWeight,camera.pitch);
        }
        if (!ready) {
            ready=true;
            std::printf("Apollo 11 rendered. PRISMA physical sky %d\n",int(prisma.stats().physicalSkyEncoded));
            EM_ASM({ if (Module['lunarReady']) Module['lunarReady'](); });
        }
    }

    void shutdown() {
        pilot.cancel();
        names.clear(*device);
        routes.shutdown(*device);
        solar.release(*device);
        render::releaseModel(*device,earth.mesh);
        field.release(*device);
        strata.shutdown(*device);
#ifdef AIVERSE_WITH_WEBGPU
        if (localSun) render::releaseModel(*device,*localSun);
#endif
        if (globe && orbital.slot>=0) globe->images[orbital.slot]=std::move(previewNormal);
        if (globe && orbital.colorSlot>=0) globe->images[orbital.colorSlot]=std::move(previewColor);
        if (globe) render::releaseModel(*device,*globe);
        if (orbital.fence && device->resourceRetirementComplete(orbital.fence))
            device->endResourceRetirement(orbital.fence);
        if (orbital.atlas.id) device->destroyTexture(orbital.atlas);
        if (orbital.colorAtlas.id) device->destroyTexture(orbital.colorAtlas);
        lean.release(*device,leanGround);
        lean.release(*device,leanStones);
        lean.shutdown(*device);
        if (stones) render::releaseModel(*device,*stones);
        if (ground) render::releaseModel(*device,*ground);
        if(steps.resident)render::releaseModel(*device,steps.mesh);
        hardware.release(*device);
        charts.release(*device);
        if (postReady) prisma.shutdown();
        if (renderReady) renderer.shutdown();
    }
};
}

int aiverseMain(int,char**) {
    setenv("AIVERSE_PRISMA_TEMPORAL","1",1);
    setenv("AIVERSE_PRISMA_JITTER","1",1);
    static std::unique_ptr<Apollo> app;
    platform::AppConfig cfg;
    cfg.title="GENESIS Apollo 11";
    cfg.highDpi=WebBudget::phone();
    if(WebBudget::phone()) {
        // WebLean carries GLSL only.
        cfg.graphics="webgl2";
        WebGround::n=321;
        WebGround::rings=545;
        WebGround::spokes=672;
        WebCraters::pitch=.0185;
        setenv("AIVERSE_WEB_MAX_PIXELS","285000",1);
    }
#ifdef AIVERSE_WITH_WEBGPU
    // This pin only reads the logical texture slot layout from the URL.
    // The recorded SunVSM shaders use indices 25/26 but bind <16 textures.
    // Leave gfx unset for PlatformWeb's adapter policy and fallback.
    EM_ASM({
        const url=new URL(location.href);
        if (!url.searchParams.has("webgpuslots") && !url.searchParams.has("webgputier")) {
            Module['lunarEntry']=url.href;
            url.searchParams.set("webgpuslots","32");
            history.replaceState(history.state,"",url.href);
        }
    });
#endif
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& dev) {
#ifdef AIVERSE_WITH_WEBGPU
        EM_ASM({
            if (Module['lunarEntry']) {
                history.replaceState(history.state,"",Module['lunarEntry']);
                delete Module['lunarEntry'];
            }
            Module['canvas'].dataset.backend=$0?"webgpu":"webgl2";
        },int(dev.info().backend==gfx::Backend::WebGPU));
#endif
        app=std::make_unique<Apollo>();
        app->init(dev);
    };
    cb.event=[](const platform::Event& event) { if (app) app->pilot.event(event); };
    cb.frame=[](gfx::Device& dev,double dt) { app->frame(dev,dt); };
#ifdef AIVERSE_WITH_WEBGPU
    cb.afterFrame=[](gfx::Device& dev) {
        if (app && app->virtualSun && app->submitted==dev.frameSerial() &&
            app->submitted>dev.gpuCompletedFence()) {
            emscripten_async_call(Apollo::pollSubmission,app.get(),1);
            emscripten_pause_main_loop();
        }
    };
#endif
    cb.shutdown=[] { if (app) app->shutdown(); app.reset(); };
    emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW,nullptr,true,
        [](int,const EmscriptenFocusEvent*,void*) -> bool {
            if (app) app->pilot.cancel();
            return false;
        });
    return platform::run(cfg,cb);
}
