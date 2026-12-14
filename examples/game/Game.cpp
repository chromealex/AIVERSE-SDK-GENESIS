// "Field Guide" window: the game model of Expedition.h drawn with Renderer3D + PRISMA, played with InputFlow.
//
//   genesis_game [preset] [seed]        default: earth 7
//
// Controls: WASD / arrows walk, 1..6 planet (earth, superEarth, ocean, redStar, locked, alteredAir),
// N new seed, R restart, P autopilot on/off. Stand near an animal (outside its flight distance)
// until its bar fills to add it to the guide. Predators chase you; four catches end the expedition.
// Env: GENESIS_GAME_AUTOPILOT=1 starts with the autopilot (captures), AIVERSE_SCREENSHOT / AIVERSE_EXIT_AFTER_FRAMES
// as for any AIVERSE app.
//
// Limitations: bodies are primitives sized and coloured from the planet's body plans (the C++ mesher
// in src/Morph*.h is not used here, see docs/morph-runtime.md); crawlers are drawn at least 25 cm long
// so they can be seen; the HUD uses ImGui's built-in font (Latin only).
#include "Expedition.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/platform/Plugins.h"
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
namespace fg=aiverse::genesis::game;
using render::float3;
using render::float4;
using render::mat4;

namespace {
uint32_t rgb(float r,float g,float b) { return render::rgbaf({r,g,b,1}); }
float display(float c) { return std::pow(std::clamp(c,0.f,1.f),1/2.2f); }
uint32_t rgb(const std::array<float,3>& c,float k=1) { return rgb(display(c[0]*k),display(c[1]*k),display(c[2]*k)); }

void release(gfx::Device& dev,render::Mesh& m) {
    if (m.vb.valid()) dev.destroyBuffer(m.vb);
    if (m.ib.valid()) dev.destroyBuffer(m.ib);
    m={};
}

// One primitive body per species, built along +X at the plan's size.
render::Mesh speciesMesh(gfx::Device& dev,const fg::Species& s) {
    render::MeshBuilder b;
    const float k=std::max(1.f,.25f/s.lengthM);               // small animals magnified to 25 cm
    const float L=s.lengthM*k, W=std::max(s.widthM*k,L*.15f), leg=s.legM*k;
    const float bodyH=std::max(s.heightM*k-leg,L*.2f);
    const float y=s.flying || s.aquatic ? 0 : leg+bodyH*.5f;
    b.color(rgb(s.color));
    b.transform(mat4::translate({0,y,0})*mat4::scale({L*.5f,bodyH*.5f,W*.5f})).sphere({0,0,0},1,8,14);
    b.transform({});
    b.color(rgb(s.color,.8f)).sphere({L*.5f,y+bodyH*.25f,0},std::max(W,bodyH)*.32f,6,10);   // head
    if (s.flying) {
        b.color(rgb(s.color,1.2f)).box({0,0,0},{L*.45f,L*.03f,L*2.2f});
    } else if (s.aquatic) {
        b.color(rgb(s.color,.7f)).box({-L*.55f,0,0},{L*.08f,bodyH*.9f,W*.15f});           // tail fin
    } else if (leg>0) {
        const int pairs=s.niche=="crawler" ? 3 : 2;
        for (int i=0;i<pairs;++i) for (int side : {-1,1}) {
            const float x=pairs==3 ? (float(i)-1)*L*.3f : (i ? -L*.32f : L*.32f);
            b.color(rgb(s.color,.6f)).cylinder({x,0,float(side)*W*.35f},std::max(L*.04f,.008f),leg+bodyH*.2f,6,false);
        }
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
    render::Mesh ground, lake, player, ring, plant;
    std::vector<render::Mesh> bodies;
    std::vector<std::array<float,4>> decor;   // plant x, z, scale, layer
    std::optional<fg::Expedition> expedition;
    std::optional<std::string> pending;
    std::string preset="earth", status="asking the plugin...";
    int seed=7;
    bool autopilot=false, waiting=false;
    double acc=0;

    void ask() {
        // Compatibility first: a newer SDK that changed `world` incompatibly is reported, not misread.
        const auto api=fg::call("api","{}");
        std::string why;
        if (!api.ok || !fg::Expedition::compatible(api.data,&why)) { status=api.ok ? why : api.error; return; }
        waiting=true;
        plugins::call("genesis","world",fg::Expedition::request(preset,seed),[this](const plugins::Result& r) {
            waiting=false;
            if (r.ok) pending=r.data; else status=r.error;
        });
        plugins::pump();
    }

    void build(const std::string& reply) {
        fg::Expedition e;
        std::string why;
        if (!e.load(reply,seed,&why)) { status=why; expedition.reset(); return; }
        for (auto& m : bodies) release(*dev,m);
        bodies.clear();
        for (const auto& s : e.species()) bodies.push_back(speciesMesh(*dev,s));
        release(*dev,ground); release(*dev,lake); release(*dev,plant);
        // Ground in the colour of the planet's ground layer, bare soil where nothing grows.
        std::array<float,3> soil{.42f,.34f,.25f}, grass=soil;
        float cover=0;
        for (const auto& p : e.plants()) if (p.layer=="ground") { grass=p.leaf; cover=p.cover; }
        std::array<float,3> c;
        for (int i=0;i<3;++i) c[std::size_t(i)]=soil[std::size_t(i)]+(grass[std::size_t(i)]*1.4f-soil[std::size_t(i)])*cover;
        const float ext=fg::Expedition::kArena+30;
        render::MeshBuilder g;
        g.color(rgb(c)).quad({-ext,0,ext},{ext,0,ext},{ext,0,-ext},{-ext,0,-ext});
        ground=g.upload(*dev);
        render::MeshBuilder l;
        l.color(rgb(1,1,1)).disc({0,.03f,0},1,48);
        lake=l.upload(*dev);
        // Decoration: the tallest viable land layer, scattered by seed, never in the lake.
        render::MeshBuilder pb;
        const fg::Expedition::Plant* tall=nullptr;
        for (const auto& p : e.plants()) if (p.layer!="aquatic" && p.layer!="ground" && (!tall || p.heightM>tall->heightM)) tall=&p;
        decor.clear();
        if (tall) {
            const float h=std::clamp(tall->heightM,.5f,7.f), r=std::clamp(tall->crownM*.3f,.3f,2.5f);
            pb.color(rgb(.33f,.25f,.18f)).cylinder({0,0,0},std::max(h*.03f,.04f),h*.7f,8,true);
            pb.color(rgb(tall->leaf,1.3f)).sphere({0,h*.72f,0},r,7,12);
            fg::Rng rng(std::uint64_t(seed)*31+7);
            const int n=int(10+40*tall->cover);
            for (int i=0;i<n;++i) {
                const float x=rng.range(-fg::Expedition::kArena,fg::Expedition::kArena), z=rng.range(-fg::Expedition::kArena,fg::Expedition::kArena);
                if (!e.inLake(x,z) && std::hypot(x,z)>6) decor.push_back({x,z,rng.range(.7f,1.2f),0});
            }
        }
        plant=pb.upload(*dev);
        expedition=std::move(e);
        status.clear();
        std::printf("genesis_game: %s seed %d, %zu species\n",preset.c_str(),seed,expedition->species().size());
        std::fflush(stdout);
    }

    void controls() {
        input.defineAction({"Move",ei::ValueType::Axis2D});
        ei::MappingContext c{"Game"};
        using K=platform::Key;
        for (auto [right,left,up,down] : {std::array<K,4>{K::D,K::A,K::W,K::S},std::array<K,4>{K::Right,K::Left,K::Up,K::Down}}) {
            c.bind("Move",{ei::Device::Keyboard,int(right)});
            c.bind("Move",{ei::Device::Keyboard,int(left)},{ei::Modifier::negate()});
            c.bind("Move",{ei::Device::Keyboard,int(up)},{ei::Modifier::swapXY()});
            c.bind("Move",{ei::Device::Keyboard,int(down)},{ei::Modifier::swapXY(),ei::Modifier::negate()});
        }
        const K digits[6]={K::Num1,K::Num2,K::Num3,K::Num4,K::Num5,K::Num6};
        auto press=[&](const std::string& name,K key) {
            input.defineAction({name,ei::ValueType::Boolean});
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        };
        for (int i=0;i<6;++i) press(fg::Expedition::kPresets[std::size_t(i)],digits[i]);
        press("Seed",K::N); press("Restart",K::R); press("Autopilot",K::P);
        input.registerContext(std::move(c));
        input.activateContext("Game",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void event(const platform::Event& e) {
        if (guiOk && gui.handleEvent(e)) return;
        adapter->onEvent(e);
    }

    std::array<float,2> update(float dt) {
        for (const auto& e : input.update(dt)) {
            if (e.phase!=ei::Phase::Triggered || waiting) continue;
            for (const char* p : fg::Expedition::kPresets) if (e.action==p) { preset=p; ask(); }
            if (e.action=="Seed") { ++seed; ask(); }
            if (e.action=="Restart") ask();
            if (e.action=="Autopilot") autopilot=!autopilot;
        }
        std::array<float,2> move{0,0};
        if (const auto* m=input.state("Move"); m && m->active) move={m->value.x,-m->value.y};
        if (autopilot && expedition && move[0]==0 && move[1]==0) move=fg::autopilot(*expedition);
        return move;
    }

    void light() {
        auto& l=renderer.lighting;
        l=render::Lighting{};
        l.sunDir={.5f,.9f,.3f};
        if (preset=="redStar") { l.sunColor={1.f,.62f,.45f}; l.skyColor={.42f,.3f,.3f}; l.fogColor={.55f,.38f,.33f}; }
        l.fogDensity=.004f;
    }

    void frame(gfx::Device& d,double dt) {
        if (pending) { build(*pending); pending.reset(); light(); }
        const auto move=update(float(dt));
        if (expedition) {
            acc+=dt;
            for (int i=0;i<8 && acc>=fg::Expedition::kDt;++i) { expedition->tick(move[0],move[1]); acc-=fg::Expedition::kDt; }
            if (acc>fg::Expedition::kDt) acc=0;
            const auto& p=expedition->player();
            const float k=1.f-std::exp(-float(dt)*3);
            cam.target=cam.target+(float3{p.x,0,p.z}-cam.target)*k;
        }
        renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
        if (expedition) draw();
        gfx::PassDesc pass;
        const auto& f=renderer.lighting.fogColor;
        pass.clearColor[0]=f.x; pass.clearColor[1]=f.y; pass.clearColor[2]=f.z;
        if (prismaOk) { renderer.render(pass,&prisma); renderer.resolvePrisma(); }
        else renderer.render(pass);
        if (guiOk) { gui.newFrame(dt); hud(); gui.render(); }
    }

    void draw() {
        auto& e=*expedition;
        renderer.drawMesh(ground,{},{1,1,1,1},render::kDrawStatic);
        for (const auto& t : decor)
            renderer.drawMesh(plant,mat4::translate({t[0],0,t[1]})*mat4::scale({t[2],t[2],t[2]}),{1,1,1,1},render::kDrawStatic);
        const auto& lk=e.lake();
        if (lk.radius>0)
            renderer.drawMesh(lake,mat4::translate({lk.x,0,lk.z})*mat4::scale({lk.radius,1,lk.radius}),{.16f,.34f,.5f,.8f},
                              render::kDrawTransparent|render::kDrawNoCastShadow);
        // The nearest individual still missing from the guide gets a ring at its observation radius.
        const auto& p=e.player();
        float best=1e9f; float3 at{}; float radius=0;
        e.world().each<fg::Animal,fg::Motion>([&](Entity,fg::Animal& a,fg::Motion& m) {
            const auto& s=e.species()[std::size_t(a.species)];
            const float y=s.aquatic ? .05f : m.y;
            renderer.drawMesh(bodies[std::size_t(a.species)],mat4::translate({m.x,y,m.z})*mat4::rotateY(-m.heading),{1,1,1,1});
            const float d=std::hypot(m.x-p.x,m.z-p.z);
            if (!s.catalogued && d<best) { best=d; at={m.x,.04f,m.z}; radius=s.observeRadius; }
        });
        if (radius>0) renderer.drawMesh(lake,mat4::translate(at)*mat4::scale({radius,1,radius}),{1,.95f,.5f,.25f},
                                        render::kDrawTransparent|render::kDrawNoCastShadow);
        renderer.drawMesh(player,mat4::translate({p.x,0,p.z})*mat4::rotateY(-p.heading),{1,1,1,1});
    }

    void hud() {
        ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
        ImGui::Begin("Field Guide",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
        if (!expedition) { ImGui::TextUnformatted(status.c_str()); ImGui::End(); return; }
        const auto& e=*expedition;
        ImGui::Text("%s  seed %d  gravity %.2f g  %d C",e.preset().c_str(),seed,e.gravity(),e.temperatureC());
        ImGui::Text("Daylight %3.0f s   Stamina %3.0f   Score %d",std::max(e.dayLength()-e.time(),0.f),e.stamina(),e.score());
        ImGui::Separator();
        for (const auto& s : e.species()) {
            ImGui::ProgressBar(s.catalogued ? 1.f : s.progress/fg::Expedition::kObserveSeconds,{120,0},s.catalogued ? "logged" : "");
            ImGui::SameLine();
            ImGui::Text("%-8s %s (%.2f m)",s.niche.c_str(),s.catalogued ? s.description.c_str() : "?",s.lengthM);
        }
        ImGui::Separator();
        const char* end=e.outcome()==fg::Outcome::Complete ? "Field guide complete! R: again, N: new seed, 1-6: another planet" :
                        e.outcome()==fg::Outcome::Caught ? "Caught by predators. R to retry" :
                        e.outcome()==fg::Outcome::Nightfall ? "Night fell. R to retry" :
                        autopilot ? "Autopilot (P)" : "WASD walk, P autopilot, 1-6 planet";
        ImGui::TextUnformatted(end);
        ImGui::End();
    }

    void init(gfx::Device& d) {
        dev=&d;
        renderer.init(d);
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.12},{"type":"fxaa"}]})"),Json(),&issues);
            prismaOk=true;
        }
        guiOk=gui.init(d,"");
        cam.distance=20; cam.pitch=.72f; cam.yaw=0; cam.minDistance=8; cam.maxDistance=60; cam.zFar=600;
        render::MeshBuilder b;
        b.color(rgb(.95f,.55f,.15f)).cylinder({0,0,0},.25f,1.3f,12,true);
        b.color(rgb(.98f,.85f,.65f)).sphere({0,1.55f,0},.22f,8,12);
        b.color(rgb(.2f,.2f,.22f)).box({.25f,1.0f,0},{.2f,.3f,.35f});   // backpack faces the heading's back
        player=b.upload(d);
        if (const char* a=std::getenv("GENESIS_GAME_AUTOPILOT")) autopilot=std::string(a)=="1";
        controls();
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        ask();
    }

    void shutdown() {
        if (dev) {
            for (auto& m : bodies) release(*dev,m);
            release(*dev,ground); release(*dev,lake); release(*dev,player); release(*dev,ring); release(*dev,plant);
        }
        if (guiOk) gui.shutdown();
        if (prismaOk) prisma.shutdown();
        renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    static App app;
    if (argc>1) app.preset=argv[1];
    if (argc>2) app.seed=std::atoi(argv[2]);
    platform::AppConfig config;
    config.title="GENESIS Field Guide";
    config.width=1280; config.height=720;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) { app.init(d); };
    cb.frame=[](gfx::Device& d,double dt) { app.frame(d,dt); };
    cb.event=[](const platform::Event& e) { if (app.adapter) app.event(e); };
    cb.shutdown=[] { app.shutdown(); };
    return platform::run(config,cb);
}
