#pragma once
#include "Epoch.h"
#include "Biosphere.h"

namespace aiverse::genesis {

// One independent surface or atmospheric pressure level. Flows describe the
// last completed tick and are zero at founding.
struct PlanetCycle {
    Conditions conditions{};
    bool gasLayer=false;
    int tick=0, interiorPermille=0;
    Real heatExcess{}, consumed{}, recycled{};
    int fixedPpm=0, respiredPpm=0, lostOxygenPpm=0;
    int releasedCarbonPpm=0, lostCarbonPpm=0;
    int oxygenLossCarry=0, carbonLossCarry=0; // thousandths of one ppm
};

PlanetCycle startCycle(const Scenario& environment,bool gasLayer,int interiorPermille,int initialOxygenPpm);
void advancePlanet(PlanetCycle& cycle,const Scenario& environment,const LifeFlux& previous,int tick);
} // namespace aiverse::genesis
