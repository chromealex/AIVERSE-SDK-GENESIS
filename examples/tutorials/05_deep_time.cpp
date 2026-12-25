// Tutorial 5 (docs/tutorials/05-deep-time.md): `history` runs evolution in every biome for many
// epochs, with catastrophes, and returns the tree of life and what survives.
#include "Common.h"

namespace {
void summarise(const char* name,const tutorial::json::Value& h) {
    std::printf("%s: %lld lines ever, %lld alive, %lld extinctions, %lld colonisations\n",name,
        (long long)h["lines"].i64(),(long long)h["alive"].i64(),(long long)h["extinctions"].i64(),(long long)h["colonisations"].i64());
    for (const auto& e : h["events"].arr)
        std::printf("  epoch %4lld %-10s killed %lld lines, recovered at %lld\n",(long long)e["epoch"].i64(),e["type"].str().c_str(),
            (long long)e["extinctions"].i64(),(long long)e["recoveredAt"].i64());
}
} // namespace

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // Natural history: the planet rolls its own droughts, eruptions and ice ages.
    const auto natural=tutorial::call("history",R"({"schema":1,"preset":"earth","epochs":1024})");
    summarise("natural",natural);

    // The designer's hand: the same planet, one volcanic winter at epoch 500.
    const auto eruption=tutorial::call("history",R"({"schema":1,"preset":"earth","epochs":1024,)"
        R"("events":[{"type":"eruption","epoch":500,"length":24,"strengthPermille":1000}]})");
    summarise("eruption",eruption);

    // What lives in a biome at the end, and how long its line has held the niche.
    for (const auto& biome : eruption["biomes"].arr) {
        if (biome["kind"].str()!="broadleaf-forest") continue;
        for (const auto& s : biome["species"].arr)
            std::printf("  forest %-8s line %5lld since epoch %4lld: %s\n",s["niche"].str().c_str(),(long long)s["line"].i64(),
                (long long)s["since"].i64(),s["description"].str().c_str());
        break;
    }
    // The tree: every line with its parent, birth, death and cause.
    const auto& root=eruption["tree"].arr.at(0);
    std::printf("  first line: %s in biome %lld, %s at epoch %lld\n",root["niche"].str().c_str(),(long long)root["biome"].i64(),
        root["cause"].str().c_str(),(long long)root["died"].i64());

    tutorial::expect(eruption["events"].arr.size()==1 && eruption["events"].arr[0]["type"].str()=="eruption","the eruption happened");
    tutorial::expect(natural["lines"].i64()!=eruption["lines"].i64(),"a catastrophe changes history");
    tutorial::expect(eruption["alive"].i64()>0,"life survives the volcanic winter");
    // Same request, same history: worlds can be shared as a seed.
    const auto again=tutorial::call("history",R"({"schema":1,"preset":"earth","epochs":1024})");
    tutorial::expect(again["lines"].i64()==natural["lines"].i64(),"history is deterministic");
    return 0;
}
