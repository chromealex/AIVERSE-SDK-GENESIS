// "Terraformer" window: tune the planet with sliders, press Evolve, see the five animals GENESIS
// derives for it, and meet the level's goals in as few presses as possible.
//
//   genesis_terraformer [level]          default: 1
//
// Controls: sliders and buttons in the panel; E evolve, N next level, B previous level, R restart
// level (InputFlow). Env: GENESIS_TERRAFORMER_SOLVE="key=value,..." sets sliders and evolves once at
// start (captures), AIVERSE_SCREENSHOT / AIVERSE_EXIT_AFTER_FRAMES as for any AIVERSE app.
//
// Limitations: bodies are primitives sized and coloured from each plan (lengthMm, legPairs, color),
// crawlers are drawn at least 25 cm long; the HUD uses ImGui's built-in Latin font.
#include "Terraformer.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/render/ImGuiLayer.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include "imgui.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace aiverse;
namespace ei=aiverse::lib::gameplay::inputflow;
namespace tf=aiverse::genesis::terraformer;
using render::float3;
using render::mat4;

namespace {
float display(float c) { return std::pow(std::clamp(c,0.f,1.f),1/2.2f); }
uint32_t rgb(const std::array<float,3>& c,float k=1) { return render::rgbaf({display(c[0]*k),display(c[1]*k),display(c[2]*k),1}); }

void release(gfx::Device& dev,render::Mesh& m) {
    if (m.vb.valid()) dev.destroyBuffer(m.vb);
    if (m.ib.valid()) dev.destroyBuffer(m.ib);
    m={};
}

// A primitive body for one plan, standing on y=0, facing +X, about lengthMm long.
render::Mesh planMesh(gfx::Device& dev,const tf::Plan& p) {
    render::MeshBuilder b;
    const float L=std::max(float(p.lengthMm)/1000.f,.25f), W=L*.32f;
    const bool swims=p.niche=="swimmer", limbless=p.description.find("limbless")!=std::string::npos;
    const bool winged=p.description.find("wings")!=std::string::npos, glides=p.description.find("gliding")!=std::string::npos;
    const int pairs=limbless || swims ? 0 : std::max(p.legPairs,1);
    const float leg=pairs ? L*.45f : 0, H=limbless ? L*.12f : L*.3f, y=swims ? L*.4f : leg+H*.5f;
    b.color(rgb(p.color));
    b.transform(mat4::translate({0,y,0})*mat4::scale({L*.5f,H*.5f,W*.5f})).sphere({0,0,0},1,8,14);
    b.transform({});
    b.color(rgb(p.color,.8f)).sphere({L*.5f,y+H*.3f,0},std::max(W,H)*.35f,6,10);
    if (p.cover=="plates" || p.cover=="shell")
        for (int i=0;i<5;++i) b.color(rgb(p.color,.6f)).box({(float(i)-2)*L*.17f,y+H*.42f,0},{L*.06f,H*.18f,W*.9f});
    if (winged) b.color(rgb(p.color,1.2f)).box({0,y,0},{L*.4f,L*.03f,L*2.4f});
    if (glides) b.color(rgb(p.color,1.2f)).box({0,y-H*.2f,0},{L*.7f,L*.02f,L*1.4f});
    if (swims) {
        b.color(rgb(p.color,.7f)).box({-L*.55f,y,0},{L*.08f,H*.9f,W*.15f});
        if (p.description.find("arms")!=std::string::npos)
            for (int i=0;i<8;++i) {                     // arms hang below the body
                const float a=float(i)*.785f;
                b.color(rgb(p.color,.6f)).cylinder({L*.3f+std::cos(a)*W*.3f,y-H*.3f-L*.4f,std::sin(a)*W*.3f},L*.03f,L*.4f,5,false);
            }
    }
    for (int i=0;i<pairs;++i) for (int side : {-1,1}) {
        const float x=pairs==1 ? 0 : (float(i)/float(pairs-1)-.5f)*L*.65f;
        b.color(rgb(p.color,.6f)).cylinder({x,0,float(side)*W*.4f},L*.035f,leg+H*.2f,6,false);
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
    render::Mesh ground;
    std::vector<render::Mesh> bodies;
    std::unique_ptr<tf::Game> game;
    int startLevel=0;
    std::string status;
    float spin=0;

    void rebuild() {
        for (auto& m : bodies) release(*dev,m);
        bodies.clear();
        for (const auto& p : game->plans()) bodies.push_back(planMesh(*dev,p));
    }

    void evolve() { if (game->evolve()) rebuild(); }
    void go(int level) { game->start(level); rebuild(); }

    void controls() {
        ei::MappingContext c{"Terraformer"};
        using K=platform::Key;
        auto press=[&](const char* name,K key) {
            input.defineAction({name,ei::ValueType::Boolean});
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        };
        press("Evolve",K::E); press("Next",K::N); press("Back",K::B); press("Restart",K::R);
        input.registerContext(std::move(c));
        input.activateContext("Terraformer",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void event(const platform::Event& e) {
        if (guiOk && gui.handleEvent(e)) return;
        adapter->onEvent(e);
    }

    void frame(gfx::Device& d,double dt) {
        for (const auto& e : input.update(float(dt))) {
            if (e.phase!=ei::Phase::Triggered || !game) continue;
            if (e.action=="Evolve") evolve();
            if (e.action=="Next") go(game->levelIndex()+1);
            if (e.action=="Back") go(game->levelIndex()-1);
            if (e.action=="Restart") go(game->levelIndex());
        }
        spin+=float(dt)*.25f;
        renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
        renderer.drawMesh(ground,{},{1,1,1,1},render::kDrawStatic);
        if (game) {
            // Five plans on a line, left to right in reply order; extinct niches are not drawn.
            const auto& plans=game->plans();
            for (std::size_t i=0;i<plans.size() && i<bodies.size();++i) {
                if (!plans[i].viable) continue;
                const float x=(float(i)-2)*1.f+.7f;   // the camera looks left of the row, so it shows right of the panel
                renderer.drawMesh(bodies[i],mat4::translate({x,0,0})*mat4::rotateY(spin+float(i)),{1,1,1,1});
            }
        }
        gfx::PassDesc pass;
        const auto& f=renderer.lighting.fogColor;
        pass.clearColor[0]=f.x; pass.clearColor[1]=f.y; pass.clearColor[2]=f.z;
        if (prismaOk) { renderer.render(pass,&prisma); renderer.resolvePrisma(); }
        else renderer.render(pass);
        if (guiOk) { gui.newFrame(dt); hud(); gui.render(); }
    }

    void hud() {
        ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
        ImGui::Begin("Terraformer",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
        if (!game) { ImGui::TextUnformatted(status.c_str()); ImGui::End(); return; }
        const auto& lv=game->level();
        ImGui::Text("Level %d/%d: %s",game->levelIndex()+1,game->levelCount(),lv.name.c_str());
        ImGui::TextWrapped("%s",lv.brief.c_str());
        for (const auto& g : lv.goals) ImGui::Text("[%s] %s",tf::met(g,game->plans()) ? "x" : " ",g.label.c_str());
        ImGui::Separator();
        auto& planet=game->planet();
        for (std::size_t i=0;i<tf::kParams.size();++i) {
            int v=planet.value[i];
            if (ImGui::SliderInt(tf::kParams[i].label,&v,tf::kParams[i].min,tf::kParams[i].max)) planet.set(i,v);
        }
        if (ImGui::Button("Evolve (E)")) evolve();
        ImGui::SameLine(); ImGui::Text("presses %d, par %d",game->presses(),lv.par);
        if (!game->error().empty()) ImGui::TextUnformatted(game->error().c_str());
        ImGui::Separator();
        for (const auto& p : game->plans())
            ImGui::Text("%-8s %s%s (%d mm)",p.niche.c_str(),p.viable ? "" : "extinct: ",p.description.c_str(),p.lengthMm);
        if (game->solved()) {
            ImGui::Separator();
            ImGui::Text("Solved! %s  N: next level",game->stars()==3 ? "***" : game->stars()==2 ? "**" : "*");
        }
        ImGui::End();
    }

    void init(gfx::Device& d) {
        dev=&d;
        renderer.init(d);
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        auto& l=renderer.lighting;
        l=render::Lighting{};
        l.sunDir={.4f,.9f,.5f};
        l.fogDensity=.004f;
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.1},{"type":"fxaa"}]})"),Json(),&issues);
            prismaOk=true;
        }
        guiOk=gui.init(d,"");
        cam.target={-2.1f,.3f,0}; cam.distance=6; cam.minDistance=2; cam.pitch=.22f; cam.yaw=0; cam.zFar=300;
        render::MeshBuilder g;
        g.color(render::rgbaf({.55f,.6f,.5f,1})).disc({0,0,0},40,48);
        ground=g.upload(d);
        controls();
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const auto api=tf::call("api","{}");
        if (!api.ok || !tf::compatible(api.data,&status)) { if (!api.ok) status=api.error; return; }
        game=std::make_unique<tf::Game>(startLevel);
        if (const char* solve=std::getenv("GENESIS_TERRAFORMER_SOLVE"); solve && *solve) {
            std::stringstream in(solve);
            std::string item;
            while (std::getline(in,item,',')) {
                const auto eq=item.find('=');
                if (eq==std::string::npos) continue;
                for (std::size_t i=0;i<tf::kParams.size();++i)
                    if (item.substr(0,eq)==tf::kParams[i].key) game->planet().set(i,std::atoi(item.c_str()+eq+1));
            }
            game->evolve();
        }
        rebuild();
    }

    void shutdown() {
        if (dev) { for (auto& m : bodies) release(*dev,m); release(*dev,ground); }
        if (guiOk) gui.shutdown();
        if (prismaOk) prisma.shutdown();
        renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    static App app;
    if (argc>1) app.startLevel=std::max(std::atoi(argv[1])-1,0);
    platform::AppConfig config;
    config.title="GENESIS Terraformer";
    config.width=1280; config.height=720;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) { app.init(d); };
    cb.frame=[](gfx::Device& d,double dt) { app.frame(d,dt); };
    cb.event=[](const platform::Event& e) { if (app.adapter) app.event(e); };
    cb.shutdown=[] { app.shutdown(); };
    return platform::run(config,cb);
}
