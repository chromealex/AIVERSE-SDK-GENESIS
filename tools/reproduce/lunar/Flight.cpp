// One continuous native view, from the orbital GLB to the modelled regolith.
// Inputs affect only the presentation camera. Capture modes take no player input.
#include "WebLocation.h"
#include "CheckFlightTouch.h"
#include "LunarSky.h"
#include "FlightBench.h"
#include "FlightProfile.h"
#include "HUD.h"
#include "Regolith.h"
#include "SitePatch.h"
#include "Sites.h"
#include "Terrain.h"
#include "engine/core/ECS.h"
#include "engine/data/PngWriter.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/SunShadowRigidPose.h"
#include "engine/render/SunShadowCasterPages.h"
#include <utility>

#include <atomic>
#include <cstdlib>
#if defined(__APPLE__)
#include <mach/mach.h>
#include <malloc/malloc.h>
#endif
#include <locale>
#include <sstream>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string_view>

namespace lunar::flight {
namespace fs=std::filesystem;
// Opt-in snapshots at ownership boundaries, including GPU readback. RSS,
// physical footprint and renderer estimates overlap and are never summed.
inline bool profileMemory() {
    static const bool enabled=[] {
        const auto* v=std::getenv("GENESIS_LUNAR_MEMORY");
        return v && std::string_view(v)=="1";
    }();
    return enabled;
}

inline void memorySample(const char* stage) {
#if defined(__APPLE__)
    if (!profileMemory()) return;
    task_vm_info_data_t vm{};
    mach_msg_type_number_t count=TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(),TASK_VM_INFO,reinterpret_cast<task_info_t>(&vm),&count)!=KERN_SUCCESS ||
        count<TASK_VM_INFO_REV1_COUNT) return;
    std::printf("Lunar memory %s footprint=%llu peak=%llu rss=%llu compressed=%llu internal=%llu external=%llu graphics=%llu\n",stage,
                (unsigned long long)vm.phys_footprint,
                (unsigned long long)(count>=TASK_VM_INFO_REV3_COUNT ? vm.ledger_phys_footprint_peak : 0),
                (unsigned long long)vm.resident_size,(unsigned long long)vm.compressed,
                (unsigned long long)vm.internal,(unsigned long long)vm.external,
                (unsigned long long)(count>=TASK_VM_INFO_REV3_COUNT ? vm.ledger_tag_graphics_footprint : 0));
#else
    (void)stage;
#endif
}
enum class Mode { Interactive, Stops, Tour, Still };
struct Options {
    fs::path data,output;
    std::string site;
    Mode mode=Mode::Interactive;
    int first=0,frames=1081,width=1600,height=900;
    double distance=closeM;
    double east=0,glide=0,azimuth=0,tilt=0;
    bool profile=false,horizon=false;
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
        bool haveFrames=false;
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
            else if (flag=="--horizon") horizon=true;
            else if (flag=="--azimuth" && i+1<argc) {
                if (!read(argv[++i],azimuth) || !std::isfinite(azimuth)) return false;
            } else if (flag=="--tilt" && i+1<argc) {
                if (!read(argv[++i],tilt) || !(std::abs(tilt)<=.9)) return false;
            }
            else if (flag=="--glide" && i+1<argc) {
                if (!read(argv[++i],glide)) return false;
            }
            else if (flag=="--no-shadows") shadows=false;
            else if (flag=="--size" && i+2<argc) {
                if (!read(argv[++i],width) || !read(argv[++i],height)) return false;
            } else if (flag=="--frames" && i+1<argc) {
                if (!read(argv[++i],frames)) return false;
                haveFrames=true;
            } else if (mode==Mode::Interactive && i+1<argc) {
                if (flag=="--profile") {
                    if (!read(argv[++i],distance)) return false;
                    mode=Mode::Still;
                    profile=true;
                    continue;
                }
                if (flag=="--tour" && std::string_view(argv[i+1])=="--profile-motion") {
                    ++i;
                    mode=Mode::Tour;
                    profile=true;
                    continue;
                }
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
        if (profile && mode==Mode::Still) {
            if (!haveFrames) frames=90;
            if (frames<60 || frames>120) return false;
        }
        if (profile && (single || checkGround)) return false;
        if (horizon && mode!=Mode::Interactive && (mode!=Mode::Still || distance<2 || distance>40)) return false;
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
    FlightProfile profile;
    Hud hud;
    render::Prisma prisma;
    render::Renderer3D renderer;
    terrain::WorldSurface surface;
    sites::Sites places;
    site::FollowPatch ground;
    regolith::Patch patch;
    gfx::Device* device=nullptr;
    std::ofstream trace;
    int trimmedLevel=-2;
    bool rendererReady=false,postReady=false,surfaceReady=false,patchWanted=false,patchReady=false,sitesReady=false;
    // Keep at most one readback in flight. One state transition per finished
    // image, independent of GPU latency, display frequency or the wall clock.
    enum Status { Idle, Pending, Written, Failed };
    std::atomic<Status> status{Idle};
    int index=0,settle=0,waiting=0,stable=0,lastDepth=-1;
    unsigned lastResident=0;
    bool complete=false,shadowsOn=true;

    bool firstFrame=true,temporal=false;
    void rendererSample(const char* stage) {
        if (!profileMemory()) return;
        memorySample(stage);
        const auto rs=renderer.residentMemoryStats();
        std::printf("Lunar renderer %s textures=%llu buffers=%llu lights=%llu uploads=%llu culling=%llu authored=%llu unknown=%zu\n",
            stage,(unsigned long long)rs.liveTextureKnownBytes,(unsigned long long)rs.liveBufferKnownBytes,
            (unsigned long long)rs.lightSystemKnownBytes,(unsigned long long)rs.persistentUploadKnownBytes,
            (unsigned long long)rs.persistentCullKnownBytes,(unsigned long long)rs.gpuAuthoredKnownBytes,
            rs.unknownTextures+rs.unknownBuffers);
    }
    bool interactive() const { return options.mode==Mode::Interactive; }
    void fail(const char* reason) {
        std::fprintf(stderr,"Lunar flight: %s\n",reason);
        status=Failed;
        platform::requestQuit();
    }

    void init(gfx::Device& dev) {
        device=&dev;
#if defined(_WIN32)
        if (!std::getenv("AIVERSE_PRISMA_JITTER")) _putenv_s("AIVERSE_PRISMA_JITTER","1");
#else
        setenv("AIVERSE_PRISMA_JITTER","1",0);
#endif
        memorySample("platform");
        rendererReady=renderer.init(dev);
        if (!rendererReady) return fail("Renderer3D initialization");
        rendererSample("renderer");
        renderer.setShadowQuality(options.shadows ? render::ShadowQuality::High : render::ShadowQuality::Off);
        shadowsOn=options.shadows;
        rendererSample("shadow");
        postReady=prisma.init(dev);
        if (!postReady) return fail("PRISMA initialization");
        memorySample("prisma");
        if (!hud.init(dev)) return fail("HUD initialization");
        memorySample("hud");
        std::vector<std::string> issues;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[]})"),
                         Json(),&issues);
        prisma.setQuality(render::PrismaQuality::High);
        index=options.first;
        if (!issues.empty() || !prisma.active()) return fail("postprocessing configuration");
        view=ecs.create();
        auto& navigation=ecs.add<Navigation>(view);
        navigation.showDetail=options.detail;
        navigation.horizon=options.horizon;
        navigation.azimuth=options.azimuth;
        navigation.tilt=options.tilt;
        if (navigation.horizon) navigation.set(16);
        // The entire footprint of a terminal still lies inside the patch.
        if (!options.bench && (interactive() || options.horizon || options.position(index)>4 || !options.site.empty())) {
            surfaceReady=surface.init(dev,options.data);
            if (!surfaceReady) return fail("terrain initialization");
            memorySample("surface");
            ecs.add<Body>(ecs.create(),Body{false});
            // Landing sites need the whole-Moon base grid and its height data.
            sitesReady=fs::exists(options.data/"sites.json") && fs::exists(options.data/"v5"/"globe.i16") &&
                       places.init(dev,ecs,options.data);
                       memorySample("sites");
            if (!options.site.empty()) {
                const int at=sitesReady ? places.find(options.site) : -1;
                if (at<0 || !visit(at)) return fail("unknown landing site");
                if (options.checkGround && !ground.checkTrip(dev)) return fail("landing return check");
            }
        }
        if (options.mode!=Mode::Still || (options.distance<=4000 && options.site.empty())) {
            patchWanted=true;
            ecs.add<Body>(ecs.create(),Body{true});
        }
        if (!interactive() && !options.profile) {
            fs::create_directories(options.path(0).parent_path());
            if (options.mode!=Mode::Still) {
                trace.open(options.output/"flight.csv");
                if (!trace) return fail("cannot open capture table");
                trace<<"frame,distanceM,width,height,pitch,yaw,fovY,units,nearM,farM,macro,macro1,macro2,"
                       "macro3,granular3,drawn,nodes,pages,resident,requested,strata,uploadedBytes,triangles,refusals,diskBytes,samplesPerAxis,resolved,budgetLimited,mapLevel,lodMin,lodMax,strataMin,strataMax,macroMin,macroMax,oldWeight,fieldWeight,siteDrawn,globeDrawn\n";
            }
        }
        std::printf("Lunar flight: Renderer3D PRISMA %s\n",
                    dev.info().backend==gfx::Backend::Metal ? "Metal" : "RHI");
    }

    // The modelled regolith at Copernicus and the maps around it.
    bool groundCopernicus() {
        if (surfaceReady && !surface.stream(0,true)) return false;
        if (patchWanted && !patchReady) patchReady=patch.init(*device,surface.ground(),surface.budgeted());
        memorySample("regolith");
        return !patchWanted || patchReady;
    }

    bool visit(int at) {
        // Stop readers of the old height frame before replacing its basis.
        ground.release(*device);
        if (!places.select(ecs,at,terrain::WorldSurface::anchorLatitude(),
                           terrain::WorldSurface::anchorLongitude(),surface.centre())) return false;
        ecs.get<Navigation>(view).recenter();
        prisma.resetMotionHistory();
        memorySample("select");
        if (at>=0) {
            // The close patch borrows regional maps. Release it before
            // changing their owner and allocating the landing ground.
            if (patchReady) { patch.shutdown(*device); patchReady=false; }
            // Real relief around the landing; the globe beneath is lowered so
            // that the patch always covers it.
            auto base=[&](float x,float z){return places.heightAt(x,z);};
            ground.begin(places.carves(),0x51e0u+uint32_t(at),base);
            // The landing rings enter at 110 km. Keep them out of the
            // orbital working set until then, including during a site tour.
            if (options.checkGround || options.mode==Mode::Still || !surface.budgeted())
                ground.update(*device,0,0,true);
            memorySample("landing");
            surface.setFrame(render::mat4::translate({0,-site::SitePatch::sink,0})*places.anchorToSite(),true,
                             terrain::WorldSurface::fromAnchor(places.site()->lat,places.site()->lon),
                             places.site()->lat,places.site()->lon);
        } else {
            surface.setFrame(render::mat4{},false);
        }
        std::printf("Lunar site: %s\n",at>=0 ? places.site()->name.c_str() : "Copernicus");
        std::fflush(stdout);
        return true;
    }

    void capture(gfx::Device& dev) {
        status=Pending;
        dev.captureNextFrame([this,path=options.path(index)](int w,int h,std::vector<uint8_t> pixels) {
            memorySample("readback");
            if (w<=0 || h<=0 || pixels.size()!=size_t(w)*h*4) { status=Failed; return; }
            const auto png=data::pngEncodeRgba8Stored(w,h,pixels);
            memorySample("png");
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
                 <<fieldWeight(nav.distance)<<','<<stats.site<<','<<stats.globe<<'\n';
            trace.flush();
            if (!trace) fail("cannot write capture table");
        }
        if (options.mode!=Mode::Tour || index==0 || index==options.frames-1) {
            const auto memory=prisma.memoryStats();
            const auto pending=prisma.retirementStats();
            std::printf("PRISMA liveBytes=%llu pendingBytes=%llu unknownTextures=%zu samplesPerAxis=%u\n",
                        (unsigned long long)memory.liveKnownBytes,(unsigned long long)pending.knownPendingBytes,
                        memory.unknownTextures,unsigned(prisma.stats().macroRasterSamplesPerAxis));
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

    // The isolated Copernicus still has one finite authored domain: the
    // complete patch and its offscreen stones. A visible STRATA frontier
    // cannot certify the surrounding Moon, even when residency has settled.
    bool finiteStill(const gfx::Device& dev) const {
        return dev.info().backend==gfx::Backend::Metal && options.shadows &&
            options.mode==Mode::Still && !options.horizon && !surfaceReady &&
            !sitesReady && patchReady && patch.uploaded && patch.model &&
            options.distance<=fieldNear && patch.fragments.empty();
    }
    bool requestPatchSun(const gfx::Device& dev,double distance,double units) {
        if (!finiteStill(dev) || temporal || units!=1 || distance>fieldNear) return false;
        // Eager preparation stores all stones in this same immutable model.
        // The flight has a single patch lifetime in this mode. Its opaque
        // material variants differ only in appearance, never in coverage.
        const auto& model=*patch.model;
        render::SunVsmWorldBounds bounds;
        if (!model.vb.valid() || !model.ib.valid() || !model.clips.empty() ||
            !render::sunVsmRigidPoseBounds(model,render::mat4{},model.bindWorld,bounds)) return false;
        for (const auto* materials:{&model.materials,&std::as_const(patch.bare),&std::as_const(patch.appearance)})
            for (const auto& m:*materials)
                if (m.alpha!=render::AlphaMode::Opaque || m.transparent || m.shaderGraph) return false;
        return renderer.setSunVsmSourceBounds(bounds.lo,bounds.hi) &&
            renderer.requestSunVsmLighting(1);
    }
    void reportSun() {
        const auto& s=renderer.sunVsmLightingStats();
        const auto* pages=renderer.sunVsmCasterPages();
        std::printf("Lunar SunVsm requested=%d admitted=%d modelDraws=%llu fallbackDraws=%llu "
                    "complete=%d binding=%d refusal=%d casters=%zu pages=%zu\n",
            int(s.requested),int(s.admitted),(unsigned long long)s.modelDraws,
            (unsigned long long)s.conventionalModelDraws,int(pages && pages->stats().roster.complete),
            int(pages && pages->stats().sampleBindingReady),pages ? int(pages->stats().refusal) : -1,
            pages ? pages->stats().encodedCasters : 0,size_t(pages ? pages->stats().depth.jobsScheduled : 0));
    }

    void frame(gfx::Device& dev,double dt) {
        if (profileMemory()) memorySample("frame");
        if (status==Failed) return fail("initialization or readback");
        if (options.profile && !profile.advance(dev,options.frames-options.first,index,
                                                options.mode==Mode::Tour,options.first)) {
            if (!dev.gpuHealthy()) return fail("profile GPU");
            complete=true;
            return platform::requestQuit();
        }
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
        // Avoid holding the close mesh at orbital distances. The 1 km
        // hysteresis prevents repeated rebuilds across the draw threshold.
        if (!away && patchWanted && !patchReady && nav.distance<=4000 && !groundCopernicus())
            return fail("regolith initialization");
        if (patchReady && nav.distance>5000) { patch.shutdown(*device); patchReady=false; }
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
        // A streamed still must wait for actual residency before readback.
        const bool immediate=options.mode==Mode::Still && !nav.horizon && !surfaceReady && !finiteStill(dev);
        const bool record=!options.profile && !interactive() && status==Idle && (immediate || (settle++>=warmup && settled));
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
        if (interactive() || nav.horizon) {
            nav.place(camera,units,away,[&](double x,double z)->double {
                return away ? places.heightAt(x,z) : patchReady ? patch.height(x,z) : 0.;
            });
        } else if (d<=16) {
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
        // The native GGX shader samples both hemispheres for indirect diffuse
        // and specular light. The inputs are sRGB, whereas the Lambertian
        // bounce estimate uses linear incident sunlight and ground albedo.
        // Fade out before orbital distances where the images carry lighting.
        const float local=float(1-Navigation::blend(d,200,4000));
        const float bounce=local*light.sunIntensity*.42f/std::sqrt(1.f+.42f*.42f+.05f*.05f);
        const auto encode=[](float x) {
            return x<=.0031308f ? 12.92f*x : 1.055f*std::pow(x,1.f/2.4f)-.055f;
        };
        // Faint secondary light from relief and hardware. Keep horizontal
        // receivers near black and allow vertical faces to reflect the soil.
        const float fill=encode((away ? .014f : .006f)*bounce);
        light.skyColor={fill,fill,fill};
        light.groundColor={encode(.080f*bounce),encode(.076f*bounce),encode(.072f*bounce)};
        light.fogColor={};
        light.fogDensity=0;
        // A roll-free view may see vacuum beyond the curved lunar limb
        // even while its upper ray points below the local horizontal.
        const double altitude=std::max(0.,double(camera.eye().y)/units);
        const double dip=std::acos(1737400./(1737400.+altitude));
        const double corner=std::atan(std::tan(.5*camera.fovY)*std::hypot(1.,double(w)/h));
        const bool seesSky=nav.horizon || camera.pitch<=dip+corner;
        // Canonical PRISMA temporal resolve owns jitter and history on
        // sky views. Preserve MACRO spatial supersampling on downward shots.
        const bool wantTemporal=seesSky && !options.single;
        if (temporal!=wantTemporal) {
            temporal=wantTemporal;
            std::vector<std::string> issues;
            prisma.configure(Json::parse(temporal ? R"({"hdr":"on","effects":[
                {"type":"temporalResolve","historyWeight":0.86,"jitterPixels":0.5,"minQuality":"high"},
                {"type":"fxaa"}]})" : R"({"hdr":"on","effects":[]})"),Json(),&issues);
            if (!issues.empty()) return fail("temporal configuration");
        }
        const double latitude=away ? places.site()->lat : terrain::WorldSurface::anchorLatitude();
        prisma.setPhysicalSky(lunarSky(latitude,units,seesSky));
        if (firstFrame) std::printf("Lunar physical sky enabled=%d stars=%d vacuum=1\n",
            int(prisma.physicalSky().enabled),int(prisma.physicalSky().stars));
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
        // Under the low Sun the 4 m tall descent module can cast a shadow
        // almost 10 m east. Include the up-sun caster, even on offset views.
        const float height=away ? 4.5f*float(units) : 0.f;
        const float top=std::max(.35f*reach,height);
        const float extension=height/light.sunDir.y;
        renderer.setShadowBounds(camera.target+render::float3{-reach-extension,-reach,-reach},
                                 camera.target+render::float3{reach,top,reach+extension*light.sunDir.z});
        renderer.setShadowPrecision(pad,pad,pad,1.35f,3.0f);
        if (surfaceReady) {
            // Captures wait for the maps, so a frame never depends on timing.
            if (!surface.stream(d,!interactive() && !options.profile)) return fail("Copernicus maps");
            if (firstFrame) memorySample("maps");
            if (!surface.setCamera(camera,w,h,d,nav.horizon)) return fail("streaming terrain");
            if (firstFrame) memorySample("camera");
            if (patchReady && !away && surface.budgeted()) patch.refreshCharts(surface.ground());
        }
        const int axis=options.single ? 1 : (!interactive() && !options.profile && d<=7 ? 4 : 2);
        // 8 Mi samples allow 4x per axis at 960x540 and 2x at full HD.
        // Retain the native quality floor for larger outputs where possible.
        const uint64_t budget=std::min<uint64_t>(render::macro::maxRasterSampleBudget,
            std::max<uint64_t>(8ull<<20,4ull*w*h));
        prisma.setMacroRasterSampling(axis,surface.budgeted() ? budget : render::macro::maxRasterSampleBudget);
        const auto [rw,rh]=prisma.renderSizeForOutput(w,h);
        if (away && d<=110000 && !ground.ready()) ground.update(dev,0,0,true);
        if (patchReady && !away && !patch.updateFragments(dev,d,camera.fovY,h,axis))
            return fail("lunar fragments");
#if defined(__APPLE__)
        // Return decoder scratch pages at residency changes, outside steady frames.
        const int active=(surfaceReady ? surface.stats().mapLevel : -1)
            + (away && ground.ready() ? 32 : 0) + (patchReady ? 64 : 0);
        if (firstFrame || trimmedLevel!=active) {
            malloc_zone_pressure_relief(nullptr,0);
            trimmedLevel=active;
        }
#endif
        if (finiteStill(dev)) {
            renderer.setModelInstancingEnabled(false);
            renderer.setModelMultiDrawEnabled(false);
            renderer.setGpuAuthoredDrawEnabled(false);
            renderer.setModelLodEnabled(false);
        }
        renderer.beginScene(temporal ? prisma.jitteredCamera(camera,rw,rh) : camera,rw,rh);
        const bool requestedSun=requestPatchSun(dev,d,units);
        if (firstFrame) rendererSample("beginScene");
        ecs.each<Body>([&](Entity id,const Body& body) {
            if (body.local && d<=4000 && !away) {
                const auto& map=surface.stats();
                const bool field=d>fieldNear && d<fieldFar;
                const float gain=terrain::WorldSurface::gain(d);
                patch.draw(renderer,id.packed(),nav.showDetail && units>=1,float(units),
                           d>=fieldFar ? map.mapLevel : -1,gain,1,0,
                           lunar::regolith::resolveGrains(d,camera.fovY,h));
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
            if (!body.local && (d>4 || away || nav.horizon)) surface.draw(renderer,d,id.packed());
        });
        bool siteDrawn=false;
        if (away) {
            {
                const auto eye=camera.eye();
                if (d<=1500) ground.update(*device,float(eye.x/units),float(eye.z/units),!options.profile && options.mode==Mode::Still);
            }
            siteDrawn=ground.draw(renderer,1ull<<40,float(units),nav.showDetail && d<=120,d,surface);
            places.draw(ecs,renderer,float(units),d);
        }
        gfx::PassDesc pass;
        pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        pass.clearColor[3]=1;
        // This is a scene setting. Transparent map draws must not reset it
        // after the grain pass. Individual draws use material overrides for OFF.
        renderer.setMacroAutoDetail(nav.showDetail && units==1);
        renderer.render(pass,&prisma);
        if (firstFrame || record) rendererSample("render");
        if (firstFrame || record || (requestedSun && profileMemory())) reportSun();
        renderer.resolvePrisma();
        // Drain completed sun depth targets after zoom/quality transitions.
        // Leave in-flight targets on the engine's retirement queue.
        if (renderer.pendingTargetRetirements()) (void)renderer.collectRetiredTargets();
        if (renderer.pendingProgramRetirements()) (void)renderer.collectRetiredPrograms();
        if (prisma.pendingTargetRetirements()) (void)prisma.collectRetiredTargets();
        if (record || (options.profile && firstFrame))
            std::printf("Lunar sky=%d taa=%d jitter=%d\n",int(prisma.stats().physicalSkyEncoded),
                int(prisma.stats().temporalResolved),int(prisma.stats().temporalJittered));
        if (firstFrame || record) rendererSample("resolve");
        firstFrame=false;
        terrain::Stats stats{};
        if (d>4 || away || nav.horizon) stats=surface.stats();
        stats.site=siteDrawn;
        const auto& tiers=renderer.macroDetailDraws();
        for (int i=1;i<=3;++i) if (tiers[i]) stats.macro.add(i);
        const auto surfaceLabel=stats.site ? "LOD SITE" :
            !away && d<=fieldNear ? "LOD LOCAL" : stats.lod.label("LOD");
        hud.draw(w,h,surfaceLabel,stats.depth.label("STRATA"),stats.macro.label("MACRO"));
        if (record) report(nav,camera,units,w,h,stats);
        if (options.profile) profile.record(dev,d,prisma.stats().macroRasterSamplesPerAxis);
    }

    void shutdown() {
        if (device) profile.stop(*device);
        pilot.cancel();
        memorySample("shutdown");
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
            verifyWebLocation();
            verifyFlightTouch();
            if (lunar::regolith::resolveGrains(16,1.2,540) || lunar::regolith::resolveGrains(2,.54,4096) ||
                lunar::regolith::resolveGrains(.65,.54,540) || !lunar::regolith::resolveGrains(.02,.54,540))
                throw std::runtime_error("lunar grain footprint");
            std::puts("Lunar camera tests passed");
            return 0;
        }
        if (!app.options.parse(argc,argv)) {
            std::fprintf(stderr,"usage: genesis_lunar_flight DATA [--capture DIR | --tour DIR --frames N [--start I] | "
                                "--still metres frame.png | --profile metres [--frames 60..120] | --tour --profile-motion [--frames N]] [--v2-pitch] [--off] [--bench] [--east metres] [--site ID] [--horizon] [--azimuth radians] [--tilt radians] [--check-ground] [--single-sample] [--no-shadows] [--size W H]\n");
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
