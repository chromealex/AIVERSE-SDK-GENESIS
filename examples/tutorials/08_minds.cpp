// Tutorial 8 (docs/tutorials/08-minds.md): a sapient species late in evolution: who could become
// one, who did, and what culture it reached on this planet.
#include "Common.h"

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // By default a mind awakens only by chance; most planets stay without one.
    const auto natural=tutorial::call("sapience",R"({"schema":1,"preset":"earth"})");
    std::printf("natural: %s\n",natural["mind"]["present"].boolean() ? "a mind awakened" : natural["mind"]["reason"].str().c_str());
    for (const auto& c : natural["candidates"].arr)
        std::printf("  candidate %-8s hands %-10s potential %4lld\n",c["niche"].str().c_str(),c["hands"].str().c_str(),(long long)c["potential"].i64());

    // A story planet: force the best candidate to awaken.
    const auto story=tutorial::call("sapience",R"({"schema":1,"preset":"earth","minds":"always"})");
    const auto& mind=story["mind"];
    const auto& culture=mind["culture"];
    std::printf("awakened at epoch %lld: %s, %lld mm tall\n",(long long)mind["awakened"].i64(),mind["description"].str().c_str(),
        (long long)mind["heightMm"].i64());
    std::printf("  culture %s, fire %s, %zu tools:",culture["stage"].str().c_str(),culture["fire"].boolean() ? "yes" : "no",culture["tools"].arr.size());
    for (const auto& t : culture["tools"].arr) std::printf(" %s;",t["name"].str().c_str());
    std::printf("\n");

    tutorial::expect(!natural["candidates"].arr.empty(),"Earth has candidate species");
    tutorial::expect(mind["present"].boolean(),"\"minds\":\"always\" awakens one");
    tutorial::expect(!culture["tools"].arr.empty(),"a mind makes tools");
    return 0;
}
