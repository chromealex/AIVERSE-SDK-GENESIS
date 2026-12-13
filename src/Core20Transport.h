#pragma once
#include "Core20Types.h"
#include "Core20Chemistry.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <string_view>

namespace aiverse::genesis::core20 {

struct TransportFlow {
    int volumeL;
    ChemistryAmount carbonMmol, alkalinityMicroEq;
    bool operator==(const TransportFlow&) const = default;
};

struct TransportProposal {
    ChemistryInput a, b;
    TransportFlow aToB, bToA;
    bool operator==(const TransportProposal&) const = default;
};

struct TransportReply {
    std::string_view reason;
    std::optional<TransportProposal> value;
};

namespace transport::detail {
using I = std::int64_t;
using Q = ChemistryAmount;
constexpr I maximum = std::numeric_limits<I>::max();

inline bool bounded(Q x, I limit) {
    if (x.numerator < 0 || x.denominator <= 0) return false;
    const I whole = x.numerator / x.denominator;
    return whole < limit || (whole == limit && x.numerator % x.denominator == 0);
}

inline std::string_view check(const ChemistryInput& cell) {
    if (!cell.diluteLiquid || cell.salinityMilliGKg != 0) return "medium";
    if (cell.temperatureMilliK != 298150 || cell.pressurePa != 101325) return "conditions";
    if (cell.volumeL < 1000 || cell.volumeL > 100000000) return "volume";
    if (!bounded(cell.carbonMmol, std::min(3000000, 10 * cell.volumeL))) return "carbon";
    if (!bounded(cell.alkalinityMicroEq, I{10000} * cell.volumeL)) return "alkalinity";
    return {};
}

// Nonnegative amounts only. Cancel factors before every product.
inline void cancel(I& n, I& d) {
    const I g = std::gcd(n, d);
    n /= g;
    d /= g;
}

inline bool scale(Q x, I n, I d, Q& result) {
    cancel(x.numerator, x.denominator);
    cancel(n, d);
    cancel(n, x.denominator);
    cancel(x.numerator, d);
    if ((n && x.numerator > maximum / n) || x.denominator > maximum / d) return false;
    result = {x.numerator * n, x.denominator * d};
    return true;
}

inline bool add(Q x, Q y, Q& result) {
    const I g = std::gcd(x.denominator, y.denominator);
    const I left = y.denominator / g, right = x.denominator / g;
    if (x.numerator > maximum / left || y.numerator > maximum / right) return false;
    const I a = x.numerator * left, b = y.numerator * right;
    if (a > maximum - b) return false;
    I num = a + b, den = y.denominator;
    cancel(num, den);
    I factor = right;
    cancel(num, factor);
    if (den > maximum / factor) return false;
    result = {num, den * factor};
    return true;
}

inline bool exchange(Q a, Q b, I volume, I sent, Q& ab, Q& ba, Q& nextA, Q& nextB) {
    Q keptA, keptB;
    return scale(a, sent, volume, ab) && scale(b, sent, volume, ba)
        && scale(a, volume - sent, volume, keptA) && scale(b, volume - sent, volume, keptB)
        && add(keptA, ba, nextA) && add(keptB, ab, nextB);
}
} // namespace transport::detail

// GPU-TWIN: exempt — scalar validation and exact receipt for one pair, no bulk field solver.
[[nodiscard]] inline TransportReply proposeTransport(const ChemistryInput& a,
                                                      const ChemistryInput& b,
                                                      std::int64_t exchangeL) {
    for (const auto* cell : {&a, &b}) {
        const auto error = transport::detail::check(*cell);
        if (!error.empty()) return {error, std::nullopt};
    }
    if (a.volumeL != b.volumeL) return {"volume", std::nullopt};
    if (exchangeL < 0 || exchangeL > a.volumeL) return {"exchange", std::nullopt};
    const int liters = static_cast<int>(exchangeL);
    TransportProposal p{a, b, {liters, {}, {}}, {liters, {}, {}}};
    if (!transport::detail::exchange(a.carbonMmol, b.carbonMmol, a.volumeL, liters,
                                    p.aToB.carbonMmol, p.bToA.carbonMmol,
                                    p.a.carbonMmol, p.b.carbonMmol) ||
        !transport::detail::exchange(a.alkalinityMicroEq, b.alkalinityMicroEq, a.volumeL, liters,
                                    p.aToB.alkalinityMicroEq, p.bToA.alkalinityMicroEq,
                                    p.a.alkalinityMicroEq, p.b.alkalinityMicroEq))
        return {"range", std::nullopt};
    return {{}, p};
}

namespace transport {
// Core20 contract adapter. Neither entry point mutates the opening.
[[nodiscard]] inline TransportProposal propose(const ChemistryInput& a,
                                                const ChemistryInput& b, I exchangeL) {
    const auto reply = proposeTransport(a, b, exchangeL);
    if (!reply.value) throw std::invalid_argument(std::string(reply.reason));
    return *reply.value;
}
} // namespace transport

} // namespace aiverse::genesis::core20
