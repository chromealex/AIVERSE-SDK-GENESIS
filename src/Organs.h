#pragma once
#include "Origins.h"

namespace aiverse::genesis {

// Class i invests i/6 in a function above the founder's baseline.
struct Organs {
    using Shares = std::array<Real,7>;
    Shares digestion{Real::fromInt(1)};
    Shares exchange{Real::fromInt(1)};
    Shares transport{Real::fromInt(1)};
    bool operator==(const Organs&) const = default;
};

struct OrganBudget {
    Real gain, upkeep;
    Real digestion, exchange, transport; // Mean investments in [0,1].
    bool operator==(const OrganBudget&) const = default;
};

// Both calls take the same parental body, available food and movement demand.
// Only the population's owner advances these frequencies, once per surviving tick.
OrganBudget organBudget(const Organs&, const OriginForm&, const Planet&, const Habitat&,
                        Real food, Real oxygenDemand);
void advanceOrgans(Organs&, const OriginForm&, const Planet&, const Habitat&,
                   Real food, Real oxygenDemand);

} // namespace aiverse::genesis
