#pragma once
#include "Seawater.h"
#include <cmath>

namespace aiverse::genesis {

// Papadimitriou et al. (2018), table 3. Total hydrogen scale, mol/kg solution.
// Caller restricts use to standard marine composition near the surface.
namespace marine_detail {
struct ColdPK { double first, second; };
inline ColdPK coldConstants(double t,double s) {
    const double r=std::sqrt(s), ln=std::log(t);
    return {-176.48+6.14528*r-0.127714*s+7.396e-5*s*s
                +(9914.37-622.886*r+29.714*s)/t+(26.05129-0.666812*r)*ln,
            -323.52692+27.557655*r+0.154922*s-2.48396e-4*s*s
                +(14763.287-1014.819*r-14.35223*s)/t+(50.385807-4.4630415*r)*ln};
}
} // namespace marine_detail

struct SurfaceChemistry {
    bool continuous=false;
    double phosphateUmolKg=0, silicateUmolKg=0;
};

struct MarineAlkalinity {
    bool valid=false;
    double phTotal=0, phSws=0;
    double borateUmolKg=0, residualUmolKg=0;
    double co2UmolKg=0, bicarbonateUmolKg=0, carbonateUmolKg=0;
    double phosphateAlk=0, silicateAlk=0, coldWeight=0;
};

// GPU-TWIN: exempt — scalar root for one sample in offline diagnostics and Earth histories.
// PSS-78 salinity, zero sea pressure. Standard seawater composition, optional measured nutrients.
// Alkalinity in micromoles of charge per kilogram of solution. See research/alkalinity.
inline MarineAlkalinity marineAlkalinity(double taUmolKg, double dicUmolKg,
                                         double salinity, double temperatureC, bool cold=false,
                                         SurfaceChemistry sample={}) {
    if ((sample.continuous && (!cold || salinity<33)) ||
        !(sample.phosphateUmolKg>=0 && sample.phosphateUmolKg<=10000 &&
          sample.silicateUmolKg>=0 && sample.silicateUmolKg<=10000)) return {};
    const bool subzero=cold && temperatureC<0;
    if (!(taUmolKg>=0 && taUmolKg<=10000 && dicUmolKg>=0 && dicUmolKg<=10000 &&
          salinity>=(subzero?33:5) && salinity<=40 && temperatureC>=(subzero?-2:0) && temperatureC<=39.85)) return {};
    const int sm=int(std::round(1000*salinity));
    const int tm=273150+int(std::round(1000*temperatureC));
    const double s=sm/1000., t=tm/1000., r=std::sqrt(s), ln=std::log(t);

    if (subzero && (temperatureC+273.15<planetary::ocean::freezingK(salinity,0) ||
                    t<planetary::ocean::freezingK(s,0))) return {};

    // Reuse the SDK's Waters et al. (2014) and Millero (1995) SWS constants.
    const auto pk=marine_detail::constants(tm,sm,marine_detail::root(sm));
    double k1=std::pow(10.,-pk.first/1.e8), k2=std::pow(10.,-pk.second/1.e8);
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

    double coldWeight=0;
    if (subzero || (sample.continuous && tm<298150)) {
        // Convert both constants to SWS before interpolating log K on
        // the shared temperature range. This weight is a numerical choice.
        const auto pkCold=marine_detail::coldConstants(t,s);
        const double a=std::pow(10.,-pkCold.first)*swsFactor/totalFactor;
        const double b=std::pow(10.,-pkCold.second)*swsFactor/totalFactor;
        const double x=std::max(0.,(tm-273150)/25000.);
        const double w=x*x*(3-2*x);
        coldWeight=1-w;
        k1=w==0 ? a : std::exp(std::lerp(std::log(a),std::log(k1),w));
        k2=w==0 ? b : std::exp(std::lerp(std::log(b),std::log(k2),w));
    }

    // Yao & Millero (1995), seawater hydrogen scale. Convert silicic
    // acid from mol/kg water to mol/kg solution. See ocean-equilibrium.md.
    double kp1=0,kp2=0,kp3=0,ksi=0;
    if (sample.phosphateUmolKg>0) {
        kp1=std::exp(-4576.752/t+115.54-18.453*ln+(-106.736/t+.69171)*r+(-.65643/t-.01844)*s);
        kp2=std::exp(-8814.715/t+172.1033-27.927*ln+(-160.34/t+1.3566)*r+(.37335/t-.05778)*s);
        kp3=std::exp(-3070.75/t-18.126+(17.27039/t+2.81197)*r+(-44.99486/t-.09984)*s);
    }
    if (sample.silicateUmolKg>0)
        ksi=water*std::exp(-8904.2/t+117.4-19.334*ln+(-458.79/t+3.5913)*u+
            (188.74/t-1.5998)*ionic+(-12.1652/t+.07871)*ionic*ionic);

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
        out.coldWeight=coldWeight;
        if (sample.phosphateUmolKg>0) {
            const double h=swsH;
            const double denom=h*h*h+kp1*h*h+kp1*kp2*h+kp1*kp2*kp3;
            out.phosphateAlk=sample.phosphateUmolKg*(kp1*kp2*(h+2*kp3)-h*h*h)/denom;
        }
        if (sample.silicateUmolKg>0)
            out.silicateAlk=sample.silicateUmolKg*ksi/(ksi+swsH);
        const double acidic=freeH+sulfate*freeH/(ks+freeH)+fluoride*freeH/(kf+freeH);
        out.residualUmolKg=hco3+2*out.carbonateUmolKg+out.borateUmolKg
            +1.e6*(kw/swsH-acidic)-taUmolKg+out.phosphateAlk+out.silicateAlk;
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
