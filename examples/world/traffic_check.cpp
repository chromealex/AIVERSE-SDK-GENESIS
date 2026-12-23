// Stills of the layer of trains and airliners over the real ground of a globe, on a headless GLES 3 context.
//   genesis_traffic_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [LENS]]
// BODY: a folder written by genesis_globe. In the environment: SNAP=aircraft.bin (tools/traffic/aircraft.py; the moment is that of the snapshot),
// PLANE="TYPE METRES AZIMUTH ELEVATION" the eye beside the first airliner of that type, RAIL="HEADING ASIDE" a double line through the place,
// METRO=1 or TRAM=1 of another kind, WAIT=seconds the trains have run at least, NEAR=metres to the train waited for.
#include "Heaven.h"
#include "Traffic.h"
#include "engine/data/Json.h"
#include "engine/render/Prisma.h"
#include "Worker.cpp"
#include <EGL/egl.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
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
    std::string out(in.size()*4+1024,'\0'); z_stream z{}; inflateInit(&z); z.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(in.data())); z.avail_in=uInt(in.size());
    for (;;) { z.next_out=reinterpret_cast<Bytef*>(out.data())+z.total_out; z.avail_out=uInt(out.size()-z.total_out); if (inflate(&z,Z_NO_FLUSH)!=Z_OK) break; if (!z.avail_out) out.resize(out.size()*2); }
    out.resize(z.total_out); inflateEnd(&z); return out;
}
static const std::uint8_t* bytes(const std::string& s) { return reinterpret_cast<const std::uint8_t*>(s.data()); }

// main() is the platform's, it calls this.
int aiverseMain(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_traffic_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [LENS]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const std::filesystem::path body(argv[1]); std::intptr_t p[12]{};
    const auto picture=[&](const char* name, std::intptr_t* q) { int w=0, h=0, n=0; auto* d=stbi_load((body/name).c_str(),&w,&h,&n,4); q[0]=d ? w : 0; q[1]=d ? h : 0; q[2]=reinterpret_cast<std::intptr_t>(d); };
    const auto json=file(body/"globe.json"), relief=inflated(file(body/"height.bin")); const char* names[]={"life.jpg","ground.jpg","clouds.jpg","color.jpg"}; for (int i=0;i<4;++i) picture(names[i],p+3*i);
    const auto globe=aiverse::Json::parse(json); const int wide=int(globe["width"].toDouble()), at=world_open(json.data(),int(json.size()),wide,wide/2,bytes(relief),p);
    if (at<0) { std::fprintf(stderr,"no such body\n"); return 1; }
    const auto& surface=*bodies[std::size_t(at)]; const double R=surface.radius(), rad=pl::kPi/180;
    const auto floorAt=[&](Vec v) { return std::max(surface.height(v,.5),surface.sea()); };
    double lat=std::atof(argv[3]), lon=std::atof(argv[4]), alt=std::atof(argv[5]), pitch=std::atof(argv[6])*rad, heading=std::atof(argv[7])*rad; const double high=std::atof(argv[8])*rad;

    double wait=std::getenv("WAIT") ? std::atof(std::getenv("WAIT")) : std::getenv("RAIL") ? 5.5 : 1.5;
    gw::Air air; gw::CloudAir sheets; const std::filesystem::path dir="examples/world/traffic";
    gw::Traffic traffic(0,[&](const std::string& n) { return std::filesystem::exists(dir/n) ? 1 : -1; },[&](const std::string& n, std::string& out) { out=file(dir/n); return !out.empty(); },[&](int, Vec v) { return floorAt(v); },[&](int) { return &air; });
    double now=1.8e9; traffic.clock=[&] { return now; };
    if (const char* s=std::getenv("SNAP")) { const auto b=file(s); std::uint32_t t=0; if (b.size()>16) std::memcpy(&t,b.data()+12,4); now=t+20.; if (!traffic.snapshot(bytes(b),b.size())) { std::fprintf(stderr,"no snapshot\n"); return 1; } }
    Vec up=pl::direction(lat,lon), eye=up*(R+floorAt(up)+alt);
    if (const char* s=std::getenv("PLANE")) {
        char type[8]{}; double far=80, az=130, el=5; std::sscanf(s,"%7s %lf %lf %lf",type,&far,&az,&el); bool any=false;
        for (const auto& f:traffic.flights.all) if (f.type==type && !f.fixes[0].ground && f.fixes[0].altitude>(std::getenv("LOW") ? 700 : 9000) && f.fixes[0].altitude<(std::getenv("LOW") ? 1500 : 14000)) {
            const auto o=gw::Flights::place(f,now+wait,R); const Vec c=o.up*(R+o.altitude), left=pl::cross(o.up,o.ahead); const double a=az*rad, e=el*rad;
            const Vec v=(o.ahead*std::cos(a)-left*std::sin(a))*std::cos(e)+o.up*std::sin(e); eye=c+v*far; up=pl::normalize(eye); alt=pl::length(eye)-R-floorAt(up);
            const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up), look=v*-1; pitch=std::asin(pl::dot(look,up)); heading=std::atan2(pl::dot(look,east),pl::dot(look,north)); std::printf("%s ",traffic.card(f).c_str()); any=true; break;
        }
        if (!any) { std::fprintf(stderr,"no airliner of that type\n"); return 1; }
    }
    const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up);
    struct Line { std::vector<Vec> line; int way=genesis::town::Rail; bool metro=false, siding=false, tunnel=false; };
    if (const char* s=std::getenv("RAIL")) {
        double to=90, aside=0; std::sscanf(s,"%lf %lf",&to,&aside); const Vec a=north*std::cos(to*rad)+east*std::sin(to*rad), b=pl::cross(a,up); int tile=0;
        for (double x=-12000;x<12000;x+=1000) { std::vector<Line> l; for (double q:{0.,4.2}) { Line r; r.way=std::getenv("TRAM") ? genesis::town::Tram : genesis::town::Rail; r.metro=std::getenv("METRO")!=nullptr; for (double k=0;k<=1000;k+=25) { const Vec v=pl::normalize(up+(a*(x+k)+b*(aside+q+60*std::sin((x+k)/500)))*(1/R)); double h=0; for (double e:{-60.,-30.,0.,30.,60.}) h+=floorAt(pl::normalize(v+a*(e/R)))*.2; r.line.push_back(v*(R+std::max(h,floorAt(v))+.6)); } l.push_back(r); } traffic.rails(14,++tile,1,l); }
    }

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); render::Renderer3D renderer; render::Prisma prisma; gw::Ground ground; gw::Ground::View v; auto& f=v.frame;
    f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540; dev->beginFrame(f.width,f.height);
    if (!renderer.init(*dev) || !prisma.init(*dev) || !ground.init(*dev) || !sheets.init(*dev) || !traffic.init(*dev)) { std::fprintf(stderr,"init: %s %s\n",traffic.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    prisma.configure(aiverse::Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.12,"threshold":1.6},{"type":"smaa","threshold":0.065,"searchSteps":16}]})"),aiverse::Json()); prisma.setQuality(render::PrismaQuality::High); renderer.setShadowMapSize(2048);

    double near=alt; if (const char* s=std::getenv("PLANE")) { char t[8]; double d=80; std::sscanf(s,"%7s %lf",t,&d); near=std::min(alt,d*.4); }
    f.radius=R; f.altitude=alt; f.pixels=1e5; f.unit=std::clamp(near*.2,.002,2e5)/gw::kNear; f.dt=1/60.f; f.eye=eye; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    const auto turn=render::quat::axisAngle({0,1,0},float(-heading))*render::quat::axisAngle({1,0,0},float(pitch));
    f.camera.setPose({0,0,0},turn); f.camera.fovY=argc>11 ? float(std::atof(argv[11])) : .62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double to=heading+1.9; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high)); f.sunColor={.85f,.84f,.82f};
    const auto lens=gw::Lens::of(f); gw::AirModel model; sheets.set(model,R); sheets.prepare(*dev,f,lens);
    air.airy=true; air.sheets=&sheets; air.block=sheets.block(); auto& b=air.block; b.sun={f.sunColor.x*float(pl::kPi),f.sunColor.y*float(pl::kPi),f.sunColor.z*float(pl::kPi),0};
    b.ozone.w=1; b.eye={0,float(pl::length(eye)),0,float(pl::length(eye)-R)}; b.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; v.air=air;

    render::float3 planes[4]; const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1});
    { const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height); planes[0]=normalize(cx+cz*tw); planes[1]=normalize(cx*-1.f+cz*tw); planes[2]=normalize(cy+cz*th); planes[3]=normalize(cy*-1.f+cz*th); }
    const double pixel=2*lens.wide[1]/f.height;
    for (int i=0;i<40;++i) { ground.begin(100+i*20); ground.choose(f,pixel,planes,surface.sea()>-1e9,v); if (ground.wishes.empty()) break; for (const auto& w:ground.wishes) ground.take(*dev,w.key,*world_sheet(at,w.key.face,w.key.level,w.key.x,w.key.y)); }
    ground.begin(1e4); ground.choose(f,pixel,planes,surface.sea()>-1e9,v);
    double most=0, sum=0; int frames=0;
    for (double t=0;t<wait;t+=.05) {
        // Till the head of a train is before the eye.
        for (double w=t;std::getenv("RAIL") && t>=5 && t<5.05 && w<900;w+=.05) {
            bool here=false; for (const auto& q:traffic.trains.all) here|=pl::dot(q.here-eye,east*double(cz.x)+up*double(cz.y)-north*double(cz.z))>10 && pl::length(q.here-eye)<alt+std::atof(std::getenv("NEAR") ? std::getenv("NEAR") : "60");
            if (here) break; traffic.trains.step(.05,eye,9000,[](Vec,double) { return false; });
        }
        now+=.05; f.seconds=t; const auto a=std::chrono::steady_clock::now(); traffic.prepare(*dev,f); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count(); if (t>1) { most=std::max(most,ms); sum+=ms; ++frames; } }
    renderer.lighting.sunDir=f.sun; renderer.lighting.sunIntensity=f.sunColor.x; const double reach=std::clamp(near*2.6,1.5,60000.); renderer.setShadowQuality(render::ShadowQuality::Medium);
    { render::float3 mid=std::getenv("PLANE") ? cz*float(near*2.5/f.unit) : render::float3{0,float(-alt/f.unit),0}; if (!std::getenv("PLANE") && cz.y<-.05f) { mid=cz*std::min(float(alt/f.unit)/-cz.y,float(reach*.7/f.unit)); mid.y=float(-alt/f.unit); }
      const float s=float(reach/f.unit); renderer.setShadowBounds(mid-render::float3{s,s*.35f,s},mid+render::float3{s,s*.35f,s}); }
    gfx::TextureDesc t; t.width=f.width; t.height=f.height; t.renderTarget=true; t.format=gfx::PixelFormat::RGBA8; const auto shot=dev->createTexture(t);
    gw::Heaven heaven; gw::Macro macro; if (!heaven.init(*dev)) { std::fprintf(stderr,"heaven: %s\n",std::string(dev->lastError()).c_str()); return 1; }
    renderer.beginScene(f.camera,f.width,f.height);
    renderer.drawCustomShadow([&](gfx::Device& d) { ground.cast(d,v,renderer.lightViewProj(),reach*3); f.sunClip=renderer.lightViewProj(); traffic.shadow(d,f); });
    traffic.submit(renderer,f);
    renderer.drawCustomOpaque([&](gfx::Device& d) { ground.draw(d,renderer,v,macro,0); traffic.opaque(d,f); heaven.space(d,f,air,cx,cy,cz*-1.f,1.f); });
    renderer.drawCustom([&](gfx::Device& d) { heaven.air(d,f,air,cx,cy,cz*-1.f,d.info().clipDepthZeroToOne); traffic.blend(d,f); });
    gfx::PassDesc pass; pass.colorTarget=shot; renderer.render(pass,&prisma);
    renderer.resolvePrisma(); dev->endPass(); bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    const auto& n=traffic.drawn(); std::printf("%s: %d models, %d signs, %d lamps, %d trails, %zu trains; %.2f ms a frame, %.2f at most %s%s\n",argv[2],n.models,n.signs,n.lights,n.trails,traffic.trains.all.size(),sum/std::max(frames,1),most,std::string(dev->lastError()).c_str(),traffic.error().c_str());
    return saved ? 0 : 1;
}
