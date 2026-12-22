// Stills of the forest layer alone, over ground that is only a coloured mesh, on a headless GLES 3 context.
//   genesis_forest_check MAPS PLANTS OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [LENS_DEG [LEVEL]]]
// MAPS: a folder written by genesis_globe. PLANTS: examples/atlas/plants with its pictures turned into png:
//   for f in examples/atlas/plants/*.webp; do python3 -c "import sys;from PIL import Image;Image.open(sys.argv[1]).save(sys.argv[2])" $f PLANTS/$(basename $f .webp).png; done
// LEVEL: every tree as this model, 0 the finest .. 2, 3 as a card; to compare the distances side by side.
// ALTITUDE_M: above the ground. PITCH: degrees above the horizon, -90 looks down. SUN_ELEVATION at that place.
#include "Forest.h"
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

/// The maps as they are and the density of the wood by its rule, as every Surface should write it.
struct Wooded final : gp::Surface {
    std::unique_ptr<gp::Surface> base; const Image& ground; gp::Wood wood; double warm[2]{}, lapse=6.5;
    Wooded(std::unique_ptr<gp::Surface> b, const Image& g) : base(std::move(b)), ground(g) {}
    double radius() const override { return base->radius(); }
    double sea() const override { return base->sea(); }
    double height(Vec d, double step) const override { return base->height(d,step); }
    double summer(Vec d) const {
        const double u=(gp::longitude(d)+180)/360*ground.w-.5, v=(90-gp::latitude(d))/180*ground.h-.5, x=std::floor(u), y=std::floor(v);
        const auto at=[&](double i, double j) { return ground.p[(std::size_t(std::clamp(int(j),0,ground.h-1))*std::size_t(ground.w)+std::size_t((int(i)%ground.w+ground.w)%ground.w))*4+1]/255.0; };
        const double k=gp::wood::mix(gp::wood::mix(at(x,y),at(x+1,y),u-x),gp::wood::mix(at(x,y+1),at(x+1,y+1),u-x),v-y); return gp::wood::mix(warm[0],warm[1],k);
    }
    void fill(const gp::Tile& t, int n, double* h, gp::Cover* c) const override {
        base->fill(t,n,h,c); const int W=n+3; const double step=t.side(radius())/n, sea=base->sea();
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) {
            const auto at=[&](int a, int b) { return h[std::clamp(b,0,W-1)*W+std::clamp(a,0,W-1)]; }; gp::Cover& q=c[j*W+i];
            const double dx=(at(i+1,j)-at(i-1,j))/(2*step), dy=(at(i,j+1)-at(i,j-1))/(2*step), here=at(i,j); const Vec d=t.at(double(i-1)/n,double(j-1)/n);
            const double cave=(at(i+1,j)+at(i-1,j)+at(i,j+1)+at(i,j-1)-4*here)/step;
            gp::WoodSite s; s.map=q.trees/255.0; s.steep=std::hypot(dx,dy); s.moist=std::clamp(cave*.45,-.12,.30); s.warmC=summer(d); if (std::isfinite(sea)) s.aboveSeaM=here-sea;
            q.trees=std::uint8_t(std::lround(gp::woodShare(d,radius(),wood,s,step)*255));
        }
    }
};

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
    const std::string maps=std::string(argv[1])+"/", plants=std::string(argv[2])+"/", text=file(maps+"globe.json");
    const auto number=[&](const std::string& key, double other, std::size_t from=0) { const auto i=text.find("\""+key+"\":",from); return i==std::string::npos ? other : std::atof(text.c_str()+i+key.size()+3+(text[i+key.size()+3]=='[')); };
    const auto word=[&](const std::string& key, std::size_t from) { const auto i=text.find("\""+key+"\":\"",from)+key.size()+4; return text.substr(i,text.find('"',i)-i); };
    const auto triple=[&](const std::string& key, std::size_t from, float* to) { const char* s=text.c_str()+text.find("\""+key+"\":[",from)+key.size()+4; for (int i=0;i<3;++i) { char* e; to[i]=std::strtof(s,&e); s=e+1; } };

    Image life(maps+"life.jpg"), soil(maps+"ground.jpg");
    int size=0; const std::string packed=file(maps+"height.bin"); char* relief=stbi_zlib_decode_malloc(packed.data(),int(packed.size()),&size);
    const int width=int(number("width",2048)); if (!life.p || !soil.p || size!=width*width) { std::fprintf(stderr,"no maps in %s\n",maps.c_str()); return 1; }
    Wooded ground(gp::open({text,width,width/2,reinterpret_cast<std::uint8_t*>(relief),life.view(),soil.view(),{},{}}),soil); std::free(relief);
    const auto canopy=text.find("\"canopy\":{"); if (canopy==std::string::npos) { std::fprintf(stderr,"no trees grow there\n"); return 1; }
    auto plan=gw::ForestPlan::of(number("heightM",20,canopy),number("crownM",10,canopy),word("habit",canopy),word("leaf",canopy));
    triple("leafColor",canopy,plan.leaf); triple("stemColor",canopy,plan.bark); float warm[3]; triple("warmC",0,warm); ground.warm[0]=double(warm[0]); ground.warm[1]=double(warm[1]); ground.wood=plan.wood;
    plan.air.rayleighPermille=number("rayleighPermille",1000); plan.air.rayleighHeightM=number("rayleighHeightM",8000); plan.air.miePermille=number("miePermille",1000); plan.air.mieHeightM=number("mieHeightM",1200); plan.air.ozone=true;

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
    gw::ForestQuality quality; if (argc>13) for (int i=0;i<3;++i) quality.models[i]=std::atoi(argv[13])<=i ? 60 : 0;
    gw::Forest forest(light,quality); forest.instant(true); forest.shadowReach(shadow);
    if (!forest.init(*dev)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    for (const auto& k:plan.kinds) {
        const std::string raw=file(plants+k.model+".bin"); int n=0; char* bin=stbi_zlib_decode_malloc(raw.data(),int(raw.size()),&n); const bool palm=k.model=="palm";
        Image a(plants+(palm ? "foliage.png" : "leaves.png")), b(plants+(palm ? "relief.png" : "leaves-relief.png")), c(plants+(palm ? "bark.png" : k.model=="spruce" ? "bark-spruce.png" : "bark-oak.png"));
        if (!bin || !a.p || !b.p || !c.p || !forest.model(*dev,k.model,{{bin,std::size_t(n)},a.view(),b.view(),c.view(),palm ? 11.0 : 0.0,palm ? 3.1 : 0.0})) { std::fprintf(stderr,"no model %s: %s\n",k.model.c_str(),forest.error().c_str()); return 1; }
        std::free(bin);
    }
    if (!forest.add(0,plan)) { std::fprintf(stderr,"%s\n",forest.error().c_str()); return 1; }
    std::printf("models %.1f s, ",clock());
    std::size_t planted=0, tiles=0;
    for (;;) { forest.prepare(*dev,f); const auto n=forest.needs(1000); if (n.empty()) break; for (const auto& q:n) { auto g=gp::plant(ground,q.tile,plan.wood,q.close); planted+=g.trees.size(); ++tiles; forest.give(q,std::move(g)); } }
    std::printf("%zu trees planted in %zu tiles %.2f s, ",planted,tiles,clock());

    // Ground mesh.
    constexpr int N=48, W=N+1; std::vector<Piece> pieces; const double pixel=2*std::tan(double(f.camera.fovY)/2)/f.height;
    const auto cut=[&](auto&& self, const gp::Tile& t) -> void {
        const Vec m=t.at(.5,.5); const double s=t.side(R), foot=gp::length(f.eye)-alt, d=std::max(gp::length(m*foot-f.eye)-s*.75,0.0), horizon=std::sqrt(2*R*(alt+9000))+4e5;
        if (d>horizon) return;
        if (t.level<22 && s/N>std::max(d*pixel*6,.12)) { for (int i=0;i<4;++i) self(self,{t.face,t.level+1,t.x*2+(i&1),t.y*2+(i>>1)}); return; }
        std::vector<double> h((N+3)*(N+3)); std::vector<gp::Cover> c(h.size()); ground.fill(t,N,h.data(),c.data()); std::vector<Knot> k(std::size_t(W*W)); std::vector<Vec> p(h.size());
        for (int j=0;j<N+3;++j) for (int i=0;i<N+3;++i) p[std::size_t(j*(N+3)+i)]=t.at(double(i-1)/N,double(j-1)/N)*(R+std::max(h[std::size_t(j*(N+3)+i)],ground.sea()));
        const Vec mid=p[std::size_t((N/2+1)*(N+3)+N/2+1)];
        for (int j=0;j<W;++j) for (int i=0;i<W;++i) {
            const std::size_t a=std::size_t((j+1)*(N+3)+i+1); const Vec q=p[a]-mid, n=gp::normalize(gp::cross(p[a+1]-p[a-1],p[a+N+3]-p[a-N-3])); const double g=c[a].grass/255.0, w=c[a].snow/255.0;
            const auto mix=gp::wood::mix; const bool wet=h[a]<ground.sea();
            k[std::size_t(j*W+i)]={{float(q.x),float(q.y),float(q.z)},{float(n.x),float(n.y),float(n.z)},{float(mix(mix(.17,.055,g),.8,w)),float(mix(mix(.12,.085,g),.82,w)),float(mix(mix(.07,.022,g),.85,w)),wet ? -1.f : c[a].trees/255.f}};
        }
        gfx::BufferDesc b; b.size=k.size()*sizeof(Knot); b.data=k.data(); pieces.push_back({mid,dev->createBuffer(b)});
    };
    for (int i=0;i<6;++i) cut(cut,{i,0,0,0});
    std::vector<std::uint16_t> index; for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (int k:{0,1,W+1,0,W+1,W}) index.push_back(std::uint16_t(j*W+i+k));
    gfx::BufferDesc ib; ib.type=gfx::BufferType::Index; ib.size=index.size()*2; ib.data=index.data(); const auto indices=dev->createBuffer(ib);
    const std::string vs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+kGroundVs, fs=std::string(gw::kPlaceGlsl)+gw::Forest::kShared()+gw::CloudAir::glsl(5)+kShade+gw::Forest::groundGlsl(3)+kGroundFs;
    gfx::ShaderDesc gd; gd.glslVertex=vs.c_str(); gd.glslFragment=fs.c_str(); gd.textureSlots=8; gd.uniformSlots=5; gd.label="ground"; const auto shader=dev->createShader(gd);
    gfx::PipelineDesc pd; pd.shader=shader; pd.stride=sizeof(Knot); pd.attrCount=3; pd.attrs[0]={0,gfx::VertexFormat::Float3,0}; pd.attrs[1]={1,gfx::VertexFormat::Float3,12}; pd.attrs[2]={2,gfx::VertexFormat::Float4,24}; pd.cull=gfx::CullMode::None;
    const auto pipe=dev->createPipeline(pd); auto cd=pd; cd.depthOnly=true; cd.depthBiasConstant=3; cd.depthBiasSlope=3; const auto cast=dev->createPipeline(cd);
    gw::Program sky, film; if (!pipe.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::CloudAir::glsl(5)+kSkyFs,8,3,{gfx::PixelFormat::RGBA8}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    gw::CloudAir air; const auto lens=gw::Lens::of(f); air.init(*dev); air.set(plan.air,R); air.prepare(*dev,f,lens);
    const auto lay=[&](gfx::PipelineHandle p, bool sunward) {
        dev->setPipeline(p); if (!sunward) { light.bind(*dev,0); air.bind(*dev,5); forest.bindGround(*dev,0,3); } forest.bindShared(*dev,f,0,sunward); dev->setIndexBuffer(indices);
        for (const auto& q:pieces) { const aiverse::render::float4 u[2]={gw::pack(q.middle-f.eye),{sunward ? 1.f : 0.f,0,0,0}}; dev->setUniforms(0,u,sizeof u); dev->setVertexBuffer(q.knots); dev->drawIndexed(std::uint32_t(index.size())); } };
    std::printf("ground %.1f s, ",clock());
    { gfx::PassDesc p; p.depthTarget=shadowMap; dev->beginPass(p); lay(cast,true); forest.shadow(*dev,f); dev->endPass(); }
    const auto big=gw::target(*dev,f.width*2,f.height*2,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    gfx::TextureDesc z; z.width=f.width*2; z.height=f.height*2; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; const auto depth=dev->createTexture(z);
    gfx::PassDesc p; p.colorTarget=big; p.depthTarget=depth; dev->beginPass(p);
    { aiverse::render::float4 u[5]={{lens.wide[0],lens.wide[1],0,0},gw::pack(lens.x),gw::pack(lens.y),gw::pack(lens.z),{}}; sky.use(*dev); air.bind(*dev,5); dev->setUniforms(0,u,sizeof u); dev->draw(3); }
    lay(pipe,false); forest.opaque(*dev,f); dev->endPass();
    p={}; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,big); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[3],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("picture %.1f s: %d models, %d cards%s%s\n",clock(),forest.trees(),forest.cards(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
