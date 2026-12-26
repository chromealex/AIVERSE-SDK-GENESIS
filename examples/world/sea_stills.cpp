// Stills of the sea alone, over a bare sphere with a drawn coast, on a headless GLES 3 context: what World.cpp does with a layer.
//   genesis_sea_stills OUT.jpg EAST NORTH HEIGHT PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT SECONDS WIND_PRESSURE GRAVITY]
// LINE=.01 in the environment: the eye floats so many metres over the water, as World.cpp has it near the surface; with the line of the water on the glass.
// STALE="METRES FRAMES" in the environment: the ground the sea has learnt stood so much too high, as a draft does, until so many frames ago.
// FLY=1 in the environment: the same still after a flight, frame by frame, as a viewer draws.
//   genesis_sea_stills --heights        the waves the eye rides on against the drawn ones
// WHIRL="CORE SPEED [SOUTH]" in the environment: a whirlpool SOUTH m (900) from the beach, metres and metres a second. BED: depth it has there; DEEP: an even bed so deep from 2 km out.
// FLOATER="SEED EAST NORTH MOMENT" in the environment: a floater (DrifterLayer.h) at that place, so many seconds after it set out for a dive; below zero it is afloat.
// EAST, NORTH: metres from a beach; land to the north, the sea to the south. HEIGHT: of the eye over the still sea, below zero
// under it. PITCH: degrees above the horizon, -90 looks down. The coast is the same function in C++ and in GLSL.
#include "Air.h"
#include "CloudAir.h"
#include "DrifterLayer.h"
#include "Sea.h"
#include "WaterlinePass.h"
#include "WhirlPass.h"
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gfx=aiverse::gfx;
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

#define COAST(F,sin,exp,min,max,atan2way) \
    F line=y+38*sin(x*.013f)+14*sin(x*.041f+1)+260*sin(x*.0011f)*min(max(x*x*1e-7f,F(0)),F(1)); \
    F h=line>0 ? min(line*.045f+line*line*2e-5f,F(900)) : max(line*.022f-line*line*1.2e-6f,F(-4200)); \
    h+=(.35f*sin(x*.11f+2*sin(y*.031f))*sin(y*.17f+1)+.12f*sin(x*.53f+y*.31f)*sin(y*.61f))*min(max(-h*.5f,F(0)),F(1))*exp(h*.02f); \
    F i=(x-160)*(x-160)+(y+230)*(y+230); h=max(h,16*exp(-i*4e-4f)-6+1.2f*sin(x*.35f)*sin(y*.29f+x*.1f));
static double coast(double px, double py) {
    using F=float; const F x=F(px), y=F(py);
    const auto sinF=[](F a) { return std::sin(a); }; const auto expF=[](F a) { return std::exp(a); };
    const auto minF=[](F a, F b) { return a<b ? a : b; }; const auto maxF=[](F a, F b) { return a>b ? a : b; };
    COAST(F,sinF,expF,minF,maxF,0)
    static const float deep=std::getenv("DEEP") ? float(std::atof(std::getenv("DEEP"))) : 0.f; if (deep>0 && y<-2000) h=-deep;
    return h;
}
#define TEXT2(...) #__VA_ARGS__
#define TEXT(...) TEXT2(__VA_ARGS__)
// The same lines as text; GLSL knows no 'f' behind a number it can not read, so they are cut away.
static std::string coastText() {
    std::string s=TEXT(COAST(float,sin,exp,min,max,0)), o;
    for (std::size_t i=0;i<s.size();++i) if (!(s[i]=='f' && i && std::isdigit(static_cast<unsigned char>(s[i-1])))) o+=s[i];
    std::string q;                                      // whole numbers become floats
    for (std::size_t i=0;i<o.size();) {
        if (std::isdigit(static_cast<unsigned char>(o[i])) && (i==0 || !(std::isalnum(static_cast<unsigned char>(o[i-1])) || o[i-1]=='.'))) {
            std::size_t j=i; bool whole=true; while (j<o.size() && (std::isdigit(static_cast<unsigned char>(o[j])) || o[j]=='.' || o[j]=='e' || (o[j]=='-' && o[j-1]=='e'))) { whole&=std::isdigit(static_cast<unsigned char>(o[j]))!=0; ++j; }
            q+=o.substr(i,j-i)+(whole ? "." : ""); i=j;
        } else if (o[i]=='.' && (i==0 || !std::isdigit(static_cast<unsigned char>(o[i-1])))) { q+=o[i++]; while (i<o.size() && (std::isdigit(static_cast<unsigned char>(o[i])) || o[i]=='e' || (o[i]=='-' && o[i-1]=='e'))) q+=o[i++]; }
        else q+=o[i++];
    }
    return q;
}

static const char* kGround=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uE,uN,uSun,uWet; };   // up.w: height of the eye, e.w and n.w: where it is, sun.w: a pixel
in vec2 vUv;
)";
static const char* kGroundMain=R"(
float over(vec3 p){ float l=length(p+uUp.xyz*aSize.x), a=(dot(p,p)+2.*(aSize.x+uUp.w)*dot(p,uUp.xyz))/(length(p+uUp.xyz*(aSize.x+uUp.w))+aSize.x+uUp.w)+uUp.w; return a; }
float ground(vec3 p){ return coast(dot(p,uE.xyz)+uE.w,dot(p,uN.xyz)+uN.w); }
void main(){ vec3 d=lensRay(vUv); float t=.02, was=0.; bool on=false; vec2 s=hit(aEye.xyz,d,aSize.x+905.); float e=s.y; if(s.x>0.) t=s.x; if(s.y>0.&&s.y<1e29) for(int i=0;i<700;i++){ vec3 p=d*t; float c=over(p)-ground(p); if(c<t*1e-4+1e-3){ on=true; break; } was=t; t+=max(c*.45,t*.0015); if(t>e) break; }
  if(on){ for(int i=0;i<14;i++){ float m=(was+t)*.5; vec3 p=d*m; if(over(p)<ground(p)) t=m; else was=m; } }
  vec3 p=d*t; float h=on?ground(p):6e4, f=max(t*uSun.w,.02); vec2 q=vec2(dot(p,uE.xyz)+uE.w,dot(p,uN.xyz)+uN.w); float hx=(coast(q.x+f,q.y)-coast(q.x-f,q.y))/(2.*f), hy=(coast(q.x,q.y+f)-coast(q.x,q.y-f))/(2.*f); vec3 up=normalize(aEye.xyz+p), n=normalize(up-uE.xyz*hx-uN.xyz*hy);
  float spot=.5+.5*sin(q.x*1.9+3.*sin(q.y*.7))*sin(q.y*2.3+2.*sin(q.x*.9)); spot=mix(spot,.5,smoothstep(.3,1.5,f)); vec3 alb=mix(vec3(.42,.35,.24),vec3(.10,.09,.075),smoothstep(.25,.5,length(vec2(hx,hy)))); alb*=.8+.4*spot; if(h>4.) alb=mix(alb,vec3(.05,.08,.025),smoothstep(4.,9.,h));
  gl_FragDepth=on?lensDepth(t,lensAlong(d)):1.;
#ifdef SHEET
  o=vec4(on?alb:vec3(0.),h); b=vec4(0.,0.,0.,1.);
#else
  vec3 L=vec3(0.), hL, hT; if(on){ float mu=dot(up,aTo.xyz); L=alb*(airSun(aSize.x+max(h,0.),mu)*max(dot(n,aTo.xyz),0.)+airSky(mu))*.3183; } else { float c=dot(d,aTo.xyz); L=vec3(40.)*smoothstep(.99995,.99997,c)*airTrans(aSize.x+max(uUp.w,1.),dot(uUp.xyz,aTo.xyz)); }
  if(uWet.x<.5) { airHaze(d,on?t:1e30,hL,hT); L=L*hT+hL; } o=vec4(rtsEncodeScene(L),1.);
#endif
}
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 uGain; };
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*uGain.x); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

// Height of the surface at the eye: the sheets of the GPU against the largest waves summed by Waves::height().
static int compareHeights() {
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); gw::nereid::SeaWaves waves; gw::nereid::SeaModel model; double worst=0, sum=0, rms=0, took=0; int n=0;
    dev->beginFrame(16,16);
    gw::Program probe;
    if (!waves.init(*dev,256) || !probe.init(*dev,"probe",{gw::nereid::SeaWaves::glsl(0)+"in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec2 q=vec2(0.); vec3 m=vec3(0.); for(int i=0;i<5;i++){ m=seaMove(q,900.,900.,.02,vec2(1.),0.); q=-m.xy; } float z=clamp((m.z+8.)/16.,0.,1.)*255.; o=vec4(floor(z)/255.,fract(z),0.,1.); }\n",2,2,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",waves.error().c_str(),probe.error().c_str()); return 1; }
    waves.set(model); const auto one=gw::target(*dev,4,4,gfx::PixelFormat::RGBA8,false,"probe"); dev->endFrame();
    for (double t:{3.0,17.0,44.0,91.0,200.0,333.0,1000.0,1400.0}) for (double lon:{0.0,.01,.5}) {
        const Vec at=genesis::planet::direction(20,lon)*(model.radius+5); const gw::nereid::Vec eye{at.x,at.y,at.z}; double got=0;
        dev->beginFrame(16,16); waves.prepare(*dev,eye,5,t,true); if (!gw::openTargets(*dev,{one},false,true)) return 1;
        probe.use(*dev); waves.bind(*dev,0); dev->draw(3); dev->endPass();
        dev->captureTexture(one,[&](int,int,std::vector<std::uint8_t> p) { got=(p[0]+p[1]/255.0)/255*16-8; }); dev->endFrame();
        const auto t0=std::chrono::steady_clock::now(); const double own=waves.height(eye,900); took+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); const double d=std::fabs(own-got); worst=std::max(worst,d); sum+=d*d; rms+=got*got; ++n; std::printf("%6.0f s %5.2f E  sheets %6.2f m, sum %6.2f m\n",t,lon,got,own);
    }
    std::printf("mean error %.3f m, worst %.3f m, waves %.3f m, %.2f ms a call\n",std::sqrt(sum/n),worst,std::sqrt(rms/n),took/n);
    return worst<.15 ? 0 : 1;
}

/// Share of the picture where the light jumps by a fifth of its mean within two pixels. A net of light on a bed has few such places, a net that is folded over itself (docs/sea.md) a quarter of the picture.
static double folds(int w, int h, const std::vector<std::uint8_t>& p) {
    if (w<3 || h<3) return 0;
    std::vector<float> l(std::size_t(w)*std::size_t(h)); double sum=0;
    for (std::size_t i=0;i<l.size();++i) sum+=l[i]=std::pow((p[i*4]*.299f+p[i*4+1]*.587f+p[i*4+2]*.114f)/255,2.2f);
    const float much=float(sum/double(l.size())*.2); long n=0;
    for (int y=0;y+2<h;++y) for (int x=0;x+2<w;++x) { const auto at=[&](int i, int j) { return l[std::size_t(j)*std::size_t(w)+std::size_t(i)]; }; n+=std::hypot(at(x+2,y)-at(x,y),at(x,y+2)-at(x,y))>much; }
    return double(n)/(double(w-2)*(h-2));
}

int main(int argc, char** argv) {
    const bool heights=argc==2 && std::string(argv[1])=="--heights";
    if (argc<9 && !heights) { std::fprintf(stderr,"genesis_sea_stills OUT.jpg EAST NORTH HEIGHT PITCH HEADING SUN_ELEVATION SUN_AZIMUTH [WIDTH HEIGHT SECONDS PRESSURE GRAVITY]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    if (heights) return compareHeights();
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const auto arg=[&](int i, double other) { return argc>i ? std::atof(argv[i]) : other; };
    const double x=arg(2,0), y=arg(3,0), alt=arg(4,2), rad=genesis::planet::kPi/180, pitch=arg(5,0)*rad, heading=arg(6,0)*rad, high=arg(7,40)*rad, sunTo=arg(8,0)*rad;
    gw::SeaModel model; model.pressurePa=arg(12,101325); model.gravity=arg(13,9.81);
    gw::Frame f; f.body=3; f.width=int(arg(9,960)); f.height=int(arg(10,540)); f.radius=model.radius; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::max(1.0,alt/50); f.seconds=arg(11,20);
    // The beach lies at 20 N, 0 E; metres count on the plane that touches there.
    const Vec o=genesis::planet::direction(20,0), oe=genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},o)), on=genesis::planet::cross(o,oe);
    const double R=model.radius; const Vec up=genesis::planet::normalize(oe*x+on*y+o*std::sqrt(R*R-x*x-y*y)), east=genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},up)), north=genesis::planet::cross(up,east);
    gw::Sea* layer=nullptr;
    double early=0;      // metres the first, coarse ground stands too high: STALE
    const auto ground=[&](Vec d, double) { return early+coast(genesis::planet::dot(d,oe)*R,genesis::planet::dot(d,on)*R); };
    if (alt>0) f.unit=std::max(std::max(std::min(alt,alt-ground(up,0))*.2,.002)/gw::kNear,alt/50);      // as World.cpp: the near plane at a fifth of the way to the sand
    gw::CloudAir air; gw::AirModel am; am.ozone=true;
    gw::Sea sea({gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { air.bind(d,n); },[&] { return &air.own(); }},ground,std::getenv("PHONE")!=nullptr); layer=&sea; sea.instant(!std::getenv("FLY")); sea.set(3,model);
    gw::Whirl whirl; if (const char* w=std::getenv("WHIRL")) { genesis::planet::VortexPlace p; double south=900; std::sscanf(w,"%lf %lf %lf",&p.core,&p.speed,&south); const Vec c=genesis::planet::normalize(oe*0.+on*-south+o*R); p.lat=std::asin(c.y)/rad; p.lon=genesis::planet::longitude(c); whirl.set(3,R,p,model.gravity,std::atof(std::getenv("BED") ? std::getenv("BED") : "1e4")); whirl.run(f.seconds+100); sea.whirls(&whirl); }
    std::unique_ptr<gw::DrifterLayer> floater; if (const char* w=std::getenv("FLOATER")) {
        unsigned seed=1; double e=0, n=-3000, moment=-60; std::sscanf(w,"%u %lf %lf %lf",&seed,&e,&n,&moment);
        floater=std::make_unique<gw::DrifterLayer>(gw::DrifterLayer::Hooks{gw::airGlsl(0)+"float drifterShade(vec3 p){ return cloudLit(p,1.); }\n",gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame& g) { auto b=air.own(); const auto e=g.toSceneAxis(g.eye); b.eye={e.x,e.y,e.z,b.eye.w}; b.to={g.sun.x,g.sun.y,g.sun.z,b.to.w}; air.bind(d,0,b); },[&](Vec d) { return gw::DrifterLayer::Water{ground(d,0),0,.7}; },[&] { return alt<0; }},std::getenv("PHONE")!=nullptr);
        floater->instant(true); genesis::planet::Drifter::Kind k; if (genesis::planet::Drifter::of({model.gravity,18,seed},k)) { floater->set(3,k); floater->call(genesis::planet::normalize(oe*e+on*n+o*std::sqrt(R*R-e*e-n*n)),-moment); }
        sea.ice({[](Vec) { return 0.; },[&](const gw::Frame&, double reach) { return floater->around(reach); },[&](gfx::Device& d, const gw::Frame& g) { floater->cast(d,g,700); }}); }
    gw::Undersea under(sea,std::getenv("PHONE")!=nullptr); under.instant(true); under.set(3); under.life().none(); std::unique_ptr<gw::DrifterLayer::Deep> deep; const bool dives=floater && alt<0; if (dives) { floater->water(&under); } if (floater) deep=std::make_unique<gw::DrifterLayer::Deep>(*floater);
    f.eye=up*(R+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=.92f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const Vec sun=up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high); f.sun=f.toSceneAxis(sun);

    dev->beginFrame(f.width,f.height);
    if (!layer->init(*dev)) { std::fprintf(stderr,"%s\n",sea.error().c_str()); return 1; }
    air.init(*dev); air.set(am,R);
    const std::string coastGlsl="float coast(float x,float y){ if(y>1.5e5||y<-1.5e5) y=clamp(y,-1.5e5,1.5e5); "+coastText()+(std::getenv("DEEP") ? std::string(" if(y<-2000.) h=-float(")+std::getenv("DEEP")+");" : std::string())+" return h; }\n";
    const std::string body=std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+coastGlsl, lit=body+"layout(location=0) out vec4 o;\n"+kGroundMain, bare="#define SHEET\n"+body+"layout(location=0) out vec4 o; layout(location=1) out vec4 b;\n"+kGroundMain;
    const auto pipe=[&](const std::string& s, bool sheet) {
        gfx::ShaderDesc d; d.glslVertex=gw::kFullScreen; d.glslFragment=s.c_str(); d.textureSlots=3; d.uniformSlots=3; d.label="coast"; gfx::PipelineDesc p; p.shader=dev->createShader(d); p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None;
        if (sheet) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
        if (!p.shader.valid()) std::fprintf(stderr,"%s\n",dev->lastError().c_str());
        return dev->createPipeline(p); };
    const auto draw=pipe(lit,false), drawSheet=pipe(bare,true);
    gw::Program film; if (!draw.valid() || !drawSheet.valid() || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",dev->lastError().c_str()); return 1; }
    const auto depth=[&](int w,int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const int hw=(f.width+1)/2, hh=(f.height+1)/2;
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot"); const auto z=depth(f.width,f.height);
    f.groundDepth=depth(hw,hh); f.groundSheet=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA16F,false,"sheet"); f.groundMarks=gw::target(*dev,hw,hh,gfx::PixelFormat::RGBA8,false,"marks"); f.groundWidth=hw; f.groundHeight=hh;
    const auto lens=gw::Lens::of(f); struct { float lens[4]; gw::float4 x,y,z; float clip[4]; gw::float4 up,e,n,sun,wet; } v{};
    std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z);
    v.up=gw::pack(up,alt); v.e=gw::pack(oe,genesis::planet::dot(f.eye,oe)); v.n=gw::pack(on,genesis::planet::dot(f.eye,on)); v.sun=gw::pack(sun,2*lens.wide[1]/f.height);
    air.prepare(*dev,f,lens);
    gfx::RenderTargetPassDesc g; g.colorCount=2; g.colors[0].texture=f.groundSheet; g.colors[1].texture=f.groundMarks; g.depth.texture=f.groundDepth; dev->beginRenderTargets(g);
    dev->setPipeline(drawSheet); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3);
    if (dives && !under.init(*dev)) { std::fprintf(stderr,"%s\n",under.error().c_str()); return 1; }
    if (floater) { floater->prepare(*dev,f); floater->sheet(*dev,f,f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view()); const auto& q=floater->seen(); std::printf("floaters %d, nearest %.0f m, %.0f m wide, %.1f m under, state %d %s\n",q.count,q.metres,q.wide,q.down,int(q.state),floater->error().c_str()); }
    dev->endPass();
    const auto t0=std::chrono::steady_clock::now();
    if (std::getenv("FLY")) for (int i=240;i>0;--i) {     // as a viewer does it: a flight of four seconds over 600 m to the same place
        gw::Frame g2=f; g2.eye=f.eye+(oe*2.5+on*-.8)*double(i); g2.seconds=f.seconds-i/60.0; layer->prepare(*dev,g2); dev->endFrame(); dev->beginFrame(f.width,f.height); }
    if (const char* w=std::getenv("STALE")) {      // the sea has learnt a coarse ground, then the finer one comes, and so many frames are drawn
        double metres=3; int frames=30; std::sscanf(w,"%lf %d",&metres,&frames); sea.instant(false); early=metres; for (int i=0;i<900;++i) { gw::Frame g2=f; g2.seconds=f.seconds; layer->prepare(*dev,g2); dev->endFrame(); dev->beginFrame(f.width,f.height); }
        early=0; for (int i=0;i<frames;++i) { gw::Frame g2=f; g2.seconds=f.seconds; layer->prepare(*dev,g2); dev->endFrame(); dev->beginFrame(f.width,f.height); } }
    gw::Waterline line; gw::WaterlinePass glass; if (const char* at=std::getenv("LINE")) {
        if (!glass.init(*dev,sea)) { std::fprintf(stderr,"%s\n",glass.error().c_str()); return 1; }
        layer->prepare(*dev,f); const auto l=gw::Lens::of(f); for (int i=0;i<60;++i) line.step(std::atof(at),sea.heightAt(up*R),ground(up,0),gw::Waterline::sides(up,l.x,l.y,l.z,l.wide),1/60.);
        f.eye=up*(R+line.eye()); f.altitude=line.eye(); std::printf("eye %.3f over %.3f under %d split %d\n",line.eye(),line.over(),line.under(),line.split());
    }
    gw::WhirlPass mist(std::getenv("PHONE")!=nullptr); mist.prepare(*dev,f,whirl,true);
    layer->prepare(*dev,f); if (dives) under.prepare(*dev,f); v.wet.x=sea.under() ? 1.f : 0.f; dev->endFrame(); dev->beginFrame(f.width,f.height);
    gfx::PassDesc p; p.colorTarget=color; p.depthTarget=z; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); dev->setPipeline(draw); air.bind(*dev,0); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3);
    if (floater) floater->opaque(*dev,f);
    if (!std::getenv("DRY")) layer->blend(*dev,f);
    if (dives) under.blend(*dev,f);
    if (deep) deep->blend(*dev,f);
    glass.draw(*dev,sea,f,line);
    if (!std::getenv("DRY")) mist.draw(*dev,sea,f,whirl,-ground(whirl.up,0),sea.under()); if (!mist.error().empty()) std::fprintf(stderr,"%s\n",mist.error().c_str());
    dev->endPass();
    // Under water the eye opens to what light there is.
    const float gain[4]={float(2.35*(sea.under() && !dives ? 1.6*std::exp(-alt*.045) : 1.0)),0,0,0};
    gfx::PassDesc q; q.colorTarget=shot; dev->beginPass(q); film.use(*dev); dev->setTexture(0,color); dev->setUniforms(0,gain,sizeof(gain)); dev->draw(3); dev->endPass();
    bool saved=false; double torn=0;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[1],w,h,4,out.data(),93); torn=folds(w,h,out); }); dev->endFrame();
    std::printf("%s ready %.2f, wave %.2f m, torn %.4f, %.1f s%s%s\n",argv[1],layer->ready(),sea.heightAt(f.eye),torn,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
