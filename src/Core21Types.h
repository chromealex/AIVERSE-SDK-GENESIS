#pragma once
#include "Core20Types.h"

namespace aiverse::genesis::core21 {
using I = core20::I;
using Bits = core20::Bits;
using Node = core20::Node;
using Lot = core20::Lot;
using Birth = core20::Birth;
struct Config {
    std::string pairId="v19p00", variant="joint";
    I capacity=16, windows=2048, step_s=900, solar_J=81920, chemical_J=960;
};
inline bool enabled(const Config& c,const std::string& mechanism) {
    return c.variant=="joint" || c.variant==mechanism;
}
struct Life { I id=-1, age=0, damage=0, patch=0; };
struct State {
    Config config;
    I index=0, solar_J=0, chemical_J=0, heat_J=0, spill_J=0;
    I births=0, deaths=0, maxDepth=0, coexist=0;
    std::vector<Node> nodes;
    std::vector<Lot> lots;
    std::vector<Life> life;
};
struct Row {
    I id=-1, patch=0, damage=0, upkeep_J=4, paid_J=0;
    bool sleep=false, dead=false;
    I demand=0, light=0, chemical=0;
    I debit_J=0, credit_J=0, heat_J=0, close_J=0;
    I threshold_J=45, cost_J=20, child_J=14;
    I lot=-1, child=-1;
    Bits bits;
};
struct Step {
    I light_J=0, chemical_J=0, stress=0;
    std::array<I,2> patches_J{};
    std::vector<Row> rows;
    std::vector<Birth> births;
    I solarUsed_J=0, chemicalUsed_J=0, heat_J=0, spill_J=0;
    std::vector<Lot> lots;
};
inline std::string key(const State& s,I id,const std::string& label) {
    const auto digest=core20::hash("C21/"+s.config.pairId+"/"+std::to_string(s.index)+"/"+std::to_string(id)+"/"+label);
    constexpr char hex[]="0123456789abcdef";
    std::string text;
    text.reserve(64);
    for (auto byte:digest) {
        text.push_back(hex[byte>>4]);
        text.push_back(hex[byte&15]);
    }
    return text;
}
} // namespace aiverse::genesis::core21
