#pragma once
// The demo session's world and players, shared by the lockstep checks (tests/Sync.cpp) and the
// two-process socket demo (NetPlay.cpp): every peer builds the same living world from the
// session ticket alone, and each peer's player follows a fixed script.
#include "Sync.h"
#include "DetMath.h"
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::netplay {

using namespace aiverse::genesis::scene;
namespace dmath=aiverse::genesis::dmath;

inline const char* kWorld=R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";

inline std::string worldReply(const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis","world",args,[&](const auto& r){ ++calls; result=r; });
    plugins::pump();
    plugins::pump();
    if (calls!=1 || !result.ok) throw std::runtime_error("netplay: world call failed: "+result.error);
    return result.data;
}

// What every peer builds from the ticket alone.
struct Planet {
    Spec spec;
    std::vector<eco::Genome> lines;
    explicit Planet(const sync::Ticket& t) : spec(readWorld(worldReply(t.world))) {
        Herd h(spec,"sync-"+std::to_string(t.seed));
        h.world().each<Creature>([&](Entity,Creature& c) { lines.push_back(c.genes); });
    }
    std::unique_ptr<living::World> build(const sync::Ticket& t) const {
        return std::make_unique<living::World>(living::Config{},wildSpecies(spec,lines),wildGround(spec),t.seed);
    }
};

// A peer's game. Peer 0 walks to the nearest grazer, feeds it when close and strikes once;
// peer 1 walks across the plain 1.3 m/s; peer 2 is a spectator camera.
struct Script {
    living::Player p;
    std::uint32_t self=0;
    int tick=0;
    void start(const living::World& w,std::uint32_t peer) {
        self=peer;
        const float turn=peer*2.1f;
        for (int r=peer*60;r<400+int(peer)*60;r+=4) for (int a=0;a<16;++a) {
            const float x=r*dmath::cos(a*.39f+turn), z=r*dmath::sin(a*.39f+turn);
            if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return; }
        }
    }
    sync::Input next(const living::World& w) {
        sync::Input in;
        ++tick;
        if (self==2) { p.active=false; p.vx=p.vz=0; return sync::Input::of(p); }
        if (self==1) {
            p.vx=1.3f; p.vz=.4f;
            p.x+=p.vx*living::World::kDt; p.z+=p.vz*living::World::kDt; p.y=w.height(p.x,p.z);
            return sync::Input::of(p);
        }
        float best=1e9f, tx=p.x, tz=p.z;
        for (auto& a:w.agents()) {
            if (w.species()[a.species].niche!=bodyplan::Niche::grazer) continue;
            const float d=dmath::hypot(a.x-p.x,a.z-p.z);
            if (d<best) { best=d; tx=a.x; tz=a.z; }
        }
        const float speed=best<6 ? .4f : 1.3f;
        const float dx=tx-p.x, dz=tz-p.z, d=dmath::hypot(dx,dz);
        if (d>1.5f) { p.vx=dx/d*speed; p.vz=dz/d*speed; } else p.vx=p.vz=0;
        p.x+=p.vx*living::World::kDt; p.z+=p.vz*living::World::kDt;
        p.y=w.height(p.x,p.z);
        p.crouch=best<10;
        in=sync::Input::of(p);
        if (best<3.5f && tick%20==0) in.commands.push_back({living::CommandKind::feed,living::Order::follow,3500,0});
        if (tick==1500) in.commands.push_back({living::CommandKind::strike,living::Order::follow,4000,0});
        if (tick==1700) in.commands.push_back({living::CommandKind::order,living::Order::stay,2500,0});
        return in;
    }
};

} // namespace aiverse::genesis::netplay
