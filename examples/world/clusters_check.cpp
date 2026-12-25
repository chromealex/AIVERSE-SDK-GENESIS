// Stills of the star clusters on a headless GLES 3 context: Sky.h and Clusters.h alone, without the engine's renderer.
//   clusters_check DATA WxH OUT at ID PARSECS ELEVATION AZIMUTH    from so far of the middle, looking at it; OUT.jpg
//   clusters_check DATA WxH OUT in ID PARSECS ELEVATION AZIMUTH    from the same place, looking away from it
//   clusters_check DATA WxH OUT flight ID SHARE...                 moments of a flight from the Earth, OUT-SHARE.jpg
// DATA: examples/world. PHONE=1: the quality of phones. Prints the time of a frame, here that of a software driver.
#include "Clusters.h"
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
    if(argc<7) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=1280, H=720; std::sscanf(argv[2],"%dx%d",&W,&H); const std::string data=argv[1], out=argv[3], mode=argv[4], id=argv[5];
    const auto bytes=[](const std::string& f) { std::ifstream in(f,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    gw::Sky sky; gw::Clusters clusters; if(!sky.init(*dev) || !clusters.init(*dev,std::getenv("PHONE") ? gw::ClusterQuality::phone() : gw::ClusterQuality{})) { std::fprintf(stderr,"%s %s\n",sky.error().c_str(),clusters.error().c_str()); return 1; }
    const auto stars=bytes(data+"/data/stars.bin"), rows=bytes(data+"/clusters/clusters.bin"); sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(stars.data()),stars.size());
    if(!clusters.data(*dev,reinterpret_cast<const std::uint8_t*>(rows.data()),rows.size())) { std::fprintf(stderr,"clusters.bin\n"); return 1; }
    { int w=0, h=0, n=0; auto* p=stbi_load((data+"/data/milkyway.jpg").c_str(),&w,&h,&n,4); if(!p) return 1; sky.picture(*dev,gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::Space space; int to=0; { B b; b.id="earth"; b.look=B::Globe; b.radius=6.371e6; b.pole[2]=0; b.pole[3]=360; space.bodies.push_back(b); }
    for(const auto& c:clusters.all()) { B b; b.id=c.id; b.look=B::Place; b.radius=.02*gw::Sky::kPc; b.fit=c.half*2.2/.02; b.at=c.at*gw::Sky::kPc; b.pole[2]=0; b.pole[3]=0; if(c.id==id) to=int(space.bodies.size()); space.bodies.push_back(b); }
    if(!to) { std::fprintf(stderr,"%s?\n",id.c_str()); return 1; }
    gw::SpaceWorlds worlds(space); worlds.date=2461397; clusters.hosts(space); const auto& c=clusters.all()[std::size_t(to-1)]; std::printf("%s: %.0f suns, half within %.2f pc, %.3g suns a cubic parsec in the middle\n",id.c_str(),c.suns(),c.half,c.dense(0));
    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool all=true;
    const auto still=[&](const gw::View& view, const std::string& name) {
        const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}}; aiverse::render::Camera camera; camera.fovY=.62f; camera.zNear=gw::kNear; camera.zFar=gw::kFar; camera.lensShift={float(view.lens[0]),float(view.lens[1])};
        const auto turned=[&](Vec v) { return aiverse::render::float3{float(dot(scene[0],v)),float(dot(scene[1],v)),float(dot(scene[2],v))}; };
        const auto x=turned(view.axes.x), y=turned(view.axes.y), z=turned(view.axes.z); const auto q=gw::course::quat({{x.x,x.y,x.z},{y.x,y.y,y.z},{z.x,z.y,z.z}}); camera.setPose({0,0,0},{float(q.x),float(q.y),float(q.z),float(q.w)});
        const auto begun=std::chrono::steady_clock::now(); bool saved=false; dev->beginFrame(W,H); sky.look(space,worlds,view,worlds.date,std::max(1.,view.focus*.2)/gw::kNear,scene,H); clusters.look(*dev,worlds,view,scene,H);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sky.draw(*dev,camera,W,H); clusters.draw(*dev,camera,W,H); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> o) { for(std::size_t i=3;i<o.size();i+=4) o[i]=255; saved=w>0 && stbi_write_jpg(name.c_str(),w,h,4,o.data(),92); }); dev->endFrame();
        std::printf("%s: focus %.3g pc, host %d, %.0f ms %s\n",name.c_str(),view.focus/gw::Sky::kPc,clusters.host(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count(),std::string(dev->lastError()).c_str());
        std::vector<gw::Name> names; clusters.names(view,names,W,H); for(const auto& n:names) std::printf("  %s %.3f %.3f %.2f\n",clusters.named(n.body).c_str(),n.x,n.y,n.strength); all=all && saved && dev->lastError().empty();
    };
    if(mode=="flight") {
        gw::Course way; way.layout(.5,.5,.37); way.start(worlds,0); way.step(worlds,1/60.); way.fly(worlds,to); double t=0;
        for(int k=6;k<argc;++k) { for(int i=0;i<6000 && (way.progress()<std::atof(argv[k]) || !i);++i) { way.step(worlds,1/60.); t+=1/60.; } std::printf("%.1f s ",t); still(way.view(),out+"-"+argv[k]+".jpg"); }
    } else {
        const double r=std::atof(argv[6])*gw::Sky::kPc, a=(argc>7 ? std::atof(argv[7]) : 0)*genesis::planet::kPi/180, b=(argc>8 ? std::atof(argv[8]) : 0)*genesis::planet::kPi/180;
        const Vec back{std::cos(a)*std::cos(b),std::cos(a)*std::sin(b),std::sin(a)}; gw::View v; v.body=to; v.eye=back*r; v.focus=r; v.axes=gw::course::axes(gw::course::looking(mode=="in" ? back*-1 : back,{0,0,1})); still(v,out+".jpg");
    }
    return all ? 0 : 1;
}
