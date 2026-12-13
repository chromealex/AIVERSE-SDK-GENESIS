#pragma once
#include "Solvents.h"
#include "FoodWeb.h"
#include "libraries/include/aiverselib/mechanics/Ecology.h"

namespace aiverse::genesis {

// Normalized scores [0,1000], except the dry oxygen fraction in ppm.
struct BioInputs {
    Triplet liquid{};
    int light=0, chemical=0, aerobic=0, oxygenPpm=0;
    int carbon=0, nitrogen=0, phosphorus=0, stress=0;
    bool alternatives=false;
    int photoFactor=1000; // Mg availability for water phototrophs only.
    int dryMortalityPermille=0, shadeMortalityPermille=0;
};

struct BioLine {
    int bornAt=-1, extinctAt=-1, progress=0;
    int tolerance=0, toxicity=0, opportunity=0;
    bool operator==(const BioLine&) const = default;
};

struct HabitatBand {
    std::uint64_t mask=0;
    int area=0, sunPermille=1000;
    Triplet liquid{};
    int founderQuota=-1; // nonnegative reserves chemical recruitment for a local origin
    int chemicalPermille=-1;
    int phosphorusPermille=-1; // -1 uses the global box
};
struct Habitats {
    int tick=0;
    std::array<HabitatBand,64> cells{}; // land north to south, then ocean
};
struct RegionalLife {
    std::array<int,64> toNorth{}, toSouth{}; // gross photo migration by source
    std::array<std::array<int,4>,64> progress{};
    std::array<int,64> introduced{};
    // Counts of occupied (region, mobile guild) pairs, then whole individuals.
    int pathPairs=0, overCapacityPairs=0, eligiblePairs=0, grossMoved=0;
    int firstRegion=0, moved=0, founded=0, lost=0, occupied=0, arrivals=0;
};

struct Biochemistry {
    // Water/light, water/chemical, ammonia, methane. Ecology owns all counts.
    std::array<BioLine,4> lines{};
    lib::mechanics::EcologyState ecology;
    int photoActivity=0;
    bool regional=false;
    RegionalLife local{};
    FoodWeb web{};
};

void advanceRegionalLife(Biochemistry& state,const BioInputs& input,int tick,
                         const Habitats& sites,int migrationPermille,
                         int feedingPermille=0,int herbivorePermille=0,
                         int predatorPermille=0,int defensePermille=0,int founderLimit=-1);
void advanceBiochemistry(Biochemistry& state,const BioInputs& input,int tick);
int bioCount(const Biochemistry& state,int i);
} // namespace aiverse::genesis
