// GPU-TWIN: exempt — optional offline sea-ice optical reference.
#pragma once
#include "../geologic/Generations.h"
#include <algorithm>
#include <cmath>

namespace cryosphere::optics {
struct Flux {
    double transmitted,reflectedOrAbsorbed,gross,underGross,exportC;
};

// Area fractions receive different PAR. Saturation is nonlinear, so
// never feed the response curve a spatially averaged photon flux.
inline Flux evaluate(double incident,double iceM,double cover,bool transparent=false,double k=1.5) {
    if (!(std::isfinite(k) && k>=0 && std::isfinite(incident) && incident>=0 && cover>=0 && cover<=1 &&
          std::isfinite(iceM) && iceM>=0 && (iceM>0)==(cover>0)))
        throw std::invalid_argument("invalid light or ice column");
    const double t=transparent || cover==0 ? 1 : .35*std::exp(-k*iceM/cover);
    const double under=incident*t;
    const auto crop=[](double par) {
        return production::plants::evaluate(par*.5*.85,1.,.5);
    };
    const auto open=crop(incident),ice=crop(under);
    const double grossIce=cover*ice.grossGCm2Day*365;
    return {(1-cover)*incident+cover*under,cover*(incident-under),
            (1-cover)*open.grossGCm2Day*365+grossIce,grossIce,
            .2*((1-cover)*geologic::gen::detail::surplus(incident)
                +cover*geologic::gen::detail::surplus(under))};
}

inline void verify() {
    production::plants::verify();
    for (double p:{0.,1e12,1e18,1e19,1e20,1e21}) {
        const auto open=evaluate(p,0,0);
        const auto clear=evaluate(p,3,1,true);
        const auto dark=evaluate(p,1000,1);
        const auto a=evaluate(p,.4,1),b=evaluate(p,.8,1),mix=evaluate(p,.2,.5);
        if (!(open.transmitted==p && open.exportC==clear.exportC && clear.transmitted==p &&
              dark.transmitted==0 && dark.exportC==0 && dark.gross==0 &&
              open.gross>=a.gross && a.gross>=b.gross && a.exportC>=b.exportC &&
              std::abs(mix.exportC-.5*(open.exportC+a.exportC))<1e-10 &&
              std::abs(mix.gross-.5*(open.gross+a.gross))<1e-10 &&
              std::abs(mix.transmitted+mix.reflectedOrAbsorbed-p)<=1e-14*std::max(1.,p)))
            throw std::runtime_error("ice optics");
    }
}
} // namespace cryosphere::optics
