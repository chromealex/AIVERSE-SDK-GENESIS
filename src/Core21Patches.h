#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::patches {

// GPU-TWIN: exempt — bounded routing and receipt checks for at most 16 rows.
[[nodiscard]] inline std::array<I,2> receipt(const Step& t, std::array<I,2> used) {
    if (t.light_J < 0 || t.light_J > 80 || t.patches_J[0] < 0 ||
        t.patches_J[0] > t.light_J || t.patches_J[1] != t.light_J - t.patches_J[0])
        throw std::invalid_argument("C14 light split");
    auto left = t.patches_J;
    for (int p = 0; p < 2; ++p) {
        if (used[p] < 0 || used[p] % 10 || used[p] > left[p])
            throw std::invalid_argument("C14 local debit");
        left[p] -= used[p];
    }
    return left;
}

inline void apply(const State& s, Step& t) {
    const auto available = receipt(t, {});
    if (s.index < 0 || s.index >= s.config.windows || t.light_J > s.solar_J ||
        s.nodes.size() != s.life.size() || s.nodes.size() != t.rows.size() ||
        s.nodes.size() > 16)
        throw std::invalid_argument("C14 opening");
    const bool local = enabled(s.config, "environment");
    std::array<I,16> next{};
    I last = -1;
    for (std::size_t i = 0; i < s.nodes.size(); ++i) {
        const auto& life = s.life[i];
        const I p = life.patch;
        if (life.id <= last || life.id != s.nodes[i].id || life.id != t.rows[i].id ||
            p < 0 || p > 1)
            throw std::invalid_argument("C14 address");
        last = life.id;
        next[i] = local && available[p] < 10 && available[1-p] >= 10 ? 1-p : p;
    }
    for (std::size_t i = 0; i < t.rows.size(); ++i)
        t.rows[i].patch = next[i];
}
} // namespace aiverse::genesis::core21::patches
