// Is a cloud of a giant the same cloud wherever the eye is? On a headless GLES 3 context.
//   genesis_giant_steady_check SOLAR BODY [LAT LON [OUT_PREFIX]]
// Takes a level square of air that stands still over the planet, asks volumeMatter() for it as the march does, from an eye that
// moves aside, comes nearer, waits, or has fewer pixels, and prints how much of the picture of the clouds changed: 0 the same clouds, 100 others.
// Fails when moving the eye changes them. What a nearer eye sees more of is let through up to a limit. OUT_PREFIX: writes the squares as pictures.
#include "Giant.h"
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace genesis::world {
static constexpr int kSide=256;
struct GiantProbe {
    Program draw; gfx::TextureHandle shot;
    bool init(gfx::Device& dev) {
        shot=target(dev,kSide,kSide,gfx::PixelFormat::RGBA8,false,"probe");
        return draw.init(dev,"giant probe",{std::string("layout(std140) uniform U0 { vec4 qAt,qE,qN; };\n#define uFoot qAt.w\n#define uJit 0.\nin vec2 vUv;\n")+VolumePass::kShared+Giant::hooks()+R"(
layout(location=0) out vec4 o;
void main(){ vec2 v=vUv*2.-1.; vec3 p=qAt.xyz+qE.xyz*v.x+qN.xyz*v.y; vec4 m=volumeMatter(p,max(length(p)*uFoot,1e-3)); o=vec4(vec3(1.-exp(-m.a*3e4)),1.); }
)",6,3,{gfx::PixelFormat::RGBA8}});
    }
    /// at: middle of the square on the planet, metres from its middle; the eye is that of the last prepare().
    std::vector<std::uint8_t> ask(gfx::Device& dev, Giant& g, const Frame& f, Vec at, Vec e, Vec n, double half) {
        auto& p=*g.find(0); const Vec v=at-f.eye; const double foot=2*p.lens.wide[1]/foots; const float4 u[3]={pack(v,foot),pack(e*half),pack(n*half)};
        openTargets(dev,{shot},true,true); draw.use(dev); dev.setTexture(0,g.noise_.body()); dev.setTexture(1,p.table); dev.setTexture(2,g.none_); for (int j=0;j<Giant::kSheets;++j) dev.setTexture(3+j,p.sheets[j]);
        dev.setUniforms(0,u,sizeof u); dev.setUniforms(1,&p.block,sizeof p.block); dev.setUniforms(2,&p.storm,sizeof p.storm); dev.draw(3); dev.endPass();
        std::vector<std::uint8_t> out; dev.captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> px) { for (int i=0;i<w*h;++i) out.push_back(px[std::size_t(i)*4]); }); return out;
    }
    double foots=410;           // rows of the march
};
}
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
/// Four by four points together: the square asks single points 2 km apart, and at the ragged edge of a cloud a metre decides over one.
static std::vector<double> coarse(const std::vector<std::uint8_t>& a) { constexpr int n=gw::kSide/4; std::vector<double> o(std::size_t(n*n)); for (std::size_t i=0;i<a.size();++i) o[i/gw::kSide/4*n+i%gw::kSide/4]+=a[i]/16.; return o; }
/// 0: the same clouds; 100: as unlike as two pictures that have nothing in common.
static double differ(const std::vector<std::uint8_t>& a_, const std::vector<std::uint8_t>& b_) {
    const auto a=coarse(a_), b=coarse(b_);
    double ma=0, mb=0, aa=0, bb=0, d=0; const double n=double(a.size()); for (std::size_t i=0;i<a.size();++i) { ma+=a[i]/n; mb+=b[i]/n; }
    for (std::size_t i=0;i<a.size();++i) { aa+=(a[i]-ma)*(a[i]-ma)/n; bb+=(b[i]-mb)*(b[i]-mb)/n; d+=(a[i]-b[i])*(a[i]-b[i])/n; } return 100*std::sqrt(d/std::max(aa+bb,32.));
}

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"genesis_giant_steady_check SOLAR BODY [LAT LON [OUT_PREFIX]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const std::string solar=std::string(argv[1])+"/", id=argv[2];
    const auto text=[](const std::string& p) { std::ifstream in(p,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    const auto list=aiverse::Json::parse(text(solar+"bodies.json")); gw::GiantLook look; double au=1;
    for (const auto& b:list["bodies"].items()) if (b["id"].str()==id) { const auto& v=b["view"]; look.radius=v["radiusKm"].toDouble()*1000; look.flat=v["flattening"].toDouble(); look.gain=v["gain"].toDouble(1); look.air=v["air"].toDouble(.001); au=b["facts"]["distanceKm"].toDouble()/1.496e8; look.read(v); }
    gw::Giant giant; giant.instant(true); dev->beginFrame(64,36); const std::string book=text(solar+"dive.json");
    gw::GiantProbe probe; if (!giant.init(*dev) || !giant.file(*dev,reinterpret_cast<const std::uint8_t*>(book.data()),book.size()) || !probe.init(*dev)) { std::fprintf(stderr,"%s %s\n",giant.error().c_str(),probe.draw.error().c_str()); return 1; }
    giant.add(0,id,look,1/(au*au)); { gfx::TextureDesc d; int n=0; auto* p=stbi_load((solar+id+"/color.jpg").c_str(),&d.width,&d.height,&n,4); if (!p) { std::fprintf(stderr,"no map\n"); return 1; } d.data=p; d.mipmaps=true; giant.skin(0,dev->createTexture(d),{}); stbi_image_free(p); }
    const double lat=argc>4 ? std::atof(argv[3]) : 18, lon=argc>4 ? std::atof(argv[4]) : -12, flat=1-look.flat;
    struct Stand { Vec at, up, east, north; };
    const auto stand=[&](double la, double lo) { const Vec d=genesis::planet::direction(la,lo); Stand s; s.at=d*(look.radius+giant.level(0,d)); s.up=genesis::planet::normalize({d.x,d.y/flat/flat,d.z}); s.north=genesis::planet::normalize(Vec{0,1,0}-s.up*s.up.y); s.east=genesis::planet::cross(s.north,s.up); return s; };
    const Stand here=stand(lat,lon); const double kmLat=look.radius*genesis::planet::kPi/180/1e3, kmLon=kmLat*std::cos(lat*genesis::planet::kPi/180);
    struct Eye { const char* what; double north, east, high, seconds, rows, limit; };          // km, km, km over 1 bar, s, rows of the march
    static constexpr Eye eyes[]={{"",0,0,300,600,410,0},{"30 km north",30,0,300,600,410,6},{"200 km east",0,200,300,600,410,10},{"350 km north, 350 west",350,-350,300,600,410,14},{"100 km higher",0,0,400,600,410,7},{"twice as high",0,0,600,600,410,9},{"half the height",0,0,150,600,410,14},{"half the pixels",0,0,300,600,290,1},{"a second later",0,0,300,601,410,3}};
    int bad=0; std::vector<std::vector<std::uint8_t>> first; std::vector<double> levels;
    for (const auto& q:eyes) {
        const Stand s=stand(lat+q.north/kmLat,lon+q.east/kmLon); gw::Frame f; f.width=64; f.height=36; f.radius=look.radius; f.pixels=1000; f.dt=1/60.f; f.seconds=q.seconds; f.eye=s.at+s.up*(q.high*1e3); f.altitude=q.high*1e3; f.unit=1e3;
        f.turn[0]=s.east; f.turn[1]=s.up; f.turn[2]=s.north*-1.0; f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({1,0,0},-1.f)); f.sun=f.toSceneAxis(s.up);
        dev->beginFrame(64,36); giant.prepare(*dev,f); probe.foots=q.rows;
        if (levels.empty()) for (const auto& k:giant.air(0)->decks()) if (levels.size()<4) levels.push_back(k.kind==gw::GiantAir::Haze ? k.low+.15*(k.high-k.low) : k.low+.5*(k.high-k.low));
        double worst=0; std::string row; for (std::size_t i=0;i<levels.size();++i) {
            auto px=probe.ask(*dev,giant,f,here.at+here.up*levels[i],here.east,here.north,300e3); if (first.size()<=i) first.push_back(px); const double d=differ(first[i],px); worst=std::max(worst,d); char b[64]; std::snprintf(b,sizeof b," %6.1f",d); row+=b;
            if (argc>5) stbi_write_png((std::string(argv[5])+"-"+std::to_string(i)+"-"+std::to_string(&q-eyes)+".png").c_str(),gw::kSide,gw::kSide,1,px.data(),gw::kSide);
        }
        dev->endFrame(); if (!*q.what) { std::printf("%s, levels of the squares, km:",id.c_str()); for (double l:levels) std::printf(" %.0f",l/1e3); std::printf("\n"); continue; }
        const bool ok=worst<=q.limit; bad+=!ok; std::printf("  %-24s%s  %s\n",q.what,row.c_str(),ok ? "ok" : "CHANGED");
    }
    std::printf("%s%s\n",giant.error().c_str(),dev->lastError().c_str()); giant.shutdown(*dev); return bad ? 1 : 0;
}
