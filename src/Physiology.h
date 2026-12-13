#pragma once
#include "Origins.h"
#include "Movement.h"
#include "Organs.h"

namespace aiverse::genesis {

struct Mechanisms {
    bool organs=true, movement=true, feedback=true;
};

// Only the representative parent draws a meal. Candidate evaluations never mutate ECS.
struct MetabolicStep {
    int parentCount=0;
    OriginFeeding feeding=OriginFeeding::Absorb;
    Real food{}, base{}, net{};
    Movement movement{};
    OrganBudget organs{};
    Feedback meal{};
};

struct Physiology {
    Mechanisms enabled;
    MetabolicStep last{};
};

Entity foundPhysiology(World& world, Mechanisms enabled={});
// Call once after the matching biosphere step. The reserved meal is withdrawn
// by the next community tick, before its growth and predation.
void advancePhysiology(World& world, Entity id, Biosphere& b, const Planet& planet);
} // namespace aiverse::genesis
