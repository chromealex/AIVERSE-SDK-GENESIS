#pragma once
// How large the ships of a people are at each step of its history, how fast they go and what moves them, from the power it has in that year and from the ways
// it takes (Ascent.h). None of them burns anything. No engine, no renderer. docs/spaceflight.md.
//
//   const auto v=vessel::ship(vessel::Step::Worlds, vessel::Drive::Field, 2e11);      v.mass, v.length, v.pull, vessel::days(v, 9e10)
//
// Assumptions: a fiftieth of all power goes into space, sixty megajoules bring a kilogram up with all losses, one ship gets a three-hundredth of what a year
// brings up; a ship is mostly room: 200 kg a cubic metre, a ferry 100.
#include "Ascent.h"

namespace aiverse::genesis::vessel {
enum class Step { First, Ferry, Moon, Worlds, Great, City, Star }; inline constexpr int kSteps=7;
/// Field: a great coil that the wind of the star presses on, or a stream of iron grains thrown after it. Light: a skin that light presses on. Throw: let go
/// from the far end of a thread that turns with its planet, then a woven skin in the light.
enum class Drive { Field, Light, Throw };
inline constexpr double kAU=1.495978707e11, kLight=299792458, kYear=3.15576e7;

/// What moves the ships follows from the same stuffs as the way up: where a thread stands its far end throws, wire makes a coil, else a skin takes the light.
inline Drive driveOf(ascent::Way up, const ascent::Means& m) { return up==ascent::Way::Thread ? Drive::Throw : m.metal>=.3 ? Drive::Field : Drive::Light; }

struct Vessel { Step step=Step::First; Drive drive=Drive::Field; double mass=0, length=0, pull=0, cruise=0, spread=0, energy=0; int people=0; };      // kg, m, m/s2, m/s (0: it speeds up half the way and slows down the other half), radius of the coil or skin, J of its flight

/// What a year brings to orbit, kg.
inline double yearly(double watts) { return watts*.02*kYear/6e7; }
/// flux: W/m2 of the star's light where it flies. first: kg, what one start brings up.
inline Vessel ship(Step s, Drive d, double watts, double flux=1361, double first=6e4) {
    static constexpr double share[kSteps]{0,.06,.3,1,4,1,0}; Vessel v; v.step=s; v.drive=d; const double one=yearly(watts)/300; v.mass=s==Step::First ? first : std::max(first*(s==Step::Ferry ? 4 : 8),one*share[int(s)]);
    if (s==Step::Star) {      // a twentieth of all power for twenty years, half of it lost on the way to the ship; a twentieth of the speed of light
        v.cruise=.05*kLight; v.energy=watts*.05*20*kYear*.5; v.mass=std::min(v.energy/(.5*v.cruise*v.cruise),5e10); v.pull=v.cruise/(2*kYear); }
    static constexpr double slender[kSteps]{5,5,6,5,4.4,3.6,11}; const double room=v.mass/(s==Step::Ferry ? 100 : 200), wide=std::cbrt(room*6/(rocketry::kPi*slender[int(s)])); v.length=wide*slender[int(s)];
    if (s>=Step::Moon && s!=Step::Star) v.pull=d==Drive::Field ? .012 : 2*flux/kLight/.012;      // a coil of a superconductor in the wind of a star; twelve grams a square metre, ship and all
    v.spread=d==Drive::Field ? v.length*.6 : std::sqrt(v.mass/.012/rocketry::kPi); v.people=int(std::min(room*(s>=Step::City ? 1/2500. : 1/900.),2e9)); return v;
}
/// Days for a way of so many metres.
inline double days(const Vessel& v, double metres) { return (v.cruise>0 ? metres/v.cruise+v.cruise/v.pull : v.pull>0 ? 2*std::sqrt(metres/v.pull) : 0)/86400; }
} // namespace aiverse::genesis::vessel
