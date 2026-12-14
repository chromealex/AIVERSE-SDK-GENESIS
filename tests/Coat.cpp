// Coats follow the animal's world, sex and age: camouflage in its biome's own
// colours, warning colours for defended slow animals, display for breeding
// males, dimorphism by mating system and growth with age. Writes the replies
// to a file for mode parity.
#include "Coat.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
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
V coat(const std::string& args) {
    const auto data=invoke("coat",args).data;
    dumped+=args+"\n"+data+"\n";
    if (std::getenv("COAT_PRINT")) std::cout<<args<<"\n"<<data<<"\n\n";
    auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="coat");
    CHECK(v["vector"]["version"].str()=="morphospace/1");
    return v;
}
long long ch(const V& rgb,int k) { return (long long)(rgb.arr.at(std::size_t(k)).num()*1000+.5); }
long long luma(const V& rgb) { return (ch(rgb,0)*213+ch(rgb,1)*715+ch(rgb,2)*72)/1000; }
}

int main(int argc,char** argv) try {
    // Earth deer: stag larger with antlers, doe smaller without, fawn spotted with a big head.
    const auto stag=coat(R"({"niche":"grazer","sex":"male"})");
    const auto doe=coat(R"({"niche":"grazer","sex":"female"})");
    const auto fawn=coat(R"({"niche":"grazer","sex":"female","agePermille":100})");
    const auto& s=stag["coat"], &d=doe["coat"], &f=fawn["coat"];
    CHECK(s["texture"]["cover"].str()=="fur" && s["strategy"].str()=="camouflage");
    CHECK(s["phenotype"]["sexPermille"].i64()>d["phenotype"]["sexPermille"].i64());
    CHECK(stag["lengthMm"].i64()>doe["lengthMm"].i64()*12/10);
    CHECK(s["phenotype"]["hornPermille"].i64()==1000 && d["phenotype"]["hornPermille"].i64()==0);
    CHECK(f["phenotype"]["stage"].str()=="juvenile" && f["markings"]["juvenileSpots"].boolean());
    CHECK(f["phenotype"]["headPermille"].i64()>1200 && f["phenotype"]["legPermille"].i64()>1000);
    CHECK(fawn["lengthMm"].i64()<doe["lengthMm"].i64()*7/10);
    CHECK(s["markings"]["countershadePermille"].i64()>0 &&
          luma(s["palette"]["belly"])>luma(s["palette"]["base"]));
    const auto days=s["phenotype"]["maturityDays"].i64();
    CHECK(days>200 && days<1200);
    // The camouflage is the biome's own: nearer the backdrop than the bare plan colour.
    const auto taiga=coat(R"({"niche":"grazer","biome":"needleleaf-forest","month":6})");
    auto winter=coat(R"({"niche":"grazer","biome":"tundra","hemisphere":1,"month":9})");
    auto summer=coat(R"({"niche":"grazer","biome":"tundra","hemisphere":1,"month":3})");
    CHECK(winter["biome"]["snow"].boolean() && !summer["biome"]["snow"].boolean());
    // Hair has no green pigment: a deer in a green forest is brown.
    const auto& hair=s["palette"]["base"];
    CHECK(ch(hair,0)>=ch(hair,1) && ch(hair,1)>=ch(hair,2));
    CHECK(luma(winter["coat"]["palette"]["base"])>luma(summer["coat"]["palette"]["base"])+250);
    CHECK(winter["coat"]["texture"]["lengthMm"].i64()>summer["coat"]["texture"]["lengthMm"].i64());
    const auto desert=coat(R"({"niche":"grazer","biome":"desert"})");
    CHECK(desert["coat"]["palette"]["base"].arr.size()==3);
    CHECK(ch(desert["coat"]["palette"]["base"],0)>ch(taiga["coat"]["palette"]["base"],0));
    // A defended crawler where hunters live wears warning colours, matte camouflage is gone.
    const auto beetle=coat(R"({"niche":"crawler","biome":"broadleaf-forest","defencePermille":900})");
    CHECK(beetle["coat"]["strategy"].str()=="warning");
    CHECK(beetle["coat"]["conspicuityPermille"].i64()>taiga["coat"]["conspicuityPermille"].i64()*2);
    CHECK(beetle["coat"]["markings"]["contrastPermille"].i64()==1000);
    const auto palatable=coat(R"({"niche":"crawler","biome":"broadleaf-forest","defencePermille":100})");
    CHECK(palatable["coat"]["strategy"].str()=="camouflage");
    // Flyers: a breeding male displays, the female and the male out of season stay hidden.
    const auto cock=coat(R"({"niche":"flyer","sex":"male","breeding":true})");
    const auto hen=coat(R"({"niche":"flyer","sex":"female","breeding":true})");
    const auto eclipse=coat(R"({"niche":"flyer","sex":"male","breeding":false})");
    const auto chick=coat(R"({"niche":"flyer","agePermille":100})");
    CHECK(cock["coat"]["texture"]["cover"].str()=="feathers");
    CHECK(cock["coat"]["strategy"].str()=="display" && cock["coat"]["displayParts"].arr.size()>=2);
    CHECK(hen["coat"]["strategy"].str()=="camouflage" && eclipse["coat"]["strategy"].str()=="camouflage");
    CHECK(cock["coat"]["conspicuityPermille"].i64()>hen["coat"]["conspicuityPermille"].i64());
    CHECK(chick["coat"]["texture"]["down"].boolean());
    // Crawler females are the larger sex; swimmers countershade hardest.
    // Without a designer's override the armour gene decides between hiding and warning.
    CHECK(coat(R"({"niche":"crawler","biome":"broadleaf-forest"})")["coat"]["strategy"].str()=="camouflage");
    CHECK(coat(R"({"niche":"crawler","biome":"broadleaf-forest","genes":[128,255,128,128,128,128,128,128]})")["coat"]["strategy"].str()=="warning");
    const auto fem=coat(R"({"niche":"crawler","sex":"female"})");
    const auto mal=coat(R"({"niche":"crawler","sex":"male"})");
    CHECK(fem["lengthMm"].i64()>mal["lengthMm"].i64());
    const auto fish=coat(R"({"niche":"swimmer"})");
    CHECK(fish["coat"]["markings"]["countershadePermille"].i64()>=s["markings"]["countershadePermille"].i64());
    // Another star: the same niche in the same kind of biome takes another coat.
    const auto red=coat(R"({"preset":"redStar","niche":"grazer","sex":"male"})");
    CHECK(red["coat"]["palette"]["base"].arr.size()==3 &&
          plugins::json::dump(red["coat"]["palette"])!=plugins::json::dump(s["palette"]));
    // Genes vary the pattern within one population.
    const auto a=coat(R"({"niche":"predator","biome":"rainforest","genes":[128,128,128,128,128,128,128,40]})");
    const auto b=coat(R"({"niche":"predator","biome":"rainforest","genes":[128,128,128,128,128,128,128,220]})");
    CHECK(a["coat"]["markings"]["pattern"].str()!=b["coat"]["markings"]["pattern"].str() ||
          a["coat"]["markings"]["periodMm"].i64()!=b["coat"]["markings"]["periodMm"].i64());
    // Bad requests.
    invoke("coat",R"({"niche":"dragon"})",false);
    invoke("coat",R"({"agePermille":5000})",false);
    invoke("coat",R"({"genes":[1,2,3]})",false);
    invoke("coat",R"({"niche":"swimmer","biome":"desert"})",false);
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
    std::cout<<"coat: ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"coat: "<<e.what()<<"\n";
    return 1;
}
