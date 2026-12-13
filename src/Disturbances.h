#pragma once
#include "Genesis.h"
#include "engine/core/Random.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
struct Disturbances {
    int seed=42, bombardmentPermille=500, eruptionPermille=500, tick=0;
    int impacts=0, eruptions=0, impactCount=0, eruptionCount=0;
    int impactChancePpm=0, eruptionChancePpm=0;
    int impactorsPermille=1000, depletionCarry=0;
    // New contributions only. The host applies the residual from earlier pulses.
    int heatMilliK=0, dimmingPermille=0, phosphorusMmol=0, co2Mmol=0, h2Mmol=0;
    int phosphorusTotalMmol=0, co2TotalMmol=0, h2TotalMmol=0;
    int phosphorusLimitMmol=100000, co2LimitMmol=100000, h2LimitMmol=100000;
    Random impactStream{42,1}, eruptionStream{42,2};
};

inline Disturbances startDisturbances(int seed=42,int bombardmentPermille=500,int eruptionPermille=500) {
    if (seed<0 || bombardmentPermille<0 || bombardmentPermille>1000 ||
        eruptionPermille<0 || eruptionPermille>1000)
        throw std::invalid_argument("Invalid disturbance seed or intensity");
    Disturbances d;
    d.seed=seed;
    d.bombardmentPermille=bombardmentPermille;
    d.eruptionPermille=eruptionPermille;
    d.impactStream.reseed(seed,1);
    d.eruptionStream.reseed(seed,2);
    return d;
}

// GPU-TWIN: exempt — two scalar event draws per offline planetary step.
inline void advanceDisturbances(Disturbances& d,int tick,int volcanismPermille) {
    if (tick<1 || tick>maxGenerations || tick!=d.tick+1 ||
        volcanismPermille<0 || volcanismPermille>1000)
        throw std::invalid_argument("Invalid disturbance step or volcanism");
    auto valid=[](int used,int limit){return 0<=used && used<=limit && limit<=100000;};
    if (!valid(d.phosphorusTotalMmol,d.phosphorusLimitMmol) ||
        !valid(d.co2TotalMmol,d.co2LimitMmol) || !valid(d.h2TotalMmol,d.h2LimitMmol))
        throw std::invalid_argument("Invalid remaining disturbance budget");
    d.tick=tick;
    // Two independent streams and a fixed draw schedule keep paired controls aligned.
    d.impactChancePpm=d.bombardmentPermille*d.impactorsPermille/5;
    d.eruptionChancePpm=d.eruptionPermille*volcanismPermille*120/1000;
    d.impacts=int(d.impactStream.below(1000000))<d.impactChancePpm;
    d.eruptions=int(d.eruptionStream.below(1000000))<d.eruptionChancePpm;
    d.impactCount+=d.impacts;
    d.eruptionCount+=d.eruptions;
    const int impact=d.impactStream.range(1,1000)*d.impacts;
    const int eruption=d.eruptionStream.range(1,1000)*d.eruptions;

    // Scattering loss scales with the square of the remaining reservoir.
    const int demand=d.impactorsPermille*d.impactorsPermille+d.depletionCarry;
    const int lost=demand/50000+d.impacts*8+impact/100;
    d.impactorsPermille=std::max(0,d.impactorsPermille-lost);
    d.depletionCarry=d.impactorsPermille ? demand%50000 : 0;

    // Even simultaneous maxima add at most 25 K and 900 permille of dimming.
    d.heatMilliK=18*impact+7*eruption;
    d.dimmingPermille=impact*6/10+eruption*3/10;
    auto draw=[](int& cumulative,int limit,int requested) {
        const int supplied=std::min(requested,limit-cumulative);
        cumulative+=supplied;
        return supplied;
    };
    d.phosphorusMmol=draw(d.phosphorusTotalMmol,d.phosphorusLimitMmol,(impact+9)/10+(eruption+49)/50);
    d.co2Mmol=draw(d.co2TotalMmol,d.co2LimitMmol,3*eruption);
    d.h2Mmol=draw(d.h2TotalMmol,d.h2LimitMmol,2*eruption);
}
} // namespace aiverse::genesis
