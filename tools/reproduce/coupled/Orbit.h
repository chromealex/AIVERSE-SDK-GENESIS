#pragma once
// GPU-TWIN: exempt — small offline integration of a pair of resonant actions.
// Equations, units and sources in docs/orbit-history.md.
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <vector>

namespace coupled::orbit {

inline constexpr double G = 6.67430e-11, GM = 37931206.23e9, saturnRadius = 60268e3;
inline constexpr double secondsMyr = 1e6*365.25*86400, referenceK = 1.59e-4;
inline constexpr int duration = 100, steps = 40; // Myr and steps per Myr
inline constexpr double mE = 7.21037e9/G, mD = 73.11607e9/G, rE = 252.10e3;
inline constexpr double kE = .01;

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// Planar Poincare actions. For either orbit L = lambda - deficit.
// The outer moon is passive. Its eccentricity action stays constant.
struct State {
    double lambdaE, lambdaD, deficitE, deficitD;
    double impulse = 0, work = 0, heat = 0;
    State add(const State& k, double dt) const {
        return {lambdaE+dt*k.lambdaE, lambdaD+dt*k.lambdaD,
                deficitE+dt*k.deficitE, deficitD+dt*k.deficitD,
                impulse+dt*k.impulse, work+dt*k.work, heat+dt*k.heat};
    }
};

inline double deficit(double lambda, double e) {
    return lambda*(e*e)/(1+std::sqrt(1-e*e));
}

inline State initial() {
    constexpr double axis = 238400e3;
    const double le = mE*std::sqrt(GM*axis), ld = mD*std::sqrt(GM*axis)*std::cbrt(2.);
    return {le,ld,deficit(le,.005),deficit(ld,.002)};
}

struct Body {
    double axis, motion, e2, torque;
    Body(double mass, double lambda, double gamma, double k) {
        const double x = gamma/lambda;
        require(lambda > 0 && x >= 0 && x < 1, "orbit: non-elliptic orbit");
        axis = (lambda/mass)*(lambda/mass)/GM;
        motion = std::sqrt(GM/(axis*axis*axis));
        e2 = x*(2-x);
        torque = 1.5*k*G*mass*mass/axis*std::pow(saturnRadius/axis,5);
    }
};

struct Pair {
    Body e, d;
    double power;
    Pair(const State& s, double k)
        : e(mE,s.lambdaE,s.deficitE,k), d(mD,s.lambdaD,s.deficitD,k),
          power(10.5*kE*std::pow(e.motion*rE,5)*e.e2/G) {}
};

inline State rate(const State& s, bool locked, double k) {
    const Pair p(s,k);
    const double sink = p.power/p.e.motion;
    const double inner = p.e.torque-sink, outer = p.d.torque;
    // The 2 lambda_D - lambda_E - varpi_E term exchanges actions in
    // proportions (-1, 2, 1, 0). Solve for its secular amplitude by
    // requiring the two fractional semimajor-axis drift rates to agree.
    const double ratio = s.lambdaD/s.lambdaE;
    const double h = locked ? (ratio*inner-outer)/(ratio+2) : 0.;
    return {inner-h, outer+2*h, h-sink, 0.,
            p.e.torque+p.d.torque, p.e.motion*p.e.torque+p.d.motion*p.d.torque, p.power};
}

inline State step(const State& s, bool locked, double k, double dtMyr) {
    const double dt = dtMyr*secondsMyr;
    const auto a = rate(s,locked,k);
    const auto b = rate(s.add(a,.5*dt),locked,k);
    const auto c = rate(s.add(b,.5*dt),locked,k);
    const auto d = rate(s.add(c,dt),locked,k);
    return s.add(a,dt/6).add(b,dt/3).add(c,dt/3).add(d,dt/6);
}

using Track = std::vector<State>;
inline Track integrate(bool locked, double k, int perMyr) {
    require(perMyr > 0 && perMyr <= 1000 && k >= 0, "orbit: invalid setup");
    Track result;
    result.reserve(duration*perMyr+1);
    result.push_back(initial());
    for (int i=0; i<duration*perMyr; ++i)
        result.push_back(step(result.back(),locked,k,1./perMyr));
    return result;
}

inline const Track& track(bool locked) {
    static const Track resonant = integrate(true,referenceK,steps);
    static const Track separate = integrate(false,referenceK,steps);
    return locked ? resonant : separate;
}

inline State at(bool locked, double t) {
    require(t >= 0 && t <= duration, "orbit: age outside trajectory");
    const int tick = static_cast<int>(t*steps);
    const auto& s = track(locked).at(tick);
    const double remaining = t - double(tick)/steps;
    return remaining > 0 ? step(s,locked,referenceK,remaining) : s;
}

// Mean heat deposited in Enceladus, W. Time in Myr relative to the present.
// For dt=0 return instantaneous power. Do not extrapolate into the spin-up.
inline double meanPowerW(bool resonant, double tMyr, double dtMyr) {
    require(dtMyr >= 0 && tMyr+dtMyr <= duration, "orbit: invalid interval");
    auto a = at(resonant,tMyr);
    if (dtMyr == 0) return Pair(a,referenceK).power;
    // Reset only the quadrature accumulator. Subtracting two large
    // cumulative heats discards the tiny tail after circularization.
    a.heat = 0;
    int tick = static_cast<int>(tMyr*steps)+1;
    const double end = tMyr+dtMyr;
    for (; double(tick)/steps < end; ++tick) {
        const double next = double(tick)/steps;
        if (next > tMyr) a = step(a,resonant,referenceK,next-tMyr);
        tMyr = next;
    }
    return step(a,resonant,referenceK,end-tMyr).heat/(dtMyr*secondsMyr);
}

// Independently reconstruct orbital changes from a and e, not the action rates.
struct Changes {
    double energy, momentum;
    explicit Changes(const Pair& p) {
        const Pair start(initial(),referenceK);
        const auto energyChange = [](double mass, Body a, Body b) {
            return .5*GM*mass*(b.axis-a.axis)/(a.axis*b.axis);
        };
        const auto angular = [](double mass, Body b) {
            return mass*std::sqrt(GM*b.axis*(1-b.e2));
        };
        energy = energyChange(mE,start.e,p.e)+energyChange(mD,start.d,p.d);
        momentum = (angular(mE,p.e)-angular(mE,start.e))+(angular(mD,p.d)-angular(mD,start.d));
    }
};

inline void run(std::ostream& out) {
    out << std::setprecision(15)
        << "body,scenario,age_myr,a_e_km,e_e,a_d_km,e_d,mean_motion_ratio,heat_gw,heat_j,"
           "work_j,orbital_change_j,impulse_nms,momentum_change_nms,saturn_k2_q\n";
    const auto write = [&](const char* name, const Track& data, double k) {
        for (int year=0; year<=duration; ++year) {
            const auto& s = data.at(year*steps);
            const Pair p(s,k);
            const Changes delta(p);
            out << "enceladus," << name << ',' << year << ',' << p.e.axis/1e3 << ',' << std::sqrt(p.e.e2)
                << ',' << p.d.axis/1e3 << ',' << std::sqrt(p.d.e2) << ',' << p.e.motion/p.d.motion
                << ',' << p.power/1e9 << ',' << s.heat << ',' << s.work << ',' << delta.energy
                << ',' << s.impulse << ',' << delta.momentum << ',' << k << '\n';
        }
    };
    write("locked",track(true),referenceK);
    write("free",track(false),referenceK);
    write("weak",integrate(true,.85e-4,steps),.85e-4);
    write("strong",integrate(true,2.33e-4,steps),2.33e-4);
}

inline void verify() {
    for (double k : {.85e-4,referenceK,2.33e-4}) {
        for (bool locked : {true,false}) {
            const auto data = integrate(locked,k,steps);
            const auto finer = integrate(locked,k,2*steps);
            for (int year=1; year<=duration; ++year) {
                const auto& s = data[year*steps];
                const auto& f = finer[year*2*steps];
                const Pair p(s,k), q(f,k);
                const Changes delta(p);
                require(s.heat >= data[(year-1)*steps].heat && s.impulse > 0 && s.work > 0,
                        "orbit: invalid transfer");
                require(std::abs(delta.energy+s.heat-s.work) <= 1e-6*(s.work+s.heat),
                        "orbit: work and dissipation mismatch");
                require(std::abs(delta.momentum-s.impulse) <= 1e-6*s.impulse,
                        "orbit: angular impulse mismatch");
                require(!locked || std::abs(p.e.motion/p.d.motion-2) < 1e-10, "orbit: ratio drift");
                require(std::abs(s.heat/f.heat-1) < 1e-7 && std::abs(p.e.axis-q.e.axis) < .1 &&
                        std::abs(p.d.axis-q.d.axis) < .1 && std::abs(std::sqrt(p.e.e2)-std::sqrt(q.e.e2)) < 1e-9,
                        "orbit: step refinement");
            }
        }
    }
    const Pair constrained(track(true).back(),referenceK), free(track(false).back(),referenceK);
    require(std::abs(free.e.motion/free.d.motion-2) > 1e-4 && free.power < constrained.power,
            "orbit: missing free control");
    const auto isolated = integrate(false,0.,steps).back();
    const Changes delta(Pair(isolated,0.));
    require(isolated.work == 0 && isolated.impulse == 0 && std::abs(delta.energy+isolated.heat) < 1e-6*isolated.heat
            && std::abs(delta.momentum) < 1e-11*initial().lambdaE, "orbit: isolated system");
    require(meanPowerW(false,99.,1.) > 0, "orbit: lost circularization tail");
    for (bool lock : {true,false}) {
        double transferred = 0;
        for (int i=0; i<duration*4; ++i)
            transferred += meanPowerW(lock,.25*i,.25)*.25*secondsMyr;
        require(std::abs(transferred/track(lock).back().heat-1) < 1e-10, "orbit: heat handoff");
    }
}
} // namespace coupled::orbit
