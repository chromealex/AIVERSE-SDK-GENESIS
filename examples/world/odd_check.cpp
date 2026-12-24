// Stills of the odd stars alone on a headless GLES 3 context: Supergiant.h, Dwarf.h, Pair.h, and what Star.h does for turning and close stars.
//   odd_check KIND OUT.jpg LAT LON RADII [key=value ...]
// RADII: how far the eye is from the centre. Keys: w h fov pitch heading, seconds and frames (OUT has to hold %02d), exposure, phone=1,
// and the numbers of the kind, see main(). Prints the time of a frame, which here is that of a software driver.
#include "Dwarf.h"
#include "Pair.h"
#include "Star.h"
#include "Supergiant.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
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

/// Colour of a body of this heat beside the Sun's light, as GenesisStar.linear() of star.js gives it.
static void tint(float* out, double kelvin) {
    double c[3]; for (int i=0;i<3;++i) { const double um[3]={.61,.55,.465}; const auto light=[&](double t) { return 1/std::expm1(14387.77/(um[i]*t)); }; c[i]=light(kelvin)/light(5772); }
    const double y=c[0]*.2126+c[1]*.7152+c[2]*.0722; for (int i=0;i<3;++i) out[i]=float(c[i]/y);
}

/// Both stars of a pair and the gas between them. The frame is that of the gaining one, the other stands at `to`.
struct Both final : gw::Layer {
    gw::StarBody stars; gw::Pairs gas; Vec to; double second=1; std::string error;
    Both(bool phone) : stars(phone ? gw::StarQuality::phone() : gw::StarQuality{}), gas(phone ? gw::PairQuality::phone() : gw::PairQuality{}) {}
    const char* name() const override { return "both"; }
    gw::Frame other(gw::Frame f) const { f.body=1; f.eye=f.eye-to; f.radius=second; const double r=genesis::planet::length(f.eye); f.altitude=std::max(r-second,1.); f.pixels=std::asin(std::min(second/r,1.))/(2*std::tan(f.camera.fovY*.5)/f.height); return f; }
    bool init(gfx::Device& d) override { const bool ok=stars.init(d) && gas.init(d); error=stars.error()+gas.error(); return ok; }
    void prepare(gfx::Device& d, const gw::Frame& f) override { gas.prepare(d,f); stars.prepare(d,f); stars.prepare(d,other(f)); }
    void opaque(gfx::Device& d, const gw::Frame& f) override { stars.opaque(d,f); stars.opaque(d,other(f)); }
    void blend(gfx::Device& d, const gw::Frame& f) override { stars.blend(d,f); stars.blend(d,other(f)); gas.blend(d,f); }
};

int main(int argc, char** argv) {
    if (argc<6) { std::fprintf(stderr,"odd_check KIND OUT.jpg LAT LON RADII [key=value ...]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const std::string kind=argv[1];
    const auto arg=[&](const char* key, double other) { const std::size_t n=std::strlen(key); for (int i=6;i<argc;++i) if (!std::strncmp(argv[i],key,n) && argv[i][n]=='=') return std::atof(argv[i]+n+1); return other; };
    const double lat=std::atof(argv[3]), lon=std::atof(argv[4]), far=std::atof(argv[5]), rad=genesis::planet::kPi/180, sun=695700e3; const bool phone=arg("phone",0)>0; const float exposure=float(arg("exposure",1));
    gw::Frame f; f.width=int(arg("w",800)); f.height=int(arg("h",600)); f.camera.fovY=float(arg("fov",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.dt=0;

    gw::Supergiants super(phone ? gw::SupergiantQuality::phone() : gw::SupergiantQuality{});
    gw::Layer* layer=nullptr; std::function<void(double)> run; const std::string* error=nullptr;
    if (kind=="supergiant") {
        gw::SupergiantSpec s; s.radius=arg("suns",764)*sun; s.kelvin=arg("kelvin",3600); s.mass=arg("mass",17.5); s.cells=int(arg("cells",9)); s.lump=arg("lump",s.lump); s.mist=arg("mist",s.mist); s.seed=std::uint32_t(arg("seed",1)); tint(s.tint,s.kelvin);
        f.radius=s.radius; super.add(0,s); super.instant(true); super.exposure(exposure); layer=&super; error=&super.error(); run=[&](double t) { super.run(t); };
    }
    gw::Dwarfs dwarf(phone ? gw::DwarfQuality::phone() : gw::DwarfQuality{});
    if (kind=="dwarf") {
        gw::DwarfSpec s; s.radius=arg("suns",.102)*sun; s.kelvin=arg("kelvin",1305); s.gaps=arg("gaps",s.gaps); s.belts=arg("belts",s.belts); s.ice=arg("ice",0)>0; s.seed=std::uint32_t(arg("seed",1));
        f.radius=s.radius; dwarf.add(0,s); dwarf.instant(true); dwarf.exposure(exposure); layer=&dwarf; error=&dwarf.error(); run=[&](double t) { dwarf.run(t); };
    }
    gw::StarBody star(phone ? gw::StarQuality::phone() : gw::StarQuality{});
    if (kind=="star") {      // spin: hours; q, apart (Suns), azimuth: a close neighbour; face: how much brighter one half is
        gw::StarSpec s; s.radius=arg("suns",1)*sun; s.kelvin=arg("kelvin",5772); s.gravity=arg("mass",1)*1.32712440018e20/(s.radius*s.radius); s.spots=s.gilded=false; s.spin=arg("spin",0)*3600; s.face=Vec{1,0,0}*arg("face",0); tint(s.tint,s.kelvin);
        f.radius=s.radius; star.add(0,s); if (arg("q",0)>0) star.partner(0,genesis::planet::direction(0,arg("azimuth",0))*(arg("apart",4)*sun),arg("q",0)*s.gravity*s.radius*s.radius);
        star.instant(true); star.exposure(exposure); layer=&star; error=&star.error(); run=[&](double t) { star.run(t*60); };
    }
    Both both(phone); double reach=0;
    if (kind=="pair") {      // RADII are distances between the two here; the giving star stands at longitude 0
        const auto one=[&](double suns, double mass, double kelvin) { gw::StarSpec s; s.radius=suns*sun; s.kelvin=kelvin; s.gravity=mass*1.32712440018e20/(s.radius*s.radius); s.spots=s.gilded=false; tint(s.tint,kelvin); return s; };
        const double apart=arg("apart",2.05)*sun, m1=arg("mass",.94), m2=arg("mass2",.59); const auto a=one(arg("suns",.0085),m1,arg("kelvin",20000)), b=one(arg("suns2",.696),m2,arg("kelvin2",4750));
        gw::PairSpec g; g.radius=a.radius; g.q=m2/m1; g.disc=arg("disc",.6)*sun; g.inner=arg("inner",0)*sun; g.high=arg("high",g.high); g.hot=arg("hot",g.hot); g.cool=arg("cool",g.cool); g.spot=arg("spot",g.spot); g.gas=arg("gas",g.gas); g.wide=arg("wide",g.wide); g.rich=arg("rich",g.rich);
        both.to=Vec{apart,0,0}; both.second=b.radius; both.stars.add(0,a); both.stars.add(1,b); both.stars.partner(1,both.to*-1,m1*1.32712440018e20,arg("fill",0),0); if (arg("fill",0)>0) both.stars.partner(0,both.to,m2*1.32712440018e20,arg("fill",0),1); both.stars.instant(true); both.stars.exposure(exposure); both.gas.add(0,g); both.gas.partner(0,{1,0,0},{0,1,0},apart); both.gas.instant(true); both.gas.exposure(exposure);
        if (arg("way",0)>0) for (int i=0;i<both.gas.stream(0)->count;++i) std::printf("%.3f %.3f  %.4f\n",both.gas.stream(0)->at[std::size_t(i)].x,both.gas.stream(0)->at[std::size_t(i)].z,both.gas.stream(0)->wide[std::size_t(i)]);
        f.radius=a.radius; reach=apart; layer=&both; error=&both.error; run=[&](double t) { both.gas.run(t); };
    }
    if (!layer) { std::fprintf(stderr,"no such kind\n"); return 2; }

    const double out=reach>0 ? far*reach : far*f.radius, alt=out-f.radius; f.altitude=alt; f.unit=std::max(alt*.2,1.)/gw::kNear; f.pixels=std::asin(std::min(f.radius/out,1.))/(2*std::tan(f.camera.fovY*.5)/f.height);
    const Vec up=genesis::planet::direction(lat,lon), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=up*out; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-arg("heading",0)*rad))*aiverse::render::quat::axisAngle({1,0,0},float(arg("pitch",-90)*rad)));
    if (!layer->init(*dev)) { std::fprintf(stderr,"%s\n",error->c_str()); return 1; }
    gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",film.error().c_str()); return 1; }
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc dd; dd.width=f.width; dd.height=f.height; dd.format=gfx::PixelFormat::Depth; dd.renderTarget=true; const auto depth=dev->createTexture(dd);
    const int frames=int(arg("frames",1)); bool saved=true;
    for (int i=0;i<frames;++i) {
        const auto t0=std::chrono::steady_clock::now(); if (i) run(arg("seconds",1));
        dev->beginFrame(f.width,f.height); layer->prepare(*dev,f);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); layer->opaque(*dev,f); layer->blend(*dev,f); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        char name[1024]; std::snprintf(name,sizeof name,argv[2],i); bool ok=false;
        dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { ok=w>0 && stbi_write_jpg(name,w,h,4,out.data(),93); }); dev->endFrame(); saved&=ok;
        std::printf("%s %.2f s %s\n",name,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),std::string(dev->lastError()).c_str());
    }
    return saved && dev->lastError().empty() ? 0 : 1;
}
