#include "Emergence.h"
#include "Alternatives.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }
constexpr int persistence=6;
bool fraction(Real value) { return value>=Real{} && value<=one; }

bool advanceSite(EmergenceSite& site,Real input,Real stress,int tick,Real threshold) {
    if (site.bornAt>=0) return false;
    if (site.stage<0 || site.stage>2 || site.sustained<0 || site.sustained>=persistence ||
        !fraction(site.resource) || !fraction(site.energy) || !fraction(site.progress) ||
        fxAbs(site.resource+site.progress-one)>Real::fromRatio(1,100000))
        throw std::invalid_argument("Invalid pre-life state");
    if (!fraction(input)) throw std::invalid_argument("Invalid niche energy");

    // Higher levels commit local material more slowly and cost more energy.
    // Use the previous stage throughout the step, then reclassify in either direction.
    const auto stored=std::min(one,site.energy*units(800)+input/2);
    const auto rate=units(110-20*site.stage);
    const auto build=input>Real{} ? site.resource*rate*stored : Real{};
    const auto loss=units(12)+stress*units(22)+std::max(Real{},one-input*10)/5;
    const auto release=site.progress*loss;
    site.energy=stored-build*Real::fromRatio(2+site.stage,2);
    site.progress+=build-release;
    // Remove sub-reporting residues left by fractional rounding after depletion.
    if (input==Real{}) {
        if (site.energy<Real::fromRatio(1,10000)) site.energy=Real{};
        if (site.progress<Real::fromRatio(1,10000)) site.progress=Real{};
    }
    site.resource=one-site.progress;
    site.stage=site.progress>=units(400) ? 2 : site.progress>=units(200) ? 1 : 0;

    // A transient peak cannot trigger an event. New work must cover current
    // losses and leave the one-off transition energy in reserve throughout.
    const bool ready=site.progress>=threshold && build>=release && build>Real{} &&
                     site.energy>=units(120);
    site.sustained=ready ? site.sustained+1 : 0;
    if (site.sustained<persistence) return false;
    site.energy-=units(120);
    site.bornAt=tick;
    site.stage=3;
    return true;
}
} // namespace

// GPU-TWIN: exempt — three scalar state transitions in one offline scenario.
NicheEvents advanceEmergence(Emergence& state,const Conditions& conditions,int tick,
                             int thresholdPermille,int nicheMask) {
    if (tick<1 || tick>maxGenerations || state.tick!=tick-1 ||
        thresholdPermille<450 || thresholdPermille>800 || nicheMask<0 || nicheMask>7 ||
        !fraction(conditions.stress) || !fraction(conditions.nutrients))
        throw std::invalid_argument("Expected the next emergence tick and valid conditions");

    // Commit all sites together only after all forcing values have been accepted.
    auto next=state;
    next.thresholdPermille=thresholdPermille;
    next.nicheMask=nicheMask;
    NicheEvents events{};
    for (int i=0;i<nicheCount;++i) {
        const int bit=1<<i;
        if (!(nicheMask&bit)) continue;
        const auto energy=nicheEnergy(conditions,i);
        auto& site=next.sites[i];
        if (site.bornAt<0 && (thresholdPermille!=state.thresholdPermille || !(state.nicheMask&bit)))
            site.sustained=0;
        events[i]=advanceSite(site,energy,conditions.stress,tick,units(thresholdPermille));
    }
    next.tick=tick;
    state=next;
    return events;
}
} // namespace aiverse::genesis
