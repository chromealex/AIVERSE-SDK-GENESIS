#pragma once
#include "Genesis.h"

namespace aiverse::genesis {
struct Climate {
    int oceanPermille=710, rainMm=900, redPermille=500;
    int radiationPermille=1000, magneticPermille=1000, locked=0;
    int edgeNm=750;   // photosynthesisEdgeNm: longest wavelength plants use (Pigment.h)
    bool valid() const;
};

struct Habitat {
    Real water, light, heat, exposure; // Fresh store, usable light, °C, unshielded dose index.
};

struct Cell {
    Real exchange, upkeep, photo, reserve; // Net yields of two alternative strategies.
};

// The caller owns the ECS reservoir and the tick counter. One cycle is twelve ticks.
Habitat advanceHabitat(const Planet&, const Climate&, Real previousWater, int tick);
// Mean irradiance of a tidally locked planet's inhabited ring, relative to an Earth day.
Real lockedIncidence(const Planet&, const Climate&);
Cell cellBudget(const Habitat&, const Climate&, Real membrane);
} // namespace aiverse::genesis
