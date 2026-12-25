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
    // O2, CO2, Ar and N2 are dry fractions. Water is a fraction of total gas.
    int carbonDioxidePpm = 420;
    int waterVaporPpm = 10000;
    int argonPpm = 9340;
    int nitrogenPpm = -1; // Auto-balance when omitted.
    bool useAtmosphere = false;
    // Wide inputs are opt-in. Flux at the semi-major axis can be supplied
    // directly for stars other than the Sun. A sub-millipascal pressure
    // uses pressurePa=0 and is retained for reporting and water retention.
    bool wide=false;
    int oxygenPpm=-1, fluxMicroEarth=-1, pressurePicoPa=0;
    int dryOxygen() const { return oxygenPpm<0 ? oxygenPermille*1000 : oxygenPpm; }
    int seasonalTilt() const { return tiltTenths>900 ? 1800-tiltTenths : tiltTenths; }
    bool atmospheric() const;
    bool valid() const;
    bool ecology() const;
};

struct Atmosphere {
    int oxygenPpm, nitrogenPpm;
    int64_t oxygenMilliPa, carbonMilliPa, vaporMilliPa;
    Real productivity;
};
Atmosphere atmosphere(const Planet& planet);
Real orbitalFlux(const Planet& planet);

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
    Real spreadingShare=Real::fromRatio(1,2);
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
    int spreadingPermille;
};
Growth growth(const Population& population, const Planet& planet);

struct Station {
    const char* name;
    float level, stretch, width, depth;
};
using Anatomy = std::array<Station,5>;
Anatomy anatomy(const Population& population);
} // namespace aiverse::genesis
