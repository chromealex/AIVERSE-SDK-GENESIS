#pragma once
// The dust between the planets as numbers: how bright the zodiacal light is for an eye anywhere in the Solar System. No drawing here (Zodiac.h does it),
// so that a test can hold it against what was measured (zodiac_check.cpp). Lengths in astronomical units, axes of the ecliptic, light in S10: suns-coloured
// stars of the tenth magnitude in a square degree, the unit of the tables.
//
// The cloud is a fan around the ecliptic, r^-1.3 as Helios measured from .3 to 1 au (Leinert et al. 1981), and beyond the asteroid belt there is
// next to none (Pioneer 10, Hanner et al. 1974). A grain throws most light onwards and some back (the three terms of Hong 1985): that is why the sky
// opposite the Sun has a glow, the gegenschein. The other numbers were fitted to the table of Leinert et al. 1998 (the sky of the Earth at 500 nm): mean difference 7 %;
// only the darkest place, the pole of the ecliptic, comes out half as bright again, and Zodiac.h takes that even part away.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world::dust {
using planet::Vec; using planet::dot; using planet::length;

inline constexpr double kScale=4853.6, kSlope=1.3, kFan=2.5324, kSharp=.8968;
inline constexpr double kInner=.05, kOuter=3, kEdge=4;       // au: no grain lives nearer than two of the first; from the second to the third the cloud ends

inline double phase(double c) {
    constexpr double g[3]{.66183,-.20,-.81}, w[3]{.47533,.51050,.01417}; double sum=0;
    for (int i=0;i<3;++i) sum+=w[i]*(1-g[i]*g[i])/std::pow(1+g[i]*g[i]-2*g[i]*c,1.5);
    return sum/(4*planet::kPi);
}
/// eye: from the Sun; d: a direction, unit.
inline double light(Vec eye, Vec d, int steps=48) {
    const double along=dot(eye,d), off=std::max(dot(eye,eye)-along*along,1e-6), reach=off<kEdge*kEdge ? std::sqrt(kEdge*kEdge-off) : 0;
    const double from=std::max(along,-reach); if (from>=reach) return 0;
    // Steps are short where the way passes the Sun.
    const double h=std::sqrt(off), a=std::asinh(from/h), b=std::asinh(reach/h), step=(b-a)/steps; double sum=0;
    for (int i=0;i<steps;++i) {
        const double v=a+(i+.5)*step, s=h*std::sinh(v); const Vec p=eye+d*(s-along); const double r=std::max(length(p),1e-4); if (r<kInner) continue;
        const double end=std::clamp((r-kOuter)/(kEdge-kOuter),0.,1.);
        const double n=std::pow(r,-kSlope-2)*std::exp(-kFan*std::pow(std::fabs(p.z)/r,kSharp))*std::min((r-kInner)/kInner,1.)*(1-end*end*(3-2*end));
        sum+=n*phase(-dot(p,d)/r)*h*std::cosh(v)*step;
    }
    return kScale*sum;
}

} // namespace genesis::world::dust
