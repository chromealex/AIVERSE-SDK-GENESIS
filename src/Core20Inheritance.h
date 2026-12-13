#pragma once
#include "Core20Types.h"

namespace aiverse::genesis::core20::inheritance {

// GPU-TWIN: exempt — bounded scalar field assignment for one accepted bind.
// C17 gates the call. Only fields are inherited, never sleep, depth or energy.
[[nodiscard]] inline Bits inherit(const State& s, const Node& parent) {
    const auto& key = s.config.pairId;
    if (key.empty() || key.find('|') != std::string::npos || s.index < 0 || parent.id < 0)
        throw std::invalid_argument("Invalid inheritance address");

    const auto& b = parent.bits;
    const auto valid = [](int v) { return v == 0 || v == 1; };
    if (!valid(b.bias) || !valid(b.share) || !valid(b.tag))
        throw std::invalid_argument("Invalid inheritance field");

    const std::string address = "M19/1|" + key + "|" + std::to_string(s.index)
                              + "|" + name(parent.id) + "|";
    const auto flip = [&](const char* field) { return hash(address + field)[0] < 32; };
    const bool vary = s.config.variant != "no_change" && s.config.variant != "base";
    return Bits{b.bias ^ (vary && flip("bias")),
                b.share ^ (vary && flip("share")),
                b.tag ^ flip("tag")};
}

} // namespace aiverse::genesis::core20::inheritance
