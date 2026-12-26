#pragma once
// GENESIS, fodder: what the plants of a planet are to all others: food by height, ways through the crowns, timber. Numbers only, on every belt of the planet, in SI units and dry weight.
// This header knows nothing of how plants come about; verdure::fodder_of() fills it (Verdure.h).
#include <array>
#include <cmath>

namespace aiverse::genesis::fodder {
inline constexpr int kReaches=4;
inline constexpr std::array<double,kReaches> kReachM{.1,1,4,1e9};          // up to which height, m: the four storeys of a mouth
/// Heat of burning, J a kg of dry matter (from memory: leaves and wood near 18 to 19 MJ, starch 17, seeds with some oil 21). How much of it a gut gets out is up to the gut.
inline constexpr double kLeafJ=18e6, kSeedJ=21e6, kFruitJ=17e6, kStoreJ=17e6, kWoodJ=19e6;

/// kg on a m2, and kg on a m2 in a year.
struct Reach { double leafKg=0, leafYear=0, seedYear=0, fruitYear=0; };
struct Belt {
    int ground=0, land=-1, kinds=0; double share=0;               // ground: 0 land, 1 wet shore, 2 shallow sea; land: index in herbarium::lands(), -1 for the sea; share: of the planet
    std::array<Reach,kReaches> at{};                              // by height; seeds and fruit hang where their plant ends
    double green=0, forest=0;                                     // m2 of green over a m2 of ground; share of the ground with more than one m2 of green above four metres
    double tallM=0, baseM=0, crownM=0;                            // the tallest kind that counts: height, where its crown begins, how wide it is
    double stems=0, stemGapM=1e9, crownGapM=1e9;                  // full-grown stems at least half as tall, on a m2; from stem to stem; between crowns, 0 where they touch
    double boughM=0, boughFootM=0;                                // its stoutest bough: length and thickness at the foot
    double trunkM=0, trunkHollow=0, trunkDense=0, trunkStiffPa=0, trunkStrongPa=0;       // its trunk: thickness at the foot, share of that which is pith or empty, dry kg/m3 of the wall, its stiffness and strength in bending
    double woodKg=0, woodYear=0;                                  // all stems, boughs and roots on a m2
    double storeKg=0, storeM=0;                                   // starch kept in the ground, kg a m2, and how deep the roots that hold it go
    double leafLma=0, leafN=0, leafPoison=0, seedKg=0;            // kg a m2 of leaf: tough ones are heavy; g of nitrogen a m2; share of poison; one seed, by the middle of the logarithm
};
/// Thickness of a bough so far from its tip: a beam that carries its load all along is as thick as the distance to the power of two thirds.
inline double thick(const Belt& b, double fromTipM) { if (b.boughM<=0 || fromTipM<=0) return 0; const double x=std::fmin(1.,fromTipM/b.boughM); return b.boughFootM*std::cbrt(x*x); }
/// What a bough bears there at its end, N, with nothing to spare.
inline double bears(const Belt& b, double fromTipM) { const double r=thick(b,fromTipM)/2; return fromTipM<=0 ? 0 : b.trunkStrongPa*3.14159265358979*r*r*r/4/fromTipM; }
} // namespace aiverse::genesis::fodder
