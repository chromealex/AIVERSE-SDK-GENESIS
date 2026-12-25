#pragma once
// GPU-TWIN: exempt — offline parameter study of 33 prescribed histories.
// The approximations and units are documented in docs/stellar-history.md.
// No measured atmosphere, escape rate or present water inventory is an input.
#include "ExoplanetCatalog.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace history::solar {
namespace ex = aiverse::genesis::exoplanet;
namespace physics = ex::detail;

inline constexpr int startMyr = 100, endMyr = int(1000 * physics::earthAgeGyr + 0.5);
inline constexpr double secondsMyr = 365.25 * 86400 * 1e6;
inline constexpr double G = 6.674e-11, au = 1.495978707e11;  // Exoplanet.h, SI
inline constexpr double earthMass = 5.972e24, earthRadius = 6.371e6;
inline constexpr double efficiency = 0.10, temperature = 400;
inline constexpr double hydrogenMass = 1.67356e-27, boltzmann = 1.380649e-23;

struct Body {
    const char* name;
    double mass, radius, orbitFactor;

    Body(const char* id, const ex::Input& p)
        : name(id), mass(p.massEarth*earthMass), radius(p.radiusEarth*earthRadius),
          orbitFactor(1/(p.semiMajorAU*p.semiMajorAU*std::sqrt(1-p.eccentricity*p.eccentricity))) {}
};

inline const std::array<Body,3> bodies{{
    {"earth", ex::catalog::earth()}, {"venus", ex::catalog::venus()}, {"mars", ex::catalog::mars()}
}};

// Tu et al. (2015), section 4. Luminosity A*t^(-beta) in erg/s, t in Myr.
// Extend each rounded fit at its own turnover value for a continuous plateau.
struct Band {
    double saturationMyr, amplitude, beta;
    double saturatedWatts() const {
        return 1e-7*amplitude*physics::pow(saturationMyr,-beta);
    }
    double watts(double age) const {
        return saturatedWatts()*physics::xuvNow(age,saturationMyr,beta);
    }
    double joules(double from, double to) const {
        return saturatedWatts()*secondsMyr*(physics::xuvTotal(to,saturationMyr,beta)
                                           -physics::xuvTotal(from,saturationMyr,beta));
    }
};

struct Sun {
    Band xray, euv;
    double flux(double age) const {
        return (xray.watts(age)+euv.watts(age))/(4*physics::pi*au*au);
    }
    double fluence(double from, double to) const {
        return (xray.joules(from,to)+euv.joules(from,to))/(4*physics::pi*au*au);
    }
};

inline constexpr Sun slow{{5.7,2.0e31,1.12}, {5.7,7.4e31,.96}};
inline constexpr Sun median{{23,2.6e32,1.42}, {23,4.8e32,1.22}};
inline constexpr Sun fast{{226,2.3e36,2.50}, {226,1.2e36,2.15}};

struct Case {
    const char* name;
    Sun sun;
    double hydrogenFraction;  // imposed atomic H/(H+O) at the base of escape
    double waterFraction;     // initial H2O mass / planet mass
};

// Separate sensitivity test: impose the same modern emission *per band*
// (Tu pp. 2–3), keeping the tabulated slopes and turnover ages.
inline Sun commonPresent(Sun s) {
    constexpr double logX = 27.2, logEuv = 4.8+.86*logX;
    s.xray.amplitude = physics::pow(10.,logX)*physics::pow(double(endMyr),s.xray.beta);
    s.euv.amplitude = physics::pow(10.,logEuv)*physics::pow(double(endMyr),s.euv.beta);
    return s;
}

inline const std::array<Case,11> cases{{
    {"slow",slow,.1,.001}, {"median",median,.1,.001}, {"fast",fast,.1,.001},
    {"sealed",median,0,.001}, {"steam",median,2./3,.001},
    {"poor",median,.1,.0001}, {"rich",median,.1,.01},
    // Added after the seven primary cases. None are replacements.
    {"trace",median,1e-4,.001}, {"slow_norm",commonPresent(slow),.1,.001},
    {"median_norm",commonPresent(median),.1,.001}, {"fast_norm",commonPresent(fast),.1,.001}
}};

inline double luminosity(double age) {
    return 1/(1+.4*(1-age/endMyr)); // Gough (1981), normalized at the SDK solar age
}

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// H loss through a static O background. Luger & Barnes (2015), eqs. 2 and
// 13. The cm^-1 diffusion parameter is multiplied by 100 for SI.
struct Escape {
    double kgPerJm2, diffusionKgS;
    Escape(const Body& body, const Case& c) {
        const double r = body.radius, gm = G*body.mass;
        const double b = 4.8e19*physics::pow(temperature,.75);
        const double particles = b*(gm/(r*r))*(15*hydrogenMass)*c.hydrogenFraction/(boltzmann*temperature);
        diffusionKgS = 4*physics::pi*r*r*particles*hydrogenMass;
        kgPerJm2 = efficiency*physics::pi*r*r*r/gm;
    }
};

struct State {
    double ageMyr = startMyr, dose = 0, water = 0, escapedH = 0, retainedO = 0, exhaustedMyr = 0;
};

struct History {
    Body body;
    Case scenario;
    Escape escape;
    double initial;
    State state;

    History(const Body& b, const Case& c)
        : body(b), scenario(c), escape(b,c), initial(c.waterFraction*b.mass) {
        require(c.waterFraction>0 && c.waterFraction<1 && c.hydrogenFraction>=0 && c.hydrogenFraction<=2./3,
                "invalid water inventory or H fraction");
        state.water = initial;
    }

    // One midpoint step. Once the last water leaves the inventory, only
    // incident dose continues. Interpolate the depletion event within this step.
    void advance(double dtMyr) {
        const double t = state.ageMyr;
        require(dtMyr>0 && t+dtMyr>t && t+dtMyr<=endMyr, "invalid age interval");
        const double flux = scenario.sun.flux(t+.5*dtMyr)*body.orbitFactor;
        const double dt = dtMyr*secondsMyr;
        state.ageMyr += dtMyr;
        state.dose += flux*dt;
        if (state.water==0) return;
        const double hRate = std::min(escape.kgPerJm2*flux,escape.diffusionKgS);
        const double possible = 9*hRate*dt;
        const double used = std::min(state.water,possible);
        if (possible>=state.water) state.exhaustedMyr = t+state.water/(9*hRate*secondsMyr);
        state.water -= used;
        state.escapedH += used/9;
        state.retainedO += 8*used/9;
    }
};

inline void run(std::ostream& out) {
    out << "body,scenario,age_myr,luminosity_solar,bolometric_w_m2,xuv_w_m2,xuv_dose_j_m2,"
           "initial_water_kg,water_kg,lost_water_kg,escaped_h_kg,oxygen_left_kg,"
           "hydrogen_fraction,exhausted_myr,radius_m\n";
    std::ostringstream row;
    row.imbue(std::locale::classic());
    row << std::setprecision(15);
    // Keep the entire first experiment as a byte-identical CSV prefix.
    auto emit = [&](const Body& b, const Case& c) {
        History h(b,c);
        for (int age=startMyr; age<=endMyr; age+=10) {
            while (h.state.ageMyr<age) h.advance(1);
            const auto& s = h.state;
            row.str("");
            row << b.name << ',' << c.name << ',' << age << ',' << luminosity(age) << ','
                << physics::earthFlux*luminosity(age)*b.orbitFactor << ',' << c.sun.flux(age)*b.orbitFactor
                << ',' << s.dose << ',' << h.initial << ',' << s.water << ',' << h.initial-s.water
                << ',' << s.escapedH << ',' << s.retainedO << ',' << c.hydrogenFraction << ','
                << s.exhaustedMyr << ',' << b.radius << '\n';
            out << row.str();
        }
    };
    for (auto [first,last]:{std::pair{0,7},std::pair{7,int(cases.size())}})
        for (const auto& b:bodies)
            for (int i=first;i<last;++i) emit(b,cases[i]);
    require(bool(out), "solar CSV write failed");
}

struct Error {
    double dose = 0, inventory = 0, depletionMyr = 0;
};

// Compare every reported epoch with an independent analytic integral and
// two shorter numerical steps. Return worst errors for the reproduction log.
inline Error convergence() {
    Error worst;
    for (const auto& b:bodies) for (const auto& c:cases) {
        History h(b,c), half(b,c), quarter(b,c);
        for (int year=startMyr+1; year<=endMyr; ++year) {
            const State before = h.state;
            h.advance(1);
            for (int i=0;i<2;++i) half.advance(.5);
            for (int i=0;i<4;++i) quarter.advance(.25);
            const State& s = h.state;
            const double tolerance = 2e-12*h.initial;
            require(s.dose>before.dose && s.water>=0 && s.water<=before.water
                    && s.escapedH>=before.escapedH && s.retainedO>=before.retainedO,
                    "invalid solar history step");
            require(std::abs(s.water+s.escapedH+s.retainedO-h.initial)<=tolerance
                    && std::abs(s.retainedO-8*s.escapedH)<=tolerance, "water mass balance");
            require(s.escapedH<=s.dose*h.escape.kgPerJm2+tolerance
                    && s.escapedH<=(year-startMyr)*secondsMyr*h.escape.diffusionKgS+tolerance,
                    "escape exceeds energy or diffusion limit");
            require((s.water==0)==(s.exhaustedMyr>0) && s.exhaustedMyr<=year
                    && (before.exhaustedMyr==0 || s.exhaustedMyr==before.exhaustedMyr),
                    "unreported or repeated depletion");
            if (year%10) continue;
            const double exact = c.sun.fluence(startMyr,year)*b.orbitFactor;
            require(std::isfinite(exact) && exact>0, "invalid reference XUV integral");
            worst.dose = std::max(worst.dose,std::abs(s.dose/exact-1));
            require(std::abs(quarter.state.dose/exact-1)<.1*std::abs(s.dose/exact-1)+1e-10,
                    "XUV quadrature does not converge");
            for (const auto& fine:{half.state,quarter.state}) {
                worst.inventory = std::max(worst.inventory,std::abs(s.water-fine.water)/h.initial);
                if (year==endMyr)
                    worst.depletionMyr = std::max(worst.depletionMyr,std::abs(s.exhaustedMyr-fine.exhaustedMyr));
            }
        }
        if (c.hydrogenFraction==0)
            require(h.state.water==h.initial && h.state.escapedH==0, "sealed water escaped");
    }
    return worst;
}

inline void verify() {
    require(luminosity(endMyr)==1 && luminosity(startMyr)<1, "solar luminosity normalisation");
    require(fast.flux(100)==fast.flux(226) && fast.flux(227)<fast.flux(226), "XUV plateau");
    require(slow.flux(100)<median.flux(100) && median.flux(100)<fast.flux(100), "XUV track order");
    // A=2.6e32 erg/s for X-rays and A=4.8e32 for EUV. At 1 Gyr the
    // exponents are -4.26 and -3.66 in base 10, independently of saturation.
    const double reference = (2.6e32*5.495408738576248e-5 + 4.8e32*2.187761623949553e-4)*1e-7;
    require(std::abs(median.flux(1000)*(4*physics::pi*au*au)/reference-1)<1e-11,
            "X-ray or EUV units");
    // Each modern band must agree across the normalised variants. No factor
    // of L_bol(t) belongs in these absolute stellar luminosities.
    for (auto s:{commonPresent(slow),commonPresent(median),commonPresent(fast)}) {
        require(std::abs(s.xray.watts(endMyr)/1.584893192461114e20-1)<1e-11
                && std::abs(s.euv.watts(endMyr)/1.555965631605075e+21-1)<1e-11, "solar band normalisation");
    }
    // A deliberately tiny cell reservoir empties a quarter of the way
    // through the first step. Energy still arrives after exhaustion.
    const auto& earth = bodies.front();
    Case finite = cases[1];
    const Escape limits(earth,finite);
    const double input = finite.sun.flux(startMyr+.5)*earth.orbitFactor;
    finite.waterFraction = .25*9*secondsMyr*std::min(limits.diffusionKgS,limits.kgPerJm2*input)/earth.mass;
    History dry(earth,finite);
    dry.advance(1);
    const State emptied = dry.state;
    dry.advance(1);
    require(std::abs(emptied.exhaustedMyr-(startMyr+.25))<1e-10
            && dry.state.water==0 && dry.state.dose>emptied.dose
            && dry.state.escapedH==emptied.escapedH && dry.state.retainedO==emptied.retainedO
            && std::abs(9*emptied.escapedH/dry.initial-1)<1e-12, "invalid depletion event");
    const auto errors = convergence();
    require(errors.dose<2e-5 && errors.inventory<1e-5 && errors.depletionMyr<.05,
            "solar history step too coarse");
    History h(bodies.front(),cases[1]);
    for (int i=0;i<900;++i) h.advance(1);
    auto resumed = h;
    while (h.state.ageMyr<endMyr) { h.advance(1); resumed.advance(1); }
    require(h.state.water==resumed.state.water && h.state.escapedH==resumed.state.escapedH
            && h.state.dose==resumed.state.dose && h.state.exhaustedMyr==resumed.state.exhaustedMyr
            && h.state.retainedO==resumed.state.retainedO, "solar checkpoint replay");
    std::ostringstream a,b;
    run(a);
    run(b);
    require(a.str()==b.str(), "solar CSV replay");
}
} // namespace history::solar
