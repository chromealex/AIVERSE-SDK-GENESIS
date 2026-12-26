#pragma once
// GENESIS, what feeds those who live where no light comes in a sea under an open sky, and how many of them there can be in one place: the snow of dead matter from the lit water above (Depths.h), and a field of hot springs, reckoned as for those under ice (Vents.h), but with the oxygen of the air in the water. Where they build and of what: src/ReefTown.h, as for all others, with Sea::most set to what comes out here.
//
//   DarkPlace at; at.snowG=.98; at.springs=1; const auto f=darkFood(folk,at);      // f.snow, f.spring: heads; f.most: both
//
// Not here: whales that fall, seeps of gas along the shores, the years in which a spring dies. Estimates are marked GIVEN, sources in docs/reef-town.md.
#include "City.h"
#include "Vents.h"

namespace aiverse::genesis::city {
/// snowG: dry grams that fall on a square metre in a year; springs: fields of hot springs by the town; depthM, waterC: of the water there.
struct DarkPlace { double snowG=1, springs=0, depthM=3000, waterC=10, radiusEarth=1; };
// GIVEN(dark): dry: joules in a gram of snow, as food in Vents.h; eats: the share of it that comes to them through beasts that live on it, as of all that grows wild there; sees: metres to both sides within which one finds food in the dark; hours: a year that a head can spend on food, children and old ones counted in; day: hours out; km: no one goes farther for food.
struct Dark { double dry=16e3, eats=.05, sees=10, hours=900, day=10, km=20; };
inline constexpr Dark kDark{};
/// Heads by what falls and by springs; needW: of a head; reachKm: how far they go for what falls; km2: of floor a head lives on; search: hours a year each.
struct DarkFood { double snow=0, spring=0, most=0, needW=0, reachKm=0, km2=0, search=0; };
inline DarkFood darkFood(const Folk& p, const DarkPlace& at) {
    const auto& k=kDark; DarkFood o; const double pull=p.gravity/9.81, v=std::max(.1,p.speed); minds::UnderIce sea; sea.waterKm=at.depthM/1000; sea.heatWm2=.087*pull; const auto live=minds::ventLiving({},sea,at.radiusEarth,p.kg,true,at.waterC); o.needW=live.needW;
    o.km2=o.needW*3.156e7/std::max(1e-9,at.snowG*k.dry*k.eats)/1e6; o.search=o.km2*1e6/(2*k.sees)/v/3600;
    // The farther they go, the less of the day is left to look for anything.
    for (double R=.25;R<=k.km;R+=.25) { const double way=2*(2./3)*R*1000/v/3600; if (way>=k.day-.5) break; const double hours=o.search*k.day/(k.day-way); if (hours>k.hours) break; o.reachKm=R; o.snow=kPi*R*R/o.km2; }
    o.spring=live.gardens ? at.springs*live.town : 0; o.most=o.snow+o.spring; return o;
}
} // namespace aiverse::genesis::city
