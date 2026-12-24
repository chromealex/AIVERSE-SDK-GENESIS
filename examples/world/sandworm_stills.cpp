// Stills of the sandworm (SandWormLayer.h) over the real dunes of its planet, on a headless GLES 3 context: the ground is a plain mesh of the heights, lit in the air of the
// planet, with one map for the sun's shadow. Not the shaders of the ground of the viewer.
//   genesis_sandworm_stills examples/site/films/systems.json OUT.jpg SECONDS [DISTANCE TILT HEADING SUN_HEIGHT SUN_SIDE WIDTH HEIGHT]
// SECONDS: since it began to come out at the leap nearer to the eye. The camera looks at the middle of the ring; the page looks at the top of the leap, AIM="4,-379,0" 330 81 -63. In the environment: PLACE=n; AIM="x,y,up"
// metres east, north and up from the middle to look at instead; PHONE=1; FOV=radians; NONE=1 without the layer; TIME=1 what the layer costs without the ground, for the numbers only: the picture then lies on a flat floor.
#include "../planet/Imagine.h"
#include "SandWormLayer.h"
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
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(std140) uniform U0 { mat4 gClip; vec4 gHow; }; out vec3 vP; out vec3 vN;
void main(){ vP=a_at; vN=a_n; vec3 s=a_at/gHow.x; gl_Position=gHow.y>.5?gClip*vec4(s,1.):gClip*vec4(place(s),1.); }
)";
static const char* kGroundFs=R"(
in vec3 vP; in vec3 vN; layout(location=0) out vec4 o; const vec3 SAND=vec3(.40,.262,.140);
void main(){ vec3 up=normalize(vP+aEye.xyz), N=normalize(vN), L, T; float mu=dot(up,aTo.xyz); L=SAND*(airSun(length(vP+aEye.xyz),mu)*smoothstep(-.02,.03,mu)*max(dot(N,aTo.xyz),0.)*sunShade(vP/gHow.x,N)+airSky(mu)*(.5+.5*dot(N,up)))*.31831; vec3 H; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSheetFs="in vec3 vP; in vec3 vN; layout(location=0) out vec4 o; layout(location=1) out vec4 b; void main(){ o=vec4(.40,.262,.140,500.); b=vec4(0.); }\n";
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
    if (argc<4) { std::fprintf(stderr,"genesis_sandworm_stills systems.json OUT.jpg SECONDS [DISTANCE TILT HEADING SUN_HEIGHT SUN_SIDE WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    std::string body; for (auto at=told.find("\"numbers\"",told.find("film-canopus"));at!=std::string::npos;at=told.find("\"numbers\"",at+9)) if (const auto one=object(told.find('{',at)); one.find("sandSea")!=std::string::npos) body=one;
    const std::string spots=object(told.find('{',told.find("\"sandworm\""))); const gp::Json list(spots); std::vector<std::array<double,2>> places; for (int i=0;list.has("places."+std::to_string(i)+".0");++i) places.push_back({list.number("places."+std::to_string(i)+".0"),list.number("places."+std::to_string(i)+".1")});
    std::swap(places[0],places[std::size_t(env("PLACE",0))]);
    const auto o=gp::imagine(body,1024); const auto surface=gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); const double R=surface->radius(), rad=gp::kPi/180;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }

    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const bool phone=std::getenv("PHONE"); gw::Frame f; f.body=3; f.width=int(arg(9,1280)); f.height=int(arg(10,720)); const int W=f.width*(phone ? 1 : 2), H=f.height*(phone ? 1 : 2);
    // The camera of the page: so far from the middle of the ring, tilted from the upright, looking along the heading.
    const Vec mid=gp::direction(places[0][0],places[0][1]), E=gp::SandWorm::east(mid), N=gp::cross(mid,E); const double far=arg(4,520), tilt=arg(5,80)*rad, heading=arg(6,0)*rad; double ax=0, ay=0, az=0; if (const char* a=std::getenv("AIM")) std::sscanf(a,"%lf,%lf,%lf",&ax,&ay,&az);
    const Vec aim=mid*(R+surface->height(gp::SandWorm::over(mid,R,{ax,ay}),4)+az)+E*ax+N*ay, along=E*std::sin(heading)+N*std::cos(heading); f.eye=aim+mid*(far*std::cos(tilt))-along*(far*std::sin(tilt));
    const Vec up=gp::normalize(f.eye), east=gp::SandWorm::east(up), north=gp::cross(up,east), look=gp::normalize(aim-f.eye); double floor=surface->height(up,.5); const double least=R+floor+2; if (gp::length(f.eye)<least) f.eye=up*least;
    f.altitude=gp::length(f.eye)-R-floor; f.radius=R; f.pixels=1e6; f.unit=std::max(1.,f.altitude/50); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const double pitch=std::asin(gp::dot(look,up)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=float(env("FOV",.62)); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double high=arg(7,22)*rad, side=heading+arg(8,75)*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(side)+north*std::cos(side))*std::cos(high));

    // Ground: rings round the eye, wider and wider.
    struct Knot { float at[3], n[3]; }; constexpr int A=1024, K=560; std::vector<Knot> knots(std::size_t(A*K)); std::vector<Vec> at(knots.size()); std::vector<double> reach(K); for (int k=0;k<K;++k) reach[std::size_t(k)]=k ? 3*std::pow(1.0166,k)-2.9 : 0;
    { std::vector<std::thread> hands; for (int h=0;h<2;++h) hands.emplace_back([&,h] { for (int k=h;k<K;k+=2) for (int a=0;a<A;a+=8) { std::array<Vec,8> d; std::array<double,8> q; for (int i=0;i<8;++i) { const double t=2*gp::kPi*(a+i)/A, r=reach[std::size_t(k)]; d[std::size_t(i)]=gp::normalize(up*R+east*(r*std::cos(t))+north*(r*std::sin(t))); } surface->heights(d,std::max(.3,reach[std::size_t(k)]*.012),q); for (int i=0;i<8;++i) at[std::size_t(k*A+a+i)]=d[std::size_t(i)]*(R+q[std::size_t(i)])-f.eye; } }); for (auto& t:hands) t.join(); }
    for (int k=0;k<K;++k) for (int a=0;a<A;++a) { const auto q=[&](int i, int j) { return at[std::size_t(std::clamp(i,0,K-1)*A+(j+A)%A)]; }; Vec n=k ? gp::normalize(gp::cross(q(k+1,a)-q(k-1,a),q(k,a+1)-q(k,a-1))) : up; if (gp::dot(n,up)<0) n=n*-1.; const auto s=f.toSceneAxis(q(k,a)), m=f.toSceneAxis(n); knots[std::size_t(k*A+a)]={{s.x,s.y,s.z},{m.x,m.y,m.z}}; }
    std::vector<std::uint32_t> index; for (int k=0;k+1<K;++k) for (int a=0;a<A;++a) { const auto v=[&](int i, int j) { return std::uint32_t(i*A+j%A); }; for (auto i:{v(k,a),v(k,a+1),v(k+1,a+1),v(k,a),v(k+1,a+1),v(k+1,a)}) index.push_back(i); }

    dev->beginFrame(W,H); gw::CloudAir air; gw::AirModel am; const gp::Json numbers(o.globe); am.rayleighPermille=numbers.number("air.rayleighPermille",930); am.rayleighHeightM=numbers.number("air.rayleighHeightM",9000); am.miePermille=numbers.number("air.miePermille",2500); am.mieHeightM=numbers.number("air.mieHeightM",1500); am.ozone=true;
    const auto lens=gw::Lens::of(f); air.init(*dev); air.set(am,R); air.prepare(*dev,f,lens); gw::Air sheets; sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(gp::length(f.eye)-R)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }
    const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    { const float s=float(700/f.unit), away=float(4000/f.unit); const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,0,1}); const auto m=f.toSceneAxis(aim-f.eye); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),away*2,false)*v; const float cx=(p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z)/float(f.unit), cy=(p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z)/float(f.unit); p.m[12]-=cx; p.m[13]-=cy; f.sunClip=p; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const int S=phone ? 2048 : 4096; const auto shade=depth(S,S);
    // The engine's block of a frame, as far as sunShade() and the layers read it.
    std::array<float,116> frame{}; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(1400./S*1.5/f.unit);
    const auto sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };

    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow; };\n"+kGroundFs, vs=shared+kGroundVs;
    const auto pipe=[&](const std::string& fragment, int colors, bool only) { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=4; d.uniformSlots=3; d.label="dunes"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=2; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.depthOnly=only; if (only) { p.depthBiasConstant=2; p.depthBiasSlope=2.5f; } if (colors==2) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; } if (!p.shader.valid()) std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return dev->createPipeline(p); };
    const auto drawn=pipe(lit,1,false), sheet=pipe(kSheetFs,2,false), cast=pipe("void main(){}\n",1,true); gfx::BufferDesc bd; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd); bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto dunes=[&](gfx::PipelineHandle p, const aiverse::render::mat4& m, bool sunward) { struct { aiverse::render::mat4 clip; float how[4]; } u{m,{float(f.unit),sunward ? 1.f : 0.f,0,0}}; dev->setPipeline(p); if (p.id==drawn.id) { sun(); sheets.bind(*dev,1); } dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); };
    gw::Program sky, film; if (!drawn.valid() || !sheet.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }

    const float sand[3]={std::getenv("GREEN") ? .0f : .54f,.375f,.205f}; double asked=0; bool quick=false; gw::SandWormLayer layer(sun,[&](int) { return &sheets; },[&](int, Vec d) { ++asked; return quick ? 400. : surface->height(d,2.5); },phone); layer.set(3,R,places,sand); layer.init(*dev);
    // From the south the nearer leap is the one at three quarters of the lap: this many seconds after it began.
    const gp::SandWorm way; layer.run((way.leap(1)-gp::SandWorm::gate())/gp::SandWorm::kSpeed+std::atof(argv[3])+way.lap()/gp::SandWorm::kSpeed);
    const int hw=(W+1)/2, hh=(H+1)/2; const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); const int w0=f.width, h0=f.height; f.width=W; f.height=H;
    f.groundDepth=depth(hw,hh); f.groundSheet=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA16F,false,"sheet"); f.groundMarks=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA8,false,"marks"); const bool none=std::getenv("NONE");
    { gfx::RenderTargetPassDesc g; g.colorCount=2; g.colors[0].texture=f.groundSheet; g.colors[1].texture=f.groundMarks; g.depth.texture=f.groundDepth; dev->beginRenderTargets(g); dunes(sheet,clip,false); dev->endPass(); }
    const auto t0=std::chrono::steady_clock::now(); if (!none) for (int i=0;i<4000 && !layer.moves() && layer.error().empty();++i) { layer.prepare(*dev,f); if (!layer.moves()) std::this_thread::sleep_for(std::chrono::milliseconds(2)); } const double first=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); if (!layer.error().empty()) { std::fprintf(stderr,"%s\n",layer.error().c_str()); return 1; }
    if (std::getenv("TIME")) { asked=0; quick=true; const auto t=std::chrono::steady_clock::now(); for (int i=0;i<20;++i) layer.prepare(*dev,f); std::printf("first %.0f ms, then %.2f ms a frame with %.0f heights\n",first,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()/20,asked/20); }
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); dunes(cast,f.sunClip,true); if (!none) layer.shadow(*dev,f); dev->endPass(); }
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
    { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dunes(drawn,clip,false); if (!none) { layer.opaque(*dev,f); layer.blend(*dev,f); } dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> q) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,q.data(),93); }); dev->endFrame();
    std::printf("%s %dx%d, eye %.0f m up%s%s\n",argv[2],w0,h0,f.altitude,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str()); return saved ? 0 : 1;
}
