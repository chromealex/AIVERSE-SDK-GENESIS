#pragma once
// Written by tools/world/metro_nodes.py out of src/Metro.h: where many go in Verna's city. Not to be edited by hand.
namespace genesis::world::abode::grown {
/// The node of every square of 1040 m, from the south to the north and from the west to the east: 0 what every quarter has, 1 a centre, 2 one of the great ones, where 562112 come a day at the most.
inline constexpr int kMetro=6, kRank[kMetro][kMetro]{
    {0,0,0,1,1,2},
    {0,0,0,0,0,0},
    {0,0,0,0,0,0},
    {0,2,0,1,0,1},
    {0,1,0,0,1,0},
    {0,0,1,0,1,0}};
/// Of all houses so many have no windows, of all plots so many are one great room.
inline constexpr double kDull=0.1045, kGreat=0.0071;
} // namespace genesis::world::abode::grown
