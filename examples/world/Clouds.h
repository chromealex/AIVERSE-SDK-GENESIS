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
//
// The star shines through them. roof() draws how much of its light passes along every ray into squares that all shaders of the
// scene read (cloudOpen() of CloudAir.h), and rays() lets the air under the clouds glow where the light comes through a gap and
// takes the glow from where it does not. docs/world-viewer.md, "Свет сквозь облака".
#include "CloudAir.h"
#include "Stood.h"
#include "SurgeLift.h"
#include "../planet/Hourly.h"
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
    bool sand=false;                        // no cloud but sand and dust in the wind, from the ground up: brown, without cyclones; baseM may lie under the ground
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
    int roof=256, roofs=2, roofSteps=24;        // of the light under them: texels of a square, how many of them, looks along a ray; 0: no shade of clouds
    int rays=300;               // lines of the picture of the shafts of light, 0: none
    int turns=2;                // a frame marches one point of so many (1, 2, 4). In a savanna under a grey sky the march was half of a Mac's picture; by twos nothing is seen of it, by fours soft edges show a net in a quick turn
    double haste=5400;          // how many times faster than in truth the weather runs when seen from orbit, at most
    // A phone's whole picture has a tenth of the points of one pair of squares: drawn in one go they stopped a descent, and at full haste they were wanted every half a second.
    static CloudQuality phone() { return {.25,16,64,2048,1.5e4,false,512,64,16,128,1,8,0,1,900}; }
};

class Clouds final : public Layer {
public:
    explicit Clouds(CloudQuality q={}) : quality_(q) {}
    using Waves=std::function<SurgeLift(Vec eye)>;
    const char* name() const override { return "clouds"; }

    bool init(gfx::Device& dev) override {
        const auto b=dev.info().backend;
        if ((b!=gfx::Backend::GLES3 && b!=gfx::Backend::GL33) || !dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="clouds: this backend cannot draw them yet"; return false; }
        const std::string sky=std::string(kBlock)+kSky;
        const std::uint8_t some=90; dry_=grey(dev,1,1,&some);      // nobody has said where the land is: a third of it, as on the Earth
        ok_=noise_.init(dev,quality_.noise) &&
            weather_.init(dev,"cloud weather",{sky+"#define uCloud tex0\n#define uFluff tex1\nuniform sampler2D tex0,tex2; uniform highp sampler3D tex1;\n#define uLand tex2\n"+kWeather,3,2,{gfx::PixelFormat::RGBA8}}) && draws(dev);
        if (!ok_) error_=noise_.error()+weather_.error()+place_.error()+flat_.error();
        return ok_;
    }

    bool suns(gfx::Device& dev) override { dev.waitIdle(); place_.shutdown(dev); flat_.shutdown(dev); rays_.shutdown(dev); roof_.shutdown(dev); calm_.shutdown(dev); shine_.shutdown(dev); built_=false; return !ok_ || (ok_=draws(dev)); }

    /// A planet gets its clouds. The picture is copied to the video card before this returns.
    bool add(gfx::Device& dev, int body, const CloudSky& s) {
        if (!ok_ || !s.layer || s.layerWidth<8 || s.layerHeight<4 || !(s.topM>s.baseM)) return false;
        remove(dev,body);
        auto p=std::make_unique<Planet>(); p->sky=s; p->sky.layer=nullptr; p->low=s.baseM; const auto wave=waves_.find(body); const bool lifts=wave!=waves_.end(); if (lifts) p->waves=wave->second;
        gfx::TextureDesc d; d.width=s.layerWidth; d.height=s.layerHeight; d.repeat=true; d.mipmaps=true; d.data=s.layer; d.label="cloud layer";
        p->map=dev.createTexture(d);
        const std::string hooks="#define uFluff tex1\n#define uNear tex2\n#define uWorld tex3\n#define uDepth tex4\nuniform highp sampler3D tex0,tex1; uniform sampler2D tex2,tex3,tex4;\n#define uNoise tex0\n"+
            std::string(kBlock)+kSky+kSheets+CloudAir::glsl(5)+kGround+(lifts ? kLifts+std::string(SurgeLift::kGlsl) : std::string())+kBody+kHooks;
        if (!p->map.valid() || !p->air.init(dev) || !p->pass.init(dev,hooks,7,false,quality_.turns,lifts)) { error_="clouds: "+dev.lastError()+" "+p->air.error()+p->pass.error(); p->shutdown(dev); return false; }
        p->air.set(s.air,s.radius);
        planets_[body]=std::move(p);
        return true;
    }
    /// Giant waves go round this body: its clouds, added after this, rise over them. The other bodies keep their shaders.
    void waves(gfx::Device& dev, int body, Waves w) { waves_[body]=std::move(w); if (built_ && !lifts_) { dev.waitIdle(); roof_.shutdown(dev); rays_.shutdown(dev); calm_.shutdown(dev); shine_.shutdown(dev); built_=false; } lifts_=true; }
    void remove(gfx::Device& dev, int body) { const auto i=planets_.find(body); if (i!=planets_.end()) { i->second->shutdown(dev); planets_.erase(i); } }

    /// 0..1: how much of the resolution and of the steps is spent; the viewer lowers it when frames take too long.
    void effort(double e) { effort_=std::clamp(e,.3,1.0); }
    /// How many times faster than in truth the weather of a body moves in the last picture; 0: it has no clouds.
    double pace(int body) const { const auto i=planets_.find(body); return i==planets_.end() || !i->second->seen ? 0 : i->second->pace; }
    /// The sky over a place becomes what somebody wants to see: amount -1..2, height of the tops 0..1, how torn; sure 0: as it was. It changes within some seconds.
    void wish(int body, Vec dir, double amount, double top, double torn, bool sure, double reach=1.9e5) {
        const auto i=planets_.find(body); if (i==planets_.end()) return; Planet& p=*i->second; std::copy(p.want,p.want+4,p.wantFrom); p.gyreFrom=p.gyre;
        if (sure) { p.wishAt=dir; p.reach=reach; if (p.want[2]<=0) { p.wantFrom[0]=amount; p.wantFrom[1]=top; p.wantFrom[3]=torn; } p.wantTo[0]=amount; p.wantTo[1]=top; p.wantTo[2]=1; p.wantTo[3]=torn; } else { std::copy(p.want,p.want+4,p.wantTo); p.wantTo[2]=0; }
        p.turned=0;
    }
    /// A hurricane over a place, turning as the hemisphere wants it, or none: it takes the seat of the first of the storms. eye: metres, radius of its eye.
    void whirl(int body, Vec dir, double eye, bool on) {
        const auto i=planets_.find(body); if (i==planets_.end()) return; Planet& p=*i->second; std::copy(p.want,p.want+4,p.wantFrom); p.gyreFrom=p.gyre; p.gyreTo=on ? 1 : 0; p.turned=0;
        if (on) { p.gyreAt=planet::normalize(dir); p.gyreEye=eye; }
    }
    /// Metres from the middle of the hurricane over a body, below 0: there is none; its eye.
    double gyre(int body, Vec dir, double& eye) const { const auto i=planets_.find(body); if (i==planets_.end() || i->second->gyreTo<=0) return -1; const Planet& p=*i->second; eye=p.gyreEye; return planet::length(planet::normalize(dir)-p.gyreAt)*p.sky.radius; }
    /// The clouds of the season and of the hour (planet/Hourly.h). land: 1 over dry ground, 0 over the sea, w x w/2 bytes from north and 180 W; nullptr: as it was.
    void season(gfx::Device& dev, int body, const std::array<planet::Hourly::Band,18>& bands, const std::uint8_t* land, int w) {
        const auto i=planets_.find(body); if (i==planets_.end()) return; Planet& p=*i->second; for (std::size_t k=0;k<18;++k) p.year[k]={bands[k].more,bands[k].noon,bands[k].evening,0};
        if (land) { drop(dev,p.land); p.land=grey(dev,w,w/2,land); }
        if (!p.yearly) p.star=Vec{}; p.yearly=true; p.late=true; p.stale=true;
    }
    /// Lightning inside the clouds: where, metres from the eye in the axes of the body, and how strong now. 0: dark.
    void flash(int body, Vec at, double strong) const { const auto i=planets_.find(body); if (i!=planets_.end()) i->second->flash=pack(at,strong); }
    /// The noise all clouds are made of, for what hangs from them.
    const Noise& noise() const { return noise_; }
    /// Fog and rain before the clouds, the same numbers as in the air of the body (CloudAir::weather).
    void crystals(int body, const Crystals& c, double over) { const auto i=planets_.find(body); if (i!=planets_.end()) i->second->air.crystals(c,over); }
    void weather(int body, float4 mist, float4 fall, float4 tint, float4 wet={}, float4 drop={}) { const auto i=planets_.find(body); if (i!=planets_.end()) i->second->air.weather(mist,fall,tint,wet,drop); }
    /// The air of a body with its light, axes of the body, as of the last prepare().
    const CloudAir* air(int body) const { const auto i=planets_.find(body); return i==planets_.end() ? nullptr : &i->second->air; }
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
        p->drawn=p->shafts=false;
        asked_=true;
        const bool ready=noise_.step(dev,instant_ ? 1<<30 : 6);
        turn(*p,f.dt);
        raise(*p,f);
        const Vec blown=blow(*p,f);
        const Lens lens=Lens::of(f);
        p->air.prepare(dev,f,lens);
        if (!ready) return;
        block(*p,f);
        weather(dev,*p,f);
        block(*p,f);
        p->afar=quality_.sheet>0 && f.altitude>quality_.sheet*(p->afar ? .9 : 1.1);
        if (p->afar) { p->lens=lens; p->eye=f.eye; p->seen=p->drawn=true; return; }
        // Deep in an air that closes the sky by itself the clouds are part of its light already (cMore.w): drawn again they
        // were a second, darker sky whose march showed as a net.
        if (p->block.more.w>=1 && f.altitude<p->sky.air.rayleighHeightM*2) { p->seen=false; return; }
        VolumePass::Shot s;
        s.lens=lens; s.move=p->seen ? f.eye-p->eye : Vec{}; s.reset=!p->seen || planet::length(s.move)>std::max(f.altitude,50.0)*.6; s.most=p->flash.w>.004f ? .45f : p->pass.turns()>1 ? .95f : .92f;
        if (p->seen) s.move=s.move-blown*(1/(1+f.altitude/1e6));     // the past is looked up where the wind has taken it from; from orbit it blows many ways at once
        const double k=quality_.scale*(.6+.4*effort_);
        s.width=std::max(2,int(std::ceil(f.width*k))); s.height=std::max(2,int(std::ceil(f.height*k))); s.steps=std::max(16,int(quality_.steps*effort_));
        for (int i=instant_ ? 14*p->pass.turns() : 1;i>0;--i) {
            p->drawn=p->pass.draw(dev,noise_,s,[&] {
                dev.setTexture(1,noise_.soft()); dev.setTexture(2,p->near.valid() ? p->near : p->world); dev.setTexture(3,p->world); dev.setTexture(4,f.groundDepth);
                p->air.bind(dev,5); dev.setUniforms(1,&p->block,sizeof(p->block)); });
            s.move={}; s.reset=false;
        }
        p->eye=f.eye; p->seen=true; p->lens=lens;
        shafts(dev,*p,f);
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
    static constexpr float kBesideShafts=40;            // metres of air that a moving thing may get too much of
    /// Metres of the land around the eye over the radius, a mean of some tens of kilometres: clouds lie over it, not over the level of the sea.
    static constexpr double kOver=800;                  // metres of the lower side over the land
    std::function<double(const Frame&)> land;
    /// Where trees and stones stood in the last picture, so that the light in the air before them is no more than there is; may be missing.
    Stood* stood=nullptr;

    void blend(gfx::Device& dev, const Frame& f) override {
        Planet* p=find(f);
        if (!p || !p->drawn) return;
        (p->afar ? flat_ : place_).use(dev);
        dev.setTexture(0,p->afar ? (p->near.valid() ? p->near : p->world) : p->pass.color()); dev.setTexture(1,p->afar ? p->world : p->pass.far()); dev.setTexture(2,f.groundDepth); dev.setTexture(3,p->map); dev.setTexture(4,noise_.soft());
        p->air.bind(dev,5);
        struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{};
        std::copy(p->lens.wide,p->lens.wide+4,v.lens); std::copy(p->lens.clip,p->lens.clip+4,v.clip); v.x=pack(p->lens.x); v.y=pack(p->lens.y); v.z=pack(p->lens.z); v.more.x=2*p->lens.wide[1]/float(f.height);
        dev.setUniforms(1,&p->block,sizeof(p->block));
        if (!p->afar) { v.more.y=1; dev.setUniforms(0,&v,sizeof(v)); dev.draw(3); v.more.y=0; }        // along edges only: what lies behind them
        dev.setUniforms(0,&v,sizeof(v)); dev.draw(3);
        // The shafts in three slabs, marched to the ground, which knows no trees and beasts: how much of a slab lies before those tells the last picture.
        // Until it is known each slab is hidden by what stands before it, and the nearest goes in parts, else all of it would lie over them.
        if (p->shafts) {
            shine_.use(dev); dev.setTexture(1,f.groundDepth);
            struct { decltype(v) eye; Stood::Block was; } w{}; w.eye=v; if (stood) { w.was=stood->block(f,[](Vec a) { return a; }); stood->ask(f); }
            const bool known=stood && stood->valid(); dev.setTexture(2,known ? stood->picture() : shafts_[3]);
            const auto lay=[&](int i, float from, float to) { w.eye.more={from,to,p->slab[1],0}; dev.setTexture(0,shafts_[std::size_t(3+i)]); dev.setUniforms(0,&w,sizeof(w)); dev.draw(3); };
            lay(2,p->slab[2],140e3f); lay(1,p->slab[1],p->slab[2]);
            // What moves was elsewhere in the last picture: the leg of an animal that comes before the sky would get the shafts of a kilometre of air and turn red. Beside the ground
            // the nearest slab therefore goes in two parts, and the farther one is hidden by whatever stands before it now.
            if (known && f.altitude<200) { lay(0,kBesideShafts,p->slab[1]); lay(0,0,kBesideShafts); } else if (known || p->slab[1]>12000) lay(0,0,p->slab[1]); else { const float near=p->slab[1]/1500, parts[]={0,50*near,200*near,600*near,p->slab[1]}; for (int k=3;k>=0;--k) lay(0,parts[k],parts[k+1]); }
        }
    }

    /// A phone sees a sheet from afar: the programs of the clouds as bodies are made while it rests there, not in the flight.
    void warm(gfx::Device& dev, int body, bool march) const { if (const auto i=planets_.find(body); ok_ && i!=planets_.end()) { if (march) i->second->pass.make(dev); else place_.make(dev); } }
    /// Off: nothing is shaded by the clouds and no shafts of light are drawn, for comparisons.
    void through(bool on) { through_=on; }
    /// Before anything of the frame is drawn, outside any pass: the light under the clouds of this body goes into the sheets of its air, some
    /// rows a frame, and both blocks learn where it lies. lens: of the picture. Without clouds, from far away and in the night nothing is shaded.
    void roof(gfx::Device& dev, const Frame& f, const Lens& lens, CloudAir& air, CloudAir::Block& scene) {
        CloudAir::Roof r; Planet* p=find(f); const Vec up=planet::normalize(f.eye), sun=planet::normalize(f.toBodyAxis(f.sun));
        const double high=planet::length(f.eye)-(p ? p->sky.radius : 0), far=p ? p->sky.radius*.05 : 0;        // from orbit a shadow lies under its own cloud
        const bool wanted=p && through_ && p->block.more.w<=0 && quality_.roof>0 && high<far*1.1 && planet::dot(up,sun)>-.12;
        if (p) p->light=nullptr;
        if (wanted && noise_.ready() && p->painted && lit(dev) && air.roofed(dev,quality_.roof,quality_.roofs)) {
            const int S=quality_.roof; const double want=std::max(high*4,quality_.roofs>1 ? 12e3 : 16e3), half=std::exp2(std::ceil(std::log2(want)-.25));
            const auto lay=[&] {
                const int rows=instant_ || !p->covered ? S : std::max(1,S/8); auto& c=p->laid;
                if (!openTargets(dev,{air.roofNext()},false,true)) return;
                roof_.use(dev); dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setTexture(2,p->near.valid() ? p->near : p->world); dev.setTexture(3,p->world); dev.setUniforms(1,&c.block,sizeof(c.block));
                for (int i=0;i<quality_.roofs;++i) {
                    const double h=c.half*(i ? kWider : 1); const float4 u[4]={pack(c.x*h),pack(c.y*h),pack(c.sun),{float(2*h/S),0,0,0}};
                    const int some=std::min(rows,S-p->strip); dev.setViewport({i*S,air.roofLine(dev,CloudAir::kSkyRows,S),S,S}); dev.setScissor({i*S,air.roofLine(dev,CloudAir::kSkyRows+p->strip,some),S,some}); dev.setUniforms(0,u,sizeof(u)); dev.draw(3);
                }
                dev.setScissor({0,0,0,0}); dev.endPass();
                if ((p->strip+=rows)>=S) { p->strip=-1; p->cover=c; p->covered=true; air.roofSwap(); }
            };
            if (p->strip>0 && (p->laid.sheet!=p->worldAge || p->laid.square!=p->midAge)) p->strip=-1;       // the weather it was begun with is gone
            if (p->strip<0) {
                // Anew when the eye has left the middle, when the star has turned or the wind has changed the clouds by about half a texel.
                const auto& c=p->cover; const double texel=2*half/S; const Vec on=up*p->sky.radius;
                const bool same=p->covered && c.half==half && planet::length(on-c.mid)<half*.12 && planet::length(sun-c.sun)*4e3<texel*.3 && planet::length(p->way-c.way)<texel*.5 && c.sheet==p->worldAge && std::fabs(double(c.block.deck.x)-p->sky.baseM)<60;
                if (!same || instant_) {
                    auto& n=p->laid; n.sun=sun; n.half=half; n.way=p->way; n.sheet=p->worldAge; n.square=p->midAge;
                    n.x=planet::normalize(planet::cross(std::fabs(sun.y)>.99 ? Vec{1,0,0} : Vec{0,1,0},sun)); n.y=planet::cross(sun,n.x);
                    const auto step=[&](Vec a) { const double e=planet::dot(a,on); return std::round(e/texel)*texel-e; }; n.mid=on+n.x*step(n.x)+n.y*step(n.y);
                    Frame g=f; g.eye=n.mid; block(*p,g); n.block=p->block; block(*p,f); p->strip=0;
                }
            }
            if (p->strip>=0) lay();
            if (p->covered) {
                const auto& c=p->cover; const Vec d=f.eye-c.mid-(p->way-c.way);         // the wind has carried them on since
                r.x=c.x; r.y=c.y; r.ox=planet::dot(d,c.x); r.oy=planet::dot(d,c.y); r.half=c.half; r.ratio=kWider; r.base=c.block.deck.x; r.thick=p->sky.topM-p->sky.baseM;
                r.strength=(1-std::clamp((high/far-.7)/.35,0.,1.)); p->light=&air;
            }
        } else if (p && !wanted) { p->covered=false; p->strip=-1; }
        air.roof(r,lens,f.width,f.height); air.roof(scene,r,f.unit,lens,f.width,f.height,[&](Vec v) { return f.toSceneAxis(v); });
    }

    /// The sheets of the weather for whoever has to know what hangs over a place: weatherFrom(), weatherAt(), cloudDepth(). Two textures from `tex`, the block in `slot`.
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
        planets_.clear(); noise_.shutdown(dev); drop(dev,dry_); veil_.shutdown(dev); drop(dev,thin_); for (auto& t:shafts_) drop(dev,t); roof_.shutdown(dev); rays_.shutdown(dev); calm_.shutdown(dev); shine_.shutdown(dev); weather_.shutdown(dev); place_.shutdown(dev); flat_.shutdown(dev); ok_=false;
    }

private:
    /// What draws the clouds from afar and into the picture: with the light of the air, so anew when that changes.
    bool draws(gfx::Device& dev) {
        const std::string sky=std::string(kBlock)+kSky;
        bool good=place_.init(dev,"clouds",{std::string(kPlaceGlsl)+kView+kLensGlsl+VolumePass::kAtGlsl+sky+CloudAir::glsl(5)+kGround+(quality_.cirrus ? "" : "#define BARE\n")+kPlace,8,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        // The air before a cloud is thin: on a phone two steps through it instead of four.
        std::string air=CloudAir::glsl(5); if (const auto at=air.find("#define AIR_FAR 4"); at!=std::string::npos) air.replace(at,17,"#define AIR_FAR 2");
        if (good && quality_.sheet>0) good=flat_.init(dev,"clouds from afar",{std::string(kPlaceGlsl)+kView+kLensGlsl+VolumePass::kShared+std::string(kFlatNames)+(quality_.parts>1 ? "#define CALM\n" : "")+sky+kSheets+air+kGround+kFlat,8,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        return good;
    }
    static constexpr const char* kVeil=R"(
in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 e=normalize(cEye.xyz), x=normalize(cross(abs(e.y)>.9?vec3(1.,0.,0.):vec3(0.,1.,0.),e)), y=cross(e,x); weatherFrom(e); vec2 w=weatherAt(e,300.), g=(vUv-.5)*1.2e5/cGale.w; o=vec4(texture(tex0,vUv).a,(w.x+1.)/3.,w.y,pourOf(weatherAt(normalize(e+x*g.x+y*g.y),1500.))); }
)";
    Program veil_; gfx::TextureHandle thin_; int wait_=0; bool through_=true, built_=false;
    Program roof_, rays_, calm_, shine_; std::array<gfx::TextureHandle,6> shafts_; int across_=0, lines_=0;      // three slabs as marched, the same smoothed
    // As kBlock.
    static constexpr int kStorms=10;
    struct Block { float4 eye, deck, gale, blow, sheet[3], wide, at[6], gone, more, storm[2*kStorms], wish, want, gyre, flash, dust; SurgeLift lift; float4 year[18], hour; };
    struct Planet {
        Waves waves;
        CloudSky sky; CloudAir air; VolumePass pass; Block block{}; Lens lens;
        gfx::TextureHandle map, world, spare, near, next, land; std::array<float4,18> year{}; Vec star; bool yearly=false;      // land: share of the ground a place has around it; star: where it stood when the sheets were wanted
        double low=1000, lift=0, liftTo=0, liftAge=1e9;  // low: the bottom of the layer over the sea; lift: how much higher it lies here
        Vec eye, way, rise, mid, midX, midY;            // way, rise: how far the wind has carried the shapes
        double pace=1, age=4e5, worldAge=0, midAge=0, two[4]={0,0,1,0}, nextAge=0, nextTwo[4]={0,0,1,0}, wide[2]={150e3,1200e3};
        int row=-1;                                     // of the next sheet of the whole planet, below 0: none is being drawn
        struct Square { Vec mid, midX, midY; double age=0, wide[2]={0,0}; Block block{}; } coming; int part=-1;       // the squares being drawn into `next`, below 0: none
        Vec wishAt{0,1,0}; double reach=1.9e5, want[4]={0,0,0,0}, wantFrom[4]={0,0,0,0}, wantTo[4]={0,0,0,0}, turned=1; int turns=0; Vec gyreAt{0,1,0}; double gyre=0, gyreFrom=0, gyreTo=0, gyreEye=2.2e4; float4 flash{0,0,0,0}; bool stale=false, late=false;      // turned: 0..1, the way from one sky to the other
        // The light under them: what the squares that are read were drawn for, and those being drawn.
        struct Cover { Vec mid, way, sun, x, y; double half=0, sheet=0, square=0; Block block{}; } cover, laid; int strip=-1; bool covered=false;
        const CloudAir* light=nullptr; float slab[3]={0,0,0}; bool shafts=false;
        bool afar=false, seen=false, drawn=false, painted=false, middle=false, high=false;
        void shutdown(gfx::Device& dev) { drop(dev,map); drop(dev,world); drop(dev,spare); drop(dev,near); drop(dev,next); drop(dev,land); air.shutdown(dev); pass.shutdown(dev); }
    };

    static constexpr double kWider=8;
    // Light in the air under the clouds: a march at a part of the resolution, three slabs at once, smoothed over the four by four points its uneven steps repeat in.
    // The programs of the light are asked for when somebody first comes under the clouds, and built behind the picture.
    bool lit(gfx::Device& dev) {
        if (!built_) {
            built_=true;
            const auto of=[](Program::Desc d) { d.behind=true; return d; }; const std::string eye=std::string(kPlaceGlsl)+kView+kLensGlsl, sky=std::string(kBlock)+kSky;
            roof_.init(dev,"light under the clouds",of({"#define uFluff tex1\n#define uNear tex2\n#define uWorld tex3\n#define uNoise tex0\nuniform highp sampler3D tex0,tex1; uniform sampler2D tex2,tex3;\n"+std::string(kHit)+sky+kSheets+(lifts_ ? kLifts+std::string(SurgeLift::kGlsl) : std::string())+kBody+"#define LOOKS "+std::to_string(quality_.roofSteps)+"\n"+kRoof,4,2}));
            if (quality_.rays>0) {
                const std::vector<gfx::PixelFormat> three(3,gfx::PixelFormat::RGBA16F);
                rays_.init(dev,"shafts of light",of({eye+VolumePass::kShared+sky+CloudAir::glsl(4)+kGround+kRays,7,3,three}));
                calm_.init(dev,"shafts of light, smoothed",of({eye+kCalm,4,1,three}));
                shine_.init(dev,"shafts of light in the picture",of({std::string(kPlaceGlsl)+kStoodView+kLensGlsl+"uniform sampler2D tex2;\n#define MET tex2\n"+Stood::kGlsl+kShine,3,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}));
            }
        }
        const bool on=roof_.ready(dev); if (const auto e=roof_.error()+rays_.error()+calm_.error()+shine_.error(); !e.empty() && error_.empty()) std::fprintf(stderr,"%s\n",(error_=e).c_str());
        return on;
    }
    void shafts(gfx::Device& dev, Planet& p, const Frame& f) {
        if (quality_.rays<=0 || !p.light || !p.light->roofed() || !p.drawn) return;
        const bool a=rays_.ready(dev), b=calm_.ready(dev), c=shine_.ready(dev); if (!a || !b || !c) return;
        const int h=std::min(quality_.rays,std::max(2,f.height/2)), w=std::max(2,h*f.width/std::max(f.height,1));
        if (w!=across_ || h!=lines_) { for (auto& t:shafts_) { drop(dev,t); t=target(dev,w,h,gfx::PixelFormat::RGBA16F,false,"shafts of light"); if (!t.valid()) return; } across_=w; lines_=h; }
        const double k=std::max(1.,f.altitude/2500); p.slab[0]=0; p.slab[1]=float(1500*k); p.slab[2]=float(9000*k);
        struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{};
        std::copy(p.lens.wide,p.lens.wide+4,v.lens); std::copy(p.lens.clip,p.lens.clip+4,v.clip); v.x=pack(p.lens.x); v.y=pack(p.lens.y); v.z=pack(p.lens.z); v.more={p.slab[1],p.slab[2],float(140e3),0};
        if (!openTargets(dev,{shafts_[0],shafts_[1],shafts_[2]},false,false)) return;
        rays_.use(dev); dev.setTexture(0,f.groundDepth); dev.setTexture(1,p.pass.color()); dev.setTexture(2,p.pass.far()); dev.setTexture(3,p.map); p.light->bind(dev,4); dev.setUniforms(0,&v,sizeof(v)); dev.setUniforms(1,&p.block,sizeof(p.block)); dev.draw(3); dev.endPass();
        if (!openTargets(dev,{shafts_[3],shafts_[4],shafts_[5]},false,false)) return;
        calm_.use(dev); for (int i=0;i<3;++i) dev.setTexture(i,shafts_[std::size_t(i)]); dev.setTexture(3,f.groundDepth); dev.setUniforms(0,&v,sizeof(v)); dev.draw(3); dev.endPass();
        p.shafts=true;
    }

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
        const CloudSky& s=p.sky; const int many=s.sand ? 0 : s.cells>=3 ? kStorms : s.cells==2 ? 7 : 3;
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
        if (p.gyre>0) {
            const double way=p.gyreAt.y<0 ? -1 : 1, rate=way*5.5e-5; b.storm[0]=pack(p.gyreAt,12*p.gyreEye/s.radius); b.storm[1]={float(p.gyre),float(rate*p.gyre),float(std::remainder(rate*p.age,2*planet::kPi)),float(way)};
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
        p.turns=p.turned>=1 ? 0 : at; const double k=double(at)/steps; for (int i=0;i<4;++i) p.want[i]=std::lerp(p.wantFrom[i],p.wantTo[i],k); p.gyre=std::lerp(p.gyreFrom,p.gyreTo,k);
        p.stale=true; p.late=p.late || p.turned>=1; if (instant_) p.painted=p.middle=false;
    }
    // The highlands lie higher than the bottom of the layer over the sea: without this one stood inside a cloud there. The whole
    // layer goes up with the land, kOver above it, slowly while one travels; from orbit nothing of it is seen and it lies as given.
    void raise(Planet& p, const Frame& f) const {
        if (p.sky.sand) return;                          // a storm of sand stands on the ground, wherever that is
        const double high=planet::length(f.eye)-p.sky.radius; p.liftAge+=f.dt;
        if (land && high<1.5e5) {
            if (p.liftAge>.5) { p.liftAge=0; p.liftTo=std::max(0.,land(f)+kOver-p.low); }
        } else p.liftTo=0;
        const double u=std::clamp(std::log(std::max(high,1.)/2.5e4)/std::log(6.),0.,1.), want=p.liftTo*(1-u*u*(3-2*u));
        p.lift=instant_ || !p.seen || std::fabs(want-p.lift)<.5 ? want : std::lerp(want,p.lift,std::exp(-double(f.dt)/2.5));
        p.sky.topM+=p.low+p.lift-p.sky.baseM; p.sky.baseM=p.low+p.lift;
    }
    /// So far may the star go at a time, that a sky does not change at once when somebody turns the day by hand.
    static Vec toward(Vec from, Vec to) { const double k=std::acos(std::clamp(dot(from,to),-1.,1.)), most=.14; return k<=most ? to : planet::normalize(from*(1-most/k)+to*(most/k)+(k>3 ? Vec{.01,0,.02} : Vec{})); }
    static gfx::TextureHandle grey(gfx::Device& dev, int w, int h, const std::uint8_t* q) {
        std::vector<std::uint8_t> four(std::size_t(w)*std::size_t(h)*4,255); for (std::size_t i=0;i<std::size_t(w)*std::size_t(h);++i) four[i*4]=four[i*4+1]=four[i*4+2]=q[i];
        gfx::TextureDesc d; d.width=w; d.height=h; d.repeat=true; d.data=four.data(); d.label="land under the clouds"; return dev.createTexture(d);
    }
    void block(Planet& p, const Frame& f) const {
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
            const double period=j>=3 ? 25 : 1;          // a turned lattice repeats after 25 boxes
            const auto turn=[&](double v) { v/=w[j]*thick; return v-period*std::floor(v/period); };
            const Vec q=f.eye-planet::normalize(f.eye)*p.lift-p.way-p.rise*(j==0 ? .35 : j==3 ? -.35 : 1.0);     // the two coarse ones pass through each other: heads swell and sink
            b.at[j]=pack({turn(q.x),turn(q.y),turn(q.z)});
        }
        const Vec sun=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z);
        // Fair and foul weather by turns: two patterns that go round the planet whole, eastward in the middle latitudes.
        const double round=p.age*s.windMS/s.radius; const auto lap=[](double a) { return std::remainder(a,2*planet::kPi); };
        b.gone=pack({s.cells>0 ? lap(round) : 0,s.cells>0 ? lap(-.6*round) : lap(round*.7),p.age/6e6-std::floor(p.age/6e6)},f.altitude>3e4 ? 1 : 0); b.more=pack(sun,std::clamp((s.air.rayleighPermille-2e4)/3e4,0.0,1.0));
        b.wish=pack(p.wishAt,std::min(p.reach/s.radius,.5)); b.want={float(p.want[0]),float(p.want[1]),float(p.want[2]),float(p.want[3])}; b.gyre={float(p.gyre),float(p.gyreEye/s.radius),0,0}; b.flash=p.flash; b.dust=p.sky.sand ? float4{1.55f,.97f,.47f,1} : float4{1,1,1,0}; b.lift=p.waves ? p.waves(f.eye) : SurgeLift{};
        // The sheets are drawn for one place of the star and anew when it has gone on by an eighth of an hour or, while somebody turns the day by hand, as fast as they are done.
        if (p.yearly) { if (dot(p.star,sun)<.9995 && p.row<0 && p.part<0) { p.late=p.late || length(p.star)>0; p.stale=true; p.star=length(p.star)>0 && !instant_ ? toward(p.star,sun) : sun; } std::copy(p.year.begin(),p.year.end(),b.year); b.hour=pack(p.star,1); }     // clouds are drawn at half their true brightness, dust as bright as the sand under it
    }
    void paint(gfx::Device& dev, const Planet& p, Block b, float side) {
        b.wide.z=side; b.wide.w=4.f/float(quality_.square);
        weather_.use(dev); dev.setTexture(0,p.map); dev.setTexture(1,noise_.soft()); dev.setTexture(2,p.land.valid() ? p.land : dry_); dev.setUniforms(1,&b,sizeof(b)); dev.draw(3);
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
                if ((p.row+=h)>=H) { std::swap(p.world,p.spare); p.worldAge=p.nextAge; p.row=-1; if (CloudAir::lean) drop(dev,p.spare); }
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
    Program weather_, place_, flat_; gfx::TextureHandle dry_;
    std::map<int,std::unique_ptr<Planet>> planets_;
    std::map<int,Waves> waves_; bool lifts_=false;
    static constexpr const char* kLifts="#define LIFTS\n";

    // As kView, with what Stood::kGlsl reads.
    static constexpr const char* kStoodView="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,oLens,oX,oY,oZ,oClip,uMove; };\nin vec2 vUv;\n";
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
  vec4 cGyre;      // a hurricane, the first of the storms: how grown, radius of its eye in radii of the planet
  vec4 cFlash;     // lightning in a cloud: metres from the eye, strength
  vec4 cDust;      // light a bit of cloud sends on, against one of water; is it sand
  vec4 cLift[5];   // giant waves under the clouds, see SurgeLift.h
  vec4 cYear[18];  // of the bands of latitude from the south: more cloud these weeks than in the mean of the year; how that goes with the hour, about noon and about six in the evening (planet/Hourly.h)
  vec4 cHour;      // towards the star as the sheets have it; are the bands known
};
)";
    // What the weather is made of and how much light a column takes.
    static constexpr const char* kSky=R"(
vec2 mapUv(vec3 n){ return vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265); }
float galeAt(float y){ if(cGale.y<=0.) return cGale.x*(1.-y*y); float v=-sin(asin(clamp(y,-1.,1.))*2.*sign(y)*cGale.y); return cGale.x*v*(v>0.?1.2:.6); }
// The number i of a vector. Direct3D (ANGLE) writes its helper for v[i] twice when a vector of a block and one of the shader are both asked by a number that changes:
// HLSL refuses it, and Chrome takes the picture away. So clouds never write v[i].
float nth(vec4 v,int i){ return i<1?v.x:i<2?v.y:i<3?v.z:v.w; }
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
    static constexpr const char* kHit="vec2 hit(vec3 o,vec3 d,float r){ float b=dot(o,d), c=(length(o)-r)*(length(o)+r), q=b*b-c; if(q<0.) return vec2(1e30,-1e30); q=sqrt(q); return vec2(-b-q,-b+q); }\n";
    // How much cloud stands over a place and how high it may grow: the smooth cover of the map and eight octaves of torn
    // detail, each turned so that no pattern repeats, none finer than foot shows. Above 0 there is a cloud.
    // The heights of the tops differ less the finer the detail: alike at every size, they drew the finest one everywhere and a square around the eye where the sheet is finer.
    static constexpr const char* kWeather=R"(
in vec2 vUv; layout(location=0) out vec4 o;
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec2 smoothCover(vec3 n,int l){ float m=float(l); vec2 z=vec2(textureSize(uCloud,l)), u=mapUv(n)*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w), hx=vec2(x.y/gx.x-.5,x.w/gx.y+1.5), hy=vec2(y.y/gy.x-.5,y.w/gy.y+1.5);
  vec4 c=vec4(b+vec2(hx.x,hy.x),b+vec2(hx.y,hy.y)); vec4 t=vec4((c.xy)/z,(c.zw)/z); return (textureLod(uCloud,t.xy,m).rb*gx.x+textureLod(uCloud,t.zy,m).rb*gx.y)*gy.x+(textureLod(uCloud,t.xw,m).rb*gx.x+textureLod(uCloud,t.zw,m).rb*gx.y)*gy.y; }
void torn(vec3 q,vec3 up1,float old,float foot,float much,inout float e,inout float up,inout float lost){ float s=1.7e6, a=.5; const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); lost=0.;
  for(int k=0;k<8;k++){ float w=smoothstep(1.2,4.,s*.125/foot); lost+=a*(1.-w); if(w<=0.){ a*=.66; continue; } vec2 v=textureLod(uFluff,q/s+up1*old*pow(s/1.7e6,-.67),0.).rg-.5; e+=much*a*w*(k<3?.3:1.45)*mix(v.g*1.5,v.r*.75+v.g*1.1,smoothstep(1.,4.,float(k))); up+=much*w*v.g*(k<3?.35:.8*pow(.55,float(k-3))); q=M*(q+vec3(v.g,-v.r,v.g*.6)*s*(k<1?.055:.022)); up1=M*up1; s*=.46; a*=.66; } }
float passing(vec3 n,float a,float other){ float q=cos(a), p=sin(a); return textureLod(uFluff,vec3(n.x*q-n.z*p,n.y,n.z*q+n.x*p)*.62+vec3(other,cGone.z,0.),0.).g; }
// The climate, coarse as a sea or a half of a continent, stays where it is; what stands out of it goes with the wind, and the
// noise is read ever higher over the ground, so that clouds grow and melt on their way.
// More or less cloud than in the mean of the year: by the month, and by the hour where the ground lies dry and warms.
float hourly(vec3 n){ if(cHour.w<=0.) return 0.; float b=clamp((asin(clamp(n.y,-1.,1.))*57.29578+85.)*.1,0.,16.999); int i=int(b); vec4 y=mix(cYear[i],cYear[i+1],b-float(i));
  vec2 s=vec2(cHour.x,-cHour.z), p=vec2(n.x,-n.z); float k=length(s)*length(p), c=k>1e-4?dot(s,p)/k:0., e=k>1e-4?(s.x*p.y-s.y*p.x)/k:0.; return y.x+(y.y*c+y.z*e)*textureLod(uLand,mapUv(n),0.).r; }
vec2 weather(vec3 n,float foot){ float e=0., lost=0., up=0.; vec4 turn=stormy(n), m=vec4(cBlow.zw*(1.-turn.w),cBlow.zw*turn.w); m/=length(m); int l=int(max(log2(float(textureSize(uCloud,0).x)/12.),0.)); vec2 c=smoothCover(n,l);
  for(int j=0;j<4;j++) if(nth(m,j)>.01){ int k=j&1; vec3 v=belt(j<2?n:turn.xyz,nth(cBlow,k)), q=v*cGale.w; c+=nth(m,j)*(smoothCover(v,0)-smoothCover(v,l)); float old=nth(cBlow,k)*1.1e-6; if(k<1) torn(q,v,old,foot,nth(m,j),e,up,lost); else torn(q.yzx+3.1e5,v.yzx,old,foot,nth(m,j),e,up,lost); }
  float wet=smoothstep(.04,.22,c.x), foul=mix(passing(n,cGone.y,.3),passing(n,cGone.x,0.),smoothstep(.36,.60,abs(n.y)));
  c+=wet*(foul-.5)*vec2(.62,.3);
  for(int k=cGyre.x>0.?2:0;k<20;k+=2){ vec4 s=cStorm[k], g=cStorm[k+1]; vec3 d=n-s.xyz; float r=length(d)/s.w; if(g.x<=0.||r>1.9) continue;
    vec3 x=normalize(vec3(s.z,0.,-s.x)), y=cross(s.xyz,x); float h=atan(dot(d,y),dot(d,x))-g.z+g.w*2.3*log(r+.06)+e*.9, arm=.5+.32*cos(h)+.18*cos(2.*h+.8), rim=1.-smoothstep(.75,1.9,r), core=1.-smoothstep(.10,.34,r);
    c+=wet*g.x*rim*(vec2(.52,.45)*max(smoothstep(.42,.9,arm),core)-vec2(.20,.05)*(1.-core)*(1.-arm)); c.x-=wet*g.x*.8*(1.-smoothstep(.012,.05,r))*step(s.w,.1); }   // arms, the dry air between them, and an eye in the small strong ones
  float x=(c.x-.27)*1.25+e*1.25+wet*hourly(n), w=.05+lost*.5; c.y=clamp(c.y*(1.+clamp(.85*up,-.5,.5)),0.,1.);
  if(cWant.z>0.){ float away=length(n-cWish.xyz)/cWish.w, k=cWant.z*(1.-smoothstep(.50,1.15,away-clamp(e*1.6,-.5,.5)*smoothstep(.12,.5,away))); x=mix(x,cWant.x+e*mix(cWant.w,1.5,smoothstep(.2,.8,away)),k); c.y=mix(c.y,clamp(cWant.y*(1.+clamp(.6*up,-.3,.3)-.45*smoothstep(.35,1.,away)),0.,1.),k); }   // its rim is torn by the same noise as every cloud, or it is a disc from orbit
  // A hurricane: a clear eye, a wall round it that opens upwards like a stadium, a thick shield, and bands of towers with dry air between them.
  if(cGyre.x>0.){ vec3 s=cStorm[0].xyz, d=n-s, X=normalize(vec3(s.z,0.,-s.x)), Y=cross(s,X); float r=length(d)/cGyre.y, G=cStorm[1].w; if(r<27.){ float h=atan(dot(d,Y),dot(d,X))-cStorm[1].z+G*2.7*log(r+.35), arm=.5+.5*cos(2.*h+e*1.5), thin=.5+.5*cos(5.*h+1.+e*3.);
    float wall=smoothstep(.90,1.16,r+e*.10), ridge=.5+.5*cos(9.*h-6.*log(r+.35)*G+e*5.), core=1.-smoothstep(4.5,11.,r+e*4.-arm*4.), b=max(smoothstep(.34,.80,arm*.62+thin*.38+e*.75),.85*smoothstep(.62,.95,thin+e*.9))*(1.-.6*smoothstep(12.,25.,r)), a=mix(mix(-.22,1.2,b)+e*1.4,1.6+e*.7,core), t=mix(mix(.16,.78,b)*(.8+.3*ridge),.78+.21*ridge,core)*mix(.50,1.,smoothstep(1.,2.1,r));
    a=mix(-.62+e*1.5+.18*smoothstep(.3,.8,r),a,wall); t=mix(.06,t,wall); float k=cGyre.x*(1.-smoothstep(20.,27.,r)); x=mix(x,a,k); c.y=mix(c.y,clamp(t*(1.+clamp(.35*up,-.2,.2)),0.,1.),k); } }
  return vec2(x>w?x:x<-w?x+w:(x+w)*(x+w)/(4.*w),c.y); }   // what is too fine to see still softens the edge
void main(){ vec3 n; float f;
  if(cWide.z>0.){ vec2 g=(vUv*2.-1.)*cWide.z/cGale.w; n=normalize(cSheet[0].xyz+cSheet[1].xyz*g.x+cSheet[2].xyz*g.y); f=cWide.z*cWide.w; } else { float a=(vUv.x-.5)*6.2831853, b=(.5-vUv.y)*3.14159265; n=vec3(cos(b)*cos(a),sin(b),-cos(b)*sin(a)); f=-cWide.z; }
  o=weatherPut(weather(n,f)); }
)";
    // How dense the cloud is at a place, metres from the eye of the block; heights come from differences.
    static constexpr const char* kBody=R"(
float gGap=0., gTall=1e9, gStep=0., gWisp=1., gIn=0.;   // how far below the last looked-at place the clouds end: empty air is crossed in a few strides, each half of what is left, for the next cloud may be taller; gTall: height of the cloud there
float high(vec3 p){ float a=length(cEye.xyz); return cEye.w+(2.*dot(cEye.xyz,p)+dot(p,p))/(length(cEye.xyz+p)+a); }
#ifdef LIFTS
// Over a wave the layer goes up with the air, less and less the higher over its bottom.
float highIn(vec3 p){ float h=high(p), u=max(h-cDeck.x,0.)/(cDeck.y-cDeck.x); return h-(u<1.?cloudLift(p)*(1.-u)*(1.-u):0.); }
#else
#define highIn high
#endif
float body(vec3 p,float foot,bool fine){ float H=cDeck.y-cDeck.x, a=highIn(p)-cDeck.x, s=cDeck.w;
#ifdef LIFTS
  if(a<=0.&&fine){ gTall=.02*H; gGap=-a*.9+20.; }
#endif
  if(a<=0.||a>=H) return 0.; vec2 w=weatherAt(normalize(cEye.xyz+p),foot); float big=1.-smoothstep(700.*s,2600.*s,foot), bank=1.-smoothstep(800.*s,3000.*s,foot), low=1.-smoothstep(.12,.45,w.y), peak=w.x+.36*bank+.42*mix(.16,.62,low)*(1.-smoothstep(110.*s,500.*s,foot)), most=max(cloudTop(vec2(peak,w.y))*H,peak>0.?170.*s:0.); if(fine){ gTall=max(most,.02*H); gGap=max(a-most,0.); gGap*=mix(.99,.5,smoothstep(80.,500.,gGap)); } if(a>=most) return 0.;
  // Between the sheet and the cells stand banks of clouds, 4 to 30 km wide, with clear air between them (flock); there the cells are now small, now large (wide).
  // Without them all cells were of one size, and from a hundred kilometres up the clouds were an even crumb that looked like a repeated tile.
  // The sheet says how high the cloud grows here; cells of falling size bite into its sides and its top. Two turned
  // lattices of the coarse noise together never repeat; a shallow cloud is made of smaller cells than a tower.
  const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); vec2 e=vec2(0.); vec3 u=vec3(0.); vec2 herd=bank>0.?textureLod(uFluff,M*(p/(130000.*s)+cAt[4].xyz),0.).rg-.5:vec2(0.); float flock=(herd.x*.55+herd.y*.3)*mix(.55,1.3,smoothstep(.25,.8,w.y));
  if(big>0.){ vec4 m=textureLod(uNoise,M*(p/(17300.*s)+cAt[3].xyz),log2(max(foot/(135.*s),1.))), n=textureLod(uNoise,p/(11000.*s)+cAt[0].xyz+(m.agr-.5)*.16,log2(max(foot/(86.*s),1.)));   // one bends the other: cells have straight edges, clouds do not
     u=vec3(n.a,n.r,n.g); float wide=smoothstep(-.22,.22,herd.x-herd.y); e.x=((n.r-.46)*mix(.55,.34,low)*mix(1.35,.25,wide)+(m.r-.46)*mix(.30,.40,low)*mix(.5,1.5,wide)+(m.a-.5)*mix(.60,.30,low)*mix(.6,1.3,wide))*mix(.25,1.1,smoothstep(-.2,.2,herd.y))*big; }
  e.x=min(e.x+flock,.36)*bank;
  if(foot<500.*s){ float pick=smoothstep(.45,.55,u.x), m=0.;   // two lattices in turn: neither is seen long enough to repeat
    if(pick<1.) m+=(1.-pick)*textureLod(uNoise,(p+u*500.*s)/(2300.*s)+cAt[1].xyz,log2(max(foot/(18.*s),1.))).g; if(pick>0.) m+=pick*textureLod(uNoise,M*((p-u.zxy*700.*s)/(3100.*s)+cAt[5].xyz),log2(max(foot/(24.*s),1.))).g;
    float k=1.-smoothstep(110.*s,500.*s,foot); e.x+=(m-.5)*k*mix(.16,.62,low); e.y=(1.-m)*k; }
  float v=w.x+e.x, T=max(cloudTop(vec2(v,w.y))*H,170.*s), q=T-a; if(v<=0.||q<=0.) return 0.;   // the thinnest cloud is sheer, not shallow: a step must not miss it
  if(fine&&foot<34.*s){ float k=textureLod(uNoise,p/(410.*s)+cAt[2].xyz,log2(max(foot/(3.2*s),1.))).g; e.y+=(.5-k)*.5*(1.-smoothstep(9.*s,34.*s,foot)); }
  float bite=min(900.*s,T*.55); q-=max(e.y,0.)*bite*(1.-.5*a/T)*(1.-smoothstep(bite,bite*3.,q)); if(q<=0.) return 0.;
  return smoothstep(0.,mix(.10,.28,a/T)*min(T,3500.*s),q)*smoothstep(0.,min(T*.2,220.*s),a-max(u.y-.35,0.)*min(T*.35,900.*s))*cloudDepth(vec2(v,w.y))/max(T,300.*s)*1.25; }
)";
    // What the march asks of a planet with one layer: places from the eye in metres, heights from differences.
    static constexpr const char* kHooks=R"(
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(uDepth,0)), q=uv*n-.5, b=floor(q); q-=b; ivec2 i=ivec2(b), e=ivec2(n)-1; float A=1.-texelFetch(uDepth,clamp(i,ivec2(0),e),0).r, B=1.-texelFetch(uDepth,clamp(i+ivec2(1,0),ivec2(0),e),0).r, C=1.-texelFetch(uDepth,clamp(i+ivec2(0,1),ivec2(0),e),0).r, D=1.-texelFetch(uDepth,clamp(i+1,ivec2(0),e),0).r;
  float z=max(max(A,B),max(C,D)); z=min(min(A,B),min(C,D))<z*.8?z:mix(mix(A,B,q.x),mix(C,D,q.x),q.y); return groundEnd(z,d); }
bool volumeSpan(vec3 d,float end,out vec2 s){ vec2 a=hit(cEye.xyz,d,cGale.w+cDeck.y), b=hit(cEye.xyz,d,cGale.w+cDeck.x); s=vec2(0.); if(a.y<=0.) return false; s=vec2(max(a.x,0.),a.y); float m=-dot(cEye.xyz,d), low=length(cEye.xyz+d*m)-cGale.w-cDeck.x;
  if(low<=0.){ if(cEye.w>cDeck.x){ if(b.x>0.&&b.x<1e29) s.y=b.x; } else s.x=b.y; }
  else if(m>0.&&cEye.w>cDeck.x) s.y=mix(m,s.y,min(low/2000.,1.));   // past the edge of the bottom the way grows little by little: at once it would lengthen every step and draw a line over the clouds
  s.y=min(min(s.y,s.x+5e5),end); if(s.y<=s.x) return false;
  vec3 e=normalize(cEye.xyz); weatherFrom(e); vec2 w=weatherAt(e,300.); gIn=1.-smoothstep(200.,900.,cEye.w-cDeck.x-cloudTop(w+vec2(.3,.05))*(cDeck.y-cDeck.x));   // is the eye among the clouds
  weatherFrom(normalize(cEye.xyz+d*s.x)); return true; }
float volumeStep(vec3 p,float t,float foot,float last){ float h=cDeck.y-cDeck.x, f=clamp(t*.018,h*.003,h*.03); float g=max(gTall*mix(.045,.16,clamp(gTall*.2/foot,0.,1.)),h*.003), j=mix(.6,.85,clamp(foot/300.,0.,1.))+mix(.8,.3,clamp(foot/300.,0.,1.))*fract(volumeGrain()*4.+uJit*7.+(gStep+=.618034)); return last>1e-8?min(min(max(f,foot),g),1./last)*j:max(min(max(f*2.6,min(h*.05,t*.10+h*.006)),g*1.5)*j,gGap); }   // uneven steps: even ones draw contour lines
// A drop throws most light forwards, so a sheet hides less than its optical depth says: seen whole, from afar, it
// counts as about a seventh of itself (1-g). Up close the edge of a single cloud is as sharp as its drops make it.
vec4 volumeMatter(vec3 p,float foot){ float b=body(p,foot,true); if(b<=0.) return vec4(1.,1.,1.,0.);
  // Around an eye among them the clouds thin and break into wisps: the way through has something to see. From above nothing parts.
  float t=length(p); gWisp=1.; if(t<2500.&&gIn>0.){ float s=cDeck.w, m=textureLod(uNoise,p/(2300.*s)+cAt[1].xyz,0.).g*.6+textureLod(uNoise,p/(410.*s)+cAt[2].xyz,0.).b*.4; float a=smoothstep(.30,.62,m), k=max(smoothstep(400.,2500.,t),1.-gIn); b*=mix(.08+1.1*a,1.,k); gWisp=mix(.62+.62*a,1.,k*k); }
  return vec4(cDust.rgb,b*mix(1.,.14,smoothstep(150.,2500.,foot))); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 w=cEye.xyz+p, S=cMore.xyz; float r=length(w), mu=dot(w,S)/r, day=smoothstep(-.13,-.02,mu), hf=clamp((highIn(p)-cDeck.x)/(cDeck.y-cDeck.x)*1.6,0.,1.); 
#ifdef SUNS
  airUp=w/r;
#define airSun airClose
#endif
  vec3 L=airSky(mu)*.1013*(.22+.55*hf); if(aTorch.x>0.) L+=aTorch.rgb*torchBeam(p)*.16;
#ifdef SUNS
  for(int i=0;i<SUNS;i++) if(airApart(i)){ vec3 way=aMore[i].xyz, l=moreSun(i,r,dot(airUp,way)); if(dot(l,vec3(1.))<=.01*day*dot(aSun.rgb,vec3(1.))) continue;
    float od=0., t=0., h=max((cDeck.y-cDeck.x)*.02,foot*.4); for(int k=0;k<4;k++){ od+=body(p+way*(t+h*.5),max(foot,h*(k<2?.35:1.3)),false)*h; if(od>30.) break; t+=h; h*=2.8; } L+=airWarm(l)*(volumeMany(od,dot(d,way))+.05*smoothstep(6.,30.,od)/(1.+.03*od)); }
#endif
  if(day<=0.) return L; vec3 top=max(aSun.rgb,vec3(1e-6)), sun=airSun(r,mu)/top; sun=mix(vec3(dot(sun,vec3(.3,.5,.2))),sun,.62); float od=0., t=0., h=max((cDeck.y-cDeck.x)*.009,foot*.4); for(int k=0;k<5;k++){ od+=body(p+S*(t+h*.5),max(foot,h*(k<3?.35:1.3)),false)*h; if(od>30.) break; t+=h; h*=2.6; }
  L+=top*sun*day*(volumeMany(od,dot(d,S))+.05*smoothstep(6.,30.,od)/(1.+.03*od)); return L*gWisp*(1.+.22*(gWisp==1.?0.:dot(d,w)/r)); }
#undef airSun
vec3 volumeGlow(vec3 p,vec4 m){ if(cFlash.w<=0.) return vec3(0.); float q=length(p-cFlash.xyz); return vec3(.70,.80,1.)*cFlash.w*exp(-q/2600.)/(1.+q*q/1.1e6); }
)";
    // One ray of the star through all of the clouds: what goes on as a ray, and what gets through scattered, falling as in the two streams of a
    // cloud that swallows nothing. The clouds are drawn thinner than real ones of their size (a small cumulus has a depth of ten and more), so
    // both count more of it than the theory would. b, a: how high the shading cloud stands and how thick it is, shares of the layer.
    static constexpr const char* kRoof=R"(
layout(std140) uniform U0 { vec4 mX,mY,mS,mHow; };
in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 S=mS.xyz, q=mX.xyz*(vUv.x*2.-1.)+mY.xyz*(vUv.y*2.-1.), w=cEye.xyz+q; o=vec4(1.,0.,0.,1.); vec2 low=hit(w,S,cGale.w+cDeck.x), top=hit(w,S,cGale.w+cDeck.y); if(top.y<top.x) return;
  float a=low.y>low.x?low.y:-dot(w,S), b=min(top.y,a+4e5), od=0., m=0., mm=0.; if(b<=a) return; weatherFrom(normalize(w+S*(a+b)*.5));
  // Most clouds are shallow and stand at the bottom of the layer: the steps are short there, else small ones threw no shade.
  for(int i=0;i<LOOKS;i++){ float u=float(i)/float(LOOKS), v=float(i+1)/float(LOOKS); u=u*u*sqrt(u); v=v*v*sqrt(v); float dt=(b-a)*(v-u); vec3 p=q+S*(a+(b-a)*(u+v)*.5); float e=body(p,max(mHow.x*.4,dt*.2),false)*dt; if(e>0.){ float h=(high(p)-cDeck.x)/(cDeck.y-cDeck.x); od+=e; m+=e*h; mm+=e*h*h; } }
  if(od<=0.) return; m/=od; mm=sqrt(max(mm/od-m*m,0.)); float ray=exp(-3.5*od), all=max(1./(1.+.9*od),.16); o=vec4(ray,max(all-ray,0.),m,mm*1.7+.01); }
)";
    // Shafts of light. The air drawn everywhere else is that of an open sky: here its glow is taken back where a cloud stands before the star. Under
    // clouds the air is moist and drops swell in it: a thin haze up to their lower side, thicker the cloudier the climate, shows the light that
    // comes through. more: ends of two slabs and the farthest look.
    static constexpr const char* kRays=R"(
uniform highp sampler2D tex0; uniform sampler2D tex1,tex2,tex3; layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2;
vec4 slab(vec3 d,float a,float b,int n,float jit,float cT,float cA,float wet){ if(b<=a) return vec4(0.); vec3 eye=cEye.xyz, L=vec3(0.), H=vec3(0.), D=vec3(0.); float T=1., A=0., c=dot(d,aTo.xyz), pr=airPhR(c); vec3 pm=aSun.w>0.?airPhD(c):vec3(airPhM(c)), Ta=vec3(1.);
  for(int i=0;i<n;i++){ float u0=float(i)/float(n), u1=float(i+1)/float(n), t=mix(a,b,mix(u0,u1,jit)), dt=(b-a)/float(n); vec3 p=d*t; float r=length(eye+p), h=r-aSize.x, mu=dot(eye+p,aTo.xyz)/r, C=mix(1.,cA,smoothstep(.9,1.1,t/cT)); vec2 roof=cloudOpen(p);      // the rays go on, and what the clouds scatter comes from all their underside
    vec3 q=airDens(h), sun=airTrans(r,mu), own=(aRay.rgb*q.x*pr+aHaze.rgb*q.y*pm)*sun, grey=mix(vec3(dot(sun,vec3(.3,.5,.2))),sun,.4), soft=(aRay.rgb*q.x+aHaze.rgb*q.y)*grey*.08*roof.y, many=(aRay.rgb*q.x+aHaze.rgb*q.y)*airMulti(r,mu); float k=wet/(1.+t/12e3)*(1.-smoothstep(.9,2.6,h/cDeck.x)), st=exp(-k*dt); vec3 ex=aRay.rgb*q.x+aLost.rgb*q.y+aOzone.rgb*q.z, one=C*Ta*(1.-exp(-ex*dt))/max(ex,vec3(1e-12));
    D+=one*(own*(roof.x-1.)+soft+many*(min(roof.x+roof.y,1.)-1.)*.4); L+=C*T*(1.-st)*(pm*roof.x*sun+.08*roof.y*grey+airMulti(r,mu)*min(roof.x+roof.y+.2,1.)); H+=one*(own+many); A+=C*T*(1.-st); T*=st; Ta*=exp(-ex*dt); }
  L=(L+max(D,-.65*H)*(1.-A))*aSun.rgb*aOzone.w;      // the haze lies over what the air has lost too
  return any(isnan(L))||any(isinf(L))?vec4(0.):vec4(L,A); }
void main(){ vec3 d=lensRay(vUv), eye=cEye.xyz; float end=min(groundEnd(1.-textureLod(tex0,vUv,0.).r,d),uMore.z); vec2 h=hit(eye,d,cGale.w+cDeck.y); o0=o1=o2=vec4(0.); if(h.y<=0.||h.x>=end) return; float a=max(h.x,0.), b=min(h.y,end);
  vec2 g=hit(eye,d,cGale.w); if(cEye.w>0.&&g.x>0.&&g.x<1e29) b=min(b,g.x*1.02); vec3 n=normalize(eye); ivec2 i=ivec2(gl_FragCoord.xy)&3; float jit=(float(((i.x^i.y)&1)*8+(i.y&1)*4+(((i.x^i.y)>>1)&1)*2+((i.y>>1)&1))+.5)/16.;
  float cT=farGet(textureLod(tex2,vUv,0.).xy), cA=textureLod(tex1,vUv,0.).a; if(cT<=0.){ cT=1e30; cA=1.; } float wet=5e-5*smoothstep(.10,.40,textureLod(tex3,mapUv(n),5.).r)*min(aRay.y/13.5e-6,1.5);
  float open=0.; for(int k=0;k<8;k++){ float w=float(k)*2.39996; vec3 x=normalize(aRoofX.xyz), y=normalize(aRoofY.xyz); open+=cloudOpen((x*cos(w)+y*sin(w))*4e3*sqrt(float(k)+.5)-n*max(cEye.w,0.)).x*.125; } wet*=smoothstep(.01,.22,1.-open)*(1.-cDust.w);      // under an open sky the air is dry
  o0=slab(d,a,min(b,uMore.x),5,jit,cT,cA,wet); o1=slab(d,max(a,uMore.x),min(b,uMore.y),8,jit,cT,cA,wet); o2=slab(d,max(a,uMore.y),b,12,jit,cT,cA,wet); }
)";
    // How far a point of the small picture looks, for its neighbours to agree on.
    static constexpr const char* kCalm=R"(
uniform sampler2D tex0,tex1,tex2; uniform highp sampler2D tex3; layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2;
float looks(ivec2 i,ivec2 z){ return 1.-textureLod(tex3,(vec2(i)+.5)/vec2(z),0.).r; }
void main(){ ivec2 z=textureSize(tex0,0), i=ivec2(gl_FragCoord.xy); float e=looks(i,z), w=0.; o0=o1=o2=vec4(0.);
  for(int y=-2;y<2;y++) for(int x=-2;x<2;x++){ ivec2 j=clamp(i+ivec2(x,y),ivec2(0),z-1); float b=looks(j,z), k=abs(e-b)<=.12*max(e,b)?1.:.002; o0+=texelFetch(tex0,j,0)*k; o1+=texelFetch(tex1,j,0)*k; o2+=texelFetch(tex2,j,0)*k; w+=k; }
  o0/=w; o1/=w; o2/=w; }
)";
    static constexpr const char* kShine=R"(
uniform sampler2D tex0; uniform highp sampler2D tex1; layout(location=0) out vec4 o;
void main(){ vec2 z=vec2(textureSize(tex0,0)), q=vUv*z-.5, b=floor(q); q-=b; float e=1., w=0.; vec4 c=vec4(0.);
  { vec2 y=vec2(textureSize(tex1,0)); ivec2 i=ivec2(floor(vUv*y-.5)), m=ivec2(y)-1; for(int k=0;k<4;k++) e=min(e,1.-texelFetch(tex1,clamp(i+ivec2(k&1,k>>1),ivec2(0),m),0).r); }      // the farthest: what is nearer hides the slab by its own depth
  for(int k=0;k<4;k++){ ivec2 s=ivec2(k&1,k>>1), i=clamp(ivec2(b)+s,ivec2(0),ivec2(z)-1); vec2 m=mix(1.-q,q,vec2(s)); float l=1.-textureLod(tex1,(vec2(i)+.5)/z,0.).r, a=m.x*m.y*(abs(e-l)<=.12*max(e,l)?1.:.002)+1e-6; c+=texelFetch(tex0,i,0)*a; w+=a; }
  if(w<.01) for(int y=-2;y<4;y++) for(int x=-2;x<4;x++){ ivec2 i=clamp(ivec2(b)+ivec2(x,y),ivec2(0),ivec2(z)-1); vec2 r=vec2(x,y)-q; float l=1.-textureLod(tex1,(vec2(i)+.5)/z,0.).r, a=abs(e-l)<=.12*max(e,l)?exp(-.7*dot(r,r)):0.; c+=texelFetch(tex0,i,0)*a; w+=a; }
  c/=w; vec3 d=lensRay(vUv); float along=lensAlong(d);
  // uMore: from where to where this slab goes, or a part of the nearest one, and the end of that one.
  float far=lensFar(e,along), x=stands(d,along), end=uMore.x<uMore.z?min(far,uMore.z):min(far,uMore.y), top=uMore.x<uMore.z?end:end-uMore.x; if(top<=0.) discard;
  float to=min(end,uMore.y); if(x>0.&&x<far*.97) to=min(to,x); if(to<=uMore.x) discard; c*=(to-uMore.x)/top;
  if(c.a<1e-5&&all(lessThan(abs(c.rgb),vec3(1e-6)))) discard;
#if AIVERSE_HDR
  o=c;      // below 0 where the air loses light
#else
  o=vec4(rtsEncodeScene(max(c.rgb,vec3(0.))),c.a);
#endif
  gl_FragDepth=uMore.x<=0.?0.:lensDepth(uMore.x,along); }
)";
    // The same clouds as one sheet in the middle of the layer, for a phone: what the weather says about a place, lit by the star; where they rise
    // towards it they are bright, behind a higher neighbour they lie in its shade.
    static constexpr const char* kFlatNames="uniform sampler2D tex0,tex1,tex2;\n#define uNear tex0\n#define uWorld tex1\n";
    static constexpr const char* kFlat=R"(
layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), eye=cEye.xyz, S=cMore.xyz; float along=lensAlong(d), rc=length(eye), back=1.-textureLod(tex2,vUv,0.).r, R=cGale.w+mix(cDeck.x,cDeck.y,.4); vec2 h=hit(eye,d,R); float t=rc>R?h.x:h.y; if(t<=0.||t>1e29||groundEnd(back,d)<t*.97-3e4) discard;
  vec3 p=eye+d*t, n=p/R; weatherFrom(n); float foot=t*uMore.x, mu=dot(n,S), c=max(abs(dot(d,n)),.12); vec2 w=weatherAt(n,foot); float od=cloudDepth(w); if(od<.02) discard;
  vec2 v=weatherAt(n+(S-n*mu)*max(foot*1.5,9e3)/R,foot); float rise=cloudTop(w)-cloudTop(v), T=exp(-od*.13/c), day=smoothstep(-.13,-.02,mu), a=1.-T;
  vec3 more=vec3(0.);
#ifdef SUNS
  airUp=n; for(int i=0;i<SUNS;i++) if(airApart(i)) more+=airWarm(moreSun(i,R,dot(n,aMore[i].xyz)))*volumeMany(min(od,30.)*.16,dot(d,aMore[i].xyz));
#define airSun airClose
#endif
  vec3 top=max(aSun.rgb,vec3(1e-6)), sun=airSun(R,mu)/top; sun=mix(vec3(dot(sun,vec3(.3,.5,.2))),sun,.62);
#undef airSun
  vec3 L=(airSky(mu)*.1013*.6+more+top*sun*day*volumeMany(min(od,30.)*.16+max(-rise,0.)*14.*(1.-.6*max(mu,0.)),dot(d,S)))*(1.+.8*clamp(rise,0.,.4))*cDust.rgb*a, hazeL, hazeT;
#ifdef SUNS
  airUp=vec3(0.);
#endif
  airHaze(d,t,hazeL,hazeT);
  L=L*hazeT*mix(.62,.50,smoothstep(2e4,2e5,rc-cGale.w))+hazeL*a; if(cMore.w>0.){ float k=mix(1.,smoothstep(2.,3.,cEye.w/aSize.z),cMore.w); L*=k; a*=k; if(a<=0.) discard; } gl_FragDepth=lensDepth(t*.97,along); o=vec4(rtsEncodeScene(L),a); }
)";
    // Into the picture: the march, the cirrus above it and the air in front, over what is drawn already with its own air.
    static constexpr const char* kPlace=R"(
uniform sampler2D tex0,tex1,tex2,tex3; uniform highp sampler3D tex4; layout(location=0) out vec4 o;
// The depth is at half the size: beside a ridge a pixel of the sky would find the ground there and no cloud, a bright rim. So an edge
// is drawn twice: first (uMore.y) what is seen past it, at a depth behind it, then what stands before it. x: the farthest of the four, y: the nearest.
vec2 around(){ vec2 z=vec2(textureSize(tex2,0)); ivec2 i=ivec2(floor(vUv*z-.5)), e=ivec2(z)-1; vec2 r=vec2(1.,0.); for(int k=0;k<4;k++){ float b=1.-texelFetch(tex2,clamp(i+ivec2(k&1,k>>1),ivec2(0),e),0).r; r=vec2(min(r.x,b),max(r.y,b)); } return r; }
// Beside an edge the march may have looked past it at every point near by: its cloud then lies behind this ground and is none before it, else it would lie on the crest as a pale band with steps. A far ridge
// may well stand in a cloud, and that band is what is known of it: without it the ridge would get a dark rim.
vec4 before(float end,out float t){ vec4 c=volumeAt(tex0,tex1,vUv,end,t); float k=t>0.?max(smoothstep(1.3,1.05,t/end),smoothstep(600.,2500.,end)):1.; if(k<=0.) t=-1.; return vec4(c.rgb*k,mix(1.,c.a,k)); }
#ifndef BARE
// Fibres of the ice clouds from near below: 46, 14 and 4 km, drawn out along one way and bent by a wider noise. Without them the veil over the eye is a blurred picture.
float fibre(vec3 q,float near){ const vec3 A=vec3(.36,.17,.917); q+=(textureLod(tex4,q/1.7e5,max(log2(near/1.7e5)+.5,0.)).rgb-.5)*3.2e4; q-=A*dot(q,A)*.86;
  return (textureLod(tex4,q/4.6e4,max(log2(near/4.6e4)+.5,0.)).g-.5)+(textureLod(tex4,q.yzx/1.4e4,max(log2(near/1.4e4)+.5,0.)).g-.5)*.65+(textureLod(tex4,q.zxy/4.1e3,max(log2(near/4.1e3)+.5,0.)).g-.5)*.4; }
#endif
void main(){ vec3 d=lensRay(vUv), eye=cEye.xyz, S=cMore.xyz; float along=lensAlong(d), rc=length(eye), end; vec2 back=around(); bool edge=back.x<back.y*.7, past=uMore.y>0.; if(past&&!edge) discard; end=groundEnd(edge&&!past?back.y:back.x,d);
  float t; vec4 c=past?volumeAt(tex0,tex1,vUv,end,t):before(end,t);
  if(past){ float s, n=groundEnd(back.y,d); vec4 k=before(n,s); c=vec4(max(c.rgb-k.rgb,0.)/max(k.a,.02),min(c.a/max(k.a,.02),1.)); if(t>0.) t=max(t,n*1.03); } vec3 L=c.rgb; float T=c.a;
  if(cGone.w>0.){ float m=-dot(eye,d), k=m>0.?clamp((cGale.w+cDeck.y-length(eye+d*m))/(m*uMore.x)+.5,0.,1.):1.; L*=k; T=mix(1.,T,k); }   // at the limb a point of the march is wider than the layer, and one of the depth wider than the picture's: beside the disc it told of ground, and the limb went in steps
#ifndef BARE
  float R=cGale.w+cDeck.y*1.55; vec2 h=hit(eye,d,R); float tt=h.x>0.&&h.x<1e29?h.x:h.y; if(tt>0.&&tt<end&&h.y>0.){ vec3 p=eye+d*tt, n=normalize(p); float mu=dot(n,S), l5=5., fine=tt*uMore.x/max(abs(dot(d,n)),.25), l0=clamp(log2(fine*float(textureSize(tex3,0).x)/(6.2831853*R)),0.,l5), near=float(textureSize(tex4,0).x)*fine, ci=textureLod(tex3,mapUv(n),l5).g, e=0., relief=0.; vec4 turn=stormy(n), m=vec4(cBlow.zw*(1.-turn.w),cBlow.zw*turn.w);
    for(int j=0;j<4;j++) if(nth(m,j)>.01){ int k=j&1; vec3 v=belt(j<2?n:turn.xyz,nth(cBlow,k)*1.2), q=v*R+float(k)*vec3(4.1e5,0.,2.3e5); ci+=nth(m,j)*(textureLod(tex3,mapUv(v),l0).g-textureLod(tex3,mapUv(v),l5).g); if(fine<4000.&&rc<R){ float g=nth(m,j)*fibre(q,near); e+=g; relief+=g; } e+=nth(m,j)*(textureLod(tex4,q*vec3(1.,2.5,1.)/9e5,max(log2(near*2.5/9e5)+.5,0.)).g*.7+textureLod(tex4,q.yzx*vec3(1.,1.,3.)/2.7e5,max(log2(near*3./2.7e5)+.5,0.)).g*.5-.6); } e=.6+e/length(m);
    ci=smoothstep(0.,5000.,R-length(eye-d*dot(eye,d)))*smoothstep(.12,1.1,ci*(.35+1.1*e))*min(1.,.35/max(abs(dot(d,n)),.2)+.4); float a=ci*(.42+.2*clamp(relief,-1.,1.));
#ifdef SUNS
    airUp=n; vec3 l=airClose(R,mu)*smoothstep(-.1,0.,mu)*.20; for(int i=0;i<SUNS;i++) if(airApart(i)) l+=moreSun(i,R,dot(n,aMore[i].xyz))*.20; airUp=vec3(0.);
#else
    vec3 l=airSun(R,mu)*smoothstep(-.1,0.,mu)*.20*(1.+clamp(relief,-.5,.8));
#endif
    // Under a low star the high veils glow: threads of ice drawn out along its light, which run together towards it like the ribs of a fan.
    vec3 up=eye/rc; float se=dot(up,S), dusk=rc<R?smoothstep(.34,.06,se)*smoothstep(-.17,-.05,se):0.;
    if(dusk>0.){ vec3 A=normalize(S-up*se), q=d*tt; q-=A*dot(q,A)*.86; q/=130000.; vec3 w=textureLod(tex4,q*1.+cAt[4].xyz,1.).rgg-.5; float n1=textureLod(tex4,q*3.+cAt[4].xyz*3.+w*.35,0.).g, n2=textureLod(tex4,q*9.+cAt[4].xyz*9.+w*.9,0.).g, cs=dot(d,S), near1=max(cs,0.);
      // Near by the threads fray, thick and thin ones, brighter towards the light.
      vec3 q3=q*31.+cAt[4].xyz*31.+w*2.6; float l3=max(log2(near/4200.)+.5,0.), n3=textureLod(tex4,q3,l3).g-.5, n4=textureLod(tex4,q3.zxy*3.3+n3*.5,l3+1.72).g-.5, n5=n3-textureLod(tex4,q3+vec3(.09,.05,-.07),l3).g+.5, s0=n1*.62+n2*.38+w.y*.5; s0+=.45*(n3+n4*.7);
      float v=smoothstep(.36,.74,s0), b=dusk*(.03+.42*v)*smoothstep(.01,.12,dot(d,up)+.02)*(1.-.75*pow(near1,1500.)); vec3 glow=(1.+clamp(2.2*(n5+n4*.7),-.6,1.2)*v)*airSun(cGale.w+cDeck.x*2.,mu-.012)*smoothstep(-.12,-.02,mu)*(.10+.22*pow(near1,5.)+.35*pow(near1,40.));      // the rays that reach them have gone low through the air: red
      l=(l*a+glow*b)/max(a+b,1e-4); a=1.-(1.-a)*(1.-b); }
    float w0=rc>R?a:a*T, w1=t>0.?(rc>R?1.-a:1.)*(1.-T):0.; if(a>0.) t=w0+w1>1e-5?(tt*w0+t*w1)/(w0+w1):tt; if(rc>R) L=l*a+L*(1.-a); else L+=T*l*a; T*=1.-a; }
#endif
  if(cMore.w>0.){ float k=mix(1.,smoothstep(2.,3.,cEye.w/aSize.z),cMore.w); L*=k; T=mix(1.,T,k); }      // deep in the air the clouds go over into its own light
  if(T>.9995) discard; if(t<=0.) t=min(end,max(-dot(eye,d),3e4));
  vec3 hazeL, hazeT; airHaze(d,t,hazeL,hazeT);
  // Of a planet in a thick white air only faint streaks tell that its sky moves: drawn, leaning back from the equator like those of Venus.
#ifdef BARE
  float R=cGale.w+cDeck.y*1.55; vec2 h=hit(eye,d,R);
#endif
  if(cMore.w>0.&&h.x>0.&&h.x<1e29){ vec3 n=normalize(eye+d*h.x); float v=0.; for(int k=0;k<2;k++){ vec3 q=belt(n,nth(cBlow,k)); float a=sign(cGale.x)*1.4*abs(n.y), c=cos(a), s=sin(a); q=vec3(q.x*c+q.z*s,q.y,q.z*c-q.x*s); v+=(textureLod(tex4,q*vec3(.22,.75,.22)+float(k)*.37,0.).g-.5+(textureLod(tex4,q*vec3(.6,2.4,.6)+float(k)*.21,1.).g-.5)*.4)*nth(cBlow,2+k); }
    hazeL*=1.-cMore.w*vec3(.10,.16,.30)*smoothstep(-.10,.30,v)*smoothstep(0.,2e5,rc-R); }
  L=L*hazeT*mix(.62,.50,smoothstep(2e4,2e5,rc-cGale.w))+hazeL*(1.-T);
  // The ground of the next pixel may be nearer, much so from afar or along a slope: the clouds must not sink into it, or what lies on a slope is cut in squares, others in every frame.
  float near0=groundEnd(back.y,d); t=past?max(min(t,end*.97),near0*1.03):min(t,near0*.97); gl_FragDepth=lensDepth(t*(cGone.w>0.?.97:1.),along);
  o=vec4(rtsEncodeScene(L),1.-T); }
)";
};

} // namespace genesis::world
