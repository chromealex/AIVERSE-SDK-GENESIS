#pragma once
#include "Core20Types.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace aiverse::genesis::core20::interior {

// GPU-TWIN: exempt — scalar validation of one source receipt per decision.
// Values are proposals. Only the coordinator writes the ECS state.
struct InteriorReceipt {
    I debitJ, creditJ, lossJ, unusedJ, remainingJ;
    bool operator==(const InteriorReceipt&) const = default;
};

[[nodiscard]] constexpr I interiorOffer(I remainingJ, I limitJ) {
    if (remainingJ < 0 || limitJ < 0)
        throw std::invalid_argument("C14 source");
    return std::min(remainingJ, limitJ);
}

// The ceiling applies to the complete decision window, irrespective of substeps.
[[nodiscard]] inline I chemical(const State& s) {
    return interiorOffer(s.chemical_J, 20);
}

// Synthetic M19 channel only. Do not spend the unused part of the window.
[[nodiscard]] constexpr InteriorReceipt interiorSettle(I remainingJ,
        I availableJ, I creditJ, I lossJ) {
    if (availableJ < 0 || availableJ > remainingJ || creditJ < 0 ||
        creditJ > availableJ || lossJ < 0 || lossJ > availableJ - creditJ)
        throw std::invalid_argument("C14 overdraw");
    const auto debit = creditJ + lossJ;
    return {debit, creditJ, lossJ, availableJ - debit, remainingJ - debit};
}

// The loss is already part of ledgerHeatJ. otherHeatJ excludes this one source.
[[nodiscard]] constexpr bool interiorMatches(const InteriorReceipt& r,
        I ledgerDebitJ, I ledgerHeatJ, I otherHeatJ) noexcept {
    return r.debitJ == ledgerDebitJ && r.creditJ >= 0 && r.lossJ >= 0 &&
           r.debitJ >= r.creditJ && r.debitJ - r.creditJ == r.lossJ &&
           r.remainingJ >= 0 && r.unusedJ >= 0 && r.unusedJ <= r.remainingJ &&
           otherHeatJ >= 0 && ledgerHeatJ >= otherHeatJ && ledgerHeatJ - otherHeatJ == r.lossJ;
}

// Optional post-ledger cross-check before commit. At most two 10 J claims fit.
// Caller independently supplies maintenance, deaths and all non-chemical heat.
[[nodiscard]] inline InteriorReceipt reconcile(const State& s, const Step& step, I otherHeatJ) {
    const I available = chemical(s);
    if (step.offer.chemical_J != available)
        throw std::invalid_argument("C14 offer");
    I first = -1, debit = 0, credit = 0, heat = 0;
    for (const auto& c : step.batch.claims) {
        if (c.kind != "chemical") continue;
        if (c.actor < 0 || c.to != c.actor || c.actor == first || c.debit_J != 10 ||
            c.credit_J != 8 || c.heat_J != 2 || debit + 10 > available ||
            c.operationId != prefix(s) + "/C20/" + name(c.actor))
            throw std::invalid_argument("C14 claim");
        first = c.actor;
        debit += c.debit_J;
        credit += c.credit_J;
        heat += c.heat_J;
    }
    const auto r = interiorSettle(s.chemical_J, available, credit, heat);
    if (!interiorMatches(r, step.payment.chemicalDebit_J, step.payment.heat_J, otherHeatJ))
        throw std::invalid_argument("C14 ledger");
    return r;
}

// Distinct physical units. No conversion to synthetic credits or chemical work.
struct GeothermalTransfer {
    I deliveredMilliJ, remainingMilliJ;
};

[[nodiscard]] constexpr GeothermalTransfer geothermalTransfer(I remainingMilliJ,
        I fluxMilliWPerM2, I areaM2, I seconds) {
    if (remainingMilliJ < 0 || fluxMilliWPerM2 < 0 || areaM2 <= 0 || seconds <= 0)
        throw std::invalid_argument("C14 geothermal bounds");
    constexpr auto max = std::numeric_limits<I>::max();
    if (fluxMilliWPerM2 > max / areaM2 || fluxMilliWPerM2 * areaM2 > max / seconds)
        throw std::invalid_argument("C14 geothermal integral");
    const auto amount = std::min(remainingMilliJ, fluxMilliWPerM2 * areaM2 * seconds);
    return {amount, remainingMilliJ - amount};
}

} // namespace aiverse::genesis::core20::interior
