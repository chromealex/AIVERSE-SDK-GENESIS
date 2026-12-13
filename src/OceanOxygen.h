#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct OceanOxygen {
    int tick=0, surfaceMmol=0, deepMmol=0, totalMmol=0, consumedMmol=0;
    int airToSeaMmol=0, surfaceToDeepMmol=0;
    int oxygenPa=0, targetMmol=0, solubilityPermille=0;
    int mixCarry=0; // fractional transfer request, not stored oxygen
    bool operator==(const OceanOxygen&) const = default;
};

// GPU-TWIN: exempt — two scalar layers in one offline reference box.
// Redox has already removed consumed oxygen. The caller subtracts the signed
// airToSeaMmol from the atmosphere and stores totalMmol in its oxygen ledger.
inline void advanceOceanOxygen(OceanOxygen& s,int tick,int atmosphericMmol,int pressurePa,
                               int temperatureMilliK,int liquidPermille,int currentPermille,
                               int remainingMmol) {
    constexpr int limit=1000000;
    if (tick<1 || tick>512 || s.tick!=tick-1 || atmosphericMmol<0 || atmosphericMmol>limit ||
        pressurePa<0 || pressurePa>10000000 || temperatureMilliK<0 || temperatureMilliK>1200000 ||
        liquidPermille<0 || liquidPermille>1000 || currentPermille<0 || currentPermille>1000)
        throw std::invalid_argument("Invalid ocean oxygen forcing");
    if (s.totalMmol<0 || s.totalMmol>limit || s.surfaceMmol<0 || s.surfaceMmol>s.totalMmol ||
        s.deepMmol!=s.totalMmol-s.surfaceMmol || s.mixCarry<=-1000 || s.mixCarry>=1000 ||
        remainingMmol<0 || remainingMmol>s.totalMmol)
        throw std::invalid_argument("Invalid dissolved oxygen balance");

    OceanOxygen next{};
    next.tick=tick;
    next.consumedMmol=s.totalMmol-remainingMmol;
    // Partition the actual withdrawal once, assigning the remainder to depth.
    const int used=s.totalMmol ? int(1LL*next.consumedMmol*s.surfaceMmol/s.totalMmol) : 0;
    int surface=s.surfaceMmol-used;
    int deep=remainingMmol-surface;

    // NIST water Henry coefficient relative to 298.15 K at five-degree knots.
    // Outside this window the endpoint is held fixed, not extrapolated.
    constexpr std::array<int,7> factor{1585,1436,1305,1191,1090,1000,920};
    const int t=std::clamp(temperatureMilliK-273150,0,30000);
    const int i=std::min(5,t/5000), mix=t-i*5000;
    next.solubilityPermille=(factor[i]*(5000-mix)+factor[i+1]*mix+2500)/5000;
    next.oxygenPa=int(1LL*atmosphericMmol*pressurePa/limit);
    const auto capacity=13LL*7800*next.oxygenPa*next.solubilityPermille*liquidPermille;
    next.targetMmol=std::min(limit,int((capacity+500000000000LL)/1000000000000LL));

    if (!liquidPermille) {
        // Collapse of the liquid reservoir vents both layers up to atmospheric
        // headroom. Any excess stays accounted for instead of being deleted.
        const int vent=std::min(remainingMmol,limit-atmosphericMmol);
        next.surfaceToDeepMmol=-std::max(0,vent-surface);
        next.airToSeaMmol=-vent;
    } else {
        // Surface is one fifth of the effective volume. Relax halfway toward
        // its Henry target, then mix a fraction of the concentration contrast.
        const int gap=(next.targetMmol+2)/5-surface;
        const int request=gap>=0 ? (gap+1)/2 : (gap-1)/2;
        next.airToSeaMmol=std::clamp(request,-std::min(surface,limit-atmosphericMmol),
                                     std::min(atmosphericMmol,limit-remainingMmol));
        // Carry only same-direction sub-mmol requests. Quantize the target
        // once to avoid ping-pong near a 1:4 equilibrium at very low stocks.
        const int difference=(4*(remainingMmol+next.airToSeaMmol)+2)/5-deep;
        const int carry=1LL*difference*s.mixCarry>0 ? s.mixCarry : 0;
        const int mixing=difference*currentPermille+carry;
        next.surfaceToDeepMmol=mixing/1000;
        next.mixCarry=mixing%1000;
    }
    next.surfaceMmol=surface+next.airToSeaMmol-next.surfaceToDeepMmol;
    next.deepMmol=deep+next.surfaceToDeepMmol;
    next.totalMmol=next.surfaceMmol+next.deepMmol;
    if (next.surfaceMmol<0 || next.deepMmol<0 || next.totalMmol>limit ||
        next.totalMmol!=remainingMmol+next.airToSeaMmol)
        throw std::logic_error("Unbalanced ocean oxygen transfer");
    s=next;
}

} // namespace aiverse::genesis
