#pragma once
#include "Refugia.h"
#include "Radiation.h"
#include "Seawater.h"
#include "ZonalHeat.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace aiverse::genesis::season {
using Bands = std::array<double,32>;

struct Inputs {
    double luminositySolar=1, semimajorAU=1, eccentricity=.0167;
    double tiltDeg=23.44, periapsisDeg=283;
    double albedo=.29, emissivity=.61, heatCapacityJm2K=2.1e8;
    double initialK=288.15, salinity=35, forcingWm2=0, conductanceWm2K=.6;
    int days=365, years=10, sourceRegion=47;
    std::array<std::uint64_t,32> oceanColumns=[] {
        std::array<std::uint64_t,32> a{};
        a.fill(~std::uint64_t{0});
        return a;
    }();
};

struct Result {
    Bands meanWm2{}, minK{}, maxK{}, endK{};
    std::array<int,32> liquidDays{}, longestLiquidDays{};
    double freezingK=0, annualWm2=0, maxResidualWm2=0, driftK=0;
    std::uint32_t persistentMask=0, reachableMask=0;
    int refugeDays=0;
};

namespace detail {
// Integral of the daily projected area in y=sin(latitude), x=sin(declination).
// Paillard (2026) eq. 5. Integrate the polar limit directly.
inline double primitive(double x,double y) {
    if (std::abs(x)==1) return y*std::max(0.,x*y)/2;
    const double z=std::sqrt(std::max(0.,1-x*x-y*y));
    return (std::atan2(z,-y)+y*z-std::atan2(z,-x*y)*x*(1-y*y))/(2*forcing::pi);
}

inline std::uint32_t liquid(const Inputs& p,const Bands& t,double freeze) {
    std::uint32_t wet=0;
    for (unsigned i=0;i<32;++i)
        if (p.oceanColumns[i] && t[i]>=freeze && t[i]<373.15)
            wet|=std::uint32_t{1}<<i;
    return wet;
}
} // namespace detail

// GPU-TWIN: exempt — bounded offline 32-band reference query outside ECS.
// Periods since periapsis. The apparent stellar longitude at periapsis
// is measured from the northern vernal equinox. North to south, equal area.
inline Bands daily(const Inputs& p,double periods) {
    using forcing::pi;
    const forcing::Orbit orbit{p.luminositySolar,p.semimajorAU,p.eccentricity};
    const double axis=orbit.fluxAtAxisWm2(), e=p.eccentricity;
    if (!(e<=.9 && std::isfinite(periods) && std::isfinite(p.periapsisDeg)
          && p.tiltDeg>=0 && p.tiltDeg<=180))
        throw std::invalid_argument("Invalid seasonal orbit");
    const double mean=2*pi*std::remainder(periods,1.);
    double lo=-pi, hi=pi;
    for (int n=0;n<60;++n) {
        const double mid=(lo+hi)/2;
        if (mid-e*std::sin(mid)<mean) lo=mid;
        else hi=mid;
    }
    const double half=(lo+hi)/4;
    const double u=std::sqrt(1+e)*std::sin(half), v=std::sqrt(1-e)*std::cos(half);
    const double radius=u*u+v*v;
    const double longitude=2*std::atan2(u,v)+std::remainder(p.periapsisDeg,360.)*pi/180;
    const double x=std::sin(std::min(p.tiltDeg,180-p.tiltDeg)*pi/180)*std::sin(longitude);
    const double scale=16*axis/(radius*radius);
    if (!std::isfinite(scale)) throw std::domain_error("Unbounded seasonal flux");
    Bands result{};
    double north=detail::primitive(x,1);
    for (int i=0;i<32;++i) {
        const double south=detail::primitive(x,1-(i+1)/16.);
        result[i]=scale*std::max(0.,north-south);
        north=south;
    }
    return result;
}

// GPU-TWIN: exempt — standalone diagnostic, no engine state or simulation feedback.
// Daily energy-balance model with equal-area transport and grey longwave loss.
// Ocean masks affect observability and connectivity only. They do not change heat capacity.
inline Result simulate(const Inputs& p) {
    if (!(p.days>=32 && p.days<=4096 && p.years>=1 && p.years<=100 &&
          p.sourceRegion>=33 && p.sourceRegion<=64 && p.albedo>=0 && p.albedo<=1 &&
          p.emissivity>0 && p.emissivity<=1 && p.initialK>=1 && p.initialK<=1000 &&
          p.heatCapacityJm2K>=1e7 && p.heatCapacityJm2K<=1e10 &&
          p.conductanceWm2K>=0 && p.conductanceWm2K<=2 && std::abs(p.forcingWm2)<=100))
        throw std::invalid_argument("Invalid seasonal inputs");
    Result r;
    r.freezingK=planetary::ocean::freezingK(p.salinity,0);
    std::vector<Bands> flux(p.days);
    for (int d=0;d<p.days;++d) {
        flux[d]=daily(p,(d+.5)/p.days);
        for (int i=0;i<32;++i) r.meanWm2[i]+=flux[d][i]/p.days;
    }
    for (double mean:r.meanWm2) r.annualWm2+=mean/32;
    const double c=p.heatCapacityJm2K;
    // Leave room under the explicit 1/2 transport bound. One step = 86400 s.
    const int steps=std::max(1,int(std::ceil(86400*p.conductanceWm2K*256/(.49*c))));
    const double dt=86400./steps;
    Bands t{}, opening{};
    t.fill(p.initialK);
    std::array<int,32> streak{};
    biosphere::OceanFrame frame{};
    frame.columns=p.oceanColumns;
    for (int year=1;year<=p.years;++year) {
        const bool last=year==p.years;
        if (last) {
            opening=t;
            r.minK.fill(1000);
            r.persistentMask=detail::liquid(p,t,r.freezingK);
            r.reachableMask=r.persistentMask & (std::uint32_t{1}<<(p.sourceRegion-33));
        }
        for (const auto& day:flux) {
            for (int s=0;s<steps;++s) {
                const auto mixed=planetary::diffuseHeat(t,c,p.conductanceWm2K,dt);
                double residual=0;
                for (int i=0;i<32;++i) {
                    const double square=mixed[i]*mixed[i];
                    const double net=(1-p.albedo)*day[i]+p.forcingWm2
                                     -p.emissivity*forcing::sigma*square*square;
                    const double next=mixed[i]+net*dt/c;
                    if (!(next>0 && next<=1000))
                        throw std::domain_error("Temperature outside seasonal model");
                    residual+=(next-t[i])*c/dt-net;
                    t[i]=next;
                }
                r.maxResidualWm2=std::max(r.maxResidualWm2,std::abs(residual)/32);
            }
            if (!last) continue;
            frame.liquid=detail::liquid(p,t,r.freezingK);
            r.persistentMask&=frame.liquid;
            r.reachableMask=biosphere::reachable(r.reachableMask,frame,false);
            if (r.reachableMask) ++r.refugeDays;
            for (int i=0;i<32;++i) {
                r.minK[i]=std::min(t[i],r.minK[i]);
                r.maxK[i]=std::max(t[i],r.maxK[i]);
                if (frame.liquid & (std::uint32_t{1}<<i)) {
                    ++r.liquidDays[i];
                    r.longestLiquidDays[i]=std::max(r.longestLiquidDays[i],++streak[i]);
                } else streak[i]=0;
            }
        }
    }
    r.endK=t;
    for (unsigned i=0;i<32;++i)
        r.driftK=std::max(r.driftK,std::abs(t[i]-opening[i]));
    return r;
}
} // namespace aiverse::genesis::season
