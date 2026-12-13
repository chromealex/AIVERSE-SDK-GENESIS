#include "Genesis.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr auto one = Real::fromInt(1);
constexpr Real trait(int i) { return Real::fromRatio(2+i, 5); }

// GPU-TWIN: exempt — bounded single-specimen query, two tables of seven weights.
// Relative offspring contributions with symmetric nearest-neighbour variation.
// A step beyond either boundary stays in its parent class.
void select(Distribution& d, Real cost, Real benefit, Real variation) {
    std::array<Real, 7> next{};
    Real sum{};
    for (int i = 0; i < 7; ++i) {
        const auto x = trait(i);
        const auto efficiency = x / (benefit + cost*x*x);
        const auto offspring = d.share[i] * efficiency;
        const auto moved = offspring * variation;
        next[std::max(0,i-1)] += moved;
        next[std::min(6,i+1)] += moved;
        next[i] += offspring - moved*2;
        sum += offspring;
    }
    for (int i = 0; i < 7; ++i) d.share[i] = next[i] / sum;
    // Correct truncation in the largest class, preserving empty classes.
    auto residue = one;
    for (auto value : d.share) residue -= value;
    *std::max_element(d.share.begin(), d.share.end()) += residue;
}
} // namespace

const char* name(Lineage line) {
    switch (line) {
        case Lineage::Tree: return "tree";
        case Lineage::Deer: return "deer";
        case Lineage::Human: return "human";
    }
    throw std::invalid_argument("Unknown lineage");
}

bool Planet::valid() const {
    return gravityMilliG >= 250 && gravityMilliG <= 3000 &&
           oxygenPermille >= 120 && oxygenPermille <= 300 &&
           pressurePa >= 65000 && pressurePa <= 150000 &&
           temperatureC >= -10 && temperatureC <= 40 &&
           lightPermille >= 400 && lightPermille <= 1600;
}

Real Distribution::mean() const {
    Real value{};
    for (int i = 0; i < 7; ++i) value += share[i] * trait(i);
    return value;
}

Entity found(World& world, Lineage line) {
    name(line); // Validate before allocating an entity.
    Population p{line, {}, {}};
    p.reach.share[0] = one;
    p.support.share[5] = one;
    auto id = world.create();
    world.add<Population>(id, p);
    return id;
}

bool step(World& world, Entity id, const Planet& planet) {
    if (!planet.valid() || !world.has<Population>(id)) return false;
    auto& p = world.get<Population>(id);
    if (p.generation >= maxGenerations) return false;
    const auto gravity = Real::fromRatio(planet.gravityMilliG,1000);
    const auto thermal = Real::fromRatio(115-planet.temperatureC,100);
    const bool plant = p.lineage == Lineage::Tree;
    const auto resource = plant ? Real::fromRatio(planet.lightPermille,1000)
        : Real::fromRatio(planet.oxygenPermille,210) * Real::fromRatio(planet.pressurePa,101325);
    const auto variation = Real::fromRatio(plant ? 30 : p.lineage == Lineage::Deer ? 22 : 16,1000);
    select(p.reach, gravity, resource, variation);
    select(p.support, one, gravity*thermal, variation);
    ++p.generation;
    return true;
}

Population simulate(Lineage line, const Planet& planet, int generations) {
    if (!planet.valid() || generations < 0 || generations > maxGenerations)
        throw std::invalid_argument("Invalid planet or generation count");
    World world;
    auto id = found(world,line);
    for (int i = 0; i < generations; ++i) step(world,id,planet);
    return world.get<Population>(id);
}
} // namespace aiverse::genesis
