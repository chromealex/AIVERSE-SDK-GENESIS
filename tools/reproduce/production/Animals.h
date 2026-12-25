// GPU-TWIN: exempt — optional offline reference calculation.
// Science S7. One independent 1 m² patch, 1 m³ of water, local daily means.
// Assumptions and units in docs/production-animals.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace production::animals {
inline constexpr double days=365, turnoverDays=10, assimilation=.5;
inline constexpr double initialGO2m2=8, reserveGO2m2=5;

struct Result {
    double foodGCm2; // ten-day equivalent, not an additional source of food
    double rationGCday, respirationGO2day; // one resting animal per day
    double foodLimitM2, oxygenLimitM2, densityM2; // individuals per square metre
    double consumedGCm2Day, oxygenUsedGO2m2Day; // all animals
    double balanceGO2m2Day; // signed net flux before one-way venting
    double endGO2m2, deficitGO2m2; // inventory and shortfall against reserve
    double backgroundGO2m2Day, ventedGO2m2;
};

inline Result evaluate(double availableGCm2Day,double sustainableGCm2,double oxygenGO2m2Day,
                       double massG=10,double backgroundGO2m2Day=0) {
    if (!(availableGCm2Day>=0 && sustainableGCm2>=0 && massG>0 && backgroundGO2m2Day>=0) ||
        !std::isfinite(availableGCm2Day) || !std::isfinite(sustainableGCm2) ||
        !std::isfinite(oxygenGO2m2Day) || !std::isfinite(massG) || !std::isfinite(backgroundGO2m2Day))
        throw std::invalid_argument("animals: invalid production, mass or oxygen flux");

    // The upstream reserve already covers replacement. Both quantities
    // represent the same carbon in different units. Never sum them.
    const double food=std::min(availableGCm2Day*turnoverDays,sustainableGCm2);
    // Clarke & Johnston (1999), pooled resting uptake in mmol O2/h,
    // wet mass in g. Oxidation of one mole of C requires one mole of O2.
    const double respiration=std::exp(.80*std::log(massG)-5.43)*.032*24;
    const double ration=respiration*(12./32)/assimilation;
    const double foodLimit=food/turnoverDays/ration;

    // Signed oxygen from plants already includes autotrophic respiration.
    // Only the initial stock above the floor can subsidize this one year.
    const double net=oxygenGO2m2Day-backgroundGO2m2Day;
    const double oxygenBudget=net+(initialGO2m2-reserveGO2m2)/days;
    const double oxygenLimit=std::max(0.,oxygenBudget)/respiration;
    const double density=std::min(foodLimit,oxygenLimit);
    const double consumed=density*ration;
    const double oxygenUsed=density*respiration;
    const double balance=net-oxygenUsed;
    // At a binding O2 limit the endpoint is exactly the reserve. Avoid
    // reporting a rounding residual as a deficit. An exhausted patch
    // records even the demand that could not be paid after reaching zero.
    const double raw=oxygenLimit<=foodLimit && oxygenBudget>=0 ? reserveGO2m2
                                                               : initialGO2m2+days*balance;
    return {food,ration,respiration,foodLimit,oxygenLimit,density,consumed,oxygenUsed,balance,
            std::clamp(raw,0.,initialGO2m2),std::max(0.,reserveGO2m2-raw),
            backgroundGO2m2Day,std::max(0.,raw-initialGO2m2)};
}

inline void verify() {
    const auto check=[](bool ok) {
        if (!ok) throw std::runtime_error("animals: maintenance budget");
    };
    const auto close=[](double a,double b) { return std::abs(a-b)<1e-11; };
    // Synthetic NPP 0.15 g C/m²/d and 0.10 replacement. A single
    // change of background demand switches the active constraint.
    const auto fed=evaluate(.05,1.5,.4);
    const auto limited=evaluate(.05,1.5,.4,10,.37);
    check(close(fed.respirationGO2day,.021239397029792) && close(fed.foodGCm2,.5) &&
          close(fed.consumedGCm2Day,.05) && fed.densityM2==fed.foodLimitM2 &&
          fed.ventedGO2m2>0 && fed.endGO2m2==initialGO2m2);
    check(limited.densityM2>0 && limited.densityM2<fed.densityM2 &&
          limited.oxygenLimitM2==limited.densityM2 && limited.endGO2m2==reserveGO2m2 &&
          limited.deficitGO2m2==0 && limited.ventedGO2m2==0 &&
          close(limited.oxygenUsedGO2m2Day,.03+3./365));
    const auto dark=evaluate(0,0,-.32);
    check(dark.densityM2==0 && dark.oxygenLimitM2==0 && dark.endGO2m2==0 &&
          close(dark.deficitGO2m2,.32*365-3));
    check(evaluate(0,1,.4).densityM2==0 && evaluate(.05,0,.4).densityM2==0);
    for (double sink : {0.,.37}) {
        for (double npp : {-.12,0.,.10,.135,.15,1.8}) {
            const double production=std::max(0.,npp-.10), oxygen=npp*32/12;
            const auto animal=[&](double mass) {
                return evaluate(production,10*std::max(0.,npp),oxygen,mass,sink);
            };
            const auto small=animal(10),large=animal(100);
            check(close(large.densityM2*std::pow(10.,.8),small.densityM2) &&
                  close(large.oxygenUsedGO2m2Day,small.oxygenUsedGO2m2Day));
            for (const auto& a : {small,large}) {
                check(a.densityM2>=0 && a.densityM2<=a.oxygenLimitM2 && a.densityM2<=a.foodLimitM2 &&
                      a.consumedGCm2Day<=production+1e-12 &&
                      close(a.consumedGCm2Day*.5,a.oxygenUsedGO2m2Day*12/32) &&
                      close(a.balanceGO2m2Day,oxygen-sink-a.oxygenUsedGO2m2Day));
                const double unpaid=std::max(0.,a.deficitGO2m2-reserveGO2m2);
                check(close(initialGO2m2+days*a.balanceGO2m2Day+unpaid,a.endGO2m2+a.ventedGO2m2) &&
                      (a.densityM2==0 || (a.endGO2m2>=reserveGO2m2 && a.deficitGO2m2==0)));
            }
        }
    }
}

} // namespace production::animals
