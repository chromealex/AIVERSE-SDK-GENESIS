// Stills of a giant planet alone on a headless GLES 3 context: what World.cpp does with a layer, without it.
//   genesis_giant_check SOLAR BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT]
// CITY="X Y Z": the city of Eola (docs/eola.md) hangs at LAT LON 2150 m under 1 bar and the eye stands there, metres in its axes; HEIGHT is left out.
// SOLAR: examples/solar. HEIGHT: from the level of 1 bar, negative: below it. PITCH: degrees above the horizon, -90 looks down.
// HEADING: from north eastwards; the Sun stands 50 degrees to the right of the look, SUN_ELEVATION over that place. FOV: another
// angle than 49 degrees. LAPS: how many marches to time. FALL: metres a frame, sixteen frames of a descent end at the picture. SECONDS: the clock, lightning hangs on it. UNIT: metres in a unit of the scene, 1 among the blocks of rings.
#include "Giant.h"
#include "Skytown.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_TGA
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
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

static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ o=vec4(pow(aces(texture(tex0,vUv).rgb*1.2),vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<10) { std::fprintf(stderr,"genesis_giant_check SOLAR BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    namespace gfx=aiverse::gfx; namespace render=aiverse::render;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string solar=std::string(argv[1])+"/", id=argv[2]; const double rad=genesis::planet::kPi/180; const auto arg=[&](int i) { return std::atof(argv[i]); };
    const auto text=[](const std::string& p) { std::ifstream in(p,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    const auto list=aiverse::Json::parse(text(solar+"bodies.json")); gw::GiantLook look; double au=1, outer=0;
    for (const auto& b:list["bodies"].items()) if (b["id"].str()==id) {
        const auto& v=b["view"]; look.radius=v["radiusKm"].toDouble()*1000; look.flat=v["flattening"].toDouble(); look.gain=v["gain"].toDouble(1); look.air=v["air"].toDouble(.001); au=b["facts"]["distanceKm"].toDouble()/1.496e8;
        if (v.has("rings")) { look.inner=v["rings"][std::size_t(0)].toDouble(); outer=look.outer=v["rings"][1].toDouble(); look.ringGain=v["ringGain"].toDouble(1); } look.read(v);
    }
    // GAS: a folder with ID.json and ID.tga, its map, written by tools/world/gas_check.mjs: a planet of another star.
    const char* gas=std::getenv("GAS"); aiverse::Json other; if (gas) { other=aiverse::Json::parse(text(std::string(gas)+"/"+id+".json")); look.radius=other["radiusKm"].toDouble()*1000; look.gain=other["mapGain"].toDouble(1); look.air=other["rim"].toDouble(.001); look.read(other); }
    gw::Giant giant; giant.instant(true); dev->beginFrame(960,540); const std::string book=text(solar+"dive.json");
    if (!giant.init(*dev) || !giant.file(*dev,reinterpret_cast<const std::uint8_t*>(book.data()),book.size())) { std::fprintf(stderr,"%s\n",giant.error().c_str()); return 1; }
    if (gas) giant.add(0,id,look,other["giant"]["sunlight"].toDouble(1),other["giant"]); else giant.add(0,id,look,1/(au*au));
    const auto picture=[&](const std::string& name) { gfx::TextureDesc d; int n=0; auto* p=stbi_load((gas ? std::string(gas)+"/"+id+".tga" : solar+id+"/"+name).c_str(),&d.width,&d.height,&n,4); if (!p) return gfx::TextureHandle{}; d.data=p; d.mipmaps=true; const auto t=dev->createTexture(d); stbi_image_free(p); return t; };
    giant.skin(0,picture("color.jpg"),look.outer>0 ? picture("rings.png") : gfx::TextureHandle{});
    gw::Frame f; f.width=argc>11 ? std::atoi(argv[10]) : 960; f.height=argc>11 ? std::atoi(argv[11]) : 540; f.radius=look.radius; f.pixels=1000; f.dt=1/60.f; f.seconds=std::getenv("SECONDS") ? std::atof(std::getenv("SECONDS")) : 0;
    const Vec d=genesis::planet::direction(arg(4),arg(5)); const double k=1-look.flat; const Vec up=genesis::planet::normalize({d.x,d.y/k/k,d.z}), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=d*(look.radius+giant.level(0,d))+up*arg(6); f.altitude=arg(6); f.unit=std::getenv("UNIT") ? std::atof(std::getenv("UNIT")) : std::max(1.0,std::fabs(arg(6))/50);
    const double h=arg(8)*rad, to=h+(std::getenv("SUNAZ") ? std::atof(std::getenv("SUNAZ")) : 50)*rad, high=arg(9)*rad; const Vec ahead=north*std::cos(h)+east*std::sin(h); f.turn[0]=genesis::planet::cross(ahead,up); f.turn[1]=up; f.turn[2]=ahead*-1.0;
    f.camera.setPose({0,0,0},render::quat::axisAngle({1,0,0},float(arg(7)*rad))); f.camera.fovY=std::getenv("FOV") ? float(std::atof(std::getenv("FOV"))*rad) : .85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    f.sun=f.toSceneAxis(up*std::sin(high)+(north*std::cos(to)+east*std::sin(to))*std::cos(high));
    gw::Skytown town([&](int, Vec way) { return giant.level(0,way); }); const char* city=std::getenv("CITY"); if (city) {
        gw::SkytownSpec w; w.lat=arg(4); w.lon=arg(5); w.height=-2150; genesis::world::camp::V e; std::sscanf(city,"%lf %lf %lf",&e.x,&e.y,&e.z); town.set(0,look.radius,w); if (!town.init(*dev)) { std::fprintf(stderr,"%s\n",town.error().c_str()); return 1; }
        f.eye=town.out(e); f.altitude=w.height+e.z; f.unit=std::getenv("UNIT") ? std::atof(std::getenv("UNIT")) : 1; f.sunColor={3.2f,3.1f,2.9f}; }
    gw::Rings rings; bool around=false; if (outer>0) {       // as World.cpp does it
        gw::RingSet s; s.radius=look.radius; s.flattening=look.flat; s.inner=look.inner; s.outer=outer; s.gain=id=="saturn" ? 1.2 : look.ringGain; s.blocks=id=="saturn" || id=="uranus"; if (id!="saturn") { s.wakes.clear(); s.lift=6; }
        int n=0; auto* p=stbi_load((solar+id+"/rings.png").c_str(),&s.profileWidth,&s.profileHeight,&n,4); s.profile=p; around=p && rings.init(*dev) && rings.add(*dev,0,s); stbi_image_free(p); if (!around) std::fprintf(stderr,"%s\n",rings.error().c_str());
    }
    // The star itself stands behind the air, larger than it is there, as a bare disc.
    gw::Program disc; if (!disc.init(*dev,"star",{"layout(std140) uniform U0 { vec4 uAt; }; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec2 q=(vUv-uAt.xy)*vec2(uAt.z,1.); o=vec4(vec3(12.)*step(length(q),uAt.w),1.); }",0,1,{gfx::PixelFormat::RGBA16F}})) return 1;
    gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) return 1;
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc zd; zd.width=f.width; zd.height=f.height; zd.format=gfx::PixelFormat::Depth; zd.filter=gfx::Filter::Nearest; zd.renderTarget=true; const auto z=dev->createTexture(zd);
    dev->endFrame(); dev->beginFrame(f.width,f.height); const auto t0=std::chrono::steady_clock::now(); giant.prepare(*dev,f); if (const char* laps=std::getenv("LAPS")) { giant.instant(false); glFinish(); const auto t=std::chrono::steady_clock::now(); const int n=std::max(1,std::atoi(laps)); for (int i=0;i<n;++i) giant.prepare(*dev,f); glFinish(); std::printf("a march takes %.0f ms, ",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()/n); } if (const char* fall=std::getenv("FALL")) { giant.instant(false); for (int i=0;i<16;++i) { f.eye=f.eye-up*std::atof(fall); f.altitude-=std::atof(fall); f.seconds+=1/60.; giant.prepare(*dev,f); } } if (around) rings.prepare(*dev,f); f.seconds+=.03;
    gfx::PassDesc s; s.colorTarget=color; s.depthTarget=z; s.clearColor[0]=s.clearColor[1]=s.clearColor[2]=0; dev->beginPass(s); { const auto l=gw::Lens::of(f); const Vec to=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z); const double z=-genesis::planet::dot(to,l.z); const float u[4]={float(genesis::planet::dot(to,l.x)/z/l.wide[0]*.5+.5),float(genesis::planet::dot(to,l.y)/z/l.wide[1]*.5+.5),float(f.width)/f.height,float(z>0 ? .006 : 0)}; disc.use(*dev); dev->setUniforms(0,u,sizeof u); dev->draw(3); } giant.opaque(*dev,f); if (city) { for (int i=0;i<24;++i) town.prepare(*dev,f); struct { render::mat4 viewProj, more[2]; render::float4 rest[12]; render::mat4 farther; render::float4 sunFar; } u{}; static_assert(sizeof u==464); u.viewProj=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view(); dev->setUniforms(1,&u,sizeof u); town.opaque(*dev,f); } if (around) { rings.opaque(*dev,f); rings.blend(*dev,f); } giant.blend(*dev,f); dev->endPass();
    gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    bool saved=false; double mean=0;
    dev->captureTexture(shot,[&](int w,int hh,std::vector<std::uint8_t> px) { for (std::size_t i=0;i<px.size();i+=4) mean+=px[i+1]; mean/=std::max<std::size_t>(px.size()/4,1); saved=w>0 && stbi_write_jpg(argv[3],w,hh,4,px.data(),93); }); dev->endFrame();
    std::printf("%s mean %.1f, %.1f s",argv[3],mean,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count());
    if (const auto* a=giant.air(0)) { const auto r=a->reading(arg(6)/giant.unit(0),look.radius/giant.unit(0)); std::printf(", %.3g bar, %.0f K, %.0f m/s, light %.2g, end %.0f km",r.bar,r.kelvin,r.wind,r.light,a->end()/1000); for (const auto& q:a->decks()) std::printf(" | %.0f..%.0f",q.low/1000,q.high/1000); }
    std::printf(" %s %s\n",giant.error().c_str(),dev->lastError().c_str()); giant.shutdown(*dev); return saved ? 0 : 1;
}
