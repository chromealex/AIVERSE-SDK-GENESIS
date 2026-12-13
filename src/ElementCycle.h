#pragma once
#include "Elements.h"
#include <cstdint>

namespace aiverse::genesis {
// One independent, finite water compartment. Arrays use the same Z-1 order
// as Inventory. Stocks and last-step transfers are mmol of atoms.
struct ElementCycle {
    ElementAmounts mobile{}, deposited{}, settled{}, released{};
    ElementAmounts settlingCarry{}, releaseCarry{}; // thousandths of a mmol
    int mobileMmol=0, depositedMmol=0, settledMmol=0, releasedMmol=0;
    std::int64_t soluteMicromol=0;
    int waterActivityPermille=0, tick=0;
    bool operator==(const ElementCycle&) const = default;
};

// Only unreserved accessible stocks may enter this cycle. Inaccessible atoms,
// minerals, solvents and atoms allocated to other reactions stay outside.
ElementCycle startElementCycle(const ElementAmounts& residual);
bool cycleConserved(const ElementCycle& cycle,const ElementAmounts& residual);
// Maps are per element, 0..1000. The solute map is explicitly assumed
// particle equivalents per thousand mobile atoms, not intrinsic solubility.
void advanceElementCycle(ElementCycle& cycle,const ElementAmounts& settling,
                         const ElementAmounts& release,const ElementAmounts& solute,
                         int waterMmol,int tick);
} // namespace aiverse::genesis
