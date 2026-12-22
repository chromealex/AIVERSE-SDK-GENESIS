#pragma once
// Famous buildings that have models of their own (examples/world/Landmarks.h): where they stand, and round which place the houses of the map are left out.
#include <array>
namespace genesis::town {
struct Landmark { const char* name; double lat, lon, turn, clear; float flood=1; };     // turn: degrees from north, clockwise; clear: metres, a house whose middle is nearer is not drawn; flood: light of its lamps at night
inline constexpr std::array kLandmarks{
    Landmark{"basil",55.75252,37.62309,0,36,1.f},
    Landmark{"notredame",48.8530165,2.3499099,24.57,26,1.f},
    Landmark{"kremlin",55.752509,37.621357,-47.094,11,.7f},
    Landmark{"eiffel",48.8582603,2.2945005,-45.8,75,.15f},      // lit at night only as the city lights it: its light show has an author
    Landmark{"tokyotower",35.6585908,139.7454460,34,45,.8f},
    Landmark{"esb",40.7484420,-73.9856589,-60.93,30,.35f},
    Landmark{"chrysler",40.7515955,-73.9753400,-61.01,28,.4f},
    Landmark{"onewtc",40.7129991,-74.0131895,-62.61,28,.15f},
    Landmark{"lagos",6.4764630,3.3694866,-48.25,80,.5f},
    Landmark{"westerkerk",52.3745172,4.8839843,3.07,22,.8f},
    Landmark{"tverpalace",56.8621970,35.8998448,-83.6,35,.8f},
    Landmark{"tvercathedral",56.8616180,35.8998086,-7.44,14,.8f},
};
/// More circles without houses of the map, for what is longer than it is wide.
struct Cleared { double lat, lon, metres; };
inline constexpr std::array kCleared{
    Cleared{48.853211,2.349264,29}, Cleared{48.853114,2.349587,29}, Cleared{48.852919,2.350233,29}, Cleared{48.852822,2.350556,29}, Cleared{48.852541,2.350076,17},
    Cleared{55.751815,37.621849,11}, Cleared{55.752240,37.621550,11}, Cleared{55.753501,37.619566,11}, Cleared{55.754495,37.617776,11}, Cleared{55.754567,37.617904,12},      // towers of the Kremlin
    Cleared{55.753770,37.619919,28}, Cleared{52.374534,4.883534,8},      // the Mausoleum; the tower of the Westerkerk
};
}
