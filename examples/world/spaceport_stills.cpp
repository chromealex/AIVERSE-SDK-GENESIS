// Stills of a launch (Spaceport.h) over the land of a planet of a film, on a headless GLES 3 context: the ground is a plain mesh of the heights, lit in the
// air of the planet, with one map for the sun's shadow. Not the shaders of the ground of the viewer.
//   genesis_spaceport_stills examples/site/films/systems.json OUT PEOPLE X Y Z SUN_HEIGHT SUN_AZIMUTH WIDTHxHEIGHT SECONDS...
// Writes OUT-SECONDS.jpg. The eye: X along the lean of the climb, Y to its left, Z over the ground of the pad, metres; it looks at the rocket. SEE=0 a satellite (WHICH), 1 the station, 2 the ship at SECONDS from its start, 4 one that is put together (BUILT), 3 the ships of YARD where BERTHS puts them, or the one whose height of folk and row of numbers (shipform::pack) the file BUILT holds; FOLLOW=1: X, Y, Z from the rocket.
// PLANET (film-edmunds), LAT, LON, LOAD (tonnes), LOOK=metres up the rocket, AIM=x,y,z of the pad instead, FOV=radians, GAIN, CRAFT (0..5), MATTER (where NAME_form.rgba and NAME_look.rgba of examples/world/materials lie unpacked), G (weight in that of the Earth), BARS, DRY=1, ROUGH=1 in the environment.
#include "../planet/Imagine.h"
#include "Spaceport.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx;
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
static const char* kGroundVs=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec3 a_c; out vec3 vC; layout(std140) uniform U0 { mat4 gClip; vec4 gHow; }; out vec3 vP; out vec3 vN;
void main(){ vP=a_at; vN=a_n; vC=a_c; vec3 s=a_at/gHow.x; gl_Position=gHow.y>.5?gClip*vec4(s,1.):gClip*vec4(place(s),1.); }
)";
static const char* kGroundFs=R"(
in vec3 vP; in vec3 vN; in vec3 vC; layout(location=0) out vec4 o;
void main(){ vec3 up=normalize(vP+aEye.xyz), N=normalize(vN), L, T; float mu=dot(up,aTo.xyz); L=vC*(airSun(length(vP+aEye.xyz),mu)*smoothstep(-.02,.03,mu)*max(dot(N,aTo.xyz),0.)*sunShade(vP/gHow.x,N)+airSky(mu)*(.5+.5*dot(N,up)))*.31831; vec3 H; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(vec3(s,-1.)), L, T; d=normalize(uX.xyz*s.x+uY.xyz*s.y+uZ.xyz); airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<11) { std::fprintf(stderr,"genesis_spaceport_stills systems.json OUT PEOPLE X Y Z SUN_HEIGHT SUN_AZIMUTH WIDTHxHEIGHT SECONDS...\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; };
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    const char* which=std::getenv("PLANET") ? std::getenv("PLANET") : "film-edmunds"; const std::string body=object(told.find('{',told.find("\"numbers\"",told.find(std::string("\"id\":\"")+which+"\"")))); const gp::Json given(body);
    const auto o=gp::imagine(body,1024); const auto make=[&] { return gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); }; const auto surface=make(); std::vector<std::unique_ptr<gp::Surface>> own; for (int i=0;i<4;++i) own.push_back(make());
    const double R=surface->radius(), rad=gp::kPi/180; const gp::Json numbers(o.globe);
    // A flat dry place, unless one is named.
    double lat=env("LAT",99), lon=env("LON",0); if (lat>90) { double best=1e9; for (int i=0;i<4000;++i) { const double a=gw::hamlet::dice(unsigned(i),1)*60-30, b=gw::hamlet::dice(unsigned(i),2)*360-180; const Vec d=gp::direction(a,b); const double h=surface->height(d,50); if (h<25 || h>1500) continue; double rough=0; const Vec e=gp::normalize(gp::cross({0,1,0},d)), n=gp::cross(d,e); for (int k=0;k<12;++k) for (double q:{120.,700.,4000.}) rough=std::max(rough,std::fabs(surface->height(gp::normalize(d*R+e*(q*std::cos(k*.5236))+n*(q*std::sin(k*.5236))),20)-h)/(q+200)); if (rough<best) { best=rough; lat=a; lon=b; } } std::printf("LAT=%.4f LON=%.4f slope %.3f\n",lat,lon,best); }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); gw::Frame f; f.body=3; f.width=std::atoi(argv[9]); f.height=std::atoi(std::strchr(argv[9],'x')+1); const int fine=std::getenv("ROUGH") ? 1 : 2, W=f.width*fine, H=f.height*fine, w0=f.width, h0=f.height;
    gw::Air sheets; const auto sheetsOf=[&](int) -> const gw::Air* { return &sheets; }; std::function<void()> sun; gw::Spaceport layer([&] { sun(); },sheetsOf,[&](int, Vec d) { return surface->height(d,1); }); layer.instant(true);
    gw::SpaceportSpec spec; spec.lat=lat; spec.lon=lon; spec.people=unsigned(std::atoi(argv[3])); spec.load=env("LOAD",7); spec.craft=int(env("CRAFT",-1)); spec.wet=!std::getenv("DRY"); spec.fire=std::getenv("FIRE")!=nullptr; spec.world={env("G",given.number("gravityG",1))*9.81,R,env("BARS",given.number("pressurePa",101325)/1e5)*1e5,given.number("surfaceC",15)+273.15,given.number("air.molarMg",28960)/1e6,given.number("dayHours",24)*3600}; const char* tone[3]{"ground.soil.0","ground.soil.1","ground.soil.2"}; for (int i=0;i<3;++i) spec.soil[i]=float(given.number(tone[i],.2));
    if (const char* q=std::getenv("ROAD")) { gw::SpaceportSpec::Road w; std::sscanf(q,"%d,%d,%d,%lf,%lf,%lf,%lf",&w.hold,&w.gives,&w.stuff,&w.high,&w.speed,&w.tilt,&w.length); spec.road=w; } spec.turn=env("TURN",90);      // ROAD=hold,gives,stuff,high,speed,tilt,length
    layer.set(3,R,spec); const auto& l=layer.launch(); std::printf("%.2f g, %.2f bar: %d stages, %.0f m, %.0f t, %.1f t for one, orbit %.0f km in %.0f s\n",spec.world.gravity/9.81,spec.world.pressure/1e5,int(l.stages.size()),l.length,l.mass/1000,l.perTonne,l.orbit/1000,l.way.empty() ? 0 : l.way.back().t); if (!layer.can()) return 3; if (layer.winged()) { const auto& c=layer.carrier(); std::printf("wings: %d of %d fit; %d pairs, %d hulls, %d fans, %.0f m across, %.1f m chord, %.1f t of its own, %.1f t in all, %.0f:1, %.0f m to start, %.0f s before\n",c.fit,c.tried,c.pairs,c.hulls,c.engines,c.span,c.chord,c.dry/1000,c.mass/1000,1/c.drag,c.roll,layer.lead()); } if (layer.other()) { const auto& g=layer.lift().go; std::printf("no fire: way %d, top %.0f km, thread %.0f times, %.3g kg, %.3g J, %.3g W, %.0f s, speed %.0f of %.0f; %zu + %zu triangles\n",int(g.way),g.top/1000,g.taper,g.mass,g.energy,g.power,layer.lasts(),g.path.back().speed,g.orbital,layer.lift().base.index.size()/3,layer.lift().craft.index.size()/3); }
    // Above it: satellites, a station and a ship to a moon that the planet of this still is given.
    const double mu=spec.world.gravity*R*R, spin=2*gp::kPi/spec.world.day; const auto moonAt=[&](double jd) { const double a=std::fmod(std::sqrt(mu/std::pow(R*40,3))*(jd-2461400)*86400,2*gp::kPi)+1; return Vec{std::cos(a),0,-std::sin(a)}*(R*40); };
    { gw::orbits::Sky sky; sky.star=0; sky.from=[=](int a, int b, double jd) { return a==3 && b==4 ? moonAt(jd) : a==4 && b==3 ? moonAt(jd)*-1. : Vec{}; }; sky.mu=[=](int i) { return i==4 ? mu*.012 : mu; }; const double low=R+l.orbit; sky.low=[=](int i) { return i==4 ? R*.28 : low; }; layer.fleet({60,true,{4}},sky,[=](int, double jd, Vec v) { const double a=std::fmod(spin*(jd-2461400)*86400,2*gp::kPi); return Vec{v.x*std::cos(a)-v.z*std::sin(a),v.y,v.x*std::sin(a)+v.z*std::cos(a)}; },{0,1,0}); }
    f.eye=layer.place(0,0,2); f.radius=R; dev->beginFrame(W,H); if (!layer.init(*dev)) { std::fprintf(stderr,"%s\n",layer.error().c_str()); return 1; } if (const char* dir=std::getenv("MATTER")) for (const auto& q:gw::Matter::kSheets) { const auto read=[&](const char* k) { std::ifstream i(std::string(dir)+"/"+q.name+k,std::ios::binary); return std::vector<char>{std::istreambuf_iterator<char>(i),{}}; }; const auto a=read("_form.rgba"), b=read("_look.rgba"); if (a.size()==512*1024*4 && b.size()==a.size()) layer.sheet(*dev,q.name,reinterpret_cast<const std::uint8_t*>(a.data()),reinterpret_cast<const std::uint8_t*>(b.data())); } f.body=3; f.width=w0; f.height=h0; f.camera.fovY=.6f; layer.prepare(*dev,f); dev->endFrame();
    const auto level=surface->height(gp::direction(lat,lon),1); const Vec zero=gp::direction(lat,lon)*(R+level);
  for (int shot=10;shot<argc;++shot) { const double T=std::atof(argv[shot]); layer.clock(T); f.width=w0; f.height=h0;
    const Vec X=gp::normalize(layer.place(1000,0,0)-layer.place(0,0,0)), Y=gp::normalize(layer.place(0,1000,0)-layer.place(0,0,0)), U=gp::direction(lat,lon); f.julianDay=2461400+T/86400; auto p0=layer.pose(T); if (!layer.stands()) p0.at=p0.at+U*level; const bool follow=std::getenv("FOLLOW") || std::getenv("SEE"); const char* near_=std::getenv("SEE"); const int kind=near_ ? std::atoi(near_) : -1; if (kind>=0) { if (kind==2) { const auto r=layer.ship(0).round(layer.sky(),2461400); f.julianDay=r.start+T/86400; } const bool yard=kind==3; auto q=layer.seen(yard ? 1 : kind,int(env("WHICH",1)),f.julianDay); if (yard) q.at=gp::normalize(q.at+q.nose*(R*env("AWAY",.4)))*gp::length(q.at); const auto q2=kind==2 ? layer.seen(2,0,f.julianDay) : q; p0.at=q2.at; p0.nose=q2.nose; layer.flies(false); }
    if (kind==4) { if (const char* q=std::getenv("BUILT"); q && shot==10) { std::ifstream row(q); double tall=1.7, n; row>>tall; std::vector<double> all; while (row>>n) all.push_back(n); layer.built({aiverse::genesis::shipform::unpack(all)},tall); } layer.raise(100,1,f.julianDay-T+60); const auto q=layer.seen(4,0,f.julianDay); p0.at=q.at; p0.nose=q.nose; }      // the ship they put together, SECONDS parts of a hundred
    Vec ox=X, oy=Y, ou=U; if (kind>=0) { ou=gp::normalize(p0.at); ox=gp::normalize(p0.nose-ou*gp::dot(p0.nose,ou)); oy=gp::cross(ou,ox); }
    if (kind==3) {      // YARD=drive;watts of each step   BERTHS=hull,x,y,z,heading,pitch,roll;...
        std::vector<gw::rocket::fleet::Vessel> v; const char* y=std::getenv("YARD"); char* e=nullptr; const int drive=y ? int(std::strtod(y,&e)) : 0; for (int i=0;i<gw::rocket::fleet::kSteps;++i) { const double w=e && *e ? std::strtod(e+1,&e) : 1e12; v.push_back(gw::rocket::fleet::ship(gw::rocket::fleet::Step(i),gw::rocket::fleet::Drive(drive),w,env("FLUX",1361),spec.load*1000)); if (shot==10) std::printf("step %d: %.0f m, %.3g t, %d aboard\n",i,v.back().length,v.back().mass/1000,v.back().people); }
        std::vector<gw::Spaceport::Berth> b; const char* t=std::getenv("BERTHS"); while (t && *t) { int k=0, n=0; double x=0, yy=0, z=0, h=0, c=0, r=0; if (std::sscanf(t,"%d,%lf,%lf,%lf,%lf,%lf,%lf%n",&k,&x,&yy,&z,&h,&c,&r,&n)<7) break; h*=rad; c*=rad; r*=rad; const Vec nose=(ox*std::cos(h)+oy*std::sin(h))*std::cos(c)+ou*std::sin(c), side=gp::normalize(gp::cross(std::fabs(std::sin(c))<.99 ? ou : ox,nose)); b.push_back({k,p0.at+ox*x+oy*yy+ou*z,nose,side*std::cos(r)+gp::cross(nose,side)*std::sin(r)}); t+=n; if (*t==';') ++t; } if (const char* q=std::getenv("BUILT"); q && shot==10) { std::ifstream row(q); double tall=1.7, n; row>>tall; std::vector<double> all; while (row>>n) all.push_back(n); layer.built({aiverse::genesis::shipform::unpack(all)},tall); } if (shot==10) layer.yard(std::getenv("BUILT") ? decltype(v){} : std::move(v)); layer.berths(std::move(b)); } const Vec off=ox*std::atof(argv[4])+oy*std::atof(argv[5])+ou*std::atof(argv[6]); f.eye=follow ? p0.at+off : zero+off; if (!follow) { const Vec d=gp::normalize(f.eye); const double h=surface->height(d,1)+std::atof(argv[6]); f.eye=d*(R+h); }
    Vec aim=kind>=0 ? p0.at : p0.at+p0.nose*env("LOOK",layer.length()*.45); if (const char* a=std::getenv("AIM")) { double x=0,y=0,z=0; std::sscanf(a,"%lf,%lf,%lf",&x,&y,&z); aim=zero+X*x+Y*y+U*z; }
    const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), look=gp::normalize(aim-f.eye); const double floor=surface->height(up,.5); f.altitude=std::max(gp::length(f.eye)-R-floor,1.7); f.pixels=1e6; f.unit=std::max(1.,(follow ? std::min(f.altitude,gp::length(f.eye-aim)) : f.altitude)/50); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const double pitch=std::asin(std::clamp(gp::dot(look,up),-.9999,.9999)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=float(env("FOV",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.seconds=100+T;
    if (kind>=0) f.sunColor={1,1,1}; const double high=std::atof(argv[7])*rad, side=std::atof(argv[8])*rad; { const Vec u=kind>=0 ? up : U, e=gp::normalize(gp::cross({0,1,0},u)), n=gp::cross(u,e); f.sun=f.toSceneAxis(u*std::sin(high)+(e*std::sin(side)+n*std::cos(side))*std::cos(high)); }
    struct Knot { float at[3], n[3], c[3]; }; constexpr int A=1536; const int K=int(env("RINGS",700)); std::vector<Knot> knots(std::size_t(A*K)); std::vector<Vec> at(knots.size()); std::vector<double> reach(K); for (int k=0;k<K;++k) reach[std::size_t(k)]=k ? env("FINE",3)*(std::pow(1.0145,k)-1)+.05*k : 0;
    const auto shades=[&](const gp::Surface* surface, int from, int to) {      // colours of the ground, from tiles as fine as the ring asks
        std::vector<std::pair<gp::Tile,std::vector<gp::Cover>>> kept; constexpr int n=48; for (int k=0;k<K;++k) for (int a=from;a<to;++a) { const Vec d=gp::normalize(at[std::size_t(k*A+a)]+f.eye); double x, y; gp::Tile t; t.face=gp::faceOf(d,x,y); t.level=std::clamp(int(std::floor(std::log2(R*gp::kPi/2/(n*std::max(.2,reach[std::size_t(k)]*.03))))),4,24); const double q=std::ldexp(1.,t.level-1), X=(x+1)*q, Y=(y+1)*q; t.x=std::int32_t(X); t.y=std::int32_t(Y);
            std::size_t one=kept.size(); for (std::size_t i=kept.size();i-->0;) if (kept[i].first==t) { one=i; break; } if (one==kept.size()) { std::vector<double> h(std::size_t((n+3)*(n+3))); std::vector<gp::Cover> c(h.size()); surface->fill(t,n,h.data(),c.data()); kept.push_back({t,std::move(c)}); }
            const auto& c=kept[one].second; const double u=(X-t.x)*n, v=(Y-t.y)*n; const int i=std::min(int(u),n-1), j=std::min(int(v),n-1); for (int m=0;m<3;++m) { const auto g=[&](int dx, int dy) { const double w=c[std::size_t((j+1+dy)*(n+3)+i+1+dx)].color[m]/255.; return w*w; }; const double fu=u-i, fv=v-j; knots[std::size_t(k*A+a)].c[m]=float((g(0,0)*(1-fu)+g(1,0)*fu)*(1-fv)+(g(0,1)*(1-fu)+g(1,1)*fu)*fv); } } };
    { std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&,h] { for (int k=h;k<K;k+=4) for (int a=0;a<A;a+=8) { std::array<Vec,8> d; std::array<double,8> q; for (int i=0;i<8;++i) { const double t=2*gp::kPi*(a+i)/A, r=reach[std::size_t(k)]; d[std::size_t(i)]=gp::normalize(up*R+east*(r*std::cos(t))+north*(r*std::sin(t))); } own[std::size_t(h)]->heights(d,std::max(.1,reach[std::size_t(k)]*.008),q); for (int i=0;i<8;++i) at[std::size_t(k*A+a+i)]=d[std::size_t(i)]*(R+q[std::size_t(i)])-f.eye; } }); for (auto& t:hands) t.join(); }
    { std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back(shades,own[std::size_t(h)].get(),A*h/4,A*(h+1)/4); for (auto& t:hands) t.join(); }
    for (int k=0;k<K;++k) for (int a=0;a<A;++a) { const auto q=[&](int i, int j) { return at[std::size_t(std::clamp(i,0,K-1)*A+(j+A)%A)]; }; Vec n=k ? gp::normalize(gp::cross(q(k+1,a)-q(k-1,a),q(k,a+1)-q(k,a-1))) : up; if (gp::dot(n,up)<0) n=n*-1.; const auto s=f.toSceneAxis(q(k,a)), m=f.toSceneAxis(n); auto& o=knots[std::size_t(k*A+a)]; o.at[0]=s.x; o.at[1]=s.y; o.at[2]=s.z; o.n[0]=m.x; o.n[1]=m.y; o.n[2]=m.z; }
    std::vector<std::uint32_t> index; for (int k=0;k+1<K;++k) for (int a=0;a<A;++a) { const auto v=[&](int i, int j) { return std::uint32_t(i*A+j%A); }; for (auto i:{v(k,a),v(k,a+1),v(k+1,a+1),v(k,a),v(k+1,a+1),v(k+1,a)}) index.push_back(i); }


    dev->beginFrame(W,H); gw::CloudAir air; gw::AirModel am; am.rayleighPermille=numbers.number("air.rayleighPermille",930); am.rayleighHeightM=numbers.number("air.rayleighHeightM",9000); am.miePermille=numbers.number("air.miePermille",2500); am.mieHeightM=numbers.number("air.mieHeightM",1500); am.ozone=true;
    const auto lens=gw::Lens::of(f); air.init(*dev); air.set(am,R); air.prepare(*dev,f,lens); sheets=gw::Air{}; sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(gp::length(f.eye)-R)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }

    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view(); const double wide=env("WIDE",follow ? 80 : 420); const Vec middle=follow || T>20 ? aim : zero+U*60.;
    { const float s=float(wide/f.unit), away=float(4000/f.unit); const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,0,1}); const auto m=f.toSceneAxis(middle-f.eye); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),away*2,false)*v; const float cx=(p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z)/float(f.unit), cy=(p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z)/float(f.unit); p.m[12]-=cx; p.m[13]-=cy; f.sunClip=p; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const int S=4096; const auto shade=depth(S,S);
    // The engine's block of a frame, as far as sunShade() and the layers read it.
    std::array<float,116> frame{}; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(2*wide/S*1.5/f.unit);
    sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };

    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow; };\n"+kGroundFs, vs=shared+kGroundVs;
    const auto pipe=[&](const std::string& fragment, int colors, bool only) { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=4; d.uniformSlots=3; d.label="dunes"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=3; p.attrs[2]={2,gfx::VertexFormat::Float3,24}; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.depthOnly=only; if (only) { p.depthBiasConstant=2; p.depthBiasSlope=2.5f; } if (colors==2) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (!p.shader.valid()) std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return dev->createPipeline(p); };
    const auto drawn=pipe(lit,1,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,0,0}}; dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }


    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shotAt=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H), z0=depth(W/2,H/2); f.width=W; f.height=H; f.groundDepth=z0; f.groundWidth=W/2; f.groundHeight=H/2; f.dt=.05f; f.column.half=1e300; f.column.texel=2*wide/S;
    { const auto only=pipe("void main(){}\n",1,true); gfx::PassDesc p; p.depthTarget=z0; dev->beginPass(p); dunes(only,clip,false); dev->endPass(); }
    layer.prepare(*dev,f); layer.prepare(*dev,f); { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); layer.shadow(*dev,f); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); layer.opaque(*dev,f); layer.blend(*dev,f); dev->endPass();
    p={}; p.colorTarget=shotAt; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    const std::string out=std::string(argv[2])+"-"+argv[shot]+".jpg"; dev->captureTexture(shotAt,[&](int w,int h,std::vector<std::uint8_t> q) { if (w>0) stbi_write_jpg(out.c_str(),w,h,4,q.data(),93); }); dev->endFrame();
    std::printf("%s: %.1f km up, %.0f m/s; %.2f million triangles %s\n",out.c_str(),p0.now.high/1000,p0.now.speed,layer.triangles()/1e6,std::string(dev->lastError()).c_str()); }
    return 0;
}
