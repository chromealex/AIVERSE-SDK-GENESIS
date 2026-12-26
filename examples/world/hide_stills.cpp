// Stills of one animal of the scene (Herd.h) from any distance down to its hairs, on a headless GLES 3 context: the shaders, the coat and the light are those of the
// viewer, one map for the sun's shadow, a plain ground of one colour. Seconds a picture, so hides (Hide.h) are looked at here and not in a browser.
//   tools/world/hide_stills.py builds it and calls it; by hand:
//   genesis_hide_stills BODY OUT.jpg [METRES AROUND UP ALONG SLANT WIDTH HEIGHT]
// BODY: FOLDER/NAME, files NAME.glb, NAME.0, NAME.1, NAME.2 (width, height as 32-bit numbers, then RGBA), or systems.json#PLANET#NUMBER, a body made from the numbers of a
// planet. METRES: from the eye to the hide. AROUND: degrees from the left flank to the face. UP, ALONG: which place is looked at, shares of the height and of the length from
// the tail. SLANT: degrees between the look and the upright on the hide. In the environment: SUN=degrees of height, SIDE=degrees from the look, PHONE=1, BARE=1 without hair, LOCKS=0 without locks on a grown body, TIME=1,
// WET=0..1, SNOW=0..1, MANY=how many of them stand in rows behind and beside the first, KIN=years or 0: each of them one of its people and no copy, DIRT=mm of rain a year: dirty by its ground (src/Grime.h), with SAND, SHORE, SOAKED=0..1, AIR=degrees and RAIN=0..1: each has dressed for that, by work, age and means (src/Wardrobe.h), WHO=number of the first, GO=metres a second it walked here, STRIDE of its step in 1/25 s.
// FACE=head or FACE=eye looks at that instead, METRES is then in lengths of the head or radii of the eye; FACE=toe0 or any other bone: at its joint, METRES in lengths from the one above it; GAPE=0..1 opens the mouth, DEED=n and PHASE=0..1 is what it does (Beast.h), SECONDS=n is the time shown, RISE=degrees from which a whole body is looked down at.
// PLACE=deep stands it in dark water, where its own lights show (GLOW=how bright), PLACE=clouds among the clouds of a giant.
#include "Herd.h"
#include "Air.h"
#include "Clouds.h"
#include "Shade.h"
#include "Descended.h"
#include "Dwellers.h"
#include "Made.h"
#include "../planet/Imagine.h"
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; using gw::Vec; using aiverse::render::float3;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}
static std::string slurp(const std::string& p) { std::ifstream in(p,std::ios::binary); return {std::istreambuf_iterator<char>(in),{}}; }
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y+uZ.xyz), L, T; float mu=aTo.y;
  if(uLens.z>1.5){ float h=d.y*.5+.5; vec2 q=d.xz/max(abs(d.y)+.25,.05); float w=sin(q.x*3.+sin(q.y*2.3)*1.7)*sin(q.y*4.1+sin(q.x*1.9))*.5+.5; o=vec4(rtsEncodeScene(mix(vec3(.105,.062,.036),mix(vec3(.30,.215,.145),vec3(.42,.35,.27),smoothstep(.5,.95,h)),smoothstep(.12,.55,h))*(.86+.28*w)),1.); return; }
  if(uLens.z>.5){ float g=smoothstep(.02,-.35,d.y); o=vec4(rtsEncodeScene(mix(vec3(.0022,.0052,.0085)*(1.+1.5*max(d.y,0.)),vec3(.0055,.0070,.0080),g)),1.); return; } if(d.y<-.02){ o=vec4(rtsEncodeScene(vec3(.30,.24,.15)*(airSun(length(aEye.xyz),mu)*mu+airSky(mu))*.31831),1.); return; } airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*uGain.x*(uGain.y>0. ? vec3(.62,.92,1.12) : vec3(1.))); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"genesis_hide_stills BODY OUT.jpg [METRES AROUND UP ALONG SLANT WIDTH HEIGHT]\n"); return 2; }
    const auto env=[](const char* n, double other) { const char* e=std::getenv(n); return e ? std::atof(e) : other; }; const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const std::string body=argv[1]; std::string glb, folk, name=body.substr(body.rfind('/')+1);      // folk: how a people differs, in the words of src/Selves.h; beside a body of files it stands in NAME.folk
    struct Sheet { int w=0, h=0; std::vector<std::uint8_t> rgba; } sheets[3]; const bool phone=std::getenv("PHONE");
    if (const auto cut=body.find('#');cut!=std::string::npos) {
        const auto next=body.find('#',cut+1); const std::string told=slurp(body.substr(0,cut)), planet=body.substr(cut+1,next-cut-1); const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
        for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const std::string own=object(told.find('{',at)); const gp::Json j(own); if (j.word("name")!=planet) continue;
            gw::made::List l; if (!gw::made::read(j,l.in)) break; if (const char* grown=std::getenv("GROWN")) { const auto k=gw::made::lineage(l.in,grown[0]=='f' || std::getenv("FOLK")); const auto& kinds=grown[0]=='w' ? k.wet : k.kinds; const int n=std::atoi(body.c_str()+next+1); if (n<0 || n>=int(kinds.size())) { for (std::size_t q=0;q<kinds.size();++q) { const auto& b=kinds[q].body; const auto hex=[](const std::array<double,3>& c) { const auto t=[](double v) { return int(std::lround(255*std::pow(std::clamp(v,0.,1.),1/2.2))); }; return t(c[0])<<16|t(c[1])<<8|t(c[2]); }; std::printf("%zu %s, %.3g kg, %.2f m, cover %d, %s, legs %d, back %06x belly %06x marks %06x sign %06x\n",q,kinds[q].place.name,b.mass,b.length,int(b.coats[0].cover),b.life.warm>.3 ? "warm" : "cold",kinds[q].legs,hex(b.colour),hex(b.belly),hex(b.colour2),hex(b.sign)); } return 0; }
                folk=kinds[std::size_t(n)].selves; auto w=grown[0]=='w' ? gw::made::grown(kinds[std::size_t(n)].body,k.world,phone ? 512 : 1024) : gw::made::whole(k,n,phone ? 512 : 1024); glb=w.glb; name="made"; sheets[0]={w.skin.size,w.skin.size,w.skin.colour}; sheets[1]={w.skin.size,w.skin.size,w.skin.normal}; sheets[2]={w.skin.size,w.skin.size,w.skin.orm}; break; } /* kinds that grew (Descended.h): GROWN=1 of the land, GROWN=f with their people first, GROWN=w of the water */ l.kinds=gw::made::kinds(l.in); const int i=std::atoi(body.c_str()+next+1); if (i<0) { for (std::size_t k=0;k<l.kinds.size();++k) { const auto& s=l.kinds[k]; const auto& g=s.genome; const auto hex=[](aiverse::genesis::creature::V c) { const auto b=[](double v) { return int(std::lround(255*std::pow(std::clamp(v,0.,1.),1/2.2))); }; return b(c.x)<<16|b(c.y)<<8|b(c.z); };
                std::printf("%zu %s, cover %d, %.2f m, coat %.2f m, wool %.2f, back %06x belly %06x marks %06x%s\n",k,s.called.empty() ? s.name.c_str() : s.called[0],int(g.cover),g.trunk,g.coat,g.wool,hex(g.base),hex(g.belly),hex(g.mark),g.winter>0 ? ", white in winter" : ""); } return 0; }
            auto w=gw::made::whole(l,i,phone ? 512 : 1024); glb=w.glb; name="made"; sheets[0]={w.skin.size,w.skin.size,w.skin.colour}; sheets[1]={w.skin.size,w.skin.size,w.skin.normal}; sheets[2]={w.skin.size,w.skin.size,w.skin.orm}; break; }
    } else { glb=slurp(body+".glb"); folk=slurp(body+".folk"); for (int i=0;i<3;++i) { const auto q=slurp(body+"."+std::to_string(i)); if (q.size()<8) continue; std::memcpy(&sheets[i].w,q.data(),4); std::memcpy(&sheets[i].h,q.data()+4,4); sheets[i].rgba.assign(q.begin()+8,q.end()); } }
    if (glb.empty()) { std::fprintf(stderr,"no such body\n"); return 1; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }

    // Where the look meets the hide, by the mesh at rest.
    const double rad=gp::kPi/180; double metres=arg(3,3); const double around=arg(4,0)*rad, slant=arg(7,20)*rad; Vec at{0,1,0}, out{1,0,0}; double top=0;
    { std::vector<std::string> w; const auto m=aiverse::render::loadGltf("a.glb",glb,[](const std::string&, std::string&) { return false; },&w); Vec lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; const auto v=[&](std::uint32_t i) { const auto& p=m->vertices[i].pos; return Vec{p.x,p.y,p.z}; };
      for (const auto& p:m->meshes[0].primitives) for (std::uint32_t i=0;i<p.vertexCount;++i) { const Vec q=v(p.firstVertex+i); lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)}; hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)}; }
      top=hi.y; const Vec aim{0,lo.y+(hi.y-lo.y)*arg(5,.62),lo.z+(hi.z-lo.z)*arg(6,.5)}, d{std::cos(around),0,std::sin(around)}; double best=-1e9;
      for (const auto& p:m->meshes[0].primitives) if (m->materials[std::size_t(p.material)].name=="skin") for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { const Vec a=v(m->indices[p.firstIndex+i]), b=v(m->indices[p.firstIndex+i+1])-a, c=v(m->indices[p.firstIndex+i+2])-a, n=gp::cross(b,c); const double k=gp::dot(n,d); if (std::fabs(k)<1e-14) continue;
          const double t=gp::dot(a-aim,n)/k; const Vec q=aim+d*t-a; const double bb=gp::dot(b,b), bc=gp::dot(b,c), cc=gp::dot(c,c), qb=gp::dot(q,b), qc=gp::dot(q,c), D=bb*cc-bc*bc, s=(cc*qb-bc*qc)/D, r=(bb*qc-bc*qb)/D; if (s>=0 && r>=0 && s+r<=1 && t>best) { best=t; at=aim+d*t; out=gp::normalize(n)*(k>0 ? 1. : -1.); } }
      if (best<-1e8) at=aim; if (metres>1) out=gp::normalize(d+Vec{0,std::tan(env("RISE",0)*rad),0});
      if (const char* what=std::getenv("FACE")) {      // the left eye, and the skull before the joint of the head
          Vec a{1e9,1e9,1e9}, b{-1e9,-1e9,-1e9}, tip{0,0,-1e9}; bool any=false, over=false; for (const auto& p:m->meshes[0].primitives) for (std::uint32_t i=0;i<p.vertexCount;++i) { const Vec q=v(p.firstVertex+i); if (q.z>tip.z) tip=q; if (m->materials[std::size_t(p.material)].name!="eye" || over) continue; if (q.x<=0) { over=any; continue; } any=true; a={std::min(a.x,q.x),std::min(a.y,q.y),std::min(a.z,q.z)}; b={std::max(b.x,q.x),std::max(b.y,q.y),std::max(b.z,q.z)}; }
          aiverse::render::Pose rest; aiverse::render::bindPose(*m,rest); std::vector<aiverse::render::mat4> world; aiverse::render::worldMatrices(*m,rest,world); Vec neck=tip; for (std::size_t i=0;i<m->nodes.size();++i) if (m->nodes[i].name=="head") neck={0,world[i].at(1,3),world[i].at(2,3)};
          const auto bone=std::find_if(m->nodes.begin(),m->nodes.end(),[&](const auto& n) { return n.name==what; });
          const bool eye=std::string(what)=="eye" && any; if (std::string(what)=="look" && any) { const Vec e=(a+b)*.5; at=Vec{0,neck.y+(e.y-neck.y)*.92,e.z*.6+neck.z*.4}; metres*=gp::length(e-neck); out=d; } else { at=eye ? (a+b)*.5 : Vec{0,(neck.y+tip.y)*.5,neck.z+(tip.z-neck.z)*.55}; if (bone!=m->nodes.end() && bone->parent>=0 && std::string(what)!="head") { const auto spot=[&](std::size_t i) { return Vec{world[i].at(0,3),world[i].at(1,3),world[i].at(2,3)}; }; at=spot(std::size_t(bone-m->nodes.begin())); metres*=gp::length(at-spot(std::size_t(bone->parent))); } else metres*=eye ? (b.y-a.y)*.5 : gp::length(tip-neck); out=gp::normalize(d+Vec{0,arg(5,.62)-.5,0}); }
          if (std::getenv("POSED")) for (const auto& c:m->clips) if (c.name=="Idle") for (std::size_t h=0;h<m->nodes.size();++h) if (m->nodes[h].name==(m->nodes.end()==bone || std::string(what)=="look" ? "head" : std::string(what))) {      // and where standing about carries it
              const double ph=env("SECONDS",11)/std::max(.05,double(c.duration))+.37; aiverse::render::Pose p=rest; aiverse::render::sampleClip(c,float((ph-std::floor(ph))*double(c.duration)),p); std::vector<aiverse::render::mat4> now; aiverse::render::worldMatrices(*m,p,now); const auto carry=[&](Vec q, double w) { const auto &A=world[h], &B=now[h]; Vec o{}; double l[3], r[3]; const double g[3]={q.x-w*A.at(0,3),q.y-w*A.at(1,3),q.z-w*A.at(2,3)}; for (int i=0;i<3;++i) l[i]=A.at(0,i)*g[0]+A.at(1,i)*g[1]+A.at(2,i)*g[2]; for (int i=0;i<3;++i) r[i]=B.at(i,0)*l[0]+B.at(i,1)*l[1]+B.at(i,2)*l[2]+w*B.at(i,3); o={r[0],r[1],r[2]}; return o; };
              at=carry(at,1); out=carry(out,0); out.y=out.y*.5; out=gp::normalize(out); } } }
    const Vec side=gp::normalize(gp::cross({0,1,0},out)), from=gp::normalize(out*std::cos(slant)+gp::normalize(side+Vec{0,.35,0})*std::sin(slant));

    // The animal stands at the pole of the axes, its face to the north; its own x, y, z are three of the body's directions.
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const int W=int(arg(8,960)), H=int(arg(9,600)); constexpr double R=6.371e6; const Vec up=gp::normalize(Vec{.3,.5,.4}); gw::Beast one; one.dir=up; const Vec east=gp::normalize(gp::cross({0,1,0},up)), north=gp::cross(up,east), left=gp::cross(up,north);
    const auto place=[&](Vec p) { return up*(R+p.y)+left*p.x+north*p.z; }; gw::Frame f; f.body=3; f.width=W; f.height=H; f.radius=R; f.eye=place(at+from*metres); f.altitude=std::max(.05,gp::length(f.eye)-R); f.pixels=1e6; f.unit=std::max(metres/12,.0008); f.seconds=env("SECONDS",11); f.dt=.05f;
    f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; const Vec look=gp::normalize(place(at)-f.eye); const double pitch=std::asin(gp::dot(look,up)), turned=std::atan2(gp::dot(look,east),gp::dot(look,north));
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-turned))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=.62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double high=env("SUN",40)*rad, beside=turned+gp::kPi+env("SIDE",55)*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(beside)+north*std::cos(beside))*std::cos(high));

    dev->beginFrame(W,H); gw::CloudAir air; const auto lens=gw::Lens::of(f); air.init(*dev); air.set(gw::AirModel{},R); air.prepare(*dev,f,lens); gw::Air sheetsOfAir; sheetsOfAir.sheets=&air; sheetsOfAir.airy=true; sheetsOfAir.block=air.block(); { const auto e=f.toSceneAxis(f.eye); sheetsOfAir.block.eye={e.x,e.y,e.z,float(f.altitude)}; sheetsOfAir.block.to={f.sun.x,f.sun.y,f.sun.z,.0046f}; sheetsOfAir.block.fall.y=float(env("WET",0)); sheetsOfAir.block.fall.z=float(env("SNOW",0)); }
    const auto clip=f.camera.proj(float(W)/float(H),dev->info().clipDepthZeroToOne)*f.camera.view(); const double wide=std::min(metres*1.5,2.5+top); constexpr int S=2048;
    { const float s=float(wide/f.unit), away=float(20/f.unit); const auto v=aiverse::render::mat4::lookAt(f.sun*away,{0,0,0},{0,1,0}); const auto m=f.toScene(place(at)); auto p=aiverse::render::mat4::ortho(-s,s,-s,s,away*.01f,away*2,false)*v; p.m[12]-=p.m[0]*m.x+p.m[4]*m.y+p.m[8]*m.z; p.m[13]-=p.m[1]*m.x+p.m[5]*m.y+p.m[9]*m.z; f.sunClip=p; }
    const auto depth=[&](int w, int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); }; const auto shade=depth(S,S);
    std::array<float,116> frame{}; std::memcpy(&frame[0],clip.m,64); std::memcpy(&frame[16],f.sunClip.m,64); frame[73]=.5f; frame[74]=.5f; frame[77]=1; frame[79]=float(wide*2/S*1.5/f.unit);

    gw::Herd herd({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& g, int n) { sheetsOfAir.bind(g,n); },phone},[&] { dev->setTexture(0,shade); dev->setUniforms(1,frame.data(),sizeof frame); },gw::kShadowGlsl,[](int, Vec, double& h) { h=0; return true; });
    if (!herd.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
    herd.shag(env("LOCKS",1)>0);
    if (std::getenv("DIRT")) { herd.weather={9.81,env("DIRT",300),env("SOAKED",0)}; herd.weather.land={true,{.40f,.262f,.140f},float(env("SAND",.9)),0,float(env("SHORE",0)),0,3}; }
    if (std::getenv("BARE")) name="bare"; const int kind=herd.kind(*dev,name,glb,1); if (kind<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; } for (int i=0;i<3;++i) if (sheets[i].w && !herd.picture(*dev,kind,i,sheets[i].w,sheets[i].h,sheets[i].rgba.data())) { std::fprintf(stderr,"picture %d\n",i); return 1; }
    one.id=1; one.kind=kind; one.size=float(env("SIZE",1)); one.gape=float(env("GAPE",0)); one.act=one.was=gw::Deed(int(env("DEED",0))); one.phase=env("PHASE",0); herd.settling(true); if (std::getenv("SNOW")) herd.snow=[&](Vec) { return env("SNOW",0); }; 
    namespace selves=aiverse::genesis::selves; selves::People kin; kin.seed=7; selves::grow(kin); if (!folk.empty()) selves::read(folk,kin); const char* wear=std::getenv("KIN");      // each a self of its own (src/Selves.h): KIN=age of all of them, KIN=0 the ages of a village; five to a house
    const auto own=[&](gw::Beast& b, int i) { if (!wear) return; const auto key=gw::Dwellers::key(std::uint32_t(i)+900); const double years=std::atof(wear)>0 ? std::atof(wear) : i%5<2 ? std::max(selves::Ages(kin).of(key),kin.grownYears) : folk.empty() ? std::max(selves::Ages(kin).of(key),14.) : selves::Ages(kin).of(key); b.self=selves::self(kin,{key,std::uint64_t(i/5+1)*977,1,.4+.1*(i%5),1+double(i%3)},years); b.size=b.self.size; const auto c=gw::Dwellers::clothes(std::uint32_t(i/5+1),std::uint32_t(i+1)); for (int k=0;k<3;++k) b.tint[k]=float(c[std::size_t(k)]);
        if (std::getenv("AIR")) { b.need={true,float(env("AIR",15)),float(env("RAIN",0)),float(std::array{.1,.4,.6,.7,1.}[std::size_t(gw::Dwellers::dice(std::uint32_t(i),7)*5)]),float(years/kin.lifeYears),float(gw::wardrobe::means(gw::Dwellers::dice(std::uint32_t(i/2),8),gw::wardrobe::kGardens)),false,std::uint32_t(i/2+1),std::uint32_t(i+1)}; } };
    own(one,int(env("WHO",0))); std::vector<gw::Beast> all{one}; { const auto b=herd.room(kind).calm.around*2.1; for (int i=1;i<int(env("MANY",1));++i) { auto o=one; const int row=(i+2)/3, place_=(i+2)%3-1; const double x=b*.62*place_+.3*b*(row%2), z=b*row; const double back=std::atan2(from.z,from.x); o.id=std::uint32_t(i+1); o.size=float(i%4==3 ? .62 : .93+.015*(i%9)); own(o,i); o.heading=.5*std::sin(i*2.4); o.dir=gp::normalize(place(Vec{-std::cos(back)*z-std::sin(back)*x,0,-std::sin(back)*z+std::cos(back)*x})); all.push_back(o); } } for (int i=0;i<4000 && (herd.busy() || i<40);++i) { herd.show(3,all); herd.tend(*dev,.05); herd.prepare(*dev,f); }      // it comes, turns into its fine form and its hair grows
    if (const double go=env("GO",0);go!=0) for (int i=25;i>=0;--i) { all[0].dir=gp::normalize(place(Vec{0,0,-go*.04*i})); all[0].phase=float(env("PHASE",0)-i*env("STRIDE",.03)); all[0].phase-=std::floor(all[0].phase); f.seconds+=.04; herd.show(3,all); herd.prepare(*dev,f); }      // it came here by itself: what hangs on it lags behind

    const auto color=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,W,H,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(W,H); gw::Program sky, film;
    if (!sky.init(*dev,"sky",{gw::airGlsl(1)+kSkyFs,4,3}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    { gfx::PassDesc p; p.depthTarget=shade; dev->beginPass(p); herd.shadow(*dev,f); dev->endPass(); }
    const std::string stood=std::getenv("PLACE") ? std::getenv("PLACE") : ""; const float where=stood=="deep" ? 1.f : stood=="clouds" ? 2.f : 0.f; if (where==2) herd.bounce={1.5f,1.35f,1.15f}; if (where==1) herd.life={float(env("GLOW",1.2)),0,float(f.seconds),0};
    std::vector<std::uint8_t> pixels; const auto draw=[&] { gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; dev->beginPass(p);
        { const float ty=std::tan(f.camera.fovY*.5f), tx=ty*float(W)/float(H); const auto v=f.camera.view(); const float u[16]={tx,ty,where,0,v.at(0,0),v.at(0,1),v.at(0,2),0,v.at(1,0),v.at(1,1),v.at(1,2),0,-v.at(2,0),-v.at(2,1),-v.at(2,2),0}; sky.use(*dev); sheetsOfAir.bind(*dev,1); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
        herd.opaque(*dev,f); herd.blend(*dev,f); dev->endPass();
        p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); const float gain[4]={float(env("GAIN",2.35)),where==1 ? 1.f : 0.f,0,0}; dev->setUniforms(0,gain,sizeof gain); dev->draw(3); dev->endPass(); dev->captureTexture(shot,[&](int,int,std::vector<std::uint8_t> q) { pixels=std::move(q); }); };
    draw(); if (std::getenv("TIME")) { const auto t=std::chrono::steady_clock::now(); for (int i=0;i<3;++i) draw(); std::printf("%.0f ms a frame on this processor\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()/3); }
    dev->endFrame(); const bool saved=!pixels.empty() && stbi_write_jpg(argv[2],W,H,4,pixels.data(),93);
    std::printf("%s from %.3f m%s%s\n",argv[2],metres,dev->lastError().empty() ? "" : ", ",std::string(dev->lastError()).c_str()); return saved ? 0 : 1;
}
