#pragma once
// GPU-TWIN: exempt — offline reference for a handful of closed water patches.
// Carbon equivalents and assumptions are documented in docs/persistence-nutrients.md.
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace persistence::nutrients {
// Organic pools use one fixed molar C:N:P ratio. Dissolved pools carry
// grams of the respective elements, not grams of the ions containing them.
inline constexpr double nitrogenPerC = 16.*14/(106*12);
inline constexpr double phosphorusPerC = 31./(106*12);

struct State {
    double dissolvedC = 24, dissolvedN = .14, dissolvedP = .031;
    double detritusC = .2, reducersC = .02;
};

struct Result {
    double processedC, respiredC, mortalityC; // g C/m² this step, not rates
};

namespace detail {
inline void positiveOrZero(double x) {
    if (!(std::isfinite(x) && x>=0)) throw std::invalid_argument("invalid nutrient stock or flow");
}

struct Potential {
    double uptake, maintenance, mortalityFraction;
    static constexpr double yield = .2;
    double respiration() const { return (1-yield)*uptake+maintenance; }
};

// Patankar sink x' = x / (1 + k dt), with rates frozen at the start.
// Processable detritus follows a saturating response D/(K+D) per reducer.
// Neither newly formed biomass nor material from deaths turns over again.
inline Potential potential(const State& s,double dtDays,double decayScale) {
    positiveOrZero(s.detritusC);
    positiveOrZero(s.reducersC);
    positiveOrZero(decayScale);
    if (!(std::isfinite(dtDays) && dtDays>0)) throw std::invalid_argument("invalid recycling step");
    constexpr double halfSaturation = .2, uptakeRate = 1, maintenanceRate = .02, mortalityRate = .03;
    const auto fraction = [dtDays](double k) {
        const double x = k*dtDays;
        if (!std::isfinite(x)) throw std::range_error("recycling rate out of range");
        return x/(1+x);
    };
    const double k = uptakeRate*decayScale*s.reducersC/(halfSaturation+s.detritusC);
    return {s.detritusC*fraction(k), s.reducersC*fraction(maintenanceRate), fraction(mortalityRate)};
}
} // namespace detail

// The caller adds exactly the returned carbon to the external algal stock.
inline double fix(State& s,double requestedC) {
    for (double v:{requestedC,s.dissolvedC,s.dissolvedN,s.dissolvedP}) detail::positiveOrZero(v);
    const double byN = s.dissolvedN/nitrogenPerC, byP = s.dissolvedP/phosphorusPerC;
    const double fixed = std::min({requestedC,s.dissolvedC,byN,byP});
    s.dissolvedC -= fixed;
    // Use the entire limiting stock directly, avoiding a rounded product
    // slightly larger than that stock when undoing the division.
    s.dissolvedN = fixed==byN ? 0 : s.dissolvedN-fixed*nitrogenPerC;
    s.dissolvedP = fixed==byP ? 0 : s.dissolvedP-fixed*phosphorusPerC;
    return fixed;
}

// Transfers from externally tracked producers and consumers. The caller
// removes these amounts from the donor and debits O₂ for respiration only.
inline void respire(State& s,double carbon) {
    detail::positiveOrZero(carbon);
    s.dissolvedC += carbon;
    s.dissolvedN += carbon*nitrogenPerC;
    s.dissolvedP += carbon*phosphorusPerC;
}

inline void deposit(State& s,double carbon) {
    detail::positiveOrZero(carbon);
    s.detritusC += carbon;
}

// Respiratory demand in g C/m² for the step. The integrator converts to
// g O₂ via 32/12 and allocates one shared oxygen fraction to all guilds.
inline double demand(const State& s,double dtDays,double decayScale=1.) {
    return detail::potential(s,dtDays,decayScale).respiration();
}

// Use the same detritus, reducer stocks, dt and scale as in demand().
// No aerobic growth on unprocessed substrate. Mortality continues in anoxia.
inline Result recycle(State& s,double dtDays,double satisfiedFraction=1.,double decayScale=1.) {
    if (!(satisfiedFraction>=0 && satisfiedFraction<=1))
        throw std::invalid_argument("invalid oxygen allocation");
    const auto p = detail::potential(s,dtDays,decayScale);
    const double processed = p.uptake*satisfiedFraction;
    const double respired = p.respiration()*satisfiedFraction;
    const double remaining = s.reducersC-p.maintenance*satisfiedFraction;
    const double dead = remaining*p.mortalityFraction;
    s.detritusC = s.detritusC-processed+dead;
    s.reducersC = remaining-dead+p.yield*processed;
    respire(s,respired);
    return {processed,respired,dead};
}

inline void verify() {
    auto check = [](bool ok,const char* why) {
        if (!ok) throw std::runtime_error(why);
    };
    auto near = [](double x,double y) { return std::abs(x-y)<1e-12; };
    for (int pool=0;pool<3;++pool) {
        State s;
        const double maxC = pool==0 ? .05 : (pool==1 ? .0795 : .1272);
        if (pool==0) s.dissolvedC = maxC;
        if (pool==1) s.dissolvedN *= .1;
        if (pool==2) s.dissolvedP *= .1;
        const State before = s;
        const double grown = fix(s,10);
        check(near(grown,maxC) && fix(s,1)==0,"dissolved nutrient limit");
        respire(s,grown);
        check(near(s.dissolvedC,before.dissolvedC) && near(s.dissolvedN,before.dissolvedN)
              && near(s.dissolvedP,before.dissolvedP),"mineralisation stoichiometry");
    }
    State inert;
    inert.reducersC = 0;
    check(demand(inert,.25)==0 && recycle(inert,.25).processedC==0,"missing decomposers");
    State anoxic;
    const auto stopped = recycle(anoxic,.25,0);
    check(stopped.processedC==0 && stopped.respiredC==0 && stopped.mortalityC>0
          && near(anoxic.detritusC+anoxic.reducersC,.22),"anoxic turnover");
    State slow, fast;
    const auto a = recycle(slow,.25,1,.2), b = recycle(fast,.25);
    check(a.processedC<b.processedC && a.respiredC<b.respiredC
          && fast.reducersC>.02 && fast.dissolvedN>.14 && fast.dissolvedP>.031,
          "aerobic detritus processing");

    // Closed dark patch. A pulse of dead algae must only move carbon into
    // detritus. Then a finite initial oxygen budget is fully consumed.
    State dark;
    deposit(dark,1);
    double oxygen = .1;
    for (int i=0;i<365*4;++i) {
        const double target = demand(dark,.25);
        const double fraction = target>0 ? std::min(1.,(oxygen*12/32)/target) : 1;
        const auto step = recycle(dark,.25,fraction);
        check(near(step.respiredC,target*fraction) && step.respiredC*32/12<=oxygen+1e-14,
              "recycling exceeded oxygen allocation");
        oxygen = std::max(0.,oxygen-step.respiredC*32/12);
        const double organic = dark.detritusC+dark.reducersC;
        check(fix(dark,0)==0 && dark.detritusC>=0 && dark.reducersC>=0
              && near(dark.dissolvedC+organic,25.22)
              && near(dark.dissolvedN+organic*nitrogenPerC,.14+1.22*nitrogenPerC)
              && near(dark.dissolvedP+organic*phosphorusPerC,.031+1.22*phosphorusPerC),
              "dark C/N/P balance");
    }
    check(near(oxygen,0) && near(dark.dissolvedC,24+.1*12/32) && dark.detritusC>1,
          "oxygen limited dark respiration");
}
} // namespace persistence::nutrients
