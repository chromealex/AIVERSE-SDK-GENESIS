// GPU-TWIN: exempt — optional offline carbon-cycle reference.
#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>

namespace horizons::carbon {
using std::string_view;

inline void check(bool valid) {
    if (!valid) throw std::runtime_error("silicate budget");
}

constexpr double lower=1.,upper=1e5,residence=1e8;
constexpr double volcano=.0648; // Pg C/yr at the Earth reference flux

struct Scenario {
    string_view variant;
    double source=1,sink=1,ash=1;
};

// Three exchanging inventories in Pg C. The column uses a prescribed mean
// molecular mass for each body, even in the high-pressure sensitivity runs.
struct Inventory {
    double perPa,reference,air,mantle,crust,initial;
    double emitted=0,continental=0,submarine=0,recycled=0,residual=0;
    bool stopped=false;

    explicit Inventory(bool mars) {
        const double radius=mars ? 3389500. : 6371000.;
        const double area=4*3.141592653589793*radius*radius;
        perPa=area/(mars ? 3.71 : 9.81)*12/(mars ? 43.34 : 28.97)/1e12;
        reference=volcano*(mars ? .001*std::pow(radius/6371000.,2) : 1.);
        air=perPa*(mars ? 570 : 28);
        mantle=crust=reference*residence;
        initial=air+mantle+crust;
    }

    double pressure() const { return air/perPa; }

    double advance(Scenario v,double dt,double exposed,double liquid,double kelvin) {
        check(!stopped && dt>0 && dt<=50000 && exposed>=0 && exposed<=1 &&
              liquid>=0 && liquid<=1 && kelvin>0 && v.sink>=0 && v.source>=0);
        // Freeze the area and temperature over each block. Linear transfers
        // use the opening inventories. Weathering sees closing pCO2.
        const double out=v.variant=="no_source" ? 0 : v.source*mantle/residence;
        const double back=v.variant=="no_recycle" ? 0 : crust/residence;
        const double rate=v.variant=="no_weather" ? 0 : reference*v.sink;
        const double land=.8*rate*exposed*std::exp((kelvin-288.)/20.);
        const double bottom=v.variant=="no_floor" ? 0 : .2*rate*liquid;
        const auto continent=[&](double p) { return land*std::pow(p/28.,.3); };
        const auto seafloor=[&](double p) { return bottom*std::pow(p/28.,.2); };
        const auto net=[&](double p) { return out-continent(p)-seafloor(p); };
        const auto surplus=[&](double p) { return air-p*perPa+dt*net(p); };
        double next;
        if (surplus(lower)<=0 || surplus(upper)>=0) {
            next=surplus(lower)<=0 ? lower : upper;
            dt=(next*perPa-air)/net(next);
            stopped=true;
        } else {
            double lo=lower,hi=upper;
            for (int j=0;j<65;++j) {
                const double mid=(hi+lo)/2;
                if (surplus(mid)>0) lo=mid;
                else hi=mid;
                if (std::nextafter(lo,hi)==hi) break;
            }
            next=(lo+hi)/2;
        }
        check(dt>0 && dt<=50000.00001);
        const double a=dt*continent(next),b=dt*seafloor(next);
        emitted+=dt*out;
        continental+=a;
        submarine+=b;
        recycled+=dt*back;
        air=next*perPa;
        crust+=a+b-dt*back;
        mantle+=dt*(back-out);
        residual=std::max(residual,std::abs(air+mantle+crust-initial)/initial);
        check(residual<1e-8 && std::min({air,crust,mantle})>=0);
        return dt;
    }
};

inline void verify() {
    Inventory reference(false),snow(false),cold(false),warm(false),dry(true);
    for (int i=0;i<2000;++i)
        reference.advance({"full"},50000,1,1,288);
    check(std::abs(reference.pressure()-28)<1e-10 && reference.residual<1e-12);
    cold.advance({"full"},50000,.7,1,278);
    warm.advance({"full"},50000,.7,1,298);
    check(warm.air<cold.air);
    snow.advance({"full"},50000,0,1,245);
    dry.advance({"full"},50000,0,0,210);
    check(snow.continental==0 && snow.submarine>0 && dry.submarine==0 &&
          dry.continental==0 && dry.pressure()>570);
    Inventory high(false),low(false);
    for (int i=0;i<2000 && !high.stopped;++i)
        high.advance({"no_weather"},50000,0,1,250);
    for (int i=0;i<100 && !low.stopped;++i)
        low.advance({"no_source"},50000,1,1,288);
    check(high.stopped && low.stopped && std::abs(high.pressure()-upper)<1e-8 &&
          std::abs(low.pressure()-lower)<1e-10);
}
} // namespace horizons::carbon
