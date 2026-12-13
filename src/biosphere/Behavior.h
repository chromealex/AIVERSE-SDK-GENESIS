#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis::biosphere::behavior {

// GPU-TWIN: exempt — bounded accounting for a single offline decision.
// No ECS or planetary state ownership. Costs use abstract work units (U).
struct Spending {
    int upkeep{}, motion{}, sensing{}, memory{}, computation{}, communication{}, tool{};
    std::int64_t total() const {
        std::int64_t sum=0;
        for (int cost:{upkeep,motion,sensing,memory,computation,communication,tool}) {
            if (cost<0) throw std::invalid_argument("Negative expenditure");
            sum+=cost;
        }
        return sum;
    }
};

struct Settlement {
    bool executed{};
    std::int64_t paid{}, received{}, remaining{};
};

// No borrowing from future returns. A declined bundle leaves the reserve intact.
// The caller can settle maintenance separately before optional actions.
inline Settlement settle(int reserve,const Spending& bill,int realizedReturn) {
    if (reserve<0 || realizedReturn<0) throw std::invalid_argument("Negative resources");
    const auto cost=bill.total();
    if (cost>reserve) return {false,0,0,reserve};
    return {true,cost,realizedReturn,reserve-cost+realizedReturn};
}

struct Allocation {
    int packets{}, spent{}, remaining{};
};

inline Allocation allocate(int reserve,int floor,int packet) {
    if (reserve<0 || floor<0 || packet<=0) throw std::invalid_argument("Invalid allocation");
    int n=reserve>floor ? (reserve-floor)/packet : 0;
    return {n,n*packet,reserve-n*packet};
}

// Exact finite lookup, not a planner. A cue predicts one of two patches.
// A sender can communicate only previously observed associations.
class Associations {
    std::array<unsigned char,16> values{}; // 0 unknown, 1 left, 2 right
public:
    bool choose(unsigned cue,bool fallback) const {
        const auto v=values.at(cue);
        return v ? v==2 : fallback;
    }
    void observe(unsigned cue,bool choice,bool success) {
        values.at(cue)=(choice==success) ? 2 : 1;
    }
    int size() const {
        int n=0;
        for (auto v:values) n+=v!=0;
        return n;
    }
};
} // namespace aiverse::genesis::biosphere::behavior
