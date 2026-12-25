#pragma once
// What JWST would make of a transit spectrum (docs/spectrum.md): the noise of
// NIRSpec PRISM per transit and how many transits a difference between two
// spectra takes.
//
//   noise   photons of the star (BT-Settl) through an assumed PRISM throughput,
//           times what real TRAPPIST-1 visits show above photon noise
//   test    expected chi^2 of the difference after a free offset (the planet's radius
//           is not known to 10 ppm); `spots`: also after a free parabola in ln wavelength
//           (star spots bend the spectrum) and with a floor that does not average down
//
// An expected significance of a perfect fit to a known spectrum: a search over many
// unknown airs needs more.
#include "ExoplanetSpectrum.h"
#include <limits>

namespace aiverse::genesis::exoplanet::telescope {
using dmath::exp;
using dmath::log;
using spectrum::bands;
using spectrum::middleUm;
using spectrum::table::edgeUm;
inline constexpr double parsec=3.0856776e16;
inline constexpr int prism=131;                            // bands of the PRISM, 0.6-5.3 um

struct Star { double teffK=2566, radiusM=0.1192*6.957e8, distancePc=12.43; bool ideal=false; };   // ideal: photon noise alone, as planning tools assume

// Photons / cm2 / s in band b at the star's surface: BT-Settl between 2600 and 4000 K, beyond by the black body's ratio.
inline double starlight(int b,double teff) {
    using namespace spectrum::table;
    const double um=middleUm(b);
    auto planck=[&](double T) { return 1/(exp(14387.769/(um*T))-1); };
    int i=0;
    while (i<stars-2 && teff>starK[i+1]) ++i;
    if (teff<=starK[0]) return starPhotons[0][b]*planck(teff)/planck(starK[0]);
    if (teff>=starK[stars-1]) {
        const double w=std::clamp((teff-starK[stars-1])/1500,0.0,1.0), black=2*spectrum::pi*2.99792458e22*(edgeUm[b+1]-edgeUm[b])/(um*um*um*um)*planck(teff);
        return exp((1-w)*log(starPhotons[stars-1][b]*planck(teff)/planck(starK[stars-1]))+w*log(black));
    }
    const double w=(teff-starK[i])/(starK[i+1]-starK[i]);
    return exp((1-w)*log(starPhotons[i][b])+w*log(starPhotons[i+1][b]));
}

namespace detail {
inline double between(const double (*t)[2],int n,double x) {
    if (x<=t[0][0]) return t[0][1];
    for (int i=1;i<n;++i) if (x<=t[i][0]) return t[i-1][1]+(t[i][1]-t[i-1][1])*(x-t[i-1][0])/(t[i][0]-t[i-1][0]);
    return t[n-1][1];
}
// Share of photons that become counted electrons: mirrors, prism, detector (assumed, after Jakobsen et al. 2022).
inline constexpr double throughput[][2]={{0.6,0.08},{0.7,0.15},{0.8,0.22},{1,0.33},{1.2,0.38},{1.5,0.45},{2,0.50},{2.5,0.52},{3,0.55},{3.5,0.57},{4,0.56},{4.5,0.52},{5,0.45},{5.3,0.35}};
// Measured error over photon noise. 1.84 makes the mean error of one TRAPPIST-1 e visit
// 232 ppm (67 bins at R = 30; Glidden et al. 2025); the fall to 1.25 beyond 2 um follows
// TRAPPIST-1 c (70-95 ppm short of 2 um, 115-195 beyond, bins of 4 pixels; arXiv:2609.37722).
inline constexpr double excess[][2]={{0.6,1.84},{2,1.84},{4.5,1.25},{5.3,1.25}};
}
inline constexpr double mirrorCm2=25.4e4, duty=5.0/6;      // 5 groups an integration, 1 reset

// Error of the transit depth per band (share of starlight) from one transit; huge outside the PRISM.
inline std::array<double,bands> noise(const Star& s,double inSeconds,double outSeconds) {
    std::array<double,bands> e;
    const double far=s.radiusM/(s.distancePc*parsec);
    for (int b=0;b<bands;++b) {
        if (b>=prism) { e[b]=1e9; continue; }
        const double um=middleUm(b), rate=starlight(b,s.teffK)*far*far*mirrorCm2*duty*detail::between(detail::throughput,14,um);
        e[b]=(s.ideal ? 1 : detail::between(detail::excess,4,um))*std::sqrt((1/inSeconds+1/outSeconds)/rate);
    }
    return e;
}
// Seconds between first and last contact across the middle of the star.
inline double transitSeconds(double periodDays,double starRadiusM,double orbitM,double planetRadiusM) {
    return periodDays*86400/spectrum::pi*(starRadiusM+planetRadiusM)/orbitM;
}

using Curve=std::array<double,bands>;
// Expected chi^2 of the difference d for errors e: after the best offset, or with
// `spots` after the best parabola in ln wavelength.
inline double chi2(const Curve& d,const Curve& e,bool spots) {
    const int terms=spots ? 3 : 1;
    std::array<Curve,3> basis;
    Curve rest=d;
    auto dot=[&](const Curve& a,const Curve& b) { double s=0; for (int i=0;i<prism;++i) s+=a[i]*b[i]/(e[i]*e[i]); return s; };
    for (int k=0;k<terms;++k) {
        for (int i=0;i<prism;++i) { const double x=log(middleUm(i)/1.8); basis[k][i]=k==0 ? 1 : k==1 ? x : x*x; }
        for (int j=0;j<k;++j) { const double c=dot(basis[k],basis[j])/dot(basis[j],basis[j]); for (int i=0;i<prism;++i) basis[k][i]-=c*basis[j][i]; }
        const double c=dot(rest,basis[k])/dot(basis[k],basis[k]);
        for (int i=0;i<prism;++i) rest[i]-=c*basis[k][i];
    }
    return dot(rest,rest);
}
inline constexpr double spotFloor=10e-6;                   // per band, does not average down (assumed; the instrument's own is below 14 ppm, Rustamkulov et al. 2022)

// Expected significance (sigma) of telling two spectra apart after n transits.
inline double significance(const Curve& a,const Curve& b,const Curve& one,double n,bool spots) {
    Curve d, e;
    for (int i=0;i<bands;++i) { d[i]=a[i]-b[i]; e[i]=std::sqrt(one[i]*one[i]/n+(spots ? spotFloor*spotFloor : 0)); }
    return std::sqrt(chi2(d,e,spots));
}
// Transits for `sigma`; infinity above 1000.
inline double transits(const Curve& a,const Curve& b,const Curve& one,double sigma,bool spots) {
    if (significance(a,b,one,1000,spots)<sigma) return std::numeric_limits<double>::infinity();
    double low=1e-3, high=1000;
    for (int i=0;i<60;++i) { const double m=std::sqrt(low*high); (significance(a,b,one,m,spots)<sigma ? low : high)=m; }
    return std::max(1.0,std::ceil(high-1e-6));
}
// The weighted mean of a spectrum inside [low, high) um and its error.
struct Mean { double value, error; };
inline Mean mean(const Curve& d,const Curve& e,double low,double high) {
    double w=0, s=0;
    for (int i=0;i<prism;++i) if (middleUm(i)>=low && middleUm(i)<high) { const double q=1/(e[i]*e[i]); w+=q; s+=q*d[i]; }
    return {s/w,std::sqrt(1/w)};
}
} // namespace aiverse::genesis::exoplanet::telescope
