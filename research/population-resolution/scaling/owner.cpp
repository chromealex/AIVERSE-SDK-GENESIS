// Fixed-input local replay, not an alternative implementation of Ecology.
#include "aiverselib/mechanics/Ecology.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>

namespace eco = aiverse::lib::mechanics;
using I = std::int64_t;
constexpr I site = 47, species = 2;
constexpr std::array scales{1, 10, 100, 1000};
constexpr std::array<std::string_view, 3> scenarios{"base", "iceOff", "exchangeOff"};
constexpr std::string_view header =
    "scenario,tick,scale,opening,founders,capacity,growth,mortality,"
    "carry_in,logistic,loss,closing,carry_out";

struct Row {
    I opening, founders, capacity, growth, mortality, carryIn, logistic, loss, closing, carryOut;
};

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

struct Replay {
    eco::EcologyState state;
    aiverse::Random unused;

    Replay() { state.populations[{site,species}] = {}; }

    void advance(int tick, const Row& r) {
        auto& current = state.populations.at({site,species});
        require(current.count == r.opening && current.carry == r.carryIn, "opening count or carry");
        require(r.founders >= 0 && r.founders <= eco::kEcologyPopulationLimit - current.count,
                "founder count");
        if (r.founders) {
            require(!current.count && !current.carry && r.founders <= r.capacity, "founder admission");
            current = {r.founders,0};
        }
        const I n = current.count;
        eco::EcologyDefs d;
        d.periodTicks = 1;
        auto& sp = d.species[species];
        sp.id = species;
        sp.growthMilli = r.growth;
        sp.mortalityMilli = r.mortality;
        d.regions[site].id = site;
        d.regions[site].capacity[species] = r.capacity;

        // Only stepEcology determines the next N and carry. No reseeding from the CSV.
        const auto report = eco::stepEcology(d,state,tick-1,{},unused);
        require(report && report->period && report->changes.size() == 1, "invalid Ecology update");
        const auto& c = report->changes.front();
        require(c.before == n && !c.eaten && !c.migrated, "unexpected interaction");
        require(r.loss == n * r.mortality, "base loss");
        require(c.births == std::max<I>(0,r.logistic) &&
                c.births - c.deaths + r.loss == r.logistic, "signed logistic change");
        const auto& after = state.populations.at({site,species});
        require(c.after == r.closing && after.count == r.closing, "closing count");
        require(after.carry == r.carryOut, "closing carry");
    }
};

void selfTest() {
    // Measured input reconstruction in research/biosphere/ledger.csv.
    Replay wet;
    wet.advance(56,{0,1,9,108,94,0,95,94,1,1});
    wet.advance(57,{1,0,14,84,93,1,77,93,0,985});
    wet.advance(58,{0,0,14,84,93,985,0,0,0,985});
    // Synthetic loss of habitat with positive abundance at entry.
    Replay dry;
    dry.advance(1,{0,1,1,70,0,0,0,0,1,0});
    dry.advance(2,{1,0,0,70,93,0,-70,93,0,837});
    dry.advance(3,{0,0,1,70,93,837,0,0,0,837});
}

std::string_view field(std::string_view& line) {
    const auto comma = line.find(',');
    const auto part = line.substr(0,comma);
    line.remove_prefix(comma == line.npos ? line.size() : comma+1);
    return part;
}

I integer(std::string_view& line) {
    const auto part = field(line);
    I x{};
    const auto end = part.data()+part.size();
    const auto parsed = std::from_chars(part.data(),end,x);
    require(parsed.ec == std::errc{} && parsed.ptr == end, "invalid integer field");
    return x;
}

void replay(std::istream& input) {
    std::string line;
    std::getline(input,line);
    if (line.ends_with('\r')) line.pop_back();
    require(line == header || (line.starts_with(header) && line[header.size()] == ','), "CSV header");
    std::map<std::tuple<std::string,I,I>,Row> records;
    while (std::getline(input,line)) {
        if (line.ends_with('\r')) line.pop_back();
        std::string_view csv(line);
        const std::string scenario(field(csv));
        const auto tick = integer(csv), scale = integer(csv);
        require(std::find(scenarios.begin(),scenarios.end(),scenario) != scenarios.end() &&
                std::find(scales.begin(),scales.end(),scale) != scales.end() &&
                tick >= 0 && tick <= 512, "unexpected trajectory key");
        const Row row{integer(csv),integer(csv),integer(csv),integer(csv),integer(csv),
                      integer(csv),integer(csv),integer(csv),integer(csv),integer(csv)};
        require(records.emplace(std::make_tuple(scenario,tick,scale),row).second, "duplicate row");
    }
    require(input.eof() && records.size() == 3*4*513, "incomplete ledger");
    int active = 0, dry = 0;
    for (std::string_view label : scenarios) for (int scale : scales) {
        Replay run;
        int admissions = 0;
        const std::string name(label);
        for (int tick = 0; tick <= 512; ++tick) {
            const Row& r = records.at({name,tick,scale});
            const Row& base = records.at({name,tick,1});
            try {
                require(r.capacity >= 0 && r.capacity <= eco::kEcologyPopulationLimit &&
                        r.founders >= 0 && r.founders <= eco::kEcologyPopulationLimit, "count range");
                require(r.capacity == base.capacity*scale && r.founders == base.founders*scale &&
                        r.growth == base.growth && r.mortality == base.mortality, "unmatched forcing");
                if (!tick) {
                    require(!r.opening && !r.founders && !r.carryIn && !r.logistic && !r.loss &&
                            !r.closing && !r.carryOut, "nonempty initial snapshot");
                    continue;
                }
                run.advance(tick,r);
                if (r.founders) ++admissions;
                if (r.opening || r.founders) {
                    ++active;
                    if (!r.capacity) ++dry;
                }
            } catch (const std::exception&) {
                std::cerr << name << " tick=" << tick << " scale=" << scale << ' ';
                throw;
            }
        }
        require(admissions == 1, "expected exactly one founding per trajectory");
    }
    std::cout << "12 trajectories, 6144 stepEcology calls, " << active
              << " positive inputs including " << dry << " with K=0\n";
}

int main(int argc, char** argv) {
    try {
        selfTest();
        if (argc == 1) replay(std::cin);
        else if (argc == 2 && std::string_view(argv[1]) == "--self-test")
            std::cout << "Ecology wet, dry and residual checks passed\n";
        else return 2;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
