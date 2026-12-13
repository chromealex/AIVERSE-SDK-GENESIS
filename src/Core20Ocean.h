#pragma once
#include "Core20Types.h"
#include "Seawater.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

namespace aiverse::genesis::core20::ocean {

// GPU-TWIN: exempt — bounded single-column transaction check outside bulk simulation.
// Diagnostic projection only. The caller owns M (solution + ice), S (in solution), H.
enum class Medium { unknown, marine, dilute };
enum class Status { ok, medium, pressure, inventory, salinity, mineral, warm, precision,
                    interval, dose, donor };
struct Projection {
    double mass_kg, salt_kg, enthalpy_J, temperature_K, liquid_kg, ice_kg, residual_J;
};
struct Reply {
    Status status;
    std::optional<Projection> value{};
};
struct Dose {
    I begin_s, end_s;
    double water_kg, surface_J; // signed into ocean, includes advected enthalpy
};

namespace detail {
// Adapted from VE1.2 Water.h and VE1 input/bridge.cpp (69eae42).
// No dependency on the research tree or its external phase symbol.
inline constexpr double zero = 273.15, maxK = zero + 34.99, ratio = 35.16504 / 35000.;

// UNESCO TP44 (1983), section 6 equation 26. Convert the independent
// variable AND differential to ITS-90 for integration with respect to kelvin.
inline double warm_cp(double sp,double t90) {
    const double t=1.00024*t90;
    const double c=4217.4+t*(-3.720283+t*(.1412855+t*(-.002654387+t*.00002093236)));
    const double a=-7.643575+t*(.1072763-.00138385*t);
    const double b=.1770383+t*(-.00407718+.00005148*t);
    const double w=t90>=11 ? 1 : (t90-10)*(t90-10)*(3-2*(t90-10));
    return 4000+w*(1.00024*(c+sp*(a+std::sqrt(sp)*b))-4000);
}
// Four-node Gauss-Legendre on each polynomial piece (degree at most seven).
inline double integrate(double sp,double lo,double hi) {
    const double mid=(hi+lo)/2, r=(hi-lo)/2;
    auto pair=[&](double x){return warm_cp(sp,mid-r*x)+warm_cp(sp,mid+r*x);};
    return r*(.6521451548625461*pair(.3399810435848563)
             +.34785484513745385*pair(.8611363115940526));
}

inline double warmH(double sp, double t) {
    return 40000 + integrate(sp, 10, std::min(t, 11.)) +
           (t > 11 ? integrate(sp, 11, t) : 0.);
}

inline double coldH(double sp, double t) {
    const auto b = planetary::ocean::seaIceBrine(sp, t);
    return (4000*b.brineKg + 2100*b.iceKg)*t - b.latentJ;
}
} // namespace detail

[[nodiscard]] inline Reply project(Medium medium, double sea_dbar, double mass_kg,
                                   double salt_kg, double enthalpy_J) {
    if (medium != Medium::marine) return {Status::medium};
    if (sea_dbar != 0) return {Status::pressure};
    if (!(std::isfinite(mass_kg) && mass_kg > salt_kg && salt_kg >= 0 &&
          std::isfinite(enthalpy_J))) return {Status::inventory};
    const double sp = salt_kg / (mass_kg * detail::ratio);
    if (!(sp >= 4 && sp <= 40.*35/35.16504)) return {Status::salinity};
    const double h = enthalpy_J / mass_kg;
    if (!std::isfinite(h)) return {Status::precision};
    double t = h/4000, ice = 0;
    if (h < 0) {
        double lo = std::nextafter(-4.9, 0.), hi = 0;
        const double limit = detail::coldH(sp, lo);
        if (h <= limit + 16*std::numeric_limits<double>::epsilon()*std::abs(limit))
            return {Status::mineral};
        if (t <= lo || planetary::ocean::seaIceBrine(sp,t).iceKg > 0) {
            for (int j=0; j<56; ++j) {
                t = (lo+hi)/2;
                if (detail::coldH(sp,t) < h) lo=t;
                else hi=t;
            }
            t = (lo+hi)/2;
            ice = mass_kg*planetary::ocean::seaIceBrine(sp,t).iceKg;
        }
        if (detail::zero+t <= detail::zero-4.9) return {Status::mineral};
    } else if (h > 40000) {
        double lo=10, hi=detail::maxK-detail::zero;
        const double cap = detail::warmH(sp,hi);
        if (enthalpy_J > cap*mass_kg) return {Status::warm};
        t = hi;
        if (enthalpy_J != cap*mass_kg) {
            t = lo+(hi-lo)*((h-40000)/(cap-40000));
            for (int j=0; j<52; ++j) {
                const double err = detail::warmH(sp,t)-h;
                if (std::abs(err)<5e-10) break;
                if (err<0) lo=t; else hi=t;
                const double next = t-err/detail::warm_cp(sp,t);
                t = next>lo && next<hi ? next : (lo+hi)/2;
            }
        }
    }
    const double liquid = mass_kg-ice, K = detail::zero+t;
    if (!(liquid>salt_kg && ice>=0 && K<=detail::maxK)) return {Status::precision};
    const double c = K-detail::zero;
    const double reconstructed = c>10 ? mass_kg*detail::warmH(sp,c)
        : (4000*liquid+2100*ice)*c - 329928.5*ice;
    const double residual = reconstructed-enthalpy_J;
    if (!(std::abs(residual)<=0.001)) return {Status::precision};
    return {Status::ok, Projection{mass_kg,salt_kg,enthalpy_J,K,liquid,ice,residual}};
}

// expected_s is the owner's committed boundary. No local clock, stock or accumulation.
[[nodiscard]] inline Reply advance(Medium medium, double sea_dbar, double mass_kg,
                                   double salt_kg, double enthalpy_J,
                                   I expected_s, const Dose& dose) {
    if (expected_s<0 || dose.begin_s!=expected_s || dose.end_s<=expected_s)
        return {Status::interval};
    if (!std::isfinite(dose.water_kg) || !std::isfinite(dose.surface_J)) return {Status::dose};
    auto before = project(medium,sea_dbar,mass_kg,salt_kg,enthalpy_J);
    if (!before.value) return before;
    if (-dose.water_kg > before.value->liquid_kg-salt_kg) return {Status::donor};
    const double m = mass_kg+dose.water_kg, h = enthalpy_J+dose.surface_J;
    if (std::abs((m-mass_kg)-dose.water_kg)>1e-8 ||
        std::abs((h-enthalpy_J)-dose.surface_J)>0.001) return {Status::precision};
    return project(medium,sea_dbar,m,salt_kg,h);
}

// Physical input view, not an ECS component. No access to State::heat_J or marker lots.
struct Input {
    Medium medium;
    double sea_dbar, mass_kg, salt_kg, enthalpy_J;
};

inline const char* reason(Status s) {
    switch (s) {
        case Status::ok: return "ok";
        case Status::medium: return "ocean_medium";
        case Status::pressure: return "ocean_surface_only";
        case Status::inventory: return "ocean_inventory";
        case Status::salinity: return "ocean_salinity";
        case Status::mineral: return "ocean_minerals_required";
        case Status::warm: return "ocean_warm_limit";
        case Status::precision: return "ocean_precision";
        case Status::interval: return "ocean_interval";
        case Status::dose: return "ocean_nonfinite_dose";
        case Status::donor: return "ocean_overdraw";
    }
    return "ocean_unknown";
}

// One uniform dose, in absolute SI units, for the entire supplied interval.
// The caller advances expected_s only after committing the returned candidate.
[[nodiscard]] inline Projection exchange(const Input& x, const Dose& whole, I expected_s,
                                         I begin_s, I end_s) {
    if (whole.begin_s<0 || begin_s!=expected_s || begin_s<whole.begin_s ||
        end_s<=begin_s || end_s>whole.end_s || whole.end_s-whole.begin_s>(I{1}<<53))
        throw std::invalid_argument(reason(Status::interval));
    const auto part = [&](double total) {
        const auto integral = [&](I at) {
            return total*(double(at-whole.begin_s)/double(whole.end_s-whole.begin_s));
        };
        return integral(end_s)-integral(begin_s);
    };
    const auto r = advance(x.medium,x.sea_dbar,x.mass_kg,x.salt_kg,x.enthalpy_J,expected_s,
                           {begin_s,end_s,part(whole.water_kg),part(whole.surface_J)});
    if (!r.value) throw std::invalid_argument(reason(r.status));
    return *r.value;
}
} // namespace aiverse::genesis::core20::ocean
