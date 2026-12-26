#pragma once
// GENESIS, how much air goes through a hollow with openings at several heights, by warmth and by wind. It knows nothing of houses: a room, a burrow, a mound. No engine, no files.
//
// Checked against what is measured: openings at one height hardly move air in a calm, two at different heights do, with the root of the height between them; a higher end sucks more, as with
// the burrows of prairie dogs; in the mound of termites the air is driven by warmth more than by wind (King, Ocko, Mahadevan 2015, doi.org/10.1073/pnas.1423242112), through pores that are not told here.
#include "Shelter.h"
#include <vector>

namespace aiverse::genesis::breath {
/// How much air goes through a house, m3 a second: one room with openings at several heights. Warm air weighs less, so it presses out above and in below; wind presses in where it comes from, sucks at the sides, behind
/// and above, and blows harder the higher one goes. The pressure within is the one at which as much goes out as comes in. 
struct Hole { double z=0, m2=0; int side=0; };      // side: 0..3 towards +x, -x, +y, -y; 4 up
inline double through(const shelter::Place& p, const std::vector<Hole>& holes, double warmer) {
    if (holes.empty()) return 0; const double rho=p.airDense, lift=rho*p.gravity*warmer/(273+p.warmC+warmer); double all=0; for (int wind=0;wind<4;++wind) { double lo=1e9, hi=-1e9; const auto press=[&](const Hole& h) { const double v=p.windMps*dmath::pow(std::clamp(h.z,.5,40.)/10,.2), Cp=h.side==4 ? -.6 : h.side==wind ? .6 : h.side==(wind^1) ? -.3 : -.5; return lift*h.z-.5*rho*v*v*Cp; };      // how much the air within pushes outwards there, but for the pressure within
        for (const auto& h:holes) { const double q=press(h); lo=std::min(lo,q); hi=std::max(hi,q); } double out=0; for (int k=0;k<24;++k) { const double mid=(lo+hi)/2; double sum=0; out=0; for (const auto& h:holes) { const double q=press(h)-mid, go=.6*h.m2*std::sqrt(2*std::fabs(q)/rho); sum+=q>0 ? go : -go; if (q>0) out+=go; } (sum>0 ? lo : hi)=mid; } all+=out/4; } return all; }

} // namespace aiverse::genesis::breath
