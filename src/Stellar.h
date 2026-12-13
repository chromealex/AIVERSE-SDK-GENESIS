#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {
struct Stellar {
    int tick=0, ageMilliMa=0;
    int orbitMilliAu=0, gravityMilliG=0, escapePermille=0;
    int luminosityPermille=0, fluxPermille=0, xuvPermille=0, stressPermille=0;
    int initialPressurePa=0, pressurePa=0, backgroundPa=0;
    int lossPa=0, lostPa=0; // latest transfer and cumulative loss
    std::int64_t carry=0;
    bool operator==(const Stellar&) const = default;
};

namespace stellar_detail {
inline void validate(int pressure,int orbit,int gravity,int escape,int magnetic) {
    if (pressure<1 || pressure>10000000 || orbit<500 || orbit>3000 ||
        gravity<100 || gravity>5000 || escape<0 || escape>1000 ||
        magnetic<0 || magnetic>1000)
        throw std::invalid_argument("Invalid stellar forcing or pressure");
}

// Ribas et al. (2005) exponent, normalized to the trial age 4540 Ma.
// Knots = round(1000 * (4540 / ageMa)^1.23). Early forcing is capped.
// GPU-TWIN: exempt — bounded reference lookup for one offline planet.
inline int relativeXuv(int ageMilliMa) {
    struct Knot { int ma, flux; };
    static constexpr Knot grid[]={
        {100,109189}, {110,97110}, {120,87254}, {130,79073}, {140,72184},
        {150,66311}, {165,58976}, {180,52990}, {200,46549}, {220,41400},
        {245,36266}, {270,32181}, {300,28270}, {330,25142}, {365,22211},
        {400,19845}, {445,17406}, {490,15461}, {540,13719}, {600,12052},
        {660,10719}, {730,9469}, {810,8332}, {900,7319}, {1000,6430},
        {1110,5655}, {1230,4984}, {1360,4405}, {1510,3873}, {1670,3422},
        {1850,3017}, {2050,2659}, {2270,2346}, {2500,2083}, {2770,1836},
        {3070,1618}, {3400,1427}, {3770,1257}, {4180,1107}, {4540,1000},
    };
    if (ageMilliMa<=100000) return grid[0].flux;
    Knot lo=grid[0];
    for (auto hi:grid) {
        if (hi.ma*1000>=ageMilliMa) {
            const int width=(hi.ma-lo.ma)*1000;
            const auto mix=std::int64_t(lo.flux)*(hi.ma*1000-ageMilliMa)+
                           std::int64_t(hi.flux)*(ageMilliMa-lo.ma*1000);
            return int((mix+width/2)/width);
        }
        lo=hi;
    }
    throw std::invalid_argument("Stellar age exceeds reference interval");
}

// GPU-TWIN: exempt — scalar boundary conditions for one offline planet.
inline void forcing(Stellar& s,int magnetic) {
    s.ageMilliMa=int((4540000LL*s.tick+256)/512);
    // Gough (1981), L/L0 = 1 / [1 + 0.4(1 - t/t0)].
    const int denominator=7*512-2*s.tick;
    s.luminosityPermille=(5000*512+denominator/2)/denominator;
    const int square=s.orbitMilliAu*s.orbitMilliAu;
    const auto atOrbit=[square](int source) {
        return int((std::int64_t(source)*1000000+square/2)/square);
    };
    s.fluxPermille=atOrbit(s.luminosityPermille);
    s.xuvPermille=atOrbit(relativeXuv(s.ageMilliMa));
    // Activity proxy with a separate 25% charged-particle contribution.
    // The field does not attenuate the reported photons or turn off escape.
    const int scale=12000+s.xuvPermille;
    s.stressPermille=(s.xuvPermille*(1000-magnetic/4)+scale/2)/scale;
}
} // namespace stellar_detail

inline Stellar startStellar(int pressurePa,int orbitMilliAu,int gravityMilliG,
                            int escapePermille,int magneticPermille) {
    stellar_detail::validate(pressurePa,orbitMilliAu,gravityMilliG,escapePermille,magneticPermille);
    Stellar s{};
    s.initialPressurePa=s.pressurePa=pressurePa;
    s.backgroundPa=pressurePa/2;
    s.orbitMilliAu=orbitMilliAu;
    s.gravityMilliG=gravityMilliG;
    s.escapePermille=escapePermille;
    stellar_detail::forcing(s,magneticPermille);
    return s;
}

struct Outgassing {
    int tick=0, outgasPermille=0;
    int initialNitrogenPa=0, initialCO2Mmol=0, initialH2Mmol=0;
    int nitrogenPa=0, co2Mmol=0, h2Mmol=0;
    int releasedPa=0, releasedCO2Mmol=0, releasedH2Mmol=0;
    int totalPa=0, totalCO2Mmol=0, totalH2Mmol=0;
    int carryPa=0, carryCO2Mmol=0, carryH2Mmol=0;
    bool operator==(const Outgassing&) const = default;
};

namespace stellar_detail {
inline constexpr int releaseScale=128000000;

inline void checkSource(int initial,int remaining,int released,int total,int carry,int limit) {
    if (initial<0 || initial>limit || remaining<0 || remaining>initial ||
        total!=initial-remaining || released<0 || released>total ||
        carry<0 || carry>=releaseScale || (!remaining && carry))
        throw std::invalid_argument("Invalid outgassing reservoir");
}

inline void checkSupply(const Outgassing& d,int volcanism) {
    if (volcanism<0 || volcanism>1000 || d.outgasPermille<0 || d.outgasPermille>1000)
        throw std::invalid_argument("Invalid outgassing or volcanism index");
    checkSource(d.initialNitrogenPa,d.nitrogenPa,d.releasedPa,d.totalPa,d.carryPa,1000000);
    checkSource(d.initialCO2Mmol,d.co2Mmol,d.releasedCO2Mmol,d.totalCO2Mmol,d.carryCO2Mmol,100000);
    checkSource(d.initialH2Mmol,d.h2Mmol,d.releasedH2Mmol,d.totalH2Mmol,d.carryH2Mmol,100000);
}

inline void checkStep(const Stellar& s,int tick,int magnetic,int suppliedPa) {
    validate(s.initialPressurePa,s.orbitMilliAu,s.gravityMilliG,s.escapePermille,magnetic);
    const int available=s.initialPressurePa/2+suppliedPa;
    if (tick<1 || tick>512 || s.tick!=tick-1 ||
        s.lostPa<0 || s.lostPa>available ||
        s.backgroundPa!=available-s.lostPa ||
        s.pressurePa!=s.initialPressurePa+suppliedPa-s.lostPa ||
        s.carry<0 || s.carry>=10000000LL*s.gravityMilliG || (!s.backgroundPa && s.carry))
        throw std::invalid_argument("Invalid stellar tick or inert gas budget");
}

// GPU-TWIN: exempt — scalar transfer from a finite reservoir in one offline box.
inline int release(int rate,int& stock,int& total,int& carry) {
    const auto request=std::int64_t(stock)*rate+carry;
    const int amount=int(request/releaseScale);
    stock-=amount;
    total+=amount;
    carry=stock ? int(request%releaseScale) : 0;
    return amount;
}

// GPU-TWIN: exempt — one finite inert-gas balance for an offline box.
inline void advance(Stellar& s,int tick,int magneticPermille,int addedPa) {
    s.pressurePa+=addedPa;
    s.backgroundPa+=addedPa;
    const auto denominator=10000000LL*s.gravityMilliG;
    s.tick=tick;
    stellar_detail::forcing(s,magneticPermille);
    // Illustrative fractional sink, not an energy-limited escape solution.
    // The transferable column excludes reactive inventories.
    const auto request=std::int64_t(s.backgroundPa)*s.escapePermille*s.xuvPermille+s.carry;
    s.lossPa=std::min(s.backgroundPa,int(request/denominator));
    s.backgroundPa-=s.lossPa;
    s.lostPa+=s.lossPa;
    s.pressurePa-=s.lossPa;
    s.carry=s.backgroundPa ? request%denominator : 0;
}
} // namespace stellar_detail

inline Outgassing startOutgassing(int nitrogenPa,int co2Mmol,int h2Mmol,int outgasPermille) {
    Outgassing d{};
    d.outgasPermille=outgasPermille;
    d.initialNitrogenPa=d.nitrogenPa=nitrogenPa;
    d.initialCO2Mmol=d.co2Mmol=co2Mmol;
    d.initialH2Mmol=d.h2Mmol=h2Mmol;
    stellar_detail::checkSupply(d,0);
    return d;
}

inline void advanceStellar(Stellar& s,int tick,int magneticPermille) {
    stellar_detail::checkStep(s,tick,magneticPermille,0);
    stellar_detail::advance(s,tick,magneticPermille,0);
}

// GPU-TWIN: exempt — three scalar stock transfers in a single offline scenario.
inline void advanceStellar(Stellar& s,int tick,int magneticPermille,Outgassing& d,int volcanismPermille) {
    stellar_detail::checkSupply(d,volcanismPermille);
    stellar_detail::checkStep(s,tick,magneticPermille,d.totalPa);
    if (d.tick!=s.tick || s.initialPressurePa>10000000-d.initialNitrogenPa)
        throw std::invalid_argument("Incompatible stellar and outgassing states");
    const int rate=d.outgasPermille*volcanismPermille;
    d.tick=tick;
    d.releasedPa=stellar_detail::release(rate,d.nitrogenPa,d.totalPa,d.carryPa);
    d.releasedCO2Mmol=stellar_detail::release(rate,d.co2Mmol,d.totalCO2Mmol,d.carryCO2Mmol);
    d.releasedH2Mmol=stellar_detail::release(rate,d.h2Mmol,d.totalH2Mmol,d.carryH2Mmol);
    stellar_detail::advance(s,tick,magneticPermille,d.releasedPa);
}
} // namespace aiverse::genesis
