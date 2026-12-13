#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Respiration {
    int tick=0, firstAerobicWork=-1;
    int oxygenPa=0, availabilityPermille=0, toxicityPermille=0, carbonPermille=0;
    int chemicalPermille=0, aerobicPermille=0;
    int demandPermille=0, supportPermille=0;
    // Anaerobic, facultative, aerobic profiles. Ecology retains all counts.
    std::array<int,3> sharesPpm{}, fitnessPermille{};
    bool operator==(const Respiration&) const = default;
};

// GPU-TWIN: exempt — three aggregate shares of one offline scenario.
// Closing inventories constrain the next request. Only Redox spends resources.
inline void advanceRespiration(Respiration& s,int tick,int population,int oxygenPpm,int pressurePa,
                               int detritusMmol,int anaerobicJ,int aerobicJ,int variationPermille=500) {
    if (tick<1 || tick>512 || s.tick!=tick-1)
        throw std::invalid_argument("Expected the next respiration tick in 1..512");
    if (population<0 || oxygenPpm<0 || oxygenPpm>1000000 || pressurePa<0 || pressurePa>10000000 ||
        detritusMmol<0 || detritusMmol>3000000 || anaerobicJ<0 || aerobicJ<0 ||
        variationPermille<0 || variationPermille>1000)
        throw std::invalid_argument("Invalid respiration inputs");

    constexpr int scale=1000000;
    int initial=0;
    for (int p:s.sharesPpm) {
        if (p<0 || p>scale-initial) throw std::invalid_argument("Invalid respiration share");
        initial+=p;
    }
    if (initial && initial!=scale) throw std::invalid_argument("Incomplete respiration distribution");
    Respiration next{};
    next.tick=tick;
    next.firstAerobicWork=s.firstAerobicWork<0 && aerobicJ ? tick : s.firstAerobicWork;
    const int pa=int(1LL*pressurePa*oxygenPpm/scale);
    next.oxygenPa=pa;
    next.availabilityPermille=int(1000LL*pa/(pa+1000));
    next.toxicityPermille=int(1000LL*pa/(pa+500));
    next.carbonPermille=int(1000LL*detritusMmol/(detritusMmol+250));
    next.chemicalPermille=std::min(2620,anaerobicJ)*1000/2620;
    next.aerobicPermille=std::min(19700,aerobicJ)*1000/19700;
    if (!population) {
        s=next;
        return;
    }

    const int supply=std::min(next.availabilityPermille,next.carbonPermille);
    const int chemical=next.chemicalPermille, aerobic=next.aerobicPermille;
    const int realized=std::min(supply,aerobic);
    const int toxic=next.toxicityPermille;
    // Relative weights are scenario assumptions, never additional work.
    next.fitnessPermille={1000+120*chemical/1000-350*toxic/1000,
                          940+80*chemical/1000+100*supply/1000+160*realized/1000-50*toxic/1000,
                          850+200*supply/1000+350*realized/1000};
    if (!initial) {
        next.sharesPpm[0]=scale;
    } else {
        // Only the opening profiles could have used this interval's work.
        // The intermediate profile takes the better supported route once.
        const int facultative=std::max(chemical/5,850*aerobic/1000);
        next.supportPermille=int((1LL*s.sharesPpm[0]*(chemical/4)+1LL*s.sharesPpm[1]*facultative
                                  +1LL*s.sharesPpm[2]*aerobic)/scale);
        std::array<std::int64_t,3> weights{};
        std::int64_t total=0;
        for (int i=0;i<3;++i) {
            const auto selected=std::int64_t(s.sharesPpm[i])*next.fitnessPermille[i];
            const auto change=selected*variationPermille/100000;
            weights[i]+=selected;
            if (i>0) { weights[i]-=change; weights[i-1]+=change; }
            if (i<2) { weights[i]-=change; weights[i+1]+=change; }
            total+=selected;
        }
        int remaining=scale;
        std::array<std::int64_t,3> remainder{};
        for (int i=0;i<3;++i) {
            next.sharesPpm[i]=int(weights[i]*scale/total);
            remainder[i]=weights[i]*scale%total;
            remaining-=next.sharesPpm[i];
        }
        while (remaining>0) {
            auto winner=std::max_element(remainder.begin(),remainder.end());
            ++next.sharesPpm[winner-remainder.begin()];
            *winner=-1;
            --remaining;
        }
    }
    // A request is neither a guaranteed turnover nor an oxygen source.
    next.demandPermille=int((600LL*next.sharesPpm[1]+1000LL*next.sharesPpm[2])*supply/(1000LL*scale));
    s=next;
}

} // namespace aiverse::genesis
