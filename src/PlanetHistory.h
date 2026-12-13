#pragma once
#include "Interior.h"
#include "Stellar.h"
#include "Glaciation.h"
#include "Disturbances.h"
#include "Crises.h"
#include "Continents.h"
#include "EventClock.h"
#include "RegionalClimate.h"
#include "Atmosphere.h"
#include "Ocean.h"
#include "Isolation.h"
#include "SpatialChemistry.h"
#include "Oxygenation.h"
#include "Multicellularity.h"
#include "Inheritance.h"
#include "Organization.h"
#include "Biomass.h"
#include "Respiration.h"
#include "VolcanicFlux.h"
#include "Hydrothermal.h"
#include "Membranes.h"
#include "NutrientCycles.h"
#include "Replicators.h"
#include "EarthProcesses.h"
#include "SourceBank.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {
struct HistoryInputs {
    bool enabled=false;
    int seed=42, mobilityPermille=1000, dynamoPermille=1000;
    int orbitMilliAu=1000, gravityMilliG=1000, escapePermille=500;
    int bombardmentPermille=500, eruptionPermille=500, iceFeedbackPermille=1000;
    int heatTransportPermille=1000, radiogenicPermille=1000;
    int geography=0, shortEvents=0;
    int splitCrust=0, crustSharePermille=350, crustConductivityPermille=1000;
    int mantleNitrogenPa=0, mantleCO2Mmol=0, mantleH2Mmol=0, outgasPermille=0;
    int regionalClimate=0, transportPermille=600;
    int airPermille=0, rotationPermille=1000, currentPermille=0;
    int regionalLife=0, migrationPermille=0, crustEvolutionPermille=0;
    bool transitions=false;
    int geneticIsolation=0, driftPermille=250, spatialChemistry=0, mixingPermille=600;
    int exposedIronPermille=1000, ironReleasePermille=5;
    int multicellularity=0, cooperationPermille=1000;
    int inheritance=0, variationPermille=500, development=0;
    int organizationPermille=1000, feedingPermille=0;
    int organicBurialPermille=300, biomass=0, assimilationPermille=700, respirationEvolution=0, respirationVariationPermille=500;
    int volcanicCO2Mmol=0, volcanicH2Mmol=0, earlyH2Permille=700, lateH2Permille=100;
    int ventReservePermille=0, ventRatePermille=500, chemosynthesisPermille=0;
    int membranes=0, membraneVariationPermille=500, oceanOxygen=0;
    int nutrientCycles=0, nutrientRecyclingPermille=500;
    int prebiotic=0, abioticPermille=350, assemblyPermille=600, copyingPermille=900;
    int fidelityPermille=950, decayPermille=100, selectionPermille=1000;
    int assemblySteps=8, transferToLife=1;
    ProcessInputs process{};
    int heatDays=30, dustDays=365, stepDays=7, acutePermille=1000;
};

struct PlanetHistory {
    Interior interior{};
    Stellar star{};
    Glaciation ice{};
    Disturbances events{};
    Crises crises{};
    int albedoUsed=290, absorbedPermille=0, emissionMilliK=0;
    int greenhouseMilliK=0, climateMilliK=0, stressPermille=0;
    int weatheringPermille=0, turnoverPermille=0;
    bool clipped=false;
    Continents continents{};
    bool geographic=false;
    EventClock clock{};
    Outgassing gases{};
    RegionalClimate regional{};
    AirCirculation air{};
    Ocean ocean{};
    Isolation isolation{};
    SpatialChemistry phosphorus{};
    Oxygenation oxygenation{};
    Multicellularity multicell{};
    Inheritance traits{};
    Organization development{};
    Biomass biomass{};
    Respiration breathing{};
    VolcanicFlux volcanic{};
    Hydrothermal vents{};
    Membranes membrane{};
    OceanOxygen dissolved{};
    NutrientCycles nutrients{};
    Replicators replicas{};
    EarthProcesses processes{};
    SourceBank sources{};
    int firstPopulation=-1, assemblyActive=0, precursorInput=0, transferredMmol=0;
    int founderCarbonMmol=0, foundingDepth=0, foundingRegion=0;
    std::array<int,3> founderClasses{};
    int firstDarkFixation=-1;
    int photoPotentialPermille=0, oxidationRequestPermille=0, aerobicCofactorPermille=0;
    int selectionEnergy=0, selectionPressure=0;
    int wetLandPermille=0;
    int dryMortalityPermille=0, shadeMortalityPermille=0;
};

namespace history_detail {
// GPU-TWIN: exempt — scalar equilibrium estimate for one offline column.
// Integer fourth root of absorbed energy, normalized to 255 K at
// today's reference insolation and an albedo of 0.29. Evaluate in decikelvin.
inline int emission(int absorbedPermille) {
    constexpr std::int64_t base=2550LL*2550*2550*2550;
    const auto target=base*absorbedPermille/710;
    int lo=0, hi=4000;
    while (lo+1<hi) {
        const int m=(lo+hi)/2;
        if (std::int64_t(m)*m*m*m<=target) lo=m;
        else hi=m;
    }
    return lo*100;
}

// GPU-TWIN: exempt — response of one offline column to its opening carbon stock.
inline int climate(PlanetHistory& h,int referenceC,int carbonDioxide,int dimming,
                   int backgroundStress,int weathering,int residualHeat,int pulseHeat) {
    h.albedoUsed=h.ice.albedoPermille+(h.geographic ? h.continents.albedoOffsetPermille : 0);
    const auto& s=h.star;
    h.absorbedPermille=int(std::int64_t(s.fluxPermille)*(1000-dimming)*(1000-h.albedoUsed)/1000000);
    h.emissionMilliK=emission(h.absorbedPermille);
    // Saturating sensitivity to the chemical box, not a conversion to atmospheric ppm.
    const auto reference=33000+20000LL*(carbonDioxide-100000)/(carbonDioxide+100000);
    h.greenhouseMilliK=int(reference*2*s.pressurePa/(s.pressurePa+101400));
    const int target=273150+referenceC*1000+h.emissionMilliK-255000+h.greenhouseMilliK-33000;
    if (!s.tick) h.climateMilliK=target;
    else h.climateMilliK+=(target-h.climateMilliK)/4;
    h.stressPermille=1000-(1000-backgroundStress)*(1000-s.stressPermille)/1000;
    h.weatheringPermille=weathering*h.interior.weatheringPermille/1000;
    if (h.geographic) h.weatheringPermille=std::min(1000,h.weatheringPermille*h.continents.weatheringFactorPermille/1000);
    h.turnoverPermille=h.interior.volcanismPermille;
    const int t=h.climateMilliK+residualHeat+pulseHeat;
    h.clipped=t<1 || t>1200000;
    return std::clamp(t,1,1200000);
}
} // namespace history_detail
} // namespace aiverse::genesis
