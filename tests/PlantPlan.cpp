// Plant plans follow the planet: Earth's numbers give trees, bushes, grass and
// kelp; other numbers give other growth forms, and every trait moves with the
// parameters, not with a preset name.
#include "PlantPlan.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace pp=aiverse::genesis::plantplan;
using pp::I;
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
V plans(const std::string& args) { return plugins::json::parseOr(invoke("plantplan",args).data)["plans"]; }
const V& layer(const V& plans,const char* n) {
    for (const auto& p:plans.arr) if (p["layer"].str()==n) return p;
    throw std::runtime_error(std::string("no layer ")+n);
}
std::string form(const V& p) { return p["habit"].str()+"/"+p["stem"].str()+"/"+p["leaf"].str(); }
std::string form(const pp::Plan& p) { return std::string(pp::name(p.habit))+"/"+pp::name(p.stem)+"/"+pp::name(p.leaf); }
bool differs(I a,I b,I permille) { return std::llabs(a-b)*1000>permille*std::max<I>(std::llabs(b),1); }
// Green leaves: the green channel clearly above red and blue.
// Visibly green: green dominates and the leaf is not near black (a red dwarf's leaves are).
bool green(const V& c) { return c.arr[1].num()>c.arr[0].num()*1.4 && c.arr[1].num()>c.arr[2].num()*1.4 && c.arr[1].num()>0.03; }
pp::Plan at(pp::Layer l,pp::Environment e) { return pp::design(l,e); }

void earth() {
    const auto e=plans(R"({"preset":"earth"})");
    CHECK(e.arr.size()==4);
    // A broadleaf tree of about 20 m with a wide crown.
    const auto& t=layer(e,"canopy");
    CHECK(form(t)=="branched/woody/broad" && t["viable"].boolean());
    CHECK(t["heightMm"].i64()>15000 && t["heightMm"].i64()<35000 && t["crownMm"].i64()*3>t["heightMm"].i64());
    CHECK(t["stemMm"].i64()>200 && t["stemMm"].i64()<900 && green(t["leafColor"]));
    // A broadleaf bush around head height, several stems.
    const auto& s=layer(e,"shrub");
    CHECK(form(s)=="branched/woody/broad" && s["heightMm"].i64()>800 && s["heightMm"].i64()<3000 && s["stems"].i64()>1);
    // Grass: a tuft of narrow blades below knee height covering most of the land.
    const auto& g=layer(e,"ground");
    CHECK(form(g)=="tuft/herbaceous/blade" && g["heightMm"].i64()<800 && g["coverPermille"].i64()>700 && green(g["leafColor"]));
    CHECK(g["leafMm"].i64()>g["leafWidthMm"].i64()*20);
    // Kelp: a long flexible stalk with blades and floats, brown pigment.
    const auto& k=layer(e,"aquatic");
    CHECK(form(k)=="frond/flexible/frond" && k["floats"].boolean() && k["heightMm"].i64()>3000);
    for (const auto& p:e.arr) {
        const auto& o=p["options"].arr;
        CHECK(o.size()>=2 && o[0]["cost"].i64()<=o[1]["cost"].i64());
        CHECK(p["vector"]["version"].str()=="morphospace/1" && p["vector"]["plant"].num()==1);
    }
}

// Presets are only parameter sets: the same numbers without a preset give the same plans.
void noPresetLookup() {
    const std::pair<const char*,const char*> same[]={
        {R"({"preset":"superEarth"})",R"({"gravityMilliG":2000})"},
        {R"({"preset":"redStar"})",R"({"redPermille":880,"radiationPermille":1700,"lightPermille":800})"},
        {R"({"preset":"locked"})",R"({"locked":1,"rainMm":330,"lightPermille":700,"tiltTenths":0})"}};
    for (const auto& [a,b]:same)
        CHECK(plugins::json::dump(plans(a))==plugins::json::dump(plans(b)));
}

void otherWorlds() {
    const auto e=plans(R"({"preset":"earth"})");
    std::map<std::string,V> worlds;
    for (auto key:{"superEarth","ocean","redStar","locked","alteredAir"})
        worlds[key]=plans(std::string("{\"preset\":\"")+key+"\"}");
    // Every other preset visibly changes at least one land layer: form, height or colour.
    for (const auto& [key,w]:worlds) {
        int changed=0;
        for (const char* l:{"canopy","shrub","ground"}) {
            const auto& a=layer(w,l);
            const auto& b=layer(e,l);
            changed+=form(a)!=form(b) || differs(a["heightMm"].i64(),b["heightMm"].i64(),120) ||
                     green(a["leafColor"])!=green(b["leafColor"]) || differs(a["coverPermille"].i64(),b["coverPermille"].i64(),150);
        }
        if (changed<1) throw std::runtime_error("plants too close to Earth: "+key);
    }
    // Two g: shorter trees with thicker trunks for their height.
    const auto& heavy=layer(worlds["superEarth"],"canopy");
    const auto& tree=layer(e,"canopy");
    CHECK(heavy["heightMm"].i64()*10<tree["heightMm"].i64()*8);
    CHECK(heavy["stemMm"].i64()*1000/heavy["heightMm"].i64()>tree["stemMm"].i64()*1000/tree["heightMm"].i64());
    // Red flare star: leaves are not green, the light-harvesting pigment absorbs the red light.
    for (const char* l:{"canopy","shrub","ground"}) CHECK(!green(layer(worlds["redStar"],l)["leafColor"]));
    // Dry, windy terminator: water-storing succulents replace the broadleaf bush.
    CHECK(layer(worlds["locked"],"shrub")["stem"].str()=="succulent");
    CHECK(layer(worlds["locked"],"canopy")["heightMm"].i64()<tree["heightMm"].i64()/2);
}

void smooth() {
    pp::Environment base;
    // Height falls monotonically and smoothly with gravity, and with the wind.
    I last=1<<30;
    for (I g=300;g<=3000;g=g*104/100) {
        auto e=base; e.gravity_mg=g;
        const auto p=at(pp::Layer::canopy,e);
        CHECK(p.heightMm<last);
        if (last<(1<<30)) CHECK(!differs(p.heightMm,last,60));
        last=p.heightMm;
    }
    last=1<<30;
    for (I P=20000;P<=400000;P+=10000) {
        auto e=base; e.pressure_Pa=P;
        const auto p=at(pp::Layer::shrub,e);
        CHECK(p.heightMm<=last);
        last=p.heightMm;
    }
    // Leaf colour follows the light at the leaf (Pigment.h, Kiang et al. 2007): G and K
    // stars green, F stars orange-red, red dwarfs near black with the oxygenic 750 nm
    // edge; near-infrared photosynthesis moves the antenna past 1000 nm.
    const auto canopyAt=[&](I red,I edge) { auto e=base; e.red_permille=red; e.edge_nm=edge; return at(pp::Layer::canopy,e); };
    const auto luma=[](const std::array<I,3>& c) { return (2126*c[0]+7152*c[1]+722*c[2])/10000; };
    const auto greenLeaf=[](const std::array<I,3>& c) { return c[1]>c[0]*14/10 && c[1]>c[2]*14/10; };
    for (I red:{500,550,600}) CHECK(greenLeaf(canopyAt(red,750).leafColor));
    const auto sun=canopyAt(500,750), fStar=canopyAt(430,750), mDwarf=canopyAt(780,750), infrared=canopyAt(780,1100);
    CHECK(sun.pigments.peakNm>=640 && sun.pigments.peakNm<=700 && sun.pigments.redEdgeNm>=700 && sun.pigments.redEdgeNm<=740);
    CHECK(fStar.pigments.peakNm<600 && fStar.leafColor[0]>fStar.leafColor[1] && !greenLeaf(fStar.leafColor));
    CHECK(luma(mDwarf.leafColor)*3<luma(sun.leafColor) && mDwarf.pigments.broadPermille>1000);
    CHECK(infrared.pigments.peakNm>950 && luma(infrared.leafColor)>luma(mDwarf.leafColor)*3);
    // Under water the fronds see blue-green light: their antenna moves short of the land's.
    CHECK(at(pp::Layer::aquatic,base).pigments.peakNm<sun.pigments.peakNm-60);
    // Autumn on Earth: accessory yellow, chilled red.
    CHECK(sun.autumnColor[0]>sun.leafColor[0]*3 && sun.autumnColor[1]>sun.autumnColor[2]*2 && sun.chillColor[0]>sun.chillColor[1]*5);
    // The same light gives bit-identical pigments.
    CHECK(canopyAt(640,750).leafColor==canopyAt(640,750).leafColor);
    // Earth's neighbourhood keeps Earth's forms: +-20 % gravity, +-8 C, +-20 % light.
    const auto earth=pp::flora(base);
    for (int k=0;k<6;++k) {
        auto e=base;
        if (k==0) e.gravity_mg=800;
        if (k==1) e.gravity_mg=1200;
        if (k==2) e.temperature_C=7;
        if (k==3) e.temperature_C=23;
        if (k==4) e.light_permille=800;
        if (k==5) e.light_permille=1200;
        const auto near=pp::flora(e);
        for (std::size_t n=0;n<near.size();++n) CHECK(form(near[n])==form(earth[n]) && near[n].viable==earth[n].viable);
    }
    // Far from Earth the forms change for reasons the options explain.
    auto cold=base; cold.temperature_C=-5;
    CHECK(at(pp::Layer::canopy,cold).leaf==pp::Leaf::needle);
    auto tundra=base; tundra.temperature_C=-15; tundra.rain_mm=300;
    CHECK(!at(pp::Layer::canopy,tundra).viable && at(pp::Layer::ground,tundra).habit==pp::Habit::cushion);
    auto desert=base; desert.temperature_C=35; desert.rain_mm=150;
    CHECK(form(at(pp::Layer::canopy,desert))=="columnar/succulent/spine");
    CHECK(at(pp::Layer::ground,desert).stem==pp::Stem::succulent);
    CHECK(at(pp::Layer::canopy,desert).coverPermille*5<at(pp::Layer::canopy,base).coverPermille);
    auto windy=base; windy.locked=1; windy.temperature_C=30;
    CHECK(at(pp::Layer::canopy,windy).habit==pp::Habit::columnar);
    auto blue=base; blue.red_permille=400;   // an F star, ~8000 K
    const auto b=at(pp::Layer::canopy,blue);
    CHECK(b.leafColor[0]>b.leafColor[2]*3 && b.leafColor[0]*10>b.leafColor[1]*9);   // orange-gold
    auto hot=base; hot.temperature_C=30;
    CHECK(at(pp::Layer::aquatic,hot).habit==pp::Habit::tuft);   // kelp gives way to seagrass
    auto dry=base; dry.ocean_permille=0;
    CHECK(!at(pp::Layer::aquatic,dry).viable);
    auto low=base; low.gravity_mg=400;
    CHECK(at(pp::Layer::canopy,low).heightMm>at(pp::Layer::canopy,base).heightMm*3/2);
}

void plugin() {
    for (auto bad:{R"({"preset":"mars"})",R"({"gravityMilliG":-5})","[]"})
        invoke("plantplan",bad,false);
    for (const char* preset:{"earth","superEarth","redStar"}) {
        const auto world=plugins::json::parseOr(invoke("world",std::string("{\"preset\":\"")+preset+"\"}").data);
        CHECK(world["schema"].i64()==30 && world["plantPlans"].arr.size()==4);
        CHECK(plugins::json::dump(world["plantPlans"])==plugins::json::dump(plans(std::string("{\"preset\":\"")+preset+"\"}")));
        const auto& producer=world["creatures"].arr[0];
        CHECK(producer["role"].str()=="producer" && producer["form"]["layer"].str()=="canopy");
    }
}
// Carnivorous plants: poor soil nitrogen (little N2 to fix, or heavy rain washing
// it out) under good light makes catching insects pay. Mild: snap traps; hot: pitchers.
void carnivores() {
    pp::Environment base;
    for (auto l:pp::layers) {
        const auto p=pp::design(l,base);
        CHECK(p.leaf!=pp::Leaf::trap && p.leaf!=pp::Leaf::pitcher);
    }
    auto poor=base; poor.nitrogen_permille=300;
    const auto trap=pp::design(pp::Layer::ground,poor);
    CHECK(trap.leaf==pp::Leaf::trap && trap.habit==pp::Habit::rosette && trap.viable);
    CHECK(pp::vector(trap).find("\"kind\":\"trap\"")!=std::string::npos);
    auto hot=poor; hot.temperature_C=30; hot.rain_mm=2000;
    const auto pitcher=pp::design(pp::Layer::ground,hot);
    CHECK(pitcher.leaf==pp::Leaf::pitcher && pp::vector(pitcher).find("\"kind\":\"pitcher\"")!=std::string::npos);
    auto bog=base; bog.rain_mm=6000;
    CHECK(pp::design(pp::Layer::ground,bog).leaf==pp::Leaf::trap);
    // Canopy and shrubs are untouched: carnivory is a ground-layer form.
    CHECK(pp::design(pp::Layer::canopy,poor).leaf!=pp::Leaf::trap);
    // The plugin derives N2 from the gas mixture: an argon-rich sky starves the soil.
    const auto argon=plans(R"({"argonPpm":600000})");
    bool found=false;
    for (const auto& p:argon.arr) found|=p["layer"].str()=="ground" && p["leaf"].str()=="trap";
    CHECK(found);
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    if (argc==2 && std::string(argv[1])=="--vectors") {
        // One `plantplan` reply per line, for tests/plantplan_forms.py and the gallery.
        for (const char* r:{R"({"preset":"earth"})",R"({"preset":"superEarth"})",R"({"preset":"ocean"})",
                            R"({"preset":"redStar"})",R"({"preset":"locked"})",R"({"preset":"alteredAir"})",
                            R"({"gravityMilliG":400})",R"({"gravityMilliG":3000})",R"({"temperatureC":35,"rainMm":150})",
                            R"({"temperatureC":-5})",R"({"temperatureC":-15,"rainMm":300})",
                            R"({"radiationPermille":3000,"magneticPermille":200})",R"({"redPermille":150,"lightPermille":1500})",
                            R"({"locked":1,"temperatureC":30})",R"({"argonPpm":600000})",
                            R"({"argonPpm":600000,"temperatureC":30,"rainMm":2000})"})
            std::cout << invoke("plantplan",r).data << '\n';
        return 0;
    }
    earth();
    noPresetLookup();
    otherWorlds();
    smooth();
    carnivores();
    plugin();
    std::cout << "GENESIS plant plans OK\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
