#pragma once
#include "ElementCycle.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

// Labels within one ElementCycle mobile stock, in mmol of N or S atoms.
struct NutrientPool {
    int mineralMmol=0, boundMmol=0, detritusMmol=0, depositedMmol=0;
    int settledMmol=0, releasedMmol=0, uptakeMmol=0, turnoverMmol=0, recycledMmol=0;
    int availablePermille=0, uptakeCarry=0, recyclingCarry=0;
    bool operator==(const NutrientPool&) const = default;
};

struct NutrientCycles {
    int tick=0, waterPermille=0, oxygenPpm=0, livingCMmol=0, limitationPermille=0;
    NutrientPool nitrogen{}, sulfur{};
    bool operator==(const NutrientCycles&) const = default;
};

namespace nutrient_detail {
inline constexpr int nitrogen=6,sulfur=15;
static_assert(periodicTable[nitrogen].symbol=="N" && periodicTable[sulfur].symbol=="S");

inline void checkStock(const ElementCycle& m,int i) {
    if (m.mobile[i]<0 || m.mobile[i]>10000000 || m.deposited[i]<0 ||
        m.deposited[i]>10000000-m.mobile[i] || m.settled[i]<0 ||
        m.settled[i]>m.deposited[i] || m.released[i]<0 || m.released[i]>m.mobile[i])
        throw std::invalid_argument("Invalid nutrient transport ledger");
}

inline void availability(NutrientCycles& n) {
    n.nitrogen.availablePermille=std::min(1000,n.nitrogen.mineralMmol/100);
    n.sulfur.availablePermille=std::min(1000,n.sulfur.mineralMmol);
    n.limitationPermille=std::min(n.nitrogen.availablePermille,n.sulfur.availablePermille);
}

// GPU-TWIN: exempt — relabel a single offline geochemical stock.
inline void update(NutrientPool& p,const ElementCycle& m,int i,int carbonPerAtom,
                   const NutrientCycles& n,int recycling) {
    checkStock(m,i);
    const int settled=m.settled[i], released=m.released[i];
    if (p.mineralMmol<0 || p.boundMmol<0 || p.detritusMmol<0 || p.depositedMmol<0 ||
        std::int64_t(p.mineralMmol)+p.boundMmol+p.detritusMmol!=m.mobile[i]+settled-released ||
        p.depositedMmol!=m.deposited[i]-settled+released ||
        p.uptakeCarry<0 || p.uptakeCarry>=1000 ||
        p.recyclingCarry<0 || p.recyclingCarry>=1000000000)
        throw std::invalid_argument("Inconsistent opening nutrient labels");

    // ElementCycle already made the physical transfer. Match its debits
    // against opening labels before crediting the separate mineral release.
    p.settledMmol=settled;
    p.releasedMmol=released;
    p.depositedMmol=m.deposited[i];
    const int mineralLoss=std::min(settled,p.mineralMmol);
    const int detritusLoss=std::min(settled-mineralLoss,p.detritusMmol);
    p.mineralMmol+=released-mineralLoss;
    p.detritusMmol-=detritusLoss;
    p.boundMmol-=settled-mineralLoss-detritusLoss;

    // A nonzero anaerobic floor allows some recycling before oxygenation.
    const int oxygen=1000*n.oxygenPpm/(n.oxygenPpm+10000);
    const int rate=100+400*oxygen/1000;
    const auto request=std::int64_t(p.detritusMmol)*n.waterPermille*rate*recycling+p.recyclingCarry;
    p.recycledMmol=int(request/1000000000);
    p.detritusMmol-=p.recycledMmol;
    p.recyclingCarry=p.detritusMmol ? int(request%1000000000) : 0;

    // Demand comes from the previous living carbon stock, not current births.
    // Replace at least 5% (rounded down), or return all surplus after losses.
    const int target=(n.livingCMmol+carbonPerAtom-1)/carbonPerAtom;
    p.turnoverMmol=std::max(p.boundMmol/20,p.boundMmol-target);
    p.boundMmol-=p.turnoverMmol;
    p.detritusMmol+=p.turnoverMmol;
    const int vacancy=std::min(p.mineralMmol,target-p.boundMmol);
    const auto uptake=std::int64_t(vacancy)*n.waterPermille+p.uptakeCarry;
    p.uptakeMmol=int(uptake/1000);
    p.uptakeCarry=p.uptakeMmol<vacancy ? int(uptake%1000) : 0;
    p.boundMmol+=p.uptakeMmol;
    // The returned material becomes available after uptake.
    p.mineralMmol+=p.recycledMmol-p.uptakeMmol;
    if (p.mineralMmol+p.boundMmol+p.detritusMmol!=m.mobile[i])
        throw std::logic_error("Nutrient labels do not close");
}
} // namespace nutrient_detail

inline NutrientCycles startNutrientCycles(const ElementCycle& m) {
    if (m.tick) throw std::invalid_argument("Expected initial transport state");
    NutrientCycles n{};
    const auto init=[&](NutrientPool& p,int i) {
        nutrient_detail::checkStock(m,i);
        if (m.settled[i] || m.released[i]) throw std::invalid_argument("Unexpected initial transfer");
        p.mineralMmol=m.mobile[i];
        p.depositedMmol=m.deposited[i];
    };
    init(n.nitrogen,nutrient_detail::nitrogen);
    init(n.sulfur,nutrient_detail::sulfur);
    nutrient_detail::availability(n);
    return n;
}

// GPU-TWIN: exempt — two scalar balance updates for one offline planet.
inline void advanceNutrientCycles(NutrientCycles& n,const ElementCycle& m,int waterPermille,
                                  int oxygenPpm,int livingCMmol,int nutrientRecyclingPermille=500) {
    if (m.tick<1 || m.tick>512 || n.tick!=m.tick-1 || waterPermille<0 || waterPermille>1000 ||
        oxygenPpm<0 || oxygenPpm>1000000 || livingCMmol<0 || livingCMmol>3000000 ||
        nutrientRecyclingPermille<0 || nutrientRecyclingPermille>1000)
        throw std::invalid_argument("Invalid nutrient cycle tick or inputs");
    auto next=n;
    next.tick=m.tick;
    next.waterPermille=waterPermille;
    next.oxygenPpm=oxygenPpm;
    next.livingCMmol=livingCMmol;
    nutrient_detail::update(next.nitrogen,m,nutrient_detail::nitrogen,6,next,nutrientRecyclingPermille);
    nutrient_detail::update(next.sulfur,m,nutrient_detail::sulfur,100,next,nutrientRecyclingPermille);
    nutrient_detail::availability(next);
    n=next;
}
} // namespace aiverse::genesis
