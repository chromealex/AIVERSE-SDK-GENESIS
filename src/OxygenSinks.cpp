#include "OxygenSinks.h"
#include "Genesis.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
// NIST-JANAF standard formation Gibbs energies at 298.15 K, mJ/mmol.
constexpr std::int64_t feO=-251429, fe2O3=-743523, water=-237141;
constexpr int stockLimit=1000000;

void validateStock(int n) {
    if (n<0 || n>stockLimit) throw std::invalid_argument("Expected geological stocks in 0..1000000 mmol");
}

void audit(const OxygenSinks& s,int captured) {
    validateStock(s.initialFerrousMmol);
    validateStock(s.initialReducedHydrogenMmol);
    validateStock(s.externalH2Mmol);
    validateStock(s.initialReducedHydrogenMmol+s.externalH2Mmol);
    const auto potential=sinkPotentialMilliJ(s);
    // Initial FeO already carries one oxygen atom per iron. Only additional
    // oxygen enters from Redox. The two hydrogen reservoirs are independent.
    if (captured<0 || captured>stockLimit*3/4 ||
        s.ferrousMmol+2*s.ferricMmol!=s.initialFerrousMmol ||
        s.reducedHydrogenMmol+s.waterMmol!=s.initialReducedHydrogenMmol+s.externalH2Mmol ||
        s.ferrousMmol+3*s.ferricMmol+s.waterMmol!=s.initialFerrousMmol+2*captured ||
        s.initialPotentialMilliJ!=s.initialFerrousMmol*feO ||
        s.initialPotentialMilliJ-potential!=s.dissipatedTotalMilliJ)
        throw std::logic_error("Unbalanced geological sinks");
}
} // namespace

std::int64_t sinkPotentialMilliJ(const OxygenSinks& s) {
    for (int n:{s.ferrousMmol,s.ferricMmol,s.reducedHydrogenMmol,s.waterMmol})
        validateStock(n);
    return feO*s.ferrousMmol+fe2O3*s.ferricMmol+water*s.waterMmol;
}

OxygenSinks startSinks(int ferrousMmol,int reducedHydrogenMmol) {
    OxygenSinks s{};
    s.ferrousMmol=s.initialFerrousMmol=ferrousMmol;
    s.reducedHydrogenMmol=s.initialReducedHydrogenMmol=reducedHydrogenMmol;
    s.initialPotentialMilliJ=sinkPotentialMilliJ(s);
    return s;
}

// GPU-TWIN: exempt — two scalar withdrawals from one offline reference box.
void advanceSinks(OxygenSinks& s,Redox& box,int ironRate,int hydrogenRate) {
    if (box.tick<1 || box.tick>maxGenerations || s.tick!=box.tick-1 ||
        box.oxygenPpm<0 || box.oxygenPpm>stockLimit ||
        ironRate<0 || ironRate>10000 || hydrogenRate<0 || hydrogenRate>10000)
        throw std::invalid_argument("Invalid sink tick, oxygen stock or rate");
    audit(s,box.geologicalOxygenMmol);
    auto next=s;
    // Simultaneous demands in O2 units, not metal or hydrogen units.
    const int iron=std::min(ironRate,s.ferrousMmol/4);
    const int hydrogen=std::min(hydrogenRate,s.reducedHydrogenMmol/2);
    const int total=iron+hydrogen;
    const int removed=std::min(box.oxygenPpm,total);
    // Alternate exact half-unit ties instead of preferring one reservoir forever.
    const int round=total ? (total-1+box.tick%2)/2 : 0;
    next.ironSinkMmol=total ? (removed*iron+round)/total : 0;
    next.hydrogenSinkMmol=removed-next.ironSinkMmol;
    next.ferrousMmol-=4*next.ironSinkMmol;
    next.ferricMmol+=2*next.ironSinkMmol;
    next.reducedHydrogenMmol-=2*next.hydrogenSinkMmol;
    next.waterMmol+=2*next.hydrogenSinkMmol;
    next.dissipatedMilliJ=sinkPotentialMilliJ(s)-sinkPotentialMilliJ(next);
    next.dissipatedTotalMilliJ+=next.dissipatedMilliJ;
    next.tick=box.tick;

    const int captured=box.geologicalOxygenMmol+removed;
    audit(next,captured);
    box.oxygenPpm-=removed;
    box.geologicalOxygenMmol=captured;
    s=next;
}

} // namespace aiverse::genesis
