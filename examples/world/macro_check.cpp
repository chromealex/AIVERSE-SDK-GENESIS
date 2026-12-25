// Stills of the ground's materials alone on a headless GLES 3 context: a piece of a planet under the eye, what Ground.h does with
// Macro.h, without tiles. The shares of what lies there are given, so every material can be looked at.
//   genesis_macro_check GLOBE_DIR MATERIALS_DIR OUT.jpg METRES PITCH "sand rock snow ice grass trees" [WIDTH HEIGHT] [lean|full] [TILT]
// Sand and rock both 1: set lava. SEA=METRES puts it under water, FLOW=0..3 shows one kind: ropes, blocks, glass, pillows. UNDER=0..2: litter, moss, twigs alone.
// TILT: degrees the ground rises away from the eye. METRES: from the eye to the ground along the middle of the picture. A share of 2 grows across the picture from 0 to 1.
#include "Macro.h"
#include "Volume.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <webp/decode.h>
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
static std::string read(const std::string& p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }

static const char* kView=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uUp,uSun,uShare,uGrow,uSoil,uRock,uSand,uShift; };
in vec2 vUv; layout(location=0) out vec4 o;
vec3 scene(vec2 uv){ vec2 s=(uv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); vec3 g=vec3(0,cos(uGrow.z),sin(uGrow.z)); float t=-uLens.z*g.y/min(dot(d,g),-1e-4); return d*t/uLens.w; }
void main(){ vec2 uv=vUv+uShift.xy; vec3 p=scene(uv), up=uUp.xyz, n=vec3(0,cos(uGrow.z),sin(uGrow.z)); vec4 lie=mix(uShare,vec4(vUv.x),step(1.5,uShare)); vec2 grow=mix(uGrow.xy,vec2(vUv.x),step(1.5,uGrow.xy));
  vec3 alb=mix(mix(mix(uSoil.rgb,uSand.rgb,lie.x),uRock.rgb,lie.y),vec3(.03,.07,.015),max(grow.x,grow.y)*.8); alb=mix(alb,vec3(.8,.83,.87),lie.z);
  float rough,sky,lit; mcSea=uShift.z; macroGround(p,up,lie,grow,alb,n,rough,sky,lit);
  vec3 v=-normalize(p), h=normalize(v+uSun.xyz); float nl=max(dot(n,uSun.xyz),0.), a2=pow(rough,4.), nh=max(dot(n,h),0.), k=nh*nh*(a2-1.)+1., f=.04+.96*pow(1.-max(dot(h,v),0.),5.);
  vec3 c=alb*(vec3(3.,2.85,2.6)*nl*lit+vec3(.42,.55,.8)*sky*(.6+.4*dot(n,up)))+vec3(3.,2.85,2.6)*nl*lit*f*a2/(k*k*4.*max(nl,.1)+1e-5);
  c*=.62; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); o=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<7) { std::fprintf(stderr,"genesis_macro_check GLOBE_DIR MATERIALS_DIR OUT.jpg METRES PITCH SHARES [WIDTH HEIGHT] [lean|full] [TILT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string globe=read(std::string(argv[1])+"/globe.json"), dir=std::string(argv[2])+"/"; const auto g=aiverse::Json::parse(globe);
    const int width=argc>8 ? std::atoi(argv[7]) : 640, height=argc>8 ? std::atoi(argv[8]) : 420; const bool lean=argc>9 && std::string(argv[9])=="lean";
    gw::Macro macro; const auto need=macro.add(0,globe,read(dir+"layers.json")); std::printf("%s:",g.getStr("name").c_str()); for (const auto& n:need) std::printf(" %s",n.c_str()); std::printf("\n");
    dev->beginFrame(width,height);
    for (const auto& n:need) {
        std::uint8_t* sheet[2]; int w=0,h=0;
        for (int k=0;k<2;++k) { const auto file=read(dir+n+(k ? "_look.webp" : "_form.webp")); sheet[k]=WebPDecodeRGBA(reinterpret_cast<const std::uint8_t*>(file.data()),file.size(),&w,&h); if (!sheet[k] || w!=512 || h!=1024) { std::fprintf(stderr,"no sheet %s\n",n.c_str()); return 1; } }
        if (!macro.give(*dev,0,n,sheet[0],sheet[1])) { std::fprintf(stderr,"%s: %s\n",n.c_str(),dev->lastError().c_str()); return 1; }
        WebPFree(sheet[0]); WebPFree(sheet[1]);
    }
    const double R=g["radiusKm"].toDouble(6371)*1000, metres=std::atof(argv[4]), pitch=std::atof(argv[5])*genesis::planet::kPi/180, high=metres*std::sin(pitch);
    gw::Frame f; f.width=width; f.height=height; f.radius=R; f.unit=std::max(.02,high/10);
    const Vec up=genesis::planet::direction(23.51,13.02), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=up*(R+high)-north*(metres*std::cos(pitch)); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0; const double s=38*genesis::planet::kPi/180; f.sun={float(-std::cos(s)*.8),float(std::sin(s)),float(-std::cos(s)*.6)};
    struct { float v[12][4]; } u{}; const auto put=[&](int i, double a, double b, double c, double d) { u.v[i][0]=float(a); u.v[i][1]=float(b); u.v[i][2]=float(c); u.v[i][3]=float(d); };
    const double tall=std::tan(.31); put(0,tall*width/height,tall,high,f.unit); put(1,1,0,0,0); put(2,0,std::cos(pitch),-std::sin(pitch),0); put(3,0,std::sin(pitch),std::cos(pitch),0); put(4,0,1,0,0); put(5,f.sun.x,f.sun.y,f.sun.z,0);
    double q[6]{}; std::sscanf(argv[6],"%lf %lf %lf %lf %lf %lf",q,q+1,q+2,q+3,q+4,q+5); put(6,q[0],q[1],q[2],q[3]); put(7,q[4],q[5],argc>10 ? std::atof(argv[10])*genesis::planet::kPi/180 : 0,0);
    const auto ground=[&](const char* k, int i) { const auto& c=g["ground"][k]; put(i,c[0].toDouble(.2),c[1].toDouble(.2),c[2].toDouble(.2),1); }; ground("soil",8); ground("rock",9); ground("sand",10);
    gw::Program draw; const char* flow=std::getenv("FLOW"); const char* under=std::getenv("UNDER"); const std::string body=(flow ? "#define MC_FLOW "+std::string(flow)+"\n" : std::string())+(under ? "#define MC_UNDER "+std::string(under)+"\n" : std::string())+gw::Macro::glsl(0,1,lean)+kView;
    if (!draw.init(*dev,"macro ground",{body,2,2,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",draw.error().c_str()); return 1; }
    const auto shot=gw::target(*dev,width,height,gfx::PixelFormat::RGBA8,false,"shot");
    std::vector<float> sum(std::size_t(width*height*3)); std::vector<std::uint8_t> out; constexpr int turns=4; auto t0=std::chrono::steady_clock::now(), t1=t0;
    for (int k=0;k<turns;++k) {     // gathers frames as PRISMA does
        put(11,((k&1)*.5-.25)/width,((k>>1)*.5-.25)/height,std::getenv("SEA") ? std::atof(std::getenv("SEA")) : -1.,0);
        gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); draw.use(*dev); macro.bind(*dev,f,0,1); dev->setUniforms(0,&u,sizeof u); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int,int,std::vector<std::uint8_t> a) { out=std::move(a); }); dev->endFrame(); dev->beginFrame(width,height);
        if (out.size()<std::size_t(width*height*4)) { std::fprintf(stderr,"no picture: %s\n",dev->lastError().c_str()); return 1; }
        if (!k) t1=std::chrono::steady_clock::now();      // the first one builds the program
        for (std::size_t i=0;i<std::size_t(width*height);++i) for (std::size_t c=0;c<3;++c) sum[i*3+c]+=out[i*4+c]/float(turns);
    }
    std::vector<std::uint8_t> done(sum.size()); for (std::size_t i=0;i<sum.size();++i) done[i]=std::uint8_t(sum[i]+.5f);
    const bool saved=stbi_write_jpg(argv[3],width,height,3,done.data(),93);
    std::printf("%s %.1f s, a frame %.0f ms %s\n",argv[3],std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count()/(turns-1),dev->lastError().c_str());
    return saved ? 0 : 1;
}
