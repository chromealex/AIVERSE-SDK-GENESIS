#pragma once
// GENESIS realm: the living world as a game. Weather, natural events, a people and the player's
// hand on the ecosystem, on top of living::World (Living.h), with a chronicle of consequences.
//
//   weather       Weather.h over the world's biome: rain, snow, storms, fog, wind; drought and
//                 floods from the ground's water; the planet's catastrophes (drought, eruption,
//                 cold snap) in game time
//   strikes       thunderstorms strike around the players; a strike frightens the animals near it
//                 and can start a fire
//   fire          Wildfire.h on the world's plants: fuel is the ecology's vegetation (Ecology.h)
//                 times the plant cover; burnt cells lose their plants in the ecology, so herds,
//                 predators and trees follow; animals flee from the fire front
//   flood         the flood water raises the lowland water level of the world (walkers keep out)
//   drought       a long dry run withers the plants of the cells around the players
//   eruption      a vent within reach throws fire around itself and ash over the land
//   people        Settlement.h: villages of the planet's people (Sapience.h) feed on the cells
//                 around them, grow, learn, build, burn clearings and move away from floods
//   culture       Culture.h: the villages' tools, workshops, markets, roads, trade and wars
//   player        burn (put fire to a point), plant (regrow plants), gift (to a village), plus the
//                 world's own commands (hunt, feed, tame, ride: Living.h); each deed is booked in
//                 the cell's ledger and the villages around react to it
//   chronicle     every survey (a quarter of a game year) the cells with a history are compared to
//                 their balance and to the last survey; a crossing (grazers boom or crash,
//                 predators gone or back, forest lost or regrown) becomes a Consequence that names
//                 its likely cause from the ledger: the player's kills, fire, planting, a village's
//                 hunting, a drought or a flood
//
// Deterministic: integer weather, fire, people and ledger, stepped on the world's tick, so a
// realm is the same in both numeric modes and on every OS, and digest() covers it all.
#include "Living.h"
#include "Culture.h"
#include "Settlement.h"
#include "Weather.h"
#include "Wildfire.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace aiverse::genesis::realm {
using I=std::int64_t;
using bodyplan::Niche;

struct Config {
    bool weather=true, fire=true, people=true, culture=true;
    weather::Config sky{};              // yearMs is taken from the world
    wildfire::Config burn{};
    settlement::Config folk{};          // yearMs and cellMm are taken from the world
    culture::Config lore{};
    I coverPermille=1000;               // plant cover as fuel (forest 1000, grassland about 500, desert 100)
    I strikeRadiusMm=600000;            // lightning around the players
    I villageSearchMm=500000;           // the first village is founded this close to the first player
    I villageAwayMm=0;                  // ... but about this far off, 0: as close as the land allows
    int startVillages=1;                // villages founded at the start (clans of one people), up to folk.maxVillages
    I historyYears=0;                   // years the people lived before the game starts (huts, tools, roads, old wars);
                                        // the land is taken as in balance then (no culls, no fires)
    I surveyParts=4;                    // chronicle surveys per game year
    I droughtSteps=100;                 // drought withers plants this many times a year
    I floodScalePermille=1000;          // flood water to metres of lowland water level
};

enum class ActionKind : std::uint8_t { burn, plant, gift };
inline const char* name(ActionKind k) { static const char* n[]={"burn","plant","gift"}; return n[int(k)]; }
struct Action { ActionKind kind=ActionKind::burn; int player=0; float x=0, z=0; float radiusM=20; };

enum class EventKind : std::uint8_t { strike, fireStarted, fireOut, storm, stormOver, flood, floodOver, drought, droughtOver,
                                      catastrophe, catastropheOver, village, consequence, attack, culture };
inline const char* name(EventKind k) {
    static const char* n[]={"strike","fireStarted","fireOut","storm","stormOver","flood","floodOver","drought","droughtOver",
                            "catastrophe","catastropheOver","village","consequence","attack","culture"};
    return n[int(k)];
}
struct Event {
    EventKind kind=EventKind::strike;
    float x=0, z=0;
    I value=0;                          // by kind: fire cause, flood mm, drought permille, catastrophe kind, damage
    settlement::Event village{};        // kind == village
    int consequence=-1;                 // kind == consequence: index into consequences()
    culture::Event culture{};           // kind == culture
};

// What the player and the world did to one ecology cell.
struct Ledger {
    I killedGrazers=0, killedPredators=0, killedOther=0;
    I playerFires=0, naturalFires=0, villageFires=0;
    I burntM2=0, planted=0, tamed=0;
    I villageHunt=0;                    // steps a village hunted here
    I droughtSteps=0, floodSteps=0;
    I lastV=ecology::kV0, lastG=ecology::kOne, lastP=ecology::kOne;   // at the last survey
    std::uint8_t flags=0;               // bits: grazers boomed, crashed, predators gone, forest lost
};

enum class Change : std::uint8_t { grazersBoom, grazersCrash, predatorsGone, predatorsBack, forestLost, forestBack, grazersBack };
inline const char* name(Change c) {
    static const char* n[]={"grazersBoom","grazersCrash","predatorsGone","predatorsBack","forestLost","forestBack","grazersBack"};
    return n[int(c)];
}
enum class Cause : std::uint8_t { playerHunting, playerFire, playerPlanting, villageHunting, wildfire, drought, flood, predators, grazers, recovery };
inline const char* name(Cause c) {
    static const char* n[]={"playerHunting","playerFire","playerPlanting","villageHunting","wildfire","drought","flood","predators","grazers","recovery"};
    return n[int(c)];
}
struct Consequence {
    Change change=Change::grazersBoom;
    Cause cause=Cause::recovery;
    float x=0, z=0;                     // centre of the cells
    int cells=0;
    I levelPermille=0;                  // the level now, permille of the balance (mean of the cells)
    I atMs=0;
    std::string text;
};

class Realm {
public:
    // The world must outlive the realm. `climate` is the world's biome (Weather.h climate),
    // `mind` the planet's people (Sapience.h think, or settlement::awaken).
    Realm(living::World& world,const weather::Climate& climate,const sapience::Mind& mind,const bodyplan::Environment& env,
          Config cfg,std::uint64_t seed)
        : w_(world), cfg_(cfg), seed_(seed), oxygen_(env.oxygen_permille) {
        const auto& wc=world.config();
        const I yearMs=std::max<I>(I(wc.yearS*1000.f+.5f),1000);
        cfg_.sky.yearMs=yearMs;
        sky_=weather::Weather(climate,cfg_.sky,seed^0x534b59ULL);
        sky_.setYearStart(I(wc.yearStart*1000.f+.5f));
        fire_=wildfire::Fire(cfg_.burn,[this](I x,I z){ return fuel(x,z); },[this](I x,I z){ return I(w_.height(float(x)*.001f,float(z)*.001f)*1000.f); },seed^0x46495245ULL);
        cfg_.folk.yearMs=yearMs;
        cfg_.folk.cellMm=I(wc.ecoCellM*1000.f+.5f);
        cfg_.folk.peoplePerCell=std::max<I>(cfg_.folk.peoplePerCell,1);
        folk_=settlement::Settlements(mind,env,cfg_.folk,seed^0x464f4c4bULL);
        lore_=culture::Culture(mind,env,cfg_.folk,cfg_.lore,seed^0x4c4f5245ULL);
        grazersKept_=false;
        for (const auto& s:w_.species()) if (s.present && s.niche==Niche::grazer && s.reaction.tameTrust>0) grazersKept_=true;
        nameIndex_=0;
    }
    Realm(const Realm&)=delete;
    Realm& operator=(const Realm&)=delete;

    living::World& world() { return w_; }
    const living::World& world() const { return w_; }
    const weather::Weather& weather() const { return sky_; }
    const weather::Now& now() const { return sky_.now(); }
    const wildfire::Fire& fire() const { return fire_; }
    const settlement::Settlements& people() const { return folk_; }
    const culture::Culture& culture() const { return lore_; }
    const std::vector<Consequence>& consequences() const { return chronicle_; }
    const Config& config() const { return cfg_; }
    I ms() const { return ms_; }
    // The people's clock: game time plus the years they lived before the game (Config::historyYears).
    I peopleMs() const { return ms_+historyMs_; }
    std::vector<Event> takeEvents() { std::vector<Event> e; e.swap(events_); return e; }
    // The world's own events (Living.h), which the realm reads every tick and passes on.
    std::vector<living::Event> takeWorldEvents() { std::vector<living::Event> e; e.swap(worldEvents_); return e; }
    // Damage hostile villagers dealt to player 0 this tick (the game applies it).
    I damage() const { return damage_; }

    // An action far outside the land or with a broken number does nothing.
    // Planting reaches 1 km at most.
    void act(Action a) {
        if (!valid::known(a.kind,int(ActionKind::gift)+1) || !valid::place(a.x,a.z) || !std::isfinite(a.radiusM)) return;
        a.radiusM=std::clamp(a.radiusM,0.f,1000.f);
        actions_.push_back(a);
    }
    // Start the weather in the next spell of a kind (call before the first step; a capture or a
    // game that opens in a storm). False: no such spell in the next 2000.
    bool forecast(weather::Sky sky) {
        const I spell=sky_.config().spellMs, at=w_.tick()*1000/30;
        const I k=sky_.find(sky,at/spell+1);
        if (k<0) return false;
        sky_.setOffset(k*spell+sky_.config().blendMs-at);
        return true;
    }
    // Start the weather near the peak of the next planet-encircling dust storm (Weather.h; Mars).
    bool forecastGlobalDust() {
        const I at=w_.tick()*1000/30;
        const auto g=sky_.nextGlobalDust(at+sky_.offset());
        if (!g.active) return false;
        sky_.setOffset(g.startMs+g.lengthMs/8-at);
        return true;
    }
    // Start the weather in the next clear-aired spell whose ground is under at least this much frost.
    bool forecastFrost(I permille) {
        const I spell=sky_.config().spellMs, at=w_.tick()*1000/30;
        for (I k=at/spell+1;k<at/spell+2001;++k) {
            const I ms=k*spell+spell/2;
            const auto n=sky_.peek(ms);
            if (n.frostPermille>=permille && n.sky!=weather::Sky::dust) { sky_.setOffset(ms-at); return true; }
        }
        return false;
    }
    // An animal the game killed by its own means (a cull, a poison, a trap): booked like a kill of
    // the player's in the ledger, and seen by the villages around.
    void killed(Niche n,float x,float z) {
        living::Event e; e.kind=living::EventKind::killed; e.x=x; e.z=z; e.species=-1;
        for (int i=0;i<int(w_.species().size());++i) if (w_.species()[std::size_t(i)].niche==n) { e.species=i; break; }
        if (e.species>=0) book(e);
    }

    void step() {
        w_.step();
        ms_=w_.tick()*1000/30;
        const auto& p0=w_.player(0);
        const I fx=I(p0.x*1000.f), fz=I(p0.z*1000.f);
        damage_=0;
        for (const auto& e:w_.takeEvents()) { book(e); worldEvents_.push_back(e); }
        const weather::Now prev=sky_.now();
        const auto& n=cfg_.weather ? sky_.advance(ms_) : sky_.now();
        if (cfg_.weather) skyEvents(prev,n);
        applyActions();
        if (cfg_.weather) {
            strikes(n,fx,fz);
            flood(n);
            drought(n,fx,fz);
            eruption(n,fx,fz);
        }
        if (cfg_.fire) burnStep(n,fx,fz);
        if (cfg_.people && folk_.present()) peopleStep(n,fx,fz);
        survey();
    }

    // Ground darkening for a renderer: scorch (0..1) at a point.
    float scorch(float x,float z) const { return float(fire_.scorch(I(x*1000.f),I(z*1000.f),ms_))*.001f; }

    // What the world looks like around the players now (HUD, tests).
    struct Overview { float vegetation=1, grazers=1, predators=1; I burning=0, burntHa=0, villages=0, people=0; };
    Overview overview(float x,float z,float radiusM=400) const {
        Overview o;
        const auto& eco=w_.ecology();
        const I cell=eco.cellMm();
        const I r=I(radiusM*1000.f);
        I n=0, v=0, g=0, p=0;
        for (I dz=-r;dz<=r;dz+=cell) for (I dx=-r;dx<=r;dx+=cell) {
            if (dx*dx+dz*dz>r*r) continue;
            const auto c=eco.at(I(x*1000.f)+dx,I(z*1000.f)+dz);
            v+=c.v; g+=c.g; p+=c.p; ++n;
        }
        if (n>0) { o.vegetation=float(v/n)/float(ecology::kV0); o.grazers=float(g/n)*1e-6f; o.predators=float(p/n)*1e-6f; }
        o.burning=I(fire_.burning());
        o.burntHa=fire_.burntTotalMm2()/10000;
        for (const auto& vl:folk_.villages()) if (!vl.abandoned) { ++o.villages; o.people+=vl.people(); }
        return o;
    }

    std::uint64_t digest() const {
        std::uint64_t h=w_.digest();
        auto u=[&](std::uint64_t v) { h=settlement::detail::mix(h^v)+0x9e3779b97f4a7c15ULL; };
        u(w_.ecology().digest()); u(sky_.digest()); u(fire_.digest()); u(folk_.digest()); if (cfg_.culture) u(lore_.digest());
        u(std::uint64_t(ms_));
        for (const auto& [k,l]:ledger_)
            for (I v:{I(k),l.killedGrazers,l.killedPredators,l.playerFires,l.naturalFires,l.burntM2,l.planted,l.villageHunt,l.lastV,l.lastG,l.lastP,I(l.flags)}) u(std::uint64_t(v));
        u(chronicle_.size());
        return h;
    }

    // Snapshot of the world and the realm (weather, fire, villages, ledger, chronicle), for a late
    // joiner or a rollback (Sync.h RealmSim). restore() goes into a realm built the same way on a
    // world built the same way; pending actions are kept, events are not.
    snap::Bytes snapshot() const {
        snap::Out a;
        const auto world=w_.snapshot();
        a(world);
        const_cast<Realm*>(this)->state(a);
        return std::move(a.b);
    }
    bool restore(const snap::Bytes& b) {
        snap::In a{b};
        snap::Bytes world;
        a(world);
        if (!a.ok || !w_.restore(world)) return false;
        state(a);
        events_.clear(); worldEvents_.clear();
        return a.ok && a.at==b.size() && valid();
    }
    // Whether the realm can be stepped and drawn (Valid.h), its world apart: restore() asks both.
    bool valid() const {
        namespace v=aiverse::genesis::valid;
        for (I x:{ms_,historyMs_,lastSurvey_,lastDroughtStep_}) if (!v::whole(x,v::kMs)) return false;
        const I now=w_.tick()*1000/30;
        if (ms_<0 || historyMs_<0 || ms_>now || !v::whole(damage_)) return false;
        if (cfg_.weather ? !sky_.valid(now) : !sky_.valid(0)) return false;
        if (!fire_.valid(cfg_.fire ? now : 0) || !folk_.valid(now+historyMs_) || !lore_.valid(folk_.villages().size(),cfg_.culture ? now+historyMs_ : 0)) return false;
        for (const auto& a:actions_)
            if (!v::known(a.kind,int(ActionKind::gift)+1) || !v::place(a.x,a.z) || !(a.radiusM>=0 && a.radiusM<=1000)) return false;
        for (const auto& [k,l]:ledger_)
            for (I x:{l.killedGrazers,l.killedPredators,l.killedOther,l.playerFires,l.naturalFires,l.villageFires,l.burntM2,l.planted,l.tamed,l.villageHunt,
                      l.droughtSteps,l.floodSteps,l.lastV,l.lastG,l.lastP}) if (!v::whole(x)) return false;
        for (const auto& q:chronicle_)
            if (!v::known(q.change,int(Change::grazersBack)+1) || !v::known(q.cause,int(Cause::recovery)+1) || !v::number(q.x,1.0e10f) || !v::number(q.z,1.0e10f) ||
                q.cells<0 || !v::whole(q.levelPermille) || !v::whole(q.atMs,v::kMs)) return false;
        return true;
    }
    // The world and the realm by names, for saved games (Save.h); loading ends with settle().
    template<class A> void io(A& a) { a("world",w_); state(a); }
    bool settle() { events_.clear(); worldEvents_.clear(); return w_.settle() && valid(); }

    const std::map<std::uint64_t,Ledger>& ledger() const { return ledger_; }
    const Ledger* ledgerAt(float x,float z) const {
        const auto it=ledger_.find(keyOf(I(x*1000.f),I(z*1000.f)));
        return it==ledger_.end() ? nullptr : &it->second;
    }

private:
    // ---------------------------------------------------------------- ledger
    std::uint64_t keyOf(I xMm,I zMm) const { const auto& e=w_.ecology(); return ecology::Map::key(e.cellOf(xMm),e.cellOf(zMm)); }
    Ledger& at(I xMm,I zMm) { return ledger_[keyOf(xMm,zMm)]; }
    void cellCentre(std::uint64_t k,I& x,I& z) const {
        const I c=w_.ecology().cellMm();
        x=I(std::int32_t(k>>32))*c+c/2; z=I(std::int32_t(k&0xffffffffu))*c+c/2;
    }

    void book(const living::Event& e) {
        const I x=I(e.x*1000.f), z=I(e.z*1000.f);
        const auto& sp=w_.species();
        const Niche n=e.species>=0 && e.species<int(sp.size()) ? sp[std::size_t(e.species)].niche : Niche::crawler;
        if (e.kind==living::EventKind::killed) {
            auto& l=at(x,z);
            if (n==Niche::grazer) ++l.killedGrazers; else if (n==Niche::predator) ++l.killedPredators; else ++l.killedOther;
            folk_.deed(n==folk_.totem() ? settlement::Settlements::Deed::killTotem : settlement::Settlements::Deed::kill,x,z);
        } else if (e.kind==living::EventKind::tamed) {
            ++at(x,z).tamed;
            folk_.deed(settlement::Settlements::Deed::tame,x,z);
        }
    }

    // ---------------------------------------------------------------- player actions
    void applyActions() {
        for (const auto& a:actions_) {
            const I x=I(a.x*1000.f), z=I(a.z*1000.f);
            switch (a.kind) {
                case ActionKind::burn: {
                    const auto r=fire_.ignite(x,z,wildfire::Cause::player,air(),ms_);
                    if (r.took) {
                        ++at(x,z).playerFires;
                        push(EventKind::fireStarted,a.x,a.z,I(wildfire::Cause::player));
                    }
                    folk_.deed(settlement::Settlements::Deed::burn,x,z);
                    break;
                }
                case ActionKind::plant: {
                    w_.plant(a.x,a.z,std::max(a.radiusM,1.f),150);
                    ++at(x,z).planted;
                    folk_.deed(settlement::Settlements::Deed::plant,x,z);
                    break;
                }
                case ActionKind::gift:
                    folk_.deed(settlement::Settlements::Deed::gift,x,z);
                    if (cfg_.culture) lore_.gift(folk_,x,z);
                    break;
            }
        }
        actions_.clear();
    }

    // ---------------------------------------------------------------- weather
    wildfire::Air air() const {
        const auto& n=sky_.now();
        wildfire::Air a;
        // Dead grass and leaf litter dry within hours, faster than the soil: a fair spell adds to the
        // soil's dryness, a cloudy one a little.
        const I fair=weather::wet(n.sky) ? 0 : n.sky==weather::Sky::clear ? 300 : n.sky==weather::Sky::fog ? 0 : 150;
        a.dryness=std::clamp<I>(n.dryness+fair*std::clamp<I>(n.temperatureMilliC,0,30000)/20000,0,1000);
        a.rainPermille=n.rainPermille; a.windMmS=n.windMmS; a.windTenths=n.windTenths;
        a.oxygenPermille=oxygen_;
        if (!cfg_.weather) a.dryness=600;
        return a;
    }
    I fuel(I x,I z) const {
        const float fx=float(x)*.001f, fz=float(z)*.001f;
        if (w_.height(fx,fz)<w_.water()+.2f) return 0;
        const auto c=w_.ecology().at(x,z);
        I f=std::clamp<I>(w_.ecology().params().present ? c.v*1000/ecology::kV0 : 1000,0,1500)*cfg_.coverPermille/1000;
        // Snow on the ground does not burn.
        const auto& n=sky_.now();
        if (cfg_.weather && n.temperatureMilliC<0) f=f/5;
        return std::clamp<I>(f,0,1000);
    }
    void push(EventKind k,float x,float z,I value) { Event e; e.kind=k; e.x=x; e.z=z; e.value=value; events_.push_back(e); }

    void skyEvents(const weather::Now& a,const weather::Now& b) {
        const auto& p=w_.player(0);
        if (b.sky==weather::Sky::storm && a.sky!=weather::Sky::storm) push(EventKind::storm,p.x,p.z,b.windMmS);
        if (a.sky==weather::Sky::storm && b.sky!=weather::Sky::storm) push(EventKind::stormOver,p.x,p.z,0);
        if (b.catastrophe.active && !a.catastrophe.active) push(EventKind::catastrophe,p.x,p.z,I(b.catastrophe.kind));
        if (a.catastrophe.active && !b.catastrophe.active) push(EventKind::catastropheOver,p.x,p.z,I(a.catastrophe.kind));
        if (b.drought>=500 && a.drought<500) push(EventKind::drought,p.x,p.z,b.drought);
        if (a.drought>=300 && b.drought<300 && droughtOn_) { push(EventKind::droughtOver,p.x,p.z,b.drought); }
        if (b.drought>=500) droughtOn_=true; else if (b.drought<300) droughtOn_=false;
    }

    void strikes(const weather::Now& n,I fx,I fz) {
        if (n.strikesPerMin<=0) return;
        const auto h=settlement::detail::mix(seed_^0x5354524bULL^std::uint64_t(w_.tick())*0x9e3779b97f4a7c15ULL);
        // strikesPerMin a game minute = 1800 ticks.
        if (I(h%1800)>=n.strikesPerMin) return;
        const I r=cfg_.strikeRadiusMm*I((h>>12)%1000)/1000;
        I dx,dz; settlement::detail::polar(r,I((h>>24)%6283),dx,dz);
        const I x=fx+dx, z=fz+dz;
        push(EventKind::strike,float(x)*.001f,float(z)*.001f,0);
        w_.hazard(float(x)*.001f,float(z)*.001f,60.f,250);
        const auto ig=fire_.ignite(x,z,wildfire::Cause::lightning,air(),ms_);
        if (ig.took) { ++at(x,z).naturalFires; push(EventKind::fireStarted,float(x)*.001f,float(z)*.001f,I(wildfire::Cause::lightning)); }
    }

    void flood(const weather::Now& n) {
        const float m=float(n.floodMm)*.001f*float(cfg_.floodScalePermille)*.001f;
        const float before=w_.flood();
        w_.setFlood(m);
        const auto& p=w_.player(0);
        if (m>=.5f && before<.5f) push(EventKind::flood,p.x,p.z,n.floodMm);
        if (m<.2f && before>=.2f && floodOn_) push(EventKind::floodOver,p.x,p.z,n.floodMm);
        if (m>=.5f) floodOn_=true; else if (m<.2f) floodOn_=false;
        if (m>=.5f && w_.tick()%300==0) {
            // Cells under water this survey: book them for the chronicle.
            for (auto& [k,l]:ledger_) { I x,z; cellCentre(k,x,z); if (w_.height(float(x)*.001f,float(z)*.001f)<w_.water()) ++l.floodSteps; }
        }
    }

    void drought(const weather::Now& n,I fx,I fz) {
        if (n.drought<300 || !w_.ecology().params().present) return;
        const I every=std::max<I>(cfg_.sky.yearMs/std::max<I>(cfg_.droughtSteps,1),1);
        if (ms_/every==lastDroughtStep_) return;
        lastDroughtStep_=ms_/every;
        const I permille=n.drought*8/1000;
        const float r=w_.config().loadM;
        w_.cull('v',float(fx)*.001f,float(fz)*.001f,r,permille);
        const I c=w_.ecology().cellMm();
        const I rr=I(r*1000.f);
        for (I dz=-rr;dz<=rr;dz+=c) for (I dx=-rr;dx<=rr;dx+=c) if (dx*dx+dz*dz<=rr*rr) ++at(fx+dx,fz+dz).droughtSteps;
    }

    void eruption(const weather::Now& n,I fx,I fz) {
        if (!n.catastrophe.active || n.catastrophe.kind!=history::Kind::eruption) return;
        const I vx=n.catastrophe.ventXMm, vz=n.catastrophe.ventZMm;
        const I dx=vx-fx, dz=vz-fz;
        if (dx*dx+dz*dz>I(4000000)*I(4000000)) return;
        // Every game second: lava bombs around the vent, the land near it shakes.
        if (w_.tick()%30!=0) return;
        const auto h=settlement::detail::mix(seed_^0x4c415641ULL^std::uint64_t(w_.tick()));
        I ox,oz; settlement::detail::polar(I(h%400000),I((h>>20)%6283),ox,oz);
        const auto ig=fire_.ignite(vx+ox,vz+oz,wildfire::Cause::eruption,air(),ms_);
        if (ig.took) push(EventKind::fireStarted,float(vx+ox)*.001f,float(vz+oz)*.001f,I(wildfire::Cause::eruption));
        if (w_.tick()%300==0) w_.hazard(float(vx)*.001f,float(vz)*.001f,400.f,500);
    }

    void burnStep(const weather::Now& n,I fx,I fz) {
        (void)n;
        const std::size_t before=fire_.burning();
        fire_.advance(ms_,air(),fx,fz);
        for (const auto& b:fire_.takeBurnt()) {
            // A burnt 10 m cell takes its share of the ecology cell's plants and a few animals.
            const I cellArea=w_.ecology().cellMm()*w_.ecology().cellMm();
            const I share=std::clamp<I>(b.areaMm2/std::max<I>(cellArea/1000,1)*std::max<I>(b.fuel,300)/1000,1,1000);
            w_.cullCell('v',float(b.xMm)*.001f,float(b.zMm)*.001f,share);
            w_.cullCell('g',float(b.xMm)*.001f,float(b.zMm)*.001f,std::max<I>(share/4,0));
            at(b.xMm,b.zMm).burntM2+=b.areaMm2/1000000;
        }
        fire_.takeIgnitions();
        // The fire front frightens the animals around it, once a second, nearest cells first.
        if (w_.tick()%30==0 && fire_.burning()>0) {
            std::vector<std::pair<I,std::pair<I,I>>> front;
            fire_.eachBurning([&](const wildfire::Cell& c){
                const I x=fire_.centre(c.x), z=fire_.centre(c.z);
                front.push_back({(x-fx)*(x-fx)/1000+(z-fz)*(z-fz)/1000,{x,z}});
            });
            std::sort(front.begin(),front.end());
            const std::size_t m=std::min<std::size_t>(front.size(),24);
            for (std::size_t i=0;i<m;i+=std::max<std::size_t>(front.size()/24,1))
                w_.hazard(float(front[i].second.first)*.001f,float(front[i].second.second)*.001f,40.f,200);
        }
        if (before>0 && fire_.burning()==0) { const auto& p=w_.player(0); push(EventKind::fireOut,p.x,p.z,fire_.burntTotalMm2()/10000); }
    }

    // ---------------------------------------------------------------- people
    settlement::Context context(const weather::Now& n) {
        settlement::Context c;
        c.heightMm=[this](I x,I z){ return I(w_.height(float(x)*.001f,float(z)*.001f)*1000.f); };
        c.waterMm=I(w_.water()*1000.f);
        c.cell=[this](I x,I z){ return w_.ecology().params().present ? w_.ecology().at(x,z) : ecology::Cell{}; };
        c.cull=[this](I x,I z,char what,I permille){
            if (!w_.ecology().params().present) return;
            w_.cullCell(what,float(x)*.001f,float(z)*.001f,permille);
            if (what=='g') ++at(x,z).villageHunt;
        };
        c.ignite=[this](I x,I z){
            const auto r=fire_.ignite(x,z,wildfire::Cause::camp,air(),ms_);
            if (r.took) { ++at(x,z).villageFires; push(EventKind::fireStarted,float(x)*.001f,float(z)*.001f,I(wildfire::Cause::camp)); }
            return r.took;
        };
        c.burning=[this](I x,I z,I r){ I bx,bz; return fire_.burning()>0 && fire_.nearestBurning(x,z,r,bx,bz); };
        c.dryness=cfg_.weather ? n.dryness : 400;
        c.drought=cfg_.weather ? n.drought : 0;
        c.windMmS=n.windMmS;
        c.temperatureMilliC=cfg_.weather ? n.temperatureMilliC : sky_.climate().meanMilliC;
        c.eruption=n.catastrophe.active && n.catastrophe.kind==history::Kind::eruption;
        c.month=n.month;
        c.grazersKept=grazersKept_;
        if (cfg_.culture) c.imports=[this](const settlement::Village& v){ return lore_.imports(v); };
        return c;
    }

    void peopleStep(const weather::Now& n,I fx,I fz) {
        auto c=context(n);
        if (!founded_ && w_.tick()>=30) {
            founded_=true;
            historyMs_=std::max<I>(cfg_.historyYears,0)*cfg_.folk.yearMs;
            int first=-1;
            // Some way off the player, on the land: eight directions, then anywhere near.
            if (const I away=cfg_.villageAwayMm; away>0) {
                const I edge=I(w_.config().worldM*1000.f)-away/4;
                for (I k=0;first<0 && k<8;++k) {
                    I dx,dz; settlement::detail::polar(away,(I(seed_%6283)+k*785)%6283,dx,dz);
                    if (edge>0 && (std::abs(fx+dx)>edge || std::abs(fz+dz)>edge)) continue;
                    first=folk_.found(c,fx+dx,fz+dz,std::min(away/2,cfg_.villageSearchMm),ms_);
                }
            }
            if (first<0) first=folk_.found(c,fx,fz,cfg_.villageSearchMm,ms_);
            // Further clans around the first village, a few territories away.
            for (int k=1;first>=0 && k<std::min(cfg_.startVillages,cfg_.folk.maxVillages);++k) {
                const auto& v0=folk_.villages()[std::size_t(first)];
                // The nearest clan shares a little of the first one's hunting grounds (they will quarrel),
                // the next ones live further out.
                const I d=k==1 ? folk_.territoryMm()*I(11+(seed_>>8)%9)/10 : folk_.territoryMm()*(5+3*k)/5;
                I dx,dz; settlement::detail::polar(d,I(k)*6283/std::max(cfg_.startVillages-1,1)+I(seed_%1000),dx,dz);
                folk_.found(c,v0.xMm+dx,v0.zMm+dz,folk_.territoryMm(),ms_);
            }
            if (historyMs_>0) {
                // The years before: the same land without the culls and fires of the people.
                auto past=c;
                past.cull=nullptr; past.ignite=nullptr; past.burning=nullptr;
                if (cfg_.culture) past.imports=[this](const settlement::Village& v){ return lore_.imports(v); };
                const I stepMs=std::max<I>(cfg_.folk.yearMs/std::max<I>(cfg_.folk.stepsPerYear,1),1);
                for (I t=ms_+stepMs;t<ms_+historyMs_+stepMs;t+=stepMs) {
                    const I at=std::min(t,ms_+historyMs_);
                    folk_.advance(at,past);
                    if (cfg_.culture) lore_.advance(folk_,past,at);
                }
                folk_.takeEvents();
                if (cfg_.culture) lore_.takeEvents();
            }
        }
        folk_.advance(ms_+historyMs_,c);
        if (cfg_.culture) {
            lore_.advance(folk_,c,ms_+historyMs_);
            for (const auto& e:lore_.takeEvents()) {
                Event r; r.kind=EventKind::culture; r.x=float(e.xMm)*.001f; r.z=float(e.zMm)*.001f; r.value=e.value; r.culture=e;
                events_.push_back(r);
            }
        }
        const auto& p=w_.player(0);
        if (p.active) damage_=folk_.threat(I(p.x*1000.f),I(p.z*1000.f),ms_+historyMs_);
        for (const auto& e:folk_.takeEvents()) {
            Event r; r.kind=e.kind==settlement::EventKind::attack ? EventKind::attack : EventKind::village;
            r.x=float(e.xMm)*.001f; r.z=float(e.zMm)*.001f; r.value=e.value; r.village=e;
            events_.push_back(r);
        }
    }

    // ---------------------------------------------------------------- chronicle
    void survey() {
        const I every=std::max<I>(cfg_.sky.yearMs/std::max<I>(cfg_.surveyParts,1),1);
        if (ms_/every==lastSurvey_) return;
        lastSurvey_=ms_/every;
        if (!w_.ecology().params().present) return;
        struct Hit { Change change; Cause cause; I x, z, level; };
        std::vector<Hit> hits;
        for (auto& [k,l]:ledger_) {
            I x,z; cellCentre(k,x,z);
            const auto c=w_.ecology().at(x,z);
            const I v=c.v*1000/ecology::kV0, g=c.g/1000, p=c.p/1000;
            auto flag=[&](int bit,bool on,Change ch,Cause cause,I level) {
                const bool was=(l.flags>>bit)&1;
                if (on && !was) { l.flags|=std::uint8_t(1<<bit); hits.push_back({ch,cause,x,z,level}); }
                return was;
            };
            // Most likely cause of what happened here, from the ledger.
            const Cause grazerCause=l.killedPredators>0 ? Cause::playerHunting : l.planted>0 ? Cause::playerPlanting : Cause::predators;
            const Cause crashCause=l.killedGrazers>=3 ? Cause::playerHunting : l.villageHunt>0 ? Cause::villageHunting :
                                   l.burntM2>0 ? (l.playerFires>0 ? Cause::playerFire : Cause::wildfire) : l.floodSteps>0 ? Cause::flood :
                                   l.droughtSteps>0 ? Cause::drought : Cause::predators;
            const Cause forestCause=l.burntM2>0 ? (l.playerFires>0 ? Cause::playerFire : Cause::wildfire) : l.droughtSteps>20 ? Cause::drought :
                                    g>1300 ? (l.killedPredators>0 ? Cause::playerHunting : Cause::grazers) : l.villageHunt>0 ? Cause::villageHunting : Cause::grazers;
            const Cause predatorCause=l.killedPredators>0 ? Cause::playerHunting : l.villageHunt>0 ? Cause::villageHunting : Cause::grazers;
            flag(0,g>=1500,Change::grazersBoom,grazerCause,g);
            if (flag(1,g<=500,Change::grazersCrash,crashCause,g) && g>=850) { l.flags&=std::uint8_t(~2u); hits.push_back({Change::grazersBack,Cause::recovery,x,z,g}); }
            if (w_.ecology().params().predators) {
                if (flag(2,p<=300,Change::predatorsGone,predatorCause,p) && p>=800) { l.flags&=std::uint8_t(~4u); hits.push_back({Change::predatorsBack,Cause::recovery,x,z,p}); }
            }
            const bool planted=l.planted>0 && v>=900;
            if (flag(3,v<=500,Change::forestLost,forestCause,v) && v>=900) { l.flags&=std::uint8_t(~8u); hits.push_back({Change::forestBack,planted ? Cause::playerPlanting : Cause::recovery,x,z,v}); }
            if (g<1500*9/10) l.flags&=std::uint8_t(~1u);   // a boom can come again once it is over
            l.lastV=c.v; l.lastG=c.g; l.lastP=c.p;
        }
        // One consequence per change and cause in a survey (cells merged).
        for (std::size_t i=0;i<hits.size();++i) {
            bool seen=false;
            for (std::size_t j=0;j<i;++j) if (hits[j].change==hits[i].change && hits[j].cause==hits[i].cause) seen=true;
            if (seen) continue;
            Consequence q; q.change=hits[i].change; q.cause=hits[i].cause; q.atMs=ms_;
            I sx=0, sz=0, sl=0; int n=0;
            for (const auto& h:hits) if (h.change==q.change && h.cause==q.cause) { sx+=h.x; sz+=h.z; sl+=h.level; ++n; }
            q.cells=n; q.x=float(sx/n)*.001f; q.z=float(sz/n)*.001f; q.levelPermille=sl/n;
            q.text=describe(q);
            chronicle_.push_back(q);
            Event e; e.kind=EventKind::consequence; e.x=q.x; e.z=q.z; e.value=q.levelPermille; e.consequence=int(chronicle_.size())-1;
            events_.push_back(e);
        }
    }

public:
    static std::string describe(const Consequence& q) {
        static const char* what[]={"Grazers multiplied","Grazers crashed","Predators vanished","Predators came back","The forest was lost",
                                   "The forest grew back","Grazers recovered"};
        static const char* why[]={"after you hunted here","after the fire you set","where you planted","where the villagers hunt",
                                  "after a wildfire","in the drought","after the flood","under the predators","eaten down by grazers","as the land recovered"};
        char line[200];
        std::snprintf(line,sizeof line,"%s %s (%d cell%s, %lld%% of the balance)",what[int(q.change)],why[int(q.cause)],q.cells,q.cells==1 ? "" : "s",
                      (long long)(q.levelPermille/10));
        return line;
    }

private:
    template<class A> void state(A& a) {
        a("weather",sky_); a("fire",fire_); a("people",folk_); a("culture",lore_);
        a("grazersKept",grazersKept_); a("founded",founded_); a("droughtOn",droughtOn_); a("floodOn",floodOn_); a("nameIndex",nameIndex_);
        a("ms",ms_); a("historyMs",historyMs_); a("damage",damage_); a("lastSurvey",lastSurvey_); a("lastDroughtStep",lastDroughtStep_);
        a.list("actions",actions_,[](A& a,Action& x) { a("kind",x.kind); a("player",x.player); a("x",x.x); a("z",x.z); a("radiusM",x.radiusM); });
        a.map("ledger",ledger_,[](A& a,Ledger& l) {
            a("killedGrazers",l.killedGrazers); a("killedPredators",l.killedPredators); a("killedOther",l.killedOther);
            a("playerFires",l.playerFires); a("naturalFires",l.naturalFires); a("villageFires",l.villageFires);
            a("burntM2",l.burntM2); a("planted",l.planted); a("tamed",l.tamed); a("villageHunt",l.villageHunt);
            a("droughtSteps",l.droughtSteps); a("floodSteps",l.floodSteps); a("lastV",l.lastV); a("lastG",l.lastG); a("lastP",l.lastP);
            a("flags",l.flags);
        });
        a.list("chronicle",chronicle_,[](A& a,Consequence& q) { a("change",q.change); a("cause",q.cause); a("x",q.x); a("z",q.z); a("cells",q.cells); a("levelPermille",q.levelPermille); a("atMs",q.atMs); a("text",q.text); });
    }

    living::World& w_;
    Config cfg_{};
    std::uint64_t seed_=0;
    I oxygen_=210;   // the air's O2, dry permille: fires need it (Wildfire.h)
    weather::Weather sky_;
    wildfire::Fire fire_;
    settlement::Settlements folk_;
    culture::Culture lore_;
    bool grazersKept_=false, founded_=false, droughtOn_=false, floodOn_=false;
    int nameIndex_=0;
    I ms_=0, historyMs_=0, damage_=0, lastSurvey_=0, lastDroughtStep_=-1;
    std::vector<Action> actions_;
    std::vector<Event> events_;
    std::vector<living::Event> worldEvents_;
    std::map<std::uint64_t,Ledger> ledger_;
    std::vector<Consequence> chronicle_;
};

} // namespace aiverse::genesis::realm
