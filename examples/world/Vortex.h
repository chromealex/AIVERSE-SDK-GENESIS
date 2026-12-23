#pragma once
// Tornadoes and hurricanes as PHYSIS of AIVERSE knows them: StormEvent, TornadoTrack and TornadoNature in a World of the engine of their own. PHYSIS says where a tornado
// goes, how it gathers strength and dies, what water and land do to it, what it tears up and how the wind blows round it; this scene only draws it (Twister.h, Clouds.h).
// No renderer here, so that all of it can move into the engine as it is. docs/weather.md
#include "engine/physis/PhysisTornado.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace genesis::world {

namespace vortex {
using aiverse::Real; using aiverse::Vec3; namespace ph=aiverse::physis;
inline Real real(double x) { return Real::fromRatio(std::int64_t(std::llround(x*4096)),4096); }

struct Wind { double east=0, up=0, south=0; double speed() const { return std::hypot(east,south); } };

/// The wind of a hurricane at so many metres east and south of its middle. PHYSIS lets the wind of one storm fall evenly to its rim; two of them, a tight one and a wide one,
/// add up to the measured shape (Holland 1980, WeatherRules::gale) within a fifth between the wall and 400 km.
inline Wind hurricane(double east, double south, double eye, bool north) {
    const auto storm=[&](double peak, double rim) {
        ph::StormEvent s; s.kind=ph::StormKind::Hurricane; s.eyeRadiusMeters=real(eye*1.25); s.outerRadiusMeters=real(eye*rim); s.heightMeters=real(16000); s.tangentialWind=real(peak); s.radialInflow=real(peak*.12); s.updraft=real(0); s.clockwise=north;
        return ph::stormContribution(s,{real(east),Real{},real(south)},0).wind;       // clockwise with the z axis to the south is against the clock on a map
    };
    const Vec3 v=storm(38,5.2)+storm(22,44); return {v.x.toDouble(),v.y.toDouble(),v.z.toDouble()};
}
} // namespace vortex

class Vortex {
public:
    static constexpr int kRate=20, kPieces=48;      // ticks a second, pieces in the air at most
    struct Piece { double east=0, up=0, south=0, size=.5; std::uint32_t id=0; };

    /// A tornado that begins now. Metres east and south of a middle that stays where it was put. wet: is there water at such a place. core: radius of the fiercest wind.
    void begin(double east, double south, double core, double tall, bool north, std::uint64_t seed, std::function<bool(double, double)> wet) {
        using namespace vortex; wet_=std::move(wet); world_=std::make_unique<aiverse::World>(); left_=0; ending_=false;
        ph::Settings grid; grid.originX=grid.originZ=-1; grid.width=grid.height=2; grid.cellSizeMeters=16384; grid.seed=seed; ph::initialize(*world_,grid);
        ph::StormEvent s; s.center={real(east),Real{},real(south)}; s.eyeRadiusMeters=real(core); s.outerRadiusMeters=real(core*9); s.heightMeters=real(tall*2.5); s.tangentialWind=real(75); s.updraft=real(38); s.radialInflow=real(14); s.clockwise=north;
        ph::TornadoTrack t; t.mode=ph::TornadoPathMode::Wander; t.speedPerTick=real(9./kRate); t.heading=real(double(seed%997)/997); t.turnPerTick=Real::fromRatio(1,900); t.rng=seed; t.rampTicks=14*kRate;
        t.boundsMin={real(east-420),Real{},real(south-420)}; t.boundsMax={real(east+420),Real{},real(south+420)}; t.maxDebris=kPieces; t.debrisPerTick=real(5./kRate); t.debrisMassKg=real(3); t.debrisAreaSqMeters=real(.5); t.debrisLifeTicks=16*kRate;
        auto n=ph::defaultTornadoNature(kRate); n.fire=false; n.scourPerTick=Real{}; n.emberPerTick=Real{};
        entity_=ph::spawnTornado(*world_,s,t,n);
    }
    /// It draws up again, as long as it took to come down.
    void end() {
        if (!world_ || ending_) return; ending_=true; auto* s=world_->tryGet<vortex::ph::StormEvent>(entity_); const auto* t=world_->tryGetConst<vortex::ph::TornadoTrack>(entity_); const auto* now=world_->resourceConst<vortex::ph::State>();
        if (s && t && now) { const auto age=now->tick-s->startTick; s->durationTicks=std::uint32_t(age+std::min<std::uint64_t>(age,t->rampTicks)+1); }
    }
    void clear() { world_.reset(); }
    /// Seconds go by. False: there is none, or it has died.
    bool step(double dt) {
        if (!world_) return false; left_=std::min(left_+dt*kRate,double(kRate)*2);
        for (;left_>=1;left_-=1) {
            vortex::ph::TornadoHooks h; h.secondsPerTick=aiverse::Real::fromRatio(1,kRate); h.user=this;
            h.waterDepth=[](void* me, aiverse::Real x, aiverse::Real z) { const auto& w=static_cast<Vortex*>(me)->wet_; return w && w(x.toDouble(),z.toDouble()) ? aiverse::Real::fromInt(5) : aiverse::Real{}; };
            vortex::ph::advanceEnvironmentWithStorms(*world_); vortex::ph::advanceTornadoes(*world_,h);
        }
        const auto* s=storm(); const auto* now=world_->resourceConst<vortex::ph::State>(); if (!s || !now || !s->enabled || (s->durationTicks && now->tick-s->startTick>=s->durationTicks)) { world_.reset(); return false; }
        return true;
    }
    bool on() const { return bool(world_); }
    /// How far it has come down, 0..1. A waterspout is weaker by nature and reaches the water all the same.
    double grown() const { const auto* t=world_ ? world_->tryGetConst<vortex::ph::TornadoTrack>(entity_) : nullptr; if (!t) return 0; const auto* n=nature(); return std::clamp(t->intensity.toDouble()/(n && n->waterspout ? n->spoutStrength.toDouble() : 1),0.,1.); }
    bool waterspout() const { const auto* n=nature(); return n && n->waterspout; }
    double east() const { return where().first; }
    double south() const { return where().second; }
    vortex::Wind wind(double east, double up, double south) const {
        if (!world_) return {}; using vortex::real; const auto v=vortex::ph::windWithStormsAt(*world_,{real(east),real(up),real(south)}); return {v.x.toDouble(),v.y.toDouble(),v.z.toDouble()};
    }
    /// What flies round it now, between two ticks too.
    std::vector<Piece> pieces() const {
        std::vector<Piece> out; const auto* f=world_ ? world_->resourceConst<vortex::ph::TornadoDebrisField>() : nullptr; if (!f) return out; const double dt=left_/kRate;
        for (const auto& p:f->pieces) if (p.airborne && out.size()<kPieces) out.push_back({p.position.x.toDouble()+p.velocity.x.toDouble()*dt,p.position.y.toDouble()+p.velocity.y.toDouble()*dt,p.position.z.toDouble()+p.velocity.z.toDouble()*dt,1+3*double(p.id*2654435761u>>20)/4096,p.id});
        return out;
    }

private:
    const vortex::ph::StormEvent* storm() const { return world_ ? world_->tryGetConst<vortex::ph::StormEvent>(entity_) : nullptr; }
    const vortex::ph::TornadoNature* nature() const { return world_ ? world_->tryGetConst<vortex::ph::TornadoNature>(entity_) : nullptr; }
    std::pair<double,double> where() const { const auto* s=storm(); const auto* t=world_ ? world_->tryGetConst<vortex::ph::TornadoTrack>(entity_) : nullptr; if (!s || !t) return {0,0}; return {s->center.x.toDouble()+t->lastMove.x.toDouble()*left_,s->center.z.toDouble()+t->lastMove.z.toDouble()*left_}; }
    std::unique_ptr<aiverse::World> world_; aiverse::Entity entity_{}; double left_=0; bool ending_=false; std::function<bool(double, double)> wet_;
};

} // namespace genesis::world
