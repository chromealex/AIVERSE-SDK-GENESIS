// Stills of the ocean of Orthea (OrtheaLayer.h) on a headless GLES 3 context, some seconds each.
//   orthea_stills OUT.jpg WIDTH HEIGHT FOV X Y Z HEADING PITCH    metres of the field, degrees
// Environment: AMBER, WHITE height of the suns, AMBERWAY, WHITEWAY where they stand (degrees), WHEN seconds, GROWN 0..1, PHONE=1, GLOBE=1 the planet from space (X Y Z in its radii), COUNT and STEP seconds for a row of stills (OUT holds %03d).
// Links with GfxGL.cpp, EGL, GLESv2; run with EGL_PLATFORM=surfaceless.
#include "OrtheaLayer.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"
namespace gw=genesis::world; namespace gfx=aiverse::gfx;
static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static double env(const char* k, double v) { const char* s=std::getenv(k); return s ? std::atof(s) : v; }
int run(int argc, char** argv) {
    if (argc<10) return 2; if (!context()) return 77; auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const int W=std::atoi(argv[2]), H=std::atoi(argv[3]); const double rad=genesis::planet::kPi/180;
    gw::Frame f; f.width=W; f.height=H; f.dt=1/60.f; f.seconds=3; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=float(std::atof(argv[4])*rad); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    dev->beginFrame(W,H); gw::OrtheaLayer r; if (!r.init(*dev,std::getenv("PHONE")!=nullptr)) { std::fprintf(stderr,"%s\n",r.error().c_str()); return 1; }
    gw::OrtheaBall ball(std::getenv("PHONE")!=nullptr); ball.set(0); if (!ball.init(*dev)) { std::fprintf(stderr,"%s\n",ball.error().c_str()); return 1; }
    gw::OrtheaLayer::View v; v.eye={std::atof(argv[5]),std::atof(argv[6]),std::atof(argv[7])}; v.heading=std::atof(argv[8])*rad; v.look=std::atof(argv[9])*rad; v.grown=env("GROWN",1);
    v.amberHigh=env("AMBER",14)*rad; v.amberWay=env("AMBERWAY",-60)*rad; v.whiteHigh=env("WHITE",-40)*rad; v.whiteWay=env("WHITEWAY",-60)*rad; const bool globe=std::getenv("GLOBE"); const int count=int(env("COUNT",1)); bool all=true;
    const auto shot=gw::target(*dev,W,H,gfx::PixelFormat::RGBA8,false,"shot");
    for (int i=0;i<count;++i) {
        if (i) dev->beginFrame(W,H); v.seconds=env("WHEN",100)+i*env("STEP",1); { gw::orthea::Field g; g.pWhen={float(v.seconds),float(v.grown),1,0}; if (!globe) v.eye.y=std::max(std::atof(argv[6]),g.plasm(float(v.eye.x),float(v.eye.z))+env("OVER",3)); } r.prepare(v,f); const auto t0=std::chrono::steady_clock::now(); gfx::PassDesc p; p.colorTarget=shot; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p);
        if (!globe) r.draw(*dev); else {
            gw::Frame g=f; const auto way=[](double high, double w) { return genesis::planet::Vec{std::cos(high)*std::cos(w),std::sin(high),std::cos(high)*std::sin(w)}; }; const auto a=way(v.look,v.heading), right=genesis::planet::Vec{-std::sin(v.heading),0,std::cos(v.heading)}; g.turn[0]=right; g.turn[2]=a*-1; g.turn[1]=genesis::planet::cross(g.turn[2],right);
            g.body=0; g.radius=7.3e6; g.eye=v.eye*g.radius; g.unit=1e4; g.seconds=v.seconds; g.sun=g.toSceneAxis(way(v.amberHigh,v.amberWay)); g.sunColor={1,.8f,.5f}; g.moreCount=1; g.more[0].way=g.toSceneAxis(way(v.whiteHigh,v.whiteWay)); g.more[0].colour={.4f,.4f,.4f}; ball.blend(*dev,g); }
        dev->endPass(); bool saved=false; char name[512]; std::snprintf(name,sizeof name,argv[1],i);
        dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(name,w,h,4,out.data(),93); }); dev->endFrame(); all=all && saved;
        std::printf("%s %.1f s %s\n",name,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().c_str());
    }
    return all ? 0 : 1;
}
int aiverseMain(int a, char** b) { return run(a,b); }
int main(int a, char** b) { return run(a,b); }
