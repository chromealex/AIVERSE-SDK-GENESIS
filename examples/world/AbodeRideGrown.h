#pragma once
// Written by tools/world/ride_told.cpp out of src/Ride.h: what the people of Verna ride. Not to be edited by hand.
#include "../../src/Ride.h"
namespace genesis::world::abode::grown {
/// Of a hundred ways so many go through the air, in tubes below the ground, on foot; how far one is, metres; how many ride in a craft, the seconds one keeps its place taken, metres of the place.
inline constexpr double kAir=4.4084, kBelow=94.8453, kFoot=0.01117, kFar=24114.9, kRiders=1, kLands=36.2587, kBerth=12.874;
/// Craft over a km2 between the towers in the thickest hour, in so many heights, metres apart, from so many metres up; the same over the towers.
inline constexpr double kLow[4]{184.477,14,19.6885,100}, kHigh[4]{0,0,0,0};
/// The craft there are most of, and what share of all in the air.
struct Flown { aiverse::genesis::ride::Ride r; double share; };
inline const std::vector<Flown>& craft() { using aiverse::genesis::ride::Hold; static const std::vector<Flown> all=[] { std::vector<Flown> o; const auto add=[&](Hold h, int seats, int abreast, double mps, double l, double w, double hi, double nose, int blades, int across, double blade, double arm, bool ring, double span, double chord, double gas, bool over, double share) { aiverse::genesis::ride::Ride r; r.can=true; r.way=aiverse::genesis::ride::Way::Open; r.hold=h; r.seats=seats; r.abreast=abreast; r.mps=mps; r.longM=l; r.wideM=w; r.highM=hi; r.nose=nose; r.blades=blades; r.across=across; r.bladeM=blade; r.armM=arm; r.ring=ring; r.spanM=span; r.chordM=chord; r.gasM3=gas; r.over=over; o.push_back({r,share}); };
    add(Hold(3),1,1,43.4,1.61,0.74,1.50,0.69,12,4,2.73,4.90,false,8.75,0.50,0,false,0.545);
    add(Hold(3),1,1,45.2,1.76,0.74,1.50,0.84,12,4,2.85,5.09,false,8.93,0.50,0,false,0.296);
    add(Hold(3),1,1,47.3,1.67,0.74,1.50,0.75,10,2,2.64,1.85,false,7.34,0.43,0,false,0.126);
    add(Hold(2),1,1,26.2,1.60,0.74,1.50,0.69,16,4,1.75,3.28,false,0.00,0.00,0,false,0.033);
    return o; }(); return all; }
} // namespace genesis::world::abode::grown
