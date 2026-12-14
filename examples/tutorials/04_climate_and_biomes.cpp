// Tutorial 4 (docs/tutorials/04-climate-and-biomes.md): one planet is many places. `biomes` splits
// a planet into climate cells with their own plants, animals, food web and seasons.
#include "Common.h"
#include <set>

namespace {
int summarise(const char* name,const tutorial::json::Value& reply) {
    const auto& climate=reply["climate"];
    std::printf("%s: %s, %lld biomes, %zu links\n",name,climate["locked"].boolean() ? "tidally locked" :
        (climate["seasons"].boolean() ? "seasons" : "no seasons"),(long long)reply["biomes"].arr.size(),reply["links"].arr.size());
    int shown=0;
    for (const auto& b : reply["biomes"].arr) {           // sorted by area, largest first
        if (b["marine"].boolean() || shown==3) continue;
        ++shown;
        int animals=0;
        for (const auto& a : b["animals"].arr) animals+=a["present"].boolean();
        const long long h=b["hemisphere"].i64();
        std::printf("  %-17s %-5s %6lld ppm of the surface, %4lld g/m2/yr plants, %d animal niches\n",b["kind"].str().c_str(),
            h>0 ? "north" : (h<0 ? "south" : ""),(long long)b["areaPpm"].i64(),(long long)b["nppGm2"].i64(),animals);
    }
    return (int)reply["biomes"].arr.size();
}
} // namespace

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    const auto earth=tutorial::call("biomes",R"({"schema":1,"preset":"earth"})");
    summarise("earth",earth);

    // Who lives in the largest forest, and how energy flows through it.
    const tutorial::json::Value* forest=nullptr;
    for (const auto& b : earth["biomes"].arr) if (b["kind"].str()=="broadleaf-forest") { forest=&b; break; }
    tutorial::expect(forest!=nullptr,"Earth has a broadleaf forest");
    for (const auto& a : (*forest)["animals"].arr)
        if (a["present"].boolean())
            std::printf("  forest %-8s %-11s %s\n",a["niche"].str().c_str(),a["activity"].str().c_str(),a["description"].str().c_str());

    // Links tie biomes together: migrations in the lean season, hunting trips across borders.
    for (const auto& link : earth["links"].arr) {
        if (link["type"].str()!="migration") continue;
        std::printf("  %s migrate %lld km from biome %lld to %lld (%s)\n",link["niche"].str().c_str(),
            (long long)link["distanceKm"].i64(),(long long)link["from"].i64(),(long long)link["to"].i64(),link["why"].str().c_str());
        break;
    }

    // A tidally locked planet: one face to the star, no seasons, a different set of places.
    const auto locked=tutorial::call("biomes",R"({"schema":1,"preset":"locked"})");
    summarise("locked",locked);

    std::set<std::string> earthKinds,lockedKinds;
    for (const auto& b : earth["biomes"].arr) earthKinds.insert(b["kind"].str());
    for (const auto& b : locked["biomes"].arr) lockedKinds.insert(b["kind"].str());
    tutorial::expect(earth["climate"]["seasons"].boolean(),"Earth has seasons");
    tutorial::expect(!locked["climate"]["seasons"].boolean(),"a locked planet has none");
    tutorial::expect(earthKinds!=lockedKinds,"the two planets have different biomes");
    return 0;
}
