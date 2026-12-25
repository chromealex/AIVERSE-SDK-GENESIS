// GPU-TWIN: exempt — optional offline reference calculation.
// Science S9. Stocks and per-step fluxes in g C/m², two equal-area patches.
// See docs/feedback-web.md for parameters and interpretation.
#pragma once
#include "Traits.h"
#include "../persistence/Animals.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace feedback::web {
namespace base=::persistence::animals;
using State=base::State;
using Pair=base::Pair;
using Genes=std::array<traits::State,2>;
using Traits=std::array<traits::Phenotype,2>;
struct Flux {
    double algaeC=0,detritusC=0; // subtract once from each food pool
    double respiredC=0,wasteC=0; // add once to dissolved and detritus pools
    double rewardC=0,enzymeC=0;  // reducers receive reward minus enzyme cost
    double bornC=0,diedC=0;      // diagnostics, already transferred
    std::array<traits::Selection,2> gain{};
};
struct Migration {
    Pair toRight{},toLeft{};       // actual carbon crossing in each direction
    Pair flowRight{},flowLeft{};   // genetic contributions after assortment
};

namespace detail {
inline double thermal(double deltaK) {
    if (!(deltaK>=-10 && deltaK<=15)) throw std::invalid_argument("web: temperature anomaly");
    return std::pow(1.83,deltaK/10);
}

inline double emigrants(double donor,double recipient,double mobility,int i) {
    const double threshold=base::wetG[i]*base::carbonFraction/base::habitatM2;
    const double amount=donor*(.02+.08*mobility);
    // No fractional recolonization below one animal equivalent per hectare.
    // Failed departures leave all biomass and ancestry with the donor.
    return donor-amount<threshold || (recipient==0 && amount<threshold) ? 0 : amount;
}
} // namespace detail

// One simultaneous exchange per model year. Keep local demographic counters
// in place. Migrating bodies carry their damage and their lineage identity.
inline Migration migrate(State& left,State& right,Genes& a,Genes& b,
                         bool enabled,bool assortment=true) {
    Migration m;
    if (!enabled) return m;
    for (int i=0;i<2;++i) {
        const auto oldA=a[i],oldB=b[i];
        const double l=left.carbon[i],r=right.carbon[i];
        const double lr=detail::emigrants(l,r,traits::mean(oldA).moveBase,i);
        const double rl=detail::emigrants(r,l,traits::mean(oldB).moveBase,i);
        m.toRight[i]=lr;
        m.toLeft[i]=rl;
        const double dl=left.damage[i],dr=right.damage[i];
        left.carbon[i]=l-lr+rl;
        right.carbon[i]=r-rl+lr;
        if (lr>0) {
            right.damage[i]=((r-rl)*dr+lr*dl)/right.carbon[i];
            m.flowRight[i]=traits::mix(oldA,b[i],r-rl,lr,assortment);
        }
        if (rl>0) {
            left.damage[i]=((l-lr)*dl+rl*dr)/left.carbon[i];
            m.flowLeft[i]=traits::mix(oldB,a[i],l-lr,rl,assortment);
        }
    }
    return m;
}

// Trait buffers act on mortality. The respiratory request is independent
// of their values. As in S8, the caller grants a share of the oxygen budget.
inline double oxygenRequest(const State& s,double dtDays,const Traits&,double deltaK) {
    return base::oxygenRequest(s,dtDays)*detail::thermal(deltaK);
}

inline Flux advance(State& s,double dtDays,double algaeC,double detritusC,double reducersC,
                    double oxygenGC,const Traits& t,double deltaK,bool versatile,bool symbiosis) {
    for (double pool : {algaeC,detritusC,reducersC,oxygenGC})
        if (!(pool>=0 && std::isfinite(pool))) throw std::invalid_argument("web: invalid pool");
    const double request=oxygenRequest(s,dtDays,t,deltaK);
    Flux f;
    if (request==0) return f;
    f.respiredC=std::min(request,oxygenGC);
    const double q=f.respiredC/request;
    const double heat=std::clamp(deltaK/10,0.,1.);

    // Per-lineage intake at each pure feeding strategy, followed by
    // proportional rationing of simultaneous claims on the two resources.
    Pair diet{},algae{},detritus{},basal{};
    double green=0,brown=0;
    for (int i=0;i<2;++i) {
        basal[i]=s.carbon[i]*base::detail::rate[i];
        const double capacity=4*dtDays*basal[i]*q*(1-s.meanDamage[i]);
        algae[i]=capacity*(algaeC/(algaeC+base::halfSaturation[i]));
        detritus[i]=capacity*(detritusC/(detritusC+.2));
        diet[i]=versatile ? t[i].diet : 0;
        green+=(1-diet[i])*algae[i];
        brown+=diet[i]*detritus[i];
    }
    const double greenShare=green>algaeC ? algaeC/green : 1;
    const double brownShare=brown>detritusC ? detritusC/brown : 1;
    f.algaeC=std::min(green,algaeC);
    f.detritusC=std::min(brown,detritusC);

    // Microbial service can only be paid from existing reducer tissue.
    // Reduce service and reward together if enzyme biomass is limiting.
    const double effort=t[0].contribution*diet[0]*detritus[0]+t[1].contribution*diet[1]*detritus[1];
    double service=symbiosis ? reducersC/(reducersC+.02) : 0;
    const double cost=.05*service*effort*brownShare;
    if (cost>reducersC) service*=reducersC/cost;
    f.enzymeC=std::min(cost,reducersC);
    f.rewardC=2*f.enzymeC;
    f.wasteC=f.enzymeC;

    base::Flux loss;
    for (int i=0;i<2;++i) {
        const double parent=s.carbon[i];
        if (parent==0) continue;
        const auto& g=t[i];
        const double b=g.contribution*service;
        const double a=(1-diet[i])*algae[i]*greenShare;
        const double d=diet[i]*detritus[i]*brownShare;
        // The extra 0.30 b yield comes from the same ingested detritus.
        // Transfer 0.10 b to reducers and retain 0.20 b in the animal.
        f.wasteC+=.5*a+(.8-.3*b)*d;
        const double respiration=f.respiredC*basal[i]/(basal[0]+basal[1]);
        const double surplus=.5*a+(.2+.2*b)*d-respiration;
        const double births=std::max(0.,surplus);
        s.catabolized[i]+=std::max(0.,-surplus);
        s.carbon[i]+=surplus;
        s.turnovers[i]+=births/parent;
        s.born[i]+=births;
        f.bornC+=births;

        // Local derivative of log fitness at fixed resource competition.
        // Do not directly reward a particular diet or historical outcome.
        auto& gain=f.gain[i];
        const double damage=s.meanDamage[i];
        gain.uv=(.001*damage-.0002)*dtDays;
        gain.heat=(.001*heat-.0002)*dtDays;
        gain.hypoxia=(.1*(1-q)-.0002)*dtDays;
        gain.moveBase=-.0001*dtDays;
        gain.diet=versatile ? ((.2+.2*b)*detritus[i]*brownShare-.5*algae[i]*greenShare)
                              /s.carbon[i] : 0;
        gain.contribution=.2*service*d/s.carbon[i];
        const double hazard=1./365+.002*damage+.002*heat+.2*(1-q);
        const double logSurvival=-dtDays*hazard+gain.uv*g.uv+gain.heat*g.heat+
                                 gain.hypoxia*g.hypoxia+gain.moveBase*g.moveBase;
        base::detail::mortality(s,i,-std::expm1(logSurvival),loss);
    }
    f.diedC=loss.diedC;
    f.wasteC+=loss.detritusC;
    return f;
}

inline void verify() {
    const auto check=[](bool pass) {
        if (!pass) throw std::runtime_error("web: transfer or trade-off");
    };
    const auto close=[](double a,double b) { return std::abs(a-b)<1e-12; };
    const auto stock=[](const State& s) { return s.carbon[0]+s.carbon[1]; };
    State l,r;
    Genes a{traits::founder(0),traits::founder(1)};
    Genes b{traits::founder(0,true),traits::founder(1,true)};
    l.damage={.4,.7};
    r.damage={.2,.1};
    // A local loss followed by the same exchange with the corridor closed
    // and open. A global loss has no external source of founders.
    r.carbon[0]=0;
    migrate(l,r,a,b,false);
    check(r.carbon[0]==0 && l.carbon[0]==.1);
    const auto transfer=migrate(l,r,a,b,true);
    check(transfer.toRight[0]>0 && transfer.toLeft[0]==0 && close(l.carbon[0]+r.carbon[0],.1) &&
          close(r.damage[0],.4) && close(l.carbon[1]+r.carbon[1],.2) &&
          close(l.damage[1]*l.carbon[1]+r.damage[1]*r.carbon[1],.08) &&
          close(transfer.flowRight[0],1) && close(traits::mean(a[0]).diet,traits::mean(b[0]).diet));
    l.carbon[0]=r.carbon[0]=0;
    l.carbon[1]=.001;
    r.carbon[1]=0;
    migrate(l,r,a,b,true);
    check(stock(r)==0 && stock(l)==.001);

    Traits t{};
    for (auto& g:t) {
        g.uv=g.heat=g.hypoxia=g.moveBase=.25;
        g.diet=g.contribution=.5;
    }
    const auto budget=[&](bool versatile,bool symbiosis,double reducers) {
        State s;
        const double before=stock(s),ask=oxygenRequest(s,.25,t,0);
        const auto f=advance(s,.25,1,1,reducers,ask,t,0,versatile,symbiosis);
        check(close(before+f.algaeC+f.detritusC+f.enzymeC,
                    stock(s)+f.wasteC+f.rewardC+f.respiredC) &&
              close(ask,f.respiredC) && f.enzymeC<=reducers &&
              close(before+f.bornC-f.diedC-s.catabolized[0]-s.catabolized[1],stock(s)));
        return f;
    };
    const auto both=budget(true,true,.02),off=budget(true,false,.02);
    const auto absent=budget(true,true,0),narrow=budget(false,true,.02);
    check(both.rewardC>both.enzymeC && both.enzymeC>0 && both.bornC>off.bornC &&
          off.rewardC==0 && absent.rewardC==0 && close(absent.wasteC,off.wasteC) &&
          narrow.detritusC==0 && narrow.rewardC==0 && narrow.gain[0].diet==0 &&
          both.gain[0].contribution>0 && off.gain[0].contribution==0);
    // Independent finite difference of log growth for both network
    // traits. Keep the communal resources above the rationing threshold.
    const auto trial=[&](double diet,double contribution) {
        State v;
        auto sample=t;
        sample[0].diet=diet;
        sample[0].contribution=contribution;
        advance(v,.25,1,1,.02,1,sample,0,true,true);
        return std::log(v.carbon[0]/.1);
    };
    constexpr double eps=1e-5;
    check(std::abs((trial(.5+eps,.5)-trial(.5-eps,.5))/(2*eps)-both.gain[0].diet)<1e-9 &&
          std::abs((trial(.5,.5+eps)-trial(.5,.5-eps))/(2*eps)-both.gain[0].contribution)<1e-9);
    State s;
    check(close(oxygenRequest(s,.25,t,10),1.83*oxygenRequest(s,.25,t,0)));
    const auto starvation=advance(s,.25,0,1,.02,0,t,8,true,true);
    check(starvation.respiredC==0 && starvation.detritusC==0 && starvation.diedC>0 &&
          starvation.gain[0].hypoxia>0 && starvation.gain[0].heat>0);
}
} // namespace feedback::web
