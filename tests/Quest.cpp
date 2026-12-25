// Quests in the living world (src/Quest.h), headless, both numeric modes: a player fills the
// field journal by watching, measuring, taming and hunting; villages post tasks from their needs
// (amends, cull, hunt, plant, study, tame, scout), the player hears them, does them and is
// rewarded with the village's trust; a task left alone expires; goals are reached; a snapshot of
// the realm with its quests restores to the same future. Digests go to the parity file.
#include "Wild.h"
#include "Quest.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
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
using bodyplan::Niche;
using I=std::int64_t;

weather::Climate climateOf(const Spec& s) {
    biome::Planet p;
    p.env=s.environment;
    const auto at=biome::atlas(p);
    int home=biome::biomeAt(at,450,200);
    if (home>=0 && biome::marine(at.biomes[std::size_t(home)].kind)) home=-1;
    if (home<0) home=landscape::home(at);
    return home<0 ? weather::climate(s.environment) : weather::climate(at,home);
}
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+3) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}

struct Game {
    std::unique_ptr<World> w;
    std::unique_ptr<realm::Realm> r;
    std::unique_ptr<quest::Quests> q;
    std::vector<quest::Event> events;
    void step(int n=1) {
        for (int i=0;i<n;++i) {
            quest::Play{*r,*q}.step();
            for (auto& e:q->takeEvents()) events.push_back(std::move(e));
            r->takeEvents(); r->takeWorldEvents();
        }
    }
    void put(float x,float z,bool active=true) {
        auto p=w->player(); p.x=x; p.z=z; p.y=w->height(x,z); p.vx=p.vz=0; p.active=active; w->setPlayer(p);
    }
    int count(quest::EventKind k) const { int n=0; for (const auto& e:events) n+=e.kind==k; return n; }
};

Game make(const Spec& s,std::uint64_t seed,bool people) {
    Game g;
    living::Config cfg=wildConfig(s);
    cfg.yearS=120;
    g.w=std::make_unique<World>(cfg,wildSpecies(s,{}),wildGround(s),seed);
    auto p=landing(*g.w); p.active=false; g.w->setPlayer(p);
    for (int i=0;i<200;++i) g.w->step();
    const auto mind=people ? settlement::awaken(s.plans,s.environment,seed,sapience::Minds::always,sapience::Stage::settler) : sapience::Mind{};
    realm::Config rc; rc.sky.catastropheYears=0; rc.fire=false; rc.folk.startPeople=40;
    g.r=std::make_unique<realm::Realm>(*g.w,climateOf(s),mind,s.environment,rc,seed);
    g.q=std::make_unique<quest::Quests>(*g.r,quest::Config{},seed);
    return g;
}

// ---------------------------------------------------------------- journal
void journal(const Spec& s,std::string& out) {
    auto g=make(s,61,false);
    auto& w=*g.w;
    const auto start=landing(w);
    g.put(start.x,start.z);
    const int grazers=[&]{ for (int i=0;i<int(w.species().size());++i) if (w.species()[std::size_t(i)].present && w.species()[std::size_t(i)].niche==Niche::grazer) return i; return -1; }();
    CHECK(grazers>=0);
    CHECK(g.q->entry(grazers) && g.q->entry(grazers)->facts()==0);
    // Walk up to the nearest hot grazer again and again, crouching close for a while.
    int tries=0;
    while ((g.q->entry(grazers)->facts()<5 || !g.q->entry(grazers)->has(quest::Fact::measured)) && tries<200) {
        ++tries;
        const living::Instance* best=nullptr;
        const auto agents=w.agents();
        for (const auto& a:agents) if (a.species==grazers) { best=&a; break; }
        if (!best) { g.step(30); continue; }
        // Crouched, a few metres off: the animal tolerates a quiet watcher longer.
        g.put(best->x+(tries%2 ? 8.f : 25.f),best->z);
        { auto p=w.player(); p.crouch=true; w.setPlayer(p); }
        g.step(15);
    }
    const auto& e=*g.q->entry(grazers);
    std::printf("  journal: %s after %d approaches: %d facts\n%s",e.name.c_str(),tries,e.facts(),g.q->page(*g.r,grazers).c_str());
    CHECK(e.has(quest::Fact::sighted) && e.has(quest::Fact::measured));
    CHECK(e.has(quest::Fact::flight) || e.has(quest::Fact::herd));
    // Tame one (Husbandry.h adopt stands in for a long feeding) and hunt one: two more facts.
    husbandry::Animal a; a.id=0xabc0001; a.species=grazers; a.genes=ecosystem::Genome{};
    for (auto& v:a.genes) v=128;
    w.adopt(a,w.player().x+2,w.player().z);
    living::Command strike; strike.kind=living::CommandKind::strike; strike.reachM=8;
    for (int k=0;k<80 && w.harvest(grazers).total==0;++k) {
        for (const auto& x:w.agents()) if (x.species==grazers && x.act!=living::Act::follow) { g.put(x.x+1.5f,x.z); break; }
        w.command(strike); g.step(15);
    }
    g.step(30);
    std::printf("  journal: tamed %d specimen %d (harvest %lld), facts %d, studied species %d of %zu\n",int(e.has(quest::Fact::tamed)),int(e.has(quest::Fact::specimen)),
        (long long)w.harvest(grazers).total,e.facts(),g.q->studied(),g.q->journal().size());
    CHECK(e.has(quest::Fact::tamed));
    CHECK(e.facts()>=g.q->config().studyFacts);
    CHECK(g.count(quest::EventKind::studied)>=1);
    CHECK(g.q->reached(quest::Goal::firstSighting) && g.q->reached(quest::Goal::companion));
    char line[160];
    std::snprintf(line,sizeof line,"journal %s facts=%d digest=%016llx\n",s.preset.c_str(),e.facts(),(unsigned long long)g.q->digest());
    out+=line;
}

// ---------------------------------------------------------------- tasks
// Do whatever the open task of village 0 asks, the way a player would (the realm's own actions).
void doTask(Game& g,const quest::Task& t) {
    auto& w=*g.w;
    const auto& v=g.r->people().villages()[std::size_t(t.village)];
    const float vx=float(v.xMm)*.001f, vz=float(v.zMm)*.001f;
    switch (t.kind) {
        case quest::TaskKind::amends:
            for (int k=0;k<8 && g.r->people().villages()[0].trust<0;++k) { g.r->act({realm::ActionKind::gift,0,vx,vz,0}); g.step(15); }
            break;
        case quest::TaskKind::cull:
        case quest::TaskKind::hunt:
            for (I k=0;k<t.need;++k) g.r->killed(t.kind==quest::TaskKind::cull ? Niche::predator : Niche::grazer,vx+40.f,vz+float(k)*5.f);
            break;
        case quest::TaskKind::plant:
            for (I k=0;k<t.need;++k) { g.r->act({realm::ActionKind::plant,0,vx+50.f,vz+float(k)*10.f,20}); g.step(); }
            break;
        case quest::TaskKind::study: {
            for (int k=0;k<400 && g.q->entry(t.species)->facts()<t.need;++k) {
                for (const auto& x:w.agents()) if (x.species==t.species) { g.put(x.x+6.f,x.z); break; }
                if (k%40==39) { husbandry::Animal a; a.id=0xabd0000+std::uint64_t(k); a.species=t.species; for (auto& gg:a.genes) gg=128; w.adopt(a,w.player().x,w.player().z); }
                g.step(15);
            }
            break;
        }
        case quest::TaskKind::tame: {
            husbandry::Animal a; a.id=0xabe0000+std::uint64_t(t.id); a.species=t.species; for (auto& gg:a.genes) gg=128;
            w.adopt(a,vx+3.f,vz);
            break;
        }
        case quest::TaskKind::scout:
            g.put(float(t.xMm)*.001f,float(t.zMm)*.001f); g.step(30);
            break;
    }
    g.step(30);
}

void tasks(const Spec& s,std::string& out) {
    auto g=make(s,71,true);
    g.step(60);
    CHECK(g.r->people().villages().size()>=1);
    const auto& v0=g.r->people().villages()[0];
    const float vx=float(v0.xMm)*.001f, vz=float(v0.zMm)*.001f;
    std::map<quest::TaskKind,int> kinds;
    // A task left alone (the player far away) expires at its deadline.
    g.put(vx+2000.f,vz,false);
    g.step(30*70);
    CHECK(g.count(quest::EventKind::posted)>=1 && g.count(quest::EventKind::expired)>=1);
    const I trust0=g.r->people().villages()[0].trust;
    // Make the village angry once, so that the next task is amends.
    for (int k=0;k<4;++k) { g.r->act({realm::ActionKind::burn,0,vx+60,vz+10.f*float(k),0}); g.step(); }
    CHECK(g.r->people().villages()[0].trust<=-400);
    int rewarded=0;
    // One task of village 0: wait for it, go to the village to hear it, do it, come back.
    auto round=[&]() {
        // Wait for a task, go to the village to hear it, do it, come back.
        const quest::Task* t=nullptr;
        for (int k=0;k<30*20 && !t;++k) {
            g.step();
            for (const auto& x:g.q->tasks()) if (x.village==0 && x.open()) t=&x;
        }
        CHECK(t);
        const int id=t->id;
        g.put(vx+8.f,vz);
        g.step(30);
        const auto& T=g.q->tasks()[std::size_t(id)];
        CHECK(T.state==quest::TaskState::heard || T.state==quest::TaskState::done);
        std::printf("  task %d %s: %s\n",T.id,quest::name(T.kind),T.text.c_str());
        doTask(g,T);
        g.put(vx+8.f,vz);
        g.step(30);
        const auto& D=g.q->tasks()[std::size_t(id)];
        std::printf("    -> %s (%lld/%lld), trust %lld\n",quest::name(D.state),(long long)D.have,(long long)D.need,(long long)g.r->people().villages()[0].trust);
        CHECK(D.state==quest::TaskState::rewarded);
        ++kinds[D.kind];
        ++rewarded;
        return D.kind;
    };
    for (int k=0;k<6;++k) round();
    // Famine: the land around the village is stripped; the next task is about food.
    while (true) {
        bool open=false;
        for (const auto& x:g.q->tasks()) open|=x.village==0 && x.open();
        if (!open) break;
        g.put(vx+2000.f,vz,false); g.step(30);
    }
    g.w->cull('v',vx,vz,600,1000); g.w->cull('g',vx,vz,600,1000);
    g.step(30*12);
    std::printf("  famine: food %lld permille\n",(long long)g.r->people().villages()[0].foodPermille);
    const auto famine=round();
    CHECK(famine==quest::TaskKind::plant || famine==quest::TaskKind::hunt);
    std::printf("%s",g.q->board(*g.r).c_str());
    std::printf("  tasks: %d rewarded of %d kinds, renown %lld, trust %lld -> %lld, expired %d\n",rewarded,int(kinds.size()),(long long)g.q->renown(),
        (long long)trust0,(long long)g.r->people().villages()[0].trust,g.count(quest::EventKind::expired));
    CHECK(rewarded>=7 && kinds.size()>=4 && kinds.count(quest::TaskKind::amends)==1);
    CHECK(g.q->reached(quest::Goal::threeTasks));
    CHECK(g.r->people().villages()[0].trust>0);
    for (int k=0;k<quest::kGoals;++k) if (g.q->reached(quest::Goal(k))) std::printf("  goal %s at %lld s\n",quest::name(quest::Goal(k)),(long long)(g.q->reachedMs(quest::Goal(k))/1000));
    char line[160];
    std::snprintf(line,sizeof line,"tasks %s rewarded=%d renown=%lld digest=%016llx\n",s.preset.c_str(),rewarded,(long long)g.q->renown(),(unsigned long long)g.q->digest());
    out+=line;

    // ---- snapshot: the realm with its quests restores to the same future
    const auto snap=quest::Play{*g.r,*g.q}.snapshot();
    const auto before=quest::Play{*g.r,*g.q}.digest();
    g.put(vx+5.f,vz);
    g.step(30*30);
    const auto after=quest::Play{*g.r,*g.q}.digest();
    auto h=make(s,71,true);
    { quest::Play pl{*h.r,*h.q}; CHECK(pl.restore(snap)); }
    { quest::Play pl{*h.r,*h.q}; CHECK(pl.digest()==before); }
    h.put(vx+5.f,vz);
    h.step(30*30);
    { quest::Play pl{*h.r,*h.q}; CHECK(pl.digest()==after); }
    std::printf("  snapshot: %zu bytes, the restored realm and quests agree 30 s later\n",snap.size());
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        const auto earth=spec("earth");
        std::printf("journal\n");
        journal(earth,out);
        std::printf("tasks\n");
        tasks(earth,out);
        if (argc>1) { std::ofstream f(argv[1]); f<<out; }
        std::printf("quest ok\n");
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"quest failed: "<<e.what()<<"\n";
        return 1;
    }
}
