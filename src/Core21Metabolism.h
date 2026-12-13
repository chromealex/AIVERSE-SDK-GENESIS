#pragma once
#include "Core21Types.h"
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis::core21::metabolism {
// GPU-TWIN: exempt — scalar accounting for one authorized receipt.
struct Partition { std::int64_t credit_J, heat_J; };

[[nodiscard]] inline constexpr Partition split(std::int64_t debit_J, std::int64_t permille) {
    if (debit_J < 0 || permille < 0 || permille > 1000)
        throw std::invalid_argument("Core21 invalid energy or efficiency");
    // Quotient first keeps both terms and their sum representable even at INT64_MAX.
    const auto credit = debit_J / 1000 * permille + (debit_J % 1000) * permille / 1000;
    return {credit, debit_J - credit};
}

inline void checkBits(const Bits& b) {
    for (int bit : {b.bias, b.share, b.tag})
        if (bit != 0 && bit != 1) throw std::invalid_argument("Core21 metabolic bit");
}

// Standalone alternative only. The registered ledger uses fixed 8/6 credits.
[[nodiscard]] inline Partition packet(const Bits& b, bool chemical) {
    checkBits(b);
    return split(10, (chemical ? 600 : 800) + 100*b.bias);
}

// No debit, no awards. Maintenance and ledger own the subsequent transfers.
inline void apply(const State& s, Step& t) {
    if (t.rows.size()!=s.nodes.size()) throw std::invalid_argument("Core21 metabolic shape");
    I previous=-1;
    for (std::size_t i=0;i<s.nodes.size();++i) {
        const auto& node=s.nodes[i];
        if (node.id<=previous || t.rows[i].id!=node.id)
            throw std::invalid_argument("Core21 metabolic order");
        checkBits(node.bits);
        previous=node.id;
    }
    const bool variable=enabled(s.config,"metabolism");
    for (std::size_t i=0;i<t.rows.size();++i)
        t.rows[i].upkeep_J=t.rows[i].sleep ? 1 : 4-(variable ? s.nodes[i].bits.bias : 0);
}
} // namespace aiverse::genesis::core21::metabolism
