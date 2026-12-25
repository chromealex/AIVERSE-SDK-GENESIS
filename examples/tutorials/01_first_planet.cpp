// Tutorial 1 (docs/tutorials/01-first-planet.md): ask GENESIS what lives on a planet.
#include "Common.h"

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");

    // 1. Is this plugin the one this code was written for?
    const auto api=tutorial::call("api","{}");
    std::printf("GENESIS SDK %s (%s)\n",api["sdk"].str().c_str(),api["license"].str().c_str());

    // 2. One call: a planet and a designer brief. "schema" pins the reply layout we read below.
    const auto world=tutorial::call("world",
        R"({"preset":"earth","seed":7,"schema":29,"creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})");
    const auto& planet=world["planet"];
    std::printf("planet %s: %lld milli-g, %lld C, ocean %lld permille\n",world["preset"].str().c_str(),
        (long long)planet["gravityMilliG"].i64(),(long long)planet["temperatureC"].i64(),(long long)planet["oceanPermille"].i64());

    // 3. Body plans: one per animal niche, derived from the planet's physics.
    int viable=0;
    for (const auto& plan : world["bodyPlans"].arr) {
        if (!plan["viable"].boolean()) continue;
        ++viable;
        std::printf("  %-9s %5lld mm  %s\n",plan["niche"].str().c_str(),(long long)plan["lengthMm"].i64(),
                    plan["description"].str().c_str());
    }
    // 4. Plant layers.
    for (const auto& layer : world["plantPlans"].arr)
        if (layer["viable"].boolean())
            std::printf("  %-9s %5lld mm  %s\n",layer["layer"].str().c_str(),(long long)layer["heightMm"].i64(),
                        layer["description"].str().c_str());
    // 5. Named species for the brief.
    for (const auto& c : world["creatures"].arr)
        std::printf("  species %s (%s), %lld mm\n",c["name"].str().c_str(),c["role"].str().c_str(),(long long)c["sizeMm"].i64());

    tutorial::expect(viable==5,"Earth has a viable plan for all five niches");
    tutorial::expect(world["creatures"].arr.size()==3,"the brief asked for three species");
    return 0;
}
