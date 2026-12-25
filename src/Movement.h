#pragma once
#include "Origins.h"

namespace aiverse::genesis {
struct Movement {
    Real speed;         // Achievable metres per second.
    Real cost;          // Movement share of the energy budget at that speed.
    Real oxygenDemand;  // Requested fraction of reference aerobic power, before limiting.
    Real capacity;      // Achievable fraction of the requested speed, in [0,1].
    bool operator==(const Movement&) const = default;
};

// gravity in Earth g, water in [0,1], oxygen partial pressure / Earth reference.
Movement movement(const OriginForm& body,Real gravity,Real water,Real oxygen);
} // namespace aiverse::genesis
