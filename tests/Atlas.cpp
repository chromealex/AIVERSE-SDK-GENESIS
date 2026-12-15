// Atlas of a planet's life (src/Atlas.h), method `atlas`: Earth gets its archetypes on one
// closed tree with reasons for every trait; Mars only microbes under the ice; Venus nothing;
// a planet outside the biome model's range (Proxima b) falls back to planet-wide plans and
// keeps its land plants only where the exoplanet model lets them grow. Writes the replies to
// a file for mode parity.
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
using V=plugins::json::Value;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
plugins::Result invoke(const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis","atlas",args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    if (calls!=1 || result.ok!=expected) std::cerr<<args<<" -> "<<result.data<<result.error<<"\n";
    CHECK(calls==1 && result.ok==expected);
    return result;
}
std::string dumped;
V atlas(const std::string& args) {
    const auto data=invoke(args).data;
    dumped+=args+"\n"+data+"\n";
    auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="atlas");
    return v;
}

// Every tree node has its parent in the tree, there is one root, every species is on the
// tree once, and every mesh form lists species that point back at it.
void closed(const V& a) {
    std::map<std::string,const V*> nodes;
    int roots=0;
    for (const auto& n:a["tree"].arr) { CHECK(!nodes.count(n["id"].str())); nodes[n["id"].str()]=&n; }
    std::map<std::string,int> onTree;
    for (const auto& n:a["tree"].arr) {
        if (n["parent"].type==V::Type::Null) ++roots; else CHECK(nodes.count(n["parent"].str()));
        if (n["kind"].str()=="species") ++onTree[n["species"].str()];
    }
    CHECK(roots==1);
    std::map<std::string,std::string> formOf;
    for (const auto& s:a["species"].arr) {
        CHECK(onTree[s["id"].str()]==1);
        CHECK(s["reasons"].isArray() && !s["reasons"].arr.empty());
        for (const auto& r:s["reasons"].arr) CHECK(!r["because"].str().empty());
        if (s["kingdom"].str()!="microbe") { CHECK(s["vector"].isObject()); formOf[s["id"].str()]=s["mesh"].str(); }
    }
    for (const auto& f:a["forms"].arr) {
        CHECK(f["vector"].isObject());
        for (const auto& id:f["species"].arr) CHECK(formOf[id.str()]==f["id"].str());
    }
    for (const auto& r:a["species"].arr) for (const auto& x:r["reasons"].arr) for (const auto& k:x["sources"].arr) {
        bool found=false;
        for (const auto& s:a["sources"].arr) found|=s["key"].str()==k.str();
        CHECK(found);
    }
}
int count(const V& a,const std::string& kingdom) {
    int n=0;
    for (const auto& s:a["species"].arr) n+=s["kingdom"].str()==kingdom;
    return n;
}
bool has(const V& a,const std::string& niche,const std::string& topology) {
    for (const auto& s:a["species"].arr) if (s["group"].str()==niche && s["topology"].str()==topology) return true;
    return false;
}

void earth() {
    const auto a=atlas(R"({"planet":"earth","epochs":1024})");
    CHECK(a["stage"].str()=="animals" && a["mode"].str()=="biomes");
    closed(a);
    CHECK(count(a,"animal")>=20 && count(a,"plant")>=4 && count(a,"microbe")>=1);
    // Earth's archetypes: deer, wolf, bird, beetle, fish.
    CHECK(has(a,"grazer","endo/endotherm/fur/2/0") && has(a,"predator","endo/endotherm/fur/2/0"));
    CHECK(has(a,"flyer","endo/endotherm/feathers/1/1") && has(a,"crawler","exo/ectotherm/chitin/3/2"));
    CHECK(has(a,"swimmer","endo/ectotherm/scales/0/0"));
    // Fewer meshes than species: close relatives share one.
    CHECK(a["forms"].arr.size()<a["species"].arr.size());
    // Reasons name the planet's numbers: the grazer's size cites gravity and productivity.
    bool cited=false;
    for (const auto& s:a["species"].arr) if (s["group"].str()=="grazer")
        for (const auto& r:s["reasons"].arr) if (r["trait"].str()=="size")
            cited=r["because"].str().find("gravity")!=std::string::npos && r["drivers"].arr.size()>=4;
    CHECK(cited);
    CHECK(a["exoplanet"]["why"].isArray() && a["history"]["lines"].i64()>100);
    // Extinct niche holders are on the tree, at most `extinct` of them.
    int extinct=0;
    for (const auto& n:a["tree"].arr) extinct+=n["kind"].str()=="extinct";
    CHECK(extinct>0 && extinct<=24);
    const auto none=atlas(R"({"planet":"earth","epochs":256,"extinct":0,"plans":0})");
    for (const auto& n:none["tree"].arr) CHECK(n["kind"].str()!="extinct");
    for (const auto& s:none["species"].arr) CHECK(!s.find("vector"));
}

void others() {
    const auto mars=atlas(R"({"planet":"mars"})");
    CHECK(mars["stage"].str()=="subsurface" && count(mars,"microbe")>=1 && count(mars,"plant")==0 && count(mars,"animal")==0);
    CHECK(mars["forms"].arr.empty());
    closed(mars);
    const auto venus=atlas(R"({"planet":"venus"})");
    CHECK(venus["stage"].str()=="none" && venus["species"].arr.empty() && venus["tree"].arr.size()==1);
    const auto proxima=atlas(R"({"planet":"proxima-b"})");
    CHECK(proxima["stage"].str()=="plants" && proxima["mode"].str()=="planet");
    CHECK(count(proxima,"plant")>=1 && count(proxima,"animal")==0);
    closed(proxima);
    // World keys alone: no exoplanet block, animals assumed possible.
    const auto world=atlas(R"({"gravityMilliG":2500,"epochs":512})");
    CHECK(!world.find("exoplanet") && count(world,"animal")>0);
    closed(world);
    invoke(R"({"planet":"earth","extinct":999})",false);
    invoke(R"({"planet":"earth","plans":2})",false);
}
} // namespace

int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        earth();
        others();
        if (argc>1) std::ofstream(argv[1])<<dumped;
        std::cout<<"atlas ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"atlas failed: "<<e.what()<<"\n";
        return 1;
    }
}
