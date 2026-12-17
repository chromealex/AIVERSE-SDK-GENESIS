// Fixed lunar views using the engine's model loader, Renderer3D and PRISMA.
#include "engine/core/ECS.h"
#include "engine/data/PngWriter.h"
#include "engine/platform/Platform.h"
#include "engine/render/Model.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

using namespace aiverse;
namespace {
namespace fs=std::filesystem;
struct Surface { float unitsPerM; };
struct View {
    render::Camera3D camera;
    render::Lighting light;
};

struct Capture {
    fs::path file,output;
    World world;
    Entity view;
    gfx::Device* device=nullptr;
    render::Renderer3D renderer;
    render::Prisma prisma;
    std::unique_ptr<render::Model> model;
    bool crater=false,farSide=false,rendererReady=false,postReady=false,ready=false;
    int frameIndex=0;
    std::atomic<int> result{0};

    void fail(const char* reason) {
        std::fprintf(stderr,"Lunar capture failed: %s\n",reason);
        result=-1;
        platform::requestQuit();
    }

    void init(gfx::Device& dev) {
        device=&dev;
        rendererReady=renderer.init(dev);
        if (!rendererReady) return fail("Renderer3D");
        renderer.setShadowQuality(render::ShadowQuality::High);
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA");
        std::vector<std::string> issues;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"sharpen","amount":0.30},{"type":"smaa"}]})"),Json(),&issues);
        if (!issues.empty() || !prisma.active()) return fail("postprocessing configuration");

        // Only a self-contained GLB. The reader never resolves sidecar paths.
        auto read=[this](const std::string& name,std::string& bytes) {
            if (name!=file.filename().string()) return false;
            std::ifstream input(file,std::ios::binary);
            if (!input) return false;
            bytes.assign(std::istreambuf_iterator<char>(input),{});
            return !input.bad();
        };
        model=render::loadModel(file.filename().string(),read);
        if (!model || model->vertices.empty() || model->indices.empty()) return fail("empty lunar GLB");
        const auto vertices=model->vertices.size(),triangles=model->indices.size()/3;
        if (!render::uploadModel(dev,*model)) return fail("upload");
        bool textured=false;
        for (const auto& material:model->materials) {
            if (render::resolvedMaterialTexture(*model,material,&render::Material::baseTex).valid() &&
                render::resolvedMaterialTexture(*model,material,&render::Material::normalTex).valid())
                textured=true;
        }
        if (!textured) return fail("base color or normal map missing");

        // Preserve the GLB aspect and terrain relief under a single uniform
        // scale. One scene unit represents 2 km here or 100 km globally.
        const Entity surface=world.create();
        world.add<Surface>(surface,Surface{crater ? .0005f : .00001f});
        view=world.create();
        auto& shot=world.add<View>(view);
        auto& camera=shot.camera;
        camera.target={0,0,crater ? 0.f : -1.7f};
        camera.ortho=true;
        camera.yaw=crater ? .205f : (farSide ? -1.f : 1.f)*1.57079633f;
        camera.pitch=crater ? .700f : .020f;
        camera.distance=crater ? 120.f : 54.f;
        camera.orthoHalfHeightOverride=crater ? 21.5f : 19.2f;
        auto& light=shot.light;
        // Each plate has its own phase. +Y is the globe's north pole. In
        // Copernicus coordinates +Y is up and +Z points south. These local
        // directions place the subsolar latitude near one degree north.
        light.sunDir=crater ? render::float3{-1,.171f,.011f} :
                     render::float3{farSide ? -.752f : .705f,.020f,-1};
        light.sunColor={1.f,.994f,.985f};
        light.sunIntensity=crater ? 1.47f : .80f;
        light.skyColor={.014f,.014f,.016f};
        light.groundColor={.006f,.006f,.007f};
        light.fogColor={};
        light.fogDensity=0;
        light.shadowSoftness=crater ? .023f : .03f;
        light.srgbModels=true;
        ready=true;
        std::printf("Lunar %s, Renderer3D PRISMA %s, %zu vertices, %zu triangles, color and normal uploaded\n",
                    crater ? "Copernicus" : farSide ? "Far side" : "Moon",
                    dev.info().backend==gfx::Backend::Metal ? "Metal" : "RHI",vertices,triangles);
    }

    void save(int w,int h,const std::vector<uint8_t>& pixels) {
        if (w<=0 || h<=0 || pixels.size()!=size_t(w)*h*4) { result=-1; return; }
        auto png=data::pngEncodeRgba8Stored(w,h,pixels);
        std::ofstream out(output,std::ios::binary);
        out.write(reinterpret_cast<const char*>(png.data()),std::streamsize(png.size()));
        out.close();
        if (out) std::printf("Captured %dx%d RGBA\n",w,h);
        result=out ? 1 : -1;
    }

    void frame(gfx::Device& dev) {
        if (result!=0) return platform::requestQuit();
        if (!ready || ++frameIndex>180) return fail("readback unavailable");
        if (frameIndex==4) dev.captureNextFrame([this](int w,int h,std::vector<uint8_t> rgba){
            save(w,h,rgba);
        });
        auto& shot=world.get<View>(view);
        renderer.lighting=shot.light;
        renderer.beginScene(shot.camera,dev.framebufferWidth(),dev.framebufferHeight());
        world.each<Surface>([this](Entity id,const Surface& surface) {
            const float s=surface.unitsPerM;
            render::ModelDraw draw;
            draw.model=model.get();
            draw.persistentId=id.packed();
            draw.world=render::mat4::scale({s,s,s});
            renderer.drawModel(draw);
        });
        gfx::PassDesc pass;
        pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        pass.clearColor[3]=1;
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
    }

    void shutdown() {
        if (model) render::releaseModel(*device,*model);
        if (postReady) prisma.shutdown();
        if (rendererReady) renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    if (argc!=4 || (std::string(argv[1])!="moon" && std::string(argv[1])!="far" &&
                    std::string(argv[1])!="copernicus")) {
        std::fprintf(stderr,"usage: genesis_lunar_native moon|far|copernicus model.glb frame.png\n");
        return 2;
    }
    static Capture app;
    app.crater=std::string(argv[1])=="copernicus";
    app.farSide=std::string(argv[1])=="far";
    std::error_code ec;
    app.file=fs::absolute(argv[2],ec);
    if (ec) return 2;
    app.output=fs::absolute(argv[3],ec);
    if (ec) return 2;
    if (app.file.extension()!=".glb" || app.output.extension()!=".png" || !fs::is_regular_file(app.file,ec))
        return 2;
    platform::AppConfig cfg;
    cfg.title="GENESIS lunar surface";
    cfg.width=app.crater ? 2560 : 2048;
    cfg.height=app.crater ? 1600 : 2048;
    cfg.keepAspect=true;
    platform::AppCallbacks callbacks;
    callbacks.init=[](gfx::Device& dev) {
        try { app.init(dev); } catch (const std::exception&) { app.fail("model or renderer initialization"); }
    };
    callbacks.frame=[](gfx::Device& dev,double) { app.frame(dev); };
    callbacks.shutdown=[] { app.shutdown(); };
    const int code=platform::run(cfg,callbacks);
    return code ? code : app.result==1 ? 0 : 1;
}
