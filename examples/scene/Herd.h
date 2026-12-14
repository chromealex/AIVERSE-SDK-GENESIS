// Live demo scene model: a planet preset becomes terrain, a grove and a herd.
//
// world reply (schema 29)  ->  Spec: planet, plant plans, grazer and predator anatomy, counts
// Spec                     ->  TerraWeave terrain (relief and sea level from gravity and ocean)
// Spec                     ->  ecosystem::Config (capacity from the herd, light from the star)
// ecosystem::State         ->  one Creature entity per living individual, two grazing patches
//
// This header has no renderer dependency, so the same model runs in the window
// (examples/scene/Scene.cpp) and in the headless check (tests/Scene.cpp).
//
// Model limitations, kept explicit on purpose:
// - The ecosystem is the Core 2.1 population without climate. Planet parameters reach it
//   only through capacity and light dose; it does not know about gravity or anatomy.
// - The deer anatomy of the world reply is the species template. Each individual's
//   ecosystem genome (size, limbs, hue, pattern, armor) scales and colours it, so the
//   herd's look drifts as selection runs. Body plans beyond the deer wait for the mesher.
// - Predators are the world's derived predator species: a few hunters that stalk the herd
//   and make it flee. They do not kill; deaths come only from the ecosystem ledger.
// - Movement is presentation: a deterministic wander between the two ecosystem patches,
//   speed from leg length and gravity (Froude number 0.25). No collisions, no grazing.
#pragma once
#include "Ecosystem.h"
#include "Gait.h"
#include "engine/core/ECS.h"
#include "engine/platform/PluginJson.h"
#include "engine/world/TerraWeave.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::scene {
using I = std::int64_t;
namespace eco = ecosystem;
namespace tw = terraweave;

// The deer anatomy from the fauna recipe, in millimetres (permille for shape factors).
struct Anatomy {
    I trunkMm=1200, depthMm=500, widthMm=380, legMm=800, neckMm=500, headMm=300, tailMm=200;
    I hornPermille=0, earPermille=500, eyePermille=500, coatPermille=500;
};
// Tree growth from the biosphere recipe (schema 26 to 28 replies).
struct Growth { I leaderMm=3500, radiusMm=120, branchCount=6, leafMm=60; };
// One vegetation layer of the planet's plant plans (PlantPlan.h, world schema 29).
struct Plant {
    std::string layer, habit, stem, leaf;
    I heightMm=0, crownMm=0, stemMm=0, stems=1, branchAngleMrad=0, leafMm=0, leafWidthMm=0, leafAngleMrad=0;
    I leaves=0, coverPermille=0;
    bool ribs=false, floats=false;
    std::array<float,3> leafColor{.1f,.28f,.06f}, stemColor{.33f,.25f,.18f}, accent{.9f,.8f,.3f};
};

struct Spec {
    std::string preset="earth", status="living";
    I gravityMilliG=1000, temperatureC=15, lightPermille=1000, oceanPermille=710, rainMm=1000;
    I radiationPermille=1000;
    I oxygenPermille=210, pressurePa=101325, redPermille=500, magneticPermille=1000, locked=0;
    I grazers=0;             // population count of the world reply
    bool grazerLiving=false; // false: last survivor or extinct
    bool trees=false, predator=false;
    I producersMilli=0, grazersMilli=0, predatorsMilli=0;
    Anatomy anatomy;         // grazer species template (after the designer brief)
    Anatomy predatorAnatomy;
    Growth growth;
    bool planned=false;          // schema 29: vegetation comes from the plant plans
    std::vector<Plant> plants;   // viable layers only, canopy first; empty before schema 29 or on a barren world
    const Plant* plant(const char* layer) const {
        for (const auto& p:plants) if (p.layer==layer) return &p;
        return nullptr;
    }
};

inline I num(const plugins::json::Value& v,const char* key,I def) {
    const auto* f=v.find(key);
    return f ? f->i64(def) : def;
}

// Parse the reply of the `world` method. Throws on anything that is not schema 26.
inline Spec readWorld(const std::string& reply) {
    plugins::json::Value doc;
    std::string error;
    if (!plugins::json::parse(reply,doc,&error) || !doc.isObject()) throw std::runtime_error("world reply: "+error);
    const I schema=num(doc,"schema",0);
    if (schema<26 || schema>29) throw std::runtime_error("world reply: schema 26 to 29 expected");
    Spec s;
    s.preset=doc["preset"].str("earth");
    s.status=doc["status"].str();
    const auto& p=doc["planet"];
    s.gravityMilliG=num(p,"gravityMilliG",1000);
    s.temperatureC=num(p,"temperatureC",15);
    s.lightPermille=num(p,"lightPermille",1000);
    s.oceanPermille=num(p,"oceanPermille",710);
    s.rainMm=num(p,"rainMm",1000);
    s.radiationPermille=num(p,"radiationPermille",1000);
    s.oxygenPermille=num(p,"oxygenPermille",210);
    s.pressurePa=num(p,"pressurePa",101325);
    s.redPermille=num(p,"redPermille",500);
    s.magneticPermille=num(p,"magneticPermille",1000);
    s.locked=num(p,"locked",0);
    const auto& c=doc["community"];
    s.producersMilli=num(c,"producersMilli",0);
    s.grazersMilli=num(c,"grazersMilli",0);
    s.predatorsMilli=num(c,"predatorsMilli",0);
    const auto anatomy=[](const plugins::json::Value& a) {
        return Anatomy{num(a,"trunkMm",1200),num(a,"depthMm",500),num(a,"widthMm",380),num(a,"legMm",800),
            num(a,"neckMm",500),num(a,"headMm",300),num(a,"tailMm",200),num(a,"hornPermille",0),
            num(a,"earPermille",500),num(a,"eyePermille",500),num(a,"coatPermille",500)};
    };
    bool grazer=false;
    for (const auto& creature:doc["creatures"].arr) {
        const auto& recipe=creature["recipe"];
        const std::string role=creature["role"].str();
        // Schema 27 carries the designed traits; schema 26 only the recipe.
        const auto* designed=creature.find("traits");
        if (role=="producer" && !s.trees) {
            s.trees=true;
            const auto& g=designed ? *designed : recipe["growth"];
            s.growth={num(g,"leaderMm",3500),num(g,"radiusMm",120),num(g,"branchCount",6),num(g,"leafMm",60)};
        } else if (role=="grazer" && !grazer) {
            grazer=true;
            s.grazers=num(creature,"count",0);
            s.grazerLiving=creature["status"].str()=="living";
            s.anatomy=anatomy(designed ? *designed : recipe["anatomy"]);
        } else if (role=="predator" && !s.predator) {
            s.predator=creature["status"].str()!="extinct";
            s.predatorAnatomy=anatomy(designed ? *designed : recipe["anatomy"]);
        }
    }
    const auto rgb=[](const plugins::json::Value& c,std::array<float,3> def) {
        if (c.arr.size()!=3) return def;
        return std::array<float,3>{float(c.arr[0].num()),float(c.arr[1].num()),float(c.arr[2].num())};
    };
    s.planned=doc.find("plantPlans")!=nullptr;
    for (const auto& p:doc["plantPlans"].arr) {
        if (!p["viable"].boolean()) continue;
        Plant x;
        x.layer=p["layer"].str(); x.habit=p["habit"].str(); x.stem=p["stem"].str(); x.leaf=p["leaf"].str();
        x.heightMm=num(p,"heightMm",0); x.crownMm=num(p,"crownMm",0); x.stemMm=num(p,"stemMm",0);
        x.stems=num(p,"stems",1); x.branchAngleMrad=num(p,"branchAngleMrad",0);
        x.leafMm=num(p,"leafMm",0); x.leafWidthMm=num(p,"leafWidthMm",0); x.leafAngleMrad=num(p,"leafAngleMrad",0);
        x.leaves=num(p,"leaves",0); x.coverPermille=num(p,"coverPermille",0);
        x.ribs=p["ribs"].boolean(); x.floats=p["floats"].boolean();
        x.leafColor=rgb(p["leafColor"],x.leafColor); x.stemColor=rgb(p["stemColor"],x.stemColor); x.accent=rgb(p["accent"],x.accent);
        s.plants.push_back(std::move(x));
    }
    if (s.planned) s.trees=!s.plants.empty();
    return s;
}

// The visible herd is a scaled sample of the world's grazer count.
inline I herdCapacity(const Spec& s) {
    if (s.grazers<=0) return 2;
    return std::clamp<I>(s.grazers/8,s.grazerLiving ? 8 : 2,48);
}

// Star light sets the light dose of a lit window; a steady (renewable) star keeps the herd alive.
inline eco::Config ecosystemConfig(const Spec& s,const std::string& seed) {
    eco::Config c;
    c.seed=seed;
    c.capacity=herdCapacity(s);
    c.windows=1048576;
    c.renewable=true;
    c.light=eco::Light::season;
    // Selection on: genes set costs and risks, worn-out individuals die.
    c.enabled.genome=true;
    c.enabled.mortality=true;
    c.planet.gravity_mg=std::clamp<I>(s.gravityMilliG,100,5000);
    // Hazard: radiation above Earth's and temperatures far from 15 C wear bodies down.
    c.planet.hazard=std::clamp<I>(std::max<I>(s.radiationPermille-1000,0)/200+
                                  std::abs(s.temperatureC-15)/12,0,16);
    // The herd is the planet's grazer plan (BodyPlan.h); its genes vary that plan.
    c.planet.planned=true;
    c.planet.niche=bodyplan::Niche::grazer;
    auto& e=c.planet.environment;
    e.pressure_Pa=s.pressurePa; e.oxygen_permille=s.oxygenPermille; e.temperature_C=s.temperatureC;
    e.light_permille=s.lightPermille; e.red_permille=s.redPermille; e.radiation_permille=s.radiationPermille;
    e.magnetic_permille=s.magneticPermille; e.ocean_permille=s.oceanPermille; e.rain_mm=s.rainMm;
    e.locked=s.locked ? 1 : 0;
    // Enough light at the season peak for about 4 packets per lot, scaled by the star.
    const I peak=std::clamp<I>(s.lightPermille*c.capacity*6/1000/10*10,10,eco::packet_J*eco::maxPackets*c.capacity);
    c.peak_J=peak;
    return c;
}

// Stronger gravity flattens relief; an ocean planet floods more of the map.
inline tw::TerrainSettings terrainSettings(const Spec& s) {
    tw::TerrainSettings t;
    t.seed=0x6e6573697347ULL;
    t.reliefCm=int32_t(std::clamp<I>(1800*1000/std::max<I>(s.gravityMilliG,200),400,4000));
    t.basePeriodCm=9000;
    t.octaves=4;
    return t;
}
inline int32_t seaLevelCm(const Spec& s,const tw::TerrainSettings& t) {
    // Map ocean fraction 0..1000 to a level between -relief and +0.4 relief.
    // Earth (710) sits low in the valleys; a 970 ocean world floods most lowland.
    const I ocean=std::clamp<I>(s.oceanPermille,0,1000);
    return int32_t(-I(t.reliefCm)*9/10+I(t.reliefCm)*ocean*ocean/1000*12/10/1000);
}

// Rig of the primitive deer for gait::solve: bone 0 = body at hip height, then hip, knee, hoof
// per leg (FL, FR, HL, HR). Knees sit half way down, front ones forward and hind ones back, so the
// IK bends them like a carpus and a hock; a bent rest leg leaves reach for a full stride.
inline constexpr float kKneeForward=.22f;   // knee offset, fraction of leg length
inline gait::Rig deerRig(const Anatomy& a) {
    const double leg=std::max(double(a.legMm)*.001,.1), trunk=std::max(double(a.trunkMm)*.001,.2);
    const double width=std::max(double(a.widthMm)*.001,.08), knee=leg*kKneeForward;
    gait::Rig rig;
    rig.bones.push_back({"body",-1,{0,leg,0}});
    rig.body=0;
    const double xs[4]={1,1,-1,-1}, zs[4]={-1,1,-1,1};
    const char* names[4]={"FL","FR","HL","HR"};
    for (int i=0;i<4;++i) {
        const double x=xs[i]*trunk*.34, z=zs[i]*width*.28, kx=xs[i]>0 ? knee : -knee;
        const int hip=int(rig.bones.size());
        rig.bones.push_back({std::string(names[i])+"_hip",0,{x,leg,z}});
        rig.bones.push_back({std::string(names[i])+"_knee",hip,{x+kx,leg*.5,z}});
        rig.bones.push_back({std::string(names[i])+"_hoof",hip+1,{x,0,z}});
        rig.legs.push_back({hip,hip+1,hip+2});
    }
    return rig;
}

// --- ECS components of the scene.
struct Ground { tw::TerrainSettings terrain; int32_t seaCm=0; };
struct Creature {
    I id=-1, founder=0, parent=-1, patch=0;
    float scale=1;      // body scale of this individual around the species anatomy (size gene)
    float legScale=1;   // leg length factor (limbs gene)
    float growth=1;     // 0.6 at birth, grows to 1
    eco::Genome genes{};
};
// A predator of the world's derived predator species. Presentation only, see the header.
struct Hunter { I index=0; float rest=0; };
struct Motion {
    float x=0, y=0, z=0;
    float heading=0;    // radians around +Y, 0 looks along +X
    float speed=0;      // m/s
};
// Hook for the gait thread: the walk cycle phase in [0,1) and how far into a stride we are.
// A skeleton/gait system reads Pose and writes bone transforms; the demo poses legs from it.
struct Pose { float phase=0; float stride=1; bool walking=false; };
// One plant of the grove; layer indexes Spec::plants (0 with the old single tree mesh).
struct Tree { float x=0, y=0, z=0, scale=1, yaw=0; int layer=0; };

struct Stats { I ticks=0, windows=0, alive=0, spawned=0, removed=0; };

// Gene → look. The same mapping Genome.h uses for the morphospace/1 colour, in floats.
inline std::array<float,3> coatRgb(const eco::Genome& g) {
    const float h=float(g[eco::hue]&255)/256.f*6.f, f=h-std::floor(h);
    const float hi=(350.f+500.f*float(g[eco::pattern])/255.f)/1000.f, lo=hi/4, up=lo+(hi-lo)*f, dn=hi-(hi-lo)*f;
    switch (int(h)) {
        case 0: return {hi,up,lo};
        case 1: return {dn,hi,lo};
        case 2: return {lo,hi,up};
        case 3: return {lo,dn,hi};
        case 4: return {up,lo,hi};
        default: return {hi,lo,dn};
    }
}
inline float sizeScale(const eco::Genome& g) { return .75f+.55f*float(g[eco::size])/255.f; }
inline float legScale(const eco::Genome& g) { return .75f+.5f*float(g[eco::limbs])/255.f; }

inline std::uint64_t hash(std::uint64_t a,std::uint64_t b) { return tw::detail::mix64(a*0x9e3779b97f4a7c15ULL^tw::detail::mix64(b)); }
inline float unit(std::uint64_t h) { return float(h>>40)/float(1ull<<24); }

class Herd {
public:
    static constexpr float kDt=1.f/30.f;      // fixed simulation step
    static constexpr I kTicksPerWindow=45;     // one ecosystem window per 1.5 s
    static constexpr float kArena=70.f;        // half-size of the walkable square, metres

    explicit Herd(Spec spec,std::string seed="genesis-scene") : spec_(std::move(spec)) {
        ground_=world_.create();
        auto& g=world_.add<Ground>(ground_);
        g.terrain=terrainSettings(spec_);
        g.seaCm=seaLevelCm(spec_,g.terrain);
        placePatches();
        population_=world_.create();
        world_.add<eco::State>(population_,eco::opening(ecosystemConfig(spec_,seed)));
        if (spec_.trees) plantGrove();
        if (spec_.predator && spec_.grazerLiving) release();   // no hunters without prey
        sync();
    }

    const Spec& spec() const { return spec_; }
    World& world() { return world_; }
    const eco::State& population() { return world_.get<eco::State>(population_); }
    const Ground& ground() { return world_.get<Ground>(ground_); }
    const Stats& stats() const { return stats_; }
    std::array<std::pair<float,float>,2> patches() const { return patch_; }

    // Mean genome of the visible herd (zeros when empty).
    eco::Genome meanGenes() {
        eco::Genome sum{};
        I n=0;
        world_.each<Creature>([&](Entity,Creature& c) { for (int k=0;k<eco::geneCount;++k) sum[k]+=c.genes[k]; ++n; });
        if (n) for (auto& x:sum) x=int(x/n);
        return sum;
    }

    float heightAt(float x,float z) {
        const auto& g=ground();
        return float(tw::heightAtCm(g.terrain,std::lround(x*100.f),std::lround(z*100.f)))*.01f;
    }
    float seaLevel() { return float(ground().seaCm)*.01f; }

    // Walk speed from leg length and gravity: v = sqrt(Fr * g * L), Fr = 0.25.
    float walkSpeed() const {
        if (speed_>0) return speed_;
        const float g=9.81f*float(spec_.gravityMilliG)/1000.f, leg=float(spec_.anatomy.legMm)/1000.f;
        return std::sqrt(.25f*g*std::max(leg,.05f));
    }

    // Stride per walk cycle from the gait solver (gait::Result::stride, metres at scale 1).
    // Pose.phase then advances by distance / stride, so hooves keep their footfalls.
    // The solver's speed replaces the Froude estimate (it is lower when the stride is reach-limited).
    void setStride(float stride,float speed) {
        stride_=stride;
        if (speed>0) speed_=speed;
        world_.each<Creature,Pose>([&](Entity,Creature& c,Pose& p) { p.stride=stride_*c.legScale; });
    }
    void setHunterStride(float stride) {
        hunterStride_=stride;
        world_.each<Hunter,Pose>([&](Entity,Hunter&,Pose& p) { p.stride=hunterStride_; });
    }

    void tick() {
        ++stats_.ticks;
        if (stats_.ticks%kTicksPerWindow==0) {
            eco::commit(world_,population_);
            ++stats_.windows;
            sync();
        }
        move();
    }

private:
    void placePatches() {
        // Pick the land point nearest to each meadow anchor, so a wet planet keeps its herd dry.
        const std::pair<float,float> anchor[2]={{-22.f,-6.f},{24.f,10.f}};
        const float sea=seaLevel();
        for (int p=0;p<2;++p) {
            patch_[p]=anchor[p];
            float best=1e30f;
            for (int iz=-12;iz<=12;++iz) for (int ix=-12;ix<=12;++ix) {
                const float x=float(ix)*5.f, z=float(iz)*5.f;
                if (heightAt(x,z)<sea+.6f) continue;
                const float d=(x-anchor[p].first)*(x-anchor[p].first)+(z-anchor[p].second)*(z-anchor[p].second);
                if (d<best) { best=d; patch_[p]={x,z}; }
            }
        }
    }

    void plantGrove() {
        const float sea=seaLevel();
        if (!spec_.planned) {
            // Schema 26 to 28: one tree form, density from the producer share of the community.
            const I count=std::clamp<I>(spec_.producersMilli/12,6,60);
            I planted=0;
            for (I i=0;planted<count && i<count*8;++i) {
                const auto h=hash(0x7472656573ULL,std::uint64_t(i));
                const float x=(unit(h)*2.f-1.f)*kArena, z=(unit(hash(h,1))*2.f-1.f)*kArena;
                const float y=heightAt(x,z);
                if (y<sea+.4f) continue;
                const auto e=world_.create();
                world_.add<Tree>(e,Tree{x,y,z,.7f+.6f*unit(hash(h,2)),6.2831853f*unit(hash(h,3))});
                ++planted;
            }
            return;
        }
        // Schema 29: every viable layer, its count from the layer's cover. Tall plants keep
        // the meadows clear (the herd grazes there); ground plants cluster around them.
        for (std::size_t li=0;li<spec_.plants.size();++li) {
            const auto& p=spec_.plants[li];
            const I cover=p.coverPermille;
            const bool aquatic=p.layer=="aquatic", ground=p.layer=="ground";
            const I count=p.layer=="canopy" ? std::clamp<I>(cover/10,cover>0 ? 6 : 0,90)
                        : p.layer=="shrub" ? std::clamp<I>(cover/4,cover>0 ? 24 : 0,220)
                        : ground ? std::clamp<I>(cover*7/10,cover>0 ? 80 : 0,700)
                        : std::clamp<I>(cover/4,0,120);
            const float h=float(p.heightMm)*.001f;
            I planted=0;
            for (I i=0;planted<count && i<count*12;++i) {
                const auto r=hash(0x706c616e74ULL+li,std::uint64_t(i));
                float x=(unit(r)*2.f-1.f)*kArena, z=(unit(hash(r,1))*2.f-1.f)*kArena;
                if (ground && i%3!=0) {
                    // Two thirds of the ground plants grow in the meadows, within 28 m of a patch.
                    const auto& m=patch_[std::size_t(i/3%2)];
                    const float a=6.2831853f*unit(hash(r,4)), d=28.f*std::sqrt(unit(hash(r,5)));
                    x=m.first+d*std::cos(a); z=m.second+d*std::sin(a);
                }
                const float y=heightAt(x,z);
                if (aquatic) { if (y>sea-.4f || y<sea-h*.9f) continue; }
                else if (y<sea+.4f) continue;
                if (!ground && !aquatic) {
                    bool clear=true;
                    for (const auto& m:patch_) {
                        const float dx=x-m.first, dz=z-m.second;
                        if (dx*dx+dz*dz<(p.layer=="canopy" ? 196.f : 36.f)) clear=false;
                    }
                    if (!clear) continue;
                }
                const auto e=world_.create();
                world_.add<Tree>(e,Tree{x,y,z,.7f+.6f*unit(hash(r,2)),6.2831853f*unit(hash(r,3)),int(li)});
                ++planted;
            }
        }
    }

    // Match Creature entities to the living individuals of the ecosystem: spawn births
    // next to their parent, remove deaths.
    void sync() {
        const auto& s=world_.get<eco::State>(population_);
        std::map<I,const eco::Node*> nodes;
        for (const auto& n:s.nodes) nodes[n.id]=&n;
        std::map<I,I> living;
        for (const auto& l:s.life) living[l.id]=l.patch;
        std::map<I,Entity> present;
        std::vector<Entity> gone;
        world_.each<Creature>([&](Entity e,Creature& c) {
            if (!living.count(c.id)) gone.push_back(e);
            else { c.patch=living[c.id]; present[c.id]=e; }
        });
        for (auto e:gone) { world_.destroy(e); ++stats_.removed; }
        for (const auto& [id,patch]:living) {
            if (present.count(id)) continue;
            const auto* n=nodes.count(id) ? nodes[id] : nullptr;
            Creature c{id,n ? n->founder : 0,n ? n->parent : -1,patch};
            const auto h=hash(0x68657264ULL,std::uint64_t(id));
            if (n) c.genes=n->genes;
            c.scale=sizeScale(c.genes)*(.95f+.1f*unit(h));
            c.legScale=legScale(c.genes);
            Motion m;
            if (c.parent>=0 && present.count(c.parent)) {
                const auto& pm=world_.get<Motion>(present[c.parent]);
                m.x=pm.x+(unit(hash(h,1))-.5f)*3.f;
                m.z=pm.z+(unit(hash(h,2))-.5f)*3.f;
                c.growth=.6f;   // newborns start small and grow up in move()
            } else {
                m.x=patch_[patch].first+(unit(hash(h,1))-.5f)*12.f;
                m.z=patch_[patch].second+(unit(hash(h,2))-.5f)*12.f;
            }
            m.heading=6.2831853f*unit(hash(h,3));
            m.y=heightAt(m.x,m.z);
            const auto e=world_.create();
            world_.add<Creature>(e,c);
            world_.add<Motion>(e,m);
            const float base=stride_>0 ? stride_ : 1.2f*float(spec_.anatomy.legMm)/1000.f;
            world_.add<Pose>(e,Pose{unit(hash(h,4)),base*c.legScale,false});
            present[id]=e;
            ++stats_.spawned;
        }
        stats_.alive=I(living.size());
    }

    // Predators: one per ~80 permille of the community, at least one when the species exists.
    void release() {
        const I count=std::clamp<I>(spec_.predatorsMilli/80,1,4);
        for (I i=0;i<count;++i) {
            const auto h=hash(0x68756e74ULL,std::uint64_t(i));
            Motion m;
            const auto [px,pz]=patch_[std::size_t(i%2)];
            m.x=px+(unit(h)-.5f)*40.f; m.z=pz+(unit(hash(h,1))-.5f)*40.f;
            m.y=heightAt(m.x,m.z); m.heading=6.2831853f*unit(hash(h,2));
            const auto e=world_.create();
            world_.add<Hunter>(e,Hunter{i,0});
            world_.add<Motion>(e,m);
            world_.add<Pose>(e,Pose{unit(hash(h,3)),1.2f*float(spec_.predatorAnatomy.legMm)/1000.f,false});
        }
    }

    float speedFor(I legMm) const {
        const float g=9.81f*float(spec_.gravityMilliG)/1000.f;
        return std::sqrt(.25f*g*std::max(float(legMm)/1000.f,.05f));
    }

    // Step a body along its heading on the terrain; turn back at deep water and at the arena edge.
    void stride(Motion& m,Pose& p,float scale,float sea) {
        float nx=m.x+std::cos(m.heading)*m.speed*kDt, nz=m.z+std::sin(m.heading)*m.speed*kDt;
        nx=std::clamp(nx,-kArena,kArena); nz=std::clamp(nz,-kArena,kArena);
        const float ny=heightAt(nx,nz);
        if (ny<sea-.4f) { m.heading+=3.14159265f; m.speed*=.5f; }
        else { m.x=nx; m.z=nz; m.y=ny; }
        p.walking=m.speed>.05f;
        p.phase=std::fmod(p.phase+m.speed*kDt/std::max(p.stride*scale,.05f),1.f);
    }

    void move() {
        const float cruise=walkSpeed(), sea=seaLevel();
        const I t=stats_.ticks;
        std::vector<std::array<float,2>> hunters, prey;
        world_.each<Hunter,Motion>([&](Entity,Hunter&,Motion& m) { hunters.push_back({m.x,m.z}); });
        world_.each<Creature,Motion>([&](Entity,Creature&,Motion& m) { prey.push_back({m.x,m.z}); });
        world_.each<Hunter,Motion,Pose>([&](Entity,Hunter& k,Motion& m,Pose& p) {
            // Stalk the nearest grazer, rest a while after each rush.
            float best=1e30f, tx=m.x, tz=m.z;
            for (const auto& q:prey) {
                const float d=(q[0]-m.x)*(q[0]-m.x)+(q[1]-m.z)*(q[1]-m.z);
                if (d<best) { best=d; tx=q[0]; tz=q[1]; }
            }
            const float run=speedFor(spec_.predatorAnatomy.legMm);
            float goal=0;
            if (k.rest>0) k.rest-=kDt;
            else if (best<1e29f) {
                const float delta=std::remainder(std::atan2(tz-m.z,tx-m.x)-m.heading,6.2831853f);
                m.heading=std::remainder(m.heading+std::clamp(delta,-1.5f*kDt,1.5f*kDt),6.2831853f);
                goal=best<36.f ? run*1.6f : run*.6f;
                if (best<1.5f) k.rest=6.f;   // caught up: give up and rest
            }
            m.speed+=std::clamp(goal-m.speed,-3.f*kDt,3.f*kDt);
            stride(m,p,1.f,sea);
        });
        world_.each<Creature,Motion,Pose>([&](Entity,Creature& c,Motion& m,Pose& p) {
            // Every two seconds an individual decides whether to graze (stand) or walk.
            const auto h=hash(std::uint64_t(c.id),std::uint64_t(t/60));
            const bool walk=unit(h)<.65f;
            float target=m.heading+(unit(hash(h,7))-.5f)*.8f*kDt;
            const auto [px,pz]=patch_[std::size_t(c.patch)];
            const float dx=px-m.x, dz=pz-m.z, dist=std::sqrt(dx*dx+dz*dz);
            if (dist>14.f) {
                // Steer back to the patch the ecosystem assigned this individual to.
                const float want=std::atan2(dz,dx);
                float delta=std::remainder(want-m.heading,6.2831853f);
                target=m.heading+std::clamp(delta,-1.2f*kDt,1.2f*kDt);
            }
            // A hunter within 10 m makes the grazer bolt away from it.
            bool flee=false;
            for (const auto& q:hunters) {
                const float hx=m.x-q[0], hz=m.z-q[1];
                if (hx*hx+hz*hz<100.f) {
                    const float delta=std::remainder(std::atan2(hz,hx)-m.heading,6.2831853f);
                    target=m.heading+std::clamp(delta,-3.f*kDt,3.f*kDt);
                    flee=true;
                }
            }
            m.heading=std::remainder(target,6.2831853f);
            const float legs=cruise*std::sqrt(c.legScale);
            const float goal=flee ? legs*2.2f : walk ? legs*(.7f+.6f*unit(hash(h,9)))*(dist>14.f ? 1.4f : 1.f) : 0.f;
            m.speed+=std::clamp(goal-m.speed,-(flee ? 5.f : 2.f)*kDt,(flee ? 5.f : 2.f)*kDt);
            stride(m,p,c.scale*c.growth,sea);
            if (c.growth<1.f) c.growth=std::min(1.f,c.growth+.02f*kDt);   // growth of the young
        });
    }

    Spec spec_;
    World world_;
    Entity ground_{}, population_{};
    std::array<std::pair<float,float>,2> patch_{};
    Stats stats_;
    float stride_=-1, hunterStride_=-1, speed_=-1;
};
} // namespace aiverse::genesis::scene
