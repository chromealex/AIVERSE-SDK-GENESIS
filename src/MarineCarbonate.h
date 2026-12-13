#pragma once
#include "Carbonate.h"

namespace aiverse::genesis {

// Weiss & Price (1980) partial-pressure ratio. Units of 1/1000.
// GPU-TWIN: exempt — one scalar offline activity diagnostic.
inline int marineWaterActivity(int salinityMilli) {
    if (salinityMilli<0 || salinityMilli>40000) return 0;
    // exp(-x), x <= 0.02176, evaluated at scale 1e9.
    using I=std::int64_t;
    const I x=544LL*salinityMilli;
    I term=1000000000, sum=term;
    for (int i=1;i<=5;++i) {
        term=-term*x/(1000000000LL*i);
        sum+=term;
    }
    return int((sum+500000)/1000000);
}

namespace marine_detail {
using I=std::int64_t;
inline constexpr I unit=10000000000LL;

// sqrt(practical salinity) at scale 1e8.
inline I root(I salinityMilli) {
    const I target=salinityMilli*10000000000000LL;
    I lo=0,hi=700000000;
    while (lo+1<hi) {
        const I mid=(lo+hi)/2;
        if (mid*mid<=target) lo=mid;
        else hi=mid;
    }
    return lo;
}

// ln(T) at scale 1e10. |(T-300)/(T+300)| < 0.047.
inline I logTemperature(I t) {
    const I z=(t-300000)*unit/(t+300000);
    const I z2=z*z/unit;
    I term=z,sum=z;
    for (int n=3;n<=9;n+=2) {
        term=term*z2/unit;
        sum+=term/n;
    }
    return 57037824747LL+2*sum;
}

// EOS-80 density at 1 atm in 1e-8 kg/L. Horner coefficients at scale 1e12.
inline I density(I t,I s,I sqrtS) {
    auto mul=[&](I x){return x*(t-273150)/1000;};
    const I pure=999842594000000LL+mul(67939520000LL+mul(-9095290000LL+
                 mul(100168500+mul(-1120083+mul(6536)))));
    const I a=824493000000LL+mul(-4089900000LL+mul(76438000+mul(-824670+mul(5388))));
    const I b=-5724660000LL+mul(102270000+mul(-1654600));
    const I rho=pure+(a+b*sqrtS/100000000+483140000*s/1000)*s/1000;
    return (rho+5000000)/10000000;
}

struct PK { I first,second,water; };
// All constants on the seawater pH scale (mol/kg of solution).
inline PK constants(I t,I s,I sqrtS) {
    const I ln=logTemperature(t);
    const auto rootTerm=[&](I x){return x*sqrtS/100000000;};
    // Waters, Millero & Woosley (2014), corrected coefficients.
    const I first=-1263404800000LL+6320813*unit/t+19568224*ln/1000000
        +rootTerm(134091600000LL-5313642*unit/(10*t)-20669166*ln/10000000)
        +(316460000-5713*unit/t)*s/1000-518950*s*s/1000000;
    const I second=-901833300000LL+5143692*unit/t+14613358*ln/1000000
        +rootTerm(212258900000LL-7793444*unit/(10*t)-33534679*ln/10000000)
        +(1245087000-1991739*unit/(100*t))*s/1000-3724300*s*s/1000000;
    // Millero (1995). Convert natural ln Kw to -log10 Kw.
    const I logKw=1489802000000LL-13847260*unit/t-236521*ln/10000
        +rootTerm(-59770000000LL+118670*unit/t+10495*ln/10000)-161500000*s/1000;
    return {(first+50)/100,(second+50)/100,(-logKw*1000000+115129254)/230258509};
}
} // namespace marine_detail

// GPU-TWIN: exempt — a single offline diagnostic using the common scalar root.
inline Carbonate marineCarbonateState(int carbonMmol,int volumeL,int alkalinityMicroEqL,
                                      int temperatureMilliK,int salinityMilli) {
    if (salinityMilli==0)
        return carbonateState(carbonMmol,volumeL,alkalinityMicroEqL,temperatureMilliK);
    if (salinityMilli<1000 || salinityMilli>40000 ||
        temperatureMilliK<273150 || temperatureMilliK>313000 ||
        carbonMmol<0 || carbonMmol>3000000 || volumeL<1000 || volumeL>100000000 ||
        carbonMmol>10*volumeL || alkalinityMicroEqL<0 || alkalinityMicroEqL>10000) return {};
    using I=std::int64_t;
    const I root=marine_detail::root(salinityMilli);
    const I rho=marine_detail::density(temperatureMilliK,salinityMilli,root);
    const auto k=marine_detail::constants(temperatureMilliK,salinityMilli,root);
    // Convert mol/L to mol/kg without overflowing a signed 64-bit product.
    const I molar=(I(carbonMmol)*1000000000000LL+volumeL/2)/volumeL;
    const I total=(molar*1000+rho/2)/rho;
    const I alk=(I(alkalinityMicroEqL)*1000000000000LL+rho/2)/rho;
    return carbonate_detail::partition(carbonMmol,total,alk,k.first,k.second,k.water,rho);
}
} // namespace aiverse::genesis
