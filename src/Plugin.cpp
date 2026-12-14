#include "Morphospace.h"
#include "EcosystemReply.h"
#include "ScienceReply.h"
#include "Fauna.h"
#include "Coevolution.h"
#include "Intelligence.h"
#include "Physiology.h"
#include "Design.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <charconv>
#include <cmath>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
using plugins::json::Value;

struct Request {
    Planet planet;
    Climate climate;
    std::string preset="earth";
    Lineage lineage=Lineage::Tree;
    int generations=192;
    Mechanisms enabled{};
    CycleOptions cycle{};
    int interval=12;
};

Request read(const std::string& args,bool system,bool animal,bool physiology,bool cycle) {
    Request r;
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    // Resolve presets before individual overrides, irrespective of JSON key order.
    if (system) {
        if (obj.find("preset")) r.preset=obj["preset"].str();
        auto selected=scenario(r.preset);
        r.planet=selected.planet;
        r.climate=selected.climate;
    }
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (system && key=="preset") continue;
        if (key=="lineage") {
            if (animal) throw std::invalid_argument("Experiment selects the initial population");
            if (v.str()=="human") r.lineage=Lineage::Human;
            else if (v.str()=="deer") r.lineage=Lineage::Deer;
            else if (v.str()!="tree") throw std::invalid_argument("Expected tree, deer or human");
            continue;
        }
        if (cycle && (key=="diet" || key=="organs" || key=="movement" ||
                      key=="membranePermille" || key=="digestionPermille" || key=="transferPermille"))
            throw std::invalid_argument("No seeded lineages in coevolution");
        if (key=="diet") {
            if (v.str()=="producer") r.planet.diet=Diet::Producer;
            else if (v.str()=="grazer") r.planet.diet=Diet::Grazer;
            else if (v.str()=="predator") r.planet.diet=Diet::Predator;
            else if (v.str()=="omnivore") r.planet.diet=Diet::Omnivore;
            else throw std::invalid_argument("Unknown diet");
            continue;
        }
        int n=0;
        auto end=v.s.data()+v.s.size();
        auto parsed=std::from_chars(v.s.data(),end,n);
        if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end)
            throw std::invalid_argument("Expected integer parameter");
        if (cycle && key=="interiorPermille") r.cycle.interiorPermille=n;
        else if (cycle && key=="thresholdPermille") r.cycle.thresholdPermille=n;
        else if (cycle && key=="nicheMask") r.cycle.nicheMask=n;
        else if (cycle && key=="interval") r.interval=n;
        else if (cycle && key=="gasLayer") {
            if (n!=0 && n!=1) throw std::invalid_argument("Expected gasLayer 0 or 1");
            r.cycle.gasLayer=n;
        } else if (physiology && key=="wide") {
            if (n!=0 && n!=1) throw std::invalid_argument("Expected wide 0 or 1");
            r.planet.wide=n;
        } else if (physiology && key=="oxygenPpm") {
            if (obj.find("oxygenPermille") || n<0) throw std::invalid_argument("Expected one oxygen fraction");
            r.planet.oxygenPpm=n;
        } else if (physiology && key=="fluxMicroEarth" && n>=0) r.planet.fluxMicroEarth=n;
        else if (physiology && key=="pressurePicoPa") r.planet.pressurePicoPa=n;
        else if (physiology && (key=="organs" || key=="movement" || key=="feedback")) {
            if (n!=0 && n!=1) throw std::invalid_argument("Mechanisms accept 0 or 1");
            if (key=="organs") r.enabled.organs=n;
            if (key=="movement") r.enabled.movement=n;
            if (key=="feedback") r.enabled.feedback=n;
        } else if (key=="generations") r.generations=n;
        else if (system && key=="oceanPermille") r.climate.oceanPermille=n;
        else if (system && key=="rainMm") r.climate.rainMm=n;
        else if (system && key=="redPermille") r.climate.redPermille=n;
        else if (system && key=="radiationPermille") r.climate.radiationPermille=n;
        else if (system && key=="magneticPermille") r.climate.magneticPermille=n;
        else if (system && key=="locked") r.climate.locked=n;
        else if (key=="gravityMilliG") r.planet.gravityMilliG=n;
        else if (key=="temperatureC") r.planet.temperatureC=n;
        else if (key=="oxygenPermille") r.planet.oxygenPermille=n;
        else if (key=="lightPermille") r.planet.lightPermille=n;
        else if (key=="pressurePa") r.planet.pressurePa=n;
        else {
            r.planet.useEcology=true;
            if (key=="orbitMilliAU") r.planet.orbitMilliAU=n;
            else if (key=="eccentricityPermille") r.planet.eccentricityPermille=n;
            else if (key=="dayHours") r.planet.dayHours=n;
            else if (key=="tiltTenths") r.planet.tiltTenths=n;
            else if (key=="membranePermille") r.planet.membranePermille=n;
            else if (key=="digestionPermille") r.planet.digestionPermille=n;
            else if (key=="transferPermille") r.planet.transferPermille=n;
            else {
                r.planet.useAtmosphere=true;
                if (key=="carbonDioxidePpm") r.planet.carbonDioxidePpm=n;
                else if (key=="waterVaporPpm") r.planet.waterVaporPpm=n;
                else if (key=="argonPpm") r.planet.argonPpm=n;
                else if (key=="nitrogenPpm" && n>=0) r.planet.nitrogenPpm=n;
                else throw std::invalid_argument("Unknown or invalid gas parameter");
            }
        }
    }
    if (cycle) {
        if (!obj.find("oxygenPermille") && !obj.find("oxygenPpm")) r.planet.oxygenPpm=0;
        if (r.cycle.gasLayer && !obj.find("carbonDioxidePpm")) r.planet.carbonDioxidePpm=0;
        r.cycle.feedback=r.enabled.feedback;
    }
    if (physiology && !obj.find("wide") && !r.planet.valid()) r.planet.wide=true;
    if (cycle) {
        if (!r.planet.valid()) throw std::invalid_argument("Invalid initial atmosphere");
        r.cycle.initialOxygenPpm=r.planet.dryOxygen();
    }
    return r;
}

Value milli(Real x) {
    auto half=Real::fromRatio(1,2);
    return Value::number((x*1000+(x<Real{} ? -half : half)).toInt());
}

Value growthValue(const Growth& tree,bool includeSpread) {
    auto model=Value::object();
    model.set("leaderMm",Value::number(tree.leaderMm))
         .set("radiusMm",Value::number(tree.radiusMm))
         .set("branchCount",Value::number(tree.branchCount))
         .set("lateralMm",Value::number(tree.lateralMm))
         .set("shootsPerTwig",Value::number(tree.shootsPerTwig))
         .set("leafMm",Value::number(tree.leafMm));
    if (includeSpread) model.set("spreadingPermille",Value::number(tree.spreadingPermille));
    return model;
}

Value checkpoint(const Biosphere& b,int generation) {
    const auto& c=b.community;
    auto row=Value::object();
    row.set("generation",Value::number(generation))
       .set("waterMilli",milli(b.habitat.water))
       .set("lightMilli",milli(b.habitat.light))
       .set("temperatureMilliC",milli(b.habitat.heat))
       .set("supplyMilli",milli(b.supply))
       .set("producersMilli",milli(c.producers))
       .set("grazersMilli",milli(c.grazers))
       .set("predatorsMilli",milli(c.predators))
       .set("recyclersMilli",milli(c.recyclers))
       .set("photoShareMilli",milli(c.photoShare))
       .set("diversityMilli",milli(c.diversity))
       .set("alive",Value::number(c.alive))
       .set("branches",Value::number(c.branches))
       .set("extinct",Value::number(c.extinct));
    return row;
}

Value biosphereReply(const Request& r) {
    if (r.lineage!=Lineage::Tree || r.generations<0 || r.generations>maxGenerations)
        throw std::invalid_argument("Expected a tree scenario and 0 to 512 generations");
    World world;
    auto id=foundBiosphere(world,{r.planet,r.climate});
    auto history=Value::array();
    history.push(checkpoint(world.get<Biosphere>(id),0));
    for (int tick=1;tick<=r.generations;++tick) {
        if (!step(world,id,r.planet)) throw std::invalid_argument("Invalid biosphere step");
        if (tick%12==0 || tick==r.generations) history.push(checkpoint(world.get<Biosphere>(id),tick));
    }
    const auto& p=world.get<Population>(id);
    const auto& b=world.get<Biosphere>(id);
    const auto& c=b.community;
    auto system=checkpoint(b,p.generation);
    system.set("preset",Value::string(r.preset))
          .set("gravityMilliG",Value::number(r.planet.gravityMilliG))
          .set("oceanPermille",Value::number(b.climate.oceanPermille))
          .set("rainMm",Value::number(b.climate.rainMm))
          .set("redPermille",Value::number(b.climate.redPermille))
          .set("radiationPermille",Value::number(b.climate.radiationPermille))
          .set("magneticPermille",Value::number(b.climate.magneticPermille))
          .set("locked",Value::number(b.climate.locked))
          .set("exposureMilli",milli(b.habitat.exposure))
          .set("exchangeMilli",milli(b.cell.exchange))
          .set("upkeepMilli",milli(b.cell.upkeep))
          .set("photoMilli",milli(b.cell.photo))
          .set("reserveMilli",milli(b.cell.reserve))
          .set("membraneMilli",milli(p.membrane.mean()));
    auto lines=Value::array();
    for (int i=0;i<c.used;++i) {
        const auto& l=c.lines[i];
        auto line=Value::object();
        line.set("id",Value::number(l.id)).set("parent",Value::number(l.parent))
            .set("born",Value::number(l.born)).set("died",Value::number(l.died))
            .set("photoPermille",Value::number(l.photoPermille))
            .set("count",Value::number(communityCount(c,l.id)));
        lines.push(std::move(line));
    }
    auto result=Value::object();
    result.set("schema",Value::number(4)).set("lineage",Value::string("tree"))
          .set("generation",Value::number(p.generation))
          .set("reachMilli",milli(p.reach.mean())).set("supportMilli",milli(p.support.mean()))
          .set("allocationMilli",milli(p.allocation.mean()))
          .set("biosphere",std::move(system)).set("lines",std::move(lines))
          .set("history",std::move(history));
    if (c.alive) result.set("growth",growthValue(growthFromSupply(p,b.supply),true));
    return result;
}

Value originAnatomy(const Origins& pop) {
    auto f=originForm(pop);
    auto a=Value::object();
    a.set("segments",Value::number(f.segments));
    a.set("appendages",Value::number(f.appendages));
    a.set("sensors",Value::number(f.sensors));
    a.set("lengthMm",Value::number(f.lengthMm));
    a.set("widthMm",Value::number(f.widthMm));
    a.set("depthMm",Value::number(f.depthMm));
    a.set("reachMm",Value::number(f.reachMm));
    a.set("bilateral",Value::boolean_(f.bilateral))
     .set("limb",Value::string(name(f.limb)))
     .set("feeding",Value::string(name(f.feeding)));
    return a;
}

Value investments(const OrganBudget& x) {
    auto o=Value::object();
    o.set("digestionMilli",milli(x.digestion)).set("exchangeMilli",milli(x.exchange))
     .set("transportMilli",milli(x.transport));
    return o;
}

void physiologyFields(Value& row, World& world, Entity id, const Biosphere& b,
                      const Planet& planet) {
    const auto& pop=world.get<Origins>(id);
    const auto& step=world.get<Physiology>(id).last;
    const auto& meal=step.meal;
    const auto& c=b.community;
    auto stock=Value::object();
    int producers=0;
    for (int i=0;i<c.used;++i) producers+=communityCount(c,c.lines[i].id);
    stock.set("producers",Value::number(producers)).set("grazers",Value::number(communityCount(c,101)))
         .set("predators",Value::number(communityCount(c,102))).set("recyclers",Value::number(communityCount(c,103)))
         .set("detritus",Value::number(c.detritus));
    row.set("stocks",std::move(stock));
    if (pop.count) {
        const auto organs=organBudget(world.get<Organs>(id),originForm(pop),planet,b.habitat,Real{},Real{});
        row.set("organs",investments(organs));
    }
    if (!step.parentCount) return;
    auto costs=Value::object();
    costs.set("parentCount",Value::number(step.parentCount)).set("feeding",Value::string(name(step.feeding)))
         .set("organs",investments(step.organs)).set("foodMilli",milli(step.food))
         .set("baseMilli",milli(step.base)).set("gainMilli",milli(step.organs.gain))
         .set("upkeepMilli",milli(step.organs.upkeep)).set("movementMilli",milli(step.movement.cost))
         .set("speedMmPerSecond",milli(step.movement.speed))
         .set("oxygenDemandMilli",milli(step.movement.oxygenDemand))
         .set("capacityMilli",milli(step.movement.capacity)).set("netMilli",milli(step.net));
    auto reservation=Value::object();
    reservation.set("requested",Value::number(meal.requested)).set("taken",Value::number(meal.taken()))
               .set("detritus",Value::number(meal.detritus)).set("producers",Value::number(meal.producers))
               .set("grazers",Value::number(meal.grazers)).set("recyclers",Value::number(meal.recyclers))
               .set("returned",Value::number(meal.returned));
    costs.set("reserved",std::move(reservation));
    row.set("step",std::move(costs));
}

Value originsReply(const Request& r,bool coupled) {
    if (r.generations<0 || r.generations>maxGenerations || r.planet.diet!=Diet::Automatic)
        throw std::invalid_argument("Origins selects feeding traits over 0 to 512 generations");
    World world;
    auto environment=r.planet;
    environment.diet=Diet::Producer;
    auto habitat=foundBiosphere(world,{environment,r.climate});
    auto id=coupled ? foundPhysiology(world,r.enabled) : foundOrigins(world);
    const auto& pop=world.get<Origins>(id);
    auto& b=world.get<Biosphere>(habitat);
    auto history=Value::array();
    int loss=-1,empty=-1;
    auto record=[&]() {
        auto row=checkpoint(b,pop.generation);
        row.set("count",Value::number(pop.count)).set("energyMilli",Value::number(pop.energyMilli));
        if (coupled) physiologyFields(row,world,id,b,r.planet);
        if (pop.count>0) row.set("anatomy",originAnatomy(pop));
        history.push(std::move(row));
    };
    record();
    for (int tick=1;tick<=r.generations;++tick) {
        if (!step(world,habitat,environment)) throw std::invalid_argument("Invalid ecosystem step");
        if (coupled) advancePhysiology(world,id,b,r.planet);
        else advanceOrigins(world,id,b,r.planet);
        if (!pop.count && loss<0) loss=tick;
        // A missing focal lineage alone is not an empty biosphere. Detritus
        // is nonliving. Never infer absence from rounded relative densities.
        if (coupled && !pop.count && empty<0 && !b.community.alive &&
            !communityCount(b.community,101) && !communityCount(b.community,102) &&
            !communityCount(b.community,103)) empty=tick;
        if (tick%12==0 || tick==loss || tick==empty || tick==r.generations) record();
    }
    auto result=Value::object();
    result.set("schema",Value::number(coupled?7:6)).set("lineage",Value::string("consumer"))
          .set("experiment",Value::string(coupled?"physiology":"origins")).set("preset",Value::string(r.preset))
          .set("generation",Value::number(pop.generation)).set("extinctAt",Value::number(loss))
          .set("status",Value::string(pop.count?"living":"extinct"))
          .set("count",Value::number(pop.count)).set("energyMilli",Value::number(pop.energyMilli))
          .set("history",std::move(history));
    if (coupled) {
        if (loss>=0) result.set("emptyAt",Value::number(empty));
        auto settings=Value::object();
        settings.set("organs",Value::boolean_(r.enabled.organs))
                .set("movement",Value::boolean_(r.enabled.movement))
                .set("feedback",Value::boolean_(r.enabled.feedback));
        result.set("enabled",std::move(settings));
        const auto air=atmosphere(r.planet);
        auto forcing=Value::object();
        forcing.set("wide",Value::boolean_(r.planet.wide))
               .set("temperatureC",Value::number(r.planet.temperatureC))
               .set("gravityMilliG",Value::number(r.planet.gravityMilliG))
               .set("pressurePa",Value::number(r.planet.pressurePa))
               .set("pressurePicoPa",Value::number(r.planet.pressurePicoPa))
               .set("oxygenPpm",Value::number(air.oxygenPpm))
               .set("oxygenMilliPa",Value::number(air.oxygenMilliPa))
               .set("carbonDioxideMilliPa",Value::number(air.carbonMilliPa))
               .set("meanFluxMicroEarth",Value::number((orbitalFlux(r.planet)*1000000+Real::fromRatio(1,2)).toInt()));
        result.set("forcing",std::move(forcing));
        physiologyFields(result,world,id,b,r.planet);
    }
    if (pop.count) result.set("anatomy",originAnatomy(pop));
    return result;
}

Value faunaReply(const Request& r) {
    if (r.generations<0 || r.generations>maxGenerations ||
        (r.planet.diet!=Diet::Automatic && r.planet.diet!=Diet::Grazer))
        throw std::invalid_argument("Expected a grazer scenario and 0 to 512 generations");
    World world;
    auto environment=r.planet;
    environment.diet=Diet::Producer;
    auto habitat=foundBiosphere(world,{environment,r.climate});
    auto animal=found(world,Lineage::Deer);
    auto& p=world.get<Population>(animal);
    const auto& b=world.get<Biosphere>(habitat);
    Biosphere last=b;
    int loss=-1;
    auto history=Value::array();
    auto record=[&](int tick) {
        auto row=checkpoint(b,tick);
        row.set("grazerCount",Value::number(communityCount(b.community,101)));
        history.push(std::move(row));
    };
    record(0);
    for (int tick=1;tick<=r.generations;++tick) {
        if (!step(world,habitat,environment)) throw std::invalid_argument("Invalid ecosystem step");
        // Preserve the last living population, while the rest of the world keeps evolving.
        if (loss<0) {
            if (communityCount(b.community,101)>0) {
                advanceFauna(world,animal,b,r.planet);
                last=b;
            } else loss=tick;
        }
        if (tick%12==0 || tick==r.generations || tick==loss) record(tick);
    }
    const auto f=fauna(p,last,r.planet);
    auto anatomy=Value::object();
    anatomy.set("trunkMm",Value::number(f.trunkMm));
    anatomy.set("depthMm",Value::number(f.depthMm));
    anatomy.set("widthMm",Value::number(f.widthMm));
    anatomy.set("legMm",Value::number(f.legMm));
    anatomy.set("neckMm",Value::number(f.neckMm));
    anatomy.set("headMm",Value::number(f.headMm));
    anatomy.set("limbPermille",Value::number(f.limbPermille));
    anatomy.set("earPermille",Value::number(f.earPermille));
    anatomy.set("eyePermille",Value::number(f.eyePermille));
    anatomy.set("hornPermille",Value::number(f.hornPermille));
    anatomy.set("tailMm",Value::number(f.tailMm));
    anatomy.set("webPermille",Value::number(f.webPermille));
    anatomy.set("coatPermille",Value::number(f.coatPermille));
    auto sample=checkpoint(last,p.generation);
    sample.set("grazerCount",Value::number(communityCount(last.community,101)))
          .set("gravityMilliG",Value::number(r.planet.gravityMilliG))
          .set("redPermille",Value::number(r.climate.redPermille))
          .set("oceanPermille",Value::number(r.climate.oceanPermille))
          .set("locked",Value::number(r.climate.locked))
          .set("exposureMilli",milli(last.habitat.exposure));
    auto result=Value::object();
    result.set("schema",Value::number(5)).set("lineage",Value::string("grazer"))
          .set("bodyPlan",Value::string("deer")).set("experiment",Value::string("shared-ancestor"))
          .set("preset",Value::string(r.preset))
          .set("generation",Value::number(p.generation))
          .set("requestedGeneration",Value::number(r.generations))
          .set("extinctAt",Value::number(loss))
          .set("status",Value::string(loss<0 ? "living" : "last-survivor"))
          .set("reachMilli",milli(p.reach.mean())).set("supportMilli",milli(p.support.mean()))
          .set("allocationMilli",milli(p.allocation.mean()))
          .set("habitat",std::move(sample)).set("anatomy",std::move(anatomy))
          .set("history",std::move(history));
    return result;
}

// One planet request, one ready set of creatures. Producers come from the
// tree biosphere and grazers from the shared-ancestor fauna experiment; both
// recipes are embedded unchanged, so the existing offline bakers accept them.
// The designer brief (seed, style, creature constraints, time budget) only
// shapes the request and the art traits; see docs/world.md.
void seedPlanet(Request& r,const design::Brief& b,Value& warnings) {
    if (!b.seeded) return;
    struct Knob { const char* key; int* value; int spread; bool relative; };
    const Knob knobs[]={{"gravityMilliG",&r.planet.gravityMilliG,40,true},
                        {"temperatureC",&r.planet.temperatureC,2,false},
                        {"lightPermille",&r.planet.lightPermille,40,true},
                        {"rainMm",&r.climate.rainMm,120,true},
                        {"oceanPermille",&r.climate.oceanPermille,40,false}};
    int salt=0;
    for (const auto& k : knobs) {
        ++salt;
        if (b.pinned.count(k.key)) continue;
        const int before=*k.value;
        const int d=design::offset(design::hash(b.seed,0x504c414e,salt),k.spread);
        *k.value=k.relative ? design::scaled(before,1000+d) : before+d;
        if (std::string(k.key)=="oceanPermille") *k.value=std::clamp(*k.value,0,1000);
        if (!r.planet.valid() || !r.climate.valid()) {
            *k.value=before;
            warnings.push(Value::string(std::string("seed kept ")+k.key+" unchanged to stay in the valid range"));
        }
    }
}

Value worldReply(Request r,const design::Brief& b) {
    using namespace design;
    if (r.lineage!=Lineage::Tree || r.planet.diet!=Diet::Automatic)
        throw std::invalid_argument("World selects its own lineages and diets");
    if (r.generations<0 || r.generations>maxGenerations)
        throw std::invalid_argument("Expected 0 to 512 generations");
    auto warnings=Value::array();
    seedPlanet(r,b,warnings);
    // Time budget: drop extra species first, then simulated generations.
    std::vector<int> made;
    for (const auto& w : b.wants) made.push_back(w.count);
    auto bakeMs=[&](std::size_t i){ return b.wants[i].role==Role::Producer ? treeBakeMs : faunaBakeMs; };
    auto estimate=[&](int gens) {
        long long ms=((long long)gens*simMicrosPerGeneration+999)/1000;
        for (std::size_t i=0;i<made.size();++i) ms+=(long long)made[i]*bakeMs(i);
        return ms;
    };
    const int requested=r.generations;
    bool clipped=false;
    if (b.budgetMs) {
        for (std::size_t i=made.size();i-- && estimate(r.generations)>b.budgetMs;)
            while (made[i]>1 && estimate(r.generations)>b.budgetMs) { --made[i]; clipped=true; }
        if (estimate(r.generations)>b.budgetMs) {
            const long long bakes=estimate(0);
            const long long left=b.budgetMs-bakes;
            // Fewer generations only help when the bakes alone fit.
            if (left>0) {
                const int gens=int(std::min<long long>(r.generations,left*1000/simMicrosPerGeneration));
                if (gens<r.generations) { r.generations=gens; clipped=true; }
            } else warnings.push(Value::string("budgetMs is below the minimal set of one creature per request"));
        }
    }
    auto flora=biosphereReply(r);
    auto grazer=faunaReply(r);
    const auto& system=flora["biosphere"];
    const bool plants=system["alive"].i64()>0;
    const bool animals=grazer["status"].str()=="living";
    auto planet=Value::object();
    planet.set("gravityMilliG",Value::number(r.planet.gravityMilliG))
          .set("temperatureC",Value::number(r.planet.temperatureC))
          .set("oxygenPermille",Value::number(r.planet.oxygenPermille))
          .set("pressurePa",Value::number(r.planet.pressurePa))
          .set("lightPermille",Value::number(r.planet.lightPermille))
          .set("oceanPermille",Value::number(r.climate.oceanPermille))
          .set("rainMm",Value::number(r.climate.rainMm))
          .set("redPermille",Value::number(r.climate.redPermille))
          .set("radiationPermille",Value::number(r.climate.radiationPermille))
          .set("magneticPermille",Value::number(r.climate.magneticPermille))
          .set("locked",Value::number(r.climate.locked));
    auto community=Value::object();
    for (auto key : {"producersMilli","grazersMilli","predatorsMilli","recyclersMilli",
                     "diversityMilli","alive","branches","extinct"})
        community.set(key,system[key]);
    const bool predators=system["predatorsMilli"].i64()>0;
    const auto look=styleLook(b.style);
    auto creatures=Value::array();
    auto requests=Value::array();
    int serial[3]={0,0,0};
    for (std::size_t e=0;e<b.wants.size();++e) {
        const auto& w=b.wants[e];
        const bool tree=w.role==Role::Producer;
        auto unmet=Value::array();
        int produced=0;
        if (made[e]<w.count) unmet.push(Value::string("budget allowed "+std::to_string(made[e])+" of "+std::to_string(w.count)));
        if (w.legs>=0 && (tree ? w.legs!=0 : w.legs!=4))
            unmet.push(Value::string(tree ? "producers have no legs" : "only 4-legged bodies are available"));
        if (tree && !plants) unmet.push(Value::string("no living producers on this planet"));
        if (w.role==Role::Predator && !predators)
            warnings.push(Value::string("the community has no predators; predator bodies are design-only"));
        const bool possible=!(tree && !plants);
        for (int v=0;possible && v<made[e];++v) {
            const int index=serial[int(w.role)]++;
            const auto h=hash(b.seed,int(w.role)+1,e,v);
            Traits t=tree ? treeTraits(flora["growth"]) : faunaTraits(grazer["anatomy"]);
            if (w.role==Role::Predator) derivePredator(t);
            auto adjusted=Value::array();
            // Species variation: the first species of a role stays the simulated one
            // unless a seed is given; further species vary proportions by up to 12%.
            if (b.seeded || index>0) {
                int salt=0;
                for (auto& x : t) {
                    const int spread=x.length ? 120 : 100;
                    x.value=scaled(x.value,1000+offset(hash(h,++salt),index>0 ? spread : spread/3));
                }
            }
            for (const auto& f : styleFactors(b.style,tree)) at(t,f.key)=scaled(at(t,f.key),f.permille);
            if (b.style=="alien" && !tree) at(t,"webPermille")=std::max(at(t,"webPermille"),500);
            clampTraits(t,tree);
            auto fit=[&](const char* why) {
                const int size=sizeMm(t,tree);
                int target=size;
                if (w.maxSizeMm && size>w.maxSizeMm) target=w.maxSizeMm;
                if (w.minSizeMm && size<w.minSizeMm) target=w.minSizeMm;
                if (target==size) return;
                const int p=std::clamp(int((long long)target*1000/std::max(1,size)),250,4000);
                scaleLengths(t,p);
                adjusted.push(Value::string(std::string(why)+" scaled "+std::to_string(p)+" permille"));
            };
            fit("size");
            if (!tree) {
                // Threat: soften or harden features first, then size within its limits.
                if (scary(t,w.role)>w.scaryMax) {
                    if (at(t,"hornPermille")>0) { at(t,"hornPermille")=0; adjusted.push(Value::string("horns removed")); }
                    if (scary(t,w.role)>w.scaryMax) {
                        const int need=(scary(t,w.role)-w.scaryMax)*4;
                        const int eye=std::min(1600,at(t,"eyePermille")+need);
                        if (eye>at(t,"eyePermille")) { at(t,"eyePermille")=eye; adjusted.push(Value::string("eyes enlarged")); }
                    }
                    for (int step=0;step<12 && scary(t,w.role)>w.scaryMax;++step) {
                        const int floor=std::max(w.minSizeMm,1);
                        if (sizeMm(t,false)*900/1000<floor) break;
                        scaleLengths(t,900);
                        if (step==0) adjusted.push(Value::string("body made smaller"));
                    }
                }
                if (scary(t,w.role)<w.scaryMin) {
                    at(t,"hornPermille")=std::max(at(t,"hornPermille"),w.role==Role::Predator ? 0 : 700);
                    const int need=(w.scaryMin-scary(t,w.role))*4;
                    at(t,"eyePermille")=std::max(700,at(t,"eyePermille")-need);
                    adjusted.push(Value::string("features sharpened"));
                    for (int step=0;step<12 && scary(t,w.role)<w.scaryMin;++step) {
                        if (w.maxSizeMm && sizeMm(t,false)*1100/1000>w.maxSizeMm) break;
                        scaleLengths(t,1100);
                        if (step==0) adjusted.push(Value::string("body made larger"));
                    }
                }
            }
            const int size=sizeMm(t,tree);
            const int threat=scary(t,w.role);
            if ((w.minSizeMm && size<w.minSizeMm) || (w.maxSizeMm && size>w.maxSizeMm)) {
                unmet.push(Value::string("species "+std::to_string(index)+" size "+std::to_string(size)+" mm out of range"));
            }
            if (!tree && (threat<w.scaryMin || threat>w.scaryMax)) {
                unmet.push(Value::string("species "+std::to_string(index)+" scary "+std::to_string(threat)+" outside "+w.scary));
            }
            const auto& source=tree ? flora : grazer;
            auto c=Value::object();
            c.set("role",Value::string(roleName(w.role)))
             .set("bodyPlan",Value::string(tree ? "tree" : "deer"))
             .set("method",Value::string(tree ? "biosphere" : "fauna"))
             .set("species",Value::string(std::string(roleName(w.role))+"-"+std::to_string(index)))
             .set("name",Value::string(speciesName(hash(b.seed,0x4e414d45,int(w.role),index))))
             .set("variant",Value::number(index))
             .set("bakeSeed",Value::number(b.seeded || index>0 ? std::int64_t(hash(h,0x42414b45)%4294967296ull) : 17))
             .set("status",Value::string(tree ? "living" : w.role==Role::Predator && !predators ? "design-only" : grazer["status"].str()))
             .set("generation",source["generation"]);
            if (w.role==Role::Grazer) c.set("count",grazer["habitat"]["grazerCount"]);
            if (w.role==Role::Predator) c.set("derived",Value::string("grazer"));
            c.set("sizeMm",Value::number(size));
            if (!tree) c.set("scaryPermille",Value::number(threat));
            c.set("traits",traitsValue(t));
            if (look.permille) {
                auto l=Value::object();
                auto rgb=Value::array();
                rgb.push(Value::number(look.r)).push(Value::number(look.g)).push(Value::number(look.b));
                l.set("tintRgb",std::move(rgb)).set("tintPermille",Value::number(look.permille));
                c.set("look",std::move(l));
            }
            c.set("adjusted",std::move(adjusted)).set("recipe",source);
            creatures.push(std::move(c));
            ++produced;
        }
        auto q=Value::object();
        q.set("role",Value::string(roleName(w.role))).set("count",Value::number(w.count))
         .set("made",Value::number(produced)).set("satisfied",Value::boolean_(unmet.arr.empty()))
         .set("unmet",std::move(unmet));
        requests.push(std::move(q));
    }
    auto budget=Value::object();
    budget.set("budgetMs",Value::number(b.budgetMs)).set("estimatedMs",Value::number(estimate(r.generations)))
          .set("generations",Value::number(r.generations)).set("clipped",Value::boolean_(clipped));
    auto brief=Value::object();
    brief.set("seed",Value::number(std::int64_t(b.seed))).set("seeded",Value::boolean_(b.seeded))
         .set("style",Value::string(b.style)).set("budget",std::move(budget))
         .set("requests",std::move(requests)).set("warnings",std::move(warnings));
    auto result=Value::object();
    result.set("schema",Value::number(27)).set("experiment",Value::string("world"))
          .set("preset",Value::string(r.preset))
          .set("requestedGeneration",Value::number(requested))
          .set("status",Value::string(animals ? "living" : plants ? "plants-only" : "barren"))
          .set("planet",std::move(planet)).set("community",std::move(community))
          .set("design",std::move(brief))
          .set("creatures",std::move(creatures));
    return result;
}

Value cycleReply(const Request& r) {
    if (r.generations<0 || r.generations>maxGenerations || r.interval<1 || r.interval>maxGenerations)
        throw std::invalid_argument("Expected 0..512 steps and sampling interval 1..512");
    World world;
    const auto id=foundCoevolution(world,{r.planet,r.climate},r.cycle);
    const auto& run=world.get<Coevolution>(id);
    const auto& p=world.get<PlanetCycle>(id);
    const auto& pre=world.get<Emergence>(id);
    const auto& life=world.get<Alternatives>(id);
    const auto& h=p.conditions;
    auto history=Value::array();
    int total=0;
    for (int tick=0;tick<=r.generations;++tick) {
        if (tick) advanceCoevolution(world,id);
        bool event=false;
        for (int i=0;i<nicheCount;++i)
            event|=pre.sites[i].bornAt==tick || life.lines[i].extinctAt==tick;
        if (tick%r.interval && tick!=r.generations && !event) continue;
        auto lines=Value::array();
        constexpr const char* names[]={"photo","chemo","cloud"};
        total=0;
        for (int i=0;i<nicheCount;++i) {
            const auto& site=pre.sites[i];
            const auto& line=life.lines[i];
            auto entry=Value::object();
            const auto count=alternativeCount(life,i);
            total+=count;
            entry.set("name",Value::string(names[i])).set("count",Value::number(count))
                 .set("stage",Value::number(site.stage)).set("progressMilli",milli(site.progress))
                 .set("resourceMilli",milli(site.resource)).set("energyMilli",milli(site.energy))
                 .set("sustained",Value::number(site.sustained))
                 .set("bornAt",Value::number(site.bornAt)).set("extinctAt",Value::number(line.extinctAt))
                 .set("investmentMilli",milli(line.investment));
            lines.push(std::move(entry));
        }
        auto row=Value::object();
        row.set("tick",Value::number(tick)).set("temperatureMilliC",milli(h.temperature))
           .set("internalMilli",milli(h.internal)).set("lightMilli",milli(h.light))
           .set("waterMilli",milli(h.water)).set("cloudsMilli",milli(h.clouds))
           .set("nutrientsMilli",milli(h.nutrients)).set("stressMilli",milli(h.stress))
           .set("consumedMilli",milli(p.consumed)).set("recycledMilli",milli(p.recycled))
           .set("oxygenPpm",Value::number(h.oxygenPpm)).set("carbonDioxidePpm",Value::number(h.carbonDioxidePpm))
           .set("fixedPpm",Value::number(p.fixedPpm)).set("respiredPpm",Value::number(p.respiredPpm))
           .set("lostOxygenPpm",Value::number(p.lostOxygenPpm)).set("lostCarbonPpm",Value::number(p.lostCarbonPpm))
           .set("releasedCarbonPpm",Value::number(p.releasedCarbonPpm))
           .set("requestedFixationPpm",Value::number(run.pending.fixationPpm))
           .set("requestedRespirationPpm",Value::number(run.pending.respirationPpm))
           .set("lines",std::move(lines));
        history.push(std::move(row));
    }
    auto result=Value::object();
    result.set("schema",Value::number(8)).set("experiment",Value::string("coevolution"))
          .set("generation",Value::number(p.tick)).set("preset",Value::string(r.preset))
          .set("firstLife",Value::number(run.firstLife)).set("count",Value::number(total))
          .set("gasLayer",Value::boolean_(r.cycle.gasLayer)).set("feedback",Value::boolean_(r.cycle.feedback))
          .set("interiorPermille",Value::number(r.cycle.interiorPermille))
          .set("thresholdPermille",Value::number(r.cycle.thresholdPermille))
          .set("nicheMask",Value::number(r.cycle.nicheMask)).set("interval",Value::number(r.interval))
          .set("status",Value::string(total ? "living" : run.firstLife<0 ? "never-emerged" : "extinct"))
          .set("history",std::move(history));
    return result;
}

class GenesisPlugin final : public plugins::NativePlugin {
    void call(const std::string& method,const std::string& args,plugins::Reply reply) override {
        if (method=="init" || method=="lifecycle") return reply.ok();
        const bool diagnostic=method=="oceanAlkalinity" || method=="seaIceBrine" || method=="coldAlkalinity" || method=="openWaterCO2" ||
                              method=="atmosphericColumn" || method=="marineAlkalinity" || method=="earthSeason";
        if (method!="morphospace" && method!="ecosystem" && !diagnostic && method!="simulate" && method!="generate" && method!="anatomy" && method!="grow" && method!="biosphere" && method!="fauna" && method!="world" && method!="origins" && method!="physiology" && method!="coevolution" && method!="intelligence" && method!="elements" && method!="chemistry" && method!="geochemistry" && method!="planetHistory" && method!="earthHistory" && method!="earthSystem" && method!="earthCirculation" && method!="earthTransitions" && method!="earthComplexity" && method!="earthCarbon" && method!="earthOrigins" && method!="earthPrebiotic" && method!="earthProcesses" && method!="earthOcean" && method!="earthCoupled" && method!="earthColdOcean" && method!="earthOceanBalance") return reply.fail("Unknown GENESIS method");
        try {
            if (method=="morphospace") return reply.ok(morphospace::reply(args));
            if (method=="ecosystem") return reply.ok(ecosystem::bridge::reply(args));
            if (diagnostic) return reply.ok(science::reply(method,args));
            if (method=="earthOceanBalance") return reply.ok(earthOceanBalanceReply(args));
            if (method=="earthColdOcean") return reply.ok(earthColdOceanReply(args));
            if (method=="earthCoupled") return reply.ok(earthCoupledReply(args));
            if (method=="earthOcean") return reply.ok(earthOceanReply(args));
            if (method=="earthProcesses") return reply.ok(earthProcessesReply(args));
            if (method=="earthPrebiotic") return reply.ok(earthPrebioticReply(args));
            if (method=="earthOrigins") return reply.ok(earthOriginsReply(args));
            if (method=="earthCarbon") return reply.ok(earthCarbonReply(args));
            if (method=="earthComplexity") return reply.ok(earthComplexityReply(args));
            if (method=="earthTransitions") return reply.ok(earthTransitionsReply(args));
            if (method=="earthCirculation") return reply.ok(earthCirculationReply(args));
            if (method=="earthSystem") return reply.ok(earthSystemReply(args));
            if (method=="earthHistory") return reply.ok(earthHistoryReply(args));
            if (method=="chemistry") return reply.ok(chemistryReply(args));
            if (method=="intelligence" || method=="elements" || method=="geochemistry" || method=="planetHistory")
                return reply.ok(intelligenceReply(args,method=="elements",method=="geochemistry" || method=="planetHistory",method=="planetHistory"));
            if (method=="world") {
                auto brief=design::split(args);
                auto r=read(brief.planet,true,true,false,false);
                return reply.ok(plugins::json::dump(worldReply(r,brief.brief)));
            }
            const bool cycle=method=="coevolution";
            const bool coupled=method=="physiology" || cycle;
            const bool consumer=method=="fauna" || method=="origins" || coupled;
            auto r=read(args,method=="biosphere" || consumer,consumer,coupled,cycle);
            if (cycle) return reply.ok(plugins::json::dump(cycleReply(r)));
            if (method=="origins" || coupled) return reply.ok(plugins::json::dump(originsReply(r,coupled)));

            if (method=="fauna") return reply.ok(plugins::json::dump(faunaReply(r)));
            if (method=="biosphere") return reply.ok(plugins::json::dump(biosphereReply(r)));
            if (method=="grow") r.planet.useEcology=true;
            const auto p=simulate(r.lineage,r.planet,r.generations);
            auto result=Value::object();
            result.set("schema",Value::number(1)).set("lineage",Value::string(name(p.lineage)))
                  .set("generation",Value::number(p.generation))
                  .set("reachMilli",milli(p.reach.mean())).set("supportMilli",milli(p.support.mean()));
            if (method=="generate" || method=="anatomy") {
                const auto weights=morphs(p);
                auto target=Value::object();
                target.set("GenesisShort",Value::number(weights.shortReach))
                      .set("GenesisTall",Value::number(weights.longReach))
                      .set("GenesisLight",Value::number(weights.lightSupport))
                      .set("GenesisHeavy",Value::number(weights.heavySupport));
                result.set("morphPermille",std::move(target));
                const auto shape=profile(p);
                auto scale=[](float v){return Value::number(std::lround(10000*v));};
                result.set("height10000",scale(shape.height)).set("width10000",scale(shape.width))
                      .set("taper10000",scale(shape.taper));
                if (method=="anatomy") {
                    auto stations=Value::array();
                    for (const auto& zone : anatomy(p)) {
                        auto station=Value::object();
                        station.set("name",Value::string(zone.name))
                               .set("level",scale(zone.level)).set("stretch",scale(zone.stretch))
                               .set("width",scale(zone.width)).set("depth",scale(zone.depth));
                        stations.push(std::move(station));
                    }
                    result.set("schema",Value::number(2)).set("stations",std::move(stations))
                          .set("allocationMilli",milli(p.allocation.mean()));
                }
            }
            if (method=="grow") {
                const auto tree=growth(p,r.planet);
                auto model=growthValue(tree,r.planet.atmospheric());
                result.set("schema",Value::number(3)).set("growth",std::move(model))
                      .set("allocationMilli",milli(p.allocation.mean()));
            }
            if (r.planet.atmospheric()) {
                auto air=atmosphere(r.planet);
                auto gas=Value::object();
                gas.set("oxygenPpm",Value::number(air.oxygenPpm))
                   .set("nitrogenPpm",Value::number(air.nitrogenPpm))
                   .set("carbonDioxidePpm",Value::number(r.planet.carbonDioxidePpm))
                   .set("argonPpm",Value::number(r.planet.argonPpm))
                   .set("waterVaporPpm",Value::number(r.planet.waterVaporPpm))
                   .set("oxygenMilliPa",Value::number(air.oxygenMilliPa))
                   .set("carbonDioxideMilliPa",Value::number(air.carbonMilliPa))
                   .set("waterVaporMilliPa",Value::number(air.vaporMilliPa))
                   .set("productivityMilli",milli(air.productivity));
                if (p.lineage==Lineage::Tree) {
                    const auto share=milli(p.spreadingShare);
                    gas.set("spreadingPermille",share)
                       .set("compactPermille",Value::number(1000-share.i64()));
                }
                result.set("atmosphere",std::move(gas));
            }
            if (r.planet.ecology()) {
                auto b=budget(p,r.planet);
                auto flow=Value::object();
                flow.set("diet",Value::string(b.diet==Diet::Producer ? "producer" :
                         b.diet==Diet::Grazer ? "grazer" : b.diet==Diet::Predator ? "predator" : "omnivore"))
                    .set("perihelionMilliAU",milli(b.nearAU)).set("aphelionMilliAU",milli(b.farAU))
                    .set("meanFluxMilli",milli(b.flux)).set("plantMilli",milli(b.plants))
                    .set("herbivoreMilli",milli(b.herbivores)).set("foodMilli",milli(b.food))
                    .set("absorptionMilli",milli(b.absorption)).set("exchangeMilli",milli(b.exchange))
                    .set("energyMilli",milli(b.energy)).set("membraneMilli",milli(p.membrane.mean()))
                    .set("digestionMilli",milli(p.digestion.mean()));
                result.set("ecology",std::move(flow));
            }
            reply.ok(plugins::json::dump(result));
        } catch (const std::exception& e) {
            reply.fail(e.what());
        }
    }
};
AIVERSE_PLUGIN("genesis", GenesisPlugin);
} // namespace
} // namespace aiverse::genesis
