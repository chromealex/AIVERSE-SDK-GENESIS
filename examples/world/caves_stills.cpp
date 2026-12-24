// Stills of the caves under the towers of M6-117 (CaveLayer.h) on a headless GLES 3 context.
//   genesis_caves_stills OUT.jpg X Y Z HEADING PITCH [SECONDS DAY WIDTH HEIGHT]
// Metres from the middle of the towers (east, north, up), degrees; SECONDS since the eclipse began, 0: by day; DAY: share of the daylight. X=hall or X=nest: the stops of the way
// (the four numbers after it are not read). In the environment: PHONE=1; GAIN; FOV=radians; TOUR=seconds since the camera went in from over the tower
#include "CaveLayer.h"
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; namespace cave=genesis::world::cave;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"genesis_caves_stills OUT.jpg X Y Z HEADING PITCH [SECONDS DAY WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; }; const std::string first=argv[2];
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.width=int(arg(9,1280)); f.height=int(arg(10,720)); const int w0=f.width, h0=f.height, W=w0*2, H=h0*2; const double since=arg(7,0), day=arg(8,1), rad=gp::kPi/180;
    cave::Way way(7); const auto run=[&](cave::Stop s) { const auto& t=way.field().towers()[0]; const auto a=t.axis(t.tall); way.enter({a[0]+3,a[1]-2,t.tall+14.},0,-1.4); way.to(s); int n=0; while (way.going() && n<4000) { way.step(.05); ++n; } std::printf("there in %.0f s\n",n*.05); };
    if (first=="hall" || first=="nest") run(first=="hall" ? cave::Hall : cave::Nest); else way.enter({arg(2,0),arg(3,0),arg(4,-26)},arg(5,0)*rad,arg(6,0)*rad), way.look(1,0); for (int i=0;i<20;++i) way.step(.05);
    if (std::getenv("TOUR")) { const auto& t=way.field().towers()[0]; const auto a=t.axis(t.tall); way.enter({a[0]+3,a[1]-2,t.tall+14.},0,-1.4); way.to(first=="nest" ? cave::Nest : cave::Hall); for (double s=env("TOUR",0);s>0;s-=.05) way.step(.05); }
    const auto e=way.eye(); std::printf("eye %.1f %.1f %.1f, %.2f m to the wall, dark %.2f\n",e.x,e.y,e.z,way.room(e),way.dark());
    f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=float(env("FOV",.95)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.seconds=100; f.dt=.1f;
    std::vector<std::uint8_t> bytes; cave::pack(cave::carve(way.field(),gw::CaveLayer::step(phone)),bytes); dev->beginFrame(W,H); gw::CaveLayer layer; gw::Program film;
    if (!layer.init(*dev,phone) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s %s\n",layer.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    if (!layer.give(*dev,bytes.data(),bytes.size(),way.field(),phone ? 3600 : 9000)) return 1;
    // WHO: number of an animal to stand before, SPAN metres off (2), TURN round it, degrees.
    if (std::getenv("WHO")) { genesis::world::spire::Bird b; layer.colony().step(.01f,100,false); if (layer.colony().bird(std::size_t(env("WHO",0)),100,b)) { const double far=env("SPAN",2), h=(b.beat<0 ? std::atan2(b.dir[1],b.dir[0])*180/gp::kPi+90 : 0)+env("TURN",0), a=h*rad; const gp::Vec c{b.at[0]+std::cos(a)*far,b.at[1]+std::sin(a)*far,b.at[2]-.5*b.size-far*.25}; way.enter(c,0,0); double best=-9, look=0; for (int k=0;k<720;++k) { way.enter(c,k*rad*.5,.2); const auto t=way.axes(); const double q=-(t.back.x*(b.at[0]-c.x)+t.back.y*(b.at[1]-c.y)); if (q>best) { best=q; look=k*rad*.5; } } way.enter(c,look,std::atan2(far*.25,far)); way.look(1,0); for (int k=0;k<20;++k) way.step(.05); std::printf("animal at %.1f %.1f %.1f, span %.2f\n",b.at[0],b.at[1],b.at[2],b.size); } }
    gfx::TextureDesc zd; zd.width=W; zd.height=H; zd.format=gfx::PixelFormat::Depth; zd.filter=gfx::Filter::Nearest; zd.renderTarget=true; const auto z=dev->createTexture(zd); const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,w0,h0,gfx::PixelFormat::RGBA8,false,"shot");
    std::array<float,116> frame{}; const auto clip=f.camera.proj(float(W)/float(H),dev->info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(&frame[0],clip.m,64); f.width=W; f.height=H; gw::SpireSpec spec;
    const auto light=aiverse::render::float3{float(1.0*day),float(.80*day),float(.58*day)}; double spent=0; int n=0; for (double t=0;t<=since;t+=.1,++n) { f.seconds=100+t; layer.prepare(*dev,way,f,light,since>0,spec,way.dark()); spent+=layer.took(); } std::printf("%d fly, %d drawn, %.2f ms\n",layer.colony().flying(),layer.drawn(),spent/n);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p); layer.draw(*dev,[&] { dev->setUniforms(1,frame.data(),sizeof frame); }); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",1.6)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,q.data(),93); }); dev->endFrame(); std::printf("%s%s\n",argv[1],std::string(dev->lastError()).c_str()); return saved ? 0 : 1;
}
