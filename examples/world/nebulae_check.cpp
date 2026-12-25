// Stills of the nebulae on a headless GLES 3 context: Sky.h and Nebulae.h alone, without the engine's renderer.
//   nebulae_check DATA LIST WxH OUT at ID HALVES ELEVATION AZIMUTH    from so far of the middle of the frame, in halves of its longer side, looking at it; the Sun is at 0 0; OUT.jpg
//   nebulae_check DATA LIST WxH OUT through ID FROM TO COUNT          stills of a way through, along the line of sight, a little aside; OUT-0.jpg ...
//   nebulae_check DATA LIST WxH OUT sky ID [PARSECS ELEVATION AZIMUTH]  the distant sky around a nebula from the Sun, or from so far of the nebula on another side of it
// DATA: examples/world; LIST: lines "id row..." as nebulae.py --rows prints them. PHONE=1: the quality of phones. EYE=1: as a bare eye would have it.
// Prints the time of a frame, here that of a software driver.
#include "NebulaeFar.h"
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
    if(argc<7 || (argc<8 && std::string(argv[5])!="sky")) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=1280, H=720; std::sscanf(argv[3],"%dx%d",&W,&H); const std::string data=argv[1], out=argv[4], mode=argv[5], id=argv[6];
    const auto bytes=[](const std::string& f) { std::ifstream in(f,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    std::vector<gw::Nebulae::Row> rows; int which=-1; { std::ifstream in(argv[2]); std::string n; while(in>>n) { gw::Nebulae::Row r; for(int i=0;i<16;++i) in>>reinterpret_cast<float*>(&r)[i]; if(n==id) which=int(rows.size()); rows.push_back(r); } }
    if(which<0) { std::fprintf(stderr,"%s?\n",id.c_str()); return 1; }
    gw::Sky sky; gw::Nebulae nebulae; if(!sky.init(*dev) || !nebulae.init(*dev,std::getenv("PHONE") ? gw::NebulaeQuality::phone() : gw::NebulaeQuality{})) { std::fprintf(stderr,"%s %s\n",sky.error().c_str(),nebulae.error().c_str()); return 1; }
    const auto stars=bytes(data+"/data/stars.bin"); sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(stars.data()),stars.size()); nebulae.list(rows.data(),int(rows.size())); nebulae.eyes(std::getenv("EYE")!=nullptr);
    { int w=0, h=0, n=0; auto* p=stbi_load((data+"/data/milkyway.jpg").c_str(),&w,&h,&n,4); if(!p) return 1; sky.picture(*dev,gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::NebulaeFar far; { int w=0, h=0, n=0; auto* p=stbi_load((std::string(std::getenv("PICTURES") ? std::getenv("PICTURES") : "/tmp")+"/far.png").c_str(),&w,&h,&n,4); if(!p || !far.picture(*dev,w,h,p)) { std::fprintf(stderr,"far.png? %s\n",far.error().c_str()); return 1; } stbi_image_free(p); }
    // stb reads no WebP: PICTURES has the three pictures of the nebula as PNG.
    { const std::string at=std::string(std::getenv("PICTURES") ? std::getenv("PICTURES") : "/tmp")+"/"+id; const auto bin=bytes(data+"/nebulae/"+id+".bin"); int w[3]{}, h[3]{}, n=0; stbi_uc* p[3]; const char* ends[]{"-gas.png","-dust.png",".png"};
      for(int i=0;i<3;++i) if(p[i]=stbi_load((at+ends[i]).c_str(),&w[i],&h[i],&n,4); !p[i]) { std::fprintf(stderr,"%s%s?\n",at.c_str(),ends[i]); return 1; }
      if(w[0]!=1024 || h[0]!=1024 || w[1]!=1024 || h[1]!=1024 || !nebulae.data(*dev,which,reinterpret_cast<const std::uint8_t*>(bin.data()),bin.size(),p[0],p[1],p[2],w[2],h[2])) { std::fprintf(stderr,"files do not fit\n"); return 1; } for(auto* q:p) stbi_image_free(q); }
    const auto& r=rows[std::size_t(which)]; const auto v3=[](const float* f) { return Vec{f[0],f[1],f[2]}; }; const Vec mid=v3(r.at), right=v3(r.right), up=v3(r.up), to=cross(right,up);
    gw::Space space; { B b; b.id="earth"; b.look=B::Globe; b.radius=6.371e6; b.pole[2]=0; b.pole[3]=360; space.bodies.push_back(b); b.id=id; b.look=B::Place; b.radius=r.half*.01*gw::Sky::kPc; b.fit=130; b.at=mid*gw::Sky::kPc; b.pole[3]=0; space.bodies.push_back(b); }
    gw::SpaceWorlds worlds(space); worlds.date=2461397;
    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool all=true;
    const auto still=[&](const gw::View& view, const std::string& name, int frames) {
        const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}}; aiverse::render::Camera camera; camera.fovY=.62f; camera.zNear=gw::kNear; camera.zFar=gw::kFar;
        const auto turned=[&](Vec v) { return aiverse::render::float3{float(dot(scene[0],v)),float(dot(scene[1],v)),float(dot(scene[2],v))}; };
        const auto x=turned(view.axes.x), y=turned(view.axes.y), z=turned(view.axes.z); const auto q=gw::course::quat({{x.x,x.y,x.z},{y.x,y.y,y.z},{z.x,z.y,z.z}}); camera.setPose({0,0,0},{float(q.x),float(q.y),float(q.z),float(q.w)});
        const auto begun=std::chrono::steady_clock::now(); bool saved=false; const Vec eye=(worlds.place(view.body)+view.eye)*(1/gw::Sky::kPc); if(mode!="sky" && nebulae.wanted(eye,mid)!=which) { std::fprintf(stderr,"another one is wanted\n"); all=false; }
        for(int k=0;k<frames;++k) { dev->beginFrame(W,H); nebulae.look(*dev,eye,scene,camera,W,H); dev->endFrame(); }
        far.look(nebulae,eye,scene,camera,W,H);
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count()/frames;
        dev->beginFrame(W,H); sky.look(space,worlds,view,worlds.date,std::max(1.,view.focus*.2)/gw::kNear,scene,H);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sky.draw(*dev,camera,W,H); far.draw(*dev); nebulae.draw(*dev,camera,W,H); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> o) { for(std::size_t i=3;i<o.size();i+=4) o[i]=255; saved=w>0 && stbi_write_jpg(name.c_str(),w,h,4,o.data(),92); }); dev->endFrame();
        std::printf("%s: %.0f ms a frame %s\n",name.c_str(),ms,std::string(dev->lastError()).c_str()); all=all && saved && dev->lastError().empty();
    };
    const auto look=[&](Vec at, Vec back, const std::string& name, int frames) { gw::View v; v.body=1; v.eye=at*(r.half*gw::Sky::kPc); v.focus=length(v.eye); v.axes=gw::course::axes(gw::course::looking(back,up)); still(v,name,frames); };
    if(mode=="sky") {
        const double d=argc>7 ? std::atof(argv[7]) : length(mid), a=(argc>8 ? std::atof(argv[8]) : 0)*genesis::planet::kPi/180, b=(argc>9 ? std::atof(argv[9]) : 0)*genesis::planet::kPi/180;
        const Vec back=to*(std::cos(a)*std::cos(b))+right*(std::cos(a)*std::sin(b))+up*std::sin(a); look(back*(d/r.half),back,out+".jpg",2);
    } else if(mode=="through") {
        const double a=std::atof(argv[7]), b=argc>8 ? std::atof(argv[8]) : -a; const int n=argc>9 ? std::atoi(argv[9]) : 5; const Vec x=right*(argc>10 ? std::atof(argv[10]) : .12)+up*(argc>11 ? std::atof(argv[11]) : .05);
        for(int k=0;k<n;++k) look(x+to*(a+(b-a)*k/std::max(n-1,1)),to,out+"-"+std::to_string(k)+".jpg",std::getenv("N") ? std::atoi(std::getenv("N")) : 12);
    } else {
        const double d=std::atof(argv[7]), a=(argc>8 ? std::atof(argv[8]) : 0)*genesis::planet::kPi/180, b=(argc>9 ? std::atof(argv[9]) : 0)*genesis::planet::kPi/180;
        const Vec back=to*(std::cos(a)*std::cos(b))+right*(std::cos(a)*std::sin(b))+up*std::sin(a); look(back*d,back,out+".jpg",std::getenv("N") ? std::atoi(std::getenv("N")) : 6);
    }
    return all ? 0 : 1;
}
