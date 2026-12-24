// Stills of the black holes alone on a headless GLES 3 context.
//   holes_check DATA OUT.jpg GAS R V ELEVATION PITCH YAW [WxH [FOV [CROWD]]]
// DATA: examples/world/data. GAS: none, thin, hot, quasar. R in GM/c2, V as in Hole.h ("rest": hangs still). ELEVATION of the eye over the disc,
// PITCH from the centre of the hole upwards and YAW to the side, degrees. SPIN=a: a hole that turns. Prints the time of a frame, here that of a software driver.
#include "Holes.h"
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
static const char* kFull="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
// The engine's tone curve, as in star_check.cpp.
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) return 2;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=960, H=600; if (argc>9) std::sscanf(argv[9],"%dx%d",&W,&H);
    const std::string data=argv[1], gas=argv[3], speed=argv[5]; const double r=std::atof(argv[4]), rad=genesis::planet::kPi/180;
    gw::Sky sky; if (!sky.init(*dev)) { std::fprintf(stderr,"%s\n",sky.error().c_str()); return 1; }
    { std::ifstream in(data+"/stars.bin",std::ios::binary); const std::string b{std::istreambuf_iterator<char>(in),{}}; sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(b.data()),b.size()); }
    { int w=0, h=0, n=0; auto* p=stbi_load((data+"/milkyway.jpg").c_str(),&w,&h,&n,4); if (!p) return 1; sky.picture(*dev,gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::HoleSpec s; s.crowd=argc>11 ? std::atof(argv[11]) : 0;
    if (gas=="thin") { s.gas=gw::HoleSpec::Thin; s.metre=31.3e3; s.watts=2e30; s.outer=3e4; }
    if (gas=="quasar") { s.gas=gw::HoleSpec::Thin; s.metre=6e13; s.watts=4e40; s.outer=2000; }
    if (gas=="film") { s.gas=gw::HoleSpec::Thin; s.metre=1.477e11; s.peak=4500; s.even=.75; s.outer=20; }
    if (gas=="hot") { s.gas=gw::HoleSpec::Hot; s.metre=6.35e9; s.inner=2; s.outer=22; }
    if (const char* a=std::getenv("SPIN")) s.spin=std::atof(a);
    gw::Holes holes; if (!holes.init(*dev,std::getenv("PHONE") ? gw::Holes::Quality::phone() : gw::Holes::Quality{})) { std::fprintf(stderr,"%s\n",holes.error().c_str()); return 1; }
    holes.add(0,s); if (speed!="rest") holes.watch(r,std::atof(argv[5]));
    const double el=std::atof(argv[6])*rad, pitch=std::atof(argv[7])*rad, yaw=std::atof(argv[8])*rad;
    const Vec out{std::cos(el),std::sin(el),0}, up=gw::course::unit(Vec{0,1,0}-out*out.y), side=cross(up,out);
    Vec ahead=gw::course::rotate(out*-1,side,pitch); const Vec top=gw::course::rotate(up,side,pitch); ahead=gw::course::rotate(ahead,top,yaw); const Vec right=cross(ahead,top);
    const Vec turn[3]{right,top,ahead*-1}; aiverse::render::Camera camera; camera.fovY=float(argc>10 ? std::atof(argv[10])*rad : .62); camera.zNear=gw::kNear; camera.zFar=gw::kFar; camera.setPose({0,0,0},{0,0,0,1});

    const auto shader=[&](const char* f) { gfx::ShaderDesc d; d.glslVertex=kFull; d.glslFragment=f; d.textureSlots=1; d.uniformSlots=0; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.depthTest=p.depthWrite=false; return dev->createPipeline(p); };
    const auto film=shader(kFilm); const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool saved=false;
    for (int i=0;i<2;++i) {
        const auto t0=std::chrono::steady_clock::now(); dev->beginFrame(W,H);
        std::vector<gw::HoleLamp> lamps; if (const char* e=std::getenv("LAMP")) { double x=0, y=0, z=0, a=0; std::sscanf(e,"%lf,%lf,%lf,%lf",&x,&y,&z,&a); lamps.push_back({Vec{x,y,z}*(s.metre*1e6),s.metre*1e6*std::sin(a*rad),{.73f,.99f,1.7f}}); }
        holes.look(*dev,0,out*(r*s.metre),turn,lamps,1000);
        holes.prepare(*dev,camera,W,H,sky,gw::Axes{},{});
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); if (holes.on()) holes.draw(*dev,camera,W,H,sky,gw::Axes{},{}); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> o) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,o.data(),92); }); dev->endFrame();
        if (i) std::printf("%s shadow %.2f deg, %.2f s %s\n",argv[2],holes.shadow()/rad,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),std::string(dev->lastError()).c_str());
    }
    return saved ? 0 : 1;
}
