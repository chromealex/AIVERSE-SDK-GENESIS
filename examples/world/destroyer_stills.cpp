// Stills of the warship (Destroyer.h) without a browser: the layer as the viewer draws it, in the light of one sun with one map for its shadow, before a black sky.
//   genesis_destroyer_stills examples/world/destroyer.bin OUT.jpg EYEX EYEY EYEZ TOX TOY TOZ [SUNX SUNY SUNZ WIDTH HEIGHT]
// Places in metres, axes of the model: bow +X, port +Y, up +Z. In the environment: PHONE=1; FOV=radians; GAIN=light of the picture; TIME=1: milliseconds of the card.
// ROOMS=1: with the rooms behind the openings. ROOM=3: inside that room of ShipRooms.h, EYE and TO in its axes; DOORS=1: with the doors of its level open. LOOK=1: only builds all their programs.
// On Windows it draws with the OpenGL of the system, elsewhere with EGL (docs/film-planets.md has the lines that build it).
#include "Destroyer.h"
#include "ShipLayer.h"
#include "ShipWay.h"
#include "Volume.h"
#include "engine/gfx/gl/GLApi.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"
#if defined(_WIN32)
#include "engine/gfx/gl/WglWindow.h"
#undef near
#undef far
#else
#include <EGL/egl.h>
#endif

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx;
using gw::Vec;

static std::unique_ptr<gfx::Device> card() {
#if defined(_WIN32)
    const HWND w=CreateWindowExA(0,"STATIC","stills",WS_POPUP,0,0,16,16,nullptr,nullptr,GetModuleHandleA(nullptr),nullptr); return w ? gfx::createWglWindowDevice(w) : nullptr;
#else
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return nullptr;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return nullptr;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x) ? gfx::createGLDevice(gfx::Backend::GLES3) : nullptr;
#endif
}
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_destroyer_stills destroyer.bin OUT.jpg EYE(3) TO(3) [SUN(3) WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    std::ifstream in(argv[1],std::ios::binary); const std::vector<std::uint8_t> file{std::istreambuf_iterator<char>(in),{}};
    auto dev=card(); if (!dev) { std::fprintf(stderr,"no OpenGL\n"); return 77; }
    const bool phone=std::getenv("PHONE"); gw::Frame f; f.body=3; const int w0=int(arg(12,1280)), h0=int(arg(13,720)); f.width=w0*(phone ? 1 : 2); f.height=h0*(phone ? 1 : 2);
    using F=gw::DestroyerForm; const Vec eye{arg(3,0),arg(4,0),arg(5,0)}, to{arg(6,0),arg(7,0),arg(8,0)}, sun=gp::normalize(Vec{arg(9,.42),arg(10,-.62),arg(11,.66)});
    const int room=int(env("ROOM",-1)); const auto place=[&](Vec p) { if (room<0) return F::body(p); const auto s=gw::ship::inShip(room,{p.x,p.y,p.z}); return Vec{s.x,s.y,s.z}; };
    f.eye=place(eye); const Vec back=gp::normalize(f.eye-place(to)), right=gp::normalize(gp::cross(Vec{0,1,0},back)), up=gp::cross(back,right); f.turn[0]=right; f.turn[1]=up; f.turn[2]=back;
    f.radius=F::kRadius; f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},0)); f.camera.fovY=float(env("FOV",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.pixels=F::kRadius/std::max(gp::length(eye),1.)*f.height/(2*std::tan(double(f.camera.fovY)*.5));

    gw::CloudAir air; gw::AirModel none; none.rayleighPermille=none.miePermille=0; gw::Air sheets; std::array<float,116> frame{}; gfx::TextureHandle shade; const int S=4096;
    gw::Destroyer ship([&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); },[&](int) { return &sheets; },phone); ship.set(3);
    dev->beginFrame(f.width,f.height); gw::Program film;
    if (!ship.init(*dev)) { std::fprintf(stderr,"%s\n",ship.error().c_str()); return 1; }
    const auto t0=std::chrono::steady_clock::now(); if (!ship.file(*dev,file.data(),file.size())) { std::fprintf(stderr,"the file does not open\n"); return 1; }
    const double read=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); ship.beside(gp::normalize(Vec{-.2,-.5,-1}),.05);
    f.altitude=std::max(ship.gap(f.eye),1.); f.unit=std::max(1.,f.altitude/50); f.sun=f.toSceneAxis(F::body(sun));
    if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}}) || !air.init(*dev)) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    air.set(none,1e6); air.prepare(*dev,f,gw::Lens::of(f)); sheets.sheets=&air; sheets.block=air.block(); sheets.block.sun={float(gp::kPi),float(gp::kPi),float(gp::kPi),0}; sheets.block.size={float(F::kRadius),float(F::kRadius)+1,1,1}; sheets.block.eye={0,0,0,1}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f};
    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    { const double around=std::min(1400.,std::max(f.altitude*3,150.)); const Vec mid=around<1400 ? f.eye-back*(around*.6) : Vec{}; const float s=float(around/f.unit), away=float(4000/f.unit); const auto m=f.toScene(mid); f.sunClip=aiverse::render::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),away*2,false)*aiverse::render::mat4::lookAt(m+f.sun*away,m,{.3f,.1f,1});
      std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(around*2/S*1.5/f.unit); }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; shade=depth(S,S);
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,w0,h0,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(f.width,f.height);
    gw::ShipLayer rooms; rooms.init(phone); float doors[gw::ship::kLevelCount][6]{}; std::vector<int> seen; if (room>=0 || std::getenv("ROOMS")) {
        if (room>=0) for (float& d:doors[gw::ShipLayer::levelOf(room)]) d=std::getenv("DOORS") ? 1.f : 0.f;
        seen=gw::ship::seen({f.eye.x,f.eye.y,f.eye.z},doors,2*std::tan(double(f.camera.fovY)*.5)/f.height); const auto build=[&](int kind) { const auto a=std::chrono::steady_clock::now(); const bool ok=[&] { while (!rooms.ready(*dev,kind)) if (!rooms.error().empty()) return false; return true; }(); std::printf("  kind %d %s in %.1f s\n",kind,ok ? "built" : rooms.error().c_str(),std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()); return ok; };
        if (std::getenv("LOOK")) { bool ok=true; for (int k=0;k<gw::ship::kKinds;++k) ok=build(k) && ok; return ok ? 0 : 1; }
        for (int i:seen) if (!build(gw::ship::kRooms[i].kind)) return 1;
        gw::ShipLayer::Place p; p.eye=f.eye; p.axes={right,up,back}; p.room=room; p.open=doors; p.lift=std::getenv("DOORS") ? 1.f : 0.f; if (room>=gw::ship::kFirstCorridor && room<gw::ship::kFirstCorridor+gw::ship::kLevelCount) p.lamps.x=float(room-gw::ship::kFirstCorridor); rooms.prepare(p,f,F::body(sun),seen); ship.open(!seen.empty(),room>=0); }
    ship.prepare(*dev,f); { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); ship.shadow(*dev,f); dev->endPass(); }
    double each=0; const int rounds=std::getenv("TIME") ? 200 : 1; for (int r=0;r<2;++r) { if (r) glFinish(); const auto a=std::chrono::steady_clock::now(); for (int i=0;i<(r ? rounds : 1);++i) { gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); ship.opaque(*dev,f); rooms.draw(*dev); dev->endPass(); } if (r) glFinish(); each=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count()/rounds; if (rounds==1) break; }
    gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,q.data(),93); }); dev->endFrame();
    if (!seen.empty()) { std::printf("  rooms:"); for (int i:seen) std::printf(" %d",i); std::printf("\n"); }
    std::printf("%s: %.1f m from it, %zu blocks tried, file read in %.0f ms%s%s",argv[2],ship.gap(f.eye),ship.boxes,read,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str()); if (rounds>1) std::printf(", %.2f ms a picture %dx%d",each,f.width,f.height); std::printf("\n"); return saved ? 0 : 1;
}
