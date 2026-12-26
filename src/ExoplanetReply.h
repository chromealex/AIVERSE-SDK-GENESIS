#pragma once
// The `exoplanet` method: catalogue values of a real planet in, its derived
// conditions (each with its provenance) and its life out. Model: Exoplanet.h,
// measured planets: ExoplanetCatalog.h, docs: docs/exoplanet.md.
#include "Biome.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "Exoplanet.h"
#include "ExoplanetBiosphere.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetForecast.h"
#include "ExoplanetLifeless.h"
#include "ExoplanetMinds.h"
#include "ExoplanetOdds.h"
#include "ExoplanetSources.h"
#include "ExoplanetUncertainty.h"
#include "ExoplanetWater.h"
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
    bool evolve=true, biomes=true, future=true, levers=false;
    std::string catalogue;              // the catalogue id the request started from
    evolution::Settings settings;
    std::vector<double> timeline;       // ages to show the planet at, Gyr
    int uncertainty=0;                  // samples of the catalogue errors (0: off)
    bool biosphere=false, biosphereCurves=false;   // probabilistic timelines (ExoplanetBiosphere.h)
    bool lifeless=false, lifelessProfiles=false;    // the lifeless twin (ExoplanetLifeless.h)
    bool spectrum=false, spectrumBands=false;       // transit spectra and JWST transits (ExoplanetForecast.h)
    long long biosphereDraw=-1;         // seed of one sampled history (-1: none)
    int odds=0;                         // samples for the odds of life (ExoplanetOdds.h; 0: off)
    bool altered=false;                 // the request changes the catalogue planet
    // Life is a fact on one planet: today's Earth as catalogued.
    bool observed() const { return catalogue=="earth" && !altered; }
    bool water=false;                   // is there water: density, day-side heat, starspots (ExoplanetWater.h)
    bool organisms=false;               // measured limits of Earth's organisms against the planet (ExoplanetOrganisms.h)
    bool minds=false;                   // thinking species: odds, habitat, technology ceiling (ExoplanetMinds.h)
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
        o.catalogue=e->id;
    }
    const std::map<std::string,double Input::*> numbers{
        {"starTemperatureK",&Input::teffK},{"starLuminositySun",&Input::luminositySun},
        {"starRadiusSun",&Input::radiusSun},{"starMassSun",&Input::massSun},{"ageGyr",&Input::ageGyr},{"atAgeGyr",&Input::atAgeGyr},
        {"semiMajorAU",&Input::semiMajorAU},{"periodDays",&Input::periodDays},{"eccentricity",&Input::eccentricity},
        {"massEarth",&Input::massEarth},{"minimumMassEarth",&Input::minimumMassEarth},{"radiusEarth",&Input::radiusEarth},
        {"rotationHours",&Input::rotationHours},{"tiltDeg",&Input::tiltDeg},
        {"pressurePa",&Input::pressurePa},{"carbonDioxidePpm",&Input::carbonDioxidePpm},{"hydrogenPpm",&Input::hydrogenPpm},{"methanePpm",&Input::methanePpm},{"oxygenPpm",&Input::oxygenPpm},
        {"temperatureC",&Input::temperatureC},{"bondAlbedo",&Input::bondAlbedo},{"surfaceAlbedo",&Input::surfaceAlbedo},{"oceanPermille",&Input::oceanPermille},
        {"magneticPermille",&Input::magneticPermille},{"waterOceans",&Input::waterOceans},
        {"waterVapourPpm",&Input::waterVapourPpm},{"acidClouds",&Input::acidClouds},{"hazeAbsorbedShare",&Input::hazeAbsorbedShare},
        {"volatilesPermille",&Input::volatilesPermille},{"photosynthesisEdgeNm",&Input::photosynthesisEdgeNm},{"distancePc",&Input::distancePc},
        {"cloudCover",&Input::cloudCover},{"volcanismEarth",&Input::volcanism},{"starMetallicity",&Input::starMetals}};
    // Sane physical ranges (inclusive), so a typo fails loudly.
    const std::map<std::string,std::pair<double,double>> ranges{
        {"starTemperatureK",{2000,50000}},{"starLuminositySun",{1e-6,1e6}},{"starRadiusSun",{0.05,100}},
        {"starMassSun",{0.07,100}},{"ageGyr",{0.01,14}},{"atAgeGyr",{0.01,20}},{"semiMajorAU",{0.001,1000}},{"periodDays",{0.05,1e7}},
        {"eccentricity",{0,0.95}},{"massEarth",{0.001,5000}},{"minimumMassEarth",{0.001,5000}},
        {"radiusEarth",{0.05,25}},{"rotationHours",{1,1e5}},{"tiltDeg",{0,180}},{"pressurePa",{0,2e7}},
        {"carbonDioxidePpm",{0,1e6}},{"hydrogenPpm",{0,1e6}},{"methanePpm",{0,1e6}},{"oxygenPpm",{0,1e6}},{"temperatureC",{-273,1500}},{"bondAlbedo",{0,0.99}},{"surfaceAlbedo",{0,0.99}},
        {"oceanPermille",{0,1000}},{"magneticPermille",{0,5000}},{"waterOceans",{0,1e5}},
        {"waterVapourPpm",{0,1e5}},{"acidClouds",{0,1}},{"hazeAbsorbedShare",{0,1}},
        {"volatilesPermille",{0,100000}},{"photosynthesisEdgeNm",{600,1100}},{"distancePc",{0.5,1e4}},
        {"cloudCover",{0,1}},{"volcanismEarth",{0,100}},{"starMetallicity",{-2.5,0.7}}};
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter "+key);
        if (key=="planet") continue;
        if (numbers.count(key) || key=="companions" || key=="host" || key=="atmosphere" || key=="hycean" || key=="locked" || key=="youngWaterLoss" || key=="inventoryNow") o.altered=true;
        if (key=="name") {
            if (v.type!=Value::Type::String || v.str().size()>80) throw std::invalid_argument("Expected name as a string up to 80 bytes");
            in.name=v.str();
        } else if (key=="atmosphere") {
            if (v.type!=Value::Type::String || (v.str()!="derived" && v.str()!="retained"))
                throw std::invalid_argument("Expected atmosphere derived or retained");
            in.retained=v.str()=="retained";
        } else if (key=="companions" || key=="host") {
            // Another star: {"starMassSun", "starTemperatureK", "starLuminositySun", "starRadiusSun", "semiMajorAU" or "periodDays", "eccentricity"}.
            // The planet a moon circles: {"massEarth", "radiusEarth", "distanceKm" or "periodDays", "eccentricity", "bondAlbedo", "internalWm2", "retrograde"}.
            auto fill=[&](const Value& x,auto& to,const auto& fields) {
                if (!x.isObject()) throw std::invalid_argument("Expected "+key+" as an object");
                for (const auto& [k,y] : x.obj) {
                    if (x.find(k)!=&y) throw std::invalid_argument("Duplicate parameter "+key+"."+k);
                    bool found=false;
                    for (const auto& f : fields) if (k==f.key) {
                        found=true;
                        if (y.type!=Value::Type::Number) throw std::invalid_argument("Expected a number for "+key+"."+k);
                        const double n=decimal(y.s);
                        if (!(n>=f.lo && n<=f.hi)) throw std::invalid_argument("Expected "+key+"."+k+" in "+number(f.lo)+".."+number(f.hi));
                        to.*(f.to)=n;
                    }
                    if (!found) throw std::invalid_argument("Unknown "+key+" key "+k);
                }
            };
            if (key=="companions") {
                struct Field { const char* key; double Companion::* to; double lo, hi; };
                static const Field fields[]={{"starMassSun",&Companion::massSun,0.07,100},{"starTemperatureK",&Companion::teffK,2000,50000},
                    {"starLuminositySun",&Companion::luminositySun,1e-6,1e6},{"starRadiusSun",&Companion::radiusSun,0.005,100},
                    {"semiMajorAU",&Companion::semiMajorAU,0.001,1e5},{"periodDays",&Companion::periodDays,0.05,1e10},{"eccentricity",&Companion::eccentricity,0,0.95}};
                if (v.type!=Value::Type::Array || v.arr.size()>4) throw std::invalid_argument("Expected companions as a list of up to 4 stars");
                in.companions.clear();
                for (const auto& x : v.arr) {
                    Companion c;
                    fill(x,c,fields);
                    if (known(c.semiMajorAU)==known(c.periodDays)) throw std::invalid_argument("A companion star needs semiMajorAU or periodDays, one of them");
                    if (!known(c.massSun) && !known(c.luminositySun) && !(known(c.teffK) && known(c.radiusSun)))
                        throw std::invalid_argument("A companion star needs starMassSun, starLuminositySun, or starTemperatureK with starRadiusSun");
                    in.companions.push_back(c);
                }
            } else {
                struct Field { const char* key; double Host::* to; double lo, hi; };
                static const Field fields[]={{"massEarth",&Host::massEarth,0.001,25000},{"radiusEarth",&Host::radiusEarth,0.05,25},
                    {"distanceKm",&Host::distanceKm,100,1e9},{"periodDays",&Host::periodDays,0.01,1e5},{"eccentricity",&Host::eccentricity,0,0.95},
                    {"bondAlbedo",&Host::bondAlbedo,0,0.99},{"internalWm2",&Host::internalWm2,0,1e6}};
                Host h;
                Value plain=v;
                if (plain.isObject()) if (const auto* back=v.find("retrograde")) {
                    if (back->type!=Value::Type::Bool) throw std::invalid_argument("Expected host.retrograde true or false");
                    h.retrograde=back->b;
                    plain=Value::object();
                    for (const auto& [k,y] : v.obj) if (k!="retrograde") plain.set(k,y);
                }
                fill(plain,h,fields);
                if (!known(h.massEarth)) throw std::invalid_argument("The planet of a moon needs massEarth");
                if (known(h.distanceKm)==known(h.periodDays)) throw std::invalid_argument("A moon needs distanceKm or periodDays, one of them");
                in.host={h};
            }
        } else if (key=="hycean") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected hycean true or false");
            in.hycean=v.b;
        } else if (key=="youngWaterLoss") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected youngWaterLoss true or false");
            in.youngWaterLoss=v.b;
        } else if (key=="inventoryNow") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected inventoryNow true or false");
            in.inventoryNow=v.b;
        } else if (key=="locked") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected locked true or false");
            in.locked=v.b ? 1 : 0;
        } else if (key=="evolve" || key=="biomes" || key=="future" || key=="levers") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected "+key+" true or false");
            (key=="evolve" ? o.evolve : key=="biomes" ? o.biomes : key=="future" ? o.future : o.levers)=v.b;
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
            // A new value: the catalogue's error no longer applies, unless the request gives one.
            if (const auto* er=obj.find("errors"); !(er && er->isObject() && er->find(key))) in.errors.erase(key);
        } else if (key=="uncertainty") {
            // true: 256 samples; or a number of samples.
            if (v.type==Value::Type::Bool) o.uncertainty=v.b ? 256 : 0;
            else if (v.type==Value::Type::Number) {
                const double n=decimal(v.s);
                if (n!=double((long long)n) || n<16 || n>4096) throw std::invalid_argument("Expected uncertainty true, false or 16..4096 samples");
                o.uncertainty=int(n);
            } else throw std::invalid_argument("Expected uncertainty true, false or 16..4096 samples");
        } else if (key=="biosphere") {
            // true: when life would reach each stage, as probabilities; or
            // {"curves": true, "draw": seed} for the curves by age and one sampled history.
            if (v.type==Value::Type::Bool) o.biosphere=v.b;
            else if (v.isObject()) {
                o.biosphere=true;
                for (const auto& [k,x] : v.obj) {
                    if (k=="curves" && x.type==Value::Type::Bool) o.biosphereCurves=x.b;
                    else if (k=="draw" && x.type==Value::Type::Number) {
                        const double n=decimal(x.s);
                        if (n!=double((long long)n) || n<0 || n>4294967295.0) throw std::invalid_argument("Expected biosphere draw 0..4294967295");
                        o.biosphereDraw=(long long)n;
                    } else throw std::invalid_argument("Expected biosphere {curves: bool, draw: seed}");
                }
            } else throw std::invalid_argument("Expected biosphere true, false or {curves, draw}");
        } else if (key=="odds") {
            // true: the default samples; or a number of samples.
            if (v.type==Value::Type::Bool) o.odds=v.b ? odds::defaultSamples : 0;
            else if (v.type==Value::Type::Number) {
                const double n=decimal(v.s);
                if (n!=double((long long)n) || n<16 || n>256) throw std::invalid_argument("Expected odds true, false or 16..256 samples");
                o.odds=int(n);
            } else throw std::invalid_argument("Expected odds true, false or 16..256 samples");
        } else if (key=="lifeless") {
            // true: the same planet had life never started, and which gases tell them apart;
            // {"profiles": true} adds the gases by height (for spectra).
            if (v.type==Value::Type::Bool) o.lifeless=v.b;
            else if (v.isObject()) {
                o.lifeless=true;
                for (const auto& [k,x] : v.obj) {
                    if (k=="profiles" && x.type==Value::Type::Bool) o.lifelessProfiles=x.b;
                    else throw std::invalid_argument("Expected lifeless {profiles: bool}");
                }
            } else throw std::invalid_argument("Expected lifeless true, false or {profiles}");
        } else if (key=="spectrum") {
            // true: the transit spectra of the planet with and without life and how many JWST
            // transits tell them apart; {"bands": true} adds the spectra themselves.
            if (v.type==Value::Type::Bool) o.spectrum=v.b;
            else if (v.isObject()) {
                o.spectrum=true;
                for (const auto& [k,x] : v.obj) {
                    if (k=="bands" && x.type==Value::Type::Bool) o.spectrumBands=x.b;
                    else throw std::invalid_argument("Expected spectrum {bands: bool}");
                }
            } else throw std::invalid_argument("Expected spectrum true, false or {bands}");
        } else if (key=="water") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected water true or false");
            o.water=v.b;
        } else if (key=="organisms") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected organisms true or false");
            o.organisms=v.b;
        } else if (key=="minds") {
            if (v.type!=Value::Type::Bool) throw std::invalid_argument("Expected minds true or false");
            o.minds=v.b;
        } else if (key=="errors") {
            // One-sigma errors of the request's values: {"massEarth": 0.1} or {"massEarth": [minus, plus]};
            // null drops a catalogue error (the value is then held fixed).
            if (!v.isObject()) throw std::invalid_argument("Expected errors as an object of one-sigma errors");
            for (const auto& [k,e] : v.obj) {
                if (!uncertainty::param(k)) throw std::invalid_argument("No error can be given for "+k);
                if (e.type==Value::Type::Null) { in.errors.erase(k); continue; }
                auto one=[&](const Value& x) {
                    const double d=x.type==Value::Type::Number ? decimal(x.s) : -1;
                    if (!(d>=0 && d<=1e6)) throw std::invalid_argument("Expected a non-negative error for "+k);
                    return d;
                };
                if (e.type==Value::Type::Array && e.arr.size()==2) in.errors[k]={one(e.arr[0]),one(e.arr[1])};
                else if (e.type==Value::Type::Number) { const double d=one(e); in.errors[k]={d,d}; }
                else throw std::invalid_argument("Expected an error for "+k+" as a number or [minus, plus]");
            }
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

// The plants of the whole planet. Its mean temperature stands for the land; the
// water plants live where the sea is open, which on a planet frozen on average
// (a locked one, a snowball's edge) is the producers' belt, not the mean.
inline std::vector<plantplan::Plan> flora(const Planet& p) {
    auto v=plantplan::flora(p.env);
    if (!p.liquidWater || p.env.temperature_C>=0) return v;
    auto sea=p.env;
    sea.temperature_C=bodyplan::I(std::llround(p.biochemistry.beltC));
    for (auto& x : v) if (x.layer==plantplan::Layer::aquatic) x=plantplan::design(x.layer,sea);
    return v;
}

inline Value life(const Planet& p,const Options& o) {
    auto l=Value::object();
    l.set("stage",Value::string(name(p.stage)));
    if (p.stage==Stage::none) return l;
    l.set("microbes",microbes(p));
    if (p.stage<Stage::plants) return l;
    auto flora=plants(reply::flora(p));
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

// `stage` is how far the conditions would let life go; `claim` says whether life
// there is a fact (`observed`: today's Earth) or only allowed (`conditions`).
inline Value verdictValue(const Planet& p,bool observed=false) {
    std::string means;
    if (observed) means="Life is observed here.";
    else if (p.stage==Stage::none) means="The conditions allow no life this model knows of.";
    else means=std::string("The conditions would allow ")+(p.stage==Stage::subsurface ? "microbes in water under ice or rock" :
        p.stage==Stage::microbial ? "microbes" : p.stage==Stage::plants ? "life up to plants (oxygenic photosynthesis)" : "life up to large animals")+
        ". Whether life ever began there is not known; `odds` gives the chances.";
    if (!p.orbitStable) means=std::string("No ")+(p.moon ? "moon" : "planet")+" could stay on this orbit, so nothing could live here.";
    auto verdict=Value::object();
    if (!p.orbitStable) verdict.set("orbitStable",Value::boolean_(false));
    verdict.set("surface",Value::string(p.surface)).set("climate",Value::string(p.climate))
           .set("liquidWater",Value::boolean_(p.liquidWater))
           .set("habitablePermille",Value::number(int64_t(std::llround(p.habitablePermille))))
           .set("stage",Value::string(name(p.stage)))
           .set("claim",Value::string(observed ? "observed" : "conditions")).set("means",Value::string(means));
    return verdict;
}

// The conservative and optimistic habitable zones of this star and planet mass:
// edges as starlight (S_earth) and as distance (AU, same eccentricity), and
// which zone the planet is in.
inline Value zoneValue(const Planet& p) {
    const double flux=value(p,"fluxEarth"), a=value(p,"semiMajorAU");
    const detail::Zone z{value(p,"runawayFluxEarth"),value(p,"maxGreenhouseFluxEarth"),value(p,"recentVenusFluxEarth"),value(p,"earlyMarsFluxEarth")};
    auto num=[](double x) { return Value::number(number(x)); };
    // Several stars: the light no longer falls as 1 / a^2, so the distance is searched for.
    const double mass=value(p,"massEarth");
    auto where=[&](double edge,int which) {
        if (p.suns.size()<2) return a*std::sqrt(flux/edge);
        return zoneAU(p,[&](double t) { return which==0 ? detail::runawayEdge(mass,t) : detail::seff(which==1 ? detail::maxGreenhouse : which==2 ? detail::recentVenus : detail::earlyMars,t); });
    };
    auto edges=[&](double inner,double outer,const char* innerEdge,const char* outerEdge) {
        auto x=Value::object();
        const bool strict=inner==z.conservativeInner;
        x.set("innerFluxEarth",num(inner)).set("outerFluxEarth",num(outer))
         .set("innerAU",num(where(inner,strict ? 0 : 2))).set("outerAU",num(where(outer,strict ? 1 : 3)))
         .set("innerEdge",Value::string(innerEdge)).set("outerEdge",Value::string(outerEdge));
        return x;
    };
    auto v=Value::object();
    v.set("in",Value::string(z.name(flux))).set("side",Value::string(z.side(flux))).set("fluxEarth",num(flux)).set("semiMajorAU",num(a))
     .set("conservative",edges(z.conservativeInner,z.conservativeOuter,"runaway greenhouse","maximum CO2 greenhouse"))
     .set("optimistic",edges(z.optimisticInner,z.optimisticOuter,"recent Venus","early Mars"));
    // Moving stars: is the planet in the zone at its faintest and brightest moments too (Eggl et al. 2012)?
    if (p.suns.size()>1) {
        const double low=value(p,"fluxFaintestEarth"), high=value(p,"fluxBrightestEarth");
        v.set("always",Value::string(z.conservative(low) && z.conservative(high) ? "conservative" : z.optimistic(low) && z.optimistic(high) ? "optimistic" : "no"));
    }
    return v;
}

inline Value planetValue(const Planet& p,const Options& o) {
    // Every number with how it was obtained: the catalogue (with its page),
    // an assumption, or a formula with its papers and their links.
    std::vector<const char*> cited;
    auto cite=[&](const char* c) {
        if (std::find(cited.begin(),cited.end(),c)==cited.end()) cited.push_back(c);
        return Value::string(c);
    };
    auto linksOf=[&](const std::vector<const char*>& v) {
        auto a=Value::array();
        for (const char* c : v) if (*sources::url(c)) a.push(Value::string(sources::url(c)));
        return a;
    };
    const auto* entry=o.catalogue.empty() ? nullptr : find(o.catalogue);
    const Input catalogued=entry ? entry->make() : Input{};
    auto derived=Value::object();
    for (const auto& q : p.quantities) {
        auto x=Value::object();
        x.set("value",Value::number(number(q.value))).set("source",Value::string(name(q.source)));
        if (*q.unit) x.set("unit",Value::string(q.unit));
        if (q.source==Source::observed && entry) {
            const auto c=catalogued.cites.find(q.key);
            x.set("how",Value::string(std::string("measured: ")+(c!=catalogued.cites.end() ? c->second : entry->reference)))
             .set("link",Value::string(sources::archive(entry->id,entry->name)));
        } else if (q.source==Source::observed) {
            x.set("how",Value::string("given in the request"));
        } else if (q.source==Source::assumed) {
            x.set("how",Value::string("assumed: not measured, Earth's or the default value"));
        } else if (const auto* h=sources::how(q.key,p.suns.size()>1,p.moon)) {
            auto s=Value::array();
            for (const char* c : h->sources) s.push(cite(c));
            x.set("how",Value::string(h->formula)).set("sources",std::move(s)).set("links",linksOf(h->sources));
        }
        derived.set(q.key,std::move(x));
    }
    auto notes=Value::array();
    for (const auto& n : p.notes) notes.push(Value::string(n));
    auto verdict=verdictValue(p,o.observed());
    // Every star over the planet, the first one first.
    auto stars=Value::array();
    if (p.suns.size()>1) for (std::size_t i=0;i<p.suns.size();++i) {
        const auto& s=p.suns[i];
        auto x=Value::object();
        auto num=[](double y) { return Value::number(number(y)); };
        x.set("starTemperatureK",num(s.teffK)).set("starMassSun",num(s.massSun)).set("starLuminositySun",num(s.luminositySun)).set("fluxEarth",num(s.fluxEarth));
        if (i>0) x.set("semiMajorAU",num(s.orbit.a)).set("eccentricity",num(s.orbit.e)).set("planetCirclesIt",Value::boolean_(s.orbit.inner));
        if (s.remnant) x.set("whiteDwarf",Value::boolean_(true));
        stars.push(std::move(x));
    }
    auto why=Value::array();
    for (const auto& r : p.why) {
        auto sources=Value::array();
        for (const char* s : r.sources) sources.push(cite(s));
        auto x=Value::object();
        x.set("topic",Value::string(r.topic)).set("because",Value::string(r.text)).set("sources",std::move(sources))
         .set("links",linksOf(r.sources));
        why.push(std::move(x));
    }
    const auto& b=p.biochemistry;
    auto bio=Value::object();
    bio.set("solvent",Value::string(b.solvent)).set("speculative",Value::boolean_(b.speculative))
       .set("chemistry",Value::string(b.chemistry)).set("pigmentPeakNm",Value::number(int64_t(std::llround(b.pigmentPeakNm))));
    if (b.leaf.peakNm>0) {
        // Land leaves under this star and air (Pigment.h): where the pigments sit and the colours they leave.
        const auto& g=b.leaf;
        auto rgbValue=[](const std::array<pigment::I,3>& c) { auto a=Value::array(); for (auto x:c) a.push(Value::number(number(double(x)/1000))); return a; };
        auto refl=Value::array();
        for (auto r:g.reflectance) refl.push(Value::number(int64_t(r)));
        auto leaf=Value::object();
        leaf.set("peakNm",Value::number(int64_t(g.peakNm))).set("coreNm",Value::number(int64_t(g.coreNm)))
            .set("accessoryNm",Value::number(int64_t(g.accessoryNm))).set("redEdgeNm",Value::number(int64_t(g.redEdgeNm)))
            .set("ozoneDu",Value::number(int64_t(g.ozoneDu))).set("usablePermille",Value::number(int64_t(g.usablePermille)))
            .set("broadPermille",Value::number(int64_t(g.broadPermille)))
            .set("leafColor",rgbValue(g.leaf)).set("autumnColor",rgbValue(g.autumn)).set("chillColor",rgbValue(g.chill))
            .set("look",Value::string(pigment::words(g.leaf))).set("reflectance",std::move(refl));
        bio.set("leaf",std::move(leaf));
    }
    if (*b.alternative) bio.set("alternativeSolvent",Value::string(b.alternative));
    if (b.paceEarth>0) bio.set("pacePermille",Value::number(int64_t(std::llround(1000*b.paceEarth))));
    if (*b.temperatureClass) bio.set("temperatureClass",Value::string(b.temperatureClass)).set("beltC",Value::number(number(b.beltC)));
    auto solvents=Value::array();
    for (const auto& x : p.solvents) {
        auto y=Value::object();
        y.set("id",Value::string(x.liquid->id)).set("formula",Value::string(x.liquid->formula)).set("phase",Value::string(x.phase))
         .set("meltK",Value::number(number(x.liquid->meltK))).set("boilK",Value::number(number(x.boilK)))
         .set("marginK",Value::number(number(x.marginK))).set("dielectric",Value::number(number(x.liquid->dielectric)))
         .set("knownLife",Value::boolean_(x.liquid->knownLife)).set("present",Value::boolean_(x.present))
         .set("presence",Value::string(x.presence)).set("rankPermille",Value::number(int64_t(std::llround(x.rankPermille))));
        if (x.presenceAssumed) y.set("presenceAssumed",Value::boolean_(true));
        if (x.beltOnly) y.set("warmestBeltOnly",Value::boolean_(true));
        solvents.push(std::move(y));
    }
    auto habitats=Value::array();
    for (const auto& h : p.habitats) {
        auto y=Value::object(), s=Value::array();
        for (const char* c : h.sources) s.push(cite(c));
        y.set("where",Value::string(h.where)).set("solvent",Value::string(h.solvent))
         .set("temperatureC",Value::number(number(h.temperatureC))).set("pressurePa",Value::number(number(h.pressurePa)));
        if (h.depthKm>0) y.set("depthKm",Value::number(number(h.depthKm)));
        y.set("energy",Value::string(h.energy)).set("knownLife",Value::boolean_(h.knownLife)).set("speculative",Value::boolean_(h.speculative))
         .set("because",Value::string(h.because)).set("sources",std::move(s)).set("links",linksOf(h.sources));
        habitats.push(std::move(y));
    }
    bio.set("solvents",std::move(solvents)).set("habitats",std::move(habitats));
    auto references=Value::array();
    for (const char* c : cited) {
        auto y=Value::object();
        y.set("cite",Value::string(c));
        if (*sources::url(c)) y.set("link",Value::string(sources::url(c)));
        references.push(std::move(y));
    }
    auto v=Value::object();
    v.set("name",Value::string(p.name)).set("derived",std::move(derived)).set("verdict",std::move(verdict)).set("zone",zoneValue(p))
     .set("biochemistry",std::move(bio)).set("why",std::move(why))
     .set("notes",std::move(notes)).set("request",plugins::json::parseOr(request(p)))
     .set("life",life(p,o)).set("references",std::move(references));
    if (p.suns.size()>1) v.set("stars",std::move(stars));
    return v;
}

// The stage in a sentence ("conditions allow ...").
inline const char* allowed(Stage s) {
    switch (s) {
        case Stage::none: return "no life";
        case Stage::subsurface: return "microbes under ice or rock";
        case Stage::microbial: return "microbes";
        case Stage::plants: return "life up to plants";
        case Stage::animals: return "life up to animals";
    }
    return "no life";
}

// What would change the verdict: for each input this model is least sure of,
// the smallest change (searched in steps) that moves the planet to another
// climate or allowed stage of life. A contrastive "why": TRAPPIST-1 e is frozen
// because it lost its water; with 3 Earth oceans it would have seas.
inline Value levers(const Input& measured,const Planet& base) {
    Input in=measured;
    // Measured surface values would pin the answer: levers vary the physics.
    in.pressurePa=in.carbonDioxidePpm=in.hydrogenPpm=in.methanePpm=in.oxygenPpm=in.temperatureC=in.bondAlbedo=in.oceanPermille=
        in.waterVapourPpm=in.acidClouds=in.hazeAbsorbedShare=unknown;
    const auto start=derive(in);
    struct Knob { const char* key; const char* what; double base; double lo, hi; };   // lo, hi absolute
    const double a=value(start,"semiMajorAU"), age=known(in.atAgeGyr) ? in.atAgeGyr : value(start,"ageGyr");
    const Knob knobs[]={
        {"semiMajorAU","distance from the star",a,a/2,a*2},
        {"waterOceans","starting water",known(in.waterOceans) ? in.waterOceans : 1,0.01,100},
        {"volatilesPermille","starting air and carbon",known(in.volatilesPermille) ? in.volatilesPermille : 1000,10,100000},
        {"atAgeGyr","age",age,0.05,20},
        {"photosynthesisEdgeNm","red edge of photosynthesis",in.photosynthesisEdgeNm,600,1100},
    };
    static constexpr double steps[]={1.05,1.1,1.2,1.35,1.5,2,3,5,10,30,100};
    auto out=Value::array();
    auto set=[&](Input& x,const char* key,double v) {
        const std::string k=key;
        if (k=="semiMajorAU") { x.semiMajorAU=v; x.periodDays=unknown; }
        else if (k=="waterOceans") x.waterOceans=v;
        else if (k=="volatilesPermille") x.volatilesPermille=v;
        else if (k=="atAgeGyr") x.atAgeGyr=v;
        else x.photosynthesisEdgeNm=v;
    };
    auto add=[&](const char* key,const char* what,double from,double to,const Planet& f) {
        auto y=Value::object();
        y.set("key",Value::string(key)).set("from",Value::number(number(from))).set("to",Value::number(number(to)))
         .set("factor",Value::number(number(to/from))).set("stage",Value::string(name(f.stage))).set("climate",Value::string(f.climate))
         .set("because",Value::string(std::string(what)+" "+number(from)+" -> "+number(to)+": "+f.climate+", conditions allow "+allowed(f.stage)+
              (f.why.empty() ? std::string() : ". "+f.why[std::min<std::size_t>(5,f.why.size()-1)].text)));
        out.push(std::move(y));
    };
    for (const auto& k : knobs) for (int dir : {1,-1}) {
        for (double m : steps) {
            const double v=dir>0 ? k.base*m : k.base/m;
            if (v<k.lo || v>k.hi) break;
            auto x=in;
            set(x,k.key,v);
            const auto f=derive(x);
            if (f.stage!=start.stage || std::string(f.climate)!=start.climate) { add(k.key,k.what,k.base,v,f); break; }
        }
    }
    if (!in.youngWaterLoss && !in.retained) {
        auto x=in;
        x.youngWaterLoss=true;
        const auto f=derive(x);
        if (f.stage!=start.stage || std::string(f.climate)!=start.climate) {
            auto y=Value::object();
            y.set("key",Value::string("youngWaterLoss")).set("to",Value::boolean_(true)).set("stage",Value::string(name(f.stage)))
             .set("climate",Value::string(f.climate))
             .set("because",Value::string(std::string("If the water lost while the young star was brighter is taken out: ")+f.climate+", conditions allow "+allowed(f.stage)+"."));
            out.push(std::move(y));
        }
    }
    if (!in.retained) {
        auto x=in;
        x.retained=true;
        const auto f=derive(x);
        if (f.stage!=start.stage || std::string(f.climate)!=start.climate) {
            auto y=Value::object();
            y.set("key",Value::string("atmosphere")).set("to",Value::string("retained")).set("stage",Value::string(name(f.stage)))
             .set("climate",Value::string(f.climate))
             .set("because",Value::string(std::string("If the planet had kept an Earth-like air and ocean: ")+f.climate+", conditions allow "+allowed(f.stage)+"."));
            out.push(std::move(y));
        }
    }
    (void)base;
    auto r=Value::object();
    r.set("baseline",Value::string(std::string(start.climate)+", conditions allow "+allowed(start.stage)+
          (known(measured.pressurePa) || known(measured.temperatureC) || known(measured.carbonDioxidePpm) ? " (measured surface values set aside: the physics alone)" : "")))
     .set("changes",std::move(out));
    return r;
}

// The lifeless twin: its climate, each gas living and lifeless, the routes to
// oxygen without life and which pairs only life explains.
inline Value lifelessValue(const lifeless::Twin& t,const Options& o) {
    namespace l=lifeless;
    namespace chem=photochem;
    auto num=[](double v) { return Value::number(number(v<1e-25 ? 0 : v)); };
    auto out=Value::object();
    out.set("method",Value::string(t.method));
    if (!t.reason.empty()) out.set("reason",Value::string(t.reason));
    auto dead=Value::object();
    dead.set("climate",Value::string(t.dead.climate)).set("surfaceC",Value::number(number(value(t.dead,"surfaceK")-273.15)))
        .set("pressurePa",num(value(t.dead,"pressurePa"))).set("carbonDioxidePpm",num(value(t.dead,"carbonDioxidePpm")));
    if (t.alive) dead.set("surfaceLowC",Value::number(number(t.deadCoolK-273.15))).set("surfaceHighC",Value::number(number(t.deadWarmK-273.15)));
    out.set("twin",std::move(dead));
    if (t.method=="none") return out;
    auto gases=Value::object();
    auto gas=[&](const char* key,const l::Gas& g) {
        auto x=Value::object();
        if (t.alive) x.set("living",num(g.live));
        x.set("lifeless",num(g.nominal)).set("low",num(g.low)).set("high",num(g.high));
        if (t.alive) x.set("separates",Value::boolean_(g.separates));
        gases.set(key,std::move(x));
    };
    gas("co2",t.co2); gas("o2",t.o2); gas("co",t.co);
    if (t.method=="photochemistry") { gas("ch4",t.ch4); gas("h2",t.h2); gas("n2o",t.n2o); gas("o3Dobson",t.o3); }
    out.set("gases",std::move(gases));
    auto routes=Value::array();
    for (const auto& r : t.routes) routes.push(Value::object().set("id",Value::string(r.id)).set("active",Value::boolean_(r.active)).set("text",Value::string(r.text)));
    out.set("oxygenWithoutLife",std::move(routes)).set("oxygenLeftBar",num(t.oxygenLeftBar)).set("oxygenAfterSinksBar",num(t.oxygenAfterSinksBar));
    if (t.solved[l::living]) {
        auto pairs=Value::object();
        pairs.set("oxygenMethane",Value::boolean_(t.oxygenPair)).set("methaneWithoutMonoxide",Value::boolean_(t.carbonPair))
             .set("littleMonoxide",Value::boolean_(t.monoxideGap)).set("methaneNeededTmolYr",num(t.methaneNeeded/l::tmol))
             .set("methaneFromRocksMaxTmolYr",num(t.methaneLimit/l::tmol));
        out.set("pairs",std::move(pairs)).set("distinguishable",Value::boolean_(t.distinguishable));
    }
    if (o.lifelessProfiles && t.method=="photochemistry") {
        auto runs=Value::object();
        for (int r=0;r<l::runs;++r) {
            if (!t.solved[r]) continue;
            const auto& c=t.column[r];
            auto x=Value::object();
            auto list=[&](const char* key,auto f) { auto a=Value::array(); for (int i=0;i<chem::layers;++i) a.push(num(f(i))); x.set(key,std::move(a)); };
            x.set("steady",Value::boolean_(c.steady));
            list("pressurePa",[&](int i) { return c.pressurePa[i]; });
            list("temperatureK",[&](int i) { return t.input[r].temperatureK[i]; });
            list("heightKm",[&](int i) { return c.heightKm[i]; });
            for (int q : {chem::CO2,chem::H2O,chem::O2,chem::O3,chem::CO,chem::CH4,chem::H2,chem::N2O,chem::NO2,chem::HNO3,chem::H2O2,chem::H2CO})
                list(chem::names[q],[&](int i) { return c.mix[i][q]; });
            runs.set(l::runNames[r],std::move(x));
        }
        out.set("profiles",std::move(runs));
    }
    auto notes=Value::array();
    for (const auto& n : t.notes) notes.push(Value::string(n));
    out.set("notes",std::move(notes));
    auto sources=Value::array();
    for (const char* x : l::ref::all) sources.push(Value::string(x));
    out.set("sources",std::move(sources));
    return out;
}

// The planet's transit spectra with and without life, and JWST's chances with them.
inline Value spectrumValue(const lifeless::Twin& t,const Input& in,const Options& o) {
    namespace sp=spectrum;
    const auto f=forecast::forecast(t,in,in.distancePc);
    auto out=Value::object();
    if (!f.reason.empty()) { out.set("reason",Value::string(f.reason)); return out; }
    auto num=[](double v) { return Value::number(number(v)); };
    auto count=[&](double n) { return std::isfinite(n) ? num(n) : Value{}; };        // null: not within 1000
    const bool counted=known(in.distancePc);
    out.set("depthPpm",num(f.depthPpm)).set("transitMinutes",num(f.transitMinutes)).set("scaleHeightKm",num(f.scaleHeightKm)).set("ppmPerScaleHeight",num(f.ppmPerScaleHeight));
    if (counted) out.set("distancePc",num(f.distancePc)).set("brightnessTrappist1",num(f.brightness));
    auto views=Value::array();
    for (const auto& v : f.views) {
        auto x=Value::object();
        x.set("run",Value::string(lifeless::runNames[v.run])).set("clouds",Value::boolean_(v.cloudy)).set("lowestRayKm",num(v.spectrum.edgeM/1000));
        if (counted) x.set("transitsAir5",count(v.air)).set("transitsAir5Spots",count(v.airSpots));
        auto gases=Value::object();
        for (const auto& g : v.gases) if (g.ppm>=1) {
            auto y=Value::object();
            y.set("ppm",num(g.ppm)).set("um",num(g.um));
            if (counted) y.set("transits3",count(g.transits)).set("transits3Spots",count(g.transitsSpots));
            gases.set(sp::table::names[g.gas],std::move(y));
        }
        x.set("gases",std::move(gases));
        if (o.spectrumBands) {
            auto a=Value::array();
            for (double h : v.spectrum.heightM) a.push(num(h/1000));
            x.set("heightKm",std::move(a));
        }
        views.push(std::move(x));
    }
    out.set("views",std::move(views));
    if (!f.contests.empty()) {
        auto list=Value::array();
        for (const auto& c : f.contests) {
            auto x=Value::object();
            x.set("against",Value::string(lifeless::runNames[c.run])).set("clouds",Value::boolean_(c.cloudy)).set("largestPpm",num(c.largestPpm)).set("um",num(c.um));
            if (counted) x.set("transits3",count(c.transits)).set("transits3Spots",count(c.transitsSpots)).set("transits3SpotsTenthCO",count(c.tenthMonoxideSpots));
            list.push(std::move(x));
        }
        out.set("livingAgainstLifeless",std::move(list));
        if (counted) out.set("transitsToTellLife",count(f.tellsSpots)).set("transitsToTellLifeTenthCO",count(f.tellsTenthMonoxide));
    }
    if (o.spectrumBands) {
        auto um=Value::array(), ppm=Value::array();
        for (int b=0;b<sp::bands;++b) um.push(num(sp::middleUm(b)));
        out.set("um",std::move(um));
        if (counted) { for (int b=0;b<telescope::prism;++b) ppm.push(num(1e6*f.noise[b])); out.set("noisePpm",std::move(ppm)); }
    }
    auto notes=Value::array();
    if (!known(in.radiusEarth)) notes.push(Value::string("No measured radius: this planet is not known to cross its star, the spectrum is what a transit would show."));
    if (!counted) notes.push(Value::string("Give distancePc to count transits."));
    else if (f.brightness>1.5) notes.push(Value::string("Its star is too bright for NIRSpec PRISM: the counts only compare it with TRAPPIST-1."));
    notes.push(Value::string("Expected significance of a known spectrum with NIRSpec PRISM; a search among many airs needs more. `Spots`: after a free parabola and a floor of 10 ppm. null: over 1000 transits."));
    notes.push(Value::string("CO of lifeless CO2 airs is known to about a factor of ten; sulfur, chlorine and haze are missing. The star's own CO bands lie where the planet's would."));
    if (!f.contests.empty()) notes.push(Value::string("Telling these two airs apart is not finding life: the difference is evidence only as far as the list of lifeless airs is complete."));
    out.set("notes",std::move(notes));
    return out;
}

// The spread of every number from the catalogue errors (ExoplanetUncertainty.h).
// When life would reach each stage, under the two readings of Earth's record
// (ExoplanetBiosphere.h): the window, and per step the chance by the planet's
// age, the chance before the window closes, and when (given it happens).
inline Value biosphereValue(const Input& in,const Options& o) {
    namespace bio=biosphere;
    const auto t=bio::track(in);
    const double at=known(in.atAgeGyr) ? in.atAgeGyr : t.nowGyr;
    const bio::Settings s;
    auto num=[](double x) { return Value::number(number(x)); };
    auto b=Value::object();
    auto w=Value::object();
    w.set("onsetGyr",num(t.onsetGyr)).set("endGyr",std::isfinite(t.endGyr) ? num(t.endGyr) : Value{})
     .set("closedBy",Value::string(std::isfinite(t.endGyr) ? t.endWhy : "none before 20 Gyr"))
     .set("liquidGyr",num(t.liquidGyr)).set("lightGyr",num(t.lightGyr)).set("animalGyr",num(t.animalGyr)).set("preMainSequenceGyr",num(t.preMainSequenceGyr));
    b.set("atGyr",num(at)).set("window",std::move(w));
    auto hs=Value::array();
    for (auto h : {bio::Hypothesis::gated,bio::Hypothesis::hard}) {
        const auto& post=bio::defaultPosterior(h);
        const auto r=bio::predict(t,post,s,at,o.biosphereCurves);
        auto x=Value::object();
        x.set("name",Value::string(bio::name(h)));
        auto steps=Value::array();
        for (const auto& st : r.steps) {
            auto y=Value::object();
            y.set("step",Value::string(bio::stepKeys[st.step])).set("byAge",num(st.byNow)).set("byAgeLow",num(st.byNowLow)).set("byAgeHigh",num(st.byNowHigh))
             .set("ever",num(st.ever)).set("medianGyr",num(st.median)).set("lowGyr",num(st.low)).set("highGyr",num(st.high));
            steps.push(std::move(y));
        }
        x.set("steps",std::move(steps));
        if (o.biosphereCurves) {
            auto c=Value::array();
            for (std::size_t i=0;i<r.curveAge.size();++i) {
                auto y=Value::array();
                y.push(num(r.curveAge[i]));
                for (double p : r.curve[i]) y.push(num(p));
                c.push(std::move(y));
            }
            x.set("curves",std::move(c));
        }
        if (o.biosphereDraw>=0 && h==bio::Hypothesis::gated) {
            const auto d=bio::sample(t,post,s,std::uint64_t(o.biosphereDraw));
            auto y=Value::object();
            for (int k=0;k<bio::stepCount;++k) y.set(bio::stepKeys[k],std::isfinite(d[std::size_t(k)]) ? num(d[std::size_t(k)]) : Value{});
            x.set("draw",std::move(y));
        }
        hs.push(std::move(x));
    }
    b.set("columns",Value::string("curves: [ageGyr, life, oxygenic, oxygen, complexCells, animalAir, animals, intelligence]"));
    b.set("hypotheses",std::move(hs));
    b.set("note",Value::string("gated: Earth's waits are typical once the environment allows each step (Mills et al. 2025); "
                               "hard: conditioned on our own existence, slow steps stay possible (Snyder-Beattie et al. 2021). "
                               "The derived stage of life uses Earth's dates (0.7 and 1.5 Gyr) instead."));
    return b;
}

// Is there water, and which measurement would tell (ExoplanetWater.h).
inline Value waterValue(const lifeless::Twin* t,const Input& in,const Planet& p) {
    namespace w=water;
    auto num=[](double v) { return Value::number(number(v)); };
    auto cites=[](std::initializer_list<const char*> v) { auto a=Value::array(); for (const char* c : v) a.push(Value::string(c)); return a; };
    auto out=Value::object();
    const auto d=w::density(in,p);
    auto dens=Value::object();
    dens.set("verdict",Value::string(d.verdict));
    if (d.ok) {
        auto limit=[&](const w::Density::Limit& l) {
            auto x=Value::object();
            x.set("massEarth",num(l.mass)).set("low",num(l.low)).set("high",num(l.high)).set("starWobbleMS",num(l.wobble));
            return x;
        };
        auto m=Value::object();
        m.set("earthLikeRock",limit(d.earthLike)).set("rockWithoutIron",limit(d.noIron)).set("quarterWater",limit(d.quarterWater)).set("halfWater",limit(d.halfWater));
        dens.set("massFor",std::move(m)).set("wobbleErrorNeededMS",num(d.wobbleErrorNeeded));
        if (d.hiddenOceans>0) dens.set("hiddenOceans",num(d.hiddenOceans));      // no errors given: unknown
        if (known(in.massEarth))
            dens.set("waterPermille",num(1000*d.water)).set("waterMaxPermille",num(1000*d.waterMax))
                .set("needsWaterOrGasPermille",num(1000*d.needsWater)).set("denserThanEarthLikePermille",num(1000*d.denserThanEarthLike));
    }
    out.set("density",std::move(dens));
    const auto h=w::dayside(in,p);
    auto day=Value::object();
    if (!h.ok) day.set("skipped",Value::string(h.skipped));
    else {
        auto side=[&](const w::Side& s) {
            auto x=Value::object();
            x.set("daysideK",num(s.emittedK)).set("brightness15umK",num(s.brightnessK)).set("eclipse15umPpm",num(s.depthPpm)).set("heatShare",num(s.f));
            return x;
        };
        day.set("bareRock",side(h.bare));
        if (h.hasOwn) day.set("modelAir",side(h.own));
        day.set("carbonDioxide1Bar",side(h.carbon1)).set("carbonDioxide10Bar",side(h.carbon10)).set("eclipseHours",num(h.hours));
        if (h.noisePpm>0) {
            day.set("star15umMilliJansky",num(h.starMilliJansky)).set("errorPerEclipsePpm",num(h.noisePpm))
               .set("eclipsesRockOrCarbonDioxide",num(h.eclipses)).set("yearsIfEveryEclipse",num(h.years));
            if (h.hasOwn) day.set("eclipsesRockOrModelAir",num(h.eclipsesOwn));
        }
    }
    out.set("dayside",std::move(day));
    const auto s=w::spots(in,p);
    auto spot=Value::object();
    if (!s.ok) spot.set("skipped",Value::string(s.skipped));
    else spot.set("transitPpm",num(s.depthPpm)).set("scaleHeightKm",num(s.scaleHeightKm)).set("clearAirPpm",num(s.airPpm))
             .set("hydrogenAirPpm",num(s.hydrogenPpm)).set("falseWaterGiantSpotsPpm",num(s.giantPpm)).set("falseWaterSmallSpotsPpm",num(s.smallPpm))
             .set("falseWaterLowPpm",num(s.lowPpm)).set("falseWaterHighPpm",num(s.highPpm)).set("starCorrectionNeeded",num(s.correction));
    out.set("starspots",std::move(spot));
    // The vapour itself: what it adds to the transit spectrum of this air (ExoplanetForecast.h).
    auto vapour=Value::object();
    if (!t) vapour.set("skipped",Value::string("no-transit"));
    else {
        const auto f=forecast::forecast(*t,in,in.distancePc);
        const int run=t->solved[lifeless::living] ? lifeless::living : lifeless::nominal;
        if (!f.reason.empty()) vapour.set("skipped",Value::string("no-column")).set("reason",Value::string(f.reason));
        else {
            vapour.set("air",Value::string(run==lifeless::living ? "living" : "lifeless"));
            for (const auto& v : f.views) {
                if (v.run!=run) continue;
                auto x=Value::object();
                for (const auto& g : v.gases) {
                    if (g.gas!=spectrum::table::H2O && g.gas!=spectrum::table::CO2) continue;
                    auto y=Value::object();
                    y.set("ppm",num(g.ppm)).set("um",num(g.um));
                    if (known(in.distancePc)) y.set("transits3",std::isfinite(g.transits) ? num(g.transits) : Value{});   // null: not within 1000
                    x.set(g.gas==spectrum::table::H2O ? "water" : "carbonDioxide",std::move(y));
                }
                vapour.set(v.cloudy ? "cloudy" : "clear",std::move(x));
            }
        }
    }
    out.set("vapour",std::move(vapour));
    out.set("means",Value::string("None of these signs sees a sea. Density shows water only when it is several per cent of the planet; "
        "a hot day side rules a thick air out, a cool one does not prove it; water vapour in a transit can be the star's own."));
    out.set("sources",cites({w::ref::zeng16,w::ref::koll22,w::ref::connors25,w::ref::rackham18}));
    return out;
}

// Which measured groups of Earth's organisms the conditions would let live (ExoplanetOrganisms.h).
inline Value organismsValue(const Planet& p) {
    auto list=Value::array();
    for (const auto& o : organisms::assess(p)) {
        auto y=Value::object();
        auto limits=Value::object();
        const auto& g=*o.group;
        limits.set("minC",Value::number(number(g.minK-273.15))).set("maxC",Value::number(number(g.maxK-273.15)))
              .set("minWaterActivity",Value::number(number(g.minActivity))).set("maxPressurePa",Value::number(number(g.maxPa)))
              .set("minPH",Value::number(number(g.minPH))).set("maxPH",Value::number(number(g.maxPH)));
        if (g.minPhotons>0) limits.set("minPhotonsUmol",Value::number(number(g.minPhotons)));
        if (g.minOxygenPa>0) limits.set("minOxygenPa",Value::number(number(g.minOxygenPa)));
        if (g.maxCarbonDioxidePa<1e299) limits.set("maxCarbonDioxidePa",Value::number(number(g.maxCarbonDioxidePa)));
        auto sources=Value::array();
        for (const char* s : g.sources) sources.push(Value::string(s));
        y.set("id",Value::string(g.id)).set("what",Value::string(g.what))
         .set("atMeanTemperature",Value::boolean_(o.surface.mean)).set("anywhereOnSurface",Value::boolean_(o.surface.anywhere))
         .set("underIce",Value::boolean_(o.underIce));
        if (!o.surface.limit.empty()) y.set("limit",Value::string(o.surface.limit));
        if (o.surface.acidityOpen) y.set("acidityOpen",Value::boolean_(true));
        y.set("limits",std::move(limits)).set("sources",std::move(sources));
        list.push(std::move(y));
    }
    // The ocean's pH, where the air above it fixes one (ExoplanetOcean.h).
    const auto acid=ocean::acidity(p);
    auto sea=Value::object();
    if (acid.judged) {
        if (known(acid.estimate)) sea.set("pH",Value::number(number(acid.estimate)));
        sea.set("lowPH",Value::number(number(acid.low))).set("highPH",Value::number(number(acid.high)))
           .set("rockContact",Value::boolean_(acid.rock)).set("floorPa",Value::number(number(acid.floorPa)))
           .set("note",Value::string(acid.rock ? "From the CO2 above and calcite on the sea floor; pH takes Earth's other ions, the range does not."
                                               : "High-pressure ice covers the sea floor: from plain water under the CO2 to an ocean that still met rock."));
        auto sources=Value::array();
        for (const char* s : {ocean::ref::plummer82,ocean::ref::krissansen18,ocean::ref::kite18}) sources.push(Value::string(s));
        sea.set("sources",std::move(sources));
    } else sea.set("unknown",Value::string(acid.why));
    auto out=Value::object();
    out.set("ocean",std::move(sea)).set("groups",std::move(list))
       .set("note",Value::string("Could such organisms live on if brought here: conditions against measured limits, one limit at a time. "
                                 "Not the chance that life is there."));
    return out;
}

inline Value uncertaintyValue(const uncertainty::Result& r) {
    auto stat=[](const uncertainty::Stats& s,int samples) {
        auto y=Value::object();
        y.set("median",Value::number(number(s.median))).set("low",Value::number(number(s.low))).set("high",Value::number(number(s.high)))
         .set("low95",Value::number(number(s.low95))).set("high95",Value::number(number(s.high95)));
        if (s.count!=samples) y.set("samples",Value::number(int64_t(s.count)));
        return y;
    };
    auto shares=[&](const std::vector<std::pair<std::string,int>>& v) {
        auto y=Value::object();
        for (const auto& [k,n] : v) y.set(k,Value::number(int64_t(std::llround(1000.0*n/r.samples))));
        return y;
    };
    auto inputs=Value::array();
    for (const auto& v : r.varied) {
        auto y=Value::object();
        y.set("key",Value::string(v.key));
        if (v.key!="inclination") y.set("value",Value::number(number(v.value))).set("minus",Value::number(number(v.error.minus)))
                                     .set("plus",Value::number(number(v.error.plus)));
        y.set("how",Value::string(v.how));
        inputs.push(std::move(y));
    }
    auto fixed=Value::array();
    for (const auto& k : r.fixed) fixed.push(Value::string(k));
    auto quantities=Value::object();
    for (const auto& [k,st] : r.quantities) quantities.set(k,stat(st,r.samples));
    auto life=Value::object();
    for (const auto& g : r.organisms) {
        auto share=[&](int n) { return Value::number(int64_t(std::llround(1000.0*n/r.samples))); };
        auto y=Value::object();
        y.set("atMeanTemperature",share(g.mean)).set("anywhereOnSurface",share(g.anywhere)).set("underIce",share(g.underIce));
        life.set(g.id,std::move(y));
    }
    auto out=Value::object();
    out.set("samples",Value::number(int64_t(r.samples)))
       .set("method",Value::string("Latin hypercube over split-normal one-sigma catalogue errors, inputs independent; "
                                   "low/high = 16th/84th percentile, low95/high95 = 2.5th/97.5th"))
       .set("inputs",std::move(inputs)).set("fixed",std::move(fixed))
       .set("climatePermille",shares(r.climate)).set("stagePermille",shares(r.stage))
       .set("stageMeans",Value::string("Share of samples by the furthest stage their conditions allow at the dates of Earth's history "
                                       "(life from 0.7 Gyr, photosynthesis from 1.5 Gyr). `odds` counts the same conditions per level without the dates of the first two: "
                                       "its `conditions` for animals is the share of the stage `animals`."))
       .set("liquidWaterPermille",Value::number(int64_t(std::llround(1000.0*r.liquidWater/r.samples))))
       .set("habitablePermille",stat(r.habitablePermille,r.samples))
       .set("organismsPermille",std::move(life))
       .set("quantities",std::move(quantities));
    return out;
}

// The odds of life (ExoplanetOdds.h): per level the share of samples whose conditions
// allow it and, apart from it, the chance that it is there if they do, as a range.
// `drawn`: the samples of `uncertainty`, when the same request asks for it.
inline Value oddsValue(const Input& in,const Options& o,const uncertainty::Draw* drawn=nullptr) {
    const auto r=drawn ? odds::assess(in,*drawn) : odds::assess(in,o.odds);
    auto num=[](double x) { return Value::number(number(x)); };
    auto range=[&](double lo,double hi) { auto v=Value::object(); v.set("low",num(lo)).set("high",num(hi)); return v; };
    auto levels=Value::array();
    for (int k=0;k<odds::kindCount;++k) {
        const auto& l=r.levels[std::size_t(k)];
        auto y=Value::object();
        y.set("level",Value::string(odds::names[k])).set("needs",Value::string(odds::needs[k]))
         .set("conditions",num(l.conditions)).set("conditionsLow",num(l.conditionsLow))
         .set("given",l.estimated() ? range(l.low(),l.high()) : Value{});
        if (k!=odds::life) y.set("givenLife",l.estimated() ? range(l.low(true),l.high(true)) : Value{});
        auto rs=Value::array();
        if (l.estimated()) for (std::size_t h=0;h<2;++h) {
            auto x=range(l.given[h].low,l.given[h].high);
            x.set("name",Value::string(biosphere::name(odds::readings[h]))).set("mean",num(l.given[h].mean));
            rs.push(std::move(x));
        }
        y.set("readings",std::move(rs));
        if (o.observed()) y.set("observed",Value::boolean_(true));
        y.set("text",Value::string(odds::text(r,odds::Kind(k),o.observed())));
        levels.push(std::move(y));
    }
    auto hidden=Value::object();
    hidden.set("conditions",num(r.hidden)).set("given",Value{})
          .set("because",Value::string("Water under ice or rock could host microbes, but Earth's record holds no origin of life there to learn a chance from."));
    auto cited=Value::array();
    for (const char* c : odds::sources) cited.push(Value::string(c));
    auto out=Value::object();
    out.set("atGyr",num(r.atGyr)).set("samples",Value::number(int64_t(r.samples)))
       .set("assumption",Value::string(odds::assumption)).set("levels",std::move(levels)).set("hidden",std::move(hidden))
       .set("sources",std::move(cited));
    return out;
}

// A request of any other method may name a real planet: `"planet": "<id>"`
// or `"exoplanet": {<exoplanet request>}`. It is replaced by the planet's
// derived conditions as `world` keys (the `request` of the exoplanet reply);
// keys given explicitly win. `summary` receives the planet's name and verdict.
struct Expanded { std::string args; bool planet=false; Value summary; Planet derived; std::string id; };
// Keys only the exoplanet model takes ("planet":"trappist-1e","atmosphere":"retained"): they go
// with a catalogue id into the exoplanet request.
inline bool astroKey(const std::string& k) {
    static const char* const astro[]={"starTemperatureK","starLuminositySun","starRadiusSun","starMassSun","ageGyr","atAgeGyr",
        "semiMajorAU","periodDays","eccentricity","massEarth","minimumMassEarth","radiusEarth","rotationHours","tiltDeg",
        "bondAlbedo","surfaceAlbedo","waterOceans","waterVapourPpm","acidClouds","hazeAbsorbedShare","volatilesPermille","photosynthesisEdgeNm","distancePc","cloudCover","volcanismEarth","starMetallicity","atmosphere","youngWaterLoss","inventoryNow","companions","host"};
    for (const char* a : astro) if (k==a) return true;
    return false;
}

inline Expanded expand(const std::string& args) {
    Expanded e;
    e.args=args;
    Value obj;
    if (!plugins::json::parse(args,obj) || !obj.isObject()) return e;
    const auto* id=obj.find("planet");
    const auto* ex=obj.find("exoplanet");
    if (!id && !ex) return e;
    if (id && ex) throw std::invalid_argument("Give planet or exoplanet, not both");
    if (id && id->type!=Value::Type::String) return e;        // not a catalogue id: leave it to the method
    if (ex && !ex->isObject()) throw std::invalid_argument("Expected exoplanet as an exoplanet request object");
    Options o;
    auto inner=Value::object();
    // Exoplanet keys next to a catalogue id (astroKey); before, a method rejected them and `world`
    // hid that as "outside the simulation".
    auto isAstro=[](const std::string& k) { return astroKey(k); };
    if (id) {
        inner.set("planet",*id);
        for (const auto& [k,v] : obj.obj) if (isAstro(k)) inner.set(k,v);
    } else inner=*ex;
    const auto in=parse(plugins::json::dump(inner),o);
    const auto p=derive(in);
    auto out=Value::object();
    for (const auto& [k,v] : obj.obj) if (k!="planet" && k!="exoplanet" && !(id && isAstro(k))) out.set(k,v);
    const auto keys=plugins::json::parseOr(request(p));
    for (const auto& [k,v] : keys.obj) if (!out.find(k)) out.set(k,v);
    e.args=plugins::json::dump(out);
    e.planet=true;
    e.id=o.catalogue;
    auto sum=verdictValue(p,o.observed());
    sum.set("name",Value::string(p.name));
    if (!o.catalogue.empty()) sum.set("id",Value::string(o.catalogue));
    sum.set("surfaceC",Value::number(number(value(p,"surfaceK")-273.15))).set("pressurePa",Value::number(number(value(p,"pressurePa"))))
       .set("starTemperatureK",Value::number(number(value(p,"starTemperatureK"))))
       .set("carbonDioxidePpm",Value::number(int64_t(p.env.carbon_ppm)));
    // What the ground's minerals depend on (Mineral.h): the age the planet is seen at, its water,
    // methane and whether it is molten.
    {
        const double at=value(p,"atAgeGyr");
        sum.set("ageGyr",Value::number(number(at>0 ? at : value(p,"ageGyr"))))
           .set("waterOceans",Value::number(number(value(p,"waterOceans"))))
           .set("methanePpm",Value::number(number(value(p,"methanePpm"))))
           .set("magmaOcean",Value::boolean_(value(p,"magmaOcean")>0));
        // What its rock is made of (Lithos.h): a size that was measured tells its iron, one reckoned from the mass does not.
        for (const auto& x : p.quantities) {
            const std::string key=x.key;
            if (key=="starMetallicity" || (key=="radiusEarth" && x.source!=Source::derived)) sum.set(key,Value::number(number(x.value)));
        }
    }
    // A cloud deck over the whole planet (Venus): scenes draw its overcast glow.
    if (const double deck=value(p,"cloudDeckPa"); deck>0) sum.set("cloudDeckPa",Value::number(int64_t(deck+.5)));
    auto habitats=Value::array();
    for (const auto& h : p.habitats) habitats.push(Value::string(std::string(h.where)+":"+h.solvent+(h.speculative ? "?" : "")));
    sum.set("habitats",std::move(habitats));
    e.summary=std::move(sum);
    e.derived=p;
    return e;
}

inline std::string reply(const std::string& args) {
    Options o;
    const auto in=parse(args,o);
    const auto p=derive(in);
    auto out=Value::object();
    out.set("schema",Value::number(int64_t(1))).set("experiment",Value::string("exoplanet"));
    auto main=planetValue(p,o);
    uncertainty::Draw drawn;
    if (o.uncertainty>0) {
        // Model and model-family limits are not in this spread: only the measurement errors.
        drawn=uncertainty::draw(in,o.uncertainty);
        const auto u=uncertainty::run(in,drawn);
        for (auto& [k,v] : main.obj) if (k=="derived") for (auto& [key,x] : v.obj)
            for (const auto& [qk,st] : u.quantities) if (qk==key && st.count>0) {
                x.set("low",Value::number(number(st.low))).set("high",Value::number(number(st.high)));
                break;
            }
        main.set("uncertainty",uncertaintyValue(u));
    }
    if (o.organisms) main.set("organisms",organismsValue(p));
    if (o.biosphere) main.set("biosphere",biosphereValue(in,o));
    if (o.odds>0) main.set("odds",oddsValue(in,o,drawn.planets.empty() ? nullptr : &drawn));
    const bool vapour=o.water && known(in.radiusEarth);
    if (o.water && !vapour) main.set("water",waterValue(nullptr,in,p));
    if (o.lifeless || o.spectrum || vapour) {
        const auto t=lifeless::twin(in);
        if (vapour) main.set("water",waterValue(&t,in,p));
        if (o.lifeless) main.set("lifeless",lifelessValue(t,o));
        // The climate counts the oxygen of photosynthesis only. In a thick CO2 air
        // starlight alone leaves more than a young biosphere does: both are given.
        if (t.solved[lifeless::living] && !known(in.oxygenPpm)) for (auto& [k,v] : main.obj) if (k=="derived") {
            const double made=value(p,"oxygenPermille"), all=1000*t.o2.live;
            auto x=Value::object();
            x.set("value",Value::number(number(all))).set("source",Value::string("derived")).set("unit",Value::string("permille"))
             .set("how",Value::string("oxygen at the ground with the chemistry of starlight (the `lifeless` key's column with life): that of photosynthesis where it is over 10 ppm, else what CO2 split by ultraviolet leaves"));
            v.set("oxygenChemistryPermille",std::move(x));
            if (all>2*made && all>1e-3) for (auto& [n,list] : main.obj) if (n=="notes") list.push(Value::string(
                "Photosynthesis would leave "+number(1000*made)+" ppm of oxygen by now, starlight splitting CO2 "+number(1000*all)+
                " ppm: this trace is not a sign of life. It is far below what an ozone layer or animals need, so the verdict is the same."));
        }
        if (o.spectrum) main.set("spectrum",spectrumValue(t,in,o));
    }
    if (o.minds) main.set("minds",minds::json(minds::assess(in)));
    for (const auto& [k,v] : main.obj) out.set(k,v);
    if (o.levers) out.set("levers",levers(in,p));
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
