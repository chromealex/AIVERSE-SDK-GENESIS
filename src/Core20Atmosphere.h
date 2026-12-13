#pragma once
#include "Core20Types.h"
#include "Core20Forcing.h"
#include "atmospheric/Longwave.h"
#include "atmospheric/Shortwave.h"
#include <cmath>
#include <span>
#include <string_view>

namespace aiverse::genesis::core20::atmosphere {
// GPU-TWIN: exempt — single-column admission check. No state update or bulk solver.
struct Screen {
    std::string_view reason;
    I layer;             // -1 surface, -2 missing or no offending layer
    double observed_K;   // meaningful for a rejected temperature only
    static constexpr double lower_K=200., upper_K=320.;
    [[nodiscard]] constexpr bool ok() const noexcept { return reason=="ok"; }
};

namespace detail {
template<class Temperature>
inline Screen inspect(double surface_K,std::size_t n,Temperature at) noexcept {
    const auto test=[](double t,I layer) -> Screen {
        if (!std::isfinite(t)) return {"nonfinite_temperature",layer,t};
        if (t<Screen::lower_K || t>Screen::upper_K) return {"spectral_domain",layer,t};
        return {"ok",-2,0};
    };
    if (auto q=test(surface_K,-1); !q.ok()) return q;
    if (!n) return {"missing_profile",-2,0};
    for (std::size_t i=0;i<n;++i)
        if (auto q=test(at(i),static_cast<I>(i)); !q.ok()) return q;
    return {"ok",-2,0};
}
} // namespace detail

[[nodiscard]] inline Screen screen(const double& surface_K,const std::span<const double>& layers_K) noexcept {
    return detail::inspect(surface_K,layers_K.size(),[&](std::size_t i){return layers_K[i];});
}

[[nodiscard]] inline Screen screen(const double& surface_K,const std::vector<atm::Layer>& layers) noexcept {
    return detail::inspect(surface_K,layers.size(),[&](std::size_t i){return layers[i].temperatureK;});
}

inline void requireStrict(const Screen& q) {
    if (!q.ok()) throw std::invalid_argument(std::string(q.reason));
}

// Physical column only. No Offer overload and no posting to a reservoir.
// Success means in-range model evaluation, not validation of gas opacity.
struct Boundary {
    double surface_K, mu, emissivity;
    atm::Gases gas;
    atm::Solar solar;
};
struct Radiation {
    forcing::Site site;
    I begin_s, end_s;
    double incident_J, reflected_J, airSW_J, surfaceSW_J;
    double downLW_W_m2, upLW_W_m2, olr_W_m2;
    double surfaceLW_J, surface_J, air_J, top_J;
    bool unmodelledTraceGases; // CH4, N2O or H2 have no direct bands here.
};

[[nodiscard]] inline Radiation evaluate(const forcing::Dated& input,const Boundary& b,
                                        const std::vector<atm::Layer>& layers) {
    requireStrict(screen(b.surface_K,layers));
    // Dated is a public aggregate. Check provenance even for a zero-dose interval.
    const auto source=forcing::dated(input.site,forcing::epoch,input.begin_s,input.end_s);
    if (source.incident_J!=input.incident_J || source.mean_W_m2!=input.mean_W_m2)
        throw std::invalid_argument("atmosphere_incident");
    double prior=0;
    for (const auto& z:layers) {
        if (!(z.pPa>0 && (prior==0 || z.pPa<prior) && z.massKgM2>0
              && std::isfinite(z.massKgM2) && std::isfinite(z.vaporKgM2)
              && std::isfinite(z.cloudSW) && std::isfinite(z.cloudLW)))
            throw std::invalid_argument("atmosphere_profile");
        prior=z.pPa;
    }
    const auto sw=atm::shortwave(layers,input.mean_W_m2,b.mu,b.solar);
    const auto lw=atm::longwave(layers,b.surface_K,b.gas,b.emissivity);
    const double scale=forcing::area_m2*static_cast<double>(input.end_s-input.begin_s);
    double air=0;
    for (std::size_t i=0;i<=layers.size();++i) {
        for (double x:{sw.down[i],sw.up[i],lw.down[i],lw.up[i]})
            if (!(x>=0 && std::isfinite(x))) throw std::invalid_argument("atmosphere_flux");
        if (i) {
            const auto net=[&](std::size_t k){return sw.down[k]-sw.up[k]+lw.down[k]-lw.up[k];};
            air+=net(i)-net(i-1);
        }
    }
    const double reflected=scale*sw.up.back();
    const double surfaceSW=scale*(sw.down.front()-sw.up.front());
    const double airSW=input.incident_J-reflected-surfaceSW;
    const double surfaceLW=scale*(lw.down.front()-lw.up.front());
    const double top=input.incident_J-reflected-scale*lw.up.back();
    const double surface=surfaceSW+surfaceLW;
    if (!(surfaceSW>=0 && airSW>=-0.001 && lw.down.back()==0 &&
          std::abs(scale*sw.down.back()-input.incident_J)<=0.001 &&
          std::abs(top-surface-scale*air)<=0.001))
        throw std::invalid_argument("atmosphere_budget");
    return {input.site,input.begin_s,input.end_s,input.incident_J,reflected,airSW,surfaceSW,
            lw.down.front(),lw.up.front(),lw.up.back(),surfaceLW,surface,scale*air,top,
            b.gas.ch4ppm!=0 || b.gas.n2oppm!=0 || b.gas.h2ppm!=0};
}
} // namespace aiverse::genesis::core20::atmosphere
