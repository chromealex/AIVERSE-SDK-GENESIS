#pragma once
#include "engine/core/ECS.h"
#include "engine/core/Fixed.h"
#include <array>
#include <string>
#include <string_view>


namespace aiverse::genesis {
enum class Lineage { Tree, Deer, Human };

struct Planet {
    int gravityMilliG = 1000;
    int oxygenPermille = 210;
    int pressurePa = 101325;
    int temperatureC = 15;
    int lightPermille = 1000;
    bool valid() const;
};

struct Distribution {
    // From 0.4 to 1.6 times the characteristic trait scale.
    std::array<Real, 7> share{};
    Real mean() const;
};

struct Population {
    Lineage lineage;
    Distribution reach, support;
    int generation = 0;
};

constexpr int maxGenerations = 512;
const char* name(Lineage lineage);
Entity found(World& world, Lineage lineage);
bool step(World& world, Entity population, const Planet& planet);
Population simulate(Lineage lineage, const Planet& planet, int generations);
// Endpoints of the authored deformation axes, in thousandths.
struct Morphs { int shortReach, longReach, lightSupport, heavySupport; };
Morphs morphs(const Population& population);
// Host supplies proportions from the source mesh at its foot and crown.
struct Profile { float height, width, taper; };
Profile profile(const Population& population);
} // namespace aiverse::genesis
