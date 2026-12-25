// Stills of floating plants (Pads.h, PadsLayer.h) on a made pond, on a headless GLES 3 context, and what a frame of them costs.
//   genesis_pads_stills OUT.jpg HEIGHT TILT HEADING [EAST NORTH WIDTH HEIGHT]
// HEIGHT: of the eye over the water, m; TILT: degrees from straight down; EAST, NORTH: metres from the middle of the pond. In the environment: SEED=7 the plants of a planet
// nobody has seen instead of the Earth's; WARM degrees; ROLE=2 only plants of that role; UNDER=1 the eye is in the water; TIME seconds; SUN its height, degrees.
#include "Air.h"
#include "CloudAir.h"
#include "PadsLayer.h"
#include "Shade.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx;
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
namespace {
constexpr double R=6371000;
/// A pond 300 m across, its bed falls softly to three metres and a half.
struct Pond final : gp::Surface {
    gp::Wood trees; double warm=26;
    double radius() const override { return R; } double sea() const override { return -1e4; } double warmth(Vec) const override { return warm; } const gp::Wood* wood() const override { return &trees; }
    static double deep(Vec d) { const double x=d.z*R, y=d.y*R; return (150-std::hypot(x,y)+14*std::sin(x*.05)+11*std::sin(y*.07+1))*.032; }
    double height(Vec d, double) const override { return 100+std::max(0.,-deep(d)); }
    void fill(const gp::Tile& t, int n, double* h, gp::Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const Vec d=t.at(double(i-1)/n,double(j-1)/n); const int k=j*(n+3)+i; h[k]=height(d,1); if (c) { c[k]={}; c[k].deep=float(deep(d)); c[k].lake=deep(d)>0 ? 255 : 0; } } }
};
}
static const char* kBack=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uHow; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y+uZ.xyz), up=normalize(aEye.xyz), L, T; float down=-dot(d,up), t=1e30; vec3 c=vec3(0.); gl_FragDepth=1.;
  if(uHow.y>.5){ o=vec4(rtsEncodeScene(mix(vec3(.02,.05,.045),vec3(.25,.40,.34),smoothstep(-.6,.9,-down))),1.); return; }
  if(down>1e-4){ t=uHow.x/down; vec3 p=d*t; float mu=dot(up,aTo.xyz); vec3 sun=airSun(aSize.x,mu)*.3183, sky=airSky(mu)*.3183; float f=.02+.98*pow(1.-down,5.); c=vec3(.035,.050,.034)*(sun*mu*sunShade(p/uHow.z,up)+sky)+sky*f*1.2; float q=length(p/uHow.z), z=q>50.?50.*(1.+log(q/50.)):q; gl_FragDepth=clamp((uLens.z+uLens.w/(z*dot(d,uZ.xyz)))*.5+.5,0.,1.); }
  airHaze(d,t,L,T); o=vec4(rtsEncodeScene(c*(t<1e29?T:vec3(1.))+L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<5) { std::fprintf(stderr,"genesis_pads_stills OUT.jpg HEIGHT TILT HEADING [EAST NORTH WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const double rad=gp::kPi/180; const bool under=env("UNDER",0)>0; const int W0=int(arg(7,960)), H0=int(arg(8,540)), W=W0*2, H=H0*2;
    Pond pond; pond.warm=env("WARM",26); gw::CloudAir air; gw::Air sheets; std::array<float,116> frame{}; const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const auto shade=depth(4096,4096);
    const auto sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };
    gw::PadsLayer pads(gw::Grass::Air{gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& g, int n) { sheets.bind(g,n); }},sun,gw::kShadowGlsl,[](int, Vec, bool) { return 30; },[&] { return under; });
    pads.kinds=[&](int) { auto v=env("SEED",0)>0 ? gw::flat::invented({std::uint64_t(env("SEED",1)),env("GRAVITY",1),5000,{.05,.085,.03}}) : gw::flat::earth(); if (const int r=int(env("ROLE",-1)); r>=0) std::erase_if(v,[&](const auto& s) { return int(s.role)!=r; }); return v; };
    dev->beginFrame(W,H); if (!pads.init(*dev)) { std::fprintf(stderr,"%s\n",pads.error().c_str()); return 1; }
    gw::Program back, film; if (!back.init(*dev,"pond",{std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+kBack,4,3,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Opaque,true,true}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,W0,H0,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); gw::AirModel am; am.ozone=true; air.init(*dev); air.set(am,R); dev->endFrame();
    const double high=arg(2,3), tilt=arg(3,70)*rad, heading=arg(4,0)*rad; double toEast=arg(5,0), toNorth=arg(6,0);
    // FIND=2: the middle of a thick colony of that role, `AHEAD` metres before the eye.
    if (const int r=int(env("FIND",-1)); r>=0) { double most=-1, x0=0, y0=0; const int L=gw::Pads::level(R); const double k=std::ldexp(1.,L), side=R*gp::kPi/2/k;
        const auto want=[&](double e, double n) { const Vec d=gp::normalize(Vec{1,n/R,-e/R}); double a, b; const int face=gp::faceOf(d,a,b); const auto c=gw::Pads::claims((a+1)/2*k*side,(b+1)/2*k*side,face,Pond::deep(d),1,pond.warm,0); return gw::Pads::best(c)==r ? c[std::size_t(r)] : 0; };
        for (double e=-150;e<=150;e+=3) for (double n=-150;n<=150;n+=3) { double q=0; for (int i=-2;i<=2;++i) for (int j=-2;j<=2;++j) q+=want(e+i*1.5,n+j*1.5); if (q>most) { most=q; x0=e; y0=n; } }
        const double back=env("AHEAD",high*std::tan(std::min(tilt,1.45))); toEast+=x0-back*std::sin(heading); toNorth+=y0-back*std::cos(heading); }
    const Vec up=gp::normalize(Vec{1,toNorth/R,-toEast/R}), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east);
    gw::Frame f; f.body=3; f.width=W; f.height=H; f.seconds=env("TIME",12); f.dt=1/60.f; f.radius=R; f.altitude=high; f.pixels=1e6; f.unit=std::clamp(std::fabs(high)*.25,.02,1.); f.eye=up*(R+100+high); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(tilt-90*rad))); f.camera.fovY=float(env("FOV",.75)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double alt=env("SUN",42)*rad, side=heading+110*rad; f.sun=f.toSceneAxis(up*std::sin(alt)+(east*std::sin(side)+north*std::cos(side))*std::cos(alt));
    const auto proj=f.camera.proj(float(W)/float(H),dev->info().clipDepthZeroToOne), clip=proj*f.camera.view(); const float s=float(std::clamp(std::fabs(high)*3,2.,30.)/f.unit); f.sunClip=aiverse::render::mat4::ortho(-s,s,-s,s,1,900,false)*aiverse::render::mat4::lookAt(f.sun*400,{0,0,0},{0,0,1}); f.column.texel=2*s*f.unit/4096;
    std::copy(clip.m,clip.m+16,frame.begin()); std::copy(f.sunClip.m,f.sunClip.m+16,frame.begin()+16); { const int at=int(16*3+4*6); frame[std::size_t(at)]=0; frame[std::size_t(at+1)]=.5f; frame[std::size_t(at+2)]=.5f; frame[std::size_t(at+3)]=1.f/4096; frame[112]=-2; }
    // The workers' answers, all at once.
    double grew=0; int asked=0; std::vector<gw::Want> list; std::vector<std::uint8_t> bytes;
    for (int i=0;i<4;++i) { dev->beginFrame(W,H); air.prepare(*dev,f,gw::Lens::of(f)); pads.prepare(*dev,f); dev->endFrame(); list.clear(); pads.wants(list); for (const auto& w:list) { const auto t0=std::chrono::steady_clock::now(); gw::Pads::grow(pond,w.tile,bytes); grew+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); ++asked; pads.give(*dev,3,w.tile,bytes.data(),bytes.size()); } }
    dev->beginFrame(W,H); air.prepare(*dev,f,gw::Lens::of(f)); sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(high)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }
    const auto t0=std::chrono::steady_clock::now(); pads.prepare(*dev,f); const double cpu=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); pads.shadow(*dev,f); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p); { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[20]={tx,ty,-proj.at(2,2),proj.at(2,3),v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0,float(high),under ? 1.f : 0.f,float(f.unit),0}; back.use(*dev); sun(); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    pads.opaque(*dev,f); pads.blend(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> q) { if (w>0) stbi_write_jpg(argv[1],w,h,4,q.data(),92); }); dev->endFrame();
    std::printf("%s: %zu plants, %zu cells, %.0f triangles, prepare %.2f ms; %d tiles grown, %.2f ms each; brush %.3g%s%s\n",argv[1],pads.plants(),pads.cells(),pads.triangles(),cpu,asked,grew/std::max(asked,1),pads.brush(3,f.eye,0),dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str());
    return 0;
}
