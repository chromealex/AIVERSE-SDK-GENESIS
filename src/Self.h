#pragma once
// GENESIS, one of a people against the body all of them share: what the scene needs of it and nothing else. Reckoned in Selves.h.
#include <array>
#include <cmath>
#include <cstddef>

namespace aiverse::genesis::selves {

/// What the scene lays on a body of the people. All against that body: 1 is as it was made.
struct Self {
    bool on=false;                                 // false: a beast, a stranger to all this
    float size=1;                                  // height, of a grown one
    float leg=1, arm=1, neck=1, head=1, ear=1;     // lengths
    float trunk=1, legs=1, arms=1;                 // widths
    std::array<float,6> face{};                    // broader jaw, broader brow, longer, deeper muzzle, heavier brow, lower nose
    float dark=0, second=0, grey=0, mark=0;        // dark, second: measures of the two pigments more than the mean; grey: share of white hair; mark: how strong its own spots are
    int scars=0; bool male=false;      // male: only where a people has one body for both
};

/// What a measure of pigment lets through, red, green, blue: melanin takes as the wavelength to the power -3.48 (Jacques 1998).
inline std::array<double,3> through(double dark, double second) { static const std::array<double,3> takes{std::pow(620/545.,-3.48),1,std::pow(460/545.,-3.48)}; std::array<double,3> o{}; for (std::size_t i=0;i<3;++i) o[i]=std::exp(-dark*takes[i]-second*(takes[i]-1)); return o; }

} // namespace aiverse::genesis::selves
