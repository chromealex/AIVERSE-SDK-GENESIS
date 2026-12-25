#include "Fauna.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int grazerGuild=101;
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }
Real fraction(Real x) { return std::clamp(x,Real{},one); }
int roundPositive(Real x) { return static_cast<int>((x+units(500)).toInt()); }

void check(const Population& animal,const Biosphere& b,const Planet& planet) {
    if (!planet.valid() || !b.climate.valid() || animal.lineage!=Lineage::Deer ||
        communityCount(b.community,grazerGuild)<=0)
        throw std::invalid_argument("Expected a living grazer and valid habitat");
}
} // namespace

// GPU-TWIN: exempt — scalar habitat adapter for one seven-class population.
void advanceFauna(World& world,Entity animalId,const Biosphere& b,const Planet& planet) {
    if (!world.has<Population>(animalId))
        throw std::invalid_argument("Missing grazer population");
    const auto& animal=world.get<Population>(animalId);
    check(animal,b,planet);
    if (!b.community.ecology.initialized || b.community.ecology.lastTick!=animal.generation)
        throw std::invalid_argument("Advance the habitat once before its grazers");

    // Map the stock and flow of edible resources per competing grazer to the
    // existing selection model's resource input. Never modify the shared planet.
    auto local=planet;
    local.diet=Diet::Grazer;
    local.useAtmosphere=true;
    auto forage=(b.community.producers+b.supply)/(one+b.community.grazers);
    local.lightPermille=std::clamp(roundPositive(forage*planet.lightPermille),400,1600);
    local.temperatureC=std::clamp(roundPositive(b.habitat.heat+Real::fromInt(100))-100,-10,40);
    if (!step(world,animalId,local)) throw std::invalid_argument("Invalid grazer step");
}

// GPU-TWIN: exempt — art-directed proportions for a single specimen export.
Fauna fauna(const Population& animal,const Biosphere& b,const Planet& planet) {
    check(animal,b,planet);
    const auto reach=animal.reach.mean()-units(930);
    const auto support=animal.support.mean()-units(1040);
    const auto allocation=animal.allocation.mean()-units(930);
    const auto digestion=animal.digestion.mean()-units(1060);
    const auto coast=fraction((units(b.climate.oceanPermille)-units(770))*5);
    const auto load=fraction(units(planet.gravityMilliG)-one);
    const auto darkness=fraction((units(660)-b.habitat.light)*2+
                                 (units(b.climate.redPermille)-units(500))*units(1650));
    const auto browse=fraction((b.community.producers-units(620))*10);
    const auto cold=fraction((Real::fromInt(16)-b.habitat.heat)/20);
    // A dry, dim habitat favours a compact body. A red-shifted habitat
    // with more water retains longer limbs and larger listening surfaces.
    const auto shelter=fraction((units(550)-b.habitat.water)*5)*darkness;
    const auto red=fraction((units(b.climate.redPermille)-units(500))*2);
    const auto premium=fraction((b.community.predators-units(500))*2);
    auto positive=[](int base,Real delta,int low,int high) {
        return std::clamp(base+roundPositive(delta+Real::fromInt(2000))-2000,low,high);
    };
    Fauna a{};
    a.trunkMm=positive(920,reach*290+coast*160+load*110+browse*110-shelter*125,650,1260);
    a.depthMm=positive(520,support*190+digestion*65+load*70-coast*60+shelter*55-red*65,355,710);
    a.widthMm=positive(400,support*150+digestion*55+load*70+coast*30+shelter*55-red*58,290,620);
    a.legMm=positive(810,reach*365-load*115-coast*340+browse*220-shelter*260+red*115,420,1350);
    a.legMm=std::max(a.legMm,(a.depthMm*9+9)/10);
    a.neckMm=positive(560,allocation*400-load*110-coast*180+browse*420-shelter*185+red*105,270,1080);
    a.headMm=positive(390,reach*90+load*40+coast*45-shelter*48,290,485);
    a.limbPermille=positive(1000,support*580+load*460+coast*220-browse*100+shelter*295-red*125,700,1700);
    a.earPermille=positive(950,darkness*800-coast*300-load*170-shelter*420+red*150,650,1650);
    a.eyePermille=positive(980,darkness*790+coast*75+shelter*200-red*165,650,1650);
    a.hornPermille=positive(125,premium*300+load*720+browse*810-coast*750-darkness*310,0,1000);
    a.tailMm=positive(250,coast*540+darkness*250-browse*60+shelter*170-red*190,135,820);
    a.webPermille=roundPositive(coast*1000);
    a.coatPermille=positive(325,cold*510+load*315-coast*495+darkness*240,0,1000);
    return a;
}
} // namespace aiverse::genesis
