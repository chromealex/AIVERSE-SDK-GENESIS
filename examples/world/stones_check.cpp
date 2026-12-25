// Stills of the ground and its stones on a headless GLES 3 context: what World.cpp and its workers do, in one thread.
//   genesis_stones_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT] [stones.bin]
// AIR=1: with the air of globe.json; EXPOSURE: how far the camera opens, 1; FULL=1: the long shader of single grains, minutes without a video card.
// SEA=1: with its sea and the lower sides of floes (AIR=1 too); TILES=N: the picture after so many tiles of the ground and as many of the ice have arrived, BEDS=N: of the ground alone, LOOSE=1: in any order.
// YEAR=LS: the season at this longitude of the star, 270 is the northern winter; YEAR_OF="tilt cold hot rain days", degrees and mm: of a planet nobody has measured.
// SANDY=0: with EVEN, the share of loose sand, else soil lies there; USE="gravel": and of this material.
// REACH=60: shadows so many metres round the middle of the picture. EVEN=0.1: rubble of the body on even ground of its colour, a tenth of it bare rock: seconds. SHORE=0.1: a beach of that slope, its sea to the south. FOV: height of the picture, radians.
// CRYSTALS=0.1,400,0.4: diamond dust, `crystals` of Crystals.h (AIR=1 too). SUN_AT=0: degrees from the middle of the picture to the star, 109. AIR=1 draws the sky as well.
// GROW="grass trees", shares 0..1: with EVEN, plants in patches of a metre on that ground; moss where the body has it.
// LENS=1: through the macro lens of the viewer (MacroLens.h).
// BODY: a folder of examples/solar with shape.bin, one written by genesis_globe, or a .json file with the numbers of a planet nobody has mapped (planet/Imagine.h); then VISTAS=1 lists its places and
// VISTA="LAT LON X Y TX TY" stands X metres ahead and Y to the left of the middle of the place that lies there and looks to the other two, LAT, LON and HEADING are not read.
// STATION=LAT,LON,TURN: the station on snow of Camp.h; CAMP: so too, the camp of settlers.
// HEIGHTS=FOLDER: the Earth on its measured heights, as the page has them; the tiles come from the open archive by curl and stay in that folder. No towns, no roads, no line of the sea.
// HERD=BODY.glb[.gz],SPEED,AHEAD,ASIDE,WAY,METRES[,COUNT[,SIZE]]: a body of the scene that has walked METRES to a place AHEAD and ASIDE of the eye, WAY degrees to the right of the look; more of them stand
// beside it. With YEAR it leaves prints where snow lies (Prints.h); UNTROD=1: none. METRES=0: it was only just met.
// PITCH: degrees above the horizon.
#include "Stones.h"
#include "Moss.h"
#include "Herd.h"
#include "Camp.h"
#include "Macro.h"
#include "MacroLens.h"
#include "Floes.h"
#include "Heaven.h"
#include "Pack.h"
#include "Sea.h"
#include "Year.h"
#include "engine/data/Json.h"
#include "engine/render/Prisma.h"
#include "../planet/Canyons.h"
#include "../planet/Drifts.h"
#include "Worker.cpp"
#include <EGL/egl.h>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <webp/decode.h>
#include <zlib.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace pl=genesis::planet;
namespace render=aiverse::render;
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
static std::string file(const std::filesystem::path& p) { std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }
static std::string inflated(const std::string& in) {
    std::string out(in.size()*4+1024,'\0'); z_stream z{}; inflateInit(&z);
    z.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(in.data())); z.avail_in=uInt(in.size());
    for (;;) {
        z.next_out=reinterpret_cast<Bytef*>(out.data())+z.total_out; z.avail_out=uInt(out.size()-z.total_out);
        const int r=inflate(&z,Z_NO_FLUSH);
        if (r!=Z_OK) break;
        if (!z.avail_out) out.resize(out.size()*2);
    }
    out.resize(z.total_out); inflateEnd(&z); return out;
}
static const std::uint8_t* bytes(const std::string& s) { return reinterpret_cast<const std::uint8_t*>(s.data()); }

// The maps as the page packs them. p: width, height and pixels (RGBA) of life, ground, clouds and color.
static Incoming* packed(const std::string& relief, const std::intptr_t* p) {
    const int which[3]={0,1,3}; const auto side=[&](int k, int e) { return int(p[3*which[k]+e]); };
    auto* m=world_maps(int(relief.size()),side(0,0),side(0,1),side(1,0),side(1,1),side(2,0),side(2,1)); std::memcpy(world_maps_at(m,0),relief.data(),relief.size());
    for (int k=0;k<3;++k) {
        const auto* c=reinterpret_cast<const std::uint8_t*>(p[3*which[k]+2]); if (!c) continue;
        const int w=side(k,0), h=side(k,1); auto* to=world_maps_at(m,k+1); const bool tones=k==2 && !m->pictures[2].tones.tone.empty();
        for (std::size_t i=0;i<std::size_t(w)*std::size_t(h);++i) { const auto* a=c+i*4; if (tones) to[i]=std::uint8_t(.299*a[0]+.587*a[1]+.114*a[2]+.5); else for (int e=0;e<3;++e) to[i*3+e]=a[e]; }
        if (tones) for (int y=0, n=0;y<h;y+=2) for (int x=0;x<w;x+=2, n+=2) {
            double s[3]{}; for (int q=0;q<4;++q) { const auto* a=c+(std::size_t(y+q/2)*std::size_t(w)+std::size_t(x+q%2))*4; for (int e=0;e<3;++e) s[e]+=a[e]*.25; }
            auto* hue=world_maps_at(m,4); hue[n]=std::uint8_t(std::min(255.,-.168736*s[0]-.331264*s[1]+.5*s[2]+128.5)); hue[n+1]=std::uint8_t(std::min(255.,.5*s[0]-.418688*s[1]-.081312*s[2]+128.5));
        }
    }
    return m;
}

/// Measured heights for tiles that world_lacks() names (HEIGHTS): what ground-worker.js does on the page.
struct Fetch {
    std::filesystem::path store, lola; int body=-1;          // lola: of the Moon and Mars, whole files
    bool open(int b, const char* folder) {
        store=folder; body=b; std::filesystem::create_directories(store); const std::filesystem::path from="examples/atlas/heights";
        if (std::filesystem::exists(lola)) { const auto list=file(lola/"heights.json"); return world_moon(b,list.data(),int(list.size())); }
        const auto json=file(from/"heights.json"), dry=file(from/"dry.bin"), geoid=inflated(file(from/"geoid.bin")), wet=file(from/"lakes.bin"); if (dry.size()<4 || wet.size()<4) return false;
        const auto names=[](const std::string& f) { std::uint32_t n; std::memcpy(&n,f.data(),4); return int(n)*2; }; const int n=names(dry), m=names(wet); const auto blocks=inflated(dry.substr(std::size_t(4+n))), ponds=inflated(wet.substr(std::size_t(4+m)));
        return world_heights(b,json.data(),int(json.size()),bytes(dry)+4,n,bytes(blocks),int(blocks.size()),bytes(geoid),int(geoid.size())) && world_lakes(b,bytes(wet)+4,m,bytes(ponds),int(ponds.size()));
    }
    void bring(const std::vector<pl::Tile>& tiles, int things) const {
        for (int round=0;round<6 && body>=0;++round) {
            std::vector<std::string> all; for (const auto& t:tiles) { const std::string list=world_lacks(body,t.face,t.level,t.x,t.y,things); for (std::size_t a=0, e;(e=list.find('\n',a))!=std::string::npos;a=e+1) all.push_back(list.substr(a,e-a)); }
            std::sort(all.begin(),all.end()); all.erase(std::unique(all.begin(),all.end()),all.end()); if (all.empty()) return;
            const auto kept=[&](std::string n) { std::replace(n.begin(),n.end(),'/','_'); return store/n; };
            { std::ofstream list(store/"list"); bool first=true; for (const auto& n:all) if (n.starts_with("terrarium/") && !std::filesystem::exists(kept(n))) { list << (first ? "" : "next\n") << "url=\"https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/" << n << ".png\"\noutput=\"" << kept(n).string() << "\"\ndump-header=\"" << kept(n).string() << ".h\"\nfail\nsilent\nretry=3\n"; first=false; }
              list.close(); if (!first && std::system(("curl -Z --parallel-max 24 -K "+(store/"list").string()).c_str())) std::fprintf(stderr,"some heights did not come\n"); }
            for (const auto& n:all) {
                int z=0, x=0, y=0;
                if (char own[64]="heights.bin"; std::sscanf(n.c_str(),"lola/%d/%d/%d/%63s",&z,&x,&y,own)>=3) { std::ifstream f(lola/own,std::ios::binary); f.seekg(x); std::string raw(std::size_t(y),'\0'); f.read(raw.data(),y); raw=inflated(raw); world_moon_piece(body,z,bytes(raw),int(raw.size())); continue; }
                if (std::sscanf(n.c_str(),"terrarium/%d/%d/%d",&z,&x,&y)==3) {
                    const auto png=file(kept(n)); std::string by=file(kept(n)+=".h"); const std::string key="x-amz-meta-x-imagery-sources: "; const auto a=by.find(key); by=a==std::string::npos ? "" : by.substr(a+key.size(),by.find('\r',a)-a-key.size());
                    int w=0, h=0, c=0; auto* d=stbi_load_from_memory(bytes(png),int(png.size()),&w,&h,&c,3); if (d && w==256 && h==256) world_terrain(body,z,x,y,d,196608,by.c_str()); stbi_image_free(d);
                } else if (std::sscanf(n.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) world_shore(body,z,x,y,nullptr,0);
                else if (std::sscanf(n.c_str(),"road/%d/%d",&x,&y)==2) world_road(body,x,y,nullptr,0);
                else if (std::sscanf(n.c_str(),"built/%d-%d",&y,&x)==2) world_built(body,y,x,nullptr,0);
                else if (n.starts_with("plot/")) world_plot(body,n.c_str()+5,nullptr,0,0);
                else if (n.starts_with("ice/")) { const auto raw=inflated(file("examples/atlas/heights/"+n+".bin")); world_ice(body,n.c_str()+4,bytes(raw),int(raw.size())); }
            }
        }
    }
};

/// Even ground of one colour under real rubble and drifts: a picture of stones and grains in seconds, whatever the body.
struct Even final : pl::Surface {
    double R, share, sandy=std::getenv("SANDY") ? std::atof(std::getenv("SANDY")) : .784; std::uint8_t color[3]; Vec shore; double rise=0, grass=0, trees=0; std::uint8_t green[3]{};      // rise: of a beach from the sea to the north of `shore`
    Even(double r, const aiverse::Json& g, double rock) : R(r), share(rock) { for (std::size_t k=0;k<3;++k) color[k]=std::uint8_t(std::lround(std::sqrt(g["soil"][k].toDouble(.2))*255)); }
    double radius() const override { return R; }
    double sea() const override { return rise ? 0 : -1e18; }
    double height(Vec d, double) const override { const Vec p=d*R; return (p.y-shore.y*R)*rise+(rise ? .2 : 0)+(rise ? .5 : 1)*(.05*std::sin(p.x*1.3+p.y*.7)*std::sin(p.z*1.1-p.y*.9)+.012*std::sin(p.x*4.1+p.z*3.3)*std::sin(p.y*4.7)); }
    void fill(const pl::Tile& t, int n, double* h, pl::Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i,++h,++c) { *h=height(t.at(double(i)/n,double(j)/n),0); *c={}; c->sand=std::uint8_t(255*sandy*(1-share)); c->soil=std::uint8_t(255*(1-sandy)*(1-share)); c->rock=std::uint8_t(255*share); std::copy(color,color+3,c->color);
            if (grass+trees>0) { const Vec p=t.at(double(i)/n,double(j)/n)*R; const double k=std::clamp(.5+.9*std::sin(p.x*1.1+p.y*2.3)*std::sin(p.z*1.9-p.y*.8),0.,1.); c->grass=std::uint8_t(255*std::min(grass*k,1.)); c->trees=std::uint8_t(255*std::min(trees*k,1.)); c->sand=std::uint8_t(c->sand*(1-k)); for (int e=0;e<3;++e) c->color[e]=std::uint8_t(color[e]+(green[e]-color[e])*std::min(1.,(grass+trees)*k)); } }
    }
};

// main() is the platform's, it calls this.
int aiverseMain(int argc, char** argv) {
    if (argc<9) { std::fprintf(stderr,"genesis_stones_check BODY OUT.jpg LAT LON HEIGHT_M PITCH HEADING SUN_ELEVATION [WIDTH HEIGHT] [stones.bin]\n"); return 2; }
    if (!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    const std::filesystem::path body(argv[1]);
    const auto picture=[&](const char* name, std::intptr_t* p) { int w=0, h=0, n=0; auto* d=stbi_load((body/name).c_str(),&w,&h,&n,4); p[0]=d ? w : 0; p[1]=d ? h : 0; p[2]=reinterpret_cast<std::intptr_t>(d); };
    std::intptr_t p[12]{};
    int at=-1; std::string made;
    if (std::filesystem::exists(body/"shape.bin")) {
        const auto all=aiverse::Json::parse(file(body.parent_path()/"bodies.json"));
        std::string json="{}"; for (const auto& b : all["bodies"].items()) if (b["id"].str()==body.filename().string()) json=b.dump();
        const auto mesh=file(body/"shape.bin"); picture("color.jpg",p+9);
        at=world_open_rock(json.data(),int(json.size()),packed(mesh,p));
    } else if (body.extension()==".json") {
        const auto numbers=file(body); auto* o=world_imagine(numbers.data(),int(numbers.size()),1024); if (!o) { std::fprintf(stderr,"no such numbers\n"); return 1; }
        made=o->globe; const int size[4]={512,256,512,256}; auto* m=world_maps(int(o->relief.size()),size[0],size[1],size[2],size[3],0,0);
        for (int k=0;k<3;++k) std::memcpy(world_maps_at(m,k),world_imagined(o,k+1),std::size_t(world_imagined_size(o,k+1)));
        at=world_open(made.data(),int(made.size()),1024,512,m); world_imagined_drop(o);
    } else {
        const auto json=file(body/"globe.json"), relief=inflated(file(body/"height.bin"));
        const char* names[]={"life.jpg","ground.jpg","clouds.jpg","color.jpg"}; for (int i=0;i<4;++i) picture(names[i],p+3*i);
        const int w=int(aiverse::Json::parse(json)["width"].toDouble());
        at=world_open(json.data(),int(json.size()),w,w/2,packed(relief,p));
    }
    if (at<0) { std::fprintf(stderr,"no such body\n"); return 1; }
    Fetch fetch; fetch.lola="examples/solar/"+body.filename().string()+"/heights"; if (const char* e=std::getenv("HEIGHTS")) if (!fetch.open(at,e)) { std::fprintf(stderr,"heights: the lists do not open\n"); return 1; }
    pl::Season season; bool inYear=false, onMars=body.filename()=="mars"; const char* yearly=std::getenv("YEAR");
    if (yearly) {
        const double ls=std::atof(yearly); pl::YearOf y; double q[5]; const char* own=std::getenv("YEAR_OF");
        if (own && std::sscanf(own,"%lf %lf %lf %lf %lf",q,q+1,q+2,q+3,q+4)==5) y=pl::YearOf::of(q[0],q[1],q[2],q[3],1e5,1,q[4],false,false,false);
        else { y=pl::YearOf::of(onMars ? 25.19 : 23.44,-40,28,900,1e5,1,365,false,!onMars,onMars); if (!onMars) { const auto raw=inflated(file("examples/world/seasons/earth.bin")); season.open({bytes(raw),raw.size()}); } }
        inYear=season.at(y,ls); if (!inYear) { std::fprintf(stderr,"no season there\n"); return 1; }
        if (!season.ice.empty()) world_frozen(at,season.ice.data(),int(season.ice.size()),pl::Season::W);
    }
    if (const char* e=std::getenv("EVEN")) { const auto j=aiverse::Json::parse(file(body/"globe.json")); auto even=std::make_unique<Even>(bodies[std::size_t(at)]->radius(),j["ground"],std::atof(e));
        if (const char* rise=std::getenv("SHORE")) { even->rise=std::atof(rise); even->shore=pl::direction(std::atof(argv[3]),std::atof(argv[4])); }
        if (const char* grow=std::getenv("GROW")) { std::sscanf(grow,"%lf %lf",&even->grass,&even->trees); const auto& leaf=j["plants"]["ground"].isObject() ? j["plants"]["ground"] : j["plants"]["canopy"]; for (std::size_t k=0;k<3;++k) even->green[k]=std::uint8_t(std::lround(std::sqrt(leaf["leafColor"][k].toDouble(.05)*.8+.02)*255)); }
        if (std::getenv("SANDY")) bodies[std::size_t(at)]=std::move(even); else bodies[std::size_t(at)]=std::make_unique<pl::Drifts>(std::move(even),j["pressurePa"].toDouble(0)>100); }
    const auto& surface=*bodies[std::size_t(at)];
    if (std::getenv("VISTAS")) { std::puts(world_vistas(at,24)); return 0; }
    if (std::getenv("GORGES")) {        // places on the floors of the great canyons (planet/Canyons.h) and which way they run down
        if (const auto* q=pl::canyonsOf(&surface)) for (const auto& y:q->systems()) for (int k=1;k<9;++k) {
            const auto &t=y.trunk[y.trunk.size()*std::size_t(k)/10], &w=y.trunk[y.trunk.size()*std::size_t(k)/10+3]; const Vec d=q->place(y,t.x,t.y), to=q->place(y,w.x,w.y)-d, e=pl::normalize(pl::cross({0,1,0},d));
            std::printf("%.5f %.5f heading %.0f, floor %.0f, nine km aside %.0f\n",pl::latitude(d),pl::longitude(d),std::fmod(std::atan2(pl::dot(to,e),pl::dot(to,pl::cross(d,e)))/pl::kPi*180+360,360.),surface.height(d,10),surface.height(q->place(y,t.x,t.y+9000),10)); }
        return 0;
    }
    double lat=std::atof(argv[3]), lon=std::atof(argv[4]), heading=std::atof(argv[7])*pl::kPi/180; const double alt=std::atof(argv[5]), rad=pl::kPi/180, pitch=std::atof(argv[6])*rad, high=std::atof(argv[8])*rad;
    if (const char* e=std::getenv("VISTA")) {
        double q[6]{}; std::sscanf(e,"%lf %lf %lf %lf %lf %lf",q,q+1,q+2,q+3,q+4,q+5); const auto* all=pl::vistasOf(&surface); const auto* place=all ? all->near(pl::direction(q[0],q[1])) : nullptr; if (!place) { std::fprintf(stderr,"no place there\n"); return 1; }
        const Vec from=all->at(*place,q[2],q[3]), to=all->at(*place,q[4],q[5]), e0=pl::normalize(pl::cross({0,1,0},from)), n0=pl::cross(from,e0); lat=pl::latitude(from); lon=pl::longitude(from); heading=std::atan2(pl::dot(to-from,e0),pl::dot(to-from,n0));
    }
    const Vec up=pl::direction(lat,lon), north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up);
    { std::vector<pl::Tile> under; double a, b; const int face=pl::faceOf(up,a,b); for (int l=0;l<20;++l) { const int m=1<<l; under.push_back({face,l,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)}); } fetch.bring(under,0); }
    const double R=surface.radius(), floor=std::max(surface.height(up,.0015),surface.sea());

    namespace gfx=aiverse::gfx;
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3);
    render::Renderer3D renderer; render::Prisma prisma; gw::Ground ground; gw::Stones stones; gw::CloudAir sheets; gw::Heaven heaven;
    gw::Ground::View v; auto& f=v.frame;
    f.width=argc>10 ? std::atoi(argv[9]) : 960; f.height=argc>10 ? std::atoi(argv[10]) : 540;
    dev->beginFrame(f.width,f.height);
    const auto models=inflated(file(argc>11 ? argv[11] : "examples/atlas/ground/stones.bin"));
    if (!renderer.init(*dev) || !prisma.init(*dev) || !ground.init(*dev) || !stones.init(*dev) || !stones.models(*dev,bytes(models),models.size()) || !sheets.init(*dev) || !heaven.init(*dev)) { std::fprintf(stderr,"init: %s\n",std::string(dev->lastError()).c_str()); return 1; }
    prisma.configure(aiverse::Json::parse(R"({"hdr":"on","effects":[{"type":"smaa","threshold":0.065,"searchSteps":16}]})"),aiverse::Json());
    prisma.setQuality(render::PrismaQuality::High); renderer.setShadowMapSize(2048);

    f.radius=R; f.altitude=alt; f.pixels=1e5; f.unit=std::max(alt*.2,.002)/gw::kNear; f.dt=1/60.f;
    f.eye=up*(R+floor+alt); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
    const auto turn=render::quat::axisAngle({0,1,0},float(-heading))*render::quat::axisAngle({1,0,0},float(pitch));
    f.camera.setPose({0,0,0},turn); f.camera.fovY=std::getenv("FOV") ? float(std::atof(std::getenv("FOV"))) : .62f; f.camera.zNear=gw::kNear; f.camera.zFar=gw::kFar;
    const double to=heading+(std::getenv("SUN_AT") ? std::atof(std::getenv("SUN_AT"))*rad : 1.9); f.sun=f.toSceneAxis(up*std::sin(high)+(east*std::sin(to)+north*std::cos(to))*std::cos(high)); { const float e=std::getenv("EXPOSURE") ? float(std::atof(std::getenv("EXPOSURE"))) : 1.f; f.sunColor={.85f*e,.84f*e,.82f*e}; }
    const auto globe=!made.empty() ? made : std::filesystem::exists(body/"globe.json") ? file(body/"globe.json") : std::string("{}"); const auto json=aiverse::Json::parse(globe);
    gw::Macro macro;        // what the ground is made of; without its sheets the plain ground stands
    if (const std::filesystem::path from="examples/world/materials"; std::filesystem::exists(from/"layers.json")) {
        auto table=file(from/"layers.json");
        if (const char* use=std::getenv("USE")) if (const auto i=table.find("\""+std::string(use)+"\": {"); i!=std::string::npos) { const auto a=table.find("\"where\": {",i), e=table.find('}',a); table.replace(a,e+1-a,R"("where": {"slot":"plain","rain":[-9,1e9],"warm":[-1e9,1e9],"dark":[-9,9],"rust":[-9,9]})"); }
        // STONE=0..2: the stone of a bed (Macro::stoneOf), or on measured heights that of the bed at the eye.
        double base=0, west=0, share=0; const bool bedded=std::getenv("STONE") || (std::getenv("HEIGHTS") && pl::Strata::at(pl::direction(std::atof(argv[3]),std::atof(argv[4])),base,west,share));
        for (const auto& name : macro.add(0,globe,table,bedded)) {
            std::uint8_t* sheet[2]; for (int k=0;k<2;++k) { int w=0, h=0; const auto data=file(from/(name+(k ? "_look.webp" : "_form.webp"))); sheet[k]=WebPDecodeRGBA(bytes(data),data.size(),&w,&h); }
            if (sheet[0] && sheet[1]) macro.give(*dev,0,name,sheet[0],sheet[1]);
            WebPFree(sheet[0]); WebPFree(sheet[1]);
        }
        if (bedded) { double up, thick; const double high=floor+alt; const char* e=std::getenv("STONE"); const int stone=e ? std::atoi(e) : gw::Macro::stoneOf(pl::Strata::find(high-1.5-base,west,up,thick)); std::printf("stone %d\n",stone); for (int i=0;i<40;++i) macro.bed(0,stone,i*.1); }
        ground.warm(*dev,!std::getenv("FULL"));
        if (ground.failed()) { std::fprintf(stderr,"close ground: %s\n",std::string(dev->lastError()).c_str()); return 1; }
    }
    const auto lens=gw::Lens::of(f);
    gw::AirModel air; air.rayleighPermille=air.miePermille=0;
    v.air.airy=std::getenv("AIR")!=nullptr; if (v.air.airy) {
        const auto& a=json["air"]; air.rayleighPermille=a["rayleighPermille"].toDouble(1000); air.miePermille=a["miePermille"].toDouble(1000); air.rayleighHeightM=a["rayleighHeightM"].toDouble(8000); air.mieHeightM=a["mieHeightM"].toDouble(1200);
        for (int i=0;i<3;++i) { air.mieTint[i]=a["mieTint"][std::size_t(i)].toDouble(1000); air.groundPermille[i]=a["ground"][std::size_t(i)].toDouble(0); }
    }
    if (const char* ice=std::getenv("CRYSTALS")) { gw::Crystals c; std::sscanf(ice,"%lf,%lf,%lf",&c.depth,&c.height,&c.plates); sheets.crystals(c,alt); }
    sheets.set(air,R); sheets.prepare(*dev,f,lens);
    v.air.sheets=&sheets; v.air.block=sheets.block(); auto& b=v.air.block;
    b.sun={f.sunColor.x*float(pl::kPi),f.sunColor.y*float(pl::kPi),f.sunColor.z*float(pl::kPi),0};
    if (!v.air.airy) b.size={float(R),float(R)+1,1,1};
    if (inYear) {
        aiverse::gfx::TextureDesc t; t.width=pl::Season::W; t.height=pl::Season::H; t.repeat=true; t.data=season.map.data(); t.label="season"; v.season=dev->createTexture(t);
        v.year[0]=onMars ? 2.f : 1.f; v.year[1]=float(pl::Season::kLow); v.year[2]=float(pl::Season::kStep); v.year[3]=float(pl::Season::kDeep);
        if (!onMars) { const auto h=season.here(up,floor); b.season={float(h.snow),float(h.wither),float(h.bare),float(h.amber)}; std::printf("snow %.2f, withered %.2f, bare %.2f, amber %.2f\n",h.snow,h.wither,h.bare,h.amber); }
    }
    b.ozone.w=1; b.eye={0,float(R+floor+alt),0,float(floor+alt)}; b.to={f.sun.x,f.sun.y,f.sun.z,.0046f};

    render::float3 planes[4];
    { const auto x=turn.rotate({1,0,0}), y=turn.rotate({0,1,0}), z=turn.rotate({0,0,-1}); const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height);
      planes[0]=normalize(x+z*tw); planes[1]=normalize(x*-1.f+z*tw); planes[2]=normalize(y+z*th); planes[3]=normalize(y*-1.f+z*th); }
    const double pixel=2*lens.wide[1]/f.height;
    const auto clock=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    const double t0=clock(); double scree=0; int tiles=0, beds=0, lain=0;
    v.layered=std::getenv("SEA") && v.air.airy;
    const int most=std::getenv("TILES") ? std::atoi(std::getenv("TILES")) : 1<<30; std::uint32_t dice=7;
    const int bare=std::getenv("BEDS") ? std::atoi(std::getenv("BEDS")) : most;
    for (int i=0;i<40 && tiles<bare;++i) {
        ground.begin(100+i*20); ground.choose(f,pixel,planes,surface.sea()>-1e9 && !v.layered,v);
        if (ground.wishes.empty()) break;
        if (std::getenv("LOOSE")) for (std::size_t k=ground.wishes.size();k>1;--k) { dice=dice*1664525u+1013904223u; std::swap(ground.wishes[k-1],ground.wishes[dice%k]); }
        { std::vector<pl::Tile> all; for (const auto& w : ground.wishes) all.push_back({w.key.face,w.key.level,w.key.x,w.key.y}); fetch.bring(all,0); }
        for (const auto& w : ground.wishes) if (tiles<bare) { if (fetch.body>=0) fetch.bring({pl::Tile{w.key.face,w.key.level,w.key.x,w.key.y}},0); ground.take(*dev,w.key,*world_sheet(at,w.key.face,w.key.level,w.key.x,w.key.y)); ++tiles; }
    }
    ground.begin(1e4); ground.choose(f,pixel,planes,surface.sea()>-1e9 && !v.layered,v);
    const double t1=clock();
    stones.instant(true); stones.stand(0,true); stones.light(0,v.air);
    // FLAT=1: the stones of the pictures of the ground stay pictures.
    if (!std::getenv("FLAT")) { const auto raw=file("examples/world/materials/lying.bin"); if (!stones.lying(bytes(raw),raw.size())) { std::fprintf(stderr,"lying.bin\n"); return 1; } stones.pictures=[&](int i) { return macro.lying(i); }; stones.lean=!std::getenv("FULL"); }
    for (int i=0;i<(std::getenv("BARE") ? 0 : 30);++i) {
        f.seconds=200+i*20; stones.prepare(*dev,f);
        std::vector<gw::Want> w; stones.wants(w); if (w.empty()) break;
        for (const auto& q : w) { fetch.bring({pl::Tile{q.tile.face,q.tile.level,q.tile.x,q.tile.y}},1); const double t=clock(); const int n=world_grow(stones.name(),at,q.tile.face,q.tile.level,q.tile.x,q.tile.y); scree+=clock()-t; ++beds; lain+=(n-24)/int(sizeof(pl::Stone)); stones.give(*dev,0,q.tile,world_grown(),std::size_t(n)); }
    }
    const auto& what=macro.names(0); const int where=(what[4]=="moss" ? gw::Moss::Crust : 0)|(what[6]=="moss" ? gw::Moss::Wood : 0);
    gw::Moss moss({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& d, int n) { v.air.bind(d,n); }},[&] { renderer.bindCustomSunFrame(); },std::string("#define SHADE_HARD\n")+gw::kShadowGlsl,[&](int, Vec dir, bool drafts) { return ground.depth(0,dir,drafts); },[&](int) { return std::getenv("BARE") ? 0 : where; });
    { const auto raw=file("examples/world/plants/moss.bin"); if (!moss.init(*dev) || !moss.file(*dev,bytes(raw),raw.size())) { std::fprintf(stderr,"moss: %s\n",std::string(dev->lastError()).c_str()); return 1; } }
    if (!std::getenv("FULL")) moss.quality(.75f,1.5f,2e5);
    double sown=0; int beds2=0; for (int i=0;i<4;++i) { moss.prepare(*dev,f); std::vector<gw::Want> w; moss.wants(w); if (w.empty()) break; for (const auto& q:w) { const double t=clock(); const int n=world_grow("moss",at,q.tile.face,q.tile.level,q.tile.x,q.tile.y); sown+=clock()-t; ++beds2; moss.give(*dev,0,q.tile,world_grown(),std::size_t(n)); } }
    for (int i=0;i<40;++i) moss.prepare(*dev,f);
    if (where) std::printf("moss: %d beds %.1f ms each, %d tufts, %.0f triangles, nearest %.4f m\n",beds2,beds2 ? sown/beds2*1000 : 0,int(moss.tufts()),moss.triangles(),moss.brush(0,f.eye,0));
    const double t2=clock(); stones.prepare(*dev,f); const double t3=clock();
    std::unique_ptr<gw::Camp> camp;
    for (const char* key:{"STATION","CAMP"}) if (const char* e=std::getenv(key)) {
        gw::CampSpec c; std::sscanf(e,"%lf,%lf,%lf",&c.lat,&c.lon,&c.turn); c.polar=key[0]=='S'; for (std::size_t k=0;k<3;++k) c.soil[k]=float(json["ground"]["soil"][k].toDouble(.3));
        camp=std::make_unique<gw::Camp>([&] { renderer.bindCustomSunFrame(); },[&](int) { return &v.air; },[&](int, Vec d) { return surface.height(d,.05); }); camp->set(0,R,c);
        if (!camp->init(*dev)) { std::fprintf(stderr,"%s\n",camp->error().c_str()); return 1; } for (int i=0;i<40;++i) camp->prepare(*dev,f); std::printf("camp: ready %.2f\n",camp->ready());
    }
    // The sea as World.cpp sets it up.
    const bool wet=v.layered; std::unique_ptr<gw::Sea> sea; std::unique_ptr<gw::Floes> floes; std::unique_ptr<gw::Pack> pack;
    if (wet) {
        floes=std::make_unique<gw::Floes>(gw::Floes::Hooks{gw::airGlsl(0),gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame&) { v.air.bind(d,0); },[&] { return alt<0; }});
        sea=std::make_unique<gw::Sea>(gw::SeaAir{gw::CloudAir::kTextures,[](int n) { return gw::CloudAir::glsl(n); },[&](gfx::Device& d, int n) { sheets.bind(d,n); }},[&](Vec dir, double) { double h=-4000; ground.height(0,dir,R,h); return h; });
        sea->instant(true); sea->set(0,{.radius=R}); if (!floes->init(*dev) || !sea->init(*dev)) { std::fprintf(stderr,"sea: %s%s\n",floes->error().c_str(),sea->error().c_str()); return 1; }
        pack=std::make_unique<gw::Pack>(gw::Pack::Hooks{gw::airGlsl(0),gw::CloudAir::kTextures,[&](gfx::Device& d, const gw::Frame&) { v.air.bind(d,0); },[&] { return alt<0; },{},[&] { return floes->whole(); }});
        if (!pack->init(*dev)) { std::fprintf(stderr,"pack: %s\n",pack->error().c_str()); return 1; }
        pack->set(*dev,0); floes->set(*dev,0); sea->ice({[&](Vec dir) { return pack->share(dir); },[&](const gw::Frame&, double) { return floes->parts()>0; },[&](gfx::Device& d, const gw::Frame& g) { floes->cast(d,g); }});
        const int hw=(f.width+1)/2, hh=(f.height+1)/2; gfx::TextureDesc d; d.width=hw; d.height=hh; d.filter=gfx::Filter::Nearest; d.renderTarget=true;
        d.format=gfx::PixelFormat::Depth; f.groundDepth=dev->createTexture(d); d.format=gfx::PixelFormat::RGBA16F; f.groundSheet=dev->createTexture(d); d.format=gfx::PixelFormat::RGBA8; f.groundMarks=dev->createTexture(d); f.groundWidth=hw; f.groundHeight=hh;
        std::vector<gw::Want> w; const double p0=clock(); int rafts=0;
        for (gw::Layer* l : {static_cast<gw::Layer*>(pack.get()),static_cast<gw::Layer*>(floes.get())}) for (int i=0;i<400;++i) {      // TILES counts here anew: the page asks for all the layers side by side, eight tiles at a time
            l->prepare(*dev,f); w.clear(); l->wants(w); if (w.empty() || rafts>=most) break;
            std::stable_sort(w.begin(),w.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; });
            if (w.size()>8) w.resize(8);
            for (const auto& q : w) if (rafts<most) { const int n=world_grow(l->name(),at,q.tile.face,q.tile.level,q.tile.x,q.tile.y); l->give(*dev,0,q.tile,world_grown(),std::size_t(n)); ++rafts; } }
        pack->prepare(*dev,f); floes->prepare(*dev,f); std::printf("ice: %d tiles, %.1f ms each, %d drawn, share here %.2f\n",rafts,(clock()-p0)/std::max(rafts,1)*1000,pack->parts(),pack->share(up));
        const auto clip=f.camera.proj(float(f.width)/float(f.height),dev->info().clipDepthZeroToOne)*f.camera.view();
        gfx::RenderTargetPassDesc g; g.colorCount=2; g.colors[0].texture=f.groundSheet; g.colors[0].clearColor[3]=60000; g.colors[1].texture=f.groundMarks; g.depth.texture=f.groundDepth;
        dev->beginRenderTargets(g); ground.sheet(*dev,v,clip); floes->sheet(*dev,f,clip); pack->sheet(*dev,f,clip); dev->endPass(); sea->prepare(*dev,f);
    }
    renderer.lighting.sunDir=f.sun; renderer.lighting.sunIntensity=f.sunColor.x;
    const double reach=std::getenv("REACH") ? std::atof(std::getenv("REACH")) : std::clamp(alt*2.6,1.5,60000.);
    renderer.setShadowQuality(render::ShadowQuality::Medium);
    { render::float3 mid{0,float(-alt/f.unit),0}; const auto z=turn.rotate({0,0,-1}); if (z.y<-.05f) { mid=z*std::min(float(alt/f.unit)/-z.y,float(reach*.7/f.unit)); mid.y=float(-alt/f.unit); }
      const float s=float(reach/f.unit); renderer.setShadowBounds(mid-render::float3{s,s*.35f,s},mid+render::float3{s,s*.35f,s}); }
    gfx::TextureDesc t; t.width=f.width; t.height=f.height; t.renderTarget=true; t.format=gfx::PixelFormat::RGBA8; const auto shot=dev->createTexture(t);
    gw::MacroLens glass; const bool lensed=std::getenv("LENS")!=nullptr; if (lensed) { while (!glass.on() && !dev->lastError()[0] && glass.error().empty()) glass.step(*dev,alt,1,!std::getenv("FULL")); for (int i=0;i<20;++i) glass.step(*dev,alt,1,false); }
    gw::Herd herd({gw::CloudAir::kTextures,[](int n) { return gw::airGlsl(n); },[&](gfx::Device& d, int n) { v.air.bind(d,n); }},[&] { renderer.bindCustomSunFrame(); },gw::kShadowGlsl,[&](int, Vec d, double& h) { return ground.height(0,d,R,h); }); gw::Prints prints(!std::getenv("FULL")); const bool walks=std::getenv("HERD")!=nullptr;
    if (walks) {
        const std::string what=std::getenv("HERD"); std::vector<std::string> part{""}; for (char c:what) if (c==',') part.emplace_back(); else part.back()+=c; part.resize(8); const auto num=[&](int i, double other) { return part[std::size_t(i)].empty() ? other : std::atof(part[std::size_t(i)].c_str()); };
        const bool zipped=part[0].ends_with(".gz"); const std::string path=zipped ? part[0].substr(0,part[0].size()-3) : part[0], base=path.substr(0,path.rfind('.')), name=base.substr(base.rfind('/')+1);
        const auto unzip=[](const std::string& in) { std::string out(1<<26,'\0'); z_stream z{}; inflateInit2(&z,31); z.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(in.data())); z.avail_in=uInt(in.size()); z.next_out=reinterpret_cast<Bytef*>(out.data()); z.avail_out=uInt(out.size()); ::inflate(&z,Z_FINISH); out.resize(z.total_out); inflateEnd(&z); return out; };
        if (!herd.init(*dev) || !prints.init(*dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; } const double speed=num(1,1), way=heading+num(4,90)*rad, gone=num(5,20), size=num(7,1); const int count=int(num(6,1)), k=herd.kind(*dev,name,zipped ? unzip(file(part[0])) : file(path),speed); if (k<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
        const char* end[]={".webp",".n.webp",".m.webp"}; for (int i=0;i<3;++i) { int w=0, h=0; const auto data=file(base+end[i]); if (auto* p=WebPDecodeRGBA(bytes(data),data.size(),&w,&h)) { herd.picture(*dev,k,i,w,h,p); WebPFree(p); } }
        const auto lies=[&](Vec d) { double h=0; ground.height(0,d,R,h); return std::max(inYear && !onMars ? season.here(d,h).snow : 0.,ground.white(0,d)); }; if (!std::getenv("UNTROD")) { ground.prints=herd.prints=&prints; herd.snow=lies; }
        herd.floor=[&](const gw::Frame& g) { return [q=gw::Ground::Floor{&v,g.eye,g.unit,1},R](Vec d, double& h, Vec* n) { return q.height(d,R,h,n); }; }; herd.settling(true); const double last=f.seconds; const Vec along=north*std::cos(way)+east*std::sin(way), ahead=north*std::cos(heading)+east*std::sin(heading), aside=east*std::cos(heading)-north*std::sin(heading);
        const int steps=std::max(30,int(gone/(speed*size)*60)); for (int i=0;i<=steps;++i) { f.seconds=last-(steps-i)/60.; const double left=gone*(1-double(i)/steps); std::vector<gw::Beast> all;
            for (int n=0;n<count;++n) { gw::Beast b; b.id=std::uint32_t(n+1); b.kind=k; b.size=float(size*(1-.07*n)); b.dir=pl::normalize(up*R+ahead*(num(2,6)+n*2.7*size)+aside*(num(3,0)+(n%2 ? 1.9 : 0)*size)-along*left); b.heading=way; b.phase=100+n*.37-left/(herd.stride(k)*b.size); b.was=b.act=gone>0 ? gw::Deed::Walk : gw::Deed::Stand; all.push_back(b); }
            herd.show(0,all); f.dt=1/60.f; herd.prepare(*dev,f); herd.tend(*dev,1/600.); }
        std::printf("%d bodies, %d prints, snow %.2f under the eye\n",herd.drawn(),prints.count(),lies(up));
    }
    // Shaders of the ground are built when a tile first asks for them: drawn again until all are there.
    double spent=1e9; int last=0; for (int round=0;;++round) {
    const double began=clock();
    renderer.beginScene(f.camera,f.width,f.height); const auto across=turn.rotate({1,0,0}), aloft=turn.rotate({0,1,0}), behind=turn.rotate({0,0,1});
    renderer.drawCustomShadow([&](gfx::Device& d) { ground.cast(d,v,renderer.lightViewProj(),reach*3); f.sunClip=renderer.lightViewProj(); stones.shadow(d,f); if (walks) { f.column.moving=true; herd.shadow(d,f); f.column.moving=false; } if (camp) camp->shadow(d,f); });
    stones.submit(renderer,f);
    renderer.drawCustomOpaque([&](gfx::Device& d) { ground.draw(d,renderer,v,macro,.6/pixel,macro.far(v.frame.body,pixel,!std::getenv("FULL")),nullptr); if (!std::getenv("BARE")) stones.opaque(d,f); if (walks) herd.opaque(d,f); moss.opaque(d,f); if (camp) camp->opaque(d,f); if (floes) floes->opaque(d,f); if (pack) pack->opaque(d,f); if (v.air.airy) heaven.space(d,f,v.air,across,aloft,behind,1.f); });
    if (v.air.airy) renderer.drawCustom([&](gfx::Device& d) { heaven.air(d,f,v.air,across,aloft,behind,d.info().clipDepthZeroToOne); });
    if (sea) renderer.drawCustom([&](gfx::Device& d) { sea->blend(d,f); pack->blend(d,f); });
    if (lensed) renderer.consumeResolvedSceneDepth([&](gfx::Device&, gfx::TextureHandle depth, const render::mat4&, render::float3) { glass.depth(depth); });
    gfx::PassDesc pass; pass.colorTarget=lensed ? glass.target(*dev,f.width,f.height) : shot; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=v.air.airy ? .35f : 0;
    renderer.render(pass,&prisma); renderer.resolvePrisma(); dev->endPass();
    if (lensed) { glass.gather(*dev,lens,std::sin(pitch),alt); gfx::PassDesc over; over.clearColorEnabled=false; over.colorTarget=shot; dev->beginPass(over); glass.lay(*dev,false); dev->endPass(); }
    bool built=false; do built|=ground.warm(*dev,!std::getenv("FULL")); while (ground.warming());
    if (ground.failed()) { std::fprintf(stderr,"close ground: %s\n",std::string(dev->lastError()).c_str()); return 1; }
    if (last) spent=std::min(spent,clock()-began); if (last>4 || round>20) break; if (!built) ++last;      // and five times more, for the time of a frame when all is built
    dev->endFrame(); dev->beginFrame(f.width,f.height);
    }
    bool saved=false;
    dev->captureTexture(shot,[&](int w,int h,std::vector<std::uint8_t> out) { saved=w>0 && stbi_write_jpg(argv[2],w,h,4,out.data(),93); }); dev->endFrame();
    std::printf("%s: %d sheets %.1f s; %d beds %.1f ms each, %d stones, %d drawn, sorted in %.1f ms, ready %.2f; frame %.2f s %s\n",argv[2],tiles,t1-t0,beds,beds ? scree/beds*1000 : 0,lain,stones.drawn(0),(t3-t2)*1000,stones.ready(),spent,std::string(dev->lastError()).c_str());
    return saved ? 0 : 1;
}
