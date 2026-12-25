#pragma once
// GPU-TWIN: exempt — offline direct-beam spectral reference.
// See docs/absorption-atmosphere.md for coverage and attribution.
#include "AtmosphereFits.h"
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>
#include <stdexcept>

namespace absorption::atmosphere {
struct Result {
    double transmittance; // upper bound if any active absorber is missing
    bool supported;       // all positive columns covered by laboratory data
};

namespace detail {
using aiverse::genesis::dmath::exp;

template<std::size_t N>
inline std::optional<double> crossSection(const Knot (&fit)[N], double nm) {
    if (nm<fit[0].nm || nm>fit[N-1].nm) return std::nullopt;
    const auto* stop = std::lower_bound(fit+1,std::end(fit),nm,
        [](const Knot& p,double w) { return p.nm<w; });
    const auto& a = stop[-1];
    const auto& b = *stop;
    return exp(a.logM2+(nm-a.nm)/(b.nm-a.nm)*(b.logM2-a.logM2));
}

inline std::optional<double> oxygen(double nm) {
    if (auto sigma = crossSection(schumann,nm)) return sigma;
    return crossSection(herzberg,nm);
}
} // namespace detail

// Vertical columns in molecules/m², mu the positive cosine of incidence.
// Only absorption of the direct beam is modelled. On incomplete coverage,
// 1 − transmittance is the absorption floor. The rest is unresolved.
inline Result evaluate(double wavelengthNm,double oxygenColumnM2,double ozoneColumnM2,double mu) {
    if (!(wavelengthNm>0 && std::isfinite(wavelengthNm) && mu>0 && mu<=1
          && oxygenColumnM2>=0 && std::isfinite(oxygenColumnM2)
          && ozoneColumnM2>=0 && std::isfinite(ozoneColumnM2)))
        throw std::invalid_argument("invalid atmospheric transfer input");
    double tau = 0;
    bool supported = true;
    if (oxygenColumnM2>0) {
        if (auto sigma = detail::oxygen(wavelengthNm)) tau += *sigma*oxygenColumnM2;
        else supported = false;
    }
    if (ozoneColumnM2>0) {
        if (auto sigma = detail::crossSection(detail::ozone,wavelengthNm)) tau += *sigma*ozoneColumnM2;
        else supported = false;
    }
    return {detail::exp(-tau/mu),supported};
}

inline void verify() {
    auto check = [](bool ok,const char* why) {
        if (!ok) throw std::runtime_error(why);
    };
    constexpr double oxygen = 4.5e28, ozone = 300*2.687e20;
    auto reference = [&](double nm,double n2,double n3,double sigma) {
        const auto result = evaluate(nm,n2,n3,1);
        // Compare retrieved vertical optical depths with the measurements.
        check(result.supported && std::abs(-std::log(result.transmittance)/((n2+n3)*sigma)-1)<.0051,
              "atmospheric SI cross section");
    };
    reference(150.04,1e21,0,1.1561e-21);
    reference(220,oxygen,0,4.46e-28);
    reference(300,0,ozone,3.89926e-23);
    reference(600,0,ozone,5.11838e-25);
    check(std::abs(*detail::crossSection(detail::ozone,253.65)/1.1329e-21-1)<.025,
          "ozone comparison at 253.65 nm");
    for (double nm:{100.,130.99,131.,150.,175.,175.01,194.99,195.,204.99,205.,220.,240.,
                    240.01,300.,400.,600.,700.,700.01}) {
        const auto bare = evaluate(nm,0,0,1);
        const auto o2 = evaluate(nm,oxygen,0,1);
        const auto o3 = evaluate(nm,0,ozone,1);
        const auto both = evaluate(nm,oxygen,ozone,1);
        const auto slant = evaluate(nm,oxygen,ozone,.5);
        check(bare.supported && bare.transmittance==1,"bare atmosphere");
        check(o2.supported==((nm>=131 && nm<=175) || (nm>=205 && nm<=240))
              && o3.supported==(nm>=195 && nm<=700)
              && both.supported==(o2.supported && o3.supported)
              && slant.supported==both.supported,"atmospheric coverage");
        check((o2.supported || o2.transmittance==1) && (o3.supported || o3.transmittance==1)
              && std::abs(both.transmittance-o2.transmittance*o3.transmittance)<1e-14
              && std::abs(slant.transmittance-both.transmittance*both.transmittance)<1e-14,
              "independent absorbers or slant path");
        check(slant.transmittance>=0 && slant.transmittance<=both.transmittance
              && both.transmittance<=o3.transmittance
              && o3.transmittance<=evaluate(nm,0,ozone/10,1).transmittance,
              "atmospheric absorption monotonicity");
    }
    // Portable exponential versus the host library, including the
    // subnormal tail and the optically thick Schumann–Runge continuum.
    for (double tau:{.001,.375,1.,4.,64.,100.,700.,740.,745.1,1000.,5e7}) {
        const double expected = std::exp(-tau);
        check(std::abs(detail::exp(-tau)-expected)<=expected*1e-13+std::numeric_limits<double>::min(),
              "optical depth exponential");
    }
    for (double bad:{0.,-1.,1.1,std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try { (void)evaluate(300,0,ozone,bad); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected,"unsupported incidence accepted");
    }
    for (double bad:{-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try { (void)evaluate(300,0,bad,1); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected,"unsupported atmospheric column accepted");
    }
}
} // namespace absorption::atmosphere
