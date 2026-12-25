#pragma once
#include "Community.h"
#include <string_view>

namespace aiverse::genesis {
struct Scenario {
    Planet planet;
    Climate climate;
};
Scenario scenario(std::string_view preset);

// Attached beside Population. The Population generation is the only clock.
struct Biosphere {
    Climate climate;
    Habitat habitat;
    Cell cell;
    Community community;
    Real supply;
};

Entity foundBiosphere(World& world, const Scenario& input);
// The usual step(world,id,planet) advances both components together.
// This helper prepares the coupled plant resource for step().
Real advanceBiosphere(Biosphere& state, const Population& plants, const Planet& planet);
Growth growthFromSupply(const Population& p, Real energy);
} // namespace aiverse::genesis
