#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::maintenance {

// GPU-TWIN: exempt — bounded transaction admission on C17's proposal.
// C1 includes the efficiency price. C12 moves lots only. C4 posts paid_J once.
inline void apply(const State& s, Step& t) {
    if (t.rows.size()!=s.nodes.size())
        throw std::invalid_argument("maintenance coverage");
    const bool variable=enabled(s.config,"metabolism");
    I previous=-1;
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        if (n.id<=previous || r.id!=n.id || n.energy_J<0 || n.energy_J>100 ||
            r.upkeep_J<1 || r.upkeep_J>10 ||
            (!variable && r.upkeep_J!=(r.sleep ? 1 : 4)))
            throw std::invalid_argument("maintenance opening");
        previous=n.id;
    }
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        const auto& n=s.nodes[i];
        auto& r=t.rows[i];
        const I due=r.upkeep_J+I(n.sleep!=r.sleep);
        r.paid_J=std::min(n.energy_J,due);
        r.dead=n.energy_J<due;
    }
}
} // namespace aiverse::genesis::core21::maintenance
