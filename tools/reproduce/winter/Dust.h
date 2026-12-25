// GPU-TWIN: exempt — optional offline forcing quadrature.
#pragma once
#include "../crises/Pulse.h"
#include <numbers>

namespace winter::dust {
using crises::Grid;
using crises::ensure;
constexpr double pi=std::numbers::pi;

inline Grid depth(double year,double direction=1.) {
    // Cell centres in equal-area coordinates. Longitudes are east-positive.
    ensure(std::isfinite(year) && year>=0 && std::abs(direction)<=1);
    const double mean=12*std::exp(-year/1.5);
    const double contrast=.9*std::exp(-year/.25)*direction;
    const double latitude=21*pi/180, phase=-pi/2+16*pi*year;
    Grid tau{};
    for (int i=0;i<256;++i) {
        const double z=-1.+(i/16+.5)/8,lon=-pi+(i%16+.5)*pi/8;
        const double dot=z*std::sin(latitude)+std::sqrt(1-z*z)*std::cos(latitude)*std::cos(lon-phase);
        tau[i]=mean*(1+contrast*dot);
        ensure(tau[i]>=0);
    }
    ensure(std::abs(crises::mean(tau)-mean)<=1e-12*std::max(1.,mean));
    return tau;
}

inline Grid light(double start,double end,double direction=1.,int refine=1) {
    ensure(end>start && start>=0 && refine>0);
    Grid grid{};
    // Four-node Gauss within each segment. Beyond 80 yr the unblocked
    // fraction differs from unity by less than double roundoff.
    constexpr double x[]={-.8611363115940526,-.3399810435848563,.3399810435848563,.8611363115940526};
    constexpr double w[]={.1739274225687269,.3260725774312731,.3260725774312731,.1739274225687269};
    auto t=start;
    while (t<end && t<80) {
        const double stop=std::min(end,t+(t<6 ? .005 : .25)/refine);
        ensure(stop>t);
        for (int j=0;j<4;++j) {
            const auto tau=depth(t+.5*(stop-t)*(1+x[j]),direction);
            for (int i=0;i<256;++i) grid[i]+=w[j]*(stop-t)*std::exp(-tau[i]);
        }
        t=stop;
    }
    for (double& a:grid) {
        a=(a+(end-t))/(end-start);
        ensure(a>0 && a<=1+1e-12);
        a=std::min(1.,a);
    }
    return grid;
}

inline void verify() {
    ensure(crises::mean(light(0,.01))>crises::mean(light(0,.01,0)));
    for (double dir:{-1.,0.,1.}) for (double t:{0.,.1,.3,1.,6.,20.,90.}) {
        auto a=light(t,t+.25,dir), b=light(t,t+.25,dir,2);
        for (int i=0;i<256;++i) {
            ensure(std::abs(a[i]-b[i])<1e-8);
            if (dir==0) ensure(a[i]==a[0]);
        }
    }
}
} // namespace winter::dust
