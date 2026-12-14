// Example game (examples/game/Expedition.h), headless, in both numeric modes: it reads the
// packaged plugin only through `api` and a schema-pinned `world`, every planet gives its own
// species, the autopilot completes the field guide on Earth, a run repeats exactly, and an idle
// player is overtaken by nightfall.
#include "Expedition.h"
#include <iostream>
#include <set>
#include <stdexcept>

using namespace aiverse;
namespace game=aiverse::genesis::game;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
struct Run { game::Outcome outcome; int score, catalogued, total, catches; float time; };

Run play(const std::string& preset,int seed,bool pilot) {
    const auto reply=game::call("world",game::Expedition::request(preset,seed));
    CHECK(reply.ok);
    game::Expedition e;
    std::string why;
    if (!e.load(reply.data,seed,&why)) throw std::runtime_error(preset+": "+why);
    for (int i=0;i<100000 && e.outcome()==game::Outcome::Playing;++i) {
        const auto m=pilot ? game::autopilot(e) : std::array<float,2>{0,0};
        e.tick(m[0],m[1]);
        const auto& p=e.player();
        CHECK(std::abs(p.x)<=game::Expedition::kArena && std::abs(p.z)<=game::Expedition::kArena && !e.inLake(p.x,p.z));
    }
    return {e.outcome(),e.score(),e.catalogued(),int(e.species().size()),e.catches(),e.time()};
}
} // namespace

int main() {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const auto api=game::call("api","{}");
        CHECK(api.ok);
        std::string why;
        CHECK(game::Expedition::compatible(api.data,&why));
        CHECK(!game::Expedition::compatible(R"({"sdk":"9","methods":[{"name":"world","schema":40,"oldest":35}]})",&why));
        CHECK(why.find("40")!=std::string::npos);

        // Each planet is its own game: the species descriptions differ between presets.
        std::set<std::string> guides;
        for (const char* preset : game::Expedition::kPresets) {
            const auto reply=game::call("world",game::Expedition::request(preset,7));
            CHECK(reply.ok);
            game::Expedition e;
            if (!e.load(reply.data,7)) continue;
            std::string guide;
            for (const auto& s : e.species()) guide+=s.niche+":"+s.description+" "+std::to_string(int(s.lengthM*100))+"cm;";
            guides.insert(guide);
            std::cout<<preset<<": "<<e.species().size()<<" species, "<<guide<<"\n";
        }
        CHECK(guides.size()>=4);

        const auto earth=play("earth",7,true);
        std::cout<<"earth autopilot: "<<earth.catalogued<<"/"<<earth.total<<" in "<<earth.time<<" s, score "
                 <<earth.score<<", caught "<<earth.catches<<"\n";
        CHECK(earth.outcome==game::Outcome::Complete && earth.catalogued==earth.total && earth.total>=4);
        const auto again=play("earth",7,true);
        CHECK(again.score==earth.score && again.time==earth.time && again.catches==earth.catches);
        const auto idle=play("earth",7,false);
        CHECK(idle.outcome!=game::Outcome::Complete && idle.score<earth.score);
        for (const char* preset : {"superEarth","redStar"}) {
            const auto r=play(preset,3,true);
            std::cout<<preset<<" autopilot: "<<r.catalogued<<"/"<<r.total<<" score "<<r.score<<"\n";
            CHECK(r.catalogued>=1);
        }
    } catch (const std::exception& e) {
        std::cerr<<"game check failed: "<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
