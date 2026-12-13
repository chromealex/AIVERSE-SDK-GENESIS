#pragma once
#include "Epoch.h"

namespace aiverse::genesis {
struct EmergenceSite {
    int bornAt=-1, stage=0, sustained=0;
    Real resource=Real::fromInt(1), energy{}, progress{};
    bool operator==(const EmergenceSite&) const = default;
};

struct Emergence {
    int tick=0,thresholdPermille=600,nicheMask=7;
    std::array<EmergenceSite,nicheCount> sites{};
    bool operator==(const Emergence&) const = default;
};

// One pulse per niche, on its first transition to stage 3. No living population
// or withdrawal from the global nutrient stock is created by this function.
NicheEvents advanceEmergence(Emergence& state,const Conditions& conditions,int tick,
                             int thresholdPermille=600,int nicheMask=7);
} // namespace aiverse::genesis
