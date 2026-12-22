#pragma once
// The realm (src/Realm.h: weather, fire, villages) genesis_wild puts over its living world, built
// the same way by the window and by the session check (tests/WildNet.cpp), so that every player
// of a session builds the same realm from the same settings.
#include "Wild.h"
#include "AtlasPick.h"
#include "Biome.h"
#include "Landscape.h"
#include "PlantLife.h"
#include "Realm.h"
#include "Sapience.h"
#include "Settlement.h"
#include "Weather.h"
#include <memory>
#include <string>

namespace aiverse::genesis::scene {

struct RealmSetup {
    std::unique_ptr<realm::Realm> realm;
    sapience::Mind mind;
    int biome=-1;                 // index in the planet's atlas, -1: flat climate
    biome::Kind kind{};
};

// The land biome of a latitude (tenths of a degree), else the planet's home biome; -1: none.
inline int placeBiome(const biome::Atlas& at,int latitude) {
    const int b=biome::biomeAt(at,latitude,200);
    return b>=0 && !biome::marine(at.biomes[std::size_t(b)].kind) ? b : landscape::home(at);
}

// The plants' year at that latitude (PlantLife.h): seasons of the same biome the weather follows.
// latitude: tenths of a degree, atlaspick::kAnyLatitude for the planet's default place (45 N, or the
// day side of a tidally locked planet).
inline plantlife::Calendar plantCalendar(const Spec& spec,int latitude) {
    biome::Planet planet;
    planet.env=spec.environment;
    const auto at=biome::atlas(planet);
    const int b=placeBiome(at,int(atlaspick::placeLatitude(latitude,spec.environment.locked!=0)));
    return b>=0 ? plantlife::calendar(at.biomes[std::size_t(b)]) : plantlife::Calendar{};
}

// latitude: tenths of a degree (the biome the weather follows); minds: Sapience.h minds("auto"...).
inline RealmSetup buildRealm(const Spec& spec,living::World& world,int latitude,const std::string& minds,std::uint64_t seed=0x5245414cULL,int history=3) {
    RealmSetup out;
    biome::Planet planet;
    planet.env=spec.environment;
    const auto at=biome::atlas(planet);
    const int b=placeBiome(at,int(atlaspick::placeLatitude(latitude,spec.environment.locked!=0)));
    const auto climate=b>=0 ? weather::climate(at,b) : weather::climate(spec.environment);
    // The people start as settlers (huts around a hearth) where the land allows it.
    out.mind=settlement::awaken(spec.plans,spec.environment,0x50454f50ULL,sapience::minds(minds.c_str()),sapience::Stage::settler);
    realm::Config cfg;
    cfg.folk.startPeople=40;
    cfg.villageSearchMm=300000;
    // Three clans of the people, with GENESIS_WILD_HISTORY years (3) of their past behind them: tools,
    // workshops, roads and old quarrels are there when the game starts.
    cfg.startVillages=3;
    cfg.historyYears=history;
    cfg.coverPermille=spec.trees ? 1000 : 500;
    out.realm=std::make_unique<realm::Realm>(world,climate,out.mind,spec.environment,cfg,seed);
    out.biome=b;
    if (b>=0) out.kind=at.biomes[std::size_t(b)].kind;
    return out;
}

} // namespace aiverse::genesis::scene
