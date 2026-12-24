#pragma once
// How hot a rocky planet is inside, and what its volcanoes do because of it.
//
//   heat     mW per square metre of the surface: what the elements of the rock give and what is left of the birth, 87 on the Earth, as mass over the
//            square of the radius (that is gravity) and as the age to the power -1/2 (as src/ExoplanetSolvent.h has it), and the heat of tides on a
//            locked and eccentric orbit (src/ExoplanetTide.h)
//   awake    share of the great volcanoes that are at work. None below 40: Mars gives about 33 by this rule, the Moon 14, and there the great ones
//            sleep; the Earth comes to .39, a planet of 160 has every fourth asleep. The two limits are a choice, no law of nature.
#include "../../src/ExoplanetTide.h"
#include <algorithm>
#include <cmath>

namespace genesis::planet {

inline constexpr double kEarthHeat=87, kColdHeat=40;      // mW/m2

/// hours: of a year on a locked orbit, 0: not locked.
inline double innerHeat(double gravityG, double radiusM, double ageGyr, double hours, double eccentricity) {
    double q=kEarthHeat*gravityG*std::pow(std::max(ageGyr,.05)/4.57,-.5);
    if (hours>0 && eccentricity>0) if (const auto t=aiverse::genesis::tide::equilibrium({gravityG*9.80665*radiusM*radiusM/aiverse::genesis::tide::G,radiusM,hours*3600,eccentricity}); t.stable) q+=t.fluxW*1000;
    return q;
}
inline double awakeShare(double heat) { return std::clamp((heat-kColdHeat)/120,0.,.75); }

} // namespace genesis::planet
