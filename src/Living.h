#pragma once
// GENESIS living world: the planet's animals at game scale.
//
// The ecosystem (Ecosystem.h) keeps a few dozen individuals with real genomes; a game wants
// thousands of animals over kilometres, a player who walks among them and a frame budget.
// This header is that layer. It is renderer-free and engine-free (a ground callback is the
// only link to terrain), so a game, the demo scene and the headless check share it.
//
//   Species    one niche of the planet: body plan, behaviour (Behavior.h), how many per km²,
//              group size and how it reacts to a player. Integer derivation, both numeric modes.
//   Regions    the map is cut into square regions. A region near the focus (the player) is
//              loaded: its herds are generated from (world seed, region) and its ledger (kills,
//              tamed animals, regrowth), so leaving and coming back gives the same animals.
//   Tiers      every loaded herd is simulated at one of two levels, picked by its distance
//              to the focus with hysteresis and a per-tick promotion budget:
//                warm  the herd is one point on a seeded wander path; members are formation
//                      slots around it (no per-animal work, just a pose when drawn)
//                hot   every member is an agent: steering, cohesion, flight, chase, taming
//              Unloaded regions cost nothing; their herds are a pure function of time.
//   Player     every hot animal reacts to the player from its own plan: flight distance from
//              body mass and prey status (larger prey flee earlier), stance (running is
//              alarming, crouching is not), trust from feeding (habituation, then taming:
//              follow, stay, guard), predators that stalk and attack a lone weak player, and
//              animals the player hunts (killed members stay dead in the region ledger until
//              the herd regrows them).
//   LOD        collect() returns one Instance per visible animal with a render LOD chosen
//              by projected size (full skinned, baked crowd animation, rigid low poly,
//              impostor), ready to be bucketed for instanced draws.
//
// Model limitations, explicit on purpose:
// - Population numbers are a game density (Damuth's law shape, M^-3/4, times a density
//   scale), not the ecosystem's ledger; genomes are sampled from the ecosystem's lines.
// - Hot predators kill prey and the player can kill animals; deaths regrow after
//   Config::regrowS. There is no energy budget per animal and no collisions between animals.
// - Terrain is a height function: no obstacles, no navmesh. Swimmers stay where the
//   water is deeper than 1.5 m, walkers on land; flyers ignore terrain except their height.
//   Hot walkers read the slope ahead (Traverse.h): they leap gullies and ledges, climb what is
//   too steep to walk, go round what is too steep to climb and dig where the soil is deep. Warm
//   herds keep to their paths whatever the slope.
#include "Behavior.h"
#include "BodyPlan.h"
#include "Genome.h"
#include "Husbandry.h"
#include "Mount.h"
#include "Traverse.h"
#include "Valid.h"
#include "Ecology.h"
#include "Memory.h"
#include "Social.h"
#include "LivingCrowd.h"
#include "DetMath.h"
#include "Snapshot.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::living {
namespace dmath=aiverse::genesis::dmath;   // libm-free math: the state is the same on every OS (Sync.h)
using I=std::int64_t;
using bodyplan::Niche;

// ---------------------------------------------------------------- species (integer)

// How an animal of a plan reacts to a person-sized player. Integer, from the plan and
// its behaviour only, so it is identical in both numeric modes.
struct Reaction {
    I flightMm=0;        // flight initiation distance from a walking player (0: ignores players)
    I alertMm=0;         // starts watching the player from here
    I tameTrust=0;       // trust needed to tame (0: cannot be tamed)
    I trustPerFeed=0;    // trust one accepted feeding gives
    I scareLoss=0;       // trust lost when the player strikes or charges
    I attackMm=0;        // predators: attacks a player closer than this (0: never)
    I stalkMm=0;         // predators: starts stalking a lone player within this
    I biteDamage=0;      // predators: damage of one bite, player health 1000
    I fleeMs=0;          // how long panic lasts after the threat is gone
};

// Fourth root of a mass ratio to 1 kg, in permille (integer).
inline I massRoot4(I massMg) {
    const I r2=bodyplan::isqrt(std::clamp<I>(massMg,1,I(1)<<40));     // sqrt(mg)
    const I r4=bodyplan::isqrt(r2*1000000);                              // sqrt(sqrt(mg)) * 1000
    return r4*1000/31623;                                                // 1 kg = 1e6 mg -> 1000
}

inline Reaction react(const bodyplan::Plan& p,const behavior::Params& b,I playerMassMg=75000000) {
    Reaction r;
    if (!p.viable || !b.present) return r;
    const I m4=massRoot4(p.massMg);           // 1 kg: 1000, 70 kg: 2893, 0.4 kg: 795, 80 mg: 95
    const bool predator=p.niche==Niche::predator;
    const bool social=b.groupMm>0;
    // Flight distance: 12 m per kg^(1/4) for prey (deer ~35 m, crow ~10 m, beetle ~1 m), a predator
    // gives way at half that; never beyond what it can sense.
    I fid=12*m4;
    if (predator) fid/=2;
    if (p.niche==Niche::swimmer) fid=fid*2/3;   // water muffles a walker
    r.flightMm=std::clamp<I>(std::min(fid,std::max<I>(b.senseMm,1000)),300,150000);
    r.alertMm=std::max<I>(r.flightMm*3/2,std::min<I>(r.flightMm*2,b.senseMm));
    r.fleeMs=std::clamp<I>(b.enduranceMs,2000,20000);
    // Taming: warm-blooded animals that live in groups are the easiest (dogs, horses); solitary,
    // cold-blooded and exoskeletal ones are harder or impossible, predators need more trust.
    const bool warm=p.thermo==bodyplan::Thermo::endotherm;
    if (p.skeleton==bodyplan::Skeleton::exo || p.niche==Niche::swimmer) r.tameTrust=0;
    else {
        I t=600;
        if (!social) t=t*13/10;
        if (!warm) t=t*3/2;
        if (predator) t=t*2;
        // Big animals take longer to trust a small player.
        t=t*std::clamp<I>(m4*1000/std::max<I>(massRoot4(playerMassMg),1),500,2500)/1000;
        r.tameTrust=std::clamp<I>(t,300,3000);
        r.trustPerFeed=predator ? 100 : 150;
        r.scareLoss=r.tameTrust/2;
    }
    if (predator) {
        // A predator takes on a player only if it is not much lighter than one (a pack counts
        // together in the game layer); ambushers strike from closer.
        const bool pursuit=b.tactic==behavior::Tactic::pursue;
        if (p.massMg*4>=playerMassMg) {
            r.stalkMm=std::max<I>(b.senseMm*(pursuit ? 1 : 1)/2,10000);
            r.attackMm=std::max<I>(p.lengthMm*(pursuit ? 3 : 2),1500);
            r.biteDamage=std::clamp<I>(m4/20,10,250);
        }
    }
    return r;
}

// One niche population of the planet, as the living world uses it.
struct Species {
    Niche niche=Niche::grazer;
    bool present=false;
    behavior::Params behave{};
    Reaction reaction{};
    I lengthMm=1000, heightMm=1000, massMg=1000000;
    I perKm2=0;            // animals per square kilometre of their habitat
    I groupMin=1, groupMax=1;
    social::Params social{};   // mating, care, hierarchy, territory (Social.h)
    memory::Params memory{};   // how long it remembers the player and dangerous places (Memory.h)
    I yearDays=365;            // planet days per year: social periods are in days
    std::vector<ecosystem::Genome> lines;  // gene lines to sample members from (may be empty)
    mount::Body body{};    // what it carries and pulls (Mount.h), for companions
    traverse::Body terrain{};  // what it walks up, leaps, climbs and where it digs (Traverse.h)
};

// Animals per km² from body mass (Damuth: D ~ M^-3/4) times a game density scale
// (permille, 1000 = the default world). Herbivores are the base, predators about a tenth of
// their prey's numbers by mass, flyers and swimmers in flocks and schools, crawlers capped.
inline I density(const bodyplan::Plan& p,I scalePermille) {
    if (!p.viable) return 0;
    const I m4=std::max<I>(massRoot4(p.massMg),1);       // kg^(1/4) * 1000
    const I m34=m4*m4/1000*m4/1000;                       // kg^(3/4) * 1000
    // A game world is far denser than nature (Damuth gives ~16 deer per km^2): 70 kg -> ~1650.
    I d=40000*1000/std::max<I>(m34,30);
    switch (p.niche) {
        case Niche::grazer: break;
        case Niche::predator: d=d/20; break;              // wolf ~150 per km^2, a tenth of the herds
        case Niche::flyer: d=d/40; break;                 // crow ~2000 per km^2 in flocks
        case Niche::swimmer: d=d/10; break;
        case Niche::crawler: d=std::min<I>(d/4000,400); break;
    }
    return std::clamp<I>(d*scalePermille/1000,0,20000);
}

// gravityMg: the planet the plan was built for (mounts: what it carries there and elsewhere).
// seasonPermille and yearDays: the planet's seasons where the species lives (Social.h).
inline Species species(const bodyplan::Plan& p,const behavior::Params& b,I scalePermille=1000,I gravityMg=1000,I seasonPermille=1000,I yearDays=365) {
    Species s;
    s.body=mount::body(p,gravityMg);
    s.terrain=traverse::body(p,gravityMg);
    s.niche=p.niche;
    s.present=p.viable && b.present;
    s.behave=b;
    s.reaction=react(p,b);
    s.lengthMm=std::max<I>(p.lengthMm,10);
    s.heightMm=std::max<I>(p.legMm+p.depthMm,10);
    s.massMg=p.massMg;
    s.perKm2=s.present ? density(p,scalePermille) : 0;
    switch (p.niche) {
        case Niche::grazer: s.groupMin=4; s.groupMax=b.groupMm>0 ? 32 : 6; break;
        case Niche::predator: s.groupMin=1; s.groupMax=b.tactic==behavior::Tactic::pursue ? 5 : 1; break;
        case Niche::flyer: s.groupMin=3; s.groupMax=12; break;
        case Niche::swimmer: s.groupMin=6; s.groupMax=24; break;
        case Niche::crawler: s.groupMin=3; s.groupMax=10; break;
    }
    s.yearDays=std::max<I>(yearDays,1);
    s.memory=memory::derive(p,b);
    s.social=social::derive(p,b,seasonPermille,s.yearDays,s.perKm2*2000/std::max<I>(s.groupMin+s.groupMax,1));
    return s;
}

// Integer summary of a species table: CTest compares it across numeric modes.
inline std::string describe(const std::vector<Species>& all) {
    std::string out;
    char line[320];
    for (const auto& s:all) {
        const auto& r=s.reaction;
        std::snprintf(line,sizeof line,"%s mass=%lldg present=%d perKm2=%lld group=%lld-%lld flight=%lld alert=%lld tame=%lld feed=%lld "
            "stalk=%lld attack=%lld bite=%lld flee=%lld\n",bodyplan::name(s.niche),(long long)(s.massMg/1000),int(s.present),(long long)s.perKm2,
            (long long)s.groupMin,(long long)s.groupMax,(long long)r.flightMm,(long long)r.alertMm,(long long)r.tameTrust,
            (long long)r.trustPerFeed,(long long)r.stalkMm,(long long)r.attackMm,(long long)r.biteDamage,(long long)r.fleeMs);
        out+=line;
        out+="  social "+social::describe(s.social)+"\n";
        out+="  memory "+memory::describe(s.memory)+"\n";
        out+="  terrain "+traverse::describe(s.terrain)+"\n";
    }
    return out;
}

// ---------------------------------------------------------------- world (float presentation)

struct Ground {
    std::function<float(float,float)> height;   // metres, terrain height at x,z
    float sea=-1e9f;                             // sea level, metres
    // Optional food-web intake at a site (mg dry matter/m²/year scaled by season).
    // Same immutable landscape on all peers. Empty preserves single-climate games.
    std::function<I(float,float,I)> forage;      // x, z, year phase in thousandths
    // Static share of eligible herds that settle here (permille). Like
    // height, this must be the same on every load and on every peer.
    std::function<I(Niche,float,float)> settlement;
    // Optional visual identity of the original site, independent of migration.
    std::function<int(float,float)> biome;
    // Optional depth of loose soil, 0..1000 (rock or ice: 0). Empty: read off the relief
    // (traverse::soil). The same on every peer, like height.
    std::function<I(float,float)> soil;
};

struct Config {
    float regionM=64;         // side of a region
    bool ecology=true;        // plants, grazers and predators keep a balance per cell (Ecology.h)
    float ecoCellM=128;       // side of an ecology cell
    I productivityPermille=1000;   // the planet's plant productivity (bodyplan factors, Earth 1000)
    float loadM=420;          // regions whose centre is within this are loaded
    float unloadM=520;        // and unloaded beyond this (hysteresis)
    float hotM=110;           // herds closer than this become per-animal agents
    float coolM=140;          // and fall back to formation beyond this
    float worldM=0;           // half-size of the world square (0: unbounded)
    int promotePerTick=4;     // herds turned into agents per tick (streaming budget)
    int maxAgents=1<<30;      // hot agents at most (quality profiles, src/Quality.h); nearest herds first
    float crowdM=0;           // warm herds closer than this move member by member (LivingCrowd.h); 0: rigid formations
    float alarmM=150;         // a panic alarms warm crowd herds this close to the panicking animal (sight of a bolting herd)
    int loadPerTick=6;        // regions generated per tick
    float regrowS=600;        // a killed or lost member is back after this
    I gravityMg=1000;         // surface gravity of the world (mounts and loads)
    float yearS=3600;         // one planet year in game seconds (social periods scale with it)
    float yearStart=0;        // year phase at time 0, from midwinter (0..1)

    // For saved games (Save.h): the world keeps its settings when a later SDK has other defaults.
    template<class A> void io(A& a) {
        a("regionM",regionM); a("ecology",ecology); a("ecoCellM",ecoCellM); a("productivityPermille",productivityPermille);
        a("loadM",loadM); a("unloadM",unloadM); a("hotM",hotM); a("coolM",coolM); a("worldM",worldM);
        a("promotePerTick",promotePerTick); a("maxAgents",maxAgents); a("crowdM",crowdM); a("alarmM",alarmM);
        a("loadPerTick",loadPerTick); a("regrowS",regrowS); a("gravityMg",gravityMg); a("yearS",yearS); a("yearStart",yearStart);
    }
};

enum class Tier : std::uint8_t { warm, hot };
// display: sparring in the rut, song, posturing at an intruder; defend: a parent running at a
// predator after its young; charge: a rut male or a parent rushing the player (append-only).
enum class Act : std::uint8_t { calm, alert, flee, curious, follow, stay, guard, stalk, attack, dead, display, defend, charge };
inline const char* name(Act a) {
    static const char* n[]={"calm","alert","flee","curious","follow","stay","guard","stalk","attack","dead","display","defend","charge"};
    return n[int(a)];
}
enum class Stance : std::uint8_t { still, walk, run, crouch };
enum class Order : std::uint8_t { follow, stay, guard };

struct Player {
    float x=0, y=0, z=0;
    float vx=0, vz=0;          // m/s, the stance follows from speed when not crouching
    bool crouch=false;
    float health=1000;
    float massKg=75;           // a rider's mass (mounts)
    float legM=.9f;
    bool active=true;          // false: animals ignore the player (spectator camera)
};

// breed: the two nearest companions of one species and opposite sex within reach raise a young one.
// ride: climb on the nearest companion that can carry the player; dismount: get off.
// pack: put massKg on the nearest companion (negative takes it off).
enum class CommandKind : std::uint8_t { feed, strike, order, scare, breed, ride, dismount, pack };
// player: who gives it (multiplayer); only feed, strike and scare are taken from players other than 0.
struct Command { CommandKind kind=CommandKind::feed; Order order=Order::follow; float reachM=2.5f; float massKg=0; int player=0; };

enum class EventKind : std::uint8_t { alarmed, fled, fed, tamed, ordered, killed, preyed, bitten, refused, born, mounted, dismounted, packed,
                                      display, defended, charged };
struct Event { EventKind kind{}; std::uint64_t animal=0; int species=0; float x=0, z=0; float scale=1; };   // scale: the animal's size from its genes
inline const char* name(EventKind k) {
    static const char* n[]={"alarmed","fled","fed","tamed","ordered","killed","preyed","bitten","refused","born","mounted","dismounted","packed",
                            "display","defended","charged"};
    return n[int(k)];
}

// One drawable animal.
struct Instance {
    std::uint64_t id=0;     // stable: herd id and member
    std::uint16_t species=0, line=0;
    std::uint8_t lod=0;     // 0 full, 1 crowd (baked animation), 2 rigid low poly, 3 impostor
    Act act=Act::calm;
    bool male=false, young=false, leader=false;
    float x=0, y=0, z=0, yaw=0, scale=1;
    float speed=0, phase=0; // m/s and the stride or beat phase in [0,1)
    float px=0;             // projected height in pixels (collect()), for LOD and mesh residency
    int biome=-1;           // natal biome, presentation only (-1: no local model)
    // How it moves over the ground (Traverse.h). A leap runs through motionT 0..1 crouch and push,
    // 1..2 in the air, 2..3 landing; y follows the line from take-off to landing and `hop` is the
    // height above it (the Jump clip has that arc in it: add hop only to bodies without the clip).
    traverse::Motion motion=traverse::Motion::gait;
    // `motion` is animate::Action by value.
    float motionT=0, hop=0;
    float grade=0;          // rise over run along the heading while climbing or digging
};

// What the camera sees: position, vertical field of view and viewport height decide the
// projected size of an animal; optional view-projection matrix (column-major) culls.
struct View {
    float x=0, y=0, z=0;
    float fovY=0.9f;
    float heightPx=720;
    const float* viewProj=nullptr;
    std::array<float,4> lodPx{140,40,10,2};   // projected height for LOD 0,1,2,3; below the last: not drawn
    int maxDrawn=0;                            // > 0: keep only the animals largest on screen
};

struct Stats {
    I regions=0, herds=0, hotHerds=0, agents=0, animals=0;   // loaded now
    I generated=0, unloaded=0, promoted=0, demoted=0;          // totals
    I kills=0, preyed=0, tamed=0, bites=0, alarms=0;
    I leaps=0, climbs=0, digs=0;                               // bouts started (Traverse.h)
    I young=0, displays=0, defended=0, charges=0, births=0;   // young loaded now, the rest totals
    I drawn=0;
    std::array<I,4> lod{};
    I crowdHerds=0, crowdMembers=0, crowdAlarms=0;   // warm herds moving member by member, this tick
    bool crowdGpu=false;                             // the last crowd step's answer came from the host's solver
    double tickUs=0, collectUs=0, crowdUs=0;
};

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33; return x;
}
inline std::uint64_t key(int cx,int cz) { return (std::uint64_t(std::uint32_t(cx))<<32)|std::uint32_t(cz); }
inline float unit(std::uint64_t h) { return float(h>>40)*(1.f/16777216.f); }
inline float wrap(float a) {
    constexpr float tau=6.2831853f;
    a=std::fmod(a+3.14159265f,tau);
    if (a<0) a+=tau;
    return a-3.14159265f;
}
} // namespace detail

class World {
public:
    static constexpr float kDt=1.f/30.f;

    World(Config c,std::vector<Species> s,Ground g,std::uint64_t seed) : cfg_(c), sp_(std::move(s)), ground_(std::move(g)), seed_(seed),
        stock_(detail::mix(seed^0x6b79a38fd52c4e11ULL)), harvest_(sp_.size()) {
        if (!ground_.height) ground_.height=[](float,float) { return 0.f; };
        for (int i=0;i<int(sp_.size());++i) {
            if (grazers_<0 && sp_[i].niche==Niche::grazer) grazers_=i;
            if (predators_<0 && sp_[i].niche==Niche::predator) predators_=i;
        }
        const bool hasG=grazers_>=0 && sp_[grazers_].present && sp_[grazers_].perKm2>0;
        const bool hasP=predators_>=0 && sp_[predators_].present && sp_[predators_].perKm2>0;
        eco_=ecology::Map(ecology::derive(cfg_.productivityPermille,hasG ? sp_[grazers_].massMg : 1,hasP ? sp_[predators_].massMg : 1,hasG && cfg_.ecology,hasP),
                          I(cfg_.ecoCellM*1000.f));
    }

    // ------------------------------------------------ ecology (Ecology.h)
    const ecology::Map& ecology() const { return eco_; }
    // Vegetation at a point relative to the balance (1: as the planet grows it, 0: grazed bare).
    float vegetation(float x,float z) const {
        if (!eco_.params().present) return 1;
        return float(eco_.at(I(x*1000.f),I(z*1000.f)).v)/float(ecology::kV0);
    }
    // Grazers and predators at a point relative to their balanced density.
    float grazersAt(float x,float z) const { return float(eco_.at(I(x*1000.f),I(z*1000.f)).g)*1e-6f; }
    float predatorsAt(float x,float z) const { return float(eco_.at(I(x*1000.f),I(z*1000.f)).p)*1e-6f; }
    // Take away a share (permille) of plants 'v', grazers 'g' or predators 'p' within a radius:
    // a cull, a poisoning, a fire. The herds follow at their next census.
    void cull(char what,float x,float z,float radiusM,I permille) {
        eco_.cull(I(x*1000.f),I(z*1000.f),I(radiusM*1000.f),what,permille);
        census();
    }

    // One ecology cell at a point (Realm.h): take a share of plants 'v', grazers 'g' or predators 'p'
    // (permille), or plant: add a share of the plant capacity to 'v' (Ecology.h Map::cullCell / grow).
    void cullCell(char what,float x,float z,I permille) { eco_.cullCell(I(x*1000.f),I(z*1000.f),what,permille); census(); }
    void plant(float x,float z,float radiusM,I permille) { eco_.grow(I(x*1000.f),I(z*1000.f),I(radiusM*1000.f),permille); census(); }

    // A hazard at (x, z): a fire front, a lightning strike, rising water, an eruption (Realm.h).
    // Hot animals within the radius flee from it, warm herds there take fright, and the place is
    // remembered as dangerous (Memory.h marks). Flyers above it are not bothered.
    void hazard(float x,float z,float radiusM,I fearPermille=300) {
        const float r2=radiusM*radiusM;
        for (auto& g:agents_) {
            if (!g.live || g.act==Act::dead || sp_[std::size_t(g.species)].niche==Niche::flyer) continue;
            if ((g.x-x)*(g.x-x)+(g.z-z)*(g.z-z)>r2) continue;
            if (g.act!=Act::flee) ++stats_.alarms;
            g.act=Act::flee; g.panic=std::max(g.panic,std::max(float(sp_[std::size_t(g.species)].reaction.fleeMs)*.001f,3.f));
            g.tx=x; g.tz=z; g.target=-1; g.hunting=false;
        }
        const double t=time();
        for (auto& h:herds_) {
            if (!h.loaded || h.tier!=Tier::warm) continue;
            float cx,cz; pathAt(h,t,cx,cz);
            if ((cx-x)*(cx-x)+(cz-z)*(cz-z)>r2) continue;
            frighten(h,fearPermille);
        }
        alarmNear(x,z,x,z);
        markDanger(x,z,float(std::clamp<I>(fearPermille,0,2000))*.001f,false);
    }
    // Water standing on the lowlands above the sea (Weather.h flood): walkers keep out of it.
    void setFlood(float metres) { flood_=std::max(metres,0.f); }
    float flood() const { return flood_; }
    float water() const { return ground_.sea+flood_; }

    const Config& config() const { return cfg_; }
    const std::vector<Species>& species() const { return sp_; }
    const Stats& stats() const { return stats_; }
    const Player& player(int i=0) const { return players_.at(std::size_t(i)); }
    int players() const { return int(players_.size()); }
    double time() const { return double(tick_)*kDt; }
    std::vector<Event> takeEvents() { std::vector<Event> e; e.swap(events_); return e; }
    float height(float x,float z) const { return ground_.height(x,z); }
    float sea() const { return ground_.sea; }

    // Players: one by default; a multiplayer session (Sync.h) has one per peer. Every hot animal
    // reacts to its nearest active player; regions and tiers follow all of them. Every companion
    // has an owner: taming, orders, breeding, riding and packs act on the player's own animals.
    // Dropping players hands their companions to player 0 and dismounts their riders.
    void setPlayers(int n) {
        players_.resize(std::size_t(std::clamp(n,1,64)));
        for (int a:companions_) {
            auto& g=agents_[a];
            if (g.owner>=int(players_.size())) g.owner=0;
            if (g.rider>=int(players_.size())) g.rider=-1;
        }
    }
    // Positions are kept inside the land (valid::kFarM, 1000 km) and every number finite, so one
    // broken value from a game or a peer cannot spread through the world.
    void setPlayer(const Player& p) { setPlayer(0,p); }
    void setPlayer(int i,const Player& p) {
        auto& q=players_.at(std::size_t(i));
        q=p;
        auto keep=[](float& f,float limit,float otherwise=0) { f=std::isfinite(f) ? std::clamp(f,-limit,limit) : otherwise; };
        keep(q.x,valid::kFarM); keep(q.z,valid::kFarM); keep(q.y,valid::kFarM);
        keep(q.vx,1.0e5f); keep(q.vz,1.0e5f); keep(q.health,1.0e6f); keep(q.massKg,1.0e6f,75); keep(q.legM,1.0e3f,.9f);
    }
    // Year phase from midwinter (0..1) and the species' social windows at this moment.
    float yearPhase() const { return yearPhaseAt(time()); }
    bool mating(int species) const { const auto& o=sp_[std::size_t(species)].social; return o.present && window(o.matingStart,o.matingLength,yearPhase()); }
    bool birthing(int species) const { const auto& o=sp_[std::size_t(species)].social; return o.present && window(o.birthStart,o.birthLength,yearPhase()); }
    // Home (territory centre) of every loaded herd of a species, for tests and debug drawing.
    std::vector<std::array<float,2>> homes(int species) const {
        std::vector<std::array<float,2>> out;
        for (const auto& h:herds_) if (h.loaded && h.species==species) out.push_back({h.homeX,h.homeZ});
        return out;
    }
    // Crowd step on another device: the host's solver gets every crowd member of the tick and returns
    // the next states, which must equal crowd::step's (the GPU twin is bit-exact). false: CPU this tick.
    using CrowdSolver=std::function<bool(const crowd::Batch&,std::vector<crowd::State>&)>;
    void setCrowdSolver(CrowdSolver s) { solver_=std::move(s); }
    // A command with an unknown kind, a player who is not here or a broken number does nothing.
    void command(const Command& c) {
        if (valid(c)) commands_.push_back(c);
    }

    void step() {
        const auto t0=clock();
        stream();
        tierHerds();
        applyCommands();
        updateAgents();
        crowdStep();
        ecoTick();
        ++tick_;
        stats_.tickUs=(clock()-t0)*1e6;
        count();
    }

    // Drawable animals for a view. Hot agents give their own pose, warm herds their slots.
    void collect(const View& v,std::vector<Instance>& out) {
        const auto t0=clock();
        out.clear();
        px_.clear();
        stats_.lod={};
        const float focal=v.heightPx*.5f/dmath::tan(v.fovY*.5f);
        auto push=[&](Instance in,float h,bool warm=false) {
            const float dx=in.x-v.x, dy=in.y-v.y, dz=in.z-v.z;
            const float d=std::sqrt(dx*dx+dy*dy+dz*dz)+1e-3f;
            if (v.viewProj && !inFrustum(v.viewProj,in.x,in.y+h*.5f,in.z,h)) return;
            const float px=h*focal/d;
            int lod=4;
            for (int k=0;k<4;++k) if (px>=v.lodPx[k]) { lod=k; break; }
            if (lod>3) return;
            if (warm && lod<3) onSlope(in);
            in.lod=std::uint8_t(lod);
            in.px=px;
            out.push_back(in);
            px_.push_back(px);
        };
        for (auto& h:herds_) {
            if (!h.loaded) continue;
            const auto& s=sp_[h.species];
            const float hM=float(s.heightMm)*.001f;
            if (h.tier==Tier::hot) {
                for (int a:h.agents) { if (a<0) continue; const auto& g=agents_[a]; if (g.act!=Act::dead) push(instance(g),hM*g.scale); }
                continue;
            }
            // Whole-herd culling first: too small to see or outside the view.
            float cx,cz;
            pathAt(h,time(),cx,cz);
            const auto& b=s.behave;
            const float spread=std::max(float(b.spacingMm)*.001f,float(s.lengthMm)*.0012f)*std::sqrt(float(h.size)+.5f)*1.1f+1.f;
            const float cy=placeY(h.species,cx,cz,h.altitude);
            const float dc=std::max(dmath::hypot(cx-v.x,cz-v.z)-spread,.1f);
            if (hM*1.4f*focal/dc<v.lodPx[3]) continue;
            if (v.viewProj && !inFrustum(v.viewProj,cx,cy,cz,spread+hM)) continue;
            const Frame f{cx,cz,pathHeading(h,time()),pathSpeed(h,time())};
            for (int m=0;m<h.size;++m) {
                if (h.gone(m,time(),cfg_.regrowS)) continue;
                const auto w=who(h,m,time());
                if (!w.present) continue;
                const auto in=slotInstance(h,m,&f,&w);
                push(in,hM*in.scale,true);
            }
        }
        for (int a:companions_) push(instance(agents_[a]),float(sp_[agents_[a].species].heightMm)*.001f*agents_[a].scale);
        if (v.maxDrawn>0 && int(out.size())>v.maxDrawn) {
            // Over the budget: the animals largest on screen stay, in their collected order.
            std::vector<float> cut(px_);
            std::nth_element(cut.begin(),cut.begin()+(v.maxDrawn-1),cut.end(),std::greater<float>());
            const float edge=cut[std::size_t(v.maxDrawn-1)];
            int keepAtEdge=v.maxDrawn-int(std::count_if(px_.begin(),px_.end(),[&](float p) { return p>edge; }));
            std::size_t w=0;
            for (std::size_t i=0;i<out.size();++i)
                if (px_[i]>edge || (px_[i]==edge && keepAtEdge-->0)) out[w++]=out[i];
            out.resize(w);
        }
        for (const auto& in:out) ++stats_.lod[in.lod];
        stats_.drawn=I(out.size());
        stats_.collectUs=(clock()-t0)*1e6;
    }

    // Tamed and bred animals and their orders; `kept` is the animal in stock().
    // owner: the player the animal belongs to; rider: the player on its back (-1: none).
    struct Companion { std::uint64_t id; int species; Order order; float x, z; std::uint64_t kept; int owner=0, rider=-1; };
    std::vector<Companion> companions() const {
        std::vector<Companion> out;
        for (int a:companions_) { const auto& g=agents_[a]; out.push_back({g.id,g.species,g.order,g.x,g.z,g.kept,g.owner,g.rider}); }
        return out;
    }
    // The player's animals with their genes (Husbandry.h), and what hunting took from the wild.
    const husbandry::Stock& stock() const { return stock_; }
    const husbandry::Harvest& harvest(int species) const { return harvest_[std::size_t(species)]; }
    // The companion a player rides (0: on foot), and what a companion can do with its load
    // (and the rider, when ridden) on this world. The game moves a mounted player no faster than
    // rideSpeed(); the mount follows the player.
    std::uint64_t riding(int player=0) const { const int a=mountOf(player); return a>=0 ? agents_[a].id : 0; }
    bool capacity(std::uint64_t id,mount::Capacity& out) const {
        for (int a:companions_) if (agents_[a].id==id) { out=capacityOf(a); return true; }
        return false;
    }
    float rideSpeed(int player=0) const { const int a=mountOf(player); return a>=0 ? float(capacityOf(a).topMmS)*.001f : 0.f; }
    float packKg(std::uint64_t id) const {
        for (int a:companions_) if (agents_[a].id==id) return agents_[a].packKg;
        return 0;
    }

    // Bring a kept animal (bred elsewhere, bought, carried over from a save) into the world as a
    // companion of `owner` next to x,z. Its size follows its size gene. Returns the companion id.
    std::uint64_t adopt(const husbandry::Animal& kept,float x,float z,int owner=0) {
        if (kept.species<0 || kept.species>=int(sp_.size())) return 0;
        if (!stock_.find(kept.id)) stock_.add(kept);
        const int c=newAgent();
        auto& g=agents_[c];
        g.live=true; g.id=kept.id; g.species=kept.species; g.kept=kept.id;
        g.x=x; g.z=z; g.y=placeY(kept.species,x,z,0);
        g.scale=std::clamp(float(husbandry::lengthPermille(kept.genes[ecosystem::size]))*.001f,.3f,3.f);
        g.act=Act::follow; g.order=Order::follow;
        g.owner=std::clamp(owner,0,int(players_.size())-1);
        companions_.push_back(c);
        return g.id;
    }
    // Trust of a hot animal toward the player (0 when unknown or not hot).
    I trust(std::uint64_t id) const {
        for (const auto& g:agents_) if (g.live && g.id==id) return I(g.trust);
        return 0;
    }
    // Fear of the player of the herd an animal belongs to (0..2, fades), and danger a species
    // remembers at a place (sum of fading kill marks, 1 per fresh kill nearby).
    float fear(std::uint64_t animal) const {
        for (const auto& h:herds_) if (h.loaded && h.id*64==(animal&~std::uint64_t(63))) return fearOf(h,time());
        return 0;
    }
    float danger(int species,float x,float z) const { return dangerAt(species,x,z,time()); }
    std::size_t marks() const { std::size_t n=0; for (auto& [k,v]:marks_) n+=v.size(); return n; }
    // Mother of a hot young animal (0 when none or not hot).
    std::uint64_t mother(std::uint64_t id) const {
        for (const auto& g:agents_) {
            if (!g.live || g.id!=id || !g.young || g.herd<0) continue;
            const int a=herds_[g.herd].agents[std::size_t(g.mother)];
            return a>=0 && agents_[a].live ? agents_[a].id : 0;
        }
        return 0;
    }
    // Digest of the whole simulation state (bit patterns of every float), for lockstep
    // multiplayer (Sync.h): peers that applied the same inputs from the same seed agree on it.
    // Timing stats and the drawable view are not part of the state.
    std::uint64_t digest() const {
        std::uint64_t h=0x9e3779b97f4a7c15ULL^seed_;
        auto u=[&](std::uint64_t v) { h=detail::mix(h^v)+0x9e3779b97f4a7c15ULL; };
        auto f=[&](float v) { std::uint32_t b; std::memcpy(&b,&v,4); u(b); };
        u(std::uint64_t(tick_));
        for (const auto& pl:players_) {
            for (float v:{pl.x,pl.y,pl.z,pl.vx,pl.vz,pl.health,pl.massKg,pl.legM}) f(v);
            u(std::uint64_t(pl.crouch)|std::uint64_t(pl.active)<<1);
        }
        std::vector<std::uint64_t> keys;
        for (const auto& [k,r]:regions_) keys.push_back(k);
        std::sort(keys.begin(),keys.end());
        for (auto k:keys) { u(k); for (int hi:regions_.at(k).herds) u(std::uint64_t(hi)); }
        keys.clear();
        for (const auto& [k,l]:ledger_) keys.push_back(k);
        std::sort(keys.begin(),keys.end());
        for (auto k:keys) {
            u(k);
            for (const auto& m:ledger_.at(k).herds) {
                u(m.goneAt.size()); for (float t:m.goneAt) f(t);
                for (auto t:m.trust) u(t);
                f(m.fear); u(std::uint64_t(std::int64_t(m.fearAt*1000)));
            }
        }
        keys.clear();
        for (const auto& [k,v]:marks_) keys.push_back(k);
        std::sort(keys.begin(),keys.end());
        for (auto k:keys) { u(k); for (const auto& m:marks_.at(k)) { f(m.x); f(m.z); f(m.amount); u(std::uint64_t(std::int64_t(m.at*1000))|std::uint64_t(m.predator)<<63); } }
        u(herds_.size());
        for (const auto& hd:herds_) {
            u(hd.id); u(std::uint64_t(hd.loaded)|std::uint64_t(hd.tier)<<1); u(std::uint64_t(hd.size));
            if (ground_.forage) { f(hd.homeX); f(hd.homeZ); }
            f(hd.offX); f(hd.offZ); f(hd.sparT); f(hd.fear); f(hd.alarmVx); f(hd.alarmVz);
            u(std::uint64_t(hd.alarmTick)); u(std::uint64_t(std::int64_t(hd.alarmUntil*1000))); u(std::uint64_t(std::int64_t(hd.fearAt*1000))); u(hd.ecoOff);
            for (const auto& st:hd.roam) { u(std::uint32_t(st.px)); u(std::uint32_t(st.pz)); u(std::uint32_t(st.vx)); u(std::uint32_t(st.vz)); }
            for (const auto& sm:hd.slotMm) { u(std::uint32_t(sm[0])); u(std::uint32_t(sm[1])); }
            for (float ph:hd.roamPhase) f(ph);
            for (float t:hd.goneAt) f(t);
            for (auto t:hd.trust) u(t);
            for (int a:hd.agents) u(std::uint64_t(std::int64_t(a)));
        }
        u(agents_.size());
        for (const auto& g:agents_) {
            u(std::uint64_t(g.live)); if (!g.live) continue;
            u(g.id); u(g.kept); u(std::uint64_t(g.act)|std::uint64_t(g.order)<<8|std::uint64_t(g.hunting)<<16);
            u(std::uint64_t(g.male)|std::uint64_t(g.young)<<1|std::uint64_t(g.leader)<<2|std::uint64_t(g.struck)<<3|std::uint64_t(g.heel)<<4);
            for (int v:{g.target,g.herd,g.member,g.mother,g.foe}) u(std::uint64_t(std::int64_t(v)));
            for (float v:{g.x,g.y,g.z,g.vx,g.vz,g.heading,g.speed,g.phase,g.scale,g.stamina,g.timer,g.panic,g.tx,g.tz,
                          g.trust,g.stayX,g.stayZ,g.cooldown,g.packKg,g.actT,
                          g.moveT,g.grade,g.fromX,g.fromY,g.fromZ,g.leapM,g.riseM}) f(v);
            u(std::uint64_t(g.motion)|std::uint64_t(g.running)<<8);
        }
        for (int a:companions_) { u(std::uint64_t(a)); u(std::uint64_t(agents_[a].owner)); u(std::uint64_t(std::int64_t(agents_[a].rider))); }
        for (const auto& a:stock_.animals()) {
            u(a.id); u(std::uint64_t(a.species)); u(std::uint64_t(a.temper)|std::uint64_t(a.female)<<16);
            u(std::uint64_t(a.generation)); u(a.mother); u(a.father);
            for (auto g:a.genes) u(std::uint64_t(g));
        }
        for (const auto& hv:harvest_) { u(std::uint64_t(hv.total)); for (auto k:hv.kills) u(std::uint64_t(k)); }
        u(std::uint64_t(eco_.steps())); u(eco_.cells()); f(ecoAcc_);
        u(std::uint64_t(stats_.kills)); u(std::uint64_t(stats_.preyed)); u(std::uint64_t(stats_.tamed)); u(std::uint64_t(stats_.bites));
        return h;
    }
    std::int64_t tick() const { return tick_; }

    // Snapshot of the whole simulation state, for a late joiner or a rollback (Sync.h). It holds
    // what changes while the world runs (tick, players, regions, ledger, herds, hot animals,
    // companions, stock, harvest, marks, ecology), not what the world is built from (config,
    // species, ground, seed): restore() into a world built the same way. Pending commands are
    // kept, events and timing stats are not. After restore(), digest() and every later step
    // match the world the snapshot was taken from. restore() returns false on bytes it cannot
    // read; the world is then in an unknown state and must be restored again or rebuilt.
    snap::Bytes snapshot() const {
        snap::Out a;
        const_cast<World*>(this)->state(a);
        return std::move(a.b);
    }
    bool restore(const snap::Bytes& b) {
        snap::In a{b};
        state(a);
        return a.ok && a.at==b.size() && settle();
    }
    // What a world does once its state has been read: drops events of the time before and derives
    // what the state leaves out. False when the state makes no sense for this world.
    bool settle() {
        events_.clear();
        if (!valid()) return false;
        if (ground_.biome) for (const auto& [key,r]:regions_) restoreBiomes(r);
        return true;
    }
    bool valid(const Command& c) const {
        return valid::known(c.kind,int(CommandKind::pack)+1) && valid::known(c.order,int(Order::guard)+1) && valid::number(c.reachM) &&
               valid::number(c.massKg) && valid::index(c.player,players_.size());
    }
    // Whether the state can be stepped and drawn (Valid.h): restore() asks after reading bytes.
    // Holds for every state a running world gets into.
    bool valid() const {
        namespace v=aiverse::genesis::valid;
        const std::size_t species=sp_.size(), herds=herds_.size(), agents=agents_.size(), players=players_.size();
        if (tick_<0 || tick_>v::kTicks || players<1 || players>64 || harvest_.size()!=species) return false;
        for (const auto& p:players_)
            if (!v::place(p.x,p.z) || !v::number(p.y) || !v::number(p.vx) || !v::number(p.vz) || !v::number(p.health) ||
                !v::number(p.massKg) || !v::number(p.legM)) return false;
        for (const auto& c:commands_)
            if (!valid(c)) return false;
        std::vector<char> seen(herds,0);
        for (const auto& [k,r]:regions_) {
            if (k!=detail::key(r.cx,r.cz) || !v::place((float(r.cx)+.5f)*cfg_.regionM,(float(r.cz)+.5f)*cfg_.regionM)) return false;
            for (int i:r.herds) {
                if (!v::index(i,herds) || seen[std::size_t(i)]++) return false;
                if (!herds_[std::size_t(i)].loaded || herds_[std::size_t(i)].region!=k) return false;
            }
        }
        for (int i:freeHerds_) if (!v::index(i,herds) || seen[std::size_t(i)]++ || herds_[std::size_t(i)].loaded) return false;
        auto memo=[&](const std::vector<float>& gone,const std::vector<std::uint16_t>& trust,float fear,double fearAt) {
            return gone.size()==trust.size() && v::number(fear) && v::number(fearAt) && v::all(gone,[](float g) { return aiverse::genesis::valid::number(g,1.0e10f); });
        };
        for (std::size_t i=0;i<herds;++i) {
            const auto& h=herds_[i];
            if (!h.loaded) continue;   // a free slot: overwritten before it is read
            if (!seen[i] || !v::index(h.species,species) || h.line<0 || h.size<1 || h.size>64) return false;
            const auto n=std::size_t(h.size);
            if (h.goneAt.size()!=n || !memo(h.goneAt,h.trust,h.fear,h.fearAt)) return false;
            if (!v::known(h.tier,int(Tier::hot)+1) || h.agents.size()!=(h.tier==Tier::hot ? n : 0)) return false;
            if (!(h.roam.empty() || (h.tier==Tier::warm && h.roam.size()==n)) || h.slotMm.size()!=h.roam.size() || h.roamPhase.size()!=h.roam.size()) return false;
            if (!v::place(h.homeX,h.homeZ) || !v::place(h.offX,h.offZ)) return false;
            for (float f:{h.wanderM,h.fa,h.fb,h.pa,h.pb,h.altitude,h.sparT}) if (!v::number(f)) return false;
            if (!v::number(h.alarmVx,1.0e4f) || !v::number(h.alarmVz,1.0e4f) || !v::number(h.alarmUntil) || h.alarmTick<-1 || h.alarmTick>tick_) return false;
            for (const auto& st:h.roam) if (!v::whole(st.px,1000000) || !v::whole(st.pz,1000000) || !v::whole(st.vx,1000000) || !v::whole(st.vz,1000000)) return false;
            for (const auto& s:h.slotMm) if (!v::whole(s[0],1000000) || !v::whole(s[1],1000000)) return false;
            for (float f:h.roamPhase) if (!v::number(f)) return false;
            for (std::size_t m=0;m<h.agents.size();++m) {
                const int a=h.agents[m];
                if (a==-1) continue;
                if (!v::index(a,agents) || !agents_[std::size_t(a)].live || agents_[std::size_t(a)].herd!=int(i) || agents_[std::size_t(a)].member!=int(m)) return false;
            }
        }
        for (const auto& g:agents_) {
            if (!g.live) continue;
            if (!v::index(g.species,species) || g.line<0 || !v::indexOrNone(g.herd,herds) || !v::indexOrNone(g.target,agents) || g.foe<-1 || g.mother<-1) return false;
            if (g.herd>=0) {
                const auto& h=herds_[std::size_t(g.herd)];
                if (!h.loaded || h.tier!=Tier::hot || !v::index(g.member,h.agents.size()) || g.mother>=h.size || g.species!=h.species) return false;
            }
            if (!v::known(g.act,int(Act::charge)+1) || !v::known(g.order,int(Order::guard)+1) || !v::known(g.motion,int(traverse::Motion::dig)+1)) return false;
            if (!v::index(g.owner,players) || !v::indexOrNone(g.rider,players)) return false;
            if (!v::place(g.x,g.z) || !v::place(g.tx,g.tz) || !v::place(g.stayX,g.stayZ) || !v::place(g.fromX,g.fromZ)) return false;
            for (float f:{g.y,g.vx,g.vz,g.heading,g.speed,g.phase,g.stamina,g.timer,g.panic,g.trust,g.cooldown,g.packKg,g.actT,g.moveT,g.grade,g.fromY,g.leapM,g.riseM})
                if (!v::number(f)) return false;
            if (!(g.scale>1.0e-4f && g.scale<1.0e4f)) return false;
        }
        seen.assign(agents,0);
        for (int a:freeAgents_) if (!v::index(a,agents) || agents_[std::size_t(a)].live || seen[std::size_t(a)]++) return false;
        for (int a:companions_) if (!v::index(a,agents) || !agents_[std::size_t(a)].live || agents_[std::size_t(a)].herd!=-1 || seen[std::size_t(a)]++) return false;
        for (const auto& [k,l]:ledger_) for (const auto& m:l.herds) if (!memo(m.goneAt,m.trust,m.fear,m.fearAt)) return false;
        for (const auto& [k,ms]:marks_) for (const auto& m:ms) if (!v::place(m.x,m.z) || !v::number(m.amount) || !v::number(m.at)) return false;
        for (const auto& h:harvest_) if (h.total<0 || h.total>v::kCount || !v::all(h.kills,[&](I n) { return n>=0 && n<=h.total; })) return false;
        if (!stock_.valid(species) || !eco_.valid()) return false;
        // More than a step behind would be caught up in one go.
        return v::number(ecoAcc_,std::max(cfg_.yearS,1.f)) && ecoAcc_>=0 && v::number(flood_,1.0e5f);
    }

    // The state by names (Save.h), readable by later builds. It goes into a world with the same seed,
    // regions and species, which is checked by name; loading ends with settle().
    template<class A> void io(A& a) {
        if constexpr (A::named) built(a);
        state(a);
    }

    // All hot agents (for tests and debug drawing).
    std::vector<Instance> agents() const {
        std::vector<Instance> out;
        for (const auto& g:agents_) if (g.live && g.act!=Act::dead) out.push_back(instance(g));
        return out;
    }

private:
    // What the state only fits: region keys, herd ids and species indices mean the same.
    template<class A> void built(A& a) {
        auto seed=seed_;
        float regionM=cfg_.regionM, ecoCellM=cfg_.ecoCellM;
        std::vector<Niche> niches;
        for (const auto& s:sp_) niches.push_back(s.niche);
        const auto mine=niches;
        a("seed",seed); a("regionM",regionM); a("ecoCellM",ecoCellM); a("niches",niches);
        if constexpr (A::reading) {
            if (seed!=seed_) a.fail("the world was built from another seed");
            else if (regionM!=cfg_.regionM || ecoCellM!=cfg_.ecoCellM) a.fail("the world was built with regions or ecology cells of another size");
            else if (niches!=mine) a.fail("the world was built with other species");
        }
    }
    // Every field that changes while the world runs, for snapshot(), restore() and saved games
    // (Save.h: a field's name is for ever, a new one needs a default that suits old saves). New
    // state goes here and into digest().
    template<class A> void state(A& a) {
        a("tick",tick_);
        a.list("players",players_,[](A& a,Player& p) { a("x",p.x); a("y",p.y); a("z",p.z); a("vx",p.vx); a("vz",p.vz); a("crouch",p.crouch); a("health",p.health); a("massKg",p.massKg); a("legM",p.legM); a("active",p.active); });
        a.list("commands",commands_,[](A& a,Command& c) { a("kind",c.kind); a("order",c.order); a("reachM",c.reachM); a("massKg",c.massKg); a("player",c.player); });
        a.map("regions",regions_,[](A& a,Region& r) { a("cx",r.cx); a("cz",r.cz); a("herds",r.herds); });
        a.map("ledger",ledger_,[](A& a,Ledger& l) { a.list("herds",l.herds,[](A& a,Memo& m) { a("goneAt",m.goneAt); a("trust",m.trust); a("fear",m.fear); a("fearAt",m.fearAt); }); });
        a.list("herds",herds_,[](A& a,Herd& h) {
            a("id",h.id); a("region",h.region); a("species",h.species); a("line",h.line); a("size",h.size);
            a("homeX",h.homeX); a("homeZ",h.homeZ); a("wanderM",h.wanderM); a("fa",h.fa); a("fb",h.fb); a("pa",h.pa); a("pb",h.pb); a("offX",h.offX); a("offZ",h.offZ); a("altitude",h.altitude);
            a("tier",h.tier); a("loaded",h.loaded); a("goneAt",h.goneAt); a("trust",h.trust); a("agents",h.agents); a("sparT",h.sparT);
            a.list("roam",h.roam,[](A& a,crowd::State& st) { a("px",st.px); a("pz",st.pz); a("vx",st.vx); a("vz",st.vz); });
            a("slotMm",h.slotMm); a("roamPhase",h.roamPhase); a("alarmTick",h.alarmTick); a("alarmVx",h.alarmVx); a("alarmVz",h.alarmVz); a("alarmUntil",h.alarmUntil);
            a("fear",h.fear); a("fearAt",h.fearAt); a("ecoOff",h.ecoOff);
        });
        a("freeHerds",freeHerds_);
        a.list("agents",agents_,[](A& a,Agent& g) {
            a("live",g.live); a("id",g.id); a("herd",g.herd); a("member",g.member); a("species",g.species); a("line",g.line);
            a("x",g.x); a("y",g.y); a("z",g.z); a("vx",g.vx); a("vz",g.vz); a("heading",g.heading); a("speed",g.speed); a("phase",g.phase); a("scale",g.scale);
            a("stamina",g.stamina); a("timer",g.timer); a("panic",g.panic); a("tx",g.tx); a("tz",g.tz); a("target",g.target); a("hunting",g.hunting); a("act",g.act); a("order",g.order);
            a("trust",g.trust); a("stayX",g.stayX); a("stayZ",g.stayZ); a("cooldown",g.cooldown); a("kept",g.kept); a("packKg",g.packKg); a("owner",g.owner); a("rider",g.rider);
            a("male",g.male); a("young",g.young); a("leader",g.leader); a("struck",g.struck); a("heel",g.heel); a("mother",g.mother); a("foe",g.foe); a("actT",g.actT);
            a("motion",g.motion); a("running",g.running); a("moveT",g.moveT); a("grade",g.grade); a("fromX",g.fromX); a("fromY",g.fromY); a("fromZ",g.fromZ); a("leapM",g.leapM); a("riseM",g.riseM);
        });
        a("freeAgents",freeAgents_);
        a("companions",companions_);
        a("stock",stock_);
        a.list("harvest",harvest_,[](A& a,husbandry::Harvest& h) { a("kills",h.kills); a("total",h.total); });
        a.map("marks",marks_,[](A& a,std::vector<Mark>& v) { a.list("marks",v,[](A& a,Mark& m) { a("x",m.x); a("z",m.z); a("amount",m.amount); a("at",m.at); a("predator",m.predator); }); });
        a("ecology",eco_);
        a("ecoAcc",ecoAcc_);
        a("flood",flood_);
        auto& s=stats_;
        a("generated",s.generated); a("unloaded",s.unloaded); a("promoted",s.promoted); a("demoted",s.demoted); a("kills",s.kills);
        a("preyed",s.preyed); a("tamed",s.tamed); a("bites",s.bites); a("alarms",s.alarms); a("displays",s.displays);
        a("defended",s.defended); a("charges",s.charges); a("births",s.births); a("leaps",s.leaps); a("climbs",s.climbs); a("digs",s.digs);
    }

    struct Herd {
        std::uint64_t id=0, region=0;
        int species=0, line=0, size=0;
        int biome=-1;  // derived from immutable sites, outside snapshot and digest
        float homeX=0, homeZ=0, wanderM=20;
        float fa=0, fb=0, pa=0, pb=0;     // wander path frequencies (rad/s) and phases
        float offX=0, offZ=0;              // displacement from the path after a hot spell (decays)
        float altitude=0;                  // flyers: height above ground; swimmers: depth (negative)
        Tier tier=Tier::warm;
        bool loaded=true;
        std::vector<float> goneAt;         // per member: time it died or left (<0: present)
        std::vector<std::uint16_t> trust;  // per member trust toward the player, kept while loaded
        std::vector<int> agents;           // hot: agent index per member slot (-1: absent)
        float sparT=0;                     // hot: time to the next rut sparring bout
        std::vector<crowd::State> roam;    // warm inside crowdM: member offsets from the path point (LivingCrowd.h)
        std::vector<std::array<std::int32_t,2>> slotMm;   // formation slots in mm while roaming
        std::vector<float> roamPhase;      // stride phase per roaming member
        I alarmTick=-1;                    // crowd alarm: start tick, path flee velocity, end time
        float alarmVx=0, alarmVz=0;
        double alarmUntil=-1;
        float fear=0; double fearAt=0;     // fear of the player when last raised (fades, Memory.h)
        std::uint64_t ecoOff=0;            // members the cell's balance does not feed now (Ecology.h)
        bool gone(int m,double now,float regrow) const { return goneAt[m]>=0 && now-goneAt[m]<regrow; }
    };
    struct Region { int cx=0, cz=0; std::vector<int> herds; };
    // Ledger of an unloaded region: what the player and predators changed.
    struct Memo { std::vector<float> goneAt; std::vector<std::uint16_t> trust; float fear=0; double fearAt=0; };
    struct Ledger { std::vector<Memo> herds; };
    // A remembered kill on the ground (Memory.h): where, how bad, when, and whether a predator
    // (killed by the player) or prey died there.
    struct Mark { float x=0, z=0, amount=0; double at=0; bool predator=false; };
    static constexpr float kMarkCell=30;     // marks are kept in 30 m cells and felt to 30 m

    struct Agent {
        bool live=false;
        std::uint64_t id=0;
        int herd=-1, member=0, species=0, line=0;
        float x=0, y=0, z=0, vx=0, vz=0, heading=0, speed=0, phase=0, scale=1;
        float stamina=1, timer=0, panic=0;
        float tx=0, tz=0;          // threat (flee) or target (chase) position
        int target=-1;             // predators: agent index of the prey
        bool hunting=false;        // predators: rushing the target (else approaching it)
        Act act=Act::calm;
        Order order=Order::follow;
        float trust=0;
        float stayX=0, stayZ=0;
        float cooldown=0;          // feeding and biting cooldown
        std::uint64_t kept=0;      // companions: the animal in the stock
        float packKg=0;            // companions: load on the back
        int owner=0, rider=-1;     // companions: the player it belongs to, the player riding it
        bool male=false, young=false, leader=false, struck=false, heel=false;
        int mother=-1;             // young: member slot of the mother in the herd
        int foe=-1;                // display, defend: agent faced
        float actT=0;              // display, defend, charge: time left
        traverse::Motion motion=traverse::Motion::gait;
        bool running=false;        // leap from a run: no crouch before, no stand after
        float moveT=0;             // leap: time since it began; climb: time on ground flat enough to walk; dig: time left
        float grade=0;             // rise over run along the heading (climb, dig)
        float fromX=0, fromY=0, fromZ=0, leapM=0, riseM=0;   // leap: take-off point, length and height gained
    };

    // Capacity of a companion with its pack and, when ridden, the rider.
    int mountOf(int player) const {
        for (int a:companions_) if (agents_[a].rider==player) return a;
        return -1;
    }
    const Player& keeper(const Agent& g) const {
        const int i=g.rider>=0 ? g.rider : g.owner;
        return players_[std::size_t(std::clamp(i,0,int(players_.size())-1))];
    }
    mount::Capacity capacityOf(int a) const { return capacityOf(a,agents_[a].rider>=0); }
    mount::Capacity capacityOf(int a,bool ridden,int who=-1) const {
        const auto& g=agents_[a];
        const Player& pl=who>=0 ? players_[std::size_t(who)] : keeper(g);
        mount::Use u;
        u.gravityMg=cfg_.gravityMg;
        if (const auto* k=stock_.find(g.kept)) {
            u.massPermille=husbandry::massPermille(k->genes[ecosystem::size]);
            u.lengthPermille=husbandry::lengthPermille(k->genes[ecosystem::size]);
        }
        u.riderMg=I(pl.massKg*1e6f);
        u.riderLegMm=I(pl.legM*1000.f);
        u.loadMg=I(g.packKg*1e6f)+(ridden ? u.riderMg : 0);
        return mount::capacity(sp_[g.species].body,u);
    }
    // The player's own companion nearest to the player.
    int companionNear(int player,float reach) const {
        int best=-1; float bd=reach;
        const auto& pl=players_[std::size_t(player)];
        for (int a:companions_) {
            const auto& g=agents_[a];
            if (g.owner!=player) continue;
            const float d=dmath::hypot(g.x-pl.x,g.z-pl.z);
            if (d<bd) { bd=d; best=a; }
        }
        return best;
    }
    void rideCommand(const Command& c) {
        const int mounted=mountOf(c.player);
        if (c.kind==CommandKind::dismount) {
            if (mounted<0) return;
            auto& g=agents_[mounted];
            events_.push_back({EventKind::dismounted,g.id,g.species,g.x,g.z,g.scale});
            g.x+=1.f;   // steps aside
            g.rider=-1;
            return;
        }
        const int a=companionNear(c.player,std::max(c.reachM,3.f));
        if (a<0) return;
        auto& g=agents_[a];
        if (c.kind==CommandKind::ride) {
            if (mounted>=0 || g.rider>=0) return;
            // The rider fits on its back and it can still move with the rider and its pack.
            const auto free=capacityOf(a,false,c.player), loaded=capacityOf(a,true,c.player);
            if (!free.rideable || loaded.topMmS<=0 || I(g.packKg*1e6f)+I(players_[std::size_t(c.player)].massKg*1e6f)>free.limitMg) {
                events_.push_back({EventKind::refused,g.id,g.species,g.x,g.z,g.scale});
                return;
            }
            g.rider=c.player;
            g.order=Order::follow; g.act=Act::follow;
            events_.push_back({EventKind::mounted,g.id,g.species,g.x,g.z,g.scale});
            return;
        }
        // pack: refused past the short-term limit (with the rider, when ridden).
        const float next=std::max(0.f,g.packKg+c.massKg);
        const auto cap=capacityOf(a);
        const I rider=g.rider>=0 ? I(players_[std::size_t(g.rider)].massKg*1e6f) : 0;
        if (c.massKg>0 && I(next*1e6f)+rider>cap.limitMg) {
            events_.push_back({EventKind::refused,g.id,g.species,g.x,g.z,g.scale});
            return;
        }
        g.packKg=next;
        events_.push_back({EventKind::packed,g.id,g.species,g.x,g.z,g.scale});
    }

    // ------------------------------------------------ social composition (Social.h)
    // Every member slot of a herd is a pure function of the herd id and the year phase: sex,
    // rank, whether it is a young one (and present: born and not yet grown), its mother and size.
    struct Who { bool present=true, young=false, male=false, atHeel=false; int mother=-1; float scale=1, rank=0, seniority=0; };
    static float fract(double x) { return float(x-std::floor(x)); }
    float yearPhaseAt(double t) const { return fract(t/std::max(cfg_.yearS,1.f)+cfg_.yearStart); }
    static bool window(I start,I length,float phase) { return length>=1000 || fract(double(phase)-double(start)*.001)<float(length)*.001f; }
    int youngSlots(const Herd& h) const {
        const auto& o=sp_[h.species].social;
        if (!o.present || o.youngPermille<=0 || o.care==social::Care::none || h.size<3) return 0;
        return std::max(1,int(I(h.size)*o.youngPermille/1000));
    }
    bool female(const Herd& h,int m) const {
        return m==0 || detail::unit(detail::mix(h.id*5+std::uint64_t(m)))<float(sp_[h.species].social.femalePermille)*.001f;
    }
    int motherOf(const Herd& h,int m) const {
        const int adults=h.size-youngSlots(h);
        int n=0;
        for (int k=0;k<adults;++k) n+=female(h,k);
        int pick=int(detail::mix(h.id*11+std::uint64_t(m))%std::uint64_t(std::max(n,1)));
        for (int k=0;k<adults;++k) if (female(h,k) && pick--==0) return k;
        return 0;
    }
    Who who(const Herd& h,int m,double t) const {
        const auto& s=sp_[h.species];
        const auto& o=s.social;
        Who w;
        float k=.85f+.3f*detail::unit(detail::mix(h.id*3+std::uint64_t(m)));
        if (!s.lines.empty()) k*=.8f+.4f*float(s.lines[std::size_t(h.line)%s.lines.size()][ecosystem::size])/255.f;
        w.seniority=detail::unit(detail::mix(h.id*29+std::uint64_t(m)));
        if (m>=h.size-youngSlots(h)) {
            // Born in the birth window, grows to adult size by maturity, then joins the adults.
            const float yr=float(s.yearDays);
            const float birth=(float(o.birthStart)+float(o.birthLength)*detail::unit(detail::mix(h.id*7+std::uint64_t(m))))*.001f;
            const float age=fract(double(yearPhaseAt(t))-double(birth));
            const float mature=std::clamp(float(o.maturityDays)/yr,.05f,.9f);
            w.young=true;
            w.present=age<mature;
            w.atHeel=age<std::min(float(o.careDays)/yr,mature);
            k*=.35f+.65f*std::clamp(age/mature,0.f,1.f);
            w.male=detail::unit(detail::mix(h.id*5+std::uint64_t(m)))<.5f;
            w.mother=motherOf(h,m);
            w.seniority=0;
        } else {
            w.male=!female(h,m);
            if (w.male) k*=float(o.malePermille)*.001f;
        }
        if ((h.ecoOff>>m)&1) w.present=false;
        w.scale=k;
        // Rank: size, males first in a harem, a little seniority (dominance steepness of the species).
        w.rank=k*(w.male ? 1.2f : 1.f)+(1.1f-float(o.rankPermille)*.001f)*w.seniority*.3f;
        return w;
    }
    // Adults are always there; young slots only between birth and maturity.
    bool present(const Herd& h,int m,double t) const { return !((h.ecoOff>>m)&1) && (m<h.size-youngSlots(h) || who(h,m,t).present); }

    // ------------------------------------------------ ecology census (Ecology.h)
    // Expected animals of a species in one ecology cell at the balance.
    float perCell(int species) const { return std::max(float(sp_[std::size_t(species)].perKm2)*cfg_.ecoCellM*cfg_.ecoCellM*1e-6f,.5f); }
    float levelOf(int species,float x,float z) const {
        if (!eco_.params().present) return 1;
        if (species==grazers_) return grazersAt(x,z);
        if (species==predators_ && eco_.params().predators) return predatorsAt(x,z);
        return 1;
    }
    // Members the cell does not feed: within 15 % of the balance nothing changes (single kills are
    // the herd's own losses); below it the highest slots leave, above it more herds appear at load.
    void ecoMask(Herd& h) {
        const float occ=levelOf(h.species,h.homeX,h.homeZ);
        h.ecoOff=0;
        if (occ>=.85f) return;
        int alive=0;
        for (int m=0;m<h.size;++m) alive+=!h.gone(m,time(),cfg_.regrowS);
        const int keep=int(std::lround(float(h.size)*std::max(occ+.15f,0.f)));
        int drop=alive-keep;
        for (int m=h.size-1;m>=0 && drop>0;--m) if (!h.gone(m,time(),cfg_.regrowS)) { h.ecoOff|=std::uint64_t(1)<<m; --drop; }
    }
    void census() { for (auto& h:herds_) if (h.loaded) ecoMask(h); }
    // GPU-TWIN: exempt — infrequent route choice, four candidate sites per herd.
    // Keep the original streaming region and ledger. Offset the new path so a
    // warm herd walks there as its displacement decays. Hot agents steer to it.
    void seekForage(Herd& h,I phase) {
        if (h.species!=grazers_ || h.alarmTick>=0 || sp_[h.species].social.territoryMm>0) return;
        const auto& origin=regions_.at(h.region);
        const float reach=cfg_.ecoCellM, stride=reach*.5f;
        const float x0=(origin.cx+.5f)*cfg_.regionM, z0=(origin.cz+.5f)*cfg_.regionM;
        auto food=[&](float x,float z) {
            const auto v=eco_.at(I(x*1000.f),I(z*1000.f)).v;
            return std::clamp<I>(ground_.forage(x,z,phase),0,1000000000)*v/ecology::kV0;
        };
        const I here=food(h.homeX,h.homeZ);
        I best=here+here/4;   // avoid shuttling over small differences
        float bx=0,bz=0;
        for (int i=0;i<4;++i) {
            const int d=(i+int(h.id%4))%4;
            const float dx=d==0 ? stride : d==1 ? -stride : 0;
            const float dz=d==2 ? stride : d==3 ? -stride : 0;
            const float x=h.homeX+dx,z=h.homeZ+dz;
            if (std::abs(x-x0)>reach || std::abs(z-z0)>reach ||
                (cfg_.worldM>0 && (std::abs(x)>cfg_.worldM || std::abs(z)>cfg_.worldM))) continue;
            const I score=food(x,z);
            if (score<=best || (!marks_.empty() && rangeDanger(h,x,z)>.1f)) continue;
            bool dry=true;
            for (int j=1;j<=4;++j)
                if (!habitat(Niche::grazer,h.homeX+dx*(j*.25f),h.homeZ+dz*(j*.25f))) { dry=false; break; }
            if (dry) { best=score; bx=dx; bz=dz; }
        }
        h.homeX+=bx; h.homeZ+=bz;
        if (h.tier==Tier::warm) { h.offX-=bx; h.offZ-=bz; }
    }
    void ecoTick() {
        if (!eco_.params().present) return;
        ecoAcc_+=kDt;
        const float stepS=std::max(cfg_.yearS,1.f)/float(ecology::kSteps);
        bool stepped=false;
        while (ecoAcc_>=stepS) {
            ecoAcc_-=stepS;
            eco_.step();
            stepped=true;
            // Stagger the decisions over ten ecological steps.
            if (ground_.forage) for (auto& h:herds_)
                if (h.loaded && h.id%10==std::uint64_t(eco_.steps()%10)) seekForage(h,I(yearPhase()*1000));
        }
        if (stepped || tick_%30==0) census();
    }

    // ------------------------------------------------ memory (Memory.h)
    // Memory span in game seconds: planet days on the game's year.
    float spanS(int species) const {
        const auto& s=sp_[std::size_t(species)];
        return std::max(float(s.memory.spanDays)*cfg_.yearS/float(std::max<I>(s.yearDays,1)),1.f);
    }
    float fearOf(const Herd& h,double t) const {
        if (h.fear<=0) return 0;
        return h.fear*dmath::exp(-float(t-h.fearAt)/spanS(h.species));
    }
    // A fright the herd lives through: the group takes on its learning share (a lone animal all).
    void frighten(Herd& h,I amountPermille) {
        const auto& mo=sp_[h.species].memory;
        if (!mo.present || amountPermille<=0) return;
        const float share=std::max(float(mo.learnPermille)*.001f,1.f/float(std::max(h.size,1)));
        h.fear=std::min(fearOf(h,time())+float(amountPermille)*.001f*share,2.f);
        h.fearAt=time();
    }
    void markDanger(float x,float z,float amount,bool predator) {
        auto& cell=marks_[detail::key(int(std::floor(x/kMarkCell)),int(std::floor(z/kMarkCell)))];
        // Old marks that nobody can remember any more are dropped; a cell keeps its last 8.
        float longest=1;
        for (int i=0;i<int(sp_.size());++i) longest=std::max(longest,spanS(i));
        cell.erase(std::remove_if(cell.begin(),cell.end(),[&](const Mark& m){ return time()-m.at>6*longest; }),cell.end());
        if (cell.size()>=8) cell.erase(cell.begin());
        cell.push_back({x,z,amount,time(),predator});
    }
    float dangerAt(int species,float x,float z,double t) const {
        if (marks_.empty()) return 0;
        const auto& s=sp_[std::size_t(species)];
        if (!s.memory.present || s.memory.avoidPermille<=0) return 0;
        const bool predator=s.niche==Niche::predator;
        const float span=spanS(species);
        const int cx=int(std::floor(x/kMarkCell)), cz=int(std::floor(z/kMarkCell));
        float sum=0;
        for (int dz=-1;dz<=1;++dz) for (int dx=-1;dx<=1;++dx) {
            const auto it=marks_.find(detail::key(cx+dx,cz+dz));
            if (it==marks_.end()) continue;
            for (const auto& m:it->second) {
                if (m.predator!=predator || m.at>t) continue;
                const float d=dmath::hypot(m.x-x,m.z-z);
                if (d>=kMarkCell) continue;
                sum+=m.amount*dmath::exp(-float(t-m.at)/span)*(1.f-d/kMarkCell);
            }
        }
        return sum*float(s.memory.avoidPermille)*.001f;
    }
    // Direction away from remembered danger (unit vector scaled by the danger), from 4 samples.
    bool dangerAway(int species,float x,float z,float& ax,float& az,float& here) const {
        here=dangerAt(species,x,z,time());
        if (here<.02f) return false;
        const float e=6;
        ax=dangerAt(species,x-e,z,time())-dangerAt(species,x+e,z,time());
        az=dangerAt(species,x,z-e,time())-dangerAt(species,x,z+e,time());
        const float l=dmath::hypot(ax,az);
        if (l<1e-4f) { ax=1; az=0; } else { ax/=l; az/=l; }
        return true;
    }
    // Move a herd's home off remembered danger (keeping its current position: the offset fades).
    // The herd's range is its home and the four extremes of its wander path.
    float rangeDanger(const Herd& h,float hx,float hz) const {
        float d=dangerAt(h.species,hx,hz,time());
        const float w=h.wanderM;
        d=std::max({d,dangerAt(h.species,hx+w,hz,time()),dangerAt(h.species,hx-w,hz,time()),
                    dangerAt(h.species,hx,hz+w,time()),dangerAt(h.species,hx,hz-w,time())});
        return d;
    }
    void avoidHome(Herd& h) {
        if (marks_.empty()) return;
        float best=rangeDanger(h,h.homeX,h.homeZ);
        if (best<.1f) return;
        const float r=h.wanderM+kMarkCell;
        float bx=0, bz=0;
        for (int k=0;k<8;++k) {
            const float a=float(k)*.785398f, sx=r*dmath::cos(a), sz=r*dmath::sin(a);
            if (!habitat(sp_[h.species].niche,h.homeX+sx,h.homeZ+sz)) continue;
            const float d=rangeDanger(h,h.homeX+sx,h.homeZ+sz);
            if (d<best-.02f) { best=d; bx=sx; bz=sz; }
        }
        h.homeX+=bx; h.homeZ+=bz;
        h.offX-=bx; h.offZ-=bz;
    }

    // ------------------------------------------------ streaming
    static double clock() {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    }

    // Distance from a point to the nearest player (spectators too: they keep the world loaded).
    float nearestPlayerM(float x,float z) const {
        float d=1e30f;
        for (const auto& pl:players_) d=std::min(d,dmath::hypot(x-pl.x,z-pl.z));
        return d;
    }

    void stream() {
        const float R=cfg_.regionM;
        const int span=int(std::ceil(cfg_.loadM/R))+1;
        // Load the nearest missing regions first, within the per-tick budget.
        std::vector<std::pair<float,std::uint64_t>> want;
        for (const auto& pl:players_) {
            const int cx0=int(std::floor(pl.x/R)), cz0=int(std::floor(pl.z/R));
            for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
                const int cx=cx0+dx, cz=cz0+dz;
                if (cfg_.worldM>0 && (std::abs((cx+.5f)*R)>cfg_.worldM || std::abs((cz+.5f)*R)>cfg_.worldM)) continue;
                const float d=nearestPlayerM((cx+.5f)*R,(cz+.5f)*R);
                if (d>cfg_.loadM) continue;
                const auto k=detail::key(cx,cz);
                if (!regions_.count(k)) want.push_back({d,k});
            }
        }
        std::sort(want.begin(),want.end());
        want.erase(std::unique(want.begin(),want.end()),want.end());
        for (std::size_t i=0;i<want.size() && int(i)<cfg_.loadPerTick;++i) load(int(std::int32_t(want[i].second>>32)),int(std::int32_t(want[i].second&0xffffffffu)));
        // Unload far regions (their hot herds are demoted first).
        std::vector<std::uint64_t> drop;
        for (auto& [k,r]:regions_) {
            const float d=nearestPlayerM((r.cx+.5f)*R,(r.cz+.5f)*R);
            if (d>cfg_.unloadM) drop.push_back(k);
        }
        std::sort(drop.begin(),drop.end());
        for (auto k:drop) unload(k);
    }

    static std::uint64_t herdId(std::uint64_t k,int si,int i) {
        return detail::mix(k^(std::uint64_t(si)<<56)^std::uint64_t(i)*0x2545f4914f6cdd1dULL)|1;
    }

    // One deterministic sequence for spawning and for recovering a visual
    // birthplace after a network snapshot. Site numbers include rejected herds.
    template<class F>
    void sites(int cx,int cz,int si,float herdsExpected,float flood,F make) const {
        const auto& s=sp_[si];
        const auto k=detail::key(cx,cz);
        const float R=cfg_.regionM, x0=cx*R, z0=cz*R;
        if (s.social.territoryMm>0) {
            // Territories tile the land: one group per lattice cell of its share of area (the
            // cell is the square of the territory's circle), home jittered inside the cell.
            // A pure function of the cell, so every region agrees on who lives where.
            const float S=float(s.social.territoryMm)*.001f*1.7725f;
            const int ix0=int(std::floor(x0/S)), ix1=int(std::floor((x0+R)/S));
            const int iz0=int(std::floor(z0/S)), iz1=int(std::floor((z0+R)/S));
            int i=0;
            for (int iz=iz0;iz<=iz1;++iz) for (int ix=ix0;ix<=ix1;++ix) {
                const std::uint64_t hc=detail::mix(seed_^detail::mix(detail::key(ix,iz)*131+std::uint64_t(si)*0x9e37+0x7e11));
                const float hx=(float(ix)+.25f+.5f*detail::unit(hc))*S, hz=(float(iz)+.25f+.5f*detail::unit(detail::mix(hc^0x5555)))*S;
                if (hx<x0 || hx>=x0+R || hz<z0 || hz>=z0+R || !habitat(s.niche,hx,hz,flood)) continue;
                make(hx,hz,i++);
            }
            return;
        }
        std::uint64_t h=detail::mix(seed_^detail::mix(k*31+std::uint64_t(si)*0x9e37));
        int n=int(herdsExpected);
        if (detail::unit(h)<herdsExpected-float(n)) ++n;
        for (int i=0;i<n;++i) {
            h=detail::mix(h+0x632be59bd9b4e019ULL);
            // Try a few spots for this herd's habitat.
            float hx=0, hz=0;
            bool ok=false;
            for (int t=0;t<6 && !ok;++t) {
                h=detail::mix(h+t);
                hx=x0+detail::unit(h)*R;
                hz=z0+detail::unit(detail::mix(h^0x5555))*R;
                ok=habitat(s.niche,hx,hz,flood);
            }
            if (!ok) continue;
            make(hx,hz,i);
        }
    }

    // Reconstruct only the visual field. A receding flood or a change in
    // food supply must not change an existing id's shape. Enumerate the dry
    // sites up to the maximum possible grazer density; do not settle again.
    void restoreBiomes(const Region& r) {
        const auto k=detail::key(r.cx,r.cz);
        const float km2=cfg_.regionM*cfg_.regionM*1e-6f;
        // The region ledger is in species and site order, even after filtering.
        auto member=r.herds.begin();
        while (member!=r.herds.end()) {
            const int si=herds_[*member].species;
            if (std::size_t(si)>=sp_.size()) return;
            const auto& s=sp_[si];
            auto end=member;
            while (end!=r.herds.end() && herds_[*end].species==si) herds_[*end++].biome=-1;
            const float mean=float(s.groupMin+s.groupMax)*.5f;
            const float limit=float(s.perKm2)*km2/mean*(si==grazers_ ? 3.f : 1.f);
            sites(r.cx,r.cz,si,limit,0,[&](float x,float z,int i) {
                if (member!=end && herds_[*member].id==herdId(k,si,i))
                    herds_[*member++].biome=ground_.biome(x,z);
            });
            member=end;
        }
    }

    void load(int cx,int cz) {
        const auto k=detail::key(cx,cz);
        Region r{cx,cz,{}};
        const float R=cfg_.regionM, x0=cx*R, z0=cz*R;
        const float km2=R*R*1e-6f;
        const auto led=ledger_.find(k);
        int ordinal=0;
        for (int si=0;si<int(sp_.size());++si) {
            const auto& s=sp_[si];
            if (!s.present || s.perKm2<=0) continue;
            // Expected animals in this region if it were all habitat; herds of the mean group size.
            const float mean=float(s.groupMin+s.groupMax)*.5f;
            // More herds where the cell's grazers are above their balance (Ecology.h).
            const float more=eco_.params().present && si==grazers_ ? std::clamp(levelOf(si,x0+R*.5f,z0+R*.5f),1.f,3.f) : 1.f;
            const float herdsExpected=float(s.perKm2)*km2/mean*(more>1.15f ? more : 1.f);
            const auto make=[&](float hx,float hz,int i) {
                Herd hd;
                hd.region=k;
                hd.id=herdId(k,si,i);
                // Filter an already placed candidate, including territorial groups.
                // Neither reroll a rejected home nor renumber subsequent herds.
                if (ground_.settlement) {
                    const I share=ground_.settlement(s.niche,hx,hz);
                    if (I(detail::mix(seed_^hd.id)%1000)>=share) return;
                }
                if (ground_.biome && flood_==0) hd.biome=ground_.biome(hx,hz);
                hd.species=si;
                hd.line=s.lines.empty() ? 0 : int(detail::mix(hd.id^7)%s.lines.size());
                // Hunting pressure on a line makes it rarer in the herds generated from now on.
                if (!s.lines.empty() && harvest_[std::size_t(si)].total>0)
                    hd.line=husbandry::pickLine(husbandry::lineWeights(harvest_[std::size_t(si)],int(s.lines.size())),detail::mix(hd.id^7));
                hd.size=s.groupMin+int(detail::mix(hd.id^11)%std::uint64_t(s.groupMax-s.groupMin+1));
                hd.homeX=hx; hd.homeZ=hz;
                const float speed=std::max(float(s.behave.cruiseMmS)*.001f,.05f);
                hd.wanderM=std::clamp(speed*40.f,2.f,R*.6f);
                // A territory holder wanders inside its own land.
                if (s.social.territoryMm>0) hd.wanderM=std::min(hd.wanderM,float(s.social.territoryMm)*.00035f);
                hd.fa=speed/hd.wanderM*(.25f+.2f*detail::unit(detail::mix(hd.id^13)));
                hd.fb=hd.fa*(.6f+.3f*detail::unit(detail::mix(hd.id^17)));
                hd.pa=6.283f*detail::unit(detail::mix(hd.id^19));
                hd.pb=6.283f*detail::unit(detail::mix(hd.id^23));
                if (s.niche==Niche::flyer) hd.altitude=std::max(float(s.behave.heightMm)*.001f,2.f);
                if (s.niche==Niche::swimmer) hd.altitude=-std::max(float(s.behave.heightMm)*.001f,.5f);
                hd.goneAt.assign(std::size_t(hd.size),-1.f);
                hd.trust.assign(std::size_t(hd.size),0);
                // What the herd lived through while the player was here: losses, trust, fear.
                if (led!=ledger_.end() && ordinal<int(led->second.herds.size()) &&
                    led->second.herds[std::size_t(ordinal)].goneAt.size()==hd.goneAt.size()) {
                    const auto& mo=led->second.herds[std::size_t(ordinal)];
                    hd.goneAt=mo.goneAt; hd.trust=mo.trust; hd.fear=mo.fear; hd.fearAt=mo.fearAt;
                }
                easyPath(hd);
                // A herd that remembers a dangerous place nearby settles away from it.
                avoidHome(hd);
                ++ordinal;
                r.herds.push_back(addHerd(std::move(hd)));
            };
            sites(cx,cz,si,herdsExpected,flood_,make);
        }
        if (eco_.params().present) {
            eco_.touch(I((x0+R*.5f)*1000.f),I((z0+R*.5f)*1000.f));
            for (int hi:r.herds) ecoMask(herds_[hi]);
        }
        if (ground_.biome && flood_>0) restoreBiomes(r);
        regions_.emplace(k,std::move(r));
        ++stats_.generated;
    }

    void unload(std::uint64_t k) {
        auto it=regions_.find(k);
        if (it==regions_.end()) return;
        Ledger l;
        bool changed=false;
        for (int hi:it->second.herds) {
            auto& h=herds_[hi];
            if (h.tier==Tier::hot) demote(hi);
            for (float g:h.goneAt) changed|=g>=0;
            for (auto tr:h.trust) changed|=tr>0;
            changed|=fearOf(h,time())>.01f;
            l.herds.push_back({h.goneAt,h.trust,h.fear,h.fearAt});
            h.loaded=false;
            freeHerds_.push_back(hi);
        }
        if (changed) ledger_[k]=std::move(l); else ledger_.erase(k);
        regions_.erase(it);
        ++stats_.unloaded;
    }

    int addHerd(Herd h) {
        if (!freeHerds_.empty()) { const int i=freeHerds_.back(); freeHerds_.pop_back(); herds_[i]=std::move(h); return i; }
        herds_.push_back(std::move(h));
        return int(herds_.size())-1;
    }

    bool habitat(Niche n,float x,float z) const { return habitat(n,x,z,flood_); }
    bool habitat(Niche n,float x,float z,float flood) const {
        const float y=ground_.height(x,z);
        if (n==Niche::swimmer) return y<ground_.sea-1.5f;
        return y>ground_.sea+flood+.3f;
    }

    // ------------------------------------------------ warm herds: a point on a path
    void pathAt(const Herd& h,double t,float& x,float& z) const {
        x=h.homeX+h.offX+h.wanderM*dmath::sin(float(std::fmod(h.fa*t,6283.1853))+h.pa);
        z=h.homeZ+h.offZ+h.wanderM*dmath::sin(float(std::fmod(h.fb*t,6283.1853))+h.pb);
    }
    float pathHeading(const Herd& h,double t) const {
        const float dx=h.wanderM*h.fa*dmath::cos(float(std::fmod(h.fa*t,6283.1853))+h.pa);
        const float dz=h.wanderM*h.fb*dmath::cos(float(std::fmod(h.fb*t,6283.1853))+h.pb);
        return dmath::atan2(dz,dx);
    }
    float pathSpeed(const Herd& h,double t) const {
        const float dx=h.wanderM*h.fa*dmath::cos(float(std::fmod(h.fa*t,6283.1853))+h.pa);
        const float dz=h.wanderM*h.fb*dmath::cos(float(std::fmod(h.fb*t,6283.1853))+h.pb);
        return dmath::hypot(dx,dz);
    }
    // Formation slot of member m: a sunflower spiral at the species' spacing, behind the leader.
    void slot(const Herd& h,int m,float& ox,float& oz) const {
        const auto& s=sp_[h.species];
        const float spacing=std::max(float(s.behave.spacingMm)*.001f,float(s.lengthMm)*.0012f);
        const float r=spacing*std::sqrt(float(m)+.5f)*1.1f;
        const float a=float(m)*2.39996323f+detail::unit(detail::mix(h.id+std::uint64_t(m)))*.6f;
        ox=r*dmath::cos(a); oz=r*dmath::sin(a);
    }
    // Steepness of the ground at a point, across `reach` either way.
    float steepness(float x,float z,float reach) const {
        return dmath::hypot(ground_.height(x+reach,z)-ground_.height(x-reach,z),
                            ground_.height(x,z+reach)-ground_.height(x,z-reach))/(2*reach);
    }
    // A herd's seeded path may cross ground too steep to walk, or water. Then it takes another
    // phase, a smaller round or a spot some metres away, whichever has the least of that under the
    // herd; on easy ground nothing changes.
    void easyPath(Herd& h) const {
        const auto& s=sp_[std::size_t(h.species)];
        if (!s.terrain.active) return;
        constexpr int points=16;
        const float walk=float(s.terrain.walkPermille)*.001f;
        const float spread=std::max(float(s.behave.spacingMm)*.001f,float(s.lengthMm)*.0012f)*std::sqrt(float(h.size))*.7f;
        const auto hard=[&](const Herd& c,int most) {
            int n=0;
            for (int j=0;j<points && n<most;++j) {
                float x,z;
                pathAt(c,double(j)*2.399963/double(c.fa),x,z);
                // Every other point is out among the members.
                if (j&1) { x+=spread*dmath::cos(float(j)*1.3f); z+=spread*dmath::sin(float(j)*1.3f); }
                n+=!habitat(s.niche,x,z) || steepness(x,z,1.f)>walk;
            }
            return n;
        };
        int least=hard(h,points);
        const Herd seeded=h;
        for (int k=1;k<=12 && least>0;++k) {
            Herd c=seeded;
            const float size=k<3 ? 1.f : k<6 ? .6f : k<9 ? .35f : .2f;
            c.wanderM*=size; c.fa/=size; c.fb/=size;
            c.pa+=2.094395f*float(k); c.pb-=2.094395f*float(k%2+1);
            if (k>=3) {
                const float a=2.399963f*float(k), far=cfg_.regionM*.2f;
                c.homeX+=far*dmath::cos(a); c.homeZ+=far*dmath::sin(a);
                if (!habitat(s.niche,c.homeX,c.homeZ)) continue;
            }
            if (const int n=hard(c,least);n<least) {
                least=n;
                h.homeX=c.homeX; h.homeZ=c.homeZ; h.wanderM=c.wanderM; h.fa=c.fa; h.fb=c.fb; h.pa=c.pa; h.pb=c.pb;
            }
        }
    }
    // Members of a warm herd have no state of their own: one on a slope it cannot walk is drawn
    // climbing it, up or down, at the slope along its heading.
    void onSlope(Instance& in) const {
        const auto& b=sp_[in.species].terrain;
        if (!b.active) return;
        const float reach=std::clamp(float(b.hipMm)*.001f*in.scale,.6f,1.5f);
        const float dx=reach*dmath::cos(in.yaw), dz=reach*dmath::sin(in.yaw);
        const float grade=(ground_.height(in.x+dx,in.z+dz)-ground_.height(in.x-dx,in.z-dz))/(2*reach);
        const float walk=float(b.walkPermille)*.001f, climb=std::max(float(b.climbPermille)*.001f,walk);
        if (std::fabs(grade)<=walk) return;
        in.motion=traverse::Motion::climb;
        in.grade=std::clamp(grade,-climb,climb);
    }
    float memberScale(const Herd& h,int m) const { return who(h,m,time()).scale; }
    float placeY(int species,float x,float z,float altitude) const {
        const float g=ground_.height(x,z);
        if (sp_[species].niche==Niche::swimmer) return std::min(ground_.sea+altitude,ground_.sea-.2f);
        if (sp_[species].niche==Niche::flyer) return std::max(g,ground_.sea)+altitude;
        return g;
    }
    struct Frame { float x, z, yaw, speed; };   // a warm herd's path point at this tick
    Instance slotInstance(const Herd& h,int m,const Frame* f=nullptr,const Who* known=nullptr) const {
        const double t=time();
        float cx,cz,ox,oz;
        if (f) { cx=f->x; cz=f->z; } else pathAt(h,t,cx,cz);
        const auto w=known ? *known : who(h,m,t);
        if (w.young) {
            // A young one keeps close to its mother's slot.
            slot(h,w.mother,ox,oz);
            const auto& s=sp_[h.species];
            const float near=std::max(float(s.behave.spacingMm)*.001f,float(s.lengthMm)*.0012f)*(w.atHeel ? .45f : .8f);
            const float a=6.283f*detail::unit(detail::mix(h.id*13+std::uint64_t(m)));
            ox+=near*dmath::cos(a); oz+=near*dmath::sin(a);
        } else slot(h,m,ox,oz);
        const float yaw=f ? f->yaw : pathHeading(h,t);
        Instance in;
        in.biome=h.biome;
        in.id=h.id*64+std::uint64_t(m);
        in.species=std::uint16_t(h.species);
        in.line=std::uint16_t(h.line);
        in.x=cx+ox; in.z=cz+oz;
        in.yaw=yaw+.2f*dmath::sin(float(m)*1.7f);
        in.scale=w.scale;
        in.male=w.male; in.young=w.young;
        in.speed=f ? f->speed : pathSpeed(h,t);
        const float stride=std::max(float(sp_[h.species].lengthMm)*.0012f,.05f);
        in.phase=float(std::fmod(double(in.speed)*t/stride+float(m)*.37,1.0));
        if (!h.roam.empty()) {
            // Roaming member: its own offset and velocity on top of the path point's.
            const auto& st=h.roam[std::size_t(m)];
            in.x=cx+float(st.px)*.001f; in.z=cz+float(st.pz)*.001f;
            const float vx=dmath::cos(yaw)*in.speed+float(st.vx)*.001f, vz=dmath::sin(yaw)*in.speed+float(st.vz)*.001f;
            in.speed=dmath::hypot(vx,vz);
            if (in.speed>.15f) in.yaw=dmath::atan2(vz,vx);
            in.phase=h.roamPhase[std::size_t(m)];
        }
        in.y=placeY(h.species,in.x,in.z,h.altitude);
        in.act=Act::calm;
        return in;
    }

    // ------------------------------------------------ tiers
    void tierHerds() {
        int budget=cfg_.promotePerTick;
        std::vector<std::pair<float,int>> up;
        const double t=time();
        for (int i=0;i<int(herds_.size());++i) {
            auto& h=herds_[i];
            if (!h.loaded) continue;
            float x,z;
            if (h.tier==Tier::hot) centroid(h,x,z); else pathAt(h,t,x,z);
            const float d=nearestPlayerM(x,z);
            if (h.tier==Tier::warm) {
                // Displacement from a past hot spell fades back onto the path (about 30 s).
                h.offX*=.999f; h.offZ*=.999f;
                if (h.alarmTick>=0) {
                    // Crowd alarm: the path point flees, the members follow in a wave (LivingCrowd.h).
                    if (t<h.alarmUntil) { h.offX+=h.alarmVx*kDt; h.offZ+=h.alarmVz*kDt; }
                    else { h.alarmTick=-1; h.alarmVx=h.alarmVz=0; }
                }
                if (!marks_.empty() && (tick_+I(h.id%300))%300==0) avoidHome(h);
                if (d<cfg_.hotM) up.push_back({d,i});
            } else if (d>cfg_.coolM) demote(i);
            else if (tick_%30==0) regrow(i);
        }
        std::sort(up.begin(),up.end());
        I agents=I(companions_.size());
        for (const auto& h:herds_) if (h.loaded && h.tier==Tier::hot) for (int a:h.agents) agents+=a>=0;
        for (auto& [d,i]:up) {
            if (budget--<=0) break;
            if (agents+herds_[i].size>I(cfg_.maxAgents)) break;   // the agent cap: farther herds stay formations
            promote(i);
            agents+=herds_[i].size;
        }
    }

    void centroid(const Herd& h,float& x,float& z) const {
        float sx=0, sz=0; int n=0;
        for (int a:h.agents) if (a>=0 && agents_[a].act!=Act::dead) { sx+=agents_[a].x; sz+=agents_[a].z; ++n; }
        if (!n) { pathAt(h,time(),x,z); return; }
        x=sx/float(n); z=sz/float(n);
    }

    int newAgent() {
        if (!freeAgents_.empty()) { const int i=freeAgents_.back(); freeAgents_.pop_back(); agents_[i]=Agent{}; return i; }
        agents_.emplace_back();
        return int(agents_.size())-1;
    }

    void promote(int hi) {
        auto& h=herds_[hi];
        h.tier=Tier::hot;
        h.agents.assign(std::size_t(h.size),-1);
        h.sparT=10.f+20.f*detail::unit(detail::mix(h.id^std::uint64_t(tick_)));
        for (int m=0;m<h.size;++m) {
            if (h.gone(m,time(),cfg_.regrowS)) continue;
            const auto w=who(h,m,time());
            if (!w.present) continue;
            if (h.goneAt[m]>=0) h.goneAt[m]=-1;        // regrown
            const auto in=slotInstance(h,m);
            const int a=newAgent();
            auto& g=agents_[a];
            g.live=true; g.id=in.id; g.herd=hi; g.member=m; g.species=h.species; g.line=h.line;
            g.x=in.x; g.y=in.y; g.z=in.z; g.heading=in.yaw; g.speed=in.speed; g.phase=in.phase; g.scale=in.scale;
            g.male=w.male; g.young=w.young; g.mother=w.mother; g.heel=w.atHeel;
            g.trust=float(h.trust[m]);
            h.agents[m]=a;
        }
        h.roam.clear(); h.slotMm.clear(); h.roamPhase.clear();
        h.alarmTick=-1; h.alarmVx=h.alarmVz=0;
        ++stats_.promoted;
    }

    // A hot herd gets back members whose regrowth time has passed (born or joined from outside),
    // its young are born in the birth window, and young that have grown up leave the young class.
    void regrow(int hi) {
        auto& h=herds_[hi];
        for (int m=0;m<h.size;++m) {
            const auto w=who(h,m,time());
            int a=h.agents[m];
            if (!w.present) {
                // Grown up, not yet born, or not fed by the cell: the slot empties without a death.
                if (a>=0) { agents_[a].live=false; freeAgents_.push_back(a); h.agents[m]=-1; }
                continue;
            }
            if (h.gone(m,time(),cfg_.regrowS)) continue;
            const bool regrown=h.goneAt[m]>=0;
            if (!regrown && a>=0) { if (w.young) { agents_[a].scale=w.scale; agents_[a].heel=w.atHeel; } continue; }
            if (a>=0 && agents_[a].act!=Act::dead) { h.goneAt[m]=-1; continue; }
            h.goneAt[m]=-1;
            if (a<0) { a=newAgent(); h.agents[m]=a; }
            const auto in=slotInstance(h,m);
            float cx,cz; centroid(h,cx,cz);
            float px,pz; pathAt(h,time(),px,pz);
            auto& g=agents_[a];
            g=Agent{};
            g.live=true; g.id=in.id; g.herd=hi; g.member=m; g.species=h.species; g.line=h.line;
            g.x=in.x+cx-px; g.z=in.z+cz-pz;
            if (w.young) {
                const int ma=h.agents[std::size_t(w.mother)];
                if (ma>=0 && agents_[ma].live && agents_[ma].act!=Act::dead) { g.x=agents_[ma].x+.3f; g.z=agents_[ma].z+.3f; }
                events_.push_back({EventKind::born,g.id,g.species,g.x,g.z,g.scale});
                ++stats_.births;
            }
            g.y=placeY(h.species,g.x,g.z,h.altitude);
            g.heading=in.yaw; g.scale=w.young ? w.scale : w.scale*.8f;
            g.male=w.male; g.young=w.young; g.mother=w.mother; g.heel=w.atHeel;
        }
    }

    void demote(int hi) {
        auto& h=herds_[hi];
        float x,z;
        centroid(h,x,z);
        float px,pz;
        const float ox=h.offX, oz=h.offZ;
        h.offX=0; h.offZ=0;
        pathAt(h,time(),px,pz);
        h.offX=x-px; h.offZ=z-pz;
        if (!std::isfinite(h.offX)) { h.offX=ox; h.offZ=oz; }
        for (int m=0;m<int(h.agents.size());++m) {
            const int a=h.agents[m];
            if (a<0) continue;
            auto& g=agents_[a];
            h.trust[m]=std::uint16_t(std::clamp(g.trust,0.f,65535.f));
            if (g.act==Act::dead && h.goneAt[m]<0) h.goneAt[m]=float(time());
            g.live=false;
            freeAgents_.push_back(a);
        }
        // Inside the crowd radius the members keep where the agents left them.
        if (cfg_.crowdM>0 && nearestPlayerM(x,z)<cfg_.crowdM) {
            startRoam(h);
            float cx2,cz2; pathAt(h,time(),cx2,cz2);
            for (int m=0;m<int(h.agents.size());++m) {
                const int a=h.agents[m];
                if (a<0) continue;
                const auto& g=agents_[a];
                auto& st=h.roam[std::size_t(m)];
                st.px=std::int32_t(std::clamp(std::lround((g.x-cx2)*1000.f),-long(crowd::kMaxOffset),long(crowd::kMaxOffset)));
                st.pz=std::int32_t(std::clamp(std::lround((g.z-cz2)*1000.f),-long(crowd::kMaxOffset),long(crowd::kMaxOffset)));
                h.roamPhase[std::size_t(m)]=g.phase;
            }
        }
        h.agents.clear();
        h.tier=Tier::warm;
        ++stats_.demoted;
    }

    // ------------------------------------------------ player commands
    int nearestAgent(const Player& pl,float reach,bool front) const {
        int best=-1; float bd=reach;
        const float fx=pl.vx, fz=pl.vz, fl=dmath::hypot(fx,fz);
        for (int i=0;i<int(agents_.size());++i) {
            const auto& g=agents_[i];
            if (!g.live || g.act==Act::dead) continue;
            const float dx=g.x-pl.x, dz=g.z-pl.z, d=dmath::hypot(dx,dz);
            if (d>=bd) continue;
            if (front && fl>.1f && (dx*fx+dz*fz)<0) continue;
            bd=d; best=i;
        }
        return best;
    }

    void applyCommands() {
        for (const auto& c:commands_) {
            if (c.player<0 || c.player>=int(players_.size())) continue;
            const auto& pl=players_[std::size_t(c.player)];
            if (c.kind==CommandKind::order) {
                for (int a:companions_) {
                    auto& g=agents_[a];
                    if (g.owner!=c.player) continue;
                    g.order=c.order; g.stayX=g.x; g.stayZ=g.z;
                    g.act=c.order==Order::stay ? Act::stay : c.order==Order::guard ? Act::guard : Act::follow;
                    events_.push_back({EventKind::ordered,g.id,g.species,g.x,g.z,g.scale});
                }
                continue;
            }
            if (c.kind==CommandKind::breed) { breedCompanions(c.player,c.reachM); continue; }
            if (c.kind==CommandKind::ride || c.kind==CommandKind::dismount || c.kind==CommandKind::pack) { rideCommand(c); continue; }
            const int a=nearestAgent(pl,c.reachM,c.kind==CommandKind::strike);
            if (a<0) continue;
            auto& g=agents_[a];
            const auto& r=sp_[g.species].reaction;
            if (c.kind==CommandKind::feed) {
                // Food is taken only by an animal that is not fleeing and trusts the player a little,
                // or is curious; a fleeing one refuses.
                if (g.act==Act::flee || g.act==Act::attack || r.tameTrust<=0 || g.cooldown>0 || (g.herd>=0 && fearOf(herds_[g.herd],time())>.6f)) {
                    events_.push_back({EventKind::refused,g.id,g.species,g.x,g.z,g.scale});
                    continue;
                }
                g.trust=std::min(g.trust+float(r.trustPerFeed),float(r.tameTrust)*1.5f);
                g.cooldown=3;
                // Herd mates watch: they take on a share of the trust (up to the habituation cap).
                if (g.herd>=0) {
                    const float share=float(sp_[g.species].memory.learnPermille)*.001f*.25f;
                    for (int o:herds_[g.herd].agents) if (o>=0 && o!=a && agents_[o].act!=Act::dead)
                        agents_[o].trust=std::max(agents_[o].trust,std::min(agents_[o].trust+float(r.trustPerFeed)*share,float(r.tameTrust)*.6f));
                }
                events_.push_back({EventKind::fed,g.id,g.species,g.x,g.z,g.scale});
                if (g.trust>=float(r.tameTrust) && g.herd>=0) tame(a,c.player);
            } else if (c.kind==CommandKind::strike) {
                kill(a,false,pl.x,pl.z);
                ++stats_.kills;
            } else if (c.kind==CommandKind::scare) {
                g.trust=std::max(0.f,g.trust-float(r.scareLoss));
                if (g.herd>=0) frighten(herds_[g.herd],sp_[g.species].memory.fearStrike);
                panicHerd(g,pl.x,pl.z);
            }
        }
        commands_.clear();
    }

    void tame(int a,int owner) {
        auto& g=agents_[a];
        g.owner=owner; g.rider=-1;
        auto& h=herds_[g.herd];
        // The animal leaves its herd: its slot counts as gone until the herd regrows it.
        h.goneAt[g.member]=float(time());
        h.agents[g.member]=-1;
        g.herd=-1;
        g.act=Act::follow;
        g.order=Order::follow;
        companions_.push_back(a);
        // The tamed animal joins the stock with its herd's gene line.
        const auto& s=sp_[g.species];
        ecosystem::Genome line{};
        line.fill(128);
        if (!s.lines.empty()) line=s.lines[std::size_t(g.line)%s.lines.size()];
        const auto kept=husbandry::founder(g.species,line,g.id,true);
        stock_.add(kept);
        g.kept=kept.id;
        ++stats_.tamed;
        events_.push_back({EventKind::tamed,g.id,g.species,g.x,g.z,g.scale});
    }

    // Two companions of one player, of one species and opposite sex near that player raise their
    // young: it is born next to the mother as a new companion of the same player, sized by its
    // own size gene.
    void breedCompanions(int player,float reach) {
        const float r=std::max(reach,6.f);
        const auto& pl=players_[std::size_t(player)];
        for (std::size_t i=0;i<companions_.size();++i) {
            auto& ga=agents_[companions_[i]];
            const auto* ma=stock_.find(ga.kept);
            if (!ma || ga.owner!=player || ga.cooldown>0 || dmath::hypot(ga.x-pl.x,ga.z-pl.z)>r) continue;
            for (std::size_t j=i+1;j<companions_.size();++j) {
                auto& gb=agents_[companions_[j]];
                const auto* mb=stock_.find(gb.kept);
                if (!mb || gb.owner!=player || gb.cooldown>0 || mb->species!=ma->species || mb->female==ma->female) continue;
                if (dmath::hypot(gb.x-pl.x,gb.z-pl.z)>r) continue;
                const auto child=stock_.breed(*ma,*mb);
                const Agent& mother=ma->female ? ga : gb;
                const float mx=mother.x, mz=mother.z, heading=mother.heading;
                const int line=mother.line;
                const float base=mother.scale*1000.f/float(husbandry::lengthPermille((ma->female ? ma : mb)->genes[ecosystem::size]));
                ga.cooldown=gb.cooldown=30.f;   // before newAgent: it may move the agents
                stock_.add(child);
                const int c=newAgent();
                auto& g=agents_[c];
                g.live=true; g.id=child.id; g.species=child.species; g.kept=child.id;
                g.line=line; g.x=mx+1.f; g.z=mz; g.y=height(g.x,g.z); g.heading=heading;
                g.scale=std::clamp(base*float(husbandry::lengthPermille(child.genes[ecosystem::size]))*.001f,.3f,3.f);
                g.act=Act::follow; g.order=Order::follow; g.cooldown=30.f;
                g.owner=player; g.rider=-1;
                companions_.push_back(c);
                events_.push_back({EventKind::born,g.id,g.species,g.x,g.z,g.scale});
                return;
            }
        }
    }

    void kill(int a,bool byPredator,float byX=0,float byZ=0) {
        auto& g=agents_[a];
        if (g.act==Act::dead) return;
        g.act=Act::dead;
        g.speed=0;
        if (g.motion==traverse::Motion::jump) g.y=placeY(g.species,g.x,g.z,0);   // caught in the air
        g.motion=traverse::Motion::gait;
        const bool predator=sp_[g.species].niche==Niche::predator;
        // A kill by the player takes one animal's share of the cell (predators' kills are in the model).
        if (!byPredator && eco_.params().present && (g.species==grazers_ || (g.species==predators_ && eco_.params().predators))) {
            auto& c=eco_.touch(I(g.x*1000.f),I(g.z*1000.f));
            I& level=g.species==grazers_ ? c.g : c.p;
            level=std::max<I>(level-I(1e6f/perCell(g.species)),0);
        }
        if (!byPredator || !predator) markDanger(g.x,g.z,byPredator ? .6f : 1.f,predator && !byPredator);
        if (g.herd>=0) {
            if (!byPredator) {
                harvest_[std::size_t(g.species)].add(herds_[g.herd].line);
                frighten(herds_[g.herd],sp_[g.species].memory.fearKill);
            }
            herds_[g.herd].goneAt[g.member]=float(time());
            panicHerd(g,byPredator ? g.tx : byX,byPredator ? g.tz : byZ);
        } else {
            companions_.erase(std::remove(companions_.begin(),companions_.end(),a),companions_.end());
            stock_.remove(g.kept);
            g.live=false; freeAgents_.push_back(a);
        }
        events_.push_back({byPredator ? EventKind::preyed : EventKind::killed,g.id,g.species,g.x,g.z,g.scale});
    }

    void panicHerd(const Agent& src,float tx,float tz) {
        if (src.herd<0) return;
        auto& h=herds_[src.herd];
        const float fleeS=float(sp_[h.species].reaction.fleeMs)*.001f;
        for (int b:h.agents) {
            if (b<0) continue;
            auto& o=agents_[b];
            if (o.act==Act::dead || o.act==Act::charge || o.act==Act::defend) continue;
            if (o.act!=Act::flee) ++stats_.alarms;
            o.act=Act::flee; o.panic=fleeS; o.tx=tx; o.tz=tz;
        }
        alarmNear(src.x,src.z,tx,tz);
    }

    // ------------------------------------------------ crowd: warm herds member by member
    void startRoam(Herd& h) {
        const std::size_t n=std::size_t(h.size);
        h.roam.clear();
        // Formation offsets as slotInstance places them (young ones beside their mothers).
        float cx,cz; pathAt(h,time(),cx,cz);
        std::vector<std::array<float,2>> off(n);
        for (int m=0;m<h.size;++m) { const auto in=slotInstance(h,m); off[std::size_t(m)]={in.x-cx,in.z-cz}; }
        h.roam.assign(n,{});
        h.slotMm.resize(n);
        h.roamPhase.resize(n);
        for (int m=0;m<h.size;++m) {
            const float ox=off[std::size_t(m)][0], oz=off[std::size_t(m)][1];
            auto& sm=h.slotMm[std::size_t(m)];
            sm[0]=std::int32_t(std::clamp(std::lround(ox*1000.f),-long(crowd::kMaxOffset),long(crowd::kMaxOffset)));
            sm[1]=std::int32_t(std::clamp(std::lround(oz*1000.f),-long(crowd::kMaxOffset),long(crowd::kMaxOffset)));
            h.roam[std::size_t(m)].px=sm[0]; h.roam[std::size_t(m)].pz=sm[1];
            h.roamPhase[std::size_t(m)]=detail::unit(detail::mix(h.id+std::uint64_t(m)*7));
        }
    }

    // A panic at (x, z) from a threat at (tx, tz) alarms the warm crowd herds around it.
    void alarmNear(float x,float z,float tx,float tz) {
        if (cfg_.crowdM<=0) return;
        const double t=time();
        for (auto& h:herds_) {
            if (!h.loaded || h.tier!=Tier::warm || h.roam.empty() || h.alarmTick>=0) continue;
            float cx,cz; pathAt(h,t,cx,cz);
            if (dmath::hypot(cx-x,cz-z)>cfg_.alarmM) continue;
            const auto& s=sp_[h.species];
            float dx=cx-tx, dz=cz-tz;
            const float dl=dmath::hypot(dx,dz);
            if (dl<1e-3f) { dx=1; dz=0; } else { dx/=dl; dz/=dl; }
            const float run=std::max(float(s.behave.sprintMmS)*.001f,.5f)*.8f;
            h.alarmTick=tick_; h.alarmVx=dx*run; h.alarmVz=dz*run;
            h.alarmUntil=t+std::max(float(s.reaction.fleeMs)*.001f,2.f);
            ++stats_.crowdAlarms;
        }
    }

    void crowdStep() {
        const auto t0=clock();
        stats_.crowdHerds=stats_.crowdMembers=0;
        stats_.crowdGpu=false;
        if (cfg_.crowdM<=0) return;
        batch_.tick=std::uint32_t(tick_);
        batch_.members.clear(); batch_.herds.clear(); batch_.state.clear();
        rows_.clear();
        const double t=time();
        for (int i=0;i<int(herds_.size());++i) {
            auto& h=herds_[i];
            if (!h.loaded || h.tier!=Tier::warm) continue;
            float cx,cz; pathAt(h,t,cx,cz);
            const float d=nearestPlayerM(cx,cz);
            if (h.roam.empty()) { if (d>=cfg_.crowdM) continue; startRoam(h); }
            else if (d>cfg_.crowdM*1.15f) { h.roam.clear(); h.slotMm.clear(); h.roamPhase.clear(); continue; }
            const auto& s=sp_[h.species];
            const auto& b=s.behave;
            const float spacing=std::max(float(b.spacingMm)*.001f,float(s.lengthMm)*.0012f);
            const float cruise=std::max(float(b.cruiseMmS)*.001f,.05f);
            crowd::Herd ch;
            ch.base=std::int32_t(batch_.members.size());
            ch.count=std::int32_t(h.size);
            ch.spacing=std::int32_t(std::lround(spacing*1000.f));
            ch.cruise=std::int32_t(std::lround(std::min(cruise,30.f)*1000.f));
            ch.sprint=std::int32_t(std::lround(std::min(std::max(float(b.sprintMmS)*.001f,cruise*1.5f),30.f)*1000.f));
            ch.graze=std::int32_t(std::lround(std::min(spacing*.6f,8.f)*1000.f));
            ch.seed=std::int32_t(std::uint32_t(h.id^(h.id>>32)));
            ch.period=150+std::int32_t(h.id%150);
            if (h.alarmTick>=0) {
                ch.alarmX=std::int32_t(std::lround(h.alarmVx*1000.f)); ch.alarmZ=std::int32_t(std::lround(h.alarmVz*1000.f));
                ch.alarmTick=std::int32_t(h.alarmTick);
            }
            batch_.herds.push_back(ch);
            const std::int32_t row=std::int32_t(batch_.herds.size())-1;
            for (int m=0;m<h.size;++m) {
                const auto& sm=h.slotMm[std::size_t(m)];
                batch_.members.push_back({sm[0],sm[1],row,m});
                batch_.state.push_back(h.roam[std::size_t(m)]);
            }
            rows_.push_back(i);
        }
        if (rows_.empty()) { stats_.crowdUs=(clock()-t0)*1e6; return; }
        bool gpu=solver_ && solver_(batch_,next_) && next_.size()==batch_.members.size();
        if (!gpu) crowd::step(batch_,next_);
        for (std::size_t r=0;r<rows_.size();++r) {
            auto& h=herds_[std::size_t(rows_[r])];
            const auto& ch=batch_.herds[r];
            const auto& s=sp_[h.species];
            const float stride=std::max(float(s.lengthMm)*.0012f,.05f);
            const float yaw=pathHeading(h,t), spd=pathSpeed(h,t);
            for (int m=0;m<h.size;++m) {
                const auto& st=next_[std::size_t(ch.base+m)];
                h.roam[std::size_t(m)]=st;
                const float vx=dmath::cos(yaw)*spd+float(st.vx)*.001f, vz=dmath::sin(yaw)*spd+float(st.vz)*.001f;
                auto& ph=h.roamPhase[std::size_t(m)];
                ph=std::fmod(ph+dmath::hypot(vx,vz)*kDt/stride,1.f);
            }
        }
        stats_.crowdHerds=I(rows_.size());
        stats_.crowdMembers=I(batch_.members.size());
        stats_.crowdGpu=gpu;
        stats_.crowdUs=(clock()-t0)*1e6;
    }

    // ------------------------------------------------ hot agents
    void updateAgents() {
        const float dt=kDt;
        // Stance of every player: still, walking, running; crouching halves how alarming one is.
        std::vector<float> speeds, threats;
        for (const auto& pl:players_) {
            const float v=dmath::hypot(pl.vx,pl.vz);
            float k=v<.3f ? .7f : v<2.5f ? 1.f : 1.6f;
            if (pl.crouch) k*=.55f;
            if (!pl.active || pl.health<=0) k=0;
            speeds.push_back(v); threats.push_back(k);
        }
        // Per-herd centroids and the nearest predator for every prey herd.
        const double t=time();
        std::vector<int> hunters;
        for (int i=0;i<int(agents_.size());++i) if (agents_[i].live && agents_[i].act!=Act::dead && sp_[agents_[i].species].niche==Niche::predator) hunters.push_back(i);
        for (int hi=0;hi<int(herds_.size());++hi) {
            auto& h=herds_[hi];
            if (!h.loaded || h.tier!=Tier::hot) continue;
            const auto& s=sp_[h.species];
            const auto& r=s.reaction;
            const auto& b=s.behave;
            float cx,cz;
            centroid(h,cx,cz);
            float ax,az;            // where the herd wants to be: its path
            pathAt(h,t,ax,az);
            const float cruise=std::max(float(b.cruiseMmS)*.001f,.05f)*float(std::max<I>(b.activityPermille,150))*.001f;
            const float sprint=std::max(float(b.sprintMmS)*.001f,cruise*1.5f);
            const float spacing=std::max(float(b.spacingMm)*.001f,float(s.lengthMm)*.0012f);
            // A hunted species flees from farther away.
            const float wary=float(husbandry::wariness(harvest_[std::size_t(h.species)]))*.001f;
            // This herd's own fear of the player (Memory.h): flight from up to 2.5 times as far.
            const float herdFear=std::min(fearOf(h,t),1.f);
            const float afraid=1.f+1.5f*herdFear;
            const float lengthM=float(s.lengthMm)*.001f;
            // Social order: the leader (matriarch or alpha) and the two top males (Social.h).
            const auto& so=s.social;
            const bool rut=so.present && window(so.matingStart,so.matingLength,yearPhaseAt(t));
            int lead=-1, top=-1, top2=-1;
            {
                float lr=-1e9f, tr=-1e9f, tr2=-1e9f;
                for (int m=0;m<int(h.agents.size());++m) {
                    const int a=h.agents[m];
                    if (a<0 || agents_[a].act==Act::dead) continue;
                    auto& g=agents_[a];
                    g.leader=false;
                    if (g.young) continue;
                    const auto w=who(h,m,t);
                    const float score=so.leader==social::Leader::matriarch ? (female(h,m) ? w.seniority : -1.f) : w.rank;
                    if (so.leader!=social::Leader::none && score>lr) { lr=score; lead=a; }
                    if (g.male) {
                        if (w.rank>tr) { top2=top; tr2=tr; top=a; tr=w.rank; }
                        else if (w.rank>tr2) { top2=a; tr2=w.rank; }
                    }
                }
                if (lead>=0) agents_[lead].leader=true;
            }
            // The rut: the two top males of a herd spar every half minute or so.
            if (rut && so.display==social::Display::spar && top>=0 && top2>=0) {
                h.sparT-=dt;
                auto& A=agents_[top]; auto& B=agents_[top2];
                if (h.sparT<=0 && A.act==Act::calm && B.act==Act::calm) {
                    A.act=B.act=Act::display; A.actT=B.actT=6.f; A.foe=top2; B.foe=top;
                    events_.push_back({EventKind::display,A.id,A.species,A.x,A.z,A.scale});
                    ++stats_.displays;
                    h.sparT=20.f+20.f*detail::unit(detail::mix(h.id^std::uint64_t(tick_)));
                }
            }
            for (int m=0;m<int(h.agents.size());++m) {
                const int ai=h.agents[m];
                if (ai<0) continue;
                auto& g=agents_[ai];
                if (g.act==Act::dead) continue;
                if (g.cooldown>0) g.cooldown-=dt;
                // The player this animal reacts to: the nearest one that is a threat at all.
                std::size_t pk=0;
                if (players_.size()>1) {
                    float best=1e30f;
                    for (std::size_t k=0;k<players_.size();++k) {
                        if (threats[k]<=0) continue;
                        const float d=dmath::hypot(g.x-players_[k].x,g.z-players_[k].z);
                        if (d<best) { best=d; pk=k; }
                    }
                }
                Player& P=players_[pk];
                const float pv=speeds[pk], threat=threats[pk];
                const float pdx=g.x-P.x, pdz=g.z-P.z, pd=dmath::hypot(pdx,pdz)+1e-3f;
                // Trust shortens the flight distance: a habituated animal lets the player close.
                const float trustK=r.tameTrust>0 ? std::clamp(g.trust/float(r.tameTrust),0.f,1.f) : 0.f;
                // Fear of the player and a remembered dangerous place widen both distances.
                const float place=marks_.empty() ? 0.f : std::min(dangerAt(g.species,g.x,g.z,t),1.f);
                const float fid=float(r.flightMm)*.001f*wary*afraid*threat*(1.f-.9f*trustK)*(1.f+.5f*place);
                const float alert=float(r.alertMm)*.001f*wary*afraid*threat*(1.f-.8f*trustK)*(1.f+float(s.memory.vigilancePermille)*.001f*place);
                float wantX=0, wantZ=0, want=0;
                // Song in the breeding season: a calm bird sings now and then (no change of course).
                if (rut && so.display==social::Display::song && g.act==Act::calm && !g.young &&
                    detail::unit(detail::mix(g.id^std::uint64_t(tick_)*0x2545f4914f6cdd1dULL))<dt/40.f) {
                    g.act=Act::display; g.actT=3.f; g.foe=-1;
                    events_.push_back({EventKind::display,g.id,g.species,g.x,g.z,g.scale});
                    ++stats_.displays;
                }
                if (s.niche==Niche::predator) {
                    predatorStep(g,h,s,P,cx,cz,ax,az,cruise,sprint,pd,threat,lead,herdFear,wantX,wantZ,want,dt);
                } else {
                    // Prey: predators in sight panic the herd; a mother runs at one after her young.
                    for (int p:hunters) {
                        const auto& q=agents_[p];
                        const float d=dmath::hypot(q.x-g.x,q.z-g.z);
                        if (!g.young && so.defendMassMg>0 && q.target>=0 && g.act!=Act::charge) {
                            const auto& y=agents_[q.target];
                            const I guard=so.defendMassMg*(g.male ? so.malePermille : 1000)/1000;
                            if (y.live && y.young && y.herd==g.herd && y.mother==g.member && sp_[q.species].massMg<=guard &&
                                d<std::max(float(b.senseMm)*.0005f,15.f)) {
                                if (g.act!=Act::defend) { g.act=Act::defend; g.foe=p; g.actT=8.f; }
                                continue;
                            }
                        }
                        if (g.act==Act::defend) continue;
                        // A rushing predator inside the flight distance is noticed within about a second
                        // (startle delay, seeded per animal and tick); one walking close is noticed at once.
                        const bool rush=(q.hunting || q.act==Act::stalk || q.act==Act::attack) && d<float(r.flightMm)*.001f &&
                            detail::unit(detail::mix(g.id^std::uint64_t(tick_)*0x9e3779b97f4a7c15ULL))<dt/.9f;
                        if (rush || d<float(r.flightMm)*.001f*.3f) {
                            if (g.act!=Act::flee) ++stats_.alarms;
                            g.act=Act::flee; g.panic=float(r.fleeMs)*.001f; g.tx=q.x; g.tz=q.z;
                        }
                    }
                    // A curious animal walking up to a still player does not bolt at its own approach.
                    const bool approaching=g.act==Act::curious && pv<.5f;
                    if (threat>0 && pd<fid && g.act!=Act::flee && g.act!=Act::charge && g.act!=Act::defend && !approaching) {
                        // A rut male or a mother with a calf at heel rushes the player; the rest run. The
                        // herd's top male answers an alarm raised by any member if the player is in sight.
                        int c=charger(h,g,ai,top,rut,trustK) ? ai : -1;
                        if (c<0 && top>=0 && top!=ai) {
                            const auto& T=agents_[top];
                            const float tk=r.tameTrust>0 ? std::clamp(T.trust/float(r.tameTrust),0.f,1.f) : 0.f;
                            if (T.act!=Act::flee && dmath::hypot(T.x-P.x,T.z-P.z)<alert && charger(h,T,top,top,rut,tk)) c=top;
                        }
                        if (c>=0) {
                            auto& C=agents_[c];
                            events_.push_back({EventKind::charged,C.id,C.species,C.x,C.z,C.scale});
                            ++stats_.charges;
                            panicHerd(g,P.x,P.z);
                            C.act=Act::charge; C.actT=5.f; C.struck=false;
                        } else {
                            events_.push_back({EventKind::fled,g.id,g.species,g.x,g.z,g.scale});
                            frighten(h,s.memory.fearChase);
                            panicHerd(g,P.x,P.z);
                        }
                    } else if (g.act==Act::calm && threat>0 && pd<alert) {
                        g.act=Act::alert; g.timer=2.f;
                        events_.push_back({EventKind::alarmed,g.id,g.species,g.x,g.z,g.scale});
                    }
                    // Habituation: a player who stays calm within sight (still, or slow and crouched)
                    // slowly earns up to 60 % of the trust taming needs; feeding gives the rest.
                    if (r.tameTrust>0 && threat>0 && herdFear<.3f && g.act!=Act::flee && pd<alert*1.5f && (pv<.3f || (P.crouch && pv<1.f)))
                        g.trust=std::max(g.trust,std::min(g.trust+float(r.tameTrust)/90.f*dt,float(r.tameTrust)*.6f));
                    const int ma=g.young && g.mother>=0 && g.mother<int(h.agents.size()) ? h.agents[std::size_t(g.mother)] : -1;
                    const Agent* mom=ma>=0 && agents_[ma].live && agents_[ma].act!=Act::dead ? &agents_[ma] : nullptr;
                    if (g.act==Act::charge) {
                        g.actT-=dt;
                        wantX=-pdx/pd; wantZ=-pdz/pd; want=sprint;
                        if (!g.struck && pd<lengthM*.6f+.8f) {
                            P.health=std::max(0.f,P.health-float(std::clamp<I>(massRoot4(s.massMg)/25,10,250)));
                            g.struck=true;
                            ++stats_.bites;
                            events_.push_back({EventKind::bitten,g.id,g.species,g.x,g.z,g.scale});
                        }
                        if (g.struck || g.actT<=0 || threat<=0) { g.act=Act::flee; g.panic=float(r.fleeMs)*.0005f; g.tx=P.x; g.tz=P.z; }
                    } else if (g.act==Act::defend) {
                        g.actT-=dt;
                        Agent* q=g.foe>=0 && g.foe<int(agents_.size()) ? &agents_[g.foe] : nullptr;
                        if (!q || !q->live || q->act==Act::dead || q->act==Act::flee || q->target<0 || g.actT<=0) { g.act=Act::alert; g.timer=3.f; }
                        else {
                            const float dx=q->x-g.x, dz=q->z-g.z, d=dmath::hypot(dx,dz)+1e-3f;
                            wantX=dx/d; wantZ=dz/d; want=sprint;
                            if (d<lengthM*.8f+.5f) {
                                // The predator gives up the young and keeps off for a while.
                                q->act=Act::flee; q->panic=4.f; q->tx=g.x; q->tz=g.z; q->target=-1; q->hunting=false; q->cooldown=20.f;
                                events_.push_back({EventKind::defended,g.id,g.species,g.x,g.z,g.scale});
                                ++stats_.defended;
                                g.act=Act::alert; g.timer=3.f;
                            }
                        }
                    } else if (g.act==Act::flee) {
                        g.panic-=dt;
                        if (threat>0 && pd<fid*1.3f) { g.tx=P.x; g.tz=P.z; g.panic=std::max(g.panic,1.f); }
                        float fx=g.x-g.tx, fz=g.z-g.tz;
                        const float fl=dmath::hypot(fx,fz)+1e-3f;
                        wantX=fx/fl; wantZ=fz/fl;
                        // A young one at heel runs to its mother's side.
                        if (mom && g.heel && mom->act!=Act::defend && mom->act!=Act::charge) {
                            const float dx=mom->x-g.x, dz=mom->z-g.z, d=dmath::hypot(dx,dz)+1e-3f;
                            if (d>spacing) { wantX=wantX*.4f+dx/d*.8f; wantZ=wantZ*.4f+dz/d*.8f; }
                        }
                        // Small (young, light) members run a little slower: they are the ones caught.
                        want=(g.stamina>0 ? sprint : cruise*1.3f)*std::clamp(.7f+.3f*g.scale,.8f,1.05f);
                        g.stamina=std::max(0.f,g.stamina-dt/std::max(float(b.enduranceMs)*.001f,1.f));
                        if (g.panic<=0) g.act=Act::alert, g.timer=3.f;
                    } else {
                        g.stamina=std::min(1.f,g.stamina+dt/std::max(float(b.restMs)*.001f,1.f));
                        if (g.act==Act::alert) {
                            // Stops and watches: faces the player, drifts back to calm.
                            g.timer-=dt;
                            g.heading=turnTo(g.heading,dmath::atan2(-pdz,-pdx),turnInPlace(g,s)*dt);
                            want=0;
                            if (g.timer<=0 && pd>alert) g.act=Act::calm;
                            if (g.timer<=0 && trustK>.5f) g.act=Act::curious;
                        } else if (g.act==Act::curious) {
                            // A trusting animal walks up to a still player and waits near.
                            if (pv<.5f && pd>2.f) { wantX=-pdx/pd; wantZ=-pdz/pd; want=cruise*.6f; }
                            if (trustK<.4f || pd>float(r.alertMm)*.002f+5) g.act=Act::calm;
                        } else if (trustK>.5f && threat>0 && pv<.3f && pd<float(r.alertMm)*.001f) {
                            g.act=Act::curious;
                        } else if (g.act==Act::display) {
                            // Sparring: square up to the rival a body length away, then go back to grazing.
                            g.actT-=dt;
                            const Agent* f=g.foe>=0 && g.foe<int(agents_.size()) && agents_[g.foe].live && agents_[g.foe].act!=Act::dead ? &agents_[g.foe] : nullptr;
                            if (f) {
                                const float dx=f->x-g.x, dz=f->z-g.z, d=dmath::hypot(dx,dz)+1e-3f;
                                if (d>lengthM*1.1f) { wantX=dx/d; wantZ=dz/d; want=cruise; }
                                else g.heading=turnTo(g.heading,dmath::atan2(dz,dx),turnInPlace(g,s)*dt);
                            }
                            if (g.actT<=0) g.act=Act::calm;
                        } else {
                            // Calm: follow the leader (or the path) with the herd, keep spacing; a young
                            // one keeps at its mother's side.
                            float ox,oz; slot(h,m,ox,oz);
                            float tx=ax+ox, tz=az+oz;
                            if (lead>=0 && lead!=ai) {
                                const auto& L=agents_[lead];
                                float lx,lz; slot(h,L.member,lx,lz);
                                tx=L.x+ox-lx; tz=L.z+oz-lz;
                            }
                            if (mom) {
                                const float back=spacing*(g.heel ? .5f : .9f);
                                const float side=(g.member&1) ? .35f : -.35f;
                                tx=mom->x-dmath::cos(mom->heading)*back-dmath::sin(mom->heading)*back*side;
                                tz=mom->z-dmath::sin(mom->heading)*back+dmath::cos(mom->heading)*back*side;
                            }
                            const float dx=tx-g.x, dz=tz-g.z, d=dmath::hypot(dx,dz);
                            // A calm animal does not walk into its own flight distance: it waits.
                            const bool blocked=threat>0 && dmath::hypot(tx-P.x,tz-P.z)<fid*1.6f && pd<fid*2.5f;
                            if (d>.3f && !blocked) { wantX=dx/d; wantZ=dz/d; want=std::min(cruise*std::clamp(d/3.f,.3f,1.6f),sprint); }
                        }
                    }
                }
                // A remembered dangerous place: keep off it while not running or fighting.
                if (!marks_.empty() && g.act!=Act::flee && g.act!=Act::charge && g.act!=Act::defend && g.act!=Act::attack && g.act!=Act::stalk) {
                    float ux,uz,here;
                    if (dangerAway(g.species,g.x,g.z,ux,uz,here)) {
                        const float k=std::min(here,1.f);
                        wantX+=ux*k*3.f; wantZ+=uz*k*3.f;
                        want=std::max(want,cruise*(.6f+.6f*k));
                    }
                }
                // Separation inside the herd.
                for (int o:h.agents) {
                    if (o<0 || o==ai) continue;
                    const auto& q=agents_[o];
                    if (q.act==Act::dead) continue;
                    const float dx=g.x-q.x, dz=g.z-q.z, d2=dx*dx+dz*dz;
                    if (d2<spacing*spacing && d2>1e-6f) {
                        const float d=std::sqrt(d2), k=(spacing-d)/spacing;
                        wantX+=dx/d*k*1.5f; wantZ+=dz/d*k*1.5f;
                        want=std::max(want,cruise*.5f*k);
                    }
                }
                move(g,s,h.altitude,wantX,wantZ,want,dt);
            }
        }
        companionsStep(dt);
    }

    // Stands up to the player instead of running: the top male of a sparring species in the rut, or
    // a mother whose young is at heel close by, when the player is not heavier than it can take on.
    bool charger(const Herd& h,const Agent& g,int ai,int top,bool rut,float trustK) const {
        const auto& s=sp_[h.species];
        const auto& so=s.social;
        if (so.defendMassMg<=0 || g.young || trustK>.3f) return false;
        const I own=so.defendMassMg*(g.male ? so.malePermille : 1000)/1000;
        if (own<75000000) return false;
        if (rut && ai==top && so.display==social::Display::spar) return true;
        for (int a:h.agents) {
            if (a<0) continue;
            const auto& y=agents_[a];
            if (y.young && y.heel && y.mother==g.member && y.act!=Act::dead && dmath::hypot(y.x-g.x,y.z-g.z)<15.f) return true;
        }
        return false;
    }

    void predatorStep(Agent& g,Herd& h,const Species& s,Player& P,float cx,float cz,float ax,float az,float cruise,float sprint,
                      float pd,float threat,int lead,float herdFear,float& wantX,float& wantZ,float& want,float dt) {
        const auto& r=s.reaction;
        const auto& b=s.behave;
        const float pdx=g.x-P.x, pdz=g.z-P.z;
        int pack=0;
        for (int o:h.agents) pack+=o>=0 && agents_[o].act!=Act::dead;
        // Gives way to a player who comes too close, unless already attacking or tame enough.
        const float trustK=r.tameTrust>0 ? std::clamp(g.trust/float(r.tameTrust),0.f,1.f) : 0.f;
        // A pack that lost one of its own to the player remembers: it stops hunting the player and
        // keeps its distance until the fear fades.
        const bool playerTarget=threat>0 && r.attackMm>0 && P.health>0 &&
            float(s.massMg)*float(pack)*4.f>=75e6f && trustK<.3f && herdFear<.4f;
        if (playerTarget==false && (g.act==Act::stalk || g.act==Act::attack) && herdFear>=.4f) g.act=Act::calm;
        if (g.act!=Act::attack && g.act!=Act::stalk && threat>0 && pd<float(r.flightMm)*.001f*threat*(1-.9f*trustK)*(1.f+2.f*herdFear) && !playerTarget) {
            g.act=Act::flee; g.panic=float(r.fleeMs)*.001f; g.tx=P.x; g.tz=P.z;
        }
        if (g.act==Act::flee) {
            g.panic-=dt;
            const float fx=g.x-g.tx, fz=g.z-g.tz, fl=dmath::hypot(fx,fz)+1e-3f;
            wantX=fx/fl; wantZ=fz/fl; want=sprint;
            if (g.panic<=0) g.act=Act::calm;
            return;
        }
        // Stalk the player: approach at a walk, then charge from attack range.
        if (playerTarget && (g.act==Act::stalk || g.act==Act::attack || pd<float(r.stalkMm)*.001f)) {
            if (g.act!=Act::stalk && g.act!=Act::attack) { g.act=Act::stalk; g.stamina=1; }
            const float dx=-pdx/(pd+1e-3f), dz=-pdz/(pd+1e-3f);
            wantX=dx; wantZ=dz;
            if (g.act==Act::stalk) {
                want=cruise*.8f;
                if (pd<float(r.attackMm)*.001f*1.5f) g.act=Act::attack;
                if (pd>float(r.stalkMm)*.001f*1.5f) g.act=Act::calm;
            } else {
                want=g.stamina>0 ? sprint : cruise;
                g.stamina=std::max(0.f,g.stamina-dt/std::max(float(b.enduranceMs)*.001f,1.f));
                if (pd<std::max(float(s.lengthMm)*.001f,.6f)+.5f && g.cooldown<=0) {
                    P.health=std::max(0.f,P.health-float(r.biteDamage));
                    g.cooldown=1.5f;
                    ++stats_.bites;
                    events_.push_back({EventKind::bitten,g.id,g.species,g.x,g.z,g.scale});
                }
                if (g.stamina<=0 && pd>float(r.attackMm)*.001f*2) g.act=Act::calm;
            }
            return;
        }
        if (g.act==Act::stalk || g.act==Act::attack) g.act=Act::calm;
        // Hunt prey: the nearest hot non-predator agent within sense, chased while stamina lasts.
        if (g.target>=0) {
            const auto& q=agents_[g.target];
            if (!q.live || q.act==Act::dead || q.herd<0) { g.target=-1; g.hunting=false; }
        }
        // Hungry: pick the nearest hot grazer, walk up to it, then rush it from sensing range.
        if (g.target<0 && g.cooldown<=0 && g.stamina>.8f) {
            float best=150.f;
            for (int i=0;i<int(agents_.size());++i) {
                const auto& q=agents_[i];
                if (!q.live || q.act==Act::dead || q.herd<0 || sp_[q.species].niche!=Niche::grazer) continue;
                // Young ones are easier: a hunter takes a calf twice as far away over an adult.
                const float d=dmath::hypot(q.x-g.x,q.z-g.z)*(q.young ? .55f : 1.f);
                if (d<best) { best=d; g.target=i; }
            }
            g.hunting=false;
        }
        if (g.target>=0) {
            auto& q=agents_[g.target];
            const float dx=q.x-g.x, dz=q.z-g.z, d=dmath::hypot(dx,dz)+1e-3f;
            wantX=dx/d; wantZ=dz/d;
            if (!g.hunting && d<float(b.senseMm)*.001f*.6f) g.hunting=true;
            g.act=Act::calm;
            if (!g.hunting) { want=cruise*.7f; return; }
            // The rush: a burst faster than the sustained sprint while fresh.
            want=sprint*(g.stamina>.5f ? 1.2f : 1.f);
            g.stamina=std::max(0.f,g.stamina-dt/std::max(float(b.enduranceMs)*.001f,1.f));
            if (d<std::max(float(s.lengthMm)*.001f,.5f)) {
                q.tx=g.x; q.tz=g.z;
                kill(g.target,true);
                ++stats_.preyed;
                g.target=-1; g.hunting=false; g.cooldown=30.f;
            } else if (g.stamina<=0) { g.target=-1; g.hunting=false; g.cooldown=10.f; }
            return;
        }
        g.stamina=std::min(1.f,g.stamina+dt/std::max(float(b.restMs)*.001f,1.f));
        float ox,oz; slot(h,g.member,ox,oz);
        float tx=ax+ox, tz=az+oz;
        if (lead>=0 && &agents_[lead]!=&g) {   // the pack trails its alpha
            const auto& L=agents_[lead];
            float lx,lz; slot(h,L.member,lx,lz);
            tx=L.x+ox-lx; tz=L.z+oz-lz;
        }
        const float dx=tx-g.x, dz=tz-g.z, d=dmath::hypot(dx,dz);
        (void)cx; (void)cz;
        if (d>.3f) { wantX=dx/d; wantZ=dz/d; want=std::min(cruise*std::clamp(d/3.f,.3f,1.6f),sprint); }
    }

    void companionsStep(float dt) {
        for (int a:companions_) {
            auto& g=agents_[a];
            const auto& s=sp_[g.species];
            const Player& P=keeper(g);
            if (g.rider>=0) {
                // Ridden: under the rider, facing where the rider goes.
                const float pv=dmath::hypot(P.vx,P.vz);
                g.x=P.x; g.z=P.z; g.y=P.y;
                if (pv>.1f) g.heading=dmath::atan2(P.vz,P.vx);
                g.speed=pv;
                g.motion=traverse::Motion::gait;
                const float stride=std::max(float(s.lengthMm)*.0015f*g.scale,.2f);
                g.phase=std::fmod(g.phase+pv*dt/stride,1.f);
                continue;
            }
            float cruise=std::max(float(s.behave.cruiseMmS)*.001f,.05f);
            float sprint=std::max(float(s.behave.sprintMmS)*.001f,cruise*1.5f);
            if (g.packKg>0) {
                // A loaded animal goes no faster than its load allows.
                const float top=float(capacityOf(a).topMmS)*.001f;
                sprint=std::min(sprint,top); cruise=std::min(cruise,top);
            }
            float tx=P.x, tz=P.z, keep=2.f+float(s.lengthMm)*.002f;
            if (g.order==Order::stay) { tx=g.stayX; tz=g.stayZ; keep=.3f; }
            float wantX=0, wantZ=0, want=0;
            if (g.order==Order::guard) {
                // Guard: run at the nearest hot predator near the player; it gives way.
                for (auto& q:agents_) {
                    if (!q.live || q.act==Act::dead || q.herd<0 || sp_[q.species].niche!=Niche::predator) continue;
                    if (dmath::hypot(q.x-P.x,q.z-P.z)<15.f) {
                        tx=q.x; tz=q.z; keep=.5f;
                        if (dmath::hypot(q.x-g.x,q.z-g.z)<3.f) { q.act=Act::flee; q.panic=5; q.tx=g.x; q.tz=g.z; }
                        break;
                    }
                }
            }
            const float dx=tx-g.x, dz=tz-g.z, d=dmath::hypot(dx,dz);
            if (d>keep) { wantX=dx/d; wantZ=dz/d; want=std::min(sprint,cruise*std::clamp((d-keep)/2.f,.3f,2.5f)); }
            float alt=0;
            if (s.niche==Niche::flyer) alt=std::max(float(s.behave.heightMm)*.001f,2.f);
            move(g,s,alt,wantX,wantZ,want,dt);
        }
    }

    static float turnTo(float from,float to,float maxStep) {
        const float d=detail::wrap(to-from);
        return from+std::clamp(d,-maxStep,maxStep);
    }

    static float turnInPlace(const Agent& g,const Species& s) {
        return s.terrain.active ? std::min(3.f,traverse::turnRate(s.terrain,g.scale)) : 3.f;
    }

    // ------------------------------------------------ over the ground (Traverse.h)
    float cover(float x,float z) const { return std::max(ground_.height(x,z),ground_.sea+flood_); }

    // Carries a leap on. True while it lasts: the animal is not steered until it stands again.
    bool flying(Agent& g,const Species& s,float dt) {
        if (g.motion!=traverse::Motion::jump) return false;
        const auto j=traverse::spring(s.terrain,g.scale);
        g.moveT+=dt;
        const float t=g.moveT-(g.running ? 0.f : j.crouch), u=std::clamp(t/j.air,0.f,1.f);
        g.x=g.fromX+dmath::cos(g.heading)*g.leapM*u;
        g.z=g.fromZ+dmath::sin(g.heading)*g.leapM*u;
        g.y=u<1 ? g.fromY+g.riseM*u : placeY(g.species,g.x,g.z,0);
        g.speed=t>0 && t<j.air ? g.leapM/j.air : g.running ? g.speed : 0.f;
        if (t<j.air+(g.running ? 0.f : j.recover)) return true;
        g.motion=traverse::Motion::gait;
        g.moveT=0;
        return false;
    }

    // Looks at the ground ahead and picks the way over it. Returns the speed to go at; may turn
    // the animal aside (wx, wz) from ground it cannot climb, or start a leap.
    float traverseGround(Agent& g,const Species& s,float& wx,float& wz,float want,float dt) {
        using traverse::Motion;
        const auto& b=s.terrain;
        const float hip=std::max(float(b.hipMm)*.001f*g.scale,.05f);
        const float reach=std::clamp(hip,.3f,1.5f);
        const float here=ground_.height(g.x,g.z), c=dmath::cos(g.heading), n=dmath::sin(g.heading);
        const float walk=float(b.walkPermille)*.001f, climb=std::max(float(b.climbPermille)*.001f,walk);
        const float ahead=ground_.height(g.x+c*reach,g.z+n*reach);
        const float grade=(ahead-here)/reach;
        // The chord over a step can span a bank: look at the ground right underfoot too.
        const float near=.35f*reach;
        const float steep=std::max(std::fabs(grade),std::fabs(ground_.height(g.x+c*near,g.z+n*near)-here)/near);
        const bool shore=ahead<=ground_.sea+flood_+.3f;
        if ((steep>walk || shore) && g.motion==Motion::gait && g.packKg<=0 && b.jumpMm>0) {
            const auto j=traverse::spring(b,g.scale);
            const auto l=traverse::leap(b,j,hip,g.speed,
                [&](float d) { return cover(g.x+c*d,g.z+n*d); },
                [&](float d) { return habitat(s.niche,g.x+c*d,g.z+n*d); });
            if (l.found) {
                g.motion=Motion::jump; g.moveT=0; g.running=l.running;
                g.fromX=g.x; g.fromY=g.y; g.fromZ=g.z; g.leapM=l.distance; g.riseM=l.rise;
                ++stats_.leaps;
                return 0;
            }
        }
        if (g.motion==Motion::climb) {
            // Back to the gait once the ground has been easy for a third of a second.
            g.moveT=steep<.8f*walk ? g.moveT+dt : 0.f;
            if (g.moveT>.33f) { g.motion=Motion::gait; g.moveT=0; }
        } else if (steep>walk) { g.motion=Motion::climb; g.moveT=0; g.grade=0; ++stats_.climbs; }
        if (g.motion!=Motion::climb) return want;
        g.grade+=(std::clamp(grade,-climb,climb)-g.grade)*std::min(1.f,dt*6.f);
        if (steep>climb) {
            // Too steep: along the slope, the easier side. With no way round it creeps on.
            float bestGrade=climb;
            for (float turn:{.7f,-.7f,1.4f,-1.4f}) {
                const float a=g.heading+turn, x=dmath::cos(a), z=dmath::sin(a);
                const float k=std::fabs(ground_.height(g.x+x*reach,g.z+z*reach)-here)/reach;
                if (k<bestGrade) { bestGrade=k; wx=x; wz=z; }
            }
        }
        // Along the surface; an animal in a hurry scrambles.
        const float v=float(b.climbMmS)*.001f*std::sqrt(g.scale)*(want>float(s.behave.cruiseMmS)*.0015f ? 2.f : 1.f);
        return std::min(want,v/std::sqrt(1+steep*steep));
    }

    // Calm animals now and then stop to dig for roots, water or a den, where the soil is deep.
    // Bodies built to burrow do it often; grazers mostly where the plants are grazed down.
    bool digging(Agent& g,const Species& s,float dt) {
        using traverse::Motion;
        if (g.motion==Motion::dig) {
            g.moveT-=dt;
            if (g.act!=Act::calm || g.target>=0 || g.moveT<=0) { g.motion=Motion::gait; g.moveT=0; return false; }
            g.speed+=(0-g.speed)*std::min(1.f,dt*6.f);
            return true;
        }
        const auto& b=s.terrain;
        if (g.motion!=Motion::gait || b.digMs<=0 || g.act!=Act::calm || g.young || g.herd<0 || g.target>=0) return false;
        const auto roll=detail::mix(g.id^std::uint64_t(tick_)*0xd6e8feb86659fd93ULL);
        if (detail::unit(roll)>=dt*1000.f/float(b.digMs)) return false;
        // Grass at hand: a grazer digs one time in five.
        if (b.digMs>60000 && s.niche==Niche::grazer && vegetation(g.x,g.z)>.7f && detail::unit(detail::mix(roll^1))>.2f) return false;
        const I soil=ground_.soil ? ground_.soil(g.x,g.z) : traverse::soil(ground_.height,g.x,g.z);
        if (soil<600) return false;
        g.motion=Motion::dig;
        g.moveT=4.f+5.f*detail::unit(detail::mix(roll));
        const float r=std::max(float(b.hipMm)*.001f*g.scale,.1f);
        g.grade=(ground_.height(g.x+dmath::cos(g.heading)*r,g.z+dmath::sin(g.heading)*r)-ground_.height(g.x,g.z))/r;
        ++stats_.digs;
        return true;
    }

    void move(Agent& g,const Species& s,float altitude,float wx,float wz,float want,float dt) {
        if (s.terrain.active) {
            if (flying(g,s,dt) || digging(g,s,dt)) return;
            if (g.speed>.05f || want>.05f) {
                want=traverseGround(g,s,wx,wz,want,dt);
                if (g.motion==traverse::Motion::jump) return;
                // Grip, not momentum, sets the speed on a climb.
                if (g.motion==traverse::Motion::climb) g.speed=std::min(g.speed,std::max(want,g.speed-15.f*dt));
            }
        }
        const float wl=dmath::hypot(wx,wz);
        float turn=std::max(float(s.behave.turnMilliRadS)*.001f,1.f)*(g.act==Act::flee ? 2.f : 1.f);
        if (s.terrain.active) turn=std::min(turn,traverse::turnRate(s.terrain,g.scale));
        if (wl>1e-3f && want>0) g.heading=turnTo(g.heading,dmath::atan2(wz,wx),turn*dt);
        // Accelerate toward the wanted speed in about half a second.
        g.speed+=(want-g.speed)*std::min(1.f,dt*2.5f);
        float nx=g.x+dmath::cos(g.heading)*g.speed*dt, nz=g.z+dmath::sin(g.heading)*g.speed*dt;
        // Keep to the habitat: walkers stop at the shore, swimmers at the shallows.
        if (!habitat(s.niche,nx,nz) && s.niche!=Niche::flyer) { g.heading=detail::wrap(g.heading+2.4f); g.speed*=.3f; nx=g.x; nz=g.z; }
        if (cfg_.worldM>0) { nx=std::clamp(nx,-cfg_.worldM,cfg_.worldM); nz=std::clamp(nz,-cfg_.worldM,cfg_.worldM); }
        g.x=nx; g.z=nz;
        float alt=altitude;
        if (s.niche==Niche::flyer && g.act==Act::flee) alt*=2.f;
        g.y=placeY(g.species,g.x,g.z,alt);
        const float stride=std::max(float(s.lengthMm)*.0012f,.05f);
        g.phase=std::fmod(g.phase+g.speed*dt/stride,1.f);
    }

    Instance instance(const Agent& g) const {
        Instance in;
        if (g.herd>=0) in.biome=herds_[g.herd].biome;
        in.id=g.id; in.species=std::uint16_t(g.species); in.line=std::uint16_t(g.line);
        in.x=g.x; in.y=g.y; in.z=g.z; in.yaw=g.heading; in.scale=g.scale;
        in.speed=g.speed; in.phase=g.phase; in.act=g.act;
        in.male=g.male; in.young=g.young; in.leader=g.leader;
        in.motion=g.motion;
        if (g.motion==traverse::Motion::jump) {
            const auto j=traverse::spring(sp_[g.species].terrain,g.scale);
            const float before=g.running ? 0.f : j.crouch, t=g.moveT-before;
            in.motionT=t<0 ? g.moveT/before : t<j.air ? 1+t/j.air : std::min(2+(t-j.air)/std::max(j.recover,1e-3f),3.f);
            if (t>0 && t<j.air) in.hop=traverse::arc(j.apex,t/j.air);
        } else if (g.motion!=traverse::Motion::gait) in.grade=g.grade;
        return in;
    }

    static bool inFrustum(const float* m,float x,float y,float z,float r) {
        const float cx=m[0]*x+m[4]*y+m[8]*z+m[12];
        const float cy=m[1]*x+m[5]*y+m[9]*z+m[13];
        const float cw=m[3]*x+m[7]*y+m[11]*z+m[15];
        const float pad=r*2.f;
        return cw>-pad && std::fabs(cx)<=cw+pad && std::fabs(cy)<=cw+pad;
    }

    void count() {
        stats_.regions=I(regions_.size());
        I herds=0, hot=0, agents=0, animals=0, young=0;
        for (const auto& h:herds_) {
            if (!h.loaded) continue;
            ++herds;
            if (h.tier==Tier::hot) {
                ++hot;
                for (int a:h.agents) if (a>=0 && agents_[a].act!=Act::dead) { ++agents; ++animals; young+=agents_[a].young; }
            } else for (int m=0;m<h.size;++m) {
                if (h.gone(m,time(),cfg_.regrowS) || !present(h,m,time())) continue;
                ++animals;
                young+=m>=h.size-youngSlots(h);
            }
        }
        agents+=I(companions_.size());
        animals+=I(companions_.size());
        stats_.young=young;
        stats_.herds=herds; stats_.hotHerds=hot; stats_.agents=agents; stats_.animals=animals;
    }

    Config cfg_;
    std::vector<Species> sp_;
    Ground ground_;
    std::uint64_t seed_=1;
    I tick_=0;
    std::vector<Player> players_=std::vector<Player>(1);
    std::vector<Command> commands_;
    std::vector<Event> events_;
    std::unordered_map<std::uint64_t,Region> regions_;
    std::unordered_map<std::uint64_t,Ledger> ledger_;
    std::vector<Herd> herds_;
    std::vector<int> freeHerds_;
    std::vector<Agent> agents_;
    std::vector<int> freeAgents_;
    std::vector<int> companions_;
    std::vector<float> px_;   // collect(): projected height per collected instance
    husbandry::Stock stock_;
    std::vector<husbandry::Harvest> harvest_;
    CrowdSolver solver_;
    crowd::Batch batch_;
    std::vector<crowd::State> next_;
    std::vector<int> rows_;   // crowd step: herd index per batch herd row
    std::unordered_map<std::uint64_t,std::vector<Mark>> marks_;   // remembered kills by 30 m cell
    ecology::Map eco_;
    int grazers_=-1, predators_=-1;   // the species the ecology balances
    float ecoAcc_=0;
    float flood_=0;            // metres of flood water over the sea level (setFlood)
    Stats stats_;
};

} // namespace aiverse::genesis::living
