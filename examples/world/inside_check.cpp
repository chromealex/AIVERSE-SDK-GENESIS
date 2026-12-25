// Stills from inside an icy moon on a headless GLES 3 context.
//   inside_check OUT.jpg STOP [WxH] [MOON]        STOP: table, ceiling, bed, or X,Y,Z,HEADING,LOOK in metres and degrees; y b9 counts from the bed, else Z from the middle of the crack
// CLEAR=1: the room lit; SMOKE=0: without the solver's record (6 s); AFTER=n: seconds after the start of the way to STOP instead of its end.
#include "GasGrow.h"
#include "InsideLayer.h"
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
// The engine's tone curve, as in holes_check.cpp.
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";
int main(int argc, char** argv) {
    if (argc<3) return 2;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=960, H=600; if (argc>3) std::sscanf(argv[3],"%dx%d",&W,&H);
    const auto* moon=gw::inside::moon(argc>4 ? argv[4] : "enceladus"); if (!moon) return 2;
    const auto env=[](const char* n, double d) { const char* e=std::getenv(n); return e ? std::atof(e) : d; };
    gw::InsideLayer layer; layer.instant(true); layer.clear(env("CLEAR",0)); if (!layer.init(*dev,env("PHONE",0)>0)) { std::fprintf(stderr,"%s\n",layer.error().c_str()); return 1; }
    const std::string stop=argv[2]; gw::inside::Way way; way.enter(*moon,30,0,-.6);
    const auto name=[&] { return stop=="table" ? gw::inside::Table : stop=="ceiling" ? gw::inside::Ceiling : gw::inside::Bed; };
    if (stop.find(',')==std::string::npos) { way.to(name()); for (double t=0, end=env("AFTER",400);t<end && way.going();t+=.03) way.step(.03); }
    else { double x=0,y=0,z=0,h=0,l=0; const bool bed=stop.find('b')!=std::string::npos; std::string s=stop; if (bed) s.erase(s.find('b'),1); std::sscanf(s.c_str(),"%lf,%lf,%lf,%lf,%lf",&x,&y,&z,&h,&l); if (!bed) z+=gw::inside::Way::fieldOf(*moon).midst(float(x),float(y)); way.put({x,y+(bed ? moon->bed() : 0),z},h*genesis::planet::kPi/180,l*genesis::planet::kPi/180); }
    if (way.hall() && env("SMOKE",1)>0) { std::vector<std::uint8_t> g; std::ifstream in("/tmp/gas.tape",std::ios::binary); g.assign(std::istreambuf_iterator<char>(in),{}); if (g.empty()) { gw::growGas(g); std::ofstream("/tmp/gas.tape",std::ios::binary).write(reinterpret_cast<const char*>(g.data()),std::streamsize(g.size())); } layer.gas(*dev,g.data(),g.size()); }
    gw::Frame f; f.width=W; f.height=H; f.seconds=env("TIME",40); f.dt=.016f; f.camera.fovY=float(env("FOV",.95)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.camera.setPose({0,0,0},{0,0,0,1});
    const auto shader=[&](const char* s) { gfx::ShaderDesc d; d.glslVertex=kFull; d.glslFragment=s; d.textureSlots=1; d.uniformSlots=0; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.depthTest=p.depthWrite=false; return dev->createPipeline(p); };
    const auto film=shader(kFilm); const auto target=[&](gfx::PixelFormat q) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=q; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), shot=target(gfx::PixelFormat::RGBA8); bool saved=false; const auto t0=std::chrono::steady_clock::now();
    dev->beginFrame(W,H); layer.prepare(way,f,{.9f,.9f,.88f});
    gfx::PassDesc p; p.colorTarget=color; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); layer.draw(*dev); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> o) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,o.data(),93); }); dev->endFrame();
    const auto r=way.reading(); const auto e=way.eye();
    std::printf("%s eye %.1f %.1f %.1f room %.2f rush %.2f, %.0f m down, %.3f MPa, %.0f C, %.1f s %s\n",argv[1],e.x,e.y,e.z,way.room(e),way.rush(),r.depth,r.pressure/1e6,r.temperature,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),std::string(dev->lastError()).c_str());
    return saved ? 0 : 1;
}
