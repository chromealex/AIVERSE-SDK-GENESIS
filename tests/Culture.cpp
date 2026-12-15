// Culture of the planet's people (src/Culture.h on Settlement.h), headless, both numeric modes:
// the ladder of techniques on Earth and what other planets allow, workshops, kilns and forges, a
// fed village trading with a hungry one (food, knowledge, a road, a market), two crowded villages
// that quarrel, go to war, raid and burn, and make peace or pay tribute, and a full realm with
// three villages over six game years whose digest (with a snapshot round trip) matches across modes.
#include "Wild.h"
#include "Realm.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::scene;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
using I=std::int64_t;
using culture::Tech;
using culture::Work;
using culture::EventKind;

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

// A flat dry land; the cells are rich except where `poor` says.
struct Land {
    std::function<bool(I,I)> poor=[](I,I){ return false; };
    std::function<bool(I,I)> lake=[](I,I){ return false; };
    settlement::Context context() const {
        settlement::Context c;
        c.heightMm=[this](I x,I z){ return lake(x,z) ? I(-4000) : I(20000); };
        c.waterMm=0;
        c.cell=[this](I x,I z){ ecology::Cell k; if (poor(x,z)) { k.v=ecology::kV0/10; k.g=ecology::kOne/10; } return k; };
        c.dryness=200; c.temperatureMilliC=15000; c.month=3;
        return c;
    }
};

struct People {
    settlement::Settlements folk;
    culture::Culture lore;
    std::vector<culture::Event> events;
    int seen[3]={};                   // travellers seen on the way (trader, cart, warband), sampled 5 s into every step
    People(const sapience::Mind& m,const bodyplan::Environment& e,std::uint64_t seed) {
        settlement::Config cfg; cfg.maxVillages=2; cfg.splitPeople=100000;
        folk=settlement::Settlements(m,e,cfg,seed);
        lore=culture::Culture(m,e,cfg,{},seed^7);
    }
    void run(settlement::Context c,I fromMs,I toMs) {
        c.imports=[this](const settlement::Village& v){ return lore.imports(v); };
        for (I t=fromMs+36000;t<=toMs;t+=36000) {
            folk.advance(t,c);
            lore.advance(folk,c,t);
            for (const auto& e:lore.takeEvents()) events.push_back(e);
            std::vector<culture::Traveller> walkers;
            lore.travellers(folk,t+5000,64,walkers);
            for (const auto& w:walkers) ++seen[int(w.kind)];
        }
    }
    int count(EventKind k) const { int n=0; for (const auto& e:events) n+=e.kind==k; return n; }
};
const I year=3600000;

// ---------------------------------------------------------------- techniques
void ladder(const Spec& s,std::string& out) {
    const auto mind=settlement::awaken(s.plans,s.environment,61,sapience::Minds::always,sapience::Stage::fireKeeper);
    CHECK(mind.present);
    People p(mind,s.environment,61);
    Land land;
    p.folk.found(land.context(),0,0,100000,0);
    p.run(land.context(),0,12*year);
    std::string order;
    for (const auto& e:p.events) if (e.kind==EventKind::invented) order+=std::string(" ")+culture::name(Tech(e.value));
    std::printf("  earth techniques:%s\n%s",order.c_str(),p.lore.describe(p.folk).c_str());
    const auto& f=p.lore.folk()[0];
    for (Tech t:{Tech::knapping,Tech::hafting,Tech::weaving,Tech::ranged,Tech::pottery,Tech::masonry,Tech::metal}) CHECK(f.knows(t));
    CHECK(f.count(Work::workshop)==1 && f.count(Work::kiln)==1 && f.count(Work::forge)==1);
    CHECK(p.lore.hutMaterial(0)==sapience::Material::stone);
    CHECK(p.lore.weapons(0)>=1800);
    CHECK(p.lore.imports(p.folk.villages()[0])>0);
    out+="ladder earth"+order+"\n";
}

void planets(std::string& out) {
    struct Case { const char* name; const char* preset; int variant; };
    // Presets, then Earth's people under changed skies: thin oxygen (no fire hot enough for kilns),
    // heavy gravity (no carts), a frozen world (no clay: ice blocks for walls).
    for (const Case k:{Case{"earth","earth",0},Case{"superEarth","superEarth",0},Case{"ocean","ocean",0},Case{"redStar","redStar",0},
                       Case{"locked","locked",0},Case{"alteredAir","alteredAir",0},Case{"thinO2","earth",1},Case{"heavy","earth",2},Case{"frozen","earth",3}}) {
        const char* preset=k.name;
        auto s=spec(k.preset);
        if (k.variant==1) s.environment.oxygen_permille=130;
        if (k.variant==2) s.environment.gravity_mg=3000;
        if (k.variant==3) s.environment.temperature_C=-20;
        const auto mind=settlement::awaken(s.plans,s.environment,62,sapience::Minds::always,sapience::Stage::settler);
        if (!mind.present) { std::printf("  %-10s no people: %s\n",preset,mind.reason.c_str()); continue; }
        culture::Culture c(mind,s.environment,{},{},62);
        std::string can;
        for (int t=0;t<culture::techCount;++t) if (c.possible(Tech(t))) can+=std::string(" ")+culture::name(Tech(t));
        std::printf("  %-10s %s people (%s hands): can%s\n",preset,bodyplan::name(mind.body.niche),sapience::name(mind.hands),can.c_str());
        if (mind.body.niche==bodyplan::Niche::swimmer) CHECK(!c.possible(Tech::pottery) && !c.possible(Tech::metal) && !c.possible(Tech::wheel));
        if (mind.hands==sapience::Hands::beak) CHECK(!c.possible(Tech::ranged) && !c.possible(Tech::metal));
        if (std::string(preset)=="earth") CHECK(c.possible(Tech::metal) && c.possible(Tech::wheel));
        if (k.variant==1) CHECK(!c.possible(Tech::metal));
        if (k.variant==2) CHECK(!c.possible(Tech::wheel));
        if (k.variant==3) CHECK(!c.possible(Tech::pottery) && c.hutMaterial(-1)==mind.culture.shelterMaterial);
        out+=std::string("possible ")+preset+can+"\n";
    }
}

// ---------------------------------------------------------------- trade
void trade(const Spec& s,std::string& out) {
    const auto mind=settlement::awaken(s.plans,s.environment,63,sapience::Minds::always,sapience::Stage::settler);
    const I T=std::clamp<I>(mind.culture.territoryM*1000/4,60000,400000);
    const I far=T*3;
    // The second village sits on poor land: alone it starves down. A lake lies between them.
    Land land; land.poor=[far](I x,I){ return x>far/2; };
    land.lake=[far](I x,I z){ const I dx=x-far/2; return dx*dx+z*z<(far/4)*(far/4); };
    auto alone=[&](bool lore) {
        auto p=std::make_unique<People>(mind,s.environment,63);
        auto c=land.context();
        p->folk.found(c,0,0,1000,0);
        p->folk.found(c,far,0,1000,0);
        if (lore) p->run(c,0,6*year);
        else for (I t=36000;t<=6*year;t+=36000) p->folk.advance(t,c);
        return p;
    };
    const auto with=alone(true), without=alone(false);
    const auto& vw=with->folk.villages(); const auto& vo=without->folk.villages();
    CHECK(vw.size()==2 && vo.size()==2);
    const auto* t=with->lore.tie(0,1);
    CHECK(t && t->met);
    std::printf("%s",with->lore.describe(with->folk).c_str());
    std::printf("  trade: %d trades, %d roads; poor village %lld people with trade, %lld without; knowledge %lld / %lld (without %lld / %lld)\n",
        with->count(EventKind::trade),with->count(EventKind::road),(long long)vw[1].people(),(long long)vo[1].people(),
        (long long)vw[0].knowledge,(long long)vw[1].knowledge,(long long)vo[0].knowledge,(long long)vo[1].knowledge);
    CHECK(t->trades>=6 && t->road && !t->war);
    // The traders walk around the lake: the route bends and every leg of it stays dry.
    std::printf("  trade: route around the lake has %zu points\n",t->path.size());
    CHECK(t->path.size()>=3);
    for (std::size_t q=1;q<t->path.size();++q)
        for (int k=0;k<=20;++k) {
            const I x=t->path[q-1].xMm+(t->path[q].xMm-t->path[q-1].xMm)*k/20, z=t->path[q-1].zMm+(t->path[q].zMm-t->path[q-1].zMm)*k/20;
            CHECK(!land.lake(x,z));
        }
    CHECK(vw[1].people()>vo[1].people());
    CHECK(vw[1].knowledge>vo[1].knowledge);
    std::printf("  trade: travellers seen: %d traders, %d carts\n",with->seen[0],with->seen[1]);
    CHECK(with->seen[0]+with->seen[1]>0);
    char line[200];
    std::snprintf(line,sizeof line,"trade trades=%lld road=%d poor=%lld/%lld digest=%016llx\n",(long long)t->trades,int(t->road),(long long)vw[1].people(),
        (long long)vo[1].people(),(unsigned long long)with->lore.digest());
    out+=line;
}

// ---------------------------------------------------------------- war
void war(const Spec& s,std::string& out) {
    const auto mind=settlement::awaken(s.plans,s.environment,64,sapience::Minds::always,sapience::Stage::settler);
    const I T=std::clamp<I>(mind.culture.territoryM*1000/4,60000,400000);
    Land land;
    People p(mind,s.environment,64);
    auto c=land.context();
    // Two villages on top of each other's hunting grounds.
    p.folk.found(c,0,0,1000,0);
    p.folk.found(c,T*4/5,0,1000,0);
    CHECK(p.folk.villages().size()==2);
    const I people0=p.folk.villages()[0].people()+p.folk.villages()[1].people();
    p.run(c,0,8*year);
    const int warbands=p.seen[int(culture::TripKind::warband)];
    std::string story;
    for (const auto& e:p.events) if (e.kind==EventKind::tension || e.kind==EventKind::war || e.kind==EventKind::peace || e.kind==EventKind::conquered || e.kind==EventKind::freed || e.kind==EventKind::retreated)
        story+="    "+culture::Culture::describe(e)+"\n";
    std::printf("%s%s",p.lore.describe(p.folk).c_str(),story.c_str());
    const auto& f=p.lore.folk();
    std::printf("  war: %d wars, %d raids, %d peace, %d conquests; losses %lld + %lld of %lld people; warband sightings %d\n",p.count(EventKind::war),
        p.count(EventKind::raid),p.count(EventKind::peace),p.count(EventKind::conquered),(long long)f[0].warLosses,(long long)f[1].warLosses,(long long)people0,warbands);
    CHECK(p.count(EventKind::tension)>=1 && p.count(EventKind::war)>=1 && p.count(EventKind::raid)>=2);
    CHECK(p.count(EventKind::peace)+p.count(EventKind::conquered)>=1);
    CHECK(f[0].warLosses+f[1].warLosses>0);
    CHECK(f[0].count(Work::watchtower)+f[1].count(Work::watchtower)>=1);
    CHECK(warbands>0);
    char line[200];
    std::snprintf(line,sizeof line,"war wars=%d raids=%d peace=%d conquered=%d digest=%016llx\n",p.count(EventKind::war),p.count(EventKind::raid),
        p.count(EventKind::peace),p.count(EventKind::conquered),(unsigned long long)p.lore.digest());
    out+=line;
}

// ---------------------------------------------------------------- a full realm
living::Player landing(const living::World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=float(r)*std::cos(float(a)*.39f), z=float(r)*std::sin(float(a)*.39f);
        if (w.height(x,z)>w.sea()+3) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}
weather::Climate climateOf(const Spec& s) {
    biome::Planet pl; pl.env=s.environment;
    const auto at=biome::atlas(pl);
    int home=biome::biomeAt(at,450,200);
    if (home>=0 && biome::marine(at.biomes[std::size_t(home)].kind)) home=-1;
    if (home<0) home=landscape::home(at);
    return home<0 ? weather::climate(s.environment) : weather::climate(at,home);
}
std::unique_ptr<living::World> make(const Spec& s,std::uint64_t seed) {
    living::Config cfg=wildConfig(s);
    cfg.yearS=120;
    auto w=std::make_unique<living::World>(cfg,wildSpecies(s,{}),wildGround(s),seed);
    auto p=landing(*w); p.active=false; w->setPlayer(p);
    for (int i=0;i<200;++i) w->step();
    return w;
}

void realmRun(const Spec& s,std::string& out) {
    const auto mind=settlement::awaken(s.plans,s.environment,65,sapience::Minds::always,sapience::Stage::settler);
    realm::Config cfg; cfg.sky.catastropheYears=0; cfg.startVillages=3;
    auto wp=make(s,65);
    realm::Realm r(*wp,climateOf(s),mind,s.environment,cfg,65);
    int counts[12]={};
    const int ticksPerYear=30*120;
    snap::Bytes mid;
    std::uint64_t midDigest=0;
    for (int i=0;i<ticksPerYear*6;++i) {
        r.step();
        for (const auto& e:r.takeEvents()) if (e.kind==realm::EventKind::culture) ++counts[int(e.culture.kind)];
        if (i==ticksPerYear*3) { mid=r.snapshot(); midDigest=r.digest(); }
    }
    std::printf("%s%s",r.people().describe().c_str(),r.culture().describe(r.people()).c_str());
    std::printf("  realm: villages %zu; culture events:",r.people().villages().size());
    for (int k=0;k<12;++k) std::printf(" %s %d",culture::name(EventKind(k)),counts[k]);
    std::printf("\n");
    CHECK(r.people().villages().size()>=3);
    CHECK(counts[int(EventKind::invented)]>=6 && counts[int(EventKind::contact)]>=1 && counts[int(EventKind::built)]>=3);
    CHECK(counts[int(EventKind::trade)]+counts[int(EventKind::raid)]>=3);
    // A late joiner restored at year three replays to the same realm.
    auto wq=make(s,65);
    realm::Realm q(*wq,climateOf(s),mind,s.environment,cfg,65);
    CHECK(q.restore(mid));
    CHECK(q.digest()==midDigest);
    auto wr=make(s,65);
    realm::Realm again(*wr,climateOf(s),mind,s.environment,cfg,65);
    for (int i=0;i<=ticksPerYear*3;++i) again.step();
    for (int i=0;i<ticksPerYear;++i) { q.step(); again.step(); }
    CHECK(q.digest()==again.digest());
    char line[200];
    std::snprintf(line,sizeof line,"realm villages=%zu digest=%016llx\n",r.people().villages().size(),(unsigned long long)r.digest());
    out+=line;
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        const auto earth=spec("earth");
        std::printf("techniques\n");
        ladder(earth,out);
        planets(out);
        std::printf("trade\n");
        trade(earth,out);
        std::printf("war\n");
        war(earth,out);
        std::printf("realm, three villages, six years\n");
        realmRun(earth,out);
        if (argc>1) { std::ofstream f(argv[1]); f<<out; }
        std::printf("culture ok\n");
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"culture failed: "<<e.what()<<"\n";
        return 1;
    }
}
