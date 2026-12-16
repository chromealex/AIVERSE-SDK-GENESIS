// GPU-TWIN: exempt — optional offline reference calculation.
// Science S6. Integrate the S5 shifted sky, retaining one flux and one
// photon count per wavelength bin. See docs/absorption-spectrum.md.
#pragma once
#include "../kerr/Radiation.h"
#include <limits>
#include <utility>
#include <vector>

namespace absorption::spectrum {
struct Band {
    double loNm,hiNm;
    double fluxWm2,photonsM2S; // integrated, global mean, before attenuation
};

namespace detail {
namespace sky=kerr::radiation;
using sky::detail::check;
using sky::detail::tail;
struct Spectrum {
    std::vector<Band> bins;
    static constexpr double base=sky::sigma*sky::cmbK*sky::cmbK*sky::cmbK*sky::cmbK;

    explicit Spectrum(double step) {
        check(step==1 || step==.5 || step==.25,"spectrum: use 1, 0.5 or 0.25 nm");
        const int n=static_cast<int>(700/step);
        bins.reserve(n+1);
        for (int i=0;i<n;++i) bins.push_back({i*step,(i+1)*step,0,0});
        bins.push_back({700,std::numeric_limits<double>::infinity(),0,0});
    }

    void add(double temperature,double flux) {
        const double kT=sky::kB*temperature, scale=flux/sky::planckNorm;
        const double nm=sky::h*sky::c*1e9/kT;
        double energy=0,photons=0;
        for (auto& b : bins) {
            // Integrate within the bin, including the two unbounded
            // frequency tails. No central photon energy approximation.
            const double x=nm/b.hiNm;
            if (x>745) continue;
            const double nextEnergy=tail<3>(x),nextPhotons=tail<2>(x);
            b.fluxWm2+=scale*(nextEnergy-energy);
            b.photonsM2S+=scale*(nextPhotons-photons)/kT;
            energy=nextEnergy;
            photons=nextPhotons;
        }
    }

    void beam(double g,double weight) { add(sky::cmbK*g,base*weight*g*g); }

    void cap(double lo,double hi,double B) {
        if (hi<=lo) return;
        // S5 integrates g² dg over cold full rings. Dividing by kT
        // leaves g dg for the bolometric photon integral.
        sky::detail::Integral cold;
        cold.cap(lo,hi,B); // verifies the Wien cutoff at 700 nm
        bins.back().fluxWm2+=base*cold.total;
        bins.back().photonsM2S+=base*tail<2>(0)/(sky::planckNorm*sky::kB*sky::cmbK)
                                 *((hi-lo)/(2*B))*(lo+hi)/2;
    }
};
} // namespace detail

inline std::vector<Band> evaluate(double spinDeficit,double r,double stepNm=1) {
    detail::Spectrum s(stepNm);
    kerr::radiation::detail::integrateSky(spinDeficit,r,1024,s);
    return std::move(s.bins);
}

inline std::vector<Band> solar(double stepNm=1) {
    detail::Spectrum s(stepNm);
    s.add(5772,1361./4);
    return std::move(s.bins);
}

inline void verify() {
    namespace sky=kerr::radiation;
    using detail::check;
    constexpr double hc=sky::h*sky::c*1e9;
    constexpr double deficit=1.3e-14;
    const auto close=[](double a,double b) { return std::abs(a/b-1)<1e-10; };
    for (double r : {0.,1.0000379,1.00057}) {
        const auto bins=r ? evaluate(deficit,r) : solar();
        double flux=0,photons=0,shortwave=0,uv=0,par=0,last=0;
        for (const auto& b : bins) {
            const double e=b.fluxWm2,p=b.photonsM2S;
            check(b.loNm==last && b.hiNm>b.loNm && e>=0 && p>=0 &&
                  std::isfinite(e) && std::isfinite(p) &&
                  e*b.loNm<=hc*p*(1+1e-10)+1e-290 &&
                  e*(1+1e-10)+1e-290>=hc*p/b.hiNm,"spectrum: band or photon energy");
            last=b.hiNm;
            flux+=e;
            photons+=p;
            if (b.hiNm<=100) shortwave+=e;
            if (b.loNm>=100 && b.hiNm<=400) uv+=e;
            if (b.loNm>=400 && b.hiNm<=700) par+=p;
        }
        check(std::isinf(last),"spectrum: missing tail");
        if (r) {
            const auto before=sky::evaluate(deficit,r);
            check(close(flux,before.fluxWm2) && close(uv,before.uvWm2) &&
                  close(par,before.parPhotonsM2S) && close(shortwave,before.shortWm2),
                  "spectrum: S5 total, shortwave, UV or PAR");
        } else {
            check(close(flux,1361./4) && close(photons,flux/(sky::kB*5772)*detail::tail<2>(0)
                  /sky::planckNorm),"spectrum: solar normalization");
        }
    }
}

} // namespace absorption::spectrum
