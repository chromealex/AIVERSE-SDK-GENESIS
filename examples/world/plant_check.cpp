// One tree close up, without a planet: bark, leaves and the twigs of Twigs.h at any distance, on a headless GLES 3 context.
//   genesis_plant_check PLANTS OUT.jpg MODEL HEIGHT CROWN X Y Z HEADING PITCH SUN_HEADING SUN_ELEVATION [WIDTH HEIGHT LENS_DEG]
// PLANTS: as for forest_check.cpp, with twigs/. X Y Z: the eye from the foot of the trunk, metres, Y up; heading 0 looks along -Z.
// HUE=.15: the hue of the leaf (planet::Kind); a birch is white with it. FAR=1: only cards and pictures, to compare.
// CUT=1: the near plane follows the ground alone, plants beside the lens are cut. NEAR=.7: at this share of the way to the nearest plant,
// NEAR=-1: at 2 mm; the two pictures are the same, or brush() says too much.
// MODEL flora:SET:N: plant N of a set of examples/flora/Samples*.h (wood, leaf, flesh or world), grown on the spot; SIDE=1024: pixels of its atlas. LIFE=1: at night, living light.
// MODEL herb:FILE.json#ID:N: plant N of the herbarium of a planet in such a list, as the scene has it; HEIGHT 0: as high and wide as it grows.
// TREAD=1: a foot stood on the plant two seconds ago; TREAD=2: a trunk with a belly at 0.4 m is over it; on a meadow two rows of steps from left to right, the last of them now. TREAD_AGE=20: seconds since.
// HERD=BODY.glb,SPEED[,PLANT.glb]: on a meadow, a body of the scene walks from left to right for eight seconds and stops being drawn at the foot, through grass and,
// if given, a row of rooted plants. Beside each NAME.glb (unpacked) lie its pictures as NAME.png, NAME.n.png, NAME.m.png. STEP=.5: seconds the still is taken later. UNTROD=1: nothing gives way, to compare.
// MODEL field: ferns, horsetails and flowers as Meadow.h strews them over the field of the triceratops (planet/Vale.h).
// MODEL grass, straw, lawn, sedge or ferns: a meadow of them in place of the tree; HEIGHT is the share of dry ones 0..1, CROWN how thick it stands 0..1.
#include "Forest.h"
#include "Trample.h"
#include "Grass.h"
#include "Grown.h"
#include "Herd.h"
#include "../flora/SamplesWood.h"
#include "../flora/SamplesLeaf.h"
#include "../flora/SamplesFlesh.h"
#include "../flora/SamplesWorld.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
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
static std::string file(const std::string& path) { std::ifstream in(path,std::ios::binary); return {std::istreambuf_iterator<char>(in),{}}; }
struct Image { int w=0, h=0; std::uint8_t* p=nullptr; explicit Image(const std::string& path) { int n; p=stbi_load(path.c_str(),&w,&h,&n,4); } ~Image() { stbi_image_free(p); } Image(const Image&)=delete; gp::Picture view() const { return {w,h,p}; } };

/// A plant grown on the spot, with its four pictures, for a forest that asks for it by `name`.
static bool grow(gfx::Device& dev, gw::Forest& forest, const std::string& name, const std::unique_ptr<gw::Grown>& p) {
    if (!p) return false; for (int k=1;k<gw::Grown::kParts;++k) forest.picture(dev,gw::pictureOf(name,k),{p->side(k),p->side(k),p->part(k)},k>2);
    return forest.model(dev,name,{p->bin,gw::pictureOf(name,1),gw::pictureOf(name,2),gw::pictureOf(name,3),gw::pictureOf(name,4)});
}
/// The object under "numbers" of the planet with this id in a list of systems, with plants grown on the spot.
static std::string numbersOf(const std::string& list, const std::string& id) {
    auto i=list.find("\"id\":\""+id+"\""); if (i==std::string::npos || (i=list.find("\"numbers\"",i))==std::string::npos) return {}; i=list.find('{',i);
    int deep=0; bool word=false; for (auto k=i;k<list.size();++k) { const char c=list[k]; if (word) { if (c=='\\') ++k; else if (c=='"') word=false; } else if (c=='"') word=true; else if (c=='{') ++deep; else if (c=='}' && !--deep) return list.substr(i,k+1-i); } return {};
}
static const char* kFloorVs=R"(
layout(location=0) in vec3 a_at; out vec3 vP;
void main(){ vP=a_at+d_form.xyz; vec3 s=toScene(vP); gl_Position=w_clip*vec4(d_view.x>.5?s:place(s),1.); }
)";
static const char* kFloorFs=R"(
in vec3 vP; layout(location=0) out vec4 o;
void main(){ vec3 up=w_up.xyz, S=airSun(length(vP+w_eye.xyz),dot(up,w_sun.xyz)); vec2 g=(vP+w_eye.xyz).xz; float n=fract(sin(dot(floor(g*40.),vec2(12.9,78.2)))*43758.5);
  vec3 c=vec3(.23,.12,.06)*(.8+.4*n), H, T; vec3 L=c*(S*max(dot(up,w_sun.xyz),0.)*sunShade(toScene(vP),toScene(up)/w_turn[0].w)+airSky(dot(up,w_sun.xyz)))*.31831; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz), L, T; airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.25/vec2(textureSize(tex0,0))*2.; for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)-.5)).rgb*2.35)*.25; c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";
static const char* kShade=R"(
uniform highp sampler2DShadow tex0; layout(std140) uniform U1 { mat4 uSun; };
float sunShade(vec3 p,vec3 n){ vec3 q=(uSun*vec4(p+n*uSun[3][3]*0.,1.)).xyz*.5+.5; vec2 e=abs(q.xy-.5); float edge=max(e.x,e.y); if(edge>=.5||q.z>=1.) return 1.; float s=0.; vec2 t=1.2/vec2(textureSize(tex0,0));
  for(int i=0;i<4;i++) s+=texture(tex0,vec3(q.xy+(vec2(i&1,i>>1)*2.-1.)*t*.5,q.z-.0004)); return mix(s*.25,1.,smoothstep(.42,.5,edge)); }
)";
// The same for the shaders that take the frame of the engine.
static const char* kFrameShade=R"(
uniform highp sampler2DShadow tex0;
float sunShade(vec3 p,vec3 n){ vec3 q=(u_lightViewProj*vec4(p,1.)).xyz*.5+.5; vec2 e=abs(q.xy-.5); if(max(e.x,e.y)>=.5||q.z>=1.) return 1.; float s=0.; vec2 t=1.2/vec2(textureSize(tex0,0));
  for(int i=0;i<4;i++) s+=texture(tex0,vec3(q.xy+(vec2(i&1,i>>1)*2.-1.)*t*.5,q.z-.0004)); return s*.25; }
float torchShade(vec3 p,vec3 n){ return 1.; }
vec3 torchOn(vec3 p,vec3 n,vec3 up,float metre){ return vec3(0.); }
)";

/// The even ground of a field before the first grasses, for Meadow::grow().
struct Even final : gp::Surface {
    double radius() const override { return 6.4e6; }
    double height(Vec, double) const override { return 0; }
    double sea() const override { return -1e9; }
    bool ferns() const override { return true; }
    void fill(const gp::Tile&, int n, double* h, gp::Cover* c) const override { const int all=(n+3)*(n+3); std::fill(h,h+all,0.); if (c) for (int i=0;i<all;++i) { c[i]={}; c[i].grass=255; c[i].color[0]=57; c[i].color[1]=72; c[i].color[2]=39; } }
};

int main(int argc, char** argv) {
    if (argc<13) { std::fprintf(stderr,"genesis_plant_check PLANTS OUT.jpg MODEL HEIGHT CROWN X Y Z HEADING PITCH SUN_HEADING SUN_ELEVATION [WIDTH HEIGHT LENS_DEG]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const auto num=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const std::string plants=std::string(argv[1])+"/", name=argv[3]; const double rad=gp::kPi/180, R=6.4e6; double H=num(4,9), W=num(5,2); std::unique_ptr<gw::Grown> herb; const bool herbal=name.starts_with("herb:");
    if (herbal) { const auto cut=name.find('#'), end=name.rfind(':'); const gp::Json j(numbersOf(file(name.substr(5,cut-5)),name.substr(cut+1,end-cut-1))); const auto all=gp::herbs(j); const auto n=std::size_t(std::atoi(name.c_str()+end+1)); if (n>=all.size()) { std::fprintf(stderr,"no plant %s\n",name.c_str()); return 1; }
        herb=gw::grown(j,int(n),std::getenv("SIDE") ? std::atoi(std::getenv("SIDE")) : 1024,3); if (H<=0) { H=all[n].tallM; W=all[n].wideM*.5; } std::printf("%s: %.2f m high, crown %.2f m, trunk %.2f m, bark %d, tile %.2f m\n",all[n].name.c_str(),H,W,all[n].genome.wood.radius,int(all[n].genome.rind.kind),all[n].genome.rind.tile); }
    gw::ForestPlan plan; plan.wood.heightM=H; plan.wood.crownM=12; plan.wood.kinds={{.model=name,.hue=std::getenv("HUE") ? std::atof(std::getenv("HUE")) : 0}}; const float leaf[3]={.022f,.077f,.010f}; std::copy(leaf,leaf+3,plan.leaf);
    const Vec up=gp::direction(20,30), foot=up*R, north=gp::normalize(Vec{0,1,0}-up*up.y), east=gp::cross(north,up);
    gw::Frame f; f.width=int(num(13,1200)); f.height=int(num(14,750)); f.radius=R; f.pixels=1e6; f.seconds=100; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    gw::AirModel gas; gas.rayleighPermille=1000; gas.rayleighHeightM=8000; gas.miePermille=1000; gas.mieHeightM=1200; gas.ozone=true;
    const double sh=num(11,40)*rad, se=num(12,50)*rad; f.sun=f.toSceneAxis(up*std::sin(se)+(east*std::sin(sh)+north*std::cos(sh))*std::cos(se)); for (int i=0;i<3;++i) f.sunColor={1,1,1};
    f.camera.fovY=float(num(15,45)*rad); f.camera.zNear=.002f; f.camera.zFar=gw::kFar;
    const auto look=[&](Vec eye, double heading, double pitch) { f.eye=eye; f.altitude=std::max(gp::dot(eye-foot,up),.02);
        f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading*rad))*aiverse::render::quat::axisAngle({1,0,0},float(pitch*rad))); };
    look(foot+east*num(6,1)+up*num(7,1.7)+north*-num(8,0),num(9,0),num(10,0));

    const bool meadow=name=="grass" || name=="straw" || name=="lawn" || name=="sedge" || name=="ferns" || name=="field"; const double half=meadow ? 3 : 8; const int side=4096; gw::mat4 sunView;
    { const float s=float(half), far=60; sunView=gw::mat4::ortho(-s,s,-s,s,1.f,far*2,false)*gw::mat4::lookAt(f.sun*far,{0,0,0},{0,0,1}); f.sunClip=sunView; }
    gfx::TextureDesc sd; sd.width=sd.height=side; sd.format=gfx::PixelFormat::Depth; sd.renderTarget=true; sd.compare=true; const auto shadowMap=dev->createTexture(sd);
    gw::ForestLight light; light.shade=kShade; light.bind=[&](gfx::Device& d, int) { d.setTexture(0,shadowMap); d.setUniforms(1,sunView.m,sizeof sunView.m); };
    dev->beginFrame(f.width,f.height); gw::ForestQuality quality; if (std::getenv("FAR")) quality.leaves=0; gw::Forest forest(light,quality); forest.instant(true); forest.shadowReach(half);
    if (!forest.init(*dev)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    if (herbal) { plan.wood.own=true; if (!grow(*dev,forest,name,herb)) { std::fprintf(stderr,"no plant %s: %s\n",name.c_str(),forest.error().c_str()); return 1; }
    } else if (name.starts_with("flora:")) {
        const auto cut=name.find(':',6); const std::string set=name.substr(6,cut-6); const auto all=set=="wood" ? genesis::florist::samplesWood() : set=="leaf" ? genesis::florist::samplesLeaf() : set=="flesh" ? genesis::florist::samplesFlesh() : genesis::florist::samplesWorld(set); const auto n=std::size_t(std::atoi(name.c_str()+cut+1));
        plan.wood.own=true; if (n>=all.size() || !grow(*dev,forest,name,gw::grown(all[n],std::getenv("SIDE") ? std::atoi(std::getenv("SIDE")) : 1024,3))) { std::fprintf(stderr,"no plant %s: %s\n",name.c_str(),forest.error().c_str()); return 1; }
    } else if (!meadow) {
        const std::string raw=file(plants+name+".bin"), list=file(plants+"plants.json"); const auto at=list.find("\""+name+"\":"); int n=0; char* bin=stbi_zlib_decode_malloc(raw.data(),int(raw.size()),&n);
        const auto part=[&](const std::string& key) { const auto i=list.find("\""+key+"\": \"",at)+key.size()+5; return list.substr(i,list.find('"',i)-i); };
        const std::string p[3]={part("leaves"),part("relief"),part("bark")};
        for (int i=0;i<3;++i) { Image a(plants+p[i]+".png"); if (!a.p) { std::fprintf(stderr,"no picture %s\n",p[i].c_str()); return 1; } forest.picture(*dev,p[i],a.view(),i==2); }
        if (!bin || !forest.model(*dev,name,{{bin,std::size_t(n)},p[0],p[1],p[2]})) { std::fprintf(stderr,"no model %s: %s\n",name.c_str(),forest.error().c_str()); return 1; }
        std::free(bin);
    }
    if (meadow) plan.wood.kinds={};
    if (!forest.add(0,plan)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    // What walked here, second by second as the scene would tell it.
    const int trod=std::getenv("TREAD") ? std::atoi(std::getenv("TREAD")) : 0; gw::Trample steps; const double since=std::getenv("TREAD_AGE") ? std::atof(std::getenv("TREAD_AGE")) : 2;
    if (trod) {
        if (meadow) for (int i=0;i<14;++i) { steps.step(0,f.seconds-since-(13-i)*.5); steps.foot(std::uint64_t(i),foot+east*((i-9)*.33)+north*(i%2 ? .22 : -.22),east,.13,1); }
        else if (trod==1) { steps.step(0,f.seconds-since); steps.foot(1,foot+east*-.05,east,.16,1); }
        if (trod==2) { steps.step(0,f.seconds-.01); steps.trunk(foot+north*.1,east,.8,.3,.4,1.2); }
        steps.step(0,f.seconds);
        forest.trample=&steps; }
    // The one tree has the size asked for, as a tree of a town has: metres in `keep` and `age`.
    const auto plant=[&] { std::vector<gw::Want> wants; bool stands=false;
        for (;;) { forest.prepare(*dev,f); wants.clear(); forest.wants(wants); if (wants.empty()) break;
            for (const auto& q:wants) { double a, b; const int face=gp::faceOf(up,a,b); const double k=std::ldexp(1.0,q.tile.level); const bool here=!stands && q.tile.face==face && q.tile.level>=gp::woodLevel(R,plan.wood) && q.tile.x==int((a+1)/2*k) && q.tile.y==int((b+1)/2*k);
                std::vector<std::uint8_t> bytes; if (here) { stands=true; const double m[3]={foot.x,foot.y,foot.z}; const gp::Tree t=trod ? gp::Tree{0,0,0,.37f,float(gp::aged(2,.5)),0,1,0} : gp::Tree{0,0,0,.37f,float(W/10),0,float(10+H),0}; bytes.resize(sizeof m+sizeof t); std::memcpy(bytes.data(),m,sizeof m); std::memcpy(bytes.data()+sizeof m,&t,sizeof t); }
                forest.give(*dev,0,q.tile,bytes.data(),bytes.size()); } } };
    if (meadow) forest.prepare(*dev,f); else plant();
    // Small pieces at the foot, as the ground of the scene has them: a plane of two triangles loses its depth beside a lens at 2 mm.
    std::vector<double> line{0}; for (double w=.05, x=w; x<45; w=std::max(w,x*.12), x+=w) { line.push_back(x); line.push_back(-x); } std::sort(line.begin(),line.end());
    std::vector<float> floor; for (std::size_t i=0;i+1<line.size();++i) for (std::size_t j=0;j+1<line.size();++j) for (const auto& [a,b]:{std::pair{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}}) { const Vec q=east*line[i+std::size_t(a)]+north*line[j+std::size_t(b)]; floor.insert(floor.end(),{float(q.x),float(q.y),float(q.z)}); }
    gfx::BufferDesc fb; fb.size=floor.size()*4; fb.data=floor.data(); const auto plane=dev->createBuffer(fb);
    const std::string vs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+kFloorVs, fs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+gw::CloudAir::glsl(5)+kShade+kFloorFs;
    gfx::ShaderDesc gd; gd.glslVertex=vs.c_str(); gd.glslFragment=fs.c_str(); gd.textureSlots=8; gd.uniformSlots=5; gd.label="floor"; const auto shader=dev->createShader(gd);
    gfx::PipelineDesc pd; pd.shader=shader; pd.stride=12; pd.attrCount=1; pd.attrs[0]={0,gfx::VertexFormat::Float3,0}; pd.cull=gfx::CullMode::None; pd.indexType=gfx::IndexType::None; const auto pipe=dev->createPipeline(pd);
    gw::Program sky, film; if (!pipe.valid() || !sky.init(*dev,"sky",{gw::CloudAir::glsl(5)+kSkyFs,8,3,{gfx::PixelFormat::RGBA8}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    gw::CloudAir air; const auto lens=gw::Lens::of(f); air.init(*dev); air.set(gas,R); air.prepare(*dev,f,lens); gw::Air lit; lit.sheets=&air; lit.block=air.block(); lit.airy=true; { const auto way=gp::normalize(f.eye); const float r=float(gp::length(f.eye)); lit.block.eye={float(gp::dot(way,f.turn[0]))*r,float(gp::dot(way,f.turn[1]))*r,float(gp::dot(way,f.turn[2]))*r,float(f.altitude)}; lit.block.to={f.sun.x,f.sun.y,f.sun.z,.0047f}; } if (const char* l=std::getenv("LIFE")) lit.block.life={float(std::atof(l)),1,100,0}; forest.light(0,lit);
    gw::Grass grass({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& d, int n) { lit.bind(d,n); }},
        [&] { gw::mat4 frame[16]{}; frame[0]=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view(); frame[1]=sunView; dev->setUniforms(1,frame,832); dev->setTexture(0,shadowMap); },kFrameShade,[](int,Vec,bool) { return 99; });
    if (trod) grass.trample=&steps;
    gw::Herd herd({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& d, int n) { lit.bind(d,n); }},
        [&] { gw::mat4 frame[16]{}; frame[0]=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view(); frame[1]=sunView; dev->setUniforms(1,frame,832); dev->setTexture(0,shadowMap); },kFrameShade,[](int,Vec d,double& h) { const Vec up=gp::direction(20,30); h=6.4e6/gp::dot(d,up)-6.4e6; return true; });
    const bool walks=meadow && std::getenv("HERD");
    if (walks) {
        const std::string what=std::getenv("HERD"); std::vector<std::string> part{""}; for (char c:what) if (c==',') part.emplace_back(); else part.back()+=c;
        if (!herd.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
        const auto load=[&](const std::string& path, double speed) { const auto name=path.substr(path.rfind('/')+1), base=path.substr(0,path.size()-4); const int k=herd.kind(*dev,name.substr(0,name.size()-4),file(path),speed); if (k<0) std::fprintf(stderr,"%s\n",herd.error().c_str());
            const char* end[]={".png",".n.png",".m.png"}; for (int i=0;i<3 && k>=0;++i) { Image a(base+end[i]); if (a.p) herd.picture(*dev,k,i,a.w,a.h,a.p); } return k; };
        const double speed=part.size()>1 ? std::atof(part[1].c_str()) : 1.4, later=std::getenv("STEP") ? std::atof(std::getenv("STEP")) : 0; const int body=load(part[0],speed), plant=part.size()>2 ? load(part[2],0) : -1; if (body<0) return 1;
        if (!std::getenv("UNTROD")) { herd.trample=&steps; grass.trample=&steps; } herd.settling(true); const double end=f.seconds;
        for (int i=0;i<=8*60;++i) { f.seconds=end-8+i/60.; const double at=(i/60.-8+later)*speed; std::vector<gw::Beast> all; gw::Beast b; b.id=1; b.kind=body; b.dir=gp::normalize(foot+east*at); b.heading=90*rad; b.phase=at/herd.stride(body)+100; b.was=b.act=gw::Deed::Walk; all.push_back(b);
            if (plant>=0) for (int n=0;n<4;++n) { gw::Beast q; q.id=std::uint32_t(10+n); q.kind=plant; q.rooted=true; q.size=float(1/herd.tall(plant)*1.3); q.heading=n*1.7; q.dir=gp::normalize(foot+east*(1.9-n*1.6)+north*(n%2 ? .25 : -.2)); all.push_back(q); }
            herd.show(0,all); f.dt=1/60.f; herd.prepare(*dev,f); herd.tend(*dev,1/600.); }      // slowly, or it is put away while it is out of the picture
        std::printf("%d bodies, %zu prints\n",herd.drawn(),steps.prints());
    }
    if (meadow) {
        const std::string raw=file(plants+"grass.bin"); if (!grass.init(*dev) || !grass.file(*dev,reinterpret_cast<const std::uint8_t*>(raw.data()),raw.size())) { std::fprintf(stderr,"grass: %s\n",dev->lastError().c_str()); return 1; }
        grass.quality(1,name=="ferns" ? 60 : name=="field" ? 85 : 12,1,1e9,std::getenv("FAR") ? 0.f : 1.4f); f.column.texel=.001;
        const auto tint=[](double r, double g, double b) { const auto c=[](double v) { return std::uint32_t(std::sqrt(v)*255+.5); }; return float(c(r)*65536+c(g)*256+c(b)); };
        std::vector<gw::Want> wants; for (int pass=0;pass<4;++pass) { grass.prepare(*dev,f); wants.clear(); grass.wants(wants);
            for (const auto& q:wants) { if (name=="field") { std::vector<std::uint8_t> bytes; gw::Meadow::grow(Even{},q.tile,bytes); grass.give(*dev,0,q.tile,bytes.data(),bytes.size()); continue; } std::vector<gw::Tuft> tufts; const Vec there=q.tile.at(.5,.5), middle=there*(R/gp::dot(there,up)); int low=0;
                for (int i=0;i<gw::Meadow::kTufts;++i) { const std::uint32_t h=gw::Meadow::mix(std::uint32_t(q.tile.x*24+i%24),std::uint32_t(q.tile.y*24+i/24),7), g=gw::Meadow::mix(h,3,5); if (gw::Meadow::part(h,2)>W) continue;
                    const Vec d=q.tile.at((i%24+gw::Meadow::part(h,0))/24,(i/24+gw::Meadow::part(h,1))/24), at=d*(R/gp::dot(d,up))-middle; gw::Tuft t{{float(at.x),float(at.y),float(at.z)},float(.8+.5*gw::Meadow::part(g,0)),float(gw::Meadow::part(g,1)*6.28),float(gw::Meadow::part(g,2)*.9),0,0};
                    const bool dry=gw::Meadow::part(h,3)<H; t.dry=dry ? .95f : .12f; t.color=dry ? tint(.32,.21,.11) : tint(.10,.12,.045); if (name=="sedge") t.dry-=2; if (name=="ferns") { t.turn+=float(gw::Meadow::kFern); t.dry=float(.02+.16*gw::Meadow::part(g,3)); t.color=tint(.16,.12,.08); } tufts.push_back(t); }
                if (name=="lawn") low=int(tufts.size());
                const double head[4]={middle.x,middle.y,middle.z,double(low)}; std::vector<std::uint8_t> bytes(32+tufts.size()*sizeof(gw::Tuft)); std::memcpy(bytes.data(),head,32); if (!tufts.empty()) std::memcpy(bytes.data()+32,tufts.data(),tufts.size()*sizeof(gw::Tuft)); grass.give(*dev,0,q.tile,bytes.data(),bytes.size()); } }
        grass.prepare(*dev,f);
    }
    // The near plane as World.cpp has it: a fifth of the way to the ground, a leaf or a blade.
    const double touch=std::min(grass.brush(0,f.eye,f.seconds),forest.brush(0,f.eye,f.seconds)), close=std::min(f.altitude,std::getenv("CUT") ? 1e300 : std::max(touch*.7,.004)); f.camera.zNear=float(std::max(close*.2,.002));
    if (const char* n=std::getenv("NEAR")) f.camera.zNear=std::max(float(std::atof(n)<0 ? .002 : touch*std::atof(n)),.002f);
    if (meadow) forest.prepare(*dev,f);       // the floor is drawn with its constants
    const auto from=std::chrono::steady_clock::now(); double sum=0; for (int i=0;i<100;++i) sum+=grass.brush(0,f.eye,f.seconds+i)+forest.brush(0,f.eye,f.seconds+i);
    std::printf("nearest plant %.4f m, near plane %.4f m, found in %.0f us%s\n",touch,f.camera.zNear,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-from).count()/100,sum<0 ? "?" : "");
    { gfx::PassDesc p; p.depthTarget=shadowMap; dev->beginPass(p); if (walks) { f.column.moving=true; herd.shadow(*dev,f); f.column.moving=false; } if (meadow) grass.shadow(*dev,f); else forest.shadow(*dev,f); dev->endPass(); }
    const auto big=gw::target(*dev,f.width*2,f.height*2,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc z; z.width=f.width*2; z.height=f.height*2; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; const auto depth=dev->createTexture(z);
    gfx::PassDesc p; p.colorTarget=big; p.depthTarget=depth; dev->beginPass(p);
    { aiverse::render::float4 u[5]={{lens.wide[0],lens.wide[1],0,0},gw::pack(lens.x),gw::pack(lens.y),gw::pack(lens.z),{}}; sky.use(*dev); air.bind(*dev,5); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    dev->setPipeline(pipe); light.bind(*dev,0); air.bind(*dev,5); forest.bindShared(*dev,f,0,false); { const aiverse::render::float4 u[2]={gw::pack(foot-f.eye),{}}; dev->setUniforms(0,u,sizeof u); } dev->setVertexBuffer(plane); dev->draw(std::uint32_t(floor.size()/3));
    if (walks) herd.opaque(*dev,f); if (meadow) grass.opaque(*dev,f); else forest.opaque(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,big); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%d models, %d tufts%s%s\n",forest.trees(),int(grass.tufts()),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
