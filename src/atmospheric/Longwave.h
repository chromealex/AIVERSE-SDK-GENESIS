#pragma once
#include "ColumnTypes.h"
#include "../Radiation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace aiverse::genesis::atm {
namespace lw {
using Bands=std::array<double,4>; // window, CO2, weak H2O, strong H2O

// Temperature-dependent SPEEDY fractions. Clamp only the spectral shape.
// Stefan-Boltzmann emission uses the actual layer temperature in kelvin.
inline Bands source(double kelvin) {
    if (!(kelvin>=0 && kelvin<=1000)) throw std::invalid_argument("Invalid LW temperature");
    const double t=std::clamp(kelvin,200.,320.);
    const double co2=.148-3e-6*(t-247)*(t-247);
    const double weak=.95*(.375-5.5e-6*(t-282)*(t-282));
    const double strong=.314+1e-5*(t-315)*(t-315);
    const double t2=kelvin*kelvin, flux=forcing::sigma*t2*t2;
    return {(1-co2-weak-strong)*flux,co2*flux,weak*flux,strong*flux};
}

// Effective gas paths adapted from climlab FourBandLW. The mass of a
// reference 1-bar column normalizes coefficients, independent of local g.
// CH4, N2O and H2 lack coefficients here. See longwave/README.md.
inline Bands depth(const Layer& x,const Gases& g) {
    if (!(x.pPa>=0 && x.pPa<=1e7 && x.massKgM2>=0 && x.vaporKgM2>=0 &&
          x.cloudLW>=0 && std::isfinite(x.massKgM2+x.vaporKgM2+x.cloudLW)))
        throw std::invalid_argument("Invalid LW layer");
    constexpr double scale=9.8/1e5;
    const double dry=scale*x.massKgM2, wet=scale*x.vaporKgM2*1e3;
    return {x.cloudLW+0.7*dry*(g.o3ppm/5.),
            x.cloudLW+4*dry*(g.co2ppm/380.),
            x.cloudLW+0.7*wet,x.cloudLW+50*wet};
}
} // namespace lw

// GPU-TWIN: exempt — bounded offline column diagnostic, no engine state.
// Pure absorption, LTE, vertical two-stream approximation. Flux magnitudes
// in W/m². Surface at index 0, space at n. No prescribed absorbed sunlight.
inline Flux longwave(const std::vector<Layer>& layers,double surfaceK,
                     const Gases& gases,double emissivity=1.0) {
    double sum=0;
    for (double gas:{gases.co2ppm,gases.ch4ppm,gases.n2oppm,gases.o3ppm,gases.h2ppm}) {
        if (!(gas>=0)) throw std::invalid_argument("Invalid dry gas abundance");
        sum+=gas;
    }
    if (!(sum<=1e6 && emissivity>=0 && emissivity<=1))
        throw std::invalid_argument("Invalid dry gas total or surface emissivity");
    const auto surface=lw::source(surfaceK);
    struct Slab { lw::Bands absorbed, emitted; };
    const auto n=layers.size();
    std::vector<Slab> slabs(n);
    Flux f;
    f.up.resize(n+1);
    f.down.resize(n+1);
    lw::Bands stream{};
    auto transfer=[&](const Slab& s) {
        double flux=0;
        for (std::size_t b=0;b<stream.size();++b) {
            stream[b]=(1-s.absorbed[b])*stream[b]+s.emitted[b];
            flux+=stream[b];
        }
        return flux;
    };
    for (auto k=n;k>0;--k) {
        const auto i=k-1;
        const auto tau=lw::depth(layers[i],gases);
        const auto local=lw::source(layers[i].temperatureK);
        auto& slab=slabs[i];
        for (std::size_t b=0;b<stream.size();++b) {
            slab.absorbed[b]=-std::expm1(-tau[b]);
            slab.emitted[b]=local[b]*slab.absorbed[b];
        }
        f.down[i]=transfer(slab);
    }
    for (std::size_t b=0;b<stream.size();++b) {
        stream[b]=emissivity*surface[b]+(1-emissivity)*stream[b];
        f.up[0]+=stream[b];
    }
    for (std::size_t i=0;i<n;++i) f.up[i+1]=transfer(slabs[i]);
    return f;
}
} // namespace aiverse::genesis::atm
