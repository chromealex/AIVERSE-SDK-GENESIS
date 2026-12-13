#include "Coevolution.h"
#include <stdexcept>

namespace aiverse::genesis {
Entity foundCoevolution(World& world,const Scenario& s,CycleOptions options) {
    if (options.thresholdPermille<450 || options.thresholdPermille>800 ||
        options.nicheMask<0 || options.nicheMask>7)
        throw std::invalid_argument("Expected threshold 450..800 and niche mask 0..7");
    auto planet=startCycle(s,options.gasLayer,options.interiorPermille,options.initialOxygenPpm);
    const auto id=world.create();
    world.add<Coevolution>(id,Coevolution{s,options});
    world.add<PlanetCycle>(id,planet);
    world.add<Emergence>(id,Emergence{});
    world.add<Alternatives>(id,Alternatives{});
    return id;
}

// GPU-TWIN: exempt — scheduling a single offline scenario, no bulk updates.
void advanceCoevolution(World& world,Entity id) {
    auto& run=world.get<Coevolution>(id);
    auto& planet=world.get<PlanetCycle>(id);
    auto& pre=world.get<Emergence>(id);
    auto& life=world.get<Alternatives>(id);
    const auto& opt=run.options;
    const int tick=planet.tick+1;
    advancePlanet(planet,run.environment,opt.feedback ? run.pending : LifeFlux{},tick);
    const auto events=advanceEmergence(pre,planet.conditions,tick,opt.thresholdPermille,opt.nicheMask);
    run.pending=advanceAlternatives(life,planet.conditions,events,tick);
    for (bool born:events)
        if (born && run.firstLife<0) run.firstLife=tick;
}
} // namespace aiverse::genesis
