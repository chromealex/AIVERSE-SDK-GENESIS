// Real planets from catalogue values (src/Exoplanet.h, method `exoplanet`):
// Earth's astronomy alone gives Earth's air, climate and animals; Mars is cold
// and thin, Venus a runaway, a sub-Neptune has no surface; every output moves
// smoothly with the inputs. Writes the replies to a file for mode parity.
#include "ExoplanetReply.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace ex=aiverse::genesis::exoplanet;
using V=plugins::json::Value;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::string dumped;
plugins::Result invoke(const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis","exoplanet",args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    if (result.ok!=expected) std::cerr<<args<<" -> "<<result.error<<"\n";
    CHECK(calls==1 && result.ok==expected);
    return result;
}
V planet(const std::string& args) {
    const auto data=invoke(args).data;
    dumped+=args+"\n"+data+"\n";
    const auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="exoplanet");
    return v;
}
double value(const V& v,const std::string& key) { return v["derived"][key]["value"].num(); }
std::string stage(const V& v) { return v["verdict"]["stage"].str(); }

// Earth from astronomy alone: the Sun, the orbit, the mass and radius, the spin.
const std::string sunEarth=R"("starTemperatureK":5772,"starLuminositySun":1,"starMassSun":1,"ageGyr":4.57,)"
                           R"("eccentricity":0.0167,"massEarth":1,"radiusEarth":1,"rotationHours":24,"tiltDeg":23.44)";

void earth() {
    const auto v=planet("{"+sunEarth+R"(,"semiMajorAU":1})");
    // Nothing is tuned to Earth's temperature (docs/validation.md): within 5 K,
    // with the CO2 the weathering thermostat leaves (420 ppm at 288 K).
    CHECK(std::fabs(value(v,"surfaceK")-288.15)<5);
    CHECK(std::fabs(value(v,"pressurePa")-101325)<1000);
    CHECK(std::fabs(value(v,"oxygenPermille")-209.5)<5);
    CHECK(value(v,"carbonDioxidePpm")>100 && value(v,"carbonDioxidePpm")<1000);
    CHECK(std::fabs(value(v,"oceanPermille")-710)<5);
    CHECK(v["derived"]["pressurePa"]["source"].str()=="derived");
    CHECK(stage(v)=="animals" && v["verdict"]["liquidWater"].boolean());
    // Recognisably Earth: the same plans as the `bodyplan` reference at Earth's numbers.
    const auto& animals=v["life"]["animals"].arr;
    CHECK(animals.size()==5);
    CHECK(animals[0]["niche"].str()=="grazer" && animals[0]["cover"].str()=="fur" && animals[0]["legPairs"].i64()==2);
    CHECK(animals[2]["niche"].str()=="flyer" && animals[2]["cover"].str()=="feathers");
    CHECK(animals[3]["niche"].str()=="crawler" && animals[3]["skeleton"].str()=="exo");
    const auto& plants=v["life"]["plants"].arr;
    CHECK(!plants.empty() && plants[0]["layer"].str()=="canopy" && plants[0]["leaf"].str()=="broad");
    CHECK(!v["life"]["biomes"].arr.empty());
    // The catalogue Earth (measured air and climate) agrees.
    const auto c=planet(R"({"planet":"earth"})");
    CHECK(stage(c)=="animals" && c["derived"]["pressurePa"]["source"].str()=="observed");
    CHECK(c["request"]["temperatureC"].i64()==15 && c["request"]["oxygenPermille"].i64()==210);
}

void solarSystem() {
    const auto mars=planet(R"({"planet":"mars"})");
    CHECK(stage(mars)=="subsurface" && mars["verdict"]["climate"].str()=="airless");
    // Mars from astronomy alone keeps a thin cold CO2 air (escape and carbonates).
    const auto derived=planet(R"({"planet":"mars","pressurePa":null,"carbonDioxidePpm":null,"oxygenPpm":null,"temperatureC":null,"bondAlbedo":null})");
    // Within a decade of the real 610 Pa (the shoreline calibration band 1e2-1e4 Pa).
    CHECK(value(derived,"pressurePa")>100 && value(derived,"pressurePa")<1e4);
    CHECK(value(derived,"surfaceK")<230 && stage(derived)!="animals");
    const auto venus=planet(R"({"planet":"venus"})");
    CHECK(stage(venus)=="none" && venus["verdict"]["climate"].str()=="runaway");
    const auto hot=planet(R"({"planet":"venus","pressurePa":null,"carbonDioxidePpm":null,"oxygenPpm":null,"temperatureC":null,"bondAlbedo":null,"oceanPermille":null})");
    // Too cool next to the real 737 K: the column has no sulfuric-acid clouds,
    // SO2 or far-wing CO2 continuum (a known miss in docs/validation.md).
    CHECK(value(hot,"surfaceK")>500 && value(hot,"pressurePa")>1e6);
}

void exoplanets() {
    for (const auto& e : ex::entries) {
        const auto v=planet(std::string(R"({"planet":")")+e.id+"\"}");
        CHECK(v["name"].str()==e.name);
        for (const auto& q : v["derived"].obj) CHECK(std::isfinite(q.second["value"].num()));
    }
    CHECK(planet(R"({"planet":"k2-18b"})")["verdict"]["surface"].str()=="envelope");
    CHECK(planet(R"({"planet":"lhs-1140b"})")["verdict"]["surface"].str()=="water-world");
    const auto t=planet(R"({"planet":"trappist-1e"})");
    CHECK(t["request"]["locked"].i64()==1 && t["request"]["redPermille"].i64()>800);
    // The same planet if it kept Earth's air: liquid water on the day side, producers.
    const auto kept=planet(R"({"planet":"trappist-1e","atmosphere":"retained"})");
    CHECK(kept["verdict"]["liquidWater"].boolean());
    // Near-infrared photosynthesis gathers more of a red dwarf's light.
    const auto ir=planet(R"({"planet":"trappist-1e","atmosphere":"retained","photosynthesisEdgeNm":1000})");
    CHECK(value(ir,"photosynthesisPermille")>value(kept,"photosynthesisPermille"));
    // Plants without oxygen yet: the reply shows the planet once the air carries animals.
    const auto k=planet(R"({"planet":"kepler-442b"})");
    CHECK(stage(k)=="plants" && k["future"]["life"]["stage"].str()=="animals");
}

bool hasTopic(const V& v,const std::string& topic) {
    for (const auto& w : v["why"].arr)
        if (w["topic"].str()==topic) return !w["because"].str().empty() && !w["sources"].arr.empty();
    return false;
}

// The conservative and optimistic habitable zones, and which one a planet is in.
void zones() {
    auto lean=[](const char* id) { return planet(std::string(R"({"planet":")")+id+R"(","biomes":false,"evolve":false,"future":false})"); };
    auto num=[](const V& v,const char* k) { return ex::reply::decimal(v[k].s); };
    const auto e=lean("earth")["zone"];
    CHECK(e["in"].str()=="conservative" && e["side"].str().empty());
    // Kopparapu et al. (2014), the Sun: 1.107 / 0.356 and 1.776 / 0.32 S_earth, 0.95-1.68 and 0.75-1.77 AU.
    CHECK(std::fabs(num(e["conservative"],"innerAU")-0.95)<0.01 && std::fabs(num(e["conservative"],"outerAU")-1.68)<0.015);
    CHECK(std::fabs(num(e["optimistic"],"innerAU")-0.75)<0.01 && std::fabs(num(e["optimistic"],"outerAU")-1.77)<0.015);
    struct Case { const char* id; const char* in; const char* side; };
    for (const Case& c : {Case{"mars","conservative",""},{"venus","outside","hot"},{"trappist-1d","optimistic","hot"},
                          {"trappist-1e","conservative",""},{"proxima-b","conservative",""}}) {
        const auto v=lean(c.id);
        CHECK(v["zone"]["in"].str()==c.in && v["zone"]["side"].str()==c.side && hasTopic(v,"zone"));
    }
    // The optimistic zone holds the conservative one for every star and mass of the fits.
    for (double t=2600;t<=7200;t+=100) for (double m : {0.1,1.0,5.0}) {
        CHECK(ex::detail::seff(ex::detail::recentVenus,t)>ex::detail::runawayEdge(m,t) && ex::detail::seff(ex::detail::earlyMars,t)<ex::detail::seff(ex::detail::maxGreenhouse,t));
    }
    const ex::detail::Zone z{1.1,0.36,1.78,0.32};
    CHECK(std::string(z.name(1.1))=="conservative" && std::string(z.name(1.2))=="optimistic" && std::string(z.side(1.2))=="hot");
    CHECK(std::string(z.name(0.34))=="optimistic" && std::string(z.side(0.34))=="cold" && std::string(z.name(0.3))=="outside");
}

// Smooth in each parameter: small steps, small changes (no lookups).
void smooth() {
    double last=0;
    for (int i=0;i<=30;++i) {
        const double a=0.99+i*0.01;
        const auto v=planet("{"+sunEarth+R"(,"semiMajorAU":)"+ex::number(a)+R"(,"biomes":false,"evolve":false})");
        const double T=value(v,"surfaceK");
        if (i) CHECK(T<=last+0.5 && last-T<6);
        last=T;
    }
    double g=0;
    for (int i=0;i<=20;++i) {
        const auto v=planet(R"({"starTemperatureK":5772,"semiMajorAU":1,"rotationHours":24,"massEarth":)"+ex::number(0.5+i*0.1)+R"(,"biomes":false,"evolve":false})");
        const double x=value(v,"gravityG");
        CHECK(x>g);
        g=x;
    }
}

// Phase 2: the radiative-convective column, heat transport, methane, solvents, reasons.
void science() {
    const auto e=planet("{"+sunEarth+R"(,"semiMajorAU":1,"biomes":false,"evolve":false})");
    // Earth: oxygen keeps methane at ~1.8 ppm; water life at Earth's pace; reasons with sources.
    CHECK(value(e,"methanePpm")>1.4 && value(e,"methanePpm")<2.3);
    CHECK(value(e,"bondAlbedo")>0.25 && value(e,"bondAlbedo")<0.33);
    CHECK(e["biochemistry"]["solvent"].str()=="water" && e["biochemistry"]["temperatureClass"].str()=="mesophile");
    // Earth's pace within the +-5 K of its untuned temperature (0.65 eV: ~8 % per K).
    CHECK(std::llabs(e["biochemistry"]["pacePermille"].i64()-1000)<500 && e["biochemistry"]["pigmentPeakNm"].i64()==636);
    for (const char* t : {"star","zone","body","air","water","climate","spin","methane","oxygen","life","biochemistry"}) CHECK(hasTopic(e,t));
    // Doubling CO2 with everything else held: a few kelvin of warming with the water-vapour feedback.
    const auto co2=[&](int ppm) { return value(planet("{"+sunEarth+R"(,"semiMajorAU":1,"pressurePa":101325,"oxygenPpm":209500,"carbonDioxidePpm":)"+
                                                      std::to_string(ppm)+R"(,"biomes":false,"evolve":false})"),"surfaceK"); };
    const double warming=co2(840)-co2(420);
    CHECK(warming>1.5 && warming<4.5);
    // A locked planet with air: the night side is colder than the mean, the substellar point warmer.
    const auto t=planet(R"({"planet":"trappist-1e","atmosphere":"retained","biomes":false,"evolve":false})");
    CHECK(value(t,"nightK")<value(t,"surfaceK") && value(t,"surfaceK")<value(t,"warmestK"));
    CHECK(hasTopic(t,"spin") && t["biochemistry"]["pigmentPeakNm"].i64()==1100);
    // An anoxic biosphere keeps hundreds of ppm of methane (the young Earth).
    CHECK(value(planet(R"({"planet":"kepler-442b","biomes":false,"evolve":false})"),"methanePpm")>100);
    // Mars: water only below ground; Venus: no solvent at all.
    CHECK(planet(R"({"planet":"mars"})")["biochemistry"]["solvent"].str()=="water-under-ice");
    CHECK(planet(R"({"planet":"venus"})")["biochemistry"]["solvent"].str()=="none");
    // Titan-like: cold, thick nitrogen air; water under the ice, methane lakes on top (speculative).
    const auto titan=planet(R"({"name":"Titan-like","starTemperatureK":5772,"starLuminositySun":1,"semiMajorAU":9.54,"massEarth":0.0225,)"
                            R"("radiusEarth":0.404,"rotationHours":382.7,"pressurePa":146700,"carbonDioxidePpm":1,"temperatureC":-179})");
    CHECK(titan["biochemistry"]["solvent"].str()=="water-under-ice" && titan["biochemistry"]["alternativeSolvent"].str()=="methane-ethane");
    // The same without water: methane-ethane is the only liquid.
    const auto dryTitan=planet(R"({"name":"dry Titan","starTemperatureK":5772,"starLuminositySun":1,"semiMajorAU":9.54,"massEarth":0.0225,)"
                               R"("radiusEarth":0.34,"waterOceans":0,"rotationHours":382.7,"pressurePa":146700,"carbonDioxidePpm":1,"temperatureC":-179})");
    CHECK(dryTitan["biochemistry"]["solvent"].str()=="methane-ethane" && dryTitan["biochemistry"]["speculative"].boolean());
    // Hydrogen in a thick CO2 air (early Mars, faint Sun): CO2-H2 pairs warm it by tens of kelvin.
    const char* young=R"({"name":"young Mars","starTemperatureK":5772,"starLuminositySun":0.75,"semiMajorAU":1.5237,"massEarth":0.1074,)"
                      R"("radiusEarth":0.532,"pressurePa":200000,"carbonDioxidePpm":940000,"oceanPermille":0,"surfaceAlbedo":0.2,"biomes":false,"evolve":false)";
    const auto noH2=planet(std::string(young)+"}"), withH2=planet(std::string(young)+R"(,"hydrogenPpm":60000})");
    CHECK(value(withH2,"surfaceK")-value(noH2,"surfaceK")>30 && value(withH2,"hydrogenPpm")==60000);
    // Keeping it: at 0.8 Gyr (bright young XUV) the escape is diffusion limited, Ramirez et al.
    // 2014's 1.6e13 f cm-2 s-1 for early Mars, ~90 times Earth's volcanic hydrogen to hold 6 %.
    // Under today's quiet Sun the XUV energy is the tighter limit.
    const auto early=planet(std::string(young)+R"(,"hydrogenPpm":60000,"ageGyr":0.8})");
    const double dl=1.6e13*0.06/1.06;
    std::printf("  young Mars, 6 %% H2: escape %.3g cm-2 s-1 (Ramirez et al. %.3g), supply %.0f x Earth, lasts %.2g Myr; today %.3g\n",
                value(early,"hydrogenEscape"),dl,value(early,"hydrogenSupplyEarth"),value(early,"hydrogenLifetimeMyr"),value(withH2,"hydrogenEscape"));
    CHECK(std::fabs(value(early,"hydrogenEscape")/dl-1)<0.1);
    CHECK(value(withH2,"hydrogenEscape")<value(early,"hydrogenEscape"));
    CHECK(!noH2["derived"].find("hydrogenEscape"));
    // Posed on an Earth: a cloudier sky cools it, busier volcanoes warm it and eat its oxygen, 1 changes nothing.
    const std::string plain=R"({"name":"made","starTemperatureK":5772,"starLuminositySun":1,"semiMajorAU":1,"massEarth":1,"radiusEarth":1,"rotationHours":24,"biomes":false,"evolve":false,"future":false)";
    const auto with=[&](const char* more) { return planet(plain+more+"}"); };
    const auto made=with("");
    CHECK(value(with(R"(,"cloudCover":0.8)"),"surfaceK")<value(made,"surfaceK")-3 && value(with(R"(,"cloudCover":0.1)"),"surfaceK")>value(made,"surfaceK")+3);
    const auto fiery=with(R"(,"volcanismEarth":5)");
    CHECK(value(fiery,"surfaceK")>value(made,"surfaceK")+3 && value(fiery,"oxygenPermille")<value(made,"oxygenPermille")/2);
    CHECK(value(with(R"(,"volcanismEarth":1)"),"surfaceK")==value(made,"surfaceK") && !made["derived"].find("volcanismEarth"));
}

// The planet through time: the young Sun is faint, life needs time, land waits
// for ozone, animals for oxygen, and the brightening Sun ends it all.
void ages() {
    const auto e=planet(R"({"planet":"earth","biomes":false,"evolve":false,"timeline":[0.5,2,4.57,7]})");
    const auto& t=e["timeline"].arr;
    CHECK(t.size()==4);
    CHECK(t[0]["luminositySun"].num()>0.7 && t[0]["luminositySun"].num()<0.76 && t[0]["verdict"]["stage"].str()=="none");
    CHECK(t[1]["verdict"]["stage"].str()=="plants" && t[1]["life"]["plants"].arr.size()==1 &&
          t[1]["life"]["plants"].arr[0]["layer"].str()=="aquatic");
    CHECK(t[2]["verdict"]["stage"].str()=="animals" && t[2]["life"]["animals"].arr.size()==5);
    CHECK(t[3]["verdict"]["climate"].str()=="runaway" && t[3]["verdict"]["stage"].str()=="none");
    // One age on its own: measured surface values are of today, so they are derived then.
    const auto young=planet(R"({"planet":"earth","atAgeGyr":3,"biomes":false,"evolve":false})");
    CHECK(young["derived"]["pressurePa"]["source"].str()=="derived" && value(young,"oxygenPermille")<20);
    // A red dwarf hardly changes over billions of years.
    const auto p=planet(R"({"planet":"proxima-b","biomes":false,"evolve":false,"timeline":[2,8]})");
    CHECK(std::fabs(p["timeline"].arr[1]["luminositySun"].num()/p["timeline"].arr[0]["luminositySun"].num()-1)<0.01);
    // Past its main sequence the star is a giant.
    CHECK(planet(R"({"planet":"kepler-452b","atAgeGyr":12,"biomes":false})")["verdict"]["climate"].str()=="giant-star");
}

// Phase 2: the liquids and habitats of each planet, a formula and a link
// behind every number, the levers that would change the verdict, and real
// planets in every other method.
plugins::Result call(const char* method,const std::string& args,bool expected=true) {
    plugins::Result result;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (result.ok!=expected) std::cerr<<method<<" "<<args<<" -> "<<result.error<<"\n";
    CHECK(result.ok==expected);
    return result;
}
const V* habitat(const V& v,const std::string& where) {
    for (const auto& h : v["biochemistry"]["habitats"].arr) if (h["where"].str()==where) return &h;
    return nullptr;
}
void phase2() {
    // Earth: water first among the liquids, its surface the habitat.
    const auto e=planet(R"({"planet":"earth","biomes":false,"evolve":false})");
    CHECK(e["biochemistry"]["solvents"].arr[0]["id"].str()=="water" && e["biochemistry"]["solvents"].arr[0]["rankPermille"].i64()==1000);
    CHECK(habitat(e,"surface") && (*habitat(e,"surface"))["knownLife"].boolean());
    // Every derived number says how; observed ones link to the catalogue page; sources have DOIs.
    CHECK(e["derived"]["greenhouseK"]["how"].str().find("T_surface")!=std::string::npos);
    CHECK(e["derived"]["starTemperatureK"]["link"].str().find("nssdc.gsfc.nasa.gov")!=std::string::npos);
    CHECK(e["derived"]["fluxEarth"]["how"].str().find("L / a^2")!=std::string::npos);
    CHECK(!e["references"].arr.empty() && e["references"].arr[0]["link"].str().rfind("https://",0)==0);
    for (const auto& w : e["why"].arr) CHECK(w["links"].arr.size()<=w["sources"].arr.size());
    // Mars: liquid water only under kilometres of ice, kept liquid by internal heat.
    const auto m=planet(R"({"planet":"mars","biomes":false,"evolve":false})");
    const auto* under=habitat(m,"subsurface");
    CHECK(under && (*under)["depthKm"].num()>1 && (*under)["depthKm"].num()<20 && value(m,"heatFluxMilliW")<87);
    // Venus: a temperate layer in the clouds near 1 bar, but sulfuric acid with no free water.
    const auto v=planet(R"({"planet":"venus","biomes":false,"evolve":false})");
    const auto* clouds=habitat(v,"clouds");
    CHECK(clouds && (*clouds)["solvent"].str()=="sulfuric-acid" && (*clouds)["speculative"].boolean());
    CHECK(value(v,"cloudDeckPa")>2e4 && value(v,"cloudDeckPa")<3e5 && !habitat(v,"surface"));
    // K2-18 b: no surface; a hycean ocean is a hypothesis with its rebuttals cited.
    const auto k=planet(R"({"planet":"k2-18b","biomes":false,"evolve":false})");
    const auto* hy=habitat(k,"under-envelope");
    CHECK(hy && (*hy)["speculative"].boolean() && (*hy)["sources"].arr.size()==3);
    CHECK(k["biochemistry"]["chemistry"].str().find("No surface")==0);
    CHECK(k["derived"]["ageGyr"]["how"].str().find("Guinan")!=std::string::npos);
    CHECK(k["derived"]["xuvNowEarth"]["how"].str().find("Rukdee")!=std::string::npos);
    // The hycean hypothesis, posed: only the hydrogen layer is given. The ocean's
    // temperature, the liquid window of the layer and the life come out of the model:
    // a hot ocean of microbes, no oxygen in hydrogen, every habitat speculative.
    const auto hc=planet(R"({"planet":"k2-18b","hycean":true,"biomes":false,"evolve":false})");
    CHECK(hc["verdict"]["surface"].str()=="hycean" && hc["derived"]["pressurePa"]["source"].str()=="assumed");
    CHECK(hc["verdict"]["liquidWater"].boolean() && hc["verdict"]["stage"].str()=="microbial");
    CHECK(value(hc,"oxygenPermille")==0 && hc["biochemistry"]["speculative"].boolean());
    CHECK(value(hc,"hyceanLiquidMinPa")>=1e4 && value(hc,"hyceanLiquidMaxPa")>value(hc,"hyceanLiquidMinPa") && value(hc,"hyceanLiquidMaxPa")<1e7);
    for (const auto& h : hc["biochemistry"]["habitats"].arr) CHECK(h["speculative"].boolean());
    // The gases a spectrum sees come from the mass, light and heat, not from JWST:
    // a metal-rich hydrogen air with methane; the ocean takes up ammonia.
    CHECK(value(k,"envelopeMetallicity")>10 && value(k,"envelopeMetallicity")<200);
    CHECK(value(k,"spectrumMethanePpm")>1e3 && value(k,"quenchCarbonK")>800);
    CHECK(value(hc,"spectrumAmmoniaPpm")<value(k,"spectrumAmmoniaPpm") && value(hc,"liquidOceanKm")>10);
    // Too thick a layer boils the ocean.
    CHECK(!planet(R"({"planet":"k2-18b","hycean":true,"pressurePa":3000000,"biomes":false,"evolve":false})")["verdict"]["liquidWater"].boolean());
    // A dry Titan: liquid methane-ethane at the surface, ranked below water would be.
    const auto t=planet(R"({"name":"dry Titan","starTemperatureK":5772,"starLuminositySun":1,"semiMajorAU":9.54,"massEarth":0.0225,)"
                        R"("radiusEarth":0.34,"waterOceans":0,"rotationHours":382.7,"pressurePa":146700,"carbonDioxidePpm":1,"temperatureC":-179})");
    const auto* lake=habitat(t,"surface");
    CHECK(lake && ((*lake)["solvent"].str()=="methane" || (*lake)["solvent"].str()=="ethane") && (*lake)["speculative"].boolean());
    // Levers: TRAPPIST-1 e is frozen and dry; more water or a kept air would change that.
    const auto l=planet(R"({"planet":"trappist-1e","biomes":false,"evolve":false,"levers":true})");
    bool water=false, air=false;
    for (const auto& c : l["levers"]["changes"].arr) {
        if (c["key"].str()=="waterOceans" && c["to"].num()>1) water=true;
        if (c["key"].str()=="atmosphere" && c["stage"].str()!="none") air=true;
    }
    CHECK(water && air);
    // Real planets in other methods: every catalogue planet goes through `world`.
    for (const auto& entry : ex::entries) {
        const auto r=plugins::json::parseOr(call("world",std::string(R"({"planet":")")+entry.id+R"(","generations":32})").data);
        CHECK(r["exoplanet"]["name"].str()==entry.name);
        dumped+=std::string(entry.id)+" world "+r["status"].str()+" "+r["exoplanet"]["climate"].str()+"\n";
    }
    const auto f=plugins::json::parseOr(call("world",R"({"planet":"toi-700d","generations":32})").data);
    CHECK(f["exoplanet"]["stage"].str()=="plants" && f["status"].str()!="living");
    // An explicit key wins over the planet's; catalogue values can be given inline.
    call("plantplan",R"({"planet":"kepler-442b","temperatureC":20})");
    call("bodyplan",R"({"exoplanet":{"planet":"earth","semiMajorAU":1.05}})");
    call("world",R"({"planet":"pandora"})",false);
    call("world",R"({"planet":"earth","exoplanet":{"planet":"mars"}})",false);
}

// Catalogue errors: every number gets a spread, the verdicts a share of the samples.
void spread() {
    const std::string req=R"({"planet":"trappist-1e","biomes":false,"evolve":false,"future":false,"uncertainty":32})";
    const auto v=planet(req);
    const auto& u=v["uncertainty"];
    CHECK(u["samples"].i64()==32 && u["inputs"].arr.size()==8 && u["fixed"].arr.empty());
    // Deterministic: the same request, the same bytes (threads only change the order of work).
    CHECK(invoke(req).data==plugins::json::dump(v));
    const auto& t=v["derived"]["surfaceK"];
    CHECK(t["low"].num()<t["high"].num() && t["low"].num()<=u["quantities"]["surfaceK"]["median"].num());
    CHECK(u["quantities"]["surfaceK"]["low95"].num()<=t["low"].num() && t["high"].num()<=u["quantities"]["surfaceK"]["high95"].num());
    // The flux spread follows the luminosity and orbit errors (~3 %).
    const auto& f=u["quantities"]["fluxEarth"];
    CHECK(f["high"].num()/f["low"].num()>1.02 && f["high"].num()/f["low"].num()<1.15);
    int64_t climates=0;
    for (const auto& [k,n] : u["climatePermille"].obj) climates+=n.i64();
    CHECK(std::abs(climates-1000)<=3);
    // Earth's values carry no error: no spread at all.
    const auto e=planet(R"({"planet":"earth","biomes":false,"evolve":false,"future":false,"uncertainty":16})");
    CHECK(e["uncertainty"]["inputs"].arr.empty());
    CHECK(e["derived"]["surfaceK"]["low"].num()==e["derived"]["surfaceK"]["high"].num());
    CHECK(e["uncertainty"]["stagePermille"]["animals"].i64()==1000);
    // Only m sin i measured: the inclination is sampled, the true mass spreads upward.
    const auto p=planet(R"({"planet":"proxima-b","biomes":false,"evolve":false,"future":false,"uncertainty":32})");
    CHECK(p["uncertainty"]["inputs"].arr.back()["key"].str()=="inclination");
    const auto& m=p["uncertainty"]["quantities"]["massEarth"];
    CHECK(m["median"].num()>1.1 && m["high95"].num()>2);
    // A request value replaces the catalogue's and drops its error; errors can be given.
    const auto r=planet(R"({"planet":"trappist-1e","biomes":false,"evolve":false,"future":false,"uncertainty":16,"massEarth":0.7,)"
                        R"("errors":{"ageGyr":null,"radiusEarth":[0.02,0.05]}})");
    std::string keys;
    for (const auto& x : r["uncertainty"]["inputs"].arr) keys+=x["key"].str()+",";
    CHECK(keys.find("massEarth")==std::string::npos && keys.find("ageGyr")==std::string::npos);
    CHECK(r["uncertainty"]["fixed"].arr.size()==2 && r["uncertainty"]["inputs"].arr.back()["plus"].num()==0.05);
    // A luminosity without a published error takes it from the radius and temperature.
    const auto k=planet(R"({"planet":"kepler-452b","biomes":false,"evolve":false,"future":false,"uncertainty":16})");
    bool propagated=false;
    for (const auto& x : k["uncertainty"]["inputs"].arr)
        if (x["key"].str()=="starLuminositySun") propagated=x["how"].str().rfind("propagated",0)==0 && x["plus"].num()>0.2;
    CHECK(propagated);
    invoke(R"({"planet":"earth","uncertainty":8})",false);
    invoke(R"({"planet":"earth","errors":{"pressurePa":1}})",false);
    invoke(R"({"planet":"earth","errors":{"massEarth":-1}})",false);
}

// Tidal heating (ExoplanetTide.h) against Barr, Dobos & Kiss 2018: their Io benchmark and their
// TRAPPIST-1 table (Wang et al. 2017 masses, radii, periods and eccentricities).
void tides() {
    namespace td=aiverse::genesis::tide;
    const double me=5.9722e24, re=6.371e6, day=86400;
    const auto io=td::equilibrium({8.93e22,1821e3,1.769*day,0.0041});
    CHECK(io.stable && std::fabs(io.mantleK-1671)<10 && std::fabs(io.fluxW/0.38-1)<0.1);
    struct Row { const char* name; double m, r, p, e, barr; };
    const Row rows[]={{"b",0.79,1.086,1.5108739,0.019,2.68},{"c",1.63,1.056,2.421818,0.014,1.32},
                      {"d",0.33,0.772,4.04982,0.003,0.16},{"e",0.24,0.918,6.099570,0.007,0.18},
                      {"f",0.36,1.045,9.20648,0.011,0.14},{"g",0.566,1.127,12.35281,0.003,0}};
    std::printf("  tides: Io %.0f K %.3f W/m2 (Barr et al. 1671 K 0.38)",io.mantleK,io.fluxW);
    for (const auto& row : rows) {
        const auto t=td::equilibrium({row.m*me,row.r*re,row.p*day,row.e});
        if (row.barr==0) CHECK(!t.stable && t.fluxW==0);   // no equilibrium, as in theirs
        else CHECK(t.stable && std::fabs(t.fluxW/row.barr-1)<0.2);
        std::printf(", %s %.2f (%.2f)",row.name,t.fluxW,row.barr);
    }
    std::printf("\n");
    // Through the method: TRAPPIST-1 e on Wang's eccentricity is heated, on a circular orbit not.
    const auto hot=planet(R"({"planet":"trappist-1e","eccentricity":0.007,"biomes":false,"evolve":false})");
    const auto cold=planet(R"({"planet":"trappist-1e","biomes":false,"evolve":false})");
    CHECK(value(hot,"tidalHeatMilliW")>50 && value(hot,"mantleK")>1600);
    std::printf("  TRAPPIST-1 e, e = 0.007: heat %g = %g + tidal %g mW/m2, mantle %g K\n",value(hot,"heatFluxMilliW"),value(cold,"heatFluxMilliW"),value(hot,"tidalHeatMilliW"),value(hot,"mantleK"));
    CHECK(std::fabs(value(hot,"heatFluxMilliW")-value(cold,"heatFluxMilliW")-value(hot,"tidalHeatMilliW"))<0.01*value(hot,"heatFluxMilliW"));
    CHECK(!cold["derived"].find("tidalHeatMilliW"));
    CHECK(hot["derived"]["tidalHeatMilliW"]["how"].str().find("Maxwell")!=std::string::npos);
    // Earth spins: no tidal heat from its orbit.
    CHECK(!planet(R"({"planet":"earth","biomes":false,"evolve":false})")["derived"].find("tidalHeatMilliW"));
}

// Tides inside an ice shell (tide::shellTide, tide::shell) against the S21 study's ice
// dissipation (docs/shell/README.md: the range over salts and four ice viscosities).
void shellTides() {
    namespace td=aiverse::genesis::tide;
    const double pi=3.14159265358979323846;
    const td::Body eu{4.7998e22,1560.8e3,2*pi/2.0478e-5,0.0094}, en{1.08022e20,252.1e3,2*pi/5.307e-5,0.0047};
    auto gw=[&](const td::Body& b,double d,double ts) { return td::shellTide(b,d,ts)*4*pi*b.radiusM*b.radiusM/1e9; };
    struct Row { const td::Body* b; double km, ts, lo, hi; };
    const Row rows[]={{&eu,19,100,8.10,320.02},{&eu,29,100,9.66,632.33},{&en,14,75,0.02,1.77},{&en,20,75,0.01,1.24},{&en,26,75,0.01,0.94}};
    std::printf("  ice shell tides (S21 range):");
    for (const auto& r : rows) {
        const double p=gw(*r.b,r.km*1e3,r.ts);
        std::printf(" %.0f km %.3g GW (%.3g-%.3g)",r.km,p,r.lo,r.hi);
        CHECK(p>=r.lo && p<=r.hi);
    }
    // Europa's own shell: thinner than without its tide, in the 15-30 km of current estimates.
    const auto sh=td::shell(eu,0.008,100);
    std::printf("; Europa shell %.1f km with %.1f mW/m2 in the ice (%.1f km without)\n",sh.thicknessM/1e3,sh.tideW*1e3,2.5*173.15/0.008/1e3);
    CHECK(sh.thicknessM>15e3 && sh.thicknessM<30e3 && sh.thicknessM<2.5*173.15/0.008 && sh.tideW>0);
    // The balance holds: conducted heat = basal + shell heat.
    CHECK(std::fabs(2.5*173.15/sh.thicknessM-0.008-sh.tideW)<1e-6);
    // A circular orbit or a thawed surface: none.
    CHECK(td::shellTide({eu.massKg,eu.radiusM,eu.periodS,0},20e3,100)==0 && td::shellTide(eu,20e3,280)==0);
    // Through the method: a small frozen locked planet on an eccentric orbit; its shell is thinner
    // than conduction of the rock's heat alone would make it.
    const auto ice=planet(R"({"planet":"trappist-1g","semiMajorAU":0.08,"massEarth":0.1,"radiusEarth":0.6,"eccentricity":0.05,"biomes":false,"evolve":false})");
    const double ts=value(ice,"surfaceK"), q=value(ice,"heatFluxMilliW")/1000, km=value(ice,"iceShellKm");
    std::printf("  frozen eccentric planet: %.3g mW/m2 in the ice, shell %.3g km (%.3g km from the rock's heat alone)\n",value(ice,"shellTidalMilliW"),km,2.5*(273.15-ts)/q/1000);
    CHECK(value(ice,"shellTidalMilliW")>0 && km<2.5*(273.15-ts)/q/1000);
    CHECK(!planet(R"({"planet":"trappist-1g","biomes":false,"evolve":false})")["derived"].find("shellTidalMilliW"));
}

// One reply, one planet: its parts must not contradict each other (docs/exoplanet.md, "One planet, one answer").
void agreement() {
    auto lean=[](const std::string& keys) { return planet("{"+keys+R"(,"biomes":false,"evolve":false,"future":false})"); };
    auto note=[](const V& v,const char* words) { for (const auto& n : v["notes"].arr) if (n.str().find(words)!=std::string::npos) return true; return false; };
    // Weathering stops with the last liquid water: it cannot take the air below the triple point.
    const auto t=lean(R"("planet":"teegarden-b")");
    CHECK(std::fabs(value(t,"pressurePa")-611)<0.5 && t["verdict"]["climate"].str()=="airless" && !t["verdict"]["liquidWater"].boolean() && note(t,"triple point"));
    // The night side: eps^1/4 of the mean (Cowan & Agol 2011), never 0 K under an air; the sphere's
    // average is that of the same field, and the heat of the two halves adds up.
    for (const char* id : {"toi-700d","trappist-1e","proxima-b","lhs-1140b"}) {
        const auto v=lean(std::string(R"("planet":")")+id+"\"");
        CHECK(value(v,"nightK")>50 && value(v,"nightK")<value(v,"surfaceK") && value(v,"areaMeanK")<=value(v,"surfaceK") && value(v,"areaMeanK")>value(v,"nightK"));
    }
    for (double bar : {1e-4,0.01,0.3,1.0,10.0,100.0}) {
        const double e=ex::detail::nightShare(1,bar*1e5,240), f=ex::detail::redistribution(1,bar*1e5,240), area=ex::detail::lockedArea(1,bar*1e5,240);
        CHECK(std::fabs(2.0/3-5.0/12*e-f)<1e-12);
        double sum=0, heat=0, disc=0;
        const int n=20000;
        for (int i=0;i<n;++i) { const double mu=(i+0.5)/n, day=e/4+(1-e)*mu; sum+=0.5*(std::pow(4*day,0.25)+std::pow(e,0.25))/n; heat+=0.5*(day+e/4)/n; disc+=2*mu*day/n; }
        CHECK(std::fabs(heat-0.25)<1e-6 && std::fabs(disc-f)<1e-6 && std::fabs(sum-area)<1e-4);
    }
    // Where the sea is open only on the day side, water plants live there although the mean is below freezing.
    const auto sea=lean(R"("planet":"trappist-1f","waterOceans":400)");
    CHECK(sea["request"]["temperatureC"].i64()<-2 && stage(sea)=="plants");
    bool aquatic=false;
    for (const auto& x : sea["life"]["plants"].arr) aquatic=aquatic || (x["layer"].str()=="aquatic" && x["viable"].boolean());
    CHECK(aquatic);
    // The climate and the `water` key read the density with the same curves; water that density only allows is not assumed.
    for (const auto& e : ex::entries) {
        const auto v=lean(std::string(R"("planet":")")+e.id+R"(","water":true)");
        const auto* w=v["water"]["density"].find("waterPermille");
        if (!w) continue;
        CHECK(std::fabs(std::min(w->num(),500.0)-value(v,"waterMassAllowedPermille"))<0.01*std::max(w->num(),1.0));
        CHECK(value(v,"waterMassPermille")==0 || std::fabs(value(v,"waterMassPermille")-value(v,"waterMassAllowedPermille"))<1e-9);
        if (v["water"]["density"]["verdict"].str()=="rock-suffices") CHECK(value(v,"waterMassPermille")==0);
    }
    const auto f=lean(R"("planet":"trappist-1f")");
    CHECK(value(f,"waterMassPermille")==0 && value(f,"waterMassAllowedPermille")>30 && note(f,"less iron"));
    // A planet that has frozen dry holds no biosphere any more; one with an ocean under its ice does.
    const auto b=lean(R"("planet":"trappist-1e","biosphere":true)");
    CHECK(stage(b)=="none" && b["biosphere"]["window"]["endGyr"].num()<7.6);
    for (const auto& h : b["biosphere"]["hypotheses"].arr) CHECK(h["steps"].arr[0]["byAge"].num()==0);
    // Venus: the vapour measured in its air, ~1e-5 oceans. Without the measurement the escape of its steam air gives nearly none.
    const auto venus=lean(R"("planet":"venus")");
    CHECK(value(venus,"waterOceans")>1e-6 && value(venus,"waterOceans")<1e-4);
    const auto bare=lean(R"("planet":"venus","waterVapourPpm":null)");
    std::printf("  Venus: %.2g oceans measured, %.2g from the escape of its steam air\n",value(venus,"waterOceans"),value(bare,"waterOceans"));
    CHECK(value(bare,"waterOceans")<0.3);
    // Mars at other ages passes through the air measured today.
    const double before=value(lean(R"("planet":"mars","atAgeGyr":4.5)"),"pressurePa"), after=value(lean(R"("planet":"mars","atAgeGyr":4.64)"),"pressurePa");
    CHECK(before>610 && after<610 && before<700 && after>550);
    CHECK(value(lean(R"("planet":"mars","atAgeGyr":1)"),"pressurePa")>3*610);
    // `retained` next to a measured pressure says that it does nothing.
    CHECK(note(lean(R"("planet":"mars","atmosphere":"retained")"),"changes nothing") && !note(lean(R"("planet":"proxima-b","atmosphere":"retained")"),"changes nothing"));
    // Trace oxygen: the photochemistry's stands next to that of photosynthesis.
    const auto p=lean(R"("planet":"proxima-b","lifeless":true)");
    CHECK(value(p,"oxygenChemistryPermille")>100*value(p,"oxygenPermille") && value(p,"oxygenChemistryPermille")<2 && note(p,"not a sign of life"));
    CHECK(std::fabs(value(p,"oxygenChemistryPermille")/1000/p["lifeless"]["gases"]["o2"]["living"].num()-1)<0.01);
    // A temperature is a balance, never the end of the search (40 K, 420 K). Far out CO2 freezes onto
    // the ground instead of cooling it without end: no more in the air than is saturated over it.
    const auto far=lean(R"("planet":"kepler-442b","semiMajorAU":0.818,"periodDays":null)");
    const double cold=value(far,"surfaceK"), left=value(far,"pressurePa")*value(far,"carbonDioxidePpm")*1e-6;
    std::printf("  Kepler-442 b at twice its distance: %.0f K, %.3g Pa of CO2 left in the air\n",cold,left);
    CHECK(far["verdict"]["climate"].str()=="frozen" && cold>150 && cold<250 && left<=ex::column::detail::frostCo2Pa(cold)*1.01 && note(far,"freezes onto the ground"));
    CHECK(std::fabs(ex::column::detail::frostCo2(ex::column::detail::frostCo2Pa(180))-180)<1e-6);
    // A thin wet planet a little brighter than TRAPPIST-1 e: the edge of the steam
    // (273 K at 611 Pa) is not its balance; weathering leaves some kPa of CO2.
    const auto e=lean(R"("planet":"trappist-1e","starTemperatureK":2599.4928,"starLuminositySun":0.00057,"starRadiusSun":0.11907,"starMassSun":0.08847,"ageGyr":5.19722,"semiMajorAU":0.02901,"massEarth":0.66951,"radiusEarth":0.90276,"eccentricity":0)");
    CHECK(e["verdict"]["climate"].str()=="temperate" && value(e,"pressurePa")>3000 && value(e,"surfaceK")<260);
    // Thin air keeps its clouds, so an Earth with less air is cooler, not hotter (Paradise et al. 2021).
    double before2=1e9;
    for (int share : {1000,300,100,50,20}) {
        const auto v=lean(R"("planet":"earth","atAgeGyr":4.56,"volatilesPermille":)"+std::to_string(share));
        CHECK(value(v,"surfaceK")<=before2+0.5 && value(v,"surfaceK")>265 && value(v,"bondAlbedo")>0.25);
        before2=value(v,"surfaceK");
    }
}

// The young star's bright phase (early() in Exoplanet.h): how long a planet below the runaway
// edge today sat above it, against Bourrier et al. 2017 (BHAC15 tracks, TRAPPIST-1, their
// Table 3: the age each planet entered the habitable zone for an inner edge of 1.5 or 0.84
// S_earth) and Barnes et al. 2016 (Proxima b, 169 +- 13 Myr; ~1 ocean per 10 Myr or faster).
void young() {
    namespace d=ex::detail;
    const double age=7.6, ms=0.0898;
    struct Row { double s, sync, nonsync; };   // flux today (Luger et al. 2017), Myr (0: not listed)
    const Row rows[]={{1.143,461,0},{0.662,211,494},{0.382,107,218},{0.258,65,135},{0.165,33,67}};
    std::printf("  young runaway, TRAPPIST-1 (Bourrier et al. 2017):");
    for (const auto& r : rows) for (int k=0;k<2;++k) {
        const double edge=k==0 ? 1.5 : 0.84, ref=k==0 ? r.sync : r.nonsync;
        if (ref==0) continue;
        // Exit age with a fixed edge: scan the track like early().
        double lt=7.0;
        const double now=d::trackAt(ex::tracks::logL,ms,std::log10(age*1e9));
        while (lt<10 && r.s*std::pow(10.0,d::trackAt(ex::tracks::logL,ms,lt)-now)>edge) lt+=0.001;
        const double myr=std::pow(10.0,lt)/1e6;
        std::printf(" %.0f (%.0f)",myr,ref);
        CHECK(std::fabs(myr/ref-1)<0.2);
    }
    std::printf("\n");
    // Steam escape (Luger & Barnes 2015): weak XUV leaves oxygen behind and hydrogen diffuses
    // through it, 5.35 bar of O2 per Myr on an Earth (their eq 15); strong XUV drags oxygen along.
    {
        const auto weak=d::steamEscape(1e-4,1,1), strong=d::steamEscape(10,1,1);
        const double o2BarMyr=weak.diffusion*8*1.6735e-27*9.82*3.15576e13/1e5;
        std::printf("  steam escape: O2 %.2f bar/Myr in the diffusion limit (Luger & Barnes 5.35); drag at 10 W/m2 %d\n",o2BarMyr,int(strong.drag));
        CHECK(!weak.drag && weak.hydrogen==weak.reference && std::fabs(o2BarMyr/5.35-1)<0.03);
        CHECK(strong.drag && strong.hydrogen<strong.reference);
        // Their eq 15 scales as M^2 R^-4 through g: twice the mass, same radius: four times.
        CHECK(std::fabs(d::steamEscape(1e-4,2,1).diffusion/weak.diffusion-2)<1e-9);
    }
    const auto px=planet(R"({"planet":"proxima-b","biomes":false,"evolve":false})");
    const double myr=value(px,"youngRunawayMyr"), lost=value(px,"youngWaterLossOceans"), cap=value(px,"youngWaterLossCapacityOceans");
    std::printf("  Proxima b: %.0f Myr above the runaway edge (Barnes et al. 169 +- 13), loses %.3g oceans (capacity %.3g, %.0f Myr diffusion limited); water %g\n",
                myr,lost,cap,value(px,"youngDiffusionMyr"),value(px,"waterOceans"));
    CHECK(std::fabs(myr-169)<2*13 && cap/myr*10>1 && lost<=cap);
    CHECK(value(px,"waterOceans")>0);   // off by default
    const auto dry=planet(R"({"planet":"proxima-b","youngWaterLoss":true,"biomes":false,"evolve":false})");
    CHECK(value(dry,"waterOceans")==0 && stage(dry)=="none");
    // Earth never ran away; Venus still is (the runaway branch handles it): neither reports a young phase.
    CHECK(!planet(R"({"planet":"earth","biomes":false,"evolve":false})")["derived"].find("youngRunawayMyr"));
    CHECK(!planet(R"({"planet":"venus","biomes":false,"evolve":false})")["derived"].find("youngRunawayMyr"));
    // The lever names it where it changes the verdict.
    const auto l=planet(R"({"planet":"proxima-b","biomes":false,"evolve":false,"levers":true})");
    bool lever=false;
    for (const auto& c : l["levers"]["changes"].arr) if (c["key"].str()=="youngWaterLoss") lever=true;
    CHECK(lever);
}

// Flares (Exoplanet.h, flare::): superflare rates of the catalogue's flare stars against the
// published ones, and the dose against Proxima b (90 % ozone in 5 years, Howard et al. 2018).
void flares() {
    const auto px=planet(R"({"planet":"proxima-b","biomes":false,"evolve":false})");
    const auto te=planet(R"({"planet":"trappist-1e","biomes":false,"evolve":false})");
    const auto tb=planet(R"({"planet":"trappist-1d","biomes":false,"evolve":false})");
    std::printf("  flares: Proxima %.1f superflares/yr (Howard et al. 5.2 +0.2 -3.0), ozone %.0f permille; TRAPPIST-1 %.1f/yr (Glazer et al. 4.2 +1.9 -0.2), "
                "e dose %.2g ozone %.0f, d dose %.2g ozone %.0f\n",value(px,"flareSuperPerYear"),value(px,"flareOzoneLossPermille"),value(te,"flareSuperPerYear"),
                value(te,"flareDoseProxima"),value(te,"flareOzoneLossPermille"),value(tb,"flareDoseProxima"),value(tb,"flareOzoneLossPermille"));
    CHECK(std::fabs(value(px,"flareDoseProxima")-1)<1e-9 && std::fabs(value(px,"flareOzoneLossPermille")-900)<1e-6);
    CHECK(value(px,"flareSuperPerYear")>2.2 && value(px,"flareSuperPerYear")<8);
    CHECK(value(te,"flareSuperPerYear")>3 && value(te,"flareSuperPerYear")<6.1);
    // Closer in, more of the same flares: d gets more than e; e less than Proxima b.
    CHECK(value(tb,"flareDoseProxima")>value(te,"flareDoseProxima") && value(te,"flareDoseProxima")<1);
    // Stars without a measured flare frequency report none.
    CHECK(!planet(R"({"planet":"earth","biomes":false,"evolve":false})")["derived"].find("flareDoseProxima"));
}

// The ends of the temperature searches are not climates: a dry hot planet and one cold enough to freeze its CO2.
void searchEnds() {
    for (const char* q : {R"({"starTemperatureK":6200,"starRadiusSun":1.26,"starMassSun":1.2,"periodDays":5.5,"minimumMassEarth":4.13,"biomes":false,"evolve":false,"future":false})",
                          R"({"starTemperatureK":3518,"starRadiusSun":0.87,"starMassSun":0.6,"periodDays":12.7,"radiusEarth":1.014,"massEarth":1.05,"biomes":false,"evolve":false,"future":false})",
                          R"({"starTemperatureK":3159,"starRadiusSun":0.12,"starMassSun":0.164,"semiMajorAU":0.1264,"minimumMassEarth":2.31,"biomes":false,"evolve":false,"future":false})",
                          R"({"starTemperatureK":4340,"starRadiusSun":0.55,"starMassSun":0.57,"semiMajorAU":0.64,"radiusEarth":1.64,"massEarth":3.33,"biomes":false,"evolve":false,"future":false})"}) {
        const auto r=planet(q);
        const double t=value(r,"surfaceK"), teq=value(r,"equilibriumK");
        CHECK(t>teq-3 && t<teq+900);
    }
}

// What one sets is what one gets, up to what the body can hold (inventoryNow).
void inventory() {
    const auto body=[](double mass,double radius,double au,double water,double air) {
        char s[400]; std::snprintf(s,sizeof s,R"({"starTemperatureK":5772,"starLuminositySun":1,"starMassSun":1,"ageGyr":4.5,"semiMajorAU":%g,"massEarth":%g,"radiusEarth":%g,"waterOceans":%g,"volatilesPermille":%g,"inventoryNow":true})",au,mass,radius,water,air);
        return planet(s);
    };
    const auto dry=body(.3,.91,1,0,1000);           // light for its size: water by its density, none by what is asked
    CHECK(value(dry,"oceanPermille")==0 && value(dry,"waterOceans")==0 && dry["verdict"]["surface"].str()=="rocky" && value(dry,"pressurePa")>1000);
    CHECK(value(dry,"pressurePa")<=1.51*101325*value(dry,"gravityG")*value(dry,"gravityG"));      // nor does its rock breathe out nine atmospheres instead of one
    const auto wet=body(1,1,1,1,1000);
    CHECK(value(wet,"oceanPermille")>600 && value(wet,"pressurePa")>9e4 && value(wet,"waterHeldOceans")>10 && value(wet,"volatilesHeldPermille")>2000);
    const auto small=body(.0012,.13,1,1,1000);      // warm and small: neither stays, and the reply says so
    CHECK(value(small,"waterHeldOceans")==0 && value(small,"volatilesHeldPermille")==0 && value(small,"oceanPermille")==0 && value(small,"pressurePa")<1);
    const auto cold=body(.0012,.13,9,.05,1000);     // the same far from the star keeps its ice
    CHECK(value(cold,"waterHeldOceans")>.05 && value(cold,"oceanPermille")>300 && !cold["verdict"]["liquidWater"].boolean());
    invoke(R"({"planet":"earth","inventoryNow":1})",false);
}

void errors() {
    invoke(R"({"planet":"pandora"})",false);
    invoke(R"({"planet":"earth","eccentricity":1.5})",false);
    invoke(R"({"planet":"earth","colour":1})",false);
    invoke(R"({"planet":"earth","youngWaterLoss":1})",false);
    invoke(R"({"starTemperatureK":5772,"massEarth":1})",false);
    invoke(R"({"planet":"earth","timeline":[30]})",false);
    invoke(R"({"planet":"earth","atAgeGyr":-1})",false);
    CHECK(ex::reply::decimal("1.055")==1.055 && ex::reply::decimal("-2.5e-3")==-0.0025 && ex::reply::decimal("7")==7);
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    earth();
    solarSystem();
    exoplanets();
    zones();
    smooth();
    science();
    ages();
    phase2();
    tides();
    shellTides();
    agreement();
    flares();
    young();
    spread();
    searchEnds();
    inventory();
    errors();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
    std::cout<<"exoplanet ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
