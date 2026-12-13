#include "Organs.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }

struct Returns {
    Real digestion, exchange, transport, maintenance;
};

Returns returnsFor(const OriginForm& body,const Planet& planet,const Habitat& habitat,
                   Real food,Real oxygenDemand) {
    if (!planet.valid() || !(food>=Real{} && oxygenDemand>=Real{}) ||
        !(habitat.heat>=Real::fromInt(-274) && habitat.heat<=Real::fromInt(625)) ||
        body.lengthMm<=0 || body.depthMm<=0 || body.segments<=0)
        throw std::invalid_argument("Invalid organ budget inputs");

    // Solid foods offer a larger return on processing than dissolved food.
    Real processing{};
    switch (body.feeding) {
        case OriginFeeding::Absorb: processing=units(25); break;
        case OriginFeeding::Filter: processing=units(95); break;
        case OriginFeeding::Hunt: processing=units(155); break;
        case OriginFeeding::Graze: processing=units(210); break;
        default: throw std::invalid_argument("Unknown feeding type");
    }
    const auto fuel=food/(units(800)+food);
    const auto activity=oxygenDemand/(one+oxygenDemand);
    const auto oxygen=Real::fromRatio(atmosphere(planet).oxygenMilliPa,21065468);
    const auto depth=Real::fromRatio(body.depthMm,240);
    const auto distance=Real::fromRatio(body.lengthMm,900);
    const auto branches=Real::fromRatio(body.segments-1,7);
    const auto gravity=units(planet.gravityMilliG);
    const auto stress=habitat.heat-Real::fromInt(15);

    // Low partial pressure raises the value of more exchange surface at
    // equal available food. Distribution work grows with path length and load.
    const auto exchange=(units(30)+depth*units(70)+activity*units(165))*2/(one+oxygen);
    const auto transport=distance*units(110)+branches*units(45)
                        +depth*gravity*units(35)+activity*units(65);
    const auto maintenance=units(75)+(stress<Real{} ? -stress : stress)/2000;
    return {fuel*processing,fuel*std::min(exchange,units(215)),
            fuel*std::min(transport,units(200)),maintenance};
}

struct Function {
    Real mean{}, gain{}, upkeep{};
    Organs::Shares payoff{};
};

Function evaluate(const Organs::Shares& shares,Real benefit,Real maintenance) {
    Function f{};
    Real sum{};
    for (size_t i=0;i<shares.size();++i) {
        const auto share=shares[i];
        if (!(share>=Real{} && share<=one))
            throw std::invalid_argument("Invalid organ frequency");
        sum+=share;
        const auto x=Real::fromRatio(i,shares.size()-1);
        const auto gain=benefit*x*2/(one+x);
        const auto upkeep=x*(units(10)+maintenance*x);
        f.mean+=share*x;
        f.gain+=share*gain;
        f.upkeep+=share*upkeep;
        f.payoff[i]=gain-upkeep;
    }
    if (!(sum>=one-Real::fromRatio(1,10000) && sum<=one+Real::fromRatio(1,10000)))
        throw std::invalid_argument("Unnormalized organ frequencies");
    return f;
}

Organs::Shares selected(const Organs::Shares& shares,const Function& f) {
    Organs::Shares next{};
    Real total{};
    for (size_t i=0;i<shares.size();++i) {
        const auto advantage=f.payoff[i]-(f.gain-f.upkeep);
        const auto offspring=shares[i]*std::clamp(one+advantage*8,units(100),one*3);
        const auto moved=offspring*units(18);
        next[i]+=offspring-moved*2;
        next[i==0 ? 0 : i-1]+=moved;
        next[std::min(i+1,shares.size()-1)]+=moved;
        total+=offspring;
    }
    Real residue=one;
    for (auto& share:next) {
        share=share/total;
        residue-=share;
    }
    *std::max_element(next.begin(),next.end())+=residue;
    return next;
}
} // namespace

// GPU-TWIN: exempt — three seven-class tables for a single offline population.
OrganBudget organBudget(const Organs& p,const OriginForm& body,const Planet& planet,
                        const Habitat& habitat,Real food,Real oxygenDemand) {
    const auto r=returnsFor(body,planet,habitat,food,oxygenDemand);
    const auto d=evaluate(p.digestion,r.digestion,r.maintenance);
    const auto e=evaluate(p.exchange,r.exchange,r.maintenance);
    const auto t=evaluate(p.transport,r.transport,r.maintenance);
    return {d.gain+e.gain+t.gain,d.upkeep+e.upkeep+t.upkeep,d.mean,e.mean,t.mean};
}

// GPU-TWIN: exempt — one scalar selection step on the same three tables.
void advanceOrgans(Organs& p,const OriginForm& body,const Planet& planet,
                   const Habitat& habitat,Real food,Real oxygenDemand) {
    const auto r=returnsFor(body,planet,habitat,food,oxygenDemand);
    auto inherit=[&](const Organs::Shares& shares,Real benefit) {
        return selected(shares,evaluate(shares,benefit,r.maintenance));
    };
    p={inherit(p.digestion,r.digestion),inherit(p.exchange,r.exchange),
       inherit(p.transport,r.transport)};
}
} // namespace aiverse::genesis
