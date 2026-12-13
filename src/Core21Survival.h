#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::survival {
// GPU-TWIN: exempt — bounded admission of a local sleep request for at most 16 rows.
inline void apply(const State& s, Step& t) {
    if (t.rows.size()!=s.nodes.size() || t.rows.size()>16 ||
        t.light_J<0 || t.chemical_J<0)
        throw std::invalid_argument("survival coverage or offer");
    I previous=-1;
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        if (n.id<=previous || r.id!=n.id || n.energy_J<0 || n.energy_J>100 ||
            r.damage<0 || r.damage>100)
            throw std::invalid_argument("survival identity or bounds");
        previous=n.id;
    }
    const bool shortage=enabled(s.config,"lifecycle") && t.light_J<10 && t.chemical_J<10;
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        auto& r=t.rows[i];
        r.sleep=shortage && (s.nodes[i].energy_J<=8 || r.damage>=50);
    }
}
} // namespace aiverse::genesis::core21::survival
