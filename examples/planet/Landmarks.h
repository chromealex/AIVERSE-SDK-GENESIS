#pragma once
// Famous buildings that have models of their own: where they stand, and round which place the houses of the map are left out.
#include <array>
namespace genesis::town {
struct Landmark { const char* name; double lat, lon, turn, clear; };     // turn: degrees from north, clockwise; clear: metres, a house whose middle is nearer is not drawn
inline constexpr std::array<Landmark,0> kLandmarks{};
}
