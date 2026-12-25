#pragma once
// GENESIS, what gives force by uniting and what can be thrown back: common ground of the engines (Thrust.h) and of the ways off a planet (Ascent.h). No engine, no files, no chance.
#include "Weigh.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::thrust {
using nation::Said;
constexpr double kC=299792458, kGas=8.314462, kU=1.66054e-27, kE=1.602177e-19;

enum class Proof : std::uint8_t { Flown, Tried, Physics };        // on the Earth of today
inline constexpr std::array<Said,3> kProofSaid{{{"летало","has flown"},{"испытано на земле","tried on the ground"},{"известно только физике","known to physics alone"}}};

/// Unions of stuffs: joule in a kilogram of both; share that becomes pace in a good throat; tank: kg for a kg.
struct Bond { Said name; double joule, share, work, tank; int fine; bool living, metal; };
// GIVEN(stores): six fuels, and below eight things to throw; to come out of the stuffs of the planet.
inline constexpr std::array<Bond,6> kBond{{{{"порошок, что горит без воздуха","a powder that burns without air"},3e6,.35,.0004,.12,3,false,false},{{"спирт из сока и жидкий кислород","spirit of sap and liquid oxygen"},8.6e6,.55,.0005,.06,6,true,false},{{"масло и жидкий кислород","oil and liquid oxygen"},9.9e6,.58,.0005,.05,7,false,false},
    {{"газ гниения и жидкий кислород","gas of rot and liquid oxygen"},1e7,.67,.0005,.06,7,true,false},{{"водород и кислород из воды","hydrogen and oxygen out of water"},1.33e7,.75,.0012,.13,8,false,false},{{"лёгкий металл и кислород","light metal and oxygen"},1.6e7,.25,.003,.05,8,false,true}}};
/// What can be thrown. u: mass of one piece; eV: to charge it; cp: J/kg/K when hot, 0: does not make a gas to speak of; work: for a kilogram by hand; hot: it bears no more than that without eating the wall.
struct Thrown { Said name; double u, eV, cp, work, tank; Proof proof; };
inline constexpr std::array<Thrown,8> kThrown{{{{"вода","water"},18,220,3600,.00002,.03,Proof::Flown},{{"водород","hydrogen"},2,160,16500,.002,.16,Proof::Flown},{{"тяжёлый газ из воздуха","heavy gas out of the air"},131,170,0,.4,.1,Proof::Flown},{{"лёгкий газ из воздуха","light gas out of the air"},40,190,520,.003,.12,Proof::Flown},
    {{"летучий металл","a metal that boils"},65,140,0,.01,.02,Proof::Flown},{{"сажа","soot"},720,120,0,.05,.02,Proof::Tried},{{"заряженные капли","charged drops"},6000,40,0,.002,.03,Proof::Flown},{{"каменная пыль","dust of rock"},1e9,0,0,.0004,.02,Proof::Physics}}};

/// What a hot gas reaches when it widens into nothing. Water and hydrogen fall apart at great heat and carry more; that is left out.
inline double throat(double cp, double hotK) { return std::sqrt(2*cp*hotK*.82); }
} // namespace aiverse::genesis::thrust
