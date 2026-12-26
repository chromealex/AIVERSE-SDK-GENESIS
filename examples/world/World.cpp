// The shared viewer of worlds on AIVERSE for the browser: one scene in true scale, see docs/world-viewer.md.
#include "Cities.h"
#include "CityShell.h"
#include "Landmarks.h"
#include "Stoneworks.h"
#include "Traces.h"
#include "Traffic.h"
#include "Year.h"

#include "Rings.h"
#include "Beam.h"
#include "RingEye.h"
#include "Belt.h"
#include "Oort.h"
#include "Zodiac.h"
#include "Clouds.h"
#include "Course.h"
#include "Giant.h"
#include "Fallen.h"
#include "Grass.h"
#include "Moss.h"
#include "Craft.h"
#include "FaunaLayer.h"
#include "Finish.h"
#include "Tempo.h"
#include "Floes.h"
#include "Dive.h"
#include "Follow.h"
#include "Foot.h"
#include "Glow.h"
#include "Clusters.h"
#include "Galaxies.h"
#include "Nebulae.h"
#include "NebulaeFar.h"
#include "Cosmos.h"
#include "../planet/Herbs.h"
#include "../planet/Tracks.h"
#include "../planet/Vale.h"
#include "Fall.h"
#include "Holes.h"
#ifdef GENESIS_NO_STATION
#include "NoStation.h"
#else
#include "DeckLayer.h"
#include "Destroyer.h"
#include "ShipLayer.h"
#include "ShipWay.h"
#include "Station.h"
#endif
#include "RimeLayer.h"
#include "HoarLayer.h"
#include "Orthea.h"
#include "OrtheaLayer.h"
#include "InsideLayer.h"
#include "NeutronFile.h"
#include "Odd.h"
#include "Omen.h"
#include "Ground.h"
#include "Hearing.h"
#include "Heaven.h"
#include "Stroll.h"
#include "Sea.h"
#include "Steps.h"
#include "Sky.h"
#include "Star.h"
#include "Bergs.h"
#include "Pack.h"
#include "Eclipse.h"
#include "Tele.h"
#include "Epoch.h"
#include "Era.h"
#include "Stones.h"
#include "Swarm.h"
#include "Collectors.h"
#include "Camp.h"
#include "Clinkers.h"
#include "CrawlerCrew.h"
#include "Settlement.h"
#include "Settlers.h"
#include "Pillar.h"
#include "Spires.h"
#include "CaveLayer.h"
#include "CisternLayer.h"
#include "GrottoLayer.h"
#include "GrottoPorch.h"
#include "Settlement.h"
#include "Isles.h"
#include "Surge.h"
#include "RidgerLayer.h"
#include "SandWormLayer.h"
#include "Skytown.h"
#include "Vents.h"
#include "Fountains.h"
#include "MacroLens.h"
#include "Mist.h"
#include "Rain.h"
#include "DustWall.h"
#include "Daybreak.h"
#include "Refuge.h"
#include "Spaceport.h"
#include "Escort.h"
#include "Smokes.h"
#include "Eruptions.h"
#include "Melts.h"
#include "Fumes.h"
#include "Plumes.h"
#include "Pulse.h"
#include "DrifterLayer.h"
#include "LeviathanLayer.h"
#include "Undersea.h"
#include "WetLens.h"
#include "WaterlinePass.h"
#include "WhirlPass.h"
#include "Wrecks.h"
#if __has_include("../planet/Plumes.h")
#include "../planet/Plumes.h"
#define GENESIS_PLUMES 1
#endif
#include "engine/data/Json.h"
#include "engine/platform/Platform.h"
#include "engine/render/Prisma.h"
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <unordered_set>
#include <emscripten/emscripten.h>

using namespace genesis;
using namespace genesis::world;
namespace platform=aiverse::platform;
namespace render=aiverse::render;
using aiverse::Json;

// rank: the smaller goes first in every worker.
EM_JS(int, pageTurns, (), { return +(new URLSearchParams(location.search).get('turns')) || 0; });      // ?turns=1|2|4: for comparisons, see CloudQuality
EM_JS(void, pageWish, (int body, int face, int level, int x, int y, double rank, int draft), { Module['world'].wish(body,face,level,x,y,rank,draft); });
EM_JS(int, pageGrow, (const char* layer, int body, int face, int level, int x, int y, double rank), { return Module['world'].grow(UTF8ToString(layer),body,face,level,x,y,rank); });
// Nobody waits for it any more; an empty layer: a tile of the ground.
EM_JS(void, pageDrop, (const char* layer, int body, int face, int level, int x, int y), { Module['world'].drop(UTF8ToString(layer),body,face,level,x,y); });
EM_JS(int, pageRoom, (), { return Module['world'].room(); });
EM_JS(void, pagePaw, (int body, double lat, double lon, double heading, int hind, int side, double size, double count), { Module['world'].paw(body,lat,lon,heading,hind,side,size,count); });
EM_JS(void, pageTread, (int body, double lat, double lon, int begins), { Module['world'].tread(body,lat,lon,begins); });
EM_JS(void, pageNeed, (int body, int what), { Module['world'].need(body,what); });
/// The ice of the sea for this time of the year, a byte a cell, for the workers.
EM_JS(void, pageFrozen, (int body, const void* ice, int w, int h), { Module['world'].frozen(body,HEAPU8.slice(ice,ice+w*h),w); });
EM_JS(int, pageLean, (), { return Module['world'].lean ? 1 : 0; });
/// The share of the page's pixels that is drawn; the engine reads it when the page changes its size.
EM_JS(void, pageResize, (), { dispatchEvent(new Event('resize')); });
// What part of the screen's own pixels a side of the picture has.
EM_JS(double, pageShare, (), { const c = Module.canvas; return c && c.clientWidth ? Math.min(1, c.width / (c.clientWidth * devicePixelRatio)) : 1; });
EM_JS(void, pageSharpen, (int beast), { Module['world'].sharpen(beast); });
EM_JS(void, pageAnimal, (int body, int kind), { Module['world'].animal(body,kind); });
EM_JS(void, pageTownsman, (int body, int who, int kind, double speed), { Module['world'].townsman(body,who,kind,speed); });
EM_JS(void, pageClinker, (int coat), { Module['world'].clinker(coat); });
EM_JS(void, pageModel, (const char* file), { Module['world'].model(UTF8ToString(file)); });
EM_JS(void, pageWreck, (const char* name, int whole), { Module['world'].wreck(UTF8ToString(name), !!whole); });
EM_JS(int, pageWipe, (int x, int y, int size), { if (!GLctx.wipe) return 0; GLctx.wipe(x,y,size); return 1; });
EM_JS(void, pageWreckless, (), { Module['world'].wreckless(); });
EM_JS(void, pageCrown, (const char* tree), { Module['world'].crown(UTF8ToString(tree)); });
EM_JS(void, pageFelled, (), { Module['world'].felled(); });
EM_JS(void, pageVeil, (int w, int h), { Module['world'].veiled(GLctx,w,h); });
/// What the page read back is taken here, while nothing of this frame has been sent yet.
EM_JS(void, pageBefore, (), { Module['world'].before(); });
/// Milliseconds since the last question in which the page had nothing to do.
EM_JS(double, pageIdle, (), { return Module['world'].idle(); });
/// Between these the picture itself is drawn: whatever is not ready may be left out of this frame.
/// Drawings left out so far in this picture because their program is not built.
EM_JS(int, pageTrial, (int on), { GLctx.trial=on && GLctx.canTry; return GLctx.trial ? 1 : 0; });
EM_JS(int, pageBuilding, (), { return GLctx.building ? GLctx.building() : 0; });
EM_JS(int, pageLeft, (), { return GLctx.late | 0; });
EM_JS(void, pagePatient, (int on), { GLctx.patient=on; });
/// Between these a picture is drawn that nobody sees: of the programs that have never drawn yet only one may, for its first drawing holds a Mac for .2 s to seconds.
EM_JS(void, pageBehind, (int on), { GLctx.behind=on; if (on) GLctx.fresh=GLctx.held=0; });
/// Between these a question whether a program is ready is answered in truth, on phones by building it at once.
EM_JS(void, pageDemand, (int on), { GLctx.demand=on; });
// 1 where a program cannot be built behind the picture (most phones); calm: the eye stands, a long picture is not felt.
EM_JS(int, pageBlunt, (), { return GLctx.blunt|0; });
EM_JS(void, pageCalm, (int on), { GLctx.calm=on; });
/// How many things were left out since the last question.
EM_JS(int, pageLate, (), { const n=GLctx.late|0; GLctx.late=0; return n; });
EM_JS(void, pageFrame, (int drawn), { Module['world'].frame(drawn); });
EM_JS(int, pageFile, (const char* name), { return Module['world'].file(UTF8ToString(name)); });
EM_JS(std::uint8_t*, pageTake, (const char* name, int* size), { return Module['world'].take(UTF8ToString(name), size); });
EM_JS(void, pageFail, (const char* what), { Module['world'].fail(UTF8ToString(what)); });

namespace {
/// Maps are kept from picture to picture, so in a trial they are drawn all the same.
struct Untried { bool was; explicit Untried(bool on) : was(on && EM_ASM_INT({ return GLctx.trial ? 1 : 0; })) { if (was) pageTrial(0); } ~Untried() { if (was) pageTrial(1); } };
struct Patient { bool after; explicit Patient(bool on=true, bool after=false) : after(after) { pagePatient(on); } ~Patient() { pagePatient(after); } };
double clampd(double x, double a, double b) { return std::max(a,std::min(b,x)); }

class World {
    gfx::Device* dev=nullptr;
    render::Renderer3D renderer;
    SunShade shade{renderer}; bool settledMaps_=false;      // all maps were drawn anew since the eye rests
    render::Prisma prisma;
    Ground ground;
    Heaven heaven;
    struct Extra { double dim=1e-3; float glows=0; bool mat=false, cinema=false, melt=false; float meltSea=2;      // dim: light on a planet without a star against a star's; not zero, own light is counted beside it
        bool bygone=false, cloudless=false;         // bygone: the ground of another age; cloudless: its clouds were dropped to make room
        planet::Bands bands; std::vector<float> shades; AirModel model; double mieFar=0; int haze=0, smoke=0; std::optional<float3> soil; std::optional<ForestPlan> wood; CloudSky clouds; std::optional<planet::Showers> showers; std::unique_ptr<CloudAir> sheets; double knee=0, veil=1, uneven=1.03, gravity=9.81, g=9.81, pressure=101325, wind=7, day=24; double last=0, close=0, low=0, land=0; bool behind=false, airy=false, cloudy=false, globe=false, pictured=false, mapped=false, sea=false, seen=false; int asked=0; Heaven::Skin skin; gfx::TextureHandle photo, finer; int photoWide=0; std::unique_ptr<Bc7> packing; std::string id, life; double coldC=-19, middleC=15, hotC=36, rain=0; bool locked=false; int sstWidth=0; std::vector<std::uint8_t> sst; double sstScale=1, sstLow=0; };
    CloudAir vacuum;                            // the same sheets for all bodies without air
    Air bare;                                   // for the sky at the star
    Clouds* clouds=nullptr; Forest* forest=nullptr;
    Rings* rings=nullptr;
    Floes* floes=nullptr; Pack* pack=nullptr;
    Sea* sea=nullptr; bool waved=false; int seaOf=-1;
    /// Whether the last picture had the water of the sea layer. Its programs are built while the ground is there already, and ground that leaves its bed out showed the stars through every ocean.
    bool poured_=false; int spilt_=0;
    std::set<int> bygone_;                      // bodies whose animals belong to another age
    Trample trample;      // what the herd has laid down; grass and forest ask it
    std::unique_ptr<Prints> prints;      // and what it has left in the snow; the ground draws it
    Herd* herd=nullptr; bool shaggy=false; Stroll stroll; FaunaLayer* fauna=nullptr; Grass* grass=nullptr; Moss* moss=nullptr; Fallen* fallen=nullptr;
    std::vector<Name> labels;
    std::vector<Extra> extra;
    std::vector<Ground::View> views;
    std::uint64_t submitted=0, prior=0;
    double expected=0; int goal=-1;             // how long a flight has waited for its destination
    /// A star that is no ball shows its shape earlier: the sky knows only balls.
    static double from(const Body& b) { return (b.mate>=0 && b.drop) || b.spin>0 ? 12 : kStarFrom; }
    /// Other stars go round with this one: then all of them are drawn alike from afar, by sparks, or the one at hand is orange beside a redder neighbour that is white.
    bool paired(int star) const { if (star<0 || !sparks.ready() || space.bodies[std::size_t(star)].look!=Body::Star) return false;
        for (std::size_t k=0;k<space.bodies.size();++k) if (int(k)!=star && space.bodies[k].look==Body::Star && !space.bodies[k].gone && space.root(int(k))==space.root(star)) return true; return false; }
    static constexpr double kStarFrom=40;       // pixels of the radius from which the star layer draws the disc instead of the sky
    bool atOnce=false;          // for stills: no eye that slowly gets used to the light
    double exposure=1, elapsed=0, wall_=0, still=0, steady=0, lastFloor=0;
    Axes lastAxes; int lastBody=-1; double lastUnit=0, lastLens[2]{}, lastSink[2]{0,1}; Vec lastEye;

    std::vector<std::unique_ptr<Layer>> layers, asleep;
    gfx::TextureHandle groundDepth, groundSheet, groundMarks; int depthW=0, depthH=0;

    /// The ground alone, half the size, for the marches of the layers; under water in full and with its normals.
    void groundPass(int w, int h, const std::vector<int>& bodies) {
        const int hw=submerged ? w : std::max(1,w/2), hh=submerged ? h : std::max(1,h/2);
        if (hw!=depthW || hh!=depthH) {
            for (auto* t:{&groundDepth,&groundSheet,&groundMarks}) if (t->valid()) dev->destroyTexture(*t);
            gfx::TextureDesc t; t.width=hw; t.height=hh; t.filter=gfx::Filter::Nearest; t.renderTarget=true;
            t.format=gfx::PixelFormat::Depth; groundDepth=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA16F; groundSheet=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA8; groundMarks=dev->createTexture(t); depthW=hw; depthH=hh;
        }
        gfx::RenderTargetPassDesc p; p.colorCount=2; p.colors[0].texture=groundSheet; p.colors[0].clearColor[3]=60000; p.colors[1].texture=groundMarks; p.depth.texture=groundDepth;
        if (!dev->beginRenderTargets(p)) return;
        const Patient patient(frames>20);      // drawn anew in every picture: a program that is not built yet is missing for a moment instead of holding it
        const mat4 clip=camera.proj(float(w)/h,dev->info().clipDepthZeroToOne)*camera.view();
        // Only water, clouds, lava and what grows out of them read it: where there are none in the picture it stays clear.
        const bool read=submerged || std::any_of(bodies.begin(),bodies.end(),[&](int i) { const auto k=std::size_t(i); return (extra[k].sea || extra[k].cloudy || extra[k].melt || (eruptions && eruptions->host()==i && eruptions->shown()>=0)) && extra[k].seen && views[k].frame.pixels>6; });
        if (read) for (int i:bodies) if (!views[std::size_t(i)].tiles.empty()) {
            const auto& f=views[std::size_t(i)].frame; const bool few=lean && !submerged && !(sea && seaOf==i && !sea->dry) && !(cities && cities->taken(planet::normalize(f.eye)));
            ground.sheet(*dev,views[std::size_t(i)],clip,submerged && i==dive.body(),few,!submerged && !extra[std::size_t(i)].sea && !(cities && cities->taken(planet::normalize(f.eye))));
        }
        for (const auto& l:layers) for (int i:bodies) l->sheet(*dev,views[std::size_t(i)].frame,clip);
        dev->endPass();
        for (auto& v:views) { v.frame.groundDepth=groundDepth; v.frame.groundSheet=groundSheet; v.frame.groundMarks=groundMarks; v.frame.groundWidth=hw; v.frame.groundHeight=hh; }
    }
    /// What the camera asks about the scene.
    struct Eyes final : SpaceWorlds {
        const World& of;
        explicit Eyes(const World& w) : SpaceWorlds(w.space), of(w) {}
        double ground(int i, Vec d, double) const override { return of.craftAt(i) ? 0 : of.floorAt(i,d); }
        double beneath(int i, Vec at, double) const override { const double r=length(at); return of.craftAt(i) ? 0 : of.floorAt(i,at*(1/r),r); }
        double see(int i, Vec eye, Vec d) const override { Ground::Hit hit; return of.craftAt(i) || !of.ground.folds(i) ? NAN : of.ground.cast(i,eye,d,1e30,hit) ? hit.way : -1; }
        bool water(int i, Vec d) const override { return !of.craftAt(i) && of.undersea && of.extra[std::size_t(i)].sea && of.brinkAt(i,d)<0; }
        double skin(int i, Vec d, double k) const override {
            if (of.craftAt(i)) return 0;
            const auto& b=of.space.bodies[std::size_t(i)]; if (b.look!=world::Body::Giant && b.look!=world::Body::Star) return of.floorAt(i,d);
            const double y=d.y/(1-b.flat); (void)k; return b.radius*(1/std::sqrt(d.x*d.x+y*y+d.z*d.z)-1);
        }
        double touch(int i, Vec eye, Vec look) const override {
            const auto* c=of.craftAt(i); Craft::Place p; if (!c || !of.placed(*c,date,p)) return NAN;
            const Axes own=space.axes(c->body,date), a=anchor(i).axes; const Vec at=own.in(a.out(eye))+(p.stands ? p.y*p.middle : Vec{}), to=own.in(a.out(look));
            return of.craft->touch(c->body,c->id,{dot(p.x,at),dot(p.y,at),dot(p.z,at)},{dot(p.x,to),dot(p.y,to),dot(p.z,to)});
        }
        double stone(int i, Vec eye, Vec d, double far) const override { double t=-1; if (!of.craftAt(i)) for (const auto& l:of.layers) if (const double q=l->solidHit(i,eye,d,t>0 ? t : far);q>0) t=q; return t; }
        double room(int i, Vec at) const override { return of.station && i==of.station->body() ? std::max(of.station->gap(at),0.) : of.ship(i) ? std::max(of.destroyer->gap(at),0.) : -1; }
        Vec away(int i, Vec at) const override { Vec n; if (of.station && i==of.station->body()) of.station->gap(at,&n); else if (of.ship(i)) of.destroyer->gap(at,&n); else return SpaceWorlds::away(i,at); return n; }
        Vec pass(int i, Vec from, Vec to) const override { return of.station && i==of.station->body() ? of.station->pass(from,to,.02) : of.ship(i) ? of.destroyer->pass(from,to,.02) : to; }
        double height(int i, double distance, double tilt) const override { return distance*std::cos(tilt)-(of.giant ? of.giant->sunk(i,distance) : 0); }
        double reach(int i, double h, double tilt) const override { return of.giant ? of.giant->reach(i,h,tilt) : 0; }
        // Numbers from kCrafts on are craft the camera has been to: small bodies of their own. Systems of other stars come later than they.
        Anchor anchor(int i) const override {
            const auto* c=of.craftAt(i);
            if (!c) {
                Anchor b=SpaceWorlds::anchor(i);
                if (space.bodies[std::size_t(i)].look==world::Body::Giant) { const bool deep=of.giant && of.giant->deep(i); const double k=deep ? of.giant->unit(i) : 1; b.closest=deep ? Giant::kLow*k : 2e6; b.level=deep ? Giant::kOpen*k : 0; }     // without its air it is a ball
                return b;
            }
            Craft::Place p; of.placed(*c,date,p);
            const Axes own=space.axes(c->body,date); const bool star=space.bodies[std::size_t(c->body)].look==world::Body::Star;
            Anchor a;
            a.axes={own.out(p.x),own.out(p.y),own.out(p.z)};
            if (star) {     // round the Sun: axes of the place, for those of the craft are known only with its model
                const Vec sun=normalize(p.at)*-1, side=normalize(cross(sun,std::fabs(sun.y)<.9 ? Vec{0,1,0} : Vec{0,0,1}));
                a.axes={own.out(side),own.out(cross(sun,side)*-1),own.out(sun*-1)};
            }
            a.radius=p.size*.5; a.closest=p.size*.04; a.craft=true; a.landed=p.stands; if (p.stands) a.fit=1.3; a.host=star ? -1 : c->body;
            a.star=(star ? Vec{} : SpaceWorlds::anchor(c->body).star)-own.out(p.at);
            return a;
        }
        Vec inside(int i) const {
            const auto* c=of.craftAt(i); Craft::Place p;
            if (!c || !of.placed(*c,date,p)) return {};
            return space.axes(c->body,date).out(p.stands || p.hangs ? p.at+p.y*p.middle : p.at);   // what stands or hangs in the air is looked at in its middle, not at its feet
        }
        Vec apart(int a, int b) const override {
            const int i=of.hostOf(a), j=of.hostOf(b); const Vec v=inside(b)-inside(a);
            return i==j ? v : space.from(i,j,date)+v;
        }
        Vec place(int i) const override { return space.place(of.hostOf(i),date)+inside(i); }
    };
    struct Visit { int body; std::string id; };
    std::vector<Visit> visits;
    Craft* craft=nullptr;
    Finish finish;
    static constexpr int kCrafts=1<<20;
    const Visit* craftAt(int i) const { return i>=kCrafts && std::size_t(i-kCrafts)<visits.size() ? &visits[std::size_t(i-kCrafts)] : nullptr; }
public:
    Cities* cities=nullptr;
    Landmarks* landmarks=nullptr; Stoneworks* stoneworks=nullptr; Fountains* fountains=nullptr; Smokes* smokes=nullptr; Eruptions* eruptions=nullptr; Omen* omen=nullptr; Melts* melts=nullptr; LavaFumes* fumes=nullptr; Surge* surge=nullptr; RidgerLayer* ridger=nullptr; SandWormLayer* sandworm=nullptr; Skytown* skytown=nullptr; Station* station=nullptr; Destroyer* destroyer=nullptr; Camp* camp=nullptr; Pillar* pillar=nullptr; Spires* spires=nullptr; Daybreak* daybreak=nullptr; Refuge* refuge=nullptr; Spaceport* spaceport=nullptr; Isles* isles=nullptr; OrtheaBall* tides=nullptr; GrottoPorch* porches=nullptr;
    Settlement* settlement=nullptr;
    Traffic* traffic=nullptr; double wall=0;       // wall: Unix seconds of this frame, for what flies now
    /// A craft of the cards, or an airliner: "flight-" and its address in six hexadecimal digits; or a train: "train-" and its number in eight.
    static bool flies(const std::string& id) { return id.starts_with("flight-") || id.starts_with("train-"); }
    bool placed(const Visit& v, double day, Craft::Place& p) const {
        if (!flies(v.id)) return craft && craft->place(v.body,v.id,day,p);
        Traffic::Stand s; const bool train=v.id[0]=='t'; if (!traffic) return false;
        const auto number=std::uint32_t(std::strtoul(v.id.c_str()+(train ? 6 : 7),nullptr,16)); if (!(train ? traffic->ride(number,s) : traffic->stand(number,space.bodies[std::size_t(v.body)].radius,s))) return false;
        p.at=s.at; p.x=s.x; p.y=s.y; p.z=s.z; p.size=s.size; return true;
    }
    Space space;
    CityShell* shell=nullptr;               // the city of a people as wide as their planet
    Stones* stones=nullptr; Macro macro; StarBody* star=nullptr; Vents* vents=nullptr; Plumes* plumes=nullptr; Bergs* bergs=nullptr; Wrecks* wrecks=nullptr; Epoch* epoch=nullptr;
    Eyes worlds{*this};
    Course course;
    Dive dive; Foot foot; Swarm* swarm=nullptr; Collectors* collectors=nullptr;
    Supergiants* supers=nullptr; Dwarfs* dwarfs=nullptr; Pairs* pairs=nullptr; Sparks sparks;      // stars unlike the Sun, Odd.h: made when the first of them comes
    Neutrons* neutrons=nullptr; bool unseen=true;       // unseen: beams and fields of neutron stars, which no eye would see, are drawn
    Fall fall; Holes holes; bool pits=false; double swirl=0;      // pits: the layer of black holes stands
    Clusters clusters;                          // only while somebody is at one or on the way there
    Nebulae nebulae;                            // the list always, the body of one only while somebody is at it or on the way there
    NebulaeFar mists;                           // all of them in the distant sky
    Galaxies galaxies;                          // only while somebody is beyond ours, or on the way there
    int aside_{}, turn_{}; double behind_{};      // aside()
    Cosmos cosmos;                              // the history of the Universe: while it is on, nothing else is drawn
    Glow glow;                                  // comas and tails of comets, cores and jets of quasars
    Undersea* undersea=nullptr; LeviathanLayer* leviathans=nullptr; DrifterLayer* drifters=nullptr; bool submerged=false;
    Sky stars;
    Belt belt; int ours=-1;                     // ours: our Sun, the only star whose small bodies are known
    Zodiac zodiac; Oort oort; float oortSign[3]{0,0,0};      // the sign: where the name of the Oort cloud stands, shares of the page, and how strong it is
    Whirl whirl; std::unique_ptr<WhirlPass> whirlPass; std::unordered_map<int,std::vector<planet::VortexPlace>> vortices; double whirlBed=0;      // the whirlpool next to the eye, those of each body, the bed there
    double surgeAway=0, surgeHigh=1e9, surgeUp=0;      // metres from the eye to the giant wave that comes, and over its planet; of its water under the eye over the still sea
    double jd=2461397.5, seconds=0, altitude=0, footing=0, over=0, share=0;
    Giant* giant=nullptr;                       // Jupiter, Saturn, Uranus, Neptune: from their overview to their glowing gas
    // The hour somebody chose: the star stands over this place of one body. The orbits, the moons and the craft keep the true time.
    Vec starOver; int starOf=-1;
    /// Towards the star, axes of space.
    /// A place in the rings turns with its planet and has the planet's sky.
    int skyOf(int i) const { return i>=0 && space.bodies[std::size_t(i)].stands && space.bodies[std::size_t(i)].parent>=0 ? space.bodies[std::size_t(i)].parent : i; }
    Vec starward(int body, int sun) const { if (lonely(body)) return {-.054876,-.873437,-.483835};      // the middle of the Galaxy: what light there is comes from there
        return starOf>=0 && skyOf(body)==starOf ? space.axes(body,jd).out(starOver) : normalize(space.from(body,sun,jd)); }
    /// What is left of a star over a body, in the picture that is being made (Eclipse.h); to: from its middle to the eye. An hour somebody chose has no
    /// eclipse: the star is not where it really is.
    struct Eclipsed { double share=1, open=1, red=0; };
    Eclipsed eclipsed(int body, int sun, Vec to) const {
        const Body& b=space.bodies[std::size_t(body)]; if (body==sun || lonely(body) || era.on || (starOf>=0 && skyOf(body)==starOf) || !Space::shines(space.bodies[std::size_t(sun)]) || (b.look!=Body::Globe && b.look!=Body::Rock)) return {};
        const double d=length(to), high=std::max(d-b.radius,2.), seen=std::min(std::sqrt(high*(high+2*b.radius)),b.radius);
        const auto c=eclipse::cover(space,body,sun,d>0 ? to*(std::min(d,b.radius)/d) : to,jd,[this](int k, double r) { return ringOpen(k,{r,0,0}); });
        const double share=eclipse::share(c,seen); return {share,c.open(),c.red()*(1-share)};
    }
    /// The same for another sun: moved over the sky by as much as the first, about the axis the body turns on.
    Vec starwardOther(int body, int other, int sun) const {
        const Vec to=normalize(space.from(body,other,jd)); if (starOf<0 || skyOf(body)!=starOf) return to;
        const Axes ax=space.axes(body,jd); const Vec was=ax.in(normalize(space.from(body,sun,jd))), now=normalize(starOver); Vec v=turned(ax.in(to),{0,1,0},std::atan2(-now.z,now.x)-std::atan2(-was.z,was.x));
        const Vec mid=turned(was,{0,1,0},std::atan2(-now.z,now.x)-std::atan2(-was.z,was.x)), axis=cross(mid,now); const double s=length(axis); if (s>1e-9) v=turned(v,axis*(1/s),std::atan2(s,dot(mid,now)));
        return ax.out(v);
    }
    /// Light on level ground at a place of a body (its axes), of what its first star gives there from straight above: all its suns, less what an eclipse takes.
    double lightAt(int body, Vec dir) const {
        const int first=sunOf(body); const Vec up=space.axes(body,jd).out(dir), to=up*(space.bodies[std::size_t(body)].radius+2); const double own=shinesAs(space.bodies[std::size_t(first)],std::max(length(space.from(body,first,jd)),1.)); double sum=0;
        const auto add=[&](int k, Vec way, double gives) { if (const double high=dot(way,up); high>0) sum+=high*gives*eclipsed(body,k,to).share; };
        add(first,starward(body,first),1);
        if (Suns::many) for (int k=0;k<int(space.bodies.size());++k) if (space.bodies[std::size_t(k)].more && space.root(k)==space.root(body)) add(k,starwardOther(body,k,first),shinesAs(space.bodies[std::size_t(k)],std::max(length(space.from(body,k,jd)),1.))/own);
        return sum;
    }
    /// Several suns over one ground (Suns.h). A system that has them is about to come: shaders and maps of shadows that know of them.
    SunShade shadeMore_[Suns::kMost]{SunShade(renderer,true),SunShade(renderer,true)};
    void suns(int many) {
        if (many=std::min(many,Suns::kMost); many==Suns::many) return;
        const int had=Suns::many; for (int i=many;i<had;++i) { dev->waitIdle(); shade.others[std::size_t(i)]=nullptr; shadeMore_[i].shutdown(*dev); } Suns::many=many; bool good=ground.suns(*dev) && heaven.suns(*dev);
        for (auto* list:{&layers,&asleep}) for (const auto& l:*list) if (!l->suns(*dev)) { good=false; pageFail((std::string(l->name())+": "+std::string(dev->lastError())).c_str()); }
        if (undersea) { linePass_.shutdown(*dev); if (!linePass_.init(*dev,*sea)) { good=false; pageFail(linePass_.error().c_str()); } if (whirlPass) whirlPass->shutdown(*dev); }
        for (int i=had;i<many;++i) { shadeMore_[i].wipe=shade.wipe; shadeMore_[i].turn(i+1); if (shadeMore_[i].init(*dev,lean,0)) shade.others[std::size_t(i)]=&shadeMore_[i]; }
        if (!good) pageFail(("several suns: "+std::string(dev->lastError())).c_str()); dirty=true;
    }
    /// As many suns as the worlds at hand have, asked every frame. Shaders for several cost every world its virtual shadows and a longer way through the air,
    /// so whoever leaves such a system leaves them there: once they stayed for good, and all planets after it were slow.
    void sunsAt(std::initializer_list<int> bodies) {
        int many=0; for (const int k:bodies) if (k>=0 && k<int(space.bodies.size())) { int n=0, shone=0; const int root=space.root(k); for (int i=0;i<int(space.bodies.size());++i) if (const Body& b=space.bodies[std::size_t(i)]; (b.more || b.shone) && space.root(i)==root) { n+=b.more; shone|=b.shone; } if (n) many=std::max(many,n+shone); if (daybreak && daybreak->host()==k) many=std::max(many,1); }      // the fire of a dawn that burns lights the land as one more
        if (many=std::min(many,Suns::kMost); many>=Suns::many) { sunsLeft_=seconds; suns(many); } else if (seconds-sunsLeft_>3) { sunsLeft_=seconds; suns(many); }
    }
    double sunsLeft_=0;      // when several suns were last needed
    /// Light of a star at a distance, against that of the first.
    static double shinesAs(const Body& b, double far) { return std::pow(b.radius/far,2)*std::pow(b.starK/5772,4); }
    /// The brightest light of a night: a giant in the sky of its moon, a second sun far away. While the star is up they stand beside it (Frame::more); once it
    /// is down one of them takes its place, so that everything is lit from where the light comes. led: its light against that of the star. Gives its angular radius.
    int dusk_=0;                                // Finish::Now::dusk
    double led=1, opens=0; bool planetLeads=false;      // opens: how far the eye may open under such a giant
    static constexpr double kFarSun=.16;        // a weak second sun from orbit, against the first
    double nightLight(Frame& f, int body, int lamp, float power, double wide, double altitude, double& sunLeft) {
        const Body& b=space.bodies[std::size_t(body)]; const Vec sun=starward(body,lamp); Frame::More giant; bool shone=false;
        if (const int host=b.parent; host>=0 && space.bodies[std::size_t(host)].look==Body::Giant && space.bodies[std::size_t(space.root(body))].id!="sun") {
            // A ball of Lambert's law as white as Jupiter (.5): full it gives half of what falls on it by the square of its size in the sky.
            const Body& g=space.bodies[std::size_t(host)]; const Vec to=space.from(body,host,jd); const double d=std::max(length(to),g.radius), way=std::acos(clampd(dot(sun,to)/-d,-1,1));
            const double full=.5*std::pow(g.radius/d,2)*(std::sin(way)+(kPi-way)*std::cos(way))/kPi, grey=std::max(.3*g.color[0]+.59*g.color[1]+.11*g.color[2],.01); const float p=power*float(full);
            const auto& s=space.bodies[std::size_t(lamp)].light; const auto hue=[&](int k) { return float(std::lerp(1.,g.color[k]/grey,.6))*s[k]; };
            giant={f.toSceneAxis(space.axes(body,jd).in(to*(1/d))),{p*hue(0),p*hue(1),p*hue(2)},std::asin(clampd(g.radius/d,0,1)),1,host,true}; shone=full>1e-6;
        }
        const bool room=f.moreCount<Suns::many; const double dip=std::sqrt(std::max(2*altitude/b.radius,0.)), mu=f.sun.y+dip;
        if (shone && room) f.more[f.moreCount++]=giant;
        if (shone && giant.way.y>-.02f) opens=8*clampd((.02-mu)/.1,0,1);
        if (altitude>3e4 || mu>-.1) return wide;      // 6 degrees: a dusk of some 3 lux is all it still gives
        const auto lum=[](const float3& c) { return (c.x+c.y+c.z)/3; }; int best=-1; double most=power*1e-6;
        for (int k=0;k<f.moreCount;++k) if (const double l=lum(f.more[k].colour)*f.more[k].power*std::max(f.more[k].way.y+.02f,0.f); lum(f.more[k].colour)<power*.05f && l>most) { most=l; best=k; }
        if (best<0 && !(shone && !room && giant.way.y>-.02f)) return wide;
        Frame::More lead=best<0 ? giant : f.more[best]; const double in=room ? 1 : clampd((-.1-mu)/.06,0,1);
        // The star itself goes: the sheet of the sky is drawn in the first light, and a star a thousand times brighter would lift its last bits into a glow.
        if (best>=0) f.more[best]={f.sun,{0,0,0},wide,0,lamp};
        f.sun=lead.way; f.sunColor=lead.colour*float(lead.power*in); led=lum(f.sunColor)/std::max(power,1e-9f); planetLeads=lead.planet; const double t=clampd((mu-dip+.16)/.21,0,1); sunLeft=t*t*(3-2*t);
        return lead.wide;
    }
    /// The dawn that burns (Daybreak.h): its fire lights the land before it, its ash hides the star over whoever stands in it.
    void burns(Frame& f, int body, double altitude, int lamp) const {
        if (!daybreak || daybreak->host()!=body || !(daybreak->front.tall>0)) return; const auto& w=daybreak->front; const double R=space.bodies[std::size_t(body)].radius;
        const Vec up=normalize(f.eye), sun=space.axes(body,jd).in(starward(body,lamp)); const auto p=w.at(up,sun,R); const double in=p.in+w.lobes(p.s)*p.morning, off=std::fabs(in+.3*w.tall);
        const float own=f.sunColor.x; f.sunColor=f.sunColor*float(1-.93*w.share(up,altitude,sun,R));
        if (f.moreCount>=Suns::many || p.morning<=0 || in>w.deep*.3 || off>6e4) return;
        // Taken as one lamp a third up the wall; its strength is chosen, as the fire is.
        const double high=std::clamp(std::atan2(.45*w.tall-std::min(altitude,.3*w.tall),std::max(off,.4*w.tall)),.07,.6), k=daybreak->fire*5*std::exp(-off/9000)*p.morning*(1-planet::DawnFront::ramp(0,w.deep*.3,in)); const Vec way=p.sunward*std::cos(high)+up*std::sin(high);
        f.more[f.moreCount++]={f.toSceneAxis(way),{own*float(k),own*float(k*.36),own*float(k*.10)},.25,1,lamp,true};
    }
    void sunOver(int body, Vec over) { starOf=skyOf(body); starOver=over; dirty=true; }
    // The searchlight: strength 0..1 and where it points, shares of the picture.
    double lampPower=0, lampX=.5, lampY=.5; double paved_=0; bool low_=false; Beam beam;
    void searchlight(double power, double x, double y) { if (power<=0 && lampPower<=0) return; lampPower=power; lampX=x; lampY=y; dirty=true; }
    // What the page has to know of the light at the camera: the star, the place under the eye, whether a craft is in the shadow of its body.
    bool beside() const { return craftAt(course.body()); }
    int home_=0; Vec eyeOver{0,1,0}; bool shaded=false;
    /// The star that lights a body; of a star, itself.
    int sunOf(int i) const { return std::max(0,space.starOf(hostOf(i))); }
    /// A planet that belongs to no star: nothing lights it but its own heat and the searchlight.
    bool lonely(int i) const { const int h=hostOf(i); return h>=0 && !space.airy(h) && space.bodies[std::size_t(h)].look!=Body::Hole && space.starOf(h)<0 && space.bodies[std::size_t(space.root(h))].look!=Body::Hole; }
    bool ready=false, dirty=true; int breaths=0; double breath=0, breathe=5;       // seconds
    double rested() const { return still; }
    int frames=0, tiles=0; double began_=0; bool tried_=false; std::set<const void*> primed_;      // before the first picture: since when it is waited for, what has made its tables
    double grown_=0, grew_=0;       // the share that is ready, and when it last changed
    bool away=false;                          // the picture is out of the page's window
    bool lean=false;                            // a phone: one layer of a material, no shadows of grains
    struct Sounded { float x=0, y=0, z=0, high=0; std::uint64_t key=0; std::uint32_t at=0; int body=-1; };
    std::vector<Sounded> sounded;      // shoal()
    /// The body a craft belongs to; a body is its own.
    int hostOf(int i) const { const auto* c=craftAt(i); return c ? c->body : i; }
    const std::string& craftName() const { static const std::string none; const auto* c=craftAt(course.body()); return c ? c->id : none; }

    /// Trains and airliners. Their files come through the page as those of the craft do, from beside the viewer.
    void addTraffic(bool phone) {
        auto t=std::make_unique<Traffic>(-1,[](const std::string& name) { return pageFile(("traffic/"+name).c_str()); },
            [](const std::string& name, std::string& out) {
                const std::string path="/craft/traffic/"+name; { std::ifstream in(path,std::ios::binary); if (!in) return false; in.seekg(0,std::ios::end); out.resize(std::size_t(in.tellg())); in.seekg(0); in.read(out.data(),std::streamsize(out.size())); }
                if (name=="models.bin") std::remove(path.c_str());      // read once, 6 MB
                return true;
            },
            [this](int body, Vec dir) { double h=0; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) ? h : NAN; },
            [this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },phone ? TrafficQuality::phone() : TrafficQuality{});
        traffic=t.get(); traffic->clock=[this] { return wall; }; traffic->take=[](const std::string& name) { Traffic::Opened o; int size[3]{}; o.pixels.reset(pageTake(("traffic/"+name).c_str(),size)); o.w=size[0]; o.h=size[1]; o.packed=size[2]; return o; };
        if (!add(std::move(t))) { traffic=nullptr; return; }
        if (cities) cities->onTracks=[this](int z, int x, int y, const std::vector<town::RailLine>& l) { if (traffic) traffic->rails(z,x,y,l); }, traffic->trains.detailed=[this](Vec d) { return cities && cities->detailed(d); };
    }
    /// Searched areas, strips and finds of the place whose card is open.
    Traces* traces=nullptr;
    void addTraces() {
        auto t=std::make_unique<Traces>([this](Vec dir) { double h=0; return earth>=0 && ground.height(earth,dir,space.bodies[std::size_t(earth)].radius,h) ? h : NAN; },
            [this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean ? 512 : 1024);
        traces=t.get(); if (!add(std::move(t))) traces=nullptr;
    }
    int earth=-1;
    void addCraft() {
        auto c=std::make_unique<Craft>(
            [](const std::string& name) { return pageFile(name.c_str()); },
            [](const std::string& name, std::string& out) {
                std::ifstream in("/craft/"+name,std::ios::binary);
                if (!in) return false;
                in.seekg(0,std::ios::end); out.resize(std::size_t(in.tellg())); in.seekg(0); in.read(out.data(),std::streamsize(out.size()));
                return true;
            },
            [this](int body, Vec dir, double) { double h=0; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) || !extra[std::size_t(body)].globe ? h : NAN; },
            [this](int body, double day, Vec v) { return space.axes(body,day).in(v); });
        c->level=[this](int body, Vec dir) { return giant && space.bodies[std::size_t(body)].look==Body::Giant ? giant->level(body,dir) : 0; };
        craft=c.get(); add(std::move(c));
        if (layers.empty() || layers.back().get()!=craft) craft=nullptr;
    }
    /// Craft to mark over the picture: number of the card at its body, shares of the page.
    struct Sign { int body, card; float x, y, strength; int rank; };
    const std::vector<Sign>& marked() const { return signs_; }
    std::vector<Sign> signs_; std::vector<Craft::Mark> marks_;
    bool satellites=true;                       // the page's box: off, only what stands on the ground is marked
    /// Whether a ball of radius R leaves the line between two places free, from its middle. The ball is as low as the lower of the two:
    /// places on the ground lose each other at the horizon, not at the far side.
    static bool faces(Vec eye, Vec at, double R) {
        const Vec v=at-eye; const double t=-dot(eye,v)/std::max(dot(v,v),1e-9);
        return t<=0 || t>=1 || length(eye+v*t)>std::min({length(eye),length(at),R})-std::min(100.,R*.003);
    }
    /// A hill between the eye and a mark: the way there passes under the loaded ground. The last twentieth is the mark's own place.
    bool behindHill(int body, Vec eye, Vec at) const {
        if (altitude>3e4) return false;
        if (ground.folds(body)) { const Axes own=space.axes(body,jd); const Vec v=own.in(at-eye); const double d=length(v); Ground::Hit hit; return ground.cast(body,own.in(eye),v*(1/d),d*.95,hit); }
        const auto& b=space.bodies[std::size_t(body)]; const Axes own=space.axes(body,jd); const Vec v=at-eye; const double d=length(v), end=std::min(d*.95,2e5); double h=0;
        for (double s=std::max(3.0,altitude*.5);s<end;s*=1.35) { const Vec p=own.in(eye+v*(s/d)); const double r=length(p); if (ground.height(body,p*(1/r),b.radius,h) && r<b.radius+h-std::max(.3,s*.002)) return true; }
        return false;
    }
    Vec touched;                                // the nearest ground of a body that hangs over itself, its axes
    double open_=1;                             // what the clouds around the camera leave of the sky: 0 deep in a giant or under the cover of a Venus
    /// Named places of the body the camera is at: x, y in shares of the page, strength, metres from the eye; strength 0: not in sight.
    struct Placed { Vec dir; float x=0, y=0, strength=0, metres=0; };
    std::vector<Placed> spots; int spotsOf=-1;
    void point(const Frame& f, int w, int h) {
        for (auto& s:spots) {
            s.strength=0; if (f.body!=spotsOf || f.pixels<60) continue;
            double up=0; ground.height(f.body,s.dir,f.radius,up); const Vec at=s.dir*(f.radius+up), way=at-f.eye; const double d=planet::length(way), far=planet::length(f.eye);
            const auto v=f.camera.view().transformPoint(f.toScene(at)); if (v.z>=0) continue;
            const double t=std::tan(f.camera.fovY*.5), slant=-planet::dot(way,s.dir)/d;       // over the horizon it goes, and out where one stands at it
            s.x=float(.5+.5*(v.x/(-v.z*t*w/h)+f.camera.lensShift.x)); s.y=float(.5-.5*(v.y/(-v.z*t)+f.camera.lensShift.y)); s.metres=float(d); if (s.x<0 || s.x>1 || s.y<0 || s.y>1) continue;
            s.strength=float(course::smooth(60,140,f.pixels)*course::smooth(.0,.06,slant)*(far>f.radius ? 1 : 0)*course::smooth(300,900,d)); }
    }
    /// Marks and orbits of the craft of the body at hand. Behind it, under the horizon or filling the picture: no mark.
    void signs(const View& look, int body, Vec eye, double unit, int w, int h) {
        using course::smooth;
        signs_.clear(); marks_.clear();
        const double there=(1-look.between)*(1-smooth(.02,.3,look.galaxy));
        if (!craft || there<=.01 || body==aged || submerged || cosmos.on()) return;      // no drawn orbits in the film
        craft->marks(body,jd,marks_);
        const auto& b=space.bodies[std::size_t(body)]; const Axes own=space.axes(body,jd); const bool star=b.look==world::Body::Star;
        const double far=length(eye), focal=h/(2*Course::kLens), aspect=double(w)/h, disc=b.radius/far*focal;
        const double near=there*(star ? 1 : 1-smooth(60,120,far/b.radius)), lines=open_*near*smooth(.02,.2,far/b.radius-1)*(raft.on() ? smooth(1e5,1e6,raft.room(bandOf(raft.body()))) : 1);      // no drawn orbit among the blocks of the rings
        const double under=far-altitude, floor=std::fabs(under-b.radius)<b.radius*.02 ? under : b.radius;       // the ground below, the ball that hides
        const auto* aimed=craftAt(course.body());
        const double hz=dot(eye,look.axes.z), hx=look.lens[0]-dot(eye,look.axes.x)/(hz*Course::kLens*aspect), hy=look.lens[1]-dot(eye,look.axes.y)/(hz*Course::kLens);
        for (const auto& m:marks_) {
            const bool mine=aimed && (aimed->id==*m.id || aimed->id==*m.live);
            if (m.way && !mine && (!satellites || aimed)) continue;       // a chosen one is alone, and is seen whatever the box says
            const Vec at=own.out(m.at), v=at-eye; const double d=length(v), z=-dot(v,look.axes.z);
            if (m.way) stars.way(look,eye,m.way->lowest,m.way->e,own.out(m.way->low),own.out(m.way->along),m.way->anomaly,unit,lines*(m.works ? .34 : .14)*(mine ? smooth(2e3,2e5,d) : 1));
            if (z<=0) continue;
            const double x=dot(v,look.axes.x)/(z*Course::kLens*aspect)+look.lens[0], y=dot(v,look.axes.y)/(z*Course::kLens)+look.lens[1];
            if (std::fabs(x)>1 || std::fabs(y)>1) continue;
            double k=near*(1-smooth(4,12,m.size*.5/d*focal));
            if (!faces(eye,at,floor)) continue;
            if (!m.way && far>b.radius*1.02) k*=smooth(.0,.12,dot(v*-1,at)/(d*length(at)));
            if (d>3e4) k*=open_;
            if (disc<8 && hz>0) k*=smooth(8,20,std::hypot((x-hx)*w/2,(y-hy)*h/2));
            if (k>.01 && !(b.look==Body::Globe && behindHill(body,eye,at))) signs_.push_back({body,m.card,float(x*.5+.5),float(.5-y*.5),float(k),m.works ? 4 : 5});
        }
    }
    void addCards(int body, double gm, bool star, bool airless, const char* cards) { if (craft) craft->add(body,space.bodies[std::size_t(body)].radius,gm,cards,star,airless); }
    void track(int body, const std::string& id, Craft::Track t) { if (craft) craft->track(body,id,std::move(t)); }
    /// To a craft as to a body. False when there is no such craft or nobody knows where it is.
    bool visit(int body, const std::string& id, bool fly) {
        Craft::Place p;
        if (!placed({body,id},jd,p)) return false;
        std::size_t k=0; while (k<visits.size() && (visits[k].body!=body || visits[k].id!=id)) ++k;
        if (k==visits.size()) visits.push_back({body,id});
        go(kCrafts+int(k),{},fly);
        return true;
    }

    /// Clouds, sea, forest, craft: whatever is written to Layer.h. A layer that cannot start is left out.
    bool add(std::unique_ptr<Layer> l) {
        if (l->init(*dev)) { layers.push_back(std::move(l)); return true; }
        pageFail((std::string(l->name())+": "+std::string(dev->lastError())).c_str()); l->shutdown(*dev); return false;
    }

    double tracing=-1; bool corners=true;       // for checks: ms a frame for the light between a craft and its ground, -1: as the machine has it; shade in corners
    /// For checks: a layer by its name, off or on again (then the last one).
    void layer(std::string_view name, bool on) {
        if (name=="dirt") { if (herd) herd->weather.dirt=on; dirty=true; return; }      // what clings to a hide (src/Grime.h)
        if (name=="fur") { shaggy=on; if (herd) herd->shag(on); dirty=true; return; }      // no layer of its own: the locks on grown bodies (Herd.h)
        if (clouds && (name=="cloudlight" || name==clouds->name())) clouds->through(on);       // what is not drawn throws no shade
        auto &from=on ? asleep : layers, &to=on ? layers : asleep;
        for (std::size_t i=0;i<from.size();++i) if (name==from[i]->name()) { to.push_back(std::move(from[i])); from.erase(from.begin()+std::ptrdiff_t(i)); break; }
        dirty=true;
    }
    // ---- the weather where the eye is (Rain.h)
    Stood stood; Mist* mist=nullptr; double misty=-1;       // misty: so much of it whatever the weather, below 0: as the weather has it
    DustWall* haboob=nullptr; bool billows=false;       // it moves, and one sees that
    Rain* rain=nullptr; Vec wishAt; bool wished=false; double groundC=15, skip=0;     // skip: seconds of weather to pass at once, for checks
    /// What the steam and the smoke over lava go by (planet/Fumes.h). The weather and the warmth are those under the eye; another body has its climate alone.
    planet::FumesAir fumesOf(int i) const {
        const auto& x=extra[std::size_t(i)]; planet::FumesAir a; a.pressurePa=x.airy ? x.pressure : 0; a.gravity=x.gravity; a.groundC=x.middleC; a.rainMm=x.rain; const auto kind=climeOf(i).kind; a.water=kind==planet::Clime::Water; a.wind=kind==planet::Clime::None ? 2 : 4;
        if (i==home_ && rain && rain->host()==i) { const auto& w=rain->now; a.groundC=groundC; a.wind=w.wind; a.wet=rain->soaked.wet; if (a.water) { a.fallMmh=w.mmh; a.snow=w.snow; } }
        return a;
    }
    planet::Clime climeOf(int i) const { const auto& x=extra[std::size_t(i)]; const auto& b=space.bodies[std::size_t(i)]; if (!x.airy || b.look!=Body::Globe) return {}; auto c=planet::Clime::of(b.id,x.pressure,x.gravity,x.rain,x.coldC,x.hotC,x.middleC,x.showers ? &*x.showers : nullptr); c.storms=x.cloudy && x.clouds.sand; c.veil=x.veil; return c; }
    /// Is groundC that of the place by the model's own climate?
    bool local(int i) const { return extra[std::size_t(i)].bands.known; }
    /// Another weather over this place, for the one who looks: the clouds come or go with it.
    void wish(int k) {
        const int i=home_; if (!rain || i<0 || climeOf(i).kind==planet::Clime::None) return; const auto w=planet::Wish(std::clamp(k,0,int(planet::Wish::Broken))); dirty=true; rain->wish=w; wished=w!=planet::Wish::Real; wishAt=eyeOver;
        if (haboob && w!=planet::Wish::Dust) haboob->end(); else if (haboob) { const auto c=climeOf(i); const auto& x=extra[std::size_t(i)]; haboob->call(i,x.gravity,c.storms ? std::max(x.clouds.topM,2500.) : planet::DustFront::tallOf(x.gravity),c.storms ? 28 : c.mars ? 24 : 17,c.mars ? kDustMars : kDustSand); }
        overcast(i);
    }
    void overcast(int i) const {
        static constexpr double sky[][3]={{0,0,0},{-.6,.3,.25},{1.05,.17,.5},{1.3,.5,.45},{1.75,.95,.35},{-.35,.1,.25},{-.6,.2,.2},{0,0,0},{1.55,.92,.35},{-.12,.36,1.0}}; const auto& q=sky[int(rain->wish)];
        if (clouds) { const bool gyre=rain->wish==planet::Wish::Hurricane; clouds->wish(i,wishAt,q[0],q[1],q[2],wished && !gyre); clouds->whirl(i,wishAt,2.2e4*space.bodies[std::size_t(i)].radius/6.371e6,gyre); }
    }
    /// No clouds over a place and so many metres round it, at any age and seen from any height: a film comes down there. metres 0: the sky as it is.
    void fair(int body, Vec dir, double metres) { if (clouds && body>=0) { clouds->wish(body,dir,-.6,.3,.25,metres>0,metres>0 ? metres : 1.9e5); dirty=true; } }
    /// True while something falls, blows or dries.
    bool rains(int near, Vec dir, double far, double dt) {
        if (!rain) return false; const auto& x=extra[std::size_t(near)]; const auto& b=space.bodies[std::size_t(near)];
        const bool front=haboob && haboob->on(near);        // a storm of dust stays where it is, whoever leaves it
        if (front && rain->host()==near && rain->wish==planet::Wish::Real) { wished=true; rain->wish=planet::Wish::Dust; wishAt=haboob->front.at; }
        if (wished && (near!=rain->host() || !front && length(dir-wishAt)*b.radius>(rain->wish==planet::Wish::Hurricane ? 1.5e6 : 1.6e5))) { if (clouds) { clouds->wish(rain->host(),wishAt,0,0,0,false); clouds->whirl(rain->host(),wishAt,0,false); } wished=false; rain->wish=planet::Wish::Real; }
        const auto c=climeOf(near); Rain::Place p; p.body=near; p.dir=dir; p.ground=altitude; p.high=far-b.radius; p.radius=b.radius;
        p.out=submerged || housed() || aged>=0 || (era.on && !era.today) || altitude>6e4; Years::Orbit o; const auto y=yearOf(near,o); if (y.kind!=planet::YearOf::None) p.ls=seasonOf(near,o);
        const double t=years.warmth(near,dir,p.high-altitude); groundC=std::isfinite(t) ? t : x.bands.known ? x.bands.at(dir,p.high-altitude,o.ls) : std::lerp(x.hotC,x.coldC,std::pow(std::fabs(dir.y),2.6))-6.5e-3*std::max(p.high-altitude,0.);
        if (x.bands.known) groundC+=x.bands.hour(dir,space.axes(near,jd).in(starward(near,sunOf(near))),rain->now.cover,x.sea && p.high-altitude<=0);      // snow lies by the mean of these weeks, what falls and the thermometer go by the hour
        p.groundC=groundC; if (c.kind==planet::Clime::Methane) groundC=p.groundC=-179;
        if (c.kind==planet::Clime::Water && altitude<2e4) { const Vec s=space.axes(near,jd).in(starward(near,sunOf(near))); p.fogged=planet::WeatherRules::fog(c,dir,jd,dot(s,dir),std::remainder(planet::longitude(s)-planet::longitude(dir),360.)>0,rain->now.cover,groundC); }
        const bool nears=haboob && haboob->step(dt,near,altitude); if (front) haboob->place(dir,altitude,space.axes(near,jd).in(starward(near,sunOf(near))),p.front,p.within,p.lit,p.wall);
        for (;skip>0;skip-=.1) { rain->known(); if (haboob) haboob->step(.1,near,altitude); rain->step(p,c,.1); }
        // Between slopes the fog gathers in banks and rags: at dawn, under a low sky after rain, or when somebody wants it.
        if (mist) {
            using W=planet::WeatherRules; const double bog=mist->host()==near ? mist->bog() : 0, slopes=mist->host()==near ? std::max(W::ramp(40,160,mist->relief()),bog) : 0, wet=c.kind==planet::Clime::Water ? W::ramp(500,1300,c.rainMm)*W::ramp(-12,0,groundC) : 0;
            rain->gathered=slopes; mist->want=p.out ? 0 : misty>=0 ? misty : wished ? (rain->wish==planet::Wish::Fog ? slopes : rain->wish==planet::Wish::Cloudy || rain->wish==planet::Wish::Broken || rain->wish==planet::Wish::Fall ? .55*slopes : 0) : slopes*wet*std::max(std::min(p.fogged*2,1.),.45*W::ramp(.4,.8,rain->now.cover));
            // Over a bog it lies while the star is low, and thin rags stay for the day.
            if (bog>0 && misty<0 && !p.out && (!wished || rain->wish==planet::Wish::Fall)) { const double up=dot(space.axes(near,jd).in(starward(near,sunOf(near))),dir); mist->want=std::max(mist->want,bog*W::ramp(-6,4,groundC)*(.16+.44*W::ramp(.34,.10,up))); }
        }
        billows=nears; const bool on=rain->step(p,c,dt); if (grass) grass->breeze=std::clamp(rain->now.wind/4,.25,3.); if (herd) { herd->breeze=std::clamp(rain->now.wind/4,.25,3.); herd->weather.wet=rain->soaked.wet; } if (fauna) fauna->rules.wind=fauna->body()==near ? rain->now.wind : -1; return on;
    }
    /// How many times faster than in truth the clouds of a body move; 0: none.
    double cloudPace(int body) const { return clouds && aged<0 ? clouds->pace(body) : 0; }
    bool lately=true;          // nobody has seen a picture yet
    const char* pages(int on) {
        if (on>=0) { shade.use=on>0; dirty=true; }
        static char s[320]; const auto* q=shade.stats(); if (!q) return "{}";
        std::snprintf(s,sizeof s,"{\"wanted\":%zu,\"there\":%zu,\"missing\":%zu,\"drawn\":%zu,\"calls\":%zu,\"moving\":%zu,\"coarser\":%.2f,\"mb\":%.0f,\"tell\":%.2f,\"draw\":%.2f,\"tiles\":%zu,\"changed\":%zu}",q->requests,q->resident,q->missing,q->drawn,q->regions+q->movingRegions,q->movingPages,double(q->coarser)+shade.blunt(),double(q->bytes)/1048576,tellMs_,keepMs_,throwers.size(),told.changed.size()); return s;
    }
    /// Long shaders of the layers that have yet to draw for the first time (Layer::heavy).
    struct Part { Layer* layer; std::size_t k; std::uint32_t id; }; std::vector<Part> parts_; std::set<std::uint32_t> played_, undressed_; gfx::BufferHandle nothing_[2]; double last_=-10; std::uint64_t played_at_=0;
    bool untried(int body) {
        parts_.clear(); std::vector<gfx::PipelineHandle> list;
        for (const auto& l:layers) {
            if ((l->host()>=0 && l->host()!=body) || !shows(*l,body) || (l.get()==grass && !extra[std::size_t(body)].wood)) continue;
            if (l.get()==cities && seconds-moved_<6) continue;        // a second and a half each: only for one who does nothing but look
            list.clear(); l->heavy(list); for (std::size_t k=0;k<list.size();++k) if (list[k].valid() && !played_.count(list[k].id) && !undressed_.count(list[k].id)) parts_.push_back({l.get(),k,list[k].id});
        }
        return !parts_.empty();
    }
    /// In the opaque pass: one corner of nothing with each of them. The page leaves out what is not built yet and builds it, all side by side; the first that has really
    /// drawn is the only one of its picture, and the next waits until the card has done it, or their stops would add up to one of many seconds.
    void rehearsal(gfx::Device& d, const Frame& f) {
        if (parts_.empty() || seconds-last_<.4 || (played_at_ && d.gpuCompletedFence()<played_at_)) return; static const std::array<std::uint8_t,8192> none{};
        if (!nothing_[0].valid()) { gfx::BufferDesc b; b.size=256; b.data=none.data(); b.label="rehearsal"; b.type=gfx::BufferType::Vertex; nothing_[0]=d.createBuffer(b); b.type=gfx::BufferType::Index; nothing_[1]=d.createBuffer(b); }
        for (const auto& p:parts_) {
            for (int i=0;i<5;++i) d.setUniforms(i,none.data(),none.size());
            if (!p.layer->dress(d,f,p.k)) { undressed_.insert(p.id); continue; }
            const int left=pageLeft(); d.setVertexBuffer(nothing_[0]); d.setIndexBuffer(nothing_[1]); d.drawIndexed(3);
            if (pageLeft()==left) { played_.insert(p.id); last_=seconds; played_at_=d.gpuSubmissionFence(); break; }
        }
        parts_.clear(); bindSun(renderer);
    }
    int blunt_=0; double moved_=-100, stood_=0, tuning_=0; int tuned_=-1;      // pageBlunt(); when the eye last moved
    /// Share of the light of a star that its works let by, towards an eye that sees it in the direction `to`.
    double letsBy(int body, const Vec& to) const { return collectors && collectors->has(body) ? collectors->open(body,space.axes(body,jd).in(normalize(to))) : 1; }
    void infrared(bool on) { heat_=on; if (collectors) collectors->heat=on; dirty=true; } bool heat_=false; int litBack_=-1;
    double gather(int body, const aiverse::genesis::starwork::Design& design, double cover, double seed) {
        namespace ss=aiverse::genesis::starswarm; if (body<0 || std::size_t(body)>=space.bodies.size() || space.bodies[std::size_t(body)].look!=Body::Star) return 0;
        if (!collectors) { if (cover<=0) return 0; auto q=std::make_unique<Collectors>(); q->lean=lean; q->heat=heat_; if (collectors=q.get(); !add(std::move(q))) { collectors=nullptr; return 0; } }
        const Body& b=space.bodies[std::size_t(body)]; collectors->set(body,ss::sunOf(b.starK,b.radius/ss::kSunR,b.starG*b.radius*b.radius/ss::kSunGM),design,cover,std::uint64_t(std::max(seed,0.))); dirty=true; return collectors->reach(body)/ss::kAu;
    }
    void instant(bool on) { atOnce=on; if (clouds) clouds->instant(on); if (eruptions) eruptions->instant(on); if (fumes) fumes->instant(on); if (mist) mist->instant(on); if (haboob) haboob->instant(on); if (daybreak) daybreak->instant(on); if (sea) sea->instant(on); if (drifters) drifters->instant(on); if (giant) giant->instant(on); if (star) star->instant(on); if (neutrons) neutrons->instant(on); if (supers) supers->instant(on); if (dwarfs) dwarfs->instant(on); if (pairs) pairs->instant(on); if (undersea) undersea->instant(on); if (vents) vents->instant(on); if (plumes) plumes->instant(on); if (fountains) fountains->instant(on); if (smokes) smokes->instant(on); if (bergs) bergs->instant(on); if (forest) forest->instant(on); }
    void load(const std::string& text) {
        // The Solar System first; systems of other stars are added when somebody goes there, each with parents of its own.
        const Json j=Json::parse(text); const int first=int(space.bodies.size());
        if (!first) space.epoch=j["epoch"].toDouble(2451545);
        const auto vec=[](const Json& v) { return Vec{v[std::size_t(0)].toDouble(),v[std::size_t(1)].toDouble(),v[std::size_t(2)].toDouble()}; };
        // A moon of a giant beside whose star there is one more: the giant's own light needs a place among them too.
        { int many=0, shone=0; for (const auto& q:j["bodies"].items()) { many+=q["more"].boolean(); shone|=q["shone"].boolean(); } if (many) { suns(std::max(many+shone,Suns::many)); sunsLeft_=seconds+20; } }      // somebody is about to go there
        for (const auto& q:j["bodies"].items()) {
            Body b; b.id=q["id"].str(); b.parent=int(q["parent"].toDouble(-1)); if (b.parent>=0) b.parent+=first;
            if (q.has("host")) b.parent=int(q["host"].toDouble());      // host: a body that is there already
            b.radius=q["radius"].toDouble(1); b.flat=q["flat"].toDouble();
            const auto look=q["look"].str();
            b.look=look=="star" ? Body::Star : look=="giant" ? Body::Giant : look=="globe" ? Body::Globe : look=="rock" ? Body::Rock : look=="hole" ? Body::Hole : look=="neutron" ? Body::Neutron : look=="place" ? Body::Place : look=="station" ? Body::Station : look=="ship" ? Body::Ship : Body::Point;
            b.a=q["a"].toDouble(); b.e=q["e"].toDouble(); b.m0=q["m"].toDouble(); b.n=q["n"].toDouble(); b.p=vec(q["p"]); b.q=vec(q["q"]);
            for (int i=0;i<4;++i) b.pole[i]=q["pole"][std::size_t(i)].toDouble(); b.faces=q["faces"].boolean();
            if (q.has("color")) { const auto c=vec(q["color"]); b.color[0]=float(c.x); b.color[1]=float(c.y); b.color[2]=float(c.z); }
            if (q.has("rings")) for (int i=0;i<2;++i) b.rings[i]=q["rings"][std::size_t(i)].toDouble();
            if (b.id=="earth" && cities) cities->body(int(space.bodies.size()));
            if (b.id=="earth" && landmarks) landmarks->body(int(space.bodies.size()));
            if (b.id=="earth") { earth=int(space.bodies.size()); if (fountains) fountains->body(earth); if (smokes) smokes->body(earth); if (eruptions) eruptions->earth(earth); if (traffic) traffic->body(earth); if (traces) traces->body(earth); if (fallen) fallen->body(earth); if (stoneworks) stoneworks->body(earth); }
            if (q.has("at")) b.at=vec(q["at"]); if (b.look==Body::Star) b.crowd=q["crowd"].toDouble();      // of a hole it is a number of Holes.h
            if (q.has("light")) { const auto c=vec(q["light"]); b.light[0]=float(c.x); b.light[1]=float(c.y); b.light[2]=float(c.z); }
            b.paired=q["paired"].boolean(); b.round=q["round"].boolean(); b.more=q["more"].boolean(); b.shone=q["shone"].boolean(); b.lit=q["lit"].boolean(); b.starK=q["kelvin"].toDouble(5772); b.starG=q["gravity"].toDouble(274);
            if (q.has("stand")) { b.stands=true; b.stand=vec(q["stand"]); }
            if (giant && b.look==Body::Giant && q.has("detail")) {
                GiantLook l; l.radius=b.radius; l.flat=b.flat; l.gain=q["mapGain"].toDouble(1.2); l.air=q["rim"].toDouble(.001); l.inner=b.rings[0]/b.radius; l.outer=b.rings[1]/b.radius; l.ringGain=q["ringGain"].toDouble(1); if (l.ringGain<=0) l.inner=l.outer=0;      // too thin to be seen against the planet or to shade it
               
                l.read(q); const double au=b.a/149597870700., light=q["sunlight"].toDouble(1/(au*au));       // against the Earth's; another star gives its own
                if (q.has("giant")) giant->add(int(space.bodies.size()),b.id,l,light,q["giant"]); else giant->add(int(space.bodies.size()),b.id,l,light);
            }
            b.fit=q["fit"].toDouble();
            if (b.look==Body::Neutron || b.look==Body::Hole) dark(int(space.bodies.size()),b,q);
            if (q.has("odd")) odd(b,q["odd"],first);
            if (q.has("coma")) { const auto& c=q["coma"]; glow.comet(int(space.bodies.size()),{c["dust"].toDouble(),c["gas"].toDouble(),c["tailKm"].toDouble()*1000}); }
            if (q.has("quasar")) { const auto& c=q["quasar"]; QuasarLook l; l.watts=q["watts"].toDouble(); if (c.has("jet")) { const auto& t=c["jet"]; l.jetTurn=t["turn"].toDouble(); l.jetTilt=t["tilt"].toDouble(8); l.jetFrom=t["fromKpc"].toDouble(); l.jetTo=t["toKpc"].toDouble(); for (const auto& k:t["knotsKpc"].items()) l.knots.push_back(k.toDouble()); } glow.quasar(int(space.bodies.size()),l); }
            space.bodies.push_back(b);
            Extra e; e.id=b.id; e.coldC=q["coldC"].toDouble(-19); e.middleC=q["middleC"].toDouble(15); e.hotC=q["hotC"].toDouble(36); e.rain=q["rain"].toDouble(); e.locked=q["locked"].boolean();
            if (q.has("bands") && b.id!="earth") { std::vector<double> n; for (const auto& v:q["bands"].items()) n.push_back(v.toDouble()); e.bands=planet::Bands::of(n); }
            e.globe=b.look==Body::Globe || b.look==Body::Rock; e.uneven=b.look==Body::Rock ? 2.2 : b.look==Body::Star ? 1.5 : 1.03; e.sea=q["sea"].boolean(); e.knee=q["shallow"].toDouble(); if (e.knee>0) ground.shoal=int(space.bodies.size())-1; e.veil=q["veil"].toDouble(1); e.mat=q["mat"].boolean(); e.melt=q["melt"].boolean(); e.meltSea=float(q["meltSea"].toDouble(2)); e.glows=float(q["glow"].toDouble(0)); e.cinema=q["cinema"].boolean(); e.pictured=q["photo"].boolean(); e.mapped=q["mapped"].boolean(); e.skin.gain=float(q["gain"].toDouble(1));
            if (plumes) { plumes->add(int(space.bodies.size())-1,b.id); if (plumes->has(int(space.bodies.size())-1)) e.uneven=Plumes::reach(b.id); }     // they stand out far beyond the ball
            if (q.has("air")) air(e,q["air"]);
            e.dim=q["dim"].toDouble(1e-3);
            if (q.has("surge")) {      // the only planets with such waves are those of films: nothing of it is made before one of them is there
                if (!surge) { auto l=std::make_unique<Surge>([this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean); if (surge=l.get(); !add(std::move(l))) surge=nullptr; }
                const auto& c=q["surge"]; SurgeSpec w; w.height=c["heightM"].toDouble(w.height); w.hours=c["hours"].toDouble(w.hours); w.ridges=int(c["ridges"].toDouble(w.ridges)); if (surge) { surge->set(int(space.bodies.size())-1,b.radius,w); if (clouds) clouds->waves(*dev,int(space.bodies.size())-1,[this](Vec eye) { return surge->lift(eye,jd); }); }
            }
            if (q.has("vortex")) { const auto& c=q["vortex"]; planet::VortexPlace p; p.id="vortex"; p.lat=c["lat"].toDouble(); p.lon=c["lon"].toDouble(); p.core=c["coreM"].toDouble(p.core); p.speed=c["speedMS"].toDouble(p.speed); p.sense=c["sense"].toDouble(1)<0 ? -1 : 1; p.heading=c["heading"].toDouble(); vortices[int(space.bodies.size())-1]={p}; }
            if (q.has("ridger")) {      // a giant that swims in the sand (RidgerLayer.h); its buffers and shaders come with somebody who is near it
                if (!ridger) { auto l=std::make_unique<RidgerLayer>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean); if (ridger=l.get(); !add(std::move(l))) ridger=nullptr; }
                std::vector<std::array<double,2>> places; for (const auto& p:q["ridger"]["places"].items()) places.push_back({p[std::size_t(0)].toDouble(),p[std::size_t(1)].toDouble()});
                float sand[3]={.54f,.375f,.205f}; if (q.has("sand")) { const auto s=vec(q["sand"]); sand[0]=float(s.x); sand[1]=float(s.y); sand[2]=float(s.z); } if (ridger) ridger->set(int(space.bodies.size())-1,b.radius,std::move(places),sand);
            }
            if (q.has("sandworm")) {      // a giant that swims in the sand (SandWormLayer.h); its buffers and shaders come with somebody who is near it
                if (!sandworm) { auto l=std::make_unique<SandWormLayer>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean); if (sandworm=l.get(); !add(std::move(l))) sandworm=nullptr; }
                std::vector<std::array<double,2>> places; for (const auto& p:q["sandworm"]["places"].items()) places.push_back({p[std::size_t(0)].toDouble(),p[std::size_t(1)].toDouble()});
                float sand[3]={.54f,.375f,.205f}; if (q.has("sand")) { const auto s=vec(q["sand"]); sand[0]=float(s.x); sand[1]=float(s.y); sand[2]=float(s.z); } if (sandworm) sandworm->set(int(space.bodies.size())-1,b.radius,std::move(places),sand);
            }
            if (q.has("cistern")) { const auto& c=q["cistern"]; std::erase_if(gates_,[&](const Mouth& m) { return m.id==b.id; }); gates_.push_back({b.id,c[std::size_t(0)].toDouble(),c[std::size_t(1)].toDouble(),c[std::size_t(2)].toDouble()*kPi/180}); }      // a settlement in the rock (Cistern.h): the yard before its door, and which way it goes in
            // Places under the ground of an own planet (Grotto.h): [{kind, lat, lon, turn: degrees, seed, pull: in that of the Earth, life, rock, soil, leaf: linear}].
            if (std::erase_if(dens_,[&](const Den& d) { return d.at.id==b.id; }) || q.has("grottos")) {
                std::vector<PorchSpec> mouths; if (q.has("grottos")) for (const auto& c:q["grottos"].items()) {
                    Den d; d.at={b.id,c["lat"].toDouble(),c["lon"].toDouble(),c["turn"].toDouble()*kPi/180}; d.spec={std::clamp(int(c["kind"].toDouble()),0,int(grotto::kKinds)-1),std::uint32_t(c["seed"].toDouble(1)),float(c["pull"].toDouble(1)),c["life"].boolean()}; d.spec=grotto::Spec::of(d.spec.seed,d.spec.code());
                    const auto tone=[&](const char* k, float* o) { if (!c.has(k)) return; const auto v=vec(c[k]); o[0]=float(v.x); o[1]=float(v.y); o[2]=float(v.z); }; tone("rock",d.look.rock); tone("soil",d.look.soil); tone("leaf",d.look.leaf); d.look.lights(d.spec.seed,d.spec.kind); d.look.leafy(d.spec.life);
                    if (!grotto::wet(d.spec.kind)) { PorchSpec w{d.at.lat,d.at.lon,d.at.heading,d.spec.seed,d.spec.kind==grotto::Ice}; std::copy_n(d.look.rock,3,w.rock); std::copy_n(d.look.soil,3,w.soil); mouths.push_back(w); } dens_.push_back(std::move(d)); }
                if (!porches && !mouths.empty()) { auto l=std::make_unique<GrottoPorch>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; }); if (porches=l.get(); !add(std::move(l))) porches=nullptr; }
                if (porches) porches->set(int(space.bodies.size())-1,b.id,b.radius,mouths);
            }
            if (q.has("halls")) { const auto& c=q["halls"]; std::erase_if(mouths_,[&](const Mouth& m) { return m.id==b.id; }); mouths_.push_back({b.id,c[std::size_t(0)].toDouble(),c[std::size_t(1)].toDouble(),c[std::size_t(2)].toDouble()*kPi/180}); }      // halls under the ice (Hoar.h): the mouth, and which way it goes in
            if (q.has("skytown") && giant) {      // a city that hangs in the air of a giant (Skytown.h)
                if (!skytown) { auto l=std::make_unique<Skytown>([this](int i, Vec d) { return giant->level(i,d); }); if (skytown=l.get(); !add(std::move(l))) skytown=nullptr; }
                const auto& c=q["skytown"]; SkytownSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.turn=c["turn"].toDouble(); w.height=c["heightM"].toDouble(); if (skytown) skytown->set(int(space.bodies.size())-1,b.radius,w);
            }
            if (q["tides"].boolean()) {      // an ocean that lives (OrtheaLayer.h): the whole planet is drawn by it
                if (!tides) { auto l=std::make_unique<OrtheaBall>(lean); if (tides=l.get(); !add(std::move(l))) tides=nullptr; }
                if (tides) { tides->set(int(space.bodies.size())-1); e.airy=e.sea=e.globe=false; }      // no maps and no ground under it
            }
            if (q.has("camp") || q.has("station")) {      // people live there, in one place (Camp.h); a station stands on snow and no life spreads from it
                if (!camp) { auto l=std::make_unique<Camp>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; }); if (camp=l.get(); !add(std::move(l))) camp=nullptr; }
                const bool snow=q.has("station"); const auto& c=q[snow ? "station" : "camp"]; CampSpec w; w.polar=snow; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.turn=c["turn"].toDouble(); w.smelter=c.has("yard"); w.glow=w.smelter ? 3.f : 0.f; if (q.has("soil")) { const auto s=vec(q["soil"]); w.soil[0]=float(s.x); w.soil[1]=float(s.y); w.soil[2]=float(s.z); } if (camp) camp->set(int(space.bodies.size())-1,b.radius,w);
            }
            if (q.has("basin")) {      // our town in a bowl among rocks (ShellTown.h, planet/Basin.h): [latitude, longitude, turn, seed]
                if (!settlement) { auto l=std::make_unique<Settlement>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean,true); if (settlement=l.get(); !add(std::move(l))) settlement=nullptr; }
                const auto& c=q["basin"]; SettlementSpec w; w.bowl=true; w.lat=c[std::size_t(0)].toDouble(); w.lon=c[std::size_t(1)].toDouble(); w.turn=c[std::size_t(2)].toDouble(); w.soil[0]=.41f; w.soil[1]=.268f; w.soil[2]=.147f; if (settlement) settlement->set(int(space.bodies.size())-1,b.radius,w);
            }
            if (q.has("sites")) {      // a farm in the ground, a machine, a town (Settlement.h)
                if (!settlement) { auto l=std::make_unique<Settlement>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean,true); if (settlement=l.get(); !add(std::move(l))) settlement=nullptr; }
                const auto& c=q["sites"]; SettlementSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); if (settlement) { const int at=int(space.bodies.size())-1; settlement->set(at,b.radius,w); const auto [up,nose]=settlement->facing(); clinkers.add({at,up,nose,cross(up,nose),b.radius},hamlet::crawlerCrew()); }
            }
            if (q.has("pillar")) {      // the hand of a sundial for several suns (Pillar.h)
                if (!pillar) { auto l=std::make_unique<Pillar>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; }); if (pillar=l.get(); !add(std::move(l))) pillar=nullptr; }
                const auto& c=q["pillar"]; PillarSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.tall=c["tallM"].toDouble(w.tall); if (q.has("soil")) { const auto s=vec(q["soil"]); w.soil[0]=float(s.x); w.soil[1]=float(s.y); w.soil[2]=float(s.z); } if (pillar) pillar->set(int(space.bodies.size())-1,b.radius,w);
            }
            if (q.has("dawn")) {        // its dawn comes as a wall of ash and fire (Daybreak.h)
                if (!daybreak) { auto l=std::make_unique<Daybreak>(Daybreak::Hooks{[this](int i) { return i>=0 && extra[std::size_t(i)].airy ? extra[std::size_t(i)].sheets.get() : nullptr; },[this](int i, Vec dir, double& h) { return ground.height(i,dir,space.bodies[std::size_t(i)].radius,h); }},lean ? DawnQuality::phone() : DawnQuality{}); l->instant(atOnce); if (daybreak=l.get(); !add(std::move(l))) daybreak=nullptr; }
                if (daybreak) daybreak->set(int(space.bodies.size())-1,q["dawn"]["tallM"].toDouble(3200));
            }
            if (q.has("refuge")) {      // where one hides from it (Refuge.h)
                if (!refuge) { auto l=std::make_unique<Refuge>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },
                    [this](int i, Vec d) { const Vec sun=space.axes(i,jd).in(starward(i,sunOf(i))); return Refuge::Hour{daybreak ? daybreak->front.wait(d,sun,space.bodies[std::size_t(i)].radius,extra[std::size_t(i)].day*3600) : 1e9,planet::dot(d,sun)}; }); if (refuge=l.get(); !add(std::move(l))) refuge=nullptr; }
                const auto& c=q["refuge"]; RefugeSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.turn=c["turn"].toDouble(w.turn); if (q.has("soil")) { const auto t=vec(q["soil"]); w.soil[0]=float(t.x); w.soil[1]=float(t.y); w.soil[2]=float(t.z); }
                if (refuge) refuge->set(int(space.bodies.size())-1,b.radius,q["day"].toDouble(24)*3600,w);
            }
            if (q.has("spaceport")) padSpec_[int(space.bodies.size())-1]=q["spaceport"];      // rockets leave it (Spaceport.h); built when all of its system is here
            if (q.has("spires")) {      // hollow towers of earth and the flock that lives in them (Spires.h)
                if (!spires) { auto l=std::make_unique<Spires>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },[this](int i, Vec d) { return lightAt(i,d); },lean); if (spires=l.get(); !add(std::move(l))) spires=nullptr; }
                const auto& c=q["spires"]; SpireSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.seed=std::uint32_t(c["seed"].toDouble(1)); w.flock=int(c["flock"].toDouble(w.flock)); const auto tone=[&](const char* k, float* o) { if (!q.has(k)) return; const auto s=vec(q[k]); o[0]=float(s.x); o[1]=float(s.y); o[2]=float(s.z); }; tone("soil",w.soil); tone("sand",w.sand);
                if (spires) spires->set(int(space.bodies.size())-1,b.radius,w);
            }
            if (q.has("isles")) {      // rocks that float over a valley (Isles.h)
                if (!isles) { auto l=std::make_unique<Isles>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, std::vector<planet::Grove> g) { if (forest) forest->guests(i,std::move(g)); },lean); if (isles=l.get(); !add(std::move(l))) isles=nullptr; }
                const auto& c=q["isles"]; const int own=int(space.bodies.size())-1; planet::IslePlace w{c["lat"].toDouble(),c["lon"].toDouble(),c["along"].toDouble(),c["floor"].toDouble(),std::uint32_t(c["seed"].toDouble(1)),c["wide"].toDouble()}; float soil[3]{.29f,.21f,.13f}, rock[3]{.20f,.19f,.17f}; if (q.has("soil")) { const auto s=vec(q["soil"]); soil[0]=float(s.x); soil[1]=float(s.y); soil[2]=float(s.z); } if (c.has("rock")) { const auto s=vec(c["rock"]); rock[0]=float(s.x); rock[1]=float(s.y); rock[2]=float(s.z); }
                if (isles) { isles->set(own,b.radius,w,soil,rock); isles->kinds=[this,own]() -> const planet::Wood* { const auto& t=extra[std::size_t(own)].wood; return forest && t && forest->grows(own) ? &t->wood : nullptr; }; }
            }
#ifndef GENESIS_NO_STATION
            if (b.look==Body::Station) {      // nothing of it is made before there is one
                if (!station) { auto l=std::make_unique<Station>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean); if (station=l.get(); !add(std::move(l))) station=nullptr; }
                StationSpec w; w.radius=b.radius; for (int i=0,k=0;i<deck::kLevels;++i) if (const auto& g=deck::kGates[i]; g.wide>0) w.bays[k++]={g.lon,g.high,g.wide,g.lat}; if (station) station->set(int(space.bodies.size())-1,w);
            }
            if (b.look==Body::Ship) {      // its form comes from a file, which the page asks for with it
                if (!destroyer) { auto l=std::make_unique<Destroyer>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean); if (destroyer=l.get(); !add(std::move(l))) destroyer=nullptr; }
                if (destroyer) destroyer->set(int(space.bodies.size())-1);
            }
#endif
            if (q.has("soil")) { const auto c=vec(q["soil"]); e.soil=float3{float(c.x),float(c.y),float(c.z)}; }
            e.gravity=e.g=q["gravity"].toDouble(9.81); e.pressure=q["pressure"].toDouble(101325); e.day=q["day"].toDouble(24); if (q.has("flux")) e.wind=seaWind(q["flux"].toDouble(1),e.pressure,e.middleC);
            if (q.has("canopy")) {
                const auto& c=q["canopy"]; auto& p=e.wood.emplace(); bool under=false;
                const auto stem=c["stem"].str(), flora=c["flora"].str();
                p.wood=planet::Wood::of(c["heightM"].toDouble(20),c["crownM"].toDouble(8),c["habit"].str(),c["leaf"].str(),b.id=="earth",c["agoMa"].toDouble(0),{e.gravity/9.80665,e.middleC,e.rain,e.pressure,stem,flora}); if (b.id!="earth" && !c.has("agoMa")) p.green=-.3f; e.bygone=c.has("agoMa"); if (c.has("vale")) planet::Vale::dress(p.wood,c["vale"][0].toDouble(0),c["vale"][1].toDouble(0));
                // Plants of its own, grown on the spot: the same list as in the workers, for the same numbers.
                if (const auto numbers=c["own"].str();!numbers.empty()) { const planet::Json j(numbers); under=planet::beneath(j); planet::settle(p.wood,j,c["name"].str()); }
                for (std::size_t i=0;i<3;++i) { p.leaf[i]=float(c["leafColor"][i].toDouble(p.leaf[i])); p.bark[i]=float(c["stemColor"][i].toDouble(p.bark[i])); if (p.wood.own && !under) p.leaf[i]=p.wood.leaf[i]; }
            }
            // What falls from its air, worked out from what it is made of; null: nothing does (planet/Showers.h).
            if (q.has("precipitation")) {
                const auto& c=q["precipitation"]; planet::Showers s; s.of=planet::Showers::named(c["of"].str()); s.baseM=c["baseM"].toDouble(); s.topM=c["topM"].toDouble(); s.endM=c["endM"].toDouble(); s.dropMm=c["dropMm"].toDouble(2); s.frozen=c["frozen"].boolean(); s.seeM=1000*c["seeKm"].toDouble(1);
                if (c.has("color")) for (std::size_t i=0;i<3;++i) s.color[i]=float(c["color"][i].toDouble(1)); e.showers=s;
            }
            if (q.has("clouds")) { const auto& c=q["clouds"]; e.clouds.radius=b.radius; e.clouds.baseM=c["baseM"].toDouble(1000); e.clouds.topM=c["topM"].toDouble(11000); e.clouds.windMS=c["windMS"].toDouble(10); e.clouds.cells=int(c["cells"].toDouble(3)); e.clouds.sand=c["sand"].boolean(); e.clouds.air=e.model; e.cloudy=true; }
            extra.push_back(std::move(e));
        }
        for (std::size_t i=std::size_t(first);i<space.bodies.size();++i) {
            const Body& b=space.bodies[i]; if (b.look!=Body::Star || b.own || (first && !star)) continue;
            if (!star) {
                auto q=std::make_unique<StarBody>(lean ? StarQuality::phone() : StarQuality{});
                if (star=q.get(); !add(std::move(q))) { star=nullptr; break; }
            }
            star->add(int(i),specOf(b));
            if (b.parent>=0 && space.bodies[std::size_t(b.parent)].look==Body::Star) spark();      // a star round a star
        }
        // Pairs need the numbers of both stars.
        for (const auto& [i,q]:feeds_) if (pairs) { const Body& b=space.bodies[std::size_t(i)]; const Body& from=space.bodies[std::size_t(b.mate)]; pairs->add(i,Odd::pair(b,from,q)); pairs->period(i,2*kPi/std::max(std::max(from.n,b.n),1e-12)*86400); }
        feeds_.clear();
        if (clusters.ready()) clusters.hosts(space);
        dirty=true;
    }
    /// A star unlike the Sun: its layers are made with the first of them. b is not in the scene yet, it will be the next number.
    void odd(Body& b, const Json& q, int first) {
        const int i=int(space.bodies.size()); const auto kind=q["kind"].str(); b.wide=q["wide"].toDouble(); b.spin=q["spin"].toDouble(); b.faceTurn=q["faceTurn"].toDouble(); if (q.has("face")) b.face=Vec{q["face"].toDouble(),0,0};
        if (q.has("mate")) { b.mate=first+int(q["mate"].toDouble()); b.drop=q["drop"].boolean(); b.fill=q["fill"].toDouble(); }
        const auto make=[&]<class L, class Q>(L*& l, Q good, Q light) { if (l) return; auto x=std::make_unique<L>(lean ? light : good); l=x.get(); if (!add(std::move(x))) l=nullptr; else l->instant(atOnce); };
        if (kind=="supergiant") { make(supers,SupergiantQuality{},SupergiantQuality::phone()); if ((b.own=supers!=nullptr)) supers->add(i,Odd::supergiant(b,q)); }
        if (kind=="dwarf") { make(dwarfs,DwarfQuality{},DwarfQuality::phone()); if ((b.own=dwarfs!=nullptr)) dwarfs->add(i,Odd::dwarf(b,q)); }
        if (q.has("pair") && b.mate>=0) { make(pairs,PairQuality{},PairQuality::phone()); if (pairs) feeds_.push_back({i,q["pair"]}); }
        spark();
    }
    /// The light of every star of a system but the one at hand.
    void spark() { if (!sparks.ready() && !sparks.init(*dev)) std::fprintf(stderr,"sparks: %s\n",std::string(dev->lastError()).c_str()); }
    std::vector<std::pair<int,Json>> feeds_;
    /// The star has a layer that draws its disc by now.
    bool lit(int i) const { return (star && star->shown(i)) || (supers && supers->shown(i)) || (dwarfs && dwarfs->shown(i)); }
    /// The gas of a close pair is to be seen from so far away.
    bool gassy(int i, double d) const { return i>=0 && space.bodies[std::size_t(i)].wide>0 && d<space.bodies[std::size_t(i)].wide*30; }
    /// Bodies that are there already move and grow where they stand: [{"i": number, "gone": true}] or the numbers of load(). What a body looks
    /// like stays; for another look the page takes it out and puts a new one in.
    void reshape(const std::string& text) {
        const Json j=Json::parse(text);
        const auto vec=[](const Json& v) { return Vec{v[std::size_t(0)].toDouble(),v[std::size_t(1)].toDouble(),v[std::size_t(2)].toDouble()}; };
        for (const auto& q:j.items()) {
            const int i=int(q["i"].toDouble(-1)); if (i<0 || i>=int(space.bodies.size())) continue;
            Body& b=space.bodies[std::size_t(i)]; Extra& x=extra[std::size_t(i)];
            if (q["gone"].boolean()) {
                if (std::size_t(i)<views.size()) leave(i);
                if (b.look==Body::Star && star) star->remove(i); if (b.own && supers) supers->remove(i); if (b.own && dwarfs) dwarfs->remove(i); if (pairs) pairs->remove(i);
                glow.remove(i);
                if (b.look==Body::Giant && giant) giant->skin(i,{},{});
                for (auto* t:{&x.skin.map,&x.skin.rings}) if (t->valid()) { dev->destroyTexture(*t); *t={}; }
                if (bygone_.erase(i)) fauna->kinds(i,0,{});
                if (destroyer && destroyer->body()==i) destroyer->set(-1);
                Body none; none.id=b.id; none.gone=true; none.radius=1e-3; none.at={0,0,1e24}; b=none;
                x.globe=x.airy=x.cloudy=x.sea=x.pictured=x.mapped=false; x.wood.reset(); x.shades.clear(); if (x.sheets && i!=seaOf && std::size_t(i)<views.size()) { views[std::size_t(i)].air.sheets=&vacuum; x.sheets->shutdown(*dev); x.sheets.reset(); } x.asked=~0; continue;
            }
            if (q.has("host")) b.parent=int(q["host"].toDouble());
            if (q.has("at")) { b.at=vec(q["at"]); galaxies.moved(); } if (b.look==Body::Star) b.crowd=q["crowd"].toDouble(b.crowd);      // a system is carried to another place, the camera goes with it
            b.radius=q["radius"].toDouble(b.radius); b.flat=q["flat"].toDouble(b.flat);
            b.a=q["a"].toDouble(b.a); b.e=q["e"].toDouble(b.e); b.m0=q["m"].toDouble(b.m0); b.n=q["n"].toDouble(b.n); if (q.has("p")) { b.p=vec(q["p"]); b.q=vec(q["q"]); }
            if (q.has("pole")) for (int k=0;k<4;++k) b.pole[k]=q["pole"][std::size_t(k)].toDouble(); if (q.has("faces")) b.faces=q["faces"].boolean();
            if (q.has("color")) { const auto c=vec(q["color"]); b.color[0]=float(c.x); b.color[1]=float(c.y); b.color[2]=float(c.z); }
            if (q.has("rings")) for (int k=0;k<2;++k) b.rings[k]=q["rings"][std::size_t(k)].toDouble();
            if (b.look==Body::Star) {
                if (q.has("light")) { const auto c=vec(q["light"]); b.light[0]=float(c.x); b.light[1]=float(c.y); b.light[2]=float(c.z); }
                b.starK=q["kelvin"].toDouble(b.starK); b.starG=q["gravity"].toDouble(b.starG); if (star) star->change(i,specOf(b));
            }
        }
        dirty=true;
    }
    /// How far a small disc of a star outshines white. A cool one gives many times less light from each metre of its face.
    float glare_(int star) const { return float(std::max(60*std::pow(std::min(space.bodies[std::size_t(star)].starK/5772,1.),6),1.)); }
    static StarSpec specOf(const Body& b) {
        StarSpec q; q.radius=b.radius; q.kelvin=b.starK; q.gravity=b.starG; q.spots=q.gilded=b.id=="sun"; if (!q.spots) for (char c:b.id) q.seed=q.seed*131+std::uint8_t(c); std::copy_n(b.light,3,q.tint); q.spin=b.spin; q.face=b.face; q.faceTurn=b.faceTurn;
        for (char c:b.id) q.seed=q.seed*131+std::uint8_t(c);
        if (q.spots) q.seed=1;
        return q;
    }
    static void air(Extra& e, const Json& a) {
        auto& m=e.model;
        m.rayleighPermille=a["rayleighPermille"].toDouble(); m.miePermille=a["miePermille"].toDouble(); m.rayleighHeightM=a["rayleighHeightM"].toDouble(8000); m.mieHeightM=a["mieHeightM"].toDouble(1200);
        if (m.rayleighPermille<=.01 && m.miePermille<=.01) return;
        for (int i=0;i<3;++i) m.mieTint[i]=a["mieTint"][std::size_t(i)].toDouble(1000);
        m.ozone=a["ozone"].boolean(); e.mieFar=a["mieFarPermille"].toDouble(); m.dust=a["dust"].toDouble(0); m.hotC=a["hotC"].toDouble(0);
        if (const auto& c=a["crystals"]; a.has("crystals")) m.crystals={c[std::size_t(0)].toDouble(0),std::max(c[std::size_t(1)].toDouble(400),1.),clampd(c[std::size_t(2)].toDouble(0),0,1)};
        for (int i=0;i<3;++i) m.groundPermille[i]=a["ground"][std::size_t(i)].toDouble(0);
        e.airy=true;
    }

    MacroLens macroLens_; double gazesDown_=1;                       // sharp in the middle, melted before and behind it: from a metre and a half down
    Blow blow_;                                 // a phone's smaller picture over the whole screen
    /// Is the air of a body thick enough to be seen at all? A trace of gas lightens no shadow.
    bool veiled(int body) const { const auto& x=extra[std::size_t(body)]; return x.airy && x.model.veils(); }
    Casts told; CastLog groundTold; std::vector<Ground::Shown> throwers; double tellMs_=0, keepMs_=0;     // for the virtual maps of the sun; what they cost the processor
    std::vector<Ground::Shown> shaders_[1+Suns::kMost]; double tall_[1+Suns::kMost]{};      // by suns: the ground that throws shadows into the picture, and how high above the eye it reaches towards the sun
    world::Tele tele_;                                 // a far body drawn near (view.tele)
    WetLens lens_;                              // the water on the glass after the camera came up
    Waterline line_; WaterlinePass linePass_;   // the water on the glass while the camera is half in it

    Steps setup_; int madeAll_=0;       // madeAll_: 1 all of the scene is there, -1 it could not be
    /// Goes on making the scene for so many milliseconds; true once it is there and this turn of the page is free for a picture.
    bool makes(double ms) {
        if (madeAll_) return madeAll_>0;
        for (const double from=emscripten_get_now();setup_.more();) if (emscripten_get_now()-from>ms) return false;
        if (!setup_.good()) { madeAll_=-1; pageFail(("init: "+std::string(dev->lastError())).c_str()); return false; }
        addCraft(); addTraces(); addTraffic(lean || EM_ASM_INT({ return (navigator.deviceMemory || 8) < 4; })); madeAll_=1; EM_ASM({ Module['world'].started(); }); return false;
    }
    /// Everything of the scene, one thing after another: done in one go it held the page for a third of a second and more (makes()).
    Steps init(gfx::Device& d) {
        dev=&d; lean=CloudAir::lean=pageLean();
        shade.wipe=[](int x, int y, int size) { return pageWipe(x,y,size)!=0; };
        if (!renderer.init(d) || !prisma.init(d) || !lens_.init(d) || !shade.init(d,lean,lean || EM_ASM_INT({ return new URLSearchParams(location.search).get('pages')!=='1'; }) ? 0 : EM_ASM_INT({ return (navigator.deviceMemory || 8) < 8; }) ? 384 : 1024) || (lean && !blow_.init(d))) co_return false;
        co_yield 0;
        if (lean) tempo.aim(38,3);
        if (!beam.init(d,lean)) pageFail(beam.error().c_str());
        finish.set(prisma,{.lean=lean});
        prisma.setQuality(render::PrismaQuality::High);
        if (!renderer.setShadowMapSize(lean ? 1024 : 2048)) co_return false;
        renderer.setShadowPrecision(.1f,40,10,1.5f);    // the engine's margin of two units is metres beside a craft: a third of the map would lie beside the picture
        if (!vacuum.init(d)) co_return false;
        AirModel none; none.rayleighPermille=none.miePermille=0; vacuum.set(none,1e6);
        ground.stride=lean ? 2 : 1; if (!ground.init(d,lean) || !heaven.init(d)) co_return false;
        co_yield 0;
        if (!stars.init(d)) pageFail(stars.error().c_str());
        const bool small=lean || EM_ASM_INT({ return (navigator.deviceMemory || 8) < 4; }); if (lean) { ground.fine=.56; ground.spare=250; ground.thrifty=true; stars.keep=.4; }
        // Cities lie on the bare ground, so they come before everything that stands on it.
        auto town=std::make_unique<Cities>(-1,renderer,[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; });
        if (small) { town->lean=true; town->side=256; town->most=120u<<20; town->packed=lean && etcFits(d); }
        if (cities=town.get(); !add(std::move(town))) cities=nullptr;
        co_yield 0;
        if (cities) cities->floor=[this](const Frame& f) { return [g=Ground::Floor{&views[std::size_t(f.body)],f.eye,f.unit,ground.stride},R=f.radius](Vec d, double& h, Vec* n) { return g.height(d,R,h,n); }; };
        auto known=std::make_unique<Landmarks>(-1,renderer,[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; });
        if (small) { known->side=512; known->finest=1; known->near=.5; known->packed=lean && etcFits(d); }
        if (landmarks=known.get(); !add(std::move(known))) landmarks=nullptr;
        co_yield 0;
        auto masonry=std::make_unique<Stoneworks>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean); if (stoneworks=masonry.get(); !add(std::move(masonry))) stoneworks=nullptr;
        auto trees=std::make_unique<Forest>(ForestLight{.shade=pagedShadowGlsl(std::string(AIVERSE_GLSL_FRAME)+"#define SHADE_HARD\n"),.bind=[this](gfx::Device&, int) { bindSun(renderer); }},small ? ForestQuality::phone() : ForestQuality{});
        if (forest=trees.get(); !add(std::move(trees))) forest=nullptr;
        co_yield 0;
        // No wild tree stands in a house or on a road, and those of the streets come from the map. One more, for 0 is no town at all.
        if (forest) { forest->felled=[] { pageFelled(); }; forest->bare=[](const std::string& tree) { pageCrown(tree.c_str()); }; }
        ground.roofed=[this](int body, Vec dir, double round) { return settlers.abodes && settlers.abodes->roofed(body,dir,round); };
        if (cities && forest) forest->town({[this] { return cities->changes+1+(eruptions ? eruptions->changes*104729 : 0)+settledChanges()*7919; },[this](int body, Vec d) { return (body==cities->body() && cities->taken(d)) || settlers.felled(body,d); },
            [this](int body, Vec d, double m, const std::function<void(const ForestTown::Tree&)>& f) { if (body==cities->body()) cities->trees(d,m,[&](const town::Tree& t) { f({t.at,t.age,int(t.kind)}); }); },
            [this](int body, Vec d) { return eruptions && eruptions->covers(body,d); },cities->lamps,[this](int body, Vec d) { return settlers.told(body,d); },
            [this](int body, const std::function<void(const ForestTown::Stem&)>& f) { if (body!=settlers.body()) return; const double R=space.bodies[std::size_t(body)].radius; settlers.stems(body,[&](const Settlers::Stem& s) { double h=0; if (ground.height(std::size_t(body),s.dir,R,h)) f({s.dir*(R+h),s.girth,s.high,s.floor,s.grip,s.id}); }); }});
        if (!belt.init(d)) pageFail(belt.error().c_str());
        if (!era.init(d)) pageFail(era.error().c_str());
        // The lower sides of the floes, for the sea to lie over them.
        auto k=std::make_unique<Floes>(Floes::Hooks{airGlsl(0),CloudAir::kTextures,[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); },[this] { return submerged; }});
        if (floes=k.get(); !add(std::move(k))) floes=nullptr;
        co_yield 0;
        // Icebergs; the sea refracts what of them is under it.
        auto i=std::make_unique<Bergs>(Bergs::Hooks{airGlsl(0)+"float bergShade(vec3 p,vec3 n){ return cloudLit(p,1.); }\n",CloudAir::kTextures,[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); },
            [this](Vec dir) { return Bergs::Water{brinkAt(seaOf,dir),pack ? pack->share(dir) : 0,seaOf==earth && !(era.on && !era.today) ? planet::bergHaunt(dir) : planet::Haunt{}}; }});
        if (bergs=i.get(); !add(std::move(i))) bergs=nullptr;
        co_yield 0;
        // Floaters: stone above, a skirt below. As with the bergs, the sea refracts what of them is under it.
        auto island=std::make_unique<DrifterLayer>(DrifterLayer::Hooks{airGlsl(0)+"float drifterShade(vec3 p){ return cloudLit(p,1.); }\n",CloudAir::kTextures,[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); },
            [this](Vec dir) { double h=0; if (!ground.height(seaOf,dir,space.bodies[std::size_t(seaOf)].radius,h)) h=NAN; return DrifterLayer::Water{h,pack ? pack->share(dir) : 0,ground.waters(seaOf,dir).algae}; },[this] { return submerged; }},lean);
        if (drifters=island.get(); !add(std::move(island))) drifters=nullptr;
        co_yield 0;
        // Ships and aircraft on the bed of the sea: a part of the sheet of the ground, so the sea lies over them.
        auto h=std::make_unique<Wrecks>(Wrecks::Hooks{airGlsl(0)+"float wreckShade(vec3 p,vec3 n){ return cloudLit(p,1.); }\n",CloudAir::kTextures,[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); }});
        if (wrecks=h.get(); !add(std::move(h))) wrecks=nullptr;
        co_yield 0;
        if (wrecks) { wrecks->normals(true); wrecks->askModel=[](const std::string& n, bool whole) { pageWreck(n.c_str(),whole); }; wrecks->gone=[] { pageWreckless(); }; if (lean) wrecks->fineness(.45); }
        // The sea goes before the clouds that hang over it.
        auto s=std::make_unique<Sea>(SeaAir{CloudAir::kTextures,[](int n) { return CloudAir::glsl(n); },[this](gfx::Device& g, int n) { extra[std::size_t(seaOf)].sheets->bind(g,n); },[this] { return seaOf>=0 && extra[std::size_t(seaOf)].sheets ? &extra[std::size_t(seaOf)].sheets->own() : nullptr; }},
            [this](Vec dir, double) { return lean ? shoal(dir) : soundOf(dir); },lean);
        if (sea=s.get(); !add(std::move(s))) sea=nullptr;
        co_yield 0;
        // The ice on it lies over its waves.
        auto q=std::make_unique<Pack>(Pack::Hooks{airGlsl(0),CloudAir::kTextures,[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); },[this] { return submerged; },[this] { return undersea && undersea->black(); },[this] { return floes && floes->whole(); }});
        if (lean) { q->coarse=2; q->lean=true; }
        if (pack=q.get(); !add(std::move(q))) pack=nullptr;
        co_yield 0;
        // Clear water among ice, and the shade of floes and bergs in it.
        if (sea) sea->ice({[this](Vec dir) { return pack ? pack->share(dir) : 0; },
            [this](const Frame& f, double reach) { return (bergs && bergs->around(f,reach)) || (drifters && drifters->around(reach)) || (floes && floes->parts()>0); },
            [this](gfx::Device& g, const Frame& f) { if (bergs) bergs->cast(g,f,700); if (drifters) drifters->cast(g,f,700); if (floes) floes->cast(g,f); }});
        if (sea) {
            if (!linePass_.init(*dev,*sea)) pageFail(linePass_.error().c_str());
            sea->whirls(&whirl); whirlPass=std::make_unique<WhirlPass>(lean);
            auto u=std::make_unique<Undersea>(*sea,lean); if (undersea=u.get(); !add(std::move(u))) undersea=nullptr;
        co_yield 0;
            if (undersea) {
                undersea->normals(true); linePass_.normals=true; undersea->askModel=[](const std::string& f) { pageModel(f.c_str()); };
                // Whatever stands on the bed throws the shadow of the lamp; what lives on land is too far to matter.
                undersea->stage.cast=[this](gfx::Device& g, const Frame& f) {
                    if (!lean) ground.cast(g,views[std::size_t(f.body)],f.sunClip,undersea->shade(),true);      // from the eye itself the bed hides next to nothing of its own
                    for (Layer* l:{static_cast<Layer*>(vents),static_cast<Layer*>(stones),static_cast<Layer*>(bergs),static_cast<Layer*>(wrecks)}) if (l) l->shadow(g,f); };
                undersea->stage.bed=[this](Vec d) { return bedAt(seaOf,d)+stands_(seaOf); };
                if (wrecks) {
                    undersea->stage.solids=[this](Vec p, double reach, Solids& s) { wrecks->solids(p,reach,s); };
                    undersea->stage.ahead=[this](const Frame& f) { return wrecks->ahead(f); }; }
                auto v=std::make_unique<Vents>(*sea,*undersea,lean); if (vents=v.get(); !add(std::move(v))) vents=nullptr;
        co_yield 0;
                undersea->guests=[this](const Frame& f, const SeaLife::Put& put) { if (vents) vents->life(f,put); };
                if (drifters) { drifters->water(undersea); add(std::make_unique<DrifterLayer::Deep>(*drifters)); co_yield 0; }
                auto g=std::make_unique<LeviathanLayer>(*undersea,[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? h : NAN; },lean); if (leviathans=g.get(); !add(std::move(g))) leviathans=nullptr;
            }
        }
        auto t=std::make_unique<Stones>(lean ? StonesQuality::phone() : StonesQuality{}); if (stones=t.get(); !add(std::move(t))) stones=nullptr;
        co_yield 0;
        if (cities && stones) stones->town(paving());
        if (stones) { stones->folded=[this](int i) { return ground.folds(i); }; stones->middle=[this](int i, const planet::Tile& t) { return ground.middle(i,t); };
            stones->shown=[this](int i, Vec d, double r, double& h) { return ground.drawn(i,d,r,h); };
            stones->pictures=[this](int i) { return macro.lying(i); }; stones->lean=lean; }
        auto spray=std::make_unique<Fountains>(-1,[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean); if (fountains=spray.get(); !add(std::move(spray))) fountains=nullptr;
        co_yield 0;
        auto wide=std::make_unique<CityShell>(lean,[this](gfx::Device& g, int body, int n) { views[std::size_t(body)].air.bind(g,n); },[this](int body, CityShell::Aged& a) {
            if (body!=aged || !epoch || !epoch->stands()) return false; a={epoch->map(0),epoch->map(2),epoch->noise(),epoch->now().level,epoch->now().wet,float(epoch->clock())}; return true; });
        if (shell=wide.get(); !add(std::move(wide))) shell=nullptr;
        auto sky=lean ? CloudQuality::phone() : CloudQuality{}; if (const int turns=pageTurns()) sky.turns=turns; auto c=std::make_unique<Clouds>(sky);
        if (clouds=c.get(); !add(std::move(c))) clouds=nullptr; else clouds->hurry(lately), clouds->veil=[] { pageVeil(Clouds::kVeilWide,Clouds::kVeilHigh); },
            clouds->stood=lean ? nullptr : &stood, clouds->land=[this](const Frame& f) {       // seas count as their level
                const Vec up=planet::normalize(f.eye), x=planet::normalize(planet::cross(std::fabs(up.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},up)), y=planet::cross(up,x); double sum=0; int n=0;
                for (int k=0;k<13;++k) { const double r=k ? (k<7 ? 1e4 : 2.5e4)/f.radius : 0, a=k*planet::kPi/3; double h=0; if (ground.height(f.body,planet::normalize(up+(x*std::cos(a)+y*std::sin(a))*r),f.radius,h)) sum+=std::max(h,0.), ++n; }
                return std::max(n ? sum/n : 0,isles ? isles->crest(f.body,f.eye)-Clouds::kOver : 0); };      // clouds hang over the rocks that float, not among them
        auto low=std::make_unique<Mist>(Mist::Hooks{[this](int body, Vec dir, double& h) { return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h); },[this](int body, Vec dir) { return ground.mire(body,dir); },clouds,&stood},lean ? MistQuality::phone() : MistQuality{});
        if (mist=low.get(); !add(std::move(low))) mist=nullptr;
        co_yield 0;
        // A storm of dust one can stand before, in front of the clouds.
        auto brown=std::make_unique<DustWall>(DustWall::Hooks{[this](int i) { return i>=0 && extra[std::size_t(i)].airy ? extra[std::size_t(i)].sheets.get() : nullptr; },[this](int body, Vec dir, double& h) { return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h); }},lean ? DustQuality::phone() : DustQuality{});
        if (haboob=brown.get(); !add(std::move(brown))) haboob=nullptr;
        co_yield 0;
        // Steam, a jet of water and the trail of a meteor, after the clouds: the trail hangs far over them.
        auto smoke=std::make_unique<Smokes>([this](int body, Vec dir) { double h=0; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) ? h : NAN; },
            [this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },lean); if (smokes=smoke.get(); !add(std::move(smoke))) smokes=nullptr;
        co_yield 0;
        // Rivers and seas of molten rock, under the volcanoes that stand among them.
        auto molten=std::make_unique<Melts>([this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i) { return i>=0 && extra[std::size_t(i)].melt; },lean); molten->sea=[this](int i) { return extra[std::size_t(i)].meltSea; }; if (melts=molten.get(); !add(std::move(molten))) melts=nullptr;
        co_yield 0;
        // Volcanoes at work on land: lava, fountains, smoke, and their glow on the night side.
        auto lava=std::make_unique<Eruptions>([this](int body, Vec dir) { const double R=space.bodies[std::size_t(body)].radius; double h=0; const auto& w=views[std::size_t(body)]; if (Ground::Floor{&w,w.frame.eye,w.frame.unit,ground.stride}.height(dir,R,h)) return h; return ground.height(body,dir,R,h) ? h : NAN; },
            [this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i) { const auto& b=space.bodies[std::size_t(i)]; return b.look==Body::Globe && b.id!="moon"; },lean);
        lava->pull=[this](int i) { return extra[std::size_t(i)].gravity; }; lava->hold=[this](int i) { return extra[std::size_t(i)].airy ? planet::Fumes::holds(extra[std::size_t(i)].pressure) : 0.; }; if (eruptions=lava.get(); !add(std::move(lava))) eruptions=nullptr;
        co_yield 0;
        // Steam and smoke over all of that lava, by the air, the weather and the warmth of the place.
        auto reek=std::make_unique<LavaFumes>(LavaFumes::Hooks{[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i) { return fumesOf(i); },eruptions,melts},lean ? FumesQuality::phone() : FumesQuality{});
        if (fumes=reek.get(); !add(std::move(reek))) fumes=nullptr;
        co_yield 0;
        // What falls from the clouds, after them.
        auto wet=std::make_unique<Rain>(Rain::Hooks{[this](gfx::Device& g, const Frame& f) { views[std::size_t(f.body)].air.bind(g,0); },[this](int body, Vec dir) { return floorAt(body,dir); },clouds,lean ? nullptr : &stood,
            [this](int body, Vec dir, double& h, int& fine) { double sea=0; if (!ground.height(body,dir,space.bodies[std::size_t(body)].radius,h,&sea,0,&fine)) return false; if (extra[std::size_t(body)].sea && h<0 && sea>=0) h=NAN; return true; }},lean ? RainQuality::phone() : RainQuality{});
        if (rain=wet.get(); !add(std::move(wet))) rain=nullptr;
        co_yield 0;
        // The fall of the asteroid over the glade of the film, over all the weather.
        auto fallen_=std::make_unique<Omen>(); if (omen=fallen_.get(); !add(std::move(fallen_))) omen=nullptr;
        co_yield 0;
        auto r=std::make_unique<Rings>(lean ? RingQuality::phone() : RingQuality{});
        if (rings=r.get(); !add(std::move(r))) rings=nullptr;
        co_yield 0;
        // Eruptions of moons and the ring they feed, over the rings of ice.
        auto e=std::make_unique<Plumes>([this](int body, Vec dir, double& out) {      // on the triangles that are drawn: a mouth must not hang beside its crack
            const auto& w=views[std::size_t(body)]; if (Ground::Floor{&w,w.frame.eye,w.frame.unit,ground.stride}.height(dir,space.bodies[std::size_t(body)].radius,out)) return true; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,out); },lean,[this] { bindSun(renderer); });
        if (plumes=e.get(); !add(std::move(e))) plumes=nullptr;
        co_yield 0;
        // After the rings: seen from within, they lie behind the air.
        auto o=std::make_unique<Swarm>([this](int b, double day, Vec v) { const auto& q=space.bodies[std::size_t(b)]; const Vec h=space.still(q).in(space.axes(b,day).out(v)); return Vec{h.z,h.x,h.y}; });
        if (swarm=o.get(); !add(std::move(o))) swarm=nullptr;
        co_yield 0;
        if (swarm && lean) swarm->every=5;
        auto y=std::make_unique<Epoch>([this](gfx::Device& g, int n) { views[std::size_t(aged)].air.bind(g,n); },[this] { bindSun(renderer); });
        if (epoch=y.get(); !add(std::move(y))) epoch=nullptr;
        co_yield 0;
        auto j=std::make_unique<Giant>(lean ? GiantQuality::phone() : GiantQuality{});
        if (giant=j.get(); !add(std::move(j))) giant=nullptr;
        co_yield 0;
        auto a=std::make_unique<Herd>(Herd::Air{CloudAir::kTextures,[](int n) { return airGlsl(n); },[this](gfx::Device& g, int n) { views[std::size_t(herd->body())].air.bind(g,n); },lean},
            [this] { bindSun(renderer); },pagedShadowGlsl(),[this](int body, Vec dir, double& out) { return ground.height(body,dir,space.bodies[std::size_t(body)].radius,out); });
        if (herd=a.get(); !add(std::move(a))) herd=nullptr; else if (shaggy) herd->shag(true);
        co_yield 0;
        if (herd) herd->stones=[this](int i, Vec at, double reach, double least, std::vector<Boulder>& out) { standing(i,at,reach,least,out); };
        if (herd) { herd->trample=&trample; if (forest) forest->trample=&trample; }
        if (herd) herd->solid=[this](int i, Vec from, Vec way, double far) { double t=-1; for (const auto& l:layers) if (l.get()!=herd) if (const double q=l->solidHit(i,from,way,t>0 ? t : far);q>0) t=q; return t; };
        if (herd) { if (prints=std::make_unique<Prints>(lean); prints->init(*dev)) { ground.prints=herd->prints=prints.get(); herd->snow=[this](Vec d) { const auto& v=views[std::size_t(herd->body())]; return std::max(double(v.air.block.season.x),ground.white(herd->body(),d)); }; herd->bed=[this,town=paving()](Vec d) { return bedded(herd->body(),d,town); }; } else prints.reset(); }
        if (herd) herd->floor=[this](const Frame& f) { return [g=Ground::Floor{&views[std::size_t(f.body)],f.eye,f.unit,ground.stride},R=f.radius](Vec d, double& h, Vec* n) { return g.height(d,R,h,n); }; };
        auto w=std::make_unique<FaunaLayer>();
        if (fauna=w.get(); !add(std::move(w))) fauna=nullptr;
        co_yield 0;
        auto g=std::make_unique<Grass>(Grass::Air{CloudAir::kTextures,[](int n) { return airGlsl(n); },[this](gfx::Device& g, int n) { views[std::size_t(grass->body())].air.bind(g,n); }},[this] { bindSun(renderer); },pagedShadowGlsl("#define SHADE_HARD\n"),[this](int body, Vec dir, bool drafts) { return ground.depth(body,dir,drafts); });
        if (grass=g.get(); !add(std::move(g))) grass=nullptr;
        co_yield 0;
        if (cities && grass) grass->town(paving());
        if (herd && grass) grass->trample=&trample;
        if (grass && lean) grass->quality(.4f,32,3.2f,5e4,.6f,8);
        auto pad=std::make_unique<Moss>(Grass::Air{CloudAir::kTextures,[](int n) { return airGlsl(n); },[this](gfx::Device& g, int n) { views[std::size_t(moss->body())].air.bind(g,n); }},[this] { bindSun(renderer); },pagedShadowGlsl("#define SHADE_HARD\n"),
            [this](int body, Vec dir, bool drafts) { return ground.depth(body,dir,drafts); },[this](int body) { const auto& n=macro.names(body); return (n[4]=="moss" ? Moss::Crust : 0)|(n[6]=="moss" ? Moss::Wood : 0); });
        if (moss=pad.get(); !add(std::move(pad))) moss=nullptr;
        co_yield 0;
        if (cities && moss) moss->town(paving());
        if (moss && lean) moss->quality(.75f,1.5f,2e5);
        auto l=std::make_unique<Fallen>(Fallen::Air{CloudAir::kTextures,[](int n) { return airGlsl(n); },[this](gfx::Device& g, int n) { views[std::size_t(earth)].air.bind(g,n); }},[this] { bindSun(renderer); },pagedShadowGlsl());
        if (fallen=l.get(); !add(std::move(l))) fallen=nullptr;
        co_yield 0;
        if (fallen && lean) fallen->quality(350,2.5f);
        co_return true;
    }
    bool file(const std::string& layer, const std::uint8_t* p, std::size_t size) { for (const auto& l:layers) if (layer==l->name()) { dirty=true; return l->file(*dev,p,size); } return false; }
    /// The walk: animals of the page around the place the camera is at.
    int beast(const std::string& name, const std::string& glb, double speed) { if (!herd) return -1; const int k=herd->kind(*dev,name,glb,speed); if (k<0) pageFail(herd->error().c_str()); return k; }
    bool dress(int beast, int which, int w, int h, const std::uint8_t* p) { dirty=true; return herd && herd->picture(*dev,beast,which,w,h,p); }
    void walk(int body, Vec place) { if (herd) stroll.open(body,place,space.bodies[std::size_t(body)].radius); dirty=true; }
    void walkers(const Stroll::Group& g) {
        if (herd && stroll.body()>=0) { stroll.add(*herd,g); if (!glades.empty() && gladeOf==stroll.body()) {
            const Vec d=normalize(glades[0].b), e=normalize(cross({0,1,0},d)), n=cross(d,e); glades.push_back({glades[0].a,normalize(gladeAt+(e*g.east+n*g.north)*(1/length(glades[0].a)))*length(glades[0].a),g.spread*1.5+8}); if (forest) forest->glade(gladeOf,glades); } }
        dirty=true;
    }
    bool strolls_=false;        // the animals of the walk have come
    std::vector<Forest::Glade> glades; int gladeOf=-1; Vec gladeAt;
    /// Open ground for a view of animals: from the camera, `back` metres behind the place, to `ahead` metres past it, r metres to either side. body -1: the trees come back.
    void glade(int body, Vec dir, double heading, double back, double ahead, double r) {
        glades.clear(); gladeOf=body; gladeAt=dir; dirty=true;
        if (body>=0) { const double R=space.bodies[std::size_t(body)].radius; const Vec e=normalize(cross({0,1,0},dir)), way=e*std::sin(heading)+cross(dir,e)*std::cos(heading); glades.push_back({normalize(dir-way*(back/R))*R,normalize(dir+way*(ahead/R))*R,r}); }
        if (forest) forest->glade(body,glades);
    }
    /// The ground as it stands in the picture; what is loaded may lie metres off it for a while, and animals stand on what is seen.
    bool floorAt(int body, Vec dir, double radius, double& h) const { return ground.drawn(body,dir,radius,h) || ground.height(body,dir,radius,h); }
    /// Whether something of the land stands between the eye and a place: a hill or a crown. For names, which belong to what one sees.
    bool behind(const Frame& f, Vec to) const {
        const Vec way=to-f.eye; const double all=length(way);
        for (int i=1;i<16;++i) { const Vec p=f.eye+way*(i/16.); double h=0; if (all*i/16>3 && floorAt(f.body,normalize(p),f.radius,h) && length(p)<f.radius+h-.3) return true; }
        return forest && forest->hides(f.body,f.eye,to);
    }
    void walkOver() { if (herd) stroll.close(*herd); glade(-1,{},0,0,0,0); }

    // ---- animals that live on a planet by its own rules
    int animals(int body, const std::string& table, const std::string& key) {
        if (!fauna) return 0;
        const planet::Json j(table); auto k=faunaKinds(j,key); const int n=int(k.size()); std::uint32_t seed=0; for (char c:key) seed=seed*131+std::uint8_t(c);
        if (n) fauna->kinds(body,seed,std::move(k)); if (n && j.yes("planets."+key+".past")) bygone_.insert(body); else bygone_.erase(body); if (n && seeking && sought.body==body) seek(body,sought.kind,sought.from);      // the list has come anew: the search begins again over it
        dirty=true; return n;
    }
    void verdant(int body, Vec up) { const double R=space.bodies[std::size_t(body)].radius; ground.renewRound(body,up,R,1500,120); if (grass) grass->again(body,up,R,1500); dirty=true; }
    void animal(int body, int kind, int beast) { if (fauna && herd) { if (herd->alive(beast)) { fauna->model(body,kind,beast,herd->stride(beast),herd->runs(beast),herd->runStride(beast),herd->lies(beast),&herd->room(beast),herd->guards(beast),herd->gait(beast)==1); herd->need(beast); } else if (beast>=0) fauna->again(body,kind); } dirty=true; }
    bool sharpen(int beast, const std::string& glb) { dirty=true; return herd && herd->sharpen(*dev,beast,glb); }
    std::pair<int,int> beastsKept() const { return herd ? herd->kept() : std::pair{0,0}; }
    bool beastHere(int beast) const { return herd && herd->alive(beast); }
    /// Every frame, whoever is shown: pictures of animals are packed a little, models nobody is near are given back.
    void tend(double dt) { if (!herd) return; const auto keep=[&](int beast) { herd->need(beast); }; if (fauna) fauna->keeps(keep); if (stroll.on()) stroll.keeps(keep); for (int beast:herd->tend(*dev,dt)) { if (fauna) fauna->gone(beast); for (int& b:clinkerBeasts_) if (b==beast) b=-1; } for (int beast:herd->blurred()) pageSharpen(beast); if (herd->busy()) dirty=true; }
    void seek(int body, int kind, Vec from) {
        if (!fauna || !fauna->has(body)) return;
        need(body,4); fauna->turnTo(body,space.bodies[std::size_t(body)].radius); if (kind>=0 && kind<fauna->rules.kinds()) { fauna->rules.seek(kind,from); seeking=true; sought={body,kind,from}; } dirty=true;
    }
    bool found(Fauna::Found& f) { if (!fauna || !fauna->rules.found(f)) return false; seeking=false; return true; }
    /// The small folk at the places of a body (Clinkers.h): their models are fetched when somebody comes near.
    Clinkers clinkers; std::array<int,Clinkers::kCoats> clinkerBeasts_{-1,-1}; std::array<double,Clinkers::kCoats> clinkerAsked_{-100,-100};
    void clinker(int coat, int beast) { if (coat>=0 && coat<Clinkers::kCoats && herd && herd->alive(beast)) { clinkerBeasts_[std::size_t(coat)]=beast; herd->need(beast); dirty=true; } }
    /// A settlement of a thinking people (Settlers.h), one at a time: the page brings it as bytes of Township.h, and the bodies of those who live there when somebody comes near.
    Settlers settlers; std::array<int,Township::kWho> townsmen_{-1,-1,-1,-1,-1}; double townsAsked_=-100;
    unsigned settledChanges() const { return settlers.changes*31+(settlers.abodes ? settlers.abodes->changes : 0); }
    /// The workers have dug there or filled it in: the ground, its stones and its grass are asked for again.
    void delved(int body, const planet::Work& w) { const double R=space.bodies[std::size_t(body)].radius, far=std::max(w.along,w.across)*1.35+10; ground.renewRound(body,w.at,R,far,far*.5); if (stones) stones->again(body,w.at,R,far); if (grass) grass->again(body,w.at,R,far); if (forest) forest->again(body,nullptr); }
    /// The mass the camera needs a form for first; -1 when none is wanted.
    int settleWants() { return settlers.abodes && settlers.body()>=0 ? settlers.abodes->wanted(views[std::size_t(settlers.body())].frame.eye) : -1; }
    bool settle(int body, const std::uint8_t* bytes, std::size_t size) {
        dirty=true; const auto turned=[this] { for (const auto& w:settlers.town().works) if (settlers.body()>=0) delved(settlers.body(),w); }; if (!size) { turned(); settlers.clear(); townsmen_.fill(-1); return true; } Township t; if (body<0 || body>=int(space.bodies.size()) || !t.unpack(bytes,size)) return false;
        if (!settlers.abodes) {      // roads and yards lie on the bare ground, so their layer stands right after the cities; carriers and smoke come after what stands
            const auto sunny=[this] { bindSun(renderer); }; const auto airOf=[this](int i) -> const Air* { return i>=0 ? &views[std::size_t(i)].air : nullptr; }; const auto high=[this](int i, Vec d) { double h=0; return ground.height(i,d,space.bodies[std::size_t(i)].radius,h) ? settlers.hive() && extra[std::size_t(i)].sea ? std::max(h,2.) : h : NAN; };
            auto a=std::make_unique<Abodes>(sunny,airOf,high,lean,true); Abodes* own=a.get(); if (!add(std::move(a))) return false; settlers.abodes=own; own->wooded=[this](int i) { return forest && i>=0 && extra[std::size_t(i)].wood.has_value(); }; std::size_t at=0; for (std::size_t i=0;i+1<layers.size();++i) if (layers[i].get()==cities) at=i+1; std::rotate(layers.begin()+std::ptrdiff_t(at),layers.end()-1,layers.end());
            { auto m=std::make_unique<MatLayer>(sunny,airOf,high,lean); m->ways=[own](gfx::TextureHandle& map, double& half, int& side) { return own->laid(map,half,side); }; if (settlers.mat=m.get(); !add(std::move(m))) settlers.mat=nullptr; else std::rotate(layers.begin()+std::ptrdiff_t(at)+1,layers.end()-1,layers.end()); }
            auto b=std::make_unique<Bustle>(sunny,airOf,high,lean,true); if (settlers.bustle=b.get(); !add(std::move(b))) settlers.bustle=nullptr;
        }
        if (body!=settlers.body()) townsmen_.fill(-1); townsAsked_=-100; turned(); settlers.set(body,space.bodies[std::size_t(body)].radius,std::move(t)); turned(); return true;
    }
    bool townsman(int who) const { return herd && herd->alive(townsmen_[std::size_t(who)]); }
    void townsman(int who, int beast) { if (who>=0 && who<Township::kWho && herd && herd->alive(beast)) { townsmen_[std::size_t(who)]=beast; herd->need(beast); dirty=true; } }
    const std::vector<Beast>& townsfolk(int near, double dt) {
        static const std::vector<Beast> none; if (settlers.body()!=near || !herd || stroll.on()) return none; const Vec eye=views[std::size_t(near)].frame.eye; const double off=settlers.away(near,eye); if (off>Settlers::kFar) return none; const double R=space.bodies[std::size_t(near)].radius;
        if (off<Settlers::kNear*2 && seconds-townsAsked_>20) for (int i=0;i<Township::kWho;++i) { if (settlers.town().kinds[std::size_t(i)]<0) continue; if (herd->alive(townsmen_[std::size_t(i)])) { herd->need(townsmen_[std::size_t(i)]); continue; } townsAsked_=seconds; pageTownsman(near,i,settlers.town().kinds[std::size_t(i)],settlers.town().speeds[std::size_t(i)]); }
        Settlers::Now now; now.eye=eye; now.sun=normalize(space.axes(near,jd).in(starward(near,sunOf(near)))); const double hours=std::max(settlers.town().dayHours,.1); now.day=std::floor(jd*24/hours); now.warm=groundC; now.seconds=seconds;
        now.hour=settlers.town().locked ? std::fmod(jd*24,24.) : std::fmod(36+std::remainder(planet::longitude(settlers.over(0,0))-planet::longitude(now.sun),360.)/15,24.); if (rain) { now.rain=std::min(rain->now.fall,1.); now.storm=std::min(rain->now.storm,1.); now.wind=rain->now.wind; }
        const Settlers::Ground land{[&,near](Vec d) { double h=0; return ground.height(near,d,R,h) ? h : NAN; },[&,near](Vec d) { double h=0, level=0; return extra[std::size_t(near)].sea && ground.height(near,d,R,h,&level) && level>=0 ? 0. : -1e9; }};
        const Dwellers::Look look{{townsmen_[Township::Man],townsmen_[Township::Woman]},townsmen_[Township::Elder],townsmen_[Township::Child],townsmen_[Township::Tame],settlers.town().castes};
        const auto& all=settlers.step(dt,now,land,look,[&](int k) { return herd->alive(k) ? herd->stride(k) : 1.; }); const auto v=camera.view(); const auto& f=views[std::size_t(near)].frame;
        for (const auto& n:settlers.noises()) { if (noises_.size()>=48*kNoise) break; double h=0; ground.height(near,n.dir,R,h); const Vec at=n.dir*(R+h+.6*n.size); const double metres=length(at-eye); if (metres>400) continue; const float3 c=v.transformPoint(f.toScene(at)); const float l=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z); noises_.insert(noises_.end(),{float(n.sort),float(metres),l>0 ? c.x/l : 0,float(n.force),float(n.pitch),float(n.size),float(at.x-eye.x),float(at.y-eye.y),float(at.z-eye.z)}); }
        return all;
    }
    static constexpr int kNoise=9; std::vector<float> noises_;
    /// First what goes on in the settlement: fire, wheels, wheels driven by a force, and where the middle of each is, m from the eye in the axes of the body; then what has begun since the last question: Settlers::Sort, metres off, -1 left .. 1 right, force, pitch 0..1, metres tall, its place as of cries().
    std::vector<float> noises() { auto o=std::exchange(noises_,{}); Settlers::Murmur m; if (settlers.body()>=0 && settlers.body()==pose_.body) m=settlers.murmur(pose_.body,pose_.eye); std::array<float,12> first{float(m.fire),float(m.wheels),float(m.strong)}; if (m.fire+m.wheels+m.strong>0) { const double R=space.bodies[std::size_t(pose_.body)].radius; for (int i=0;i<3;++i) { const Vec d=settlers.over(m.at[i][0],m.at[i][1]); double h=0; ground.height(pose_.body,d,R,h); const Vec to=d*(R+h+.6)-pose_.eye; first[std::size_t(3+i*3)]=float(to.x); first[std::size_t(4+i*3)]=float(to.y); first[std::size_t(5+i*3)]=float(to.z); } } o.insert(o.begin(),first.begin(),first.end()); return o; }
    /// Everybody who is of a place and not of the wild.
    const std::vector<Beast>& crews(int near, double dt) {
        static std::vector<Beast> both; const auto& folk=townsfolk(near,dt); const auto& small=clinkered(near,dt); if (folk.empty()) return small; if (small.empty()) return folk; both=folk; both.insert(both.end(),small.begin(),small.end()); return both;
    }
    const std::vector<Beast>& clinkered(int near, double dt) {
        static const std::vector<Beast> none; if (!herd || stroll.on() || altitude>Clinkers::kFar || !clinkers.any(near)) return none;
        const auto& all=clinkers.step(near,views[std::size_t(near)].frame.eye,dt,clinkerBeasts_,[&](Vec d) { double h=0; return ground.height(near,d,space.bodies[std::size_t(near)].radius,h) ? h : NAN; },settlement ? settlement->rooms(near) : 0);
        if (clinkers.near()) for (int i=0;i<Clinkers::kCoats;++i) if (!herd->alive(clinkerBeasts_[std::size_t(i)]) && seconds-clinkerAsked_[std::size_t(i)]>20) { clinkerAsked_[std::size_t(i)]=seconds; pageClinker(i); }
        return all;
    }
    /// One frame of the animals and the folk; true while some are in the picture.
    bool wild(int near, Vec dir, double dt) {
        const auto& folk=crews(near,dt); const bool some=herds_(near,dir,dt,folk);
        if (herd && !folk.empty() && herd->body()!=near) { herd->settling(seconds-cut_<20); herd->show(near,folk); }
        return some || !folk.empty();
    }
    /// What an animal has to go round or step on: stones and trunks.
    void standing(int body, Vec at, double reach, double least, std::vector<Boulder>& out) const { if (stones) stones->stands(body,at,reach,least,out); if (forest) forest->stands(body,at,reach,least,out); }
    bool herds_(int near, Vec dir, double dt, const std::vector<Beast>& folk) {
        if (herd && stroll.on()) herd->settling(true);      // the walk opens with its animals
        if (!fauna || !herd || stroll.on()) return false;
        // A flight to a place: its herds and their models are looked for before the camera is there.
        if (landing.body>=0 && course.moving()) landing.at=seconds;
        const auto place=[&](int i) { return landing.body==i && landing.distance<Fauna::kReady && seconds-landing.at<60; };
        const bool comes=landing.body>=0 && landing.body!=near && altitude>Fauna::kReady && place(landing.body) && fauna->has(landing.body) && ground.has(landing.body);
        const int host=comes ? landing.body : near; if (!seeking && fauna->has(host) && (altitude<Fauna::kReady || place(host))) fauna->turnTo(host,space.bodies[std::size_t(host)].radius);
        const int b=fauna->body(); if (b<0 || (b!=near && !folk.empty())) { if (!folk.empty()) herd->settling(seconds-cut_<20); herd->show(folk.empty() ? -1 : near,folk); return false; }
        const bool here=b==near && altitude<Fauna::kReady, soon=place(b); auto& rules=fauna->rules; const double R=space.bodies[std::size_t(b)].radius;
        const Vec look=follow.on() && follow.body()==b ? normalize(follow.middle()) : soon ? landing.dir : here && course.body()==near && !dive.on() ? normalize(course.spot().direction) : dir;
        if (here && soon && length(dir-landing.dir)*R<landing.distance*1.5+2000) landing.body=-1;
        const double sharp=2*std::tan(camera.fovY*.5)/std::max(1,dev->framebufferHeight());
        rules.boulders=[this,b](Vec at, double reach, double least, std::vector<Boulder>& out) { standing(b,at,reach,least,out); };
        rules.light=[this,b](Vec d) { return lightAt(b,d); }; rules.shore=extra[std::size_t(b)].sea ? 1.5 : -1e30;
        // GIVEN(courts): they court while the days grow longer, so that the young come with the food; where there are no seasons it is always a little. By how long the young are carried.
        rules.courts=[this,b](Vec d) { Years::Orbit o; if (yearOf(b,o).kind==planet::YearOf::None) return .4; const double w=std::min(1.,std::fabs(d.y)*std::fabs(o.tilt)/12); return .4*(1-w)+w*std::max(0.,std::cos(seasonOf(b,o)*planet::kPi/180)*(d.y<0 ? -1 : 1)); };
        rules.summer=[this,b](Vec d) { Years::Orbit o; return yearOf(b,o).kind==planet::YearOf::None ? 0. : std::min(1.,std::fabs(d.y)*std::fabs(o.tilt)/12)*std::sin(seasonOf(b,o)*planet::kPi/180)*(d.y<0 ? -1 : 1); };
        // Where the camera is going to stand, for the flock that meets it there.
        rules.fresh=soon || (here && seconds-cut_<20 && share<.97); if (soon) { const Vec up=landing.dir, e=normalize(cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)), n=cross(up,e); double h=0; ground.height(b,up,R,h);
            rules.from=up*(R+h+landing.distance*std::cos(landing.tilt))-(n*std::cos(landing.heading)+e*std::sin(landing.heading))*(landing.distance*std::sin(landing.tilt)); }
        else rules.from=here ? views[std::size_t(b)].frame.eye : Vec{};
        const auto& list=rules.step(here ? dir : look,look,here ? altitude : soon ? Fauna::kReady*.9 : 1e9,dt,[&](Vec d, double& h) { return ground.height(b,d,R,h); },sharp);
        // Put down at once, not flown: the ground is still being drawn, and the animals may come with it.
        // Nor do they wait after a flight whose end came before their models: from another world these are asked for on the way, or later.
        herd->settling((seconds-cut_<12 && (share<.97 || seconds-cut_<3)) || (here && seconds-landing.at<kArrival));
        std::vector<Beast> all=here ? list : std::vector<Beast>{};
        if (here && !drove.empty()) { std::erase_if(all,[&](const Beast& o) { return length(o.dir-drove[0].dir)*R<kDroveRoom; }); all.insert(all.end(),drove.begin(),drove.end()); dirty=true; }
        if (here && march.on()) {
            const Beast m=march.beast(seconds); std::erase_if(all,[&](const Beast& o) { const double both=herd->room(o.kind).swung.around*o.size+herd->room(m.kind).calm.around*m.size; return length(o.dir-m.dir)*R<std::max(march.room,both) || length(o.dir-march.land)*R<march.room; }); all.push_back(m);      // the others keep out of its way
            for (auto& s:march.steps) if (!s.pressed && seconds>s.at-March::kAhead) { s.pressed=true; pagePaw(b,planet::latitude(s.place),planet::longitude(s.place),s.heading,s.hind,s.left ? 1 : -1,march.size,++ground.heavy); march.renews.push_back({s.place,seconds+.02,s.at-.03}); march.renews.push_back({s.place,s.at-.12}); }
            for (auto& r:march.renews) if (r.at<=seconds) { r.at=1e30; if (r.due>0) { ground.renewRound(b,r.place,R,.75*march.size,.3,std::max(0.,r.due-seconds)); continue; } if (stones) stones->again(b,r.place,R,.75*march.size); if (grass) grass->again(b,r.place,R,.75*march.size); }
            std::erase_if(march.renews,[](const auto& r) { return r.at>1e29; }); dirty=true;
        }
        listen(b,all); if (settlers.body()==near) std::erase_if(all,[&](const Beast& o) { return settlers.away(near,o.dir*R)<=0; });      // no herd grazes between houses
        all.insert(all.end(),folk.begin(),folk.end()); if (near>=0) herd->pull=extra[std::size_t(near)].gravity, herd->fades=wears(near), herd->carved=march.on() ? march.id : 0, ruts(near,pose_.eye); herd->show(here || !folk.empty() ? near : -1,std::move(all));
        if (!(lean && cosmos.on())) for (int k:fauna->wishes()) pageAnimal(b,k);      // behind the film of the Universe a phone brings only the animals the film leads: another kind took the page 150 MB while it was unpacked and 40 for good
        if (!rules.asks().empty() || seeking) dirty=true;
        return here && !list.empty();
    }
    /// One animal led along a straight line, so that a given foot comes down at a given place and time: for a shot in which it steps down before the lens.
    struct March {
        static constexpr double kAhead=.5;      // seconds a print is asked for before the foot stands: the workers take a third of that
        struct Step { Vec place; double heading, at; bool hind, left, pressed=false; }; struct Renew { Vec place; double at, due=-1; };      // due: when the ground gives way; without it what lies on the ground is asked for
        int kind=-1, leg=-1, body=-1; Vec land, middle; double heading=0, at=0, speed=1, stride=1, phase=0, radius=1, size=1, room=7; std::vector<Step> steps; std::vector<Renew> renews;
        std::uint32_t id=0x7e000001u;      // a new one for every walk: its feet remember nothing of the last
        bool on() const { return kind>=0; }
        /// Everything of it comes later by so many seconds.
        void later(double dt) { at+=dt; for (auto& s:steps) s.at+=dt; for (auto& r:renews) { r.at+=dt; if (r.due>0) r.due+=dt; } }
        Vec way() const { const Vec e=normalize(cross(Vec{0,1,0},land)), n=cross(land,e); return n*std::cos(heading)+e*std::sin(heading); }
        Beast beast(double now) const { const double walked=(now-at)*speed; Beast b; b.id=id; b.led=true; b.kind=kind; b.act=b.was=Deed::Walk; b.size=float(size); b.phase=phase+walked/(stride*size)+64; const Vec w=way(); b.dir=normalize(middle+w*(walked/radius));
            const Vec e=normalize(cross(Vec{0,1,0},b.dir)), n=cross(b.dir,e); b.heading=std::atan2(planet::dot(w,e),planet::dot(w,n)); return b; }
    } march; bool marchStands=false;      // the film stands in the middle of its step, and it with it
    /// A herd whose every step the film gives (world.js: drove()): eleven numbers for each, latitude, longitude, heading in degrees, size, metres gone, what it did, what it does, how far
    /// it has passed from the one to the other, degrees its head is turned to the right and raised, degrees its body is bowed to the right. The feet follow from the metres. The herds of the place keep out of the picture meanwhile.
    std::vector<Beast> drove; std::vector<double> gone_; static constexpr double kDroveRoom=700; static constexpr int kDriven=11;
    bool drive(int kind, const double* p, int n) {
        if (n<=0 || !herd || !herd->dressed(kind)) { drove.clear(); gone_.clear(); dirty=true; return n<=0; }
        const bool fresh=drove.size()!=std::size_t(n) || drove[0].kind!=kind; if (fresh) { drove.assign(std::size_t(n),Beast{}); gone_.assign(std::size_t(n),0); }
        for (int i=0;i<n;++i,p+=kDriven) {
            Beast& b=drove[std::size_t(i)]; b.id=0x7d000001u+std::uint32_t(i); b.led=true; b.kind=kind; b.dir=planet::direction(p[0],p[1]); b.heading=p[2]*kPi/180; b.size=float(p[3]); b.was=Deed(std::clamp(int(p[5]),0,kDeeds-1)); b.act=Deed(std::clamp(int(p[6]),0,kDeeds-1)); b.blend=float(p[7]); b.look=float(-p[8]*kPi/180); b.raise=float(p[9]*kPi/180); b.bend=float(-p[10]*kPi/180);
            const float shade=.9f+.05f*float(i*7%5); b.tint[0]=b.tint[1]=b.tint[2]=shade; const auto of=[&](Deed d) { return d==Deed::Run ? herd->runStride(kind) : herd->stride(kind); }; const double step=(of(b.was)+(of(b.act)-of(b.was))*std::clamp(double(b.blend),0.,1.))*b.size;      // from a walk into a run the step grows with the pose
            b.phase=fresh ? 64+i*.37+p[4]/step : b.phase+(p[4]-gone_[std::size_t(i)])/step; gone_[std::size_t(i)]=p[4];
        }
        return dirty=true;
    }
    bool hold(int kind) { if (!herd) return false; herd->hold(kind); dirty=true; return herd->sharp(kind); }
    /// The walk that ends takes its prints along, or the next one would press the same place twice and sink into it.
    void unmarch() {
        const int b=march.body; if (b<0 || std::none_of(march.steps.begin(),march.steps.end(),[](const auto& s) { return s.pressed; })) return; const double R=march.radius, round=.75*march.size;
        pagePaw(b,0,0,0,0,0,0,++ground.heavy); for (const auto& s:march.steps) if (s.pressed) { ground.renewRound(b,s.place,R,round,.3); if (stones) stones->again(b,s.place,R,round); if (grass) grass->again(b,s.place,R,round); }
    }
    /// after: seconds until the foot stands. Returns whether the animal is here; kind -1 lets it go.
    bool lead(int kind, Vec land, double heading, bool left, double after, double size) {
        unmarch(); const auto id=march.id+1; march={}; march.id=id; dirty=true; if (herd) herd->hold(kind); if (kind<0 || !herd || !herd->dressed(kind)) return kind<0; const int b=course.body(); if (b<0) return false; const double R=space.bodies[std::size_t(b)].radius;
        March m; m.id=id; const auto f=herd->fall(kind,left,false); if (f.leg<0) return false; m.leg=f.leg; m.kind=kind; m.body=b; m.land=normalize(land); m.heading=heading; m.at=seconds+after; m.speed=herd->speed(kind)*size; m.stride=herd->stride(kind); m.phase=f.phase; m.radius=R; m.size=size;
        const Vec w=m.way(), flank=cross(m.land,w); m.middle=m.land-(flank*f.left+w*f.fore)*(size/R);
        // Every step it takes near the place, before and after, leaves its print.
        for (const bool hind:{false,true}) for (const bool side:{false,true}) { const auto g=herd->fall(kind,side,hind); if (g.leg<0) continue; const double period=m.stride*size/m.speed;
            for (int i=-4;i<=6;++i) { const double t=(g.phase-f.phase+i)*period; m.steps.push_back({normalize(m.middle+(flank*(g.left+g.aside)+w*(g.fore+g.ahead-planet::Tracks::sole(hind).middle+m.speed*t/size))*(size/R)),heading,m.at+t,hind,side}); } }
        march=std::move(m); return true;
    }
    /// {seconds until it stands (below zero: since), latitude, longitude, metres over the sphere, normal x y z, 1: it stands}; nothing: nobody is led.
    std::array<double,8> marching() const { std::array<double,8> o{}; Vec at=march.land*march.radius, n=march.land; bool down=false; const bool seen=herd && herd->footing(march.id,march.leg,at,n,down); o={march.at-seconds,planet::latitude(normalize(at)),planet::longitude(normalize(at)),seen ? length(at)-march.radius : 0,n.x,n.y,n.z,down ? 1. : 0.}; return o; }
    bool seeking=false; struct { int body=-1, kind=0; Vec from; } sought; static constexpr double kArrival=15; double cut_=-100; struct { int body=-1; Vec dir; double distance=0, at=-100, tilt=0, heading=0; } landing; struct { int body=-1; double distance=0, at=0, rate=0; } nearing;
    Arrival arrival_; std::optional<Frame> place_; double ahead_=1, aheadLayers_=1; struct { int body=-1; Spot at; double since=-1e9; } hinted_;      // the picture at the end of the flight, how much of its ground and of what stands on it is here; a place that may be chosen next
        // the place a flight ends at
    int packing() const { return herd ? herd->jobs() : 0; }
    // ---- their voices: Habits.h says who begins to call, the page gives it a sound
    std::unordered_map<std::uint32_t,std::uint32_t> called_; std::vector<float> cries_;
    void listen(int body, const std::vector<Beast>& all) {
        std::unordered_map<std::uint32_t,std::uint32_t> now; const auto& f=views[std::size_t(body)].frame; const auto v=camera.view();
        for (const auto& b:all) { now[b.id]=b.cry; const auto was=called_.find(b.id); if (was==called_.end() || was->second==b.cry || !herd->alive(b.kind)) continue;
            double h=0; ground.height(body,b.dir,f.radius,h); const Vec at=b.dir*(f.radius+h); const double metres=length(at-f.eye); if (metres>900 || cries_.size()>=16*kCry) continue; const float3 c=v.transformPoint(f.toScene(at)); const float l=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z); const Room& r=herd->room(b.kind);
            cries_.insert(cries_.end(),{float(r.mass()*b.size*b.size*b.size),float(2*r.calm.around*b.size),float(metres),l>0 ? c.x/l : 0,b.force,b.voice,herd->mouthed(b.kind) ? 1.f : 0.f,float(b.kind),float(b.why),float(at.x-f.eye.x),float(at.y-f.eye.y),float(at.z-f.eye.z)}); }
        called_=std::move(now);
    }
    // ---- the ear (Hearing.h): asked for by a page whose sound is on
    hearing::Land heardLand(int body) { const double R=space.bodies[std::size_t(body)].radius; return {[this,body,R](Vec d, double& h, double& sea) { sea=-1; if (!ground.height(body,d,R,h,extra[std::size_t(body)].sea ? &sea : nullptr)) return false; return true; },
        [this,body](Vec from, Vec way, double far) { double t=-1; for (const auto& l:layers) if (l.get()!=herd) if (const double q=l->solidHit(body,from,way,t>0 ? t : far);q>0) t=q; return t; }}; }
    hearing::Round about_; double heardAt_=-1e9; int heardOn_=-1; Vec heardFrom_; double woods_=0, snowy_=0;
    /// The body; the axes of the camera in those of the body: right, up, back; the eye, m; metres over the ground, metres under water (0: over it), wood round about 0..1, snow 0..1; then, two times a second at most: metres to a roof, how far the nearest water lies below the eye, where the wind blows to, m/s along the axes of the body,
    /// and for eight ways from north to east: metres to a wall, to a slope, how high it is, to the sea; -1: none. Empty over a sphere nobody is near.
    std::vector<double> ear() {
        std::vector<double> o; if (views.empty() || home_<0) return o; const int b=home_; const auto& f=views[std::size_t(b)].frame; const auto v=camera.view(); const double R=space.bodies[std::size_t(b)].radius; if (length(f.eye)-R>2e4) return o;
        if (heardOn_!=b || seconds-heardAt_>2 || (seconds-heardAt_>.5 && length(f.eye-heardFrom_)>4)) { heardAt_=seconds; heardOn_=b; heardFrom_=f.eye; about_=hearing::round(heardLand(b),f.eye,R); const Vec d=normalize(f.eye); std::vector<Boulder> trunks; for (const auto& l:layers) l->stands(b,f.eye,60,3,trunks); double crowns=0; for (const auto& t:trunks) crowns+=.04*t.tall*t.tall; woods_=std::min(crowns/3600,1.);      // GIVEN(crown): a fifth of its height to a side; by the kind of tree
            snowy_=std::max(double(views[std::size_t(b)].air.block.season.x),ground.white(b,d)); }
        o.push_back(b); for (int k=0;k<3;++k) { const Vec a=f.toBodyAxis({v.at(k,0),v.at(k,1),v.at(k,2)}); o.insert(o.end(),{a.x,a.y,a.z}); } o.insert(o.end(),{f.eye.x,f.eye.y,f.eye.z,about_.over,submerged ? std::max(.01,-altitude) : 0,woods_,snowy_,about_.roof,about_.brink});
        { const Vec u=normalize(f.eye), east=normalize(cross(Vec{0,1,0},u)), north=cross(u,east); const double w=rain && rain->host()==b ? rain->now.wind : extra[std::size_t(b)].airy ? extra[std::size_t(b)].wind : 0; const Vec to=east*(.8*w)+north*(-.6*w); o.insert(o.end(),{to.x,to.y,to.z}); }      // the way the rain is blown (Rain.h, drops())
        for (const auto& w:about_.ways) o.insert(o.end(),{w.wall,w.hill,w.high,w.water}); return o; }
    /// Great things that go on sounding, eight numbers each: 1 an aircraft, 2 a train, 3 the last lightning, 4 a tornado, 5 a rocket, 6 a car, 7 the streets round about taken together (where: their middle by loudness; long: dB beside the ear); its number (of a lightning: seconds since it); where from the eye, m, in the axes of the body; metres long; m/s; 0..1: does it burn.
    std::vector<double> sources() {
        std::vector<double> o; if (views.empty() || home_<0) return o; const auto& f=views[std::size_t(home_)].frame; const auto put=[&](int what, double id, Vec d, double size, double speed, double burns) { o.insert(o.end(),{double(what),id,d.x,d.y,d.z,size,speed,burns}); };
        if (traffic && altitude<1.2e4 && space.bodies[std::size_t(home_)].id=="earth") traffic->heard(f.eye,8e3,[&](int what, double id, Vec d, double size, double speed) { if (o.size()<8*24) put(what,id,d,size,speed,1); });
        if (cities && cities->body()==home_ && altitude<2000) cities->heard(f.eye,lean ? 2 : 3,put);
        if (rain && rain->host()==home_) { if (rain->strikeAge()>=0 && rain->strikeAge()<1) put(3,rain->strikeAge(),rain->strikeWay(),1000,0,1); if (rain->twisterAway()>=0) put(4,0,rain->twisterWay(),200,0,1); }
        if (auto* l=spaceport;l && l->body()==home_ && l->can()) { const double t=l->clock(); const auto r=l->rocket(t); const Vec d=r.at-f.eye; if (length(d)<6e4) put(5,0,d,l->length(),0,t>(l->helped() ? 0 : Spaceport::kIgnite) && t<l->lasts()); }
        return o; }
    /// What is between the ear and a place, in metres from the eye along the axes of the body: {how much longer the way over the hills is, metres to a house in the way or -1}.
    std::array<double,2> muffled(Vec at) { if (views.empty() || home_<0) return {0,-1}; const auto& f=views[std::size_t(home_)].frame; const auto q=hearing::between(heardLand(home_),f.eye,f.eye+at,space.bodies[std::size_t(home_)].radius); return {q.over,q.wall}; }
    static constexpr int kCry=12;
    /// Calls that have begun since the last question: kilograms, metres long, metres off, -1 left .. 1 right, force, seconds, 1: with a mouth, its kind, what for (Why of Habits.h), and its place: metres from the eye along the axes of the body (ear()).
    std::vector<float> cries() { return std::exchange(cries_,{}); }
    /// The same of those under water, a line each: file, metres long, metres off, side, what for, its place as of cries(), its voice (src/Call.h) where it is made by numbers.
    std::string seaCries() {
        std::string o; if (!undersea) return o; const auto all=undersea->life().cries(); if (!submerged || views.empty() || dive.body()<0) return o; const auto v=camera.view(); const auto& f=views[std::size_t(dive.body())].frame; char t[160];
        for (const auto& q:all) { const float3 c=v.transformPoint(f.toScene(f.eye+q.at)); const float l=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z); std::snprintf(t,sizeof t,"\t%.3g\t%.4g\t%.2f\t%d\t%.1f,%.1f,%.1f\t",q.length,planet::length(q.at),l>0 ? c.x/l : 0.f,q.why,q.at.x,q.at.y,q.at.z); o+=q.kind->file+t+q.kind->voice+"\n"; }
        return o; }
    /// Herds in sight: kind, count, metres to it, x and y in shares of the page above the highest head, the number of one of them.
    std::vector<float> herds() const {
        std::vector<float> o; if (!fauna || !herd || herd->body()<0 || herd->body()!=fauna->body() || views.empty()) return o;
        const auto& f=views[std::size_t(fauna->body())].frame; const auto v=camera.view(); const double th=std::tan(camera.fovY*.5), asp=double(f.width)/f.height;
        for (const auto& n:fauna->rules.herds()) { const float3 c=v.transformPoint(f.toScene(n.over*(f.radius+n.lift))); if (c.z>=0 || behind(f,n.over*(f.radius+n.lift))) continue;
            o.insert(o.end(),{float(n.kind),float(n.count),float(n.distance),float(.5+.5*(c.x/(-c.z*th*asp)+camera.lensShift.x)),float(.5-.5*(c.y/(-c.z*th)+camera.lensShift.y)),float(n.id)}); }
        return o;
    }

    /// Who is near under water, a line each: name, Latin name, metres, place in the picture (-1: behind), why a made kind is so, 1 when it is of a film, its number for world_follow, 0: it sits.
    std::string swimmers() const {
        std::string o; if (!undersea || !submerged || views.empty()) return o;
        const auto v=camera.view(); const auto& f=views[std::size_t(dive.body())].frame; const double th=std::tan(camera.fovY*.5), asp=double(f.width)/f.height;
        if (leviathans && leviathans->seen().on && leviathans->seen().metres<undersea->sight()*1.5) {      // the largest first
            const auto& q=leviathans->seen(); const float3 c=v.transformPoint(f.toScene(q.at)); const bool ahead=c.z<0; static constexpr const char* names[]{"Громада","Лента","Колокол"};
            o+=std::string(names[q.plan])+"\t\t"+std::to_string(q.metres)+"\t"+std::to_string(ahead ? .5+.5*(c.x/(-c.z*th*asp)+camera.lensShift.x) : -1.)+"\t"+std::to_string(ahead ? .5-.5*(c.y/(-c.z*th)+camera.lensShift.y) : -1.)+"\tГигант больших глубин. Облик нарисован нами, размер выведен моделью из холода и тяжести этой планеты\t0\t"+std::to_string(kGiant)+"\n"; }
        if (drifters && drifters->seen().on && drifters->seen().metres<undersea->sight()*1.5) {
            const auto& q=drifters->seen(); const float3 c=v.transformPoint(f.toScene(q.at)); const bool ahead=c.z<0;
            o+="Поплавок\t\t"+std::to_string(q.metres)+"\t"+std::to_string(ahead ? .5+.5*(c.x/(-c.z*th*asp)+camera.lensShift.x) : -1.)+"\t"+std::to_string(ahead ? .5-.5*(c.y/(-c.z*th)+camera.lensShift.y) : -1.)+"\tЖивой остров: сверху камень, под ним колокол, как у медузы. Кормится светом и планктоном. Облик нарисован нами, размер тоже выбран нами: в холодном море такие крупнее\t0\t"+std::to_string(kFloater)+"\n"; }
        for (const auto& q:undersea->life().seen()) { const float3 c=v.transformPoint(f.toScene(f.eye+q.top)); const bool ahead=c.z<0; const auto& k=*q.kind;
            o+=k.name+"\t"+k.latin+"\t"+std::to_string(q.distance)+"\t"+std::to_string(ahead ? .5+.5*(c.x/(-c.z*th*asp)+camera.lensShift.x) : -1.)+"\t"+std::to_string(ahead ? .5-.5*(c.y/(-c.z*th)+camera.lensShift.y) : -1.)+"\t"+k.line+"\t"+(k.film ? "1" : "0")+"\t"+std::to_string(q.id ? kSwimmer+q.id : 0)+"\n"; }
        return o;
    }
    /// In the air of a giant: a hand turns the eyes there, for there is nothing to pull.
    bool aloft() const { return giant && !course.flying() && !dive.on() && !raft.on() && !craftAt(course.body()) && giant->deep(course.body()) && over<1.5e5*giant->unit(course.body()); }
    /// Metres over the level of 1 bar of a giant, below zero in its depths.
    double brushed=1e300;       // metres to the nearest plant or stone the near plane keeps clear of
    double altitudeOver(int body, Vec dir, double r) const { return giant && space.bodies[std::size_t(body)].look==Body::Giant ? r-space.bodies[std::size_t(body)].radius-giant->level(body,dir) : 0; }
    /// Animals of the walk in sight: kind, number, metres to it, x and y in shares of the page above its head.
    std::vector<float> walkersSeen() const {
        std::vector<float> o; if (!herd || !stroll.on() || views.empty()) return o;
        const auto& f=views[std::size_t(stroll.body())].frame; const auto v=camera.view(); const double th=std::tan(camera.fovY*.5), asp=double(f.width)/f.height;
        for (const auto& b:stroll.beasts()) { double h=0; ground.height(stroll.body(),b.dir,f.radius,h); const Vec top=b.dir*(f.radius+h+herd->tall(b.kind)*b.size*1.06); const float3 c=v.transformPoint(f.toScene(top)); if (c.z>=0 || behind(f,top)) continue;
            o.insert(o.end(),{float(b.kind),float(b.id),float(length(top-f.eye)),float(.5+.5*(c.x/(-c.z*th*asp)+camera.lensShift.x)),float(.5-.5*(c.y/(-c.z*th)+camera.lensShift.y))}); }
        return o;
    }
    // ---- under water
    /// Height of the bed that is loaded there; land and unknown places are above the sea.
    /// What the streets do to grass and stones, and lava that lies on the ground.
    Paving paving() {
        return {[this] { return (cities->changes*4099+cities->lit)+1+(refuge ? refuge->changes*7919 : 0)+(eruptions ? eruptions->changes*104729 : 0)+settledChanges()*1299709; },[this](int body, Vec d) { if (eruptions && eruptions->covers(body,d)) return Paving::Hard; if (refuge && refuge->paved(body,d)) return Paving::Hard; if (body==settlers.body()) return settlers.paved(body,d); return body==cities->body() ? Paving::What(cities->ground(d)) : Paving::Wild; },
            [this](int body, Vec at, double reach, std::vector<Vec>& out) { if (body==cities->body()) cities->lampsNear(at,reach,out); },[this](float* c) { c[0]=cities->lampGlow; c[1]=cities->lampGlow*.70f; c[2]=cities->lampGlow*.40f; },
            [this](int body, Vec d, double& h) { return ground.height(body,d,space.bodies[std::size_t(body)].radius,h); }};
    }
    /// What a foot or a wheel finds at a place: nothing gives way on pavement and under the sea, and the beach is wet.
    planet::Bed bedded(int body, Vec dir, const Paving& town) const {
        auto o=ground.bed(body,dir); if (!o.known) return o; const auto& x=extra[std::size_t(body)]; o.damp=planet::Bed::moist(x.rain,rain && rain->host()==body ? rain->soaked.wet : 0);
        if (x.sea) { double h=0, sea=-1e9; if (ground.height(body,dir,space.bodies[std::size_t(body)].radius,h,&sea)) { if (sea>0) o.sand=o.soil=o.bog=0; else if (sea>-1.5) o.damp=std::max(o.damp,.8); } }
        if (cities && town.what && town.what(body,dir)==Paving::Hard) o.sand=o.soil=o.bog=o.snow=0; return o;
    }
    /// Wind, rain and snow as they work on what has been trodden into the ground.
    Prints::Weather wears(int body) const {
        const auto& x=extra[std::size_t(body)]; Prints::Weather w; if (!x.airy) return w; const bool own=rain && rain->host()==body; const double airy=x.pressure/(287*std::max(x.middleC+273.15,40.)), wind=own ? rain->now.wind : x.wind, falls=own ? rain->now.mmh : 0, white=own ? rain->now.snow : 0;
        w.sand=planet::blown(wind,airy,x.gravity)*(own ? 1-std::min(rain->soaked.wet*2,1.) : 1); w.drift=planet::blown(wind,airy,x.gravity,917); w.rain=falls*(1-white)/3600; w.falls=falls*white*.01/3600; return w;      // fresh snow is ten times as deep as its water
    }
    /// The ruts of the carts of a settlement, a piece for every half metre each of them has gone, near the eye alone.
    void ruts(int body, Vec eye) {
        if (!prints || !herd || settlers.body()!=body || herd->body()!=body) return; const double R=space.bodies[std::size_t(body)].radius; const auto& c=settlers.haul().cart(); static const Paving town=paving();
        for (const auto& w:settlers.haul().all()) {
            const bool wheels=w.kind==Haul::Carry::Wheels || w.kind==Haul::Carry::Hoops, runners=w.kind==Haul::Carry::Skids; if (w.level || w.lift>.3 || w.out<.9 || !(wheels || runners) || (c.known && wheels && !c.wheels)) continue;
            const Vec at=settlers.over(w.x,w.z); if (length(at*R-eye*(R/length(eye)))>Prints::kFar*.6) { rolled_.erase(w.id); continue; } const auto [was,first]=rolled_.try_emplace(w.id,at); const Vec gone=at-was->second; const double far=length(gone)*R; if (first) continue; if (far>3) { was->second=at; continue; } if (far<.5) continue; const Vec way=normalize(gone), side=cross(at,way);
            // GIVEN(cart-untold): a cart nobody has reckoned weighs 300 kg on wheels of 80 cm; by src/CartOf.h for every people.
            const double kg=c.known ? c.tareKg+c.loadKg*w.load : 300*w.size, tall=c.known && c.wheelM>0 ? c.wheelM : .4*w.size, rim=.07+.03*tall, aside=w.kind==Haul::Carry::Hoops ? 0 : c.known ? c.wideM/2+.035+.05*tall : .55*w.size; const auto on=bedded(body,at,town); if (!on.known) continue;
            const double push=kg*extra[std::size_t(body)].gravity/std::max(1,wheels ? c.known ? c.wheels : 2 : 2), deep=wheels ? on.rolls(push,rim,2*tall) : on.sinks(push,rim*(c.known ? c.longM : 1.6),rim/2);
            for (const double s:{-1.,1.}) { prints->add(normalize(at-way*(far/2/R)+side*(s*aside/R)),way,R,far*.5+.16,rim*.5*Prints::kLoose,on.keeps(std::min(deep,tall*.5),rim*.5),on.runs(),false); if (aside==0) break; } was->second=at;
        }
    }
    std::unordered_map<std::uint32_t,Vec> rolled_;
    /// Land below the level of the sea that no sea reaches, as Death Valley.
    bool sunken(int body, Vec dir) const { double h=0, sea=0; return extra[std::size_t(body)].sea && ground.height(body,dir,space.bodies[std::size_t(body)].radius,h,&sea) && h<0 && sea<0; }
    /// As bedAt(), but sunken land counts as a shore: for whoever asks whether there is water.
    double brinkAt(int body, Vec dir) const { const double h=bedAt(body,dir); return h<0 && sunken(body,dir) ? 1 : h; }
    /// How high the bed may lie for a way under water.
    double shallow(int body) const { return (surge && body==surge->body()) || body==ground.wading ? Dive::kThin : Dive::kShallow; }
    double bedAt(int body, Vec dir) const { double h=0; if (Ground::Pool p; body==ground.wading && pool(body,dir,p)) return p.bed-ground.tide; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) ? h-stands_(body) : 0; }
    // ---- rivers and lakes over the sea. The free camera counts its heights from their level while it is in one or low over it: Ground::wading, Ground::tide.
    /// Metres the water of the free camera stands over the radius of a body; 0: that of its sea.
    double stands_(int body) const { return body>=0 && body==ground.wading ? ground.tide : 0; }
    bool pool(int body, Vec dir, Ground::Pool& p) const { return ground.pool(body,dir,space.bodies[std::size_t(body)].radius,p); }
    static constexpr double kWade=60, kBankside=2.5;      // m over a river where the camera takes its level and lets it go; how high a bank still belongs to it
    /// Takes the level of the river or the lake under an eye `high` metres over the radius, or lets it go. In the water, and just over it, the eye goes with the water where that runs down.
    void wade(int body, Vec dir, double high) {
        const auto let=[&] { if (ground.wading<0) return; if (dive.on() && dive.body()==ground.wading) dive.rebase(ground.tide); ground.wading=-1; ground.tide=0; ground.beneath=false; if (sea) sea->brook(false); inhabit(); dirty=true; };
        if (body<0 || !undersea || !extra[std::size_t(body)].sea || aged>=0 || (surge && body==surge->body()) || (skytown && body==skytown->body())) { let(); return; }
        if (ground.wading>=0 && ground.wading!=body) let();
        const bool on=ground.wading==body; Ground::Pool p; const bool here=pool(body,dir,p) && p.deep()>(on ? -kBankside : 0) && high-p.level<(on ? kWade*1.3 : kWade);
        if (!here) { if (on && dive.on() && !dive.air()) return; let(); return; }      // a tile on its way does not empty a river
        const double by=ground.tide-p.level; ground.tide=p.level; if (!on) { ground.wading=body; undersea->life().none(); }
        if (dive.on() && dive.body()==body && (!on || dive.height()>1.5)) dive.rebase(by);
    }
    /// What lives in the seas of a body: lines of SeaKinds.h; Earth has its own list.
    /// The top of the floe or the berg over a place, -1e9 where the water is open.
    double iceTop(int body, Vec dir) const { double h=-1e9; if (body!=seaOf) return h; if (pack && !pack->top(dir,h)) h=-1e9; if (drifters) h=std::max(h,drifters->top(dir)); return bergs ? std::max(h,bergs->top(dir)) : h; }
    /// For the free camera: floes and bergs from above are ground, under the water it is the bed.
    double under(int body, Vec dir) const {
        const double bed=bedAt(body,dir); return dive.air() ? std::max(bed,iceTop(body,dir)) : bed;
    }
    /// No way through floating ice: off the walls of a berg, and down from the lower side of a floe.
    Vec outOfIce(int body, Vec place) const {
        if (settlement) place=settlement->outOfWalls(body,place,.22);      // the machine of the small folk: its walls, inside and outside
        if (body!=seaOf) return place;
        if (bergs) place=bergs->push(place,.5);
        if (drifters) place=drifters->push(place,1);
        const double R=space.bodies[std::size_t(body)].radius, r=length(place); double low=0; const Vec dir=place*(1/r);
        if (floes && r<R && floes->low(dir,R,low) && r-R>low-.35) place=dir*(R+low-.35);
        return place;
    }
    void lives(int body, const std::string& text) { extra[std::size_t(body)].life=text; if (body==seaOf) inhabit(); }
    void surface(int body, int w, int h, const std::uint8_t* t, double scale, double low) {
        auto& x=extra[std::size_t(body)]; x.sst.assign(t,t+w*h); x.sstWidth=w; x.sstScale=scale; x.sstLow=low; if (body==seaOf) inhabit();
    }
    void inhabit() {
        if (!undersea || seaOf<0) return;
        const auto& x=extra[std::size_t(seaOf)]; undersea->set(seaOf,x.coldC,x.middleC);
        if (x.id=="earth") undersea->life().earth(); else if (!x.life.empty()) undersea->life().computed(x.life); else undersea->life().none();
        if (x.sstWidth) undersea->temperatures(x.sstWidth,int(x.sst.size())/x.sstWidth,x.sst.data(),x.sstScale,x.sstLow);
        std::uint32_t seed=0; const bool swims=wild(x,seed); if (leviathans) leviathans->set(seaOf,0,swims ? planet::Leviathan::of({x.gravity,x.middleC,seed}) : std::vector<planet::Leviathan::Kind>{});
        planet::Drifter::Kind k; if (drifters) drifters->set(seaOf,swims && planet::Drifter::of({x.gravity,x.middleC,seed},k) ? std::optional(k) : std::nullopt);
    }
    /// Where the giants of the deep (planet/Leviathan.h) and the floaters (planet/Drifter.h) live: where the model gives the seas of a planet swimming animals. seed: a number of the planet's own. Not on the Earth, whose animals are real, nor where a film says who lives there.
    static bool wild(const Extra& x, std::uint32_t& seed) {
        if (x.id=="earth" || x.bygone) return false; bool swims=false; std::istringstream lines(x.life);
        for (std::string l;std::getline(lines,l);) {
            if (l.starts_with("kind ")) { std::istringstream all(l), in(l); std::string part[4], word, file; for (auto& p:part) std::getline(all,p,'|'); if (part[3]=="1") return false; double q=0; int way=5; if (in>>word>>file>>q>>q>>q>>way) swims|=way<4; continue; }      // SeaKinds.h: those that swim, the last word tells of a film
            std::istringstream in(l); std::string word, plan, id; double share=0; if (in>>word>>plan>>id>>share && word=="body" && share>=100) for (const char* p:{"plan_finned","plan_tentacled","plan_radial","plan_flippered"}) swims|=plan==p; }
        seed=0; for (char c:x.id) seed=seed*131+std::uint8_t(c); return swims;
    }
    // ---- the free camera (Dive.h): over land and sea and under water
    /// The camera of the last frame in the axes of the body it is at: whoever takes over starts from here, so nothing jumps.
    struct Pose { int body=-1; Vec eye; Axes look; } pose_;
    /// What comes after the way up from the depth: 1 the overview, 2 a flight.
    struct After { int what=0, body=0; std::optional<Spot> spot; } after_;
    double mask_=0;             // 0..1: a mask shows more to the sides than the lens over the ground
    static constexpr double kAbove=3, kHigh=2e4;      // m: where the way to the surface ends; from here down the keys fly where the camera looks
    static constexpr double kNearSea=25, kLeave=40;     // m over the water: from here down the wheel is the free camera's, from here up the circling one's
    /// How high the water stands at a place now, over the still sea: what the free camera floats on and goes under.
    double waterAt(int body, Vec dir, double height) const {
        const double giant=billow(body,dir)*(1-smooth((height-kNearSea)/60)); return std::max(ripplesAt(body,dir,height),giant);
    }
    /// Metres of a giant wave (Surge.h) over the still sea; 0: none stands here.
    double billow(int body, Vec dir) const { return surge && body==surge->body() ? surge->heightAt(dir,jd) : 0; }
    static double smooth(double t) { t=clampd(t,0,1); return t*t*(3-2*t); }
    double ripplesAt(int body, Vec dir, double height) const {
        if (!sea || body==ground.wading || seaOf!=body || !(std::fabs(height)<30)) return 0;
        const double h=sea->waveAt(dir*space.bodies[std::size_t(body)].radius); return std::isfinite(h) ? clampd(h,-25,25) : 0;
    }
    // ---- whirlpools (Whirl.h). The free camera counts its height from the water at hand, so over the pit of one it goes down with the surface.
    double pitAt(int body, Vec dir) const { return whirl.on() && whirl.body==body ? whirl.heightAt(dir) : 0; }
    /// Of the free camera's own height, and of the waves its eye rides on: metres over the still sea.
    double over_sea(double h) const { if (dive.body()==ground.wading) return h+ground.tide; return dive.dry() ? h : Vortex::eye(pitAt(dive.body(),dive.direction()),whirl.pool.place().core,dive.bed(),h); }
    Vec diver() const { return dive.direction()*(space.bodies[std::size_t(dive.body())].radius+over_sea(dive.height())); }
    using Vortex=planet::Vortex2D;
    /// The one next to the eye turns, the others are not there: from where one sees two of them, neither is more than a dot.
    void spin(int body, Vec eye, double dt) {
        const auto* all=body<0 || aged>=0 || (era.on && !era.today) || !extra[std::size_t(body)].sea ? nullptr : body==earth ? &planet::earthVortices() : vortices.contains(body) ? &vortices.at(body) : nullptr; const double R=body<0 ? 1 : space.bodies[std::size_t(body)].radius; const planet::VortexPlace* to=nullptr;
        if (all) { double best=1e300; for (const auto& p:*all) if (const double d=length(planet::direction(p.lat,p.lon)*R-eye); d<best && d<p.core*5000+3e4) { best=d; to=&p; } }
        if (!to) { whirl.clear(); return; }
        double bed=0; const Vec at=planet::direction(to->lat,to->lon); if (!ground.lie(body,at,R,bed,R)) { whirl.clear(); return; }
        // Finer ground comes and the bed is another: the pit follows when that is much, and not by jumps from frame to frame.
        if (!whirl.on() || whirl.body!=body || whirlName!=to->id) { whirl.set(body,R,*to,extra[std::size_t(body)].gravity,-bed); whirlBed=bed; whirlName=to->id; }
        else if (std::fabs(bed-whirlBed)>.01) { whirlBed+=(bed-whirlBed)*(1-std::exp(-dt*2)); whirl.set(body,R,*to,extra[std::size_t(body)].gravity,-whirlBed); }
        whirl.run(dt);
    }
    std::string whirlName;
    double ceiling(int i) const { return std::min(kHigh,space.bodies[std::size_t(i)].radius*.25); }
    /// The bed for the free camera. Where nothing is loaded yet, what was last known: the height of a sphere would throw it kilometres up.
    /// Floes and bergs from above are ground; under the water it is the bed.
    double solidAt(int body, Vec dir) const {
        const double R=space.bodies[std::size_t(body)].radius; const bool sea=extra[std::size_t(body)].sea; double h=0;
        if (body==ground.wading) {
            if (Ground::Pool p; pool(body,dir,p)) return Dive::shore(p.bed-ground.tide,Dive::kThin);
            return ground.lie(body,dir,R,h,R+ground.tide+dive.height()+.2) ? h-ground.tide : dive.bed();
        }
        if (settlement && settlement->floor(body,planet::normalize(dir)*(R+dive.height()),h)) return h;
        if (!ground.lie(body,dir,R,h,R+dive.height()+.2)) h=dive.bed();
        if (sea && !sunken(body,dir)) h=undersea ? Dive::shore(h,shallow(body)) : std::max(h,0.0);
        if (sea && !dive.air()) return h-billow(body,dir);          // heights are told from the water that carries the eye: in a giant wave the bed is as much deeper
        return std::max(h,iceTop(body,dir));
    }
    /// Lets the free camera go from where the eye is. False: no ground known there, a flight, another age.
    /// Not while it is on its way down to a named place: a key pressed there would leave it over the water for good.
    bool loose() {
        if (dive.on()) return true;
        if (inTown(pose_.body,4500)) { board(false); return dirty=true; }
        const int i=pose_.body; if (i<0 || course.flying() || later.on || fall.on() || aged>=0 || !extra[std::size_t(i)].globe) return false;
        const double R=space.bodies[std::size_t(i)].radius, r=length(pose_.eye); const Vec up=pose_.eye*(1/r), to=pose_.look.z*-1; double bed=0;
        if (r-R>ceiling(i)*1.5 || !ground.lie(i,up,R,bed,r)) return false;
        const Vec east=std::fabs(up.y)>.999999 ? Vec{0,0,1} : normalize(cross(Vec{0,1,0},up)), north=cross(up,east), level=cross(up,pose_.look.x);
        later.on=false; after_={}; if (foot.on()) { renew(true); foot.leave(); }
        const bool wet=extra[std::size_t(i)].sea && !sunken(i,up); wade(i,up,r-R);
        if (i==ground.wading) { dive.start(i,up,r-R-ground.tide,std::atan2(dot(level,east),dot(level,north)),std::asin(clampd(dot(to,up),-1,1)),true,solidAt(i,up)); return dirty=true; }
        const double bottom=wet && !undersea ? std::max(bed,0.0) : bed; dive.start(i,up,wet ? Vortex::set(pitAt(i,up),whirl.pool.place().core,bottom,r-R) : r-R,std::atan2(dot(level,east),dot(level,north)),std::asin(clampd(dot(to,up),-1,1)),wet,bottom); return dirty=true;
    }
    // ---- along with one animal
    Follow follow; std::uint32_t told_=0; double peeked_=0; bool hidden_=false; struct { double at=-1e9, x=NAN, y=NAN; } reached_;      // told_: who is gone, to be told once; reached_: when the wheel last went inwards, and where the pointer was as it took hold
    /// The animal under a point of the page, 0: none. slack: how far beside it one may press, in shares of the height of the page.
    std::uint32_t beastAt(double x, double y, double slack) const {
        if (const auto s=seaAt(x,y,slack)) return s;
        if (!herd || !fauna || pose_.body<0 || herd->body()!=pose_.body || course.flying() || housed() || fall.on() || submerged || views.empty() || !dev->framebufferHeight()) return 0;
        const Vec by=aim(x,y); const Axes& a=pose_.look; const Vec d=normalize(a.x*by.x+a.y*by.y-a.z*by.z); const auto hit=herd->struck(pose_.body,pose_.eye,d,Fauna::kFar,slack*2*std::tan(camera.fovY*.5));
        if (!hit.id || fauna->rules.about(hit.id).kind<0) return 0;
        Vec at; double r=1; return herd->where(hit.id,at,r) && !behind(views[std::size_t(pose_.body)].frame,at+normalize(at)*(r*.4)) ? hit.id : 0;
    }
    std::string beastSide(std::uint32_t id) const { Told o; if (herd) herd->side(id,o); return o.json(); }
    double apart(int body) const { const int b=pose_.body; return b<0 || craftAt(b) || body<0 || std::size_t(body)>=space.bodies.size() ? 0 : length(space.place(body,jd)-space.place(b,jd)); }
    /// What is under a point of the page, whatever it is but an animal: the numbers it was made from (Told.h), empty: only the sky, or nothing that can say so. The nearest thing counts;
    /// one that hides what is behind it and cannot tell of itself is named by its layer.
    std::string toldAt(double x, double y) const {
        const int b=pose_.body; if (b<0 || course.flying() || housed() || views.empty() || !dev->framebufferHeight() || craftAt(b)) return {}; const auto i=std::size_t(b);
        const Vec by=aim(x,y), eye=pose_.eye; const Axes& a=pose_.look; const Vec d=normalize(a.x*by.x+a.y*by.y-a.z*by.z); const double R=space.bodies[i].radius, high=length(eye)-R; Told out; double best=std::max(4000.,high*4), depth=0; bool wet=false;
        const auto& look=space.bodies[i]; const bool hard=look.look==Body::Globe || look.look==Body::Rock;
        if (hard) if (const double t=groundAlong(b,eye,d,wet,depth);t>0) { best=t; out=Told(wet ? "water" : "ground"); const Vec at=eye+d*t, up=normalize(at); double h=0, sea=0; if (ground.height(b,up,R,h,&sea)) out.number("height",wet ? h+std::max(sea,0.) : h);
            out.number("deep",wet ? depth : NAN).number("mire",ground.mire(b,up)).number("white",std::max(double(views[i].air.block.season.x),ground.white(b,up))); Ground::Pool pool; const bool fresh=ground.pool(b,up,R,pool) && pool.deep()>0; out.yes("fresh",wet && fresh);
            if (wet) { const auto w=ground.waters(b,up); if (w.sight>0) out.number("sight",w.sight).number("silt",w.silt).number("algae",w.algae).number("peat",w.peat); if (fresh) if (const double m=ground.murk(b,up);m>=0) out.number("murk",m); }
            else { const double r=std::max(2.,t*.004); const Vec e=normalize(cross(std::fabs(up.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},up)), n=cross(up,e); const auto lies=[&](Vec q) { double v=h; ground.height(b,normalize(up+q*(r/R)),R,v); return v; }; out.number("slope",std::atan(std::hypot(lies(e)-lies(e*-1),lies(n)-lies(n*-1))/(2*r))*180/planet::kPi); }
            settlers.ground(b,up,out); if (cities && b==earth) if (const int g=cities->ground(up)) out.text("town",g==1 ? "hard" : g==2 ? "lawn" : "park"); }
        for (const auto& l:layers) { if (l.get()==herd) continue; Told own; if (const double t=l->told(b,eye,d,best,own);t>0 && t<best) { best=t; out=std::move(own); } if (l.get()==settlers.abodes) continue; if (const double t=l->solidHit(b,eye,d,best);t>0 && t<best-.05) { best=t; out=Told("made"); out.text("layer",l->name()); } }
        if (herd && herd->body()==b) if (const auto hit=herd->struck(b,eye,d,best,.024*std::tan(camera.fovY*.5)); hit.id && hit.way<best) if (Told own=toldOf(hit.id); !own.empty()) { best=hit.way; out=std::move(own); herd->drawn(hit.id,out); }
        if (Told own; true) if (const double t=settlers.told(b,eye,d,best,[&](Vec q) { double h=0; return ground.height(b,q,R,h) ? h : NAN; },own);t>0 && t<best) { best=t; out=std::move(own); }
        if (out.empty()) {      // the sky, from under it
            if (!hard || submerged || high>3e4 || dot(d,normalize(eye))<=0) return {}; const float3 sun=views[i].frame.sun; out=Told("sky"); const Vec to=views[i].frame.toBodyAxis(sun); out.number("body",b).number("star",std::asin(std::clamp(dot(to,normalize(eye)),-1.,1.))*180/planet::kPi).yes("air",extra[i].airy); return out.json(); }
        const Vec at=normalize(eye+d*best); out.number("body",b).number("lat",planet::latitude(at)).number("lon",planet::longitude(at)).number("metres",best); return out.json();
    }
    /// One who lives in a settlement or works at a place, by the number of its Beast; empty: an animal of the wild, or nobody.
    Told toldOf(std::uint32_t id) const { Told o; if (id>=Clinkers::kFirst && id<Dwellers::kFirst) return Told("clinker"); if (settlers.body()==pose_.body && settlers.person(id,o)) o.number("id",id); return o; }
    std::string toldBeast(std::uint32_t id) const { return toldOf(id).json(); }
    /// Metres along a ray to the ground or the water that is drawn there, below zero: past the body. deep: of the water.
    double groundAlong(int body, Vec eye, Vec dir, bool& wet, double& deep) const {
        const double R=space.bodies[std::size_t(body)].radius; wet=false; deep=0; if (ground.folds(body)) { Ground::Hit hit; return ground.cast(body,eye,dir,length(eye)+R*2,hit) ? hit.way : -1; }
        const bool sea=extra[std::size_t(body)].sea; const auto over=[&](double t, bool& w, double& dp) { const Vec p=eye+dir*t, u=normalize(p); double h=0, s=0; w=false; dp=0; if (!ground.height(body,u,R,h,&s)) h=0; else { if (sea && s>0) { h+=s; dp=s; w=true; } else if (Ground::Pool q; ground.pool(body,u,R,q) && q.deep()>.02) { h=q.level; dp=q.deep(); w=true; } } return length(p)-R-h; };
        const double along=-dot(eye,dir), top=R*1.004+3e4, o=dot(eye,eye)-along*along; if (o>top*top) return -1; const double half=std::sqrt(top*top-o); double t=std::max(0.,along-half), was=t; const double end=along+half; if (end<0) return -1; bool w=false; double dp=0;
        for (int k=0;k<600 && t<end;++k) { const double h=over(t,w,dp); if (h<=0) { double lo=was, hi=t; for (int j=0;j<30;++j) { const double m=(lo+hi)/2; (over(m,w,dp)>0 ? lo : hi)=m; } over(hi,w,dp); wet=w; deep=dp; return hi; } was=t; t+=std::max({h*.35,.05,t*.002}); }
        return -1;
    }
    int gaitOf(std::uint32_t id) const { return herd ? herd->gaitOf(id) : 0; }
    Fauna::About beastOf(std::uint32_t id) const { return fauna ? fauna->rules.about(id) : Fauna::About{}; }
    double awayFrom(std::uint32_t id) const { Vec at; double r=0; return herd && herd->where(id,at,r) ? length(pose_.eye-at) : 0; }
    /// False: nobody of that number is in the picture, or the camera is somewhere animals are not followed.
    bool followed(std::uint32_t id) {
        if (ofSea(id)) return tracked(id); const int i=pose_.body; Follow::Target t; if (follow.on() && follow.id()==id) return true;
        if (!herd || !fauna || i<0 || herd->body()!=i || course.flying() || housed() || fall.on() || submerged || raft.on() || beside() || fauna->rules.about(id).kind<0 || !herd->where(id,t.middle,t.radius)) return false;
        hold(); if (course.body()!=i) return false;
        course.take(worlds,i,pose_.eye,pose_.look); later.on=false; landing.body=-1; told_=0; hidden_=false; const auto kind=fauna->rules.about(id).kind;
        follow.start(i,id,t,pose_.eye,pose_.look,std::tan(camera.fovY*.5),fauna->rules.kind(kind).flies()); herd->watch(id); reached_={}; return dirty=true;
    }
    /// Those of the water and on it are no beasts of the herds: a giant of the deep, a floater, or whoever swims there (SeaLife.h).
    static constexpr double kGiantRoom=16;       // metres to the skin of a giant; nearer it makes room (LeviathanWay::yield)
    static constexpr std::uint32_t kGiant=0xf0000001, kFloater=0xf0000002, kSwimmer=0xf1000000;
    static bool ofSea(std::uint32_t id) { return id>=0xf0000000; }
    bool seaWhere(std::uint32_t id, Follow::Target& t) const {
        if (id==kGiant) { double thick=0; if (!leviathans || !leviathans->where(t.middle,t.radius,thick)) return false; t.near=thick+kGiantRoom+4; t.sight=undersea ? undersea->sight() : 0; return true; }
        if (id==kFloater) return drifters && drifters->where(follow.on() ? follow.middle() : swim_.on() ? swim_.middle() : pose_.eye,t.middle,t.radius);
        if (id<kSwimmer || !undersea) return false; const auto o=undersea->life().find(id-kSwimmer); if (!o) return false; t.middle=o->at; t.radius=std::max(o->radius,.02);
        const Vec up=normalize(o->at), e=normalize(cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)); t.heading=std::atan2(dot(o->ahead,e),dot(o->ahead,cross(up,e))); return true;
    }
    /// The one of the water under a point of the page, 0: none.
    std::uint32_t seaAt(double x, double y, double slack) const {
        if (pose_.body<0 || course.flying() || views.empty() || !dev->framebufferHeight()) return 0; const Vec by=aim(x,y); const Axes& a=pose_.look; const Vec d=normalize(a.x*by.x+a.y*by.y-a.z*by.z); slack*=2*std::tan(camera.fovY*.5);
        const auto hit=[&](std::uint32_t id, double part) { Follow::Target t; if (!seaWhere(id,t)) return false; const Vec to=t.middle-pose_.eye; const double way=dot(to,d); return way>0 && std::sqrt(std::max(dot(to,to)-way*way,0.))<t.radius*part+way*slack; };
        if (!submerged) return drifters && drifters->host()==pose_.body && !housed() && hit(kFloater,.9) ? kFloater : 0;
        if (undersea) if (const auto n=undersea->life().struck(pose_.eye,d,undersea->sight(),slack)) return kSwimmer+n;
        return hit(kGiant,.35) ? kGiant : hit(kFloater,.9) ? kFloater : 0;
    }
    /// {name, latin, line, film, file, act, count}, as those of the herds are told by their row; empty: not here.
    std::string seaOf_(std::uint32_t id) const {
        Follow::Target t; if (!seaWhere(id,t)) return {}; Told o("sea"); o.number("size",2*t.radius).number("distance",length(pose_.eye-t.middle)); if (id==kGiant) return o.text("file","giant").number("plan",leviathans->seen().plan).json();
        if (id==kFloater) return o.text("file","floater").number("state",int(drifters->seen().state)).number("count",drifters->seen().count).json();
        const auto q=*undersea->life().find(id-kSwimmer); return o.text("file",q.kind->file).text("name",q.kind->name).text("latin",q.kind->latin).text("line",q.kind->line).yes("film",q.kind->film).number("count",q.many).number("state",q.doing).json();
    }
    /// Under water the camera is the diver's: Follow.h says where it is, the diver is put there. It stays under the surface and over the bed.
    Follow swim_;
    bool tracked(std::uint32_t id) {
        const int i=pose_.body; Follow::Target t; if ((swim_.on() && swim_.id()==id) || (follow.on() && follow.id()==id)) return true; if (i<0 || course.flying() || housed() || !seaWhere(id,t)) return false;
        if (!dive.on()) { if (submerged || raft.on() || beside()) return false; hold(); if (course.body()!=i) return false; course.take(worlds,i,pose_.eye,pose_.look); later.on=false; landing.body=-1; told_=0; hidden_=false; follow.start(i,id,t,pose_.eye,pose_.look,std::tan(camera.fovY*.5),false); reached_={}; return dirty=true; }
        if (!submerged) return false; entry.on=false; crawl_.leave(); told_=0; swim_.start(i,id,t,pose_.eye,pose_.look,std::tan(camera.fovY*.5),true); return dirty=true;
    }
    void swims(double dt) {
        const int i=swim_.body(); if (!dive.on() || dive.body()!=i || dive.air()) { unswim(); return; }
        const double R=space.bodies[std::size_t(i)].radius; Follow::Target t; const bool seen=seaWhere(swim_.id(),t); if (undersea) undersea->life().trust(swim_.id()>=kSwimmer ? swim_.id()-kSwimmer : 0);
        if (swim_.id()==kGiant && seen) { leviathans->watch(true); t.fur=kGiantRoom; t.skin.any=leviathans->beside(swim_.eye(),t.skin.at,t.skin.out); }
        swim_.step(dt,seen ? &t : nullptr,[&](Vec d, double& h) { if (!floorAt(i,d,R,h)) return false; h+=R; return true; });
        if (swim_.lost()) { told_=swim_.id(); unswim(); return; }
        const Vec eye=swim_.eye(), up=normalize(eye); dive.place(up,std::min(length(eye)-R,-.6)); dive.face(swim_.axes().z*-1); const auto a=dive.axes(); pose_={i,dive.eye(R),{a.right,a.up,a.back}}; dirty=true;
    }
    void unswim() { swim_.leave(); if (leviathans) leviathans->watch(false); if (undersea) undersea->life().trust(0); }
    /// One frame of it. Whatever else takes the camera ends it; an animal that is gone leaves the camera where it is.
    void trail(double dt) {
        const int i=follow.body(); if (course.flying() || course.body()!=i || housed() || fall.on() || dive.on() || foot.on() || raft.on() || (!herd && !ofSea(follow.id()))) { follow.leave(); return; }
        const double R=space.bodies[std::size_t(i)].radius; Follow::Target t; const bool wet=ofSea(follow.id()), seen=wet ? seaWhere(follow.id(),t) : herd->body()==i && herd->where(follow.id(),t.middle,t.radius);
        if (!wet) herd->watch(follow.id()); if (seen && !wet) { t.heading=herd->heading(follow.id()); t.held=herd->grabbed(t.grip); t.fur=herd->coat(follow.id()); if (follow.close()) t.skin.any=herd->beside(follow.eye(),t.skin.at,t.skin.out,t.skin.metres); }
        if (seconds-peeked_>.25 && seen && std::size_t(i)<views.size()) { peeked_=seconds; hidden_=behind(views[std::size_t(i)].frame,t.middle+normalize(t.middle)*(t.radius*.4)); }
        follow.step(dt,seen ? &t : nullptr,[&](Vec d, double& h) { if (!floorAt(i,d,R,h)) return false; h=R+(extra[std::size_t(i)].sea ? std::max(h,0.) : h); return true; },hidden_ && seen);
        pose_={i,follow.eye(),follow.axes()}; dirty=true;
        if (follow.lost()) { told_=follow.id(); hold(); course.step(worlds,0); }
    }
    // ---- over and among the blocks of rings
    RingEye raft;
    RingEye::Band bandOf(int body) const { Rings::Band b; return rings && rings->band(body,b) ? RingEye::Band{b.inner,b.outer} : RingEye::Band{}; }
    double ringOpen(int body, Vec p) const { return rings ? rings->through(body,p) : 1; }
    double ringGrey(int body) const { const auto& id=space.bodies[std::size_t(body)].id; return id=="saturn" ? .5 : id=="jupiter" ? .16 : .13; }
    /// What the camera there asks about the blocks.
    struct Field {
        const World& of; int body;
        double gap(Vec p) const { return of.rings->closest(body,p).gap; }
        std::pair<Vec,double> out(Vec p) const { const auto n=of.rings->closest(body,p); const Vec d=p-n.at; const double l=length(d); return {l>0 ? d*(1/l) : Vec{0,1,0},n.radius>0 ? n.gap : 1e9}; }
        void keep(RingEye::Block& b) const { const auto n=of.rings->closest(body,b.at,b.radius*.7); if (n.radius>0 && length(n.at-b.at)<b.radius) b={n.at,n.radius}; }
        double meet(Vec p, Vec d, double most, RingEye::Block& b) const { const auto n=of.rings->hit(body,p,d,most); b={n.at,n.radius}; return n.gap; }
        bool aim(Vec p, double reach, Vec& at) const { return of.rings->dense(body,p,reach,at); }
        RingEye::Block near(Vec p) const { for (const double least:{.5,.15,.05}) if (const auto n=of.rings->pick(body,p,least);n.radius>0) return {n.at,n.radius}; return {}; }
    };
    /// A look through the page (tangents from the middle of the lens) in the axes of the body at hand.
    Vec gazeAt(double x, double y) const { return normalize(pose_.look.x*x+pose_.look.y*y-pose_.look.z); }
    /// The camera of the rings takes over, eye and picture as they are, when the look meets them before the planet. A place among the blocks leads there too.
    bool board(Vec d, bool any=false) {
        if (raft.on()) return true;
        if (!rings || pose_.body<0 || course.flying() || fall.on() || dive.on() || foot.on() || aged>=0 || craftAt(course.body())) return false;
        const Body& b=space.bodies[std::size_t(pose_.body)]; const int host=b.stands ? b.parent : pose_.body; if (!rings->has(host)) return false;
        const Vec eye=b.stands ? b.stand+pose_.eye : pose_.eye; const double R=space.bodies[std::size_t(host)].radius;
        if (length(eye)>R*60 || (!any && !b.stands && RingEye::ahead(bandOf(host),R,eye,d)>1e29)) return false;
        const Axes& a=pose_.look; course.take(worlds,host,eye,a); raft.start(host,eye,{a.x,a.y,a.z}); pose_={host,eye,a}; later.on=false; return dirty=true;
    }
    // ---- what a link has to say where there is no latitude; angles in degrees
    /// 1: round a craft, in its own axes: latitude, longitude, distance (m), tilt, heading. 2: over the rings: km from the axis, m over their plane, longitude,
    /// heading from the way outwards (so it stays while the ring carries the camera on), pitch, over 90 with the head down. 0: a latitude tells it all.
    int placing(double* o) const {
        if (raft.on()) {
            const Vec e=raft.eye(); const double lon=std::atan2(e.z,e.x);
            const auto t=raft.axes(); const double up=std::asin(clampd(-t.back.y,-1,1)); const bool down=t.up.y<0;
            o[0]=std::hypot(e.x,e.z)/1000; o[1]=e.y; o[2]=lon*180/kPi; o[3]=std::remainder(raft.heading()+lon+(down ? kPi : 0),2*kPi)*180/kPi; o[4]=(down ? kPi-up : up)*180/kPi; return 2;
        }
        if (!craftAt(course.body()) || course.flying()) return 0;
        const Spot at=course.spot(); const Vec d=normalize(at.direction);
        o[0]=planet::latitude(d); o[1]=planet::longitude(d); o[2]=at.distance; o[3]=at.tilt*180/kPi; o[4]=at.heading*180/kPi; return 1;
    }
    /// The camera stands there at once. False: it is not beside that craft yet, or these rings are not ready.
    bool place(int kind, const double* q) {
        for (int i=0;i<5;++i) if (!std::isfinite(q[i])) return false;
        if (kind==1) {
            if (!craftAt(course.body()) || course.flying() || q[2]<=0) return false;
            go(course.body(),{planet::direction(q[0],q[1]),q[2],q[4]*kPi/180,clampd(q[3],0,180)*kPi/180},false); return true;
        }
        const int host=course.body()>=0 && space.bodies[std::size_t(course.body())].stands ? space.bodies[std::size_t(course.body())].parent : course.body();
        if (kind!=2 || !rings || host<0 || !rings->has(host) || course.flying()) return false;
        const double R=space.bodies[std::size_t(host)].radius, r=q[0]*1000, lon=q[2]*kPi/180, h=q[3]*kPi/180-lon, p=q[4]*kPi/180; const Vec eye{r*std::cos(lon),q[1],r*std::sin(lon)};
        if (length(eye)<R*1.02 || length(eye)>R*60) return false;
        const Vec f{std::sin(h)*std::cos(p),std::sin(p),std::cos(h)*std::cos(p)}, x{-std::cos(h),0,std::sin(h)}; const Axes look{x,cross(x,f),f*-1};
        rail_.body=-1; hold(); course.take(worlds,host,eye,look); raft.start(host,eye,{look.x,look.y,look.z}); pose_={host,eye,look}; later.on=false; landing.body=-1; cut_=seconds; return dirty=true;
    }
    // Seconds of the ring in a second here. True time shows next to nothing: two blocks ten metres apart part by four millimetres a second. Close to one block
    // the time is true, else crumbs would whirl under the lens; so high that no motion is seen it stands, and the machine rests.
    double flow=20, flowing=0, ride_=0, lent_=0, berth_=0;           // wanted, as it is now, where the camera rides, days that went by faster than for the page, seconds at a place among the blocks
    double haste(double room) const { const auto part=[](double a, double b, double x) { const double t=clampd((x-a)/(b-a),0,1); return t*t*(3-2*t); }; return std::lerp(std::min(flow,1.),flow,part(.15,1.5,room))*(1-part(16.5,17.9,std::log(std::max(room,1.)))); }
    /// Elsewhere the date of the page counts again; the places in the rings go to the blocks that are there now.
    void repay() {
        const int k=home_; if (raft.on() || lent_==0 || space.bodies[std::size_t(k)].rings[1]>0 || (space.bodies[std::size_t(k)].parent>=0 && space.bodies[std::size_t(space.bodies[std::size_t(k)].parent)].rings[1]>0)) return;
        jd-=lent_; lent_=0; dirty=true;
    }
    // Days of the scene in a second here, for whoever wants to see the worlds go round; 0: the page moves the date itself. Orbits, turns, phases and eclipses all come from the date.
    double rush_=0, carried_=0; bool rushes_=false;      // carried_: degrees by which the camera has stayed behind the ground under it, to the west below zero
    /// From orbit the camera keeps its place among the stars, or the whole sky would wheel round the visitor; near the ground it stays with the ground.
    /// The date waits while the camera is on its way, beside a craft, among the blocks of rings and at a black hole: they have a pace of their own.
    void hurry(double dt) {
        const int i=course.body(); rushes_=rush_!=0 && !course.travels() && after_.what==0 && !raft.on() && !fall.on() && std::size_t(i)<space.bodies.size(); if (!rushes_) return;
        const double was=jd; jd+=rush_*dt; dirty=true;
        if (starOf>=0) {                        // the hour somebody chose goes on with the true star
            const int sun=sunOf(starOf); const Vec a=space.axes(starOf,was).in(space.from(starOf,sun,was)), b=space.axes(starOf,jd).in(space.from(starOf,sun,jd));
            starOver=turned(starOver,{0,1,0},std::atan2(-b.z,b.x)-std::atan2(-a.z,a.x));
        }
        const Axes from=space.axes(i,was), to=space.axes(i,jd); const bool near=housed() || dive.on() || foot.on();
        const double angle=std::atan2(dot(cross(from.x,to.x),to.y),dot(from.x,to.x)), high=course.view().altitude/space.bodies[std::size_t(i)].radius, keep=near ? 0 : planet_smooth(std::log(std::max(high,1e-6)/.3)/std::log(1/.3));
        course.carry(to.y,angle,keep); carried_=std::remainder(carried_-angle*keep*180/kPi,360.);
    }
    void moor(int i) { for (auto& p:space.bodies) if (p.stands && p.parent==i) if (const auto n=rings->pick(i,p.stand,1); n.radius>0) { p.stand=n.at; p.radius=n.radius; } }
    /// One frame of it; high over the rings or down at the planet the camera that circles goes on.
    void float_(double dt) {
        const int i=raft.body(); flowing=haste(raft.room(bandOf(i)));
        if (flowing>0) {        // the ring goes round and carries the camera; the planet, its moons and the light turn in the same time
            const double s=dt*flowing, r=rings->ride(i,raft.eye()); ride_=std::fabs(r-ride_)>60 ? r : ride_+(r-ride_)*(1-std::exp(-dt*2));
            raft.drift(rings->run(i,s,space.bodies[std::size_t(i)].pole[3]*kPi/180/86400,ride_)*raft.rides()); jd+=s/86400; lent_+=s/86400; worlds.date=jd; dirty=true;
        }
        raft.step(dt,bandOf(i),space.bodies[std::size_t(i)].radius,Field{*this,i});
        const auto t=raft.axes(); pose_={i,raft.eye(),{t.right,t.up,t.back}}; if (raft.moving()) dirty=true;
        if (raft.gone()) { const double rest=raft.rest(); hold(); course.wheel(rest); course.step(worlds,0); }
    }
    /// The camera that circles a point of the ground takes over from the free one or from the walker, eye and picture as they are.
    void hold() {
        if (raft.on()) { const int i=raft.body(); raft.leave(); moor(i); after_={}; worlds.date=jd; dirty=true; if (pose_.body==i) course.take(worlds,i,pose_.eye,pose_.look); else course.start(worlds,i); return; }
        if (follow.on()) { const int i=follow.body(); follow.leave(); worlds.date=jd; dirty=true; if (pose_.body==i && course.body()==i) course.take(worlds,i,pose_.eye,pose_.look); return; }
        if (swim_.on()) unswim();
        if (!dive.on() && !foot.on()) return;
        if (foot.on()) renew(true);
        const int i=dive.on() ? dive.body() : foot.body(); dive.leave(); foot.leave(); after_={}; worlds.date=jd; dirty=true;
        if (pose_.body!=i) { course.start(worlds,i); return; }
        course.take(worlds,i,pose_.eye,pose_.look);
    }
    /// Down into the water under the camera, or up to a height over it, by itself. The eyes stay where they look.
    bool descend(double depth) {
        const int i=pose_.body; if (i>=0 && !dive.on()) wade(i,normalize(pose_.eye),length(pose_.eye)-space.bodies[std::size_t(i)].radius-(altitude<300 ? std::max(altitude-5,0.) : 0));
        if (i<0 || !undersea || !extra[std::size_t(i)].sea || altitude>3000 || brinkAt(i,normalize(pose_.eye))>shallow(i) || !loose()) return false;
        dive.lift(i==ground.wading ? std::max(-depth,dive.bed()*.55) : -std::max(depth,1.0),false); return dirty=true;
    }
    bool surface() { if (!dive.on() || dive.air()) return false; dive.lift(kAbove,false); return dirty=true; }
    /// Keys, the same everywhere: ahead, aside and up, -1..1, for as long as they are held; `dt` seconds of this call. Low down the camera flies
    /// where it looks, over land and sea and under water; on the ground they walk; from high above the body moves under the camera.
    bool keys(double ahead, double aside, double up, bool fast, double dt) {
        const bool any=ahead!=0 || aside!=0 || up!=0;
        if (way.on()) { way.stroke(ahead,aside,up,fast); return dirty=true; }
        if (deck_.on()) { deck_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (crew_.on()) { crew_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (ice_.on()) { ice_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (tide_.on()) { tide_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (inCave()) { cave_->stroke(ahead,aside,up,fast); return dirty=true; }
        if (halls_.on()) { halls_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (drip_.on()) { drip_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (den_.on()) { den_.stroke(ahead,aside,up,fast); return dirty=true; }
        if (any) { entry.on=climb_.on=false; crawl_.leave(); }
        if (swim_.on()) { if (!any) return true; unswim(); }
        if (follow.on()) { if (!any) return true; hold(); }      // whoever takes a step of their own leaves the animal
        if (fall.on()) { fall.push(ahead); return dirty=true; }
        if (raft.on() || (any && board(gazeAt(0,0)))) { raft.stroke(ahead,aside,up,fast); return dirty=true; }
        if (foot.on()) {
            if (up>0 && loose()) { dive.stroke(ahead,aside,up,fast); return true; }
            return any && step(ahead,aside,fast);
        }
        if (stroke(ahead,aside,fast,up)) return true;
        if (!any) return false;
        if (aloft()) { course.cruise(ahead*dt*(fast ? 3 : 1),aside*dt*(fast ? 3 : 1)); return dirty=true; }
        if (course.flying()) return false;
        if (ahead!=0 || aside!=0) { const double k=(fast ? 2.4 : 1)/std::max(1.,std::hypot(ahead,aside)); course.drive(aside*k,ahead*k,dt); }
        if (up!=0) course.wheel(up*dt*(fast ? 2.4 : 1));
        return dirty=true;
    }
    /// The free camera is in a river or a lake over the sea, or low over it.
    bool wades() const { return ground.wading>=0; }
    int mode() const {          // world_mode() below tells the numbers
        if (housed()) return 9; if (escort_.on()) return 10; if (fall.on()) return 7; if (entry.on || dock_.on || pier_.on || climb_.on || down_.on || ebb_.on || dig_.on || quay_.on || after_.what || course.flying()) return 1; if (foot.on()) return 6; if (dive.on()) return dive.air() ? 4 : 5; if (raft.on()) return 4;
        if (beside()) return 2; if (aloft()) return 3;
        const int i=pose_.body; return i>=0 && aged<0 && extra[std::size_t(i)].globe && length(pose_.eye)-space.bodies[std::size_t(i)].radius<ceiling(i) ? 8 : 0;
    }
    /// The free camera by keys or a stick; false where it cannot fly.
    bool stroke(double ahead, double aside, bool fast, double up=0) {
        const bool any=ahead!=0 || aside!=0 || up!=0;
        if (!dive.on()) { if (!any || foot.on() || pose_.body<0 || length(pose_.eye)-space.bodies[std::size_t(pose_.body)].radius>ceiling(pose_.body) || !loose()) return false; }
        if (any) after_={};
        dive.stroke(ahead,aside,up,fast); return dirty=true;
    }
    /// One frame of it. Where it comes down on land the walker takes over; high above, the camera that circles.
    void soar(double dt) {
        if (skytown && dive.body()==skytown->body()) { wander(dt); return; }
        const int i=dive.body(); const double R=space.bodies[std::size_t(i)].radius; const bool sea=extra[std::size_t(i)].sea && !sunken(i,dive.direction());
        if (dive.awaiting() && ground.settled(i,dive.direction(),R,dive.height())) dive.settled();
        dive.wet(sea); wade(i,dive.direction(),dive.height()+stands_(i)); const double was=dive.height(); dive.thin((surge && i==surge->body()) || i==ground.wading);
        // Who is in the water of a whirlpool, or so low that it takes hold of him, goes round with it, inwards and down; the fast key is stronger.
        if (const double over=line_.on() ? line_.over() : dive.height(); sea && whirl.on() && whirl.body==i && over<1.2 && !dive.gliding()) dive.carry(whirl.flowAt(dive.direction(),std::max(-over,0.))*clampd((1.2-over)/.9,0,1)); else dive.carry({});
        dive.step(dt,R+stands_(i),[&](Vec d) { return solidAt(i,d); },[&](Vec p) { return i==ground.wading ? p : outOfIce(i,p); });
        const auto t=dive.axes(); pose_={i,diver(),{t.right,t.up,t.back}};
        if (dive.arrived() && after_.what) { const After q=after_; hold(); if (q.what==1) course.rise(); else course.fly(worlds,q.body,q.spot); course.step(worlds,0); return; }
        if (dive.air() && dive.height()+stands_(i)>ceiling(i)*1.5) { hold(); course.step(worlds,0); return; }
        const bool land=!sea || brinkAt(i,dive.direction())>-.3;
        double deck=0; const bool indoors=settlement && settlement->floor(i,pose_.eye,deck);
        if (land && !indoors && dive.pushed() && dive.air() && dive.height()-dive.bed()<Foot::kEye && dive.height()<=was+1e-6) this->land();
    }
    // ---- in the city that hangs in the clouds (Skytown.h): the free camera, its feet on the floors there, and the ways it is led
    skytown::Ride tour_; struct Berth { bool on=false; int body=0, stop=0; Vec seen{}; } quay_; bool feet_=false;
    /// The eye is so near to the city that the free camera is the better one.
    bool inTown(int body, double far) const { return skytown && body>=0 && body==skytown->body() && pose_.body==body && aged<0 && !course.flying() && skytown->away(pose_.eye)<far; }
    /// The free camera from the eye as it is.
    void board(bool) {
        const int i=skytown->body(); const double r=length(pose_.eye); later.on=false; after_={}; dive.start(i,pose_.eye*(1/r),r-space.bodies[std::size_t(i)].radius,0,0,false,-1e9); dive.face(pose_.look.z*-1); feet_=false;
    }
    /// To a place of the city: led along its ways from wherever the eye is; from afar a flight first. fly false: there at once.
    bool moor(int body, int stop, bool fly) {
        if (!skytown || body!=skytown->body() || aged>=0) return false; stop=std::clamp(stop,0,int(skytown::kStops)-1); dirty=true;
        const double R=space.bodies[std::size_t(body)].radius; const Vec to=skytown->out(skytown::Ride::place(stop)), look=skytown->turn(skytown::Ride::sight(stop));
        if (!fly) { go(body,Spot{normalize(to),1e4,0,1.4},false); const double r=length(to); dive.start(body,to*(1/r),r-R,0,0,false,-1e9); dive.face(look); dive.lead(r-R); tour_.quit(); quay_.on=false; feet_=false; return true; }
        if (dive.on() || inTown(body,6000)) { if (!dive.on()) board(false); quay_.on=false; tour_.start(skytown->in(dive.eye(R)),skytown->turned(dive.axes().back*-1),stop); dive.lead(dive.height()); return true; }
        // The flight ends where the way begins, over the clouds, with the whole string in the picture.
        const Vec eye=skytown->out(skytown::Ride::place(skytown::Out)), up=normalize(eye), ahead=skytown->turn(skytown::Ride::sight(skytown::Out)), flat=normalize(ahead-up*dot(ahead,up));
        go(body,spotOf(eye,flat*.9886-up*.1504,100.,2e6,[&](Vec p, double far) { const double r=length(p); return r-R-giant->level(body,p*(1/r))+giant->sunk(body,far); }),true); quay_={true,body,stop,{}}; return true;
    }
    void wander(double dt) {
        const int i=dive.body(); const double R=space.bodies[std::size_t(i)].radius;
        if (tour_.on() && (!dive.led() || dive.pushed())) tour_.quit();
        if (tour_.on()) { for (double left=std::min(dt,2.);left>0 && tour_.on();left-=.05) tour_.step(std::min(left,.05)); const Vec e=skytown->out(tour_.eye()); const double r=length(e); dive.place(e*(1/r),r-R); dive.face(skytown->turn(tour_.look())); dive.lead(r-R); }
        else if (!dive.led()) {
            const Vec was=dive.eye(R); skytown::V from=skytown->in(was); dive.beside(std::max(skytown->gap(was),.3));
            feet_=dive.rises()==0 && from.z-skytown::floorUnder(from)<skytown::kEye+(feet_ ? .9 : .4);
            dive.step(std::min(dt,.1),R,[&](Vec d) { const double r=R+dive.height(); const double f=skytown::floorUnder(skytown->in(d*r)); return f<-1e8 ? -1e9 : length(skytown->out({0,0,f}))-R; },
                [&](Vec p) { skytown::V q=skytown->in(p); if (feet_) q=skytown::stride(from,q); q=skytown::clear(q); from=q; return skytown->out(q); });
            if (feet_) { skytown::V q=skytown->in(dive.eye(R)); const double f=skytown::floorUnder({q.x,q.y,q.z+.3}); if (f>-1e8) { q.z+=(f+skytown::kEye-q.z)*(1-std::exp(-dt*9)); const Vec e=skytown->out(q); const double r=length(e); dive.place(e*(1/r),r-R); } }
        }
        const auto t=dive.axes(); pose_={i,dive.eye(R),{t.right,t.up,t.back}}; if (tour_.on() || dive.swimming() || dive.pushed()) dirty=true;
        if (dive.arrived() && after_.what) { const After q=after_; hold(); if (q.what==1) course.rise(); else course.fly(worlds,q.body,q.spot); course.step(worlds,0); return; }
        if (!tour_.on() && skytown->away(pose_.eye)>9000) { hold(); course.step(worlds,0); }
    }
    /// The flight to the city has come to its end: from there on it is led. Not before the eye stands still: the foot of the camera sinks in the air of a giant
    /// for some pictures more, and a way begun a kilometre too high was a long descent that lost the city out of sight.
    void berth() { if (!quay_.on) return; if (course.flying() || course.body()!=quay_.body || course.moving() || pose_.body!=quay_.body || length(pose_.eye-quay_.seen)>.05) { quay_.seen=pose_.eye; dirty=true; return; } const Berth b=quay_; quay_.on=false; moor(b.body,b.stop,true); }
    Swarm::Found circling(double x, double y, double far) const {
        const std::size_t b=std::size_t(hostOf(course.body())); if (!swarm || b>=views.size() || !shows(*swarm,int(b)) || submerged || open_<.3) return {};
        return swarm->pick(views[b].frame,x,y,far);
    }
    // ---- on foot
    void pull(int body, double g) { extra[std::size_t(body)].g=g; }
    /// Walks on from where the camera is: ahead and aside -1..1. The first step puts the walker down from no higher than kStand metres.
    /// False where nobody can walk: no ground there, water, the camera in flight.
    static constexpr double kStand=30;
    bool step(double ahead, double aside, bool fast) {
        if (!foot.on() && (!(altitude<kStand) || !land())) return false;
        foot.push(ahead,aside,fast); footUntil_=elapsed+.2; dirty=true; return true;
    }
    /// The walker stands up under the camera; the eye comes to his height by itself, the head stays as it was.
    bool land() {
        const int i=pose_.body; if (i<0 || course.flying() || fall.on() || aged>=0 || !extra[std::size_t(i)].globe || !ground.has(i)) return false;
        const auto& x=extra[std::size_t(i)]; const double R=space.bodies[std::size_t(i)].radius, r=length(pose_.eye); const Vec up=pose_.eye*(1/r), level=cross(up,pose_.look.x);
        double h=0; if (!ground.height(i,up,R,h,nullptr,r) || (x.sea && h<-.3 && !sunken(i,up))) return false;
        const Vec east=std::fabs(up.y)>.9999 ? Vec{0,0,1} : normalize(cross(Vec{0,1,0},up)), north=cross(up,east);
        dive.leave(); after_={}; foot.start(i,up,std::atan2(dot(level,east),dot(level,north)),std::asin(clampd(-dot(pose_.look.z,up),-1,1)),x.g,!x.airy,h); drop_=r-R-h-Foot::kEye; steps_.clear();
        return dirty=true;
    }
    /// The walk is over: the camera that circles goes on from the walker's eyes.
    void stand() { if (foot.on()) hold(); }
    void stride(double dt) {
        const int b=foot.body(); const double R=space.bodies[std::size_t(b)].radius; if (elapsed>footUntil_) foot.push(0,0,false);
        const auto height=[&](Vec d) { double h=0; ground.lie(b,d,R,h,R+foot.height()); return h; };
        const auto away=[&](Vec d) { return craft ? craft->nearest(b,d*(R+height(d)+1),jd) : 1e9; };
        // Out of a craft's way; who already stands too near may still go away from it.
        const double now=away(foot.direction());
        const Vec from=foot.direction();
        foot.step(dt,R,height,[&](Vec d) { const double k=away(d); return (k>.4 || k>now) && !(extra[std::size_t(b)].sea && height(d)<-.35 && !sunken(b,d)); });
        drop_*=std::exp(-dt*3.2); if (std::fabs(drop_)<.002) drop_=0;
        // At the edge of a sea the walker cannot go on, the free camera can: over the water and into it.
        if (undersea && extra[std::size_t(b)].sea && foot.pushed()>0 && length(foot.direction()-from)*R<.02*dt) {
            const Vec ahead=foot.axes().back*-1; const Vec on=normalize(from+(ahead-from*dot(ahead,from))*(1.2/R));
            if (height(on)<-.3 && !sunken(b,on)) { const double push=foot.pushed(); keepFoot(); if (loose()) { dive.stroke(push,0,0,false); return; } }
        }
        // Dust keeps the soles; what the wind and the rain work on does not.
        for (const auto& [place,begins]:foot.trail()) if (foot.airless()) { pageTread(b,planet::latitude(place),planet::longitude(place),begins); steps_.push_back(place); }
        // Up the ramp of the machine and through its rooms the free camera goes, low over the floor.
        if (double deck=0; settlement && foot.pushed()!=0 && settlement->floor(b,foot.direction()*(R+foot.height()),deck,-.6)) { const double push=foot.pushed(); keepFoot(); if (loose()) { dive.stroke(push,0,0,false); return; } }
        if (elapsed-renewed_>.7) renew(false);
        if (foot.moving() || drop_) dirty=true; keepFoot();
    }
    void keepFoot() { const int b=foot.body(); const auto t=foot.axes(); pose_={b,foot.direction()*(space.bodies[std::size_t(b)].radius+foot.height()+drop_),{t.right,t.up,t.back}}; }
    /// Asks again for the ground under fresh steps: the finest at once, the coarser when the walk is over.
    void renew(bool all) {
        renewed_=elapsed; const double R=space.bodies[std::size_t(foot.body())].radius;
        for (std::size_t i=all ? 0 : fine_;i<steps_.size();++i) ground.renew(foot.body(),steps_[i],R,.8,all ? planet::Tracks::coarsest : .04);
        fine_=steps_.size(); if (all) { steps_.clear(); fine_=0; }
    }
    std::vector<Vec> steps_; std::size_t fine_=0; double footUntil_=0, drop_=0, renewed_=0;
    struct Later { bool on=false; int body=0; Vec to; double depth=0, heading=0, look=0, waited=0; } later;
    void sinkTo(int body, Vec to, double depth, double heading, double look) {
        quit();
        // Between places of one water the way is under it, not up to the air and down again.
        const double R=space.bodies[std::size_t(body)].radius;
        if (dive.on() && dive.body()==body && !dive.air() && planet::length(planet::normalize(to)-dive.direction())*R<kGlide) { later.on=false; after_={}; dive.glide(R,to,-depth,heading,look,[&](Vec d) { return bedAt(body,d)+(wrecks ? wrecks->top(body,d,9) : 0); }); dirty=true; return; }
        hold();
        worlds.date=jd; course.start(worlds,body,Spot{to,40,heading,.6}); later={true,body,planet::normalize(to),depth,heading,look}; dirty=true;
    }
    /// Down to a part of a wreck, where one sees it best; false when there is nothing to dive to.
    bool wreck(const char* id, int part) {
        Vec eye, look; if (!wrecks || !wrecks->view(id,part,eye,look,clear_<=.5)) return false;
        const int b=wrecks->body(); const Vec up=planet::normalize(eye), to=planet::normalize(look-eye);
        const Vec east=planet::normalize(cross({0,1,0},up)), north=cross(up,east);
        sinkTo(b,up,space.bodies[std::size_t(b)].radius-length(eye),std::atan2(dot(to,east),dot(to,north)),std::asin(clampd(dot(to,up),-1,1))); return true;
    }
    static constexpr double kGlide=2500;       // metres swum from one part of a wreck to another
    double clear_=0;
    void thin(double k) { clear_=k; if (sea) sea->thin(k); dirty=true; }
    std::vector<float> placeMarks() const {
        std::vector<float> o; const int b=wrecks ? wrecks->body() : -1;
        // Under water only what a swimmer may look for; right beside it the name would stand over the wreck itself.
        if (b>=0 && aged<0 && home_==b) for (const auto& m:wrecks->marks(views[std::size_t(b)].frame))
            if (!submerged || (m.distance>90 && m.distance<8000)) o.insert(o.end(),{float(m.place),m.x,m.y,float(m.distance)});
        return o;
    }
    /// The look through the pointer in the axes of the camera: right, up, ahead. Without a pointer straight ahead.
    Vec aim(double x, double y) const {
        if (!std::isfinite(x+y) || !dev->framebufferHeight()) return {0,0,1};
        const double t=std::tan(camera.fovY*.5), a=double(dev->framebufferWidth())/dev->framebufferHeight(); return normalize({(x*2-1-camera.lensShift.x)*t*a,(1-y*2-camera.lensShift.y)*t,1});
    }
    /// x, y: shares of the page under the pointer; NaN: no pointer.
    void wheel(double f, bool fingers, double x=NAN, double y=NAN) {
        dirty=true;
        if (way.on()) { way.wheel(f,aim(x,y)); return; }
        if (deck_.on()) { deck_.wheel(f,aim(x,y)); dirty=true; return; }
        if (crew_.on()) { crew_.wheel(f); dirty=true; return; }
        if (ice_.on()) { ice_.wheel(f,aim(x,y)); dirty=true; return; }
        if (tide_.on()) { tide_.wheel(f,aim(x,y)); dirty=true; return; }
        if (inCave()) { cave_->wheel(f,aim(x,y)); dirty=true; return; }
        if (halls_.on()) { halls_.wheel(f,aim(x,y)); dirty=true; return; }
        if (drip_.on()) { drip_.wheel(f,aim(x,y)); dirty=true; return; }
        if (den_.on()) { den_.wheel(f,aim(x,y)); dirty=true; return; }
        if (escort_.on()) { escort_.wheel(f); dirty=true; return; }
        entry.on=false;
        if (fall.on()) { fall.push(-f*4); return; }
        if (swim_.on()) { swim_.wheel(f); return; }
        if (follow.on()) {
            // Inwards to the spot of the animal under the pointer. That one stays held until the hand points at another: it goes to the middle of the picture, away from under the pointer.
            const bool begins=seconds-reached_.at>.4, moved=!std::isfinite(x+reached_.x) || std::hypot(x-reached_.x,y-reached_.y)>.02; reached_.at=seconds;
            if (herd && !ofSea(follow.id()) && f<0 && (!follow.holds() || (begins && moved))) { const Vec by=aim(x,y); const Axes& a=pose_.look; if (herd->grab(pose_.eye,normalize(a.x*by.x+a.y*by.y-a.z*by.z))) { follow.hold(); reached_.x=x; reached_.y=y; } }
            follow.wheel(f); return; }
        // To the rings, when the pointer is on them: down to their blocks, and out again.
        {
            const double t=std::tan(camera.fovY*.5), a=dev->framebufferHeight() ? double(dev->framebufferWidth())/dev->framebufferHeight() : 1; const bool at=std::isfinite(x+y); const Vec d=gazeAt(at ? (x*2-1-camera.lensShift.x)*t*a : 0,at ? (1-y*2-camera.lensShift.y)*t : 0);
            if (raft.on() || (pose_.body>=0 && (f<0 || space.bodies[std::size_t(pose_.body)].stands) && board(d))) { raft.wheel(f,d); return; }
        }
        // On foot too: inwards to the ground that is pointed at. Up at the sky there is nothing to come to.
        if (foot.on()) { if (f<0) { const Vec by=aim(x,y); const Axes& a=pose_.look; if (dot(a.y*by.y+a.x*by.x-a.z*by.z,normalize(pose_.eye))>-.02) return; } hold(); }
        // Low over water and in it the free camera has the wheel both ways: a step along the gaze, through the surface, and nothing turns the eyes.
        // Higher, and over land, back to the camera that circles. It wants ground in the picture: with a level look that waits until there is room.
        if (inTown(pose_.body,dive.on() ? 1e4 : 3000)) { if (loose()) dive.wheel(f,aim(x,y)); return; }      // round the city a step along the look, both ways
        if (dive.on()) {
            const bool deep=undersea && !dive.dry() && dive.bed()<shallow(dive.body()), low=dive.height()<kLeave || (dive.pitch()>-.15 && dive.height()<kLeave*10);
            // Along the look through the pointer, so what is under it stays there.
            const Vec by=aim(x,y), over=dive.axes().up*by.y+dive.axes().right*by.x-dive.axes().back*by.z; const double pitch=std::asin(clampd(dot(over,dive.direction()),-1,1));
            if (!dive.air() || (deep && (f<0 || low)) || (f<0 && pitch>-.15)) { if (!dive.air() || deep || !dive.pushed()) { after_={}; dive.wheel(f,by); } return; }
            hold();
        } else if (f<0 && undersea && pose_.body>=0 && extra[std::size_t(pose_.body)].sea && altitude<kNearSea && (wade(pose_.body,normalize(pose_.eye),length(pose_.eye)-space.bodies[std::size_t(pose_.body)].radius),true) && brinkAt(pose_.body,normalize(pose_.eye))<shallow(pose_.body)) {
            const double rest=std::min(0.,course.spinning()); if (loose()) { dive.wheel(f+rest,aim(x,y)); return; }      // what the wheel had still to give goes along
        }
        const bool at=std::isfinite(x+y) && dev->framebufferHeight(); Course::Aim to; if (at) { to.tall=std::tan(camera.fovY*.5); to.wide=to.tall*dev->framebufferWidth()/dev->framebufferHeight(); to.x=x*2-1; to.y=1-y*2; }
        if (fingers) { if (at) course.zoom(worlds,std::exp(f),to); else course.zoom(worlds,std::exp(f)); }
        else if (at) course.wheel(f,to);
        else course.wheel(f);
    }
    /// The finest ground there before a dive to a named depth; a slow machine goes down after four seconds, the bed gets finer on the way.
    void waitForBed(double dt) {
        if (!later.on || course.body()!=later.body || course.flying()) return;
        if (!ground.has(later.body) || frames<3) return;
        later.waited+=std::min(dt,.5); if ((share<.98 || (wrecks && later.body==wrecks->body() && wrecks->ready()<1)) && later.waited<4) return;
        // Without the water's own layer or any bed at all there is nowhere to dive yet; a first visit waits for them, not forever.
        double known=0; if ((!undersea || !ground.height(later.body,later.to,space.bodies[std::size_t(later.body)].radius,known)) && later.waited<40) return;
        // The first bed is a guess from wide pieces: over the Great Blue Hole 3 m of water instead of 124. The depth that was named is the better word until the true one is here.
        const double R=space.bodies[std::size_t(later.body)].radius, deep=std::max(later.depth,.35); const bool sure=ground.settled(later.body,later.to,R,-deep);
        // A river is known by the finest tiles only: until they are here its bank and its bed are one land.
        if (Ground::Pool p; pool(later.body,later.to,p) && p.deep()>0) wade(later.body,later.to,p.level);      // its level first: the depth that was named counts from there
        const double bed=brinkAt(later.body,later.to); const bool land=bed>(sure ? shallow(later.body) : 20); if (land && later.waited<(sure ? 15 : 40) && !dive.on()) return;
        later.on=false; if (!undersea || dive.on() || !extra[std::size_t(later.body)].sea || land) return;
        after_={}; dive.start(later.body,later.to,sure ? -clampd(deep,std::min(.35,-bed*.4),std::max(-bed-.4,-bed*.6)) : -deep,later.heading,later.look,true,sure ? bed : std::min(bed,-deep-1.5)); dive.lead(-deep); if (!sure) dive.await(); dirty=true;
    }

    // ---- another age of the whole system (Era.h): the star, the orbits, who is there
    Era era;
    /// The star of the body the camera is at; no numbers: back to today.
    void setEra(int body, const double* p, int count) {
        const int before=era.on ? era.sun : -1; era.set(space,p ? sunOf(body) : -1,p,count);
        if (star) {
            if (before>=0 && before!=era.sun) star->change(before,specOf(space.bodies[std::size_t(before)]));
            if (era.on) { StarSpec q=specOf(space.bodies[std::size_t(era.sun)]); if (!era.today) { q.spots=false; q.gilded=q.gilded && era.kelvin>5300 && era.kelvin<6300; } star->change(era.sun,q); }
        }
        if (era.on && !era.today) { hold(); later.on=false; walkOver(); }
        dirty=true;
    }
    // ---- the lives of the stars of a system (lives.js): each at its own moment, down to a white dwarf, a neutron star or a black hole
    std::map<int,Body> lives_;              // the bodies as they are today
    double held_=0;                         // how far the camera was left while the star before it shrank, m
    /// Rows [{"i": number, "look": "star"|"neutron"|"hole", the numbers of load() that differ from today, "since": days on an open way, "gone"}].
    /// What is not named stands as it is today; "[]": everything does.
    void setLives(const std::string& text) {
        const Json j=Json::parse(text); std::vector<int> named; era.eaten.clear(); const int at=course.flying() ? -1 : course.body(); const double wide=at>=0 && at<int(space.bodies.size()) ? space.bodies[std::size_t(at)].radius : 0;
        for (const auto& q:j.items()) {
            const int i=int(q["i"].toDouble(-1)); if (i<0 || i>=int(space.bodies.size())) continue;
            const Body was=lives_.try_emplace(i,space.bodies[std::size_t(i)]).first->second; Body b=was; named.push_back(i);
            b.radius=q["radius"].toDouble(b.radius); b.starK=q["kelvin"].toDouble(b.starK); b.starG=q["gravity"].toDouble(b.starG); b.fit=q["fit"].toDouble(b.fit);
            if (q.has("light")) for (int k=0;k<3;++k) b.light[k]=float(q["light"][std::size_t(k)].toDouble());
            b.a=q["a"].toDouble(b.a); b.e=q["e"].toDouble(b.e);
            // A pair that turns faster or slower at that age stands today where it stood: nobody knows better.
            if (q.has("n")) { b.n=q["n"].toDouble(); b.m0=q.has("since") ? b.n*(q["since"].toDouble()-(jd-space.epoch)) : was.m0+(was.n-b.n)*(jd-space.epoch); }
            const auto look=q["look"].str(); if (look=="neutron") b.look=Body::Neutron; else if (look=="hole") b.look=Body::Hole;
            if (q["gone"].boolean()) { b.radius=1; era.eaten.push_back(i); }
            if (i==at) { const Body& old=space.bodies[std::size_t(i)]; if (b.radius*std::max(b.fit,1.)<old.radius*std::max(old.fit,1.)*.9999 && course.still()) held_=length(course.view().eye); }      // one sees it shrink
            dress(i,b,q);
        }
        for (auto i=lives_.begin();i!=lives_.end();) if (std::find(named.begin(),named.end(),i->first)==named.end()) { dress(i->first,i->second,Json{}); i=lives_.erase(i); } else ++i;
        if (wide>0) course.grown(worlds,space.bodies[std::size_t(at)].radius/wide);
        if (named.empty() && held_>0) { if (at>=0 && std::fabs(length(course.view().eye)/held_-1)<.5) course.fly(worlds,at); held_=0; }      // today is back: so is the view of it
        dirty=true;
    }
    /// Body i becomes b; one of another sort goes from the layer that drew it to the one that will.
    void dress(int i, const Body& b, const Json& q) {
        Body& now=space.bodies[std::size_t(i)]; const auto old=now.look; now=b;
        if (old!=b.look) {
            if (old==Body::Star && star) star->remove(i); if (old==Body::Neutron && neutrons) neutrons->remove(i); if (old==Body::Neutron || old==Body::Hole) holes.remove(i);
            if (b.look==Body::Star && star) star->add(i,specOf(b)); if (b.look==Body::Neutron || b.look==Body::Hole) dark(i,b,q);
        } else if (b.look==Body::Star) { if (star) star->change(i,specOf(b)); }
        else if (b.look==Body::Neutron && neutrons && q.has("neutron")) neutrons->change(i,neutronOf(q["neutron"]));
    }
    /// The layers of a neutron star or a black hole, number i.
    void dark(int i, const Body& b, const Json& q) {
        if (!pits && !(pits=holes.init(*dev,lean ? Holes::Quality::phone() : Holes::Quality{}))) pageFail(holes.error().c_str());
        HoleSpec h;
        if (b.look==Body::Neutron) {      // the sky behind it is bent by the layer of black holes
            if (!neutrons) { auto l=std::make_unique<Neutrons>(lean ? NeutronQuality::phone() : NeutronQuality{}); if (neutrons=l.get(); !add(std::move(l))) neutrons=nullptr; else { neutrons->unseen(unseen); neutrons->instant(atOnce); } }
            const auto s=neutronOf(q["neutron"]); if (neutrons) neutrons->add(i,s); h.metre=s.metre; holes.add(i,h); return;
        }
        const auto gas=q["gas"].str(); h.gas=gas=="thin" ? HoleSpec::Thin : gas=="hot" ? HoleSpec::Hot : HoleSpec::None; h.metre=b.radius/2; h.spin=q["spin"]["a"].toDouble(); h.watts=q["watts"].toDouble();
        h.inner=h.gas==HoleSpec::Hot ? 2 : 6; h.outer=q["outer"].toDouble(); h.peak=q["peak"].toDouble(); h.even=q["even"].toDouble(); h.crowd=q["crowd"].toDouble(); for (char c:b.id) h.seed=h.seed*131+std::uint8_t(c);
        holes.add(i,h);
    }
    /// Cities, craft, animals and wrecks belong to our days; ice, stone, clouds and gas do not.
    /// The animals and the trees of a ground of another age (animals() of a table with `past`, the canopy of then.js) are of its own time.
    bool ours_(const Layer& l) const {
        if (home_>=0 && ((&l==herd || &l==fauna) ? bygone_.contains(home_) : (&l==forest || &l==grass) && extra[std::size_t(home_)].bygone)) return false;
        const Layer* now[]{craft,swarm,traffic,cities,landmarks,stoneworks,wrecks,fountains,smokes,eruptions,fumes,traces,fallen,herd,fauna,grass,moss,forest,vents,undersea,leviathans,drifters};
        return std::find(std::begin(now),std::end(now),&l)!=std::end(now);
    }

    // ---- another age of a body
    int awaited=-1;                 // a body the page brings in next: its six faces are asked for while nobody sees it
    // The time of the year (Year.h). chosenLs: the one somebody chose for one body, else that of the orbit.
    float4 underEye{0,0,0,0};       // the season where the eye is
    Years years; double chosenLs=-1; int chosenOf=-1; double iceDue=-1;
    planet::YearOf yearOf(int i, Years::Orbit& o) const {
        const auto& x=extra[std::size_t(i)]; if (!x.globe || space.bodies[std::size_t(i)].look!=Body::Globe || !Years::orbit(space,i,jd,o)) return {};
        auto y=planet::YearOf::of(o.tilt,x.coldC,x.hotC,x.rain,x.pressure,x.gravity/9.80665,o.days,x.locked,x.id=="earth",x.id=="mars"); y.bands=x.bands; return y;
    }
    double seasonOf(int i, const Years::Orbit& o) const { return chosenOf==i ? chosenLs : o.ls; }
    /// The star stands as high as on such a day, over the longitude it is over now; below 0: back to the true day.
    void season(int i, double ls) {
        Years::Orbit o; if (yearOf(i,o).kind==planet::YearOf::None) return;
        dirty=true; if (ls<0) { chosenOf=-1; if (starOf==i) starOf=-1; return; }
        const Vec now=space.axes(i,jd).in(starward(i,sunOf(i))); chosenOf=i; chosenLs=std::fmod(ls,360); sunOver(i,planet::direction(planet::Season::declination(o.tilt,chosenLs),planet::longitude(now)));
    }
    void seasons(int near) {
        if (near<0 || near==aged || (era.on && !era.today)) return;
        Years::Orbit o; const auto y=yearOf(near,o); if (y.kind==planet::YearOf::None) return;
        if (years.lacks(y)) { if (share>=1 || seconds-near_.since>1.5) need(near,512); return; }      // after the first picture, yet before the eye has got used to a summer
        if (years.follow(*dev,near,y,seasonOf(near,o),seconds)) dirty=true;
        if (const auto* ice=years.ice(seconds)) { pageFrozen(near,ice->data(),planet::Season::W,planet::Season::H); iceDue=seconds+.3; }
        if (iceDue>=0 && seconds>=iceDue) { iceDue=-1; if (floes) floes->thaw(*dev); if (pack) pack->thaw(*dev); dirty=true; }      // what was on its way has come: all of it anew
    }
    struct { int body=-1; double since=0; } near_;
    double readiedAt_=0; int readied_=0;                 // what a phone has made ready for the way down
    int aged=-1;                    // the body that stands at another age; -1: all are today's
    struct Today { AirModel model; bool airy=false, sea=false; double star=1; } today;
    /// Null: back to today.
    void age(int body, const EpochState* s) {
        if (!epoch) return;
        if (aged>=0 && (!s || body!=aged)) {
            auto& x=extra[std::size_t(aged)]; x.model=today.model; x.airy=today.airy; x.sea=today.sea; if (x.sheets) x.sheets->set(x.model,space.bodies[std::size_t(aged)].radius);
            if (!era.on) { auto& s0=space.bodies[std::size_t(sunOf(aged))]; s0.radius=today.star; if (star) star->change(sunOf(aged),specOf(s0)); } aged=-1; epoch->off();
        }
        dirty=true; if (!s || body<0) return; const int sun=sunOf(body); if (body==sun) return;
        auto& x=extra[std::size_t(body)]; auto& light=space.bodies[std::size_t(sun)];
        if (aged<0) { hold(); later.on=false; walkOver(); today={x.model,x.airy,x.sea,light.radius}; aged=body; x.sea=false; if (!x.sheets) { x.sheets=std::make_unique<CloudAir>(); x.sheets->init(*dev); } }
        epoch->set(body,*s);
        auto& m=x.model; m.rayleighPermille=s->rayleigh; m.rayleighHeightM=s->rayleighHeight; m.miePermille=s->mie; m.mieHeightM=s->mieHeight; std::copy_n(s->mieTint,3,m.mieTint); m.ozone=s->ozone>.5f;
        x.airy=m.rayleighPermille>.01 || m.miePermille>.01; if (x.airy) x.sheets->set(m,space.bodies[std::size_t(body)].radius);
        if (era.on) return;             // the star is the whole system's then
        // The star at its true size of that time. When it takes the planet in, its surface stops just short of it: the layer draws the fire.
        light.radius=std::min(today.star*double(s->star),.97*length(space.from(body,sun,jd)));
        if (star) { StarSpec q=specOf(light); q.kelvin=s->kelvin; q.gravity*=std::pow(today.star/light.radius,2); q.spots=false; star->change(sun,q); }
    }
    bool living(int body) const { return tides && tides->has(body); }
    bool shows(const Layer& l, int body) const { if (&l==star && collectors && collectors->has(body) && views[std::size_t(body)].frame.pixels<from(space.bodies[std::size_t(body)])) return false;      // the sky draws a small star, only its collectors come here
        if ((&l==tides)!=living(body) && (&l==tides || !craft || &l!=craft)) return false; if (space.bodies[std::size_t(body)].look==Body::Neutron && &l!=neutrons) return false; if ((&l==station)!=(space.bodies[std::size_t(body)].look==Body::Station) || (&l==destroyer)!=(space.bodies[std::size_t(body)].look==Body::Ship)) return false; if (space.airy(body)) return false;      // no grass there: it would wait for ground that never comes
        if (space.bodies[std::size_t(body)].look==Body::Giant && (&l==grass || &l==moss || &l==fallen || &l==forest)) return false;      // nor in the depths of a giant, where the height is below zero
        if (&l==grass && extra[std::size_t(body)].mat) return false;      // what grows there is a crust without blades
        return open(l) && !(era.on && ((!era.today && ours_(l)) || (!era.rings && &l==rings))) && (&l!=swarm || (!craftAt(course.wanted()) && (satellites || space.bodies[std::size_t(body)].id!="earth"))) && (aged<0 ? &l!=epoch : body==aged ? &l==epoch || &l==shell : &l!=craft); }

    /// Is it the ship, and is its form there (Destroyer.h).
    bool ship(int body) const { return destroyer && body>=0 && body==destroyer->body() && destroyer->there(); }
    /// The sun's light that the station beside the ship throws back at it: as of a grey ball, by how much of its lit side the ship sees.
    void shine(int body) {
        const int host=space.bodies[std::size_t(body)].parent; if (host<0) return; const Vec to=space.from(host,body,jd)*-1, way=normalize(to), s=starward(host,sunOf(host)); const double k=space.bodies[std::size_t(host)].radius/length(to), a=kPi-std::acos(clampd(dot(way,s),-1,1));
        destroyer->beside(space.axes(body,jd).in(way),.36*2/3*k*k*(std::sin(a)+(kPi-a)*std::cos(a))/kPi);
    }

    /// Height of what the camera may stand on: the ground that is loaded, or the sea over it.
    /// `from`: metres from the middle of whoever asks for the ground under him; 0: the outermost (Ground::height).
    double floorAt(int body, Vec dir, double from=0) const {
        double h=0; if (era.gone(body)) return 0;          // not there at this age: its hills must not be measured from the point it shrank to
        const auto& x=extra[std::size_t(body)]; if (body==aged) return space.bodies[std::size_t(body)].radius*Epoch::kLow;
        // One stops above the mist of a giant and above the haze of a brown dwarf: below there is nothing but glow.
        if (const auto& b=space.bodies[std::size_t(body)]; b.own) return b.radius*(supers && supers->spec(body) ? .09 : .012);
        if (star && space.bodies[std::size_t(body)].look==Body::Star) return 2e4+star->swell(body,dir);      // a clear gas: nothing to stand on
        // A giant has no ground: the closer the camera wants to be, the deeper its foot goes.
        if (skytown && dive.on() && dive.body()==body && body==skytown->body()) return dive.height()-3000;      // in the city: far from any ground, what is near there says so itself (nearest())
        if (giant && rail_.body==body && space.bodies[std::size_t(body)].look==Body::Giant) { const double l=giant->level(body,dir); return l+std::min(0.,from-space.bodies[std::size_t(body)].radius-l-2e4); }
        if (giant && space.bodies[std::size_t(body)].look==Body::Giant) return giant->level(body,dir)-(course.body()==body && !course.flying() && !course.free() ? giant->sunk(body,course.spot().distance) : 0);
        if (station && body==station->body()) return station->heightAt(dir);
        if (ship(body)) return destroyer->heightAt(dir);
        if (x.globe) ground.lie(body,dir,space.bodies[std::size_t(body)].radius,h,from);
        if (eruptions) h=eruptions->skin(body,dir,h);
        if (double f=0;settlers.hive() && settlers.abodes && settlers.abodes->floor(body,dir,f)) h=std::max(h,f);
        if (stoneworks && body==earth && !(era.on && !era.today)) if (const double top=stoneworks->floor(body,dir); top>h) h=top;      // one walks on the Great Wall, not in it
        if (!x.sea || (h<0 && sunken(body,dir))) return h;
        if (surge && body==surge->body()) h=std::max(h,surge->heightAt(dir,jd)-surge->deep());      // within a wave the water carries the eye up and down with it
        h=std::max(h,iceTop(body,dir)); const double pit=pitAt(body,dir);
        // Over the waves, not in them.
        if (!sea || body!=seaOf || !waved || h>25) return std::max(h,pit);
        const double wave=sea->waveAt(dir*space.bodies[std::size_t(body)].radius);
        return std::max(h,pit+(std::isfinite(wave) ? clampd(wave,0,25) : 0.0));
    }
    // ---- inside an icy moon (Inside.h): down the crack of a geyser to the bed of its ocean
    inside::Way way; std::unique_ptr<InsideLayer> deep; bool deepBroken=false, warm_=false; int moonOf=-1; double veil_=0, taped_=-1e9, drawn_=0, part_=0;
    struct Entry { bool on=false; int body=0, stop=0; double waited=0; } entry;
    /// The mouth of the way in, body axes: up, along the crack, across it.
    struct Door { Vec up, along, across; };
    static constexpr double kAside=900;         // metres along the crack from the jet: within it one sees nothing but light
    /// Where the crack was entered by hand: along which and how far; -1: the usual mouth.
    struct Gap { int crack=-1; double along=0; } gap;
    double rise_=0;
    Door door(const inside::Moon& m) const {
        Vec up=planet::direction(m.lat,m.lon); const Vec east=planet::normalize(cross(Vec{0,1,0},up)), north=cross(up,east); const double a=m.azimuth*kPi/180; Vec along=north*std::cos(a)+east*std::sin(a);
#ifdef GENESIS_PLUMES
        if (m.jet>=0) { const auto& j=planet::jetsOfEnceladus()[std::size_t(m.jet)]; const auto& s=planet::Stripes::get(); const int c=gap.crack>=0 ? gap.crack : j.crack; const double on=clampd(gap.crack>=0 ? gap.along : j.along+kAside,20,s.length_(c)-20); up=s.mouth(c,on); along=s.mouth(c,on+12)-s.mouth(c,on-12); }
#endif
        along=planet::normalize(along-up*dot(along,up)); return {up,along,cross(along,up)};
    }
    /// The ground beside the mouth: a crack itself is open in it, a shaft is not.
    double brim(int body, const Door& d) const { if (const auto* m=inside::moon(space.bodies[std::size_t(body)].id); m && m->bored()) return floorAt(body,d.up); const double k=11/space.bodies[std::size_t(body)].radius; return std::max(floorAt(body,planet::normalize(d.up+d.across*k)),floorAt(body,planet::normalize(d.up-d.across*k))); }
    /// 0: out, 1: the water in the crack, 2: the lower side of the ice, 3: the bed. False where there is no way in.
    bool inward(int body, int stop) {
        const auto* m=body>=0 && std::size_t(body)<space.bodies.size() ? inside::moon(space.bodies[std::size_t(body)].id) : nullptr; stop=std::clamp(stop,0,3);
        if (!m || aged>=0 || deepBroken) return false; dirty=true;
        if (way.on() && moonOf==body) { way.to(inside::Stop(stop)); return true; }
        if (!stop) return false;
        gap={}; const Door d=door(*m); go(body,Spot{planet::normalize(d.up+d.across*(16/space.bodies[std::size_t(body)].radius)),80,0,.75},true); entry={true,body,stop,0}; return true;
    }
    /// Out at once: the room fades while the camera outside goes on.
    void quit() { port_.on=false; unescort(); quay_.on=false; tour_.quit(); entry.on=false; if (way.on()) { veil_=InsideLayer::cover(way); way.leave(); dirty=true; } dock_.on=false; if (deck_.on()) { deck_.leave(); lastBody=-1; dirty=true; } pier_.on=false; if (crew_.on()) { crew_.leave(); lastBody=-1; dirty=true; } climb_.on=false; crawl_.leave(); down_.on=false; if (ice_.on()) { ice_.leave(); lastBody=-1; dirty=true; } ebb_.on=false; if (tide_.on()) { tide_.leave(); nearTide_=false; wash_=1; lastBody=-1; dirty=true; } under_.on=false; if (halls_.on()) { halls_.leave(); lastBody=-1; dirty=true; } seep_.on=false; if (drip_.on()) { drip_.leave(); lastBody=-1; dirty=true; } sink_.on=false; if (den_.on()) { den_.leave(); lastBody=-1; dirty=true; } dig_.on=false; if (inCave()) { cave_->leave(); lastBody=-1; dirty=true; } }
    View inView() {
        const Door d=door(way.at()); const Axes a=space.axes(moonOf,jd); const auto t=way.axes(); const Vec e=way.eye(); const double R=space.bodies[std::size_t(moonOf)].radius+brim(moonOf,d);
        const auto own=[&](Vec v) { return d.along*v.x+d.up*v.y+d.across*v.z; }; const Vec at=d.up*(R+(rise_>0 && e.y<=0 ? 12 : std::max(e.y,.5)))+d.along*e.x+d.across*e.z;
        const View before=course.view(); View look{}; look.body=moonOf; look.eye=a.out(at); look.axes={a.out(own(t.right)),a.out(own(t.up)),a.out(own(t.back))}; look.lens[0]=before.lens[0]; look.lens[1]=before.lens[1]; return look;
    }
    void inwards(double dt) {
        if (plumes) {      // the vapour parts before whoever goes in, and closes again behind them
            const double to=way.on() ? 1 : entry.on && pose_.body==entry.body ? planet_smooth((16000-altitude)/13000) : 0; part_+=(to-part_)*(1-std::exp(-dt*(way.on() || entry.on ? 3 : .5))); if (part_<.002) part_=0; else dirty=true; plumes->part(1-.97*part_);
        }
        // Its program is built while the camera is still on the way there.
        const int near=home_>=0 ? home_ : -1; const bool wanted=entry.on || (near>=0 && std::size_t(near)<space.bodies.size() && inside::moon(space.bodies[std::size_t(near)].id) && altitude<space.bodies[std::size_t(near)].radius*4);
        // Far from every such moon nothing of it is kept.
        if (deep && !wanted && !way.on() && veil_<=0 && (near<0 || std::size_t(near)>=space.bodies.size() || !inside::moon(space.bodies[std::size_t(near)].id) || altitude>space.bodies[std::size_t(near)].radius*20)) { deep->shutdown(*dev); deep.reset(); warm_=false; taped_=-1e9; }
        if (wanted && !deep && !deepBroken) { deep=std::make_unique<InsideLayer>(); if (!deep->init(*dev,lean,true)) { pageFail(deep->error().c_str()); deepBroken=true; deep.reset(); entry.on=false; } }
        if (entry.on && !course.flying() && course.body()==entry.body && frames>2 && pose_.body==entry.body) {
            entry.waited+=std::min((emscripten_get_now()-drawn_)/1000,.5); dirty=true;
            if (deep && deep->broken()) { pageFail(deep->error().c_str()); deepBroken=true; entry.on=false; return; }
            if (deep && deep->ready(*dev) && (share>.9 || entry.waited>6)) {
                const auto& m=*inside::moon(space.bodies[std::size_t(entry.body)].id); const Door d=door(m); const Vec over_=pose_.eye-d.up*(space.bodies[std::size_t(entry.body)].radius+brim(entry.body,d)), to=pose_.look.z*-1;
                if (planet::length(over_)>400) { if (course.moving()) entry.waited=0; else if (entry.waited>20) entry.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
                if (!warm_) { warm_=true; moonOf=entry.body; veil_=.004; return; }      // a card builds its program at the first picture: here, while nothing moves
                moonOf=entry.body;
                hold(); way.enter(m,Vec{dot(over_,d.along),std::max(dot(over_,d.up),1.),dot(over_,d.across)},std::atan2(dot(to,d.across),dot(to,d.along)),std::asin(clampd(dot(to,d.up),-1,1))); way.to(inside::Stop(entry.stop)); entry.on=false;
            }
        }
        slip(near);
        if (deep && moonOf>=0 && !deep->smokes() && way.on() && way.eye().y<way.at().table() && seconds-taped_>20 && pageRoom()>0) { if (pageGrow("inside",moonOf,kGasTape.face,kGasTape.level,kGasTape.x,kGasTape.y,0)) taped_=seconds; }
        drawn_=emscripten_get_now();
        if (!way.on()) { if (veil_>0) { veil_=std::max(0.,veil_-dt*1.4); dirty=true; } return; }
        // On the way up the ground at the mouth is called for while the walls still hide it, and nobody comes out before it stands.
        const bool up=way.eye().y>-60 && (way.leaving() || !way.going()); if (up) { rise_+=std::min(dt,.1); way.lid(rise_>.4 && (share>.93 || rise_>8) ? 1e9 : -9); } else { rise_=0; way.lid(1e9); }
        // The bed is a shader of its own; until it is there the camera hangs in the dark water halfway down.
        const auto was=way; way.step(std::min(dt,.1)); if (way.hall()==1 && was.hall()!=1 && deep && !deep->ready(*dev,1)) way=was; else if (deep && way.hall()==0) deep->ready(*dev,1);
        dirty=true;
        if (way.out()) { const Vec e=way.eye(); (void)e; const View v=inView(); const Axes a=space.axes(moonOf,jd); way.leave(); rise_=0; course.take(worlds,moonOf,a.in(v.eye),{a.in(v.axes.x),a.in(v.axes.y),a.in(v.axes.z)}); }
    }
    /// Whoever sinks by hand below the rim of an open crack is in the room at once: the grid of the ground cannot hold a slit so steep.
    void slip(int near) {
#ifdef GENESIS_PLUMES
        if (way.on() || entry.on || !deep || deepBroken || aged>=0 || near<0 || std::size_t(near)>=space.bodies.size() || course.flying() || altitude>3000 || pose_.body!=near || frames<3) return;
        const auto* m=inside::moon(space.bodies[std::size_t(near)].id); if (!m || m->jet<0 || !deep->ready(*dev)) return;
        const auto& s=planet::Stripes::get(); const Vec dir=planet::normalize(pose_.eye); const auto q=s.nearest(dir,400); if (q.crack<0 || std::fabs(q.away)>400) return;
        if (!warm_) { warm_=true; moonOf=near; veil_=.004; dirty=true; return; }
        gap={q.crack,q.along}; const Door d=door(*m); const double R=space.bodies[std::size_t(near)].radius, side=dot(pose_.eye,d.across), over=dot(pose_.eye,d.up)-R-brim(near,d);
        if (over>.6 || std::fabs(side)>(over<-3 ? 16 : 6.5)) return;
        const Vec to=pose_.look.z*-1; const double turn=std::atan2(dot(to,d.across),dot(to,d.along)), tilt=std::asin(clampd(dot(to,d.up),-1,1));
        moonOf=near; hold(); way.enter(*m,Vec{0,std::clamp(over,-40.,.4),inside::Way::fieldOf(*m).midst(0,0)+clampd(side,-1,1)},turn,tilt); way.free(); dirty=true;
#endif
    }
    // ---- inside the Death Star (Deck.h): through the opening of a hangar in the floor of its great trench to the reactor
    deck::Way deck_; std::unique_ptr<DeckLayer> rooms; bool roomsBroken=false; std::vector<std::uint8_t> liftNames_; int stationOf=-1; double emerge_=0;
    struct Dock { bool on=false; int body=0, stop=0; double waited=0; int level=0; } dock_;      // level: whose opening the camera is to come in by
    bool hasRooms(int body) const { return station && body>=0 && station->body()==body; }
    // ---- the glacier of the planet Mann (Rime.h): once it is built the planet turns into it before one's eyes, never through a white picture; over the ice, down a hole and to the brine under it
    rime::Way ice_; std::unique_ptr<RimeLayer> glacier; bool glacierBroken=false; int iceOf=-1; double white_=0; struct Trip { bool on=false; int body=0, stop=0; double waited=0; } down_;
    static constexpr double kIceFrom=1500; bool nearIce_=true; Vec iceAt_{0,1,0};      // lower than that over any place of the planet its glacier begins; not again before one has been higher; where the planet was left
    bool hasGlacier(int body) const { return body>=0 && std::size_t(body)<space.bodies.size() && space.bodies[std::size_t(body)].id=="film-mann"; }
    /// Where the planet is left for it: at its latitude, there where the Sun stands 17 degrees high in the morning.
    Vec glacierAt(int body) const {
        const Vec s=planet::normalize(space.axes(body,jd).in(starward(body,sunOf(body)))); const double lat=rime::Way::kLat, a=lat*kPi/180, d=std::asin(clampd(s.y,-1,1)), c=(.292-std::sin(a)*std::sin(d))/std::max(std::cos(a)*std::cos(d),1e-6);
        return planet::direction(lat,std::remainder(planet::longitude(s)-std::acos(clampd(c,-1,1))*180/kPi,360));
    }
    /// 0: out, 1: over the glacier, 2: under the frozen clouds, 3: in the great hole, 4: the hollow under the ice, 5: over the brine, 6: in it. False where there is no such place.
    bool descend(int body, int stop) {
        if (!hasGlacier(body) || glacierBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,6);
        if (ice_.on() && iceOf==body) { ice_.to(rime::Stop(stop)); return true; }
        if (!stop) return false;
        iceOf=body; go(body,Spot{glacierAt(body),1500,0,1.2},true); down_={true,body,stop,0}; return true;
    }
    void glaciers(double dt) {
        const int near=home_; const bool wanted=down_.on || ice_.on() || white_>0 || (hasGlacier(near) && altitude<space.bodies[std::size_t(near)].radius*1.5); dt=std::min(dt,.1);
        if (glacier && !wanted) { glacier->shutdown(*dev); glacier.reset(); }
        if (wanted && !glacier && !glacierBroken) { glacier=std::make_unique<RimeLayer>(); if (!glacier->init(*dev,lean,true)) { pageFail(glacier->error().c_str()); glacierBroken=true; glacier.reset(); down_.on=false; white_=0; } }
        if (!glacier) return; const bool built=glacier->ready(*dev);      // until then the ground of the planet stays
        if (down_.on && !course.flying() && course.body()==down_.body && frames>2 && pose_.body==down_.body) {
            down_.waited+=std::min(dt,.5); dirty=true; if (glacier->broken()) { pageFail(glacier->error().c_str()); glacierBroken=true; down_.on=false; white_=0; return; }
            if (built) {
                if (altitude>6000) { if (course.moving()) down_.waited=0; else if (down_.waited>20) down_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
                if (white_<=0) { ice_.enter(); ice_.leave(); } white_+=dt*.7;
                if (white_>=1) { white_=1; hold(); iceAt_=glacierAt(down_.body); ice_.enter(); ice_.to(rime::Stop(down_.stop)); down_.on=false; }
            }
            return;
        }
        if (ice_.on()) { ice_.step(dt); dirty=true; if (ice_.out()) offIce(); return; }
        // By hand, or at the end of a flight: low over any place the ground turns into the glacier there.
        const bool low=hasGlacier(near) && !down_.on && !glacierBroken && aged<0 && !course.flying() && pose_.body==near && frames>2 && !dive.on() && !foot.on(); if (low && altitude>kIceFrom*1.07) nearIce_=true;
        if (low && nearIce_ && altitude<kIceFrom && built) {
            const auto& b=space.bodies[std::size_t(near)]; iceOf=near; iceAt_=normalize(pose_.eye); const Vec east=normalize(cross(Vec{0,1,0},iceAt_)), south=cross(east,iceAt_), to=pose_.look.z*-1;
            ice_.enter(planet::latitude(iceAt_),planet::longitude(iceAt_),b.radius,altitude,std::atan2(dot(to,south),dot(to,east)),std::asin(clampd(dot(to,iceAt_),-1,1)));      // the camera still moves
            white_+=dt*.9; dirty=true; if (white_>=1) { white_=1; hold(); } else ice_.leave();
        } else if (white_>0) { white_=std::max(0.,white_-dt*.8); dirty=true; }
    }
    /// Out of the mist above the glacier: over the planet again, as far to the side as one has flown.
    void offIce() {
        const Vec east=normalize(cross(Vec{0,1,0},iceAt_)), south=cross(east,iceAt_); const auto [x,z]=ice_.gone(); const Vec at=normalize(iceAt_*space.bodies[std::size_t(iceOf)].radius+east*x+south*z);
        const double heading=ice_.heading()+kPi/2; ice_.leave(); lastBody=-1; nearIce_=false; go(iceOf,Spot{at,4400,heading,1.02},false); white_=1;
    }
    // ---- the caves under the towers of earth of M6-117 (Caves.h): down the shaft of a tower and back
    std::unique_ptr<cave::Way> cave_; std::unique_ptr<CaveLayer> caves; bool cavesBroken=false; int caveOf=-1; double carved_=-1e9; struct Dig { bool on=false; int body=0, stop=0; double waited=0; } dig_;
    bool inCave() const { return cave_ && cave_->on(); }
    // ---- the living ocean of Orthea (Orthea.h): low over any place of the planet its figures stand, all in one piece of the ocean; the suns are those of that place
    orthea::Way tide_; std::unique_ptr<OrtheaLayer> ocean; bool oceanBroken=false, nearTide_=true; int tideOf=-1; double wash_=0, tideTurn_=0; Vec tideAt_{0,1,0}; struct Ebb { bool on=false; int body=0, stop=0; double waited=0; int light=0; Vec at{}; } ebb_;
    /// To a sun of the planet, its own axes: 0 the one it goes round, 1 the other.
    Vec sunOver(int body, int which) const {
        const int first=sunOf(body); if (which) for (std::size_t i=0;i<space.bodies.size();++i) if (space.bodies[i].more && space.root(int(i))==space.root(body)) return normalize(space.axes(body,jd).in(starwardOther(body,int(i),first)));
        return normalize(space.axes(body,jd).in(starward(body,first)));
    }
    /// Where the day is as asked: 1 only the first sun up, some 14 degrees high, 2 only the other, 0 neither; then how the piece of the ocean lies there, so that the sun stands where the figures are seen best.
    Vec tideAt(int body, int light) const {
        const Vec a=sunOver(body,0), b=sunOver(body,1); Vec best{0,1,0}; double least=1e9;
        for (int i=0;i<4000;++i) { const double y=1-(i+.5)/2000, r=std::sqrt(std::max(0.,1-y*y)), t=i*2.399963; const Vec p{r*std::cos(t),y,r*std::sin(t)}; const double s=dot(p,a), o=dot(p,b), miss=light==1 ? std::fabs(s-.24)+std::max(0.,o+.25)*2 : light==2 ? std::fabs(o-.27)+std::max(0.,s+.25)*2 : std::max(0.,s+.35)+std::max(0.,o+.35); if (miss+std::fabs(y)*.02<least) { least=miss+std::fabs(y)*.02; best=p; } }
        return best;
    }
    /// The axes of that piece at a place of the planet: its x and z in the body's axes.
    std::pair<Vec,Vec> tideAxes() const { const Vec e=normalize(cross(Vec{0,1,0},tideAt_)), s=cross(e,tideAt_); return {e*std::cos(tideTurn_)+s*std::sin(tideTurn_),s*std::cos(tideTurn_)-e*std::sin(tideTurn_)}; }
    void layTide(int body, int light, int stop) {
        static const double kBest[]={-60,-60,-60,-130,-150,-20}; const double want=kBest[std::clamp(stop,0,orthea::kStops-1)]*kPi/180; const Vec s=sunOver(body,light==2 ? 1 : 0), e=normalize(cross(Vec{0,1,0},tideAt_)), q=cross(e,tideAt_); tideTurn_=std::atan2(dot(s,q),dot(s,e))-want;
    }
    /// stop as orthea::Stop, 0: out. light: -1 as it is, 0 night, 1 day of the first sun, 2 of the other. False where there is no such ocean.
    bool wade(int body, int stop, int light) {
        if (!living(body) || oceanBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,orthea::kStops-1);
        if (tide_.on() && tideOf==body) { if (light>=0) { tideAt_=tideAt(body,light); layTide(body,light,stop); course.take(worlds,body,tideAt_*(space.bodies[std::size_t(body)].radius+2500),pose_.look); } tide_.to(orthea::Stop(stop)); return true; }
        if (!stop) return false;
        if (light<0) light=1; const Vec at=tideAt(body,light); go(body,Spot{at,2500,0,1.1},true); ebb_={true,body,stop,0,light,at}; return true;
    }
    OrtheaLayer::View tideView() const {
        const auto [x,z]=tideAxes(); OrtheaLayer::View v; v.eye=tide_.eye(); v.heading=tide_.heading(); v.look=tide_.pitch(); v.seconds=tide_.seconds(); v.grown=tide_.grown(); const auto to=[&,x=x,z=z](Vec s, double& high, double& w) { high=std::asin(clampd(dot(s,tideAt_),-1,1)); w=std::atan2(dot(s,z),dot(s,x)); };
        to(sunOver(tideOf,0),v.amberHigh,v.amberWay); to(sunOver(tideOf,1),v.whiteHigh,v.whiteWay); return v;
    }
    void tidesTurn(double dt) {
        const int near=home_; const bool wanted=ebb_.on || tide_.on() || wash_>0 || (living(near) && altitude<space.bodies[std::size_t(near)].radius*1.5); dt=std::min(dt,.1);
        if (ocean && !wanted) { ocean->shutdown(*dev); ocean.reset(); }
        if (wanted && !ocean && !oceanBroken) { ocean=std::make_unique<OrtheaLayer>(); if (!ocean->init(*dev,lean,true)) { pageFail(ocean->error().c_str()); oceanBroken=true; ocean.reset(); ebb_.on=false; wash_=0; } }
        if (!ocean) return; const bool built=ocean->ready(*dev); if (ocean->broken()) { if (!oceanBroken) pageFail(ocean->error().c_str()); oceanBroken=true; ebb_.on=false; wash_=0; return; }
        if (tide_.on()) { tide_.step(dt); dirty=true; if (tide_.out()) offTide(); return; }
        const auto enter=[&](int light) {      // as one hangs over the planet, so one hangs over the ocean
            tideOf=near; tideAt_=normalize(pose_.eye); const double high=altitude; if (light>=0) layTide(near,light,ebb_.stop); const auto [x,z]=tideAxes(); const Vec to=pose_.look.z*-1; tide_.enter(high,std::atan2(dot(to,z),dot(to,x)),std::asin(clampd(dot(to,tideAt_),-1,1)));
        };
        const bool there=pose_.body==near && living(near) && frames>2;
        if (ebb_.on && !course.flying() && course.body()==ebb_.body && there) {
            ebb_.waited+=dt; dirty=true; if (!built) return;
            if (altitude>9000) { if (course.moving()) ebb_.waited=0; else if (ebb_.waited>20) ebb_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
            if (wash_<=0) { enter(ebb_.light); tide_.leave(); } wash_+=dt*.9; if (wash_>=1) { wash_=1; hold(); enter(ebb_.light); tide_.to(orthea::Stop(ebb_.stop)); ebb_.on=false; } return;
        }
        const bool low=there && !ebb_.on && !oceanBroken && aged<0 && !course.flying(); if (low && altitude>orthea::Way::kTop*1.2) nearTide_=true;
        if (low && nearTide_ && altitude<orthea::Way::kTop && built) { if (wash_<=0) { tideTurn_=0; enter(-1); tide_.leave(); } wash_+=dt*1.6; dirty=true; if (wash_>=1) { wash_=1; hold(); enter(-1); } }
        else if (wash_>0) { wash_=std::max(0.,wash_-dt*.8); dirty=true; }
    }
    /// Up out of the haze: over the planet again.
    void offTide() {
        const auto [x,z]=tideAxes(); const Vec d=x*std::cos(tide_.heading())+z*std::sin(tide_.heading()), e=normalize(cross(Vec{0,1,0},tideAt_)), n=cross(tideAt_,e); const double heading=std::atan2(dot(d,e),dot(d,n));
        tide_.leave(); lastBody=-1; nearTide_=false; go(tideOf,Spot{tideAt_,9000,heading,.9},false); wash_=1;
    }
    /// The camera is in a place of its own under or in a body.
    bool housed() const { return way.on() || deck_.on() || crew_.on() || ice_.on() || tide_.on() || halls_.on() || drip_.on() || den_.on() || inCave(); }
    /// 0: out, 1: the great hall, 2: the nest. False where there are no towers.
    bool delve(int body, int stop) {
        if (!spires || body<0 || spires->body()!=body || cavesBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,2);
        if (inCave() && caveOf==body) { cave_->to(cave::Stop(stop)); return true; }
        if (!stop) return false;
        const auto& s=spires->spec(); const auto t=spire::towers(s.seed)[0]; const auto a=t.axis(t.tall); const Vec up=planet::direction(s.lat,s.lon), north=planet::normalize(Vec{0,1,0}-up*up.y), east=cross(north,up); const double R=space.bodies[std::size_t(body)].radius;
        go(body,Spot{planet::normalize(up*R+east*a[0]+north*(a[1]-3)),t.tall+16.,0,.12},true); dig_={true,body,stop,0}; return true;
    }
    View caveView() const {
        const Axes a=space.axes(caveOf,jd); const auto t=cave_->axes(); const Vec e=cave_->eye(); const auto own=[&](Vec v) { return spires->east()*v.x+spires->north()*v.y+spires->up()*v.z; };
        const View before=course.view(); View v{}; v.body=caveOf; v.eye=a.out(spires->foot()+own(e)); v.axes={a.out(own(t.right)),a.out(own(t.up)),a.out(own(t.back))}; v.lens[0]=before.lens[0]; v.lens[1]=before.lens[1]; return v;
    }
    /// What of the day falls down the shafts: the red sun and the warm sand round the mouths.
    float3 dayInCaves() const { const double k=std::pow(std::min(spires->light()/.55,1.15),.65); return {float(k),float(k*.80),float(k*.58)}; }
    void caverns(double dt) {
        const int near=home_; const bool here=spires && near>=0 && near==spires->body(), wanted=dig_.on || inCave() || (here && altitude<2500); dt=std::min(dt,.1);
        if (caves && !wanted && !(here && altitude<20000)) { caves->shutdown(*dev); caves.reset(); cave_.reset(); caveOf=-1; }
        if (!wanted || !spires || cavesBroken) return;
        if (!caves) { caves=std::make_unique<CaveLayer>(); if (!caves->init(*dev,lean)) { pageFail(caves->error().c_str()); cavesBroken=true; caves->shutdown(*dev); caves.reset(); dig_.on=false; return; } cave_=std::make_unique<cave::Way>(spires->spec().seed); caveOf=spires->body(); carved_=-1e9; }
        if (!caves->ready()) { if ((dig_.on || !bare_) && seconds-carved_>30 && pageRoom()>0 && pageGrow("caves",caveOf,0,lean ? 1 : 0,int(spires->spec().seed),0,0)) carved_=seconds; if (dig_.on) dirty=true; else return; }
        if (inCave()) {
            const bool under=cave_->below(); cave_->step(dt); dirty=true; auto& flock=caves->colony(); if (cave_->below()) { if (!under) flock.clock(float(spires->since())); spires->since(flock.time()); } else flock.clock(float(spires->since()));
            if (cave_->out()) { const View v=caveView(); const Axes a=space.axes(caveOf,jd); cave_->leave(); lastBody=-1; course.take(worlds,caveOf,a.in(v.eye),{a.in(v.axes.x),a.in(v.axes.y),a.in(v.axes.z)}); }
            return;
        }
        if (course.flying() || pose_.body!=caveOf || frames<3 || !spires->stands()) return;
        const Vec d=pose_.eye-spires->foot(), to=pose_.look.z*-1, e{dot(d,spires->east()),dot(d,spires->north()),dot(d,spires->up())}; const auto turned=[&] { return std::pair{std::atan2(dot(to,spires->east()),dot(to,spires->north())),std::asin(clampd(dot(to,spires->up()),-1,1))}; };
        if (dig_.on && course.body()==dig_.body) {
            dig_.waited+=dt; dirty=true; if (planet::length(e)>400) { if (course.moving()) dig_.waited=0; else if (dig_.waited>20) dig_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
            if (!caves->ready()) return; hold(); const auto [h,p]=turned(); cave_->enter(e,h,p); cave_->to(cave::Stop(dig_.stop)); dig_.on=false; return;
        }
        // By hand: whoever sinks into a mouth goes down that shaft, whoever creeps in at the foot of a tower is in it.
        if (!caves->ready() || planet::length(e)>160) return;
        for (const auto& s:cave_->field().shafts()) { const auto& t=cave_->field().towers()[std::size_t(s.tower)]; if (e.z<-1 || e.z>t.tall-.5) continue; const auto a=t.axis(float(e.z)); if (std::hypot(e.x-a[0],e.y-a[1])>t.mouth()*.9) continue;
            hold(); const auto [h,p]=turned(); cave_->enter(e,h,p,s.tower); if (!cave_->below()) cave_->fall(); dirty=true; return; }
    }
    /// Axes of the rooms on the body, x down to its middle, and how far the opening is from there.
    struct Hatch { Vec in, up, right; double radius; };
    Hatch hatch() const { return hatch(deck_.level()); }
    Hatch hatch(int level) const { const Vec out=planet::direction(deck::kGates[level].lat,deck::kGates[level].lon), up=planet::normalize(Vec{0,1,0}-out*out.y), in=out*-1; return {in,up,cross(in,up),space.bodies[std::size_t(stationOf)].radius+floorAt(stationOf,out)}; }
    // ---- the rooms of the warship (ShipRooms.h): in by the main hangar, the same page functions as for the station; its stops follow those of Deck.h, the lift is that of there
    ship::Crew crew_; std::unique_ptr<ShipLayer> cabins; bool cabinsBroken=false; std::vector<std::uint8_t> shipNames_; int crewOf=-1; Dock pier_;
    static constexpr int kShipStops=deck::Cabin+1;
    static int shipStop(int stop) { return stop==0 ? int(ship::Crew::kOut) : stop==deck::Cabin ? int(ship::Crew::kLift) : ship::Crew::kRoom+stop-kShipStops; }
    static int pageStop(int stop) { return stop<0 ? -1 : stop==ship::Crew::kOut ? 0 : stop==ship::Crew::kLift ? int(deck::Cabin) : kShipStops+stop-ship::Crew::kRoom; }
    /// The whole ship from its lit side: where the way out ends.
    Spot beside(int body) const { const Vec s=shipSun(body); return {planet::direction(std::clamp(planet::latitude(s)*.6,-40.,20.),planet::longitude(s)+35),3000,0,0}; }
    /// Two of the camera's distances under the opening, looking up into it.
    static Spot under() { return {planet::direction(-70,0),330,0,0}; }
    bool berth(int body, int stop) {
        if (cabinsBroken || aged>=0 || !ship(body)) return false; const int to=shipStop(stop); if (to<0 || to>ship::Crew::kLift) return false; dirty=true;
        if (crew_.on() && crewOf==body) { crew_.to(to); return true; }
        if (!stop) return false;
        crewOf=body; go(body,under(),true); pier_={true,body,to,0,0}; return true;
    }
    bool shipRoom(int room) { return cabins && cabins->able(*dev,room); }
    Vec shipSun(int body) const { return planet::normalize(space.axes(body,jd).in(starward(body,sunOf(body)))); }
    // ---- Rockets, what is in orbit and ships (Spaceport.h, docs/spaceflight.md), and the camera that stays with them.
    std::map<int,Json> padSpec_; Escort escort_; double liftoff_=0; struct { bool on=false, ground=true; double waited=0; } port_;
    double weight(int i) const { const auto& b=space.bodies[std::size_t(i)]; for (const auto& c:space.bodies) if (!c.gone && c.parent==i && !c.stands && c.a>0 && c.e<1 && c.look!=Body::Star) return std::pow(c.n/86400,2)*std::pow(c.a,3); return Space::shines(b) ? b.starG*b.radius*b.radius : extra[std::size_t(i)].globe ? extra[std::size_t(i)].gravity*b.radius*b.radius : 1.6*b.radius/1.7374e6*b.radius*b.radius; }
    /// The pad of a body from what its page tells: {lat, lon, turn, people, craft, tonnes, satellites, station, moons, planets, everyDays, first}. Null takes it away.
    bool spaceports(int body, const Json& c) {
        if (body<0 || std::size_t(body)>=space.bodies.size()) return false; const auto& b=space.bodies[std::size_t(body)]; const auto& x=extra[std::size_t(body)]; dirty=true;
        if (!spaceport) { auto l=std::make_unique<Spaceport>([this] { bindSun(renderer); },[this](int i) { return i>=0 ? &views[std::size_t(i)].air : nullptr; },[this](int i, Vec d) { double h=0; const auto& w=views[std::size_t(i)]; const double R=space.bodies[std::size_t(i)].radius; return Ground::Floor{&w,w.frame.eye,w.frame.unit,ground.stride}.height(d,R,h) || ground.height(i,d,R,h) ? h : NAN; },lean,true); l->instant(atOnce); if (spaceport=l.get(); !add(std::move(l))) { spaceport=nullptr; return false; } }
        SpaceportSpec w; w.lat=c["lat"].toDouble(); w.lon=c["lon"].toDouble(); w.turn=c["turn"].toDouble(90); w.people=unsigned(c["people"].toDouble(1)); for (int k=0;k<rocket::kCrafts;++k) if (c["craft"].str()==rocket::kCraftNames[std::size_t(k)]) w.craft=k; w.load=c["tonnes"].toDouble(7); if (c.has("stuffs")) { const auto& m=c["stuffs"]; rocket::ascent::Means q; q.fibre={m["fibrePa"].toDouble(4e8),m["fibreDensity"].toDouble(1300),1.5}; q.metal=m["metal"].toDouble(); q.film=m["film"].toDouble(); q.power=m["power"].toDouble(3e10); w.means=q; } w.fire=c["fire"].boolean(); w.wet=x.sea; if (c.has("road")) { const auto& m=c["road"]; w.road=SpaceportSpec::Road{int(m["hold"].toDouble()),int(m["gives"].toDouble(3)),int(m["stuff"].toDouble(-1)),m["high"].toDouble(),m["speed"].toDouble(),m["tilt"].toDouble(),m["length"].toDouble()}; } if (x.soil) { w.soil[0]=x.soil->x; w.soil[1]=x.soil->y; w.soil[2]=x.soil->z; }
        w.world={x.gravity,b.radius,x.pressure,x.middleC+273.15,c["molar"].toDouble(.02896),x.day*3600}; spaceport->set(body,b.radius,w); { std::vector<rocket::Hull> grown; for (const char* key:{"form","near"}) if (c.has(key)) { std::vector<double> row; for (const auto& q:c[key].items()) row.push_back(q.toDouble()); if (auto f=rocket::shape::unpack(row);f.can) grown.push_back(std::move(f)); } spaceport->built(std::move(grown),c["tall"].toDouble(1.7)); const auto made=[&](const char* key) { std::vector<double> row; if (c.has(key)) for (const auto& q:c[key].items()) row.push_back(q.toDouble()); return rocket::shape::unpack(row); }; std::vector<rocket::Hull> eyes; for (const char* key:{"watch","relay"}) if (auto e=made(key);e.can) eyes.push_back(std::move(e)); spaceport->homes(made("home"),std::move(eyes)); const auto list=[&](const char* key) { std::vector<double> row; if (c.has(key)) for (const auto& q:c[key].items()) row.push_back(q.toDouble()); return row; }; spaceport->shuttle(rocket::ferry::unpack(list("ferry")),rocket::ferry::firstOf(list("one"))); } starts_=c["everyDays"].toDouble(0); first_=c["first"].toDouble(2451545); spaceport->raise(int(c["flights"].toDouble(0)),starts_>0 ? starts_ : 5,first_); liftoff_=0;
        orbits::Reach r; r.satellites=std::clamp(int(c["satellites"].toDouble(0)),0,240); r.station=c["station"].boolean(); int moons=int(c["moons"].toDouble(0)), planets=int(c["planets"].toDouble(0)), away=0; const int star=space.starOf(body);
        for (std::size_t i=0;i<space.bodies.size() && moons>0;++i) { const auto& m=space.bodies[i]; if (m.parent==body && !m.gone && !m.stands && m.a>0 && m.e<.9 && (m.look==Body::Rock || m.look==Body::Globe || m.look==Body::Point) && m.radius>5e4) { r.targets.push_back(int(i)); --moons; } }
        std::vector<std::pair<double,int>> near; for (std::size_t i=0;i<space.bodies.size();++i) { const auto& m=space.bodies[i]; if (int(i)!=body && m.parent==b.parent && !m.gone && m.a>0 && m.e<.9 && m.look!=Body::Giant && !Space::shines(m) && m.radius>1e6 && b.a>0) near.push_back({std::fabs(std::log(m.a/b.a)),int(i)}); } std::sort(near.begin(),near.end());
        for (const auto& [d,i]:near) if (planets-->0) { r.targets.push_back(i); ++away; }
        orbits::Sky s; s.star=star; s.from=[this](int a, int t, double when) { return space.from(a,t,when); }; s.mu=[this](int i) { return weight(i); }; const double low=b.radius+(spaceport->other() ? std::max(spaceport->lift().go.way==rocket::ascent::Way::Thread ? 6e5 : spaceport->lift().go.orbit,2e5) : spaceport->launch().orbit);
        s.low=[this,body,low](int i) { if (i==body) return low; const auto& q=space.bodies[std::size_t(i)]; const auto& e=extra[std::size_t(i)]; return q.radius+rocket::flight::orbitHeight({weight(i)/(q.radius*q.radius),q.radius,e.airy ? e.pressure : 0,e.middleC+273.15,.02896,e.day*3600}); };
        spaceport->fleet(r,std::move(s),[this](int i, double when, Vec v) { return space.axes(i,when).in(v); },Space::still(b).y,away);
        { rocket::Mine q; if (c.has("mine")) { const auto& m=c["mine"]; q.can=true; q.kind=int(m["kind"].toDouble(2)); q.wide=std::clamp(m["wide"].toDouble(100),4.,400.); q.light=m["light"].toDouble(1e6); q.plant=m["plant"].toDouble(1e7); q.skin=m["skin"].boolean(); q.loop=m["loop"].boolean(); q.drinks=m["drinks"].boolean(); q.leaf=m["leaf"].boolean(); q.far=m["far"].boolean(); } double moon=1e30; for (const auto& m:space.bodies) if (m.parent==body && !m.gone && !m.stands && m.radius>5e4 && m.a>low*3) moon=std::min(moon,m.a*(1-m.e)); spaceport->mine(q,365,Space::still(b).y,moon*.6); }
        return true;
    }
    double starts_=0, first_=0;
    /// Seconds from the lift-off that is shown: the one that was asked for, or the last or next of the schedule.
    double sinceLiftoff() const {
        if (liftoff_>0) { const double t=(jd-liftoff_)*86400; if (std::fabs(t)<std::max(3*3600.,spaceport ? spaceport->lasts() : 0.)) return t; } if (starts_<=0) return -1e5;
        const double n=std::floor((jd-first_)/starts_), t=(jd-first_-n*starts_)*86400; return t<std::min(2.*3600,starts_*43200) ? t : std::max(t-starts_*86400,-1e5);
    }
    bool launching() const { return spaceport && spaceport->can() && spaceport->busy() && home_==spaceport->body(); }
    /// what: 1 the rocket, 2 the station, 3 a ship, 4 a satellite; 0 lets go. ground: the rocket from a place beside the pad.
    bool escort(int what, int which, bool ground) {
        port_.on=false; dirty=true; if (what<=0) { unescort(); return true; } if (!spaceport || aged>=0) return false;
        const auto kind=what==1 ? Escort::Rocket : what==2 ? Escort::Station : what==3 ? Escort::Ship : what==5 ? Escort::Mine : what==6 ? Escort::Yard : what==7 ? Escort::Far : what==8 ? Escort::Ferry : Escort::Satellite; if (kind==Escort::Rocket && !spaceport->can()) return false;
        if (kind!=Escort::Rocket) { const auto q=spaceport->seen(what==4 ? 0 : what==5 ? 3 : what==6 ? 4 : what==7 ? 5 : what==8 ? 6 : what-1,which,jd); if (q.body<0) return false; go(q.body,Spot{},false); escort_.watch(q.body,kind,false,.9,which); if (kind==Escort::Ship) { escort_.away(std::max(3.4,spaceport->wide(which)*1.5/q.size)); escort_.lit(space.axes(q.body,jd).in(starward(q.body,sunOf(q.body)))); } if (kind==Escort::Mine) escort_.away(spaceport->gathered()*2.7/q.size); if (kind==Escort::Ferry) { const auto best=spaceport->waits(jd,space.axes(q.body,jd).in(starward(q.body,sunOf(q.body))),5,which>0); escort_.watch(q.body,kind,false,.9,best.which); escort_.away(which>0 ? 5 : 3.6); escort_.from(best.way); } return true; }
        if (escort_.on() && escort_.what()==Escort::Rocket) { escort_.ground(ground); return true; }
        const int body=spaceport->body(); const Vec pad=spaceport->place(0,0,0); if (spaceport->busy() && !ground) { go(body,Spot{},false); escort_.watch(body,kind,false); return true; }
        if (pose_.body!=body || !loose() || length(pose_.eye-pad)>4000) { go(body,Spot{normalize(pad),1100,spaceport->spec().turn*kPi/180+kPi/2,1.32},true); port_={true,ground,0}; return true; }
        meet(ground); return true;
    }
    void meet(bool ground) { const Pose_ p{pose_.eye,pose_.look.z,pose_.look.y}; const int body=spaceport->body(); quit(); hold(); escort_.watch(body,Escort::Rocket,ground); escort_.join(p.eye,p.back,p.up); port_.on=false; }
    struct Pose_ { Vec eye, back, up; };
    void unescort() { port_.on=false; if (!escort_.on()) return; const int b=escort_.body(); escort_.leave(); lastBody=-1; dirty=true; if (pose_.body==b) course.take(worlds,b,pose_.eye,pose_.look); else course.start(worlds,b); }
    void escorts(double dt) {
        if (!padSpec_.empty()) { const auto all=std::move(padSpec_); padSpec_.clear(); for (const auto& [i,c]:all) spaceports(i,c); } if (!spaceport) return;
        if (space.bodies[std::size_t(spaceport->body())].gone) { unescort(); return; }
        // The date of the scene stands still by itself: who watches a launch or a ship sees it go on second by second.
        spaceport->clock(sinceLiftoff()); if (escort_.on() || (liftoff_>0 && spaceport->clock()>-400 && spaceport->busy()) || (liftoff_>jd)) { if (!rushes_) { jd+=std::min(dt,.25)/86400; worlds.date=jd; } spaceport->clock(sinceLiftoff()); dirty=true; }
        if (launching()) dirty=true;
        if (const int b=spaceport->body(); home_==b && spaceport->stands() && altitude<3e4 && glades.empty() && !stroll.on()) { const double r=spaceport->reaches(); const auto q=spaceport->strip(); if (q[1]>q[0]) glade(b,normalize(spaceport->place(0,0,0)),spaceport->spec().turn*kPi/180,-q[0],q[1],r*1.7); else glade(b,normalize(spaceport->place(0,0,0)),0,r*.12,r*.12,r*(spaceport->other() ? .55 : 1.5)); }      // nothing grows on it
        if (port_.on) { port_.waited+=std::min(dt,.5); dirty=true; if (pose_.body==spaceport->body() && (!course.moving() || port_.waited>12) && spaceport->stands()) meet(port_.ground); else if (port_.waited>45) port_.on=false; }
        spaceport->showFar(escort_.on() && escort_.what()==Escort::Far); if (!escort_.on()) return; const int body=spaceport->body(); Escort::Target t; Spaceport::Seen q;
        if (escort_.what()==Escort::Rocket) { q=spaceport->rocket(spaceport->clock()); t.stand=spaceport->stand(); if (escort_.ground() && spaceport->hidden(t.stand,q.at)) escort_.ground(false); t.along=q.nose-normalize(q.at)*dot(q.nose,normalize(q.at)); if (length(t.along)<.05) t.along=spaceport->place(1,0,0)-spaceport->place(0,0,0); }
        else { q=spaceport->seen(escort_.what()==Escort::Station ? 1 : escort_.what()==Escort::Ship ? 2 : escort_.what()==Escort::Mine ? 3 : escort_.what()==Escort::Yard ? 4 : escort_.what()==Escort::Far ? 5 : escort_.what()==Escort::Ferry ? 6 : 0,escort_.which(),jd); if (q.body<0) { unescort(); return; } t.along=escort_.what()==Escort::Ferry ? spaceport->seen(1,0,jd).nose : q.nose; if (const int s=space.starOf(q.body); escort_.what()==Escort::Mine && s>=0) t.along=normalize(space.axes(q.body,jd).in(normalize(space.from(q.body,s,jd)))); }
        (void)body; if (q.body!=escort_.body()) { escort_.move(q.body); lastBody=-1; course.start(worlds,q.body); }
        t.up=normalize(q.at); t.at=q.at+t.up*q.middle; t.size=q.size; if (std::fabs(dot(normalize(t.along),t.up))>.97) t.up=normalize(cross(t.along,Vec{.3,.9,.1})); escort_.step(dt,t);
    }
    View escortView() { const Axes a=space.axes(escort_.body(),jd); const View before=course.view(); View v{}; v.body=escort_.body(); v.eye=a.out(escort_.eye()); v.axes={a.out(escort_.right()),a.out(escort_.up()),a.out(escort_.back())}; v.lens[0]=before.lens[0]; v.lens[1]=before.lens[1]; return v; }
    View crewView() { const Axes a=space.axes(crewOf,jd); const auto t=crew_.axes(); const View before=course.view(); View v{}; v.body=crewOf; v.eye=a.out(crew_.eye()); v.axes={a.out(t.right),a.out(t.up),a.out(t.back)}; v.lens[0]=before.lens[0]; v.lens[1]=before.lens[1]; return v; }
    ShipLayer::Place crewPlace() const { return ShipLayer::of(crew_); }
    void shipFailed() { pageFail(cabins->error().c_str()); cabinsBroken=true; pier_.on=false; cabins->shutdown(*dev); cabins.reset(); if (crew_.on()) { crew_.leave(); lastBody=-1; go(crewOf,Spot{planet::direction(-30,0),3000,0,0},false); } }
    void crews(double dt) {
        const int near=home_; const bool wanted=pier_.on || crew_.on() || (ship(near) && altitude<8e3);
        if (cabins && !wanted && (!ship(near) || altitude>4e4) && !cabins->building(*dev)) { cabins->shutdown(*dev); cabins.reset(); }
        if (wanted && !cabins && !cabinsBroken) { cabins=std::make_unique<ShipLayer>(); cabins->init(lean); cabins->write(shipNames_); }
        if (!cabins) return; if (!cabins->error().empty()) { shipFailed(); return; }
        if (wanted && ship(near)) shipRoom(ship::Hangar);      // the way in: a browser builds it for half a minute the first time, so it begins as soon as one is near
        if (pier_.on && !course.flying() && course.body()==pier_.body && frames>2 && pose_.body==pier_.body) {
            dirty=true;
            late(shipRoom(ship::Hangar),dt); if (late_<=0) {
                pier_.waited+=std::min(dt,.5);      // the clock starts once the hangar is there: a browser may build it for longer than the wait
                if (planet::length(pose_.eye-ship::Crew::mouth())>2200) { if (course.moving()) pier_.waited=0; else if (pier_.waited>20) pier_.on=false; return; }
                crewOf=pier_.body; hold(); crew_.enter(pose_.eye,pose_.look.z*-1,pier_.stop); pier_.on=false;
            }
        }
        if (!crew_.on()) return;
        crew_.step(std::min(dt,.1),[&](int room) { return shipRoom(room); }); dirty=true;
        if (crew_.out()) { const View v=crewView(); const Axes a=space.axes(crewOf,jd); const bool own=crew_.own(); crew_.leave(); lastBody=-1; course.take(worlds,crewOf,a.in(v.eye),{a.in(v.axes.x),a.in(v.axes.y),a.in(v.axes.z)}); if (!own) go(crewOf,beside(crewOf),true); }
    }
    /// The rooms of the ship that this picture shows; the hull leaves its openings out for them.
    std::vector<int> shipRooms(int near, Vec eye, double pixel) {
        std::vector<int> all; if (cabins && ship(near) && !(crew_.on() && crewOf!=near)) {
            if (crew_.on() && crew_.room()>=0) all=crewRooms();
            else if (altitude<8e3) { all=ship::seen({eye.x,eye.y,eye.z},nullptr,pixel,6); bool there=true; for (int i:all) there=shipRoom(i) && there; if (!there) { all.clear(); if (!course.moving()) dirty=true; } }
        }
        if (destroyer) destroyer->open(!all.empty(),crew_.on() && crew_.room()>=0); return all;
    }
    /// The stops of Deck.h, 0: out. False where there are no such rooms.
    bool aboard(int body, int stop) {
        if (ship(body)) return berth(body,stop);
        if (!hasRooms(body) || roomsBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,deck::kStops-1);
        if (deck_.on() && stationOf==body) { deck_.to(deck::Stop(stop)); return true; }
        if (!stop) return false;
        if (deck::nodeOf(deck::Stop(stop))<0) return false; const int level=deck::entryOf(deck::Stop(stop));
        stationOf=body; go(body,Spot{planet::direction(deck::kGates[level].lat,deck::kGates[level].lon),level==6 ? 60. : 260.,0,0},true); dock_={true,body,level==6 ? int(deck::Reactor) : stop,0,level}; return true;      // what falls into the port falls to the reactor
    }
    // ---- the rooms of the machine of the small folk (CrawlerPlan.h)
    hamlet::rooms::Tour crawl_;                                    // the ride through them
    struct Climb { bool on=false; int body=0, stop=0; double waited=0; } climb_;      // on the way to its ramp
    /// To a stop in there, kOutside: out over the ramp. False where the machine is not.
    bool crawl(int body, int stop) {
        namespace r=hamlet::rooms; if (!settlement || settlement->host()!=body || aged>=0 || stop<0 || stop>=r::kStops) return false; dirty=true;
        if (pose_.body==body && !course.flying() && settlement->open(body)) { const auto p=settlement->inCrawler(pose_.eye); if (r::roomAt(p)>=0 || (p.x>r::kDoorFoot && p.x<60 && std::fabs(p.y)<12+(p.x-8)*.5 && p.z>0 && p.z<40)) return ride(stop); }
        if (stop==r::kOutside) return false;
        const Vec to=settlement->front(17), nose=settlement->facing().second, east=normalize(cross(Vec{0,1,0},to)), north=cross(to,east);
        go(body,Spot{to,40,std::atan2(-dot(nose,east),-dot(nose,north)),78*kPi/180},true); climb_={true,body,stop,0}; return true;
    }
    /// From where the eye is.
    bool ride(int stop) {
        const auto p=settlement->inCrawler(pose_.eye), q=settlement->inCrawler(pose_.eye-pose_.look.z); climb_.on=false; if (!loose()) return false; crawl_.start(p,q-p,stop); return dirty=true;
    }
    void climbs(double dt) {
        if (!climb_.on || course.flying() || course.body()!=climb_.body || pose_.body!=climb_.body || frames<3) return;
        climb_.waited+=std::min(dt,.5); dirty=true; if (settlement && settlement->open(climb_.body) && (!course.moving() || climb_.waited>3)) ride(climb_.stop); else if (climb_.waited>30) climb_.on=false;
    }
    /// One frame of it: the free camera is led, so whoever takes hold of it goes on from there.
    void rides(double dt) {
        crawl_.step(dt); const int i=pose_.body; const double R=space.bodies[std::size_t(i)].radius; const Vec at=settlement->ofCrawler(crawl_.eye()), to=normalize(settlement->ofCrawler(crawl_.eye()+crawl_.gaze())-at), up=normalize(at), east=normalize(cross(Vec{0,1,0},up)), north=cross(up,east);
        dive.start(i,up,length(at)-R,std::atan2(dot(to,east),dot(to,north)),std::asin(clampd(dot(to,up),-1,1)),false,dive.bed()); dive.lead(dive.height()); const auto t=dive.axes(); pose_={i,dive.eye(R),{t.right,t.up,t.back}}; dirty=true;
    }
    bool withinRooms() const { return settlement && pose_.body>=0 && settlement->room(pose_.body,pose_.eye)>=0; }
    View deckView() {
        const Hatch h=hatch(); const Axes a=space.axes(stationOf,jd); const auto t=deck_.axes(); const Vec e=deck_.eye(); const auto own=[&](Vec v) { return h.in*v.x+h.up*v.y+h.right*v.z; };
        const View before=course.view(); View v{}; v.body=stationOf; v.eye=a.out(own({e.x-h.radius,e.y,e.z})); v.axes={a.out(own(t.right)),a.out(own(t.up)),a.out(own(t.back))}; v.lens[0]=before.lens[0]; v.lens[1]=before.lens[1]; return v;
    }
    /// To the Sun in the axes of the rooms; x is above zero where it cannot shine in.
    Vec sunInRooms(int level) const { const Hatch h=hatch(level); const Vec s=planet::normalize(space.axes(stationOf,jd).in(starward(stationOf,sunOf(stationOf)))); return {dot(s,h.in),dot(s,h.up),dot(s,h.right)}; }
    /// The shadow that a wall of the narrow trench throws over the opening in its floor, as Station.h paints it round there.
    Rim rimInRooms(int level) const {
        if (level!=6 || !station) return {}; const Hatch h=hatch(level); const auto& t=station->spec(); const Vec s=sunInRooms(level), run=planet::direction(0,t.lon), k{dot(run,h.in),dot(run,h.up),dot(run,h.right)}; if (s.x>-.02) return {0,0,-1,.01};
        const double way=t.low/-s.x, drift=dot(s,k)*way, side=drift<0 ? -1 : 1; return {-side*k.y,-side*k.z,t.narrow-side*(drift-k.x*h.radius),.004*way+.05}; }
    double late_=0;      // seconds a browser has been building the room one waits for; 0: nothing is waited for
    void late(bool ready, double dt) { late_=ready ? 0 : late_+std::min(dt,.5); if (late_>0) dirty=true; }
    void decks(double dt) {
        const int near=home_; const bool wanted=dock_.on || (hasRooms(near) && altitude<space.bodies[std::size_t(near)].radius*1.5);
        if (rooms && !wanted && !deck_.on() && !rooms->building(*dev)) { rooms->shutdown(*dev); rooms.reset(); }
        if (wanted && !rooms && !roomsBroken) { rooms=std::make_unique<DeckLayer>(); rooms->init(lean,true); rooms->write(liftNames_); }
        if (dock_.on && !course.flying() && course.body()==dock_.body && frames>2 && pose_.body==dock_.body) {
            dock_.waited+=std::min(dt,.5); dirty=true;
            if (rooms && rooms->broken()) { pageFail(rooms->error().c_str()); roomsBroken=true; dock_.on=false; return; }
            late(rooms && rooms->ready(*dev,dock_.level),dt); if (late_<=0) {
                stationOf=dock_.body; const Hatch h=hatch(dock_.level); const Vec e=pose_.eye, to=pose_.look.z*-1; const Vec at{dot(e,h.in)+h.radius,dot(e,h.up),dot(e,h.right)};
                if (planet::length(at)>900) { if (course.moving()) dock_.waited=0; else if (dock_.waited>20) dock_.on=false; return; }
                hold(); deck_.enter(at,std::atan2(dot(to,h.right),dot(to,h.in)),std::asin(clampd(dot(to,h.up),-1,1)),h.radius,dock_.level); deck_.to(deck::Stop(dock_.stop)); dock_.on=false; emerge_=0;
            }
        }
        if (!deck_.on()) return;
        if (rooms) {      // the level the lift goes to is made on the way there; one that cannot be made is not gone to
            const int to=deck_.next(); if (!rooms->want(*dev,to) || rooms->broken()) { pageFail(rooms->error().c_str()); roomsBroken=true; rooms->shutdown(*dev); rooms.reset(); deck_.leave(); lastBody=-1; go(stationOf,Spot{planet::direction(0,20),2600,0,0},false); return; }
            const bool there=rooms->ready(*dev,to); deck_.wait(!there); late(!deck_.held(),dt); rooms->keep(*dev,deck_.level(),to,0);
        }
        deck_.step(std::min(dt,.1)); dirty=true;
        if (deck_.out()) { const View v=deckView(); const Axes a=space.axes(stationOf,jd); deck_.leave(); lastBody=-1; course.take(worlds,stationOf,a.in(v.eye),{a.in(v.axes.x),a.in(v.axes.y),a.in(v.axes.z)}); }
    }
    double wider() const { if (crew_.on()) return crew_.room()>=0 ? .95 : .62+.33*planet_smooth((crew_.eye().y-ship::Crew::mouth().y+60)/60); if (deck_.on()) return .62+.33*planet_smooth((deck_.eye().x+60)/60); if (ice_.on()) return .95; if (tide_.on()) return .9; if (halls_.on() || drip_.on() || den_.on()) return .95; if (inCave()) return cave_->below() ? .95 : .62+.33*planet_smooth((52-cave_->eye().z)/22); return way.on() ? .62+.33*planet_smooth((46-way.eye().y)/44) : .62; }
    static double planet_smooth(double t) { t=clampd(t,0,1); return t*t*(3-2*t); }
    /// Daylight on snow at the mouth.
    float3 dayAtMouth() const { if (moonOf<0) return {1,1,1}; const int s=sunOf(moonOf); const double k=.12+.8*clampd(dot(planet::normalize(space.axes(moonOf,jd).in(starward(moonOf,s))),door(way.at()).up)*2.2,0,1); return {float(k),float(k*.985),float(k*.96)}; }
    /// The measured water round the eye, led over from place to place.
    WaterAt waterHere(int body, Vec up, double dt) {
        const double gone=body==waterOf_ ? length(up-waterBy_)*space.bodies[std::size_t(body)].radius : 1e12; waterOf_=body; waterBy_=up;
        const WaterAt o=water_.lead(ground.waters(body,up),gone,dt); if (water_.turning()) dirty=true; return o;
    }
    /// Over the shoals of a sea to the knee the waves keep the silt of the bed afloat (planet/Shoals.h): grey-green, one sees some ten metres. Assumed, as the bed is; nothing grows there, so no threads and leaves.
    /// Of a river among gravel: clear enough to see over it to the other side of a pool, green with what the mountains grind.
    /// A deep lake has let that sink: blue, and one sees four times as far. deep: metres of water there.
    /// murk: silt in it at the eye, 0..1 (planet/Turbid.h); it takes the sight to half a metre and the colour to that of clay.
    /// peat: how much of a bog is round it, 0..1 (planet/Marsh.h): tea, clear for two metres.
    static WaterAt brown(double deep, double murk, double peat=0) {
        const double k=planet_smooth((deep-4)/12), m=1-std::exp(-3*murk); const auto to=[&](double a, double b) { return float(a+(b-a)*m); };
        WaterAt w{planet::Turbid::sight(6.5+19.5*k,murk),{to(.020-.008*k,.115),to(.046-.012*k,.092),to(.040+.012*k,.052)},double(to(.25-.17*k,1)),0,.05*(1-k)*(1-m)}; for (int i=0;i<3;++i) { constexpr float tea[3]={.046f,.031f,.012f}; w.color[std::size_t(i)]+=(tea[i]-w.color[std::size_t(i)])*float(peat*(1-m)); } w.sight=std::min(w.sight,26-23.8*peat); w.peat=std::max(w.peat,.6*peat); return w;
    }
    /// That silt round the eye. It follows the way of the eye, and finer tiles that come lead over to theirs in a second.
    double murkHere(int body, Vec up, double dt) {
        double now=ground.murk(body,up); if (now<0) return murk_<0 ? 0 : murk_; if (rain && rain->host()==body) now=std::min(1.,now*(1+.9*rain->soaked.wet));
        if (murk_<0 || murkOf_!=body) murk_=now; else { const double off=now-murk_; if (std::fabs(off)>.004) dirty=true; murk_=std::fabs(off)>.004 ? murk_+off*std::min(1.,3*dt) : now; } murkOf_=body; return murk_;
    }
    double murk_=-1; int murkOf_=-1;
    static WaterAt stirred() { return {11,{.034f,.052f,.050f},.35,0,0}; }
    planet::WaterRound<WaterAt> water_; int waterOf_=-1; Vec waterBy_{};
    Frame inFrame(double dt, int w, int h) const { Frame f; f.camera=camera; f.width=w; f.height=h; f.seconds=seconds; f.dt=float(dt); return f; }
    /// Nothing outside is seen: a picture of the room alone.
    void frameCosmos(double dt) {
        const Patient patient; tempo.rest(false); cosmos.frame(*dev,dev->framebufferWidth(),dev->framebufferHeight(),dt,tempo.scale()*(tempo.effort()<.75 ? .75 : 1));
        prior=std::exchange(submitted,dev->gpuSubmissionFence()); still=0; dirty=true; ++frames; pageFrame(1);
    }
    /// Beside the film: 0 the film alone, 1 the common scene gets ready behind it in a quarter of the points, 3 in all of them (the fine rest of a place is asked for only then), 2 the common scene is seen and the film waits.
    double filmy_=0;        // 0..1, how much of the film lies over the common scene while that is seen (aside 2)
    bool tight_=false;      // a phone in the film: the ground has less room
    void aside(int k) { if (cosmos.on() && k!=aside_) { aside_=k; behind_=0; turn_=0; every_=3; dirty=true; } }
    /// The film stands, or waits for the place: nobody sees a late picture, so the place gets every second one. While it plays the pictures behind it may take a quarter of the time:
    /// where one costs much they come less often. short_ and long_: the quickest and the slowest picture since the last one behind, ms.
    bool paused_=false, titled_=false; int every_=3;      // titled_: the words before the film stand on a black screen
    double short_=1e9, long_=0;
    bool behind(double gap) {
        if (gap>0 && gap<1500) { short_=std::min(short_,gap); long_=std::max(long_,gap); }
        if (++turn_<(paused_ ? 2 : every_)) return false;
        if (long_>0) every_=std::clamp(int(std::lround((every_+3*(long_-short_)/std::max(short_,4.))/2)),3,12); turn_=0; short_=1e9; long_=0; return true;
    }
    /// The history of the Universe comes or goes; what the common scene holds stays as it is.
    // ---- the halls under the icefall of an icy planet of our own (Hoar.h): from the foot of the ice in through its mouth, and out there again
    struct Mouth { std::string id; double lat=0, lon=0, heading=0; }; std::vector<Mouth> mouths_; hoar::Way halls_; std::unique_ptr<HoarLayer> blue; bool blueBroken=false; int hallsOf=-1; double bluer_=0; Trip under_;
    const Mouth* mouth(int body) const { if (body<0 || std::size_t(body)>=space.bodies.size()) return nullptr; for (const auto& m:mouths_) if (m.id==space.bodies[std::size_t(body)].id) return &m; return nullptr; }
    Spot beforeMouth(const Mouth& m) const { return Spot{planet::direction(m.lat,m.lon),5,m.heading,1.5}; }
    /// The day over the ice: light goes on coming through it a little after the Sun is down.
    double dayInHalls() const { const auto* m=mouth(hallsOf); if (!m) return 1; const Vec to=planet::normalize(space.axes(hallsOf,jd).in(starward(hallsOf,sunOf(hallsOf)))); return .02+.98*planet_smooth(clampd((dot(to,planet::direction(m->lat,m->lon))+.10)/.45,0,1)); }
    /// 0: out, 1: the tunnel, 2: the great hall, 3: over the lake, 4: the blue hall. False where there are none.
    bool burrow(int body, int stop) {
        const auto* m=mouth(body); if (!m || blueBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,4);
        if (halls_.on() && hallsOf==body) { halls_.to(hoar::Stop(stop)); return true; }
        if (!stop) return false;
        go(body,beforeMouth(*m),true); hallsOf=body; under_={true,body,stop,0}; return true;
    }
    void halls(double dt) {
        const int near=home_; const auto* m=mouth(under_.on ? under_.body : halls_.on() ? hallsOf : near); const bool wanted=under_.on || halls_.on() || bluer_>0 || (m && altitude<20000); dt=std::min(dt,.1);
        if (blue && !wanted) { blue->shutdown(*dev); blue.reset(); }
        if (wanted && !blue && !blueBroken) { blue=std::make_unique<HoarLayer>(); if (!blue->init(*dev,lean,true)) { pageFail(blue->error().c_str()); blueBroken=true; blue.reset(); under_.on=false; bluer_=0; } }
        if (!blue || !m) return; const bool built=blue->ready(*dev);
        if (under_.on && !course.flying() && course.body()==under_.body && frames>2 && pose_.body==under_.body) {
            under_.waited+=std::min(dt,.5); dirty=true; if (blue->broken()) { pageFail(blue->error().c_str()); blueBroken=true; under_.on=false; bluer_=0; return; }
            if (built) {
                if (altitude>400) { if (course.moving()) under_.waited=0; else if (under_.waited>20) under_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
                if (bluer_<=0) { halls_.enter(); halls_.leave(); } bluer_+=dt*.8;
                if (bluer_>=1) { bluer_=1; hold(); halls_.enter(); halls_.to(hoar::Stop(under_.stop)); under_.on=false; }
            }
            return;
        }
        if (halls_.on()) { halls_.step(dt); dirty=true; if (halls_.out()) { const Spot at=beforeMouth(*m); const int body=hallsOf; halls_.leave(); lastBody=-1; go(body,Spot{at.direction,at.distance,at.heading+kPi,at.tilt},false); bluer_=1; } return; }
        if (bluer_>0) { bluer_=std::max(0.,bluer_-dt*.8); dirty=true; }
    }
    // ---- «Капель», the settlement in the rock beside the town of Arrakis (Cistern.h): through the door at the end of the yard and out there again
    std::vector<Mouth> gates_; cistern::Way drip_; std::unique_ptr<CisternLayer> cistern_; bool dripBroken=false; int dripOf=-1; double gloom_=0, dripAsked_=-1e9; Trip seep_;
    const Mouth* gate(int body) const { if (body<0 || std::size_t(body)>=space.bodies.size()) return nullptr; for (const auto& m:gates_) if (m.id==space.bodies[std::size_t(body)].id) return &m; return nullptr; }
    /// The sun over the slit; at night only the lamps are left.
    float3 dayInCistern() const { const auto* m=gate(dripOf); double k=1; if (m) { const Vec to=planet::normalize(space.axes(dripOf,jd).in(starward(dripOf,sunOf(dripOf)))); k=.012+.988*planet_smooth(clampd((dot(to,planet::direction(m->lat,m->lon))+.05)/.40,0,1)); } return {float(k),float(k*.93),float(k*.80)}; }
    /// 0: out, 1: the shore, 2: over the water, 3: the upper ring. False where there is none.
    bool seep(int body, int stop) {
        const auto* m=gate(body); if (!m || dripBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,3);
        if (drip_.on() && dripOf==body) { drip_.to(cistern::Stop(stop)); return true; }
        if (!stop) return false;
        go(body,beforeMouth(*m),true); dripOf=body; seep_={true,body,stop,0}; return true;
    }
    void cisterns(double dt) {
        const int near=home_; const auto* m=gate(seep_.on ? seep_.body : drip_.on() ? dripOf : near); const bool wanted=seep_.on || drip_.on() || gloom_>0; dt=std::min(dt,.1);
        if (cistern_ && !wanted && !(m && altitude<20000)) { cistern_->shutdown(*dev); cistern_.reset(); }
        if (!m || dripBroken || !(wanted || cistern_)) return; if (dripOf<0) dripOf=near;
        if (!cistern_) { cistern_=std::make_unique<CisternLayer>(); dripAsked_=-1e9; if (!cistern_->init(*dev,lean)) { pageFail(cistern_->error().c_str()); dripBroken=true; cistern_->shutdown(*dev); cistern_.reset(); seep_.on=false; gloom_=0; return; } }
        if (!cistern_->ready() && seconds-dripAsked_>30 && pageRoom()>0 && pageGrow("cistern",dripOf,0,lean ? 1 : 0,0,0,0)) dripAsked_=seconds;
        if (seep_.on && !course.flying() && course.body()==seep_.body && frames>2 && pose_.body==seep_.body) {
            seep_.waited+=std::min(dt,.5); dirty=true; if (!cistern_->ready()) return;
            if (altitude>400) { if (course.moving()) seep_.waited=0; else if (seep_.waited>20) seep_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
            gloom_+=dt*.8; if (gloom_>=1) { gloom_=1; hold(); drip_.enter(); drip_.to(cistern::Stop(seep_.stop)); seep_.on=false; } return;
        }
        if (drip_.on()) { drip_.step(dt); dirty=true; if (drip_.out()) { const Spot at=beforeMouth(*m); const int body=dripOf; drip_.leave(); lastBody=-1; go(body,Spot{at.direction,at.distance,at.heading+kPi,at.tilt},false); gloom_=1; } return; }
        if (gloom_>0) { gloom_=std::max(0.,gloom_-dt*.8); dirty=true; }
    }
    // ---- places under the ground of own planets (Grotto.h, GrottoLayer.h): caves of living light, grottos in glaciers, flooded halls, druses; one of them at a time is in memory
    struct Den { Mouth at; grotto::Spec spec; GrottoLook look; }; std::vector<Den> dens_; grotto::Way den_; std::unique_ptr<GrottoLayer> grot_; bool grotBroken=false; int denOf=-1, denAt=0; double pall_=0, denAsked_=-1e9; Trip sink_;
    /// Place number `which` of a body, in the order the page gave them.
    const Den* den(int body, int which) const { if (body<0 || std::size_t(body)>=space.bodies.size() || which<0) return nullptr; for (const auto& d:dens_) if (d.at.id==space.bodies[std::size_t(body)].id && which--==0) return &d; return nullptr; }
    Spot beforeDen(const Den& d) const { return grotto::wet(d.spec.kind) ? Spot{planet::direction(d.at.lat,d.at.lon),15,d.at.heading,.75} : Spot{planet::direction(d.at.lat,d.at.lon),10,d.at.heading,1.40}; }
    /// Out again: before the mouth, with one's back to it.
    Spot offDen(const Den& d, double radius) const { Spot s=beforeDen(d); if (!grotto::wet(d.spec.kind)) { const Vec z=s.direction, e=planet::normalize(planet::cross(Vec{0,1,0},z)), n=planet::cross(z,e); s.direction=planet::normalize(z*radius-(n*std::cos(s.heading)+e*std::sin(s.heading))*(s.distance+4)); } s.heading+=kPi; return s; }
    float3 dayInDen() const { const auto* d=den(denOf,denAt); double k=1; if (d) { const Vec to=planet::normalize(space.axes(denOf,jd).in(starward(denOf,sunOf(denOf)))); k=.006+.994*planet_smooth(clampd((dot(to,planet::direction(d->at.lat,d->at.lon))+.08)/.42,0,1)); } return {float(k),float(k*.97),float(k*.92)}; }
    const GrottoLook& lookInDen() const { static const GrottoLook plain; const auto* d=den(denOf,denAt); return d ? d->look : plain; }
    /// stop as grotto::Stop, 0: out. False where there is no such place.
    bool descend(int body, int which, int stop) {
        const auto* d=den(body,which); if (!d || grotBroken || aged>=0) return false; dirty=true; stop=std::clamp(stop,0,int(grotto::Nook));
        if (den_.on() && denOf==body && denAt==which) { den_.to(grotto::Stop(stop)); return true; }
        if (!stop) return false;
        go(body,beforeDen(*d),true); denOf=body; denAt=which; sink_={true,body,stop,0}; denAsked_=-1e9; return true;
    }
    void dens(double dt) {
        const bool wanted=sink_.on || den_.on() || pall_>0; const auto* d=den(denOf,denAt); dt=std::min(dt,.1); if (grot_ && !wanted && (home_!=denOf || altitude>20000 || !d)) { grot_->shutdown(*dev); grot_.reset(); } if (!wanted) return;
        if (!d) { if (den_.on()) { den_.leave(); lastBody=-1; } sink_.on=false; pall_=0; dirty=true; return; }      // the planet has been made anew without it
        if (den_.on() && !(den_.spec()==d->spec)) { den_.enter(d->spec); den_.to(grotto::Hall); pall_=1; }
        if (grot_ && grot_->kind()!=d->spec.kind) { grot_->shutdown(*dev); grot_.reset(); }
        if (!grot_) { grot_=std::make_unique<GrottoLayer>(); denAsked_=-1e9; if (!grot_->init(*dev,d->spec.kind,lean)) { pageFail(grot_->error().c_str()); grotBroken=true; grot_->shutdown(*dev); grot_.reset(); sink_.on=false; if (den_.on()) { den_.leave(); lastBody=-1; } pall_=0; return; } }
        const bool built=grot_->ready(d->spec); if (!built && seconds-denAsked_>30 && pageRoom()>0 && pageGrow("grotto",denOf,0,lean ? 1 : 0,int(d->spec.seed),d->spec.code(),0)) denAsked_=seconds;
        if (sink_.on && !course.flying() && course.body()==sink_.body && frames>2 && pose_.body==sink_.body) {
            sink_.waited+=std::min(dt,.5); dirty=true; if (!built) return;
            if (altitude>400) { if (course.moving()) sink_.waited=0; else if (sink_.waited>20) sink_.on=false; return; }      // the flight has not begun yet, or a hand has led it elsewhere
            pall_+=dt*.8; if (pall_>=1) { pall_=1; hold(); den_.enter(d->spec); den_.to(grotto::Stop(sink_.stop)); sink_.on=false; } return;
        }
        if (den_.on()) { pall_=built ? std::max(0.,pall_-dt*.8) : 1; if (built) den_.step(dt); dirty=true; if (den_.out()) { const int body=denOf; const Spot off=offDen(*d,space.bodies[std::size_t(body)].radius); den_.leave(); lastBody=-1; go(body,off,false); pall_=1; } return; }
        if (pall_>0) { pall_=std::max(0.,pall_-dt*.8); dirty=true; }
    }
    int history(bool on) {
        dirty=true; aside_=0; if (!on) { cosmos.shutdown(*dev); lastBody=-1; return 1; } if (cosmos.on()) return 1;
        if (cosmos.init(*dev,lean ? CosmosQuality::phone() : CosmosQuality{})) return 1;
        pageFail(("history of the Universe: "+cosmos.error()).c_str()); cosmos.shutdown(*dev); return 0;
    }
    std::vector<int> crewRooms() { auto all=crew_.seen(); all.erase(std::remove_if(all.begin(),all.end(),[&](int i) { return i!=crew_.room() && !shipRoom(i); }),all.end()); return all; }
    void frameInside(double dt, int outW, int outH) {
        const bool crew=crew_.on(), den=!crew && den_.on(), drip=!crew && !den && drip_.on(), hall=!crew && !den && !drip && halls_.on(), ship=!crew && !den && !drip && !hall && deck_.on(), ice=!crew && !den && !drip && !hall && !ship && ice_.on(), tide=!crew && !den && !drip && !hall && !ship && !ice && tide_.on(), cave=!crew && !den && !drip && !hall && !ship && !ice && !tide && inCave(); altitude=den ? std::max(den_.eye().z,1.) : drip ? std::max(drip_.eye().z,1.) : hall ? std::max(halls_.eye().y,1.) : crew || ship || cave ? 1 : ice ? std::max(ice_.eye().y,1.) : tide ? std::max(tide_.eye().y,1.) : way.eye().y; home_=crew ? crewOf : den ? denOf : drip ? dripOf : hall ? hallsOf : ship ? stationOf : ice ? iceOf : tide ? tideOf : cave ? caveOf : moonOf; submerged=false; labels.clear(); share=1; tiles=0; still=0;
        camera=render::Camera{}; camera.fovY=float(wider()); camera.zNear=kNear; camera.zFar=kFar; camera.distance=1; camera.setPose({0,0,0},{0,0,0,1}); const View v=course.view(); camera.lensShift={float(v.lens[0]),float(v.lens[1])};
        const bool goes=crew ? crew_.moving() : den ? den_.moving() : drip ? drip_.moving() : hall ? halls_.moving() : ship ? deck_.moving() : ice ? ice_.moving() : tide ? tide_.moving() : cave ? cave_->moving() : way.moving(); tempo.rest(false);      // smoke and water move while the eye rests: the picture never does, so its size follows the card all the time
        finish.set(prisma,{.history=.75f,.unit=1,.reach=8,.corners=false,.film=!crew && !den && !drip && !hall && !ship && !ice && !tide && !cave && way.wet(),.cinema=crew || den || drip || hall || ship || cave ? 2 : 0,.lean=lean,.scale=float(tempo.scale()),.shake=goes ? .001f : .35f,.street=0});
        if (goes) prisma.resetMotionHistory();
        const auto [w,h]=prisma.renderSizeForOutput(outW,outH);
        const auto shaken=prisma.jitteredCamera(camera,w,h); Frame f=inFrame(dt,w,h); f.camera=shaken; if (crew) cabins->prepare(crewPlace(),f,shipSun(crewOf),crewRooms()); else if (den) grot_->prepare(den_,lookInDen(),f,dayInDen(),std::max(den_.dark(),pall_)); else if (drip) cistern_->prepare(drip_,f,dayInCistern(),drip_.dark()); else if (hall) blue->prepare(halls_,f,dayInHalls()); else if (ship) rooms->prepare(deck_,f,sunInRooms(deck_.level()),rimInRooms(deck_.level())); else if (ice) glacier->prepare(ice_,f); else if (tide) ocean->prepare(tideView(),f); else if (cave) caves->prepare(*dev,*cave_,f,dayInCaves(),spires->dark(),spires->spec(),cave_->dark()); else deep->prepare(way,f,dayAtMouth());
        renderer.setShadowQuality(render::ShadowQuality::Off); renderer.beginScene(shaken,w,h);
        renderer.drawCustom([&](gfx::Device& d) { const Patient patient; bindSun(renderer); if (crew) cabins->draw(d); else if (den) grot_->draw(d,[this] { bindSun(renderer); }); else if (drip) cistern_->draw(d,[this] { bindSun(renderer); }); else if (hall) blue->draw(d); else if (ship) rooms->draw(d); else if (ice) glacier->draw(d); else if (tide) ocean->draw(d); else if (cave) caves->draw(d,[this] { bindSun(renderer); }); else deep->draw(d); });
        gfx::PassDesc pass; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0; renderer.render(pass,&prisma); renderer.resolvePrisma(); dev->endPass();
        prior=std::exchange(submitted,dev->gpuSubmissionFence()); renderer.collectRetiredTargets(); if (pageLate()) dirty=true; lastBody=-1; ++frames; pageFrame(1);
    }
    /// The pointer is over the name of a place, or a finger is on it: its ground is asked for, behind all that is in the picture. Said again or forgotten.
    void scout(int body, const Spot& at) { if (body<0 || std::size_t(body)>=space.bodies.size() || !(at.distance>0)) return; hinted_={body,at,seconds}; hinted_.at.direction=normalize(at.direction); dirty=true; }
    void go(int body, const Spot& at, bool fly) {
        rail_.body=-1; later.on=false; fall.leave(); quit(); const auto spot=at.distance>0 ? std::optional<Spot>(at) : std::nullopt;
        if (fly && ready && surface()) { after_={2,body,spot}; return; }        // up through the water first
        hold();
        worlds.date=jd;
        // From an airliner or a train to a place near it: the same camera over the ground, and a flight from there. The way by the overview would lose both.
        if (const auto* c=craftAt(course.body()); fly && ready && spot && c && c->body==body && flies(c->id) && !course.flying()) {
            const auto a=worlds.anchor(body); const auto& v=course.view(); const Vec eye=v.eyeFrom(worlds,body); if (length(eye-normalize(spot->direction)*a.radius)<a.radius*.15) course.take(worlds,body,eye,{a.axes.in(v.axes.x),a.axes.in(v.axes.y),a.axes.in(v.axes.z)});
        }
        if (fly && ready) course.fly(worlds,body,spot); else course.start(worlds,body,spot);
        if (!fly || !ready) cut_=seconds;
        if (spot) landing={body,normalize(spot->direction),spot->distance,seconds,spot->tilt,spot->heading}; else landing.body=-1;
        arrival_.begin(seconds); course.expect(fly && ready && spot && !atOnce ? arrival_.usual() : 0); hinted_.body=-1; dirty=true;
    }

    /// The camera of a film: a place for each picture, one following the other, so the smoothing of the picture goes on.
    /// How much lower the picture lies than the camera looks, in shares of its height: for the film on an upright screen, whose words lie over the sky. Near the ground layout() has no say.
    double lowered=0;
    void ride(int body, const Spot& at) { if (raft.on()) hold(); rail_.body=-1; later.on=false; follow.leave(); course.start(worlds,body,at,true); landing={body,normalize(at.direction),at.distance,seconds}; dirty=true; }
    /// And on the way from one body to another: Course::between().
    void between(int from, const Spot& a, int to, const Spot& b, double k) { if (raft.on()) hold(); rail_.body=-1; later.on=false; follow.leave(); course.between(worlds,from,a,to,b,k); landing={to,normalize(b.direction),b.distance,seconds}; dirty=true; }
    /// And one whose eyes rest on no ground: down through the clouds of a giant, up again and through its rings. eye: metres from the middle; it, the look and the up in the axes of the body.
    /// The stones of a ring stand still meanwhile, and one that is in the way pushes the eye aside softly.
    struct { int body=-1; Vec eye, aside; Axes look; } rail_;
    bool rail(int body, Vec eye, Vec ahead, Vec up) {
        if (body<0 || std::size_t(body)>=space.bodies.size() || !std::isfinite(dot(eye,eye)+dot(ahead,ahead)+dot(up,up)) || length(cross(ahead,up))<1e-6) return false;
        if (raft.on()) hold(); later.on=false; const Vec back=normalize(ahead)*-1, right=normalize(cross(up,back)), dir=normalize(eye);
        if (rail_.body!=body) rail_.aside={};
        rail_.body=body; rail_.look={right,cross(back,right),back};
        if (rings && rings->has(body) && std::fabs(eye.y)<60) for (int k=0;k<3;++k) { const auto n=rings->closest(body,eye+rail_.aside); if (n.radius<=0 || n.gap>=kBerth) break; const Vec d=eye+rail_.aside-n.at; if (const double l=length(d);l>0) rail_.aside=rail_.aside+d*((kBerth-n.gap)/l); }
        else rail_.aside=rail_.aside*.97;
        rail_.eye=eye+rail_.aside; const double far=std::max(length(eye)-space.bodies[std::size_t(body)].radius,3e5);
        course.start(worlds,body,Spot{dir,far,0,0}); landing={body,dir,far,seconds}; return dirty=true;
    }
    static constexpr double kBerth=.8;
    /// Among the rings or on the way there: how far the crowd of blocks is, m; from within the air of the planet they count as far.
    bool ringed(int body) const { return raft.on() ? raft.body()==body : rail_.body==body && rings && rings->has(body); }
    double ringRoom(int body) const {
        const auto b=bandOf(body); if (raft.on()) return raft.room(b);
        const Vec& e=rail_.eye; const double r=std::hypot(e.x,e.z), room=std::hypot(std::max(std::fabs(e.y)-RingEye::kSlab,0.),std::max({b.inner-r,r-b.outer,0.})), t=clampd((1.14-length(e)/space.bodies[std::size_t(body)].radius)/.1,0,1); return std::max(room,1.)*(1+40*t*t*(3-2*t));
    }
    /// Another body takes the place of one, on the same spot and of the same size: the picture and the wheel go on as they were.
    void swap(int from, int to, const Spot& at) {
        if (from<0 || pose_.body!=from || course.body()!=from || course.flying()) { go(to,at,false); return; }
        later.on=false; fall.leave(); quit(); hold(); worlds.date=jd; course.pass(worlds,to,pose_.eye,pose_.look); pose_.body=to; if (landing.body==from) landing.body=to;
        // The hour and the season somebody chose stay over the same place.
        if (starOf==from) starOf=to; if (chosenOf==from) chosenOf=to; cut_=seconds; dirty=true;
    }

    render::Camera camera;

    /// The page shows the picture from now on.
    void shown() { lately=false; if (clouds) clouds->hurry(false); }
    std::pair<int,int> laid(int body, Vec dir, double distance) { return {ground.depth(body,dir,true),ground.depthFor(space.bodies[std::size_t(body)].radius,distance)}; }
    bool grounded(int body) const { return body>=0 && ground.has(body); }
    /// The page makes the ground of this body: a flight there goes slowly until become() or -1.
    int making=-1;
    void become(int from, int to) {
        if (from<0 || to<0 || std::size_t(to)>=space.bodies.size()) return;
        worlds.date=jd; course.become(worlds,from,to); for (int* i:{&landing.body,&later.body,&after_.body,&pose_.body,&goal,&making}) if (*i==from) *i=to; dirty=true;
    }
    void lift(bool more) { if (more) { course.lift(true); dirty=true; } else if (ready && !surface()) { later.on=false; fall.leave(); quit(); hold(); course.lift(); dirty=true; } }
    bool await(int body) { awaited=body; dirty=true; return body>=0 && ground.has(body); }
    /// Its files did not come: it stays a plain ball, and nobody waits for more.
    void bald(int i) { extra[std::size_t(i)].globe=false; dirty=true; }
    double soundOf(Vec dir) const { double h=-4000, sea=1; if (seaOf==ground.wading) { if (Ground::Pool p; pool(seaOf,dir,p)) return p.bed; return ground.height(seaOf,dir,space.bodies[std::size_t(seaOf)].radius,h) ? h : ground.tide+1; }
        ground.height(seaOf,dir,space.bodies[std::size_t(seaOf)].radius,h,&sea); h=h<0 && sea<0 ? 1 : h;
        // Water to the knee feels every ripple of the bed: the cells of the sea, two metres wide, would show as squares. Over shoals it is told one depth.
        // What a coarse tile holds for a hollow may be a shoal when finer ones come, and the sea asks again only a little at a time: its waves, as high as over the
        // deep, would lay the drawn bed bare. Until tiles come that fit the distance it is told shoals, whose waves stay above any bed. Such a planet has no land.
        const double knee=extra[std::size_t(seaOf)].knee, R=space.bodies[std::size_t(seaOf)].radius;
        if (knee>0) {
            const int level=ground.depth(seaOf,dir,true); const double step=level<0 ? 1e30 : planet::Tile{0,level,0,0}.side(R)/kMesh;
            h=step>std::max(20.,length(dir*R-pose_.eye)/50) ? -knee : std::min(h,-knee);
            if (h>-5*knee) { const double t=clampd((-h/knee-2.4)/2.6,0,1); h=-knee+(h+knee)*t*t*(3-2*t); }
        }
        return h; }
    /// The same for a phone. The sea asks for some fifteen hundred cells of its bed a frame again and again, for tiles may have come since: a cell
    /// that has an answer keeps it until its tiles change. Then all are worked out anew: where the sea still believes in land of a coarse tile it draws no
    /// water, and pale patches of the bed lie open in it.
    double shoal(Vec dir) {
        if (sounded.empty()) sounded.resize(std::size_t(1)<<17);
        std::uint64_t k=(std::bit_cast<std::uint64_t>(dir.x)*0x9E3779B97F4A7C15ull^std::bit_cast<std::uint64_t>(dir.z))*0xD6E8FEB86659FD93ull; auto& s=sounded[std::size_t(k>>47)];
        const float x=float(dir.x), y=float(dir.y), z=float(dir.z); const std::uint32_t now=ground.version()+(seaOf==ground.wading ? 0x80000000u : 0u);
        if (s.body==seaOf && s.key==k && s.x==x && s.y==y && s.z==z && s.at==now) return s.high;
        s={x,y,z,float(soundOf(dir)),k,now,seaOf}; return s.high;
    }
    /// Whether the eye is over a canyon whose beds are known.
    bool bedded(int body) const { double base, west, share; return body==earth && planet::Strata::at(planet::normalize(views[std::size_t(body)].frame.eye),base,west,share); }
    void need(int i, int what) { if (!(extra[std::size_t(i)].asked&what)) { extra[std::size_t(i)].asked|=what; pageNeed(i,what); } }
    /// What only a near look needs goes when the body is far behind; need() brings it again.
    void leave(int i) {
        auto& x=extra[std::size_t(i)]; x.asked&=~368; macro.drop(*dev,i); ground.rest(*dev,i); for (const auto& l:layers) l->rest(*dev,i);
        for (auto* t:{&x.photo,&x.finer}) if (t->valid()) { dev->destroyTexture(*t); *t={}; } views[std::size_t(i)].photo={}; x.photoWide=0; x.packing.reset();
    }
    void unmask(int i) {
        auto& x=extra[std::size_t(i)]; x.asked&=~1; if (!x.skin.map.valid()) return;
        dev->destroyTexture(x.skin.map); x.skin.map={}; if (giant) giant->skin(i,x.skin.map,x.skin.rings);
    }
    gfx::Device* device() const { return dev; }
    const std::vector<Name>& names() const { return labels; }
    /// The trees of a body: names of its models with commas, then those its towns lack; empty when they stand already or none grow.
    std::string wood(int i) const {
        std::string o; const auto& w=extra[std::size_t(i)].wood; if (!forest || !w) return o; if (forest->grows(i)) return forest->lacks(i);
        for (const auto& k:w->wood.kinds) { if (!o.empty()) o+=','; o+=k.model; }
        return o;
    }
    void tree(const char* text, const std::uint8_t* bin, int size) {
        const Json q=Json::parse(text); if (!forest) return;
        if (!forest->begin(*dev,q["name"].str(),{{reinterpret_cast<const char*>(bin),std::size_t(size)},q["leaves"].str(),q["relief"].str(),q["bark"].str(),q["rind"].str()})) pageFail(forest->error().c_str());
    }
    bool crown(const char* name, const std::uint8_t* bin, int size) { return forest && forest->dress(*dev,name,{reinterpret_cast<const char*>(bin),std::size_t(size)}); }
    /// The next mesh of that model; false: it is whole.
    bool treeMore(const char* name) { if (!forest) return false; if (!forest->more(*dev,name)) pageFail(forest->error().c_str()); return forest->making(name); }
    /// Whether this page takes its pictures packed (Etc.h): a phone whose card knows the format.
    bool packs() const { return lean && etcFits(*dev); }
    void bark(const char* name, int side, const std::uint8_t* levels, std::size_t size, bool repeat) { if (forest) forest->packed(*dev,name,side,levels,size,repeat); }
    void bark(const char* name, int w, int h, const std::uint8_t* rgba, bool repeat) { if (forest) forest->picture(*dev,name,{w,h,rgba},repeat); }
    void plant(int i) { if (const auto& w=extra[std::size_t(i)].wood; forest && w && (extra[std::size_t(i)].asked&64) && forest->stocked(*w) && !forest->add(i,*w)) pageFail(forest->error().c_str()); if (isles && isles->body()==i && forest && !forest->hosts(i)) isles->replant(); dirty=true; }
    /// How bright the land is by place, linear: 512 by 256 means of the body's picture, coarse enough to change smoothly on the way.
    static constexpr int kShades=512;
    static std::vector<float> shadesOf(int w, int h, const std::uint8_t* rgba) {
        constexpr int W=kShades, H=W/2; if (w<W || h<H) return {};
        std::vector<float> sum(W*H), count(W*H);
        float r[256], g[256], b[256]; for (int v=0;v<256;++v) { const float l=float(v*v)/65025; r[v]=.2126f*l; g[v]=.7152f*l; b[v]=.0722f*l; }
        std::vector<int> column(static_cast<std::size_t>(w)); for (int x=0;x<w;++x) column[std::size_t(x)]=int(std::size_t(x)*W/w);
        for (int y=0;y<h;++y) {
            const std::uint8_t* c=rgba+std::size_t(y)*w*4; const auto row=std::size_t(y)*H/h*W;
            for (int x=0;x<w;++x,c+=4) { const auto to=row+std::size_t(column[std::size_t(x)]); sum[to]+=r[c[0]]+g[c[1]]+b[c[2]]; ++count[to]; }
        }
        for (std::size_t i=0;i<sum.size();++i) sum[i]/=count[i];
        return sum;
    }
    static double shadeAt(const std::vector<float>& s, Vec d) {
        constexpr int W=kShades, H=W/2;
        const double u=(planet::longitude(d)/360+.5)*W-.5, v=clampd((.5-planet::latitude(d)/180)*H-.5,0,H-1); const int i=int(std::floor(u)), j=std::min(int(v),H-2); const double a=u-i, b=v-j;
        const auto at=[&](int x, int y) { return double(s[std::size_t(y*W+(x%W+W)%W)]); };
        return std::lerp(std::lerp(at(i,j),at(i+1,j),a),std::lerp(at(i,j+1),at(i+1,j+1),a),b);
    }
    /// what: 1 the body's colour, 2 its rings, 4 its clouds (need(): its ground), 16 what lies on it; body -1: 0 the Milky Way, 1 the Galaxy
    /// Somebody is beyond our Galaxy or goes there: then the page brings the others.
    /// Other galaxies are drawn brighter than they are; at a cluster they would be taken for its stars. .2 at it, 1 far from it.
    double outskirts() const {
        const auto& v=course.view(); if (craftAt(v.body)) return 1; const auto& b=space.bodies[std::size_t(v.body)]; if (b.look!=Body::Place || b.fit<=0 || Galaxies::own(b)) return 1;
        return .2+.8*course::smooth(std::log(3.),std::log(40.),std::log(std::max(length(v.eye)/(b.radius*b.fit),1.)));
    }
    bool abroadBound() const {
        const int to=space.root(hostOf(course.wanted())); const auto& v=course.view(); return (to>=0 && abroad(space.place(to,jd))>0) || abroad(worlds.place(v.body)+v.eye)>0;
    }
    /// galaxies.bin and the picture of the discs; nothing: given back.
    void others(const std::uint8_t* p, int size, int w, int h, const std::uint8_t* rgba) {
        galaxies.shutdown(*dev); dirty=true; if (!p) return;
        dev->setDeferredShaderBuild(true); const bool ok=galaxies.init(*dev,lean ? GalaxyQuality::phone() : GalaxyQuality{}); dev->setDeferredShaderBuild(false);
        if (!ok || !galaxies.data(*dev,p,std::size_t(size))) { pageFail(("galaxies: "+galaxies.error()).c_str()); galaxies.shutdown(*dev); return; }
        galaxies.picture(*dev,w,h,rgba);
    }
    /// Whose stars are wanted: the cluster or nebula somebody is at or on the way to; -1: nobody's; -2: all of them, the Galaxy is seen from outside.
    int placeBound() const {
        for (const int b:{hostOf(course.wanted()),hostOf(course.body())}) if (space.airy(b) && !Galaxies::own(space.bodies[std::size_t(b)])) return b;
        return !lean && galaxies.ready() ? -2 : -1;
    }
    /// Number of the nebula whose files are wanted, in the order of the list; -1: none.
    int nebulaBound() const {
        const int to=space.root(hostOf(course.wanted())); const auto& v=course.view(); const Vec eye=(worlds.place(v.body)+v.eye)*(1/Nebulae::kPc);
        return nebulae.wanted(eye,to>=0 ? space.place(to,jd)*(1/Nebulae::kPc) : eye);
    }
    /// A nebula: its file and three pictures (8 x 8 slices of gas and of dust, 1024 wide; the fine one); no bytes: given back.
    void nebula(int which, const std::uint8_t* p, int size, const std::uint8_t* gas, const std::uint8_t* dust, const std::uint8_t* fine, int w, int h) {
        dirty=true; if (!p) { nebulae.shutdown(*dev); return; }
        if (!nebulae.made()) { dev->setDeferredShaderBuild(true); const bool ok=nebulae.init(*dev,lean ? NebulaeQuality::phone() : NebulaeQuality{}); dev->setDeferredShaderBuild(false); if (!ok) { pageFail(("nebulae: "+nebulae.error()).c_str()); nebulae.shutdown(*dev); return; } }
        if (!nebulae.data(*dev,which,p,std::size_t(size),gas,dust,fine,w,h)) { pageFail("nebulae: files do not fit"); nebulae.shutdown(*dev); }
    }
    /// clusters.bin; nothing: given back.
    void crowds(const std::uint8_t* p, int size) {
        clusters.shutdown(*dev); dirty=true; if (!p) return;
        dev->setDeferredShaderBuild(true); const bool ok=clusters.init(*dev,lean ? ClusterQuality::phone() : ClusterQuality{}); dev->setDeferredShaderBuild(false);
        if (!ok || !clusters.data(*dev,p,std::size_t(size))) { pageFail(("clusters: "+clusters.error()).c_str()); clusters.shutdown(*dev); return; }
        clusters.hosts(space);
    }
    void picture(int i, int what, int w, int h, const std::uint8_t* rgba) {
        if (i<0) { stars.picture(*dev,Sky::Picture(what),w,h,rgba); dirty=true; return; }
        auto& x=extra[std::size_t(i)]; if (space.bodies[std::size_t(i)].gone) return;
        if (what==4) { x.clouds.layer=rgba; x.clouds.layerWidth=w; x.clouds.layerHeight=h; if (clouds && x.cloudy && !clouds->add(*dev,i,x.clouds)) pageFail(clouds->error().c_str()); if (wished && i==home_) overcast(i); x.clouds.layer=nullptr; dirty=true; return; }
        if (what==2 && rings) {
            const auto& b=space.bodies[std::size_t(i)]; RingSet s=ringsOf(b.id); s.radius=b.radius; if (b.flat>0) s.flattening=b.flat; s.inner=b.rings[0]/b.radius; s.outer=b.rings[1]/b.radius; if (b.id!="saturn" && s.known) s.gain=x.skin.gain; if (!s.known) s.gm=x.gravity*b.radius*b.radius;
            s.profile=rgba; s.profileWidth=w; s.profileHeight=h; if (!rings->add(*dev,i,s)) pageFail("rings: no picture");
            // A place in the rings becomes the block that is really there.
            moor(i);
        }
        if (what==1 && !(x.asked&1)) return;                       // left before it came
        if (what!=2 && x.shades.empty()) x.shades=shadesOf(w,h,rgba);
        (what==2 ? x.skin.rings : x.skin.map)=what==1 ? Bc7::picture(*dev,w,h,rgba,"face of a world") : plain(w,h,rgba); if (giant && what!=128) giant->skin(i,x.skin.map,x.skin.rings); dirty=true;
    }
    gfx::TextureHandle plain(int w, int h, const std::uint8_t* rgba) { gfx::TextureDesc t; t.width=w; t.height=h; t.data=rgba; t.mipmaps=true; return dev->createTexture(t); }
    /// The land as a satellite saw it, in pieces: a browser hands out a large picture only so.
    void photo(int i, int w, int h, int x, int y, int pw, int ph, const std::uint8_t* rgba) {
        if (!(extra[std::size_t(i)].asked&32)) return;             // left before it came
        // The finer one takes the place of the first when its last square is here.
        auto& e=extra[std::size_t(i)]; if (e.photo.valid() && w<e.photoWide) return; const bool finer=e.photo.valid() && w>e.photoWide; auto& t=finer ? e.finer : e.photo; if (!finer) e.photoWide=w;
        bool last=x+pw>=w && y+ph>=h;
        if (!rgba) {                    // all of it at once, packed by a worker
            const auto made=Bc7::taken(*dev,w,h,"World photo"); if (!made.valid()) return; if (t.valid()) dev->destroyTexture(t); t=made; e.packing.reset(); dirty=true;
        } else
        if (Bc7::fits(*dev)) {          // a quarter of the memory; the texture is made when the last square is here
            if (e.packing && e.packing->width()>w) return;
            if (!e.packing || e.packing->width()!=w) e.packing=std::make_unique<Bc7>(w,h);
            e.packing->add(x,y,pw,ph,rgba); if (last=e.packing->whole(); !last) return;
            t=e.packing->texture(*dev,"World photo"); e.packing.reset(); dirty=true;
        } else {
        if (!t.valid()) { gfx::TextureDesc d; d.width=w; d.height=h; d.mipmaps=true; d.label="World photo"; t=dev->createTexture(d); }
        gfx::TextureUploadDesc u; u.x=x; u.y=y; u.width=pw; u.height=ph; u.rowPitchBytes=pw*4; u.slicePitchBytes=pw*ph*4; u.data=rgba; dev->updateTextureRegion(t,u); dirty=true;
        }
        if (finer && last && t.valid()) { dev->destroyTexture(e.photo); e.photo=e.finer; e.finer={}; e.photoWide=w; views[std::size_t(i)].photo=e.photo; }
    }
    void poor(const Ground::Key& k) { ground.poor(k); }
    bool old(const Ground::Key& k, std::uint32_t prints) const { return ground.old(k,prints); }
    void draft(const Ground::Key& k) { ground.draft(k); }
    void sheet(int body, int face, int level, int x, int y, const Sheet* s) { ground.take(*dev,{body,face,level,x,y},*s,space.bodies[std::size_t(body)].radius); dirty=true; }

    /// A phone that can not keep up draws a fifth less to a side, one step below what the platform chose for it; Tempo does the rest. It is given back
    /// after a quiet stretch, a longer one each time it did not hold.
    void pace() {
        if (!lean) return; const double now=emscripten_get_now(), ms=now-drew_; drew_=now; if (ms>2500) { slow_=quick_=0; return; }
        // Under eleven pictures a second it is made smaller, over eighteen it is given back: a full picture takes half as long again, so the two do not chase
        // each other. What holds the page while things arrive says nothing about pixels.
        slow_=share<1 ? 0 : ms>90 ? slow_+(ms>150 ? 2 : 1) : std::max(slow_-1,0); quick_=ms<55 ? quick_+1 : std::max(quick_-4,0);
        const int to=slow_>12 ? 1 : quick_>patience_ ? 0 : scale_; if (to==scale_) return;
        if (!to) back_=now; else patience_=back_>0 && now-back_<15000 ? std::min(patience_*2,640) : 40;
        const double own=pageShare(); scale_=to; slow_=quick_=0; char k[16]; std::snprintf(k,sizeof k,"%.4f",own*.8);
        if (to) setenv("AIVERSE_RENDER_SCALE",k,1); else unsetenv("AIVERSE_RENDER_SCALE"); pageResize(); dirty=true;
    }
    int sizedW_=0, sizedH_=0; double sizedAt_=0;
    double held=0;                              // seconds the picture has stood while only the clouds move
    double drew_=0, back_=0; int slow_=0, quick_=0, scale_=0, patience_=40;
    Tempo tempo; double ticked_=0, own_=0;     // how often to draw and with how many pixels; own_: ms of the page the last picture took
    int asked_=0;      // world_thrift()
    /// How much cheaper the ground is drawn: what the page asks for, or what a computer short of pictures comes to by itself.
    int cheaper() const { return std::max(asked_,tempo.thrift()); }
    Pulse pulse;       // where the time of a picture goes, view.pulse()

    /// Water under the camera, or over it.
    double seaDepth(Vec d) const { if (Ground::Pool p; home_!=aged && home_!=ground.wading && extra[std::size_t(home_)].sea && pool(home_,d,p)) return std::max(0.,p.deep()); return home_!=aged && extra[std::size_t(home_)].sea ? std::max(0.,-brinkAt(home_,d)) : 0; }
    bool overSea() const { if (Ground::Pool p; home_!=aged && altitude<kWade && extra[std::size_t(home_)].sea && pool(home_,eyeOver,p)) return p.deep()>.5; return home_!=aged && extra[std::size_t(home_)].sea && brinkAt(home_,eyeOver)<-.5; }
    /// Sights of the picture that fall through the ground of the last frame, of a grid of 40 by 24. A check: there must be none.
    float3 sight_[3];           // the camera's axes in the scene, of the last frame
    double walls(double* to) const { if (home_<0) return 0; const auto& v=views[std::size_t(home_)]; double b[2]; const double o=ground.walls(v,2*std::tan(v.frame.camera.fovY*.5)/std::max(v.frame.height,1),b); to[0]=b[0]; to[1]=b[1]; return o; }
    int gaps(double* place) {
        if (views.empty()) return 0; const auto& v=views[std::size_t(home_)]; if (v.tiles.empty() || !dev->framebufferHeight()) return 0;
        const double t=std::tan(camera.fovY*.5), a=double(dev->framebufferWidth())/dev->framebufferHeight(); std::vector<planet::Vec> s; Vec at{};
        const float3 x=sight_[0], y=sight_[1], z=sight_[2]*-1.f;
        for (int j=0;j<24;++j) for (int i=0;i<40;++i) {
            const float u=float((((i+.5)/40*2-1)-camera.lensShift.x)*t*a), w=float((1-(j+.5)/24*2-camera.lensShift.y)*t); const float3 d=x*u+y*w+z;
            s.push_back(normalize(v.frame.turn[0]*double(d.x)+v.frame.turn[1]*double(d.y)+v.frame.turn[2]*double(d.z)));
        }
        const int n=ground.bare(v,s,submerged ? 250 : 1e9,&at); if (place) { place[0]=planet::latitude(at); place[1]=planet::longitude(at); } return n;
    }
    // ---- one frame
    void frame(double dt) {
        if (!ready || !dev->framebufferWidth() || !dev->framebufferHeight()) return;
        elapsed=std::min(.1,elapsed+dt);
        const double tick=emscripten_get_now();
        // What the first picture draws with is still being built beside the page: asked for now, it would hold the page until it is ready.
        if (!frames && !began_) began_=tick;
        if (!frames && tick-began_<8000 && pageBuilding()>0) return;
        tempo.even(lean && cosmos.on());
        if (tempo.early(tick)) return;                                  // a screen of 240 Hz does not need 240 pictures a second
        if (prior && dev->gpuCompletedFence()<prior) { tempo.wait(tick); return; }      // two frames wait for the GPU, not more
        dt=elapsed; elapsed=0; seconds+=dt; if (marchStands && march.on()) march.later(dt); if (surge) surge->run(dt,surgeHigh); if (whirlPass) spin(home_,pose_.eye,dt); if (ridger) ridger->run(dt); if (sandworm) sandworm->run(dt); pace(); pageBefore(); const double stood=tempo.stood(tick), gap=tick-ticked_; ticked_=tick; pulse.begin(altitude); if (pulse.left()) { dirty=true; pulse.note("page.idle",pageIdle()); pulse.note("page.stood",stood); pulse.note("side.percent",tempo.scale()*100); }
        tempo.loading(pageBuilding()>0 || (share<1 && seconds-grew_<4));
        if (frames && tempo.draw(tick,own_)) dirty=true;       // the turns before the first picture say nothing about the card
        const struct Own { double& ms; double from; ~Own() { ms=emscripten_get_now()-from; } } own{own_,tick};
        if (cosmos.on() && aside_!=2) {
            // The place the film comes down to is made ready behind it: every third picture at most is drawn twice, and the film lies on top.
            behind_+=dt; if (aside_ && behind(gap)) { tempo.excuse(); const auto sent=submitted; pageBehind(1); common(std::min(.1,std::exchange(behind_,0.))); pageBehind(0); submitted=sent; } frameCosmos(dt); return;
        }
        common(dt);
        // The way from one picture into the other: both are drawn, from the same place, and the film lies over the scene, thinner and thinner.
        if (cosmos.on() && filmy_>0) { const Patient patient; const int w=dev->framebufferWidth(), h=dev->framebufferHeight(); cosmos.frame(*dev,w,h,dt,(lean ? .7 : 1)*tempo.scale(),filmy_); submitted=dev->gpuSubmissionFence(); dirty=true; }
    }
    /// One picture of the common scene.
    void common(double dt) {
        const double began=emscripten_get_now();
        // Black holes are made ready behind the first quiet picture: at the start of a flight to one it would stand still for that. A phone
        // builds its programs in the open, so it waits until it is asked. Behind the film of the Universe the camera is led all the time, and the film comes to a hole.
        if (!lean && !pits && (aside_ || (frames>240 && !course.moving())) && !ground.warming()) holes.prepare(*dev,Holes::Quality{},3);
        const double real=std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
        wall=std::fabs(real-wall-dt)>.5 ? real : wall+dt+(real-wall-dt)*.05;       // the true time without the trembling of the page
        const int allW=dev->framebufferWidth(), allH=dev->framebufferHeight(); const double less=(lean ? tempo.scale() : 1)*(cosmos.on() && aside_==1 ? .5 : 1);       // PRISMA gives a computer its pixels back, a phone only stretches
        const int outW=std::max(1,int(std::lround(allW*less))), outH=std::max(1,int(std::lround(allH*less))); int w=outW, h=outH;     // from the light on w and h are what is drawn, a part of the picture where the card is busy
        hurry(dt); worlds.date=jd;
        {   // A flight waits far from a world whose ground is not there yet.
            const int to=hostOf(course.wanted()); const bool globe=extra[std::size_t(to)].globe;
            if (globe) need(to,4);
            // Nor does it come down to ground whose shader is still being built, but for that it waits three seconds at most; files that never come must not hold it for ever either.
            const bool has=to!=making && (!globe || ground.has(to)), built=!globe || blunt_>=0 || !course.flying() || !ground.unbuilt(extra[std::size_t(to)].airy); expected=(has && built) || to!=goal ? 0 : expected+dt; goal=to;
            course.ready((has && (built || expected>3)) || expected>15);
        }
        course.lead(follow.on()); course.step(worlds,dt); waitForBed(dt);
        // The panel of the fall promises true time, also where a frame takes longer than the scene lets it count.
        const double wall=emscripten_get_now()/1000, fell=clampd(wall-wall_,dt,1); wall_=wall;
        if (fall.on() && (fall.body()!=course.body() || !fall.step(fell))) { fall.leave(); course.start(worlds,course.body()); course.step(worlds,0); }
        if (foot.on()) stride(dt);
        berth(); if (crawl_.on() && !(dive.on() && (dive.led() || crawl_.speed()==0) && settlement)) crawl_.leave();
        if (crawl_.on()) rides(dt); else if (dive.on()) { soar(dt); if (swim_.on()) swims(dt); } else if (swim_.on()) unswim();
        // A place among the blocks: its camera rides with them as soon as it has arrived.
        berth_=!raft.on() && pose_.body>=0 && std::size_t(pose_.body)<space.bodies.size() && space.bodies[std::size_t(pose_.body)].stands && course.body()==pose_.body && !course.flying() && !course.moving() ? berth_+dt : 0;      // pose_ is that of the last picture: whoever has been taken elsewhere since does not board there
        if (berth_>.3) board(gazeAt(0,0),true);
        if (follow.on()) trail(dt); else if (herd) herd->watch(0);
        if (raft.on()) float_(dt); else repay();
        escorts(dt); inwards(dt); decks(dt); crews(dt); climbs(dt); glaciers(dt); tidesTurn(dt); caverns(dt); halls(dt); cisterns(dt); dens(dt);
        if (InsideLayer::whole(way) && rise_<=0) { frameInside(dt,allW,allH); return; }
        if ((rooms && DeckLayer::whole(deck_)) || (cabins && crew_.on() && crew_.room()>=0 && ship::Crew::whole(crewRooms())) || (glacier && ice_.on()) || (ocean && tide_.on()) || (blue && halls_.on()) || (cistern_ && drip_.on()) || (grot_ && den_.on())) { frameInside(dt,allW,allH); return; }
        if (inCave() && cave_->below()) { frameInside(dt,allW,allH); return; }
        View look=way.on() ? inView() : crew_.on() ? crewView() : deck_.on() ? deckView() : inCave() ? caveView() : escort_.on() ? escortView() : course.view();
        if (dive.on()) {
            const Axes a=space.axes(dive.body(),jd); const auto t=dive.axes(); const View before=look;
            look=View{}; look.body=dive.body(); look.eye=a.out(diver()); look.axes={a.out(t.right),a.out(t.up),a.out(t.back)}; look.lens[0]=before.lens[0]; look.lens[1]=before.lens[1];
        }
        if (raft.on()) {
            const Axes a=space.axes(raft.body(),jd); const auto t=raft.axes(); const View before=look;
            look=View{}; look.body=raft.body(); look.eye=a.out(raft.eye()); look.axes={a.out(t.right),a.out(t.up),a.out(t.back)}; look.lens[0]=before.lens[0]; look.lens[1]=before.lens[1];
        }
        if (follow.on()) {
            const Axes a=space.axes(follow.body(),jd), t=follow.axes(); const View before=look;
            look=View{}; look.body=follow.body(); look.eye=a.out(follow.eye()); look.axes={a.out(t.x),a.out(t.y),a.out(t.z)}; look.lens[0]=before.lens[0]; look.lens[1]=before.lens[1];
        }
        if (rail_.body>=0 && rail_.body==course.body()) {
            const Axes a=space.axes(rail_.body,jd); const View before=look;
            look=View{}; look.body=rail_.body; look.eye=a.out(rail_.eye); look.axes={a.out(rail_.look.x),a.out(rail_.look.y),a.out(rail_.look.z)}; look.lens[0]=before.lens[0]; look.lens[1]=before.lens[1]; look.focus=before.focus;
        }
        // The camera that circles a point keeps still: waves over the eye would leave a hole in the water where the glass cuts them. So low the free one takes over, it floats.
        if (const int i=pose_.body; !follow.on() && rail_.body<0 && !dive.on() && !foot.on() && !way.on() && !raft.on() && !deck_.on() && !inCave() && undersea && sea && i>=0 && i==seaOf && extra[std::size_t(i)].sea && ground.has(i) && altitude<3) {
            const Vec up=normalize(pose_.eye); const double high=length(pose_.eye)-space.bodies[std::size_t(i)].radius; if (high<ripplesAt(i,up,high)+.1 && !sunken(i,up) && brinkAt(i,up)<shallow(i) && iceTop(i,up)<-1 && loose()) dirty=true;
            // In flight it can not take over, nor over a bed that is too high for it: there the waves lift the picture.
            const Vec at=normalize(space.axes(i,jd).in(look.eye)); const double R=space.bodies[std::size_t(i)].radius, now=length(look.eye)-R, wave=ripplesAt(i,at,now);
            if (!dive.on() && look.body==i && now<wave+.1 && now>wave-3 && !sunken(i,at) && iceTop(i,at)<-1) { look.eye=look.eye*((R+wave+.1)/(R+now)); dirty=true; }
        }
        // On which side of the water the picture is, and how high the eye floats: one place says it for the scene, the sea and the glass.
        if (!dive.on() && ground.wading>=0) wade(-1,{0,1,0},0);
        if (dive.on() && !dive.dry()) {
            const int i=dive.body(); const double R=space.bodies[std::size_t(i)].radius; const Vec up=dive.direction(); const auto t=dive.axes();
            Frame g; g.camera=camera; g.width=std::max(allW,1); g.height=std::max(allH,1); const Lens glass=Lens::of(g);
            line_.step(dive.height(),waterAt(i,up,dive.height()),dive.bed(),Waterline::sides(up,t.right,t.up,t.back,glass.wide),dt,billow(i,up)>1,sea && seaOf==i && billow(i,up)<=1 ? sea->apart(up*R) : 0);
            submerged=line_.under() && billow(i,up)<2; if (i==ground.wading) { ground.beneath=submerged; if (sea && seaOf==i) sea->brook(true,ground.tide); } if (line_.riding() || line_.split()) { dirty=true; look.eye=space.axes(i,jd).out(up*(R+over_sea(line_.eye()))); }
        } else { line_.reset(); submerged=false; }
        mask_+=((dive.on() && !dive.air() ? 1 : 0)-mask_)*(1-std::exp(-dt*1.6)); if (mask_>.001 && mask_<.995) dirty=true; else if (mask_<=.001) mask_=0;
        if (undersea) undersea->split(line_.split());
        lens_.step(submerged || (surge && surge->under()>0),dt); { const auto p=line_.plane(); lens_.over({p.x,p.y,p.z,p.w}); } if (lens_.wet()) dirty=true;
        if (foot.on()) {
            const Axes a=space.axes(foot.body(),jd); const auto t=foot.axes();
            look=View{}; look.body=foot.body(); look.eye=a.out(foot.direction()*(space.bodies[std::size_t(foot.body())].radius+foot.height()+drop_)); look.axes={a.out(t.right),a.out(t.up),a.out(t.back)};
        }
        if (fall.on()) look=fall.view();
        if (tele_.on()) {
            const int at=hostOf(look.body); if (std::size_t(tele_.body())>=space.bodies.size() || housed() || fall.on() || at==tele_.body()) tele_.drop();
            else { if (tele_.step(dt)) dirty=true; const Vec eye=look.eye+worlds.inside(look.body); look.axes=tele_.turn(look.axes,normalize(eye*-1+space.from(at,tele_.body(),jd)),normalize(eye)); }
        }
        struct { int body; Vec at; Axes turn; } e{hostOf(look.body),look.eye+worlds.inside(look.body),look.axes};
        if (craft) { const auto* c=craftAt(course.wanted()); if (c && flies(c->id)) c=nullptr; craft->aim(c ? c->body : -1,c ? c->id : ""); }
        const auto n=space.bodies.size();
        // The body whose surface is nearest gives the vertical and the near plane.
        std::vector<Vec> to(n); int near=e.body; double best=1e300;
        for (std::size_t i=0;i<n;++i) {
            to[i]=e.at-space.from(e.body,int(i),jd); if (((raft.on() || rail_.body>=0) && space.bodies[i].stands) || (era.gone(int(i)) && int(i)!=e.body)) continue;       // one block among others; a body of another age
            const double r=length(to[i])-space.bodies[i].radius; if (r<0 && int(i)!=e.body && space.bodies[i].look==Body::Place) continue;      // inside a galaxy or a nebula one is with its star or hole, not put out of its ball
            if (r<best) { best=r; near=int(i); }
        }
        if (escort_.on()) near=e.body;      // a ship or a rock that passes a moon is still told from its own body, and so is its light
        const Axes own=space.axes(near,jd);
        const Vec dir=normalize(own.in(to[std::size_t(near)]));
        if (surge) surge->stand(near==surge->body() ? length(to[std::size_t(near)])-space.bodies[std::size_t(near)].radius : 1e9,dir,jd,dt); if (surge && sea) sea->within(seaOf==surge->body() && surge->under()>.3);
        const double R=space.bodies[std::size_t(near)].radius; double solid=submerged ? dive.awaiting() ? dive.bed() : under(near,dir)+stands_(near) : extra[std::size_t(near)].globe || space.bodies[std::size_t(near)].look==Body::Station || space.bodies[std::size_t(near)].look==Body::Ship || space.bodies[std::size_t(near)].look==Body::Giant || space.bodies[std::size_t(near)].look==Body::Star ? floorAt(near,dir,length(to[std::size_t(near)])) : 0;
        // Among the waves the surface is where the water stands now: measured from the still sea, an eye in a trough would be lifted out of it.
        const bool afloat=!submerged && near==look.body && (line_.riding() || line_.split()) && solid-stands_(near)<=pitAt(near,dir)+std::max(waterAt(near,dir,0),0.0)+(near==ground.wading ? .3 : 1e-3); if (afloat) solid=stands_(near)+pitAt(near,dir)+line_.water(); else if (!submerged && dive.on() && near==look.body && billow(near,dir)>=2) solid=std::min(solid,line_.eye()-2);
        // The floor of another age keeps the camera off its coarse maps; the height is told from the true ball.
        altitude=length(to[std::size_t(near)])-R-(near==aged ? 0 : solid); footing=near==aged ? 0 : solid;
        const bool indoors=deck_.on() && near==stationOf; const bool crewed=crew_.on() && near==crewOf; if (crewed) altitude=1; else if (indoors) altitude=std::max(-deck_.eye().x,1.);
        else if (station && near==station->body()) altitude=std::min(altitude,station->gap(own.in(to[std::size_t(near)])));      // to the nearest block, not only to what is under the eye
        else if (ship(near)) altitude=destroyer->gap(own.in(to[std::size_t(near)]));
        const double least=.008;
        { const int g=space.bodies[std::size_t(near)].look==Body::Giant ? near : hostOf(course.body()); const Vec v=space.axes(g,jd).in(to[std::size_t(g)]); over=altitudeOver(g,normalize(v),length(v)); }
        if (fall.on()) altitude=std::max(look.altitude,fall.metres()*.01);       // there is no ground at the horizon
        // Beside a wall or under a ledge the nearest ground is not the one below. Who comes into the rock is put out of it the short way.
        if (const Vec at=own.in(to[std::size_t(near)]); ground.folds(near) && length(at)<R*4) if (Ground::Hit hit; ground.nearest(near,at,hit,&touched)) {
            const Vec away=at-touched; Ground::Hit out; const bool in=ground.cast(near,at,dir,1e30,out) && dot(out.normal,dir)>0; altitude=in ? -hit.way : hit.way;
            if (altitude<least) { const Vec lift=own.out(in || hit.way<1e-6 ? hit.normal*(least-altitude) : away*(least/hit.way-1)); e.at=e.at+lift; for (auto& v:to) v=v+lift; altitude=least; }
        }
        if (altitude<least) { const Vec lift=own.out(dir)*(least-altitude); e.at=e.at+lift; for (auto& v:to) v=v+lift; altitude=least; }
        const int sun=sunOf(near);
        // The body the view is about; `near` may be a small moon that happens to fly by before it.
        const int home=hostOf(look.body); const Vec high_=to[std::size_t(home)]; const double homeR=space.bodies[std::size_t(home)].radius;
        if (starOf>=0 && starOf!=skyOf(home) && starOf!=skyOf(hostOf(course.wanted()))) starOf=-1;      // stays for a flight on its way there
        home_=home; { const Axes turn=space.axes(home,jd); const Vec e_=turn.in(high_); eyeOver=normalize(e_); pose_={course.flying() ? -1 : home,e_,{turn.in(e.turn.x),turn.in(e.turn.y),turn.in(e.turn.z)}}; }
        if (const int lamp=sunOf(home); home!=lamp) { const Vec s=starward(home,lamp); const double along=dot(high_,s); shaded=craftAt(look.body) && along<0 && length(high_-s*along)<homeR; } else shaded=false;
        // Size of the scene's unit: near plane at a fifth of the way to the nearest thing.
        double nearest=altitude; if (surge && near==surge->body() && surge->under()>-1e8) nearest=std::min(nearest,std::max(std::fabs(surge->under())*.7,.05));      // the slope of a giant wave, not the bed under it
        for (const auto& l:layers) for (std::size_t i=0;i<n;++i) if (l->roams(int(i))) nearest=std::min(nearest,l->nearest(int(i),space.axes(int(i),jd).in(to[i]),jd));
        if (escort_.on()) nearest=std::min(nearest,std::max(escort_.gap()*.15,1.));
        // A wall beside the eye: what stands nearer than the ground below.
        if (!submerged && altitude>0 && altitude<3e4 && near!=aged && extra[std::size_t(near)].globe && !ground.folds(near) && !era.gone(near)) { const double side=ground.beside(near,own.in(to[std::size_t(near)]),altitude); nearest=std::min(nearest,std::max(side,least)); }
        // Plants and stones at the lens. In the wind a blade sways to and fro, the unit does not: it takes a step only when it must.
        if (altitude<60 && altitude>-60) { double touch=1e300; const Vec at=own.in(to[std::size_t(near)]); for (const auto& l:layers) touch=std::min(touch,l->brush(near,at,seconds)); if (touch<brushed || touch>brushed*2.5) brushed=std::max(touch*.7,.004); nearest=std::min(nearest,brushed); } else brushed=1e300;
        if (crewed) nearest=crew_.room()>=0 ? 1 : std::max(nearest,1.);
        if (indoors) nearest=std::max(std::fabs(deck_.eye().x),1.);      // what is outside stands behind the opening; the room is drawn over it
        if (ours>=0) nearest=std::min(nearest,std::max(belt.away(),.1));
        if (follow.on()) nearest=std::min(nearest,std::max(follow.gap(),.004));      // a bird is near the lens, however far the ground
        // Not on a flight, whose camera only passes by, and not at a hole, where metres are another matter.
        if (macroLens_.step(*dev,course.flying() || fall.on() || withinRooms() ? 1e9 : std::fabs(nearest),dt,lean)) dirty=true;
        const double unit=clampd(nearest*.2,.002,submerged ? .06 : 1e12)/kNear;
        if (submerged) altitude=dive.height(); else if (afloat) altitude=std::max(dive.height(),least);      // the height that is told stands still, though the eye goes with the waves
        if (way.on()) altitude=way.eye().y;       // one depth beside the scale and on the panel
        if (undersea && wrecks) undersea->survey(submerged && wrecks->roams(dive.body()) && wrecks->nearest(dive.body(),diver(),jd)<60);
        const Vec up=own.out(dir), n0=own.y-up*dot(own.y,up), north=length(n0)>1e-6 ? normalize(n0) : own.x, east=cross(north,up);
        const Axes scene{east,up,north*-1};
        const auto toScene=[&](Vec v) { return float3{float(dot(scene.x,v)),float(dot(scene.y,v)),float(dot(scene.z,v))}; };
        camera=render::Camera{};
        camera.fovY=float(housed() ? wider() : mask_>.001 ? .62+.30*mask_ : fall.on() ? fall.fov() : escort_.on() ? 2*std::atan(std::tan(.31)/escort_.zoom()) : tele_.fov()); camera.zNear=kNear; camera.zFar=kFar; camera.distance=1;
        gazesDown_=dot(e.turn.z,up);
        const float3 cx=toScene(e.turn.x), cy=toScene(e.turn.y), cz=toScene(e.turn.z);
        camera.setPose({0,0,0},quaternion(cx,cy,cz));
        camera.lensShift={float(look.lens[0]),float(look.lens[1]-2*lowered)};
        const double pixel=2*std::tan(camera.fovY*.5)/h;

        // Beside a craft the camera moves with it: only the way around it counts.
        const bool beside=craftAt(look.body) && !course.flying(); const Vec eye=beside ? look.eye : to[std::size_t(near)]; const int base=beside ? look.body : near;
        // So does the picture slid aside for a panel: the frames before no longer lie under it.
        // One who hangs still at a hole keeps the frames before: thin rings of light need them.
        const bool sinks=fall.on() && (std::fabs(fall.seenR()-lastSink[0])>1e-10 || fall.shut() || std::fabs(fall.fov()/lastSink[1]-1)>1e-5); lastSink[0]=fall.on() ? fall.seenR() : 0; lastSink[1]=fall.on() ? fall.fov() : 1;
        const bool moved=housed() || escort_.on() || (dive.on() && (submerged || dive.swimming())) || (raft.on() && raft.moving()) || sinks || base!=lastBody || std::fabs(look.lens[0]-lastLens[0])+std::fabs(look.lens[1]-lastLens[1])>pixel*.1 || length(eye-lastEye)>nearest*2e-4 || length(e.turn.z-lastAxes.z)>pixel*.05 || std::fabs(unit/lastUnit-1)>1e-3;
        lastBody=base; lastEye=eye; lastAxes=e.turn; lastUnit=unit; lastLens[0]=look.lens[0]; lastLens[1]=look.lens[1];
        // Clouds, forests and the like are made ready a piece a frame, so a scene that fell asleep over them never had them. It stays awake
        // while the share grows; what does not come at all lets it sleep after some seconds.
        if (share!=grown_) { grown_=share; grew_=seconds; }
        const bool growing=share<1 && seconds-grew_<4;
        if (moved || dirty || growing || course.moving() || ground.fading() || (craft && craft->settling())) still=0; else still+=dt;
        // How long the eye itself has stood. What arrives meanwhile (a tile, a sheet of clouds) must not begin the smoothing anew or change the number of
        // pixels: each new beginning is a jump of every shore in the picture.
        if (moved || course.moving()) steady=0; else steady+=dt;
        dirty=false;
        const bool among=herd && stroll.on() && stroll.body()==near && altitude<4000 && stroll.far(dir)<6000;
        // Animals come when the ground under the place is there in full: as fine as they stand on, or, in a small window that never asks for that, all it asks for.
        if (among && !course.moving() && ground.wanted>0 && ground.have>=ground.wanted && seconds-cut_>2) strolls_=true; else if (!among) strolls_=false;
        if (among && (strolls_ || ground.depth(near,dir)>=Meadow::level(space.bodies[std::size_t(near)].radius)-2)) stroll.step(*herd,dt);
        tend(dt);
        const bool alive=aged<0 && (!era.on || era.today || bygone_.contains(near)) && wild(near,dir,dt);        // herds are of our days, or of the age whose ground this is; round a body that is not there they would be looked for without end
        const bool busy=traffic && earth>=0 && std::size_t(earth)<extra.size() && extra[std::size_t(earth)].seen && shows(*traffic,earth) && traffic->lively();     // something has moved by a part of a pixel
        const bool goes=raft.on() && flowing>0 && raft.rides()>.5;      // the blocks of the rings pass each other
        const bool falls=rains(near,dir,length(own.in(to[std::size_t(near)])),dt); if (falls && rain->still()) dirty=true;      // drying ground needs pictures, not another way to smooth them
        const bool stirs=rushes_ || withinRooms() || (falls && !rain->still()) || billows || (daybreak && near==daybreak->host() && daybreak->shown() && altitude<5e4) || (refuge && near==refuge->body() && refuge->near()) || goes || era.dusty() || aged==near || among || alive || (giant && giant->within()) || (extra[std::size_t(near)].sea && altitude<3000) || (whirl.on() && near==whirl.body && whirl.away(dir)<whirl.pool.place().core*200 && altitude<whirl.pool.place().core*200) || holes.alive() || (surge && near==surge->body() && surge->moves()) || (ridger && near==ridger->body() && ridger->moves()) || (spires && near==spires->body() && spires->out()>0) || (sandworm && near==sandworm->body() && sandworm->moves()) || (neutrons && neutrons->alive(near,altitude)) || (star && space.bodies[std::size_t(near)].look==Body::Star && R/(R+altitude)/pixel>100) || gassy(near,R+altitude) || gassy(space.bodies[std::size_t(near)].mate,R+altitude), waves=busy || stirs;     // the gas of a star boils
        // Safari keeps what is deleted, half a gigabyte and more, as long as the page draws without a stop. After a journey the scene holds its
        // breath for five seconds (it takes one to three) as soon as all has come and nobody touches it, high up where clouds and airliners hardly move (not beside a craft, under which the ground runs), and once more when what was left behind has been given back. Any touch ends that.
        if (course.moving() || dive.on()) breaths=0;
        if (breaths<2 && still>(breaths ? 45 : 5) && share>=1 && !stirs && !beside && !dive.on() && altitude>3e5) { if ((breath+=dt)<breathe) { pageFrame(0); return; } ++breaths; breath=0; } else breath=0;
        const bool blows=clouds && !atOnce && aged<0 && !submerged && extra[std::size_t(near)].seen && R/(R+altitude)/pixel>40 && cloudPace(near)>0;
        if (away || (still>1.2 && !waves && !blows)) { pageFrame(0); return; }
        // At rest only the weather goes on, a few pixels in a second: thirty pictures are enough, on a phone fifteen, and nothing runs hot.
        if (still>1.2 && !waves && held+dt<(lean ? .062 : .031)) { held+=dt; pageFrame(0); return; }
        dt+=held; held=0;
        // A picture drawn anew because an airliner has crept on by a part of a pixel is still one at rest: were it taken for a moving one, it alone would
        // have fewer pixels and another history, and the whole planet would twitch with its shores every time.
        tempo.rest(steady>.35 && !stirs && !(cosmos.on() && aside_!=2));
        // An own shader has no motion vectors, so whatever walks leaves a trail unless the frames before weigh little. Beside a craft
        // the corners the sky does not reach are darker, and so they are under a large animal or a house tree: the foot of a trunk, a stone in the grass; a phone goes without.
        // The camera is shaken by a part of a pixel only over a picture that stands: the frames before take it out again. With
        // anything moving they weigh too little, and the whole planet trembled.
        const bool calm=steady>.05 && !stirs;
        // From afar not even then: a shore or a limb is one hard edge there, and a twentieth of a pixel of trembling was left in it, which the eye sees.
        const bool fine=calm && (beside || altitude<std::min(3e5,R*.05));
        finish.set(prisma,{.history=falls && rain->now.fall>.01 ? .5f : among || alive || goes || rushes_ || (spires && near==spires->body() && spires->out()>0) ? .6f : calm ? .94f : .9f,.unit=unit,.reach=raft.on() ? raft.room(bandOf(raft.body())) : follow.on() ? follow.distance() : rail_.body>=0 && ringed(rail_.body) ? std::min(ringRoom(rail_.body),course.spot().distance) : course.spot().distance,.corners=(beside || (herd && alive && !submerged && herd->fills())) && corners,.film=submerged && undersea && undersea->night(),.cinema=hasRooms(near) && altitude<space.bodies[std::size_t(near)].radius*6 ? 2 : near>=0 && extra[std::size_t(near)].cinema ? 1 : 0,.dusk=dusk_,.lean=lean,.scale=float(tempo.scale()),.shake=fine ? .35f : .001f,.street=cities && near==cities->body() && altitude<600 ? (views.empty() || std::size_t(near)>=views.size() || views[std::size_t(near)].frame.sun.y>-.03f ? cities->light().metered() : -1) : 0});
        if (moved) prisma.resetMotionHistory();
        std::tie(w,h)=prisma.renderSizeForOutput(outW,outH); Dot::part=double(h)/std::max(allH,1);
        if (clouds) clouds->effort(tempo.effort());
        if (giant && lean) { giant->pace(tempo.ample(),rail_.body>=0); tempo.ample(giant->within() ? 8 : 4); }
        if (fumes) fumes->effort(submerged ? 0 : tempo.effort());
        ground.share=tempo.share(); if (forest) forest->share(tempo.share()); if (sea) sea->share(tempo.scale());
        macro.thrift(lean ? (scale_ ? 3 : 2) : Macro::spared(cheaper(),altitude));

        waved=sea && near==seaOf && altitude<200;       // the waves are laid around the eye, elsewhere they know nothing
        sunsAt({near,hostOf(course.body()),hostOf(course.wanted())});
        ground.begin(seconds);
        // Where each new program holds the page for seconds, none is built while the eye moves if anything can stand in; and the ground one flies down to
        // is made ready while the whole planet is still looked at.
        if (!blunt_) { blunt_=pageBlunt() ? 1 : -1; ground.blunt=blunt_>0; ground.patient=[](bool on) { pagePatient(on); }; } ground.above=altitude; ground.broad=cosmos.on();      // the film has shown the wet sorts of the near ground under its first words, and needs no others
       
        // A finger that zooms goes past the course: what counts is that the eye is elsewhere than in the last picture.
        const bool strode=std::fabs(altitude-stood_)>std::max(std::fabs(altitude),1.0)*2e-3; stood_=altitude; if (course.moving() || dive.on() || strode) moved_=seconds;
        const bool rested=blunt_<0 || seconds-moved_>1 || seconds<moved_, early=blunt_>0 && rested && altitude>=2e5 && near>=0 && ground.has(near) && share>=1 && ground.close(extra[std::size_t(near)].airy); pageCalm(rested); const bool stands=frames>60 && share>=1 && seconds-moved_>1.5; if (sea) sea->rests(stands);
        // On a computer the same for the first drawing, which holds the picture however the shader was built: while the planet is looked at from afar and nothing moves.
        const bool afar=blunt_<0 && !lean && frames>60 && altitude>=2e5 && near>=0 && ground.has(near) && share>=1 && seconds-moved_>1.5 && (near==tuned_ ? tuning_<40 : (tuned_=near,tuning_=0,undressed_.clear(),true));
        const bool airy=near>=0 && extra[std::size_t(near)].airy, unready=afar && ground.untried(airy), paced=seconds-last_>=.4 && (!played_at_ || dev->gpuCompletedFence()>=played_at_);
        parts_.clear(); const bool part=afar && untried(near);
        // Then the ground of the other sort of bodies, so that the way from the Earth to the Moon or back finds it built, and that of its orbit drawn. The near one takes
        // a second and a half to draw first and is left for the rest beside that body. Beside a giant, and on a phone
        // that builds behind the picture, it is only built; so is that of the body one flies to, on the way.
        const int next=hostOf(course.wanted()); const bool quiet=blunt_<0 && frames>60 && altitude>=2e5 && near>=0 && share>=1 && seconds-moved_>1.5 && (near==tuned_ ? tuning_<40 : (tuned_=near,tuning_=0,undressed_.clear(),true));
        const bool other=afar && !unready && !part && ground.untried(!airy,false), build=(quiet && !afar && (ground.unbuilt(airy) || ground.unbuilt(!airy))) || (blunt_<0 && next!=near && extra[std::size_t(next)].globe && ground.unbuilt(extra[std::size_t(next)].airy));
        // Behind the film of the Universe nobody sees the picture stand: what waits there for the eye to rest would be drawn first at the landing.
        // A phone has no rest of that kind. The words before the film stand on a black screen: there the near ground draws for the first time, or the film stops for it before Mars.
        const bool curtain=lean && cosmos.on() && aside_==1 && airy && frames>60 && altitude>=2e5 && ground.has(near) && ground.untried(true);
        // Then, on a phone as on a computer, the four longest programs of the glade and of Venus: each holds a Mac that has never seen it for one to two seconds, once in the middle of the film.
        const bool titles=titled_ && blunt_<0 && !curtain && airy && cosmos.on() && aside_ && aside_!=2 && frames>60 && ground.has(near) && ground.unseen();
        const bool rehearse=unready || part || other || curtain || titles; if (rehearse || (quiet && build)) tuning_+=dt; ground.rest(still>1.5 || (cosmos.on() && aside_ && aside_!=2),rehearse && paced); if (ground.rehearses()) { last_=seconds; played_at_=dev->gpuSubmissionFence(); }
        pageDemand(1); const bool more=frames>20 && (rested || build || titles) && (altitude<2e5 || early || rehearse || build || ground.bare()) && ground.warm(*dev,lean); pageDemand(0); if (early || rehearse || build) dirty=true;
        if (more) { dirty=true; if (ground.failed()) pageFail(std::string(dev->lastError()).c_str()); }
        if (extra[std::size_t(next)].globe) ground.expect(next);
        if (awaited>=0 && awaited<int(extra.size())) { ground.expect(awaited); dirty=true; }
        views.resize(n);
        // Distance from the star at which white is white: that of the world at hand; a goal at another star says nothing about this one.
        const int lit=near!=sun ? near : hostOf(course.body());
        const double reference=std::max(sunOf(lit)==sun ? length(space.from(sun,lit,jd)) : space.bodies[std::size_t(sun)].radius*215,space.bodies[std::size_t(sun)].radius*3);
        // White is white in the light of all the suns together; what one of them gives is a share of it.
        std::vector<int> also; if (Suns::many) for (int i=0;i<int(n) && int(also.size())<Suns::many;++i) if (space.bodies[std::size_t(i)].more && space.root(i)==space.root(lit)) also.push_back(i);
        const auto beside_=[&](int body, int other) { return shinesAs(space.bodies[std::size_t(other)],std::max(length(space.from(body,other,jd)),1.))/shinesAs(space.bodies[std::size_t(sun)],reference); };
        double all=1; if (lit!=sun) for (const int k:also) if (k!=lit) all+=beside_(lit,k);
        if (cities) cities->light().shown=tracing!=0;       // view.bounce(0) puts out all light that is traced
        const double paved=cities && near==cities->body() && altitude<6000 ? cities->paved(dir,altitude,R) : 0; paved_=paved;
        { const double want=1-.5*clampd((paved-.08)/.25,0,1)*clampd((3000-altitude)/1500,0,1); if (std::fabs(want-ground.town)>.03) { ground.town+=clampd(want-ground.town,-dt*.25,dt*.25); dirty=true; } }
        // Near dry land its own shade counts, not that of the whole world: the highlands of the Moon are ten times as bright as its seas.
        // Under a closed sky the light is given as the eye sees it.
        const auto& shades=extra[std::size_t(near)].shades;
        const double local=shades.empty() || extra[std::size_t(near)].sea || extra[std::size_t(near)].sheets && extra[std::size_t(near)].sheets->closed() || space.bodies[std::size_t(near)].look==Body::Giant || space.bodies[std::size_t(near)].look==Body::Star ? 0 : clampd(std::log(.3*R/std::max(altitude,1.))/std::log(30.),0,1);
        const auto greyOf=[&](int body) {
            const auto& c=space.bodies[std::size_t(body)].color; double grey=std::max(.2126*c[0]+.7152*c[1]+.0722*c[2],.03);
            // Clouds and sea make a blue planet bright from afar; down on its land there is only soil and grass.
            if (body==near && extra[std::size_t(body)].sea && solid>1) grey=std::lerp(.085,grey,clampd((std::log(std::max(altitude,1.0))-std::log(300.))/std::log(100.),0,1));
            // Among coal the eye gets used to coal: the blocks count, not the planet behind them.
            if (ringed(body)) grey=std::lerp(ringGrey(body),grey,clampd((std::log(ringRoom(body))-std::log(5e6))/std::log(20.),0,1));
            if (body==near && local>0) { const double here=std::max(shadeAt(shades,dir),.02); grey*=std::pow(here/grey,here>grey ? local : local*.5); }
            // Roofs seen from above are bright; down between the houses there is shade.
            if (paved>0 && body==near) grey=std::lerp(grey,.21,std::min(paved*1.5,1.)*clampd(std::log(std::max(altitude,1.)/15)/std::log(8.),0,1));
            return grey;
        };
        // What an eclipse leaves of the light here: of each sun by how high it stands and what it gives.
        double day=1; if (near!=sun) {
            double full=0, left=0; const auto take=[&](int k, Vec way, double gives) { const double l=std::max(dot(way,up),.02)*gives; full+=l; left+=l*eclipsed(near,k,to[std::size_t(near)]).share; };
            take(sun,starward(near,sun),1); for (const int k:also) if (k!=near) take(k,starwardOther(near,k,sun),beside_(near,k));
            day=left/full;
        }
        // A camera opens up for dark ground and a low star, as a photographer on the Moon would; slowly, like an eye.
        {
            double high=near==sun ? 1 : dot(starward(near,sun),up); if (near!=sun && !also.empty()) { high=std::max(high,0.)/all; for (const int q:also) if (q!=near) high+=std::max(dot(starwardOther(near,q,sun),up),0.)*beside_(near,q)/all; }      // of all suns by what each gives
            const double k=clampd(altitude/(R*.3),0,1), sunlit=std::lerp(std::max(high,.07),.7,k);
            // Between houses the camera measures the light there is: a street in the shade is not a black one.
            const double street=cities && near==cities->body() && altitude<600 ? cities->light().metered() : 0, lit=(street>0 ? std::lerp(sunlit,std::clamp(street/.66,.02,1.),clampd(2-altitude/300,0,1)) : sunlit)*std::pow(std::max(day*std::max(led,.05),.003),.55);      // the eye opens for an eclipse, but not all the way
            // Down in the air a look at the star meets the bright sky around it: the eye squints, or the whole picture is white.
            const Vec way=near==sun ? up : starward(near,sun); const double thick=near!=sun && extra[std::size_t(near)].airy ? std::exp(-std::max(altitude,0.0)/3e4)*clampd((dot(way,up)+.12)/.12,0,1) : 0;
            const double facing=std::pow(clampd((dot(e.turn.z*-1,way)-.45)/.5,0,1),2)*thick;
            // A low sun is a red one and blinds less; squinting as at noon made the ground under a sunset a black hole.
            const double low=near!=sun && extra[std::size_t(near)].cinema && !also.empty() ? 1-.5*std::exp(-std::pow(std::max(dot(way,up),0.)/.14,2)) : 1;
            dusk_=int(std::lround(5*facing*(1-low)*2)); if (dusk_>5) dusk_=5; if (near!=sun && extra[std::size_t(near)].cinema && !also.empty()) dusk_=std::max(dusk_,int(std::lround(3*clampd((.75-day)/.45,0,1)*(1-k))));      // nor may an eclipse
            // Ice in full light is brighter than any planet's clouds: the eye squints, or its ringlets run together into white.
            const double calm=ringed(near) ? std::lerp(.55,1.,clampd((std::log(ringRoom(near))-std::log(5e6))/std::log(20.),0,1)) : 1;
            const double want=near==sun || lonely(near) ? 1 : clampd(std::pow(.2/(greyOf(near)*lit),street>0 ? .78 : .75),std::lerp(calm,.5,local),std::max(std::lerp(street>0 ? 9. : 5.,14.,1-day),opens))*(1-(near!=sun && extra[std::size_t(near)].cinema ? also.size()>1 ? .76 : .56 : .78)*facing*low)*(near!=sun && extra[std::size_t(near)].sea ? std::lerp(1.,1.25,k) : 1.)*(rain && rain->host()==near ? rain->dull() : 1.)*(tele_.on() ? 1-.5*tele_.share() : 1.);      // clouds over a sea are white from orbit; through the long lens the body in the sky is what counts
            exposure=frames && !atOnce ? std::exp(std::lerp(std::log(exposure),std::log(want),1-std::exp(-dt*3))) : want;
            if (std::fabs(exposure/want-1)>.004) dirty=true; else exposure=want;
        }
        // The searchlight, a strong torch in the hand: near the ground its spot is as bright as the day looks here, higher up it is wider and
        // paler, from orbit the planet stays dark. The button and when it goes on by itself: examples/atlas/lamp.js.
        low_=std::min(altitude,nearest)<Torch::kNear;
        Torch torch;
        if (lampPower>0 && home!=sun && !cosmos.on()) {      // nobody holds a torch in the film; and with the first light of one a phone builds the ground anew
            const double th=std::tan(camera.fovY*.5), asp=double(w)/h;
            const double x=(lampX*2-1-camera.lensShift.x)*th*asp, y=(1-lampY*2-camera.lensShift.y)*th;
            const float3 to_=normalize(cx*float(x)+cy*float(y)-cz); const Vec d=scene.x*double(to_.x)+scene.y*double(to_.y)+scene.z*double(to_.z);
            // How far it shines: to the ground it looks at, past the edge to the horizon; beside a craft no farther than the craft.
            const double r=length(high_), tall=std::min(home==near ? altitude : r-homeR,home==near ? nearest*4 : 1e300), ground_=r-(home==near ? altitude : tall), b=dot(high_,d), q=(r-ground_)*(r+ground_), k=b*b-q, spot=course.spot().distance;
            double far=b<0 && k>=0 ? std::max(-b-std::sqrt(k),tall) : std::sqrt(std::max(q,0.0)); far=beside ? spot : std::min(far,tall*9+spot*2);
            far=std::max(far,.01);
            // An eye opens for the ground it stands on, not for the clouds above: those of Venus are white, its soil is dark.
            const auto& own=extra[std::size_t(home)]; const bool pictured=!own.shades.empty() && !(own.sheets && own.sheets->closed());
            const double grey=std::max(own.sea || home!=near ? greyOf(home) : pictured ? shadeAt(own.shades,dir) : own.soil ? double(.2126f*own.soil->x+.7152f*own.soil->y+.0722f*own.soil->z) : greyOf(home),std::lerp(.03,.7,home==near ? clampd(double(underEye.x),0,1) : 0.));      // snow is white whatever lies under it
            // Dust without air sends light back where it came from, a lamp from the side finds it twice as dark as its map.
            const double power=lampPower*1.1*clampd(std::pow(.2/(grey*(own.airy ? .7 : own.shades.empty() ? .5 : .35)),1.15),1,8)*Torch::pale(far);
            // What is left of the light in thick air; for what it takes on the way to the ground the eye opens too.
            if (own.airy && own.sheets) { const auto& b=own.sheets->block(); const double high=std::max(tall,0.); torch.loss=float(b.ray.y*std::exp(-high/std::max(double(b.size.z),1.))+b.lost.y*std::exp(-high/std::max(double(b.size.w),1.))); if (rain && rain->host()==home) torch.loss+=rain->mist().x; }
            // A torch in the right hand: beside the eye and a little below, enough for a shadow to be seen. At the ground no lower than the eye, or every pebble throws its shadow over the picture.
            const double hand=clampd((tall-.4)/1.6,0,1); torch.at=(cx*.8f-cy*float(std::lerp(-.35,.6,hand)))*float(std::min({far*.06,std::max(tall,.02)*.4,2.})); torch.reach=float(far); torch.aim=to_; torch.to=normalize(to_*float(far)-torch.at);
            torch.colour=float3{1,.985f,.94f}*float(power>2e-4 ? power*std::lerp(1.45,1.,hand)*std::min(std::exp(torch.loss*far),2.) : 0);      // light that skims the ground lifts it less
            // The lit ground as a lamp for all around it: where the beam meets it, or, with a look at the horizon, where its lower side does.
            { const double low=std::max(-double(to_.y),.2), off=std::asin(low)-std::asin(clampd(-double(to_.y),-1,1)), l=std::hypot(double(to_.x),double(to_.z)), way=tall/low, k=std::sqrt(1-low*low)/std::max(l,1e-6), t=std::tan(std::min(off,1.4));
              torch.spot=l>1e-6 ? float3{float(to_.x*k*way),float(-low*way),float(to_.z*k*way)} : to_*float(way); torch.round=float(way*.25); torch.grey=float(grey); torch.back=float(grey*Torch::cone(t*t)*torch.fade(way)*std::max(low,.3)); }
        }
        sight_[0]=cx; sight_[1]=cy; sight_[2]=cz;
        float3 planes[4];
        {
            const double th=std::tan(camera.fovY*.5), asp=double(w)/h, sx=camera.lensShift.x, sy=camera.lensShift.y;
            const float3 f=cz*-1.f;
            planes[0]=normalize(cx+f*float(th*asp*(1+sx))); planes[1]=normalize(cx*-1.f+f*float(th*asp*(1-sx)));
            planes[2]=normalize(cy+f*float(th*(1+sy))); planes[3]=normalize(cy*-1.f+f*float(th*(1-sy)));
        }
        // The black hole at hand and its star. Close to the hole the star is drawn with it, bent as the rest of the sky.
        const int pit=pits ? space.heavy(home) ? home : space.heavy(space.root(near)) ? space.root(near) : -1 : -1;
        int beacon=pit>=0 ? space.companion(pit) : -1;
        if (beacon>=0 && length(to[std::size_t(pit)])>.3*length(space.from(pit,beacon,jd))) beacon=-1;
        struct Item { int body; double distance; };
        std::vector<Item> items;
        if (near_.body!=near) near_={near,seconds}; seasons(near);
        // A flight to another star makes room for the world it goes to: what was left behind goes a moment after it is out of sight, before the arrival. A phone
        // does so on the way to a neighbour as well; anyone else keeps it for ten seconds, for the way back.
        const int aim=course.flying() ? course.wanted() : -1;
        for (std::size_t i=0;i<n;++i) {
            const Body& b=space.bodies[i]; Extra& x=extra[i]; auto& v=views[i]; if (era.gone(int(i))) { v.tiles.clear(); v.sea=x.seen=false; if (lean && cosmos.on() && x.asked && !x.behind && seconds-x.last>3) { x.behind=true; leave(int(i)); if (clouds && x.cloudy) { clouds->remove(*dev,int(i)); x.cloudless=true; } } continue; }
            v.tiles.clear(); v.sea=false; x.seen=false;
            const double d=length(to[i]), size=std::max({b.radius,b.rings[1],b.wide});
            const double px=d>b.radius ? std::asin(b.radius/d)/pixel : 1e9;
            const Vec c=to[i]*-1; bool in=true;
            if (px>30 || int(i)==near || int(i)==goal) { x.last=seconds; x.behind=false; } else if (x.asked && !x.behind && seconds-x.last>(aim>=0 && (lean || sunOf(int(i))!=sunOf(aim)) ? 1.5 : 10)) { x.behind=true; leave(int(i)); }
            // The face of a giant is 45 MB; as small as this it is a dot of its colour, as before it was visited.
            if (px>10 || int(i)==near || int(i)==goal) x.close=seconds; else if (b.look==Body::Giant && (x.asked&1) && seconds-x.close>10) unmask(int(i));
            for (const auto& p:planes) in&=dot(c,scene.x)*p.x+dot(c,scene.y)*p.y+dot(c,scene.z)*p.z>-size*x.uneven-(x.airy ? 160000 : 0);
            const Axes ax=space.axes(int(i),jd);
            Frame& f=v.frame; f.body=int(i); f.eye=ax.in(to[i]);
            f.turn[0]=ax.in(scene.x); f.turn[1]=ax.in(scene.y); f.turn[2]=ax.in(scene.z);
            f.unit=unit; f.radius=b.radius; f.altitude=int(i)==near ? (b.look==Body::Giant ? over : altitude) : d-b.radius; f.pixels=px; f.camera=camera; f.width=w; f.height=h; f.seconds=seconds; f.julianDay=jd; f.dt=float(dt);
            if (int(i)==near && b.look!=Body::Giant && altitude<3000) { const Vec up=normalize(f.eye); if (int(i)!=ground.wading) murk_=-1; f.water=int(i)==ground.wading && extra[i].id!="earth" ? brown(dive.on() ? -dive.bed() : 0,murkHere(int(i),up,dt),ground.mire(int(i),up)) : waterHere(int(i),up,dt);
                if (int(i)!=ground.wading && f.water.sight>0 && dive.on()) { const double much=planet::Turbid::stir(up*b.radius,-dive.bed(),1); f.water.sight=std::clamp(45*std::pow(f.water.sight/45,much),.6,45.); }      // the measured mean of the place, uneven as the picture from above has it (Worker.cpp)
                if (extra[i].knee>0 && f.water.sight<=0) f.water=stirred(); if (int(i)==ground.wading && f.water.sight<=0) f.water=brown(dive.on() ? -dive.bed() : 0,murkHere(int(i),up,dt),ground.mire(int(i),up)); if (undersea && int(i)==seaOf) undersea->murk(f.water.sight>0 ? Murk{f.water.sight,f.water.silt,f.water.algae,f.water.peat} : Murk{}); }
            const int lamp=sunOf(int(i)); const auto& shine=space.bodies[std::size_t(lamp)].light;
            const Vec light=space.from(int(i),lamp,jd); const double far=std::max(length(light),1.0);
            f.sun=int(i)==lamp ? float3{0,1,0} : toScene(starward(int(i),lamp)); f.torch=torch;
            // The engine's tone curve lifts the middle greys, so white in the sun is given a little less than one.
            const float power=lonely(int(i)) ? float(extra[i].dim) : float(clampd(reference*reference/(far*far),.02,30)*exposure)*.85f;
            const Eclipsed left=int(i)==near || px>30 ? eclipsed(int(i),lamp,to[i]) : Eclipsed{}; const float open=float(left.share), red=float(left.red);
            f.sunColor={power*shine[0]*(open+red),power*.985f*shine[1]*(open+red*.25f),power*.96f*shine[2]*(open+red*.08f)};
            if (int(i)!=lamp && int(i)!=litBack_) f.sunColor=f.sunColor*float(letsBy(lamp,light));      // what a people has hung about its star takes light from its planets as well; to its own it sends it back with mirrors
            if (int(i)==near && rain && rain->host()==near && rain->gloom()>0) f.sunColor=f.sunColor*float(1-.6*rain->gloom());      // deep in a storm of dust its light hardly comes to the ground
            if (omen && omen->now.body==int(i)) { f.sunColor=omen->light(f.sunColor); if (grass) grass->breeze=std::max(grass->breeze,omen->gust()); }
            f.moreCount=0; if (!also.empty() && b.look!=Body::Star && space.root(int(i))==space.root(lit)) {
                f.sunColor=f.sunColor*float(1/all);
                for (const int k:also) { const Body& s=space.bodies[std::size_t(k)]; const double off=std::max(length(space.from(int(i),k,jd)),1.);
                    // A sun some hundreds of times weaker than the first makes a dusk of the night, and an eye on the ground gets used to it. From orbit the day beside it
                    // leaves no trace of that: there its light is raised to a sixth of the day's, and the page says so.
                    const double gives=beside_(int(i),k), raised=int(i)==near && b.look==Body::Globe && gives>1e-4 ? clampd(std::log(std::max(altitude,1.)/4e4)/std::log(25.),0,1) : 0, rise=raised*raised*(3-2*raised);
                    const float p=float(clampd(std::max(gives,std::lerp(gives,kFarSun,rise)),0,30)*exposure*.85/all);
                    f.more[f.moreCount++]={toScene(starwardOther(int(i),k,lamp)),{p*s.light[0],p*.985f*s.light[1],p*.96f*s.light[2]},std::asin(std::min(s.radius/off,1.)),int(i)==near || px>30 ? eclipsed(int(i),k,to[i]).share : 1,k}; }
            }
            double wide=std::asin(clampd(space.bodies[std::size_t(lamp)].radius/far,0,1)), sunLeft=0; if (int(i)==near) { led=1; opens=0; planetLeads=false; }
            if (int(i)==near && b.look==Body::Globe && int(i)!=lamp && !lonely(near)) wide=nightLight(f,int(i),lamp,power/float(all),wide,altitude,sunLeft);
            if (int(i)==near && b.look==Body::Globe) burns(f,near,altitude,lamp);
            if (int(i)==near && daybreak) daybreak->hidden=refuge && near==refuge->body() && refuge->shelters(f.eye);
            if (b.look==Body::Star) {
                // A hole close by draws the star out: half its radius times the speed of light squared is G times its mass.
                if (star && b.parent>=0 && space.bodies[std::size_t(b.parent)].look==Body::Hole) star->partner(int(i),ax.in(space.fromHost(int(i),jd)*-1),space.bodies[std::size_t(b.parent)].radius*4.493776e16);
                if (star && b.mate>=0 && b.drop) star->partner(int(i),ax.in(space.from(int(i),b.mate,jd)),Odd::mass(space.bodies[std::size_t(b.mate)]),b.fill,b.mate);
                const bool gas=pairs && gassy(int(i),d) && b.mate>=0; if (gas) { const Vec way=space.from(int(i),b.mate,jd); pairs->partner(int(i),ax.in(normalize(way)),{0,1,0},length(way)); }
                // The sky draws the star at hand while it is small, sparks the others of its system.
                if (px<(!star ? 4000 : (int(i)==sun && !paired(sun)) || (b.more && Suns::many && near!=sun && !space.bodies[std::size_t(near)].more) || !sparks.ready() ? from(b) : 8) && !gas && !(collectors && collectors->has(int(i)))) continue;
                { const float e=float(std::exp(std::log(glare_(sun))*(1-clampd(std::log(px/kStarFrom)/std::log(4.),0,1)))); if (supers && int(i)==near) supers->exposure(e); if (dwarfs) dwarfs->exposure(1); if (pairs) pairs->exposure(1); }
                // A small disc blinds, a large one has to show its cells.
                if (star) { const bool less=b.fill>0 && b.mate>=0 && space.bodies[std::size_t(b.mate)].radius>b.radius; const int as=less ? b.mate : int(i); const double wide=less ? px*space.bodies[std::size_t(as)].radius/b.radius : px;       // one envelope, one exposure
                    star->exposure(float(std::exp(std::log(glare_(as))*(1-clampd(std::log(wide/from(b))/std::log(4.),0,1))))); }      // in a close pair both show their shape
            }
            if (int(i)==beacon) continue;
            const bool flown=spaceport && (escort_.on() ? escort_.body()==int(i) : int(i)==near && spaceport->roams(near));      // a ship may stand before the eye while the body it is told from lies behind
            if (((!in || (px<.02 && !gassy(int(i),d))) && !space.heavy(int(i)) && !flown) || (aged>=0 && b.parent==aged && epoch->now().moons<.5f)) continue;     // before the birth of its moons there are none
            x.seen=true;
            if (sea && x.sea && seaOf!=int(i) && (seaOf<0 || int(i)==near)) { seaOf=int(i); sea->shoals(x.knee>0); sea->set(seaOf,{.radius=b.radius,.gravity=x.gravity,.pressurePa=x.pressure,.windMS=x.knee>0 ? 3. : x.wind,.dayHours=x.day,.locked=x.locked}); if (floes) floes->set(*dev,seaOf); if (pack) pack->set(*dev,seaOf); if (bergs) bergs->set(seaOf);
                if (vents) vents->set(seaOf); inhabit(); }
            if (undersea && int(i)==seaOf && int(i)==near && altitude<3e4) need(int(i),8);

            Air& a=v.air; a.airy=x.airy; a.sheets=&vacuum;
            if (x.airy) { if (!x.sheets) { x.sheets=std::make_unique<CloudAir>(); x.sheets->init(*dev); x.sheets->shallow(x.knee>0); x.sheets->set(x.model,b.radius); x.haze=0; }
                // A map taken through the dust has it in its colours: going up, the air clears to what is left to draw. In steps too small to see.
                const int thin=x.mieFar>0 ? int(std::lround(40*clampd(std::log(std::max(d-b.radius,1.0)/2e4)/std::log(15.),0,1))) : 0;
                // The model's air is that of a mountain top; over a large city there is ten times as much dust and smoke, up to 2 km and gone at 20.
                if (cities && int(i)==cities->body()) { const double want=int(i)==near ? std::min(cities->paved(dir,altitude,R)*1.6,1.)*(1-clampd(std::log(std::max(altitude,1.)/2e3)/std::log(10.),0,1)) : 0; if (std::fabs(want*12-x.smoke)>.7) x.smoke=int(std::lround(want*12)); }
                // Dust of Mars by the time of its year and in a storm. The map from afar has the usual dust in its colours, not that of a storm.
                const double dusty=rain && rain->host()==int(i) ? rain->haze : 1; const int storm=int(std::lround(std::log2(std::max(dusty,.5))*8));
                if (const int step=thin+100*x.smoke+100000*storm; step!=x.haze) {
                    AirModel m=x.model; if (thin) m.miePermille*=std::pow(x.mieFar/m.miePermille,thin/40.); m.miePermille*=std::pow(9.,x.smoke/12.)*std::exp2(std::max(storm-9,0)/8.+std::min(storm,9)/8.*(1-thin/40.)); x.sheets->set(m,b.radius); x.haze=step; }
                a.sheets=x.sheets.get(); }
            CloudAir& sheets=x.airy ? *x.sheets : vacuum;
            const auto& own=sheets.block();
            sheets.veil(x.airy ? float(1-.55*clampd((std::log(std::max(d-b.radius,1.0))-std::log(5e3))/std::log(60.),0,1)*std::exp(-1.5*std::max(0.0,double(own.ray.y)*own.size.z+double(own.lost.y)*own.size.w-.15))) : 1.f);
            const bool wetter=rain && x.airy && int(i)==near && rain->host()==near; if (x.airy) { const float4 none{0,0,0,0}, m=wetter ? rain->mist() : none, q=wetter ? rain->falls() : none, t=wetter ? rain->tint() : none; sheets.weather(m,q,t); if (clouds) clouds->weather(int(i),m,q,t);
                const Crystals ice=int(i)==near && int(i)!=aged ? x.model.crystals : Crystals{}; sheets.crystals(ice,altitude); if (clouds) clouds->crystals(int(i),ice,altitude); }
            if (x.airy || !frames) sheets.prepare(*dev,f,Lens{});
            if (!frames && primed_.insert(&sheets).second && emscripten_get_now()-began>30) { dirty=true; return; }
            if (surge && surge->body()==int(i)) { surge->skip(planet::normalize(f.eye),f.altitude,jd); surgeAway=surge->before(planet::normalize(f.eye),jd); surgeHigh=f.altitude; surgeUp=surge->heightAt(planet::normalize(f.eye),jd); }
            // A black hole lights with its disc, half a radian wide from here: water mirrors all of it, no narrow path of a star.
            if (x.airy) { const HoleSpec* pit=space.bodies[std::size_t(lamp)].look==Body::Hole ? holes.spec(lamp) : nullptr; const double half=pit && pit->gas==HoleSpec::Thin ? std::atan(pit->outer*pit->metre/far) : 0; sheets.disc(half); if (int(i)==seaOf) linePass_.disc(half>0); }
            a.block=sheets.block(); a.block.sun={f.sunColor.x*float(kPi),f.sunColor.y*float(kPi),f.sunColor.z*float(kPi),own.sun.w};
            if (!x.airy) a.block.size={float(b.radius),float(b.radius)+1,1,1};
            const float3 high=toScene(to[i]);
            a.block.eye={high.x,high.y,high.z,float(d-b.radius)};
            a.block.to={f.sun.x,f.sun.y,f.sun.z,float(wide)};
            f.torch.pack(a.block.torch,[](float3 v) { return v; }); a.block.suns.light(f,[](float3 v) { return v; });
            const bool inYear=int(i)!=aged && !(era.on && !era.today); v.season=inYear ? years.map(int(i)) : gfx::TextureHandle{}; years.numbers(inYear ? int(i) : -1,v.year);
            a.block.season=inYear && int(i)==near ? years.here(near,planet::normalize(f.eye),d-b.radius-altitude) : float4{0,0,0,0}; if (int(i)==home_) underEye=a.block.season;
            if (x.glows>0) {      // the glow of a wood is lost in some 300 lux; a day has a hundred thousand
                double lux=0; for (int k=0;k<f.moreCount;++k) { const auto& m=f.more[k]; lux+=1.1e5*m.power*std::max(m.way.y,0.f)*(m.colour.x+m.colour.y+m.colour.z)/(3*power/all); }
                const double one=1.1e5*(int(i)==near && led<1 ? led : left.share); a.block.life={x.glows,float(one/(one+300)),float(std::fmod(seconds,3600.)),float(1-(1-lux/(lux+300))*(1-sunLeft))}; } else a.block.life={}; if (herd && herd->body()==int(i)) { herd->weather.g=x.gravity; herd->weather.rainMm=x.rain; herd->life=a.block.life; herd->bounce=x.soil && std::min({x.soil->x,x.soil->y,x.soil->z})>.5f ? *x.soil : float3{.30f,.24f,.15f}; const float3 c=x.soil ? *x.soil : herd->bounce; auto& l=herd->weather.land; const float bare=float(std::clamp(1-x.rain/800,.1,.9)); l={true,{c.x,c.y,c.z},bare,.6f*(1-bare),0,0,std::uint32_t(i)+1}; }      // the glow of a wood is lost in some 300 lux
            a.block.cave=settlers.hive() && int(i)==settlers.body() && int(i)==near ? float4{float(settlers.abodes->cave(f.eye)),1/420.f,0,0} : float4{};
            if (wetter) a.block.season.x=std::max({a.block.season.x,float(rain->soaked.white),rain->soaked.wet>0 ? 1e-4f : 0.f});      // fresh snow lies as the old one does; shaders look at what is on a thing only when this is over zero
            if (b.look==Body::Hole || b.look==Body::Place) { x.seen=false; continue; }
            if (craft) { const auto& c=x.soil ? *x.soil : float3{b.color[0],b.color[1],b.color[2]}; craft->under(int(i),a.block,x.airy,c); if (int(i)==near && x.airy) craft->foot(near,f,a.block.foot); }
            if (px>14 && b.look==Body::Giant) need(int(i),1);
            if (px>3 && b.rings[1]>0) need(int(i),2);
            if (px>8 && x.mapped) need(int(i),128);      // its own face at once, long before the ground
            if (px>30 && x.globe) need(int(i),4);
            if (px>30 && x.cloudless) { x.cloudless=false; pageNeed(int(i),4); }      // its clouds had to go while another age stood in its place
            if (px>30 && x.pictured) need(int(i),32);
            if (px>30 && x.pictured && !lean && (d-b.radius)*pixel<b.radius*.0015) need(int(i),256);      // closer than a dot of the picture of 4096
            if (x.globe && int(i)==near && int(i)!=aged && altitude<b.radius*.05 && altitude<3e4) need(int(i),16);
            // Half a minute high above the ground its materials go, far from trees or under the sea the trees; a lower look brings both again.
            if (f.altitude<1e5) x.low=seconds; else if ((x.asked&16) && seconds-x.low>30) { x.asked&=~16; macro.drop(*dev,int(i)); }
            // Where the beds of a canyon are known the rock under the eye is that of the bed (planet/Strata.h).
            if (int(i)==earth && int(i)==near && int(i)!=aged && f.altitude<3e4) {
                double base=0, west=0, share=0, up, thick; const bool here=planet::Strata::at(planet::normalize(f.eye),base,west,share) && share>.5;
                if (here && (x.asked&16) && !macro.bedded(earth) && !macro.names(earth)[Macro::Bare].empty() && macro.ready(earth)>=1) { x.asked&=~16; macro.drop(*dev,earth); need(earth,16); }
                macro.bed(earth,here ? Macro::stoneOf(planet::Strata::find(f.altitude-1.5-base,west,up,thick)) : -1,seconds);
            }
            if (f.altitude<2e5 && f.altitude>-20) x.land=seconds; else if (forest && (x.asked&64) && seconds-x.land>30 && forest->grows(int(i))) { x.asked&=~64; forest->rest(*dev,int(i)); }
            if (forest && x.wood && int(i)!=aged && f.altitude<150000 && f.altitude>-20) { need(int(i),64); if (forest->asks(int(i))) pageNeed(int(i),64); }
            if (!b.stands) items.push_back({int(i),d});
            v.photo=x.photo; v.ago=era.on && b.id=="moon" ? float(std::max(era.ago,0.0)) : 0.f; v.layered=x.sea && sea && seaOf==int(i) && (poured_ || f.altitude<2e5);      // until the sea is there the ground paints its own water, seen from orbit
            if (stones && x.globe) { stones->stand(int(i),ground.has(int(i))); stones->light(int(i),v.air); if (int(i)==near) stones->under(submerged && undersea && seaOf==near ? std::max(f.altitude-bedAt(near,planet::normalize(f.eye)),.05) : -1,!undersea || undersea->black()); }
            if (px>30 && x.globe && int(i)!=aged) {
                // Under water nothing is seen far; by the lamp still less, and its bed does with few tiles: each is drawn three times, and what is smaller than their step comes from Mud.h and the stones.
                const bool under=submerged && int(i)==near;
                // By how dark the water is, little by little, and by nothing the ground itself changes: the lamp grows with the distance of what it falls on. With one
                // step at `lit` an eye at rest at 90 m had fine ground, the lamp went out over it, asked for coarse, was lit, and so on for ever.
                const double dim=under ? undersea ? clampd(undersea->dim()*1.6,0,1) : 0 : 0, grain=under ? lean ? 1.3+3.7*dim : 1.8+.8*dim : 1, seen=under ? 260+(std::clamp(undersea ? undersea->sight() : 260.,lean ? 20. : 30.,lean ? 60. : 260.)-260)*dim : 1e30, step=!under && int(i)==near && settlers.abodes && settlers.abodes->roofed(near,planet::normalize(f.eye)) ? 3.5 : grain;      // under the roofs of a city over all the land nobody sees the ground
                const auto pick=[&] { const auto t=pulse.scope("choose"); ground.choose(f,pixel*step,planes,x.sea && !v.layered,v,seen); };
                const std::size_t asked=ground.wishes.size(); const int wanted=ground.wanted, have=ground.have; pick();
                // Tiles that have just come or changed places may stand higher than the ground the eye was kept over. It is lifted before anybody sees
                // that, by this picture's own eye, for all that is drawn here goes by it; from the next picture on the camera knows the ground itself.
                for (int turn=0;turn<3 && int(i)==near && !under && !fall.on();++turn) {
                    const double r=length(f.eye); const Vec to_=f.eye*(1/r); double h=0; if (!ground.drawn(near,to_,b.radius,h)) break;
                    const double least=std::max(std::min(altitude,foot.on() || dive.on() ? 2. : clampd(altitude*.12,.012,60)),.008), short_=b.radius+h+least*.5-r; if (short_<=0) break;
                    f.eye=to_*(b.radius+h+least); f.altitude=least; dirty=true; ground.wishes.resize(asked); ground.wanted=wanted; ground.have=have; v.tiles.clear(); pick();
                }
                ground.settle(*dev,v);
                if (sea && seaOf==int(i)) {      // the sea is seen no farther than its own horizon; mountains and what may hide behind them reach farther
                    const double e=length(f.eye), horizon=std::sqrt(std::max(e*e-b.radius*b.radius,0.0))*1.05+500;
                    // Over water there is always a sea: from a few metres the horizon is nearer than a deep bed, and all its tiles in the picture lie behind it.
                    // Over a sunken basin or beside it the engine's sheet would cover it: there only a coast well within the horizon counts, for a tile's ball reaches far past its water.
                    const Vec over=planet::normalize(f.eye); const bool basin=sunken(int(i),over) || std::any_of(v.tiles.begin(),v.tiles.end(),[&](const auto& t) { return t.node->sunk && length(t.ball.centre-f.eye)-t.ball.reach<20000; }); const double far=basin ? horizon*.6 : horizon;
                    sea->dry=int(i)!=ground.wading && !under && !v.tiles.empty() && (sunken(int(i),over) || brinkAt(int(i),over)>3) && (e<b.radius || std::none_of(v.tiles.begin(),v.tiles.end(),[&](const auto& t) { return t.node->coast && length(t.ball.centre-f.eye)-t.ball.reach<far-std::min(double(t.node->low),0.0); }));
                }
            }
        }
        std::sort(items.begin(),items.end(),[](const Item& a, const Item& b) { return a.distance>b.distance; });
        if (fauna && fauna->rules.seeking()) grow();      // somebody waits for the answer
        // Where the eye is going the ground is asked for on the way, not on arrival: the end of a flight is known, a wheel that turns nearer goes on for a while.
        if (landing.body>=0 && course.flying() && ground.has(landing.body)) ground.foresee(landing.body,landing.dir,space.bodies[std::size_t(landing.body)].radius,landing.distance);
        else if (course.bound()) {}
        else if (!course.flying() && !submerged && !dive.on() && course.body()==near && near>=0 && ground.has(near)) {
            const auto to=course.spot(); const double d=std::max(to.distance,1.0);
            if (nearing.body==near && seconds>nearing.at) { const double rate=std::log(nearing.distance/d)/std::max(seconds-nearing.at,1e-3); nearing.rate+=(rate-nearing.rate)*std::min(1.0,(seconds-nearing.at)*5); } else nearing.rate=0;
            nearing={near,d,seconds,nearing.rate}; if (nearing.rate>.25) ground.foresee(near,normalize(to.direction),space.bodies[std::size_t(near)].radius,std::max(d*std::exp(-2.5*std::min(nearing.rate,1.2)),2.0));
        }
        place_.reset(); ahead_=1;
        const bool bound=course.bound()!=nullptr, hint=!bound && hinted_.body>=0 && seconds-hinted_.since<6 && !course.moving() && share>=1; const int there_=bound ? hostOf(course.wanted()) : hint ? hinted_.body : -1;      // not `landing`, which the herds let go of before the camera is there
        if (const auto* to=bound ? course.bound() : &hinted_.at; there_>=0 && ground.has(there_)) {
            const auto a=worlds.anchor(there_); double lie=0; ground.height(there_,normalize(to->direction),a.radius,lie); if (extra[std::size_t(there_)].sea) lie=std::max(lie,0.);
            const auto [eye_,look_]=course.over(a,*to,lie); Frame f=views[std::size_t(there_)].frame; f.body=there_; f.radius=a.radius; f.eye=eye_; f.turn[0]=look_.x; f.turn[1]=look_.y; f.turn[2]=look_.z; f.altitude=length(eye_)-a.radius-lie;
            const int tall_=views[std::size_t(there_)].frame.height; const float th=std::tan(camera.fovY*.5f), wide=th*float(w)/float(tall_); const float3 ahead{0,0,-1}, sides[4]={normalize(float3{1,0,0}+ahead*wide),normalize(float3{-1,0,0}+ahead*wide),normalize(float3{0,1,0}+ahead*th),normalize(float3{0,-1,0}+ahead*th)};
            f.camera=camera; f.camera.setPose({0,0,0},{0,0,0,1}); f.seconds=seconds; ahead_=ground.scout(f,pixel,sides,views[std::size_t(there_)],to->direction); place_=f;
        }
        // The camera and the place come together: a place that is still on its way is flown to more slowly from the start (Course::expect). Not behind a film, whose clock is its own.
        course.expect(bound && place_ && !atOnce && !cosmos.on() && aged<0 ? arrival_.left(ahead_*.75+.25*aheadLayers_,seconds) : 0); if (!place_) aheadLayers_=1; if (hint && place_ && ahead_*.75+.25*aheadLayers_<Arrival::kEnough) dirty=true;
        // The ground beside the picture that throws its shadow into it, asked for with the rest.
        for (int i=0;i<=Suns::many;++i) {
            shaders_[i].clear(); tall_[i]=0; const auto& v=views[std::size_t(near)]; if (submerged || v.tiles.empty() || !SunShade::shown(altitude,veiled(near),lean) || (i && i>v.frame.moreCount)) continue;
            Frame f=v.frame; if (i) f.sun=f.more[i-1].way; if (f.sun.y>-.02f) { const auto t=pulse.scope("shaders"); tall_[i]=ground.shaders(f,pixel,planes,v,shaders_[i]); }
        }
        { const auto t=pulse.scope("ask"); ask(); }
        tiles=0; for (const auto& i:items) tiles+=int(views[std::size_t(i.body)].tiles.size());

        // ---- light and the shadow map: a square of ground around the place looked at
        const auto& front=views[std::size_t(near)];
        renderer.lighting.sunColor=render::Lighting{}.sunColor;
        if (craft) craft->bounce(tracing>=0 ? tracing : lean ? 0 : 2);
        renderer.lighting.sunDir=front.frame.sun; renderer.lighting.sunIntensity=std::max({front.frame.sunColor.x,front.frame.sunColor.y,front.frame.sunColor.z});
        // At the height of a man the shadows of animals forty metres away are in the picture too.
        const double reach=std::max(clampd(altitude*2.6,1.5,60000),among || alive ? 34.0 : 0.0);
        ground.lamp(torch.on() && !submerged);
        float highest=front.frame.sun.y; for (int i=0;i<front.frame.moreCount;++i) highest=std::max(highest,front.frame.more[i].way.y);
        const bool searched=!submerged && !front.tiles.empty() && torch.on() && !beside && highest<=-.02f;
        const bool shadows=searched || (!submerged && (!front.tiles.empty() || (station && near==station->body()) || ship(near)) && SunShade::shown(altitude,veiled(near) || front.tiles.empty(),lean) && highest>-.02f);
        // The engine makes its map anew whenever this changes, so a craft in orbit that asks for one (Craft::light) keeps it from frame to frame.
        const bool kept=craft && craft->shaded();
        // The maps of the shadows and the sheets of the streets get their memory, and the programs of the way down are built, while a phone stands high above a planet,
        // one thing in a second and a half; in a flight the first of each held it for up to half a second. What only the planet with towns has waits for that planet.
        const bool towns=cities && cities->body()==near, warms=lean && stands && altitude>2e5 && !front.tiles.empty() && readied_<(towns ? 10 : 4) && seconds>readiedAt_+1.5;
        if (warms) {
            readiedAt_=seconds; dirty=true; pageDemand(1);
            switch (readied_++) {
            case 0: ground.warmHigh(*dev,1); break;
            case 1: ground.warmHigh(*dev,0); break;
            case 2: if (pack) pack->ready(); break;
            case 3: shade.warm(); break;
            case 4: cities->warm(*dev,0); break;
            case 5: if (clouds) clouds->warm(*dev,near,true); break;
            case 6: cities->warm(*dev); break;
            case 7: if (clouds) clouds->warm(*dev,near,false); break;
            case 8: cities->warm(*dev,1); break;
            default: cities->warm(*dev,2);
            }
            pageDemand(0);
        }
        renderer.setShadowQuality(shadows || kept || (lean && readied_) ? render::ShadowQuality::Medium : render::ShadowQuality::Off);
        if (still<.8) settledMaps_=false; else if (!settledMaps_) { settledMaps_=true; shade.fresh(); for (auto& s:shadeMore_) s.fresh(); }      // what came last throws its shadow before the picture rests
        ground.stark=shade.hills=!veiled(near);
        shade.share(tempo.scale()); for (int i=0;i<Suns::many;++i) shadeMore_[i].share(tempo.scale());
        shade.stirred.clear(); for (const auto& q:front.stirred) shade.stirred.push_back({q.away,q.by}); for (auto& s:shadeMore_) s.stirred=shade.stirred;
        shade.look(front.frame,cz*-1.f,shadows && !searched,!Suns::many && near!=aged && !(station && near==station->body()) && !ship(near) && !(cities && cities->streets(near)<(shade.paged() ? 600 : 700)),tall_[0]);
        views[std::size_t(near)].frame.kept=shade.paged();
        if (shadows) {
            float3 mid{0,float(-altitude/unit),0};
            const float3 f=cz*-1.f; if (f.y<-.05f || among || alive) { const float t=std::min(float(altitude/unit)/std::max(-f.y,1e-3f),float(reach*(among || alive ? .9 : .7)/unit)); mid=f*t; mid.y=float(-altitude/unit); }
            const float s=float(reach/unit);
            float3 half{s,s*.35f,s};
            // The engine's map is for its own models. With the nested maps it lies close round them, else a texel of it, centimetres wide, is seen in their shadows.
            Vec middle{}; const double ball=craft && shade.live() ? craft->huddle(near,front.frame.eye,jd,reach*1.5,middle) : 0;
            if (ball>0 && ball<reach) { mid=front.frame.toScene(middle); half=float3{1,1,1}*float(ball/unit); }
            renderer.setShadowBounds(mid-half,mid+half);
        }
        const bool lit_=searched && shade.lamp(front.frame,std::min(torch.reach*6.,altitude*4+4000));
        for (auto& v:views) v.frame.mapCount=0; if (shadows) shade.tell(views[std::size_t(near)].frame);
        for (int i=0;i<Suns::many;++i) {      // each sun has maps of its own, and the block of the air tells where they lie
            Frame f=front.frame; const bool there=shadows && !searched && i<f.moreCount && f.more[i].way.y>-.02f && f.more[i].power>.001; if (i<f.moreCount) f.sun=f.more[i].way;
            shadeMore_[i].look(f,cz*-1.f,there,false,tall_[i+1]); shadeMore_[i].sheet(views[std::size_t(near)].air.block.suns,i); shadeMore_[i].rest(seconds);
        }
        shade.rest(seconds); belt.rest(*dev,seconds);
        // Trees throw theirs as far as the second widest map reaches; low over the ground as far as the widest.
        if (forest) forest->shadowReach(lit_ ? shade.within() : shade.live() ? std::max(shade.paged() ? std::clamp(altitude*4,800.,SunShade::kReach) : 0.,std::max(shade.half(lean ? 1 : 2),std::min(shade.widest()*1.6,280.))) : 0);
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=camera;
        // What the clouds leave of the star's light, before anything that stands under them is drawn.
        if (clouds) for (const auto& i:items) if (const auto k=std::size_t(i.body); extra[k].airy) { const auto t=pulse.scope("roof","clouds"); clouds->roof(*dev,views[k].frame,Lens::of(views[k].frame),*extra[k].sheets,views[k].air.block); }
        std::vector<int> inShip;
        if (!layers.empty()) {
            std::vector<int> order; for (auto i=items.rbegin();i!=items.rend();++i) if (i->body!=aged) order.push_back(i->body);
            { const auto t=pulse.scope("depth"); groundPass(w,h,order); }
            fed.clear();
            if (cities && (course.flying() || course.bound()) && landing.body==cities->body() && landing.distance<2e4) cities->bound={landing.dir,seconds};
            if (destroyer && destroyer->body()>=0) shine(destroyer->body());
            if (destroyer) inShip=shipRooms(near,own.in(eye),pixel);
            for (const auto& l:layers) if (open(*l)) for (const auto& i:items) if (shows(*l,i.body)) { const auto t=pulse.scope("prepare",l->name()); const int left=pageLeft(); l->prepare(*dev,views[std::size_t(i.body)].frame); if (l.get()==sea) spilt_=pageLeft()-left; if (l->host()<0 || l->host()==i.body) fed.insert(l.get());
                // Before the first picture every layer makes its tables. A few in a turn, and only the last turn draws; what is made already costs nothing the next time.
                if (!frames && primed_.insert(l.get()).second && emscripten_get_now()-began>30) { dirty=true; return; } }
            if (whirlPass && whirl.on() && whirl.body==near && near==seaOf) whirlPass->prepare(*dev,views[std::size_t(near)].frame,whirl);
            { const auto t=pulse.scope("grow"); grow(); }
        }
        for (const auto& l:layers) for (std::size_t i=0;i<n;++i) if (shows(*l,int(i)) && (extra[i].seen || (l->roams(int(i)) && !era.gone(int(i))))) l->light(renderer,views[i].frame);
        if (forest) for (const auto& i:items) {      // trees take the light of all suns as if it came from the first
            Air a=views[std::size_t(i.body)].air; for (const auto& s:a.block.suns.bright) if (s.w>0) { a.block.sun.x+=s.x; a.block.sun.y+=s.y; a.block.sun.z+=s.z; }
            forest->light(i.body,a);
        }
        const Vec rows[3]{scene.x,scene.y,scene.z};
        // Lines are drawn straight: none of them over the shadow of a hole. The hole is that of the picture before.
        if (pit>=0 && holes.on() && space.bodies[std::size_t(pit)].look==Body::Hole) stars.hidden=[&,pit](Vec v) { return holes.hides(space.axes(pit,jd).in(v)); }; else stars.hidden=nullptr;
        stars.look(space,worlds,look,jd,unit,rows,h,cosmos.on() ? 0. : -1.); stars.hidden=nullptr;
        ours=-1; if (!space.airy(near)) for (std::size_t i=0;i<n;++i) if (space.bodies[i].id=="sun" && sunOf(near)==int(i)) ours=int(i);
        if (ours>=0) belt.look(*dev,to[std::size_t(ours)],near,to[std::size_t(near)],R,rows,unit,jd,camera,w,h);
        // The dust between the planets and the far comets: of our Sun, today; at another age nobody knows how much of them there was.
        oortSign[2]=0; const bool around=ours>=0 && !submerged && (!era.on || era.today) && !holes.on();
        if (around) {
            const Vec eye=to[std::size_t(ours)]; oort.points=lean ? 2500 : 7000; oort.look(eye,rows,unit); zodiac.look(eye,rows,true); if (zodiac.busy()) dirty=true;
            const Vec v=oort.sign(look.axes.y); const double z=-dot(v,look.axes.z), strong=oort.shown()*(1-clampd(look.galaxy*20,0,1));
            if (z>0 && strong>.01) { oortSign[0]=float(.5+.5*(dot(v,look.axes.x)/(z*Course::kLens*w/h)+look.lens[0])); oortSign[1]=float(.5-.5*(dot(v,look.axes.y)/(z*Course::kLens)+look.lens[1])); oortSign[2]=float(strong); }
        }
        if (pits) {
            // A hole that turns is drawn from the true place; for one at rest seenR() is the same thing.
            const auto* pitted=pit>=0 ? holes.spec(pit) : nullptr; if (fall.on()) holes.watch(pitted && pitted->spin>0 ? fall.trueR() : fall.seenR(),fall.seenV()); else holes.rest();
            std::vector<HoleLamp> lamps; const auto& f=views[std::size_t(std::max(pit,0))].frame;
            if (beacon>=0) { const auto& s=space.bodies[std::size_t(beacon)]; HoleLamp l; l.at=space.axes(pit,jd).in(space.from(pit,beacon,jd)-to[std::size_t(pit)]); l.radius=s.radius; std::copy_n(s.light,3,l.light); lamps.push_back(l); }
            swirl+=fall.on() ? fell*fall.gas() : dt*holes.pace(pit);
            holes.look(*dev,pit,pit>=0 ? f.eye : Vec{},f.turn,lamps,swirl);
            if (holes.on()) holes.prepare(*dev,camera,w,h,stars,space.axes(pit,jd),space.place(pit,jd)+to[std::size_t(pit)]);
        }
        nebulae.look(*dev,(worlds.place(look.body)+look.eye)*(1/Nebulae::kPc),rows,camera,w,h); if (!nebulae.settled()) dirty=true;       // a picture that is still gathering must not fall asleep
        if (!holes.on() && (!era.on || era.today)) mists.look(nebulae,(worlds.place(look.body)+look.eye)*(1/Nebulae::kPc),rows,camera,w,h); else mists.rest();      // clouds of our own days; a bent sky has none
        if (neutrons) { Vec at; int of=-1; if (nebulae.share()>0 && nebulae.star(at)) for (std::size_t i=0;i<space.bodies.size();++i) if (space.bodies[i].look==Body::Neutron && space.bodies[i].parent<0 && length(space.place(int(i),jd)*(1/Nebulae::kPc)-at)<.05) of=int(i); neutrons->covered(of,nebulae.share()); }
        clusters.look(*dev,worlds,look,rows,h); galaxies.look(space,worlds,look,hostOf(course.wanted()),[&](int b) { const auto& x=space.bodies[std::size_t(b)]; return x.look==Body::Hole ? x.radius*Galaxies::kNearHole : 0.; },rows,h);
        const bool bent=holes.on() && space.bodies[std::size_t(pit)].look==Body::Hole;      // the whole sky is Holes.h's then: nothing far away is drawn straight over it
        if (holes.on() && galaxies.strength()>0) { const Vec e=galaxies.eye(); const double key=galaxies.made()+std::round(e.x)*3.1+std::round(e.y)*5.7+std::round(e.z)*7.3; if (!holes.knows(key)) holes.away(*dev,key,galaxies.points(holes.aways())); }
        if (bent) std::erase_if(items,[&](const auto& i) { return i.body!=near && i.body!=pit && holes.hides(space.axes(pit,jd).in(to[std::size_t(i.body)]*-1)); });
        glow.look(space,worlds,look,rows,jd,w,h,bent ? pit : -1);
        labels=stars.names(space,worlds,look,hostOf(course.wanted()),hostOf(look.body),allW,allH); galaxies.names(space,look,labels,allW,allH); clusters.names(look,labels,allW,allH);
        {
            const auto k=std::size_t(near); const bool heavy=extra[k].airy && extra[k].pressure>1.2e5;
            open_=space.bodies[k].look==Body::Giant ? (giant && giant->deep(near) ? course::smooth(-1.5e4,-2e3,over) : 1) : heavy ? course::smooth(4.5e4,6e4,altitude) : 1;
            if (open_<1) for (auto& l:labels) if (l.body!=near) l.strength*=float(open_);
        }
        // A far world behind a mountain of this one: no word and no dot of it over the slope.
        if (space.bodies[std::size_t(near)].look==Body::Globe && altitude<3e4)
            std::erase_if(labels,[&](const Name& l) { return l.body>=0 && l.body!=near && behindHill(near,to[std::size_t(near)],space.from(near,l.body,jd)); });
        if (era.on) std::erase_if(labels,[&](const Name& l) { return era.gone(l.body); });
        signs(look,e.body,e.at,unit,allW,allH); point(front.frame,outW,outH);
        if (era.on && !era.today) marks_.clear();
        if (submerged || deck_.on() || crew_.on() || (rise_>0 && way.eye().y<=0)) labels.clear();
        if (beacon>=0) std::erase_if(labels,[&](const Name& l) { return l.body==beacon; });      // its light comes from elsewhere
        if (bent) std::erase_if(labels,[&](const Name& l) { return l.body>=0 && l.body!=near && l.body!=pit && std::size_t(l.body)<n && holes.hides(space.axes(pit,jd).in(to[std::size_t(l.body)]*-1)); });
        const bool roomToo=deep && (way.on() || veil_>0);
        // Asked for once a picture: every call moves on to the next shift, and the last one is what PRISMA takes back. Bodies and layers with shifts of
        // their own trembled by a third of a pixel at rest, and shores jumped, for the sea was not shifted as the land was.
        const render::Camera shaken=prisma.jitteredCamera(camera,w,h);
        // The hangar of the Death Star is seen through its opening by whoever flies past it, too.
        bool bay=rooms && !roomToo && hasRooms(near) && !course.flying() && altitude<4e3; int behind=deck_.on() ? deck_.level() : 0;
        if (bay && !deck_.on()) { stationOf=near; double best=1e18; for (int i=0;i<deck::kLevels;++i) if (deck::kGates[i].wide>0) { const Hatch q=hatch(i); if (const double d=length(own.in(eye)+q.in*q.radius); d<best) { best=d; behind=i; } } if (best<9e3) rooms->keep(*dev,behind,dock_.on ? dock_.level : behind,behind); else bay=false; }      // the nearest opening
        bay=bay && rooms->ready(*dev,behind);
        if (bay) {
            stationOf=near; const Hatch q=hatch(behind); DeckLayer::Place p; if (deck_.on()) p=DeckLayer::Place::of(deck_); else {
                const auto of=[&](Vec v) { const Vec b=own.in(v); return Vec{dot(b,q.in),dot(b,q.up),dot(b,q.right)}; }; p.eye=of(eye); p.eye.x+=q.radius; p.axes={of(e.turn.x),of(e.turn.y),of(e.turn.z)}; p.level=behind; }
            bay=p.eye.x<0 || deck_.on(); Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); if (bay) rooms->prepare(p,f,sunInRooms(behind),rimInRooms(behind));
        }
        if (!inShip.empty()) {
            ShipLayer::Place p; if (crew_.on()) p=crewPlace(); else { p.eye=own.in(eye); p.axes={own.in(e.turn.x),own.in(e.turn.y),own.in(e.turn.z)}; }
            Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); f.unit=unit; cabins->prepare(p,f,shipSun(near),inShip);
        }
        if (roomToo) { Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); deep->prepare(way,f,dayAtMouth(),way.on() ? -1 : veil_); }
        const bool mist=glacier && white_>0 && glacier->ready(*dev); if (mist) { Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=.95f; glacier->prepare(ice_,f,planet_smooth(white_)); }
        const bool pales=blue && bluer_>0 && blue->ready(*dev); if (pales) { Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=.95f; blue->prepare(halls_,f,dayInHalls(),planet_smooth(bluer_)); }
        const bool wash=ocean && wash_>0 && ocean->ready(*dev); if (wash) { Frame f=inFrame(dt,w,h); f.camera=shaken; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=.9f; ocean->prepare(tideView(),f,planet_smooth(wash_)); }
        if (!frames && primed_.insert(&renderer).second && emscripten_get_now()-began>30) { dirty=true; return; }       // the picture itself has a turn of its own
        renderer.beginScene(shaken,w,h); if (macroLens_.on() || this->stood.wanted()) renderer.consumeResolvedSceneDepth([this](gfx::Device& g, gfx::TextureHandle depth, const render::mat4&, float3) { macroLens_.depth(depth); this->stood.remember(g,depth); });      // the shadows ask for it as well, below
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=shaken;
        Frame jittered=front.frame; jittered.camera=shaken;
        for (const auto& l:layers) for (std::size_t i=0;i<n;++i) if (shows(*l,int(i)) && (extra[i].seen || (l->roams(int(i)) && !era.gone(int(i))))) { const auto t=pulse.scope("submit",l->name()); l->submit(renderer,views[i].frame); }
        if (warms && !shadows) renderer.drawCustomShadow([](gfx::Device&) {});
        if (shadows) renderer.drawCustomShadow([&](gfx::Device& d) {
            const Patient patient(frames>20); const Untried whole(!frames); const auto t=pulse.scope("shadows");
            auto& v=views[std::size_t(near)]; const bool models=craft && craft->nearest(near,front.frame.eye,jd)<reach*1.5;
            // The virtual maps keep their pieces, so they are told what came or changed since the last frame.
            if (shade.paged()) {
                const auto told0=std::chrono::steady_clock::now(); told.changed.clear(); told.moving.clear(); ground.casters(v.frame,pixel,SunShade::kReach*1.6,throwers);
                for (const auto& t:throwers) if (const auto k=Ground::number(t); groundTold.tell(k,v.frame.eye,1e300,{t.ball.centre,t.ball.reach}) || (t.u.misc[0]>0 && t.u.misc[0]!=2)) { told.changed.push_back({t.ball.centre,t.ball.reach}); if (t.u.misc[0]>0 && t.u.misc[0]!=2) groundTold.again(k); }
                groundTold.sweep(&told.changed); for (const auto& l:layers) if (shows(*l,near)) l->casts(v.frame,told);
                const auto told1=std::chrono::steady_clock::now(); bool dressed=false;
                shade.keep(d,v.frame,told,[&](Frame& f) { if (f.column.still() && !dressed) { dressed=true; ground.dress(f,pixel,throwers); } if (f.column.still()) ground.cast(d,f,throwers,f.sunClip,1e30); for (const auto& l:layers) if (shows(*l,near)) { const auto own=pulse.scope("shadows.pages",l->name()); l->shadow(d,f); } return !throwers.empty(); });
                const auto ms=[](auto a, auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); }; tellMs_+=(ms(told0,told1)-tellMs_)*.05; keepMs_+=(ms(told1,std::chrono::steady_clock::now())-keepMs_)*.05;
                renderer.consumeResolvedSceneDepth([this](gfx::Device& g, gfx::TextureHandle depth, const render::mat4& seen, float3) { shade.ask(g,depth,seen); macroLens_.depth(depth); this->stood.remember(g,depth); });
            }
            if (!shade.paged()) { shade.moving.clear(); for (const auto& l:layers) if (shows(*l,near)) l->movers(v.frame,shade.moving); for (int i=0;i<Suns::many;++i) shadeMore_[i].moving=shade.moving; }
            shade.draw(d,v.frame,models,[&](Frame& f) { if (f.column.moving) {} else if (lit_ || shaders_[0].empty()) ground.cast(d,v,f.sunClip,lit_ ? shade.within()*1.2 : std::max(reach,shade.live() ? shade.widest() : 0)*3); else ground.cast(d,f,shaders_[0],f.sunClip,1e30); for (const auto& l:layers) { const auto own=pulse.scope("shadows.layers",l->name()); l->shadow(d,f); } });
            for (int i=0;i<Suns::many;++i) if (shadeMore_[i].live()) {
                Frame f=v.frame; f.sun=f.more[i].way; f.mapCount=0;
                shadeMore_[i].draw(d,f,false,[&](Frame& f) { if (f.column.moving) {} else if (shaders_[i+1].empty()) ground.cast(d,v,f.sunClip,std::max(reach,shadeMore_[i].widest())*3); else ground.cast(d,f,shaders_[i+1],f.sunClip,1e30); for (const auto& l:layers) if (shows(*l,near)) l->shadow(d,f); });
            }
        });
        const bool zero=dev->info().clipDepthZeroToOne;
        renderer.drawCustomOpaque([&](gfx::Device& d) {
            const Patient patient(true,frames>20); const auto t=pulse.scope("opaque");     // the engine's models come right after this, up to drawCustom: a craft whose program is not built held the picture for seconds
            bindSun(renderer);              // slot 1 as everybody expects it, also when no ball is drawn after the marches
            // Grass, trees and animals go before the ground they stand on: its shader is the longest of all, and under them the card then leaves it out.
            const auto stands=[&](const Layer* l) { return l==grass || l==moss || l==forest || l==herd || l==fauna; }; const bool before=!submerged && !views[std::size_t(near)].tiles.empty() && !(epoch->stands() && near==aged) && !(cities && cities->lays(near));     // the map of streets and fields goes over the bare ground
            if (before) { for (const auto& l:layers) if (stands(l.get()) && shows(*l,near)) { const auto own=pulse.scope("opaque.layers",l->name()); l->opaque(d,views[std::size_t(near)].frame); } bindSun(renderer); }
            // The planet itself may be out of the picture behind the film: then a tile of nothing lends its textures to the first drawing.
            if (auto& v=views[std::size_t(near)]; ground.rehearses() && v.tiles.empty() && ground.stage(v)) { ground.draw(d,renderer,v,macro,0,0,forest); v.tiles.clear(); }
            for (auto i=items.rbegin();i!=items.rend();++i) {
                const auto k=std::size_t(i->body); const auto& v=views[k];
                const auto own=pulse.scope("opaque.ground"); if (submerged && i->body!=near) continue;                 // no moon and no star shines through the water: what is seen of the sky its surface draws
                if (i->body==aged && epoch->stands()) continue;
                if (submerged && undersea && undersea->black() && !v.tiles.empty()) ground.dark(d,v);
                else if (!v.tiles.empty()) ground.draw(d,renderer,v,macro,submerged ? 0 : (lean ? .06 : cheaper()>0 ? .15 : .4)/pixel,submerged ? 0 : lean ? macro.far(v.frame.body,pixel,true) : Macro::reach(macro.far(v.frame.body,pixel,false),cheaper(),altitude),forest,cities && !submerged ? cities->hidden(v.frame.body) : gfx::TextureHandle{});      // the layer of the deep lays its own bed over this one
                else if ((star && space.bodies[k].look==Body::Star) || space.bodies[k].look==Body::Neutron || (station && int(k)==station->body() && station->drawn() && v.frame.pixels>3) || (ship(int(k)) && destroyer->drawn())) continue;
                else if (living(i->body)) continue;       // the same
                else if (giant && giant->draws(v.frame)) {}      // its layer has a ball of its own
                else if (!ground.has(i->body) || v.frame.pixels<=30) heaven.ball(d,renderer,v.frame,visible(space.bodies[k],v.frame,pixel),v.air,extra[k].skin);
            }
            for (const auto& i:items) for (const auto& l:layers) if (shows(*l,i.body) && !(before && i.body==near && stands(l.get()))) { const auto own=pulse.scope("opaque.layers",l->name()); l->opaque(d,views[std::size_t(i.body)].frame); }
            if (!parts_.empty()) rehearsal(d,views[std::size_t(near)].frame);
            if (ours>=0) { const double far=std::max(length(to[std::size_t(ours)]),1.); const float3 star=toScene(normalize(to[std::size_t(ours)]*-1)); const float power=float(clampd(reference*reference/(far*far),.02,30))*.85f; belt.stones(d,jittered.camera,w,h,star,{power,power*.985f,power*.96f}); }
            // At the star itself nothing else has an air to look through: its place and size come from here.
            if (near==sun) {
                const double far=std::max(length(to[std::size_t(sun)]),1.0), R=space.bodies[std::size_t(sun)].radius; const float3 way=toScene(to[std::size_t(sun)]*(-1/far));
                if (!frames) vacuum.prepare(*dev,front.frame,Lens{});
                bare.sheets=&vacuum; bare.block=vacuum.block(); bare.block.size={float(R),float(R)+1,1,1}; bare.block.eye={way.x*-float(far),way.y*-float(far),way.z*-float(far),float(far-R)};
                const auto& c=space.bodies[std::size_t(sun)].light; bare.block.sun={float(kPi)*c[0],float(kPi)*.96f*c[1],float(kPi)*.9f*c[2],0}; bare.block.to={way.x,way.y,way.z,float(std::asin(std::min(R/far,1.)))};
            }
            Air blank; if (pit==near || space.airy(near)) { blank=views[std::size_t(near)].air; }
            // Nothing shines beside a lone hole, and a star close to it is drawn below. In a cluster or a nebula the layer of it has the stars.
            if (space.airy(near) || (pit==near && (beacon>=0 || space.companion(pit)<0 || space.bodies[std::size_t(pit)].look==Body::Neutron))) heaven.space(d,jittered,blank,cx,cy,cz,0); else
            heaven.space(d,jittered,near==sun ? bare : views[std::size_t(near)].air,cx,cy,cz,lonely(near) || space.bodies[std::size_t(sun)].look==Body::Hole || (near==sun && paired(sun)) ? 0.f : near!=sun ? planetLeads ? -1.f : 1.f : float(.35*(this->lit(sun) ? 1-clampd(R/(R+altitude)/pixel/from(space.bodies[std::size_t(sun)])-1,0,1) : 1)),float(glare_(sun)/std::max(day,.004)),float(clampd((4700-space.bodies[std::size_t(sun)].starK)/1700,0,1)));
            // Under a lit sky the stars drown in it.
            const auto& f=front.frame; const auto& air=front.air;
            const double veil=air.airy ? std::exp(-std::max(altitude,0.0)/(air.block.size.z*3)) : 0;
            const double dark=1-veil*clampd((highest+.22)/.2,0,1)*clampd(std::log(std::max(day*led,1e-6)/.002)/std::log(25.),0,1);        // at a hundredth of the day the bright ones are out
            if (holes.on()) holes.draw(d,jittered.camera,w,h,stars,space.axes(pit,jd),space.place(pit,jd)+to[std::size_t(pit)],dark,galaxies.strength()*dark*outskirts());
            if (!submerged && (!holes.on() || beacon<0)) stars.draw(d,jittered.camera,w,h,dark,holes.on());        // a bent sky and straight lines over it do not go together
            if (!submerged) mists.draw(d,dark);
            if (!submerged && !holes.on()) clusters.draw(d,jittered.camera,w,h,dark);
            if (!submerged) { if (!holes.on()) galaxies.draw(d,jittered.camera,w,h,dark*outskirts()); glow.draw(d,jittered.camera,w,h,dark); }
            if (around) { const float clear=float(dark*(1-clampd(course.view().galaxy*20,0,1))); zodiac.draw(d,jittered.camera,w,h,clear); oort.draw(d,jittered.camera,w,h,clear); }
            if (!submerged && !(holes.on() && space.bodies[std::size_t(pit)].look==Body::Hole)) nebulae.draw(d,jittered.camera,w,h,dark);       // last: its dust hides what is behind
            // Dust belongs to the view from afar: from a planet the belts are not to be seen.
            if (era.dusty() && sunOf(near)==era.sun) { era.dust(d,jittered.camera,cx,cy,cz,to[std::size_t(era.sun)],rows,w,h,seconds); bindSun(renderer); }
            if (ours>=0 && !submerged && (!era.on || era.today)) belt.dust(d,jittered.camera,w,h,float(dark*clampd((std::log(std::max(altitude/std::max(R,1.),1.))-(lean ? 2.1 : 1))/2,belt.shown(),1)*(1-clampd(course.view().galaxy*20,0,1))));
        });
        renderer.drawCustom([&](gfx::Device& d) {
            const Patient patient; const auto t=pulse.scope("blend");
            bindSun(renderer);
            for (const auto& i:items) {
                const auto k=std::size_t(i.body); const auto& v=views[k];
                if ((!rings || !rings->has(i.body)) && (!era.on || era.rings)) heaven.rings(d,renderer,v.frame,space.bodies[k],v.air,extra[k].skin);
                if (!living(i.body)) ground.drawSea(d,renderer,v);
                if (extra[k].airy && v.frame.pixels>3 && !(submerged && i.body==near)) { Frame f=v.frame; f.camera=jittered.camera; heaven.air(d,f,v.air,cx,cy,cz,zero); }
                for (const auto& l:layers) if (shows(*l,i.body)) { const auto own=pulse.scope("blend.layers",l->name()); if (l.get()==clouds && surge && shows(*surge,i.body)) surge->under(d,v.frame,altitude>surge->height()*1.3); const int left=pageLeft(); l->blend(d,v.frame); if (l.get()==sea && i.body==seaOf) { const bool all=sea->poured() && !spilt_ && pageLeft()==left; if (all!=poured_) { poured_=all; dirty=true; } } if (l.get()==sea && i.body==near && !line_.split()) linePass_.draw(d,*sea,v.frame,line_);
                    if (whirlPass && i.body==whirl.body && i.body==seaOf && l.get()==(submerged && undersea ? static_cast<Layer*>(undersea) : sea)) { whirlPass->draw(d,*sea,v.frame,whirl,-whirlBed,submerged,submerged && undersea ? undersea->white() : Vec{1,1,1}); if (!whirlPass->error().empty()) { pageFail(whirlPass->error().c_str()); whirlPass.reset(); } } }
                if (shell && i.body==shell->body() && !submerged) shell->rings(d,v.frame);
                if (line_.split() && sea && i.body==seaOf && i.body==near) linePass_.draw(d,*sea,v.frame,line_,undersea ? undersea->white() : Vec{1,1,1});
            }
            if (sparks.ready() && !holes.on()) for (std::size_t k=0;k<n;++k) {
                const Body& b=space.bodies[k]; if (b.look!=Body::Star || (int(k)==sun && (near!=sun || !paired(sun))) || era.gone(int(k)) || space.root(int(k))!=space.root(near) || space.heavy(space.root(near))) continue;
                if (b.more && Suns::many && front.frame.moreCount) continue;      // the sky of a planet draws all its suns
                Frame f=views[k].frame; f.camera=jittered.camera; if (f.pixels<kStarFrom && !(this->lit(int(k)) && f.pixels>=8)) sparks.draw(d,f,b.light,std::pow(b.radius/695700e3,2)*std::pow(b.starK/5772,4)*letsBy(int(k),to[k]));
            }
            if (searched) { Frame f=front.frame; f.camera=jittered.camera; f.groundDepth=groundDepth; beam.draw(d,renderer,f,front.air); }
            if (roomToo) deep->draw(d);
            if (bay) rooms->draw(d);
            if (!inShip.empty()) cabins->draw(d);
            if (mist) glacier->draw(d);
            if (pales) blue->draw(d);
            if (grot_ && pall_>0) { grot_->shade(planet_smooth(pall_)); grot_->drawShade(d); }
            if (cistern_ && gloom_>0) { cistern_->shade(planet_smooth(gloom_)); cistern_->drawShade(d); }
            if (wash) ocean->draw(d);
            if (inCave()) { caves->shade(cave_->dark()); caves->drawShade(d); }
        });
        gfx::PassDesc pass; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        const bool wet=lens_.wet(), hot=!wet && vents && seaOf>=0 && vents->hazy(); if (wet) pass.colorTarget=lens_.target(*dev,outW,outH); else if (hot) pass.colorTarget=vents->hazeTarget(*dev,outW,outH); else if (outW!=allW || outH!=allH) pass.colorTarget=blow_.target(*dev,outW,outH);
        // The macro lens stands before the water on the glass and before the hot water: what they bend has gone through it.
        const auto onward=pass.colorTarget; bool melted=false; if (macroLens_.on()) if (const auto t=macroLens_.target(*dev,outW,outH); t.valid()) { pass.colorTarget=t; melted=true; }
        const bool blown=!wet && !hot && onward.valid() && !melted;
        // The first picture is tried once with what is built already: that asks for all it draws with, side by side, and nobody sees it. The real one is drawn when they are there.
        const bool trial=!frames && !tried_ && pageTrial(1);
        { const auto t=pulse.scope("render"); renderer.render(pass,&prisma); } pagePatient(0);
        { const auto t=pulse.scope("prisma"); renderer.resolvePrisma(); }
        dev->endPass();
        if (melted) { const auto t=pulse.scope("macro.lens"); macroLens_.gather(*dev,Lens::of(front.frame),gazesDown_,altitude); gfx::PassDesc glass; glass.clearColorEnabled=false; if (wet || hot) glass.colorTarget=onward; dev->beginPass(glass); macroLens_.lay(*dev,!wet && !hot && (outW!=allW || outH!=allH)); dev->endPass(); }
        if (blown) { gfx::PassDesc glass; glass.clearColorEnabled=false; dev->beginPass(glass); blow_.draw(*dev); dev->endPass(); }
        if (wet) { gfx::PassDesc glass; glass.clearColorEnabled=false; dev->beginPass(glass); lens_.draw(*dev,onward,outW,outH); dev->endPass(); } else lens_.forget(*dev);
        if (hot) { gfx::PassDesc glass; glass.clearColorEnabled=false; dev->beginPass(glass); vents->haze(*dev,views[std::size_t(seaOf)].frame,onward); dev->endPass(); } else if (vents) vents->hazeOff(*dev);
        prior=std::exchange(submitted,dev->gpuSubmissionFence());
        // Prisma keeps its targets for three sizes of the picture, 90 to 110 MB each. Once the size holds, the others go; inside a frame, or they stay for good.
        if (w!=sizedW_ || h!=sizedH_) { sizedW_=w; sizedH_=h; sizedAt_=seconds; } else if (seconds-sizedAt_>.6) prisma.retireUnreferencedSizeCaches();
        renderer.collectRetiredTargets();
        // Behind the film of the Universe a phone keeps little but the picture: the camera is led, nobody looks back, and the film's own pictures need the room. Its ground is coarser, too: on the way down five hundred tiles were in the picture, 150 MB.
        { const auto t=pulse.scope("trim"); const bool tight=lean && cosmos.on(); if (tight!=tight_) { tight_=tight; ground.keeps=tight ? 1 : 4; ground.fine=tight ? .36 : .56; ground.spare=tight ? 90 : 250; ground.least=tight ? .008 : .002; if (craft) craft->keeps(!tight);
            if (grass) tight ? grass->quality(.7f,60,3.2f,1.1e5,.6f,8,true) : grass->quality(.4f,32,3.2f,5e4,.6f,8); }      // one meadow is all there is to draw then, and a bare smear began between the grass at the feet and the herd
          if (tight && craft) craft->tend(front.frame.seconds);      // the lander of the visit before stood there till the end of the film, 80 MB of pictures: over the Earth of the dinosaurs nobody asks the craft for anything
          ground.trim(*dev,tight ? 8 : lean ? 90 : 800,tight ? 90 : lean ? 230 : 570,home_,home_>=0 ? views[std::size_t(home_)].frame.eye : Vec{}); }
        if (trial) { pageTrial(0); tried_=true; prisma.resetMotionHistory(); dirty=true; return; }
        if (pageLate()) dirty=true;                 // go on drawing until all of it is there
        ++frames; pageFrame(1); pulse.end();
    }
    /// Under water the clouds are not drawn: what is seen of the sky there is drawn by the surface itself.
    bool open(const Layer& l) const { return !submerged || (&l!=clouds && &l!=traffic && &l!=surge && &l!=camp && &l!=settlement && &l!=isles); }
    /// A body under a pixel keeps its light and grows to a pixel.
    static Body visible(Body b, const Frame& f, double) {
        if (f.pixels<.9) { const double k=.9/f.pixels; b.radius*=k; for (auto& c:b.color) c=float(std::max(c/(k*k)*40,.002)); }
        return b;
    }
    // Tiles of trees, stones and houses, after the ground itself. An answer may be lost with a body that is opened anew: then ask again.
    struct Asked { std::string layer; Want want; double at, seen; };     // seen: when the layer last wished for it
    static constexpr double kPatience=.6;       // s: what was not wished for that long is out of the picture
    std::vector<Asked> growing; std::vector<Ground::Key> flying; bool hungry=false, bare_=false;
    // The layers that got a body in this picture. One whose body is out of sight still holds the numbers and wishes of the last time:
    // beside the Moon the sea ice of an Earth left too early kept the share at nothing for good.
    std::unordered_set<const Layer*> fed;
    bool counts(const Layer& l) const {
        if (fed.contains(&l) || l.host()>=0) return fed.contains(&l);
        for (std::size_t i=0;i<space.bodies.size();++i) if (l.roams(int(i))) return true;
        return false;
    }
    void grow() {
        std::erase_if(growing,[&](const Asked& a) { return seconds-a.at>20; });
        // Weights compare tiles of one layer only, so the layers take turns. Trees are seen from kilometres, grass and stones from metres: three turns; a town without its streets and houses is no town: four.
        struct Turn { double at; const Layer* first; Want second; };
        std::vector<Turn> all; std::vector<Want> some; int due=0, lack=0;
        for (const auto& l:layers) {
            // Herds are looked for from orbit too, and while a flight goes to them.
            if (!counts(*l) && !(l.get()==fauna && (fauna->rules.seeking() || (landing.body>=0 && seconds-landing.at<60)))) continue;
            // From tens of kilometres herds are only being got ready, and they stand on the finest heights there are: the ground in the picture goes first.
            if (bare_ && l.get()==fauna && !fauna->rules.seeking() && home_>=0 && views[std::size_t(home_)].frame.altitude>18000) continue;
            some.clear(); l->wants(some);
            // What stands at the end of a flight is asked for during it, before what is only flown over.
            if (place_ && fed.contains(l.get()) && open(*l) && shows(*l,place_->body)) { std::vector<Want> far_; const int n=l->ahead(*dev,*place_,far_); due+=n; lack+=int(far_.size()); for (auto& w:far_) if (std::none_of(some.begin(),some.end(),[&](const Want& q) { return q.body==w.body && q.tile==w.tile; })) { w.weight*=100; some.push_back(w); } }
            std::sort(some.begin(),some.end(),[](const Want& a, const Want& b) { return a.weight>b.weight; });
            for (auto& a:growing) if (a.layer==l->name() && std::any_of(some.begin(),some.end(),[&](const Want& w) { return w.body==a.want.body && w.tile==a.want.tile; })) a.seen=seconds;
            for (std::size_t i=0;i<some.size();++i) all.push_back({double(i+1)/(l.get()==forest || l.get()==isles ? 3 : l.get()==cities ? 4 : 1),l.get(),some[i]});
        }
        if (place_) aheadLayers_=due ? 1-double(lack)/due : 1;
        std::erase_if(growing,[&](const Asked& a) {
            if (seconds-a.seen<=kPatience) return false;
            const auto& t=a.want.tile; pageDrop(a.layer.c_str(),a.want.body,t.face,t.level,t.x,t.y); return true; });
        std::stable_sort(all.begin(),all.end(),[](const Turn& a, const Turn& b) { return a.at<b.at; });
        hungry=!all.empty(); int room=pageRoom();
        // What stands on the ground waits for the ground, so while some of it in the picture is missing two of three places are the ground's.
        if (bare_) room=std::min(room,std::max(1,(room+int(growing.size()+flying.size()))/(place_ && ahead_<.6 ? 6 : 3))-int(growing.size()));      // on the way to a place its first ground goes before all that stands on it
        for (const auto& [at,l,w]:all) {
            if (room<=0) break;
            if (std::any_of(growing.begin(),growing.end(),[&](const Asked& a) { return a.want.body==w.body && a.want.tile==w.tile && a.layer==l->name(); })) continue;
            if (pageGrow(l->name(),w.body,w.tile.face,w.tile.level,w.tile.x,w.tile.y,at)) { growing.push_back({l->name(),w,seconds,seconds}); --room; }
        }
        if ((hungry=!all.empty())) dirty=true;
    }
public:
    void give(const char* layer, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) {
        std::erase_if(growing,[&](const Asked& a) { return a.want.body==body && a.want.tile==t && a.layer==layer; });
        if (deep && std::string_view(layer)=="inside") deep->gas(*dev,bytes,size);
        if (grot_ && std::string_view(layer)=="grotto" && body==denOf && size) grot_->give(*dev,bytes,size);
        if (cistern_ && std::string_view(layer)=="cistern" && body==dripOf && size) cistern_->give(*dev,bytes,size);
        if (caves && cave_ && std::string_view(layer)=="caves" && body==caveOf && size) caves->give(*dev,bytes,size,cave_->field(),lean ? spires->spec().flock*2/5 : spires->spec().flock);
        for (const auto& l:layers) if (std::string_view(l->name())==layer) l->give(*dev,body,t,bytes,size);
        dirty=true;
    }
    /// The ground of a body has other heights now (Layer::again): all of it, or what one layer laid on one tile.
    void again(int body, const char* layer=nullptr, const planet::Tile* t=nullptr) { for (const auto& l:layers) if (!layer || std::string_view(l->name())==layer) l->again(body,t); dirty=true; }
    void fine(double k) { ground.fine=std::clamp(k,.2,2.0); dirty=true; }
    void coarse(double pixels, double stand, double rise) { ground.coarse=pixels; ground.stand=stand; ground.rise=rise; dirty=true; }
    void ask() {
        auto& w=ground.wishes;
        std::sort(w.begin(),w.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; });
        int room=pageRoom(); if (hungry) { const int all=room+int(growing.size()+flying.size()); room=std::min(room,all-std::max(1,all/3)-int(flying.size())); }     // the layers wait for the same workers
        bare_=std::any_of(w.begin(),w.end(),[](const auto& q) { return !q.later; });
        std::erase_if(flying,[&](const Ground::Key& k) {
            const auto way=ground.still(k,kPatience); if (way==Ground::Way::Gone) pageDrop("",k.body,k.face,k.level,k.x,k.y); return way!=Ground::Way::Wanted; });
        double rank=0;
        for (const auto& q:w) {
            if (room--<=0) break;
            ground.asked(q.key); pageWish(q.key.body,q.key.face,q.key.level,q.key.x,q.key.y,(q.later ? 1000 : 0)+rank++,q.draft);
            if (std::find(flying.begin(),flying.end(),q.key)==flying.end()) flying.push_back(q.key);
        }
        share=ground.wanted ? double(ground.have)/ground.wanted : w.empty() ? 1 : 0;
        for (std::size_t i=0;i<extra.size();++i) if (extra[i].globe && (extra[i].asked&4) && views[i].frame.pixels>30 && extra[i].seen && !ground.has(int(i))) share=0;
        for (const auto& l:layers) if (counts(*l) && (l.get()!=cities || hostOf(course.body())==earth)) share=std::min(share,l->ready());        // elsewhere the cities keep what they said last
        if (share>1-1e-6) share=1;      // a sum of shares may end a hair below, and the line of loading would stay for good
    }
    std::string waits() const {
        std::string s; const auto add=[&](std::string t) { s+=(s.empty() ? "" : " ")+t; };
        if (ground.have<ground.wanted || ground.wanted==0) add("ground "+std::to_string(ground.have)+"/"+std::to_string(ground.wanted)+" wishes "+std::to_string(ground.wishes.size()));
        for (std::size_t i=0;i<extra.size() && i<views.size();++i) if (extra[i].globe && (extra[i].asked&4) && views[i].frame.pixels>30 && extra[i].seen && !ground.has(int(i))) add("maps of "+space.bodies[i].id);
        for (const auto& l:layers) if (counts(*l)) if (const double r=l->ready(); r<1-1e-6) add(std::string(l->name())+" "+std::to_string(r).substr(0,4));
        return s;
    }
    static render::quat quaternion(float3 x, float3 y, float3 z) {
        const float t=x.x+y.y+z.z; render::quat q;
        if (t>0) { const float s=2*std::sqrt(t+1); q={(y.z-z.y)/s,(z.x-x.z)/s,(x.y-y.x)/s,s/4}; }
        else if (x.x>y.y && x.x>z.z) { const float s=2*std::sqrt(1+x.x-y.y-z.z); q={s/4,(y.x+x.y)/s,(z.x+x.z)/s,(y.z-z.y)/s}; }
        else if (y.y>z.z) { const float s=2*std::sqrt(1+y.y-x.x-z.z); q={(y.x+x.y)/s,s/4,(z.y+y.z)/s,(z.x-x.z)/s}; }
        else { const float s=2*std::sqrt(1+z.z-x.x-y.y); q={(z.x+x.z)/s,(z.y+y.z)/s,s/4,(x.y-y.x)/s}; }
        return q;
    }
};
std::unique_ptr<World> app;
}

extern "C" {
/// For pictures and checks: the clouds are finished in one frame instead of a second.
EMSCRIPTEN_KEEPALIVE void world_layer(const char* name, int on) { app->layer(name,on); }
/// Neutron stars: how many times slower than in truth the body is shown turning; are beams and fields drawn, which no eye would see.
EMSCRIPTEN_KEEPALIVE double world_slower(int body) { return app->neutrons ? app->neutrons->slower(body) : 1; }
EMSCRIPTEN_KEEPALIVE void world_unseen(int on) { app->unseen=on; app->dirty=true; if (app->neutrons) app->neutrons->unseen(on); }
EMSCRIPTEN_KEEPALIVE void world_bare(int body) { app->bald(body); }
/// How many sights of 960 fall through the ground; the place of the last one, degrees.
EMSCRIPTEN_KEEPALIVE double world_walls(double* to) { return app->walls(to); }
EMSCRIPTEN_KEEPALIVE int world_holes(double* place) { return app->gaps(place); }
/// What the line of loading waits for: "ground 12/18 Pack 0.4 ...", the unready ones only.
/// For checks: the finest level of the ground that lies where the camera looks, and the one this distance asks for.
EMSCRIPTEN_KEEPALIVE double* world_laid(int body, double lat, double lon, double distance) {
    static double s[2]; const auto [there,due]=app->laid(body,planet::direction(lat,lon),distance); s[0]=there; s[1]=due; return s;
}
EMSCRIPTEN_KEEPALIVE void world_scout(int body, double lat, double lon, double distance, double tilt, double heading) { app->scout(body,{planet::direction(lat,lon),distance,heading*kPi/180,tilt*kPi/180}); }
/// For checks: how much of the place a flight goes to is here, of its ground and of what stands on it; 1 where none is under way.
EMSCRIPTEN_KEEPALIVE double* world_ahead() { static double s[2]; s[0]=app->ahead_; s[1]=app->aheadLayers_; return s; }
EMSCRIPTEN_KEEPALIVE const char* world_waits() { static std::string s; s=app->waits(); return s.c_str(); }
/// Another age of a body: forty numbers of EpochState, null for today; its maps before that, see Epoch::map().
/// The whole system at another age, numbers of Era::set. Null: today.
EMSCRIPTEN_KEEPALIVE void world_era(int body, const double* p, int count) { app->setEra(body,p,count); }
EMSCRIPTEN_KEEPALIVE void world_age(int body, const float* p) { EpochState s; if (p) std::memcpy(&s,p,sizeof s); app->age(body,p ? &s : nullptr); }
/// The city of a people round their planet in a year: floats of CityShell::State; body -1: none.
EMSCRIPTEN_KEEPALIVE void world_shell(int body, const float* p, int n) { app->dirty=true; if (app->shell) app->shell->set(body,p,n); }
EMSCRIPTEN_KEEPALIVE int world_age_map(int which, int w, int h, const std::uint8_t* p) { app->dirty=true; if (which<0) { if (app->epoch) app->epoch->empty(*app->device()); return 1; } return app->epoch && app->epoch->map(*app->device(),which,w,h,p); }
/// Plates of another age, see Epoch: their sheets (null: none), and where they are now (`n` turns x, y, z, w).
EMSCRIPTEN_KEEPALIVE int world_age_sheets(const float* v, int corners) { app->dirty=true; return app->epoch && app->epoch->sheets(*app->device(),v,corners); }
EMSCRIPTEN_KEEPALIVE void world_age_turns(const float* q, int n, float fine) { app->dirty=true; if (app->epoch) app->epoch->turns(q,n,fine); }
/// Points of the ground a pixel gets, 0.9 by itself; for measurements.
EMSCRIPTEN_KEEPALIVE void world_fine(double k) { app->fine(k); }
/// Virtual shadows of the sun: 1 on, 0 off, -1 as it is; only on a page opened with ?pages=1. Gives what they do now, for checks: pages asked for, there, missing, drawn in the last frame.
EMSCRIPTEN_KEEPALIVE const char* world_pages(int on) { return app->pages(on); }
EMSCRIPTEN_KEEPALIVE void world_coarse(double pixels, double stand, double rise) { app->coarse(pixels,stand,rise); }      // for measurements
EMSCRIPTEN_KEEPALIVE void world_instant(int on) { app->instant(on); }
EMSCRIPTEN_KEEPALIVE void world_scene(const char* json) { app->load(json); app->ready=true; }
/// Bodies change in place or leave, see World::reshape(); the page passes a list.
EMSCRIPTEN_KEEPALIVE void world_fates(const char* json) { app->setLives(json); }
EMSCRIPTEN_KEEPALIVE void world_reshape(const char* json) { app->reshape(json); }
/// Where water can be liquid around a star: four distances, m; zeros put it out.
EMSCRIPTEN_KEEPALIVE void world_zone(int star, double a, double b, double c, double d) { const double at[4]{a,b,c,d}; app->stars.zone(star,at); app->dirty=true; }
/// distance 0: the overview, below 0: the overview from this place; degrees and metres
EMSCRIPTEN_KEEPALIVE void world_go(int body, double lat, double lon, double distance, double tilt, double heading, int fly) {
    app->tele_.free(); const bool whole=distance<0; app->go(body,{planet::direction(lat,lon),whole ? app->space.bodies[std::size_t(body)].radius*4 : distance,heading*kPi/180,tilt*kPi/180,whole},fly);
}
/// The same view, now of the body that stands in the place of another (the ground of another age).
EMSCRIPTEN_KEEPALIVE void world_swap(int from, int to, double lat, double lon, double distance, double tilt, double heading) {
    app->swap(from,to,{planet::direction(lat,lon),distance,heading*kPi/180,tilt*kPi/180});
}
/// The ground of a body made ready before it is shown; 1: its six faces are there. -1: none any more.
EMSCRIPTEN_KEEPALIVE void world_shown() { app->shown(); }
EMSCRIPTEN_KEEPALIVE int world_has(int body) { return app->grounded(body) ? 1 : 0; }
/// The share of the way to another world that is behind.
EMSCRIPTEN_KEEPALIVE double world_progress() { return app->course.progress(); }
/// The page makes the ground of this body (-1: of none): a flight there goes slowly until it is ready.
EMSCRIPTEN_KEEPALIVE void world_making(int body) { app->making=body; app->dirty=true; }
/// The body `to` has taken the place of `from`, which goes; the camera stays or flies on.
EMSCRIPTEN_KEEPALIVE void world_become(int from, int to) { app->become(from,to); }
/// Away from here at once: where to is not known yet.
EMSCRIPTEN_KEEPALIVE void world_lift(int more) { app->lift(more); }
EMSCRIPTEN_KEEPALIVE int world_await(int body) { return app->await(body) ? 1 : 0; }
/// The file of a layer; 0: broken or no such layer.
EMSCRIPTEN_KEEPALIVE int world_file(const char* layer, const std::uint8_t* p, int size) { return app->file(layer,p,std::size_t(size)); }
/// An animal of the walk; speed: metres a second of its clip. Returns its number, -1 when the file is broken.
EMSCRIPTEN_KEEPALIVE int world_beast(const char* name, const char* glb, int size, double speed) { return app->beast(name,std::string(glb,std::size_t(size)),speed); }
/// A picture of a model that came without them: 0 colour, 1 normals, 2 roughness. It is drawn when all three are here.
EMSCRIPTEN_KEEPALIVE int world_beast_picture(int beast, int which, int w, int h, const std::uint8_t* rgba) { return app->dress(beast,which,w,h,rgba); }
/// Whether a model is still kept; one that nobody has been near for half a minute is not, and its file is to be fetched again.
/// The page brings what was let go: the file of world_beast() once more; pictures that lie beside it follow with world_beast_picture().
EMSCRIPTEN_KEEPALIVE int world_beast_sharpen(int beast, const char* glb, int size) { return app->sharpen(beast,std::string(glb,std::size_t(size))) ? 1 : 0; }
/// How many models are here; `fine`: how many of them whole.
EMSCRIPTEN_KEEPALIVE int world_beasts(int* fine) { const auto n=app->beastsKept(); *fine=n.first; return n.second; }
EMSCRIPTEN_KEEPALIVE int world_beast_here(int beast) { return app->beastHere(beast) ? 1 : 0; }
/// Trees give way to a view of animals: World::glade().
EMSCRIPTEN_KEEPALIVE void world_glade(int body, double lat, double lon, double heading, double back, double ahead, double r) { app->glade(body,planet::direction(lat,lon),heading*kPi/180,back,ahead,r); }
/// Opens the walk at a place; body -1 closes it.
EMSCRIPTEN_KEEPALIVE void world_walk(int body, double lat, double lon) { if (body<0) app->walkOver(); else app->walk(body,planet::direction(lat,lon)); }
/// A herd of it: how many, metres east and north, heading in degrees, metres around its middle, speed, share of young, whether it grazes.
EMSCRIPTEN_KEEPALIVE void world_walkers(int kind, int count, double east, double north, double heading, double spread, double speed, double young, int grazes) {
    app->walkers({kind,count,east,north,heading*kPi/180,spread,speed,1,float(young),grazes!=0});
}
/// Who lives on a body: the whole fauna.json and the body's key in it. Returns how many kinds.
EMSCRIPTEN_KEEPALIVE int world_animals(int body, const char* table, const char* key) { return app->animals(body,table,key); }
/// The model a page was asked for with animal(): beast is the answer of world_beast(). kind: the number in fauna.json, and 1000 more for each look of "forms", counted from one.
EMSCRIPTEN_KEEPALIVE void world_animal(int body, int kind, int beast) { app->animal(body,kind,beast); }
/// A settlement for a body, bytes of Township::packed() as the worker made them; no bytes: it is taken away. 0: not such bytes. Who lives there is asked for with townsman().
EMSCRIPTEN_KEEPALIVE int world_settle(int body, const std::uint8_t* bytes, int size) { return app->settle(body,bytes,std::size_t(size)); }
/// The form of its houses a worker should grow next (Abodes::wanted), and one that is grown, bytes of Grown::packed(); no bytes: it did not come, it may be asked for again.
EMSCRIPTEN_KEEPALIVE int world_settle_wants() { return app->settleWants(); }
EMSCRIPTEN_KEEPALIVE int world_settle_form(int mass, const std::uint8_t* bytes, int size) { if (size<=0) { if (auto* a=app->settlers.abodes) a->refuse(mass); return 0; } auto g=std::make_unique<abode::Grown>(); if (!app->settlers.abodes || !g->unpack(bytes,std::size_t(size)) || !app->settlers.abodes->give(mass,std::move(g))) return 0; app->dirty=true; return 1; }
EMSCRIPTEN_KEEPALIVE void world_townsman(int who, int beast) { app->townsman(who,beast); }
/// {residents, of them outside and near the camera, carriers, share of the houses that stand ready, latitude, longitude, radius, triangles of houses, of carriers, how many of the kinds of those who live there have their bodies here, draws a frame for the houses, bytes of them on the card, degrees from the north: where to look over its middle from between the roofs (Settlers::outlook), 1: houses as tall as the trees}
EMSCRIPTEN_KEEPALIVE const double* world_settled() {
    static double s[14]; std::fill(s,s+14,0.); const auto& t=app->settlers; if (t.body()<0) return s; s[12]=t.outlook(t.tall() ? 148 : 66); s[13]=t.tall(); const auto up=t.over(0,0); s[0]=t.hive() ? t.town().homes.population : t.town().homes.whole>0 ? double(t.town().plan.population) : t.life().all().empty() ? t.town().homes.population : double(t.life().all().size()); s[1]=double(t.life().open().size()); s[2]=double(t.haul().all().size()); s[3]=t.abodes->ready(); s[4]=planet::latitude(up); s[5]=planet::longitude(up); s[6]=t.town().homes.radius; s[7]=double(t.abodes->triangles()); s[10]=double(t.abodes->calls()); s[11]=double(t.abodes->bytes()); s[8]=t.bustle ? double(t.bustle->triangles()) : 0; for (int i=0;i<Township::kWho;++i) s[9]+=t.town().kinds[std::size_t(i)]<0 || app->townsman(i); return s;
}
/// What the walls of its houses are made of: names of examples/world/materials, one a line; the pictures of each go to world_settle_sheet(), 512 x 1024, four bytes a pixel.
EMSCRIPTEN_KEEPALIVE const char* world_settle_sheets() { static std::string s; s.clear(); for (const auto& n:app->settlers.abodes->wants()) s+=n+'\n'; return s.c_str(); }
/// What that settlement is built of, as built() of Abodes.h tells it.
EMSCRIPTEN_KEEPALIVE const char* world_settle_built() { static std::string s; s=app->settlers.body()<0 ? std::string() : app->settlers.abodes->built(); return s.c_str(); }
/// What the model says of a living cover on its ground (src/Mat.h), told() of MatBed.h.
EMSCRIPTEN_KEEPALIVE const char* world_settle_mat() { static std::string s; s=app->settlers.body()<0 ? std::string() : told(app->settlers.town().sod); return s.c_str(); }
EMSCRIPTEN_KEEPALIVE void world_settle_sheet(const char* name, const std::uint8_t* form, const std::uint8_t* look) { if (auto* a=app->settlers.abodes) a->sheet(*app->device(),name,form,look); app->dirty=true; }
/// The model of the small folk a page was asked for with clinker(): beast as in world_animal().
EMSCRIPTEN_KEEPALIVE void world_clinker(int coat, int beast) { app->clinker(coat,beast); }
/// Looks for the nearest herd of a kind; the answer comes through world_found().
EMSCRIPTEN_KEEPALIVE void world_seek(int body, int kind, double lat, double lon) { app->seek(body,kind,planet::direction(lat,lon)); }
/// Null while the search goes on; then once: kind (-1: nobody), lat, lon, distance, tilt.
EMSCRIPTEN_KEEPALIVE const double* world_found() {
    static double o[5]; Fauna::Found f; if (!app->found(f)) return nullptr;
    const Vec d=f.kind<0 ? Vec{0,1,0} : f.dir; o[0]=f.kind; o[1]=planet::latitude(d); o[2]=planet::longitude(d); o[3]=f.distance; o[4]=f.tilt; return o;
}
EMSCRIPTEN_KEEPALIVE const float* world_walkers_seen(int* count) { static std::vector<float> o; o=app->walkersSeen(); *count=int(o.size()/5); return o.data(); }
/// One animal led so that its forefoot comes down at a place in `after` seconds: World::lead().
EMSCRIPTEN_KEEPALIVE int world_march(int kind, double lat, double lon, double heading, int left, double after, double size) { return app->lead(kind,planet::direction(lat,lon),heading*kPi/180,left!=0,after,size) ? 1 : 0; }
/// This model is kept whole for a shot that is to come. Returns whether all of it is here.
EMSCRIPTEN_KEEPALIVE int world_hold(int kind) { return app->hold(kind) ? 1 : 0; }
/// A herd led by the film: World::drive(), kDriven numbers for each animal. No animals: it goes.
EMSCRIPTEN_KEEPALIVE int world_drove(int kind, const double* p, int n) { return app->drive(kind,p,n) ? 1 : 0; }
/// The fall of the asteroid seen from the ground: Omen::Sight, angles in degrees; body -1: nothing. 1: its program stands.
EMSCRIPTEN_KEEPALIVE int world_omen(int body, double toward, double ago, double azimuth, double high, double wide, double clock) {
    if (!app->omen) return 0; const double k=kPi/180; app->omen->now={body,toward*k,ago,azimuth*k,high*k,wide*k,clock}; app->dirty=true; const bool stands=app->omen->ready(*app->device()); if (!app->omen->error().empty()) pageFail(app->omen->error().c_str()); return stands ? 1 : 0;
}
EMSCRIPTEN_KEEPALIVE void world_march_stands(int on) { app->marchStands=on!=0; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE const double* world_marching() { static std::array<double,8> o; if (!app->march.on()) return nullptr; o=app->marching(); return o.data(); }
EMSCRIPTEN_KEEPALIVE void world_sleep(int on) { app->away=on!=0; }
/// Pictures of animals that wait to be packed.
EMSCRIPTEN_KEEPALIVE int world_packing() { return app->packing(); }
/// Rows of five floats, see herds().
EMSCRIPTEN_KEEPALIVE const float* world_noises(int* count) { static std::vector<float> o; o=app->noises(); *count=int(o.size()); return o.data(); }
/// Rows of six floats, see herds().
EMSCRIPTEN_KEEPALIVE const char* world_sea_cries() { static std::string s; s=app->seaCries(); return s.c_str(); }
EMSCRIPTEN_KEEPALIVE const double* world_ear(int* count) { static std::vector<double> o; o=app->ear(); *count=int(o.size()); return o.data(); }
EMSCRIPTEN_KEEPALIVE const double* world_sources(int* count) { static std::vector<double> o; o=app->sources(); *count=int(o.size()); return o.data(); }
EMSCRIPTEN_KEEPALIVE const double* world_muffled(double x, double y, double z) { static std::array<double,2> o; o=app->muffled({x,y,z}); return o.data(); }
EMSCRIPTEN_KEEPALIVE const float* world_cries(int* count) { static std::vector<float> o; o=app->cries(); *count=int(o.size()); return o.data(); }
EMSCRIPTEN_KEEPALIVE const float* world_herds(int* count) { static std::vector<float> o; o=app->herds(); *count=int(o.size()/6); return o.data(); }
/// The animal under a point of the page (shares of it), 0: none; slack: how far beside it one may press, in shares of the height.
EMSCRIPTEN_KEEPALIVE unsigned world_beast_at(double x, double y, double slack) { return app->beastAt(x,y,slack); }
/// Metres from the body at hand to another one of the scene, 0: the camera is at none.
EMSCRIPTEN_KEEPALIVE double world_apart(int body) { return app->apart(body); }
/// The outline of an animal from its side (Outline.h) and its metres along the ground and up, as JSON; empty: its body is not here.
EMSCRIPTEN_KEEPALIVE const char* world_beast_side(unsigned id) { static std::string s; s=app->beastSide(id); return s.c_str(); }
/// The thing under a point of the page, whatever it is but an animal: a flat object of JSON (Told.h), empty: nothing that can say what it is.
EMSCRIPTEN_KEEPALIVE const char* world_told(double x, double y) { static std::string s; s=app->toldAt(x,y); return s.c_str(); }
/// One of a settlement again, by the `id` world_told() gave: what they do now. Empty: gone indoors or out of sight.
EMSCRIPTEN_KEEPALIVE const char* world_told_of(unsigned id) { static std::string s; s=app->toldBeast(id); return s.c_str(); }
/// A plant of the herbarium of a planet (planet/Herbs.h) by its number in the list: the name and the reason the model gave it and what it lives by; empty: there is none. `numbers`: of the planet, as the workers get them.
EMSCRIPTEN_KEEPALIVE const char* world_species(const char* numbers, int which) {
    static std::string s; s.clear(); const auto all=planet::herbs(planet::Json(numbers)); if (which<0 || std::size_t(which)>=all.size()) return s.c_str(); const auto& q=all[std::size_t(which)];
    Told o; o.text("name",q.name).text("line",q.line).number("tall",q.tallM).number("wide",q.wideM).number("warmFrom",q.warmFrom).number("warmTo",q.warmTo).number("rainFrom",q.rainFrom).number("rainTo",q.rainTo).number("open",q.open).number("storey",int(q.storey)); s=o.json(); return s.c_str();
}
/// The camera goes along with an animal; 0 lets it go, the camera stays where it is. False: that animal is not there.
EMSCRIPTEN_KEEPALIVE int world_follow(unsigned id) { app->tele_.free(); if (id) return app->followed(id); if (app->swim_.on()) { app->unswim(); return 1; } const bool was=app->follow.on(); if (was) app->hold(); return was; }
/// Of an animal in sight, id 0: of the one that is followed: its number, kind, look (-1: none), what it does (Deed), 1: a calf, how many of its kind are with it, size against the
/// grown one, metres to the eye, metres a second, body, how it gets about (Herd::gait). Null: nobody; the number alone and kind -1: the followed one is gone and has let the camera go, told once;
/// kind -3: one of the water, world_swimmer() tells of it.
EMSCRIPTEN_KEEPALIVE const double* world_beast_of(unsigned id) {
    static double s[11]; std::fill(s,s+11,0.); auto& f=app->swim_.on() ? app->swim_ : app->follow; const bool own=!id; if (own) { if (const auto gone=std::exchange(app->told_,0u)) { s[0]=gone; s[1]=-1; return s; } if (!f.on()) return nullptr; id=f.id(); }
    if (World::ofSea(id)) { Follow::Target t; const bool here=app->seaWhere(id,t); if (!own && !here) return nullptr; s[0]=id; s[1]=here ? -3 : -2; s[7]=own ? f.distance() : length(app->pose_.eye-t.middle); s[8]=own ? f.speed() : 0; s[9]=own ? f.body() : app->pose_.body; return s; }
    const auto a=app->beastOf(id); if (a.kind<0) { if (!own) return nullptr; s[0]=id; s[1]=-2; return s; }
    const double v[]={double(id),double(a.kind),double(a.form),double(int(a.act)),a.calf ? 1. : 0.,double(a.count),a.size,own ? f.distance() : app->awayFrom(id),own ? f.speed() : 0,double(own ? f.body() : app->pose_.body),double(app->gaitOf(id))}; std::copy(std::begin(v),std::end(v),s); return s;
}
/// One of the water by its number: {kind: "sea", file, name, latin, line, film, count, size, distance; giant: plan; floater: state}. Empty: not here.
EMSCRIPTEN_KEEPALIVE const char* world_swimmer(unsigned id) { static std::string s; s=World::ofSea(id) ? app->seaOf_(id) : std::string(); return s.c_str(); }
EMSCRIPTEN_KEEPALIVE void world_cards(int body, double gm, int star, int airless, const char* json) { app->addCards(body,gm,star,airless,json); app->dirty=true; }
/// Rows of the daily feed, six numbers each: Craft::Track.
EMSCRIPTEN_KEEPALIVE void world_track(int body, const char* id, double gm, double from, double step, int oblate, int count, const double* rows) {
    Craft::Track t; t.gm=gm; t.from=from; t.step=step; t.oblate=oblate; t.rows.resize(std::size_t(count));
    for (int i=0;i<count;++i) std::copy_n(rows+i*6,6,t.rows[std::size_t(i)].begin());
    app->track(body,id,std::move(t));
    app->dirty=true;
}
EMSCRIPTEN_KEEPALIVE int world_visit(int body, const char* id, int fly) { return app->visit(body,id,fly); }
/// Id of the craft the camera is at or flies to; empty over a body.
/// The place of a disaster whose traces are shown (traces.txt); none for a name that has none.
EMSCRIPTEN_KEEPALIVE int world_trace(const char* id) { app->dirty=true; return app->traces && app->traces->choose(id) ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE void world_traffic(int planes, int trains) { if (app->traffic) { app->traffic->planes=planes; app->traffic->railways=trains; } app->dirty=true; }
/// Data of the airliner under a point of the page, or (x<0) of the one with this address; empty: none.
EMSCRIPTEN_KEEPALIVE const char* world_flight(double x, double y, unsigned icao, double most) {
    static std::string s; s.clear(); const auto* t=app->traffic; if (!t) return s.c_str();
    if (x<0) { if (const auto* f=t->find(icao)) s=t->card(*f); }
    else if (const auto h=t->hit(x,y,most); h.flight) s=t->card(*h.flight); else if (h.train) s=t->card(*h.train);
    return s.c_str();
}
/// A train by its number; empty: it runs no more.
EMSCRIPTEN_KEEPALIVE const char* world_train(unsigned number) { static std::string s; const auto* t=app->traffic; const auto* r=t ? t->train(number) : nullptr; if (r) app->traffic->trains.keep(number); s=r ? t->card(*r) : ""; return s.c_str(); }
EMSCRIPTEN_KEEPALIVE const char* world_craft() { return app->craftName().c_str(); }
/// The whirlpool next to the eye: latitude, longitude, metres of its core, of its pit, of the water over the bed there, metres a second at the rim, metres from its middle to the eye, body. Null: none.
EMSCRIPTEN_KEEPALIVE const double* world_whirl() {
    static double s[8]; const auto& w=app->whirl; if (!w.on()) return nullptr; const auto& p=w.pool.place();
    s[0]=p.lat; s[1]=p.lon; s[2]=p.core; s[3]=w.pool.pit(); s[4]=-app->whirlBed; s[5]=p.speed; s[6]=length(app->pose_.eye-w.up*w.radius); s[7]=w.body; return s;
}
/// The giant wave next to the eye: metres to the crest that comes, below zero it has passed; how many times faster than in truth the waves go in this picture, its body, metres of its water over the eye. Null: none here.
EMSCRIPTEN_KEEPALIVE const double* world_wave() {
    static double s[5]; const auto* w=app->surge; if (!w) return nullptr;
    s[0]=app->surgeAway; s[1]=w->pace(); s[2]=w->body(); s[3]=std::max(w->under(),0.); s[4]=app->surgeUp; return s;
}
/// Where to meet a giant wave: latitude, longitude, heading; so many metres before the crest that comes there, in so many seconds from now, the star behind it. Null: none here.
EMSCRIPTEN_KEEPALIVE const double* world_surge(int body, double metres, double seconds) {
    static double s[4]; auto* w=app->surge; if (!w || w->body()!=body) return nullptr;
    w->meet(seconds+12);      // on the way there and for a while after it no faster than in truth, or the wave would be gone
    const auto& b=app->space.bodies[std::size_t(body)]; const int star=app->sunOf(body); const double jd=app->jd+seconds/86400;
    const Vec to=app->space.axes(body,jd).in(normalize(app->space.from(body,star,jd))); const auto [lat,lon]=w->great((planet::longitude(to)-48)*kPi/180,jd);        // there it is as high as in the film
    double at=lon-metres/(b.radius*std::cos(lat)); for (int i=0;i<3;++i) at+=(w->before(planet::direction(lat*180/kPi,at*180/kPi),jd)-metres)/(b.radius*std::cos(lat));      // a crest is no straight line
    s[0]=lat*180/kPi; s[1]=std::remainder(at,2*kPi)*180/kPi; s[2]=90; s[3]=w->speed(); return s;
}
/// The dawn that burns (Daybreak.h) at a place of its planet, degrees: seconds of the planet's time until its foot is there, below zero: it has passed so long
/// ago; metres behind that foot; its height, m. Null: this body has no such dawn.
EMSCRIPTEN_KEEPALIVE const double* world_dawn(int body, double lat, double lon, double daySeconds) {
    static double s[3]; const auto* l=app->daybreak; if (!l || l->host()!=body) return nullptr; const Vec d=planet::direction(lat,lon), sun=app->space.axes(body,app->jd).in(app->starward(body,app->sunOf(body))); const double R=app->space.bodies[std::size_t(body)].radius;
    s[0]=l->front.wait(d,sun,R,daySeconds); s[1]=l->front.inside(d,sun,R); s[2]=l->front.tall; return s;
}
/// Rockets of a body (Spaceport.h): its pad from JSON (World::spaceports), a lift-off so many seconds from now, a camera that stays with something of it.
EMSCRIPTEN_KEEPALIVE int world_spaceport(int body, const char* json) { return app->spaceports(body,Json::parse(json)) ? 1 : 0; }
/// The ship to another star: its row of numbers (shipform::pack) as a JSON list.
EMSCRIPTEN_KEEPALIVE int world_farship(const char* json) { if (!app->spaceport) return 0; const Json all=Json::parse(json); std::vector<double> row; for (const auto& q:all.items()) row.push_back(q.toDouble()); auto h=rocket::shape::unpack(row); if (!h.can) return 0; app->spaceport->far(std::move(h)); app->dirty=true; return 1; }
/// The pictures its stuffs want (Matter.h), names with spaces between; none while there is no spaceport.
EMSCRIPTEN_KEEPALIVE const char* world_matters() { static std::string s; s.clear(); if (app->spaceport) for (const auto& q:Matter::kSheets) { if (!s.empty()) s+=' '; s+=q.name; } return s.c_str(); }
EMSCRIPTEN_KEEPALIVE void world_matter(const char* name, const std::uint8_t* form, const std::uint8_t* look) { if (app->spaceport) app->spaceport->sheet(*app->device(),name,form,look); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE int world_launch(double after) { if (!app->spaceport || !app->spaceport->can()) return 0; app->liftoff_=app->jd+after/86400; app->dirty=true; return 1; }
EMSCRIPTEN_KEEPALIVE int world_escort(int what, int which, int ground) { return app->escort(what,which,ground!=0) ? 1 : 0; }
/// body, seconds from lift-off, metres high, m/s, push 0..1, pressure round it Pa, stage, stages, its length m, tonnes at the start, metres of its orbit, seconds to it, rocketry::Reach, tonnes for one in orbit,
/// metres from the eye to it, what the camera stays with, from the ground, satellites, station, ships, latitude, longitude of the pad, is the camera on its way there, metres from the eye to the pad, air at the eye Pa, width m, way (4 wings, 5 a tube on a slope), top m, W, seconds in which something carries or pushes the rocket before it burns, flights that had come for the ship they put together, of how many.
EMSCRIPTEN_KEEPALIVE const double* world_rocket() {
    static double s[32]; auto* l=app->spaceport; if (!l) return nullptr; const auto& q=l->launch(); const auto& g=l->lift().go; const double t=l->clock(); const bool other=l->other(), here=app->pose_.body==l->body(); const auto m=other || l->helped() ? l->pose(t).now : q.at(t); const auto r=l->can() ? l->rocket(t) : Spaceport::Seen{};
    const bool fired=!other && q.can() && t>(l->helped() ? 0 : Spaceport::kIgnite) && t<l->lasts(); const double v[32]={double(l->body()),t,m.high,m.speed,fired ? t<0 ? 1 : m.push : 0,t<0 && !l->helped() ? l->spec().world.pressure : m.ambient,double(m.stage),other ? 2. : double(q.stages.size()),l->length(),other ? g.load/1000 : q.mass/1000,other ? g.orbit : q.orbit,l->lasts(),other ? 0. : double(int(q.reach)),other ? 0. : q.perTonne,here && l->can() ? length(app->pose_.eye-r.at) : -1,double(int(app->escort_.what())),app->escort_.on() && app->escort_.ground() ? 1. : 0.,double(l->reach().satellites),l->reach().station ? 1. : 0.,double(l->ships()),l->spec().lat,l->spec().lon,app->port_.on ? 1. : 0.,here ? length(app->pose_.eye-l->place(0,0,0)) : -1,here ? l->spec().world.pressure*std::exp(-std::max(app->altitude,0.)/rocket::flight::airScale(l->spec().world)) : 0,other ? l->lift().width : q.width,l->winged() ? 4. : l->helped() ? 5. : double(int(g.way)),g.top,g.power,l->lead(),double(l->come(app->jd)),double(l->flights())}; std::copy(v,v+32,s); return s;
}
/// Of ship i: the body it goes to, the one it is told from, orbits::Voyage part, share of the way, m/s, are its engines on, its radius from that body, days to the next landing or start.
EMSCRIPTEN_KEEPALIVE const double* world_ship(int i) { static double s[7]; auto* l=app->spaceport; if (!l || i<0 || i>=l->ships()) return nullptr; const auto q=l->seen(2,i,app->jd); const double v[7]={double(l->reach().targets[std::size_t(i)]),double(q.body),double(int(q.where.part)),q.where.share,q.where.speed,q.where.burns,length(q.at)}; std::copy(v,v+7,s); return s; }
/// How far the gate of the refuge stands open, 0..1 (Refuge.h); -1: this body has none.
EMSCRIPTEN_KEEPALIVE double world_refuge(int body) { const auto* l=app->refuge; return l && l->body()==body ? l->opened() : -1; }
/// The flock of the towers of earth (Spires.h): in the air, drawn in the last picture, ms of the processor for it. skip: as if it had been dark for
/// so many seconds more. Null: this body has none.
EMSCRIPTEN_KEEPALIVE const double* world_spires(int body, double skip) {
    static double s[3]; auto* l=app->spires; if (!l || l->body()!=body) return nullptr; if (skip>0) l->skip(std::min(skip,120.)); s[0]=l->out(); s[1]=l->drawn(); s[2]=l->took(); return s;
}
/// The city in the clouds of a giant (SkytownPlan.h): to one of its places; fly 0: there at once. 0 where there is none.
EMSCRIPTEN_KEEPALIVE int world_skytown(int body, int stop, int fly) { return app->moor(body,stop,fly!=0); }
/// Where one is there: 1 near it (2: on the way to it), the place the camera is led to (-1: none), 1 on foot, metres over the floor, place in the axes of the city, the share of it that is ready.
EMSCRIPTEN_KEEPALIVE const double* world_town() {
    static double s[8]; std::fill(s,s+8,0.); if (app->quay_.on) { s[0]=2; s[1]=app->quay_.stop; return s; } if (!app->inTown(app->pose_.body,9000)) return s;
    const auto e=app->skytown->in(app->pose_.eye); const double v[]={1,app->tour_.on() ? double(app->tour_.stop()) : -1.,app->feet_ && app->dive.on() ? 1. : 0.,e.z-genesis::world::skytown::floorUnder(e),e.x,e.y,e.z,app->skytown->ready()}; std::copy(std::begin(v),std::end(v),s); return s;
}
/// The caves under those towers: to a stop there, 0: out, 1: the great hall, 2: the nest. 0 where there are none.
EMSCRIPTEN_KEEPALIVE int world_grotto(int body, int which, int stop) { return app->descend(body,which,stop); }
EMSCRIPTEN_KEEPALIVE const double* world_grotting() { static double s[8]; const auto& w=app->den_; const double v[]={w.on() ? 1. : app->sink_.on ? 2. : 0.,w.on() ? double(w.stop()) : 0.,w.going() ? double(w.goal()) : -1.,w.eye().z,w.speed(),app->dayInDen().x,double(app->denAt),app->grot_ ? double(app->grot_->bytes()) : 0.}; std::copy(std::begin(v),std::end(v),s); return s; }
EMSCRIPTEN_KEEPALIVE int world_cistern(int body, int stop) { return app->seep(body,stop); }
EMSCRIPTEN_KEEPALIVE const double* world_seeping() { static double s[6]; const auto& w=app->drip_; const double v[]={w.on() ? 1. : app->seep_.on ? 2. : 0.,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.eye().z,w.speed(),app->dayInCistern().x}; std::copy(std::begin(v),std::end(v),s); return s; }
EMSCRIPTEN_KEEPALIVE int world_halls(int body, int stop) { return app->burrow(body,stop); }
EMSCRIPTEN_KEEPALIVE const double* world_beneath() { static double s[5]; const auto& w=app->halls_; const double v[]={w.on() ? 1. : app->under_.on ? 2. : 0.,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.eye().y,w.speed()}; std::copy(std::begin(v),std::end(v),s); return s; }
EMSCRIPTEN_KEEPALIVE int world_caves(int body, int stop) { return app->delve(body,stop); }
/// [there (2: on the way), stop passed, goal or -1, metres over the ground (below zero under it), m/s, in the air, in the picture, ms of the processor for the flock]
EMSCRIPTEN_KEEPALIVE const double* world_hollow() { static double s[8]; std::fill(s,s+8,0.); if (!app->inCave()) { s[0]=app->dig_.on ? 2 : 0; return s; } const auto& w=*app->cave_; const double v[]={1,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.eye().z,w.speed(),double(app->caves->colony().flying()),double(app->caves->drawn()),app->caves->took()}; std::copy(std::begin(v),std::end(v),s); return s; }
/// Where to look at the sandworm from: latitude, longitude, heading; it comes out of the sand in so many seconds. Null: none here.
EMSCRIPTEN_KEEPALIVE const double* world_sandworm(int body, double seconds) {
    static double s[3]; auto* w=app->sandworm; genesis::world::SandWormLayer::Meet m; if (!w || w->body()!=body || !w->meet(seconds,m)) return nullptr;
    s[0]=m.lat; s[1]=m.lon; s[2]=m.heading; app->dirty=true; return s;
}
/// Where to look at the ridger from: latitude, longitude, heading; it comes out of the sand in so many seconds. Null: none here.
EMSCRIPTEN_KEEPALIVE const double* world_ridger(int body, double seconds) {
    static double s[3]; auto* w=app->ridger; genesis::world::RidgerLayer::Meet m; if (!w || w->body()!=body || !w->meet(seconds,m)) return nullptr;
    s[0]=m.lat; s[1]=m.lon; s[2]=m.heading; app->dirty=true; return s;
}
/// The nearest moment from now on with the Sun well above this place; the best one of the local day where it never is.
EMSCRIPTEN_KEEPALIVE double world_daylight(int body, double lat, double lon) {
    const auto& s=app->space; const auto& b=s.bodies[std::size_t(body)]; const double jd=app->jd;
    int home=body; while (s.bodies[std::size_t(home)].parent>=0 && !genesis::world::Space::shines(s.bodies[std::size_t(s.bodies[std::size_t(home)].parent)])) home=s.bodies[std::size_t(home)].parent;
    const int star=s.starOf(body);
    if (star<0 || body==star) return jd;
    const double year=s.bodies[std::size_t(home)].n*180/kPi, rate=std::fabs(b.pole[3]-year), day=rate>1e-4 ? std::min(360/rate,4000.) : 0;
    const Vec up=planet::direction(lat,lon); double best=jd, top=-2;
    for (int i=0;i<=144;++i) {
        const double t=jd+day*i/144; const double high=dot(up,s.axes(body,t).in(normalize(s.from(body,star,t))));
        if (high>.5) return t;
        if (high>top+1e-4) { top=high; best=t; }
    }
    return best;
}
/// The nearest moment from now on at which the station (what 2) or a ship (3) of the people is well in the light and not behind its planet.
EMSCRIPTEN_KEEPALIVE double world_sunlit(int what, int which) {
    const auto* l=app->spaceport; const auto& s=app->space; if (!l || what<2 || what>8) return app->jd;
    for (int i=0;i<720;++i) { const double t=app->jd+i/720.; const auto q=l->seen(what==4 ? 0 : what==5 ? 3 : what==6 ? 4 : what==7 ? 5 : what==8 ? 6 : what-1,which,t); if (q.body<0) return app->jd; const int star=s.starOf(q.body); if (star<0) return app->jd; if (dot(normalize(q.at),s.axes(q.body,t).in(normalize(s.from(q.body,star,t))))>.45) return t; }
    return app->jd;
}
/// Puts the star over a place of the body the camera is at, on 0: back to the true moment. The searchlight: 0..1, shares of the picture.
EMSCRIPTEN_KEEPALIVE void world_sun(int on, double lat, double lon) { app->sunOver(on ? app->home_ : -1,on ? planet::direction(lat,lon) : Vec{}); }
/// The same for any body, before the camera is there; and the place under its star now: a direction from its middle, unit.
EMSCRIPTEN_KEEPALIVE void world_sun_of(int body, double lat, double lon) { app->sunOver(body,planet::direction(lat,lon)); }
/// All suns of a body: how many, then of each its number, the way to it in the axes of the body, its light against that of the first, the share an eclipse leaves of it here.
EMSCRIPTEN_KEEPALIVE const double* world_suns(int body) {
    static double s[1+6*(1+Suns::kMost)]; const auto& space=app->space; const int first=app->sunOf(body); const Axes ax=space.axes(body,app->jd); int n=0;
    const Vec eye=body==app->home_ ? ax.out(app->eyeOver)*space.bodies[std::size_t(body)].radius : Vec{};
    const auto row=[&](int k, Vec way, double gives) { const Vec v=ax.in(way); double* p=s+1+6*n++; p[0]=k; p[1]=v.x; p[2]=v.y; p[3]=v.z; p[4]=gives; p[5]=app->eclipsed(body,k,eye).open; };
    row(first,app->starward(body,first),1); const double own=World::shinesAs(space.bodies[std::size_t(first)],length(space.from(body,first,app->jd)));
    for (int k=0;k<int(space.bodies.size()) && n<=Suns::kMost;++k) if (space.bodies[std::size_t(k)].more && space.root(k)==space.root(body)) row(k,app->starwardOther(body,k,first),World::shinesAs(space.bodies[std::size_t(k)],length(space.from(body,k,app->jd)))/own);
    s[0]=n; return s;
}
EMSCRIPTEN_KEEPALIVE const double* world_facing(int body, int other) { static double s[2]; const Vec d=normalize(app->space.axes(body,app->jd).in(app->space.from(body,other,app->jd))); s[0]=std::asin(clampd(d.y,-1,1))*180/kPi; s[1]=planet::longitude(d); return s; }
/// The share of the star's disc that its planet, its neighbours and its moons would leave free at a place of a body, were the star over another place of it (degrees).
EMSCRIPTEN_KEEPALIVE double world_free(int body, double sunLat, double sunLon, double lat, double lon) {
    const auto& space=app->space; const Axes ax=space.axes(body,app->jd); const Vec to=ax.out(planet::direction(sunLat,sunLon)), eye=ax.out(planet::direction(lat,lon))*space.bodies[std::size_t(body)].radius;
    return eclipse::cover(space,body,app->sunOf(body),eye,app->jd,[](int k, double r) { return app->ringOpen(k,{r,0,0}); },&to).open();
}
EMSCRIPTEN_KEEPALIVE const double* world_sunward(int body) { static double s[3]; const Vec v=app->space.axes(body,app->jd).in(app->starward(body,app->sunOf(body))); s[0]=v.x; s[1]=v.y; s[2]=v.z; return s; }
/// The time of the year: the Earth's file out of zlib; a longitude of the star, degrees, for the body at hand, below 0 the true one; what it is there:
/// 1 there are seasons, the longitude now, 1 it is the true one, tilt of the axis, days in a year, then snow, wither, bare, amber under the eye.
/// The eyes hold a far body while a long lens draws it near: height of the picture in radians; body -1 lets it go.
EMSCRIPTEN_KEEPALIVE void world_tele(int body, double fov, double seconds) { app->tele_.hold(body,fov,seconds); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE int world_years(const std::uint8_t* p, int size) { app->dirty=true; return app->years.open(p,std::size_t(size)); }
EMSCRIPTEN_KEEPALIVE void world_season(double ls) { if (app->home_>=0) app->season(app->home_,ls); }
EMSCRIPTEN_KEEPALIVE const double* world_year() {
    static double s[9]; std::fill(s,s+9,0.); Years::Orbit o; const int i=app->home_; if (i<0 || app->yearOf(i,o).kind==planet::YearOf::None) return s;
    s[0]=1; s[1]=app->seasonOf(i,o); s[2]=app->chosenOf!=i; s[3]=o.tilt; s[4]=o.days; const auto& q=app->underEye; s[5]=q.x; s[6]=q.y; s[7]=q.z; s[8]=q.w; return s;
}
/// What the page read back of the clouds (Clouds::veil): amount and top over the eye, how hard it rains anywhere near.
EMSCRIPTEN_KEEPALIVE void world_above(double amount, double top, double about) { if (app->rain) app->rain->above(amount,top,about); }
/// The weather somebody wants here, planet::Wish; 0: back to the true one.
EMSCRIPTEN_KEEPALIVE void world_wish(int kind) { app->wish(kind); }
/// Torn low clouds in the valleys, 0..1 whatever the weather; below 0: as the weather has it.
EMSCRIPTEN_KEEPALIVE void world_macro_lens(double k) { app->macroLens_.ask(k); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_fair(int body, double lat, double lon, double metres) { app->fair(body,planet::direction(lat,lon),metres); }
EMSCRIPTEN_KEEPALIVE void world_mist(double k) { app->misty=k<0 ? -1 : std::min(k,1.); app->dirty=true; }
/// For checks: so many seconds of the weather pass at once.
EMSCRIPTEN_KEEPALIVE void world_later(double seconds) { app->skip=std::clamp(seconds,0.,600.); app->dirty=true; }
/// Of the place under the eye: planet::Clime::Kind, planet::Wish, how hard something falls 0..1, mm/h, share of snow, thunder, fog, dust, wind m/s, wet and white
/// ground, C, metres to the last lightning and seconds since it (-1: none), how many times the usual dust of Mars, speed of the drops m/s, cover 0..1, metres to a tornado (-1: none),
/// planet::Showers::Of, metres over the mean level of the layer it falls from and of the place where it is gone (0: it reaches the ground), is it frozen,
/// is the temperature that of the place by the model's own climate (planet/Bands.h).
EMSCRIPTEN_KEEPALIVE const double* world_weather() {
    static double s[23]; std::fill(s,s+23,0.); if (!app->rain || app->home_<0) return s; const auto& r=*app->rain; const auto& w=r.now; if (r.host()!=app->home_) return s;
    const double v[17]={double(app->climeOf(app->home_).kind),double(r.wish),w.fall,w.mmh,w.snow,w.storm,w.fog,w.dust,w.wind,r.soaked.wet,r.soaked.white,app->groundC,r.strikeAway(),r.strikeAge(),r.haze,w.speed,w.cover}; std::copy(v,v+17,s); s[17]=r.twisterAway(); s[22]=app->local(app->home_); if (const auto& q=r.clime.showers; q.any()) { s[18]=double(q.of); s[19]=q.baseM; s[20]=q.endM; s[21]=q.frozen; } return s;
}
EMSCRIPTEN_KEEPALIVE void world_lamp(double power, double x, double y) { app->searchlight(power,x,y); }
/// For checks: what the light of craft costs.
EMSCRIPTEN_KEEPALIVE void world_bounce(double ms, int corners) { app->tracing=ms; app->corners=corners!=0; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_wheel(double f, double x, double y) { app->tele_.free(); app->wheel(f,false,x,y); }
EMSCRIPTEN_KEEPALIVE void world_zoom(double f, double x, double y) { app->tele_.free(); app->wheel(std::log(f),true,x,y); }
EMSCRIPTEN_KEEPALIVE void world_pan(double x, double y, double height) { app->tele_.free(); if (app->way.on()) app->way.look(-x,y); else if (app->deck_.on()) app->deck_.look(-x,y); else if (app->crew_.on()) app->crew_.look(-x,y); else if (app->ice_.on()) app->ice_.look(-x,y); else if (app->tide_.on()) app->tide_.look(-x,y); else if (app->halls_.on()) app->halls_.look(-x,y); else if (app->drip_.on()) app->drip_.look(-x,y); else if (app->den_.on()) app->den_.turn(-x,y); else if (app->inCave()) app->cave_->look(-x,y); else if (app->escort_.on()) app->escort_.turn(x,y); else if (app->fall.on()) app->fall.look(-x,-y); else if (app->follow.on()) app->follow.look(x,y); else if (app->swim_.on()) app->swim_.look(x,y); else if (app->raft.on()) app->raft.look(x,y); else if (app->dive.on()) app->dive.look(x,y); else if (app->foot.on()) app->foot.look(x,y); else if (app->aloft()) app->course.turn(-x*.64,-y*.64); else app->course.pan(x,y,height); app->dirty=true; }
/// Sticks: shares of a full stroke and seconds. Under water the same two hands swim and look.
EMSCRIPTEN_KEEPALIVE void world_drive(double x, double y, double dt) { app->tele_.free(); if (app->swim_.on()) { if (x==0 && y==0) return; app->unswim(); } if (app->follow.on()) { if (x==0 && y==0) return; app->hold(); } if (app->way.on()) app->way.stroke(y,x,0,false); else if (app->deck_.on()) app->deck_.stroke(y,x,0,false); else if (app->crew_.on()) app->crew_.stroke(y,x,0,false); else if (app->ice_.on()) app->ice_.stroke(y,x,0,false); else if (app->tide_.on()) app->tide_.stroke(y,x,0,false); else if (app->halls_.on()) app->halls_.stroke(y,x,0,false); else if (app->drip_.on()) app->drip_.stroke(y,x,0,false); else if (app->den_.on()) app->den_.stroke(y,x,0,false); else if (app->inCave()) app->cave_->stroke(y,x,0,false); else if (app->escort_.on()) app->escort_.wheel(-y*dt*1.5); else if (app->fall.on()) app->fall.push(y); else if (app->raft.on() || (y>0 && app->board(app->gazeAt(0,0)))) app->raft.stroke(y,x,0,false); else if (app->foot.on()) app->step(y,x,y>.9); else if (app->stroke(y,x,false)) return; else if (app->aloft()) app->course.cruise(y*dt,x*dt); else app->course.drive(x,y,dt); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_gaze(double x, double y, double dt) { app->tele_.free(); if (app->way.on()) app->way.look(x*420*dt,y*330*dt); else if (app->deck_.on()) app->deck_.look(x*420*dt,y*330*dt); else if (app->crew_.on()) app->crew_.look(x*420*dt,y*330*dt); else if (app->ice_.on()) app->ice_.look(x*420*dt,y*330*dt); else if (app->tide_.on()) app->tide_.look(x*420*dt,y*330*dt); else if (app->halls_.on()) app->halls_.look(x*420*dt,y*330*dt); else if (app->drip_.on()) app->drip_.look(x*420*dt,y*330*dt); else if (app->den_.on()) app->den_.look(x*420*dt,y*330*dt); else if (app->inCave()) app->cave_->look(x*420*dt,y*330*dt); else if (app->escort_.on()) app->escort_.turn(-x*420*dt,y*330*dt); else if (app->fall.on()) app->fall.look(x*420*dt,y*330*dt); else if (app->follow.on()) app->follow.look(-x*420*dt,y*330*dt); else if (app->swim_.on()) app->swim_.look(-x*420*dt,y*330*dt); else if (app->raft.on()) app->raft.look(-x*420*dt,y*330*dt); else if (app->dive.on()) app->dive.look(-x*420*dt,y*330*dt); else if (app->foot.on()) app->foot.look(-x*420*dt,y*330*dt); else if (app->aloft()) app->course.turn(x*260*dt,-y*180*dt); else app->course.gaze(x,y,dt); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_turn(double x, double y) { app->tele_.free(); if (app->way.on()) app->way.look(-x,y); else if (app->deck_.on()) app->deck_.look(-x,y); else if (app->crew_.on()) app->crew_.look(-x,y); else if (app->ice_.on()) app->ice_.look(-x,y); else if (app->tide_.on()) app->tide_.look(-x,y); else if (app->halls_.on()) app->halls_.look(-x,y); else if (app->drip_.on()) app->drip_.look(-x,y); else if (app->den_.on()) app->den_.look(-x,y); else if (app->inCave()) app->cave_->look(-x,y); else if (app->escort_.on()) app->escort_.turn(x,y); else if (app->fall.on()) app->fall.look(-x,-y); else if (app->follow.on()) app->follow.look(x,y); else if (app->swim_.on()) app->swim_.look(x,y); else if (app->raft.on()) app->raft.look(x,y); else if (app->dive.on()) app->dive.look(x,y); else if (app->foot.on()) app->foot.look(x,y); else app->course.turn(app->worlds,x,y); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_rise() {
    app->quit();
    app->later.on=false; app->dirty=true; if (app->fall.on()) { app->fall.leave(); app->course.start(app->worlds,app->fall.body()); }
    if (app->surface()) { app->after_={1,0,{}}; return; }       // up through the water first
    app->hold(); app->course.rise();
}
/// Held keys: ahead, aside, up, -1..1, and the seconds since the last call; zeros when they are let go. False: nothing here goes by keys.
EMSCRIPTEN_KEEPALIVE int world_keys(double ahead, double aside, double up, int fast, double dt) { return app->keys(ahead,aside,up,fast!=0,dt); }
/// The captured mouse: pixels to the right and down turn the head the same way.
EMSCRIPTEN_KEEPALIVE void world_look(double x, double y) { app->tele_.free(); app->dirty=true; if (app->way.on()) app->way.look(x*.75,-y*.75); else if (app->deck_.on()) app->deck_.look(x*.75,-y*.75); else if (app->crew_.on()) app->crew_.look(x*.75,-y*.75); else if (app->ice_.on()) app->ice_.look(x*.75,-y*.75); else if (app->tide_.on()) app->tide_.look(x*.75,-y*.75); else if (app->halls_.on()) app->halls_.look(x*.75,-y*.75); else if (app->drip_.on()) app->drip_.look(x*.75,-y*.75); else if (app->den_.on()) app->den_.look(x*.75,-y*.75); else if (app->inCave()) app->cave_->look(x*.75,-y*.75); else if (app->escort_.on()) app->escort_.turn(-x*.75,-y*.75); else if (app->fall.on()) app->fall.look(x,-y); else if (app->follow.on()) app->follow.look(-x*.75,-y*.75); else if (app->swim_.on()) app->swim_.look(-x*.75,-y*.75); else if (app->raft.on()) app->raft.look(-x*.75,-y*.75); else if (app->dive.on()) app->dive.look(-x*.75,-y*.75); else if (app->foot.on()) app->foot.look(-x*.75,-y*.75); }
/// From under water to the surface, straight up; false over it. Down under the camera to a depth.
EMSCRIPTEN_KEEPALIVE int world_surface_up() { app->after_={}; return app->surface(); }
EMSCRIPTEN_KEEPALIVE int world_descend(double depth) { return app->descend(depth); }
/// What the hand rules now: 0 the body from orbit, 1 on the way, 2 beside a craft, 3 in the air of a giant, 4 free flight, 5 under water, 6 on foot, 7 in a black hole, 8 over the ground, low enough for the keys to fly.
EMSCRIPTEN_KEEPALIVE int world_mode() { return app->mode(); }
/// Over the rings: on, metres to the nearest block or to the crowd of them, metres from the axis of the planet, metres over their plane, share of light that passes straight through here, seconds of the rings in one here.
EMSCRIPTEN_KEEPALIVE const double* world_ring() {
    static double s[6]; const auto& r=app->raft; s[0]=r.on(); if (!r.on()) return s;
    const auto p=r.eye(); s[1]=r.room(app->bandOf(r.body())); s[2]=std::hypot(p.x,p.z); s[3]=p.y; s[4]=app->ringOpen(r.body(),p); s[5]=app->flowing; return s;
}
/// For links (examples/site/address.js): what is told, 0 nothing, 1 round a craft, 2 over the rings, and its five numbers (App::placing).
EMSCRIPTEN_KEEPALIVE const double* world_placing() { static double s[6]; s[0]=app->placing(s+1); return s; }
EMSCRIPTEN_KEEPALIVE int world_place(int kind, double a, double b, double c, double d, double e) { const double q[5]{a,b,c,d,e}; return app->place(kind,q); }
/// Seconds of the rings in a second here, 0..3600; 1: true time.
EMSCRIPTEN_KEEPALIVE void world_flow(double rate) { app->flow=std::isfinite(rate) ? clampd(rate,0,3600) : 1; app->dirty=true; }
/// Into a black hole from where the camera stands. what: 0 let go, 1 hang on the engine, 2 the head goes by itself again. 0: not possible here.
/// Inside an icy moon: to a stop there, 0: out, 1: the water in the crack, 2: the lower side of the ice, 3: the bed. 0 where there is no way in.
EMSCRIPTEN_KEEPALIVE int world_inside(int body, int stop) { return app->inward(body,stop); }
EMSCRIPTEN_KEEPALIVE void world_inside_clear(double k) { if (app->deep) app->deep->clear(k); app->dirty=true; }
/// Inside the Death Star: to a stop there, 0: out, 1: the hangar, 2: the corridor, 3: the shaft, 4: the reactor. 0 where there are no such rooms.
EMSCRIPTEN_KEEPALIVE int world_deck(int body, int stop) { return app->aboard(body,stop); }
/// [there (2: on the way to the opening), stop passed, goal or -1, metres from the opening, m/s, metres to the middle of the station]
/// Inside the Death Star: how many places are in sight to go to, then for each its stop, 1 behind the lift, x and y in shares of the page, metres.
EMSCRIPTEN_KEEPALIVE const float* world_deck_signs() {
    static std::vector<float> o; o.assign(1,0); const auto& way=app->deck_; const bool crew=app->crew_.on(); if (!crew && !app->rooms) return o.data(); const auto t=crew ? app->crew_.axes() : way.axes(); const auto& c=app->camera; const double k=std::tan(c.fovY*.5), wide=double(app->device()->framebufferWidth())/app->device()->framebufferHeight();
    struct Mark { int stop; Vec to; bool lift; }; std::vector<Mark> marks; if (crew) for (const auto& s:app->crew_.signs()) marks.push_back({World::pageStop(s.stop),s.at-app->crew_.eye(),s.stop==ship::Crew::kLift}); else for (const auto& s:way.signs()) marks.push_back({int(s.stop),s.at-way.eye(),s.lift});
    for (const auto& s:marks) { const Vec d=s.to; const double z=-dot(d,t.back); if (z<=.1) continue; const float x=float(.5+.5*(dot(d,t.right)/(z*k*wide)+c.lensShift.x)), y=float(.5-.5*(dot(d,t.up)/(z*k)+c.lensShift.y)); if (x<0 || x>1 || y<0 || y>1) continue; ++o[0]; o.insert(o.end(),{float(s.stop),s.lift ? 1.f : 0.f,x,y,float(length(d))}); }
    return o.data();
}
/// Seconds one has been waiting for a room of the station or the warship that the browser still builds; 0: none.
EMSCRIPTEN_KEEPALIVE double world_room_late() { return app->dock_.on || app->pier_.on || app->deck_.on() ? app->late_ : 0; }
EMSCRIPTEN_KEEPALIVE const double* world_aboard() { static double s[6]; if (const auto& c=app->crew_; c.on() || app->pier_.on) { const double v[]={c.on() ? 1. : 2.,double(World::pageStop(c.stop())),double(World::pageStop(c.goal())),std::max(length(c.eye()-ship::Crew::mouth()),.1),c.speed(),-1}; std::copy(std::begin(v),std::end(v),s); return s; } const auto& w=app->deck_; const double v[]={w.on() ? 1. : app->dock_.on ? 2. : 0.,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.depth(),w.speed(),w.level()==deck::kCore ? w.middle()-w.eye().x : -1}; std::copy(std::begin(v),std::end(v),s); return s; }
/// The lift of the Death Star (Lift.h): [one is inside or in its doorway (2: in the cabin), buttons, the button of this level, the one that is lit or -1, the one held down or -1, how far the door is open, speed 0..1, seconds of the ride, the button passed].
EMSCRIPTEN_KEEPALIVE const double* world_cabin() {
    static double s[9]; if (const auto& c=app->crew_; c.on()) { const auto& t=c.trip(); const double v[]={c.aboard() ? 2. : c.beside() ? 1. : 0.,double(ship::kLevelCount),double(c.level()),t.on() ? double(t.to()) : -1.,double(t.held()),double(c.door()),t.speed(),t.seconds(),t.where()}; std::copy(std::begin(v),std::end(v),s); return s; }
    const auto& w=app->deck_; const auto& t=w.trip(); const bool there=w.on() && deck::kDoors[w.level()]>=0; const double v[]={!there ? 0. : w.aboard() ? 2. : w.inCabin(w.eye()).x<3.4 && w.inCabin(w.eye()).x>-2 ? 1. : 0.,double(deck::kButtonCount),double(deck::buttonOf(w.level())),t.on() ? double(t.to()) : -1.,double(t.held()),w.door(),t.speed(),t.seconds(),t.where()};
    std::copy(std::begin(v),std::end(v),s); return s;
}
/// The stop that names a button, from the top of the board; -1 past the last.
EMSCRIPTEN_KEEPALIVE int world_cabin_stop(int button) { if (app->crew_.on()) return button>=0 && button<ship::kLevelCount ? World::pageStop(ship::Crew::kRoom+ship::kLevels[button].corridor) : -1; return button>=0 && button<deck::kButtonCount ? int(deck::kButtons[button].stop) : -1; }
/// The button under a point of the page, shares of it; x below zero: where the camera looks. -1: none.
EMSCRIPTEN_KEEPALIVE int world_cabin_at(double x, double y) {
    const bool crew=app->crew_.on(); const auto& w=app->deck_; if (!crew && !w.on()) return -1; const auto t=crew ? app->crew_.axes() : w.axes(); const auto& c=app->camera; const double k=std::tan(c.fovY*.5), wide=double(app->device()->framebufferWidth())/app->device()->framebufferHeight();
    const Vec d=x<0 ? t.back*-1 : t.right*((2*x-1-c.lensShift.x)*k*wide)+t.up*((1-2*y-c.lensShift.y)*k)-t.back; return crew ? app->crew_.buttonAt(d) : w.buttonAt(d);
}
EMSCRIPTEN_KEEPALIVE void world_cabin_hover(int button) { if (app->crew_.on()) { if (app->crew_.hovered()!=button) { app->crew_.hover(button); app->dirty=true; } return; } if (app->deck_.hovered()!=button) { app->deck_.hover(button); app->dirty=true; } }
EMSCRIPTEN_KEEPALIVE int world_cabin_press(int button) { app->dirty=true; if (app->crew_.on()) return app->crew_.press(button); return app->deck_.press(button); }
/// The names on the board, one byte a pixel, deck::lift::kWide x kHigh*kWords. They outlive the rooms.
EMSCRIPTEN_KEEPALIVE int world_cabin_names(const std::uint8_t* names, int n) { if (n==deck::lift::kWide*deck::lift::kHigh*ShipLayer::kWords) { app->shipNames_.assign(names,names+n); if (app->cabins) app->cabins->write(app->shipNames_); app->dirty=true; return 1; } if (n!=deck::lift::kWide*deck::lift::kHigh*deck::lift::kWords) return 0; app->liftNames_.assign(names,names+n); if (app->rooms) app->rooms->write(app->liftNames_); app->dirty=true; return 1; }
/// The living ocean of Orthea: to a stop there, 0: out, 1: the station, 2: the eddy, 3: the crown, 4: the loops, 5: the columns; light: -1 as it is, 0: night, 1: day of the first sun, 2: of the other. 0 where there is none.
EMSCRIPTEN_KEEPALIVE int world_tide(int body, int stop, int light) { return app->wade(body,stop,light); }
/// [there (2: on the way), stop passed, goal or -1, metres over the ocean, m/s, how far the columns have risen]
EMSCRIPTEN_KEEPALIVE const double* world_tiding() { static double s[6]; const auto& w=app->tide_; const double v[]={w.on() ? 1. : app->ebb_.on ? 2. : 0.,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.eye().y,w.speed(),w.grown()}; std::copy(std::begin(v),std::end(v),s); return s; }
/// Inside the machine of the small folk (CrawlerPlan.h): to a stop there, the last one is out over the ramp. 0 where there is no such machine.
EMSCRIPTEN_KEEPALIVE int world_crawler(int body, int stop) { return app->crawl(body,stop); }
/// [there (1: in a room or on the ride, 2: on the way to the ramp), stop passed, goal or -1, metres to the hinge of the ramp, m/s, room or -1, floor over the ground]
EMSCRIPTEN_KEEPALIVE const double* world_crawls() {
    static double s[7]; std::fill(s,s+7,0.); s[5]=-1; if (!app->settlement || app->pose_.body<0) return s; const auto p=app->settlement->inCrawler(app->pose_.eye); const bool in=app->withinRooms(); double z=0; if (!hamlet::rooms::floor(p,z)) z=0;
    const auto& t=app->crawl_; const double v[]={in || t.on() ? 1. : app->climb_.on ? 2. : 0.,double(in || t.on() ? hamlet::rooms::kNodes[std::size_t(hamlet::rooms::Tour::nearest(p))].stop : -1),t.on() ? double(t.goal()) : -1.,std::sqrt(hamlet::rooms::far2(p,{hamlet::rooms::kDoorFoot,0,hamlet::rooms::kDoorZ}))+.01,t.speed(),double(in ? hamlet::rooms::roomAt(p) : -1),z}; std::copy(std::begin(v),std::end(v),s); return s;
}
/// How many of its places one can go to from here, then for each its stop, x and y in shares of the page, metres.
EMSCRIPTEN_KEEPALIVE const float* world_crawler_signs() {
    static std::vector<float> o; o.assign(1,0); if (!app->withinRooms() || app->crawl_.on()) return o.data(); const auto p=app->settlement->inCrawler(app->pose_.eye); const auto& c=app->camera; const double k=std::tan(c.fovY*.5), wide=double(app->device()->framebufferWidth())/app->device()->framebufferHeight();
    for (const auto& s:hamlet::rooms::signs(p)) { const Vec d=app->settlement->ofCrawler(s.at)-app->pose_.eye; const double z=-dot(d,app->pose_.look.z); if (z<=.1) continue; const float x=float(.5+.5*(dot(d,app->pose_.look.x)/(z*k*wide)+c.lensShift.x)), y=float(.5-.5*(dot(d,app->pose_.look.y)/(z*k)+c.lensShift.y)); if (x<0 || x>1 || y<0 || y>1) continue; ++o[0]; o.insert(o.end(),{float(s.stop),x,y,float(length(d))}); }
    return o.data();
}
/// The glacier of Mann: to a stop there, 0: out, 1: over it, 2: under the frozen clouds, 3: the great hole, 4: the hollow, 5: over the brine, 6: in it. 0 where there is none.
EMSCRIPTEN_KEEPALIVE int world_glacier(int body, int stop) { return app->descend(body,stop); }
/// [there (2: on the way), stop passed, goal or -1, metres over the ice (below zero under it), metres to the brine, m/s]
EMSCRIPTEN_KEEPALIVE const double* world_descent() { static double s[6]; const auto& w=app->ice_; const double v[]={w.on() ? 1. : app->down_.on ? 2. : 0.,double(w.stop()),w.going() ? double(w.goal()) : -1.,w.eye().y,w.eye().y-rime::Way::kTable,w.speed()}; std::copy(std::begin(v),std::end(v),s); return s; }
/// [there (2: on the way to the mouth), depth, water over the eye, Pa, C, under water, stop passed, goal or -1, metres down to the bed, m/s upwards, ice, ocean, core, level of the water, an open crack is known]
EMSCRIPTEN_KEEPALIVE const double* world_within() {
    static double s[15]; std::fill(std::begin(s),std::end(s),0.); const auto& w=app->way; if (!w.on()) { s[0]=app->entry.on ? 2 : 0; return s; }
    const auto r=w.reading(); const auto& m=w.at(); const double v[]={1,r.depth,r.water,r.pressure,r.temperature,double(r.wet),double(r.stop),w.going() ? double(w.goal()) : -1.,r.bed,w.climb(),m.ice,m.ocean,m.core,m.table(),double(m.open)}; std::copy(std::begin(v),std::end(v),s); return s;
}
EMSCRIPTEN_KEEPALIVE int world_fall(int body, int what) {
    auto& f=app->fall; app->dirty=true;
    if (what==3 || what==4) { f.known(what==4); return 1; }
    if (!f.on()) {
        if ((what>1 && what!=5) || app->dive.on() || app->course.flying() || app->course.body()!=body) return 0;
        const auto& v=app->course.view(); if (v.body!=body) return 0; const double R=app->space.bodies[std::size_t(body)].radius; if (app->holes.spec(body)) f.spin(app->holes.spin(body),dot(course::unit(v.eye),app->space.axes(body,app->jd).y)); if (what==0) f.tour(body,R,v.eye,v.axes,v.lens); else f.start(body,R,v.eye,v.axes,v.lens,what==1); return 1;
    }
    if (what==0 || what==5) f.release(); else if (what==1) return f.hang(); else f.gaze();
    return 1;
}
/// Fall.h in numbers, the first one: 0 not falling, 1 falling, 2 hanging, 3 braking.
EMSCRIPTEN_KEEPALIVE const double* world_falling() {
    static double s[25]; const auto& f=app->fall; s[0]=!f.on() ? 0 : f.hanging() ? 2 : f.braking() ? 3 : 1; if (!f.on()) return s;
    s[1]=f.r(); s[2]=f.v(); s[3]=f.own(); s[4]=f.far(); s[5]=f.rate(); s[6]=f.tempo(); s[7]=f.felt(); s[8]=f.tide(); s[9]=f.left(); s[10]=f.dark(); s[11]=f.person(); s[12]=f.craft(); s[13]=f.metres(); s[14]=f.earth(); s[15]=f.pace(); s[16]=f.sinking(); s[17]=f.zoom(); s[18]=f.running(); s[19]=f.height(); s[20]=f.wait(); s[21]=f.touring(); s[22]=f.spin(); s[23]=f.rim(); s[24]=f.drag();
    return s;
}
/// On foot over any solid ground: a step (false: nobody can walk here), a jump, back to the camera.
EMSCRIPTEN_KEEPALIVE int world_step(double ahead, double aside, int fast) { return app->step(ahead,aside,fast); }
EMSCRIPTEN_KEEPALIVE void world_jump() { app->foot.jump(); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_stand() { app->stand(); }
EMSCRIPTEN_KEEPALIVE int world_afoot() { return app->foot.on(); }
EMSCRIPTEN_KEEPALIVE void world_gravity(int body, double g) { app->pull(body,g); }
/// One more picture, though nothing has moved.
EMSCRIPTEN_KEEPALIVE void world_touch() { app->dirty=true; }
/// The date the scene shows now; how fast it runs, days a second; how far the camera has stayed behind the ground meanwhile, degrees of longitude.
EMSCRIPTEN_KEEPALIVE double world_date() { return app->jd-app->lent_; }
EMSCRIPTEN_KEEPALIVE void world_rush(double days) { app->rush_=days; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE double world_carried() { return app->carried_; }
/// Days of the shortest and of the longest way round this body; zeros: nothing goes round it.
EMSCRIPTEN_KEEPALIVE const double* world_rounds(int body) {
    static double s[2]; s[0]=s[1]=0;
    for (const auto& b:app->space.bodies) if (b.parent==body && !b.gone && !b.stands && b.a>0 && b.e<1 && b.n!=0) { const double d=2*genesis::world::kPi/std::fabs(b.n); s[0]=s[0]>0 ? std::min(s[0],d) : d; s[1]=std::max(s[1],d); }
    return s;
}
EMSCRIPTEN_KEEPALIVE void world_time(double jd) { app->jd=jd; app->lent_=0; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_layout(double x, double y, double radius) { app->course.layout(x,y,radius); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_sheet_in(int body, int face, int level, int x, int y, const void* s) { app->sheet(body,face,level,x,y,static_cast<const Sheet*>(s)); }
/// That tile was made without its measured heights: it stands until it comes anew.
EMSCRIPTEN_KEEPALIVE void world_sheet_draft(int body, int face, int level, int x, int y) { app->draft({body,face,level,x,y}); }
/// Whether a sheet knows too little: how many heavy prints its worker had pressed when it made it.
EMSCRIPTEN_KEEPALIVE int world_sheet_old(int body, int face, int level, int x, int y, double prints) { return app->old({body,face,level,x,y},std::uint32_t(prints)); }
EMSCRIPTEN_KEEPALIVE void world_sheet_poor(int body, int face, int level, int x, int y) { app->poor({body,face,level,x,y}); }
EMSCRIPTEN_KEEPALIVE void world_give(const char* layer, int body, int face, int level, int x, int y, const std::uint8_t* p, int size) { app->give(layer,body,{face,level,x,y},p,std::size_t(size)); }
/// layer: "" for all of them, with the whole body.
EMSCRIPTEN_KEEPALIVE void world_again(const char* layer, int body, int face, int level, int x, int y) { const planet::Tile t{face,level,x,y}; if (*layer) app->again(body,layer,&t); else app->again(body); }
EMSCRIPTEN_KEEPALIVE const char* world_wood(int body) { static std::string s; s=app->wood(body); return s.c_str(); }
EMSCRIPTEN_KEEPALIVE void world_wood_picture(const char* name, int w, int h, const std::uint8_t* p, int repeat) { app->bark(name,w,h,p,repeat); }
/// text: {name, leaves, relief, bark}; the pictures come first
EMSCRIPTEN_KEEPALIVE void world_wood_model(const char* text, const std::uint8_t* p, int size) { app->tree(text,p,size); }
/// The file of a tree once more, for the leaves and the bark in front of the eye; then world_wood_more(NAME*).
EMSCRIPTEN_KEEPALIVE int world_wood_crown(const char* name, const std::uint8_t* p, int size) { return app->crown(name,p,size); }
EMSCRIPTEN_KEEPALIVE int world_wood_more(const char* name) { return app->treeMore(name); }
EMSCRIPTEN_KEEPALIVE int world_packs() { return app->packs(); }
/// How the card wants its pictures packed (Bc7.h): 1 BC7, 2 ETC2, 0 not at all. Then a picture packed by a worker (world_press of Worker.cpp), right before the call that
/// gives the picture itself; no bytes: forget it. A photo that was packed whole is given by world_photo() without pixels.
EMSCRIPTEN_KEEPALIVE int world_presses() { return !genesis::world::Bc7::fits(*app->device()) ? 0 : genesis::world::Bc7::phone ? 2 : 1; }
EMSCRIPTEN_KEEPALIVE void world_pressed(int w, int h, const std::uint8_t* p, int size) { genesis::world::Bc7::ready(w,h,p,std::size_t(size)); }
EMSCRIPTEN_KEEPALIVE void world_wood_packed(const char* name, int side, const std::uint8_t* p, int size, int repeat) { app->bark(name,side,p,std::size_t(size),repeat); }
EMSCRIPTEN_KEEPALIVE void world_wood_start(int body) { app->plant(body); }
EMSCRIPTEN_KEEPALIVE void world_picture(int body, int what, int w, int h, const std::uint8_t* p) { app->picture(body,what,w,h,p); }
/// The materials of a body: names to fetch, by spaces. Then each as two pictures 512 x 1024.
EMSCRIPTEN_KEEPALIVE const char* world_materials(int body, const char* globe, const char* layers) {
    static std::string o; o.clear();
    for (const auto& n:app->macro.add(body,globe,layers,app->bedded(body))) { if (!o.empty()) o+=' '; o+=n; }
    return o.c_str();
}
/// The same from a file of tools/world/etc.py, where world_packs().
EMSCRIPTEN_KEEPALIVE void world_material_packed(int body, const char* name, const std::uint8_t* p, int size) { app->macro.give(*app->device(),body,name,p,std::size_t(size),app->seconds); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_material(int body, const char* name, const std::uint8_t* form, const std::uint8_t* look) { app->macro.give(*app->device(),body,name,form,look); app->dirty=true; }
/// lying.bin: where the stones lie that the pictures of the ground show (Lying.h).
EMSCRIPTEN_KEEPALIVE void world_lying(const std::uint8_t* p, int size) { if (app->stones) app->stones->lying(p,std::size_t(size)); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_boulders(const std::uint8_t* p, int size) { if (app->stones) app->stones->models(*app->device(),p,std::size_t(size)); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_photo(int body, int w, int h, int x, int y, int pw, int ph, const std::uint8_t* p) { app->photo(body,w,h,x,y,pw,ph,p); }
/// The other galaxies (Galaxies.h): are they wanted; here they are, or no bytes to give them back.
EMSCRIPTEN_KEEPALIVE int world_abroad() { return app->abroadBound(); }
EMSCRIPTEN_KEEPALIVE void world_galaxies(const std::uint8_t* p, int size, int w, int h, const std::uint8_t* rgba) { app->others(p,size,w,h,rgba); }
/// The history of the Universe (Cosmos.h, cosmos.js): on or off; what: 0 web.bin unpacked, 1 the relic light, 2 our Galaxy from above, 3 the maps of the planets, 4 the Earth of today, 5 its heights in the past; 6 galaxies.bin.
EMSCRIPTEN_KEEPALIVE int world_cosmos(int on) { return app->history(on!=0); }
EMSCRIPTEN_KEEPALIVE int world_rail(int body, double x, double y, double z, double lx, double ly, double lz, double ux, double uy, double uz) { return body>=0 && std::size_t(body)<app->space.bodies.size() && app->rail(body,Vec{x,y,z}*app->space.bodies[std::size_t(body)].radius,{lx,ly,lz},{ux,uy,uz}); }
EMSCRIPTEN_KEEPALIVE void world_ride(int body, double lat, double lon, double distance, double tilt, double heading) { app->ride(body,{planet::direction(lat,lon),distance,heading*kPi/180,tilt*kPi/180}); }
EMSCRIPTEN_KEEPALIVE void world_cross(int from, double lat, double lon, double distance, double tilt, double heading, int to, double lat2, double lon2, double distance2, double tilt2, double heading2, double k) {
    const auto spot=[](double la, double lo, double d, double t, double h) { return Spot{planet::direction(la,lo),d,h*kPi/180,t*kPi/180}; }; const int n=int(app->space.bodies.size());
    if (from>=0 && to>=0 && from<n && to<n && distance>0 && distance2>0) app->between(from,spot(lat,lon,distance,tilt,heading),to,spot(lat2,lon2,distance2,tilt2,heading2),k); }
EMSCRIPTEN_KEEPALIVE void world_lower(double share) { app->lowered=share; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_cosmos_aside(int k) { app->aside(k); }
EMSCRIPTEN_KEEPALIVE void world_cosmos_warm() { app->cosmos.warm(); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_cosmos_stands(int on) { app->paused_=on!=0; }
/// The words before the film stand on a black screen: what holds the picture may draw for the first time.
EMSCRIPTEN_KEEPALIVE void world_cosmos_veil(double k) { app->filmy_=clampd(k,0,1); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_cosmos_titles(int on) { app->titled_=on!=0; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE int world_cosmos_file(int what, const std::uint8_t* p, int size, int w, int h) {
    auto& c=app->cosmos; auto& d=*app->device(); if (!c.on()) return 0; app->dirty=true; if (what==0) return c.web(d,p,std::size_t(size));
    if (what==5) c.past(d,w,h,p); else if (what>0 && what<=genesis::world::Cosmos::kPictures) c.picture(d,genesis::world::Cosmos::Picture(what-1),w,h,p); else return 0;
    return 1;
}
/// The moment: gyr, a, kelvin, growth, fog, relic, web, galaxy, cloud, early, far, farGalaxy, spin, bang, slide, near, stars, sky, lead, solar;
/// with `solar` Cosmos::kSystem numbers of the Solar System follow.
EMSCRIPTEN_KEEPALIVE void world_cosmos_set(const double* p, int solar) {
    auto& c=app->cosmos; auto& n=c.now; double* to[]{&n.gyr,&n.a,&n.kelvin,&n.growth,&n.fog,&n.relic,&n.web,&n.galaxy,&n.cloud,&n.early,&c.far,&c.farGalaxy,&c.spin,&n.bang,&n.slide,&n.near,&n.stars,&n.sky,&n.lead,&n.solar}; for (auto* t:to) *t=*p++; if (solar) std::copy_n(p,genesis::world::Cosmos::kSystem,c.system); app->dirty=true;
}
EMSCRIPTEN_KEEPALIVE void world_cosmos_hand(double dx, double dy, double zoom, double x, double y) { if (zoom<=0) app->cosmos.settle(); else { if (dx!=0 || dy!=0) app->cosmos.turn(dx,dy); if (zoom!=1) app->cosmos.zoom(zoom,x*2-1,1-y*2); } app->dirty=true; }
/// What fits into the height of the picture (kpc in the galaxy, Mpc of today in the web), the box of the web in Mpc; the Sun: x, y in shares, strength.
EMSCRIPTEN_KEEPALIVE const double* world_cosmos_state() { static double s[5]; const auto& c=app->cosmos; s[0]=c.across(); s[1]=c.box(); s[2]=c.sun().x; s[3]=c.sun().y; s[4]=c.sun().strength; return s; }
/// The disc of one of them from a photograph of its own (no bytes: given back); the galaxy the flight goes to or the camera is at, -1: none.
EMSCRIPTEN_KEEPALIVE void world_galaxy_own(int row, int w, int h, const std::uint8_t* rgba) { app->galaxies.own(*app->device(),row,w,h,rgba); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE int world_galaxy_goal() { return app->galaxies.wanted(); }
/// The galaxy at a point of the page, slack in pixels; the one the camera is in. -1: none. Its row: kpc from the Sun, ICRF, radius, kpc, kind.
EMSCRIPTEN_KEEPALIVE int world_galaxy_at(double x, double y, double slack) { return app->galaxies.pick(x,y,app->device()->framebufferWidth(),app->device()->framebufferHeight(),slack); }
EMSCRIPTEN_KEEPALIVE int world_galaxy_in() { return app->galaxies.inside(); }
EMSCRIPTEN_KEEPALIVE const double* world_galaxy(int i) { static double s[5]; if (i<0 || std::size_t(i)>=app->galaxies.count()) return nullptr; const auto& g=app->galaxies.at(std::size_t(i)); s[0]=g.at.x; s[1]=g.at.y; s[2]=g.at.z; s[3]=g.radius; s[4]=g.kind; return s; }
/// Clusters of stars (Clusters.h): the body whose layer is wanted, -1: none, -2: all of them from afar; the file, or nothing to give it back.
EMSCRIPTEN_KEEPALIVE int world_airy() { return app->placeBound(); }
/// Nebulae (Nebulae.h): where they stand, rows of sixteen floats; the number of the one that is wanted or -1; its files, or none to give it back; colours as a bare eye has them.
EMSCRIPTEN_KEEPALIVE void world_nebulae(const float* p, int count) { app->nebulae.list(reinterpret_cast<const Nebulae::Row*>(p),count); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_nebulae_far(int w, int h, const std::uint8_t* p) { app->dirty=true; if (!app->mists.picture(*app->device(),w,h,p)) pageFail(app->mists.error().c_str()); }
EMSCRIPTEN_KEEPALIVE int world_nebula_wanted() { return app->nebulaBound(); }
EMSCRIPTEN_KEEPALIVE void world_nebula(int which, const std::uint8_t* p, int size, const std::uint8_t* gas, const std::uint8_t* dust, const std::uint8_t* fine, int w, int h) { app->nebula(which,p,size,gas,dust,fine,w,h); }
EMSCRIPTEN_KEEPALIVE void world_nebula_eyes(int on) { app->nebulae.eyes(on!=0); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_clusters(const std::uint8_t* p, int size) { app->crowds(p,size); }
/// Name of a star of a cluster, by the number world_names() gives.
EMSCRIPTEN_KEEPALIVE const char* world_star_name(int body) { return app->clusters.named(body).c_str(); }
EMSCRIPTEN_KEEPALIVE void world_stars(const std::uint8_t* p, int size) { app->stars.stars(*app->device(),p,std::size_t(size)); app->dirty=true; }
/// orbits-N.bin of examples/solar/small, unpacked.
EMSCRIPTEN_KEEPALIVE void world_belt(const std::uint8_t* p, int size, double low, double step, double epoch) { app->belt.piece(*app->device(),p,std::size_t(size),low,step,epoch); app->dirty=true; }
/// 0..1: stones drawn closer together than they are stand in the picture, the page must say so.
/// The belts come by pieces when they are to be seen: how many asteroids there will be, are here, are wanted.
EMSCRIPTEN_KEEPALIVE void world_belts(double all) { app->belt.expect(all); }
EMSCRIPTEN_KEEPALIVE double world_belt_have() { return app->belt.have(); }
EMSCRIPTEN_KEEPALIVE double world_belt_want() { return app->belt.want(); }
EMSCRIPTEN_KEEPALIVE double world_stones() { return app->belt.shown(); }
/// The place of a body that is turned now to a point of the sky (right ascension, declination, degrees): latitude and longitude, degrees.
EMSCRIPTEN_KEEPALIVE const double* world_toward(int body, double ra, double dec) { static double s[2]; const Vec d=app->space.axes(body,app->jd).in(course::sky(ra,dec)); s[0]=std::asin(clampd(d.y,-1,1))*180/kPi; s[1]=std::atan2(-d.z,d.x)*180/kPi; return s; }
/// Where the name of the Oort cloud stands: x and y in shares of the page, how strong, 0..1.
EMSCRIPTEN_KEEPALIVE const float* world_oort() { return app->oortSign; }
/// Rows of six floats: body (-1: the centre of the Galaxy, -2 and below: a named galaxy, -2-its number; -1000 and below: a star of a cluster), x and y in shares of the page, radius in pixels, strength, rank.
EMSCRIPTEN_KEEPALIVE const float* world_names(int* count) {
    static std::vector<float> o; o.clear();
    for (const auto& n:app->names()) o.insert(o.end(),{float(n.body),n.x,n.y,n.pixels,n.strength,float(n.rank)});
    *count=int(app->names().size()); return o.data();
}
/// In the air of a giant: pressure in bars, temperature in kelvins, wind in m/s, light (1: over the clouds), number of the deck of
/// clouds (-1: none), 1 where a spacecraft measured it, height over 1 bar and the lowest height, m. Null: not there.
EMSCRIPTEN_KEEPALIVE const double* world_depth() {
    static double s[8]; const int i=app->hostOf(app->course.body()); const auto* a=app->giant ? app->giant->air(i) : nullptr; const double k=a ? app->giant->unit(i) : 1; if (!a || app->over>(a->top()+1e5)*k) return nullptr;
    const double R=app->space.bodies[std::size_t(i)].radius/k; const auto r=a->reading(app->over/k,R); s[0]=r.bar; s[1]=r.kelvin; s[2]=r.wind; s[3]=r.light; s[4]=r.deck; s[5]=r.measured; s[6]=app->over; s[7]=a->floor(R)*k; return s;
}
/// Where to stand over a planet without a star, latitude and longitude in degrees: from the side of what light there is, the band of the Milky Way behind the planet.
/// Over a star of a close pair: from the side, both stars and what flows between them in the picture.
EMSCRIPTEN_KEEPALIVE const double* world_aside(int body) {
    static double s[2]; const auto& star=app->space.bodies[std::size_t(body)];
    if (star.mate>=0) { const Vec m=app->space.axes(body,app->jd).in(app->space.from(body,star.mate,app->jd)); s[0]=14; s[1]=std::remainder(std::atan2(-m.z,m.x)*180/kPi+72,360.); return s; }
    const Vec to=app->starward(body,app->sunOf(body)), north{-.867666,-.198076,.455984}, ahead=cross(north,to), v=app->space.axes(body,app->jd).in(planet::normalize(to*-.26+ahead*.95+north*.14));
    s[0]=planet::latitude(v); s[1]=planet::longitude(v); return s;
}
/// The distance for world_go() that puts the eye at a height over 1 bar of a giant, tilt in degrees.
EMSCRIPTEN_KEEPALIVE double world_reach(int body, double height, double tilt) { return app->giant ? app->giant->reach(body,height,tilt*kPi/180) : 0; }
/// Rows of six floats: body, number of the card in its file, x and y in shares of the page, strength, rank.
EMSCRIPTEN_KEEPALIVE const float* world_marks(int* count) {
    static std::vector<float> o; o.clear();
    for (const auto& s:app->marked()) o.insert(o.end(),{float(s.body),float(s.card),s.x,s.y,s.strength,float(s.rank)});
    *count=int(app->marked().size()); return o.data();
}
/// Named places on a body, rows of latitude and longitude in degrees; then where they are in the picture, rows of x, y, strength, metres.
EMSCRIPTEN_KEEPALIVE void world_spots(int body, const double* rows, int count) { app->spotsOf=body; app->spots.clear(); for (int i=0;i<count;++i) app->spots.push_back({planet::direction(rows[2*i],rows[2*i+1])}); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE const float* world_spotted() { static std::vector<float> o; o.assign(1,0); for (const auto& s:app->spots) o.insert(o.end(),{s.x,s.y,s.strength,s.metres}); return o.data()+1; }
/// Points on orbits round a body (Swarm.h): the number of the list. Then the kinds that are drawn, and the one at a place of the picture:
/// list, index, height in km, period in min, inclination in degrees, x, y, kind; list -1: none.
EMSCRIPTEN_KEEPALIVE int world_swarm(int body, const float* rows, int count, double epoch, double j2) { app->dirty=true; return app->swarm ? app->swarm->put(*app->device(),body,rows,count,epoch,j2) : -1; }
/// What a people has hung about a star (Collectors.h): the numbers of a starwork::Design as StarWork.h found it; cover: the share of the light it takes, 0: none is left. Returns its radius, au.
EMSCRIPTEN_KEEPALIVE void world_infrared(int on) { app->infrared(on!=0); }
EMSCRIPTEN_KEEPALIVE double world_collectors(int body, int bears, int way, int stuff, double grams, double au, double pieceM, double coldM2, double coldK, double push, double cover, double seed, double kelvin, double most, int home) {
    namespace sw=aiverse::genesis::starwork; sw::Design d; d.bears=sw::Bears(std::clamp(bears,0,2)); d.way=sw::Way(std::clamp(way,0,2)); d.stuff=sw::Stuff(std::clamp(stuff,0,sw::kStuffs-1)); d.gramsM2=grams; d.au=au; d.pieceM=pieceM; d.coldM2=coldM2; d.coldK=coldK; d.push=push; d.kelvin=kelvin; d.cover=std::clamp(most,0.,sw::kMost); app->litBack_=home; return app->gather(body,d,cover,seed);
}
EMSCRIPTEN_KEEPALIVE void world_swarm_drop(int list, int index) { if (app->swarm) app->swarm->drop(*app->device(),list,index); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_swarm_kinds(int bits) { if (app->swarm) app->swarm->show(unsigned(bits)); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE const double* world_swarm_pick(double x, double y, double far) {
    static double s[8]; const auto f=app->circling(x,y,far); s[0]=f.list; s[1]=f.index; s[2]=f.altitudeKm; s[3]=f.periodMin; s[4]=f.inclineDeg; s[5]=f.x; s[6]=f.y; s[7]=f.kind; return s;
}
/// The plumes of Europa, which nobody has confirmed; off until somebody asks for them.
EMSCRIPTEN_KEEPALIVE void world_plumes(int possible) { if (app->plumes) app->plumes->possible(possible!=0); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_satellites(int on) { app->satellites=on; app->dirty=true; }
// ---- under water. depth: metres; heading and look in degrees, look up from the level; nothing happens where there is no sea.
/// The place whose card is open: the trail of a meteor is shown only then; an empty name: none. 1: it has one.
EMSCRIPTEN_KEEPALIVE int world_smoke(const char* id) { app->dirty=true; if (app->eruptions) app->eruptions->choose(id); return app->smokes && app->smokes->choose(id) ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE void world_dive(int body, double lat, double lon, double depth, double heading, double look) { app->sinkTo(body,planet::direction(lat,lon),depth,heading*kPi/180,look*kPi/180); }
// ---- places of disasters and what lies on the bed there (Wrecks.h, examples/places)
/// The file of a body; before its ground is opened, for the bed is laid at the measured depths: world_wreck_deeps(), four numbers each.
EMSCRIPTEN_KEEPALIVE void world_places(int body, const char* json) { if (app->wrecks) app->wrecks->add(body,app->space.bodies[std::size_t(body)].radius,0,json); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE const double* world_wreck_deeps(int* count) {
    static std::vector<double> o; o.clear(); if (app->wrecks) for (const auto& d:app->wrecks->deeps()) o.insert(o.end(),{d.at.x,d.at.y,d.at.z,d.metres}); *count=int(o.size()/4); return o.data();
}
/// The surfaces: text is wreck/skin.json, the answer their names in order, with commas. Then each with its two pictures, and the shapes once.
EMSCRIPTEN_KEEPALIVE const char* world_wreck_skins(const char* text) { static std::string o; o.clear(); if (app->wrecks) for (const auto& n:app->wrecks->skins(text)) o+=(o.empty() ? "" : ",")+n; return o.c_str(); }
EMSCRIPTEN_KEEPALIVE int world_wreck_skin(int i, const std::uint8_t* form, const std::uint8_t* look, int side) { app->dirty=true; return app->wrecks && app->wrecks->skin(*app->device(),i,form,look,side); }
EMSCRIPTEN_KEEPALIVE int world_wreck_shapes(const std::uint8_t* p, int size) { app->dirty=true; return app->wrecks && app->wrecks->shapes(*app->device(),p,std::size_t(size)); }
/// A model that pageWreck() asked for, the whole one or its light twin; size 0: it could not be loaded.
EMSCRIPTEN_KEEPALIVE int world_wreck_model(const char* name, int whole, const std::uint8_t* p, int size) {
    app->dirty=true; if (!app->wrecks) return 0; if (size>0) return app->wrecks->model(*app->device(),name,whole!=0,p,std::size_t(size)); app->wrecks->lost(name,whole!=0); return 0;
}
/// -1: a part of a place could not be loaded, 0: it is on its way, 1: its light twin stands there, 2: the whole model. again: after a failure.
EMSCRIPTEN_KEEPALIVE int world_wreck_state(const char* id, int part) { return app->wrecks ? app->wrecks->state(id,part) : -1; }
EMSCRIPTEN_KEEPALIVE void world_wreck_again(const char* id, int part) { app->dirty=true; if (app->wrecks) app->wrecks->again(id,part); }
EMSCRIPTEN_KEEPALIVE int world_wreck(const char* id, int part) { return app->wreck(id,part); }
/// 1: the water of a dive is drawn as clear as at the surface and lit by the day, 0: as it is.
EMSCRIPTEN_KEEPALIVE void world_thin(double k) { app->thin(k); }
/// Rows of four: number of the place in its file, x and y in shares of the page, metres.
EMSCRIPTEN_KEEPALIVE const float* world_place_marks(int* count) {
    static std::vector<float> o; o=app->placeMarks();
    *count=int(o.size()/4); return o.data();
}
/// The workers count with other years of a camp now (planet/Verdure.h): the ground round it and its blades come anew.
EMSCRIPTEN_KEEPALIVE void world_verdant(int body, double lat, double lon) { app->verdant(body,planet::direction(lat,lon)); }
EMSCRIPTEN_KEEPALIVE void world_sink(double to) { if (app->dive.on()) app->dive.sink(to); app->dirty=true; }
/// Keys held: ahead and aside -1..1, until the next call. 0 where there is no sea to fly over.
EMSCRIPTEN_KEEPALIVE int world_stroke(double ahead, double aside, int fast) { return app->stroke(ahead,aside,fast!=0); }
/// Flight into a giant, where the eyes look, and back out: seconds of flight this frame, below zero backwards; aside: to the right.
EMSCRIPTEN_KEEPALIVE void world_cruise(double ahead, double aside) { if (!app->dive.on()) app->course.cruise(ahead,aside); app->dirty=true; }
/// What lives in the seas of a body, lines of SeaKinds.h; measured temperature of its surface, C = value*scale+low.
EMSCRIPTEN_KEEPALIVE void world_lives(int body, const char* text) { app->lives(body,text); }
EMSCRIPTEN_KEEPALIVE void world_surface(int body, int w, int h, const std::uint8_t* t, double scale, double low) { app->surface(body,w,h,t,scale,low); }
/// A model of examples/atlas/sea after inflate and its picture; size 0: it could not be loaded.
EMSCRIPTEN_KEEPALIVE void world_model(const char* file, const std::uint8_t* bytes, int size, int w, int h, const std::uint8_t* rgba, int rw, int rh, const std::uint8_t* relief) {
    if (!app->undersea) return;
    if (size>0) app->undersea->model(*app->device(),file,bytes,std::size_t(size),w,h,rgba,{rw,rh,rw>0 ? relief : nullptr}); else app->undersea->lost(file);
    app->dirty=true;
}
/// under water, depth, height of the bed, pressure in Pa, C, share of daylight, temperature measured, level 0..1, look, heading, lat, lon
EMSCRIPTEN_KEEPALIVE const double* world_under() {
    static double s[12]; const auto& d=app->dive; s[0]=app->submerged; s[1]=app->line_.over(); s[2]=app->line_.split(); if (!app->submerged || !app->undersea) return s;
    const auto r=app->undersea->reading();
    s[1]=std::max(-d.height(),0.0); s[2]=d.bed(); s[3]=r.pressurePa; s[4]=app->wades() ? std::clamp(app->groundC,.2,40.) : r.temperatureC; s[5]=r.light; s[6]=r.measured; s[7]=d.level(); s[8]=d.pitch()*180/kPi; s[9]=d.heading()*180/kPi; s[10]=planet::latitude(d.direction()); s[11]=planet::longitude(d.direction());
    return s;
}
/// The giants of the deep (LeviathanLayer.h) of the sea at hand: how many kinds, is one there, which plan (0 grazer, 1 ribbon, 2 bell), its length, metres to its skin, how many times it has called, what it does (1 comes, 2 beside the eye, 3 leaves).
EMSCRIPTEN_KEEPALIVE const double* world_leviathan() {
    static double s[10]; std::fill(s,s+10,0.); const auto* l=app->leviathans; if (!l) return s; s[0]=double(l->kinds().size()); if (!app->submerged) return s; const auto& q=l->seen(); s[1]=q.on; s[2]=q.plan; s[3]=q.length; s[4]=q.metres; s[5]=q.calls; s[6]=q.state; { const Vec d=q.at-app->pose_.eye; s[7]=d.x; s[8]=d.y; s[9]=d.z; } return s;
}
/// For checks: the one that swims now, so many seconds on.
EMSCRIPTEN_KEEPALIVE void world_leviathan_run(double seconds) { app->dirty=true; if (app->leviathans) app->leviathans->run(seconds); }
/// Calls one, as soon as the eye is deep enough: which of its kinds, -1 the next. 0: nobody lives here.
EMSCRIPTEN_KEEPALIVE int world_leviathan_call(int which) { app->dirty=true; return app->leviathans && app->leviathans->meet(which); }
/// The floaters (DrifterLayer.h) of the sea at hand: do they live there, how many are in the picture; the nearest: metres to it, its width, metres of water over its stone, what it does (0 afloat, 1 closes its skirt, 2 dives, 3 under water, 4 comes up).
EMSCRIPTEN_KEEPALIVE const double* world_drifter() {
    static double s[6]; std::fill(s,s+6,0.); const auto* l=app->drifters; if (!l) return s; s[0]=l->kind().has_value(); const auto& q=l->seen(); if (!q.on) return s; s[1]=q.count; s[2]=q.metres; s[3]=q.wide; s[4]=q.down; s[5]=int(q.state); return s;
}
/// A herd drifts at that place of a body from now on, its largest dives in so many seconds. 0: nobody lives there, or its sea is not at hand yet.
EMSCRIPTEN_KEEPALIVE int world_drifter_call(int body, double lat, double lon, double seconds) { app->dirty=true; return app->drifters && app->drifters->host()==body && app->drifters->call(planet::direction(lat,lon),seconds); }
/// Who swims and grows near by, the nearest first: name, Latin name or id, metres; a line each.
EMSCRIPTEN_KEEPALIVE const char* world_near() {
    static std::string o; o=app->swimmers();
    return o.c_str();
}
/// Share of the sides of the picture that is drawn now. fix: hold it at that, for measurements; 0: by itself; below 0: only ask.
/// Seconds the scene stands still after a journey, for measurements.
EMSCRIPTEN_KEEPALIVE void world_breath(double seconds) { app->breathe=seconds; app->breaths=0; }
/// For checks: seconds of rest, negative while it holds its breath; how often it has.
EMSCRIPTEN_KEEPALIVE double world_rest(int times) { return times ? app->breaths : app->breath>0 ? -app->breath : app->rested(); }
// The flight recorder of the engine, for measurements: the next `frames` pictures, then their lines; empty until they are there.
EMSCRIPTEN_KEEPALIVE int world_pulse(int frames) { app->dirty=true; return app->pulse.start(frames); }
EMSCRIPTEN_KEEPALIVE const char* world_pulse_text() { static std::string s; s=app->pulse.text(); return s.c_str(); }
/// For a computer whose card is behind, the dearest of the ground first: 1 one material a pixel, with none beyond where a pixel is 15 cm wide, 2 no single grains and leaves either. (There was a third step without materials: snow is one of them, and a white meadow turned brown.)
EMSCRIPTEN_KEEPALIVE int world_thrift(int level) { if (level>=0) { app->asked_=std::min(level,2); app->dirty=true; } return app->cheaper(); }
EMSCRIPTEN_KEEPALIVE double world_scale(double fix) { if (fix>=0) { app->tempo.hold(fix); app->dirty=true; } return app->tempo.scale(); }
/// body, lat, lon, distance, tilt, heading, altitude, share of detail, flying, frames, tiles, between, galaxy;
/// has it a star in the sky, the place under the star, is that the true one, is the craft in shadow; the place under the eye, radius of the body there
EMSCRIPTEN_KEEPALIVE const double* world_state() {
    static double s[28]; const auto& p=app->course.spot();
    const Vec d=app->beside() || app->foot.on() || app->dive.on() || app->raft.on() ? app->eyeOver : normalize(p.direction);      // the way round a craft is not a place
    s[0]=app->hostOf(app->course.body()); s[1]=planet::latitude(d); s[2]=planet::longitude(d); s[3]=p.distance; s[4]=p.tilt*180/kPi; s[5]=p.heading*180/kPi;
    if (app->foot.on()) { s[3]=app->foot.height(); s[4]=90+app->foot.pitch()*180/kPi; s[5]=app->foot.heading()*180/kPi; }
    if (app->dive.on()) { s[3]=std::max(app->altitude,1.0); s[4]=90+app->dive.pitch()*180/kPi; s[5]=app->dive.heading()*180/kPi; }
    if (app->raft.on()) { s[3]=app->raft.room(app->bandOf(app->raft.body())); s[4]=90+app->raft.pitch()*180/kPi; s[5]=app->raft.heading()*180/kPi; }
    if (const auto& f=app->follow; f.on()) { const Vec m=normalize(f.middle()), e=normalize(cross(std::fabs(m.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},m)), n=cross(m,e), to=f.back()*-1; s[1]=planet::latitude(m); s[2]=planet::longitude(m); s[3]=f.distance(); s[4]=90-f.pitch()*180/kPi; s[5]=std::atan2(dot(to,e),dot(to,n))*180/kPi; }
    s[6]=app->raft.on() ? s[3] : app->space.bodies[std::size_t(app->hostOf(app->course.body()))].look==genesis::world::Body::Giant ? app->over : app->altitude; s[7]=app->share; s[8]=app->course.flying() || app->after_.what; s[9]=app->frames; s[10]=app->tiles; s[11]=app->course.view().between; s[12]=app->course.view().galaxy;
    const int near=app->home_, sun=app->sunOf(near); s[13]=app->lonely(near) ? 2 : near!=sun;
    if (near!=sun) { const Vec v=app->space.axes(near,app->jd).in(app->starward(near,sun)); s[14]=planet::latitude(v); s[15]=planet::longitude(v); }
    s[16]=app->starOf!=app->skyOf(near); s[17]=app->shaded; s[18]=planet::latitude(app->eyeOver); s[19]=planet::longitude(app->eyeOver); s[20]=app->space.bodies[std::size_t(near)].radius; s[21]=app->footing;
    s[22]=app->cloudPace(near); s[23]=app->overSea(); s[24]=app->low_;
    s[25]=app->seaDepth(d);      // depth of the sea at the place the coordinates name, m
    s[26]=app->paved_;           // streets and houses under the eye, 0..1: there the lamps of the town give light
    s[27]=app->mist ? app->mist->bog() : 0;      // is it a bog, 0..1
    return s;
}
}

int aiverseMain(int,char**) {
    setenv("AIVERSE_PRISMA_TEMPORAL","1",1);
    setenv("AIVERSE_PRISMA_JITTER","1",1);
    setenv("AIVERSE_PRISMA_UPSCALE","1",1);
    // Everything the picture is made of takes some 80 bytes a pixel: 240 MB for three million, a gigabyte for a whole screen of 5K.
    setenv("AIVERSE_WEB_MAX_PIXELS",std::to_string(EM_ASM_INT({ return (Module['world'] && Module['world'].pixels) || 3e6; })).c_str(),1);
    platform::AppConfig cfg; cfg.title="GENESIS"; cfg.highDpi=true; cfg.graphics="webgl2";
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) {
        app=std::make_unique<World>(); app->setup_=app->init(d); if (EM_ASM_INT({ return document.hidden ? 1 : 0; })) app->makes(1e9);       // a page nobody looks at has no frames to do it in
    };
    cb.frame=[](gfx::Device&,double dt) { if (app && app->makes(12)) app->frame(dt); };
    cb.shutdown=[] { app.reset(); };
    return platform::run(cfg,cb);
}
