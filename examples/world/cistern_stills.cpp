// Stills of «Капель», the settlement in the rock of Arrakis (CisternLayer.h), on a headless GLES 3 context.
//   genesis_cistern_stills OUT.jpg X Y Z TOX TOY TOZ [WIDTH HEIGHT]      metres from the middle of the lake: east, north, over the water; what one looks at
// X=shore, water or ring: the stops of the way (the five numbers after it are not read). In the environment: PHONE=1; GAIN; FOV=radians; DAY: share of the daylight; AT=seconds
#include "CisternLayer.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; namespace cs=genesis::world::cistern;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"genesis_cistern_stills OUT.jpg X Y Z TOX TOY TOZ [WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; }; const std::string first=argv[2];
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.width=int(arg(8,1280)); f.height=int(arg(9,720)); const int w0=f.width, h0=f.height, W=w0*2, H=h0*2; cs::Way way;
    if (first=="shore" || first=="water" || first=="ring") way.set(first=="shore" ? cs::Shore : first=="water" ? cs::Water : cs::Ring); else { const gp::Vec e{arg(2,0),arg(3,0),arg(4,2)}, d=gp::Vec{arg(5,0),arg(6,0),arg(7,0)}-e; way.put(e,std::atan2(d.x,d.y),std::atan2(d.z,std::hypot(d.x,d.y))); }
    const auto e=way.eye(); std::printf("eye %.1f %.1f %.1f, %.2f m to the wall\n",e.x,e.y,e.z,way.room(e));
    f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=float(env("FOV",.95)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.seconds=env("AT",100); f.dt=.1f;
    const auto was=std::chrono::steady_clock::now(); std::vector<std::uint8_t> bytes; cs::pack(cs::grow(cs::Field{},gw::CisternLayer::step(phone),gw::CisternLayer::people(phone)),bytes); std::printf("grown in %.1f s, %.1f MB\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-was).count(),bytes.size()/1048576.); dev->beginFrame(W,H); gw::CisternLayer layer; gw::Program film;
    if (!layer.init(*dev,phone) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s %s\n",layer.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    if (!layer.give(*dev,bytes.data(),bytes.size())) return 1; std::printf("%.2f million triangles\n",layer.triangles()/1e6);
    gfx::TextureDesc zd; zd.width=W; zd.height=H; zd.format=gfx::PixelFormat::Depth; zd.filter=gfx::Filter::Nearest; zd.renderTarget=true; const auto z=dev->createTexture(zd); const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,w0,h0,gfx::PixelFormat::RGBA8,false,"shot");
    std::array<float,116> frame{}; const auto clip=f.camera.proj(float(W)/float(H),dev->info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(&frame[0],clip.m,64); f.width=W; f.height=H; const float day=float(env("DAY",1)); layer.prepare(way,f,{day,.93f*day,.80f*day},0);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p); layer.draw(*dev,[&] { dev->setUniforms(1,frame.data(),sizeof frame); }); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",1.6)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,q.data(),93); }); dev->endFrame(); std::printf("%s%s\n",argv[1],std::string(dev->lastError()).c_str()); return saved ? 0 : 1;
}
