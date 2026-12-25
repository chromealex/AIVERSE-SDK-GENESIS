// Stills of volcanoes at work (Eruptions.h, planet/Fires.h) on invented planets; the ground as in vistas_check.cpp, whose text and variables it shares.
//   genesis_eruptions_check worlds.json ID - OUT.jpg NUMBER [WIDTH HEIGHT [LENS_DEG]]      TIME=seconds, EXPOSE=factor, BARE=1 no trees
// Stills of the unique places of invented planets (planet/Vistas.h) from their points of view, on a headless GLES 3 context: the ground is
// a coloured mesh with plain water, the trees are those of the forest layer. Not the shaders of the ground of the viewer.
//   genesis_vistas_check worlds.json ID                                   the finest places of a planet
//   genesis_vistas_check worlds.json ID PLANTS OUT.jpg NUMBER [WIDTH HEIGHT [LENS_DEG]]     one of them
// PLANTS: as for forest_check.cpp. SUN=degrees over the horizon, SIDE=degrees from the line of sight, VIEW="x,y,up,tx,ty,tup" another point of
// view, PLAIN=1 the land as it is without the place. SEED=number another planet of the same numbers. FINE=1 four samples a pixel.
#include "Forest.h"
#include "Eruptions.h"
#include "Fumes.h"
#include "../planet/Imagine.h"
#include "../planet/Vistas.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <thread>
#include <mutex>
#include <atomic>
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
  bool water=vLook.a<-.02; if(water) { c=vec3(.012,.03,.035); N=up; } else woodGround(vP,up,V,vLook.a,c,N);
  vec3 S=airSun(length(vP+w_eye.xyz),mu)*smoothstep(-.02,.03,mu); L=c*(S*max(dot(N,w_sun.xyz),0.)*sunShade(toScene(vP),toScene(up)/w_turn[0].w)+airSky(mu)*(.5+.5*dot(N,up)))*.31831;
  if(water){ vec3 r=reflect(-V,up), M, t2; r=normalize(r+up*.02); airHaze(r,1e30,M,t2); float fr=.02+.98*pow(1.-max(dot(V,up),0.),5.); L=mix(L,M,fr); }
  vec3 H; airHaze(normalize(vP),length(vP),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz), L, T; airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; layout(std140) uniform U0 { vec4 uExpose; }; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=vec3(0.); vec2 e=.25/vec2(textureSize(tex0,0))*2.; for(int i=0;i<4;i++) c+=aces(texture(tex0,vUv+e*(vec2(i&1,i>>1)-.5)).rgb*uExpose.x)*.25; c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";
static const char* kShade=R"(
uniform highp sampler2DShadow tex0; layout(std140) uniform U1 { mat4 uSun; };
float sunShade(vec3 p,vec3 n){ vec3 q=(uSun*vec4(p+n*uSun[3][3]*0.,1.)).xyz*.5+.5; vec2 e=abs(q.xy-.5); float edge=max(e.x,e.y); if(edge>=.5||q.z>=1.) return 1.; float s=0.; vec2 t=1.2/vec2(textureSize(tex0,0));
  for(int i=0;i<4;i++) s+=texture(tex0,vec3(q.xy+(vec2(i&1,i>>1)*2.-1.)*t*.5,q.z-.0004)); return mix(s*.25,1.,smoothstep(.42,.5,edge)); }
)";

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"genesis_vistas_check worlds.json ID [PLANTS OUT.jpg NUMBER [WIDTH HEIGHT [LENS_DEG]]]\n"); return 2; }
    auto clock=[t=std::chrono::steady_clock::now()]() mutable { const auto n=std::chrono::steady_clock::now(); const double s=std::chrono::duration<double>(n-t).count(); t=n; return s; };
    const std::string all=file(argv[1]); const auto from=all.find("\""+std::string(argv[2])+"\":{"); if (from==std::string::npos) { std::fprintf(stderr,"no such planet\n"); return 1; }
    const auto open=all.find('{',from); std::size_t close=open; int deep=0; do { deep+=all[close]=='{'; deep-=all[close]=='}'; ++close; } while (deep); std::string numbers=all.substr(open,close-open);
    if (const char* seed=std::getenv("SEED")) { const auto i=numbers.find("\"seed\":\"")+8; numbers.replace(i,numbers.find('"',i)-i,seed); }
    const int width=1024; const auto made=gp::imagine(numbers,width); const std::string& text=made.globe; if (text.empty()) { std::fprintf(stderr,"no such numbers\n"); return 1; }
    const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; q.reserve(v.size()/3*4); for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; }; const auto life=rgba(made.life), soil=rgba(made.ground);
    const auto surfaceOf=[&] { return gp::open({text,width,width/2,made.relief.data(),{width/2,width/4,life.data()},{width/2,width/4,soil.data()},{},{}}); };
    const auto surface=surfaceOf(); const auto* vistas=gp::vistasOf(surface.get()); if (!vistas) { std::fprintf(stderr,"no places there\n"); return 1; }
    const auto finest=vistas->finest(24);
    if (argc<6) { const auto t=std::chrono::steady_clock::now(); int n=0; for (const auto* v:finest) std::printf("%2d %-8s %8.3f %8.3f  %6.0f m, %5.0f C, trees %.2f, herbs %.2f, tilt %.1f from %.0f m%s\n",n++,gp::Vista::kNames[v->kind],gp::latitude(v->at),gp::longitude(v->at),v->base,v->warmC,v->trees,v->herbs,vistas->pose(*v).tilt,vistas->pose(*v).distance,v->fire.awake ? ", awake" : ""); (void)t; std::printf("%.2f s\n",clock()); return 0; }
    gp::Vista place=*finest[std::size_t(std::clamp(std::atoi(argv[5]),0,int(finest.size())-1))]; auto& eye=place.eye; eye=vistas->seat(place);
    if (const char* v=std::getenv("VIEW")) std::sscanf(v,"%lf,%lf,%lf,%lf,%lf,%lf",&eye.x,&eye.y,&eye.up,&eye.tx,&eye.ty,&eye.tup);
    const bool plain=std::getenv("PLAIN");
    const gp::Surface& ground=plain ? *vistas->under() : *surface;
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string plants=std::string(argv[3])+"/";
    const auto number=[&](const std::string& key, double other, std::size_t from=0) { const auto i=text.find("\""+key+"\":",from); return i==std::string::npos ? other : std::atof(text.c_str()+i+key.size()+3+(text[i+key.size()+3]=='[')); };
    const auto triple=[&](const std::string& key, std::size_t from, float* to) { const char* s=text.c_str()+text.find("\""+key+"\":[",from)+key.size()+4; for (int i=0;i<3;++i) { char* e; to[i]=std::strtof(s,&e); s=e+1; } };
    const auto canopy=text.find("\"canopy\":{"); const bool wooded=canopy!=std::string::npos && surface->wood() && !std::getenv("BARE");
    gw::ForestPlan plan; if (!wooded) plan.wood.kinds.clear(); else { plan.wood=*surface->wood(); triple("leafColor",canopy,plan.leaf); triple("stemColor",canopy,plan.bark); } gw::AirModel gas;
    gas.rayleighPermille=number("rayleighPermille",1000); gas.rayleighHeightM=number("rayleighHeightM",8000); gas.miePermille=number("miePermille",1000); gas.mieHeightM=number("mieHeightM",1200); gas.ozone=true;

    const double rad=gp::kPi/180, R=ground.radius(); gw::Frame f; f.width=argc>7 ? std::atoi(argv[6]) : 1280; f.height=argc>7 ? std::atoi(argv[7]) : 720;
    const auto over=[&](double x, double y, double up) { const Vec d=vistas->at(place,x,y); return d*(R+std::max(ground.height(d,1),std::max(ground.sea(),-1e5))+up); };
    // The picture of the page: its lens, the point of view it is given.
    auto pose=vistas->pose(place); f.eye=over(eye.x,eye.y,eye.up);
    if (double dist=0, tilt=0, way=pose.heading; const char* v=std::getenv("LAKE")) if (std::sscanf(v,"%lf,%lf,%lf",&dist,&tilt,&way)>1) {      // over the lake, as the page's button looks at it: dist in radii of the crater
        const Vec m=place.at, e=gp::normalize(gp::cross(Vec{0,1,0},m)), n=gp::cross(m,e); const double a=way*gp::kPi/180, t=tilt*gp::kPi/180, r=dist*place.fire.mouth; std::printf("heading %.1f; ",way);
        f.eye=m*(R+ground.height(m,4)+r*std::cos(t))-(e*std::sin(a)+n*std::cos(a))*(r*std::sin(t)); pose.lat=gp::latitude(m); pose.lon=gp::longitude(m);
    }
    Vec there{}; if (double e=0, n=0, h=0, te=0, tn=0, th=0; const char* v=std::getenv("AT")) if (std::sscanf(v,"%lf,%lf,%lf,%lf,%lf,%lf",&e,&n,&h,&te,&tn,&th)==6) {      // metres east and north of the crater and over the ground: the eye, what it looks at
        const Vec m=place.at, x=gp::normalize(gp::cross(Vec{0,1,0},m)), y=gp::cross(m,x); const auto stand=[&](double a, double b, double up) { const Vec d=gp::normalize(m+x*(a/R)+y*(b/R)); return d*(R+ground.height(d,2)+up); }; f.eye=stand(e,n,h); there=stand(te,tn,th); eye.up=h;
    }
    const Vec up=gp::normalize(f.eye), middle=gp::direction(pose.lat,pose.lon), aim=std::getenv("AT") ? there-f.eye : std::getenv("VIEW") ? vistas->at(place,eye.tx,eye.ty)*(R+place.plain(eye.tx,eye.ty)+eye.tup)-f.eye : middle*(R+std::max(ground.height(middle,4),std::max(ground.sea(),-1e5)))-f.eye, look=gp::normalize(aim), east=gp::normalize(gp::cross(Vec{0,1,0},up)), north=gp::cross(up,east);
    const double alt=eye.up, pitch=std::asin(gp::dot(look,up)), heading=std::atan2(gp::dot(look,east),gp::dot(look,north)), high=(std::getenv("SUN") ? std::atof(std::getenv("SUN")) : 24)*rad;
    f.body=0; f.radius=R; f.altitude=alt; f.pixels=1e6; f.unit=std::max(1.0,alt/50); f.seconds=std::getenv("TIME") ? std::atof(std::getenv("TIME")) : 100; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=float((argc>8 ? std::atof(argv[8]) : 35.5)*rad); f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar; for (int i=0;i<3;++i) f.sunColor={1,1,1};
    const double to=heading+(std::getenv("SIDE") ? std::atof(std::getenv("SIDE")) : 100)*rad; f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high));

    // The sun's shadow map: one square round the eye, as far as models stand.
    const double shadow=std::getenv("SHADOW") ? std::atof(std::getenv("SHADOW")) : 7000.; const int side=std::getenv("FINE") ? 8192 : 4096; gw::mat4 sunView;
    { const float s=float(shadow/f.unit), far=float(20000/f.unit); const auto v=gw::mat4::lookAt(f.sun*far,{0,0,0},{0,0,1}); sunView=gw::mat4::ortho(-s,s,-s,s,1.f/float(f.unit),far*2,false)*v; f.sunClip=sunView; }
    gfx::TextureDesc sd; sd.width=sd.height=side; sd.format=gfx::PixelFormat::Depth; sd.renderTarget=true; sd.compare=true; const auto shadowMap=dev->createTexture(sd);
    gw::ForestLight light; light.shade=kShade; light.bind=[&](gfx::Device& d, int) { d.setTexture(0,shadowMap); d.setUniforms(1,sunView.m,sizeof sunView.m); };

    dev->beginFrame(f.width,f.height);
    gw::ForestQuality quality;
    gw::Forest forest(light,quality); forest.instant(true); forest.shadowReach(300);
    if (!forest.init(*dev)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    if (wooded) for (const auto& k:plan.wood.kinds) {
        const std::string name(k.model); if (forest.has(name)) continue;
        const std::string raw=file(plants+name+".bin"), list=file(plants+"plants.json"); const auto at=list.find("\""+name+"\":"); int n=0; char* bin=stbi_zlib_decode_malloc(raw.data(),int(raw.size()),&n);
        const auto part=[&](const std::string& key) { const auto i=list.find("\""+key+"\": \"",at)+key.size()+5; return list.substr(i,list.find('"',i)-i); };
        const std::string p[3]={part("leaves"),part("relief"),part("bark")};
        for (int i=0;i<3;++i) { Image a(plants+p[i]+".png"); if (!a.p) { std::fprintf(stderr,"no picture %s\n",p[i].c_str()); return 1; } forest.picture(*dev,p[i],a.view(),i==2); }
        if (!bin || !forest.model(*dev,name,{{bin,std::size_t(n)},p[0],p[1],p[2]})) { std::fprintf(stderr,"no model %s: %s\n",name.c_str(),forest.error().c_str()); return 1; }
        std::free(bin);
    }
    if (!forest.add(0,plan)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    gw::Air year; if (const char* y=std::getenv("YEAR")) std::sscanf(y,"%f,%f,%f,%f",&year.block.season.x,&year.block.season.y,&year.block.season.z,&year.block.season.w); forest.light(0,year);      // snow, withered grass, fallen leaves, yellow ones
    std::printf("models %.1f s, ",clock());
    std::size_t planted=0, tiles=0;
    std::vector<gw::Want> wants; std::vector<std::unique_ptr<gp::Surface>> hands; for (int i=0;i<4;++i) hands.push_back(surfaceOf());
    const auto many=[&](std::size_t n, auto&& work) { std::atomic<std::size_t> next{0}; std::vector<std::thread> t; for (auto& h:hands) t.emplace_back([&,s=h.get()] { const gp::Surface& g=plain ? *gp::vistasOf(s)->under() : *s; for (std::size_t i;(i=next++)<n;) work(i,g); }); for (auto& q:t) q.join(); };
    if (!wooded) forest.prepare(*dev,f); else for (;;) { forest.prepare(*dev,f); wants.clear(); forest.wants(wants); if (wants.empty()) break; std::vector<std::vector<std::uint8_t>> grown(wants.size()); many(wants.size(),[&](std::size_t i, const gp::Surface& g) { gp::growWood(g,wants[i].tile,grown[i]); }); for (std::size_t i=0;i<wants.size();++i) { planted+=grown[i].size()/sizeof(gp::Tree); ++tiles; forest.give(*dev,0,wants[i].tile,grown[i].data(),grown[i].size()); } }
    std::printf("%zu trees planted in %zu tiles %.2f s, ",planted,tiles,clock());

    // Ground mesh.
    constexpr int N=64, W=N+1; std::vector<Piece> pieces; std::vector<gp::Tile> cuts; std::vector<std::vector<Knot>> knots; std::vector<Vec> mids; const double pixel=2*std::tan(double(f.camera.fovY)/2)/f.height;
    const auto cut=[&](auto&& self, const gp::Tile& t) -> void {
        const Vec m=t.at(.5,.5); const double s=t.side(R), foot=gp::length(f.eye)-alt, d=std::max(gp::length(m*foot-f.eye)-s*.75,0.0), horizon=90000.;
        if (d>horizon) return;
        if (t.level<22 && s/N>std::max(d*pixel*4,.12)) { for (int i=0;i<4;++i) self(self,{t.face,t.level+1,t.x*2+(i&1),t.y*2+(i>>1)}); return; }
        cuts.push_back(t); };
    const auto mesh=[&](std::size_t at, const gp::Surface& ground) { const gp::Tile t=cuts[at];
        std::vector<double> h((N+3)*(N+3)); std::vector<gp::Cover> c(h.size()); ground.fill(t,N,h.data(),c.data()); std::vector<Knot> k(std::size_t(W*W)); std::vector<Vec> p(h.size());
        for (int j=0;j<N+3;++j) for (int i=0;i<N+3;++i) p[std::size_t(j*(N+3)+i)]=t.at(double(i-1)/N,double(j-1)/N)*(R+std::max(h[std::size_t(j*(N+3)+i)],ground.sea()));
        const Vec mid=p[std::size_t((N/2+1)*(N+3)+N/2+1)];
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) {
            const std::size_t a=std::size_t((j+1)*(N+3)+i+1); const Vec q=p[a]-mid, n=gp::normalize(gp::cross(p[a+1]-p[a-1],p[a+N+3]-p[a-N-3])); const auto lin=[&](int m) { const float v=c[a].color[m]/255.f; return v*v; }; const bool wet=h[a]<ground.sea() || c[a].lake>127;
            k[std::size_t(j*W+i)]={{float(q.x),float(q.y),float(q.z)},{float(n.x),float(n.y),float(n.z)},{lin(0),lin(1),lin(2),wet ? -1.f : c[a].trees/255.f}};
        }
        knots[at]=std::move(k); mids[at]=mid;
    };
    for (int i=0;i<6;++i) cut(cut,{i,0,0,0});
    knots.resize(cuts.size()); mids.resize(cuts.size()); many(cuts.size(),mesh); for (std::size_t i=0;i<cuts.size();++i) { gfx::BufferDesc b; b.size=knots[i].size()*sizeof(Knot); b.data=knots[i].data(); pieces.push_back({mids[i],dev->createBuffer(b)}); }
    std::printf("%zu pieces %.1f s, ",cuts.size(),clock());
    std::vector<std::uint16_t> index; for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (int k:{0,1,W+1,0,W+1,W}) index.push_back(std::uint16_t(j*W+i+k));
    gfx::BufferDesc ib; ib.type=gfx::BufferType::Index; ib.size=index.size()*2; ib.data=index.data(); const auto indices=dev->createBuffer(ib);
    const std::string vs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+kGroundVs, fs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+gw::CloudAir::glsl(5)+kShade+gw::Forest::groundGlsl(3)+kGroundFs;
    gfx::ShaderDesc gd; gd.glslVertex=vs.c_str(); gd.glslFragment=fs.c_str(); gd.textureSlots=8; gd.uniformSlots=5; gd.label="ground"; const auto shader=dev->createShader(gd);
    gfx::PipelineDesc pd; pd.shader=shader; pd.stride=sizeof(Knot); pd.attrCount=3; pd.attrs[0]={0,gfx::VertexFormat::Float3,0}; pd.attrs[1]={1,gfx::VertexFormat::Float3,12}; pd.attrs[2]={2,gfx::VertexFormat::Float4,24}; pd.cull=gfx::CullMode::None;
    const auto pipe=dev->createPipeline(pd); auto cd=pd; cd.depthOnly=true; cd.depthBiasConstant=3; cd.depthBiasSlope=3; const auto cast=dev->createPipeline(cd);
    gw::Program sky, film; if (!pipe.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::CloudAir::glsl(5)+kSkyFs,8,3,{gfx::PixelFormat::RGBA8}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    gw::CloudAir air; const auto lens=gw::Lens::of(f); air.init(*dev); air.set(gas,R); air.prepare(*dev,f,lens); gw::Air lit; lit.sheets=&air; lit.block=air.block(); lit.airy=true; lit.block.season=year.block.season; forest.light(0,lit);
    const auto lay=[&](gfx::PipelineHandle p, bool sunward) {
        dev->setPipeline(p); if (!sunward) { light.bind(*dev,0); air.bind(*dev,5); gw::Forest::bindGround(*dev,&forest,0,3); } forest.bindShared(*dev,f,0,sunward); dev->setIndexBuffer(indices);
        for (const auto& q:pieces) { const aiverse::render::float4 u[2]={gw::pack(q.middle-f.eye),{sunward ? 1.f : 0.f,0,0,0}}; dev->setUniforms(0,u,sizeof u); dev->setVertexBuffer(q.knots); dev->drawIndexed(std::uint32_t(index.size())); } };
    std::printf("ground %.1f s, ",clock());
    { gfx::PassDesc p; p.depthTarget=shadowMap; dev->beginPass(p); lay(cast,true); forest.shadow(*dev,f); dev->endPass(); }
    const int fine=std::getenv("FINE") ? 2 : 1; const auto big=gw::target(*dev,f.width*fine,f.height*fine,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc z; z.width=f.width*fine; z.height=f.height*fine; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; const auto depth=dev->createTexture(z);
    gfx::TextureDesc hz=z; hz.width=std::max(1,z.width/2); hz.height=std::max(1,z.height/2); const auto halfDepth=dev->createTexture(hz); const auto halfSheet=gw::target(*dev,hz.width,hz.height,gfx::PixelFormat::RGBA16F,false,"sheet");
    const std::string flat=std::string(kGroundFs).substr(0,std::string(kGroundFs).find("void main"))+"void main(){ o=vec4(vLook.rgb,100.); }\n", sfs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+gw::CloudAir::glsl(5)+kShade+gw::Forest::groundGlsl(3)+flat;
    gfx::ShaderDesc sg=gd; sg.glslFragment=sfs.c_str(); const auto sheetShader=dev->createShader(sg); auto sp=pd; sp.shader=sheetShader; sp.colorFormat=gfx::PixelFormat::RGBA16F; const auto sheetPipe=dev->createPipeline(sp); if (!sheetPipe.valid()) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    { gfx::PassDesc q; q.colorTarget=halfSheet; q.depthTarget=halfDepth; dev->beginPass(q); lay(sheetPipe,false); dev->endPass(); }
    f.groundDepth=halfDepth; f.groundSheet=halfSheet;
    std::printf("mouth %.0f, floor %.0f, lake %.0f, melt %.0f, vent %.0f %.0f, wide %.0f; ",place.fire.mouth,place.fire.floor,place.fire.lake,place.fire.melt,place.fire.x,place.fire.y,place.wide);
    gw::Eruptions fires([&](int, Vec d) { return ground.height(d,4); },[&](int) { return &lit; },[](int) { return true; }); fires.pull=[&](int) { return number("gravityG",1)*9.80665; }; fires.instant(true); if (!fires.init(*dev)) { std::fprintf(stderr,"%s\n",fires.error().c_str()); return 1; }
    for (int k=0;k<60;++k) { fires.prepare(*dev,f); std::vector<gw::Want> need; fires.wants(need); if (need.empty() && k>4 && (fires.settled() || k>40)) break; for (const auto& w:need) { std::vector<std::uint8_t> bytes; if (w.tile==gw::kGasTape) gw::growGas(bytes); else gp::growFires(*surface,w.tile,bytes); fires.give(*dev,0,w.tile,bytes.data(),bytes.size()); } std::this_thread::sleep_for(std::chrono::milliseconds(60)); }
    { std::vector<std::uint8_t> b; gp::growFires(*surface,gp::fires::list(),b); std::vector<gw::Want> w; fires.wants(w); std::printf("list %zu wants %zu air %d ",b.size()/sizeof(gp::Fire),w.size(),int(lit.sheets!=nullptr)); std::printf("eye %.0f over %.0f, aim over %.0f pitch %.1f; ",gp::length(f.eye)-R,alt,place.plain(eye.tx,eye.ty)+eye.tup,pitch/rad); }
    // AIR="Pa,C at the ground,mm a year,mm an hour now,wind m/s": what rises from the lava (Fumes.h); by default the planet's own air and climate, dry weather. NOFUMES=1: the lava alone.
    gp::FumesAir breath; { breath.pressurePa=number("pressurePa",101325); breath.gravity=number("gravityG",1)*9.80665; breath.rainMm=number("rainMm",0); breath.water=breath.rainMm>20; if (const char* v=std::getenv("AIR")) { breath.fallMmh=0; std::sscanf(v,"%lf,%lf,%lf,%lf,%lf",&breath.pressurePa,&breath.groundC,&breath.rainMm,&breath.fallMmh,&breath.wind); breath.water=breath.rainMm>20; } }
    fires.hold=[&](int) { return gp::Fumes::holds(breath.pressurePa); }; fires.prepare(*dev,f);
    gw::LavaFumes fumes({[&](int) { return &lit; },[&](int) { return breath; },&fires,nullptr}); fumes.instant(true); if (!fumes.init(*dev)) { std::fprintf(stderr,"%s\n",fumes.error().c_str()); return 1; }
    if (!std::getenv("NOFUMES")) for (int k=0;k<400 && !fumes.drawn();++k) { fumes.prepare(*dev,f); std::this_thread::sleep_for(std::chrono::milliseconds(20)); }
    if (const auto l=fires.lava(0); l.fire) std::printf("vent %.0f %.0f, flow to %.0f %.0f; ",l.fire->east,l.fire->north,l.frame.x*2-l.fire->east,l.frame.y*2-l.fire->north);
    std::printf("fumes %d: hold %.2f steam %.2f smoke %.2f tall %.0f lean %.1f %s, ",int(fumes.drawn()),fumes.now().hold,fumes.now().steam,fumes.now().smoke,fumes.now().tall,fumes.now().lean,fumes.error().c_str());
    std::printf("fire %d %s %.1f s, ",fires.shown(),fires.error().c_str(),clock());
    gfx::PassDesc p; p.colorTarget=big; p.depthTarget=depth; dev->beginPass(p);
    { aiverse::render::float4 u[5]={{lens.wide[0],lens.wide[1],0,0},gw::pack(lens.x),gw::pack(lens.y),gw::pack(lens.z),{}}; sky.use(*dev); air.bind(*dev,5); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    lay(pipe,false); forest.opaque(*dev,f); fires.blend(*dev,f); fumes.blend(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); { const aiverse::render::float4 e{float(2.35*(std::getenv("EXPOSE") ? std::atof(std::getenv("EXPOSE")) : 1)),0,0,0}; dev->setUniforms(0,&e,sizeof e); } dev->setTexture(0,big); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[4],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("picture %.1f s: %d models, %d cards%s%s\n",clock(),forest.trees(),forest.cards(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
