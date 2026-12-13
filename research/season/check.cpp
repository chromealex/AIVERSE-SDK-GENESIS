#include "SeasonalClimate.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
using namespace aiverse::genesis;

static void exportOrbit() {
    std::cout<<"case,periods";
    for (int i=0;i<32;++i) std::cout<<",band"<<(i<10?"0":"")<<i<<"_w_m2";
    std::cout<<'\n'<<std::setprecision(16);
    for (double e:{.0167,.6}) {
        season::Inputs p{};
        p.eccentricity=e;
        for (int d=0;d<365;++d) {
            double period=(d+.5)/365;
            auto q=season::daily(p,period);
            std::cout<<(e==.6?"eccentric":"mild")<<','<<period;
            for (double value:q) std::cout<<','<<value;
            std::cout<<'\n';
        }
    }
}

static void rejected(season::Inputs p) {
    try { season::simulate(p); }
    catch (const std::logic_error&) { return; }
    assert(false);
}

int main(int argc,char**) {
    if (argc>1) { exportOrbit(); return 0; }
    season::Inputs p;
    const auto a=season::simulate(p);
    const auto orbit=forcing::Orbit{1,1,p.eccentricity};
    assert(std::abs(a.annualWm2-orbit.meanWm2())<1e-8);
    assert(a.maxResidualWm2<1e-8 && a.freezingK>271 && a.freezingK<272);
    assert(a.refugeDays==p.days && a.persistentMask && a.reachableMask);
    for (unsigned i=0;i<32;++i) {
        assert(a.minK[i]<=a.endK[i] && a.endK[i]<=a.maxK[i]);
        assert(a.longestLiquidDays[i]<=a.liquidDays[i] && a.liquidDays[i]<=p.days);
        if (a.persistentMask & (1u<<i)) assert(a.longestLiquidDays[i]==p.days);
    }
    const auto without=[](season::Inputs q) {
        q.oceanColumns.fill(0);
        return season::simulate(q);
    }(p);
    assert(!without.reachableMask && !without.refugeDays && !without.persistentMask);
    assert(without.endK==a.endK && !std::accumulate(without.liquidDays.begin(),without.liquidDays.end(),0));
    // Opposite seasons switch hemispheres for a circular orbit.
    p.eccentricity=0;
    p.periapsisDeg=0;
    p.tiltDeg=90;
    auto north=season::daily(p,.25), south=season::daily(p,.75);
    for (int i=0;i<32;++i) {
        assert(std::abs(north[i]-south[31-i])<1e-9);
        if (i>=16) assert(north[i]==0);
    }
    p.tiltDeg=0;
    auto equinox=season::daily(p,0);
    for (int i=0;i<32;++i) assert(std::abs(equinox[i]-equinox[31-i])<1e-9);
    p.eccentricity=.91; rejected(p);
    p={}; p.heatCapacityJm2K=0; rejected(p);
    p={}; p.emissivity=std::numeric_limits<double>::quiet_NaN(); rejected(p);
    p={}; p.salinity=3; rejected(p);
    p={}; p.sourceRegion=32; rejected(p);
    p={}; p.days=0; rejected(p);
    p={}; p.years=101; rejected(p);
    // Almost insulated at 272 K. Changing the phase threshold must leave T intact.
    p={}; p.luminositySolar=0; p.emissivity=1e-8; p.initialK=272;
    p.years=1; p.salinity=4;
    auto cold=season::simulate(p);
    p.salinity=35;
    auto saline=season::simulate(p);
    assert(cold.endK==saline.endK && !cold.refugeDays && saline.refugeDays==365);
    assert(saline.persistentMask==~std::uint32_t{0});
    p.oceanColumns[13]=0;
    p.oceanColumns[15]=0;
    assert(season::simulate(p).reachableMask==(1u<<14));
    p.initialK=380; assert(!season::simulate(p).persistentMask);
    p={}; p.heatCapacityJm2K=1e7; p.conductanceWm2K=2;
    const auto thin=season::simulate(p);
    assert(thin.maxResidualWm2<1e-8);
    p={}; p.forcingWm2=3.7;
    const auto forced=season::simulate(p);
    for (int i=0;i<32;++i) assert(forced.endK[i]>a.endK[i]);
    std::cout<<std::setprecision(10)<<"annual "<<a.annualWm2<<" maxResidual "<<a.maxResidualWm2
             <<" drift "<<a.driftK<<" refuge "<<a.refugeDays<<" region47 "
             <<a.minK[14]<<' '<<a.maxK[14]<<" persistent "<<a.persistentMask
             <<" reachable "<<a.reachableMask<<'\n';
    for (int i=0;i<32;++i) if (a.liquidDays[i] && a.liquidDays[i]<p.days)
        std::cout<<"region "<<33+i<<" wet "<<a.liquidDays[i]<<" longest "<<a.longestLiquidDays[i]<<'\n';
}
