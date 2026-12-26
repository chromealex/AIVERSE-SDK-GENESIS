#pragma once
// GENESIS, lumber: the plants that a planet has chosen (Verdure.h, by way of Fodder.h) as the wood its people build of.
//
//   nation::Ground g=...; lumber::grown(g,belt); const auto place=shelter::place(g);      // before place() and means::of()
//
// From there on poles, beams, boards, wattle and living walls are of that wood: Place::walls, Place::timber, Place::hollow (Shelter.h), trunks and poles in Poles.h, how fast a living stem thickens in Woods.h.
// Nothing is reckoned here a second time: density, stiffness and strength are those of Verdure.h.
#include "Craftwork.h"
#include "Fodder.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::lumber {
/// Thinner than this at the foot is no trunk but a stalk: one hand holds it, and nothing that stands on it carries a floor.
inline constexpr double kTrunkM=.05;
/// And lighter than this, dry, it is no wood but cells that only their water keeps firm (Verdure.h, foam()).
inline constexpr double kWood=150;
inline bool woody(const fodder::Belt& b) { return b.trunkM>=kTrunkM && b.trunkDense>=kWood; }
/// sizes: take also how tall and thick they stand and how much of the ground they cover; without it only what the wood is.
inline void grown(nation::Ground& g, const fodder::Belt& b, bool sizes=true) {
    if (woody(b)) { g.woodDense=b.trunkDense; g.woodStiffPa=b.trunkStiffPa; g.woodStrongPa=b.trunkStrongPa; g.woodHollow=std::clamp(b.trunkHollow,0.,.95); g.ribs=false; }
    if (sizes) { g.trees=woody(b) ? std::clamp(b.forest,0.,1.) : 0; g.treeM=std::max(0.,b.tallM); g.footM=b.trunkM; } }
/// The place of verdure::World whose air is nearest to where they live, by warmth and by the logarithm of the rain; belts lie in the same order. -1: no land.
template<class Places> int nearest(const Places& places, double warmC, double rainMm) {
    int best=-1; double least=1e18; for (std::size_t i=0;i<places.size();++i) { const auto& p=places[i]; if (int(p.ground)!=0) continue; const double T=(p.C-warmC)/10, R=std::log2(std::max(p.rain,20.)/std::max(rainMm,20.)), d=T*T+R*R; if (d<least) { least=d; best=int(i); } } return best; }
} // namespace aiverse::genesis::lumber
