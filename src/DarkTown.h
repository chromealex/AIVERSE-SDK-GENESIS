#pragma once
// GENESIS, what feeds those who live where no light comes, and how many of them there can be in one place: the snow of dead matter from the lit water above (Depths.h), and a hot spring, whose water is still to be burnt by the oxygen of the sea. Where they build and of what: src/ReefTown.h, as for all others, with Sea::most set to what comes out here.
//
//   DarkPlace at; at.snowG=.98; at.springs=1; const auto f=darkFood(folk,at);      // f.snow, f.spring: heads; f.most: both
//
// Not here: whales that fall, seeps of gas along the shores, the years in which a spring dies. Estimates are marked GIVEN, sources in docs/reef-town.md.
#include "City.h"

namespace aiverse::genesis::city {
/// snowG: dry grams that fall on a square metre in a year; springs: fields of hot springs by the town, of one field of ours each; oxygen: grams in a cubic metre of the water there.
struct DarkPlace { double snowG=1, springs=0, oxygen=6, vigour=.52; };
// GIVEN(dark): dry: joules in a gram of snow; turns: of it into the flesh of beasts that eat it; left: what other beasts leave them of that; sees: metres to both sides within which one finds food in the dark; hours: a year that a head can spend on food, children and old ones counted in; day: hours out.
// GIVEN(spring-field): fieldW: heat of a field; hotJ: heat in a kilogram of its water; burnJ: what the oxygen of the sea makes of that kilogram; builds: of it into living matter; eaten: of that by them, as in a garden; needs: joules burnt with a gram of oxygen; thins: how many times its own mass of sea a plume takes in near the floor.
struct Dark { double dry=18e3, turns=.1, left=.5, sees=10, hours=900, day=10, fieldW=3e8, hotJ=1.5e6, burnJ=4e3, builds=.15, eaten=.4, needs=12.5e3, thins=100; };
inline constexpr Dark kDark{};
/// Heads by what falls and by springs; reachKm: how far they go for what falls; km2: of floor a head lives on; search: hours a year each.
struct DarkFood { double snow=0, spring=0, most=0, reachKm=0, km2=0, search=0, springW=0; };
inline DarkFood darkFood(const Folk& p, const DarkPlace& at) {
    const auto& k=kDark; DarkFood o; const double watts=p.foodKgDay*6.2e6/86400*at.vigour, year=watts*3.156e7, v=std::max(.1,p.speed); 
    const double gives=std::max(1e-9,at.snowG*k.dry*k.turns*k.left); o.km2=year/gives/1e6; o.search=o.km2*1e6/(2*k.sees)/v/3600;
    // The farther they go, the less of the day is left to look for anything.
    for (double R=.25;R<=20;R+=.25) { const double way=2*(2./3)*R*1000/v/3600; if (way>=k.day-.5) break; const double hours=o.search*k.day/(k.day-way); if (hours>k.hours) break; o.reachKm=R; o.snow=kPi*R*R/o.km2; }
    // A spring: what its water can still burn, as far as there is oxygen for it.
    const double water=at.springs*k.fieldW/k.hotJ, burnt=std::min(water*k.burnJ,water*k.thins/1000*at.oxygen*k.needs); o.springW=burnt*k.builds*k.eaten; o.spring=o.springW/watts; o.most=o.snow+o.spring; return o;
}
} // namespace aiverse::genesis::city
