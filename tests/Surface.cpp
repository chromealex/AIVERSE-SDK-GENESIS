// Any catalogue planet as a place to stand (src/Surface.h) and its light at the ground (src/Sky.h):
// Earth keeps its brown soil, blue sea, animals, breathable air and fires; Mars is rust over polar
// ice with no visible life and air thinner than the Armstrong limit; Venus is dark basalt under an
// overcast orange glow with no sea and no fire; Proxima b and TOI-700 d grow plants but no animals;
// TRAPPIST-1 e is grey dry regolith; TRAPPIST-1 f an ice shell with open water on its day side;
// K2-18 b has no ground at all. Writes the looks to a file for mode parity.
#include "ExoplanetReply.h"
#include "Sky.h"
#include "Surface.h"
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace sf=aiverse::genesis::surface;
namespace sk=aiverse::genesis::sky;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
// The surface planet the scenes read from a world reply's `exoplanet` summary (Herd.h readWorld).
struct Seen { sf::Planet planet; sf::Look look; sk::Air air; };
Seen see(const std::string& id,std::string& dumped) {
    const auto e=ex::reply::expand("{\"planet\":\""+id+"\"}");
    CHECK(e.planet);
    const auto& v=e.summary;
    Seen s;
    s.planet.env=e.derived.env;
    s.planet.surface=v["surface"].str(); s.planet.climate=v["climate"].str(); s.planet.stage=v["stage"].str();
    s.planet.liquidWater=v["liquidWater"].boolean(true);
    s.planet.cloudDeckPa=v.find("cloudDeckPa") ? v["cloudDeckPa"].i64() : 0;
    CHECK(v["carbonDioxidePpm"].i64()==s.planet.env.carbon_ppm);
    s.look=sf::look(s.planet);
    s.air=sk::air(s.planet.env,s.look.overcast ? s.planet.cloudDeckPa : 0);
    dumped+=id+" "+sf::json(s.look)+" "+sk::json(s.air)+"\n";
    return s;
}
}

int main(int argc,char** argv) {
    try {
        std::string dumped;
        std::map<std::string,Seen> all;
        for (const auto& c:ex::entries) all[c.id]=see(c.id,dumped);

        const auto& earth=all.at("earth").look;
        CHECK(earth.ground==sf::Ground::soil && earth.sea==sf::Sea::water && earth.life==sf::Life::animals);
        CHECK(earth.breathable && earth.suit.empty() && earth.fire && !earth.overcast);
        CHECK(earth.soil[0]==520 && earth.water[2]==500);   // the scenes' former Earth colours
        const auto& earthAir=all.at("earth").air;
        CHECK(earthAir.deckPermille==0 && earthAir.direct[1]>850 && earthAir.ground[0]>900 && earthAir.ground[2]>750);

        const auto& mars=all.at("mars").look;
        CHECK(mars.ground==sf::Ground::rust && mars.sea==sf::Sea::ice && mars.life==sf::Life::none);
        CHECK(!mars.breathable && mars.suit.find("Armstrong")!=std::string::npos && !mars.fire);
        CHECK(mars.soil[0]>mars.soil[1]+150 && mars.soil[1]>mars.soil[2]);   // red-orange dust
        CHECK(mars.water[2]>800);                                            // the sea is ice

        const auto& venusSeen=all.at("venus");
        const auto& venus=venusSeen.look;
        CHECK(venus.ground==sf::Ground::basalt && venus.sea==sf::Sea::none && venus.life==sf::Life::none);
        CHECK(venus.overcast && !venus.breathable && !venus.fire && venus.suit.find("heat")!=std::string::npos);
        CHECK(venus.soil[0]<420);                                            // dark basalt
        const auto& va=venusSeen.air;
        CHECK(va.deckPermille==1000 && va.direct[0]==0 && va.direct[2]==0);  // no star disk under the deck
        // A few percent of the starlight, reddened: the orange glow of the Venera photographs.
        CHECK(va.ground[0]>=10 && va.ground[0]<=60 && va.ground[0]>va.ground[1] && va.ground[1]>va.ground[2]);
        CHECK(va.ground[2]*3<va.ground[0]);

        for (const char* id:{"proxima-b","toi-700d"}) {
            const auto& p=all.at(id).look;
            CHECK(p.life==sf::Life::plants && p.ground==sf::Ground::soil && !p.breathable);
        }
        CHECK(all.at("proxima-b").look.sea==sf::Sea::water);   // the day side's open water of a locked planet

        const auto& t1e=all.at("trappist-1e").look;
        CHECK(t1e.ground==sf::Ground::regolith && t1e.sea==sf::Sea::none && t1e.life==sf::Life::none);
        const auto& t1f=all.at("trappist-1f").look;
        // TRAPPIST-1 f keeps ~1 bar under the measured X-ray of its star: plants on soil by open water.
        CHECK(t1f.ground==sf::Ground::soil && t1f.sea==sf::Sea::water && t1f.life==sf::Life::plants);
        // TRAPPIST-1 g: frozen, its volcanoes build up CO2 (~4.6 bar) until it thaws, near the
        // maximum-greenhouse edge (Kopparapu et al. 2014): open water, microbes, no plants yet.
        const auto& t1g=all.at("trappist-1g").look;
        CHECK(t1g.sea==sf::Sea::water && t1g.life==sf::Life::microbial);
        CHECK(all.at("k2-18b").look.ground==sf::Ground::notional);
        // Only Venus is overcast: water clouds of temperate planets are weather, not a deck.
        for (const auto& [id,s]:all) CHECK(s.look.overcast==(id=="venus"));
        // Only Earth (and planets inside the world simulation that evolved animals) can be breathed.
        for (const auto& [id,s]:all) if (s.look.breathable) CHECK(s.look.life==sf::Life::animals && s.look.fire);

        // Thin air or thick air: Earth's sky in a 5-bar column still shows the star; Venus's does not.
        sk::Environment dense; dense.pressure_Pa=500000;
        CHECK(sk::air(dense).direct[0]>500 && sk::air(dense).deckPermille==0);

        if (argc>1) {
            std::ofstream f(argv[1],std::ios::binary);
            f<<dumped;
        }
        std::cout<<dumped<<"surface ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"surface check failed: "<<e.what()<<"\n";
        return 1;
    }
}
