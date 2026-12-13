#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Multicellularity {
    int tick=0, firstColony=-1, firstDifferentiation=-1, supportPermille=0;
    // Solitary, undifferentiated colony, division of labour.
    std::array<int,3> sharesPpm{}, fitnessPermille{};
    bool operator==(const Multicellularity&) const = default;
};

// GPU-TWIN: exempt — three aggregate shares of one offline population.
// The population owner alone updates counts. These weights redistribute
// a unit of probability, never biomass or chemical inventory.
inline void advanceMulticellularity(Multicellularity& s,int tick,int populationPermille,
                                    int waterPermille,int basalEnergyPermille,int aerobicPermille,
                                    int challengePermille,int cooperationPermille=1000) {
    if (tick<1 || tick>512 || s.tick!=tick-1)
        throw std::invalid_argument("Expected next multicellularity tick in 1..512");
    for (int value:{populationPermille,waterPermille,basalEnergyPermille,aerobicPermille,
                    challengePermille,cooperationPermille})
        if (value<0 || value>1000) throw std::invalid_argument("Invalid strategy index");

    s.tick=tick;
    if (!populationPermille) {
        s.sharesPpm={};
        s.fitnessPermille={};
        s.supportPermille=0;
        return;
    }
    const int supply=std::min({populationPermille,waterPermille,
                               std::max(basalEnergyPermille,aerobicPermille)});
    const int opportunity=challengePermille*cooperationPermille/1000*supply/1000;
    const int shared=opportunity/4;
    const int specialization=opportunity*(450+aerobicPermille)/3500;
    s.fitnessPermille={1000,1000-60+shared,1000-180+shared+specialization};

    constexpr int scale=1000000;
    if (s.sharesPpm==std::array<int,3>{}) {
        // A newly occupied population has no inherited organisation.
        s.sharesPpm[0]=scale;
    } else {
        std::array<std::int64_t,3> weights{};
        std::int64_t total=0;
        for (int i=0;i<3;++i) {
            const auto weight=std::int64_t(s.sharesPpm[i])*s.fitnessPermille[i];
            // Adjacent variants only. Each direction takes at most 0.4%.
            const auto change=weight*supply/250000;
            weights[i]+=weight-2*change;
            weights[std::max(0,i-1)]+=change;
            weights[std::min(2,i+1)]+=change;
            total+=weight;
        }
        int remaining=scale;
        for (int i=0;i<3;++i) {
            s.sharesPpm[i]=int(weights[i]*scale/total);
            remaining-=s.sharesPpm[i];
        }
        *std::max_element(s.sharesPpm.begin(),s.sharesPpm.end())+=remaining;
    }
    if (s.firstColony<0 && s.sharesPpm[1]>=200000) s.firstColony=tick;
    if (s.firstDifferentiation<0 && s.sharesPpm[2]>=200000) s.firstDifferentiation=tick;
    s.supportPermille=s.sharesPpm[2]/1000;
}

} // namespace aiverse::genesis
