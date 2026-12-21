// Atlas of a planet's life (src/Atlas.h), method `atlas`: Earth gets its archetypes on one
// closed tree with reasons for every trait; Mars only microbes under the ice; Venus nothing;
// a planet outside the biome model's range (Proxima b) falls back to planet-wide plans and
// keeps its land plants only where the exoplanet model lets them grow. Writes the replies to
// a file for mode parity.
#include "AtlasId.h"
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
    CHECK(a["claim"].str()=="observed");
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
    // The stage is what the conditions allow; life is a fact on today's Earth only.
    CHECK(proxima["claim"].str()=="conditions" && mars["claim"].str()=="conditions" && !proxima["exoplanet"].find("odds"));
    CHECK(atlas(R"({"planet":"mars","odds":1})")["exoplanet"]["odds"]["levels"].arr.size()==3);
    invoke(R"({"planet":"mars","odds":2})",false);
    CHECK(count(proxima,"plant")>=1 && count(proxima,"animal")==0);
    closed(proxima);
    // World keys alone: no exoplanet block, animals assumed possible.
    const auto world=atlas(R"({"gravityMilliG":2500,"epochs":512})");
    CHECK(!world.find("exoplanet") && count(world,"animal")>0);
    closed(world);
    invoke(R"({"planet":"earth","extinct":999})",false);
    invoke(R"({"planet":"earth","plans":2})",false);
}
std::set<std::string> ids(const V& a,const std::string& kingdom) {
    std::set<std::string> out;
    for (const auto& s:a["species"].arr) if (s["kingdom"].str()==kingdom) out.insert(s["id"].str());
    return out;
}
int common(const std::set<std::string>& a,const std::set<std::string>& b) {
    int n=0;
    for (const auto& x:a) n+=b.count(x);
    return n;
}

// Id scheme 2 (src/AtlasId.h): ids say what the species is, are unique, and survive model changes
// that leave the species the same; saved ids are found again with `resolve`.
void stableIds() {
    namespace id=aiverse::genesis::atlasid;
    CHECK(id::slug(" Broadleaf  forest/2 ")=="broadleaf-forest-2" && id::slug("endo/endotherm/fur/2/0")=="endo-endotherm-fur-2-0");
    CHECK(id::animal("grazer","endo/endotherm/fur/2/0",id::biomeToken("broadleaf-forest","temperate",1))==
          "a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-n");
    CHECK(id::legacy("a17") && id::legacy("f3") && !id::legacy("a.grazer") && !id::legacy("a") && !id::legacy("x3"));
    const auto p=id::parse("a.grazer.exo-x.tundra-polar-n~2");
    CHECK(p.kingdom=='a' && p.p.size()==3 && p.p[2]=="tundra-polar-n");
    {
        const std::vector<std::string> have{"a.grazer.x.tundra-polar-n","a.grazer.y.desert-tropical-n","a.predator.x.tundra-polar-n"};
        auto r=id::resolve("a.grazer.x.tundra-polar-s",have);
        CHECK(r.index==0 && r.match==id::Match::nearest);
        r=id::resolve("a.grazer.y.tundra-polar-n",have);   // body plan outweighs the biome
        CHECK(r.index==1 && r.match==id::Match::nearest);
        r=id::resolve("a.swimmer.x.sea-polar-n",have);
        CHECK(r.index<0 && r.match==id::Match::none);
        r=id::resolve("a5",have,{"a1","a5","a9"});
        CHECK(r.index==1 && r.match==id::Match::legacy);
        CHECK(id::resolve("a6",have,{"a1","a5","a9"}).index<0);
    }
    const auto a=atlas(R"({"planet":"earth","epochs":1024})");
    CHECK(a["idScheme"].i64()==2);
    std::set<std::string> all, forms;
    for (const auto& s:a["species"].arr) {
        const auto x=s["id"].str();
        CHECK(all.insert(x).second);
        CHECK(x.size()>2 && x[1]=='.' && x[0]==s["kingdom"].str()[0] && !s["legacyId"].str().empty());
        if (s["kingdom"].str()=="animal") CHECK(id::parse(x).p.size()==3 && id::parse(x).p[0]==s["group"].str());
    }
    for (const auto& f:a["forms"].arr) CHECK(forms.insert(f["id"].str()).second && f["id"].str().rfind("f.",0)==0);
    // Other seeds and longer histories renumber every line; the ids mostly stay.
    for (const char* other : {R"({"planet":"earth","epochs":1024,"seed":7})",R"({"planet":"earth","epochs":2048})"}) {
        const auto b=atlas(other);
        CHECK(ids(b,"plant")==ids(a,"plant") && ids(b,"microbe")==ids(a,"microbe"));
        const auto x=ids(a,"animal"), y=ids(b,"animal");
        std::cout<<other<<": animal ids kept "<<common(x,y)<<"/"<<x.size()<<"\n";
        CHECK(common(x,y)*2>=int(x.size()));
        // Every id of the first atlas is found in the second: exactly or the nearest of its niche.
        std::string req=std::string(other).substr(0,std::string(other).size()-1)+",\"plans\":0,\"resolve\":[";
        int n=0;
        for (const auto& s:x) {
            if (n==64) break;
            req+=(n++ ? ",\"" : "\"")+s+"\"";
        }
        req+="]}";
        CHECK(n>=8 && req.size()<16384);
        const auto r=atlas(req);
        CHECK(r["resolved"].arr.size()==std::size_t(n));
        for (const auto& v:r["resolved"].arr) {
            CHECK(v["match"].str()=="exact" || v["match"].str()=="nearest");
            CHECK(id::parse(v["species"].str()).p[0]==id::parse(v["id"].str()).p[0]);
            if (y.count(v["id"].str())) CHECK(v["match"].str()=="exact" && v["species"].str()==v["id"].str());
        }
    }
    // A planet of the same kind with other numbers (heavier) keeps its plants' and microbes' ids.
    const auto g1=atlas(R"({"gravityMilliG":2500,"epochs":512})"), g2=atlas(R"({"gravityMilliG":2600,"epochs":512})");
    std::cout<<"gravity 2.5 -> 2.6 g: animal ids kept "<<common(ids(g1,"animal"),ids(g2,"animal"))<<"/"<<ids(g1,"animal").size()<<"\n";
    CHECK(common(ids(g1,"animal"),ids(g2,"animal"))*2>=int(ids(g1,"animal").size()));
    // Legacy ids of the same reply still resolve; old ids from another reply do not pretend to.
    const auto first=a["species"].arr.front();
    const auto r=atlas(R"({"planet":"earth","epochs":1024,"plans":0,"resolve":[")"+first["legacyId"].str()+R"(","a999999","nonsense"]})");
    CHECK(r["resolved"].arr[0]["match"].str()=="legacy" && r["resolved"].arr[0]["species"].str()==first["id"].str());
    CHECK(r["resolved"].arr[1]["match"].str()=="none" && r["resolved"].arr[1]["species"].type==V::Type::Null);
    CHECK(r["resolved"].arr[2]["match"].str()=="none");
    invoke(R"({"planet":"earth","resolve":"a1"})",false);
    invoke(R"({"planet":"earth","resolve":[1]})",false);
}

// biosphere:1 puts the odds of each stage (both readings of Earth's record) on its tree node.
void biosphereOdds() {
    const auto a=atlas(R"({"planet":"earth","biosphere":1})");
    CHECK(a["biosphere"]["hypotheses"].arr.size()==2 && a["biosphere"]["window"]["endGyr"].num()>4.57);
    int marked=0;
    for (const auto& n:a["tree"].arr) {
        if (!n.find("odds")) continue;
        ++marked;
        const auto& o=n["odds"];
        CHECK(o["gated"]["ever"].num()>0 && o["gated"]["ever"].num()<=1 && o["hard"]["ever"].num()<=o["gated"]["ever"].num());
        if (n["id"].str()=="life") CHECK(o["step"].str()=="life" && o["gated"]["medianGyr"].num()<1);
        if (n["id"].str()=="animals") CHECK(o["step"].str()=="animals" && o["gated"]["medianGyr"].num()>3);
    }
    CHECK(marked>=2);   // life and photosynthesis; animals when the tree has an animals clade (planet mode)
    CHECK(!atlas(R"({"planet":"earth"})").find("biosphere"));
    invoke(R"({"planet":"earth","biosphere":2})",false);
}
} // namespace

int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        earth();
        others();
        stableIds();
        biosphereOdds();
        if (argc>1) std::ofstream(argv[1])<<dumped;
        std::cout<<"atlas ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"atlas failed: "<<e.what()<<"\n";
        return 1;
    }
}
