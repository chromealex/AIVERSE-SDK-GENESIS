#include "Origins.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }
Real fraction(Real x) { return std::clamp(x,Real{},one); }

struct Traits {
    int symmetry, limb, feeding, sensors, pairs, size, segments;
};

Traits representative(const Origins& p) {
    auto mode=[](const auto& a) {
        return int(std::max_element(a.begin(),a.end())-a.begin());
    };
    return {mode(p.symmetry),mode(p.limb),mode(p.feeding),mode(p.sensors),
            mode(p.pairs),mode(p.size),mode(p.segments)};
}

// A consumer samples the existing habitat without drawing down its stocks.
// Channel order follows OriginFeeding. Land access falls as open water rises.
struct HabitatBudget {
    std::array<Real,4> food;
    Real water, gravity, foliage, darkness, upkeep;
};
HabitatBudget resources(const Biosphere& b,const Planet& planet) {
    const auto ocean=units(b.climate.oceanPermille);
    const auto water=ocean*ocean*ocean*ocean;
    const auto foliage=b.community.producers;
    const auto oxygen=Real::fromRatio(atmosphere(planet).oxygenMilliPa,21065468);
    const auto assimilation=Real::fromRatio(planet.digestionPermille,750)*oxygen*2/(one+oxygen);
    const auto temperature=b.habitat.heat-Real::fromInt(15);
    const auto upkeep=units(65)+b.habitat.exposure/10+
                      (temperature<Real{} ? -temperature : temperature)/500;
    const auto darkness=fraction(one-b.habitat.light+units(b.climate.redPermille)-units(500));
    return {{b.cell.reserve*assimilation*16/10,
             (foliage+b.supply)*assimilation*(one-water),
             (b.cell.reserve+b.supply)*assimilation*water*15/10,
             b.community.grazers*assimilation*34/10},
            water,units(planet.gravityMilliG),foliage,darkness,upkeep};
}

// Gains from search area, propulsion and detection compete with maintenance,
// a load-bearing penalty and the energetic cost of moving more structures.
Real surplus(Traits t,const HabitatBudget& h,Real expectedPairs=-one) {
    const auto diet=static_cast<OriginFeeding>(t.feeding);
    const auto energy=h.food[t.feeding];
    const auto size=Real::fromRatio(t.size,6);
    const auto pairs=expectedPairs<Real{} ? Real::fromRatio(t.pairs,6) : expectedPairs;
    const auto segments=Real::fromRatio(t.segments,7), sensors=Real::fromRatio(t.sensors,4);
    const auto land=one-h.water;
    const auto load=land*h.gravity+h.water;
    const auto travel=diet==OriginFeeding::Absorb ? units(120) :
                      diet==OriginFeeding::Filter ? units(450) :
                      diet==OriginFeeding::Hunt ? units(1150) : one;
    const auto detection=h.darkness+(diet==OriginFeeding::Hunt ? one : units(150));
    const auto propulsion=std::array{
        land*(units(450)+h.gravity/2), h.water*units(1120),
        land*(units(170)+h.foliage*h.foliage*2)/h.gravity,
        h.darkness*(units(550)+detection/2)
    }[t.limb];
    const auto direction=t.symmetry ? energy*travel*units(180)-load*units(94) : Real{};
    const auto gain=energy*(units(525)+size*units(285)+segments*travel*units(240)
                            +pairs*propulsion*units(510)+sensors*detection*units(210));
    const auto cost=h.upkeep+size*size*load*units(210)+segments*segments*load*units(170)
                    +pairs*pairs*units(240)+pairs*units(41)+sensors*sensors*units(150);
    return gain+direction-cost;
}

// Marginal selection evaluated against the same parental background at each
// locus. Ordered traits move to adjacent bins, unordered ones can switch type.
template<size_t N>
void inherit(std::array<Real,N>& shares,Traits parent,int Traits::*field,
             const HabitatBudget& h,Real baseline,bool ordered=true,Real expectedPairs=-one) {
    std::array<Real,N> next{};
    Real sum{};
    for (size_t i=0;i<N;++i) {
        parent.*field=int(i);
        const auto advantage=surplus(parent,h,expectedPairs)-baseline;
        const auto offspring=shares[i]*std::clamp(one+advantage*4,units(100),one*5);
        if (ordered) {
            const auto variation=offspring*units(28);
            next[i] += offspring-variation*2;
            next[i==0 ? 0 : i-1] += variation;
            next[std::min(i+1,N-1)] += variation;
        } else {
            const auto variation=offspring*units(15);
            next[i] += offspring-variation*N;
            for (auto& f:next) f+=variation;
        }
        sum+=offspring;
    }
    Real residue=one;
    for (size_t i=0;i<N;++i) {
        shares[i]=next[i]/sum;
        residue-=shares[i];
    }
    *std::max_element(shares.begin(),shares.end())+=residue;
}
} // namespace

const char* name(OriginLimb limb) {
    switch (limb) {
        case OriginLimb::None: return "none";
        case OriginLimb::Pad: return "pad";
        case OriginLimb::Paddle: return "paddle";
        case OriginLimb::Strut: return "strut";
        case OriginLimb::Filament: return "filament";
    }
    throw std::invalid_argument("Unknown appendage type");
}
const char* name(OriginFeeding feeding) {
    switch (feeding) {
        case OriginFeeding::Absorb: return "absorb";
        case OriginFeeding::Graze: return "graze";
        case OriginFeeding::Filter: return "filter";
        case OriginFeeding::Hunt: return "hunt";
    }
    throw std::invalid_argument("Unknown feeding type");
}

Entity foundOrigins(World& world) {
    auto id=world.create();
    world.add<Origins>(id,Origins{});
    return id;
}

// GPU-TWIN: exempt — one offline population query, seven tables of 2–8 frequencies.
void advanceOrigins(World& world,Entity id,const Biosphere& b,const Planet& planet) {
    if (!world.has<Origins>(id) || !planet.valid() || !b.climate.valid())
        throw std::invalid_argument("Expected a consumer population and a valid habitat");
    auto& p=world.get<Origins>(id);
    if (!b.community.ecology.initialized || b.community.ecology.lastTick!=p.generation ||
        p.generation>=maxGenerations)
        throw std::invalid_argument("Advance the habitat once before its consumers");
    ++p.generation;
    if (!p.count) return;
    const auto parent=representative(p);
    const auto h=resources(b,planet);
    const auto energy=surplus(parent,h);
    p.energyMilli=int((energy*1000).toInt());
    const auto change=std::clamp((energy-p.abundance/5000)/2,units(-350),units(350));
    p.abundance=p.abundance*(one+change);
    p.count=int((p.abundance+units(500)).toInt());
    if (!p.count) {
        p.abundance=Real{};
        return;
    }
    inherit(p.symmetry,parent,&Traits::symmetry,h,energy);
    // A minority with appendages can already select a type when most have none.
    Real expectedPairs{};
    for (size_t i=1;i<p.pairs.size();++i) expectedPairs+=p.pairs[i]*i/6;
    inherit(p.limb,parent,&Traits::limb,h,surplus(parent,h,expectedPairs),false,expectedPairs);
    inherit(p.feeding,parent,&Traits::feeding,h,energy,false);
    inherit(p.sensors,parent,&Traits::sensors,h,energy);
    inherit(p.pairs,parent,&Traits::pairs,h,energy);
    inherit(p.size,parent,&Traits::size,h,energy);
    inherit(p.segments,parent,&Traits::segments,h,energy);
}

// GPU-TWIN: exempt — map seven modal traits to one exported body.
OriginForm originForm(const Origins& p) {
    if (!p.count) throw std::invalid_argument("No living consumer");
    const auto t=representative(p);
    const auto limb=t.pairs ? static_cast<OriginLimb>(1+t.limb) : OriginLimb::None;
    const int depth=60+t.size*30;
    const int width=100+t.size*34+(t.symmetry ? 0 : t.segments*18);
    const int length=width+(t.symmetry ? 80+t.segments*(35+t.size*6) : 0);
    const int reach=limb==OriginLimb::None ? 0 : limb==OriginLimb::Pad ? depth/2 :
                    limb==OriginLimb::Paddle ? depth : depth*3/2;
    return {t.segments+1,2*t.pairs,2*t.sensors,length,width,depth,reach,
            bool(t.symmetry),limb,static_cast<OriginFeeding>(t.feeding)};
}
} // namespace aiverse::genesis
