// Tutorial 2 (docs/tutorials/02-another-world.md): change the physics, get another fauna.
#include "Common.h"
#include <string>

namespace {
tutorial::json::Value grazer(const std::string& planet) {
    const auto reply=tutorial::call("bodyplan","{\"schema\":1,"+planet+"}");
    return reply["plans"].arr.at(0);   // grazer, predator, flyer, crawler, swimmer
}
}

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // Every parameter moves the result smoothly; nothing is looked up by preset name.
    long long previous=1LL<<40;
    for (int g=500;g<=3000;g+=500) {
        const auto plan=grazer("\"gravityMilliG\":"+std::to_string(g));
        const long long length=plan["lengthMm"].i64();
        std::printf("gravity %4d milli-g: grazer %4lld mm, %lld leg pairs, %s\n",g,length,
                    (long long)plan["legPairs"].i64(),plan["description"].str().c_str());
        tutorial::expect(length<=previous,"heavier worlds grow shorter grazers");
        previous=length;
    }
    const auto hot=grazer(R"("temperatureC":35)");
    const auto irradiated=grazer(R"("radiationPermille":3000)");
    std::printf("hot world: %s\nirradiated world: %s\n",hot["description"].str().c_str(),irradiated["description"].str().c_str());
    tutorial::expect(hot["thermo"].str()=="ectotherm","a hot world favours cold-blooded grazers");
    tutorial::expect(grazer(R"("gravityMilliG":2500)")["legPairs"].i64()==3,"2.5 g grows six-legged grazers");
    return 0;
}
