#pragma once
#include "Core20Types.h"
#include <unordered_set>

namespace aiverse::genesis::core20::flows {

// GPU-TWIN: exempt — serial arbitration of ordered requests, no bulk solver.
inline Batch match(const State& s, const Step& step) {
    auto require = [](bool ok, const char* message) {
        if (!ok) throw std::invalid_argument(message);
    };
    const auto count = s.nodes.size();
    require(step.choices.size() == count && step.fees.size() == count, "C20 queue");
    auto light = step.offer.light_J, chemical = step.offer.chemical_J;
    require(light >= 0 && light <= s.solar_J && chemical >= 0 && chemical <= s.chemical_J,
            "C20 offer");
    require(s.config.capacity >= 0 && s.lots.size() == static_cast<size_t>(s.config.capacity),
            "C20 capacity");

    // Sparse node IDs, dense lot IDs. No array indexed by historical population.
    auto find = [&](I id) {
        return std::lower_bound(s.nodes.begin(), s.nodes.end(), id,
                                [](const Node& n, I key) { return n.id < key; });
    };
    auto index = [&](I id) {
        auto it = find(id);
        require(it != s.nodes.end() && it->id == id, "C20 node");
        return static_cast<size_t>(it - s.nodes.begin());
    };
    struct Limit {
        I spend = -1, incoming = 0;
        bool active = false, bound = false;
    };
    std::vector<Limit> limits(count);
    I last = -1;
    for (const auto& n : s.nodes) {
        require(n.id > last && n.energy_J >= 0 && n.energy_J <= 100, "C20 opening");
        last = n.id;
    }
    I expected = 0;
    for (const auto& lot : s.lots) {
        require(lot.id == expected++ && !lot.cause.empty(), "C20 provenance");
        if (lot.pool == "bound") {
            auto& owner = limits[index(lot.owner)];
            require(!owner.bound, "C20 duplicate owner");
            owner.bound = true;
        } else {
            require(lot.owner == -1 && (lot.pool == "waste" || lot.pool == "free"), "C20 pool");
        }
    }
    for (size_t j = 0; j < count; ++j) {
        const auto& q = step.choices[j];
        const auto& f = step.fees[j];
        const auto i = index(q.actor);
        auto& lim = limits[i];
        require(f.actor == q.actor && lim.spend == -1 && lim.bound, "C20 actor");
        require(f.paid_J >= 0 && f.paid_J <= s.nodes[i].energy_J && (!f.dead || !f.paid_J),
                "C20 fee");
        lim.active = !f.dead && !q.sleep;
        lim.spend = lim.active ? s.nodes[i].energy_J - f.paid_J : 0;
    }

    Batch out;
    out.claims.reserve(count);
    std::vector<bool> used(s.lots.size());
    std::unordered_set<I> children;
    const auto operation = prefix(s) + "/C20/";
    const auto& variant = s.config.variant;
    for (const auto& q : step.choices) {
        const auto& src = limits[index(q.actor)];
        const auto& kind = q.kind;
        if (!src.active || kind == "none" || (kind == "bind" && src.spend < 20) ||
            (variant == "base" && (kind == "exchange" || kind == "recycle"))) continue;

        Claim c;
        c.actor = q.actor;
        c.kind = kind;
        I* source = nullptr;
        Limit* dest = nullptr;
        const char* reason = nullptr;
        if (kind == "light" || kind == "chemical") {
            source = kind == "light" ? &light : &chemical;
            c.to = q.actor;
            dest = &limits[index(q.actor)];
            c.debit_J = 10;
            c.credit_J = 8;
            if (*source < c.debit_J) reason = "source";
        } else if (kind == "exchange") {
            require(q.to != q.actor, "C20 self transfer");
            c.to = q.to;
            dest = &limits[index(q.to)];
            c.debit_J = 5;
            c.credit_J = 4;
            if (variant == "no_exchange" || !dest->active) reason = "disabled";
        } else {
            require(kind == "bind" || kind == "recycle", "C20 kind");
            require(q.lot >= 0 && q.lot < s.config.capacity, "C20 lot");
            c.lot = q.lot;
            const auto& lot = s.lots[c.lot];
            c.cause = lot.cause;
            if (kind == "bind") {
                const auto it = find(q.to);
                require(q.to >= 0 && (it == s.nodes.end() || it->id != q.to), "C20 child");
                c.to = q.to;
                if (children.contains(q.to)) reason = "reserved";
            } else {
                c.debit_J = 2;
                if (variant == "no_recycle") reason = "disabled";
            }
            if (!reason && (used[c.lot] || lot.pool != (kind == "bind" ? "free" : "waste")))
                reason = "unavailable";
        }
        // Credits reserve room but cannot pay a request. Outgoing debits do not create room.
        if (!reason && !source && src.spend < c.debit_J) reason = "energy";
        if (!reason && dest && dest->spend + dest->incoming + c.credit_J > 100)
            reason = "capacity";
        if (reason) {
            out.rejected.push_back({q.actor, reason});
            continue;
        }
        if (source) *source -= c.debit_J;
        if (dest) dest->incoming += c.credit_J;
        if (c.lot >= 0) used[c.lot] = true;
        if (kind == "bind") children.insert(c.to);
        c.heat_J = c.debit_J - c.credit_J;
        c.operationId = operation + name(q.actor);
        out.claims.push_back(std::move(c));
    }
    return out;
}
} // namespace aiverse::genesis::core20::flows
