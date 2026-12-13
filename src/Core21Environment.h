#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::environment {

// GPU-TWIN: exempt — scalar partition of one window offer, no store or bulk update.
// C15 offers absolute J once. C14 assigns occupants later. Chemical remains pooled.
inline void apply(const State& s, Step& t) {
    const auto& c = s.config;
    const bool local = enabled(c, "environment");
    if (s.index < 0 || s.index >= c.windows || (c.step_s != 900 && c.step_s != 450) ||
        c.pairId.empty() || (!local && c.variant != "baseline" && c.variant != "metabolism" &&
        c.variant != "competition" && c.variant != "reproduction" && c.variant != "lifecycle"))
        throw std::invalid_argument("environment scope");
    if (s.solar_J > c.solar_J || s.chemical_J > c.chemical_J ||
        t.light_J < 0 || t.light_J > 80 || t.light_J > s.solar_J ||
        t.chemical_J < 0 || t.chemical_J > 20 || t.chemical_J > s.chemical_J)
        throw std::invalid_argument("environment source");
    if (t.stress < 0 || t.stress > 4 || (!local && t.stress != 0))
        throw std::invalid_argument("environment stress");

    const I packets = t.light_J / 10;
    I second = packets / 2;
    const I shift = packets * t.stress / 16;
    if (local && shift)
        second += key(s, 0, "environment").front() < '8' ? -shift : shift;
    // Keep trailing J with patch 0. No fractional purchase and no rounding up.
    t.patches_J = {t.light_J - 10*second, 10*second};
}
} // namespace aiverse::genesis::core21::environment
