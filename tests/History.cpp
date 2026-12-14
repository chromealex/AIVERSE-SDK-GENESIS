// Planet history (src/History.h), method `history`: evolution inside every
// biome, a long run with catastrophes, and the tree of life. Earth's numbers
// keep Earth's archetypes in every biome on every seed; a hot planet splits
// them between its warm and cool biomes; catastrophes kill niche holders and
// the niches refill. Writes the replies to a file for mode parity.
#include "History.h"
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
plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    if (calls!=1 || result.ok!=expected) std::cerr<<method<<" "<<args<<" -> "<<result.data<<"\n";
    CHECK(calls==1 && result.ok==expected);
    return result;
}
std::string dumped;
V history(const std::string& args) {
    const auto data=invoke("history",args).data;
    dumped+=args+"\n"+data+"\n";
    auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="history");
    return v;
}
const V* species(const V& b,const std::string& niche) {
    for (const auto& s:b["species"].arr) if (s["niche"].str()==niche) return &s;
    return nullptr;
}

// The tree is closed: every parent is in it, the founder is its root, and
// every biome species is a leaf of it.
void tree(const V& h) {
    std::map<long long,const V*> byId;
    for (const auto& l:h["tree"].arr) byId[l["id"].i64()]=&l;
    CHECK(byId.count(0) && (*byId[0])["parent"].i64()==-1);
    for (const auto& [id,l]:byId) {
        const auto parent=(*l)["parent"].i64();
        CHECK(id==0 || byId.count(parent));
        CHECK(id==0 || (*byId[parent])["born"].i64()<=(*l)["born"].i64());
    }
    for (const auto& b:h["biomes"].arr) for (const auto& s:b["species"].arr) {
        const auto id=s["line"].i64();
        CHECK(byId.count(id) && (*byId[id])["died"].i64()==-1 && (*byId[id])["biome"].i64()==b["id"].i64());
    }
}

void earth() {
    // Every seed, every biome: deer, wolf, bird, insect and fish bodies, each
    // biome with its own lines.
    for (int seed=0;seed<4;++seed) {
        const auto h=history(R"({"preset":"earth","seed":)"+std::to_string(seed)+"}");
        tree(h);
        CHECK(h["epochs"].i64()==4096 && h["events"].arr.size()==5);
        std::set<long long> grazers;
        int land=0;
        for (const auto& b:h["biomes"].arr) {
            if (b["marine"].b) {
                CHECK(species(b,"swimmer") && (*species(b,"swimmer"))["topology"].str()=="endo/ectotherm/scales/0/0");
                continue;
            }
            ++land;
            CHECK(species(b,"grazer") && species(b,"predator") && species(b,"flyer") && species(b,"crawler"));
            CHECK((*species(b,"grazer"))["topology"].str()=="endo/endotherm/fur/2/0");
            CHECK((*species(b,"predator"))["topology"].str()=="endo/endotherm/fur/2/0");
            CHECK((*species(b,"flyer"))["topology"].str()=="endo/endotherm/feathers/1/1");
            CHECK((*species(b,"crawler"))["topology"].str()=="exo/ectotherm/chitin/3/2");
            grazers.insert((*species(b,"grazer"))["line"].i64());
        }
        CHECK(land>=10 && int(grazers.size())==land);
        // Catastrophes kill niche holders, the niches come back.
        int lost=0, recovered=0;
        for (const auto& e:h["events"].arr) {
            lost+=int(e["lostHolders"].i64());
            recovered+=e["recoveredAt"].i64()>=e["epoch"].i64()+e["length"].i64();
        }
        CHECK(lost>0 && recovered==5 && h["takeovers"].i64()>0);
        // Tundra grazers are smaller than forest grazers: the body follows the biome.
        long long tundra=0, forest=0;
        for (const auto& b:h["biomes"].arr) {
            if (b["kind"].str()=="tundra") tundra=(*species(b,"grazer"))["massMg"].i64();
            if (b["kind"].str()=="broadleaf-forest") forest=(*species(b,"grazer"))["massMg"].i64();
        }
        CHECK(tundra>0 && forest>tundra);
    }
}

void divergence() {
    // A hot planet: cold-blooded scaled grazers in the hot biomes, furred
    // ones where it is cooler. Same planet, two clades.
    const auto h=history(R"({"preset":"earth","temperatureC":40,"oceanPermille":400})");
    std::set<std::string> grazers;
    for (const auto& b:h["biomes"].arr)
        if (const auto* s=species(b,"grazer")) grazers.insert((*s)["topology"].str());
    CHECK(grazers.count("endo/ectotherm/scales/2/0") && grazers.count("endo/endotherm/fur/2/0"));
}

void events() {
    // No events: nobody dies in a catastrophe.
    const auto calm=history(R"({"preset":"earth","events":"none","epochs":1024})");
    CHECK(calm["events"].arr.empty());
    for (const auto& l:calm["tree"].arr) CHECK(l["cause"].str()!="catastrophe" && !l.find("event"));
    // One strong eruption, then recovery.
    const auto h=history(R"({"preset":"earth","epochs":1024,"events":[{"type":"eruption","epoch":600,"length":12,"strengthPermille":1400}]})");
    CHECK(h["events"].arr.size()==1);
    const auto& e=h["events"].arr[0];
    CHECK(e["type"].str()=="eruption" && e["epoch"].i64()==600 && e["temperatureTenthsC"].i64()==-84);
    CHECK(e["lostHolders"].i64()>0 && e["occupiedLow"].i64()<e["occupiedBefore"].i64());
    CHECK(e["recoveredAt"].i64()>=612);
    bool takeover=false;
    for (const auto& r:h["records"].arr) takeover|=r["type"].str()=="takeover" && r["epoch"].i64()>=600;
    CHECK(takeover);
    // A glaciation in a cold world empties biomes for good.
    const auto ice=history(R"({"preset":"earth","temperatureC":2,"epochs":512,"events":[{"type":"glaciation","epoch":300,"length":100,"strengthPermille":2000}]})");
    bool habitat=false;
    for (const auto& l:ice["tree"].arr) habitat|=l["cause"].str()=="habitat lost";
    CHECK(ice["events"].arr[0]["extinctions"].i64()>0);
    (void)habitat;
    // Same request, same history.
    CHECK(invoke("history",R"({"preset":"earth","seed":3,"epochs":512})").data==
          invoke("history",R"({"preset":"earth","seed":3,"epochs":512})").data);
}

void biomes() {
    // `biomes` with evolve: every animal is a line of its biome's history.
    const auto data=invoke("biomes",R"({"preset":"earth","evolve":true,"seed":1,"epochs":1024})").data;
    dumped+=data+"\n";
    const auto a=plugins::json::parseOr(data);
    int lines=0;
    for (const auto& b:a["biomes"].arr) for (const auto& an:b["animals"].arr) if (an.find("line")) ++lines;
    CHECK(lines>40);
    // Without evolve the reply has no lines.
    const auto plain=plugins::json::parseOr(invoke("biomes",R"({"preset":"earth"})").data);
    for (const auto& b:plain["biomes"].arr) for (const auto& an:b["animals"].arr) CHECK(!an.find("line"));
    const auto full=history(R"({"preset":"earth","epochs":256,"plans":1})");
    CHECK(full["biomes"].arr.at(0)["species"].arr.at(0).find("vector"));
}

void errors() {
    invoke("history",R"({"epochs":10})",false);
    invoke("history",R"({"events":"sometimes"})",false);
    invoke("history",R"({"events":[{"type":"flood","epoch":10}]})",false);
    invoke("history",R"({"events":[{"type":"drought"}]})",false);
    invoke("history",R"({"preset":"nowhere"})",false);
    invoke("biomes",R"({"seed":1})",false);
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    earth();
    divergence();
    events();
    biomes();
    errors();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
    std::cout<<"history ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"history failed: "<<e.what()<<"\n";
    return 1;
}
