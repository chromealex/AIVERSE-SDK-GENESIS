#pragma once
// Which clip an animal plays, from what it is doing: renderer-free, one small state per
// animal, deterministic for the same inputs.
//
// Clips come from the bake (src/Gait.h with gaits/actions/poses, src/MorphMotion.h with
// manoeuvres, src/MorphEmotion.h); a Library holds their indices by name, so a body
// without some clip just never plays it.
//
//   ground  still: Idle, or Fear / Threat / Curious by mood;
//           moving: the gait of the ladder whose speed is nearest, switching with 10 %
//           hysteresis around the midpoint of two neighbours, through the baked transition
//           clip (WalkToTrot ...) when there is one, else a 0.25 s cross-fade. The gait
//           plays at speed / gait speed (0.5..2x). A supplied trackSpeed uses the
//           actual unscaled ground speed instead, without a lower cadence limit.
//           Over broken ground (Input::action, from living::Instance::motion): Jump timed to
//           the leap's own phases, Climb at the climbing speed, Dig while the animal digs.
//   water   swimmers: Swim, SwimFast above 1.5x cruise, SwimLeft/SwimRight turning faster
//           than 0.6 rad/s, Jet bursts for tentacled bodies; walkers in water: Paddle.
//   air     Flap; BankLeft/BankRight turning; Dive sinking faster than 1 m/s; Hover
//           below 0.3x cruise; Soar level at cruise or faster for a body that soars.
//
// Moods from living::Act (src/Living.h): flee -> Fear, alert (watching the player) and
// curious -> Curious, display, defend, charge, stalk, attack, guard -> Threat; calm,
// follow, stay -> calm. A mood plays only while the animal stands.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::animate {

enum class Medium : std::uint8_t { ground, water, air };
enum class Mood : std::uint8_t { calm, fear, threat, curious };
// In the order of traverse::Motion (src/Traverse.h).
enum class Action : std::uint8_t { none, jump, climb, dig };

// Clip indices by role, -1 when the body has none.
struct Library {
    struct Gait { int clip=-1; float speed=0, duration=1; std::string name; };
    std::vector<Gait> gaits;                  // ascending speed, Walk first
    struct Link { int from=-1, to=-1, clip=-1; float duration=1; };
    std::vector<Link> links;                  // transition clips between gait rungs (indices into gaits)
    int idle=-1, fear=-1, threat=-1, curious=-1;
    int jump=-1, climb=-1, dig=-1, paddle=-1;
    int swim=-1, swimFast=-1, swimLeft=-1, swimRight=-1, jet=-1, slither=-1;
    int flap=-1, soar=-1, hover=-1, dive=-1, bankLeft=-1, bankRight=-1;
    int glide=-1, glideLeft=-1, glideRight=-1;
    std::vector<float> durations;             // every clip's length (s), by clip index
    float cruise=1;                           // everyday speed (m/s) for the water and air rules
    float takeOff=0, touchDown=0;             // when the feet leave and meet the ground in Jump (s)
    float climbSpeed=0;                       // speed of the Climb clip (m/s), 0: unknown, plays at rate 1

    // Phases of Jump and the speed of Climb, from the planet's gravity (g) and the baked body's hip
    // height (m) and walking speed (m/s): the formulas of the gait solver (docs/gait.md, Actions).
    void setActions(float gravityG,float hip,float walk) {
        gravityG=std::max(gravityG,.02f);
        climbSpeed=walk*std::sqrt(std::clamp(.05f/(gravityG*gravityG),.005f,.25f)/.25f);
        if (jump<0) return;
        const float whole=duration(jump), g=9.81f*gravityG;
        const float air=std::min(2*std::sqrt(2*std::min(.5f/gravityG,1.5f*std::max(hip,.01f))/g),.9f*whole);
        // Crouch 3p, push p, flight, landing 2p, recovery 3p, with floors on the short ones: find p.
        float lo=0, hi=whole;
        for (int i=0;i<24;++i) {
            const float p=.5f*(lo+hi);
            (p+air+2*std::max(3*p,.15f)+std::max(2*p,.1f)<whole ? lo : hi)=p;
        }
        takeOff=std::min(std::max(3*lo,.15f)+lo,whole-air);
        touchDown=takeOff+air;
    }

    float duration(int clip) const {
        return clip>=0 && std::size_t(clip)<durations.size() ? std::max(durations[std::size_t(clip)],1e-3f) : 1.f;
    }
    // Build from clip names and durations (GLB order) plus the gait speeds of the bake.
    // `gaitSpeeds`: (name, m/s) of the ladder, Walk first; names absent from `names` are skipped.
    static Library from(const std::vector<std::string>& names,const std::vector<float>& durations,
                        const std::vector<std::pair<std::string,float>>& gaitSpeeds,float cruise) {
        Library L;
        L.durations=durations;
        L.cruise=std::max(cruise,.05f);
        auto find=[&](const std::string& n) {
            for (std::size_t i=0;i<names.size();++i) if (names[i]==n) return int(i);
            return -1;
        };
        for (const auto& [n,v] : gaitSpeeds) {
            const int c=find(n);
            if (c>=0) L.gaits.push_back({c,v,L.duration(c),n});
        }
        std::sort(L.gaits.begin(),L.gaits.end(),[](const Gait& a,const Gait& b) { return a.speed<b.speed; });
        for (std::size_t a=0;a<L.gaits.size();++a)
            for (std::size_t b=0;b<L.gaits.size();++b) {
                if (a==b) continue;
                const int c=find(L.gaits[a].name+"To"+L.gaits[b].name);
                if (c>=0) L.links.push_back({int(a),int(b),c,L.duration(c)});
            }
        L.idle=find("Idle"); L.fear=find("Fear"); L.threat=find("Threat"); L.curious=find("Curious");
        L.jump=find("Jump"); L.climb=find("Climb"); L.dig=find("Dig"); L.paddle=find("Paddle");
        L.swim=find("Swim"); L.swimFast=find("SwimFast"); L.swimLeft=find("SwimLeft"); L.swimRight=find("SwimRight");
        L.jet=find("Jet"); L.slither=find("Slither");
        L.flap=find("Flap"); L.soar=find("Soar"); L.hover=find("Hover"); L.dive=find("Dive");
        L.bankLeft=find("BankLeft"); L.bankRight=find("BankRight");
        if (L.jump>=0) { L.takeOff=.3f*L.duration(L.jump); L.touchDown=.65f*L.duration(L.jump); }   // until setActions()
        L.glide=find("Glide"); L.glideLeft=find("GlideLeft"); L.glideRight=find("GlideRight");
        return L;
    }
};

// What the animal does this frame.
struct Input {
    float dt=0;          // seconds since the last update
    float speed=0;       // m/s over the ground (or through water and air)
    float turn=0;        // yaw rate, rad/s, positive to the animal's left
    float climb=0;       // vertical speed, m/s (negative sinks)
    Medium medium=Medium::ground;
    Mood mood=Mood::calm;
    float cruise=0;      // > 0: this animal's everyday speed instead of Library::cruise
    float trackSpeed=-1; // optional metres/s in the unscaled rig for plant speed matching
    Action action=Action::none;
    float actionT=0;     // jump: 0..1 crouch and push, 1..2 in the air, 2..3 landing
};

// What to sample: clip A at timeA, cross-faded into clip B with weight `mix` (1 = only A).
struct Sample {
    int clipA=-1, clipB=-1;
    float timeA=0, timeB=0, mix=1;
    bool loopA=true, loopB=true;
};

// Per-animal state. Default-constructed for a new animal.
struct State {
    int gait=-1;          // rung of the ladder while moving on the ground
    int clip=-1;          // clip playing now
    float time=0;         // its time (s)
    bool once=false;      // a transition clip: plays to its end, then the next gait
    int next=-1;          // the rung that follows the transition
    int fadeClip=-1;      // the clip being faded out
    float fadeTime=0, fade=0;   // its time and the remaining fade (s)
};

constexpr float kFade=.25f;

// Mood of a living::Act index (calm, alert, flee, curious, follow, stay, guard, stalk,
// attack, dead, display, defend, charge).
inline Mood moodOf(int act) {
    switch (act) {
        case 2: return Mood::fear;
        case 1: case 3: return Mood::curious;
        case 6: case 7: case 8: case 10: case 11: case 12: return Mood::threat;
        default: return Mood::calm;
    }
}

namespace detail {
inline void play(State& s,int clip,bool once=false) {
    if (clip==s.clip) return;
    if (s.clip>=0) { s.fadeClip=s.clip; s.fadeTime=s.time; s.fade=once ? 0.f : kFade; }
    s.clip=clip;
    s.time=0;
    s.once=once;
}
}  // namespace detail

// Advance one animal and return what to sample.
inline Sample update(const Library& L,State& s,const Input& in) {
    const float dt=std::max(in.dt,0.f);
    float rate=1;
    int want=-1;
    float at=-1;         // clip time set by the action instead of the clock
    const float cruise=in.cruise>0 ? in.cruise : L.cruise;
    const float still=.15f*cruise;
    const int act=in.medium!=Medium::ground ? -1 : in.action==Action::jump ? L.jump :
                  in.action==Action::climb ? L.climb : in.action==Action::dig ? L.dig : -1;
    if (act>=0) {
        want=act;
        s.gait=-1;
        s.once=false;
        if (in.action==Action::jump) {
            const float t=std::clamp(in.actionT,0.f,3.f), end=L.duration(act);
            at=t<1 ? t*L.takeOff : t<2 ? L.takeOff+(t-1)*(L.touchDown-L.takeOff) : L.touchDown+(t-2)*(end-L.touchDown);
            at=std::min(at,.9999f*end);
        } else if (in.action==Action::climb && L.climbSpeed>0)
            rate=std::min((in.trackSpeed>=0 ? in.trackSpeed : in.speed)/L.climbSpeed,3.f);
    } else if (in.medium==Medium::ground) {
        if (in.speed<still || L.gaits.empty()) {
            s.gait=-1;
            s.once=false;
            const int mood=in.mood==Mood::fear ? L.fear : in.mood==Mood::threat ? L.threat :
                           in.mood==Mood::curious ? L.curious : -1;
            want=mood>=0 ? mood : L.idle;
        } else {
            // Rung by speed with hysteresis around the midpoints between neighbours.
            const int n=int(L.gaits.size());
            auto clockRate=[&](float speed) {
                const float v=std::max(speed,1e-3f);
                return in.trackSpeed>=0 ? std::min(in.trackSpeed/v,2.f) : std::clamp(in.speed/v,.5f,2.f);
            };
            int g=s.gait<0 ? 0 : s.gait;
            if (s.gait<0) {
                while (g+1<n && in.speed>.5f*(L.gaits[std::size_t(g)].speed+L.gaits[std::size_t(g+1)].speed)) ++g;
            } else {
                while (g+1<n && in.speed>1.1f*.5f*(L.gaits[std::size_t(g)].speed+L.gaits[std::size_t(g+1)].speed)) ++g;
                while (g>0 && in.speed<.9f*.5f*(L.gaits[std::size_t(g-1)].speed+L.gaits[std::size_t(g)].speed)) --g;
            }
            if (s.once) {
                // Finish the transition, then the gait it leads to, carrying the overflow.
                const float t=s.time+dt, dur=L.duration(s.clip);
                if (t<dur) {
                    s.time=t;
                    Sample out;
                    out.clipA=s.clip; out.timeA=s.time; out.loopA=false;
                    return out;
                }
                s.gait=s.next;
                s.once=false;
                s.fadeClip=-1; s.fade=0;
                s.clip=L.gaits[std::size_t(s.next)].clip;
                s.time=std::fmod(t-dur,L.duration(s.clip));
                Sample out;
                out.clipA=s.clip; out.timeA=s.time;
                return out;
            }
            if (s.gait<0) s.gait=g;
            const auto& G0=L.gaits[std::size_t(s.gait)];
            rate=clockRate(G0.speed);
            if (g!=s.gait) {
                // One rung at a time. With a baked transition clip, wait for the current gait's
                // cycle to end (the transition starts on its first key), else cross-fade now.
                const int to=g>s.gait ? s.gait+1 : s.gait-1;
                const Library::Link* link=nullptr;
                for (const auto& l : L.links) if (l.from==s.gait && l.to==to) link=&l;
                if (link && s.clip==G0.clip) {
                    const float t=s.time+dt*rate, dur=L.duration(s.clip);
                    if (t>=dur) {
                        s.fadeClip=-1; s.fade=0;
                        s.clip=link->clip; s.once=true; s.next=to;
                        s.time=std::min((t-dur)/rate,link->duration);
                        Sample out;
                        out.clipA=s.clip; out.timeA=s.time; out.loopA=false;
                        return out;
                    }
                } else {
                    s.gait=to;
                }
            }
            const auto& G=L.gaits[std::size_t(s.gait)];
            want=G.clip;
            rate=clockRate(G.speed);
        }
    } else if (in.medium==Medium::water) {
        const float turnFast=.6f;
        if (L.swim<0 && L.slither<0 && L.paddle>=0) want=L.paddle;
        else if (in.turn>turnFast && L.swimLeft>=0) want=L.swimLeft;
        else if (in.turn<-turnFast && L.swimRight>=0) want=L.swimRight;
        else if (in.speed>1.5f*cruise && L.jet>=0) want=L.jet;
        else if (in.speed>1.5f*cruise && L.swimFast>=0) want=L.swimFast;
        else want=L.swim>=0 ? L.swim : L.slither;
        if (want<0) want=L.idle;
    } else {
        const float turnFast=.5f;
        const bool wings=L.flap>=0;
        if (wings) {
            if (in.climb<-1.f && L.dive>=0) want=L.dive;
            else if (in.turn>turnFast && L.bankLeft>=0) want=L.bankLeft;
            else if (in.turn<-turnFast && L.bankRight>=0) want=L.bankRight;
            else if (in.speed<.3f*cruise && L.hover>=0) want=L.hover;
            else if (in.speed>=cruise && std::abs(in.climb)<.2f && L.soar>=0) want=L.soar;
            else want=L.flap;
        } else {
            if (in.turn>turnFast && L.glideLeft>=0) want=L.glideLeft;
            else if (in.turn<-turnFast && L.glideRight>=0) want=L.glideRight;
            else want=L.glide;
        }
        if (want<0) want=L.idle;
    }
    if (want!=s.clip) detail::play(s,want);
    s.time=at>=0 ? at : std::fmod(s.time+dt*rate,L.duration(s.clip));
    Sample out;
    out.loopA=at<0;
    out.clipA=s.clip;
    out.timeA=s.time;
    if (s.fade>0 && s.fadeClip>=0) {
        s.fade=std::max(s.fade-dt,0.f);
        s.fadeTime=std::fmod(s.fadeTime+dt,L.duration(s.fadeClip));
        out.clipB=s.fadeClip;
        out.timeB=s.fadeTime;
        out.mix=1-s.fade/kFade;
    }
    return out;
}

}  // namespace aiverse::genesis::animate
