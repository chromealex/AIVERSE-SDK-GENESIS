// GENESIS game kit, the living world as a game: one object with the weather, wildfire, villages, quests
// and riding of a planet read by src/Kit.h.
//
//   kit::Game game(planet,ground,options);        // herds + realm + quests, built from the planet alone
//   each world tick (1/30 s):  game.step(player);  // moves everything, hurts and heals the player
//   on a key:                  game.act(kit::Deed::ride);
//   each frame:                for (auto& n:game.notices(game.take())) show(n.text);
//
// What it puts together (each header also works alone; docs/realm.md, quest.md, culture.md, mount.md):
//   Living.h                herds, hunters, taming, companions, riding (Mount.h)
//   Realm.h                 weather, lightning, wildfire, floods, drought, the chronicle of consequences
//   Settlement.h, Culture.h villages of the planet's people, their trust, tools, trade and wars
//   Quest.h                 field journal, tasks of the villages, goals
//
// Whether there is a people, what falls from the sky, what burns and who can be ridden follows from the
// planet: 5 g grows nothing a person could ride, a world without oxygen has no fires. ride() and
// people() tell, so that a game can say it instead of offering a dead key. Options::minds=always
// wakes a people on any planet with animals.
//
// Renderer-free, engine-free and deterministic like the headers under it: the same planet, seed,
// player positions and deeds give the same game in both numeric modes. One player; for a session of
// several use sync::QuestSim (Sync.h) on world(), realm() and quests().
#pragma once
#include "Kit.h"
#include "Landscape.h"
#include "Quest.h"
#include "Realm.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::kit {

struct GameOptions {
    std::uint64_t seed=7;
    I densityPermille=1000;                    // animals (kit::species)
    I latitudeTenths=atlaspick::kAnyLatitude;  // where the game stands: its biome gives the weather
    bool weather=true, fire=true, people=true, quests=true;
    sapience::Minds minds=sapience::Minds::automatic;   // always: a people even where the odds are poor
    int villages=0;                            // villages at the start; 0: as many as the land has room for (1..3)
    I historyYears=3;                          // game years the villages lived before you came
    float healPerS=8;                          // health the player regains a second (of 1000)
    living::Config world=[] { living::Config c; c.yearStart=.4f; return c; }();   // starts in late spring; worldM: half the side of your land
    realm::Config realm{};                     // finer knobs; the fields above win
    quest::Config quest{};

    // For saved games (Save.h): the game is built again from these. `realm` and `quest` come from your code.
    template<class A> void io(A& a) {
        a("seed",seed); a("densityPermille",densityPermille); a("latitudeTenths",latitudeTenths);
        a("weather",weather); a("fire",fire); a("people",people); a("quests",quests);
        a("minds",minds); a("villages",villages); a("historyYears",historyYears); a("healPerS",healPerS); a("world",world);
    }
};

// What the player can do. Everything but the ground deeds needs an animal within reach.
enum class Deed : std::uint8_t { feed, strike, scare, follow, stay, guard, breed, ride, pack, unpack, burn, plant, gift };
inline constexpr int kDeeds=13;
inline const char* name(Deed d) {
    static const char* n[]={"feed","strike","scare","follow","stay","guard","breed","ride","pack","unpack","burn","plant","gift"};
    return n[int(d)];
}

// Everything that happened since the last take(), raw, for a game's own rules and effects.
struct Happened {
    std::vector<living::Event> animals;
    std::vector<realm::Event> realm;
    std::vector<quest::Event> quests;
    std::vector<std::pair<Deed,std::string>> refused;   // a deed that could not be done, and why
    bool fell=false;                                    // the player's health ran out
};

// One line for the player.
enum class Topic : std::uint8_t { weather, fire, village, journal, task, goal, animal, danger, hint };
struct Notice { Topic topic=Topic::hint; std::string text; float x=0, z=0; bool placed=false; };

class Game {
public:
    // How the player and an animal of a species get on, for a HUD ("grazer: can be tamed, carries you at 9 m/s").
    struct Ride {
        bool tameable=false, rideable=false;
        float topMS=0;             // fastest with the rider
        float comfortKg=0;         // what it carries all day
    };

    // The planet is copied; `ground` is called on every step and must stay valid.
    Game(const Planet& planet,living::Ground ground,GameOptions o={})
        : planet_(planet), o_(std::move(o)), world_(config(planet_,o_.world),species(planet_,o_.densityPermille),std::move(ground),o_.seed) {
        biome::Planet bp;
        bp.env=planet_.env;
        const auto atlas=biome::atlas(bp);
        biome_=landscape::placeBiome(atlas,int(atlaspick::placeLatitude(o_.latitudeTenths,planet_.env.locked!=0)));
        if (biome_>=0) biomeKind_=atlas.biomes[std::size_t(biome_)].kind;
        const auto climate=biome_>=0 ? weather::climate(atlas,biome_) : weather::climate(planet_.env);
        const auto minds=o_.people ? o_.minds : sapience::Minds::never;
        const auto mind=settlement::awaken(plans(planet_),planet_.env,mix(1),minds,sapience::Stage::settler);

        auto rc=o_.realm;
        rc.weather=o_.weather; rc.fire=o_.fire; rc.people=o_.people;
        rc.culture=rc.culture && o_.people;
        rc.historyYears=o_.historyYears;
        rc.folk.startPeople=std::max<I>(rc.folk.startPeople,40);
        I canopy=0;
        for (const auto& p:planet_.plants) if (p.layer=="canopy") canopy=std::max(canopy,I(p.coverPermille));
        rc.coverPermille=planet_.plants.empty() ? 0 : canopy>0 ? 1000 : 500;
        // Villages stand where the player can go: on a small land one, not a ring of them beyond its edge.
        const I half=I(world_.config().worldM*1000.f);
        const I territory=settlement::Settlements(mind,planet_.env,rc.folk,0).territoryMm();
        const int room=half<=0 ? 3 : int(std::clamp<I>(half/territory,1,3));
        rc.startVillages=o_.villages>0 ? o_.villages : room;
        rc.villageSearchMm=half>0 ? std::min<I>(half*2/5,300000) : 300000;
        rc.villageAwayMm=std::max<I>(rc.villageAwayMm,half>0 ? std::min<I>(half*9/20,80000) : 80000);   // not on top of the player
        if (half>0) rc.folk.maxVillages=std::min(rc.folk.maxVillages,std::max(rc.startVillages,room));
        realm_=std::make_unique<realm::Realm>(world_,climate,mind,planet_.env,rc,mix(2));
        if (o_.quests) quests_=std::make_unique<quest::Quests>(*realm_,o_.quest,mix(3));
    }
    Game(const Game&)=delete;
    Game& operator=(const Game&)=delete;

    const Planet& planet() const { return planet_; }
    living::World& world() { return world_; }
    const living::World& world() const { return world_; }
    realm::Realm& realm() { return *realm_; }
    const realm::Realm& realm() const { return *realm_; }
    const quest::Quests* quests() const { return quests_.get(); }   // null when switched off
    const weather::Now& sky() const { return realm_->now(); }
    bool people() const { return realm_->people().present(); }
    int biome() const { return biome_; }                            // of biome::atlas; -1: the planet's mean climate
    const char* biomeName() const { return biome_>=0 ? biome::name(biomeKind_) : "flat climate"; }

    // The player after the last step: position as given, health as the world left it.
    const living::Player& player() const { return you_; }

    // One tick of living::World::kDt. `p`: where the player is now; its health is ignored, the game keeps it.
    void step(living::Player p) {
        if (first_) { first_=false; cap_=std::max(p.health,1.f); you_.health=cap_; }
        p.health=you_.health;
        you_=p;
        if (p.vx*p.vx+p.vz*p.vz>.01f) facing_=dmath::atan2(p.vz,p.vx);
        world_.setPlayer(you_);
        if (quests_) quest::Play{*realm_,*quests_}.step(); else realm_->step();
        for (auto& e:realm_->takeWorldEvents()) {
            if (e.kind==living::EventKind::refused)
                for (const Deed d:asked_) if (d==Deed::feed || d==Deed::ride || d==Deed::pack) { now_.refused.push_back({d,why(d,e)}); break; }
            now_.animals.push_back(e);
        }
        asked_.clear();
        for (auto& e:realm_->takeEvents()) now_.realm.push_back(std::move(e));
        if (quests_) for (auto& e:quests_->takeEvents()) now_.quests.push_back(std::move(e));
        you_.health=std::max(0.f,world_.player().health-float(realm_->damage()));
        if (you_.health<=0) { now_.fell=true; you_.health=cap_; }   // a game moves the player away: see Happened::fell
        else you_.health=std::min(cap_,you_.health+o_.healPerS*living::World::kDt);
        world_.setPlayer(you_);
    }

    void act(Deed d) {
        using K=living::CommandKind;
        const auto command=[&](living::Command c) { asked_.push_back(d); world_.command(c); };
        switch (d) {
            case Deed::feed: command({K::feed}); break;
            case Deed::strike: command({K::strike}); break;
            case Deed::scare: command({K::scare}); break;
            case Deed::follow: command({K::order,living::Order::follow}); break;
            case Deed::stay: command({K::order,living::Order::stay}); break;
            case Deed::guard: command({K::order,living::Order::guard}); break;
            case Deed::breed: command({K::breed}); break;
            case Deed::pack: case Deed::unpack: { living::Command c{K::pack}; c.massKg=d==Deed::pack ? 10.f : -10.f; command(c); break; }
            case Deed::ride:
                if (riding()) { command({K::dismount}); break; }
                if (!near(3)) { now_.refused.push_back({d,"no tamed animal beside you: feed a calm one until it trusts you"}); break; }
                command({K::ride});
                break;
            // The ground ahead of the player takes fire, the ground around takes seeds.
            case Deed::burn: realm_->act({realm::ActionKind::burn,0,you_.x+dmath::cos(facing_)*6,you_.z+dmath::sin(facing_)*6,0}); break;
            case Deed::plant: realm_->act({realm::ActionKind::plant,0,you_.x,you_.z,30}); break;
            case Deed::gift:
                if (float d2=0; !village(you_.x,you_.z,&d2) || d2>20) { now_.refused.push_back({d,"no village here to take a gift"}); break; }
                realm_->act({realm::ActionKind::gift,0,you_.x,you_.z,0});
                break;
        }
    }

    // ---------------------------------------------------------------- riding
    // The animal under the player, 0 on foot. A mounted player moves at most topSpeed().
    std::uint64_t riding() const { return world_.riding(); }
    float topSpeed() const { return world_.rideSpeed(); }
    // Height of the back a rider sits on above its feet, metres; 0 on foot.
    float saddle() const {
        for (const auto& c:world_.companions()) if (c.id==riding() && c.rider==0) {
            float scale=1;
            if (const auto* kept=world_.stock().find(c.kept)) scale=float(husbandry::lengthPermille(kept->genes[ecosystem::size]))*.001f;
            const auto& s=world_.species()[std::size_t(c.species)];
            return float(s.heightMm)*.00087f*scale;   // the back lies below the withers
        }
        return 0;
    }
    // A wild animal of planet().animals[species] under this player.
    Ride ride(int species) const {
        Ride r;
        const auto& s=world_.species().at(std::size_t(species));
        mount::Use u;
        u.gravityMg=world_.config().gravityMg;
        u.riderMg=I(you_.massKg*1e6f); u.riderLegMm=I(you_.legM*1000.f);
        const auto free=mount::capacity(s.body,u);
        u.loadMg=u.riderMg;
        const auto loaded=mount::capacity(s.body,u);
        r.tameable=s.present && s.reaction.tameTrust>0;
        r.rideable=r.tameable && free.rideable && loaded.topMmS>0;
        r.topMS=r.rideable ? float(loaded.topMmS)*.001f : 0;
        r.comfortKg=float(free.comfortMg)*1e-6f;
        return r;
    }

    // ---------------------------------------------------------------- places
    // The living village nearest to a point, its distance in metres; null: none.
    const settlement::Village* village(float x,float z,float* metres=nullptr) const {
        const settlement::Village* best=nullptr;
        float bd=0;
        for (const auto& v:realm_->people().villages()) {
            if (v.abandoned) continue;
            const float d=dmath::hypot(float(v.xMm)*.001f-x,float(v.zMm)*.001f-z);
            if (!best || d<bd) { best=&v; bd=d; }
        }
        if (metres) *metres=bd;
        return best;
    }

    // ---------------------------------------------------------------- what happened
    Happened take() { Happened h; std::swap(h,now_); return h; }

    // The same as lines for the player; routine events (one more hut, a herd that took fright) are left out.
    std::vector<Notice> notices(const Happened& h) const {
        std::vector<Notice> out;
        const auto say=[&](Topic t,std::string text,float x,float z) { out.push_back({t,std::move(text),x,z,true}); };
        for (const auto& [d,text]:h.refused) out.push_back({Topic::hint,text});
        if (h.fell) out.push_back({Topic::danger,"You fell"});
        for (const auto& e:h.animals) {
            const std::string who=called(e.species);
            using K=living::EventKind;
            switch (e.kind) {
                case K::tamed: say(Topic::animal,who+" is tame and follows you",e.x,e.z); break;
                case K::fed: say(Topic::animal,who+" eats from your hand",e.x,e.z); break;
                case K::killed: say(Topic::animal,"You killed "+who,e.x,e.z); break;
                case K::bitten: say(Topic::danger,who+" hurt you",e.x,e.z); break;
                case K::born: say(Topic::animal,"A young "+who+" is born",e.x,e.z); break;
                case K::mounted: say(Topic::animal,"You ride "+who,e.x,e.z); break;
                case K::dismounted: say(Topic::animal,"You get off "+who,e.x,e.z); break;
                case K::packed: say(Topic::animal,who+" takes the load",e.x,e.z); break;
                default: break;
            }
        }
        for (const auto& e:h.realm) realmLine(e,say);
        for (const auto& e:h.quests) {
            using K=quest::EventKind;
            say(e.kind==K::fact || e.kind==K::studied ? Topic::journal : e.kind==K::goal ? Topic::goal : Topic::task,e.text,e.x,e.z);
        }
        return out;
    }
    // The journal's field name of a species, else its niche.
    std::string called(int species) const {
        if (quests_) if (const auto* e=quests_->entry(species)) return e->name;
        return species>=0 && species<int(world_.species().size()) ? bodyplan::name(world_.species()[std::size_t(species)].niche) : "animal";
    }

    // ---------------------------------------------------------------- saves and checks
    // A saved game that outlives an SDK update (Save.h, docs/saves.md): writer.add("setup",game.options());
    // writer.add("game",game); later file.get("setup",options), a Game of the saved reply and options, and
    // file.load("game",game).
    const GameOptions& options() const { return o_; }
    template<class A> void io(A& a) {
        a("realm",*realm_);
        if (quests_) a("quests",*quests_);
        a("x",you_.x); a("y",you_.y); a("z",you_.z); a("vx",you_.vx); a("vz",you_.vz); a("crouch",you_.crouch);
        a("health",you_.health); a("massKg",you_.massKg); a("legM",you_.legM); a("active",you_.active);
        a("facing",facing_); a("fullHealth",cap_); a("untouched",first_);
    }
    bool settle() {
        now_={}; asked_.clear();
        if (quests_) quests_->takeEvents();
        return realm_->settle();
    }

    // For the same build only (rollback, a quick retry). The whole game (herds, companions, weather, fire,
    // villages, quests, the player). restore() goes into
    // a Game built with the same planet, ground and options.
    snap::Bytes snapshot() const {
        snap::Out a;
        a(quests_ ? quest::Play{*realm_,*quests_}.snapshot() : realm_->snapshot());
        const_cast<Game*>(this)->own(a);
        return std::move(a.b);
    }
    bool restore(const snap::Bytes& b) {
        snap::In a{b};
        snap::Bytes inner;
        a(inner);
        if (!a.ok || !(quests_ ? quest::Play{*realm_,*quests_}.restore(inner) : realm_->restore(inner))) return false;
        own(a);
        now_={}; asked_.clear();
        return a.ok && a.at==b.size();
    }
    std::uint64_t digest() const { return quests_ ? quest::Play{*realm_,*quests_}.digest() : realm_->digest(); }

private:
    std::uint64_t mix(std::uint64_t salt) const { return settlement::detail::mix(o_.seed^salt*0x9e3779b97f4a7c15ULL); }
    template<class A> void own(A& a) {
        a(you_.x); a(you_.y); a(you_.z); a(you_.vx); a(you_.vz); a(you_.crouch); a(you_.health); a(you_.massKg); a(you_.legM); a(you_.active);
        a(facing_); a(cap_); a(first_);
    }
    // One plan per niche for the people's origin: of several species of a niche the cleverest.
    static std::array<bodyplan::Plan,5> plans(const Planet& p) {
        std::array<bodyplan::Plan,5> out;
        std::array<I,5> best;
        best.fill(-1);
        for (auto n:bodyplan::niches) { out[std::size_t(n)].niche=n; out[std::size_t(n)].viable=false; }
        for (const auto& a:p.animals) {
            const auto k=std::size_t(a.plan.niche);
            const I wits=a.plan.viable ? sapience::potential(a.plan,p.env,int(k)).total : -1;
            if (wits>best[k]) { best[k]=wits; out[k]=a.plan; }
        }
        return out;
    }
    bool near(float metres) const {
        for (const auto& c:world_.companions()) if (c.owner==0 && dmath::hypot(c.x-you_.x,c.z-you_.z)<metres) return true;
        return false;
    }
    std::string why(Deed d,const living::Event& e) const {
        const std::string who=called(e.species);
        if (d==Deed::ride) {
            const auto r=ride(e.species);
            char line[160];
            std::snprintf(line,sizeof line,"%s cannot carry you: it bears %.0f kg on this planet, you weigh %.0f",who.c_str(),double(r.comfortKg),double(you_.massKg));
            return line;
        }
        if (d==Deed::pack) return who+" cannot carry more";
        const auto& s=world_.species()[std::size_t(e.species)];
        if (d==Deed::feed && s.reaction.tameTrust<=0) return who+" cannot be tamed";
        return who+" does not take it: wait until it is calm";
    }
    template<class Say> void realmLine(const realm::Event& e,const Say& say) const {
        using K=realm::EventKind;
        switch (e.kind) {
            case K::storm: say(Topic::weather,"A thunderstorm breaks",e.x,e.z); break;
            case K::stormOver: say(Topic::weather,"The storm has passed",e.x,e.z); break;
            case K::flood: say(Topic::weather,"The water rises over the lowlands",e.x,e.z); break;
            case K::floodOver: say(Topic::weather,"The flood drains away",e.x,e.z); break;
            case K::drought: say(Topic::weather,"Drought: the plants wither",e.x,e.z); break;
            case K::droughtOver: say(Topic::weather,"The drought is over",e.x,e.z); break;
            case K::catastrophe: say(Topic::weather,std::string("Catastrophe: ")+history::name(history::Kind(e.value)),e.x,e.z); break;
            case K::catastropheOver: say(Topic::weather,std::string("It is over: ")+history::name(history::Kind(e.value)),e.x,e.z); break;
            case K::fireStarted: say(Topic::fire,std::string("Fire: ")+wildfire::name(wildfire::Cause(e.value)),e.x,e.z); break;
            case K::fireOut: say(Topic::fire,"The fire is out",e.x,e.z); break;
            case K::consequence: say(Topic::village,realm_->consequences().at(std::size_t(e.consequence)).text,e.x,e.z); break;
            case K::attack: say(Topic::danger,"The villagers attack you",e.x,e.z); break;
            case K::culture: say(Topic::village,culture::Culture::describe(e.culture),e.x,e.z); break;
            case K::strike: break;   // for the renderer
            case K::village: {
                using V=settlement::EventKind;
                const char* text=nullptr;
                switch (e.village.kind) {
                    case V::founded: text="A village is founded"; break;
                    case V::famine: text="The village starves"; break;
                    case V::moved: text="The village moves to higher ground"; break;
                    case V::burnt: text="Huts of the village burn"; break;
                    case V::festival: text="The village holds its festival"; break;
                    case V::hostile: text="The village is hostile to you now: bring gifts"; break;
                    case V::friendly: text="The village is your friend"; break;
                    case V::abandoned: text="The village is abandoned"; break;
                    default: break;   // growth, new huts and eras: realm().people() has them
                }
                if (text) say(Topic::village,text,e.x,e.z);
                break;
            }
        }
    }

    Planet planet_;
    GameOptions o_;
    living::World world_;
    std::unique_ptr<realm::Realm> realm_;
    std::unique_ptr<quest::Quests> quests_;
    int biome_=-1;
    biome::Kind biomeKind_{};
    living::Player you_{};
    float facing_=0, cap_=1000;
    bool first_=true;
    std::vector<Deed> asked_;   // commands of this tick, to explain a refusal
    Happened now_;
};

} // namespace aiverse::genesis::kit
