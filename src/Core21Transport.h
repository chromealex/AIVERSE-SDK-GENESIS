#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::transport {

enum class Route { closed, priced, freeControl };

struct Quote {
    std::array<I,2> limits_J;
    I source = -1;
    I delivered_J = 0;
    I loss_J = 0;
    bool operator==(const Quote&) const = default;
};

// GPU-TWIN: exempt — bounded two-account routing at the transaction boundary.
// At this point no demand, payment or future survival information exists.
[[nodiscard]] inline Quote quote(const Step& t, Route route) {
    if (route != Route::closed && route != Route::priced && route != Route::freeControl)
        throw std::invalid_argument("transport: route");
    const auto& p = t.patches_J;
    if (t.light_J < 0 || t.light_J > 80 || p[0] < 0 || p[0] > t.light_J ||
        p[1] != t.light_J - p[0])
        throw std::invalid_argument("transport: split");

    unsigned occupied = 0;
    for (const auto& row : t.rows) {
        if (row.patch != 0 && row.patch != 1)
            throw std::invalid_argument("transport: patch");
        occupied |= 1u << row.patch;
    }

    Quote q{p};
    if (route == Route::closed || occupied == 0 || occupied == 3) return q;
    const int src = occupied == 1 ? 1 : 0;
    constexpr I packet = 10;
    const I tariff = route == Route::priced ? packet : 0;
    const I movable = p[src] / packet * packet;
    if (movable <= tariff) return q;

    // Reserve one packet at the unoccupied source. C7 cannot grant it.
    // C4 already includes it in spill_J. Never book it again.
    q.source = src;
    q.loss_J = tariff;
    q.delivered_J = movable - tariff;
    q.limits_J[src] -= q.delivered_J;
    q.limits_J[1-src] += q.delivered_J;
    return q;
}

inline void apply(const State& s, Step& t) {
    const auto route = enabled(s.config, "competition") ? Route::priced : Route::closed;
    t.patches_J = quote(t, route).limits_J;
}

} // namespace aiverse::genesis::core21::transport
