// One continuous native view, from the orbital GLB to the modelled regolith.
// Inputs affect only the presentation camera. Capture modes take no player input.
#include "FlightCamera.h"
#include "FlightBench.h"
#include "HUD.h"
#include "Regolith.h"
#include "SitePatch.h"
#include "Sites.h"
#include "Terrain.h"
#include "engine/core/ECS.h"
#include "engine/data/PngWriter.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"

#include <atomic>
#include <locale>
#include <sstream>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string_view>

namespace lunar::flight {
namespace fs=std::filesystem;
enum class Mode { Interactive, Stops, Tour, Still };
struct Options {
    fs::path data,output;
    std::string site;
    Mode mode=Mode::Interactive;
    int first=0,frames=1081,width=1600,height=900;
    double distance=closeM;
    double east=0,glide=0;
    bool checkGround=false,originalPitch=false,bench=false,single=false,detail=true,shadows=true;
    int count() const {
        if (mode==Mode::Stops) return int(stops.size())+1;
        return mode==Mode::Tour ? frames : 1;
    }
    double position(int index) const {
        if (mode==Mode::Stops) return stops[std::min(size_t(index),stops.size()-1)];
        if (mode==Mode::Still) return distance;
        if (index==0) return orbitM;
        if (index==frames-1) return glide>0 ? 9. : closeM;
        const double t=double(index)/(frames-1);
        if (glide>0) {
            // Down to the Moon above a point `glide` metres from the craft,
            // then low over the surface to the craft.
            constexpr double land=.62,high=110,low=9,pi=3.141592653589793;
            auto ease=[&](double x) { return .5-.5*std::cos(pi*std::clamp(x,0.,1.)); };
            if (t<=land) return orbitM*std::exp(std::log(high/orbitM)*ease(t/land));
            return high*std::exp(std::log(low/high)*ease((t-land)/(1-land)));
        }
        // Cosine ramps on logarithmic speed bring the camera gently to rest.
        constexpr double ramp=.06, pi=3.141592653589793;
        const double x=std::min(t,1-t);
        const double h=(x<ramp ? .5*(x-ramp/pi*std::sin(pi*x/ramp)) : x-.5*ramp)/(1-ramp);
        return orbitM*std::exp(std::log(closeM/orbitM)*(t<.5 ? h : 1-h));
    }
    double eastAt(int index) const {
        if (glide<=0) return east;
        const double t=double(index)/(frames-1),land=.62;
        if (t<=land) return glide;
        const double x=std::clamp((t-land)/(.6*(1-land)),0.,1.);
        return glide*(1-x*x*(3-2*x));
    }
    fs::path path(int index) const {
        if (mode==Mode::Still) return output;
        char name[32];
        std::snprintf(name,sizeof name,mode==Mode::Stops ? "%02d.png" : "%05d.png",index);
        return output/name;
    }
    bool parse(int argc,char** argv) {
        if (argc<2) return false;
        data=fs::absolute(argv[1]);
        auto read=[](const char* text,auto& out) {
            std::istringstream s(text);
            s.imbue(std::locale::classic());
            return (s>>out) && s.eof();
        };
        for (int i=2;i<argc;++i) {
            std::string_view flag=argv[i];
            if (flag=="--bench") bench=true;
            else if (flag=="--check-ground") checkGround=true;
            else if (flag=="--east" && i+1<argc) {
                if (!read(argv[++i],east)) return false;
            } else if (flag=="--v2-pitch") originalPitch=true;
            else if (flag=="--single-sample") single=true;
            else if (flag=="--start" && i+1<argc) {
                if (!read(argv[++i],first)) return false;
            } else if (flag=="--off") detail=false;
            else if (flag=="--site" && i+1<argc) site=argv[++i];
            else if (flag=="--glide" && i+1<argc) {
                if (!read(argv[++i],glide)) return false;
            }
            else if (flag=="--no-shadows") shadows=false;
            else if (flag=="--size" && i+2<argc) {
                if (!read(argv[++i],width) || !read(argv[++i],height)) return false;
            } else if (flag=="--frames" && i+1<argc) {
                if (!read(argv[++i],frames)) return false;
            } else if (mode==Mode::Interactive && i+1<argc) {
                if (flag=="--capture") mode=Mode::Stops;
                else if (flag=="--tour") mode=Mode::Tour;
                else if (flag=="--still" && i+2<argc) {
                    if (!read(argv[++i],distance)) return false;
                    mode=Mode::Still;
                } else return false;
                output=fs::absolute(argv[++i]);
                if (mode==Mode::Still && output.extension()!=".png") return false;
            } else return false;
        }
        // Keep the entire footprint inside the patch on the final approach.
        return (!bench || mode==Mode::Interactive) &&
               (!checkGround || (mode==Mode::Still && !site.empty())) &&
               (east==0 || (mode==Mode::Stops && !site.empty() && std::abs(east)<=100) ||
                (mode==Mode::Still && ((distance>=30000 && std::abs(east)<=12000) ||
                   (!site.empty() && std::abs(east)<=100 && distance>=2)))) &&
               (glide==0 || (mode==Mode::Tour && !site.empty() && glide<=2000)) &&
               first>=0 && first<frames && (!first || mode==Mode::Tour) && frames>=2 && frames<=100000 && distance>=closeM && distance<=orbitM &&
               width>=320 && width<=4096 && height>=180 && height<=4096 &&
               width>=height && width<=2*height && fs::is_directory(data);
    }
};

struct Body { bool local; };
struct Flight {
    Options options;
    World ecs;
    Entity view;
    Pilot pilot;
    FlightBench benchmark;
    Hud hud;
    render::Prisma prisma;
    render::Renderer3D renderer;
    terrain::WorldSurface surface;
    sites::Sites places;
    site::FollowPatch ground;
    regolith::Patch patch;
    gfx::Device* device=nullptr;
    std::ofstream trace;
    bool rendererReady=false,postReady=false,surfaceReady=false,patchWanted=false,patchReady=false,sitesReady=false;
    // Keep at most one readback in flight. One state transition per finished
    // image, independent of GPU latency, display frequency or the wall clock.
    enum Status { Idle, Pending, Written, Failed };
    std::atomic<Status> status{Idle};
    int index=0,settle=0,waiting=0,stable=0,lastDepth=-1;
    unsigned lastResident=0;
    bool complete=false,shadowsOn=true;

    bool interactive() const { return options.mode==Mode::Interactive; }
    void fail(const char* reason) {
        std::fprintf(stderr,"Lunar flight: %s\n",reason);
        status=Failed;
        platform::requestQuit();
    }

    void init(gfx::Device& dev) {
        device=&dev;
        rendererReady=renderer.init(dev);
        if (!rendererReady) return fail("Renderer3D initialization");
        renderer.setShadowQuality(options.shadows ? render::ShadowQuality::High : render::ShadowQuality::Off);
        shadowsOn=options.shadows;
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA initialization");
        if (!hud.init(dev)) return fail("HUD initialization");
        std::vector<std::string> issues;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[]})"),
                         Json(),&issues);
        prisma.setQuality(render::PrismaQuality::High);
        index=options.first;
        if (!issues.empty() || !prisma.active()) return fail("postprocessing configuration");
        view=ecs.create();
        ecs.add<Navigation>(view).showDetail=options.detail;
        // The entire footprint of a terminal still lies inside the patch.
        if (!options.bench && (interactive() || options.position(index)>4 || !options.site.empty())) {
            surfaceReady=surface.init(dev,options.data);
            if (!surfaceReady) return fail("terrain initialization");
            ecs.add<Body>(ecs.create(),Body{false});
            // Landing sites need the whole-Moon base grid and its height data.
            sitesReady=fs::exists(options.data/"sites.json") && fs::exists(options.data/"v5"/"globe.i16") &&
                       places.init(dev,ecs,options.data);
            if (!options.site.empty()) {
                const int at=sitesReady ? places.find(options.site) : -1;
                if (at<0 || !visit(at)) return fail("unknown landing site");
                if (options.checkGround && !ground.checkTrip(dev)) return fail("landing return check");
            }
        }
        if (options.mode!=Mode::Still || (options.distance<=4000 && options.site.empty())) {
            patchWanted=true;
            if (places.active()<0 && !groundCopernicus()) return fail("regolith initialization");
            ecs.add<Body>(ecs.create(),Body{true});
        }
        if (!interactive()) {
            fs::create_directories(options.path(0).parent_path());
            if (options.mode!=Mode::Still) {
                trace.open(options.output/"flight.csv");
                if (!trace) return fail("cannot open capture table");
                trace<<"frame,distanceM,width,height,pitch,yaw,fovY,units,nearM,farM,macro,macro1,macro2,"
                       "macro3,granular3,drawn,nodes,pages,resident,requested,strata,uploadedBytes,triangles,refusals,diskBytes,samplesPerAxis,resolved,budgetLimited,mapLevel,lodMin,lodMax,strataMin,strataMax,macroMin,macroMax,oldWeight,fieldWeight,siteDrawn\n";
            }
        }
        std::printf("Lunar flight: Renderer3D PRISMA %s\n",
                    dev.info().backend==gfx::Backend::Metal ? "Metal" : "RHI");
    }

    // The modelled regolith at Copernicus and the maps around it.
    bool groundCopernicus() {
        if (surfaceReady && !surface.stream(0,true)) return false;
        if (patchWanted && !patchReady) patchReady=patch.init(*device,surface.ground());
        return !patchWanted || patchReady;
    }

    bool visit(int at) {
        // Stop readers of the old height frame before replacing its basis.
        ground.release(*device);
        if (!places.select(ecs,at,terrain::WorldSurface::anchorLatitude(),
                           terrain::WorldSurface::anchorLongitude(),surface.centre())) return false;
        if (at>=0) {
            // Real relief around the landing; the globe beneath is lowered so
            // that the patch always covers it.
            auto base=[&](float x,float z){return places.heightAt(x,z);};
            ground.begin(places.carves(),0x51e0u+uint32_t(at),base);
            ground.update(*device,0,0,true);   // the first pair is built around the landing
            surface.setFrame(render::mat4::translate({0,-site::SitePatch::sink,0})*places.anchorToSite(),true,
                             terrain::WorldSurface::fromAnchor(places.site()->lat,places.site()->lon));
            // The patch borrows the region's maps, which may now go away.
            if (patchReady) { patch.shutdown(*device); patchReady=false; }
        } else {
            surface.setFrame(render::mat4{},false);
            if (!groundCopernicus()) return false;
        }
        std::printf("Lunar site: %s\n",at>=0 ? places.site()->name.c_str() : "Copernicus");
        std::fflush(stdout);
        return true;
    }

    void capture(gfx::Device& dev) {
        status=Pending;
        dev.captureNextFrame([this,path=options.path(index)](int w,int h,std::vector<uint8_t> pixels) {
            if (w<=0 || h<=0 || pixels.size()!=size_t(w)*h*4) { status=Failed; return; }
            const auto png=data::pngEncodeRgba8Stored(w,h,pixels);
            std::ofstream out(path,std::ios::binary);
            out.write(reinterpret_cast<const char*>(png.data()),std::streamsize(png.size()));
            out.close();
            status=out ? Written : Failed;
        });
    }

    void report(const Navigation& nav,const render::Camera3D& c,double units,int w,int h,const terrain::Stats& stats) {
        const auto& tiers=renderer.macroDetailDraws();
        const auto& granular=renderer.macroGranularDetailDraws();
        const auto& bad=renderer.macroRefusals();
        uint64_t refusals=0;
        for (const auto& pair:bad) refusals+=pair.second;

        if (trace.is_open()) {
            trace<<std::setprecision(12)<<index<<','<<nav.distance<<','<<w<<','<<h<<','<<c.pitch<<','
                 <<c.yaw<<','<<c.fovY<<','<<units<<','<<c.zNear/units<<','<<c.zFar/units<<','
                 <<nav.showDetail<<','<<tiers[1]<<','<<tiers[2]<<','<<tiers[3]<<','<<granular[3]<<','
                 <<stats.drawn<<','<<stats.nodes<<','<<stats.pages<<','<<stats.resident<<','
                 <<stats.requested<<','<<stats.strata<<','<<stats.uploadedBytes<<','<<stats.triangles<<','
                 <<refusals<<','<<stats.diskBytes<<','<<prisma.stats().macroRasterSamplesPerAxis<<','
                 <<prisma.stats().macroRasterResolved<<','<<prisma.stats().macroRasterBudgetLimited<<','<<stats.mapLevel<<','
                 <<stats.lod.lo<<','<<stats.lod.hi<<','<<stats.depth.lo<<','<<stats.depth.hi<<','
                 <<stats.macro.lo<<','<<stats.macro.hi<<','<<stats.oldWeight<<','
                 <<fieldWeight(nav.distance)<<','<<stats.site<<'\n';
            trace.flush();
            if (!trace) fail("cannot write capture table");
        }
        if (options.mode!=Mode::Tour || index==0 || index==options.frames-1) {
            std::printf("Frame %d d=%.6g m MACRO %llu/%llu/%llu grains3=%llu pages=%u strata=%d\n",
                        index,nav.distance,(unsigned long long)tiers[1],(unsigned long long)tiers[2],
                        (unsigned long long)tiers[3],(unsigned long long)granular[3],stats.resident,int(stats.strata));
            for (const auto& [reason,n]:bad)
                std::printf("MACRO refusal: %s (%llu)\n",reason.c_str(),(unsigned long long)n);
            std::fflush(stdout);
        }
    }

    // The landing map hands over to the MACRO grains across one octave,
    // the same span as each step between nested maps.
    static constexpr double fieldNear=4,fieldFar=8;
    static float fieldWeight(double d) {
        if (d>=fieldFar) return 1;
        if (d<=fieldNear) return 0;
        return float(std::clamp(Navigation::blend(d,fieldNear,fieldFar),.001,.985));
    }

    void frame(gfx::Device& dev,double dt) {
        if (status==Failed) return fail("initialization or readback");
        if (status==Written) {
            status=Idle;
            waiting=settle=stable=0;
            if (++index==options.count()) { complete=true; return platform::requestQuit(); }
        }
        if (status==Pending && ++waiting>600) return fail("readback timed out");
        auto& nav=ecs.get<Navigation>(view);
        if (options.bench) {
            if (!benchmark.advance(options,nav,prisma)) return platform::requestQuit();
        } else if (interactive()) {
            if (!pilot.update(nav,std::clamp(dt,0.,.10))) return platform::requestQuit();
        } else {
            nav.set(options.position(index));
            nav.showDetail=options.detail && !(options.mode==Mode::Stops && index==int(stops.size()));
        }
        if (nav.siteStep && sitesReady) {
            // Cycle through the landings and back to Copernicus (-1).
            const int n=places.count()+1;
            const int next=((places.active()+1+nav.siteStep)%n+n)%n-1;
            nav.siteStep=0;
            if (!visit(next)) return fail("landing site placement");
        }
        nav.siteStep=0;
        const bool away=places.active()>=0;
        // The base grid is 1.9 km per cell: stop a few metres above a site.
        if (away) { nav.goal=std::max(nav.goal,2.); nav.distance=std::max(nav.distance,2.); }
        const int w=dev.framebufferWidth(),h=dev.framebufferHeight();
        const int warmup=options.mode==Mode::Tour && index>options.first ? 1 : 10;
        // STRATA refines one hierarchy level per frame. A still waits until the
        // streamed frontier stops changing: on a busy machine the pages arrive
        // late, and the coarsest globe is a flat grey.
        bool settled=true;
        // A tour waits for it on every frame too: a frame taken while the
        // frontier is still refining shows other detail than its neighbours
        // and reads as a one-frame flash in the film.
        const bool tour=options.mode==Mode::Tour;
        if (surfaceReady && !interactive()) {
            const auto& t=surface.stats();
            stable=(t.depth.hi==lastDepth && t.resident==lastResident) ? stable+1 : 0;
            lastDepth=t.depth.hi;
            lastResident=t.resident;
            settled=stable>=(tour ? 3 : 12) || settle>=(tour ? 90 : 600);
        }
        const bool record=!interactive() && status==Idle && settle++>=warmup && settled;
        if (record) capture(dev);
        const double d=nav.distance;
        const double units=terrain::WorldSurface::units(d);
        auto camera=nav.camera(units);
        // Lift the orbit over the measured north-facing escarpment.
        // The two logarithmic ramps have zero speed at their endpoints.
        if (!options.originalPitch) {
            const double arc=Navigation::blend(d,950,4200)*(1-Navigation::blend(d,11600,38600));
            camera.pitch=float(std::min(1.52,camera.pitch+.38*arc));
        }
        camera.target.x=float(options.eastAt(index)*units);
        // Keep an interactive low orbit above local relief on the approach.
        if (d<=16) {
            const auto eye=camera.eye();
            const double ground=away ? 0 : patch.height(eye.x,eye.z);
            if (eye.y<ground+.07*d)
                camera.pitch=float(std::asin(std::clamp(ground/d+.07,0.,.999)));
        }
        auto& light=renderer.lighting;
        light.sunDir={-1,.42f,.05f};
        light.sunColor={1.f,.994f,.985f};
        // Smooth manual exposure into the dark regolith. The incoming
        // direction in the tangent frame stays fixed over the whole flight.
        light.sunIntensity=float(1.03+.70*(1-Navigation::blend(d,16,600)));
        light.skyColor={.014f,.014f,.016f};
        light.groundColor={.006f,.006f,.007f};
        light.fogColor={};
        light.fogDensity=0;
        {   // The Moon has no air: PRISMA's physical sky with scattering off is a
            // black sky with stars and the sun's disk, and a sharp horizon.
            render::PhysicalSkySettings sky;
            // A roll-free down-looking camera cannot see the sky when its
            // top ray is well below the horizon. PRISMA can then resolve
            // supersampled terrain without the physical sky pass.
            const bool groundOnly=d<=120 && camera.pitch-.5f*camera.fovY>.25f;
            sky.enabled=!groundOnly;
            sky.clouds=false;
            sky.godRays=false;
            sky.rayleigh=0;
            sky.mie=0;
            sky.haze=0;
            sky.moon=false;
            sky.stars=false;
            sky.starBrightness=.6f;
            sky.starDensity=.6f;
            sky.milkyWay=.12f;
            sky.groundAlbedo={.11f,.105f,.10f};
            sky.nightGlow=0;
            sky.planetRadius=1737400;
            sky.atmosphereHeight=1000;
            sky.rayleighHeight=1;
            sky.mieHeight=1;
            prisma.setPhysicalSky(sky);
        }
        light.shadowSoftness=std::clamp(float(d*units*.0004),.00001f,.05f);
        light.srgbModels=true;
        // Fit a single shadow map to the visible neighbourhood in scaled
        // scene coordinates. The default five-unit tall-object allowance
        // would erase millimetre shadows at the end of the descent.
        // Beyond ~120 km the shadow map spans hundreds of kilometres and the
        // tucked edges of the nested region meshes cast long false wedges;
        // the orbital maps already carry the terrain's own shadows there.
        const bool sunShadows=options.shadows && d<=120000;
        if (sunShadows!=shadowsOn) {
            renderer.setShadowQuality(sunShadows ? render::ShadowQuality::High : render::ShadowQuality::Off);
            shadowsOn=sunShadows;
        }
        const float reach=camera.distance*1.25f;
        const float pad=std::clamp(.05f*reach,.01f,10.f);
        renderer.setShadowBounds({-reach,-reach,-reach},{reach,.35f*reach,reach});
        renderer.setShadowPrecision(pad,pad,pad,1.35f,3.0f);
        if (surfaceReady) {
            // Captures wait for the maps, so a frame never depends on timing.
            if (!surface.stream(d,!interactive())) return fail("Copernicus maps");
            surface.setCamera(camera,w,h);
        }
        const int axis=options.single ? 1 : (!interactive() && d<=7 ? 4 : 2);
        prisma.setMacroRasterSampling(axis);
        const auto [rw,rh]=prisma.renderSizeForOutput(w,h);
        renderer.beginScene(camera,rw,rh);
        ecs.each<Body>([&](Entity id,const Body& body) {
            if (body.local && d<=4000 && !away) {
                const auto& map=surface.stats();
                const bool field=d>fieldNear && d<fieldFar;
                const float gain=terrain::WorldSurface::gain(d);
                patch.draw(renderer,id.packed(),nav.showDetail && units>=1,float(units),
                           d>=fieldFar ? map.mapLevel : -1,gain);
                // Layer the maps over the grains so that the result equals
                // f*(old*coarser+(1-old)*finer)+(1-f)*grains. Without the
                // grains (f=1) this is the usual nested map cross-fade.
                const float f=field ? fieldWeight(d) : 1,old=map.oldWeight;
                if (field)
                    patch.draw(renderer,id.packed(),false,float(units),map.mapLevel,
                               gain,f*(1-old)/(1-f*old));
                if (d>fieldNear && old>0)
                    patch.draw(renderer,id.packed(),false,float(units),map.mapLevel-1,gain,f*old,
                               field ? 2e-5f : 0);
            }
            if (!body.local && (d>4 || away)) surface.draw(renderer,d,id.packed());
        });
        bool siteDrawn=false;
        if (away) {
            {
                const auto eye=camera.eye();
                if (d<=1500) ground.update(*device,float(eye.x/units),float(eye.z/units),options.mode==Mode::Still);
            }
            siteDrawn=ground.draw(renderer,1ull<<40,float(units),nav.showDetail && d<=120,d);
            places.draw(ecs,renderer,float(units),d);
        }
        gfx::PassDesc pass;
        pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        pass.clearColor[3]=1;
        // This is a scene setting. Transparent map draws must not reset it
        // after the grain pass. Individual draws use material overrides for OFF.
        renderer.setMacroAutoDetail(nav.showDetail && units==1);
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
        terrain::Stats stats{};
        if (d>4 || away) stats=surface.stats();
        stats.site=siteDrawn;
        const auto& tiers=renderer.macroDetailDraws();
        for (int i=1;i<=3;++i) if (tiers[i]) stats.macro.add(i);
        const auto surfaceLabel=stats.site ? "LOD SITE" :
            !away && d<=fieldNear ? "LOD LOCAL" : stats.lod.label("LOD");
        hud.draw(w,h,surfaceLabel,stats.depth.label("STRATA"),stats.macro.label("MACRO"));
        if (record) report(nav,camera,units,w,h,stats);
    }

    void shutdown() {
        pilot.cancel();
        if (device) hud.shutdown(*device);
        if (sitesReady) places.shutdown();
        if (device) ground.release(*device);
        if (patchReady) patch.shutdown(*device);
        if (surfaceReady) surface.shutdown(*device);
        if (device) shared::Library::get().shutdown(*device);
        if (postReady) prisma.shutdown();
        if (rendererReady) renderer.shutdown();
    }
};
} // namespace lunar::flight

int aiverseMain(int argc,char** argv) {
    using namespace lunar::flight;
    static Flight app;
    try {
        if (argc==2 && std::string_view(argv[1])=="--test") {
            verifyCamera();
            std::puts("Lunar camera tests passed");
            return 0;
        }
        if (!app.options.parse(argc,argv)) {
            std::fprintf(stderr,"usage: genesis_lunar_flight DATA [--capture DIR | --tour DIR --frames N [--start I] | "
                                "--still metres frame.png] [--v2-pitch] [--off] [--bench] [--east metres] [--site ID] [--check-ground] [--single-sample] [--no-shadows] [--size W H]\n");
            return 2;
        }
    } catch (const std::exception&) {
        std::fprintf(stderr,"Lunar flight: invalid arguments or camera check failure\n");
        return 2;
    }
    platform::AppConfig cfg;
    cfg.title="GENESIS lunar flight";
    cfg.width=app.options.width;
    cfg.height=app.options.height;
    cfg.keepAspect=true;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& dev) {
        try { app.init(dev); } catch (const std::exception&) { app.fail("surface initialization"); }
    };
    cb.frame=[](gfx::Device& dev,double dt) { app.frame(dev,dt); };
    cb.event=[](const platform::Event& event) { if (app.interactive()) app.pilot.event(event); };
    cb.shutdown=[] { app.shutdown(); };
    const int code=platform::run(cfg,cb);
    if (code) return code;
    return app.status!=Flight::Failed && (app.interactive() || app.complete) ? 0 : 1;
}
