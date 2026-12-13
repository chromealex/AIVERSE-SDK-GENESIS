// Invoke the unmodified engine owner on isolated observations, one per line.
#include "aiverselib/mechanics/Ecology.h"

#include <cstdint>
#include <iostream>

int main() {
    namespace eco = aiverse::lib::mechanics;
    aiverse::Random unused;
    std::int64_t n, k, growth, mortality, carry;
    while (std::cin >> n >> k >> growth >> mortality >> carry) {
        eco::EcologyDefs defs;
        defs.periodTicks = 1;
        auto& sp = defs.species[1];
        sp.id = 1;
        sp.growthMilli = growth;
        sp.mortalityMilli = mortality;
        auto& region = defs.regions[1];
        region.id = 1;
        region.capacity[1] = k;
        eco::EcologyState state;
        state.populations[{1,1}] = {n, carry};
        const auto report = eco::stepEcology(defs, state, 0, {}, unused);
        if (!report || !report->period || report->changes.size() != 1) return 2;
        const auto& change = report->changes.front();
        const auto& output = state.populations.at({1,1});
        if (change.before != n || change.after != output.count || change.eaten || change.migrated)
            return 3;
        const auto extinct = !report->events.empty();
        if (extinct && (report->events.size() != 1 ||
            report->events.front().kind != eco::EcologyEventKind::Extinct)) return 4;
        std::cout << change.births << ' ' << change.deaths << ' ' << change.after
                  << ' ' << output.carry << ' ' << extinct << '\n';
    }
    return std::cin.eof() ? 0 : 5;
}
