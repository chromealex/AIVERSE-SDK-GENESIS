// GPU-TWIN: exempt — optional offline reference calculation.
#pragma once
#include "Animals.h"
#include "Nutrients.h"
#include "../production/Plants.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace persistence {
namespace n = nutrients;
namespace a = animals;
namespace p = production::plants;
constexpr double oxygenPerC = 32./12;
constexpr const char* cases[] = {"solar", "near", "miller", "steady", "shield", "no_grazers",
                                "single", "low_n", "low_p", "slow_decay", "no_exchange", "shock"};
constexpr int stops[] = {1, 10, 30, 100, 365, 3650, 36500, 364635, 365000, 365001, 365010,
                         365030, 365100, 365365, 401500, 547500, 730000};

inline void check(bool valid, const char* reason) {
    if (!valid) throw std::runtime_error(reason);
}

struct Light {
    double par, uva, uvb, stock, respiration, gross, steadyGross;
};
struct Water {
    double dt, k, response;
    // Exact exchange against an imposed external equilibrium, with constant
    // biological source over dt. response is the fractional integrated rate.
    Water(double step, double exchange) : dt(step), k(exchange),
        response(k ? -std::expm1(-k*dt)/(k*dt) : 1.) {}

    double available(double oxygen) const {
        return (oxygen/response + k*dt*(8 - oxygen))/oxygenPerC;
    }
    double end(double oxygen, double netC) const {
        const double next = oxygen + response * (oxygenPerC * netC + k*dt*(8 - oxygen));
        check(next >= -1e-12 && std::isfinite(next), "negative oxygen");
        return std::max(0., next);
    }
    double below(double from, double to) const {
        if (from >= 5 && to >= 5) return 0;
        if (from <= 5 && to <= 5) return dt;
        const double f = (5-from)/(to-from);
        const double t = k ? -std::log1p(-f*k*dt*response)/k : f*dt;
        return from < 5 ? t : dt-t;
    }
};

struct Totals {
    double organic, carbon, nitrogen, phosphorus;
};
// Time integrals span millions of steps. Keep the low-order terms for
// the independent production minus respiration closure test.
struct Sum {
    double value = 0, correction = 0;
    void operator+=(double amount) {
        const double y = amount - correction, next = value + y;
        correction = (next-value) - y;
        value = next;
    }
};
struct Patch {
    n::State nutrients;
    a::State animals;
    double algae = 1, oxygen = 8;
    Sum fixed, respired, exchanged;
    std::array<double,2> extinct{-1,-1};
    std::array<double,3> recovery{-1,-1,-1}, target{};
    Totals totals() const {
        const auto& s = nutrients;
        const double organic = algae + s.detritusC + s.reducersC + animals.carbon[0] + animals.carbon[1];
        return {organic, organic + s.dissolvedC, organic*n::nitrogenPerC + s.dissolvedN,
                organic*n::phosphorusPerC + s.dissolvedP};
    }
    std::array<double,3> stocks() const { return {algae, animals.carbon[0], animals.carbon[1]}; }

    void pulse() {
        target = stocks();
        const auto loss = a::shock(animals, .9);
        n::deposit(nutrients, loss.detritusC + .9 * algae);
        algae -= .9 * algae;
        for (int i=0; i<3; ++i) if (target[i] == 0) recovery[i] = -2; // already absent
    }
};

struct Window {
    double oxygenMin = 1e30, nightMin = 1e30, belowDays = 0;
    double algae = 0, small = 0, large = 0, oxygen = 0;
    Sum gross, respiration, recycled;
    int count = 0;
};

inline void step(Patch& patch, Window& w, const Light& light, const Water& water, double multiplier,
                 bool shield, double decay, double time) {
    auto& s = patch.nutrients;
    auto& herb = patch.animals;
    const double dt = water.dt;
    const double uv = shield ? 0 : multiplier;
    const double retained = a::stress(herb, dt, light.uva * uv, light.uvb * uv);
    const double standing = patch.algae;
    double potential = 0;
    if (multiplier && standing > 0) {
        // At one gram the S7 fraction is recovered. Beer attenuation keeps
        // total intercepted light below incident light at any biomass.
        const double intercept = -std::expm1(std::log1p(-p::interception) * standing);
        const double effective = light.par * multiplier * intercept / (standing * p::interception);
        potential = p::evaluate(effective).grossGCm2Day * standing * retained * dt;
    }
    const double gross = n::fix(s, potential);
    const double algaeAsk = light.respiration * standing * dt;
    const double animalAsk = a::oxygenRequest(herb, dt);
    const double totalAsk = algaeAsk + animalAsk + n::demand(s, dt, decay);
    const double initial = patch.oxygen;
    const double share = totalAsk ? std::min(1., (water.available(initial) + gross)/totalAsk) : 1.;
    const double algaeRespired = algaeAsk * share;
    const auto recycled = n::recycle(s, dt, share, decay);
    const double dead = standing * dt / p::replacementDays;
    patch.algae = standing + gross - algaeRespired - dead;
    const auto f = a::advance(herb, dt, patch.algae, animalAsk * share);
    patch.algae -= f.consumedC;
    n::respire(s, algaeRespired + f.respiredC);
    n::deposit(s, dead + f.detritusC);
    const double respired = algaeRespired + f.respiredC + recycled.respiredC;
    patch.oxygen = water.end(initial, gross - respired);
    patch.exchanged += patch.oxygen - initial - oxygenPerC * (gross - respired);
    patch.fixed += gross;
    patch.respired += respired;

    check(patch.algae >= 0 && herb.carbon[0] >= 0 && herb.carbon[1] >= 0 &&
          s.detritusC >= 0 && s.reducersC >= 0 && s.dissolvedC >= 0 &&
          s.dissolvedN >= 0 && s.dissolvedP >= 0, "negative patch pool");
    for (int i=0; i<2; ++i)
        if (herb.carbon[i] == 0 && patch.extinct[i] == -1) patch.extinct[i] = time;
    if (time > 365000 && patch.target[0] > 0) {
        const auto stocks = patch.stocks();
        for (int i=0; i<3; ++i)
            if (patch.recovery[i] == -1 && stocks[i] >= .9 * patch.target[i])
                patch.recovery[i] = time - 365000;
    }
    w.oxygenMin = std::min(w.oxygenMin, std::min(initial, patch.oxygen));
    if (multiplier == 0) w.nightMin = std::min(w.nightMin, std::min(initial, patch.oxygen));
    w.belowDays += water.below(initial, patch.oxygen);
    w.oxygen += .5*(initial + patch.oxygen);
    w.algae += patch.algae;
    w.small += herb.carbon[0];
    w.large += herb.carbon[1];
    w.gross += gross;
    w.respiration += respired;
    w.recycled += recycled.processedC;
    ++w.count;
}

inline void run(std::ostream& out, std::string_view scenario, const Light& l, int steps) {
    Patch patch;
    patch.algae = l.stock;
    auto& h = patch.animals;
    auto& s = patch.nutrients;
    if (scenario == "low_n") s.dissolvedN *= .1;
    if (scenario == "low_p") s.dissolvedP *= .1;
    if (scenario == "no_grazers") h.carbon = {0,0};
    if (scenario == "single") h.carbon[1] = 0;
    for (int i=0; i<2; ++i) if (!h.carbon[i]) patch.extinct[i] = 0;
    const auto initial = patch.totals();
    const auto parents = h.carbon;
    const bool constant = scenario == "steady", shield = scenario == "shield" || scenario == "solar_shield";
    const double decay = scenario == "slow_decay" ? .2 : 1.;
    const Water water(1./steps, scenario == "no_exchange" ? 0. : .5);
    int day = 0;
    for (int stop : stops) {
        Window w;
        double finalMinimum = 0;
        if (day == 365000 && scenario == "shock") patch.pulse();
        while (day < stop) {
            finalMinimum = patch.oxygen;
            for (int i=0; i<steps; ++i) {
                step(patch, w, l, water, constant ? 1 : (i < steps/2 ? 2 : 0),
                     shield, decay, day + (i+1)*water.dt);
                finalMinimum = std::min(finalMinimum, patch.oxygen);
            }
            ++day;
        }
        const auto v = patch.totals();
        const double dc = v.carbon - initial.carbon, dn = v.nitrogen - initial.nitrogen,
                     dp = v.phosphorus - initial.phosphorus;
        // Independent oxygen ledger via net change in all organic pools.
        const double residual = patch.oxygen - 8 - patch.exchanged.value - oxygenPerC*(v.organic-initial.organic);
        check(std::abs(patch.fixed.value - patch.respired.value - (v.organic-initial.organic)) <= 1e-6,
              "integrated net carbon budget");
        check(std::max({std::abs(dc), std::abs(dn), std::abs(dp), std::abs(residual)}) <= 1e-6,
              "elemental or oxygen budget");
        for (int i=0; i<2; ++i)
            check(std::abs(parents[i]+h.born[i]-h.died[i]-h.catabolized[i]-h.carbon[i]) <= 1e-6,
                  "demographic budget");
        const double span = w.count * water.dt;
        out << scenario << ',' << steps << ',' << day << ',' << span << ',' << l.par
            << ',' << (shield ? 0 : l.uva) << ',' << (shield ? 0 : l.uvb)
            << ',' << (constant ? l.steadyGross : l.gross);
        for (double value : {s.dissolvedC, s.dissolvedN, s.dissolvedP, patch.algae, s.detritusC,
                s.reducersC, h.carbon[0], h.carbon[1], h.born[0], h.born[1], h.died[0], h.died[1],
                h.catabolized[0], h.catabolized[1], h.turnovers[0], h.turnovers[1],
                patch.extinct[0], patch.extinct[1], h.algaeDamage, h.damage[0], h.damage[1],
                patch.oxygen, w.oxygenMin, constant ? -1. : w.nightMin, finalMinimum, w.belowDays,
                w.algae/w.count, w.small/w.count, w.large/w.count, w.oxygen/w.count,
                w.gross.value/span, w.respiration.value/span, w.recycled.value/span, patch.fixed.value, patch.respired.value,
                patch.exchanged.value, dc, dn, dp, residual, patch.recovery[0], patch.recovery[1],
                patch.recovery[2]}) out << ',' << value;
        out << '\n';
    }
}

inline void scan(std::istream& in, std::ostream& out, bool refine) {
    Light source[3];
    for (auto& l : source) {
        check(bool(in >> l.par >> l.uva >> l.uvb >> l.stock >> l.respiration >> l.gross >> l.steadyGross)
              && l.par > 0 && l.uva > 0 && l.uvb > 0 && l.stock == p::standingGCm2,
              "invalid S6/S7 control");
        const auto reference = p::evaluate(l.par, 1, .5);
        check(std::abs(reference.respirationGCm2Day-l.respiration)<1e-12 &&
              std::abs(reference.grossGCm2Day-l.gross)<1e-12 &&
              std::abs(p::evaluate(l.par).grossGCm2Day-l.steadyGross)<1e-12,
              "S7 initial production mismatch");
    }
    in >> std::ws;
    check(in.eof(), "extra S8 data");
    out << "case,steps_per_day,day,span_days,par,uva,uvb,s7_gross,dic,din,dip,algae,detritus,reducers,"
           "small,large,born_small,born_large,died_small,died_large,cat_small,cat_large,"
           "turnovers_small,turnovers_large,extinct_small,extinct_large,damage_algae,damage_small,"
           "damage_large,oxygen,min_oxygen,min_night,min_last_day,low_days,mean_algae,mean_small,"
           "mean_large,mean_oxygen,fix_day,respire_day,recycle_day,total_fix,total_respire,"
           "exchange,error_c,error_n,error_p,error_o2,recovery_algae,recovery_small,recovery_large\n";
    // Post-scan diagnostic to isolate the imposed UV response at unchanged solar PAR.
    if (refine) run(out, "solar_shield", source[0], 64);
    for (std::string_view name : cases) {
        const auto& l = source[name == "solar" ? 0 : name == "miller" ? 2 : 1];
        if (!refine) {
            for (int nsteps : {4,8}) run(out, name, l, nsteps);
        } else if (name == "near" || name == "shock" || name == "solar" || name == "miller" ||
                   name == "steady" || name == "single" || name == "no_exchange") {
            for (int nsteps : {16,32,64}) run(out, name, l, nsteps);
        }
    }
}

inline void verify() {
    a::verify();
    n::verify();
    for (double k : {0., .5}) {
        const Water water(.25, k);
        const double halfSupply = Water(.125, k).response;
        const double impulse = (1/halfSupply - k*.125*4)/oxygenPerC;
        const double mid = water.end(4, 2 * impulse);
        check(std::abs(water.end(4, -water.available(4))) < 1e-12 &&
              std::abs(water.end(4, 0) - (8 - 4*std::exp(-.25*k))) < 1e-12 &&
              std::abs(water.below(4,mid) - .125) < 1e-12,
              "exchange and threshold crossing");
    }
    check(std::abs(Water(.25,0).below(6,4)-.125) < 1e-12, "time below threshold");
    Patch patch;
    const auto old = patch.totals();
    patch.pulse();
    check(std::abs(patch.totals().organic-old.organic)<1e-12 && patch.algae < .11 &&
          patch.animals.carbon[0] < .011, "pulse transfer");
}
} // namespace persistence
