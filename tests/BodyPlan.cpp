// Body plans follow the planet: Earth's numbers give Earth's animals, other
// numbers give other plans, and every trait moves with the parameters, not
// with a preset name.
#include "BodyPlan.h"
#include "Evolution.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <set>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace bp=aiverse::genesis::bodyplan;
using bp::I;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    return result;
}
using V=plugins::json::Value;
V plans(const std::string& args) { return plugins::json::parseOr(invoke("bodyplan",args).data)["plans"]; }
const V& niche(const V& plans,const char* n) {
    for (const auto& p:plans.arr) if (p["niche"].str()==n) return p;
    throw std::runtime_error(std::string("no niche ")+n);
}
std::string topology(const V& p) {
    return p["skeleton"].str()+"/"+p["thermo"].str()+"/"+p["cover"].str()+"/"+
        std::to_string(p["legPairs"].i64())+"/"+std::to_string(p["wingPairs"].i64());
}
bool differs(I a,I b,I permille) { return std::llabs(a-b)*1000>permille*std::max<I>(std::llabs(b),1); }

void earth() {
    const auto e=plans(R"({"preset":"earth"})");
    CHECK(e.arr.size()==5);
    // A deer: furred warm-blooded quadruped with antlers, about 1.2 m.
    const auto& g=niche(e,"grazer");
    CHECK(topology(g)=="endo/endotherm/fur/2/0" && g["hornMm"].i64()>0 && !g["forwardEyes"].boolean());
    CHECK(g["lengthMm"].i64()>900 && g["lengthMm"].i64()<1600 && g["legMm"].i64()*2>g["lengthMm"].i64());
    // A wolf: furred quadruped hunter, smaller, forward eyes, long tail, no antlers.
    const auto& w=niche(e,"predator");
    CHECK(topology(w)=="endo/endotherm/fur/2/0" && w["forwardEyes"].boolean() && w["hornMm"].i64()==0);
    CHECK(w["lengthMm"].i64()<g["lengthMm"].i64() && w["tailMm"].i64()>g["tailMm"].i64());
    // A bird: feathered biped whose front limbs are wings, with a beak.
    const auto& b=niche(e,"flyer");
    CHECK(topology(b)=="endo/endotherm/feathers/1/1" && b["beak"].boolean() && b["viable"].boolean());
    CHECK(b["lengthMm"].i64()>100 && b["lengthMm"].i64()<400 && b["wingMm"].i64()>b["lengthMm"].i64());
    // An insect: six legs, two pairs of wings, chitin, antennae, about a centimetre.
    const auto& i=niche(e,"crawler");
    CHECK(topology(i)=="exo/ectotherm/chitin/3/2" && i["antennae"].boolean() && i["lengthMm"].i64()<40);
    // A fish: cold-blooded, scaled, two pairs of fins and no legs.
    const auto& f=niche(e,"swimmer");
    CHECK(topology(f)=="endo/ectotherm/scales/0/0" && f["finPairs"].i64()==2);
    // Each answer lists the alternatives it beat, cheapest first.
    for (const auto& p:e.arr) {
        const auto& o=p["options"].arr;
        CHECK(o.size()>=2 && o[0]["cost"].i64()<=o[1]["cost"].i64());
        CHECK(p["vector"]["version"].str()=="morphospace/1");
    }
}

// Presets are only parameter sets: the same numbers without a preset give the same plans.
void noPresetLookup() {
    const std::pair<const char*,const char*> same[]={
        {R"({"preset":"superEarth"})",R"({"gravityMilliG":2000})"},
        {R"({"preset":"redStar"})",R"({"redPermille":880,"radiationPermille":1700,"lightPermille":800})"},
        {R"({"preset":"alteredAir"})",R"({"carbonDioxidePpm":1000,"oxygenPermille":175,"pressurePa":113000})"}};
    for (const auto& [a,b]:same)
        CHECK(plugins::json::dump(plans(a))==plugins::json::dump(plans(b)));
}

void otherWorlds() {
    const auto e=plans(R"({"preset":"earth"})");
    std::map<std::string,V> worlds;
    for (auto key:{"superEarth","ocean","redStar","locked","alteredAir"})
        worlds[key]=plans(std::string("{\"preset\":\"")+key+"\"}");
    // Every other preset changes at least two niches visibly: a new topology or
    // cover, or a size, leg or eye change above 15 %.
    for (const auto& [key,w]:worlds) {
        int changed=0;
        for (std::size_t k=0;k<5;++k) {
            const auto& a=w.arr[k];
            const auto& b=e.arr[k];
            changed+=topology(a)!=topology(b) || differs(a["lengthMm"].i64(),b["lengthMm"].i64(),150) ||
                     differs(a["legMm"].i64(),b["legMm"].i64(),150) ||
                     differs(a["eyePermille"].i64(),b["eyePermille"].i64(),150) ||
                     differs(a["hornMm"].i64(),b["hornMm"].i64(),150);
        }
        if (changed<2) throw std::runtime_error("too close to Earth: "+key);
    }
    // Two g: grazers carry their weight on six thick legs, insects stay on the ground.
    const auto& heavy=worlds["superEarth"];
    CHECK(niche(heavy,"grazer")["legPairs"].i64()==3);
    CHECK(niche(heavy,"grazer")["legMm"].i64()*1000/niche(heavy,"grazer")["lengthMm"].i64() <
          niche(e,"grazer")["legMm"].i64()*1000/niche(e,"grazer")["lengthMm"].i64());
    CHECK(niche(heavy,"crawler")["wingPairs"].i64()==0);
    CHECK(niche(heavy,"flyer")["lengthMm"].i64()*2<niche(e,"flyer")["lengthMm"].i64());
    // Flare star: radiation-proof covers instead of fur, big eyes for the dim red light.
    const auto& red=worlds["redStar"];
    CHECK(niche(red,"grazer")["cover"].str()!="fur" && niche(red,"grazer")["eyePermille"].i64()>1200);
    // Tidally locked and dry: animals live in the day-side ring with Earth-like
    // light, so ordinary eyes; less food makes smaller grazers, the day-night
    // wind lighter flyers.
    const auto& locked=worlds["locked"];
    const auto lockedEye=niche(locked,"grazer")["eyePermille"].i64();
    CHECK(lockedEye>900 && lockedEye<1100);
    CHECK(niche(locked,"grazer")["massMg"].i64()<niche(e,"grazer")["massMg"].i64());
    CHECK(niche(locked,"flyer")["massMg"].i64()<niche(e,"flyer")["massMg"].i64());
    // The ring follows the planet: hot worlds live by the terminator, cold ones
    // under the star, and a dim star's ring sits closer to the substellar point.
    using aiverse::genesis::bodyplan::lockedSite;
    CHECK(lockedSite(1000,35,710,900)<lockedSite(1000,15,710,900));
    CHECK(lockedSite(1000,-5,710,900)>lockedSite(1000,15,710,900));
    CHECK(lockedSite(450,15,710,900)>lockedSite(1000,15,710,900));
    CHECK(lockedSite(1000,15,710,900)>=280 && lockedSite(1000,15,710,900)<=4000);
    // Island world: dwarf grazers, bigger fish.
    const auto& ocean=worlds["ocean"];
    CHECK(niche(ocean,"grazer")["massMg"].i64()*2<niche(e,"grazer")["massMg"].i64());
    CHECK(niche(ocean,"swimmer")["lengthMm"].i64()>niche(e,"swimmer")["lengthMm"].i64());
    // More CO2 feeds bigger grazers with bigger antlers; less O2 makes smaller insects.
    const auto& air=worlds["alteredAir"];
    CHECK(niche(air,"grazer")["hornMm"].i64()>niche(e,"grazer")["hornMm"].i64());
    CHECK(niche(air,"crawler")["lengthMm"].i64()<niche(e,"crawler")["lengthMm"].i64());
}

// Continuous traits move monotonically and smoothly with each parameter; the
// topology changes only at a crossing of two costs.
void smooth() {
    bp::Environment base;
    I lastLength=1<<30, lastRatio=1<<30;
    std::string lastTopology;
    for (I g=400;g<=3000;g+=50) {
        auto e=base;
        e.gravity_mg=g;
        const auto p=bp::design(bp::Niche::grazer,e);
        const I ratio=p.legMm*1000/p.lengthMm;
        CHECK(p.lengthMm<lastLength && ratio<lastRatio);
        if (lastLength<(1<<30)) CHECK(!differs(p.lengthMm,lastLength,60));
        lastLength=p.lengthMm; lastRatio=ratio;
    }
    // Earth's neighbourhood keeps Earth's plans: +-20 % gravity, +-8 C, +-20 % light.
    const auto earth=bp::fauna(base);
    for (int k=0;k<6;++k) {
        auto e=base;
        if (k==0) e.gravity_mg=800;
        if (k==1) e.gravity_mg=1200;
        if (k==2) e.temperature_C=7;
        if (k==3) e.temperature_C=23;
        if (k==4) e.light_permille=800;
        if (k==5) e.light_permille=1200;
        const auto near=bp::fauna(e);
        for (std::size_t n=0;n<near.size();++n) {
            CHECK(near[n].legPairs==earth[n].legPairs && near[n].wingPairs==earth[n].wingPairs);
            CHECK(near[n].skeleton==earth[n].skeleton && near[n].cover==earth[n].cover);
        }
    }
    // Far from Earth the plans change for reasons the options explain.
    auto hot=base; hot.temperature_C=35;
    CHECK(bp::design(bp::Niche::grazer,hot).thermo==bp::Thermo::ectotherm);
    auto airy=base; airy.oxygen_permille=350;
    CHECK(bp::design(bp::Niche::crawler,airy).lengthMm>bp::design(bp::Niche::crawler,base).lengthMm*3/2);
    auto light=base; light.gravity_mg=300;
    CHECK(bp::design(bp::Niche::grazer,light).legMm>bp::design(bp::Niche::grazer,base).legMm*2);
    auto crushing=base; crushing.gravity_mg=4500;
    CHECK(!bp::design(bp::Niche::flyer,crushing).viable);
    auto dry=base; dry.ocean_permille=0;
    CHECK(!bp::design(bp::Niche::swimmer,dry).viable);
    // Same planet, same plan; individuals vary it through their genes.
    CHECK(bp::vector(bp::design(bp::Niche::grazer,base))==bp::vector(bp::design(bp::Niche::grazer,base)));
    bp::Variation big; big.size=255;
    CHECK(bp::vector(bp::design(bp::Niche::grazer,base),big)!=bp::vector(bp::design(bp::Niche::grazer,base)));
}

// Forms beyond legs, fins and wings, each where the planet's numbers make it cheapest.
// Air composition, wind, winter, burrows, flippers and depth (docs/bodyplan.md).
void planetDrivers() {
    bp::Environment base;
    CHECK(bp::factors(base).density==1000 && bp::factors(base).wind==1000 && bp::factors(base).winter==15);
    // A CO2 air is half again as dense at the same pressure: flight gets easier.
    auto co2=base; co2.molar_mg=44010;
    CHECK(bp::factors(co2).density>1450 && bp::factors(co2).density<1600);
    CHECK(bp::design(bp::Niche::flyer,co2).flightPermille<bp::design(bp::Niche::flyer,base).flightPermille);
    auto h2=base; h2.molar_mg=2016;
    CHECK(bp::factors(h2).density<100);
    // Wind: thin air and a fast spin blow harder, thick air and a slow spin calmer.
    auto fast=base; fast.day_hours=6;
    auto slow=base; slow.day_hours=2400;
    auto thick=base; thick.pressure_Pa=500000;
    auto thin=base; thin.pressure_Pa=30000;
    CHECK(bp::factors(fast).wind>1100 && bp::factors(slow).wind<900);
    CHECK(bp::factors(thick).wind<700 && bp::factors(thin).wind>1300);
    auto set=base; set.wind_permille=2500;
    CHECK(bp::factors(set).wind==2500);
    // Winter: Earth's representative swing (10 C under a 15 C mean) changes no body; the
    // table of alternatives loses the warm-blooded ones that a winter would chill.
    auto earthSeasons=base; earthSeasons.swing_C=10;
    for (auto n:bp::niches) {
        auto a=bp::design(n,earthSeasons), b=bp::design(n,base);
        CHECK(a.options.size()<=b.options.size());
        a.options.clear(); b.options.clear();
        CHECK(bp::json(a)==bp::json(b));
    }
    // A hard continental winter: fat, stockier bodies, dormant cold-blooded walkers.
    auto cont=base; cont.temperature_C=2; cont.swing_C=25;
    const auto deer=bp::design(bp::Niche::grazer,cont);
    auto mild=cont; mild.swing_C=0;
    CHECK(deer.fatPermille>0 && deer.widthMm>bp::design(bp::Niche::grazer,mild).widthMm);
    CHECK(bp::design(bp::Niche::grazer,mild).fatPermille==0);
    // ... and insects that overwinter in the soil: a winged digger.
    const auto beetle=bp::design(bp::Niche::crawler,cont);
    CHECK(beetle.form==bp::Form::burrowing && beetle.skeleton==bp::Skeleton::exo && beetle.wingPairs==2);
    CHECK(bp::design(bp::Niche::crawler,mild).form==bp::Form::legged);
    auto tundra=base; tundra.temperature_C=-8; tundra.swing_C=20;
    CHECK(bp::design(bp::Niche::crawler,tundra).form==bp::Form::burrowing);
    // A burrower: short thick legs, small eyes, a round body, digging claws on the fore legs.
    bp::Plan digger;
    for (const auto& o:bp::options(bp::setting(bp::Niche::grazer,cont)))
        if (o.form==bp::Form::burrowing) { digger=bp::develop(bp::Niche::grazer,cont,o); break; }
    CHECK(digger.form==bp::Form::burrowing && digger.legMm<deer.legMm/2 && digger.legWidthMm>deer.legWidthMm);
    CHECK(digger.eyePermille<deer.eyePermille && digger.hornMm==0 && digger.widthMm==digger.depthMm);
    CHECK(bp::vector(digger).find("\"digits\":3")!=std::string::npos);
    // Little oxygen in a cold sea: gills lose to lungs; a flippered swimmer hauls out on shore.
    auto stale=base; stale.oxygen_permille=70; stale.temperature_C=5;
    const auto seal=bp::design(bp::Niche::swimmer,stale);
    CHECK(seal.form==bp::Form::flippered && seal.thermo==bp::Thermo::endotherm && seal.legPairs==2 && seal.finPairs==0);
    const auto sv=bp::vector(seal);
    CHECK(sv.find("\"kind\":\"limb\"")==std::string::npos && sv.find("\"kind\":\"fin\"")!=std::string::npos);
    // Without a shore there is nowhere to haul out.
    auto ocean=stale; ocean.ocean_permille=1000;
    CHECK(bp::design(bp::Niche::swimmer,ocean).form!=bp::Form::flippered);
    // Depth: a bony fish with a gas bladder pays for the water above it, a soft body does not.
    const auto deepCost=[&](bp::Form form,bp::Skeleton s,I kPa) {
        auto d=base; d.depth_kPa=kPa;
        for (const auto& o:bp::options(bp::setting(bp::Niche::swimmer,d)))
            if (o.form==form && o.skeleton==s && o.thermo==bp::Thermo::ectotherm) return o.cost;
        return I(-1);
    };
    CHECK(deepCost(bp::Form::legged,bp::Skeleton::endo,30000)>deepCost(bp::Form::legged,bp::Skeleton::endo,0)+50);
    CHECK(deepCost(bp::Form::radial,bp::Skeleton::hydro,30000)==deepCost(bp::Form::radial,bp::Skeleton::hydro,0));
    const I fishLead=deepCost(bp::Form::tentacled,bp::Skeleton::hydro,0)-deepCost(bp::Form::legged,bp::Skeleton::endo,0);
    const I deepLead=deepCost(bp::Form::tentacled,bp::Skeleton::hydro,40000)-deepCost(bp::Form::legged,bp::Skeleton::endo,40000);
    CHECK(deepLead<fishLead-50);
    // In a dim deep zone soft arms win outright (Depths.h passes each zone its pressure).
    auto abyss=base; abyss.depth_kPa=40000; abyss.light_permille=400;
    CHECK(bp::design(bp::Niche::swimmer,abyss).skeleton==bp::Skeleton::hydro);
}
void forms() {
    bp::Environment base;
    for (const auto& p:bp::fauna(base)) CHECK(p.form==bp::Form::legged && p.plates==0);
    // Heavy world: a hunter's legs carry the square-cube load; a limbless body does not.
    auto heavy=base; heavy.gravity_mg=2000;
    const auto serpent=bp::design(bp::Niche::predator,heavy);
    CHECK(serpent.form==bp::Form::limbless && serpent.legPairs==0 && serpent.lengthMm>bp::design(bp::Niche::predator,base).lengthMm);
    CHECK(bp::vector(serpent).find("\"appendages\":[]")!=std::string::npos);
    // Three g: flapping costs too much, gliding from the trees on flank membranes does not.
    auto crushing=base; crushing.gravity_mg=3000;
    const auto glider=bp::design(bp::Niche::flyer,crushing);
    CHECK(glider.form==bp::Form::gliding && glider.viable && glider.legPairs==2 && glider.wingPairs==0 && glider.wingMm>0);
    CHECK(bp::vector(glider).find("\"kind\":\"membrane\"")!=std::string::npos && !glider.beak);
    // Without trees there is nothing to glide from.
    auto barren=crushing; barren.rain_mm=0;
    CHECK(bp::design(bp::Niche::flyer,barren).form!=bp::Form::gliding);
    // Hard radiation: a hunter wears flexible armour bands instead of a rigid shell.
    auto hot=base; hot.radiation_permille=3000; hot.magnetic_permille=200;
    const auto armour=bp::design(bp::Niche::predator,hot);
    CHECK(armour.cover==bp::Cover::plates && armour.plates>=5);
    CHECK(bp::vector(armour).find("\"kind\":\"plate\"")!=std::string::npos);
    // A dark sea: soft arms that feel their way beat fish that hunt by sight.
    auto dark=base; dark.light_permille=250; dark.red_permille=900;
    const auto octo=bp::design(bp::Niche::swimmer,dark);
    CHECK(octo.form==bp::Form::tentacled && octo.skeleton==bp::Skeleton::hydro && octo.arms==10 && octo.finPairs==0);
    // Thin air, little dissolved oxygen: a drifting bell with a ring of tentacles.
    auto thin=base; thin.pressure_Pa=30000;
    const auto bell=bp::design(bp::Niche::swimmer,thin);
    CHECK(bell.form==bp::Form::radial && bell.arms>=4 && bell.eyes==0);
    CHECK(bp::vector(bell).find("\"symmetry\":\"radial\"")!=std::string::npos);
    // Every option says its form, cheapest first, and what is impossible says so.
    for (const auto& p:{serpent,glider,armour,octo,bell}) {
        CHECK(p.options.size()>=2);
        for (std::size_t i=1;i<p.options.size();++i) CHECK(p.options[i-1].cost<=p.options[i].cost);
    }
    auto impossible=base; impossible.gravity_mg=4500;
    CHECK(!bp::design(bp::Niche::flyer,impossible).viable);
    planetDrivers();
}
void plugin() {
    for (auto bad:{R"({"preset":"mars"})",R"({"gravityMilliG":-5})",R"({"niche":"grazer"})","[]"})
        invoke("bodyplan",bad,false);
    const auto world=plugins::json::parseOr(invoke("world",R"({"preset":"superEarth"})").data);
    CHECK(world["schema"].i64()==30 && world["bodyPlans"].arr.size()==5);
    CHECK(plugins::json::dump(world["bodyPlans"])==plugins::json::dump(plans(R"({"preset":"superEarth"})")));
    const auto& grazer=world["creatures"].arr[1];
    CHECK(grazer["role"].str()=="grazer" && grazer["form"]["legPairs"].i64()==3);
    // A designer asking for six-legged grazers gets them where the planet grows them.
    auto ask=[&](const char* preset) {
        return plugins::json::parseOr(invoke("world",std::string("{\"preset\":\"")+preset+
            "\",\"creatures\":[{\"role\":\"grazer\",\"legs\":6}]}").data)["design"]["requests"].arr[0]["satisfied"].boolean();
    };
    CHECK(ask("superEarth") && !ask("earth"));
}

// Body plans arise by mutation and selection from one sea-dwelling founder.
void evolved() {
    namespace ev=aiverse::genesis::evolution;
    bp::Environment earth;
    // Whatever the history, Earth's numbers end on deer, wolf, bird, insect and fish.
    for (std::uint64_t seed=0;seed<32;++seed) {
        const auto h=ev::run(earth,{seed});
        for (auto n:bp::niches) {
            const int id=h.species[std::size_t(n)];
            CHECK(id>0 && h.lines[std::size_t(id)].alive());
            CHECK(ev::topology(h.lines[std::size_t(id)].form)==ev::topology(bp::design(n,earth).options.front()));
            // Every species descends from the founder, a soft limbless swimmer.
            const auto chain=ev::ancestry(h,id);
            CHECK(chain.front()==0 && chain.size()>=2);
            CHECK(h.lines[0].niche==bp::Niche::swimmer && h.lines[0].form.cover==bp::Cover::skin);
            for (std::size_t k=1;k<chain.size();++k)
                CHECK(h.lines[std::size_t(chain[k])].born>h.lines[std::size_t(chain[k-1])].born);
        }
        CHECK(h.colonisations>=4 && h.extinctions>0 && h.mutants>h.lethal);
    }
    // Same seed, same history; another seed, another history.
    CHECK(ev::json(ev::run(earth,{3}))==ev::json(ev::run(earth,{3})));
    CHECK(ev::json(ev::run(earth,{3}))!=ev::json(ev::run(earth,{4})));
    // History matters where it can: under a hard flare star the crawler niche
    // goes to whichever armoured clade got there first. Some seeds keep a
    // shelled backboned crawler, others grow a winged arthropod.
    auto flare=earth;
    flare.radiation_permille=5000;
    std::set<std::string> crawlers;
    for (std::uint64_t seed=0;seed<16;++seed) {
        const auto h=ev::run(flare,{seed});
        crawlers.insert(ev::topology(h.lines[std::size_t(h.species[std::size_t(bp::Niche::crawler)])].form));
    }
    CHECK(crawlers.count("endo/ectotherm/shell/3/0") && crawlers.count("exo/ectotherm/shell/3/2"));
    // No ocean: life starts on the ground, and the swimmer niche stays empty.
    auto dry=earth;
    dry.ocean_permille=0;
    const auto d=ev::run(dry,{0});
    CHECK(d.lines[0].niche==bp::Niche::crawler && d.species[std::size_t(bp::Niche::swimmer)]<0);
    CHECK(!ev::fauna(dry,d)[std::size_t(bp::Niche::swimmer)].viable);
    // Fast enough to run when a world is made.
    const auto t0=std::chrono::steady_clock::now();
    for (int k=0;k<10;++k) (void)ev::run(earth,{std::uint64_t(k)});
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-t0).count();
    CHECK(ms<500);
    // The method reports the line of each plan and the survivors' tree.
    const auto reply=plugins::json::parseOr(invoke("bodyplan",R"({"preset":"earth","seed":5})").data);
    CHECK(reply["schema"].i64()==2 && reply["evolution"]["seed"].i64()==5);
    for (const auto& p:reply["plans"].arr) {
        CHECK(p["origin"].str()=="evolved" && p["ancestry"].arr.front().i64()==0);
        CHECK(p["ancestry"].arr.back().i64()==p["line"].i64());
    }
    CHECK(!reply["evolution"]["tree"].arr.empty());
    const auto cheapest=plugins::json::parseOr(invoke("bodyplan",R"({"preset":"earth","evolve":false})").data);
    CHECK(cheapest["plans"].arr[0]["origin"].str()=="cheapest" && !cheapest.find("evolution"));
    for (auto bad:{R"({"epochs":3})",R"({"seed":-1})",R"({"evolve":1})"}) invoke("bodyplan",bad,false);
    // A planned ecosystem population varies its niche's evolved species.
    const auto eco=plugins::json::parseOr(invoke("ecosystem",R"({"niche":"crawler","windows":64,"radiationPermille":5000})").data);
    CHECK(eco["evolution"]["evolved"].boolean() && eco["evolution"]["line"].i64()>0);
    const auto h0=ev::run(flare,{0});
    CHECK(eco["plan"]["skeleton"].str()==bp::name(h0.lines[std::size_t(h0.species[std::size_t(bp::Niche::crawler)])].form.skeleton));
}

// Studio history controls: timeline frames, rewind and designer interventions.
void historyControls() {
    namespace ev=aiverse::genesis::evolution;
    bp::Environment earth;
    const auto full=ev::run(earth,{3});
    // Frames do not change the history.
    ev::Settings framed{3};
    framed.frames=64;
    const auto f=ev::run(earth,framed);
    CHECK(f.lines.size()==full.lines.size() && f.species==full.species && f.mutants==full.mutants);
    CHECK(f.timeline.size()==65 && f.timeline.front().epoch==0 && f.timeline.back().epoch==1024);
    CHECK(f.timeline.back().species==full.species);
    CHECK(f.timeline.front().species[std::size_t(bp::Niche::swimmer)]==0);
    // Rewind: the state after epoch t is the full history cut at t, and a
    // frame at t names the same species as the rewound run.
    for (const auto& frame:f.timeline) {
        ev::Settings back{3};
        back.stopAt=frame.epoch;
        const auto r=ev::run(earth,back);
        CHECK(r.epoch==frame.epoch && r.species==frame.species);
        for (const auto& l:r.lines) {
            const auto& same=full.lines[std::size_t(l.id)];
            CHECK(l.born==same.born && l.parent==same.parent && l.born<=frame.epoch);
            CHECK(l.alive() ? (same.died<0 || same.died>frame.epoch) : l.died==same.died);
        }
    }
    // Pin: the fish of epoch 40 keeps its niche to the end, even against cheaper bodies.
    ev::Settings pin{3};
    pin.interventions.push_back({40,ev::Act::pin,bp::Niche::swimmer});
    const auto pinned=ev::run(earth,pin);
    CHECK(pinned.events.size()==1 && std::string(pinned.events[0].result)=="applied");
    const int fish=pinned.events[0].line;
    CHECK(fish>=0 && pinned.species[std::size_t(bp::Niche::swimmer)]==fish && pinned.lines[std::size_t(fish)].alive());
    // Mutate: add a leg pair to Earth's grazer at epoch 900; the mutant is
    // repaired to an allowed body, joins the history and loses to the deer.
    const int grazer0=full.species[std::size_t(bp::Niche::grazer)];
    ev::Settings mutate{3};
    mutate.interventions.push_back({900,ev::Act::mutate,bp::Niche::grazer,bp::Niche::grazer,ev::Change::legsUp});
    const auto m=ev::run(earth,mutate);
    CHECK(std::string(m.events[0].result)=="applied" && m.events[0].made>0);
    const auto& made=m.lines[std::size_t(m.events[0].made)];
    CHECK(made.born==900 && made.niche==bp::Niche::grazer && made.form.legPairs==3);
    CHECK(made.parent==m.events[0].line);
    // The edit's outcome: dearer than the deer it competes with, so it dies out.
    CHECK(m.events[0].rival==m.events[0].line && made.form.cost>m.events[0].rivalCost);
    CHECK(!made.alive() && made.died>900 && ev::outcome(m,m.events[0]).find("\"fate\":\"extinct\"")!=std::string::npos);
    CHECK(ev::topology(m.lines[std::size_t(m.species[std::size_t(bp::Niche::grazer)])].form)==
          ev::topology(full.lines[std::size_t(grazer0)].form));
    // Pinned once it leads, the six-legged grazer would hold its niche; here it
    // never leads, so the pin lands on the deer line.
    ev::Settings both{3};
    both.interventions.push_back({900,ev::Act::mutate,bp::Niche::grazer,bp::Niche::grazer,ev::Change::legsUp});
    both.interventions.push_back({960,ev::Act::pin,bp::Niche::grazer});
    const auto b=ev::run(earth,both);
    CHECK(std::string(b.events[1].result)=="applied" && b.species[std::size_t(bp::Niche::grazer)]==b.events[1].line);
    // Move: half the fish go ashore as crawlers at epoch 5 (before any crawler exists).
    ev::Settings move{3};
    move.interventions.push_back({5,ev::Act::move,bp::Niche::swimmer,bp::Niche::crawler});
    const auto mv=ev::run(earth,move);
    CHECK(std::string(mv.events[0].result)=="applied");
    const auto& shore=mv.lines[std::size_t(mv.events[0].made)];
    CHECK(shore.niche==bp::Niche::crawler && shore.born==5 && shore.parent==0);
    // Nothing to act on, a dry planet's sea, and acts after a rewind point.
    auto dry=earth;
    dry.ocean_permille=0;
    ev::Settings none{0};
    none.interventions.push_back({2,ev::Act::pin,bp::Niche::flyer});
    none.interventions.push_back({3,ev::Act::move,bp::Niche::crawler,bp::Niche::swimmer});
    none.interventions.push_back({600,ev::Act::pin,bp::Niche::crawler});
    none.stopAt=500;
    const auto n=ev::run(dry,none);
    CHECK(std::string(n.events[0].result)=="no-species" && std::string(n.events[1].result)=="lethal");
    CHECK(std::string(n.events[2].result)=="later" && n.epoch==500);
    // Through `world`: rewound plans, timeline and events in the reply; same request, same reply.
    const auto now=plugins::json::parseOr(invoke("world",R"({"seed":3})").data);
    const char* req=R"({"seed":3,"timeline":32,"atEpoch":96,"interventions":[{"epoch":40,"act":"pin","niche":"swimmer"},)"
                    R"({"epoch":60,"act":"mutate","niche":"swimmer","change":"cover","cover":"shell"},)"
                    R"({"epoch":200,"act":"move","niche":"swimmer","to":"crawler"}]})";
    const auto then=invoke("world",req).data;
    CHECK(then==invoke("world",req).data);
    const auto w=plugins::json::parseOr(then);
    const auto& e=w["evolution"];
    CHECK(e["atEpoch"].i64()==96 && e["timeline"].arr.size()==4 && e["timeline"].arr.back()["epoch"].i64()==96);
    CHECK(e["events"].arr.size()==3 && e["events"].arr[2]["result"].str()=="later");
    CHECK(e["events"].arr[1]["topology"].str().find("shell")!=std::string::npos);
    {
        const auto& o=e["events"].arr[1]["outcome"];
        CHECK(o["atEpoch"].i64()==96 && o.find("costDelta")!=nullptr &&
              (o["fate"].str()=="extinct")==(o["died"].i64()>=60));
        CHECK(e["events"].arr[0].find("outcome")==nullptr && e["events"].arr[2].find("outcome")==nullptr);
    }
    CHECK(e["pinned"].arr.size()==1 && !e["timelineLines"].arr.empty());
    CHECK(w["bodyPlans"].arr.size()==5 && w["bodyPlans"].arr[4]["line"].i64()==e["pinned"].arr[0].i64());
    CHECK(now["evolution"].find("timeline")==nullptr && now["evolution"].find("events")==nullptr);
    for (auto bad:{R"({"timeline":300})",R"({"atEpoch":2000})",R"({"interventions":[{"act":"pin"}]})",
                   R"({"interventions":[{"act":"move","niche":"grazer"}]})",R"({"interventions":[{"act":"pin","niche":"grazer","to":"flyer"}]})",
                   R"({"interventions":[{"act":"mutate","niche":"grazer","change":"tail"}]})",
                   R"({"interventions":[{"act":"mutate","niche":"grazer","change":"legs+","cover":"fur"}]})",
                   R"({"interventions":[{"act":"pin","niche":"grazer","epoch":0}]})"})
        invoke("world",bad,false);
}

// Histories for the numeric-mode parity test.
void histories(const char* path) {
    std::ofstream out(path);
    for (const char* r:{R"({"preset":"earth"})",R"({"preset":"redStar","seed":9})",R"({"preset":"superEarth","seed":2})",
                        R"({"radiationPermille":5000,"seed":1})",R"({"preset":"locked","seed":77})"})
        out << invoke("bodyplan",r).data << '\n';
    // Rewind, timeline and interventions in both numeric modes.
    // The world's recipes are numeric-mode simulations, so only its evolution is compared.
    const auto w=plugins::json::parseOr(invoke("world",R"({"preset":"redStar","seed":9,"timeline":16,"atEpoch":700,)"
        R"("interventions":[{"epoch":100,"act":"move","niche":"crawler","to":"flyer"},)"
        R"({"epoch":300,"act":"mutate","niche":"grazer","change":"thermo"},{"epoch":350,"act":"pin","niche":"predator"}]})").data);
    out << plugins::json::dump(w["evolution"]) << '\n';
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    if (argc==2 && std::string(argv[1])=="--vectors") {
        // One `bodyplan` reply per line, for tests/bodyplan_forms.py.
        for (const char* r:{R"({"preset":"earth"})",R"({"preset":"superEarth"})",R"({"preset":"ocean"})",
                            R"({"preset":"redStar"})",R"({"preset":"locked"})",R"({"preset":"alteredAir"})",
                            R"({"gravityMilliG":400})",R"({"gravityMilliG":3000})",R"({"temperatureC":34})",
                            R"({"temperatureC":-25})",R"({"oxygenPermille":350,"pressurePa":250000})",
                            R"({"radiationPermille":3000,"magneticPermille":200})",R"({"lightPermille":250,"redPermille":900})"})
            std::cout << invoke("bodyplan",r).data << '\n';
        return 0;
    }
    earth();
    noPresetLookup();
    otherWorlds();
    smooth();
    forms();
    plugin();
    evolved();
    historyControls();
    if (argc==2) histories(argv[1]);
    std::cout << "GENESIS body plans OK\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
