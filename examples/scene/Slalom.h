#pragma once
// Shared offline capture and headless fixture. Two opposite 60 degree arcs
// meet at t=0. Outside changes sides there, even while the body is banking.
#include "Footing.h"

namespace aiverse::genesis::scene {
inline float slalomYaw(float t) {
    return 1.04719755f*(footing::smooth(t/.4f+1)-footing::smooth(t/.4f));
}
}
