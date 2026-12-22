// The shared viewer of worlds on AIVERSE for the browser: one scene in true scale, see docs/world-viewer.md.
#include "Clouds.h"
#include "Course.h"
#include "Dive.h"
#include "Ground.h"
#include "Heaven.h"
#include "Sea.h"
#include "Sky.h"
#include "Undersea.h"
#include "engine/data/Json.h"
#include "engine/platform/Platform.h"
#include "engine/render/Prisma.h"
#include <cstdlib>
#include <map>
#include <emscripten/emscripten.h>

using namespace genesis;
using namespace genesis::world;
namespace platform=aiverse::platform;
namespace render=aiverse::render;
using aiverse::Json;

EM_JS(void, pageWish, (int body, int face, int level, int x, int y), { Module['world'].wish(body,face,level,x,y); });
EM_JS(int, pageGrow, (const char* layer, int body, int face, int level, int x, int y), { return Module['world'].grow(UTF8ToString(layer),body,face,level,x,y); });
EM_JS(int, pageRoom, (), { return Module['world'].room(); });
EM_JS(void, pageNeed, (int body, int what), { Module['world'].need(body,what); });
EM_JS(void, pageModel, (const char* file), { Module['world'].model(UTF8ToString(file)); });
EM_JS(void, pageFrame, (int drawn), { Module['world'].frame(drawn); });
EM_JS(void, pageFail, (const char* what), { Module['world'].fail(UTF8ToString(what)); });

namespace {
double clampd(double x, double a, double b) { return std::max(a,std::min(b,x)); }

class World {
    gfx::Device* dev=nullptr;
    render::Renderer3D renderer;
    render::Prisma prisma;
    Ground ground;
    Heaven heaven;
    struct Extra { AirModel model; CloudSky clouds; std::unique_ptr<CloudAir> sheets; double uneven=1.03, gravity=9.81, pressure=101325, day=24; bool airy=false, cloudy=false, globe=false, sea=false, seen=false; int asked=0; Heaven::Skin skin; std::string id, life; double coldC=-19, middleC=15; bool locked=false; int sstWidth=0; std::vector<std::uint8_t> sst; double sstScale=1, sstLow=0; };
    CloudAir vacuum;                            // the same sheets for all bodies without air
    Clouds* clouds=nullptr;
    Sea* sea=nullptr; int seaOf=-1;
    std::vector<Name> labels;
    std::vector<Extra> extra;
    std::vector<Ground::View> views;
    std::uint64_t submitted=0, prior=0;
    double elapsed=0, still=0, lastFloor=0;
    Axes lastAxes; int lastBody=-1; double lastUnit=0; Vec lastEye;

    std::vector<std::unique_ptr<Layer>> layers;
    gfx::TextureHandle groundDepth, groundSheet, groundMarks; int depthW=0, depthH=0;

    /// The ground alone, half the size, for the marches of the layers; under water in full and with its normals.
    void groundPass(int w, int h, const std::vector<int>& bodies) {
        const int hw=dive.on() ? w : std::max(1,w/2), hh=dive.on() ? h : std::max(1,h/2);
        if (hw!=depthW || hh!=depthH) {
            for (auto* t:{&groundDepth,&groundSheet,&groundMarks}) if (t->valid()) dev->destroyTexture(*t);
            gfx::TextureDesc t; t.width=hw; t.height=hh; t.filter=gfx::Filter::Nearest; t.renderTarget=true;
            t.format=gfx::PixelFormat::Depth; groundDepth=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA16F; groundSheet=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA8; groundMarks=dev->createTexture(t); depthW=hw; depthH=hh;
        }
        gfx::RenderTargetPassDesc p; p.colorCount=2; p.colors[0].texture=groundSheet; p.colors[0].clearColor[3]=60000; p.colors[1].texture=groundMarks; p.depth.texture=groundDepth;
        if (!dev->beginRenderTargets(p)) return;
        const mat4 clip=camera.proj(float(w)/h,dev->info().clipDepthZeroToOne)*camera.view();
        for (int i:bodies) if (!views[std::size_t(i)].tiles.empty()) ground.sheet(*dev,views[std::size_t(i)],clip,dive.on() && i==dive.body());
        for (const auto& l:layers) for (int i:bodies) l->sheet(*dev,views[std::size_t(i)].frame,clip);
        dev->endPass();
        for (auto& v:views) { v.frame.groundDepth=groundDepth; v.frame.groundSheet=groundSheet; v.frame.groundMarks=groundMarks; v.frame.groundWidth=hw; v.frame.groundHeight=hh; }
    }
    /// What the camera asks about the scene.
    struct Eyes final : SpaceWorlds {
        const World& of;
        explicit Eyes(const World& w) : SpaceWorlds(w.space), of(w) {}
        double ground(int i, Vec d, double) const override { return of.floorAt(i,d); }
    };
public:
    Space space;
    Eyes worlds{*this};
    Course course;
    Dive dive;
    Undersea* undersea=nullptr;
    Sky stars;
    double jd=2461397.5, seconds=0, altitude=0, share=0;
    bool ready=false, dirty=true;
    int frames=0, tiles=0;

    /// Clouds, sea, forest, craft: whatever is written to Layer.h. A layer that cannot start is left out.
    bool add(std::unique_ptr<Layer> l) {
        if (l->init(*dev)) { layers.push_back(std::move(l)); return true; }
        pageFail((std::string(l->name())+": "+std::string(dev->lastError())).c_str()); l->shutdown(*dev); return false;
    }

    void instant(bool on) { if (clouds) clouds->instant(on); if (sea) sea->instant(on); if (undersea) undersea->instant(on); }
    void load(const std::string& text) {
        const Json j=Json::parse(text);
        space.epoch=j["epoch"].toDouble(2451545);
        const auto vec=[](const Json& v) { return Vec{v[std::size_t(0)].toDouble(),v[std::size_t(1)].toDouble(),v[std::size_t(2)].toDouble()}; };
        for (const auto& q:j["bodies"].items()) {
            Body b; b.id=q["id"].str(); b.parent=int(q["parent"].toDouble(-1)); b.radius=q["radius"].toDouble(1); b.flat=q["flat"].toDouble();
            const auto look=q["look"].str();
            b.look=look=="star" ? Body::Star : look=="giant" ? Body::Giant : look=="globe" ? Body::Globe : look=="rock" ? Body::Rock : Body::Point;
            b.a=q["a"].toDouble(); b.e=q["e"].toDouble(); b.m0=q["m"].toDouble(); b.n=q["n"].toDouble(); b.p=vec(q["p"]); b.q=vec(q["q"]);
            for (int i=0;i<4;++i) b.pole[i]=q["pole"][std::size_t(i)].toDouble(); b.faces=q["faces"].boolean();
            if (q.has("color")) { const auto c=vec(q["color"]); b.color[0]=float(c.x); b.color[1]=float(c.y); b.color[2]=float(c.z); }
            if (q.has("rings")) for (int i=0;i<2;++i) b.rings[i]=q["rings"][std::size_t(i)].toDouble();
            space.bodies.push_back(b);
            Extra e; e.id=b.id; e.coldC=q["coldC"].toDouble(-19); e.middleC=q["middleC"].toDouble(15); e.locked=q["locked"].boolean();
            e.globe=b.look==Body::Globe || b.look==Body::Rock; e.uneven=b.look==Body::Rock ? 2.2 : 1.03; e.sea=q["sea"].boolean(); e.skin.gain=float(q["gain"].toDouble(1));
            if (q.has("air")) air(e,q["air"]);
            e.gravity=q["gravity"].toDouble(9.81); e.pressure=q["pressure"].toDouble(101325); e.day=q["day"].toDouble(24);
            if (q.has("clouds")) { const auto& c=q["clouds"]; e.clouds.radius=b.radius; e.clouds.baseM=c["baseM"].toDouble(1000); e.clouds.topM=c["topM"].toDouble(11000); e.clouds.windMS=c["windMS"].toDouble(10); e.clouds.cells=int(c["cells"].toDouble(3)); e.clouds.air=e.model; e.cloudy=true; }
            extra.push_back(std::move(e));
        }
    }
    static void air(Extra& e, const Json& a) {
        auto& m=e.model;
        m.rayleighPermille=a["rayleighPermille"].toDouble(); m.miePermille=a["miePermille"].toDouble(); m.rayleighHeightM=a["rayleighHeightM"].toDouble(8000); m.mieHeightM=a["mieHeightM"].toDouble(1200);
        if (m.rayleighPermille<=.01 && m.miePermille<=.01) return;
        for (int i=0;i<3;++i) m.mieTint[i]=a["mieTint"][std::size_t(i)].toDouble(1000);
        m.ozone=a["ozone"].boolean();
        e.airy=true;
    }

    bool init(gfx::Device& d) {
        dev=&d;
        if (!renderer.init(d) || !prisma.init(d)) return false;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[
            {"type":"temporalResolve","historyWeight":0.9,"jitterPixels":0.5,"reconstructionSharpness":0.0,"minQuality":"high"},
            {"type":"bloom","intensity":0.12,"threshold":1.6},
            {"type":"smaa","threshold":0.065,"searchSteps":16},{"type":"fxaa"}]})"),Json());
        prisma.setQuality(render::PrismaQuality::High);
        if (!renderer.setShadowMapSize(2048)) return false;
        if (!vacuum.init(d)) return false;
        AirModel none; none.rayleighPermille=none.miePermille=0; vacuum.set(none,1e6);
        if (!ground.init(d) || !heaven.init(d)) return false;
        if (!stars.init(d)) pageFail(stars.error().c_str());
        // The sea goes before the clouds that hang over it.
        auto s=std::make_unique<Sea>(SeaAir{CloudAir::kTextures,[](int n) { return CloudAir::glsl(n); },[this](gfx::Device& g, int n) { extra[std::size_t(seaOf)].sheets->bind(g,n); }},
            [this](Vec dir, double) { double h=-4000; ground.height(seaOf,dir,space.bodies[std::size_t(seaOf)].radius,h); return h; });
        if (sea=s.get(); !add(std::move(s))) sea=nullptr;
        if (sea) {
            auto u=std::make_unique<Undersea>(*sea); u->normals(true); u->askModel=[](const std::string& f) { pageModel(f.c_str()); };
            if (undersea=u.get(); !add(std::move(u))) undersea=nullptr;
        }
        auto c=std::make_unique<Clouds>();
        if (clouds=c.get(); !add(std::move(c))) clouds=nullptr;
        return true;
    }

    // ---- under water
    /// Height of the bed that is loaded there; land and unknown places are above the sea.
    double bedAt(int body, Vec dir) const { double h=0; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) ? h : 0; }
    /// What lives in the seas of a body: lines of SeaKinds.h; Earth has its own list.
    void lives(int body, const std::string& text) { extra[std::size_t(body)].life=text; if (body==seaOf) inhabit(); }
    void surface(int body, int w, int h, const std::uint8_t* t, double scale, double low) {
        auto& x=extra[std::size_t(body)]; x.sst.assign(t,t+w*h); x.sstWidth=w; x.sstScale=scale; x.sstLow=low; if (body==seaOf) inhabit();
    }
    void inhabit() {
        if (!undersea) return;
        const auto& x=extra[std::size_t(seaOf)]; undersea->set(seaOf,x.coldC,x.middleC);
        if (x.id=="earth") undersea->life().earth(); else if (!x.life.empty()) undersea->life().computed(x.life); else undersea->life().none();
        if (x.sstWidth) undersea->temperatures(x.sstWidth,int(x.sst.size())/x.sstWidth,x.sst.data(),x.sstScale,x.sstLow);
    }
    /// Down from the place the camera looks at; false when there is no water or its bed is not loaded.
    bool plunge(double depth, double heading, double look, bool splash) {
        const int i=course.view().body;
        if (!undersea || dive.on() || course.flying() || !extra[std::size_t(i)].sea) return false;
        const Vec to=course.spot().direction; const double bed=bedAt(i,to);
        if (bed>Dive::kShallow) return false;
        dive.start(i,to,-clampd(depth,.35,-bed-.4),heading,look,splash); dirty=true; return true;
    }
    /// Back into the air over the same place.
    void surfaced() { dive.leave(); course.start(worlds,dive.body(),Spot{dive.direction(),2.2,dive.heading(),1.2}); dirty=true; }
    struct Later { bool on=false; int body=0; Vec to; double depth=0, heading=0, look=0; } later;
    void sinkTo(int body, Vec to, double depth, double heading, double look) {
        if (dive.on()) surfaced();
        worlds.date=jd; course.start(worlds,body,Spot{to,40,heading,.6}); later={true,body,planet::normalize(to),depth,heading,look}; dirty=true;
    }
    void wheel(double f, bool fingers) {
        dirty=true;
        if (dive.on()) { dive.wheel(f); return; }
        const auto& s=course.spot();
        if (f<0 && altitude<Dive::kTouch && s.distance*std::exp(f)<Dive::kTouch && plunge(.35,s.heading,clampd(s.tilt-kPi/2,-1.5,.2),true)) return;
        if (fingers) course.zoom(worlds,std::exp(f)); else course.wheel(f);
    }
    /// The finest ground there before a dive to a named depth.
    void waitForBed() {
        if (!later.on || course.body()!=later.body) return;
        if (!ground.has(later.body) || share<.98 || frames<3) return;
        later.on=false; plunge(later.depth,later.heading,later.look,false);
    }

    /// Height of what the camera may stand on: the ground that is loaded, or the sea over it.
    double floorAt(int body, Vec dir) const {
        double h=0; const auto& x=extra[std::size_t(body)];
        if (x.globe) ground.height(body,dir,space.bodies[std::size_t(body)].radius,h);
        if (!x.sea) return h;
        // Over the waves, not in them.
        return std::max(h,sea && body==seaOf && altitude<200 ? std::max(0.0,sea->heightAt(dir*space.bodies[std::size_t(body)].radius)) : 0.0);
    }
    void go(int body, const Spot& at, bool fly) {
        later.on=false; if (dive.on()) surfaced();
        const auto spot=at.distance>0 ? std::optional<Spot>(at) : std::nullopt;
        worlds.date=jd; if (fly && ready) course.fly(worlds,body,spot); else course.start(worlds,body,spot);
        dirty=true;
    }

    render::Camera camera;

    void need(int i, int what) { if (!(extra[std::size_t(i)].asked&what)) { extra[std::size_t(i)].asked|=what; pageNeed(i,what); } }
    gfx::Device* device() const { return dev; }
    const std::vector<Name>& names() const { return labels; }
    /// what: 1 the body's colour, 2 its rings, 4 its clouds; body -1: 0 the Milky Way, 1 the Galaxy
    void picture(int i, int what, int w, int h, const std::uint8_t* rgba) {
        if (i<0) { stars.picture(*dev,Sky::Picture(what),w,h,rgba); dirty=true; return; }
        auto& x=extra[std::size_t(i)];
        if (what==4) { x.clouds.layer=rgba; x.clouds.layerWidth=w; x.clouds.layerHeight=h; if (clouds && x.cloudy && !clouds->add(*dev,i,x.clouds)) pageFail(clouds->error().c_str()); x.clouds.layer=nullptr; dirty=true; return; }
        gfx::TextureDesc t; t.width=w; t.height=h; t.data=rgba; t.mipmaps=true;
        (what==1 ? x.skin.map : x.skin.rings)=dev->createTexture(t); dirty=true;
    }
    void sheet(int body, int face, int level, int x, int y, const Sheet* s) { ground.take(*dev,{body,face,level,x,y},*s); dirty=true; }

    // ---- one frame
    void frame(double dt) {
        if (!ready || !dev->framebufferWidth() || !dev->framebufferHeight()) return;
        elapsed=std::min(.1,elapsed+dt);
        if (prior && dev->gpuCompletedFence()<prior) return;            // two frames wait for the GPU, not more
        dt=elapsed; elapsed=0; seconds+=dt;
        const int w=dev->framebufferWidth(), h=dev->framebufferHeight();
        worlds.date=jd;
        {   // A flight waits far from a world whose ground is not there yet.
            const int to=course.wanted(); const bool globe=extra[std::size_t(to)].globe;
            if (globe) need(to,4);
            course.ready(!globe || ground.has(to));
        }
        course.step(worlds,dt); waitForBed();
        if (dive.on() && !dive.step(dt,bedAt(dive.body(),dive.direction()))) { surfaced(); course.step(worlds,0); }
        View look=course.view();
        if (dive.on()) {
            const Axes a=space.axes(dive.body(),jd); const auto t=dive.axes();
            look=View{}; look.body=dive.body(); look.eye=a.out(dive.eye(space.bodies[std::size_t(dive.body())].radius)); look.axes={a.out(t.right),a.out(t.up),a.out(t.back)};
        }
        struct { int body; Vec at; Axes turn; } e{look.body,look.eye,look.axes};
        const auto n=space.bodies.size();
        // The body whose surface is nearest gives the vertical and the near plane.
        std::vector<Vec> to(n); int near=e.body; double best=1e300;
        for (std::size_t i=0;i<n;++i) {
            to[i]=e.at-space.from(e.body,int(i),jd);
            const double r=length(to[i])-space.bodies[i].radius; if (r<best) { best=r; near=int(i); }
        }
        const Axes own=space.axes(near,jd);
        const Vec dir=normalize(own.in(to[std::size_t(near)]));
        const double R=space.bodies[std::size_t(near)].radius, solid=dive.on() ? bedAt(near,dir) : extra[std::size_t(near)].globe ? floorAt(near,dir) : 0;
        altitude=length(to[std::size_t(near)])-R-solid;
        const double least=.008;
        if (altitude<least) { const Vec lift=own.out(dir)*(least-altitude); e.at=e.at+lift; for (auto& v:to) v=v+lift; altitude=least; }
        // Size of the scene's unit: near plane at a fifth of the way to the nearest thing.
        const double gap=altitude, unit=clampd(altitude*.2,.002,dive.on() ? .06 : 1e12)/kNear;
        if (dive.on()) altitude=dive.height();
        const Vec up=own.out(dir), n0=own.y-up*dot(own.y,up), north=length(n0)>1e-6 ? normalize(n0) : own.x, east=cross(north,up);
        const Axes scene{east,up,north*-1};
        const auto toScene=[&](Vec v) { return float3{float(dot(scene.x,v)),float(dot(scene.y,v)),float(dot(scene.z,v))}; };
        camera=render::Camera{};
        camera.fovY=float(dive.on() ? .62+.30*dive.wide() : .62); camera.zNear=kNear; camera.zFar=kFar; camera.distance=1;
        const float3 cx=toScene(e.turn.x), cy=toScene(e.turn.y), cz=toScene(e.turn.z);
        camera.setPose({0,0,0},quaternion(cx,cy,cz));
        camera.lensShift={float(look.lens[0]),float(look.lens[1])};
        const double pixel=2*std::tan(camera.fovY*.5)/h;

        const bool moved=dive.on() || near!=lastBody || length(to[std::size_t(near)]-lastEye)>altitude*2e-4 || length(e.turn.z-lastAxes.z)>pixel*.05 || std::fabs(unit/lastUnit-1)>1e-3;
        lastBody=near; lastEye=to[std::size_t(near)]; lastAxes=e.turn; lastUnit=unit;
        if (moved || dirty || course.moving() || ground.fading()) still=0; else still+=dt;
        dirty=false;
        const bool waves=extra[std::size_t(near)].sea && altitude<3000;
        if (still>1.2 && !waves) { pageFrame(0); return; }
        if (moved) prisma.resetMotionHistory();

        ground.begin(seconds);
        views.resize(n);
        int sun=0; for (std::size_t i=0;i<n;++i) if (space.bodies[i].look==Body::Star) { sun=int(i); break; }
        const double reference=std::max(length(space.from(sun,near==sun ? course.body() : near,jd)),space.bodies[std::size_t(sun)].radius*3);
        float3 planes[4];
        {
            const double th=std::tan(camera.fovY*.5), asp=double(w)/h, sx=camera.lensShift.x, sy=camera.lensShift.y;
            const float3 f=cz*-1.f;
            planes[0]=normalize(cx+f*float(th*asp*(1+sx))); planes[1]=normalize(cx*-1.f+f*float(th*asp*(1-sx)));
            planes[2]=normalize(cy+f*float(th*(1+sy))); planes[3]=normalize(cy*-1.f+f*float(th*(1-sy)));
        }
        struct Item { int body; double distance; };
        std::vector<Item> items;
        for (std::size_t i=0;i<n;++i) {
            const Body& b=space.bodies[i]; Extra& x=extra[i]; auto& v=views[i];
            v.tiles.clear(); v.sea=false; x.seen=false;
            const double d=length(to[i]), size=std::max(b.radius,b.rings[1]);
            const double px=d>b.radius ? std::asin(b.radius/d)/pixel : 1e9;
            const Vec c=to[i]*-1; bool in=true;
            for (const auto& p:planes) in&=dot(c,scene.x)*p.x+dot(c,scene.y)*p.y+dot(c,scene.z)*p.z>-size*x.uneven-(x.airy ? 160000 : 0);
            const Axes ax=space.axes(int(i),jd);
            Frame& f=v.frame; f.body=int(i); f.eye=ax.in(to[i]);
            f.turn[0]=ax.in(scene.x); f.turn[1]=ax.in(scene.y); f.turn[2]=ax.in(scene.z);
            f.unit=unit; f.radius=b.radius; f.altitude=int(i)==near ? altitude : d-b.radius; f.pixels=px; f.camera=camera; f.width=w; f.height=h; f.seconds=seconds; f.julianDay=jd; f.dt=float(dt);
            const Vec light=space.from(int(i),sun,jd); const double far=std::max(length(light),1.0);
            f.sun=int(i)==sun ? float3{0,1,0} : toScene(normalize(light));
            // The engine's tone curve lifts the middle greys, so white in the sun is given a little less than one.
            const float power=float(clampd(reference*reference/(far*far),.02,30))*.85f;
            f.sunColor={power,power*.985f,power*.96f};
            if (int(i)==sun && b.look==Body::Star && px<4000) continue;     // the sky draws it
            if (!in || px<.02) continue;
            x.seen=true;
            if (sea && x.sea && seaOf!=int(i) && (seaOf<0 || int(i)==near)) { seaOf=int(i); sea->set(seaOf,{.radius=b.radius,.gravity=x.gravity,.pressurePa=x.pressure,.dayHours=x.day,.locked=x.locked}); inhabit(); }
            if (undersea && int(i)==seaOf && int(i)==near && altitude<3e4) need(int(i),8);
            Air& a=v.air; a.airy=x.airy; a.sheets=&vacuum;
            if (x.airy) { if (!x.sheets) { x.sheets=std::make_unique<CloudAir>(); x.sheets->init(*dev); x.sheets->set(x.model,b.radius); } a.sheets=x.sheets.get(); }
            CloudAir& sheets=x.airy ? *x.sheets : vacuum;
            const auto& own=sheets.block();
            sheets.veil(x.airy ? float(1-.55*clampd((std::log(std::max(d-b.radius,1.0))-std::log(5e3))/std::log(60.),0,1)*std::exp(-1.5*std::max(0.0,double(own.ray.y)*own.size.z+double(own.lost.y)*own.size.w-.15))) : 1.f);
            if (x.airy || !frames) sheets.prepare(*dev,f,Lens{});
            a.block=sheets.block(); a.block.sun={f.sunColor.x*float(kPi),f.sunColor.y*float(kPi),f.sunColor.z*float(kPi),0};
            if (!x.airy) a.block.size={float(b.radius),float(b.radius)+1,1,1};
            const float3 high=toScene(to[i]);
            a.block.eye={high.x,high.y,high.z,float(d-b.radius)};
            a.block.to={f.sun.x,f.sun.y,f.sun.z,float(std::asin(clampd(space.bodies[std::size_t(sun)].radius/far,0,1)))};
            if (px>14 && b.look==Body::Giant) need(int(i),1);
            if (px>3 && b.rings[1]>0) need(int(i),2);
            if (px>30 && x.globe) need(int(i),4);
            items.push_back({int(i),d});
            if (px>30 && x.globe) ground.choose(f,pixel,planes,x.sea && !(sea && seaOf==int(i)),v,dive.on() && int(i)==near ? 260 : 1e30);
        }
        std::sort(items.begin(),items.end(),[](const Item& a, const Item& b) { return a.distance>b.distance; });
        ask();
        tiles=0; for (const auto& i:items) tiles+=int(views[std::size_t(i.body)].tiles.size());

        // ---- light and the shadow map: a square of ground around the place looked at
        const auto& front=views[std::size_t(near)];
        renderer.lighting.sunDir=front.frame.sun; renderer.lighting.sunIntensity=front.frame.sunColor.x;
        const double reach=clampd(altitude*2.6,1.5,60000);
        const bool shadows=!dive.on() && !front.tiles.empty() && altitude<150000 && front.frame.sun.y>-.02f;
        renderer.setShadowQuality(shadows ? render::ShadowQuality::Medium : render::ShadowQuality::Off);
        if (shadows) {
            float3 mid{0,float(-altitude/unit),0};
            const float3 f=cz*-1.f; if (f.y<-.05f) { const float t=std::min(float(altitude/unit)/-f.y,float(reach*.7/unit)); mid=f*t; mid.y=float(-altitude/unit); }
            const float s=float(reach/unit);
            renderer.setShadowBounds(mid-float3{s,s*.35f,s},mid+float3{s,s*.35f,s});
        }
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=camera;
        if (!layers.empty()) {
            std::vector<int> order; for (auto i=items.rbegin();i!=items.rend();++i) order.push_back(i->body);
            groundPass(w,h,order);
            for (const auto& l:layers) if (open(*l)) for (const auto& i:items) l->prepare(*dev,views[std::size_t(i.body)].frame);
            grow();
        }
        const Vec rows[3]{scene.x,scene.y,scene.z};
        stars.look(space,worlds,look,jd,unit,rows,h);
        labels=stars.names(space,worlds,look,course.wanted(),look.body,w,h);
        if (dive.on()) labels.clear();
        renderer.beginScene(prisma.jitteredCamera(camera,w,h),w,h);
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=prisma.jitteredCamera(camera,w,h);
        Frame jittered=front.frame; jittered.camera=prisma.jitteredCamera(camera,w,h);
        for (const auto& l:layers) for (const auto& i:items) l->submit(renderer,views[std::size_t(i.body)].frame);
        if (shadows) renderer.drawCustomShadow([&](gfx::Device& d) { auto& v=views[std::size_t(near)]; ground.cast(d,v,renderer.lightViewProj(),reach*3); v.frame.sunClip=renderer.lightViewProj(); for (const auto& l:layers) l->shadow(d,v.frame); });
        const bool zero=dev->info().clipDepthZeroToOne;
        renderer.drawCustomOpaque([&](gfx::Device& d) {
            for (auto i=items.rbegin();i!=items.rend();++i) {
                const auto k=std::size_t(i->body); const auto& v=views[k];
                if (!v.tiles.empty()) ground.draw(d,renderer,v);
                else if (!ground.has(i->body) || v.frame.pixels<=30) heaven.ball(d,renderer,v.frame,visible(space.bodies[k],v.frame,pixel),v.air,extra[k].skin);
            }
            for (const auto& i:items) for (const auto& l:layers) l->opaque(d,views[std::size_t(i.body)].frame);
            const float glow=near==sun ? 0.f : 1.f;
            heaven.space(d,jittered,views[std::size_t(near==sun ? course.body() : near)].air,cx,cy,cz,glow);
            // Under a lit sky the stars drown in it.
            const auto& f=front.frame; const auto& air=front.air;
            const double veil=air.airy ? std::exp(-std::max(altitude,0.0)/(air.block.size.z*3)) : 0;
            stars.draw(d,jittered.camera,w,h,1-veil*clampd((f.sun.y+.22)/.2,0,1));
        });
        renderer.drawCustom([&](gfx::Device& d) {
            for (const auto& i:items) {
                const auto k=std::size_t(i.body); const auto& v=views[k];
                heaven.rings(d,renderer,v.frame,space.bodies[k],v.air,extra[k].skin);
                ground.drawSea(d,renderer,v);
                if (extra[k].airy && v.frame.pixels>3 && !(dive.on() && i.body==near)) { Frame f=v.frame; f.camera=jittered.camera; heaven.air(d,f,v.air,cx,cy,cz,zero); }
                for (const auto& l:layers) if (open(*l)) l->blend(d,v.frame);
            }
        });
        gfx::PassDesc pass; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
        dev->endPass();
        prior=std::exchange(submitted,dev->gpuSubmissionFence());
        ground.trim(*dev,900);
        ++frames; pageFrame(1);
    }
    /// Under water the clouds are not drawn: what is seen of the sky there is drawn by the surface itself.
    bool open(const Layer& l) const { return !dive.on() || &l!=clouds; }
    /// A body under a pixel keeps its light and grows to a pixel.
    static Body visible(Body b, const Frame& f, double) {
        if (f.pixels<.9) { const double k=.9/f.pixels; b.radius*=k; for (auto& c:b.color) c=float(std::max(c/(k*k)*40,.002)); }
        return b;
    }
    // Tiles of trees, stones and houses, after the ground itself. An answer may be lost with a body that is opened anew: then ask again.
    struct Asked { std::string layer; Want want; double at; };
    std::vector<Asked> growing; bool hungry=false;
    void grow() {
        std::erase_if(growing,[&](const Asked& a) { return seconds-a.at>20; });
        std::vector<std::pair<const Layer*,Want>> all; std::vector<Want> some;
        for (const auto& l:layers) { some.clear(); l->wants(some); for (const auto& w:some) all.push_back({l.get(),w}); }
        std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.second.weight>b.second.weight; });
        int room=pageRoom();
        for (const auto& [l,w]:all) {
            if (room<=0) break;
            if (std::any_of(growing.begin(),growing.end(),[&](const Asked& a) { return a.want.body==w.body && a.want.tile==w.tile && a.layer==l->name(); })) continue;
            if (pageGrow(l->name(),w.body,w.tile.face,w.tile.level,w.tile.x,w.tile.y)) { growing.push_back({l->name(),w,seconds}); --room; }
        }
        if ((hungry=!all.empty())) dirty=true;
    }
public:
    void give(const char* layer, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) {
        std::erase_if(growing,[&](const Asked& a) { return a.want.body==body && a.want.tile==t && a.layer==layer; });
        for (const auto& l:layers) if (std::string_view(l->name())==layer) l->give(*dev,body,t,bytes,size);
        dirty=true;
    }
    void ask() {
        auto& w=ground.wishes;
        std::sort(w.begin(),w.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; });
        int room=pageRoom()-(hungry ? 2 : 0);          // the layers get their share while the ground is still coming
        for (const auto& q:w) { if (room--<=0) break; ground.asked(q.key); pageWish(q.key.body,q.key.face,q.key.level,q.key.x,q.key.y); }
        share=ground.wanted ? double(ground.have)/ground.wanted : w.empty() ? 1 : 0;
        for (std::size_t i=0;i<extra.size();++i) if (extra[i].globe && (extra[i].asked&4) && views[i].frame.pixels>30 && extra[i].seen && !ground.has(int(i))) share=0;
        for (const auto& l:layers) share=std::min(share,l->ready());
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
EMSCRIPTEN_KEEPALIVE void world_instant(int on) { app->instant(on); }
EMSCRIPTEN_KEEPALIVE void world_scene(const char* json) { app->load(json); app->ready=true; }
/// distance 0: the overview; degrees and metres
EMSCRIPTEN_KEEPALIVE void world_go(int body, double lat, double lon, double distance, double tilt, double heading, int fly) {
    app->go(body,{planet::direction(lat,lon),distance,heading*kPi/180,tilt*kPi/180},fly);
}
EMSCRIPTEN_KEEPALIVE void world_wheel(double f) { app->wheel(f,false); }
EMSCRIPTEN_KEEPALIVE void world_zoom(double f) { app->wheel(std::log(f),true); }
EMSCRIPTEN_KEEPALIVE void world_pan(double x, double y, double height) { if (app->dive.on()) app->dive.look(x,y); else app->course.pan(x,y,height); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_turn(double x, double y) { if (app->dive.on()) app->dive.look(x,y); else app->course.turn(x,y); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_rise() { app->later.on=false; if (app->dive.on()) app->surfaced(); app->course.rise(); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_time(double jd) { app->jd=jd; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_layout(double x, double y, double radius) { app->course.layout(x,y,radius); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_sheet_in(int body, int face, int level, int x, int y, const void* s) { app->sheet(body,face,level,x,y,static_cast<const Sheet*>(s)); }
EMSCRIPTEN_KEEPALIVE void world_give(const char* layer, int body, int face, int level, int x, int y, const std::uint8_t* p, int size) { app->give(layer,body,{face,level,x,y},p,std::size_t(size)); }
EMSCRIPTEN_KEEPALIVE void world_picture(int body, int what, int w, int h, const std::uint8_t* p) { app->picture(body,what,w,h,p); }
EMSCRIPTEN_KEEPALIVE void world_stars(const std::uint8_t* p, int size) { app->stars.stars(*app->device(),p,std::size_t(size)); app->dirty=true; }
/// Rows of six floats: body (-1: the centre of the Galaxy), x and y in shares of the page, radius in pixels, strength, rank.
EMSCRIPTEN_KEEPALIVE const float* world_names(int* count) {
    static std::vector<float> o; o.clear();
    for (const auto& n:app->names()) o.insert(o.end(),{float(n.body),n.x,n.y,n.pixels,n.strength,float(n.rank)});
    *count=int(app->names().size()); return o.data();
}
// ---- under water. depth: metres; heading and look in degrees, look up from the level; nothing happens where there is no sea.
EMSCRIPTEN_KEEPALIVE void world_dive(int body, double lat, double lon, double depth, double heading, double look) { app->sinkTo(body,planet::direction(lat,lon),depth,heading*kPi/180,look*kPi/180); }
EMSCRIPTEN_KEEPALIVE void world_sink(double to) { if (app->dive.on()) app->dive.sink(to); app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_swim(double ahead, double aside, double metres) { if (app->dive.on()) app->dive.swim(ahead,aside,metres,app->space.bodies[std::size_t(app->dive.body())].radius); app->dirty=true; }
/// What lives in the seas of a body, lines of SeaKinds.h; measured temperature of its surface, C = value*scale+low.
EMSCRIPTEN_KEEPALIVE void world_lives(int body, const char* text) { app->lives(body,text); }
EMSCRIPTEN_KEEPALIVE void world_surface(int body, int w, int h, const std::uint8_t* t, double scale, double low) { app->surface(body,w,h,t,scale,low); }
/// A model of examples/atlas/sea after inflate and its picture; size 0: it could not be loaded.
EMSCRIPTEN_KEEPALIVE void world_model(const char* file, const std::uint8_t* bytes, int size, int w, int h, const std::uint8_t* rgba) {
    if (!app->undersea) return;
    if (size>0) app->undersea->model(*app->device(),file,bytes,std::size_t(size),w,h,rgba); else app->undersea->lost(file);
    app->dirty=true;
}
/// under water, depth, height of the bed, pressure in Pa, C, share of daylight, temperature measured, level 0..1, look, heading, lat, lon
EMSCRIPTEN_KEEPALIVE const double* world_under() {
    static double s[12]; const auto& d=app->dive; s[0]=d.on(); if (!d.on() || !app->undersea) return s;
    const auto r=app->undersea->reading();
    s[1]=-d.height(); s[2]=d.bed(); s[3]=r.pressurePa; s[4]=r.temperatureC; s[5]=r.light; s[6]=r.measured; s[7]=d.level(); s[8]=d.pitch()*180/kPi; s[9]=d.heading()*180/kPi; s[10]=planet::latitude(d.direction()); s[11]=planet::longitude(d.direction());
    return s;
}
/// Who swims and grows near by, the nearest first: name, Latin name or id, metres; a line each.
EMSCRIPTEN_KEEPALIVE const char* world_near() {
    static std::string o; o.clear(); if (!app->undersea || !app->dive.on()) return o.c_str();
    for (const auto& q:app->undersea->life().seen()) o+=q.kind->name+"\t"+q.kind->latin+"\t"+std::to_string(q.distance)+"\n";
    return o.c_str();
}
/// body, lat, lon, distance, tilt, heading, altitude, share of detail, flying, frames, tiles, between, galaxy
EMSCRIPTEN_KEEPALIVE const double* world_state() {
    static double s[13]; const auto& p=app->course.spot(); const Vec d=normalize(p.direction);
    s[0]=app->course.body(); s[1]=planet::latitude(d); s[2]=planet::longitude(d); s[3]=p.distance; s[4]=p.tilt*180/kPi; s[5]=p.heading*180/kPi;
    s[6]=app->altitude; s[7]=app->share; s[8]=app->course.flying(); s[9]=app->frames; s[10]=app->tiles; s[11]=app->course.view().between; s[12]=app->course.view().galaxy;
    return s;
}
}

int aiverseMain(int,char**) {
    setenv("AIVERSE_PRISMA_TEMPORAL","1",1);
    setenv("AIVERSE_PRISMA_JITTER","1",1);
    setenv("AIVERSE_WEB_MAX_PIXELS","4200000",1);
    platform::AppConfig cfg; cfg.title="GENESIS"; cfg.highDpi=true; cfg.graphics="webgl2";
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) {
        app=std::make_unique<World>();
        if (!app->init(d)) { const std::string e="init: "+std::string(d.lastError()); pageFail(e.c_str()); return; }
        EM_ASM({ Module['world'].started(); });
    };
    cb.frame=[](gfx::Device&,double dt) { if (app) app->frame(dt); };
    cb.shutdown=[] { app.reset(); };
    return platform::run(cfg,cb);
}
