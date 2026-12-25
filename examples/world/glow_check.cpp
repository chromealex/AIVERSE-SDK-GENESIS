// Stills of the light of comets and quasars on a headless GLES 3 context: Sky.h, Galaxies.h and Glow.h alone.
//   glow_check DATA OUT.jpg WxH comet DUST GAS TAIL_KM DAYS DISTANCE_KM AZIMUTH ELEVATION            a comet so many days after its pericentre (the orbit of 3I/ATLAS)
//   glow_check DATA OUT.jpg WxH quasar DISCS.png DISTANCE_KPC ANGLE [AROUND]                      3C 273, the eye so many degrees off the line towards the Earth
// DATA: examples/world. Prints the time of a frame, here that of a software driver.
#include "Galaxies.h"
#include "Glow.h"
#include <EGL/egl.h>
#include <chrono>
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
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if(argc<7) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=960, H=600; std::sscanf(argv[3],"%dx%d",&W,&H); const std::string data=argv[1], mode=argv[4]; const double rad=genesis::planet::kPi/180;
    const auto bytes=[](const std::string& f) { std::ifstream in(f,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    gw::Sky sky; if(!sky.init(*dev)) return 1; const auto stars=bytes(data+"/data/stars.bin"); sky.stars(*dev,reinterpret_cast<const std::uint8_t*>(stars.data()),stars.size());
    { int w=0, h=0, n=0; auto* p=stbi_load((data+"/data/milkyway.jpg").c_str(),&w,&h,&n,4); if(!p) return 1; sky.picture(*dev,gw::Sky::MilkyWay,w,h,p); stbi_image_free(p); }
    gw::Space space; gw::SpaceWorlds worlds(space); gw::Glow glow; gw::Galaxies galaxies; gw::View v; Vec back; double far=1;
    gw::Body sun; sun.id="sun"; sun.look=gw::Body::Star; sun.radius=6.957e8; space.bodies.push_back(sun); worlds.date=2461000;
    if(mode=="comet") {
        gw::Body c; c.id="comet"; c.parent=0; c.look=gw::Body::Rock; c.radius=1300; c.a=.2638938*gw::Glow::kAu; c.e=6.1234674; c.n=7.2708550059*rad; space.epoch=2461000; c.p={-.99886,-.04669,-.00984}; c.q={.01502,-.11184,-.99361}; space.bodies.push_back(c);
        glow.comet(1,{std::atof(argv[5]),std::atof(argv[6]),std::atof(argv[7])*1e3}); worlds.date+=std::atof(argv[8]); far=std::atof(argv[9])*1e3;
        const Vec s=gw::course::unit(space.from(0,1,worlds.date)), up=gw::course::unit(cross(s,Vec{0,0,1})), side=cross(up,s); const double a=std::atof(argv[10])*rad, e=std::atof(argv[11])*rad; back=(s*std::cos(a)+side*std::sin(a))*std::cos(e)+up*std::sin(e); v.body=1; v.eye=back*far;
        std::printf("%.3f au, active %.3f\n",length(space.from(0,1,worlds.date))/gw::Glow::kAu,gw::Glow::active(length(space.from(0,1,worlds.date))/gw::Glow::kAu));
    } else {
        gw::Body b; b.id="3c-273"; b.look=gw::Body::Hole; b.radius=2*2.6e8*1476.6; b.at=gw::course::sky(187.277915,2.052388)*(6.47e5*gw::course::kKpc); space.bodies.push_back(b);
        glow.quasar(1,{8.9e39,222,6,32,62,{34.5,38.5,42,45.5,48.5,52,55.5,59}}); if(!galaxies.init(*dev)) return 1; const auto rows=bytes(data+"/galaxies/galaxies.bin"); if(!galaxies.data(*dev,reinterpret_cast<const std::uint8_t*>(rows.data()),rows.size())) return 1;
        { int w=0, h=0, n=0; auto* p=stbi_load(argv[5],&w,&h,&n,4); if(!p) return 1; galaxies.picture(*dev,w,h,p); stbi_image_free(p); } galaxies.hosts(space,[&](int i) { return space.bodies[std::size_t(i)].radius*gw::Galaxies::kNearHole; });
        const Vec d=gw::course::unit(b.at), n=gw::course::unit(cross(d,Vec{0,0,1})); const double a=std::atof(argv[7])*rad; far=std::atof(argv[6])*gw::course::kKpc; back=gw::course::rotate(gw::course::rotate(d*-1,n,a),d,argc>8 ? std::atof(argv[8])*rad : 0); v.body=1; v.eye=back*far; v.galaxy=1; v.between=1;
    }
    v.focus=far; v.axes=gw::course::axes(gw::course::looking(back,Vec{0,0,1})); const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}};
    aiverse::render::Camera camera; camera.fovY=.62f; camera.zNear=gw::kNear; camera.zFar=gw::kFar; const auto turned=[&](Vec q) { return Vec{dot(scene[0],q),dot(scene[1],q),dot(scene[2],q)}; };
    const auto q=gw::course::quat({turned(v.axes.x),turned(v.axes.y),turned(v.axes.z)}); camera.setPose({0,0,0},{float(q.x),float(q.y),float(q.z),float(q.w)});
    gfx::ShaderDesc sd; sd.glslVertex=kFull; sd.glslFragment=kFilm; sd.textureSlots=1; sd.uniformSlots=0; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; pd.depthTest=pd.depthWrite=false; const auto film=dev->createPipeline(pd);
    const auto target=[&](gfx::PixelFormat f) { gfx::TextureDesc t; t.width=W; t.height=H; t.format=f; t.renderTarget=true; return dev->createTexture(t); };
    const auto color=target(gfx::PixelFormat::RGBA16F), depth=target(gfx::PixelFormat::Depth), shot=target(gfx::PixelFormat::RGBA8); bool saved=false;
    for(int i=0;i<2;++i) {
        dev->beginFrame(W,H); sky.look(space,worlds,v,worlds.date,std::max(1.,far*.2)/gw::kNear,scene,H); if(mode!="comet") galaxies.look(space,worlds,v,scene,H); glow.look(space,worlds,v,scene,worlds.date,W,H);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); sky.draw(*dev,camera,W,H); if(mode!="comet") galaxies.draw(*dev,camera,W,H);
        const auto t0=std::chrono::steady_clock::now(); glow.draw(*dev,camera,W,H); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
        dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> o) { for(std::size_t k=3;k<o.size();k+=4) o[k]=255; saved=w>0 && stbi_write_jpg(argv[2],w,h,4,o.data(),92); }); dev->endFrame();
        if(i) std::printf("%s: %zu clouds, %.0f ms %s %s\n",argv[2],glow.items().size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(),glow.error().c_str(),std::string(dev->lastError()).c_str());
    }
    return saved && glow.error().empty() ? 0 : 1;
}
