#pragma once
// "Field Guide": a small game on the GENESIS SDK. The player lands on a planet and has one
// local day to observe every animal species that evolved there, without being caught by its
// predators. Each planet grows a different fauna, so each expedition is a different game.
//
// This header is the whole game model, renderer-free: Game.cpp draws it, tests/Game.cpp plays it.
// It reads the plugin only through its public API (docs/api.md), the way a game outside this
// repository would: `api` to check compatibility, then `world` pinned to the schema it was
// written against. Nothing here includes a GENESIS source header.
//
// Assumptions and limitations (kept simple on purpose, this is an SDK example, not the demo scene):
//  - flat ground, one round lake for swimmers; no terrain, plants are obstacles-free decoration;
//  - every viable body plan of the planet is one species; individuals per species are fixed by niche;
//  - size, colour, speed and wariness come from the plan (lengthMm, legMm, color, flightPermille);
//    animals wander, grazers flee when the player is closer than their flight distance,
//    predators chase within a sight radius scaled by eye size; no ecosystem dynamics, no births;
//  - player speed falls with gravity (sqrt(1 g / g)), the day lasts dayHours * 4 seconds.
#include "engine/core/ECS.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::game {
namespace json=plugins::json;

// The `world` reply layout this game was written against. Newer schemas are accepted when the
// plugin lists 29 as still compatible (`api` method, Expedition::compatible). See docs/api.md.
inline constexpr int kWorldSchema=29;

struct Species {
    std::string niche, description;
    float lengthM=1, heightM=.5f, widthM=.3f, legM=.3f;
    std::array<float,3> color{.5f,.5f,.5f};
    float speed=1, observeRadius=6, flightRadius=2, sightRadius=0;
    bool flying=false, aquatic=false, hunter=false;
    float progress=0;      // seconds observed, kObserveSeconds catalogues it
    bool catalogued=false;
};

// ECS components.
struct Animal { int species=0; float timer=0, rest=0; };
struct Motion { float x=0, y=0, z=0, heading=0, speed=0; };

enum class Outcome { Playing, Complete, Caught, Nightfall };

struct Rng {
    std::uint64_t s;
    explicit Rng(std::uint64_t seed) : s(seed*0x9E3779B97F4A7C15ull+1) {}
    std::uint64_t next() {
        std::uint64_t z=(s+=0x9E3779B97F4A7C15ull);
        z=(z^(z>>30))*0xBF58476D1CE4E5B9ull; z=(z^(z>>27))*0x94D049BB133111EBull;
        return z^(z>>31);
    }
    float unit() { return float(next()>>40)/float(1ull<<24); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};

class Expedition {
public:
    static constexpr float kArena=40, kObserveSeconds=3, kDt=1.f/30.f;
    static constexpr std::array<const char*,6> kPresets{"earth","superEarth","ocean","redStar","locked","alteredAir"};

    // The `world` request for a planet preset; the brief asks for every role.
    static std::string request(const std::string& preset,int seed) {
        return R"({"preset":")"+preset+R"(","seed":)"+std::to_string(seed)+R"(,"schema":)"+
               std::to_string(kWorldSchema)+R"(,"creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
    }

    // Checks the `api` reply: the plugin's `world` must still read as kWorldSchema.
    static bool compatible(const std::string& apiReply,std::string* why) {
        const auto r=json::parseOr(apiReply);
        for (const auto& m : r["methods"].arr) if (m["name"].str()=="world") {
            const auto now=m["schema"].i64(), oldest=m["oldest"].i64();
            if (oldest<=kWorldSchema && kWorldSchema<=now) return true;
            if (why) *why="GENESIS SDK "+r["sdk"].str()+" replies to world with schema "+std::to_string(now)+
                          " (compatible from "+std::to_string(oldest)+"); this game reads "+std::to_string(kWorldSchema);
            return false;
        }
        if (why) *why="the plugin has no `api` method or no `world` method";
        return false;
    }

    // Builds the expedition from a `world` reply. Returns false with a reason if there is nothing to find.
    bool load(const std::string& worldReply,int seed,std::string* why=nullptr) {
        const auto w=json::parseOr(worldReply);
        if (w["schema"].i64()<kWorldSchema) { if (why) *why="world reply older than schema "+std::to_string(kWorldSchema); return false; }
        world_=World{};
        species_.clear();
        rng_=Rng(std::uint64_t(seed));
        preset_=w["preset"].str();
        const auto& planet=w["planet"];
        gravity_=std::max(float(planet["gravityMilliG"].i64(1000))/1000.f,.1f);
        ocean_=float(planet["oceanPermille"].i64(0))/1000.f;
        dayHours_=int(planet["dayHours"].i64(24));
        if (dayHours_<=0) dayHours_=24;
        temperatureC_=int(planet["temperatureC"].i64(15));
        lake_={kArena*.45f,kArena*.45f,ocean_>0 ? 6+10*ocean_ : 0};
        for (const auto& p : w["bodyPlans"].arr) if (p["viable"].boolean()) species_.push_back(read(p));
        for (const auto& p : w["plantPlans"].arr) if (p["viable"].boolean()) {
            Plant plant;
            plant.layer=p["layer"].str();
            plant.heightM=float(p["heightMm"].i64())/1000.f;
            plant.crownM=float(p["crownMm"].i64())/1000.f;
            plant.cover=float(p["coverPermille"].i64())/1000.f;
            for (int i=0;i<3;++i) plant.leaf[std::size_t(i)]=float(p["leafColor"].arr.size()>std::size_t(i) ? p["leafColor"].arr[std::size_t(i)].num() : .3);
            plants_.push_back(plant);
        }
        if (species_.empty()) { if (why) *why="no animal is viable on "+preset_; return false; }
        static const std::array<std::pair<const char*,int>,5> counts{{{"grazer",6},{"predator",2},{"flyer",4},{"crawler",5},{"swimmer",4}}};
        for (int s=0;s<int(species_.size());++s) {
            int n=3;
            for (const auto& [niche,k] : counts) if (species_[std::size_t(s)].niche==niche) n=k;
            for (int i=0;i<n;++i) spawn(s);
        }
        player_={0,0,0,0,0};
        stamina_=100; time_=0; outcome_=Outcome::Playing; catches_=0;
        return true;
    }

    // One fixed step. moveX/moveZ: the player's wish direction, each in [-1, 1].
    void tick(float moveX,float moveZ) {
        if (outcome_!=Outcome::Playing) return;
        time_+=kDt;
        movePlayer(moveX,moveZ);
        world_.each<Animal,Motion>([&](Entity,Animal& a,Motion& m) { think(a,m); });
        observe();
        if (std::all_of(species_.begin(),species_.end(),[](const Species& s){ return s.catalogued; })) outcome_=Outcome::Complete;
        else if (stamina_<=0) outcome_=Outcome::Caught;
        else if (time_>=dayLength()) outcome_=Outcome::Nightfall;
    }

    struct Plant { std::string layer; float heightM=1, crownM=1, cover=0; std::array<float,3> leaf{}; };
    struct Lake { float x=0, z=0, radius=0; };

    const std::vector<Species>& species() const { return species_; }
    const std::vector<Plant>& plants() const { return plants_; }
    World& world() { return world_; }
    const Motion& player() const { return player_; }
    const Lake& lake() const { return lake_; }
    const std::string& preset() const { return preset_; }
    float gravity() const { return gravity_; }
    int temperatureC() const { return temperatureC_; }
    float stamina() const { return stamina_; }
    float time() const { return time_; }
    float dayLength() const { return float(dayHours_)*4; }
    int catches() const { return catches_; }
    Outcome outcome() const { return outcome_; }
    int catalogued() const { return int(std::count_if(species_.begin(),species_.end(),[](const Species& s){ return s.catalogued; })); }
    // 100 per species, plus what is left of the day and of the stamina when the guide is complete.
    int score() const {
        int s=100*catalogued();
        if (outcome_==Outcome::Complete) s+=int(dayLength()-time_)+int(stamina_);
        return s;
    }
    float playerSpeed() const { return std::clamp(4.f/std::sqrt(gravity_),1.5f,7.f); }
    bool inLake(float x,float z) const { return lake_.radius>0 && std::hypot(x-lake_.x,z-lake_.z)<lake_.radius; }

private:
    Species read(const json::Value& p) const {
        Species s;
        s.niche=p["niche"].str();
        s.description=p["description"].str();
        s.lengthM=std::max(float(p["lengthMm"].i64(1000))/1000.f,.01f);
        s.heightM=std::max(float(p["depthMm"].i64(400)+p["legMm"].i64(0))/1000.f,.01f);
        s.widthM=std::max(float(p["widthMm"].i64(300))/1000.f,.01f);
        s.legM=float(p["legMm"].i64(0))/1000.f;
        for (int i=0;i<3 && std::size_t(i)<p["color"].arr.size();++i) s.color[std::size_t(i)]=float(p["color"].arr[std::size_t(i)].num());
        s.flying=s.niche=="flyer";
        s.aquatic=s.niche=="swimmer";
        s.hunter=s.niche=="predator";
        // Walking speed of a leg at Froude 0.32 (src/Behavior.h): sqrt(.32 g L); swimmers and flyers by body length.
        const float leg=std::max(s.legM,s.lengthM*.3f);
        s.speed=std::clamp(std::sqrt(.322f*9.81f*gravity_*leg)*1.4f,.3f,s.hunter ? playerSpeed()*1.15f : 4.f);
        if (s.flying) s.speed=std::clamp(2+s.lengthM*4,2.f,6.f);
        if (s.aquatic) s.speed=std::clamp(.6f+s.lengthM*2,.6f,3.f);
        // Flight distance from the plan's wariness, observation radius just outside it; small things
        // must be approached closer. Predators see further with bigger eyes.
        const float wary=float(p["flightPermille"].i64(1000))/1000.f;
        s.flightRadius=s.hunter ? 0 : std::clamp(s.lengthM*wary*1.2f,1.f,8.f);
        s.observeRadius=std::clamp(s.flightRadius+2+s.lengthM*2,2.5f,12.f);
        s.sightRadius=s.hunter ? std::clamp(6+float(p["eyePermille"].i64(1000))/250.f,6.f,14.f) : 0;
        return s;
    }

    void spawn(int s) {
        const auto& sp=species_[std::size_t(s)];
        Motion m;
        for (int attempt=0;attempt<64;++attempt) {
            if (sp.aquatic && lake_.radius>0) {
                const float a=rng_.range(0,6.2831853f), r=rng_.range(0,lake_.radius*.8f);
                m.x=lake_.x+r*std::cos(a); m.z=lake_.z+r*std::sin(a);
            } else {
                m.x=rng_.range(-kArena,kArena); m.z=rng_.range(-kArena,kArena);
            }
            // Land animals not in the lake, nothing within 8 m of the landing site.
            if (sp.aquatic==inLake(m.x,m.z) && std::hypot(m.x,m.z)>8) break;
        }
        m.heading=rng_.range(0,6.2831853f);
        m.y=sp.flying ? 4+rng_.range(0,2) : 0;
        const auto e=world_.create();
        world_.add<Animal>(e,Animal{s,rng_.range(0,3),0});
        world_.add<Motion>(e,m);
    }

    void movePlayer(float mx,float mz) {
        const float len=std::hypot(mx,mz);
        if (len>1) { mx/=len; mz/=len; }
        float nx=player_.x+mx*playerSpeed()*kDt, nz=player_.z+mz*playerSpeed()*kDt;
        if (inLake(nx,nz)) { nx=player_.x; nz=player_.z; }   // the player does not swim
        player_.speed=std::hypot(nx-player_.x,nz-player_.z)/kDt;
        if (len>.01f) player_.heading=std::atan2(mz,mx);
        player_.x=std::clamp(nx,-kArena,kArena); player_.z=std::clamp(nz,-kArena,kArena);
    }

    void think(Animal& a,Motion& m) {
        const auto& s=species_[std::size_t(a.species)];
        const float dx=player_.x-m.x, dz=player_.z-m.z, d=std::hypot(dx,dz);
        float speed=s.speed*.4f;
        a.timer-=kDt;
        if (a.rest>0) { a.rest-=kDt; speed=0; }
        else if (s.hunter && d<s.sightRadius) {
            m.heading=std::atan2(dz,dx); speed=s.speed;
            if (d<1) {                                  // caught: lose stamina, the hunter rests
                stamina_-=25; ++catches_; a.rest=4;
                const float px=std::clamp(player_.x+dx/std::max(d,.1f)*3,-kArena,kArena),
                            pz=std::clamp(player_.z+dz/std::max(d,.1f)*3,-kArena,kArena);
                if (!inLake(px,pz)) { player_.x=px; player_.z=pz; }
            }
        } else if (!s.hunter && d<s.flightRadius && player_.speed>.1f) {
            m.heading=std::atan2(-dz,-dx); speed=s.speed;   // flee from a moving player
        } else if (a.timer<=0) {
            m.heading+=rng_.range(-1.2f,1.2f); a.timer=rng_.range(1.5f,4);
        }
        float nx=m.x+std::cos(m.heading)*speed*kDt, nz=m.z+std::sin(m.heading)*speed*kDt;
        // Swimmers stay in the lake, land animals out of it, everyone inside the arena.
        if ((s.aquatic && !inLake(nx,nz) && lake_.radius>0) || (!s.aquatic && !s.flying && inLake(nx,nz)) ||
            std::abs(nx)>kArena || std::abs(nz)>kArena) {
            m.heading+=3.14159265f; nx=m.x; nz=m.z;
        }
        m.x=nx; m.z=nz; m.speed=speed;
        if (s.flying) m.y=4+std::sin(time_*.7f+float(a.species))*1.5f;
    }

    void observe() {
        std::vector<bool> seen(species_.size(),false);
        world_.each<Animal,Motion>([&](Entity,Animal& a,Motion& m) {
            const auto& s=species_[std::size_t(a.species)];
            const float d=std::hypot(player_.x-m.x,player_.z-m.z);
            if (d<s.observeRadius && d>=s.flightRadius*.5f) seen[std::size_t(a.species)]=true;
        });
        for (std::size_t i=0;i<species_.size();++i) {
            auto& s=species_[i];
            if (s.catalogued) continue;
            s.progress=seen[i] ? s.progress+kDt : std::max(s.progress-kDt*.5f,0.f);
            if (s.progress>=kObserveSeconds) s.catalogued=true;
        }
    }

    World world_;
    std::vector<Species> species_;
    std::vector<Plant> plants_;
    Motion player_;
    Lake lake_;
    Rng rng_{1};
    std::string preset_;
    float gravity_=1, ocean_=0, stamina_=100, time_=0;
    int dayHours_=24, temperatureC_=15, catches_=0;
    Outcome outcome_=Outcome::Playing;
};

// Synchronous call through the host bridge (headless tools and tests pump the queue themselves).
inline plugins::Result call(const std::string& method,const std::string& args) {
    plugins::Result out;
    bool done=false;
    plugins::call("genesis",method,args,[&](const plugins::Result& r){ out=r; done=true; });
    for (int i=0;i<4 && !done;++i) plugins::pump();
    if (!done) out.error="no reply";
    return out;
}

// Autopilot: walk to the nearest individual of a species still missing, stop at observation range,
// sidestep hunters. Used by the test and by the window's demo mode (key P).
inline std::array<float,2> autopilot(Expedition& e) {
    float best=1e9f, tx=0, tz=0;
    bool found=false;
    std::array<float,2> away{0,0};
    const auto& p=e.player();
    e.world().each<Animal,Motion>([&](Entity,Animal& a,Motion& m) {
        const auto& s=e.species()[std::size_t(a.species)];
        const float d=std::hypot(m.x-p.x,m.z-p.z);
        if (s.hunter && d<s.sightRadius+2 && a.rest<=0) { away[0]-=(m.x-p.x)/std::max(d,.1f); away[1]-=(m.z-p.z)/std::max(d,.1f); }
        if (s.catalogued || d>=best) return;
        best=d; found=true;
        // Stand between the observation and the flight radius.
        const float stop=(s.observeRadius+s.flightRadius)*.5f;
        const float k=d>stop ? 1-stop/d : 0;
        tx=(m.x-p.x)*k; tz=(m.z-p.z)*k;
    });
    if (!found) return {0,0};
    float mx=tx+away[0]*4, mz=tz+away[1]*4;
    const float len=std::hypot(mx,mz);
    if (len<.3f) return {0,0};
    return {mx/len,mz/len};
}

} // namespace aiverse::genesis::game
