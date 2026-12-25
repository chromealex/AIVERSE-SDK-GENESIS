// Ecosystem runtime checks: Core 2.1 parity, ledger invariants, ECS ticking
// and the packaged plugin method. Runs in both numeric modes.
#include "Ecosystem.h"
#include "EcosystemReply.h"
#include "FoodWeb.h"
#include "engine/platform/Plugins.h"
#include "engine/platform/PluginJson.h"
#include <cstdio>
#include <map>
#include <tuple>
#include <vector>
#include <cstring>
#include <iostream>
#include <stdexcept>

using namespace aiverse;
namespace eco=genesis::ecosystem;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
struct Hash {
    unsigned long long h=1469598103934665603ULL;
    void add(long long x) { for (int i=0;i<8;++i) { h^=(x>>(8*i))&255; h*=1099511628211ULL; } }
};
struct Golden { const char* variant; const char* pair; long capacity, births, deaths; unsigned long long hash; };
// Produced by the Core 2.1 owners at 6cfd16a2 (src/Core21Integration.h,
// chemical_J=0, solar_J=81920, 4096 windows). See docs/ecosystem.md.
constexpr Golden golden[]={
    {"baseline","v19p00",8,4,6,0x34422c17e37e2f6bULL},
    {"baseline","v19p00",16,4,6,0xb188363268a342ebULL},
    {"baseline","v19p42",8,4,6,0x098427a0058a6f82ULL},
    {"baseline","v19p42",16,4,6,0x52b91ade74ca0de2ULL},
    {"metabolism","v19p00",8,107,109,0xe5e61434f8a57830ULL},
    {"metabolism","v19p00",16,138,140,0x4289eaa91eb7efd3ULL},
    {"metabolism","v19p42",8,6,8,0xe0622bcb359adec6ULL},
    {"metabolism","v19p42",16,6,8,0x43c791f0edbc6190ULL},
    {"competition","v19p00",8,121,123,0x84cbcd69fd65f4c9ULL},
    {"competition","v19p00",16,15,17,0x455108968ba69abcULL},
    {"competition","v19p42",8,76,78,0xef6777cc4220f9fdULL},
    {"competition","v19p42",16,22,24,0x3dc14708144f484eULL},
    {"reproduction","v19p00",8,4,6,0x34422c17e37e2f6bULL},
    {"reproduction","v19p00",16,4,6,0xb188363268a342ebULL},
    {"reproduction","v19p42",8,4,6,0x098427a0058a6f82ULL},
    {"reproduction","v19p42",16,4,6,0x52b91ade74ca0de2ULL},
    {"lifecycle","v19p00",8,263,265,0x1520eaf16381cce0ULL},
    {"lifecycle","v19p00",16,1043,1045,0x1b82e548b53e92ebULL},
    {"lifecycle","v19p42",8,464,466,0x06bd62aed8218f21ULL},
    {"lifecycle","v19p42",16,912,914,0xf0297b606e7b0030ULL},
};

eco::Config core21(const Golden& g) {
    eco::Config c;
    c.seed=std::string("C21/")+g.pair;
    c.capacity=g.capacity;
    c.windows=4096;
    c.solar_J=81920;
    const std::string v=g.variant;
    c.enabled={v=="metabolism",v=="metabolism",v=="competition",v=="reproduction",v=="lifecycle"};
    return c;
}

void checkParity() {
    for (const auto& g:golden) {
        World w;
        auto e=w.create();
        w.add<eco::State>(e,eco::opening(core21(g)));
        Hash h;
        for (int i=0;i<4096;++i) {
            eco::commit(w,e);
            const auto& s=w.get<eco::State>(e);
            h.add(s.heat_J);
            h.add(s.spill_J);
            for (std::size_t k=0;k<s.nodes.size();++k) {
                const auto& n=s.nodes[k];
                h.add(n.id); h.add(n.parent); h.add(n.energy_J); h.add(n.sleep);
                h.add(n.bits.bias+2*n.bits.share+4*n.bits.tag);
                h.add(s.life[k].damage); h.add(s.life[k].patch);
            }
        }
        const auto& s=w.get<eco::State>(e);
        if (s.births!=g.births || s.deaths!=g.deaths || h.h!=g.hash) {
            std::cerr<<g.variant<<' '<<g.pair<<' '<<g.capacity<<'\n';
            CHECK(!"Core 2.1 parity");
        }
    }
}

void checkLedger() {
    for (auto light:{eco::Light::flat,eco::Light::pulse,eco::Light::season,eco::Light::combined})
    for (bool renewable:{false,true})
    for (long capacity:{2L,16L,64L}) {
        eco::Config c;
        c.capacity=capacity;
        c.windows=3000;
        c.renewable=renewable;
        c.light=light;
        c.peak_J=capacity>=16 ? 160 : 80;
        World w;
        auto e=w.create();
        w.add<eco::State>(e,eco::opening(c));
        for (int i=0;i<c.windows;++i) {
            const auto before=w.get<eco::State>(e);
            const auto t=eco::commit(w,e);
            const auto& s=w.get<eco::State>(e);
            CHECK(eco::total(s)==s.supplied_J+100);
            CHECK(s.nodes.size()<=std::size_t(capacity));
            CHECK(t.light_J==t.solarUsed_J+t.spill_J);
            CHECK(t.patches_J[0]+t.patches_J[1]<=t.light_J && t.patches_J[0]>=0 && t.patches_J[1]>=0);
            if (!renewable) CHECK(s.solar_J==before.solar_J-t.light_J);
            for (const auto& r:t.rows) CHECK(r.light<=r.demand && r.demand<=eco::maxPackets);
        }
    }
    // A steady star keeps a population alive past the finite reserve.
    eco::Config c;
    c.renewable=true;
    c.windows=8192;
    World w;
    auto e=w.create();
    w.add<eco::State>(e,eco::opening(c));
    for (int i=0;i<c.windows;++i) eco::commit(w,e);
    CHECK(!w.get<eco::State>(e).nodes.empty());
    // A finite reserve runs out and the population ends.
    c.renewable=false;
    World f;
    auto g=f.create();
    f.add<eco::State>(g,eco::opening(c));
    for (int i=0;i<c.windows;++i) eco::commit(f,g);
    CHECK(f.get<eco::State>(g).nodes.empty() && f.get<eco::State>(g).solar_J==0);
    // Windows are bounded, configs are validated.
    bool threw=false;
    try { eco::commit(f,g); } catch (const std::invalid_argument&) { threw=true; }
    CHECK(threw);
    for (auto bad:{eco::Config{.capacity=1},eco::Config{.peak_J=15},eco::Config{.solar_J=-10},
                   eco::Config{.seed=""}}) {
        threw=false;
        try { (void)eco::opening(bad); } catch (const std::invalid_argument&) { threw=true; }
        CHECK(threw);
    }
}

void checkWorld() {
    // tick() advances every ecosystem in a world independently and matches commit().
    World a,b;
    std::vector<Entity> ea,eb;
    for (const char* seed:{"north","south","east"}) {
        eco::Config c;
        c.seed=seed;
        c.renewable=true;
        c.capacity=32;
        c.peak_J=160;
        c.windows=500;
        ea.push_back(a.create());
        a.add<eco::State>(ea.back(),eco::opening(c));
        eb.push_back(b.create());
        b.add<eco::State>(eb.back(),eco::opening(c));
    }
    for (int i=0;i<600;++i) eco::tick(a);
    for (auto e:eb) for (int i=0;i<500;++i) eco::commit(b,e);
    for (std::size_t k=0;k<ea.size();++k) {
        const auto& x=a.get<eco::State>(ea[k]);
        const auto& y=b.get<eco::State>(eb[k]);
        CHECK(x.index==500 && y.index==500 && x.births==y.births && x.heat_J==y.heat_J &&
              x.nodes.size()==y.nodes.size());
    }
    CHECK(a.get<eco::State>(ea[0]).births!=a.get<eco::State>(ea[1]).births ||
          a.get<eco::State>(ea[0]).heat_J!=a.get<eco::State>(ea[1]).heat_J);
}

plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis",method,args,[&](const auto& r){ ++calls; result=r; });
    plugins::pump();
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    return result;
}

void checkPlugin() {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    const std::string args=R"({"seed":"demo","capacity":32,"windows":4096,"renewable":true,"peak_J":160,"every":256,"individuals":true})";
    const auto text=invoke("ecosystem",args).data;
    CHECK(invoke("ecosystem",args).data==text);
    auto doc=plugins::json::parseOr(text);
    CHECK(doc["schema"].str()=="genesis.ecosystem/2");
    CHECK(doc["config"]["genome"].b && doc["config"]["mortality"].b);
    CHECK(doc["form"]["vector"]["version"].str()=="morphospace/1" && !doc["lines"].arr.empty());
    CHECK(doc["individuals"].arr[0]["form"]["vector"]["length"].num()>0);
    CHECK(doc["windows"].num()==4096 && doc["energyResidual_J"].num()==0);
    CHECK(doc["series"].arr.size()==16 && doc["alive"].num()>0);
    CHECK(doc["individuals"].arr.size()==std::size_t(doc["alive"].num()));
    auto summary=plugins::json::parseOr(invoke("ecosystem",R"({"seed":"C21/v19p00","capacity":16,"windows":4096,"metabolism":false,"mutation":false,"competition":false,"reproduction":false,"lifecycle":true,"genome":false,"mortality":false,"every":0})").data);
    CHECK(summary["births"].num()==1043 && summary["deaths"].num()==1045 && summary["extinct"].num()>0);
    // Planned populations: the planet's grazer plan, varied by the genes.
    auto planned=[&](const std::string& extra) {
        return plugins::json::parseOr(invoke("ecosystem",R"({"seed":"plan","capacity":32,"windows":4096,"renewable":true,"peak_J":160,"every":0,"niche":"grazer")"+extra+"}").data);
    };
    auto earth=planned(""), heavy=planned(R"(,"gravity_mg":2000)");
    CHECK(earth["plan"]["legPairs"].i64()==2 && heavy["plan"]["legPairs"].i64()==3);
    CHECK(earth["config"]["niche"].str()=="grazer" && earth["alive"].num()>0 && heavy["alive"].num()>0);
    auto limbs=[](const plugins::json::Value& v) {
        int n=0;
        for (const auto& a:v["form"]["vector"]["appendages"].arr) n+=a["kind"].str()=="limb";
        return n;
    };
    CHECK(limbs(earth)==2 && limbs(heavy)==3);
    // Stabilising selection keeps the herd near its plan (genes 128).
    for (const auto& [gene,value]:earth["form"]["genes"].obj)
        if (gene!="fecundity" && gene!="hue" && gene!="pattern") CHECK(value.num()>=64 && value.num()<=192);
    CHECK(plugins::json::dump(planned(R"(,"temperatureC":35)")["plan"])!=plugins::json::dump(earth["plan"]));
    invoke("ecosystem",R"({"temperatureC":35})",false);   // planet parameters need a niche
    invoke("ecosystem",R"({"niche":"dragon"})",false);
    for (const char* bad:{R"({"capacity":1})",R"({"light":"dark"})",R"({"windows":70000})",
                          R"({"chemical_J":960})",R"({"climate":true})",R"({"renewable":1})",
                          R"({"every":1,"windows":8192})","[]",
                          R"({"hazard":17})",R"({"gravity_mg":50})",R"({"genome":1})"})
        invoke("ecosystem",bad,false);
}
eco::Config planet(const char* seed,long gravity,long hazard,long windows=12288) {
    eco::Config c;
    c.seed=seed;
    c.capacity=64;
    c.windows=windows;
    c.renewable=true;
    c.peak_J=320;
    c.enabled.genome=true;
    c.enabled.mortality=true;
    c.planet={gravity,hazard};
    return c;
}

eco::State evolve(const eco::Config& c) {
    World w;
    auto e=w.create();
    w.add<eco::State>(e,eco::opening(c));
    for (long i=0;i<c.windows;++i) {
        const auto before=w.get<eco::State>(e);
        const auto t=eco::commit(w,e);
        const auto& s=w.get<eco::State>(e);
        CHECK(eco::total(s)==s.supplied_J+100 && t.light_J==t.solarUsed_J+t.spill_J);
        for (const auto& r:t.rows) {
            CHECK(r.light<=r.demand && r.demand<=r.packets && r.net_J>=6 && r.net_J<=9);
            // A worn-out body (100 damage) dies whatever its energy.
            if (c.enabled.mortality && r.damage>=100) CHECK(r.dead && r.close_J==0);
        }
        for (const auto& b:t.births) {
            const auto& p=*std::find_if(before.nodes.begin(),before.nodes.end(),
                                        [&](const eco::Node& n){ return n.id==b.parent; });
            for (int k=0;k<eco::geneCount;++k) CHECK(std::abs(b.genes[k]-p.genes[k])<=16);
        }
    }
    return w.get<eco::State>(e);
}

void checkGenome() {
    // Genes change the outcome of a run; with the genome off the run is Core 2.1.
    auto plain=planet("north",1000,0,2048);
    plain.enabled.genome=plain.enabled.mortality=false;
    const auto a=evolve(plain), b=evolve(planet("north",1000,0,2048));
    CHECK(a.births!=b.births || a.heat_J!=b.heat_J);
    for (const auto& n:a.nodes) for (int g:n.genes) CHECK(g==0);
    // Selection, averaged over three seeds: hazard grows shells, gravity shrinks bodies.
    long safe=0,harsh=0,light=0,heavy=0,deaths=0;
    for (const char* seed:{"a","b","c"}) {
        const auto s0=evolve(planet(seed,1000,0)), s8=evolve(planet(seed,1000,8));
        const auto low=evolve(planet(seed,300,0)), high=evolve(planet(seed,3000,0));
        for (const auto* s:{&s0,&s8,&low,&high}) {
            CHECK(!s->nodes.empty() && s->deaths>0 && s->maxDepth>50);
            deaths+=s->deaths;
        }
        safe+=eco::bridge::mean(s0)[eco::armor];
        harsh+=eco::bridge::mean(s8)[eco::armor];
        light+=eco::bridge::mean(low)[eco::size];
        heavy+=eco::bridge::mean(high)[eco::size];
    }
    std::cout<<"armor "<<safe/3<<" -> "<<harsh/3<<" with hazard 8; size "<<light/3<<" at 0.3 g, "
             <<heavy/3<<" at 3 g\n";
    CHECK(harsh>safe+3*100 && light>heavy+3*40 && deaths>0);
    // Trait vectors stay inside the morphospace/1 ranges.
    for (int x:{0,64,128,192,255}) {
        eco::Genome g;
        g.fill(x);
        const auto text=eco::vector(g,{3000,8});
        plugins::json::Value v;
        CHECK(plugins::json::parse(text,v) && v["version"].str()=="morphospace/1");
        CHECK(v["length"].num()>=0.25 && v["length"].num()<=1.5 && v["appendages"].arr.size()<=4);
    }
}

// --forms: print one JSON line per evolved body plan for tests/ecosystem_forms.py.
// Ties (Symbiosis.h) inside the population: parasites take upkeep, lost pollinators take food.
void checkTies() {
    auto run=[&](const std::string& extra) {
        return plugins::json::parseOr(invoke("ecosystem",R"({"seed":"ties","capacity":32,"windows":4096,"renewable":true,"peak_J":160,"every":0,"niche":"grazer")"+extra+"}").data);
    };
    const auto base=run(""), sick=run(R"(,"parasitePermille":800,"parasiteCostPermille":500)"), bare=run(R"(,"pollinationPermille":500)");
    // The ledger holds; neutral ties keep the run byte-identical.
    for (const auto* d:{&base,&sick,&bare}) CHECK((*d)["energyResidual_J"].num()==0);
    CHECK(plugins::json::dump(run(R"(,"parasitePermille":0,"pollinationPermille":1000)"))==plugins::json::dump(base));
    // Heavy parasites cost energy: more heat per unit of light supplied; half the food: half the light.
    const double heatBase=base["heat_J"].num()/base["supplied_J"].num(), heatSick=sick["heat_J"].num()/sick["supplied_J"].num();
    CHECK(bare["supplied_J"].num()<0.55*base["supplied_J"].num());
    CHECK(sick["final"]["energy_J"].num()<base["final"]["energy_J"].num() || heatSick>heatBase);
    // From the planet's own biomes: Earth's grazers carry parasites; without pollinators less food.
    const auto earth=run(R"(,"ties":true)"), lost=run(R"(,"ties":true,"pollinators":false)");
    CHECK(earth["config"]["ties"]["parasites"].num()>0 && earth["config"]["parasitePermille"].num()>0);
    CHECK(lost["config"]["pollinationPermille"].num()<1000 && lost["supplied_J"].num()<earth["supplied_J"].num());
    std::printf("ties: grazers alive %g, with parasites (80 %%, +50 %% upkeep) %g, half the food %g; Earth biome %g: %g parasites on %g permille, "
                "cost %g permille; without pollinators %g permille of the food, alive %g (with %g)\n",
                base["alive"].num(),sick["alive"].num(),bare["alive"].num(),earth["config"]["ties"]["biome"].num(),earth["config"]["ties"]["parasites"].num(),
                earth["config"]["parasitePermille"].num(),earth["config"]["parasiteCostPermille"].num(),lost["config"]["pollinationPermille"].num(),
                lost["alive"].num(),earth["alive"].num());
    for (const char* bad:{R"({"parasitePermille":1200})",R"({"ties":true})",R"({"niche":"grazer","pollinators":false})",R"({"pollinationPermille":-1})"})
        invoke("ecosystem",bad,false);
}

// The food web (FoodWeb.h): hunters live on the prey they catch; both ledgers and the web close.
void checkFoodWeb() {
    eco::WebConfig c;
    c.prey.seed="web"; c.prey.capacity=64; c.prey.windows=4096; c.prey.renewable=true; c.prey.peak_J=320;
    c.prey.enabled.genome=true; c.prey.enabled.mortality=true;
    c.hunters=c.prey; c.hunters.seed="web-hunters"; c.hunters.capacity=16; c.hunters.fed=true; c.hunters.renewable=false; c.hunters.solar_J=0;
    auto run=[&](const eco::WebConfig& k,int windows) {
        auto w=eco::open(k);
        std::vector<long long> prey, hunters;
        for (int i=0;i<windows;++i) {
            eco::step(w);
            CHECK(eco::balanced(w));
            prey.push_back((long long)w.prey.nodes.size()); hunters.push_back((long long)w.hunters.nodes.size());
        }
        return std::make_tuple(w,prey,hunters);
    };
    const auto [w,prey,hunters]=run(c,4096);
    auto off=c; off.attackPermille=0;
    const auto [w0,prey0,hunters0]=run(off,4096);
    auto mean=[](const std::vector<long long>& v,std::size_t from) { double s=0; for (std::size_t i=from;i<v.size();++i) s+=double(v[i]); return s/double(v.size()-from); };
    auto open=c; open.refugePermille=0;
    const auto [wn,preyn,huntersn]=run(open,4096);
    std::printf("food web: %lld kills in %lld hunts; prey alive %.1f (without hunting %.1f), hunters %.1f (%.1f); eaten %lld J, fed %lld J, digestion %lld J; "
                "without cover: prey %lld, hunters %lld at the end after %lld kills\n",
                (long long)w.kills,(long long)w.hunts,mean(prey,1024),mean(prey0,1024),mean(hunters,1024),mean(hunters0,1024),
                (long long)w.prey.eaten_J,(long long)w.hunters.fed_J,(long long)w.digestion_J,preyn.back(),huntersn.back(),(long long)wn.kills);
    // Hunting thins the prey and feeds the hunters; without it the hunters starve out.
    CHECK(w.kills>0 && w.prey.eaten==w.kills && mean(prey,1024)<mean(prey0,1024));
    CHECK(mean(hunters,1024)>0 && hunters.back()>0 && hunters0.back()==0);
    // The refuge keeps the prey: with none the hunters eat it out and starve after it.
    CHECK(prey.back()>0 && preyn.back()==0 && huntersn.back()==0);
    CHECK(w.hunters.fed_J>0 && w.hunters.fed_J*1000<=w.prey.eaten_J*c.assimilationPermille);
    // Same seeds, same web.
    const auto [w2,prey2,hunters2]=run(c,4096);
    CHECK(prey2==prey && hunters2==hunters && w2.kills==w.kills);

    // The plugin method: hunters on a planned grazer population are the planet's predators.
    auto call=[](const std::string& extra) {
        return plugins::json::parseOr(invoke("ecosystem",R"({"seed":"web","capacity":64,"windows":4096,"renewable":true,"peak_J":320,"every":512,"niche":"grazer")"+extra+"}").data);
    };
    const auto alone=call(""), hunted=call(R"(,"hunters":16)"), bare=call(R"(,"hunters":16,"refugePermille":0)");
    const auto& web=hunted["web"];
    std::printf("ecosystem reply: grazers %g alone, %g hunted by %g predators (line %g); %g kills, eaten %g J, fed %g J; without cover %g grazers, %g predators\n",
                alone["alive"].num(),hunted["alive"].num(),web["hunters"]["alive"].num(),web["hunters"]["line"].num(),
                web["kills"].num(),web["eaten_J"].num(),web["fed_J"].num(),bare["alive"].num(),bare["web"]["hunters"]["alive"].num());
    CHECK(alone.find("web")==nullptr && hunted["energyResidual_J"].num()==0 && web["hunters"]["energyResidual_J"].num()==0);
    CHECK(web["balanced"].b && web["kills"].num()>0 && web["eaten_J"].num()==web["fed_J"].num()+web["digestion_J"].num());
    CHECK(web["hunters"]["line"].num()>=0 && hunted["series"].arr.back().find("hunters")!=nullptr);
    CHECK(plugins::json::dump(call(R"(,"hunters":0)"))==plugins::json::dump(alone));
    // The other niches: hunted where the planet's predators can take their bodies.
    int hunted_niches=0;
    for (auto n:{aiverse::genesis::bodyplan::Niche::flyer,aiverse::genesis::bodyplan::Niche::crawler,aiverse::genesis::bodyplan::Niche::swimmer}) {
        const std::string args=std::string(R"({"seed":"web","capacity":64,"windows":4096,"renewable":true,"peak_J":320,"every":0,"niche":")")+
                               aiverse::genesis::bodyplan::name(n)+R"(","hunters":16})";
        // The method's own parse decides (evolved bodies, shared biomes).
        bool can=true;
        try { eco::bridge::parse(args); } catch (const std::invalid_argument&) { can=false; }
        const auto r=invoke("ecosystem",args,can);
        if (!can) { std::printf("ecosystem reply: %s out of the predators' reach\n",aiverse::genesis::bodyplan::name(n)); continue; }
        const auto d=plugins::json::parseOr(r.data);
        std::printf("ecosystem reply: %s %g alive under %g predators, %g kills\n",aiverse::genesis::bodyplan::name(n),
                    d["alive"].num(),d["web"]["hunters"]["alive"].num(),d["web"]["kills"].num());
        CHECK(d["web"]["balanced"].b);
        ++hunted_niches;
    }
    CHECK(hunted_niches>0);
    invoke("ecosystem",R"({"refugePermille":100})",false);
    invoke("ecosystem",R"({"capacity":8,"hunters":9})",false);
}

// The population in one biome of Earth: the biome's months and production set its light.
void checkBiomes() {
    const auto at=aiverse::genesis::biome::atlas(aiverse::genesis::biome::Planet{eco::bridge::parse(R"({"niche":"grazer"})").config.planet.env()});
    auto call=[](int id,const std::string& extra="") {
        return plugins::json::parseOr(invoke("ecosystem",R"({"seed":"biome","capacity":32,"windows":4096,"renewable":true,"peak_J":320,"every":0,"niche":"grazer","biome":)"+
                                             std::to_string(id)+extra+"}").data);
    };
    double richest=0, poorest=1e9; int rich=-1, poor=-1, homes=0;
    for (std::size_t i=0;i<at.biomes.size();++i) {
        const auto& b=at.biomes[i];
        if (!b.animals[std::size_t(aiverse::genesis::bodyplan::Niche::grazer)].present) {
            invoke("ecosystem",R"({"niche":"grazer","biome":)"+std::to_string(i)+"}",false);
            continue;
        }
        ++homes;
        const auto d=call(int(i));
        CHECK(d["energyResidual_J"].num()==0 && d["config"]["light"].s=="biome" && d["config"]["biome"]["kind"].s==aiverse::genesis::biome::name(b.kind));
        const double fed=d["supplied_J"].num();
        bool leaves=false;
        for (const auto& m:at.migrations) leaves|=m.niche==aiverse::genesis::bodyplan::Niche::grazer && m.from==int(i);
        std::printf("biome %zu %s: npp %lld g/m2, capacity %g, peak %g J, food %g J, alive %g, extinct %g%s, year %s\n",i,aiverse::genesis::biome::name(b.kind),(long long)b.nppGm2,
                    d["config"]["capacity"].num(),d["config"]["peak_J"].num(),fed,d["alive"].num(),d["extinct"].num(),leaves ? " (grazers migrate out)" : "",plugins::json::dump(d["config"]["biome"]["year"]).c_str());
        if (fed>richest) { richest=fed; rich=int(i); }
        if (fed<poorest) { poorest=fed; poor=int(i); }
    }
    // Rich biomes feed more than poor ones; the richest gets the full peak.
    CHECK(homes>=3 && rich>=0 && poor>=0 && richest>2*poorest);
    CHECK(call(rich)["config"]["peak_J"].num()==320 && call(rich)["alive"].num()>0);
    // A biome sets its own light; ties and hunters follow the posed biome.
    invoke("ecosystem",R"({"niche":"grazer","biome":0,"light":"flat"})",false);
    invoke("ecosystem",R"({"biome":0})",false);
    const auto tied=call(rich,R"(,"ties":true)");
    CHECK(tied["config"]["ties"]["biome"].num()==rich);
    CHECK(call(rich,R"(,"hunters":8)")["web"]["balanced"].b);
    // Migrants spend the lean months in the atlas's destination and come through them.
    int moved=0;
    for (const auto& m:at.migrations) {
        if (m.niche!=aiverse::genesis::bodyplan::Niche::grazer) continue;
        const auto stay=call(m.from), go=call(m.from,R"(,"migrate":true)"), free=call(m.from,R"(,"migrate":true,"journey":false)");
        std::printf("migration %d -> %d (months %d..%d, %lld km, %lld days = %g windows): resident %g alive (extinct %g), migrants %g (extinct %g), "
                    "free road %g; food %g -> %g J (free road %g J)\n",
                    m.from,m.to,m.leave,m.back,(long long)m.distanceKm,(long long)m.travelDays,go["config"]["biome"]["migration"]["roadWindows"].num(),
                    stay["alive"].num(),stay["extinct"].num(),go["alive"].num(),go["extinct"].num(),free["alive"].num(),
                    stay["supplied_J"].num(),go["supplied_J"].num(),free["supplied_J"].num());
        CHECK(go["config"]["biome"]["migration"]["roadWindows"].num()>0 && free["supplied_J"].num()>go["supplied_J"].num());
        CHECK(go["config"]["biome"]["migration"]["to"].num()==m.to && go["supplied_J"].num()>stay["supplied_J"].num() && go["energyResidual_J"].num()==0);
        moved+=go["alive"].num()>stay["alive"].num();
    }
    CHECK(moved>0);
    invoke("ecosystem",R"({"niche":"grazer","migrate":true})",false);
    invoke("ecosystem",R"({"niche":"grazer","journey":false})",false);
    invoke("ecosystem",R"({"niche":"grazer","biome":)"+std::to_string(rich)+R"(,"migrate":true})",false);
}

// Each niche's own metabolism: field metabolism per gram of its body against the grazer's.
void checkMetabolism() {
    std::map<std::string,double> permille, alive, base;
    for (auto n:aiverse::genesis::bodyplan::niches) {
        const std::string name=aiverse::genesis::bodyplan::name(n);
        const std::string args=R"({"seed":"metabolism","capacity":32,"windows":4096,"renewable":true,"peak_J":160,"every":0,"niche":")"+name+"\"";
        const auto own=plugins::json::parseOr(invoke("ecosystem",args+"}").data);
        const auto flat=plugins::json::parseOr(invoke("ecosystem",args+R"(,"upkeepPermille":1000})").data);
        const auto* u=own["config"].find("upkeepPermille");
        permille[name]=u ? u->num() : 1000;
        alive[name]=own["alive"].num();
        base[name]=flat["alive"].num();
        std::printf("metabolism: %s %g permille of the grazer's upkeep per gram, alive %g (base upkeep %g)\n",name.c_str(),permille[name],alive[name],base[name]);
        CHECK(own["energyResidual_J"].num()==0 && flat.find("config")->find("upkeepPermille")==nullptr);
    }
    // Earth: the small warm flyer burns most per gram, the cold-blooded fish least; the tiny
    // crawler, cold but a gram or less, still burns more per gram than the deer-sized grazer.
    for (const auto& [n,v]:permille) CHECK(v<=permille["flyer"] && v>=permille["swimmer"]);
    CHECK(permille["flyer"]>permille["grazer"] && permille["swimmer"]<permille["grazer"] && permille["crawler"]>permille["grazer"]);
    CHECK(alive["swimmer"]>=base["swimmer"] && alive["flyer"]<base["flyer"]);
    invoke("ecosystem",R"({"upkeepPermille":50})",false);
}

void printForms() {
    for (auto [gravity,hazard]:{std::pair{1000L,0L},{1000L,8L},{300L,0L},{3000L,0L}}) {
        const auto s=evolve(planet("forms",gravity,hazard));
        const auto f=eco::bridge::form(s,eco::bridge::mean(s),-3,long(s.nodes.size()));
        auto line=plugins::json::Value::object().set("gravity_mg",plugins::json::Value::number(gravity))
            .set("hazard",plugins::json::Value::number(hazard)).set("form",f);
        std::cout<<plugins::json::dump(line)<<'\n';
    }
}
} // namespace

int main(int argc,char** argv) try {
    if (argc==2 && !std::strcmp(argv[1],"--forms")) {
        printForms();
        return 0;
    }
    checkParity();
    checkLedger();
    checkWorld();
    checkGenome();
    checkPlugin();
    checkTies();
    checkFoodWeb();
    checkBiomes();
    checkMetabolism();
    std::cout<<"ecosystem ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"ecosystem failed: "<<e.what()<<'\n';
    return 1;
}
