#pragma once
#include "Core21Types.h"
#include <stdexcept>

namespace aiverse::genesis::core21::climate {
// GPU-TWIN: exempt — scalar read-only schedule lookup for a single decision.
inline void apply(const State& s, Step& t) {
    if (s.index < 0 || s.index >= s.config.windows ||
        (s.config.step_s != 900 && s.config.step_s != 450))
        throw std::invalid_argument("C24 climate interval");
    const I phase = (s.index % 16) / 2;
    t.stress = enabled(s.config, "environment") ? (phase <= 4 ? phase : 8-phase) : 0;
}
} // namespace aiverse::genesis::core21::climate
