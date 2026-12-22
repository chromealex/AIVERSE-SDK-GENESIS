// Live demo scene model: a planet preset becomes terrain, a grove and a herd.
//
// world reply (schema 30)  ->  Spec: planet, plant plans, grazer and predator anatomy, counts
// Spec                     ->  TerraWeave terrain (relief and sea level from gravity and ocean)
// Spec                     ->  ecosystem::Config (capacity from the herd, light from the star)
// ecosystem::State         ->  one Creature entity per living individual, two grazing patches
//
// This header has no renderer dependency, so the same model runs in the window
// (examples/scene/Scene.cpp) and in the headless check (tests/Scene.cpp).
//
// Model limitations, kept explicit on purpose:
// - The ecosystem is the Core 2.1 population without climate. Planet parameters reach it
//   only through capacity and light dose; it does not know about gravity or anatomy.
// - The deer anatomy of the world reply is the species template. Each individual's
//   ecosystem genome (size, limbs, hue, pattern, armor) scales and colours it, so the
//   herd's look drifts as selection runs. Body plans beyond the deer wait for the mesher.
// - Movement is presentation, from each niche's plan through Behavior.h: the herd keeps together
//   at its patch and flees hunters in sight (the alarm spreads); hunters patrol, stalk the weakest
//   grazer and chase while stamina lasts (pack pursuit for warm-blooded plans, ambush for cold).
//   Catches are counted, not eaten. No collisions, no grazing.
// - Biomes (Landscape.h, with Spec::planned replies): the planet's atlas lies on the map; plants come from
//   the biome of their spot; with setClock() every niche keeps its atlas hours (grazers sleep in a huddle,
//   hunters lie up at a den, flyers roost, crawlers hide) and the herd and the flock move to their
//   lean-season biome (on the map, or off its edge, hidden) in the atlas's migration months. One herd
//   species for every biome of the map.
// - Flyers, swimmers and crawlers of the planet's plans are presentation populations outside the
//   ecosystem: fixed counts, no births or deaths. Flyers circle, land on dry ground and take off;
//   swimmers school in the nearest water at least 2 m deep (the open sea past the drawn terrain
//   counts); crawlers forage around trees and scurry from walkers.
#pragma once
#include "AtlasPick.h"
#include "Behavior.h"
#include "Ecosystem.h"
#include "Landscape.h"
#include "Gait.h"
#include "Surface.h"
#include "engine/core/ECS.h"
#include "engine/platform/PluginJson.h"
#include "engine/world/TerraWeave.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::scene {
using I = std::int64_t;
namespace eco = ecosystem;
namespace tw = terraweave;

// The deer anatomy from the fauna recipe, in millimetres (permille for shape factors).
struct Anatomy {
    I trunkMm=1200, depthMm=500, widthMm=380, legMm=800, neckMm=500, headMm=300, tailMm=200;
    I hornPermille=0, earPermille=500, eyePermille=500, coatPermille=500;
};
// Tree growth from the biosphere recipe (schema 26 to 28 replies).
struct Growth { I leaderMm=3500, radiusMm=120, branchCount=6, leafMm=60; };
// One vegetation layer of the planet's plant plans (PlantPlan.h, world schema 29).
struct Plant {
    std::string layer, habit, stem, leaf;
    I heightMm=0, crownMm=0, stemMm=0, stems=1, branchAngleMrad=0, leafMm=0, leafWidthMm=0, leafAngleMrad=0;
    I leaves=0, coverPermille=0;
    bool ribs=false, floats=false;
    std::array<float,3> leafColor{.1f,.28f,.06f}, stemColor{.33f,.25f,.18f}, accent{.9f,.8f,.3f};
    std::array<float,3> autumnColor{.45f,.3f,.05f}, chillColor{.4f,.1f,.03f};   // Pigment.h (older replies: the Sun's)
};

struct Spec {
    std::string preset="earth", status="living";
    I gravityMilliG=1000, temperatureC=15, lightPermille=1000, oceanPermille=710, rainMm=1000;
    I radiationPermille=1000;
    I oxygenPermille=210, pressurePa=101325, redPermille=500, magneticPermille=1000, locked=0;
    I grazers=0;             // population count of the world reply
    bool grazerLiving=false; // false: last survivor or extinct
    bool trees=false, predator=false;
    // A real planet built from its plans (`world` with "planet", not simulated): no animals unless it has them.
    bool noAnimals=false;
    // The planet's ground, sea, life and air for a person (src/Surface.h), from the reply's
    // `exoplanet` summary when it has one (a real planet), else the simulated living planet.
    surface::Planet surfacePlanet;
    surface::Look look;
    std::string name;            // the real planet's name ("" for a plain world)
    I cloudDeckPa=0;             // an overcast deck over the whole sky (Venus), 0: open sky
    I producersMilli=0, grazersMilli=0, predatorsMilli=0;
    Anatomy anatomy;         // grazer species template (after the designer brief)
    Anatomy predatorAnatomy;
    Growth growth;
    // The planet's body plan of every niche (world `bodyPlans`, schema 28; designed here for older replies).
    std::array<bodyplan::Plan,5> plans{};
    bodyplan::Environment environment{};
    const bodyplan::Plan& plan(bodyplan::Niche n) const { return plans[std::size_t(n)]; }
    // The planet's atlas (world key `atlas`, src/AtlasPick.h): the species of the atlas tree that live
    // where the scene stands replace the world's plans, one per niche and vegetation layer.
    bool fromAtlas=false;
    int atlasLand=-1, atlasSea=-1;                       // atlas biome ids of the place
    std::array<std::string,5> atlasId, atlasMesh, atlasVector;   // by niche; empty: no atlas species
    bool planned=false;          // schema 29: vegetation comes from the plant plans
    std::vector<Plant> plants;   // viable layers only, canopy first; empty before schema 29 or on a barren world
    const Plant* plant(const char* layer) const {
        for (const auto& p:plants) if (p.layer==layer) return &p;
        return nullptr;
    }
};

inline I num(const plugins::json::Value& v,const char* key,I def) {
    const auto* f=v.find(key);
    return f ? f->i64(def) : def;
}

// One plan of `bodyPlans`: the fields the scene draws and moves with.
inline bodyplan::Plan readPlan(const plugins::json::Value& v) {
    using namespace bodyplan;
    Plan p;
    p.niche=niche(v["niche"].str("grazer"));
    const auto* viable=v.find("viable");
    p.viable=!viable || viable->boolean(true);
    p.skeleton=v["skeleton"].str()=="exo" ? Skeleton::exo : Skeleton::endo;
    p.thermo=v["thermo"].str()=="ectotherm" ? Thermo::ectotherm : Thermo::endotherm;
    if (v["skeleton"].str()=="hydro") p.skeleton=Skeleton::hydro;
    for (auto c:{Cover::fur,Cover::feathers,Cover::scales,Cover::skin,Cover::chitin,Cover::shell,Cover::plates})
        if (v["cover"].str()==name(c)) p.cover=c;
    for (auto f:{Form::legged,Form::limbless,Form::radial,Form::tentacled,Form::gliding,Form::burrowing,Form::flippered})
        if (v["form"].str()==name(f)) p.form=f;
    p.arms=int(num(v,"arms",0)); p.armMm=num(v,"armMm",0); p.plates=int(num(v,"plates",0));
    p.legPairs=int(num(v,"legPairs",2)); p.wingPairs=int(num(v,"wingPairs",0)); p.finPairs=int(num(v,"finPairs",0));
    p.eyes=int(num(v,"eyes",2));
    p.massMg=num(v,"massMg",1); p.lengthMm=num(v,"lengthMm",1); p.widthMm=num(v,"widthMm",1);
    p.depthMm=num(v,"depthMm",1); p.legMm=num(v,"legMm",0); p.legWidthMm=num(v,"legWidthMm",0);
    p.neckMm=num(v,"neckMm",0); p.headMm=num(v,"headMm",0); p.tailMm=num(v,"tailMm",0);
    p.wingMm=num(v,"wingMm",0); p.hornMm=num(v,"hornMm",0); p.antennaMm=num(v,"antennaMm",0);
    p.eyePermille=num(v,"eyePermille",1000); p.earPermille=num(v,"earPermille",500);
    p.flightPermille=num(v,"flightPermille",0);
    const auto rgb=[&](const char* key,std::array<I,3>& out) {
        const auto& a=v[key].arr;
        // bodyPlans print colours as linear 0..1 (BodyPlan.h rgbText); the plan keeps thousandths.
        for (std::size_t k=0;k<3 && k<a.size();++k) out[k]=I(std::lround(a[k].num(.5)*1000));
    };
    rgb("color",p.color); rgb("accent",p.accent);
    p.antennae=p.skeleton==Skeleton::exo;
    p.beak=p.niche==Niche::flyer && p.skeleton==Skeleton::endo && p.form==Form::legged;
    p.sprawl=p.thermo==Thermo::ectotherm && p.niche!=Niche::swimmer && p.form!=Form::limbless;
    return p;
}

// Parse the reply of the `world` method. Throws on anything that is not schema 26.
inline Spec readWorld(const std::string& reply) {
    plugins::json::Value doc;
    std::string error;
    if (!plugins::json::parse(reply,doc,&error) || !doc.isObject()) throw std::runtime_error("world reply: "+error);
    const I schema=num(doc,"schema",0);
    if (schema<26 || schema>30) throw std::runtime_error("world reply: schema 26 to 30 expected");
    Spec s;
    s.preset=doc["preset"].str("earth");
    s.status=doc["status"].str();
    const auto& p=doc["planet"];
    s.gravityMilliG=num(p,"gravityMilliG",1000);
    s.temperatureC=num(p,"temperatureC",15);
    s.lightPermille=num(p,"lightPermille",1000);
    s.oceanPermille=num(p,"oceanPermille",710);
    s.rainMm=num(p,"rainMm",1000);
    s.radiationPermille=num(p,"radiationPermille",1000);
    s.oxygenPermille=num(p,"oxygenPermille",210);
    s.pressurePa=num(p,"pressurePa",101325);
    s.redPermille=num(p,"redPermille",500);
    s.magneticPermille=num(p,"magneticPermille",1000);
    s.locked=num(p,"locked",0);
    const auto& c=doc["community"];
    s.producersMilli=num(c,"producersMilli",0);
    s.grazersMilli=num(c,"grazersMilli",0);
    s.predatorsMilli=num(c,"predatorsMilli",0);
    const auto anatomy=[](const plugins::json::Value& a) {
        return Anatomy{num(a,"trunkMm",1200),num(a,"depthMm",500),num(a,"widthMm",380),num(a,"legMm",800),
            num(a,"neckMm",500),num(a,"headMm",300),num(a,"tailMm",200),num(a,"hornPermille",0),
            num(a,"earPermille",500),num(a,"eyePermille",500),num(a,"coatPermille",500)};
    };
    bool grazer=false;
    for (const auto& creature:doc["creatures"].arr) {
        const auto& recipe=creature["recipe"];
        const std::string role=creature["role"].str();
        // Schema 27 carries the designed traits; schema 26 only the recipe.
        const auto* designed=creature.find("traits");
        if (role=="producer" && !s.trees) {
            s.trees=true;
            const auto& g=designed ? *designed : recipe["growth"];
            s.growth={num(g,"leaderMm",3500),num(g,"radiusMm",120),num(g,"branchCount",6),num(g,"leafMm",60)};
        } else if (role=="grazer" && !grazer) {
            grazer=true;
            s.grazers=num(creature,"count",0);
            s.grazerLiving=creature["status"].str()=="living";
            s.anatomy=anatomy(designed ? *designed : recipe["anatomy"]);
        } else if (role=="predator" && !s.predator) {
            s.predator=creature["status"].str()!="extinct";
            s.predatorAnatomy=anatomy(designed ? *designed : recipe["anatomy"]);
        }
    }
    auto& e=s.environment;
    e.gravity_mg=s.gravityMilliG; e.pressure_Pa=s.pressurePa; e.oxygen_permille=s.oxygenPermille;
    e.temperature_C=s.temperatureC; e.light_permille=s.lightPermille; e.red_permille=s.redPermille;
    e.radiation_permille=s.radiationPermille; e.magnetic_permille=s.magneticPermille;
    e.ocean_permille=s.oceanPermille; e.rain_mm=s.rainMm; e.locked=s.locked ? 1 : 0;
    for (auto n:bodyplan::niches) s.plans[std::size_t(n)]=bodyplan::design(n,e);
    for (const auto& v:doc["bodyPlans"].arr) {
        const auto p=readPlan(v);
        s.plans[std::size_t(p.niche)]=p;
    }

    const auto rgb=[](const plugins::json::Value& c,std::array<float,3> def) {
        if (c.arr.size()!=3) return def;
        return std::array<float,3>{float(c.arr[0].num()),float(c.arr[1].num()),float(c.arr[2].num())};
    };
    s.planned=doc.find("plantPlans")!=nullptr;
    const auto readPlant=[&](const plugins::json::Value& p) {
        Plant x;
        x.layer=p["layer"].str(); x.habit=p["habit"].str(); x.stem=p["stem"].str(); x.leaf=p["leaf"].str();
        x.heightMm=num(p,"heightMm",0); x.crownMm=num(p,"crownMm",0); x.stemMm=num(p,"stemMm",0);
        x.stems=num(p,"stems",1); x.branchAngleMrad=num(p,"branchAngleMrad",0);
        x.leafMm=num(p,"leafMm",0); x.leafWidthMm=num(p,"leafWidthMm",0); x.leafAngleMrad=num(p,"leafAngleMrad",0);
        x.leaves=num(p,"leaves",0); x.coverPermille=num(p,"coverPermille",0);
        x.ribs=p["ribs"].boolean(); x.floats=p["floats"].boolean();
        x.leafColor=rgb(p["leafColor"],x.leafColor); x.stemColor=rgb(p["stemColor"],x.stemColor); x.accent=rgb(p["accent"],x.accent);
        x.autumnColor=rgb(p["autumnColor"],x.autumnColor); x.chillColor=rgb(p["chillColor"],x.chillColor);
        return x;
    };
    for (const auto& p:doc["plantPlans"].arr) if (p["viable"].boolean()) s.plants.push_back(readPlant(p));
    bool atlasAnimals=false;
    // The atlas's species of this place replace the world's plans (AtlasPick.h).
    if (const auto* atlas=atlaspick::atlasOf(doc)) {
        const auto pick=atlaspick::pick(*atlas,atlaspick::placeLatitude(atlaspick::latitudeFromEnv(),s.locked!=0));
        s.fromAtlas=true;
        s.atlasLand=pick.land; s.atlasSea=pick.sea;
        s.planned=true;
        s.plants.clear();
        for (const auto* p:pick.plants) if (p) s.plants.push_back(readPlant(*p));
        const auto anatomyOf=[](const bodyplan::Plan& p) {
            Anatomy a;
            a.trunkMm=std::max<I>(p.lengthMm-p.neckMm-p.headMm-p.tailMm,p.lengthMm/2);
            a.depthMm=p.depthMm; a.widthMm=p.widthMm; a.legMm=p.legMm; a.neckMm=p.neckMm; a.headMm=p.headMm;
            a.tailMm=p.tailMm; a.hornPermille=std::clamp<I>(p.hornMm*1000/std::max<I>(p.headMm,1),0,1000);
            a.earPermille=p.earPermille; a.eyePermille=std::clamp<I>(p.eyePermille/2,0,1000);
            return a;
        };
        bool any=false;
        for (auto n:bodyplan::niches) {
            const auto* v=pick.animals[std::size_t(n)];
            auto& plan=s.plans[std::size_t(n)];
            if (!v) { plan.viable=false; continue; }
            plan=readPlan(*v);
            plan.viable=true;
            any=true;
            s.atlasId[std::size_t(n)]=(*v)["id"].str();
            s.atlasMesh[std::size_t(n)]=(*v)["mesh"].str();
            if (const auto* vec=v->find("vector")) s.atlasVector[std::size_t(n)]=plugins::json::dump(*vec);
        }
        const auto& gz=s.plans[std::size_t(bodyplan::Niche::grazer)];
        const auto& pr=s.plans[std::size_t(bodyplan::Niche::predator)];
        grazer=gz.viable;
        s.grazerLiving=gz.viable;
        if (gz.viable) { s.anatomy=anatomyOf(gz); s.grazers=std::max<I>(s.grazers,16); }
        s.predator=gz.viable && pr.viable;
        if (pr.viable) s.predatorAnatomy=anatomyOf(pr);
        if (!any) { s.grazerLiving=false; s.predator=false; }
        atlasAnimals=any;
    }
    if (s.planned) s.trees=!s.plants.empty();
    s.noAnimals=doc.find("simulated") && !doc["simulated"].boolean() && !grazer;
    if (s.fromAtlas) s.noAnimals=!atlasAnimals;
    // A real planet: what the exoplanet method derived (Surface.h). Its air's CO2 colours the sky.
    auto& sp=s.surfacePlanet;
    if (const auto* x=doc.find("exoplanet"); x && x->isObject()) {
        const auto& v=*x;
        s.name=v["name"].str();
        sp.surface=v["surface"].str("rocky"); sp.climate=v["climate"].str("temperate");
        sp.stage=v["stage"].str("animals");
        if (const auto* w=v.find("liquidWater")) sp.liquidWater=w->boolean(true);
        sp.cloudDeckPa=num(v,"cloudDeckPa",0);
        surface::read(v,sp);
        e.carbon_ppm=num(v,"carbonDioxidePpm",e.carbon_ppm);
        e.nitrogen_permille=std::max<I>(0,1000-e.oxygen_permille-9-e.carbon_ppm/1000);
        // A simulated planet keeps the animals it evolved, whatever stage the estimate gives.
        if (doc["simulated"].boolean() && grazer) sp.stage="animals";
    }
    sp.env=e;
    s.look=surface::look(sp);
    s.cloudDeckPa=s.look.overcast ? sp.cloudDeckPa : 0;   // the sky's overcast glow (Sky.h)
    // No animals on a planet whose life has none: the plans of every niche stay unused.
    if (s.noAnimals || s.look.life<surface::Life::animals)
        for (auto& p:s.plans) p.viable=false;
    if (s.look.life<surface::Life::animals) { s.noAnimals=true; s.grazerLiving=false; s.predator=false; }
    return s;
}

// The visible herd is a scaled sample of the world's grazer count.
inline I herdCapacity(const Spec& s) {
    if (s.grazers<=0) return 2;
    return std::clamp<I>(s.grazers/8,s.grazerLiving ? 8 : 2,48);
}

// Star light sets the light dose of a lit window; a steady (renewable) star keeps the herd alive.
inline eco::Config ecosystemConfig(const Spec& s,const std::string& seed) {
    eco::Config c;
    c.seed=seed;
    c.capacity=herdCapacity(s);
    c.windows=1048576;
    c.renewable=true;
    c.light=eco::Light::season;
    // Selection on: genes set costs and risks, worn-out individuals die.
    c.enabled.genome=true;
    c.enabled.mortality=true;
    c.planet.gravity_mg=std::clamp<I>(s.gravityMilliG,100,5000);
    // Hazard: radiation above Earth's and temperatures far from 15 C wear bodies down.
    c.planet.hazard=std::clamp<I>(std::max<I>(s.radiationPermille-1000,0)/200+
                                  std::abs(s.temperatureC-15)/12,0,16);
    // The herd is the planet's grazer plan (BodyPlan.h); its genes vary that plan.
    c.planet.planned=true;
    c.planet.niche=bodyplan::Niche::grazer;
    // The world's grazer evolved on this planet: the herd varies that body.
    const auto& grazer=s.plan(bodyplan::Niche::grazer);
    c.planet.formed=true;
    c.planet.form={grazer.skeleton,grazer.thermo,grazer.cover,grazer.legPairs,grazer.wingPairs,0};
    auto& e=c.planet.environment;
    e.pressure_Pa=s.pressurePa; e.oxygen_permille=s.oxygenPermille; e.temperature_C=s.temperatureC;
    e.light_permille=s.lightPermille; e.red_permille=s.redPermille; e.radiation_permille=s.radiationPermille;
    e.magnetic_permille=s.magneticPermille; e.ocean_permille=s.oceanPermille; e.rain_mm=s.rainMm;
    e.locked=s.locked ? 1 : 0;
    // A real planet can lie outside the ecosystem's ranges (Venus at 464 C, a field over 2x Earth's):
    // the herd's simulation sees the nearest values it accepts.
    e.temperature_C=std::clamp<I>(e.temperature_C,-100,150); e.pressure_Pa=std::clamp<I>(e.pressure_Pa,0,10000000);
    e.light_permille=std::clamp<I>(e.light_permille,0,5000); e.radiation_permille=std::clamp<I>(e.radiation_permille,0,10000);
    e.magnetic_permille=std::clamp<I>(e.magnetic_permille,0,2000); e.rain_mm=std::clamp<I>(e.rain_mm,0,10000);
    // Enough light at the season peak for about 4 packets per lot, scaled by the star.
    const I peak=std::clamp<I>(s.lightPermille*c.capacity*6/1000/10*10,10,eco::packet_J*eco::maxPackets*c.capacity);
    c.peak_J=peak;
    return c;
}

// Stronger gravity flattens relief; an ocean planet floods more of the map.
inline tw::TerrainSettings terrainSettings(const Spec& s) {
    tw::TerrainSettings t;
    t.seed=0x6e6573697347ULL;
    t.reliefCm=int32_t(std::clamp<I>(1800*1000/std::max<I>(s.gravityMilliG,200),400,4000));
    t.basePeriodCm=9000;
    t.octaves=4;
    return t;
}
inline int32_t seaLevelCm(const Spec& s,const tw::TerrainSettings& t) {
    // Map ocean fraction 0..1000 to a level between -relief and +0.4 relief.
    // Earth (710) sits low in the valleys; a 970 ocean world floods most lowland.
    const I ocean=std::clamp<I>(s.oceanPermille,0,1000);
    return int32_t(-I(t.reliefCm)*9/10+I(t.reliefCm)*ocean*ocean/1000*12/10/1000);
}

// Rig of the primitive deer for gait::solve: bone 0 = body at hip height, then hip, knee, hoof
// per leg (FL, FR, HL, HR). Knees sit half way down, front ones forward and hind ones back, so the
// IK bends them like a carpus and a hock; a bent rest leg leaves reach for a full stride.
inline constexpr float kKneeForward=.22f;   // knee offset, fraction of leg length
inline gait::Rig deerRig(const Anatomy& a) {
    const double leg=std::max(double(a.legMm)*.001,.1), trunk=std::max(double(a.trunkMm)*.001,.2);
    const double width=std::max(double(a.widthMm)*.001,.08), knee=leg*kKneeForward;
    gait::Rig rig;
    rig.bones.push_back({"body",-1,{0,leg,0}});
    rig.body=0;
    const double xs[4]={1,1,-1,-1}, zs[4]={-1,1,-1,1};
    const char* names[4]={"FL","FR","HL","HR"};
    for (int i=0;i<4;++i) {
        const double x=xs[i]*trunk*.34, z=zs[i]*width*.28, kx=xs[i]>0 ? knee : -knee;
        const int hip=int(rig.bones.size());
        rig.bones.push_back({std::string(names[i])+"_hip",0,{x,leg,z}});
        rig.bones.push_back({std::string(names[i])+"_knee",hip,{x+kx,leg*.5,z}});
        rig.bones.push_back({std::string(names[i])+"_hoof",hip+1,{x,0,z}});
        rig.legs.push_back({hip,hip+1,hip+2});
    }
    return rig;
}

// --- ECS components of the scene.
struct Ground { tw::TerrainSettings terrain; int32_t seaCm=0; };
struct Creature {
    I id=-1, founder=0, parent=-1, patch=0;
    float scale=1;      // body scale of this individual around the species anatomy (size gene)
    float legScale=1;   // leg length factor (limbs gene)
    float growth=1;     // 0.6 at birth, grows to 1
    eco::Genome genes{};
    float stamina=1;    // sprint left, 1 = the full endurance of the grazer plan
    float alarm=0;      // seconds of flight left: set by a hunter in sight, passed on through the herd
    bool resting=false; // asleep: outside the grazers' active hours (Biome.h activity), lying in a huddle
    bool away=false;    // migrated off the map: not drawn, waits at the map edge until the herd returns
};
// A predator of the planet's predator plan. Warm-blooded plans hunt in a pack and run prey down,
// cold-blooded ones wait near a meadow and lunge (behavior::Tactic). Catches are counted, not eaten:
// deaths come only from the ecosystem ledger.
enum class Hunt : int { patrol, stalk, chase, feed, rest };
struct Hunter {
    I index=0;
    float rest=0;       // seconds left of feed or rest
    Hunt state=Hunt::patrol;
    float stamina=1;
    I target=-1;        // ecosystem id of the stalked grazer
    float homeX=0, homeZ=0;   // den (pack) or cover at a meadow (ambush)
    bool resting=false;       // outside the predators' active hours: lying at the den
    bool away=false;          // followed the herd off the map
};
struct Motion {
    float x=0, y=0, z=0;
    float heading=0;    // radians around +Y, 0 looks along +X
    float speed=0;      // m/s
};
// Hook for the gait thread: the walk cycle phase in [0,1) and how far into a stride we are.
// A skeleton/gait system reads Pose and writes bone transforms; the demo poses legs from it.
// Flyers and swimmers advance the phase by their wing or tail beat instead.
struct Pose { float phase=0; float stride=1; bool walking=false; };
// One plant of the grove; layer indexes Spec::plants (0 with the old single tree mesh).
struct Tree { float x=0, y=0, z=0, scale=1, yaw=0; int layer=0; };
// An animal of the flyer, swimmer or crawler plan. These niches are not in the ecosystem ledger
// (it carries the grazer population); their numbers are fixed per planet and they do not die.
enum class Mode : int { cruise, land, perched, takeoff, pause, flee };
struct Critter {
    bodyplan::Niche niche=bodyplan::Niche::flyer;
    I index=0;
    Mode mode=Mode::cruise;
    float timer=0;      // seconds left in the current mode
    float stamina=1;
    float scale=1;      // individual size around the plan
    float homeX=0, homeZ=0;   // roost, school ground or foraging spot
    float landX=0, landZ=0;
    float wing=0;       // flyers: wing angle above the horizontal, radians (for the renderer)
    bool away=false;    // flyers: migrated off the map, not drawn
};

struct Stats {
    I ticks=0, windows=0, alive=0, spawned=0, removed=0;
    I chases=0, catches=0;   // hunts started, grazers reached
    I flushes=0;             // perched flyers put up by a walker
    I scatters=0;            // swimmers startled by a flyer overhead
    I departures=0, returns=0;   // seasonal migrations of the herd begun and ended (Biome.h migrations)
    I flights=0;             // the same for the flock
};

// Vegetation of one biome and layer on the map (Landscape.h): Tree.layer indexes Herd::flora().
struct Flora { int biome=-1; Plant plant; };

// Where the scene stands on the planet. latitudeTenths (if set) picks the biome there; otherwise
// biome (an atlas id), otherwise landscape::home(): a land biome with grazers, one they migrate
// from first. biomes=false keeps the old one-climate scene (Spec::plants everywhere, no clock).
struct Place {
    bool biomes=true;
    bool hasLatitude=false;
    I latitudeTenths=0;
    int biome=-1;
    I tenthsPerKm=1000;            // map metre = 0.1 degree of latitude
    I planetMetresPerMetre=200;    // relief exaggeration: hills reach the montane biomes
};

// A plant plan of an atlas biome as the scene's Plant (same fields as a world reply's plantPlans).
inline Plant toPlant(const plantplan::Plan& p) {
    Plant x;
    x.layer=plantplan::name(p.layer); x.habit=plantplan::name(p.habit); x.stem=plantplan::name(p.stem); x.leaf=plantplan::name(p.leaf);
    x.heightMm=p.heightMm; x.crownMm=p.crownMm; x.stemMm=p.stemMm; x.stems=p.stems; x.branchAngleMrad=p.branchAngleMrad;
    x.leafMm=p.leafMm; x.leafWidthMm=p.leafWidthMm; x.leafAngleMrad=p.leafAngleMrad; x.leaves=p.leaves;
    x.coverPermille=p.coverPermille; x.ribs=p.ribs; x.floats=p.floats;
    const auto f=[](const std::array<I,3>& c) { return std::array<float,3>{float(c[0])*.001f,float(c[1])*.001f,float(c[2])*.001f}; };
    x.leafColor=f(p.leafColor); x.stemColor=f(p.stemColor); x.accent=f(p.accent);
    return x;
}

// Gene → look. The same mapping Genome.h uses for the morphospace/1 colour, in floats.
inline std::array<float,3> coatRgb(const eco::Genome& g) {
    const float h=float(g[eco::hue]&255)/256.f*6.f, f=h-std::floor(h);
    const float hi=(350.f+500.f*float(g[eco::pattern])/255.f)/1000.f, lo=hi/4, up=lo+(hi-lo)*f, dn=hi-(hi-lo)*f;
    switch (int(h)) {
        case 0: return {hi,up,lo};
        case 1: return {dn,hi,lo};
        case 2: return {lo,hi,up};
        case 3: return {lo,dn,hi};
        case 4: return {up,lo,hi};
        default: return {hi,lo,dn};
    }
}
inline float sizeScale(const eco::Genome& g) { return .75f+.55f*float(g[eco::size])/255.f; }
inline float legScale(const eco::Genome& g) { return .75f+.5f*float(g[eco::limbs])/255.f; }

inline std::uint64_t hash(std::uint64_t a,std::uint64_t b) { return tw::detail::mix64(a*0x9e3779b97f4a7c15ULL^tw::detail::mix64(b)); }
inline float unit(std::uint64_t h) { return float(h>>40)/float(1ull<<24); }

// Behaviour of every niche on this planet (src/Behavior.h). Grazer and predator keep the gait of the
// body the scene draws for them (the deer anatomy), so their speeds use its legs.
inline std::array<behavior::Params,5> behaviors(const Spec& s) {
    std::array<behavior::Params,5> out{};
    for (auto n:bodyplan::niches) {
        const I leg=n==bodyplan::Niche::grazer ? s.anatomy.legMm : n==bodyplan::Niche::predator ? s.predatorAnatomy.legMm : -1;
        out[std::size_t(n)]=behavior::derive(s.plan(n),s.environment,leg);
    }
    return out;
}

class Herd {
public:
    static constexpr float kDt=1.f/30.f;      // fixed simulation step
    static constexpr I kTicksPerWindow=45;     // one ecosystem window per 1.5 s
    static constexpr float kArena=70.f;        // half-size of the walkable square, metres
    static constexpr float kLand=kArena+10.f;  // half-size of the drawn terrain
    static constexpr float kSea=kArena+40.f;   // swimmers keep inside this square
    static constexpr float kPi=3.14159265f, kTau=6.2831853f;

    explicit Herd(Spec spec,std::string seed="genesis-scene",Place place={}) : spec_(std::move(spec)), behave_(behaviors(spec_)) {
        ground_=world_.create();
        auto& g=world_.add<Ground>(ground_);
        g.terrain=terrainSettings(spec_);
        g.seaCm=seaLevelCm(spec_,g.terrain);
        placePatches();
        home_=patch_;
        if (place.biomes && spec_.planned) lay(place);
        population_=world_.create();
        world_.add<eco::State>(population_,eco::opening(ecosystemConfig(spec_,seed)));
        if (spec_.trees) plantGrove();
        canopy_=canopy();
        if (spec_.predator && spec_.grazerLiving) release();   // no hunters without prey
        sync();
        if (spec_.grazerLiving) {   // the other niches live where the grazers do
            releaseFlyers();
            releaseSwimmers();
            releaseCrawlers();
        }
    }

    const Spec& spec() const { return spec_; }
    World& world() { return world_; }
    const eco::State& population() { return world_.get<eco::State>(population_); }
    const Ground& ground() { return world_.get<Ground>(ground_); }
    const Stats& stats() const { return stats_; }
    std::array<std::pair<float,float>,2> patches() const { return patch_; }
    const behavior::Params& behavior(bodyplan::Niche n) const { return behave_[std::size_t(n)]; }

    // ---- biomes (Landscape.h): null / -1 when the scene has one climate only.
    const biome::Atlas* atlas() const { return atlas_.get(); }
    const landscape::Map* map() const { return atlas_ ? &map_ : nullptr; }
    int homeBiome() const { return homeBiome_; }
    // The biome the herd lives in now: its home, or where it spends the lean season.
    int hereBiome() const { return migrating_ && route_ ? route_->to : homeBiome_; }
    const std::vector<Flora>& flora() const { return flora_; }
    const biome::Migration* route() const { return route_ ? &*route_ : nullptr; }
    const biome::Migration* flockRoute() const { return flockRoute_ ? &*flockRoute_ : nullptr; }
    bool routeOffMap() const { return offMap_; }
    bool migrating() const { return migrating_; }
    bool flockMigrating() const { return flockMigrating_; }
    std::array<std::pair<float,float>,2> homePatches() const { return home_; }
    std::array<std::pair<float,float>,2> leanPatches() const { return lean_; }
    // Biome at a map point (metres), -1 without biomes.
    int biomeAt(float x,float z) {
        if (!atlas_) return -1;
        return map_.biome(mm(x),mm(z),mm(heightAt(x,z)));
    }
    int biomePick(float x,float z,std::uint64_t salt) {
        if (!atlas_) return -1;
        return map_.pick(mm(x),mm(z),mm(heightAt(x,z)),salt);
    }

    // ---- the clock: time of day and year (permille; Biome.h moment conventions). Until the
    // first call every niche is always active and nobody migrates.
    void setClock(I yearPermille,I dayPermille) {
        clocked_=true;
        year_=((yearPermille%1000)+1000)%1000;
        day_=((dayPermille%1000)+1000)%1000;
        if (!atlas_) return;
        const int month=landscape::month(year_);
        const bool go=route_ && landscape::away(*route_,month);
        if (go!=migrating_) {
            migrating_=go;
            patch_=go ? lean_ : home_;
            ++(go ? stats_.departures : stats_.returns);
            // The young follow their mothers, the hunters follow the herd (Hunter patrols use patch_).
        }
        const bool fly=flockRoute_ && landscape::away(*flockRoute_,month);
        if (fly!=flockMigrating_) {
            flockMigrating_=fly;
            ++stats_.flights;
            world_.each<Critter>([&](Entity,Critter& c) {
                if (c.niche!=bodyplan::Niche::flyer) return;
                c.homeX=fly ? flockLean_.first : flockHome_.first;
                c.homeZ=fly ? flockLean_.second : flockHome_.second;
                if (c.mode==Mode::perched || c.mode==Mode::land) { c.mode=Mode::takeoff; c.timer=30.f; }
            });
        }
    }
    bool clocked() const { return clocked_; }
    I dayPermille() const { return day_; }
    I yearPermille() const { return year_; }
    // Whether the niche is about now, from the atlas activity of the biome it lives in.
    bool awake(bodyplan::Niche n) const {
        if (!clocked_ || !atlas_) return true;
        const int b=n==bodyplan::Niche::flyer ? (flockMigrating_ && flockRoute_ ? flockRoute_->to : homeBiome_) : hereBiome();
        const auto& a=atlas_->biomes[std::size_t(b)].animals[std::size_t(n)];
        if (!a.present) return true;
        return landscape::active(a,atlas_->planet.dayHours,day_);
    }
    I count(bodyplan::Niche n) {
        I k=0;
        world_.each<Critter>([&](Entity,Critter& c) { k+=c.niche==n; });
        return k;
    }

    // Mean genome of the visible herd (zeros when empty).
    eco::Genome meanGenes() {
        eco::Genome sum{};
        I n=0;
        world_.each<Creature>([&](Entity,Creature& c) { for (int k=0;k<eco::geneCount;++k) sum[k]+=c.genes[k]; ++n; });
        if (n) for (auto& x:sum) x=int(x/n);
        return sum;
    }

    float heightAt(float x,float z) {
        const auto& g=ground();
        return float(tw::heightAtCm(g.terrain,std::lround(x*100.f),std::lround(z*100.f)))*.01f;
    }
    float seaLevel() { return float(ground().seaCm)*.01f; }
    // Sea floor for swimmers. The window draws terrain only out to kLand; past it the sea plane is
    // open ocean, so the floor there lies at least 8 m down whatever the noise says.
    float floorAt(float x,float z) {
        const float y=heightAt(x,z);
        return std::fabs(x)>kLand || std::fabs(z)>kLand ? std::min(y,seaLevel()-8.f) : y;
    }

    // Walk speed from leg length and gravity: v = sqrt(Fr * g * L), Fr = 0.25 (Behavior.h), slower
    // for a cold-blooded plan in the cold.
    float walkSpeed() const {
        const auto& b=behavior(bodyplan::Niche::grazer);
        if (speed_>0) return speed_*float(b.activityPermille)/1000.f;
        return std::max(mps(b.cruiseMmS),.05f);
    }

    // Stride per walk cycle from the gait solver (gait::Result::stride, metres at scale 1).
    // Pose.phase then advances by distance / stride, so hooves keep their footfalls.
    // The solver's speed replaces the Froude estimate (it is lower when the stride is reach-limited).
    void setStride(float stride,float speed) {
        stride_=stride;
        if (speed>0) speed_=speed;
        world_.each<Creature,Pose>([&](Entity,Creature& c,Pose& p) { p.stride=stride_*c.legScale; });
    }
    void setHunterStride(float stride) {
        hunterStride_=stride;
        world_.each<Hunter,Pose>([&](Entity,Hunter&,Pose& p) { p.stride=hunterStride_; });
    }

    void tick() {
        ++stats_.ticks;
        if (stats_.ticks%kTicksPerWindow==0) {
            eco::commit(world_,population_);
            ++stats_.windows;
            sync();
        }
        move();
    }

private:
    static I mm(float m) { return I(std::lround(m*1000.f)); }
    static float mps(I mmS) { return float(mmS)*.001f; }

    // Lay the planet's biomes on the map (Landscape.h): the home biome under the meadows, its
    // neighbours where latitude, relief and the rain shadow put them; the herd's and the flock's
    // lean-season ranges where their migration leads (on the map, or off its edge).
    void lay(const Place& place) {
        biome::Planet planet;
        planet.env=spec_.environment;
        atlas_=std::make_unique<biome::Atlas>(biome::atlas(planet));
        int home=-1;
        if (place.hasLatitude) home=biome::biomeAt(*atlas_,place.latitudeTenths,200);
        if (home<0 && place.biome>=0 && std::size_t(place.biome)<atlas_->biomes.size()) home=place.biome;
        if (home<0) home=landscape::home(*atlas_);
        if (home<0 || biome::marine(atlas_->biomes[std::size_t(home)].kind)) { atlas_.reset(); return; }
        homeBiome_=home;
        const float h0=(heightAt(patch_[0].first,patch_[0].second)+heightAt(patch_[1].first,patch_[1].second))*.5f;
        auto l=landscape::around(*atlas_,home,mm(h0),I(ground().seaCm)*10);
        l.tenthsPerKm=place.tenthsPerKm;
        l.planetMetresPerMetre=place.planetMetresPerMetre;
        map_=landscape::Map(*atlas_,l);
        // The meadows lie in the home biome.
        for (auto& pt:patch_) if (biomeAt(pt.first,pt.second)!=home) {
            const auto near=spots(home,pt.first,pt.second);
            if (!near.empty()) pt=near.front();
        }
        home_=patch_;
        lean_=home_;
        for (const auto& m:atlas_->migrations) {
            if (m.from!=home) continue;
            if (m.niche==bodyplan::Niche::grazer && !route_) route_=m;
            if (m.niche==bodyplan::Niche::flyer && !flockRoute_) flockRoute_=m;
            if (m.niche==bodyplan::Niche::predator) huntersFollow_=true;
        }
        if (route_) {
            for (int i=0;i<2;++i) {
                const auto near=spots(route_->to,home_[std::size_t(i)].first,home_[std::size_t(i)].second);
                if (near.empty()) { offMap_=true; break; }
                lean_[std::size_t(i)]=near.front();
            }
            if (offMap_) {
                // Off the map toward the destination: north (-Z) when it lies poleward of north.
                const float side=edgeSide(route_->to);
                for (int i=0;i<2;++i) lean_[std::size_t(i)]=edgeSpot(side,home_[std::size_t(i)].first,4.f);
            }
        }
    }
    // -1: the destination lies north (-Z), +1: south.
    float edgeSide(int to) const {
        const auto* a=landscape::anchor(*atlas_,to);
        const I lat=a ? a->latTenths : atlas_->biomes[std::size_t(to)].latMeanTenths;
        return lat>map_.layout().originLatTenths ? -1.f : 1.f;
    }
    // Dry land closest to the map edge on one side (-1 north, +1 south), nearest to x along it.
    std::pair<float,float> edgeSpot(float side,float x,float inset) {
        const float sea=seaLevel();
        for (float d=inset;d<kArena;d+=2.f) {
            float best=1e30f, bx=0;
            for (float px=-kArena+inset;px<=kArena-inset;px+=2.f)
                if (heightAt(px,side*(kArena-d))>=sea+.6f && std::fabs(px-x)<best) { best=std::fabs(px-x); bx=px; }
            if (best<1e29f) return {bx,side*(kArena-d)};
        }
        return {x,0.f};
    }
    // Dry land of a biome on the map, nearest to (x, z) first.
    std::vector<std::pair<float,float>> spots(int biomeId,float x,float z,std::size_t most=1) {
        const float sea=seaLevel();
        const auto found=map_.find(biomeId,mm(kArena-6.f),4000,mm(x),mm(z),
            [&](I xm,I zm) { return mm(heightAt(float(xm)*.001f,float(zm)*.001f)); },64);
        std::vector<std::pair<float,float>> out;
        for (const auto& q:found) {
            const float px=float(q[0])*.001f, pz=float(q[1])*.001f;
            if (heightAt(px,pz)<sea+.6f) continue;
            out.push_back({px,pz});
            if (out.size()>=most) break;
        }
        return out;
    }
    static float metres(I mm) { return float(mm)*.001f; }
    static float turn(float heading,float want,float rate) {
        const float d=std::remainder(want-heading,kTau);
        return std::remainder(heading+std::clamp(d,-rate*kDt,rate*kDt),kTau);
    }
    static float dist2(float ax,float az,float bx,float bz) { return (ax-bx)*(ax-bx)+(az-bz)*(az-bz); }

    void placePatches() {
        // Pick the land point nearest to each meadow anchor, so a wet planet keeps its herd dry.
        const std::pair<float,float> anchor[2]={{-22.f,-6.f},{24.f,10.f}};
        const float sea=seaLevel();
        for (int p=0;p<2;++p) {
            patch_[p]=anchor[p];
            float best=1e30f;
            for (int iz=-12;iz<=12;++iz) for (int ix=-12;ix<=12;++ix) {
                const float x=float(ix)*5.f, z=float(iz)*5.f;
                if (heightAt(x,z)<sea+.6f) continue;
                const float d=(x-anchor[p].first)*(x-anchor[p].first)+(z-anchor[p].second)*(z-anchor[p].second);
                if (d<best) { best=d; patch_[p]={x,z}; }
            }
        }
    }

    void plantGrove() {
        const float sea=seaLevel();
        if (!spec_.planned) {
            // Schema 26 to 28: one tree form, density from the producer share of the community.
            const I count=std::clamp<I>(spec_.producersMilli/12,6,60);
            I planted=0;
            for (I i=0;planted<count && i<count*8;++i) {
                const auto h=hash(0x7472656573ULL,std::uint64_t(i));
                const float x=(unit(h)*2.f-1.f)*kArena, z=(unit(hash(h,1))*2.f-1.f)*kArena;
                const float y=heightAt(x,z);
                if (y<sea+.4f) continue;
                const auto e=world_.create();
                world_.add<Tree>(e,Tree{x,y,z,.7f+.6f*unit(hash(h,2)),6.2831853f*unit(hash(h,3))});
                ++planted;
            }
            return;
        }
        if (atlas_) { plantBiomes(); return; }
        // Schema 29: every viable layer, its count from the layer's cover. Tall plants keep
        // the meadows clear (the herd grazes there); ground plants cluster around them.
        for (std::size_t li=0;li<spec_.plants.size();++li) {
            const auto& p=spec_.plants[li];
            const I cover=p.coverPermille;
            const bool aquatic=p.layer=="aquatic", ground=p.layer=="ground";
            const I count=p.layer=="canopy" ? std::clamp<I>(cover/10,cover>0 ? 6 : 0,90)
                        : p.layer=="shrub" ? std::clamp<I>(cover/4,cover>0 ? 24 : 0,220)
                        : ground ? std::clamp<I>(cover*7/10,cover>0 ? 80 : 0,700)
                        : std::clamp<I>(cover/4,0,120);
            const float h=float(p.heightMm)*.001f;
            I planted=0;
            for (I i=0;planted<count && i<count*12;++i) {
                const auto r=hash(0x706c616e74ULL+li,std::uint64_t(i));
                float x=(unit(r)*2.f-1.f)*kArena, z=(unit(hash(r,1))*2.f-1.f)*kArena;
                if (ground && i%3!=0) {
                    // Two thirds of the ground plants grow in the meadows, within 28 m of a patch.
                    const auto& m=patch_[std::size_t(i/3%2)];
                    const float a=6.2831853f*unit(hash(r,4)), d=28.f*std::sqrt(unit(hash(r,5)));
                    x=m.first+d*std::cos(a); z=m.second+d*std::sin(a);
                }
                const float y=heightAt(x,z);
                if (aquatic) { if (y>sea-.4f || y<sea-h*.9f) continue; }
                else if (y<sea+.4f) continue;
                if (!ground && !aquatic) {
                    bool clear=true;
                    for (const auto& m:patch_) {
                        const float dx=x-m.first, dz=z-m.second;
                        if (dx*dx+dz*dz<(p.layer=="canopy" ? 196.f : 36.f)) clear=false;
                    }
                    if (!clear) continue;
                }
                const auto e=world_.create();
                world_.add<Tree>(e,Tree{x,y,z,.7f+.6f*unit(hash(r,2)),6.2831853f*unit(hash(r,3)),int(li)});
                ++planted;
            }
        }
    }

    // Count of plants of a layer for a cover (permille), as the one-climate grove plants them.
    static I layerCount(plantplan::Layer l,I cover) {
        switch (l) {
            case plantplan::Layer::canopy: return std::clamp<I>(cover/10,cover>0 ? 6 : 0,90);
            case plantplan::Layer::shrub: return std::clamp<I>(cover/4,cover>0 ? 24 : 0,220);
            case plantplan::Layer::ground: return std::clamp<I>(cover*7/10,cover>0 ? 80 : 0,700);
            default: return std::clamp<I>(cover/4,0,120);
        }
    }

    // Biome vegetation: every layer of every biome on the map, planted where its biome is (the
    // ecotone mixes both sides of a border), as dense as that biome's own cover of the layer.
    void plantBiomes() {
        const float sea=seaLevel();
        // Biomes on the map, from a 4 m grid.
        std::vector<int> present;
        for (float z=-kArena;z<=kArena;z+=4.f) for (float x=-kArena;x<=kArena;x+=4.f) {
            const int b=biomeAt(x,z);
            if (b>=0 && std::find(present.begin(),present.end(),b)==present.end()) present.push_back(b);
        }
        std::sort(present.begin(),present.end());
        const plantplan::Layer layers[4]={plantplan::Layer::canopy,plantplan::Layer::shrub,plantplan::Layer::ground,plantplan::Layer::aquatic};
        for (std::size_t li=0;li<4;++li) {
            const auto layer=layers[li];
            std::map<int,int> entry;    // biome -> flora index
            I most=0;
            for (int b:present) if (const auto* p=map_.plant(b,layer)) {
                entry[b]=int(flora_.size());
                flora_.push_back({b,toPlant(*p)});
                most=std::max(most,p->coverPermille);
            }
            if (!most) continue;
            const bool aquatic=layer==plantplan::Layer::aquatic, groundLayer=layer==plantplan::Layer::ground;
            const I count=layerCount(layer,most);
            I planted=0;
            for (I i=0;planted<count && i<count*12;++i) {
                const auto r=hash(0x62696f6dULL+li,std::uint64_t(i));
                float x=(unit(r)*2.f-1.f)*kArena, z=(unit(hash(r,1))*2.f-1.f)*kArena;
                if (groundLayer && i%3!=0) {
                    const auto& m=patch_[std::size_t(i/3%2)];
                    const float a=6.2831853f*unit(hash(r,4)), d=28.f*std::sqrt(unit(hash(r,5)));
                    x=m.first+d*std::cos(a); z=m.second+d*std::sin(a);
                    if (std::fabs(x)>kArena || std::fabs(z)>kArena) continue;
                }
                const float y=heightAt(x,z);
                const int b=biomePick(x,z,r);
                const auto it=entry.find(b);
                if (it==entry.end()) continue;
                const auto& p=flora_[std::size_t(it->second)].plant;
                const float h=float(p.heightMm)*.001f;
                // Thinner where this biome covers less than the densest one.
                if (unit(hash(r,6))*float(most)>float(p.coverPermille)) { ++planted; continue; }
                if (aquatic) { if (y>sea-.4f || y<sea-h*.9f) continue; }
                else if (y<sea+.4f) continue;
                if (!groundLayer && !aquatic) {
                    bool clear=true;
                    for (const auto& m:home_) {
                        const float dx=x-m.first, dz=z-m.second;
                        if (dx*dx+dz*dz<(layer==plantplan::Layer::canopy ? 196.f : 36.f)) clear=false;
                    }
                    if (!clear) continue;
                }
                const auto e=world_.create();
                world_.add<Tree>(e,Tree{x,y,z,.7f+.6f*unit(hash(r,2)),6.2831853f*unit(hash(r,3)),it->second});
                ++planted;
            }
        }
    }

    // Match Creature entities to the living individuals of the ecosystem: spawn births
    // next to their parent, remove deaths.
    void sync() {
        const auto& s=world_.get<eco::State>(population_);
        std::map<I,const eco::Node*> nodes;
        for (const auto& n:s.nodes) nodes[n.id]=&n;
        std::map<I,I> living;
        for (const auto& l:s.life) living[l.id]=l.patch;
        std::map<I,Entity> present;
        std::vector<Entity> gone;
        world_.each<Creature>([&](Entity e,Creature& c) {
            if (!living.count(c.id)) gone.push_back(e);
            else { c.patch=living[c.id]; present[c.id]=e; }
        });
        for (auto e:gone) { world_.destroy(e); ++stats_.removed; }
        for (const auto& [id,patch]:living) {
            if (present.count(id) || spec_.noAnimals) continue;
            const auto* n=nodes.count(id) ? nodes[id] : nullptr;
            Creature c{id,n ? n->founder : 0,n ? n->parent : -1,patch};
            const auto h=hash(0x68657264ULL,std::uint64_t(id));
            if (n) c.genes=n->genes;
            c.scale=sizeScale(c.genes)*(.95f+.1f*unit(h));
            c.legScale=legScale(c.genes);
            Motion m;
            if (c.parent>=0 && present.count(c.parent)) {
                const auto& pm=world_.get<Motion>(present[c.parent]);
                m.x=pm.x+(unit(hash(h,1))-.5f)*3.f;
                m.z=pm.z+(unit(hash(h,2))-.5f)*3.f;
                c.growth=.6f;   // newborns start small and grow up in move()
            } else {
                m.x=patch_[patch].first+(unit(hash(h,1))-.5f)*12.f;
                m.z=patch_[patch].second+(unit(hash(h,2))-.5f)*12.f;
            }
            m.heading=6.2831853f*unit(hash(h,3));
            m.x=std::clamp(m.x,-kArena,kArena); m.z=std::clamp(m.z,-kArena,kArena);
            if (heightAt(m.x,m.z)<seaLevel()-.4f) { m.x=patch_[patch].first; m.z=patch_[patch].second; }   // born on dry land
            m.y=heightAt(m.x,m.z);
            const auto e=world_.create();
            world_.add<Creature>(e,c);
            world_.add<Motion>(e,m);
            const float base=stride_>0 ? stride_ : 1.2f*float(spec_.anatomy.legMm)/1000.f;
            world_.add<Pose>(e,Pose{unit(hash(h,4)),base*c.legScale,false});
            present[id]=e;
            ++stats_.spawned;
        }
        stats_.alive=I(living.size());
    }

    // Predators: one per ~80 permille of the community, at least one when the species exists.
    // A pack starts together between the meadows; ambushers each take the edge of a meadow.
    void release() {
        const I count=std::clamp<I>(spec_.predatorsMilli/80,1,4);
        const bool ambush=behavior(bodyplan::Niche::predator).tactic==behavior::Tactic::ambush;
        for (I i=0;i<count;++i) {
            const auto h=hash(0x68756e74ULL,std::uint64_t(i));
            Motion m;
            const auto [px,pz]=patch_[std::size_t(i%2)];
            m.x=px+(unit(h)-.5f)*40.f; m.z=pz+(unit(hash(h,1))-.5f)*40.f;
            m.x=std::clamp(m.x,-kArena,kArena); m.z=std::clamp(m.z,-kArena,kArena);
            if (heightAt(m.x,m.z)<seaLevel()+.2f) { m.x=px; m.z=pz; }
            m.y=heightAt(m.x,m.z); m.heading=6.2831853f*unit(hash(h,2));
            Hunter k{i};
            k.homeX=ambush ? px+(unit(hash(h,4))-.5f)*16.f : m.x;
            k.homeZ=ambush ? pz+(unit(hash(h,5))-.5f)*16.f : m.z;
            if (heightAt(k.homeX,k.homeZ)<seaLevel()+.2f) { k.homeX=px; k.homeZ=pz; }
            const auto e=world_.create();
            world_.add<Hunter>(e,k);
            world_.add<Motion>(e,m);
            world_.add<Pose>(e,Pose{unit(hash(h,3)),1.2f*float(spec_.predatorAnatomy.legMm)/1000.f,false});
        }
    }

    void addCritter(bodyplan::Niche n,I i,float x,float y,float z,float hx,float hz,float stride) {
        const auto h=hash(0x63726974ULL+std::uint64_t(n),std::uint64_t(i));
        Critter c;
        c.niche=n; c.index=i; c.homeX=hx; c.homeZ=hz;
        c.scale=.9f+.2f*unit(hash(h,1));
        c.timer=4.f+20.f*unit(hash(h,2));
        Motion m{x,y,z,kTau*unit(hash(h,3)),0};
        const auto e=world_.create();
        world_.add<Critter>(e,c);
        world_.add<Motion>(e,m);
        world_.add<Pose>(e,Pose{unit(hash(h,4)),stride,true});
    }

    // Top of the tallest land plant (Tree.scale goes to 1.3): flyers cruise above it.
    float canopy() const {
        if (!spec_.trees) return 0;
        if (!spec_.planned) return float(spec_.growth.leaderMm)*.0013f;
        I top=0;
        for (const auto& p:spec_.plants) if (p.layer!="aquatic") top=std::max(top,p.heightMm);
        if (atlas_) {
            top=0;
            for (const auto& f:flora_) if (f.plant.layer!="aquatic") top=std::max(top,f.plant.heightMm);
        }
        return float(top)*.0013f;
    }

    // Flyers: a loose flock around a roost (the first tree, else a meadow), more of them when flight is easy.
    void releaseFlyers() {
        const auto& b=behavior(bodyplan::Niche::flyer);
        if (!b.present) return;
        const I count=std::clamp<I>(4+8000/std::max<I>(spec_.plan(bodyplan::Niche::flyer).flightPermille,500),4,14);
        float rx=patch_[1].first, rz=patch_[1].second;
        world_.each<Tree>([&](Entity,Tree& t) { if (rx==patch_[1].first && rz==patch_[1].second) { rx=t.x; rz=t.z; } });
        flockHome_=flockLean_={rx,rz};
        if (atlas_ && flockRoute_) {
            const auto near=spots(flockRoute_->to,rx,rz);
            if (!near.empty()) flockLean_=near.front();
            else { flockOffMap_=true; flockLean_={std::clamp(rx,-kArena+14.f,kArena-14.f),edgeSide(flockRoute_->to)*(kArena-14.f)}; }
            // Flyers cross water: their exit needs no land.
        }
        for (I i=0;i<count;++i) {
            const auto h=hash(0x666c79ULL,std::uint64_t(i));
            const float x=rx+(unit(h)-.5f)*30.f, z=rz+(unit(hash(h,1))-.5f)*30.f;
            const float y=std::max(heightAt(x,z),seaLevel())+canopy_+metres(b.heightMm)*(.8f+.4f*unit(hash(h,2)));
            addCritter(bodyplan::Niche::flyer,i,x,y,z,rx,rz,1);
        }
    }

    // Water deep enough to swim in (at least 1 m), on a 2.5 m grid out to the swimmers' square.
    std::vector<std::array<float,3>> water() {
        std::vector<std::array<float,3>> out;
        const float sea=seaLevel();
        const int n=int(kSea/2.5f)-2;
        for (int iz=-n;iz<=n;++iz) for (int ix=-n;ix<=n;++ix) {
            const float x=float(ix)*2.5f, z=float(iz)*2.5f, d=sea-floorAt(x,z);
            if (d>=1.f) out.push_back({x,z,d});
        }
        return out;
    }

    // Swimmers: one school in the water closest to the middle of the map that is at least 2 m deep
    // (a lake on the land, else the open sea off its coast); none when the plan is not viable.
    void releaseSwimmers() {
        const auto& b=behavior(bodyplan::Niche::swimmer);
        if (!b.present) return;
        const auto pools=water();
        std::array<float,3> home{0,0,-1};
        for (const auto& p:pools)
            if (p[2]>=2.f && (home[2]<0 || p[0]*p[0]+p[1]*p[1]<home[0]*home[0]+home[1]*home[1])) home=p;
        if (home[2]<0) return;
        const I count=std::clamp<I>(spec_.oceanPermille/40,6,24);
        const float sea=seaLevel();
        I made=0;
        for (I i=0;made<count && i<count*20;++i) {
            const auto h=hash(0x7377696dULL,std::uint64_t(i));
            const float x=home[0]+(unit(h)-.5f)*10.f, z=home[1]+(unit(hash(h,1))-.5f)*10.f, floor=floorAt(x,z);
            if (sea-floor<.6f || std::fabs(x)>kSea || std::fabs(z)>kSea) continue;
            const float y=std::clamp(sea-metres(b.heightMm),floor+.15f,sea-.1f);
            addCritter(bodyplan::Niche::swimmer,made++,x,y,z,home[0],home[1],1);
        }
    }

    // Crawlers: a few at each of the first trees (litter under the crown), else at the meadows.
    void releaseCrawlers() {
        const auto& b=behavior(bodyplan::Niche::crawler);
        if (!b.present) return;
        std::vector<std::pair<float,float>> spots;
        world_.each<Tree>([&](Entity,Tree& t) { if (spots.size()<6) spots.push_back({t.x,t.z}); });
        if (spots.empty()) spots={patch_[0],patch_[1]};
        const auto& p=spec_.plan(bodyplan::Niche::crawler);
        const float stride=std::max(metres(std::max<I>(p.legMm,1))*1.2f,.002f);
        const float sea=seaLevel();
        I made=0;
        for (I i=0;made<24 && i<200;++i) {
            const auto h=hash(0x637261776cULL,std::uint64_t(i));
            const auto [sx,sz]=spots[std::size_t(i)%spots.size()];
            const float x=sx+(unit(h)-.5f)*4.f, z=sz+(unit(hash(h,1))-.5f)*4.f, y=heightAt(x,z);
            if (y<sea+.1f) continue;
            addCritter(bodyplan::Niche::crawler,made++,x,y,z,sx,sz,stride);
        }
    }

    // Step a body along its heading on the terrain; turn back at deep water and at the arena edge.
    void stride(Motion& m,Pose& p,float scale,float sea) {
        float nx=m.x+std::cos(m.heading)*m.speed*kDt, nz=m.z+std::sin(m.heading)*m.speed*kDt;
        nx=std::clamp(nx,-kArena,kArena); nz=std::clamp(nz,-kArena,kArena);
        const float ny=heightAt(nx,nz);
        if (ny<sea-.4f) { m.heading+=kPi; m.speed*=.5f; }
        else { m.x=nx; m.z=nz; m.y=ny; }
        p.walking=m.speed>.05f;
        p.phase=std::fmod(p.phase+m.speed*kDt/std::max(p.stride*scale,.05f),1.f);
    }

    struct Seen { I id; float x,z,heading,alarm,growth; };

    void move() {
        const float sea=seaLevel();
        std::vector<std::array<float,2>> hunters;
        std::vector<Seen> prey;
        world_.each<Hunter,Motion>([&](Entity,Hunter& k,Motion& m) { if (!k.away) hunters.push_back({m.x,m.z}); });
        world_.each<Creature,Motion>([&](Entity,Creature& c,Motion& m) { if (!c.away) prey.push_back({c.id,m.x,m.z,m.heading,c.alarm,c.growth}); });
        moveHunters(prey,sea);
        moveHerd(prey,hunters,sea);
        moveCritters(prey,hunters,sea);
    }

    // Predators: patrol, stalk the weakest grazer in sight, chase while stamina lasts, then feed or rest.
    void moveHunters(const std::vector<Seen>& prey,float sea) {
        const auto& b=behavior(bodyplan::Niche::predator);
        const bool ambush=b.tactic==behavior::Tactic::ambush;
        const float cruise=std::max(mps(b.cruiseMmS),.05f), sprint=std::max(mps(b.sprintMmS),cruise);
        const float sense=metres(b.senseMm), group=metres(b.groupMm);
        const float endurance=std::max(float(b.enduranceMs)*.001f,.5f), recover=std::max(float(b.restMs)*.001f,1.f);
        const float rate=float(b.turnMilliRadS)*.001f;
        float px=0, pz=0; I pack=0;
        world_.each<Hunter,Motion>([&](Entity,Hunter&,Motion& m) { px+=m.x; pz+=m.z; ++pack; });
        if (pack) { px/=float(pack); pz/=float(pack); }
        const I t=stats_.ticks;
        // Outside the predators' active hours (a diurnal herd's night is a crepuscular or nocturnal
        // hunter's day) the pack lies up at a den near the herd's meadow.
        const bool sleep=!awake(bodyplan::Niche::predator);
        const bool follow=migrating_ && offMap_ && huntersFollow_;
        world_.each<Hunter,Motion,Pose>([&](Entity,Hunter& k,Motion& m,Pose& p) {
            if (k.away) {
                if (follow) { m.speed=0; p.walking=false; return; }
                k.away=false;
            }
            if (follow && k.state==Hunt::patrol)
                for (const auto& q:patch_) if (dist2(q.first,q.second,m.x,m.z)<900.f) { k.away=true; k.resting=false; m.speed=0; p.walking=false; return; }
            k.resting=false;
            const Seen* target=nullptr;
            for (const auto& q:prey) if (q.id==k.target) target=&q;
            float goal=0;
            switch (k.state) {
                case Hunt::patrol: {
                    k.stamina=std::min(1.f,k.stamina+kDt/recover);
                    if (sleep) {
                        const auto [dx0,dz0]=patch_[std::size_t(k.index%2)];
                        const float a=kTau*unit(hash(0x64656eULL,std::uint64_t(k.index/2)));
                        float denX=std::clamp(dx0+18.f*std::cos(a)+float(k.index)*1.5f,-kArena+2.f,kArena-2.f);
                        float denZ=std::clamp(dz0+18.f*std::sin(a),-kArena+2.f,kArena-2.f);
                        if (heightAt(denX,denZ)<sea+.3f) { denX=dx0; denZ=dz0; }
                        const float d=std::sqrt(dist2(denX,denZ,m.x,m.z));
                        if (d>2.f) { m.heading=turn(m.heading,std::atan2(denZ-m.z,denX-m.x),rate); goal=cruise*.6f; }
                        else k.resting=true;
                        break;
                    }
                    // The weakest grazer in sight: distance, discounted for the young.
                    float best=1e30f;
                    for (const auto& q:prey) {
                        const float d=std::sqrt(dist2(q.x,q.z,m.x,m.z));
                        if (d>sense) continue;
                        const float score=d*(.4f+.6f*q.growth);
                        if (score<best) { best=score; k.target=q.id; }
                    }
                    if (best<1e29f) { k.state=ambush ? Hunt::chase : Hunt::stalk; if (ambush) ++stats_.chases; break; }
                    if (ambush) {
                        // Wait in cover at home; walk back to it when displaced.
                        const float d=std::sqrt(dist2(k.homeX,k.homeZ,m.x,m.z));
                        if (d>1.5f) { m.heading=turn(m.heading,std::atan2(k.homeZ-m.z,k.homeX-m.x),rate); goal=cruise; }
                        break;
                    }
                    // Roam between the meadows, keeping with the pack.
                    const auto h=hash(0x70617472ULL+std::uint64_t(k.index),std::uint64_t(t/90));
                    float want=m.heading+(unit(h)-.5f)*1.2f;
                    const auto [mx,mz]=patch_[std::size_t((t/900+k.index)%2)];
                    if (dist2(mx,mz,m.x,m.z)>900.f) want=std::atan2(mz-m.z,mx-m.x);
                    if (group>0 && pack>1 && dist2(px,pz,m.x,m.z)>group*group) want=std::atan2(pz-m.z,px-m.x);
                    m.heading=turn(m.heading,want,rate*.5f);
                    goal=cruise*.8f;
                    break;
                }
                case Hunt::stalk: {
                    if (!target) { k.state=Hunt::patrol; break; }
                    const float d=std::sqrt(dist2(target->x,target->z,m.x,m.z));
                    if (d>sense*1.5f) { k.state=Hunt::patrol; k.target=-1; break; }
                    m.heading=turn(m.heading,std::atan2(target->z-m.z,target->x-m.x),rate);
                    goal=cruise*.6f;   // slow approach, low to the ground
                    // Rush once close or once the prey has noticed.
                    if (d<sense*.45f || target->alarm>0) { k.state=Hunt::chase; ++stats_.chases; }
                    break;
                }
                case Hunt::chase: {
                    if (!target) { k.state=Hunt::rest; k.rest=recover; break; }
                    const float d=std::sqrt(dist2(target->x,target->z,m.x,m.z));
                    m.heading=turn(m.heading,std::atan2(target->z-m.z,target->x-m.x),rate*2.f);
                    k.stamina-=kDt/endurance;
                    goal=sprint;
                    if (d<1.2f) { ++stats_.catches; k.state=Hunt::feed; k.rest=recover*1.5f; k.target=-1; }
                    else if (k.stamina<=0 || d>sense*2.f) { k.stamina=std::max(k.stamina,0.f); k.state=Hunt::rest; k.rest=recover; k.target=-1; }
                    break;
                }
                case Hunt::feed: case Hunt::rest:
                    k.rest-=kDt;
                    k.stamina=std::min(1.f,k.stamina+kDt/recover);
                    if (k.rest<=0) k.state=Hunt::patrol;
                    break;
            }
            k.rest=std::max(k.rest,0.f);
            m.speed+=std::clamp(goal-m.speed,-4.f*kDt,4.f*kDt);
            stride(m,p,1.f,sea);
        });
    }

    // Grazers: graze or walk at their meadow, keep with the herd, keep personal distance, and flee
    // a hunter in sight; the alarm spreads through the herd.
    void moveHerd(const std::vector<Seen>& prey,const std::vector<std::array<float,2>>& hunters,float sea) {
        const auto& b=behavior(bodyplan::Niche::grazer);
        const float cruise=walkSpeed(), sprint=std::max(mps(b.sprintMmS),cruise*1.5f);
        const float sense=metres(b.senseMm), group=metres(b.groupMm), spacing=metres(b.spacingMm);
        const float endurance=std::max(float(b.enduranceMs)*.001f,.5f), recover=std::max(float(b.restMs)*.001f,1.f);
        const float rate=float(b.turnMilliRadS)*.001f;
        const I t=stats_.ticks;
        // Night (or noon heat) outside the grazers' active hours: the herd lies down in a huddle at
        // its meadow, and only a hunter close by wakes it.
        const bool sleep=!awake(bodyplan::Niche::grazer);
        // A huddle as wide as half the herd needs at its spacing.
        const float huddle=3.f+1.3f*std::max(spacing,.5f)*std::sqrt(float(std::max<I>(stats_.alive,1))*.5f);
        world_.each<Creature,Motion,Pose>([&](Entity,Creature& c,Motion& m,Pose& p) {
            if (c.away) {
                if (migrating_ && offMap_) { m.speed=0; p.walking=false; return; }
                c.away=false;   // the herd is back: walk home from the map edge
            }
            // Every two seconds an individual decides whether to graze (stand) or walk.
            const auto h=hash(std::uint64_t(c.id),std::uint64_t(t/60));
            float target=m.heading+(unit(hash(h,7))-.5f)*.8f*kDt;
            const auto [px,pz]=patch_[std::size_t(c.patch)];
            const float dx=px-m.x, dz=pz-m.z, dist=std::sqrt(dx*dx+dz*dz);
            // Off the map: at the edge the migrants leave the scene until the season turns.
            if (migrating_ && offMap_ && dist<10.f && c.alarm<=0) { c.away=true; c.resting=false; m.speed=0; p.walking=false; return; }
            const bool away=dist>(sleep ? huddle : 14.f);
            const bool walk=sleep ? away : unit(h)<.65f;
            if (away) target=turn(m.heading,std::atan2(dz,dx),rate);   // back to the ecosystem's patch
            // Herd: the centre of the neighbours in reach, and the nearest one.
            float cx=0, cz=0, near=1e30f, nx=0, nz=0, alarm=0, alarmHeading=0;
            I n=0;
            for (const auto& q:prey) {
                if (q.id==c.id) continue;
                const float d=dist2(q.x,q.z,m.x,m.z);
                if (d>group*group) continue;
                cx+=q.x; cz+=q.z; ++n;
                if (d<near) { near=d; nx=q.x; nz=q.z; }
                if (q.alarm>alarm) { alarm=q.alarm; alarmHeading=q.heading; }
            }
            if (!away && n) {
                cx/=float(n); cz/=float(n);
                if (dist2(cx,cz,m.x,m.z)>group*group*.25f) target=turn(m.heading,std::atan2(cz-m.z,cx-m.x),rate*.6f);
            }
            if (near<spacing*spacing) target=turn(m.heading,std::atan2(m.z-nz,m.x-nx),rate);
            // Danger: a hunter in sight, or a neighbour already running.
            float fleeFrom=-1, fx=0, fz=0;
            const float wake=sleep ? sense*.5f : sense;
            for (const auto& q:hunters) {
                const float d=dist2(q[0],q[1],m.x,m.z);
                if (d<wake*wake && (fleeFrom<0 || d<fleeFrom)) { fleeFrom=d; fx=q[0]; fz=q[1]; }
            }
            if (fleeFrom>=0) {
                c.alarm=3.f;
                target=turn(m.heading,std::atan2(m.z-fz,m.x-fx),rate*2.5f);
            } else if (alarm>c.alarm+.5f) {
                c.alarm=alarm-.5f;   // each hop of the alarm is half a second shorter, so it fades
                target=turn(m.heading,alarmHeading,rate*2.f);
            } else if (c.alarm>0) {
                target=turn(m.heading,m.heading,rate);
            }
            const bool flee=c.alarm>0;
            c.alarm=std::max(c.alarm-kDt,0.f);
            m.heading=std::remainder(target,kTau);
            const float legs=std::sqrt(c.legScale)*(.7f+.3f*c.growth);   // the young are slower
            float goal=walk ? cruise*legs*(.7f+.6f*unit(hash(h,9)))*(away ? (sleep ? .6f : 1.4f) : 1.f) : 0.f;
            c.resting=sleep && !flee && !away;
            if (flee) {
                goal=(c.stamina>0 ? sprint : cruise*1.5f)*legs;
                if (c.stamina>0) c.stamina=std::max(c.stamina-kDt/endurance,0.f);
            } else c.stamina=std::min(1.f,c.stamina+kDt/recover);
            m.speed+=std::clamp(goal-m.speed,-(flee ? 6.f : 2.f)*kDt,(flee ? 6.f : 2.f)*kDt);
            stride(m,p,c.scale*c.growth,sea);
            if (c.growth<1.f) c.growth=std::min(1.f,c.growth+.02f*kDt);   // growth of the young
        });
    }

    void moveCritters(const std::vector<Seen>& prey,const std::vector<std::array<float,2>>& hunters,float sea) {
        // Walkers anything small must get out of the way of.
        std::vector<std::array<float,2>> walkers=hunters;
        for (const auto& q:prey) walkers.push_back({q.x,q.z});
        // Flyers low over water (startle swimmers) and the flock centre.
        std::vector<std::array<float,2>> low;
        float fx=0, fz=0; I flock=0;
        world_.each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
            if (c.niche!=bodyplan::Niche::flyer || c.away) return;
            if (c.mode==Mode::cruise || c.mode==Mode::takeoff) { fx+=m.x; fz+=m.z; ++flock; }
            if (m.y-sea<metres(behavior(bodyplan::Niche::flyer).heightMm)*1.3f && c.mode!=Mode::perched) low.push_back({m.x,m.z});
        });
        if (flock) { fx/=float(flock); fz/=float(flock); }
        // Schoolmates: position and heading of every swimmer.
        std::vector<std::array<float,3>> school;
        world_.each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
            if (c.niche==bodyplan::Niche::swimmer) school.push_back({m.x,m.z,m.heading});
        });
        world_.each<Critter,Motion,Pose>([&](Entity,Critter& c,Motion& m,Pose& p) {
            switch (c.niche) {
                case bodyplan::Niche::flyer: fly(c,m,p,walkers,fx,fz,flock,sea); break;
                case bodyplan::Niche::swimmer: swim(c,m,p,low,school,sea); break;
                default: crawl(c,m,p,walkers,sea); break;
            }
        });
    }

    // Flyers: circle over the roost (soaring or flapping as the plan's flight allows), keep with the
    // flock, land for a while and take off again when a walker comes close.
    void fly(Critter& c,Motion& m,Pose& p,const std::vector<std::array<float,2>>& walkers,float fx,float fz,I flock,float sea) {
        const auto& b=behavior(bodyplan::Niche::flyer);
        const float cruise=std::max(mps(b.cruiseMmS),.5f), height=metres(b.heightMm), rate=float(b.turnMilliRadS)*.001f;
        const float beat=float(b.beatMilliHz)*.001f, group=metres(b.groupMm);
        const I t=stats_.ticks;
        const auto h=hash(0x77696e67ULL+std::uint64_t(c.index),std::uint64_t(t/45));
        // Migrating off the map: the flock leaves over the edge and comes back when the season turns.
        const bool leaving=flockMigrating_ && flockOffMap_;
        if (c.away) {
            if (leaving) { m.speed=0; p.walking=false; return; }
            c.away=false; c.mode=Mode::cruise;
        }
        if (leaving && c.mode==Mode::cruise && dist2(c.homeX,c.homeZ,m.x,m.z)<100.f) { c.away=true; m.speed=0; p.walking=false; return; }
        // Night (outside the flyers' hours): the flock comes down to roost and stays unless flushed.
        // Migrants on their way keep flying.
        const bool night=!awake(bodyplan::Niche::flyer) && !leaving;
        const float floor=std::max(heightAt(m.x,m.z),sea);
        float goalY=floor+canopy_+height*(.8f+.4f*unit(hash(std::uint64_t(c.index),5)));
        float goal=cruise;
        bool flap=unit(h)*1000.f>=float(b.glidePermille);
        c.timer-=kDt;
        switch (c.mode) {
            case Mode::cruise: {
                // Wide circles: a steady bank, the circle drifting with each individual's sense of turn.
                const float bank=(c.index%2 ? 1.f : -1.f)*rate*.35f;
                float want=m.heading+bank;
                if (dist2(c.homeX,c.homeZ,m.x,m.z)>35.f*35.f) want=std::atan2(c.homeZ-m.z,c.homeX-m.x);
                else if (flock>1 && dist2(fx,fz,m.x,m.z)>group*group) want=std::atan2(fz-m.z,fx-m.x);
                if (std::fabs(m.x)>kArena-8.f || std::fabs(m.z)>kArena-8.f) want=std::atan2(-m.z,-m.x);
                m.heading=turn(m.heading,want,rate);
                if (c.timer<=0 || night) {
                    // Pick a landing spot on dry, open ground: a meadow, clear of the crowns; at night the roost.
                    const auto s=hash(0x6c616e64ULL+std::uint64_t(c.index),std::uint64_t(t));
                    const auto [mx,mz]=night ? std::pair<float,float>{c.homeX,c.homeZ} : patch_[std::size_t(c.index%2)];
                    c.landX=mx+(unit(s)-.5f)*(night ? 12.f : 20.f); c.landZ=mz+(unit(hash(s,1))-.5f)*(night ? 12.f : 20.f);
                    if (heightAt(c.landX,c.landZ)>sea+.2f) c.mode=Mode::land;
                    else c.timer=3.f;
                }
                break;
            }
            case Mode::land: {
                const float d=std::sqrt(dist2(c.landX,c.landZ,m.x,m.z));
                m.heading=turn(m.heading,std::atan2(c.landZ-m.z,c.landX-m.x),rate*1.5f);
                goal=std::max(cruise*std::min(d/12.f,1.f),cruise*.35f);
                goalY=heightAt(m.x,m.z)+std::min(d*.5f,height+canopy_);
                flap=d<4.f || flap;
                if (d<.8f) {
                    c.mode=Mode::perched;
                    c.timer=5.f+10.f*unit(hash(h,2));
                    m.x=c.landX; m.z=c.landZ; m.y=heightAt(m.x,m.z); m.speed=0;
                }
                break;
            }
            case Mode::perched: {
                goal=0; flap=false;
                m.y=heightAt(m.x,m.z);
                const float shy=std::max(metres(b.senseMm)*.25f,4.f);
                bool flushed=false;
                for (const auto& q:walkers) flushed|=dist2(q[0],q[1],m.x,m.z)<shy*shy;
                if (flushed) ++stats_.flushes;
                if (flushed || (c.timer<=0 && !night)) { c.mode=Mode::takeoff; c.timer=25.f+35.f*unit(hash(h,3)); }
                break;
            }
            case Mode::takeoff:
                flap=true;
                if (m.y>=goalY-.5f) c.mode=Mode::cruise;
                break;
            default: c.mode=Mode::cruise; break;
        }
        m.speed+=std::clamp(goal-m.speed,-cruise*kDt,cruise*kDt);
        if (c.mode!=Mode::perched) {
            m.x=std::clamp(m.x+std::cos(m.heading)*m.speed*kDt,-kArena-10.f,kArena+10.f);
            m.z=std::clamp(m.z+std::sin(m.heading)*m.speed*kDt,-kArena-10.f,kArena+10.f);
            const float climb=cruise*(c.mode==Mode::takeoff ? .45f : .25f);
            m.y+=std::clamp(goalY-m.y,-climb*kDt,climb*kDt);
            m.y=std::max(m.y,heightAt(m.x,m.z));
        }
        // Wing: a flap cycle at the plan's beat frequency (faster on take-off), held level in a glide.
        p.walking=flap;
        if (flap) p.phase=std::fmod(p.phase+beat*(c.mode==Mode::takeoff ? 1.4f : 1.f)*kDt,1.f);
        c.wing=c.mode==Mode::perched ? -1.f : flap ? .65f*std::sin(kTau*p.phase) : .08f;
    }

    // Swimmers: school (align, close up, keep distance) at the plan's depth, turn away from the
    // shallows, scatter when a flyer passes low overhead.
    void swim(Critter& c,Motion& m,Pose& p,const std::vector<std::array<float,2>>& low,
              const std::vector<std::array<float,3>>& school,float sea) {
        const auto& b=behavior(bodyplan::Niche::swimmer);
        const float cruise=std::max(mps(b.cruiseMmS),.02f), sprint=std::max(mps(b.sprintMmS),cruise);
        const float group=metres(b.groupMm), spacing=metres(b.spacingMm), sense=metres(b.senseMm);
        const float rate=float(b.turnMilliRadS)*.001f, beat=float(b.beatMilliHz)*.001f;
        const float endurance=std::max(float(b.enduranceMs)*.001f,.5f);
        const I t=stats_.ticks;
        const auto h=hash(0x66696eULL+std::uint64_t(c.index),std::uint64_t(t/30));
        float want=m.heading+(unit(h)-.5f)*.6f;
        float sx=0, sz=0, ax=0, az=0, near=1e30f, nx=0, nz=0; I n=0;
        for (const auto& q:school) {
            const float d=dist2(q[0],q[1],m.x,m.z);
            if (d<1e-6f || d>group*group) continue;
            sx+=q[0]; sz+=q[1]; ax+=std::cos(q[2]); az+=std::sin(q[2]); ++n;
            if (d<near) { near=d; nx=q[0]; nz=q[1]; }
        }
        if (n) {
            sx/=float(n); sz/=float(n);
            // Mean heading of the school, pulled toward its centre.
            const float tx=ax/float(n)+(sx-m.x)/std::max(group,.1f), tz=az/float(n)+(sz-m.z)/std::max(group,.1f);
            want=std::atan2(tz,tx);
        } else if (dist2(c.homeX,c.homeZ,m.x,m.z)>100.f) want=std::atan2(c.homeZ-m.z,c.homeX-m.x);
        if (near<spacing*spacing) want=std::atan2(m.z-nz,m.x-nx);
        // A flyer low overhead scatters the school.
        if (c.mode!=Mode::flee) for (const auto& q:low) if (dist2(q[0],q[1],m.x,m.z)<sense*sense) {
            c.mode=Mode::flee; c.timer=endurance; ++stats_.scatters;
            c.landX=q[0]; c.landZ=q[1];
            break;
        }
        float goal=cruise*(.8f+.4f*unit(hash(h,1)));
        if (c.mode==Mode::flee) {
            want=std::atan2(m.z-c.landZ,m.x-c.landX);
            goal=sprint;
            c.timer-=kDt;
            if (c.timer<=0) c.mode=Mode::cruise;
        }
        // Look ahead: steer to the deeper side when the water gets shallow.
        const float look=std::max(cruise*1.5f,.6f);
        const auto depthAt=[&](float a) { return sea-floorAt(m.x+std::cos(a)*look,m.z+std::sin(a)*look); };
        if (depthAt(want)<.6f) {
            const float l=depthAt(m.heading+.9f), r=depthAt(m.heading-.9f);
            want=l>r ? m.heading+.9f : m.heading-.9f;
            if (std::max(l,r)<.6f) want=m.heading+kPi;
        }
        m.heading=turn(m.heading,want,rate*(c.mode==Mode::flee ? 3.f : 1.f));
        m.speed+=std::clamp(goal-m.speed,-sprint*kDt,sprint*kDt);
        const float nxp=m.x+std::cos(m.heading)*m.speed*kDt, nzp=m.z+std::sin(m.heading)*m.speed*kDt;
        const float floor=floorAt(nxp,nzp);
        if (sea-floor>=.3f && std::fabs(nxp)<=kSea && std::fabs(nzp)<=kSea) { m.x=nxp; m.z=nzp; }
        else { m.heading=std::remainder(m.heading+kPi*.5f,kTau); m.speed*=.5f; }
        const float goalY=std::clamp(sea-metres(b.heightMm),floorAt(m.x,m.z)+.15f,sea-.1f);
        m.y+=std::clamp(goalY-m.y,-.3f*kDt,.3f*kDt);
        m.y=std::clamp(m.y,floorAt(m.x,m.z)+.05f,sea-.05f);
        p.walking=true;
        p.phase=std::fmod(p.phase+beat*std::max(m.speed/cruise,.3f)*kDt,1.f);
    }

    // Crawlers: short runs and pauses around their spot under a tree; a hoof or paw nearby sends them
    // scurrying away at their sprint.
    void crawl(Critter& c,Motion& m,Pose& p,const std::vector<std::array<float,2>>& walkers,float sea) {
        const auto& b=behavior(bodyplan::Niche::crawler);
        const float cruise=std::max(mps(b.cruiseMmS),.001f), sprint=std::max(mps(b.sprintMmS),cruise);
        const float sense=std::max(metres(b.senseMm),.3f), rate=float(b.turnMilliRadS)*.001f;
        const float endurance=std::max(float(b.enduranceMs)*.001f,.3f), activity=float(b.activityPermille)/1000.f;
        const I t=stats_.ticks;
        const auto h=hash(0x6275ULL+std::uint64_t(c.index),std::uint64_t(t/15));
        c.timer-=kDt;
        float want=m.heading+(unit(h)-.5f)*1.6f, goal=0;
        // Outside their hours crawlers stay hidden and still; a walker close by still sends them off.
        if (!awake(bodyplan::Niche::crawler) && c.mode==Mode::cruise) { c.mode=Mode::pause; c.timer=2.f; }
        if (!awake(bodyplan::Niche::crawler) && c.mode==Mode::pause) c.timer=std::max(c.timer,1.f);
        if (c.mode!=Mode::flee) for (const auto& q:walkers) if (dist2(q[0],q[1],m.x,m.z)<sense*sense) {
            c.mode=Mode::flee; c.timer=endurance; c.landX=q[0]; c.landZ=q[1];
            break;
        }
        switch (c.mode) {
            case Mode::flee:
                want=std::atan2(m.z-c.landZ,m.x-c.landX); goal=sprint;
                if (c.timer<=0) { c.mode=Mode::pause; c.timer=1.f+2.f*unit(hash(h,2)); }
                break;
            case Mode::pause:
                if (c.timer<=0) { c.mode=Mode::cruise; c.timer=(1.f+2.f*unit(hash(h,3)))*activity+.3f; }
                break;
            default:
                if (dist2(c.homeX,c.homeZ,m.x,m.z)>16.f) want=std::atan2(c.homeZ-m.z,c.homeX-m.x);
                goal=cruise;
                // The cold keeps an ectotherm still for longer.
                if (c.timer<=0) { c.mode=Mode::pause; c.timer=(.5f+1.5f*unit(hash(h,4)))/std::max(activity,.15f); }
                break;
        }
        m.heading=turn(m.heading,want,rate);
        m.speed=goal;   // small bodies start and stop at once
        const float nx=std::clamp(m.x+std::cos(m.heading)*m.speed*kDt,-kArena,kArena);
        const float nz=std::clamp(m.z+std::sin(m.heading)*m.speed*kDt,-kArena,kArena);
        const float ny=heightAt(nx,nz);
        if (ny<sea+.02f) m.heading=std::remainder(m.heading+kPi,kTau);
        else { m.x=nx; m.z=nz; m.y=ny; }
        p.walking=m.speed>0;
        p.phase=std::fmod(p.phase+m.speed*kDt/std::max(p.stride*c.scale,1e-4f),1.f);
    }

    Spec spec_;
    std::array<behavior::Params,5> behave_;
    World world_;
    Entity ground_{}, population_{};
    std::array<std::pair<float,float>,2> patch_{};
    Stats stats_;
    float stride_=-1, hunterStride_=-1, speed_=-1;
    float canopy_=0;
    // Biomes (Landscape.h).
    std::unique_ptr<biome::Atlas> atlas_;
    landscape::Map map_;
    int homeBiome_=-1;
    std::vector<Flora> flora_;
    std::optional<biome::Migration> route_, flockRoute_;
    bool offMap_=false, flockOffMap_=false, huntersFollow_=false;
    std::array<std::pair<float,float>,2> home_{}, lean_{};
    std::pair<float,float> flockHome_{}, flockLean_{};
    bool migrating_=false, flockMigrating_=false;
    bool clocked_=false;
    I year_=0, day_=500;
};
} // namespace aiverse::genesis::scene
