#pragma once
#include <vector>

namespace aiverse::genesis::atm {
// Bottom to top. Pa, K, dry mass and vapor mass per m², vertical optical depths.
struct Layer {
    double pPa{}, temperatureK{}, massKgM2{}, vaporKgM2{}, cloudLW{}, cloudSW{};
};
struct Gases { double co2ppm{}, ch4ppm{}, n2oppm{}, o3ppm{}, h2ppm{}; };
// Positive magnitudes, W/m². Index 0 at surface, index N at TOA.
struct Flux { std::vector<double> up, down; };
}
