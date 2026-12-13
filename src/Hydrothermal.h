#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

// A subset of the existing Redox hydrogen stock, never an external import.
struct Hydrothermal {
    int tick=0, initialReserveMmol=0, reserveMmol=0;
    int releasedMmol=0, releasedTotalMmol=0, carry=0;
    int activityPermille=0, fixationPermille=0;
    bool operator==(const Hydrothermal&) const = default;
};

inline Hydrothermal startHydrothermal(int initialH2,int ventReservePermille=500) {
    if (initialH2<0 || initialH2>1000000 || ventReservePermille<0 || ventReservePermille>1000)
        throw std::invalid_argument("Invalid initial hydrothermal inventory");
    Hydrothermal v{};
    v.reserveMmol=v.initialReserveMmol=initialH2*ventReservePermille/1000;
    return v;
}

// GPU-TWIN: exempt — bounded stock access and one scalar allocation request
// in a single offline scenario. Redox alone performs the actual transactions.
inline void advanceHydrothermal(Hydrothermal& v,int tick,int volcanismPermille,int liquidPermille,
                                int ventRatePermille,int chemosynthesisPermille,
                                int chemicalCount,int membranePermille) {
    // At full forcing the original reserve is unlocked over 128 intervals.
    constexpr int scale=128000000;
    if (tick<1 || tick>512 || v.tick!=tick-1 || chemicalCount<0)
        throw std::invalid_argument("Invalid hydrothermal tick or population");
    for (int n:{volcanismPermille,liquidPermille,ventRatePermille,chemosynthesisPermille,membranePermille})
        if (n<0 || n>1000) throw std::invalid_argument("Invalid hydrothermal forcing");
    if (v.initialReserveMmol<0 || v.initialReserveMmol>1000000 ||
        v.reserveMmol<0 || v.reserveMmol>v.initialReserveMmol ||
        v.releasedTotalMmol!=v.initialReserveMmol-v.reserveMmol ||
        v.releasedMmol<0 || v.releasedMmol>v.releasedTotalMmol ||
        v.carry<0 || v.carry>=scale || (!v.reserveMmol && v.carry))
        throw std::invalid_argument("Hydrothermal reserve imbalance");

    v.tick=tick;
    v.activityPermille=std::min(volcanismPermille,liquidPermille);
    const auto release=std::int64_t(v.initialReserveMmol)*ventRatePermille*v.activityPermille+v.carry;
    v.releasedMmol=std::min(v.reserveMmol,int(release/scale));
    v.reserveMmol-=v.releasedMmol;
    v.releasedTotalMmol+=v.releasedMmol;
    v.carry=v.reserveMmol?int(release%scale):0;

    // The accessible pool may outlast venting. The opening chemical cohort
    // limits the fraction of reductions requested for light-independent C.
    const int cohort=int(1000LL*chemicalCount/(40LL+chemicalCount));
    v.fixationPermille=chemosynthesisPermille*std::min({cohort,liquidPermille,membranePermille})/1000;
}

} // namespace aiverse::genesis
