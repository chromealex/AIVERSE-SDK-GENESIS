// Stills of a base on a moon (MoonBase.h) of an invented planet, on a headless GLES 3 context: the ground is a plain mesh of the heights with one map for the
// sun's shadow, over it a black sky with stars and the planet. Not the shaders of the ground of the viewer.
//   genesis_moonbase_stills examples/site/alien/systems.json OUT PLANET MOON YEAR X Z HIGH SUN_HEIGHT SUN_AZIMUTH WIDTHxHEIGHT SECONDS...
// Writes OUT-SECONDS.jpg. YEAR: since the landing. The eye: X to the east, Z to the north of the middle of the base, HIGH over the ground, metres.
// AIM=x,z,high; or PLOT=n: the eye counts from that plot (n of its kind with KIND=k) and looks at it; HOME=1: looks up to the planet as well. MOVER=0..2 and WHICH: from somebody on foot, a hoop, a strider. MANNER=0..3, PEOPLE, SEED, FOV=radians, GAIN, ROUGH=1 in the environment. LIST=1 tells the plots.
#include "../planet/Imagine.h"
#include "MoonBase.h"
#include <EGL/egl.h>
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
void main(){ vec3 up=normalize(vP+aEye.xyz), N=normalize(vN), L, T; float mu=dot(up,aTo.xyz); L=vC*(airSunAt(length(vP+aEye.xyz),mu)*smoothstep(-.02,.03,mu)*max(dot(N,aTo.xyz),0.)*sunShade(vP/gHow.x,N)+vec3(gHow.z))*.31831; o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uHome,uTone,uSun; }; in vec2 vUv; layout(location=0) out vec4 o;
float dice(vec3 i){ return fract(sin(dot(mod(i,289.),vec3(127.1,311.7,74.7)))*43758.5453); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
void main(){
  vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y+uZ.xyz), L=vec3(0.); float pixel=length(fwidth(d));
  for(int k=0;k<2;k++){ float n=k==0?90.:210.; vec3 q=d*n, i=floor(q); for(int j=0;j<8;j++){ vec3 c=i+vec3(j&1,(j>>1)&1,j>>2); vec3 w=normalize(c+vec3(dice(c),dice(c+7.),dice(c+13.))-.5); float r=length(d-w)/max(pixel,1e-6), m=dice(c+29.); m=m>(k==0?.996:.985)?.02+pow((m-.985)/.015,14.):0.; L+=mix(vec3(1.,.78,.58),vec3(.75,.86,1.),dice(c+31.))*m*exp(-r*r*1.4)*uLens.z*(k==0?1.:.4); } }
  float c=dot(d,uHome.xyz), sn=sqrt(max(1.-c*c,0.)), a=sn/uHome.w; if(c>0.&&a<1.06){ vec3 e=normalize(d-uHome.xyz*c), N=normalize(e*a-uHome.xyz*sqrt(max(1.-a*a,0.))); float lit=smoothstep(-.06,.25,dot(N,uSun.xyz))*max(dot(N,uSun.xyz)*.9+.1,0.); vec3 q=N*3.; float land=smoothstep(.50,.56,speck(q)*.6+speck(q*2.7)*.27+speck(q*7.)*.13), veil=smoothstep(.46,.72,speck(q*vec3(1.6,3.4,1.6)+5.)*.6+speck(q*5.+speck(q*3.))*.4); vec3 col=mix(uTone.rgb*vec3(.18,.30,.48),uTone.rgb,land); col=mix(col,vec3(.72),veil*.7); float disc=smoothstep(1.,1.-pixel/uHome.w*1.5,a); vec3 air=vec3(.25,.45,.9)*exp(-max(a-1.,0.)*70.)*smoothstep(.86,1.,a)*(.15+.85*smoothstep(-.2,.3,dot(e,uSun.xyz))); L=mix(L,col*lit*uSun.w+air*.05*uSun.w,disc)+(1.-disc)*air*.05*uSun.w; }
  o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.5/vec2(textureSize(tex0,0)); for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)*2.-1.)).rgb*uGain.x)*.25; c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<13) { std::fprintf(stderr,"genesis_moonbase_stills systems.json OUT PLANET MOON YEAR X Z HIGH SUN_HEIGHT SUN_AZIMUTH WIDTHxHEIGHT SECONDS...\n"); return 2; }
    namespace ln=aiverse::genesis::lunar; const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; };
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    const auto atPlanet=told.find(std::string("\"id\":\"")+argv[3]+"\""), named=told.find(std::string("\"en\":\"")+argv[4]+"\"",atPlanet); if (atPlanet==std::string::npos || named==std::string::npos) { std::fprintf(stderr,"no such moon\n"); return 2; } const auto open=told.rfind("{\"id\"",named); const std::string whole=object(open); const gp::Json moonJson(whole), homeJson(object(told.find('{',told.find("\"numbers\"",atPlanet)))); const std::string body=object(told.find('{',told.find("\"numbers\"",named)));
    const gp::Json given(body); ln::Moon m; m.body=4; m.seed=11; m.gravity=given.number("gravityG",.1)*9.80665; m.radius=given.number("radiusKm")*1000; m.far=moonJson.number("km")*1000; m.day=given.number("dayHours",600)*3600; m.flux=given.number("star.fluxEarth",1); m.soil=given.number("ground.soil.0",.12); m.tilt=given.number("tiltDeg"); m.icy=given.word("ground.kind")=="ice"; m.caught=moonJson.word("from")=="caught"; ln::Home home; home.gravity=homeJson.number("gravityG",1)*9.80665; home.radius=homeJson.number("radiusKm")*1000; home.orbit=aiverse::genesis::rocketry::orbitHeight({home.gravity,home.radius,1e5});
    const auto o=gp::imagine(body,1024); const auto bare=[&] { return gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); }; const auto first=bare(); const auto judged=ln::judge(m,home); const auto s=ln::site(m,[&](ln::V d, double step) { return first->height({d.x,d.y,d.z},step); }); const double year=std::atof(argv[5]); const auto seed=std::uint64_t(env("SEED",5));
    ln::Told t; t.lat=gp::latitude({s.dir.x,s.dir.y,s.dir.z}); t.lon=gp::longitude({s.dir.x,s.dir.y,s.dir.z}); t.lit=s.lit; t.iceFar=s.iceFar; t.iceWay=s.iceWay; t.landed=judged.landed; t.night=judged.night; t.seed=seed; t.year=year; const auto base=ln::base(m,t); const auto make=[&] { return std::make_unique<gp::MoonGround>(bare(),base,year); }; const auto surface=make(); std::vector<std::unique_ptr<gp::MoonGround>> own; for (int i=0;i<4;++i) own.push_back(make());
    const double R=surface->radius(), rad=gp::kPi/180, lat=t.lat, lon=t.lon; const auto town=ln::town(base,year); std::printf("%s: %.2f g, score %.2f for %s, lat %.3f lon %.3f, lit %.2f, planet %.1f deg up; year %.0f: %d plots, %d people, magnitude %.1f\n",argv[4],m.gravity/9.80665,judged.score,ln::kWhyNames[std::size_t(judged.why)],lat,lon,s.lit,s.planet/rad,year,int(town.plots.size()),town.population,ln::magnitude(ln::lamps(town),m.far));
    if (std::getenv("LIST")) for (std::size_t i=0;i<town.plots.size();++i) { const auto& p=town.plots[i]; std::printf("%d kind %d at %.0f %.0f heading %.2f built %.1f %.2f\n",int(i),int(p.kind),p.x,p.z,p.heading,p.built,p.progress); }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); gw::Frame f; f.body=4; f.width=std::atoi(argv[11]); f.height=std::atoi(std::strchr(argv[11],'x')+1); const int fine=std::getenv("ROUGH") ? 1 : 2, W=f.width*fine, H=f.height*fine, w0=f.width, h0=f.height;
    gw::Air sheets; const auto sheetsOf=[&](int) -> const gw::Air* { return &sheets; }; std::function<void()> sun; gw::MoonBase layer([&] { sun(); },sheetsOf,[&](int, Vec d) { return surface->height(d,.5); });
    gw::MoonBaseSpec spec; spec.base=base; spec.year=year; spec.manner=ln::Manner(int(env("MANNER",m.icy ? 3 : 0))); spec.people=unsigned(env("PEOPLE",3)); if (const char* q=std::getenv("WEARER")) spec.wearer=gw::lunar::Wearer::of(q); const char* tone[3]{"ground.soil.0","ground.soil.1","ground.soil.2"}; for (int i=0;i<3;++i) spec.soil[i]=float(given.number(tone[i],.12)); const double wide_=std::asin(home.radius/m.far); for (float& q:spec.shine) q=float(.35*wide_*wide_*2/3*.5);
    layer.set(4,R,spec); f.eye=layer.place(0,0,2); f.radius=R; dev->beginFrame(W,H); if (!layer.init(*dev)) { std::fprintf(stderr,"%s\n",layer.error().c_str()); return 1; } if (const char* dir=std::getenv("MATTER")) for (const auto& q:gw::Matter::kSheets) { const auto read=[&](const char* k) { std::ifstream in(std::string(dir)+"/"+q.name+k,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; }; const auto form=read("_form.raw"), look=read("_look.raw"); if (form.size()==2097152 && look.size()==form.size()) layer.sheet(*dev,q.name,reinterpret_cast<const std::uint8_t*>(form.data()),reinterpret_cast<const std::uint8_t*>(look.data())); else std::fprintf(stderr,"no picture of %s\n",q.name); }      // MATTER: where the pictures of examples/world/materials lie unpacked
    dev->endFrame();
    double ox=0, oz=0, turn=0; if (const char* q=std::getenv("PLOT")) { int n=std::atoi(q); const int kind=int(env("KIND",-1)); for (const auto& p:town.plots) if ((kind<0 || int(p.kind)==kind) && n--==0) { ox=p.x; oz=p.z; turn=p.heading; } } const auto way=[&](double x, double z) { return std::array<double,2>{ox+x*std::cos(turn)+z*std::sin(turn),oz+z*std::cos(turn)-x*std::sin(turn)}; };
  for (int shot=12;shot<argc;++shot) { if (std::getenv("MOVER")) layer.moving(int(env("MOVER",0)),int(env("WHICH",0)),std::atof(argv[shot]),ox,oz); f.width=w0; f.height=h0; f.julianDay=2461400; const auto from=way(std::atof(argv[6]),std::atof(argv[7])); const Vec U=gp::direction(lat,lon); f.eye=layer.place(from[0],from[1],std::atof(argv[8]));
    double ax=0, az=0, ah=4; if (const char* q=std::getenv("AIM")) std::sscanf(q,"%lf,%lf,%lf",&ax,&az,&ah); const auto to=way(ax,az); const Vec aim=layer.place(to[0],to[1],ah);
    const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), look=gp::normalize(aim-f.eye); const double floor=surface->height(up,.5); f.altitude=std::max(gp::length(f.eye)-R-floor,1.); f.pixels=1e6; f.unit=std::max(1.,f.altitude/50); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const double pitch=std::asin(std::clamp(gp::dot(look,up),-.9999,.9999)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=float(env("FOV",.75)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; f.seconds=std::atof(argv[shot]); f.sunColor={1,1,1}; const double high=std::atof(argv[9])*rad, side=std::atof(argv[10])*rad; { const Vec e=gp::normalize(gp::cross({0,1,0},U)), n=gp::cross(U,e); f.sun=f.toSceneAxis(U*std::sin(high)+(e*std::sin(side)+n*std::cos(side))*std::cos(high)); }
    struct Knot { float at[3], n[3], c[3]; }; constexpr int A=1536; const int K=int(env("RINGS",700)); std::vector<Knot> knots(std::size_t(A*K)); std::vector<Vec> at(knots.size()); std::vector<double> reach(K); for (int k=0;k<K;++k) reach[std::size_t(k)]=k ? env("FINE",3)*(std::pow(1.0145,k)-1)+.05*k : 0;
    const auto shades=[&](const gp::Surface* surface, int from, int to) {      // colours of the ground, from tiles as fine as the ring asks
        std::vector<std::pair<gp::Tile,std::vector<gp::Cover>>> kept; constexpr int n=48; for (int k=0;k<K;++k) for (int a=from;a<to;++a) { const Vec d=gp::normalize(at[std::size_t(k*A+a)]+f.eye); double x, y; gp::Tile t; t.face=gp::faceOf(d,x,y); t.level=std::clamp(int(std::floor(std::log2(R*gp::kPi/2/(n*std::max(.2,reach[std::size_t(k)]*.03))))),4,24); const double q=std::ldexp(1.,t.level-1), X=(x+1)*q, Y=(y+1)*q; t.x=std::int32_t(X); t.y=std::int32_t(Y);
            std::size_t one=kept.size(); for (std::size_t i=kept.size();i-->0;) if (kept[i].first==t) { one=i; break; } if (one==kept.size()) { std::vector<double> h(std::size_t((n+3)*(n+3))); std::vector<gp::Cover> c(h.size()); surface->fill(t,n,h.data(),c.data()); kept.push_back({t,std::move(c)}); }
            const auto& c=kept[one].second; const double u=(X-t.x)*n, v=(Y-t.y)*n; const int i=std::min(int(u),n-1), j=std::min(int(v),n-1); for (int m=0;m<3;++m) { const auto g=[&](int dx, int dy) { const double w=c[std::size_t((j+1+dy)*(n+3)+i+1+dx)].color[m]/255.; return w*w; }; const double fu=u-i, fv=v-j; knots[std::size_t(k*A+a)].c[m]=float((g(0,0)*(1-fu)+g(1,0)*fu)*(1-fv)+(g(0,1)*(1-fu)+g(1,1)*fu)*fv); } } };
    { std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&,h] { for (int k=h;k<K;k+=4) for (int a=0;a<A;a+=8) { std::array<Vec,8> d; std::array<double,8> q; for (int i=0;i<8;++i) { const double t=2*gp::kPi*(a+i)/A, r=reach[std::size_t(k)]; d[std::size_t(i)]=gp::normalize(up*R+east*(r*std::cos(t))+north*(r*std::sin(t))); } own[std::size_t(h)]->heights(d,std::max(.1,reach[std::size_t(k)]*.008),q); for (int i=0;i<8;++i) at[std::size_t(k*A+a+i)]=d[std::size_t(i)]*(R+q[std::size_t(i)])-f.eye; } }); for (auto& t:hands) t.join(); }
    { std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back(shades,own[std::size_t(h)].get(),A*h/4,A*(h+1)/4); for (auto& t:hands) t.join(); }
    for (int k=0;k<K;++k) for (int a=0;a<A;++a) { const auto q=[&](int i, int j) { return at[std::size_t(std::clamp(i,0,K-1)*A+(j+A)%A)]; }; Vec n=k ? gp::normalize(gp::cross(q(k+1,a)-q(k-1,a),q(k,a+1)-q(k,a-1))) : up; if (gp::dot(n,up)<0) n=n*-1.; const auto s=f.toSceneAxis(q(k,a)), m=f.toSceneAxis(n); auto& o=knots[std::size_t(k*A+a)]; o.at[0]=s.x; o.at[1]=s.y; o.at[2]=s.z; o.n[0]=m.x; o.n[1]=m.y; o.n[2]=m.z; }
    std::vector<std::uint32_t> index; for (int k=0;k+1<K;++k) for (int a=0;a<A;++a) { const auto v=[&](int i, int j) { return std::uint32_t(i*A+j%A); }; for (auto i:{v(k,a),v(k,a+1),v(k+1,a+1),v(k,a),v(k+1,a+1),v(k+1,a)}) index.push_back(i); }


    dev->beginFrame(W,H); gw::CloudAir air; gw::AirModel am; am.rayleighPermille=0; am.miePermille=0;
    const auto lens=gw::Lens::of(f); air.init(*dev); air.set(am,R); air.prepare(*dev,f,lens); sheets=gw::Air{}; sheets.sheets=&air; sheets.airy=false; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(gp::length(f.eye)-R)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }

    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view(); const double wide=env("WIDE",std::clamp(gp::length(aim-f.eye)*1.3,40.,900.)); const Vec middle=aim;
    { const float s=float(wide/f.unit), away=float(4000/f.unit); const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,0,1}); const auto m=f.toSceneAxis(middle-f.eye); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),away*2,false)*v; const float cx=(p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z)/float(f.unit), cy=(p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z)/float(f.unit); p.m[12]-=cx; p.m[13]-=cy; f.sunClip=p; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const int S=4096; const auto shade=depth(S,S);
    // The engine's block of a frame, as far as sunShade() and the layers read it.
    std::array<float,116> frame{}; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(2*wide/S*1.5/f.unit);
    sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };

    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow; };\n"+kGroundFs, vs=shared+kGroundVs;
    const auto pipe=[&](const std::string& fragment, int colors, bool only, bool back=true) { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=4; d.uniformSlots=3; d.label="dunes"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=3; p.attrs[2]={2,gfx::VertexFormat::Float3,24}; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.depthOnly=only; if (only && back) { p.depthBiasConstant=2; p.depthBiasSlope=2.5f; } if (colors==2) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (!p.shader.valid()) std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return dev->createPipeline(p); };
    const auto drawn=pipe(lit,1,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,spec.shine[0]*3,0}}; dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }


    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shotAt=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H), z0=depth(W/2,H/2); f.width=W; f.height=H; f.groundDepth=z0; f.groundWidth=W/2; f.groundHeight=H/2; f.dt=.05f; f.column.half=1e300; f.column.texel=2*wide/S;
    { const auto only=pipe("void main(){}\n",1,true,false); gfx::PassDesc p; p.depthTarget=z0; dev->beginPass(p); dunes(only,clip,false); dev->endPass(); }
    layer.prepare(*dev,f); layer.prepare(*dev,f); { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); layer.shadow(*dev,f); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const auto h=f.toSceneAxis(Vec{1,0,0}); const float u[28]={tx,ty,float(env("STARS",high<0 ? .5 : .16)),0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0,h.x,h.y,h.z,float(wide_),float(homeJson.number("ground.soil.0",.3)),float(homeJson.number("ground.soil.1",.2)),float(homeJson.number("ground.soil.2",.12)),0,f.sun.x,f.sun.y,f.sun.z,float(env("PLANETLIGHT",.9))}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); layer.opaque(*dev,f); layer.blend(*dev,f); dev->endPass();
    p={}; p.colorTarget=shotAt; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",6)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    const std::string out=std::string(argv[2])+"-"+argv[shot]+".jpg"; dev->captureTexture(shotAt,[&](int w,int h,std::vector<std::uint8_t> q) { if (w>0) stbi_write_jpg(out.c_str(),w,h,4,q.data(),93); }); dev->endFrame();
    std::printf("%s: %.2f million triangles %s\n",out.c_str(),layer.triangles()/1e6,std::string(dev->lastError()).c_str()); }
    return 0;
}
