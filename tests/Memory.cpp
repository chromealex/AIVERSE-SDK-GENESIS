// Memory and learning checks (src/Memory.h in src/Living.h), headless, both numeric modes: the
// integer memory table of every preset (compared across modes), a herd that remembers the player
// who killed one of its own (also after the player left and came back) and forgets in its span,
// kill sites that herds avoid, a wolf pack that stops hunting the player after losing a wolf,
// and trust that survives leaving the region.
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::scene;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
std::string world(const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis","world",args,[&](const auto& r){ ++calls; result=r; });
    plugins::pump();
    plugins::pump();
    CHECK(calls==1 && result.ok);
    return result.data;
}
Spec spec(const char* preset) {
    return readWorld(world(std::string(R"({"preset":")")+preset+
        R"(","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})"));
}
using living::World;
using living::Act;
using bodyplan::Niche;

void steps(World& w,int n) { for (int i=0;i<n;++i) w.step(); }
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}
void walk(World& w,float tx,float tz,float speed,bool crouch=false) {
    auto p=w.player();
    const float dx=tx-p.x, dz=tz-p.z, d=std::hypot(dx,dz);
    if (d<1e-3f || speed<=0) { p.vx=p.vz=0; }
    else { const float s=std::min(speed,d/World::kDt); p.vx=dx/d*s; p.vz=dz/d*s; p.x+=p.vx*World::kDt; p.z+=p.vz*World::kDt; }
    p.crouch=crouch;
    p.y=w.height(p.x,p.z);
    w.setPlayer(p);
    w.step();
}
std::vector<living::Species> noPredators(std::vector<living::Species> v) { v[1].present=false; return v; }
bool nearest(World& w,Niche n,living::Instance& out,float maxM,std::uint64_t herd=0) {
    float best=maxM; bool ok=false;
    for (auto& a:w.agents()) {
        if (w.species()[a.species].niche!=n || (herd && a.id/64!=herd)) continue;
        const float d=std::hypot(a.x-w.player().x,a.z-w.player().z);
        if (d<best) { best=d; out=a; ok=true; }
    }
    return ok;
}
// Run at the nearest grazer and strike it: returns the animal killed (its herd is id / 64) and the site.
std::uint64_t hunt(World& w,float& kx,float& kz) {
    for (int t=0;t<30*120;++t) {
        living::Instance g{};
        if (!nearest(w,Niche::grazer,g,150)) { w.step(); continue; }
        walk(w,g.x,g.z,9.f);
        if (std::hypot(g.x-w.player().x,g.z-w.player().z)<2.f) w.command({living::CommandKind::strike});
        for (auto& e:w.takeEvents()) if (e.kind==living::EventKind::killed) { kx=e.x; kz=e.z; return e.animal; }
    }
    return 0;
}
// Distance at which the herd's nearest member bolts from a player walking up to it.
float fleeDistance(World& w,std::uint64_t herd) {
    for (int t=0;t<30*90;++t) {
        living::Instance g{};
        if (!nearest(w,Niche::grazer,g,300,herd)) { walk(w,w.player().x,w.player().z,0); continue; }
        walk(w,g.x,g.z,1.4f);
        for (auto& e:w.takeEvents()) if (e.kind==living::EventKind::fled && e.animal/64==herd)
            return std::hypot(e.x-w.player().x,e.z-w.player().z);
    }
    return -1;
}

void table(const Spec& earth) {
    const auto e=wildSpecies(earth,{});
    const auto& deer=e[0].memory; const auto& wolf=e[1].memory; const auto& crow=e[2].memory; const auto& beetle=e[3].memory;
    CHECK(deer.spanDays>100 && deer.spanDays>crow.spanDays && crow.spanDays>beetle.spanDays && beetle.spanDays<=2);
    CHECK(wolf.spanDays>crow.spanDays && wolf.learnPermille>0 && deer.learnPermille>0 && beetle.learnPermille==0);
    CHECK(deer.fearKill>deer.fearStrike && deer.fearStrike>deer.fearChase && beetle.fearKill<deer.fearKill);
}

void remembers(const Spec& s) {
    living::Config cfg;
    World w(cfg,noPredators(wildSpecies(s,{})),wildGround(s),11);
    const auto home=landing(w);
    w.setPlayer(home);
    steps(w,300);
    const float flight=float(w.species()[0].reaction.flightMm)*.001f;
    float kx=0, kz=0;
    const auto killed=hunt(w,kx,kz);
    CHECK(killed!=0);
    const auto herd=killed/64;
    const float fear=w.fear(killed);
    // The kill marks the place for every grazer.
    const float place=w.danger(0,kx,kz);
    std::printf("  remembers: herd fear %.2f after a kill, danger %.2f at the kill site, %zu marks\n",fear,place,w.marks());
    CHECK(fear>.5f && place>.5f && w.marks()==1);
    // Leave for 3 km (the region unloads) and come back after a minute: the herd still fears the player.
    auto far=w.player(); far.x+=3000;
    w.setPlayer(far); steps(w,30*60);
    w.setPlayer(home); steps(w,30*30);
    const float back=w.fear(killed);
    // Walk up to it: it bolts from far beyond the normal flight distance.
    const float fled=fleeDistance(w,herd);
    std::printf("  remembers: fear %.2f after a minute away, it flees from %.1f m (flight distance %.1f m)\n",back,fled,flight);
    CHECK(back>.4f && back<fear);
    CHECK(fled>flight*1.4f);
    // An unfrightened herd of the same world flees at about its flight distance.
    World u(cfg,noPredators(wildSpecies(s,{})),wildGround(s),11);
    u.setPlayer(home); steps(u,300);
    living::Instance g{};
    CHECK(nearest(u,Niche::grazer,g,150));
    const float calm=fleeDistance(u,g.id/64);
    std::printf("  remembers: an unfrightened herd flees from %.1f m\n",calm);
    CHECK(calm>0 && calm<flight*1.25f);
}

void forgets(const Spec& s) {
    // A short game year: a deer's memory of half a planet year lasts about 17 s.
    living::Config cfg;
    cfg.yearS=36;
    World w(cfg,noPredators(wildSpecies(s,{})),wildGround(s),13);
    w.setPlayer(landing(w));
    steps(w,300);
    float kx=0, kz=0;
    const auto killed=hunt(w,kx,kz);
    CHECK(killed!=0);
    const auto herd=killed/64;
    const float f0=w.fear(killed), d0=w.danger(0,kx,kz);
    auto p=w.player(); p.vx=p.vz=0; w.setPlayer(p);
    steps(w,30*90);
    const float f1=w.fear(killed), d1=w.danger(0,kx,kz);
    std::printf("  forgets: fear %.2f -> %.3f, danger at the site %.2f -> %.3f in 90 s (span %.0f s)\n",f0,f1,d0,d1,
        float(w.species()[0].memory.spanDays)*cfg.yearS/365.f);
    CHECK(f0>.5f && f1<.05f && d1<.02f);
}

void avoids(const Spec& s) {
    // After a kill a spectator watches the grazers near the site for 3 minutes. The control is the
    // same world and the same chase with the place memory switched off (fear of the player stays).
    // Few animals pass such a small spot, so four worlds are counted together.
    auto watch=[&](bool remember,std::uint64_t seed) {
        living::Config cfg;
        auto sp=noPredators(wildSpecies(s,{}));
        if (!remember) sp[0].memory.avoidPermille=0;
        World w(cfg,sp,wildGround(s),seed);
        w.setPlayer(landing(w));
        steps(w,300);
        float kx=0, kz=0;
        CHECK(hunt(w,kx,kz)!=0);
        auto p=w.player(); p.active=false; p.vx=p.vz=0; w.setPlayer(p);
        int near=0, samples=0;
        for (int t=0;t<30*180;++t) {
            w.step();
            if (t%30) continue;
            for (auto& a:w.agents()) {
                if (a.species!=0) continue;
                ++samples;
                near+=std::hypot(a.x-kx,a.z-kz)<20.f;
            }
        }
        return std::make_pair(near,samples);
    };
    std::pair<int,int> with{0,0}, without{0,0};
    for (std::uint64_t seed=17;seed<21;++seed) {
        const auto a=watch(true,seed), b=watch(false,seed);
        std::printf("    seed %d: %d against %d\n",int(seed),a.first,b.first);
        with.first+=a.first; with.second+=a.second; without.first+=b.first; without.second+=b.second;
    }
    std::printf("  avoids: grazer samples within 20 m of the kill site: %d of %d with the memory, %d of %d without\n",
        with.first,with.second,without.first,without.second);
    CHECK(without.first>0 && with.first*2<without.first);
}

void pack(const Spec& s) {
    // Earth wolves stalk a lone player. Strike the first that comes in: the pack remembers and
    // stops hunting the player.
    living::Config cfg;
    World w(cfg,wildSpecies(s,{}),wildGround(s),13);
    w.setPlayer(landing(w));
    steps(w,200);
    if (w.species()[1].reaction.attackMm<=0) { std::printf("  pack: predators do not attack a player here\n"); return; }
    living::Instance q{};
    bool found=false;
    for (int t=0;t<30*600 && !found;++t) {
        found=nearest(w,Niche::predator,q,400);
        if (!found) walk(w,w.player().x+50,w.player().z,6.f);
    }
    CHECK(found);
    const auto herd=q.id/64;
    std::uint64_t wolf=0;
    for (int t=0;t<30*120 && !wolf;++t) {
        living::Instance c{};
        if (nearest(w,Niche::predator,c,2.3f,herd)) w.command({living::CommandKind::strike});
        if (nearest(w,Niche::predator,c,400,herd) && std::hypot(c.x-w.player().x,c.z-w.player().z)>float(w.species()[1].reaction.stalkMm)*.0008f)
            walk(w,c.x,c.z,3.f);
        else walk(w,w.player().x,w.player().z,0);
        auto p=w.player(); p.health=1000; w.setPlayer(p);
        for (auto& e:w.takeEvents()) if (e.kind==living::EventKind::killed && e.animal/64==herd) wolf=e.animal;
    }
    CHECK(wolf!=0);
    const float fear=w.fear(wolf);
    int stalked=0, bites=0;
    for (int t=0;t<30*60;++t) {
        walk(w,w.player().x,w.player().z,0);
        for (auto& a:w.agents()) if (a.id/64==herd) stalked+=a.act==Act::stalk || a.act==Act::attack;
        for (auto& e:w.takeEvents()) bites+=e.kind==living::EventKind::bitten && e.animal/64==herd;
    }
    std::printf("  pack: fear %.2f after losing a wolf, then %d stalk ticks and %d bites from that pack in a minute\n",fear,stalked,bites);
    CHECK(fear>=.4f && stalked==0 && bites==0);
}

void trust(const Spec& s) {
    // Habituate a herd by waiting still and crouched; trust survives a trip away.
    living::Config cfg;
    World w(cfg,noPredators(wildSpecies(s,{})),wildGround(s),9);
    const auto home=landing(w);
    w.setPlayer(home);
    steps(w,200);
    living::Instance g{};
    CHECK(nearest(w,Niche::grazer,g,100));
    for (int t=0;t<30*60;++t) {
        living::Instance cur{};
        if (!nearest(w,Niche::grazer,cur,150,g.id/64)) { walk(w,w.player().x,w.player().z,0,true); continue; }
        const float d=std::hypot(cur.x-w.player().x,cur.z-w.player().z);
        walk(w,cur.x,cur.z,d>14 && cur.act==Act::calm ? .7f : 0.f,true);
    }
    I before=0; std::uint64_t id=0;
    for (auto& a:w.agents()) if (a.id/64==g.id/64 && w.trust(a.id)>before) { before=w.trust(a.id); id=a.id; }
    CHECK(before>0);
    auto stand=w.player();
    auto far=stand; far.x+=3000;
    w.setPlayer(far); steps(w,30*30);
    CHECK(w.trust(id)==0);          // not loaded
    stand.vx=stand.vz=0; w.setPlayer(stand); steps(w,300);
    const I after=w.trust(id);
    std::printf("  trust: %lld before leaving, %lld after coming back\n",(long long)before,(long long)after);
    CHECK(after>=before*9/10);
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            out+=std::string("# ")+preset+"\n";
            for (const auto& s:wildSpecies(spec(preset),{})) out+=std::string(bodyplan::name(s.niche))+" "+memory::describe(s.memory)+"\n";
        }
        std::cout<<out;
        if (argc>1) std::ofstream(argv[1])<<out;
        const auto earth=spec("earth");
        table(earth);
        remembers(earth);
        forgets(earth);
        avoids(earth);
        pack(earth);
        trust(earth);
        std::cout<<"memory ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"memory: "<<e.what()<<"\n";
        return 1;
    }
}
