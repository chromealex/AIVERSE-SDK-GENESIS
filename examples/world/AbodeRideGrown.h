#pragma once
// Written by tools/world/ride_told.cpp out of src/Ride.h: what the people of Verna ride. Not to be edited by hand.
#include "../../src/Ride.h"
namespace genesis::world::abode::grown {
/// Of a hundred ways so many go through the air, in tubes below the ground, on foot; how far one is, metres; how many ride in a craft, the seconds one keeps its place taken, metres of the place.
inline constexpr double kAir=2.75806, kBelow=97.0147, kFoot=0.00223914, kFar=38535.5, kRiders=1.13175, kLands=36.8677, kBerth=13.149;
/// Craft over a km2 between the towers in the thickest hour, in so many heights, metres apart, from so many metres up; the same over the towers.
inline constexpr double kLow[4]{95.9954,8,16.0625,100}, kHigh[4]{0,0,0,0};
/// The craft there are most of, and what share of all in the air.
struct Flown { aiverse::genesis::ride::Ride r; double share; };
inline const std::vector<Flown>& craft() { using aiverse::genesis::ride::Hold; static const std::vector<Flown> all=[] { std::vector<Flown> o; const auto add=[&](Hold h, int seats, int abreast, double mps, double l, double w, double hi, double nose, int blades, int across, double blade, double arm, bool ring, double span, double chord, double gas, bool over, double share) { aiverse::genesis::ride::Ride r; r.can=true; r.way=aiverse::genesis::ride::Way::Open; r.hold=h; r.seats=seats; r.abreast=abreast; r.mps=mps; r.longM=l; r.wideM=w; r.highM=hi; r.nose=nose; r.blades=blades; r.across=across; r.bladeM=blade; r.armM=arm; r.ring=ring; r.spanM=span; r.chordM=chord; r.gasM3=gas; r.over=over; o.push_back({r,share}); };
    add(Hold(3),2,1,66.1,1.68,0.60,1.19,0.40,6,2,4.56,2.85,false,5.72,0.32,0,false,0.439);
    add(Hold(3),1,1,64.7,1.49,0.60,1.19,0.96,6,2,3.78,2.42,false,4.78,0.27,0,false,0.422);
    add(Hold(3),1,1,54.0,1.28,0.60,1.19,0.72,6,2,3.17,2.08,false,5.00,0.28,0,false,0.118);
    add(Hold(3),1,1,43.6,1.09,0.60,1.19,0.49,8,2,2.75,1.84,false,6.15,0.35,0,false,0.021);
    return o; }(); return all; }
} // namespace genesis::world::abode::grown
