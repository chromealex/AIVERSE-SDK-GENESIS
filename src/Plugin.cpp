#include "Api.h"
#include "Morphospace.h"
#include "EcosystemReply.h"
#include "Fauna.h"
#include "Origins.h"
#include "Physiology.h"
#include "Design.h"
#include "Gait.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "PlantPlan.h"
#include "Biome.h"
#include "History.h"
#include "Atlas.h"
#include "Voice.h"
#include "Symbiosis.h"
#include "Depths.h"
#include "Microfauna.h"
#include "Sapience.h"
#include "Coat.h"
#include "WildFlora.h"
#include "Wildlife.h"
#include "ExoplanetReply.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <charconv>
#include <cmath>
#include <map>
#include <set>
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
};

Request read(const std::string& args,bool system,bool animal,bool physiology) {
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
        if (physiology && key=="wide") {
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
        else if (key=="photosynthesisEdgeNm") r.climate.edgeNm=n;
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
                else throw std::invalid_argument("Unknown or invalid parameter: "+key);
            }
        }
    }
    if (physiology && !obj.find("wide") && !r.planet.valid()) r.planet.wide=true;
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

// Planet parameters of a request, for the body-plan model.
bodyplan::Environment environment(const Request& r) {
    bodyplan::Environment e;
    e.gravity_mg=r.planet.gravityMilliG;
    e.pressure_Pa=r.planet.pressurePa;
    e.oxygen_permille=r.planet.dryOxygen()/1000;
    e.temperature_C=r.planet.temperatureC;
    e.light_permille=r.planet.lightPermille;
    e.carbon_ppm=r.planet.carbonDioxidePpm;
    e.red_permille=r.climate.redPermille;
    e.radiation_permille=r.climate.radiationPermille;
    e.magnetic_permille=r.climate.magneticPermille;
    e.ocean_permille=r.climate.oceanPermille;
    e.rain_mm=r.climate.rainMm;
    e.locked=r.climate.locked ? 1 : 0;
    e.edge_nm=r.climate.edgeNm;
    const int nitrogen=r.planet.nitrogenPpm>=0 ? r.planet.nitrogenPpm
        : 1000000-r.planet.dryOxygen()-r.planet.argonPpm-r.planet.carbonDioxidePpm;
    e.nitrogen_permille=std::max(nitrogen,0)/1000;
    // Mean molar mass of the dry air (mg/mol); Earth's request gives 28 968.
    const std::int64_t o2=r.planet.dryOxygen(), co2=r.planet.carbonDioxidePpm, ar=r.planet.argonPpm;
    const std::int64_t n2=std::max<std::int64_t>(nitrogen,0), total=std::max<std::int64_t>(o2+co2+ar+n2,1);
    e.molar_mg=(o2*31999+co2*44010+ar*39948+n2*28013)/total;
    e.day_hours=r.planet.dayHours;
    // Annual swing of a representative place: tilt drives it, the sea damps it.
    // Earth's 23.4 degrees and 71 % ocean give 10 C (winter 5 C under a 15 C mean).
    e.swing_C=r.climate.locked ? 0
        : std::int64_t(r.planet.seasonalTilt())*10*(1000-std::int64_t(r.climate.oceanPermille)/2)/(234*645);
    return e;
}

// The planet's animals: each niche's plan grown on the body of its dominant
// evolved line (Evolution.h), or with evolve off the cheapest-plan reference.
struct Animals {
    std::vector<bodyplan::Plan> plans;
    evolution::History history;
    bool evolved=true;
};
Animals evolveAnimals(const bodyplan::Environment& e,const evolution::Settings& s,bool evolve=true) {
    Animals a;
    a.evolved=evolve;
    if (!evolve) { a.plans=bodyplan::fauna(e); return a; }
    a.history=evolution::run(e,s);
    a.plans=evolution::fauna(e,a.history);
    return a;
}

// One niche plan with its morphospace/1 vector (genes at the plan) and, when
// it evolved, the line that carries it and that line's ancestors.
Value planValue(const bodyplan::Plan& p,const Animals* a=nullptr) {
    auto v=plugins::json::parseOr(bodyplan::json(p));
    v.set("vector",plugins::json::parseOr(bodyplan::vector(p)));
    if (a) {
        const int id=a->evolved ? a->history.species[std::size_t(p.niche)] : -1;
        v.set("origin",Value::string(!a->evolved ? "cheapest" : id>=0 ? "evolved" : "unoccupied"));
        if (id>=0) {
            auto chain=Value::array();
            for (int k:evolution::ancestry(a->history,id)) chain.push(Value::number(k));
            v.set("line",Value::number(id)).set("ancestry",std::move(chain));
        }
    }
    return v;
}

Value bodyPlans(const Animals& a) {
    auto out=Value::array();
    for (const auto& p : a.plans) out.push(planValue(p,&a));
    return out;
}
Value evolutionValue(const Animals& a) {
    return plugins::json::parseOr(a.evolved ? evolution::json(a.history) : std::string("{}"));
}

// One vegetation layer's plan with its morphospace/1 plant vector.
Value plantValue(const plantplan::Plan& p) {
    auto v=plugins::json::parseOr(plantplan::json(p));
    v.set("vector",plugins::json::parseOr(plantplan::vector(p)));
    return v;
}

Value plantPlans(const std::vector<plantplan::Plan>& plans) {
    auto a=Value::array();
    for (const auto& p : plans) a.push(plantValue(p));
    return a;
}

// The tallest layer that grows here stands for the producer species.
const plantplan::Plan* tallestPlant(const std::vector<plantplan::Plan>& plans) {
    for (const auto& p : plans) if (p.viable && p.layer!=plantplan::Layer::aquatic) return &p;
    return nullptr;
}

Value plantplanReply(const Request& r) {
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    const auto plans=plantplan::flora(environment(r));
    auto result=Value::object();
    result.set("schema",Value::number(1)).set("experiment",Value::string("plantplan"))
          .set("preset",Value::string(r.preset)).set("plans",plantPlans(plans));
    return result;
}

struct EvolutionArgs { std::uint64_t seed=0; int epochs=1024; bool evolve=true; };

// Splits the evolution keys (seed, epochs, evolve) off a `bodyplan` request.
std::string evolutionArgs(const std::string& args,EvolutionArgs& out) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="evolve") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected evolve true or false");
            out.evolve=v.b;
        } else if (key=="seed" || key=="epochs") {
            long long n=-1;
            auto end=v.s.data()+v.s.size();
            auto parsed=std::from_chars(v.s.data(),end,n);
            if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end)
                throw std::invalid_argument("Expected integer "+key);
            if (key=="seed") {
                if (n<0 || n>4294967295LL) throw std::invalid_argument("Expected seed 0..4294967295");
                out.seed=std::uint64_t(n);
            } else {
                if (n<16 || n>16384) throw std::invalid_argument("Expected epochs 16..16384");
                out.epochs=int(n);
            }
        } else rest.set(key,v);
    }
    return plugins::json::dump(rest);
}

Value bodyplanReply(const Request& r,const EvolutionArgs& x) {
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    const auto a=evolveAnimals(environment(r),{x.seed,x.epochs},x.evolve);
    auto result=Value::object();
    result.set("schema",Value::number(2)).set("experiment",Value::string("bodyplan"))
          .set("preset",Value::string(r.preset)).set("plans",bodyPlans(a));
    if (a.evolved) result.set("evolution",evolutionValue(a));
    return result;
}

// An integer key of a request, in [lo, hi].
long long integerKey(const Value& v,const std::string& key,long long lo,long long hi) {
    long long n=-1;
    auto end=v.s.data()+v.s.size();
    auto parsed=std::from_chars(v.s.data(),end,n);
    if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end || n<lo || n>hi)
        throw std::invalid_argument("Expected integer "+key+" "+std::to_string(lo)+".."+std::to_string(hi));
    return n;
}

// The planet history keys (History.h): seed, epochs, events.
struct HistoryArgs { history::Settings settings; bool evolve=false; bool full=false; };
history::Event eventArg(const Value& v) {
    if (!v.isObject()) throw std::invalid_argument("Expected an event object");
    history::Event ev;
    bool typed=false, timed=false;
    for (const auto& [key,x] : v.obj) {
        if (v.find(key)!=&x) throw std::invalid_argument("Duplicate event key");
        if (key=="type") {
            if (x.type!=Value::Type::String || !history::kind(x.s,ev.kind))
                throw std::invalid_argument("Expected event type drought, eruption or glaciation");
            typed=true;
        } else if (key=="epoch") { ev.epoch=int(integerKey(x,"event epoch",1,16384)); timed=true; }
        else if (key=="length") ev.length=int(integerKey(x,"event length",1,4096));
        else if (key=="strengthPermille") ev.strengthPermille=integerKey(x,"event strengthPermille",0,2000);
        else throw std::invalid_argument("Unknown event key "+key);
    }
    if (!typed || !timed) throw std::invalid_argument("An event needs type and epoch");
    return ev;
}
// Splits the history keys off a planet request; the rest goes to read().
std::string historyArgs(const std::string& args,HistoryArgs& out,bool biomes) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="plans") {
            if (v.type!=Value::Type::Number || (v.s!="0" && v.s!="1")) throw std::invalid_argument("Expected plans 0 or 1");
            out.full=v.s=="1";
        } else if (biomes && key=="evolve") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected evolve true or false");
            out.evolve=v.b;
        } else if (key=="seed") out.settings.seed=std::uint64_t(integerKey(v,"seed",0,4294967295LL));
        else if (key=="epochs") out.settings.epochs=int(integerKey(v,"epochs",64,16384));
        else if (key=="events") {
            if (v.type==Value::Type::String && (v.s=="auto" || v.s=="none")) {
                out.settings.autoEvents=v.s=="auto";
                out.settings.events.clear();
            } else if (v.isArray()) {
                if (v.arr.size()>32) throw std::invalid_argument("Expected at most 32 events");
                out.settings.autoEvents=false;
                for (const auto& e : v.arr) out.settings.events.push_back(eventArg(e));
            } else throw std::invalid_argument("Expected events \"auto\", \"none\" or an array");
        } else rest.set(key,v);
    }
    if (biomes && !out.evolve && (obj.find("seed") || obj.find("epochs") || obj.find("events")))
        throw std::invalid_argument("seed, epochs and events need evolve true");
    return plugins::json::dump(rest);
}
biome::Planet biomePlanet(const std::string& rest,std::string& preset) {
    const auto r=read(rest,true,true,true);
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    biome::Planet p;
    p.env=environment(r);
    p.tiltTenths=r.planet.tiltTenths;
    p.dayHours=r.planet.dayHours;
    p.orbitMilliAU=r.planet.orbitMilliAU;
    p.eccentricityPermille=r.planet.eccentricityPermille;
    preset=r.preset;
    return p;
}

// Biomes of one planet: climate cells, biome kinds, their life, food webs and
// links. With evolve, every biome's animals are its own evolved lines.
std::string biomesReply(const std::string& args) {
    HistoryArgs x;
    std::string preset;
    const auto p=biomePlanet(historyArgs(args,x,true),preset);
    auto atlas=biome::atlas(p);
    if (x.evolve) atlas=history::atlas(p,history::run(p,atlas,x.settings));
    return "{\"schema\":1,\"experiment\":\"biomes\",\"preset\":\""+preset+"\","+biome::json(atlas,x.full).substr(1);
}

std::string base64(const std::string& bytes) {
    static constexpr char digits[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size()+2)/3*4);
    for (std::size_t i=0;i<bytes.size();i+=3) {
        std::uint32_t v=0;
        for (std::size_t k=0;k<3;++k) v=v<<8|(i+k<bytes.size() ? std::uint32_t(static_cast<unsigned char>(bytes[i+k])) : 0u);
        for (std::size_t k=0;k<4;++k) out.push_back(i+k>bytes.size() ? '=' : digits[v>>(18-6*k)&63]);
    }
    return out;
}

Value draftMesh(const wildlife::Draft& d,int body) {
    // The layout of a Studio draft mesh: whole numbers, and a colour for every face by its part.
    auto positions=Value::array(), faces=Value::array(), owners=Value::array(), parts=Value::array();
    for (float x : d.positions) positions.push(Value::number(static_cast<long long>(std::llround(double(x)*10000))));
    for (auto i : d.index) faces.push(Value::number(static_cast<long long>(i)));
    std::map<int,int> palette;
    for (const auto& c : d.colours) {
        const auto [at,fresh]=palette.try_emplace((c[0]>>4)<<8|(c[1]>>4)<<4|(c[2]>>4),int(palette.size()));
        if (fresh) {
            auto part=Value::object(), rgb=Value::array();
            for (auto x : c) rgb.push(Value::number(int(std::lround((int(x>>4)*16+8)/.255))));
            part.set("id",Value::string("tone"+std::to_string(at->second))).set("role",Value::string("hide")).set("colorPermille",std::move(rgb));
            parts.push(std::move(part));
        }
        owners.push(Value::number(at->second));
    }
    auto v=Value::object();
    v.set("number",Value::number(body)).set("scale",Value::number(10000)).set("vertices",Value::number(static_cast<long long>(d.positions.size()/3)))
     .set("triangles",Value::number(static_cast<long long>(d.colours.size()))).set("positions",std::move(positions)).set("faces",std::move(faces))
     .set("faceParts",std::move(owners)).set("parts",std::move(parts));
    return v;
}

// Generated animals of a planet (Wildlife.h): the list of kinds, and one of them as a .glb when `body` names it.
Value wildlifeReply(const std::string& args) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    wildlife::Options o;
    int body=0, texture=512;
    bool draft=false;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="seed") o.seed=std::uint64_t(integerKey(v,"seed",0,4294967295LL));
        else if (key=="most") o.most=int(integerKey(v,"most",1,32));
        else if (key=="sea") o.sea=integerKey(v,"sea",0,1)==1;
        else if (key=="people") o.people=integerKey(v,"people",0,1)==1;
        else if (key=="waterMm") o.waterM=double(integerKey(v,"waterMm",0,20000000))/1000;
        else if (key=="body") body=int(integerKey(v,"body",1,999));
        else if (key=="draft") draft=integerKey(v,"draft",0,1)==1;
        else if (key=="texture") texture=int(integerKey(v,"texture",128,2048));
        else rest.set(key,v);
    }
    std::string preset;
    const auto planet=biomePlanet(plugins::json::dump(rest),preset);
    const auto in=wildlife::input(planet,o.seed);
    const auto kinds=wildlife::kinds(in,o);
    const auto whole=[](double x) { return Value::number(static_cast<long long>(wildlife::detail::digits(x))); };
    auto list=Value::array();
    const wildlife::Kind* wanted=nullptr;
    for (const auto& k : kinds) {
        auto v=plugins::json::parseOr(bodyplan::json(k.plan));
        v.set("number",Value::number(k.number)).set("description",Value::string(k.description)).set("way",Value::string(k.way))
         .set("groupMin",Value::number(k.least)).set("groupMax",Value::number(k.most)).set("speedMmS",whole(k.speed*1000))
         .set("heightMm",whole(k.heightM*1000));
        if (!k.like.empty()) v.set("like",Value::string(k.like));
        if (k.land) v.set("warmFromC",Value::number(int(std::max(-100.,k.warmFrom)))).set("warmToC",Value::number(int(std::min(100.,k.warmTo))))
                     .set("coverFromPermille",Value::number(int(std::lround(k.coverFrom*1000)))).set("coverToPermille",Value::number(int(std::lround(k.coverTo*1000))));
        list.push(std::move(v));
        if (k.number==body) wanted=&k;
    }
    auto result=Value::object();
    result.set("schema",Value::number(1)).set("experiment",Value::string("wildlife")).set("preset",Value::string(preset))
          .set("seed",Value::number(static_cast<long long>(o.seed))).set("kinds",std::move(list));
    if (body) {
        if (!wanted) throw std::invalid_argument("No kind with body "+std::to_string(body)+" on this planet; see kinds[].number");
        if (draft) {
            result.set("mesh",draftMesh(wildlife::draft(*wanted),body));
            return result;
        }
        const auto b=wildlife::body(*wanted,texture);
        auto clips=Value::array(), gaits=Value::array();
        for (const auto& c : b.clips) clips.push(Value::string(c));
        for (const auto& [name,speed] : b.gaits) {
            auto g=Value::object();
            g.set("name",Value::string(name)).set("speedMmS",whole(speed*1000));
            gaits.push(std::move(g));
        }
        auto v=Value::object();
        v.set("number",Value::number(body)).set("clips",std::move(clips)).set("gaits",std::move(gaits)).set("faces",Value::number(b.faces))
         .set("hipMm",whole(b.hip*1000)).set("glb",Value::string(base64(b.glb)));
        result.set("body",std::move(v));
    }
    return result;
}

// Generated plants of a planet (WildFlora.h): the list, and any of them as a .glb.
Value wildfloraReply(const std::string& args) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    wildflora::Options o;
    int body=0, texture=512, variant=0;
    bool draft=false;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="seed") o.seed=std::uint64_t(integerKey(v,"seed",0,4294967295LL));
        else if (key=="most") o.most=int(integerKey(v,"most",1,32));
        else if (key=="body") body=int(integerKey(v,"body",1,999));
        else if (key=="variant") variant=int(integerKey(v,"variant",0,7));
        else if (key=="draft") draft=integerKey(v,"draft",0,1)==1;
        else if (key=="texture") texture=int(integerKey(v,"texture",128,2048));
        else rest.set(key,v);
    }
    std::string preset;
    const auto planet=biomePlanet(plugins::json::dump(rest),preset);
    const auto kinds=wildflora::kinds(planet,o);
    const auto whole=[](double x) { return Value::number(static_cast<long long>(wildlife::detail::digits(x))); };
    const auto colour=[](creature::V c) {
        auto a=Value::array();
        for (auto x : wildlife::detail::colour(c)) a.push(Value::number(static_cast<long long>(x)));
        return a;
    };
    auto list=Value::array();
    const wildflora::Kind* wanted=nullptr;
    for (const auto& k : kinds) {
        auto v=Value::object();
        v.set("number",Value::number(k.number)).set("layer",Value::string(k.layer)).set("description",Value::string(k.description))
         .set("heightMm",whole(k.heightM*1000)).set("crownMm",whole(k.wideM*1000)).set("sharePermille",Value::number(int(std::lround(k.share*1000))))
         .set("warmFromC",Value::number(int(std::lround(k.warmFrom)))).set("warmToC",Value::number(int(std::lround(k.warmTo))))
         .set("rainFromMm",whole(k.rainFrom)).set("rainToMm",whole(k.rainTo)).set("open",Value::number(k.open))
         .set("leafPermille",colour(k.leaf)).set("stemPermille",colour(k.stem));
        list.push(std::move(v));
        if (k.number==body) wanted=&k;
    }
    auto result=Value::object();
    result.set("schema",Value::number(1)).set("experiment",Value::string("wildflora")).set("preset",Value::string(preset))
          .set("seed",Value::number(static_cast<long long>(o.seed))).set("kinds",std::move(list));
    if (!body) return result;
    if (!wanted) throw std::invalid_argument("No kind with body "+std::to_string(body)+" on this planet; see kinds[].number");
    if (draft) {
        result.set("mesh",draftMesh(wildflora::draft(*wanted,variant),body));
        return result;
    }
    const auto b=wildflora::body(*wanted,texture,variant);
    auto v=Value::object();
    v.set("number",Value::number(body)).set("faces",Value::number(b.faces)).set("heightMm",whole(b.tall*1000)).set("crownMm",whole(b.wide*1000))
     .set("glb",Value::string(base64(b.glb)));
    result.set("body",std::move(v));
    return result;
}

// The planet's history: evolution in every biome, catastrophes, the tree of life.
std::string historyReply(const std::string& args) {
    HistoryArgs x;
    std::string preset;
    const auto p=biomePlanet(historyArgs(args,x,false),preset);
    const auto atlas=biome::atlas(p);
    const auto h=history::run(p,atlas,x.settings);
    return "{\"schema\":1,\"experiment\":\"history\",\"preset\":\""+preset+"\","+history::json(h,atlas,p,x.full).substr(1);
}

// The atlas of a planet's life (Atlas.h): exoplanet verdict + biomes + history joined into one
// tree of species with their plans, vectors and reasons.
Value atlasValue(const std::string& args) {
    Value obj;
    // 16 KiB: room for `resolve` (64 ids); the planet keys are held to 1 KiB like every method (read()).
    if (args.size()>16384 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 16384 bytes");
    atlas::Settings s;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="extinct") s.extinct=int(integerKey(v,"extinct",0,256));
        else if (key=="plans") {
            if (v.type!=Value::Type::Number || (v.s!="0" && v.s!="1")) throw std::invalid_argument("Expected plans 0 or 1");
            s.plans=v.s=="1";
        } else if (key=="ensemble") s.ensemble.runs=int(integerKey(v,"ensemble",0,4096));
        else if (key=="ensembleSpread") s.ensemble.spreadPercent=integerKey(v,"ensembleSpread",100,400);
        else if (key=="minds") {
            if (v.type!=Value::Type::Number || (v.s!="0" && v.s!="1")) throw std::invalid_argument("Expected minds 0 or 1");
            s.minds=v.s=="1";
        } else if (key=="odds") {
            if (v.type!=Value::Type::Number || (v.s!="0" && v.s!="1")) throw std::invalid_argument("Expected odds 0 or 1");
            s.odds=v.s=="1";
        } else if (key=="biosphere") {
            if (v.type!=Value::Type::Number || (v.s!="0" && v.s!="1")) throw std::invalid_argument("Expected biosphere 0 or 1");
            s.biosphere=v.s=="1";
        } else if (key=="resolve") {
            if (!v.isArray() || v.arr.size()>64) throw std::invalid_argument("Expected resolve: up to 64 species ids");
            for (const auto& x : v.arr) {
                if (x.type!=Value::Type::String || x.s.empty() || x.s.size()>200) throw std::invalid_argument("Expected resolve: species id strings");
                s.resolve.push_back(x.s);
            }
        } else rest.set(key,v);
    }
    HistoryArgs x;
    const auto planetArgs=historyArgs(plugins::json::dump(rest),x,false);
    s.history=x.settings;
    s.ensemble.seed=x.settings.seed;
    atlas::Input in;
    // A real planet: its exoplanet reply (verdict, why, sources) and its derived conditions.
    Value planetObj=plugins::json::parseOr(planetArgs);
    const auto* id=planetObj.find("planet");
    const auto* ex=planetObj.find("exoplanet");
    if (id || ex) {
        auto inner=Value::object();
        if (id) {
            inner.set("planet",*id);
            for (const auto& [k,v] : planetObj.obj) if (exoplanet::reply::astroKey(k)) inner.set(k,v);
        } else inner=*ex;
        if (s.odds) inner.set("odds",Value::boolean_(true));
        if (s.minds) inner.set("minds",Value::boolean_(true));
        if (s.biosphere) inner.set("biosphere",Value::boolean_(true));
        in.exoplanet=plugins::json::parseOr(exoplanet::reply::reply(plugins::json::dump(inner)));
        in.name=in.exoplanet["name"].type==Value::Type::String ? in.exoplanet["name"].s : std::string("planet");
    }
    const auto expanded=exoplanet::reply::expand(planetArgs);
    const auto r=read(expanded.args,true,true,true);
    in.env=environment(r);
    if (!id && !ex) in.name=r.preset.empty() ? std::string("planet") : r.preset;
    if (r.planet.valid() && r.climate.valid()) {
        std::string preset;
        in.planet=biomePlanet(expanded.args,preset);
        in.biomes=true;
    }
    return atlas::build(in,s);
}
std::string atlasReply(const std::string& args) { return plugins::json::dump(atlasValue(args)); }

// The `atlas` key of `world` (0/1 or true/false): embed the planet's atlas (AtlasPick.h) so scenes
// and games show the atlas species without a second call. Default: on for a catalogue planet or an
// exoplanet request. Returns the request without the key.
std::string takeAtlasKey(const std::string& args,int& wanted) {
    wanted=-1;
    if (args.find("\"atlas\"")==std::string::npos) return args;
    Value obj;
    if (!plugins::json::parse(args,obj) || !obj.isObject() || !obj.find("atlas")) return args;
    const auto& v=obj["atlas"];
    if (v.type==Value::Type::Bool) wanted=v.b ? 1 : 0;
    else if (v.type==Value::Type::Number && (v.s=="0" || v.s=="1")) wanted=v.s=="1";
    else throw std::invalid_argument("Expected atlas 0 or 1");
    auto rest=Value::object();
    for (const auto& m : obj.obj) if (m.first!="atlas") rest.set(m.first,m.second);
    return plugins::json::dump(rest);
}
// The atlas of a world request: its planet keys (unexpanded: the catalogue id or exoplanet request),
// the atlas defaults (the same tree the `atlas` method and GENESIS Studio show), no extinct lines.
Value worldAtlas(const std::string& args) {
    try {
        auto planet=plugins::json::parseOr(design::split(args).planet);
        auto rest=Value::object();
        for (const auto& m : planet.obj) if (m.first!="generations" && m.first!="schema") rest.set(m.first,m.second);
        rest.set("extinct",Value::number(std::int64_t(0)));
        return atlasValue(plugins::json::dump(rest));
    } catch (const std::exception& e) {
        auto out=Value::object();
        out.set("error",Value::string(e.what()));
        return out;
    }
}

// Gas and sea of a request, for the voice model.
voice::Atmosphere atmosphere(const Request& r) {
    voice::Atmosphere a;
    a.pressure_Pa=r.planet.pressurePa;
    a.temperature_C=r.planet.temperatureC;
    a.oxygen_ppm=r.planet.dryOxygen();
    a.argon_ppm=r.planet.argonPpm;
    a.carbon_ppm=r.planet.carbonDioxidePpm;
    a.nitrogen_ppm=r.planet.nitrogenPpm>=0 ? r.planet.nitrogenPpm
        : std::max(1000000-r.planet.dryOxygen()-r.planet.argonPpm-r.planet.carbonDioxidePpm,0);
    a.ocean_permille=r.climate.oceanPermille;
    return a;
}

// Voices, steps and wings of the planet's five animals, and an audio.json bank.
Value voiceReply(const Request& r,const EvolutionArgs& x) {
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    const auto a=evolveAnimals(environment(r),{x.seed,x.epochs},x.evolve);
    const auto gas=atmosphere(r);
    std::vector<voice::Kit> kits;
    auto list=Value::array();
    for (const auto& p : a.plans) {
        kits.push_back(voice::kit(p,gas,r.planet.gravityMilliG));
        list.push(plugins::json::parseOr(voice::json(kits.back())));
    }
    auto media=Value::object();
    media.set("air",plugins::json::parseOr(voice::json(voice::air(gas))))
         .set("water",plugins::json::parseOr(voice::json(voice::water(gas))));
    auto result=Value::object();
    result.set("schema",Value::number(1)).set("experiment",Value::string("voice"))
          .set("preset",Value::string(r.preset)).set("media",std::move(media)).set("kits",std::move(list))
          .set("audio",plugins::json::parseOr(voice::bank(kits,gas)));
    return result;
}

// Minds of one planet (Sapience.h): the evolved species most able to think,
// whether it awakened, its body and its culture. Keys `minds` and `threshold`
// on top of the `bodyplan` request.
Value sapienceReply(const std::string& args) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    sapience::Settings s;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="minds") {
            if (v.type!=Value::Type::String) throw std::invalid_argument("Expected minds auto, always or never");
            s.minds=sapience::minds(v.str());
        } else if (key=="threshold") {
            long long n=-1;
            auto end=v.s.data()+v.s.size();
            auto parsed=std::from_chars(v.s.data(),end,n);
            if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end || n<1 || n>1000)
                throw std::invalid_argument("Expected integer threshold 1..1000");
            s.threshold=n;
        } else if (key=="evolve") throw std::invalid_argument("Minds need evolution: evolve is not a sapience key");
        else rest.set(key,v);
    }
    EvolutionArgs x;
    const auto planet=evolutionArgs(plugins::json::dump(rest),x);
    const auto r=read(planet,true,true,true);
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    const auto e=environment(r);
    const auto a=evolveAnimals(e,{x.seed,x.epochs},true);
    const auto report=sapience::think(e,a.history,a.plans,s);
    auto result=plugins::json::parseOr(sapience::json(report));
    if (report.mind.present) {
        auto body=planValue(report.mind.body,&a);
        body.set("vector",plugins::json::parseOr(sapience::vector(report.mind)));
        for (auto& m : result.obj) if (m.first=="mind") m.second.set("body",std::move(body));
    }
    result.set("schema",Value::number(1)).set("experiment",Value::string("sapience"))
          .set("preset",Value::string(r.preset)).set("seed",Value::number(std::int64_t(x.seed)))
          .set("epochs",Value::number(x.epochs));
    return result;
}

// The planet of a biome-level request. Keys in `own` are the method's own flags
// (0 or 1) and are taken out before the planet is read.
struct AtlasArgs { biome::Atlas atlas; std::string preset; std::map<std::string,std::int64_t> flags; };
AtlasArgs atlasArgs(const std::string& args,const std::map<std::string,std::pair<std::int64_t,std::int64_t>>& own) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    AtlasArgs out;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        const auto f=own.find(key);
        if (f==own.end()) { rest.set(key,v); continue; }
        std::int64_t x=0;
        const auto [ptr,ec]=std::from_chars(v.s.data(),v.s.data()+v.s.size(),x);
        if (v.type!=Value::Type::Number || ec!=std::errc{} || ptr!=v.s.data()+v.s.size() ||
            x<f->second.first || x>f->second.second)
            throw std::invalid_argument("Expected "+key+" from "+std::to_string(f->second.first)+" to "+
                                        std::to_string(f->second.second));
        out.flags[key]=x;
    }
    const auto r=read(plugins::json::dump(rest),true,true,true);
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    biome::Planet p;
    p.env=environment(r);
    p.tiltTenths=r.planet.tiltTenths;
    p.dayHours=r.planet.dayHours;
    p.orbitMilliAU=r.planet.orbitMilliAU;
    p.eccentricityPermille=r.planet.eccentricityPermille;
    out.atlas=biome::atlas(p);
    out.preset=r.preset;
    return out;
}

// Pollination, mutualisms and parasites of every biome (src/Symbiosis.h).
std::string symbiosisReply(const std::string& args) {
    const auto a=atlasArgs(args,{});
    return "{\"schema\":1,\"experiment\":\"symbiosis\",\"preset\":\""+a.preset+"\","+
           symbiosis::json(a.atlas,symbiosis::relations(a.atlas)).substr(1);
}

// The sea of every marine biome by depth: zones, plankton, reefs, vents (src/Depths.h).
std::string depthsReply(const std::string& args) {
    const auto a=atlasArgs(args,{{"plans",{0,1}}});
    const bool full=a.flags.count("plans") && a.flags.at("plans")==1;
    return "{\"schema\":1,\"experiment\":\"depths\",\"preset\":\""+a.preset+"\","+
           depths::json(a.atlas,depths::columns(a.atlas),full).substr(1);
}

// Background small life of every biome: swarms for particles (src/Microfauna.h).
// With `month` (0..11) and `hourTenths` (local clock) the reply says what is about then.
std::string microfaunaReply(const std::string& args) {
    const auto a=atlasArgs(args,{{"month",{0,11}},{"hourTenths",{0,100000}}});
    if (a.flags.count("hourTenths") && !a.flags.count("month")) throw std::invalid_argument("hourTenths needs month");
    const int month=a.flags.count("month") ? int(a.flags.at("month")) : -1;
    const std::int64_t hour=a.flags.count("hourTenths") ? a.flags.at("hourTenths") : a.atlas.planet.dayHours*5;
    return "{\"schema\":1,\"experiment\":\"microfauna\",\"preset\":\""+a.preset+"\","+
           micro::json(a.atlas,micro::fields(a.atlas),month,hour).substr(1);
}

// The coat of one animal: its biome's backdrop, its sex and age (Coat.h).
std::string coatReply(const std::string& args) {
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    using coat::I;
    auto integer=[](const Value& v,const std::string& key,I lo,I hi) {
        long long n=0;
        auto end=v.s.data()+v.s.size();
        auto parsed=std::from_chars(v.s.data(),end,n);
        if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end || n<lo || n>hi)
            throw std::invalid_argument("Expected integer "+key+" "+std::to_string(lo)+".."+std::to_string(hi));
        return I(n);
    };
    bodyplan::Niche niche=bodyplan::Niche::grazer;
    std::string kind;
    int biomeId=-1, month=-1, breeding=-1, hemisphere=0;
    coat::Individual who;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (key=="niche") {
            bool found=false;
            for (auto n : bodyplan::niches) if (v.type==Value::Type::String && v.s==bodyplan::name(n)) { niche=n; found=true; }
            if (!found) throw std::invalid_argument("Expected niche grazer, predator, flyer, crawler or swimmer");
        } else if (key=="biome") {
            if (v.type==Value::Type::String) kind=v.s;
            else biomeId=int(integer(v,key,0,1000));
        } else if (key=="month") month=int(integer(v,key,0,11));
        else if (key=="hemisphere") {
            hemisphere=int(integer(v,key,-1,1));
            if (!hemisphere) throw std::invalid_argument("Expected hemisphere 1 (north) or -1 (south)");
        }
        else if (key=="sex") {
            if (v.type!=Value::Type::String || (v.s!="female" && v.s!="male")) throw std::invalid_argument("Expected sex female or male");
            who.sex=v.s=="male" ? coat::Sex::male : coat::Sex::female;
        } else if (key=="agePermille") who.agePermille=integer(v,key,0,2000);
        else if (key=="defencePermille") who.defencePermille=integer(v,key,0,1000);
        else if (key=="breeding") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected breeding true or false");
            breeding=v.b ? 1 : 0;
        } else if (key=="genes") {
            if (!v.isArray() || v.arr.size()!=ecosystem::geneCount) throw std::invalid_argument("Expected genes: 8 integers 0..255");
            for (std::size_t k=0;k<v.arr.size();++k) who.genes[k]=int(integer(v.arr[k],"gene",0,255));
        } else rest.set(key,v);
    }
    const auto r=read(plugins::json::dump(rest),true,true,true);
    if (!r.planet.valid() || !r.climate.valid()) throw std::invalid_argument("Invalid planet");
    biome::Planet p;
    p.env=environment(r);
    p.tiltTenths=r.planet.tiltTenths;
    p.dayHours=r.planet.dayHours;
    p.orbitMilliAU=r.planet.orbitMilliAU;
    p.eccentricityPermille=r.planet.eccentricityPermille;
    const auto atlas=biome::atlas(p);
    // The biome: by id, by kind name, or the largest one where the niche lives
    // (land for land niches, sea for swimmers).
    const biome::Biome* b=nullptr;
    if (biomeId>=0) {
        if (std::size_t(biomeId)>=atlas.biomes.size()) throw std::invalid_argument("No such biome");
        b=&atlas.biomes[std::size_t(biomeId)];
    } else
        for (const auto& x : atlas.biomes)
            if ((kind.empty() ? biome::marine(x.kind)==(niche==bodyplan::Niche::swimmer) : kind==biome::name(x.kind)) && (!hemisphere || x.hemisphere==hemisphere) && x.animals[std::size_t(niche)].present &&
                (!b || x.areaPpm>b->areaPpm)) b=&x;
    if (!b) throw std::invalid_argument("No biome where this niche lives");
    const auto& animal=b->animals[std::size_t(niche)];
    if (!animal.present) throw std::invalid_argument("The niche does not live in this biome");
    // Breeding months: where the biome's production peaks (food for the young).
    I peak=0;
    int top=0;
    for (int m=0;m<biome::months;++m) if (b->growth[std::size_t(m)]>peak) { peak=b->growth[std::size_t(m)]; top=m; }
    if (month<0) month=top;
    who.breeding=breeding>=0 ? breeding==1 : b->growth[std::size_t(month)]*10>=peak*8;
    const auto d=coat::backdrop(*b,month,p.env);
    const auto c=coat::derive(animal.plan,d,who,b->tempMilliC[std::size_t(month)]);
    const auto body=coat::grown(animal.plan,c);
    return "{\"schema\":1,\"experiment\":\"coat\",\"preset\":\""+r.preset+"\",\"biome\":{\"id\":"+
        std::to_string(b->id)+",\"kind\":\""+biome::name(b->kind)+"\",\"month\":"+std::to_string(month)+
        ",\"temperatureMilliC\":"+std::to_string(b->tempMilliC[std::size_t(month)])+
        ",\"breeding\":"+(who.breeding ? "true" : "false")+",\"snow\":"+(d.snow ? "true" : "false")+
        ",\"backdrop\":"+bodyplan::rgbText(coat::background(d,niche))+"},\"coat\":"+coat::json(c)+
        ",\"lengthMm\":"+std::to_string(body.lengthMm)+",\"massMg\":"+std::to_string(body.massMg)+
        ",\"vector\":"+bodyplan::vector(body,ecosystem::variation(who.genes))+"}";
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
    if (r.climate.edgeNm!=750) planet.set("photosynthesisEdgeNm",Value::number(r.climate.edgeNm));
    auto community=Value::object();
    for (auto key : {"producersMilli","grazersMilli","predatorsMilli","recyclersMilli",
                     "diversityMilli","alive","branches","extinct"})
        community.set(key,system[key]);
    const bool predators=system["predatorsMilli"].i64()>0;
    const auto look=styleLook(b.style);
    // The planet's own body plans, evolved under its seed (Evolution.h); the
    // recipes stay the deer baker's.
    evolution::Settings history{b.seed,design::evolutionEpochs};
    history.frames=b.timeline;
    history.stopAt=b.atEpoch;
    history.interventions=b.interventions;
    const auto fauna=evolveAnimals(environment(r),history);
    const auto& plans=fauna.plans;
    auto vegetation=plantplan::flora(environment(r));
    // The plans say what could grow; the simulated biosphere says whether anything does.
    if (!plants) for (auto& p : vegetation) { p.viable=false; p.coverPermille=0; }
    const auto* plantForm=tallestPlant(vegetation);
    auto planOf=[&](Role role) -> const bodyplan::Plan& {
        return plans[std::size_t(role==Role::Predator ? bodyplan::Niche::predator : bodyplan::Niche::grazer)];
    };
    auto creatures=Value::array();
    auto requests=Value::array();
    int serial[3]={0,0,0};
    for (std::size_t e=0;e<b.wants.size();++e) {
        const auto& w=b.wants[e];
        const bool tree=w.role==Role::Producer;
        auto unmet=Value::array();
        int produced=0;
        if (made[e]<w.count) unmet.push(Value::string("budget allowed "+std::to_string(made[e])+" of "+std::to_string(w.count)));
        if (w.legs>=0 && tree && w.legs!=0) unmet.push(Value::string("producers have no legs"));
        if (w.legs>=0 && !tree && w.legs!=2*planOf(w.role).legPairs)
            unmet.push(Value::string("this planet's "+std::string(roleName(w.role))+" has "+
                                     std::to_string(2*planOf(w.role).legPairs)+" legs"));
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
            if (!tree) c.set("form",planValue(planOf(w.role),&fauna));
            else if (plantForm) c.set("form",plantValue(*plantForm));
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
    result.set("schema",Value::number(30)).set("experiment",Value::string("world"))
          .set("preset",Value::string(r.preset))
          .set("requestedGeneration",Value::number(requested))
          .set("status",Value::string(animals ? "living" : plants ? "plants-only" : "barren"))
          .set("planet",std::move(planet)).set("community",std::move(community))
          .set("design",std::move(brief))
          .set("creatures",std::move(creatures))
          .set("bodyPlans",bodyPlans(fauna))
          .set("evolution",evolutionValue(fauna))
          .set("plantPlans",plantPlans(vegetation));
    return result;
}

// A real planet outside the conditions the world simulation runs in (orbits of
// 0.6-2 AU, 12-30 % O2, 0.65-1.5 atm, -10..40 C): the same reply shape built from
// the planet's own plans instead of a simulated biosphere, so scenes can show
// it. Status follows the exoplanet stage; the community is Earth's scaled by
// the planet's photosynthesis (an estimate, marked as such).
Value planetWorld(const exoplanet::Planet& p,const design::Brief& b,const std::string& id,Value summary,const std::string& limit) {
    const auto& e=p.env;
    const bool plants=p.stage>=exoplanet::Stage::plants, animals=p.stage==exoplanet::Stage::animals;
    auto planet=Value::object();
    planet.set("gravityMilliG",Value::number(e.gravity_mg)).set("temperatureC",Value::number(e.temperature_C))
          .set("oxygenPermille",Value::number(e.oxygen_permille)).set("pressurePa",Value::number(e.pressure_Pa))
          .set("lightPermille",Value::number(e.light_permille)).set("oceanPermille",Value::number(e.ocean_permille))
          .set("rainMm",Value::number(e.rain_mm)).set("redPermille",Value::number(e.red_permille))
          .set("radiationPermille",Value::number(e.radiation_permille)).set("magneticPermille",Value::number(e.magnetic_permille))
          .set("locked",Value::number(e.locked));
    if (e.edge_nm!=750) planet.set("photosynthesisEdgeNm",Value::number(e.edge_nm));
    const double prod=std::min(p.photosynthesisPermille/1000,2.0);
    auto community=Value::object();
    community.set("producersMilli",Value::number(int64_t(plants ? std::llround(472*prod) : 0)))
             .set("grazersMilli",Value::number(int64_t(animals ? std::llround(252*prod) : 0)))
             .set("predatorsMilli",Value::number(int64_t(animals ? std::llround(652*std::min(prod,1.0)) : 0)))
             .set("estimated",Value::boolean_(true));
    evolution::Settings history{b.seed,design::evolutionEpochs};
    const auto fauna=animals ? evolveAnimals(e,history) : Animals{};
    auto vegetation=plants ? exoplanet::reply::flora(p) : std::vector<plantplan::Plan>{};
    if (!p.landPlants) for (auto& v : vegetation) if (v.layer!=plantplan::Layer::aquatic) { v.viable=false; v.coverPermille=0; }
    auto creatures=Value::array();
    if (animals) {
        for (const char* role : {"grazer","predator"}) {
            auto c=Value::object();
            c.set("role",Value::string(role)).set("status",Value::string("living")).set("method",Value::string("bodyplan"));
            if (std::string(role)=="grazer") c.set("count",Value::number(int64_t(std::max<long long>(16,std::llround(631*prod)))));
            creatures.push(std::move(c));
        }
    }
    auto result=Value::object();
    result.set("schema",Value::number(30)).set("experiment",Value::string("world"))
          .set("preset",Value::string(id.empty() ? "exoplanet" : id)).set("simulated",Value::boolean_(false))
          .set("limits",Value::string(limit))
          .set("status",Value::string(animals ? "living" : plants ? "plants-only" : "barren"))
          .set("planet",std::move(planet)).set("community",std::move(community))
          .set("creatures",std::move(creatures))
          .set("bodyPlans",animals ? bodyPlans(fauna) : Value::array())
          .set("plantPlans",plantPlans(vegetation))
          .set("exoplanet",std::move(summary));
    return result;
}

class GenesisPlugin final : public plugins::NativePlugin {
    void call(const std::string& method,const std::string& request,plugins::Reply reply) override {
        if (method=="init" || method=="lifecycle") return reply.ok();
        // Every public method is listed in src/Api.h with its schema (docs/api.md).
        const auto* contract=api::find(method);
        if (!contract) return reply.fail("Unknown GENESIS method");
        if (method=="api") return reply.ok(api::reply());
        try {
            const auto pinned=api::admit(*contract,request);
            // A real planet by name (`"planet": "trappist-1e"`) or by its catalogue values
            // (`"exoplanet": {...}`) stands for its derived conditions (ExoplanetReply.h).
            const bool planetKeys=method!="exoplanet" && method!="atlas" && method!="morphospace" && method!="gait" && method!="ecosystem";
            int atlasWanted=-1;
            const std::string callArgs=method=="world" ? takeAtlasKey(pinned.args,atlasWanted) : pinned.args;
            const auto expanded=planetKeys ? exoplanet::reply::expand(callArgs) : exoplanet::reply::Expanded{callArgs};
            const std::string& args=expanded.args;
            // Replies for a schema pinned below `oldest` are migrated down (src/Api.h steps).
            auto ok=[&](std::string out) { reply.ok(api::migrate(*contract,pinned.target,std::move(out))); };
            // Own parser: rig requests exceed the 1024-byte read() limit.
            if (method=="gait") return ok(gait::reply(args));
            if (method=="morphospace") return ok(morphospace::reply(args));
            if (method=="ecosystem") return ok(ecosystem::bridge::reply(args));
            // Wide planet ranges like `physiology`: body plans have no simulation limits.
            if (method=="bodyplan") {
                EvolutionArgs x;
                const auto rest=evolutionArgs(args,x);
                return ok(plugins::json::dump(bodyplanReply(read(rest,true,true,true),x)));
            }
            if (method=="voice") {
                EvolutionArgs x;
                const auto rest=evolutionArgs(args,x);
                return ok(plugins::json::dump(voiceReply(read(rest,true,true,true),x)));
            }
            if (method=="exoplanet") return ok(exoplanet::reply::reply(args));
            if (method=="biomes") return ok(biomesReply(args));
            if (method=="history") return ok(historyReply(args));
            if (method=="atlas") return ok(atlasReply(args));
            if (method=="symbiosis") return ok(symbiosisReply(args));
            if (method=="depths") return ok(depthsReply(args));
            if (method=="microfauna") return ok(microfaunaReply(args));
            if (method=="sapience") return ok(plugins::json::dump(sapienceReply(args)));
            if (method=="wildlife") return ok(plugins::json::dump(wildlifeReply(args)));
            if (method=="wildflora") return ok(plugins::json::dump(wildfloraReply(args)));
            if (method=="coat") return ok(coatReply(args));
            if (method=="plantplan") return ok(plugins::json::dump(plantplanReply(read(args,true,true,true))));
            if (method=="world") {
                // The planet's atlas rides along (AtlasPick.h): on by default for a real planet.
                const bool withAtlas=atlasWanted<0 ? expanded.planet : atlasWanted==1;
                auto okWorld=[&](Value out) {
                    if (withAtlas) out.set("atlas",worldAtlas(callArgs));
                    reply.ok(api::migrate(*contract,pinned.target,plugins::json::dump(out)));
                };
                auto brief=design::split(args);
                if (expanded.planet) {
                    // Inside the simulation's conditions the world is simulated as always.
                    try {
                        auto r=read(brief.planet,true,true,false);
                        if (!r.planet.valid()) throw std::invalid_argument("outside the world simulation's conditions");
                        auto out=worldReply(r,brief.brief);
                        out.set("simulated",Value::boolean_(true)).set("exoplanet",expanded.summary);
                        return okWorld(std::move(out));
                    } catch (const std::invalid_argument& e) {
                        // A typo in the request is the caller's error, not a planet outside the simulation.
                        if (std::string(e.what()).rfind("Unknown or invalid parameter",0)==0) throw;
                        return okWorld(planetWorld(expanded.derived,brief.brief,expanded.id,expanded.summary,e.what()));
                    }
                }
                auto r=read(brief.planet,true,true,false);
                auto out=worldReply(r,brief.brief);
                if (expanded.planet) out.set("exoplanet",expanded.summary);
                return okWorld(std::move(out));
            }
            const bool coupled=method=="physiology";
            const bool consumer=method=="fauna" || method=="origins" || coupled;
            auto r=read(args,method=="biosphere" || consumer,consumer,coupled);
            if (method=="origins" || coupled) return ok(plugins::json::dump(originsReply(r,coupled)));

            if (method=="fauna") return ok(plugins::json::dump(faunaReply(r)));
            if (method=="biosphere") return ok(plugins::json::dump(biosphereReply(r)));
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
            ok(plugins::json::dump(result));
        } catch (const std::exception& e) {
            reply.fail(e.what());
        }
    }
};
AIVERSE_PLUGIN("genesis", GenesisPlugin);
} // namespace
} // namespace aiverse::genesis
