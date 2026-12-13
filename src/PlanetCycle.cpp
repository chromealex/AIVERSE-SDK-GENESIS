#include "PlanetCycle.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real units(int n) { return Real::fromRatio(n,1000); }
Real fraction(Real value) { return std::clamp(value,Real{},one); }

void validate(const Scenario& s,int interior,int oxygen,int carbon) {
    if (!s.planet.valid() || !s.climate.valid() || interior<0 || interior>1000 ||
        oxygen<0 || carbon<0 || int64_t(oxygen)+carbon+s.planet.argonPpm>1000000)
        throw std::invalid_argument("Invalid initial environment or dry gas mixture");
}

// Planet temperature is the mean of the chosen level. Account only for the
// extra heat and the change in greenhouse forcing relative to this reference.
void climate(PlanetCycle& state,const Scenario& s) {
    auto& h=state.conditions;
    const auto& p=s.planet;
    const auto& c=s.climate;
    auto greenhouse=[](int ppm){ return Real::fromRatio(ppm,ppm+1500); };
    const auto pressure=Real::fromRatio(p.pressurePa,p.pressurePa+25000);
    const auto retained=fraction(Real::fromRatio(p.pressurePa,15000));
    const auto delta=greenhouse(h.carbonDioxidePpm)-greenhouse(p.carbonDioxidePpm);
    h.temperature=std::max(Real::fromInt(-273),Real::fromInt(p.temperatureC)+state.heatExcess+
                            delta*pressure*20);
    const int initialRise=state.gasLayer ? 24 : 270;
    h.internal=fraction(units(state.interiorPermille)/3+state.heatExcess*2/(initialRise*3));

    const auto flux=orbitalFlux(p);
    const auto day=c.locked ? units(280) : Real::fromRatio(264,240+p.dayHours);
    const auto attenuation=state.gasLayer ? Real::fromRatio(150000,150000+p.pressurePa) : one;
    const auto light=flux*units(p.lightPermille)*day*attenuation;
    h.light=light/(light+units(500));
    const auto radiation=flux*units(c.radiationPermille);
    h.stress=radiation/(radiation+one+units(c.magneticPermille)*3);

    if (state.gasLayer) {
        // Suspended material can be present without surface water or free O2.
        h.water={};
        h.clouds=pressure*Real::fromRatio(4500000,4500000+p.pressurePa);
    } else {
        const auto rain=Real::fromRatio(c.rainMm,c.rainMm+720);
        const auto vapor=Real::fromRatio(p.waterVaporPpm,p.waterVaporPpm+10000);
        const auto wet=fraction(units(c.oceanPermille)*units(580)+rain*units(590)+vapor*units(80));
        const auto liquid=fraction((h.temperature+Real::fromInt(25))/25)*
                          fraction((Real::fromInt(110)-h.temperature)/50);
        h.water=wet*retained*liquid;
        h.clouds=pressure*(rain+vapor)/2;
    }
}

void gases(PlanetCycle& state,const Scenario& s,const LifeFlux& previous) {
    auto& h=state.conditions;
    const auto& p=s.planet;
    // Simultaneous withdrawals: newly released gas cannot be used twice
    // within the same tick. The two conversions preserve the dry gas sum.
    const bool present=p.pressurePa>0;
    state.fixedPpm=present ? std::min(h.carbonDioxidePpm,previous.fixationPpm) : 0;
    state.respiredPpm=present ? std::min(h.oxygenPpm,previous.respirationPpm) : 0;
    const int oxygen=h.oxygenPpm-state.respiredPpm;
    const int carbon=h.carbonDioxidePpm-state.fixedPpm;
    // Loss is proportional to exposed stock. A stronger field or gravity
    // reduces escape. Carry fractional losses until they remove a whole ppm.
    const int escape=int((h.stress*Real::fromRatio(1000,p.gravityMilliG)*6).toInt());
    const int weather=int((h.water*3).toInt());
    auto loss=[&](int stock,int rate,int& carry) {
        if (!present || stock==0) {
            carry=0;
            return stock;
        }
        const int milli=stock*rate+carry;
        carry=milli%1000;
        return milli/1000;
    };
    state.lostOxygenPpm=loss(oxygen,2+escape,state.oxygenLossCarry);
    state.lostCarbonPpm=loss(carbon,1+escape+weather,state.carbonLossCarry);
    h.oxygenPpm=oxygen+state.fixedPpm-state.lostOxygenPpm;
    h.carbonDioxidePpm=carbon+state.respiredPpm-state.lostCarbonPpm;
    const int room=1000000-p.argonPpm-h.oxygenPpm-h.carbonDioxidePpm;
    state.releasedCarbonPpm=present && !state.gasLayer ? std::min(room,int((h.internal*34).toInt())) : 0;
    h.carbonDioxidePpm+=state.releasedCarbonPpm;
}
} // namespace

// GPU-TWIN: exempt — one scalar condition record per offline scenario.
PlanetCycle startCycle(const Scenario& s,bool gasLayer,int interiorPermille,int initialOxygenPpm) {
    validate(s,interiorPermille,initialOxygenPpm,s.planet.carbonDioxidePpm);
    PlanetCycle state{};
    state.gasLayer=gasLayer;
    state.interiorPermille=interiorPermille;
    state.heatExcess=units(interiorPermille)*(gasLayer ? 24 : 270);
    auto& h=state.conditions;
    // Below pressure resolution there is no available atmospheric reservoir.
    if (s.planet.pressurePa>0) {
        h.oxygenPpm=initialOxygenPpm;
        h.carbonDioxidePpm=s.planet.carbonDioxidePpm;
    }
    climate(state,s);
    h.nutrients=s.planet.pressurePa ? units(350) : Real{};
    return state;
}

// GPU-TWIN: exempt — one gas and resource ledger for one offline region.
void advancePlanet(PlanetCycle& state,const Scenario& s,const LifeFlux& previous,int tick) {
    auto& h=state.conditions;
    validate(s,state.interiorPermille,h.oxygenPpm,h.carbonDioxidePpm);
    if (tick<1 || tick>maxGenerations || tick!=state.tick+1 ||
        !(previous.consumed>=Real{} && previous.consumed<=one) ||
        !(previous.recycled>=Real{} && previous.recycled<=one) ||
        previous.fixationPpm<0 || previous.respirationPpm<0)
        throw std::invalid_argument("Expected the next planetary tick and nonnegative life flux");

    gases(state,s,previous);
    state.heatExcess-=state.heatExcess/(state.gasLayer ? 48 : 24);
    climate(state,s);
    state.consumed=std::min(h.nutrients,previous.consumed);
    h.nutrients-=state.consumed;
    state.recycled=std::min(one-h.nutrients,previous.recycled);
    h.nutrients+=state.recycled;
    const auto supply=h.internal*units(48)+h.water*units(51)+h.clouds*units(19);
    const auto loss=units(6)+h.stress*units(9);
    const auto retention=fraction(Real::fromRatio(s.planet.pressurePa,15000));
    h.nutrients=fraction(h.nutrients*(one-loss)+(one-h.nutrients)*supply)*retention;
    state.tick=tick;
}
} // namespace aiverse::genesis
