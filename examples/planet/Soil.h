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
    /// Metres under a hard wheel, by the same numbers: z = (3W / ((3-n) b k sqrt(D)))^(2/(2n+1)) [Bekker 1969]. wide: of its rim, across: its diameter.
    double rolls(double newtons, double wide, double across) const { if (!(newtons>0) || !(wide>0) || !(across>0)) return 0; return std::pow(3*newtons*1e-3/((3-n)*wide*(cohesive/wide+frictional)*std::sqrt(across)),2/(2*n+1)); }
    /// The most one foot of so many bears in a walk, newtons: the push is half a sine over the part of the cycle it is down, and all together carry the body.
    static double load(double kg, double gravity, int feet, double down) { return feet>0 ? kg*gravity/feet*1.5707963/std::clamp(down,.2,1.) : 0; }
};

/// What lies at a place, shares 0..1, and how a sole goes into it. damp: 0 a desert, 1 after a downpour. known: false where nobody has looked at the ground yet.
struct Bed {
    double sand=0, soil=0, snow=0, grass=0, bog=0, damp=0; bool known=false;
    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// Damp of the ground by the rain of a year, mm, and by what has soaked in now. GIVEN(damp): a dune under 150 mm a year is dry, ground under 1500 keeps moist; by a water balance of the place.
    static double moist(double rainMm, double soaked) { return std::clamp(std::max(.6*ramp(100,1500,rainMm),soaked),0.,1.); }
    /// Metres of ground under a foot; snow is told apart, a layer of its own lies on it (examples/world/Prints.h).
    // GIVEN(turf): a closed sod takes seven tenths of it, roots carry; by the strength of the roots that grow there.
    double sinks(double newtons, double area, double half) const { return give([&](const Soil& s) { return s.sinks(newtons,area,half); }); }
    double rolls(double newtons, double wide, double across) const { return give([&](const Soil& s) { return s.rolls(newtons,wide,across); }); }
    template<class On> double give(const On& on) const {
        double z=0, firm=ramp(.1,.45,damp), wet=ramp(.6,1,damp);
        if (sand>0) z+=sand*(on(Soil::loose())*(1-firm)+on(Soil::dense())*firm); if (soil>0) z+=soil*(on(Soil::dense())*(1-firm)+(on(Soil::loam())*(1-wet)+on(Soil::clay())*wet)*firm);
        if (bog>0) z+=(on(Soil::clay())-z)*std::min(bog,1.); return z*(1-.7*std::min(grass,1.));
    }
    /// How much of it runs: dry sand does, damp ground keeps the wall of a print.
    double runs() const { return std::clamp(sand/std::max(sand+soil,1e-9)*(1-ramp(.1,.45,damp)),0.,1.); }
    /// What is left of a hollow when the foot has gone. A wall of dry sand stands no steeper than 34 degrees; that of a print is two fifths of its half width across.
    double keeps(double deep, double half) const { return deep+(std::min(deep,.42*.6745*half)-deep)*runs(); }
};
/// Sand that a wind carries, m3 of it over each metre across the wind in a second: q = 2.78 rho/g (u*-ut)(u*+ut)^2 over the grain's threshold ut [Bagnold 1941; Kawamura 1951; White 1979]. wind: m/s ten metres up; airy: kg/m3; grains of a quarter of a millimetre, solid: kg/m3 of one (snow: 917).
inline double blown(double wind, double airy, double gravity, double solid=2650) {
    if (!(wind>0) || airy<1e-3 || !(gravity>0)) return 0; const double drag=wind*.4/std::log(10/.001), least=.1*std::sqrt(solid/airy*gravity*2.5e-4); return drag<=least ? 0 : 2.78*airy/gravity*(drag-least)*(drag+least)*(drag+least)/(.6*solid);
}

} // namespace genesis::planet
