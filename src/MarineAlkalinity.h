#pragma once
#include "MarineCarbonate.h"
#include <cmath>

namespace aiverse::genesis {

struct MarineAlkalinity {
    bool valid=false;
    double phTotal=0, phSws=0;
    double borateUmolKg=0, residualUmolKg=0;
    double co2UmolKg=0, bicarbonateUmolKg=0, carbonateUmolKg=0;
};

// GPU-TWIN: exempt — scalar root for one sample in offline diagnostics and Earth histories.
// PSS-78 salinity, zero sea pressure. Standard seawater salts, no added nutrients.
// Alkalinity in micromoles of charge per kilogram of solution. See research/alkalinity.
inline MarineAlkalinity marineAlkalinity(double taUmolKg, double dicUmolKg,
                                         double salinity, double temperatureC) {
    if (!(taUmolKg>=0 && taUmolKg<=10000 && dicUmolKg>=0 && dicUmolKg<=10000 &&
          salinity>=5 && salinity<=40 && temperatureC>=0 && temperatureC<=39.85)) return {};
    const int sm=int(std::round(1000*salinity));
    const int tm=273150+int(std::round(1000*temperatureC));
    const double s=sm/1000., t=tm/1000., r=std::sqrt(s), ln=std::log(t);

    // Reuse the SDK's Waters et al. (2014) and Millero (1995) SWS constants.
    const auto pk=marine_detail::constants(tm,sm,marine_detail::root(sm));
    const double k1=std::pow(10.,-pk.first/1.e8), k2=std::pow(10.,-pk.second/1.e8);
    const double kw=std::pow(10.,-pk.water/1.e8);

    // Dickson (1990) bisulfate, Dickson & Riley (1979) HF on the free scale.
    // Molalities below refer to kg solution, including the solvent correction.
    const double water=1-0.001005*s, ionic=0.019924*s/water, u=std::sqrt(ionic);
    const double ks=water*std::exp(141.328-4276.1/t-23.093*ln
        + u*(324.57-13856/t-47.986*ln-2698*ionic/t)
        + ionic*(35474/t-771.54+114.723*ln+1776*ionic/t));
    const double kf=water*std::exp(1590.2/t-12.641+1.525*u);
    const double chlorinity=s/1.80655;
    const double sulfate=0.14*chlorinity/96.062, fluoride=0.000067*chlorinity/18.998;
    const double totalFactor=1+sulfate/ks;
    const double swsFactor=totalFactor+fluoride/kf;

    // Lee et al. (2010) total boron and Dickson (1990) KB on the total scale.
    const double boron=432.6*s/35;
    const double kb=std::exp((-8966.9-2890.53*r-77.942*s+1.728*r*s-0.0996*s*s)/t
        +148.0248+137.1942*r+1.62142*s
        -(24.4344+25.085*r+0.2474*s)*ln+0.053105*r*t);

    auto speciate=[&](double ph) {
        MarineAlkalinity out{};
        const double totalH=std::pow(10.,-ph);
        const double freeH=totalH/totalFactor, swsH=freeH*swsFactor;
        const double hco3=dicUmolKg/(1+swsH/k1+k2/swsH);
        out.phTotal=ph;
        out.phSws=-std::log10(swsH);
        out.bicarbonateUmolKg=hco3;
        out.co2UmolKg=hco3*swsH/k1;
        out.carbonateUmolKg=hco3*k2/swsH;
        out.borateUmolKg=boron*kb/(kb+totalH);
        const double acidic=freeH+sulfate*freeH/(ks+freeH)+fluoride*freeH/(kf+freeH);
        out.residualUmolKg=hco3+2*out.carbonateUmolKg+out.borateUmolKg
            +1.e6*(kw/swsH-acidic)-taUmolKg;
        return out;
    };
    double lo=0, hi=14;
    if (speciate(lo).residualUmolKg>0 || speciate(hi).residualUmolKg<0) return {};
    for (int i=0;i<56;++i) {
        const double mid=(lo+hi)/2;
        if (speciate(mid).residualUmolKg<0) lo=mid;
        else hi=mid;
    }
    auto result=speciate((lo+hi)/2);
    if (!(std::abs(result.residualUmolKg)<1.e-8)) return {};
    result.valid=true;
    return result;
}
} // namespace aiverse::genesis
