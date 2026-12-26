#pragma once
// GENESIS, where they get on and off what they ride (docs/metro.md). Nothing is told: a line's stops stand as far apart as src/Ride.h found best, and so do the places where those gather who share a cabin; whatever comes down out of the air needs the ground
// or the deck it stands on for as long as it stands there, and near a stop a m2 of floor is worth more by the walk it saves.
//
//   const auto s=stops::of(ride::town(place),place);      // s.everyM, s.lines, s.padsM2
//   stops::saves(s,place,metres)                          // hours a year for a m2 of floor so far from the stop, against the mean place; over a town it comes to nothing
#include "Ride.h"

namespace aiverse::genesis::stops {
/// everyM: metres between two stops of a line; lines: share of all ways that begin with a walk to a stop; padsM2: ground or deck for those that stand there in the thickest hour, m2 to a km2; pad: one of them, metres across.
/// tubes: share of the ways that go below the ground; bore: metres across the widest tube; shaftH: hours a year a way down costs.
struct Stops { double everyM=0, lines=0, padsM2=0, pad=0, tubes=0, bore=0, shaftH=0; };
/// How deep the tubes lie, as src/Ride.h has it.
inline constexpr double kDeepM=18;
inline Stops of(const ride::Town& t, const ride::Place& p) {
    Stops s; const double thickest=p.perM2*p.trips*ride::kPeak/3600; double n=0, pads=0; for (const auto& b:t.bands) for (std::size_t i=0;i<b.best.size();++i) { const auto& r=b.best[i]; const double q=b.share*b.takes[i]; if (q<=0) continue; n+=q; if (r.use==ride::Use::Line) { s.lines+=q; s.everyM+=q*r.lineM; } if (r.use==ride::Use::Same && r.gatherM>0) { s.lines+=q; s.everyM+=q*r.gatherM*2/3/.38; }
        if (r.way==ride::Way::Tube) { s.tubes+=q; s.bore=std::max(s.bore,std::hypot(r.wideM,r.highM)+.5); }
        if (r.way==ride::Way::Open && r.hold!=ride::Hold::Body) { const double go=2*q*thickest/r.full*1e6, stood=go*r.standS; /* once where it sets off, once where it comes down */ s.padsM2+=stood*r.berthM*r.berthM; s.pad+=q*r.berthM; pads+=q; } }
    if (s.lines>0) s.everyM/=s.lines; if (n>0) { s.lines/=n; s.tubes/=n; } if (s.tubes>0) s.shaftH=kDeepM*p.tubeHours*(.35+.65*s.bore*s.bore/9); if (pads>0) s.pad/=pads; return s;
}
/// Who lives d from a stop walks d there and d back, on so many of the days' ways as go by line. An hour on foot counts a fifth more, as in Ride.h. The mean of the distance over a field of stops E apart is .38 E.
inline double saves(const Stops& s, const ride::Place& p, double d) { if (s.everyM<=0) return 0; const double hours=p.trips*365*s.lines*1.2/std::max(p.walkMps,.1)/3600/std::max(p.roomM2,1.); return hours*(.38*s.everyM-std::min(d,s.everyM)); }
/// Ways down to the tubes, how many to a m2 of ground on which so many ways a year begin or end: each costs its shaft, and the more there are the shorter the walk, .38 of the distance between two. Least of both together.
inline double ways(double tubes, double shaftH, double walkMps, double endsM2) { if (shaftH<=0 || tubes<=0 || endsM2<=0) return 0; const double walk=endsM2*tubes*.38*1.2/std::max(walkMps,.1)/3600; return dmath::exp(2./3*dmath::log(walk/(2*shaftH))); }
} // namespace aiverse::genesis::stops
