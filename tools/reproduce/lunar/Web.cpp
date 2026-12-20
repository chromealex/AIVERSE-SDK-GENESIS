// Direct-to-scene HTML5 build of the Apollo 11 landing site.
// GPU-TWIN: exempt — asset I/O, camera placement and existing rendering services.
#include "FlightCamera.h"
#include "LunarSky.h"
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
    std::unique_ptr<render::Model> ground,lander,stones;
    bool started=false,renderReady=false,postReady=false,ready=false;
    unsigned frames=0;
    double east=0,south=0,distance=0;

    std::vector<float> axis,heights;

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
        // uploadModel can discard CPU geometry. Retain the one shared axis and Y samples.
        if (&model==&ground) {
            // The glTF loader reindexes by triangle traversal, not by authored vertex order.
            std::vector<render::float3> samples;
            samples.reserve(model->vertices.size());
            for (const auto& vertex:model->vertices) samples.push_back(vertex.pos);
            std::sort(samples.begin(),samples.end(),[](auto a,auto b) {
                return a.z==b.z ? a.x<b.x : a.z<b.z;
            });
            const size_t n=size_t(std::sqrt(samples.size()));
            if (n<2 || n*n!=samples.size()) return fail(path+" grid dimensions");
            for (size_t i=0;i<n;++i) {
                const float x=samples[i].x;
                if (i && x<=axis.back()) return fail(path+" grid axis");
                axis.push_back(x);
            }
            for (const auto& sample:samples) {
                const size_t i=heights.size();
                if (sample.x!=axis[i%n] || sample.z!=axis[i/n]) return fail(path+" grid layout");
                heights.push_back(sample.y);
            }
        }
        if (&model==&lander && !lunar::pleatLander(*model)) return fail(path+" blanket geometry");
        if (!render::uploadModel(*device,*model)) return fail(path+" upload");
        world.add<Body>(world.create(),Body{model.get()});
        return true;
    }

    // Sample the rendered triangle under the target and eye on the nonuniform grid.
    double height(double x,double z) const {
        const auto cell=[&](double v) -> size_t {
            const size_t next=std::upper_bound(axis.begin(),axis.end(),v)-axis.begin();
            return std::clamp<size_t>(next,1,axis.size()-1)-1;
        };
        const size_t i=cell(x),j=cell(z),n=axis.size(),a=i+n*j;
        const double s=std::clamp((x-axis[i])/(axis[i+1]-axis[i]),0.,1.);
        const double t=std::clamp((z-axis[j])/(axis[j+1]-axis[j]),0.,1.);
        // geometry.mesh joins the top-right and bottom-left vertices.
        if (s+t<=1) return heights[a]*(1-s-t)+heights[a+1]*s+heights[a+n]*t;
        return heights[a+n+1]*(s+t-1)+heights[a+1]*(1-t)+heights[a+n]*(1-s);
    }

    bool init(gfx::Device& dev) {
        device=&dev;
        renderReady=renderer.init(dev);
        if (!renderReady) return fail("Renderer3D");
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA");
        // PRISMA suppresses FXAA on frames with a successful temporal resolve.
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[
            {"type":"temporalResolve","historyWeight":0.86,"jitterPixels":0.5,"minQuality":"high"},
            {"type":"fxaa"}]})"),Json());
        prisma.setQuality(render::PrismaQuality::High);
        prisma.setPhysicalSky(lunarSky(.67416*3.141592653589793/180.,1,true));
        if (!load("landing.glb",ground) || !load("craft/lm.glb",lander)) return false;
        stones=gravel([this](double x,double z) { return height(x,z); });
        if (!stones || stones->vertices.empty() || !render::uploadModel(dev,*stones))
            return fail("gravel upload");
        world.add<Body>(world.create(),Body{stones.get()});
        view=world.create();
        auto& nav=world.add<Navigation>(view);
        nav.horizon=true;
        nav.azimuth=-2.;
        nav.set(10.);
        auto& light=renderer.lighting;
        light.sunDir={-1,.42f,.05f};
        light.sunColor={1.f,.994f,.985f};
        light.sunIntensity=1.73f;
        light.skyColor={.10f,.10f,.105f};
        light.groundColor={.24f,.235f,.225f};
        light.fogColor={};
        light.fogDensity=0;
        light.shadowSoftness=.006f;
        light.srgbModels=true;
        started=true;
        return true;
    }

    void frame(gfx::Device& dev,double dt) {
        if (!started || !dev.framebufferWidth() || !dev.framebufferHeight()) return;
        auto& nav=world.get<Navigation>(view);
        if (!pilot.update(nav,std::clamp(dt,0.,.1))) pilot.cancel();
        nav.goal=std::clamp(nav.goal,2.,120.);
        nav.distance=std::clamp(nav.distance,2.,120.);
        auto camera=nav.camera(1);
        nav.place(camera,1,true,[this](double x,double z) { return height(x,z); });
        camera.zFar=1200;
        const float reach=std::max(camera.distance*1.25f,8.f);
        renderer.setShadowBounds(camera.target+render::float3{-reach-12,-reach,-reach},
                                 camera.target+render::float3{reach,reach,reach});
        const int w=dev.framebufferWidth(),h=dev.framebufferHeight();
        renderer.beginScene(prisma.jitteredCamera(camera,w,h),w,h);
        world.each<Body>([this](Entity id,const Body& body) {
            render::ModelDraw draw;
            draw.model=body.model;
            draw.persistentId=id.packed();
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
        if (!ready || east!=nav.east || south!=nav.south || distance!=nav.distance) {
            east=nav.east; south=nav.south; distance=nav.distance;
            EM_ASM({ if (Module['lunarPose']) Module['lunarPose']($0,$1,$2); },east,south,distance);
        }
        if (!ready) {
            ready=true;
            std::printf("Apollo 11 rendered. PRISMA physical sky %d\n",int(prisma.stats().physicalSkyEncoded));
            EM_ASM({ if (Module['lunarReady']) Module['lunarReady'](); });
        }
    }

    void shutdown() {
        pilot.cancel();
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
