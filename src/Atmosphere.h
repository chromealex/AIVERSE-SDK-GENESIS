#pragma once
#include "RegionalClimate.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>

namespace aiverse::genesis {

struct AirCirculation {
    int tick=-1;
    std::array<int,32> deltaMilliK{}, windPermille{}, moisturePermille{};
    std::array<int,32> evaporationPermille{}, precipitationPermille{};
    int evaporationTotal=0, precipitationTotal=0, vapourTotal=0;
    bool operator==(const AirCirculation&) const = default;
};

namespace atmosphere_detail {
// One face may use at most a quarter of the available range on either
// side. Two simultaneous faces thus leave at least half the headroom.
inline int transfer(const RegionalClimate& r,int source,int sink,int mixing) {
    const int available=std::min(r.landMilliK[source],r.oceanMilliK[source])-1;
    const int capacity=1200000-std::max(r.landMilliK[sink],r.oceanMilliK[sink]);
    const int difference=r.zonalMilliK[source]-r.zonalMilliK[sink];
    return std::min({available/4,capacity/4,difference*mixing/4000});
}

// Symmetric exchange between equal-area neighbours, closed at the poles.
inline void mixVapour(std::array<int,32>& vapour,int mixing) {
    auto next=vapour;
    for (int i=0;i<31;++i) {
        const int exchange=(vapour[i]-vapour[i+1])*mixing/4000;
        next[i]-=exchange;
        next[i+1]+=exchange;
    }
    vapour=next;
}
} // namespace atmosphere_detail

// GPU-TWIN: exempt — bounded diagnostic closure for one offline column
// profile. No longitude grid, fluid solver or integration in physical time.
inline void advanceAtmosphere(AirCirculation& a,const RegionalClimate& r,const Continents& map,
                              int airPermille,int rotationPermille) {
    if (r.tick<0 || r.tick>512 || map.tick!=r.tick || a.tick!=r.tick-1 ||
        airPermille<0 || airPermille>1000 || rotationPermille<0 || rotationPermille>5000 ||
        r.pressurePa<1 || r.pressurePa>10000000)
        throw std::invalid_argument("Invalid atmospheric control or regional tick");

    a=AirCirculation{};
    a.tick=r.tick;
    a.moisturePermille.fill(1000);
    if (!airPermille) return;
    const int strength=airPermille*std::min(1000,r.pressurePa/100)/1000;
    const int mixing=strength*2000/(2000+rotationPermille);
    for (int i=0;i<31;++i) {
        const int source=r.zonalMilliK[i]>=r.zonalMilliK[i+1]?i:i+1;
        const int sink=2*i+1-source;
        const int flux=atmosphere_detail::transfer(r,source,sink,mixing);
        a.deltaMilliK[source]-=flux;
        a.deltaMilliK[sink]+=flux;
    }

    // Latitude is represented by 32*abs(sin(phi)). Belt widths and
    // intensities are scenario assumptions, not a meteorological forecast.
    const int edge=std::clamp(32000/(1000+rotationPermille),8,32);
    const int front=edge+3*(32-edge)/4;
    const int drive=std::clamp((r.zonalMilliK[15]-r.zonalMilliK[0])/35,0,1000);
    const int wind=strength*rotationPermille/(rotationPermille+500)*drive/1000;
    for (int i=0;i<32;++i) {
        const int y=std::abs(31-2*i);
        a.windPermille[i]=y<edge?-wind:y<front?wind:-wind/2;
        const int sea=64-std::popcount(map.rows[i]);
        const int warmth=std::clamp(250+(r.oceanMilliK[i]-273160)/40,250,1000);
        const auto source=std::int64_t(sea)*r.oceanLiquidPermille[i]*warmth*strength;
        a.evaporationPermille[i]=int(source/64000000);
        a.evaporationTotal+=a.evaporationPermille[i];
    }

    auto vapour=a.evaporationPermille;
    for (int pass=0;pass<3;++pass) atmosphere_detail::mixVapour(vapour,mixing);
    for (int i=0;i<32;++i) {
        const int y=std::abs(31-2*i);
        const int tropics=std::max(0,700-700*y/edge);
        const int storms=std::max(0,480-70*std::abs(front-y))*rotationPermille/(500+rotationPermille);
        const int rain=vapour[i]*(280+std::max(tropics,storms))/1000;
        a.precipitationPermille[i]=rain;
        a.precipitationTotal+=rain;
        a.vapourTotal+=vapour[i]-rain;
        // Availability conditional on land being present. Apply surface
        // area and liquid-phase eligibility separately at the consumer.
        a.moisturePermille[i]=1000-airPermille+std::min(airPermille,2*rain);
    }
}

} // namespace aiverse::genesis
