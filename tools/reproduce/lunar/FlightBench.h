#pragma once
#include "FlightCamera.h"
#include "engine/render/Prisma.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <numeric>

namespace lunar::flight {
// Exercise the interactive presentation path without readback. The 12 warmup
// frames are excluded. Timings are wall intervals between callbacks, including
// presentation backpressure and any display cap, not GPU timestamps.
struct FlightBench {
    using Clock=std::chrono::steady_clock;
    static constexpr int warmup=12, start=737, count=828-start;
    Clock::time_point previous{};
    std::array<double,count> ms{};
    int tick=0, resolved=0;
    unsigned minRate=4,maxRate=0;

    template<class Options>
    bool advance(const Options& options, Navigation& nav, const render::Prisma& prisma) {
        const auto now=Clock::now();
        const int frame=tick++-warmup;
        if (frame>0) {
            ms.at(frame-1)=std::chrono::duration<double,std::milli>(now-previous).count();
            const auto& stats=prisma.stats();
            resolved+=int(stats.macroRasterResolved);
            minRate=std::min(minRate,unsigned(stats.macroRasterSamplesPerAxis));
            maxRate=std::max(maxRate,unsigned(stats.macroRasterSamplesPerAxis));
        }
        if (frame==count) {
            std::sort(ms.begin(),ms.end());
            const double mean=std::accumulate(ms.begin(),ms.end(),0.)/count;
            std::printf("Lunar bench frames=%d axis=%u..%u resolved=%d mean_ms=%.3f "
                        "median_ms=%.3f p95_ms=%.3f fps=%.2f\n",count,minRate,maxRate,resolved,
                        mean,ms[count/2],ms[(95*count+99)/100-1],1000./mean);
            std::fflush(stdout);
            return false;
        }
        Options path=options;
        path.frames=start+count;
        nav.set(path.position(start+std::max(0,frame)));
        previous=now;
        return true;
    }
};
} // namespace lunar::flight
