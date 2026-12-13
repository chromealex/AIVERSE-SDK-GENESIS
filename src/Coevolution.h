#pragma once
#include "PlanetCycle.h"
#include "Emergence.h"
#include "Alternatives.h"

namespace aiverse::genesis {
struct CycleOptions {
    bool gasLayer=false, feedback=true;
    int interiorPermille=600, initialOxygenPpm=0, thresholdPermille=600, nicheMask=3;
};

struct Coevolution {
    Scenario environment;
    CycleOptions options;
    LifeFlux pending{};
    int firstLife=-1;
};

Entity foundCoevolution(World& world,const Scenario& scenario,CycleOptions options={});
void advanceCoevolution(World& world,Entity id);
} // namespace aiverse::genesis
