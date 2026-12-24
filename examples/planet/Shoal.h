#pragma once
// A place in the sea to dive at: warm, shallow enough for daylight at the bed, with room around.
#include "Tile.h"
#include <cmath>

namespace genesis::planet {

struct Shoal { Vec at{}; double bed=0; };      // where, and how many metres deep

/// The nearest such place to `from`. Rays go out from it all around the body. Where the coast is steep the belt of the right depth is narrower than any step
/// along a ray, so what is looked for is a step from too shallow to too deep: the right depth is somewhere on it. False: no warm sea with a shallow bed was met.
inline bool shoal(const Surface& s, Vec from, Shoal& out) {
    const double R=s.radius(), sea=s.sea(); if (!(sea>-1e5)) return false;
    constexpr int kRays=20; constexpr double kBed=17;
    const Vec e=normalize(cross(std::fabs(from.y)>.99 ? Vec{1,0,0} : Vec{0,1,0},from)), n=cross(from,e);
    const auto deep=[&](Vec d, double step) { return sea-s.height(d,step); };
    double before[kRays]; Vec was[kRays]; for (int k=0;k<kRays;++k) { was[k]=from; before[k]=deep(from,2); }
    int best=0, met=0;
    for (double far=1500;far<R*3.1;far*=1.055) for (int k=0;k<kRays;++k) {
        const double a=k*kPi*2/kRays, b=far/R; const Vec d=normalize(from*std::cos(b)+(e*std::cos(a)+n*std::sin(a))*std::sin(b));
        const double z=deep(d,2); Vec lo=was[k], hi=d; const double z0=before[k]; was[k]=d; before[k]=z;
        if ((z0<kBed)==(z<kBed) || std::fabs(latitude(d))>58) continue;
        if (z0>z) std::swap(lo,hi);
        for (int i=0;i<40 && length(hi-lo)*R>.5;++i) { const Vec m=normalize(lo+hi); (deep(m,2)<kBed ? lo : hi)=m; }
        const Vec at=normalize(lo+hi); const double bed=deep(at,2); if (bed<12 || bed>24 || s.warmth(at)<3 || std::fabs(latitude(at))>58) continue;      // a cliff has no such depth
        int open=0; for (int i=0;i<6;++i) { const double q=i*kPi/3, w=deep(normalize(at+(e*std::cos(q)+n*std::sin(q))*(120/R)),20); open+=w>7 && w<90; }
        if (open>best) { best=open; out={at,bed}; }
        if (best==6 || (++met>=24 && best>=3)) return true;
    }
    return best>=3;      // a narrow sea is better than none
}

} // namespace genesis::planet
