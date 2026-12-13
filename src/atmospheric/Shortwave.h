#pragma once
#include "ColumnTypes.h"
#include "../Radiation.h"
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

// GPU-TWIN: exempt — independent offline column experiment, no SDK state.
// Equations, sources and limitations in research/atmospheric-physics/shortwave/.
namespace aiverse::genesis::atm {
struct Solar {
    double starK=5772, visibleAlbedo=.1, nearIRAlbedo=.2, aerosolTau=.1;
    double ozoneDU=300, aerosolSSA=.95, aerosolG=.65, angstrom=1.3;
};
struct CloudOptics { double sw, lw; };
struct Albedo { double visible, nearIR; };
enum class Surface { Ocean, Soil, Desert, Forest, SeaIce, Snow, AgedSnow, DirtySnow, Glacier };

// In-cloud path kg/m², effective radius µm, ice fraction by mass.
// Large-particle grey limit Q_ext,SW = 2 and Q_abs,LW = 1.
inline CloudOptics cloudOptics(double massKgM2, double radiusMicron, double iceFraction=0) {
    forcing::require(massKgM2>=0 && massKgM2<=10 && radiusMicron>=2 && radiusMicron<=200 &&
                     iceFraction>=0 && iceFraction<=1);
    const double volume=massKgM2*((1-iceFraction)/1000+iceFraction/917);
    const double area=.75e6*volume/radiusMicron;
    return {2*area,area};
}

// Two-band scenarios, not retrieved reflectances. Flat-water Fresnel limit.
inline Albedo surfaceAlbedo(Surface type, double mu) {
    forcing::require(mu>=0 && mu<=1);
    switch (type) {
    case Surface::Ocean: {
        constexpr double n=1.333;
        const double t=std::sqrt(1-(1-mu*mu)/(n*n));
        const double rs=(mu-n*t)/(mu+n*t), rp=(n*mu-t)/(n*mu+t);
        const double a=.5*(rs*rs+rp*rp);
        return {a,a};
    }
    case Surface::Soil: return {.12,.24};
    case Surface::Desert: return {.28,.42};
    case Surface::Forest: return {.05,.25};
    case Surface::SeaIce: return {.65,.35};
    case Surface::Snow: return {.95,.65};
    case Surface::AgedSnow: return {.90,.40};
    case Surface::DirtySnow: return {.75,.65};
    case Surface::Glacier: return {.55,.30};
    }
    throw std::invalid_argument("Unknown surface");
}

namespace sw_detail {
struct Slab { double r, t; };
// Symmetric two-flux solution with absorption a and reversal b per slab.
// exp(-k) form avoids overflow, including the conservative limit k=0.
inline Slab slab(double a,double b) {
    const double k=std::sqrt(a*(a+2*b));
    if (k==0) return {b/(1+b),1/(1+b)}; // subnormal absorption
    const double u=-std::expm1(-2*k);
    const double denominator=k*(2-u)+(a+b)*u;
    return {b*u/denominator,2*k*std::exp(-k)/denominator};
}

inline double rayleigh(double wavelength) {
    const double l2=wavelength*wavelength;
    return .008569/(l2*l2)*(1+.0113/l2+.00013/(l2*l2));
}

// Bird direct-beam absorptances mapped to band optical paths at solar colour.
inline std::array<double,3> gasPaths(double dry,double vapor,double ozone,double m) {
    static const double blue=forcing::shortFraction(5772);
    const double z=ozone*.001*m, x=vapor*.1*m;
    const double az=.1611*z/std::pow(1+139.48*z,.3035)+.002715*z/(1+.044*z+.0003*z*z);
    const double aw=2.4959*x/(std::pow(1+79.034*x,.6828)+6.385*x);
    const double ag=-std::expm1(-.0127*std::pow(m*dry*9.80665/101325,.26));
    return {-std::log1p(-az/blue),-std::log1p(-aw/(1-blue)),-std::log1p(-ag/(1-blue))};
}
} // namespace sw_detail

// Horizontal incident power is supplied once. mu sets the optical path only.
// Both directions use the same path approximation. No thermal source in SW.
inline Flux shortwave(const std::vector<Layer>& layers, double incoming, double mu, const Solar& solar) {
    using namespace sw_detail;
    forcing::require(incoming>=0 && incoming<=1e7 && mu>=0 && mu<=1 && (incoming==0 || mu>0) &&
                     solar.visibleAlbedo>=0 && solar.visibleAlbedo<=1 &&
                     solar.nearIRAlbedo>=0 && solar.nearIRAlbedo<=1 &&
                     solar.aerosolTau>=0 && solar.aerosolTau<=10 &&
                     solar.ozoneDU>=0 && solar.ozoneDU<=1000 &&
                     solar.aerosolSSA>=0 && solar.aerosolSSA<=1 &&
                     solar.aerosolG>=-1 && solar.aerosolG<=1 &&
                     solar.angstrom>=0 && solar.angstrom<=3);
    const double blue=forcing::shortFraction(solar.starK);
    double dry=0, vapor=0;
    for (const auto& layer:layers) {
        forcing::require(layer.massKgM2>=0 && layer.vaporKgM2>=0 &&
                         layer.cloudSW>=0 && layer.cloudSW<=1e5);
        dry+=layer.massKgM2;
        vapor+=layer.vaporKgM2;
    }
    forcing::require(dry<=1e6 && vapor<=1e4);
    const auto n=layers.size();
    Flux out{std::vector<double>(n+1),std::vector<double>(n+1)};
    if (!incoming) return out;
    // Curvature correction near the horizon (Kasten & Young).
    const double zenith=std::acos(mu)*180/forcing::pi;
    const double m=1/(mu+.50572*std::pow(96.07995-zenith,-1.6364));
    const auto gas=gasPaths(dry,vapor,solar.ozoneDU,m);
    std::vector<double> stack(n+1), pass(n);
    for (int band=0;band<2;++band) {
        const double wavelength=band ? 1.0 : .55;
        const double ray=m*rayleigh(wavelength)*dry*9.80665/101325;
        const double aerosol=m*solar.aerosolTau*std::pow(.55/wavelength,solar.angstrom);
        const double absorbing=(band ? gas[2] : gas[0])+aerosol*(1-solar.aerosolSSA);
        const double scattering=ray+aerosol*solar.aerosolSSA*(1-solar.aerosolG);
        const double cloudSSA=band ? .995 : 1;
        stack[0]=band ? solar.nearIRAlbedo : solar.visibleAlbedo;
        for (std::size_t i=0;i<n;++i) {
            const auto& layer=layers[i];
            const double f=dry ? layer.massKgM2/dry : 0;
            const double wet=(vapor && band) ? layer.vaporKgM2/vapor : 0;
            const double cloud=m*layer.cloudSW;
            auto [r,t]=slab(f*absorbing+wet*gas[1]+cloud*(1-cloudSSA),
                            .5*(f*scattering+cloud*cloudSSA*(1-.85)));
            pass[i]=t/(1-r*stack[i]);
            stack[i+1]=r+t*stack[i]*pass[i];
        }
        double down=incoming*(band ? 1-blue : blue);
        out.down[n]+=down;
        out.up[n]+=stack[n]*down;
        for (std::size_t i=n;i>0;--i) {
            down*=pass[i-1];
            out.down[i-1]+=down;
            out.up[i-1]+=stack[i-1]*down;
        }
    }
    return out;
}
} // namespace aiverse::genesis::atm
