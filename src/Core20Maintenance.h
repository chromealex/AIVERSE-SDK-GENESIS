#pragma once
#include "Core20Types.h"
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis::core20::maintenance {

// GPU-TWIN: exempt — scalar validation of one bounded digital transaction.
// No stock, graph mutation, lottery or lookahead. All amounts are M19 accounting units.
inline constexpr int activeJ = 4, restJ = 1, switchJ = 1;
inline constexpr int bindJ = 20, newbornJ = 14, bindHeatJ = bindJ - newbornJ;

struct Cost {
    int upkeepJ, transitionJ, paidJ, deathHeatJ;
    std::int64_t remainingJ;
    bool dead, sleeping;

    constexpr bool canRequestBirth() const {
        return !dead && !sleeping && remainingJ >= bindJ;
    }
};

[[nodiscard]] constexpr Cost quote(std::int64_t openingJ, bool wasAsleep, bool sleep) {
    if (openingJ < 0) throw std::invalid_argument("negative personal reserve");
    const int upkeep = sleep ? restJ : activeJ;
    const int change = wasAsleep == sleep ? 0 : switchJ;
    const int due = upkeep + change;
    if (openingJ < due) return {upkeep, change, 0, int(openingJ), 0, true, sleep};
    return {upkeep, change, due, 0, openingJ - due, false, sleep};
}

// C17 calls this for every opening node in C7 order, including failed upkeep.
// A paid fee is never a bind grant. C4 settles only C20's accepted requests.
[[nodiscard]] inline Fee authorize(const Node& node, const Choice& choice) {
    if (node.id < 0 || node.id != choice.actor || node.energy_J > 100)
        throw std::invalid_argument("invalid maintenance opening");
    const auto cost = quote(node.energy_J, node.sleep, choice.sleep);
    return Fee{node.id, cost.paidJ, cost.dead};
}

enum class BirthClaim { absent, pending, lost, accepted };
enum class Reason { dead, asleep, energy, matter, noRequest, eligible, queue, paid };

struct BirthCost {
    Reason reason;
    int debitJ = 0, childJ = 0, heatJ = 0;
};

// freeAtOpening refers to the requested lot before any matching or release.
// The caller supplies C20's result. A repeated quote cannot post a second debit.
[[nodiscard]] constexpr BirthCost birth(const Cost& cost, bool freeAtOpening, BirthClaim claim) {
    const Reason block = cost.dead ? Reason::dead : cost.sleeping ? Reason::asleep :
        !cost.canRequestBirth() ? Reason::energy : !freeAtOpening ? Reason::matter :
        Reason::eligible;
    if (block != Reason::eligible) {
        if (claim == BirthClaim::accepted || claim == BirthClaim::lost)
            throw std::invalid_argument("impossible birth receipt");
        return {block};
    }
    switch (claim) {
        case BirthClaim::absent: return {Reason::noRequest};
        case BirthClaim::pending: return {Reason::eligible};
        case BirthClaim::lost: return {Reason::queue};
        case BirthClaim::accepted: return {Reason::paid, bindJ, newbornJ, bindHeatJ};
    }
    throw std::invalid_argument("unknown birth receipt");
}

} // namespace aiverse::genesis::core20::maintenance
