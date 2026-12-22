#pragma once
// Radius against mass for solid and water planets: the one rule the climate
// (Exoplanet.h: how much water a density calls for) and the `water` key
// (ExoplanetWater.h) both use, so that one reply never holds two answers.
//
// A density has no single reading. A planet a little larger than rock of
// Earth's make-up either holds water or has less iron: the TRAPPIST-1 planets
// fit a dry rock with 21 % iron as well as Earth's core under 3-6 % of water
// (Agol et al. 2021, their section 6). So water is *needed* only where rock
// without any iron core is still too small (neededWater()); short of that the
// density *allows* the share shareAt() gives over an Earth-like core.
// Doubles with DetMath only: same bits everywhere.
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace aiverse::genesis::exoplanet::interior {
inline double cube(double x) { return x*x*x; }

// Zeng et al. (2016) Table 2: radii (Earth's) at 0.125 .. 32 Earth masses, a
// factor 2 apart. Iron shares 0 (rock), 20, 25, 30, 50, 100 %; water 0, 25, 50, 100 %.
inline constexpr int masses=9;
inline constexpr double ironShare[6]={0,0.20,0.25,0.30,0.50,1};
inline constexpr double ironR[6][masses]={
    {0.580,0.711,0.872,1.067,1.30,1.57,1.88,2.22,2.58},
    {0.558,0.685,0.840,1.026,1.25,1.50,1.79,2.11,2.45},
    {0.553,0.679,0.832,1.016,1.23,1.49,1.77,2.08,2.42},
    {0.547,0.672,0.823,1.005,1.22,1.47,1.75,2.06,2.38},
    {0.523,0.645,0.789,0.961,1.164,1.40,1.66,1.94,2.25},
    {0.445,0.550,0.676,0.823,0.990,1.176,1.38,1.59,1.82}};
inline constexpr double waterShare[4]={0,0.25,0.50,1};
inline constexpr double waterR[4][masses]={
    {0.580,0.711,0.872,1.067,1.30,1.57,1.88,2.22,2.58},
    {0.649,0.793,0.969,1.182,1.44,1.74,2.07,2.45,2.85},
    {0.697,0.851,1.039,1.270,1.54,1.85,2.21,2.61,3.04},
    {0.776,0.952,1.163,1.410,1.71,2.05,2.45,2.90,3.36}};
inline constexpr double earthIron=0.325;       // Earth's core share of its mass
inline constexpr double earthOcean=2.3e-4;     // Earth's oceans over its mass

// One composition's radius at a mass: linear in log R over log M, the end
// slopes carried on outside the table.
template<std::size_t N>
inline double curve(const double (&t)[N][masses],const double (&shares)[N],double share,double mass) {
    const double x=dmath::log(mass)/0.69314718055994531+3;
    const int i=std::clamp(int(std::floor(x)),0,masses-2);
    std::size_t k=0;
    while (k+2<N && share>shares[k+1]) ++k;
    const double w=std::clamp((share-shares[k])/(shares[k+1]-shares[k]),0.0,1.0);
    auto at=[&](std::size_t row) { const double a=dmath::log(t[row][i]); return dmath::exp(a+(x-i)*(dmath::log(t[row][i+1])-a)); };
    return at(k)+w*(at(k+1)-at(k));
}
// Radius of a planet with `iron` of its solid part iron and `water` of its
// mass water. The table's water planets have rock below; an iron core takes
// away the volume it takes from a dry planet, in proportion to the solid part
// (an assumption; exact where either share is 0).
inline double radius(double mass,double iron,double water) {
    const double rock=curve(ironR,ironShare,0,mass), core=curve(ironR,ironShare,iron,mass);
    return std::cbrt(cube(curve(waterR,waterShare,water,mass))-(1-water)*(cube(rock)-cube(core)));
}
// The mass at which this composition has the radius (radius grows with mass).
inline double massAt(double r,double iron,double water) {
    double lo=0.01, hi=200;
    for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); if (radius(m,iron,water)<r) lo=m; else hi=m; }
    return std::sqrt(lo*hi);
}
// The water share that explains mass and radius over a solid part with this
// iron: 0 when none is needed, 1 when even pure water is too dense.
inline double shareAt(double mass,double r,double iron) {
    if (r<=radius(mass,iron,0)*(1+1e-9)) return 0;   // the mass may come from massAt(), a bisection
    if (r>=radius(mass,iron,1)) return 1;
    double lo=0, hi=1;
    for (int i=0;i<40;++i) { const double w=(lo+hi)/2; if (radius(mass,iron,w)<r) lo=w; else hi=w; }
    return (lo+hi)/2;
}
// The water share a density needs: 0 while rock without iron is large enough,
// else the share over an Earth-like core.
inline double neededWater(double mass,double r) { return r>radius(mass,0,0) ? shareAt(mass,r,earthIron) : 0; }
} // namespace aiverse::genesis::exoplanet::interior
