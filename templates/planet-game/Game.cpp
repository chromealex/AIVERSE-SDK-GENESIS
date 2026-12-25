// Planet Safari: the GENESIS game template. Ask for a planet, get its plants and animals as skinned,
// animated bodies, let them live (herds, flocks, hunters, reactions to you) and walk among them.
//
//   planet_game                              Earth, seed 7
//   planet_game '{"planet":"kepler-452b"}'   any `world` request: a catalogue planet, a preset, your own keys
//
// Keys: WASD walk, Shift run, X crouch, arrows turn the camera, 1..6 planets (Earth, Kepler-452b, your heavy hot
// world, Kepler-442b at 9 Gyr, red star, a light world whose grazers carry you), N new seed, C camera close / far, H windows; feed, ride, hunt, burn,
// plant, gift, journal: Systems.h. F5 saves, F9 loads. Env: PLANET_GAME_AUTOPILOT=1 walks by itself (captures),
// PLANET_GAME_CLOSE=1 near camera, PLANET_GAME_DISTANCE=metres far camera distance (default 20), PLANET_GAME_HUD=0 no window,
// PLANET_GAME_BENCH=seconds measures frame times on the living planet, prints them and quits (run.sh --bench),
// AIVERSE_SCREENSHOT / AIVERSE_EXIT_AFTER_FRAMES as for any AIVERSE app.
//
// Everything GENESIS-specific is in src/Kit.h: kit::read (reply -> plans), kit::populate (the generated animals of the
// planet instead of one a niche; PLANET_GAME_PLANS=1 keeps the five plans), kit::bakeAnimal / bakePlant /
// bakePlayer (plan -> GLB with clips, on worker threads here), kit::species + kit::config (living::World), kit::Animator (behaviour -> clip).
// Systems.h has the game on top: weather, fire, villages, quests and riding (src/KitGame.h).
// Assumptions: rolling ground with a lake from a sine field (replace with your terrain: the living world
// only needs a height function and a sea level); plants are static, trees and bushes scattered by layer cover, ground
// plants in a ring around the player. The sky and light are the planet's own air (examples/scene/Atmosphere.h).
#include "Kit.h"
#include "Atmosphere.h"
#include "Systems.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/platform/Plugins.h"
#include "engine/render/Animation.h"
#include "engine/render/ImGuiLayer.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include "imgui.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <map>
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

// The planets keys 1..6 switch to. Any `world` request works; "schema" pins the layout kit::read reads.
const char* const kPlanets[]={
    R"({"preset":"earth"})",
    R"({"planet":"kepler-452b"})",
    R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250,"oceanPermille":500})",
    R"({"planet":"kepler-442b","atAgeGyr":9})",
    R"({"preset":"redStar"})",
    R"({"preset":"earth","gravityMilliG":400})"};

std::string withSeed(std::string request,int seed) {
    request.pop_back();   // drop the closing brace
    return request+",\"seed\":"+std::to_string(seed)+",\"schema\":"+std::to_string(kit::kSchema)+"}";
}

// Seed 7, the first one, is the planet as its numbers have it; every other seed has other animals.
std::uint64_t wildSeed(const kit::Planet& p,std::uint64_t seed) {
    return seed==7 ? 0 : genesis::wildlife::seedOf(p.env)^(seed*0x9e3779b97f4a7c15ull);
}

// Ground: gentle hills around a lake at the origin. The living world reads the same function.
float height(float x,float z) {
    const float r=std::sqrt(x*x+z*z);
    const float far=std::clamp((r-190.f)/500.f,0.f,1.f);   // hills around the playable land close the horizon
    return 2.2f*std::sin(x*.031f)*std::cos(z*.027f)+1.4f*std::sin((x+z)*.053f)-4.5f*std::exp(-r*r/(55.f*55.f))+1.2f+
           far*(38.f+16.f*std::sin(x*.0071f+1)*std::cos(z*.0083f)+7.f*std::sin((x-z)*.019f));
}
constexpr float kSea=0, kHalf=170, kLand=1100;   // playable half size, drawn half size
float3 normal(float x,float z) {
    return render::normalize(float3{height(x-.5f,z)-height(x+.5f,z),1,height(x,z-.5f)-height(x,z+.5f)});
}
// Smooth random patches 0..1 (value noise), for uneven ground.
float patches(float x,float z) {
    const auto at=[](int i,int j) {
        std::uint32_t h=std::uint32_t(i)*374761393u+std::uint32_t(j)*668265263u;
        h=(h^(h>>13))*1274126177u;
        return float((h^(h>>16))&0xffffu)/65535.f;
    };
    const float fx=std::floor(x), fz=std::floor(z), u=x-fx, v=z-fz, a=u*u*(3-2*u), b=v*v*(3-2*v);
    const int i=int(fx), j=int(fz);
    return (at(i,j)*(1-a)+at(i+1,j)*a)*(1-b)+(at(i,j+1)*(1-a)+at(i+1,j+1)*a)*b;
}

uint32_t rgb(std::array<float,3> c,float k=1) {
    auto e=[&](float v) { return std::pow(std::clamp(v*k,0.f,1.f),1/2.2f); };
    return render::rgbaf({e(c[0]),e(c[1]),e(c[2]),1});
}

struct Body {            // one baked species or plant layer on the GPU
    std::unique_ptr<render::Model> model;
    animate::Library lib;
    kit::Body baked;
    float ground=0, centreX=0, centreZ=0;
};

// A planet's bodies, baked on worker threads while the window keeps drawing.
struct Baking {
    kit::Planet planet;
    std::future<kit::Planet> living;      // the planet with its generated animals; the bodies start when it is here
    bool ready() const { return !living.valid() || living.wait_for(std::chrono::seconds(0))==std::future_status::ready; }
    std::vector<std::future<kit::Body>> animals, plants;
    std::future<kit::Body> player;
    std::size_t total() const { return animals.size()+plants.size()+1; }
    std::size_t done() const {
        if (!player.valid()) return 0;
        const auto ready=[](const std::future<kit::Body>& f) { return f.wait_for(std::chrono::seconds(0))==std::future_status::ready; };
        std::size_t n=ready(player);
        for (const auto* list:{&animals,&plants}) for (const auto& f:*list) n+=ready(f);
        return n;
    }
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

// Frame times of PLANET_GAME_BENCH: wall time between frames, this file's CPU time, the GPU's time.
struct Bench {
    using Clock=std::chrono::steady_clock;
    double seconds=0;                 // 0: off
    Clock::time_point start{}, last{};
    bool on=false;
    std::vector<double> wall, cpu, gpu;
    std::map<std::string,double> sections;
    static double ms(Clock::time_point a,Clock::time_point b) { return std::chrono::duration<double,std::milli>(b-a).count(); }
    static double at(std::vector<double>& v,double q) {
        if (v.empty()) return 0;
        std::sort(v.begin(),v.end());
        return v[std::size_t(q*double(v.size()-1))];
    }
    // `begin`: when this frame's work started. True when the time is up.
    bool frame(Clock::time_point begin,gfx::Device& d,const render::Renderer3D& r) {
        constexpr double warm=5;      // seconds for shaders, grass and herds to settle
        const auto now=Clock::now();
        if (!on) { on=true; start=now; }
        const double t=ms(start,now)*.001;
        if (t>warm) {
            if (last!=Clock::time_point{}) wall.push_back(ms(last,begin));
            cpu.push_back(ms(begin,now));
            if (d.gpuFrameMs()>0) gpu.push_back(d.gpuFrameMs());
            for (const auto& s:r.renderSections()) sections[s.name]+=s.ms;
        }
        last=begin;
        return t>warm+seconds;
    }
    void print(const std::string& planet,gfx::Device& d,const render::Renderer3D& r) {
        const std::size_t n=std::max<std::size_t>(cpu.size(),1);
        std::printf("bench %s: %dx%d, %zu frames, %u draw calls\n",planet.c_str(),d.framebufferWidth(),d.framebufferHeight(),cpu.size(),r.drawCalls());
        for (auto* v:{&wall,&cpu,&gpu}) std::printf("  %-5s median %.2f  95%% %.2f  99%% %.2f  worst %.2f ms\n",
            v==&wall ? "frame" : v==&cpu ? "cpu" : "gpu",at(*v,.5),at(*v,.95),at(*v,.99),at(*v,1));
        for (const auto& [name,sum]:sections) if (sum/double(n)>.05) std::printf("  cpu %-24s %.2f ms\n",name.c_str(),sum/double(n));
        std::fflush(stdout);
    }
};

struct App {
    Bench bench;
    render::Renderer3D renderer;
    render::Prisma prisma;
    render::ImGuiLayer gui;
    bool prismaOk=false, guiOk=false;
    ei::InputFlow input;
    std::unique_ptr<platform::InputFlowAdapter> adapter;
    gfx::Device* dev=nullptr;
    render::Camera cam;
    render::Mesh ground, water;
    std::string request=kPlanets[0], status="asking GENESIS...", pending, reply;   // reply: this planet as GENESIS answered, for saves
    std::optional<genesis::save::File> loading;           // a saved game whose bodies are baking
    int seed=7;
    bool waiting=false, autopilot=false, close=false, window=true, framed=false;
    float distance=20;

    kit::Planet planet;
    std::vector<std::unique_ptr<Body>> animals, plants;   // animals[i] draws planet.animals[i]
    std::unique_ptr<Body> figure;                         // the player
    std::optional<Baking> baking;
    int frames=0;
    int covered=0, settled=0;     // frames behind the loading screen while a new planet's shaders compile; settled ones in a row
    std::chrono::steady_clock::time_point coverStart{};
    genesis::sky::Air air;
    float facing=0;
    std::map<std::pair<int,int>,render::Mesh> grass;      // blade patches near the camera
    struct Placed { int layer; float x, z, yaw, scale; };
    std::vector<Placed> flora;
    safari::Systems systems;                              // weather, fire, villages, quests, riding
    bool wild=false;                                      // the planet on its way has generated animals
    living::World* world=nullptr;                         // the animals: systems.game's world
    int cleared=0;
    std::vector<living::Instance> seen;
    kit::Animator animator;
    living::Player player;
    double acc=0, clock=0;
    float frameDt=0;
    std::optional<float3> focus;   // autopilot: the animal it walks to, framed by the camera
    std::vector<mat4> nodes;

    // The game in a file that also later builds of the SDK read (docs/saves.md).
    static std::string slot() { const char* p=std::getenv("PLANET_GAME_SAVE"); return p ? p : "planet-game.gsave"; }
    void save() {
        if (!world || waiting) return;
        genesis::save::Info info;
        info.numeric=AIVERSE_NUMERIC_FLOAT;
        info.world=request; info.reply=reply; info.seed=std::uint64_t(seed);
        info.game["animals"]=wild ? "generated" : "plans";
        genesis::save::Writer w(info);
        systems.save(w);
        std::string why;
        systems.say(genesis::save::store(slot(),w.finish(),&why) ? "Saved" : "Not saved: "+why);
    }
    void load() {
        if (waiting) return;
        std::string why="no saved game";
        const auto bytes=genesis::save::fetch(slot());
        auto file=bytes ? genesis::save::File::read(*bytes,&why) : std::nullopt;
        if (!file) { if (world) systems.say("Not loaded: "+why); return; }
        request=file->info().world; seed=int(file->info().seed);
        pending=file->info().reply;   // the animals as they were: a newer SDK may answer with others
        loading=std::move(file);
        waiting=true;
        status="loading...";
    }

    void ask() {
        loading.reset();
        waiting=true;
        status="asking GENESIS...";
        plugins::call("genesis","world",withSeed(request,seed),[this](const plugins::Result& r) {
            if (r.ok) pending=r.data; else { status=r.error; waiting=false; }
        });
    }

    void clear() {
        for (auto* list:{&animals,&plants}) {
            for (auto& b:*list) if (b) {
                render::releaseModel(*dev,*b->model);
            }
            list->clear();
        }
        if (figure) render::releaseModel(*dev,*figure->model);
        figure.reset();
        world=nullptr;
        systems.clear(*dev);
        flora.clear();
        for (auto& [at,m]:grass) freeMesh(m);
        grass.clear();
    }

    // The planet's reply -> plans, and a worker thread per body. The old planet stays on screen meanwhile.
    void bake(const std::string& reply) {
        std::string why;
        Baking b;
        if (!kit::read(reply,b.planet,&why)) { status=why; waiting=false; return; }
        // The Earth keeps the animals of its plans, and a saved game the ones it was saved with. The lake is some
        // three metres deep.
        const char* plans=std::getenv("PLANET_GAME_PLANS");
        wild=!b.planet.animals.empty() && !kit::isEarth(b.planet.env) && !(plans && std::string(plans)=="1");
        if (loading) {
            const auto& notes=loading->info().game;
            const auto it=notes.find("animals");
            wild=it!=notes.end() && it->second=="generated";   // saves without the note are older than the generator here
        }
        if (wild)
            b.living=std::async(std::launch::async,[p=b.planet,seed=std::uint64_t(seed)] {
                kit::Planet out=p;
                kit::Population some;
                some.seed=wildSeed(p,seed);
                some.waterM=3;
                kit::populate(out,some);
                kit::flourish(out,{.seed=some.seed});
                return out;
            });
        baking=std::move(b);
    }
    void bakeBodies() {
        auto& b=*baking;
        if (b.living.valid()) b.planet=b.living.get();
        const auto seed32=std::uint32_t(seed);
        for (const auto& a:b.planet.animals)
            b.animals.push_back(std::async(std::launch::async,[a,p=b.planet,seed32] { return kit::bakeAnimal(a,p,seed32); }));
        for (const auto& pl:b.planet.plants)
            b.plants.push_back(std::async(std::launch::async,[pl,seed32] { return kit::bakePlant(pl,seed32,false); }));
        b.player=std::async(std::launch::async,[p=b.planet] { return kit::bakePlayer(p); });
    }

    // Baked bodies -> the GPU, plants on the ground, a living world.
    void build() {
        clear();
        planet=std::move(baking->planet);
        const auto take=[&](std::future<kit::Body>& f,const std::string& name)->std::unique_ptr<Body> {
            try { return upload(*dev,f.get(),name); }
            catch (const std::exception& e) { std::fprintf(stderr,"%s: %s\n",name.c_str(),e.what()); return nullptr; }
        };
        for (std::size_t i=0;i<planet.animals.size();++i) animals.push_back(take(baking->animals[i],planet.animals[i].niche()));
        for (std::size_t i=0;i<planet.plants.size();++i) {
            plants.push_back(take(baking->plants[i],planet.plants[i].layer));
            if (planet.plants[i].made && plants.back()) plants.back()->centreX=plants.back()->centreZ=0;   // stands on its foot, wherever its boughs reach
        }
        figure=take(baking->player,"player");
        if (guiOk && renderer.asyncPipelineCompiles()) { covered=1; settled=0; coverStart=std::chrono::steady_clock::now(); }
        baking.reset();
        waiting=false;
        framed=false;
        air=genesis::sky::air(planet.env);
        if (prismaOk) prisma.setPhysicalSky(genesis::scene::atmosphere::settings(air,planet.env));
        scatter();
        terrain();
        living::Ground g;
        g.height=height;
        g.sea=kSea;
        std::string failed;
        try { world=systems.build(*dev,planet,g,seed,kHalf,loading ? &*loading : nullptr); }
        catch (const std::exception& e) { failed=e.what(); world=systems.build(*dev,planet,g,seed,kHalf); }
        player={};
        player.massKg=60;            // you: what an animal has to carry
        player.x=60; player.z=-20;   // on a hill above the lake
        player.y=height(player.x,player.z);
        systems.home={player.x,player.y,player.z};
        if (loading && failed.empty()) player=systems.game->player();
        if (loading) systems.say(failed.empty() ? "Loaded" : "Not loaded: "+failed);
        loading.reset();
        cam.target={player.x,player.y+1,player.z};
        status.clear();
        std::printf("planet_game: %s (%s), %zu animals, %zu plant layers\n",planet.name.c_str(),planet.status.c_str(),
                    planet.animals.size(),planet.plants.size());
        // A real planet's reply carries its atlas: these are the atlas tree's species (id, mesh form).
        for (const auto& a:planet.animals) if (a.made) std::printf("  %s: %s\n",a.niche(),a.description.c_str());
        for (const auto& x:planet.plants) if (x.made) std::printf("  %s: %s\n",x.layer.c_str(),x.description.c_str());
        if (planet.atlas)
            for (const auto& a:planet.animals) if (!a.made) std::printf("  atlas %s: %s, mesh %s\n",a.id.c_str(),a.niche(),a.mesh.c_str());
        std::fflush(stdout);
    }

    // Trees and bushes by their cover, aquatic plants in the lake; ground plants: meadow().
    void scatter() {
        std::uint64_t h=std::uint64_t(seed)*0x9e3779b97f4a7c15ULL+1;
        auto rnd=[&] { h^=h<<13; h^=h>>7; h^=h<<17; return float(h>>40)/16777216.f; };
        for (std::size_t i=0;i<planet.plants.size();++i) {
            if (!plants[i]) continue;
            const auto& p=planet.plants[i];
            if (p.layer=="ground") continue;
            const bool aquatic=p.layer=="aquatic";
            const bool shore=p.layer=="shore";
            const int want=p.layer=="canopy" ? 260 : p.layer=="shrub" ? 320 : 120;
            const int n=int(float(want)*std::clamp(float(p.coverPermille)/1000.f,p.made ? .02f : .15f,1.f));   // generated kinds share a layer
            for (int k=0,tries=0;k<n && tries<n*20;++tries) {
                const float x=(rnd()*2-1)*kHalf, z=(rnd()*2-1)*kHalf, y=height(x,z);
                if (aquatic ? y>kSea-.4f : shore ? y<kSea+.05f || y>kSea+.9f : y<kSea+.3f) continue;
                float scale=.75f+rnd()*.5f;
                if (aquatic) scale=std::min(scale,(kSea-y)*.95f/std::max(float(p.heightMm)*.001f,.01f));   // stays under water
                flora.push_back({int(i),x,z,rnd()*6.28f,scale});
                ++k;
            }
            // A thin forest on the hills around, for the eye only.
            if (p.layer=="canopy") for (int k=0;k<n/2;++k) {
                const float turn=rnd()*6.28f, away=kHalf*(1.1f+1.6f*rnd()), x=std::cos(turn)*away, z=std::sin(turn)*away;
                if (height(x,z)>kSea+.3f) flora.push_back({int(i),x,z,rnd()*6.28f,.75f+rnd()*.5f});
            }
        }
    }

    void terrain() {
        freeMesh(ground);
        freeMesh(water);
        // Soil from the ground layer's leaves where it grows, sand at the shore.
        std::array<float,3> soil{.36f,.29f,.21f}, cover=soil;
        float k=0;
        {
            float all=0;
            std::array<float,3> sum{};
            for (const auto& p:planet.plants) if (p.layer=="ground") {
                const float part=float(std::max<genesis::bodyplan::I>(p.coverPermille,1));
                all+=part;
                for (std::size_t q=0;q<3;++q) sum[q]+=p.leafColor[q]*part;
            }
            if (all>0) { for (std::size_t q=0;q<3;++q) cover[q]=sum[q]/all; k=std::min(all/1000.f,1.f); }
        }
        render::MeshBuilder b;
        // One grid, 1.5 m cells where you walk, growing toward the horizon.
        std::vector<float> line;
        for (float x=0,step=1.5f;x<kLand;x+=step) { line.push_back(x); if (x>kHalf) step*=1.12f; }
        line.push_back(kLand);
        const int half=int(line.size())-1, n=half*2;
        const auto at=[&](int i) { return i<half ? -line[std::size_t(half-i)] : line[std::size_t(i-half)]; };
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            const float x=at(i), z=at(j), y=height(x,z);
            const float uneven=.6f*patches(x*.09f,z*.09f)+.4f*patches(x*.45f+31,z*.45f);
            const float grown=k*std::clamp((y-kSea-.25f)/.9f+uneven-.5f,0.f,1.f)*(.55f+.45f*uneven);
            std::array<float,3> c;
            for (std::size_t q=0;q<3;++q)
                c[q]=(soil[q]*(1-.55f*grown)*(1-.5f*grown)+cover[q]*.45f*grown)*(.7f+.45f*uneven)*(y<kSea+.1f ? .7f : 1.f);   // shaded under plants, wet at the water
            b.addVertex({x,y,z},normal(x,z),rgb(c));
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const std::uint32_t v=std::uint32_t(j*(n+1)+i), w=v+std::uint32_t(n)+1;
            b.addTriangle(v,w,v+1);
            b.addTriangle(v+1,w,w+1);
        }
        ground=b.upload(*dev);
        render::MeshBuilder w;
        w.color(render::rgbaf({.2f,.36f,.45f,1})).quad({-kLand,kSea,kLand},{kLand,kSea,kLand},{kLand,kSea,-kLand},{-kLand,kSea,-kLand});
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
        const K digits[6]={K::Num1,K::Num2,K::Num3,K::Num4,K::Num5,K::Num6};
        for (int i=0;i<6;++i) press("Planet"+std::to_string(i),digits[i]);
        input.defineAction({"Turn",ei::ValueType::Axis2D});
        c.bind("Turn",{ei::Device::Keyboard,int(K::Right)});
        c.bind("Turn",{ei::Device::Keyboard,int(K::Left)},{ei::Modifier::negate()});
        safari::Systems::bind(input,c);
        press("Save",K::F5);
        press("Load",K::F9);
        press("Seed",K::N); press("Camera",K::C); press("Window",K::H);
        input.registerContext(std::move(c));
        input.activateContext("Safari",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void update(float dt) {
        for (const auto& e:input.update(dt)) {
            if (e.phase!=ei::Phase::Triggered) continue;
            if (e.action=="Window") window=!window;
            systems.pressed(e.action);
            if (e.action=="Save") save();
            if (e.action=="Load") load();
            if (waiting) continue;
            for (int i=0;i<6;++i) if (e.action=="Planet"+std::to_string(i)) { request=kPlanets[i]; ask(); }
            if (e.action=="Seed") { ++seed; ask(); }
            if (e.action=="Camera") close=!close;
        }
        if (!world) return;
        float mx=0, mz=0;
        const auto held=[&](const char* name) { const auto* a=input.state(name); return a && a->active; };
        if (const auto* m=input.state("Move"); m && m->active) {   // forward is away from the camera
            const float c=std::cos(cam.yaw), s=std::sin(cam.yaw), f=m->value.y, side=m->value.x, l=std::max(std::hypot(f,side),1.f);
            mx=(-s*f+c*side)/l; mz=(-c*f-s*side)/l;
        }
        if (const auto* t=input.state("Turn"); t && t->active) cam.yaw-=t->value.x*1.4f*dt;
        if (covered) mx=mz=0;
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
        const bool riding=systems.game->riding()!=0;
        if (autopilot && systems.show=="village") if (const auto* v=systems.game->village(player.x,player.z)) {   // stand and look at it
            mx=mz=0;
            focus={float(v->xMm)*.001f,height(float(v->xMm)*.001f,float(v->zMm)*.001f)+1.5f,float(v->zMm)*.001f};
        }
        if (autopilot && (systems.show=="ride" || systems.show=="fire")) { const float t=float(clock)*.05f; focus.reset(); mx=systems.show=="ride" ? std::cos(t) : 0; mz=systems.show=="ride" ? std::sin(t) : 0; }
        player.crouch=held("Crouch") && !riding;
        const float speed=systems.speed(held("Run") || (autopilot && riding),player.crouch,planet.gravity());
        player.vx=mx*speed; player.vz=mz*speed;
        if (mx!=0 || mz!=0) facing=std::atan2(mz,mx);
        acc+=dt;
        for (int i=0;i<6 && acc>=living::World::kDt;++i) {
            const float x=player.x, z=player.z;
            player.x=std::clamp(player.x+player.vx*living::World::kDt,-kHalf+5,kHalf-5);
            player.z=std::clamp(player.z+player.vz*living::World::kDt,-kHalf+5,kHalf-5);
            if (height(player.x,player.z)<world->water()-.6f && height(player.x,player.z)<height(x,z)) { player.x=x; player.z=z; }   // no deeper than the hips
            player.y=height(player.x,player.z);
            systems.step(player);
            acc-=living::World::kDt;
        }
        if (acc>living::World::kDt) acc=0;
        if (cleared!=systems.changed) {   // the villages built: no trees or grass inside
            cleared=systems.changed;
            std::erase_if(flora,[&](const Placed& f) { return systems.built(f.x,f.z); });
            for (auto& [at,m]:grass) freeMesh(m);
            grass.clear();
        }
    }

    void drawBody(const Body& b,const mat4& root,const animate::Sample* s,render::float4 tint={1,1,1,1},bool grimace=false,bool astride=false) {
        const auto& m=*b.model;
        render::Pose pose;
        render::bindPose(m,pose);
        if (s) {
            if (s->clipB>=0 && s->mix<1) render::sampleClip(m.clips[std::size_t(s->clipB)],s->timeB,pose);
            if (s->clipA>=0) render::sampleClip(m.clips[std::size_t(s->clipA)],s->timeA,pose,s->clipB>=0 ? std::max(s->mix,0.f) : 1.f);
        }
        if (astride) safari::Systems::astride(m,pose);
        if (grimace) for (auto& n:pose) n.w[0]=1;
        render::worldMatrices(m,pose,nodes);
        render::ModelDraw d;
        d.model=&m;
        d.nodeWorld=&nodes;
        d.pose=&pose;   // the face's blendshapes
        d.tint=tint;
        // Bodies face +Z in their GLB; the living world's heading is +X: turn a quarter, stand on the feet.
        d.world=root*mat4::rotateY(1.5707963f)*mat4::translate({-b.centreX,-b.ground,-b.centreZ});
        renderer.drawModel(d);
    }

    // Grass: 4 m patches of blades in the plan's height and leaf colour, built as you walk.
    render::Mesh grassPatch(int pi,int pj,const kit::Plant& p) {
        constexpr float size=4;
        render::MeshBuilder b;
        std::uint32_t h=(std::uint32_t(pi)*73856093u^std::uint32_t(pj)*19349663u)|1u;
        const auto rnd=[&] { h^=h<<13; h^=h>>17; h^=h<<5; return float(h>>8)/16777216.f; };
        const float tall=std::clamp(float(p.heightMm)*.001f,.08f,1.2f);
        const int blades=int(2200*std::clamp(float(p.coverPermille)*.001f,.05f,1.f));
        for (int k=0;k<blades;++k) {
            const float x=(float(pi)+rnd())*size, z=(float(pj)+rnd())*size, y=height(x,z), grow=patches(x*.3f+7,z*.3f);
            const float high=tall*(.35f+.75f*rnd())*(.45f+.75f*grow), turn=rnd()*6.28f, lean=high*(.2f+.5f*rnd()), wide=.008f+.022f*tall;
            const float shade=.75f+.5f*rnd();
            if (y<kSea+.35f || rnd()>.35f+grow || systems.built(x,z)) continue;
            const float3 up=normal(x,z), side{std::cos(turn)*wide,0,std::sin(turn)*wide}, over{-std::sin(turn)*lean,0,std::cos(turn)*lean};
            const float3 root{x,y-.02f,z}, mid=root+float3{0,high*.6f,0}+over*.35f, tip=root+float3{0,high,0}+over;
            const auto low=rgb(p.leafColor,.5f*shade), top=rgb(p.leafColor,.95f*shade);
            // Both windings with the ground's normal: a blade is lit like the meadow it stands in.
            const std::uint32_t v=b.addVertex(root-side,up,low);
            b.addVertex(root+side,up,low); b.addVertex(mid-side*.8f,up,top); b.addVertex(mid+side*.8f,up,top); b.addVertex(tip,up,top);
            for (const auto& t:{std::array<std::uint32_t,3>{0,1,2},{1,3,2},{2,3,4}}) {
                b.addTriangle(v+t[0],v+t[1],v+t[2]);
                b.addTriangle(v+t[2],v+t[1],v+t[0]);
            }
        }
        return b.empty() ? render::Mesh{} : b.upload(*dev);
    }
    void freeMesh(render::Mesh& m) {
        if (m.vb.valid()) { dev->destroyBuffer(m.vb); dev->destroyBuffer(m.ib); }
        m={};
    }

    // The ground layer around the camera's target: grass as blades, any other form (cushions, rosettes)
    // as its baked plants on a jittered grid.
    void meadow() {
        constexpr float reach=26, size=4;
        for (std::size_t l=0;l<planet.plants.size();++l) {
            const auto& p=planet.plants[l];
            if (p.layer!="ground" || !plants[l]) continue;
            if (p.description.find("blades")!=std::string::npos) {
                const float px=cam.target.x/size-.5f, pz=cam.target.z/size-.5f, ring=36/size;
                for (auto it=grass.begin();it!=grass.end();)
                    if (std::hypot(float(it->first.first)-px,float(it->first.second)-pz)>ring+2) { freeMesh(it->second); it=grass.erase(it); } else ++it;
                for (int j=int(std::floor(pz-ring));j<=int(pz+ring)+1;++j) for (int i=int(std::floor(px-ring));i<=int(px+ring)+1;++i) {
                    if (std::hypot(float(i)-px,float(j)-pz)>ring) continue;
                    const auto [it,fresh]=grass.try_emplace({i,j});
                    if (fresh) it->second=grassPatch(i,j,p);
                    const float soot=systems.soot((float(i)+.5f)*size,(float(j)+.5f)*size);   // burnt grass is black
                    if (it->second.vb.valid()) renderer.drawMesh(it->second,{},{soot,soot,soot,1},render::kDrawNoCastShadow);
                }
                continue;
            }
            const auto& b=*plants[l];
            const float cell=p.made ? std::clamp(float(p.crownMm)*.0016f,.9f,2.5f) : .9f;   // a generated herb is as wide as it is
            const float cover=std::clamp(float(p.coverPermille)*.001f,0.f,1.f);
            const int ci=int(std::floor(cam.target.x/cell)), cj=int(std::floor(cam.target.z/cell)), n=int(reach/cell);
            for (int j=cj-n;j<=cj+n;++j) for (int i=ci-n;i<=ci+n;++i) {
                std::uint32_t h=std::uint32_t(i)*73856093u^std::uint32_t(j)*19349663u^(p.made ? std::uint32_t(l)*83492791u : 0u);
                h=(h^(h>>13))*1274126177u; h^=h>>16;
                const float a=float(h&255u)/255.f, c=float(h>>8&255u)/255.f, e=float(h>>16&255u)/255.f;
                const float x=(float(i)+a)*cell, z=(float(j)+c)*cell, away=std::hypot(x-cam.target.x,z-cam.target.z);
                const float y=height(x,z);
                if (e>cover || away>reach || y<kSea+.35f || std::abs(x)>kHalf || std::abs(z)>kHalf) continue;
                const float k=(.8f+.7f*a)*std::min((reach-away)*.25f,1.f);   // shrink into the ground at the edge
                render::ModelDraw d;
                d.model=b.model.get();
                d.world=mat4::translate({x,y,z})*mat4::rotateY(e*40)*mat4::scale({k,k,k})*mat4::translate({-b.centreX,-b.ground,-b.centreZ});
                d.flags=render::kDrawNoCastShadow;
                const float v=.8f+.4f*c;
                d.tint={v,v,v*.9f,1};
                renderer.drawModel(d);
            }
        }
    }

    void draw() {
        renderer.drawMesh(ground,{},{1,1,1,1},render::kDrawStatic);
        renderer.drawMesh(water,mat4::translate({0,systems.flood(),0}),{1,1,1,.72f},render::kDrawTransparent|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow);
        for (const auto& f:flora) {
            const auto& b=*plants[std::size_t(f.layer)];
            render::ModelDraw d;
            d.model=b.model.get();
            const mat4 at=mat4::translate({f.x,height(f.x,f.z),f.z})*mat4::rotateY(f.yaw)*mat4::scale({f.scale,f.scale,f.scale});
            d.world=at*mat4::translate({-b.centreX,-b.ground,-b.centreZ});
            const float soot=systems.soot(f.x,f.z);
            d.tint={soot,soot,soot,1};
            renderer.drawModel(d);
        }
        meadow();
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
                                         animate::moodOf(int(in.act)),cruise,
                                         animate::Action(in.motion),in.motionT);
            // Bodies are baked at the plan's size; tiny crawlers are drawn three times larger to be seen.
            const float k=in.scale*(a.plan.lengthMm<60 ? 3.f : 1.f);
            const float shade=.82f+.36f*float((in.id*0x9e3779b97f4a7c15ULL)>>56)/255.f;   // no two alike in a herd
            const float hop=s.clipA>=0 && s.clipA==b.lib.jump ? 0.f : in.hop;   // the Jump clip has the arc in it
            drawBody(b,mat4::translate({in.x,in.y+hop,in.z})*mat4::rotateY(-in.yaw)*mat4::rotateZ(std::atan(in.grade))*
                     mat4::scale({k,k,k}),&s,{shade,shade,shade,1});
        }
        if (figure) {
            const float speed=std::hypot(player.vx,player.vz), saddle=systems.game->saddle();
            const auto s=animator.choose(figure->lib,~0ull,saddle>0 ? 0 : speed,facing,player.y,animate::Medium::ground,animate::Mood::calm,speed);
            const float up=saddle>0 ? saddle-safari::Systems::kSeat : 0.f;
            drawBody(*figure,mat4::translate({player.x,player.y+up,player.z})*mat4::rotateY(-facing),&s,{1,1,1,1},false,saddle>0);
        }
        // Villages, fire, rain; the people near the camera wear the player's figure.
        systems.draw(renderer,cam.eye(),frameDt,[&](const genesis::scene::RealmView::Person& p,float yaw,float speed) {
            if (!figure) return;
            const auto s=animator.choose(figure->lib,p.id*2+1,speed,yaw,p.y,animate::Medium::ground,animate::Mood::calm,1.4f);
            drawBody(*figure,mat4::translate({p.x,p.y,p.z})*mat4::rotateY(-yaw)*mat4::scale({p.scale,p.scale,p.scale}),&s,p.tint);
        });
    }

    void hud() {
        ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(.55f);
        ImGui::Begin("Planet",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar);
        if (baking) ImGui::Text("growing %s: %zu of %zu bodies",baking->planet.name.c_str(),baking->done(),baking->total());
        else if (!status.empty()) ImGui::TextUnformatted(status.c_str());
        if (world) {
            const auto& e=planet.env;
            ImGui::Text("%s  seed %d  %s",planet.name.c_str(),seed,planet.status.c_str());
            ImGui::Text("%.2f g  %lld C  O2 %.0f%%",planet.gravity(),(long long)e.temperature_C,float(e.oxygen_permille)*.1f);
            for (const auto& a:planet.animals) row(a.niche(),float(a.plan.lengthMm)*.001f,a.description);
            for (const auto& p:planet.plants) row(p.layer.c_str(),float(p.heightMm)*.001f,p.description);
            const auto& st=world->stats();
            ImGui::Text("alive %lld  hunts %lld",(long long)st.animals,(long long)st.preyed);
        }
        ImGui::TextUnformatted("WASD walk  arrows turn\n1-6 planet  N seed\nC camera  H hide");
        ImGui::End();
    }
    // Shaders of a new planet compile in the background, and what waits for one is not drawn: on the very first
    // launch that is seconds of shadows without animals. So the world stays behind a loading screen until all are in.
    void warm() {
        bool busy=renderer.pollPendingModelPipelineJobs();
        // Only the forms this game draws: animals one by one, plants in instanced groups too. The rest
        // (fades between levels of detail) starts with the frames drawn behind the screen.
        const auto start=[&](const std::unique_ptr<Body>& b,bool instanced) {
            render::Renderer3D::PipelineWarmForms forms;
            forms.fades=forms.outline=forms.receiverPasses=false;
            forms.instanced=instanced;
            if (b) busy|=renderer.warmModelPipelinesChecked(*b->model,nullptr,forms)==render::Renderer3D::PipelineWarmStatus::Pending;
        };
        for (const auto& b:animals) start(b,false);
        for (const auto& b:plants) start(b,true);
        start(figure,false);
        settled=busy || covered<12 ? 0 : settled+1;   // the herds need a few steps to walk in
        // The last frame behind the screen compiles in place what is not a model: ground, water, grass.
        dev->setAsyncPipelineVariants(settled<3);
    }
    // Every animal before the camera, with a still and a moving face: blendshapes are a shader of their own,
    // and it compiles only when such a body is drawn.
    void parade() {
        for (const auto& b:animals) if (b) for (const bool grimace:{false,true})
            drawBody(*b,mat4::translate(cam.target),nullptr,{1,1,1,1},grimace);
    }
    // After the frame: is the world complete?
    void uncover() {
        const bool late=std::chrono::steady_clock::now()-coverStart>std::chrono::seconds(60);   // never lock the player out
        if (settled>=3 || late) {
            std::printf("planet_game: shaders ready in %.1f s%s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-coverStart).count(),
                        late ? " (some still compile)" : "");
            std::fflush(stdout);
            covered=0;
            dev->setAsyncPipelineVariants(true);
        }
        else ++covered;
    }
    void cover() {
        const auto size=ImGui::GetIO().DisplaySize;
        auto* list=ImGui::GetForegroundDrawList();
        list->AddRectFilled({0,0},size,IM_COL32(18,24,28,255));
        std::string text=status;
        if (baking) text="growing "+baking->planet.name+": "+std::to_string(baking->done())+" of "+std::to_string(baking->total())+" bodies";
        else if (world) text="preparing "+planet.name+std::string(std::size_t(covered/20%4),'.');
        const auto half=ImGui::CalcTextSize(text.c_str());
        list->AddText({(size.x-half.x)*.5f,(size.y-half.y)*.5f},IM_COL32(230,235,230,255),text.c_str());
    }

    // One line per species; its description on hover.
    static void row(const char* name,float metres,const std::string& about) {
        ImGui::Text("%-8s %6.2f m",name,metres);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",about.c_str());
    }

    void frame(gfx::Device& d,double dt) {
        const auto begin=Bench::Clock::now();
        plugins::pump();
        if (!pending.empty()) { reply=std::move(pending); pending.clear(); bake(reply); }
        ++frames;
        const bool capture=!renderer.asyncPipelineCompiles();
        if (baking && !baking->player.valid() && (capture || baking->ready())) bakeBodies();
        if (baking && baking->player.valid() && (capture || baking->done()==baking->total())) build();   // a capture waits: frame N is the same everywhere
        if (covered) { warm(); dt=std::min(dt,1./30); }   // the world lives behind the loading screen: herds walk in
        clock+=dt;
        frameDt=float(dt);
        update(frameDt);
        animator.tick(float(dt));
        float3 at{player.x,player.y+1,player.z};
        const bool focused=focus.has_value();
        if (focus) { at=close ? *focus : at*.35f+*focus*.65f; focus.reset(); }
        const bool first=autopilot && focused && !framed;   // a capture starts on the herd
        framed|=first;
        cam.target=first ? at : cam.target+(at-cam.target)*(1-std::exp(-float(dt)*3));
        cam.distance=close ? 7 : distance;
        if (autopilot) cam.yaw+=float(dt)*.04f;
        cam.pitch=.24f;   // look a little down, higher where a hill would hide the view
        for (;cam.pitch<1.2f;cam.pitch+=.05f) { const auto e=cam.eye(); if (e.y>std::max(height(e.x,e.z),kSea)+1) break; }
        renderer.lighting=render::Lighting{};
        renderer.lighting.sunDir={.45f,.8f,.35f};
        genesis::scene::atmosphere::light(renderer.lighting,air,renderer.lighting.sunDir,prismaOk);   // this star through this air
        systems.light(renderer.lighting);   // ... and this weather
        if (render::PhysicalSkySettings s;prismaOk && systems.sky(s,genesis::scene::atmosphere::settings(air,planet.env))) prisma.setPhysicalSky(s);
        renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
        if (world) draw();
        if (covered) parade();
        gfx::PassDesc pass;
        const auto& fog=renderer.lighting.fogColor;   // behind the far land where the sky pass is off
        pass.clearColor[0]=fog.x; pass.clearColor[1]=fog.y; pass.clearColor[2]=fog.z;
        // The first frames go without the sky pass, whose shader takes seconds: the loading screen is up before it.
        if (prismaOk && (capture || frames>3)) { renderer.render(pass,&prisma); renderer.resolvePrisma(); } else renderer.render(pass);
        const bool screen=!capture && (covered || !world);
        if (guiOk && (window || screen)) { gui.newFrame(dt); if (window) { hud(); systems.hud(cam,player,frameDt); } if (screen) cover(); gui.render(); }
        if (covered) uncover();
        else if (bench.seconds>0 && world && bench.frame(begin,d,renderer)) { bench.print(planet.name,d,renderer); bench.seconds=0; platform::requestQuit(); }
    }

    void init(gfx::Device& d) {
        dev=&d;
        renderer.init(d);
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        // Shaders compile in the background instead of stopping the game for seconds (warm() waits for a new
        // planet's behind a loading screen). A captured frame waits for everything.
        const bool background=std::getenv("AIVERSE_SCREENSHOT")==nullptr;
        renderer.setAsyncPipelineCompiles(background);
        d.setAsyncPipelineVariants(background); // the HDR twin of every shader, a separate switch on Metal
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.1},{"type":"fxaa"}]})"),Json(),&issues);
            prismaOk=true;
        }
        guiOk=gui.init(d,"");
        cam.distance=20; cam.pitch=.24f; cam.yaw=2.2f; cam.minDistance=3; cam.maxDistance=120; cam.zFar=1600;
        if (const char* a=std::getenv("PLANET_GAME_AUTOPILOT")) autopilot=std::string(a)=="1";
        if (const char* a=std::getenv("PLANET_GAME_BENCH")) bench.seconds=std::atof(a);
        if (const char* a=std::getenv("PLANET_GAME_CLOSE")) close=std::string(a)=="1";
        if (const char* a=std::getenv("PLANET_GAME_DISTANCE")) distance=std::clamp(float(std::atof(a)),5.f,120.f);
        if (const char* a=std::getenv("PLANET_GAME_HUD")) window=std::string(a)!="0";
        controls();
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        ask();
    }

    void shutdown() {
        baking.reset();   // waits for the workers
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
