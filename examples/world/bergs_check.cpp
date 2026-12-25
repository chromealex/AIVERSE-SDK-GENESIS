// Stills of the layer of icebergs, with the real air and the real sea of the viewer, on a headless GLES 3 context.
//   genesis_bergs_check OUT.jpg LAT LON HEIGHT PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [SUN_AZIMUTH]]
// AT="LENGTH DISTANCE" in the environment: the eye goes to the nearest berg at least so long and stands so far from it.
// ICE=SHARE: that much of the sea lies under floes, 0..1; their lower side is drawn (Floes.h), their tops belong to the viewer's ground.
// HAUNT=1: bergs where they are known to go on the Earth (planet/Bergways.h), in an open sea, instead of everywhere.
// HEIGHT: of the eye over the still sea, below zero under it. PITCH: degrees above the horizon. SUN_AZIMUTH: from the way looked at.
#include "Air.h"
#include "Bergs.h"
#include "Dive.h"
#include "Floes.h"
#include "Sea.h"
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gp=genesis::planet;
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
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), L, T; vec2 g=hit(aEye.xyz,d,aSize.x-4000.); bool bed=g.x>0.&&g.x<1e29; airHaze(d,bed?g.x:1e30,L,T); float c=dot(d,aTo.xyz); L+=vec3(40.)*smoothstep(.99995,.99997,c)*airTrans(length(aEye.xyz),c)*(bed?0.:1.);
  if(length(aEye.xyz)<aSize.x) L=vec3(0.); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
void main(){ vec3 x=texture(tex0,vUv).rgb*uGain.x; x=(x*(2.51*x+.03))/(x*(2.43*x+.59)+.14); o=vec4(pow(clamp(x,0.,1.),vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<8) { std::fprintf(stderr,"genesis_bergs_check OUT.jpg LAT LON HEIGHT PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [SUN_AZIMUTH]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const double rad=gp::kPi/180, alt=arg(4,10), pitch=arg(5,0)*rad, high=arg(7,30)*rad; double heading=arg(6,0)*rad, to=heading+arg(10,50)*rad;
    gw::SeaModel model; gw::Frame f; f.body=3; f.width=int(arg(8,960)); f.height=int(arg(9,540)); f.radius=model.radius; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::max(1.,std::fabs(alt)/50); f.seconds=20;
    Vec up=gp::direction(arg(2,-62),arg(3,0)), sun;
    const auto stand=[&] {
        const Vec east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east); f.eye=up*(f.radius+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
        sun=up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high); f.sun=f.toSceneAxis(sun); };
    f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.camera.fovY=.8f; stand();
    const auto gaze=[&] { f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); }; gaze();

    gw::CloudAir air; gw::AirModel am; am.ozone=true; gw::CloudAir::Block scene{};
    gw::Sea sea({gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { air.bind(d,n); }},[](Vec, double) { return -4000.0; }); sea.instant(true); sea.set(3,model);
    gw::Bergs bergs({gw::airGlsl(0)+"float bergShade(vec3 p,vec3 n){ return 1.; }\n",gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame&) { air.bind(d,0,scene); },[](Vec d) { return std::getenv("HAUNT") ? gw::Bergs::Water{-4000,0,gp::bergHaunt(d)} : gw::Bergs::Water{-4000,.3}; }}); bergs.instant(true); bergs.set(3);
    // A deep sea with as much ice everywhere, for the floes.
    const double share=std::getenv("ICE") ? std::atof(std::getenv("ICE")) : 0;
    gp::Look look; look.radiusM=f.radius; look.sea=look.earth=true; look.seed=7;
    gp::Fields maps; maps.width=256; maps.height.assign(256*128,-4000.f); maps.life.assign(128*64*3,0); maps.ground.assign(128*64*3,0);
    for (std::size_t i=2;i<maps.life.size();i+=3) maps.life[i]=std::uint8_t(std::clamp(share,0.0,1.0)*255);
    const gp::Ground ground(look,std::move(maps),128);
    gw::Floes floes({gw::airGlsl(0),gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame&) { air.bind(d,0,scene); },[&] { return alt<0; }});
    sea.ice({[](Vec) { return .3; },[&](const gw::Frame& g, double reach) { return bergs.around(g,reach) || floes.parts()>0; },[&](gfx::Device& d, const gw::Frame& g) { bergs.cast(d,g,500); floes.cast(d,g); }});
    dev->beginFrame(f.width,f.height);
    if (!floes.init(*dev)) { std::fprintf(stderr,"%s\n",floes.error().c_str()); return 1; }
    if (share>0) floes.set(*dev,3);
    if (!sea.init(*dev) || !bergs.init(*dev)) { std::fprintf(stderr,"%s%s\n",sea.error().c_str(),bergs.error().c_str()); return 1; }
    if (const char* at=std::getenv("AT")) {
        double least=100, away=300; std::sscanf(at,"%lf %lf",&least,&away); gw::Frame g=f; g.altitude=1000; g.eye=up*(f.radius+1000); g.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({1,0,0},1.5f)); bergs.prepare(*dev,g); const auto b=bergs.closest(least);
        if (b.length>0) { const Vec u=gp::normalize(b.at), e=gp::normalize(gp::cross({0,1,0},u)), n=gp::cross(u,e); up=gp::normalize(b.at-(e*std::sin(heading)+n*std::cos(heading))*away); stand(); std::printf("berg of %.0f m, ",b.length);
            // WALL=METRES: so far from its wall at the height asked for, straight before it. The way there is that of the camera of the viewer.
            if (const char* wall=std::getenv("WALL")) { const double room=std::atof(wall); Vec p=up*(f.radius+alt); const Vec go=e*std::sin(heading)+n*std::cos(heading);
                for (int i=0;i<4000;++i) { const Vec q=bergs.push(p,room); if (gp::length(q-p)>1e-3) break; p=gp::normalize(p+go*.1)*(f.radius+alt); }
                // SWIM=1: a diver at full speed against it for a minute; how close it comes and whether it ever is inside.
                if (std::getenv("SWIM")) { gw::Dive d; d.start(0,p*(1/gp::length(p)),alt,heading,0,false); d.stroke(1,0,0,true); double worst=0, along=0; const Vec from=p;
                    for (int k=0;k<3600;++k) { d.step(1/60.,f.radius,[](Vec) { return -900.; },[&](Vec q) { return bergs.push(q,.5); }); const Vec q=d.eye(f.radius); worst=std::max(worst,gp::length(bergs.push(q,.5)-q)); along=gp::length(q-from); }
                    std::printf("swam %.0f m, at most %.3f m into the half metre before the ice, ",along,worst); }
                const Vec way=b.at-u*gp::dot(b.at-p,u)-p; const auto up_=gp::normalize(p); heading=std::atan2(gp::dot(way,e),gp::dot(way,n)); to=heading+arg(10,50)*rad; up=up_; f.altitude=gp::length(p)-f.radius; std::printf("eye %.2f m high, ",f.altitude); stand(); f.eye=p; gaze(); } }
    }
    air.init(*dev); air.set(am,f.radius);
    gw::Program back, film;
    if (!back.init(*dev,"back",{std::string(gw::kPlaceGlsl)+"layout(std140) uniform UU { vec4 none; };\n"+gw::CloudAir::glsl(0)+std::string(kBack).insert(std::string(kBack).find("void main"),gw::kLensGlsl),3,3,{gfx::PixelFormat::RGBA16F}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",back.error().c_str(),film.error().c_str()); return 1; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const int hw=(f.width+1)/2, hh=(f.height+1)/2;
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(f.width,f.height);
    f.groundDepth=depth(hw,hh); f.groundSheet=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA16F,false,"sheet"); f.groundMarks=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA8,false,"marks"); f.groundWidth=hw; f.groundHeight=hh;
    const auto lens=gw::Lens::of(f); air.prepare(*dev,f,lens); scene=air.block(); { const auto s=[&](Vec v, float w) { const auto q=f.toSceneAxis(v); return gw::float4{q.x,q.y,q.z,w}; }; const auto e=f.toSceneAxis(f.eye); scene.eye={e.x,e.y,e.z,float(alt)}; scene.to=s(sun,.0047f); }
    const auto t0=std::chrono::steady_clock::now(); bergs.prepare(*dev,f); const auto t1=std::chrono::steady_clock::now();
    int grown=0; double spent=0; std::vector<gw::Want> wants; std::vector<std::uint8_t> bytes;
    for (;;) {
        floes.prepare(*dev,f); wants.clear(); floes.wants(wants); if (wants.empty()) break;
        const auto t=std::chrono::steady_clock::now();
        for (const auto& w:wants) { bytes.clear(); gw::Keels::grow(ground,w.tile,bytes); floes.give(*dev,w.body,w.tile,bytes.data(),bytes.size()); ++grown; }
        spent+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
    }
    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    gfx::RenderTargetPassDesc g; g.colorCount=2; g.colors[0].texture=f.groundSheet; g.colors[0].clearColor[3]=-4000; g.colors[1].texture=f.groundMarks; g.depth.texture=f.groundDepth; dev->beginRenderTargets(g); bergs.sheet(*dev,f,clip); floes.sheet(*dev,f,clip); dev->endPass();
    sea.prepare(*dev,f);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    struct { float lens[4]; gw::float4 x, y, z; float clip[4]; } v{}; std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z);
    back.use(*dev); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3); bergs.opaque(*dev,f); floes.opaque(*dev,f); sea.blend(*dev,f); dev->endPass();
    const float gain[4]={float(sea.under() ? 2.4*std::exp(-alt*.04) : 1.5),0,0,0};
    gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof(gain)); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s: %d bergs, %d parts, made in %.1f s, ready %.2f %s\n",argv[1],bergs.bergs(),bergs.parts(),std::chrono::duration<double>(t1-t0).count(),bergs.ready(),dev->lastError().c_str());
    if (grown) std::printf("floes: %d tiles drawn, %d grown, %.1f ms each\n",floes.parts(),grown,spent/grown);
    return saved ? 0 : 1;
}
