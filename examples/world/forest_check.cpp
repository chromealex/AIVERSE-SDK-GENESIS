// Stills of the forest layer alone, over ground that is only a coloured mesh, on a headless GLES 3 context.
//   genesis_forest_check MAPS PLANTS OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [LENS_DEG [LEVEL]]]
// MAPS: a folder written by genesis_globe. PLANTS: examples/atlas/plants with its pictures turned into png:
//   for f in examples/atlas/plants/*.webp; do python3 -c "import sys;from PIL import Image;Image.open(sys.argv[1]).save(sys.argv[2])" $f PLANTS/$(basename $f .webp).png; done
// MAPS may be FILE.json#ID: an invented planet of such a list, made from its numbers. FLORA=1: with plants grown on the spot (planet/Herbs.h), FLORA=n: only the first n of them. PHONE=1: as a phone has it.
// A seed above 2^53 is rounded by a page: to see its world, not a neighbour, pass the list through JSON.parse and JSON.stringify first.
// LEVEL: every tree as this model, 0 the finest .. 2, 3 as a card; to compare the distances side by side.
// GLADE="ahead,radius", metres: open ground before the camera, as a walk has it.
// ALTITUDE_M: above the ground. PITCH: degrees above the horizon, -90 looks down. SUN_ELEVATION at that place.
#include "Forest.h"
#include "Grown.h"
#include "../planet/Imagine.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <thread>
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
static bool grow(gfx::Device& dev, gw::Forest& forest, const std::string& name, const aiverse::genesis::flora::Genome& g, int side) {
    const auto p=gw::grown(g,side,3); for (int k=1;k<gw::Grown::kParts;++k) forest.picture(dev,gw::pictureOf(name,k),{p->side(k),p->side(k),p->part(k)},k>2);
    return forest.model(dev,name,{p->bin,gw::pictureOf(name,1),gw::pictureOf(name,2),gw::pictureOf(name,3),gw::pictureOf(name,4)});
}
/// The object with this "id" in a list of systems, and in it the one under "numbers".
static std::string numbersOf(const std::string& list, const std::string& id) {
    auto i=list.find("\"id\": \""+id+"\""); if (i==std::string::npos) i=list.find("\"id\":\""+id+"\""); if (i==std::string::npos || (i=list.find("\"numbers\"",i))==std::string::npos) return {}; i=list.find('{',i);
    int deep=0; bool word=false; for (auto k=i;k<list.size();++k) { const char c=list[k]; if (word) { if (c=='\\') ++k; else if (c=='"') word=false; } else if (c=='"') word=true; else if (c=='{') ++deep; else if (c=='}' && !--deep) return list.substr(i,k+1-i); } return {};
}

// The ground: tiles as Ground.h of the viewer chooses them, colour and trees at every point.
struct Knot { float at[3], normal[3], look[4]; };
struct Piece { Vec middle; gfx::BufferHandle knots; };
static const char* kGroundVs=R"(

layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec4 a_look; out vec3 vP; out vec3 vN; out vec4 vLook;
void main(){ vP=d_form.xyz+a_at; vN=a_n; vLook=a_look; vec3 s=toScene(vP); gl_Position=w_clip*vec4(d_view.x>.5?s:place(s),1.); }
)";
static const char* kGroundFs=R"(
in vec3 vP; in vec3 vN; in vec4 vLook; layout(location=0) out vec4 o;
void main(){ vec3 up=normalize(vP+w_eye.xyz), N=normalize(vN), V=normalize(-vP), c=vLook.rgb, L, T; float mu=dot(up,w_sun.xyz);
  if(vLook.a<-.5) c=vec3(.012,.03,.05); else woodGround(vP,up,V,vLook.a,c,N);
  vec3 S=airSun(length(vP+w_eye.xyz),mu)*smoothstep(-.02,.03,mu); L=c*(S*max(dot(N,w_sun.xyz),0.)*sunShade(toScene(vP),toScene(up)/w_turn[0].w)+airSky(mu)*(.5+.5*dot(N,up)))*.31831;
  vec3 H; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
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

int main(int argc, char** argv) {
    if (argc<10) { std::fprintf(stderr,"genesis_forest_check MAPS PLANTS OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [LENS_DEG [LEVEL]]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto clock=[t=std::chrono::steady_clock::now()]() mutable { const auto n=std::chrono::steady_clock::now(); const double s=std::chrono::duration<double>(n-t).count(); t=n; return s; };
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string place=argv[1], maps=place+"/", plants=std::string(argv[2])+"/"; std::string text; gp::Imagined invented; const int herbs=std::getenv("FLORA") ? std::atoi(std::getenv("FLORA")) : 0;
    if (const auto cut=place.find('#'); cut!=std::string::npos) {
        std::string numbers=numbersOf(file(place.substr(0,cut)),place.substr(cut+1)); if (const auto at=numbers.find("\"plants\""); herbs && at!=std::string::npos) numbers.insert(numbers.find('{',at)+1,"\"generated\":true,");
        invented=gp::imagine(numbers,1024); for (bool word=false;const char c:invented.globe) { if (c=='"') word=!word; if (word || c!=' ') text+=c; }
        if (text.empty()) { std::fprintf(stderr,"no numbers of %s\n",place.c_str()); return 1; }
    } else text=file(maps+"globe.json");
    const auto number=[&](const std::string& key, double other, std::size_t from=0) { const auto i=text.find("\""+key+"\":",from); return i==std::string::npos ? other : std::atof(text.c_str()+i+key.size()+3+(text[i+key.size()+3]=='[')); };
    const auto word=[&](const std::string& key, std::size_t from) { const auto i=text.find("\""+key+"\":\"",from)+key.size()+4; return text.substr(i,text.find('"',i)-i); };
    const auto triple=[&](const std::string& key, std::size_t from, float* to) { const char* s=text.c_str()+text.find("\""+key+"\":[",from)+key.size()+4; for (int i=0;i<3;++i) { char* e; to[i]=std::strtof(s,&e); s=e+1; } };

    // A ground has notes of its own while it works, so every thread has one.
    std::function<std::unique_ptr<gp::Surface>()> open; std::unique_ptr<gp::Surface> surface; std::vector<std::unique_ptr<gp::Surface>> grounds(std::max(1u,std::thread::hardware_concurrency()));
    const auto share=[&](std::size_t n, auto&& work) { std::atomic<std::size_t> next{0}; std::vector<std::thread> hands; for (auto& g:grounds) hands.emplace_back([&,mine=&g] { if (!*mine) *mine=open(); for (std::size_t i;(i=next++)<n;) work(**mine,i); }); for (auto& h:hands) h.join(); };
    if (!invented.globe.empty()) { const int w=int(number("width",2048)); open=[&,w] { gp::Picture life, soil; life.width=soil.width=w/2; life.height=soil.height=w/4; life.rgb=invented.life; soil.rgb=invented.ground; return gp::open({text,w,w/2,invented.relief.data(),std::move(life),std::move(soil),{},{}}); }; }
    else { const auto life=std::make_shared<Image>(maps+"life.jpg"), soil=std::make_shared<Image>(maps+"ground.jpg");
    int size=0; const std::string packed=file(maps+"height.bin"); char* relief=stbi_zlib_decode_malloc(packed.data(),int(packed.size()),&size);
    const int width=int(number("width",2048)); if (!life->p || !soil->p || size!=width*width) { std::fprintf(stderr,"no maps in %s\n",maps.c_str()); return 1; }
    open=[=,&text] { return gp::open({text,width,width/2,reinterpret_cast<std::uint8_t*>(relief),life->view(),soil->view(),{},{}}); }; }
    surface=open();
    if (!surface) { std::fprintf(stderr,"no ground in %s\n",maps.c_str()); return 1; }
    const gp::Surface& ground=*surface;
    const auto canopy=text.find("\"canopy\":{"); if (canopy==std::string::npos) { std::fprintf(stderr,"no trees grow there\n"); return 1; }
    if (!surface->wood()) { std::fprintf(stderr,"no trees grow there\n"); return 1; }
    gw::ForestPlan plan; plan.wood=*surface->wood(); triple("leafColor",canopy,plan.leaf); triple("stemColor",canopy,plan.bark); if (text.find("\"name\":\"Earth\"")==std::string::npos) plan.green=-.3f;
    const auto species=plan.wood.own ? gp::herbs(gp::Json(text)) : std::vector<gp::herbal::Species>{}; gw::AirModel gas;
    gas.rayleighPermille=number("rayleighPermille",1000); gas.rayleighHeightM=number("rayleighHeightM",8000); gas.miePermille=number("miePermille",1000); gas.mieHeightM=number("mieHeightM",1200); gas.ozone=true;

    const double lat=std::atof(argv[4]), lon=std::atof(argv[5]), alt=std::atof(argv[6]), rad=gp::kPi/180, pitch=std::atof(argv[7])*rad, heading=std::atof(argv[8])*rad, high=std::atof(argv[9])*rad, R=ground.radius();
    gw::Frame f; f.width=argc>11 ? std::atoi(argv[10]) : 1280; f.height=argc>11 ? std::atoi(argv[11]) : 720;
    f.radius=R; f.altitude=alt; f.pixels=1e6; f.unit=std::max(1.0,alt/50); f.seconds=100;
    const Vec up=gp::direction(lat,lon), north=gp::normalize(Vec{0,1,0}-up*up.y), east=gp::cross(north,up);
    f.eye=up*(R+std::max(ground.height(up,.5),std::max(ground.sea(),-1e5))+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=float((argc>12 ? std::atof(argv[12]) : 45)*rad); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; for (int i=0;i<3;++i) f.sunColor={1,1,1};
    const double to=heading+.9; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high));

    // The sun's shadow map: one square round the eye, as far as models stand.
    const double shadow=std::max(24*plan.wood.crownM,alt*1.5); const int side=4096; gw::mat4 sunView;
    { const float s=float(shadow/f.unit), far=float(4000/f.unit); const auto v=gw::mat4::lookAt(f.sun*far,{0,0,0},{0,0,1}); sunView=gw::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),far*2,false)*v; f.sunClip=sunView; }
    gfx::TextureDesc sd; sd.width=sd.height=side; sd.format=gfx::PixelFormat::Depth; sd.renderTarget=true; sd.compare=true; const auto shadowMap=dev->createTexture(sd);
    gw::ForestLight light; light.shade=kShade; light.bind=[&](gfx::Device& d, int) { d.setTexture(0,shadowMap); d.setUniforms(1,sunView.m,sizeof sunView.m); };

    dev->beginFrame(f.width,f.height);
    gw::ForestQuality quality=std::getenv("PHONE") ? gw::ForestQuality::phone() : gw::ForestQuality{}; if (argc>13) for (int i=0;i<3;++i) quality.models[i]=std::atoi(argv[13])<=i ? 60 : 0;
    if (const char* q=std::getenv("MODELS")) for (auto& m:quality.models) { m*=std::atof(q); if (m<=0) quality.few=0; }      // to weigh the parts
    if (const char* q=std::getenv("STANDS")) for (auto& m:quality.stands) m*=std::atof(q);
    if (const char* q=std::getenv("CARDS")) quality.cards=std::atof(q);
    if (const char* q=std::getenv("LEAVES")) { const double m=std::atof(q); quality.leaves*=m; quality.rind*=m; }
    if (const char* q=std::getenv("SHOOTS")) { const double m=std::atof(q); quality.shoots*=m; quality.round*=m; }
    gw::Forest forest(light,quality); forest.instant(true); forest.shadowReach(shadow);
    if (!forest.init(*dev)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    const auto bring=[&](const std::string& name, double metres) {
        if (gw::Forest::grown(name)) { const auto n=std::size_t(std::atoi(name.c_str()+name.rfind(':')+1)); if (herbs<2 || int(n)<herbs) { if (!grow(*dev,forest,name,species[n].genome,gw::sideOf(metres,std::getenv("PHONE") ? 512 : 1024))) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return false; } } return true; }
        const std::string raw=file(plants+name+".bin"), list=file(plants+"plants.json"); const auto at=list.find("\""+name+"\":"); int n=0; char* bin=stbi_zlib_decode_malloc(raw.data(),int(raw.size()),&n);
        const auto part=[&](const std::string& key) { const auto i=list.find("\""+key+"\": \"",at)+key.size()+5; return list.substr(i,list.find('"',i)-i); };
        const std::string p[3]={part("leaves"),part("relief"),part("bark")};
        for (int i=0;i<3;++i) { Image a(plants+p[i]+".png"); if (!a.p) { std::fprintf(stderr,"no picture %s\n",p[i].c_str()); return false; } forest.picture(*dev,p[i],a.view(),i==2); }
        if (!bin || !forest.model(*dev,name,{{bin,std::size_t(n)},p[0],p[1],p[2]})) { std::fprintf(stderr,"no model %s: %s\n",name.c_str(),forest.error().c_str()); return false; }
        std::free(bin); return true;
    };
    for (const auto& k:plan.wood.kinds) if (const std::string name(k.model); !forest.has(name) && !gw::Forest::rare(plan.wood,k) && !bring(name,k.metres)) return 1;
    if (!forest.add(0,plan)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    if (const char* g=std::getenv("GLADE")) { double ahead=110, r=30; std::sscanf(g,"%lf,%lf",&ahead,&r); const Vec way=north*std::cos(heading)+east*std::sin(heading); forest.glade(0,{{gp::normalize(up-way*(4/R))*R,gp::normalize(up+way*(ahead/R))*R,r}}); }      // World::glade()
    gw::Air year; if (const char* y=std::getenv("YEAR")) std::sscanf(y,"%f,%f,%f,%f",&year.block.season.x,&year.block.season.y,&year.block.season.z,&year.block.season.w); forest.light(0,year);      // snow, withered grass, fallen leaves, yellow ones
    if (const char* l=std::getenv("LIFE")) year.block.life={float(std::atof(l)),1,100,0};      // the light of living things at night, 0..1
    std::printf("models %.1f s, ",clock());
    std::size_t planted=0, tiles=0;
    std::vector<gw::Want> wants;
    for (;;) { forest.prepare(*dev,f); wants.clear(); forest.wants(wants);
        if (wants.empty()) { const std::string more=forest.lacks(0); if (more.empty()) break; for (std::size_t i=0;i<more.size();) { const auto end=std::min(more.find(',',i),more.size()); if (!bring(more.substr(i,end-i),0)) return 1; i=end+1; } forest.add(0,plan); forest.prepare(*dev,f); continue; }      // giants, whose model comes when they are near
        {
        std::vector<std::vector<std::uint8_t>> grown(wants.size()); share(wants.size(),[&](const gp::Surface& g, std::size_t i) { gp::growWood(g,wants[i].tile,grown[i]); });
        for (std::size_t i=0;i<wants.size();++i) { planted+=grown[i].size()/sizeof(gp::Tree); ++tiles; forest.give(*dev,0,wants[i].tile,grown[i].data(),grown[i].size()); } } }
    std::printf("%zu trees planted in %zu tiles %.2f s, ",planted,tiles,clock());

    // Ground mesh.
    constexpr int N=48, W=N+1; std::vector<Piece> pieces; std::vector<gp::Tile> leaves; const double pixel=2*std::tan(double(f.camera.fovY)/2)/f.height;
    const auto cut=[&](auto&& self, const gp::Tile& t) -> void {
        const Vec m=t.at(.5,.5); const double s=t.side(R), foot=gp::length(f.eye)-alt, d=std::max(gp::length(m*foot-f.eye)-s*.75,0.0), horizon=std::sqrt(2*R*(alt+9000))+4e5;
        if (d>horizon) return;
        if (t.level<22 && s/N>std::max(d*pixel*6,.12)) { for (int i=0;i<4;++i) self(self,{t.face,t.level+1,t.x*2+(i&1),t.y*2+(i>>1)}); return; }
        leaves.push_back(t);
    };
    const auto knots=[&](const gp::Surface& own, const gp::Tile& t, Vec& mid, std::vector<Knot>& k) {
        std::vector<double> h((N+3)*(N+3)); std::vector<gp::Cover> c(h.size()); own.fill(t,N,h.data(),c.data()); k.resize(std::size_t(W*W)); std::vector<Vec> p(h.size());
        for (int j=0;j<N+3;++j) for (int i=0;i<N+3;++i) p[std::size_t(j*(N+3)+i)]=t.at(double(i-1)/N,double(j-1)/N)*(R+std::max(h[std::size_t(j*(N+3)+i)],ground.sea()));
        mid=p[std::size_t((N/2+1)*(N+3)+N/2+1)];
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) {
            const std::size_t a=std::size_t((j+1)*(N+3)+i+1); const Vec q=p[a]-mid, n=gp::normalize(gp::cross(p[a+1]-p[a-1],p[a+N+3]-p[a-N-3])); const auto lin=[&](int m) { const float v=c[a].color[m]/255.f; return v*v; }; const bool wet=h[a]<ground.sea();
            k[std::size_t(j*W+i)]={{float(q.x),float(q.y),float(q.z)},{float(n.x),float(n.y),float(n.z)},{lin(0),lin(1),lin(2),wet ? -1.f : c[a].trees/255.f}};
        }
    };
    for (int i=0;i<6;++i) cut(cut,{i,0,0,0});
    std::vector<Vec> middles(leaves.size()); std::vector<std::vector<Knot>> meshes(leaves.size()); share(leaves.size(),[&](const gp::Surface& g, std::size_t i) { knots(g,leaves[i],middles[i],meshes[i]); });
    for (std::size_t i=0;i<leaves.size();++i) { gfx::BufferDesc b; b.size=meshes[i].size()*sizeof(Knot); b.data=meshes[i].data(); pieces.push_back({middles[i],dev->createBuffer(b)}); }
    std::vector<std::uint16_t> index; for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (int k:{0,1,W+1,0,W+1,W}) index.push_back(std::uint16_t(j*W+i+k));
    gfx::BufferDesc ib; ib.type=gfx::BufferType::Index; ib.size=index.size()*2; ib.data=index.data(); const auto indices=dev->createBuffer(ib);
    const std::string vs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+kGroundVs, fs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+gw::CloudAir::glsl(5)+kShade+gw::Forest::groundGlsl(3)+kGroundFs;
    gfx::ShaderDesc gd; gd.glslVertex=vs.c_str(); gd.glslFragment=fs.c_str(); gd.textureSlots=8; gd.uniformSlots=5; gd.label="ground"; const auto shader=dev->createShader(gd);
    gfx::PipelineDesc pd; pd.shader=shader; pd.stride=sizeof(Knot); pd.attrCount=3; pd.attrs[0]={0,gfx::VertexFormat::Float3,0}; pd.attrs[1]={1,gfx::VertexFormat::Float3,12}; pd.attrs[2]={2,gfx::VertexFormat::Float4,24}; pd.cull=gfx::CullMode::None;
    const auto pipe=dev->createPipeline(pd); auto cd=pd; cd.depthOnly=true; cd.depthBiasConstant=3; cd.depthBiasSlope=3; const auto cast=dev->createPipeline(cd);
    gw::Program sky, film; if (!pipe.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::CloudAir::glsl(5)+kSkyFs,8,3,{gfx::PixelFormat::RGBA8}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    gw::CloudAir air; const auto lens=gw::Lens::of(f); air.init(*dev); air.set(gas,R); air.prepare(*dev,f,lens); gw::Air lit; lit.sheets=&air; lit.block=air.block(); lit.airy=true; lit.block.season=year.block.season; lit.block.life=year.block.life; forest.light(0,lit);
    const auto lay=[&](gfx::PipelineHandle p, bool sunward) {
        dev->setPipeline(p); if (!sunward) { light.bind(*dev,0); air.bind(*dev,5); gw::Forest::bindGround(*dev,&forest,0,3); } forest.bindShared(*dev,f,0,sunward); dev->setIndexBuffer(indices);
        for (const auto& q:pieces) { const aiverse::render::float4 u[2]={gw::pack(q.middle-f.eye),{sunward ? 1.f : 0.f,0,0,0}}; dev->setUniforms(0,u,sizeof u); dev->setVertexBuffer(q.knots); dev->drawIndexed(std::uint32_t(index.size())); } };
    std::printf("ground %.1f s, ",clock());
    { gfx::PassDesc p; p.depthTarget=shadowMap; dev->beginPass(p); lay(cast,true); forest.shadow(*dev,f); dev->endPass(); }
    const auto big=gw::target(*dev,f.width*2,f.height*2,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc z; z.width=f.width*2; z.height=f.height*2; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; const auto depth=dev->createTexture(z);
    gfx::PassDesc p; p.colorTarget=big; p.depthTarget=depth; dev->beginPass(p);
    { aiverse::render::float4 u[5]={{lens.wide[0],lens.wide[1],0,0},gw::pack(lens.x),gw::pack(lens.y),gw::pack(lens.z),{}}; sky.use(*dev); air.bind(*dev,5); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    lay(pipe,false); forest.opaque(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,big); dev->draw(3); dev->endPass();
    // TRUNKS=metres: every half metre round the eye at the height of the eyes, who stands in the trunk of a giant and where the forest puts him. Out of it once is out of it for good.
    if (const char* n=std::getenv("TRUNKS")) { const double far=std::atof(n); int in=0, stuck=0; double most=0;
        for (double x=-far;x<=far;x+=.5) for (double y=-far;y<=far;y+=.5) { const Vec d=gp::normalize(f.eye+east*x+north*y), at=d*(R+std::max(ground.height(d,.3),ground.sea())+1.7), out=forest.outOfTrunks(0,at,.4); const double moved=gp::length(out-at); if (moved<=0) continue; ++in; most=std::max(most,moved); stuck+=gp::length(forest.outOfTrunks(0,out,.4)-out)>.02; }
        std::printf("trunks: %d places inside, moved %.2f m at most, %d still inside; ",in,most,stuck); }
    // BENCH=frames: the wood alone over the depth of the ground, the eye standing, then walking 2 m a frame. Milliseconds: prepare() on the processor, the trees with the driver; draw calls are Forest's own.
    if (const char* n=std::getenv("BENCH")) for (const double walk:{0.,2.}) {
        double cpu=0, all=0, idle=0; const int frames=std::atoi(n); const Vec home=f.eye; const auto ms=[&] { return clock()*1000; }; const auto wait=[&] { glFinish(); };
        for (int k=0;k<frames;++k) { f.eye=home+north*(walk*k); f.seconds+=1./60; wait(); ms(); forest.prepare(*dev,f); wants.clear(); forest.wants(wants); cpu+=ms(); wait(); idle+=ms();
            gfx::PassDesc q; q.colorTarget=big; q.depthTarget=depth; dev->beginPass(q); lay(pipe,false); wait(); ms(); forest.opaque(*dev,f); wait(); all+=ms(); dev->endPass(); }
        f.eye=home; std::printf("\nbench %s: prepare %.2f ms, trees %.0f ms\n",walk>0 ? "walking" : "standing",cpu/frames,all/frames);
    }
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[3],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("picture %.1f s: %d models of %.2f million triangles, %d cards%s%s\n",clock(),forest.trees(),forest.triangles()*1e-6,forest.cards(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
