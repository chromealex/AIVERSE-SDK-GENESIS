#pragma once
#include "Core20Types.h"
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>

namespace aiverse::genesis::core20::evidence {
using Count = std::uint64_t;
struct Light {
    bool offered;
    Count credited;
};
struct Closing {
    Count number, living, active, births, deaths;
    std::optional<Count> verifiedLiveDepth;
    std::optional<Light> light;
};
// Read the committed ECS component and its matching accepted step, never a proposal.
inline Closing project(const State& closed, const Step& accepted) {
    if (closed.index <= 0 || accepted.offer.light_J < 0)
        throw std::invalid_argument("E20 invalid window");
    Closing c{Count(closed.index), closed.nodes.size(), 0, accepted.births.size(),
              0, {}, Light{accepted.offer.light_J > 0, 0}};
    for (const auto& node : closed.nodes) {
        if (node.depth < 0 || node.depth > closed.index)
            throw std::invalid_argument("E20 invalid depth");
        c.active += !node.sleep;
        c.verifiedLiveDepth = std::max(c.verifiedLiveDepth.value_or(0), Count(node.depth));
    }
    for (const auto& fee : accepted.fees) c.deaths += fee.dead;
    if (c.births > c.living || accepted.fees.size() - c.deaths != c.living - c.births)
        throw std::invalid_argument("E20 incomplete fees");
    for (const auto& claim : accepted.batch.claims) {
        if (claim.kind != "light") continue;
        if (claim.credit_J < 0 || Count(claim.credit_J) > Count(accepted.offer.light_J) - c.light->credited)
            throw std::invalid_argument("E20 invalid credit");
        c.light->credited += Count(claim.credit_J);
    }
    return c;
}
enum class Function { unknown, unobserved, observed, singleMiss, interrupted };
struct Result {
    Count windows{}, living{}, births{}, historicalDepth{};
    Count withoutBirth{}, withoutRecord{};
    std::optional<Count> liveDepth, firstEmpty, firstThousand;
    Function light{Function::unknown};
    bool initiallyEmpty{}, sleepingOnly{}, censored{}, stalled{}, goalCensored{};
};

// GPU-TWIN: exempt — constant-space reporting on one verified journal, no ECS updates.
class Tracker {
    Result r{};
    bool seenLight{};
    unsigned misses{};
    static void check(bool valid) {
        if (!valid) throw std::invalid_argument("E20 inconsistent closing");
    }
public:
    explicit Tracker(Count founders) {
        r.living = founders;
        r.initiallyEmpty = !founders;
        if (founders) r.liveDepth = 0;
    }
    void append(const Closing& c) {
        constexpr Count max = std::numeric_limits<Count>::max();
        check(r.windows < max && c.number == r.windows + 1);
        check(c.deaths <= r.living && c.births <= max - r.births);
        check(c.active <= c.living && c.births <= c.living &&
              c.living - c.births == r.living - c.deaths);
        check(!c.births || r.living > c.deaths);
        check(bool(c.verifiedLiveDepth) == bool(c.living));
        const auto depth = c.verifiedLiveDepth.value_or(0);
        const auto previous = r.liveDepth.value_or(0);
        check(depth <= previous || (c.births && depth - previous == 1));
        check(!c.births || depth > 0);
        check(c.deaths || depth >= previous);
        check(!c.light || c.light->offered || !c.light->credited);

        if (r.living && !c.living) r.firstEmpty = c.number;
        r.sleepingOnly = c.living && !c.active;
        r.windows = c.number;
        r.living = c.living;
        r.liveDepth = c.verifiedLiveDepth;
        r.births += c.births;
        r.withoutBirth = c.living && !c.births ? r.withoutBirth + 1 : 0;
        r.withoutRecord = c.living && depth <= r.historicalDepth ? r.withoutRecord + 1 : 0;
        if (depth > r.historicalDepth) r.historicalDepth = depth;
        if (depth >= 1000 && !r.firstThousand) r.firstThousand = c.number;

        if (!c.light || !c.light->offered || !c.active) {
            misses = 0;
            r.light = Function::unknown;
        } else if (c.light->credited) {
            seenLight = true;
            misses = 0;
            r.light = Function::observed;
        } else if (!seenLight) {
            r.light = Function::unobserved;
        } else {
            if (misses < 2) ++misses;
            r.light = misses == 2 ? Function::interrupted : Function::singleMiss;
        }
    }
    [[nodiscard]] Result finish(Count horizon) const {
        check(horizon && r.windows <= horizon);
        auto out = r;
        out.censored = r.windows < horizon;
        out.stalled = !out.censored && r.withoutBirth >= 16;
        out.goalCensored = !r.firstThousand && r.living;
        return out;
    }
};
} // namespace aiverse::genesis::core20::evidence
