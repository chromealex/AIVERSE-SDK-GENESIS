// Stills of the ice alone on a bare sphere, on a headless GLES 3 context: tiles of the ground with ice, a plain sea, no viewer.
//   genesis_ice_check sea|land|crust OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [CLOSENESS]]
//   genesis_ice_check berg KIND SEED LENGTH OUT.jpg DISTANCE_M HEIGHT_M HEADING SUN_ELEVATION [WIDTH HEIGHT]    one iceberg; below the water when HEIGHT_M is under zero
//   genesis_ice_check steps          compares neighbours and parents: no walls where levels meet, the same bits at shared points
// PITCH: degrees above the horizon, -90 looks down. CLOSENESS: share of the sea under ice.
#include "../planet/Ice.h"
#include "../planet/Iceberg.h"
#include "Ice.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gp=genesis::planet;
namespace gfx=aiverse::gfx;
using gp::Vec;

namespace {

constexpr int kSide=64;     // squares along a tile
struct Ground {             // a bare planet: a deep sea, or long hills under a sheet of ice
    enum { Sea, Land, Crust } what=Sea; bool under=false; gp::IceKind kind; float closeness=.85f;
    struct Point { double height; Vec color; float snow, ice; };
    void eight(const Vec* d, double step, Point* out) const {
        using E=gp::Exact; const gp::Lattice::Frame<E> whole{}; const gp::IceField<E> ice(kind,whole,step); const E unit(1); gp::Vec3<E> n, P, g, color; E height; for (int l=0;l<gp::kLanes;++l) { n.x[l]=d[l].x; n.y[l]=d[l].y; n.z[l]=d[l].z; } P=n*E(kind.radius); E snow, clear;
        if (what==Sea) { height=E(-1800); color={E(.10),E(.09),E(.07)}; const auto i=ice.sea(P,n,E(closeness)); if (under) { const auto low=ice.under(i); for (int l=0;l<gp::kLanes;++l) { const double k=std::exp(low.low[l]*.9); out[l]={low.low[l],{.03+.34*k,.13+.42*k,.19+.43*k},0,float(low.there[l])}; } return; } clear=ice.lay(i,E(0),height,color); for (int l=0;l<gp::kLanes;++l) snow[l]=height[l]>0 ? 1-clear[l] : 0; }
        else {
            const Vec a{3e4,1e4,2e4}, b{-6e3,9e3,5e3}; E up(0); for (int l=0;l<gp::kLanes;++l) { const Vec p=d[l]*kind.radius; const auto wave=[&](Vec dir, double high) { const double w=gp::length(dir), t=gp::dot(p,dir)/(w*w); return std::pair{high*std::sin(t),dir*(high*std::cos(t)/(w*w))}; }; const auto [h1,g1]=wave(a,900); const auto [h2,g2]=wave(b,260); Vec s=g1+g2; s=s-d[l]*gp::dot(s,d[l]); g.x[l]=s.x; g.y[l]=s.y; g.z[l]=s.z; up[l]=what==Land ? h1+h2 : .15*h2; }
            const auto i=what==Land ? ice.land(P,n,unit,g) : ice.crust(P,n); height=up+i.up; color=gp::IceField<E>::color(i,E(0)); clear=i.bare; snow=unit-i.bare;
        }
        for (int l=0;l<gp::kLanes;++l) out[l]={height[l],{color.x[l],color.y[l],color.z[l]},float(snow[l]),float(clear[l])};
    }
    Point at(Vec d, double step) const { Vec all[gp::kLanes]; std::fill(all,all+gp::kLanes,d); Point o[gp::kLanes]; eight(all,step,o); return o[0]; }
};

struct Vertex { float place[3], height, normal[3]; std::uint8_t color[4]; };
struct Mesh { Vec middle; gfx::BufferHandle points; };

std::vector<Vertex> build(const Ground& g, const gp::Tile& t, Vec& middle) {
    const int n=kSide, w=n+3; const double R=g.kind.radius, step=t.side(R)/n; middle=t.at(.5,.5)*R;
    std::vector<Vec> p(std::size_t(w*w)); std::vector<Ground::Point> q(p.size());
    std::vector<Vec> d(p.size()); for (int j=0;j<w;++j) for (int i=0;i<w;++i) d[std::size_t(j*w+i)]=t.at((i-1)/double(n),(j-1)/double(n));
    for (std::size_t i=0;i<p.size();i+=gp::kLanes) { const std::size_t first=std::min(i,p.size()-gp::kLanes); g.eight(&d[first],step,&q[first]); }
    for (std::size_t i=0;i<p.size();++i) p[i]=d[i]*(R+q[i].height);
    std::vector<Vertex> out; out.reserve(std::size_t((n+1)*(n+1)));
    for (int j=1;j<w-1;++j) for (int i=1;i<w-1;++i) {
        const auto k=std::size_t(j*w+i); const Vec up=gp::normalize(p[k]); Vec s=gp::normalize(gp::cross(p[k+1]-p[k-1],p[k+std::size_t(w)]-p[k-std::size_t(w)])); if (gp::dot(s,up)<0) s=s*-1; const Vec r=p[k]-middle; Vertex v;
        v.place[0]=float(r.x); v.place[1]=float(r.y); v.place[2]=float(r.z); v.normal[0]=float(s.x); v.normal[1]=float(s.y); v.normal[2]=float(s.z); v.height=float(q[k].height);
        const auto byte=[](double x) { return std::uint8_t(std::lround(255*std::clamp(x,0.0,1.0))); };
        v.color[0]=byte(std::sqrt(q[k].color.x)); v.color[1]=byte(std::sqrt(q[k].color.y)); v.color[2]=byte(std::sqrt(q[k].color.z)); v.color[3]=byte(q[k].ice); out.push_back(v);
    }
    return out;
}

bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if (d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if (!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}

const char* kBlock=R"(
layout(std140) uniform U0 { mat4 uView; vec4 uX,uY,uZ,uFrom,uUp,uSun,uAt,uMore; };   // axes; middle of the tile from the eye; w of uAt: size of a pixel at one metre; uMore: 1 for the sea, unit, land
)";
const char* kVertex=R"(
layout(location=0) in vec4 aPlace; layout(location=1) in vec3 aNormal; layout(location=2) in vec4 aColor;
out vec3 vWay, vNormal; out float vHeight; out vec4 vColor;
void main(){ vWay=uFrom.xyz+aPlace.xyz; vec3 up=normalize(uUp.xyz+vWay/uUp.w); if(uMore.x>.5&&uMore.x<1.5) vWay-=up*aPlace.w; vNormal=aNormal; vHeight=aPlace.w; vColor=aColor;
  gl_Position=uView*vec4(place(vec3(dot(uX.xyz,vWay),dot(uY.xyz,vWay),dot(uZ.xyz,vWay))/uMore.y),1.); }
)";
const char* kFragment=R"(
// Here the floes are in the ground's mesh: the wall that runs from one to the bed is left out.
bool iceCut(float height,float ice,vec3 way,vec3 up){ vec3 n=cross(dFdx(way),dFdy(way)); return ice>.001&&height<-.6&&abs(dot(n,up))<.6*length(n); }
in vec3 vWay, vNormal; in float vHeight; in vec4 vColor; layout(location=0) out vec4 o;
vec3 skyAt(vec3 d,vec3 up){ float h=max(dot(d,up),0.), s=max(dot(d,uSun.xyz),0.); return mix(vec3(.55,.64,.75),vec3(.13,.27,.55),pow(h,.45))+vec3(.9,.6,.35)*pow(s,24.)*.35; }
const vec3 kFade=vec3(.30,.050,.034), kDeep=vec3(.006,.034,.062);
void main(){ vec3 up=normalize(uUp.xyz+vWay/uUp.w), V=-normalize(vWay), S=uSun.xyz; float dist=length(vWay), pixel=dist*uAt.w/max(dot(V,up),.15); bool land=uMore.z>.5, under=uMore.x>1.5; vec3 E=mix(vec3(2.6,1.5,.8),vec3(3.5,3.25,2.9),smoothstep(-.05,.35,dot(S,up))), L; float fog=1.-exp(-dist/60000.);
  vec3 q=vWay+uAt.xyz; float down=max(-vHeight,0.), way=down/max(dot(V,up),.02); vec3 w=q+V*way, g=vec3(0); float l=9.; if(!land&&(uMore.x>.5||vHeight<0.)){ for(int k=0;k<5;k++){ g+=iceNoise(w/l,uint(900+k)).yzw*.04*(1.-vColor.a*step(uMore.x,1.5))*smoothstep(1.,4.,l/(pixel*4.)); l*=.45; } } vec3 R=normalize(up-(g-up*dot(g,up))); float F=.02+.98*pow(1.-max(dot(R,V),0.),5.);
  if(uMore.x>.5&&!under){ L=mix(kDeep,skyAt(reflect(-V,R),up),F); L=mix(L,kIceSea*(E*max(dot(S,up),0.)*.3183+vec3(.3,.36,.44)),vColor.a*step(vHeight,-3.)*.9); o=vec4(mix(L,skyAt(-V,up),fog),1.); return; }
  if(under&&vColor.a<.5) discard; vec3 N=normalize(vNormal), albedo=vColor.rgb*vColor.rgb; float ice=vColor.a, rough=.9; if(!land&&!under&&(iceCut(vHeight,ice,vWay,up)||vHeight<-100.)) discard; bool dry=land||vHeight>0.;
  if(dry) iceSurface(q,up,pixel,land?1e6:vHeight,1.-ice,ice,N,albedo,rough);
  float mu=max(dot(N,S),0.); vec3 sunny=E*mu*.3183, soft=vec3(.30,.38,.50)*(under?.45:.55+.45*dot(N,up)); if(under) sunny*=.15; if(!dry){ vec3 T=exp(-down*kFade*1.2); sunny*=T; soft*=T; } L=albedo*(sunny+soft);
  if(dry) L+=iceLight(q,N,V,S,E*step(0.,dot(N,S)),skyAt(reflect(-V,N),up),ice,dist);
  else { vec3 T=exp(-way*kFade); L=mix(L*T+kDeep*(1.-T),skyAt(reflect(-V,R),up),F); }
  o=vec4(mix(L,skyAt(-V,up),fog),1.); }
)";
const char* kQuad="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 x=texture(tex0,vUv).rgb*.95; x=(x*(2.51*x+.03))/(x*(2.43*x+.59)+.14); o=vec4(pow(clamp(x,0.,1.),vec3(1./2.2)),1.); }
)";

const char* kBergBlock="layout(std140) uniform U0 { mat4 uView; vec4 uEye,uSun,uMore; };\n";    // uMore: step of the mesh, a pixel at one metre
const char* kBergVertex=R"(
layout(location=0) in vec3 aPlace; layout(location=1) in vec3 aNormal; layout(location=2) in vec4 aLook; out vec3 vAt, vNormal; out vec4 vLook;
void main(){ vAt=aPlace; vNormal=aNormal; vLook=aLook; gl_Position=uView*vec4(aPlace-uEye.xyz,1.); }
)";
const char* kSeaColors=R"(
vec3 skyAt(vec3 d){ float h=max(d.y,0.), s=max(dot(d,uSun.xyz),0.); return mix(vec3(.55,.64,.75),vec3(.13,.27,.55),pow(h,.45))+vec3(.9,.6,.35)*pow(s,24.)*.35; }
const vec3 kFade=vec3(.30,.050,.034), kDeep=vec3(.006,.034,.062);
vec4 ripple(vec3 w){ vec3 g=vec3(0); float l=9.; for(int k=0;k<6;k++){ vec4 n=iceNoise(vec3(w.x,float(k)*7.,w.z)/l,uint(900+k)); g+=n.yzw*.055*smoothstep(1.,4.,l/(length(w-uEye.xyz)*uMore.y*4.)); l*=.45; } return vec4(normalize(vec3(-g.x,1.,-g.z)),0); }
)";
const char* kBergFragment=R"(
in vec3 vAt, vNormal; in vec4 vLook; layout(location=0) out vec4 o;
void main(){ vec3 way=vAt-uEye.xyz, V=-normalize(way), N=normalize(vNormal), S=uSun.xyz, up=vec3(0,1,0), c; float dist=length(way), ice, rough;
  bergSurface(vAt,up,uMore.x,dist*uMore.y/max(dot(N,V),.25),vLook.x,vLook.y,vLook.z*2.-1.,N,c,ice,rough); vec3 E=vec3(3.5,3.25,2.9); float mu=dot(N,S);
  vec3 sunny=E*max(mu,0.)*.3183, soft=vec3(.30,.38,.50)*(.6+.4*N.y), glow=vec3(.03,.13,.19)*max(.35-mu,0.)*ice; if(vAt.y<0.){ vec3 T=exp(vAt.y*kFade*1.2); sunny*=T; soft*=T; glow*=T; }
  vec3 L=c*(sunny+soft)+glow; if(vAt.y>0.) L+=iceLight(vAt,N,V,S,E*step(0.,mu),skyAt(reflect(-V,N)),ice,dist);
  if(uEye.y>0.){ if(vAt.y<0.){ vec3 w=uEye.xyz+way*(uEye.y/(uEye.y-vAt.y)), n=ripple(w).xyz; float path=length(vAt-w), F=.02+.98*pow(1.-max(dot(n,V),0.),5.); vec3 T=exp(-path*kFade); L=mix(L*T+kDeep*(1.-T),skyAt(reflect(-V,n)),F); } }
  else { vec3 T=exp(-dist*kFade); L=L*T+vec3(.012,.10,.16)*(1.-T)*mix(.35,1.2,.5-.5*V.y); if(vAt.y>0.) discard; }
  o=vec4(L,1.); }
)";
const char* kSeaFragment=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U1 { vec4 uA,uB,uC; };
void main(){ vec2 s=vUv*2.-1.; vec3 d=normalize(uA.xyz*s.x+uB.xyz*s.y+uC.xyz); vec3 L=skyAt(d); if(uEye.y<0.) L=vec3(.012,.10,.16)*mix(.35,1.2,.5+.5*d.y)+vec3(.10,.25,.30)*pow(max(d.y,0.),6.);
  else if(d.y<0.){ vec3 w=uEye.xyz-d*(uEye.y/d.y), n=ripple(w).xyz; float F=.02+.98*pow(1.-max(dot(n,-d),0.),5.); L=mix(kDeep,skyAt(reflect(d,n)),F); L=mix(L,skyAt(vec3(d.x,.0,d.z)),1.-exp(-length(w-uEye.xyz)/20000.)); } o=vec4(L,1.); }
)";

int berg(int argc, char** argv) {
    const char* names[]={"tabular","blocky","wedge","dome","pinnacle","arch","bit"}; int kind=0; while (kind<7 && std::strcmp(names[kind],argv[2])) ++kind; if (kind==7) return 2;
    const auto t0=std::chrono::steady_clock::now(); const gp::IcebergShape shape(gp::Berg(kind),std::uint32_t(std::atoi(argv[3])),std::atof(argv[4])); const auto t1=std::chrono::steady_clock::now();
    const double far=std::atof(argv[6]), high=std::atof(argv[7]), turn=std::atof(argv[8])*gp::kPi/180, sunUp=std::atof(argv[9])*gp::kPi/180; const int W=argc>11 ? std::atoi(argv[10]) : 960, H=argc>11 ? std::atoi(argv[11]) : 540;
    if (!context()) return 77;
    const float pixel=2*std::tan(.35f)/float(H); const double step=std::clamp(std::max(far-shape.length()*.4,1.)*double(pixel)*1.6,shape.length()/420,shape.length()/40); const auto mesh=gp::meshIceberg(shape,step); const auto t2=std::chrono::steady_clock::now();
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); dev->beginFrame(W,H);
    struct P { float place[3], normal[3]; std::uint8_t look[4]; }; std::vector<P> points; points.reserve(mesh.points.size()); for (const auto& v:mesh.points) { P p; std::copy(v.place,v.place+3,p.place); std::copy(v.normal,v.normal+3,p.normal); p.look[0]=std::uint8_t(v.look.snow*255); p.look[1]=std::uint8_t(v.look.blue*255); p.look[2]=std::uint8_t((v.look.light*.5f+.5f)*255); p.look[3]=0; points.push_back(p); }
    gfx::BufferDesc b; b.size=points.size()*sizeof(P); b.data=points.data(); const auto vb=dev->createBuffer(b); b.type=gfx::BufferType::Index; b.size=mesh.index.size()*4; b.data=mesh.index.data(); const auto ib=dev->createBuffer(b);
    const std::string vs=std::string(kBergBlock)+kBergVertex, head=std::string(kBergBlock)+gw::kIceGlsl+kSeaColors, fs=head+kBergFragment, sea=head+kSeaFragment;
    const auto make=[&](const char* v, const std::string& f, int slots, int textures, bool solid, gfx::PixelFormat to) { gfx::ShaderDesc s; s.glslVertex=v; s.glslFragment=f.c_str(); s.uniformSlots=slots; s.textureSlots=textures; s.label="berg"; gfx::PipelineDesc p; p.shader=dev->createShader(s); p.cull=solid ? gfx::CullMode::Back : gfx::CullMode::None; p.colorFormat=to;
        if (solid) { p.indexType=gfx::IndexType::UInt32; p.attrCount=3; p.stride=sizeof(P); p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,24}; } else { p.indexType=gfx::IndexType::None; p.depthTest=p.depthWrite=false; }
        const auto h=dev->createPipeline(p); if (!h.valid()) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); std::exit(1); } return h; };
    const auto solid=make(vs.c_str(),fs,1,0,true,gfx::PixelFormat::RGBA16F), back=make(kQuad,sea,2,1,false,gfx::PixelFormat::RGBA16F), film=make(kQuad,kFilm,0,1,false,gfx::PixelFormat::RGBA8);
    const auto target=[&](int w, int h, gfx::PixelFormat p) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=p; d.renderTarget=true; if (p==gfx::PixelFormat::Depth) d.filter=gfx::Filter::Nearest; return dev->createTexture(d); };
    const auto color=target(W*2,H*2,gfx::PixelFormat::RGBA16F), depth=target(W*2,H*2,gfx::PixelFormat::Depth), shot=target(W,H,gfx::PixelFormat::RGBA8);
    const Vec eye{std::sin(turn)*far,high,std::cos(turn)*far}, at{0,high<0 ? shape.bottom()*.35 : shape.top()*.25,0}, z=gp::normalize(eye-at), x=gp::normalize(gp::cross({0,1,0},z)), y=gp::cross(z,x);
    aiverse::render::Camera cam; const double pitch=std::asin(-z.y), yaw=std::atan2(z.x,z.z); cam.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(yaw))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); cam.fovY=.7f; cam.zNear=std::max(.02f,float(far)*.002f); cam.zFar=float(far)*4+2000;
    struct { aiverse::render::mat4 view; float eye[4], sun[4], more[4]; } u{}; struct { float a[4], b[4], c[4]; } rays{}; const auto put=[](float* o, Vec v, double w) { o[0]=float(v.x); o[1]=float(v.y); o[2]=float(v.z); o[3]=float(w); };
    const double st=turn+1.1; u.view=cam.proj(float(W)/float(H),dev->info().clipDepthZeroToOne)*cam.view(); put(u.eye,eye,0); put(u.sun,Vec{std::sin(st)*std::cos(sunUp),std::sin(sunUp),std::cos(st)*std::cos(sunUp)},0); u.more[0]=float(step); u.more[1]=pixel; const double t=std::tan(.35); put(rays.a,x*(t*W/H),0); put(rays.b,y*t,0); put(rays.c,z*-1,0);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; dev->beginPass(p); dev->setPipeline(back); dev->setUniforms(0,&u,sizeof(u)); dev->setUniforms(1,&rays,sizeof(rays)); dev->draw(3); dev->setPipeline(solid); dev->setUniforms(0,&u,sizeof(u)); dev->setVertexBuffer(vb); dev->setIndexBuffer(ib); dev->drawIndexed(std::uint32_t(mesh.index.size())); dev->endPass();
    gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass(); bool saved=false; dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[5],w,h,4,out.data(),93); }); dev->endFrame();
    const auto ms=[](auto a, auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); }; std::printf("%s: %.0f x %.0f m, %.0f m3, %zu points at %.2f m, afloat %.0f ms, mesh %.0f ms %s\n",argv[5],shape.top()-1,shape.bottom()+1,shape.volume(),points.size(),step,ms(t0,t1),ms(t1,t2),dev->lastError().c_str()); return saved ? 0 : 1;
}

int steps() {
    int bad=0; double worst=0;
    for (const auto what:{Ground::Sea,Ground::Land,Ground::Crust}) for (const double lat:{-80.,-62.3,81.9,35.2644,45.0}) for (int level=6;level<26;level+=3) {
        Ground g; g.what=what; g.kind.seed=11; double a, b; const int face=gp::faceOf(gp::direction(lat,45),a,b); const double k=std::ldexp(1.0,level);
        const gp::Tile t{face,level,std::int32_t((a+1)/2*k),std::int32_t((b+1)/2*k)}; const double R=g.kind.radius, step=t.side(R)/kSide; const gp::Tile next{face,level,t.x+1,t.y};
        for (int j=0;j<=kSide;++j) {
            const double s=j/double(kSide); const auto p=g.at(t.at(1,s),step), q=g.at(next.at(0,s),step);
            if (std::memcmp(&p.height,&q.height,sizeof(double))) { ++bad; worst=std::max(worst,std::fabs(p.height-q.height)); }
        }
    }
    std::printf("shared points of neighbours that differ: %d, by %.3g m\n",bad,worst);
    // A line of points one step apart: ice above the water rises no steeper than a cliff leaned over the mesh.
    for (const auto what:{Ground::Sea,Ground::Land,Ground::Crust}) for (const double step:{200.,20.,2.,.2,.02}) {
        Ground g; g.what=what; g.kind.seed=11; double top=0, was=0; int walls=0, n=0;
        for (int row=0;row<60;++row) { const Vec d0=gp::direction(-70+row*.9,20+row*7.3), e=gp::normalize(gp::cross({0,1,0},d0)); bool have=false;
            for (int i=0;i<400;++i) { const auto p=g.at(gp::normalize(d0+e*(i*step/g.kind.radius)),step); const double h=what==Ground::Sea ? std::max(p.height,-3.0) : p.height; if (have) { const double r=std::fabs(h-was)/step; top=std::max(top,r); walls+=r>3; ++n; } was=h; have=true; } }
        std::printf("%s step %g m: steepest %.2f, steeper than 3: %d of %d\n",what==Ground::Sea ? "sea" : what==Ground::Land ? "land" : "crust",step,top,walls,n);
    }
    return bad ? 1 : 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc==2 && !std::strcmp(argv[1],"steps")) return steps();
    if (argc>=10 && !std::strcmp(argv[1],"berg")) return berg(argc,argv);
    if (argc<9) { std::fprintf(stderr,"genesis_ice_check sea|land|crust OUT.jpg LAT LON ALTITUDE_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [CLOSENESS]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    Ground ground; ground.what=!std::strcmp(argv[1],"land") ? Ground::Land : !std::strcmp(argv[1],"crust") ? Ground::Crust : Ground::Sea; ground.kind.seed=11;
    if (ground.what==Ground::Crust) { ground.kind.radius=1560800; ground.kind.flow=.22f; ground.kind.frost=1; }
    if (argc>11) ground.closeness=float(std::atof(argv[11]));
    const double rad=gp::kPi/180, lat=std::atof(argv[3]), lon=std::atof(argv[4]), alt=std::atof(argv[5]), pitch=std::atof(argv[6])*rad, heading=std::atof(argv[7])*rad, high=std::atof(argv[8])*rad, R=ground.kind.radius;
    gw::Frame f; f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540; f.radius=R; f.altitude=alt; f.unit=std::max(alt/50,.02);
    const Vec up=gp::direction(lat,lon), north=gp::normalize(Vec{0,1,0}-up*up.y), east=gp::cross(north,up); const double floor=std::max(ground.at(up,std::max(.01,alt*.003)).height,0.0);
    f.eye=up*(R+floor+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch))); f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double to=heading+.9; const Vec sun=up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high);

    // Tiles: split while a square is wider than about two pixels.
    const double pixel=2*std::tan(.425)/f.height; std::vector<gp::Tile> todo, show; for (int i=0;i<6;++i) todo.push_back({i,0,0,0});
    while (!todo.empty()) {
        const gp::Tile t=todo.back(); todo.pop_back(); const double side=t.side(R); const Vec m=t.at(.5,.5)*(R+floor), way=m-f.eye; const double far=std::max(gp::length(way)-side*.72,alt*.7);
        const double hide=std::sqrt(std::max(0.0,gp::dot(f.eye,f.eye)-R*R))+std::sqrt(2*R*3000)+side; if (gp::length(way)>hide+side) continue;
        const auto s=f.toScene(m); const auto v=f.camera.view(); const double ahead=-(s.x*v.at(2,0)+s.y*v.at(2,1)+s.z*v.at(2,2))*f.unit; if (ahead<-side) continue;
        if (side/kSide>far*pixel*2 && t.level<30) for (int c=0;c<4;++c) todo.push_back({t.face,t.level+1,t.x*2+(c&1),t.y*2+(c>>1)}); else show.push_back(t);
    }
    std::vector<std::uint16_t> index; for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) { const int a=j*(kSide+1)+i, b=a+kSide+1; for (const int v:{a,a+1,b,b,a+1,b+1}) index.push_back(std::uint16_t(v)); }
    const auto t0=std::chrono::steady_clock::now(); std::vector<Mesh> meshes;
    dev->beginFrame(f.width,f.height);
    for (const auto& t:show) { Mesh m; const auto v=build(ground,t,m.middle); gfx::BufferDesc d; d.size=v.size()*sizeof(Vertex); d.data=v.data(); m.points=dev->createBuffer(d); meshes.push_back(m); }
    std::vector<Mesh> lower; if (ground.what==Ground::Sea) { Ground g=ground; g.under=true; for (const auto& t:show) if (t.side(R)/kSide<1.5) { Mesh m; const auto v=build(g,t,m.middle); if (std::none_of(v.begin(),v.end(),[](const Vertex& p) { return p.height<0; })) continue; gfx::BufferDesc d; d.size=v.size()*sizeof(Vertex); d.data=v.data(); m.points=dev->createBuffer(d); lower.push_back(m); } }
    const double spent=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    gfx::BufferDesc id; id.type=gfx::BufferType::Index; id.size=index.size()*2; id.data=index.data(); const auto indices=dev->createBuffer(id);

    const auto make=[&](const std::string& vs, const std::string& fs, int textures, bool mesh, gfx::PixelFormat to, gfx::BlendMode blend) {
        gfx::ShaderDesc s; s.glslVertex=vs.c_str(); s.glslFragment=fs.c_str(); s.textureSlots=textures; s.uniformSlots=mesh ? 1 : 0; s.label="ice check"; gfx::PipelineDesc p; p.shader=dev->createShader(s); p.cull=gfx::CullMode::None; p.colorFormat=to; p.blend=blend;
        if (mesh) { p.attrCount=3; p.stride=sizeof(Vertex); p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,16}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,28}; } else { p.indexType=gfx::IndexType::None; p.depthTest=p.depthWrite=false; }
        if (blend==gfx::BlendMode::Premultiplied) { p.blend=gfx::BlendMode::Opaque; p.depthTest=p.depthWrite=false; }
        const auto h=dev->createPipeline(p); if (!h.valid()) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); std::exit(1); } return h; };
    const std::string vs=std::string(kBlock)+gw::kPlaceGlsl+kVertex, fs=std::string(kBlock)+gw::kIceGlsl+kFragment;
    const auto solid=make(vs,fs,0,true,gfx::PixelFormat::RGBA16F,gfx::BlendMode::Opaque), sea=make(vs,fs,0,true,gfx::PixelFormat::RGBA16F,gfx::BlendMode::Premultiplied), film=make(kQuad,kFilm,1,false,gfx::PixelFormat::RGBA8,gfx::BlendMode::Opaque);
    const int ss=2; const auto target=[&](int w, int h, gfx::PixelFormat p) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=p; d.renderTarget=true; if (p==gfx::PixelFormat::Depth) d.filter=gfx::Filter::Nearest; return dev->createTexture(d); };
    const auto color=target(f.width*ss,f.height*ss,gfx::PixelFormat::RGBA16F), depth=target(f.width*ss,f.height*ss,gfx::PixelFormat::Depth), shot=target(f.width,f.height,gfx::PixelFormat::RGBA8);
    struct { aiverse::render::mat4 view; float x[4], y[4], z[4], from[4], up[4], sun[4], at[4], more[4]; } u{};
    u.view=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
    const auto put=[](float* o, Vec v, double w) { o[0]=float(v.x); o[1]=float(v.y); o[2]=float(v.z); o[3]=float(w); };
    put(u.x,f.turn[0],0); put(u.y,f.turn[1],0); put(u.z,f.turn[2],0); put(u.up,f.eye*(1/R),R); put(u.sun,sun,0); const auto at=gw::iceAt(f); put(u.at,{at.x,at.y,at.z},pixel); u.more[1]=float(f.unit); u.more[2]=ground.what==Ground::Sea ? 0 : 1;
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=depth; const float back[4]={.40f,.52f,.68f,1}; std::copy(back,back+4,p.clearColor); dev->beginPass(p);
    for (const int layer:{1,0,2}) { if (layer && ground.what!=Ground::Sea) continue; u.more[0]=float(layer); dev->setPipeline(layer==1 ? sea : solid); for (const auto& m:layer==2 ? lower : meshes) { put(u.from,m.middle-f.eye,0); dev->setUniforms(0,&u,sizeof(u)); dev->setVertexBuffer(m.points); dev->setIndexBuffer(indices); dev->drawIndexed(int(index.size())); } }
    dev->endPass(); gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); dev->setPipeline(film); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    bool saved=false; dev->captureTexture(shot,[&](int w, int h, std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s: %zu tiles, %.1f ms each%s%s\n",argv[2],show.size(),spent/double(std::max<std::size_t>(show.size(),1)),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
