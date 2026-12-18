#pragma once
// The animals of genesis_wild heard: what the living world does (alarms, fights, births) as
// plays of the planet's own voice bank (src/Voice.h), each at the animal and at its own pitch.
// Renderer-free: the window (WildScene.cpp) plays the cues through the engine's AudioEngine;
// tests/WildSound.cpp checks them without a device.
//
//   bank   one voice kit per niche from the planet's body plans and its air and sea; the
//          `audio.json` fragment is voice::bank(), sounds "genesis.<niche>.<sound>"
//   cues   alarmed, fled -> alarm; bitten, charged, defended, display -> threat;
//          born, fed, tamed -> call; an animal is heard at most once per batch of events
//   pitch  the animal's own size from its genes (Event::scale, length against the plan):
//          voice::pitchPermille, scale^(-3 q) with the organ's mass exponent q, so a large
//          stag calls lower than a small hind; the bank's random spread comes on top
#include "Herd.h"
#include "Living.h"
#include "Voice.h"
#include <set>
#include <string>
#include <vector>

namespace aiverse::genesis::scene {

inline voice::Atmosphere wildAir(const Spec& s) {
    voice::Atmosphere a;
    a.pressure_Pa=s.pressurePa;
    a.temperature_C=s.temperatureC;
    a.oxygen_ppm=s.oxygenPermille*1000;
    a.ocean_permille=s.oceanPermille;
    a.nitrogen_ppm=std::max<voice::I>(1000000-a.oxygen_ppm-a.argon_ppm-a.carbon_ppm,0);
    return a;
}
// One kit per niche, in bodyplan::niches order.
inline std::vector<voice::Kit> wildKits(const Spec& s) {
    std::vector<voice::Kit> kits;
    for (auto n:bodyplan::niches) kits.push_back(voice::kit(s.plan(n),wildAir(s),s.gravityMilliG));
    return kits;
}
inline std::string wildBank(const Spec& s) { return voice::bank(wildKits(s),wildAir(s)); }

struct Cue {
    std::string sound;     // "genesis.<niche>.<sound>"
    float x=0, z=0;        // where the animal is (metres)
    float pitch=1;         // its own pitch against the species' voice
    living::EventKind cause{};
    std::uint64_t animal=0;
};

inline const char* soundOf(living::EventKind k) {
    using K=living::EventKind;
    switch (k) {
        case K::alarmed: case K::fled: return "alarm";
        case K::bitten: case K::charged: case K::defended: case K::display: return "threat";
        case K::born: case K::fed: case K::tamed: return "call";
        default: return nullptr;
    }
}

// The cues of one batch of events (World::takeEvents()). Silent kits and sounds a kit does not
// have (a crawler's alarm) give nothing.
inline std::vector<Cue> cues(const std::vector<living::Event>& events,const living::World& world,const std::vector<voice::Kit>& kits) {
    std::vector<Cue> out;
    std::set<std::uint64_t> heard;
    const auto& sp=world.species();
    for (const auto& e:events) {
        const char* s=soundOf(e.kind);
        if (!s || e.species<0 || e.species>=int(sp.size())) continue;
        const auto niche=sp[std::size_t(e.species)].niche;
        const voice::Kit* kit=nullptr;
        for (const auto& k:kits) if (k.niche==niche) kit=&k;
        if (!kit || kit->silent) continue;
        bool has=false;
        for (const auto& snd:kit->sounds) has=has || snd.name==s;
        if (!has || !heard.insert(e.animal).second) continue;
        Cue c;
        c.sound=std::string("genesis.")+bodyplan::name(niche)+"."+s;
        c.x=e.x; c.z=e.z;
        c.pitch=float(voice::pitchPermille(kit->organ,voice::I(e.scale*1000.f+.5f)))*.001f;
        c.cause=e.kind;
        c.animal=e.animal;
        out.push_back(std::move(c));
    }
    return out;
}

} // namespace aiverse::genesis::scene
