#pragma once
#include <cstdint>

namespace aiverse::genesis {

struct DarkAllocation {
    int fixed=0, reduced=0, carry=0, reservedAir=0;
};

struct ElementStock {
    int c=0, h=0, o=0; // mmol of atoms
    bool operator==(const ElementStock&) const = default;
};

// A finite reference box. Only O2 uses the atmospheric normalization,
// 1 mmol of O2 per 10^6 mmol of reference gas = 1 ppm.
struct Redox {
    int tick=0;
    int oxygenPpm=0, carbonDioxide=0, hydrogen=0, methane=0, water=0, carbon=0;
    int fixed=0, oxidized=0, reduced=0; // last turnover in mmol of carbon
    int chemoFixed=0, fixationCarry=0, dissolvedOxygenMmol=0;
    int lightJ=0, storedJ=0, dissipatedJ=0, anaerobicJ=0, aerobicJ=0;
    ElementStock initialElements{};
    std::int64_t initialPotentialJ=0, lightTotalJ=0, dissipatedTotalJ=0, workTotalJ=0;
    // Tagged off-atmosphere stocks. Oxygen is counted here once, as O2 equivalents.
    int geologicalOxygenMmol=0, rockCO2Mmol=0, buriedCMmol=0;
    int externalCO2Mmol=0;
    bool operator==(const Redox&) const = default;
};

ElementStock redoxElements(const Redox& box);
std::int64_t redoxPotentialJ(const Redox& box);
std::int64_t externalPotentialJ(const Redox& box);
Redox startRedox(int initialOxygenPpm=0,int carbonDioxide=400000,int hydrogen=40000,
                 int carbon=0,int methane=0,int water=0);
void advanceRedox(Redox& box,int lightPermille,int photoPermille,int aerobicPermille,
                  int tick,int photoCapacity=1000,int chemicalCapacity=20,int accessibleCarbon=-1,
                  int reservedHydrogen=0,int fixationPermille=0,bool dissolvedRespiration=false,
                  const DarkAllocation* allocated=nullptr);
} // namespace aiverse::genesis
