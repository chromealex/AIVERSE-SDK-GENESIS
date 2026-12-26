// Stills of the weather (Rain.h) under the clouds of a planet, over a bare plain, on a headless GLES 3 context.
//   genesis_weather_check MAPS OUT.jpg LAT LON WISH PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [HIGH_M [GROUND_C]]]
// MAPS: a folder written by genesis_globe with clouds. WISH: planet::Wish, 0 for what the clouds give. HEADING: 0 looks away from the star at 180. HIGH_M: of the eye.
// SHOWER="ammonia 3000 9000 0 2 1500 0": what falls from a layer of its own (planet/Showers.h): lower side, top, end, mm, sight in m, frozen.
// The maps of Venus: its acid rain, HIGH_M 40000 is under its clouds, 49000 in them.
// Prints how much of the planet has rain at this moment, for the rule of WeatherRules::pour. STRIKE=METRES in the environment: a lightning so far ahead. LEAN=1: as on a phone.
#include "Rain.h"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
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

static const char* kGround=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
in vec2 vUv; layout(location=0) out vec4 o;
)";
static const char* kGroundMain=R"(
void main(){ vec3 d=lensRay(vUv), L=vec3(0.), hL, hT; weatherFrom(normalize(cEye.xyz)); float g=hit(aEye.xyz,d,aSize.x).x; bool on=g>0.&&g<1e29;
  if(on){ vec3 p=aEye.xyz+d*g, n=normalize(p); float mu=dot(n,aTo.xyz); vec2 q=floor(vec2(atan(-n.z,n.x),asin(n.y))*57.29578/5.); vec3 c=mod(q.x+q.y,2.)>0.?vec3(.10,.115,.055):vec3(.11,.12,.06); vec3 a=p-aEye.xyz, e0=normalize(vec3(-aEye.z,0.,aEye.x)), n0=cross(normalize(aEye.xyz),e0); vec2 w=vec2(dot(a,e0),dot(a,n0)); if(abs(w.x-1.)<3.5) c=vec3(.11); c*=.85+.3*step(.5,fract(w.y/8.))*step(.5,fract(w.x/8.)); c=snowed(wetted(c),n,n,1.);
    L=c*(airSun(aSize.x,mu)*max(mu,0.)*exp(-cloudDepth(weatherAt(n,200.))*.2)+airSky(mu))*.3183; }
  airHaze(d,on?g:1e30,hL,hT); if(!on) L=vec3(0.); L=L*hT+hL; gl_FragDepth=on?lensDepth(g,lensAlong(d)):1.; o=vec4(rtsEncodeScene(L),1.); }
)";
static const char* kProbe=R"(
in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 e=normalize(cEye.xyz); weatherFrom(e); vec2 w=weatherAt(e,300.); float a=(vUv.x-.5)*6.2831853, b=(.5-vUv.y)*3.14159265; o=vec4((w.x+1.)/3.,w.y,pourOf(weatherGet(textureLod(uWorld,mapUv(vec3(cos(b)*cos(a),sin(b),-cos(b)*sin(a))),0.))),1.); }
)";
static const char* kFilm=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
vec3 aces(vec3 x){ x=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*x; x=(x*(x+.0245786)-.000090537)/(x*(.983729*x+.432951)+.238081); return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*x,0.,1.); }
void main(){ vec3 c=aces(texture(tex0,vUv).rgb*2.35); c=mix(c,c*c*(3.-2.*c),.35); o=vec4(pow(c,vec3(1./2.2)),1.); }
)";

int main(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_weather_check MAPS OUT.jpg LAT LON WISH PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT [HIGH_M [GROUND_C]]]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    namespace gfx=aiverse::gfx;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    const std::string maps=std::string(argv[1])+"/";
    std::ifstream in(maps+"globe.json"); const std::string text{std::istreambuf_iterator<char>(in),{}};
    const auto number=[&](const std::string& key, double other) { const auto i=text.find("\""+key+"\":"); return i==std::string::npos ? other : std::atof(text.c_str()+i+key.size()+3); };
    gw::CloudSky sky; sky.radius=number("radiusKm",6371)*1000; sky.baseM=number("baseM",1000); sky.topM=number("topM",11000); sky.windMS=number("windMS",10); sky.cells=int(number("cells",3));
    sky.air.rayleighPermille=number("rayleighPermille",1000); sky.air.rayleighHeightM=number("rayleighHeightM",8000); sky.air.miePermille=number("miePermille",1000); sky.air.mieHeightM=number("mieHeightM",1200);
    if (const auto i=text.find("\"ground\":[",text.find("deckPermille")); i!=std::string::npos) std::sscanf(text.c_str()+i,"\"ground\":[%lf,%lf,%lf",&sky.air.groundPermille[0],&sky.air.groundPermille[1],&sky.air.groundPermille[2]); if (const auto i=text.find("\"mieTint\":["); i!=std::string::npos) std::sscanf(text.c_str()+i,"\"mieTint\":[%lf,%lf,%lf",&sky.air.mieTint[0],&sky.air.mieTint[1],&sky.air.mieTint[2]); sky.air.hotC=number("surfaceC",15);
    sky.air.ozone=text.find("\"stage\":\"animals\"")!=std::string::npos;
    int channels=0; auto* pixels=stbi_load((maps+"cloud-layer.jpg").c_str(),&sky.layerWidth,&sky.layerHeight,&channels,4); sky.layer=pixels;
    const double lat=std::atof(argv[3]), lon=std::atof(argv[4]), alt=argc>11 ? std::atof(argv[11]) : 2, rad=genesis::planet::kPi/180, pitch=std::atof(argv[6])*rad, heading=std::atof(argv[7])*rad, high=std::atof(argv[8])*rad;
    gw::Frame f; f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540;
    f.radius=sky.radius; f.altitude=alt; f.pixels=1000; f.dt=1/60.f; f.unit=std::max(.05,alt/50);
    const Vec up=genesis::planet::direction(lat,lon), north=genesis::planet::normalize(Vec{0,1,0}-up*up.y), east=genesis::planet::cross(north,up);
    f.eye=up*(sky.radius+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    f.camera.fovY=.85f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double sunTo=0; const Vec sun=up*std::sin(high)+(east*std::sin(sunTo)+north*std::cos(sunTo))*std::cos(high); f.sun=f.toSceneAxis(sun);

    gw::Clouds clouds; clouds.instant(true);
    dev->beginFrame(f.width,f.height);
    if (!pixels || !clouds.init(*dev) || !clouds.add(*dev,0,sky)) { std::fprintf(stderr,"%s\n",clouds.error().c_str()); return 1; }
    stbi_image_free(pixels); const auto wish=genesis::planet::Wish(std::atoi(argv[5])); const double groundC=argc>12 ? std::atof(argv[12]) : 14;
    { static constexpr double skies[][3]={{0,0,0},{-.6,.3,.25},{1.05,.17,.5},{1.3,.5,.45},{1.75,.95,.35},{-.35,.1,.25},{-.6,.2,.2},{0,0,0},{1.55,.92,.35}}; const auto& q=skies[int(wish)]; const bool gyre=wish==genesis::planet::Wish::Hurricane; clouds.wish(0,up,q[0],q[1],q[2],int(wish)>0 && !gyre);
      // Off the middle of the hurricane by so many kilometres to the south.
      if (gyre) clouds.whirl(0,genesis::planet::normalize(up*sky.radius+north*(std::getenv("OFF") ? 1e3*std::atof(std::getenv("OFF")) : 0)),2.2e4,true); }
    gw::CloudAir air; air.init(*dev); air.set(sky.air,sky.radius);
    gw::Program ground, film;
    if (!ground.init(*dev,"bare ground",{std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+gw::Clouds::weatherGlsl(1,3)+kGroundMain,5,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Opaque,true}) || !film.init(*dev,"film",{kFilm,1,1,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s%s\n",ground.error().c_str(),film.error().c_str()); return 1; }
    const auto depth=[&](int w,int h) { gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; return dev->createTexture(d); };
    const auto half=[&](int n) { return (n+1)/2; };
    const auto color=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA16F,false,"scene"), small=gw::target(*dev,half(f.width),half(f.height),gfx::PixelFormat::RGBA16F,false,"small"), shot=gw::target(*dev,f.width,f.height,gfx::PixelFormat::RGBA8,false,"shot");
    const auto z=depth(f.width,f.height), zSmall=depth(half(f.width),half(f.height)); f.groundDepth=zSmall; f.groundWidth=half(f.width); f.groundHeight=half(f.height);
    const auto lens=gw::Lens::of(f); struct { float lens[4]; aiverse::render::float4 x,y,z; float clip[4]; aiverse::render::float4 more; } v{};
    std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=gw::pack(lens.x); v.y=gw::pack(lens.y); v.z=gw::pack(lens.z); v.more={2*lens.wide[1]/float(f.height),0,0,0};
    // Depth only where it is written: the pipeline above has no depth writes, so the sphere's depth is drawn by its own.
    gfx::ShaderDesc sd; const std::string body=std::string(gw::kPlaceGlsl)+kGround+gw::kLensGlsl+gw::CloudAir::glsl(0)+gw::Clouds::weatherGlsl(1,3)+kGroundMain;
    sd.glslVertex=gw::kFullScreen; sd.glslFragment=body.c_str(); sd.textureSlots=5; sd.uniformSlots=3; sd.label="ground"; gfx::PipelineDesc pd; pd.shader=dev->createShader(sd); pd.indexType=gfx::IndexType::None; pd.cull=gfx::CullMode::None; const auto pipe=dev->createPipeline(pd);
    const auto bare=[&](gfx::TextureHandle c, gfx::TextureHandle d) {
        gfx::PassDesc p; p.colorTarget=c; p.depthTarget=d; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev->beginPass(p); dev->setPipeline(pipe); air.bind(*dev,0); clouds.bindWeather(*dev,0,1,3); dev->setUniforms(0,&v,sizeof(v)); dev->draw(3); };
    const auto t0=std::chrono::steady_clock::now();
    air.prepare(*dev,f,lens); clouds.prepare(*dev,f); bare(small,zSmall); dev->endPass(); clouds.prepare(*dev,f); f.groundSheet=small;
    // The cloud overhead, and how much of the planet has rain now.
    gw::Program probe; const auto world=gw::target(*dev,256,128,gfx::PixelFormat::RGBA8,false,"rain of the planet");
    if (!probe.init(*dev,"probe",{gw::Clouds::weatherGlsl(1,0)+genesis::planet::WeatherRules::kPourGlsl+kProbe,2,2,{gfx::PixelFormat::RGBA8}})) { std::fprintf(stderr,"%s\n",probe.error().c_str()); return 1; }
    gw::openTargets(*dev,{world},true,true); probe.use(*dev); clouds.bindWeather(*dev,0,1,0); dev->draw(3); dev->endPass();
    double amount=-9, top=0, share=0;
    dev->captureTexture(world,[&](int w,int h,std::vector<std::uint8_t> out) { double all=0; for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const auto* q=&out[std::size_t(y*w+x)*4]; const double a=std::cos((.5-(y+.5)/h)*3.14159265); all+=a; if (q[2]>12) share+=a; amount=q[0]/85.-1; top=q[1]/255.; } share/=all; });
    dev->endFrame(); dev->beginFrame(f.width,f.height);
    // As in World.cpp: the numbers of the weather go into the air of the body, and the layer draws the rest.
    gw::Air scene; scene.airy=true; scene.sheets=&air; gw::Rain rain(gw::Rain::Hooks{[&](gfx::Device& g, const gw::Frame&) { scene.bind(g,0); },[](int, Vec) { return std::getenv("SEA") ? 0. : .001; },&clouds,nullptr,{},
        [](int, Vec, double& h) { h=std::getenv("POOL") ? -.2 : .001; return true; },[&](int, Vec from, double, std::vector<gw::Boulder>& out) { if (std::getenv("ROCK")) out.push_back({from+north*1.2,.5,.12}); }},std::getenv("LEAN") ? gw::RainQuality::phone() : gw::RainQuality{});
    const bool venus=text.find("\"name\":\"Venus\"")!=std::string::npos; genesis::planet::Showers own; char of[24]=""; int icy=0; float tint[3]{.9f,.92f,.95f};
    if (const char* q=std::getenv("SHOWER"); q && std::sscanf(q,"%23s %lf %lf %lf %lf %lf %d",of,&own.baseM,&own.topM,&own.endM,&own.dropMm,&own.seeM,&icy)>=6) { own.of=genesis::planet::Showers::named(of); own.frozen=icy!=0; std::copy(tint,tint+3,own.color); }
    const auto clime=own.any() ? genesis::planet::Clime::of("made",number("pressurePa",101325),number("gravityG",1)*9.80665,0,-90,-40,-60,&own) : venus ? genesis::planet::Clime::of("venus",number("pressurePa",9.2e6),8.87,0,404,465,464) : genesis::planet::Clime::of("earth",101325,9.80665,990,-19,36,15); gw::Rain::Place at; at.body=0; at.dir=up; at.high=at.ground=alt; at.groundC=groundC; at.radius=sky.radius;
    rain.step(at,clime,0); rain.wish=wish; for (int i=0;i<40*30;++i) { rain.above(amount,top,share>0 ? 1 : 0); rain.step(at,clime,1/30.); }
    if (const char* q=std::getenv("STRIKE")) rain.strike(std::atof(q),.12,std::getenv("ALONG")!=nullptr);
    if (const char* q=std::getenv("TWISTER")) rain.grow(std::atof(q));
    air.weather(rain.mist(),rain.falls(),rain.tint()); clouds.weather(0,rain.mist(),rain.falls(),rain.tint()); scene.block=air.block(); scene.block.sun={f.sunColor.x*3.14159265f,f.sunColor.y*3.14159265f,f.sunColor.z*3.14159265f,scene.block.sun.w}; const auto eye=f.toScene({0,0,0}); scene.block.eye={float(-eye.x*f.unit),float(-eye.y*f.unit),float(-eye.z*f.unit),float(alt)}; scene.block.to={f.sun.x,f.sun.y,f.sun.z,.0047f};
    for (int i=0, n=std::getenv("N") ? std::atoi(std::getenv("N")) : 40;i<n;++i) { f.dt=1/60.f; bare(color,z); rain.blend(*dev,f); dev->endPass(); }
    if (const char* q=std::getenv("MOVE")) {      // the eye goes on and turns while the rain holds still: splashes have to stay where they fell
        double metres=0, turn=0; std::sscanf(q,"%lf %lf",&metres,&turn); f.dt=1e-6f; f.eye=f.eye+north*metres;
        f.camera.setPose({0,0,0},aiverse::render::quat::axisAngle({0,1,0},float(-heading-turn*rad))*aiverse::render::quat::axisAngle({1,0,0},float(pitch)));
    }
    bare(color,z); clouds.blend(*dev,f); rain.blend(*dev,f); dev->endPass(); if (!rain.error().empty()) std::fprintf(stderr,"%s\n",rain.error().c_str());
    gfx::PassDesc p; p.colorTarget=shot; dev->beginPass(p); film.use(*dev); dev->setTexture(0,color); dev->draw(3); dev->endPass();
    bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s cloud %.2f %.2f, rain over %.1f %% of the planet, fall %.2f snow %.2f wet %.2f ready %.2f, %.1f s%s%s\n",argv[2],amount,top,share*100,rain.now.fall,rain.now.snow,rain.soaked.wet,clouds.ready(),std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(),dev->lastError().empty() ? "" : ", ",dev->lastError().c_str());
    return saved ? 0 : 1;
}
