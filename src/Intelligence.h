#pragma once
#include "Biochemistry.h"
#include "Genesis.h"
#include "Elements.h"
#include "PlanetHistory.h"
#include <string>

namespace aiverse::genesis {
enum class PulseKind { Impact, Eruption };
struct EarthPulse {
    PulseKind kind=PulseKind::Impact;
    int tick=0, heatMilliK=0, dimmingPermille=0, phosphorusMmol=0;
    int co2Mmol=0, h2Mmol=0;
};
struct PulseEffects {
    int impacts=0, eruptions=0, heatMilliK=0, dimmingPermille=0, lightPermille=0;
    int addedPMmol=0, addedCO2Mmol=0, addedH2Mmol=0;
    int totalPMmol=0;
};
struct GeologicalInputs {
    bool enabled=false;
    int cycles=1, ironRate=1000, hydrogenRate=1000;
    int weatheringPermille=600, burialPermille=300, recyclingPermille=800;
    ElementAmounts settling{}, release{}, solute{};
    std::array<EarthPulse,32> pulses{};
    int pulseCount=0;
};

struct EarthInputs {
    int pressurePa=101400, temperatureC=15, interiorPermille=600;
    int lightPermille=1000, stressPermille=100;
    Triplet inventory{1000,0,0};
    int oxygenPpm=0, co2Stock=400000, hydrogenStock=40000;
    Inventory elements{};
    int photoCapacity=1000, chemicalCapacity=20;
    int challengePermille=900, transmissionPermille=950;
    bool alternatives=false;
    GeologicalInputs geology{};
    HistoryInputs history{};
};

struct Culture {
    int repertoire=0, inherited=0, improvement=0;
    int cost=40, transferCost=0, streak=0;
    std::array<int,8> plan{};
    int steps=0;
};

struct Cognition {
    // Shares (parts per million) of inherited strategies in a consumer guild.
    std::array<int,5> shares{};
    int support=0, organization=0;
    int firstLife=-1, firstOxygen=-1, multicellular=-1, mobile=-1, learning=-1;
    int planning=-1, cumulative=-1;
    Culture culture{};
};

struct EarthExperiment {
    EarthInputs input{};
    int heatMilliK=0, temperatureMilliK=0;
    Triplet liquid{};
    Partition partition{};
    PulseEffects effects{};
};

EarthInputs geologicalEarth();
EarthInputs evolvingEarth();
EarthInputs calibratedEarth();
EarthInputs coupledEarth();
EarthInputs circulatingEarth();
EarthInputs transitionEarth();
EarthInputs oceanBalanceEarth();
std::string earthOceanBalanceReply(const std::string& args);
EarthInputs coldOceanEarth();
std::string earthColdOceanReply(const std::string& args);
EarthInputs coupledOceanEarth();
std::string earthCoupledReply(const std::string& args);
EarthInputs oceanEarth();
std::string earthOceanReply(const std::string& args);
EarthInputs processesEarth();
std::string earthProcessesReply(const std::string& args);
EarthInputs prebioticEarth();
std::string earthPrebioticReply(const std::string& args);
EarthInputs originsEarth();
std::string earthOriginsReply(const std::string& args);
EarthInputs carbonEarth();
std::string earthCarbonReply(const std::string& args);
EarthInputs complexEarth();
std::string earthComplexityReply(const std::string& args);
std::string earthTransitionsReply(const std::string& args);
std::string earthCirculationReply(const std::string& args);
std::string earthSystemReply(const std::string& args);
std::string earthHistoryReply(const std::string& args);
Entity foundEarth(World& world,const EarthInputs& input={});
void advanceEarth(World& world,Entity id);
std::string chemistryReply(const std::string& args);
std::string intelligenceReply(const std::string& args,bool table,bool geological=false,bool evolving=false);
void assessCulture(Culture& culture,int plannerShare,int socialShare,int transmission);
} // namespace aiverse::genesis
