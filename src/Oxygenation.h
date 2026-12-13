#pragma once
#include "OxygenSinks.h"
#include "OceanOxygen.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

// Partition of OxygenSinks::ferrousMmol. Only the shielded part needs storage.
// None of the chronology diagnostics participate in the oxygen transactions.
struct Oxygenation {
    int tick=0, shieldedMmol=0, releasedMmol=0, carry=0;
    int firstProduction=-1, firstCrossing=-1, firstSustained=-1, runLength=0, drops=0;
    int producedMmol=0, consumedMmol=0, initialOxygen=0;
    static constexpr int thresholdPpm=3, persistenceTicks=12;
    int persistentSince() const {
        return runLength>=persistenceTicks ? tick-runLength+1 : -1;
    }
};

inline Oxygenation startOxygenation(const OxygenSinks& s,int initialOxygen,int exposedPermille) {
    if (s.tick || s.ferrousMmol<0 || s.ferrousMmol>1000000 || initialOxygen<0 ||
        initialOxygen>1000000 || exposedPermille<0 || exposedPermille>1000)
        throw std::invalid_argument("Invalid initial oxygen or iron exposure");
    Oxygenation o;
    o.initialOxygen=initialOxygen;
    o.shieldedMmol=s.ferrousMmol-s.ferrousMmol*exposedPermille/1000;
    if (initialOxygen>=o.thresholdPpm) {
        o.firstCrossing=0;
        o.runLength=1;
    }
    return o;
}

// GPU-TWIN: exempt — one scalar inventory split and chronology in an offline box.
inline void advanceOxygenation(Oxygenation& state,OxygenSinks& s,Redox& r,
                               int ironRate,int hydrogenRate,int releasePermille,
                               int weatheringPermille,int wetLandPermille,
                               OceanOxygen* ocean=nullptr,int pressurePa=0,int temperatureMilliK=0,
                               int liquidPermille=0,int currentPermille=0) {
    if (s.tick!=state.tick || state.shieldedMmol<0 || state.shieldedMmol>s.ferrousMmol)
        throw std::invalid_argument("Invalid shielded iron inventory");
    for (int v:{releasePermille,weatheringPermille,wetLandPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid weathering or exposure rate");
    auto next=state;
    const auto request=std::int64_t(next.shieldedMmol)*releasePermille*
                       weatheringPermille*wetLandPermille+next.carry;
    next.releasedMmol=int(request/1000000000);
    next.shieldedMmol-=next.releasedMmol;
    next.carry=next.shieldedMmol ? int(request%1000000000) : 0;
    // The usual sink owner handles competition with hydrogen and energy losses.
    if (ironRate<0 || ironRate>10000) throw std::invalid_argument("Invalid iron rate");
    advanceSinks(s,r,std::min(ironRate,(s.ferrousMmol-next.shieldedMmol)/4),hydrogenRate);
    if (ocean) {
        advanceOceanOxygen(*ocean,r.tick,r.oxygenPpm,pressurePa,temperatureMilliK,
                           liquidPermille,currentPermille,r.dissolvedOxygenMmol);
        r.oxygenPpm-=ocean->airToSeaMmol;
        r.dissolvedOxygenMmol=ocean->totalMmol;
    }
    next.tick=r.tick;
    next.producedMmol+=r.fixed;
    next.consumedMmol+=r.oxidized+s.ironSinkMmol+s.hydrogenSinkMmol;
    if (next.initialOxygen+next.producedMmol-next.consumedMmol!=r.oxygenPpm+r.dissolvedOxygenMmol ||
        s.ferrousMmol<next.shieldedMmol)
        throw std::logic_error("Oxygenation ledger mismatch");
    if (r.fixed && next.firstProduction<0) next.firstProduction=r.tick;
    if (r.oxygenPpm>=next.thresholdPpm) {
        if (next.firstCrossing<0) next.firstCrossing=r.tick;
        ++next.runLength;
        if (next.runLength==next.persistenceTicks && next.firstSustained<0)
            next.firstSustained=next.persistentSince();
    } else {
        if (next.runLength) ++next.drops;
        next.runLength=0;
    }
    state=next;
}
} // namespace aiverse::genesis
