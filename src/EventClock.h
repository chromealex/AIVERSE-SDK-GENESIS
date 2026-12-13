#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {
struct EventClock {
    int tick=0, resolvedDays=0, substeps=0, dryDays=0;
    int peakHeatMilliK=0, peakDimmingPermille=0;
    int meanHeatMilliK=0, meanDimmingPermille=0;
    std::int64_t heatMilliKDays=0, dimmingPermilleDays=0;
    std::int64_t sampledHeatMilliKDays=0, sampledDimmingPermilleDays=0;
    bool operator==(const EventClock&) const = default;
};

namespace event_clock_detail {
constexpr std::int64_t scale=1000000000000LL;
constexpr int horizon=26;

// GPU-TWIN: exempt — scalar sampling of an isolated pulse in an offline box.
// Return exp(-a/b) scaled by 10^12. Split off whole e-folding times,
// then evaluate exp(-r) for 0 <= r < 1 by backward Taylor recurrence.
// Tabulated factors are round(10^12 exp(-n)) for n = 0..25.
inline std::int64_t decay(int a,int b) {
    constexpr std::int64_t factor[horizon]={
        1000000000000, 367879441171, 135335283237, 49787068368, 18315638889, 6737946999,
        2478752177, 911881966, 335462628, 123409804, 45399930, 16701701,
        6144212, 2260329, 831529, 305902, 112535, 41399,
        15230, 5603, 2061, 758, 279, 103,
        38, 14,
    };
    const int n=a/b;
    if (n>=horizon) return 0;
    auto value=factor[n];
    const int remainder=a%b;
    for (int k=15;k>=1;--k) {
        const int denominator=k*b;
        value=factor[n]-(value*remainder+denominator/2)/denominator;
    }
    return value;
}

// Split before multiplying. The unsplit product can exceed signed 64 bits.
inline std::int64_t dose(std::int64_t scaledDays,int peak) {
    return (scaledDays/scale)*peak+((scaledDays%scale)*peak+scale/2)/scale;
}

inline int mean(std::int64_t integral) {
    // One large step spans exactly 4540 million Julian years / 512.
    constexpr auto numerator=4540000000LL*1461;
    return int((integral*2048+numerator/2)/numerator);
}
} // namespace event_clock_detail

// GPU-TWIN: exempt — diagnostic quadrature for one isolated forcing history.
// The forcing is fresh at the start of this geological step. No inter-step tail.
inline void advanceClock(EventClock& clock,int tick,int heatMilliK,int dimmingPermille,
                         int heatDays,int dustDays,int stepDays,
                         int waterHeadroomMilliK=1200000,int liquidAvailable=0) {
    namespace ec=event_clock_detail;
    if (tick<1 || tick>512 || clock.tick!=tick-1 ||
        heatMilliK<0 || heatMilliK>6600000 || dimmingPermille<0 || dimmingPermille>1000 ||
        heatDays<1 || heatDays>3650 || dustDays<1 || dustDays>3650 ||
        stepDays<1 || stepDays>30 || waterHeadroomMilliK<1 ||
        (liquidAvailable!=0 && liquidAvailable!=1))
        throw std::invalid_argument("Invalid short event or geological tick");

    EventClock next{};
    next.tick=tick;
    next.peakHeatMilliK=heatMilliK;
    next.peakDimmingPermille=dimmingPermille;
    // Analytical exposure A*tau. The omitted tail at 26 tau is less than
    // 0.13 milliK-days even at the largest permitted heat and lifetime.
    next.heatMilliKDays=std::int64_t(heatMilliK)*heatDays;
    next.dimmingPermilleDays=std::int64_t(dimmingPermille)*dustDays;
    next.meanHeatMilliK=ec::mean(next.heatMilliKDays);
    next.meanDimmingPermille=ec::mean(next.dimmingPermilleDays);
    next.resolvedDays=ec::horizon*std::max(heatMilliK ? heatDays : 0,dimmingPermille ? dustDays : 0);
    std::int64_t heat=0, dust=0;
    for (int t=0;t<next.resolvedDays;t+=stepDays) {
        const int dt=std::min(stepDays,next.resolvedDays-t);
        const int twiceMidpoint=2*t+dt;
        const auto h=heatMilliK ? ec::decay(twiceMidpoint,2*heatDays) : 0;
        const auto d=dimmingPermille ? ec::decay(twiceMidpoint,2*dustDays) : 0;
        heat+=dt*h;
        dust+=dt*d;
        if (liquidAvailable && waterHeadroomMilliK<=heatMilliK &&
            heatMilliK*h>=ec::scale*waterHeadroomMilliK) next.dryDays+=dt;
        ++next.substeps;
    }
    next.sampledHeatMilliKDays=ec::dose(heat,heatMilliK);
    next.sampledDimmingPermilleDays=ec::dose(dust,dimmingPermille);
    clock=next;
}
} // namespace aiverse::genesis
