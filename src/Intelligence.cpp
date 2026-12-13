#include "Intelligence.h"
#include "Cofactors.h"
#include "ElementCycle.h"
#include "Geochemistry.h"
#include "OxygenSinks.h"
#include <algorithm>
#include <bit>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int scale=1000000;
void validate(const EarthInputs& x) {
    for (int v:{x.interiorPermille,x.lightPermille,x.stressPermille,x.inventory[0],
                x.inventory[1],x.inventory[2],
                x.challengePermille,x.transmissionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Expected index 0..1000");
    const auto& y=x.history;
    if (y.geography<0 || y.geography>1 || y.shortEvents<0 || y.shortEvents>1 ||
        ((y.geography || y.shortEvents) && !y.enabled) ||
        y.heatDays<1 || y.heatDays>3650 || y.dustDays<1 || y.dustDays>3650 ||
        y.stepDays<1 || y.stepDays>30 || y.acutePermille<0 || y.acutePermille>1000)
        throw std::invalid_argument("Invalid geography or event time scale");
    if (y.regionalClimate<0 || y.regionalClimate>1 || (y.regionalClimate && !y.geography) ||
        y.transportPermille<0 || y.transportPermille>1000 ||
        (!y.enabled && (y.outgasPermille || y.splitCrust)))
        throw std::invalid_argument("Invalid regional climate, crust or gas mode");
    for (int v:{y.airPermille,y.currentPermille,y.migrationPermille,y.crustEvolutionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid circulation or crust rate");
    if (y.rotationPermille<0 || y.rotationPermille>5000 || y.regionalLife<0 || y.regionalLife>1 ||
        (!y.regionalClimate && (y.airPermille || y.currentPermille || y.regionalLife)) ||
        (y.crustEvolutionPermille && !y.splitCrust))
        throw std::invalid_argument("Invalid circulation settings or missing regional climate or crust");
    for (int v:{y.driftPermille,y.mixingPermille,y.exposedIronPermille,y.ironReleasePermille,y.cooperationPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid transition rate");
    for (int v:{y.geneticIsolation,y.spatialChemistry,y.multicellularity})
        if (v<0 || v>1) throw std::invalid_argument("Invalid transition switch");
    if ((y.transitions && (!y.enabled || !y.regionalClimate)) ||
        (!y.transitions && (y.geneticIsolation || y.spatialChemistry || y.multicellularity || y.exposedIronPermille!=1000)) ||
        (!y.regionalLife && (y.geneticIsolation || y.spatialChemistry)))
        throw std::invalid_argument("Transitions require regional climate and local processes require regional life");
    for (int v:{y.variationPermille,y.organizationPermille,y.feedingPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid complexity index");
    if (y.inheritance<0 || y.inheritance>1 || y.development<0 || y.development>1 ||
        ((y.inheritance || y.development) && (!y.transitions || !y.multicellularity)) ||
        (y.feedingPermille && (!y.development || !y.regionalLife)))
        throw std::invalid_argument("Expected transition inputs and regional consumers with development");
    for (int v:{y.organicBurialPermille,y.assimilationPermille,y.respirationVariationPermille,y.earlyH2Permille,y.lateH2Permille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid carbon or respiration rate");
    for (int v:{y.volcanicCO2Mmol,y.volcanicH2Mmol})
        if (v<0 || v>100000 || (v && !y.enabled)) throw std::invalid_argument("Invalid volcanic reserve");
    if (y.biomass<0 || y.biomass>1 || y.respirationEvolution<0 || y.respirationEvolution>1 ||
        (y.biomass && (!y.regionalLife || !x.geology.cycles)) || (y.respirationEvolution && !y.biomass))
        throw std::invalid_argument("Respiration needs biomass and biomass needs regional life and cycles");
    for (int v:{y.ventReservePermille,y.ventRatePermille,y.chemosynthesisPermille,
                y.membraneVariationPermille,y.nutrientRecyclingPermille,y.abioticPermille,
                y.assemblyPermille,y.copyingPermille,y.fidelityPermille,y.decayPermille,y.selectionPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid origin rate");
    validateProcesses(y.process);
    if (y.process.processes && !y.prebiotic)
        throw std::invalid_argument("Earth processes require prebiotic accounting");
    if (y.assemblySteps<1 || y.assemblySteps>512)
        throw std::invalid_argument("Invalid prebiotic assembly duration");
    for (int v:{y.prebiotic,y.transferToLife,y.membranes,y.oceanOxygen,y.nutrientCycles})
        if (v<0 || v>1) throw std::invalid_argument("Invalid origin switch");
    if ((y.prebiotic || y.membranes || y.oceanOxygen || y.nutrientCycles || y.ventReservePermille || y.chemosynthesisPermille)
        && (!y.biomass || !y.transitions))
        throw std::invalid_argument("Early ecosystem processes require biomass and transitions");
    const auto& g=x.geology;
    if (x.history.enabled && (!g.enabled || x.history.iceFeedbackPermille<0 ||
                              x.history.iceFeedbackPermille>1000))
        throw std::invalid_argument("Invalid planetary history or ice feedback");
    if (!g.enabled && (x.elements.ferrousMmol || x.elements.reducedHydrogenMmol))
        throw std::invalid_argument("Geological stocks require geochemistry");
    if (g.cycles<0 || g.cycles>1 || g.ironRate<0 || g.ironRate>10000 ||
        g.hydrogenRate<0 || g.hydrogenRate>10000)
        throw std::invalid_argument("Invalid geochemistry controls");
    for (int v:{g.weatheringPermille,g.burialPermille,g.recyclingPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid cycle rate");
    for (int i=0;i<int(periodicTable.size());++i)
        for (int v:{g.settling[i],g.release[i],g.solute[i]})
            if (v<0 || v>1000 || (v && i==elementIndex("P")))
                throw std::invalid_argument("Invalid transport rate or P reserved for nutrient cycle");
    if (x.pressurePa<0 || x.pressurePa>10000000 || x.temperatureC< -273 ||
        x.temperatureC>600 || (!x.pressurePa && x.oxygenPpm) ||
        x.photoCapacity<0 || x.photoCapacity>10000 ||
        x.chemicalCapacity<0 || x.chemicalCapacity>10000)
        throw std::invalid_argument("Invalid planetary or energy setting");
}

// GPU-TWIN: exempt — validate a bounded scenario schedule before creating the entity.
void validatePulses(const EarthInputs& x) {
    const auto& g=x.geology;
    if (g.pulseCount<0 || g.pulseCount>int(g.pulses.size()) || (g.pulseCount && !g.enabled))
        throw std::invalid_argument("Invalid geological event count or mode");
    int p=x.elements.mmol[elementIndex("P")], h=x.elements.reducedHydrogenMmol, c=x.co2Stock;
    for (int i=0;i<g.pulseCount;++i) {
        const auto& v=g.pulses[i];
        if ((v.kind!=PulseKind::Impact && v.kind!=PulseKind::Eruption) ||
            v.tick<1 || v.tick>maxGenerations || v.heatMilliK<0 || v.heatMilliK>200000 ||
            v.dimmingPermille<0 || v.dimmingPermille>1000 ||
            (!g.cycles && v.phosphorusMmol) ||
            (v.kind==PulseKind::Impact && (v.h2Mmol || v.co2Mmol)))
            throw std::invalid_argument("Invalid impact or eruption settings");
        for (int stock:{v.phosphorusMmol,v.co2Mmol,v.h2Mmol})
            if (stock<0 || stock>100000) throw std::invalid_argument("Invalid pulse stock");
        p+=v.phosphorusMmol;
        h+=v.h2Mmol;
        c+=v.co2Mmol;
    }
    if (p>10000000 || h>1000000 || c>1000000)
        throw std::invalid_argument("Cumulative pulse supply exceeds stock limit");
    if (!g.pulseCount || x.history.shortEvents) return;
    int heat=0, interior=270*x.interiorPermille;
    for (int t=1;t<=maxGenerations;++t) {
        interior-=(interior+23)/24;
        heat/=2;
        for (int i=0;i<g.pulseCount;++i)
            if (g.pulses[i].tick==t) heat+=g.pulses[i].heatMilliK;
        if (273150+1000*x.temperatureC+interior+heat>1200000)
            throw std::invalid_argument("Combined pulse exceeds solvent temperature domain");
    }
}

// GPU-TWIN: exempt — scalar boundary conditions for one offline geological box.
void applyPulses(EarthExperiment& e,Redox& r,Geochemistry& g,OxygenSinks& s,int tick,
                 const PlanetHistory* history) {
    const auto* natural=history ? &history->events : nullptr;
    const auto& cfg=e.input.geology;
    PulseEffects next{};
    if (!e.input.history.shortEvents) {
        next.heatMilliK=e.effects.heatMilliK/2;
        next.dimmingPermille=e.effects.dimmingPermille/2;
    }
    for (int i=0;i<cfg.pulseCount;++i) {
        const auto& v=cfg.pulses[i];
        if (v.tick!=tick) continue;
        if (v.kind==PulseKind::Impact) ++next.impacts;
        else ++next.eruptions;
        next.heatMilliK+=v.heatMilliK;
        next.dimmingPermille=std::min(1000,next.dimmingPermille+v.dimmingPermille);
        next.addedPMmol+=v.phosphorusMmol;
        next.addedCO2Mmol+=v.co2Mmol;
        next.addedH2Mmol+=v.h2Mmol;
    }
    if (natural) {
        next.impacts+=natural->impacts;
        next.eruptions+=natural->eruptions;
        next.heatMilliK+=natural->heatMilliK;
        next.dimmingPermille=std::min(1000,next.dimmingPermille+natural->dimmingPermille);
        next.addedPMmol+=natural->phosphorusMmol;
        next.addedCO2Mmol+=natural->co2Mmol+history->gases.releasedCO2Mmol+history->volcanic.co2Mmol;
        next.addedH2Mmol+=natural->h2Mmol+history->gases.releasedH2Mmol+history->volcanic.h2Mmol;
    }
    next.lightPermille=e.input.lightPermille*(1000-next.dimmingPermille)/1000;
    next.totalPMmol=e.effects.totalPMmol+next.addedPMmol;
    g.rockPMmol+=next.addedPMmol;
    g.totalPMmol+=next.addedPMmol;
    r.carbonDioxide+=next.addedCO2Mmol;
    r.externalCO2Mmol+=next.addedCO2Mmol;
    s.reducedHydrogenMmol+=next.addedH2Mmol;
    s.externalH2Mmol+=next.addedH2Mmol;
    e.effects=next;
}

void first(int& time,bool condition,int tick) {
    if (time<0 && condition) time=tick;
}

// GPU-TWIN: exempt — five competing trait classes in a single offline guild.
void selectStrategies(Cognition& c,int challenge) {
    std::array<std::int64_t,5> weights{};
    std::int64_t sum=0;
    for (int i=0;i<5;++i) {
        // Activity helps with patchy resources. Each additional capability
        // has increasing maintenance cost. Savings benefit only planning types.
        const int advantage=challenge*c.support/5000;
        const int saved=i>=3 ? 40-c.culture.cost : 0;
        const int fitness=1000+i*advantage-12*i*i+saved;
        const auto w=std::int64_t(c.shares[i])*fitness;
        const auto moved=w/100;
        weights[i]+=w-2*moved;
        weights[std::max(0,i-1)]+=moved;
        weights[std::min(4,i+1)]+=moved;
        sum+=w;
    }
    int residue=scale;
    for (int i=0;i<5;++i) {
        c.shares[i]=int(weights[i]*scale/sum);
        residue-=c.shares[i];
    }
    *std::max_element(c.shares.begin(),c.shares.end())+=residue;
}

void consumers(Cognition& c,const EarthExperiment& e,const Redox& r,const Biochemistry& b,int pressurePa,
               PlanetHistory* h,int chemical,int aerobicWork) {
    const auto& y=e.input.history;
    const int tick=r.tick;
    for (int i=0;i<4;++i) first(c.firstLife,bioCount(b,i)>0,tick);
    first(c.firstOxygen,r.oxygenPpm>0,tick);
    // Only the water-based, oxygen-consuming route is under test here.
    // Utilization depends on partial pressure, not on the mixing ratio alone.
    const int pa=int(std::int64_t(pressurePa)*r.oxygenPpm/scale);
    const int food=std::min(1000,bioCount(b,0)+bioCount(b,1));
    const int aerobic=std::min(aerobicWork/20,int(std::int64_t(pa)*1000/(pa+5000)));
    int capacity=std::min({food,e.liquid[0],aerobic});
    if (y.multicellularity) {
        const int basal=std::max(b.photoActivity,bioCount(b,1) ? chemical : 0);
        auto& m=h->multicell;
        advanceMulticellularity(m,tick,food,e.liquid[0],basal,aerobic,
                                e.input.challengePermille,y.cooperationPermille);
        capacity=std::min(capacity,m.supportPermille);
        if (y.inheritance || y.development) {
            h->selectionEnergy=std::max(basal,aerobic);
            if (y.biomass) h->selectionEnergy=std::min(h->selectionEnergy,h->biomass.supportPermille);
            // Normalize an observed 5% loss per geological step to full selection.
            h->selectionPressure=std::min(1000,20*b.web.pressurePermille);
            if (y.development) {
                // Express the preceding distribution before selecting descendants.
                const int cooperation=y.inheritance ? h->traits.cooperationPermille : 1000;
                const int specialization=y.inheritance ? h->traits.specializationPermille : 1000;
                advanceOrganization(h->development,m,cooperation,specialization,
                                    h->selectionEnergy,e.liquid[0],food,y.organizationPermille);
                capacity=std::min(capacity,h->development.supportPermille);
            }
            if (y.inheritance)
                advanceInheritance(h->traits,tick,food,h->selectionEnergy,
                                   e.input.challengePermille,h->selectionPressure,y.variationPermille);
        }
    }
    c.support=std::clamp(c.support+std::clamp(capacity-c.support,-70,25),0,1000);
    c.organization=std::clamp(c.organization+(c.support-350)/10,0,1000);
    if (!capacity || c.organization==0) {
        c.shares={};
        c.culture={};
        return;
    }
    if (c.shares==std::array<int,5>{}) {
        if (c.organization<1000) return;
        c.shares[0]=scale;
    }
    first(c.multicellular,true,tick);
    selectStrategies(c,e.input.challengePermille);
    const int active=scale-c.shares[0];
    const int learners=active-c.shares[1];
    const int planners=learners-c.shares[2];
    first(c.mobile,active>=200000,tick);
    first(c.learning,learners>=200000,tick);
    assessCulture(c.culture,planners,c.shares[4],e.input.transmissionPermille);
    first(c.planning,c.culture.steps>0,tick);
    first(c.cumulative,c.culture.streak>=3,tick);
}
} // namespace

EarthInputs geologicalEarth() {
    EarthInputs x;
    x.geology.enabled=true;
    // Controlled experiment. Extra Fe and O exactly cover the stated FeO.
    x.elements.ferrousMmol=600000;
    x.elements.mmol[elementIndex("Fe")]+=x.elements.ferrousMmol;
    x.elements.mmol[elementIndex("O")]+=x.elements.ferrousMmol;
    for (int i=0;i<int(periodicTable.size());++i) if (!modeled(i)) {
        x.geology.settling[i]=10;
        x.geology.release[i]=5;
    }
    return x;
}

EarthInputs evolvingEarth() {
    auto x=geologicalEarth();
    x.history.enabled=true;
    return x;
}

EarthInputs calibratedEarth() {
    auto x=evolvingEarth();
    auto& y=x.history;
    y.heatTransportPermille=1500;
    y.radiogenicPermille=3000;
    y.escapePermille=134;
    y.geography=1;
    y.shortEvents=1;
    return x;
}

EarthInputs coupledEarth() {
    auto x=calibratedEarth();
    auto& y=x.history;
    y.splitCrust=1;
    y.regionalClimate=1;
    y.outgasPermille=500;
    y.mantleNitrogenPa=4000;
    y.mantleCO2Mmol=5000;
    y.mantleH2Mmol=1000;
    return x;
}

EarthInputs circulatingEarth() {
    auto x=coupledEarth();
    auto& y=x.history;
    y.airPermille=800;
    y.currentPermille=600;
    y.migrationPermille=600;
    y.regionalLife=1;
    y.crustEvolutionPermille=600;
    return x;
}

EarthInputs transitionEarth() {
    auto x=circulatingEarth();
    auto& y=x.history;
    y.transitions=true;
    y.geneticIsolation=y.spatialChemistry=y.multicellularity=1;
    y.exposedIronPermille=100;
    return x;
}

EarthInputs complexEarth() {
    auto x=transitionEarth();
    auto& y=x.history;
    y.inheritance=y.development=1;
    y.feedingPermille=1000;
    return x;
}

EarthInputs oceanBalanceEarth() {
    auto x=coldOceanEarth();
    x.history.process.ocean.continuousCarbonate=1;
    return x;
}

EarthInputs coldOceanEarth() {
    auto x=coupledOceanEarth();
    auto& o=x.history.process.ocean;
    o.coldChemistry=o.coldWork=o.coldExchange=1;
    return x;
}

EarthInputs coupledOceanEarth() {
    auto x=oceanEarth();
    x.history.process.ocean.salineFreezing=x.history.process.ocean.extendedAlkalinity=1;
    return x;
}

EarthInputs oceanEarth() {
    auto x=processesEarth();
    x.history.process.ocean.marine=1;
    return x;
}

EarthInputs processesEarth() {
    auto x=prebioticEarth();
    x.history.process.processes=1;
    return x;
}

EarthInputs prebioticEarth() {
    auto x=originsEarth();
    x.history.prebiotic=1;
    return x;
}

EarthInputs originsEarth() {
    auto x=carbonEarth();
    auto& y=x.history;
    y.ventReservePermille=500;
    y.chemosynthesisPermille=400;
    y.membranes=y.oceanOxygen=y.nutrientCycles=1;
    return x;
}

EarthInputs carbonEarth() {
    auto x=complexEarth();
    auto& y=x.history;
    y.biomass=y.respirationEvolution=1;
    y.volcanicCO2Mmol=50000;
    y.volcanicH2Mmol=30000;
    return x;
}

// GPU-TWIN: exempt — initializes one scenario and reserves its scheduled imports.
static PlanetHistory beginHistory(const EarthInputs& x) {
    PlanetHistory h{};
    const auto& y=x.history;
    h.interior=startInterior(x.interiorPermille,y.mobilityPermille,y.dynamoPermille,
                             y.heatTransportPermille,y.radiogenicPermille,y.splitCrust,
                             y.crustSharePermille,y.crustConductivityPermille,y.crustEvolutionPermille);
    h.gases=startOutgassing(y.mantleNitrogenPa,y.mantleCO2Mmol,y.mantleH2Mmol,y.outgasPermille);
    if (x.pressurePa>10000000-y.mantleNitrogenPa)
        throw std::invalid_argument("Initial pressure plus mantle nitrogen exceeds pressure domain");
    h.geographic=y.geography;
    if (y.geography) h.continents=startContinents(h.interior);
    h.star=startStellar(x.pressurePa,y.orbitMilliAu,y.gravityMilliG,y.escapePermille,h.interior.magneticPermille);
    h.events=startDisturbances(y.seed,y.bombardmentPermille,y.eruptionPermille);
    auto& d=h.events;
    int p=10000000-x.elements.mmol[elementIndex("P")];
    int c=1000000-x.co2Stock, hydrogen=1000000-x.elements.reducedHydrogenMmol;
    for (int i=0;i<x.geology.pulseCount;++i) {
        const auto& v=x.geology.pulses[i];
        p-=v.phosphorusMmol;
        c-=v.co2Mmol;
        hydrogen-=v.h2Mmol;
    }
    // Reserve room for all potential background imports independently of
    // short pulses. The manual schedule never consumes mantle stocks.
    if (y.outgasPermille) {
        c-=y.mantleCO2Mmol;
        hydrogen-=y.mantleH2Mmol;
        if (c<0 || hydrogen<0)
            throw std::invalid_argument("Gas stocks and scheduled imports exceed chemical limits");
    }
    c-=y.volcanicCO2Mmol;
    hydrogen-=y.volcanicH2Mmol;
    if (c<0 || hydrogen<0)
        throw std::invalid_argument("Volcanic reserve exceeds available import capacity");
    h.volcanic=startVolcanicFlux(y.volcanicCO2Mmol,y.volcanicH2Mmol,y.earlyH2Permille,y.lateH2Permille);
    d.phosphorusLimitMmol=x.geology.cycles ? std::min(p,100000) : 0;
    d.co2LimitMmol=std::min(c,100000);
    d.h2LimitMmol=std::min(hydrogen,100000);
    observeCrises(h.crises,{},0);
    return h;
}

static int incidentLight(const PlanetHistory& h,int light,int dimming) {
    return std::min(1000,int(std::int64_t(light)*h.star.fluxPermille*(1000-dimming)/1000000));
}

// GPU-TWIN: exempt — bounded lookup in the existing phase table for one column.
static int headroom(int t,int pressure) {
    // A liquid saline surface may start below the first pure-water knot.
    // Search only the monotone boiling branch and measure the margin from t.
    int lo=std::max(t,273160),hi=1200000;
    while (lo+1<hi) {
        const int mid=(hi+lo)/2;
        if (liquidInventory(mid,pressure,{1000,0,0})[0]) lo=mid;
        else hi=mid;
    }
    return hi-t;
}

// GPU-TWIN: exempt — binary search on the existing monotone event clock
// for the last dry midpoint of one offline latitude compartment.
static int dryDuration(const EventClock& clock,int headroomMilliK,const HistoryInputs& y) {
    namespace ec=event_clock_detail;
    if (clock.peakHeatMilliK<headroomMilliK) return 0;
    int lo=0, hi=clock.substeps;
    while (lo<hi) {
        const int mid=(lo+hi)/2, t=mid*y.stepDays;
        const int dt=std::min(y.stepDays,clock.resolvedDays-t);
        const auto intensity=ec::decay(2*t+dt,2*y.heatDays);
        if (clock.peakHeatMilliK*intensity>=ec::scale*headroomMilliK) lo=mid+1;
        else hi=mid;
    }
    return std::min(clock.resolvedDays,lo*y.stepDays);
}

// GPU-TWIN: exempt — bounded reduction over the 32 diagnostic latitude
// bands of one offline Earth column. Weight only initially liquid habitats.
static int regionalDryDays(const PlanetHistory& h,const HistoryInputs& y) {
    if (!h.clock.peakHeatMilliK) return 0;
    const auto& r=h.regional;
    std::int64_t weighted=0;
    int total=0;
    auto sample=[&](int area,int liquid,int t) {
        const int weight=area*liquid;
        if (!weight) return;
        const int margin=headroom(t,h.star.pressurePa);
        weighted+=std::int64_t(weight)*dryDuration(h.clock,margin,y);
        total+=weight;
    };
    for (int i=0;i<continentHeight;++i) {
        const int land=std::popcount(h.continents.rows[i]);
        sample(land,r.landLiquidPermille[i],r.landMilliK[i]);
        sample(continentWidth-land,r.oceanLiquidPermille[i],r.oceanMilliK[i]);
    }
    return total ? int((weighted+total/2)/total) : 0;
}

static void regionalStep(PlanetHistory& h,const EarthInputs& x,int tick,int temperature) {
    advanceRegional(h.regional,h.continents,tick,temperature,h.star.pressurePa,
                    x.inventory[0],x.history.transportPermille,surfaceFreezingMilliK(x.history.process.ocean));
    const auto& y=x.history;
    advanceAtmosphere(h.air,h.regional,h.continents,y.airPermille,y.rotationPermille);
    advanceOcean(h.ocean,h.regional,h.continents,h.air.windPermille,y.currentPermille);
    if (y.airPermille || y.currentPermille) {
        auto& r=h.regional;
        for (int i=0;i<32;++i) {
            r.landMilliK[i]+=h.air.deltaMilliK[i];
            r.oceanMilliK[i]+=h.air.deltaMilliK[i]+h.ocean.deltaMilliK[i];
            const int sea=64-std::popcount(h.continents.rows[i]);
            r.zonalMilliK[i]+=h.air.deltaMilliK[i]+h.ocean.deltaMilliK[i]*sea/64;
        }
        measureRegional(r,h.continents,&h.air.moisturePermille);
        if (r.meanMilliK!=temperature) throw std::logic_error("Regional heat transfer imbalance");
    }
    observeIce(h.ice,h.regional.icePermille,x.history.iceFeedbackPermille,tick);
}

// GPU-TWIN: exempt — derive the inputs of 64 offline Ecology regions.
static Habitats habitats(const PlanetHistory& h,Triplet inventory,int waterActivity) {
    Habitats sites{};
    const auto& r=h.regional;
    sites.tick=r.tick;
    for (int k=0;k<64;++k) {
        auto& cell=sites.cells[k];
        const int i=k%32, y=31-2*i;
        const bool land=k<32;
        cell.mask=land ? h.continents.rows[i] : ~h.continents.rows[i];
        cell.area=std::popcount(cell.mask);
        cell.sunPermille=1000-y*y/2;
        cell.liquid=liquidInventory(land?r.landMilliK[i]:r.oceanMilliK[i],r.pressurePa,inventory);
        if (land) cell.liquid[0]=cell.liquid[0]*h.air.moisturePermille[i]/1000;
        cell.liquid[0]=cell.liquid[0]*waterActivity/1000;
    }
    return sites;
}

// GPU-TWIN: exempt — one exposure estimate per event, independent of cohort size.
static void shortExposure(PlanetHistory& h,EarthExperiment& e,int tick,int background) {
    const auto& y=e.input.history;
    const int pressure=h.star.pressurePa;
    const bool wet=!y.regionalClimate && liquidInventory(background,pressure,e.input.inventory)[0] && h.ice.icePermille<1000;
    auto& v=e.effects;
    auto& clock=h.clock;
    const int margin=wet && v.heatMilliK ? headroom(background,pressure) : 1200000;
    advanceClock(clock,tick,v.heatMilliK,v.dimmingPermille,y.heatDays,y.dustDays,y.stepDays,margin,wet);
    v.heatMilliK=clock.meanHeatMilliK;
    v.dimmingPermille=clock.meanDimmingPermille;
    if (y.regionalClimate) {
        regionalStep(h,e.input,tick,std::min(1200000,background+v.heatMilliK));
        clock.dryDays=regionalDryDays(h,y);
    }
    // Explicit sensitivity assumptions: half response at 30 dry days or 365
    // equivalent dark days. These are not empirical extinction thresholds.
    h.dryMortalityPermille=y.acutePermille*clock.dryDays/(clock.dryDays+30);
    const auto dose=clock.dimmingPermilleDays;
    h.shadeMortalityPermille=int(std::int64_t(y.acutePermille)*dose/(dose+365000));
}

static ElementAmounts transportable(const Partition& p) {
    auto feed=p.residual;
    feed[elementIndex("P")]=0;
    return feed;
}

Entity foundEarth(World& world,const EarthInputs& input) {
    validate(input);
    Redox box;
    const auto partition=allocate(input.elements,input.inventory,input.oxygenPpm,
                                  input.co2Stock,input.hydrogenStock,box);
    validatePulses(input);
    auto settings=input;
    for (int i=0;i<3;++i) settings.inventory[i]=partition.solventMmol[i]/1000;
    const int excess=270*input.interiorPermille;
    int initial=273150+input.temperatureC*1000+excess;
    PlanetHistory planet{};
    if (input.history.enabled) {
        planet=beginHistory(settings);
        if (input.history.biomass) planet.biomass.detritusMmol=box.carbon;
        const auto& o=input.history.process.ocean;
        auto& sea=planet.processes.sea;
        if (o.marine) {
            sea.airMmol=int(1LL*box.carbonDioxide*o.initialAirPermille/1000);
            sea.aqueousMmol=box.carbonDioxide-sea.airMmol;
            sea.regions=oceanRegions(o,input.history.process.sourceRegion);
            sea.sources=int(std::count_if(sea.regions.begin(),sea.regions.end(),[](int r){return r>0;}));
        }
        initial=history_detail::climate(planet,input.temperatureC,o.marine ? sea.airMmol : box.carbonDioxide,0,
                    input.stressPermille,input.geology.weatheringPermille,excess,0);
    }
    auto liquid=liquidInventory(initial,input.pressurePa,settings.inventory);
    if (input.history.regionalClimate) {
        regionalStep(planet,settings,0,initial);
        liquid[0]=planet.regional.liquidPermille;
    }
    const auto id=world.create();
    if (input.history.enabled) world.add<PlanetHistory>(id,planet);
    world.add<EarthExperiment>(id,EarthExperiment{settings,excess,initial,liquid,partition});
    world.get<EarthExperiment>(id).effects.lightPermille=input.history.enabled ?
        incidentLight(planet,input.lightPermille,0) : input.lightPermille;
    world.add<Redox>(id,box);
    world.add<Biochemistry>(id,Biochemistry{});
    Cognition cohort{};
    if (input.geology.enabled && box.oxygenPpm>0) cohort.firstOxygen=0;
    world.add<Cognition>(id,cohort);
    if (input.geology.enabled) {
        world.add<ElementCycle>(id,startElementCycle(transportable(partition)));
        world.add<OxygenSinks>(id,startSinks(partition.ferrousMmol,partition.reducedHydrogenMmol));
        auto g=startGeochemistry(partition.residual[elementIndex("P")]);
        if (!input.geology.cycles) {
            g.rockPMmol=0;
            g.dissolvedPMmol=g.totalPMmol;
            g.phosphorusPermille=partition.phosphorus;
        }
        world.add<Geochemistry>(id,g);
        if (input.history.transitions) {
            auto& history=world.get<PlanetHistory>(id);
            if (input.history.prebiotic || input.history.ventReservePermille || input.history.chemosynthesisPermille)
                history.vents=startHydrothermal(box.hydrogen,input.history.ventReservePermille);
            if (input.history.nutrientCycles)
                history.nutrients=startNutrientCycles(world.get<ElementCycle>(id));
            history.oxygenation=startOxygenation(world.get<OxygenSinks>(id),box.oxygenPpm,
                                                 input.history.exposedIronPermille);
            if (input.history.spatialChemistry)
                history.phosphorus=startSpatialChemistry(g,history.regional,history.continents);
        }
    }
    return id;
}

// GPU-TWIN: exempt — one offline box and one cohort, no spatial field.
void advanceEarth(World& world,Entity id) {
    auto& e=world.get<EarthExperiment>(id);
    auto& box=world.get<Redox>(id);
    auto& bio=world.get<Biochemistry>(id);
    auto& c=world.get<Cognition>(id);
    const auto& x=e.input;
    if (box.tick>=maxGenerations) throw std::invalid_argument("Earth tick limit exceeded");
    const int tick=box.tick+1;
    auto* h=x.history.enabled ? &world.get<PlanetHistory>(id) : nullptr;
    if (h) {
        advanceInterior(h->interior,tick);
        if (x.history.geography) advanceContinents(h->continents,h->interior,tick);
        if (x.history.outgasPermille)
            advanceStellar(h->star,tick,h->interior.magneticPermille,h->gases,h->interior.volcanismPermille);
        else advanceStellar(h->star,tick,h->interior.magneticPermille);
        const auto& y=x.history;
        if (y.volcanicCO2Mmol || y.volcanicH2Mmol)
            advanceVolcanicFlux(h->volcanic,tick,h->interior.volcanismPermille,
                y.volcanicCO2Mmol,y.volcanicH2Mmol,y.earlyH2Permille,y.lateH2Permille);
        advanceDisturbances(h->events,tick,h->interior.volcanismPermille);
    }
    if (x.geology.pulseCount || h)
        applyPulses(e,box,world.get<Geochemistry>(id),world.get<OxygenSinks>(id),tick,h);
    const bool marine=x.history.process.ocean.marine;
    if (marine) h->processes.sea.airMmol+=e.effects.addedCO2Mmol;
    e.heatMilliK-=(e.heatMilliK+23)/24;
    e.temperatureMilliK=273150+x.temperatureC*1000+e.heatMilliK+e.effects.heatMilliK;
    const int pressurePa=h ? h->star.pressurePa : x.pressurePa;
    if (h) {
        // A short event lasts at most a few decades. Its mean shade rounds
        // to zero at permille resolution over a geological interval.
        const bool fast=x.history.shortEvents;
        e.temperatureMilliK=history_detail::climate(*h,x.temperatureC,marine ? h->processes.sea.airMmol : box.carbonDioxide,
            fast ? 0 : e.effects.dimmingPermille,x.stressPermille,x.geology.weatheringPermille,
            e.heatMilliK,fast ? 0 : e.effects.heatMilliK);
        if (fast) {
            shortExposure(*h,e,tick,e.temperatureMilliK);
            int t=e.temperatureMilliK+e.effects.heatMilliK;
            h->clipped|=t>1200000;
            e.temperatureMilliK=std::min(t,1200000);
        }
        e.effects.lightPermille=incidentLight(*h,x.lightPermille,e.effects.dimmingPermille);
        if (x.history.regionalClimate) {
            if (!fast) regionalStep(*h,x,tick,e.temperatureMilliK);
        } else advanceIce(h->ice,e.temperatureMilliK,x.inventory[0],x.history.iceFeedbackPermille,tick);
    }
    e.liquid=liquidInventory(e.temperatureMilliK,pressurePa,x.inventory);
    const bool regional=x.history.regionalClimate;
    if (regional) e.liquid[0]=h->regional.liquidPermille;
    else if (h) e.liquid[0]=e.liquid[0]*(1000-h->ice.icePermille)/1000;
    const auto& geo=x.geology;
    if (geo.enabled) {
        auto& m=world.get<ElementCycle>(id);
        const int water=regional ? 1000*e.liquid[0] :
            (e.liquid[0] ? e.partition.solventMmol[0]*(h ? 1000-h->ice.icePermille : 1000)/1000 : 0);
        advanceElementCycle(m,geo.settling,geo.release,geo.solute,water,tick);
        if (regional) h->wetLandPermille=h->regional.weatheringPermille*m.waterActivityPermille/1000;
        if (!cycleConserved(m,transportable(e.partition))) throw std::logic_error("Element transport imbalance");
        e.liquid[0]=e.liquid[0]*m.waterActivityPermille/1000;
    }
    const int moisture=e.liquid[0];
    const auto& remaining=geo.enabled ? world.get<ElementCycle>(id).mobile : e.partition.residual;
    const auto metals=cofactors(remaining[elementIndex("Mg")],remaining[elementIndex("Fe")]);
    int respiration=moisture ? std::min(1000,bio.photoActivity/3+c.support)*metals.aerobic/1000 : 0;
    const auto& y=x.history;
    const int detritus=y.biomass ? h->biomass.detritusMmol : -1;
    if (y.respirationEvolution)
        respiration=respiration*h->breathing.demandPermille/1000;
    if (y.biomass) {
        h->oxidationRequestPermille=respiration;
        h->aerobicCofactorPermille=metals.aerobic;
    }
    const bool wet=e.liquid[0] || (x.alternatives && (e.liquid[1] || e.liquid[2]));
    int nutrients=1000;
    if (y.nutrientCycles) {
        int living=0;
        for (int n:h->biomass.livingMmol) living+=n;
        advanceNutrientCycles(h->nutrients,world.get<ElementCycle>(id),moisture,box.oxygenPpm,
                              living,y.nutrientRecyclingPermille);
        nutrients=h->nutrients.limitationPermille;
    }
    const bool beforeLife=y.prebiotic && h->firstPopulation<0;
    const bool hydro=y.prebiotic || y.ventReservePermille || y.chemosynthesisPermille;
    if (hydro) {
        const int transport=y.membranes &&
            h->membrane.sharesPpm!=std::array<int,3>{} ? h->membrane.transportPermille : 1000;
        advanceHydrothermal(h->vents,tick,h->interior.volcanismPermille,moisture,y.ventRatePermille,
                             y.chemosynthesisPermille,bioCount(bio,1),
                             std::min({transport,nutrients,y.assimilationPermille}));
        if (beforeLife) h->vents.fixationPermille=y.abioticPermille*h->vents.activityPermille/1000;
    }
    const bool processes=y.process.processes;
    if (processes)
        advanceProcesses(h->processes,y.process,box,h->regional,h->continents,h->vents.reserveMmol,
                         world.get<ElementCycle>(id).waterActivityPermille,h->vents.fixationPermille,
                         wet ? x.chemicalCapacity : 0,tick,h->replicas.firstAssembly>=0,beforeLife,
                         y.abioticPermille*h->vents.activityPermille/1000,h->sources.transitioned);
    advanceRedox(box,e.effects.lightPermille,moisture ? bio.photoActivity : 0,respiration,
                 tick,x.photoCapacity*nutrients/1000,wet ? x.chemicalCapacity : 0,detritus,
                 hydro ? h->vents.reserveMmol : 0,hydro ? h->vents.fixationPermille : 0,y.oceanOxygen,
                 processes ? &h->processes.dark : nullptr);
    if (box.chemoFixed) first(h->firstDarkFixation,true,tick);
    int chemicalWork=processes ? h->processes.usableJ : box.anaerobicJ, aerobicWork=box.aerobicJ;
    int founderLimit=-1;
    if (marine) {
        advanceSources(*h,y,tick);
        chemicalWork-=h->replicas.workSpentJ;
        if (chemicalWork<0) throw std::logic_error("Regional work overdraft");
        if (beforeLife || !h->crises.population) founderLimit=0;
    } else if (y.prebiotic) {
        auto& r=h->replicas;
        h->transferredMmol=h->founderCarbonMmol=0;
        h->precursorInput=beforeLife ? box.chemoFixed : 0;
        h->assemblyActive=beforeLife && y.assemblyPermille &&
            (r.firstAssembly<0 || tick-r.firstAssembly<y.assemblySteps);
        const auto& p=h->processes;
        int localInput=h->precursorInput, localWork=chemicalWork, localWater=moisture;
        if (processes) {
            localInput=beforeLife && p.source ? p.fixedC[p.source-1] : 0;
            localWork=beforeLife && p.source ? p.workJ[p.source-1] : 0;
            localWater=p.localWater;
        }
        advanceCopyClock(r,tick,y.seed,localInput,localWork,localWater,
                           h->assemblyActive ? y.assemblyPermille : 0,y.copyingPermille,
                           y.fidelityPermille,y.decayPermille,y.selectionPermille,
                           processes && beforeLife ? y.process.copySteps : 1);
        // Off-site fixed carbon enters detritus without funding new labels.
        r.releasedMmol+=h->precursorInput-localInput;
        chemicalWork-=r.workSpentJ;
        if (chemicalWork<0) throw std::logic_error("Prebiotic energy overdraft");
        if (beforeLife) {
            const bool inherited=r.noAssemblyStreak>=4 && r.depth>=3;
            founderLimit=y.transferToLife && y.assimilationPermille && inherited ?
                r.boundMmol/biomass_detail::quota : 0;
        } else if (!h->crises.population) founderLimit=0;
    }
    if (y.membranes) {
        auto& m=h->membrane;
        advanceMembranes(m,tick,h->crises.population,e.temperatureMilliK,
                         world.get<ElementCycle>(id).waterActivityPermille,
                         chemicalWork,aerobicWork,y.membraneVariationPermille);
        chemicalWork=m.workJ ? int(std::int64_t(chemicalWork)*m.usefulJ/m.workJ) : 0;
        aerobicWork=m.usefulJ-chemicalWork;
    }
    int phosphorus=e.partition.phosphorus;
    if (geo.enabled) {
        auto& sinks=world.get<OxygenSinks>(id);
        auto& cycle=world.get<Geochemistry>(id);
        if (x.history.transitions)
            advanceOxygenation(h->oxygenation,sinks,box,geo.ironRate,geo.hydrogenRate,
                               x.history.ironReleasePermille,h->weatheringPermille,h->wetLandPermille,
                               y.oceanOxygen ? &h->dissolved : nullptr,pressurePa,e.temperatureMilliK,
                               moisture,y.currentPermille);
        else advanceSinks(sinks,box,geo.ironRate,geo.hydrogenRate);
        if (geo.cycles) {
            int activity=0;
            for (int i=0;i<4;++i) activity+=bioCount(bio,i);
            const int heat=h ? h->turnoverPermille : (x.interiorPermille+2*(e.heatMilliK/270))/3;
            advanceGeochemistry(cycle,box,moisture,heat,std::min(1000,activity),
                                 h ? h->weatheringPermille : geo.weatheringPermille,geo.burialPermille,geo.recyclingPermille,
                                 regional ? h->wetLandPermille : -1,
                                 y.biomass ? detritus-box.oxidized : -1,y.organicBurialPermille);
            phosphorus=cycle.phosphorusPermille;
        }
        if (x.history.spatialChemistry)
            advanceSpatialChemistry(h->phosphorus,cycle,h->regional,h->continents,
                                    h->air.moisturePermille,x.history.mixingPermille);
        if (!phosphorusConserved(cycle) || cycle.totalPMmol!=e.partition.residual[elementIndex("P")]+e.effects.totalPMmol ||
            sinks.initialFerrousMmol!=e.partition.ferrousMmol ||
            sinks.initialReducedHydrogenMmol!=e.partition.reducedHydrogenMmol)
            throw std::logic_error("Geological partition imbalance");
    }
    if (marine) {
        const auto& g=world.get<Geochemistry>(id);
        closeOcean(h->processes.sea,box.carbonDioxide,g.weatheredCO2Mmol,g.returnedCO2Mmol);
    }
    const int nitrogen=y.nutrientCycles ? h->nutrients.nitrogen.availablePermille : std::min(1000,remaining[elementIndex("N")]/100);
    const int sulfur=y.nutrientCycles ? h->nutrients.sulfur.availablePermille : std::min(1000,remaining[elementIndex("S")]);
    const int carbon=std::min(1000,box.carbonDioxide/10);
    const int solar=x.photoCapacity ? e.effects.lightPermille : 0;
    BioInputs env{e.liquid,solar,std::min(1000,chemicalWork*3/10),
                  std::min(1000,aerobicWork/99),box.oxygenPpm,carbon,
                  nitrogen,phosphorus,
                  1000-(1000-(h ? h->stressPermille : x.stressPermille))*sulfur/1000,x.alternatives,metals.photo};
    if (h) {
        env.dryMortalityPermille=h->dryMortalityPermille;
        env.shadeMortalityPermille=h->shadeMortalityPermille;
    }
    if (x.history.regionalLife) {
        const int activity=world.get<ElementCycle>(id).waterActivityPermille;
        auto sites=habitats(*h,x.inventory,activity);
        if (x.history.spatialChemistry)
            for (int k=0;k<64;++k) sites.cells[k].phosphorusPermille=h->phosphorus.phosphorusPermille[k];
        if (processes) {
            const auto& p=h->processes;
            for (int k=0;k<64;++k) {
                int spent=beforeLife && k+1==p.source ? h->replicas.workSpentJ : 0;
                bool candidate=k+1==p.source;
                if (marine) {
                    auto& cell=sites.cells[k];
                    if (k>=32) cell.liquid[0]=p.localLiquid[k];
                    spent=0;
                    candidate=false;
                    for (int j=0;j<p.sea.sources;++j) {
                        if (p.sea.regions[j]!=k+1 || h->sources.transitioned[j]) continue;
                        candidate=true;
                        cell.founderQuota=h->sources.quota[j];
                        spent=h->sources.history[j].workSpentJ;
                    }
                }
                const int local=p.workJ[k]-spent;
                const int budget=p.usableJ-h->replicas.workSpentJ;
                sites.cells[k].chemicalPermille=budget ?
                    int(1LL*env.chemical*local/budget) : 0;
                if (beforeLife && !candidate) sites.cells[k].chemicalPermille=0;
            }
        }
        // Only previously sustained functions can support a new feeding step.
        int support=y.biomass ? h->biomass.supportPermille : 1000;
        if (y.respirationEvolution) support=std::min(support,h->breathing.supportPermille);
        advanceRegionalLife(bio,env,tick,sites,y.migrationPermille,y.feedingPermille,
                            std::min(support,h->development.herbivorePermille),
                            std::min(support,h->development.predatorPermille),
                            h->traits.defensePermille,founderLimit);
        if (x.history.geneticIsolation) {
            std::array<int,64> count{},temperature{};
            for (int k=0;k<64;++k) {
                count[k]=int(lib::mechanics::ecologyCount(bio.ecology,k+1,1));
                temperature[k]=k<32 ? h->regional.landMilliK[k] : h->regional.oceanMilliK[k-32];
            }
            advanceIsolation(h->isolation,tick,count,bio.local.toNorth,bio.local.toSouth,
                             temperature,x.history.seed,x.history.driftPermille);
        }
    } else advanceBiochemistry(bio,env,tick);
    if (h) {
        std::array<int,4> populations{};
        for (int i=0;i<4;++i) populations[i]=bioCount(bio,i);
        observeCrises(h->crises,populations,tick,bio.web.herbivores,bio.web.predators);
    }
    if (y.biomass) {
        const auto& g=world.get<Geochemistry>(id);
        const std::array<int,6> counts{bioCount(bio,0),bioCount(bio,1),bioCount(bio,2),bioCount(bio,3),
                                       bio.web.herbivores,bio.web.predators};
        auto& m=h->biomass;
        int supply=box.fixed+box.chemoFixed;
        if (marine) {
            supply=transferSources(*h,bio,tick,box.fixed,box.chemoFixed,y.membranes);
        } else if (beforeLife) {
            auto& r=h->replicas;
            if (counts[1]) {
                if (founderLimit<=0) throw std::logic_error("Missing prebiotic founders");
                h->firstPopulation=tick;
                h->foundingRegion=bio.local.firstRegion;
                h->foundingDepth=r.depth;
                h->founderClasses=r.counts;
                h->transferredMmol=r.boundMmol;
                h->founderCarbonMmol=std::min(r.boundMmol,biomass_detail::quota*counts[1]);
                m.livingMmol[1]+=h->founderCarbonMmol;
                if (y.membranes) h->membrane.sharesPpm=biomass_detail::split<3>(1000000,r.counts);
                retireReplicators(r);
            }
            supply=box.fixed+r.releasedMmol+h->transferredMmol-h->founderCarbonMmol;
        }
        advanceBiomass(m,tick,box.carbon-h->replicas.boundMmol,supply,box.oxidized,g.buriedCMmol,g.returnedCMmol,
                       counts,bio.web,y.assimilationPermille);
        // Mature phototrophs use their filled carbon quota. Unfilled
        // capacity can initiate fixation only in proportion to assimilation.
        // This is a ceiling on the next step, never a carbon deposit.
        h->photoPotentialPermille=bio.photoActivity;
        const int room=biomass_detail::quota*counts[0]-m.livingMmol[0];
        const int active=m.livingMmol[0]+int(std::int64_t(room)*y.assimilationPermille/1000);
        bio.photoActivity=std::min(bio.photoActivity,active/biomass_detail::quota);
        int living=0;
        for (int n:m.livingMmol) living+=n;
        if (living+m.detritusMmol+h->replicas.boundMmol!=box.carbon) throw std::logic_error("Biomass partition imbalance");
        if (y.respirationEvolution)
            advanceRespiration(h->breathing,tick,living ? counts[0]+counts[1] : 0,box.oxygenPpm,
                               pressurePa,m.detritusMmol,chemicalWork,aerobicWork,y.respirationVariationPermille);
    }
    consumers(c,e,box,bio,pressurePa,h,env.chemical,aerobicWork);
    if (!conserved(e.partition,box)) throw std::logic_error("Element budget did not close");
}
} // namespace aiverse::genesis
