#pragma once
// GENESIS, what sticks to a hide. A beast is as dirty as the ground it walks on makes it, and as clean as rain, water and its own shaking keep it: no picture of dirt is laid on anybody.
//   1. Feet fling grains. What leaves a foot at a speed v comes v*v/2g high, so legs are dusty from below, higher where the pull is weak and where one runs.
//   2. A grain stays on a skin only while it clings better than it is shaken: of dry grains those finer than some 90 micrometres (Shao and Lu 2000). A coat holds coarser ones between its hairs, and longer.
//   3. Wet soil gives way under a foot by its pressure and splashes; it dries on as a crust that falls off after days. Sand does not: it has nothing to bake with.
//   4. Rain washes. How long ago the last one was, and when each of them lay down or rolled, is another number for every beast.
// Test: grime (tests/Grime.cpp). docs/grime.md.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::grime {

/// The ground where it lives. sand: share of coarse grain in it, 1 a dune; wet: how soaked it is now, 0 .. 1, the one wetness of the scene; shore: share of it that lies wet by a water.
struct Land { double g=9.81, rainMm=600, sand=.4, wet=0, shore=0, grass=0, snow=0; std::uint32_t seed=0; };      // seed: of the herd, one rain falls on all of it
/// Metres, kilograms, seconds. area: under all the feet it stands on; hair: length of the coat; slimy: a skin that is never dry; rolls: it lies in the dust to be rid of vermin; washes: it has hands and a home.
struct Body { double kg=100, legs=.6, area=.03, walk=1, run=0, hair=0; bool slimy=false, lies=true, flies=false, rolls=true, washes=false; std::uint32_t id=0; };
/// feet: share of the hide that dust covers at the ground; high: metres after which a third of that is left; back: on what looks up; under: on the side it lies on; mud: how much of its crust is still there, up to `mire` metres.
struct Coat { double feet=0, high=.1, back=0, under=0, mud=0, mire=0; bool clean() const { return feet<.01 && back<.01 && under<.01 && mud<.01; } };

namespace detail {
inline double part(double x) { return std::clamp(x,0.,1.); }
inline double roll(std::uint32_t id, int k) { std::uint32_t h=id*2654435761u+std::uint32_t(k)*0x9e3779b9u; h^=h>>15; h*=0x85ebca6bu; h^=h>>13; h*=0xc2b2ae35u; h^=h>>16; return (h+.5)/4294967296.; }
/// Share covered by so many grams a square metre of grains of this size, laid down at random.
inline double covered(double gM2, double grainM) { return 1-std::exp(-gM2/(2/3.*2650*grainM*1000)); }
}

// GIVEN(flung): a foot swings at three times the pace of the body, and grains leave it with four tenths of that; a hundredth of the way is run.
inline double flung(const Body& b, double g) { const double run=std::max(b.run,b.walk), v2=.99*b.walk*b.walk+.01*run*run; return 1.2*1.2*v2/(2*std::max(g,.05)); }
/// Metres: the coarsest dry grain that clings to a bare hide which is shaken with twice its own weight.
inline double clings(double g) { return std::sqrt(6*3e-4/(3.14159*2650*3*std::max(g,.05))); }
// GIVEN(mire): soaked soil holds 50 kPa at its face and 600 more with every metre below it; a walking foot bears twice what it bears standing.
inline double sinks(const Body& b, double g) { return std::clamp((2*b.kg*g/std::max(b.area,1e-5)/1000-50)/600,0.,.4*b.legs); }

inline Coat coat(const Body& b, const Land& l) {
    using namespace detail; Coat o; const double bare=1-part(l.grass*.8), open=bare*(1-part(l.snow)), H=flung(b,l.g), hold=1-std::exp(-b.hair/.02);
    // GIVEN(rains): a day of rain brings 6 mm, but half of it washes nothing off. GIVEN(wades): each goes through water once in twenty days, twice as often beside it. Days since the last of the two.
    const double every=365/std::clamp(l.rainMm/12,.2,300.), rained=-every*std::log(roll(l.seed,1)), since=std::min(rained,-20/(1+20*part(l.shore))*std::log(roll(b.id,1)));
    // GIVEN(fines): a fifth of soil and a fortieth of sand is fine enough to cling. A day on foot throws 1500 g on a square metre of leg close to the ground, and 15 g of what hangs in the air settle on the rest. By the dust on herds that drive over dry land.
    const double fine=std::clamp(clings(l.g)/90e-6,.5,2.5)*(.20*(1-l.sand)+.025*l.sand), kept=fine+(1-fine)*hold*.5;
    // GIVEN(sheds): who has hands wipes itself every evening; a bare hide loses its dust in a third of a day, long hair in five days; a skin that is wet washes itself.
    const double days=b.washes ? .33 : (.33+4.7*hold)*(b.slimy ? .15 : 1), lasts=days*(1-std::exp(-since/days)), grain=hold>.5 ? 120e-6 : 50e-6, dry=1-part(l.wet*1.2);
    o.feet=b.flies ? 0 : covered(1500*open*kept*lasts,grain)*(.25+.75*dry); o.high=std::max(H,.02)*(1+hold*.6);
    o.back=covered((b.flies ? 2 : 15)*open*(.3+.7*(1-part(l.rainMm/1200)))*(.5+l.sand)*lasts,grain)*dry;
    // GIVEN(rolled): who has no hands to scratch with lies down in the dust every third day; half of it is shaken off at once.
    if (b.rolls && !b.slimy && l.rainMm<1500) o.back=std::max(o.back,.55*open*dry*std::exp(3*std::log(roll(b.id,2))/std::max(days,.5))*(.4+.6*roll(b.id,3)));
    if (b.lies) o.under=part((.25+.5*hold)*open*(.4+.6*roll(b.id,4)))*(.3+.7*dry);
    // GIVEN(crust): dried mud falls off a bare hide in a day and a half, out of a coat in five.
    const double clay=part(1.15*(1-l.sand)), crust=1.5+3.5*hold, moist=std::max({part(l.wet*1.3),part(l.shore*2)*(roll(b.id,5)<.6 ? 1. : .4),std::exp(-std::max(rained,b.washes ? 3*crust*roll(b.id,7) : 0)/crust)*part(l.rainMm/300)}); if (!b.flies && !b.slimy) { o.mud=clay*(1-part(l.snow))*(1-.5*part(l.grass))*moist; o.mire=sinks(b,l.g)+.35*H+.02; } else if (!b.flies) { o.mud=.4*clay*part(l.wet+l.shore); o.mire=.3*H+.01; }
    o.mire*=.6+.8*roll(b.id,6); return o; }

} // namespace aiverse::genesis::grime
