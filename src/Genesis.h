#pragma once
#include "engine/core/ECS.h"
#include "engine/core/Fixed.h"
#include <array>


namespace aiverse::genesis {
enum class Lineage { Tree, Deer, Human };

enum class Diet { Automatic, Producer, Grazer, Predator, Omnivore };

struct Planet {
    int gravityMilliG = 1000;
    int oxygenPermille = 210;
    int pressurePa = 101325;
    int temperatureC = 15;
    int lightPermille = 1000;
    int orbitMilliAU = 1000;
    int eccentricityPermille = 17;
    int dayHours = 24;
    int tiltTenths = 234;
    int membranePermille = 1000;
    int digestionPermille = 750;
    int transferPermille = 200;
    Diet diet = Diet::Automatic;
    bool useEcology = false;
    bool valid() const;
    bool ecology() const;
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
    Distribution allocation{}, membrane{}, digestion{};
};

struct Budget {
    Diet diet;
    Real nearAU, farAU, flux, plants, herbivores, food, absorption, exchange, energy;
};
Budget budget(const Population& population, const Planet& planet);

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

// One mature tree phenotype inferred from the current ECS population.
struct Growth {
    int leaderMm, radiusMm, branchCount, lateralMm, shootsPerTwig, leafMm;
};
Growth growth(const Population& population, const Planet& planet);

struct Station {
    const char* name;
    float level, stretch, width, depth;
};
using Anatomy = std::array<Station,5>;
Anatomy anatomy(const Population& population);
} // namespace aiverse::genesis
