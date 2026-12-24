// Planet Safari, the living world as a game: weather, wildfire, villages, quests, taming and riding.
//
// The rules are all in src/KitGame.h (kit::Game); this file is their picture and their keys:
//   view        examples/scene/RealmDraw.h draws rain, snow, lightning, flames, floods and villages, and
//               bends the light and the sky to the weather
//   deeds       kDeeds: one line per key, the deed it does and its help text; add yours here
//   HUD         health and weather, open tasks with the way there, notices; Y opens the field journal
//   demos       PLANET_GAME_SHOW=village|fire|storm|ride puts the player before one of them (run.sh --show)
// Game.cpp calls it in a few places only (search for `systems`). A game without some of it: switch it off
// in options().
#pragma once
#include "KitGame.h"
#include "RealmDraw.h"
#include "Save.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/render/Animation.h"
#include "imgui.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace safari {
namespace genesis=aiverse::genesis;
namespace gfx=aiverse::gfx;
namespace render=aiverse::render;
namespace platform=aiverse::platform;
namespace ei=aiverse::lib::gameplay::inputflow;
namespace kit=aiverse::genesis::kit;
namespace living=aiverse::genesis::living;
namespace quest=aiverse::genesis::quest;
namespace settlement=aiverse::genesis::settlement;
namespace weather=aiverse::genesis::weather;

struct DeedKey { platform::Key key; const char* label; kit::Deed deed; const char* help; };
inline constexpr DeedKey kDeeds[]={
    {platform::Key::E,"E",kit::Deed::feed,"feed (tames)"},
    {platform::Key::F,"F",kit::Deed::ride,"ride / get off"},
    {platform::Key::Q,"Q",kit::Deed::strike,"hunt"},
    {platform::Key::R,"R",kit::Deed::scare,"scare off"},
    {platform::Key::T,"T",kit::Deed::stay,"companions stay / follow"},
    {platform::Key::B,"B",kit::Deed::breed,"breed two companions"},
    {platform::Key::G,"G",kit::Deed::burn,"set fire"},
    {platform::Key::P,"P",kit::Deed::plant,"plant"},
    {platform::Key::J,"J",kit::Deed::gift,"gift to a village"},
};

class Systems {
public:
    using float3=render::float3;
    using mat4=render::mat4;
    std::unique_ptr<kit::Game> game;
    float stride=0;                 // the player's speed this frame, m/s
    float3 home{};                  // where you wake up when your health runs out
    std::string show;               // PLANET_GAME_SHOW

    // What this game switches on. half: half the side of the playable land, metres.
    static kit::GameOptions options(int seed,float half) {
        kit::GameOptions o;
        o.seed=std::uint64_t(seed);
        o.world.worldM=half;
        return o;
    }

    // The game on a new planet; `saved`: the one of this file instead. Throws when the file cannot be loaded.
    living::World* build(gfx::Device& dev,const kit::Planet& planet,living::Ground ground,int seed,float half,genesis::save::File* saved=nullptr) {
        clear(dev);
        if (const char* s=std::getenv("PLANET_GAME_SHOW")) show=s;
        auto o=options(seed,half);
        std::string why;
        if (saved && !saved->get("setup",o,&why)) throw std::runtime_error(why);
        game=std::make_unique<kit::Game>(planet,std::move(ground),o);
        if (saved) {
            if (!saved->load("game",*game,&why)) { game.reset(); throw std::runtime_error(why); }
            staged_=true;
            for (const auto& c:game->world().companions()) stay_|=c.order==living::Order::stay;
        }
        if (!saved && show=="storm") game->realm().forecast(weather::Sky::storm);
        if (!saved && show=="fire") game->realm().forecast(weather::Sky::clear);
        craft_.build(dev);
        view_.build(dev,game->realm().people().mind(),craft_);
        std::printf("planet_game: %s, %s\n",game->biomeName(),game->people() ? "a people lives here" :
                    ("no people ("+game->realm().people().mind().reason+")").c_str());
        return &game->world();
    }
    void clear(gfx::Device& dev) {
        view_.release(dev);
        craft_.release(dev);
        game.reset();
        lines_.clear(); steps_.clear(); huts_.clear();
        built_=0; staged_=false; stay_=false; time_=0;
    }

    // Everything that has to go into a saved game besides the planet's reply (App::save).
    void save(genesis::save::Writer& w) const { w.add("setup",game->options()); w.add("game",*game); }
    void say(const std::string& text) { note(text,kit::Topic::hint); }

    // ---------------------------------------------------------------- input
    static void bind(ei::InputFlow& input,ei::MappingContext& c) {
        const auto key=[&](const char* name,platform::Key k,bool held) {
            input.defineAction({name,ei::ValueType::Boolean});
            if (held) c.bind(name,{ei::Device::Keyboard,int(k)}); else c.bind(name,{ei::Device::Keyboard,int(k)},{},{ei::Trigger::pressed()});
        };
        for (const auto& d:kDeeds) key(d.label,d.key,false);
        key("Journal",platform::Key::Y,false);
        key("Run",platform::Key::LeftShift,true);
        key("Crouch",platform::Key::X,true);
    }
    void pressed(const std::string& action) {
        // A key held down repeats on some systems: one press, one deed.
        const auto now=std::chrono::steady_clock::now();
        const int frame=ImGui::GetFrameCount();
        const bool again=action==last_ && (now-lastAt_<std::chrono::milliseconds(300) || frame-lastFrame_<2);
        last_=action; lastAt_=now; lastFrame_=frame;
        if (again) return;
        if (action=="Journal") journal_=!journal_;
        if (!game) return;
        for (const auto& d:kDeeds) if (action==d.label) {
            if (d.deed==kit::Deed::stay) { stay_=!stay_; game->act(stay_ ? kit::Deed::stay : kit::Deed::follow); note(stay_ ? "Companions stay" : "Companions follow",kit::Topic::animal); }
            else game->act(d.deed);
        }
    }
    // Speed of the player on foot or on the animal it rides, m/s.
    float speed(bool run,bool crouch,float gravity) const {
        if (game && game->riding()) return run ? game->topSpeed() : std::min(game->topSpeed(),2.5f);
        return (crouch ? .8f : run ? 5.f : 1.6f)/std::sqrt(std::max(gravity,.3f));   // heavier worlds, slower steps
    }

    // ---------------------------------------------------------------- one world tick
    // Moves the world; `p` comes back with the health the world left it, and moved home after a fall.
    void step(living::Player& p) {
        stage(p);
        game->step(p);
        p.health=game->player().health;
        const auto h=game->take();
        for (const auto& e:h.realm) if (e.kind==genesis::realm::EventKind::strike) view_.strike(e.x,e.z,game->world().height(e.x,e.z),game->world().time());
        for (const auto& n:game->notices(h)) note(n.text,n.topic);
        if (h.fell) {   // back to the start, on foot
            if (game->riding()) game->act(kit::Deed::ride);
            p.x=home.x; p.z=home.z;
        }
        std::size_t built=0;
        for (const auto& v:game->realm().people().villages()) built+=v.abandoned ? 0 : v.built.size();
        for (const auto& c:game->realm().culture().folk()) built+=c.sites.size();
        if (built!=built_) { built_=built; survey(); ++changed; }
    }
    int changed=0;   // counts up when the villages built something: the game clears its plants there
    // Under a house or in a workshop: nothing grows here.
    bool built(float x,float z) const {
        for (const auto& h:huts_) if ((h.x-x)*(h.x-x)+(h.z-z)*(h.z-z)<h.y*h.y) return true;
        return false;
    }
    // Light left on something that stands on burnt ground, 1: nothing burnt here.
    float soot(float x,float z) const { return game ? 1-.8f*game->realm().scorch(x,z) : 1; }
    float flood() const { return game ? game->world().flood() : 0; }

    // ---------------------------------------------------------------- picture
    void light(render::Lighting& l) const {
        if (!game) return;
        const auto base=l;
        view_.light(l,base,game->sky(),view_.flash(game->world().time()));
    }
    // The physical sky under this weather, twice a second (it changes slowly). False: not yet.
    bool sky(render::PhysicalSkySettings& s,const render::PhysicalSkySettings& base) {
        if (!game || frame_++%30!=0) return false;
        view_.sky(s,base,game->sky());
        return true;
    }
    // person: draws one of the people with the game's own figure, given its walking speed.
    template<class DrawPerson> void draw(render::Renderer3D& r,float3 eye,float dt,const DrawPerson& person) {
        if (!game) return;
        time_+=dt;
        int drawn=0;
        view_.draw(r,game->realm(),eye,game->world().time(),[&](const genesis::scene::RealmView::Person& p) {
            // Skinned one by one: the nearest two dozen, the rest as simple shapes.
            if (std::hypot(p.x-eye.x,p.z-eye.z)>reach_) return false;
            ++drawn;
            // Its speed and heading from its own steps (a jump is a new errand, not a sprint).
            auto& s=steps_[p.id];
            if (s.t<=0 || time_-s.t>1) s={p.x,p.z,p.yaw,0,time_};
            else if (dt>0) {
                const float dx=p.x-s.x, dz=p.z-s.z, d=std::hypot(dx,dz), v=d/dt;
                if (v<8) { s.speed+=(v-s.speed)*std::min(dt*4,1.f); if (d>1e-3f) s.yaw=std::atan2(dz,dx); } else s.speed=0;
                s.x=p.x; s.z=p.z; s.t=time_;
            }
            person(p,s.speed>.08f ? s.yaw : p.yaw,s.speed);
            return true;
        });
        reach_=drawn>28 ? reach_*.9f : std::min(reach_*1.03f,55.f);
        if (steps_.size()>400) steps_.clear();
    }
    // A figure astride: thighs forward and apart, shanks down. Morphospace figure of kit::bakePlayer.
    static void astride(const render::Model& m,render::Pose& pose) {
        std::vector<int> child(m.nodes.size(),-1);
        for (std::size_t i=m.nodes.size();i-->0;) if (m.nodes[i].parent>=0) child[std::size_t(m.nodes[i].parent)]=int(i);
        const auto turn=[&](int node,float x,float z) {
            auto& q=pose[std::size_t(node)].r;
            q=render::quat::axisAngle({0,0,1},z)*render::quat::axisAngle({1,0,0},x)*q;
        };
        for (std::size_t i=0;i<m.nodes.size();++i) {
            const auto& t=pose[i].t;
            const int thigh=child[i];
            if (std::fabs(t.x)<.05f || thigh<0 || pose[std::size_t(thigh)].t.y>-.12f) continue;   // a leg hangs from the side of the hips
            pose[i].r={}; turn(int(i),-1.05f,t.x>0 ? .5f : -.5f);
            const int knee=child[std::size_t(thigh)];
            pose[std::size_t(thigh)].r={};
            if (knee>=0) { pose[std::size_t(knee)].r={}; turn(knee,1.15f,t.x>0 ? -.25f : .25f); }
        }
    }
    static constexpr float kSeat=.8f;   // the figure's seat above its feet, metres: it sits on kit::Game::saddle()

    // ---------------------------------------------------------------- HUD
    void hud(const render::Camera& cam,const living::Player& you,float dt) {
        if (!game) return;
        const auto size=ImGui::GetIO().DisplaySize;
        const auto flags=ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoFocusOnAppearing;
        const auto& n=game->sky();
        ImGui::SetNextWindowPos({12,size.y-12},ImGuiCond_Always,{0,1});
        ImGui::SetNextWindowBgAlpha(.55f);
        ImGui::Begin("You",nullptr,flags);
        ImGui::ProgressBar(std::clamp(game->player().health/1000.f,0.f,1.f),{230,14},"health");
        ImGui::Text("%s  %lld C  wind %.0f m/s%s%s",weather::name(n.sky),(long long)(n.temperatureMilliC/1000),double(n.windMmS)*.001,
                    n.drought>=500 ? "  drought" : "",n.floodMm>=500 ? "  flood" : "");
        if (const auto burning=game->realm().fire().burning()) ImGui::Text("%zu places burn",std::size_t(burning));
        if (game->riding()) ImGui::Text("riding, up to %.0f m/s (Shift)",double(game->topSpeed()));
        else if (const auto kept=game->world().companions().size()) ImGui::Text("%zu companions",kept);
        ImGui::End();

        ImGui::SetNextWindowPos({size.x-12,12},ImGuiCond_Always,{1,0});
        ImGui::SetNextWindowBgAlpha(.55f);
        ImGui::Begin("Tasks",nullptr,flags);
        float away=0;
        if (const auto* v=game->village(you.x,you.z,&away)) {
            ImGui::Text("village, %.0f m, %lld people, %s",double(away),(long long)v->people(),v->trust<=-400 ? "hostile" : v->trust>=400 ? "friends" : "wary");
            mark(cam,{float(v->xMm)*.001f,0,float(v->zMm)*.001f},"village",away);
        } else ImGui::TextUnformatted(game->people() ? "the village is not founded yet" : "no people on this planet");
        if (const auto* q=game->quests()) {
            for (const auto& t:q->tasks()) if (t.open()) task(t,cam,you);
            ImGui::Text("journal %d of %zu species, renown %lld",q->studied(),q->journal().size(),(long long)q->renown());
        }
        for (const auto& d:kDeeds) ImGui::Text("%s  %s",d.label,d.help);
        ImGui::TextUnformatted("Shift run  X crouch  Y journal\nF5 save  F9 load");
        ImGui::End();

        float y=size.y*.16f;
        auto* list=ImGui::GetForegroundDrawList();
        for (auto& l:lines_) {
            l.left-=dt;
            if (l.left<=0) continue;
            const std::string text=l.count>1 ? l.text+"  x"+std::to_string(l.count) : l.text;
            const auto wide=ImGui::CalcTextSize(text.c_str());
            const int a=int(255*std::min(l.left,1.f));
            const float x=(size.x-wide.x)*.5f;
            list->AddRectFilled({x-8,y-3},{x+wide.x+8,y+wide.y+3},IM_COL32(12,16,18,a*6/10),4);
            list->AddText({x,y},colour(l.topic,a),text.c_str());
            y+=wide.y+9;
        }
        std::erase_if(lines_,[](const Line& l) { return l.left<=0; });
        if (journal_) journal();
    }

private:
    struct Line { std::string text; kit::Topic topic; float left; int count; };
    struct Steps { float x=0, z=0, yaw=0, speed=0; double t=0; };

    void note(const std::string& text,kit::Topic topic) {
        for (auto& l:lines_) if (l.text==text) { ++l.count; l.left=5; return; }
        lines_.push_back({text,topic,topic==kit::Topic::journal ? 4.f : 7.f,1});
        if (lines_.size()>6) lines_.erase(lines_.begin());
        std::printf("%s\n",text.c_str());
    }
    static ImU32 colour(kit::Topic t,int a) {
        switch (t) {
            case kit::Topic::danger: case kit::Topic::fire: return IM_COL32(255,150,110,a);
            case kit::Topic::task: case kit::Topic::goal: return IM_COL32(255,220,130,a);
            case kit::Topic::weather: return IM_COL32(170,210,255,a);
            default: return IM_COL32(235,240,235,a);
        }
    }
    // Houses and works as circles (x, radius, z).
    void survey() {
        huts_.clear();
        using B=settlement::Build;
        for (const auto& v:game->realm().people().villages()) if (!v.abandoned) {
            for (const auto& s:v.built) if (s.kind!=B::palisade && s.kind!=B::pen) huts_.push_back({float(s.xMm)*.001f,float(s.widthMm)*.0006f+.8f,float(s.zMm)*.001f});
        }
        for (const auto& c:game->realm().culture().folk()) for (const auto& s:c.sites)
            if (s.kind!=genesis::culture::Work::wall && s.kind!=genesis::culture::Work::road) huts_.push_back({float(s.xMm)*.001f,float(s.widthMm)*.0006f+.8f,float(s.zMm)*.001f});
    }
    void task(const quest::Task& t,const render::Camera& cam,const living::Player& you) {
        // Heard scouting tasks lead to their place, everything else to the village that asks.
        float3 to{float(t.xMm)*.001f,0,float(t.zMm)*.001f};
        const bool back=t.state!=quest::TaskState::heard || t.kind!=quest::TaskKind::scout;
        if (back) { const auto& v=game->realm().people().villages().at(std::size_t(t.village)); to={float(v.xMm)*.001f,0,float(v.zMm)*.001f}; }
        const float away=std::hypot(to.x-you.x,to.z-you.z);
        if (t.state==quest::TaskState::posted) ImGui::TextUnformatted("The village has a task: come closer");
        else if (t.state==quest::TaskState::done) ImGui::TextWrapped("Done, return to the village");
        else ImGui::Text("%s (%lld/%lld)",t.text.c_str(),(long long)std::min(t.have,t.need),(long long)t.need);
        if (!back) mark(cam,to,"task",away);
    }
    // A label over a place on screen.
    void mark(const render::Camera& cam,float3 at,const char* name,float away) const {
        if (away<20) return;
        const auto size=ImGui::GetIO().DisplaySize;
        const auto m=cam.proj(size.x/std::max(size.y,1.f),false)*cam.view();
        at.y=std::max(game->world().height(at.x,at.z),game->world().water())+6;
        const float w=m.at(3,0)*at.x+m.at(3,1)*at.y+m.at(3,2)*at.z+m.at(3,3);
        if (w<=.1f) return;
        const float x=(m.at(0,0)*at.x+m.at(0,1)*at.y+m.at(0,2)*at.z+m.at(0,3))/w, y=(m.at(1,0)*at.x+m.at(1,1)*at.y+m.at(1,2)*at.z+m.at(1,3))/w;
        if (std::fabs(x)>1 || std::fabs(y)>1) return;
        char text[48];
        std::snprintf(text,sizeof text,"%s %.0f m",name,double(away));
        const auto wide=ImGui::CalcTextSize(text);
        const float px=(x*.5f+.5f)*size.x-wide.x*.5f, py=(.5f-y*.5f)*size.y;
        auto* list=ImGui::GetBackgroundDrawList();
        list->AddText({px+1,py+1},IM_COL32(0,0,0,200),text);
        list->AddText({px,py},IM_COL32(255,240,200,255),text);
    }
    void journal() {
        const auto size=ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos({size.x*.5f,size.y*.5f},ImGuiCond_Always,{.5f,.5f});
        ImGui::SetNextWindowSize({620,440},ImGuiCond_Always);
        ImGui::Begin("Field journal",&journal_,ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove);
        if (const auto* q=game->quests()) {
            for (const auto& e:q->journal()) if (e.facts()>0) {
                ImGui::TextUnformatted(q->page(game->realm(),e.species).c_str());
                const auto r=game->ride(e.species);
                if (e.has(quest::Fact::measured) && r.tameable) {
                    if (r.rideable) ImGui::Text("  carries you at up to %.0f m/s once tame",double(r.topMS));
                    else ImGui::Text("  too light to ride: bears %.0f kg here",double(r.comfortKg));
                }
            }
            ImGui::Separator();
            for (int k=0;k<quest::kGoals;++k) ImGui::Text("[%c] %s",q->reached(quest::Goal(k)) ? 'x' : ' ',quest::describe(quest::Goal(k)));
        }
        ImGui::Separator();
        for (const auto& c:game->realm().consequences()) ImGui::TextWrapped("%s",c.text.c_str());
        ImGui::End();
    }

    // PLANET_GAME_SHOW: put the player where there is something to see (captures, a first look).
    void stage(living::Player& p) {
        if (show.empty() || staged_) return;
        staged_=true;
        const auto& w=game->world();
        const auto run=[&](float seconds) { for (float t=0;t<seconds;t+=living::World::kDt) game->step(p); };
        run(4);
        if (show=="village") for (int k=0;k<20 && !game->village(p.x,p.z);++k) run(3);
        if (show=="village") if (const auto* v=game->village(p.x,p.z)) {
            // A little outside the huts, on the dry side the player came from.
            const float vx=float(v->xMm)*.001f, vz=float(v->zMm)*.001f, d=std::max(std::hypot(p.x-vx,p.z-vz),1.f), off=std::min(d,24.f);
            p.x=vx+(p.x-vx)/d*off; p.z=vz+(p.z-vz)/d*off;
        }
        if (show=="fire") for (int k=0;k<5;++k)
            game->realm().act({genesis::realm::ActionKind::burn,0,p.x-14.f-4.f*float(k),p.z-12.f+7.f*float(k),0});
        if (show=="ride") for (std::size_t i=0;i<game->planet().animals.size();++i) if (game->ride(int(i)).rideable) {
            genesis::husbandry::Animal a;
            a.id=0x5afa21; a.species=int(i);
            for (auto& g:a.genes) g=128;
            game->world().adopt(a,p.x+1,p.z);
            game->act(kit::Deed::ride);
            break;
        }
        p.y=std::max(w.height(p.x,p.z),w.water());
        if (show=="fire") run(6);
        game->take();
        frame_=0;
    }

    std::string last_;
    std::chrono::steady_clock::time_point lastAt_{};
    int lastFrame_=-9;
    genesis::scene::craft::Workshop craft_;
    genesis::scene::RealmView view_;
    std::vector<Line> lines_;
    std::unordered_map<std::uint64_t,Steps> steps_;
    std::vector<float3> huts_;
    std::size_t built_=0;
    double time_=0;
    float reach_=55;
    unsigned frame_=0;
    bool staged_=false, stay_=false, journal_=false;
};

} // namespace safari
