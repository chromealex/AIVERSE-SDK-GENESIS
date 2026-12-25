// Stills of Smokes.h over a bare sphere, on a headless GLES 3 context.
//   genesis_smokes_check OUT.jpg PLACE DISTANCE_M PITCH HEADING SUN_ELEVATION SECONDS [WIDTH HEIGHT AIM_M]
// PLACE: an id of kSmokePlaces. The eye looks at a point AIM_M over the mouth from DISTANCE_M away; PITCH: degrees above the horizon it looks
// at, below zero down; SUN_ELEVATION at that place, the Sun stands 50 degrees to the right.
#include "Smokes.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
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
  if(on){ vec3 p=aEye.xyz+d*g, n=normalize(p); float mu=dot(n,aTo.xyz); vec2 q=floor(vec2(atan(-n.z,n.x),asin(n.y))*57.29578*uMore.y); vec3 c=mod(q.x+q.y,2.)>0.?vec3(.045,.06,.05):vec3(.05,.066,.055);
    L=c*(airSun(aSize.x,mu)*max(mu,0.)+airSky(mu))*.3183; }
  airHaze(d,on?g:1e30,hL,hT); L=L*hT+hL; gl_FragDepth=on?lensDepth(g,lensAlong(d)):1.; o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<8) { std::fprintf(stderr,"genesis_smokes_check OUT.jpg PLACE DISTANCE_M PITCH HEADING SUN_ELEVATION SECONDS [WIDTH HEIGHT AIM_M]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    namespace gfx=aiverse::gfx; namespace gp=genesis::planet;
    const gw::SmokePlace* place=nullptr; for (const auto& p:gw::kSmokePlaces) if (p.id==argv[2]) place=&p;
    if (!place) { std::fprintf(stderr,"no such place\n"); return 2; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const double rad=gp::kPi/180, away=std::atof(argv[3]), pitch=std::atof(argv[4])*rad, heading=std::atof(argv[5])*rad, high=std::atof(argv[6])*rad, R=6371000;
    gw::Frame f; f.width=argc>9 ? std::atoi(argv[8]) : 960; f.height=argc>9 ? std::atoi(argv[9]) : 540; const double aim=argc>10 ? std::atof(argv[10]) : place->tall*.5;
    const Vec up=gp::direction(place->lat,place->lon), north=gp::normalize(Vec{0,1,0}-up*up.y), east=gp::cross(north,up), to=(north*std::cos(heading)+east*std::sin(heading))*std::cos(pitch)+up*std::sin(pitch);
    f.radius=R; f.eye=up*(R+place->up+aim)-to*away; f.altitude=gp::length(f.eye)-R; f.pixels=1000; f.dt=1/60.f; f.seconds=std::atof(argv[7]); f.unit=std::max(1.0,away/50); f.body=0;
    if (f.altitude<=0) { std::fprintf(stderr,"the eye is under the ground\n"); return 2; }
    f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double sunTo=heading+50*rad; const Vec sun=up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high); f.sun=f.toSceneAxis(sun);
    dev->beginFrame(f.width,f.height);
    gw::CloudAir sheets; gw::AirModel model; model.ozone=true; if (!sheets.init(*dev)) { std::fprintf(stderr,"%s\n",sheets.error().c_str()); return 1; } sheets.set(model,R);
    const auto lens=gw::Lens::of(f); sheets.prepare(*dev,f,lens);
    gw::Air air; air.sheets=&sheets; air.airy=true; air.block=sheets.block(); { const auto e=f.toSceneAxis(f.eye), s=f.toSceneAxis(sun); air.block.eye={e.x,e.y,e.z,float(f.altitude)}; air.block.to={s.x,s.y,s.z,.0047f}; }
    gw::Smokes smokes([](int, Vec) { return 0.; },[&](int) { return &air; }); smokes.body(0); smokes.instant(true); smokes.choose(place->id);
    gw::Program film; if (!smokes.init(*dev) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",smokes.error().c_str(),film.error().c_str()); return 1; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const int w2=(f.width+1)/2, h2=(f.height+1)/2;
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), small=gw::target(*dev,w2,h2,gfx::PixelFormat::RGBA16F,false,"small"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    const auto z=depth(f.width,f.height), zSmall=depth(w2,h2); f.groundDepth=zSmall; f.groundWidth=w2; f.groundHeight=h2;
    struct { float lens[4]; aiverse::render::float4 x,y,z; float clip[4]; aiverse::render::float4 more; } v{};
    std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.more={2*lens.wide[1]/float(f.height),float(1/std::max(away*2e-6,1e-7)),0,0};
    const std::string body=std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+kGroundMain;
    gfx::ShaderDesc sd; sd.glslVertex=gw::kFullScreen; sd.glslFragment=body.c_str(); sd.textureSlots=3; sd.uniformSlots=3; sd.label="ground";
    gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd);
    if (!pipe.valid()) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    const auto bare=[&](gfx::TextureHandle c, gfx::TextureHandle d) {
        gfx::PassDesc p; p.colorTarget=c; p.depthTarget=d; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); dev->setPipeline(pipe); sheets.bind(*dev,0); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3); };
    bare(small,zSmall); dev->endPass();
    const auto t0=std::chrono::steady_clock::now();
    for (int k=0;k<200 && !smokes.shown();++k) {        // its programs are built behind the picture; the worker's answer comes at once
        smokes.prepare(*dev,f); std::vector<gw::Want> wants; smokes.wants(wants);
        for (const auto& w:wants) { std::vector<std::uint8_t> bytes; gw::growGas(bytes); smokes.give(*dev,0,w.tile,bytes.data(),bytes.size()); }
        dev->endFrame(); dev->beginFrame(f.width,f.height);
    }
    bare(color,z); smokes.blend(*dev,f); dev->endPass();
    gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    bool saved=false;
    dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s %s, %.1f s%s%s\n",argv[1],smokes.shown() ? "drawn" : "NOTHING",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str());
    return saved && smokes.shown() ? 0 : 1;
}
