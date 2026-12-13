#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>

// GPU-TWIN: exempt — scalar offline audits of individual columns, no engine state.
// Parameter sources and applicability in research/planetary/forcing/README.md.
namespace aiverse::genesis::forcing {
inline constexpr double pi = std::numbers::pi;
inline constexpr double auM = 149597870700.0;
inline constexpr double solarW = 3.828e26;
inline constexpr double sigma = 5.670374419e-8; // W m^-2 K^-4
inline constexpr double referenceWm2 = solarW / (4*pi*auM*auM);

inline void require(bool valid) {
    if (!valid) throw std::invalid_argument("Outside forcing diagnostic domain");
}

struct Orbit {
    double luminositySolar;
    double semimajorAU;
    double eccentricity;

    double fluxAtAxisWm2() const {
        require(luminositySolar >= 0 && std::isfinite(luminositySolar) &&
                semimajorAU > 0 && std::isfinite(semimajorAU) &&
                eccentricity >= 0 && eccentricity < 1);
        const double flux = referenceWm2*luminositySolar/semimajorAU/semimajorAU;
        require(std::isfinite(flux));
        return flux;
    }

    // Global and time mean before reflection. Constant Keplerian elements.
    double meanWm2() const {
        const double mean = fluxAtAxisWm2() / (4*std::sqrt(1-eccentricity*eccentricity));
        require(std::isfinite(mean));
        return mean;
    }

    // Instantaneous direct beam on a horizontal patch, including slow rotators.
    // Radians. theta is the local sidereal angle from the vernal equinox.
    // lambdaPeri is APPARENT stellar longitude at periapsis, not planet longitude.
    double patchWm2(double latitude, double theta, double tilt, double lambdaPeri,
                    double trueAnomaly) const {
        require(std::abs(latitude) <= pi/2 && tilt >= 0 && tilt <= pi &&
                std::isfinite(theta) && std::isfinite(lambdaPeri) &&
                std::isfinite(trueAnomaly) && std::isfinite(lambdaPeri+trueAnomaly));
        const double lambda = lambdaPeri+trueAnomaly;
        const double xy = std::cos(theta)*std::cos(lambda)
                        + std::sin(theta)*std::sin(lambda)*std::cos(tilt);
        const double mu = std::cos(latitude)*xy +
                          std::sin(latitude)*std::sin(lambda)*std::sin(tilt);
        const double scale = (1+eccentricity*std::cos(trueAnomaly)) /
                             (1-eccentricity*eccentricity);
        const double flux = fluxAtAxisWm2()*scale*scale*std::clamp(mu,0.,1.);
        require(std::isfinite(flux));
        return flux;
    }
};

struct Budget {
    double incomingWm2, reflectedWm2, absorbedWm2, effectiveK;
};

inline Budget budget(Orbit orbit, double bondAlbedo) {
    require(bondAlbedo >= 0 && bondAlbedo <= 1);
    const double incoming = orbit.meanWm2();
    const double absorbed = incoming*(1-bondAlbedo);
    const double temperature = std::sqrt(std::sqrt(absorbed/sigma));
    require(std::isfinite(temperature));
    return {incoming, incoming*bondAlbedo, absorbed, temperature};
}

// Planck fraction below 700 nm. Integral in x = hc/(lambda*kT) from x0
// to infinity, expanding 1/(exp(x)-1) as sum exp(-nx).
inline double shortFraction(double kelvin) {
    require(kelvin >= 2000 && kelvin <= 8000);
    const double x = 1.438776877e-2/(700e-9*kelvin);
    double sum = 0;
    for (int n=1; n<=24; ++n) {
        const double u = n*x;
        const double d = double(n)*n*n*n;
        sum += std::exp(-u)*(u*u*u+3*u*u+6*u+6)/d;
    }
    return 15*sum/(pi*pi*pi*pi);
}

inline double bandAlbedo(double kelvin, double shortA, double longA) {
    require(shortA >= 0 && shortA <= 1 && longA >= 0 && longA <= 1);
    const double fraction = shortFraction(kelvin);
    return fraction*shortA+(1-fraction)*longA;
}

struct Sun {
    double luminositySolar, xuvWm2AtAU, lymanAlphaWm2AtAU;
    std::optional<double> windMassLossRatio;
};

// Smooth reference at 1 au for the SDK clock, not a reconstruction of flares.
// Earlier wind rates are underconstrained. No silent power-law extrapolation.
inline Sun sun(double ageGyr) {
    constexpr double today = 4.54;
    require(ageGyr >= 0.2 && ageGyr <= today);
    Sun s{1/(1+0.4*(1-ageGyr/today)), 0.0297*std::pow(ageGyr,-1.23),
          0.0192*std::pow(ageGyr,-0.72), std::nullopt};
    if (ageGyr > 0.7) s.windMassLossRatio = std::pow(ageGyr/today,-0.75);
    return s;
}

// Bulk normal momentum flux at a local wind measurement. Equal ion speeds,
// m_alpha ~ 4 m_p, negligible electron inertia. No magnetic/thermal pressure.
inline double windRamNPa(double protonPerCm3, double speedKmS, double alphaPerProton) {
    // Diagnostic window for the near-Earth slow and fast examples only.
    require(protonPerCm3 >= 0 && protonPerCm3 <= 10 &&
            speedKmS >= 0 && speedKmS <= 800 &&
            alphaPerProton >= 0 && alphaPerProton <= .05);
    constexpr double protonKg = 1.67262192595e-27;
    const double speedMS = speedKmS * 1e3;
    const double massKgM3 = protonKg * (protonPerCm3*1e6) * (1+4*alphaPerProton);
    return 1e9 * massKgM3 * speedMS * speedMS;
}

// Mole fraction only. Requires all gases in the same box and units.
inline double co2Ppm(double airCO2Mmol, double otherDryGasMmol) {
    require(airCO2Mmol >= 0 && otherDryGasMmol > 0 &&
            std::isfinite(airCO2Mmol+otherDryGasMmol));
    return (airCO2Mmol/(airCO2Mmol+otherDryGasMmol))*1e6;
}

// Etminan et al. (2016), Table 1, modern Earth profiles. Delta RF, not ERF,
// surface temperature or an absolute greenhouse offset.
inline double earthCO2Wm2(double initialPpm, double finalPpm, double meanN2OPpb) {
    require(initialPpm >= 180 && initialPpm <= 2000 && finalPpm >= 180 &&
            finalPpm <= 2000 && meanN2OPpb >= 200 && meanN2OPpb <= 525);
    const double d = std::abs(finalPpm-initialPpm);
    return (5.36 - 2.4e-7*d*d + 7.2e-4*d - 2.1e-4*meanN2OPpb)
           *std::log(finalPpm/initialPpm);
}
} // namespace aiverse::genesis::forcing
