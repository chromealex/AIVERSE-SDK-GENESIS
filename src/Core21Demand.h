#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::demand {

// GPU-TWIN: exempt — bounded per-actor control, no resource settlement.
struct Estimate {
    I packets=0, credit_J=0, loss_J=0;
};

inline Estimate estimate(I reserve, int bias, I localLight, I chemical) {
    if (reserve<0 || reserve>100 || (bias!=0 && bias!=1) || localLight<0 || chemical<0)
        throw std::invalid_argument("C10 invalid local signal");
    const I budget=2+2*bias+(reserve<25 ? 4 : 0);
    Estimate out;
    auto request=[&](I available,I credit) {
        const I loss=10-credit;
        const I n=std::min({available/10,4-out.packets,(100-reserve-out.credit_J)/credit,
                            (budget-out.loss_J)/loss});
        out.packets+=n;
        out.credit_J+=n*credit;
        out.loss_J+=n*loss;
    };
    request(localLight,8);
    request(chemical,6);
    return out;
}

inline void apply(const State& s, Step& t) {
    if (s.nodes.size()!=t.rows.size()) throw std::invalid_argument("C10 coverage");
    const bool competition=enabled(s.config,"competition");
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        if (n.id<0 || n.id!=r.id || r.patch<0 || r.patch>1 || n.energy_J<0 ||
            n.energy_J>100 || r.paid_J<0 || r.paid_J>n.energy_J ||
            (competition && (n.bits.bias<0 || n.bits.bias>1 ||
                             t.patches_J[r.patch]<0 || t.chemical_J<0)))
            throw std::invalid_argument("C10 invalid opening");
    }
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& n=s.nodes[i];
        auto& r=t.rows[i];
        if (r.dead || r.sleep) r.demand=0;
        else if (!competition) r.demand=1;
        else r.demand=estimate(n.energy_J-r.paid_J,n.bits.bias,
                               t.patches_J[r.patch],t.chemical_J).packets;
    }
}
} // namespace aiverse::genesis::core21::demand
