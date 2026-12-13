#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <array>
#include "engine/data/Sha256.h"

namespace aiverse::genesis::core20 {
using I = std::int64_t;
struct Config {
    std::string pairId="v19p00", variant="full";
    I capacity=8, windows=96, step_s=900, solar_J=10240, chemical_J=960;
};
struct Bits { int bias=0, share=0, tag=0; };
struct Node {
    I id=-1, parent=-1, founder=-1, depth=0, born=-1, energy_J=0;
    bool sleep=false;
    Bits bits;
};
struct Lot {
    I id=-1, owner=-1;
    std::string pool="free", cause;
};
// One ECS component per run, sorted by numeric ID. No second stock.
struct State {
    Config config;
    I index=0, solar_J=0, chemical_J=0, heat_J=0, spill_J=0;
    I births=0, deaths=0, maxDepth=0, coexist=0;
    std::vector<Node> nodes;
    std::vector<Lot> lots;
};
struct Offer { I light_J=0, chemical_J=0; };
struct Choice {
    I actor=-1;
    bool sleep=false;
    std::string kind="none";
    I to=-1, lot=-1;
};
struct Fee { I actor=-1, paid_J=0; bool dead=false; };
struct Claim {
    I actor=-1;
    std::string kind;
    I to=-1, lot=-1, debit_J=0, credit_J=0, heat_J=0;
    std::string cause, operationId;
};
struct Rejection { I actor=-1; std::string reason; };
struct Batch { std::vector<Claim> claims; std::vector<Rejection> rejected; };
struct Payment {
    std::vector<Lot> lots;
    struct Account { I id=-1, energy_J=0; };
    std::vector<Account> accounts;
    I heat_J=0, solarDebit_J=0, chemicalDebit_J=0;
};
struct Birth { I id=-1, parent=-1, founder=-1, depth=0, born=-1; Bits bits; };
struct Step {
    Offer offer;
    std::vector<Choice> choices;
    std::vector<Fee> fees;
    Batch batch;
    Payment payment;
    std::vector<Birth> births;
};
inline std::string name(I id) { return "n"+std::to_string(id); }
inline std::string runId(const Config& c) {
    return "C20-"+c.pairId+"-"+c.variant+"-"+std::to_string(c.capacity)+"-"+
        std::to_string(c.windows)+"-"+std::to_string(c.step_s)+"-"+
        std::to_string(c.solar_J)+"-"+std::to_string(c.chemical_J);
}
inline std::string prefix(const State& s) { return runId(s.config)+"/"+std::to_string(s.index); }
inline auto hash(const std::string& x) { return aiverse::data::sha256(x.data(),x.size()); }
inline I childId(const State& s,I rank) { return 2+s.config.capacity*s.index+rank; }
} // namespace aiverse::genesis::core20
