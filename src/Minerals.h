#pragma once
#include "Elements.h"

namespace aiverse::genesis {

// Atoms reserved in rock equivalents, in mmol. Leaves available unmodified.
ElementAmounts mineralBound(const ElementAmounts& available,int rockPermille);

} // namespace aiverse::genesis
