#pragma once
#include "AirSeaCarbon.h"
#include "MarineAlkalinity.h"
#include "Seawater.h"
#include "SpatialChemistry.h"

namespace aiverse::genesis {

struct OceanInputs {
    int marine=0, salinityMilli=35000, initialAirPermille=100, exchangePermille=250;
    int sourceRegion2=0, sourceRegion3=0, sourceRegion4=0;
    int salineFreezing=0, extendedAlkalinity=0;
    int coldChemistry=0, coldWork=0, coldExchange=0;
    int continuousCarbonate=0;
};

using OceanBands=std::array<int,64>;
struct MarineLedger {
    int airMmol=0, aqueousMmol=0, openingAirMmol=0, airWeatheredMmol=0;
    int absorbedMmol=0, outgassedMmol=0, activeInterfaces=0;
    int sources=0;
    std::array<int,4> regions{};
    OceanBands activity{}, airShare{}, freeBefore{}, flux{}, target{}, valid{};
};

inline std::array<int,4> oceanRegions(const OceanInputs& o,int first) {
    std::array<int,4> sites{first,o.sourceRegion2,o.sourceRegion3,o.sourceRegion4};
    for (int i=0;i<4;++i)
        if (sites[i]<0 || sites[i]>64 || (i && sites[i] && !sites[i-1]))
            throw std::invalid_argument("Provide consecutive source regions in 1..64");
    std::sort(sites.begin(),std::find(sites.begin(),sites.end(),0));
    for (int i=1;i<4;++i)
        if (sites[i] && sites[i]==sites[i-1]) throw std::invalid_argument("Duplicate source region");
    return sites;
}

inline void validateOcean(const OceanInputs& o,int first) {
    if (o.marine<0 || o.marine>1 || o.initialAirPermille<0 || o.initialAirPermille>1000 ||
        o.exchangePermille<0 || o.exchangePermille>1000 || o.salinityMilli<0 || o.salinityMilli>40000 ||
        (o.salinityMilli && o.salinityMilli<1000))
        throw std::invalid_argument("Invalid ocean controls");
    if (o.salineFreezing<0 || o.salineFreezing>1 || o.extendedAlkalinity<0 || o.extendedAlkalinity>1 ||
        (o.salineFreezing && (!o.marine || o.salinityMilli<4000)) ||
        (o.extendedAlkalinity && (!o.marine || o.salinityMilli<5000)))
        throw std::invalid_argument("Outside surface ocean model domain");
    if (o.continuousCarbonate<0 || o.continuousCarbonate>1 ||
        (o.continuousCarbonate && !o.coldChemistry))
        throw std::invalid_argument("Continuous carbonate requires cold chemistry");
    if (o.coldChemistry<0 || o.coldChemistry>1 || o.coldWork<0 || o.coldWork>1 ||
        o.coldExchange<0 || o.coldExchange>2 ||
        (o.coldChemistry && (!o.extendedAlkalinity || !o.salineFreezing || o.salinityMilli<33000)) ||
        ((o.coldWork || o.coldExchange) && !o.coldChemistry))
        throw std::invalid_argument("Invalid cold ocean controls");
    oceanRegions(o,first);
}

// GPU-TWIN: exempt — scalar conversions for one offline Earth column.
inline int surfaceFreezingMilliK(const OceanInputs& o) {
    return o.salineFreezing ? int(std::ceil(1000*planetary::ocean::freezingK(o.salinityMilli/1000.,0)))
                            : 273160;
}

inline Carbonate localCarbonate(int carbon,int volume,int alk,int temp,int salinity,bool enabled,
                                bool extended=false,bool cold=false,bool continuous=false) {
    if (!enabled) return {1,0,carbon,0,0,0};
    if (volume<1000) return {};
    if (!extended || !salinity) return marineCarbonateState(carbon,volume,alk,temp,salinity);
    if (temp<(cold?271150:273150) || temp>313000 || salinity<5000 || salinity>40000 ||
        volume>100000000 || carbon<0 || carbon>3000000 || carbon>10*volume ||
        alk<0 || alk>10000) return {};
    const double rho=marine_detail::density(temp,salinity,marine_detail::root(salinity))/1.e8;
    const double kg=volume*rho;
    const auto a=marineAlkalinity(alk/rho,1000.*carbon/kg,salinity/1000.,(temp-273150)/1000.,cold,{continuous});
    if (!a.valid) return {};
    // Round cumulative boundaries to preserve the integer DIC ledger, including DIC=0.
    const int free=std::clamp(int(std::lround(a.co2UmolKg*kg/1000)),0,carbon);
    const int bound=std::clamp(int(std::lround((a.co2UmolKg+a.bicarbonateUmolKg)*kg/1000)),free,carbon);
    return {1,int(std::lround(1000*a.phSws)),free,bound-free,carbon-bound,
            int(std::lround(1000*rho*a.residualUmolKg))};
}

// GPU-TWIN: exempt — partition of one reference column over its 32 ocean
// bands in the offline experiment. Only one atmospheric inventory exists.
inline void exchangeCarbon(MarineLedger& s,OceanBands& dissolved,const OceanBands& wet,
                           const OceanBands& area,const OceanBands& volume,const OceanBands& background,
                           const OceanBands& temperature,int pressure,int tick,int alk,bool carbonate,
                           const OceanInputs& o) {
    s.openingAirMmol=s.airMmol;
    s.airShare=spatial_p_detail::split(s.airMmol,area,tick);
    for (int k=32;k<64;++k) {
        if (!wet[k] || !s.activity[k] || volume[k]<1000) continue;
        const auto aq=localCarbonate(dissolved[k],volume[k],alk,temperature[k],o.salinityMilli,
                                     carbonate,o.extendedAlkalinity,o.coldChemistry,o.continuousCarbonate);
        if (!aq.valid) continue;
        const auto gas=airSeaCarbon(temperature[k],pressure,o.salinityMilli,volume[k],
                                    s.airShare[k],aq.co2Mmol,o.exchangePermille,background[k],o.coldExchange);
        s.valid[k]=gas.valid;
        s.activeInterfaces+=gas.valid;
        s.freeBefore[k]=aq.co2Mmol;
        s.target[k]=gas.targetMmol;
        const int flux=s.flux[k]=gas.fluxMmol;
        if (flux>s.airShare[k] || -flux>aq.co2Mmol)
            throw std::logic_error("Overdrawn CO2 exchange");
        dissolved[k]+=flux;
        s.absorbedMmol+=std::max(0,flux);
        s.outgassedMmol+=std::max(0,-flux);
    }
    s.airMmol+=s.outgassedMmol-s.absorbedMmol;
}

inline void closeOcean(MarineLedger& s,int total,int weathered,int returned) {
    // All dark and photosynthetic withdrawals came from the aqueous share.
    // Geological weathering removes the same fraction from both labels.
    const int before=total+weathered-returned;
    if (s.airMmol<0 || before<s.airMmol)
        throw std::logic_error("Air inventory spent as dissolved carbon");
    s.airWeatheredMmol=before ? int(1LL*weathered*s.airMmol/before) : 0;
    s.airMmol+=returned-s.airWeatheredMmol;
    s.aqueousMmol=total-s.airMmol;
    if (s.aqueousMmol<0 || s.airMmol<0) throw std::logic_error("Negative inorganic carbon label");
}
} // namespace aiverse::genesis
