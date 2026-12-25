// GPU-TWIN: exempt — optional offline geochemical budgets.
#pragma once
#include "Climate.h"
#include "../crises/Pulse.h"
#include <string_view>

namespace thaw::carbon {
using crises::ensure;
using std::string_view;

constexpr string_view cases[]={"full","no_source","slow","fast","half","no_weathering",
    "sink95","sink99","modern_sun","fixed","modern_fixed","no_gas","fixed_no_source"};
constexpr double sourcePgCYear=5.4e12*12/1e15, horizon=60e6;
constexpr double ppmFactor=crises::Pulse::ppmFactor, limit=(10000-280)*ppmFactor;

struct Carbon {
    double emitted=0,air=0,sequestered=0,weathered=0,error=0;
    bool limited=false;
    double ppm() const { return 280+air/ppmFactor; }

    double advance(string_view id,double years,double cover) {
        ensure(!limited && years>0 && cover>=0 && cover<=1);
        const double flux=sourcePgCYear*((id=="no_source" || id=="fixed_no_source") ? 0 :
                          id=="slow" ? .1 : id=="fast" ? 2 : 1);
        const double keep=id=="half" ? .5 : id=="sink95" ? .05 : id=="sink99" ? .01 : 1;
        const double source=flux*keep;
        // Exact solution with exposed area held at the beginning of the step.
        const double rate=id=="no_weathering" ? 0 : (1-cover)/1e5;
        const double slope=source-rate*air;
        double change=slope*(rate>0 ? -std::expm1(-rate*years)/rate : years);
        if (air+change>=limit) {
            change=limit-air;
            years=rate>0 ? -std::log1p(-rate*change/slope)/rate : change/slope;
            limited=true;
        }
        emitted+=flux*years;
        sequestered+=(flux-source)*years;
        weathered+=std::max(0.,source*years-change);
        air=limited ? limit : air+change;
        error=std::max(error,std::abs(emitted-sequestered-weathered-air)/std::max(1.,emitted));
        ensure(years>0 && air>=0 && ppm()<=10000 && error<1e-8);
        return years;
    }
};

inline void verify() {
    Carbon sealed,weathered,split,control;
    const auto hit=sealed.advance("full",1e6,1);
    ensure(sealed.limited && std::abs(hit*sourcePgCYear-limit)<1e-8);
    weathered.advance("full",1e6,0);
    for (int i=0;i<100;++i) split.advance("full",1e4,0);
    ensure(!weathered.limited && std::abs(split.air-weathered.air)<1e-8 &&
           std::abs(weathered.air-sourcePgCYear*1e5*(1-std::exp(-10)))<1e-8);
    control.advance("fixed_no_source",1e6,0);
    ensure(control.ppm()==280 && control.emitted==0 && control.error==0);
}
} // namespace thaw::carbon
