#pragma once
#include "ChemicalWork.h"
#include "Seawater.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct AirSeaCarbon {
    int valid=0, targetMmol=0, fluxMmol=0;
    int solubilityNano=0, pCO2Pa=0;
    bool operator==(const AirSeaCarbon&) const = default;
};

namespace air_sea_detail {
// Weiss (1974), eq. 12, table I, litre column. K0 in nmol/(L atm).
inline int solubility(int milliK,int salinityMilli) {
    constexpr std::int64_t scale=1000000000;
    const auto logT=chemical_work_detail::logNano(milliK)-chemical_work_detail::logNano(100000);
    const auto fresh=-58093100000LL+9050690000000000LL/milliK+22294*logT/1000;
    const auto salt=27766000LL-25888000LL*milliK/100000+
                    5057800LL*milliK*milliK/10000000000LL;
    // exp(ln K0 + 5 ln 2) / 32. The shifted argument has magnitude < 1.
    const auto z=fresh+salt*salinityMilli/1000+3465735903LL;
    auto series=scale;
    for (int i=14;i>0;--i) series=scale+series*z/(scale*i);
    return int((series+16)/32);
}
} // namespace air_sea_detail

struct OpenWaterCO2 {
    bool valid=false;
    double schmidt=0, kCmHour=0, k0MolLAtm=0, fluxMmolM2Day=0;
};

// GPU-TWIN: exempt — isolated wind/flux diagnostic at SP=35.
// Wanninkhof (2014), 10 m RMS wind. Positive = atmosphere to water.
// Restricted to the cold end of Weiss table II. No ice cover or step duration inferred.
inline OpenWaterCO2 openWaterCO2(double t,double rmsWind,double deltaFugacityUatm) {
    if (!(t>=-1 && t<=0 && rmsWind>=4 && rmsWind<=15 && std::isfinite(deltaFugacityUatm))) return {};
    const double sc=2116.8+t*(-136.25+t*(4.7353+t*(-.092307+t*.0007555)));
    const double k=.251*rmsWind*rmsWind*std::sqrt(660./sc);
    const double k0=air_sea_detail::solubility(273150+int(std::lround(1000*t)),35000)/1.e9;
    const double flux=.24*k*k0*deltaFugacityUatm;
    if (!std::isfinite(flux)) return {};
    return {true,sc,k,k0,flux};
}

// GPU-TWIN: exempt — one scalar equilibrium bracket for a finite offline box.
inline AirSeaCarbon airSeaCarbon(int temperatureMilliK,int pressurePa,int salinityMilli,
                                 int volumeL,int airMmol,int freeMmol,int exchangePermille,
                                 int inertMmol=1000000,int coldExchange=0) {
    constexpr int limit=3000000;
    if (coldExchange<0 || coldExchange>2 || temperatureMilliK<1 || temperatureMilliK>1200000 || pressurePa<0 || pressurePa>10000000 ||
        salinityMilli<0 || salinityMilli>40000 || volumeL<1000 || volumeL>100000000 ||
        airMmol<0 || airMmol>limit || freeMmol<0 || freeMmol>limit ||
        exchangePermille<0 || exchangePermille>1000 || inertMmol<1 || inertMmol>1000000)
        throw std::invalid_argument("Invalid air-sea carbon state");
    if (temperatureMilliK>313150 || !pressurePa) return {};
    // Weiss table II includes -1 C. Mode 2 explicitly extrapolates the
    // equation further, down to the liquid limit or -2 C, whichever is warmer.
    if (temperatureMilliK<273150 &&
        (!coldExchange || salinityMilli<33000 || pressurePa<612 ||
         temperatureMilliK<(coldExchange==1?272150:271150) ||
         temperatureMilliK/1000.<planetary::ocean::freezingK(salinityMilli/1000.,0))) return {};

    AirSeaCarbon result;
    result.valid=1;
    result.solubilityNano=air_sea_detail::solubility(temperatureMilliK,salinityMilli);
    const int gas=airMmol+inertMmol;
    result.pCO2Pa=int((std::int64_t(pressurePa)*airMmol+gas/2)/gas);

    // K0 * V * P / 1 atm in mmol for pure CO2. Split the exact quotient
    // before applying V: the remainder times V is < 1.014e19 (uint64).
    constexpr std::uint64_t divisor=101325000000ULL;
    const auto scaled=std::uint64_t(result.solubilityNano)*pressurePa;
    const auto tail=(scaled%divisor)*volumeL;
    const auto whole=(scaled/divisor)*volumeL+tail/divisor;
    const auto fraction=tail%divisor;
    const int total=airMmol+freeMmol;
    // Sign of aqueous inventory minus saturation at the *remaining* air
    // abundance. Cross multiply and compare the fractional tail exactly.
    auto side=[&](int water) {
        const auto air=std::uint64_t(total-water);
        const auto aqueous=std::uint64_t(water)*(air+inertMmol);
        const auto saturated=whole*air+fraction*air/divisor;
        if (aqueous!=saturated) return aqueous<saturated ? -1 : 1;
        return fraction*air%divisor ? -1 : 0;
    };
    const int initial=side(freeMmol);
    const int direction=-initial;
    int lo=0,hi=direction>0 ? std::min(airMmol,limit-freeMmol) : std::min(freeMmol,limit-airMmol);
    if (!initial) hi=0;
    while (lo<hi) {
        const int mid=(lo+hi+1)/2;
        if (direction*side(freeMmol+direction*mid)<=0) lo=mid;
        else hi=mid-1;
    }
    result.targetMmol=freeMmol+direction*lo;
    result.fluxMmol=int(std::int64_t(direction)*lo*exchangePermille/1000);
    return result;
}

} // namespace aiverse::genesis
