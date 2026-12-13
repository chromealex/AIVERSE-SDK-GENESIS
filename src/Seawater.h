#pragma once
#include "MarineCarbonate.h"
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace aiverse::genesis::planetary::ocean {

// GPU-TWIN: exempt — scalar reference diagnostics for an offline experiment.
// UNESCO Technical Papers 44 §§4–5. Sea pressure excludes 101325 Pa.
// No geopotential anomaly correction. Valid only for Earth's reference ocean.
inline double referenceDepthM(double seaDbar, double latitudeDeg) {
    if (!(seaDbar >= 0 && seaDbar <= 12000 && std::abs(latitudeDeg) <= 90))
        throw std::domain_error("Outside UNESCO reference-depth domain");
    const double s = std::sin(latitudeDeg * std::numbers::pi / 180);
    const double x = s * s;
    const double g = 9.780318 * (1 + x * (5.2788e-3 + 2.36e-5 * x)) + 1.092e-6 * seaDbar;
    return seaDbar * (9.72659 + seaDbar * (-2.2512e-5 +
           seaDbar * (2.279e-10 - 1.82e-15 * seaDbar))) / g;
}

// Initial freezing only. Positive-pressure salinity range limited to the
// measurements reported for the pressure coefficient. No brine extrapolation.
inline double freezingK(double sp, double seaDbar) {
    const bool surface = seaDbar == 0 && sp >= 4 && sp <= 40;
    const bool submerged = seaDbar > 0 && seaDbar <= 500 && sp >= 27 && sp <= 35;
    if (!surface && !submerged) throw std::domain_error("Outside freezing fit");
    const double t68 = sp * (-0.0575 + 1.710523e-3 * std::sqrt(sp) - 2.154996e-4 * sp)
                       - 7.53e-4 * seaDbar;
    // TEOS-10 A.1.1, Rusby approximation covers even t68 below -2 C.
    return 273.15 + (1 - 0.00025) * t68;
}

struct SeaIceBrine {
    bool valid=false;
    double salinityGKg=0, brineKg=0, iceKg=0, saltKg=0, liquidWaterKg=0, latentJ=0;
};

// GPU-TWIN: exempt — closed 1 kg diagnostic at zero sea pressure.
// POLY3 (Vancoppenolle et al. 2019, eq. 10), standard composition.
// Stop before possible ikaite precipitation. No drainage or heat feedback.
inline SeaIceBrine seaIceBrine(double sp,double t) {
    const double bulk=sp*35.16504/35;
    if (!(sp>=4 && bulk<=40 && t> -4.9 && t<=0)) return {};
    const double s=std::max(bulk,-t*(18.7+t*(.519+.00535*t)));
    const double liquid=bulk/s, ice=1-liquid, salt=bulk/1000;
    return {true,s,liquid,ice,salt,liquid-salt,329928.5*ice};
}

// Potential temperature referred to 1 atm on IPTS-68, not in-situ temperature.
// Reuse the SDK's EOS-80 density polynomial and fixed-point salinity root.
struct Parcel {
    int salinityMilli;
    int theta68MilliC;
};

inline double potentialDensityKgM3(Parcel p) {
    if (p.salinityMilli < 500 || p.salinityMilli > 40000 ||
        p.theta68MilliC < 0 || p.theta68MilliC > 40000)
        throw std::domain_error("Outside 1 atm density fit");
    return static_cast<double>(marine_detail::density(273150 + p.theta68MilliC,
        p.salinityMilli, marine_detail::root(p.salinityMilli))) / 1e5;
}

// Positive contrast indicates a possible static instability under the
// common-reference approximation. No conversion to a current speed.
inline double densityInversionKgM3(Parcel upper, Parcel lower) {
    return potentialDensityKgM3(upper) - potentialDensityKgM3(lower);
}

} // namespace aiverse::genesis::planetary::ocean
