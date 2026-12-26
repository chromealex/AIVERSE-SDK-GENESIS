#pragma once
// Written by tools/world/ride_told.cpp out of src/Ride.h: what the people of Verna ride. Not to be edited by hand.
#include "../../src/Ride.h"
namespace genesis::world::abode::grown {
/// Of a hundred ways so many go through the air, in tubes below the ground, on foot; how far one is, metres; how many ride in a craft, the seconds one keeps its place taken, metres of the place.
inline constexpr double kAir=8.99819, kBelow=90.9107, kFoot=0.00114795, kFar=48045.8, kRiders=1.27286, kLands=37.6414, kBerth=14.312;
/// Craft over a km2 between the towers in the thickest hour, in so many heights, metres apart, from so many metres up; the same over the towers.
inline constexpr double kLow[4]{79.9419,8,16.528,100}, kHigh[4]{115.089,3,19.0394,430};
/// The craft there are most of, and what share of all in the air.
struct Flown { aiverse::genesis::ride::Ride r; double share; };
inline const std::vector<Flown>& craft() { using aiverse::genesis::ride::Hold; static const std::vector<Flown> all=[] { std::vector<Flown> o; const auto add=[&](Hold h, int seats, int abreast, double mps, double l, double w, double hi, double nose, int blades, int across, double blade, double arm, bool ring, double span, double chord, double gas, bool over, double share) { aiverse::genesis::ride::Ride r; r.can=true; r.way=aiverse::genesis::ride::Way::Open; r.hold=h; r.seats=seats; r.abreast=abreast; r.mps=mps; r.longM=l; r.wideM=w; r.highM=hi; r.nose=nose; r.blades=blades; r.across=across; r.bladeM=blade; r.armM=arm; r.ring=ring; r.spanM=span; r.chordM=chord; r.gasM3=gas; r.over=over; o.push_back({r,share}); };
    add(Hold(3),2,1,83.2,1.83,0.60,1.19,0.57,6,2,4.71,2.94,false,4.69,0.26,0,true,0.440);
    add(Hold(3),2,1,84.5,1.81,0.60,1.19,0.55,6,2,4.41,2.77,false,4.39,0.24,0,false,0.272);
    add(Hold(3),2,1,82.5,1.86,0.60,1.19,0.61,6,2,4.98,3.09,false,5.04,0.28,0,true,0.173);
    add(Hold(3),1,1,67.5,1.50,0.60,1.19,0.97,6,2,3.77,2.41,false,4.56,0.25,0,false,0.114);
    return o; }(); return all; }
} // namespace genesis::world::abode::grown
