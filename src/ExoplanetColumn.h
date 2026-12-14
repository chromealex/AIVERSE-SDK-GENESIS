#pragma once
// A one-dimensional radiative-convective column for Exoplanet.h: the outgoing
// longwave radiation (OLR) of a planet with a given surface temperature, air
// and water, and the Rayleigh albedo of its air under its own star.
//
//   profile   dry adiabat with the water-vapour (moist) lapse rate where the
//             air is wet; where vapour would be half the air or more the
//             temperature follows the saturation curve (steam atmosphere,
//             Kasting 1988; Goldblatt et al. 2013); stratosphere isothermal
//             at the skin temperature (ASR / sigma / 2)^1/4
//   humidity  relative humidity 0.77 (p/ps)^0.25 (Manabe & Wetherald 1967)
//   gases     H2O, CO2, CH4 in 8 longwave bands with a 4-term k-distribution
//             (strengths 0.01..10), pressure broadening (p / 1 bar)^n and
//             CO2-CO2 collision-induced absorption ~ p_CO2 (Pierrehumbert
//             2010, ch. 4-5). The water self continuum is left out: in this
//             coarse grid it closed the window too fast and made the clear-sky
//             emission almost flat in temperature.
//   transfer  two-stream, no scattering, diffusivity 1.66
//
// Calibrated on clear-sky Earth: 250 W/m2 at 288 K and 280 ppm (measured
// clear-sky ~265, all-sky 240; the albedo calibration in Exoplanet.h absorbs
// the cloud part), emission rising ~2.1 W/m2 per K near 290 K as observed
// (Koll & Cronin 2018: ~2.2), doubling CO2 4.0 W/m2 of forcing (IPCC AR6
// 3.9 +- 0.5), 1.8 ppm of methane ~0.5 W/m2 (AR6 0.54); with their observed
// albedos Mars balances at ~215 K and Venus at ~730 K. The runaway greenhouse
// is not taken from this column (its emission plateau needs line-by-line
// spectra): Exoplanet.h uses the Kopparapu et al. (2013) flux edge.
//
// Doubles with dmath exp/log/pow only, so every platform gives the same bits.
#include "DetMath.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::exoplanet::column {
namespace detail {
inline constexpr double sigma=5.670374419e-8, h=6.62607015e-34, c=2.99792458e8, kB=1.380649e-23;
inline constexpr double latent=2.5e6, rv=461.5, eps=18.015/28.96, rgas=8.314462618;
inline constexpr int bands=8, layers=40, quad=16;
inline constexpr double lo[bands]={10,350,550,800,1250,1500,2000,2500};
inline constexpr double hi[bands]={350,550,800,1250,1500,2000,2500,4000};
// Mass absorption at 1 bar, m2/kg, per band.
inline constexpr double kH2o[bands]={40,5.0,1.0,0.1,3.0,8,1.0,2.0};
inline constexpr double kCo2[bands]={0,0,3.0,0,0,0,15.0,0.05};
inline constexpr double kCh4[bands]={0,0,0,0,220,0,0,55};
inline constexpr double cont[bands]={0,0,0,0,0,0,0,0};   // self continuum off: see the header note
inline constexpr double cia[bands]={0.004,0.01,0.004,0.001,0.0002,0.0001,0.0004,0.0002};
inline constexpr double sub[4]={0.01,0.1,1,10};
inline constexpr double nH2o=0.8, nCo2=0.7, nCh4=0.8;

inline double es(double T) {        // saturation vapour pressure over liquid, Pa
    return 611*dmath::exp(latent/rv*(1/273.16-1/std::min(T,647.0)));
}
inline double tsat(double p) {      // its inverse
    return 1/(1/273.16-dmath::log(std::max(std::min(p,2.2e7),1e-3)/611)*rv/latent);
}
// pi * integral of the Planck radiance over a band in wavenumber (cm^-1), W/m2.
inline double planckBand(double T,int b) {
    const double dk=(hi[b]-lo[b])/quad;
    double s=0;
    for (int i=0;i<quad;++i) {
        const double k=(lo[b]+(i+0.5)*dk)*100, x=h*c*k/(kB*T);
        if (x>700) continue;
        s+=2*h*c*c*k*k*k/(dmath::exp(x)-1);
    }
    return 3.14159265358979323846*s*dk*100;
}
}

// The air of one column. Pressures in Pa; wet = 0..1 scales the humidity
// (1 = an ocean planet, 0 = dry).
struct Air {
    double surfaceK=288, backgroundPa=101325, co2Pa=28, ch4Pa=0, g=9.81, wet=1;
};

struct Result {
    double olr=0;         // W/m2
    double tau=0;         // broadband optical depth sigma Ts^4 / OLR - 1, for heat transport
};

inline Result olr(const Air& a,double skinK) {
    using namespace detail;
    const double ts=a.surfaceK, dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa,1e-3);
    const double xc=a.co2Pa/dry, xm=a.ch4Pa/dry;
    const double md=28.96*(1-xc-xm)+44.01*xc+16.04*xm;
    const double cp=1000*(29.1*(1-xc)+37.1*xc)/md, rd=rgas*1000/md;
    const double rh0=0.77*a.wet;
    const double ps=dry+(a.wet>0 ? std::min(rh0*es(ts),2.2e7) : 0);
    const double top=std::min(ps*1e-4,10.0);
    std::array<double,layers+1> lev{}, T{};
    const double step=dmath::log(top/ps)/layers;
    for (int i=0;i<=layers;++i) lev[i]=ps*dmath::exp(step*i);
    T[0]=ts;
    for (int i=0;i<layers;++i) {
        const double p=lev[i], t=T[i], xs=es(t)/p;
        if (a.wet>0 && xs>=0.5) T[i+1]=tsat(lev[i+1]);
        else {
            const double q=a.wet>0 ? eps*xs/(1-xs) : 0;
            const double lapse=(rd/cp)*(1+latent*q/(rd*t))/(1+latent*latent*q*eps/(cp*rd*t*t));
            T[i+1]=t*dmath::exp(lapse*step);
        }
    }
    for (auto& t : T) t=std::max(t,skinK);
    // Layer optical depths per band before the k-distribution scale.
    std::array<std::array<double,bands>,layers> line{}, grey{};
    std::array<std::array<double,bands>,layers> source{};
    for (int i=0;i<layers;++i) {
        const double p1=lev[i], p2=lev[i+1], pm=std::sqrt(p1*p2), tm=0.5*(T[i]+T[i+1]);
        const double dm=(p1-p2)/a.g;
        double ev=0;
        if (a.wet>0) {
            const double e=es(tm);
            const double rh=e/pm<0.5 ? rh0*std::min(1.0,std::sqrt(std::sqrt(pm/ps))) : 1.0;
            ev=std::min(rh*e,pm);
        }
        const double xv=ev/pm, mv=xv*18.015/(xv*18.015+(1-xv)*md);
        const double uv=dm*mv, uc=dm*(1-mv)*xc*44.01/md, um=dm*(1-mv)*xm*16.04/md;
        const double pb=pm/1e5;
        const double fv=uv>0 ? uv*dmath::pow(pb,nH2o) : 0, fc=uc>0 ? uc*dmath::pow(pb,nCo2) : 0;
        const double fm=um>0 ? um*dmath::pow(pb,nCh4) : 0;
        const double r=296/tm, r2=r*r;
        const double selfc=uv*(ev/1e3)*r2*r2, pco2=pm*(1-xv)*xc;
        for (int b=0;b<bands;++b) {
            line[i][b]=kH2o[b]*fv+kCo2[b]*fc+kCh4[b]*fm;
            grey[i][b]=cont[b]*selfc+0.3*cia[b]*uc*(pco2/1e5);
            source[i][b]=planckBand(tm,b);
        }
    }
    Result out;
    for (int b=0;b<bands;++b) {
        const double bs=planckBand(ts,b);
        for (double s : sub) {
            double up=bs;
            for (int i=0;i<layers;++i) {
                const double t=dmath::exp(-1.66*(s*line[i][b]+grey[i][b]));
                up=up*t+source[i][b]*(1-t);
            }
            out.olr+=0.25*up;
        }
    }
    const double t2=ts*ts;
    out.tau=std::max(sigma*t2*t2/out.olr-1,0.0);
    return out;
}

// Rayleigh reflection of the air over a surface of albedo `ground`, averaged
// over the star's spectrum (Planck at its temperature, 300-2500 nm). Optical
// depth 0.0088 lambda^-4.05 (um) per Earth column (Hansen & Travis 1974), CO2
// scatters 2.45 times more per molecule than air (Sneep & Ubachs 2005).
// Conservative two-stream layer R = 3/4 tau / (1 + 3/4 tau), stacked on the
// ground: A = R + (1-R)^2 ground / (1 - R ground).
inline double rayleigh(double columnEarth,double co2Share,double teffK) {
    double s=0, w=0;
    for (int i=0;i<23;++i) {
        const double um=0.3+0.1*i, l=um*1e-6;
        const double planck=1/(l*l*l*l*l)/(dmath::exp(0.014387769/(l*teffK))-1);
        const double tau=0.0088*dmath::pow(um,-4.05)*columnEarth*(1+1.45*co2Share);
        s+=planck*0.75*tau/(1+0.75*tau);
        w+=planck;
    }
    return s/w;
}
inline double stack(double r,double ground) { return r+(1-r)*(1-r)*ground/(1-r*ground); }
}
