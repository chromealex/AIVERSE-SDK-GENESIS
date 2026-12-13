#pragma once
#include "Habitat.h"
#include "libraries/include/aiverselib/mechanics/Ecology.h"

namespace aiverse::genesis {

// A slot keeps its identity after extinction. Generation zero is the founding.
struct CommunityLine {
    int id=0, parent=0, born=0, died=-1, photoPermille=500;
    bool operator==(const CommunityLine&) const = default;
};

struct Community {
    Real producers{}, grazers{}, predators{}, recyclers{}, photoShare{}, diversity{};
    int alive=0, branches=0, extinct=0, used=0;
    std::array<CommunityLine,12> lines{};
    // Only the engine ecology state owns counts and fractional carry.
    lib::mechanics::EcologyState ecology;
    int detritus=0;
};

Community founders();
int communityCount(const Community& community, int id);
void advanceCommunity(Community& community, const Habitat& habitat, const Cell& cell, int tick);
} // namespace aiverse::genesis
