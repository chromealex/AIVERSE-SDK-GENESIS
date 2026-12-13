#pragma once
#include "engine/core/Random.h"
#include <algorithm>
#include <array>
#include <numeric>
#include <stdexcept>

namespace aiverse::genesis::traits {

// Independent labels only. The caller supplies sample sizes and gross exchanges.
// A haplotype encodes adhesion, complementary roles and a linear layout.
using Labels = std::array<int, 8>;
struct Niche {
    int supply;     // work available per exposed edge and task
    int transfer;   // capacity per cross-role contact
};
struct Budget {
    int gross, upkeep;
    int surplus() const { return std::max(0, gross - upkeep); }
};

// Four units with the same inherited allocation. Generalists split effort
// equally between two essential tasks. Task yield is cubic in effort.
// Specialists must share products across the boundary between the two pairs.
inline Budget evaluate(int label, Niche site) {
    if (label < 0 || label >= 8 || site.supply < 0 || site.supply > 1000 ||
        site.transfer < 0 || site.transfer > 10000)
        throw std::invalid_argument("Invalid label or niche");
    const bool joined = label & 1, divided = label & 2, chain = label & 4;
    const int links = joined ? (chain ? 3 : 4) : 0;
    const int boundary = joined ? (chain ? 1 : 2) : 0;
    const int exposed = 16 - 2 * links;
    const int gross = divided ? std::min(exposed * site.supply / 2, boundary * site.transfer)
                              : exposed * site.supply / 8;
    return {gross, 4 * 50 + 30 * links + (divided ? 4 * 40 : 0)};
}

inline int sampleSize(const Labels& counts) {
    int n = 0;
    for (int c : counts) {
        if (c < 0 || c > 65535 - n) throw std::invalid_argument("Invalid sample");
        n += c;
    }
    return n;
}

namespace detail {
inline int draw(const Labels& weights, int total, Random& rng) {
    int u = int(rng.below(total));
    for (int i = 0; i < 8; ++i) {
        if (u < weights[i]) return i;
        u -= weights[i];
    }
    throw std::logic_error("Label weight mismatch");
}
}

// GPU-TWIN: exempt — bounded offline sampling of eight labels for two test patches.
// Conditional Wright-Fisher draw. No descendants can be inferred without
// a productive parent. Never silently insert a founder into a vacant sample.
inline Labels inherit(const Labels& parents, int requested, Niche niche, int mutationPermille,
                      Random& choice, Random& variation) {
    sampleSize(parents);
    if (requested < 0 || requested > 65535 || mutationPermille < 0 || mutationPermille > 1000)
        throw std::invalid_argument("Invalid descendant sample");
    Labels weights{}, children{};
    for (int i = 0; i < 8; ++i)
        weights[i] = parents[i] * evaluate(i, niche).surplus();
    const int total = std::accumulate(weights.begin(), weights.end(), 0);
    if (!total) return children;
    for (int j = 0; j < requested; ++j) {
        int label = detail::draw(weights, total, choice);
        if (int(variation.below(1000)) < mutationPermille)
            label ^= 1 << variation.below(3);
        ++children[label];
    }
    return children;
}

// Given two simultaneous, equal gross flows, exchange labels without replacement.
inline std::array<Labels, 2> exchange(std::array<Labels, 2> patches, int flow, Random& rng) {
    for (int side = 0; side < 2; ++side)
        if (flow < 0 || flow > sampleSize(patches[side]))
            throw std::invalid_argument("Invalid exchange size");
    Labels delta{};
    for (int side = 0; side < 2; ++side) {
        auto pool = patches[side];
        int n = sampleSize(pool);
        for (int j = 0; j < flow; ++j) {
            const int label = detail::draw(pool, n--, rng);
            --pool[label];
            delta[label] += side ? 1 : -1;
        }
    }
    for (int i = 0; i < 8; ++i) {
        patches[0][i] += delta[i];
        patches[1][i] -= delta[i];
    }
    return patches;
}

} // namespace aiverse::genesis::traits
