// Stills of the giant waves of Surge.h over a knee-deep sea, on a headless GLES 3 context: what World.cpp does with the layers, without clouds.
//   genesis_surge_stills OUT.jpg METRES HEIGHT PITCH TURN SUN_ELEVATION SUN_SIDE [WIDTH HEIGHT SECONDS LATITUDE]
// METRES: from the eye to the crest that comes; below zero it has passed. HEIGHT: of the eye over the water it stands on. PITCH: degrees over the horizon.
// TURN: degrees from the crest to the right. SUN_SIDE: degrees from the crest to the star. Environment: BED=0.5 depth of the sea, m, EVEN=1 the same everywhere, else hollows between the shoals; FOV radians; SHIFT of the middle of the lens, as beside the panels of the page; PHONE=1; GAIN; WIND; DISC: radians, the light comes from the disc of a black hole; its shape hangs in the sky.
// FRAMES=n with FPS=24, FROM=k, EACH=1: OUT is a pattern as f-%04d.jpg, the eye stands still over one place and the wave goes; every EACH-th picture from the k-th.
// LINE=.01: the eye floats so many metres over the water, below zero under it, as World.cpp has it near the surface, with the line of the water on the glass and Undersea.h below it; HEIGHT counts for nothing then. SUN_SIDE counts from the crest, LATITUDE tells how the disc lies.
#include "Surge.h"
#include "Sea.h"
#include "Undersea.h"
#include "WaterlinePass.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
static const char* kBack=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,uAt; };      // more: depth of the bed, a pixel at one metre; at: height of the eye over the still sea, 1 under water
in vec2 vUv;
)";
static const char* kBackMain=R"(
void main(){ vec3 d=lensRay(vUv); float H=uAt.x+uMore.x, B=dot(d,normalize(aEye.xyz))*(aSize.x+uAt.x), q0=B*B-H*(2.*(aSize.x+uAt.x)-H); bool on=B<0.&&q0>0.; float t=on?H*(2.*(aSize.x+uAt.x)-H)/(-B+sqrt(q0)):6e4; vec3 p=d*t, up=normalize(aEye.xyz+p), alb=vec3(.165,.166,.158); float low=uMore.z>0.?0.:20.*smoothstep(.35,1.,sin(p.x/610.+1.)*sin(p.z/430.+p.x/900.)+.2*sin(p.x/97.)*sin(p.z/71.))+.12*sin(p.x/53.)*sin(p.z/37.)+.02*sin(p.z/.9+p.x/3.);
  gl_FragDepth=on?lensDepth(t,lensAlong(d)):1.;
#ifdef SHEET
  o=vec4(on?alb:vec3(0.),on?-uMore.x-low:6e4); b=vec4(0.,0.,0.,1.);
#else
  vec3 L=vec3(0.), hL, hT; if(on){ float mu=dot(up,aTo.xyz); L=alb*(airSun(aSize.x,mu)*max(mu,0.)+airSky(mu))*.3183; } else L=vec3(40.)*smoothstep(.99995,.99997,dot(d,aTo.xyz))*step(starHalf(),0.)*airTrans(aSize.x+1.,dot(up,aTo.xyz))+aSun.rgb*starDisc(d,vec3(0.,1.,0.),.012)/(1.+.6*starDisc(d,vec3(0.,1.,0.),.012))*airTrans(aSize.x+1.,dot(up,aTo.xyz));
  if(on){ vec3 E=normalize(cross(vec3(0.,1.,0.),up)), N=cross(up,E); vec2 m=vec2(dot(p,E),dot(p,N)); float k=smoothstep(.12,.03,t*uMore.y), r=sin(m.x*14.+2.*sin(m.y*1.3)+sin(m.x*.7)); L*=1.+.45*r*k*dot(aTo.xyz,E)+.12*sin(m.x*3.1+m.y*2.3)*sin(m.y*1.7-m.x); }      // ripples of the silt
  if(on&&uAt.y>.5){ o=vec4(rtsEncodeScene(L),1.); return; }
  airHaze(d,on?t:1e30,hL,hT); o=vec4(rtsEncodeScene(L*hT+hL),1.);
#endif
}
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*uGain.x); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<8) { std::fprintf(stderr,"genesis_surge_stills OUT.jpg METRES HEIGHT PITCH TURN SUN_ELEVATION SUN_SIDE [WIDTH HEIGHT SECONDS LATITUDE]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; };
    const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const double rad=genesis::planet::kPi/180, R=7008100, bed=env("BED",.5), jd=2461398.25; const bool phone=std::getenv("PHONE");
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    gw::Waterline line; gw::WaterlinePass glass; gw::CloudAir air; gw::AirModel am; am.ozone=false; am.rayleighPermille=1144; am.miePermille=953; am.rayleighHeightM=6251; am.mieHeightM=937; gw::Air sheets; sheets.sheets=&air; sheets.airy=true;
    gw::Surge surge([&](int) { return &sheets; },phone); surge.set(3,R,{}); surge.run(arg(10,20),1);
    // Where the crest is so many metres off: it runs to the west, the eye looks east.
    auto [lat,lon]=surge.great(.7,jd); if (argc>11) { lat=arg(11,7)*rad; lon=surge.crest(.7,lat,jd); }
    for (int i=0;i<4;++i) lon+=(surge.before(genesis::planet::direction(lat/rad,lon/rad),jd)-arg(2,5000))/(R*std::cos(lat));
    const Vec up=genesis::planet::direction(lat/rad,lon/rad), east=genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},up)), north=genesis::planet::cross(up,east);
    double alt=surge.heightAt(up,jd)+arg(3,2); const double pitch=arg(4,5)*rad, heading=(90+arg(5,0))*rad, high=arg(6,30)*rad, sunTo=(90+arg(7,30))*rad;
    gw::Frame f; f.body=3; f.width=int(arg(8,960)); f.height=int(arg(9,540)); f.radius=R; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::clamp(arg(3,2)*.2,.002,1e6)/gw::kNear; f.seconds=arg(10,20); f.julianDay=jd;
    f.eye=up*(R+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=float(env("FOV",.92)); f.camera.lensShift={float(env("SHIFT",0)),0}; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high));
    gw::SeaModel model; model.radius=R; model.pressurePa=110000; model.gravity=12.73; model.windMS=env("WIND",3);
    gw::Sea sea({gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { air.bind(d,n); }},[&](Vec, double) { return -bed; },phone); sea.instant(true); sea.set(3,model); gw::Undersea under(sea,phone); under.instant(true); under.set(3); under.life().none();

    dev->beginFrame(f.width,f.height);
    if (!sea.init(*dev) || !surge.init(*dev)) { std::fprintf(stderr,"%s%s\n",sea.error().c_str(),surge.error().c_str()); return 1; }
    if (!under.init(*dev) || !glass.init(*dev,sea)) { std::fprintf(stderr,"%s%s\n",under.error().c_str(),glass.error().c_str()); return 1; }
    air.init(*dev); air.set(am,R); air.shallow(true); air.disc(env("DISC",0)); glass.disc(env("DISC",0)>0);
    const std::string body=std::string(gw::kPlaceGlsl)+kBack+gw::kLensGlsl+gw::CloudAir::glsl(0), lit=body+"layout(location=0) out vec4 o;\n"+kBackMain, bare="#define SHEET\n"+body+"layout(location=0) out vec4 o; layout(location=1) out vec4 b;\n"+kBackMain;
    const auto pipe=[&](const std::string& s, bool sheet) {
        gfx::ShaderDesc d; d.glslVertex=gw::kFullScreen; d.glslFragment=s.c_str(); d.textureSlots=3; d.uniformSlots=3; d.label="bed"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None;
        if (sheet) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
        if (!p.shader.valid()) std::fprintf(stderr,"%s\n",dev->lastError().c_str());
        return dev->createPipeline(p); };
    const auto draw=pipe(lit,false), drawSheet=pipe(bare,true);
    gw::Program film; if (!draw.valid() || !drawSheet.valid() || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    const auto depth=[&](int w,int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const int hw=(f.width+1)/2, hh=(f.height+1)/2;
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(f.width,f.height);
    f.groundDepth=depth(hw,hh); f.groundSheet=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA16F,false,"sheet"); f.groundMarks=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA8,false,"marks"); f.groundWidth=hw; f.groundHeight=hh;
    if (const char* at=std::getenv("LINE")) {
        sea.prepare(*dev,f); const auto l=gw::Lens::of(f); for (int i=0;i<60;++i) line.step(std::atof(at),sea.heightAt(up*R),-bed,gw::Waterline::sides(up,l.x,l.y,l.z,l.wide),1/60.);
        alt=line.eye(); f.unit=.004/gw::kNear; f.water={env("SIGHT",11),{.034f,.052f,.050f},.35,0,0}; under.murk({f.water.sight,.35,0,0}); f.eye=up*(R+alt); f.altitude=alt; std::printf("eye %.3f over %.3f under %d split %d\n",line.eye(),line.over(),line.under(),line.split());
    }
    const auto lens=gw::Lens::of(f); struct { float lens[4]; gw::float4 x,y,z; float clip[4]; gw::float4 more, at; } v{};
    std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.more={float(bed),float(2*lens.wide[1]/f.height),std::getenv("EVEN") ? 1.f : 0.f,0}; v.at.x=float(alt);
    air.prepare(*dev,f,lens);
    // The block of the air for shaders that count in the axes of the scene, as World.cpp fills it; the bed here counts in those of the body.
    sheets.block=air.block(); sheets.block.eye={0,float(R+alt),0,float(alt)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f};
    // One still, or many of a film: then METRES and HEIGHT are those of its first picture.
    const int frames=int(env("FRAMES",1)), first=int(env("FROM",0)), each=int(env("EACH",1)); const double fps=env("FPS",24); bool saved=false; int at=0;
    for (int n=first;n<std::max(frames,1);n+=each) {
    if (n>0) { if (n>first) dev->beginFrame(f.width,f.height); surge.run((n-at)/fps,1); f.seconds+=(n-at)/fps; at=n; }
    surge.prepare(*dev,f);
    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    gfx::RenderTargetPassDesc g; g.colorCount=2; g.colors[0].texture=f.groundSheet; g.colors[1].texture=f.groundMarks; g.depth.texture=f.groundDepth; dev->beginRenderTargets(g);
    dev->setPipeline(drawSheet); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof v); dev->draw(3); surge.sheet(*dev,f,clip); dev->endPass();
    sea.prepare(*dev,f); v.at.y=sea.under() ? 1.f : 0.f; under.split(line.split()); under.prepare(*dev,f); dev->endFrame();
    const auto t0=std::chrono::steady_clock::now(); dev->beginFrame(f.width,f.height);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p);
    dev->setPipeline(draw); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof v); dev->draw(3); surge.opaque(*dev,f); sea.blend(*dev,f); if (!line.split()) glass.draw(*dev,sea,f,line); surge.blend(*dev,f); under.blend(*dev,f); if (line.split()) glass.draw(*dev,sea,f,line,under.white()); dev->endPass();
    const float gain[4]={float(env("GAIN",2.35)),0,0,0};
    gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    char name[512]; std::snprintf(name,sizeof name,"%s",argv[1]); if (const char* p=frames>1 ? std::strstr(argv[1],"%04d") : nullptr) std::snprintf(name,sizeof name,"%.*s%04d%s",int(p-argv[1]),argv[1],n,p+4);
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(name,w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s eye %.0f m, %.1f s%s%s\n",argv[1],alt,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    }
    return saved ? 0 : 1;
}
