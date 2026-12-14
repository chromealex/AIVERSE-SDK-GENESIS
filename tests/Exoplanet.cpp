// Real planets from catalogue values (src/Exoplanet.h, method `exoplanet`):
// Earth's astronomy alone gives Earth's air, climate and animals; Mars is cold
// and thin, Venus a runaway, a sub-Neptune has no surface; every output moves
// smoothly with the inputs. Writes the replies to a file for mode parity.
#include "ExoplanetReply.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cmath>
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
    CHECK(std::fabs(value(v,"surfaceK")-288.15)<0.5);
    CHECK(std::fabs(value(v,"pressurePa")-101325)<1000);
    CHECK(std::fabs(value(v,"oxygenPermille")-209.5)<5);
    CHECK(std::fabs(value(v,"carbonDioxidePpm")-420)<20);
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
    CHECK(value(derived,"pressurePa")>200 && value(derived,"pressurePa")<3000);
    CHECK(value(derived,"surfaceK")<230 && stage(derived)!="animals");
    const auto venus=planet(R"({"planet":"venus"})");
    CHECK(stage(venus)=="none" && venus["verdict"]["climate"].str()=="runaway");
    const auto hot=planet(R"({"planet":"venus","pressurePa":null,"carbonDioxidePpm":null,"oxygenPpm":null,"temperatureC":null,"bondAlbedo":null,"oceanPermille":null})");
    CHECK(value(hot,"surfaceK")>600 && value(hot,"pressurePa")>1e6);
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

void errors() {
    invoke(R"({"planet":"pandora"})",false);
    invoke(R"({"planet":"earth","eccentricity":1.5})",false);
    invoke(R"({"planet":"earth","colour":1})",false);
    invoke(R"({"starTemperatureK":5772,"massEarth":1})",false);
    CHECK(ex::reply::decimal("1.055")==1.055 && ex::reply::decimal("-2.5e-3")==-0.0025 && ex::reply::decimal("7")==7);
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    earth();
    solarSystem();
    exoplanets();
    smooth();
    errors();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
    std::cout<<"exoplanet ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
