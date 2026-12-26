// Stills of a wall of dust (DustWall.h) over a bare plain, on a headless GLES 3 context.
//   dust_check OUT.jpg WORLD AHEAD ALTITUDE PITCH TURN SUN_ELEVATION SUN_SIDE [WIDTH HEIGHT]
// WORLD: arrakis, tatooine or mars. AHEAD: metres from the eye to the foot of the wall, below zero inside; 0: where the scene puts it. PITCH, TURN: of the look, degrees, from the level and
// from the way to the wall. SUN_SIDE: degrees from that way, 180: behind the eye. LEAN=1 in the environment: as on a phone.
#include "Rain.h"
#include "DustWall.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>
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
static const char* kGround=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,uSoil; }; in vec2 vUv; layout(location=0) out vec4 o;
)";
static const char* kGroundMain=R"(
void main(){ vec3 d=lensRay(vUv), L=vec3(0.), hL, hT; float g=hit(aEye.xyz,d,aSize.x).x; bool on=g>0.&&g<1e29;
  if(on){ vec3 p=aEye.xyz+d*g, n=normalize(p); float mu=dot(n,aTo.xyz); vec2 q=vec2(dot(d*g,uX.xyz),dot(d*g,cross(uX.xyz,n)))+vec2(3e4); float w=sin(q.y/210.+2.*sin(q.x/900.))*.5+.5; L=uSoil.rgb*(.8+.35*w*exp(-g/2e4))*(airSun(aSize.x,mu)*max(mu,0.)*uSoil.w+airSky(mu))*.3183; }
  airHaze(d,on?g:1e30,hL,hT); L=L*hT+hL; gl_FragDepth=on?lensDepth(g,lensAlong(d)):1.; o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; layout(std140) uniform U0 { vec4 uExp; }; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ o=vec4(pow(aces(texture(tex0,vUv).rgb*uExp.x),vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"dust_check OUT.jpg WORLD AHEAD ALTITUDE PITCH TURN SUN_ELEVATION SUN_SIDE [WIDTH HEIGHT]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const std::string_view world=argv[2]; const bool mars=world=="mars", lean=std::getenv("LEAN");
    const double kRad=genesis::planet::kPi/180, R=mars ? 3389.5e3 : world=="tatooine" ? 6.2e6 : 5.861e6, gravity=mars ? 3.71 : world=="tatooine" ? 9.07 : 8.69, tall=world=="arrakis" ? 5000 : genesis::planet::DustFront::tallOf(gravity);
    const double alt=std::atof(argv[4]), pitch=std::atof(argv[5])*kRad, turn=std::atof(argv[6])*kRad, high=std::atof(argv[7])*kRad, side=std::atof(argv[8])*kRad, ahead=std::atof(argv[3]);
    gw::AirModel m; if (mars) { m.rayleighPermille=6; m.rayleighHeightM=11100; m.miePermille=8890; m.mieHeightM=11500; m.mieTint[0]=1010; m.mieTint[1]=873; m.mieTint[2]=726; m.dust=1; } else { m.rayleighPermille=940; m.miePermille=2600; m.mieHeightM=1500; m.mieTint[2]=880; }
    gw::Frame f; f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540; f.radius=R; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::max(.05,alt/50);
    const Vec up{1,0,0}, north{0,1,0}, east{0,0,-1}; f.eye=up*(R+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    using aiverse::render::quat; f.camera.setPose({0,0,0},quat::axisAngle({0,1,0},float(-turn))*quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const Vec sun=up*std::sin(high)+(east*std::sin(side)+north*std::cos(side))*std::cos(high); f.sun=f.toSceneAxis(sun); if (mars) f.sunColor={.43f,.43f,.43f};

    dev->beginFrame(f.width,f.height); gw::CloudAir air; air.init(*dev); air.set(m,R);
    gw::DustWall wall(gw::DustWall::Hooks{[&](int) { return &air; },[](int, Vec, double& h) { h=0; return true; },nullptr},lean ? gw::DustQuality::phone() : gw::DustQuality{}); wall.instant(true);
    const auto lens=gw::Lens::of(f); wall.call(0,gravity,tall,mars ? 24 : world=="arrakis" ? 28 : 17,mars ? gw::kDustMars : gw::kDustSand);
    wall.front=genesis::planet::DustFront::before(up,north,ahead!=0 ? ahead : gw::DustWall::ahead(tall,alt),R,tall,20); wall.front.grown=1; wall.front.age=1234; wall.settled();
    double share=0, lit=1, within=0, high_=0; wall.place(up,alt,sun,share,within,lit,high_);
    struct { float lens[4]; gw::float4 x,y,z; float clip[4]; gw::float4 more, soil; } v{}; std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.soil=mars ? gw::float4{.30f,.15f,.075f,float(lit)} : gw::float4{.42f,.28f,.15f,float(lit)};
    gfx::ShaderDesc sd; const std::string body=std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+kGroundMain; sd.glslVertex=gw::kFullScreen; sd.glslFragment=body.c_str(); sd.textureSlots=3; sd.uniformSlots=3; sd.label="ground";
    gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd); gw::Program film; if (!film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",film.error().c_str()); return 1; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const int hw=(f.width+1)/2, hh=(f.height+1)/2; const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), small=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA16F,false,"small"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    const auto z=depth(f.width,f.height), zSmall=depth(hw,hh); f.groundDepth=zSmall; f.groundWidth=hw; f.groundHeight=hh;
    // The air round an eye in the storm and the light there, as Rain.h and World.cpp have them.
    const double gloom=share*genesis::planet::WeatherRules::ramp(0,1000,within); const auto c=mars ? gw::kDustMars : gw::kDustSand; const float g=float(.75*gloom);
    const gw::float4 mist{float(genesis::planet::WeatherRules::thickDust(share)*(mars ? .35 : world=="tatooine" ? .5 : 1)),float(alt),float(.6*tall),float((1-.22*gloom)*lit)}; air.weather(mist,{},{c.x,c.y*(1-g+g*c.y/c.x),c.z*(1-g+g*c.z/c.x),0});
    const auto bare=[&](gfx::TextureHandle c, gfx::TextureHandle d) { gfx::PassDesc p; p.colorTarget=c; p.depthTarget=d; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); dev->setPipeline(pipe); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof v); dev->draw(3); };
    air.prepare(*dev,f,lens); bare(small,zSmall); dev->endPass(); std::vector<std::uint8_t> one; const auto finish=[&] { dev->captureTexture(small,[&](int,int,std::vector<std::uint8_t> o) { one=std::move(o); }); dev->endFrame(); }; finish(); dev->beginFrame(f.width,f.height);
    const auto t0=std::chrono::steady_clock::now(); wall.prepare(*dev,f); finish(); const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); dev->beginFrame(f.width,f.height);
    bare(color,z); wall.blend(*dev,f); dev->endPass(); gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float e[4]={float((1-.2*gloom)*(1-.25*gloom)*(mars ? 5.2 : 2.3)*(std::getenv("LIGHT") ? std::atof(std::getenv("LIGHT")) : 1)),0,0,0}; dev->setUniforms(0,e,sizeof e); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),92); }); dev->endFrame();
    std::printf("%s share %.2f lit %.2f shown %d, 14 marches %.1f s %s%s\n",argv[1],share,lit,int(wall.shown()),took,wall.error().c_str(),dev->lastError().c_str()); return saved ? 0 : 1;
}
