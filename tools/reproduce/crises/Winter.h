// GPU-TWIN: exempt — optional global enthalpy diagnostic.
#pragma once
#include "Pulse.h"
#include <ostream>

namespace crises {
struct Winter {
    static constexpr double freeze=-1.8,latent=334000.,density=917.,conductivity=2.2;
    static constexpr double capacity=cl::detail::capacity;
    double water,surface,ice;
};
inline Winter phase(double h,double radiation) {
    constexpr double freeze=Winter::freeze;
    if (h>=0) {
        const double t=freeze+h/Winter::capacity;
        return {t,t,0};
    }
    const double ice=-h/(Winter::density*Winter::latent);
    ensure(ice*Winter::density<50*1025);
    // Cold ice surface balances conduction upward against net radiation.
    // Once the surface reaches freezing, incoming energy melts ice.
    const double k=Winter::conductivity/ice;
    return {freeze,std::min(freeze,(radiation+k*freeze)/(cl::detail::B+k)),ice};
}

inline void winter(const Background& b,std::ostream& out) {
    constexpr auto impact=events[2];
    const auto env=regions::geology::evaluate(impact.ageMa);
    const double sunlight=mean(b.forcing.fluxWm2)*(1-b.albedo);
    const double offset=cl::detail::B*(env.tempC-15)-cl::detail::A;
    const double h0=Winter::capacity*((sunlight+offset)/cl::detail::B-Winter::freeze);
    out<<"steps_per_year,year,light,surface_c,water_c,ice_m,enthalpy_j_m2,integrated_net_j_m2,"
         "residual_j_m2\n";
    for (int n:{384,768}) {
        const double dt=cl::detail::year/n;
        double h=h0,heat=0;
        for (int i=0;i<=100*n;++i) {
            const double t=double(i)/n;
            const auto radiation=[&](double age) {
                return sunlight*Pulse::transmission(impact.dust,age)+offset;
            };
            const auto state=phase(h,radiation(t));
            if (i%(n/24)==0) {
                ensure(std::abs(h-h0-heat)<.01);
                out<<n<<','<<t<<','<<Pulse::transmission(impact.dust,t)<<','<<state.surface
                   <<','<<state.water<<','<<state.ice<<','<<h<<','<<heat<<','<<h-h0-heat<<'\n';
            }
            if (i==100*n) break;
            const double rate=radiation(t)-cl::detail::B*state.surface;
            const double midRad=radiation((i+.5)/n);
            const auto mid=phase(h+.5*dt*rate,midRad);
            const double increment=dt*(midRad-cl::detail::B*mid.surface);
            heat+=increment;
            h+=increment;
        }
    }
}
} // namespace crises
