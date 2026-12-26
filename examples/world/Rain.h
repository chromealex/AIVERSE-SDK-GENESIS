#pragma once
// The weather one stands in: drops and flakes round the eye, their splashes, curtains of rain under far clouds, a rainbow in them, water on the ground, lightning,
// columns of dust on Mars. What the weather is comes from planet/Weather.h; the clouds it falls from are those of Clouds.h; fog and the haze of the rain
// are a part of the air (airMist() of CloudAir.h), so everything that has air has them. docs/weather.md
#include "Air.h"
#include "Clouds.h"
#include "Puddles.h"
#include "Stood.h"
#include "DustWall.h"
#include "Thunder.h"
#include "Twister.h"
#include "Vortex.h"
#include "../planet/Weather.h"
#include "../planet/Splash.h"
#include "../planet/Wetness.h"
#include "Rocks.h"
#include <functional>

namespace genesis::world {

struct RainQuality {
    int close=3000, wide=8000, splashes=224, steps=10, funnel=72, veils=14;      // drops in the small and the large box, splashes, steps to the far curtains through a tornado, through the veils under a layer
    static RainQuality phone() { return {700,1300,96,5,34,7}; }
};

class Rain final : public Layer {
public:
    struct Hooks {
        std::function<void(gfx::Device&, const Frame&)> bind;           // airGlsl(0) in the axes of the scene
        std::function<double(int, Vec)> floor;                          // height of what one stands on, the sea included, m
        const Clouds* clouds=nullptr;
        Stood* stood=nullptr;                                           // where the ground is what one sees, for the shine of its water; none on phones
        Puddles::Land land;                                             // the bare land, for its puddles
        std::function<bool(int, Vec, double&)> drawn;                   // the ground as it stands in the picture, m: drops land on it
        std::function<void(int, Vec, double, std::vector<Boulder>&)> stones;      // those round a place, so many metres
    };
    /// What the host knows of the place under the eye.
    struct Place {
        int body=-1; Vec dir{0,1,0}; double high=0, ground=0;           // of the eye over the radius and over the ground, m
        double groundC=15, fogged=0, ls=0, radius=1; bool out=false;    // out: under water, inside a moon, in another age: no weather
        planet::Said said;                                              // the hour by the model of the planet (planet/Hourly.h)
        planet::Wetness::Moment when; const planet::Wetness::Air* air=nullptr; planet::Wetness::Before before;      // the air at the ground now and some hours ago; air null: nobody knows it, and only the ground gets wet
        double front=1, within=0, lit=1, wall=0;                        // a storm with a place of its own (DustWall.h): share of its dust here, metres behind its edge, what it leaves of the sun, its height
    };
    Rain(Hooks h, RainQuality q={}) : hooks_(std::move(h)), quality_(q) {}
    const char* name() const override { return "weather"; }
    int host() const override { return body_; }

    planet::Clime clime; planet::Weather now; planet::Soaked soaked; planet::Wetness wetness; planet::Wish wish=planet::Wish::Real;
    double gathered=0;          // share of the fog that lies in banks between slopes instead (Mist.h)
    double haze=1;              // Mars: how many times the dust is thicker than on the clearest days
    /// The last strike of lightning: metres to it, seconds since it; below 0: none yet.
    double strikeAway() const { return strike_.away>0 ? strike_.heard : -1; }
    /// Metres to a tornado, below 0: there is none.
    double twisterAway() const { return vortex_.grown()>.02 ? twisterAway_ : -1; }
    /// For the ear, in the axes of the body, m from the eye: the nearest piece of the last lightning, the foot of the tornado.
    Vec strikeWay() const { return (turnE_*std::sin(strike_.heading)-turnS_*std::cos(strike_.heading))*strike_.heard; }
    Vec twisterWay() const { return standE_*(vortex_.east()-eyeEast_)+standS_*(vortex_.south()-eyeSouth_); }
    double strikeAge() const { return strike_.away>0 ? strike_.age : -1; }

    /// The cloud over the eye as the page read it back: amount and height of the top as in the sheets, and how hard it rains anywhere within sixty kilometres.
    void above(double amount, double top, double about) { amount_=amount; top_=top; about_=about; known_=0; }
    /// The clouds overhead are still those last seen: for checks that let time pass without pictures.
    void known() { known_=0; }

    /// Once a frame, before the air of the body is made ready. True: the picture must go on.
    bool step(const Place& p, const planet::Clime& c, double dt) {
        using R_=planet::WeatherRules; if (p.body!=body_) { body_=p.body; now={}; soaked={}; wetness.clear(); strike_={}; storm_.clear(); vortex_.clear(); amount_=-9; about_=0; wish=planet::Wish::Real; haze=1; }
        clime=c; place_=p; time_+=dt; drift_+=now.wind*3*dt; drift_-=512e3*std::floor(drift_/512e3); if ((known_+=dt)>4) { amount_=-9; about_=0; }
        const auto* sky=hooks_.clouds ? hooks_.clouds->sky(p.body) : nullptr; base_=sky ? sky->baseM : 1e9;
        auto said=p.said; if (sky) said.topM=std::max(0.,sky->baseM+top_*(sky->topM-sky->baseM)-(p.high-p.ground));
        auto w=planet::WeatherRules::at(c,wish,amount_,top_,p.groundC,p.fogged,p.ls,p.front,said);
        // Titan has no clouds of its own in the scene: its haze is the cloud.
        const double low=1-planet::WeatherRules::ramp(sky ? base_ : 2e4,sky ? base_+1500 : 3e4,p.high), near_=1-planet::WeatherRules::ramp(4e3,9e3,p.ground);
        w.fall*=low; w.storm*=near_; planet::shower(c,wish,p.high,w); veiled_=!p.out && c.showers.any() && w.cover>0 && (c.showers.virga() || w.fall>0);
        if (p.out) w=planet::Weather{};
        // The wind of a hurricane and of a tornado is that of PHYSIS (Vortex.h). A chosen tornado comes once its cloud is there; when water has killed it, another one follows.
        double eye=0; const double off=hooks_.clouds ? hooks_.clouds->gyre(p.body,p.dir,eye) : -1; if (off>=0 && near_>0) w.wind=std::max(w.wind,vortex::hurricane(off,0,eye,p.dir.y>=0).speed()*near_);
        twists_=wish==planet::Wish::Tornado && now.cover>.7 && !p.out; if (!twists_) vortex_.end(); pause_=std::max(0.,pause_-dt);
        if (vortex_.on()) { if (!vortex_.step(dt)) pause_=5; else w.wind=std::max(w.wind,vortex_.wind(eyeEast_,2,eyeSouth_).speed()*near_); }
        const double k=1-std::exp(-dt/1.4), far=c.mars ? planet::WeatherRules::marsHaze(p.ls)/planet::WeatherRules::marsHaze(90) : 1;
        const auto go=[&](double& a, double b) { a+=(b-a)*k; if (std::fabs(a-b)<.0015) a=b; };
        const double was=now.fall+now.fog+now.dust;
        if (c.showers.virga()) now.fall=w.fall; else go(now.fall,w.fall);       // where it ends in the air, it ends with the height
        go(now.fog,w.fog); go(now.dust,w.dust); go(now.storm,w.storm); go(now.snow,w.snow); go(now.wind,w.wind); go(now.cover,w.cover); now.speed=w.speed>0 ? w.speed : now.speed; now.sizeMm=w.sizeMm; now.mmh=c.showers.virga() ? 0 : planet::WeatherRules::rate(c,now.fall);
        haze+=((c.mars ? std::lerp(far,planet::WeatherRules::kMarsStorm/planet::WeatherRules::marsHaze(90),w.dust) : 1)-haze)*(1-std::exp(-dt/2.5));
        bool drying=false;
        if (p.air && !p.out && c.kind==planet::Clime::Water) { auto a=*p.air; a.rainMmh=now.mmh*(1-now.snow); a.windMps=now.wind; a.cover=std::clamp(now.cover,0.,1.); a.fogG=now.fog>0 ? std::pow(R_::thickFog(now.fog)*1000/144.7,1/.88) : 0; drying=wetness.step(p.body,p.dir,p.radius,p.when,dt,a,p.before); drying|=soaked.step(now,dt,wetness.soil()); }
        else { wetness.clear(); drying=c.showers.virga() ? false : soaked.step(now,dt); }
        thunder(dt);
        return drying || puddles_.busy() && soaked.wet>.01 && puddled_ || now.fall>0 || strike_.age<.8 || now.dust>0 || devils() || vortex_.on() || twists_ || std::fabs(was-now.fall-now.fog-now.dust)>1e-4 || now.storm>.05;
    }
    /// Quiet enough for the frames before to count in full.
    bool still() const { return now.fall<.01 && strike_.age>1 && now.dust<.01 && !vortex_.on(); }

    /// The eye does not make up for all of it: under a storm it is darker than before.
    double dull() const { return clime.mars ? std::lerp(1.,.45,now.dust) : (1-.22*std::max(now.fall,now.storm)-.12*now.dust)*(1-.35*gloom()); }
    /// 0..1: how dark it is under the dust of a storm, a kilometre behind its edge.
    double gloom() const { return place_.wall>0 ? now.dust*planet::WeatherRules::ramp(0,1000,place_.within) : 0; }
    /// For the block of the air of the body at hand.
    float4 mist() const {
        using R=planet::WeatherRules; if (veiled_) return {float(clime.showers.loss(place_.high)),0,1e7f,1}; const bool dusty=now.dust>0, foggy=now.fog>now.dust;
        const double loss=foggy ? R::thickFog(now.fog)*(1-gathered) : dusty ? R::thickDust(now.dust)*(clime.mars ? .35 : clime.veil) : 0, tall=foggy ? 45 : place_.wall>0 ? std::max(.6*place_.wall,700.) : 700;
        return {float(loss),float(place_.ground),float(tall),float((1-.84*std::max(std::min(now.fall*2.,1.),now.fall>0 ? .7*now.cover : 0.))*(1-.6*gloom())*(place_.wall>0 ? place_.lit : 1.))};
    }
    float4 falls() const {
        using R=planet::WeatherRules; if (veiled_) return {0,float(soaked.wet),float(soaked.white),30}; const double k=clime.kind==planet::Clime::Methane ? .5 : 1;
        return {float(k*std::lerp(R::thickRain(now.mmh),R::thickSnow(std::min(now.mmh,6.)*.45),now.snow)),float(soaked.wet),float(soaked.white),float(std::max(base_-place_.high,30.))};
    }
    /// aWet and aDrop of Layer.h: the share of leaves, of stone and roofs, of hair under water, frost on leaves; millimetres between drops on a leaf, frost on roofs.
    float4 wets() const { return {float(wetness.leaf()),float(soaked.wet>0 && wetness.soil()<=0 ? soaked.wet : std::max(wetness.stone(),wetness.roof())),float(wetness.soil()<=0 ? soaked.wet : wetness.hair()),float(wetness.rime())}; }
    float4 dropped() const { return {float(wetness.apart()),float(wetness.frost()),0,0}; }
    float4 tint() const {
        if (veiled_) return {clime.showers.color[0],clime.showers.color[1],clime.showers.color[2],0}; const bool dusty=now.dust>now.fog; const auto t=dusty ? (clime.mars ? kDustMars : kDustSand) : clime.kind==planet::Clime::Methane ? float3{.85f,.62f,.34f} : float3{.92f,.95f,1.f};
        // Light that has come far through the dust has its colour many times over.
        const float g=dusty ? float(.75*gloom()) : 0, y=t.y/t.x, z=t.z/t.x; return {t.x,t.y*(1-g+g*y),t.z*(1-g+g*z),float(flash_)};
    }

    void rest(gfx::Device& dev, int body) override { if (body==body_) { now={}; soaked={}; wetness.clear(); puddles_.clear(); drop(dev,pond_); vortex_.clear(); wish=planet::Wish::Real; } }

    /// The puddles round the eye, before any picture is open.
    void prepare(gfx::Device& dev, const Frame& f) override {
        eastNow_=f.turn[0]; southNow_=f.turn[2];
        if (f.body!=body_) return; puddled_=hooks_.land && soaked.wet>.01 && !veiled_ && !place_.out && clime.kind==planet::Clime::Water && f.altitude<400;
        if (!puddled_) { if (soaked.wet<=0) { puddles_.clear(); drop(dev,pond_); } return; }
        if (!puddles_.step(f.body,f.eye,f.radius,hooks_.land,f.dt) && pond_.valid()) return; constexpr int n=Puddles::kSide;
        if (!pond_.valid()) pond_=target(dev,n,n,gfx::PixelFormat::RGBA8,false,"puddles"); if (!pond_.valid()) return;
        depths_.resize(std::size_t(n*n*4)); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { auto* q=&depths_[std::size_t(y*n+x)*4]; q[0]=q[1]=q[2]=std::uint8_t(std::lround(std::clamp(puddles_.deep(x,y)/Puddles::kDeep,0.,1.)*255)); q[3]=255; }
        dev.updateTexture(pond_,0,0,n,n,depths_.data(),n*4);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        glow(f); if (f.body!=body_ || f.altitude>(veiled_ ? 6e4 : 3e4) || place_.out) { last_=f.eye; return; }
        const Vec went=f.eye-last_; last_=f.eye; const bool leap=planet::length(went)>200;
        const Lens lens=Lens::of(f); const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view();
        far(dev,f,lens); veils(dev,f,lens); twist(dev,f,lens); bolt(dev,f,clip); drops(dev,f,clip,leap ? Vec{} : went); splash(dev,f,lens,clip);
    }
    const std::string& error() const { return error_; }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); shutdown(dev); farTried_=devilTried_=veilTried_=false; return true; }      // each comes back when it is needed
    void shutdown(gfx::Device& dev) override {
        drop(dev,pond_); far_.shutdown(dev); devil_.shutdown(dev); veil_.shutdown(dev); twister_.shutdown(dev);
        for (auto* p:{&drop_,&bolt_,&bits_,&burst_}) { if (p->pipe.valid()) dev.destroyPipeline(p->pipe); if (p->shader.valid()) dev.destroyShader(p->shader); *p={}; }
    }

    /// For stills: a strike now, so many metres away in a direction of the scene (0: ahead, -z).
    void strike(double metres, double heading, bool along=false) { hit(Thunder::put(std::sin(heading)*metres,-std::cos(heading)*metres,base_-place_.high+place_.ground,place_.ground,along,12)); strike_.age=.03; flash_=light(); }
    double hurry=0;             // for stills: seconds the weather has gone on already
    void grow(double metres) { still_=metres; twists_=true; }      // for stills: a tornado that far ahead


private:
    struct Made { gfx::ShaderHandle shader; gfx::PipelineHandle pipe; bool tried=false; };
    // ---- a tornado: PHYSIS knows where it goes and what it does, here it gets its place on the body and its picture
    Vortex vortex_; Twister twister_; Made bits_; bool twists_=false; double twisterAway_=1e9, still_=0, pause_=0, eyeEast_=0, eyeSouth_=0; Vec stand_{0,1,0}, standE_, standS_, turnE_, turnS_, eastNow_, southNow_; std::uint64_t born_=0;
    Vec onBody(double east, double south) const { return planet::normalize(stand_*place_.radius+standE_*east+standS_*south); }
    void twist(gfx::Device& dev, const Frame& f, const Lens& lens) {
        if (base_>1e8 || !hooks_.clouds) return;
        if (!vortex_.on()) {        // it comes down ahead of the one who looks
            if (!twists_ || pause_>0) return; stand_=planet::normalize(f.eye); standE_=f.turn[0]; standS_=f.turn[2]; const auto ahead=f.toSceneAxis(lens.z*-1.0); const double turn=std::atan2(double(ahead.x),double(ahead.z)), away=still_>0 ? still_ : 1500;
            const double e=std::sin(turn)*away, s=std::cos(turn)*away; const auto wet=[this](double x, double z) { return hooks_.floor && hooks_.floor(body_,onBody(x,z))<=0; }; const double low=std::max(hooks_.floor ? hooks_.floor(body_,onBody(e,s)) : 0,0.);
            tall_=std::max(base_+140-low,350.); core_=std::min(wet(e,s) ? 26. : 72.,tall_*.07); vortex_.begin(e,s,core_,tall_,stand_.y>=0,0x7077+977*++born_,wet); if (still_>0) for (int i=0;i<300;++i) vortex_.step(.05);
        }
        const auto place=[&](double e, double s, double up) { const Vec d=onBody(e,s); const auto q=f.toSceneAxis(d*(f.radius+up)-f.eye); return Vec{double(q.x),double(q.y),double(q.z)}; }; const auto level=[&](double e, double s) { return std::max(hooks_.floor ? hooks_.floor(body_,onBody(e,s)) : 0,0.); };
        eyeEast_=dot(f.eye,standE_); eyeSouth_=dot(f.eye,standS_); const double e=vortex_.east(), s=vortex_.south(), low=level(e,s); Twister::Pose p; p.foot=place(e,s,low); twisterAway_=std::hypot(p.foot.x,p.foot.z); if (twisterAway_>2.5e4) { vortex_.clear(); return; }
        p.ceiling=std::max(base_+140-low,350.); p.grown=vortex_.grown(); p.time=time_; p.sea=vortex_.waterspout(); p.radius=core_; p.sense=stand_.y>=0 ? 1 : -1; twister_.draw(dev,f,lens,p,*hooks_.clouds,hooks_.bind,quality_.funnel); if (!twister_.error().empty()) error_=twister_.error();
        // What it tore off the ground, dark against the sky; a waterspout carries water only.
        const auto bits=p.sea ? std::vector<Vortex::Piece>{} : vortex_.pieces(); if (bits.empty() || !make(dev,bits_,"torn up",std::string(kPlaceGlsl)+airGlsl(0)+kBitVs,kBitFs,3,3)) return;
        struct { float clip[16]; float4 more, at[Vortex::kPieces]; } u; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,sizeof u.clip);
        u.more={float(1.05*std::tan(f.camera.fovY*.5)/f.height),float(1/f.unit),float(time_-std::floor(time_/512)*512),0}; for (std::size_t i=0;i<std::size(u.at);++i) u.at[i]=i<bits.size() ? pack(place(bits[i].east,bits[i].south,low+bits[i].up),bits[i].size) : float4{0,0,0,0};
        dev.setPipeline(bits_.pipe); hooks_.bind(dev,f); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(bits.size()*6));
    }
    double tall_=900, core_=70;
    // Lightning lights its cloud from within, also for one who looks from above.
    void glow(const Frame& f) const {
        if (!hooks_.clouds || f.body!=body_) return; double strong=0; Vec at;
        if (strike_.away>0 && strike_.age<1 && base_<1e8) { const double a=strike_.heading; at=f.turn[0]*(std::sin(a)*strike_.away)+f.turn[2]*(-std::cos(a)*strike_.away)+f.turn[1]*(base_+strike_.deep-place_.high); strong=pulses()*strike_.power; }
        hooks_.clouds->flash(f.body,at,strong);
    }
    static constexpr int kPoints=Thunder::kPoints;
    struct Strike { double away=-1, heard=-1, age=1e9, heading=0, deep=2500, power=1; int flashes=1; bool seen=false; std::array<float4,kPoints> points{}; int count=0; };

    // ---- lightning: PHYSIS knows when, where and how, Thunder.h
    void thunder(double dt) {
        strike_.age+=dt; Thunder::Strike s; const double floor=place_.high-place_.ground; if (storm_.step(dt,now.storm,base_-floor,place_.ground,0x7d+std::uint64_t(std::max(body_,0)),s)) hit(s);
        flash_=light();
    }
    /// The strokes along one channel, a twentieth of a second each, and the glow after them.
    double light() const { return pulses()*.5*std::pow(std::max(strike_.away,1500.)/1500,-.8); }
    double pulses() const {
        const double t=strike_.age; if (t>1.2 || strike_.away<0) return 0; double sum=0, of=1; for (int i=0;i<strike_.flashes;++i,of*=.68) if (t>=i*.13) sum+=of*std::exp(-(t-i*.13)/.055); return sum;
    }
    void hit(const Thunder::Strike& s) {
        const double off=std::max(std::hypot(s.east,s.south),1.), away=std::max(off,450.);       // never into the eye
        strike_={}; strike_.away=away; strike_.heard=std::max(s.heard,300.); strike_.age=0; strike_.heading=std::atan2(s.east,-s.south); turnE_=eastNow_; turnS_=southNow_; strike_.flashes=s.flashes; strike_.power=(s.seen ? .7 : 1.6)*std::clamp(s.power,.7,1.6);
        strike_.deep=s.seen ? 900 : std::max(s.up+place_.high-place_.ground-base_,900.); strike_.seen=s.seen && base_<1e8; strike_.count=strike_.seen ? s.count : 0;
        for (int i=0;i<strike_.count;++i) { const auto& p=s.points[std::size_t(i)]; strike_.points[std::size_t(i)]=pack(Vec{p.east,p.up,p.south},p.bright); }
    }
    void bolt(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) {
        if (!strike_.seen || strike_.age>.9 || strike_.count<2 || !make(dev,bolt_,"lightning",kBoltVs,kBoltFs,1)) return;
        struct { float clip[16]; float4 at, more; float4 p[kPoints]; } u; std::memcpy(u.clip,clip.m,sizeof u.clip); const double a=strike_.heading, bend=strike_.away*strike_.away/(2*f.radius);
        u.at={float(std::sin(a)*strike_.away),float(-place_.ground-bend),float(-std::cos(a)*strike_.away),float(1/f.unit)}; u.more={float(2*std::tan(f.camera.fovY*.5)/f.height),float(std::min(flash_/std::max(std::pow(std::max(strike_.away,1500.)/1500,-.8)*.5,1e-3),1.)),float(strike_.count),0};
        std::copy(strike_.points.begin(),strike_.points.end(),u.p); dev.setPipeline(bolt_.pipe); dev.setUniforms(0,&u,sizeof u); dev.draw((strike_.count-1)*6);
    }

    // ---- far curtains, the rainbow, the shine of wet ground; columns of dust
    bool devils() const { return clime.mars && now.dust<.3 && !place_.out && place_.ground<4000 && lit_>.35; }
    void far(gfx::Device& dev, const Frame& f, const Lens& lens) {
        lit_=dot(planet::normalize(f.eye),f.toBodyAxis(f.sun));
        struct { float lens[4]; float4 x,y,z; float clip[4]; float4 more, foot, east, north; } v{}; std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip);
        struct { decltype(v) a; float4 turn[3]; Stood::Block was; float4 soil, pond, east, south; } all{}; for (int i=0;i<3;++i) all.turn[i]=pack(f.turn[i]);        // as kFarBlock, whole in both shaders
        const auto own=[&](Vec a) { return f.toSceneAxis(a); }; const auto axis=[&](Vec a, double w=0) { const auto s=own(a); return float4{s.x,s.y,s.z,float(w)}; };
        v.x=axis(lens.x); v.y=axis(lens.y); v.z=axis(lens.z); v.more={2*lens.wide[1]/float(f.height),float(time_-std::floor(time_/512)*512),float(now.fall),float(base_-place_.high)};
        if (clime.mars) {
            if (!devils()) return; if (!devil_.valid() && !std::exchange(devilTried_,true)) devil_.init(dev,"columns of dust",{std::string(kPlaceGlsl)+airGlsl(0)+kFarBlock+kLensGlsl+kDevils,4,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
            if (!devil_.valid()) return;
            // Three of them wander with the wind, each for some minutes, then another one begins elsewhere.
            float4* at[3]={&v.foot,&v.east,&v.north}; const Vec e=planet::normalize(f.eye);
            for (int i=0;i<3;++i) {
                const double life=200+60*i, t=(time_+hurry)/life+i*.37, n=std::floor(t), x=t-n; const auto h=[&](int k) { return planet::WeatherRules::chance(std::uint64_t(n)*0x9E3779B97F4A7C15ull+std::uint64_t(i*7+k)*0xD1B54A32D192ED03ull); };
                const double away=500+4200*h(1)*h(1), turn=h(2)*2*planet::kPi, drift=6*(x-.5)*life; if (n!=devilN_[i] || planet::length(f.eye-devilFrom_)>1.2e4) { devilN_[i]=n; }
                const Vec q=f.turn[0]*(std::sin(turn)*away+drift)+f.turn[2]*(-std::cos(turn)*away+.4*drift); const Vec d=planet::normalize(f.eye+q); const double low=hooks_.floor ? hooks_.floor(f.body,d) : 0;
                const auto s=own(d*(f.radius+low)-f.eye); *at[i]={s.x,s.y,s.z,float((14+30*h(3))*std::min({x*8,(1-x)*8,1.}))};
            } (void)e;
            devil_.use(dev); hooks_.bind(dev,f); dev.setTexture(3,f.groundDepth); all.a=v; dev.setUniforms(0,&all,sizeof all); dev.draw(3); return;
        }
        const bool water=clime.kind==planet::Clime::Water; if (!water || (about_<=.02 && soaked.wet<=0 && now.fall<=0) || place_.high>base_+3500) return;
        if (!far_.valid() && !std::exchange(farTried_,true)) if (!far_.init(dev,"curtains of rain",{std::string(kPlaceGlsl)+airGlsl(0)+Clouds::weatherGlsl(1,3)+planet::WeatherRules::kPourGlsl+kFarBlock+kLensGlsl+"#define STEPS "+std::to_string(quality_.steps)+"\n#define POND "+std::to_string(Puddles::kDeep)+"\n"+kFar+Stood::kGlsl+kBodyNoise+kFarMain,9,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true})) error_=far_.error();
        if (!far_.valid()) return;
        // The axes of the body in the scene, so the sheets of the clouds can be read.
        const Vec up=planet::normalize(f.eye), east=planet::normalize(planet::cross(Vec{0,1,0},up)+Vec{1e-9,0,0}), north=planet::cross(up,east);
        v.foot={0,0,float(now.snow),float(clime.rainMm<350 ? 1 : 0)}; v.east=axis(east); v.north=axis(north);
        all.a=v; far_.use(dev); hooks_.bind(dev,f); if (!hooks_.clouds->bindWeather(dev,f.body,1,3)) return;
        auto* s=soaked.wet>.01 ? hooks_.stood : nullptr; if (s) { all.was=s->block(f,[&](Vec a) { const auto q=f.toSceneAxis(a); return Vec{q.x,q.y,q.z}; }); s->ask(f); }
        dev.setTexture(5,f.groundDepth); dev.setTexture(6,f.groundSheet); dev.setTexture(7,s && s->valid() ? s->picture() : f.groundSheet);
        // Where a point of the ground is, from the middle of the body: its puddles must not know where the eye is. Longitude times the width of its circle, as it was, let them slide when the eye went north.
        const auto wrap=[](double x) { return float(x-64*std::floor(x/64)); }; const bool pools=puddled_ && puddles_.ready() && pond_.valid(); constexpr double wide=Puddles::kSide*Puddles::kCell;
        all.soil={wrap(f.eye.x),wrap(f.eye.y),wrap(f.eye.z),pools ? 1+float(std::clamp(now.cover,0.,1.)) : 0.f}; if (pools) { all.pond={float((puddles_.eyeU()-puddles_.cornerU())/wide),float((puddles_.eyeV()-puddles_.cornerV())/wide),float(1/wide),float(Puddles::kReach)}; all.east=axis(puddles_.x()); all.south=axis(puddles_.y()); }
        dev.setTexture(8,pools ? pond_ : f.groundSheet); dev.setUniforms(0,&all,sizeof all); dev.draw(3);
    }

    // ---- under a layer of its own (planet/Showers.h): its lower side, and the falls that hang from it and end in the air. Where they hang and how they look is drawn.
    void veils(gfx::Device& dev, const Frame& f, const Lens& lens) {
        const auto& s=clime.showers; const double up=s.baseM-place_.high; // From far below they are lost in the air: there it is not even built.
        const double seen=s.virga() ? 1-planet::WeatherRules::ramp(6e3,1.3e4,s.endM-place_.high) : 1; if (!veiled_ || up<-600 || seen<=0) return;
        if (!veil_.valid() && !std::exchange(veilTried_,true) && !veil_.init(dev,"veils of rain",{std::string(kPlaceGlsl)+airGlsl(0)+kVeilBlock+kBodyNoise+kLensGlsl+"#define STEPS "+std::to_string(quality_.veils)+"\n"+kVeils,4,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true})) error_=veil_.error();
        if (!veil_.valid()) return;
        struct { float lens[4]; float4 x,y,z; float clip[4]; float4 more, foot, turn[3], spot; } u{}; std::copy(lens.wide,lens.wide+4,u.lens); std::copy(lens.clip,lens.clip+4,u.clip);
        const auto axis=[&](Vec a, double w) { const auto q=f.toSceneAxis(a); return float4{q.x,q.y,q.z,float(w)}; }; u.x=axis(lens.x,0); u.y=axis(lens.y,0); u.z=axis(lens.z,0);
        // The place on the planet from its middle, in boxes of 512 km, at one height: the falls stay where they are when the eye moves or climbs.
        const Vec e=planet::normalize(f.eye)*f.radius; const auto wrap=[](double x) { return float(x-512e3*std::floor(x/512e3)); }; for (int i=0;i<3;++i) u.turn[i]=pack(f.turn[i]);
        u.more={float(up),float(s.virga() ? s.baseM-s.endM : s.baseM-place_.high+place_.ground),float(3.912/std::max(s.seeM,50.)),float(1/(2*(f.radius+place_.high)))};
        u.spot={wrap(e.x),wrap(e.y),wrap(e.z),0}; u.foot={float(drift_),float(s.virga()),float(seen),0};
        veil_.use(dev); hooks_.bind(dev,f); dev.setTexture(3,f.groundDepth); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }

    // ---- what falls
    void drops(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip, Vec went) {
        const bool blown=now.dust>.05 && place_.ground<60; const double much=blown ? now.dust*.8 : now.fall; const double dt=std::max<double>(f.dt,1e-3);
        const double gust=1+.35*std::sin(time_*.7)*std::sin(time_*.23+1), fine=veiled_ && now.sizeMm<.25 ? 1 : 0;       // drops too small to be seen are drawn larger and faster than they are, or there would be nothing to see but haze
        const double wind=now.wind*gust*(blown ? 1 : fine>0 ? .15 : .8), speed=blown ? .4 : fine>0 ? .8 : now.speed;
        const Vec v{wind*.8,-speed,wind*.6}, step{dot(f.turn[0],went),dot(f.turn[1],went),dot(f.turn[2],went)};      // east, up, south
        for (int i=0;i<2;++i) { auto& o=off_[i]; const double side=kSide[i]*(now.snow>.5 ? .62 : 1); const auto on=[&](double& x, double by) { x+=by/side; x-=std::floor(x); }; on(o.x,v.x*dt-step.x); on(o.y,v.y*dt-step.y); on(o.z,v.z*dt-step.z); }
        if (much<.004 || !make(dev,drop_,"what falls",std::string(kPlaceGlsl)+airGlsl(0)+kDropVs,kDropFs,3,3)) return;
        const Vec rate=step*(1/dt); const double quick=planet::length(rate);
        struct { float clip[16]; float4 box, off[2], fall, size, more; } u; std::memcpy(u.clip,clip.m,sizeof u.clip); const double small=now.snow>.5 ? .62 : 1;
        const double part=std::clamp(std::pow(much,.6)*(1+.6*now.snow),.05,1.); const int a=int(quality_.close*part), b=int(quality_.wide*part);
        u.box={float(kSide[0]*small),float(kSide[1]*small),float(a),float(a+b)}; for (int i=0;i<2;++i) u.off[i]=pack(off_[i],0);
        const Vec seen=v-rate*std::min(1.,12/std::max(quick,1e-9)); u.fall=pack(seen,blown ? .018 : clime.kind==planet::Clime::Methane ? .05 : std::lerp(.018,.008,now.snow));
        const double size=std::max(now.sizeMm,.25*fine)*1e-3*(blown ? .4 : now.snow>.5 ? 1.1 : .6); u.size={float(blown ? 6e-4 : size),float(1.05*std::tan(f.camera.fovY*.5)/f.height),float(now.snow),float(1/f.unit)};
        u.more={float(time_-std::floor(time_/512)*512),blown ? 1.f : 0.f,float(place_.ground),float(clime.kind==planet::Clime::Methane ? 1 : 0)};
        dev.setPipeline(drop_.pipe); hooks_.bind(dev,f); dev.setUniforms(0,&u,sizeof u); dev.draw((a+b)*6);
    }
    // ---- what drops do where they land (planet/Splash.h): each splash has its place on the ground and keeps it, however the eye moves and turns
    void splash(gfx::Device& dev, const Frame& f, const Lens& lens, const aiverse::render::mat4& clip) {
        const double dt=std::clamp<double>(f.dt,0,.1), most=std::clamp(4+place_.ground*2,4.,9.); const bool falls=now.fall>.01 && now.snow<.5 && now.dust<=.05 && place_.ground<9 && place_.ground>.02 && !clime.showers.virga() && hooks_.floor;
        std::erase_if(bursts_,[&](Burst& b) { b.age+=dt; return b.age>b.lasts || planet::length(b.at-f.eye)>most*2; }); if (!falls && bursts_.empty()) return;
        if (falls) {
            if (planet::length(f.eye-stonesAt_)>1.5 || (stonesDue_-=dt)<0) { stonesAt_=f.eye; stonesDue_=2; stones_.clear(); if (hooks_.stones) hooks_.stones(f.body,planet::normalize(f.eye)*(planet::length(f.eye)-place_.ground),most+1,stones_); }
            // More of them near the eye and where it looks: far ones are too small to be seen, and nobody sees those behind him.
            const double flux=planet::Splash::many(now.mmh,now.sizeMm)*planet::kPi*most*most; owed_+=dt*std::min(flux,quality_.splashes/.24*std::clamp(std::pow(now.fall,.6),.1,1.)); const Vec up=planet::normalize(f.eye), look=lens.z*-1., flat=look-up*planet::dot(look,up); const double level=planet::length(flat), wide=level<.35 ? planet::kPi : std::min(planet::kPi,std::atan(double(lens.wide[0]))*1.25+.1);
            const Vec ahead=level<1e-3 ? f.turn[0] : flat*(1/level), side=planet::cross(ahead,up);
            for (;owed_>=1;--owed_) {
                if (int(bursts_.size())>=quality_.splashes) { owed_=0; break; }
                const auto h=[&] { return planet::WeatherRules::chance(++luck_*0x9E3779B97F4A7C15ull); }; const double a=(h()*2-1)*wide, r=.2+(most-.2)*std::pow(h(),1.35); const Vec d=planet::normalize(f.eye+(ahead*std::cos(a)+side*std::sin(a))*r);
                const double water=hooks_.floor(f.body,d); double land=water; if (hooks_.drawn && !hooks_.drawn(f.body,d,land)) land=water; bool sea=water>land+.02 && water-land<200; if (double bare=0; hooks_.land) { int fine=0; sea=sea && hooks_.land(f.body,d,bare,fine) && std::isnan(bare); }      // a coarse tile hangs lower than the ground is, that makes no water of it
                const double rock=Boulder::over(stones_,d,f.radius+land), pond=puddled_ && puddles_.ready() ? puddles_.lies(d) : 0;
                Burst b; b.onto=sea && rock<water-land ? planet::Splash::Pool : rock>.015 ? planet::Splash::Stone : pond>.05 && soaked.wet>.3 ? planet::Splash::Pool : planet::Splash::Soil;
                b.at=d*(f.radius+(b.onto==planet::Splash::Stone ? land+rock : sea && b.onto==planet::Splash::Pool ? water : land)); b.mm=now.sizeMm*(.55+1.0*h()*h()); b.seed=h(); b.lasts=b.onto==planet::Splash::Stone ? .22 : b.onto==planet::Splash::Pool ? h()<.4 ? .7 : .22 : h()<.25 ? .9 : .22; b.age=h()*dt; bursts_.push_back(b);      // rings and pits outlive the droplets, of some they are shown
            }
        }
        if (bursts_.empty() || !make(dev,burst_,"splashes",std::string(kPlaceGlsl)+airGlsl(0)+kBurstVs,kBurstFs,3,3)) return;
        constexpr int lot=112; struct { float clip[16]; float4 rule[6], more, light, at[lot], how[lot]; } u{}; static_assert(sizeof u<=4096); std::memcpy(u.clip,clip.m,sizeof u.clip); const double g=clime.gravity;
        for (int k=0;k<3;++k) { const auto q=planet::Splash::of(clime.air,std::max(now.sizeMm,.05),std::max(now.speed,.1),g,clime.density,planet::Splash::Onto(k)); const double D=std::max(now.sizeMm,.05)*1e-3; u.rule[k*2]={float(q.wide/D),float(q.tall/D),float(q.lasts),float(q.bits)}; u.rule[k*2+1]={float(q.bit/D),float(q.throws),float(q.up),float(q.slows)}; if (!k) u.light={float(q.ring),float(q.wave),0,0}; if (k==1) u.light.z=float(q.pit/D); }
        u.light.w=clime.kind==planet::Clime::Methane ? 1.f : 0.f; u.more={float(1.05*std::tan(f.camera.fovY*.5)/f.height),float(1/f.unit),float(g),float(most)}; dev.setPipeline(burst_.pipe); hooks_.bind(dev,f);
        for (std::size_t from=0;from<bursts_.size();from+=lot) {
            const auto n=std::min<std::size_t>(lot,bursts_.size()-from); for (std::size_t i=0;i<n;++i) { const auto& b=bursts_[from+i]; const Vec v=b.at-f.eye; u.at[i]={float(dot(f.turn[0],v)),float(dot(f.turn[1],v)),float(dot(f.turn[2],v)),float(b.age)}; u.how[i]={float(b.mm*1e-3),float(b.onto),float(b.seed),float(b.lasts)}; }
            dev.setUniforms(0,&u,sizeof u); dev.draw(int(n)*21*6);
        }
    }
    bool make(gfx::Device& dev, Made& m, const char* label, const std::string& vs, const std::string& fs, int uniforms, int textures=0) {
        if (m.pipe.valid()) return true; if (std::exchange(m.tried,true)) return false;
        gfx::ShaderDesc s; s.glslVertex=vs.c_str(); s.glslFragment=fs.c_str(); s.textureSlots=textures; s.uniformSlots=uniforms; s.label=label; m.shader=dev.createShader(s);
        if (!m.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return false; }
        gfx::PipelineDesc p; p.shader=m.shader; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthTest=true; p.depthWrite=false; p.label=label;
        m.pipe=dev.createPipeline(p); if (!m.pipe.valid()) error_=std::string(label)+": "+dev.lastError();
        return m.pipe.valid();
    }

    static constexpr double kSide[2]={7,22};       // metres of the boxes round the eye the drops go through again and again
    Hooks hooks_; RainQuality quality_; std::string error_;
    int body_=-1; Place place_; double time_=0, drift_=0, base_=1e9, amount_=-9, top_=0, about_=0, known_=0, flash_=0, lit_=0;
    Vec last_, off_[2]; Strike strike_; Thunder storm_; Vec devilFrom_; double devilN_[3]={-1,-1,-1};
    struct Burst { Vec at; double mm=2, seed=0, age=0, lasts=.2; planet::Splash::Onto onto=planet::Splash::Soil; }; std::vector<Burst> bursts_; std::vector<Boulder> stones_; Vec stonesAt_; double stonesDue_=0, owed_=0; std::uint64_t luck_=1; Made burst_;
    Puddles puddles_; gfx::TextureHandle pond_; std::vector<std::uint8_t> depths_; bool puddled_=false;
    Program far_, devil_, veil_; bool farTried_=false, devilTried_=false, veilTried_=false, veiled_=false; Made drop_, bolt_;

    static constexpr const char* kBitVs=R"(
layout(std140) uniform U0 { mat4 b_clip; vec4 b_more; vec4 b_at[48]; };      // b_more: half a pixel at a metre, units in a metre, time. b_at: from the eye, m; size, m
out vec4 v_way; out vec4 v_light;
void main(){ int id=gl_VertexID/6, k=gl_VertexID%6; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vec4 at=b_at[id]; vec3 p=at.xyz; float d=length(p), i=float(id), t=b_more.z*(3.+fract(i*.37)*5.)+i*2.1;
  vec3 e=p/max(d,.01), x=normalize(cross(vec3(0.,1.,.01),e)), y=cross(e,x); float hw=max(at.w*.5,d*b_more.x), a=min(at.w*.5/hw,1.)*smoothstep(1.,4.,d);
  vec2 q=c*vec2(1.,.35+.5*abs(sin(t*.7))); q=mat2(cos(t),sin(t),-sin(t),cos(t))*q; float mu=dot(normalize(aEye.xyz),aTo.xyz);      // a board or a branch that tumbles
  vec3 L=(airSky(mu)*.5+airSunAt(length(aEye.xyz),mu)*.15*aMist.w)*.3183*vec3(.13,.10,.07), hL, hT; airThrough(e,d,hL,hT); v_way=vec4(c,0.,0.); v_light=vec4(L*hT+hL,a);
  gl_Position=b_clip*vec4(place((p+(x*q.x+y*q.y)*hw)*b_more.y),1.); if(at.w<=0.||a<=.01) gl_Position=vec4(2.,2.,2.,1.); }
)";
    static constexpr const char* kBitFs=R"(
in vec4 v_way; in vec4 v_light; layout(location=0) out vec4 o;
void main(){ vec2 c=abs(v_way.xy); float a=v_light.a*(1.-smoothstep(.75,1.,max(c.x,c.y))); if(a<=.01) discard; o=vec4(rtsEncodeScene(v_light.rgb)*a,a); }
)";
    static constexpr const char* kDropVs=R"(
layout(std140) uniform U0 { mat4 r_clip; vec4 r_box; vec4 r_off[2]; vec4 r_fall; vec4 r_size; vec4 r_more; };
// r_box: sides of the two boxes, m; how many drops in the first, in both. r_off: how far each box has gone, in shares of it. r_fall: speed past the eye, m/s, and how long
// the shutter is open. r_size: half width, m, half a pixel at a metre, share of flakes, units in a metre. r_more: time, is it dust, the eye over the ground, are the drops brown.
out vec4 v_way; out vec4 v_light;
uint hs(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
vec3 h3(uint i){ uint a=hs(i*3u+1u), b=hs(a+7u), c=hs(b+13u); return vec3(a&0xffffu,b&0xffffu,c&0xffffu)/65536.; }
void main(){ int id=gl_VertexID/6, k=gl_VertexID%6; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vec3 r=h3(uint(id)), p, q; float a=1., kind=0., w=r_size.x;
  vec3 up=normalize(aEye.xyz), light=airSky(dot(up,aTo.xyz))*.3183; light=mix(vec3(dot(light,vec3(.3,.5,.2))),light,.3); vec3 sun=airSunAt(length(aEye.xyz),dot(up,aTo.xyz))*.3183*aMist.w;
  {
    bool wide=id>=int(r_box.z); float side=wide?r_box.y:r_box.x; p=(fract(r+(wide?r_off[1].xyz:r_off[0].xyz))-.5)*side; bool dust=r_more.y>.5, flake=!dust&&fract(r.x*37.+r.z*11.)<r_size.z;
    if(flake){ float t=r_more.x*(.8+r.y)+r.z*6.283; p+=vec3(sin(t),.3*sin(t*1.7),cos(t*.8))*.16; }
    float d=length(p); w*=.55+.9*r.y; if(wide&&!flake) w*=1.5; float least=d*r_size.y*(flake?1.35:1.), hw=max(w,least); a=pow(min(w/hw,1.),flake?1.2:.5); a*=smoothstep(.6,2.2,d)*(1.-smoothstep(.36,.5,d/side));
    vec3 v=r_fall.xyz; if(flake) v*=vec3(1.); vec3 run=v*r_fall.w; if(flake){ vec3 e=p/max(d,1e-4), x=normalize(cross(vec3(0.,1.,0.01),e)), y=cross(e,x); q=p+(x*c.x+y*c.y)*hw+run*.18*c.y*sign(dot(run,y)+1e-9); kind=1.; light=light*1.0+sun*.55*max(dot(up,aTo.xyz)+.25,0.); a*=.95; }
    else { float len=length(run); vec3 l=run/max(len,1e-5); vec3 x=normalize(cross(l,p)+1e-6); q=p+x*c.x*hw+l*(c.y*.5)*max(len,hw*2.); kind=dust?2.:0.; float glow=pow(max(dot(normalize(p),aTo.xyz),0.),6.); light=dust?(light+sun)*aTint.rgb:light*(1.15+.5*r.z)+sun*(.10+.25*max(dot(up,aTo.xyz),0.)+.9*glow); a*=dust?.07:wide?.5:.34; }      // a drop smears over ten of its own lengths while the eye takes a picture: one looks through it
    if(q.y<-r_more.z+.01) a*=0.; if(r_more.w>.5) light*=vec3(.62,.44,.23);
    light+=aTorch.x>0.?aTorch.rgb*torchBeam(p)*(flake?.6:.35):vec3(0.); v_way=vec4(c,kind,r.z); v_light=vec4(light,a); }
  gl_Position=r_clip*vec4(place(q*r_size.w),1.); if(a<=.002) gl_Position=vec4(2.,2.,2.,1.); }
)";
    static constexpr const char* kDropFs=R"(
in vec4 v_way; in vec4 v_light; layout(location=0) out vec4 o;
void main(){ vec2 c=v_way.xy; float a=v_light.a; vec3 L=v_light.rgb;
  if(v_way.z>.5&&v_way.z<1.5) a*=1.-smoothstep(.25,1.,dot(c,c));
  else { a*=(1.-c.x*c.x)*(1.-c.y*c.y*c.y*c.y); L*=.75+.5*c.x*c.x; }
  if(a<=.002) discard; o=vec4(rtsEncodeScene(L)*a,a); }
)";
    // One splash is 21 squares: what it leaves on the ground, twelve pieces of the wall of its crown, eight droplets. s_rule: two for each sort of ground, sizes in sizes of the drop: radius and height
    // of the crown, s it stands, how many droplets; their size, m/s, the sine of their way, s in which the air stops them. s_more: half a pixel at a metre, units in a metre, m/s2, how far they are shown.
    // s_light: how fast rings run, m/s, from crest to crest, m, radius of a pit, is it methane. s_at: from the eye, m, age, s. s_how: size of the drop, m, on what, its luck, s it is shown.
    static constexpr const char* kBurstVs=R"(
layout(std140) uniform U0 { mat4 s_clip; vec4 s_rule[6]; vec4 s_more; vec4 s_light; vec4 s_at[112]; vec4 s_how[112]; };
out vec4 v_way; out vec4 v_light; out vec4 v_ring;
float h1(float x){ return fract(sin(x*12.9898+4.1)*43758.5453); }
void main(){ int id=gl_VertexID/6, k=gl_VertexID%6, e=id/21, part=id%21; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vec4 at=s_at[e], how=s_how[e]; int on=int(how.y+.5); vec4 A=s_rule[on*2], B=s_rule[on*2+1]; float D=how.x, t=at.w, luck=how.z*91.7; vec3 P=at.xyz, up=normalize(aEye.xyz), q=P;
  float d=length(P), px=d*s_more.x, a=smoothstep(.12,.3,d)*(1.-smoothstep(.7,1.,d/s_more.w)), code=0.; vec3 x=normalize(cross(up,vec3(1.,0.,.013))), y=cross(up,x), see=P/max(d,1e-3);
  vec3 sky=airSky(dot(up,aTo.xyz))*.3183; sky=mix(vec3(dot(sky,vec3(.3,.5,.2))),sky,.3); vec3 sun=airSunAt(length(aEye.xyz),dot(up,aTo.xyz))*.3183*aMist.w, L=sky+sun*.6*max(dot(up,aTo.xyz),0.); if(s_light.w>.5) L*=vec3(.62,.44,.23); v_ring=vec4(0.); v_way=vec4(c,0.,0.);
  if(part==0){      // rings on the water, a pit in the soil
    float r=on==0?D*A.x+s_light.x*t+s_light.y*1.6:D*s_light.z*1.5; if(on==2||(on==1&&r<px*2.)||(on==0&&s_light.y<px*3.)||how.w<.3) a=0.; q=P+(x*c.x+y*c.y)*r+up*.0025; code=on==0?1.:2.; v_way.xy=c*r; float level=max(-dot(see,up),.03); v_ring=vec4(D*A.x+s_light.x*t,s_light.y,exp(-t*4.5)*smoothstep(0.,.05,t)*(.10+.5*pow(1.-level,3.)),0.); if(on==1) v_ring=vec4(D*s_light.z,0.,.30*(1.-t/how.w),0.); }
  else if(part<13){      // the wall of the crown, its rim in points
    float life=A.z*sqrt(D/.002), n=t/life; if(n>=1.||A.w<.5) a=0.; else { int j=(part-1+(c.x>0.?1:0))%12; float w=float(j)*.5235988+luck, top=c.y>0.?1.:0., H=D*A.y*4.*n*(1.-n), tall=H*(.55+.9*h1(float(j)+luck)), R=D*A.x*(.3+.7*sqrt(n)); vec3 out_=x*cos(w)+y*sin(w); q=P+out_*R*(1.+.28*top)+up*(tall*top+.001);
      float face=abs(dot(out_,see)); a*=(.26+.5*pow(1.-face,2.))*clamp(H/max(px*1.5,1e-6),0.,1.)*(1.-n*n); code=3.; L=L*(.9+.5*top)+sun*.12*top; if(on==1) L*=vec3(.85,.76,.64); } }
  else { float b=float(part-13), r1=h1(b*3.7+luck), r2=h1(b*5.3+luck*1.3), r3=h1(b*7.9+luck*.7); t-=A.z*sqrt(D/.002)*(.25+.35*r2); if(b>=A.w||t<0.) a=0.; t=max(t,0.); float w=(b+r1)*.7854+luck, S=clamp(B.z*(.8+.35*r2),0.,.97), C=sqrt(1.-S*S), V=B.y*(.45+.75*r3), k1=exp(-t/B.w), g=s_more.z; vec3 out_=x*cos(w)+y*sin(w);      // droplets: thrown, stopped by the air, pulled down
      float high=D*A.y*.8+(V*S+g*B.w)*B.w*(1.-k1)-g*B.w*t; if(high<0.) a=0.; q=P+out_*(D*A.x+V*C*B.w*(1.-k1))+up*high; vec3 run=(out_*(V*C*k1)+up*((V*S+g*B.w)*k1-g*B.w))*.005; float len=length(run); vec3 l=run/max(len,1e-6), s=normalize(cross(l,see)+1e-6); float w0=D*B.x*(.35+.6*r1), hw=max(w0,px*1.4); q+=s*c.x*hw+l*c.y*(.5*len+hw); a*=.95*pow(w0/hw,.3); code=4.; L=L*1.7+sun*(.15+.5*pow(max(dot(see,aTo.xyz),0.),6.)); if(on==1) L*=vec3(.92,.84,.74); }
  L+=aTorch.x>0.?aTorch.rgb*torchBeam(P)*.35:vec3(0.); v_way.z=code; v_light=vec4(L,a); gl_Position=s_clip*vec4(place(q*s_more.y),1.); if(a<=.002) gl_Position=vec4(2.,2.,2.,1.); }
)";
    static constexpr const char* kBurstFs=R"(
in vec4 v_way; in vec4 v_light; in vec4 v_ring; layout(location=0) out vec4 o;
void main(){ vec2 c=v_way.xy; float a=v_light.a; vec3 L=v_light.rgb;
  if(v_way.z<1.5){ float r=length(c), x=(r-v_ring.x)/v_ring.y, s=cos(x*6.2832)*exp(-x*x*1.1); a*=v_ring.z*abs(s); if(s<0.) L*=.12; }      // a crest mirrors more of the sky, a trough less
  else if(v_way.z<2.5){ float r=length(c)/v_ring.x; a*=v_ring.z*(1.-smoothstep(.8,1.15,r)); L*=.10; }
  else if(v_way.z<3.5) a*=.55+.45*smoothstep(.4,1.,c.y);
  else a*=1.-smoothstep(.35,1.,dot(c*vec2(1.,c.y*c.y),c*vec2(1.,c.y*c.y)));
  if(a<=.002) discard; o=vec4(rtsEncodeScene(L)*a,a); }
)";
    static constexpr const char* kBoltVs=R"(
layout(std140) uniform U0 { mat4 b_clip; vec4 b_at; vec4 b_more; vec4 b_p[74]; }; out vec2 v_c; out float v_a;
vec3 place(vec3 p){ float d=length(p); return d>50.0?p*(50.0*(1.0+log(d/50.0))/d):p; }
void main(){ int i=gl_VertexID/6, k=gl_VertexID%6; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:0.); vec4 A=b_p[i], B=b_p[i+1]; vec3 a=b_at.xyz+A.xyz, b=b_at.xyz+B.xyz, p=mix(a,b,c.y), l=normalize(b-a+vec3(1e-4)); float w=mix(A.w,B.w,c.y), d=length(p), hw=max(1.6*w,d*b_more.x*1.6*(.5+.5*w))*2.6;
  p+=normalize(cross(l,p))*c.x*hw; v_c=c; v_a=b_more.y*w; gl_Position=A.w<=0.||B.w<=0.?vec4(2.,2.,2.,1.):b_clip*vec4(place(p*b_at.w),1.); }
)";
    static constexpr const char* kBoltFs=R"(
in vec2 v_c; in float v_a; layout(location=0) out vec4 o;
void main(){ float x=abs(v_c.x), core=1.-smoothstep(.12,.30,x), glow=exp(-x*x*7.)*.10*(1.-x); o=vec4(rtsEncodeScene(vec3(.80,.86,1.)*9.*core+vec3(.45,.55,1.)*2.*glow)*v_a,(core+glow)*v_a*.9); }
)";
    static constexpr const char* kBodyNoise=R"(
// Noise in the axes of the body, again the same after n steps.
float hB(vec3 p,float n){ uvec3 q=uvec3(ivec3(mod(p,n))); uint k=q.x*1597334677u^q.y*3812015801u^q.z*2798796415u; k=(k^(k>>16))*2654435769u; k^=k>>15; return float(k>>8)/16777215.; }
float wN(vec3 p,float n){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); vec2 e=vec2(0.,1.); return mix(mix(mix(hB(i,n),hB(i+e.yxx,n),f.x),mix(hB(i+e.xyx,n),hB(i+e.yyx,n),f.x),f.y),mix(mix(hB(i+e.xxy,n),hB(i+e.yxy,n),f.x),mix(hB(i+e.xyy,n),hB(i+e.yyy,n),f.x),f.y),f.z); }
)";
    // uMore: a pixel at a metre, time, rain at the eye, metres from the eye up to the cloud.
    static constexpr const char* kFarBlock=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,uFoot,uEast,uNorth,uTurn[3],oLens,oX,oY,oZ,oClip,uMove,uSoil,uPond,uPondX,uPondY; }; in vec2 vUv; layout(location=0) out vec4 o;
float hN(vec2 p){ uvec2 q=uvec2(ivec2(floor(p))+32768); uint n=q.x*1597334677u^q.y*3812015801u; n=(n^(n>>16))*2654435769u; n^=n>>15; return float(n>>8)/16777215.; }
float vN(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(hN(i),hN(i+vec2(1.,0.)),f.x),mix(hN(i+vec2(0.,1.)),hN(i+1.),f.x),f.y); }
)";
    static constexpr const char* kFar=R"(
uniform highp sampler2D tex5, tex6; uniform sampler2D tex7, tex8;
#define MET tex7
)"
    // see Stood.h
    ;
    static constexpr const char* kFarMain=R"(
// The plane of the ground here and how far it is along the ray, from the four nearest points: over the distance its depth is even in the picture. bent: how little they lie in one plane.
vec3 groundPlane(float along,out float t,out float bent){ vec2 z=vec2(textureSize(tex5,0)), q=vUv*z-.5, b=floor(q); q-=b; ivec2 i=ivec2(b), e=ivec2(z)-1; vec4 k; for(int j=0;j<4;j++) k[j]=1.-texelFetch(tex5,clamp(i+ivec2(j&1,j>>1),ivec2(0),e),0).r; float low=min(min(k.x,k.y),min(k.z,k.w)); k+=uClip.y;
  bent=low<=0.?1.:abs(k.x-k.y-k.z+k.w)/(low+uClip.y); vec2 g=vec2(mix(k.y-k.x,k.w-k.z,q.y),mix(k.z-k.x,k.w-k.y,q.x))*z*.5/uLens.xy, s=(vUv*2.-1.-uLens.zw)*uLens.xy; float m=mix(mix(k.x,k.y,q.x),mix(k.z,k.w,q.x),q.y);
  t=unplace(uClip.x/m/along)*uClip.w; return normalize(uX.xyz*g.x+uY.xyz*g.y-uZ.xyz*(m-dot(g,s))); }
vec3 bow(float deg){ vec3 a=vec3(42.1,41.4,40.6), b=vec3(50.6,51.6,53.0), x=(deg-a)/.55, y=(deg-b)/.9; return exp(-x*x)+.35*exp(-y*y)+.10*smoothstep(42.,38.,deg); }
void main(){ vec3 d=lensRay(vUv), up=normalize(aEye.xyz), S=aTo.xyz; float along=lensAlong(d), back=1.-textureLod(tex5,vUv,0.).r, end=lensFar(back,along), rise=dot(d,up), mu=dot(up,S), R=length(aEye.xyz), wet=aFall.y; mat3 turn=mat3(uTurn[0].xyz,uTurn[1].xyz,uTurn[2].xyz);
  vec3 L=vec3(0.); float T=1., tm=0., wm=0.;
  // Curtains under the clouds. Nearer than the haze of the rain round the eye reaches there is nothing to add.
  float far=min(end,7e4), ceil=uMore.w; if(ceil>0.&&rise>0.) far=min(far,ceil/rise); float from=uMore.z>.01?1200.:500.; if(ceil<0.) from=rise<0.?max(from,-ceil/-rise):1e9;
  if(far>from){ vec3 D=turn*d; float e=log(far/from), az=atan(dot(d,uEast.xyz),dot(d,uNorth.xyz));
    weatherFrom(normalize(cEye.xyz+D*min(far,2e4)));
    // Shells looked at in their middles: a share of a step by the pixel would stand over the horizon as a net of dots, the streaks are that fine.
    for(int i=0;i<STEPS;i++){ float t0=from*exp(e*float(i)/float(STEPS)), t1=from*exp(e*float(i+1)/float(STEPS)), t=sqrt(t0*t1); vec3 p=cEye.xyz+D*t; float h=length(p)-cGale.w, down=clamp(1.-h/cDeck.x,0.,1.); vec2 w=weatherAt(normalize(p),t*uMore.x*2.+200.); float f=pourOf(w)*smoothstep(-.15,.45,1.-h/cDeck.x); if(f<=.004) continue;
      // Streaks: heavier and lighter falls side by side, leaning with the wind; over a dry land they end in the air.
      float x=az*t/420.+down*1.1; f*=.45+1.1*vN(vec2(x,h/2600.+uMore.y*.004+float(i)*7.)); f*=mix(1.,smoothstep(.75,.25,down),uFoot.w); float mm=40.*pow(f,2.2), k=mix(3.65e-4*pow(mm,.63),2.2e-3*pow(min(mm,6.),.7),uFoot.z), a=1.-exp(-k*(t1-t0)); tm+=T*a*t; wm+=T*a; T*=1.-a; if(T<.02) break; }
    if(wm>.001){ tm/=wm; vec3 q=normalize(cEye.xyz+D*tm), s=turn*S; vec3 g=normalize(q+s*(cDeck.x*1.6/cGale.w/max(mu,.08))); float od=mu>0.?cloudDepth(weatherAt(g,600.)):60., lit=exp(-od*.16)*smoothstep(-.02,.06,mu); vec3 sun=airSunAt(max(R,aSize.x),mu), sky=airSky(mu);
      L=(sky*.42+sun*(lit*(.10+.45*airPhM(dot(d,S)))+max(mu,0.)*.35/(1.+.04*od)))*.3183*1.6; if(mu>0.&&lit>.05) L+=sun*lit*bow(degrees(acos(clamp(-dot(d,S),-1.,1.))))*.055*smoothstep(0.,.25,wm)/max(wm,.25);
      vec3 hL,hT; airThrough(d,tm,hL,hT); L=L*hT*wm+hL*wm; } }
  // Water on the ground shines where one looks along it, and stands in its hollows (Puddles.h). A puddle is level whatever the ground under it is like, and its edge is that of its water.
  if(wet>.01&&end<900.&&textureLod(tex6,vUv,0.).a>.15){ float bent, x; vec3 n=groundPlane(along,x,bent), p=d*x; n*=sign(dot(n,up)); float level=max(-rise,.02), c=max(-dot(d,n),.02), foot=end*uMore.x/max(c,.05), real=stands(d,along);
    vec2 m=vec2(dot(p,uPondX.xyz),dot(p,uPondY.xyz)); float pool=0., round=length(m);
    if(uSoil.w>.5&&round<uPond.w){ vec3 g=uSoil.xyz+turn*p; m=uPond.xy+m*uPond.z; float fine=wN(g,64.)*.6+mix(.5,wN(g*4.,256.),smoothstep(.25,.05,foot))*.4, deep=textureLod(tex8,m,0.).r*POND; pool=smoothstep(.0,.03,deep-.035-.12*(1.-wet)+(fine-.5)*.09)*smoothstep(.0,.3,wet)*(1.-uFoot.z)*(1.-smoothstep(.8,1.,round/uPond.w)); m/=uPond.z; }
    // Drops that land on it leave rings, the slowest waves of water: they tilt its face and so what it mirrors. They are as real as the splashes of splash(), only more of them.
    float tilt=0.; if(pool>0.&&uMore.z>.01&&foot<.012) { vec2 look=normalize(vec2(dot(d,uPondX.xyz),dot(d,uPondY.xyz))+1e-5); for(int l=0;l<2;l++){ vec2 z=m*(l==0?3.6:5.3)+float(l)*.37, i=floor(z); float when=uMore.y*1.5+hN(i+float(l)*17.)*9., n=floor(when), ph=when-n; vec2 q=(z-i-.32-.36*vec2(hN(i+n*3.1),hN(i.yx-n*5.7)))/(l==0?3.6:5.3); float r=length(q), w=(r-.155*ph)/.017; tilt+=dot(q/max(r,1e-3),look)*sin(w*6.2832)*exp(-w*w)*(1.-ph)*(1.-ph)*step(hN(i-n*1.7),.25+uMore.z); } tilt*=.16*(1.-smoothstep(.004,.012,foot)); }
    float even=clamp(level+tilt,.01,1.), F=.02+.98*pow(1.-c,5.), film=mix(F*.10*wet*smoothstep(.6,.95,dot(n,up)),(.02+.98*pow(1.-even,5.))*.8,pool);
    // Looked at quite along it, what grows and lies on it hides its water. And only where the ground is what one sees: this depth is coarser than the ground as drawn and shone over the sky and the trees behind a crest.
    float here=smoothstep(.015,.10,c)*(1.-smoothstep(500.,900.,end))*(1.-smoothstep(.02,.08,bent))*(real>0.?1.-smoothstep(.03,.07,abs(real/x-1.)):1.); film*=here; pool*=here; vec3 s=airSky(mu)*.3183*1.1; if(pool>0.){ vec3 hL, hT; airHaze(normalize(d+up*(level+even)),1e30,hL,hT); float grey=dot(s,vec3(.3,.5,.2)); s=mix(mix(s,hL,.8),vec3(grey)*(.45+1.1*even),min(uSoil.w-1.,.9)); } s+=airSunAt(max(R,aSize.x),mu)*.02*aMist.w; float dark=pool*.45; L+=T*s*film; T*=1.-max(film,dark); tm=wm>.001?min(tm,end*.985):end*.985; wm=1.; }
  if(T>.998&&dot(L,vec3(1.))<.0005) discard; if(any(isnan(L))) discard; gl_FragDepth=lensDepth(min(tm,end*.985),along); o=vec4(rtsEncodeScene(L),1.-T); }
)";
    // uMore: metres up to the layer, how far down the last drops come, loss of light in the layer, 1/m, half the bend of the planet, 1/m. uFoot: how far the wind has carried them, m, do they end in the air, how much is shown. uSpot: the place, m.
    static constexpr const char* kVeilBlock=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,uFoot,uTurn[3],uSpot; }; in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler2D tex3;
)";
    static constexpr const char* kVeils=R"(
void main(){ vec3 d=lensRay(vUv), up=normalize(aEye.xyz); float along=lensAlong(d), end=lensFar(1.-textureLod(tex3,vUv,0.).r,along), rise=dot(d,up), flat_=max(1.-rise*rise,0.), bend=uMore.w*flat_, mu=dot(up,aTo.xyz);
  // Over the ground, without the height; the wind goes one way through the box of the noise, not east, which is another way at every place.
  vec3 way=mat3(uTurn[0].xyz,uTurn[1].xyz,uTurn[2].xyz)*(d-up*rise), here=uSpot.xyz+vec3(uFoot.x,0.,0.); float T=1., tm=0., wm=0., glow=0.;
  // Where the ray goes into the layer: rise*t+bend*t*t = up to it.
  float top=uMore.x<=0.?1.:2.*uMore.x/(rise+sqrt(max(rise*rise+4.*bend*uMore.x,1e-12))+1e-9), far=min(min(end,top),9e4);
  for(int i=0;i<STEPS;i++){ float t0=600.*exp(5.*float(i)/float(STEPS)), t1=600.*exp(5.*float(i+1)/float(STEPS)), t; if(t0>far) break; t1=min(t1,far); t=sqrt(t0*t1);
    float under=(uMore.x-t*(rise+bend*t))/uMore.y; if(under<=0.||under>=1.) continue; vec3 p=here+way*t; p.x+=under*under*uMore.y*.35;      // the lower, the slower and the further behind
    float a=wN(p/8000.,64.)*.65+wN(p/2000.,256.)*.35, fine=wN(p/500.,1024.)*.6+wN(p/250.,2048.)*.4, fall=smoothstep(.44,.66,a)*smoothstep(.12,.85,fine)*1.6, reach=uFoot.y>.5?1.-smoothstep(.25+.6*a,.45+.6*a,under):1.;
    float k=1.-exp(-fall*reach*uMore.z*.13*(t1-t0)*smoothstep(0.,.10,under)*smoothstep(1.,.8,t/top)); tm+=T*k*t; wm+=T*k; glow+=T*k*mix(.20,.52,under); T*=1.-k; if(T<.01) break; }
  // The lower side of the layer: light comes through it, less where it is deeper.
  if(uMore.x>0.&&top<min(end,1.6e5)){ vec3 p=here+way*top; float b=wN(p/8000.,64.)*.5+wN(p/4000.,128.)*.3+wN(p/1000.,512.)*.2, k=(1.-exp(-uMore.z*2200.))*smoothstep(-600.,600.,uMore.x+600.)*(1.-smoothstep(5e4,1.5e5,top)); tm+=T*k*top; wm+=T*k; glow+=T*k*(.30+.95*smoothstep(.28,.72,b)); T*=1.-k; }
  if(wm<.002) discard; tm/=wm; vec3 L=(airSky(mu)*.5+airSunAt(length(aEye.xyz),mu)*max(mu,0.)*.3)*.3183, hL, hT; L=mix(vec3(dot(L,vec3(.3,.5,.2))),L,.35)*aTint.rgb*glow; airThrough(d,tm,hL,hT); L=L*hT+hL*wm; if(any(isnan(L))) discard; gl_FragDepth=lensDepth(min(tm,end*.985),along); o=vec4(rtsEncodeScene(L),1.-T)*uFoot.z; }
)";
    // A column of dust: thin at the foot, wider and paler higher up, leaning a little. The way through it is worked out in one step.
    static constexpr const char* kDevils=R"(
uniform highp sampler2D tex3;
void main(){ vec3 d=lensRay(vUv), up=normalize(aEye.xyz), L=vec3(0.); float along=lensAlong(d), end=lensFar(1.-textureLod(tex3,vUv,0.).r,along), T=1., tm=1e9, mu=dot(up,aTo.xyz); vec3 light=(airSunAt(length(aEye.xyz),mu)*max(mu,0.)+airSky(mu))*.3183*vec3(.62,.43,.27);
  for(int i=0;i<3;i++){ vec4 q=i==0?uFoot:i==1?uEast:uNorth; if(q.w<=.5) continue; vec3 lean=normalize(up+.10*normalize(cross(up,q.xyz))); vec3 a=q.xyz, w=d-lean*dot(d,lean), v=a-lean*dot(a,lean); float ww=dot(w,w), t=dot(v,w)/max(ww,1e-6); if(t<=0.||t>end) continue; vec3 p=d*t-a; float h=dot(p,lean), tall=q.w*32.; if(h<0.||h>tall) continue; float k=h/tall, r=q.w*(.45+2.2*k+1.2*exp(-h/q.w*1.5)), b=length(p-lean*h); if(b>r*2.2) continue;
    float side=dot(p,normalize(cross(lean,d)))/r, n=vN(vec2(side*2.2+uMore.y*1.4,h/q.w*.9-uMore.y*.7))*.6+vN(vec2(side*5.+uMore.y*2.1,h/q.w*2.3-uMore.y*1.3))*.4, od=1.5*(.35+1.2*n)*exp(-b*b/(r*r)*1.6)*(1.-smoothstep(.55,1.,k))*(1.-.45*k), al=1.-exp(-od); vec3 hL,hT; airThrough(d,t,hL,hT); L+=T*al*(light*(.8+.35*side*sign(dot(cross(lean,d),aTo.xyz)))*hT+hL); T*=1.-al; tm=min(tm,t); }
  if(T>.997) discard; gl_FragDepth=lensDepth(min(tm,end*.995),along); o=vec4(rtsEncodeScene(L),1.-T); }
)";
};

} // namespace genesis::world
