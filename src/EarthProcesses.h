#pragma once
#include "Carbonate.h"
#include "ChemicalWork.h"
#include "ProcessClock.h"
#include "SpatialChemistry.h"
#include "Redox.h"

namespace aiverse::genesis {

struct ProcessInputs {
    int processes=0, chemistrySteps=4, copySteps=2, sourceRegion=0;
    int outletPermille=700, resourceMixPermille=500, conversionPermille=100;
    int solutionVolumeL=200000, alkalinityMicroEqL=1000;
    int carbonateEnabled=1, workLimitEnabled=1;
};

struct EarthProcesses {
    using Bands=std::array<int,64>;
    int tick=0, source=0, chemicalTicks=0, copyTicks=0;
    int usableJ=0, unavailableJ=0, wetSites=0, validSites=0;
    int freeMmol=0, bicarbonateMmol=0, carbonateMmol=0, unresolvedMmol=0;
    int localWater=0, sourceTemperature=0;
    Carbonate sourceSolution{};
    ChemicalWork sourceWork{};
    Bands openingC{}, openingH2{}, remainingC{}, remainingH2{};
    Bands phMilli{}, freeC{}, fixedC{}, methaneC{}, workJ{}, capacity{}, valid{};
    DarkAllocation dark{};
};

inline void validateProcesses(const ProcessInputs& q) {
    for (int v:{q.processes,q.carbonateEnabled,q.workLimitEnabled})
        if (v<0 || v>1) throw std::invalid_argument("Invalid processes switch");
    for (int v:{q.outletPermille,q.resourceMixPermille,q.conversionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid regional rate");
    if (q.sourceRegion<0 || q.sourceRegion>64 || q.chemistrySteps<1 || q.chemistrySteps>16 ||
        q.copySteps<1 || q.copySteps>16 || q.solutionVolumeL<1000 || q.solutionVolumeL>100000000 ||
        q.alkalinityMicroEqL<0 || q.alkalinityMicroEqL>10000)
        throw std::invalid_argument("Invalid processes region, clock or solution");
}

namespace process_detail {
using Bands=EarthProcesses::Bands;
inline int sum(const Bands& stock) {return std::accumulate(stock.begin(),stock.end(),0);}

// Reconcile external fluxes, weathering and global photosynthesis at the
// next opening. Displaced inventories return to the shared fraction.
inline Bands redistribute(const Bands& previous,int amount,const Bands& area,int mix,int tick) {
    auto keep=previous;
    for (int k=0;k<64;++k) if (!area[k]) keep[k]=0;
    const int retained=int(1LL*std::min(amount,sum(keep))*(1000-mix)/1000);
    auto result=spatial_p_detail::split(retained,keep,tick);
    const auto incoming=spatial_p_detail::split(amount-retained,area,tick);
    for (int k=0;k<64;++k) result[k]+=incoming[k];
    if (sum(result)!=amount) throw std::logic_error("Regional inventory mismatch");
    return result;
}
} // namespace process_detail

// GPU-TWIN: exempt — bounded offline bookkeeping for the fixed 64 reference
// compartments of one SDK experiment. No engine grid or concurrent solver.
inline void advanceProcesses(EarthProcesses& state,const ProcessInputs& q,const Redox& box,
                             const RegionalClimate& climate,const Continents& map,
                             int reserve,int waterActivity,int fixation,int capacity,
                             int tick,bool locked,bool beforeLife) {
    using namespace process_detail;
    validateProcesses(q);
    if (state.tick!=tick-1 || box.tick!=tick-1 || map.tick!=tick || climate.tick!=tick ||
        tick<1 || tick>512 || reserve<0 || reserve>box.hydrogen || capacity<0 || capacity>10000 ||
        waterActivity<0 || waterActivity>1000 || fixation<0 || fixation>1000)
        throw std::invalid_argument("Invalid regional chemistry step");
    EarthProcesses a{};
    a.tick=tick;
    a.chemicalTicks=state.chemicalTicks+q.chemistrySteps;
    a.copyTicks=state.copyTicks+(beforeLife?q.copySteps:0);
    a.dark.carry=box.fixationCarry;
    Bands area{},wet{},temperature{};
    for (int i=0;i<32;++i) {
        area[i]=std::popcount(map.rows[i]);
        area[i+32]=64-area[i];
        wet[i]=climate.landLiquidPermille[i]*area[i];
        wet[i+32]=climate.oceanLiquidPermille[i]*area[i+32];
        temperature[i]=climate.landMilliK[i];
        temperature[i+32]=climate.oceanMilliK[i];
    }
    const int totalWet=sum(wet);
    a.source=q.sourceRegion ? q.sourceRegion : locked ? state.source :
        totalWet ? int(std::max_element(wet.begin(),wet.end())-wet.begin())+1 : 0;
    const int site=a.source-1;
    if (site>=0) {
        a.localWater=area[site] ? wet[site]/area[site]*waterActivity/1000 : 0;
        a.sourceTemperature=temperature[site];
    }
    a.remainingC=a.openingC=redistribute(state.remainingC,box.carbonDioxide,area,q.resourceMixPermille,tick);
    a.remainingH2=a.openingH2=redistribute(state.remainingH2,box.hydrogen-reserve,area,q.resourceMixPermille,tick);
    const auto background=spatial_p_detail::split(1000000,area,tick);
    const auto methane=spatial_p_detail::split(box.methane,area,tick);
    const auto volume=spatial_p_detail::split(q.solutionVolumeL,area,tick);
    if (totalWet) {
        const int concentrated=capacity*q.outletPermille/1000;
        a.capacity=spatial_p_detail::split(capacity-concentrated,wet,tick);
        if (site>=0 && wet[site]) a.capacity[site]+=concentrated;
    }
    for (int k=0;k<64;++k) {
        if (!wet[k] || !waterActivity) {
            a.unresolvedMmol+=a.openingC[k];
            continue;
        }
        ++a.wetSites;
        int rateCarry=0, previous=-1;
        Carbonate aq{};
        for (int sub=1;sub<=q.chemistrySteps;++sub) {
            if (previous!=a.remainingC[k]) {
                previous=a.remainingC[k];
                if (!q.carbonateEnabled) {
                    aq.valid=1;
                    aq.co2Mmol=a.remainingC[k];
                } else if (volume[k]>=1000)
                    aq=carbonateState(previous,volume[k],q.alkalinityMicroEqL,temperature[k]);
            }
            if (sub==1) {
                if (site==k) a.sourceSolution=aq;
                a.valid[k]=aq.valid;
                a.validSites+=aq.valid;
                a.phMilli[k]=aq.phMilli;
                a.freeC[k]=aq.co2Mmol;
                a.freeMmol+=aq.co2Mmol;
                a.bicarbonateMmol+=aq.bicarbonateMmol;
                a.carbonateMmol+=aq.carbonateMmol;
                if (!aq.valid) a.unresolvedMmol+=a.openingC[k];
            }
            if (!aq.valid || !aq.co2Mmol || !a.capacity[k]) break;
            auto work=chemicalWorkLimit(temperature[k],climate.pressurePa,aq.co2Mmol,
                                        a.remainingH2[k],methane[k]+a.methaneC[k],waterActivity,background[k]);
            if (!q.workLimitEnabled) {
                work.carbonJ=80;
                work.methaneJ=131;
            }
            if (sub==1 && site==k) a.sourceWork=work;
            // Rate bound on free C and a separate, finite throughput. The
            // substep cannot reuse previously spent hydrogen or capacity.
            const auto quantity=1LL*aq.co2Mmol*q.conversionPermille+rateCarry;
            const int divisor=1000*q.chemistrySteps;
            const int kinetic=int(quantity/divisor);
            rateCarry=int(quantity%divisor);
            const int budget=a.capacity[k]*sub/q.chemistrySteps-a.capacity[k]*(sub-1)/q.chemistrySteps;
            const int n=std::min({kinetic,budget,a.remainingH2[k]/2,aq.co2Mmol});
            if (!n) continue;
            const int proposed=n*fixation+a.dark.carry;
            const int fixed=work.carbonJ ? proposed/1000 : 0;
            a.dark.carry=proposed%1000;
            const int reduced=work.methaneJ ? std::min(n-proposed/1000,(a.remainingH2[k]-2*fixed)/4) : 0;
            const int useful=fixed*work.carbonJ+reduced*work.methaneJ;
            a.workJ[k]+=useful;
            a.usableJ+=useful;
            a.remainingC[k]-=fixed+reduced;
            a.remainingH2[k]-=2*fixed+4*reduced;
            a.fixedC[k]+=fixed;
            a.methaneC[k]+=reduced;
            a.dark.fixed+=fixed;
            a.dark.reduced+=reduced;
        }
    }
    a.unavailableJ=80*a.dark.fixed+131*a.dark.reduced-a.usableJ;
    if (a.unavailableJ<0 || sum(a.remainingC)+a.dark.fixed+a.dark.reduced!=box.carbonDioxide ||
        sum(a.remainingH2)+reserve+2*a.dark.fixed+4*a.dark.reduced!=box.hydrogen ||
        a.unresolvedMmol+a.freeMmol+a.bicarbonateMmol+a.carbonateMmol!=box.carbonDioxide)
        throw std::logic_error("Regional chemistry did not close");
    state=a;
}

} // namespace aiverse::genesis
