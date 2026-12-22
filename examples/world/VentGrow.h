#pragma once
// What a worker makes for Vents.h: its places, and the record of the smoke under the name kGasTape. No renderer.
#include "../planet/VentPlaces.h"
#include "GasGrow.h"

namespace genesis::world {
inline void growVentTile(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) { if (t==kGasTape) growGas(out); else planet::growVents(s,t,out); }
} // namespace genesis::world
