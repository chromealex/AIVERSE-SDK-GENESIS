#include "Minerals.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
struct Oxide {
    int index, atoms, oxygen;
};
constexpr int oxygenIndex=8-1;
constexpr std::array<Oxide,5> oxides{{
    {12-1,1,1}, // MgO
    {13-1,2,3}, // Al2O3
    {14-1,1,2}, // SiO2
    {20-1,1,1}, // CaO
    {26-1,1,1}  // FeO
}};
static_assert(periodicTable[oxygenIndex].symbol=="O" && periodicTable[oxides[0].index].symbol=="Mg" &&
              periodicTable[oxides[1].index].symbol=="Al" && periodicTable[oxides[2].index].symbol=="Si" &&
              periodicTable[oxides[3].index].symbol=="Ca" && periodicTable[oxides[4].index].symbol=="Fe");
} // namespace

// GPU-TWIN: exempt — five mineral reservations at initialization of one offline scenario.
ElementAmounts mineralBound(const ElementAmounts& available,int rockPermille) {
    if (rockPermille<0 || rockPermille>1000)
        throw std::invalid_argument("Expected rockPermille in 0..1000");
    for (int stock:available)
        if (stock<0 || stock>10000000)
            throw std::invalid_argument("Expected element stocks in 0..10000000 mmol");
    ElementAmounts bound{};
    std::array<int,oxides.size()> requested{};
    int demand=0;
    for (std::size_t i=0;i<oxides.size();++i) {
        const auto& m=oxides[i];
        requested[i]=int(std::int64_t(available[m.index])*rockPermille/(1000*m.atoms));
        demand+=requested[i]*m.oxygen;
    }
    const int budget=std::min(demand,available[oxygenIndex]);
    if (!budget) return bound;

    // Apply the same fraction to all requests before distributing roundoff.
    std::array<int,oxides.size()> remainder{};
    for (std::size_t i=0;i<oxides.size();++i) {
        const auto& m=oxides[i];
        const auto scaled=std::int64_t(requested[i])*budget;
        const int units=int(scaled/demand);
        remainder[i]=int(scaled%demand);
        bound[m.index]=units*m.atoms;
        bound[oxygenIndex]+=units*m.oxygen;
    }
    // Largest fractional formula first, with ties in atomic number order.
    // Leave any unusable spare oxygen for the caller's volatile inventory.
    while (bound[oxygenIndex]<budget) {
        std::size_t chosen=oxides.size();
        for (std::size_t i=0;i<oxides.size();++i) {
            if (remainder[i] && oxides[i].oxygen<=budget-bound[oxygenIndex] &&
                (chosen==oxides.size() || remainder[i]>remainder[chosen])) chosen=i;
        }
        if (chosen==oxides.size()) break;
        const auto& m=oxides[chosen];
        bound[m.index]+=m.atoms;
        bound[oxygenIndex]+=m.oxygen;
        remainder[chosen]=0;
    }
    return bound;
}

} // namespace aiverse::genesis
