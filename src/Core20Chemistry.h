#pragma once
#include "Carbonate.h"
// The standalone MOL1 consumer has no ECS or Core 2.0 host.
#if __has_include("Core20Types.h")
#include "Core20Types.h"
#endif
#include <stdexcept>
#include <string>
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>

namespace aiverse::genesis::core20 {

struct ChemistryAmount {
    std::int64_t numerator = 0, denominator = 0; // missing by default, zero needs a denominator
    bool operator==(const ChemistryAmount&) const = default;
};

// A read-only diagnostic request, never the transport ledger.
struct ChemistryInput {
    ChemistryAmount carbonMmol, alkalinityMicroEq;
    int volumeL = 0, temperatureMilliK = 0, pressurePa = 0, salinityMilliGKg = -1;
    bool diluteLiquid = false;
    bool operator==(const ChemistryInput&) const = default;
};

struct ChemistryValue {
    int carbonMmol, alkalinityMicroEqL;
    Carbonate state;
    int carbonRounding, alkalinityRounding; // sign of reported minus exact
    bool projectionLimited; // do not infer physical pH ordering across rounded samples
};

struct ChemistryReply {
    std::string_view reason; // empty on success
    std::optional<ChemistryValue> value;
};

namespace chemistry {
namespace detail {
struct Projection { int rounded, direction; };

// Split n/d into whole + remainder/d before dividing by scale.
// Never form d*scale or 2*n. scale is at most 1e8.
inline std::optional<Projection> project(ChemistryAmount x, int scale, int limit) {
    if (x.denominator <= 0 || x.numerator < 0) return std::nullopt;
    const auto whole = x.numerator / x.denominator;
    const auto rem = x.numerator % x.denominator;
    const auto lower = whole / scale;
    const auto units = whole % scale;
    const bool exact = units == 0 && rem == 0;
    if (lower > limit || (lower == limit && !exact)) return std::nullopt;
    const bool up = 2*units >= scale ||
        (2*units == scale-1 && rem >= x.denominator-rem);
    return Projection{static_cast<int>(lower) + int(up), exact ? 0 : (up ? 1 : -1)};
}
} // namespace detail

// GPU-TWIN: exempt — input validation and unit conversion for one scalar SDK diagnostic.
[[nodiscard]] inline ChemistryReply diagnoseChemistry(const ChemistryInput& q) {
    if (!q.diluteLiquid || q.salinityMilliGKg != 0) return {"medium", std::nullopt};
    if (q.temperatureMilliK != 298150 || q.pressurePa != 101325)
        return {"conditions", std::nullopt};
    if (q.volumeL < 1000 || q.volumeL > 100000000) return {"volume", std::nullopt};
    const auto c = detail::project(q.carbonMmol, 1, std::min(3000000, 10*q.volumeL));
    if (!c) return {"carbon", std::nullopt};
    const auto a = detail::project(q.alkalinityMicroEq, q.volumeL, 10000);
    if (!a) return {"alkalinity", std::nullopt};
    const auto state = carbonateState(c->rounded, q.volumeL, a->rounded, q.temperatureMilliK);
    if (!state.valid) return {"solver", std::nullopt};
    if (state.phMilli < 0 || state.phMilli > 13997 ||
        state.residualNano < -1 || state.residualNano > 1 ||
        std::min({state.co2Mmol, state.bicarbonateMmol, state.carbonateMmol}) < 0 ||
        std::int64_t(state.co2Mmol) + state.bicarbonateMmol + state.carbonateMmol != c->rounded)
        return {"invariant", std::nullopt};
    return {{}, ChemistryValue{c->rounded, a->rounded, state, c->direction, a->direction,
                               c->direction != 0 || a->direction != 0}};
}

// Throwing entry for the Core 2.0 host. The request is never an ECS State.
[[nodiscard]] inline ChemistryValue diagnose(const ChemistryInput& q) {
    const auto reply = diagnoseChemistry(q);
    if (!reply.value) throw std::invalid_argument(std::string(reply.reason));
    return *reply.value;
}
} // namespace chemistry

// Existing optional interface used by transport, coupling and offline consumers.
using chemistry::diagnoseChemistry;

} // namespace aiverse::genesis::core20
