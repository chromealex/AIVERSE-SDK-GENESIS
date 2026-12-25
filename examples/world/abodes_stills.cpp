// Stills of the settlements of thinking peoples (Abodes.h, docs/folk-houses.md) on the real land of a planet, on a headless GLES 3 context: the ground is a plain mesh
// of the heights in its own colours, lit in the air of the planet, with one map for the sun's shadow. Not the shaders of the ground of the viewer, no grass and no trees.
//   genesis_abodes_stills examples/world/worlds.json PLANET-ID OUT.jpg ERA MATERIAL PEOPLE X Y Z TO_X TO_Y TO_Z [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]
// PLANET-ID is the key of worlds.json, kepler-62-e. ERA 0..8, MATERIAL 0..5 of AbodePlan.h; metres from the middle of the town, x east, y north, z over the ground right there. In the environment: SEED of the people,
// BEINGS=FILE#PLANET#NUMBER the first of four kinds of its people (hide_stills.py tells the form) and AT="kind,x,y,turn,deed,phase;..." where they are, in a hive (WAY=7, WHOLE=km) on its floor,
// TALL metres, LAT and LON (else a level dry place is looked for, SITE: which), MANY people in the town, FOV, WIDE metres of shadow, GAIN, FINE metres of the mesh, NONE=1.
#include "AbodeSample.h"
#include "AbodeNation.h"
#include "Abodes.h"
#include "Herd.h"
#include "NationLand.h"
#include "../planet/Imagine.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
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
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec3 a_c; out vec3 vC; layout(std140) uniform U0 { mat4 gClip; vec4 gHow, gX, gWay; }; out vec3 vP; out vec3 vN;
void main(){ vP=a_at; vN=a_n; vC=a_c; vec3 s=a_at/gHow.x; gl_Position=gHow.y>.5?gClip*vec4(s,1.):gClip*vec4(place(s),1.); }
)";
static const char* kGroundFs=R"(
in vec3 vP; in vec3 vN; in vec3 vC; layout(location=0) out vec4 o;
void main(){ vec3 up=normalize(vP+aEye.xyz), N=normalize(vN), L, T, c=vC; float open=1.; if(gWay.x>.5){ vec3 X=gX.xyz, Y=cross(up,X); Stuff g=mtGround(vec3(dot(vP,X)+gX.w,dot(vP,Y)+gWay.w,dot(vP,up)+gHow.w),vec3(dot(N,X),dot(N,Y),dot(N,up)),mix(vC,vec3(.10,.07,.045),gWay.y*.7),vec3(.05,.08,.02),gWay.y,gWay.z,0.); c=g.tint; open=g.open; N=normalize(X*g.n.x+Y*g.n.y+up*g.n.z); }
  float mu=dot(up,aTo.xyz); L=c*(airSun(length(vP+aEye.xyz),mu)*smoothstep(-.02,.03,mu)*max(dot(N,aTo.xyz),0.)*sunShade(vP/gHow.x,normalize(vN))+airSky(mu)*(.5+.5*dot(N,up))*open)*.31831; vec3 H; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(vec3(s,-1.)), L, T; d=normalize(uX.xyz*s.x+uY.xyz*s.y+uZ.xyz); airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; c=mix(c,c*c*(3.-2.*c),.10); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<13) { std::fprintf(stderr,"genesis_abodes_stills worlds.json PLANET OUT.jpg ERA MATERIAL PEOPLE X Y Z TO_X TO_Y TO_Z [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; }; namespace ab=gw::abode;
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto named=told.find("\""+std::string(argv[2])+"\""); if (named==std::string::npos) { std::fprintf(stderr,"no such planet\n"); return 2; } std::size_t from=told.find('{',named), to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } const std::string body=told.substr(from,to-from+1);
    const auto o=gp::imagine(body,1024); const auto make=[&] { return gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); }; const auto surface=make(); std::vector<std::unique_ptr<gp::Surface>> own; for (int i=0;i<4;++i) own.push_back(make());      // one a thread: it keeps what it has worked out
    if (!surface) { std::fprintf(stderr,"this planet has no surface to stand on\n"); return 1; }
    const double R=surface->radius(), rad=gp::kPi/180; const gp::Json numbers(o.globe); if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }

    // A place: dry, level over two hundred metres, not under snow for ever.
    // YEAR: the people of the planet itself (src/Nation.h) in that year, their largest town or WHICH one down the list.
    ab::nation::History history; ab::nation::Land soil; ab::Town real; bool lived=std::getenv("YEAR"); const double year=env("YEAR",0); gw::made::B::Input input; const std::size_t which=std::size_t(env("WHICH",0)); int most=-1;
    if (lived) { if (!gw::made::read(numbers,input)) { std::fprintf(stderr,"nobody can live there\n"); return 1; } aiverse::genesis::kindred::Traits who=aiverse::genesis::kindred::look(input.planet,input.seed,input.starK,numbers.number("make.ageGyr",5)); if (!who.present) { std::fprintf(stderr,"no people there; one of ours is put there\n"); who.present=who.fire=who.settled=true; who.seed=input.seed; }
        soil=gw::nationLand(*surface,input,numbers.number("make.ageGyr",5),numbers.word("plants.ground.habit")=="mat" ? numbers.number("plants.ground.cover",0) : 0,int(env("MOONS",1))); const bool fire=who.fire; if (std::getenv("SETTLED")) who.fire=who.settled=true; history=ab::nation::history(soil,who); history.folk.fire=fire; auto n=ab::nation::at(history,year); std::stable_sort(n.towns.begin(),n.towns.end(),[](const auto& a, const auto& b) { return a.population>b.population; }); std::printf("eras"); for (double y:history.since) std::printf(" %.0f",y); std::printf("; %zu towns, %.0f people\n",n.towns.size(),n.population); if (which>=n.towns.size()) return 1; most=std::getenv("LIFE") ? int(env("LIFE",0)) : int(n.towns[which].id)-1; const auto t0=std::chrono::steady_clock::now(); if (!ab::town(history,soil,std::size_t(most),year,real)) return 1; std::printf("town %d of %.0f people, era %d, material %d, %zu plots, %zu ways, %zu districts, radius %.0f, %.0f ms\n",most,real.population,int(real.era),int(real.material),real.plots.size(),real.ways.size(),real.districts.size(),real.radius,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()); }
    double lat=env("LAT",1e9), lon=env("LON",0); if (lived) { lat=std::asin(real.up.y)/rad; lon=0; } if (lat>1e8) { int want=int(env("SITE",0)); for (int i=0;i<60000;++i) { const double a=std::asin(1.5*ab::chance(11,unsigned(i*2))-.75)/rad, b=360*ab::chance(11,unsigned(i*2+1)); const auto s=gp::Sites::frame(a,b); const double h=surface->height(s.up,30); if (h<surface->sea()+3 || h>surface->sea()+1500 || surface->warmth(s.up)<env("WARM",-60)) continue; double lo=h, hi=h; for (int k=0;k<16 && hi-lo<env("LEVEL",16);++k) { const double t=k*gp::kPi/8, r=k%2 ? 90 : 190, g=surface->height(gp::normalize(s.up*R+s.east*(r*std::cos(t))+s.north*(r*std::sin(t))),10); lo=std::min(lo,g); hi=std::max(hi,g); } if (hi-lo<env("LEVEL",16) && lo>surface->sea()+2 && want--==0) { lat=a; lon=b; break; } } }
    if (lat>1e8) { std::fprintf(stderr,"no place for a town\n"); return 1; } auto site=gp::Sites::frame(lat,lon); if (lived) { site.up=real.up; site.east=gp::normalize(gp::cross({0,1,0},site.up)); site.north=gp::cross(site.up,site.east); } const Vec X=site.east, Y=site.north; const double level=surface->height(site.up,1);
    ab::Land land; land.gravity=numbers.number("gravityG",1); land.warm=numbers.number("surfaceC",15)+8; land.cold=env("COLD",numbers.number("surfaceC",15)-10); land.warm=env("HOT",land.warm); land.rain=env("RAIN",numbers.number("rainMm",800)); for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); land.soil[std::size_t(i)]=numbers.number("ground.soil"+n,land.soil[std::size_t(i)]); land.rock[std::size_t(i)]=numbers.number("ground.rock"+n,land.rock[std::size_t(i)]); land.leaf[std::size_t(i)]=numbers.number("plants.ground.leafColor"+n,land.leaf[std::size_t(i)]); }
    land.wood=env("WOOD",.6); land.clay=env("CLAY",.5); land.stone=env("STONE",.5); ab::Folk folk; folk.seed=unsigned(env("SEED",1)); folk.tall=env("TALL",1.7); folk.fire=!std::getenv("NOFIRE"); folk.way=int(env("WAY",-1)); auto town=ab::sample(land,folk,ab::Material(int(arg(5,1))),ab::Era(int(arg(4,1))),arg(6,120),unsigned(env("TOWN",1)),[&](double x, double y) { return surface->height(gp::normalize(site.up*R+X*x+Y*y),3)>surface->sea()+1.2; }); if (const int many=int(env("CITY",0))) { town=ab::Town{}; town.id=7; town.seed=unsigned(env("TOWN",1)); town.era=ab::Era(int(arg(4,1))); town.since=ab::ages(town.era); town.power=1; town.radius=230+68*std::sqrt(double(many)); const auto dry=[&](double x, double y, double) { return surface->height(gp::normalize(site.up*R+X*x+Y*y),20)>surface->sea()+1; }; for (std::uint32_t i=1;i<=unsigned(many);++i) { const auto c=ab::net(i); if (!dry(c[0],c[1],0)) continue; ab::District d; d.id=d.number=i; d.x=c[0]; d.y=c[1]; d.population=2000; d.density=std::clamp(1.1-.4*double(i)/many,.1,1.); const double q=ab::chance(town.seed,i); d.use=q<.68 ? ab::District::Use::Homes : q<.85 ? ab::District::Use::Craft : ab::District::Use::Middle; town.districts.push_back(d); } for (const auto& d:town.districts) ab::fill(town,d,0,folk.tall/1.7,std::clamp(std::pow(land.gravity,-.8),.5,3.2),dry,town.plots); ab::streets(town,0,town.ways); }
    if (const double k=env("WHOLE",0)) { town=ab::Town{}; town.id=9; town.seed=unsigned(env("TOWN",1)); town.era=ab::Era::Ships; town.material=ab::Material::Metal; town.since=ab::ages(town.era); town.power=1; town.whole=k*1000; town.radius=600; }
    town.up=site.up; if (lived) { folk=ab::folk(history); town=real; const auto& q=history.sites[std::size_t(history.lives[std::size_t(most)].site)].stock; land.wood=q.wood; land.clay=q.clay; land.stone=q.stone; }
    std::printf("%s %.2f g, %.0f C, %.0f mm; %.3f %.3f, %.0f m over the sea, %zu plots, radius %.0f m\n",argv[2],land.gravity,land.warm-8,land.rain,lat,lon,level-surface->sea(),town.plots.size(),town.radius);

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.body=3; f.width=int(arg(15,1280)); f.height=int(arg(16,720)); const int fine=phone || std::getenv("ROUGH") ? 1 : 2, W=f.width*fine, H=f.height*fine;
    const auto over=[&](double x, double y) { return gp::normalize(site.up*R+X*x+Y*y); }; const bool hive=env("WHOLE",0)>0 && env("WAY",-1)==7;
    const auto stand=[&](double x, double y) { if (hive && std::hypot(x/ab::kHallX/1.32,y/ab::kHallY/1.4)<1) { double h=-1e9; for (int k=0;k<19;++k) { const double a=k*2.39996, r=700*std::sqrt(k/18.); h=std::max(h,surface->height(over(r*std::cos(a),r*std::sin(a)),1)); } return h+1.4; } if (!hive) return std::max(surface->height(over(x,y),1),surface->sea()); const double row=std::round(y/ab::kHiveCell/.8660254), cx=(std::round(x/ab::kHiveCell-row*.5)+row*.5)*ab::kHiveCell, cy=row*ab::kHiveCell*.8660254; double h=-1e9; for (int k=0;k<19;++k) { const double a=k*2.39996, r=230*std::sqrt(k/18.); h=std::max(h,surface->height(over(cx+r*std::cos(a),cy+r*std::sin(a)),1)); } return h+.5+(row==0 ? ab::hiveGround(x-cx,y-cy) : .9); };      // on the floor of a hive, as Abodes::settle() lays it
    const auto spot=[&](int i) { return over(arg(i,0),arg(i+1,0))*(R+stand(arg(i,0),arg(i+1,0))+arg(i+2,0)); }; const Vec aim=spot(10); f.eye=spot(7);
    const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), look=gp::normalize(aim-f.eye); const double floor=surface->height(up,.5);
    f.altitude=std::max(gp::length(f.eye)-R-floor,1.7); f.radius=R; f.pixels=1e6; f.unit=std::max(1.,f.altitude/50); f.seconds=env("SECONDS",3); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const double pitch=std::asin(gp::dot(look,up)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=float(env("FOV",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double high=arg(13,35)*rad, side=arg(14,230)*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(side)+north*std::cos(side))*std::cos(high));

    // Ground: rings round the eye, wider and wider.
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
    const auto lens=gw::Lens::of(f); air.init(*dev); air.set(am,R); air.prepare(*dev,f,lens); gw::Air sheets; sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(gp::length(f.eye)-R)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }
    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    { const float s=float(env("WIDE",60)/f.unit), away=float(4000/f.unit); const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,0,1}); const auto m=f.toSceneAxis((aim-f.eye)*env("CENTRE",1)); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),away*2,false)*v; const float cx=(p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z)/float(f.unit), cy=(p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z)/float(f.unit); p.m[12]-=cx; p.m[13]-=cy; f.sunClip=p; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const int S=phone ? 2048 : 4096; const auto shade=depth(S,S);
    // The engine's block of a frame, as far as sunShade() and the layers read it.
    std::array<float,116> frame{}; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(2*env("WIDE",60)/S*1.5/f.unit);
    const auto sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };

    gw::Abodes layer(sun,[&](int) { return &sheets; },[&](int, Vec d) { return surface->height(d,1); },phone); layer.awake=env("AWAKE",.6); layer.set(3,R,land,folk,{town},year); if (!layer.init(*dev)) { std::fprintf(stderr,"%s\n%s\n",layer.error().c_str(),std::string(dev->lastError()).c_str()); return 1; } if (const char* dir=std::getenv("MATTER")) for (const auto& n:gw::Abodes::sheets()) { const auto read=[&](const char* k) { std::ifstream in(std::string(dir)+"/"+n+k,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; }; const auto a=read("_form.raw"), b=read("_look.raw"); if (a.size()==2097152 && b.size()==a.size()) layer.sheet(*dev,n,reinterpret_cast<const std::uint8_t*>(a.data()),reinterpret_cast<const std::uint8_t*>(b.data())); else std::fprintf(stderr,"no picture of %s\n",n.c_str()); }
    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+gw::Matter::glsl(8)+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow, gX, gWay; };\n"+kGroundFs, vs=shared+kGroundVs;
    const auto pipe=[&](const std::string& fragment, int colors, bool only) { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=10; d.uniformSlots=3; d.label="dunes"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=3; p.attrs[2]={2,gfx::VertexFormat::Float3,24}; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.depthOnly=only; if (only) { p.depthBiasConstant=2; p.depthBiasSlope=2.5f; } if (colors==2) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (!p.shader.valid()) std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return dev->createPipeline(p); };
    const auto drawn=pipe(lit,1,false), sheeted=pipe("in vec3 vP; in vec3 vN; in vec3 vC; layout(location=0) out vec4 o; void main(){ o=vec4(vC,9.); }\n",1,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4], x[4], way[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,0,float(gp::dot(f.eye,site.up)-R)},{},{std::getenv("MATTER") ? 1.f : 0.f,float(env("FOREST",0)),float(env("MOSS",0)),float(gp::dot(f.eye,gp::cross(up,X)))}}; { const auto e=f.toSceneAxis(X); u.x[0]=e.x; u.x[1]=e.y; u.x[2]=e.z; u.x[3]=float(gp::dot(f.eye,X)); } dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); layer.matter().bind(*dev,8); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }

    gw::Herd herd({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& g, int n) { sheets.bind(g,n); },phone},sun,gw::kShadowGlsl,[&](int, Vec d, double& h) { h=stand(gp::dot(d,X)*R,gp::dot(d,Y)*R); return true; }); std::vector<gw::Beast> beings;
    if (const char* who=std::getenv("BEINGS")) { const std::string body=who; const auto cut=body.find('#'), next=body.rfind('#'); std::ifstream in(body.substr(0,cut),std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}, planet=body.substr(cut+1,next-cut-1); const int first=std::atoi(body.c_str()+next+1); if (!herd.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
        gw::made::List made; for (std::size_t from=0;(from=all.find("\"numbers\"",from))!=std::string::npos;++from) { const auto a=all.find('{',from); auto to=a; for (int d=0;to<all.size();++to) { d+=(all[to]=='{')-(all[to]=='}'); if (!d) break; } const std::string own=all.substr(a,to-a+1); const gp::Json j(own); if (j.word("name")!=planet) continue; if (gw::made::read(j,made.in)) made.kinds=gw::made::kinds(made.in); break; }
        std::map<int,int> known; std::stringstream list(std::getenv("AT") ? std::getenv("AT") : ""); for (std::string one;std::getline(list,one,';');) { int k=0, deed=0; double x=0, y=0, turn=0, phase=0; if (std::sscanf(one.c_str(),"%d,%lf,%lf,%lf,%d,%lf",&k,&x,&y,&turn,&deed,&phase)<4 || first+k>=int(made.kinds.size())) continue;
            if (!known.count(k)) { const auto w=gw::made::whole(made,first+k,1024); const int id=herd.kind(*dev,"being"+std::to_string(k),w.glb,1.2); if (id<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; } known[k]=id; int i=0; for (const auto* q:{&w.skin.colour,&w.skin.normal,&w.skin.orm}) herd.picture(*dev,id,i++,w.skin.size,w.skin.size,q->data()); }
            gw::Beast b; b.id=std::uint32_t(beings.size()+1); b.kind=known[k]; b.dir=over(x,y); b.heading=turn*rad; b.act=b.was=gw::Deed(deed); b.phase=phase; b.lift=env("LIFT",0); beings.push_back(b); } }
    const auto sheet=gw::target(*dev,W/2,H/2,gfx::PixelFormat::RGBA16F,false,"sheet"); const auto bare=depth(W/2,H/2); f.groundDepth=bare; f.groundSheet=sheet; f.groundWidth=W/2; f.groundHeight=H/2;
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); const int w0=f.width, h0=f.height; f.width=W; f.height=H; const bool none=std::getenv("NONE");
    f.column.half=1e300; f.column.texel=2*env("WIDE",60)/S; if (!none) for (int i=0;i<60;++i) layer.prepare(*dev,f); f.dt=.05; if (!none) for (double t=0;t<env("SECONDS",0);t+=f.dt) layer.prepare(*dev,f);
    sheets.block.cave={float(layer.cave(f.eye)),float(1/env("HAZE",260)),0,0};
    if (!beings.empty()) { herd.settling(true); for (int i=0;i<3000 && (herd.busy() || i<30);++i) { herd.show(3,beings); herd.tend(*dev,.05); herd.prepare(*dev,f); } }
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); if (!none) layer.shadow(*dev,f); if (!beings.empty()) herd.shadow(*dev,f); dev->endPass(); }
    { gfx::PassDesc p; p.colorTarget=sheet; p.depthTarget=bare; dev->beginPass(p); dunes(sheeted,clip,false); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); if (!none) { layer.opaque(*dev,f); layer.blend(*dev,f); } if (!beings.empty()) herd.opaque(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[3],w,h,4,q.data(),93); }); dev->endFrame();
    std::printf("%s %dx%d, eye %.1f m up%s%s; %.1f MB of forms, %.2f million triangles, %zu calls\n",argv[3],w0,h0,f.altitude,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str(),layer.bytes()/1e6,layer.triangles()/1e6,layer.calls()); return saved ? 0 : 1;
}
