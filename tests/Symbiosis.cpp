// Pollination, mutualisms and parasites follow the planet: Earth's numbers give
// wind-pollinated conifers and grasses, animal-pollinated tropical forests,
// more disease towards the warm wet tropics, reef algae with a bleaching
// threshold; other planets move all of it. Writes the replies for mode parity.
#include "Symbiosis.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
using I=std::int64_t;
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
V reply(const std::string& args) {
    const auto data=invoke("symbiosis",args).data;
    dumped+=args+"\n"+data+"\n";
    const auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="symbiosis");
    return v;
}
const V* first(const V& r,const std::string& kind) {
    for (const auto& b:r["biomes"].arr) if (b["kind"].str()==kind) return &b;
    return nullptr;
}
const V* layer(const V& b,const char* name) {
    for (const auto& p:b["pollination"].arr) if (p["layer"].str()==name) return &p;
    return nullptr;
}
const V* mutualism(const V& b,const char* kind) {
    for (const auto& m:b["mutualisms"].arr) if (m["kind"].str()==kind) return &m;
    return nullptr;
}
I prevalence(const V& b,const char* host,const char* kind) {
    for (const auto& q:b["parasites"].arr)
        if (q["host"].str()==host && q["kind"].str()==kind) return q["prevalencePermille"].i64();
    return 0;
}

void earth() {
    const auto e=reply(R"({"preset":"earth"})");
    const auto* rain=first(e,"rainforest");
    const auto* taiga=first(e,"needleleaf-forest");
    const auto* grass=first(e,"grassland");
    const auto* tundra=first(e,"tundra");
    const auto* reef=first(e,"reef");
    CHECK(rain && taiga && grass && tundra && reef);
    // Tropical trees are animal pollinated, conifers and grasses by the wind.
    CHECK((*layer(*rain,"canopy"))["animalPermille"].i64()>=750);
    CHECK((*layer(*taiga,"canopy"))["windPermille"].i64()>=850);
    CHECK((*layer(*grass,"ground"))["windPermille"].i64()>=700);
    CHECK((*rain)["pollinatorDependencePermille"].i64()>(*taiga)["pollinatorDependencePermille"].i64()+400);
    // The tropical bloom lasts all year, the tundra's a few months.
    CHECK((*layer(*rain,"canopy"))["bloomMonths"].i64()==12);
    CHECK((*layer(*tundra,"ground"))["bloomMonths"].i64()<=5);
    // Ectomycorrhiza under needles, lichens on the tundra, fermenting guts in grazers.
    CHECK(mutualism(*taiga,"ectomycorrhiza") && mutualism(*tundra,"lichen"));
    CHECK(mutualism(*grass,"foregut-fermentation"));
    CHECK(mutualism(*rain,"plant-defence") && !mutualism(*taiga,"plant-defence"));
    // Reef algae break above the warmest month; Earth's carbonate lets reefs grow.
    const auto* ph=mutualism(*reef,"photosymbiosis");
    CHECK(ph && (*ph)["bleachTenthsC"].i64()>=270 && (*ph)["bleachTenthsC"].i64()<=320);
    CHECK((*ph)["calcificationPermille"].i64()>=600 && (*ph)["calcificationPermille"].i64()<=1300);
    // Disease rises towards the warm wet tropics; blood parasites need warm months.
    CHECK((*rain)["diseaseDensityCostPermille"].i64()>3*(*tundra)["diseaseDensityCostPermille"].i64());
    CHECK(prevalence(*rain,"grazer","blood")>prevalence(*grass,"grazer","blood"));
    CHECK(prevalence(*tundra,"grazer","blood")==0 && prevalence(*taiga,"grazer","blood")==0);
    CHECK(prevalence(*rain,"grazer","ecto")>prevalence(*tundra,"grazer","ecto"));
    // Ice has nothing living on it.
    const auto* ice=first(e,"ice");
    CHECK(ice && (*ice)["parasites"].arr.empty() && (*ice)["pollination"].arr.empty());
}

void planets() {
    const auto e=reply(R"({"preset":"earth"})");
    // Acid seas: high CO2 leaves the reef builders little carbonate.
    const auto acid=reply(R"({"carbonDioxidePpm":4000})");
    const auto* reef=first(acid,"reef");
    if (reef) {
        const auto* ph=mutualism(*reef,"photosymbiosis");
        CHECK(ph && (*ph)["calcificationPermille"].i64()<(*mutualism(*first(e,"reef"),"photosymbiosis"))["calcificationPermille"].i64()/2);
    }
    // Thin air carries little pollen and lets few insects fly far: on a heavy,
    // thin-aired world wind pollination loses ground everywhere.
    auto windShare=[](const V& r){
        I w=0, n=0;
        for (const auto& b:r["biomes"].arr) for (const auto& p:b["pollination"].arr)
            if (p["layer"].str()!="aquatic") { w+=p["windPermille"].i64(); ++n; }
        return n ? w/n : I(0);
    };
    const auto thin=reply(R"({"pressurePa":30000,"gravityMilliG":1500})");
    CHECK(windShare(thin)<windShare(e));
    // A cold world has fewer parasites than Earth, a hot wet one more.
    auto disease=[](const V& r){
        I s=0, n=0;
        for (const auto& b:r["biomes"].arr) if (!b["parasites"].arr.empty()) { s+=b["diseaseDensityCostPermille"].i64(); ++n; }
        return n ? s/n : I(0);
    };
    const auto cold=reply(R"({"temperatureC":-5})");
    const auto hot=reply(R"({"temperatureC":26,"rainMm":1800})");
    CHECK(disease(cold)<disease(e) && disease(hot)>disease(e));
    invoke("symbiosis",R"({"preset":"nowhere"})",false);
    invoke("symbiosis",R"({"plans":1})",false);
}
} // namespace

int main(int argc,char** argv) {
    try {
        earth();
        planets();
        if (argc>1) { std::ofstream(argv[1],std::ios::binary)<<dumped; }
    } catch (const std::exception& e) {
        std::cerr<<"symbiosis failed: "<<e.what()<<"\n";
        return 1;
    }
    std::cout<<"symbiosis ok\n";
    return 0;
}
