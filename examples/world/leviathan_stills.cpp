// Stills and reels of the giants of the deep without a browser: open water over a flat bed, the sea of Sea.h, the light of Undersea.h, one giant of LeviathanLayer.h.
//   leviathan_stills OUT.jpg KIND DEPTH [SECONDS=40 WIDTH=960 HEIGHT=540]
// KIND: 0 the grazer, 1 the ribbon, 2 the bell. SECONDS: since it set out. In the environment: SEED=3, WARM=15, GRAVITY=9.81 of the planet, SUN=50 degrees, FOV=.92, PHONE=1,
// BED=-2500, LOOK=20_-5: right and up of the way it comes from; EYE=30_5: the eye goes so far right and up;
// REEL=DIR FRAMES=300 RATE=25: pictures of the way from SECONDS on. NEAR=1: no water between, to see the body as a drawing.
#include "CloudAir.h"
#include "LeviathanLayer.h"
#include "Air.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; using gw::Vec; using aiverse::render::quat;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{}; if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}, three[]{EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}, small[]{EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}; if (!eglChooseConfig(d,want,&c,1,&n) || n<1) return false;
    const EGLContext x=eglCreateContext(d,c,EGL_NO_CONTEXT,three); const EGLSurface s=eglCreatePbufferSurface(d,c,small); return x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static const char* kFilm=R"(uniform sampler2D tex0; layout(std140) uniform U0 { vec4 uGain; }; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*uGain.x); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); })";

int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"leviathan_stills OUT.jpg KIND DEPTH [SECONDS WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const auto env=[](const char* n, double other) { const char* v=std::getenv(n); return v ? std::atof(v) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const double rad=gp::kPi/180, R=6.371e6, deep=std::atof(argv[3]), seconds=arg(4,40), bed=env("BED",-2500); const bool phone=env("PHONE",0)>0; gw::CloudAir::lean=phone;
    const Vec up=gp::direction(12,40), east=gp::normalize(gp::cross(Vec{0,1,0},up)), north=gp::cross(up,east);
    gw::CloudAir air; gw::AirModel am; am.ozone=true; gw::SeaModel model; model.radius=R; model.gravity=env("GRAVITY",9.81);
    gw::Sea sea({gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { air.bind(d,n); }},[&](Vec, double) { return bed; },phone); gw::Undersea under(sea,phone);
    gw::LeviathanLayer giants(under,[&](int, Vec) { return bed; },phone); auto kinds=gp::Leviathan::of({model.gravity,env("WARM",15),std::uint32_t(env("SEED",3))}); const int which=std::atoi(argv[2]);
    for (const auto& k:kinds) std::printf("plan %d: %.0f m, %.1f m/s, a stroke in %.1f s, goes by at %.0f m\n",int(k.plan),k.length,k.speed,k.beat,k.berth()); std::erase_if(kinds,[&](const auto& k) { return int(k.plan)!=which; }); if (kinds.empty()) { std::fprintf(stderr,"none of that kind here\n"); return 1; }
    sea.instant(true); under.instant(true); giants.instant(true); sea.set(3,model); under.set(3); under.life().none(); giants.set(3,0,kinds);
    gw::Frame f; f.body=3; f.width=int(arg(5,960)); f.height=int(arg(6,540)); f.radius=R; f.altitude=-deep; f.pixels=1000; f.unit=.3; f.seconds=20; f.dt=.04f; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.;
    double right=0, high=0, lookX=0, lookY=0; if (const char* e=std::getenv("EYE")) std::sscanf(e,"%lf_%lf",&right,&high); if (const char* e=std::getenv("LOOK")) std::sscanf(e,"%lf_%lf",&lookX,&lookY);
    f.camera.fovY=float(env("FOV",.92)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.camera.setPose({0,0,0},quat{}); f.eye=up*(R-deep); const double sunUp=env("SUN",50)*rad; const Vec sun=up*std::sin(sunUp)+(east*.5+north*.866)*std::cos(sunUp); f.sun=f.toSceneAxis(sun);
    dev->beginFrame(f.width,f.height); if (!sea.init(*dev) || !under.init(*dev)) { std::fprintf(stderr,"%s%s\n",sea.error().c_str(),under.error().c_str()); return 1; } if (env("NEAR",0)>0) sea.thin(env("NEAR",0));
    air.init(*dev); air.set(am,R); gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) return 1;
    const auto depth=[&] { gfx::TextureDesc d; d.width=f.width; d.height=f.height; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth();
    f.groundDepth=depth(); f.groundSheet=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"sheet"); f.groundMarks=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"marks"); f.groundWidth=f.width; f.groundHeight=f.height;
    double yaw=0, pitch=0; bool aimed=false;
    const auto frame=[&](bool draw) {
        air.prepare(*dev,f,gw::Lens::of(f)); auto scene=air.block(); { const auto e=f.toSceneAxis(f.eye), s=f.toSceneAxis(sun); scene.eye={e.x,e.y,e.z,float(-deep)}; scene.to={s.x,s.y,s.z,.0047f}; }
        gfx::RenderTargetPassDesc r; r.colorCount=2; r.colors[0].texture=f.groundSheet; r.colors[0].clearColor[3]=60000; r.colors[1].texture=f.groundMarks; r.depth.texture=f.groundDepth; dev->beginRenderTargets(r); dev->endPass();
        sea.prepare(*dev,f); under.prepare(*dev,f); giants.prepare(*dev,f); if (!draw) return;
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sea.blend(*dev,f); under.blend(*dev,f); giants.blend(*dev,f); dev->endPass();
        const float gain[4]={float(env("GAIN",1)),0,0,0}; gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass(); };
    // The camera looks to where it comes from, or after it: the pose follows with a delay, as an eye does.
    const auto aim=[&](double dt) {
        const auto& s=giants.seen(); if (!s.on) return; const Vec d=s.at-f.eye; const double y=std::atan2(gp::dot(d,east),gp::dot(d,north)), q=std::atan2(gp::dot(d,up),std::hypot(gp::dot(d,east),gp::dot(d,north))), k=aimed ? 1-std::exp(-dt/1.4) : 1; aimed=true;
        yaw+=std::remainder(y-yaw,2*gp::kPi)*k; pitch+=(q-pitch)*k; const double a=yaw+lookX*rad, b=pitch+lookY*rad; f.camera.setPose({0,0,0},quat::axisAngle({0,1,0},float(-a))*quat::axisAngle({1,0,0},float(b))); };
    frame(false); giants.meet(0); frame(false); if (!giants.error().empty()) { std::fprintf(stderr,"%s\n",giants.error().c_str()); return 1; } if (!giants.seen().on) { std::fprintf(stderr,"it does not come\n"); return 1; }
    giants.run(seconds); f.eye=up*(R-deep+high)+east*right; frame(false); aim(0); if (!giants.seen().on) { std::fprintf(stderr,"it is gone\n"); return 1; } std::printf("%.0f m to its skin, state %d, %d calls\n",giants.seen().metres,giants.seen().state,giants.seen().calls);
    const auto save=[&](const char* name) { dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { stbi_write_jpg(name,w,h,4,out.data(),93); }); };
    if (const char* to=std::getenv("REEL")) {
        const int n=int(env("FRAMES",300)); const double rate=env("RATE",25); f.dt=float(1/rate); under.instant(false);
        for (int i=0;i<n;++i) { f.seconds+=1/rate; frame(true); aim(1/rate); char name[512]; std::snprintf(name,sizeof name,"%s/%04d.jpg",to,i); save(name); dev->endFrame(); dev->beginFrame(f.width,f.height); if (!giants.seen().on) break; if (i%25==0) std::printf("%d %.0f m state %d calls %d\n",i,giants.seen().metres,giants.seen().state,giants.seen().calls); }
        dev->endFrame(); return 0;
    }
    f.dt=0; frame(false); aim(0); frame(true); save(argv[1]); dev->endFrame(); return 0;
}
