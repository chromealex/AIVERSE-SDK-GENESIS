// Stills and films of the neutron stars on a headless GLES 3 context, with the sky bent behind them.
//   neutrons_check DATA NEUTRONS.json OUT.jpg ID ALTITUDE_M LAT LON PITCH YAW [WxH [FACE [FRAMES SECONDS]]]
// DATA: examples/world/data. PITCH up and YAW aside from the middle of the star, FACE the turn of the star, degrees. With FRAMES OUT holds %03d and SECONDS lie between two.
// UNSEEN=0 leaves out beams and field, PHONE=1 draws as a phone does. Prints the time of a frame, here that of a software driver.
#include "Holes.h"
#include "Neutrons.h"
#include "NeutronFile.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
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
// The engine's tone curve, as in star_check.cpp.
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";
static std::string all(const std::string& path) { std::ifstream in(path,std::ios::binary); return {std::istreambuf_iterator<char>(in),{}}; }

int main(int argc, char** argv) {
    if (argc<10) return 2;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=960, H=600; if (argc>10) std::sscanf(argv[10],"%dx%d",&W,&H);
    const std::string data=argv[1]; const double rad=gw::kPi/180, alt=std::atof(argv[5]), pitch=std::atof(argv[8])*rad, yaw=std::atof(argv[9])*rad; const bool lean=std::getenv("PHONE");
    const auto file=aiverse::Json::parse(all(argv[2])); gw::NeutronSpec spec; bool found=false; for (const auto& q:file["neutrons"].items()) if (q["id"].str()==argv[4]) { spec=gw::neutronOf(q); found=true; }
    if (!found) { std::fprintf(stderr,"no star %s\n",argv[4]); return 1; }
    gw::Sky sky; if (!sky.init(*dev)) { std::fprintf(stderr,"%s\n",sky.error().c_str()); return 1; }
    { const auto b=all(data+"/stars.bin"); sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(b.data()),b.size()); int w=0, h=0, n=0; auto* p=stbi_load((data+"/milkyway.jpg").c_str(),&w,&h,&n,4); if (!p) return 1; sky.picture(*dev,gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::Holes holes; gw::Neutrons stars(lean ? gw::NeutronQuality::phone() : gw::NeutronQuality{}); if (!holes.init(*dev,lean ? gw::Holes::Quality::phone() : gw::Holes::Quality{}) || !stars.init(*dev)) { std::fprintf(stderr,"%s\n%s\n",holes.error().c_str(),stars.error().c_str()); return 1; }
    gw::HoleSpec bend; bend.metre=spec.metre; holes.add(0,bend); stars.instant(true); stars.add(0,spec); if (argc>11) stars.face(0,std::atof(argv[11])*rad); if (const char* u=std::getenv("UNSEEN")) stars.unseen(std::atoi(u));
    gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) return 1;
    const Vec out=genesis::planet::direction(std::atof(argv[6]),std::atof(argv[7])), up=gw::course::unit(Vec{0,1,0}-out*out.y), side=cross(up,out);
    Vec ahead=gw::course::rotate(out*-1,side,pitch); const Vec top=gw::course::rotate(up,side,pitch); ahead=gw::course::rotate(ahead,top,yaw); const Vec right=cross(ahead,top);
    gw::Frame f; f.width=W; f.height=H; f.radius=spec.radius; f.altitude=alt; f.eye=out*(spec.radius+alt); f.turn[0]=right; f.turn[1]=top; f.turn[2]=ahead*-1; f.unit=std::max(alt*.2,.01)/gw::kNear;
    f.camera.fovY=.62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.pixels=std::asin(std::min(f.radius/(f.radius+alt),1.))/(2*std::tan(.31)/H); f.camera.setPose({0,0,0},{0,0,0,1});
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,W,H,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc dd; dd.width=W; dd.height=H; dd.format=gfx::PixelFormat::Depth; dd.renderTarget=true; const auto depth=dev->createTexture(dd);
    const int frames=argc>13 ? std::atoi(argv[12]) : 1; const double step=argc>13 ? std::atof(argv[13]) : 0; bool good=true;
    for (int i=-1;i<frames;++i) {      // the first one warms up
        const auto t0=std::chrono::steady_clock::now(); dev->beginFrame(W,H); f.dt=i>0 ? float(step) : 0; stars.prepare(*dev,f);
        holes.look(*dev,0,f.eye,f.turn,{},0); holes.prepare(*dev,f.camera,W,H,sky,gw::Axes{},{});
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); stars.opaque(*dev,f);
        if (holes.on()) holes.draw(*dev,f.camera,W,H,sky,gw::Axes{},{}); stars.blend(*dev,f); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        char name[1024]; std::snprintf(name,sizeof name,argv[3],i); bool ok=i<0;
        if (i>=0) dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> o) { ok=w>0 && stbi_write_jpg(name,w,h,4,o.data(),93); });
        dev->endFrame(); good&=ok; const std::string bad(dev->lastError()); if (!bad.empty()) { std::fprintf(stderr,"%s\n",bad.c_str()); return 1; }
        if (i==0 || i==frames-1) std::printf("%s %.2f s, %.0f times slower\n",name,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),stars.slower(0));
    }
    return good ? 0 : 1;
}
