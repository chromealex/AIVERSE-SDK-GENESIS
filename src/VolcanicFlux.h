#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

// Separate inventories, in mmol, for the evolving volcanic source.
// The host applies the two current transfers to the existing chemistry.
struct VolcanicFlux {
    int tick=0, co2Mmol=0, h2Mmol=0;
    int totalCO2Mmol=0, totalH2Mmol=0;
    int remainingCO2Mmol=0, remainingH2Mmol=0;
    int targetH2Permille=0, actualH2Permille=-1;
    int carryCO2=0, carryH2=0;
    int co2BudgetMmol=-1, h2BudgetMmol=-1;
    int earlyPermille=0, latePermille=0;
    bool operator==(const VolcanicFlux&) const = default;
};

namespace volcanic_detail {
inline constexpr int scale=512000000;

inline void check(int carbon,int hydrogen,int early,int late) {
    if (carbon<0 || carbon>100000 || hydrogen<0 || hydrogen>100000 ||
        early<0 || early>1000 || late<0 || late>1000)
        throw std::invalid_argument("Invalid volcanic gas inventories or composition");
}

inline int target(int tick,int early,int late) {
    return tick ? ((512-tick)*early+(tick-1)*late+255)/511 : early;
}

inline int fraction(int carbon,int hydrogen) {
    const int amount=carbon+hydrogen;
    return amount ? (1000*hydrogen+amount/2)/amount : -1;
}

inline void checkStock(int budget,int remaining,int total,int transfer,int carry) {
    if (remaining<0 || remaining>budget || total!=budget-remaining ||
        transfer<0 || transfer>total || carry<0 || carry>=scale || (!remaining && carry))
        throw std::invalid_argument("Volcanic reservoir imbalance");
}

inline int release(std::int64_t request,int& stock,int& total,int& carry) {
    request+=carry;
    const int amount=std::min(stock,int(request/scale));
    stock-=amount;
    total+=amount;
    carry=stock ? int(request%scale) : 0;
    return amount;
}
} // namespace volcanic_detail

inline VolcanicFlux startVolcanicFlux(int co2BudgetMmol,int h2BudgetMmol,
                                      int earlyPermille,int latePermille) {
    volcanic_detail::check(co2BudgetMmol,h2BudgetMmol,earlyPermille,latePermille);
    VolcanicFlux v{};
    v.co2BudgetMmol=v.remainingCO2Mmol=co2BudgetMmol;
    v.h2BudgetMmol=v.remainingH2Mmol=h2BudgetMmol;
    v.earlyPermille=v.targetH2Permille=earlyPermille;
    v.latePermille=latePermille;
    return v;
}

// GPU-TWIN: exempt — two scalar transfers for a single offline planetary box.
inline void advanceVolcanicFlux(VolcanicFlux& v,int tick,int volcanismPermille,
                                int co2BudgetMmol,int h2BudgetMmol,int earlyPermille,int latePermille) {
    namespace vf=volcanic_detail;
    vf::check(co2BudgetMmol,h2BudgetMmol,earlyPermille,latePermille);
    if (tick<1 || tick>512 || v.tick!=tick-1 || volcanismPermille<0 || volcanismPermille>1000)
        throw std::invalid_argument("Invalid volcanic flux tick or activity");
    auto next=v;
    if (tick==1) {
        next=startVolcanicFlux(co2BudgetMmol,h2BudgetMmol,earlyPermille,latePermille);
        if (v!=VolcanicFlux{} && v!=next)
            throw std::invalid_argument("Unexpected initial volcanic reservoirs");
    } else {
        if (v.co2BudgetMmol!=co2BudgetMmol || v.h2BudgetMmol!=h2BudgetMmol ||
            v.earlyPermille!=earlyPermille || v.latePermille!=latePermille)
            throw std::invalid_argument("Volcanic scenario changed during integration");
        vf::checkStock(co2BudgetMmol,v.remainingCO2Mmol,v.totalCO2Mmol,v.co2Mmol,v.carryCO2);
        vf::checkStock(h2BudgetMmol,v.remainingH2Mmol,v.totalH2Mmol,v.h2Mmol,v.carryH2);
        if (v.targetH2Permille!=vf::target(v.tick,earlyPermille,latePermille) ||
            v.actualH2Permille!=vf::fraction(v.co2Mmol,v.h2Mmol))
            throw std::invalid_argument("Inconsistent volcanic fractions");
    }
    next.tick=tick;
    next.targetH2Permille=vf::target(tick,earlyPermille,latePermille);
    // Maximum activity sustained for 512 steps requests one initial inventory.
    // A shortage of either gas never converts it to the other species.
    const auto request=std::int64_t(co2BudgetMmol+h2BudgetMmol)*volcanismPermille;
    next.co2Mmol=vf::release(request*(1000-next.targetH2Permille),
                             next.remainingCO2Mmol,next.totalCO2Mmol,next.carryCO2);
    next.h2Mmol=vf::release(request*next.targetH2Permille,
                            next.remainingH2Mmol,next.totalH2Mmol,next.carryH2);
    next.actualH2Permille=vf::fraction(next.co2Mmol,next.h2Mmol);
    v=next;
}

} // namespace aiverse::genesis
