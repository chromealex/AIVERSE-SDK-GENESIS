// Stills of a herd that lives by its rules (Fauna.h, Habits.h) and is drawn by Herd.h, on a plain without grass, on a headless GLES 3 context.
//   genesis_herd_stills fauna.json BODY FOLDER FILE OUT FROM EVERY COUNT [DISTANCE TILT HEADING]
// FILE: a kind of BODY. FROM, EVERY: seconds since one came to it, between the pictures; OUT.000.jpg and so on. FOLDER: models as tools/world/herd_stills.py unpacks them.
// In the environment: GAME=1 its game beside it; FOLLOW=n the pictures begin when somebody is at this deed (Beast.h) and the camera goes after them (11: two who fight, from the first roar, HEADING against theirs); SEED, WIDE, HIGH; SUMMER=-1..1 how high the sun of the year stands; RAIN mm a year, WET, SAND, GRASS, SHORE 0..1: what they get dirty with, CLEAN=1 nothing; GAPE=0..1 all mouths open so far.
#include "FaunaTable.h"
#include "Air.h"
#include "CloudAir.h"
#include "Herd.h"
#include "Shade.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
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
    if (argc<8) { std::fprintf(stderr,"genesis_herd_stills fauna.json BODY FOLDER FILE OUT FROM EVERY COUNT [DISTANCE TILT HEADING]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const auto slurp=[](const std::string& p) { std::ifstream in(p,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    const std::string text=slurp(argv[1]), body=argv[2], folder=argv[3], file=argv[4]; const gp::Json table(text); const double R=6371000, rad=gp::kPi/180;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    // One kind of the table, its game with it, on a mild plain.
    auto kinds=gw::faunaKinds(table,body); int who=-1; std::vector<std::string> files; for (std::size_t i=0;i<kinds.size();++i) { files.push_back(table.word("planets."+body+".kinds."+std::to_string(i)+".file")); if (files.back()==file) who=int(i); } if (who<0) { std::fprintf(stderr,"no such kind\n"); return 2; }
    const Vec mid=gp::direction(0,0); const auto ground=[&](Vec d, double& h) { h=100+1.6*std::sin(d.y*R*.035)*std::cos(d.z*R*.03)+.25*std::sin(d.y*R*.21+1)*std::sin(d.z*R*.17); return true; };
    const bool game=env("GAME",0)>0; gw::Fauna rules; { auto one=kinds; for (std::size_t i=0;i<one.size();++i) { one[i].lands.clear(); one[i].trees=one[i].grass=one[i].ice=one[i].sand=one[i].warm=one[i].high={}; if (int(i)!=who && (!game || one[i].hunts || one[i].flies() || one[i].rooted())) one[i].share=0; one[i].with.clear(); if (int(i)==who && game) one[i].share=1e6; } rules.set(R,std::uint32_t(env("SEED",7)),one); }
    gw::CloudAir air; gw::Air sheets; std::array<float,116> frame{}; const int S=4096; const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const auto shade=depth(S,S);
    const auto sun=[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); };
    gw::Herd herd(gw::Herd::Air{gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& g, int n) { sheets.bind(g,n); },false},sun,gw::kShadowGlsl,[&](int, Vec d, double& h) { return ground(d,h); });
    dev->beginFrame(1280,720); if (!herd.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
    // FOLDER/NAME.glb and NAME.rgba, .n.rgba, .m.rgba: two numbers of 32 bits, then the pixels (herd_stills.py unpacks them).
    const auto load=[&](const std::string& name, double speed) { const int k=herd.kind(*dev,name,slurp(folder+"/"+name+".glb"),speed); if (k<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return -1; } const char* of[3]{".rgba",".n.rgba",".m.rgba"}; for (int i=0;i<3;++i) { const auto q=slurp(folder+"/"+name+of[i]); if (q.size()<9) continue; std::uint32_t n[2]; std::memcpy(n,q.data(),8); herd.picture(*dev,k,i,int(n[0]),int(n[1]),reinterpret_cast<const std::uint8_t*>(q.data()+8)); } return k; };
    const auto tell=[&](auto& k, int n) { k.beast=n; if (n<0) return; k.stride=herd.stride(n); k.run=herd.runs(n); k.runStride=herd.runStride(n); k.lies=herd.lies(n); k.room=herd.room(n); };
    if (std::getenv("SUMMER")) rules.summer=[&](Vec) { return env("SUMMER",1); };
    std::map<int,bool> here; const auto fetch=[&] { for (int k:rules.present()) if (!here[k]) { here[k]=true; tell(rules.kind(k),load(files[std::size_t(k)],rules.kind(k).speed)); auto& forms=rules.kind(k).forms; for (std::size_t f=0;f<forms.size();++f) if (forms[f].own) tell(forms[f],load(table.word("planets."+body+".kinds."+std::to_string(k)+".forms."+std::to_string(f)+".file"),forms[f].speed)); } };

    // The nearest herd of the kind, by what the workers would answer.
    const auto answer=[&] { const auto asks=rules.asks(); for (const auto& a:asks) { std::vector<gw::Site> all; const int down=gw::faunaLevel(R)-a.tile.level; if (down<0 || down>8) { rules.give(a.tile,nullptr,0); continue; } const int side=1<<std::min(down,3); for (int i=0;i<side*side;++i) { gw::Site s; s.x=(a.tile.x<<down)+i%side; s.y=(a.tile.y<<down)+i/side; s.height=100; s.dry=1; s.whole=down==0; all.push_back(s); } rules.give(a.tile,reinterpret_cast<const std::uint8_t*>(all.data()),all.size()*sizeof(gw::Site)); } };
    rules.seek(who,mid); gw::Fauna::Found at; for (int i=0;i<4000 && !rules.found(at);++i) { rules.step(mid,mid,1e6,0,ground); answer(); } if (at.kind!=who) { std::fprintf(stderr,"nobody found\n"); return 1; }
    const int W0=int(env("WIDE",960)), H0=int(env("HIGH",540)), W=W0*2, H=H0*2; const double far=arg(9,at.distance), tilt=arg(10,78)*rad; double heading=arg(11,20)*rad; double floor=0;

    struct Knot { float at[3], n[3]; }; constexpr int A=256, K=160; std::vector<Knot> knots(std::size_t(A*K)); std::vector<std::uint32_t> index; for (int k=0;k+1<K;++k) for (int a=0;a<A;++a) { const auto v=[&](int i, int j) { return std::uint32_t(i*A+j%A); }; for (auto i:{v(k,a),v(k,a+1),v(k+1,a+1),v(k,a),v(k+1,a+1),v(k+1,a)}) index.push_back(i); }
    const std::string shared=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl, lit=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { mat4 gClip; vec4 gHow; };\n"+kGroundFs, vs=shared+kGroundVs; gfx::PipelineHandle drawn; { gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=lit.c_str(); d.textureSlots=4; d.uniformSlots=3; d.label="plain"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.attrCount=2; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; drawn=dev->createPipeline(p); }
    gw::Program sky, film; if (!drawn.valid() || !sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    gfx::BufferDesc bd; bd.type=gfx::BufferType::Index; bd.size=index.size()*4; bd.data=index.data(); const auto ib=dev->createBuffer(bd);
    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,W0,H0,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); gw::AirModel am; am.rayleighPermille=930; am.rayleighHeightM=9000; am.miePermille=1200; am.mieHeightM=1500; am.ozone=true; air.init(*dev); air.set(am,R); dev->endFrame();

    double now=0; double from=arg(6,0); const double every=arg(7,1); const int count=int(arg(8,1)); int taken=0; Vec look=at.dir; const int follow=int(env("FOLLOW",-1)); std::map<int,double> deeds; const float gape=float(env("GAPE",-1)); std::vector<gw::Beast> shown;
    std::vector<double> paced;
    for (int i=0;taken<count && i<200000;++i) {
        const double dt=1/30.; now+=dt; const auto& list=rules.step(at.dir,at.dir,8,dt,ground); answer(); fetch(); for (const auto& b:list) deeds[int(b.act)]+=dt;
        if (follow>=0) { Vec best=look; double most=-1; for (const auto& b:list) if (int(b.act)==follow && (taken || follow!=int(gw::Deed::Spar) || b.gape>.5f)) { const double d=1/(1+gp::length(b.dir-look)*R); if (d>most) { most=d; best=b.dir; if (follow==int(gw::Deed::Spar)) { const Vec e=gp::normalize(gp::cross({0,1,0},b.dir)), n=gp::cross(b.dir,e); best=gp::normalize(b.dir+(n*std::cos(b.heading)+e*std::sin(b.heading))*(herd.room(b.kind).fore*b.size/R)); if (!taken) heading=b.heading+arg(11,20)*rad; } } } if (!taken && most<0 && now<1800) from=std::max(from,now+.5); look=gp::normalize(look+(best-look)*(taken ? .08 : 1.)); }
        const bool take=now>=from+every*taken; if (!take && now<arg(6,0)-3) continue;      // the feet want a few seconds before the first picture
        ground(look,floor); gw::Frame f; f.body=3; f.width=W; f.height=H; f.seconds=now; f.dt=float(dt); const Vec E=gp::normalize(gp::cross({0,1,0},look)), N=gp::cross(look,E), aim=look*(R+floor+kinds[std::size_t(who)].tall*.45), along=E*std::sin(heading)+N*std::cos(heading); f.eye=aim+look*(far*std::cos(tilt))-along*(far*std::sin(tilt));
        const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), to=gp::normalize(aim-f.eye); double under; ground(up,under); if (gp::length(f.eye)<R+under+.6) f.eye=up*(R+under+.6); f.altitude=gp::length(f.eye)-R-under; f.radius=R; f.pixels=1e6; f.unit=1; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.;
        f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-std::atan2(gp::dot(to,east),gp::dot(to,north))))*aiverse::render::quat::axisAngle({1,0,0},float(std::asin(gp::dot(to,up))))); f.camera.fovY=.62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; const double high=34*rad, side=heading+110*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(side)+north*std::cos(side))*std::cos(high));
        dev->beginFrame(W,H); herd.settling(now<from+2); if (gape>=0) { shown=list; for (auto& b:shown) b.gape=gape; } if (!std::getenv("CLEAN")) { herd.weather={9.81,env("RAIN",300),env("WET",0)}; if (gape<0) shown=list; for (auto& b:shown) b.dirt={true,{.40f,.262f,.140f},float(env("SAND",.8)),float(env("GRASS",0)),float(env("SHORE",0)),0}; } herd.show(3,gape>=0 || !std::getenv("CLEAN") ? shown : list); herd.tend(*dev,dt);
        if (!take) { air.prepare(*dev,f,gw::Lens::of(f)); sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); herd.prepare(*dev,f); dev->endFrame(); continue; }
        const auto begun=std::chrono::steady_clock::now();
        for (int k=0;k<K;++k) for (int a=0;a<A;++a) { const double t=2*gp::kPi*a/A, r=k ? .4*std::pow(1.07,k) : 0; const auto spot=[&](double dx, double dy) { const Vec d=gp::normalize(up*R+east*(r*std::cos(t)+dx)+north*(r*std::sin(t)+dy)); double h; ground(d,h); return d*(R+h); }; const Vec p=spot(0,0), n=gp::normalize(gp::cross(spot(.2,0)-p,spot(0,.2)-p)); const auto s=f.toSceneAxis(p-f.eye), m=f.toSceneAxis(n); knots[std::size_t(k*A+a)]={{s.x,s.y,s.z},{m.x,m.y,m.z}}; }
        bd={}; bd.size=knots.size()*sizeof(Knot); bd.data=knots.data(); const auto vb=dev->createBuffer(bd);
        const auto clip=f.camera.proj(float(W)/float(H),dev->info().clipDepthZeroToOne)*f.camera.view(); { const float s=float(far*1.3+10), away=400; const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,0,1}); const auto m=f.toSceneAxis(aim-f.eye); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,1,away*2,false)*v; p.m[12]-=p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z; p.m[13]-=p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z; f.sunClip=p; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],p.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(2*s/S*1.5); }
        air.prepare(*dev,f,gw::Lens::of(f)); sheets.sheets=&air; sheets.airy=true; sheets.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheets.block.eye={e.x,e.y,e.z,float(gp::length(f.eye)-R)}; sheets.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; }
        herd.prepare(*dev,f); { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); herd.shadow(*dev,f); dev->endPass(); }
        gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p); { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,0,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheets.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
        { struct { aiverse::render::mat4 clip; float how[4]; } u{clip,{1,0,0,0}}; dev->setPipeline(drawn); sun(); sheets.bind(*dev,1); dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(index.size())); } herd.opaque(*dev,f); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={2.35f,0,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass(); char name[400]; std::snprintf(name,sizeof name,"%s.%03d.jpg",argv[5],taken); dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> q) { if (w>0) stbi_write_jpg(name,w,h,4,q.data(),90); }); dev->endFrame(); dev->destroyBuffer(vb); ++taken;
        paced.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count());
    }
    std::sort(paced.begin(),paced.end()); if (paced.size()>4) std::printf("%.1f ms a picture, the middle one of %zu\n",paced[paced.size()/2],paced.size());
    static const char* kNames[]{"stand","walk","graze","look","fly","glide","run","forage","alert","shake","groom","spar","lie"}; for (const auto& [d,s]:deeds) std::printf("%s %.0f  ",kNames[d],s); std::printf("animal seconds; %d pictures, %d drawn%s%s\n",taken,herd.drawn(),dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str()); return taken ? 0 : 1;
}
