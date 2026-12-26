#pragma once
// How deep a foot goes into the ground: the pressure under a plate grows with depth as p = (k_c/b + k_phi) z^n [Bekker 1969], b its lesser half width, metres and kilonewtons.
// The numbers of the grounds are measured with plates [Wong, Theory of Ground Vehicles, as told in Schepelmann et al. 2025: NASA TM-20250006958, table 1; dry sand in J Phys Conf Ser 3283, 012013].
// Checked on an African elephant of 2635 kg on river sand, plates of .32 m, prints of 20 to 26 mm [Schanz et al. 2013: PLoS One 8, e77606]: dense sand gives 12 by the reckoned load and 29 by the 360 kPa they found (prints_check.cpp).
#include <algorithm>
#include <cmath>

namespace genesis::planet {

struct Soil {
    double n, cohesive, frictional;      // -, kN/m^(n+1), kN/m^(n+2)
    static constexpr Soil dense() { return {.79,102,5301}; }         // sand that lies firm, or a trodden path
    static constexpr Soil loose() { return {1.1,.99,1528.43}; }      // dry sand of a dune
    static constexpr Soil loam() { return {.73,41.6,2471}; }         // clayey loam, moist
    static constexpr Soil clay() { return {.5,13.19,692.15}; }       // clayey soil with 38 % of water
    static constexpr Soil snow() { return {1.6,4.37,196.72}; }

    /// Metres under a foot that presses with `newtons` on `area`, half: its lesser half width.
    double sinks(double newtons, double area, double half) const { if (!(newtons>0) || !(area>0) || !(half>0)) return 0; return std::pow(newtons*1e-3/area/(cohesive/half+frictional),1/n); }
    /// The most one foot of so many bears in a walk, newtons: the push is half a sine over the part of the cycle it is down, and all together carry the body.
    static double load(double kg, double gravity, int feet, double down) { return feet>0 ? kg*gravity/feet*1.5707963/std::clamp(down,.2,1.) : 0; }
};

} // namespace genesis::planet
