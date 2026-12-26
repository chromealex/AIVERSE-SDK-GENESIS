#pragma once
// Written by tools/world/ride_told.cpp out of src/Ride.h: what the people of Verna ride. Not to be edited by hand.
#include "../../src/Ride.h"
namespace genesis::world::abode::grown {
/// Of a hundred ways so many go through the air, in tubes below the ground, on foot; how far one is, metres; how many ride in a craft, the seconds one keeps its place taken, metres of the place.
inline constexpr double kAir=5.71705, kBelow=94.1707, kFoot=0.00122111, kFar=48045.8, kRiders=1.16082, kLands=37.0548, kBerth=13.7134;
/// Craft over a km2 between the towers in the thickest hour, in so many heights, metres apart, from so many metres up; the same over the towers.
inline constexpr double kLow[4]{144.354,14,16.5229,100}, kHigh[4]{120.034,2,17.0908,430};
/// The craft there are most of, and what share of all in the air.
struct Flown { aiverse::genesis::ride::Ride r; double share; };
inline const std::vector<Flown>& craft() { using aiverse::genesis::ride::Hold; static const std::vector<Flown> all=[] { std::vector<Flown> o; const auto add=[&](Hold h, int seats, int abreast, double mps, double l, double w, double hi, double nose, int blades, int across, double blade, double arm, bool ring, double span, double chord, double gas, bool over, double share) { aiverse::genesis::ride::Ride r; r.can=true; r.way=aiverse::genesis::ride::Way::Open; r.hold=h; r.seats=seats; r.abreast=abreast; r.mps=mps; r.longM=l; r.wideM=w; r.highM=hi; r.nose=nose; r.blades=blades; r.across=across; r.bladeM=blade; r.armM=arm; r.ring=ring; r.spanM=span; r.chordM=chord; r.gasM3=gas; r.over=over; o.push_back({r,share}); };
    add(Hold(3),1,1,74.6,1.58,0.60,1.19,1.07,6,2,4.15,2.62,false,4.49,0.25,0,true,0.464);
    add(Hold(3),2,1,76.8,1.71,0.60,1.19,0.43,6,2,4.54,2.84,false,4.91,0.27,0,false,0.352);
    add(Hold(3),1,1,66.5,1.44,0.60,1.19,0.91,6,2,3.69,2.37,false,4.56,0.25,0,false,0.152);
    add(Hold(3),1,1,59.3,1.31,0.60,1.19,0.75,8,2,2.91,1.93,false,4.73,0.26,0,false,0.033);
    return o; }(); return all; }
} // namespace genesis::world::abode::grown
