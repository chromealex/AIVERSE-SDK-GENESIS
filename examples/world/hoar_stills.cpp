// Stills of the halls under the icefall of Iven (HoarLayer.h) on a headless GLES 3 context, a second or two each.
//   hoar_stills OUT.jpg WIDTH HEIGHT FOV stop N                  at a stop of Hoar.h
//   hoar_stills OUT.jpg WIDTH HEIGHT FOV X Y Z HEADING PITCH      metres of the field; degrees. PHONE=1: the short shader, DAY=0..1
// Links with aiverse_runtime, EGL, GLESv2; run with EGL_PLATFORM=surfaceless.
#include "HoarLayer.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"
namespace gw=genesis::world; namespace gfx=aiverse::gfx; using gw::Vec;
static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
int run(int,char**);
int aiverseMain(int a,char** b) { return run(a,b); }
int run(int argc, char** argv) {
    if (!context()) return 77; auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const int W=std::atoi(argv[2]), H=std::atoi(argv[3]); const double rad=genesis::planet::kPi/180;
    gw::Frame f; f.width=W; f.height=H; f.dt=1/60.f; f.seconds=3; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=float(std::atof(argv[4])*rad); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    dev->beginFrame(W,H); gw::HoarLayer r; if (!r.init(*dev,std::getenv("PHONE")!=nullptr)) { std::fprintf(stderr,"%s\n",r.error().c_str()); return 1; }
    gw::hoar::Way way; way.enter(); const bool stop=!std::strcmp(argv[5],"stop");
    if (stop) way.set(gw::hoar::Stop(std::atoi(argv[6]))); else way.put({std::atof(argv[5]),std::atof(argv[6]),std::atof(argv[7])},std::atof(argv[8])*rad,std::atof(argv[9])*rad);
    const auto shot=gw::target(*dev,W,H,gfx::PixelFormat::RGBA8,false,"shot"); r.prepare(way,f,std::getenv("DAY") ? std::atof(std::getenv("DAY")) : 1); std::printf("room %.2f\n",gw::hoar::Way::room(way.eye()));
    const auto t0=std::chrono::steady_clock::now(); gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); r.draw(*dev); dev->endPass(); bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s %.1f s %s\n",argv[1],std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().c_str()); return saved ? 0 : 1;
}
