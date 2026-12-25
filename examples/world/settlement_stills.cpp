// Stills of the farm, the machine and the town of a desert planet (Settlement.h) over its real land, on a headless GLES 3 context: the ground is a plain mesh of the heights,
// lit in the air of the planet, with two maps for the sun's shadow. Not the shaders of the ground of the viewer.
//   genesis_settlement_stills examples/site/films/systems.json OUT.jpg WHERE X Y Z TO_X TO_Y TO_Z [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]
// WHERE: farm, crawler, town or shells (the bowl of Arrakis, x and y of planet/Basin.h); metres from it, x east, y north (crawler: x along its nose), z over its level. The eye, then what it looks at. OVER=1: z over the ground right there. FOV=radians, ROUGH=1 half the size, WIDE=metres of shadow, GAIN, NONE=1 in the environment.
#include "../planet/Imagine.h"
#include "Settlement.h"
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
    if (argc<10) { std::fprintf(stderr,"genesis_settlement_stills systems.json OUT.jpg farm|crawler|town X Y Z TO_X TO_Y TO_Z [SUN_HEIGHT SUN_AZIMUTH WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    std::string body; for (auto at=told.find("\"numbers\"",told.find(std::string_view(argv[3])=="shells" ? "film-arrakis" : "film-tatooine"));at!=std::string::npos;at=told.find("\"numbers\"",at+9)) if (const auto one=object(told.find('{',at)); one.find(std::string_view(argv[3])=="shells" ? "\"basin\"" : "\"sites\"")!=std::string::npos) { body=one; break; }
    const auto o=gp::imagine(body,1024); const auto make=[&] { return gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); }; const auto surface=make(); std::vector<std::unique_ptr<gp::Surface>> own; for (int i=0;i<4;++i) own.push_back(make());      // one a thread: it keeps what it has worked out
    const double R=surface->radius(), rad=gp::kPi/180;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.body=3; f.width=int(arg(12,1280)); f.height=int(arg(13,720)); const int fine=phone || std::getenv("ROUGH") ? 1 : 2, W=f.width*fine, H=f.height*fine;
    const gp::Json numbers(o.globe), given(body); const std::string where=argv[3]; const auto farm=gp::Sites::frame(given.number("sites.lat",5.941),given.number("sites.lon",3.282)); gp::Sites::Frame site=where=="town" ? gp::Sites::town(farm,R) : farm; Vec X=site.east, Y=site.north; double level=surface->height(gp::normalize(site.up*R+(where=="town" ? Vec{} : Y*60)),1);
    if (where=="crawler") { const auto& c=gp::sites::kCrawler; site.up=gp::normalize(site.up*R+X*c[0]+Y*c[1]); const double t=c[2]*rad; const Vec x=X*std::cos(t)+Y*std::sin(t); Y=Y*std::cos(t)-X*std::sin(t); X=x; level=surface->height(site.up,1); }
    const bool shells=where=="shells"; if (shells) { site=gp::Sites::frame(given.number("basin.0"),given.number("basin.1")); const double t=given.number("basin.2"); X=site.east*std::cos(t)+site.north*std::sin(t); Y=site.north*std::cos(t)-site.east*std::sin(t); level=gp::basinOf(surface.get())->base(); }
    const auto spot=[&](int i) { const Vec d=gp::normalize(site.up*R+X*arg(i,0)+Y*arg(i+1,0)); return std::getenv("OVER") ? d*(R+surface->height(d,1)+arg(i+2,0)) : site.up*(R+level+arg(i+2,0))+X*arg(i,0)+Y*arg(i+1,0); }; const Vec aim=spot(7); f.eye=spot(4);
    const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), look=gp::normalize(aim-f.eye); const double floor=surface->height(up,.5);
    f.altitude=std::max(gp::length(f.eye)-R-floor,1.7); f.radius=R; f.pixels=1e6; f.unit=std::max(1.,f.altitude/50); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const double pitch=std::asin(gp::dot(look,up)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=float(env("FOV",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double high=arg(10,35)*rad, side=arg(11,230)*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(side)+north*std::cos(side))*std::cos(high));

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
    const auto drawn=pipe(lit,1,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,0,0}}; dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }

    gw::Settlement layer(sun,[&](int) { return &sheets; },[&](int, Vec d) { return surface->height(d,1); },phone); gw::SettlementSpec spec; spec.lat=given.number("sites.lat",5.941); spec.lon=given.number("sites.lon",3.282); if (shells) { spec.bowl=true; spec.lat=given.number("basin.0"); spec.lon=given.number("basin.1"); spec.turn=given.number("basin.2"); spec.soil[0]=.41f; spec.soil[1]=.268f; spec.soil[2]=.147f; } layer.set(3,R,spec); if (!layer.init(*dev)) { std::fprintf(stderr,"%s\n%s\n",layer.error().c_str(),std::string(dev->lastError()).c_str()); return 1; }
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); const int w0=f.width, h0=f.height; f.width=W; f.height=H; const bool none=std::getenv("NONE");
    f.column.half=1e300; f.column.texel=2*env("WIDE",60)/S; if (!none) for (int i=0;i<12;++i) layer.prepare(*dev,f); f.dt=.05; if (!none) for (double t=0;t<env("SECONDS",0);t+=f.dt) layer.prepare(*dev,f);
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); if (!none) layer.shadow(*dev,f); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); if (!none) { layer.opaque(*dev,f); layer.blend(*dev,f); } dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,q.data(),93); }); dev->endFrame();
    std::printf("%s %dx%d, eye %.1f m up%s%s; %.1f MB of forms, %.2f million triangles\n",argv[2],w0,h0,f.altitude,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str(),layer.bytes()/1e6,layer.triangles()/1e6); return saved ? 0 : 1;
}
