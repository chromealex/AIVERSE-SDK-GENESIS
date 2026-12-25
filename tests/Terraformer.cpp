// Example puzzle game (examples/terraformer/Terraformer.h), headless, in both numeric modes:
// Earth solves no level, every level has a one-press solution through the public `bodyplan` API,
// and the fauna follows the planet smoothly (heavier worlds, shorter grazers).
#include "Terraformer.h"
#include <iostream>
#include <map>
#include <stdexcept>

using namespace aiverse;
namespace tf=aiverse::genesis::terraformer;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::size_t param(const std::string& key) {
    for (std::size_t i=0;i<tf::kParams.size();++i) if (key==tf::kParams[i].key) return i;
    throw std::runtime_error("no parameter "+key);
}
}

int main() {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const auto api=tf::call("api","{}");
        std::string why;
        CHECK(api.ok && tf::compatible(api.data,&why));

        // A known solution per level: the planet settings and one Evolve press.
        const std::vector<std::map<std::string,int>> solutions{
            {{"gravityMilliG",2500}},
            {{"temperatureC",30}},
            {{"gravityMilliG",2500},{"radiationPermille",3000}},
            {{"gravityMilliG",3000},{"temperatureC",30}},
            {{"gravityMilliG",2500}},
            {{"pressurePa",300000}},
            {{"lightPermille",200},{"temperatureC",26}},
        };
        tf::Game game;
        CHECK(game.levelCount()==int(solutions.size()));
        for (int l=0;l<game.levelCount();++l) {
            game.start(l);
            CHECK(game.error().empty() && game.plans().size()==5);
            CHECK(!game.solved() && game.presses()==0);   // Earth is never the answer
            for (const auto& [key,v] : solutions[std::size_t(l)]) game.planet().set(param(key),v);
            CHECK(game.evolve());
            if (!game.solved()) throw std::runtime_error("level "+game.level().name+" not solved by its solution");
            CHECK(game.stars()==3);
            std::cout<<"level "<<l+1<<" "<<game.level().name<<": solved, 3 stars\n";
        }

        // Smooth dependence: grazers shorten step by step as gravity grows, no jumps back.
        game.start(0);
        int last=1<<30;
        for (int g=400;g<=3000;g+=200) {
            game.planet().set(param("gravityMilliG"),g);
            CHECK(game.evolve());
            const int len=game.plans()[0].lengthMm;
            CHECK(game.plans()[0].niche=="grazer" && len<=last);
            last=len;
        }
        // Values snap to the slider grid and stay in range.
        tf::Planet p;
        p.set(param("gravityMilliG"),99999);
        CHECK(p.value[param("gravityMilliG")]==4000);
        p.set(param("gravityMilliG"),1234);
        CHECK(p.value[param("gravityMilliG")]==1200);
    } catch (const std::exception& e) {
        std::cerr<<"terraformer check failed: "<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
