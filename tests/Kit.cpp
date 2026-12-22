// Game kit (src/Kit.h) and the game template (templates/planet-game), headless, in both numeric modes:
// a catalogue planet, a preset and a planet with the designer's own keys all give C++ plans; every
// viable animal and plant bakes to a GLB with its clips, the same bytes twice; the living world fills
// with every species; replies the kit cannot read are refused with a reason; a typo next to a
// catalogue planet is an error, not a silent fallback; exoplanet keys go with the catalogue id.
#include "Kit.h"
#include "../examples/scene/RegionalForms.h"
#include "../examples/scene/Wild.h"
#include "engine/platform/Plugins.h"
#include <algorithm>
#include <cstdio>
#include <future>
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
// kit::Look: the coat is painted, the face has blendshapes, a worker thread gives the same bytes, other
// genes another coat, and the player figure walks.
void looks(const kit::Planet& p) {
    const auto& a=p.animals.front();
    kit::Look plain;
    plain.coat=plain.face=false;
    const auto bare=kit::bakeAnimal(a,p,7,plain), dressed=kit::bakeAnimal(a,p);
    CHECK(bare.glb!=dressed.glb && bare.glb.find("\"targets\"")==std::string::npos);
    CHECK(dressed.glb.find("\"targets\"")!=std::string::npos);
    CHECK(std::async(std::launch::async,[&] { return kit::bakeAnimal(a,p); }).get().glb==dressed.glb);
    genesis::coat::Individual other;
    other.genes[genesis::ecosystem::pattern]=250;
    CHECK(genesis::coat::json(kit::coatOf(a,p))!=genesis::coat::json(kit::coatOf(a,p,other)));
    const auto you=kit::bakePlayer(p);
    const auto has=[&](const char* n) { return std::find(you.clips.begin(),you.clips.end(),n)!=you.clips.end(); };
    CHECK(has("Walk") && has("Run") && has("Idle") && you.speed>.3f && you.hip>0);
}
// Check actual skinned meshes from local plans, independent of texture or filename.
void localMeshes() {
    namespace scene=genesis::scene;
    using Niche=genesis::bodyplan::Niche;
    const auto world=call(R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})");
    CHECK(world.ok);
    const auto spec=scene::readWorld(world.data);
    std::shared_ptr<const genesis::biome::Atlas> atlas;
    auto ground=scene::forageGround(spec,&atlas);
    CHECK(atlas && ground.biome);
    auto breeds=scene::breeds(spec,"genesis-scene-0");
    const auto count=breeds.size();
    scene::RegionalForms palette;
    palette.append(breeds,spec,*atlas);
    CHECK(breeds.size()<=count+scene::RegionalForms::perNiche*genesis::bodyplan::niches.size());
    std::vector<std::pair<int,int>> mesh;
    for (std::size_t i=count;i<breeds.size();++i) if (breeds[i].niche==Niche::grazer) {
        scene::bake::Options options;
        options.blend=true;
        options.live=true;
        options.seed=breeds[i].seed;
        const auto result=scene::bake::bake(breeds[i].vector,options);
        CHECK(result.walking && result.bones>0 && result.faces>500);
        mesh.emplace_back(result.vertices,result.faces);
    }
    CHECK(mesh.size()>=2 && mesh.size()<=scene::RegionalForms::perNiche);
    CHECK(std::any_of(mesh.begin(),mesh.end(),[&](auto m){return m!=mesh.front();}));
    std::printf("regional grazer meshes");
    for (const auto& m:mesh) std::printf(" %d/%d",m.first,m.second);
    std::puts("");
}
} // namespace

int main() {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const std::string pin=",\"schema\":"+std::to_string(kit::kSchema)+"}";
        localMeshes();
        // Earth, a real exoplanet, a red star, and a world of the designer's own keys.
        for (const std::string r : {std::string(R"({"preset":"earth","seed":7)"),std::string(R"({"planet":"kepler-452b")"),
                                    std::string(R"({"preset":"redStar")"),
                                    std::string(R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250)")}) {
            const auto p=planet(r+pin);
            CHECK(p.animals.size()==5 && p.plants.size()>=3);
            const std::size_t bytes=bakeAll(p);
            CHECK(bytes==bakeAll(p));   // the same planet bakes to the same bytes
            if (r.find("earth")!=std::string::npos) looks(p);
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
        // The planet's atlas rides along with a catalogue planet: the kit's animals and plants are atlas
        // species (ids, meshes, plans and vectors of the `atlas` method's tree), with no second call.
        {
            const auto p=planet(R"({"planet":"kepler-452b")"+pin);
            CHECK(p.atlas && p.landBiome>=0 && !p.animals.empty() && !p.atlasAnimals.empty() && !p.plants.empty());
            plugins::Result a;
            bool done=false;
            plugins::call("genesis","atlas",R"({"planet":"kepler-452b","extinct":0})",[&](const plugins::Result& r) { a=r; done=true; });
            for (int i=0;i<100 && !done;++i) plugins::pump();
            CHECK(done && a.ok);
            plugins::json::Value doc;
            CHECK(plugins::json::parse(a.data,doc));
            for (const auto& x:p.animals) {
                CHECK(!x.id.empty() && !x.mesh.empty() && !x.biomes.empty());
                bool same=false;
                for (const auto& sp:doc["species"].arr)
                    if (sp["id"].str()==x.id) same=sp["mesh"].str()==x.mesh && plugins::json::dump(sp["vector"])==x.vector &&
                                                  sp["massMg"].i64(0)==x.plan.massMg;
                CHECK(same);
            }
            std::size_t atlasAnimals=0;
            for (const auto& sp:doc["species"].arr) atlasAnimals+=sp["kingdom"].str()=="animal";
            CHECK(p.atlasAnimals.size()==atlasAnimals);
            // Another latitude, maybe other species; never none.
            kit::Planet polar;
            CHECK(kit::read(call(R"({"planet":"kepler-452b")"+pin).data,polar,nullptr,800) && !polar.animals.empty());
            // Off on request, and on request for a preset.
            CHECK(!planet(R"({"planet":"kepler-452b","atlas":0)"+pin).atlas);
            CHECK(!planet(R"({"preset":"earth")"+pin).atlas && planet(R"({"preset":"earth","atlas":1)"+pin).atlas);
            std::printf("kit: kepler-452b atlas, %zu of %zu atlas animals live at 45 N, biome %d\n",p.animals.size(),
                        p.atlasAnimals.size(),p.landBiome);
        }
        // A planet that only has plants, and the age that gives it animals.
        CHECK(planet(R"({"planet":"kepler-442b")"+pin).animals.empty());
        CHECK(planet(R"({"planet":"kepler-442b","atAgeGyr":9)"+pin).animals.size()==5);
        // Exoplanet keys next to a catalogue id reach the exoplanet model.
        CHECK(planet(R"({"planet":"trappist-1e")"+pin).plants.empty());
        CHECK(!planet(R"({"planet":"trappist-1e","atmosphere":"retained")"+pin).plants.empty());
        namespace atlaspick=aiverse::genesis::atlaspick;
        // The default place: 45 N, or the day side of a tidally locked planet (its +45 is the night).
        CHECK(atlaspick::placeLatitude(atlaspick::kAnyLatitude,false)==450 && atlaspick::placeLatitude(atlaspick::kAnyLatitude,true)==-450);
        CHECK(atlaspick::placeLatitude(450,true)==450);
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
