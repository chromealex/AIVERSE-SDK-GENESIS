// Minds (src/Sapience.h) through the `sapience` method: late in evolution the
// species most able to think may awaken, with tools and shelters that follow
// its body and its planet.
#include "Sapience.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
using V=plugins::json::Value;
plugins::Result invoke(const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis","sapience",args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    if (calls!=1 || result.ok!=expected) std::cerr<<args<<" -> "<<result.data<<"\n";
    CHECK(calls==1 && result.ok==expected);
    return result;
}
V reply(const std::string& args) { return plugins::json::parseOr(invoke(args).data); }
std::string transcript;   // not "log": with <cmath> it is ambiguous with ::log on Apple libc++
V logged(const std::string& args) {
    const auto text=invoke(args).data;
    transcript+=args+"\n"+text+"\n";
    return plugins::json::parseOr(text);
}
const V& mind(const V& r) { return r["mind"]; }
const V& culture(const V& r) { return r["mind"]["culture"]; }

// Earth: the pack hunter is the best candidate; on most seeds it awakens late,
// stands up on its hind legs and its culture depends on how long ago.
void earth() {
    int present=0;
    std::set<std::string> stages;
    for (int seed=0;seed<32;++seed) {
        const auto r=logged(R"({"preset":"earth","seed":)"+std::to_string(seed)+"}");
        CHECK(r["schema"].i64()==1 && r["experiment"].str()=="sapience" && r["candidates"].arr.size()==5);
        const auto& top=r["candidates"].arr[0];
        CHECK(top["niche"].str()=="predator" && top["hands"].str()=="forelimbs" && top["potential"].i64()==1000);
        // Fish have no hands and insects no room for a brain.
        for (const auto& c:r["candidates"].arr)
            if (c["niche"].str()=="swimmer" || c["niche"].str()=="crawler") CHECK(c["potential"].i64()==0);
        const auto& m=mind(r);
        if (!m["present"].boolean()) { CHECK(m["reason"].str()=="never awakened"); continue; }
        ++present;
        CHECK(m["niche"].str()=="predator" && m["upright"].boolean() && m["hands"].str()=="forelimbs");
        CHECK(m["awakened"].i64()>=1024*5/8 && m["awakened"].i64()<1024 && m["age"].i64()==1024-m["awakened"].i64());
        CHECK(m["heightMm"].i64()>1200 && m["heightMm"].i64()<2200);
        const auto& b=m["body"];
        CHECK(b["legPairs"].i64()==1 && b["forwardEyes"].boolean() && b["origin"].str()=="evolved");
        // The vector carries the walking legs and a pair of arms at the shoulders.
        int arms=0;
        for (const auto& a:b["vector"]["appendages"].arr) arms+=a["kind"].str()=="limb" && a["position"].str()=="0.800";
        CHECK(arms==1 && b["vector"]["version"].str()=="morphospace/1");
        const auto& c=culture(r);
        stages.insert(c["stage"].str());
        const bool fireStage=c["stage"].str()=="fireKeeper" || c["stage"].str()=="settler";
        CHECK(c["fire"].boolean()==fireStage && c["settled"].boolean()==(c["stage"].str()=="settler"));
        CHECK(c["shelter"]["kind"].str()==(c["stage"].str()=="toolUser" ? "treeNest" : "branchHut"));
        CHECK(c["band"].i64()>=12 && c["band"].i64()<=50 && c["diurnal"].boolean());
        CHECK(std::size_t(c["camp"].arr.size())==std::size_t((c["band"].i64()/8+1)*c["bands"].i64()));
        const auto& d=c["day"];
        CHECK(d["forage"].i64()+d["craft"].i64()+d["build"].i64()+d["social"].i64()==1000);
        std::set<std::string> tools;
        for (const auto& t:c["tools"].arr) tools.insert(t["name"].str());
        CHECK(tools.count("hammerstone") && tools.count("digging stick"));
        CHECK(tools.count("torch")==(fireStage ? 1u : 0u));
    }
    // Not every Earth grows a people, and the ones that do differ in age.
    CHECK(present>=12 && present<=28 && stages.size()>=3);
    // The same request gives the same reply.
    CHECK(invoke(R"({"preset":"earth","seed":5})").data==invoke(R"({"preset":"earth","seed":5})").data);
}

// The designer switch and the conditions.
void switches() {
    CHECK(mind(logged(R"({"preset":"earth","seed":0,"minds":"never"})"))["reason"].str()=="minds are off");
    CHECK(mind(logged(R"({"preset":"earth","seed":0,"minds":"always"})"))["present"].boolean());
    CHECK(mind(logged(R"({"preset":"earth","seed":2,"epochs":128,"minds":"always"})"))["reason"].str()=="history too short");
    // Thin oxygen starves the brain below a strict threshold.
    const auto thin=logged(R"({"preset":"earth","seed":2,"oxygenPermille":120,"threshold":900})");
    CHECK(thin["candidates"].arr[0]["oxygen"].i64()<1000 && mind(thin)["reason"].str()=="potential below threshold");
    invoke(R"({"minds":"maybe"})",false);
    invoke(R"({"threshold":0})",false);
    invoke(R"({"evolve":false})",false);
}

// Shelters, fire and the body follow the planet.
void planets() {
    auto at=[](const std::string& planet) { return logged("{"+planet+",\"seed\":5,\"minds\":\"always\"}"); };
    const auto earth=at(R"("preset":"earth")");
    CHECK(culture(earth)["shelter"]["kind"].str()=="branchHut" && culture(earth)["fire"].boolean());
    const auto cold=at(R"("temperatureC":-12)");
    CHECK(culture(cold)["shelter"]["kind"].str()=="snowDome" && culture(cold)["shelter"]["material"].str()=="ice");
    // A heavy world: burrows, lower shelters, and a six-legged hunter stands on four legs.
    const auto heavy=at(R"("gravityMilliG":3000)");
    CHECK(culture(heavy)["shelter"]["kind"].str()=="burrow" && mind(heavy)["upright"].boolean());
    CHECK(mind(heavy)["body"]["legPairs"].i64()==2);
    CHECK(culture(heavy)["shelter"]["heightMm"].i64()<culture(earth)["shelter"]["heightMm"].i64());
    // Without oxygen to burn there is no fire, whatever the age.
    const auto thin=at(R"("oxygenPermille":120)");
    CHECK(!culture(thin)["fire"].boolean());
    for (const auto& t:culture(thin)["tools"].arr) CHECK(t["name"].str()!="torch");
    // A dim red star: night people.
    CHECK(!culture(at(R"("redPermille":950,"lightPermille":300)"))["diurnal"].boolean());
    // Light worlds sling stones.
    bool sling=false;
    const auto light=at(R"("gravityMilliG":600)");   // keep the reply alive through the loop
    for (const auto& t:culture(light)["tools"].arr) sling|=t["name"].str()=="sling";
    CHECK(sling);
}
}

int main(int argc,char** argv) {
    try {
        if (argc>2 && std::string(argv[1])=="--dump") { std::cout<<invoke(argv[2]).data<<"\n"; return 0; }
        earth();
        switches();
        planets();
        if (argc>1) std::ofstream(argv[1])<<transcript;
        std::cout<<"sapience: ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"sapience: "<<e.what()<<"\n";
        return 1;
    }
}
