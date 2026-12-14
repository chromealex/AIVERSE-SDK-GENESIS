// Tutorial 7 (docs/tutorials/07-hidden-life.md): the life you don't see at first glance:
// partnerships and parasites, the sea by depth, and swarms of small things.
#include "Common.h"

namespace {
const tutorial::json::Value& biome(const tutorial::json::Value& reply,const char* kind) {
    for (const auto& b : reply["biomes"].arr) if (b["kind"].str()==kind) return b;
    std::fprintf(stderr,"no %s biome\n",kind);
    std::exit(1);
}
} // namespace

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // 1. Ties: who depends on whom in a forest.
    const auto ties=tutorial::call("symbiosis",R"({"schema":1,"preset":"earth"})");
    const auto& forest=biome(ties,"broadleaf-forest");
    std::printf("forest plants depend on pollinators: %lld permille\n",(long long)forest["pollinatorDependencePermille"].i64());
    for (const auto& m : forest["mutualisms"].arr)
        std::printf("  %-22s %s + %s: %s\n",m["kind"].str().c_str(),m["a"].str().c_str(),m["b"].str().c_str(),m["why"].str().c_str());
    std::printf("  %zu parasites\n",forest["parasites"].arr.size());

    // 2. The sea by depth: light, cold and pressure shape each zone's swimmers.
    const auto depths=tutorial::call("depths",R"({"schema":1,"preset":"earth"})");
    const auto& column=depths["columns"].arr.at(0);
    std::printf("%s column, floor at %lld m:\n",column["kind"].str().c_str(),(long long)column["floorM"].i64());
    for (const auto& z : column["zones"].arr)
        std::printf("  %-9s %5lld-%5lld m  glow %4lld  eyes %4lld  %s\n",z["zone"].str().c_str(),(long long)z["topM"].i64(),
            (long long)z["bottomM"].i64(),(long long)z["glowPermille"].i64(),(long long)z["eyePermille"].i64(),
            z["swimmer"]["description"].str().c_str());

    // 3. Swarms: ants, midges, fireflies. Draw them as particles, not as animals.
    const auto micro=tutorial::call("microfauna",R"({"schema":1,"preset":"earth"})");
    for (const auto& s : biome(micro,"broadleaf-forest")["swarms"].arr)
        std::printf("  forest %-11s %2lld mm, %4lld per 100 m2, %s\n",s["kind"].str().c_str(),(long long)s["sizeMm"].i64(),
            (long long)s["perHundredM2"].i64(),s["hours"].str().c_str());

    tutorial::expect(!forest["mutualisms"].arr.empty(),"a forest has partnerships");
    tutorial::expect(column["zones"].arr.size()>=3,"the open ocean has several depth zones");
    tutorial::expect(!biome(micro,"broadleaf-forest")["swarms"].arr.empty(),"a forest has swarms");
    return 0;
}
