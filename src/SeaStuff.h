#pragma once
// GENESIS, what those who live on the floor of the sea can build of: what settles, grows or lies there. The water says how much lime and silica it holds, the light what weeds make, the waves whether sand is thrown up for worms that glue it, the ground how far stone is, the hands what they are good at. Nobody is given a stuff of their own: src/ReefTown.h counts every one of them in every place and takes the cheapest.
//
//   const auto w=brine(chem);                          // w.lime against our warm seas, w.silica in micromoles
//   for (const auto& m:seaStuffs(chem,hands)) ...      // the ways to a wall, with their numbers; m.no: why it cannot be
//
// Estimates are marked GIVEN and stand in docs/given.md, sources in docs/reef-town.md.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis {
/// What the planet does to its water. co2: millionths of an atmosphere of ours, by pressure; meanC: of the planet, for the weathering; waterC: of the shoal; land: share of the planet; heat: out of the ground, ours 1; deep: far under the light, where what lived of silica above has sunk and given it back; spring: a hot spring in the midst of a place small enough to be built of it.
struct SeaChem { double co2=400, meanC=15, waterC=20, land=.29, rainMm=900, heat=1; bool deep=false, spring=false; };
/// The hands. soft: arms without a bone, that hold and weave but do not strike.
struct SeaHands { int arms=2, tips=5; bool soft=false; };
enum class SeaMade : std::uint8_t { Lime, Glass, Weed, Sand, Stone, Spring }; inline constexpr int kSeaMade=6;
inline constexpr std::array<const char*,std::size_t(kSeaMade)> kSeaMadeNames{"lime","glass","weed","sand","stone","spring"};
/// A way to a wall. dense: kg in a cubic metre as it stands; press: Pa of bending it bears with all safety, 0: only what its own weight holds down; grows: metres a year on each face where all is at its best; dark: share of that without light; stirred: only where waves lift sand; ways: share of a wall's front the current goes through; lasts: years; work: hours against carrying and setting stone, before the wait; sinks: what a cubic metre of it weighs in water, kg; bears: Pa it carries on end with all safety, so that no house of it grows higher than its foot can stand; fetched: it is brought from the rock.
struct SeaStuff { SeaMade made=SeaMade::Lime; double dense=1450, press=6e5, grows=0, dark=.33, ways=.15, lasts=150, work=.35, sinks=920, bears=2e6; bool stirred=false, fetched=false; const char* no=""; bool can() const { return !*no; } };

struct Brine { double lime=1, silica=5, alkali=2.3; };
/// Lime: over ages the water takes up what the air presses into it and loses it as lime on the floor, so that the carbonate in it hardly follows the air; what warm water lets go of its gas makes it easier. Silica: brought by rivers off weathered rock, taken by what lives of it.
inline Brine brine(const SeaChem& c) {
    Brine o; const double T=std::clamp(c.waterC,0.,45.)+273.15, co2=std::max(1.,c.co2);
    // GIVEN(buffer): how nearly the carbonate is held, .5 were wholly.
    o.alkali=2.3*dmath::pow(co2/400,.4); const double L=dmath::log(T), K0=dmath::exp(-60.2409+93.4517*100/T+23.3585*dmath::log(T/100)+35*(.023517-.023656*T/100+.0047036*T/100*T/100)), K1=dmath::pow(10.,-(3633.86/T-61.2172+9.6777*L-.011555*35+.0001152*35*35)), K2=dmath::pow(10.,-(471.78/T+25.929-3.16967*L-.01781*35+.0001122*35*35));      // Weiss 1974; Lueker 2000
    const double A=o.alkali*1e-3, s=K0*co2*1e-6; double h=1e-8; for (int i=0;i<60;++i) { const double f=s*K1/h+2*s*K1*K2/(h*h)-A; h*=std::clamp(1+f/A*.5,.5,2.); } const double carbonate=s*K1*K2/(h*h); o.lime=carbonate*.0103/6.5e-7;      // against aragonite at 25 degrees
    // GIVEN(silica): five micromoles in our lit water; weathering as Walker, Hays and Kasting have it.
    o.silica=std::min(1500.,5*dmath::pow(co2/400,.3)*dmath::exp((c.meanC-15)/13.7)*std::max(.01,c.land)/.29*std::sqrt(std::max(50.,c.rainMm)/900)*(c.deep ? 15 : 1)); return o;
}
/// All of them, those that cannot be with the reason.
inline std::vector<SeaStuff> seaStuffs(const SeaChem& c, const SeaHands& h) {
    const auto w=brine(c); std::vector<SeaStuff> all; const double many=dmath::pow(2./std::max(1,h.arms),.6), weaves=many*(h.soft ? .8 : 1)*dmath::pow(5./std::max(2,h.tips),.3), strikes=many*(h.soft ? 1.8 : 1);
    { SeaStuff m; const double q=(c.waterC-26)/13; m.grows=.0069*std::max(.1,dmath::exp(-q*q))*std::clamp((w.lime-1)/3,0.,1.3); m.work=.35*weaves; if (w.lime<1.1) m.no="the water dissolves lime"; all.push_back(m); }
    // GIVEN(glass): a kilogram and a half a year on a square metre of tended sponge where silica is plenty, half of it at 75 micromoles; walls are a lattice, a tenth of it glass.
    { SeaStuff m; m.made=SeaMade::Glass; m.dense=200; m.press=1e6; m.grows=1.5*w.silica/(w.silica+75)/m.dense; m.dark=1; m.ways=.35; m.lasts=80; m.sinks=100; m.bears=1e6; m.work=.30*weaves; if (m.grows<5e-5) m.no="no silica in the water"; all.push_back(m); }
    // GIVEN(weed): ten kilograms a year of wet weed on a square metre in full light, plaited to a felt that is a third weed; it breaks at .7 MPa, with a margin of five; what is torn is grown again within eight years.
    { SeaStuff m; m.made=SeaMade::Weed; m.dense=400; m.press=4.5e4; const double q=(c.waterC-18)/18; m.grows=.025*std::max(.1,dmath::exp(-q*q)); m.dark=0; m.ways=.30; m.lasts=8; m.sinks=10; m.bears=1e5; m.work=.12*weaves; all.push_back(m); }
    // GIVEN(bears): what each carries on end, a third to a tenth of what breaks a small piece.
    // GIVEN(sand): worms that glue what the waves throw at them thicken a reef by three centimetres a year.
    { SeaStuff m; m.made=SeaMade::Sand; m.dense=1700; m.press=8e4; m.grows=.03*std::clamp((c.waterC+2)/14,.1,1.); m.dark=1; m.ways=.12; m.lasts=25; m.sinks=1050; m.bears=3e5; m.stirred=true; m.work=.15*weaves; all.push_back(m); }
    { SeaStuff m; m.made=SeaMade::Stone; m.dense=2700; m.press=0; m.ways=.10; m.lasts=400; m.sinks=1675; m.bears=2.5e6; m.work=strikes; m.fetched=true; all.push_back(m); }
    // The stone of springs grows faster than any, but only over a spring: a town of thousands would need one under each house.
    { SeaStuff m; m.made=SeaMade::Spring; m.dense=1600; m.press=3e5; m.grows=.10; m.dark=1; m.lasts=100; m.sinks=1000; m.bears=1e6; m.work=.15*weaves; if (c.spring) m.no=""; else if (c.heat<8) m.no="springs are too far apart for a town"; all.push_back(m); }
    return all;
}
} // namespace aiverse::genesis
