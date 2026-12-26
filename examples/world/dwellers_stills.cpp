// Stills of the daily life of a settlement (Dwellers.h) among its houses (Abodes.h) on the real land of a planet, on a headless GLES 3 context. The ground is a plain
// mesh of the heights in its own colours: no grass, no trees, not the shaders of the viewer.
//   genesis_dwellers_stills systems.json PLANET BODIES OUT YEAR HOUR X Z UP TO_X TO_Z TO_UP [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]
// PLANET: a name in systems.json. BODIES: FOLDER with man, woman, elder, child and tame, each NAME.glb, NAME.0, .1, .2 (tools/world/hide_stills.py tells the form). OUT.000.jpg
// and so on. YEAR: of the people's history, negative is the past; HOUR 0..24. Metres of the town, x east, z north. In the environment: TOWN which of its towns, COUNT and EVERY pictures and seconds between
// them, NONE no houses, ALONE=x,z,turn,x,z,turn only one cabin there and one of the people beside it, LIVED seconds before the first, RAIN, PREY=x,z a beast of prey, SPEECH and FIGURE numbers of Customs.h, CRAFT and CARRY of nation::Ways instead of the people's own, WIND m/s, COLD degrees, GAIN, FOV, WIDE metres of shadow,
// TOOLS the town as the worker of the page hands it over, with its pits and the machines at work (docs/labour.md); 2: no picture, only where they are.
#include "Bustle.h"
#include "Dwellers.h"
#include "Herd.h"
#include "LabourHands.h"
#include "NationLand.h"
#include "Toil.h"
#include "Tooling.h"
#include "TownshipOf.h"
#include "Abodes.h"
#include "../planet/Imagine.h"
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
    if (argc<13) { std::fprintf(stderr,"genesis_dwellers_stills systems.json PLANET BODIES OUT YEAR HOUR X Z UP TO_X TO_Z TO_UP [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; }; namespace ab=gw::abode;
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    std::string body; for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const auto one=object(told.find('{',at)); if (gp::Json(one).word("name")==argv[2]) { body=one; break; } } if (body.empty()) { std::fprintf(stderr,"no such planet\n"); return 2; }
    const auto o=gp::imagine(body,1024); const auto make=[&] { return gp::Delve::bare(gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}})); }; const auto surface=make(); std::vector<std::unique_ptr<gp::Surface>> own; for (int i=0;i<4;++i) own.push_back(make());      // one a thread: it keeps what it has worked out
    if (!surface) { std::fprintf(stderr,"this planet has no surface to stand on\n"); return 1; }
    const double R=surface->radius(), rad=gp::kPi/180; const gp::Json numbers(o.globe); if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }

    // Its people, their history and one of their towns.
    gw::made::B::Input in_; if (!gw::made::read(numbers,in_)) { std::fprintf(stderr,"no animals there\n"); return 1; } namespace kd=aiverse::genesis::kindred; namespace na=aiverse::genesis::nation;
    const double age=numbers.number("make.ageGyr",4.6), year=arg(5,-5520), hour=arg(6,10); in_.ageGyr=age; auto kin=gw::whoLives(in_); if (!kin.traits.present || !kin.ashore()) { kin={}; kin.traits=kd::look(in_.planet,in_.seed,in_.starK,age,in_.folk || in_.small || !in_.cast.empty(),in_.hive,true); } const auto folk=kin.traits; if (!folk.present) { std::fprintf(stderr,"nobody like that lives there\n"); return 1; }
    const auto theirs=gw::peopled(*surface,o.globe,1,true); const auto& landOf=theirs.land; const auto& told_=theirs.history; if (!told_.any) { std::fprintf(stderr,"nobody has a history there\n"); return 1; }      // the same history the page tells
    na::Town plan; if (!na::plan(told_,landOf,std::size_t(env("TOWN",0)),year,plan)) { std::fprintf(stderr,"nobody lives there in that year\n"); return 1; } const auto era=told_.era(year);
    gw::Township whole; if (std::getenv("TOOLS")) { const gw::Townships all(*surface,body); if (!all.of(int(env("TOWN",0)),year,whole)) { std::fprintf(stderr,"no town\n"); return 1; } plan=whole.plan; for (auto* s:{surface.get(),own[0].get(),own[1].get(),own[2].get(),own[3].get()}) if (auto* d=gp::Delve::of(s)) d->dig(whole.works); static constexpr const char* does[]{"till","reap","husk","dig","mine","crush","shape","press","lift"};
        for (const auto& p:whole.tools.posts) std::printf("%s at %.1f %.1f, looks %.0f, from %.1f to %.1f, %.1f to each side, %d with it\n",does[p.job],p.x,p.z,p.turn/rad,p.back,p.front,p.side,p.hands); if (env("TOOLS",0)>1) return 0; }
    gp::Sites::Frame site; site.up=gw::vec(plan.dir); site.east=gw::vec(na::east(plan.dir)); site.north=gp::cross(site.up,site.east); const Vec X=site.east, Y=site.north; const double level=surface->height(site.up,1);
    ab::Land land; land.gravity=numbers.number("gravityG",1); land.warm=numbers.number("surfaceC",15)+8; land.cold=numbers.number("surfaceC",15)-10; land.rain=numbers.number("rainMm",800); for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); land.soil[std::size_t(i)]=numbers.number("ground.soil"+n,land.soil[std::size_t(i)]); land.rock[std::size_t(i)]=numbers.number("ground.rock"+n,land.rock[std::size_t(i)]); land.leaf[std::size_t(i)]=numbers.number("plants.ground.leafColor"+n,land.leaf[std::size_t(i)]); }
    land.wood=plan.stock.wood; land.clay=plan.stock.clay; land.stone=plan.stock.stone; ab::Folk build; build.seed=unsigned(folk.seed); build.tall=folk.heightM; ab::Town town; town.id=plan.id; town.up=site.up; town.radius=plan.radius+45; town.population=plan.population; town.material=ab::Material(std::min(int(plan.material),5)); town.era=ab::Era(int(era)); town.seed=unsigned(plan.id);
    for (const auto& p:plan.plots) { ab::Plot q; q.id=p.id; q.kind=ab::Kind(int(p.kind)); q.x=p.x; q.y=p.z; q.heading=gp::kPi/2-p.heading; q.width=p.width; q.depth=p.depth; q.storeys=p.storeys; q.built=p.built; q.gone=p.gone; q.progress=p.progress; q.wealth=p.wealth; q.seed=p.seed; if (p.kind==na::Kind::Field) q.width=q.depth=p.width*.72; town.plots.push_back(q); }
    for (const auto& p:plan.roads) { ab::Way w; w.width=p.width; w.grade=p.grade; w.built=p.built; w.gone=p.gone; for (const auto& a:p.way) w.line.push_back({a.x,a.z}); town.ways.push_back(w); }
    if (std::getenv("TOOLS")) { town=whole.homes; land=whole.land; build=whole.build; }
    std::printf("%s %s: %d people, %.2f m tall, day %.0f h, %zu plots, radius %.0f m, %.1f m over the sea\n",argv[2],na::kEraNames[std::size_t(era)],plan.population,folk.heightM,double(in_.planet.dayHours),plan.plots.size(),plan.radius,level-surface->sea());

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.body=3; f.width=int(arg(15,1280)); f.height=int(arg(16,720)); const Vec zero; const int fine=phone || std::getenv("ROUGH") ? 1 : 2, W=f.width*fine, H=f.height*fine;
    const auto spot=[&](int i) { const Vec d=gp::normalize(site.up*R+X*arg(i,0)+Y*arg(i+1,0)); return d*(R+std::max(surface->height(d,1),surface->sea())+arg(i+2,0)); }; Vec aim=spot(10); f.eye=spot(7); (void)zero;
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

    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow; };\n"+kGroundFs, vs=shared+kGroundVs;
    const auto pipe=[&](const std::string& fragment, int colors, bool only) { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=4; d.uniformSlots=3; d.label="dunes"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=3; p.attrs[2]={2,gfx::VertexFormat::Float3,24}; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.depthOnly=only; if (only) { p.depthBiasConstant=2; p.depthBiasSlope=2.5f; } if (colors==2) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (!p.shader.valid()) std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return dev->createPipeline(p); };
    const auto drawn=pipe(lit,1,false), sheeted=pipe("in vec3 vP; in vec3 vN; in vec3 vC; layout(location=0) out vec4 o; void main(){ o=vec4(vC,9.); }\n",1,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,0,0}}; dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }

    const auto slurp=[](const std::string& p) { std::ifstream in(p,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    gw::Herd herd({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& g, int n) { sheets.bind(g,n); },phone},sun,gw::kShadowGlsl,[&](int, Vec d, double& h) { h=surface->height(d,.5); return true; }); if (!herd.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
    std::array<int,5> kinds{-1,-1,-1,-1,-1}; { static constexpr const char* names[]{"man","woman","elder","child","tame"}; for (int k=0;k<5;++k) { const std::string at=std::string(argv[3])+"/"+names[k]; const auto glb=slurp(at+".glb"); if (glb.empty()) continue; const int n=herd.kind(*dev,names[k],glb,k<4 ? folk.walkMps : .7); if (n<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; } kinds[std::size_t(k)]=n; for (int i=0;i<3;++i) { const auto q=slurp(at+"."+std::to_string(i)); if (q.size()<9) continue; std::uint32_t s[2]; std::memcpy(s,q.data(),8); herd.picture(*dev,n,i,int(s[0]),int(s[1]),reinterpret_cast<const std::uint8_t*>(q.data()+8)); } } }
    auto ways=told_.ways; if (std::getenv("CRAFT")) ways.craft=na::Craft(int(env("CRAFT",0))); if (std::getenv("CARRY")) ways.carry=na::Carry(int(env("CARRY",0))); if (std::getenv("GLOW")) ways.glow=na::Glow(int(env("GLOW",0)));
    const bool made=!std::getenv("CARRY"); aiverse::genesis::carriage::Carrier by; const auto cart=made ? gw::cartOf(told_,year,plan,&by,aiverse::genesis::errand::Errand(int(env("ERRAND",0)))) : gw::cart::Cart{}; if (cart.known && cart.on!=gw::cart::On::Backs) ways.carry=cart.carry; if (cart.known) std::printf("carries %.0f kg in %.2f x %.2f m, %.1f m/s, wheels %d of %.2f m, with it %d and %d beasts, on the way at once %.1f\n",cart.on==gw::cart::On::Backs ? 0 : cart.loadKg,cart.longM,cart.wideM,cart.mps,cart.wheels,cart.wheelM,cart.crew,cart.beasts,cart.many);
    if (cart.known) { const auto& u=cart.under; std::printf("it %s; it stands on %s: %d of %.2f m, %.2f m broad, press %.0f kPa; %d rounds of %.2f m\n",aiverse::genesis::carriage::told(by,true).c_str(),u.known ? aiverse::genesis::under::kGearSaid[std::size_t(u.gear)].ru : "-",u.count,u.radiusM,u.wideM,u.pressPa/1000,cart.blades,cart.bladeM); }
    if (const auto& b=cart.cabin;b.known) { const auto of=[](int k) { namespace go=aiverse::genesis::goods; return k<0 ? "" : k<go::kRaw ? go::kLies[std::size_t(k)].name.ru : aiverse::genesis::phenomena::kBody[std::size_t(k-go::kRaw)].name.ru; }; std::printf("cabin of %s, frame %s, thread %s: %.0f kg in %.2f x %.2f x %.2f m, bend %.1f, nose %.1f, skin %.1f mm, %d ribs of %.0f mm, thread %.0f mm, mast %.0f mm, every %.0f m, weighs %.0f kg\n",of(b.hull),of(b.frame),of(cart.way),cart.loadKg,b.longM,b.wideM,b.highM,b.bend,b.nose,b.skinM*1e3,b.ribs,b.ribM*1e3,b.ropeM*2e3,b.mastM*2e3,b.gapM,b.kg); }
    gw::Dwellers life; gw::Haul haul; auto customs=gw::Customs::of(folk,ways,double(in_.planet.dayHours),numbers.yes("locked")); if (std::getenv("SPEECH")) customs.speech=gw::Speech(int(env("SPEECH",0))); if (std::getenv("FIGURE")) customs.figure=gw::Figure(int(env("FIGURE",0))); std::printf("%d sleeps a day, one in %d a night, speech %s, they meet in %s\n",customs.rounds,customs.share,gw::Customs::name(customs.speech),gw::Customs::name(customs.figure)); life.dig(whole.pit()); life.set(plan,era,folk,customs,year); gw::Dwellers::Sky weather; weather.star=arg(14,230)*rad; weather.hour=hour; weather.warm=env("COLD",15); weather.rain=env("RAIN",0); weather.dark=std::clamp(.5-arg(13,35)/12,0.,1.); const Vec eyeUp=gp::normalize(f.eye); const gw::Dwellers::Point eye{gp::dot(eyeUp-site.up,X)*R,gp::dot(eyeUp-site.up,Y)*R}; const auto dry=[&](double x, double z) { const Vec d=gp::normalize(site.up*R+X*x+Y*z); return surface->height(d,4)>surface->water(d,4)+.3; }; std::map<std::pair<int,int>,bool> asked; const gw::Dwellers::Free free=[&](double x, double z) { const std::pair<int,int> k{int(std::floor(x/3)),int(std::floor(z/3))}; const auto it=asked.find(k); if (it!=asked.end()) return it->second; return asked[k]=dry(x,z); };
    std::vector<gw::Dwellers::Point> prey; if (const char* p=std::getenv("PREY")) { double x=0, z=0; if (std::sscanf(p,"%lf,%lf",&x,&z)==2) prey.push_back({x,z}); }
    const gw::Dwellers::Look models{{kinds[0],kinds[1]},kinds[2],kinds[3],kinds[4]}; const auto gives=[&](int k) { return k<0 ? 1. : herd.stride(k); }; std::vector<gw::Beast> shown; gw::works::Shift shift; shift.set(&whole.tools); const auto lived=[&](double seconds) { for (double t=0;t<seconds;t+=.05) { haul.step(.05,life.awake(hour),life.open()); std::vector<gw::Dwellers::Point> carts; for (const auto& w:haul.all()) if (w.out>.3 && !w.level && w.lift<1) carts.push_back({w.x,w.z}); life.yield(std::move(carts)); life.step(eye,.05,weather,prey,free); shift.step(.05,[&](std::uint32_t who) { return customs.aim(hour,0,who)==gw::Aim::Work; }); } shown=life.beasts(site.up,X,Y,R,models,gives,&haul);
        gw::works::hands(shown,shift,models,[&](gw::Beast& b, double x, double z, double turn, double walked, double lift) { b.dir=gp::normalize(site.up*R+X*x+Y*z); if (lift>0) { b.flies=true; b.high=surface->height(b.dir,1)+lift; } b.phase=walked/std::max(gives(b.kind)*b.size,.05); const Vec e=gp::normalize(gp::cross({0,1,0},b.dir)), n=gp::cross(b.dir,e), w=X*std::sin(turn)+Y*std::cos(turn); b.heading=std::atan2(gp::dot(w,e),gp::dot(w,n)); });
        if (const char* q=std::getenv("ALONE")) { double x=0, z=0, turn=0, px=0, pz=0, pt=0; std::sscanf(q,"%lf,%lf,%lf,%lf,%lf,%lf",&x,&z,&turn,&px,&pz,&pt); haul.alone(x,z,turn*gp::kPi/180); gw::Beast b=shown.empty() ? gw::Beast{} : shown.front(); for (const auto& s:shown) if (s.kind==kinds[0]) { b=s; break; } b.id=1; b.kind=kinds[0]; b.dir=gp::normalize(site.up*R+X*px+Y*pz); b.lift=0; b.heading=pt*gp::kPi/180; b.phase=0; b.size=1; shown={b}; } };
    gw::Abodes layer(sun,[&](int) { return &sheets; },[&](int, Vec d) { return surface->height(d,1); },phone); layer.awake=env("AWAKE",.6); layer.set(3,R,land,build,{town},year); if (!layer.init(*dev)) { std::fprintf(stderr,"%s\n%s\n",layer.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    const auto over=[&](double x, double z) { return gp::normalize(site.up*R+X*x+Y*z); }; haul.set(plan,era,ways,folk,{[&](double x, double z) { return surface->height(over(x,z),1); },[&](double x, double z) { return surface->water(over(x,z),4); }},year,&cart); std::printf("%s, %s: %zu carriers, %zu masts, %zu mouths\n",na::kCraftNames[std::size_t(ways.craft)],na::kCarryNames[std::size_t(ways.carry)],haul.all().size(),haul.masts().size(),haul.mouths().size()); if (std::getenv("WHERE")) for (std::size_t i=0;i<haul.all().size() && i<30;++i) { const auto& w=haul.all()[i]; std::printf("  %.0f %.0f lift %.0f\n",w.x,w.z,w.lift); }
    gw::Bustle bustle(sun,[&](int) { return &sheets; },[&](int, Vec d) { return surface->height(d,1); },phone); bustle.set(3,R,site.up,X,Y,ways.craft,haul.strong(),haul.body(),haul.cart()); bustle.haul=&haul; bustle.wind={env("WIND",1.6)*.9,env("WIND",1.6)*.4}; bustle.reeks=gw::reeks(plan,era,ways,folk,customs,weather,year); if (!bustle.init(*dev)) { std::fprintf(stderr,"%s\n",bustle.error().c_str()); return 1; }
    gw::Toil toil(sun,[&](int) { return &sheets; },[&](int, Vec d) { return surface->height(d,1); }); toil.set(3,R,site.up,X,Y,&whole.tools); if (!toil.init(*dev)) { std::fprintf(stderr,"%s\n",toil.error().c_str()); return 1; }
    const auto sheet=gw::target(*dev,W/2,H/2,gfx::PixelFormat::RGBA16F,false,"sheet"); const auto bare=depth(W/2,H/2); f.groundDepth=bare; f.groundSheet=sheet; f.groundWidth=W/2; f.groundHeight=H/2;
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); const int w0=f.width, h0=f.height; f.width=W; f.height=H; const bool none=std::getenv("NONE");
    f.column.half=1e300; f.column.texel=2*env("WIDE",60)/S; if (!none) for (int i=0;i<60;++i) layer.prepare(*dev,f); f.dt=.05; if (!none) for (double t=0;t<env("SECONDS",0);t+=f.dt) layer.prepare(*dev,f);
    lived(env("LIVED",20)); int count=int(env("COUNT",1)), saved=0; herd.settling(true); for (int i=0;i<3000 && (herd.busy() || i<30);++i) { herd.show(3,shown); herd.tend(*dev,.05); herd.prepare(*dev,f); } herd.settling(false);
    for (int n=0;n<count;++n) { if (n) { for (double t=0;t<env("EVERY",2);t+=.05) { lived(.049); herd.show(3,shown); herd.tend(*dev,.05); f.seconds+=.05; f.dt=.05f; herd.prepare(*dev,f); } }
    if (std::getenv("ALONE")) life.set({},era,folk,customs,year);
    if (std::getenv("WHERE")) for (std::size_t i=0;i<haul.all().size() && i<30;++i) { const auto& w=haul.all()[i]; std::printf("  now %.0f %.0f lift %.0f out %.1f\n",w.x,w.z,w.lift,w.out); } bustle.held=life.held(eye); bustle.prepare(*dev,f); toil.worked=shift.worked; toil.prepare(*dev,f);
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); if (!none) layer.shadow(*dev,f); herd.shadow(*dev,f); bustle.shadow(*dev,f); toil.shadow(*dev,f); dev->endPass(); }
    { gfx::PassDesc p; p.colorTarget=sheet; p.depthTarget=bare; dev->beginPass(p); dunes(sheeted,clip,false); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); if (!none) { layer.opaque(*dev,f); layer.blend(*dev,f); } herd.opaque(*dev,f); bustle.opaque(*dev,f); toil.opaque(*dev,f); herd.blend(*dev,f); bustle.blend(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    char name[500]; std::snprintf(name,sizeof name,"%s.%03d.jpg",argv[4],n); dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved+=w>0 && stbi_write_jpg(name,w,h,4,q.data(),93); }); }
    dev->endFrame(); int home=0; std::map<int,int> deeds; for (const auto& q:life.all()) if (q.inside) ++home; else ++deeds[int(q.act)]; static constexpr const char* does[]{"stand","walk","graze","look","fly","glide","run","forage","alert","shake","groom","spar","lie","work","carry","dig","build","sit","talk"}; std::printf("%d pictures %dx%d%s%s; inside %d, outside",saved,w0,h0,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str(),home); for (auto [d,m]:deeds) std::printf(" %s %d",does[d],m); std::printf("; %zu bodies drawn\n",shown.size()); return saved==count ? 0 : 1;
}
