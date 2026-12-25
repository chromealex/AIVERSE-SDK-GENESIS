// Stills of the cloud layer alone, over a bare sphere, on a headless GLES 3 context: what World.cpp does with a layer, without it.
//   genesis_clouds_check MAPS OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [HOURS [SUN_SIDE [plain]]]]
// MAPS: a folder written by genesis_globe. PITCH: degrees above the horizon, -90 looks down. SUN_ELEVATION at that place.
// TURNS=1|2|4 in the environment: points of the march in turns. MOVE="FRAMES YAW SPEED": so many pictures more at 60 a second, turning by YAW degrees and flying
// ahead by SPEED metres a second; the last one is kept. RATE: pictures a second instead of 60.
// HOURS: how much later in the life of the weather. SUN_SIDE: degrees from HEADING to the star, 52 by default. plain: without the light through the clouds.
#include "Clouds.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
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

static const char* kGround=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
in vec2 vUv; layout(location=0) out vec4 o;
)";
static const char* kGroundMain=R"(
void main(){ vec3 d=lensRay(vUv), L=vec3(0.), hL, hT; float g=hit(aEye.xyz,d,aSize.x).x; bool on=g>0.&&g<1e29;
  if(on){ vec3 p=aEye.xyz+d*g, n=normalize(p); float mu=dot(n,aTo.xyz); vec2 q=floor(vec2(atan(-n.z,n.x),asin(n.y))*57.29578/5.); vec3 c=mod(q.x+q.y,2.)>0.?vec3(.10,.12,.07):vec3(.12,.135,.08);
    L=c*(airSun(aSize.x,mu)*max(mu,0.)*cloudLit(d*g,1.)+airSky(mu))*.3183; }
  airHaze(d,on?g:1e30,hL,hT); L=L*hT+hL; gl_FragDepth=on?lensDepth(g,lensAlong(d)):1.; o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_clouds_check MAPS OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [HOURS [SUN_SIDE [plain]]]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    namespace gfx=aiverse::gfx;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string maps=std::string(argv[1])+"/";
    std::ifstream in(maps+"globe.json"); const std::string text{std::istreambuf_iterator<char>(in),{}};
    const auto number=[&](const std::string& key, double other) { const auto i=text.find("\""+key+"\":"); return i==std::string::npos ? other : std::atof(text.c_str()+i+key.size()+3); };
    gw::CloudSky sky; sky.radius=number("radiusKm",6371)*1000; sky.baseM=number("baseM",1000); sky.topM=number("topM",11000); sky.windMS=number("windMS",10); sky.cells=int(number("cells",3));
    sky.air.rayleighPermille=number("rayleighPermille",1000); sky.air.rayleighHeightM=number("rayleighHeightM",8000); sky.air.miePermille=number("miePermille",1000); sky.air.mieHeightM=number("mieHeightM",1200);
    sky.air.ozone=text.find("\"stage\":\"animals\"")!=std::string::npos;
    int channels=0; auto* pixels=stbi_load((maps+"cloud-layer.jpg").c_str(),&sky.layerWidth,&sky.layerHeight,&channels,4); sky.layer=pixels;
    const double lat=std::atof(argv[3]), lon=std::atof(argv[4]), alt=std::atof(argv[5]), rad=genesis::planet::kPi/180, pitch=std::atof(argv[6])*rad, heading=std::atof(argv[7])*rad, high=std::atof(argv[8])*rad;
    gw::Frame f; f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540;
    f.radius=sky.radius; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::max(1.0,alt/50);
    const Vec up=genesis::planet::direction(lat,lon), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=up*(sky.radius+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double sunTo=heading+(argc>12 ? std::atof(argv[12])*rad : .9); const bool plain=argc>13; const Vec sun=up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high); f.sun=f.toSceneAxis(sun);

    gw::CloudQuality quality; if (plain) quality.roof=0; if (const char* t=std::getenv("TURNS")) quality.turns=std::atoi(t); gw::Clouds clouds(quality); clouds.instant(true);
    dev->beginFrame(f.width,f.height);
    if (!pixels || !clouds.init(*dev) || !clouds.add(*dev,0,sky)) { std::fprintf(stderr,"%s\n",clouds.error().c_str()); return 1; }
    stbi_image_free(pixels); if (argc>11) clouds.later(std::atof(argv[11])*3600);
    gw::CloudAir air; air.init(*dev); air.set(sky.air,sky.radius);
    gw::Program ground, film;
    if (!ground.init(*dev,"bare ground",{std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+kGroundMain,5,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Opaque,true}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",ground.error().c_str(),film.error().c_str()); return 1; }
    const auto depth=[&](int w,int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const auto half=[&](int n) { return (n+1)/2; };
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), small=gw::target(*dev,half(f.width),half(f.height),gfx::PixelFormat::RGBA16F,false,"small"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    const auto z=depth(f.width,f.height), zSmall=depth(half(f.width),half(f.height)); f.groundDepth=zSmall; f.groundWidth=half(f.width); f.groundHeight=half(f.height);
    auto lens=gw::Lens::of(f); struct { float lens[4]; aiverse::render::float4 x,y,z; float clip[4]; aiverse::render::float4 more; } v{};
    const auto look=[&] { lens=gw::Lens::of(f); std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.more={2*lens.wide[1]/float(f.height),0,0,0}; }; look();
    // Depth only where it is written: the pipeline above has no depth writes, so the sphere's depth is drawn by its own.
    gfx::ShaderDesc sd; const std::string body=std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+kGroundMain;
    sd.glslVertex=gw::kFullScreen; sd.glslFragment=body.c_str(); sd.textureSlots=5; sd.uniformSlots=3; sd.label="ground"; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd);
    const auto bare=[&](gfx::TextureHandle c, gfx::TextureHandle d) {
        gfx::PassDesc p; p.colorTarget=c; p.depthTarget=d; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); dev->setPipeline(pipe); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3); };
    air.prepare(*dev,f,lens); bare(small,zSmall); dev->endPass(); gw::CloudAir::Block scene=air.block();
    const auto t0=std::chrono::steady_clock::now();
    // The light under the clouds needs their weather, the shafts need that light.
    clouds.prepare(*dev,f); clouds.roof(*dev,f,lens,air,scene); if (!plain) { air.prepare(*dev,f,lens); clouds.prepare(*dev,f); } dev->endFrame(); dev->beginFrame(f.width,f.height);
    if (const char* m=std::getenv("MOVE")) {
        int frames=0; double yaw=0, speed=0, rate=60; std::sscanf(m,"%d %lf %lf",&frames,&yaw,&speed); if (const char* q=std::getenv("RATE")) rate=std::atof(q); clouds.instant(false); f.dt=float(1/rate); const Vec from=f.eye, way=north*std::cos(heading)+east*std::sin(heading);
        for (int i=1;i<=frames;++i) {
            f.eye=from+way*(speed*i/rate); f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading-yaw*rad*i/rate))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); look();
            air.prepare(*dev,f,lens); bare(small,zSmall); dev->endPass(); clouds.prepare(*dev,f); dev->endFrame(); dev->beginFrame(f.width,f.height);
        }
    }
    bare(color,z); clouds.blend(*dev,f); dev->endPass();
    gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s ready %.2f, %.1f s%s%s\n",argv[2],clouds.ready(),std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
