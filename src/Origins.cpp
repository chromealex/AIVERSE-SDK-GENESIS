#include "Physiology.h"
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

OriginForm form(Traits t) {
    const auto limb=t.pairs ? static_cast<OriginLimb>(1+t.limb) : OriginLimb::None;
    const int depth=60+t.size*30;
    const int width=100+t.size*34+(t.symmetry ? 0 : t.segments*18);
    const int length=width+(t.symmetry ? 80+t.segments*(35+t.size*6) : 0);
    const int reach=limb==OriginLimb::None ? 0 : limb==OriginLimb::Pad ? depth/2 :
                    limb==OriginLimb::Paddle ? depth : depth*3/2;
    return {t.segments+1,2*t.pairs,2*t.sensors,length,width,depth,reach,
            bool(t.symmetry),limb,static_cast<OriginFeeding>(t.feeding)};
}

// A consumer samples the existing habitat without drawing down its stocks.
// Channel order follows OriginFeeding. Land access falls as open water rises.
struct HabitatBudget {
    std::array<Real,4> food;
    Real water, gravity, foliage, darkness, upkeep, oxygen;
    const Planet* planet;
    const Habitat* habitat;
    const Organs* organs=nullptr;
    bool moving=false;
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
            water,units(planet.gravityMilliG),foliage,darkness,upkeep,oxygen,&planet,&b.habitat};
}

// Gains from search area, propulsion and detection compete with maintenance,
// a load-bearing penalty and the energetic cost of moving more structures.
Real baseSurplus(Traits t,const HabitatBudget& h,Real expectedPairs,Real access=Real::fromInt(1)) {
    const auto diet=static_cast<OriginFeeding>(t.feeding);
    const auto energy=h.food[t.feeding]*access;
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

// Sample all alternatives against the same, unmodified food stocks. One
// exchange unit represents different amounts of the four food sources.
int portions(int count,int feeding) {
    constexpr std::array consumersPerUnit{55,70,180,250};
    return 1+(count-1)/consumersPerUnit[feeding];
}

MetabolicStep budgetFor(Traits t,const HabitatBudget& h,Real pairs) {
    MetabolicStep report{};
    auto body=form(t);
    report.feeding=body.feeding;
    auto access=one;
    if (h.moving) {
        report.movement=movement(body,h.gravity,h.water,h.oxygen);
        // Slower foraging limits the useful share of a meal. Passive
        // absorption is independent of travel. Unused food remains spent.
        const auto active=std::array{Real{},units(550),units(350),units(900)}[t.feeding];
        access-=active*(one-report.movement.capacity);
    }
    report.base=baseSurplus(t,h,pairs,access);
    report.food=h.food[t.feeding]*access;
    if (h.organs)
        report.organs=organBudget(*h.organs,body,*h.planet,*h.habitat,report.food,
                                  report.movement.oxygenDemand);
    report.net=report.base+report.organs.gain-report.organs.upkeep-report.movement.cost;
    return report;
}

Real surplus(Traits t,const HabitatBudget& h,Real expectedPairs=-one) {
    if (!h.organs && !h.moving) return baseSurplus(t,h,expectedPairs);
    if (expectedPairs<Real{}) return budgetFor(t,h,expectedPairs).net;
    // Hidden limb types are selected in proportion to their expression.
    const auto n=std::clamp(expectedPairs*6,Real{},one*6);
    t.pairs=int(n.toInt());
    const auto lo=budgetFor(t,h,expectedPairs).net;
    const auto fraction=n-Real::fromInt(t.pairs);
    if (t.pairs>=6 || fraction==Real{}) return lo;
    ++t.pairs;
    return lo+(budgetFor(t,h,expectedPairs).net-lo)*fraction;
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
static void evolve(World& world,Entity id,const Biosphere& b,const Planet& planet,
                   Physiology* physiology,Organs* organs,Community* community) {
    if (!world.has<Origins>(id) || !planet.valid() || !b.climate.valid())
        throw std::invalid_argument("Expected a consumer population and a valid habitat");
    auto& p=world.get<Origins>(id);
    if (!b.community.ecology.initialized || b.community.ecology.lastTick!=p.generation ||
        p.generation>=maxGenerations)
        throw std::invalid_argument("Advance the habitat once before its consumers");
    if (!p.count) {
        ++p.generation;
        if (physiology) {
            physiology->last={};
            if (physiology->enabled.organs || physiology->enabled.movement || physiology->enabled.feedback)
                p.energyMilli=0;
        }
        return;
    }
    const auto parent=representative(p);
    auto h=resources(b,planet);
    h.organs=organs;
    h.moving=physiology && physiology->enabled.movement;
    if (community) {
        for (int i=0;i<4;++i) {
            const auto need=portions(p.count,i);
            const auto available=availableFood(*community,static_cast<OriginFeeding>(i));
            h.food[i]*=Real::fromRatio(std::min(need,available),need);
        }
    }
    auto report=budgetFor(parent,h,-one);
    report.parentCount=p.count;
    if (community) report.meal=reserveFood(*community,report.feeding,portions(p.count,parent.feeding));
    if (physiology) physiology->last=report;
    ++p.generation;
    const auto energy=report.net;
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
    if (organs) advanceOrgans(*organs,form(parent),planet,b.habitat,report.food,report.movement.oxygenDemand);
}

void advanceOrigins(World& world,Entity id,const Biosphere& b,const Planet& planet) {
    if (world.has<Physiology>(id)) throw std::invalid_argument("Expected the physiology step");
    evolve(world,id,b,planet,nullptr,nullptr,nullptr);
}

Entity foundPhysiology(World& world,Mechanisms enabled) {
    auto id=foundOrigins(world);
    world.add<Physiology>(id,Physiology{enabled});
    world.add<Organs>(id,Organs{});
    return id;
}

void advancePhysiology(World& world,Entity id,Biosphere& b,const Planet& planet) {
    if (!world.has<Physiology>(id) || !world.has<Organs>(id))
        throw std::invalid_argument("Missing physiology components");
    auto& state=world.get<Physiology>(id);
    evolve(world,id,b,planet,&state,state.enabled.organs ? &world.get<Organs>(id) : nullptr,
           state.enabled.feedback ? &b.community : nullptr);
}

// GPU-TWIN: exempt — map seven modal traits to one exported body.
OriginForm originForm(const Origins& p) {
    if (!p.count) throw std::invalid_argument("No living consumer");
    const auto t=representative(p);
    return form(t);
}
} // namespace aiverse::genesis
