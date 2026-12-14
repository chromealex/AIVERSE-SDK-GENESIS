#pragma once
// The `exoplanet` method: catalogue values of a real planet in, its derived
// conditions (each with its provenance) and its life out. Model: Exoplanet.h,
// measured planets: ExoplanetCatalog.h, docs: docs/exoplanet.md.
#include "Biome.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include "PlantPlan.h"
#include "engine/platform/PluginJson.h"
#include <map>
#include <stdexcept>
#include <string>

namespace aiverse::genesis::exoplanet::reply {
using plugins::json::Value;

// A JSON decimal as a double, the same bits on every platform: integer mantissa
// (up to 18 digits) times an exact power of ten.
inline double decimal(const std::string& s) {
    std::size_t i=0;
    bool negative=false;
    if (i<s.size() && (s[i]=='-' || s[i]=='+')) negative=s[i++]=='-';
    long long mantissa=0;
    int digits=0, exponent=0;
    bool any=false;
    auto digit=[&](char c,bool fraction) {
        any=true;
        if (digits<18) { mantissa=mantissa*10+(c-'0'); if (mantissa) ++digits; if (fraction) --exponent; }
        else if (!fraction) ++exponent;
    };
    while (i<s.size() && s[i]>='0' && s[i]<='9') digit(s[i++],false);
    if (i<s.size() && s[i]=='.') { ++i; while (i<s.size() && s[i]>='0' && s[i]<='9') digit(s[i++],true); }
    if (i<s.size() && (s[i]=='e' || s[i]=='E')) {
        ++i;
        bool en=false;
        if (i<s.size() && (s[i]=='-' || s[i]=='+')) en=s[i++]=='-';
        int e=0;
        bool ed=false;
        while (i<s.size() && s[i]>='0' && s[i]<='9') { e=std::min(e*10+(s[i++]-'0'),400); ed=true; }
        if (!ed) any=false;
        exponent+=en ? -e : e;
    }
    if (!any || i!=s.size()) throw std::invalid_argument("Expected a number");
    double v=double(mantissa);
    while (exponent>22) { v*=1e22; exponent-=22; }
    while (exponent< -22) { v/=1e22; exponent+=22; }
    static constexpr double p10[23]={1e0,1e1,1e2,1e3,1e4,1e5,1e6,1e7,1e8,1e9,1e10,1e11,1e12,1e13,1e14,1e15,
                                     1e16,1e17,1e18,1e19,1e20,1e21,1e22};
    v=exponent>=0 ? v*p10[exponent] : v/p10[-exponent];
    return negative ? -v : v;
}

struct Options {
    bool evolve=true, biomes=true, future=true;
    evolution::Settings settings;
    std::vector<double> timeline;       // ages to show the planet at, Gyr
};

// Request keys: a catalogue id under "planet", then any measured value.
inline Input parse(const std::string& args,Options& o) {
    Value obj;
    if (args.size()>4096 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 4096 bytes");
    Input in;
    if (const auto* id=obj.find("planet")) {
        if (id->type!=Value::Type::String) throw std::invalid_argument("Expected planet as a catalogue id");
        const auto* e=find(id->str());
        if (!e) {
            std::string list;
            for (const auto& x : entries) list+=(list.empty() ? "" : ", ")+std::string(x.id);
            throw std::invalid_argument("Unknown planet "+id->str()+"; catalogue: "+list);
        }
        in=e->make();
    }
    const std::map<std::string,double Input::*> numbers{
        {"starTemperatureK",&Input::teffK},{"starLuminositySun",&Input::luminositySun},
        {"starRadiusSun",&Input::radiusSun},{"starMassSun",&Input::massSun},{"ageGyr",&Input::ageGyr},{"atAgeGyr",&Input::atAgeGyr},
        {"semiMajorAU",&Input::semiMajorAU},{"periodDays",&Input::periodDays},{"eccentricity",&Input::eccentricity},
        {"massEarth",&Input::massEarth},{"minimumMassEarth",&Input::minimumMassEarth},{"radiusEarth",&Input::radiusEarth},
        {"rotationHours",&Input::rotationHours},{"tiltDeg",&Input::tiltDeg},
        {"pressurePa",&Input::pressurePa},{"carbonDioxidePpm",&Input::carbonDioxidePpm},{"oxygenPpm",&Input::oxygenPpm},
        {"temperatureC",&Input::temperatureC},{"bondAlbedo",&Input::bondAlbedo},{"oceanPermille",&Input::oceanPermille},
        {"magneticPermille",&Input::magneticPermille},{"waterOceans",&Input::waterOceans},
        {"volatilesPermille",&Input::volatilesPermille},{"photosynthesisEdgeNm",&Input::photosynthesisEdgeNm}};
    // Sane physical ranges (inclusive), so a typo fails loudly.
    const std::map<std::string,std::pair<double,double>> ranges{
        {"starTemperatureK",{2000,50000}},{"starLuminositySun",{1e-6,1e6}},{"starRadiusSun",{0.05,100}},
        {"starMassSun",{0.07,100}},{"ageGyr",{0.01,14}},{"atAgeGyr",{0.01,20}},{"semiMajorAU",{0.001,1000}},{"periodDays",{0.05,1e7}},
        {"eccentricity",{0,0.95}},{"massEarth",{0.001,5000}},{"minimumMassEarth",{0.001,5000}},
        {"radiusEarth",{0.05,25}},{"rotationHours",{1,1e5}},{"tiltDeg",{0,180}},{"pressurePa",{0,2e7}},
        {"carbonDioxidePpm",{0,1e6}},{"oxygenPpm",{0,1e6}},{"temperatureC",{-273,1500}},{"bondAlbedo",{0,0.99}},
        {"oceanPermille",{0,1000}},{"magneticPermille",{0,5000}},{"waterOceans",{0,1e5}},
        {"volatilesPermille",{0,100000}},{"photosynthesisEdgeNm",{600,1100}}};
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter "+key);
        if (key=="planet") continue;
        if (key=="name") {
            if (v.type!=Value::Type::String || v.str().size()>80) throw std::invalid_argument("Expected name as a string up to 80 bytes");
            in.name=v.str();
        } else if (key=="atmosphere") {
            if (v.type!=Value::Type::String || (v.str()!="derived" && v.str()!="retained"))
                throw std::invalid_argument("Expected atmosphere derived or retained");
            in.retained=v.str()=="retained";
        } else if (key=="locked") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected locked true or false");
            in.locked=v.b ? 1 : 0;
        } else if (key=="evolve" || key=="biomes" || key=="future") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected "+key+" true or false");
            (key=="evolve" ? o.evolve : key=="biomes" ? o.biomes : o.future)=v.b;
        } else if (key=="timeline") {
            // true: a standard ladder of ages; or a list of ages in Gyr.
            if (v.type==Value::Type::Bool) {
                o.timeline.clear();
                if (v.b) o.timeline={0.5,1,1.5,2,3,4,4.57,5,6,8,10,12,14,16,18,20};
            } else if (v.type==Value::Type::Array && !v.arr.empty() && v.arr.size()<=24) {
                o.timeline.clear();
                for (const auto& x : v.arr) {
                    const double t=x.type==Value::Type::Number ? decimal(x.s) : -1;
                    if (!(t>=0.01 && t<=20)) throw std::invalid_argument("Expected timeline ages in 0.01..20 Gyr");
                    o.timeline.push_back(t);
                }
            } else throw std::invalid_argument("Expected timeline true, false or a list of 1..24 ages in Gyr");
        } else if (key=="seed" || key=="epochs") {
            if (v.type!=Value::Type::Number) throw std::invalid_argument("Expected integer "+key);
            const double n=decimal(v.s);
            if (n!=double((long long)n) || (key=="seed" ? (n<0 || n>4294967295.0) : (n<16 || n>16384)))
                throw std::invalid_argument(key=="seed" ? "Expected seed 0..4294967295" : "Expected epochs 16..16384");
            if (key=="seed") o.settings.seed=std::uint64_t(n); else o.settings.epochs=int(n);
        } else if (auto it=numbers.find(key); it!=numbers.end()) {
            if (v.type==Value::Type::Null) { in.*(it->second)=unknown; continue; }   // forget a catalogue value
            if (v.type!=Value::Type::Number) throw std::invalid_argument("Expected a number for "+key);
            const double x=decimal(v.s);
            const auto r=ranges.at(key);
            if (!(x>=r.first && x<=r.second))
                throw std::invalid_argument("Expected "+key+" in "+number(r.first)+".."+number(r.second));
            in.*(it->second)=x;
        } else throw std::invalid_argument("Unknown exoplanet key "+key);
    }
    if (!known(in.semiMajorAU) && !known(in.periodDays)) throw std::invalid_argument("An orbit needs semiMajorAU or periodDays");
    if (!known(in.teffK) && !(known(in.luminositySun) && known(in.radiusSun)))
        throw std::invalid_argument("A star needs starTemperatureK (or starLuminositySun with starRadiusSun)");
    if (!known(in.massEarth) && !known(in.minimumMassEarth) && !known(in.radiusEarth))
        throw std::invalid_argument("A planet needs massEarth, minimumMassEarth or radiusEarth");
    if (in.name.empty()) in.name="planet";
    return in;
}

inline Value microbes(const Planet& p) {
    // Pigment of mats under this star: absorbs where its light is (as for plants).
    const auto r=p.env.red_permille;
    std::string where=p.stage==Stage::subsurface ? (std::string(p.climate)=="frozen" ? "under the ice" : "in rock and brines below ground")
                                                 : "in water, wet ground and on sea floors";
    std::string energy=p.stage==Stage::subsurface ? "chemical energy (hydrogen, sulphur, iron)" :
                       "light, then chemistry where light fails";
    std::string colour=r>750 ? "near-black to deep purple mats (bacteriochlorophyll-like, infrared light)" :
                       r>600 ? "dark red-brown to purple mats" : "green-blue and brown mats";
    auto m=Value::object();
    m.set("where",Value::string(where)).set("energy",Value::string(energy))
     .set("look",Value::string(p.stage==Stage::subsurface ? "colourless single cells and biofilms" : colour));
    return m;
}

inline Value plants(const std::vector<plantplan::Plan>& v) {
    auto a=Value::array();
    for (const auto& p : v) {
        auto x=plugins::json::parseOr(plantplan::json(p));
        a.push(std::move(x));
    }
    return a;
}

inline Value animals(const std::vector<bodyplan::Plan>& v) {
    auto a=Value::array();
    for (const auto& p : v) {
        auto x=plugins::json::parseOr(bodyplan::json(p));
        x.set("description",Value::string(bodyplan::describe(p)));
        a.push(std::move(x));
    }
    return a;
}

inline biome::Planet biomePlanet(const Planet& p) {
    biome::Planet b;
    b.env=p.env;
    b.tiltTenths=bodyplan::I(std::llround(p.tiltTenths));
    b.dayHours=std::clamp<bodyplan::I>(bodyplan::I(std::llround(p.dayHours)),1,100000);
    b.orbitMilliAU=std::max<bodyplan::I>(bodyplan::I(std::llround(p.orbitMilliAU)),1);
    b.eccentricityPermille=bodyplan::I(std::llround(p.eccentricityPermille));
    return b;
}

// Biome kinds by surface share (the full atlas is the `biomes` method with `request`).
inline Value biomes(const Planet& p) {
    const auto at=biome::atlas(biomePlanet(p));
    std::map<std::string,bodyplan::I> share;
    for (const auto& b : at.biomes) share[biome::name(b.kind)]+=b.areaPpm;
    auto a=Value::array();
    for (const auto& [kind,ppm] : share) {
        auto x=Value::object();
        x.set("kind",Value::string(kind)).set("areaPpm",Value::number(int64_t(ppm)));
        a.push(std::move(x));
    }
    return a;
}

inline Value life(const Planet& p,const Options& o) {
    auto l=Value::object();
    l.set("stage",Value::string(name(p.stage)));
    if (p.stage==Stage::none) return l;
    l.set("microbes",microbes(p));
    if (p.stage<Stage::plants) return l;
    auto flora=plants(plantplan::flora(p.env));
    if (!p.landPlants) {
        auto sea=Value::array();
        for (const auto& x : flora.arr) if (x["layer"].str()=="aquatic") sea.push(x);
        flora=std::move(sea);
    }
    l.set("plants",std::move(flora));
    if (o.biomes) l.set("biomes",biomes(p));
    if (p.stage<Stage::animals) return l;
    const auto fauna=o.evolve ? evolution::fauna(p.env,o.settings) : bodyplan::fauna(p.env);
    l.set("animals",animals(fauna));
    return l;
}

inline Value verdictValue(const Planet& p) {
    auto verdict=Value::object();
    verdict.set("surface",Value::string(p.surface)).set("climate",Value::string(p.climate))
           .set("liquidWater",Value::boolean_(p.liquidWater))
           .set("habitablePermille",Value::number(int64_t(std::llround(p.habitablePermille))))
           .set("stage",Value::string(name(p.stage)));
    return verdict;
}

inline Value planetValue(const Planet& p,const Options& o) {
    auto derived=Value::object();
    for (const auto& q : p.quantities) {
        auto x=Value::object();
        x.set("value",Value::number(number(q.value))).set("source",Value::string(name(q.source)));
        if (*q.unit) x.set("unit",Value::string(q.unit));
        derived.set(q.key,std::move(x));
    }
    auto notes=Value::array();
    for (const auto& n : p.notes) notes.push(Value::string(n));
    auto verdict=verdictValue(p);
    auto why=Value::array();
    for (const auto& r : p.why) {
        auto sources=Value::array();
        for (const char* s : r.sources) sources.push(Value::string(s));
        auto x=Value::object();
        x.set("topic",Value::string(r.topic)).set("because",Value::string(r.text)).set("sources",std::move(sources));
        why.push(std::move(x));
    }
    const auto& b=p.biochemistry;
    auto bio=Value::object();
    bio.set("solvent",Value::string(b.solvent)).set("speculative",Value::boolean_(b.speculative))
       .set("chemistry",Value::string(b.chemistry)).set("pigmentPeakNm",Value::number(int64_t(std::llround(b.pigmentPeakNm))));
    if (*b.alternative) bio.set("alternativeSolvent",Value::string(b.alternative));
    if (b.paceEarth>0) bio.set("pacePermille",Value::number(int64_t(std::llround(1000*b.paceEarth))));
    if (*b.temperatureClass) bio.set("temperatureClass",Value::string(b.temperatureClass)).set("beltC",Value::number(number(b.beltC)));
    auto v=Value::object();
    v.set("name",Value::string(p.name)).set("derived",std::move(derived)).set("verdict",std::move(verdict))
     .set("biochemistry",std::move(bio)).set("why",std::move(why))
     .set("notes",std::move(notes)).set("request",plugins::json::parseOr(request(p)))
     .set("life",life(p,o));
    return v;
}

inline std::string reply(const std::string& args) {
    Options o;
    const auto in=parse(args,o);
    const auto p=derive(in);
    auto out=Value::object();
    out.set("schema",Value::number(int64_t(1))).set("experiment",Value::string("exoplanet"));
    auto main=planetValue(p,o);
    for (const auto& [k,v] : main.obj) out.set(k,v);
    // Plants but not yet animals: the same planet when its air has the oxygen
    // (older star, same light), so a game can show what is coming.
    if (o.future && p.stage==Stage::plants) {
        for (const auto& q : p.quantities) if (std::string(q.key)=="animalsFromAgeGyr" && q.value<=20) {
            auto later=in;
            later.atAgeGyr=std::min(20.0,q.value+0.5);
            const auto f=derive(later);
            auto x=planetValue(f,o);
            auto summary=Value::object();
            summary.set("ageGyr",Value::number(number(later.atAgeGyr)))
                   .set("verdict",x["verdict"]).set("request",x["request"]).set("life",x["life"]);
            out.set("future",std::move(summary));
        }
    }
    // The planet through time: the same star, orbit and body at each age (the
    // star brightens, the air and water evolve, life arrives or ends).
    if (!o.timeline.empty()) {
        auto steps=Value::array();
        auto quick=o;
        quick.biomes=false;
        for (double t : o.timeline) {
            auto at=in;
            at.atAgeGyr=t;
            const auto f=derive(at);
            const double lum=known(at.atAgeGyr) ? value(f,"luminosityAtAgeSun") : value(f,"starLuminositySun");
            if (t>value(f,"mainSequenceGyr") && !steps.arr.empty() && steps.arr.back()["verdict"]["climate"].str()=="giant-star") continue;
            auto x=Value::object();
            x.set("ageGyr",Value::number(number(t))).set("luminositySun",Value::number(number(lum)))
             .set("surfaceC",Value::number(number(value(f,"surfaceK")-273.15))).set("pressurePa",Value::number(number(value(f,"pressurePa"))))
             .set("oxygenPermille",Value::number(number(value(f,"oxygenPermille"))))
             .set("verdict",verdictValue(f)).set("life",life(f,quick));
            steps.push(std::move(x));
        }
        out.set("timeline",std::move(steps));
    }
    return plugins::json::dump(out);
}
} // namespace aiverse::genesis::exoplanet::reply
