#pragma once
#include "Biosphere.h"

namespace aiverse::genesis {
enum class OriginLimb { None, Pad, Paddle, Strut, Filament };
enum class OriginFeeding { Absorb, Graze, Filter, Hunt };
const char* name(OriginLimb limb);
const char* name(OriginFeeding feeding);

struct OriginForm {
    int segments, appendages, sensors, lengthMm, widthMm, depthMm, reachMm;
    bool bilateral;
    OriginLimb limb;
    OriginFeeding feeding;
    bool operator==(const OriginForm&) const = default;
};

// Independent frequency tables under free recombination. Index zero is fixed
// at founding. Appendage type stays latent while there are no appendages.
struct Origins {
    int generation=0, count=500, energyMilli=0;
    Real abundance=Real::fromInt(500);
    std::array<Real,2> symmetry{Real::fromInt(1)};
    std::array<Real,4> limb{Real::fromInt(1)}, feeding{Real::fromInt(1)};
    std::array<Real,5> sensors{Real::fromInt(1)};
    std::array<Real,7> pairs{Real::fromInt(1)}, size{Real::fromInt(1)};
    std::array<Real,8> segments{Real::fromInt(1)};
    bool operator==(const Origins&) const = default;
};

Entity foundOrigins(World& world);
void advanceOrigins(World& world, Entity id, const Biosphere& b, const Planet& planet);
OriginForm originForm(const Origins& population);
} // namespace aiverse::genesis
