// Science S2. Forced eccentricity experiments with a moving ice-Ih front.
// SI internally, except ages in Myr. Sources and limitations in docs/moon-history.md.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace history::ice {

constexpr double pi = 3.14159265358979323846;
constexpr double G = 6.67430e-11, secondsPerMyr = 1e6*365.25*86400;
constexpr double water = 1000, rock = 3300; // kg/m³, one water-equivalent volume for both phases
constexpr double limitPa = 208.566e6;        // ice Ih / ice III / liquid triple point
constexpr double latent = 333535;           // J/kg
constexpr double conductivity = 566.8;      // k(T) = conductivity/T in W/(m K)
constexpr double lossFactor = .01;          // illustrative k2/Q, common to all bodies
constexpr double dampingMyr = 100;          // specified forcing, not orbital evolution

struct Moon {
    const char* name;
    double radius, gm, hostGM, axis, e0, surfaceK;
};

// JPL mean elements (rounded e), satellite GM and mean radius, system GM for n.
constexpr double jupiter = 126712764.1e9, saturn = 37940584.8418e9;
constexpr std::array<Moon,3> moons{{
    {"europa",    1560.80e3, 3202.71210e9, jupiter,  671100e3, .009, 100},
    {"enceladus",  252.10e3,    7.21037e9, saturn,   238400e3, .005, 75},
    {"titan",     2574.76e3, 8978.13710e9, saturn,  1221900e3, .029, 93.7}
}};
struct Forcing {
    const char* name;
    double amplitude, decayPerMyr;
};
constexpr std::array<Forcing,3> scenarios{{
    {"maintained", 1, 0}, {"damped", 1, 1/dampingMyr}, {"no_tides", 0, 0}
}};
constexpr std::array<int,8> ages{{0,100,500,1000,2000,3000,4000,4500}};

inline double cube(double r) { return r*r*r; }
inline double volume(double r) { return (4*pi/3)*cube(r); }
inline double shellMass(double outer, double inner) {
    return (4*pi/3)*water*(outer-inner)*(outer*outer+outer*inner+inner*inner);
}

struct Interior {
    Moon moon;
    double gravity, rockKg, waterDepth, active, tideAtUnitE;
};

inline Interior interior(Moon m, double k = lossFactor) {
    const double r = m.radius, gravity = m.gm/(r*r);
    const double vRock = (m.gm/G - water*volume(r))/(rock-water);
    if (!(vRock > 0 && vRock < volume(r))) throw std::runtime_error("ice: invalid bulk density");
    const double waterDepth = r-std::cbrt(vRock/(4*pi/3));
    const double active = std::min(waterDepth, limitPa/(gravity*water));
    const double n = std::sqrt(m.hostGM/cube(m.axis));
    return {m,gravity,vRock*rock,waterDepth,active,10.5*k*std::pow(n*r,5)/G};
}

inline double eccentricity(const Interior& b, Forcing f, double age) {
    return b.moon.e0*f.amplitude*std::exp(-f.decayPerMyr*age);
}

// Exact average of exp(-rate*t) from t=0 to dt, also defined for snapshots.
inline double meanDecay(double rate, double dt) {
    const double z = rate*dt;
    return z == 0 ? 1 : -std::expm1(-z)/z;
}

inline double tidal(const Interior& b, Forcing f, double age, double dt = 0) {
    const double e = eccentricity(b,f,age);
    return b.tideAtUnitE*e*e*meanDecay(2*f.decayPerMyr,dt);
}

inline double radioactive(const Interior& b, double age, double dt = 0) {
    // Chen et al., Tables 1–2. Initial mass fraction, W/kg isotope, decay rate /Myr.
    struct Isotope { double fraction, specific, rate; };
    static constexpr Isotope isotopes[] = {
        {5.4e-9,   5.687e-4,9.8485e-4}, // U-235
        {19.9e-9,  9.465e-5,1.5514e-4}, // U-238
        {38.7e-9,  2.638e-5,4.9405e-5}, // Th-232
        {738.0e-9, 2.917e-5,5.4279e-4}  // K-40
    };
    double wattsPerKg = 0;
    for (const auto& i : isotopes)
        wattsPerKg += i.fraction*i.specific*std::exp(-i.rate*age)*meanDecay(i.rate,dt);
    return b.rockKg*wattsPerKg;
}

struct State {
    double ice, liquid, liquidKg, baseK, joules, lossW;
};

// Integral of cp = 185 + 7.037 T from the surface reference temperature.
inline double sensible(double surfaceK, double t) {
    return (t-surfaceK)*(185+3.5185*(t+surfaceK));
}

// A single continuous coordinate for the phase boundary. Positive x is the
// melted fraction of active depth. Negative x cools the fully frozen layer.
inline State profile(const Interior& b, double x, double transport) {
    const double r = b.moon.radius, surface = b.moon.surfaceK;
    const double liquid = b.active*std::max(0.,x);
    const double ice = b.active-liquid, base = r-ice;
    const double pressure = b.gravity*water*ice;
    // Secant through the two end points of the IAPWS ice Ih melting curve.
    const double meltK = 273.16-(273.16-251.165)*pressure/limitPa;
    const double baseK = surface+(1+std::min(0.,x))*(meltK-surface);
    const double logRatio = std::log(baseK/surface);
    const double loss = transport*4*pi*conductivity*r*base*logRatio/ice;
    const double liquidKg = shellMass(base,r-b.active);
    double energy = liquidKg*(sensible(surface,baseK)+latent);
    // Four-point Gauss-Legendre on relative depth [0,1]. ln(T/Ts) varies
    // linearly with 1/r in the spherical, source-free conductive shell.
    static constexpr double z[] = {.069431844202974,.330009478207572,.669990521792428,.930568155797026};
    static constexpr double w[] = {.173927422568727,.326072577431273,.326072577431273,.173927422568727};
    for (int i = 0; i < 4; ++i) {
        const double radius = r-z[i]*ice;
        const double t = surface*std::exp(logRatio*z[i]*base/radius);
        energy += w[i]*4*pi*radius*radius*water*ice*sensible(surface,t);
    }
    return {ice,liquid,liquidKg,baseK,energy,loss};
}

// Trapezoid rule for the outgoing flux. Both stored energy and heat loss
// increase with x. Bisection crosses the freeze-out boundary without a clamp.
inline State step(const Interior& b, State old, double inputW, double dtSeconds, double transport) {
    double lo = -1, hi = 1;
    State next{};
    for (int i = 0; i < 51; ++i) {
        const double mid = (lo+hi)*.5;
        next = profile(b,mid,transport);
        if (next.joules-old.joules > dtSeconds*(inputW-.5*(next.lossW+old.lossW))) hi = mid;
        else lo = mid;
    }
    return next;
}

using Series = std::array<State,ages.size()>;
inline Series evolve(const Interior& b, Forcing f, double transport = 1, int stepsPerMyr = 2) {
    Series series{};
    State state = profile(b,.5,transport);
    series[0] = state;
    const double dt = 1./stepsPerMyr;
    int tick = 0;
    for (std::size_t i = 1; i < ages.size(); ++i) {
        for (; tick < ages[i]*stepsPerMyr; ++tick) {
            const double age = tick*dt;
            const double input = radioactive(b,age,dt)+tidal(b,f,age,dt);
            const auto next = step(b,state,input,dt*secondsPerMyr,transport);
            const double residual = next.joules-state.joules+dt*secondsPerMyr*(.5*(next.lossW+state.lossW)-input);
            if (!(std::abs(residual) < 1e-10*(state.joules+input*dt*secondsPerMyr)))
                throw std::runtime_error("ice: step energy mismatch");
            state = next;
        }
        series[i] = state;
    }
    return series;
}

inline void run(std::ostream& out) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << std::setprecision(12)
        << "body,scenario,age_myr,eccentricity,tidal_gw,radiogenic_gw,loss_gw,ice_km,liquid_km,liquid_kg,"
           "active_km,unresolved_km,base_k,stored_j,enhanced_ice_km,enhanced_liquid_kg,half_k_ice_km,double_k_ice_km\n";
    for (const auto& m : moons) {
        const auto b = interior(m);
        for (const auto& f : scenarios) {
            const auto normal = evolve(b,f), enhanced = evolve(b,f,3);
            const auto half = evolve(interior(m,lossFactor*.5),f), twice = evolve(interior(m,2*lossFactor),f);
            for (std::size_t i = 0; i < ages.size(); ++i) {
                const auto& s = normal[i];
                const int age = ages[i];
                csv << m.name << ',' << f.name << ',' << age << ',' << eccentricity(b,f,age)
                    << ',' << tidal(b,f,age)/1e9 << ',' << radioactive(b,age)/1e9 << ',' << s.lossW/1e9
                    << ',' << s.ice/1e3 << ',' << s.liquid/1e3 << ',' << s.liquidKg << ',' << b.active/1e3
                    << ',' << (b.waterDepth-b.active)/1e3 << ',' << s.baseK << ',' << s.joules
                    << ',' << enhanced[i].ice/1e3 << ',' << enhanced[i].liquidKg
                    << ',' << half[i].ice/1e3 << ',' << twice[i].ice/1e3 << '\n';
            }
        }
    }
    out << csv.str();
}

inline void verify() {
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    const auto close = [](double a, double b) {
        return std::abs(a-b) <= 1e-11*std::max({1.,std::abs(a),std::abs(b)});
    };
    const auto maintained = scenarios[0], damped = scenarios[1], off = scenarios[2];
    for (const auto& m : moons) {
        const auto b = interior(m);
        const double mass = shellMass(m.radius,m.radius-b.active);
        require(close(b.rockKg+shellMass(m.radius,m.radius-b.waterDepth), m.gm/G),
                "ice: mass inventory");
        require(b.active <= b.waterDepth && b.gravity*b.active*water <= limitPa*(1+1e-12),
                "ice: depth outside ice Ih domain");
        require(tidal(b,off,0) == 0 && tidal(b,off,100,100) == 0 &&
                close(tidal(b,{nullptr,.5,0},0)*4, tidal(b,maintained,0)) &&
                close(tidal(interior(m,2*lossFactor),maintained,0), 2*tidal(b,maintained,0)) &&
                close(tidal(b,damped,100), tidal(b,maintained,0)*std::exp(-2.)),
                "ice: forcing law");
        require(radioactive(b,0) > radioactive(b,1000) && radioactive(b,4500) > 0 &&
                close(2*radioactive(b,0,100),radioactive(b,0,50)+radioactive(b,50,50)) &&
                close(2*tidal(b,damped,0,100),tidal(b,damped,0,50)+tidal(b,damped,50,50)),
                "ice: exponential heat integration");
        State prev = profile(b,-1,1);
        require(prev.lossW == 0 && prev.liquidKg == 0 && prev.joules == 0,
                "ice: cold boundary");
        for (int j = -99; j < 100; ++j) {
            const auto s = profile(b,j/100.,1);
            require(s.joules > prev.joules && s.lossW > prev.lossW &&
                    s.liquidKg >= 0 && s.liquidKg <= mass && close(s.ice+s.liquid,b.active) &&
                    close(s.liquidKg+shellMass(m.radius,m.radius-s.ice),mass),
                    "ice: non-monotone energy or mass");
            prev = s;
        }
        // A state in balance must be retained. Two initially different states
        // exposed to that same power must keep a thermal memory.
        const auto warm = profile(b,.5,1), cool = profile(b,.25,1);
        const auto fixed = step(b,warm,warm.lossW,secondsPerMyr/2,1);
        const auto warming = step(b,cool,warm.lossW,secondsPerMyr/2,1);
        require(close(fixed.joules,warm.joules) && warming.joules > cool.joules &&
                warming.joules < fixed.joules, "ice: missing state transfer");
        for (const auto& f : scenarios) {
            for (const auto& parameters : std::array<std::array<double,2>,4>{{
                    {{1,1}}, {{1,3}}, {{.5,1}}, {{2,1}} }}) {
                const auto variant = interior(m,lossFactor*parameters[0]);
                const auto nominal = evolve(variant,f,parameters[1]);
                const auto finer = evolve(variant,f,parameters[1],4);
                for (std::size_t j = 0; j < ages.size(); ++j) {
                    const auto& s = nominal[j];
                    require(s.ice > 0 && s.liquid >= 0 && close(s.ice+s.liquid,b.active) &&
                            s.baseK >= m.surfaceK && s.baseK <= 273.16 &&
                            s.liquidKg >= 0 && s.liquidKg <= mass,
                            "ice: stored state out of bounds");
                    require(std::abs(s.ice-finer[j].ice) < 1 &&
                            std::abs(s.baseK-finer[j].baseK) < .01 &&
                            std::abs(s.joules-finer[j].joules) < .0001*finer[j].joules,
                            "ice: timestep convergence");
                }
            }
        }
    }
    const auto enceladus = interior(moons[1]);
    const auto a = evolve(enceladus,maintained), repeated = evolve(enceladus,maintained);
    const auto d = evolve(enceladus,damped), control = evolve(enceladus,off);
    for (std::size_t j = 0; j < ages.size(); ++j)
        require(a[j].joules == repeated[j].joules && a[j].ice == repeated[j].ice &&
                a[j].liquidKg == repeated[j].liquidKg, "ice: non-repeatable evolution");
    require(a.back().liquidKg > 0 && d.back().liquidKg == 0 && control.back().liquidKg == 0 &&
            d[1].joules > control[1].joules, "ice: Enceladus forcing contrast");
}

} // namespace history::ice
