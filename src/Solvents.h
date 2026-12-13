#pragma once
#include <array>

namespace aiverse::genesis {
// Independent surface reservoirs of H2O, NH3 and CH4, in that order.
// Each inventory is a 0..1000 availability index, not a gas fraction.
using Triplet=std::array<int,3>;
Triplet liquidInventory(int temperatureMilliK,int pressurePa,Triplet inventory);
} // namespace aiverse::genesis
