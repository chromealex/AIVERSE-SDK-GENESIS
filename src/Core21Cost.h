#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::cost {

struct Quote {
    I threshold_J, cost_J, child_J, heat_J;
    bool operator==(const Quote&) const = default;
};

// Synthetic assembly loss and endowment are distinct. The trigger isn't a debit.
[[nodiscard]] constexpr Quote quote(I mass_mg, I complexity) {
    constexpr I perLot = 6, endowment = 14, margin = 25, cap = 100;
    if (complexity < 0 || complexity > 2 || mass_mg < 1 ||
        mass_mg > (cap - margin - endowment - complexity) / perLot)
        throw std::invalid_argument("cost.template");
    const I heat = perLot * mass_mg + complexity;
    const I debit = endowment + heat;
    return {debit + margin, debit, endowment, heat};
}

// GPU-TWIN: exempt — validation and a fixed quote lookup per proposal, no solver.
// C20 chooses a free lot and C4 settles. No births or payments are applied here.
inline void apply(const State& s, Step& t) {
    const auto& v = s.config.variant;
    if (v != "baseline" && v != "metabolism" && v != "competition" &&
        v != "reproduction" && v != "lifecycle" && v != "environment" && v != "joint")
        throw std::invalid_argument("cost.variant");
    if (t.rows.size() != s.nodes.size()) throw std::invalid_argument("cost.coverage");
    I previous = -1;
    const auto binary = [](int x) { return x == 0 || x == 1; };
    for (std::size_t i = 0; i < s.nodes.size(); ++i) {
        const auto& n = s.nodes[i];
        if (n.id <= previous || t.rows[i].id != n.id)
            throw std::invalid_argument("cost.identity");
        if (!binary(n.bits.bias) || !binary(n.bits.share) || !binary(n.bits.tag))
            throw std::invalid_argument("cost.bits");
        previous = n.id;
    }

    // One opening lot per child. Price the copied template before C5 changes it.
    constexpr Quote prices[]{quote(1,0), quote(1,1), quote(1,2)};
    const bool variable = enabled(s.config,"reproduction");
    for (std::size_t i = 0; i < s.nodes.size(); ++i) {
        const auto& b = s.nodes[i].bits;
        const auto& q = prices[variable ? b.bias + b.share : 0];
        auto& row = t.rows[i];
        row.threshold_J = q.threshold_J;
        row.cost_J = q.cost_J;
        row.child_J = q.child_J;
    }
}

} // namespace aiverse::genesis::core21::cost
