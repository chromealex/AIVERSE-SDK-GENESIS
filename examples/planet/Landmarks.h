#pragma once
// Famous buildings that have models of their own (examples/world/Landmarks.h): where they stand, and round which place the houses of the map are left out.
#include <array>
namespace genesis::town {
struct Landmark { const char* name; double lat, lon, turn, clear; float flood=1; };     // turn: degrees from north, clockwise; clear: metres, a house whose middle is nearer is not drawn; flood: light of its lamps at night
inline constexpr std::array kLandmarks{
    Landmark{"basil",55.75252,37.62309,0,36,1.f},
};
}
