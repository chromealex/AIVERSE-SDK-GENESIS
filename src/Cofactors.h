#pragma once

namespace aiverse::genesis {
struct Cofactors {
    int photo=1000, aerobic=1000;
};

// Inputs are accessible Mg and Fe stocks in the reference box (mmol of atoms).
// Output indices are 0..1000. This query never withdraws from either inventory.
Cofactors cofactors(int magnesiumMmol,int ironMmol);
} // namespace aiverse::genesis
