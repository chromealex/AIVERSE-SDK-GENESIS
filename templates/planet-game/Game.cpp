// Planet Safari: the GENESIS game template. Ask for a planet, get its plants and animals as skinned,
// animated bodies, let them live (herds, flocks, hunters, reactions to you) and walk among them.
//
//   planet_game                              Earth, seed 7
//   planet_game '{"planet":"kepler-452b"}'   any `world` request: a catalogue planet, a preset, your own keys
//
// Keys: WASD walk, 1..5 planets (Earth, Kepler-452b, your heavy hot world, Kepler-442b at 9 Gyr, red star),
// N new seed, C camera close / far. Env: PLANET_GAME_AUTOPILOT=1 walks by itself (captures), PLANET_GAME_CLOSE=1 near camera,
// AIVERSE_SCREENSHOT / AIVERSE_EXIT_AFTER_FRAMES as for any AIVERSE app.
//
// Everything GENESIS-specific is in src/Kit.h: kit::read (reply -> plans), kit::bakeAnimal / bakePlant
// (plan -> GLB with clips), kit::species + kit::config (living::World), kit::Animator (behaviour -> clip).
// Assumptions: rolling ground with a lake from a sine field (replace with your terrain: the living world
// only needs a height function and a sea level); plants are static tubes scattered by layer cover.
#include "Kit.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/platform/Plugins.h"
#include "engine/render/Animation.h"
#include "engine/render/ImGuiLayer.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include "imgui.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace aiverse;
namespace ei=aiverse::lib::gameplay::inputflow;
namespace kit=aiverse::genesis::kit;
namespace living=aiverse::genesis::living;
namespace animate=aiverse::genesis::animate;
using render::float3;
using render::mat4;

namespace {

// The planets keys 1..5 switch to. Any `world` request works; "schema" pins the layout kit::read reads.
const char* const kPlanets[]={
    R"({"preset":"earth"})",
    R"({"planet":"kepler-452b"})",
    R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250,"oceanPermille":500})",
    R"({"planet":"kepler-442b","atAgeGyr":9})",
    R"({"preset":"redStar"})"};

std::string withSeed(std::string request,int seed) {
    request.pop_back();   // drop the closing brace
    return request+",\"seed\":"+std::to_string(seed)+",\"schema\":"+std::to_string(kit::kSchema)+"}";
}

// Ground: gentle hills around a lake at the origin. The living world reads the same function.
float height(float x,float z) {
    const float r=std::sqrt(x*x+z*z);
    return 2.2f*std::sin(x*.031f)*std::cos(z*.027f)+1.4f*std::sin((x+z)*.053f)-4.5f*std::exp(-r*r/(55.f*55.f))+1.2f;
}
constexpr float kSea=0, kHalf=170;

uint32_t rgb(std::array<float,3> c,float k=1) {
    auto e=[&](float v) { return std::pow(std::clamp(v*k,0.f,1.f),1/2.2f); };
    return render::rgbaf({e(c[0]),e(c[1]),e(c[2]),1});
}

struct Body {            // one baked species or plant layer on the GPU
    std::unique_ptr<render::Model> model;
    render::Mesh crown;  // woody plants: leaf mass (see foliage())
    animate::Library lib;
    kit::Body baked;
    float ground=0, centreX=0, centreZ=0;
};

std::unique_ptr<Body> upload(gfx::Device& dev,kit::Body baked,const std::string& name) {
    auto b=std::make_unique<Body>();
    const std::string bytes=baked.glb;
    b->model=render::loadModel(name+".glb",[&](const std::string&,std::string& out) { out=bytes; return true; });
    std::vector<std::string> names; std::vector<float> durations;
    for (const auto& c:b->model->clips) { names.push_back(c.name); durations.push_back(c.duration); }
    b->lib=kit::library(baked,names,durations);
    b->ground=baked.ground;
    b->centreX=(b->model->boundsMin.x+b->model->boundsMax.x)*.5f;
    b->centreZ=(b->model->boundsMin.z+b->model->boundsMax.z)*.5f;
    baked.glb.clear();
    b->baked=std::move(baked);
    render::uploadModel(dev,*b->model);
    return b;
}

// The plan's leaves are true to size (centimetres) and a few hundred per plant, so a 20 m tree reads as
// bare branches from a game camera. Until the SDK bakes leaf cards, a woody layer gets a leaf mass of its
// crown size and leaf colour; for photoreal forests map the plans to TerraWeave Arbor presets as
// examples/scene/Terra.h does.
render::Mesh foliage(gfx::Device& dev,const kit::Plant& p,const render::Model& m,float ground) {
    render::MeshBuilder b;
    if (p.layer!="canopy" && p.layer!="shrub") return {};
    const float top=m.boundsMax.y-ground, r=std::max(float(p.crownMm)*.0005f,.2f);
    const float y=std::max(top-r*.9f,r*.6f);
    b.color(rgb(p.leafColor,1.1f)).sphere({0,y,0},r*.75f,8,12);
    for (int k=0;k<5;++k) {
        const float a=float(k)*1.2566f, d=r*.55f;
        b.color(rgb(p.leafColor,.8f+.1f*float(k%3))).sphere({d*std::cos(a),y-r*.15f+r*.1f*float(k%2),d*std::sin(a)},r*.5f,6,10);
    }
    return b.upload(dev);
}

struct App {
    render::Renderer3D renderer;
    render::Prisma prisma;
    render::ImGuiLayer gui;
    bool prismaOk=false, guiOk=false;
    ei::InputFlow input;
    std::unique_ptr<platform::InputFlowAdapter> adapter;
    gfx::Device* dev=nullptr;
    render::Camera cam;
    render::Mesh ground, water, you;
    std::string request=kPlanets[0], status="asking GENESIS...", pending;
    int seed=7;
    bool waiting=false, autopilot=false, close=false;

    kit::Planet planet;
    std::vector<std::unique_ptr<Body>> animals, plants;   // animals[i] draws planet.animals[i]
    struct Placed { int layer; float x, z, yaw, scale; };
    std::vector<Placed> flora;
    std::optional<living::World> world;
    std::vector<living::Instance> seen;
    kit::Animator animator;
    living::Player player;
    double acc=0, clock=0;
    std::optional<float3> focus;   // autopilot: the animal it walks to, framed by the camera
    std::vector<mat4> nodes;

    void ask() {
        waiting=true;
        status="asking GENESIS...";
        plugins::call("genesis","world",withSeed(request,seed),[this](const plugins::Result& r) {
            waiting=false;
            if (r.ok) pending=r.data; else status=r.error;
        });
    }

    void clear() {
        for (auto* list:{&animals,&plants}) {
            for (auto& b:*list) if (b) {
                render::releaseModel(*dev,*b->model);
                if (b->crown.vb.valid()) { dev->destroyBuffer(b->crown.vb); dev->destroyBuffer(b->crown.ib); }
            }
            list->clear();
        }
        world.reset();
        flora.clear();
    }

    // The planet's reply -> bodies on the GPU, plants on the ground, a living world.
    void build(const std::string& reply) {
        clear();
        std::string why;
        if (!kit::read(reply,planet,&why)) { status=why; return; }
        for (const auto& a:planet.animals) {
            try { animals.push_back(upload(*dev,kit::bakeAnimal(a,planet,std::uint32_t(seed)),a.niche())); }
            catch (const std::exception& e) { std::fprintf(stderr,"%s: %s\n",a.niche(),e.what()); animals.push_back(nullptr); }
        }
        for (const auto& p:planet.plants) {
            try {
                plants.push_back(upload(*dev,kit::bakePlant(p,std::uint32_t(seed),false),p.layer));
                plants.back()->crown=foliage(*dev,p,*plants.back()->model,plants.back()->ground);
            }
            catch (const std::exception& e) { std::fprintf(stderr,"%s: %s\n",p.layer.c_str(),e.what()); plants.push_back(nullptr); }
        }
        scatter();
        terrain();
        living::Ground g;
        g.height=height;
        g.sea=kSea;
        living::Config c=kit::config(planet);
        c.worldM=kHalf;
        world.emplace(c,kit::species(planet),g,std::uint64_t(seed));
        player={};
        player.x=60; player.z=-20;   // on a hill above the lake player.y=height(player.x,player.z);
        status.clear();
        std::printf("planet_game: %s (%s), %zu animals, %zu plant layers\n",planet.name.c_str(),planet.status.c_str(),
                    planet.animals.size(),planet.plants.size());
        // A real planet's reply carries its atlas: these are the atlas tree's species (id, mesh form).
        if (planet.atlas)
            for (const auto& a:planet.animals) std::printf("  atlas %s: %s, mesh %s\n",a.id.c_str(),a.niche(),a.mesh.c_str());
        std::fflush(stdout);
    }

    // Plants by layer: trees and bushes by their cover, ground cover everywhere dry, aquatic in the lake.
    void scatter() {
        std::uint64_t h=std::uint64_t(seed)*0x9e3779b97f4a7c15ULL+1;
        auto rnd=[&] { h^=h<<13; h^=h>>7; h^=h<<17; return float(h>>40)/16777216.f; };
        for (std::size_t i=0;i<planet.plants.size();++i) {
            if (!plants[i]) continue;
            const auto& p=planet.plants[i];
            const bool aquatic=p.layer=="aquatic";
            const int want=p.layer=="canopy" ? 90 : p.layer=="shrub" ? 160 : p.layer=="ground" ? 900 : 120;
            const int n=int(float(want)*std::clamp(float(p.coverPermille)/1000.f,.15f,1.f));
            for (int k=0,tries=0;k<n && tries<n*20;++tries) {
                const float x=(rnd()*2-1)*kHalf, z=(rnd()*2-1)*kHalf, y=height(x,z);
                if (aquatic ? y>kSea-.4f : y<kSea+.3f) continue;
                flora.push_back({int(i),x,z,rnd()*6.28f,.75f+rnd()*.5f});
                ++k;
            }
        }
    }

    void terrain() {
        if (ground.vb.valid()) { dev->destroyBuffer(ground.vb); dev->destroyBuffer(ground.ib); }
        if (water.vb.valid()) { dev->destroyBuffer(water.vb); dev->destroyBuffer(water.ib); }
        // Soil from the ground layer's leaves where it grows, sand at the shore.
        std::array<float,3> soil{.36f,.29f,.21f}, cover=soil;
        float k=0;
        for (const auto& p:planet.plants) if (p.layer=="ground") { cover=p.leafColor; k=std::min(float(p.coverPermille)/1000.f,1.f); }
        render::MeshBuilder b;
        const int n=96;
        const float s=2*kHalf/float(n);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float x0=-kHalf+float(i)*s, z0=-kHalf+float(j)*s, x1=x0+s, z1=z0+s;
            const float y=height(x0+s*.5f,z0+s*.5f);
            const float shore=std::clamp((y-kSea)/1.2f,0.f,1.f);
            std::array<float,3> c;
            for (int q=0;q<3;++q) c[std::size_t(q)]=(.55f+.25f*(1-shore))*soil[std::size_t(q)]*(1-k*shore)+cover[std::size_t(q)]*k*shore*1.2f;
            b.color(rgb(c)).quad({x0,height(x0,z1),z1},{x1,height(x1,z1),z1},{x1,height(x1,z0),z0},{x0,height(x0,z0),z0});
        }
        ground=b.upload(*dev);
        render::MeshBuilder w;
        w.color(render::rgbaf({.2f,.36f,.45f,1})).quad({-kHalf,kSea,kHalf},{kHalf,kSea,kHalf},{kHalf,kSea,-kHalf},{-kHalf,kSea,-kHalf});
        water=w.upload(*dev);
    }

    void controls() {
        input.defineAction({"Move",ei::ValueType::Axis2D});
        ei::MappingContext c{"Safari"};
        using K=platform::Key;
        c.bind("Move",{ei::Device::Keyboard,int(K::D)});
        c.bind("Move",{ei::Device::Keyboard,int(K::A)},{ei::Modifier::negate()});
        c.bind("Move",{ei::Device::Keyboard,int(K::W)},{ei::Modifier::swapXY()});
        c.bind("Move",{ei::Device::Keyboard,int(K::S)},{ei::Modifier::swapXY(),ei::Modifier::negate()});
        auto press=[&](const std::string& name,K key) {
            input.defineAction({name,ei::ValueType::Boolean});
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        };
        const K digits[5]={K::Num1,K::Num2,K::Num3,K::Num4,K::Num5};
        for (int i=0;i<5;++i) press("Planet"+std::to_string(i),digits[i]);
        press("Seed",K::N); press("Camera",K::C);
        input.registerContext(std::move(c));
        input.activateContext("Safari",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void update(float dt) {
        for (const auto& e:input.update(dt)) {
            if (e.phase!=ei::Phase::Triggered || waiting) continue;
            for (int i=0;i<5;++i) if (e.action=="Planet"+std::to_string(i)) { request=kPlanets[i]; ask(); }
            if (e.action=="Seed") { ++seed; ask(); }
            if (e.action=="Camera") close=!close;
        }
        if (!world) return;
        float mx=0, mz=0;
        if (const auto* m=input.state("Move"); m && m->active) { mx=m->value.x; mz=-m->value.y; }
        if (autopilot && mx==0 && mz==0) {
            // Walk toward the nearest large animal and stop short of its flight distance, so the camera sees it.
            float best=1e9f, tx=0, tz=0;
            for (const auto& in:seen) {
                const float d=std::hypot(in.x-player.x,in.z-player.z);
                if (planet.animals[in.species].plan.lengthMm>=300 && d<best) { best=d; tx=in.x; tz=in.z; }
            }
            if (best<1e9f) focus={tx,height(tx,tz)+.5f,tz};
            if (best<1e9f && best>14) { mx=(tx-player.x)/best; mz=(tz-player.z)/best; }
            else if (best>=1e9f) { const float t=float(clock)*.05f; mx=std::cos(t); mz=std::sin(t); }
        }
        const float speed=1.6f/std::sqrt(std::max(planet.gravity(),.3f));   // heavier worlds, slower steps
        player.vx=mx*speed; player.vz=mz*speed;
        acc+=dt;
        for (int i=0;i<6 && acc>=living::World::kDt;++i) {
            player.x=std::clamp(player.x+player.vx*living::World::kDt,-kHalf+5,kHalf-5);
            player.z=std::clamp(player.z+player.vz*living::World::kDt,-kHalf+5,kHalf-5);
            player.y=std::max(height(player.x,player.z),kSea);
            world->setPlayer(player);
            world->step();
            acc-=living::World::kDt;
        }
        if (acc>living::World::kDt) acc=0;
    }

    void drawBody(const Body& b,const mat4& root,const animate::Sample* s) {
        const auto& m=*b.model;
        render::Pose pose;
        render::bindPose(m,pose);
        if (s) {
            if (s->clipB>=0 && s->mix<1) render::sampleClip(m.clips[std::size_t(s->clipB)],s->timeB,pose);
            if (s->clipA>=0) render::sampleClip(m.clips[std::size_t(s->clipA)],s->timeA,pose,s->clipB>=0 ? std::max(s->mix,0.f) : 1.f);
        }
        render::worldMatrices(m,pose,nodes);
        render::ModelDraw d;
        d.model=&m;
        d.nodeWorld=&nodes;
        // Bodies face +Z in their GLB; the living world's heading is +X: turn a quarter, stand on the feet.
        d.world=root*mat4::rotateY(1.5707963f)*mat4::translate({-b.centreX,-b.ground,-b.centreZ});
        renderer.drawModel(d);
    }

    void draw() {
        renderer.drawMesh(ground,{},{1,1,1,1},render::kDrawStatic);
        renderer.drawMesh(water,{},{1,1,1,.72f},render::kDrawTransparent|render::kDrawNoCastShadow);
        for (const auto& f:flora) {
            const auto& b=*plants[std::size_t(f.layer)];
            render::ModelDraw d;
            d.model=b.model.get();
            const mat4 at=mat4::translate({f.x,height(f.x,f.z),f.z})*mat4::rotateY(f.yaw)*mat4::scale({f.scale,f.scale,f.scale});
            d.world=at*mat4::translate({-b.centreX,-b.ground,-b.centreZ});
            renderer.drawModel(d);
            if (b.crown.vb.valid()) renderer.drawMesh(b.crown,at,{1,1,1,1});
        }
        living::View v;
        v.x=cam.target.x; v.y=cam.target.y; v.z=cam.target.z;
        v.heightPx=float(dev->framebufferHeight());
        v.maxDrawn=400;
        world->collect(v,seen);
        for (const auto& in:seen) {
            if (in.lod>2 || in.species>=animals.size() || !animals[in.species]) continue;
            const auto& a=planet.animals[in.species];
            const auto& b=*animals[in.species];
            const bool airborne=a.plan.niche==genesis::bodyplan::Niche::flyer && in.y>height(in.x,in.z)+.3f;
            const float cruise=float(a.behavior.cruiseMmS)*.001f;
            const auto s=animator.choose(b.lib,in.id,in.speed,in.yaw,in.y,kit::medium(a,airborne),
                                         animate::moodOf(int(in.act)),cruise);
            // Bodies are baked at the plan's size; tiny crawlers are drawn three times larger to be seen.
            const float k=in.scale*(a.plan.lengthMm<60 ? 3.f : 1.f);
            drawBody(b,mat4::translate({in.x,in.y,in.z})*mat4::rotateY(-in.yaw)*mat4::scale({k,k,k}),&s);
        }
        renderer.drawMesh(you,mat4::translate({player.x,player.y,player.z}),{1,1,1,1});
    }

    void hud() {
        ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
        ImGui::Begin("Planet",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
        if (!status.empty()) ImGui::TextUnformatted(status.c_str());
        if (world) {
            const auto& e=planet.env;
            ImGui::Text("%s  seed %d   %.2f g  %lld C  O2 %.0f%%  %s",planet.name.c_str(),seed,planet.gravity(),
                        (long long)e.temperature_C,float(e.oxygen_permille)*.1f,planet.status.c_str());
            for (std::size_t i=0;i<planet.animals.size();++i) {
                const auto& a=planet.animals[i];
                ImGui::Text("%-8s %6.2f m  %s",a.niche(),float(a.plan.lengthMm)*.001f,a.description.c_str());
            }
            for (const auto& p:planet.plants)
                ImGui::Text("%-8s %6.1f m  %s",p.layer.c_str(),float(p.heightMm)*.001f,p.description.c_str());
            const auto& st=world->stats();
            ImGui::Text("alive nearby %lld  drawn %zu  alarms %lld  hunts %lld",(long long)st.animals,seen.size(),
                        (long long)st.alarms,(long long)st.preyed);
        }
        ImGui::TextUnformatted("WASD walk  1-5 planet  N seed  C camera");
        ImGui::End();
    }

    void frame(gfx::Device& d,double dt) {
        plugins::pump();
        if (!pending.empty()) { build(pending); pending.clear(); }
        clock+=dt;
        update(float(dt));
        animator.tick(float(dt));
        float3 at{player.x,player.y+1,player.z};
        if (focus) { at=at*.35f+*focus*.65f; focus.reset(); }
        cam.target=cam.target+(at-cam.target)*(1-std::exp(-float(dt)*3));
        cam.distance=close ? 9 : 26;
        cam.yaw+=float(dt)*.04f;
        renderer.lighting=render::Lighting{};
        renderer.lighting.sunDir={.45f,.8f,.35f};
        const float red=float(planet.env.red_permille)*.001f;   // redder stars, redder light
        renderer.lighting.sunColor={1.f,1.25f-red*.5f,1.4f-red*.9f};
        renderer.lighting.fogDensity=.003f;
        renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
        if (world) draw();
        gfx::PassDesc pass;
        pass.clearColor[0]=.55f; pass.clearColor[1]=.68f; pass.clearColor[2]=.82f;
        if (prismaOk) { renderer.render(pass,&prisma); renderer.resolvePrisma(); } else renderer.render(pass);
        if (guiOk) { gui.newFrame(dt); hud(); gui.render(); }
    }

    void init(gfx::Device& d) {
        dev=&d;
        renderer.init(d);
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.1},{"type":"fxaa"}]})"),Json(),&issues);
            prismaOk=true;
        }
        guiOk=gui.init(d,"");
        cam.distance=26; cam.pitch=.42f; cam.yaw=2.2f; cam.minDistance=3; cam.maxDistance=120; cam.zFar=900;
        render::MeshBuilder b;
        b.color(render::rgbaf({.95f,.55f,.15f,1})).cylinder({0,0,0},.25f,1.3f,12,true);
        b.color(render::rgbaf({.98f,.85f,.65f,1})).sphere({0,1.55f,0},.22f,8,12);
        you=b.upload(d);
        if (const char* a=std::getenv("PLANET_GAME_AUTOPILOT")) autopilot=std::string(a)=="1";
        if (const char* a=std::getenv("PLANET_GAME_CLOSE")) close=std::string(a)=="1";
        controls();
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        ask();
    }

    void shutdown() {
        if (dev) clear();
        if (guiOk) gui.shutdown();
        if (prismaOk) prisma.shutdown();
        renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    static App app;
    if (argc>1) app.request=argv[1];
    if (argc>2) app.seed=std::atoi(argv[2]);
    platform::AppConfig config;
    config.title="Planet Safari (GENESIS template)";
    config.width=1280; config.height=720;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) { app.init(d); };
    cb.frame=[](gfx::Device& d,double dt) { app.frame(d,dt); };
    cb.event=[](const platform::Event& e) { if (app.guiOk && app.gui.handleEvent(e)) return; if (app.adapter) app.adapter->onEvent(e); };
    cb.shutdown=[] { app.shutdown(); };
    return platform::run(config,cb);
}
