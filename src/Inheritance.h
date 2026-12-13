#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Inheritance {
    int tick=0, cooperationPermille=0, specializationPermille=0, defensePermille=0;
    // Profile index flags: cooperation 1, specialization 2, defense 4.
    std::array<int,8> sharesPpm{}, fitnessPermille{};
    bool operator==(const Inheritance&) const = default;
};

// GPU-TWIN: exempt — eight profile frequencies of one offline population.
// Ecology alone owns its abundance. The outgoing profile is for the next step.
inline void advanceInheritance(Inheritance& state,int tick,int populationPermille,int energyPermille,
                               int challengePermille,int predationPermille,int variationPermille=500) {
    if (tick<1 || tick>512 || state.tick!=tick-1)
        throw std::invalid_argument("Expected the next inheritance tick in 1..512");
    for (int v:{populationPermille,energyPermille,challengePermille,predationPermille,variationPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid inheritance index");

    constexpr int scale=1000000;
    int initial=0;
    for (int share:state.sharesPpm) {
        if (share<0 || share>scale-initial) throw std::invalid_argument("Invalid profile share");
        initial+=share;
    }
    if (initial && initial!=scale) throw std::invalid_argument("Incomplete profile distribution");

    Inheritance next{};
    next.tick=tick;
    if (!populationPermille) {
        state=next;
        return;
    }
    const int opportunity=energyPermille*challengePermille/1000*(500+populationPermille/2)/1000;
    std::array<std::int64_t,8> weights{};
    std::int64_t total=0;
    for (int i=0;i<8;++i) {
        int fitness=1000;
        if (i&1) fitness+=180*opportunity/1000-40;
        if (i&2) fitness+=((i&1) ? 240*opportunity/1000 : 0)-60;
        if (i&4) fitness+=360*predationPermille/1000-50;
        next.fitnessPermille[i]=fitness;
        const auto selected=std::int64_t(state.sharesPpm[i])*fitness;
        total+=selected;
        // Transfer one trait at a time from the opening cohort only.
        const auto change=selected*variationPermille/100000;
        weights[i]+=selected-3*change;
        for (int bit:{1,2,4}) weights[i^bit]+=change;
    }
    if (!initial) {
        next.sharesPpm[0]=scale;
    } else {
        // Largest remainders preserve exactly one million parts. Equal
        // remainders are resolved by ascending profile index.
        std::array<std::int64_t,8> remainder{};
        int missing=scale;
        for (int i=0;i<8;++i) {
            next.sharesPpm[i]=int(weights[i]*scale/total);
            remainder[i]=weights[i]*scale%total;
            missing-=next.sharesPpm[i];
        }
        while (missing>0) {
            const auto largest=std::max_element(remainder.begin(),remainder.end());
            ++next.sharesPpm[largest-remainder.begin()];
            *largest=-1;
            --missing;
        }
    }
    auto frequency=[&](int bit) {
        int share=0;
        for (int i=0;i<8;++i) if (i&bit) share+=next.sharesPpm[i];
        return share/1000;
    };
    next.cooperationPermille=frequency(1);
    next.specializationPermille=frequency(2);
    next.defensePermille=frequency(4);
    state=next;
}

} // namespace aiverse::genesis
