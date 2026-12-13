#pragma once
#include "Epoch.h"
#include "libraries/include/aiverselib/mechanics/Ecology.h"

namespace aiverse::genesis {

struct AlternativeLine {
    int extinctAt=-1;
    Real investment{}; // Mean fraction invested in capturing the local resource.
    std::array<Real,7> shares{};
    bool operator==(const AlternativeLine&) const = default;
};

struct Alternatives {
    std::array<AlternativeLine,nicheCount> lines{};
    // Only the engine ecology state owns counts, fractional carry and the clock.
    lib::mechanics::EcologyState ecology;
};

// Environmental opportunity before competitors claim their share, in [0,1].
Real nicheEnergy(const Conditions& conditions,int i);
int alternativeCount(const Alternatives& state,int i);
// tick starts at 1. Birth events admit a founder population once per niche.
LifeFlux advanceAlternatives(Alternatives& state,const Conditions& conditions,
                             NicheEvents births,int tick);

} // namespace aiverse::genesis
