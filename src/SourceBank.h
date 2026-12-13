#pragma once
#include "EarthProcesses.h"
#include "Biomass.h"
#include "Biochemistry.h"

namespace aiverse::genesis {

struct SourceBank {
    std::array<Replicators,4> history{};
    std::array<int,4> transitioned{},first{},transferred{},founderCarbon{},active{},input{},quota{};
    int clock=0;
};

// A read-only reduction for the existing timeline. Never use a combined
// depth, stock or streak for admission to an ecological population.
inline void summarizeSources(const SourceBank& bank,Replicators& out,int tick) {
    Replicators sum{};
    sum.tick=tick;
    auto earliest=[](int& t,int candidate) {
        if (candidate>=0 && (t<0 || candidate<t)) t=candidate;
    };
    for (const auto& r:bank.history) {
        sum.boundMmol+=r.boundMmol;
        sum.releasedMmol+=r.releasedMmol;
        sum.workSpentJ+=r.workSpentJ;
        sum.assembled+=r.assembled;
        sum.copied+=r.copied;
        sum.exact+=r.exact;
        sum.errors+=r.errors;
        sum.decayed+=r.decayed;
        sum.depth=std::max(sum.depth,r.depth);
        sum.maxDepth=std::max(sum.maxDepth,r.maxDepth);
        sum.noAssemblyStreak=std::max(sum.noAssemblyStreak,r.noAssemblyStreak);
        sum.longestNoAssemblyStreak=std::max(sum.longestNoAssemblyStreak,r.longestNoAssemblyStreak);
        earliest(sum.firstAssembly,r.firstAssembly);
        earliest(sum.firstCopy,r.firstCopy);
        earliest(sum.firstExact,r.firstExact);
        for (int j=0;j<3;++j) {
            sum.counts[j]+=r.counts[j];
            sum.copiesByClass[j]+=r.copiesByClass[j];
            sum.classDepth[j]=std::max(sum.classDepth[j],r.classDepth[j]);
        }
    }
    out=sum;
}

// GPU-TWIN: exempt — scheduling four independent offline histories and
// debiting existing regional allocations. Ecology owns every population.
template<class History,class Settings>
inline void advanceSources(History& h,const Settings& y,int tick) {
    auto& p=h.processes;
    auto& bank=h.sources;
    const auto& sea=p.sea;
    const int old=h.replicas.boundMmol;
    h.transferredMmol=h.founderCarbonMmol=h.assemblyActive=0;
    h.precursorInput=0;
    bool running=sea.sources==0;
    for (int j=0;j<4;++j) {
        auto& r=bank.history[j];
        const int region=sea.regions[j], k=region-1;
        const bool available=region && !bank.transitioned[j];
        running|=available;
        bank.transferred[j]=bank.founderCarbon[j]=0;
        bank.input[j]=available ? p.fixedC[k] : 0;
        bank.active[j]=available && y.assemblyPermille &&
            (r.firstAssembly<0 || tick-r.firstAssembly<y.assemblySteps);
        h.assemblyActive|=bank.active[j];
        h.precursorInput+=bank.input[j];
        const int water=available ? p.localLiquid[k] : 0;
        const int seed=region ? y.seed^(region*65537) : y.seed;
        advanceCopyClock(r,tick,seed,bank.input[j],available ? p.workJ[k] : 0,water,
                         bank.active[j] ? y.assemblyPermille : 0,y.copyingPermille,
                         y.fidelityPermille,y.decayPermille,y.selectionPermille,
                         available ? y.process.copySteps : 1);
        bank.quota[j]=available && y.transferToLife && y.assimilationPermille &&
            r.noAssemblyStreak>=4 && r.depth>=3 ? r.boundMmol/biomass_detail::quota : 0;
    }
    if (running) bank.clock+=y.process.copySteps;
    p.copyTicks=bank.clock;
    summarizeSources(bank,h.replicas,tick);
    if (h.precursorInput>p.dark.fixed ||
        h.replicas.boundMmol+h.replicas.releasedMmol!=old+h.precursorInput)
        throw std::logic_error("Independent sources exceeded their local stocks");
}

template<class History>
inline int transferSources(History& h,const Biochemistry& bio,int tick,int fixed,int dark,bool membranes) {
    const auto& sea=h.processes.sea;
    auto& bank=h.sources;
    for (int j=0;j<sea.sources;++j) {
        const int region=sea.regions[j];
        const int introduced=bio.local.introduced[region-1];
        if (!introduced || !lib::mechanics::ecologyCount(bio.ecology,region,2)) continue;
        auto& r=bank.history[j];
        if (bank.transitioned[j] || introduced>bank.quota[j]) throw std::logic_error("Invalid regional founders");
        bank.transitioned[j]=1;
        bank.first[j]=tick;
        bank.transferred[j]=r.boundMmol;
        const int survivors=std::min(int(lib::mechanics::ecologyCount(bio.ecology,region,2)),introduced);
        bank.founderCarbon[j]=biomass_detail::quota*survivors;
        h.transferredMmol+=bank.transferred[j];
        h.founderCarbonMmol+=bank.founderCarbon[j];
        if (h.firstPopulation<0) {
            h.firstPopulation=tick;
            h.foundingRegion=region;
            h.foundingDepth=r.depth;
            h.founderClasses=r.counts;
            if (membranes) h.membrane.sharesPpm=biomass_detail::split<3>(1000000,r.counts);
        }
        retireReplicators(r);
    }
    summarizeSources(bank,h.replicas,tick);
    h.biomass.livingMmol[1]+=h.founderCarbonMmol;
    return fixed+(dark-h.precursorInput)+h.replicas.releasedMmol+
           h.transferredMmol-h.founderCarbonMmol;
}
} // namespace aiverse::genesis
