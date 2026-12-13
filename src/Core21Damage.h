#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::damage {

// Proposal only. The C2 maintenance receipt, not this function, authorizes payment.
struct Proposal {
    I damage;
    I repair_J;
    bool operator==(const Proposal&) const = default;
};

inline Proposal propose(I damage, I energy_J, bool asleep, bool enabledLife, bool fundedRepair) {
    if (damage < 0 || damage > 100 || energy_J < 0 || energy_J > 100)
        throw std::invalid_argument("Core21 damage opening");
    if (!enabledLife) return {0, 0};
    const I repair = fundedRepair && damage >= 2 && energy_J >= 6 ? 2 : 0;
    return {std::min<I>(100, damage - repair + I(!asleep)), repair};
}

// GPU-TWIN: exempt — bounded admission of up to 16 proposals before the C2 receipt.
// The arithmetic twin for packed inputs is exercised separately by C25.
inline void apply(const State& s, Step& t) {
    const auto& c = s.config;
    const auto count = s.nodes.size();
    if (c.capacity < 2 || c.capacity > 16 || count > std::size_t(c.capacity) ||
        count != s.life.size() || count != t.rows.size() || c.windows < 1 || c.windows > 16384 ||
        s.index < 0 || s.index >= c.windows || (c.step_s != 900 && c.step_s != 450))
        throw std::invalid_argument("Core21 damage coverage");
    const bool active = enabled(c, "lifecycle");
    std::array<I,16> pending{};
    I previous = -1;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& node = s.nodes[i];
        const auto& life = s.life[i];
        if (node.id <= previous || node.id != life.id || node.id != t.rows[i].id ||
            (!active && life.damage != 0))
            throw std::invalid_argument("Core21 damage identity or disabled state");
        previous = node.id;
        // C2 62001da charges no repair. Never reduce damage for free.
        pending[i] = propose(life.damage, node.energy_J, node.sleep, active, false).damage;
    }
    for (std::size_t i = 0; i < count; ++i) t.rows[i].damage = pending[i];
}

} // namespace aiverse::genesis::core21::damage
