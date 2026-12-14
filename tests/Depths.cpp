// The sea by depth follows the planet: Earth's open ocean has a sunlit zone of
// about 100 m, a twilight zone to about 1 km and a dark zone to its 4 km floor
// at 400 bar and near-freezing water; glowing animals and big eyes in the
// twilight, soft bodies in the dark, krill-like swarms in cold seas, reefs in
// warm clear water. A red star, a heavy world or acid seas move it all.
#include "Depths.h"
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
    const auto data=invoke("depths",args).data;
    dumped+=args+"\n"+data+"\n";
    const auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="depths");
    return v;
}
const V* column(const V& r,const std::string& kind) {
    for (const auto& c:r["columns"].arr) if (c["kind"].str()==kind) return &c;
    return nullptr;
}
const V* zone(const V& c,const char* name) {
    for (const auto& z:c["zones"].arr) if (z["zone"].str()==name) return &z;
    return nullptr;
}

void earth() {
    const auto e=reply(R"({"preset":"earth"})");
    const auto* ocean=column(e,"open-ocean");
    CHECK(ocean && (*ocean)["floorM"].i64()==4000);
    const auto& sun=*zone(*ocean,"sunlit");
    const auto& dusk=*zone(*ocean,"twilight");
    const auto& dark=*zone(*ocean,"dark");
    const auto& floor=*zone(*ocean,"floor");
    CHECK(sun["bottomM"].i64()>=70 && sun["bottomM"].i64()<=200);
    CHECK(dusk["bottomM"].i64()>=600 && dusk["bottomM"].i64()<=1300);
    CHECK(dark["bottomM"].i64()==4000);
    // 400 bar and 0-4 C at the floor; deep water is colder than the surface.
    CHECK(floor["pressureKPa"].i64()>=38000 && floor["pressureKPa"].i64()<=42000);
    CHECK(floor["temperatureTenthsC"].i64()>=0 && floor["temperatureTenthsC"].i64()<=40);
    CHECK(sun["temperatureTenthsC"].i64()>dusk["temperatureTenthsC"].i64());
    // Food thins with depth; light is gone below the twilight.
    CHECK(sun["foodMgM2"].i64()>dusk["foodMgM2"].i64() && dusk["foodMgM2"].i64()>dark["foodMgM2"].i64());
    CHECK(dark["lightLog10Tenths"].i64()<-100);
    // Twilight: big eyes, many glow, many rise at night; dark: glow, soft bodies, small eyes.
    CHECK(dusk["eyePermille"].i64()>1300 && dusk["glowPermille"].i64()>=500 && dusk["migratePermille"].i64()>=200);
    CHECK(dark["glowPermille"].i64()>=750 && dark["eyePermille"].i64()<1000);
    CHECK(dark["gelatinousPermille"].i64()>dusk["gelatinousPermille"].i64());
    // Fish at the top, soft arms in the dark.
    CHECK(sun["swimmer"]["form"].str()=="legged" && dark["swimmer"]["form"].str()!="legged");
    CHECK((*ocean).find("vents"));
    // Reefs in warm clear water, a few mm a year; shelves have no dark zone.
    const auto* reef=column(e,"reef");
    CHECK(reef && (*reef).find("reef") && !zone(*reef,"dark"));
    CHECK((*reef)["reef"]["growthMmYear"].i64()>=3 && (*reef)["reef"]["growthMmYear"].i64()<=15);
    // Cold seas: big diatoms and swarms; warm seas: tiny cells.
    const auto* ice=column(e,"sea-ice");
    CHECK(ice && (*ice)["plankton"]["swarms"].boolean());
    CHECK((*ice)["plankton"]["phytoCellUm"].i64()>3*(*reef)["plankton"]["phytoCellUm"].i64());
    CHECK((*ice)["plankton"]["zooMm"].i64()>(*reef)["plankton"]["zooMm"].i64());
}

void planets() {
    const auto e=reply(R"({"preset":"earth"})");
    const auto& sunE=*zone(*column(e,"open-ocean"),"sunlit");
    // A red star's light is drunk by the water near the top.
    const auto red=reply(R"({"redPermille":900})");
    CHECK((*zone(*column(red,"open-ocean"),"sunlit"))["bottomM"].i64()<sunE["bottomM"].i64());
    // Heavy world: shallower seas, the same pressure at a shallower floor.
    const auto heavy=reply(R"({"gravityMilliG":2000})");
    const auto* deep=column(heavy,"open-ocean");
    CHECK(deep && (*deep)["floorM"].i64()==2000);
    CHECK((*zone(*deep,"floor"))["pressureKPa"].i64()>=38000 && (*zone(*deep,"floor"))["pressureKPa"].i64()<=42000);
    // Acid seas: reefs hardly grow.
    const auto acid=reply(R"({"carbonDioxidePpm":4000})");
    if (const auto* r=column(acid,"reef"))
        CHECK(!(*r).find("reef") || (*r)["reef"]["growthMmYear"].i64()<(*column(e,"reef"))["reef"]["growthMmYear"].i64()/2);
    // Full plans carry the zones' swimmer vectors.
    const auto full=reply(R"({"plans":1})");
    CHECK((*zone(*column(full,"open-ocean"),"dark"))["swimmer"].find("vector"));
    invoke("depths",R"({"plans":2})",false);
    invoke("depths",R"({"preset":"nowhere"})",false);
}
} // namespace

int main(int argc,char** argv) {
    try {
        earth();
        planets();
        if (argc>1) { std::ofstream(argv[1],std::ios::binary)<<dumped; }
    } catch (const std::exception& e) {
        std::cerr<<"depths failed: "<<e.what()<<"\n";
        return 1;
    }
    std::cout<<"depths ok\n";
    return 0;
}
