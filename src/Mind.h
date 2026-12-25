// Mind.h: how much of minding a work a machine can take over, and what is left to hands. From the steps of reckoning it has; no list of automatic machines. No engine, files or chance.
//
//   const double q=mind::enough(steps,mind::kMind[5]);      // does it see what it has to see?
//   const double h=mind::hands(steps,mind::kStar);          // share of the work at a star that hands still do
//
// Automat.h asks it by the years of a story, with the senses and gates they have found; Choice.h within the year, by their skill at reckoning and the force each of them has.
#pragma once
#include "DetMath.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::mind {
/// What a work asks of whoever minds it. hold, repeat, look: shares of the minding; places x often x cases: what looking takes, steps a second.
struct Mind { double hold, repeat, look, places, often, cases; int feels; constexpr double asks() const { return places*often*cases; } };      // feels: bits of Sense in Automat.h that hold its one number
// GIVEN(minding): how much of each work of Devise.h is holding one number, doing the same again, and looking; and how much there is to see; to come out of the works themselves.
inline constexpr std::array<Mind,12> kMind{{{.1,.1,.8,1e5,3,3e4,2},{.1,.2,.7,1e5,2,3e4,2},{.2,.3,.5,3e4,3,1e4,2},{.15,.05,.8,1e6,20,1e4,2},{.8,.15,.05,1e2,1,1e2,3},{.15,.55,.3,1e4,30,3e2,2},{.7,.2,.1,1e4,1,1e2,2},{.3,.6,.1,1e3,30,1e1,2},{.2,.6,.2,1e4,10,1e2,2},{.3,.6,.1,1e3,3,1e2,8},{.9,.05,.05,1e2,1,1e2,14},{.3,.3,.4,1e4,30,1e2,6}}};      // in the order of devise::Need
/// Of what there is to see, the share seen well enough: half with as many steps as it asks, nine tenths with some twenty times more.
inline double enough(double steps, double asks) { if (steps<=0) return 0; const double x=dmath::log(steps/asks)/2.302585/1.2; return 1/(1+dmath::exp(-1.7*x)); }
/// Works out there: to dig, to raise, to shape, to crush, to true. The places are those of devise::Need.
inline constexpr std::array<int,5> kStar{1,2,5,6,11};
/// Share of the works that hands still do. What holds a number or does the same again fails now and then; to find that and mend it is looking too, so it goes with how well they see.
template<std::size_t N> double hands(double steps, const std::array<int,N>& works) { double left=0; for (int i:works) { const auto& m=kMind[std::size_t(i)]; left+=1-enough(steps,m.asks()); } return left/double(N); }
} // namespace aiverse::genesis::mind
