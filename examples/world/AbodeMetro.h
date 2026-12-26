#pragma once
// Written by tools/world/metro_nodes.py out of src/Metro.h: where many go in Verna's city. Not to be edited by hand.
namespace genesis::world::abode::grown {
/// The node of every square of 1040 m, from the south to the north and from the west to the east: 0 what every quarter has, 1 a centre, 2 the great one, where 500001 come a day, 3 works, 4 what lies in their smoke.
inline constexpr int kMetro=6, kRanks=5, kRank[kMetro][kMetro]{
    {0,0,0,0,0,2},
    {4,0,0,0,0,0},
    {3,0,0,0,0,3},
    {4,0,0,0,0,0},
    {0,0,0,1,0,0},
    {0,0,0,0,0,0}};
/// What a m2 of floor is worth there against the middle one, 0, 100 .. 700 m from the node. What share of the houses has no windows, and what share of the ground is built on, against the middle.
inline constexpr double kDear[kRanks][8]{{0.977,0.981,0.981,0.983,0.986,0.992,0.997,0.996},{0.990,0.994,1.000,1.008,1.002,1.000,1.001,1.013},{2.170,2.126,2.059,1.944,1.766,1.525,1.305,1.159},{1.144,1.180,1.185,1.162,1.098,1.022,0.971,0.956},{0.632,0.657,0.688,0.701,0.726,0.745,0.770,0.814}};
inline constexpr double kBlinds[kRanks]{0.053,0.054,0.006,0.590,0.129}, kFull[kRanks]{0.984,1.000,1.000,1.000,0.497};
/// Of all plots so many are one great room.
inline constexpr double kGreat=0.007;
} // namespace genesis::world::abode::grown
