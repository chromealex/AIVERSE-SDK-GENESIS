#pragma once
#include "Core21Types.h"
#include <utility>

namespace aiverse::genesis::core21::reproduction {

struct Split { I cost_J, child_J; };

// Optional quote for the price owner, before reservation. Both outputs
// increase by the same amount, preserving C19 assembly heat and threshold.
// Never call implicitly from apply: the registered C19 control pays 14 J.
[[nodiscard]] inline Split split(const Node& parent, const Row& priced) {
    if (parent.id < 0 || parent.id != priced.id || parent.energy_J < 0 ||
        parent.energy_J > 100 || priced.paid_J < 0 || priced.paid_J > parent.energy_J ||
        parent.bits.share < 0 || parent.bits.share > 1 || priced.child_J != 14 ||
        priced.cost_J < priced.child_J || priced.cost_J > priced.threshold_J ||
        priced.threshold_J > 100 || priced.child != -1 || priced.lot != -1)
        throw std::invalid_argument("C20 unpriced or already reserved");
    const I spare = parent.energy_J - priced.paid_J - priced.cost_J;
    const I extra = parent.bits.share && !priced.dead && !priced.sleep && spare > 0
        ? std::min(spare / 2, priced.threshold_J - priced.cost_J) : 0;
    return {priced.cost_J + extra, priced.child_J + extra};
}

// GPU-TWIN: exempt — bounded serial admission of at most 16 requests.
inline void apply(const State& s, Step& t) {
    auto require = [](bool ok, const char* message) {
        if (!ok) throw std::invalid_argument(message);
    };
    const I cap = s.config.capacity;
    require(cap >= 2 && cap <= 16 && s.config.windows >= 1 && s.config.windows <= 16384 &&
            s.index >= 0 && s.index < s.config.windows, "C20 window");
    require(s.lots.size() == static_cast<std::size_t>(cap) &&
            t.rows.size() == s.nodes.size() && s.nodes.size() <= s.lots.size(), "C20 coverage");

    // Read the opening only. A body released or a packet credited in this
    // window cannot fund a birth. C19 owns the split, C4 posts it once.
    std::vector<std::pair<std::string,std::size_t>> tickets;
    const I first = 2 + cap*s.index;
    I previous = -1;
    for (std::size_t i = 0; i < s.nodes.size(); ++i) {
        const auto& n = s.nodes[i];
        const auto& r = t.rows[i];
        require(r.id == n.id && n.id > previous && n.id < first, "C20 parent");
        previous = n.id;
        require(r.lot == -1 && r.child == -1, "C20 duplicate reservation");
        require(n.energy_J >= 0 && n.energy_J <= 100 && r.paid_J >= 0 &&
                r.paid_J <= n.energy_J, "C20 budget");
        require(r.child_J >= 1 && r.child_J <= r.cost_J && r.cost_J <= r.threshold_J &&
                r.threshold_J <= 100, "C20 split");
        if (r.dead || r.sleep || n.energy_J < r.threshold_J ||
            n.energy_J - r.paid_J < r.cost_J) continue;
        auto ticket = key(s,n.id,"birth");
        if (ticket[0] < '8') tickets.emplace_back(std::move(ticket),i);
    }

    std::array<I,16> freeLots{};
    std::size_t count = 0;
    std::array<bool,16> bound{};
    for (I id = 0; id < cap; ++id) {
        const auto& m = s.lots[id];
        require(m.id == id, "C20 lot");
        if (m.pool == "bound") {
            auto it = std::lower_bound(s.nodes.begin(),s.nodes.end(),m.owner,
                                      [](const Node& n, I owner){return n.id < owner;});
            require(it != s.nodes.end() && it->id == m.owner, "C20 owner");
            auto& seen = bound[it-s.nodes.begin()];
            require(!seen, "C20 duplicate owner");
            seen = true;
        } else {
            require(m.owner == -1 && (m.pool == "free" || m.pool == "waste"), "C20 pool");
            if (m.pool == "free") freeLots[count++] = id;
        }
    }
    for (std::size_t i = 0; i < s.nodes.size(); ++i) require(bound[i], "C20 missing body");

    // No writes until validation, allocation and all potentially throwing work finish.
    if (enabled(s.config,"reproduction")) std::sort(tickets.begin(),tickets.end());
    for (std::size_t j = 0; j < std::min(count,tickets.size()); ++j) {
        const auto rank = tickets[j].second;
        t.rows[rank].lot = freeLots[j];
        t.rows[rank].child = first + static_cast<I>(rank);
    }
}
} // namespace aiverse::genesis::core21::reproduction
