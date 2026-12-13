#pragma once
#include "Solvents.h"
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

struct Biochemistry {
    // Water/light, water/chemical, ammonia, methane. Ecology owns all counts.
    std::array<BioLine,4> lines{};
    lib::mechanics::EcologyState ecology;
    int photoActivity=0;
};

void advanceBiochemistry(Biochemistry& state,const BioInputs& input,int tick);
int bioCount(const Biochemistry& state,int i);
} // namespace aiverse::genesis
