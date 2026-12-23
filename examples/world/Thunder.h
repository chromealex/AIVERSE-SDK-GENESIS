#pragma once
// Lightning as PHYSIS of AIVERSE knows it (PhysisLightning.h): one thunderstorm bank over the eye in a small World of the engine. PHYSIS says when it strikes, what kind
// it is, where its ends are and how its channel bends; this scene only draws it (Rain.h). No renderer here. docs/weather.md
#include "Vortex.h"
#include "engine/physis/PhysisLightning.h"
#include <array>

namespace genesis::world {

class Thunder {
public:
    static constexpr int kRate=20, kPoints=74;          // ticks a second; the trunk and four branches with a break before each
    static constexpr double kWide=9000;                 // radius of the storm, m
    struct Point { double east=0, up=0, south=0, bright=0; };      // metres from `east`, the ground and `south` of its strike; bright 0: the line breaks here
    struct Strike {
        double east=0, south=0, up=0;                   // where one looks for it: its foot, or the middle of what stays in the clouds; metres from the eye, over the ground
        double heard=0, power=1; int flashes=1;         // metres to the nearest piece of the channel
        bool seen=false, along=false;                   // inside a cloud only its glow is seen; along: under the lid of the cloud
        std::array<Point,kPoints> points{}; int count=0;
    };

    void clear() { world_.reset(); }
    /// Seconds go by under a storm so strong, 0..1, whose cloud hangs so many metres over the ground. True: it has struck, `out` is the last stroke. high: of the eye over the ground.
    bool step(double dt, double storm, double base, double high, std::uint64_t seed, Strike& out) {
        using namespace vortex; if (storm<=.15 || base>18000) { left_=0; return false; }
        base=std::clamp(base,300.,15000.); if (!world_) begin(base,seed);
        auto* b=world_->tryGet<ph::WeatherBank>(entity_); b->strength=real(std::min(storm,1.)); b->cloudBaseMeters=real(base); b->heightMeters=real(base+9000);
        bool struck=false; left_=std::min(left_+dt*kRate,double(kRate)*2);
        for (;left_>=1;left_-=1) {
            ph::advanceEnvironmentWithWeather(*world_);
            if (ph::advanceLightning(*world_,kRate)) { out=drawn(world_->resourceConst<ph::LightningField>()->strikes.back(),base,high); struck=true; }
        }
        return struck;
    }
    /// For stills: a stroke to such a place, or along the clouds over it.
    static Strike put(double east, double south, double base, double high, bool along, std::uint64_t seed) {
        using namespace vortex; ph::LightningStrike s; s.id=1; s.seed=seed; s.flashes=3; s.kind=along ? ph::LightningKind::Crawler : ph::LightningKind::Ground;
        s.from=along ? aiverse::Vec3{real(east-2800),real(base),real(south-900)} : aiverse::Vec3{real(east+base*.2),real(base+400),real(south-base*.15)}; s.to=along ? aiverse::Vec3{real(east+2800),real(base),real(south+900)} : aiverse::Vec3{real(east),aiverse::Real{},real(south)};
        return drawn(s,base,high);
    }

private:
    void begin(double base, std::uint64_t seed) {
        using namespace vortex; world_=std::make_unique<aiverse::World>(); left_=0;
        ph::Settings grid; grid.originX=grid.originZ=-1; grid.width=grid.height=2; grid.cellSizeMeters=16384; grid.seed=seed; ph::initialize(*world_,grid);
        world_->setResource<ph::WeatherAir>(ph::weatherAirPreset(ph::WeatherAirKind::Water)); world_->setResource<ph::LightningField>(ph::LightningField{});
        ph::WeatherBank b; b.kind=ph::WeatherBankKind::Thunderstorm; b.radiusMeters=real(kWide); b.cloudBaseMeters=real(base); b.heightMeters=real(base+9000); b.strikesPerMinute=real(8); b.igniteChance=aiverse::Real{}; b.rampTicks=0;
        entity_=ph::addWeatherBank(*world_,b);
    }
    static Strike drawn(const vortex::ph::LightningStrike& s, double base, double high) {
        using namespace vortex; const auto of=[](const aiverse::Vec3& v) { return Point{v.x.toDouble(),v.y.toDouble(),v.z.toDouble(),1}; };
        Strike o; const Point a=of(s.from), b=of(s.to); o.power=s.power.toDouble(); o.flashes=int(s.flashes); o.seen=s.kind!=ph::LightningKind::Cloud; o.along=s.kind==ph::LightningKind::Crawler;
        o.heard=ph::thunderAt(s,{aiverse::Real{},real(high),aiverse::Real{}},aiverse::Real::fromInt(340),kRate).distanceMeters.toDouble();
        if (s.kind==ph::LightningKind::Ground) o={b.east,b.south,b.up,o.heard,o.power,o.flashes,true,false,{},0}; else { o.east=(a.east+b.east)/2; o.south=(a.south+b.south)/2; o.up=(a.up+b.up)/2; }
        if (!o.seen) return o;
        // PHYSIS lets it crawl anywhere in the lower quarter of the cloud; seen is what hangs out from under it, so it is hung there. What of the others is inside the cloud is not drawn.
        const auto bolt=ph::lightningBolt(s); const double lid=base-170;
        const auto point=[&](const aiverse::Vec3& v, double bright) { if (o.count>=kPoints) return; Point p=of(v); if (o.along) p.up=std::clamp(lid+(p.up-a.up)*.6,base*.45,base-30); else if (p.up>base+400) bright=0; o.points[std::size_t(o.count++)]={p.east-o.east,p.up,p.south-o.south,bright}; };
        for (std::size_t i=0;i<bolt.trunk.size();++i) point(bolt.trunk[i],o.along ? 1-.5*std::fabs(double(i)-16)/16 : 1);
        for (std::uint32_t k=0;k<bolt.branchCount;++k) { const auto& w=bolt.branches[k].points; point(w[0],0); for (std::size_t i=0;i<w.size();++i) point(w[i],.45*(1-double(i)/double(w.size()+1))); }
        return o;
    }
    std::unique_ptr<aiverse::World> world_; aiverse::Entity entity_{}; double left_=0;
};

} // namespace genesis::world
