#pragma once
// GENESIS, what makes a people ill. There is no list of illnesses. A germ is a few numbers: how it gets from one to another (breath, water, what bites), how long one is ill, how many
// it kills, how long whoever lived through it is safe. Beasts carry countless such germs; those who live among beasts catch one now and then, its numbers are drawn, and most of them go out at once.
// Which take hold, where, and what becomes of them follows:
//   takes hold   when one who is ill makes more than one ill. Breath needs crowds, water needs many who drink where others wash, what bites needs warmth and wet.
//   a wave       goes through all who are not safe yet (Kermack and McKendrick) and goes out for want of them.
//   stays        only where enough are born between two waves (Bartlett): then it is an illness of children, and few die of it.
//   hardens      a land that has lived with it loses the weakest first. A land that never met it has neither the safe nor the hard: there it kills most.
//   softens      a germ carried by breath needs its host on his feet, so the milder one wins; one carried by water or by what bites does not.
//   is known     who writes and counts can tell in time what the ill have in common; the more they count, the sooner. Then they keep water clean, keep out what bites, and make the well safe beforehand.
// No engine, no files; chance is handed in. Rates are those of the Earth, right to a factor of some.
#include "Barter.h"

namespace aiverse::genesis::plague {
using barter::pow;
inline constexpr int kMedia=3;      // how anything can get from one body to another: through the air, through what is drunk and eaten, through a third that carries it
inline constexpr std::array<nation::Said,kMedia> kMediaSaid{{{"с дыханием","by breath"},{"через воду","through water"},{"через укусы","by bites"}}};
// GIVEN(germs): how often one who lives with beasts brings a new germ to his own, and how far the numbers of germs scatter: the Earth; to come out of the beasts of each planet and how near they are to the people.
inline constexpr double kSpill=1e-9;        // a year for each who lives with beasts, a tenth of that for all others: set by the first illnesses that stayed, some five thousand years ago
inline constexpr double kKeep=300;          // so many ill at a time, or chance ends it between two waves
inline constexpr double kInherit=.3;        // share of what sets those apart who live from those who die that their children have
inline constexpr double kChild=.3;          // of children it kills so much less than of grown ones
struct Germ { double year=0; int from=0; std::array<double,kMedia> goes{}; double ill=.04, kills=.1, safe=1e9; double beasts=0; };       // goes: how many one makes ill by each medium where that is at its best; ill, safe: years; beasts: chance a year that it comes back from beasts of its first land
/// Those who still live next to the wild: where people stand thick there is little of it left.
inline double beside(double people, double km2) { return people/(1+people/std::max(km2,1.)/.5); }
/// unit(): a number 0..1.
template<class Unit> Germ drawn(Unit&& unit) {
    Germ g; double sum=0; for (auto& v:g.goes) { v=unit(); v=v*v*v; sum+=v; } double bell=-6; for (int i=0;i<12;++i) bell+=unit(); const double r=1.2*dmath::exp(.9*bell); for (auto& v:g.goes) v*=r/std::max(sum,1e-9);
    g.ill=4/365.*dmath::exp(4*unit()); { const double u=unit(); g.kills=.6*u*u*u*u; } g.safe=dmath::exp(1+6*unit()); { const double u=unit(); g.beasts=u<.7 ? 0 : .02*unit(); } return g;
}

/// Where they live, as a germ finds it: 0..1 and more for each medium. dense: people on a square kilometre; urban: share in towns; town: people of the greatest; led: share of food from led water; warmC, wet: of the land.
struct Place { double dense=1, urban=0, town=0, led=0, warmC=15, wet=.5; };
inline std::array<double,kMedia> meets(const Place& p) {
    const double thick=p.dense*(1+3*p.led); const double heat=nation::Ground::ramp(6,26,p.warmC);
    return {(1-p.urban)*(.35+.25*p.dense/(p.dense+20))+p.urban*(.6+.25*dmath::log(1+p.town/3000)),(1-p.urban)*thick/(thick+40)+p.urban*(1+.3*p.led),heat*p.wet*(.4+.6*thick/(thick+15)+.5*p.led)};
}
/// care: share of each medium that they have shut.
inline double makes(const Germ& g, const std::array<double,kMedia>& at, const std::array<double,kMedia>& care) { double r=0; for (std::size_t i=0;i<std::size_t(kMedia);++i) r+=g.goes[i]*at[i]*(1-care[i]); return r; }
/// Share of those not safe whom a wave reaches.
inline double wave(double r) { if (r<=1.0001) return 0; double z=1-1/(r*r); for (int i=0;i<30;++i) z=1-dmath::exp(-r*z); return std::clamp(z,0.,1.); }
/// Do so many keep it going? turn: share of them replaced by births in a year.
inline bool stays(const Germ& g, double r, double together, double turn) { return r>1.05 && together*(turn+1/std::max(g.safe,1.))*g.ill*(1-1/r)>kKeep; }
/// What a germ comes to kill when it has lived with them long enough.
inline double settles(const Germ& g) { double s=0; for (double v:g.goes) s+=v; return .01+.12*(1-g.goes[0]/std::max(s,1e-9)); }

// GIVEN(suspects): how many comparisons it takes to tell the cause of an illness from all else the ill have in common: set by the middle of the nineteenth century on the Earth.
inline constexpr double kSuspects=1.5e17;
/// Comparisons made in a year: by clerks who can read, each as quick as their boards allow.
inline double compares(double clerks, double reckon) { return clerks*1e7*.1*reach::reckonOf(reckon); }
/// Share of a medium they can shut, when they have made so many comparisons.
inline double shuts(double compared) { return .95*(1-dmath::exp(-std::max(compared/kSuspects-1,0.))); }
} // namespace aiverse::genesis::plague
