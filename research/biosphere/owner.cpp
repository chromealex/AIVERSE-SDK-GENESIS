// Replay the local update, excluding transport. Compile all three SDK headers together.
#include "src/biosphere/Behavior.h"
#include "src/biosphere/Traits.h"
#include "src/biosphere/Refugia.h"
#include "aiverselib/mechanics/Ecology.h"
#include <iostream>
#include <sstream>

int main() {
    namespace eco = aiverse::lib::mechanics;
    aiverse::Random unused;
    std::string line;
    std::getline(std::cin, line);
    int rows = 0;
    while (std::getline(std::cin, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream input(line);
        std::string id;
        int tick, site, temp, water, work, area, score, k, added, n, r, m;
        int carry, logistic, deaths, residual, predicted, observed;
        if (!(input >> id >> tick >> site >> temp >> water >> work >> area >> score
                    >> k >> added >> n >> r >> m >> carry >> logistic >> deaths
                    >> residual >> predicted >> observed)) return 2;
        eco::EcologyDefs defs;
        defs.periodTicks = 1;
        auto& sp = defs.species[2];
        sp.id = 2;
        sp.growthMilli = r;
        sp.mortalityMilli = m;
        defs.regions[site].id = site;
        defs.regions[site].capacity[2] = k;
        eco::EcologyState state;
        state.populations[{site,2}] = {n,carry};
        auto report = eco::stepEcology(defs,state,tick-1,{},unused);
        if (!report || report->changes.size()!=1) return 3;
        const auto& change = report->changes.front();
        if (change.births != std::max(0,logistic) ||
            change.deaths != deaths - std::min(0,logistic) ||
            change.after != observed || predicted != observed ||
            state.populations.at({site,2}).carry != residual) {
            std::cerr << id << " tick " << tick << " site " << site << '\n';
            return 4;
        }
        ++rows;
    }
    std::cout << rows << " local updates checked against stepEcology\n";
    return rows == 2477 ? 0 : 5;
}
