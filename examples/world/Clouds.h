#pragma once
// Clouds of a planet as bodies: one density at every height, so a cloud seen from orbit is the cloud one flies into.
// The climate says how much cloud stands where, how high it grows and which wind carries it (genesis_globe:
// cloud-layer.jpg and `clouds` in globe.json); the shapes inside these rules are drawn. docs/world-viewer.md, "Облака".
//
// The weather (amount, height of the tops) is drawn beforehand into sheets: the whole planet and two squares around the
// eye. The march (Volume.h) reads them and cuts the shapes out with noise. Finer noise only adds to coarser.
//
// All of it moves. The climate stays; what departs from it rides the belt of its latitude, turns with the storms, grows and
// melts. The clock of the weather is the layer's own: moving the hour of the day or the camera never makes it jump. It runs
// faster the higher the eye is, pace() says how many times.
#include "CloudAir.h"
#include "../planet/Weather.h"
#include <functional>
#include <map>
#include <memory>
#include <numbers>

namespace genesis::world {

/// What globe.json and cloud-layer.jpg say of one planet.
struct CloudSky {
    double radius=6371000;                  // m
    double baseM=1000, topM=11000;          // the layer above the radius
    double windMS=10;                       // at the clouds; turns with every circulation cell; below 0 to the west
    int cells=3;                            // in a hemisphere; 0: a locked planet with one jet along the equator
    AirModel air;
    const std::uint8_t* layer=nullptr;      // RGBA: amount (edge of a cloud at a fifth), cirrus, height of the tops; first row north
    int layerWidth=0, layerHeight=0;        // left edge 180 W
};

struct CloudQuality {
    double scale=.5;            // of the picture's sides
    int steps=64, noise=128, world=4096;
    double sheet=0;             // from so many metres up the clouds are one lit sheet, 0: never. A march there costs a phone more than all the rest
    bool cirrus=true;           // the thin clouds over the others
    int square=1024;            // texels of a side of the two squares of weather around the eye
    int strips=32, parts=1;     // pictures over which a sheet of the whole planet and the two squares are drawn
    double haste=5400;          // how many times faster than in truth the weather runs when seen from orbit, at most
    // A phone's whole picture has a tenth of the points of one pair of squares: drawn in one go they stopped a descent, and at full haste they were wanted every half a second.
    static CloudQuality phone() { return {.25,16,64,2048,3e4,false,512,64,16,900}; }
};

class Clouds final : public Layer {
public:
    explicit Clouds(CloudQuality q={}) : quality_(q) {}
    const char* name() const override { return "clouds"; }

    bool init(gfx::Device& dev) override {
        const auto b=dev.info().backend;
        if ((b!=gfx::Backend::GLES3 && b!=gfx::Backend::GL33) || !dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="clouds: this backend cannot draw them yet"; return false; }
        const std::string sky=std::string(kBlock)+kSky;
        ok_=noise_.init(dev,quality_.noise) &&
            weather_.init(dev,"cloud weather",{sky+"#define uCloud tex0\n#define uFluff tex1\nuniform sampler2D tex0; uniform highp sampler3D tex1;\n"+kWeather,2,2,{gfx::PixelFormat::RGBA8}}) &&
            place_.init(dev,"clouds",{std::string(kPlaceGlsl)+kView+kLensGlsl+VolumePass::kAtGlsl+sky+CloudAir::glsl(5)+kGround+(quality_.cirrus ? "" : "#define BARE\n")+kPlace,8,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        // The air before a cloud is thin: on a phone two steps through it instead of four.
        std::string air=CloudAir::glsl(5); if (const auto at=air.find("#define AIR_FAR 4"); at!=std::string::npos) air.replace(at,17,"#define AIR_FAR 2");
        if (ok_ && quality_.sheet>0) ok_=flat_.init(dev,"clouds from afar",{std::string(kPlaceGlsl)+kView+kLensGlsl+VolumePass::kShared+std::string(kFlatNames)+(quality_.parts>1 ? "#define CALM\n" : "")+sky+kSheets+air+kGround+kFlat,8,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (!ok_) error_=noise_.error()+weather_.error()+place_.error()+flat_.error();
        return ok_;
    }

    /// A planet gets its clouds. The picture is copied to the video card before this returns.
    bool add(gfx::Device& dev, int body, const CloudSky& s) {
        if (!ok_ || !s.layer || s.layerWidth<8 || s.layerHeight<4 || !(s.topM>s.baseM)) return false;
        remove(dev,body);
        auto p=std::make_unique<Planet>(); p->sky=s; p->sky.layer=nullptr;
        gfx::TextureDesc d; d.width=s.layerWidth; d.height=s.layerHeight; d.repeat=true; d.mipmaps=true; d.data=s.layer; d.label="cloud layer";
        p->map=dev.createTexture(d);
        const std::string hooks="#define uFluff tex1\n#define uNear tex2\n#define uWorld tex3\n#define uDepth tex4\nuniform highp sampler3D tex0,tex1; uniform sampler2D tex2,tex3,tex4;\n#define uNoise tex0\n"+
            std::string(kBlock)+kSky+kSheets+CloudAir::glsl(5)+kGround+kHooks;
        if (!p->map.valid() || !p->air.init(dev) || !p->pass.init(dev,hooks,7)) { error_="clouds: "+dev.lastError()+" "+p->air.error()+p->pass.error(); p->shutdown(dev); return false; }
        p->air.set(s.air,s.radius);
        planets_[body]=std::move(p);
        return true;
    }
    void remove(gfx::Device& dev, int body) { const auto i=planets_.find(body); if (i!=planets_.end()) { i->second->shutdown(dev); planets_.erase(i); } }

    /// 0..1: how much of the resolution and of the steps is spent; the viewer lowers it when frames take too long.
    void effort(double e) { effort_=std::clamp(e,.3,1.0); }
    /// How many times faster than in truth the weather of a body moves in the last picture; 0: it has no clouds.
    double pace(int body) const { const auto i=planets_.find(body); return i==planets_.end() || !i->second->seen ? 0 : i->second->pace; }
    /// The sky over a place becomes what somebody wants to see: amount -1..2, height of the tops 0..1, how torn; sure 0: as it was. It changes within some seconds.
    void wish(int body, Vec dir, double amount, double top, double torn, bool sure) {
        const auto i=planets_.find(body); if (i==planets_.end()) return; Planet& p=*i->second; std::copy(p.want,p.want+4,p.wantFrom);
        if (sure) { p.wishAt=dir; if (p.want[2]<=0) { p.wantFrom[0]=amount; p.wantFrom[1]=top; p.wantFrom[3]=torn; } p.wantTo[0]=amount; p.wantTo[1]=top; p.wantTo[2]=1; p.wantTo[3]=torn; } else { std::copy(p.want,p.want+4,p.wantTo); p.wantTo[2]=0; }
        p.turned=0;
    }
    /// Fog and rain before the clouds, the same numbers as in the air of the body (CloudAir::weather).
    void weather(int body, float4 mist, float4 fall, float4 tint) { const auto i=planets_.find(body); if (i!=planets_.end()) i->second->air.weather(mist,fall,tint); }
    const CloudSky* sky(int body) const { const auto i=planets_.find(body); return i==planets_.end() ? nullptr : &i->second->sky; }
    /// For stills: the weather of all planets this many seconds on.
    void later(double seconds) { for (auto& [i,p]:planets_) { p->age+=seconds; p->painted=p->middle=false; } }
    /// Draws everything a view needs at once, for stills.
    void instant(bool on) { instant_=on; }
    /// Before the first picture is shown there is nothing to hold up: the noise begins without waiting for the map, and more of it goes in a frame.
    void hurry(bool on) { hurry_=on; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (hurry_) noise_.step(dev,36);
        Planet* p=find(f);
        if (!p) return;
        p->drawn=false;
        asked_=true;
        const bool ready=noise_.step(dev,instant_ ? 1<<30 : 6);
        turn(*p,f.dt);
        const Vec blown=blow(*p,f);
        const Lens lens=Lens::of(f);
        p->air.prepare(dev,f,lens);
        if (!ready) return;
        block(*p,f);
        weather(dev,*p,f);
        block(*p,f);
        p->afar=quality_.sheet>0 && f.altitude>quality_.sheet*(p->afar ? .9 : 1.1);
        if (p->afar) { p->lens=lens; p->eye=f.eye; p->seen=p->drawn=true; return; }
        VolumePass::Shot s;
        s.lens=lens; s.move=p->seen ? f.eye-p->eye : Vec{}; s.reset=!p->seen || planet::length(s.move)>std::max(f.altitude,50.0)*.6;
        if (p->seen) s.move=s.move-blown*(1/(1+f.altitude/1e6));     // the past is looked up where the wind has taken it from; from orbit it blows many ways at once
        const double k=quality_.scale*(.6+.4*effort_);
        s.width=std::max(2,int(std::ceil(f.width*k))); s.height=std::max(2,int(std::ceil(f.height*k))); s.steps=std::max(16,int(quality_.steps*effort_));
        for (int i=instant_ ? 14 : 1;i>0;--i) {
            p->drawn=p->pass.draw(dev,noise_,s,[&] {
                dev.setTexture(1,noise_.soft()); dev.setTexture(2,p->near.valid() ? p->near : p->world); dev.setTexture(3,p->world); dev.setTexture(4,f.groundDepth);
                p->air.bind(dev,5); dev.setUniforms(1,&p->block,sizeof(p->block)); });
            s.move={}; s.reset=false;
        }
        p->eye=f.eye; p->seen=true; p->lens=lens;
        if (veil && p->drawn && ++wait_>=12) {
            if (!thin_.valid()) { thin_=target(dev,kVeilWide,kVeilHigh,gfx::PixelFormat::RGBA8,false,"clouds over the marks"); veil_.init(dev,"clouds over the marks",{std::string("uniform sampler2D tex0,tex1,tex2;\n#define uNear tex1\n#define uWorld tex2\n")+kBlock+kSky+kSheets+planet::WeatherRules::kPourGlsl+kVeil,3,2,{gfx::PixelFormat::RGBA8}}); }
            if (veil_.valid() && openTargets(dev,{thin_},true,true)) { wait_=0; veil_.use(dev); dev.setTexture(0,p->pass.color()); dev.setTexture(1,p->near.valid() ? p->near : p->world); dev.setTexture(2,p->world); dev.setUniforms(1,&p->block,sizeof(p->block)); dev.draw(3); veil(); dev.endPass(); }
        }
    }
    /// How much of the light passes the clouds, coarsely over the picture: called now and then with it bound for reading, R 0..255,
    /// rows from below. For marks that a thick cloud should hide. G, B: the cloud over the eye, (amount+1)/3 and the height of its top, the same in every
    /// point; A: how hard it rains round the eye, a map of 120 km.
    static constexpr int kVeilWide=96, kVeilHigh=54;
    std::function<void()> veil;

    void blend(gfx::Device& dev, const Frame& f) override {
        Planet* p=find(f);
        if (!p || !p->drawn) return;
        (p->afar ? flat_ : place_).use(dev);
        dev.setTexture(0,p->afar ? (p->near.valid() ? p->near : p->world) : p->pass.color()); dev.setTexture(1,p->afar ? p->world : p->pass.far()); dev.setTexture(2,f.groundDepth); dev.setTexture(3,p->map); dev.setTexture(4,noise_.soft());
        p->air.bind(dev,5);
        struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{};
        std::copy(p->lens.wide,p->lens.wide+4,v.lens); std::copy(p->lens.clip,p->lens.clip+4,v.clip); v.x=pack(p->lens.x); v.y=pack(p->lens.y); v.z=pack(p->lens.z); v.more.x=2*p->lens.wide[1]/float(f.height);
        dev.setUniforms(0,&v,sizeof(v)); dev.setUniforms(1,&p->block,sizeof(p->block)); dev.draw(3);
    }

    /// The shadow of the clouds for whoever lights the ground, the sea or the trees of this planet:
    ///   float cloudShade(vec3 p, vec3 sun, float foot)    p: metres from the centre, sun: both in the body's axes; 1: no cloud
    /// Two sheets from slot `tex`, the constants in block `slot`. bindShade() sets them; false: no clouds, use kNoShade.
    static std::string shadeGlsl(int slot, int tex) {
        std::string b=kBlock; b.replace(b.find("U1"),2,"U"+std::to_string(slot));
        const auto a="tex"+std::to_string(tex), w="tex"+std::to_string(tex+1);
        return "uniform sampler2D "+a+","+w+";\n#define uNear "+a+"\n#define uWorld "+w+"\n"+b+kSky+kSheets+kShade;
    }
    static constexpr const char* kNoShade="float cloudShade(vec3 p,vec3 s,float foot){ return 1.; }\n";
    bool bindShade(gfx::Device& dev, int body, int slot, int tex) const {
        const auto i=planets_.find(body);
        if (i==planets_.end() || !i->second->world.valid()) return false;
        const Planet& p=*i->second;
        dev.setTexture(tex,p.near.valid() ? p.near : p.world); dev.setTexture(tex+1,p.world); dev.setUniforms(slot,&p.block,sizeof(p.block));
        return true;
    }

    /// The sheets of the weather for whoever has to know what hangs over a place: weatherFrom(), weatherAt(), cloudDepth(). As shadeGlsl(), two textures from `tex`, the block in `slot`.
    static std::string weatherGlsl(int slot, int tex) {
        std::string b=kBlock; b.replace(b.find("U1"),2,"U"+std::to_string(slot)); const auto a="tex"+std::to_string(tex), w="tex"+std::to_string(tex+1);
        return "uniform sampler2D "+a+","+w+";\n#define uNear "+a+"\n#define uWorld "+w+"\n"+b+kSky+kSheets;
    }
    bool bindWeather(gfx::Device& dev, int body, int slot, int tex) const {
        const auto i=planets_.find(body); if (i==planets_.end() || !i->second->world.valid()) return false; const Planet& p=*i->second;
        dev.setTexture(tex,p.near.valid() ? p.near : p.world); dev.setTexture(tex+1,p.world); dev.setUniforms(slot,&p.block,sizeof(p.block)); return true;
    }

    /// Only a planet with clouds in the picture waits for the noise.
    double ready() const override { return std::exchange(asked_,false) ? noise_.share() : 1; }
    const std::string& error() const { return error_; }
    /// The sheets of a body left behind, up to 75 MB; they are drawn anew on the way back.
    void rest(gfx::Device& dev, int body) override {
        const auto i=planets_.find(body); if (i==planets_.end()) return; Planet& p=*i->second;
        drop(dev,p.world); drop(dev,p.spare); drop(dev,p.near); drop(dev,p.next); p.painted=p.middle=false; p.row=p.part=-1;
    }
    void shutdown(gfx::Device& dev) override {
        for (auto& [i,p]:planets_) p->shutdown(dev);
        planets_.clear(); noise_.shutdown(dev); veil_.shutdown(dev); drop(dev,thin_); weather_.shutdown(dev); place_.shutdown(dev); flat_.shutdown(dev); ok_=false;
    }

private:
    static constexpr const char* kVeil=R"(
in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 e=normalize(cEye.xyz), x=normalize(cross(abs(e.y)>.9?vec3(1.,0.,0.):vec3(0.,1.,0.),e)), y=cross(e,x); weatherFrom(e); vec2 w=weatherAt(e,300.), g=(vUv-.5)*1.2e5/cGale.w; o=vec4(texture(tex0,vUv).a,(w.x+1.)/3.,w.y,pourOf(weatherAt(normalize(e+x*g.x+y*g.y),1500.))); }
)";
    Program veil_; gfx::TextureHandle thin_; int wait_=0;
    // As kBlock.
    static constexpr int kStorms=10;
    struct Block { float4 eye, deck, gale, blow, sheet[3], wide, at[6], gone, more, storm[2*kStorms], wish, want; };
    struct Planet {
        CloudSky sky; CloudAir air; VolumePass pass; Block block{}; Lens lens;
        gfx::TextureHandle map, world, spare, near, next;
        Vec eye, way, rise, mid, midX, midY;            // way, rise: how far the wind has carried the shapes
        double pace=1, age=4e5, worldAge=0, midAge=0, two[4]={0,0,1,0}, nextAge=0, nextTwo[4]={0,0,1,0}, wide[2]={150e3,1200e3};
        int row=-1;                                     // of the next sheet of the whole planet, below 0: none is being drawn
        struct Square { Vec mid, midX, midY; double age=0, wide[2]={0,0}; Block block{}; } coming; int part=-1;       // the squares being drawn into `next`, below 0: none
        Vec wishAt{0,1,0}; double want[4]={0,0,0,0}, wantFrom[4]={0,0,0,0}, wantTo[4]={0,0,0,0}, turned=1; int turns=0; bool stale=false, late=false;      // turned: 0..1, the way from one sky to the other
        bool afar=false, seen=false, drawn=false, painted=false, middle=false, high=false;
        void shutdown(gfx::Device& dev) { drop(dev,map); drop(dev,world); drop(dev,spare); drop(dev,near); drop(dev,next); air.shutdown(dev); pass.shutdown(dev); }
    };

    Planet* find(const Frame& f) { const auto i=planets_.find(f.body); return !ok_ || i==planets_.end() || f.pixels<2 ? nullptr : i->second.get(); }

    // Wind of the circulation cells, metres a second to the east times the shortening of the parallels; as galeAt() of kSky.
    static double windAt(const CloudSky& s, Vec n) {
        const double c=std::hypot(n.x,n.z);
        if (s.cells<=0) return s.windMS*c*c*c;
        const double v=-std::sin(std::asin(std::clamp(std::fabs(n.y),0.0,1.0))*2*s.cells);
        return s.windMS*v*(v>0 ? 1.2 : .6)*c;
    }
    // Seen from afar a planet's weather hardly moves, so time runs faster there: near the ground at its own pace, half a
    // kilometre up adds one, from orbit an hour and a half goes by in a second. Where the wind is strong or the planet small, less is enough.
    static double paceAt(const CloudSky& s, double altitude, double haste) {
        const double most=std::clamp(65000/std::max(std::fabs(s.windMS),1.0)*s.radius/6.4e6,60.0,haste);
        return std::clamp(1+altitude/500,1.0,most);
    }
    static double hash(int i, long long g, int k) { std::uint64_t h=std::uint64_t(g)*0x9E3779B97F4A7C15ull+std::uint64_t(i)*0xD1B54A32D192ED03ull+std::uint64_t(k)*0x94D049BB133111EBull; h^=h>>31; h*=0xBF58476D1CE4E5B9ull; h^=h>>29; h*=0x94D049BB133111EBull; h^=h>>32; return double(h>>11)/9007199254740992.0; }
    // Storms come and go, each at its own time, and drift with the belt they were born in. A planet that turns slowly has few.
    // Two numbers each: the middle and the radius (of the planet's); how grown, turning in rad/s, angle so far, sense.
    static void storms(const Planet& p, Block& b) {
        const CloudSky& s=p.sky; const int many=s.cells>=3 ? kStorms : s.cells==2 ? 7 : 3;
        for (int i=0;i<kStorms;++i) {
            b.storm[2*i]={0,1,0,.1f}; b.storm[2*i+1]={0,0,0,1};
            if (i>=many) continue;
            const double life=1.1e6*(1+.5*hash(i,0,9)), t=p.age/life+double(i)/many, g=std::floor(t), x=t-g; const long long n=(long long)(g);
            const double sense=(i+n)&1 ? 1 : -1, sea=hash(i,n,1), high=(sea<.35 ? 12+14*hash(i,n,2) : 34+26*hash(i,n,2))+6*x;
            const double lat=sense*high*planet::kPi/180, size=(sea<.35 ? 380e3+220e3*hash(i,n,3) : 650e3+500e3*hash(i,n,3))/6.371e6, own=size*s.radius;
            const Vec flat{std::cos(lat),std::sin(lat),0}; const double belt=windAt(s,flat)/std::cos(lat)/s.radius;
            const double lon=hash(i,n,4)*2*planet::kPi+belt*x*life, grown=std::sin(planet::kPi*x), turn=sense*std::clamp(std::fabs(s.windMS),6.0,40.0)/(.4*own);
            b.storm[2*i]={float(std::cos(lat)*std::cos(lon)),float(std::sin(lat)),float(-std::cos(lat)*std::sin(lon)),float(size)};
            const double full=std::clamp(grown/.35,0.0,1.0);
            b.storm[2*i+1]={float(grown*grown*(3-2*grown)),float(turn*full*full*(3-2*full)),float(std::remainder(turn*x*life,2*planet::kPi)),float(sense)};
        }
    }
    // Before a jet has drawn the shapes out into threads one generation gives way to the next. Returns the way of the air at
    // the eye in this frame, metres.
    Vec blow(Planet& p, const Frame& f) const {
        p.pace=paceAt(p.sky,f.altitude,quality_.haste);
        const double dt=f.dt*p.pace, life=2.6e6/std::max(std::fabs(p.sky.windMS),1.0);
        p.age+=dt; storms(p,p.block);
        const Vec e=planet::normalize(f.eye); const double c=std::max(std::hypot(e.x,e.z),1e-6), u=windAt(p.sky,e)*dt;
        Vec by=Vec{e.z/c*u,0,-e.x/c*u};
        for (int i=0;i<kStorms;++i) {
            const float4 at=p.block.storm[2*i], how=p.block.storm[2*i+1]; const Vec m{at.x,at.y,at.z}; const double r=planet::length(e-m)/at.w;
            if (how.y!=0 && r<1.9) { const double k=std::clamp((1.9-r)/1.4,0.0,1.0); by=by+planet::cross(m,e)*(how.y*k*k*(3-2*k)*p.sky.radius*dt); }
        }
        p.way=p.way+by; p.rise=p.rise+e*(std::clamp(std::fabs(p.sky.windMS)*.5,2.0,12.0)*dt);
        for (int k=0;k<2;++k) { double x=p.age/life+(k ? 0 : .5); x-=std::floor(x); p.two[k]=(x-.5)*life; p.two[2+k]=1-std::fabs(2*x-1); }
        return by;
    }
    // A chosen sky comes in a few steps, each of them drawn into the sheets anew: many on a computer, two on a phone.
    void turn(Planet& p, double dt) const {
        if (p.turned>=1) return; const int steps=quality_.parts>1 ? 2 : 8; if (instant_) p.turned=1; else p.turned=std::min(1.,p.turned+dt/2.6);
        const int at=p.turned>=1 ? steps : int(p.turned*steps); if (at==p.turns && p.turned<1) return;
        p.turns=p.turned>=1 ? 0 : at; const double k=double(at)/steps; for (int i=0;i<4;++i) p.want[i]=std::lerp(p.wantFrom[i],p.wantTo[i],k);
        p.stale=true; p.late=p.late || p.turned>=1; if (instant_) p.painted=p.middle=false;
    }
    static void block(Planet& p, const Frame& f) {
        Block& b=p.block; const CloudSky& s=p.sky;
        const double thick=std::clamp((s.topM-s.baseM)/12000,.35,2.0);
        b.eye=pack(f.eye,planet::length(f.eye)-s.radius); b.deck={float(s.baseM),float(s.topM),1,float(thick)};
        b.gale={float(s.windMS),float(s.cells),float(p.age-p.worldAge),float(s.radius)};
        b.blow={float(p.two[0]),float(p.two[1]),float(p.two[2]),float(p.two[3])};
        const double slip=p.middle ? p.age-p.midAge : 0;
        b.sheet[0]=pack(p.mid,p.middle ? 1 : 0); b.sheet[1]=pack(p.midX,slip); b.sheet[2]=pack(p.midY,0);
        b.wide={float(p.wide[0]),float(p.wide[1]),0,0};
        const double w[6]={11000,2300,410,17300,130000,3100};
        for (int j=0;j<6;++j) {
            const double period=j==3 || j==5 ? 25 : 1;          // a turned lattice repeats after 25 boxes
            const auto turn=[&](double v) { v/=w[j]*thick; return v-period*std::floor(v/period); };
            const Vec q=f.eye-p.way-p.rise*(j==0 ? .35 : j==3 ? -.35 : 1.0);     // the two coarse ones pass through each other: heads swell and sink
            b.at[j]=pack({turn(q.x),turn(q.y),turn(q.z)});
        }
        const Vec sun=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z);
        // Fair and foul weather by turns: two patterns that go round the planet whole, eastward in the middle latitudes.
        const double round=p.age*s.windMS/s.radius; const auto lap=[](double a) { return std::remainder(a,2*planet::kPi); };
        b.gone=pack({s.cells>0 ? lap(round) : 0,s.cells>0 ? lap(-.6*round) : lap(round*.7),p.age/6e6-std::floor(p.age/6e6)},f.altitude>3e4 ? 1 : 0); b.more=pack(sun,std::clamp((s.air.rayleighPermille-2e4)/3e4,0.0,1.0));
        b.wish=pack(p.wishAt,std::min(1.9e5/s.radius,.5)); b.want={float(p.want[0]),float(p.want[1]),float(p.want[2]),float(p.want[3])};
    }
    void paint(gfx::Device& dev, const Planet& p, Block b, float side) {
        b.wide.z=side; b.wide.w=4.f/float(quality_.square);
        weather_.use(dev); dev.setTexture(0,p.map); dev.setTexture(1,noise_.soft()); dev.setUniforms(1,&b,sizeof(b)); dev.draw(3);
    }
    // The whole planet, as fine as a pixel of the full disc: seen from space, and to the horizon from below. The wind slides
    // it; a fresh one is drawn meanwhile in strips. Around the eye two squares, drawn once for a stretch of the way.
    void weather(gfx::Device& dev, Planet& p, const Frame& f) {
        const int W=quality_.world, H=W/2; const double R=p.sky.radius; const float whole=float(-2*std::numbers::pi*R/W);
        const auto sheet=[&] { return target(dev,W,H,gfx::PixelFormat::RGBA8,true,"cloud weather of a planet"); };
        if (!p.painted) {
            if (!p.world.valid()) p.world=sheet();
            if (!openTargets(dev,{p.world},false,true)) return;
            paint(dev,p,p.block,whole); dev.endPass(); p.painted=true; p.worldAge=p.age;
        } else if (p.row<0 && (p.late || (p.age-p.worldAge)*std::fabs(p.sky.windMS)>(quality_.parts>1 ? 1.2e5 : 2e4))) {      // a phone lets the wind carry the old sheet longer: a strip costs it as much as the clouds of the whole picture
            p.late=false;
            if (!p.spare.valid()) p.spare=sheet();
            p.row=0; p.nextAge=p.age; std::copy(p.two,p.two+4,p.nextTwo);
        }
        if (p.row>=0) {
            const int h=instant_ ? H : hurry_ ? H/8 : H/quality_.strips;
            if (openTargets(dev,{p.spare},false,true)) {
                Block b=p.block; b.gale.z=0; b.blow={float(p.nextTwo[0]),float(p.nextTwo[1]),float(p.nextTwo[2]),float(p.nextTwo[3])};
                dev.setScissor({0,p.row,W,h}); paint(dev,p,b,whole); dev.setScissor({0,0,0,0}); dev.endPass();
                if ((p.row+=h)>=H) { std::swap(p.world,p.spare); p.worldAge=p.nextAge; p.row=-1; }
            }
        }
        if (f.altitude>R*1.2) { p.middle=false; p.part=-1; return; }
        const int S=quality_.square; const auto squares=[&] { return target(dev,S*2,S,gfx::PixelFormat::RGBA8,false,"cloud weather around the eye"); };
        const auto lay=[&](gfx::TextureHandle to, const Planet::Square& q, int row, int rows) {
            if (!openTargets(dev,{to},false,true)) return false;
            for (int i=0;i<2;++i) { dev.setViewport({i*S,0,S,S}); if (rows<S) dev.setScissor({i*S,row,S,rows}); paint(dev,p,q.block,float(q.wide[i])); }
            if (rows<S) dev.setScissor({0,0,0,0});
            dev.endPass(); return true;
        };
        const auto take=[&](const Planet::Square& q) { p.mid=q.mid; p.midX=q.midX; p.midY=q.midY; p.midAge=q.age; std::copy(q.wide,q.wide+2,p.wide); p.middle=true; };
        if (p.part>=0) {
            const int rows=std::max(1,S/quality_.parts);
            if (lay(p.next,p.coming,p.part,rows) && (p.part+=rows)>=S) { std::swap(p.near,p.next); take(p.coming); p.part=-1; }
            return;
        }
        const Vec e=planet::normalize(f.eye);
        p.high=f.altitude>(p.high ? 1.2e6 : 1.5e6);
        Planet::Square q; q.wide[0]=std::min(p.high ? 1200e3 : 150e3,R*.45); q.wide[1]=std::min(p.high ? 2800e3 : 1200e3,R*.45);
        if (!p.stale && p.middle && q.wide[0]==p.wide[0] && q.wide[1]==p.wide[1] && planet::length(e-p.mid)*R<q.wide[0]*.2 && std::fabs((p.age-p.midAge)*p.sky.windMS)<(2e3+f.altitude*.01)*(quality_.parts>1 ? 4 : 1)) return;
        q.mid=e; q.midX=planet::normalize(planet::cross(std::fabs(e.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},e)); q.midY=planet::cross(e,q.midX); q.age=p.age; p.stale=false;
        Planet::Square was; was.mid=p.mid; was.midX=p.midX; was.midY=p.midY; was.age=p.midAge; std::copy(p.wide,p.wide+2,was.wide); const bool had=p.middle;
        take(q); block(p,f); q.block=p.block;
        // In parts only what may wait: the old squares, or the sheet of the whole planet, stand in until the last part is there.
        if (quality_.parts<2 || instant_ || hurry_) { if (!p.near.valid()) p.near=squares(); if (!lay(p.near,q,0,S)) p.middle=false; return; }
        take(was); p.middle=had; block(p,f); if (!p.near.valid()) p.near=squares(); if (!p.next.valid()) p.next=squares();
        p.coming=q; p.part=0;
    }

    CloudQuality quality_;
    double effort_=1;
    bool ok_=false, instant_=false, hurry_=false;
    mutable bool asked_=false;
    std::string error_;
    Noise noise_;
    Program weather_, place_, flat_;
    std::map<int,std::unique_ptr<Planet>> planets_;

    static constexpr const char* kView=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
in vec2 vUv;
)";
    static constexpr const char* kBlock=R"(
layout(std140) uniform U1 {
  vec4 cEye;       // the eye from the centre, height above the radius
  vec4 cDeck;      // bottom, top, optical depth against Earth's, thickness against 12 km
  vec4 cGale;      // wind at the clouds, circulation cells in a hemisphere (0: locked), seconds since the whole planet was drawn, radius
  vec4 cBlow;      // for how long the wind has carried two generations of clouds and how much of each is seen
  vec4 cSheet[3];  // middle and axes of the squares around the eye; are they drawn, seconds since
  vec4 cWide;      // half widths of the squares; while drawing: half width of this one or minus the pixel of the planet's, detail
  vec4 cAt[6];     // the eye in the boxes of noise
  vec4 cGone;      // how far fair and foul weather has gone round in the middle latitudes and near the equator, its change; is the ground told by the sphere
  vec4 cMore;      // towards the star; is the air itself so thick that nothing shows through it
  vec4 cStorm[20]; // by twos: middle of a storm and its radius; how grown, how fast it turns, its angle, its sense
  vec4 cWish;      // middle of a place whose weather somebody has chosen, its radius
  vec4 cWant;      // the cloud wanted there: amount, height of the tops, how much of that, how torn
};
)";
    // What the weather is made of and how much light a column takes.
    static constexpr const char* kSky=R"(
vec2 mapUv(vec3 n){ return vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265); }
float galeAt(float y){ if(cGale.y<=0.) return cGale.x*(1.-y*y); float v=-sin(asin(clamp(y,-1.,1.))*2.*sign(y)*cGale.y); return cGale.x*v*(v>0.?1.2:.6); }
// Where the air that is at n now was s seconds ago: along the belt of its latitude, and round the storms.
vec3 spun(vec3 n,vec3 c,float a){ float q=cos(a); return n*q+cross(c,n)*sin(a)+c*dot(c,n)*(1.-q); }
vec3 belt(vec3 n,float s){ float a=galeAt(n.y)*s/cGale.w, q=cos(a), p=sin(a); return vec3(n.x*q-n.z*p,n.y,n.z*q+n.x*p); }
vec3 drift(vec3 n,float s){ for(int k=0;k<20;k+=2){ vec4 c=cStorm[k], e=cStorm[k+1]; vec3 v=n-c.xyz; float r=dot(v,v)/(c.w*c.w); if(e.x>0.&&r<3.61) n=spun(n,c.xyz,-e.y*s*(1.-smoothstep(.5,1.9,sqrt(r)))); } return belt(n,s); }
// A storm turns as one piece and gives way at its rim to the air around: turning its rings at speeds of their own would wind
// them into the grooves of a record in a day. The place n in the storm above it, and how much of the storm there is (w).
vec4 stormy(vec3 n){ vec4 o=vec4(n,0.); float best=0., next=0.; for(int k=0;k<20;k+=2){ vec4 c=cStorm[k], e=cStorm[k+1]; vec3 v=n-c.xyz; float r=dot(v,v)/(c.w*c.w); if(e.x<=0.||r>2.9) continue; r=sqrt(r);
    float w=min(e.x*2.,1.)*(1.-smoothstep(.7,1.7,r)), f=1.-r/1.9; if(w>best){ next=best; best=w; o.xyz=spun(n,c.xyz,-e.z-e.w*1.7*f*f); } else next=max(next,w); }
  o.w=best-next; return o; }
// Amount -1..2 and height 0..1 in four bytes. High and low byte are both linear in the number, so filtering keeps it exact.
vec4 weatherPut(vec2 w){ vec2 v=clamp(vec2((w.x+1.)/3.,w.y),0.,.99999)*255., h=floor(v); return vec4(h.x/255.,v.x-h.x,h.y/255.,v.y-h.y); }
vec2 weatherGet(vec4 c){ return vec2((c.x+c.y/255.)*3.-1.,c.z+c.w/255.); }
// Height of the top as a share of the layer and optical depth of the whole column: thin sheets let the ground through, towers do not.
float cloudTop(vec2 w){ return w.x<=0.?0.:max(w.y,.05)*(1.-exp(-1.7*pow(w.x,.75))); }
float cloudDepth(vec2 w){ float x=clamp(w.x*1.1,0.,1.); return cDeck.z*(x*1.2+x*x*mix(15.,70.,w.y)); }
)";
    static constexpr const char* kSheets=R"(
vec3 gFar=vec3(0.), gNear=vec3(0.);     // how far the air around has come since the sheets were drawn, once for a ray
#ifdef CALM
#define drift belt     // the storms turn only when the sheets are drawn anew, a third of a pixel from orbit
#endif
void weatherFrom(vec3 n){ gFar=drift(n,cGale.z)-n; gNear=cSheet[0].w>0.?drift(n,cSheet[1].w)-n:vec3(0.); }
vec2 weatherFar(vec3 n){ return weatherGet(textureLod(uWorld,mapUv(normalize(n+gFar)),0.)); }
vec2 weatherAt(vec3 at,float foot){ vec3 n=normalize(at+gNear); float k=dot(n,cSheet[0].xyz); if(cSheet[0].w>0.&&k>.8){ vec2 g=vec2(dot(n,cSheet[1].xyz),dot(n,cSheet[2].xyz))/k*cGale.w; float m=max(abs(g.x),abs(g.y));
    float e=max(m/cWide.x,foot/(cWide.x*.012)), f=max(m/cWide.y,foot/(cWide.y*.012)); if(f<.97){ vec2 u=g/cWide.y*.5+.5, b=weatherGet(textureLod(uNear,vec2(.5+u.x*.5,u.y),0.)); if(e<.97){ u=g/cWide.x*.5+.5; b=mix(weatherGet(textureLod(uNear,vec2(u.x*.5,u.y),0.)),b,smoothstep(.8,.96,e)); } return f>.8?mix(b,weatherFar(at),smoothstep(.8,.96,f)):b; } }
  return weatherFar(at); }
)";
    // Metres to the ground along a ray, from what the depth says (1-depth, 0: nothing). From afar one step of a 24-bit depth is
    // kilometres, more than the clouds stand above the ground: there the sphere is truer.
    static constexpr const char* kGround=R"(
float groundEnd(float back,vec3 d){ float g=cGone.w>0.?hit(cEye.xyz,d,cGale.w).x:-1.; bool on=g>0.&&g<1e29; if(back<=0.) return on?g:1e30;
  float a=lensAlong(d), t=lensFar(back,a); if(!on) return t; float s=uClip.x/(back+uClip.y)/a, err=t*s*s*a*6e-8*(1.+uClip.y)/uClip.x/min(s,uClip.z); return err>40.&&abs(t-g)<err*4.+t*.01+2e4?g:t; }
)";
    static constexpr const char* kShade=R"(
float cloudShade(vec3 p,vec3 s,float foot){ float r=cGale.w+mix(cDeck.x,cDeck.y,.1), b=dot(p,s), c=(length(p)-r)*(length(p)+r), q=b*b-c; if(q<0.) return 1.; float e=-b+sqrt(q); if(e<=0.) return 1.;
  vec3 n=normalize(p+s*e); weatherFrom(n); float od=cloudDepth(weatherAt(n,max(foot,120.)))*.8; return .68*exp(-od*.45)+.32/(1.+.055*od); }
)";
    // How much cloud stands over a place and how high it may grow: the smooth cover of the map and eight octaves of torn
    // detail, each turned so that no pattern repeats, none finer than foot shows. Above 0 there is a cloud.
    static constexpr const char* kWeather=R"(
in vec2 vUv; layout(location=0) out vec4 o;
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec2 smoothCover(vec3 n,int l){ float m=float(l); vec2 z=vec2(textureSize(uCloud,l)), u=mapUv(n)*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w), hx=vec2(x.y/gx.x-.5,x.w/gx.y+1.5), hy=vec2(y.y/gy.x-.5,y.w/gy.y+1.5);
  vec4 c=vec4(b+vec2(hx.x,hy.x),b+vec2(hx.y,hy.y)); vec4 t=vec4((c.xy)/z,(c.zw)/z); return (textureLod(uCloud,t.xy,m).rb*gx.x+textureLod(uCloud,t.zy,m).rb*gx.y)*gy.x+(textureLod(uCloud,t.xw,m).rb*gx.x+textureLod(uCloud,t.zw,m).rb*gx.y)*gy.y; }
void torn(vec3 q,vec3 up1,float old,float foot,float much,inout float e,inout float up,inout float lost){ float s=1.7e6, a=.5; const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); lost=0.;
  for(int k=0;k<8;k++){ float w=smoothstep(1.2,4.,s*.125/foot); lost+=a*(1.-w); if(w<=0.){ a*=.66; continue; } vec2 v=textureLod(uFluff,q/s+up1*old*pow(s/1.7e6,-.67),0.).rg-.5; e+=much*a*w*(k<3?.3:1.)*mix(v.g*1.5,v.r*.75+v.g*1.1,smoothstep(1.,4.,float(k))); up+=much*w*v.g*(k<3?.35:.7); q=M*(q+vec3(v.g,-v.r,v.g*.6)*s*(k<1?.055:.022)); up1=M*up1; s*=.46; a*=.66; } }
float passing(vec3 n,float a,float other){ float q=cos(a), p=sin(a); return textureLod(uFluff,vec3(n.x*q-n.z*p,n.y,n.z*q+n.x*p)*.62+vec3(other,cGone.z,0.),0.).g; }
// The climate, coarse as a sea or a half of a continent, stays where it is; what stands out of it goes with the wind, and the
// noise is read ever higher over the ground, so that clouds grow and melt on their way.
vec2 weather(vec3 n,float foot){ float e=0., lost=0., up=0.; vec4 turn=stormy(n), m=vec4(cBlow.zw*(1.-turn.w),cBlow.zw*turn.w); m/=length(m); int l=int(max(log2(float(textureSize(uCloud,0).x)/12.),0.)); vec2 c=smoothCover(n,l);
  for(int j=0;j<4;j++) if(m[j]>.01){ int k=j&1; vec3 v=belt(j<2?n:turn.xyz,cBlow[k]), q=v*cGale.w; c+=m[j]*(smoothCover(v,0)-smoothCover(v,l)); float old=cBlow[k]*1.1e-6; if(k<1) torn(q,v,old,foot,m[j],e,up,lost); else torn(q.yzx+3.1e5,v.yzx,old,foot,m[j],e,up,lost); }
  float wet=smoothstep(.04,.22,c.x), foul=mix(passing(n,cGone.y,.3),passing(n,cGone.x,0.),smoothstep(.36,.60,abs(n.y)));
  c+=wet*(foul-.5)*vec2(.62,.3);
  for(int k=0;k<20;k+=2){ vec4 s=cStorm[k], g=cStorm[k+1]; vec3 d=n-s.xyz; float r=length(d)/s.w; if(g.x<=0.||r>1.9) continue;
    vec3 x=normalize(vec3(s.z,0.,-s.x)), y=cross(s.xyz,x); float h=atan(dot(d,y),dot(d,x))-g.z+g.w*2.3*log(r+.06)+e*.9, arm=.5+.32*cos(h)+.18*cos(2.*h+.8), rim=1.-smoothstep(.75,1.9,r), core=1.-smoothstep(.10,.34,r);
    c+=wet*g.x*rim*(vec2(.52,.45)*max(smoothstep(.42,.9,arm),core)-vec2(.20,.05)*(1.-core)*(1.-arm)); c.x-=wet*g.x*.8*(1.-smoothstep(.012,.05,r))*step(s.w,.1); }   // arms, the dry air between them, and an eye in the small strong ones
  float x=(c.x-.27)*1.25+e*1.25, w=.05+lost*.5; c.y=clamp(c.y*(1.+clamp(.85*up,-.5,.5)),0.,1.);
  if(cWant.z>0.){ float k=cWant.z*(1.-smoothstep(.55,1.,length(n-cWish.xyz)/cWish.w)); x=mix(x,cWant.x+e*cWant.w,k); c.y=mix(c.y,clamp(cWant.y*(1.+clamp(.6*up,-.3,.3)),0.,1.),k); }
  return vec2(x>w?x:x<-w?x+w:(x+w)*(x+w)/(4.*w),c.y); }   // what is too fine to see still softens the edge
void main(){ vec3 n; float f;
  if(cWide.z>0.){ vec2 g=(vUv*2.-1.)*cWide.z/cGale.w; n=normalize(cSheet[0].xyz+cSheet[1].xyz*g.x+cSheet[2].xyz*g.y); f=cWide.z*cWide.w; } else { float a=(vUv.x-.5)*6.2831853, b=(.5-vUv.y)*3.14159265; n=vec3(cos(b)*cos(a),sin(b),-cos(b)*sin(a)); f=-cWide.z; }
  o=weatherPut(weather(n,f)); }
)";
    // What the march asks of a planet with one layer: places from the eye in metres, heights from differences.
    static constexpr const char* kHooks=R"(
float gGap=0., gTall=1e9, gStep=0., gWisp=1., gIn=0.;   // how far below the last looked-at place the clouds end: empty air is crossed in a few strides, each half of what is left, for the next cloud may be taller; gTall: height of the cloud there
float high(vec3 p){ float a=length(cEye.xyz); return cEye.w+(2.*dot(cEye.xyz,p)+dot(p,p))/(length(cEye.xyz+p)+a); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(uDepth,0)), q=uv*n-.5, b=floor(q); q-=b; ivec2 i=ivec2(b), e=ivec2(n)-1; float A=1.-texelFetch(uDepth,clamp(i,ivec2(0),e),0).r, B=1.-texelFetch(uDepth,clamp(i+ivec2(1,0),ivec2(0),e),0).r, C=1.-texelFetch(uDepth,clamp(i+ivec2(0,1),ivec2(0),e),0).r, D=1.-texelFetch(uDepth,clamp(i+1,ivec2(0),e),0).r;
  float z=max(max(A,B),max(C,D)); z=min(min(A,B),min(C,D))<z*.8?z:mix(mix(A,B,q.x),mix(C,D,q.x),q.y); return groundEnd(z,d); }
bool volumeSpan(vec3 d,float end,out vec2 s){ vec2 a=hit(cEye.xyz,d,cGale.w+cDeck.y), b=hit(cEye.xyz,d,cGale.w+cDeck.x); s=vec2(0.); if(a.y<=0.) return false; s=vec2(max(a.x,0.),a.y); float m=-dot(cEye.xyz,d), low=length(cEye.xyz+d*m)-cGale.w-cDeck.x;
  if(low<=0.){ if(cEye.w>cDeck.x){ if(b.x>0.&&b.x<1e29) s.y=b.x; } else s.x=b.y; }
  else if(m>0.&&cEye.w>cDeck.x) s.y=mix(m,s.y,min(low/2000.,1.));   // past the edge of the bottom the way grows little by little: at once it would lengthen every step and draw a line over the clouds
  s.y=min(min(s.y,s.x+5e5),end); if(s.y<=s.x) return false;
  vec3 e=normalize(cEye.xyz); weatherFrom(e); vec2 w=weatherAt(e,300.); gIn=1.-smoothstep(200.,900.,cEye.w-cDeck.x-cloudTop(w+vec2(.3,.05))*(cDeck.y-cDeck.x));   // is the eye among the clouds
  weatherFrom(normalize(cEye.xyz+d*s.x)); return true; }
float volumeStep(vec3 p,float t,float foot,float last){ float h=cDeck.y-cDeck.x, f=clamp(t*.018,h*.003,h*.03); float g=max(gTall*mix(.045,.16,clamp(gTall*.2/foot,0.,1.)),h*.003), j=mix(.6,.85,clamp(foot/300.,0.,1.))+mix(.8,.3,clamp(foot/300.,0.,1.))*fract(volumeGrain()*4.+uJit*7.+(gStep+=.618034)); return last>1e-8?min(min(max(f,foot),g),1./last)*j:max(min(max(f*2.6,min(h*.05,t*.10+h*.006)),g*1.5)*j,gGap); }   // uneven steps: even ones draw contour lines
float body(vec3 p,float foot,bool fine){ float H=cDeck.y-cDeck.x, a=high(p)-cDeck.x, s=cDeck.w; if(a<=0.||a>=H) return 0.; vec2 w=weatherAt(normalize(cEye.xyz+p),foot); float big=1.-smoothstep(700.*s,2600.*s,foot), low=1.-smoothstep(.12,.45,w.y), peak=w.x+.36*big+.42*mix(.16,.62,low)*(1.-smoothstep(110.*s,500.*s,foot)), most=max(cloudTop(vec2(peak,w.y))*H,peak>0.?170.*s:0.); if(fine){ gTall=max(most,.02*H); gGap=max(a-most,0.); gGap*=mix(.99,.5,smoothstep(80.,500.,gGap)); } if(a>=most) return 0.;
  // The sheet says how high the cloud grows here; cells of falling size bite into its sides and its top. Two turned
  // lattices of the coarse noise together never repeat; a shallow cloud is made of smaller cells than a tower.
  const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); vec2 e=vec2(0.); vec3 u=vec3(0.);
  if(big>0.){ vec4 m=textureLod(uNoise,M*(p/(17300.*s)+cAt[3].xyz),log2(max(foot/(135.*s),1.))), n=textureLod(uNoise,p/(11000.*s)+cAt[0].xyz+(m.agr-.5)*.16,log2(max(foot/(86.*s),1.)));   // one bends the other: cells have straight edges, clouds do not
     u=vec3(n.a,n.r,n.g); float calm=textureLod(uFluff,p/(130000.*s)+cAt[4].xyz,0.).g; e.x=min(((n.r-.46)*mix(.55,.34,low)+(m.r-.46)*mix(.30,.40,low)+(m.a-.5)*mix(.60,.30,low))*mix(.25,1.25,smoothstep(.3,.7,calm)),.36)*big; }
  if(foot<500.*s){ float pick=smoothstep(.45,.55,u.x), m=0.;   // two lattices in turn: neither is seen long enough to repeat
    if(pick<1.) m+=(1.-pick)*textureLod(uNoise,(p+u*500.*s)/(2300.*s)+cAt[1].xyz,log2(max(foot/(18.*s),1.))).g; if(pick>0.) m+=pick*textureLod(uNoise,M*((p-u.zxy*700.*s)/(3100.*s)+cAt[5].xyz),log2(max(foot/(24.*s),1.))).g;
    float k=1.-smoothstep(110.*s,500.*s,foot); e.x+=(m-.5)*k*mix(.16,.62,low); e.y=(1.-m)*k; }
  float v=w.x+e.x, T=max(cloudTop(vec2(v,w.y))*H,170.*s), q=T-a; if(v<=0.||q<=0.) return 0.;   // the thinnest cloud is sheer, not shallow: a step must not miss it
  if(fine&&foot<34.*s){ float k=textureLod(uNoise,p/(410.*s)+cAt[2].xyz,log2(max(foot/(3.2*s),1.))).g; e.y+=(.5-k)*.5*(1.-smoothstep(9.*s,34.*s,foot)); }
  float bite=min(900.*s,T*.55); q-=max(e.y,0.)*bite*(1.-.5*a/T)*(1.-smoothstep(bite,bite*3.,q)); if(q<=0.) return 0.;
  return smoothstep(0.,mix(.10,.28,a/T)*min(T,3500.*s),q)*smoothstep(0.,min(T*.2,220.*s),a-max(u.y-.35,0.)*min(T*.35,900.*s))*cloudDepth(vec2(v,w.y))/max(T,300.*s)*1.25; }
// A drop throws most light forwards, so a sheet hides less than its optical depth says: seen whole, from afar, it
// counts as about a seventh of itself (1-g). Up close the edge of a single cloud is as sharp as its drops make it.
vec4 volumeMatter(vec3 p,float foot){ float b=body(p,foot,true); if(b<=0.) return vec4(1.,1.,1.,0.);
  // Around an eye among them the clouds thin and break into wisps: the way through has something to see. From above nothing parts.
  float t=length(p); gWisp=1.; if(t<2500.&&gIn>0.){ float s=cDeck.w, m=textureLod(uNoise,p/(2300.*s)+cAt[1].xyz,0.).g*.6+textureLod(uNoise,p/(410.*s)+cAt[2].xyz,0.).b*.4; float a=smoothstep(.30,.62,m), k=max(smoothstep(400.,2500.,t),1.-gIn); b*=mix(.08+1.1*a,1.,k); gWisp=mix(.62+.62*a,1.,k*k); }
  return vec4(1.,1.,1.,b*mix(1.,.14,smoothstep(150.,2500.,foot))); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 w=cEye.xyz+p, S=cMore.xyz; float r=length(w), mu=dot(w,S)/r, day=smoothstep(-.13,-.02,mu), hf=clamp((high(p)-cDeck.x)/(cDeck.y-cDeck.x)*1.6,0.,1.); vec3 L=airSky(mu)*.1013*(.22+.55*hf); if(aTorch.x>0.) L+=aTorch.rgb*torchBeam(p)*.16;
  if(day<=0.) return L; vec3 top=max(aSun.rgb,vec3(1e-6)), sun=airSun(r,mu)/top; sun=mix(vec3(dot(sun,vec3(.3,.5,.2))),sun,.62); float od=0., t=0., h=max((cDeck.y-cDeck.x)*.009,foot*.4); for(int k=0;k<5;k++){ od+=body(p+S*(t+h*.5),max(foot,h*(k<3?.35:1.3)),false)*h; if(od>30.) break; t+=h; h*=2.6; }
  L+=top*sun*day*(volumeMany(od,dot(d,S))+.05*smoothstep(6.,30.,od)/(1.+.03*od)); return L*gWisp*(1.+.22*(gWisp==1.?0.:dot(d,w)/r)); }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    // The same clouds as one sheet in the middle of the layer, for a phone: what the weather says about a place, lit by the star; where they rise
    // towards it they are bright, behind a higher neighbour they lie in its shade.
    static constexpr const char* kFlatNames="uniform sampler2D tex0,tex1,tex2;\n#define uNear tex0\n#define uWorld tex1\n";
    static constexpr const char* kFlat=R"(
layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), eye=cEye.xyz, S=cMore.xyz; float along=lensAlong(d), rc=length(eye), back=1.-textureLod(tex2,vUv,0.).r, R=cGale.w+mix(cDeck.x,cDeck.y,.4); vec2 h=hit(eye,d,R); float t=rc>R?h.x:h.y; if(t<=0.||t>1e29||groundEnd(back,d)<t*.97-3e4) discard;
  vec3 p=eye+d*t, n=p/R; weatherFrom(n); float foot=t*uMore.x, mu=dot(n,S), c=max(abs(dot(d,n)),.12); vec2 w=weatherAt(n,foot); float od=cloudDepth(w); if(od<.02) discard;
  vec2 v=weatherAt(n+(S-n*mu)*max(foot*1.5,9e3)/R,foot); float rise=cloudTop(w)-cloudTop(v), T=exp(-od*.13/c), day=smoothstep(-.13,-.02,mu), a=1.-T;
  vec3 top=max(aSun.rgb,vec3(1e-6)), sun=airSun(R,mu)/top; sun=mix(vec3(dot(sun,vec3(.3,.5,.2))),sun,.62);
  vec3 L=(airSky(mu)*.1013*.6+top*sun*day*volumeMany(min(od,30.)*.16+max(-rise,0.)*14.*(1.-.6*max(mu,0.)),dot(d,S)))*(1.+.8*clamp(rise,0.,.4))*a, hazeL, hazeT; airHaze(d,t,hazeL,hazeT);
  L=L*hazeT*mix(.62,.50,smoothstep(2e4,2e5,rc-cGale.w))+hazeL*a; gl_FragDepth=lensDepth(t*.97,along); o=vec4(rtsEncodeScene(L),a); }
)";
    // Into the picture: the march, the cirrus above it and the air in front, over what is drawn already with its own air.
    static constexpr const char* kPlace=R"(
uniform sampler2D tex0,tex1,tex2,tex3; uniform highp sampler3D tex4; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), eye=cEye.xyz, S=cMore.xyz; float along=lensAlong(d), rc=length(eye), back=1.-textureLod(tex2,vUv,0.).r, end=groundEnd(back,d);
  float t; vec4 c=volumeAt(tex0,tex1,vUv,end,t); vec3 L=c.rgb; float T=c.a;
  if(cGone.w>0.&&end>1e29){ float m=-dot(eye,d), k=m>0.?clamp((cGale.w+cDeck.y-length(eye+d*m))/(m*uMore.x)+.5,0.,1.):1.; L*=k; T=mix(1.,T,k); }   // at the limb a point of the march is wider than the layer
#ifndef BARE
  float R=cGale.w+cDeck.y*1.55; vec2 h=hit(eye,d,R); float tt=h.x>0.&&h.x<1e29?h.x:h.y; if(tt>0.&&tt<end&&h.y>0.){ vec3 p=eye+d*tt, n=normalize(p); float mu=dot(n,S), l5=5., fine=tt*uMore.x/max(abs(dot(d,n)),.25), l0=clamp(log2(fine*float(textureSize(tex3,0).x)/(6.2831853*R)),0.,l5), near=float(textureSize(tex4,0).x)*fine, ci=textureLod(tex3,mapUv(n),l5).g, e=0.; vec4 turn=stormy(n), m=vec4(cBlow.zw*(1.-turn.w),cBlow.zw*turn.w);
    for(int j=0;j<4;j++) if(m[j]>.01){ int k=j&1; vec3 v=belt(j<2?n:turn.xyz,cBlow[k]*1.2), q=v*R+float(k)*vec3(4.1e5,0.,2.3e5); ci+=m[j]*(textureLod(tex3,mapUv(v),l0).g-textureLod(tex3,mapUv(v),l5).g); e+=m[j]*(textureLod(tex4,q*vec3(1.,2.5,1.)/9e5,max(log2(near*2.5/9e5)+.5,0.)).g*.7+textureLod(tex4,q.yzx*vec3(1.,1.,3.)/2.7e5,max(log2(near*3./2.7e5)+.5,0.)).g*.5-.6); } e=.6+e/length(m);
    ci=smoothstep(0.,5000.,R-length(eye-d*dot(eye,d)))*smoothstep(.12,1.1,ci*(.35+1.1*e))*min(1.,.35/max(abs(dot(d,n)),.2)+.4); float a=ci*.42; vec3 l=airSun(R,mu)*smoothstep(-.1,0.,mu)*.20; float w0=rc>R?a:a*T, w1=t>0.?(rc>R?1.-a:1.)*(1.-T):0.; if(a>0.) t=w0+w1>1e-5?(tt*w0+t*w1)/(w0+w1):tt; if(rc>R) L=l*a+L*(1.-a); else L+=T*l*a; T*=1.-a; }
#endif
  if(T>.9995) discard; if(t<=0.) t=min(end,max(-dot(eye,d),3e4));
  vec3 hazeL, hazeT; airHaze(d,t,hazeL,hazeT);
  // Of a planet in a thick white air only faint streaks tell that its sky moves: drawn, leaning back from the equator like those of Venus.
#ifdef BARE
  float R=cGale.w+cDeck.y*1.55; vec2 h=hit(eye,d,R);
#endif
  if(cMore.w>0.&&h.x>0.&&h.x<1e29){ vec3 n=normalize(eye+d*h.x); float v=0.; for(int k=0;k<2;k++){ vec3 q=belt(n,cBlow[k]); float a=sign(cGale.x)*1.4*abs(n.y), c=cos(a), s=sin(a); q=vec3(q.x*c+q.z*s,q.y,q.z*c-q.x*s); v+=(textureLod(tex4,q*vec3(.22,.75,.22)+float(k)*.37,0.).g-.5+(textureLod(tex4,q*vec3(.6,2.4,.6)+float(k)*.21,1.).g-.5)*.4)*cBlow[2+k]; }
    hazeL*=1.-cMore.w*vec3(.10,.16,.30)*smoothstep(-.10,.30,v)*smoothstep(0.,2e5,rc-R); }
  L=L*hazeT*mix(.62,.50,smoothstep(2e4,2e5,rc-cGale.w))+hazeL*(1.-T);
  gl_FragDepth=lensDepth(min(t,end*.998)*(cGone.w>0.?.97:1.),along);   // from afar the ground of the next pixel is much nearer: the clouds must not sink into it
  o=vec4(rtsEncodeScene(L),1.-T); }
)";
};

} // namespace genesis::world
