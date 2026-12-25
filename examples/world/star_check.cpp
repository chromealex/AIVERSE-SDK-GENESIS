// Stills of the star's layer alone on a headless GLES 3 context.
//   star_check SPOTS.bin OUT.jpg LAT LON ALTITUDE_M PITCH HEADING [WIDTH HEIGHT [SECONDS [FRAMES [KELVIN GRAVITY [RADIUS_SUN [MASS_RATIO APART_SUN AZIMUTH]]]]]]
// SPOTS.bin: examples/world/sun/spots.bin. PITCH: degrees above the horizon, -90 looks down. SECONDS of the star between two
// frames; with more than one frame OUT has to hold %02d. Prints the time of a frame, which here is that of a software driver.
#include "Star.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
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
// The engine's tone curve (ACES, as in clouds_check.cpp).
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<8) { std::fprintf(stderr,"star_check SPOTS OUT LAT LON ALTITUDE_M PITCH HEADING [W H [SECONDS [FRAMES [KELVIN GRAVITY]]]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const double lat=arg(3,0), lon=arg(4,0), alt=arg(5,1e9), rad=genesis::planet::kPi/180, pitch=arg(6,-90)*rad, heading=arg(7,0)*rad;
    gw::StarSpec spec; spec.kelvin=arg(12,5772); spec.gravity=arg(13,274); if (argc>12) spec.spots=spec.gilded=false; spec.radius*=arg(14,1);
    if (argc>12) for (int i=0;i<3;++i) { const double um[3]={.61,.55,.465}; const auto light=[&](double t) { return 1/std::expm1(14387.77/(um[i]*t)); }; spec.tint[i]=float(light(spec.kelvin)/light(5772)); }
    gw::Frame f; f.width=int(arg(8,960)); f.height=int(arg(9,540)); f.radius=spec.radius; f.altitude=alt; f.unit=std::max(alt*.2,1.)/gw::kNear;
    const char* narrow=std::getenv("FOV"); f.camera.fovY=narrow ? float(std::atof(narrow)) : .62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.pixels=std::asin(f.radius/(f.radius+alt))/(2*std::tan(f.camera.fovY*.5)/f.height);
    const Vec up=genesis::planet::direction(lat,lon), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=up*(f.radius+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    std::ifstream in(argv[1],std::ios::binary); const std::string bytes{std::istreambuf_iterator<char>(in),{}};
    gw::StarBody star; star.instant(true); star.add(0,spec);
    if (argc>17) star.partner(0,genesis::planet::direction(0,arg(17,0))*(arg(16,1)*695700e3),arg(15,0)*spec.gravity*spec.radius*spec.radius);
    if (const char* e=std::getenv("COLOUR")) star.colour(float(std::atof(e)));
    if (const char* e=std::getenv("EXPOSURE")) star.exposure(float(std::atof(e)));
    if (!star.init(*dev) || !star.file(*dev,reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size())) { std::fprintf(stderr,"%s\n",star.error().c_str()); return 1; }
    gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",film.error().c_str()); return 1; }
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc dd; dd.width=f.width; dd.height=f.height; dd.format=gfx::PixelFormat::Depth; dd.renderTarget=true; const auto depth=dev->createTexture(dd);
    const int frames=int(arg(11,1)); bool saved=true;
    for (int i=0;i<frames;++i) {
        const auto t0=std::chrono::steady_clock::now();
        dev->beginFrame(f.width,f.height); if (i) star.run(arg(10,0)); star.prepare(*dev,f);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); star.opaque(*dev,f); star.blend(*dev,f); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        char name[1024]; std::snprintf(name,sizeof name,argv[2],i); bool ok=false;
        dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { ok=w>0 && stbi_write_jpg(name,w,h,4,out.data(),93); }); dev->endFrame(); saved&=ok;
        std::printf("%s %.2f s %s\n",name,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),std::string(dev->lastError()).c_str());
    }
    return saved ? 0 : 1;
}
