// Living world checks (src/Living.h through examples/scene/Wild.h), headless, both numeric modes:
// species reactions from the plans (integer, compared across modes), streaming by regions with a
// ledger, warm/hot tiers, the player's effect on animals (flight, habituation and taming, hunting),
// predators that prey and bite, render LOD by projected size, the game frame's height cache and the
// time budget.
#include "Wild.h"
#include "Quality.h"
#include "FrameReport.h"
#include "Residency.h"
#include "engine/platform/Plugins.h"
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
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
std::vector<eco::Genome> lines(const Spec& s) {
    Herd h(s,"living-test");
    std::vector<eco::Genome> out;
    h.world().each<Creature>([&](Entity,Creature& c) { out.push_back(c.genes); });
    return out;
}
using living::World;
using living::Act;

void steps(World& w,int n) { for (int i=0;i<n;++i) w.step(); }

std::uint64_t hashOf(World& w) {
    std::vector<living::Instance> v;
    living::View view; view.x=w.player().x; view.y=30; view.z=w.player().z; view.lodPx={0,0,0,0};
    w.collect(view,v);
    std::sort(v.begin(),v.end(),[](auto& a,auto& b){ return a.id<b.id; });
    std::uint64_t h=1469598103934665603ULL;
    for (auto& i:v) { h^=i.id; h*=1099511628211ULL; h^=std::uint64_t(std::lround(i.x*10)); h*=1099511628211ULL; }
    return h;
}

// Nearest hot animal of a niche to the player.
bool nearest(World& w,bodyplan::Niche n,living::Instance& out,float maxM=1e9f) {
    float best=maxM; bool ok=false;
    for (auto& a:w.agents()) {
        if (w.species()[a.species].niche!=n) continue;
        const float d=std::hypot(a.x-w.player().x,a.z-w.player().z);
        if (d<best) { best=d; out=a; ok=true; }
    }
    return ok;
}
bool find(World& w,std::uint64_t id,living::Instance& out) {
    for (auto& a:w.agents()) if (a.id==id) { out=a; return true; }
    return false;
}
// Walk the player toward a point at a speed, one tick.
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
// A dry spot near the origin so the player stands on land.
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}

void streaming(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    World a(cfg,wildSpecies(s,L),wildGround(s),42), b(cfg,wildSpecies(s,L),wildGround(s),42);
    a.setPlayer(landing(a)); b.setPlayer(landing(b));
    steps(a,300); steps(b,300);
    const auto& st=a.stats();
    std::printf("  earth loaded: %lld regions, %lld herds (%lld hot), %lld animals, %lld agents, tick %.0f us\n",
        (long long)st.regions,(long long)st.herds,(long long)st.hotHerds,(long long)st.animals,(long long)st.agents,st.tickUs);
    CHECK(st.animals>1000);                    // thousands around the player
    CHECK(st.hotHerds>0 && st.agents<st.animals/3);   // most are warm formations
    CHECK(hashOf(a)==hashOf(b));               // the same seed gives the same animals
    World c(cfg,wildSpecies(s,L),wildGround(s),43);
    c.setPlayer(landing(c)); steps(c,300);
    CHECK(hashOf(c)!=hashOf(a));
    // Walk 3 km away and back: the regions unload and regenerate with the same herds.
    const auto home=a.player();
    const auto before=a.stats().animals;
    living::Player far=home; far.x+=3000;
    a.setPlayer(far); steps(a,200);
    CHECK(a.stats().unloaded>0);
    a.setPlayer(home); steps(a,300);
    const auto after=a.stats().animals;
    std::printf("  away and back: %lld -> %lld animals, %lld regions unloaded\n",(long long)before,(long long)after,(long long)a.stats().unloaded);
    CHECK(std::llabs(after-before)<=before/50+2);
}

std::vector<living::Species> noPredators(std::vector<living::Species> v) { v[1].present=false; return v; }

void flight(const Spec& s,const std::vector<eco::Genome>& L,bool crouch,float& fledAt) {
    living::Config cfg;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),7);
    w.setPlayer(landing(w));
    steps(w,200);
    living::Instance g{};
    CHECK(nearest(w,bodyplan::Niche::grazer,g,100));
    const auto id=g.id;
    fledAt=-1;
    for (int t=0;t<30*60 && fledAt<0;++t) {
        living::Instance cur{};
        if (!find(w,id,cur)) break;
        walk(w,cur.x,cur.z,crouch ? .8f : 1.4f,crouch);
        for (auto& e:w.takeEvents()) if (e.kind==living::EventKind::fled && fledAt<0) {
            living::Instance now{};
            if (find(w,id,now) && now.act==Act::flee) fledAt=std::hypot(now.x-w.player().x,now.z-w.player().z);
        }
    }
    // It runs: after 5 s it is farther from the stopped player.
    living::Instance a{}, b{};
    CHECK(find(w,id,a));
    for (int t=0;t<150;++t) walk(w,w.player().x,w.player().z,0);
    CHECK(find(w,id,b));
    if (0) std::printf("  flee check: %.1f -> %.1f m (act %s -> %s)\n",std::hypot(a.x-w.player().x,a.z-w.player().z),std::hypot(b.x-w.player().x,b.z-w.player().z),living::name(a.act),living::name(b.act));
    CHECK(std::hypot(b.x-w.player().x,b.z-w.player().z)>std::hypot(a.x-w.player().x,a.z-w.player().z));
}

void taming(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),9);
    w.setPlayer(landing(w));
    steps(w,200);
    const auto& r=w.species()[0].reaction;
    CHECK(r.tameTrust>0);
    living::Instance g{};
    CHECK(nearest(w,bodyplan::Niche::grazer,g,100));
    const auto id=g.id;
    // Creep up crouched, stop when it is alert, offer food when within reach; repeat.
    int fed=0, refused=0;
    bool tamed=false;
    for (int t=0;t<30*900 && !tamed;++t) {
        living::Instance cur{};
        if (!find(w,id,cur)) { // demoted or wandered off: follow its herd
            CHECK(nearest(w,bodyplan::Niche::grazer,cur,200));
        }
        const float d=std::hypot(cur.x-w.player().x,cur.z-w.player().z);
        const bool wary=cur.act==Act::alert || cur.act==Act::flee;
        // Close in crouched to about 12 m, then wait still and let it come; step in to feed.
        const bool waiting=d<12.f && cur.act!=Act::curious;
        walk(w,cur.x,cur.z,wary || waiting || cur.act==Act::curious ? 0.f : (d>2 ? .7f : 0.f),true);
        if (d<2.4f && t%30==0) w.command({living::CommandKind::feed});
        for (auto& e:w.takeEvents()) {
            fed+=e.kind==living::EventKind::fed;
            refused+=e.kind==living::EventKind::refused;
            tamed|=e.kind==living::EventKind::tamed;
        }
    }
    std::printf("  taming: fed %d, refused %d, tamed %d (trust needed %lld)\n",fed,refused,int(tamed),(long long)r.tameTrust);
    CHECK(tamed && fed>=1);   // habituation earns most of the trust, feeding the rest
    auto pets=w.companions();
    CHECK(pets.size()==1);
    // It follows the player 60 m.
    const float x0=w.player().x, z0=w.player().z;
    living::Player goal=w.player();
    float gx=x0+60, gz=z0;
    for (int t=0;t<30*90;++t) walk(w,gx,gz,1.2f);
    pets=w.companions();
    CHECK(std::hypot(pets[0].x-w.player().x,pets[0].z-w.player().z)<8);
    // Stay: it keeps its place while the player walks off.
    w.command({living::CommandKind::order,living::Order::stay});
    w.step();
    const float sx=w.companions()[0].x, sz=w.companions()[0].z;
    for (int t=0;t<30*30;++t) walk(w,x0,z0,1.2f);
    pets=w.companions();
    CHECK(std::hypot(pets[0].x-sx,pets[0].z-sz)<1.5f);
    (void)goal;
}

void hunting(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    cfg.regrowS=120;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),11);
    const auto home=landing(w);
    w.setPlayer(home);
    steps(w,300);
    const auto before=w.stats().animals;
    // Sprint at the nearest grazer and strike when in reach.
    int kills=0;
    for (int t=0;t<30*120 && kills==0;++t) {
        living::Instance g{};
        if (!nearest(w,bodyplan::Niche::grazer,g,150)) { w.step(); continue; }
        walk(w,g.x,g.z,9.f);     // a mounted or very fast player
        if (std::hypot(g.x-w.player().x,g.z-w.player().z)<2.f) w.command({living::CommandKind::strike});
        for (auto& e:w.takeEvents()) kills+=e.kind==living::EventKind::killed;
    }
    CHECK(kills==1 && w.stats().kills==1);
    // The kill stays in the region ledger while the player is away, and regrows after regrowS.
    living::Player far=home; far.x+=3000;
    w.setPlayer(far); steps(w,100);
    w.setPlayer(home); steps(w,300);
    const auto missing=w.stats().animals;
    steps(w,30*120);
    const auto regrown=w.stats().animals;
    std::printf("  hunting: %lld animals, %lld after the kill and a trip away, %lld after regrowth\n",(long long)before,(long long)missing,(long long)regrown);
    CHECK(missing==before-1 && regrown==before);
    // The kill is recorded against the herd's gene line; the species is warier now.
    CHECK(w.harvest(0).total==1 && husbandry::wariness(w.harvest(0))>1000);
}

// Two kept animals of opposite sex brought into the world raise a young one on command.
void breeding(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),17);
    w.setPlayer(landing(w));
    steps(w,60);
    auto m=husbandry::founder(0,L[0],1001,true), f=husbandry::founder(0,L[0],1002,true);
    m.female=false; f.female=true;
    const auto p=w.player();
    w.adopt(m,p.x+1,p.z);
    w.adopt(f,p.x-1,p.z);
    CHECK(w.companions().size()==2 && w.stock().animals().size()==2);
    w.command({living::CommandKind::breed});
    w.step();
    int born=0;
    for (auto& e:w.takeEvents()) born+=e.kind==living::EventKind::born;
    CHECK(born==1 && w.companions().size()==3 && w.stock().animals().size()==3);
    const auto& child=w.stock().animals().back();
    CHECK(child.mother==1002 && child.father==1001 && child.generation==1);
    // Parents rest before the next litter.
    w.command({living::CommandKind::breed});
    w.step();
    CHECK(w.companions().size()==3);
    std::printf("  breeding: young %llx, size gene %d (parents %d, %d), temper %d\n",(unsigned long long)child.id,
                child.genes[eco::size],m.genes[eco::size],f.genes[eco::size],child.temper);
}

void predators(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    World w(cfg,wildSpecies(s,L),wildGround(s),13);
    w.setPlayer(landing(w));
    steps(w,200);
    const auto& r=w.species()[1].reaction;
    if (r.attackMm<=0) { std::printf("  predators do not attack a player here\n"); return; }
    // Stand still near the nearest pack: they stalk and bite.
    living::Instance q{};
    bool found=false;
    for (int t=0;t<30*600 && !found;++t) {
        found=nearest(w,bodyplan::Niche::predator,q,400);
        if (!found) {   // walk out to find one
            walk(w,w.player().x+50,w.player().z,6.f);
        }
    }
    CHECK(found);
    for (int t=0;t<30*60 && std::hypot(q.x-w.player().x,q.z-w.player().z)>float(r.stalkMm)*.0008f;++t) {
        walk(w,q.x,q.z,3.f);
        living::Instance cur{};
        if (find(w,q.id,cur)) q=cur;
    }
    int stalked=0, bites=0;
    for (int t=0;t<30*60;++t) {
        walk(w,w.player().x,w.player().z,0);
        for (auto& a:w.agents()) stalked+=a.act==Act::stalk || a.act==Act::attack;
        for (auto& e:w.takeEvents()) bites+=e.kind==living::EventKind::bitten;
    }
    std::printf("  predators: stalk/attack ticks %d, bites %d, player health %.0f\n",stalked,bites,w.player().health);
    CHECK(stalked>0 && bites>0 && w.player().health<1000);
    // Spectating (inactive player): predators hunt grazers and some prey is taken.
    auto p=w.player(); p.active=false; p.health=1000; w.setPlayer(p);
    steps(w,30*240);
    std::printf("  predators: %lld grazers preyed in 4 min\n",(long long)w.stats().preyed);
    CHECK(w.stats().preyed>0);
}

void lod(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    World w(cfg,wildSpecies(s,L),wildGround(s),5);
    w.setPlayer(landing(w));
    steps(w,300);
    living::View v;
    v.x=w.player().x; v.y=w.player().y+2; v.z=w.player().z;
    std::vector<living::Instance> out;
    w.collect(v,out);
    const auto& st=w.stats();
    std::printf("  lod: drawn %lld (L0 %lld, L1 %lld, L2 %lld, L3 %lld), collect %.0f us\n",(long long)st.drawn,
        (long long)st.lod[0],(long long)st.lod[1],(long long)st.lod[2],(long long)st.lod[3],st.collectUs);
    CHECK(st.lod[2]+st.lod[3]>st.lod[0]);
    for (auto& i:out) {
        if (i.species!=0) continue;   // grazers: about 1.5 m tall
        const float d=std::hypot(i.x-v.x,i.z-v.z);
        if (i.lod==0) CHECK(d<60);
        if (i.lod==3) CHECK(d>80);
        if (i.lod==1) CHECK(d>5 && d<40);
    }
}

// The game frame's 1 m height cache (Wild.h): exact on whole metres (negative ones and block borders
// included), close to the terrain between them, and still right after it starts over at its block cap.
void groundCache(const Spec& s) {
    const auto exact=wildGround(s);
    for (std::size_t cap:{std::size_t(2048),std::size_t(2)}) {
        const auto cached=cachedGround(exact,cap);
        const auto copy=cached;
        double worst=0;
        for (int z=-70;z<=70;z+=7) for (int x=-70;x<=70;x+=3) {
            CHECK(cached.height(float(x),float(z))==exact.height(float(x),float(z)));
            CHECK(copy.height(float(x)+.5f,float(z))==cached.height(float(x)+.5f,float(z)));
            const float fx=float(x)+.37f, fz=float(z)+.81f;
            worst=std::max(worst,double(std::fabs(cached.height(fx,fz)-exact.height(fx,fz))));
        }
        CHECK(cached.sea==exact.sea);
        if (cap>2) std::printf("  ground cache: exact on whole metres, worst %.3f m between them\n",worst);
        CHECK(worst<.25);
    }
}

double budget(const Spec& s,const std::vector<eco::Genome>& L,I density,I& animals,double& collect) {
    living::Config cfg;
    World w(cfg,wildSpecies(s,L,density),wildGround(s),3);
    w.setPlayer(landing(w));
    steps(w,300);
    double sum=0, csum=0;
    std::vector<living::Instance> out;
    living::View v; v.x=w.player().x; v.y=w.player().y+2; v.z=w.player().z;
    for (int t=0;t<300;++t) {
        auto p=w.player(); p.vx=2; p.x+=2*World::kDt; p.y=w.height(p.x,p.z); w.setPlayer(p);
        w.step(); sum+=w.stats().tickUs;
        v.x=p.x; v.z=p.z;
        w.collect(v,out); csum+=w.stats().collectUs;
    }
    animals=w.stats().animals;
    collect=csum/300;
    if (std::getenv("GENESIS_LIVING_BENCH")) std::printf("    herds %lld hot %lld agents %lld drawn %lld\n",(long long)w.stats().herds,(long long)w.stats().hotHerds,(long long)w.stats().agents,(long long)w.stats().drawn);
    return sum/300;
}
// Crowd step (src/LivingCrowd.h): a synthetic batch whose result is written to the parity file, the
// integer rules (separation, graze, the alarm wave), and the step inside the living world.
living::crowd::Batch syntheticCrowd(int herds,int size) {
    living::crowd::Batch b;
    for (int h=0;h<herds;++h) {
        living::crowd::Herd ch;
        ch.base=std::int32_t(b.members.size()); ch.count=size;
        ch.spacing=1500+h*100; ch.cruise=1200+h*50; ch.sprint=9000; ch.graze=900; ch.seed=1234+h*77; ch.period=150+h;
        b.herds.push_back(ch);
        for (int m=0;m<size;++m) {
            const std::int32_t sx=(m%6-3)*1700+h*13, sz=(m/6-2)*1700-h*7;
            b.members.push_back({sx,sz,h,m});
            living::crowd::State st; st.px=sx+(m*37%500)-250; st.pz=sz+(m*53%500)-250;
            if (m==1) { st.px=b.state.back().px; st.pz=b.state.back().pz; }   // two members on one spot
            b.state.push_back(st);
        }
    }
    return b;
}

std::string crowdChecks(const Spec& s,const std::vector<eco::Genome>& L) {
    namespace cr=living::crowd;
    // Integer step, many ticks, an alarm halfway: the hash goes to the parity file.
    auto b=syntheticCrowd(5,24);
    std::vector<cr::State> next;
    for (std::uint32_t t=0;t<600;++t) {
        b.tick=t;
        if (t==300) for (auto& h:b.herds) { h.alarmX=7000; h.alarmZ=-2000; h.alarmTick=300; }
        cr::step(b,next);
        b.state.swap(next);
    }
    char line[160];
    std::snprintf(line,sizeof line,"# crowd\nsynthetic 5x24 600 ticks hash=%016llx\n",(unsigned long long)cr::hashOf(b.state));
    // Separation: the two members that started on one spot are apart; grazing keeps members near their slots.
    {
        auto c=syntheticCrowd(1,24);
        for (std::uint32_t t=0;t<200;++t) { c.tick=t; cr::step(c,next); c.state.swap(next); }
        const auto& a=c.state[0]; const auto& d=c.state[1];
        CHECK(std::hypot(double(a.px-d.px),double(a.pz-d.pz))>400);
        double worst=0, moved=0;
        for (std::size_t i=0;i<c.members.size();++i) {
            const double off=std::hypot(double(c.state[i].px-c.members[i].sx),double(c.state[i].pz-c.members[i].sz));
            worst=std::max(worst,off);
            moved+=off;
        }
        CHECK(worst<4000 && moved/double(c.members.size())>100);
        std::printf("  crowd: grazing members %.0f mm from their slots on average, at most %.0f mm\n",moved/double(c.members.size()),worst);
    }
    // The alarm wave: members nearest the threat bolt first, the far side waits.
    {
        auto c=syntheticCrowd(1,24);
        for (std::uint32_t t=0;t<100;++t) { c.tick=t; cr::step(c,next); c.state.swap(next); }
        c.herds[0].alarmX=8000; c.herds[0].alarmZ=0; c.herds[0].alarmTick=100;   // flee toward +x, threat at -x
        int back=-1, front=-1;
        for (std::size_t i=0;i<c.members.size();++i) {
            if (back<0 || c.state[i].px<c.state[std::size_t(back)].px) back=int(i);
            if (front<0 || c.state[i].px>c.state[std::size_t(front)].px) front=int(i);
        }
        int bolted=-1, waited=-1;
        for (std::uint32_t t=100;t<400;++t) {
            c.tick=t; cr::step(c,next); c.state.swap(next);
            // In the path point's frame a member that still stands drifts back at the flee speed;
            // one that bolted runs forward again.
            if (bolted<0 && c.state[std::size_t(back)].vx>0) bolted=int(t);
            if (waited<0 && c.state[std::size_t(front)].vx>0 && t>110) waited=int(t);
        }
        CHECK(bolted>0 && waited>0 && bolted<waited);
        std::printf("  crowd alarm: rear member bolts at tick +%d, front member at +%d\n",bolted-100,waited-100);
    }
    // In the world: same seed, same crowd; members leave their slots; time per tick.
    {
        auto prof=quality::profile(quality::Tier::high);
        World a(quality::config(prof.sim),wildSpecies(s,L),wildGround(s),11), c(quality::config(prof.sim),wildSpecies(s,L),wildGround(s),11);
        a.setPlayer(landing(a)); c.setPlayer(landing(c));
        steps(a,400); steps(c,400);
        CHECK(a.stats().crowdMembers>100 && hashOf(a)==hashOf(c));
        // A solver that returns the CPU answer is used, one that fails falls back to the CPU: same world.
        World g(quality::config(prof.sim),wildSpecies(s,L),wildGround(s),11);
        g.setPlayer(landing(g));
        int calls=0;
        g.setCrowdSolver([&](const cr::Batch& bb,std::vector<cr::State>& out) { ++calls; if (calls%3==0) return false; cr::step(bb,out); return true; });
        steps(g,400);
        CHECK(calls>300 && hashOf(g)==hashOf(a));
        std::printf("  crowd world: %lld herds, %lld members moving on their own, crowd step %.0f us\n",
            (long long)a.stats().crowdHerds,(long long)a.stats().crowdMembers,a.stats().crowdUs);
        // A kill panics its herd and the crowd herds around it.
        World k(quality::config(prof.sim),wildSpecies(s,L,3000),wildGround(s),11);
        k.setPlayer(landing(k));
        steps(k,300);
        living::Instance prey;
        I alarms=0;
        if (nearest(k,bodyplan::Niche::grazer,prey,60)) {
            for (int i=0;i<600 && alarms==0;++i) {
                walk(k,prey.x,prey.z,2.5f);
                living::Command cmd; cmd.kind=living::CommandKind::strike; cmd.reachM=4; k.command(cmd);
                alarms+=k.stats().crowdAlarms;
                if (!find(k,prey.id,prey)) nearest(k,bodyplan::Niche::grazer,prey,60);
            }
        }
        std::printf("  crowd alarm in the world: %lld crowd herds alarmed by a kill\n",(long long)k.stats().crowdAlarms);
        CHECK(k.stats().crowdAlarms>0);
    }
    for (int r=0;r<3;++r) {
        living::crowd::Batch big=syntheticCrowd(1000,24);
        const auto t0=std::chrono::steady_clock::now();
        cr::step(big,next);
        const double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();
        if (r==2) std::printf("  crowd step on the CPU: 24000 members in %.0f us\n",us);
    }
    return line;
}

// Mesh residency (src/Residency.h): load order, budget, eviction, idle unload, failures.
void residencyChecks() {
    using namespace genesis::residency;
    Config c; c.budgetBytes=3; c.loadsPerFrame=1; c.idleFrames=10; c.minPx=10;
    Residency r(c);
    for (std::size_t i=0;i<5;++i) r.setBytes(i,1);
    auto frame=[&](std::initializer_list<std::pair<std::size_t,float>> w) {
        for (auto [id,px]:w) r.want(id,px);
        auto p=r.frame();
        for (auto id:p.load) r.loaded(id,id!=4);   // asset 4 fails to load
        return p;
    };
    // Largest on screen first, one per frame, within the budget of three.
    auto p=frame({{0,20},{1,80},{2,50},{3,30},{4,5}});
    CHECK(p.load.size()==1 && p.load[0]==1);
    p=frame({{0,20},{1,80},{2,50},{3,30}});
    CHECK(p.load.size()==1 && p.load[0]==2);
    p=frame({{0,20},{1,80},{2,50},{3,30}});
    CHECK(p.load.size()==1 && p.load[0]==3);
    // Full: the smallest wanted (0 at 20 px) waits, nothing is evicted for it.
    p=frame({{0,20},{1,80},{2,50},{3,30}});
    CHECK(p.load.empty() && p.evict.empty() && r.stats().resident==3 && r.stats().waiting==1);
    // A larger newcomer pushes out the smallest wanted body.
    p=frame({{0,90},{1,80},{2,50},{3,30}});
    CHECK(p.load.size()==1 && p.load[0]==0 && p.evict.size()==1 && p.evict[0]==3);
    // Bodies nobody wants leave after idleFrames; wanted ones stay.
    for (int i=0;i<12;++i) frame({{0,90}});
    CHECK(r.state(0)==State::resident && r.state(1)==State::absent && r.state(2)==State::absent && r.stats().bytes==1);
    // Too small to want: stand-ins only. A failed load is not retried.
    p=frame({{3,4}});
    CHECK(p.load.empty());
    r.setBytes(4,1);
    frame({{4,50}});
    CHECK(r.state(4)==State::failed);
    p=frame({{4,50}});
    CHECK(p.load.empty());
    std::printf("  residency: load by screen size, budget 3 of 5, eviction and idle unload ok\n");
}

// Quality profiles (src/Quality.h): tiers order the work, pick() reads the device, the agent cap and
// the draw cap hold, the governor steps the look down and up, and the simulation ignores the look.
std::string qualityTable() {
    std::string out="# quality\n";
    char line[400];
    for (int t=0;t<5;++t) {
        const auto p=quality::profile(quality::Tier(t));
        std::snprintf(line,sizeof line,"%s load=%d hot=%d agents=%d density=%lld lod=%d/%d/%d/%d drawn=%d skinned=%d terrain=%d trees=%d shadows=%d post=%d\n",
            quality::name(p.tier),int(p.sim.loadM),int(p.sim.hotM),p.sim.maxAgents,(long long)p.sim.densityPermille,
            int(p.look.lodPx[0]),int(p.look.lodPx[1]),int(p.look.lodPx[2]),int(p.look.lodPx[3]*10),p.look.maxDrawn,p.look.maxSkinned,
            int(p.look.terrainM),int(p.look.treeM),p.look.shadows,int(p.look.post));
        out+=line;
    }
    return out;
}

void qualities(const Spec& s,const std::vector<eco::Genome>& L) {
    using quality::Tier;
    // Tiers are ordered: each one simulates and draws no more than the next.
    for (int t=0;t<4;++t) {
        const auto a=quality::profile(Tier(t)), b=quality::profile(Tier(t+1));
        CHECK(a.sim.loadM<b.sim.loadM && a.sim.hotM<b.sim.hotM && a.sim.maxAgents<b.sim.maxAgents && a.sim.densityPermille<b.sim.densityPermille);
        CHECK(a.look.lodPx[0]>b.look.lodPx[0] && a.look.maxDrawn<b.look.maxDrawn && a.look.terrainM<b.look.terrainM && a.look.shadows<=b.look.shadows);
    }
    // Device -> tier.
    quality::Device d;
    CHECK(quality::pick(d)==Tier::high);
    d.gpu="Mali-G52"; d.weakGpu=true; d.mobileGpu=true; CHECK(quality::pick(d)==Tier::mobile);
    d={}; d.gpu="Adreno (TM) 740"; d.mobileGpu=true; d.cores=8; d.memoryMb=12000; CHECK(quality::pick(d)==Tier::medium);
    d.memoryMb=4000; CHECK(quality::pick(d)==Tier::low);
    d={}; d.gpu="llvmpipe (LLVM 17.0.6, 256 bits)"; d.cores=16; CHECK(quality::pick(d)==Tier::low);
    d={}; d.gpu="Intel(R) UHD Graphics 620"; d.cores=8; d.memoryMb=16000; CHECK(quality::pick(d)==Tier::medium);
    d={}; d.gpu="Apple M2"; d.cores=8; d.memoryMb=16000; CHECK(quality::pick(d)==Tier::high);
    d={}; d.gpu="Apple M3 Max"; d.cores=16; d.memoryMb=64000; CHECK(quality::pick(d)==Tier::ultra);
    d={}; d.gpu="NVIDIA GeForce RTX 4080"; d.cores=4; d.memoryMb=32000; CHECK(quality::pick(d)==Tier::medium);
    // Phone GPUs draw the mobile meadow whatever the tier; desktops keep the tier's.
    {
        quality::Device phone; phone.gpu="Adreno (TM) 610"; phone.mobileGpu=true;
        const auto m=quality::profile(Tier::mobile).look;
        for (int t=0;t<5;++t) {
            const auto onPhone=quality::profile(Tier(t),phone).look, onDesk=quality::profile(Tier(t),quality::Device{}).look;
            CHECK(onPhone.grassBlades<=m.grassBlades && onPhone.grassSegments<=m.grassSegments);
            CHECK(onDesk.grassBlades==quality::profile(Tier(t)).look.grassBlades && onDesk.grassSegments==quality::profile(Tier(t)).look.grassSegments);
        }
        CHECK(quality::profile(Tier::high).look.grassBlades==3072 && quality::profile(Tier::high).look.grassSegments==3);
        // Only an entry-level phone GPU starts below the device's resolution.
        quality::Device weak=phone; weak.weakGpu=true;
        CHECK(quality::profile(Tier::mobile,weak).look.renderScale==.75f);
        CHECK(quality::profile(Tier::mobile,phone).look.renderScale==1 && quality::profile(Tier::high,quality::Device{}).look.renderScale==1);
    }
    // Every tier runs the Earth world within its caps; lower tiers carry fewer animals and agents.
    I prevAnimals=0;
    for (int t=0;t<5;++t) {
        const auto p=quality::profile(Tier(t));
        World w(quality::config(p.sim),wildSpecies(s,L,p.sim.densityPermille),wildGround(s),5);
        w.setPlayer(landing(w));
        steps(w,240);
        double tick=0;
        for (int i=0;i<60;++i) { w.step(); tick+=w.stats().tickUs; }
        living::View v; v.x=w.player().x; v.y=w.player().y+2; v.z=w.player().z;
        quality::apply(p.look,v);
        std::vector<living::Instance> out;
        w.collect(v,out);
        const auto& st=w.stats();
        std::printf("  quality %-6s %6lld animals, %4lld agents (cap %d), drawn %5lld (cap %d), tick %.0f us, collect %.0f us\n",quality::name(p.tier),
            (long long)st.animals,(long long)st.agents,p.sim.maxAgents,(long long)st.drawn,p.look.maxDrawn,tick/60,st.collectUs);
        CHECK(st.agents<=p.sim.maxAgents && st.drawn<=p.look.maxDrawn);
        CHECK(st.animals>prevAnimals);
        prevAnimals=st.animals;
    }
    // A tight agent cap: the nearest herds still become agents, the rest stay formations.
    {
        living::Config c; c.maxAgents=60;
        World w(c,wildSpecies(s,L,3000),wildGround(s),5);
        w.setPlayer(landing(w));
        steps(w,240);
        CHECK(w.stats().agents<=60 && w.stats().agents>0 && w.stats().hotHerds>0);
    }
    // The draw cap keeps the animals largest on screen: nearer ones survive a tight cap.
    {
        World w(living::Config{},wildSpecies(s,L,3000),wildGround(s),5);
        w.setPlayer(landing(w));
        steps(w,240);
        living::View v; v.x=w.player().x; v.y=w.player().y+2; v.z=w.player().z;
        std::vector<living::Instance> all, few;
        w.collect(v,all);
        v.maxDrawn=200;
        w.collect(v,few);
        CHECK(int(few.size())==200 && all.size()>few.size());
        // Projected size ~ height / distance: every kept animal is at least as large as every dropped one.
        auto size=[&](const living::Instance& i) {
            const float dx=i.x-v.x, dy=i.y-v.y, dz=i.z-v.z;
            return float(w.species()[i.species].heightMm)*.001f*i.scale/(std::sqrt(dx*dx+dy*dy+dz*dz)+1e-3f);
        };
        std::set<std::uint64_t> kept; float minKept=1e9f;
        for (const auto& i:few) { kept.insert(i.id); minKept=std::min(minKept,size(i)); }
        float maxDropped=0;
        for (const auto& i:all) if (!kept.count(i.id)) maxDropped=std::max(maxDropped,size(i));
        CHECK(maxDropped<=minKept*1.001f);
        I lodSum=0; for (auto n:w.stats().lod) lodSum+=n;
        CHECK(lodSum==200);
    }
    // The governor: sustained slow frames step the look down, fast frames bring it back; Sim untouched.
    quality::Governor g(quality::profile(Tier::high).look);
    for (int i=0;i<200;++i) g.frame(30);
    CHECK(g.level()>=2);
    const int slowLevel=g.level();
    const auto low=g.look();
    CHECK(low.lodPx[0]>140 && low.maxDrawn<20000 && low.treeM<320 && low.shadows==2);
    for (int i=0;i<2000;++i) g.frame(5);
    CHECK(g.level()==0 && g.look().maxDrawn==20000);
    // Triangles over the profile's cap step the look down even when frames are fast (vsync hides the
    // GPU), and it comes back only when there is room for a quarter more.
    {
        const auto mob=quality::profile(Tier::mobile).look;
        CHECK(mob.maxTriangles>0 && mob.maxTriangles<quality::profile(Tier::low).look.maxTriangles &&
              quality::profile(Tier::high).look.maxTriangles<quality::profile(Tier::ultra).look.maxTriangles);
        quality::Governor t(mob);
        for (int i=0;i<200;++i) t.frame(10,mob.maxTriangles*2);
        CHECK(t.level()>=1);
        const int heavy=t.level();
        for (int i=0;i<2000;++i) t.frame(10,mob.maxTriangles*9/10);
        CHECK(t.level()==heavy);   // 90 % of the cap: no room to step up
        for (int i=0;i<2000;++i) t.frame(10,mob.maxTriangles/2);
        CHECK(t.level()==0);
        // A hot phone: serious holds two levels down, critical the bottom, nominal releases it.
        CHECK(t.thermal(2) && t.level()==2 && t.look().treeM<mob.treeM);
        CHECK(t.thermal(3) && t.level()==quality::Governor::kLevels);
        for (int i=0;i<2000;++i) t.frame(5,0);
        CHECK(t.level()==quality::Governor::kLevels);
        CHECK(t.thermal(0) && t.level()==0);
    }
    // The frame report: percentiles past the warm-up, hitches over twice the budget.
    {
        report::FrameReport r;
        r.warmup=10;
        for (int i=0;i<110;++i) { report::Frame f; f.cpuMs=i<10 ? 500 : double(i-10); f.intervalMs=i==60 ? 100 : 33; f.triangles=1000; r.add(f); }
        r.set("tier","mobile");
        const auto j=r.json(33.3);
        CHECK(report::FrameReport::percentile({1,2,3,4,5},.5)==3 && report::FrameReport::percentile({0,10},.95)==9.5);
        CHECK(j.find("\"measuredFrames\": 100")!=std::string::npos && j.find("\"hitches\": 1,")!=std::string::npos);
        CHECK(j.find("\"max\": 99}")!=std::string::npos && j.find("\"tier\": \"mobile\"")!=std::string::npos);
    }
    // Same seed and inputs, different look: the simulation does not change.
    {
        World a(living::Config{},wildSpecies(s,L),wildGround(s),9), b(living::Config{},wildSpecies(s,L),wildGround(s),9);
        a.setPlayer(landing(a)); b.setPlayer(landing(b));
        std::vector<living::Instance> scratch;
        for (int i=0;i<300;++i) {
            a.step(); b.step();
            living::View v; v.x=a.player().x; v.z=a.player().z; v.maxDrawn=i%2 ? 50 : 0; v.lodPx={300,100,30,8};
            b.collect(v,scratch);
        }
        CHECK(hashOf(a)==hashOf(b));
    }
    std::printf("  quality: governor level after slow frames %d, look lod0 %.0f px, drawn cap %d\n",slowLevel,low.lodPx[0],low.maxDrawn);
}

// Riding and packs: a grazer bred to the top of its size gene carries a light rider on Earth,
// a wild-sized one refuses; loads past the limit are refused; the ridden animal moves with the player.
void riding(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    cfg.gravityMg=s.gravityMilliG;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),19);
    auto p=landing(w);
    p.massKg=60;
    w.setPlayer(p);
    steps(w,30);
    auto small=husbandry::founder(0,L[0],2001,true);
    auto big=husbandry::founder(0,L[0],2002,true);
    big.genes[eco::size]=255;
    auto count=[&](living::EventKind k) { int n=0; for (auto& e:w.takeEvents()) n+=e.kind==k; return n; };
    w.adopt(small,p.x+1,p.z);
    w.command({living::CommandKind::ride});
    w.step();
    CHECK(count(living::EventKind::refused)==1 && w.riding()==0);
    w.adopt(big,p.x+.5f,p.z);
    w.command({living::CommandKind::ride});
    w.step();
    CHECK(count(living::EventKind::mounted)==1 && w.riding()==big.id);
    mount::Capacity c{};
    CHECK(w.capacity(big.id,c) && c.rideable && c.gallopMmS>0);
    const float top=w.rideSpeed();
    // Ride 40 m at the mount's top speed: it stays under the player.
    for (int t=0;t<30*60 && std::hypot(w.player().x-p.x,w.player().z-p.z)<40;++t) walk(w,p.x+50,p.z,top);
    living::Instance m{};
    bool found=false;
    for (auto& a:w.companions()) if (a.id==big.id) { m.x=a.x; m.z=a.z; found=true; }
    CHECK(found && std::hypot(m.x-w.player().x,m.z-w.player().z)<.01f);
    // 60 kg rider plus 60 kg pack is past its short-term limit; 20 kg is not.
    living::Command pack{living::CommandKind::pack};
    pack.reachM=1; pack.massKg=60;
    w.command(pack); w.step();
    CHECK(count(living::EventKind::refused)==1 && w.packKg(big.id)==0);
    pack.massKg=20;
    w.command(pack); w.step();
    CHECK(count(living::EventKind::packed)==1 && w.packKg(big.id)==20);
    CHECK(w.rideSpeed()<top);
    std::printf("  riding: bred grazer %.0f kg carries %.0f kg, top %.1f m/s with the rider, %.1f m/s with a 20 kg pack too\n",
                c.massMg*1e-6,c.comfortMg*1e-6,top,w.rideSpeed());
    w.command({living::CommandKind::dismount}); w.step();
    CHECK(count(living::EventKind::dismounted)==1 && w.riding()==0);
}

// Two players, each with own companions: orders, breeding and riding act on the player's own
// animals only; one player cannot mount the other's; both ride at once; dropping a player hands
// its animals to player 0.
void owners(const Spec& s,const std::vector<eco::Genome>& L) {
    living::Config cfg;
    cfg.gravityMg=s.gravityMilliG;
    World w(cfg,noPredators(wildSpecies(s,L)),wildGround(s),23);
    auto p0=landing(w);
    p0.massKg=60;
    w.setPlayers(2);
    auto p1=p0; p1.x+=30;
    w.setPlayer(0,p0); w.setPlayer(1,p1);
    steps(w,30);
    auto mount0=husbandry::founder(0,L[0],3001,true), mount1=husbandry::founder(0,L[0],3002,true);
    mount0.genes[eco::size]=mount1.genes[eco::size]=255;
    auto m=husbandry::founder(0,L[0],3003,true), f=husbandry::founder(0,L[0],3004,true);
    m.female=false; f.female=true;
    w.adopt(mount0,p0.x+.5f,p0.z,0);
    w.adopt(mount1,p1.x+.5f,p1.z,1);
    w.adopt(m,p1.x+1,p1.z+1,1);
    w.adopt(f,p0.x-1,p0.z,0);   // player 0's: no pair with player 1's male
    auto events=[&](living::EventKind k) { int n=0; for (auto& e:w.takeEvents()) n+=e.kind==k; return n; };
    auto ownerOf=[&](std::uint64_t id) { for (auto& c:w.companions()) if (c.id==id) return c.owner; return -9; };
    CHECK(ownerOf(mount0.id)==0 && ownerOf(mount1.id)==1 && ownerOf(m.id)==1);
    // Player 1 orders stay: only its two animals obey.
    living::Command stay{living::CommandKind::order}; stay.order=living::Order::stay; stay.player=1;
    w.command(stay); w.step();
    CHECK(events(living::EventKind::ordered)==2);
    for (auto& c:w.companions()) CHECK((c.order==living::Order::stay)==(c.owner==1));
    living::Command go{living::CommandKind::order}; go.order=living::Order::follow; go.player=1;
    w.command(go); w.step(); events(living::EventKind::ordered);
    // Mixed-owner pair does not breed.
    living::Command breed{living::CommandKind::breed}; breed.reachM=60; breed.player=1;
    w.command(breed); breed.player=0; w.command(breed); w.step();
    CHECK(events(living::EventKind::born)==0);
    // Player 0 standing next to player 1's mount cannot take it: only its own (far) mount counts.
    auto near1=p0; near1.x=p1.x+.4f; near1.z=p1.z;
    w.setPlayer(0,near1);
    w.command({living::CommandKind::ride}); w.step();
    CHECK(w.riding(0)==0 && w.riding(1)==0);
    w.setPlayer(0,p0);
    for (int i=0;i<60;++i) w.step();   // companions catch up with their owners
    // Both mount their own at once.
    living::Command ride1{living::CommandKind::ride}; ride1.player=1;
    w.command({living::CommandKind::ride}); w.command(ride1); w.step();
    CHECK(events(living::EventKind::mounted)==2 && w.riding(0)==mount0.id && w.riding(1)==mount1.id);
    CHECK(w.rideSpeed(0)>0 && w.rideSpeed(1)>0);
    for (auto& c:w.companions()) if (c.id==mount1.id) CHECK(c.rider==1 && std::hypot(c.x-w.player(1).x,c.z-w.player(1).z)<.01f);
    // A snapshot with riders, owners and stock restores into a fresh world and steps the same.
    {
        World b(cfg,noPredators(wildSpecies(s,L)),wildGround(s),23);
        const auto bytes=w.snapshot();
        CHECK(b.restore(bytes) && b.digest()==w.digest() && b.snapshot()==bytes);
        CHECK(b.riding(1)==mount1.id && b.companions().size()==w.companions().size() && b.stock().animals().size()==w.stock().animals().size());
        for (int i=0;i<120;++i) { w.step(); b.step(); }
        CHECK(b.digest()==w.digest());
        CHECK(!b.restore(snap::Bytes(bytes.begin(),bytes.begin()+std::ptrdiff_t(bytes.size()/3))));
    }
    // Player 1 leaves: its animals pass to player 0, its mount is free.
    w.setPlayers(1);
    CHECK(ownerOf(mount1.id)==0 && ownerOf(m.id)==0 && w.riding(0)==mount0.id);
    for (auto& c:w.companions()) if (c.id==mount1.id) CHECK(c.rider==-1);
    std::printf("  owners: 2 players, 4 companions, own orders/rides only, handover on leave\n");
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string table;
        for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            const auto s=spec(preset);
            table+=std::string("# ")+preset+"\n"+living::describe(wildSpecies(s,{}));
        }
        table+=qualityTable();
        std::cout<<table;
        if (argc>1) std::ofstream(argv[1])<<table;
        const auto earth=spec("earth");
        const auto L=lines(earth);
        CHECK(!L.empty());
        // Reactions follow the plan: a deer flees earlier than a crow, a beetle barely notices.
        const auto sp=wildSpecies(earth,L);
        CHECK(sp[0].reaction.flightMm>sp[2].reaction.flightMm && sp[2].reaction.flightMm>sp[3].reaction.flightMm);
        CHECK(sp[0].reaction.tameTrust>0 && sp[1].reaction.tameTrust>sp[0].reaction.tameTrust && sp[3].reaction.tameTrust==0);
        CHECK(sp[0].perKm2>sp[1].perKm2);
        streaming(earth,L);
        float walked=0, crept=0;
        flight(earth,L,false,walked);
        flight(earth,L,true,crept);
        std::printf("  flight: walking player %.1f m, crouching %.1f m (flight distance %.1f m)\n",walked,crept,sp[0].reaction.flightMm*.001);
        CHECK(walked>0 && crept>0 && crept<walked);
        taming(earth,L);
        hunting(earth,L);
        breeding(earth,L);
        riding(earth,L);
        owners(earth,L);
        predators(earth,L);
        lod(earth,L);
        qualities(earth,L);
        residencyChecks();
        const std::string crowdLine=crowdChecks(earth,L);
        if (argc>1) std::ofstream(argv[1],std::ios::app)<<crowdLine;
        groundCache(earth);
        I n=0; double c=0;
        const double base=budget(earth,L,1000,n,c);
        std::printf("  budget: %lld animals, tick %.0f us, collect %.0f us\n",(long long)n,base,c);
        CHECK(base<4000 && c<4000);
        const double dense=budget(earth,L,5000,n,c);
        std::printf("  budget x5 density: %lld animals, tick %.0f us, collect %.0f us\n",(long long)n,dense,c);
        CHECK(n>5000);
        if (std::getenv("GENESIS_LIVING_BENCH")) for (I k:{20000,50000}) {
            const double t=budget(earth,L,k,n,c);
            std::printf("  bench x%lld density: %lld animals, tick %.0f us, collect %.0f us\n",(long long)(k/1000),(long long)n,t,c);
        }
        std::cout<<"living ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"living: "<<e.what()<<"\n";
        return 1;
    }
}
