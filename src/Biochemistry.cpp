#include "Biochemistry.h"
#include "Genesis.h"
#include <algorithm>
#include <bit>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
namespace eco=lib::mechanics;
constexpr int region=1;

// Scenario weights only. No stoichiometric inference from these indices.
struct Strategy {
    int solvent;
    int carbon, nitrogen, phosphorus;
    int sensitivity, delay;
};
constexpr std::array<Strategy,4> strategies{{
    {0, 900, 750,1000,  70,36},
    {0, 800,1000, 850, 390,20},
    {1, 850,1000, 650, 310,30},
    {2,1000, 750, 700, 360,30}
}};

void validate(const BioInputs& x) {
    for (int v:{x.liquid[0],x.liquid[1],x.liquid[2],x.light,x.chemical,x.aerobic,
                x.carbon,x.nitrogen,x.phosphorus,x.stress,x.photoFactor,x.dryMortalityPermille,x.shadeMortalityPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid biochemical index");
    if (x.oxygenPpm<0 || x.oxygenPpm>1000000)
        throw std::invalid_argument("Invalid oxygen fraction");
}

int energy(const BioInputs& x,int i) {
    if (i==0) {
        // Aerobic energy can supplement light capture, never replace it.
        const int bonus=x.oxygenPpm ? x.aerobic : 0;
        return std::min(1000,x.light+x.light*bonus/5000);
    }
    if (i==1) return x.chemical;
    if (!x.alternatives) return 0;
    return i==2 ? (x.chemical*3+x.light)/4 : (x.chemical*4+x.light)/5;
}

int support(const BioInputs& x,int i) {
    const auto& s=strategies[i];
    const int limit=std::min({x.liquid[s.solvent],x.carbon*1000/s.carbon,
                              x.nitrogen*1000/s.nitrogen,x.phosphorus*1000/s.phosphorus});
    return limit*(1000-x.stress)/1000;
}

// Two inherited classes. Tolerance lowers the exposure penalty by 30%
// but carries a constitutive cost. Select from the current shares together.
int tolerantShare(int share,int penalty) {
    const int protectedWeight=share*(1000+penalty*3/10-40);
    const int total=protectedWeight+(1000-share)*1000;
    return (protectedWeight*1000+total/2)/total;
}
} // namespace

int bioCount(const Biochemistry& state,int i) {
    if (i<0 || i>=int(strategies.size())) throw std::invalid_argument("Invalid biochemical line");
    if (!state.regional) return int(eco::ecologyCount(state.ecology,region,i+1));
    int count=0;
    for (int k=1;k<=64;++k) count+=int(eco::ecologyCount(state.ecology,k,i+1));
    return count;
}

// GPU-TWIN: exempt — four scalar strategies in one offline region, with the
// existing AIVERSE ecology owner advancing the population counts.
void advanceBiochemistry(Biochemistry& state,const BioInputs& x,int tick) {
    validate(x);
    if (tick<1 || tick>maxGenerations ||
        tick!=(state.ecology.initialized ? state.ecology.lastTick+2 : 1))
        throw std::invalid_argument("Expected the next biochemistry tick");

    // Competition is evaluated from one snapshot, before any founding events.
    std::int64_t total=0;
    for (int i=0;i<int(strategies.size());++i) total+=bioCount(state,i);
    eco::EcologyDefs defs;
    defs.periodTicks=1;
    auto& local=defs.regions[region];
    local.id=region;
    for (int i=0;i<int(strategies.size());++i) {
        auto& line=state.lines[i];
        const auto& s=strategies[i];
        const int exposure=x.oxygenPpm*s.sensitivity/(x.oxygenPpm+50000);
        int capacity=int(support(x,i)*8000/(8000+total));
        if (i==0) capacity=capacity*x.photoFactor/1000;
        line.opportunity=capacity*energy(x,i)/1000;
        if (i==0) state.photoActivity=x.light ? capacity : 0;
        const bool present=bioCount(state,i)>0;
        if (line.bornAt<0) {
            const int net=line.opportunity-exposure-120;
            line.progress=net>0 ? std::min(1000,line.progress+net/s.delay)
                                : std::max(0,line.progress-40);
            if (line.progress==1000) {
                line.bornAt=tick;
                line.tolerance=100;
                state.ecology.populations[{region,i+1}]={80,0};
            }
        }
        line.toxicity=exposure*(1000-line.tolerance*3/10)/1000;
        auto& species=defs.species[i+1];
        species.id=i+1;
        species.growthMilli=70+line.opportunity*3/10;
        species.mortalityMilli=90+line.toxicity+line.tolerance*40/1000;
        // Short exposure is charged once to the opening water-based populations.
        if (present && !s.solvent) {
            const int shade=i==0 ? x.shadeMortalityPermille : 0;
            const int extra=1000-(1000-shade)*(1000-x.dryMortalityPermille)/1000;
            species.mortalityMilli+=(1000-species.mortalityMilli)*extra/1000;
        }
        local.capacity[i+1]=line.opportunity*3;
        if (bioCount(state,i)>0 && line.opportunity)
            line.tolerance=tolerantShare(line.tolerance,exposure);
    }

    Random unused; // No birth noise.
    const auto report=eco::stepEcology(defs,state.ecology,tick-1,{},unused);
    if (!report) throw std::logic_error("Invalid biochemistry ecology state");
    for (const auto& change:report->changes)
        if (change.before>0 && !change.after) state.lines[change.species-1].extinctAt=tick;
    // The energy ledger applies light separately. Respiration cannot produce O2.
    state.photoActivity=std::min(state.photoActivity,bioCount(state,0));
}

// GPU-TWIN: exempt — bounded definitions for the host Ecology owner in one
// offline scenario. Populations have a single owner, including migration.
void advanceRegionalLife(Biochemistry& state,const BioInputs& x,int tick,
                         const Habitats& sites,int migrationPermille,
                         int feedingPermille,int herbivorePermille,
                         int predatorPermille,int defensePermille,int founderLimit) {
    for (int v:{feedingPermille,herbivorePermille,predatorPermille,defensePermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid food web index");
    validate(x);
    if (tick<1 || tick>maxGenerations || tick!=(state.ecology.initialized ? state.ecology.lastTick+2 : 1)
        || sites.tick!=tick || migrationPermille<0 || migrationPermille>1000)
        throw std::invalid_argument("Invalid regional ecology step");
    for (int i=0;i<32;++i) if (sites.cells[i].mask!=~sites.cells[32+i].mask)
        throw std::invalid_argument("Inconsistent land and ocean masks");
    int areaSum=0;
    for (const auto& cell:sites.cells) {
        if (cell.area!=std::popcount(cell.mask) || cell.sunPermille<0 || cell.sunPermille>1000 ||
            cell.chemicalPermille< -1 || cell.chemicalPermille>1000 ||
            cell.phosphorusPermille< -1 || cell.phosphorusPermille>1000)
            throw std::invalid_argument("Invalid habitat area or sunlight");
        for (auto v:cell.liquid) if (v<0 || v>1000) throw std::invalid_argument("Invalid liquid index");
        areaSum+=cell.area;
    }
    if (areaSum!=2048) throw std::invalid_argument("Invalid planetary area");
    // Negative restores the ordinary recruitment rules. Zero blocks all
    // recruitment, positive allows one chemical population in a wet region.
    int bestRegion=0,bestCapacity=0;
    auto& local=state.local;
    local.introduced.fill(0);
    local.pathPairs=local.overCapacityPairs=local.eligiblePairs=local.grossMoved=0;
    local.moved=local.founded=local.lost=local.occupied=local.arrivals=0;
    state.regional=true;
    eco::EcologyDefs defs;
    defs.periodTicks=1;
    std::array<int,4> opportunity{},exposure{},opening{},productiveArea{};
    std::array<int,64> productivity{};
    for (int i=0;i<4;++i) {
        exposure[i]=x.oxygenPpm*strategies[i].sensitivity/(x.oxygenPpm+50000);
        opening[i]=bioCount(state,i);
    }
    eco::EcologyInput changes;
    for (int k=0;k<64;++k) {
        const auto& site=sites.cells[k];
        auto& def=defs.regions[k+1];
        def.id=k+1;
        auto env=x;
        env.liquid=site.liquid;
        if (site.chemicalPermille>=0) env.chemical=site.chemicalPermille;
        if (site.phosphorusPermille>=0) env.phosphorus=site.phosphorusPermille;
        env.light=env.light*site.sunPermille/1000;
        int n=0;
        for (int i=0;i<4;++i) n+=int(eco::ecologyCount(state.ecology,k+1,i+1));
        const int area=site.area;
        // Competition uses local population density relative to the planet.
        for (int i=0;i<4;++i) {
            auto& line=state.lines[i];
            if (!area && n) changes.harvests.push_back({k+1,i+1,n});
            const int divisor=8000*area+n*2048;
            int cap=area ? support(env,i)*8000*area/divisor : 0;
            if (i==0) cap=cap*x.photoFactor/1000;
            const int score=cap*energy(env,i)/1000;
            opportunity[i]+=score*area;
            if (score) productiveArea[i]+=area;
            def.capacity[i+1]=(score*3*area+1024)/2048;
            if (i==0 && env.light) productivity[k]=cap*area;
            auto& progress=local.progress[k][i];
            if (i==1 && site.founderQuota>=0) {
                if (site.founderQuota && site.liquid[0] && score>exposure[i]+120 &&
                    def.capacity[i+1]>0 && !eco::ecologyCount(state.ecology,k+1,i+1)) {
                    const int founders=std::min(site.founderQuota,int(def.capacity[i+1]));
                    state.ecology.populations[{k+1,i+1}]={founders,0};
                    local.introduced[k]=founders;
                    local.founded+=founders;
                    progress=1000;
                    if (line.bornAt<0) {
                        local.firstRegion=k+1;
                        line.bornAt=tick;
                        line.tolerance=100;
                    }
                }
                continue;
            }
            if (founderLimit>0 && i==1 && site.liquid[0] && score>exposure[i]+120 &&
                def.capacity[i+1]>bestCapacity) {
                bestRegion=k+1;
                bestCapacity=int(def.capacity[i+1]);
            }
            if (founderLimit<0 && progress<1000) {
                const int net=score-exposure[i]-120;
                progress=net>0 ? std::min(1000,progress+net/strategies[i].delay)
                               : std::max(0,progress-40);
                if (progress==1000 && !eco::ecologyCount(state.ecology,k+1,i+1)) {
                    const int founders=std::max(1,(80*area+1024)/2048);
                    state.ecology.populations[{k+1,i+1}]={founders,0};
                    local.founded+=founders;
                    if (line.bornAt<0) {
                        line.bornAt=tick;
                        line.tolerance=100;
                    }
                }
            }
        }
        // Only traverse overlapping columns of the same medium. No shortcuts
        // through a land bridge or an intervening dry band.
        for (int j:{k-1,k+1}) {
            if (j<0 || j>=64 || j/32!=k/32) continue;
            const auto& target=sites.cells[j];
            if ((site.mask & target.mask) && target.liquid[0] && site.liquid[0])
                def.neighbors.push_back(j+1);
        }
    }
    if (bestRegion) {
        const int founders=std::min(bestCapacity,founderLimit);
        state.ecology.populations[{bestRegion,2}]={founders,0};
        local.progress[bestRegion-1][1]=1000;
        local.firstRegion=bestRegion;
        local.founded=founders;
        state.lines[1].bornAt=tick;
        state.lines[1].tolerance=100;
    }
    for (int i=0;i<4;++i) {
        auto& line=state.lines[i];
        line.opportunity=opportunity[i]/2048;
        line.toxicity=exposure[i]*(1000-line.tolerance*3/10)/1000;
        auto& sp=defs.species[i+1];
        sp.id=i+1;
        sp.migrateMilli=i<2 ? migrationPermille : 0;
        // Small isolated refuges retain their intrinsic rate even if the
        // rest of the planet is uninhabitable. Local K still scales by area.
        const int intrinsic=opportunity[i]/std::max(1,productiveArea[i]);
        sp.growthMilli=70+intrinsic*3/10;
        sp.mortalityMilli=90+line.toxicity+line.tolerance*40/1000;
        if (opening[i] && i<2) {
            const int shade=i==0 ? x.shadeMortalityPermille : 0;
            const int extra=1000-(1000-shade)*(1000-x.dryMortalityPermille)/1000;
            sp.mortalityMilli+=(1000-sp.mortalityMilli)*extra/1000;
        }
        if (bioCount(state,i)>0 && line.opportunity)
            line.tolerance=tolerantShare(line.tolerance,exposure[i]);
    }
    // Feeding uses only last step's function and defense indices. Ecology
    // applies prey losses, growth and starvation to the same regional counts.
    if (feedingPermille) {
        std::array<int,64> wet{};
        for (int k=0;k<64;++k)
            if (sites.cells[k].area) wet[k]=sites.cells[k].liquid[0];
        prepareFoodWeb(state.web,defs,state.ecology,wet,tick,herbivorePermille,
                       predatorPermille,defensePermille,feedingPermille);
    }
    Random unused;
    const auto report=eco::stepEcology(defs,state.ecology,tick-1,changes,unused);
    if (!report) throw std::logic_error("Invalid regional ecology");
    if (feedingPermille) finishFoodWeb(state.web,*report,state.ecology);
    for (const auto& event:report->events)
        if (event.species<=4 && event.kind==eco::EcologyEventKind::Extinct && !sites.cells[event.region-1].area) ++local.lost;
    // The pinned Ecology report records net movement. Recover both directions
    // using the owner's ordered excess split, including same-tick forwarding.
    // Reconcile against every reported net flow before using any marker data.
    local.toNorth.fill(0);
    local.toSouth.fill(0);
    std::array<std::array<std::int64_t,64>,2> flows{};
    for (const auto& ch:report->changes) if (ch.species<=2 && ch.before) {
        const int k=int(ch.region)-1;
        const auto& def=defs.regions.at(ch.region);
        const auto excess=std::max<std::int64_t>(0,ch.before-def.capacity.at(ch.species));
        local.overCapacityPairs+=excess>0;
        if (def.neighbors.empty()) continue;
        ++local.pathPairs;
        local.eligiblePairs+=excess>0;
        auto& net=flows[ch.species-1];
        const auto available=ch.after-ch.migrated/1000+net[k];
        const auto leaving=std::min<std::int64_t>(available,excess*migrationPermille/1000);
        local.grossMoved+=int(leaving);
        const int each=int(leaving)/int(def.neighbors.size());
        int remainder=int(leaving)%int(def.neighbors.size());
        for (auto dest:def.neighbors) {
            const int amount=each+(remainder-->0 ? 1 : 0);
            if (ch.species==1)
                (dest<ch.region ? local.toNorth : local.toSouth)[k]=amount;
            net[k]-=amount;
            net[dest-1]+=amount;
        }
    }
    for (const auto& ch:report->changes)
        if (ch.species<=2 && flows[ch.species-1][ch.region-1]*1000!=ch.migrated)
            throw std::logic_error("Gross transfers disagree with Ecology");
    std::int64_t migration=0;
    for (const auto& change:report->changes) {
        if (change.species>4) continue; // RegionalLife describes the four basal guilds.
        migration+=change.migrated;
        if (change.migrated>0) local.moved+=int(change.migrated/1000);
        if (change.before && !change.after) ++local.lost;
        if (!change.before && change.after && change.migrated>0) ++local.arrivals;
        if (change.after) local.progress[change.region-1][change.species-1]=1000;
    }
    if (migration) throw std::logic_error("Regional migration imbalance");
    int photo=0;
    for (int k=0;k<64;++k) {
        int count=0;
        for (int i=0;i<4;++i) count+=int(eco::ecologyCount(state.ecology,k+1,i+1));
        if (count) ++local.occupied;
        photo+=std::min(productivity[k],int(eco::ecologyCount(state.ecology,k+1,1))*2048);
    }
    state.photoActivity=photo/2048;
    for (int i=0;i<4;++i) {
        auto& line=state.lines[i];
        if (bioCount(state,i)>0) line.extinctAt=-1;
        else if (opening[i] || line.bornAt==tick) line.extinctAt=tick;
    }
}
} // namespace aiverse::genesis
