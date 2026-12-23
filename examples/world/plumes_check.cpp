// Stills of eruptions on a headless GLES 3 context: the ground of a moon and the layer Plumes.h over it, as World.cpp draws them.
//   genesis_plumes_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_LAT SUN_LON [WIDTH HEIGHT SECONDS]
// BODY: a folder of examples/solar with globe/. PITCH: degrees above the horizon. The Sun stands over SUN_LAT, SUN_LON.
// PLUME=id of planet/Plumes.h: LAT LON are degrees from the plume and the azimuth of the eye, PITCH and HEADING are counted from it, SUN_LAT
// is the Sun's height over the plume and SUN_LON its side: 0 behind the plume, 180 behind the eye.
// In the environment: FOV=36 degrees; LAMP=1 the searchlight; PHONE=1; NONE=1 without the layer; UP=1 the height counts from the
// radius and not from the ground; MOUTH=n: LAT LON are metres east and north of geyser n of Enceladus; RING=1 the E ring round an unseen Saturn; SHEETS=folder: tiles are kept there and used again; TIME=n: what the layer costs, mean of n frames.
#include "CloudAir.h"
#include "Ground.h"
#include "Plumes.h"
#include "engine/data/Json.h"
#include "engine/render/Prisma.h"
#include "Sheet.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <zlib.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace pl=genesis::planet;
namespace render=aiverse::render;
using gw::Vec;
// Worker.cpp, built beside this file.
extern "C" {
struct Incoming { std::vector<std::uint8_t> relief; pl::Picture pictures[3]; };      // as there
Incoming* world_maps(int, int, int, int, int, int, int);
std::uint8_t* world_maps_at(Incoming*, int);
int world_open(const char*, int, int, int, Incoming*);
}
extern "C" const gw::Sheet* world_sheet(int, int, int, int, int);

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
        const int r=inflate(&z,Z_NO_FLUSH);
        if (r!=Z_OK) break;
        if (!z.avail_out) out.resize(out.size()*2);
    }
    out.resize(z.total_out); inflateEnd(&z); return out;
}
static const std::uint8_t* bytes(const std::string& s) { return reinterpret_cast<const std::uint8_t*>(s.data()); }

// main() is the platform's, it calls this.
// The maps as the page packs them. p: width, height and pixels (RGBA) of life, ground, clouds and color.
static Incoming* packed(const std::string& relief, const std::intptr_t* p) {
    const int which[3]={0,1,3}; const auto side=[&](int k, int e) { return int(p[3*which[k]+e]); };
    auto* m=world_maps(int(relief.size()),side(0,0),side(0,1),side(1,0),side(1,1),side(2,0),side(2,1)); std::memcpy(world_maps_at(m,0),relief.data(),relief.size());
    for (int k=0;k<3;++k) {
        const auto* c=reinterpret_cast<const std::uint8_t*>(p[3*which[k]+2]); if (!c) continue;
        const int w=side(k,0), h=side(k,1); auto* to=world_maps_at(m,k+1); const bool tones=k==2 && !m->pictures[2].tones.tone.empty();
        for (std::size_t i=0;i<std::size_t(w)*std::size_t(h);++i) { const auto* a=c+i*4; if (tones) to[i]=std::uint8_t(.299*a[0]+.587*a[1]+.114*a[2]+.5); else for (int e=0;e<3;++e) to[i*3+e]=a[e]; }
        if (tones) for (int y=0, n=0;y<h;y+=2) for (int x=0;x<w;x+=2, n+=2) {
            double s[3]{}; for (int q=0;q<4;++q) { const auto* a=c+(std::size_t(y+q/2)*std::size_t(w)+std::size_t(x+q%2))*4; for (int e=0;e<3;++e) s[e]+=a[e]*.25; }
            auto* hue=world_maps_at(m,4); hue[n]=std::uint8_t(std::min(255.,-.168736*s[0]-.331264*s[1]+.5*s[2]+128.5)); hue[n+1]=std::uint8_t(std::min(255.,.5*s[0]-.418688*s[1]-.081312*s[2]+128.5));
        }
    }
    return m;
}
int aiverseMain(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_plumes_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_LAT SUN_LON [WIDTH HEIGHT SECONDS]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const std::filesystem::path body(argv[1]);
    std::intptr_t p[12]{};
    const auto folder=body/"globe"; const auto json0=file(folder/"globe.json"), relief=inflated(file(folder/"height.bin"));
    const auto load=[&](const char* name, std::intptr_t* q) { int w=0, h=0, n=0; auto* d=stbi_load((folder/name).c_str(),&w,&h,&n,4); q[0]=d ? w : 0; q[1]=d ? h : 0; q[2]=reinterpret_cast<std::intptr_t>(d); };
    const char* names[]={"life.jpg","ground.jpg","clouds.jpg","color.jpg"}; for (int i=0;i<4;++i) load(names[i],p+3*i);
    const int side=int(aiverse::Json::parse(json0)["width"].toDouble()), at=world_open(json0.data(),int(json0.size()),side,side/2,packed(relief,p));
    if (at<0) { std::fprintf(stderr,"no such body\n"); return 1; }
    const auto pic=[&](int i) { return pl::Picture{int(p[3*i]),int(p[3*i+1]),reinterpret_cast<const std::uint8_t*>(p[3*i+2])}; };
    const auto own=pl::open({json0,side,side/2,bytes(relief),pic(0),pic(1),pic(2),pic(3)}); const auto& surface=*own;
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; };
    const double alt=std::atof(argv[5]), rad=pl::kPi/180, pitch=std::atof(argv[6])*rad, heading=std::atof(argv[7])*rad; const bool ring=std::getenv("RING")!=nullptr; const double R=ring ? 60268e3 : surface.radius();
    Vec up=pl::direction(std::atof(argv[3]),std::atof(argv[4]));
    if (std::getenv("MOUTH")) { const auto& j=pl::jetsOfEnceladus()[std::size_t(env("MOUTH",0))]; const auto a=pl::standing(j.at); up=pl::normalize(j.at+a.east*(std::atof(argv[3])/R)+a.north*(std::atof(argv[4])/R));
        std::printf("geyser at %.3f %.3f\n",pl::latitude(j.at),pl::longitude(j.at)); }
    double turnTo=0, tipTo=0; Vec star=pl::direction(std::atof(argv[8]),std::atof(argv[9]));
    if (const char* id=std::getenv("PLUME")) for (const auto& q:pl::kPlumes) if (body.filename().string()==q.body && std::string(id)==q.id) {
        const auto a=pl::standing(pl::direction(q.lat,q.lon)); const Vec away=pl::leaning(a,std::atof(argv[3]),std::atof(argv[4]));
        up=away; const auto e=pl::standing(up); const Vec look=pl::normalize(a.up*(R+(alt<q.tall*.3 ? surface.height(a.up,2) : q.tall*.35))-up*(R+surface.height(up,2)+alt));
        turnTo=std::atan2(pl::dot(look,e.east),pl::dot(look,e.north)); tipTo=std::asin(pl::dot(look,up));
        const Vec over=pl::normalize(look-a.up*pl::dot(look,a.up)), side=pl::cross(a.up,over); const double h=std::atof(argv[8])*rad, z=std::atof(argv[9])*rad; star=a.up*std::sin(h)+(over*std::cos(z)+side*std::sin(z))*std::cos(h); }
    const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up);
    const double floor=std::getenv("UP") || ring ? 0 : surface.height(up,.02);

    namespace gfx=aiverse::gfx;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    render::Renderer3D renderer; render::Prisma prisma; gw::Ground ground; gw::CloudAir sheets; gw::Macro macro;
    gw::Ground::View v; auto& f=v.frame;
    gw::Plumes plumes([&](int, Vec d, double& h) { return gw::Ground::Floor{&v,v.frame.eye,v.frame.unit,1}.height(d,surface.radius(),h) || (h=surface.height(d,2),true); },std::getenv("PHONE")!=nullptr,[&] { renderer.bindCustomSunFrame(); });
    f.width=argc>11 ? std::atoi(argv[10]) : 960; f.height=argc>11 ? std::atoi(argv[11]) : 540;
    dev->beginFrame(f.width,f.height);
    if (!renderer.init(*dev) || !prisma.init(*dev) || !ground.init(*dev) || !plumes.init(*dev) || !sheets.init(*dev)) { std::fprintf(stderr,"init: %s %s\n",plumes.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    prisma.configure(aiverse::Json::parse(R"({"hdr":"on","effects":[{"type":"smaa","threshold":0.065,"searchSteps":16}]})"),aiverse::Json());
    prisma.setQuality(render::PrismaQuality::High); renderer.setShadowMapSize(2048);

    f.radius=R; f.altitude=alt; f.seconds=argc>12 ? std::atof(argv[12]) : 40; f.unit=std::clamp(alt*.2,.002,3e5)/gw::kNear; f.dt=1/60.f;
    f.eye=up*(R+floor+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    const auto turn=render::quat::axisAngle({0,1,0},float(-heading-turnTo))*render::quat::axisAngle({1,0,0},float(pitch+tipTo));
    f.camera.setPose({0,0,0},turn); f.camera.fovY=float(env("FOV",36)*rad); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    f.sun=f.toSceneAxis(star); f.sunColor={.85f,.84f,.82f};
    f.pixels=std::asin(R/std::max(R+floor+alt,R*1.0001))/(f.camera.fovY/(argc>11 ? std::atof(argv[11]) : 540));
    if (std::getenv("LAMP")) { const auto w=turn.rotate({0,0,-1}); f.torch.colour={.85f,.84f,.80f}; f.torch.at={.1f,-.1f,0}; f.torch.to=w; f.torch.rim=.94f; f.torch.full=.985f; f.torch.reach=float(env("LAMP",40)); }
    const auto lens=gw::Lens::of(f);
    gw::AirModel air; air.rayleighPermille=air.miePermille=0;
    v.air.airy=false;
    sheets.set(air,R); sheets.prepare(*dev,f,lens);
    v.air.sheets=&sheets; v.air.block=sheets.block(); auto& b=v.air.block;
    b.sun={f.sunColor.x*float(pl::kPi),f.sunColor.y*float(pl::kPi),f.sunColor.z*float(pl::kPi),0};
    b.size={float(R),float(R)+1,1,1}; f.torch.pack(b.torch,[](render::float3 q) { return q; });
    b.ozone.w=1; b.eye={0,float(R+floor+alt),0,float(floor+alt)}; b.to={f.sun.x,f.sun.y,f.sun.z,.0046f};

    render::float3 planes[4];
    { const auto x=turn.rotate({1,0,0}), y=turn.rotate({0,1,0}), z=turn.rotate({0,0,-1}); const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height);
      planes[0]=normalize(x+z*tw); planes[1]=normalize(x*-1.f+z*tw); planes[2]=normalize(y+z*th); planes[3]=normalize(y*-1.f+z*th); }
    const double pixel=2*lens.wide[1]/f.height;
    const auto clock=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    const double t0=clock(); int tiles=0;
    const auto sheet=[&](const gw::Ground::Key& k) -> const gw::Sheet* {
        const char* keep=std::getenv("SHEETS"); if (!keep) return world_sheet(at,k.face,k.level,k.x,k.y);
        static gw::Sheet kept; const std::string name=std::string(keep)+"/"+body.filename().string()+"-"+std::to_string(k.face)+"-"+std::to_string(k.level)+"-"+std::to_string(k.x)+"-"+std::to_string(k.y);
        if (std::ifstream in(name,std::ios::binary); in && in.read(reinterpret_cast<char*>(&kept),sizeof kept)) return &kept;
        const auto* s=world_sheet(at,k.face,k.level,k.x,k.y); std::ofstream(name,std::ios::binary).write(reinterpret_cast<const char*>(s),sizeof *s); return s; };
    for (int i=0;i<40 && !ring;++i) {
        ground.begin(100+i*20); ground.choose(f,pixel,planes,false,v);
        if (ground.wishes.empty()) break;
        for (const auto& w : ground.wishes) { ground.take(*dev,w.key,*sheet(w.key)); ++tiles; }
    }
    ground.begin(1e4); ground.choose(f,pixel,planes,false,v);
    const double t1=clock();
    const std::string id=ring ? "saturn" : body.filename().string(); plumes.add(0,id); plumes.instant(true); if (id=="triton" && !std::getenv("NOGAS")) { const double t=clock(); std::vector<gw::Want> list; plumes.prepare(*dev,f); plumes.wants(list); for (const auto& w:list) { std::vector<std::uint8_t> b; gw::growTape(surface,w.tile,b); plumes.give(*dev,0,w.tile,b.data(),b.size()); } std::printf("gas %.1f s\n",clock()-t); } plumes.possible(true); if (id=="saturn") f.pixels=1000;
    // The depth of the ground at half the size, as groundPass() of the viewer.
    { gfx::TextureDesc t; t.width=f.width/2; t.height=f.height/2; t.filter=gfx::Filter::Nearest; t.renderTarget=true; t.format=gfx::PixelFormat::Depth; f.groundDepth=dev->createTexture(t); t.format=gfx::PixelFormat::RGBA16F; const auto sheet=dev->createTexture(t); t.format=gfx::PixelFormat::RGBA8; const auto marks=dev->createTexture(t);
      gfx::RenderTargetPassDesc q; q.colorCount=2; q.colors[0].texture=sheet; q.colors[0].clearColor[3]=60000; q.colors[1].texture=marks; q.depth.texture=f.groundDepth; dev->beginRenderTargets(q);
      if (!ring) ground.sheet(*dev,v,f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view(),false); dev->endPass(); }
    plumes.prepare(*dev,f);
    renderer.lighting.sunDir=f.sun; renderer.lighting.sunIntensity=f.sunColor.x;
    const double reach=std::clamp(alt*2.6,1.5,60000.); const bool shadows=!ring && alt<150000 && f.sun.y>-.02f;
    renderer.setShadowQuality(shadows ? render::ShadowQuality::Medium : render::ShadowQuality::Off);
    { render::float3 mid{0,float(-alt/f.unit),0}; const auto z=turn.rotate({0,0,-1}); if (z.y<-.05f) { mid=z*std::min(float(alt/f.unit)/-z.y,float(reach*.7/f.unit)); mid.y=float(-alt/f.unit); }
      const float s=float(reach/f.unit); renderer.setShadowBounds(mid-render::float3{s,s*.35f,s},mid+render::float3{s,s*.35f,s}); }
    gfx::TextureDesc t; t.width=f.width; t.height=f.height; t.renderTarget=true; t.format=gfx::PixelFormat::RGBA8; const auto shot=dev->createTexture(t);
    const auto draw=[&](bool layer) {
        if (layer) plumes.prepare(*dev,f);
        renderer.beginScene(f.camera,f.width,f.height);
        if (shadows) renderer.drawCustomShadow([&](gfx::Device& d) { ground.cast(d,v,renderer.lightViewProj(),reach*3); f.sunClip=renderer.lightViewProj(); });
        if (!ring) renderer.drawCustomOpaque([&](gfx::Device& d) { ground.draw(d,renderer,v,macro,.6/pixel,0,nullptr); });
        renderer.drawCustom([&](gfx::Device& d) { renderer.bindCustomSunFrame(); if (layer) plumes.blend(d,f); });
        gfx::PassDesc pass; pass.colorTarget=shot; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        renderer.render(pass,&prisma); renderer.resolvePrisma(); dev->endPass(); };
    const double t2=clock(); draw(!std::getenv("NONE"));
    if (const int n=int(env("TIME",0)); n>0) { double t[2]; for (int k=0;k<2;++k) { const double b=clock(); for (int i=0;i<n;++i) { draw(k==1); glFinish(); } t[k]=(clock()-b)/n; } std::printf("%s: without %.0f ms, the layer %.0f ms\n",argv[2],t[0]*1000,(t[1]-t[0])*1000); }
    bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s: %d sheets %.1f s; %d bodies of dust, inside %.2f, ready %.2f; frame %.1f s %s\n",argv[2],tiles,t1-t0,plumes.drawn(),plumes.inside(),plumes.ready(),clock()-t2,(std::string(dev->lastError())+plumes.error()).c_str());
    return saved ? 0 : 1;
}
