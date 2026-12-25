#include "Biosphere.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr auto one = Real::fromInt(1);
constexpr Real trait(int i) { return Real::fromRatio(2+i, 5); }

// GPU-TWIN: exempt — bounded single-specimen query, up to five tables of seven weights.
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
    if (wide) {
        if (gravityMilliG<100 || gravityMilliG>5000 || pressurePa<0 || pressurePa>10000000 ||
            pressurePicoPa<0 || pressurePicoPa>=1000000000 || (pressurePa && pressurePicoPa) ||
            oxygenPermille<0 || oxygenPermille>1000 || oxygenPpm < -1 || oxygenPpm>1000000 ||
            carbonDioxidePpm<0 || carbonDioxidePpm>1000000 || waterVaporPpm<0 || waterVaporPpm>1000000 ||
            temperatureC< -273 || temperatureC>600 || lightPermille<0 || lightPermille>5000 ||
            orbitMilliAU<1 || orbitMilliAU>100000 || (orbitMilliAU<100 && fluxMicroEarth<0) ||
            fluxMicroEarth < -1 || fluxMicroEarth>100000000 ||
            eccentricityPermille<0 || eccentricityPermille>800 ||
            dayHours<1 || dayHours>100000 || tiltTenths<0 || tiltTenths>1800) return false;
    } else {
        if (gravityMilliG<250 || gravityMilliG>3000 || pressurePa<65000 || pressurePa>150000 ||
            oxygenPermille<120 || oxygenPermille>300 || oxygenPpm!=-1 ||
            carbonDioxidePpm<1 || carbonDioxidePpm>10000 || waterVaporPpm<0 || waterVaporPpm>40000 ||
            temperatureC< -10 || temperatureC>40 || lightPermille<400 || lightPermille>1600 ||
            orbitMilliAU<600 || orbitMilliAU>2000 || eccentricityPermille<0 || eccentricityPermille>500 ||
            dayHours<4 || dayHours>240 || tiltTenths<0 || tiltTenths>900 ||
            fluxMicroEarth!=-1 || pressurePicoPa) return false;
    }
    return membranePermille >= 400 && membranePermille <= 1600 &&
           digestionPermille >= 100 && digestionPermille <= 1000 &&
           transferPermille >= 50 && transferPermille <= 800 &&
           argonPpm >= 0 && argonPpm <= 1000000 &&
           dryOxygen()+carbonDioxidePpm+argonPpm <= 1000000 &&
           (nitrogenPpm==-1 || nitrogenPpm==1000000-dryOxygen()-carbonDioxidePpm-argonPpm) &&
           diet >= Diet::Automatic && diet <= Diet::Omnivore;
}

// GPU-TWIN: exempt — a scalar mixture and two inherited shares for one specimen.
bool Planet::atmospheric() const {
    return wide || useAtmosphere || carbonDioxidePpm!=420 || waterVaporPpm!=10000 ||
           argonPpm!=9340 || nitrogenPpm!=-1;
}

Atmosphere atmosphere(const Planet& planet) {
    if (!planet.valid()) throw std::invalid_argument("Invalid gas mixture");
    Atmosphere air{};
    air.oxygenPpm=planet.dryOxygen();
    air.nitrogenPpm=1000000-air.oxygenPpm-planet.argonPpm-planet.carbonDioxidePpm;
    // Dry mole fractions are diluted by water vapour. Keep trace gases precise
    // even in 16-fractional-bit builds by rounding once to integer millipascals.
    auto partial=[&](int dryPpm) {
        // Split high digits before multiplying by humidity. Even 10 MPa
        // of pure gas fits int64_t and keeps a single final rounding.
        const auto dry=int64_t(planet.pressurePa)*dryPpm;
        const auto factor=1000000-planet.waterVaporPpm;
        return (dry/1000000000)*factor+((dry%1000000000)*factor+500000000)/1000000000;
    };
    air.oxygenMilliPa=partial(air.oxygenPpm);
    air.carbonMilliPa=partial(planet.carbonDioxidePpm);
    air.vaporMilliPa=(int64_t(planet.pressurePa)*planet.waterVaporPpm+500)/1000;
    auto response=[](int64_t value,int reference) {
        return Real::fromRatio(2*value,value+reference);
    };
    // These are illustrative resource indices, not gas-exchange predictions.
    const auto carbon=response(air.carbonMilliPa,42131);
    const auto moisture=response(air.vaporMilliPa,1013250);
    const auto oxygen=response(air.oxygenMilliPa,21065468);
    air.productivity=carbon*(one+moisture)*Real::fromRatio(1,2)*
                     (Real::fromInt(4)+oxygen)/Real::fromInt(5);
    return air;
}

Real Distribution::mean() const {
    Real value{};
    for (int i = 0; i < 7; ++i) value += share[i] * trait(i);
    return value;
}

// GPU-TWIN: exempt — scalar annual budget for one offline population query.
bool Planet::ecology() const {
    return atmospheric() || useEcology || diet!=Diet::Automatic || orbitMilliAU!=1000 || eccentricityPermille!=17 ||
        dayHours!=24 || tiltTenths!=234 || membranePermille!=1000 ||
        digestionPermille!=750 || transferPermille!=200;
}

Real orbitalFlux(const Planet& planet) {
    if (!planet.valid()) throw std::invalid_argument("Invalid planet");
    auto a=Real::fromRatio(planet.orbitMilliAU,1000);
    auto e=Real::fromRatio(planet.eccentricityPermille,1000);
    // Mean inverse-square flux over time on a Kepler ellipse, solar luminosity.
    auto root=one;
    for (int i=0;i<5;++i) root=(root+(one-e*e)/root)*Real::fromRatio(1,2);
    if (planet.fluxMicroEarth>=0) return Real::fromRatio(planet.fluxMicroEarth,1000000)/root;
    return one/(a*a*root);
}

Budget budget(const Population& p, const Planet& planet) {
    if (!planet.valid()) throw std::invalid_argument("Invalid planet");
    auto ratio=[](int v){return Real::fromRatio(v,1000);};
    Budget b{};
    auto a=ratio(planet.orbitMilliAU), e=ratio(planet.eccentricityPermille);
    b.nearAU=a*(one-e);
    b.farAU=a*(one+e);
    b.flux=orbitalFlux(planet);
    // Illustrative storage costs for dark intervals and seasonal variability.
    auto night=Real::fromRatio(planet.dayHours,240);
    auto tilt=Real::fromRatio(planet.seasonalTilt(),900);
    auto stress=one+night+tilt*tilt+e;
    b.plants=ratio(planet.lightPermille)*b.flux/stress;
    if (planet.atmospheric()) b.plants=b.plants*atmosphere(planet).productivity;
    b.herbivores=b.plants*ratio(planet.transferPermille);
    b.diet=planet.diet;
    if (b.diet==Diet::Automatic)
        b.diet=p.lineage==Lineage::Tree ? Diet::Producer :
               p.lineage==Lineage::Human ? Diet::Omnivore : Diet::Grazer;
    if ((b.diet==Diet::Producer)!=(p.lineage==Lineage::Tree))
        throw std::invalid_argument("Diet incompatible with lineage");
    const auto area=ratio(planet.membranePermille)*p.membrane.mean();
    // Increasing exchange area saturates uptake and raises maintenance cost.
    b.exchange=(area*2/(one+area))*(one+ratio(150))/(one+ratio(150)*area*area);
    b.food=b.plants;
    b.absorption=one;
    if (b.diet!=Diet::Producer) {
        if (b.diet==Diet::Predator) b.food=b.herbivores;
        if (b.diet==Diet::Omnivore) b.food=(b.plants+b.herbivores)*ratio(500);
        auto gut=p.digestion.mean();
        b.absorption=std::min(one,ratio(planet.digestionPermille)*gut*2/(one+gut));
    }
    b.energy=b.food*b.absorption*b.exchange;
    return b;
}

Entity found(World& world, Lineage line) {
    name(line); // Validate before allocating an entity.
    Population p{line, {}, {}};
    p.reach.share[0] = one;
    p.support.share[5] = one;
    p.allocation.share[3] = one;
    p.membrane.share[3] = p.digestion.share[3] = one;
    auto id = world.create();
    world.add<Population>(id, p);
    return id;
}

bool step(World& world, Entity id, const Planet& input) {
    Planet planet=input;
    const bool coupled=world.has<Biosphere>(id);
    if (coupled) planet.useAtmosphere=true;
    if (!planet.valid() || !world.has<Population>(id)) return false;
    auto& p = world.get<Population>(id);
    if (p.generation >= maxGenerations) return false;
    const auto gravity = Real::fromRatio(planet.gravityMilliG,1000);
    const auto thermal = Real::fromRatio(std::max(5,115-planet.temperatureC),100);
    const bool plant = p.lineage == Lineage::Tree;
    auto resource = plant ? Real::fromRatio(planet.lightPermille,1000)
        : Real::fromRatio(planet.dryOxygen(),210000) * Real::fromRatio(planet.pressurePa,101325);
    const auto variation = Real::fromRatio(plant ? 30 : p.lineage == Lineage::Deer ? 22 : 16,1000);
    if (planet.ecology()) {
        if (planet.diet!=Diet::Automatic && (planet.diet==Diet::Producer)!=plant) return false;
        auto b=budget(p,planet);
        if (coupled) {
            auto& system=world.get<Biosphere>(id);
            if (!plant || !system.climate.valid()) return false;
            b.energy=b.food=advanceBiosphere(system,p,planet);
            if (!system.community.alive) {
                ++p.generation;
                return true;
            }
        }
        if (planet.atmospheric()) {
            const auto air=atmosphere(planet);
            if (plant) {
                // Both forms coexist at founding. More foliage has a return and a cost.
                // Relative contributions accumulate across generations, including after
                // a change of environment. A small symmetric switch preserves diversity.
                const auto advantage=(air.productivity-one)*Real::fromRatio(1,12);
                auto spreading=p.spreadingShare*(one+advantage);
                auto compact=(one-p.spreadingShare)*(one-advantage);
                auto change=Real::fromRatio(1,500);
                p.spreadingShare=change+(spreading/(spreading+compact))*(one-change*2);
            } else {
                resource=Real::fromRatio(air.oxygenMilliPa,21065468);
            }
        }
        // All demands use the same parent generation. Only then change the shares.
        auto scarcity=one/(one+b.food);
        select(p.membrane,Real::fromRatio(planet.membranePermille,1000),
               scarcity+Real::fromRatio(1,2),variation);
        if (!plant) select(p.digestion,Real::fromRatio(planet.digestionPermille,750),
                           scarcity+Real::fromRatio(1,2),variation);
        auto supply=b.energy*2/(one+b.energy);
        resource=plant ? supply : resource*supply;
    }
    select(p.reach, gravity, resource, variation);
    select(p.support, one, gravity*thermal, variation);
    // A third inherited trait allocates length between lower and upper
    // regions. Resource availability and the thermal proxy oppose one another.
    select(p.allocation, thermal, resource, variation);
    ++p.generation;
    return true;
}

Population simulate(Lineage line, const Planet& planet, int generations) {
    if (!planet.valid() || generations < 0 || generations > maxGenerations)
        throw std::invalid_argument("Invalid planet or generation count");
    World world;
    auto id = found(world,line);
    if (planet.ecology()) budget(world.get<Population>(id),planet);
    for (int i = 0; i < generations; ++i)
        if (!step(world,id,planet)) throw std::invalid_argument("Invalid population step");
    return world.get<Population>(id);
}
} // namespace aiverse::genesis
