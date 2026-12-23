// Stills of the other galaxies on a headless GLES 3 context: Sky.h and Galaxies.h alone, without the engine's renderer.
//   galaxies_check DATA GALAXY DISCS WxH OUT flight FROM TO SHARE...     moments of a flight, OUT-SHARE.jpg; names are printed: name x y strength
//   galaxies_check DATA GALAXY DISCS WxH OUT at ID R ELEVATION AZIMUTH    one of galaxies.bin from R of its radii, degrees over its disc and around
// DATA: examples/world. GALAXY, DISCS: examples/site/galaxy.webp and galaxies/galaxies.webp saved as png or jpg. FROM, TO: Earth or a name of
// galaxies.bin. Prints the time of a frame, here that of a software driver.
#include "Galaxies.h"
#include <chrono>
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gfx=aiverse::gfx;
using gw::Vec;
using B=gw::Body;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if(d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if(!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static const char* kFull="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
static const char* kFilm="uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec3 c=texture(tex0,vUv).rgb*1.4; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); o=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.); }";

int main(int argc, char** argv) {
    if(argc<10) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=1280, H=720; std::sscanf(argv[4],"%dx%d",&W,&H); const std::string data=argv[1], out=argv[5], mode=argv[6];
    const auto bytes=[](const std::string& f) { std::ifstream in(f,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    const bool light=std::getenv("PHONE"); gw::Sky sky; gw::Galaxies galaxies; if(!sky.init(*dev) || !galaxies.init(*dev,light ? gw::GalaxyQuality::phone() : gw::GalaxyQuality{})) { std::fprintf(stderr,"%s %s\n",sky.error().c_str(),galaxies.error().c_str()); return 1; }
    const auto stars=bytes(data+"/data/stars.bin"), rows=bytes(data+"/galaxies/galaxies.bin"); sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(stars.data()),stars.size());
    if(!galaxies.data(*dev,reinterpret_cast<const std::uint8_t*>(rows.data()),rows.size())) { std::fprintf(stderr,"galaxies.bin\n"); return 1; }
    for(int k=0;k<3;++k) { int w=0, h=0, n=0; auto* p=stbi_load(k ? argv[k+1] : (data+"/data/milkyway.jpg").c_str(),&w,&h,&n,4); if(!p) return 1; if(k==2) galaxies.picture(*dev,w,h,p); else sky.picture(*dev,k ? gw::Sky::Galaxy : gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::Space space; const auto add=[&](const std::string& id, Vec at, double radius, B::Look look) { B b; b.id=id; b.look=look; b.radius=radius; b.a=length(at); if(b.a>0) b.p=at*(1/b.a); b.pole[2]=0; b.pole[3]=360; space.bodies.push_back(b); };
    add("Earth",{0,0,0},6.371e6,B::Globe); for(std::size_t i=1;i<galaxies.ids().size();++i) if(const auto& id=galaxies.ids()[i];id=="m31" || id=="m87" || id=="cen-a" || id=="ngc-4258" || id=="perseus-a" || id=="ton-618") add(id,galaxies.at(i).at*gw::course::kKpc,2e13,B::Point);
    gw::SpaceWorlds worlds(space); worlds.date=2461397; galaxies.hosts(space,[](int) { return 0.; }); const auto find=[&](const std::string& s) { for(std::size_t i=0;i<space.bodies.size();++i) if(space.bodies[i].id==s) return int(i); return 0; };
    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool all=true;
    const auto still=[&](const gw::View& view, const std::string& name) {
        const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}}; aiverse::render::Camera camera; camera.fovY=.62f; camera.zNear=gw::kNear; camera.zFar=gw::kFar; camera.lensShift={float(view.lens[0]),float(view.lens[1])};
        const auto turned=[&](Vec v) { return aiverse::render::float3{float(dot(scene[0],v)),float(dot(scene[1],v)),float(dot(scene[2],v))}; };
        const auto x=turned(view.axes.x), y=turned(view.axes.y), z=turned(view.axes.z); const auto q=gw::course::quat({{x.x,x.y,x.z},{y.x,y.y,y.z},{z.x,z.y,z.z}}); camera.setPose({0,0,0},{float(q.x),float(q.y),float(q.z),float(q.w)});
        const auto begun=std::chrono::steady_clock::now(); bool saved=false; dev->beginFrame(W,H); sky.look(space,worlds,view,worlds.date,std::max(1.,view.focus*.2)/gw::kNear,scene,H); galaxies.look(space,worlds,view,scene,H);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sky.draw(*dev,camera,W,H); galaxies.draw(*dev,camera,W,H); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> o) { for(std::size_t i=3;i<o.size();i+=4) o[i]=255; saved=w>0 && stbi_write_jpg(name.c_str(),w,h,4,o.data(),92); }); dev->endFrame();
        std::printf("%s: focus %.3g kpc, galaxy %.2f, strength %.2f, host %d, %.0f ms %s\n",name.c_str(),view.focus/gw::course::kKpc,view.galaxy,galaxies.strength(),galaxies.host(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count(),std::string(dev->lastError()).c_str());
        std::vector<gw::Name> names; galaxies.names(view,names,W,H); for(const auto& n:names) std::printf("  %s %.3f %.3f %.2f\n",galaxies.ids()[std::size_t(-2-n.body)].c_str(),n.x,n.y,n.strength); all=all && saved;
    };
    if(mode=="flight") {
        const int from=find(argv[7]), to=find(argv[8]); gw::Course c; c.layout(.5,.5,.37); c.start(worlds,from); c.step(worlds,1/60.); c.fly(worlds,to); double t=0;
        for(int k=9;k<argc;++k) { for(int i=0;i<6000 && (c.progress()<std::atof(argv[k]) || !i);++i) { c.step(worlds,1/60.); t+=1/60.; } std::printf("%.1f s ",t); still(c.view(),out+"-"+argv[k]+".jpg"); }
    } else {
        std::size_t i=0; while(i+1<galaxies.ids().size() && galaxies.ids()[i]!=argv[7]) ++i; const auto& g=galaxies.at(i); const double r=std::atof(argv[8]), a=std::atof(argv[9])*genesis::planet::kPi/180, b=argc>10 ? std::atof(argv[10])*genesis::planet::kPi/180 : 0;
        const Vec back=(g.along*std::cos(b)+g.across*std::sin(b))*std::cos(a)+g.axis*std::sin(a); gw::View v; v.body=find(argv[7]); const double R=g.radius*gw::course::kKpc; v.eye=g.at*gw::course::kKpc-worlds.place(v.body)+back*(r*R); v.focus=r*R; v.galaxy=1; v.between=1; v.axes=gw::course::axes(gw::course::looking(back,g.axis)); still(v,out+".jpg");
    }
    return all ? 0 : 1;
}
