#pragma once
#include "Continents.h"
#include "Solvents.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct RegionalClimate {
    int tick=-1, pressurePa=0, waterPermille=0;
    int meanMilliK=0, minMilliK=0, maxMilliK=0;
    int icePermille=0, liquidPermille=0, weatheringPermille=0;
    std::array<int,32> landMilliK{}, oceanMilliK{}, zonalMilliK{};
    std::array<int,32> landIcePermille{}, oceanIcePermille{};
    std::array<int,32> landLiquidPermille{}, oceanLiquidPermille{};
    int seaFreezingMilliK=273160;
    bool operator==(const RegionalClimate&) const = default;
};

namespace regional_detail {
inline constexpr int cells=continentWidth*continentHeight;
static_assert(continentWidth==64 && continentHeight==32);

// Ice Ih saturation pressure, rounded up to mPa. IAPWS R14-08(2011),
// eq. 6, 210..270 K every 5 K, then the triple point. See regional-climate.md.
inline bool supportsIce(int t,int p) {
    if (t>=273160) return false;
    if (p>=612 || t<=210000) return true;
    constexpr int milliPa[]={702,1386,2655,4940,8948,15806,27267,46006,
                             76013,123139,195802,305914,470062,611657};
    const int i=(t-210000)/5000;
    const int span=i==12?3160:5000;
    return std::int64_t(1000*p-milliPa[i])*span>=
           std::int64_t(milliPa[i+1]-milliPa[i])*(t-210000-5000*i);
}

inline int liquid(const RegionalClimate& s,int t,bool sea=false) {
    if (sea && s.pressurePa>=612 && t>=s.seaFreezingMilliK && t<273160) return s.waterPermille;
    return liquidInventory(t,s.pressurePa,{s.waterPermille,0,0})[0];
}

// The two anomalies are opposite multiples of the other surface's area.
// Every strip therefore retains its prescribed mean, even at the T limits.
inline int contrast(const RegionalClimate& s,int i,int base,int anomaly,int land) {
    if (land==0 || land==64) return 0;
    const int sea=64-land;
    const int target=anomaly/4;
    const int previous=s.landMilliK[i]-s.oceanMilliK[i];
    const int forcing=base-s.zonalMilliK[i];
    const int difference=s.tick<0 ? target : (2*previous+target+2*forcing)/3;
    const int positive=std::min((1200000-base)/sea,(base-1)/land);
    const int negative=std::min((base-1)/sea,(1200000-base)/land);
    return std::clamp(std::clamp(difference,-20000,20000)/64,-negative,positive);
}
} // namespace regional_detail

// GPU-TWIN: exempt — bounded area reduction for a single offline climate profile.
inline void measureRegional(RegionalClimate& s,const Continents& map,
                            const std::array<int,32>* moisture=nullptr) {
    const int pressurePa=s.pressurePa, waterPermille=s.waterPermille;
    s.minMilliK=1200000;
    s.maxMilliK=1;
    int ice=0, liquid=0, dry=0;
    std::int64_t temperatures=0, weathering=0;
    for (int i=0;i<continentHeight;++i) {
        const int land=std::popcount(map.rows[i]), sea=continentWidth-land;
        const auto measure=[&](int count,int t,int& frozen,int& wet,bool ocean) {
            wet=regional_detail::liquid(s,t,ocean);
            frozen=!wet && regional_detail::supportsIce(t,pressurePa)?waterPermille:0;
            if (!count) return;
            temperatures+=count*t;
            s.minMilliK=std::min(s.minMilliK,t);
            s.maxMilliK=std::max(s.maxMilliK,t);
            ice+=count*frozen;
            liquid+=count*wet;
        };
        measure(land,s.landMilliK[i],s.landIcePermille[i],s.landLiquidPermille[i],false);
        measure(sea,s.oceanMilliK[i],s.oceanIcePermille[i],s.oceanLiquidPermille[i],true);
        dry+=land;
        const int warmth=std::clamp((s.landMilliK[i]-273160)/20,0,1000);
        weathering+=std::int64_t(land)*s.landLiquidPermille[i]*warmth*(moisture?(*moisture)[i]:1000)/1000;
    }
    s.meanMilliK=int(temperatures/regional_detail::cells);
    s.icePermille=ice/regional_detail::cells;
    s.liquidPermille=liquid/regional_detail::cells;
    s.weatheringPermille=dry?int(weathering/(1000*dry)):0;
}

// GPU-TWIN: exempt — bounded reduction of 32 scalar pairs in one offline
// scenario. The existing map supplies areas, with no cell-level dynamics.
inline void advanceRegional(RegionalClimate& s,const Continents& map,int tick,
                            int referenceMilliK,int pressurePa,int waterPermille,
                            int transportPermille=600,int seaFreezingMilliK=273160) {
    if (seaFreezingMilliK<270000 || seaFreezingMilliK>273160 || tick<0 || tick>512 || s.tick!=tick-1 || map.tick!=tick ||
        referenceMilliK<1 || referenceMilliK>1200000 || pressurePa<1 || pressurePa>10000000 ||
        waterPermille<0 || waterPermille>1000 || transportPermille<0 || transportPermille>1000)
        throw std::invalid_argument("Invalid regional climate forcing, map or tick");

    s.seaFreezingMilliK=seaFreezingMilliK;
    s.pressurePa=pressurePa;
    s.waterPermille=waterPermille;
    // Mean squared odd ordinate is 341. Range of 341 - ordinate² is [-620,340].
    const int amplitude=std::min({(1000-transportPermille)/10,
                                  (referenceMilliK-1)/620,(1200000-referenceMilliK)/340});
    for (int i=0;i<continentHeight;++i) {
        const int land=std::popcount(map.rows[i]), sea=continentWidth-land;
        const int y=31-2*i;
        const int anomaly=(341-y*y)*amplitude;
        const int base=referenceMilliK+anomaly;
        const int delta=regional_detail::contrast(s,i,base,anomaly,land);
        s.zonalMilliK[i]=base;
        s.landMilliK[i]=base+delta*sea;
        s.oceanMilliK[i]=base-delta*land;
    }
    measureRegional(s,map);
    s.tick=tick;
}

// Instantaneous equilibrium under a uniform heat pulse, without advancing time.
inline int regionalLiquid(const RegionalClimate& s,const Continents& map,int extraHeatMilliK=0) {
    if (s.tick<0 || s.tick!=map.tick || extraHeatMilliK<0 || extraHeatMilliK>1200000)
        throw std::invalid_argument("Invalid regional sample or heating");
    int wet=0;
    const auto heated=[&](int t,bool ocean) {
        return regional_detail::liquid(s,std::min(1200000,t+extraHeatMilliK),ocean);
    };
    for (int i=0;i<continentHeight;++i) {
        const int land=std::popcount(map.rows[i]);
        wet+=land*heated(s.landMilliK[i],false)+(continentWidth-land)*heated(s.oceanMilliK[i],true);
    }
    return wet/regional_detail::cells;
}

} // namespace aiverse::genesis
