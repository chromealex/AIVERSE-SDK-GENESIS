// Stills of the sky alone on a headless GLES 3 context, with the camera of Course.h, without the engine's renderer.
//   sky_check DATA GALAXY OUT.png toward RA DEC FOV [WxH]  from the Earth, for comparing with a star chart
//   sky_check DATA GALAXY OUT.png flight FROM TO SHARE      a moment of a flight; names are printed: name x y strength rank
//   sky_check DATA GALAXY OUT.png sun AU LON LAT FOV [WxH]  the Sun from so many au, for the Oort cloud
// With the zodiacal light. EXPOSE=8: of that light and of the cloud.
// DATA: examples/world/data. GALAXY: examples/site/galaxy.webp saved as png or jpg.
#include "Oort.h"
#include "Sky.h"
#include "Zodiac.h"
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
    if(argc<8) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=1280, H=720; if(argc>8) std::sscanf(argv[8],"%dx%d",&W,&H);
    // Mean elements of J2000 (Standish), enough for a picture.
    gw::Space space; const double au=1.495978707e11, r=genesis::planet::kPi/180, tilt=23.4393*r;
    const auto add=[&](const char* id, int parent, B::Look look, double km, double a, double e, double inc, double node, double peri, double l, double days) {
        B b; b.id=id; b.parent=parent; b.look=look; b.radius=km*1000; b.a=a; b.e=e; b.n=days>0 ? 2*genesis::planet::kPi/days : 0; b.m0=(l-peri)*r;
        const double i=inc*r, o=node*r, w=(peri-node)*r; const auto axis=[&](double c, double s) { const Vec v{std::cos(o)*c-std::sin(o)*s*std::cos(i),std::sin(o)*c+std::cos(o)*s*std::cos(i),s*std::sin(i)}; return Vec{v.x,v.y*std::cos(tilt)-v.z*std::sin(tilt),v.y*std::sin(tilt)+v.z*std::cos(tilt)}; };
        b.p=axis(std::cos(w),std::sin(w)); b.q=axis(-std::sin(w),std::cos(w));
        if(parent>=0 && days>0) { const auto s=gw::Space::still(space.bodies[std::size_t(parent)]); b.p=s.in(b.p); b.q=s.in(b.q); }
        b.pole[2]=0; b.pole[3]=360; space.bodies.push_back(b); return int(space.bodies.size())-1;
    };
    const int sun=add("Sun",-1,B::Star,695700,0,0,0,0,0,0,0); space.bodies[0].pole[0]=286.13; space.bodies[0].pole[1]=63.87;
    add("Mercury",sun,B::Rock,2440,.3871*au,.2056,7.005,48.33,77.46,252.25,87.969); add("Venus",sun,B::Globe,6052,.7233*au,.0068,3.395,76.68,131.6,181.98,224.701);
    const int earth=add("Earth",sun,B::Globe,6371,au,.0167,0,0,102.94,100.46,365.256); add("Moon",earth,B::Rock,1737,3.844e8,.055,5.1,125,83,218,27.32);
    add("Mars",sun,B::Globe,3390,1.5237*au,.0934,1.85,49.56,336.04,355.45,686.98); const int jup=add("Jupiter",sun,B::Giant,69911,5.2026*au,.0485,1.303,100.47,14.73,34.4,4332.59);
    add("Io",jup,B::Rock,1822,4.217e8,.004,2.2,0,0,100,1.769); add("Europa",jup,B::Rock,1561,6.711e8,.009,2.2,0,0,200,3.551); add("Ganymede",jup,B::Rock,2634,1.0704e9,.001,2.2,0,0,300,7.155); add("Callisto",jup,B::Rock,2410,1.8827e9,.007,2.2,0,0,40,16.69);
    const int sat=add("Saturn",sun,B::Giant,58232,9.5549*au,.0555,2.489,113.66,92.6,49.95,10759.2); space.bodies[std::size_t(sat)].rings[1]=1.4e8;
    add("Uranus",sun,B::Giant,25362,19.218*au,.0463,.773,74.01,170.95,313.24,30688.5); add("Neptune",sun,B::Giant,24622,30.11*au,.009,1.77,131.78,44.96,304.88,60182);
    const auto star=[&](const char* id, double ra, double dec, double ly) { const int i=add(id,-1,B::Star,600000,ly*9.4607e15,0,0,0,0,0,0); space.bodies[std::size_t(i)].p=gw::course::sky(ra,dec); return i; };
    add("Kepler-452 b",star("Kepler-452",296.004,44.278,1799),B::Globe,10400,1.046*au,.02,0,0,0,0,384.8); add("TRAPPIST-1 e",star("TRAPPIST-1",346.622,-5.041,40.7),B::Globe,5870,.02925*au,.005,0,0,0,0,6.1);
    gw::SpaceWorlds worlds(space); worlds.date=2461397;
    const auto find=[&](const std::string& s) { for(std::size_t i=0;i<space.bodies.size();++i) if(space.bodies[i].id==s) return int(i); return 0; };

    gw::Sky sky; if(!sky.init(*dev)) { std::fprintf(stderr,"%s\n",sky.error().c_str()); return 1; }
    const std::string data=argv[1]; std::ifstream in(data+"/stars.bin",std::ios::binary); const std::string bytes{std::istreambuf_iterator<char>(in),{}}; sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size());
    for(int k=0;k<2;++k) { int w=0, h=0, n=0; auto* p=stbi_load(k ? argv[2] : (data+"/milkyway.jpg").c_str(),&w,&h,&n,4); if(!p) return 1; sky.picture(*dev,k ? gw::Sky::Galaxy : gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }

    gw::View view; float fov=.62f; int to=earth, from=earth;
    if(std::string(argv[4])=="toward") {
        const Vec d=gw::course::sky(std::atof(argv[5]),std::atof(argv[6])); fov=float(std::atof(argv[7])*r); view.body=earth; view.eye=d*3e7; view.focus=3e7;
        view.axes=gw::course::axes(gw::course::looking(d*-1,{0,0,1}));
    } else if(std::string(argv[4])=="sun") {
        const Vec d=gw::course::sky(std::atof(argv[6]),std::atof(argv[7])); fov=float((argc>8 ? std::atof(argv[8]) : 49)*r); if(argc>9) std::sscanf(argv[9],"%dx%d",&W,&H); view.body=sun; view.eye=d*(std::atof(argv[5])*au); view.focus=length(view.eye);
        view.axes=gw::course::axes(gw::course::looking(d,{0,0,1})); to=from=sun;
    } else {
        gw::Course c; from=find(argv[5]); to=find(argv[6]); c.layout(.6,.5,.37); c.start(worlds,from); c.step(worlds,1/60.); c.fly(worlds,to);
        for(int i=0;i<3000 && (c.progress()<std::atof(argv[7]) || !i);++i) c.step(worlds,1/60.);
        view=c.view(); std::printf("focus %.3g m, galaxy %.2f, between %.2f\n",view.focus,view.galaxy,view.between);
    }
    // Any axes will do for the scene: here the first body's.
    const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}}; aiverse::render::Camera camera; camera.fovY=fov; camera.zNear=gw::kNear; camera.zFar=gw::kFar; camera.lensShift={float(view.lens[0]),float(view.lens[1])};
    const auto turned=[&](Vec v) { return aiverse::render::float3{float(dot(scene[0],v)),float(dot(scene[1],v)),float(dot(scene[2],v))}; };
    const auto x=turned(view.axes.x), y=turned(view.axes.y), z=turned(view.axes.z); const auto q=gw::course::quat({{x.x,x.y,x.z},{y.x,y.y,y.z},{z.x,z.y,z.z}});
    camera.setPose({0,0,0},{float(q.x),float(q.y),float(q.z),float(q.w)});

    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool saved=false;
    dev->beginFrame(W,H);
    sky.look(space,worlds,view,worlds.date,std::max(1.,view.focus*.2)/gw::kNear,scene,H);
    gw::Zodiac zodiac; gw::Oort oort; const float gain=std::getenv("EXPOSE") ? float(std::atof(std::getenv("EXPOSE"))) : 1; const Vec at=worlds.place(view.body)+view.eye; zodiac.look(at,scene,true); oort.look(at,scene,std::max(1.,view.focus*.2)/gw::kNear);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sky.draw(*dev,camera,W,H); zodiac.draw(*dev,camera,W,H,gain); oort.draw(*dev,camera,W,H,gain); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { for(std::size_t i=3;i<out.size();i+=4) out[i]=255; saved=w>0 && stbi_write_png(argv[3],w,h,4,out.data(),w*4); }); dev->endFrame();
    std::printf("%d orbits %s\n",sky.orbits(),std::string(dev->lastError()).c_str());
    if(!zodiac.error().empty() || !oort.error().empty()) std::printf("%s %s\n",zodiac.error().c_str(),oort.error().c_str());
    if(std::string(argv[4])=="flight") for(const auto& n:sky.names(space,worlds,view,to,from,W,H)) std::printf("name %s|%f|%f|%f|%d\n",n.body<0 ? "Milky Way" : space.bodies[std::size_t(n.body)].id.c_str(),n.x,n.y,n.strength,n.rank);
    return saved ? 0 : 1;
}
