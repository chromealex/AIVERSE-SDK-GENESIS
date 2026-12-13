#pragma once

#include "Core20Types.h"
#include <cstdint>
#include <string_view>

namespace aiverse::genesis::core20::activity_detail {

// GPU-TWIN: exempt — scalar choice on a supplied opening, no traversal or state update.
enum class Intent : std::uint8_t { None, Light, Chemical, Exchange, Bind, Recycle };

struct Choice {
    bool sleep;
    Intent intent;
    std::string_view reason;  // M19 or H18 journal spelling
    std::string_view detail;  // why this order or refusal was selected
};

// H18 only. The caller validates the inventory and the inherited bit.
// Test division instead of multiplying an unbounded participant count.
constexpr Choice h18(bool capable, bool sleeping, std::uint64_t battery,
                     std::uint64_t bound, bool enabled) noexcept {
    const auto limit = sleeping ? 100000u : 50000u;
    const bool enough = battery >= limit && (battery - limit) / 10000u >= bound;
    if (!capable) return {false, Intent::None, "incapable", "incapable"};
    if (!enabled) return {false, Intent::None, "disabled", "disabled"};
    if (sleeping && enough) return {false, Intent::None, "wake", "reserve_reached"};
    if (sleeping) return {true, Intent::None, "hold", "below_exit"};
    if (!enough) return {true, Intent::None, "enter", "below_entry"};
    return {false, Intent::None, "stay", "at_or_above_entry"};
}

struct Local {
    std::uint64_t energy;
    bool sleeping, bias, share;
    bool light, chemical, peer, free, waste, rest;
};

// M19 only. Source flags reflect public offers, never a successful payment.
constexpr Choice m19(const Local& x) noexcept {
    if (x.rest && x.energy < 12 && !x.light && !x.chemical)
        return {true, Intent::None, x.sleeping ? "hold" : "sleep", "low_without_offer"};
    const auto active = [&](Intent intent, std::string_view name, std::string_view why) {
        return Choice{false, intent, x.sleeping ? "wake" : name, why};
    };
    if (x.share && x.energy >= 35 && x.peer)
        return active(Intent::Exchange, "exchange", "weak_peer");
    if (x.energy >= 45 && x.free)
        return active(Intent::Bind, "bind", "free_lot");
    if (x.energy >= 25 && x.waste && !x.free)
        return active(Intent::Recycle, "recycle", "waste_without_free");
    if (x.chemical && (x.bias || !x.light))
        return active(Intent::Chemical, "chemical", x.bias ? "preferred" : "light_empty");
    if (x.light)
        return active(Intent::Light, "light", x.bias ? "chemical_empty" : "preferred");
    if (!x.free && x.energy >= 45)
        return active(Intent::None, "none", "no_free_lot");
    if (x.free && x.energy < 45)
        return active(Intent::None, "none", "below_bind_threshold");
    return active(Intent::None, "none", "no_offer");
}

} // namespace aiverse::genesis::core20::activity_detail

namespace aiverse::genesis::core20::activity {

struct Decision {
    Choice choice;
    std::string_view reason;
    std::string_view detail;
};

inline activity_detail::Choice chooseH18(bool capable, bool sleeping, I battery_J,
                                         I bound_mg, bool enabled) {
    if (battery_J < 0 || battery_J > 400000 || bound_mg < 1 || bound_mg > 8 ||
        (sleeping && (!capable || !enabled)))
        throw std::invalid_argument("invalid H18 activity opening");
    return activity_detail::h18(capable, sleeping, battery_J, bound_mg, enabled);
}

// M19 names have a common prefix. Ties use decimal text (n10 before n2).
inline bool earlier(I candidate, I current) {
    return current < 0 || std::to_string(candidate) < std::to_string(current);
}

inline Decision explain(const State& s, const Offer& offer, const Node& n, I child) {
    if (n.id < 0 || n.energy_J < 0 || n.energy_J > 100 || child < 0 || child == n.id ||
        (n.bits.bias != 0 && n.bits.bias != 1) || (n.bits.share != 0 && n.bits.share != 1) ||
        offer.light_J < 0 || offer.chemical_J < 0)
        throw std::invalid_argument("invalid M19 activity opening");

    I peer = -1, lowest = 18, free = -1, waste = -1;
    if (n.bits.share && n.energy_J >= 35) {
        for (const auto& other : s.nodes) {
            if (other.sleep || other.id == n.id || other.energy_J >= 18) continue;
            if (other.energy_J < lowest ||
                (other.energy_J == lowest && earlier(other.id, peer))) {
                peer = other.id;
                lowest = other.energy_J;
            }
        }
    }
    if (peer < 0 && (n.energy_J >= 25 || (offer.light_J == 0 && offer.chemical_J == 0))) {
        for (const auto& lot : s.lots) {
            if (lot.pool == "free" && earlier(lot.id, free)) free = lot.id;
            if (lot.pool == "waste" && earlier(lot.id, waste)) waste = lot.id;
        }
    }
    const auto& variant = s.config.variant;
    const auto result = activity_detail::m19({
        static_cast<std::uint64_t>(n.energy_J), n.sleep, n.bits.bias != 0, n.bits.share != 0,
        offer.light_J > 0, offer.chemical_J > 0, peer >= 0, free >= 0, waste >= 0,
        variant != "no_rest" && variant != "base"});
    Choice c;
    c.actor = n.id;
    c.sleep = result.sleep;
    using activity_detail::Intent;
    switch (result.intent) {
    case Intent::None: break;
    case Intent::Light: c.kind = "light"; break;
    case Intent::Chemical: c.kind = "chemical"; break;
    case Intent::Exchange: c.kind = "exchange"; c.to = peer; break;
    case Intent::Bind: c.kind = "bind"; c.to = child; c.lot = free; break;
    case Intent::Recycle: c.kind = "recycle"; c.lot = waste; break;
    }
    return {c, result.reason, result.detail};
}

inline Choice choose(const State& s, const Offer& offer, const Node& n, I child) {
    return explain(s, offer, n, child).choice;
}

} // namespace aiverse::genesis::core20::activity
