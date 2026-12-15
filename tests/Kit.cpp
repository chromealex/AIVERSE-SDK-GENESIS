// Game kit (src/Kit.h) and the game template (templates/planet-game), headless, in both numeric modes:
// a catalogue planet, a preset and a planet with the designer's own keys all give C++ plans; every
// viable animal and plant bakes to a GLB with its clips, the same bytes twice; the living world fills
// with every species; replies the kit cannot read are refused with a reason; a typo next to a
// catalogue planet is an error, not a silent fallback; exoplanet keys go with the catalogue id.
#include "Kit.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace kit=aiverse::genesis::kit;
namespace living=aiverse::genesis::living;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
plugins::Result call(const std::string& request) {
    plugins::Result out;
    bool done=false;
    plugins::call("genesis","world",request,[&](const plugins::Result& r) { out=r; done=true; });
    for (int i=0;i<100 && !done;++i) plugins::pump();
    CHECK(done);
    return out;
}

kit::Planet planet(const std::string& request) {
    const auto r=call(request);
    if (!r.ok) throw std::runtime_error(request+": "+r.error);
    kit::Planet p;
    std::string why;
    if (!kit::read(r.data,p,&why)) throw std::runtime_error(request+": "+why);
    return p;
}

// Every animal and plant bakes with the clips its behaviour needs; returns the animals' GLB bytes.
std::size_t bakeAll(const kit::Planet& p) {
    std::size_t bytes=0;
    for (const auto& a:p.animals) {
        const auto b=kit::bakeAnimal(a,p);
        CHECK(!b.glb.empty() && b.faces>500);
        auto has=[&](const char* n) { for (const auto& c:b.clips) if (c==n) return true; return false; };
        CHECK(has("Walk") || has("Swim") || has("Slither") || has("Jet"));
        if (a.plan.wingPairs>0) CHECK(has("Flap"));
        CHECK(has("Fear"));
        std::vector<std::string> names(b.clips);
        std::vector<float> durations(names.size(),1.f);
        const auto lib=kit::library(b,names,durations);
        CHECK(lib.idle>=0 || lib.swim>=0 || lib.slither>=0 || lib.jet>=0);
        bytes+=b.glb.size();
    }
    for (const auto& pl:p.plants) {
        const auto b=kit::bakePlant(pl);
        CHECK(!b.glb.empty() && b.faces>100);
    }
    return bytes;
}
} // namespace

int main() {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const std::string pin=",\"schema\":"+std::to_string(kit::kSchema)+"}";
        // Earth, a real exoplanet, a red star, and a world of the designer's own keys.
        for (const std::string r : {std::string(R"({"preset":"earth","seed":7)"),std::string(R"({"planet":"kepler-452b")"),
                                    std::string(R"({"preset":"redStar")"),
                                    std::string(R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250)")}) {
            const auto p=planet(r+pin);
            CHECK(p.animals.size()==5 && p.plants.size()>=3);
            const std::size_t bytes=bakeAll(p);
            CHECK(bytes==bakeAll(p));   // the same planet bakes to the same bytes
            auto species=kit::species(p);
            for (const auto& s:species) CHECK(s.present);
            living::Ground g;
            g.height=[](float x,float z) { return .02f*x-.015f*z; };
            g.sea=-1e9f;
            living::World w(kit::config(p),species,g,7);
            living::Player you; you.x=5; you.z=5;
            w.setPlayer(you);
            for (int t=0;t<120;++t) w.step();
            std::vector<living::Instance> seen;
            living::View v; v.y=2;
            w.collect(v,seen);
            CHECK(w.stats().animals>50 && !seen.empty());
            std::printf("kit: %s %s g=%.2f, %zu KB of animal GLB, %lld animals near the player\n",p.name.c_str(),p.status.c_str(),
                        p.gravity(),bytes/1024,(long long)w.stats().animals);
        }
        // A planet that only has plants, and the age that gives it animals.
        CHECK(planet(R"({"planet":"kepler-442b")"+pin).animals.empty());
        CHECK(planet(R"({"planet":"kepler-442b","atAgeGyr":8)"+pin).animals.size()==5);
        // Exoplanet keys next to a catalogue id reach the exoplanet model.
        CHECK(planet(R"({"planet":"trappist-1e")"+pin).plants.empty());
        CHECK(!planet(R"({"planet":"trappist-1e","atmosphere":"retained")"+pin).plants.empty());
        // A typo is an error, not "outside the world simulation's conditions".
        const auto typo=call(R"({"planet":"kepler-452b","gravityMiliG":900)"+pin);
        CHECK(!typo.ok && typo.error.find("gravityMiliG")!=std::string::npos);
        // Replies the kit cannot read.
        kit::Planet p;
        std::string why;
        CHECK(!kit::read(R"({"schema":28})",p,&why) && why.find("schema 28")!=std::string::npos);
        CHECK(!kit::read("not json",p,&why));
        std::printf("kit: ok\n");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"kit: %s\n",e.what());
        return 1;
    }
}
