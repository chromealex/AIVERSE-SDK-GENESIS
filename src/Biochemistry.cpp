#include "Biochemistry.h"
#include "Genesis.h"
#include <algorithm>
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
    return int(eco::ecologyCount(state.ecology,region,i+1));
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
} // namespace aiverse::genesis
