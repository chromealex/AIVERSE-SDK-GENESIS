#pragma once
#include <array>
#include <cstdint>

namespace aiverse::genesis::biosphere {

// Ocean rows 0..31 correspond to regions 33..64. Each bit in columns
// denotes one ocean square. Input from the same observation, after forcing.
struct OceanFrame {
    std::array<std::uint64_t,32> columns{};
    std::uint32_t liquid=0;
    std::uint32_t supplied=0;
};

// GPU-TWIN: exempt — bounded read-only diagnostic on one 32-band SDK frame.
// A marker may stay or traverse any number of overlapping wet neighbours.
// Require supply at destinations only. Never change Ecology or create settlers.
inline std::uint32_t reachable(std::uint32_t previous, const OceanFrame& frame,
                               bool requireSupply) {
    std::uint32_t wet=frame.liquid;
    for (unsigned i=0;i<32;++i)
        if (!frame.columns[i]) wet &= ~(std::uint32_t{1}<<i);
    auto seen=previous & wet;
    for (unsigned i=1;i<32;++i) {
        const auto bit=std::uint32_t{1}<<i;
        if ((seen & (bit>>1)) && (wet & bit) && (frame.columns[i-1]&frame.columns[i]))
            seen |= bit;
    }
    for (unsigned i=31;i>0;--i) {
        const auto bit=std::uint32_t{1}<<(i-1);
        if ((seen & (bit<<1)) && (wet & bit) && (frame.columns[i-1]&frame.columns[i]))
            seen |= bit;
    }
    return requireSupply ? seen & frame.supplied : seen;
}
} // namespace aiverse::genesis::biosphere
