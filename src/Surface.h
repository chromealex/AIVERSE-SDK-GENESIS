#pragma once
// GENESIS surface: what a planet's ground, sea and air are like to stand on, for any planet of the
// exoplanet catalogue, not only near-Earth ones (Mars, Venus, Proxima b, TRAPPIST-1 e/f, K2-18 b ...).
//
// The planet decides; a game draws and plays it. This header turns the planet into:
//
//   ground    the bare land under any plants: brown soil where life has made it, iron-oxide dust on
//             a dry, thin-aired planet that once had water (Mars), grey impact regolith on an airless
//             dry one, dark basalt under a hot runaway greenhouse (Venus), snow and ice on a frozen
//             water planet, and a notional ground under a deep gas envelope (K2-18 b has no surface)
//   sea       liquid water, ice (below about -2 C, except the open water of a tidally locked
//             planet's day side) or none (no water, or too hot to stay liquid)
//   life      what grows and moves: nothing, microbial mats, plants only, plants and animals
//             (the exoplanet stage), so a scene never invents animals for a planet without them
//   suit      whether a person could breathe the air and bear the cold, heat and pressure unaided
//             (O2 partial pressure 16-50 kPa, total 50-300 kPa, CO2 under 2 kPa, -60..55 C), and why not
//   fire      whether plant fuel can burn: O2 at least 16 % (Belcher & McElwain 2008)
//
// Integer arithmetic only, so both numeric modes agree. Presentation and game rules only: nothing
// here feeds the evolution or the climate.
#include "BodyPlan.h"
#include <algorithm>
#include <array>
#include <string>

namespace aiverse::genesis::surface {
using I=bodyplan::I;
using bodyplan::Environment;

enum class Ground { soil, rust, regolith, basalt, ice, notional };
enum class Sea { water, ice, none };
// The exoplanet stages (Exoplanet.h Stage): subsurface life is invisible from the ground.
enum class Life { none, microbial, plants, animals };

inline const char* name(Ground g) {
    static const char* n[]={"soil","rust","regolith","basalt","ice","notional"};
    return n[int(g)];
}
inline const char* name(Sea s) { static const char* n[]={"water","ice","none"}; return n[int(s)]; }
inline const char* name(Life l) { static const char* n[]={"none","microbial","plants","animals"}; return n[int(l)]; }

// What the exoplanet method says about the planet (world reply `exoplanet`); a planet with no
// such summary (a plain `world` request) is taken as the living, rocky planet the world simulated.
struct Planet {
    Environment env{};
    std::string surface="rocky";    // rocky, water-world, envelope
    std::string climate="temperate";
    std::string stage="animals";    // none, subsurface, microbial, plants, animals
    bool liquidWater=true;
    I cloudDeckPa=0;                // pressure of the planet's cloud layer (exoplanet `cloudDeckPa`), 0: none
};

struct Look {
    Ground ground=Ground::soil;
    Sea sea=Sea::water;
    Life life=Life::animals;
    // Display colours (sRGB, permille) of the bare land, its rock and its sand, and of the sea.
    std::array<I,3> soil{520,450,360}, rock{450,420,400}, sand{760,700,520}, water{160,340,500};
    bool overcast=false;            // a cloud deck hides the star
    bool breathable=true;
    std::string suit;               // why a person needs a suit ("" when breathable)
    bool fire=true;                 // plant fuel can burn
};

inline Life life(const std::string& stage) {
    if (stage=="animals") return Life::animals;
    if (stage=="plants") return Life::plants;
    if (stage=="microbial") return Life::microbial;
    return Life::none;
}

inline Look look(const Planet& p) {
    const auto& e=p.env;
    Look l;
    l.life=life(p.stage);
    const I t=e.temperature_C, pa=e.pressure_Pa;
    const bool dry=e.rain_mm<50 && e.ocean_permille<300;
    const bool frozenWater=t< -20 && (e.ocean_permille>=300 || p.surface=="water-world");
    if (p.surface=="envelope") l.ground=Ground::notional;
    else if (t>=150) l.ground=Ground::basalt;
    else if (l.life>=Life::plants) l.ground=Ground::soil;
    else if (frozenWater) l.ground=Ground::ice;
    else if (pa<20000 && dry) l.ground=e.ocean_permille>0 ? Ground::rust : Ground::regolith;
    else l.ground=Ground::soil;
    switch (l.ground) {
        case Ground::soil:
            // Without plants and burrowers there is no humus: bare mineral soil, greyer.
            if (l.life<Life::plants) { l.soil={500,460,410}; l.rock={430,410,395}; l.sand={720,670,560}; }
            break;
        case Ground::rust:   // Mars: ferric oxide dust over dark basalt (Bell et al. 2000)
            l.soil={650,440,310}; l.rock={430,320,250}; l.sand={740,550,380}; break;
        case Ground::regolith:   // an airless rocky planet: grey, impact-gardened
            l.soil={500,490,470}; l.rock={380,375,370}; l.sand={600,590,570}; break;
        case Ground::basalt:   // Venus: dark basaltic plains (Venera 13/14)
            l.soil={380,350,320}; l.rock={290,275,260}; l.sand={480,440,390}; break;
        case Ground::ice:
            l.soil={860,890,930}; l.rock={520,530,550}; l.sand={780,820,870}; break;
        case Ground::notional:   // no solid ground under the envelope: a neutral stand-in
            l.soil={420,420,430}; l.rock={360,360,370}; l.sand={520,520,530}; break;
    }
    // Sea: liquid water, ice, or none at all.
    if (e.ocean_permille<=0 || t>=100) l.sea=Sea::none;
    else if (p.surface=="envelope") l.sea=Sea::water;
    else if ((t< -2 && !(e.locked && p.liquidWater)) || !p.liquidWater) l.sea=Sea::ice;
    else l.sea=Sea::water;
    if (l.sea==Sea::ice) l.water={820,860,900};
    // A deck over the whole sky: the acid clouds of a runaway greenhouse (Venus). Water clouds of a
    // temperate planet come and go with its weather instead.
    l.overcast=p.cloudDeckPa>=10000 && (p.climate=="runaway" || !p.liquidWater);
    // A person unaided: enough oxygen without poisoning, a bearable pressure, CO2 and temperature.
    const I o2Pa=pa*e.oxygen_permille/1000, co2Pa=pa/1000*e.carbon_ppm/1000;
    l.breathable=false;
    if (pa<50000) l.suit=pa<6300 ? "the air is thinner than the Armstrong limit: blood boils" : "the air is too thin to breathe";
    else if (pa>300000) l.suit="the air's pressure crushes and narcotises";
    else if (o2Pa<16000) l.suit="too little oxygen";
    else if (o2Pa>50000) l.suit="so much oxygen that it poisons";
    else if (co2Pa>2000) l.suit="carbon dioxide poisons";
    else if (t< -60) l.suit="deadly cold";
    else if (t>55) l.suit="deadly heat";
    else l.breathable=true;
    if (!l.breathable && (t>150 || t< -100)) l.suit+=t>150 ? " and the heat melts lead" : " and the cold freezes air";
    l.fire=e.oxygen_permille>=160 && pa>=20000;
    return l;
}

inline std::string json(const Look& l) {
    auto rgb=[](const std::array<I,3>& c) {
        return "["+std::to_string(c[0])+","+std::to_string(c[1])+","+std::to_string(c[2])+"]";
    };
    return std::string("{\"ground\":\"")+name(l.ground)+"\",\"sea\":\""+name(l.sea)+"\",\"life\":\""+name(l.life)+
        "\",\"soil\":"+rgb(l.soil)+",\"rock\":"+rgb(l.rock)+",\"sand\":"+rgb(l.sand)+",\"seaColor\":"+rgb(l.water)+
        ",\"overcast\":"+(l.overcast ? "true" : "false")+",\"breathable\":"+(l.breathable ? "true" : "false")+
        ",\"suit\":\""+l.suit+"\",\"fire\":"+(l.fire ? "true" : "false")+"}";
}
} // namespace aiverse::genesis::surface
