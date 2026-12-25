// What the floating rocks of a planet (Isles.h) cost and how they look, on a headless GLES 3 context: no browser, no trees, no clouds.
//   genesis_isles_check worlds.json ID OUT_PREFIX [WIDTH HEIGHT]
// OUT_PREFIX-NAME.jpg for every view and a table for each: draw calls, triangles, pixels shaded in screens, looks into noise and into textures a pixel, processor
// time of prepare(), time of each part with glFinish. Software GL runs shaders on the processor: its times tell how much work a shader is, not what a video card
// takes; calls, triangles and screens are the same on every machine.
// VIEW="name,lat,lon,distance,tilt,heading[;...]" other views; SUN="lat,lon" over which the star stands; CACHE=folder: rocks and ground are kept there and used
// again; LEAN=1 as a phone draws them; TIME=n pictures for the time of a part, the least of them counts; BARE=1 only pictures; ONLY=part (rocks, water, bow, mist).
// The nested maps of the sun lie as SunShade of Shade.h lays them; all four are drawn, the viewer draws two of them in a frame.
#include "Isles.h"
#include "../planet/Imagine.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <set>
#include <thread>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx;
using gw::Vec; using aiverse::render::float3; using aiverse::render::float4; using aiverse::render::mat4;

// What goes to GL is counted on its way: which part of the layer draws is told from the text of its shader.
enum Part { Other, Rocks, Cast, Water, Bow, Mist, kParts };
static const char* kPartNames[]={"other","rocks","shadow","water","bow","mist"};
struct Count { long calls=0; double corners=0, ms=0; };
static struct Meter {
    std::mutex lock; std::map<GLuint,Part> shader, program; Part now=Other; Count part[kParts]; int corners=6; bool counting=false, adding=false, timing=false, drawing=true; int only=-1; Part last=Other; std::chrono::steady_clock::time_point since;
    void clear() { for (auto& p:part) p={}; last=Other; since=std::chrono::steady_clock::now(); }
    void tick() { glFinish(); const auto t=std::chrono::steady_clock::now(); part[last].ms+=std::chrono::duration<double,std::milli>(t-since).count(); since=t; }
    template<class Go> void draw(double corners, const Go& go) {
        if (timing && now!=last) { tick(); last=now; }
        if (only>=0 && now!=only) return; part[now].calls++; part[now].corners+=corners; if (!drawing) return;
        if (!adding || now==Cast) { go(); return; }
        const bool was=glIsEnabled(GL_BLEND); GLint q[4]; glGetIntegerv(GL_BLEND_SRC_RGB,q); glGetIntegerv(GL_BLEND_DST_RGB,q+1); glGetIntegerv(GL_BLEND_SRC_ALPHA,q+2); glGetIntegerv(GL_BLEND_DST_ALPHA,q+3); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE); go(); glBlendFuncSeparate(GLenum(q[0]),GLenum(q[1]),GLenum(q[2]),GLenum(q[3])); if (!was) glDisable(GL_BLEND);
    }
} meter;
template<class F> static F real(const char* name) { return reinterpret_cast<F>(dlsym(RTLD_NEXT,name)); }
static void swap(std::string& s, const std::string& a, const std::string& b) { for (std::size_t i=0;(i=s.find(a,i))!=std::string::npos;i+=b.size()) s.replace(i,a.size(),b); }
extern "C" {
void glShaderSource(GLuint sh, GLsizei n, const GLchar* const* text, const GLint* len) {
    static const auto go=real<void(*)(GLuint,GLsizei,const GLchar* const*,const GLint*)>("glShaderSource"); std::string s; for (int i=0;i<n;++i) s+=len && len[i]>=0 ? std::string(text[i],std::size_t(len[i])) : std::string(text[i]);
    const auto has=[&](const char* q) { return s.find(q)!=std::string::npos; }; const Part p=has("a creeper is never thinner") ? Rocks : has("gl_Position=iClip*") ? Cast : has("wPath[max(i-1,0)]") ? Water : has("/96.*6.28") ? Bow : has("a.xyz+(x*q.x*") ? Mist : Other;
    if (p==Mist) meter.corners=has("gl_VertexID/24") ? 24 : 6;
    { const std::lock_guard<std::mutex> hold(meter.lock); if (p) meter.shader[sh]=p; else meter.shader.erase(sh); }
    // The same shader, but its colour is what it has done: pixels, looks into the noise of numbers, into textures. Thrown away pixels have been worked out too.
    if (meter.counting && has("out vec4 o_color") && has("U0")) { swap(s,"discard;","return;"); swap(s,"vec4 knots(vec3 p){","vec4 knots(vec3 p){ kn+=1.;"); const auto at=s.find("layout(std140) uniform U1"), end=s.rfind("void main(){");
        s.replace(end,11,"void main_()"); s+="\nvoid main(){ main_(); o_color=vec4(1.,kn,kt,0.); }\n"; s.insert(at==std::string::npos ? 0 : at,"float kn=0.,kt=0.;\n#define texelFetch(a,b,c) (kt+=1.,texelFetch(a,b,c))\n#define textureLod(a,b,c) (kt+=1.,textureLod(a,b,c))\n#define texture(a,b) (kt+=1.,texture(a,b))\n"); }
    const char* t=s.c_str(); go(sh,1,&t,nullptr); }
void glAttachShader(GLuint p, GLuint s) { static const auto go=real<void(*)(GLuint,GLuint)>("glAttachShader"); { const std::lock_guard<std::mutex> hold(meter.lock); if (const auto i=meter.shader.find(s); i!=meter.shader.end()) meter.program[p]=i->second; } go(p,s); }
void glUseProgram(GLuint p) { static const auto go=real<void(*)(GLuint)>("glUseProgram"); { const std::lock_guard<std::mutex> hold(meter.lock); const auto i=meter.program.find(p); meter.now=i==meter.program.end() ? Other : i->second; } go(p); }
void glDrawArrays(GLenum m, GLint f, GLsizei n) { static const auto go=real<void(*)(GLenum,GLint,GLsizei)>("glDrawArrays"); meter.draw(n,[&] { go(m,f,n); }); }
void glDrawElements(GLenum m, GLsizei n, GLenum t, const void* i) { static const auto go=real<void(*)(GLenum,GLsizei,GLenum,const void*)>("glDrawElements"); meter.draw(n,[&] { go(m,n,t,i); }); }
void glDrawElementsInstanced(GLenum m, GLsizei n, GLenum t, const void* i, GLsizei k) { static const auto go=real<void(*)(GLenum,GLsizei,GLenum,const void*,GLsizei)>("glDrawElementsInstanced"); meter.draw(double(n)*k,[&] { go(m,n,t,i,k); }); }
}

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

struct Knot { float at[3], normal[3], look[4]; };
struct Piece { Vec middle; gfx::BufferHandle knots; };
static const char* kGroundVs=R"(
layout(std140) uniform U0 { vec4 gAt, gX, gY, gZ; mat4 gClip; };
layout(location=0) in vec3 a_at; layout(location=1) in vec3 a_n; layout(location=2) in vec4 a_look; out vec3 v_pos; out vec3 v_n; out vec4 v_look;
vec3 turned(vec3 p){ return vec3(dot(gX.xyz,p),dot(gY.xyz,p),dot(gZ.xyz,p)); }
void main(){ v_pos=gAt.xyz+turned(a_at)/gAt.w; v_n=turned(a_n); v_look=a_look; gl_Position=gX.w>.5?gClip*vec4(v_pos,1.):u_viewProj*vec4(place(v_pos),1.); }
)";
static const char* kGroundFs=R"(
in vec3 v_pos; in vec3 v_n; in vec4 v_look; layout(location=0) out vec4 o;
void main(){ vec3 p=v_pos*gAt.w, up=normalize(p+aEye.xyz), N=normalize(v_n), V=normalize(-v_pos), c=v_look.rgb, L, T; float mu=dot(up,aTo.xyz); bool water=v_look.a<-.02; if(water) { c=vec3(.012,.03,.035); N=up; }
  L=c*(airSun(length(p+aEye.xyz),mu)*smoothstep(-.02,.03,mu)*max(dot(N,aTo.xyz),0.)*sunShade(v_pos,up)+airSky(mu)*(.5+.5*dot(N,up)))*.31831;
  if(water){ vec3 r=reflect(-V,up), M, t2; r=normalize(r+up*.02); airHaze(r,1e30,M,t2); float fr=.02+.98*pow(1.-max(dot(V,up),0.),5.); L=mix(L,M,fr); }
  vec3 H; airHaze(-V,length(p),H,T); o=vec4(rtsEncodeScene(L*T+H),1.); }
)";
static const char* kSkyFs=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz), L, T; airHaze(d,1e30,L,T); o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

struct View { std::string name; double lat, lon, distance, tilt, heading; };

int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"genesis_isles_check worlds.json ID OUT_PREFIX [WIDTH HEIGHT]\n"); return 2; }
    const auto now=[] { return std::chrono::steady_clock::now(); }; const auto ms=[](auto a, auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); }; std::setvbuf(stdout,nullptr,_IOLBF,0);
    const std::string all=file(argv[1]); auto from=all.find("\""+std::string(argv[2])+"\":"); if (from==std::string::npos) { std::fprintf(stderr,"no such planet\n"); return 1; }
    const auto open=all.find('{',from); std::size_t close=open; int deep=0; do { deep+=all[close]=='{'; deep-=all[close]=='}'; ++close; } while (deep); const std::string numbers=all.substr(open,close-open);
    const int width=1024; const auto made=gp::imagine(numbers,width); const std::string& text=made.globe; if (text.empty()) { std::fprintf(stderr,"no such numbers\n"); return 1; }
    const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; q.reserve(v.size()/3*4); for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; }; const auto life=rgba(made.life), soil=rgba(made.ground);
    const auto surfaceOf=[&] { return gp::open({text,width,width/2,made.relief.data(),{width/2,width/4,life.data()},{width/2,width/4,soil.data()},{},{}}); };
    std::vector<std::unique_ptr<gp::Surface>> hands; for (int i=0;i<2;++i) hands.push_back(surfaceOf()); const gp::Surface& ground=*hands[0]; const double R=ground.radius(), rad=gp::kPi/180;
    const auto many=[&](std::size_t n, auto&& work) { std::atomic<std::size_t> next{0}; std::vector<std::thread> t; for (auto& h:hands) t.emplace_back([&,s=h.get()] { for (std::size_t i;(i=next++)<n;) work(i,*s); }); for (auto& q:t) q.join(); };
    const auto number=[&](const std::string& in, const std::string& key, double other, std::size_t at=0) { const auto i=in.find("\""+key+"\":",at); return i==std::string::npos ? other : std::atof(in.c_str()+i+key.size()+3); };
    const auto isles=numbers.find("\"isles\":"); if (isles==std::string::npos) { std::fprintf(stderr,"no islands there\n"); return 1; }
    gp::IslePlace place{number(numbers,"lat",0,isles),number(numbers,"lon",0,isles),number(numbers,"along",0,isles),number(numbers,"floor",0,isles),std::uint32_t(number(numbers,"seed",1,isles)),number(numbers,"wide",0,isles)};
    float soilColor[3]{.29f,.21f,.13f}, rockColor[3]{.20f,.19f,.17f};
    const bool lean=std::getenv("LEAN"), bare=std::getenv("BARE"); const int times=std::getenv("TIME") ? std::atoi(std::getenv("TIME")) : 3; int only=-1; if (const char* o=std::getenv("ONLY")) for (int i=0;i<kParts;++i) if (o==std::string(kPartNames[i])) only=i;
    std::vector<View> views; { std::string s=std::getenv("VIEW") ? std::getenv("VIEW") : "crowd,15.1192,-40.4674,14943,85,68;arches,14.7553,-40.6545,2549,85,47;isles,14.8018,-40.2992,12000,84,95"; s+=';'; for (std::size_t i=0, e;(e=s.find(';',i))!=std::string::npos;i=e+1) { char name[64]; View v; if (std::sscanf(s.c_str()+i,"%63[^,],%lf,%lf,%lf,%lf,%lf",name,&v.lat,&v.lon,&v.distance,&v.tilt,&v.heading)==6) { v.name=name; views.push_back(v); } } }
    double sunLat=10, sunLon=-95; if (const char* s=std::getenv("SUN")) std::sscanf(s,"%lf,%lf",&sunLat,&sunLon);
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    gw::CloudAir::lean=lean; auto dev=gfx::createGLDevice(gfx::Backend::GLES3); const int W=argc>5 ? std::atoi(argv[4]) : 1280, H=argc>5 ? std::atoi(argv[5]) : 720; dev->beginFrame(W,H);
    gw::CloudAir air; gw::AirModel gas; gas.rayleighPermille=number(text,"rayleighPermille",1000); gas.rayleighHeightM=number(text,"rayleighHeightM",8000); gas.miePermille=number(text,"miePermille",1000); gas.mieHeightM=number(text,"mieHeightM",1200); gas.ozone=true; if (const auto at=text.find("\"mieTint\":["); at!=std::string::npos) std::sscanf(text.c_str()+at+11,"%lf,%lf,%lf",&gas.mieTint[0],&gas.mieTint[1],&gas.mieTint[2]); if (!air.init(*dev)) return 1; air.set(gas,R); air.weather({0,0,1000,1},{},{});      // clear, the whole day comes through
    gw::Air lit; lit.sheets=&air; lit.airy=true;

    // The nested maps of the sun and the block the engine gives to every shader.
    const int kMaps=lean ? 3 : 4, side=lean ? 1024 : 2048; gfx::TextureDesc sd; sd.width=sd.height=side*2; sd.format=gfx::PixelFormat::Depth; sd.renderTarget=true; sd.filter=gfx::Filter::Nearest; const auto sunMap=dev->createTexture(sd);
    struct { mat4 viewProj, light, inverse; float4 sunDir, sunColor, sky, ground, fog, cam, shadow, quality, trace[4]; mat4 farther; float4 sunFar; } block{}; static_assert(sizeof block==464);
    const auto sun=[&] { dev->setTexture(0,sunMap); dev->setUniforms(1,&block,sizeof block); };

    // Two of the layer: one draws, the other tells what its shaders do.
    std::size_t planted=0; std::unique_ptr<gw::Isles> layer[2]; for (int i=0;i<(bare ? 1 : 2);++i) { meter.counting=i; layer[i]=std::make_unique<gw::Isles>(sun,[&](int) { return &lit; },[&](int, std::vector<gp::Grove> g) { planted=0; for (const auto& q:g) planted+=q.trees.size(); },lean); if (!layer[i]->init(*dev)) { std::fprintf(stderr,"%s\n",layer[i]->error().c_str()); return 1; } layer[i]->set(0,R,place,soilColor,rockColor); layer[i]->kinds=[&] { return ground.wood(); }; } meter.counting=false;
    const std::string vs=std::string(AIVERSE_GLSL_FRAME)+gw::kPlaceGlsl+kGroundVs, fs=std::string(AIVERSE_GLSL_FRAME)+gw::airGlsl(1)+gw::kShadowGlsl+"layout(std140) uniform U0 { vec4 gAt, gX, gY, gZ; mat4 gClip; };\n"+kGroundFs;
    gfx::ShaderDesc gd; gd.glslVertex=vs.c_str(); gd.glslFragment=fs.c_str(); gd.textureSlots=4; gd.uniformSlots=3; gd.label="ground"; const auto shader=dev->createShader(gd);
    gfx::PipelineDesc pd; pd.shader=shader; pd.stride=sizeof(Knot); pd.attrCount=3; pd.attrs[0]={0,gfx::VertexFormat::Float3,0}; pd.attrs[1]={1,gfx::VertexFormat::Float3,12}; pd.attrs[2]={2,gfx::VertexFormat::Float4,24}; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd); auto cd=pd; cd.depthOnly=true; cd.depthBiasConstant=3; cd.depthBiasSlope=3; const auto cast=dev->createPipeline(cd);
    gw::Program sky, film; if (!pipe.valid() || !cast.valid() || !sky.init(*dev,"sky",{gw::CloudAir::glsl(1)+kSkyFs,4,3,{gfx::PixelFormat::RGBA8}}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",std::string(dev->lastError()).c_str()); return 1; }
    constexpr int N=64, K=N+1; std::vector<std::uint16_t> index; for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (int k:{0,1,K+1,0,K+1,K}) index.push_back(std::uint16_t(j*K+i+k)); gfx::BufferDesc ib; ib.type=gfx::BufferType::Index; ib.size=index.size()*2; ib.data=index.data(); const auto indices=dev->createBuffer(ib);
    const auto scene=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"scene"), tally=gw::target(*dev,W,H,gfx::PixelFormat::RGBA16F,false,"tally"), shot=gw::target(*dev,W,H,gfx::PixelFormat::RGBA8,false,"shot"); gfx::TextureDesc z; z.width=W; z.height=H; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; const auto depth=dev->createTexture(z);
    const std::string cache=std::getenv("CACHE") ? std::getenv("CACHE") : ""; bool good=true; double clock=100;

    for (const auto& v:views) {
        gw::Frame f; f.width=W; f.height=H; const Vec aim=gp::direction(v.lat,v.lon), e0=gp::normalize(gp::cross(Vec{0,1,0},aim)), n0=gp::cross(aim,e0), foot=aim*(R+std::max(ground.height(aim,4),std::max(ground.sea(),-1e5))), ahead=n0*std::cos(v.heading*rad)+e0*std::sin(v.heading*rad);
        f.eye=foot+aim*(v.distance*std::cos(v.tilt*rad))-ahead*(v.distance*std::sin(v.tilt*rad)); const Vec up=gp::normalize(f.eye), east=gp::normalize(gp::cross(Vec{0,1,0},up)), north=gp::cross(up,east), look=gp::normalize(foot-f.eye); const double pitch=std::asin(gp::dot(look,up)), heading=std::atan2(gp::dot(look,east),gp::dot(look,north));
        f.radius=R; f.altitude=gp::length(f.eye)-R-std::max(ground.height(up,4),std::max(ground.sea(),-1e5)); f.pixels=1e6; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0; f.seconds=clock+=100; f.dt=1/60.f; f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=.62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
        f.sunColor={.85f,.85f,.86f}; f.unit=1; f.sun=f.toSceneAxis(gp::direction(sunLat,sunLon));
        int meshes=0; double most=0, took=0; for (int i=0;i<(bare ? 1 : 2);++i) {
            auto& l=*layer[i]; std::vector<gw::Want> wants; std::set<std::array<int,4>> asked; int still=0;
            for (int turn=0;still<120;++turn) { f.seconds+=1/60.; f.unit=std::max(std::min(f.altitude,l.nearest(0,f.eye,0)),.01); f.sun=f.toSceneAxis(gp::direction(sunLat,sunLon)); l.prepare(*dev,f); wants.clear(); l.wants(wants); if (wants.empty()) { ++still; continue; } still=0;
                std::vector<std::vector<std::uint8_t>> grown(wants.size()); many(wants.size(),[&](std::size_t k, const gp::Surface& s) { const auto& t=wants[k].tile; const std::string kept=cache.empty() ? "" : cache+"/"+std::to_string(t.level)+"_"+std::to_string(t.face)+"_"+std::to_string(t.x)+"_"+std::to_string(t.y); if (!kept.empty()) if (std::ifstream in(kept,std::ios::binary); in) { grown[k].assign(std::istreambuf_iterator<char>(in),{}); return; }
                    if (t.level>3) gp::growIsleGround(s,t,grown[k]); else gp::growIsle(t,grown[k]); if (!kept.empty()) { std::ofstream(kept+".part"+std::to_string(k),std::ios::binary).write(reinterpret_cast<const char*>(grown[k].data()),std::streamsize(grown[k].size())); std::filesystem::rename(kept+".part"+std::to_string(k),kept); } });
                for (std::size_t k=0;k<wants.size();++k) { const auto a=now(); l.give(*dev,0,wants[k].tile,grown[k].data(),grown[k].size()); if (!i && wants[k].tile.level<=3) { ++meshes; most=std::max(most,ms(a,now())); took+=ms(a,now()); } } }
        }
        const auto lens=gw::Lens::of(f); air.prepare(*dev,f,lens); lit.block=air.block(); auto& b=lit.block; b.eye={0,float(gp::length(f.eye)),0,float(f.altitude)}; b.to={f.sun.x,f.sun.y,f.sun.z,.004185f}; b.ozone.w=1;
        block.viewProj=f.camera.proj(float(W)/float(H),false)*f.camera.view(); block.sunDir={f.sun.x,f.sun.y,f.sun.z,0}; block.quality={4,2,1.f/2048,.01f}; block.shadow={0,.5f,.5f,1.f/2048};

        // Ground.
        std::vector<gp::Tile> cuts; const double pixel=2*std::tan(double(f.camera.fovY)/2)/H, low=gp::length(f.eye)-f.altitude; const auto cut=[&](auto&& self, const gp::Tile& t) -> void { const double s=t.side(R), d=std::max(gp::length(t.at(.5,.5)*low-f.eye)-s*.75,0.0); if (d>130000) return; if (t.level<20 && s/N>std::max(d*pixel*4,.5)) { for (int i=0;i<4;++i) self(self,{t.face,t.level+1,t.x*2+(i&1),t.y*2+(i>>1)}); return; } if (f.needed(t.at(.5,.5)*low,s)>0 || d<40000) cuts.push_back(t); }; for (int i=0;i<6;++i) cut(cut,{i,0,0,0});
        std::vector<std::vector<Knot>> knots(cuts.size()); std::vector<Vec> mids(cuts.size()); many(cuts.size(),[&](std::size_t at, const gp::Surface& s) { const auto t=cuts[at]; const std::string kept=cache.empty() ? "" : cache+"/g"+std::to_string(t.face)+"_"+std::to_string(t.level)+"_"+std::to_string(t.x)+"_"+std::to_string(t.y); knots[at].resize(K*K); if (!kept.empty()) if (std::ifstream in(kept,std::ios::binary); in && in.read(reinterpret_cast<char*>(&mids[at]),sizeof(Vec)) && in.read(reinterpret_cast<char*>(knots[at].data()),K*K*sizeof(Knot))) return;
            std::vector<double> h((N+3)*(N+3)); std::vector<gp::Cover> c(h.size()); s.fill(t,N,h.data(),c.data()); std::vector<Vec> p(h.size()); for (int j=0;j<N+3;++j) for (int i=0;i<N+3;++i) p[std::size_t(j*(N+3)+i)]=t.at(double(i-1)/N,double(j-1)/N)*(R+std::max(h[std::size_t(j*(N+3)+i)],s.sea())); const Vec mid=mids[at]=p[std::size_t((N/2+1)*(N+3)+N/2+1)];
            for (int j=0;j<K;++j) for (int i=0;i<K;++i) { const std::size_t a=std::size_t((j+1)*(N+3)+i+1); const Vec q=p[a]-mid, n=gp::normalize(gp::cross(p[a+1]-p[a-1],p[a+N+3]-p[a-N-3])); const auto lin=[&](int m) { const float x=c[a].color[m]/255.f; return x*x; }; knots[at][std::size_t(j*K+i)]={{float(q.x),float(q.y),float(q.z)},{float(n.x),float(n.y),float(n.z)},{lin(0),lin(1),lin(2),h[a]<s.sea() || c[a].lake>127 ? -1.f : 0.f}}; }
            if (!kept.empty()) { std::ofstream o(kept,std::ios::binary); o.write(reinterpret_cast<const char*>(&mid),sizeof(Vec)); o.write(reinterpret_cast<const char*>(knots[at].data()),K*K*sizeof(Knot)); } });
        std::vector<Piece> pieces; for (std::size_t i=0;i<cuts.size();++i) { gfx::BufferDesc d; d.size=knots[i].size()*sizeof(Knot); d.data=knots[i].data(); pieces.push_back({mids[i],dev->createBuffer(d)}); }
        const auto lay=[&](bool sunward) { dev->setPipeline(sunward ? cast : pipe); if (!sunward) { sun(); lit.bind(*dev,1); } dev->setIndexBuffer(indices); for (const auto& q:pieces) { struct { float4 at, x, y, z; mat4 clip; } u; const auto o=f.toScene(q.middle); const auto r=[&](int k, float w) { return float4{float(f.turn[k].x),float(f.turn[k].y),float(f.turn[k].z),w}; }; u={{o.x,o.y,o.z,float(f.unit)},r(0,sunward ? 1.f : 0.f),r(1,0),r(2,0),f.sunClip}; dev->setUniforms(0,&u,sizeof u); dev->setVertexBuffer(q.knots); dev->drawIndexed(std::uint32_t(index.size())); } };

        // The maps, as SunShade::look() lays them.
        double half[4], cx[4], cy[4]; const Vec s=gp::normalize(f.toBodyAxis(f.sun)), X=gp::normalize(gp::cross(Vec{0,0,1},s)), Y=gp::cross(s,X), way=look-up*gp::dot(look,up), flat=gp::normalize(way), down=up*-f.altitude; const double steep=-gp::dot(look,up), far=steep>1e-3 ? f.altitude*gp::length(way)/steep : 1e12, first=std::min(far,f.altitude*2.2), slant=std::hypot(f.altitude,first);
        half[0]=std::exp2(std::round(2*std::log2(std::min(slant*.75,4e4)))*.5); const double wide=std::clamp(half[0]*std::pow(4.,kMaps-1),160.,3e5), step=std::pow(std::max(wide/half[0],1.2),1./(kMaps-1)); for (int i=1;i<kMaps;++i) half[i]=half[i-1]*step;
        for (int i=0;i<kMaps;++i) { const Vec c=down+flat*(i ? std::min(far,half[i]*.75) : first); cx[i]=gp::dot(X,c); cy[i]=gp::dot(Y,c); } const double reach=half[kMaps-1]*1.5+600, mid=gp::dot(s,down+flat*std::min(far,half[kMaps-1]*.75));
        const auto row=[&](mat4& m, int r, float3 a, double k, double w) { m.at(r,0)=float(a.x*k); m.at(r,1)=float(a.y*k); m.at(r,2)=float(a.z*k); m.at(r,3)=float(w); }; const auto sx=f.toSceneAxis(X), sy=f.toSceneAxis(Y), sz=f.toSceneAxis(s); mat4 base; row(base,0,sx,1,0); row(base,1,sy,1,0); row(base,2,sz,-f.unit/reach,mid/reach); row(base,3,{0,0,0},0,1); block.light=base; block.sunFar={float(kMaps),2.f/float(side)*1.5f,float(2*reach/f.unit),float(20/(2*reach))};
        float l4[4][4]{}; for (int i=0;i<kMaps;++i) { l4[i][0]=float(cx[i]/f.unit); l4[i][1]=float(cy[i]/f.unit); l4[i][2]=float(f.unit/half[i]); } std::memcpy(block.farther.m,l4,sizeof l4);
        const auto shadows=[&](bool land, gw::Isles& l, Count* each) { gfx::PassDesc p; p.depthTarget=sunMap; p.clearColorEnabled=false; dev->beginPass(p); for (int i=0;i<kMaps;++i) { dev->setViewport({(i&1)*side,(1-(i>>1))*side,side,side}); f.sunClip=base; row(f.sunClip,0,sx,f.unit/half[i],-cx[i]/half[i]); row(f.sunClip,1,sy,f.unit/half[i],-cy[i]/half[i]); f.column={i,half[i],2*half[i]/side,cx[i],cy[i],X,Y}; if (land) lay(true); if (each) meter.clear(); l.shadow(*dev,f); if (each) { meter.tick(); each[i]=meter.part[Cast]; } } f.column={}; dev->endPass(); };
        const auto world=[&](gfx::TextureHandle to) { gfx::PassDesc p; p.colorTarget=to; p.depthTarget=depth; dev->beginPass(p); const float4 u[4]={{lens.wide[0],lens.wide[1],0,0},{},{},{}}; float4 w[4]={u[0]}; int k=1; for (const Vec& a:{lens.x,lens.y,lens.z}) { const auto q=f.toSceneAxis(a); w[k++]={q.x,q.y,q.z,0}; } sky.use(*dev); lit.bind(*dev,1); dev->setUniforms(0,w,sizeof w); dev->draw(3); lay(false); };

        auto& l=*layer[0]; l.prepare(*dev,f); shadows(true,l,nullptr); world(scene); meter.only=only; l.opaque(*dev,f); l.blend(*dev,f); meter.only=-1; dev->endPass();
        { gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,scene); dev->draw(3); dev->endPass(); } dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { good&=w>0 && stbi_write_jpg((std::string(argv[3])+"-"+v.name+".jpg").c_str(),w,h,4,out.data(),93); });
        std::printf("\n%s: %.0f m over the ground, %d x %d, %zu pieces of ground, %zu trees asked for, %.0f MB of rocks, %d meshes came (taking one %.1f ms, at most %.1f) %s\n",v.name.c_str(),f.altitude,W,H,pieces.size(),planted,l.bytes()/1e6,meshes,took/std::max(meshes,1),most,std::string(dev->lastError()).c_str());
        if (!bare) {
            std::vector<double> t; for (int i=0;i<200;++i) { f.seconds+=1/60.; const auto a=now(); l.prepare(*dev,f); t.push_back(ms(a,now())); } std::sort(t.begin(),t.end()); std::vector<double> n; for (int i=0;i<200;++i) { const auto a=now(); l.nearest(0,f.eye,0); n.push_back(ms(a,now())); } std::sort(n.begin(),n.end());
            std::vector<double> q; meter.drawing=false; world(scene); for (int i=0;i<50;++i) { const auto a=now(); l.opaque(*dev,f); l.blend(*dev,f); q.push_back(ms(a,now())); } dev->endPass(); meter.drawing=true; std::sort(q.begin(),q.end()); std::printf("  processor: prepare %.2f ms, nearest %.2f ms, giving the calls of the picture %.2f ms\n",t[100],n[100],q[25]);
            Count best[kParts], maps[4]; for (auto& p:best) p.ms=1e9; for (auto& m:maps) m.ms=1e9;
            for (int i=0;i<times;++i) { Count each[4]; meter.timing=true; shadows(false,l,each); meter.timing=false; for (int k=0;k<kMaps;++k) if (each[k].ms<maps[k].ms) maps[k]=each[k]; world(scene); glFinish(); meter.clear(); meter.timing=true; l.opaque(*dev,f); l.blend(*dev,f); meter.tick(); meter.timing=false; dev->endPass(); for (int k=0;k<kParts;++k) if (meter.part[k].ms<best[k].ms) best[k]=meter.part[k]; }
            // What the shaders did: the layer that counts, over the depth of the same picture.
            auto& c=*layer[1]; meter.counting=true; shadows(true,l,nullptr);      // shaders are written when they are first used: those of the first layer have been by now
            double did[kParts][3]{}; for (const int part:{int(Rocks),int(Water),int(Bow),int(Mist)}) {
                world(scene); if (part!=Rocks) l.opaque(*dev,f); dev->endPass(); gfx::PassDesc p; p.colorTarget=tally; p.depthTarget=depth; p.clearDepthEnabled=false; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); meter.only=part; meter.adding=true; c.prepare(*dev,f); if (part==Rocks) c.opaque(*dev,f); else c.blend(*dev,f); meter.only=-1; meter.adding=false;
                glFinish(); std::vector<float> px(std::size_t(W*H*4)); glReadPixels(0,0,W,H,GL_RGBA,GL_FLOAT,px.data()); dev->endPass(); for (std::size_t i=0;i<px.size();++i) if (i%4<3) did[part][i%4]+=px[i]/(double(W)*H); }
            std::printf("  %-8s %6s %10s %8s %9s %9s %8s\n","part","calls","triangles","screens","knots/px","looks/px","ms here"); for (int k:{int(Rocks),int(Water),int(Bow),int(Mist)}) { const double n_=std::max(did[k][0],1e-9); std::printf("  %-8s %6ld %10.0f %8.2f %9.1f %9.1f %8.0f",kPartNames[k],best[k].calls,best[k].corners/3,did[k][0],did[k][1]/n_,did[k][2]/n_,best[k].ms); if (k==Mist) std::printf("   %.0f puffs",best[k].corners/meter.corners); std::printf("\n"); }
            for (int k=0;k<kMaps;++k) std::printf("  shadow %d %6ld %10.0f   half %6.0f m, texel %5.1f m %14.0f ms\n",k,maps[k].calls,maps[k].corners/3,half[k],2*half[k]/side,maps[k].ms);
        }
        for (auto& p:pieces) dev->destroyBuffer(p.knots); dev->endFrame(); dev->beginFrame(W,H);
    }
    dev->endFrame(); return good ? 0 : 1;
}
