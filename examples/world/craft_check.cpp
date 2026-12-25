// A still of a craft on its ground on a headless GLES 3 context, with the light of the viewer: World.cpp in one thread, near one craft.
//   genesis_craft_check GLOBE_DIR BODY CRAFT_ID OUT.jpg DISTANCE HEIGHT AZIMUTH SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT]
// GLOBE_DIR: what genesis_globe writes, or a folder of the site's atlas/<planet>/globe. BODY: the name of examples/craft/<BODY>.json.
// DISTANCE, HEIGHT: metres from the middle of the craft. Environment: GI=0 no bounced light, AO=0 no shade in corners, MACRO=0 bare
// ground, MODEL=file another GLB, FRAMES=n frames of the temporal filter, CACHE=folder for ground tiles, DUMP=file the scene for tools/world/craft_reference.py (Blender).
#include "Craft.h"
#include "Ground.h"
#include "Macro.h"
#include "Finish.h"
#include "engine/data/Json.h"
#include "engine/render/Prisma.h"
#include "Worker.cpp"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <webp/decode.h>
#include <zlib.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace pl=genesis::planet;
namespace render=aiverse::render;
namespace gfx=aiverse::gfx;
using gw::Vec;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static std::string file(const std::filesystem::path& p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }
static std::string inflated(const std::string& in) {
    std::string out(in.size()*4+1024,'\0'); z_stream z{}; inflateInit(&z);
    z.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(in.data())); z.avail_in=uInt(in.size());
    for (;;) {
        z.next_out=reinterpret_cast<Bytef*>(out.data())+z.total_out; z.avail_out=uInt(out.size()-z.total_out);
        if (inflate(&z,Z_NO_FLUSH)!=Z_OK) break;
        if (!z.avail_out) out.resize(out.size()*2);
    }
    out.resize(z.total_out); inflateEnd(&z); return out;
}
static bool on(const char* name) { const char* v=std::getenv(name); return !v || std::string(v)!="0"; }

int aiverseMain(int argc, char** argv) {
    if (argc<10) { std::fprintf(stderr,"genesis_craft_check GLOBE_DIR BODY CRAFT_ID OUT.jpg DISTANCE HEIGHT AZIMUTH SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const std::filesystem::path body(argv[1]), here="examples";
    std::intptr_t p[12]{};
    const char* names[]={"life.jpg","ground.jpg","clouds.jpg","color.jpg"};
    for (int i=0;i<4;++i) { int w=0, h=0, n=0; auto* d=stbi_load((body/names[i]).c_str(),&w,&h,&n,4); p[3*i]=d ? w : 0; p[3*i+1]=d ? h : 0; p[3*i+2]=reinterpret_cast<std::intptr_t>(d); }
    const auto text=file(body/"globe.json"), relief=inflated(file(body/"height.bin")); const auto globe=aiverse::Json::parse(text);
    const int wide=int(globe["width"].toDouble()), at=world_open(text.data(),int(text.size()),wide,wide/2,reinterpret_cast<const std::uint8_t*>(relief.data()),p);
    if (at<0) { std::fprintf(stderr,"no such body\n"); return 1; }
    const auto& surface=*bodies[std::size_t(at)];
    const double rad=pl::kPi/180, away=std::atof(argv[5]), high=std::atof(argv[6]), from=std::atof(argv[7])*rad, sunUp=std::atof(argv[8])*rad, sunAt=std::atof(argv[9])*rad, R=surface.radius();
    const auto ground3=globe["ground"]["soil"]; const render::float3 soil{float(ground3[std::size_t(0)].toDouble()),float(ground3[1].toDouble()),float(ground3[2].toDouble())};

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    render::Renderer3D renderer; render::Prisma prisma; gw::Ground ground; gw::CloudAir sheets; gw::Macro macro; gw::Finish look;
    gw::Craft craft([&](const std::string& n) { return std::filesystem::exists(here/"craft"/n) ? 1 : -1; },
        [&](const std::string& n, std::string& out) { const char* model=std::getenv("MODEL"); out=file(model && n.starts_with("models/") ? std::filesystem::path(model) : here/"craft"/n); return !out.empty(); },
        [&](int, Vec d, double step) { return surface.height(d,step); }, [](int, double, Vec v) { return v; });
    gw::Ground::View v; auto& f=v.frame;
    f.width=argc>11 ? std::atoi(argv[10]) : 960; f.height=argc>11 ? std::atoi(argv[11]) : 600;
    dev->beginFrame(f.width,f.height);
    if (!renderer.init(*dev) || !prisma.init(*dev) || !ground.init(*dev) || !sheets.init(*dev) || !craft.init(*dev)) { std::fprintf(stderr,"init: %s\n",std::string(dev->lastError()).c_str()); return 1; }
    prisma.setQuality(render::PrismaQuality::High); renderer.setShadowMapSize(2048);
    craft.add(0,R,0,file(here/"craft"/(std::string(argv[2])+".json")),false,false);
    if (!on("GI")) craft.bounce(0); else craft.bounce(1e5);
    if (on("MACRO")) for (const auto& n:macro.add(0,text,file(here/"world/materials/layers.json"))) {
        std::uint8_t* s[2]; for (int k=0;k<2;++k) { int w=0, h=0; const auto b=file(here/"world/materials"/(n+(k ? "_look.webp" : "_form.webp"))); s[k]=WebPDecodeRGBA(reinterpret_cast<const std::uint8_t*>(b.data()),b.size(),&w,&h); }
        if (s[0] && s[1]) macro.give(*dev,0,n,s[0],s[1]);
        WebPFree(s[0]); WebPFree(s[1]);
    }

    gw::Craft::Place spot;
    if (!craft.place(0,argv[3],0,spot)) { std::fprintf(stderr,"no such craft\n"); return 1; }
    craft.aim(0,argv[3]);
    const Vec up=pl::normalize(spot.at), north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up);
    const Vec middle=spot.at+up*(spot.size*.36), eye=middle+(east*std::sin(from)+north*std::cos(from))*away+up*high;
    const Vec over=pl::normalize(eye); const double floor=surface.height(over,.02), altitude=pl::length(eye)-R-floor;
    f.radius=R; f.altitude=altitude; f.pixels=1e5; f.dt=1/60.f; f.eye=eye;
    { const Vec n=pl::normalize(Vec{0,1,0}-over*over.y); f.turn[0]=pl::cross(n,over); f.turn[1]=over; f.turn[2]=n*-1.0; }
    f.unit=std::max(std::min(altitude,away-spot.size*.55)*.2,.002)/gw::kNear;
    const auto look3=render::normalize(f.toScene(middle));
    const float pitch=std::asin(look3.y), yaw=std::atan2(-look3.x,-look3.z);
    const auto turn=render::quat::axisAngle({0,1,0},yaw)*render::quat::axisAngle({1,0,0},pitch);
    f.camera.setPose({0,0,0},turn); f.camera.fovY=.62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.camera.distance=1;
    const Vec sun=up*std::sin(sunUp)+(east*std::sin(sunAt)+north*std::cos(sunAt))*std::cos(sunUp);
    f.sun=f.toSceneAxis(sun);
    { const double grey=.2126*soil.x+.7152*soil.y+.0722*soil.z, open=std::clamp(std::pow(.2/(std::max(grey,.03)*std::max(std::sin(sunUp),.07)),.75),1.,5.); const float w=float(open*.85); f.sunColor={w,w*.985f,w*.96f}; }

    const auto lens=gw::Lens::of(f); gw::AirModel air; const auto& a=globe["air"];
    v.air.airy=a["rayleighPermille"].isNumber() || a["miePermille"].isNumber();
    air.rayleighPermille=a["rayleighPermille"].toDouble(0); air.rayleighHeightM=a["rayleighHeightM"].toDouble(8000); air.miePermille=a["miePermille"].toDouble(0); air.mieHeightM=a["mieHeightM"].toDouble(1200);
    for (std::size_t i=0;i<3;++i) air.mieTint[i]=a["mieTint"][i].toDouble(1000);
    air.ozone=a["ozone"].boolean();
    sheets.set(air,R); sheets.prepare(*dev,f,lens);
    v.air.sheets=&sheets; v.air.block=sheets.block(); auto& b=v.air.block;
    b.sun={f.sunColor.x*float(pl::kPi),f.sunColor.y*float(pl::kPi),f.sunColor.z*float(pl::kPi),0};
    if (!v.air.airy) b.size={float(R),float(R)+1,1,1};
    b.ozone.w=1; b.eye={0,float(pl::length(eye)),0,float(altitude)}; b.to={f.sun.x,f.sun.y,f.sun.z,.0031f};

    render::float3 planes[4];
    { const auto x=turn.rotate({1,0,0}), y=turn.rotate({0,1,0}), z=turn.rotate({0,0,-1}); const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height);
      planes[0]=normalize(x+z*tw); planes[1]=normalize(x*-1.f+z*tw); planes[2]=normalize(y+z*th); planes[3]=normalize(y*-1.f+z*th); }
    const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
    const auto clock=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    const double t0=clock();
    for (int i=0;i<40;++i) {
        ground.begin(100+i*20); ground.choose(f,pixel,planes,false,v);
        if (ground.wishes.empty()) break;
        for (const auto& w : ground.wishes) {
            // The ground takes most of the time and is the same for every picture of a series: CACHE=folder keeps its tiles.
            static gw::Sheet kept; const char* cache=std::getenv("CACHE");
            const auto name=cache ? std::filesystem::path(cache)/(std::to_string(w.key.face)+"_"+std::to_string(w.key.level)+"_"+std::to_string(w.key.x)+"_"+std::to_string(w.key.y)) : std::filesystem::path();
            if (cache) if (const auto old=file(name); old.size()==sizeof kept) { std::memcpy(&kept,old.data(),sizeof kept); ground.take(*dev,w.key,kept); continue; }
            const auto& made=*world_sheet(at,w.key.face,w.key.level,w.key.x,w.key.y); ground.take(*dev,w.key,made);
            if (cache) std::ofstream(name,std::ios::binary).write(reinterpret_cast<const char*>(&made),sizeof made);
        }
    }
    for (int i=0;i<200 && on("MACRO") && !ground.warm(*dev,false);++i) {}
    ground.begin(1e4); ground.choose(f,pixel,planes,false,v);
    const double t1=clock();

    gfx::TextureDesc t; t.width=f.width; t.height=f.height; t.renderTarget=true; t.format=gfx::PixelFormat::RGBA8; const auto shot=dev->createTexture(t);
    const int frames=std::getenv("FRAMES") ? std::atoi(std::getenv("FRAMES")) : 12;
    std::string trouble; double last=0; bool saved=false;
    for (int i=0;i<frames+3;++i) {
        const double begun=clock();
        if (i) dev->beginFrame(f.width,f.height);
        f.seconds=1e4+i; look.set(prisma,{.history=.9f,.unit=f.unit,.reach=away,.corners=on("AO")});
        renderer.lighting=render::Lighting{}; renderer.lighting.fogDensity=0; renderer.lighting.sunDir=f.sun; renderer.lighting.sunIntensity=f.sunColor.x;
        const double reach=std::clamp(altitude*2.6,1.5,60000.); renderer.setShadowQuality(render::ShadowQuality::Medium);
        { render::float3 mid{0,float(-altitude/f.unit),0}; const auto z=turn.rotate({0,0,-1}); if (z.y<-.05f) { mid=z*std::min(float(altitude/f.unit)/-z.y,float(reach*.7/f.unit)); mid.y=float(-altitude/f.unit); }
          const float s=float(reach/f.unit); renderer.setShadowBounds(mid-render::float3{s,s*.35f,s},mid+render::float3{s,s*.35f,s}); }
        craft.under(0,v.air.block,v.air.airy,soil); craft.light(renderer,f);
        const auto camera=prisma.jitteredCamera(f.camera,f.width,f.height); auto still=f.camera; f.camera=camera;
        renderer.beginScene(camera,f.width,f.height);
        craft.submit(renderer,f);
        renderer.drawCustomShadow([&](gfx::Device& d) { ground.cast(d,v,renderer.lightViewProj(),reach*3); });
        renderer.drawCustomOpaque([&](gfx::Device& d) { ground.draw(d,renderer,v,macro,.6/pixel,0,nullptr); });
        gfx::PassDesc pass; pass.colorTarget=shot; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=.05f;
        renderer.render(pass,&prisma); renderer.resolvePrisma(); dev->endPass(); f.camera=still;
        if (i==frames+2) dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[4],w,h,4,out.data(),93); });
        dev->endFrame(); if (trouble.empty()) trouble=renderer.modelError(); last=clock()-begun;
    }
    const auto& l=renderer.lighting;
    std::printf("%s: ground %.1f s, frame %.2f s, craft ready %.2f, sun %.3f %.3f %.3f sky %.3f %.3f %.3f ground %.3f %.3f %.3f (authored) %s %s\n",argv[4],t1-t0,last,craft.ready(),l.sunColor.x,l.sunColor.y,l.sunColor.z,l.skyColor.x,l.skyColor.y,l.skyColor.z,l.groundColor.x,l.groundColor.y,l.groundColor.z,trouble.c_str(),std::string(dev->lastError()).c_str());
    if (const char* to=std::getenv("DUMP")) {
        // Everything in metres from the eye, axes of the scene: x east, y up, z south.
        std::ofstream o(to); o.precision(9);
        const auto put=[&](const char* name, Vec x) { o<<'"'<<name<<"\":["<<pl::dot(f.turn[0],x)<<','<<pl::dot(f.turn[1],x)<<','<<pl::dot(f.turn[2],x)<<"],"; };
        craft.place(0,argv[3],0,spot);
        o<<"{\"width\":"<<f.width<<",\"height\":"<<f.height<<",\"fovY\":"<<f.camera.fovY<<','; put("at",spot.at-eye); put("x",spot.x); put("y",spot.y); put("z",spot.z); put("look",middle-eye); put("sun",sun);
        gw::Daylight day; const auto g=day.at(v.air.block,v.air.airy,f.sunColor,std::sin(sunUp));
        o<<"\"sunLight\":["<<g.sun.x<<','<<g.sun.y<<','<<g.sun.z<<"],\"skyLight\":["<<g.sky.x<<','<<g.sky.y<<','<<g.sky.z<<"],\"soil\":["<<soil.x<<','<<soil.y<<','<<soil.z<<"],\"ground\":[";
        constexpr int n=241;    // knots of a square around the craft, denser near it
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto far=[&](int k) { const double q=2.*k/(n-1)-1; return q*(.12+.88*q*q)*60; };
            const Vec d=pl::normalize(spot.at+east*far(i)+north*far(j)), x=d*(R+surface.height(d,.02))-eye;
            o<<(i || j ? "," : "")<<pl::dot(f.turn[0],x)<<','<<pl::dot(f.turn[1],x)<<','<<pl::dot(f.turn[2],x);
        }
        o<<"]}";
    }
    return saved ? 0 : 1;
}
