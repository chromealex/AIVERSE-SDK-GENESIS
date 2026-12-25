#include "Movement.h"
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }

// Speeds in body lengths per second, then effective ground resistance.
// These are hypotheses about the five body plans, independent of planet names.
struct Drive {
    Real walk, swim, resistance;
};
Drive drive(OriginLimb limb) {
    switch (limb) {
        case OriginLimb::None:     return {units(180),units(320),units(340)};
        case OriginLimb::Pad:      return {units(970),units(380),units(95)};
        case OriginLimb::Paddle:   return {units(310),units(1280),units(270)};
        case OriginLimb::Strut:    return {units(1260),units(270),units(83)};
        case OriginLimb::Filament: return {units(620),units(810),units(190)};
    }
    throw std::invalid_argument("Unknown locomotor structure");
}

Real activity(OriginFeeding diet) {
    switch (diet) {
        case OriginFeeding::Absorb: return units(110);
        case OriginFeeding::Graze:  return units(880);
        case OriginFeeding::Filter: return units(740);
        case OriginFeeding::Hunt:   return units(1350);
    }
    throw std::invalid_argument("Unknown foraging strategy");
}
} // namespace

// GPU-TWIN: exempt — bounded scalar query per variant in one offline population.
Movement movement(const OriginForm& body,Real gravity,Real water,Real oxygen) {
    if (!(gravity>=units(100) && gravity<=one*5 && water>=Real{} && water<=one &&
          oxygen>=Real{} && oxygen<=one*475))
        throw std::invalid_argument("Invalid movement environment");
    if (body.segments<1 || body.segments>8 || body.appendages<0 || body.appendages>12 ||
        body.appendages%2 || body.lengthMm<1 || body.lengthMm>2000 ||
        body.widthMm<1 || body.widthMm>2000 || body.depthMm<1 || body.depthMm>2000 ||
        body.reachMm<0 || body.reachMm>body.depthMm*2 ||
        (body.appendages==0)!=(body.limb==OriginLimb::None) ||
        (body.appendages==0)!=(body.reachMm==0))
        throw std::invalid_argument("Invalid consumer body");

    // Body contractions provide a slow baseline even without appendages.
    // The benefit of additional paired propulsors saturates.
    const auto bare=drive(OriginLimb::None);
    const auto d=drive(body.limb);
    const auto use=Real::fromRatio(body.appendages,body.appendages+2);
    const auto land=one-water;
    const auto walk=bare.walk+use*(d.walk-bare.walk);
    const auto swim=bare.swim+use*(d.swim-bare.swim);
    const auto length=units(body.lengthMm);
    const auto pace=activity(body.feeding)*(body.bilateral ? one : units(820));
    const auto target=length*pace*(land*walk+water*swim)/(one+land*(gravity-one)*units(300));

    // Specific mechanical power is linear in speed for ground support and
    // residual weight in water. Fluid drag and appendage swing scale as v^3.
    const auto resistance=bare.resistance+use*(d.resistance-bare.resistance);
    const auto support=units(9810)*gravity*(land*resistance+water*units(15));
    const auto reach=Real::fromRatio(body.reachMm,body.depthMm);
    const auto limbs=Real::fromRatio(body.appendages,12);
    const auto drag=(body.bilateral ? units(420) : units(860))*(one+limbs*reach/3);
    const auto cubic=(water*drag*3/4+limbs*reach*reach*units(60))/length;
    // At 25% efficiency, 4 W/kg of reference metabolic power covers 1 W/kg
    // of mechanical work. Substitute powers in that unit directly.
    auto demand=[&](Real v) { return v*(support+cubic*v*v); };
    const auto requested=demand(target);
    const auto available=oxygen*(one-water*units(300));
    Real capacity=one;
    if (available==Real{}) return {Real{},Real{},requested,Real{}};
    if (available==Real{}) return {Real{},Real{},requested,Real{}};
    if (available<requested) {
        // Keep the feasible endpoint of a monotone bracket. Bound the work
        // independently of the numeric mode. Never divide by the oxygen level.
        Real low{}, high=one;
        for (int i=0;i<12;++i) {
            const auto mid=(low+high)/2;
            if (demand(target*mid)<=available) low=mid;
            else high=mid;
        }
        capacity=low;
    }
    const auto speed=target*capacity;
    return {speed,demand(speed)/6,requested,capacity};
}
} // namespace aiverse::genesis
