#pragma once
#include "engine/core/Random.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

// A passive two-variant marker. Counts and movements belong to Ecology.
struct Isolation {
    int tick=0, occupied=0, migrants=0, meanPermille=0;
    int fstPermille=0, fstDefined=0, maxIsolationTicks=0;
    std::array<int,64> markerPermille=[] {
        std::array<int,64> p{};
        p.fill(-1);
        return p;
    }();
    std::array<int,64> isolatedTicks{};
    bool operator==(const Isolation&) const = default;
};

namespace isolation_detail {
inline int rounded(std::int64_t n,std::int64_t d) {
    return int(n>=0 ? (n+d/2)/d : -((-n+d/2)/d));
}

inline int inherited(int prior,int size,int milliK,int seed,int tick,int k,int drift) {
    const int p=prior<0 ? 500 : prior;
    const int gradient=std::clamp((milliK-288150)/500,-80,80);
    const int selected=p+rounded(1LL*gradient*p*(1000-p),1000000);
    if (!drift || !size || selected==0 || selected==1000) return selected;
    // Keep streams disjoint across patches, ticks and planetary disturbances.
    Random draws(seed,0x10000+tick*64+k);
    int copies=0;
    for (int j=0;j<size;++j) copies+=int(draws.below(1000))<selected;
    return selected+rounded(1LL*drift*(1000*copies-size*selected),1000*size);
}
} // namespace isolation_detail

// GPU-TWIN: exempt — bounded diagnostic for one offline 64-region history.
// All three counts refer to the same Ecology step. Movements are gross counts
// indexed by the source, while photo is the population *after* migration.
inline void advanceIsolation(Isolation& state,int tick,const std::array<int,64>& photo,
                             const std::array<int,64>& toNorth,const std::array<int,64>& toSouth,
                             const std::array<int,64>& landOceanMilliK,int seed,int driftPermille) {
    if (tick<1 || tick>512 || state.tick!=tick-1 || seed<0 || driftPermille<0 || driftPermille>1000)
        throw std::invalid_argument("Invalid isolation step, seed or drift");
    Isolation next{};
    next.tick=tick;
    int total=0;
    for (int k=0;k<64;++k) {
        if (photo[k]<0 || photo[k]>65535-total || landOceanMilliK[k]<0 ||
            toNorth[k]<0 || toNorth[k]>65535 || toSouth[k]<0 || toSouth[k]>65535 ||
            (k%32==0 && toNorth[k]) || (k%32==31 && toSouth[k]))
            throw std::invalid_argument("Invalid isolation population, temperature or movement");
        total+=photo[k];
    }
    std::array<int,64> incoming{},count{},weight{};
    for (int k=0;k<64;++k) {
        if (toNorth[k]) incoming[k-1]+=toNorth[k];
        if (toSouth[k]) incoming[k+1]+=toSouth[k];
    }
    for (int k=0;k<64;++k) {
        const int outgoing=toNorth[k]+toSouth[k];
        count[k]=photo[k]+outgoing-incoming[k];
        if (count[k]<0 || count[k]>total)
            throw std::invalid_argument("Invalid pre-migration population");
        if (count[k])
            weight[k]=count[k]*isolation_detail::inherited(state.markerPermille[k],count[k],
                                                           landOceanMilliK[k],seed,tick,k,driftPermille);
        next.migrants+=outgoing;
        if (count[k] && state.markerPermille[k]>=0 && !incoming[k] && !outgoing)
            next.isolatedTicks[k]=state.isolatedTicks[k]+1;
    }
    // Ecology processes source IDs in ascending order. Earlier arrivals
    // are already present when a later source sends its own migrants.
    for (int k=0;k<64;++k) {
        const int outgoing=toNorth[k]+toSouth[k];
        if (!outgoing) continue;
        if (outgoing>count[k]) throw std::invalid_argument("Movement exceeds current population");
        const auto moved=isolation_detail::rounded(1LL*weight[k]*outgoing,count[k]);
        const auto north=isolation_detail::rounded(1LL*weight[k]*toNorth[k],count[k]);
        count[k]-=outgoing;
        weight[k]-=moved;
        if (toNorth[k]) {
            count[k-1]+=toNorth[k];
            weight[k-1]+=north;
        }
        if (toSouth[k]) {
            count[k+1]+=toSouth[k];
            weight[k+1]+=moved-north;
        }
    }
    std::int64_t sum=0,squares=0;
    for (int k=0;k<64;++k) {
        if (!photo[k]) continue;
        ++next.occupied;
        next.maxIsolationTicks=std::max(next.maxIsolationTicks,next.isolatedTicks[k]);
        const int p=isolation_detail::rounded(weight[k],photo[k]);
        next.markerPermille[k]=p;
        sum+=photo[k]*p;
        squares+=1LL*photo[k]*p*p;
    }
    if (total) next.meanPermille=isolation_detail::rounded(sum,total);
    // Weighted between-region variance / pooled variance, using exact sums
    // before rounding. The global population cap bounds 1000*N^2*1000^2.
    const std::int64_t denominator=sum*(1000*total-sum);
    if (next.occupied>1 && denominator) {
        next.fstDefined=1;
        next.fstPermille=isolation_detail::rounded(1000*(total*squares-sum*sum),denominator);
    }
    state=next;
}

} // namespace aiverse::genesis
