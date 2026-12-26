// Any catalogue planet as a place to stand (src/Surface.h) and its light at the ground (src/Sky.h):
// Earth keeps its brown soil, blue sea, animals, breathable air and fires; Mars is rust over polar
// ice with no visible life and air thinner than the Armstrong limit; Venus is dark basalt under an
// overcast orange glow with no sea and no fire; Proxima b and TOI-700 d grow plants but no animals;
// TRAPPIST-1 e is fresh dark basalt, airless TRAPPIST-1 d space-weathered regolith; TRAPPIST-1 f granite and basalt by open water;
// K2-18 b has no ground at all. Writes the looks to a file for mode parity.
#include "ExoplanetReply.h"
#include "Sky.h"
#include "Surface.h"
#include "Weather.h"
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace sf=aiverse::genesis::surface;
namespace mn=aiverse::genesis::mineral;
namespace wx=aiverse::genesis::weather;
namespace bm=aiverse::genesis::biome;
using I=std::int64_t;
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
    sf::read(v,s.planet);
    CHECK(v["carbonDioxidePpm"].i64()==s.planet.env.carbon_ppm);
    s.look=sf::look(s.planet);
    s.air=sk::air(s.planet.env,s.look.overcast ? s.planet.cloudDeckPa : 0);
    dumped+=id+" "+sf::json(s.look)+" "+sk::json(s.air)+"\n";
    return s;
}
}

int main(int argc,char** argv) {
    std::string dumped;
    try {
        std::map<std::string,Seen> all;
        for (const auto& c:ex::entries) all[c.id]=see(c.id,dumped);

        const auto& earth=all.at("earth").look;
        CHECK(earth.ground==sf::Ground::soil && earth.sea==sf::Sea::water && earth.life==sf::Life::animals);
        {   // A planet nobody measured has the crust its houses are built of (Shelter.h): one lot for both, and none for the Earth.
            namespace li=aiverse::genesis::lithos; sf::Planet p; p.born=77; li::Body b; b.radiusEarth=0; b.flux=double(p.env.light_permille)/1000;
            CHECK(sf::made(p).mantle==li::planet(li::starOf(77),li::born(b,77)).mantle && sf::made(p).mantle!=sf::made({}).mantle);
        }
        CHECK(earth.breathable && earth.suit.empty() && earth.fire && !earth.overcast);
        CHECK(true);
        const auto& earthAir=all.at("earth").air;
        CHECK(earthAir.deckPermille==0 && earthAir.direct[1]>850 && earthAir.ground[0]>900 && earthAir.ground[2]>750);

        const auto& mars=all.at("mars").look;
        CHECK(mars.ground==sf::Ground::rust && mars.sea==sf::Sea::ice && mars.life==sf::Life::none);
        CHECK(!mars.breathable && mars.suit.find("Armstrong")!=std::string::npos && !mars.fire);
        CHECK(mars.soil[0]>mars.soil[1]+80 && mars.soil[1]>mars.soil[2]+50);  // red-orange ferric dust
        CHECK(mars.minerals.soil[int(mn::M::ferricDust)]>=600 && mars.minerals.soil[int(mn::M::sulfate)]>0);
        // Mars's dunes are dark basalt, its dust bright and red (Bell et al. 2000; albedo 0.1-0.3).
        CHECK(mars.sand[0]+60<mars.soil[0] && mars.minerals.albedoPermille>=120 && mars.minerals.albedoPermille<=300);
        CHECK(mars.water[2]>800);                                            // the sea is ice

        const auto& venusSeen=all.at("venus");
        const auto& venus=venusSeen.look;
        CHECK(venus.ground==sf::Ground::basalt && venus.sea==sf::Sea::none && venus.life==sf::Life::none);
        CHECK(venus.overcast && !venus.breathable && !venus.fire && venus.suit.find("heat")!=std::string::npos);
        CHECK(venus.soil[0]<420);                                            // dark basalt
        CHECK(venus.minerals.soil[int(mn::M::hematite)]>0 && venus.minerals.soil[int(mn::M::ferricDust)]==0);   // hot rind, no water-made dust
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
        // Thin dry CO2 air keeps the star's wind off: fresh dark basalt, never weathered by water.
        CHECK(t1e.ground==sf::Ground::basalt && t1e.sea==sf::Sea::none && t1e.life==sf::Life::none);
        // TRAPPIST-1 d is airless: space weathering darkens its regolith below basalt's.
        const auto& t1d=all.at("trappist-1d").look;
        CHECK(t1d.ground==sf::Ground::regolith && t1d.minerals.albedoPermille<t1e.minerals.albedoPermille);
        const auto& t1f=all.at("trappist-1f").look;
        // TRAPPIST-1 f keeps ~1 bar of CO2 and Earth-like water, most of it lost or frozen: microbes by open water, bare rock.
        CHECK(t1f.ground==sf::Ground::basalt && t1f.sea==sf::Sea::water && t1f.life==sf::Life::microbial);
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

        // Weather on the ground (Weather.h): Mars lifts dust in its dusty season, has a planet-
        // encircling storm about one year in three, frosts with CO2 in winter; Earth never has dust
        // or CO2 frost and frosts with water only when its nights freeze.
        const auto weatherOf=[&](const std::string& id,const char* tag,I& dustSpells,I& seasonDust,I& co2Frost,I& waterFrost,I& globals,I& minLight,I& minVis) {
            const auto ex=ex::reply::expand("{\"planet\":\""+id+"\"}");
            bm::Planet bp; bp.env=ex.derived.env;
            const auto at=bm::atlas(bp);
            int b=bm::biomeAt(at,450,200);
            if (b>=0 && bm::marine(at.biomes[std::size_t(b)].kind)) b=-1;
            const auto climate=b>=0 ? wx::climate(at,b) : wx::climate(bp.env);
            wx::Config cfg;
            wx::Weather w(climate,cfg,0x4d415253ULL);
            dustSpells=seasonDust=co2Frost=waterFrost=globals=0; minLight=1000; minVis=1000000;
            const I years=9, spells=years*cfg.yearMs/cfg.spellMs;
            I lastGlobal=-1;
            for (I k=0;k<spells;++k) {
                const I ms=k*cfg.spellMs+cfg.spellMs/2;
                const auto& n=w.advance(ms);
                if (n.sky==wx::Sky::dust) { ++dustSpells; if (n.month>=6) ++seasonDust; }
                if (n.frostPermille>0) { if (n.frostCarbonDioxide) ++co2Frost; else ++waterFrost; }
                const auto g=w.globalDustAt(ms+w.offset());
                if (g.active && g.startMs!=lastGlobal) { ++globals; lastGlobal=g.startMs; }
                minLight=std::min(minLight,n.lightPermille); minVis=std::min(minVis,n.visibilityM);
                if (k%40==0) dumped+=std::string(tag)+" "+wx::describe(n)+"\n";
            }
            dumped+=std::string(tag)+" dust spells "+std::to_string(dustSpells)+" in season "+std::to_string(seasonDust)+
                " global "+std::to_string(globals)+" co2 frost "+std::to_string(co2Frost)+" water frost "+std::to_string(waterFrost)+
                " light min "+std::to_string(minLight)+" vis min "+std::to_string(minVis)+"\n";
        };
        I d,sd,cf,wf,gl,ml,mv;
        weatherOf("mars","mars",d,sd,cf,wf,gl,ml,mv);
        CHECK(d>0 && sd*2>d);                  // most dust storms in the dusty season
        CHECK(gl>=1 && gl<=6);                 // planet-encircling storms: about one year in three over 9 years
        CHECK(ml<400 && mv<2000);              // a big storm dims the day and hides the horizon
        // CO2 frost on winter nights, burnt off by day (the diurnal CO2 frost of Piqueux et al. 2016);
        // the dry air's water frost too thin to see at 45 N.
        CHECK(cf>0 && wf==0);
        weatherOf("earth","earth",d,sd,cf,wf,gl,ml,mv);
        CHECK(d==0 && gl==0 && cf==0);
        CHECK(wx::detail::carbonDioxideFrostMilliC(610*951/1000)> -128000 && wx::detail::carbonDioxideFrostMilliC(610*951/1000)< -123000);   // ~147 K

        if (argc>1) {
            std::ofstream f(argv[1],std::ios::binary);
            f<<dumped;
        }
        std::cout<<dumped<<"surface ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<dumped<<"surface check failed: "<<e.what()<<"\n";
        return 1;
    }
}
