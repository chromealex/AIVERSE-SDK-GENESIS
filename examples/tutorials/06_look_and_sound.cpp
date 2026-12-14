// Tutorial 6 (docs/tutorials/06-look-and-sound.md): coats that match where an animal lives, and
// voices that follow its body and the planet's air.
#include "Common.h"
#include <fstream>

namespace {
std::string rgb(const tutorial::json::Value& c) {
    char text[32];
    std::snprintf(text,sizeof text,"#%02x%02x%02x",(int)(c.arr.at(0).num()*255+.5),(int)(c.arr.at(1).num()*255+.5),(int)(c.arr.at(2).num()*255+.5));
    return text;
}
} // namespace

int main() {
    aiverse::plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // 1. The same grazer in three places. Colour comes from the backdrop it hides against.
    std::string forestBase,tundraBase;
    // month 0 is the northern spring equinox; month 7 brings snow to the tundra.
    for (const char* place : {R"("biome":"broadleaf-forest")",R"("biome":"desert")",R"("biome":"tundra","month":7)"}) {
        const std::string biome=place;
        const auto reply=tutorial::call("coat",std::string(R"({"schema":1,"niche":"grazer",)")+place+"}");
        const auto& coat=reply["coat"];
        std::printf("grazer in %-17s %-5s %s %s, %s pattern, base %s\n",reply["biome"]["kind"].str().c_str(),
            reply["biome"]["snow"].boolean() ? "snow" : "",coat["strategy"].str().c_str(),
            coat["texture"]["cover"].str().c_str(),coat["markings"]["pattern"].str().c_str(),rgb(coat["palette"]["base"]).c_str());
        if (biome.find("forest")!=std::string::npos) forestBase=rgb(coat["palette"]["base"]);
        if (biome.find("tundra")!=std::string::npos) tundraBase=rgb(coat["palette"]["base"]);
    }
    // 2. Age: a newborn wears juvenile markings.
    const auto fawn=tutorial::call("coat",R"({"schema":1,"niche":"grazer","agePermille":0})");
    std::printf("newborn: %s, %s pattern\n",fawn["coat"]["phenotype"]["stage"].str().c_str(),fawn["coat"]["markings"]["pattern"].str().c_str());
    // The reply also carries a morphospace/1 `vector` with the coat applied: hand it to the mesher.

    // 3. Voices: organ and pitch per niche. Bigger bodies call lower.
    const auto voice=tutorial::call("voice",R"({"schema":1,"preset":"earth"})");
    for (const auto& kit : voice["kits"].arr)
        std::printf("  %-8s %-12s in %-5s %8.1f Hz\n",kit["niche"].str().c_str(),kit["organ"].str().c_str(),kit["medium"].str().c_str(),
            kit["fundamentalMilliHz"].num()/1000);
    // `audio` is ready for the engine's audio.json: synth recipes per sound and spatial settings.
    std::ofstream("genesis-earth-audio.json") << aiverse::plugins::json::dump(voice["audio"]);
    std::printf("wrote genesis-earth-audio.json with %zu sounds\n",voice["audio"]["sounds"].obj.size());

    // 4. A heavier planet: its predator is small and cold-blooded, and hisses instead of roaring.
    const auto heavy=tutorial::call("voice",R"({"schema":1,"preset":"superEarth"})");
    const auto& heavyPredator=heavy["kits"].arr.at(1);
    std::printf("superEarth predator: %s, %.1f Hz\n",heavyPredator["organ"].str().c_str(),heavyPredator["fundamentalMilliHz"].num()/1000);

    tutorial::expect(forestBase!=tundraBase,"coats follow the backdrop");
    tutorial::expect(fawn["coat"]["phenotype"]["stage"].str()=="juvenile","age changes the coat");
    tutorial::expect(voice["kits"].arr.size()==5,"one voice kit per niche");
    tutorial::expect(heavyPredator["fundamentalMilliHz"].i64()!=voice["kits"].arr.at(1)["fundamentalMilliHz"].i64(),"the planet changes voices");
    return 0;
}
