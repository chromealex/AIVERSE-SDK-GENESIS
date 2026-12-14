#pragma once
// Designer controls for the `world` method: seed, style presets, creature
// constraints and a generation-time budget. Everything here is integer and
// deterministic; it never changes the simulation models, only the request
// (seeded planet variation, generation cap) and the art traits handed to the
// offline bakers. Recipes stay byte-identical to `biosphere` and `fauna`.
#include "Evolution.h"
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::design {
using plugins::json::Value;

enum class Role { Producer, Grazer, Predator };
inline const char* roleName(Role r) {
    return r==Role::Producer ? "producer" : r==Role::Grazer ? "grazer" : "predator";
}

struct Want {
    Role role=Role::Grazer;
    int count=1, legs=-1, scaryMin=0, scaryMax=1000, minSizeMm=0, maxSizeMm=0;
    std::string scary;
};

struct Brief {
    bool seeded=false;
    std::uint32_t seed=0;
    std::string style="natural";
    int budgetMs=0;  // 0: no budget
    bool listed=false;  // `creatures` given explicitly
    std::vector<Want> wants;
    std::set<std::string> pinned;  // planet keys named in the request
    // History controls (Studio timeline): evolution samples, rewind point, interventions.
    int timeline=0, atEpoch=-1;
    std::vector<evolution::Intervention> interventions;
};



constexpr int maxEntries=8, maxPerEntry=6, maxCreatures=12, maxRequestBytes=4096;
// Cost model for the time budget, measured on a 4-core cloud x86 build and
// rounded up: one simulated generation of both experiments, and one offline
// bake per creature (fauna measured ~1 s, tree with cached textures assumed 3 s).
constexpr int simMicrosPerGeneration=120, faunaBakeMs=1200, treeBakeMs=3000;

inline std::uint64_t mix(std::uint64_t x) {
    x+=0x9e3779b97f4a7c15ull;
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;
    x=(x^(x>>27))*0x94d049bb133111ebull;
    return x^(x>>31);
}
inline std::uint64_t hash(std::uint64_t seed,std::uint64_t a,std::uint64_t b=0,std::uint64_t c=0) {
    return mix(mix(mix(seed^0x47454e45ull)+a)+(b<<20)+c);
}
// Uniform integer offset in [-spread, spread].
inline int offset(std::uint64_t h,int spread) {
    return spread<=0 ? 0 : int(h%std::uint64_t(2*spread+1))-spread;
}
inline int scaled(int v,int permille) {
    const long long p=(long long)v*permille;
    return int((p+(p>=0 ? 500 : -500))/1000);
}

inline int integer(const Value& v,const char* key,long long lo,long long hi) {
    if (v.type!=Value::Type::Number || v.s.empty() || v.s.find_first_not_of("-0123456789")!=std::string::npos)
        throw std::invalid_argument(std::string("Expected integer ")+key);
    long long n=0;
    try { n=std::stoll(v.s); } catch (...) { throw std::invalid_argument(std::string("Expected integer ")+key); }
    if (n<lo || n>hi) throw std::invalid_argument(std::string("Out of range: ")+key);
    return int(n);
}

constexpr int evolutionEpochs=1024, maxInterventions=32;

// {"epoch":300,"act":"pin|mutate|move","niche":"grazer","to":"crawler","change":"legs+","cover":"scales"}
inline evolution::Intervention intervention(const Value& e) {
    using namespace evolution;
    if (!e.isObject()) throw std::invalid_argument("Expected intervention objects");
    Intervention x;
    bool act=false, niche=false, to=false, change=false, cover=false;
    for (const auto& [k,v] : e.obj) {
        if (e.find(k)!=&v) throw std::invalid_argument("Duplicate intervention parameter");
        const auto s=v.str();
        if (k=="epoch") x.epoch=integer(v,"epoch",1,evolutionEpochs);
        else if (k=="act") {
            act=true;
            if (v.type!=Value::Type::String || (s!="pin" && s!="mutate" && s!="move"))
                throw std::invalid_argument("Expected act pin, mutate or move");
            x.act=s=="pin" ? Act::pin : s=="mutate" ? Act::mutate : Act::move;
        } else if (k=="niche" || k=="to") {
            if (v.type!=Value::Type::String) throw std::invalid_argument("Expected "+k+" niche name");
            (k=="niche" ? x.niche : x.to)=bodyplan::niche(s);
            (k=="niche" ? niche : to)=true;
        } else if (k=="change") {
            change=true;
            int i=0;
            for (;i<6 && s!=changes[i];++i) {}
            if (v.type!=Value::Type::String || i==6)
                throw std::invalid_argument("Expected change legs+, legs-, wings, thermo, skeleton or cover");
            x.change=Change(i);
        } else if (k=="cover") {
            cover=true;
            int i=0;
            for (;i<7 && s!=bodyplan::name(bodyplan::Cover(i));++i) {}
            if (v.type!=Value::Type::String || i==7)
                throw std::invalid_argument("Expected cover fur, feathers, scales, skin, chitin, shell or plates");
            x.cover=bodyplan::Cover(i);
        } else throw std::invalid_argument("Unknown intervention parameter "+k);
    }
    if (!act || !niche) throw std::invalid_argument("Each intervention needs act and niche");
    if ((x.act==Act::move)!=to) throw std::invalid_argument("move needs to; only move takes it");
    if ((x.act==Act::mutate)!=change) throw std::invalid_argument("mutate needs change; only mutate takes it");
    if (cover!=(change && x.change==Change::cover)) throw std::invalid_argument("cover goes with change cover");
    if (x.act==Act::move && x.to==x.niche) throw std::invalid_argument("move needs another niche");
    return x;
}

struct Split { Brief brief; std::string planet; };

// Separate designer keys from planet keys; the planet part goes to read().
inline Split split(const std::string& args) {
    Value obj;
    if (args.size()>std::size_t(maxRequestBytes) || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 4096 bytes");
    Split out;
    auto& b=out.brief;
    auto rest=Value::object();
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="seed") {
            if (v.type!=Value::Type::Number || v.s.find_first_not_of("0123456789")!=std::string::npos ||
                v.s.empty() || v.s.size()>10 || std::stoull(v.s)>0xffffffffull)
                throw std::invalid_argument("Expected seed 0..4294967295");
            b.seeded=true; b.seed=std::uint32_t(std::stoull(v.s));
        } else if (key=="style") {
            b.style=v.str();
            if (v.type!=Value::Type::String ||
                (b.style!="natural" && b.style!="cute" && b.style!="majestic" && b.style!="alien"))
                throw std::invalid_argument("Expected style natural, cute, majestic or alien");
        } else if (key=="budgetMs") b.budgetMs=integer(v,"budgetMs",10,600000);
        else if (key=="timeline") b.timeline=integer(v,"timeline",0,256);
        else if (key=="atEpoch") b.atEpoch=integer(v,"atEpoch",0,evolutionEpochs);
        else if (key=="interventions") {
            if (!v.isArray() || v.arr.size()>std::size_t(maxInterventions))
                throw std::invalid_argument("Expected up to 32 interventions");
            for (const auto& e : v.arr) b.interventions.push_back(intervention(e));
        }
        else if (key=="creatures") {
            if (!v.isArray() || v.arr.empty() || v.arr.size()>std::size_t(maxEntries))
                throw std::invalid_argument("Expected 1 to 8 creature requests");
            b.listed=true;
            int total=0;
            for (const auto& e : v.arr) {
                if (!e.isObject()) throw std::invalid_argument("Expected creature request objects");
                Want w;
                bool role=false;
                for (const auto& [k,x] : e.obj) {
                    if (e.find(k)!=&x) throw std::invalid_argument("Duplicate creature parameter");
                    if (k=="role") {
                        role=true;
                        const auto s=x.str();
                        if (x.type!=Value::Type::String) throw std::invalid_argument("Expected role string");
                        if (s=="producer") w.role=Role::Producer;
                        else if (s=="grazer") w.role=Role::Grazer;
                        else if (s=="predator") w.role=Role::Predator;
                        else throw std::invalid_argument("Expected role producer, grazer or predator");
                    } else if (k=="count") w.count=integer(x,"count",1,maxPerEntry);
                    else if (k=="legs") w.legs=integer(x,"legs",0,12);
                    else if (k=="scary") {
                        w.scary=x.str();
                        if (x.type!=Value::Type::String) throw std::invalid_argument("Expected scary string");
                        if (w.scary=="low") w.scaryMax=300;
                        else if (w.scary=="medium") { w.scaryMin=301; w.scaryMax=600; }
                        else if (w.scary=="high") w.scaryMin=601;
                        else throw std::invalid_argument("Expected scary low, medium or high");
                    } else if (k=="minSizeMm") w.minSizeMm=integer(x,"minSizeMm",1,100000);
                    else if (k=="maxSizeMm") w.maxSizeMm=integer(x,"maxSizeMm",1,100000);
                    else throw std::invalid_argument("Unknown creature parameter "+k);
                }
                if (!role) throw std::invalid_argument("Each creature request needs a role");
                if (w.minSizeMm && w.maxSizeMm && w.minSizeMm>w.maxSizeMm)
                    throw std::invalid_argument("minSizeMm exceeds maxSizeMm");
                total+=w.count;
                b.wants.push_back(w);
            }
            if (total>maxCreatures) throw std::invalid_argument("At most 12 creatures per world");
        } else {
            b.pinned.insert(key);
            rest.set(key,v);
        }
    }
    if (!b.listed) b.wants={Want{Role::Producer},Want{Role::Grazer}};
    out.planet=plugins::json::dump(rest);
    return out;
}

// ---- Traits -------------------------------------------------------------
// A trait set is an ordered list of (key, value); Mm keys scale with size.
struct Trait { const char* key; int value; bool length; };
using Traits = std::vector<Trait>;

inline int& at(Traits& t,const char* key) {
    for (auto& x : t) if (std::string(x.key)==key) return x.value;
    throw std::logic_error("Missing trait");
}
inline int get(const Traits& t,const char* key) {
    for (const auto& x : t) if (std::string(x.key)==key) return x.value;
    throw std::logic_error("Missing trait");
}

inline Traits faunaTraits(const Value& anatomy) {
    Traits t;
    for (auto key : {"trunkMm","depthMm","widthMm","legMm","neckMm","headMm","limbPermille","earPermille",
                     "eyePermille","hornPermille","tailMm","webPermille","coatPermille"}) {
        const std::string k=key;
        t.push_back({key,int(anatomy[k].i64()),k.size()>2 && k.compare(k.size()-2,2,"Mm")==0});
    }
    return t;
}
inline Traits treeTraits(const Value& growth) {
    Traits t;
    for (auto key : {"leaderMm","radiusMm","branchCount","lateralMm","shootsPerTwig","leafMm","spreadingPermille"}) {
        const std::string k=key;
        t.push_back({key,int(growth[k].i64()),k.size()>2 && k.compare(k.size()-2,2,"Mm")==0});
    }
    return t;
}

// Predators share the grazer's quadruped plan: an art derivation, not a lineage.
inline void derivePredator(Traits& t) {
    for (auto [key,p] : std::initializer_list<std::pair<const char*,int>>{
             {"trunkMm",850},{"depthMm",900},{"widthMm",900},{"legMm",920},{"neckMm",550},{"headMm",1050},
             {"tailMm",1400},{"earPermille",800},{"eyePermille",950}})
        at(t,key)=scaled(at(t,key),p);
    at(t,"hornPermille")=0;
}

struct Factor { const char* key; int permille; };
inline std::vector<Factor> styleFactors(const std::string& style,bool tree) {
    if (tree) {
        if (style=="cute") return {{"leaderMm",800},{"radiusMm",1200},{"lateralMm",900},{"leafMm",1300}};
        if (style=="majestic") return {{"leaderMm",1200},{"radiusMm",1150},{"lateralMm",1100}};
        if (style=="alien") return {{"leafMm",1600},{"branchCount",1300},{"spreadingPermille",800},{"leaderMm",1100}};
        return {};
    }
    if (style=="cute") return {{"headMm",1250},{"eyePermille",1450},{"earPermille",1200},{"legMm",850},
                               {"neckMm",850},{"hornPermille",300},{"tailMm",900},{"trunkMm",900},{"depthMm",1050}};
    if (style=="majestic") return {{"trunkMm",1100},{"legMm",1100},{"neckMm",1150},{"hornPermille",1400},
                                   {"headMm",950},{"earPermille",900},{"tailMm",1100}};
    if (style=="alien") return {{"eyePermille",1600},{"earPermille",500},{"coatPermille",400},{"neckMm",1300},
                                {"legMm",1200},{"hornPermille",600}};
    return {};
}

// Keep art traits inside ranges the bakers were exercised with.
inline void clampTraits(Traits& t,bool tree) {
    auto clamp=[&](const char* k,int lo,int hi){ auto& v=at(t,k); v=std::clamp(v,lo,hi); };
    if (tree) {
        clamp("branchCount",3,40); clamp("shootsPerTwig",1,8); clamp("spreadingPermille",0,1000);
        clamp("radiusMm",5,4000); clamp("leafMm",5,2000);
        return;
    }
    clamp("hornPermille",0,1000); clamp("eyePermille",500,1800); clamp("earPermille",300,1600);
    clamp("webPermille",0,1000); clamp("coatPermille",0,1000); clamp("limbPermille",400,2000);
}

inline int sizeMm(const Traits& t,bool tree) {
    if (tree) return get(t,"leaderMm");
    return std::max(get(t,"trunkMm")+get(t,"headMm"),get(t,"legMm")+get(t,"depthMm"));
}
inline void scaleLengths(Traits& t,int permille) {
    for (auto& x : t) if (x.length) x.value=std::max(1,scaled(x.value,permille));
}

// Art-facing threat score, 0..1000. Higher with horns, size, small eyes and a predator diet.
inline int scary(const Traits& t,Role role) {
    if (role==Role::Producer) return 0;
    int s=role==Role::Predator ? 350 : 150;
    s+=get(t,"hornPermille")/4;
    s+=std::clamp((sizeMm(t,false)-600)/6,0,250);
    s+=std::clamp((1000-get(t,"eyePermille"))/4,-150,150);
    s+=std::clamp((get(t,"headMm")*1000/std::max(1,get(t,"trunkMm"))-420)/4,-60,60);
    return std::clamp(s,0,1000);
}

inline std::string speciesName(std::uint64_t h) {
    static const char* syl[]={"ka","ru","mo","li","ta","ven","sor","el","dra","zu","pi","no","sha","vek","lo","mir"};
    std::string n;
    const int parts=2+int(h%2);
    for (int i=0;i<parts;++i) n+=syl[(h>>(4+4*i))&15];
    n[0]=char(n[0]-'a'+'A');
    return n;
}

inline Value traitsValue(const Traits& t) {
    auto v=Value::object();
    for (const auto& x : t) v.set(x.key,Value::number(x.value));
    return v;
}

struct Look { int r=0,g=0,b=0,permille=0; };
inline Look styleLook(const std::string& style) {
    if (style=="cute") return {236,180,120,300};
    if (style=="majestic") return {120,90,60,200};
    if (style=="alien") return {96,64,160,550};
    return {};
}

} // namespace aiverse::genesis::design
