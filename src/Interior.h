#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Interior {
    int tick=0, coreK=0, mantleK=0;
    int mobilityPermille=0, dynamoPermille=0;
    int magneticPermille=0, tectonicPermille=0;
    int weatheringPermille=0, volcanismPermille=0;
    int coreHeatGW=0, adiabaticGW=0, surfaceHeatGW=0, radiogenicGW=0;
    // Signed fractional heat increments in GW times one geological interval.
    int coreCarry=0, mantleCarry=0, decayCarry=0;
    // Longitude in millidegrees east, measured on the same equatorial arc.
    int longitudeA=330000, longitudeB=50000, separationMilliDeg=80000;
    int direction=-1, convergencePermille=0, divergencePermille=0, upliftPermille=0;
    int heatTransportPermille=1000, radiogenicPermille=1000;
    int splitCrust=0, crustSharePermille=350, crustConductivityPermille=1000;
    int crustK=0, crustHeatGW=0, crustRadiogenicGW=0, mantleRadiogenicGW=0;
    int crustCarry=0, mantleCapacity=18000, crustCapacity=0;
    int crustEvolutionPermille=0;
    int crustMassZg=0, mantleMassZg=4027300, crustThicknessM=0;
    int crustSourcePpm=0, mantleSourcePpm=1000000;
    // Gross transfers over the next interval. One packet moves 273 Zg and
    // one unit of heat capacity. Accumulators store sub-packet demand.
    int growthZg=0, recyclingZg=0, growthCarry=0, recyclingCarry=0;
    int extractedSourcePpm=0, recycledSourcePpm=0, advectedGW=0;
    bool operator==(const Interior&) const = default;
};

namespace interior_detail {
inline constexpr int index(int v) { return std::clamp(v,0,1000); }

constexpr int packetZg=273;
constexpr int minCrust=35, maxCrust=160;

inline constexpr void crustExchange(Interior& s) {
    // Mass is derived from capacity, never integrated independently.
    s.crustMassZg=packetZg*s.crustCapacity;
    s.mantleMassZg=4027300-s.crustMassZg;
    s.crustThicknessM=180*s.crustCapacity;
    s.mantleSourcePpm=1000000-s.crustSourcePpm;
    if (!s.crustEvolutionPermille) return;

    const int v=s.tectonicPermille;
    const int hot=index(s.mantleK-1300);
    s.growthCarry+=s.crustEvolutionPermille*(v+hot+s.divergencePermille);
    s.recyclingCarry+=s.crustEvolutionPermille*(v+2*s.convergencePermille)*s.crustCapacity/100;
    int growth=s.growthCarry/1000000, recycling=s.recyclingCarry/1000000;
    s.growthCarry%=1000000;
    s.recyclingCarry%=1000000;
    // At either bound, permit matched exchange and discard excess demand.
    growth=std::min(growth,maxCrust-s.crustCapacity+recycling);
    recycling=std::min(recycling,s.crustCapacity-minCrust+growth);
    s.growthZg=growth*packetZg;
    s.recyclingZg=recycling*packetZg;
    s.advectedGW=growth*s.mantleK-recycling*s.crustK;
    // A single incompatible tracer, normalized before the shared decay.
    s.extractedSourcePpm=int(80LL*s.mantleSourcePpm*s.growthZg/s.mantleMassZg);
    s.recycledSourcePpm=int(1LL*s.crustSourcePpm*s.recyclingZg/s.crustMassZg);
}

inline constexpr int capacityChange(const Interior& s) {
    return (s.growthZg-s.recyclingZg)/packetZg;
}

// Backward Euler for the smaller reservoir with mantle temperature held fixed.
// Conductances are in MW/K. Keep the end temperature as n/d until both
// transfers have been obtained. A negative signed transfer reheats the mantle.
inline constexpr void crustRates(Interior& s) {
    crustExchange(s);
    s.crustRadiogenicGW=int(1LL*s.radiogenicGW*s.crustSourcePpm/1000000);
    s.mantleRadiogenicGW=s.radiogenicGW-s.crustRadiogenicGW;
    constexpr int boundaryK=288;
    const std::int64_t a=(28000+50*s.tectonicPermille)*s.heatTransportPermille/2000;
    const std::int64_t b=8500*s.crustConductivityPermille/s.crustCapacity;
    const std::int64_t d=1000*(s.crustCapacity+capacityChange(s))+a+b;
    const std::int64_t n=1000LL*(s.crustCapacity*s.crustK+s.crustCarry+s.crustRadiogenicGW+s.advectedGW)
                         +a*s.mantleK+b*boundaryK;
    s.crustHeatGW=int((d*s.mantleK-n)*a/(1000*d));
    s.surfaceHeatGW=int((n-d*boundaryK)*b/(1000*d));
}

// Rates reported at this state drive the *next* interval.
inline constexpr void rates(Interior& s) {
    // At high T use a sluggish lid. Cold mantle also suppresses motion.
    const int window=index(std::min(2*(s.mantleK-1100),2700-s.mantleK));
    s.tectonicPermille=window*s.mobilityPermille/1000;
    const int speed=s.tectonicPermille;
    const int contrast=std::max(0,s.coreK-s.mantleK-1300);
    s.coreHeatGW=contrast*(5000+8*speed)/1000;
    s.adiabaticGW=2*s.coreK;
    if (s.splitCrust) {
        crustRates(s);
    } else {
        s.mantleRadiogenicGW=s.radiogenicGW;
        // Scale before rounding. The numerator exceeds 32 bits even at Earth defaults.
        const std::int64_t deltaK=std::max(0,s.mantleK-1250);
        s.surfaceHeatGW=int(deltaK*(28000+50*speed)*s.heatTransportPermille/1000000);
    }
    const int excess=std::max(0,s.coreHeatGW-s.adiabaticGW);
    s.magneticPermille=index(excess/5)*s.dynamoPermille/1000;
    s.weatheringPermille=180+speed/4+570*s.upliftPermille/1000;
    const int hot=index(s.mantleK-1300);
    s.volcanismPermille=(500*hot+200*speed+300*s.divergencePermille)/1000;
}

inline constexpr void drift(Interior& s) {
    const int old=s.separationMilliDeg;
    const int speed=s.tectonicPermille;
    // Reflect the unused part of relative motion at both prescribed bounds.
    // These are markers on two plates. No overlap or jumps across the seam.
    int distance=old+s.direction*4*speed;
    if (distance<=30000) { distance=60000-distance; s.direction=1; }
    if (distance>=160000) { distance=320000-distance; s.direction=-1; }
    const int delta=distance-old;
    s.longitudeA=(s.longitudeA+360000+speed/4-delta/2)%360000;
    s.longitudeB=(s.longitudeA+distance)%360000;
    s.separationMilliDeg=distance;
    s.convergencePermille=std::max(0,-delta)/4;
    s.divergencePermille=std::max(0,delta)/4;
    // Collision-driven topography persists after convergence ceases.
    const int proximity=index((80000-distance)/50);
    s.upliftPermille=(9*s.upliftPermille+s.convergencePermille*proximity/1000)/10;
}
} // namespace interior_detail

inline constexpr Interior startInterior(int interiorPermille,int mobilityPermille,int dynamoPermille,
                                        int heatTransportPermille=1000,int radiogenicPermille=1000,
                                        int splitCrust=0,int crustSharePermille=350,
                                        int crustConductivityPermille=1000,int crustEvolutionPermille=0) {
    for (int value:{interiorPermille,mobilityPermille,dynamoPermille,crustSharePermille,crustEvolutionPermille})
        if (value<0 || value>1000) throw std::invalid_argument("Expected interior indices in 0..1000");
    for (int value:{heatTransportPermille,radiogenicPermille,crustConductivityPermille})
        if (value<250 || value>3000) throw std::invalid_argument("Expected thermal factors in 250..3000");
    if (splitCrust!=0 && splitCrust!=1) throw std::invalid_argument("Expected splitCrust 0 or 1");
    if (!splitCrust && crustEvolutionPermille)
        throw std::invalid_argument("Crust evolution requires splitCrust=1");
    Interior s{};
    s.heatTransportPermille=heatTransportPermille;
    s.radiogenicPermille=radiogenicPermille;
    s.coreK=3500+2*interiorPermille;
    s.mantleK=1480+interiorPermille;
    s.radiogenicGW=44*interiorPermille*radiogenicPermille/1000;
    s.splitCrust=splitCrust;
    s.crustSharePermille=crustSharePermille;
    s.crustConductivityPermille=crustConductivityPermille;
    if (splitCrust) {
        s.crustEvolutionPermille=crustEvolutionPermille;
        s.crustSourcePpm=1000*crustSharePermille;
        s.crustCapacity=100;
        s.mantleCapacity-=s.crustCapacity;
        s.crustK=288+(s.mantleK-288)/3;
    }
    s.mobilityPermille=mobilityPermille;
    s.dynamoPermille=dynamoPermille;
    interior_detail::rates(s);
    return s;
}

// GPU-TWIN: exempt — one scalar core, mantle, optional crust and pair of markers in an offline scenario.
inline constexpr void advanceInterior(Interior& s,int tick) {
    if (tick<1 || tick>512 || s.tick!=tick-1)
        throw std::invalid_argument("Expected next interior tick in 1..512");
    // Use the same opening CMB transfer in both thermal reservoirs.
    s.coreCarry-=s.coreHeatGW;
    if (s.splitCrust) {
        // Rebase the signed heat remainders onto the new capacities. Each
        // packet exports its donor's opening sensible heat exactly once.
        const int change=interior_detail::capacityChange(s);
        s.crustCapacity+=change;
        s.mantleCapacity-=change;
        s.crustSourcePpm+=s.extractedSourcePpm-s.recycledSourcePpm;
        s.crustCarry+=s.advectedGW-change*s.crustK;
        s.mantleCarry+=change*s.mantleK-s.advectedGW;
        s.crustCarry+=s.crustHeatGW+s.crustRadiogenicGW-s.surfaceHeatGW;
        s.crustK+=s.crustCarry/s.crustCapacity;
        s.crustCarry%=s.crustCapacity;
    }
    const int mantleLoss=s.splitCrust ? s.crustHeatGW : s.surfaceHeatGW;
    s.mantleCarry+=s.coreHeatGW+s.mantleRadiogenicGW-mantleLoss;
    s.coreK+=s.coreCarry/6000;
    s.mantleK+=s.mantleCarry/s.mantleCapacity;
    s.coreCarry%=6000;
    s.mantleCarry%=s.mantleCapacity;
    s.decayCarry+=3*s.radiogenicGW;
    s.radiogenicGW-=s.decayCarry/1000;
    s.decayCarry%=1000;
    interior_detail::drift(s);
    interior_detail::rates(s);
    s.tick=tick;
}

} // namespace aiverse::genesis
