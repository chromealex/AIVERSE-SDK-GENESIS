#pragma once
#include "FoodWeb.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>
#include <stdexcept>

namespace aiverse::genesis {

// Disjoint labels inside Redox::carbon. They must never be added to its total.
struct Biomass {
    int tick=0;
    std::array<int,6> livingMmol{};
    int detritusMmol=0, supportPermille=0, uptakeMmol=0, turnoverMmol=0;
    int grazedMmol=0, huntedMmol=0, herbivoreGainMmol=0, predatorGainMmol=0;
    std::array<int,6> turnoverCarry{};
    std::array<int,2> feedingCarry{};
    std::array<int,3> assimilationCarry{};
    bool operator==(const Biomass&) const = default;
};

namespace biomass_detail {
inline constexpr int ceiling=3000000, quota=4;
inline int total(const Biomass& b) {
    std::int64_t sum=b.detritusMmol;
    for (int n:b.livingMmol) {
        if (n<0) throw std::invalid_argument("Negative biomass");
        sum+=n;
    }
    if (b.detritusMmol<0 || sum>ceiling) throw std::invalid_argument("Invalid carbon labels");
    return int(sum);
}

// Largest remainder apportionment, breaking exact ties by group order.
template<std::size_t N>
inline std::array<int,N> split(int amount,const std::array<int,N>& limits) {
    std::array<int,N> out{}, residue{};
    const int sum=std::accumulate(limits.begin(),limits.end(),0);
    if (!sum) return out;
    int unassigned=amount;
    for (std::size_t i=0;i<N;++i) {
        const auto numerator=std::int64_t(amount)*limits[i];
        out[i]=int(numerator/sum);
        residue[i]=int(numerator%sum);
        unassigned-=out[i];
    }
    while (unassigned-- > 0) {
        auto slot=std::max_element(residue.begin(),residue.end());
        ++out[slot-residue.begin()];
        *slot=-1;
    }
    return out;
}
} // namespace biomass_detail

// GPU-TWIN: exempt — bounded bookkeeping for six labels of one offline stock.
inline void advanceBiomass(Biomass& b,int tick,int carbonMmol,int fixedMmol,
                           int oxidizedMmol,int buriedMmol,int returnedMmol,
                           const std::array<int,6>& counts,const FoodWeb& web,
                           int assimilationPermille=700) {
    if (tick<1 || tick>512 || b.tick!=tick-1 || web.pending || (web.tick && web.tick!=tick) ||
        web.eatenBasalMilli<0 || web.eatenHerbivoreMilli<0 ||
        assimilationPermille<0 || assimilationPermille>1000)
        throw std::invalid_argument("Invalid biomass tick, feeding or efficiency");
    for (int n:{carbonMmol,fixedMmol,oxidizedMmol,buriedMmol,returnedMmol})
        if (n<0 || n>biomass_detail::ceiling) throw std::invalid_argument("Invalid carbon flux");
    for (int n:b.turnoverCarry) if (n<0 || n>=20) throw std::invalid_argument("Invalid turnover carry");
    for (int n:b.feedingCarry) if (n<0 || n>=1000) throw std::invalid_argument("Invalid feeding carry");
    for (int n:b.assimilationCarry) if (n<0 || n>=1000) throw std::invalid_argument("Invalid uptake carry");
    std::array<int,6> capacity{};
    for (int i=0;i<6;++i) {
        if (counts[i]<0 || counts[i]>1000000) throw std::invalid_argument("Invalid abundance");
        capacity[i]=biomass_detail::quota*counts[i];
    }
    const int withdrawn=oxidizedMmol+buriedMmol;
    if (withdrawn>b.detritusMmol ||
        biomass_detail::total(b)-withdrawn+fixedMmol+returnedMmol!=carbonMmol)
        throw std::logic_error("Carbon transactions exceed opening detritus or fail to close");

    const int supply=b.detritusMmol-withdrawn+fixedMmol+returnedMmol;
    auto next=b;
    next.tick=tick;
    auto& stock=next.livingMmol;
    // Both trophic edges draw on opening biomass. Same-step gains are not prey.
    auto removal=[&](int i,int eaten,int available) {
        const auto milli=std::int64_t(eaten)*biomass_detail::quota+b.feedingCarry[i];
        const int taken=std::min(available,int(milli/1000));
        next.feedingCarry[i]=taken==available ? 0 : int(milli%1000);
        return taken;
    };
    next.grazedMmol=removal(0,web.eatenBasalMilli,stock[0]+stock[1]);
    next.huntedMmol=removal(1,web.eatenHerbivoreMilli,stock[4]);
    const auto grazed=biomass_detail::split<2>(next.grazedMmol,{stock[0],stock[1]});
    stock[0]-=grazed[0];
    stock[1]-=grazed[1];
    stock[4]-=next.huntedMmol;

    next.turnoverMmol=0;
    for (int i=0;i<6;++i) {
        const int raw=stock[i]+b.turnoverCarry[i];
        const int retired=std::max(raw/20,stock[i]-capacity[i]);
        stock[i]-=retired;
        next.turnoverCarry[i]=stock[i]?raw%20:0;
        next.turnoverMmol+=retired;
    }
    auto gain=[&](int i,int offered,int room) {
        const auto raw=std::int64_t(offered)*assimilationPermille+b.assimilationCarry[i];
        const int accepted=std::min(room,int(raw/1000));
        next.assimilationCarry[i]=accepted==room || !assimilationPermille ? 0 : int(raw%1000);
        return accepted;
    };
    std::array<int,4> deficit{};
    for (int i=0;i<4;++i) deficit[i]=capacity[i]-stock[i];
    const int room=std::accumulate(deficit.begin(),deficit.end(),0);
    next.uptakeMmol=gain(0,std::min(supply,room),room);
    const auto uptake=biomass_detail::split(next.uptakeMmol,deficit);
    for (int i=0;i<4;++i) stock[i]+=uptake[i];
    next.herbivoreGainMmol=gain(1,next.grazedMmol,capacity[4]-stock[4]);
    next.predatorGainMmol=gain(2,next.huntedMmol,capacity[5]-stock[5]);
    stock[4]+=next.herbivoreGainMmol;
    stock[5]+=next.predatorGainMmol;
    next.detritusMmol=supply-next.uptakeMmol+next.turnoverMmol+
        next.grazedMmol-next.herbivoreGainMmol+next.huntedMmol-next.predatorGainMmol;
    const int target=capacity[0]+capacity[1];
    next.supportPermille=target?int(1000LL*(stock[0]+stock[1])/target):0;
    if (biomass_detail::total(next)!=carbonMmol) throw std::logic_error("Biomass carbon imbalance");
    b=next;
}

} // namespace aiverse::genesis
