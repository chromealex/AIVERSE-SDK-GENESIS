#include "Biosphere.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace aiverse::genesis {
Scenario scenario(std::string_view preset) {
    Scenario s{};
    auto& p=s.planet;
    auto& c=s.climate;
    p.useAtmosphere=true;
    if (preset=="superEarth") p.gravityMilliG=2000;
    else if (preset=="ocean") {
        c.oceanPermille=970;
        c.rainMm=1750;
        p.waterVaporPpm=15000;
    } else if (preset=="redStar") {
        c.redPermille=880;
        c.radiationPermille=1700;
        p.lightPermille=800;
    } else if (preset=="locked") {
        c.locked=1;
        c.rainMm=330;
        p.tiltTenths=0;
        p.lightPermille=700;
    } else if (preset=="alteredAir") {
        p.carbonDioxidePpm=1000;
        p.oxygenPermille=175;
        p.pressurePa=113000;
    } else if (preset!="earth") throw std::invalid_argument("Unknown biosphere preset");
    return s;
}

// GPU-TWIN: exempt — scalar feedback between existing single-region models.
static Real supply(const Biosphere& b) {
    if (!b.community.alive) return Real{};
    auto photo=b.community.photoShare;
    auto yield=photo*b.cell.photo+(Real::fromInt(1)-photo)*b.cell.reserve;
    // The cell budget already includes light and the atmosphere. Use it once.
    // The surviving producer fraction scales the available population resource.
    return yield*(Real::fromRatio(1,2)+b.community.producers);
}

// A load above one g consumes an illustrative fraction of net production.
// Use the inherited support of the parent population to moderate this cost.
static Cell production(const Biosphere& b,const Planet& planet,Real membrane,Real support) {
    auto cell=cellBudget(b.habitat,b.climate,membrane*Real::fromRatio(planet.membranePermille,1000));
    auto load=Real::fromRatio(std::max(0,planet.gravityMilliG-1000),1000);
    auto cost=load*Real::fromRatio(1,8)/(Real::fromInt(1)+support);
    cell.upkeep=std::min(Real::fromInt(1),cell.upkeep+cost);
    cell.photo=std::max(Real{},cell.photo-cost);
    cell.reserve=std::max(Real{},cell.reserve-cost);
    return cell;
}

Entity foundBiosphere(World& world,const Scenario& s) {
    if (!s.planet.valid() || !s.climate.valid() ||
        (s.planet.diet!=Diet::Automatic && s.planet.diet!=Diet::Producer))
        throw std::invalid_argument("Invalid producer scenario");
    Biosphere b{};
    b.climate=s.climate;
    b.community=founders();
    b.habitat=advanceHabitat(s.planet,b.climate,Real::fromRatio(1,2),0);
    // Initial diagnostics use the common starting reservoir. No ecology tick yet.
    b.habitat.water=Real::fromRatio(1,2);
    b.cell=production(b,s.planet,Real::fromInt(1),Real::fromRatio(7,5));
    b.supply=supply(b);
    auto id=found(world,Lineage::Tree);
    world.add<Biosphere>(id,std::move(b));
    return id;
}

Real advanceBiosphere(Biosphere& b,const Population& p,const Planet& planet) {
    b.habitat=advanceHabitat(planet,b.climate,b.habitat.water,p.generation);
    b.cell=production(b,planet,p.membrane.mean(),p.support.mean());
    advanceCommunity(b.community,b.habitat,b.cell,p.generation);
    b.supply=supply(b);
    return b.supply;
}
} // namespace aiverse::genesis
