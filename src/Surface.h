#pragma once
// GENESIS surface: what a planet's ground, sea and air are like to stand on, for any planet of the
// exoplanet catalogue, not only near-Earth ones (Mars, Venus, Proxima b, TRAPPIST-1 e/f, K2-18 b ...).
//
// The planet decides; a game draws and plays it. This header turns the planet into:
//
//   ground    the bare land under any plants, computed from its minerals (src/Mineral.h): brown
//             soil where water and plants weathered it, ferric dust on a dry, thin-aired planet
//             that once had water (Mars), dark space-weathered regolith on an airless one, basalt
//             where no water ever worked it (Venus, under a hematite rind), snow and ice on a frozen
//             water planet, organics on a cold methane one, glowing lava on a molten one, and a
//             notional ground under a deep gas envelope (K2-18 b has no surface)
//   sea       liquid water, ice (below about -2 C, except the open water of a tidally locked
//             planet's day side) or none (no water, or too hot to stay liquid)
//   life      what grows and moves: nothing, microbial mats, plants only, plants and animals
//             (the exoplanet stage), so a scene never invents animals for a planet without them
//   suit      whether a person could breathe the air and bear the cold, heat and pressure unaided
//             (O2 partial pressure 16-50 kPa, total 50-300 kPa, CO2 under 2 kPa, -60..55 C), and why not
//   fire      whether plant fuel can burn: O2 at least 16 % of the air at any tested pressure (Fire.h)
//
// Integer arithmetic only, so both numeric modes agree. Presentation and game rules only: nothing
// here feeds the evolution or the climate.
#include "BodyPlan.h"
#include "Fire.h"
#include "Lithos.h"
#include "Mineral.h"
#include <algorithm>
#include <array>
#include <string>

namespace aiverse::genesis::surface {
using I=bodyplan::I;
using bodyplan::Environment;

enum class Ground { soil, rust, regolith, basalt, ice, notional, lava, organics };
enum class Sea { water, ice, none };
// The exoplanet stages (Exoplanet.h Stage): subsurface life is invisible from the ground.
enum class Life { none, microbial, plants, animals };

inline const char* name(Ground g) {
    static const char* n[]={"soil","rust","regolith","basalt","ice","notional","lava","organics"};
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
    // What the minerals depend on beyond env (exoplanet summary `ageGyr`, `waterOceans`,
    // `methanePpm`, `magmaOcean`); the defaults are Earth's.
    I ageMyr=4570, waterMilliOceans=1000, methanePpm=2;
    bool magma=false;
    // What it is made of (Lithos.h). radiusMilli: of the Earth's; 0: not told, then the iron of its star decides. Its light and pull are env's.
    I radiusMilli=0, starMetalsMilli=0;
    bool starTold=false;            // starMetalsMilli was measured
    std::uint64_t born=0;           // seed of a planet nobody has measured: its star and birthplace by lot, the same as for the walls of its houses; 0: no lot
};
inline lithos::Planet made(const Planet& p) {
    lithos::Star s=p.born && !p.starTold ? lithos::starOf(p.born) : lithos::Star{}; if (p.starTold) s.metals=double(p.starMetalsMilli)/1000; lithos::Body b; const double r=double(p.radiusMilli)/1000; b.radiusEarth=p.surface=="rocky" ? r : 0; b.massEarth=r>0 ? double(p.env.gravity_mg)/1000*r*r : 1;
    b.flux=double(p.env.light_permille)/1000; b.ageGyr=double(p.ageMyr)/1000; b.warmC=double(p.env.temperature_C); b.rainMm=double(p.env.rain_mm); b.seaShare=double(p.env.ocean_permille)/1000; b.airPa=double(p.env.pressure_Pa); b.oxygenPa=b.airPa*double(p.env.oxygen_permille)/1000; b.carbonPa=b.airPa*double(p.env.carbon_ppm)/1e6; b.liquidWater=p.liquidWater; if (p.born) b=lithos::born(b,p.born); return lithos::planet(s,b);
}

struct Look {
    Ground ground=Ground::soil;
    Sea sea=Sea::water;
    Life life=Life::animals;
    // Display colours (gamma 2.2, permille) of the bare land, its rock and its sand, and of the sea.
    std::array<I,3> soil{520,450,360}, rock{450,420,400}, sand{760,700,520}, water{160,340,500};
    mineral::Ground minerals;       // what the land is made of, its reflectance and albedo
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
    const bool frozenWater=t< -20 && (e.ocean_permille>=300 || p.surface=="water-world");
    mineral::Input in;
    in.temperatureC=t; in.pressurePa=pa; in.oxygenPermille=e.oxygen_permille; in.carbonPpm=e.carbon_ppm;
    in.methanePpm=p.methanePpm; in.oceanPermille=e.ocean_permille; in.rainMm=e.rain_mm;
    in.ageMyr=p.ageMyr; in.waterMilliOceans=p.waterMilliOceans;
    in.liquidWater=p.liquidWater || (l.life>=Life::plants && e.rain_mm>0);
    in.frozenWater=frozenWater && l.life<Life::plants;
    in.envelope=p.surface=="envelope";
    in.plants=l.life>=Life::plants;
    in.magma=p.magma;
    lithos::tint(made(p),in);
    l.minerals=mineral::ground(in);
    l.ground=Ground(int(l.minerals.kind));
    l.soil=mineral::display(l.minerals.soilR); l.rock=mineral::display(l.minerals.rockR); l.sand=mineral::display(l.minerals.sandR);
    // Sea: liquid water, ice, or none at all.
    if (e.ocean_permille<=0 || t>=100 || (pa<611 && t>0)) l.sea=Sea::none;       // under water's triple point warm ice is gone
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
    l.fire=fire::lights(e.oxygen_permille,pa);   // O2 share, not partial pressure (Fire.h)
    return l;
}

// The mineral inputs from an exoplanet summary (ExoplanetReply.h `expand`); missing keys keep Earth's.
// Numbers are read as decimal text and rounded once, the same on every platform and numeric mode.
template<class Value>
inline void read(const Value& v,Planet& p) {
    const auto milli=[&](const char* key,I def) {
        const auto* f=v.find(key);
        if (!f) return def;
        const double x=f->num(double(def)/1000);
        return I(x*1000+(x<0 ? -.5 : .5));
    };
    p.ageMyr=std::max<I>(milli("ageGyr",p.ageMyr),0);
    p.waterMilliOceans=std::max<I>(milli("waterOceans",p.waterMilliOceans),0);
    p.radiusMilli=std::max<I>(milli("radiusEarth",p.radiusMilli),0); p.starTold=v.find("starMetallicity")!=nullptr; p.starMetalsMilli=std::clamp<I>(milli("starMetallicity",p.starMetalsMilli),-3000,1000);
    p.methanePpm=std::max<I>(milli("methanePpm",p.methanePpm*1000)/1000,0);
    if (const auto* m=v.find("magmaOcean")) p.magma=m->boolean(false);
}

inline std::string json(const Look& l) {
    auto rgb=[](const std::array<I,3>& c) {
        return "["+std::to_string(c[0])+","+std::to_string(c[1])+","+std::to_string(c[2])+"]";
    };
    return std::string("{\"ground\":\"")+name(l.ground)+"\",\"sea\":\""+name(l.sea)+"\",\"life\":\""+name(l.life)+
        "\",\"soil\":"+rgb(l.soil)+",\"rock\":"+rgb(l.rock)+",\"sand\":"+rgb(l.sand)+",\"seaColor\":"+rgb(l.water)+
        ",\"overcast\":"+(l.overcast ? "true" : "false")+",\"breathable\":"+(l.breathable ? "true" : "false")+
        ",\"suit\":\""+l.suit+"\",\"fire\":"+(l.fire ? "true" : "false")+
        ",\"albedoPermille\":"+std::to_string(l.minerals.albedoPermille)+",\"reflectance\":"+rgb(l.minerals.soilR)+
        ",\"minerals\":"+mineral::json(l.minerals.soil)+(l.minerals.glowK>0 ? ",\"glowK\":"+std::to_string(l.minerals.glowK) : "")+
        ",\"why\":\""+l.minerals.why+"\"}";
}
} // namespace aiverse::genesis::surface
