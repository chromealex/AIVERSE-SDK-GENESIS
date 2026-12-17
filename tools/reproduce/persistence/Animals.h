// GPU-TWIN: exempt — optional offline reference calculation.
// Science S8. Independent local patch, stocks and fluxes in g C/m².
// See docs/persistence-animals.md for assumptions and interpretation.
#pragma once
#include "../production/Animals.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace persistence::animals {
using Pair=std::array<double,2>;
inline constexpr Pair wetG{10,100}, halfSaturation{.25,.35};
inline constexpr double carbonFraction=.1, habitatM2=10000;
struct State {
    Pair carbon{.10,.10},damage{},turnovers{},born{},died{},catabolized{};
    double algaeDamage=0;
    Pair meanDamage{}; // exposure over the current step, set by stress()
};
struct Flux {
    double consumedC=0,respiredC=0,detritusC=0,bornC=0,diedC=0;
};

namespace detail {
inline void duration(double dt) {
    if (!(dt>0 && dt<=1)) throw std::invalid_argument("animals: step must be in (0,1] day");
}

inline double maintenance(double wetMassG) {
    // S7 prescribes g O2 per animal per day. Here use g C/(g body C day).
    return ::production::animals::evaluate(0,0,0,wetMassG).respirationGO2day*
           (12./32)/(wetMassG*carbonFraction);
}
inline const Pair rate{maintenance(wetG[0]),maintenance(wetG[1])};

// Exact endpoint and step mean for D' = k(1-D) - repair D at fixed irradiance.
inline double exposure(double& damage,double k,double repair,double dt) {
    const double equilibrium=k/(k+repair), z=(k+repair)*dt;
    const double change=-std::expm1(-z);
    const double mean=equilibrium+(damage-equilibrium)*(change/z);
    damage+=(equilibrium-damage)*change;
    return std::clamp(mean,0.,1.);
}

inline void mortality(State& s,int i,double fraction,Flux& f) {
    const double stock=s.carbon[i];
    double loss=stock*fraction;
    // Local numerical extinction below one animal equivalent per hectare.
    // Send the whole residual to detritus exactly once. No colonization.
    if (stock-loss<wetG[i]*carbonFraction/habitatM2) loss=stock;
    s.carbon[i]-=loss;
    s.died[i]+=loss;
    f.diedC+=loss;
    f.detritusC+=loss;
}
} // namespace detail

// Call once before production and grazing. UVA and UVB are local, instantaneous
// W/m² in this piecewise constant light schedule. No biological dose weighting.
inline double stress(State& s,double dtDays,double uvaWm2,double uvbWm2) {
    detail::duration(dtDays);
    if (!(uvaWm2>=0 && uvbWm2>=0 && std::isfinite(uvaWm2+uvbWm2)))
        throw std::invalid_argument("animals: invalid UV");
    const double k=(uvaWm2+uvbWm2)/100;
    for (int i=0;i<2;++i)
        s.meanDamage[i]=s.carbon[i]>0 ?
            detail::exposure(s.damage[i],k*(i==0 ? .6 : .4),.5,dtDays) : 0;
    return 1-detail::exposure(s.algaeDamage,k,1,dtDays);
}

// Requested respiratory oxidation over one step, before sharing O2 with
// other pools. Multiply by 32/12 to obtain grams of O2.
inline double oxygenRequest(const State& s,double dtDays) {
    detail::duration(dtDays);
    return dtDays*(s.carbon[0]*detail::rate[0]+s.carbon[1]*detail::rate[1]);
}

inline Flux advance(State& s,double dtDays,double availableAlgaeC,double oxygenGC) {
    if (!(availableAlgaeC>=0 && oxygenGC>=0 &&
          std::isfinite(availableAlgaeC) && std::isfinite(oxygenGC)))
        throw std::invalid_argument("animals: invalid resources");
    const double request=oxygenRequest(s,dtDays);
    if (request==0) return {};
    const double supply=std::min(request,oxygenGC);
    const double oxygenFraction=supply/request;
    Pair respiration{},demand{};
    // Simultaneous claims on one pre-grazing algal pool. Limited oxygen
    // reduces feeding as well as oxidation. No first-mover advantage.
    for (int i=0;i<2;++i) {
        respiration[i]=s.carbon[i]*detail::rate[i]*dtDays*oxygenFraction;
        demand[i]=4*respiration[i]*(1-s.meanDamage[i])*
                  (availableAlgaeC/(availableAlgaeC+halfSaturation[i]));
    }
    const double total=demand[0]+demand[1];
    const double scale=total>availableAlgaeC ? availableAlgaeC/total : 1;
    Flux f;
    f.consumedC=std::min(availableAlgaeC,total);
    f.respiredC=supply;
    for (int i=0;i<2;++i) {
        const double parent=s.carbon[i];
        if (parent==0) continue;
        const double intake=demand[i]*scale;
        const double assimilated=intake*::production::animals::assimilation;
        const double surplus=assimilated-respiration[i];
        // Assimilated C funds maintenance first. A shortfall draws on
        // live tissue. This carbon is in respiredC, never in detritusC.
        const double births=std::max(0.,surplus);
        s.catabolized[i]+=std::max(0.,-surplus);
        s.carbon[i]+=surplus;
        s.turnovers[i]+=births/parent;
        s.born[i]+=births;
        f.bornC+=births;
        f.detritusC+=intake-assimilated;
        const double hazard=1./365+.002*s.meanDamage[i]+.2*(1-oxygenFraction);
        detail::mortality(s,i,-std::expm1(-hazard*dtDays),f);
    }
    return f;
}

// Only the animal part of a pulse. The caller separately moves killed algae.
inline Flux shock(State& s,double fraction=.9) {
    if (!(fraction>=0 && fraction<=1)) throw std::invalid_argument("animals: invalid pulse");
    Flux f;
    for (int i=0;i<2;++i) detail::mortality(s,i,fraction,f);
    return f;
}

inline void verify() {
    const auto check=[](bool ok) {
        if (!ok) throw std::runtime_error("animals: exposure or demographic budget");
    };
    const auto close=[](double a,double b) { return std::abs(a-b)<1e-11; };
    State full,half;
    const double light=stress(full,1,30,10);
    const double first=stress(half,.5,30,10),second=stress(half,.5,30,10);
    check(light>0 && light<1 && close(light,(first+second)/2) &&
          close(full.algaeDamage,half.algaeDamage) && close(full.damage[0],half.damage[0]));
    const double previous=full.damage[0];
    stress(full,1,0,0);
    check(close(full.damage[0],previous*std::exp(-.5)) && full.damage[0]>0);

    State fed,stressed=half;
    const auto growth=advance(fed,.25,1,1);
    const auto inhibited=advance(stressed,.25,1,1);
    check(growth.bornC>inhibited.bornC && fed.turnovers[0]>0 &&
          close(fed.born[0]+fed.born[1],growth.bornC));
    State hungry;
    const auto fasting=advance(hungry,.25,0,1);
    check(fasting.consumedC==0 && fasting.bornC==0 &&
          close(fasting.respiredC,hungry.catabolized[0]+hungry.catabolized[1]) &&
          close(fasting.detritusC,fasting.diedC));
    // Both can use the entire ration alone. Together they share one pool.
    State crowded;
    crowded.carbon={100,100};
    const auto shared=advance(crowded,.25,.01,1);
    check(close(shared.consumedC,.01) && close(200+shared.consumedC,
          crowded.carbon[0]+crowded.carbon[1]+shared.respiredC+shared.detritusC));
    for (int i=0;i<2;++i) {
        State alone;
        alone.carbon[i]=100;
        alone.carbon[1-i]=0;
        const auto solo=advance(alone,.25,.01,1);
        check(close(solo.consumedC,.01) && alone.catabolized[i]<crowded.catabolized[i]);
    }
    State depleted;
    const auto limited=advance(depleted,.25,1,0);
    check(limited.respiredC==0 && limited.consumedC==0 && limited.diedC>growth.diedC);

    State s;
    const auto pulse=shock(s);
    check(close(pulse.diedC,.18) && pulse.diedC==pulse.detritusC && s.carbon[0]>0);
    for (int step=0;step<4*365*4;++step) {
        stress(s,.25,0,0);
        const double start=s.carbon[0]+s.carbon[1],budget=oxygenRequest(s,.25);
        const auto f=advance(s,.25,1,budget);
        check(f.respiredC<=budget && close(start+f.consumedC,
              s.carbon[0]+s.carbon[1]+f.respiredC+f.detritusC));
    }
    check(s.carbon[0]>.10 && s.turnovers[0]>4);
    for (int i=0;i<2;++i) check(close(s.carbon[i],.1+s.born[i]-s.died[i]-s.catabolized[i]));
    s.carbon={.0002,0};
    const auto extinct=shock(s);
    check(extinct.detritusC==.0002 && oxygenRequest(s,.25)==0 &&
          advance(s,.25,1,1).consumedC==0 && shock(s).diedC==0);
}
} // namespace persistence::animals
