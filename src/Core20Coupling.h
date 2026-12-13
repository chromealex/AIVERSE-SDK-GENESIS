#pragma once
#include "Core20Types.h"
#include "Core20Chemistry.h"
#include <unordered_set>
#include <cstdint>
#include <span>
#include <string_view>

namespace aiverse::genesis::core20::coupling {

enum class Medium { unknown, dilute, marine, synthetic };
enum class Origin { unknown, mol1, mol1Transport, projection, synthetic, chemicalWork };
enum class Unit { unknown, carbonMmol, alkalinityMicroEq, lotMg, modelJ, workJPerMmol };

struct Stamp {
    Origin origin{};
    std::uint64_t snapshot{}; // nonzero owner key for one run, location and instant
    bool operator==(const Stamp&) const = default;
};

// Unit on the wire must agree with the statically selected destination.
// Preserve the original ratio, including unreduced fractions.
template<Unit Expected>
struct Quantity {
    std::int64_t numerator{}, denominator{};
    Stamp stamp{};
    Unit unit = Expected;
};

struct Sample {
    Medium medium{};
    Stamp stamp{};
    Quantity<Unit::carbonMmol> carbon;
    Quantity<Unit::alkalinityMicroEq> alkalinity;
    int volumeL{}, temperatureMilliK{}, pressurePa{}, salinityMilliGKg = -1;
};

// GPU-TWIN: exempt — validate one request and delegate the scalar diagnostic.
[[nodiscard]] inline ChemistryReply diagnose(const Sample& q) {
    if (q.medium != Medium::dilute || q.salinityMilliGKg != 0)
        return {"medium", std::nullopt};
    if (q.carbon.unit != Unit::carbonMmol || q.alkalinity.unit != Unit::alkalinityMicroEq)
        return {"unit", std::nullopt};
    if ((q.stamp.origin != Origin::mol1 && q.stamp.origin != Origin::mol1Transport)
        || q.stamp.snapshot == 0 || q.carbon.stamp != q.stamp || q.alkalinity.stamp != q.stamp)
        return {"provenance", std::nullopt};
    return diagnoseChemistry({{q.carbon.numerator, q.carbon.denominator},
                              {q.alkalinity.numerator, q.alkalinity.denominator},
                              q.volumeL, q.temperatureMilliK, q.pressurePa, q.salinityMilliGKg, true});
}

enum class Channel { unknown, solar, finite };

struct Receipt {
    Channel channel{};
    Stamp stamp{};
    std::uint64_t source{}; // stable upstream identity, independent of channel label
    Unit unit{};
    std::int64_t opening{}, closing{}, offered{}, credit{}, heat{}, spill{};
};

// GPU-TWIN: exempt — two input receipts only, no ledger or state mutation.
// Heat here is conversion loss alone. Unclaimed finite energy remains in stock.
[[nodiscard]] constexpr std::string_view sources(std::uint64_t snapshot,
                                                 std::span<const Receipt> rows) {
    if (rows.size() != 2) return "coverage";
    if (!snapshot) return "snapshot";
    if (rows[0].channel == rows[1].channel || rows[0].source == rows[1].source)
        return "duplicate";
    for (const auto& r : rows) {
        if (r.channel != Channel::solar && r.channel != Channel::finite) return "channel";
        if (!r.source || r.stamp != Stamp{Origin::synthetic, snapshot}) return "provenance";
        if (r.unit != Unit::modelJ) return "unit";
        if (r.opening < 0 || r.closing < 0 || r.closing > r.opening ||
            r.offered < 0 || r.offered > r.opening || r.credit < 0 || r.heat < 0 || r.spill < 0)
            return "range";
        const auto debit = r.opening - r.closing;
        if (debit > r.offered || r.credit > debit || r.heat > debit - r.credit ||
            r.spill != debit - r.credit - r.heat) return "balance";
        if (r.channel == Channel::solar ? debit != r.offered : r.spill != 0)
            return "routing";
    }
    return {};
}


// Throwing entry points for the common C17 transaction. Neither commits a step.
[[nodiscard]] inline ChemistryValue checkedChemistry(const Sample& q) {
    auto reply = diagnose(q);
    if (!reply.value) throw std::invalid_argument(std::string(reply.reason));
    return *reply.value;
}

// GPU-TWIN: exempt — validate existing receipts at the transaction boundary.
inline void validate(const State& before, const Step& step, const State& after) {
    const auto check = [](bool ok) {
        if (!ok) throw std::invalid_argument("core20 coupling: inconsistent source receipt");
    };
    const auto& c = before.config;
    check(c.pairId == after.config.pairId && c.variant == after.config.variant &&
          c.capacity == after.config.capacity && c.windows == after.config.windows &&
          c.step_s == after.config.step_s && c.solar_J == after.config.solar_J &&
          c.chemical_J == after.config.chemical_J && before.index >= 0 &&
          before.index < c.windows && after.index == before.index + 1);
    check(before.solar_J <= c.solar_J && before.chemical_J <= c.chemical_J &&
          before.spill_J >= 0 && after.spill_J >= before.spill_J &&
          before.heat_J >= 0 && after.heat_J >= before.heat_J &&
          after.heat_J - before.heat_J == step.payment.heat_J);
    const auto stamp = Stamp{Origin::synthetic, static_cast<std::uint64_t>(after.index)};
    std::array receipts{
        Receipt{Channel::solar, stamp, 1, Unit::modelJ, before.solar_J, after.solar_J,
                step.offer.light_J, 0, 0, after.spill_J - before.spill_J},
        Receipt{Channel::finite, stamp, 2, Unit::modelJ, before.chemical_J, after.chemical_J,
                step.offer.chemical_J, 0, 0, 0}};
    std::array remaining{step.payment.solarDebit_J, step.payment.chemicalDebit_J};
    std::unordered_set<I> actors;
    const auto base = prefix(before) + "/C20/";
    for (const auto& claim : step.batch.claims) {
        if (claim.kind != "light" && claim.kind != "chemical") continue;
        const auto i = claim.kind == "light" ? 0 : 1;
        check(claim.actor >= 0 && claim.actor == claim.to && claim.lot == -1 &&
              actors.insert(claim.actor).second && claim.operationId == base + name(claim.actor));
        check(claim.debit_J > 0 && claim.debit_J <= remaining[i] &&
              claim.credit_J >= 0 && claim.credit_J <= claim.debit_J &&
              claim.heat_J == claim.debit_J - claim.credit_J);
        remaining[i] -= claim.debit_J;
        receipts[i].credit += claim.credit_J;
        receipts[i].heat += claim.heat_J;
    }
    check(remaining[0] == 0 && remaining[1] == 0 &&
          receipts[0].heat <= step.payment.heat_J &&
          receipts[1].heat <= step.payment.heat_J - receipts[0].heat);
    if (auto reason = sources(stamp.snapshot, receipts); !reason.empty())
        throw std::invalid_argument(std::string(reason));
}
} // namespace aiverse::genesis::core20::coupling
