#pragma once
// What sends somebody of a town on their way, and how they go: the names alone, for whoever draws it (examples/world/Walks.h). The reckoning is in Trips.h.
#include <array>
#include <cstdint>

namespace aiverse::genesis::trips {
inline constexpr int kHours=24;      // parts of a day of the planet, however long it is; 12: the star stands highest
using Hours=std::array<double,kHours>;
enum class What : std::uint8_t { Water, Fuel, Field, Work, Fetch, Meet, Kin, Haul, Leave }; inline constexpr int kWhats=9;      // Work: they stay and do it; Fetch: they come for what is kept or made there; Haul: carriers from beyond the edge to the stores; Leave: what nobody wants, out of the town
enum class Go : std::uint8_t { Foot, Ride, Wing, Cart };      // Cart: a thing that carries, with whoever minds it
} // namespace aiverse::genesis::trips
