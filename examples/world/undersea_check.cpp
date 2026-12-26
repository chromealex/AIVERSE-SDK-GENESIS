// Stills from under the water of a real planet, on a headless GLES 3 context: the bed of Seabed.h, the water of Sea.h, the life of
// Undersea.h, drawn the way World.cpp draws a frame.
//   genesis_undersea_check OUT.jpg MAPS LIFE LAT LON DEPTH PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT SECONDS]
// MAPS and LIFE: folders tools/world/undersea.py unpacked. DEPTH: of the eye, metres; b2.5 is 2.5 m over the bed. PITCH: degrees above the
// horizon. FLY=n in the environment: n frames before it, as a viewer draws them, with the longest one told; PHONE=1: the phone's choices; DRAFT=1: a coarser bed, quicker.
// WRECK="titanic 0" in the environment, from examples/places: the eye stands where its part 0 is looked at from, LAT to HEADING count for
// nothing; FOV, ROLL: of the camera, radians; NEAR=.2: that much of the way to it; ROUND=20: degrees around it from there; THIN=1: Sea::thin(); BOUNCE=0: without the light from surface to surface.
// SWIM=1.2 with FLY: the eye swims there that fast, LOW=.6 metres over the bed, RATE=25 frames a second, STOP=6 seconds, then TURN=160 degrees; FILM=folder, EVERY=2: pictures of the way.
// SHOW="manta 3 1 .6 .2 .1 1": one body before the eye; three more may follow: where in its beat it is, radians, how fast that goes, radians a second, and how fast it swims past, metres a second.
//   genesis_undersea_check --find MAPS LAT LON FROM TO      places near by with a bed so deep; ROCK=.3: rocky ones, WIDE=20: degrees around
#include "CloudAir.h"
#include "Vents.h"
#include "Ice.h"
#include "Mud.h"
#include "Stones.h"
#include "Undersea.h"
#include "Wrecks.h"
#include "WetLens.h"
#include <webp/decode.h>
#include "Air.h"
#include <EGL/egl.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <thread>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gp=genesis::planet;
namespace gfx=aiverse::gfx;
using gw::Vec;
using Bytes=std::vector<std::uint8_t>;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static Bytes read(const std::string& p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }
static std::unique_ptr<gp::Surface> planet(const std::string& dir) {
    const auto g=read(dir+"/globe.json"), r=read(dir+"/relief.raw"), l=read(dir+"/life.raw"), q=read(dir+"/ground.raw");
    int w=8; while (std::size_t(w)*std::size_t(w)<r.size()) w*=2;
    if (r.size()!=std::size_t(w)*std::size_t(w) || l.size()!=r.size()/2 || q.size()!=l.size()) return nullptr;
    gp::Maps m; m.globe={reinterpret_cast<const char*>(g.data()),g.size()}; m.width=w; m.height=w/2; m.relief=r.data(); m.life={w/2,w/4,l.data()}; m.ground={w/2,w/4,q.data()};
    return gp::open(m);
}

// ----- the ground around the eye: tiles, finer towards it ---------------------------------------------------------------
struct Point { float at[3], normal[3], color[3], height; };
constexpr int N=64, W=N+3;
static void tiles(const gp::Tile& t, Vec eye, double R, double reach, std::vector<gp::Tile>& out) {
    const double side=t.side(R), away=std::max(gp::length(t.at(.5,.5)*R-eye)-side*.75,0.);      // R: to the bed under the eye
    if (away>reach) return;
    static const double rough=std::getenv("DRAFT") ? .010 : .004;
    if (side/N>std::max(away*rough,rough*3) && t.level<24) { for (int k=0;k<4;++k) tiles({t.face,t.level+1,t.x*2+(k&1),t.y*2+(k>>1)},eye,R,reach,out); return; }
    out.push_back(t);
}
static void mesh(const gp::Surface& s, const gp::Tile& t, Vec eye, std::vector<Point>& out) {
    static thread_local std::vector<double> h(W*W); static thread_local std::vector<gp::Cover> c(W*W); static thread_local std::vector<Vec> p(W*W);
    s.fill(t,N,h.data(),c.data());
    for (int j=0;j<W;++j) for (int i=0;i<W;++i) p[std::size_t(j*W+i)]=t.at(double(i-1)/N,double(j-1)/N)*(s.radius()+h[std::size_t(j*W+i)])-eye;
    out.resize((N+1)*(N+1));
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
        const std::size_t k=std::size_t((j+1)*W+i+1); const Vec n=gp::normalize(gp::cross(p[k+1]-p[k-1],p[k+W]-p[k-W])); const auto& q=c[k];
        const auto lin=[](std::uint8_t v) { return v*v/65025.f; };
        out[std::size_t(j*(N+1)+i)]={{float(p[k].x),float(p[k].y),float(p[k].z)},{float(n.x),float(n.y),float(n.z)},{lin(q.color[0]),lin(q.color[1]),lin(q.color[2])},float(h[k])};
    }
}
static const char* kGroundV=R"(
layout(location=0) in vec3 a; layout(location=1) in vec3 b; layout(location=2) in vec4 c; out vec3 vP; out vec3 vN; out vec4 vC;
layout(std140) uniform U3 { mat4 gClip; vec4 gUnit; vec4 gPlace; }; void main(){ vP=a; vN=b; vC=c; gl_Position=gClip*vec4(gUnit.y>.5?a/gUnit.x:place(a/gUnit.x),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*uGain.x); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc==7 && std::string(argv[1])=="--find") {
        const auto s=planet(argv[2]); if (!s) return 1;
        const double lat=std::atof(argv[3]), lon=std::atof(argv[4]), a=std::atof(argv[5]), b=std::atof(argv[6]); int n=0;
        const auto env=[](const char* e, double other) { return std::getenv(e) ? std::atof(std::getenv(e)) : other; }; const double stone=env("ROCK",0), wide=env("WIDE",1.5);
        gw::Bed bed[(gp::Seabed::kPatch+1)*(gp::Seabed::kPatch+1)]; const auto* sea=dynamic_cast<const gp::Seabed*>(s.get()); if (!sea) return 1;
        for (int k=0;k<20000 && n<8;++k) {
            const double r=std::sqrt(k/20000.)*wide, q=k*2.39996, y=lat+r*std::sin(q), x=lon+r*std::cos(q), h=-s->height(gp::direction(y,x),1);
            if (h<a || h>b) continue;
            double u, v; const int f=gp::faceOf(gp::direction(y,x),u,v); const double m=std::ldexp(1.,17); sea->patch({f,18,int((u+1)*m),int((v+1)*m)},bed);
            double reef=0, rock=0, up=0; for (const auto& e:bed) { reef+=e.reef; rock+=e.rock; up+=e.up; } const double c=double(std::size(bed)); if (rock/c<stone) continue;
            std::printf("%.4f %.4f  %.1f m  reef %.2f rock %.2f level %.2f\n",y,x,h,reef/c,rock/c,up/c); ++n;
        }
        return n ? 0 : 1;
    }
    if (argc<11) { std::fprintf(stderr,"genesis_undersea_check OUT.jpg MAPS LIFE LAT LON DEPTH PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT SECONDS]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string life=argv[3];
    const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    std::vector<std::unique_ptr<gp::Surface>> each; for (int i=0;i<4;++i) { each.push_back(planet(argv[2])); if (!each.back()) { std::fprintf(stderr,"no maps\n"); return 1; } }
    const auto& surface=*each[0]; const auto* seabed=dynamic_cast<const gp::Seabed*>(&surface);
    if (!seabed) { std::fprintf(stderr,"no sea\n"); return 1; }
    // The wrecks and their measured depths, before the ground is asked for anything.
    gw::CloudAir::Block scene{}; gw::CloudAir air;
    gw::Wrecks wrecks({gw::airGlsl(0)+"float wreckShade(vec3 p,vec3 n){ return 1.; }\n",gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame&) { air.bind(d,0,scene); }}); wrecks.normals(true);
    std::string wreck; int part=0; if (const char* w=std::getenv("WRECK")) { std::istringstream in(w); in>>wreck>>part; }
    if (!wreck.empty()) {
        const auto t=read("examples/places/earth.json"); wrecks.add(3,surface.radius(),surface.sea(),{reinterpret_cast<const char*>(t.data()),t.size()});
        for (const auto& s:each) dynamic_cast<gp::Seabed&>(*s).deeps(wrecks.deeps());
        wrecks.askModel=[&](const std::string& n, bool whole) { const char* light=std::getenv("LIGHT"); if (light && whole) return; const auto b=read((light ? std::string(light) : "examples/places/models")+"/"+n+".glb");      // LIGHT: a folder of unpacked twins, to see them alone
            if (!wrecks.model(*dev,n,whole,b.data(),b.size())) std::fprintf(stderr,"no model %s\n",n.c_str()); };
    }
    const double rad=gp::kPi/180, R=surface.radius(); double pitch=arg(7,0)*rad, heading=arg(8,0)*rad; const double high=arg(9,50)*rad, sunTo=arg(10,0)*rad;
    Vec up=gp::direction(std::atof(argv[4]),std::atof(argv[5])), at, look; double stand=0;
    if (!wreck.empty()) {
        dev->beginFrame(16,16); const bool there=wrecks.view(wreck,part,at,look,std::getenv("THIN") && std::atof(std::getenv("THIN"))<.5); dev->endFrame(); if (!there) { std::fprintf(stderr,"no wreck %s\n",wreck.c_str()); return 1; }
        if (const char* a=std::getenv("EYE"))          // "x y z x y z": where from and where to in the axes of the model
            for (const auto& q:wrecks.places()) if (q.id==wreck) { const auto& t=q.parts[std::size_t(part)]; double e[6]{}; std::istringstream in(a); for (double& v:e) in>>v;
                const Vec o=t.up*(surface.radius()+surface.sea()-q.depth); const auto put=[&](const double* v) { return o+t.side*v[0]+t.up*v[1]+t.bow*v[2]; }; at=put(e); look=put(e+3); }
        if (const char* a=std::getenv("NEAR")) at=at+(look-at)*std::atof(a);
        if (const char* a=std::getenv("ROUND")) { const Vec u=gp::normalize(look), d=at-look; const double k=std::atof(a)*rad; at=look+d*std::cos(k)+gp::cross(u,d)*std::sin(k)+u*(gp::dot(u,d)*(1-std::cos(k))); }
        up=gp::normalize(at); stand=gp::length(at)-R; const Vec e=gp::normalize(gp::cross(Vec{0,1,0},up)), n=gp::cross(up,e), to=look-at; heading=std::atan2(gp::dot(to,e),gp::dot(to,n)); pitch=std::asin(gp::dot(gp::normalize(to),up));
    }
    const Vec east=gp::normalize(gp::cross(Vec{0,1,0},up)), north=gp::cross(up,east);
    const double floor=surface.height(up,.02), alt=!wreck.empty() ? std::max(stand,floor+.5) : argv[6][0]=='b' ? floor+std::atof(argv[6]+1) : -std::atof(argv[6]);
    if (alt>-.3 || alt<floor+.2) { std::fprintf(stderr,"the bed lies at %.1f m\n",floor); return 1; }
    const bool earth=std::string(argv[2]).find("earth")!=std::string::npos, phone=std::getenv("PHONE")!=nullptr;
    gw::CloudAir::lean=phone;
    gw::SeaModel model; model.radius=R;
    { const auto t=read(std::string(argv[2])+"/globe.json"); const std::string_view g(reinterpret_cast<const char*>(t.data()),t.size()); const auto at=g.find("\"locked\""); model.locked=at!=g.npos && g.substr(at,14).find("true")!=g.npos; }
    gw::Frame f; f.body=3; f.width=int(arg(11,960)); f.height=int(arg(12,540)); f.radius=R; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::getenv("UNIT") ? std::atof(std::getenv("UNIT")) : .3; f.seconds=arg(13,20);
    gw::AirModel am; am.ozone=true;
    gw::Sea sea({gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { air.bind(d,n); }},[&](Vec d, double step) { return surface.height(d,std::max(step,.5)); },phone);
    std::function<void()> skins;
    if (!wreck.empty()) {
        const auto t=read("examples/world/wreck/skin.json"); const auto names=wrecks.skins({reinterpret_cast<const char*>(t.data()),t.size()});
        skins=[&,names] { { const auto b=read("examples/world/wreck/rusticles.bin"); if (!wrecks.shapes(*dev,b.data(),b.size())) std::fprintf(stderr,"no rusticles\n"); } for (std::size_t i=0;i<names.size();++i) { std::uint8_t* s[2]; int w=0,h=0; for (int k=0;k<2;++k) { const auto b=read("examples/world/wreck/"+names[i]+(k ? "_look.webp" : "_form.webp")); s[k]=WebPDecodeRGBA(b.data(),b.size(),&w,&h); }
            if (!s[0] || !s[1] || !wrecks.skin(*dev,int(i),s[0],s[1])) std::fprintf(stderr,"no surface %s: %s\n",names[i].c_str(),std::string(dev->lastError()).c_str()); for (auto* p:s) WebPFree(p); } };
    }
    gw::Stones stones(phone ? gw::StonesQuality::phone() : gw::StonesQuality{}); gw::Undersea under(sea,phone); gw::Vents vents(sea,under,phone);
    const int fly=std::getenv("FLY") ? std::atoi(std::getenv("FLY")) : 0;
    if (const char* m=std::getenv("MURK")) { gw::Murk k; std::istringstream(m)>>k.sight>>k.silt>>k.algae>>k.peat; under.murk(k); f.water={k.sight,{0,0,0},k.silt,k.algae,k.peat}; float c[3]; std::istringstream w(std::getenv("WATER") ? std::getenv("WATER") : ""); if (w>>c[0]>>c[1]>>c[2]) std::copy(c,c+3,f.water.color); }      // MURK=".8 .9 .1 .1": sight in metres, silt, algae, peat; WATER=".2 .15 .08": its colour from above
    sea.instant(!fly); under.instant(!fly); under.normals(true); sea.set(3,model); under.set(3); vents.instant(true); vents.set(3); under.guests=[&](const gw::Frame& now, const gw::SeaLife::Put& put) { vents.life(now,put);
        if (const char* t=std::getenv("SHOW")) {          // SHOW="manta 3 1 .6 .2 .1": the model, how it moves, size, metres to its middle, how far along it and up it one looks: one body side on before the eye
            std::istringstream in(t); static gw::LifeModel one; double size=1, off=1, along=0, high=0, beat=1; in>>one.file>>one.move>>size>>off>>along>>high; if (!(in>>beat)) beat=1; if (one.move==14) { one.main={.52f,.549f,.0345f}; one.second={1.38f,.05f,.546f}; } double rate=0, speed=0; in>>rate>>speed; static const double begun=now.seconds; const double since=now.seconds-begun; beat+=rate*since; along-=speed*since; const Vec up=gp::normalize(now.eye), e=gp::normalize(gp::cross(Vec{0,1,0},up)), n=gp::cross(up,e), look=(n*std::cos(heading)+e*std::sin(heading))*std::cos(pitch)+up*std::sin(pitch), side=gp::normalize(gp::cross(look,up)); put(one,look*off-side*along-up*high,side,up,size,beat,1); } }; if (const char* t=std::getenv("THIN")) sea.thin(std::atof(t));
    if (earth) under.life().earth(); else { const auto t=read(std::string(argv[2])+"/sea.txt"); under.life().computed({reinterpret_cast<const char*>(t.data()),t.size()}); }
    std::vector<std::function<void()>> later;           // in a flight the files and the bed come between the frames, as they do on a page
    // After the picture: width, height and bytes of NAME.r.webp, if there are any.
    const auto reliefOf=[](const Bytes& m, std::size_t at) { std::uint32_t w[2]{}; if (m.size()>at+8) std::memcpy(w,m.data()+at,8); return w[0] && m.size()>=at+8+std::size_t(w[0])*w[1]*4 ? gw::Undersea::Sheet4{int(w[0]),int(w[1]),m.data()+at+8} : gw::Undersea::Sheet4{}; };
    const auto model3d=[&](const std::string& file) {
        const auto m=read(life+"/"+file+".raw"); std::uint32_t head[3]{}; if (m.size()>12) std::memcpy(head,m.data(),12);
        if (m.size()<12+std::size_t(head[0])+std::size_t(head[1])*head[2]*4 || !under.model(*dev,file,m.data()+12,head[0],int(head[1]),int(head[2]),m.data()+12+head[0],reliefOf(m,12+head[0]+std::size_t(head[1])*head[2]*4))) std::fprintf(stderr,"no model %s\n",file.c_str()); };
    if (const auto t=read(life+"/surface.raw");t.size()>8) { std::uint32_t w[2]; std::memcpy(w,t.data(),8); if (earth && t.size()==8+std::size_t(w[0])*w[1]) under.temperatures(int(w[0]),int(w[1]),t.data()+8,.13,-2); }
    double beds=0; int bedCount=0;
    // What the workers of the page do: tiles of the bed. In a flight they and the files come between the frames, for a still at once.
    const auto grow=[&](bool all) {
        std::vector<gw::Want> some; under.wants(some); static std::vector<std::uint8_t> bytes;
        for (const auto& w:some) {
            const auto t0=std::chrono::steady_clock::now(); bytes.clear(); gw::growBed(*seabed,w.tile,bytes);
            beds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); ++bedCount; under.give(*dev,w.body,w.tile,bytes.data(),bytes.size()); if (!all) return true; }
        return !some.empty(); };
    under.askModel=[&](const std::string& n) { if (fly) later.push_back([&,n] { model3d(n); }); else model3d(n); };
    f.eye=up*(R+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))*aiverse::render::quat::axisAngle({0,0,1},float(std::getenv("ROLL") ? std::atof(std::getenv("ROLL")) : 0)));
    f.camera.fovY=std::getenv("FOV") ? float(std::atof(std::getenv("FOV"))) : .92f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const Vec sun=up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high); f.sun=f.toSceneAxis(sun);

    dev->beginFrame(f.width,f.height);
    if (!sea.init(*dev) || !under.init(*dev) || !vents.init(*dev) || !stones.init(*dev) || !wrecks.init(*dev)) { std::fprintf(stderr,"%s%s%s%s\n",sea.error().c_str(),under.error().c_str(),vents.error().c_str(),wrecks.error().c_str()); return 1; }
    if (skins) { dev->beginFrame(16,16); skins(); dev->endFrame(); }
    air.init(*dev); air.set(am,R);
    { const auto b=read(std::getenv("STONES") ? std::getenv("STONES") : "stones.raw"); if (!stones.models(*dev,b.data(),b.size())) std::fprintf(stderr,"no stones: STONES=stones.bin of the built page\n"); stones.instant(true); stones.stand(3,true); stones.under(alt-floor); }
    // The ground: the sheet as the viewer gives it, and its own light.
    std::vector<gp::Tile> list; for (int face=0;face<6;++face) tiles({face,0,0,0},f.eye,R+floor,std::getenv("DRAFT") ? 160 : 260,list);
    std::vector<std::vector<Point>> meshes(list.size()); std::atomic<std::size_t> next=0; std::vector<std::thread> pool;
    const auto g0=std::chrono::steady_clock::now();
    for (int i=0;i<4;++i) pool.emplace_back([&,i] { for (std::size_t k;(k=next++)<list.size();) mesh(*each[std::size_t(i)],list[k],f.eye,meshes[k]); });
    for (auto& t:pool) t.join();
    std::printf("bed at %.2f m, %zu tiles in %.1f s\n",floor,list.size(),std::chrono::duration<double>(std::chrono::steady_clock::now()-g0).count());
    std::vector<gfx::BufferHandle> buffers; for (const auto& m:meshes) { gfx::BufferDesc b; b.size=m.size()*sizeof(Point); b.data=m.data(); buffers.push_back(dev->createBuffer(b)); }
    std::vector<std::uint16_t> k; for (int j=0;j<N;++j) for (int i=0;i<N;++i) { const int a=j*(N+1)+i; for (int q:{a,a+1,a+N+2,a,a+N+2,a+N+1}) k.push_back(std::uint16_t(q)); }
    gfx::BufferDesc ib; ib.type=gfx::BufferType::Index; ib.size=k.size()*2; ib.data=k.data(); const auto grid=dev->createBuffer(ib);
    const std::string vertex=std::string(gw::kPlaceGlsl)+kGroundV, take="in vec3 vP; in vec3 vN; in vec4 vC;\n",
        sheet=take+"layout(std140) uniform U3 { mat4 gClip; vec4 gUnit; vec4 gPlace; };\n"+(phone ? "uniform sampler2D tex0;\n#define MUD_SHEET tex0\n"+std::string(gw::kMudPaintGlsl) : std::string(gw::kMudGlsl))+"layout(location=0) out vec4 o; layout(location=1) out vec4 q; void main(){ o=vec4(vC.rgb,vC.a); vec3 n=normalize(vN); seaMud(gPlace.xyz+vP,normalize(cross(dFdx(vP),dFdy(vP))*sign(dot(cross(dFdx(vP),dFdy(vP)),n))),length(fwidth(vP))*.7,-vC.a,smoothstep(.16,.10,dot(vC.rgb,vec3(.3,.5,.2))),o.rgb,n); q=vec4(n*.5+.5,1.); }\n",
        lit=gw::CloudAir::glsl(0)+take+"layout(location=0) out vec4 o; void main(){ vec3 up=normalize(aEye.xyz+vP), n=normalize(vN); float mu=dot(up,aTo.xyz); o=vec4(rtsEncodeScene(vC.rgb*(airSun(aSize.x,mu)*max(dot(n,aTo.xyz),0.)+airSky(mu)*(.6+.4*dot(n,up)))*.3183),1.); }\n";
    const auto pipe=[&](const std::string& s, bool two) {
        gfx::ShaderDesc d; d.glslVertex=vertex.c_str(); d.glslFragment=s.c_str(); d.textureSlots=3; d.uniformSlots=4; d.label="bed"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.cull=gfx::CullMode::None; p.stride=sizeof(Point); p.attrCount=3;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::Float4,24};
        if (two) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
        if (!p.shader.valid()) std::fprintf(stderr,"%s\n",dev->lastError().c_str());
        return dev->createPipeline(p); };
    gfx::PipelineHandle drawCast; { gfx::ShaderDesc d; d.glslVertex=vertex.c_str(); d.glslFragment="void main(){}\n"; d.uniformSlots=4; d.label="bed shadow"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.cull=gfx::CullMode::None; p.stride=sizeof(Point); p.attrCount=3; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::Float4,24}; drawCast=dev->createPipeline(p); }
    const auto drawLit=pipe(lit,false), drawSheet=pipe(sheet,true); gw::Program film;
    if (!drawLit.valid() || !drawSheet.valid() || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    const auto depth=[&](int w,int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(f.width,f.height);
    f.groundDepth=depth(f.width,f.height); f.groundSheet=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"sheet"); const auto normals=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"marks"); f.groundWidth=f.width; f.groundHeight=f.height; f.groundMarks=normals;
    struct { float clip[16]; gw::float4 unit, place; } g{}; {
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}}; for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto m=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view()*turn; std::copy(m.m,m.m+16,g.clip); g.unit.x=float(f.unit); const auto e=gw::iceAt(f); g.place={e.x,e.y,e.z,0}; }
    gfx::TextureHandle marks; if (phone) { const auto paint=gw::paintMud(); gfx::TextureDesc t; t.width=t.height=gw::kMudSide; t.repeat=t.mipmaps=true; t.data=paint.data(); marks=dev->createTexture(t); }
    const auto ground=[&](gfx::PipelineHandle p) { dev->setPipeline(p); air.bind(*dev,0); if (phone && p.id==drawSheet.id) dev->setTexture(0,marks); dev->setUniforms(3,&g,sizeof(g)); dev->setIndexBuffer(grid); for (const auto& b:buffers) { dev->setVertexBuffer(b); dev->drawIndexed(std::uint32_t(k.size())); } };
    under.stage.ahead=[&](const gw::Frame& now) { return wrecks.ahead(now); };
    under.stage.solids=[&](Vec p, double reach, gw::Solids& s) { wrecks.solids(p,reach,s); };
    under.stage.cast=[&](gfx::Device& d, const gw::Frame& now) {
        aiverse::render::mat4 turn; { const auto e=now.toSceneAxis((f.eye-now.eye)*(1/f.unit)); turn.at(0,3)=e.x; turn.at(1,3)=e.y; turn.at(2,3)=e.z; } const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}}; for (int c=0;c<3;++c) { const auto v=now.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto was=g; const auto m=now.sunClip*turn; std::copy(m.m,m.m+16,g.clip); g.unit.y=1; ground(drawCast); g=was; vents.shadow(d,now); wrecks.shadow(d,now); stones.shadow(d,now); };
    if (std::getenv("BOUNCE")) under.bounce(std::atoi(std::getenv("BOUNCE"))!=0);
    double own=0, ownMost=0;
    const auto frame=[&](const gw::Frame& now) {
        air.prepare(*dev,now,gw::Lens::of(now)); scene=air.block();
        { const auto e=now.toSceneAxis(now.eye), s=now.toSceneAxis(sun); scene.eye={e.x,e.y,e.z,float(alt)}; scene.to={s.x,s.y,s.z,.0047f}; }
        gfx::RenderTargetPassDesc r; r.colorCount=2; r.colors[0].texture=f.groundSheet; r.colors[0].clearColor[3]=60000; r.colors[1].texture=f.groundMarks; r.depth.texture=f.groundDepth; dev->beginRenderTargets(r); ground(drawSheet); { const auto m=now.camera.proj(float(now.width)/float(now.height),false)*now.camera.view(); vents.sheet(*dev,now,m); wrecks.sheet(*dev,now,m); stones.sheet(*dev,now,m); } dev->endPass();
        if (!wreck.empty()) under.survey(true);
        sea.prepare(*dev,now); { const auto t=std::chrono::steady_clock::now(); if (std::getenv("SPLASH")) under.splash(f.eye+gp::normalize(f.eye)*alt*-1,std::atof(std::getenv("SPLASH"))); under.prepare(*dev,now); if (!fly) while (grow(true)) under.prepare(*dev,now); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(); own+=ms; ownMost=std::max(ownMost,ms); }
        vents.prepare(*dev,now);
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); ground(drawLit); vents.opaque(*dev,now); wrecks.opaque(*dev,now); sea.blend(*dev,now); under.blend(*dev,now); vents.blend(*dev,now); dev->endPass(); };
    const auto t0=std::chrono::steady_clock::now(); double worst=0;
    const double pace=std::getenv("SWIM") ? std::atof(std::getenv("SWIM")) : 0, low=std::getenv("LOW") ? std::atof(std::getenv("LOW")) : alt-floor, rate=std::getenv("RATE") ? std::atof(std::getenv("RATE")) : 60; int shotNo=0; double turned=0;
    const int filmEvery=std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1; const double stopAt=std::getenv("STOP") ? std::atof(std::getenv("STOP")) : 1e9, turnBy=(std::getenv("TURN") ? std::atof(std::getenv("TURN")) : 0)*rad;
    under.stage.bed=[&](Vec d) { return surface.height(d,.05); }; double went=0;
    // The bed was built around the last place; seen from another one its triangles move the other way.
    const auto shift=[&](const gw::Frame& now) { const auto e=now.toSceneAxis((f.eye-now.eye)*(1/f.unit)); auto m=now.camera.proj(float(f.width)/float(f.height),false)*now.camera.view(); aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=now.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; } turn.at(0,3)=e.x; turn.at(1,3)=e.y; turn.at(2,3)=e.z; m=m*turn; std::copy(m.m,m.m+16,g.clip); };
    for (int i=fly;i>0;--i) { gw::Frame now=f; now.dt=float(1/rate); now.seconds=f.seconds-i/rate;
        if (pace!=0) { const double since=(fly-i)/rate, go=pace*std::clamp((stopAt-since)/.4,0.,1.)*std::min(since/.5,1.); went+=go/rate; const Vec ahead=north*std::cos(heading)+east*std::sin(heading), d=gp::normalize(up*R+ahead*(went-pace*std::min(double(fly)/rate,stopAt)*.9)); now.eye=d*(R+surface.height(d,.3)+low);
            if (since>stopAt+.3 && turned<1) turned=std::min(turned+1/rate/2.2,1.); const double a=turnBy*turned*turned*(3-2*turned);
            now.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading-a))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); now.altitude=gp::length(now.eye)-R; shift(now); } const auto t1=std::chrono::steady_clock::now(); frame(now); dev->endFrame(); for (int q=0;q<2 && !later.empty();++q) { later.front()(); later.erase(later.begin()); } grow(false); worst=std::max(worst,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count()); 
        if (const char* to=std::getenv("FILM");to && (fly-i)%filmEvery==0) {
            dev->beginFrame(f.width,f.height); const float light[4]={2.35f,0,0,0}; gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,light,sizeof(light)); dev->draw(3); dev->endPass();
            char name[512]; std::snprintf(name,sizeof name,"%s/%04d.jpg",to,shotNo++); dev->captureTexture(shot,[&](int w,int h,Bytes out) { stbi_write_jpg(name,w,h,4,out.data(),93); }); dev->endFrame(); }
        dev->beginFrame(f.width,f.height); }
    if (pace!=0) { std::printf("%zu grains, %zu whirls\n",under.silt().grains().size(),under.silt().whirls().size()); std::printf("%.1f ms a frame under water\n",own/std::max(fly,1)); return 0; }
    // The mouths and chimneys, as the workers send them; one frame more, for they are in the sheet before the water is prepared.
    frame(f);
    for (int round=0;round<2;++round) {                 // the record of the smoke is asked for once a field is there
        std::vector<gw::Want> list2; vents.wants(list2); std::size_t bytes=0; const auto t=std::chrono::steady_clock::now();
        for (const auto& w:list2) { std::vector<std::uint8_t> b; gw::Vents::grow(surface,w.tile,b); bytes+=b.size(); vents.give(*dev,3,w.tile,b.data(),b.size()); }
        std::printf("%zu tiles of vents, %zu bytes, %.0f ms\n",list2.size(),bytes,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
        if (!bytes) break;
        frame(f); frame(f);
    }
    int beds2=0; std::vector<gw::Want> list2; for (int i=0;i<12;++i) { list2.clear(); stones.wants(list2); if (list2.empty()) break; for (const auto& w:list2) { std::vector<std::uint8_t> b; gp::Scree::grow(surface,w.tile,b); ++beds2; stones.give(*dev,3,w.tile,b.data(),b.size()); } f.seconds+=.001; frame(f); }
    std::printf("%d beds of stones, %d drawn\n",beds2,stones.drawn(3));
    const float gain[4]={2.35f,0,0,0};
    if (const char* to=std::getenv("REEL")) {           // REEL=DIR, REELS=60: the same view while the smoke rises, twenty-four pictures a second: life takes no longer steps than a twentieth
        const auto wet=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"reel");
        if (const char* pan=std::getenv("PAN")) f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading-std::atof(pan)*rad))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));      // PAN=-30: turned after those who walk off, degrees
        for (int i=0,n=std::getenv("REELS") ? std::atoi(std::getenv("REELS")) : 60;i<n;++i) {
            f.seconds+=1/24.; f.dt=float(1/24.); frame(f);
            gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof(gain)); dev->draw(3); dev->endPass();
            const bool hot=vents.hazy(); if (hot) { p.colorTarget=wet; dev->beginPass(p); vents.haze(*dev,f,shot); dev->endPass(); }
            char name[512]; std::snprintf(name,sizeof name,"%s/%04d.jpg",to,i); dev->captureTexture(hot ? wet : shot,[&](int w,int h,Bytes out) { stbi_write_jpg(name,w,h,4,out.data(),93); });
            dev->endFrame(); dev->beginFrame(f.width,f.height); }
        frame(f);
    }
    gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof(gain)); dev->draw(3); dev->endPass();
    bool saved=false;
    if (const char* t=std::getenv("LENS")) {              // LENS=.6: the picture through a glass that came out of the water so many seconds ago
        gw::WetLens lens; if (!lens.init(*dev)) { std::fprintf(stderr,"%s\n",lens.error().c_str()); return 1; }
        const auto wet=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"wet"); lens.age(std::atof(t));
        gfx::PassDesc p; p.colorTarget=wet; dev->beginPass(p); lens.draw(*dev,shot,f.width,f.height); dev->endPass();
        dev->captureTexture(wet,[&](int w,int h,Bytes out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); });
    } else if (vents.hazy()) {
        const auto wet=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"hot"); gfx::PassDesc p; p.colorTarget=wet; dev->beginPass(p); vents.haze(*dev,f,shot); dev->endPass();
        dev->captureTexture(wet,[&](int w,int h,Bytes out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); });
    } else dev->captureTexture(shot,[&](int w,int h,Bytes out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); });
    dev->endFrame();
    const auto r=under.reading();
    std::printf("%s ready %.2f, %.1f s, %d tiles of life %.0f ms each%s, %.0f m, %.0f kPa, %.1f C, light %.2g%s%s\n",argv[1],under.ready(),std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),bedCount,beds/std::max(bedCount,1),fly ? (", longest frame "+std::to_string(int(worst))+" ms; of this layer "+std::to_string(own/(fly+1))+" ms, longest "+std::to_string(ownMost)).c_str() : "",r.depthM,r.pressurePa/1000,r.temperatureC,r.light,dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    std::printf("bounce: %d triangles, %.1f ms, %zu probes wait\n",under.lamp().bounce.triangles(),under.lamp().bounce.spent(),under.lamp().bounce.waiting());
    if (!wreck.empty()) std::printf("  %d hulls, ready %.2f, nearest %.1f m\n",wrecks.hulls(),wrecks.ready(),wrecks.nearest(3,f.eye,0));
    int shown=0; for (const auto& s:under.life().seen()) if (++shown<9) std::printf("  %s %s %.1f m\n",s.kind->name.c_str(),s.kind->latin.c_str(),s.distance);
    return saved ? 0 : 1;
}
