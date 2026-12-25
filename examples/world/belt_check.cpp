// Stills of the belts alone on a headless GLES 3 context.
//   genesis_belt_check SMALL OUT.jpg dust AU HEIGHT_AU PITCH          the measured belt from outside, the Sun ahead
//   genesis_belt_check SMALL OUT.jpg stones KM RADIUS_KM HEADING PITCH SUN    beside a body in the belt; SUN: degrees from the look
// SMALL: orbits-N.bin of examples/solar/small, unpacked with gzip into a folder, and their number in PIECES.
#include "Belt.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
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
static const char* kFull="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
static const char* kFilm="uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec3 c=texture(tex0,vUv).rgb*1.4; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); o=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.); }\n";

int main(int argc, char** argv) {
    if (argc<7) return 2;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const int W=1280, H=720; const auto arg=[&](int i) { return argc>i ? std::atof(argv[i]) : 0.; }; const double rad=genesis::planet::kPi/180, au=gw::Belt::kAu;
    gw::Belt belt; if (!belt.init(*dev)) { std::fprintf(stderr,"%s\n",belt.error().c_str()); return 1; }
    const bool dust=std::string(argv[3])=="dust"; const int pieces=std::getenv("PIECES") ? std::atoi(std::getenv("PIECES")) : 13;
    for (int i=0;i<pieces;++i) { std::ifstream in(std::string(argv[1])+"/orbits-"+std::to_string(i),std::ios::binary); const std::string b{std::istreambuf_iterator<char>(in),{}}; belt.piece(*dev,reinterpret_cast<const std::uint8_t*>(b.data()),b.size(),.2,2.6805618469721615e-09,2461200.5); }
    // The picture is laid out by the ecliptic, space counts from the equator.
    // Scene: x right, y up, z back. The Sun is ahead of the overview; among the stones the look turns.
    const double turn=dust ? 0 : arg(6)*rad; const auto tilt=[](Vec v) { return Vec{v.x,v.y*.9174821-v.z*.3977772,v.y*.3977772+v.z*.9174821}; }; const Vec scene[3]={tilt({std::cos(turn),std::sin(turn),0}),tilt({0,0,1}),tilt({std::sin(turn),-std::cos(turn),0})};
    const double radius=dust ? 1 : arg(5)*1000; Vec eye=tilt({0,dust ? -arg(4)*au : -2.7*au,dust ? arg(5)*au : 0}), own=dust ? Vec{0,-1e30,0} : tilt({0,-arg(4)*1000-radius,0}); if (!dust) eye=eye+own;
    aiverse::render::Camera c; c.fovY=.62f; c.zNear=gw::kNear; c.zFar=gw::kFar; c.setPose({0,0,0},aiverse::render::quat::axisAngle({1,0,0},float((dust ? arg(6) : arg(7))*rad)));
    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=false; pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool saved=false; double cpu=0, unit=dust ? 1e9 : 1e4;
    const double sun=arg(8)*rad; const gw::float3 to{float(std::sin(sun)*.94),.34f,float(-std::cos(sun)*.94)};
    dev->beginFrame(W,H);
    for (int i=0;i<2;++i) { const auto t=std::chrono::steady_clock::now(); belt.look(*dev,eye,3,own,radius,scene,unit,2461397,c,W,H); cpu=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(); if (!dust) unit=std::clamp(std::min(belt.away(),arg(4)*1000)*.2,.002,1e12)/gw::kNear; }
    // STONE=radii: up to the largest stone in sight, to that distance from its centre.
    if (std::getenv("STONE")) { Vec at; if (const double a=belt.largest(at);a>0) { const auto b=c.rotation.rotate({0,0,-1}); const Vec go=at-(scene[0]*double(b.x)+scene[1]*double(b.y)+scene[2]*double(b.z))*(a*std::atof(std::getenv("STONE"))); own=own+go; eye=eye+go; std::printf("radius %.2f km ",a/1000); for (int i=0;i<2;++i) { belt.look(*dev,eye,3,own,radius,scene,unit,2461397,c,W,H); unit=std::clamp(belt.away()*.2,.002,1e12)/gw::kNear; } } }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); belt.stones(*dev,c,W,H,to,{.85f,.84f,.82f}); if (!std::getenv("NODUST")) belt.dust(*dev,c,W,H); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> o) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,o.data(),92); }); dev->endFrame();
    std::printf("%s stones %d, nearest %.3g km, look %.1f ms, thick %.2f %s\n",argv[2],belt.count(),belt.away()/1000,cpu,belt.thick(eye),std::string(dev->lastError()).c_str()); return saved ? 0 : 1;
}
