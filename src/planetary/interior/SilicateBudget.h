#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis::planetary::interior {

using Mmol = std::int64_t;

// Pools contain mmol of the named species. Each dissolved pair represents
// one Ca2+ with two HCO3-. Net charge is zero in every pool.
struct SilicateBox {
    Mmol mantleCO2, mobileCO2, buriedSilicate, exposedSilicate;
    Mmol water, dissolvedPairs, carbonate, silica;

    std::array<Mmol, 5> atoms() const {
        // Keep even the oxygen sum below INT64_MAX for arbitrary inputs.
        for (auto n : {mantleCO2, mobileCO2, buriedSilicate, exposedSilicate,
                       water, dissolvedPairs, carbonate, silica})
            if (n < 0 || n > 100'000'000'000'000'000LL)
                throw std::invalid_argument("Species outside safe mmol range");
        auto rock = buriedSilicate + exposedSilicate;
        return {mantleCO2 + mobileCO2 + 2*dissolvedPairs + carbonate, // C
                rock + dissolvedPairs + carbonate,                    // Ca
                rock + silica,                                        // Si
                2*(water + dissolvedPairs),                           // H
                2*(mantleCO2 + mobileCO2 + silica) + water +
                  3*(rock + carbonate) + 6*dissolvedPairs};           // O
    }
    bool operator==(const SilicateBox&) const = default;
};

// Each demand is a reaction extent in mmol over an arbitrary interval.
struct Demands {
    Mmol degas, expose, weather, precipitate, metamorphose;
};

struct ReactionStep {
    SilicateBox next;
    Demands actual;
};

// GPU-TWIN: exempt — one offline stoichiometric column, no transport field.
// Opening inventories only. Silica is the weathering product available for
// reverse metamorphism in a later interval.
inline ReactionStep react(const SilicateBox& b, Demands q) {
    const auto opening = b.atoms();
    for (auto demand : {q.degas, q.expose, q.weather, q.precipitate, q.metamorphose})
        if (demand < 0) throw std::invalid_argument("Negative reaction demand");
    const auto d = std::min(q.degas, b.mantleCO2);
    const auto e = std::min(q.expose, b.buriedSilicate);
    const auto w = std::min({q.weather, b.exposedSilicate, b.mobileCO2 / 2, b.water});
    const auto p = std::min(q.precipitate, b.dissolvedPairs);
    const auto m = std::min({q.metamorphose, b.carbonate, b.silica});
    SilicateBox next{b.mantleCO2 - d + m, b.mobileCO2 + d - 2*w + p,
                     b.buriedSilicate - e + m, b.exposedSilicate + e - w,
                     b.water - w + p, b.dissolvedPairs + w - p,
                     b.carbonate + p - m, b.silica + w - m};
    if (next.atoms() != opening) throw std::logic_error("Silicate mass imbalance");
    return {next, {d,e,w,p,m}};
}

} // namespace aiverse::genesis::planetary::interior
