// Stills of the rings alone, beside a bare planet, on a headless GLES 3 context: what World.cpp does with a layer, without it.
//   genesis_rings_check SOLAR OUT.jpg RADII HEIGHT_M PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT]
// SOLAR: examples/solar. RADII: from the axis, in radii of Saturn. HEADING: 0 looks at the planet, 90 along the orbit; the
// azimuth of the star is counted the same way. PITCH: degrees, -90 looks down. FOV: 49 degrees; environment FOV sets another.
// STONE=metres: the eye goes to that distance from the surface of the nearest block of half a metre or more and looks at it.
// BODY=uranus, neptune, jupiter, haumea, quaoar, chariklo: another planet, Saturn without it; any other name: a planet nobody has measured, of the size of Saturn.
// SECONDS=600: the rings have moved for so long; TEMPO=20: seconds of the ring in a second of a film of FRAMES pictures, 25 a second, OUT.jpg.0001.jpg and so on.
// EXPOSE=5: of the picture. DENSE=1: to the densest place within 800 km.
// CLEAR=metres: the eye climbs along the look until no block is nearer.
#include "Rings.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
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

static const char* kPlanet=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uAt,uTo; };
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
)";
static const char* kPlanetMain=R"(
void main(){ vec3 d=lensRay(vUv), k=vec3(1.,1./uAt.w,1.), e=uAt.xyz*k, v=d*k; float a=dot(v,v), b=dot(e,v), q=b*b-a*(dot(e,e)-1.); if(q<0.) discard; float t=(-b-sqrt(q))/a; if(t<0.) discard;
  vec3 p=uAt.xyz+d*t, n=normalize(p*k*k); float mu=dot(n,uTo.xyz), lat=asin(clamp(normalize(p).y,-1.,1.)); vec3 c=pow(texture(tex0,vec2(atan(-p.z,p.x)/6.2832+.5,.5-lat/3.14159)).rgb,vec3(2.2));
  c*=smoothstep(-.03,.12,mu)*pow(max(mu,0.),.75)*(.55+.45*max(dot(n,-d),0.))*ringShade(p*uTo.w,uTo.xyz); gl_FragDepth=lensDepth(t*uTo.w,lensAlong(d)); o=vec4(rtsEncodeScene(c),1.); }
)";
static const char* kFilm=R"(
layout(std140) uniform U0 { vec4 uGain; }; uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ o=vec4(pow(aces(texture(tex0,vUv).rgb*uGain.x),vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_rings_check SOLAR OUT.jpg RADII HEIGHT_M PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    namespace gfx=aiverse::gfx; namespace render=aiverse::render;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string who=std::getenv("BODY") ? std::getenv("BODY") : "saturn", solar=std::string(argv[1])+"/"+who+"/"; const double rad=genesis::planet::kPi/180; const auto arg=[&](int i) { return std::atof(argv[i]); };
    gw::RingSet set=gw::ringsOf(who); if (who=="saturn") set.gain=1;
    struct Size { const char* id; double radius, flat, inner, outer; }; for (const Size& q:{Size{"jupiter",71492e3,.0649,1.40,2.56},Size{"uranus",25559e3,.0229,1.60413,2.03451},Size{"neptune",24764e3,.0171,1.61525,2.5844},Size{"haumea",774.1e3,.331,2230/774.1,2345/774.1},Size{"quaoar",548.7e3,.07,2480/548.7,4160/548.7},Size{"chariklo",124.4e3,.203,379/124.4,402/124.4}}) if (who==q.id) { set.radius=q.radius; set.flattening=q.flat; set.inner=q.inner; set.outer=q.outer; }
    int n=0, mapW=0, mapH=0;
    auto* profile=stbi_load((solar+"rings.png").c_str(),&set.profileWidth,&set.profileHeight,&n,4); auto* map=stbi_load((solar+"color.jpg").c_str(),&mapW,&mapH,&n,4); set.profile=profile;
    if (!map) { mapW=mapH=1; map=static_cast<stbi_uc*>(std::malloc(4)); std::fill(map,map+4,stbi_uc(150)); }       // a small world has no map
    if (!profile) { std::fprintf(stderr,"no pictures in %s\n",solar.c_str()); return 1; }
    gw::Frame f; f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540; f.radius=set.radius; f.pixels=1000; f.dt=1/60.f;
    const double lon=std::getenv("LON") ? std::atof(std::getenv("LON"))*rad : .7, high=arg(7)*rad, to=(arg(6)-arg(8))*rad; const Vec up{0,1,0}, out{std::cos(lon),0,std::sin(lon)}, right=genesis::planet::cross(up,out);
    f.eye=out*(arg(3)*set.radius)+up*arg(4); f.altitude=genesis::planet::length(f.eye)-set.radius; f.unit=std::max(1.0,(std::fabs(arg(4))-10)/50);
    // The scene turns with the look, so that the camera needs only its pitch.
    const double h=arg(6)*rad; f.turn[0]=right*std::cos(h)+out*std::sin(h); f.turn[1]=up; f.turn[2]=out*std::cos(h)-right*std::sin(h);
    f.camera.setPose({0,0,0},render::quat::axisAngle({1,0,0},float(arg(5)*rad)));
    f.camera.fovY=std::getenv("FOV") ? float(std::atof(std::getenv("FOV"))*rad) : .85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    f.sun={float(-std::sin(to)*std::cos(high)),float(std::sin(high)),float(-std::cos(to)*std::cos(high))};

    gw::Rings rings; dev->beginFrame(f.width,f.height);
    if (!rings.init(*dev) || !rings.add(*dev,0,set)) { std::fprintf(stderr,"%s\n",rings.error().c_str()); return 1; }
    gfx::TextureDesc md; md.width=mapW; md.height=mapH; md.mipmaps=true; md.data=map; const auto planet=dev->createTexture(md); stbi_image_free(map); stbi_image_free(profile);
    gw::Program film; const std::string body=std::string(gw::kPlaceGlsl)+kPlanet+gw::kLensGlsl+gw::Rings::shadeGlsl(1,1)+kPlanetMain;
    gfx::ShaderDesc sd; sd.glslVertex=gw::kFullScreen; sd.glslFragment=body.c_str(); sd.textureSlots=2; sd.uniformSlots=2; sd.label="bare planet"; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd);
    if (!pipe.valid() || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",dev->lastError().c_str(),film.error().c_str()); return 1; }
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc zd; zd.width=f.width; zd.height=f.height; zd.format=gfx::PixelFormat::Depth; zd.filter=gfx::Filter::Nearest; zd.renderTarget=true; const auto z=dev->createTexture(zd);
    const auto lens=gw::Lens::of(f); struct { float lens[4]; render::float4 x,y,z; float clip[4]; render::float4 at,to; } v{};
    std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.at=gw::pack(f.eye*(1/set.radius),1-set.flattening);
    v.to=gw::pack(genesis::planet::normalize(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)),set.radius);
    if (std::getenv("DENSE")) { Vec best=f.eye; double least=2; for (int i=-4000;i<=4000;++i) { const Vec p=f.eye+f.turn[2]*0.0+out*(i*200.); const double t=rings.through(0,p); if (t<least) { least=t; best=p; } } f.eye=best; std::printf("%.5f radii, passes %.3f\n",std::hypot(best.x,best.z)/set.radius,least); v.at=gw::pack(f.eye*(1/set.radius),1-set.flattening); }
    const double stone=std::getenv("STONE") ? std::atof(std::getenv("STONE")) : 0, clear=std::getenv("CLEAR") ? std::atof(std::getenv("CLEAR")) : 0;
    const auto place=[&] { v.at=gw::pack(f.eye*(1/set.radius),1-set.flattening); };
    if (stone>0) {
        const auto b=rings.pick(0,f.eye,.2); if (b.radius<=0) { std::fprintf(stderr,"no block here\n"); return 1; }
        const auto c=f.camera.rotation.rotate({0,0,-1}); f.eye=b.at-(f.turn[0]*double(c.x)+f.turn[1]*double(c.y)+f.turn[2]*double(c.z))*(b.radius*1.2+stone); f.unit=1; place();
        std::printf("block of %.2f m, others at %.2f m\n",b.radius,rings.closest(0,f.eye).gap);
    } else if (clear>0) for (int i=0;i<400;++i) { if (i%20==0) rings.prepare(*dev,f); if (rings.closest(0,f.eye).gap>clear) break; f.eye=f.eye-f.turn[2]*.1; place(); }
    // Time goes by as in the scene: the eye flies with the ring, the star and the sky stay behind.
    const double spin=(who=="uranus" ? -501.1600928 : who=="neptune" ? 541.1397757 : who=="jupiter" ? 870.536 : who=="haumea" ? 2206.7 : who=="quaoar" ? 488.7 : who=="chariklo" ? 1233.6 : 810.7939024)*rad/86400, tempo=std::getenv("TEMPO") ? std::atof(std::getenv("TEMPO")) : 0;
    Vec star=genesis::planet::normalize(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z));
    const auto pass=[&](double seconds) {
        const auto about=[](Vec q, double a) { const double c=std::cos(a), n=std::sin(a); return Vec{q.x*c-q.z*n,q.y,q.x*n+q.z*c}; };
        const double a=rings.run(0,seconds,spin,rings.ride(0,f.eye)); f.eye=about(f.eye,a); for (auto& t:f.turn) t=about(t,a); star=about(star,spin*seconds);
        f.sun={float(genesis::planet::dot(star,f.turn[0])),float(genesis::planet::dot(star,f.turn[1])),float(genesis::planet::dot(star,f.turn[2]))};
        const auto l=gw::Lens::of(f); v.x=gw::pack(l.x); v.y=gw::pack(l.y); v.z=gw::pack(l.z); v.to=gw::pack(star,set.radius); place();
    };
    if (const char* q=std::getenv("SECONDS")) { rings.prepare(*dev,f); pass(std::atof(q)); }
    const auto save=[&](const std::string& to, double& mean) { bool ok=false; dev->captureTexture(shot,[&](int w,int hh,std::vector<std::uint8_t> px) { for (std::size_t i=0;i<px.size();i+=4) mean+=px[i+1]; mean/=std::max<std::size_t>(px.size()/4,1); ok=w>0 && stbi_write_jpg(to.c_str(),w,hh,4,px.data(),93); }); return ok; };
    const auto show=[&] { gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={std::getenv("EXPOSE") ? float(std::atof(std::getenv("EXPOSE"))) : 1.2f,0,0,0}; dev->setUniforms(0,gain,sizeof(gain)); dev->draw(3); dev->endPass(); };
    const int frames=std::getenv("FRAMES") ? std::atoi(std::getenv("FRAMES")) : 1; double cpu=0; const auto t0=std::chrono::steady_clock::now();
    for (int i=0;i<frames;++i) {
        if (i) { dev->endFrame(); dev->beginFrame(f.width,f.height); if (tempo>0) pass(tempo/25); }
        const auto c0=std::chrono::steady_clock::now(); rings.prepare(*dev,f); cpu=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-c0).count();
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p);
        rings.opaque(*dev,f); dev->setPipeline(pipe); rings.bindShade(*dev,f,1,1); dev->setTexture(0,planet); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3); rings.blend(*dev,f); dev->endPass();
        if (tempo>0) { char name[16]; std::snprintf(name,sizeof(name),".%04d.jpg",i); double m=0; show(); save(std::string(argv[2])+name,m); }
    }
    double mean=0; show(); const bool saved=save(argv[2],mean); dev->endFrame();
    std::printf("%s blocks %d casting %d, gather %.1f, prepare %.1f ms, mean %.1f, %.1f s%s%s\n",argv[2],rings.drawn(),rings.casting(),rings.gatherMs(),cpu,mean,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    rings.shutdown(*dev); return saved ? 0 : 1;
}
