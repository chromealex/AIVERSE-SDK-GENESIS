#pragma once
// The demo scene's herd heard (genesis_scene): the same voice bank and gait sounds as genesis_wild
// (WildSound.h), read from the Herd's entities instead of the living world's events.
// Renderer-free: Scene.cpp plays the result through the engine's AudioEngine; tests/WildSound.cpp
// checks it without a device.
//
//   events  a grazer whose alarm starts -> alarm; a hunter that starts a chase -> threat;
//           a new grazer of the ledger (a birth, growth below 0.7) -> call
//   motion  grazers, hunters and the flyer, swimmer and crawler critters as instances with their
//           Pose phase, fed to Footfalls: footfalls and wingbeats in time with the drawn gait
//   pitch   each animal's own size: Creature scale x growth, Critter scale (hunters at the plan's)
#include "Herd.h"
#include "WildSound.h"
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::scene {

class SceneSound {
public:
    // Ids of the instances: grazers by ledger id, the rest in their own ranges.
    static constexpr std::uint64_t kHunter=1ull<<40, kCritter=2ull<<40;

    struct Out { std::vector<Cue> calls; Heard motion; };

    SceneSound() {
        for (auto n:bodyplan::niches) { living::Species s; s.niche=n; species_.push_back(s); }
    }
    const std::vector<living::Species>& species() const { return species_; }
    Footfalls footfalls;

    // One frame: what the herd does now against the last frame, heard from (lx, lz).
    Out update(Herd& herd,const std::vector<voice::Kit>& kits,float lx,float lz) {
        Out out;
        seen_.clear();
        auto& w=herd.world();
        std::set<std::uint64_t> heard;
        auto cue=[&](bodyplan::Niche n,const char* sound,float x,float z,float scale,std::uint64_t id) {
            const voice::Kit* kit=nullptr;
            for (const auto& k:kits) if (k.niche==n) kit=&k;
            if (!kit || kit->silent || !heard.insert(id).second) return;
            bool has=false;
            for (const auto& s:kit->sounds) has=has || s.name==sound;
            if (!has) return;
            Cue c;
            c.sound=std::string("genesis.")+bodyplan::name(n)+"."+sound;
            c.x=x; c.z=z; c.animal=id;
            c.pitch=float(voice::pitchPermille(kit->organ,voice::I(scale*1000.f+.5f)))*.001f;
            out.calls.push_back(std::move(c));
        };
        auto index=[](bodyplan::Niche n) { return std::uint16_t(int(n)); };
        std::unordered_map<std::uint64_t,float> alarm;
        std::set<std::uint64_t> grazers;
        w.each<Creature,Motion,Pose>([&](Entity,Creature& c,Motion& m,Pose& p) {
            if (c.away) return;
            const auto id=std::uint64_t(c.id);
            const float scale=c.scale*c.growth;
            add(id,index(bodyplan::Niche::grazer),m,p,scale);
            grazers.insert(id);
            alarm[id]=c.alarm;
            if (first_) return;
            const auto was=alarm_.find(id);
            if (c.alarm>0 && was!=alarm_.end() && was->second<=0) cue(bodyplan::Niche::grazer,"alarm",m.x,m.z,scale,id);
            if (!grazers_.count(id) && c.growth<.7f) cue(bodyplan::Niche::grazer,"call",m.x,m.z,scale,id);
        });
        std::map<std::uint64_t,Hunt> hunt;
        w.each<Hunter,Motion,Pose>([&](Entity,Hunter& k,Motion& m,Pose& p) {
            if (k.away) return;
            const auto id=kHunter+std::uint64_t(k.index);
            add(id,index(bodyplan::Niche::predator),m,p,1);
            hunt[id]=k.state;
            if (first_) return;
            const auto was=hunt_.find(id);
            if (k.state==Hunt::chase && was!=hunt_.end() && was->second!=Hunt::chase) cue(bodyplan::Niche::predator,"threat",m.x,m.z,1,id);
        });
        w.each<Critter,Motion,Pose>([&](Entity,Critter& c,Motion& m,Pose& p) {
            if (c.away) return;
            add(kCritter+std::uint64_t(int(c.niche))*(1ull<<32)+std::uint64_t(c.index),index(c.niche),m,p,c.scale);
        });
        alarm_=std::move(alarm); grazers_=std::move(grazers); hunt_=std::move(hunt);
        first_=false;
        out.motion=footfalls.update(seen_,species_,kits,lx,lz);
        return out;
    }

private:
    void add(std::uint64_t id,std::uint16_t species,const Motion& m,const Pose& p,float scale) {
        living::Instance in;
        in.id=id; in.species=species; in.lod=0;
        in.x=m.x; in.y=m.y; in.z=m.z; in.yaw=m.heading;
        in.speed=m.speed; in.phase=p.phase; in.scale=scale;
        seen_.push_back(in);
    }
    std::vector<living::Species> species_;
    std::vector<living::Instance> seen_;
    std::unordered_map<std::uint64_t,float> alarm_;
    std::set<std::uint64_t> grazers_;
    std::map<std::uint64_t,Hunt> hunt_;
    bool first_=true;
};

} // namespace aiverse::genesis::scene
