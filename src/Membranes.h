#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Membranes {
    int tick=0, workJ=0, costJ=0, usefulJ=0, usefulPermille=0;
    int waterActivityPermille=0, stabilityPermille=0, transportPermille=0;
    // Three abstract profiles: high exchange, intermediate, strong barrier.
    std::array<int,3> sharesPpm{}, fitnessPermille{}, costPermille{};
    bool operator==(const Membranes&) const = default;
};

// GPU-TWIN: exempt — three aggregate shares in one offline population.
// This breakdown describes existing Redox work, never an additional debit.
inline void advanceMembranes(Membranes& s,int tick,int population,int temperatureMilliK,
                              int waterActivityPermille,int anaerobicJ,int aerobicJ,
                              int variationPermille=500) {
    constexpr int scale=1000000;
    if (tick<1 || tick>512 || s.tick!=tick-1 || population<0 ||
        temperatureMilliK<0 || temperatureMilliK>1200000 ||
        waterActivityPermille<0 || waterActivityPermille>1000 ||
        anaerobicJ<0 || aerobicJ<0 || 1LL*anaerobicJ+aerobicJ>2000000000 ||
        variationPermille<0 || variationPermille>1000)
        throw std::invalid_argument("Invalid membrane step or forcing");
    int initial=0;
    for (int p:s.sharesPpm) {
        if (p<0 || p>scale-initial) throw std::invalid_argument("Invalid membrane share");
        initial+=p;
    }
    if (initial && initial!=scale) throw std::invalid_argument("Incomplete membrane distribution");

    Membranes next{};
    next.tick=tick;
    next.waterActivityPermille=waterActivityPermille;
    next.workJ=anaerobicJ+aerobicJ;
    next.usefulJ=next.workJ;
    next.usefulPermille=next.workJ ? 1000 : 0;
    if (!population) {
        s=next;
        return;
    }
    const int hot=std::clamp((temperatureMilliK-293150)/45,0,1000);
    const int cold=std::clamp((293150-temperatureMilliK)/45,0,1000);
    const int dry=1000-waterActivityPermille;
    const std::array<int,3> stable{810-3*hot/5-dry/5,990-hot/3-cold/4-dry/6,
                                    980-cold/2-hot/12-dry/20};
    const std::array<int,3> transfer{990-cold/5,900-cold/2,710-3*cold/5};
    next.costPermille={85+hot/2+dry/3,120+cold/8+hot/4+dry/5,180+cold/5+hot/20+dry/15};

    // Charge the opening mixture; selection only affects its descendants.
    const auto opening=initial ? s.sharesPpm : std::array<int,3>{0,scale,0};
    std::int64_t cost=0, stability=0, transport=0;
    std::array<std::int64_t,3> weights{};
    std::int64_t total=0;
    for (int i=0;i<3;++i) {
        const int rate=transfer[i]*waterActivityPermille/1000;
        const int price=next.costPermille[i];
        cost+=1LL*opening[i]*price;
        stability+=1LL*opening[i]*stable[i];
        transport+=1LL*opening[i]*rate;
        next.fitnessPermille[i]=500+stable[i]/3+rate/4-price/2;
        const auto selected=1LL*opening[i]*next.fitnessPermille[i];
        const auto change=selected*variationPermille/100000;
        total+=selected;
        weights[i]+=selected;
        if (i>0) { weights[i]-=change; weights[i-1]+=change; }
        if (i<2) { weights[i]-=change; weights[i+1]+=change; }
    }
    next.stabilityPermille=int(stability/scale);
    next.transportPermille=int(transport/scale);
    next.costJ=int(cost*next.workJ/(1000LL*scale));
    next.usefulJ=next.workJ-next.costJ;
    if (next.workJ) next.usefulPermille=int(1000LL*next.usefulJ/next.workJ);
    next.sharesPpm=opening;
    if (initial && next.workJ) {
        std::array<std::int64_t,3> remainder{};
        int missing=scale;
        for (int i=0;i<3;++i) {
            next.sharesPpm[i]=int(weights[i]*scale/total);
            remainder[i]=weights[i]*scale%total;
            missing-=next.sharesPpm[i];
        }
        while (missing>0) {
            auto winner=std::max_element(remainder.begin(),remainder.end());
            ++next.sharesPpm[winner-remainder.begin()];
            *winner=-1;
            --missing;
        }
    }
    s=next;
}

} // namespace aiverse::genesis
