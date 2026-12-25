#pragma once
// Which species of a planet's atlas (method `atlas`, Atlas.h) live where a scene or a game stands.
//
// The atlas has every species of the planet: in each biome the dominant line of every animal
// niche (History.h) and the plants of every vegetation layer. A living world shows one place, so
// it takes, for every niche and layer, the atlas species of the biome nearest the place's latitude
// (land biomes for land animals and plants, seas for swimmers and water plants); a niche missing
// there falls back to the planet's most abundant species of that niche. The `world` method embeds
// the atlas (key `atlas`, on by default for a catalogue planet or an exoplanet request), so
// genesis_scene, genesis_wild and src/Kit.h games show the very species, plans, colours and mesh
// vectors of the atlas tree without a separate call.
//
// Renderer-free; integers only (byte-identical in both numeric modes).
#include "BodyPlan.h"
#include "engine/platform/PluginJson.h"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace aiverse::genesis::atlaspick {
using I=std::int64_t;
using Value=plugins::json::Value;

inline constexpr const char* layers[4]{"canopy","shrub","ground","aquatic"};

struct Pick {
    int land=-1, sea=-1;                                  // atlas biome ids the place stands in (-1: none)
    std::array<const Value*,5> animals{};                 // by bodyplan::Niche, null: none on the planet
    std::array<const Value*,4> plants{};                  // by `layers`
    explicit operator bool() const {
        for (const auto* a : animals) if (a) return true;
        for (const auto* p : plants) if (p) return true;
        return false;
    }
};

// True when the reply (world or atlas) carries atlas species.
inline const Value* atlasOf(const Value& reply) {
    if (reply.find("experiment") && reply["experiment"].str()=="atlas") return &reply;
    const auto* a=reply.find("atlas");
    if (!a || !a->isObject() || !a->find("species") || !(*a)["species"].isArray()) return nullptr;
    return a;
}

inline I num(const Value& v,const char* key,I def) {
    const auto* f=v.find(key);
    return f ? f->i64(def) : def;
}

// latitudeTenths: where the place lies (450 = 45 degrees north, the scenes' default).
inline Pick pick(const Value& atlas,I latitudeTenths=450) {
    Pick out;
    const auto& biomes=atlas["biomes"].arr;
    auto marine=[&](I id) {
        for (const auto& b : biomes) if (num(b,"id",-1)==id) return b["marine"].boolean(false);
        return false;
    };
    auto distance=[&](I id) {   // latitude distance of a biome (missing latitude: by id order)
        for (const auto& b : biomes) if (num(b,"id",-1)==id) {
            const auto* lat=b.find("latMeanTenths");
            return lat ? std::abs(lat->i64(0)-latitudeTenths) : I(100000+id);
        }
        return I(1)<<40;
    };
    // The place: the nearest land biome with life, and the nearest sea.
    I bestLand=I(1)<<41, bestSea=I(1)<<41;
    for (const auto& sp : atlas["species"].arr) {
        const std::string kingdom=sp["kingdom"].str();
        if (kingdom!="animal" && kingdom!="plant") continue;
        for (const auto& b : sp["biomes"].arr) {
            const I id=b.i64(-1), d=distance(id);
            if (marine(id)) { if (d<bestSea) { bestSea=d; out.sea=int(id); } }
            else if (d<bestLand) { bestLand=d; out.land=int(id); }
        }
    }
    auto lives=[&](const Value& sp,int biome) {
        if (biome<0) return false;
        for (const auto& b : sp["biomes"].arr) if (b.i64(-1)==biome) return true;
        return false;
    };
    // Planet mode (no biomes): every species lives on the whole planet.
    auto score=[&](const Value& sp,bool sea) {
        if (sp["biomes"].arr.empty()) return I(0);
        return lives(sp,sea ? out.sea : out.land) ? I(0) : I(1);
    };
    std::array<I,5> animalScore; animalScore.fill(I(1)<<50);
    std::array<I,4> plantScore; plantScore.fill(I(1)<<50);
    for (const auto& sp : atlas["species"].arr) {
        const std::string kingdom=sp["kingdom"].str();
        if (kingdom=="animal") {
            if (sp.find("viable") && !sp["viable"].boolean(true)) continue;
            const auto n=bodyplan::niche(sp["group"].str("grazer"));
            // Here first, then the most abundant line of the planet.
            const I s=score(sp,n==bodyplan::Niche::swimmer)*(I(1)<<40)-num(sp,"abundance",0);
            if (s<animalScore[std::size_t(n)]) { animalScore[std::size_t(n)]=s; out.animals[std::size_t(n)]=&sp; }
        } else if (kingdom=="plant") {
            const std::string layer=sp["group"].str();
            for (std::size_t k=0;k<4;++k) if (layer==layers[k]) {
                const I s=score(sp,layer=="aquatic")*(I(1)<<40)-num(sp,"coverPermille",0);
                if (s<plantScore[k]) { plantScore[k]=s; out.plants[k]=&sp; }
            }
        }
    }
    return out;
}

// No latitude was asked for: the planet decides (placeLatitude).
inline constexpr I kAnyLatitude=100000;

// The latitude of the place, tenths of a degree: the asked one, else 45 N. On a tidally locked
// planet the biomes count from the terminator (Biome.h: -900 under the star, +900 under the stars),
// where 45 N is frozen night, so its default place is 45 degrees from the point under the star.
inline I placeLatitude(I asked,bool locked) {
    return asked!=kAnyLatitude ? asked : locked ? I(-450) : I(450);
}

// The asked latitude from GENESIS_SCENE_LATITUDE, kAnyLatitude without it.
inline I latitudeFromEnv() {
    const char* e=std::getenv("GENESIS_SCENE_LATITUDE");
    return e && *e ? I(std::atoll(e)) : kAnyLatitude;
}

} // namespace aiverse::genesis::atlaspick
