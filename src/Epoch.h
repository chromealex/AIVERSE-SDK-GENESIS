#pragma once
#include "Habitat.h"

namespace aiverse::genesis {

// Channel order is part of schema 8. All normalized indices are in [0,1].
enum class Niche { Photo, Chemo, Cloud };
constexpr int nicheCount=3;
using NicheEvents=std::array<bool,nicheCount>;

struct Conditions {
    Real temperature{}; // Celsius
    Real light{}, internal{}, water{}, clouds{}, nutrients{}, stress{};
    int oxygenPpm=0, carbonDioxidePpm=0;
    bool operator==(const Conditions&) const = default;
};

struct LifeFlux {
    Real consumed{}, recycled{}; // fractions of one unit of global nutrient stock
    int fixationPpm=0, respirationPpm=0; // paired gas changes, not atom transfers
    bool operator==(const LifeFlux&) const = default;
};
} // namespace aiverse::genesis
