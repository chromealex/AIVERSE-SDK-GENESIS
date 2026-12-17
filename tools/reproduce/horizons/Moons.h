#pragma once
// GPU-TWIN: exempt — optional offline reconstruction.
#include "../coupled/Interior.h"
#include "Climate.h"

namespace horizons::moons {
namespace ice=history::ice;
namespace rock=coupled::interior;
using rock::check;
struct State {
    double heatW{},lossW{},tidalW{},radioW{},iceM{},waterM{},waterK{},leads{},error{};
    double areaM2{},depthM{},surfaceK{},strain{},elapsedMyr{},nu{};
    ice::Interior interior{};
    ice::State phase{};
};

namespace detail {
// Keep the S2 inventory coordinate. The S4 convection diagnostic scales
// surface transport, without counting the conductive flux a second time.
inline double multiplier(const ice::Interior& b,const ice::State& s) {
    return rock::iceFlow(s.ice,b.moon.surfaceK,s.baseK,b.gravity,{}).nu;
}
inline ice::State profile(const ice::Interior& b,double x) {
    auto s=ice::profile(b,x,1.);
    s.lossW*=multiplier(b,s);
    return s;
}
inline void read(State& s) {
    s.heatW=s.tidalW+s.radioW;
    s.lossW=s.phase.lossW;
    s.iceM=s.phase.ice;
    s.waterM=s.phase.liquid;
    s.waterK=s.phase.baseK;
    s.nu=multiplier(s.interior,s.phase);
    s.leads=climate::openFraction(s.iceM,s.strain);
    check(s.waterM>=0 && s.iceM>0 && std::abs(s.waterM+s.iceM-s.depthM)<1e-8 &&
          s.lossW>=0 && s.leads>=0 && s.leads<=1 && s.nu>=1,"moons: invalid column");
}
} // namespace detail

inline State setup(bool enceladus,double scale=1,double initialIce=.5) {
    check(scale>=0 && scale<=10 && initialIce>=.1 && initialIce<=1,"moons: initial state");
    State s{};
    const auto m=ice::moons[enceladus ? 1 : 0];
    s.interior=ice::interior(m,scale*ice::lossFactor);
    s.depthM=s.interior.active;
    s.surfaceK=m.surfaceK;
    s.areaM2=4*ice::pi*m.radius*m.radius;
    s.strain=m.e0*(m.hostGM/m.gm)*ice::cube(m.radius/m.axis);
    s.tidalW=ice::tidal(s.interior,ice::scenarios[0],0);
    s.radioW=ice::radioactive(s.interior,4500);
    s.phase=detail::profile(s.interior,1-initialIce);
    detail::read(s);
    return s;
}

inline void step(State& s,double dtYears) {
    check(dtYears>=1 && dtYears<=50000,"moons: time interval");
    const double myr=dtYears*1e-6,seconds=myr*ice::secondsPerMyr;
    const auto& b=s.interior;
    s.radioW=ice::radioactive(b,4500+s.elapsedMyr,myr);
    const double heat=s.radioW+s.tidalW;
    // Backward Euler for the nonlinear surface loss. The source is the
    // exact mean over the step. Include the cold, fully frozen branch.
    double lo=-1,hi=1;
    ice::State next{};
    for (int j=0;j<56;++j) {
        const double x=.5*(lo+hi);
        next=detail::profile(b,x);
        if (next.joules-s.phase.joules>seconds*(heat-next.lossW)) hi=x;
        else lo=x;
    }
    const double residual=next.joules-s.phase.joules-seconds*(heat-next.lossW);
    s.error=std::max(s.error,std::abs(residual)/(s.phase.joules+seconds*heat));
    check(s.error<1e-8,"moons: heat balance");
    s.phase=next;
    s.elapsedMyr+=myr;
    detail::read(s);
}


// Post-primary sensitivity. Fixed orbital angular momentum, negligible
// spin. U is the excess mechanical energy over the circular orbit at
// a_c = a(1-e²). This finite reservoir alone pays the eccentricity tides.
struct Orbit {
    double circularM,initial,remaining,work=0,peakError=0;
    explicit Orbit(const ice::Moon& m):circularM(m.axis*(1-m.e0*m.e0)),
        initial(.5*m.hostGM*(m.gm/ice::G)*m.e0*m.e0/circularM),remaining(initial) {}

    double axis(const ice::Moon& m,double energy) const {
        return circularM/(1-m.e0*m.e0*energy/initial);
    }
    void advance(State& s,double dtYears) {
        const auto& m=s.interior.moon;
        const double seconds=dtYears*ice::secondsPerMyr/1e6;
        const double rate=ice::tidal(s.interior,ice::scenarios[0],0)/initial;
        // Exact exponential for each frozen rate. Sample the (a0/a)^7.5
        // enhancement at the predicted midpoint, keeping the step positive.
        const auto decay=[&](double u) { return rate*std::pow(m.axis/axis(m,u),7.5); };
        const double mid=remaining*std::exp(-.5*seconds*decay(remaining));
        const double used=remaining*(-std::expm1(-seconds*decay(mid)));
        remaining-=used;
        work+=used;
        peakError=std::max(peakError,std::abs(remaining+work-initial)/initial);
        check(remaining>=0 && work>=0 && peakError<1e-10,"moons: orbital reservoir");
        s.tidalW=used/seconds;
        s.strain=m.e0*std::sqrt(remaining/initial)*(m.hostGM/m.gm)*
                 ice::cube(m.radius/axis(m,remaining));
        step(s,dtYears);
    }
};

inline void unforced(std::ostream& out) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv<<std::setprecision(17)
       <<"body,dt_years,initial_e,final_e,initial_axis_m,final_axis_m,reservoir_j,"
         "work_j,remaining_j,maintained_j,demand_ratio,first_frozen_year,liquid_fraction,"
         "ice_m,liquid_m,final_tidal_w,orbit_error,heat_error\n";
    for (bool small:{false,true}) for (int dt:{50000,25000}) {
        auto s=setup(small);
        const auto& m=s.interior.moon;
        Orbit o(m);
        const double forced=100*ice::secondsPerMyr*s.tidalW;
        int frozen=-1,liquid=0;
        for (int year=dt;year<=100000000;year+=dt) {
            o.advance(s,dt);
            if (s.waterM>0) liquid+=dt;
            else if (frozen<0) frozen=year;
        }
        csv<<m.name<<','<<dt<<','<<m.e0<<','<<m.e0*std::sqrt(o.remaining/o.initial)<<','
           <<m.axis<<','<<o.axis(m,o.remaining)<<','<<o.initial<<','<<o.work<<','<<o.remaining
           <<','<<forced<<','<<forced/o.initial<<','<<frozen<<','<<liquid/1e8<<','<<s.iceM<<','
           <<s.waterM<<','<<s.tidalW<<','<<o.peakError<<','<<s.error<<'\n';
    }
    out<<csv.str();
}

inline void verify() {
    for (bool small:{false,true}) {
        auto base=setup(small),off=setup(small,0.),low=setup(small,.1);
        check(off.tidalW==0 && std::abs(low.tidalW/base.tidalW-.1)<1e-12 &&
              base.radioW==off.radioW,"moons: tidal sensitivity");
        const auto half=ice::tidal(base.interior,{nullptr,.5,0},0);
        check(std::abs(4*half/base.tidalW-1)<1e-12,"moons: eccentricity squared");
        auto isolated=base;
        Orbit orbit(isolated.interior.moon);
        const double demand=base.tidalW*100*ice::secondsPerMyr;
        auto fine=base;
        for (int j=0;j<2000;++j) {
            step(base,50000);
            step(fine,25000);
            step(fine,25000);
            step(off,50000);
            orbit.advance(isolated,50000);
        }
        check(orbit.work<demand && orbit.remaining<1e-10*orbit.initial &&
              isolated.waterM<=base.waterM,"moons: isolated control");
        check(off.waterM<=base.waterM && off.iceM>=base.iceM &&
              std::abs(base.iceM-fine.iceM)<.005*base.depthM,"moons: refinement");
    }
}
} // namespace horizons::moons
