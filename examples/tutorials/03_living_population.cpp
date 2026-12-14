// Tutorial 3 (docs/tutorials/03-living-population.md): a population of the grazer niche that
// breeds, mutates and is selected, with genes per lineage and a body vector for the mesher.
#include "Common.h"

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    const auto eco=tutorial::call("ecosystem",
        R"({"schema":"genesis.ecosystem/2","seed":"tutorial","niche":"grazer",)"
        R"("capacity":32,"windows":2048,"renewable":true,"peak_J":160,"every":512})");
    const auto& form=eco["form"];
    std::printf("niche %s, mean genome:",eco["config"]["niche"].str().c_str());
    for (const auto& [gene,value] : form["genes"].obj) std::printf(" %s=%s",gene.c_str(),value.str().c_str());
    std::printf("\n");
    int lines=0;
    for (const auto& line : eco["lines"].arr) {
        ++lines;
        std::printf("  line seed %s: %lld individuals\n",line["seed"].str().c_str(),(long long)line["count"].i64());
    }
    // form.vector / lines[].vector are morphospace/1 body vectors: feed them to the C++ body
    // generator (`morph export <vector> <seed> - out.glb --gait`) or to your own mesher.
    tutorial::expect(form["vector"].isObject(),"the population has a body vector");
    tutorial::expect(lines>=1,"at least one founder line survives");
    return 0;
}
