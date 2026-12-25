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
//   motion steps and wings in time with the drawn gait (Instance::phase, one stride or beat
//          per cycle, the cycle the skinned clip and the crowd legs play): a footfall each
//          time the phase passes k/footfalls (2 per leg pair), a wing whoosh per downstroke;
//          buzzing insects, gliders and limbless crawlers hold a looping voice that follows
//          the animal. Only moving animals near the listener, the nearest first. Pitch by size
//          from the same laws as the kit: footfall thud ~ 1/foot ~ scale^-1, whoosh ~ span^-0.7,
//          buzz (Pennycuick, isometric) ~ scale^-0.5, glide ~ 1/wing, slither ~ M^-0.1
#include "Herd.h"
#include "Living.h"
#include "Voice.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <unordered_map>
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
    living::EventKind cause{};   // the event (not for motion cues)
    std::uint64_t animal=0;
    bool motion=false;           // a footfall or a wingbeat, not an event
    float y=0;                   // motion cues: the animal's height (a flyer in the air)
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

// ---- motion: steps and wings in time with the gait ---------------------------------------
// How one niche's body sounds while it moves: the sound, beats per gait cycle (0: a held
// loop), its range and the size exponent of its pitch.
struct Tread {
    std::string sound;   // "genesis.<niche>.step" or ".wing"; empty: moves silently
    int beats=0;         // plays per cycle of Instance::phase; 0 with a sound: a loop
    float rangeM=0;
    float sizeExp=0;     // pitch = scale^sizeExp
};
inline Tread tread(const voice::Kit& k) {
    Tread t;
    if (k.silent) return t;
    const voice::Sound* step=nullptr; const voice::Sound* wing=nullptr;
    for (const auto& s:k.sounds) { if (s.name=="step") step=&s; if (s.name=="wing") wing=&s; }
    const std::string base=std::string("genesis.")+bodyplan::name(k.niche)+".";
    // Flyers are heard by their wings while they move; the rest by their feet.
    if (wing && (k.niche==bodyplan::Niche::flyer || !step)) {
        t.sound=base+"wing"; t.rangeM=float(wing->rangeMm)*.001f;
        if (!wing->loop) { t.beats=1; t.sizeExp=-.7f; }                 // whoosh per downstroke
        else t.sizeExp=k.flapMilliHz>=40000 ? -.5f : -1.f;              // buzz, or glide
    } else if (step) {
        t.sound=base+"step"; t.rangeM=float(step->rangeMm)*.001f;
        if (!step->loop) { t.beats=std::max<voice::I>(k.footfalls,1); t.sizeExp=-1.f; }
        else t.sizeExp=-.3f;                                           // slither
    }
    return t;
}

struct Held { std::uint64_t animal=0; std::string sound; float x=0, y=0, z=0, pitch=1; };

// What changed this frame: one-shot plays, loops to start, to move and to stop.
struct Heard {
    std::vector<Cue> plays;
    std::vector<Held> start, move;
    std::vector<std::uint64_t> stop;
};

// Frame-to-frame state of the moving animals heard. update() takes what is drawn this frame.
struct Footfalls {
    float radiusM=40;      // heard within this and within the sound's own range
    float minSpeed=.15f;   // m/s: slower is standing
    int maxPlays=12;       // one-shots per frame, nearest first
    int maxLoops=6;        // held loops at once, nearest first
    std::unordered_map<std::uint64_t,float> phase;   // last phase of each animal heard
    std::map<std::uint64_t,Held> held;                // loops playing now

    Heard update(const std::vector<living::Instance>& seen,const std::vector<living::Species>& sp,
                 const std::vector<voice::Kit>& kits,float lx,float lz) {
        std::vector<Tread> tr(kits.size());
        for (std::size_t i=0;i<kits.size();++i) tr[i]=tread(kits[i]);
        auto treadOf=[&](int species) -> const Tread* {
            if (species<0 || species>=int(sp.size())) return nullptr;
            for (std::size_t i=0;i<kits.size();++i) if (kits[i].niche==sp[std::size_t(species)].niche) return tr[i].sound.empty() ? nullptr : &tr[i];
            return nullptr;
        };
        std::unordered_map<std::uint64_t,float> next;
        std::vector<std::pair<float,Cue>> plays;
        std::vector<std::pair<float,Held>> loops;
        for (const auto& a:seen) {
            if (a.lod>1) continue;
            const Tread* t=treadOf(a.species);
            if (!t) continue;
            const float d=std::hypot(a.x-lx,a.z-lz);
            if (d>std::min(radiusM,t->rangeM)) continue;
            const float ph=a.phase-std::floor(a.phase);
            const auto last=phase.find(a.id);
            next[a.id]=ph;
            if (a.speed<minSpeed) continue;
            const float pitch=std::clamp(std::pow(std::max(a.scale,.05f),t->sizeExp),.5f,2.f);
            if (t->beats==0) { loops.push_back({d,Held{a.id,t->sound,a.x,a.y,a.z,pitch}}); continue; }
            if (last==phase.end()) continue;   // first seen: no beat to compare with
            const int n=t->beats;
            const int from=int(std::floor(last->second*float(n)));
            int to=int(std::floor(ph*float(n)));
            if (ph<last->second) to+=n;          // the cycle wrapped
            if (to<=from) continue;
            Cue c;
            c.sound=t->sound; c.x=a.x; c.y=a.y; c.z=a.z; c.pitch=pitch; c.animal=a.id; c.motion=true;
            plays.push_back({d,std::move(c)});
        }
        auto nearer=[](const auto& p,const auto& q) { return p.first!=q.first ? p.first<q.first : p.second.animal<q.second.animal; };
        std::sort(plays.begin(),plays.end(),nearer);
        std::sort(loops.begin(),loops.end(),nearer);
        Heard h;
        for (std::size_t i=0;i<plays.size() && int(i)<maxPlays;++i) h.plays.push_back(std::move(plays[i].second));
        std::map<std::uint64_t,Held> want;
        for (std::size_t i=0;i<loops.size() && int(i)<maxLoops;++i) want[loops[i].second.animal]=loops[i].second;
        for (const auto& [id,l]:held) {
            const auto w=want.find(id);
            if (w==want.end() || w->second.sound!=l.sound) h.stop.push_back(id);
        }
        for (const auto& [id,l]:want) {
            const auto o=held.find(id);
            (o!=held.end() && o->second.sound==l.sound ? h.move : h.start).push_back(l);
        }
        held=std::move(want);
        phase=std::move(next);
        return h;
    }
};

} // namespace aiverse::genesis::scene
