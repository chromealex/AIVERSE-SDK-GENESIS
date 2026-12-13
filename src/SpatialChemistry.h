#pragma once
#include "Geochemistry.h"
#include "RegionalClimate.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <stdexcept>

namespace aiverse::genesis {

struct SpatialChemistry {
    int tick=0, totalMmol=0, runoffMmol=0, exchangedMmol=0, relocatedMmol=0;
    std::array<int,64> dissolvedPMmol{}, phosphorusPermille{};
    std::array<int,64> weatheredPMmol{}, recycledPMmol{}, uptakePMmol{};
    std::array<int,32> runoffByBandMmol{}, relocationByBandMmol{}, runoffCarry{};
    std::array<int,31> exchangeByFaceMmol{}, exchangeCarry{};
    bool operator==(const SpatialChemistry&) const = default;
};

namespace spatial_p_detail {
using Bands=std::array<int,64>;
inline Bands areas(const Geochemistry& g,const RegionalClimate& r,const Continents& map) {
    if (r.tick<0 || r.tick>512 || map.tick!=r.tick || !phosphorusConserved(g))
        throw std::invalid_argument("Invalid regional phosphorus inputs");
    Bands area{};
    for (int i=0;i<32;++i) {
        area[i]=std::popcount(map.rows[i]);
        area[i+32]=64-area[i];
        if (r.landLiquidPermille[i]<0 || r.landLiquidPermille[i]>1000 ||
            r.oceanLiquidPermille[i]<0 || r.oceanLiquidPermille[i]>1000 ||
            r.landMilliK[i]<1 || r.landMilliK[i]>1200000)
            throw std::invalid_argument("Invalid wet area or land temperature");
    }
    return area;
}

// GPU-TWIN: exempt — bounded allocation of one existing offline box transfer.
// A shifted cumulative quotient shares indivisible mmol without losing the tail.
inline Bands split(int amount,const Bands& weights,int tick) {
    Bands parts{};
    if (!amount) return parts;
    const auto sum=std::accumulate(weights.begin(),weights.end(),std::int64_t{0});
    if (sum<=0) throw std::invalid_argument("Missing phosphorus allocation weights");
    auto carry=sum*((37*tick+32)%64)/64;
    for (int k=0;k<64;++k) {
        const auto request=std::int64_t(amount)*weights[k]+carry;
        parts[k]=int(request/sum);
        carry=request%sum;
    }
    return parts;
}

inline void summarize(SpatialChemistry& s,const Bands& area,const RegionalClimate& r) {
    std::int64_t total=0;
    for (int k=0;k<64;++k) {
        const int n=s.dissolvedPMmol[k];
        if (n<0 || (n && !area[k])) throw std::logic_error("Invalid regional phosphorus stock");
        const int liquid=k<32 ? r.landLiquidPermille[k] : r.oceanLiquidPermille[k-32];
        s.phosphorusPermille[k]=area[k] && liquid ? int(std::min(1000LL,2048LL*n/area[k])) : 0;
        total+=n;
    }
    if (total!=s.totalMmol) throw std::logic_error("Regional phosphorus imbalance");
}
} // namespace spatial_p_detail

inline SpatialChemistry startSpatialChemistry(const Geochemistry& g,const RegionalClimate& r,
                                               const Continents& map) {
    if (g.tick || r.tick) throw std::invalid_argument("Expected initial phosphorus stocks");
    const auto area=spatial_p_detail::areas(g,r,map);
    SpatialChemistry s{};
    s.totalMmol=g.dissolvedPMmol;
    s.dissolvedPMmol=spatial_p_detail::split(s.totalMmol,area,0);
    spatial_p_detail::summarize(s,area,r);
    return s;
}

// GPU-TWIN: exempt — one scalar geochemical ledger with 64 regional shares.
inline void advanceSpatialChemistry(SpatialChemistry& s,const Geochemistry& g,const RegionalClimate& r,
                                     const Continents& map,const std::array<int,32>& moisturePermille,
                                     int mixingPermille) {
    namespace sp=spatial_p_detail;
    const auto area=sp::areas(g,r,map);
    if (r.tick<1 || s.tick!=r.tick-1 || mixingPermille<0 || mixingPermille>1000 ||
        (g.tick!=r.tick && (g.tick || g.weatheredPMmol || g.recycledPMmol || g.uptakePMmol)) ||
        s.totalMmol<0 || s.totalMmol>10000000 || g.uptakePMmol<0 || g.uptakePMmol>s.totalMmol ||
        g.weatheredPMmol<0 || g.recycledPMmol<0 ||
        std::int64_t(s.totalMmol)-g.uptakePMmol+g.weatheredPMmol+g.recycledPMmol!=g.dissolvedPMmol ||
        std::accumulate(s.dissolvedPMmol.begin(),s.dissolvedPMmol.end(),std::int64_t{0})!=s.totalMmol ||
        *std::min_element(s.dissolvedPMmol.begin(),s.dissolvedPMmol.end())<0)
        throw std::invalid_argument("Invalid phosphorus step, rate or transfer ledger");

    SpatialChemistry next{};
    next.tick=r.tick;
    next.totalMmol=g.dissolvedPMmol;
    auto& stock=next.dissolvedPMmol;
    stock=s.dissolvedPMmol;
    sp::Bands land{},wet{},accessible{},reserve{};
    int available=0;
    for (int i=0;i<32;++i) {
        const int j=i+32, humidity=moisturePermille[i];
        if (humidity<0 || humidity>1000 || s.runoffCarry[i]<0 || s.runoffCarry[i]>=4000000)
            throw std::invalid_argument("Invalid regional moisture or runoff remainder");
        const int move=!area[i] ? stock[i] : !area[j] ? -stock[j] : 0;
        next.relocationByBandMmol[i]=move;
        next.relocatedMmol+=std::abs(move);
        stock[i]-=move;
        stock[j]+=move;
        const int warmth=std::clamp((r.landMilliK[i]-273160)/20,0,1000);
        wet[i]=area[i]*r.landLiquidPermille[i]*humidity/1000;
        wet[j]=area[j]*r.oceanLiquidPermille[i];
        land[i]=wet[i]*warmth;
        for (int k:{i,j}) {
            if (wet[k]) available+=accessible[k]=stock[k];
            else reserve[k]=stock[k];
        }
    }
    // Geochemistry consumes opening stocks, before this step's two credits.
    next.uptakePMmol=sp::split(std::min(available,g.uptakePMmol),accessible,r.tick);
    const auto residual=sp::split(std::max(0,g.uptakePMmol-available),reserve,r.tick);
    if (*std::max_element(wet.begin(),wet.end())==0) wet=area;
    if (*std::max_element(land.begin(),land.end())==0)
        std::copy_n(area.begin(),32,land.begin());
    next.weatheredPMmol=sp::split(g.weatheredPMmol,land,r.tick);
    next.recycledPMmol=sp::split(g.recycledPMmol,wet,r.tick);
    for (int k=0;k<64;++k) {
        next.uptakePMmol[k]+=residual[k];
        stock[k]+=next.weatheredPMmol[k]+next.recycledPMmol[k]-next.uptakePMmol[k];
    }

    // A mixed land/sea strip has at least one coast. Require water at both ends.
    for (int i=0;i<32;++i) {
        const int j=i+32;
        if (!wet[i] || !wet[j] || !r.landLiquidPermille[i] || !r.oceanLiquidPermille[i]) continue;
        const auto request=std::int64_t(stock[i])*mixingPermille*moisturePermille[i]+s.runoffCarry[i];
        const int runoff=int(request/4000000);
        next.runoffByBandMmol[i]=runoff;
        next.runoffMmol+=runoff;
        stock[i]-=runoff;
        stock[j]+=runoff;
        next.runoffCarry[i]=stock[i] ? int(request%4000000) : 0;
    }
    // Exchange along the concentration gradient using simultaneous opening
    // values. Each of the two faces can request at most 1/4 of a donor.
    const auto opening=stock;
    for (int i=0;i<31;++i) {
        const int a=32+i,b=a+1;
        const int open=std::popcount(~(map.rows[i]|map.rows[i+1]));
        if (s.exchangeCarry[i]<=-10000 || s.exchangeCarry[i]>=10000)
            throw std::invalid_argument("Invalid marine exchange remainder");
        if (!open || !r.oceanLiquidPermille[i] || !r.oceanLiquidPermille[i+1]) continue;
        const auto contrast=std::int64_t(opening[a])*area[b]-std::int64_t(opening[b])*area[a];
        const auto request=contrast*open*mixingPermille*10000/(4000*area[a]*area[b])+s.exchangeCarry[i];
        const int transfer=std::clamp(int(request/10000),-opening[b]/2,opening[a]/2);
        next.exchangeByFaceMmol[i]=transfer;
        next.exchangedMmol+=std::abs(transfer);
        next.exchangeCarry[i]=int(request%10000);
        stock[a]-=transfer;
        stock[b]+=transfer;
    }
    sp::summarize(next,area,r);
    s=next;
}

} // namespace aiverse::genesis
