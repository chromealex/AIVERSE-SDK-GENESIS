#pragma once

#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace aiverse::genesis::planetary::interior {

// McDonough et al. (2020), tables 2–3. Heat excludes neutrino energy.
// Use only as an independent long-lived silicate Earth reference.
struct Nuclide {
    double halfLifeGa;
    double presentTW;
};

inline constexpr std::array<Nuclide, 6> silicateEarth{{
    {4.4683, 7.619}, {0.70348, 0.327}, {14.1, 7.979}, // U238, U235, Th232
    {1.262, 3.83}, {49.61, 0.0277}, {106.3, 0.0756}  // K40, Rb87, Sm147
}};

struct RadiogenicInterval {
    double olderTW = 0;
    double youngerTW = 0;
    double joules = 0;
};

// GPU-TWIN: exempt — six nuclides in an offline scalar comparison.
inline RadiogenicInterval radiogenic(double olderGaBP, double youngerGaBP) {
    if (!(0 <= youngerGaBP && youngerGaBP <= olderGaBP && olderGaBP <= 4.54))
        throw std::invalid_argument("Expected lookback ages 0 <= younger <= older <= 4.54 Ga");
    constexpr double joulesPerTWGa = 1e12 * 1e9 * 365.25 * 86400;
    RadiogenicInterval interval;
    for (auto [halfLifeGa, presentTW] : silicateEarth) {
        double lambda = std::numbers::ln2 / halfLifeGa;
        double youngerTW = presentTW * std::exp(lambda * youngerGaBP);
        interval.olderTW += presentTW * std::exp(lambda * olderGaBP);
        interval.youngerTW += youngerTW;
        interval.joules += joulesPerTWGa * youngerTW *
                           std::expm1(lambda * (olderGaBP - youngerGaBP)) / lambda;
    }
    return interval;
}

// Surface launch, no atmosphere, rotation, tides, thermal or other sources.
// GPU-TWIN: exempt — a single energy bound for a prescribed impact.
inline double impactEscapeCeilingKg(double massKg, double speedMS, double escapeMS,
                                    double availableKg) {
    if (!(massKg >= 0 && speedMS >= 0 && escapeMS > 0 && availableKg >= 0) ||
        !std::isfinite(massKg) || !std::isfinite(speedMS) ||
        !std::isfinite(escapeMS) || !std::isfinite(availableKg))
        throw std::invalid_argument("Invalid impact or target");
    if (massKg == 0) return 0;
    const long double ratio = static_cast<long double>(speedMS) / escapeMS;
    const long double limit = massKg * ratio * ratio;
    return limit < availableKg ? static_cast<double>(limit) : availableKg;
}

} // namespace aiverse::genesis::planetary::interior
