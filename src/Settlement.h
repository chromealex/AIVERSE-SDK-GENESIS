#pragma once
// GENESIS settlements: the planet's people (Sapience.h) living on the map in game time.
//
// Sapience.h says whether a species became a people and what its culture is (tools, fire,
// shelter, band size, attitude to strangers). This header lets those people live: villages
// that are founded, feed on the land, grow, learn, build, burn and move, next to the player.
//
//   food       a village feeds on the ecology cells around it (Ecology.h): wild plants and
//              grazers (it hunts them down: the grazers of the cells drop), then fields once it
//              farms (forest is cleared for them) and pens once it herds. Drought thins the
//              harvest, a cold snap kills the people of a village without fire.
//   people     grow logistically to what the food carries (about 40 % a game year at best),
//              starve back when it fails; a full village sends a party to found a daughter
//              village (Config::maxVillages at most)
//   knowledge  grows with the square root of the people; eras unlock in order: foragers ->
//              fire keepers (land, air that burns, fuel) -> villagers (settled huts, needs a
//              productive land) -> farmers (fields, granary) -> herders (pens; the planet has
//              grazers to keep)
//   building   huts on growing rings around the hearth (one per family of about eight, of the
//              people's own shelter, size and material), fields on a ring outside, a granary, a
//              pen, a totem of the village's totem animal, a palisade once it feels threatened
//   fire       hearths can start a wildfire in a dry wind; farmers burn a clearing for each new
//              field (and the fire may run); fire reaching a village burns its huts
//   water      a flood that reaches a village moves it to higher ground
//   player     every village keeps a trust towards the player: gifts and planting raise it,
//              killing its totem animal or burning near it lowers it; a hostile village attacks a
//              player who comes close (Event::attack with a damage, the game applies it)
//   folk       individual villagers for a renderer: a pure function of the village and the time
//              (who forages, crafts, builds or sits at the fire, asleep at night)
//
// Trade, tools, workshops and war between villages are in Culture.h (fed back here through
// Context::imports and village()).
//
// Model limitations, explicit on purpose: one people per planet, no individual genomes; numbers
// are a game density, not demography.
//
// Integer arithmetic with a seeded hash, so every village is the same in both numeric modes.
#include "Valid.h"
#include "BodyPlan.h"
#include "Biome.h"
#include "DetMath.h"
#include "Ecology.h"
#include "Sapience.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace aiverse::genesis::settlement {
using I=std::int64_t;
using bodyplan::Niche;
namespace dmath=aiverse::genesis::dmath;

enum class Era : std::uint8_t { forager, fireKeeper, villager, farmer, herder };
inline const char* name(Era e) {
    static const char* n[]={"forager","fireKeeper","villager","farmer","herder"};
    return n[int(e)];
}
enum class Build : std::uint8_t { hut, hearth, field, granary, pen, totem, palisade };
inline const char* name(Build b) {
    static const char* n[]={"hut","hearth","field","granary","pen","totem","palisade"};
    return n[int(b)];
}
enum class Doing : std::uint8_t { sleep, forage, craft, build, social, tend, flee, attack };
inline const char* name(Doing d) {
    static const char* n[]={"sleep","forage","craft","build","social","tend","flee","attack"};
    return n[int(d)];
}

struct Structure {
    Build kind=Build::hut;
    I xMm=0, zMm=0, yawMilliRad=0;   // world position
    I widthMm=0, heightMm=0;
    I builtMs=0;
    bool burnt=false;
};

struct Village {
    int id=0, parent=-1;
    I xMm=0, zMm=0;
    I peopleMilli=0;                  // people x 1000
    I knowledge=0;
    Era era=Era::forager;
    I trust=0;                        // towards the player, -1000..1000
    I foodPermille=1000;              // last step's harvest over the need
    I foundedMs=0, movedMs=-1;
    bool abandoned=false, threatened=false;
    std::vector<Structure> built;
    I people() const { return peopleMilli/1000; }
    int count(Build b) const { int n=0; for (const auto& s:built) n+=s.kind==b && !s.burnt; return n; }
};

struct Villager {
    std::uint64_t id=0;
    int village=0;
    float x=0, z=0, yaw=0;
    Doing doing=Doing::social;
    bool child=false;
};

enum class EventKind : std::uint8_t { founded, grew, era, built, famine, moved, burnt, fireStarted, festival, hostile, friendly, attack, abandoned };
inline const char* name(EventKind k) {
    static const char* n[]={"founded","grew","era","built","famine","moved","burnt","fireStarted","festival","hostile","friendly","attack","abandoned"};
    return n[int(k)];
}
struct Event {
    EventKind kind=EventKind::grew;
    int village=0;
    I xMm=0, zMm=0;
    I value=0;                        // people, era, structure kind, damage... (by kind)
};

struct Config {
    I yearMs=3600000;                 // a game year (living::Config::yearS)
    I stepsPerYear=100;
    I startPeople=24;
    int maxVillages=6;
    I splitPeople=140;                // a village this big sends out a daughter
    I cellMm=128000;                  // the ecology cell (living::Config::ecoCellM)
    I peoplePerCell=10;               // wild food one ecology cell carries at the balance (Earth productivity)
    I attackMm=25000;                 // a hostile village attacks a player closer than this
};

// What a village step needs from the world (Realm.h fills it from living::World, Weather.h, Wildfire.h).
struct Context {
    std::function<I(I,I)> heightMm;                         // ground
    I waterMm=0;                                            // sea plus flood
    std::function<ecology::Cell(I,I)> cell;                 // the ecology cell at a point
    std::function<void(I,I,char,I)> cull;                   // take a share (permille) of one cell's level
    std::function<bool(I,I)> ignite;                        // put fire to a point (true: it took)
    std::function<bool(I,I,I)> burning;                     // fire within a radius of a point
    I dryness=0, drought=0, windMmS=0, temperatureMilliC=15000;
    bool eruption=false;
    I dayPermille=500;                                      // 0 midnight, 500 noon
    int month=0;
    bool grazersKept=false;                                 // the planet has grazers that can be kept (Husbandry.h)
    std::function<I(const Village&)> imports;               // food from outside this step, people x 1000 (Culture.h: trade, tools, tribute; may be negative)
};

// ---------------------------------------------------------------- the people

// A people without a history run: the most promising niche plan of the world, aged to a stage
// (the culture of Sapience.h `culture`, as if `stage` epochs-steps had passed).
inline sapience::Mind awaken(const std::array<bodyplan::Plan,5>& plans,const bodyplan::Environment& e,std::uint64_t seed,
                             sapience::Minds minds=sapience::Minds::automatic,sapience::Stage stage=sapience::Stage::fireKeeper,
                             I threshold=350) {
    sapience::Mind m;
    if (minds==sapience::Minds::never) { m.reason="minds are off"; return m; }
    sapience::Potential best;
    for (auto n:bodyplan::niches) {
        const auto& p=plans[std::size_t(n)];
        if (!p.viable) continue;
        const auto k=sapience::potential(p,e,int(n));
        if (k.total>best.total) best=k;
    }
    if (best.total<=0) { m.reason="no species has hands and a brain"; return m; }
    if (minds!=sapience::Minds::always && best.total<threshold) { m.reason="potential below threshold"; m.potential=best; return m; }
    m.present=true;
    m.potential=best;
    m.hands=best.hands;
    m.ancestor=plans[std::size_t(best.niche)];
    m.body=sapience::body(m.ancestor,e,m.hands,m.upright);
    m.heightMm=sapience::height(m.body,m.upright);
    // culture() counts age in steps of epochs/32: with 32 epochs one step is one epoch.
    static constexpr int ages[]={0,0,2,4,7};
    m.age=ages[std::clamp(int(stage),0,4)];
    m.awakened=0;
    sapience::culture(m,e,seed,32);
    return m;
}

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x+=0x9e3779b97f4a7c15ULL; x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL; x=(x^(x>>27))*0x94d049bb133111ebULL; return x^(x>>31);
}
inline I below(std::uint64_t h,I n) { return n<=0 ? 0 : I(h%std::uint64_t(n)); }
inline I isqrt(I v) { return bodyplan::isqrt(std::max<I>(v,0)); }
// Integer rotation by an angle in milliradians (Biome.h trigonometry in tenths of a degree).
inline void polar(I radiusMm,I milliRad,I& x,I& z) {
    const I tenths=milliRad*1800/3142;
    x=radiusMm*biome::cosT(tenths)/biome::unit;
    z=radiusMm*biome::sinT(tenths)/biome::unit;
}
} // namespace detail

class Settlements {
public:
    Settlements()=default;
    Settlements(const sapience::Mind& mind,const bodyplan::Environment& env,const Config& cfg,std::uint64_t seed)
        : mind_(mind), env_(env), cfg_(cfg), seed_(seed) {
        cfg_.stepsPerYear=std::clamp<I>(cfg_.stepsPerYear,4,10000);
        cfg_.yearMs=std::max<I>(cfg_.yearMs,1000);
        const auto f=bodyplan::factors(env_);
        productivity_=f.productivity;
        land_=mind_.body.niche!=Niche::swimmer;
        burns_=land_ && f.oxygen>=750 && f.productivity>=150 && mind_.hands!=sapience::Hands::beak;
        settles_=f.productivity>=350;
        // The village's totem: the biggest animal of its world that is not its own kind.
        totem_=mind_.ancestor.niche==Niche::grazer ? Niche::predator : Niche::grazer;
        festivalMonth_=int(detail::below(detail::mix(seed_^0x46455354ULL),12));
    }

    bool present() const { return mind_.present; }
    const sapience::Mind& mind() const { return mind_; }
    const Config& config() const { return cfg_; }
    const std::vector<Village>& villages() const { return villages_; }
    // One village to change from outside (Culture.h: knowledge spread by trade, losses in a raid,
    // huts burnt by raiders); nullptr when there is none.
    Village* village(int id) { return id>=0 && id<int(villages_.size()) ? &villages_[std::size_t(id)] : nullptr; }
    Niche totem() const { return totem_; }
    int festivalMonth() const { return festivalMonth_; }
    bool land() const { return land_; }
    std::vector<Event> takeEvents() { std::vector<Event> e; e.swap(events_); return e; }

    // Found the first village at the best spot near a point (within `searchMm`).
    int found(const Context& c,I xMm,I zMm,I searchMm,I ms) {
        if (!mind_.present) return -1;
        I bx=xMm, bz=zMm;
        if (!site(c,xMm,zMm,searchMm,bx,bz)) return -1;
        return add(c,bx,bz,-1,cfg_.startPeople*1000,ms);
    }

    // Advance to a game time.
    void advance(I ms,const Context& c) {
        const I stepMs=cfg_.yearMs/cfg_.stepsPerYear;
        while (stepAt_+stepMs<=ms) { stepAt_+=stepMs; step(c,stepAt_); }
    }

    // The player did something at a point: the villages around react (Realm.h).
    enum class Deed : std::uint8_t { gift, plant, burn, killTotem, kill, tame };
    void deed(Deed d,I xMm,I zMm) {
        for (auto& v:villages_) {
            if (v.abandoned) continue;
            const I dx=v.xMm-xMm, dz=v.zMm-zMm;
            const I reach=d==Deed::gift ? 20000 : territoryMm();
            if (dx*dx+dz*dz>reach*reach) continue;
            static constexpr I effect[]={150,60,-400,-250,-15,40};
            const I before=v.trust;
            v.trust=std::clamp<I>(v.trust+effect[int(d)],-1000,1000);
            if (before>-400 && v.trust<=-400) events_.push_back({EventKind::hostile,v.id,v.xMm,v.zMm,v.trust});
            if (before<400 && v.trust>=400) events_.push_back({EventKind::friendly,v.id,v.xMm,v.zMm,v.trust});
        }
    }
    // Hostile villages attack a player closer than Config::attackMm: the damage this step.
    I threat(I xMm,I zMm,I ms) {
        I dmg=0;
        for (auto& v:villages_) {
            if (v.abandoned || v.trust>-400) continue;
            const I dx=v.xMm-xMm, dz=v.zMm-zMm;
            if (dx*dx+dz*dz>cfg_.attackMm*cfg_.attackMm) continue;
            if (ms-lastAttack_<1500) continue;
            lastAttack_=ms;
            const I d=20+std::min<I>(v.people(),200)/4;
            dmg+=d;
            events_.push_back({EventKind::attack,v.id,v.xMm,v.zMm,d});
        }
        return dmg;
    }
    I territoryMm() const { return std::clamp<I>(mind_.culture.territoryM*1000/4,60000,400000); }

    // Villagers of a village now (at most `max`), for a renderer and for the player's encounters.
    void folk(int villageId,I ms,I dayPermille,int max,std::vector<Villager>& out) const {
        const auto& v=villages_.at(std::size_t(villageId));
        if (v.abandoned) return;
        const auto& cu=mind_.culture;
        const bool night=cu.diurnal ? (dayPermille<250 || dayPermille>800) : (dayPermille>300 && dayPermille<700);
        const int n=int(std::min<I>(v.people(),max));
        const float t=float(ms%3600000)*.001f;
        const I hutR=hutRing(0);
        for (int i=0;i<n;++i) {
            const auto h=detail::mix(seed_^std::uint64_t(v.id)*0x9e37ULL^std::uint64_t(i)*0x51ed27ULL);
            Villager f;
            f.id=(std::uint64_t(v.id)<<32)|std::uint64_t(i);
            f.village=v.id;
            f.child=detail::below(h,1000)<300;
            // Who does what: the culture's shares of the waking day, reshuffled every game minute.
            const auto hh=detail::mix(h^std::uint64_t(ms/60000));
            const I r=detail::below(hh,1000);
            Doing d=r<cu.forage ? Doing::forage : r<cu.forage+cu.craft ? Doing::craft : r<cu.forage+cu.craft+cu.build ? Doing::build : Doing::social;
            if (d==Doing::forage && v.era>=Era::farmer && detail::below(hh>>20,2)==0) d=Doing::tend;
            if (night) d=Doing::sleep;
            if (v.trust<=-400 && !f.child && detail::below(h>>8,3)==0) d=Doing::attack;
            float ox=0, oz=0;
            const float phase=float(detail::below(h>>16,6283))*.001f;
            const float hutRm=float(hutR)*.001f;
            switch (d) {
                case Doing::sleep: {      // at the hut of the family
                    const auto* s=nth(v,Build::hut,i/8);
                    if (s) { ox=float(s->xMm-v.xMm)*.001f; oz=float(s->zMm-v.zMm)*.001f; }
                    break;
                }
                case Doing::forage: {     // out and back along a loop into the territory
                    const float R=float(territoryMm())*.001f*.35f;
                    const float a=phase+t*.01f;
                    const float s=.5f+.5f*dmath::sin(t*.05f+phase*3.f);
                    ox=dmath::cos(a)*(hutRm+R*s); oz=dmath::sin(a)*(hutRm+R*s);
                    break;
                }
                case Doing::tend: {       // at a field
                    const auto* s=nth(v,Build::field,i);
                    if (s) { ox=float(s->xMm-v.xMm)*.001f+dmath::sin(t*.2f+phase)*4.f; oz=float(s->zMm-v.zMm)*.001f+dmath::cos(t*.17f+phase)*4.f; }
                    break;
                }
                case Doing::craft:        // by the fire, sitting
                    ox=dmath::cos(phase)*2.2f; oz=dmath::sin(phase)*2.2f; break;
                case Doing::build: {      // at the newest structure
                    const Structure* s=v.built.empty() ? nullptr : &v.built.back();
                    if (s) { ox=float(s->xMm-v.xMm)*.001f+dmath::cos(phase)*1.5f; oz=float(s->zMm-v.zMm)*.001f+dmath::sin(phase)*1.5f; }
                    break;
                }
                case Doing::social: default: {   // walking between the huts
                    const float a=phase+t*.04f;
                    ox=dmath::cos(a)*hutRm*.6f; oz=dmath::sin(a)*hutRm*.6f;
                    break;
                }
            }
            f.doing=d;
            f.x=float(v.xMm)*.001f+ox; f.z=float(v.zMm)*.001f+oz;
            f.yaw=dmath::atan2(-ox,-oz);
            out.push_back(f);
        }
    }

    std::uint64_t digest() const {
        std::uint64_t h=0x5e77u^seed_;
        auto u=[&](std::uint64_t x) { h=detail::mix(h^x)+0x9e3779b97f4a7c15ULL; };
        u(std::uint64_t(stepAt_));
        for (const auto& v:villages_) {
            for (I x:{I(v.id),v.xMm,v.zMm,v.peopleMilli,v.knowledge,I(v.era),v.trust,v.foodPermille,I(v.abandoned)}) u(std::uint64_t(x));
            for (const auto& s:v.built) for (I x:{I(s.kind),s.xMm,s.zMm,s.builtMs,I(s.burnt)}) u(std::uint64_t(x));
        }
        return h;
    }

    std::string describe() const {
        std::string out;
        char line[256];
        for (const auto& v:villages_) {
            std::snprintf(line,sizeof line,"village %d%s at %lld,%lld people=%lld era=%s knowledge=%lld trust=%lld food=%lld huts=%d fields=%d%s\n",
                v.id,v.abandoned ? " (abandoned)" : "",(long long)(v.xMm/1000),(long long)(v.zMm/1000),(long long)v.people(),name(v.era),
                (long long)v.knowledge,(long long)v.trust,(long long)v.foodPermille,v.count(Build::hut),v.count(Build::field),
                v.threatened ? " palisade" : "");
            out+=line;
        }
        return out;
    }

    // Snapshot fields (src/Snapshot.h): the villages and the clocks; mind, environment, config and
    // seed come from the constructor.
    template<class A> void io(A& a) {
        a("productivity",productivity_); a("land",land_); a("burns",burns_); a("settles",settles_); a("totem",totem_); a("festivalMonth",festivalMonth_); a("lastFestivalMonth",lastFestivalMonth_); a("stepAt",stepAt_); a("lastAttack",lastAttack_);
        a.list("villages",villages_,[](A& a,Village& v) {
            a("id",v.id); a("parent",v.parent); a("xMm",v.xMm); a("zMm",v.zMm); a("peopleMilli",v.peopleMilli); a("knowledge",v.knowledge); a("era",v.era); a("trust",v.trust); a("foodPermille",v.foodPermille);
            a("foundedMs",v.foundedMs); a("movedMs",v.movedMs); a("abandoned",v.abandoned); a("threatened",v.threatened);
            a.list("built",v.built,[](A& a,Structure& b) { a("kind",b.kind); a("xMm",b.xMm); a("zMm",b.zMm); a("yawMilliRad",b.yawMilliRad); a("widthMm",b.widthMm); a("heightMm",b.heightMm); a("builtMs",b.builtMs); a("burnt",b.burnt); });
        });
        a.list("events",events_,[](A& a,Event& e) { a("kind",e.kind); a("village",e.village); a("xMm",e.xMm); a("zMm",e.zMm); a("value",e.value); });
    }

    // Whether read state can be used (Valid.h); ms: the people's clock advance() is called with.
    bool valid(I ms) const {
        namespace v=aiverse::genesis::valid;
        if (!v::known(totem_,int(Niche::swimmer)+1) || festivalMonth_<0 || festivalMonth_>=12 || !v::whole(productivity_)) return false;
        if (!v::whole(stepAt_,v::kMs) || !v::whole(lastAttack_,v::kMs) || (mind_.present && ms-stepAt_>v::kBehindMs)) return false;
        for (std::size_t i=0;i<villages_.size();++i) {
            const auto& w=villages_[i];
            if (w.id!=int(i) || !v::indexOrNone(w.parent,i) || !v::place(w.xMm,w.zMm) || !v::known(w.era,int(Era::herder)+1)) return false;
            // A village of a hundred thousand is far beyond what the land feeds.
            if (w.peopleMilli<0 || w.peopleMilli>100000000 || w.knowledge<0 || w.knowledge>v::kCount || !v::whole(w.trust,1000)) return false;
            if (!v::whole(w.foodPermille) || !v::whole(w.foundedMs,v::kMs) || !v::whole(w.movedMs,v::kMs)) return false;
            for (const auto& s:w.built)
                if (!v::known(s.kind,int(Build::palisade)+1) || !v::place(s.xMm,s.zMm) || !v::whole(s.yawMilliRad) || !v::whole(s.widthMm,v::kFarMm) ||
                    !v::whole(s.heightMm,v::kFarMm) || !v::whole(s.builtMs,v::kMs)) return false;
        }
        for (const auto& e:events_)
            if (!v::known(e.kind,int(EventKind::abandoned)+1) || !v::index(e.village,villages_.size()) || !v::place(e.xMm,e.zMm) || !v::whole(e.value)) return false;
        return true;
    }

private:
    I hutRing(int k) const {
        const I w=std::max<I>(mind_.culture.shelterWidthMm,1500);
        const int ring=k/8;
        return w*(2+ring*2)+w/2;
    }
    const Structure* nth(const Village& v,Build b,int i) const {
        int n=0, total=v.count(b);
        if (total==0) return nullptr;
        i%=total;
        for (const auto& s:v.built) if (s.kind==b && !s.burnt) { if (n==i) return &s; ++n; }
        return nullptr;
    }

    // A good spot: dry land a little above the water (or water for a sea people), gentle slope,
    // searched on a seeded spiral; false when nothing fits.
    bool site(const Context& c,I x0,I z0,I searchMm,I& bx,I& bz) const {
        I best=-1;
        for (int k=0;k<96;++k) {
            const I r=searchMm*k/96;
            const I a=I(k)*2400;              // golden-angle-ish spiral, milliradians
            I x,z; detail::polar(r,a,x,z); x+=x0; z+=z0;
            const I y=c.heightMm(x,z);
            const bool wet=y<c.waterMm;
            if (land_==wet) continue;
            if (land_ && y<c.waterMm+2500) continue;    // floods
            const I s=std::abs(c.heightMm(x+8000,z)-c.heightMm(x-8000,z))+std::abs(c.heightMm(x,z+8000)-c.heightMm(x,z-8000));
            if (s>8000) continue;                       // steeper than about 1:4
            // Prefer flat ground near the water, not too high.
            const I nearWater=land_ ? std::max<I>(y-c.waterMm,0)/50 : 0;
            const I score=100000-s*4-nearWater-r/200;
            bool tooClose=false;
            for (const auto& v:villages_) if (!v.abandoned) {
                const I dx=v.xMm-x, dz=v.zMm-z;
                if (dx*dx+dz*dz<(territoryMm()*3/4)*(territoryMm()*3/4)) tooClose=true;
            }
            if (tooClose) continue;
            if (score>best) { best=score; bx=x; bz=z; }
        }
        return best>=0;
    }

    int add(const Context& c,I x,I z,int parent,I peopleMilli,I ms) {
        Village v;
        v.id=int(villages_.size());
        v.parent=parent;
        v.xMm=x; v.zMm=z;
        v.peopleMilli=peopleMilli;
        v.foundedMs=ms;
        const auto& cu=mind_.culture;
        v.era=cu.stage>=sapience::Stage::settler && settles_ ? Era::villager : cu.fire ? Era::fireKeeper : Era::forager;
        v.knowledge=threshold(v.era);
        // First impressions: curious people start a little warm, fearful or aggressive ones cold.
        v.trust=std::clamp<I>((cu.curiosity-cu.fear)/4-cu.aggression/5,-300,300);
        if (parent>=0) v.trust=villages_[std::size_t(parent)].trust/2;
        villages_.push_back(v);
        auto& w=villages_.back();
        events_.push_back({EventKind::founded,w.id,x,z,w.people()});
        if (w.era>=Era::fireKeeper && burns_) put(c,w,Build::hearth,ms);
        put(c,w,Build::totem,ms);
        while (w.count(Build::hut)<huts(w)) put(c,w,Build::hut,ms);
        return w.id;
    }

    static I threshold(Era e) { static constexpr I t[]={0,2000,5000,9000,14000}; return t[int(e)]; }
    int huts(const Village& v) const {
        const I fam=8;
        const int n=int((v.people()+fam-1)/fam);
        return v.era>=Era::villager ? n : std::max(1,n*2/3);   // foragers share windbreaks
    }
    int fields(const Village& v) const { return v.era>=Era::farmer ? int(v.people()/12)+1 : 0; }

    void put(const Context& c,Village& v,Build b,I ms) {
        Structure s;
        s.kind=b; s.builtMs=ms;
        const auto& cu=mind_.culture;
        const auto h=detail::mix(seed_^std::uint64_t(v.id)*0x2545ULL^std::uint64_t(v.built.size())*0x9e37ULL^std::uint64_t(b));
        I r=0, a=I(detail::below(h,6283));
        switch (b) {
            case Build::hearth: r=0; s.widthMm=1600; s.heightMm=400; break;
            case Build::hut: {
                const int k=v.count(Build::hut)+[&]{ int n=0; for (const auto& x:v.built) n+=x.kind==Build::hut && x.burnt; return n; }();
                r=hutRing(k)+I(detail::below(h>>8,600))-300;
                const int perRing=8;
                a=(k%perRing)*6283/perRing+(k/perRing)*393+I(detail::below(h>>12,300))-150;
                s.widthMm=std::max<I>(cu.shelterWidthMm,1500); s.heightMm=std::max<I>(cu.shelterHeightMm,1200);
                break;
            }
            case Build::field: {
                const int k=v.count(Build::field);
                r=hutRing(huts(v)+8)+12000+(k/10)*14000;
                a=(k%10)*628+I(detail::below(h>>8,200));
                s.widthMm=12000; s.heightMm=600;
                break;
            }
            case Build::granary: r=hutRing(0)/2; s.widthMm=2500; s.heightMm=3000; break;
            case Build::pen: r=hutRing(huts(v))+6000; s.widthMm=14000; s.heightMm=1200; break;
            case Build::totem: r=hutRing(0)/3; s.widthMm=500; s.heightMm=std::max<I>(mind_.heightMm*2,2500); break;
            case Build::palisade: r=hutRing(huts(v))+3000; a=0; s.widthMm=r*2; s.heightMm=std::max<I>(mind_.heightMm*14/10,1800); break;
        }
        I x,z; detail::polar(r,a,x,z);
        s.xMm=v.xMm+x; s.zMm=v.zMm+z;
        s.yawMilliRad=(a+3142)%6283;
        v.built.push_back(s);
        if (b==Build::field) {
            // The forest gives way to the field; a farming people burns the clearing first.
            if (c.cull) c.cull(s.xMm,s.zMm,'v',150);
            if (c.ignite && burns_ && c.dryness>=300 && c.ignite(s.xMm,s.zMm)) events_.push_back({EventKind::fireStarted,v.id,s.xMm,s.zMm,1});
        }
        if (ms>v.foundedMs) events_.push_back({EventKind::built,v.id,s.xMm,s.zMm,I(b)});
    }

    void step(const Context& c,I ms) {
        const std::size_t n=villages_.size();
        for (std::size_t i=0;i<n;++i) {
            auto& v=villages_[i];
            if (v.abandoned) continue;
            stepVillage(c,v,ms);
        }
    }

    void stepVillage(const Context& c,Village& v,I ms) {
        const I steps=cfg_.stepsPerYear;
        const auto h=detail::mix(seed_^std::uint64_t(v.id)*0x51ed27ULL^std::uint64_t(ms)*0x9e3779b1ULL);
        // ---- water: a flood at the hearth moves the village up
        if (land_ && c.heightMm(v.xMm,v.zMm)<c.waterMm+300) {
            I bx=v.xMm, bz=v.zMm;
            const I ox=v.xMm, oz=v.zMm;
            v.abandoned=true;   // keep site() from rejecting the spot next to itself
            const bool ok=site(c,v.xMm,v.zMm,territoryMm(),bx,bz);
            v.abandoned=false;
            if (ok) {
                const I dx=bx-ox, dz=bz-oz;
                v.xMm=bx; v.zMm=bz; v.movedMs=ms;
                for (auto& s:v.built) { s.xMm+=dx; s.zMm+=dz; s.burnt=s.kind==Build::hut || s.kind==Build::field ? true : s.burnt; }
                v.peopleMilli=v.peopleMilli*95/100;
                events_.push_back({EventKind::moved,v.id,v.xMm,v.zMm,v.people()});
            }
        }
        // ---- fire: a fire in the village burns huts
        if (c.burning) {
            for (auto& s:v.built) {
                if (s.burnt || s.kind==Build::hearth || s.kind==Build::palisade) continue;
                if (c.burning(s.xMm,s.zMm,std::max<I>(s.widthMm,6000))) {
                    s.burnt=true;
                    v.peopleMilli-=v.peopleMilli/100;
                    events_.push_back({EventKind::burnt,v.id,s.xMm,s.zMm,I(s.kind)});
                }
            }
            // Rebuild what burnt down once the fire has passed.
            v.built.erase(std::remove_if(v.built.begin(),v.built.end(),[&](const Structure& s){
                return s.burnt && !c.burning(s.xMm,s.zMm,std::max<I>(s.widthMm,6000)); }),v.built.end());
        }
        // ---- food
        const I need=std::max<I>(v.peopleMilli,1);
        I wild=0, gSum=0;
        for (int dz=-1;dz<=1;++dz) for (int dx=-1;dx<=1;++dx) {
            const auto cell=c.cell ? c.cell(v.xMm+dx*cfg_.cellMm,v.zMm+dz*cfg_.cellMm) : ecology::Cell{};
            // Plants (relative to the balance) and grazers both feed; a bare cell feeds nobody.
            const I veg=std::min<I>(cell.v*1000/ecology::kV0,1500);
            const I gra=std::min<I>(cell.g/1000,2000);
            wild+=cfg_.peoplePerCell*1000*(veg*4+gra*6)/10000;
            gSum+=gra;
        }
        wild=wild*std::clamp<I>(productivity_,100,3000)/1000;
        const I droughtCut=1000-c.drought/2;
        wild=wild*droughtCut/1000;
        const I fieldFood=I(v.count(Build::field))*14000*(1000-c.drought*7/10)/1000;
        const I penFood=I(v.count(Build::pen))*30000;
        const I imported=c.imports ? c.imports(v) : 0;
        const I capacity=std::max<I>(wild+fieldFood+penFood+imported,1000);
        // Harvest: the share of the wild food the people take, taken from the grazers of the
        // cells around (hunting) and the plants (gathering, wood).
        const I fromWild=std::min<I>(need,wild);
        if (c.cull && wild>0) {
            const I pressure=fromWild*1000/std::max<I>(wild,1);    // permille of what the land offers
            // At full use the people take 15 % of the grazers and a tenth of the plants a year.
            const I huntPermille=std::clamp<I>((pressure*150/steps+500)/1000,0,60);
            const I gatherPermille=std::clamp<I>((pressure*100/steps+500)/1000,0,20);
            for (int dz=-1;dz<=1;++dz) for (int dx=-1;dx<=1;++dx) {
                if (huntPermille>0) c.cull(v.xMm+dx*cfg_.cellMm,v.zMm+dz*cfg_.cellMm,'g',huntPermille);
                if (gatherPermille>0) c.cull(v.xMm+dx*cfg_.cellMm,v.zMm+dz*cfg_.cellMm,'v',gatherPermille);
            }
        }
        const I got=std::min<I>(need,capacity);
        v.foodPermille=got*1000/need;
        // ---- people: logistic growth to the capacity (40 % a year at best), famine below it
        const I before=v.people();
        I growth=v.peopleMilli*400/1000/steps*(capacity-v.peopleMilli)/std::max<I>(capacity,1);
        if (v.foodPermille<700) {
            // Hunger: up to half the people a year when there is nothing at all.
            growth=-v.peopleMilli*(700-v.foodPermille)/1400/steps;
            if (detail::below(h,8)==0) events_.push_back({EventKind::famine,v.id,v.xMm,v.zMm,v.people()});
        }
        // A cold snap without a fire to sit at.
        if (c.temperatureMilliC<-5000 && !(burns_ && v.era>=Era::fireKeeper)) growth-=v.peopleMilli*std::min<I>(-c.temperatureMilliC/1000,30)*10/1000/steps;   // 1 % a year per degree of frost
        v.peopleMilli=std::max<I>(v.peopleMilli+std::max<I>(growth,-v.peopleMilli/20),0);   // at most 5 % a step
        if (v.people()<3) {
            v.abandoned=true;
            events_.push_back({EventKind::abandoned,v.id,v.xMm,v.zMm,0});
            return;
        }
        if (v.people()/20>before/20) events_.push_back({EventKind::grew,v.id,v.xMm,v.zMm,v.people()});
        // ---- knowledge and eras
        v.knowledge+=detail::isqrt(v.people()*100)*40/steps;   // 50 people: about 2800 a year
        Era next=v.era;
        for (int e=int(v.era)+1;e<=int(Era::herder);++e) {
            const Era era=Era(e);
            if (v.knowledge<threshold(era)) break;
            if (era==Era::fireKeeper && !burns_) break;
            if (era==Era::villager && !settles_) break;
            if (era==Era::farmer && !land_) break;
            if (era==Era::herder && !c.grazersKept) break;
            next=era;
        }
        if (next!=v.era) {
            v.era=next;
            events_.push_back({EventKind::era,v.id,v.xMm,v.zMm,I(next)});
            if (next>=Era::fireKeeper && v.count(Build::hearth)==0) put(c,v,Build::hearth,ms);
            if (next>=Era::farmer && v.count(Build::granary)==0) put(c,v,Build::granary,ms);
            if (next>=Era::herder && v.count(Build::pen)==0) put(c,v,Build::pen,ms);
        }
        // ---- building: one structure a step at most
        if (v.count(Build::hut)<huts(v)) put(c,v,Build::hut,ms);
        else if (v.count(Build::field)<fields(v)) put(c,v,Build::field,ms);
        // A village that is threatened (hostile to the player, or predators about) walls itself in.
        const auto here=c.cell ? c.cell(v.xMm,v.zMm) : ecology::Cell{};
        v.threatened=v.trust<=-400 || here.p>1400000;
        if (v.threatened && v.era>=Era::villager && v.count(Build::palisade)==0) put(c,v,Build::palisade,ms);
        // ---- fire: a hearth in a dry wind can start a wildfire
        if (burns_ && v.era>=Era::fireKeeper && c.ignite && c.dryness>=750 && c.windMmS>=5000 && detail::below(h>>8,1000)<15) {
            const auto* hut=nth(v,Build::hut,int(detail::below(h>>20,8)));
            if (hut && c.ignite(hut->xMm,hut->zMm)) events_.push_back({EventKind::fireStarted,v.id,hut->xMm,hut->zMm,0});
        }
        // ---- a festival once a year in the village's month
        if (c.month==festivalMonth_ && lastFestivalMonth_!=c.month+int(ms/cfg_.yearMs)*12 && v.id==firstLive()) {
            lastFestivalMonth_=c.month+int(ms/cfg_.yearMs)*12;
            events_.push_back({EventKind::festival,v.id,v.xMm,v.zMm,0});
        }
        // ---- a daughter village
        if (v.people()>=cfg_.splitPeople && int(villages_.size())<cfg_.maxVillages && v.foodPermille>=900) {
            const I dist=territoryMm()*3/2;
            I dx,dz; detail::polar(dist,I(detail::below(h>>32,6283)),dx,dz);
            I bx,bz;
            if (site(c,v.xMm+dx,v.zMm+dz,territoryMm(),bx,bz)) {
                const I party=v.peopleMilli*35/100;
                v.peopleMilli-=party;
                const I x=v.xMm, z=v.zMm; (void)x; (void)z;
                const int parent=v.id;
                add(c,bx,bz,parent,party,ms);   // invalidates v
                return;
            }
        }
    }
    int firstLive() const { for (const auto& v:villages_) if (!v.abandoned) return v.id; return -1; }

    sapience::Mind mind_{};
    bodyplan::Environment env_{};
    Config cfg_{};
    std::uint64_t seed_=0;
    I productivity_=1000;
    bool land_=true, burns_=false, settles_=false;
    Niche totem_=Niche::grazer;
    int festivalMonth_=0, lastFestivalMonth_=-1;
    I stepAt_=0, lastAttack_=-100000;
    std::vector<Village> villages_;
    std::vector<Event> events_;
};

} // namespace aiverse::genesis::settlement
