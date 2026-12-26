#pragma once
// GENESIS, a people of many bodies that decide as one (docs/hive.md): what physics lets such a people be, and what it does not. No engine, no renderer, no chance.
//
//   const auto l=hive::limits({gravityG, fluxEarth, starK, radiusKm, land});      // l.people, l.fullYears, l.towerMPa, l.cityS, l.planetH, l.oneMind, ...
//
// The mind itself is an invention. What is counted here is right to a factor of some: how many can be fed, how high a grown tower stands, how fast a word goes round and how
// much of a mind fits into it, what a kilogram brought from another star costs. The numbers of life are those of Earth.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::hive {
struct Place { double gravityG=1, fluxEarth=1, starK=5772, radiusKm=6371, land=.3; };      // land: share that is dry
/// How such a people decides, in the words of choice::Folk (src/Choice.h): it waits longer than any one of them lives, puts most of what is left into what comes next, and ease does not calm it.
struct Temper { double patience=70, saves=.60, births=.030, calms=.03, enough=1e5; };

struct Limits {
    double usable=0;                      // share of the light of the star that leaves can use, 0..1
    double foodW=0, people=0, fullYears=0;     // W of food off all the land at best; how many that feeds; years to get there from a hundred million
    double towerMPa=0, towerMost=0;       // stress at the foot of a tower of 1500 m; metres of one that bone would carry with a third of its strength to spare
    double sapM=0;                        // metres to which one pull lifts water: higher it goes by steps, with pumps
    double wordBits=0, brainBits=0;       // bits a second from crest to crest; between the halves of one brain
    double cityS=0, planetH=0;            // seconds for a word across a city of 15 km; hours round half the planet, from eye to eye
    bool oneMind=false;                   // whether the bodies could think as one head does
    double oreJ=0, homeJ=0;               // J to send a kilogram to the next star and stop it there at a tenth of light; to win a kilogram of metal from poor rock at home
};
/// Share of the light of a body at T between two lengths of wave, metres.
inline double band(double T, double a, double b) { double in=0; const double c2=.0143877688; const int n=400; for (int i=0;i<n;++i) { const double l=a+(b-a)*(i+.5)/n, x=c2/(l*T); in+=(b-a)/n/(l*l*l*l*l)/(dmath::exp(std::min(x,500.))-1); } return std::clamp(15/(3.14159265358979*3.14159265358979*3.14159265358979*3.14159265358979)*c2*c2*c2*c2/(T*T*T*T)*in,0.,1.); }

inline Limits limits(const Place& p) {
    constexpr double kPi=3.14159265358979, kYear=31557600, kBody=100; Limits o; const double g=9.80665*p.gravityG, R=p.radiusKm*1000;
    // Leaves of a red star are black and take what reaches them down to .9 of a micron; two thirds of the light gets through the air, tended leaves keep one part in a hundred of what they catch.
    o.usable=band(p.starK,4e-7,p.starK<4000 ? 9e-7 : 7e-7); o.foodW=kPi*R*R*1361*p.fluxEarth*.66*o.usable*p.land*.01; o.people=o.foodW*.25/kBody;      // a quarter of what grows is eaten: the rest is stems, roots and the city itself
    o.fullYears=o.people>1e8 ? dmath::log(o.people/1e8)/dmath::log(1.03) : 0;
    // A tower whose girth shrinks upwards bears about its height times weight, less what the taper takes off: two thirds here.
    constexpr double kDense=1900, kBone=150e6; o.towerMPa=kDense*g*1500*.66/1e6; o.towerMost=kBone/3/(kDense*g*.66); o.sapM=130/p.gravityG;
    // Three hundred lights on a crest, each on or off eight times a second, a quarter of them free to say something new.
    o.wordBits=300*8*.25; o.brainBits=1e9; o.oneMind=o.wordBits>o.brainBits*1e-2;
    constexpr double kHop=60, kReact=.15; o.cityS=15000/kHop*kReact; o.planetH=kPi*R/kHop*kReact/3600;
    const double v=2.998e7; o.oreJ=v*v; o.homeJ=5e8;      // up to speed and down again, half of v squared each, with a perfect engine
    (void)kYear; return o;
}
} // namespace aiverse::genesis::hive
