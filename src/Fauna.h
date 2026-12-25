#pragma once
#include "Biosphere.h"

namespace aiverse::genesis {

// Metric scaffold for one representative grazer. Width and depth are diameters.
struct Fauna {
    int trunkMm, depthMm, widthMm, legMm, neckMm, headMm;
    int limbPermille, earPermille, eyePermille, hornPermille;
    int tailMm, webPermille, coatPermille;
    bool operator==(const Fauna&) const = default;
};

Fauna fauna(const Population& animal,const Biosphere& b,const Planet& planet);
// Call immediately after advancing the producer community, once per surviving tick.
void advanceFauna(World& world,Entity animalId,const Biosphere& b,const Planet& planet);

} // namespace aiverse::genesis
