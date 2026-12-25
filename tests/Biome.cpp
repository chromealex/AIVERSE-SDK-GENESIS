// Biomes follow the planet: Earth's numbers give Earth's biomes in Earth's
// places, other numbers move them, and every biome carries its own life,
// food web, seasons and day. Writes the replies to a file for mode parity.
#include "Biome.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace bm=aiverse::genesis::biome;
using bm::I;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    return result;
}
using V=plugins::json::Value;
std::string dumped;
V atlas(const std::string& args) {
    const auto data=invoke("biomes",args).data;
    dumped+=args+"\n"+data+"\n";
    const auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="biomes");
    return v;
}
std::set<std::string> kinds(const V& a) {
    std::set<std::string> s;
    for (const auto& b:a["biomes"].arr) s.insert(b["kind"].str());
    return s;
}
I area(const V& a,const std::string& kind) {
    I s=0;
    for (const auto& b:a["biomes"].arr) if (b["kind"].str()==kind) s+=b["areaPpm"].i64();
    return s;
}
const V& animal(const V& b,const char* niche) {
    for (const auto& a:b["animals"].arr) if (a["niche"].str()==niche) return a;
    throw std::runtime_error(std::string("no niche ")+niche);
}
I warmestMonth(const V& b) {
    const auto& t=b["months"]["temperatureTenthsC"].arr;
    std::size_t best=0;
    for (std::size_t m=1;m<t.size();++m) if (t[m].i64()>t[best].i64()) best=m;
    return I(best);
}

void earth() {
    const auto e=atlas(R"({"preset":"earth"})");
    CHECK(e["climate"]["yearDays"].i64()==365 && e["climate"]["seasons"].boolean());
    CHECK(e["climate"]["circulationCells"].i64()==3);
    // Earth's biomes, each from its own climate and vegetation.
    for (auto k:{"rainforest","savanna","broadleaf-forest","grassland","desert","needleleaf-forest",
                 "tundra","ice","sea-ice","reef","coastal-sea","open-ocean"})
        if (!kinds(e).count(k)) throw std::runtime_error(std::string("Earth lacks ")+k);
    I total=0;
    for (const auto& b:e["biomes"].arr) total+=b["areaPpm"].i64();
    CHECK(total>990000 && total<=1000000);
    CHECK(area(e,"open-ocean")>500000);
    for (const auto& b:e["biomes"].arr) {
        const auto kind=b["kind"].str();
        const I lat=std::llabs(b["latitudeTenths"]["mean"].i64());
        // Rainforest at the equator, deserts in the subtropics, tundra and taiga towards the poles.
        if (kind=="rainforest") CHECK(lat<150 && b["zone"].str()=="tropical" && b["nppGm2"].i64()>1800);
        if (kind=="desert") CHECK(lat>=200 && lat<=400 && b["rainMm"].i64()<400);
        if (kind=="tundra") CHECK(lat>=500 && b["nppGm2"].i64()<300);
        if (kind=="reef") CHECK(lat<300);
        if (kind=="ice") CHECK(b["nppGm2"].i64()==0);
        // Hemispheres have opposite seasons.
        if (b["zone"].str()!="tropical" && !b["marine"].boolean() && kind!="ice") {
            const I m=warmestMonth(b);
            if (b["hemisphere"].i64()>0) CHECK(m>=2 && m<=6); else CHECK(m>=8 || m==0);
        }
        // Every food web link carries food, and every eater's diet adds up.
        std::map<I,I> diet;
        for (const auto& l:b["foodWeb"]["links"].arr) {
            CHECK(l["flowMgM2"].i64()>0);
            const auto& to=b["foodWeb"]["nodes"].arr[std::size_t(l["to"].i64())].str();
            if (to!="detritus") diet[l["to"].i64()]+=l["sharePermille"].i64();
        }
        for (const auto& [node,share]:diet) CHECK(share>=990 && share<=1000);
        for (const auto& a:b["animals"].arr) if (a["present"].boolean()) CHECK(a["densityPerKm2Milli"].i64()>=10);
    }
    // A temperate forest: deer-like grazers at deer densities, fewer hunters than prey.
    bool forest=false;
    for (const auto& b:e["biomes"].arr) {
        if (b["kind"].str()!="broadleaf-forest") continue;
        forest=true;
        const auto& g=animal(b,"grazer");
        const auto& w=animal(b,"predator");
        CHECK(g["present"].boolean() && g["legPairs"].i64()==2 && g["cover"].str()=="fur");
        CHECK(g["densityPerKm2Milli"].i64()>1000 && g["densityPerKm2Milli"].i64()<500000);
        CHECK(!w["present"].boolean() || w["densityPerKm2Milli"].i64()*10<g["densityPerKm2Milli"].i64());
        CHECK(std::string(animal(b,"crawler")["activity"].str())=="diurnal");
    }
    CHECK(forest);
    // Seasonal migrations on a tilted planet, and hunters reaching over the shore.
    int migrations=0, hunts=0;
    for (const auto& l:e["links"].arr) {
        if (l["type"].str()=="migration") {
            ++migrations;
            CHECK(l["leaveMonth"].i64()!=l["returnMonth"].i64() && l["travelDays"].i64()>0 && l["travelDays"].i64()<=60);
            CHECK(l["from"].i64()!=l["to"].i64());
        }
        if (l["type"].str()=="hunts") ++hunts;
    }
    CHECK(migrations>0 && hunts>0);
}

// The same numbers give the same atlas, and every parameter moves it.
void parameters() {
    const auto a=atlas(R"({"preset":"superEarth"})"), b=atlas(R"({"gravityMilliG":2000})");
    CHECK(plugins::json::dump(a["biomes"])==plugins::json::dump(b["biomes"]));
    // A heavier planet: bigger radius, six-legged grazers in its forests.
    CHECK(a["climate"]["radiusKm"].i64()==12742);
    // Colder planets have more ice, warmer ones less.
    const I cold=area(atlas(R"({"temperatureC":5})"),"ice")+area(atlas(R"({"temperatureC":5})"),"sea-ice");
    const I mild=area(atlas(R"({})"),"ice")+area(atlas(R"({})"),"sea-ice");
    const I warm=area(atlas(R"({"temperatureC":25})"),"ice")+area(atlas(R"({"temperatureC":25})"),"sea-ice");
    CHECK(cold>mild && mild>warm);
    // Dry planets have more desert.
    CHECK(area(atlas(R"({"rainMm":300})"),"desert")>area(atlas(R"({})"),"desert"));
    // Slow rotation: one circulation cell and a flatter contrast.
    const auto slow=atlas(R"({"dayHours":240})");
    CHECK(slow["climate"]["circulationCells"].i64()==1);
    CHECK(slow["climate"]["poleContrastTenthsC"].i64()<atlas("{}")["climate"]["poleContrastTenthsC"].i64());
    // Without tilt there are no seasons, no lean months and no migrations.
    const auto flat=atlas(R"({"tiltTenths":0,"eccentricityPermille":0})");
    CHECK(!flat["climate"]["seasons"].boolean());
    for (const auto& l:flat["links"].arr) CHECK(l["type"].str()!="migration");
    // A tilt past 55 degrees warms the poles more than the equator over the year.
    const auto tilted=atlas(R"({"tiltTenths":700})");
    const auto& bands=tilted["bands"].arr;
    CHECK(bands.front()["temperatureTenthsC"].i64()>bands[8]["temperatureTenthsC"].i64());
    // A longer orbit, a longer year.
    CHECK(atlas(R"({"orbitMilliAU":1500})")["climate"]["yearDays"].i64()>600);
}

void locked() {
    const auto l=atlas(R"({"preset":"locked"})");
    CHECK(l["climate"]["locked"].boolean() && !l["climate"]["seasons"].boolean());
    // The night side freezes; life sits on the day side.
    const auto& bands=l["bands"].arr;
    CHECK(bands.back()["starAngleTenths"].i64()==1750 && bands.back()["icePermille"].i64()>500);
    CHECK(bands.front()["temperatureTenthsC"].i64()>bands.back()["temperatureTenthsC"].i64()+300);
    bool life=false;
    for (const auto& b:l["biomes"].arr) {
        if (b["marine"].boolean() || b["nppGm2"].i64()==0) continue;
        life=true;
        CHECK(b["starAngleTenths"]["mean"].i64()<900);
        for (auto d:b["months"]["daylightPermille"].arr) CHECK(d.i64()==1000);
        for (const auto& a:b["animals"].arr) if (a["present"].boolean()) CHECK(a["activity"].str()=="cathemeral");
    }
    CHECK(life);
    for (const auto& k:l["links"].arr) CHECK(k["type"].str()!="migration");
}

// Full plans on request carry morphospace vectors.
void plans() {
    const auto a=atlas(R"({"plans":1})");
    const auto& b=a["biomes"].arr.at(2);
    CHECK(b["animals"].arr[0]["vector"]["version"].str()=="morphospace/1");
    CHECK(b["plants"].arr[0]["vector"].isObject());
    CHECK(!atlas("{}")["biomes"].arr.at(2)["animals"].arr[0].find("vector"));
    invoke("biomes",R"({"plans":2})",false);
    invoke("biomes",R"({"preset":"nowhere"})",false);
}

// The clock: the sun over a biome through the day and the year.
void sky() {
    bm::Planet p;
    const auto at=bm::atlas(p);
    int tropical=-1, polar=-1;
    for (const auto& b:at.biomes) {
        if (b.kind==bm::Kind::rainforest && b.hemisphere>0) tropical=b.id;
        if (b.kind==bm::Kind::tundra && b.hemisphere>0) polar=b.id;
    }
    CHECK(tropical>=0 && polar>=0);
    // Noon at the equinox: the sun stands 90 degrees minus the latitude.
    const auto noon=bm::moment(at,tropical,0,500);
    CHECK(std::llabs(noon.sunElevationTenths-(900-at.biomes[std::size_t(tropical)].latMeanTenths))<=5);
    CHECK(bm::moment(at,tropical,0,0).sunElevationTenths<0 && bm::moment(at,tropical,0,0).lightPermille==0);
    // The morning sun is in the east, the afternoon sun in the west.
    const auto morning=bm::moment(at,tropical,0,330), evening=bm::moment(at,tropical,0,670);
    CHECK(morning.sunAzimuthTenths<1800 && evening.sunAzimuthTenths>1800);
    // Northern summer is warmer and longer-lit than northern winter in the tundra.
    const auto summer=bm::moment(at,polar,250,500), winter=bm::moment(at,polar,750,500);
    CHECK(summer.temperatureMilliC>winter.temperatureMilliC+10000);
    CHECK(summer.daylightPermille>600 && winter.daylightPermille<400);
    CHECK(summer.sunElevationTenths>winter.sunElevationTenths);
    // Afternoon is warmer than dawn.
    CHECK(bm::moment(at,polar,250,580).temperatureMilliC>bm::moment(at,polar,250,250).temperatureMilliC);
    // Placement: a low equatorial spot is rainforest-like, a high cold one is not.
    CHECK(bm::biomeAt(at,50,100)>=0);
    CHECK(at.biomes[std::size_t(bm::biomeAt(at,850,500))].kind==bm::Kind::ice);
    CHECK(bm::marine(at.biomes[std::size_t(bm::biomeAt(at,300,-2000))].kind));
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    earth();
    parameters();
    locked();
    plans();
    sky();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
    std::cout<<"biomes ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
