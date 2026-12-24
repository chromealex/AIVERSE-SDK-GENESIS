// GENESIS wild: the planet's living world at game scale (src/Living.h) with a player in it.
//
//   genesis_wild [request-json]        default: earth with a producer, a grazer and a predator species
//
// Thousands of animals of the five niche plans live in regions streamed around the player; near
// herds are agents that react to the player, far ones move as formations. Animals, trees and
// terrain tiles are drawn with engine instancing and per-distance LOD (examples/scene/Crowd.h).
//
// Controls: W A S D walk (camera-relative), Shift run, C crouch, E offer food, Q strike, R scare,
// 7 / 8 / 9 order tamed animals follow / stay / guard, Tab spectator (animals ignore the player),
// G set fire ahead, H plant around, J give a gift to a village, T print the weather, villages and the
// chronicle of consequences (src/Realm.h), Y print the field journal, village tasks and goals
// (src/Quest.h), drag / arrows orbit, wheel / +- zoom.
// Env: GENESIS_WILD_DENSITY=permille (1000), GENESIS_WILD_SCRIPT=overview|walk|approach|flock|fire|village (scripted
//      player for captures; fire: set the land ahead alight and watch, village: walk to the first village),
//      GENESIS_WILD_REALM=0 no weather, fire or people, GENESIS_WILD_WEATHER=clear|cloudy|fog|rain|storm|snow|blizzard|dust|global-dust|frost
//      starts in the next spell of that weather, GENESIS_WILD_MINDS=auto|always|never the planet's people,
//      GENESIS_SCENE_LATITUDE=tenths of a degree (450; -450, the day side, on a locked planet) the biome whose climate the weather follows,
//      GENESIS_WILD_YEAR=0..1 the year's phase at the start (0 midwinter, 0.5 midsummer),
//      GENESIS_WILD_HISTORY=N years the three clans of the people lived before the game (3): their tools,
//      workshops, markets, roads and old wars (src/Culture.h); GENESIS_WILD_SCRIPT=culture tours the
//      villages and follows the traders and warbands between them,
//      GENESIS_SCENE_RECORD=<dir> + GENESIS_SCENE_RECORD_FRAMES as in genesis_scene,
//      GENESIS_WILD_STATS=N print frame statistics every N frames (60), GENESIS_SCENE_DISTANCE camera metres,
//      GENESIS_WILD_POST=0/1 post-processing (PRISMA) off/on whatever the quality profile says,
//      GENESIS_WILD_SPECTATOR=1 starts as a spectator (captures beside a calm herd),
//      GENESIS_WILD_REGIONAL=0 keeps planet-level bodies without changing settlement,
//      GENESIS_WILD_EVOLVED=0 draws each biome's cheapest plans instead of the lines that evolved there,
//      GENESIS_WILD_SMALL=0 leaves out the swarms, the deep swimmers, reefs and vents (SmallLife.h),
//      GENESIS_WILD_SCRIPT=sea dives through the zones of the map's seas, GENESIS_WILD_SEA_STOP=N one of them,
//      GENESIS_WILD_SCRIPT=biomes compares two local grazer models at the same scale (offline),
//      GENESIS_WILD_SCRIPT=turntrot accelerates a presentation copy into a winding turn (offline),
//      GENESIS_WILD_TERRAIN_SUPPORT=0 selects the previous terrain and walk-to-trot controls,
//      GENESIS_WILD_SCRIPT=slalom isolates a presentation copy on mirrored walking turns (offline),
//      GENESIS_WILD_WALK_RECOVERY=0 disables the corrective step for comparison,
//      GENESIS_WILD_SCRIPT=grazer|predator follows one individual through a six-second LOD sweep,
//      GENESIS_WILD_SCRIPT=leap|climb|dig finds an animal doing that and follows it from 2 s before
//      (offline, needs GENESIS_WILD_REALM=0),
//      GENESIS_WILD_GULLIES=0 leaves out the dry gullies cut into the terrain (offline),
//      GENESIS_WILD_ALARM=1 raises one local hazard beside the followed animal (offline only),
//      GENESIS_WILD_ANGLE=<degrees> offsets the tracking camera from the initial heading (-70),
//      GENESIS_WILD_FAUNA=<world.py --wild directory> substitutes grazer-0 and predator-0 visuals,
//      GENESIS_SCENE_CACHE / GENESIS_SCENE_BAKER / GENESIS_SCENE_BAKE=0 as in genesis_scene (real bodies),
//      GENESIS_WILD_INSTANCING=0 turns the engine's model instancing off (A/B measurement),
//      GENESIS_QUALITY=mobile|low|medium|high|ultra overrides the profile picked for this device (src/Quality.h),
//      GENESIS_WILD_GOVERNOR=0 keeps the profile's look fixed (no frame-time, triangle or thermal adaptation),
//      GENESIS_WILD_REPORT=<file.json> writes what the run cost at exit (src/FrameReport.h: CPU and frame
//      interval percentiles, hitches, triangles, draw calls, memory, thermal state, body loading; with
//      GENESIS_WILD_QUIT_AFTER for benchmarks, tools/bench/wild_tiers.sh runs every tier),
//      GENESIS_WILD_ASYNC_LOAD=0 reads real bodies in the frame instead of on the loading thread (A/B),
//      GENESIS_WILD_COMPUTE=auto|cpu|gpu where the crowd step runs (CrowdGpu.h; default auto, GPU on a
//      headless Vulkan or Metal device next to the window's, CPU on GL backends),
//      GENESIS_KIT_DIR          the Blender models and maps of buildings, stones and corals (examples/scene/kit)
//      GENESIS_WILD_STONES=0    no stones on the land
//      GENESIS_VEGETATION_DIR / GENESIS_TERRAIN_DIR textures of the engine's vegetation-pbr / terrain-pbr
//      packages (Terra.h; without them bark, leaves and ground keep flat colours),
//      GENESIS_WILD_GROUND_BLEND=0 one surface per ground triangle instead of the blended ground (GroundBlend.h),
//      GENESIS_WILD_NEREID=0 plain water instead of the engine's NEREID ripples and surf,
//      GENESIS_WILD_EXPOSURE=hundredths of a stop (default: from the land's brightness, 90 on Earth's meadow),
//      GENESIS_WILD_PLANT_WIND=0 stops forest and meadow in the wind, GENESIS_WILD_BIOMASS=permille draws the
//      plants of that biomass everywhere instead of the ecosystem's (1000 its balance, 1667 the most; captures),
//      GENESIS_WILD_MEADOW=0 classic TerraWeave grass instead of the plan-coloured meadow,
//      GENESIS_WILD_EXACT_GROUND=1 places animals on TerraWeave instead of the 1 m height cache (A/B),
//      GENESIS_WILD_GPU=1 adds the GPU frame time, the costliest GPU passes (union of each label's pass
//      intervals) and the CPU render sections to the statistics (Metal pass timeline; other backends
//      print what they support),
//      GENESIS_WILD_GRASS=0, GENESIS_WILD_TREES=0, GENESIS_WILD_GROUND=0 leave the grass, the forest or the
//      ground out, GENESIS_WILD_GRASS_BLADES=N blades per 5 m patch (the profile's: 3072 from medium up,
//      1024 on phones), GENESIS_WILD_GRASS_SEGMENTS=N bends per blade (3; 2 on phones), GENESIS_WILD_GRASS_RING=N patch
//      rings around the camera (the profile's: 5 medium, 7 high, 8 ultra), GENESIS_WILD_GRASS_INNER / _MIDDLE rings at full / half density (1 / 3, a
//      quarter beyond), GENESIS_WILD_TREE_HIGH_M / _MEDIUM_M / _LOW_M forest detail ranges (25 / 60 / 120 m)
//      (GPU A/B measurements),
//      GENESIS_WILD_AO=0/1 PRISMA ambient occlusion (default on from the high profile), GENESIS_WILD_BLOOM=0
//      bloom off, AIVERSE_POSTFX=off|low|medium|high PRISMA tier (default Medium, High on ultra),
//      GENESIS_WILD_QUIT_AFTER=N quits after N drawn frames (benchmarks; on a Mac with AIVERSE_BENCH_UNCAPPED=1
//      for FPS above the display rate, and GENESIS_WILD_GOVERNOR=0 for a fixed look),
//      GENESIS_WILD_NET=host[:PORT[:PLAYERS]] | join:PORT[@ADDR] several players in one world over TCP
//      (WildNet.h; the host relays, clients take its world request and settings and join from its
//      snapshot, also after dropping out), GENESIS_WILD_NET_ROLLBACK=1 (host) rollback instead of lockstep,
//      GENESIS_WILD_SCRIPT=meet walks the player to the host (the host to player 2),
//      GENESIS_WILD_SCRIPT=planet a low camera past the player to the horizon (planet captures),
//      GENESIS_WILD_SCRIPT=atlas the nearest animal of each niche in turn, 6 s each (the atlas species).
//      Any planet: GENESIS_SCENE_PLANET=<catalogue id> or GENESIS_SCENE_EXOPLANET=<exoplanet request json
//      or file> (PlanetRequest.h), or a request {"planet":"mars"}; the ground, sea, sky, life and the
//      player's suit follow the planet (src/Surface.h).
#include "Atmosphere.h"
#include "PlanetRequest.h"
#include "RealmDraw.h"
#include "RealmSetup.h"
#include "Quest.h"
#include "Crowd.h"
#include "Slalom.h"
#include "SmallLife.h"
#include "LakeIce.h"
#include "Player.h"
#include "CrowdGpu.h"
#include "Wild.h"
#include "WildSound.h"
#include "engine/audio/Audio.h"
#include "engine/data/Json.h"
#include "Quality.h"
#include "FrameReport.h"
#include "AndroidEnv.h"
#include "engine/platform/DeviceVitals.h"
#include "engine/gfx/GpuTier.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/platform/Plugins.h"
#include "engine/render/NereidWaterRenderer.h"
#include "engine/render/Prisma.h"
#include "engine/render/QualityGovernor.h"
#if defined(AIVERSE_WITH_VULKAN) && !defined(__APPLE__)
#include "engine/gfx/vulkan/Vulkan.h"
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#if !defined(_WIN32)
#include <unistd.h>
#endif
#include "WildNet.h"   // last: on Windows it brings winsock

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::scene;
namespace ei = aiverse::lib::gameplay::inputflow;
namespace pj = aiverse::plugins::json;
using render::float3;
using render::float4;
using render::mat4;

namespace {
int envInt(const char* name,int def) {
    const char* v=std::getenv(name);
    return v && *v ? std::atoi(v) : def;
}
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct App {
    render::Renderer3D renderer;
    render::Prisma prisma;
    bool prismaOk=false;
    genesis::sky::Air sky;
    gfx::Device* dev=nullptr;
    ei::InputFlow input;
    std::unique_ptr<platform::InputFlowAdapter> adapter;
    pj::Value request;
    bool waiting=false;
    std::optional<std::string> reply;
    Spec spec;
    std::unique_ptr<living::World> wild;
    // The animals heard (WildSound.h): the planet's voice bank, cues from the world's events.
    // GENESIS_WILD_SOUND=0: silent.
    audio::AudioEngine sound;
    std::vector<voice::Kit> kits;
    bool soundOn=false;
    std::size_t cuesPlayed=0;
    // Steps and wings in time with the drawn gait (WildSound.h Footfalls); loops held per animal.
    Footfalls footfalls;
    std::map<std::uint64_t,audio::VoiceId> held;
    std::size_t stepsPlayed=0;
    // The world as a game (src/Realm.h): weather, fire, floods, the planet's people, consequences.
    std::unique_ptr<realm::Realm> realm;
    std::unique_ptr<quest::Quests> quests;   // field journal, village tasks, goals (src/Quest.h)
    craft::Workshop craftModels;             // buildings and stones made in Blender (Craft.h)
    craft::Stones stones;
    RealmView realmView;
    render::Lighting baseLight;
    static constexpr float kEarthMeadow=.152f;   // land's brightness that takes .9 EV (Earth's meadow in summer)
    float gradedEv=-99;
    bool aoOn=false;
    int realmSkyFrame=0;
    bool burned=false;
    void tick() { if (realm && quests) quest::Play{*realm,*quests}.step(); else if (realm) realm->step(); else wild->step(); }
    bool realmOn=true;                  // GENESIS_WILD_REALM (a session client: the host's)
    int realmLatitude=int(atlaspick::kAnyLatitude);   // GENESIS_SCENE_LATITUDE, tenths of a degree
    std::string realmMinds="auto";      // GENESIS_WILD_MINDS
    crowd::Painter painter;
    std::unique_ptr<Bakery> bakery;
    crowd::Land land;
    // Swarms, sea zones, reefs (SmallLife.h). The map in it points into `visualAtlas`.
    std::shared_ptr<const biome::Atlas> visualAtlas;
    SmallLife small;
    SmallLife::Budget smallBudget;
    std::vector<int> seas;              // marine biomes on the map, largest first
    struct SeaStop { float x, y, z, pitch; };  // GENESIS_WILD_SCRIPT=sea: where the camera hangs in each zone
    std::vector<SeaStop> seaStops;
    render::Mesh sea, avatar, helmet;   // helmet: a suit's glass dome where the air is not breathable
    bool nereid=false;                          // the engine's water on the sea (else a flat tinted plane)
    aiverse::lib::nereid::WaterSurfaceStyle seaStyle;
    LakeIce lakeIce;                         // the water plane's winter sheet (LakeIce.h)
    PlayerFigure figure;   // the lofted humanoid (Player.h); the capsule `avatar` stands in when it fails
    std::array<PlayerFigure,WildNet::kMaxPlayers> others;   // the other players of a network session
    WildNet net;
    std::array<float,WildNet::kMaxPlayers> otherFacing{};
    std::optional<quality::Tier> netSim;   // the host's simulation tier (client)
    float playerSpeed=0;
    render::Camera cam;
    living::Player player;
    float facing=0;
    bool crouch=false, spectator=false;
    double acc=0;
    bool dragging=false;
    float lastX=0, lastY=0;
    std::vector<living::Instance> visible;
    std::string script;
    double scriptT=0,slalomTime=0;
    float startYaw=0;
    std::optional<living::Instance> specimen;
    std::vector<living::Instance> comparison;
    bool alarmPending=false;
    std::string recordDir;
    int recordFrames=0, recorded=0, recordPending=0;
    int statsEvery=60, frames=0, quitAfter=0;
    double frameCpu=0, tickUs=0, collectUs=0, drawUs=0, statsWall=0;
    std::string reportPath;              // GENESIS_WILD_REPORT
    report::FrameReport frameReport;
    double vitalsWall=0;
    // GENESIS_WILD_GPU: GPU frame times (whole command buffer), GPU passes and CPU render sections.
    bool gpuStats=false, passTimeline=false;
    double gpuMs=0, gpuMax=0, passSpanMs=0;
    int gpuFrames=0, passFrames=0;
    std::map<std::string,double> gpuPass, cpuSection;

    void sampleGpu(gfx::Device& d) {
        for (const auto& t:d.takeGpuTimings()) if (t.valid) { gpuMs+=t.milliseconds; gpuMax=std::max(gpuMax,t.milliseconds); ++gpuFrames; }
        for (const auto& f:d.takeGpuPassTimeline()) {
            ++passFrames; passSpanMs+=f.frameMs;
            // Metal overlaps neighbouring encoders: a label's time is the union of its passes'
            // intervals, not the sum of their durations (7 bloom passes of 0.33 ms read 2.3 ms
            // summed but take 0.4 ms of the GPU).
            std::map<std::string,std::vector<std::pair<double,double>>> spans;
            for (const auto& p:f.passes) spans[p.label].push_back({p.startMs,p.startMs+p.ms});
            for (auto& [label,v]:spans) {
                std::sort(v.begin(),v.end());
                double total=0, a=v[0].first, b=v[0].second;
                for (const auto& [s0,s1]:v) {
                    if (s0>b) { total+=b-a; a=s0; b=s1; } else b=std::max(b,s1);
                }
                gpuPass[label]+=total+(b-a);
            }
        }
        for (const auto& s:renderer.renderSections()) cpuSection[s.name]+=s.ms;
    }

    static std::string top(const std::map<std::string,double>& m,int frames,int n) {
        std::vector<std::pair<double,std::string>> v;
        for (const auto& [k,ms]:m) v.push_back({ms/std::max(frames,1),k});
        std::sort(v.rbegin(),v.rend());
        std::string out;
        char b[96];
        for (int i=0;i<n && i<int(v.size());++i) { std::snprintf(b,sizeof b,"%s%s %.2f",i ? ", " : "",v[std::size_t(i)].second.c_str(),v[std::size_t(i)].first); out+=b; }
        return out;
    }
    I densityPermille=1000;
    quality::Profile prof;
    quality::Governor governor;          // the living world's look: LOD, draw caps, terrain, trees
    render::QualityGovernor renderGovernor;   // the engine's ladder: shadows and lights
    quality::Look look;
    bool adaptive=true;
    std::unique_ptr<gfx::Device> computeDevice;   // headless, for the crowd step's GPU twin
    crowdgpu::CrowdCompute crowdCompute;

    // Forest and meadow at the world's day of the year, in the weather's wind (Terra.h, src/PlantLife.h).
    void livePlants(float dt) {
        const double year=wild->time()/std::max(double(wild->config().yearS),1.)+double(wild->config().yearStart);
        if (realm) land.live(dt,year,realm->now().windMmS,realm->now().windTenths);
        else land.live(dt,year);
        land.frost(realm ? realm->now().frostPermille : 0,realm && realm->now().frostCarbonDioxide);
    }

    // The look of the profile (or the governor's current level) onto the renderer and the land.
    void applyLook() {
        land.viewM=look.terrainM;
        land.ringM=look.terrainRingM;
        land.buildPerFrame=look.tilesPerFrame;
        land.farM=prof.tier>=quality::Tier::high ? 6000.f : prof.tier>=quality::Tier::medium ? 3500.f : 0.f;
        land.grassRing=std::min(look.grassRing,envInt("GENESIS_WILD_GRASS_RING",8));
        land.grassPermille=look.grassPermille;
        land.treeM=prof.look.treeM;   // the forest's ranges are the profile's (TerraWeave sets them once)
        land.grassBlades=prof.look.grassBlades; land.grassSegments=prof.look.grassSegments;   // so is the meadow's blade budget
        painter.maxSkinned=look.maxSkinned;
        painter.footLodPx=look.lodPx[0];
        residency::Config rc;
        rc.budgetBytes=std::int64_t(prof.look.bodyBudgetMb)<<20;   // memory is the profile's, not the governor's
        rc.minPx=look.lodPx[2];                                    // real bodies are drawn up to LOD 2
        painter.configureResidency(rc);
        smallBudget.motes=std::clamp(look.maxDrawn/22,150,900);
        applyShadows(look.shadows);
    }
    void applyShadows(int tier) {
        static const render::ShadowQuality shadow[]={render::ShadowQuality::Off,render::ShadowQuality::Low,
            render::ShadowQuality::Medium,render::ShadowQuality::High};
        renderer.setShadowQuality(shadow[std::clamp(tier,0,3)]);
        // Groves and hills beyond the near map keep their shadows (Metal, Vulkan; elsewhere it stays off).
        const float far=tier>=2 && prof.tier>=quality::Tier::high ? 260.f : 0.f;
        if (far!=renderer.sunShadowCascadeRadius()) { renderer.setSunShadowCascade(far,2048); renderer.setSunShadowCascadeRefresh(3); }
    }

    void ask() {
        const std::string args=pj::dump(request);
        std::printf("genesis.world %s\n",args.c_str());
        waiting=true;
        plugins::call("genesis","world",args,[this](const plugins::Result& res) {
            waiting=false;
            if (!res.ok) { std::fprintf(stderr,"genesis.world failed: %s\n",res.error.c_str()); return; }
            reply=res.data;
        });
        plugins::pump();
    }

    static void releaseMesh(gfx::Device& d,render::Mesh& m) {
        if (m.vb.valid()) d.destroyBuffer(m.vb);
        if (m.ib.valid()) d.destroyBuffer(m.ib);
        m={};
    }

    // The session's simulation: the realm when it runs (weather, fire and villages travel too), else
    // the living world.
    template<class F> auto withSim(F&& f) {
        if (realm && quests) { sync::QuestSim sim{*realm,*quests}; return f(sim); }
        if (realm) { sync::RealmSim sim{*realm}; return f(sim); }
        sync::LivingSim sim{*wild};
        return f(sim);
    }
    void realmAct(const realm::Action& a) { if (net.on()) net.act(a); else realm->act(a); }

    void build(const std::string& data) {
        try { spec=readWorld(data); }
        catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return; }
        // Gene lines: one per grazer founder line of the ecosystem's opening, the same lines (and the
        // same herd seed) genesis_scene bakes, so both apps share the creature cache.
        painter.watch.reset();
        comparison.clear();
        specimen.reset();
        painter.logForms=compareForms();
        if (followAnimal()) scriptT=0;
        alarmPending=followAnimal() && envInt("GENESIS_WILD_ALARM",0)!=0;
        auto all=breeds(spec,"genesis-scene-0");
        std::vector<eco::Genome> lines;
        for (const auto& b:all) if (b.niche==bodyplan::Niche::grazer) lines.push_back(b.genes);
        // Founder genomes belong to the simulation. Only the renderer shares a role's
        // first exported body across lines, and never writes to the export directory.
        if (bakery) {
            bakery->clear();
            if (const char* path=std::getenv("GENESIS_WILD_FAUNA"); path && *path) {
                for (auto role:{bodyplan::Niche::grazer,bodyplan::Niche::predator}) {
                    const auto file=std::filesystem::path(path)/(std::string(bodyplan::name(role))+"-0.glb");
                    std::error_code ec;
                    if (!std::filesystem::is_regular_file(file,ec) ||
                        !std::filesystem::is_regular_file(file.string()+".json",ec)) {
                        std::printf("wild fauna: no %s pair, keeping native breeds\n",bodyplan::name(role));
                        continue;
                    }
                    useWorldBody(all,role,file.string());
                }
            }
            for (const auto& b:all) if (b.worldGlb.empty()) bakery->want(b);
        }
        auto species=wildSpecies(spec,lines,densityPermille);
        // The planet as one stands on it (src/Surface.h).
        std::printf("planet %s: ground %s, sea %s, life %s, %s%s\n",spec.name.empty() ? spec.preset.c_str() : spec.name.c_str(),
            surface::name(spec.look.ground),surface::name(spec.look.sea),surface::name(spec.look.life),
            spec.look.breathable ? "breathable air" : "suit needed: ",spec.look.suit.c_str());
        // The atlas species that live here (AtlasPick.h): the same ids and meshes as the atlas tree.
        if (spec.fromAtlas) {
            std::printf("atlas: land biome %d, sea biome %d;",spec.atlasLand,spec.atlasSea);
            for (auto n:bodyplan::niches) if (!spec.atlasId[std::size_t(n)].empty())
                std::printf(" %s %s/%s",bodyplan::name(n),spec.atlasId[std::size_t(n)].c_str(),spec.atlasMesh[std::size_t(n)].c_str());
            std::printf("; %zu plant layers\n",spec.plants.size());
        }
        std::printf("%s",living::describe(species).c_str());
        const bool regional=envInt("GENESIS_WILD_REGIONAL",1)!=0;
        if (!regional) std::puts("wild bodies: planetary plans");
        small.release(*dev);   // its map points into the atlas that goes now
        landscape::Map map;
        auto ground=forageGround(spec,&visualAtlas,&map);
        // GENESIS_WILD_GULLIES=0: smooth hills only. A net session always has them: all peers share the ground.
        if (net.on() || envInt("GENESIS_WILD_GULLIES",1)) ground=gullied(std::move(ground),WildNet::kSeed);
        const auto drop=seaAndSwarms(ground,map);
        living::Config cfg=wildConfig(spec,quality::config(netSim ? quality::profile(*netSim).sim : prof.sim));
        // GENESIS_WILD_YEAR=0..1: the year's phase at the start, from midwinter (0.5: midsummer).
        if (const char* y=std::getenv("GENESIS_WILD_YEAR"); y && *y) cfg.yearStart=float(std::atof(y));
        // The world places thousands of animals on the ground every frame: a 1 m height cache (Wild.h).
        // Terrain tiles sample the exact ground (their vertices sit on whole metres either way).
        const bool exact=envInt("GENESIS_WILD_EXACT_GROUND",0)!=0;
        quests.reset(); realm.reset();   // it holds the old world
        wild=std::make_unique<living::World>(cfg,species,exact ? ground : cachedGround(ground),WildNet::kSeed);
        if (crowdCompute.gpuAvailable() && !net.on())
            wild->setCrowdSolver([this](const living::crowd::Batch& b,std::vector<living::crowd::State>& out) { return crowdCompute(b,out); });
        painter.build(*dev,spec,species,lines);
        loadVoices();
        painter.logFeet=envInt("GENESIS_WILD_FOOT_LOG",0)!=0;
        painter.turnStride=envInt("GENESIS_WILD_TURN_STRIDE",1)!=0;
        painter.outerStride=envInt("GENESIS_WILD_OUTER_STRIDE",1)!=0;
        painter.bankTurns=envInt("GENESIS_WILD_BANK",1)!=0;
        painter.walkRecovery=envInt("GENESIS_WILD_WALK_RECOVERY",1)!=0;
        painter.terrainSupport=envInt("GENESIS_WILD_TERRAIN_SUPPORT",1)!=0;
        painter.footGround=[this](float x,float z) {
            return footing::surface([this](float u,float v) { return wild->height(u,v); },x,z);
        };
        if (!envInt("GENESIS_WILD_FOOTING",1)) painter.footGround={};
        // After build: build releases the previous world's bodies.
        if (regional && visualAtlas) {
            std::optional<EvolvedForms> evolved;
            if (envInt("GENESIS_WILD_EVOLVED",1)) {
                const double t0=now();
                evolved=evolvedForms(*visualAtlas);
                std::printf("evolved lines: %d animals of %zu biomes, %d with another body than the biome's cheapest plan (%.0f ms)\n",
                    evolved->lines,visualAtlas->biomes.size(),evolved->differ,(now()-t0)*1e3);
            }
            painter.setBreeds(std::move(all),spec,evolved ? &evolved->atlas : visualAtlas.get(),drop.valid() ? &drop : nullptr,seas);
        } else painter.setBreeds(std::move(all),spec,nullptr);
        land.release(*dev);
        craftModels.build(*dev);
        land.setup(spec,ground);
        if (drop.valid() && envInt("GENESIS_WILD_SMALL",1)) small.setup(*dev,drop,[this](float x,float z) { return wild->height(x,z); });
        land.water=small.ready() && !seas.empty() ? std::function<float3(float,float,float)>([this](float x,float z,float y) { return small.bed(x,z,y); })
                                                  : std::function<float3(float,float,float)>{};
        painter.water=land.water;
        painter.waterY=ground.sea;
        const int biomass=envInt("GENESIS_WILD_BIOMASS",-1);
        land.vegetation=[this,biomass](float x,float z) { return biomass>=0 ? float(biomass)*.001f : wild ? wild->vegetation(x,z) : 1.f; };
        land.calendar=plantCalendar(spec,realmLatitude);
        land.blendGround=envInt("GENESIS_WILD_GROUND_BLEND",prof.tier>=quality::Tier::medium)!=0;
        land.buildTrees(*dev);
        releaseMesh(*dev,sea);
        render::MeshBuilder s;
        const float e=4000.f;
        // NEREID takes the water's colour from the vertices, the plain plane from its tint.
        nereid=envInt("GENESIS_WILD_NEREID",prof.tier>=quality::Tier::medium)!=0;
        const auto& wc=spec.look.water;
        seaStyle={};
        seaStyle.deepR=float(wc[0])*1e-3f*.55f; seaStyle.deepG=float(wc[1])*1e-3f*.62f; seaStyle.deepB=float(wc[2])*1e-3f*.62f;
        seaStyle.opacity=.86f; seaStyle.specular=.95f; seaStyle.refractionStrength=.35f;
        seaStyle.absorption=.55f; seaStyle.shoreFoamDepth=.35f; seaStyle.depthTint=.85f;
        const uint32_t c=nereid ? render::nereidWaterVertexColor({},seaStyle) : render::rgba(255,255,255);
        const uint32_t v0=s.addVertex({-e,ground.sea,-e},{0,1,0},c), v1=s.addVertex({e,ground.sea,-e},{0,1,0},c),
            v2=s.addVertex({e,ground.sea,e},{0,1,0},c), v3=s.addVertex({-e,ground.sea,e},{0,1,0},c);
        s.addTriangle(v0,v3,v1); s.addTriangle(v1,v3,v2);
        sea=s.upload(*dev);
        lakeIce.build(*dev,ground.sea,e);
        // Start on dry land near the origin.
        player=living::Player{};
        for (int r=0;r<600 && player.x==0;r+=4) for (int a=0;a<16;++a) {
            const float x=float(r)*std::cos(float(a)*.39f), z=float(r)*std::sin(float(a)*.39f);
            if (wild->height(x,z)>wild->sea()+1.5f) { player.x=x; player.z=z; break; }
        }
        player.y=wild->height(player.x,player.z);
        if (followAnimal()) player.active=false;
        wild->setPlayer(player);
        makeRealm();
        // Stream the first rings and the first tiles before the first frame. A session client then
        // takes the host's world (snapshot): back where it was if its slot played before, else a
        // few metres from the host.
        for (int i=0;i<120;++i) tick();
        if (net.on() && withSim([&](auto& sim) { return net.begin(sim); }) && me()>0) {
            if (me()<wild->players() && wild->player(me()).x!=0) { player=wild->player(me()); player.active=!spectator; }
            else { player.x+=4.f*float(me()); player.z+=2.f; player.y=wild->height(player.x,player.z); }
        }
        livePlants(0);   // the first plants already stand in their month
        for (int i=0;i<200 && land.tiles()<400;++i) land.update(*dev,player.x,player.z);
        light();
        std::printf("wild ready: %lld regions, %lld herds, %lld animals, %zu tiles\n",(long long)wild->stats().regions,
            (long long)wild->stats().herds,(long long)wild->stats().animals,land.tiles());
        std::fflush(stdout);
    }

    // The backdrop of this map (src/Backdrop.h): its basin, the seas on it, and where a dive stops.
    backdrop::Backdrop seaAndSwarms(const living::Ground& ground,const landscape::Map& map) {
        seas.clear(); seaStops.clear();
        if (!visualAtlas || !map.valid()) return {};
        constexpr I half=600000, step=12000;
        const auto height=[&](I x,I z) { return I(std::lround(ground.height(float(x)*.001f,float(z)*.001f)*1000.f)); };
        const I sea=map.layout().seaHeightMm;
        const bool wet=spec.look.sea==surface::Sea::water;
        backdrop::Backdrop drop(*visualAtlas,map,wet ? backdrop::basin(sea,half,step,height) : 1000);
        if (!wet) return drop;
        seas=drop.seas(half,step,height);
        for (int b:seas) {
            const auto& c=*drop.column(b);
            std::printf("sea %s: %lld m of water over %.1f m of map;",biome::name(visualAtlas->biomes[std::size_t(b)].kind),(long long)c.floorM,double(drop.basinMm())*.001);
            for (const auto& l:c.layers) std::printf(" %s to %lld m (%s)",depths::name(l.zone),(long long)l.bottomM,bodyplan::describe(l.plan).c_str());
            std::printf("%s%s\n",c.reef.present ? "; reef" : "",c.vents.perThousandKm ? "; vents" : "");
        }
        // A dive: the reef, then every zone of the seas on the map, each at the nearest point deep
        // enough to hold it. The camera hangs in the middle of the zone, or a metre over the floor.
        const auto stop=[&](int b,I top,I bottom,bool floor) {
            const I need=floor ? bottom : (top+bottom)/2+700;
            I best=0; SeaStop at{};
            for (I z=-half;z<=half;z+=step) for (I x=-half;x<=half;x+=step) {
                const I y=height(x,z);
                if (sea-y<need || map.biome(x,z,y)!=b) continue;
                const I d=(x*x+z*z)/1000+1;
                if (best && d>=best) continue;
                best=d;
                const I eye=floor ? y+900 : sea-std::max<I>((top+bottom)/2,500);
                at={float(x)*.001f,float(eye)*.001f,float(z)*.001f,floor || bottom<=top+1 ? .12f : -.12f};
            }
            if (best && floor && drop.column(b)->vents.perThousandKm>0) {   // the nearest vent, seen from its side
                std::vector<backdrop::Stand> near;
                drop.stands(I(at.x*1000.f),I(at.z*1000.f),300000,100000,height,near);
                std::printf("sea floor: %d vents within 300 m\n",int(std::count_if(near.begin(),near.end(),[](const auto& v) { return v.kind==backdrop::Growth::vent; })));
                for (const auto& v:near) if (v.kind==backdrop::Growth::vent) {
                    at={float(v.xMm)*.001f,float(v.yMm+v.heightMm)*.001f,float(v.zMm)*.001f,-.02f};
                    break;
                }
            }
            if (best) seaStops.push_back(at);
            return best>0;
        };
        std::array<bool,5> seen{};
        for (int b:seas) {
            const auto& c=*drop.column(b);
            if (c.reef.present && !seen[4]) seen[4]=stop(b,0,std::max<I>(drop.mapMm(c,c.reef.builderDepthM)/2,1200),true);
            for (const auto& l:c.layers) {
                auto& done=seen[std::size_t(l.zone)];
                if (done || (l.zone==depths::Zone::floor && c.vents.perThousandKm==0)) continue;
                const bool floor=l.zone==depths::Zone::floor;
                done=stop(b,drop.mapMm(c,l.topM),floor ? drop.basinMm()*6/10 : std::min(drop.mapMm(c,l.bottomM),drop.basinMm()),floor);
            }
        }
        return drop;
    }

    // The realm: the biome at GENESIS_SCENE_LATITUDE (tenths of a degree, 450 or the day side) for the weather, the
    // planet's people (GENESIS_WILD_MINDS=auto|always|never), GENESIS_WILD_WEATHER=storm|rain|snow|fog|...
    // to start in that weather; GENESIS_WILD_REALM=0 keeps the plain living world.
    void makeRealm() {
        quests.reset(); realm.reset();
        if (!realmOn) return;
        auto r=buildRealm(spec,*wild,realmLatitude,realmMinds,0x5245414cULL,envInt("GENESIS_WILD_HISTORY",3));
        realm=std::move(r.realm);
        quests=std::make_unique<quest::Quests>(*realm,quest::Config{},0x51554553ULL);
        if (const char* wx=std::getenv("GENESIS_WILD_WEATHER"); wx && *wx)
            for (int k=0;k<weather::skies;++k) if (std::string(wx)==weather::name(weather::Sky(k))) realm->forecast(weather::Sky(k));
        // GENESIS_WILD_WEATHER=global-dust: the peak of the next planet-encircling dust storm; =frost: a frosty spell.
        if (const char* wx=std::getenv("GENESIS_WILD_WEATHER"); wx && std::string(wx)=="global-dust") realm->forecastGlobalDust();
        if (const char* wx=std::getenv("GENESIS_WILD_WEATHER"); wx && std::string(wx)=="frost") realm->forecastFrost(600);
        realmView.build(*dev,r.mind,craftModels);
        {
            const auto& sl=spec.look.soil;   // the planet's airborne dust is its fine soil (Mineral.h)
            realmView.setDust({float(sl[0])*1e-3f,float(sl[1])*1e-3f,float(sl[2])*1e-3f});
        }
        std::printf("realm: biome %s, people %s%s\n",r.biome>=0 ? biome::name(r.kind) : "(flat)",
            r.mind.present ? bodyplan::name(r.mind.body.niche) : "none",r.mind.present ? "" : (" ("+r.mind.reason+")").c_str());
    }
    // The wind over the land now, metres per second along +X and +Z (Weather.h: the direction it blows from).
    std::pair<float,float> windNow() const {
        const float v=realm ? float(realm->now().windMmS)*.001f : 3.f;
        const float a=realm ? float(realm->now().windTenths)*.1f*3.14159265f/180.f : .8f;
        return {-std::sin(a)*v,-std::cos(a)*v};
    }
    void light() {
        auto& l=renderer.lighting;
        l=render::Lighting{};
        l.sunDir={.5f,.9f,.3f};
        if (const char* e=std::getenv("GENESIS_WILD_SUN"); e && *e) {   // "x,y,z" towards the sun
            float x=.5f,y=.9f,z=.3f;
            if (std::sscanf(e,"%f,%f,%f",&x,&y,&z)==3) l.sunDir=normalize(float3{x,y,z});
        }
        // The planet's air (src/Sky.h): star colour through the air, sky / ground ambient and fog
        // matched to PRISMA's physical sky of the same planet (Atmosphere.h).
        sky=genesis::sky::air(spec.environment,spec.cloudDeckPa);
        atmosphere::light(l,sky,l.sunDir,envInt("GENESIS_WILD_SKY",1)!=0);
        l.sunIntensity=1.05f*std::clamp(float(spec.lightPermille)/1000.f,.55f,1.35f);
        if (prismaOk) prisma.setPhysicalSky(physicalSky());
        baseLight=l;
        grade();
    }
    // The eye adapts to the land it stands on: a green meadow under an Earth-like sky takes the full
    // exposure, pale dunes, snow and bright suns less.
    float exposure() const {
        if (const char* e=std::getenv("GENESIS_WILD_EXPOSURE"); e && *e) return float(envInt("GENESIS_WILD_EXPOSURE",90))*.01f;
        const auto lum=[](float3 c) { return .2126f*c.x+.7152f*c.y+.0722f*c.z; };
        const auto sl=spec.look.soil;
        const auto linear=[](I c) { return std::pow(std::clamp(float(c)*1e-3f,0.f,1.f),2.2f); };
        float albedo=lum({linear(sl[0]),linear(sl[1]),linear(sl[2])});
        if (const auto* g=spec.plant("ground")) albedo=albedo*.4f+lum({g->leafColor[0],g->leafColor[1],g->leafColor[2]})*.6f;
        else albedo*=2.5f;   // bare dunes shine more than their mean soil
        const float snow=std::clamp(float(land.snowPermille())*.001f,0.f,1.f);
        albedo+=(.75f-albedo)*snow*.8f;
        const auto& l=baseLight;
        const float light=l.sunIntensity*lum(l.sunColor)*.8f+lum(l.skyColor);
        const float seen=albedo*light;
        return std::clamp(.9f-.85f*std::log2(std::max(seen,1e-3f)/kEarthMeadow),-1.1f,1.1f);
    }
    // PRISMA's effects with the exposure of the place; again when it has moved.
    void grade() {
        if (!prismaOk) return;
        const float ev=exposure();
        if (std::fabs(ev-gradedEv)<.07f) return;
        gradedEv=ev;
        std::vector<std::string> issues;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","enabled":)"+std::string(envInt("GENESIS_WILD_BLOOM",1) ? "true" : "false")+R"(,"intensity":0.12},)"
            R"({"type":"ambientOcclusion","enabled":)"+std::string(aoOn ? "true" : "false")+
            R"(,"intensity":0.6,"radius":0.8,"bias":0.3,"power":1.2,"maxDistance":120},)"
            R"({"type":"colorGrade","saturation":1.05,"contrast":1.06,"exposure":)"+std::to_string(ev)+R"(},{"type":"fxaa"}]})"),Json(),&issues);
        for (const auto& i:issues) std::fprintf(stderr,"prisma: %s\n",i.c_str());
        prisma.setPhysicalSky(physicalSky());
        std::printf("exposure %.2f EV\n",double(ev));
    }
    // The profile's share of the device's resolution, times the engine governor's step (QualityGovernor).
    void applyResolution() {
        platform::setRenderScaleFactor(prof.look.renderScale*renderGovernor.resolutionScale());
    }
    // PRISMA's sky for the planet; GENESIS_WILD_SKY=0 keeps the plain fog-coloured background.
    render::PhysicalSkySettings physicalSky() const {
        // Land beyond the drawn tiles: the ground layer's leaves over bare soil, as the sky sees it.
        // The planet's bare land (Surface.h, display colour -> linear, Earth soil ~0.16 0.13 0.09).
        const auto& sl=spec.look.soil;
        float3 ground{std::pow(float(sl[0])*1e-3f,2.2f)*.7f,std::pow(float(sl[1])*1e-3f,2.2f)*.7f,std::pow(float(sl[2])*1e-3f,2.2f)*.7f};
        if (const auto* g=spec.plant("ground")) ground=ground*.45f+float3{g->leafColor[0],g->leafColor[1],g->leafColor[2]}*.55f;
        // Snow lies on that land too.
        const float snow=std::clamp(float(land.snowPermille())*.001f,0.f,1.f);
        ground=ground*(1-snow)+float3{.8f,.8f,.82f}*snow;
        auto s=atmosphere::settings(sky,spec.environment,45,ground);
        s.enabled=s.enabled && envInt("GENESIS_WILD_SKY",1)!=0;   // off under an overcast glow (Atmosphere.h)
        return s;
    }

    void controls() {
        input.defineAction({"Move",ei::ValueType::Axis2D});
        input.defineAction({"Orbit",ei::ValueType::Axis2D});
        input.defineAction({"Look",ei::ValueType::Axis2D});
        input.defineAction({"Drag",ei::ValueType::Boolean});
        input.defineAction({"Zoom",ei::ValueType::Axis1D});
        input.defineAction({"Run",ei::ValueType::Boolean});
        ei::MappingContext c{"Wild"};
        using K=platform::Key;
        c.bind("Move",{ei::Device::Keyboard,int(K::W)},{ei::Modifier::swapXY()});
        c.bind("Move",{ei::Device::Keyboard,int(K::S)},{ei::Modifier::swapXY(),ei::Modifier::negate()});
        c.bind("Move",{ei::Device::Keyboard,int(K::D)});
        c.bind("Move",{ei::Device::Keyboard,int(K::A)},{ei::Modifier::negate()});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Right)});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Left)},{ei::Modifier::negate()});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Up)},{ei::Modifier::swapXY()});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Down)},{ei::Modifier::swapXY(),ei::Modifier::negate()});
        c.bind("Look",{ei::Device::MouseAxis,0});
        c.bind("Look",{ei::Device::MouseAxis,1},{ei::Modifier::swapXY()});
        c.bind("Drag",{ei::Device::MouseButton,0});
        c.bind("Zoom",{ei::Device::MouseWheel,1});
        c.bind("Zoom",{ei::Device::Keyboard,int(K::Equal)},{ei::Modifier::scale(.15f)});
        c.bind("Zoom",{ei::Device::Keyboard,int(K::Minus)},{ei::Modifier::scale(-.15f)});
        c.bind("Run",{ei::Device::Keyboard,int(K::LeftShift)});
        const std::pair<const char*,K> presses[]={{"Crouch",K::C},{"Feed",K::E},{"Strike",K::Q},{"Scare",K::R},
            {"Follow",K::Num7},{"Stay",K::Num8},{"Guard",K::Num9},{"Spectate",K::Tab},
            {"Breed",K::B},{"Ride",K::F},{"Pack",K::P},{"Burn",K::G},{"Plant",K::H},{"Gift",K::J},{"Chronicle",K::T},{"Journal",K::Y}};
        for (const auto& [name,key]:presses) {
            input.defineAction({name,ei::ValueType::Boolean});
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        }
        input.registerContext(std::move(c));
        input.activateContext("Wild",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void event(const platform::Event& e) {
        if (e.type==platform::EventType::MouseMove && e.deltaX==0 && e.deltaY==0) {
            if (dragging) {
                input.addDelta({ei::Device::MouseAxis,0},e.x-lastX);
                input.addDelta({ei::Device::MouseAxis,1},e.y-lastY);
            }
            lastX=e.x; lastY=e.y;
        }
        if (e.type==platform::EventType::MouseDown && e.button==0) { dragging=true; lastX=e.x; lastY=e.y; }
        if (e.type==platform::EventType::MouseUp && e.button==0) dragging=false;
        adapter->onEvent(e);
    }

    // The local player's slot in the world, and a command from it (over the network in a session).
    int me() const { return int(net.self()); }
    void order(const living::Command& c) { if (net.on()) net.command(c); else wild->command(c); }

    // Player input (or the capture script) -> velocity, stance, commands.
    void steer(float dt) {
        float mx=0, mz=0;
        bool run=false;
        for (const auto& e:input.update(dt)) {
            if (e.phase!=ei::Phase::Triggered || !wild) continue;
            if (e.action=="Crouch") crouch=!crouch;
            if (e.action=="Feed") order({living::CommandKind::feed});
            if (e.action=="Strike") order({living::CommandKind::strike});
            if (e.action=="Scare") order({living::CommandKind::scare});
            if (e.action=="Follow") order({living::CommandKind::order,living::Order::follow});
            if (e.action=="Stay") order({living::CommandKind::order,living::Order::stay});
            if (e.action=="Guard") order({living::CommandKind::order,living::Order::guard});
            if (e.action=="Spectate") spectator=!spectator;
            if (e.action=="Breed") order({living::CommandKind::breed});
            if (e.action=="Ride") order({wild->riding(me()) ? living::CommandKind::dismount : living::CommandKind::ride});
            if (e.action=="Pack") { living::Command c{living::CommandKind::pack}; c.massKg=10; order(c); }
            if (realm && e.action=="Burn") realmAct({realm::ActionKind::burn,0,player.x+std::cos(facing)*6.f,player.z+std::sin(facing)*6.f,0});
            if (realm && e.action=="Plant") realmAct({realm::ActionKind::plant,0,player.x,player.z,30});
            if (realm && e.action=="Gift") realmAct({realm::ActionKind::gift,0,player.x,player.z,0});
            if (realm && e.action=="Chronicle") chronicle();
            if (quests && e.action=="Journal") journal();
        }
        if (const auto* m=input.state("Move"); m && m->active) { mx=m->value.x; mz=m->value.y; }
        if (const auto* r=input.state("Run"); r && r->active) run=true;
        if (const auto* o=input.state("Orbit"); o && o->active) { cam.yaw+=o->value.x*1.4f*dt; cam.pitch+=o->value.y*.9f*dt; }
        if (const auto* d=input.state("Drag"); d && d->active)
            if (const auto* l=input.state("Look"); l && l->active) { cam.yaw-=l->value.x*.006f; cam.pitch+=l->value.y*.004f; }
        if (const auto* z=input.state("Zoom"); z && z->active) cam.distance*=std::pow(.9f,z->value.x);
        // Camera-relative walking: forward is away from the camera.
        const float fx=-std::cos(cam.yaw), fz=-std::sin(cam.yaw);
        float vx=fx*mz-fz*mx, vz=fz*mz+fx*mx;
        float speed=crouch ? .8f : run ? 6.f : 1.6f;
        // Mounted: the mount's gaits with the rider and its pack on this planet.
        if (wild->riding(me())) speed=run ? wild->rideSpeed(me()) : std::min(wild->rideSpeed(me()),2.5f);
        if (!script.empty()) scripted(dt,vx,vz,speed);
        const float l=std::hypot(vx,vz);
        if (l>1e-3f) { vx=vx/l*speed; vz=vz/l*speed; facing=std::atan2(vz,vx); } else vx=vz=0;
        player.vx=vx; player.vz=vz;
        playerSpeed=std::hypot(vx,vz);
        player.x+=vx*dt; player.z+=vz*dt;
        // Stay on dry land; a spectator walks on along the sea bed, and the camera with it.
        if (!spectator && wild->height(player.x,player.z)<wild->water()+.2f) { player.x-=vx*dt; player.z-=vz*dt; player.vx=player.vz=0; }
        player.y=wild->height(player.x,player.z);
        player.crouch=crouch;
        player.active=!spectator;
        if (!net.on()) wild->setPlayer(player);   // a session sends it as input instead (frame())
        cam.pitch=std::clamp(cam.pitch,.05f,1.5f);
        cam.distance=std::clamp(cam.distance,2.f,600.f);
        cam.target={player.x,player.y+1.4f,player.z};
        if (script=="sea" && !seaStops.empty()) {
            // 8 s in every zone of the dive, turning slowly, always between the surface and the bed.
            const auto& s=seaStops[seaStop()];
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",3)); cam.pitch=s.pitch; cam.yaw+=.12f*dt;
            cam.target={s.x,s.y,s.z};
            for (int i=0;i<24;++i) {
                const float3 eye=cam.eye();
                if (eye.y>=wild->height(eye.x,eye.z)+.35f) break;
                cam.pitch+=.04f;
            }
            if (cam.eye().y>wild->water()-.25f) cam.target.y-=cam.eye().y-(wild->water()-.25f);
            return;
        }
        if (script=="flock") {   // the camera follows the nearest flying bird, a few body lengths away
            float best=1e9f;
            for (const auto& a:wild->agents()) {
                if (wild->species()[a.species].niche!=bodyplan::Niche::flyer) continue;
                const float d=std::hypot(a.x-player.x,a.z-player.z);
                if (d<best) { best=d; cam.target={a.x,a.y,a.z}; }
            }
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",4)); cam.pitch=.25f; cam.yaw+=.15f*dt;
            return;
        }
        if (script=="atlas") {   // the planet's species one after another (6 s each), a few body lengths away
            if (const auto a=atlasSubject()) {
                const float len=float(wild->species()[a->species].lengthMm)*.001f;
                cam.target={a->x,a->y+std::max(len*.3f,.1f),a->z};
                cam.distance=std::clamp(len*3.5f,1.2f,40.f); cam.pitch=.22f; cam.yaw+=.12f*dt;
                const float3 eye=cam.eye();
                if (eye.y<wild->height(eye.x,eye.z)+.5f) cam.pitch=std::min(cam.pitch+1.5f*dt,1.5f);
                return;
            }
        }
        if (script=="planet") {   // a low view past the player to the horizon and the sky of the planet
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",8)); cam.pitch=.07f; cam.yaw+=.04f*dt;
        }
        if (script=="culture" && realm && cultureTarget(cam.target)) {}
        else if (script=="village" && realm && !realm->people().villages().empty()) {   // look at the village, not the player
            const auto& v=realm->people().villages().front();
            const float x=float(v.xMm)*.001f, z=float(v.zMm)*.001f;
            cam.target={x,wild->height(x,z)+2.f,z};
        }
        const float3 eye=cam.eye();
        if (eye.y<wild->height(eye.x,eye.z)+1.f) cam.pitch=std::min(cam.pitch+1.5f*dt,1.5f);
    }

    // GENESIS_WILD_SCRIPT=atlas: the nearest animal of each niche in turn (the atlas species of the place).
    std::optional<living::Instance> atlasSubject() const {
        const int want=int(scriptT/6.0)%5;
        for (int k=0;k<5;++k) {
            const auto n=bodyplan::niches[std::size_t((want+k)%5)];
            std::optional<living::Instance> best;
            float bd=1e9f;
            for (const auto& a:wild->agents()) {
                if (wild->species()[a.species].niche!=n) continue;
                const float d=std::hypot(a.x-player.x,a.z-player.z);
                if (d<bd) { bd=d; best=a; }
            }
            if (best) return best;
        }
        return std::nullopt;
    }

    std::size_t seaStop() const {
        const int fixed=envInt("GENESIS_WILD_SEA_STOP",-1);
        return std::size_t(fixed>=0 ? fixed : int(scriptT/8.0))%seaStops.size();
    }

    bool compareForms() const { return script=="biomes" && !net.on(); }
    // A matched view of two actual loaded population members. Only their
    // presentation copies stand together. The simulator retains all poses.
    void formCamera() {
        if (comparison.empty()) {
            living::View all;
            all.lodPx={0,0,0,0};
            wild->collect(all,visible);
            I small=0,large=0;
            living::Instance left{},right{};
            for (const auto& a:visible) {
                const auto n=wild->species()[a.species].niche;
                if (n!=bodyplan::Niche::grazer || a.young) continue;
                const int slot=painter.regional(n,a.biome);
                if (slot<0) continue;
                const I length=painter.breeds()[slot].regionalLengthMm;
                if (length>large) { right=a; large=length; }
                if (!small || length<small) { left=a; small=length; }
            }
            if (!small || large==small) return;
            comparison={left,right};
            const float length=float(large)*.001f;
            for (int i=0;i<2;++i) {
                auto& a=comparison[i];
                a.x=player.x+(i ? .90f : -.90f)*length;
                a.z=player.z;
                a.y=wild->height(a.x,a.z);
                a.yaw=.38f;
                a.scale=1; a.speed=0; a.lod=0; a.px=320; a.act=living::Act::calm;
            }
        }
        const float span=comparison[1].x-comparison[0].x;
        cam.target={player.x,(comparison[0].y+comparison[1].y)*.5f+.27f*span,player.z};
        cam.distance=span*1.83f;
        cam.pitch=.18f; cam.yaw=0;
    }

    bool trial() const { return (script=="slalom" || script=="turntrot") && !net.on(); }
    bool followAnimal() const { return script=="grazer" || script=="predator" || trial() || compareForms() || terrainShow(); }
    bool terrainShow() const { return (script=="leap" || script=="climb" || script=="dig") && !net.on() && !realm; }

    // GENESIS_WILD_SCRIPT=leap|climb|dig: runs the world on until a grazer or predator does it near
    // the camera, then rewinds two seconds and follows that animal. The animals act on their own; a
    // herd standing by broken ground is only startled now and then so that it runs.
    void findOnTerrain() {
        const auto wanted=script=="leap" ? traverse::Motion::jump : script=="climb" ? traverse::Motion::climb : traverse::Motion::dig;
        bool drawn=false;   // wait for the bakes: the search shows real bodies only
        for (const auto& a:wild->agents()) drawn|=painter.bodyReady(*wild,a) && wild->species()[a.species].terrain.active;
        if (!drawn) return;
        std::vector<snap::Bytes> past;
        for (int t=0;t<12000;++t) {
            if (t%30==0) {
                past.push_back(wild->snapshot());
                if (past.size()>3) past.erase(past.begin());
            }
            if (wanted!=traverse::Motion::dig && t%450==60)
                for (const auto& a:wild->agents()) if ((a.id^std::uint64_t(t))%7==0) wild->hazard(a.x-4,a.z-3,6);
            if (const int stay=wanted==traverse::Motion::dig ? 3600 : 900; t%stay==stay-1) {
                // Nothing here: look 200 m further along a spiral.
                const float k=float(t/stay+1), r=110.f*std::sqrt(k)+60.f;
                for (float turn=0;turn<6.f;turn+=.4f) {
                    const float x=player.x+r*std::cos(2.4f*k+turn), z=player.z+r*std::sin(2.4f*k+turn);
                    if (wild->height(x,z)<wild->sea()+1.5f) continue;
                    auto at=player; at.x=x; at.z=z; at.y=wild->height(x,z);
                    wild->setPlayer(at);
                    past.clear();
                    break;
                }
                for (int i=0;i<120;++i) wild->step();
            }
            wild->step();
            // The rewind does not repeat the startle: the last one must lie before it.
            if (past.size()<3 || (wanted!=traverse::Motion::dig && t%450>=60 && t%450<155)) continue;
            for (const auto& a:wild->agents()) {
                if (a.motion!=wanted || a.young || !painter.bodyReady(*wild,a)) continue;
                if (wanted==traverse::Motion::jump && a.motionT<1) continue;
                painter.watch=a.id;
                wild->restore(past.front());
                player=wild->player();
                cam.yaw=a.yaw+float(envInt("GENESIS_WILD_ANGLE",-70)%360)*.017453293f;
                scriptT=0;
                std::printf("found %s: %s %llu after %.0f s\n",traverse::name(wanted),
                    bodyplan::name(wild->species()[a.species].niche),(unsigned long long)a.id,wild->time());
                return;
            }
        }
        const auto& st=wild->stats();
        std::printf("no %s found: %lld agents, %lld leaps, %lld climbs, %lld digs\n",script.c_str(),(long long)st.agents,
            (long long)st.leaps,(long long)st.climbs,(long long)st.digs);
    }

    // Frame the same hot agent after the simulation has stepped. The camera moves,
    // the animal keeps its own trajectory and the profile still chooses the LOD.
    void animalCamera(int heightPx) {
        const auto role=script=="predator" ? bodyplan::Niche::predator : bodyplan::Niche::grazer;
        std::optional<living::Instance> best;
        float score=1e9f;
        if (terrainShow() && !painter.watch) {
            findOnTerrain();
            if (!painter.watch) return;
        }
        for (const auto& a:wild->agents()) {
            if (wild->species()[a.species].niche!=role && painter.watch!=a.id) continue;
            if (painter.watch==a.id) { best=a; break; }
            const float distance=std::hypot(a.x-player.x,a.z-player.z);
            const float cost=distance+(a.speed<.1f ? 60.f : 0.f);
            if (cost<score) { score=cost; best=a; }
        }
        if (!best) { painter.watch.reset(); return; }
        auto& a=*best;
        if (painter.watch!=a.id) {
            painter.watch=a.id;
            if (trial()) {
                specimen=a;
                startYaw=a.yaw;
                slalomTime=0;
            }
            cam.yaw=a.yaw+float(envInt("GENESIS_WILD_ANGLE",-70)%360)*.017453293f;
            scriptT=0;
            std::printf("following %s %llu\n",bodyplan::name(role),(unsigned long long)a.id);
        }
        // This fixture moves only a render instance. The tracked animal
        // keeps its simulated path, behaviour and population membership.
        if (specimen) {
            a=*specimen;
            const float dt=float(scriptT-slalomTime);
            slalomTime=scriptT;
            const float t=float(scriptT);
            if (script=="turntrot") {
                a.yaw=startYaw+slalomYaw((t-1.6f)*.8f);
                a.speed=1.15f+1.4f*footing::smooth((t-.8f)/.55f);
            } else {
                a.yaw=startYaw+slalomYaw(t-1.4f)-slalomYaw(t-3.8f);
                a.speed=1.15f;
            }
            a.x+=a.speed*dt*std::cos(a.yaw);
            a.z+=a.speed*dt*std::sin(a.yaw);
            a.y=wild->height(a.x,a.z);
        }
        const float h=std::max(.1f,float(wild->species()[a.species].heightMm)*.001f*a.scale);
        const float focal=float(heightPx)*.5f/std::tan(cam.fovY*.5f);
        const float nearM=std::clamp(h*2.7f,2.f,600.f);
        const float distantPx=std::max(1.f,.7f*look.lodPx[1]);
        const float farM=std::clamp(h*focal/distantPx,nearM,600.f);
        const float t=std::clamp((float(std::fmod(scriptT,6.0))-1.f)/4.f,0.f,1.f);
        const float w=specimen || terrainShow() || envInt("GENESIS_WILD_CLOSE",0) ? 0.f : .5f-.5f*std::cos(t*6.2831853f);
        cam.target={a.x,a.y+h*.56f,a.z};
        cam.distance=nearM*std::pow(farM/nearM,w);
        if (specimen) {
            a.lod=0;
            a.px=h*focal/nearM;
            *specimen=a;
        }
        cam.pitch=terrainShow() ? .36f : .15f+.32f*w;   // from above the rim of a gully
        for (int i=0;i<12;++i) {
            const float3 eye=cam.eye();
            if (eye.y>=wild->height(eye.x,eye.z)+.4f) break;
            cam.pitch+=.07f;
        }
    }

    // Capture scripts: overview (high orbit over a walking player), walk (behind the player through
    // the herds), approach (walk at the nearest herd until it flees).
    void scripted(float dt,float& vx,float& vz,float& speed) {
        scriptT+=dt;
        if (followAnimal()) {
            // Exercise the world's ordinary escape behaviour. No pose, velocity
            // or path override, and no unsynchronised events in a net session.
            if (alarmPending && !net.on() && scriptT>=.6 && painter.watch) {
                for (const auto& a:wild->agents()) if (a.id==*painter.watch) {
                    const float heading=a.yaw+1.57079633f;
                    wild->hazard(a.x-3.f*std::cos(heading),a.z-3.f*std::sin(heading),5.f);
                    alarmPending=false;
                    break;
                }
            }
            spectator=true;
            vx=vz=speed=0;
        } else if (script=="overview") {
            vx=1; vz=.3f; speed=2.5f;
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",110)); cam.pitch=.45f; cam.yaw+=.05f*dt;
        } else if (script=="walk") {
            vx=std::cos(float(scriptT)*.05f); vz=std::sin(float(scriptT)*.05f); speed=1.8f;
            cam.distance=14; cam.pitch=.3f; cam.yaw=facing+3.14159f+.5f;
        } else if (script=="flock") {
            float best=1e9f; float3 to{0,0,0};
            for (const auto& a:wild->agents()) {
                if (wild->species()[a.species].niche!=bodyplan::Niche::flyer) continue;
                const float d=std::hypot(a.x-player.x,a.z-player.z);
                if (d<best) { best=d; to={a.x-player.x,0,a.z-player.z}; }
            }
            vx=to.x; vz=to.z; speed=best>30 ? 6.f : 0.f;   // run toward the nearest flock, then watch it
        } else if (script=="fire" && realm) {
            // Stand still, set the meadow ahead on fire, and watch it run with the wind.
            vx=vz=0; speed=0;
            if (!burned && scriptT>2) {
                burned=true;
                for (int k=0;k<3;++k) realmAct({realm::ActionKind::burn,0,player.x+std::cos(facing)*(12.f+4.f*float(k)),player.z+std::sin(facing)*(12.f+4.f*float(k)),0});
            }
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",45)); cam.pitch=.42f; cam.yaw=facing+3.14159f+.4f+.04f*float(scriptT);
        } else if (script=="culture" && realm) {
            // Stand beside what the camera looks at (cultureTarget): the land streams around the player.
            float3 at{player.x,player.y,player.z};
            if (cultureTarget(at)) { player.x=at.x-6.f; player.z=at.z-6.f; player.y=wild->height(player.x,player.z); }
            vx=vz=0; speed=0;
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",cultureFollow ? 16 : 55)); cam.pitch=cultureFollow ? .3f : .5f; cam.yaw+=.08f*dt;
        } else if (script=="village" && realm && !realm->people().villages().empty()) {
            // Walk to the first village and look around it.
            const auto& v=realm->people().villages().front();
            float tx=float(v.xMm)*.001f-player.x, tz=float(v.zMm)*.001f-player.z;
            if (std::hypot(tx,tz)>70) {   // a capture starts at the edge of the village
                const float l=std::hypot(tx,tz);
                player.x+=tx*(1-60/l); player.z+=tz*(1-60/l);
                tx=float(v.xMm)*.001f-player.x; tz=float(v.zMm)*.001f-player.z;
            }
            const float d=std::hypot(tx,tz);
            vx=tx; vz=tz; speed=d>25 ? 6.f : 0.f;
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",38)); cam.pitch=.45f; cam.yaw+=.1f*dt;
        } else if (script=="meet" && net.on() && wild->players()>1) {
            // Walk up to the host (player 1; the host to player 2), stop beside it; the camera keeps
            // both in view. Followers keep a few metres apart by slot.
            const auto& o=wild->player(me()==0 ? 1 : 0);
            const float dx=o.x-player.x, dz=o.z-player.z, d=std::hypot(dx,dz);
            const float stop=2.f+2.5f*float(me());
            vx=dx; vz=dz; speed=d>stop ? (d>20 ? 4.f : 2.4f) : 0.f;
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",14)); cam.pitch=.3f;
            cam.yaw=std::atan2(dz,dx)+3.14159f+.7f;
        } else if (script=="atlas") {
            // A spectator walks toward the animal on screen (it does not flee) and stops near it.
            spectator=true;
            vx=vz=0; speed=0;
            if (const auto a=atlasSubject()) {
                vx=a->x-player.x; vz=a->z-player.z;
                speed=std::hypot(vx,vz)>30 ? 12.f : 0.f;
            }
        } else if (script=="sea" && !seaStops.empty()) {
            // The land streams around the player, who watches from the bed under the camera.
            spectator=true;
            const auto& s=seaStops[seaStop()];
            player.x=s.x; player.z=s.z;
            vx=vz=0; speed=0;
        } else if (script=="approach") {
            float best=1e9f; float3 to{0,0,0};
            for (const auto& a:wild->agents()) {
                if (wild->species()[a.species].niche!=bodyplan::Niche::grazer) continue;
                const float d=std::hypot(a.x-player.x,a.z-player.z);
                if (d<best) { best=d; to={a.x-player.x,0,a.z-player.z}; }
            }
            vx=to.x; vz=to.z; speed=2.2f;
            if (spectator && best<12) speed=0;   // a spectator stops beside the herd instead of walking through it
            cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",22)); cam.pitch=.35f; cam.yaw=facing+3.14159f+.6f+(spectator ? .08f*float(scriptT) : 0.f);
        }
    }

    // The culture tour: 14 s on each live village in turn, then 10 s behind the nearest traveller
    // (trader, cart or warband) when one is on the road.
    bool cultureFollow=false;
    bool cultureTarget(float3& target) {
        const auto& vs=realm->people().villages();
        std::vector<int> live;
        for (const auto& v:vs) if (!v.abandoned) live.push_back(v.id);
        if (live.empty()) return false;
        const int slot=int(scriptT/12.0);
        cultureFollow=false;
        if (slot%2==1) {
            std::vector<culture::Traveller> tr;
            realm->culture().travellers(realm->people(),realm->peopleMs(),64,tr);
            if (!tr.empty()) {
                // Keep following the same trip while it lasts.
                const culture::Traveller* pick=&tr.front();
                for (const auto& t:tr) if ((t.id>>20)==followTrip) pick=&t;
                followTrip=pick->id>>20;
                target={pick->x,wild->height(pick->x,pick->z)+1.f,pick->z};
                cultureFollow=true;
                return true;
            }
        }
        const auto& v=vs[std::size_t(live[std::size_t(slot/2)%live.size()])];
        const float x=float(v.xMm)*.001f, z=float(v.zMm)*.001f;
        target={x,wild->height(x,z)+2.f,z};
        return true;
    }
    std::uint64_t followTrip=0;

    void realmEvents() {
        for (const auto& e:realm->takeEvents()) {
            using K=realm::EventKind;
            if (e.kind==K::strike) { realmView.strike(e.x,e.z,wild->height(e.x,e.z),wild->time()); continue; }
            if (e.kind==K::attack) { player.health=std::max(0.f,player.health-float(e.value)); }
            if (e.kind==K::culture) {
                std::printf("culture: %s\n",culture::Culture::describe(e.culture).c_str());
            } else if (e.kind==K::village) {
                const auto& v=e.village;
                std::printf("village %d %s %lld at %.0f,%.0f\n",v.village,settlement::name(v.kind),(long long)v.value,e.x,e.z);
            } else if (e.kind==K::consequence) {
                std::printf("chronicle: %s\n",realm->consequences()[std::size_t(e.consequence)].text.c_str());
            } else std::printf("realm %s %lld at %.0f,%.0f\n",realm::name(e.kind),(long long)e.value,e.x,e.z);
        }
    }
    void questEvents() {
        for (const auto& e:quests->takeEvents()) std::printf("%s\n",e.text.c_str());
    }
    void journal() {
        std::printf("journal: %d of %zu species studied, renown %lld\n",quests->studied(),quests->journal().size(),(long long)quests->renown());
        for (const auto& e:quests->journal()) if (e.facts()>0) std::printf("%s",quests->page(*realm,e.species).c_str());
        std::printf("%s",quests->board(*realm).c_str());
        for (int k=0;k<quest::kGoals;++k)
            std::printf("goal [%c] %s\n",quests->reached(quest::Goal(k)) ? 'x' : ' ',quest::describe(quest::Goal(k)));
        std::fflush(stdout);
    }
    void chronicle() {
        std::printf("weather: %s\n%s%s",weather::describe(realm->now()).c_str(),realm->people().describe().c_str(),realm->culture().describe(realm->people()).c_str());
        for (const auto& q:realm->consequences()) std::printf("chronicle %.0f s: %s\n",double(q.atMs)*.001,q.text.c_str());
        std::fflush(stdout);
    }

    void record(gfx::Device& d) {
        if (recorded>=recordFrames) { platform::requestQuit(); return; }
        char name[32];
        std::snprintf(name,sizeof name,"/f%05d.ppm",recorded++);
        ++recordPending;
        d.captureNextFrame([this,path=recordDir+name](int w,int h,std::vector<uint8_t> px) {
            --recordPending;
            if (w<=0 || px.size()<std::size_t(w)*std::size_t(h)*4) return;
            std::ofstream out(path,std::ios::binary);
            out<<"P6\n"<<w<<" "<<h<<"\n255\n";
            std::vector<char> row(std::size_t(w)*3);
            for (int y=0;y<h;++y) {
                const uint8_t* src=&px[std::size_t(y)*std::size_t(w)*4];
                for (int x=0;x<w;++x) for (int k=0;k<3;++k) row[std::size_t(x)*3+std::size_t(k)]=char(src[x*4+k]);
                out.write(row.data(),std::streamsize(row.size()));
            }
        });
    }

    void frame(gfx::Device& d,double dt) {
        const double t0=now();
        if (reply) { const std::string r=*reply; reply.reset(); build(r); }
        if (!recordDir.empty() && wild) { if (recordPending>0) dt=0; else { dt=1./30.; record(d); } }
        if (!wild) {
            renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
            renderer.render(gfx::PassDesc{});
            return;
        }
        steer(float(dt));
        acc+=dt;
        int steps=0;
        double tick=0;
        const int catchUp=std::max(look.maxCatchUpSteps,1);
        if (net.on()) {
            // Shared world: a tick steps only when every player's input for it is in (or, under
            // rollback, within the prediction window).
            withSim([&](auto& sim) { net.pump(sim); return 0; });
            while (acc>=living::World::kDt && steps<catchUp && withSim([&](auto& sim) { return net.step(sim,player); })) { tick+=wild->stats().tickUs; acc-=living::World::kDt; ++steps; }
            acc=std::min(acc,double(living::World::kDt)*catchUp);
            if (net.desync() && frames%300==0) std::printf("net: desync at tick %lld\n",(long long)net.desync()->tick);
        } else {
            while (acc>=living::World::kDt && steps<catchUp) { this->tick(); tick+=wild->stats().tickUs; acc-=living::World::kDt; ++steps; }
            if (steps==catchUp) acc=0;
        }
        if (realm) realmEvents();
        if (quests) questEvents();
        const auto events=realm ? realm->takeWorldEvents() : wild->takeEvents();
        hear(events);
        for (const auto& e:events) {
            using K=living::EventKind;
            if (e.kind==K::tamed || e.kind==K::killed || e.kind==K::bitten || e.kind==K::preyed || e.kind==K::charged || e.kind==K::defended)
                std::printf("event %s %s at %.0f,%.0f\n",living::name(e.kind),bodyplan::name(wild->species()[std::size_t(e.species)].niche),e.x,e.z);
        }
        const int W=d.framebufferWidth(), H=d.framebufferHeight();
        if (compareForms()) formCamera();
        else if (followAnimal()) animalCamera(H);
        // Keep the visual streaming rings under the subject, without moving the
        // player's simulation interest or changing the population ledger.
        const float focusX=painter.watch ? cam.target.x : player.x;
        const float focusZ=painter.watch ? cam.target.z : player.z;
        // The plants live through the year and the weather before the land streams them.
        livePlants(float(dt));
        land.update(d,focusX,focusZ);
        grade();
        if (realm) {
            realmView.light(renderer.lighting,baseLight,realm->now(),realmView.flash(wild->time()));
            if (prismaOk && ++realmSkyFrame>=30) {
                realmSkyFrame=0;
                render::PhysicalSkySettings s;
                realmView.sky(s,physicalSky(),realm->now());
                prisma.setPhysicalSky(s);
            }
        }
        if (!realm) renderer.lighting=baseLight;
        const bool diving=!seas.empty() && small.underwater(renderer.lighting,cam.eye(),wild->water());
        renderer.beginScene(cam,W,H);
        if (diving) small.lamp(renderer,cam.eye(),render::normalize(cam.target-cam.eye()));
        // Animals for this view, culled by the camera's frustum.
        living::View v;
        const float3 eye=cam.eye();
        v.x=eye.x; v.y=eye.y; v.z=eye.z; v.fovY=cam.fovY; v.heightPx=float(H);
        const mat4 vp=cam.proj(float(W)/float(std::max(H,1)),false)*cam.view();
        v.viewProj=vp.m;
        quality::apply(look,v);
        if (!comparison.empty()) visible=comparison;
        else if (specimen) visible.assign(1,*specimen);
        else wild->collect(v,visible);
        hearSteps(eye);
        if (bakery) painter.adopt(d,*bakery);
        // The deep zones' swimmers join the crowd's draw, after the ears had the animals of the world.
        // genesis_wild keeps its sun at one place in the sky: it is always noon for the swarms.
        const I noon=visualAtlas ? std::max<I>(visualAtlas->planet.dayHours*5,1) : 120;
        const float focal=float(H)*.5f/std::tan(cam.fovY*.5f);
        const bool backdropOn=small.ready() && !followAnimal();
        if (backdropOn && !seas.empty()) {
            const auto& sp=wild->species();
            const auto fish=std::size_t(std::find_if(sp.begin(),sp.end(),[](const living::Species& s) { return s.niche==bodyplan::Niche::swimmer; })-sp.begin());
            if (fish<sp.size()) for (const auto& w:small.dwellers(eye,smallBudget,noon,wild->time()))
                if (const int form=painter.seaBiome(w.biome,w.layer); form>=0) {
                    auto in=small.instance(w,fish,form,eye,focal,v.lodPx);
                    if (in.px<v.lodPx[3]*.5f) continue;
                    // They are centimetres long: always their own body, never the crowd's stand-in.
                    in.px=std::max(in.px,v.lodPx[2]); in.lod=std::min<std::uint8_t>(in.lod,2);
                    visible.push_back(in);
                }
        }
        const auto painted=painter.draw(renderer,visible,wild->species(),float(dt));
        const I trees=land.draw(renderer,focusX,focusZ,look.treeM,eye,vp.m);
        SmallLife::Stats ss;
        if (backdropOn) ss=small.draw(renderer,d,eye,focal,smallBudget,landscape::month(I(wild->yearPhase()*1000)),noon,wild->time());
        craftModels.eye=eye;
        if (envInt("GENESIS_WILD_STONES",1)) {
            const bool bare=!spec.plant("ground");
            const auto& sl=spec.look.soil;
            float4 tint{.62f,.60f,.56f,1};
            if (bare) {   // the stones of a bare planet wear its dust
                const float3 c{std::pow(float(sl[0])*1e-3f,2.2f),std::pow(float(sl[1])*1e-3f,2.2f),std::pow(float(sl[2])*1e-3f,2.2f)};
                const float k=1.5f/std::max({c.x,c.y,c.z,.01f});
                tint={c.x*k,c.y*k,c.z*k,1};
            }
            stones.draw(renderer,craftModels,[this](float x,float z) { return wild->height(x,z); },[this](float x,float z) {
                if (wild->height(x,z)<wild->water()+.1f) return true;
                if (realm) for (const auto& v:realm->people().villages())
                    for (const auto& b:v.built) if (std::hypot(float(b.xMm)*.001f-x,float(b.zMm)*.001f-z)<float(b.widthMm)*.0005f+2.5f && b.kind!=settlement::Build::palisade) return true;
                return false;
            },eye,bare ? 1.f : 0.f,tint);
        }
        RealmView::Stats rs;
        if (realm) rs=realmView.draw(renderer,*realm,eye,wild->time(),[this](const RealmView::Person& p) {
            if (figure.ready()) figure.draw(renderer,p.x,p.y,p.z,p.yaw,p.tint,p.scale);
            return figure.ready();
        });
        // The player: the humanoid figure (Player.h), or the capsule, crouched lower, if it did not build.
        if (diving && script=="sea") {   // the camera dives alone
        } else if (comparison.empty() && figure.ready()) {
            figure.step(float(dt),wild->riding(me()) ? 0.f : playerSpeed,crouch);
            // A suit where a person cannot breathe or bear the planet (Surface.h): pale cloth, a glass helmet.
            const bool suit=!spec.look.breathable && !spectator;
            figure.draw(renderer,player.x,player.y,player.z,facing,spectator ? float4{.75f,.75f,.85f,.5f} : suit ? float4{1.35f,1.35f,1.4f,1} : float4{1,1,1,1});
            if (suit) {
                const float3 hd=figure.head();
                renderer.drawMesh(helmet,mat4::translate({hd.x,hd.y+.07f,hd.z}),{.75f,.85f,.95f,.35f},render::kDrawTransparent|render::kDrawNoCastShadow);
            }
        } else if (comparison.empty()) {
            const float k=crouch ? .65f : 1.f;
            renderer.drawMesh(avatar,mat4::translate({player.x,player.y,player.z})*mat4::rotateY(-facing)*mat4::scale({1,k,1}),
                              spectator ? float4{.6f,.6f,.7f,.5f} : float4{.85f,.3f,.2f,1});
        }
        for (int i=0;net.on() && i<std::min(wild->players(),WildNet::kMaxPlayers);++i) {
            // The other players, where the shared world has them, each tinted its own colour.
            if (i==me()) continue;
            static const float4 tints[WildNet::kMaxPlayers]={{1,.8f,.6f,1},{.55f,.7f,1,1},{.6f,1,.6f,1},{1,.6f,.9f,1},{1,1,.55f,1},{.6f,1,1,1},{.8f,.65f,1,1},{1,.7f,.6f,1}};
            const auto& o=wild->player(i);
            if (o.x==0 && o.z==0) continue;   // a slot nobody has played yet
            const float os=std::hypot(o.vx,o.vz);
            if (os>.1f) otherFacing[std::size_t(i)]=std::atan2(o.vz,o.vx);
            float4 tint=tints[i];
            if (!o.active) tint.w=.5f;
            auto& fig=others[std::size_t(i)];
            if (fig.ready()) {
                fig.step(float(dt),wild->riding(i) ? 0.f : os,o.crouch);
                fig.draw(renderer,o.x,o.y,o.z,otherFacing[std::size_t(i)],tint);
            } else {
                renderer.drawMesh(avatar,mat4::translate({o.x,o.y,o.z})*mat4::rotateY(-otherFacing[std::size_t(i)])*mat4::scale({1,o.crouch ? .65f : 1.f,1}),tint);
            }
        }
        // The flood raises the water over the lowlands (Realm.h, Weather.h).
        static const bool seaOn=envInt("GENESIS_WILD_SEA",1)!=0;   // 0: the sea plane is not drawn (GPU A/B)
        if (seaOn && spec.look.sea==surface::Sea::water) {   // frozen seas are ice ground, dry planets have none (Surface.h)
            const auto& w=spec.look.water;
            if (diving) {
                // From below the surface is a bright ceiling in the water's own colour. Opaque: the
                // physical sky fills every pixel nothing solid covers. The plane is one-sided, so it
                // is turned over (half a turn about X at its own height).
                const auto& fog=renderer.lighting.fogColor;
                renderer.drawMesh(sea,mat4::translate({0,2*wild->sea()+wild->flood(),0})*mat4::rotateX(3.14159265f),{fog.x*1.8f,fog.y*1.8f,fog.z*1.8f,1},
                    render::kDrawNoCastShadow|render::kDrawNoReceiveShadow|render::kDrawUnlit);
            } else if (LakeIce::frozen(land.waterIceMm())) {
                lakeIce.draw(renderer,land.snowPermille(),wild->flood());
            } else if (nereid) {
                // The engine's water (NEREID): wind waves, sun glitter, the sky and shore mirrored, the bed
                // seen through the shallows and lost with depth, foam where the water meets the land.
                const auto [vx,vz]=windNow();
                const float speed=std::hypot(vx,vz), gust=std::clamp(speed/12.f,.15f,1.f);
                renderer.drawNereidRippleMesh(sea,mat4::translate({0,wild->flood(),0}),
                    {seaStyle.absorption,seaStyle.shoreFoamDepth,seaStyle.depthTint,seaStyle.opacity},seaStyle.specular,seaStyle.refractionStrength,
                    {},0,0,{},{vx,vz,gust,1.f});
            } else renderer.drawMesh(sea,mat4::translate({0,wild->flood(),0}),{float(w[0])*1e-3f,float(w[1])*1e-3f,float(w[2])*1e-3f,.72f},
                render::kDrawTransparent|render::kDrawNoCastShadow);
        }
        gfx::PassDesc p;
        const auto& f=renderer.lighting.fogColor;
        p.clearColor[0]=f.x; p.clearColor[1]=f.y; p.clearColor[2]=f.z;
        const double t1=now();
        static const int postEnv=envInt("GENESIS_WILD_POST",-1);   // 0/1: post-processing off/on whatever the look says (A/B)
        if (prismaOk && (postEnv<0 ? look.post : postEnv!=0)) { renderer.render(p,&prisma); renderer.resolvePrisma(); }
        else renderer.render(p);
        const double t2=now();
        if (gpuStats) { d.timeGpuFrame(std::uint64_t(frames)); sampleGpu(d); }
        ++frames;
        if (quitAfter>0 && frames>=quitAfter) platform::requestQuit();
        // Frame-time governor (presentation only): the real frame interval, or the CPU time when recording.
        const auto& modelStats=renderer.modelStats();
        // Device readings a few times a second: a phone's thermal state steps the look down before it throttles.
        int thermal=-1;
        if (t2-vitalsWall>.5) {
            vitalsWall=t2;
            const auto ts=platform::thermalState();
            thermal=ts==platform::ThermalState::Unknown ? -1 : int(ts)-int(platform::ThermalState::Nominal);
            if (thermal>=0) frameReport.thermal(thermal);
            if (!reportPath.empty()) frameReport.memory(platform::memoryVitals().rssMiB);
        }
        if (adaptive && thermal>=0 && governor.thermal(thermal)) {
            look=governor.look();
            applyLook();
            std::printf("quality %s: thermal state %d, governor level %d\n",quality::name(prof.tier),thermal,governor.level());
        }
        if (adaptive && governor.frame(recordDir.empty() ? std::max(dt*1e3,(t2-t0)*1e3) : (t2-t0)*1e3,std::int64_t(modelStats.triangles))) {
            look=governor.look();
            applyLook();
            std::printf("quality %s: governor level %d (%.1f ms, %.0fk triangles average)\n",quality::name(prof.tier),governor.level(),governor.averageMs(),governor.averageTriangles()*1e-3);
        }
        if (adaptive && recordDir.empty() && renderGovernor.update(dt)) {
            applyShadows(renderGovernor.shadows());
            applyResolution();
            std::printf("quality %s: shadows tier %d, resolution %.2f of the device's\n",quality::name(prof.tier),renderGovernor.shadows(),
                double(prof.look.renderScale*renderGovernor.resolutionScale()));
        }
        frameCpu+=(t2-t0)*1e3; tickUs+=tick; collectUs+=wild->stats().collectUs; drawUs+=painted.us;
        if (!reportPath.empty()) {
            report::Frame rf;
            rf.cpuMs=(t2-t0)*1e3; rf.intervalMs=dt*1e3; rf.triangles=std::int64_t(modelStats.triangles);
            rf.drawCalls=renderer.drawCalls(); rf.drawn=wild->stats().drawn; rf.simUs=tick; rf.collectUs=wild->stats().collectUs;
            rf.submitUs=painted.us; rf.governorLevel=governor.level();
            frameReport.add(rf);
        }
        if (statsEvery>0 && frames%statsEvery==0) {
            // Wall-clock FPS (a recording run steps a fixed dt).
            const double wall=t2-statsWall;
            statsWall=t2;
            const auto& s=wild->stats();
            const auto& ms=renderer.modelStats();
            std::printf("frame %d: %.1f fps, cpu %.2f ms (render %.2f), sim %.0f us/frame, collect %.0f us, submit %.0f us | "
                "animals %lld loaded, %lld agents, %lld drawn (L0 %lld L1 %lld L2 %lld L3 %lld), real bodies %lld (%d breeds), plants by layer %lld/%lld/%lld (sized in %.1f ms, submitted in %.1f), grass %lld, trees %lld, tiles %zu | "
                "draw calls %u, instanced draws %llu, instances %llu, model triangles %llu | bodies resident %d (%.0f MB budgeted, %.1f MB measured), loading %d, waiting %d, loads %d, evictions %d, read max %.0f ms, upload max %.1f ms | crowd %lld members on %s (cpu %.0f us, gpu %.0f us) | "
                "player %.0f,%.0f health %.0f tamed %zu\n",
                frames,double(statsEvery)/std::max(wall,1e-6),frameCpu/statsEvery,(t2-t1)*1e3,tickUs/statsEvery,collectUs/statsEvery,
                drawUs/statsEvery,(long long)s.animals,(long long)s.agents,(long long)s.drawn,(long long)s.lod[0],(long long)s.lod[1],
                (long long)s.lod[2],(long long)s.lod[3],(long long)painted.skinned,painter.skinnedReady(),(long long)land.layerPlants()[0],(long long)land.layerPlants()[1],(long long)land.layerPlants()[2],land.plants().refreshMs,land.plants().submitMs,(long long)land.grassPatches(),(long long)trees,land.tiles(),renderer.drawCalls(),
                (unsigned long long)ms.instancedDraws,(unsigned long long)ms.drawnInstances,(unsigned long long)ms.triangles,
                painter.residencyStats().resident,double(painter.residencyStats().bytes)/1048576.0,double(painter.loadStats().gpuBytes)/1048576.0,painter.residencyStats().loading,
                painter.residencyStats().waiting,painter.residencyStats().loads,painter.residencyStats().evictions,painter.loadStats().readMsMax,painter.loadStats().uploadMsMax,
                (long long)s.crowdMembers,crowdCompute.lastGpu() ? "gpu" : "cpu",crowdCompute.cpuUs(),crowdCompute.gpuUs(),
                player.x,player.z,wild->player(me()).health,wild->companions().size());
            if (net.on()) {
                std::string where;
                for (int i=0;i<wild->players();++i) if (i!=me()) { char b[48]; std::snprintf(b,sizeof b," p%d %.0f,%.0f",i+1,wild->player(i).x,wild->player(i).z); where+=b; }
                std::printf("net: player %d of %d, %s, %s, shared tick %lld, %zu bytes sent, rollbacks %lld, others%s, %s\n",
                    me()+1,net.players(),net.rollback() ? "rollback" : "lockstep",net.running() ? "running" : "waiting",
                    (long long)net.tick(),net.sentBytes(),(long long)net.rollbacks(),where.c_str(),net.desync() ? "DESYNC" : "in sync");
            }
            if (small.ready()) std::printf("small life: %d motes, %d lights, %d deep swimmers, %d reef and vent stands\n",ss.motes,ss.lights,ss.dwellers,ss.stands);
            if (painter.animator().count) std::printf("clips: %s\n",painter.animator().summary().c_str());
            if (realm) {
                const auto o=realm->overview(player.x,player.z);
                std::printf("realm: %s | fires %lld burning, %lld ha burnt | villages %lld, people %lld | vegetation %.2f grazers %.2f predators %.2f | "
                    "drawn flames %d smoke %d scorch %d huts %d villagers %d rain sheets %d\n",weather::describe(realm->now()).c_str(),(long long)o.burning,
                    (long long)o.burntHa,(long long)o.villages,(long long)o.people,o.vegetation,o.grazers,o.predators,rs.flames,rs.smoke,rs.scorch,rs.huts,rs.folk,rs.drops);
            }
            if (gpuStats) {
                std::printf("frame %d gpu: %.2f ms/command buffer (max %.2f, %d samples), timeline %.2f ms/frame | gpu passes ms: %s | cpu sections ms: %s\n",frames,
                    gpuMs/std::max(gpuFrames,1),gpuMax,gpuFrames,passSpanMs/std::max(passFrames,1),passTimeline ? top(gpuPass,passFrames,8).c_str() : "n/a",
                    top(cpuSection,statsEvery,8).c_str());
                gpuMs=gpuMax=passSpanMs=0; gpuFrames=passFrames=0; gpuPass.clear(); cpuSection.clear();
            }
            std::fflush(stdout);
            frameCpu=tickUs=collectUs=drawUs=0;
        }
    }

    void loadVoices() {
        soundOn=false;
        if (envInt("GENESIS_WILD_SOUND",1)==0) return;
        if (!sound.running()) sound.init();
        kits=wildKits(spec);
        std::string error;
        try {
            if (!sound.loadBank(Json::parse(wildBank(spec)),[](const std::string&,std::string&) { return false; },&error)) {
                std::fprintf(stderr,"sound: %s\n",error.c_str());
                return;
            }
        } catch (const std::exception& e) { std::fprintf(stderr,"sound: %s\n",e.what()); return; }
        soundOn=true;
        std::printf("sound: %zu animal sounds of this planet%s\n",sound.soundCount(),sound.deviceOpen() ? "" : " (no audio device: silent)");
    }
    void hear(const std::vector<living::Event>& events) {
        if (!soundOn) return;
        const float3 eye=cam.eye();
        sound.setListener(eye.x,eye.z,cam.yaw,30);
        for (const auto& c:cues(events,*wild,kits)) {
            audio::PlayParams p;
            p.pitch=c.pitch;
            p.positional=true;
            p.x=c.x; p.z=c.z; p.y=wild->height(c.x,c.z)+1;
            sound.play(c.sound,p);
            ++cuesPlayed;
        }
    }

    // Footfalls and wingbeats of the animals drawn this frame; buzzing, gliding and slithering
    // animals hold a looping voice that follows them.
    void hearSteps(const float3& eye) {
        if (!soundOn) return;
        const auto h=footfalls.update(visible,wild->species(),kits,eye.x,eye.z);
        for (const auto& c:h.plays) {
            audio::PlayParams p;
            p.pitch=c.pitch; p.positional=true;
            p.x=c.x; p.z=c.z; p.y=c.y+.3f;
            sound.play(c.sound,p);
            ++stepsPlayed;
        }
        for (const auto id:h.stop) {
            if (const auto v=held.find(id); v!=held.end()) { sound.stop(v->second,.2f); held.erase(v); }
        }
        for (const auto& l:h.start) {
            audio::PlayParams p;
            p.pitch=l.pitch; p.positional=true; p.loop=1;
            p.x=l.x; p.z=l.z; p.y=l.y+.3f;
            held[l.animal]=sound.play(l.sound,p);
        }
        for (const auto& l:h.move)
            if (const auto v=held.find(l.animal); v!=held.end()) sound.setVoicePosition(v->second,l.x,l.y+.3f,l.z);
    }

    void init(gfx::Device& d) {
        dev=&d;
        // GLES (phones): each GL program is built when it is first drawn, and a model program that is not
        // ready yet skips its draws instead of holding the frame. Where the engine has background build
        // threads (Android without KHR_parallel_shader_compile) the first launch after an install shows
        // the world while its programs compile, instead of one frame of 50 s. GENESIS_WILD_ASYNC_SHADERS=0
        // builds every program before its first draw, as before.
        const bool asyncShaders=d.info().backend==gfx::Backend::GLES3 && envInt("GENESIS_WILD_ASYNC_SHADERS",1)!=0;
        if (asyncShaders) d.setDeferredShaderBuild(true);
        renderer.init(d);
        if (asyncShaders) renderer.setAsyncPipelineCompiles(true);
        // Quality profile for this machine (src/Quality.h): Sim fixed for the world, Look adapted to frame time.
        quality::Device qd;
        qd.gpu=d.info().name;
        qd.mobileGpu=gfx::isMobileGpu(qd.gpu);
        qd.weakGpu=gfx::isWeakMobileGpu(qd.gpu);
        qd.softwareGpu=d.info().executionKind==gfx::GpuExecutionKind::Software;
        qd.cores=int(std::thread::hardware_concurrency());
#if !defined(_WIN32)
        qd.memoryMb=I(sysconf(_SC_PHYS_PAGES))*I(sysconf(_SC_PAGE_SIZE))/(1024*1024);
#endif
        prof=quality::profile(quality::choose(qd),qd);
        look=prof.look;
        governor.reset(look);
        renderGovernor.reset(look.shadows,2);
        // Phones shade every pixel at full cost (docs/bench/android: one full-screen lit layer is ~27 ms on
        // an Adreno 610): once shadows and lights are down, the engine's ladder may lower the resolution too.
        renderGovernor.setResolutionSteps(qd.mobileGpu || qd.weakGpu ? render::QualityGovernor::kResolutionLevels-1 : 0);
        adaptive=envInt("GENESIS_WILD_GOVERNOR",1)!=0;
        applyResolution();
        std::printf("quality %s (gpu \"%s\", %d threads, %lld MB): load %.0f m, hot %.0f m, agents <= %d, drawn <= %d\n",
            quality::name(prof.tier),qd.gpu.c_str(),qd.cores,(long long)qd.memoryMb,prof.sim.loadM,prof.sim.hotM,prof.sim.maxAgents,look.maxDrawn);
        applyLook();
        // Crowd step on a headless compute device of the render backend's kind (results are bit-identical).
        const char* cm=std::getenv("GENESIS_WILD_COMPUTE");
        const auto mode=crowdgpu::parseMode(cm && *cm ? cm : "auto");
        if (mode!=crowdgpu::Mode::cpu) {
#if defined(__APPLE__)
            if (d.info().backend==gfx::Backend::Metal) computeDevice=gfx::createMetalDevice(nullptr);
#elif defined(AIVERSE_WITH_VULKAN)
            if (d.info().backend==gfx::Backend::Vulkan) { std::string e; computeDevice=gfx::createVulkanDevice(gfx::VulkanWindow{},&e); }
#endif
        }
        crowdCompute.attach(computeDevice.get(),mode);
        std::printf("crowd step: %s\n",crowdCompute.gpuAvailable() ? "GPU twin available" : "CPU");
        if (envInt("GENESIS_SCENE_BAKE",1)) {
            // Real bodies from genesis_scene's bake cache; animals stay primitive until their breed is ready.
            const char* cache=std::getenv("GENESIS_SCENE_CACHE");
            const char* home=std::getenv("HOME");
            const std::filesystem::path dir=cache && *cache ? std::filesystem::path(cache)
                : std::filesystem::path(home ? home : ".")/".cache"/"genesis-build"/"creatures";
            const char* baker=std::getenv("GENESIS_SCENE_BAKER");
            const std::string bin=baker && *baker ? baker : GENESIS_BAKER;
            if (std::filesystem::exists(bin)) {
                bakery=std::make_unique<Bakery>(dir,bin,2,envInt("GENESIS_SCENE_BAKE_TIMEOUT",300));
                std::printf("creature cache %s\n",dir.string().c_str());
            } else {
                // No baker (an Android app, a copied binary): breeds already in the cache still get real bodies.
                bakery=std::make_unique<Bakery>(dir,std::string(),0,0);
                std::printf("creature cache %s, read only (no baker at %s)\n",dir.string().c_str(),bin.c_str());
            }
        }
        gpuStats=envInt("GENESIS_WILD_GPU",0)!=0;
        if (gpuStats) passTimeline=d.enableGpuPassTimeline(true);
        if (envInt("GENESIS_WILD_INSTANCING",1)==0) renderer.setModelInstancingEnabled(false);   // A/B measurement
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            // PRISMA tier: Medium (physical sky, AO, bloom from 1/4 size) up to the high profile,
            // High on ultra; AIVERSE_POSTFX=off|low|medium|high overrides (the engine's own pick).
            prisma.setQuality(std::getenv("AIVERSE_POSTFX") ? render::Prisma::defaultQualityFor(d,false)
                : prof.tier>=quality::Tier::ultra ? render::PrismaQuality::High : render::PrismaQuality::Medium);
            // Soft shading: screen-space AO darkens crowns inside, grass roots and contacts. On by
            // default from the high profile (about 0.5 ms of GPU on an M3 Ultra at 720p); GL ES needs
            // the engine's highp samplers (GlesShaderPrelude.h), else lowp depth draws bands on the
            // ground. GENESIS_WILD_AO=0/1 overrides.
#if __has_include("engine/gfx/GlesShaderPrelude.h")
            const bool aoSafe=true;
#else
            const bool aoSafe=d.info().backend!=gfx::Backend::GLES3 && d.info().backend!=gfx::Backend::GL33;
#endif
            const bool ao=envInt("GENESIS_WILD_AO",aoSafe && prof.tier>=quality::Tier::high ? 1 : 0)!=0;
            aoOn=ao;
            prismaOk=true;
            grade();
        }
        render::MeshBuilder a;
        a.color(render::rgba(230,230,230)).cylinder({0,0,0},.22f,1.25f,12,true,.2f).sphere({0,1.5f,0},.16f,8,12);
        a.box({.18f,1.32f,0},{.18f,.06f,.06f});   // a nose: which way the player faces
        avatar=a.upload(d);
        render::MeshBuilder h;
        h.color(render::rgba(255,255,255)).sphere({0,0,0},.2f,12,16);
        helmet=h.upload(d);
        {
            const char* cache=std::getenv("GENESIS_SCENE_CACHE");
            const char* home=std::getenv("HOME");
            const std::filesystem::path dir=cache && *cache ? std::filesystem::path(cache)
                : std::filesystem::path(home ? home : ".")/".cache"/"genesis-build"/"creatures";
            if (envInt("GENESIS_WILD_FIGURE",1) && figure.load(d,dir)) std::printf("player figure ready\n");
            if (std::getenv("GENESIS_WILD_NET") && envInt("GENESIS_WILD_FIGURE",1)) for (auto& o:others) o.load(d,dir);
        }
        cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",12)); cam.pitch=.35f; cam.yaw=2.4f; cam.zNear=.2f; cam.zFar=8000; cam.maxDistance=600; cam.minDistance=2;
        densityPermille=envInt("GENESIS_WILD_DENSITY",int(prof.sim.densityPermille));
        statsEvery=envInt("GENESIS_WILD_STATS",60);
        painter.animator().count=envInt("GENESIS_ANIM_LOG",0)!=0;   // print the clips drawn with each stats line
        quitAfter=envInt("GENESIS_WILD_QUIT_AFTER",0);
        painter.setAsyncLoading(envInt("GENESIS_WILD_ASYNC_LOAD",1)!=0);
        if (const char* r=std::getenv("GENESIS_WILD_REPORT"); r && *r) {
            reportPath=r;
            const auto dd=platform::deviceDescription();
            frameReport.set("tier",quality::name(prof.tier));
            frameReport.set("gpu",d.info().name);
            frameReport.set("model",dd.model);
            frameReport.set("os",dd.os);
            frameReport.set("cores",double(qd.cores));
            frameReport.set("memoryMb",double(qd.memoryMb));
            frameReport.set("maxTriangles",double(prof.look.maxTriangles));
            frameReport.set("bodyBudgetMb",double(prof.look.bodyBudgetMb));
            frameReport.set("governor",adaptive ? 1.0 : 0.0);
            frameReport.set("asyncLoad",envInt("GENESIS_WILD_ASYNC_LOAD",1)!=0 ? 1.0 : 0.0);
            if (const char* sc=std::getenv("GENESIS_WILD_SCRIPT")) frameReport.set("script",sc);
        }
        if (const char* s=std::getenv("GENESIS_WILD_SCRIPT")) script=s;
        spectator=followAnimal() || envInt("GENESIS_WILD_SPECTATOR",0)!=0;
        if (const char* dir=std::getenv("GENESIS_SCENE_RECORD"); dir && *dir) {
            recordDir=dir;
            std::filesystem::create_directories(recordDir);
            recordFrames=std::max(envInt("GENESIS_SCENE_RECORD_FRAMES",300),1);
        }
        controls();
        realmOn=envInt("GENESIS_WILD_REALM",1)!=0;
        realmLatitude=int(atlaspick::latitudeFromEnv());
        if (const char* m=std::getenv("GENESIS_WILD_MINDS"); m && *m) realmMinds=m;
        net.configure();
        if (net.role()==WildNet::Role::host) {
            WildNet::Settings s; s.densityPermille=densityPermille; s.simTier=std::uint8_t(prof.tier);
            s.realm=realmOn; s.latitude=realmLatitude; s.minds=realmMinds;
            net.openHost(pj::dump(request),s);
        } else if (net.role()==WildNet::Role::join) {
            // Wait for the host's world (a rollback session waits for every player).
            std::optional<std::string> world;
            if (net.connect()) {
                std::printf("net: connected, waiting for the host's world\n");
                std::fflush(stdout);
                while (net.on() && !(world=net.handshake(50))) {}
            }
            if (world) {
                std::string err;
                if (!pj::parse(*world,request,&err)) std::fprintf(stderr,"net: bad world request from the host: %s\n",err.c_str());
                densityPermille=net.settings().densityPermille;
                realmOn=net.settings().realm; realmLatitude=net.settings().latitude; realmMinds=net.settings().minds;
                netSim=quality::Tier(std::min<int>(net.settings().simTier,int(quality::Tier::ultra)));
                std::printf("net: host's world %s, density %lld, simulation tier %s\n",world->c_str(),(long long)densityPermille,quality::name(*netSim));
            }
        }
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        ask();
    }

    void writeReport() {
        if (reportPath.empty() || !wild) return;
        const auto& rs=painter.residencyStats();
        const auto& ls=painter.loadStats();
        frameReport.set("animalsLoaded",double(wild->stats().animals));
        frameReport.set("bodiesResident",double(rs.resident));
        frameReport.set("bodyLoads",double(ls.uploads));
        frameReport.set("bodyEvictions",double(rs.evictions));
        frameReport.set("bodyGpuMb",double(ls.gpuBytes)/1048576.0);
        frameReport.set("bodyReadMsMax",ls.readMsMax);
        frameReport.set("bodyReadMsMean",ls.uploads ? ls.readMsTotal/ls.uploads : 0.0);
        frameReport.set("bodyUploadMsMax",ls.uploadMsMax);
        frameReport.set("bodyUploadMsMean",ls.uploads ? ls.uploadMsTotal/ls.uploads : 0.0);
        frameReport.set("governorLevelEnd",double(governor.level()));
        frameReport.set("terrainTiles",double(land.tiles()));
        if (dev) { frameReport.set("width",double(dev->framebufferWidth())); frameReport.set("height",double(dev->framebufferHeight())); }
        if (frameReport.write(reportPath,prof.look.frameBudgetMs)) std::printf("report %s\n",reportPath.c_str());
        else std::fprintf(stderr,"report: cannot write %s\n",reportPath.c_str());
        std::fflush(stdout);
    }

    void shutdown() {
        writeReport();
        realm.reset();
        if (wild) wild->setCrowdSolver({});
        crowdCompute.shutdown();
        computeDevice.reset();
        bakery.reset();
        if (dev) { small.release(*dev); realmView.release(*dev); craftModels.release(*dev); figure.release(*dev); for (auto& o:others) o.release(*dev); painter.release(*dev); land.release(*dev); lakeIce.release(*dev); releaseMesh(*dev,sea); releaseMesh(*dev,avatar); releaseMesh(*dev,helmet); }
        if (prismaOk) prisma.shutdown();
        renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    argc=android_env::apply(argc);   // Android: settings from a file (no shell environment there)
    static App app;
    const std::string text=argc>1 ? argv[1] :
        R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
    std::string error;
    if (!pj::parse(text,app.request,&error) || !app.request.isObject()) {
        std::fprintf(stderr,"usage: genesis_wild [request-json]   (%s)\n",error.c_str());
        return 2;
    }
    // Any planet of the catalogue or of an exoplanet request (PlanetRequest.h).
    if (!planetFromEnv(app.request)) return 2;
    platform::AppConfig config;
    config.title="GENESIS — wild";
    config.width=1280; config.height=720;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) { app.init(d); };
    cb.frame=[](gfx::Device& d,double dt) { app.frame(d,dt); };
    cb.event=[](const platform::Event& e) { if (app.adapter) app.event(e); };
    cb.shutdown=[] { app.shutdown(); };
    return platform::run(config,cb);
}
