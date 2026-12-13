#pragma once
#include <array>
#include <cmath>
#include <stdexcept>

namespace aiverse::genesis::planetary {
// Equal-area strips in sin(latitude). Adjacent faces exchange heat from
// the same initial state. Constants are supplied by the experiment.
// GPU-TWIN: exempt — offline convergence reference, never scheduled by the engine.
template<std::size_t N>
std::array<double,N> diffuseHeat(const std::array<double,N>& kelvin, double capacityJm2K,
                                 double conductanceWm2K, double seconds) {
    static_assert(N>=2);
    constexpr double dx=2.0/N;
    if (!std::isfinite(capacityJm2K) || capacityJm2K<=0 ||
        !std::isfinite(conductanceWm2K) || conductanceWm2K<0 ||
        !std::isfinite(seconds) || seconds<0)
        throw std::invalid_argument("Invalid heat transfer coefficient or time step");
    const double ratio=conductanceWm2K*seconds/capacityJm2K/(dx*dx);
    if (!std::isfinite(ratio) || ratio>0.5)
        throw std::invalid_argument("Explicit heat transfer step exceeds stability limit");
    auto next=kelvin;
    for (std::size_t i=0;i<N;++i) {
        if (!std::isfinite(kelvin[i]) || kelvin[i]<=0)
            throw std::invalid_argument("Invalid temperature");
        if (!i) continue;
        const double face=-1+i*dx;
        const double exchange=ratio*(1-face*face)*(kelvin[i-1]-kelvin[i]);
        next[i-1]-=exchange;
        next[i]+=exchange;
    }
    return next;
}
}
