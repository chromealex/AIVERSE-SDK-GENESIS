#pragma once
// GENESIS, how far a people has come, on scales that can be measured. Weigh.h numbers what they know by levels, each four times the work of the one before. A level is
// not a name for a set of tools: it stands for a number of physics, and what a thing asks for is found from what the thing is. Nobody writes "needs level 7" beside it.
//
//   heat     the hottest fire they can hold, K
//   fine     how truly they repeat a shape, m
//   living   the share of a plant that can be eaten after so much choosing of seed (Fare.h)
//   spin     how much a thread bears for its weight, J/kg
//   reckon   how many steps of reckoning a second a thing can take while it runs
//   sky      how long a thing serves in the void with no hand near it, s
//
//   t.asks[Fine]=reach::fine(3e-7);      // a film that has to be even to a third of a micrometre
//
// The scales are straight lines through what is known of the Earth (docs/derived.md). No engine, no files, no chance.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::reach {
inline double tens(double x) { return dmath::log(std::max(x,1e-300))/2.302585093; }
inline int up(double level) { return std::clamp(int(std::ceil(level-1e-6)),0,14); }
/// An open fire with bellows gives 1050 K; every level holds 130 K more, up to what no wall stands.
// GIVEN(scales): where the six scales begin and how far a level goes, after the forges, clocks, threads and counting machines of the Earth; to come out of trials.
inline double heatOf(double level) { return 1050+130*level; } inline int heat(double kelvin) { return up((kelvin-1050)/130); }
/// A hand alone is true to a centimetre; two levels are ten times as fine: a cart at 2, a clock at 4, an engine at 6, a chip at 9.
inline double fineOf(double level) { return 1e-2*dmath::exp(-1.151292546*level); } inline int fine(double metres) { return up(2*tens(1e-2/metres)); }
/// Twisted thread bears 165 kJ/kg; every level 1.65 times more, up to what the bonds of carbon bear.
inline double spinOf(double level) { return std::min(1.65e5*dmath::exp(.5007752879*level),4.6e7); } inline int spin(double strongPerDense) { return strongPerDense>4.6e7 ? 15 : up(dmath::log(strongPerDense/1.65e5)/.5007752879); }
/// One with a counting board takes a step in ten seconds; every level four times as many.
inline double reckonOf(double level) { return .1*dmath::exp(1.386294361*level); } inline int reckon(double stepsASecond) { return up(dmath::log(stepsASecond/.1)/1.386294361); }
/// Three hours at level 8, a hundred times longer with every level more.
inline double skyOf(double level) { return 1e4*dmath::exp(4.605170186*(level-8)); } inline int sky(double seconds) { return up(8+tens(seconds/1e4)/2); }
} // namespace aiverse::genesis::reach
