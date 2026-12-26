#pragma once
// How the planet of a people of peoples_table.h turns, where nobody has given it a system of its own, and what its bare ground is made of and looks like.
//
//   const auto s=peoples::spin(row);  s.dayHours, s.tiltDeg, s.locked        const auto g=peoples::soil(row);  g.soilR, g.rockR, g.sandR
//
// A rocky planet gets its spin from the last few great blows, and those come from all sides:
//   tilt    every direction of the axis is as likely (Kokubo and Genda 2010, Miguel and Brunini 2010), so its cosine is drawn, not the angle: upright axes are rare
//   day     blows alone leave 0.7 of the spin at which it would fly apart; still growth out of small bodies leaves some 150 hours. Real ones lie between: Mars, whom no moon has slowed, has 24.6
//   tides   its star slows it at a steady rate (Gladman et al. 1996, as in Exoplanet.h); what would have stopped within its age keeps one face to the star and stands upright
// No moon: one planet in twelve gets a great one (Elser et al. 2011), and none is told of here. Same name, same planet.
#include "../../src/Mineral.h"
#include "peoples_table.h"
namespace peoples {
struct Spin { double dayHours=24, tiltDeg=23, au=1, starMass=1; bool locked=false; std::uint64_t seed=0; };
inline double sizeKm(const Row& r) { return 6371*std::sqrt(std::max(.2,r.g)); }      // as in story()
inline Spin spin(const Row& r) {
    Spin o; o.seed=1469598103934665603ull; for (const char* c=r.id;*c;++c) o.seed=(o.seed^std::uint64_t(static_cast<unsigned char>(*c)))*1099511628211ull;
    // Whoever has a page of their own turns as it says there (tools/world/alien.py); Moros goes round its giant in 263 hours and shows it one face. The birds share the planet of Lethe.
    struct Known { const char* id; double hours, tilt; bool locked; }; static constexpr Known known[]{{"earth",24,23.4,false},{"verna",22,19,false},{"nox",283,0,true},{"grava",15,26,false},{"krona",34,9,false},{"aera",31,18,false},{"lethe",40,12,false},{"birds",40,12,false},{"moros",263,11,false},{"vihor",19,31,false}};
    const auto lot=[&](std::uint64_t k) { std::uint64_t z=o.seed+k*0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; };
    // A star of the main sequence: light as the fourth power of its mass, width as its 0.8th; the planet stands where it gets our light.
    o.starMass=std::pow(r.starK/5772,1/.6); o.au=o.starMass*o.starMass; const double R=sizeKm(r)*1000, GM=9.81*r.g*R*R, fast=.7*std::sqrt(GM/(R*R*R)), slow=2*3.14159265358979/(150*3600.);
    for (const auto& k:known) if (std::string(k.id)==r.id) { o.dayHours=k.hours; o.tiltDeg=k.tilt; o.locked=k.locked; return o; }
    // GIVEN(spin-lot): between the two every power of ten is as likely; by a reckoning of the blows themselves.
    double w=fast*std::pow(slow/fast,lot(1)); o.tiltDeg=std::acos(lot(2))*57.29577951;      // to the right or to the left it turns: the seasons are the same
    const double a=o.au*1.495978707e11, GMs=1.32712e20*o.starMass, m=GM/6.674e-11, slows=3*6.674e-11*(GMs/6.674e-11)*(GMs/6.674e-11)*.3*std::pow(R,5)/(std::pow(a,6)*.33*m*R*R*100);      // rad/s a second
    const double year=2*3.14159265358979*std::sqrt(a*a*a/GMs); w-=slows*4.57e9*3.15576e7; if (w<=2*3.14159265358979/year) { o.locked=true; o.tiltDeg=0; o.dayHours=year/3600; return o; } o.dayHours=1/(w/(2*3.14159265358979)-1/year)/3600; return o; }
/// The crust weathers by its warmth, rain, sea and air (src/Mineral.h).
inline aiverse::genesis::mineral::Ground soil(const Row& r) {
    namespace mn=aiverse::genesis::mineral; mn::Input in; in.temperatureC=std::lround(r.warmC); in.pressurePa=std::lround(101325*r.atm); in.oxygenPermille=std::lround(r.oxygen*1000); in.oceanPermille=std::lround(r.sea*1000); in.rainMm=std::lround(r.rainMm>=0 ? r.rainMm : rains(r.sea,r.warmC)); in.waterMilliOceans=std::lround(r.sea/.71*1000);
    in.frozenWater=r.warmC<-12 && r.sea>0; in.liquidWater=r.sea>0 && !in.frozenWater && r.atm>.01; in.plants=in.liquidWater; auto g=mn::ground(in); if (in.liquidWater && r.oxygen>.02) mn::rust(g); return g; }
/// Share of the ground under herbs, by rain against what the warmth dries up: the rule of the maps (src/Globe.h).
inline double verdure(const Row& r) { const double humid=(r.rainMm>=0 ? r.rainMm : rains(r.sea,r.warmC))/std::max(180.,220+22*std::max(r.warmC,-5.)), q=std::clamp((humid-.34)/.71,0.,1.); return r.oxygen>.02 ? q*q*(3-2*q) : 0; }
/// The same people on the planet as it turns.
inline Row turned(Row r) { const auto s=spin(r); r.dayHours=s.dayHours; r.tiltDeg=s.tiltDeg; return r; }
} // namespace peoples
