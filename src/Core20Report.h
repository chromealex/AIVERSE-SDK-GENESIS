#pragma once
#include "Core20Metrics.h"
#include <optional>

// GPU-TWIN: exempt — post-commit reporting only, no engine state or simulation.
namespace aiverse::genesis::core20::report {
struct Interval {
    I begin, end, births, alive, historyDepth, releases, reuses, coexist;
    std::optional<I> liveDepth;
    std::optional<double> sleepingShare;
};

// Read immediately after metrics::Stream::observe. Counts of births are local to
// this interval. Depth, turnover and coexistence describe the prefix at its end.
inline std::optional<Interval> closed(const metrics::Stream& stream) {
    if (!stream.intervalEnd()) return std::nullopt;
    const auto& s = stream.summary();
    Interval row{s.intervalBegin,s.windows,s.intervalBirths,s.alive,s.maxDepth,
                 s.releases,s.reuses,s.coexist,std::nullopt,std::nullopt};
    if (s.alive) {
        row.liveDepth = s.liveDepth;
        row.sleepingShare = static_cast<double>(s.sleeping)/static_cast<double>(s.alive);
    }
    return row;
}
} // namespace aiverse::genesis::core20::report
