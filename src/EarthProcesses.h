#pragma once
#include "MarineLedger.h"
#include "ChemicalWork.h"
#include "ProcessClock.h"
#include "SpatialChemistry.h"
#include "Redox.h"

namespace aiverse::genesis {

struct ProcessInputs {
    OceanInputs ocean{};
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
    Bands localLiquid{}, openingC{}, openingH2{}, remainingC{}, remainingH2{};
    Bands phMilli{}, freeC{}, fixedC{}, methaneC{}, workJ{}, capacity{}, valid{};
    DarkAllocation dark{};
    MarineLedger sea{};
};

inline void validateProcesses(const ProcessInputs& q) {
    validateOcean(q.ocean,q.sourceRegion);
    if (q.ocean.coldWork && !q.workLimitEnabled)
        throw std::invalid_argument("Cold work requires work limits");
    if (q.ocean.extendedAlkalinity && !q.carbonateEnabled)
        throw std::invalid_argument("Extended alkalinity requires carbonate chemistry");
    if (q.ocean.marine && !q.processes) throw std::invalid_argument("Marine chemistry requires processes");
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
                             int tick,bool locked,bool beforeLife,int abiotic=0,
                             const std::array<int,4>& transitioned={}) {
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
    const auto& o=q.ocean;
    auto& sea=a.sea;
    sea.regions=o.marine ? oceanRegions(o,a.source) : std::array<int,4>{a.source,0,0,0};
    sea.sources=int(std::count_if(sea.regions.begin(),sea.regions.end(),[](int r){return r>0;}));
    a.source=sea.regions[0];
    const int site=a.source-1;
    sea.airMmol=o.marine ? state.sea.airMmol : 0;
    if (sea.airMmol<0 || sea.airMmol>box.carbonDioxide) throw std::logic_error("Invalid air allocation");
    for (int k=0;k<64;++k)
        sea.activity[k]=o.marine && k>=32 ?
            waterActivity*marineWaterActivity(o.salinityMilli)/1000 : waterActivity;
    if (site>=0) {
        a.localWater=area[site] ? wet[site]/area[site]*sea.activity[site]/1000 : 0;
        a.sourceTemperature=temperature[site];
    }
    for (int k=0;k<64;++k)
        if (area[k]) a.localLiquid[k]=wet[k]/area[k]*sea.activity[k]/1000;
    a.openingC=redistribute(state.remainingC,box.carbonDioxide-sea.airMmol,area,q.resourceMixPermille,tick);
    a.remainingH2=a.openingH2=redistribute(state.remainingH2,box.hydrogen-reserve,area,q.resourceMixPermille,tick);
    const auto background=spatial_p_detail::split(1000000,area,tick);
    const auto methane=spatial_p_detail::split(box.methane,area,tick);
    const auto volume=spatial_p_detail::split(q.solutionVolumeL,area,tick);
    if (o.marine)
        exchangeCarbon(sea,a.openingC,wet,area,volume,background,temperature,climate.pressurePa,tick,
                       q.alkalinityMicroEqL,q.carbonateEnabled,o);
    a.remainingC=a.openingC;
    a.dark.reservedAir=sea.airMmol;
    if (totalWet) {
        const int concentrated=capacity*q.outletPermille/1000;
        a.capacity=spatial_p_detail::split(capacity-concentrated,wet,tick);
        for (int j=0;j<sea.sources;++j) {
            const int k=sea.regions[j]-1;
            const int quota=concentrated/sea.sources+((j+tick)%sea.sources<concentrated%sea.sources);
            if (wet[k]) a.capacity[k]+=quota;
        }
    }
    for (int k=0;k<64;++k) {
        const int activity=sea.activity[k];
        int localFixation=fixation;
        if (o.marine)
            for (int j=0;j<sea.sources;++j)
                if (sea.regions[j]==k+1 && !transitioned[j]) localFixation=abiotic;
        if (!wet[k] || !activity) {
            a.unresolvedMmol+=a.openingC[k];
            continue;
        }
        ++a.wetSites;
        int rateCarry=0, previous=-1;
        Carbonate aq{};
        for (int sub=1;sub<=q.chemistrySteps;++sub) {
            if (previous!=a.remainingC[k]) {
                previous=a.remainingC[k];
                aq=localCarbonate(previous,volume[k],q.alkalinityMicroEqL,temperature[k],
                                  o.marine && k>=32 ? o.salinityMilli : 0,q.carbonateEnabled,o.extendedAlkalinity,
                                  o.coldChemistry && k>=32,o.continuousCarbonate && k>=32);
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
                                        a.remainingH2[k],methane[k]+a.methaneC[k],activity,background[k],
                                        k>=32 && o.coldWork);
            if (!q.workLimitEnabled) {
                work.carbonJ=80;
                work.methaneJ=131;
            }
            if (sub==1 && site==k) a.sourceWork=work;
            // A cold speciation-only control must leave the shared fixation
            // remainder untouched when neither reaction can perform work.
            if (k>=32 && o.coldChemistry && temperature[k]<273150 &&
                !work.carbonJ && !work.methaneJ) break;
            // Rate bound on free C and a separate, finite throughput. The
            // substep cannot reuse previously spent hydrogen or capacity.
            const auto quantity=1LL*aq.co2Mmol*q.conversionPermille+rateCarry;
            const int divisor=1000*q.chemistrySteps;
            const int kinetic=int(quantity/divisor);
            rateCarry=int(quantity%divisor);
            const int budget=a.capacity[k]*sub/q.chemistrySteps-a.capacity[k]*(sub-1)/q.chemistrySteps;
            const int n=std::min({kinetic,budget,a.remainingH2[k]/2,aq.co2Mmol});
            if (!n) continue;
            const int proposed=n*localFixation+a.dark.carry;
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
    if (a.unavailableJ<0 || sea.airMmol+sum(a.remainingC)+a.dark.fixed+a.dark.reduced!=box.carbonDioxide ||
        sum(a.remainingH2)+reserve+2*a.dark.fixed+4*a.dark.reduced!=box.hydrogen ||
        sea.airMmol+a.unresolvedMmol+a.freeMmol+a.bicarbonateMmol+a.carbonateMmol!=box.carbonDioxide)
        throw std::logic_error("Regional chemistry did not close");
    state=a;
}

} // namespace aiverse::genesis
