#pragma once
// "Terraformer": a puzzle game on the GENESIS SDK. Each level asks for animals with given traits
// (six-legged grazers, a limbless predator, armoured herds...). The player tunes the planet's
// physics, presses Evolve, and GENESIS derives the fauna that planet would grow. Solve the level
// in as few Evolve presses as possible.
//
// It shows the core promise of the SDK: animals follow smoothly from every planet parameter, with no
// lookup by preset name. Renderer-free model; Terraformer.cpp draws it, tests/Terraformer.cpp solves
// every level. The plugin is reached only through its public API: `api` for compatibility, then
// `bodyplan` pinned to schema 1 (docs/api.md).
//
// Assumptions: six planet parameters are exposed (the rest stay at Earth values); goals test the
// fields of a `bodyplan` reply (cover, thermo, legPairs, lengthMm, description, viable).
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace aiverse::genesis::terraformer {
namespace json=plugins::json;

inline constexpr int kBodyplanSchema=1;

struct Param { const char* key; const char* label; int min, max, step, earth; };
inline constexpr std::array<Param,6> kParams{{
    {"gravityMilliG","Gravity, milli-g",200,4000,100,1000},
    {"temperatureC","Temperature, C",-20,50,1,15},
    {"oxygenPermille","Oxygen, permille",100,400,10,210},
    {"pressurePa","Pressure, Pa",30000,400000,5000,101325},
    {"lightPermille","Starlight, permille",200,2000,50,1000},
    {"radiationPermille","Radiation, permille",0,4000,100,1000},
}};

// One requirement on one niche's plan.
struct Goal {
    enum class Kind { Describes, Cover, Thermo, LegPairs, MinLengthMm, MaxLengthMm, Viable, Extinct };
    std::string niche;
    Kind kind;
    std::string text;   // Describes, Cover, Thermo
    int number=0;       // LegPairs, MinLengthMm, MaxLengthMm
    std::string label;  // for the player
};

struct Level {
    std::string name, brief;
    std::vector<Goal> goals;
    int par;            // Evolve presses a good solution needs
};

inline std::vector<Level> levels() {
    using K=Goal::Kind;
    return {
        {"Six legs","Heavy worlds need more legs. Make the grazers walk on six.",
         {{"grazer",K::LegPairs,"",3,"grazer has 3 leg pairs"}},1},
        {"Cold blood","Grow big cold-blooded grazers, at least 1.1 m long.",
         {{"grazer",K::Thermo,"ectotherm",0,"grazer is ectotherm"},{"grazer",K::MinLengthMm,"",1100,"grazer at least 1100 mm"}},1},
        {"Armoured herd","Six-legged grazers in armour plates.",
         {{"grazer",K::Cover,"plates",0,"grazer covered in plates"},{"grazer",K::LegPairs,"",3,"grazer has 3 leg pairs"}},2},
        {"Serpent","A predator with no legs at all.",
         {{"predator",K::Describes,"limbless",0,"predator is limbless"}},2},
        {"Gliders","Flyers that glide on skin membranes instead of wings.",
         {{"flyer",K::Describes,"gliding",0,"flyer glides on membranes"}},1},
        {"Giant birds","Flyers with a trunk at least 34 cm long.",
         {{"flyer",K::MinLengthMm,"",340,"flyer at least 340 mm"}},1},
        {"Dark sea","A warm world of a dim star: the grazers turn cold-blooded, and the sea holds animals with arms.",
         {{"grazer",K::Thermo,"ectotherm",0,"grazer is ectotherm"},{"swimmer",K::Describes,"arms",0,"swimmer has arms"}},1},
    };
}

struct Planet {
    std::array<int,kParams.size()> value{};
    Planet() { for (std::size_t i=0;i<kParams.size();++i) value[i]=kParams[i].earth; }
    std::string request() const {
        std::string r=R"({"schema":)"+std::to_string(kBodyplanSchema);
        for (std::size_t i=0;i<kParams.size();++i) r+=std::string(",\"")+kParams[i].key+"\":"+std::to_string(value[i]);
        return r+"}";
    }
    void set(std::size_t i,int v) {
        const auto& p=kParams[i];
        v=std::clamp(v,p.min,p.max);
        value[i]=p.min+(v-p.min)/p.step*p.step;
    }
};

struct Plan {
    std::string niche, description, cover, thermo;
    int legPairs=0, lengthMm=0;
    bool viable=false;
    std::array<float,3> color{.5f,.5f,.5f};
};

inline std::vector<Plan> readPlans(const std::string& reply) {
    std::vector<Plan> out;
    const auto r=json::parseOr(reply);
    for (const auto& p : r["plans"].arr) {
        Plan plan;
        plan.niche=p["niche"].str(); plan.description=p["description"].str();
        plan.cover=p["cover"].str(); plan.thermo=p["thermo"].str();
        plan.legPairs=int(p["legPairs"].i64()); plan.lengthMm=int(p["lengthMm"].i64());
        plan.viable=p["viable"].boolean();
        for (std::size_t i=0;i<3 && i<p["color"].arr.size();++i) plan.color[i]=float(p["color"].arr[i].num());
        out.push_back(plan);
    }
    return out;
}

inline bool met(const Goal& g,const std::vector<Plan>& plans) {
    using K=Goal::Kind;
    for (const auto& p : plans) {
        if (p.niche!=g.niche) continue;
        if (g.kind==K::Extinct) return !p.viable;
        if (!p.viable) return false;
        switch (g.kind) {
            case K::Describes: return p.description.find(g.text)!=std::string::npos;
            case K::Cover: return p.cover==g.text;
            case K::Thermo: return p.thermo==g.text;
            case K::LegPairs: return p.legPairs==g.number;
            case K::MinLengthMm: return p.lengthMm>=g.number;
            case K::MaxLengthMm: return p.lengthMm<=g.number;
            case K::Viable: return true;
            case K::Extinct: break;
        }
    }
    return false;
}

// Synchronous call through the host bridge.
inline plugins::Result call(const std::string& method,const std::string& args) {
    plugins::Result out;
    bool done=false;
    plugins::call("genesis",method,args,[&](const plugins::Result& r){ out=r; done=true; });
    for (int i=0;i<4 && !done;++i) plugins::pump();
    if (!done) out.error="no reply";
    return out;
}

// True when the plugin's `bodyplan` still reads as kBodyplanSchema (see docs/api.md).
inline bool compatible(const std::string& apiReply,std::string* why) {
    const auto r=json::parseOr(apiReply);
    for (const auto& m : r["methods"].arr) if (m["name"].str()=="bodyplan") {
        if (m["oldest"].i64()<=kBodyplanSchema && kBodyplanSchema<=m["schema"].i64()) return true;
        if (why) *why="GENESIS "+r["sdk"].str()+" bodyplan schema "+m["schema"].str()+" no longer reads as "+std::to_string(kBodyplanSchema);
        return false;
    }
    if (why) *why="the plugin has no bodyplan method";
    return false;
}

class Game {
public:
    explicit Game(int level=0) { start(level); }

    void start(int level) {
        all_=levels();
        level_=std::clamp(level,0,int(all_.size())-1);
        planet_=Planet{};
        presses_=0;
        evolve(false);
    }
    // Derive the fauna of the current planet. Counts as a move unless it is the opening look.
    bool evolve(bool counted=true) {
        const auto r=call("bodyplan",planet_.request());
        if (!r.ok) { error_=r.error; return false; }
        error_.clear();
        plans_=readPlans(r.data);
        if (counted) ++presses_;
        return true;
    }
    Planet& planet() { return planet_; }
    const std::vector<Plan>& plans() const { return plans_; }
    const Level& level() const { return all_[std::size_t(level_)]; }
    int levelIndex() const { return level_; }
    int levelCount() const { return int(all_.size()); }
    int presses() const { return presses_; }
    const std::string& error() const { return error_; }
    bool solved() const {
        return std::all_of(level().goals.begin(),level().goals.end(),[&](const Goal& g){ return met(g,plans_); });
    }
    // Three stars at par, two up to twice par, one after that.
    int stars() const { return !solved() ? 0 : presses_<=level().par ? 3 : presses_<=2*level().par ? 2 : 1; }

private:
    std::vector<Level> all_;
    int level_=0, presses_=0;
    Planet planet_;
    std::vector<Plan> plans_;
    std::string error_;
};

} // namespace aiverse::genesis::terraformer
