#pragma once
#include "Replicators.h"
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace aiverse::genesis {

// GPU-TWIN: exempt — bounded scheduling and integer bookkeeping for one
// existing offline lottery. No independent population or chemistry update.
inline void advanceCopyClock(Replicators& r,int tick,int seed,int newCarbonMmol,int workJ,
                             int waterPermille,int assemblyPermille,int copyingPermille,
                             int fidelityPermille,int decayPermille,int selectionPermille,int copySteps) {
    constexpr int maxSteps=16;
    if (tick<1 || tick>512 || copySteps<1 || copySteps>maxSteps || newCarbonMmol<0 ||
        newCarbonMmol>std::numeric_limits<int>::max()-Replicators::limit || workJ<0)
        throw std::invalid_argument("Invalid generation clock or budget");

    // Prefix allocations carry unspent input forward. Released labels from
    // decay are already committed to detritus and never fund another draw.
    Replicators state=r;
    int spent=0, assembled=0, copied=0, exact=0, decayed=0;
    std::array<int,3> byClass{};
    for (int i=0;i<copySteps;++i) {
        const auto due=[&](int budget) { return int(std::int64_t(budget)*(i+1)/copySteps); };
        const int carbon=due(newCarbonMmol)-assembled-copied;
        const int energy=due(workJ)-spent;
        // A previous geological interval may have used a different frequency.
        replicator_detail::generation(state,tick,seed,carbon,energy,waterPermille,assemblyPermille,
                                      copyingPermille,fidelityPermille,decayPermille,selectionPermille,
                                      i,maxSteps*(tick-1)+i);
        spent+=state.workSpentJ;
        assembled+=state.assembled;
        copied+=state.copied;
        exact+=state.exact;
        decayed+=state.decayed;
        for (int j=0;j<3;++j) byClass[j]+=state.copiesByClass[j];
    }
    state.assembled=assembled;
    state.copied=copied;
    state.exact=exact;
    state.errors=copied-exact;
    state.copiesByClass=byClass;
    state.decayed=decayed;
    state.workSpentJ=spent;
    state.releasedMmol=newCarbonMmol-assembled-copied+decayed;
    state.noAssemblyStreak=!assemblyPermille && exact ? r.noAssemblyStreak+1 : 0;
    state.longestNoAssemblyStreak=std::max(r.longestNoAssemblyStreak,state.noAssemblyStreak);
    if (state.releasedMmol<0 || spent>workJ || state.boundMmol+state.releasedMmol!=r.boundMmol+newCarbonMmol)
        throw std::logic_error("Replicator substep budget imbalance");
    r=state;
}

} // namespace aiverse::genesis
