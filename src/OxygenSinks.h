#pragma once
#include "Redox.h"

namespace aiverse::genesis {

struct OxygenSinks {
    int tick=0;
    // Formula units in mmol, independent of the reservoirs inside Redox.
    int ferrousMmol=0, ferricMmol=0, reducedHydrogenMmol=0, waterMmol=0;
    int initialFerrousMmol=0, initialReducedHydrogenMmol=0;
    int ironSinkMmol=0, hydrogenSinkMmol=0; // O2 removed on this tick
    std::int64_t initialPotentialMilliJ=0, dissipatedMilliJ=0, dissipatedTotalMilliJ=0;
    int externalH2Mmol=0;
    bool operator==(const OxygenSinks&) const = default;
};

OxygenSinks startSinks(int ferrousMmol,int reducedHydrogenMmol);
std::int64_t sinkPotentialMilliJ(const OxygenSinks& state);
// Call once after advanceRedox. Both rates are mmol of O2 per tick.
void advanceSinks(OxygenSinks& state,Redox& box,int ironRate,int hydrogenRate);

} // namespace aiverse::genesis
