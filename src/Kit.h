// GENESIS game kit: the few steps every game repeats between a planet and animals on screen.
//
//   1. ask the plugin for a planet: `world` with your keys, a preset or a catalogue planet;
//   2. kit::read turns the reply into C++ plans (bodyplan::Plan, behaviour, plant layers);
//   3. kit::bakeAnimal / kit::bakePlant / kit::bakePlayer build a skinned GLB with its clips in about a second
//      (one smooth skin in the coat this planet gives it; plants as tubes with leaf clumps), ready for
//      render::loadModel. They touch no global state: bake the species in parallel on worker threads;
//      kit::populate, between 2 and 3, puts the generated animals of the planet (src/Wildlife.h) in place of
//      the five plans: herds, giants, hunters, beasts like the dinosaurs, flocks, fish. All the rest stays the same;
//   4. kit::species + kit::config start a living::World (src/Living.h): herds, flocks, hunters,
//      reactions to the player, LOD; kit::library maps behaviour to the GLB's clips (src/Animate.h).
//
// Renderer-free and engine-free apart from the plugin JSON reader, so a game, a server or a test can
// include it. The template game in templates/planet-game shows the whole loop with Renderer3D.
// Reply layout: `world` schema 29..30 (docs/api.md); read() refuses anything else with a reason.
#pragma once
#include "engine/platform/PluginJson.h"
#include "Animate.h"
#include "AtlasId.h"
#include "AtlasPick.h"
#include "Bake.h"
#include "Behavior.h"
#include "BodyPlan.h"
#include "Coat.h"
#include "Living.h"
#include "WildFlora.h"
#include "Wildlife.h"
#include <array>
#include <chrono>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace aiverse::genesis::kit {

using I = std::int64_t;
inline constexpr I kOldestSchema=29, kSchema=30;   // `world` layouts read() understands

// One animal species of the planet: its plan (anatomy, size, colours), how it behaves there and the
// morphospace/1 vector the body generator takes.
struct Animal {
    bodyplan::Plan plan;
    behavior::Params behavior;
    std::string vector;        // JSON object, input of bakeAnimal / src/Morph*.h
    std::string description;   // "fur quadruped, endotherm, endoskeleton, antlers"
    // From the planet's atlas (src/AtlasPick.h), empty without one: the stable species id on the atlas
    // tree ("a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-n", src/AtlasId.h: safe to keep
    // in saves), its shared mesh form (the GLB examples/atlas.py exports) and the biomes it lives in.
    // legacyId: the scheme-1 id of the same reply ("a17"), only to migrate old saves.
    std::string id, mesh, legacyId;
    std::vector<int> biomes;
    std::shared_ptr<const wildlife::Kind> made;   // a generated kind (populate()); empty: a body from `vector`
    const char* niche() const { return bodyplan::name(plan.niche); }
};

// One vegetation layer (canopy, shrub, ground, aquatic).
struct Plant {
    std::string layer, description, vector;
    std::string id, mesh, legacyId;   // atlas species (stable, AtlasId.h) and mesh form (empty without an atlas)
    std::vector<int> biomes;
    std::shared_ptr<const wildflora::Kind> made;   // a generated kind (flourish()): bakePlant grows its body
    I heightMm=0, crownMm=0, coverPermille=0;
    std::array<float,3> leafColor{.2f,.4f,.15f}, stemColor{.35f,.27f,.18f};   // linear RGB
};

struct Planet {
    std::string name;          // preset or catalogue id of the request
    std::string status;        // world status: living, barren, ...
    bool simulated=true;       // false: a real planet outside the world simulation, built from its plans
    I schema=0;
    bodyplan::Environment env;
    std::vector<Animal> animals;   // viable niches only, in reply order (with an atlas: the place's species, niche order)
    std::vector<Plant> plants;     // viable layers only, canopy first
    // With the planet's atlas (`world` key `atlas`, default for catalogue planets and exoplanet
    // requests): `animals` and `plants` are the atlas species of the place (one per niche and
    // layer, src/AtlasPick.h), and these lists hold every atlas species of the planet.
    bool atlas=false;
    int landBiome=-1, seaBiome=-1;          // atlas biome ids of the place
    std::vector<Animal> atlasAnimals;
    std::vector<Plant> atlasPlants;
    float gravity() const { return float(env.gravity_mg)*.001f; }   // in g
};

namespace detail {
inline I num(const plugins::json::Value& v,const char* key,I def) {
    const auto* f=v.find(key);
    return f ? f->i64(def) : def;
}
inline std::array<float,3> rgb(const plugins::json::Value& c,std::array<float,3> def) {
    if (c.arr.size()!=3) return def;
    return {float(c.arr[0].num()),float(c.arr[1].num()),float(c.arr[2].num())};
}
} // namespace detail

// One entry of `bodyPlans` as the C++ plan the living-world headers take.
inline bodyplan::Plan readPlan(const plugins::json::Value& v) {
    using namespace bodyplan;
    using detail::num;
    Plan p;
    p.niche=niche(v["niche"].str("grazer"));
    const auto* viable=v.find("viable");
    p.viable=!viable || viable->boolean(true);
    const std::string sk=v["skeleton"].str();
    p.skeleton=sk=="exo" ? Skeleton::exo : sk=="hydro" ? Skeleton::hydro : Skeleton::endo;
    p.thermo=v["thermo"].str()=="ectotherm" ? Thermo::ectotherm : Thermo::endotherm;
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
    const auto colour=[&](const char* key,std::array<I,3>& out) {
        const auto& a=v[key].arr;   // linear 0..1 in the reply, thousandths in the plan
        for (std::size_t k=0;k<3 && k<a.size();++k) out[k]=I(std::lround(a[k].num(.5)*1000));
    };
    colour("color",p.color); colour("accent",p.accent);
    p.sprawl=v["sprawl"].boolean(p.thermo==Thermo::ectotherm && p.niche!=Niche::swimmer && p.form!=Form::limbless);
    p.antennae=v["antennae"].boolean(p.skeleton==Skeleton::exo);
    p.beak=v["beak"].boolean(p.niche==Niche::flyer && p.skeleton==Skeleton::endo && p.form==Form::legged);
    p.forwardEyes=v["forwardEyes"].boolean(p.niche==Niche::predator);
    return p;
}

// The surface conditions of the reply's `planet` block.
inline bodyplan::Environment readEnvironment(const plugins::json::Value& planet) {
    using detail::num;
    bodyplan::Environment e;
    e.gravity_mg=num(planet,"gravityMilliG",1000); e.pressure_Pa=num(planet,"pressurePa",101325);
    e.oxygen_permille=num(planet,"oxygenPermille",210); e.temperature_C=num(planet,"temperatureC",15);
    e.light_permille=num(planet,"lightPermille",1000); e.red_permille=num(planet,"redPermille",500);
    e.radiation_permille=num(planet,"radiationPermille",1000); e.magnetic_permille=num(planet,"magneticPermille",1000);
    e.ocean_permille=num(planet,"oceanPermille",710); e.rain_mm=num(planet,"rainMm",900);
    e.locked=num(planet,"locked",0) ? 1 : 0;
    e.carbon_ppm=num(planet,"carbonDioxidePpm",e.carbon_ppm);
    e.edge_nm=num(planet,"photosynthesisEdgeNm",750);
    // In an atlas reply's `environment` only (Atlas.h); the `planet` block of a world has none of them.
    e.molar_mg=num(planet,"molarMg",e.molar_mg); e.day_hours=num(planet,"dayHours",e.day_hours); e.swing_C=num(planet,"swingC",e.swing_C);
    return e;
}

namespace detail {
inline Animal atlasAnimal(const plugins::json::Value& v,const bodyplan::Environment& env) {
    Animal a;
    a.plan=readPlan(v);
    a.behavior=behavior::derive(a.plan,env);
    if (const auto* vec=v.find("vector")) a.vector=plugins::json::dump(*vec);
    a.description=v["description"].str();
    a.id=v["id"].str(); a.mesh=v["mesh"].str(); a.legacyId=v["legacyId"].str();
    for (const auto& b:v["biomes"].arr) a.biomes.push_back(int(b.i64(-1)));
    return a;
}
inline Plant plant(const plugins::json::Value& v) {
    Plant p;
    p.layer=v["layer"].str(); p.description=v["description"].str();
    p.heightMm=num(v,"heightMm",0); p.crownMm=num(v,"crownMm",0);
    p.coverPermille=num(v,"coverPermille",0);
    p.leafColor=rgb(v["leafColor"],p.leafColor); p.stemColor=rgb(v["stemColor"],p.stemColor);
    if (const auto* vec=v.find("vector")) p.vector=plugins::json::dump(*vec);
    p.id=v["id"].str(); p.mesh=v["mesh"].str(); p.legacyId=v["legacyId"].str();
    for (const auto& b:v["biomes"].arr) p.biomes.push_back(int(b.i64(-1)));
    return p;
}
} // namespace detail

// Parse a `world` reply. False with a reason in `error` when it is not a world reply this kit reads.
// latitudeTenths: where the game stands (450 = 45 degrees north), which picks the atlas species;
// by default 45 degrees north, or the day side of a tidally locked planet (atlaspick::placeLatitude).
inline bool read(const std::string& reply,Planet& out,std::string* error=nullptr,I latitudeTenths=atlaspick::kAnyLatitude) {
    plugins::json::Value doc;
    std::string why;
    auto fail=[&](std::string m) { if (error) *error=std::move(m); return false; };
    if (!plugins::json::parse(reply,doc,&why) || !doc.isObject()) return fail("world reply: "+why);
    if (doc.find("error")) return fail("world: "+doc["error"].str());
    out=Planet{};
    out.schema=detail::num(doc,"schema",0);
    if (out.schema<kOldestSchema || out.schema>kSchema)
        return fail("world reply schema "+std::to_string(out.schema)+", this kit reads "+std::to_string(kOldestSchema)+".."+
                    std::to_string(kSchema)+": pin \"schema\" in the request");
    out.name=doc["preset"].str();
    out.status=doc["status"].str();
    out.simulated=!doc.find("simulated") || doc["simulated"].boolean(true);
    out.env=readEnvironment(doc["planet"]);
    if (const auto* atlas=atlaspick::atlasOf(doc)) {
        const auto pick=atlaspick::pick(*atlas,atlaspick::placeLatitude(latitudeTenths,out.env.locked!=0));
        out.landBiome=pick.land; out.seaBiome=pick.sea;
        for (const auto& v:(*atlas)["species"].arr) {
            if (v["kingdom"].str()=="animal") out.atlasAnimals.push_back(detail::atlasAnimal(v,out.env));
            else if (v["kingdom"].str()=="plant") out.atlasPlants.push_back(detail::plant(v));
        }
        // The atlas decides which life the planet has: the world reply's own plans are not used.
        out.atlas=true;
        for (const auto* v:pick.animals) if (v) out.animals.push_back(detail::atlasAnimal(*v,out.env));
        for (const auto* v:pick.plants) if (v) out.plants.push_back(detail::plant(*v));
        return true;
    }
    for (const auto& v:doc["bodyPlans"].arr) {
        Animal a;
        a.plan=readPlan(v);
        if (!a.plan.viable) continue;
        a.behavior=behavior::derive(a.plan,out.env);
        if (const auto* vec=v.find("vector")) a.vector=plugins::json::dump(*vec);
        a.description=v["description"].str();
        out.animals.push_back(std::move(a));
    }
    for (const auto& v:doc["plantPlans"].arr) {
        if (!v["viable"].boolean()) continue;
        out.plants.push_back(detail::plant(v));
    }
    return true;
}

// A species id a game saved (an atlas id, src/AtlasId.h), found again in this planet's atlas after
// the model or the plugin changed: index into atlasAnimals (kingdom 'a') or atlasPlants ('p'), -1 when
// the atlas has nothing close. match: exact, legacy (an old "a17" id of this same reply) or nearest
// (the species is now another body plan or lives mostly in another biome; same niche or layer).
struct Found { int index=-1; atlasid::Match match=atlasid::Match::none; bool plant=false; };
inline Found find(const Planet& p,const std::string& id) {
    Found f;
    const bool plant=!id.empty() && id[0]=='p';
    std::vector<std::string> ids, legacy;
    if (plant) for (const auto& x:p.atlasPlants) { ids.push_back(x.id); legacy.push_back(x.legacyId); }
    else for (const auto& x:p.atlasAnimals) { ids.push_back(x.id); legacy.push_back(x.legacyId); }
    const auto r=atlasid::resolve(id,ids,legacy);
    f.index=r.index; f.match=r.match; f.plant=plant;
    return f;
}

// ------------------------------------------------------------------------- generated animals

struct Population {
    std::uint64_t seed=0;      // another seed, other animals; 0: from the planet's numbers
    int most=14;               // kinds; each is a body to bake and to keep in memory
    float waterM=0;            // depth of the game's water; 0: no animals of the sea
    bool people=false;         // the people of the woods
};

// The Earth has its own animals, and generated ones would read as a claim about it.
inline bool isEarth(const bodyplan::Environment& e) {
    const auto near=[](I v,I want,I off) { return v>=want-off && v<=want+off; };
    return near(e.gravity_mg,1000,20) && near(e.pressure_Pa,101325,2000) && near(e.oxygen_permille,210,5) && near(e.temperature_C,15,2) &&
           near(e.light_permille,1000,20) && near(e.red_permille,500,20) && !e.locked;
}

// Every generated kind of the planet, whatever land it lives on (src/Wildlife.h), in the colours of its ground and leaves.
inline std::vector<wildlife::Kind> kinds(const Planet& p,const Population& o={}) {
    biome::Planet place;
    place.env=p.env;
    place.dayHours=std::max<I>(p.env.day_hours,1);
    creature::V leaf{.06,.1,.03};
    for (const auto& x:p.plants) if (x.layer=="ground" || x.layer=="canopy") leaf={double(x.leafColor[0]),double(x.leafColor[1]),double(x.leafColor[2])};
    wildlife::Options w;
    w.people=o.people; w.sea=o.waterM>0; w.waterM=o.waterM;
    return wildlife::kinds(wildlife::input(place,o.seed,{.18,.12,.08},{.3,.24,.16},leaf),w);
}

// Puts the generated kinds that live in this climate in place of planet.animals: some of every way of life, herds
// first. False, and nothing changes, where the model lets no land animal live. Takes about a second: call it on a
// worker thread. The same planet and seed give the same animals. A planet with an atlas keeps it
// (atlasAnimals), but these kinds are not in it and have no atlas id.
inline bool populate(Planet& p,const Population& o={}) {
    double cover=0;
    for (const auto& x:p.plants) if (x.layer!="aquatic" && x.layer!="shore") cover=std::max(cover,double(x.coverPermille)/1000);
    auto all=kinds(p,o);
    if (std::none_of(all.begin(),all.end(),[](const auto& k) { return k.land.has_value(); })) return false;
    // Those at home in this warmth and cover come first, then the nearest ones: no way of life is left empty.
    const double warm=double(p.env.temperature_C);
    const auto away=[&](const wildlife::Kind& k) {
        return std::max({0.,k.warmFrom-warm,warm-k.warmTo})+20*std::max({0.,k.coverFrom-cover,cover-k.coverTo});
    };
    const auto role=[](const wildlife::Kind& k) { return k.sea ? 1000+int(k.sea->shape.form) : int(k.land->way)*10+int(k.land->kin); };
    // Turns of the niches, out of ten places five grazers, two hunters, two flyers, one of the water.
    using Niche=bodyplan::Niche;
    static constexpr Niche turns[]{Niche::grazer,Niche::predator,Niche::grazer,Niche::flyer,Niche::swimmer,Niche::grazer,Niche::predator,Niche::grazer,Niche::flyer,Niche::grazer};
    std::vector<int> had;
    std::vector<char> taken(all.size(),0);
    std::vector<std::size_t> chosen;
    const std::size_t most=std::min<std::size_t>(all.size(),std::size_t(std::clamp(o.most,1,64)));
    for (std::size_t turn=0;chosen.size()<most;++turn) {
        int best=-1;
        double least=0;
        for (std::size_t i=0;i<all.size();++i) {
            if (taken[i] || all[i].plan.niche!=turns[turn%std::size(turns)]) continue;
            const double cost=away(all[i])+15.*double(std::count(had.begin(),had.end(),role(all[i])));
            if (best<0 || cost<least) { best=int(i); least=cost; }
        }
        if (best<0) continue;
        taken[std::size_t(best)]=1;
        had.push_back(role(all[std::size_t(best)]));
        chosen.push_back(std::size_t(best));
    }
    std::sort(chosen.begin(),chosen.end());
    p.animals.clear();
    for (const auto i:chosen) {
        Animal a;
        a.made=std::make_shared<const wildlife::Kind>(std::move(all[i]));
        const auto& k=*a.made;
        a.plan=k.plan;
        a.description=k.description;
        a.behavior=behavior::derive(a.plan,p.env);
        if (a.plan.niche==Niche::flyer || a.plan.niche==Niche::swimmer) {   // as fast as its wings and tail beat
            a.behavior.cruiseMmS=std::max<I>(wildlife::detail::mm(k.speed),20);
            a.behavior.sprintMmS=a.behavior.cruiseMmS*(k.land && k.land->genome.plan==creature::Plan::floater ? 3 : 5)/2;
            if (k.heightM>0) a.behavior.heightMm=wildlife::detail::mm(k.heightM);
        }
        p.animals.push_back(std::move(a));
    }
    return true;
}

// ------------------------------------------------------------------------- generated plants

struct Greenery {
    std::uint64_t seed=0;      // another seed, other plants; 0: from the planet's numbers
    int most=12;               // kinds; each is a body to bake and to keep in memory
};

// Every generated plant of the planet, whatever land it grows on (src/WildFlora.h).
inline std::vector<wildflora::Kind> plantKinds(const Planet& p,const Greenery& o={}) {
    biome::Planet place;
    place.env=p.env;
    place.dayHours=std::max<I>(p.env.day_hours,1);
    creature::V leaf{.06,.1,.03};
    for (const auto& x:p.plants) if (x.layer=="ground" || x.layer=="canopy") leaf={double(x.leafColor[0]),double(x.leafColor[1]),double(x.leafColor[2])};
    return wildflora::kinds(place,{.seed=o.seed},{.18,.12,.08},{.3,.24,.16},leaf);
}

// Puts the generated plants that live in this climate in place of planet.plants: several kinds of trees, shrubs and
// herbs instead of one a layer, and a layer "shore" at the edge of the water. A layer covers as much ground as before,
// its kinds share it. Plants in the water stay, and so do blades of grass, among which the herbs stand. False, and
// nothing changes, where nothing generated grows. Call it after populate(), which reads the plants of the reply.
inline bool flourish(Planet& p,const Greenery& o={}) {
    auto all=plantKinds(p,o);
    const double warm=double(p.env.temperature_C), rain=double(p.env.rain_mm);
    const auto away=[&](const wildflora::Kind& k) {
        return std::max({0.,k.warmFrom-warm,warm-k.warmTo})+20*std::max({0.,(k.rainFrom-rain)/std::max(rain,100.),(rain-k.rainTo)/std::max(rain,100.)});
    };
    std::vector<Plant> plants;
    static constexpr const char* layers[]{"canopy","shrub","ground","shore"};
    static constexpr int parts[]{5,3,3,1};
    for (int l=0;l<4;++l) {
        const std::string layer=layers[l];
        I cover=layer=="shore" ? 300 : 0;
        for (const auto& x:p.plants) if (x.layer==layer) cover+=x.coverPermille;
        if (!cover) continue;                                // the planet's numbers have no such layer
        std::vector<std::size_t> kinds;
        for (std::size_t i=0;i<all.size();++i) if (all[i].layer==layer) kinds.push_back(i);
        std::stable_sort(kinds.begin(),kinds.end(),[&](auto a,auto b) { return away(all[a])<away(all[b]); });
        std::size_t n=0;                                     // near its border a kind still grows; a wood has two trees at least
        while (n<kinds.size() && (n<(l ? 1u : 2u) || away(all[kinds[n]])<=4) && int(n)<std::max(1,(std::clamp(o.most,1,64)*parts[l]+6)/12)) ++n;
        for (const auto& x:p.plants)
            if (x.layer==layer && (!n || (layer=="ground" && x.description.find("blades")!=std::string::npos))) plants.push_back(x);
        const bool grass=n && !plants.empty() && plants.back().layer==layer;
        double sum=0;
        for (std::size_t i=0;i<n;++i) sum+=all[kinds[i]].share;
        for (std::size_t i=0;i<n;++i) {
            Plant x;
            x.made=std::make_shared<const wildflora::Kind>(std::move(all[kinds[i]]));
            const auto& k=*x.made;
            x.layer=layer; x.description=k.description;
            x.heightMm=wildlife::detail::mm(k.heightM); x.crownMm=wildlife::detail::mm(k.wideM);
            x.coverPermille=std::max<I>(1,I(std::lround(double(cover)*k.share/std::max(sum,1e-9)*(grass ? .3 : 1.))));
            x.leafColor={float(k.leaf.x),float(k.leaf.y),float(k.leaf.z)};
            x.stemColor={float(k.stem.x),float(k.stem.y),float(k.stem.z)};
            plants.push_back(std::move(x));
        }
    }
    if (std::none_of(plants.begin(),plants.end(),[](const auto& x) { return bool(x.made); })) return false;
    for (const auto& x:p.plants) if (x.layer=="aquatic") plants.push_back(x);
    p.plants=std::move(plants);
    return true;
}

// ------------------------------------------------------------------------------- living world

// One living::Species per entry of planet.animals (same index). densityPermille 1000 = default game density.
// Generated kinds share the ground of their way of life, by the size of their herds and the weight of a body.
inline std::vector<living::Species> species(const Planet& p,I densityPermille=1000) {
    std::vector<living::Species> out;
    const I season=p.env.locked ? 0 : 1000;
    std::array<I,5> weights{};
    const auto weight=[](const wildlife::Kind& k) {
        return I(std::lround(k.share*100))*(k.least+k.most)*1000/std::max<I>(living::massRoot4(k.plan.massMg),200);
    };
    for (const auto& a:p.animals) if (a.made) weights[std::size_t(a.plan.niche)]+=weight(*a.made);
    static constexpr I perKm2[]{1500,90,500,400,1200};      // of all kinds of a niche: grazer, predator, flyer, crawler, swimmer
    for (const auto& a:p.animals) {
        out.push_back(living::species(a.plan,a.behavior,densityPermille,p.env.gravity_mg,season));
        if (!a.made || !out.back().present) continue;
        auto& s=out.back();
        const auto niche=std::size_t(a.plan.niche);
        s.perKm2=std::clamp<I>(std::max<I>(perKm2[niche]*weight(*a.made)/std::max<I>(weights[niche],1),2)*densityPermille/1000,0,20000);
        s.groupMin=a.made->least; s.groupMax=a.made->most;
        s.social=social::derive(a.plan,a.behavior,season,s.yearDays,s.perKm2*2000/std::max<I>(s.groupMin+s.groupMax,1));
    }
    return out;
}

inline living::Config config(const Planet& p,living::Config c={}) {
    c.gravityMg=p.env.gravity_mg;
    c.productivityPermille=bodyplan::factors(p.env).productivity;
    return c;
}

// ------------------------------------------------------------------------------------- bodies

// A baked body: GLB bytes (skinned, UV-mapped, textured, with animation clips) and what a game needs
// to place and animate it. Morphospace frame: the body faces +Z, y up, metres.
struct Body {
    std::string glb;
    std::vector<std::string> clips;                       // Walk, Idle, Run, Flap, Swim, Sway, Fear, ...
    std::vector<std::pair<std::string,double>> gaits;     // gait ladder (name, m/s), Walk first
    float speed=0;    // walking speed, m/s
    float ground=0;   // y of the feet: subtract to stand the body on the ground
    float hip=0;      // hip height of the gait above the feet, m (0: no walking legs)
    float gravityG=1; // the planet it was baked for
    int faces=0;
    double ms=0;      // time to build
};

namespace detail {
inline Body body(scene::bake::Result&& r) {
    Body b;
    b.glb=std::move(r.glb); b.clips=std::move(r.clips); b.gaits=std::move(r.gaits);
    b.speed=float(r.speed); b.ground=float(r.ground); b.hip=r.walking ? float(r.hip) : 0.f; b.faces=r.faces; b.ms=r.meshMs+r.exportMs;
    return b;
}
} // namespace detail

// What a hunter sees behind an animal of this planet: soil from the rain, the reply's plants as
// foliage, snow below freezing (coat::backdrop without a biome).
inline coat::Backdrop backdrop(const Planet& p) {
    coat::Backdrop d;
    const auto& e=p.env;
    d.ground=coat::mix({170,120,80},{600,480,320},std::clamp<I>(1000-e.rain_mm*1000/1200,0,1000));
    d.snow=e.temperature_C<-1;
    if (d.snow) d.ground={880,900,920};
    I weight=0;
    coat::RGB sum{};
    for (const auto& x:p.plants) {
        if (x.layer=="aquatic") continue;
        const I w=std::max<I>(x.coverPermille,1);
        for (std::size_t k=0;k<3;++k) sum[k]+=I(x.leafColor[k]*1000.f+.5f)*w;
        weight+=w;
        if (x.layer=="canopy") d.canopyPermille+=x.coverPermille;   // a layer may have several kinds
        if (x.layer=="shrub") d.shrubPermille+=x.coverPermille;
        if (x.layer=="ground") d.groundPermille+=x.coverPermille;
    }
    d.foliage=weight ? coat::RGB{sum[0]/weight,sum[1]/weight,sum[2]/weight} : d.ground;
    if (d.snow) d.foliage=coat::mix(d.foliage,d.ground,700);
    d.water={20,80,150};
    d.lightPermille=std::clamp<I>(e.light_permille,50,5000);
    for (const auto& a:p.animals) d.predators|=a.plan.niche==bodyplan::Niche::predator;
    return d;
}

// The animal's coat here (src/Coat.h): colours that hide it on this ground, its pattern, hair or
// scales. `who` picks sex, age and genes; the same species with other genes wears another pattern.
inline coat::Coat coatOf(const Animal& a,const Planet& p,const coat::Individual& who={}) {
    return coat::derive(a.plan,backdrop(p),who,p.env.temperature_C*1000);
}

// How bakeAnimal builds a body.
struct Look {
    bool smooth=true;        // blended mesher (one skin); false: lofted tubes in a few tens of milliseconds
    bool coat=true;          // paint the coat of coatOf(who) and its hair, scale or feather texture
    bool face=true;          // mouth and blendshapes: Fear, Threat and Curious also move the face
    bool fur=false;          // hair shells and feather cards on top (MorphFur.h): about 10x the triangles, for close-ups
    coat::Individual who{};  // sex, age and genes of the coat
    int texture=512;         // side of a generated kind's pictures; the rest of the look is for the five plans
};

// An animal's body with every clip its behaviour picks from (gait ladder, swim and flight
// manoeuvres, Fear / Threat / Curious). Blended mesher (src/MorphBlend.h): one smooth skin with
// filleted joins, thin organs (feathers, fin rays, whiskers) as lofted shells; bake species at load
// or on a worker thread. A plan the blended mesher cannot finish falls back to the loft
// (src/MorphLoft.h, parts as overlapping tubes), a face or coat it cannot carry is left out;
// throws std::runtime_error when nothing can build it.
// A generated kind (populate()) comes from src/Wildlife.h in half a second, with a Run, moods and three coarser
// copies; it has no face shapes, and `seed` changes nothing in it.
inline Body bakeAnimal(const Animal& a,const Planet& p,std::uint32_t seed,const Look& look) {
    if (a.made) {
        const auto start=std::chrono::steady_clock::now();
        auto made=wildlife::body(*a.made,look.texture);
        Body b;
        b.glb=std::move(made.glb); b.clips=std::move(made.clips); b.gaits=std::move(made.gaits);
        b.speed=float(made.speed); b.hip=float(made.hip); b.faces=made.faces; b.gravityG=std::max(p.gravity(),.05f);
        b.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        return b;
    }
    scene::bake::Options o;
    o.seed=seed;
    o.gravity=std::max(p.gravity(),.05f);
    o.live=true;
    o.lods=true;
    std::optional<scene::bake::mo::CoatLook> coat;
    if (look.coat || look.fur) {
        plugins::json::Value v;
        if (plugins::json::parse(coat::json(coatOf(a,p,look.who)),v)) coat=scene::bake::mo::parseCoat(v);
    }
    std::string why;
    const auto attempt=[&](bool smooth,bool dressed)->std::optional<Body> {
        o.blend=o.anatomy=smooth;
        o.loft=!smooth;
        o.faces=dressed && look.face;
        o.fur=dressed && look.fur;
        o.coat=dressed ? coat : std::nullopt;
        try { return detail::body(scene::bake::bake(a.vector,o)); }
        catch (const std::exception& e) { why=e.what(); return std::nullopt; }
    };
    std::optional<Body> out;
    if (look.smooth) out=attempt(true,true);
    if (!out && look.smooth) out=attempt(true,false);
    if (!out) out=attempt(false,true);
    if (!out) out=attempt(false,false);
    if (!out) throw std::runtime_error(why);
    out->gravityG=float(o.gravity);
    return std::move(*out);
}
inline Body bakeAnimal(const Animal& a,const Planet& p,std::uint32_t seed=7,bool smooth=true) {
    Look look;
    look.smooth=smooth;
    return bakeAnimal(a,p,seed,look);
}

// A plant layer as tubes with a wind Sway clip. Static if `sway` is false. Leaves stay true to size;
// a branched woody plant whose leaves leave its crown bare also gets leaf clumps (src/MorphCrown.h),
// so a tree reads as a tree from a game camera.
inline Body bakePlant(const Plant& plant,std::uint32_t seed=7,bool sway=true) {
    if (plant.made) {
        const auto start=std::chrono::steady_clock::now();
        auto made=wildflora::body(*plant.made,512,int(seed%4));
        Body b;
        b.glb=std::move(made.glb); b.faces=made.faces;
        b.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        return b;
    }
    scene::bake::Options o;
    o.seed=seed;
    o.tubes=true;
    o.crown=true;
    o.lods=true;
    o.walk=false;
    o.motion=sway;
    o.skinned=sway;
    return detail::body(scene::bake::bake(plant.vector,o));
}

// A human player figure (src/MorphHumanoid.h) with hair, Walk, Run, Idle, Crouch and face clips, for
// this planet's gravity. Faces +Z like the animals; kit::library and kit::Animator drive it too.
inline Body bakePlayer(const Planet& p,const morph::HumanoidLook& figure={}) {
    scene::bake::Options o;
    o.gravity=std::max(p.gravity(),.05f);
    o.fur=true;
    auto out=detail::body(scene::bake::bakeHumanoid(figure,o));
    out.gravityG=float(o.gravity);
    return out;
}

// Behaviour -> clip choice (src/Animate.h) for a body: names and lengths of the loaded model's clips.
inline animate::Library library(const Body& b,const std::vector<std::string>& clipNames,const std::vector<float>& durations) {
    std::vector<std::pair<std::string,float>> g;
    for (const auto& [n,v]:b.gaits) g.push_back({n,float(v)});
    if (g.empty()) g.push_back({"Walk",b.speed});
    auto lib=animate::Library::from(clipNames,durations,g,std::max(b.speed,.05f));
    if (b.hip>0) lib.setActions(b.gravityG,b.hip,b.speed);
    return lib;
}

// Clip state of many animals between frames: each one's gait, crossfade, and the heading and height
// it had last frame, so turn and climb rates come from its motion. Call tick() once per frame and
// choose() for each animal drawn with a body. `yaw` is living::Instance::yaw.
class Animator {
public:
    void tick(float dt) {
        dt_=std::max(dt,0.f);
        if (++frame_%120==0)   // forget animals not drawn for two seconds
            for (auto it=tracks_.begin();it!=tracks_.end();) it=frame_-it->second.frame>120 ? tracks_.erase(it) : std::next(it);
    }
    animate::Sample choose(const animate::Library& lib,std::uint64_t id,float speed,float yaw,float y,animate::Medium medium,
                           animate::Mood mood,float cruise,animate::Action action=animate::Action::none,float actionT=0) {
        auto& t=tracks_[id];
        animate::Input a;
        a.dt=t.frame+1==frame_ || !t.seen ? dt_ : 0.f;
        a.speed=speed;
        if (t.seen && dt_>0) {
            float dy=yaw-t.yaw;
            while (dy>3.14159265f) dy-=6.2831853f;
            while (dy<-3.14159265f) dy+=6.2831853f;
            const float w=1.f-std::exp(-dt_/.2f);
            t.turn+=(-dy/dt_-t.turn)*w;
            t.climb+=((y-t.y)/dt_-t.climb)*w;
            a.turn=t.turn; a.climb=t.climb;
        }
        a.medium=medium; a.mood=mood; a.cruise=std::max(cruise,.05f);
        a.action=action; a.actionT=actionT;   // living::Instance::motion and motionT
        t.yaw=yaw; t.y=y; t.frame=frame_; t.seen=true;
        return animate::update(lib,t.state,a);
    }

private:
    struct Track { animate::State state; float yaw=0, y=0, turn=0, climb=0; std::uint64_t frame=0; bool seen=false; };
    std::unordered_map<std::uint64_t,Track> tracks_;
    std::uint64_t frame_=0;
    float dt_=1.f/60;
};

// Where an animal of this niche moves: swimmers in water, flyers in the air.
inline animate::Medium medium(const Animal& a,bool airborne) {
    if (a.plan.niche==bodyplan::Niche::swimmer) return animate::Medium::water;
    return airborne ? animate::Medium::air : animate::Medium::ground;
}

} // namespace aiverse::genesis::kit
