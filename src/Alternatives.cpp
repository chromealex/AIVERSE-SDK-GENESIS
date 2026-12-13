#include "Alternatives.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
namespace eco=lib::mechanics;
constexpr int region=1;
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }
Real fraction(Real x) { return std::clamp(x,Real{},one); }
Real magnitude(Real x) { return x<Real{} ? -x : x; }
int rounded(Real x) { return int((x+units(500)).toInt()); }

void checkIndex(int i) {
    if (i<0 || i>=nicheCount) throw std::invalid_argument("Unknown alternative niche");
}
void validate(const Conditions& c) {
    for (auto v:{c.light,c.internal,c.water,c.clouds,c.nutrients,c.stress}) {
        if (!(v>=Real{} && v<=one)) throw std::invalid_argument("Invalid environmental index");
    }
    if (c.oxygenPpm<0 || c.oxygenPpm>1000000 || c.carbonDioxidePpm<0 ||
        c.carbonDioxidePpm>1000000-c.oxygenPpm)
        throw std::invalid_argument("Invalid gas fractions");
}

// Saturating access with a cost for maintaining a larger collector.
Real capture(Real x) { return units(500)+x/(units(450)+x); }
Real cost(Real x,Real stress) { return units(80)+stress/12+x*x*units(175); }

struct Payoff {
    Real gain{}, upkeep{};
    std::array<Real,7> net{};
};
Payoff evaluate(const AlternativeLine& line,Real energy,Real stress) {
    Payoff p{};
    for (size_t j=0;j<line.shares.size();++j) {
        const auto x=Real::fromRatio(j,line.shares.size()-1);
        const auto income=energy*capture(x), expense=cost(x,stress);
        p.net[j]=income-expense;
        p.gain+=line.shares[j]*income;
        p.upkeep+=line.shares[j]*expense;
    }
    return p;
}

void inherit(AlternativeLine& line,const Payoff& p) {
    std::array<Real,7> next{};
    Real total{};
    for (size_t j=0;j<next.size();++j) {
        const auto advantage=p.net[j]-(p.gain-p.upkeep);
        const auto weight=line.shares[j]*std::clamp(one+advantage*4,units(100),one*4);
        const auto moved=weight*units(20);
        next[j]+=weight-moved*2;
        next[j==0 ? 0 : j-1]+=moved;
        next[std::min(j+1,next.size()-1)]+=moved;
        total+=weight;
    }
    Real residue=one;
    for (auto& f:next) {
        f=f/total;
        residue-=f;
    }
    *std::max_element(next.begin(),next.end())+=residue;
    line.shares=next;
    line.investment=Real{};
    for (size_t j=1;j<next.size();++j) line.investment+=next[j]*j/6;
    line.investment=fraction(line.investment);
}
} // namespace

// GPU-TWIN: exempt — one scalar opportunity estimate for a single habitat.
Real nicheEnergy(const Conditions& c,int i) {
    checkIndex(i);
    validate(c);
    const auto support=c.nutrients/(units(150)+c.nutrients)*(one-c.stress*units(450));
    const auto interior=c.internal/(units(250)+c.internal);
    switch (static_cast<Niche>(i)) {
        case Niche::Photo: {
            const auto liquid=c.water*5/(one+c.water*4);
            const auto climate=fraction((Real::fromInt(80)-magnitude(c.temperature-Real::fromInt(20)))/45);
            const auto carbon=Real::fromRatio(c.carbonDioxidePpm,c.carbonDioxidePpm+50);
            return fraction(support*c.light*liquid*climate*carbon);
        }
        case Niche::Chemo: {
            const auto sheltered=c.water*(units(740)+c.clouds*units(180));
            const auto climate=fraction((Real::fromInt(200)-magnitude(c.temperature-Real::fromInt(40)))/100);
            return fraction(support*interior*sheltered*climate);
        }
        case Niche::Cloud: {
            const auto airborne=c.clouds*(one-c.water*units(750));
            const auto climate=fraction((Real::fromInt(240)-magnitude(c.temperature))/120);
            const auto source=c.internal/(units(150)+c.internal)*units(850)+c.light*units(300);
            return fraction(support*airborne*climate*source);
        }
    }
    throw std::invalid_argument("Unknown alternative niche");
}

int alternativeCount(const Alternatives& state,int i) {
    checkIndex(i);
    return int(eco::ecologyCount(state.ecology,region,i+1));
}

// GPU-TWIN: exempt — one region, three seven-class tables. The shared engine
// owns population dynamics and fractional carry; only the rates are local.
LifeFlux advanceAlternatives(Alternatives& state,const Conditions& c,NicheEvents births,int tick) {
    const auto& clock=state.ecology;
    if (tick<1 || tick>maxGenerations || tick!=(clock.initialized ? clock.lastTick+2 : 1))
        throw std::invalid_argument("Expected the next alternative ecology tick");
    validate(c);
    std::array<Real,nicheCount> energy{}, demand{};
    Real requested{};
    for (int i=0;i<nicheCount;++i) {
        auto& line=state.lines[i];
        if (births[i] && line.extinctAt<0 && !alternativeCount(state,i)) {
            state.ecology.populations[{region,i+1}]={120,0};
            line.shares[2]=one;
            line.investment=Real::fromRatio(1,3);
        }
        energy[i]=nicheEnergy(c,i);
        demand[i]=energy[i]*capture(line.investment)*alternativeCount(state,i)/18000;
        requested+=demand[i];
    }

    // One simultaneous allocation for all competing lines before any births
    // or deaths. In particular, changing iteration order cannot claim a stock.
    const auto access=c.nutrients>Real{} ? c.nutrients/(c.nutrients+requested*3) : Real{};
    LifeFlux flux{};
    flux.consumed=std::min(c.nutrients,requested*access);
    flux.recycled=flux.consumed*units(450);
    const auto photos=demand[int(Niche::Photo)]*access;
    if (c.water>Real{} && c.carbonDioxidePpm>0)
        flux.fixationPpm=std::min({15,c.carbonDioxidePpm,rounded(photos*600)});
    if (c.oxygenPpm>0) flux.respirationPpm=std::min({7,c.oxygenPpm,rounded(photos*160)});

    eco::EcologyDefs defs;
    defs.periodTicks=1;
    auto& local=defs.regions[region];
    local.id=region;
    std::array<Payoff,nicheCount> payoffs{};
    for (int i=0;i<nicheCount;++i) {
        const auto supply=energy[i]*access;
        auto& p=payoffs[i];
        p=evaluate(state.lines[i],supply,c.stress);
        auto& species=defs.species[i+1];
        species.id=i+1;
        species.growthMilli=70+rounded(p.gain*500);
        species.mortalityMilli=70+rounded(p.upkeep*500);
        local.capacity[i+1]=rounded(supply*4800);
    }
    Random unused; // Birth noise is disabled.
    const auto report=eco::stepEcology(defs,state.ecology,tick-1,{},unused);
    if (!report) throw std::logic_error("Invalid alternative ecology state");
    for (const auto& change:report->changes) {
        const auto i=change.species-1;
        if (change.after>0) inherit(state.lines[i],payoffs[i]);
        else if (change.before>0) state.lines[i].extinctAt=tick;
    }
    return flux;
}
} // namespace aiverse::genesis
