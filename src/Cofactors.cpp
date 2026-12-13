#include "Cofactors.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
// GPU-TWIN: exempt — two scalar lookups for one offline reference box.
Cofactors cofactors(int magnesiumMmol,int ironMmol) {
    constexpr int maxStock=10000000;
    if (magnesiumMmol<0 || magnesiumMmol>maxStock || ironMmol<0 || ironMmol>maxStock)
        throw std::invalid_argument("Expected accessible Mg and Fe stocks in 0..10000000 mmol");
    // Purely illustrative linear limitation, capped at the Earth scenario index.
    return {std::min(magnesiumMmol,1000),std::min(ironMmol,1000)};
}
} // namespace aiverse::genesis
