#pragma once
#include "Core21Types.h"

// GPU-TWIN: exempt — read-only consistency checks on an already computed closing.
namespace aiverse::genesis::core21::report {
inline void check(const State& s, const Step& t, const State& end) {
    auto require = [](bool ok) {
        if (!ok) throw std::invalid_argument("Core21 report disagreement");
    };
    require(end.index == s.index+1 && s.nodes.size()==t.rows.size() &&
            end.lots.size()==s.lots.size() && end.nodes.size()<=end.lots.size());
    I deaths=0, opening=0, closing=0, high=s.maxDepth;
    std::size_t survivor=0, born=0;
    for (std::size_t i=0; i<s.nodes.size(); ++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        require(r.id==n.id);
        opening+=n.energy_J;
        if (r.dead) {
            require(r.child<0);
            ++deaths;
            continue;
        }
        require(survivor<end.nodes.size());
        const auto& live=end.nodes[survivor++];
        require(live.id==n.id && live.depth==n.depth && live.founder==n.founder &&
                live.parent==n.parent && live.energy_J==r.close_J);
        if (r.child<0) continue;
        require(born<t.births.size());
        const auto& b=t.births[born++];
        require(b.id==r.child && b.parent==n.id && b.depth==n.depth+1 &&
                b.founder==n.founder && b.born==s.index);
        high=std::max(high,b.depth);
    }
    require(born==t.births.size() && survivor+born==end.nodes.size());
    for (const auto& b:t.births) {
        const auto& n=end.nodes[survivor++];
        require(n.id==b.id && n.parent==b.parent && n.depth==b.depth &&
                n.born==b.born && n.founder==b.founder && !n.sleep);
    }
    for (const auto& n:end.nodes) closing+=n.energy_J;
    require(end.births==s.births+I(born) && end.deaths==s.deaths+deaths && end.maxDepth==high);
    require(s.solar_J-end.solar_J==t.light_J && s.chemical_J-end.chemical_J==t.chemicalUsed_J &&
            end.heat_J-s.heat_J==t.heat_J && end.spill_J-s.spill_J==t.spill_J &&
            t.light_J==t.solarUsed_J+t.spill_J &&
            opening+t.solarUsed_J+t.chemicalUsed_J==closing+t.heat_J);
}
} // namespace aiverse::genesis::core21::report
