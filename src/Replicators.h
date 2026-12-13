#pragma once
#include "engine/core/Random.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace aiverse::genesis {

struct Replicators {
    int tick=0, boundMmol=0, releasedMmol=0, workSpentJ=0;
    int assembled=0, copied=0, exact=0, errors=0, decayed=0;
    int depth=0, maxDepth=0, firstAssembly=-1, firstCopy=-1, firstExact=-1;
    int noAssemblyStreak=0, longestNoAssemblyStreak=0;
    std::array<int,3> counts{}, classDepth{}, copiesByClass{};
    // Only the occupied prefix is live. A class maximum cannot stand in for
    // the ancestry of a randomly chosen parent of that class.
    struct Trace {
        int type=0, depth=0;
        bool operator==(const Trace&) const = default;
    };
    static constexpr int limit=128;
    std::array<Trace,limit> traces{};
    bool operator==(const Replicators&) const = default;
};

// The caller transfers the entire remaining stock exactly once. Preserve
// fluxes and historical observations through that transfer, including its tick.
inline void retireReplicators(Replicators& s) {
    s.boundMmol=s.depth=0;
    s.counts={};
    s.classDepth={};
    s.traces={};
}

namespace replicator_detail {
// GPU-TWIN: exempt — bounded, single offline lottery over at most 128
// abstract labels. It does not update Ecology, chemistry or spatial fields.
inline void generation(Replicators& s,int tick,int seed,int newCarbonMmol,int workJ,
                       int waterPermille,int assemblyPermille,int copyingPermille,
                       int fidelityPermille,int decayPermille,int selectionPermille,
                       int substep,int depthLimit) {
    if (tick<1 || tick>512 || s.tick!=(substep ? tick : tick-1) || seed<0 || workJ<0 || newCarbonMmol<0 ||
        newCarbonMmol>std::numeric_limits<int>::max()-Replicators::limit ||
        s.boundMmol<0 || s.boundMmol>Replicators::limit)
        throw std::invalid_argument("Invalid replicator budget or tick");
    for (int v:{waterPermille,assemblyPermille,copyingPermille,fidelityPermille,decayPermille,selectionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid replicator control");

    Replicators next{};
    next.tick=tick;
    next.firstAssembly=s.firstAssembly;
    next.firstCopy=s.firstCopy;
    next.firstExact=s.firstExact;
    auto keep=[&](Replicators::Trace unit) {
        next.traces[next.boundMmol++]=unit;
        ++next.counts[unit.type];
        next.classDepth[unit.type]=std::max(next.classDepth[unit.type],unit.depth);
        next.depth=std::max(next.depth,unit.depth);
    };

    // Independent streams by tick and purpose, distinct from other planetary draws.
    const int stream=0x50000+(tick+512*substep)*5;
    Random losses(seed,stream), attempts(seed,stream+1), assembly(seed,stream+2);
    Random lottery(seed,stream+3), inheritance(seed,stream+4);
    constexpr int limit=Replicators::limit;
    std::array<int,2*limit> candidates{};
    int n=0;
    for (int i=0;i<s.boundMmol;++i) {
        const auto parent=s.traces[i];
        if (parent.type<0 || parent.type>2 || parent.depth<0 || parent.depth>depthLimit)
            throw std::invalid_argument("Invalid replicator ancestry");
        // Fast, intermediate, persistent. At zero selection all classes
        // face identical odds. At decay 0 or 1000 the endpoints are exact.
        const int bias=(1-parent.type)*selectionPermille;
        const int risk=decayPermille+int(1LL*bias*decayPermille*(1000-decayPermille)/3000000);
        const int rate=700+3*bias/10;
        const int draw=int(attempts.below(1000000000));
        if (int(losses.below(1000))<risk) {
            ++next.decayed;
            continue;
        }
        keep(parent);
        if (draw<copyingPermille*waterPermille*rate) candidates[n++]=i;
    }

    // Potential spontaneous recruits have no parent. They enter the same
    // shuffled queue as copies and cannot themselves reproduce this generation.
    const int trials=std::min({newCarbonMmol,workJ/400,limit-next.boundMmol});
    for (int i=0;i<trials;++i)
        if (int(assembly.below(1000000))<waterPermille*assemblyPermille) candidates[n++]=-1;
    int freeCarbon=newCarbonMmol;
    while (n && freeCarbon && next.boundMmol<limit && workJ-next.workSpentJ>=300) {
        const int k=int(lottery.below(n));
        const int index=candidates[k];
        candidates[k]=candidates[--n];
        const int cost=index<0?400:300;
        if (workJ-next.workSpentJ<cost) continue;
        next.workSpentJ+=cost;
        --freeCarbon;
        if (index<0) {
            keep({int(assembly.below(3)),0});
            ++next.assembled;
            if (next.firstAssembly<0) next.firstAssembly=tick;
            continue;
        }
        const auto parent=s.traces[index];
        ++next.copied;
        ++next.copiesByClass[parent.type];
        if (next.firstCopy<0) next.firstCopy=tick;
        if (int(inheritance.below(1000))<fidelityPermille) {
            keep({parent.type,parent.depth+1});
            ++next.exact;
            if (next.firstExact<0) next.firstExact=tick;
        } else {
            keep({(parent.type+1+int(inheritance.below(2)))%3,0});
            ++next.errors;
        }
    }
    next.releasedMmol=freeCarbon+next.decayed;
    next.maxDepth=std::max(s.maxDepth,next.depth);
    next.noAssemblyStreak=!assemblyPermille && next.exact ? s.noAssemblyStreak+1 : 0;
    next.longestNoAssemblyStreak=std::max(s.longestNoAssemblyStreak,next.noAssemblyStreak);
    s=next;
}

} // namespace replicator_detail

inline void advanceReplicators(Replicators& s,int tick,int seed,int newCarbonMmol,int workJ,
                               int waterPermille,int assemblyPermille,int copyingPermille,
                               int fidelityPermille,int decayPermille,int selectionPermille=1000) {
    replicator_detail::generation(s,tick,seed,newCarbonMmol,workJ,waterPermille,assemblyPermille,
                                  copyingPermille,fidelityPermille,decayPermille,selectionPermille,0,
                                  tick>0 ? tick-1 : 0);
}

} // namespace aiverse::genesis
