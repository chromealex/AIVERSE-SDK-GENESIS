#pragma once
#include "RegionalClimate.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <stdexcept>

namespace aiverse::genesis {

struct Ocean {
    int tick=-1, heatMoved=0, nutrientMoved=0;
    std::array<int,32> deltaMilliK{}, nutrientPermille{};
    // Interface i joins rows i and i+1. Positive heat flux points south.
    std::array<int,31> passages{}, heatFlux{};
    bool operator==(const Ocean&) const = default;
};

// GPU-TWIN: exempt — 31 paired scalar exchanges in a single offline scenario.
// Each pair uses opening values. A shared multiple of the two areas ensures
// that both integer temperature updates represent exactly the same transfer.
inline void advanceOcean(Ocean& o,const RegionalClimate& r,const Continents& map,
                         const std::array<int,32>& windPermille,int currentPermille) {
    if (r.tick<0 || r.tick>512 || map.tick!=r.tick || o.tick!=r.tick-1 ||
        currentPermille<0 || currentPermille>1000)
        throw std::invalid_argument("Invalid ocean tick or exchange index");
    Ocean next{};
    next.tick=r.tick;
    std::array<int,32> sea{},tracer{};
    for (int i=0;i<32;++i) {
        if (windPermille[i]<-1000 || windPermille[i]>1000 ||
            r.oceanMilliK[i]<1 || r.oceanMilliK[i]>1200000 ||
            r.oceanLiquidPermille[i]<0 || r.oceanLiquidPermille[i]>1000)
            throw std::invalid_argument("Invalid ocean strip forcing");
        sea[i]=64-std::popcount(map.rows[i]);
        // A fresh diagnostic tracer. No nutrients enter the chemistry ledger.
        if (sea[i] && r.oceanLiquidPermille[i])
            tracer[i]=200+20*(std::abs(31-2*i)-1);
    }
    next.nutrientPermille=tracer;
    for (int i=0;i<31;++i) {
        const int j=i+1;
        const int open=std::popcount(~(map.rows[i]|map.rows[j]));
        next.passages[i]=open;
        const int wet=std::min(r.oceanLiquidPermille[i],r.oceanLiquidPermille[j]);
        if (!open || !wet || !currentPermille) continue;
        const int quantum=std::lcm(sea[i],sea[j]);
        const int wind=std::abs(windPermille[i]+windPermille[j]);
        // At most one quarter of the contrast per interface, including full
        // wind forcing. Truncation toward zero can only reduce the exchange.
        const auto factor=std::int64_t(open)*wet*currentPermille*(2000+wind);
        const auto transfer=[&](int contrast,std::array<int,32>& delta) {
            const int flux=int(contrast*factor/(16000000000LL*quantum))*quantum;
            delta[i]-=flux/sea[i];
            delta[j]+=flux/sea[j];
            return flux;
        };
        next.heatFlux[i]=transfer(r.oceanMilliK[i]-r.oceanMilliK[j],next.deltaMilliK);
        next.heatMoved+=std::abs(next.heatFlux[i]);
        next.nutrientMoved+=std::abs(transfer(tracer[i]-tracer[j],next.nutrientPermille));
    }
    o=next;
}

} // namespace aiverse::genesis
