#pragma once
#include "Core21Types.h"

// GPU-TWIN: exempt — bounded serial admission inside one owner transaction.
namespace aiverse::genesis::core21::allocation {
namespace detail {
struct Bid {
    I id, rank, patch, demand, room;
    I light=0, chemical=0;
};
inline void require(bool ok) {
    if (!ok) throw std::invalid_argument("Core21 allocation");
}

// Stable external ranks, never container offsets. Budgets in whole packets.
inline void distribute(std::vector<Bid>& bids,std::array<I,2> light,I chemical,bool fair) {
    require(bids.size()<=128 && light[0]>=0 && light[1]>=0 && chemical>=0);
    for (std::size_t i=0;i<bids.size();++i) {
        const auto& b=bids[i];
        require(b.id>=0 && b.rank>=0 && b.patch>=0 && b.patch<=1 &&
                b.demand>=0 && b.demand<=(fair?4:1) && b.room>=0 && b.room<=100 &&
                !b.light && !b.chemical);
        for (std::size_t j=0;j<i;++j)
            require(bids[j].id!=b.id && bids[j].rank!=b.rank);
    }
    for (bool sun:{true,false}) {
        const I credit=sun?8:6;
        for (;;) {
            Bid* chosen=nullptr;
            for (auto& b:bids) {
                const I received=b.light+b.chemical;
                if (received>=b.demand || b.room<credit || !(sun?light[b.patch]:chemical)) continue;
                if (!chosen || std::pair{received,b.rank}<
                               std::pair{chosen->light+chosen->chemical,chosen->rank}) chosen=&b;
            }
            if (!chosen) break;
            if (sun) { --light[chosen->patch]; ++chosen->light; }
            else { --chemical; ++chosen->chemical; }
            chosen->room-=credit;
        }
    }
}
} // namespace detail

inline void apply(const State& s,Step& t) {
    using detail::require;
    const auto count=s.nodes.size();
    const bool fair=enabled(s.config,"competition");
    const bool local=fair || enabled(s.config,"environment");
    require(s.config.capacity>=2 && s.config.capacity<=16 && count<=std::size_t(s.config.capacity) &&
            count==t.rows.size() && s.index>=0 && s.index<s.config.windows &&
            t.light_J>=0 && t.light_J<=80 && t.light_J<=s.solar_J &&
            t.chemical_J>=0 && t.chemical_J<=20 && t.chemical_J<=s.chemical_J);
    std::array<I,2> light{t.light_J/10,0};
    if (local) {
        for (int j=0;j<2;++j) {
            require(t.patches_J[j]>=0 && t.patches_J[j]<=t.light_J);
            light[j]=t.patches_J[j]/10;
        }
        require(t.patches_J[0]+t.patches_J[1]<=t.light_J && light[0]+light[1]==t.light_J/10);
    }
    std::vector<detail::Bid> bids;
    std::vector<std::pair<std::string,std::size_t>> tickets;
    bids.reserve(count);
    tickets.reserve(count);
    for (std::size_t i=0;i<count;++i) {
        const auto& r=t.rows[i];
        const auto& n=s.nodes[i];
        require(r.id==n.id && n.energy_J>=0 && n.energy_J<=100 && r.paid_J>=0 &&
                r.paid_J<=n.energy_J && r.patch>=0 && r.patch<=1 &&
                ((!r.dead && !r.sleep) || r.demand==0) && !r.light && !r.chemical);
        bids.push_back({r.id,r.id,local?r.patch:0,r.demand,100-n.energy_J+r.paid_J});
        if (fair) tickets.emplace_back(key(s,r.id,"allocation"),i);
    }
    std::sort(tickets.begin(),tickets.end());
    for (std::size_t j=0;j<tickets.size();++j) {
        require(!j || tickets[j-1].first!=tickets[j].first);
        bids[tickets[j].second].rank=static_cast<I>(j);
    }
    detail::distribute(bids,light,t.chemical_J/10,fair);
    for (std::size_t i=0;i<count;++i) {
        t.rows[i].light=bids[i].light;
        t.rows[i].chemical=bids[i].chemical;
    }
}
} // namespace aiverse::genesis::core21::allocation
