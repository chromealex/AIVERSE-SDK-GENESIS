// Direct-to-scene HTML5 build of the Apollo 11 landing site.
// GPU-TWIN: exempt — asset I/O, camera placement and existing rendering services.
#include "FlightCamera.h"
#include "LunarSky.h"
#include "WebGround.h"
#include "WebRegion.h"
#include "WebShadows.h"
#include "LanderFoil.h"
#include "LunarGravel.h"
#include "engine/core/ECS.h"
#include "engine/render/Model.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"

#include <emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>

namespace {
using namespace aiverse;
using namespace lunar::flight;
struct Body { render::Model* model; };

struct Apollo {
    World world;
    Entity view;
    Pilot pilot;
    render::Renderer3D renderer;
    render::Prisma prisma;
    gfx::Device* device=nullptr;
    std::unique_ptr<render::Model> ground,lander,stones,globe,region;
    bool started=false,renderReady=false,postReady=false,ready=false;
    unsigned frames=0;
    double east=0,south=0,distance=0;

    WebGround groundGrid;
    std::vector<render::Material> appearance,bare,closeDust,grains;
    bool surfaceReady=false;
    int lastTier=-1;
    double previous=orbitM;

    bool fail(const std::string& reason) {
        const std::string message="Apollo 11 initialization failed: "+reason;
        std::fprintf(stderr,"%s\n",message.c_str());
        EM_ASM({ if (Module['onAbort']) Module['onAbort'](UTF8ToString($0)); },message.c_str());
        return false;
    }

    bool load(const std::string& path,std::unique_ptr<render::Model>& model) {
        model=render::loadModel(path,[&](const std::string& name,std::string& bytes) {
            if (name!=path) return false;
            std::ifstream stream(path,std::ios::binary);
            if (!stream) return false;
            bytes.assign(std::istreambuf_iterator<char>(stream),{});
            return !stream.bad();
        });
        if (!model || model->vertices.empty()) return fail(path+" decode");
        if (&model==&ground) {
            if (!groundGrid.build(*model)) return fail("terrain grid");
            groundGrid.finishes(*model,bare,appearance,closeDust,grains);
        }
        if (&model==&lander && !lunar::pleatLander(*model)) return fail(path+" blanket geometry");
        if (!render::uploadModel(*device,*model)) return fail(path+" upload");
        world.add<Body>(world.create(),Body{model.get()});
        return true;
    }

    bool prepareSurface(gfx::Device& dev) {
        // Limit startup work to one scene resource per frame.
        if (!ground) return load("landing.glb",ground);
        if (!region) {
            region=webRegion();
            if (!region || !render::uploadModel(dev,*region)) return fail("regional upload");
            // Share the resident surface maps without another download or upload.
            region->images=ground->images;
            for (auto& image:region->images) image.borrowedTexture=true;
            auto& dust=region->materials.front();
            dust=appearance.front();
            dust.normalScale=.42f;
            dust.baseColor.x*=1.21f; dust.baseColor.y*=1.21f; dust.baseColor.z*=1.21f;
            dust.baseColor.w=1;
            world.add<Body>(world.create(),Body{region.get()});
        }
        else if (!lander) return load("craft/lm.glb",lander);
        else {
            stones=gravel([this](double x,double z) { return groundGrid.height(x,z); },true);
            if (!stones || stones->vertices.empty() || !render::uploadModel(dev,*stones))
                return fail("gravel upload");
            world.add<Body>(world.create(),Body{stones.get()});
            surfaceReady=true;
            EM_ASM({ Module['siteReady'](); });
        }
        return true;
    }

    bool init(gfx::Device& dev) {
        device=&dev;
        renderReady=renderer.init(dev);
        if (!renderReady) return fail("Renderer3D");
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA");
        // PRISMA suppresses FXAA on frames with a successful temporal resolve.
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[
            {"type":"temporalResolve","historyWeight":0.86,"jitterPixels":0.5,"minQuality":"high"},
            {"type":"fxaa"}]})"),Json());
        prisma.setQuality(render::PrismaQuality::High);
        prisma.setPhysicalSky(lunarSky(.67416*3.141592653589793/180.,1,true));
        if (!load("globe.glb",globe)) return false;
        view=world.create();
        auto& nav=world.add<Navigation>(view);
        nav.azimuth=-2.;
        nav.set(orbitM);
        auto& light=renderer.lighting;
        light.sunDir={-1,.42f,.05f};
        light.sunColor={1.f,.994f,.985f};
        light.sunIntensity=1.73f;
        light.skyColor={.10f,.10f,.105f};
        light.groundColor={.24f,.235f,.225f};
        light.fogColor={};
        light.fogDensity=0;
        light.srgbModels=true;
        started=true;
        return true;
    }

    void frame(gfx::Device& dev,double dt) {
        if (!started || !dev.framebufferWidth() || !dev.framebufferHeight()) return;
        if (ready && !surfaceReady && EM_ASM_INT({return Module['siteAvailable']?1:0;}))
            if (!prepareSurface(dev)) { started=false; return; }
        auto& nav=world.get<Navigation>(view);
        if (!pilot.update(nav,std::clamp(dt,0.,.1),false)) pilot.cancel();
        if (!surfaceReady) nav.distance=std::max(nav.distance,500000.);
        if ((nav.distance>220 && nav.goal>220) || nav.distance<.35) nav.horizon=false;
        const double d=nav.distance;
        const int w=dev.framebufferWidth(),h=dev.framebufferHeight();
        const float units=float(std::min(1.,1200./d));
        const double walk=nav.horizon ? Navigation::blend(d,.35,3.)*(1-Navigation::blend(d,45.,220.)) : 0.;
        auto pose=nav;
        pose.horizon=false;
        pose.azimuth+=1.30*walk;
        auto camera=pose.camera(units);
        camera.pitch=float(std::lerp(double(camera.pitch),std::clamp(.065+nav.tilt,-.35,1.52),walk));
        // Keep the regional footprint inside the curved mesh at high altitude.
        camera.pitch=std::max(camera.pitch,float(1.37*Navigation::blend(d,20000.,235000.)));
        camera.fovY=float(std::lerp(double(camera.fovY),1.2,walk));
        camera.zNear=float(d*units*(.10-.094*walk));
        camera.zFar=float(std::max(80*d,walk>0?1600.:0.)*units);
        // Keep the whole disk inside a portrait viewport too.
        camera.fovY+=float(Navigation::blend(d,250000,orbitM)*
            (2*std::atan(std::tan(.36)*std::max(1.,double(h)/w))-.70));
        // Move the focal point off the nozzle before passing the landing
        // gear. Remain in the same site frame all the way down to 2 cm.
        pose.east-=6.*(1-Navigation::blend(d,2.,10.));
        pose.place(camera,units,true,[this](double x,double z){ return groundGrid.height(x,z); });
        camera.target.y+=float(1.65*walk);
        // Aim at the disk centre on entry and at the landing site on descent.
        const float focus=float(1737400.*units*Navigation::blend(d,650000.,orbitM));
        camera.target.y-=focus;
        camera.distance+=focus;
        if (std::abs(std::log(d/previous))>.35) prisma.resetMotionHistory();
        previous=d;
        renderer.lighting.sunIntensity=float(1.73+.19*Navigation::blend(d,5000.,orbitM));
        prisma.setPhysicalSky(lunarSky(.67416*3.141592653589793/180.,units,true));
        webShadows(renderer,camera,d<=450);
        renderer.beginScene(prisma.jitteredCamera(camera,w,h),w,h);
        renderer.setMacroAutoDetail(false);
        const int tier=nav.showDetail && surfaceReady ? WebGround::detail(d) : 0;
        world.each<Body>([&](Entity id,const Body& body) {
            render::ModelDraw draw;
            draw.model=body.model;
            draw.persistentId=id.packed();
            draw.world=render::mat4::scale({units,units,units});
            if (body.model==globe.get()) {
                if (d<=480000) return;
                const float radius=1737400.f*units;
                draw.world=render::mat4::translate({0,-radius,0})*render::mat4::scale({radius,radius,radius});
            } else {
                if (!surfaceReady || d>480000) return;
                if (body.model==region.get()) {
                    if (d<100 && !walk) return;
                    draw.flags=render::kDrawNoCastShadow;
                } else if (body.model==ground.get()) {
                    draw.materials=tier==3 ? &grains : tier==2 ? &closeDust : tier==1 ? &appearance : &bare;
                } else if (d>2000) return;
            }
            renderer.drawModel(draw);
        });
        gfx::PassDesc pass;
        pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        pass.clearColor[3]=1;
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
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
        if (!ready || tier!=lastTier || east!=nav.east || south!=nav.south || distance!=nav.distance) {
            lastTier=tier;
            east=nav.east; south=nav.south; distance=nav.distance;
            EM_ASM({ if (Module['lunarPose']) Module['lunarPose']($0,$1,$2,$3); },east,south,distance,tier);
        }
        if (!ready) {
            ready=true;
            std::printf("Apollo 11 rendered. PRISMA physical sky %d\n",int(prisma.stats().physicalSkyEncoded));
            EM_ASM({ if (Module['lunarReady']) Module['lunarReady'](); });
        }
    }

    void shutdown() {
        pilot.cancel();
        if (globe) render::releaseModel(*device,*globe);
        if (region) render::releaseModel(*device,*region);
        if (ground) render::releaseModel(*device,*ground);
        if (lander) render::releaseModel(*device,*lander);
        if (stones) render::releaseModel(*device,*stones);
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
    cfg.highDpi=false;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& dev) {
        app=std::make_unique<Apollo>();
        app->init(dev);
    };
    cb.event=[](const platform::Event& event) { if (app) app->pilot.event(event); };
    cb.frame=[](gfx::Device& dev,double dt) { app->frame(dev,dt); };
    cb.shutdown=[] { if (app) app->shutdown(); app.reset(); };
    emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW,nullptr,true,
        [](int,const EmscriptenFocusEvent*,void*) -> bool {
            if (app) app->pilot.cancel();
            return false;
        });
    return platform::run(cfg,cb);
}
