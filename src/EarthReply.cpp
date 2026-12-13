#include <bit>
#include "Intelligence.h"
#include "OxygenSinks.h"
#include "Geochemistry.h"
#include "ElementCycle.h"
#include "ElementProperties.h"
#include "engine/platform/PluginJson.h"
#include <charconv>
#include <map>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
using plugins::json::Value;

int integer(const Value& v) {
    int n=0;
    const auto end=v.s.data()+v.s.size();
    auto parsed=std::from_chars(v.s.data(),end,n);
    if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end)
        throw std::invalid_argument("Expected an integer");
    return n;
}

void readPulses(const Value& list,GeologicalInputs& g) {
    if (!list.isArray() || list.arr.size()>g.pulses.size())
        throw std::invalid_argument("Expected at most 32 pulses");
    for (const auto& item:list.arr) {
        if (!item.isObject() || !item.find("kind") || !item.find("tick"))
            throw std::invalid_argument("Expected pulse kind and tick");
        const auto& kind=item["kind"];
        if (kind.type!=Value::Type::String || (kind.s!="impact" && kind.s!="eruption"))
            throw std::invalid_argument("Unknown pulse kind");
        auto& p=g.pulses[g.pulseCount++];
        p.kind=kind.s=="impact" ? PulseKind::Impact : PulseKind::Eruption;
        for (const auto& [key,v]:item.obj) {
            if (item.find(key)!=&v) throw std::invalid_argument("Duplicate pulse key");
            if (key=="kind") continue;
            if (key=="tick") p.tick=integer(v);
            else if (key=="heatMilliK") p.heatMilliK=integer(v);
            else if (key=="dimmingPermille") p.dimmingPermille=integer(v);
            else if (key=="phosphorusMmol") p.phosphorusMmol=integer(v);
            else if (key=="co2Mmol" && p.kind==PulseKind::Eruption) p.co2Mmol=integer(v);
            else if (key=="h2Mmol" && p.kind==PulseKind::Eruption) p.h2Mmol=integer(v);
            else throw std::invalid_argument("Unknown or inapplicable pulse parameter");
        }
    }
}

template<class T>
Value array(const T& values) {
    auto output=Value::array();
    for (auto v:values) output.push(Value::number(v));
    return output;
}

Value inventoryReport(const EarthExperiment& e,bool all,const ElementCycle* transport=nullptr) {
    auto result=Value::array();
    for (const auto& k:periodicTable) {
        const int i=k.number-1;
        const auto& x=e.input.elements;
        if (!all && !transport && !modeled(i) && !x.mmol[i]) continue;
        auto r=Value::object();
        r.set("Z",Value::number(k.number)).set("symbol",Value::string(std::string(k.symbol)))
         .set("modeled",Value::boolean_(modeled(i))).set("totalMmol",Value::number(x.mmol[i]))
         .set("accessPermille",Value::number(x.access[i]))
         .set("availableMmol",Value::number(e.partition.available[i]))
         .set("mineralMmol",Value::number(e.partition.mineral[i]))
         .set("unallocatedMmol",Value::number(e.partition.residual[i]));
        if (transport) {
            const auto& cfg=e.input.geology;
            r.set("transport",Value::string(k.symbol=="P" ? "phosphorus" : "residual"))
             .set("settlingPermille",Value::number(cfg.settling[i]))
             .set("releasePermille",Value::number(cfg.release[i]))
             .set("solutePermille",Value::number(cfg.solute[i]))
             .set("mobileMmol",Value::number(transport->mobile[i]))
             .set("depositedMmol",Value::number(transport->deposited[i]));
        }
        if (all) {
            const auto& p=elementProperties[i];
            r.set("oxidationStates",Value::string(std::string(p.oxidationStates)))
             .set("electronegativity",Value::string(std::string(p.electronegativity)))
             .set("standardState",Value::string(std::string(p.phase)))
             .set("meltingK",Value::string(std::string(p.meltingK)))
             .set("boilingK",Value::string(std::string(p.boilingK)))
             .set("configuration",Value::string(std::string(p.configuration)))
             .set("elementalPhase",Value::string(std::string(elementPhase(k.number,e.temperatureMilliK,e.input.pressurePa))));
            r.set("name",Value::string(std::string(k.name)))
             .set("weight",Value::string(std::string(k.weight)))
             .set("groupBlock",Value::string(std::string(k.groupBlock)));
        }
        result.push(std::move(r));
    }
    return result;
}

Value continentObservation(const Continents& v,bool includeMap) {
    auto row=Value::object();
    row.set("landPermille",Value::number(v.landPermille));
    row.set("tropicalLandPermille",Value::number(v.tropicalLandPermille));
    row.set("polarLandPermille",Value::number(v.polarLandPermille));
    row.set("coastPermille",Value::number(v.coastPermille));
    row.set("weatheringFactorPermille",Value::number(v.weatheringFactorPermille));
    row.set("albedoOffsetPermille",Value::number(v.albedoOffsetPermille));
    if (includeMap) row.set("map",Value::string(landMap(v)));
    return row;
}

Value clockObservation(const EventClock& v,const PlanetHistory& h) {
    auto row=Value::object();
    row.set("peakHeatMilliK",Value::number(v.peakHeatMilliK));
    row.set("peakDimmingPermille",Value::number(v.peakDimmingPermille));
    row.set("meanHeatMilliK",Value::number(v.meanHeatMilliK));
    row.set("meanDimmingPermille",Value::number(v.meanDimmingPermille));
    row.set("heatMilliKDays",Value::number(v.heatMilliKDays));
    row.set("dimmingPermilleDays",Value::number(v.dimmingPermilleDays));
    row.set("sampledHeatMilliKDays",Value::number(v.sampledHeatMilliKDays));
    row.set("sampledDimmingPermilleDays",Value::number(v.sampledDimmingPermilleDays));
    row.set("dryDays",Value::number(v.dryDays));
    row.set("resolvedDays",Value::number(v.resolvedDays));
    row.set("substeps",Value::number(v.substeps));
    row.set("dryMortalityPermille",Value::number(h.dryMortalityPermille));
    row.set("shadeMortalityPermille",Value::number(h.shadeMortalityPermille));
    return row;
}

Value gasObservation(const Outgassing& d) {
    auto row=Value::object();
    row.set("nitrogenPa",Value::number(d.nitrogenPa));
    row.set("co2Mmol",Value::number(d.co2Mmol));
    row.set("h2Mmol",Value::number(d.h2Mmol));
    row.set("releasedPa",Value::number(d.releasedPa));
    row.set("releasedCO2Mmol",Value::number(d.releasedCO2Mmol));
    row.set("releasedH2Mmol",Value::number(d.releasedH2Mmol));
    row.set("totalPa",Value::number(d.totalPa));
    row.set("totalCO2Mmol",Value::number(d.totalCO2Mmol));
    row.set("totalH2Mmol",Value::number(d.totalH2Mmol));
    row.set("carryPa",Value::number(d.carryPa));
    row.set("carryCO2Mmol",Value::number(d.carryCO2Mmol));
    row.set("carryH2Mmol",Value::number(d.carryH2Mmol));
    return row;
}

Value regionalObservation(const PlanetHistory& h,bool grid) {
    auto row=Value::object();
    const auto& r=h.regional;
    row.set("meanMilliK",Value::number(r.meanMilliK));
    row.set("minMilliK",Value::number(r.minMilliK));
    row.set("maxMilliK",Value::number(r.maxMilliK));
    row.set("icePermille",Value::number(r.icePermille));
    row.set("liquidPermille",Value::number(r.liquidPermille));
    row.set("weatheringPermille",Value::number(r.weatheringPermille));
    row.set("wetLandPermille",Value::number(h.wetLandPermille));
    if (grid) {
        row.set("landMilliK",array(r.landMilliK));
        row.set("oceanMilliK",array(r.oceanMilliK));
        row.set("landIcePermille",array(r.landIcePermille));
        row.set("oceanIcePermille",array(r.oceanIcePermille));
        row.set("landLiquidPermille",array(r.landLiquidPermille));
        row.set("oceanLiquidPermille",array(r.oceanLiquidPermille));
    }
    return row;
}

Value crustObservation(const Interior& v) {
    auto row=Value::object();
    row.set("crustMassZg",Value::number(v.crustMassZg));
    row.set("mantleMassZg",Value::number(v.mantleMassZg));
    row.set("crustThicknessM",Value::number(v.crustThicknessM));
    row.set("growthZg",Value::number(v.growthZg));
    row.set("recyclingZg",Value::number(v.recyclingZg));
    row.set("crustSourcePpm",Value::number(v.crustSourcePpm));
    row.set("mantleSourcePpm",Value::number(v.mantleSourcePpm));
    row.set("extractedSourcePpm",Value::number(v.extractedSourcePpm));
    row.set("recycledSourcePpm",Value::number(v.recycledSourcePpm));
    row.set("advectedGW",Value::number(v.advectedGW));
    return row;
}

Value airObservation(const AirCirculation& v,bool includeMap) {
    auto row=Value::object();
    row.set("evaporationTotal",Value::number(v.evaporationTotal));
    row.set("precipitationTotal",Value::number(v.precipitationTotal));
    row.set("vapourTotal",Value::number(v.vapourTotal));
    if (includeMap) {
        row.set("deltaMilliK",array(v.deltaMilliK));
        row.set("windPermille",array(v.windPermille));
        row.set("moisturePermille",array(v.moisturePermille));
        row.set("evaporationPermille",array(v.evaporationPermille));
        row.set("precipitationPermille",array(v.precipitationPermille));
    }
    return row;
}

Value oceanObservation(const Ocean& v,bool includeMap) {
    auto row=Value::object();
    row.set("heatMoved",Value::number(v.heatMoved));
    row.set("nutrientMoved",Value::number(v.nutrientMoved));
    if (includeMap) {
        row.set("deltaMilliK",array(v.deltaMilliK));
        row.set("nutrientPermille",array(v.nutrientPermille));
        row.set("passages",array(v.passages));
        row.set("heatFlux",array(v.heatFlux));
    }
    return row;
}

Value lifeObservation(const Biochemistry& b,bool includeMap) {
    auto row=Value::object();
    const auto& v=b.local;
    row.set("photoActivity",Value::number(b.photoActivity));
    row.set("moved",Value::number(v.moved));
    row.set("pathPairs",Value::number(v.pathPairs));
    row.set("overCapacityPairs",Value::number(v.overCapacityPairs));
    row.set("eligiblePairs",Value::number(v.eligiblePairs));
    row.set("grossMoved",Value::number(v.grossMoved));
    row.set("netIn",Value::number(v.moved));
    row.set("founded",Value::number(v.founded));
    row.set("lost",Value::number(v.lost));
    row.set("occupied",Value::number(v.occupied));
    row.set("arrivals",Value::number(v.arrivals));
    if (includeMap) {
        constexpr const char* names[]={"photo","chemical","ammonia","methane"};
        for (int i=0;i<4;++i) {
            std::array<int,64> count{};
            for (int k=0;k<64;++k)
                count[k]=int(lib::mechanics::ecologyCount(b.ecology,k+1,i+1));
            row.set(names[i],array(count));
        }
    }
    return row;
}

Value oxygenationObservation(const Oxygenation& v) {
    auto row=Value::object();
    row.set("thresholdPpm",Value::number(v.thresholdPpm));
    row.set("persistenceTicks",Value::number(v.persistenceTicks));
    row.set("shieldedMmol",Value::number(v.shieldedMmol));
    row.set("releasedMmol",Value::number(v.releasedMmol));
    row.set("carry",Value::number(v.carry));
    row.set("firstProduction",Value::number(v.firstProduction));
    row.set("firstCrossing",Value::number(v.firstCrossing));
    row.set("firstSustained",Value::number(v.firstSustained));
    row.set("runLength",Value::number(v.runLength));
    row.set("drops",Value::number(v.drops));
    row.set("producedMmol",Value::number(v.producedMmol));
    row.set("consumedMmol",Value::number(v.consumedMmol));
    row.set("persistentSince",Value::number(v.persistentSince()));
    return row;
}

Value isolationObservation(const Isolation& v,const RegionalLife& life,bool includeMap) {
    auto row=Value::object();
    row.set("occupied",Value::number(v.occupied));
    row.set("migrants",Value::number(v.migrants));
    row.set("meanPermille",Value::number(v.meanPermille));
    row.set("fstPermille",Value::number(v.fstPermille));
    row.set("fstDefined",Value::number(v.fstDefined));
    row.set("maxIsolationTicks",Value::number(v.maxIsolationTicks));
    if (includeMap) {
        row.set("markerPermille",array(v.markerPermille));
        row.set("isolatedTicks",array(v.isolatedTicks));
        row.set("toNorth",array(life.toNorth));
        row.set("toSouth",array(life.toSouth));
    }
    return row;
}

Value spatialObservation(const SpatialChemistry& v,bool includeMap) {
    auto row=Value::object();
    row.set("totalMmol",Value::number(v.totalMmol));
    row.set("runoffMmol",Value::number(v.runoffMmol));
    row.set("exchangedMmol",Value::number(v.exchangedMmol));
    row.set("relocatedMmol",Value::number(v.relocatedMmol));
    if (includeMap) {
        row.set("dissolvedPMmol",array(v.dissolvedPMmol));
        row.set("phosphorusPermille",array(v.phosphorusPermille));
        row.set("weatheredPMmol",array(v.weatheredPMmol));
        row.set("recycledPMmol",array(v.recycledPMmol));
        row.set("uptakePMmol",array(v.uptakePMmol));
        row.set("runoffByBandMmol",array(v.runoffByBandMmol));
        row.set("relocationByBandMmol",array(v.relocationByBandMmol));
        row.set("exchangeByFaceMmol",array(v.exchangeByFaceMmol));
    }
    return row;
}

Value multicellObservation(const Multicellularity& v) {
    auto row=Value::object();
    row.set("firstColony",Value::number(v.firstColony));
    row.set("firstDifferentiation",Value::number(v.firstDifferentiation));
    row.set("supportPermille",Value::number(v.supportPermille));
    row.set("sharesPpm",array(v.sharesPpm));
    row.set("fitnessPermille",array(v.fitnessPermille));
    return row;
}

Value coldObservation(const PlanetHistory& h,const OceanInputs& o) {
    const auto& p=h.processes;
    const auto& r=h.regional;
    int resolved=0, interfaces=0, beyondTable=0, work=0, flux=0;
    for (int i=0;i<32;++i) {
        const int k=i+32, t=r.oceanMilliK[i];
        if (!p.tick || !r.oceanLiquidPermille[i] || t>=273150) continue;
        const int n=64-std::popcount(h.continents.rows[i]);
        if (p.valid[k]) resolved+=n;
        if (p.sea.valid[k]) {
            interfaces+=n;
            if (t<272150) beyondTable+=n;
        }
        work+=p.workJ[k];
        flux+=p.sea.flux[k];
    }
    auto row=Value::object();
    row.set("resolvedCells",Value::number(resolved)).set("exchangeCells",Value::number(interfaces))
       .set("extrapolatedK0Cells",Value::number(beyondTable)).set("workJ",Value::number(work))
       .set("netFluxMmol",Value::number(flux));
    const int k=p.source-1;
    if (p.tick && k>=32 && h.continents.rows[k-32]!=~std::uint64_t(0) && r.waterPermille) {
        const auto v=planetary::ocean::seaIceBrine(o.salinityMilli/1000.,(p.sourceTemperature-273150)/1000.);
        row.set("sourceExchangeValid",Value::number(p.sea.valid[k]));
        if (v.valid) row.set("referenceBrineMg",Value::number(int(std::lround(v.brineKg*1.e6))))
                        .set("referenceLatentJ",Value::number(int(std::lround(v.latentJ))));
    }
    return row;
}

Value coupledObservation(const PlanetHistory& h,const Biochemistry& b) {
    auto row=Value::object();
    const auto& p=h.processes;
    const auto& r=h.regional;
    int coldWet=0, unresolved=0;
    for (int i=0;i<32;++i) {
        const int area=64-std::popcount(h.continents.rows[i]);
        if (!r.oceanLiquidPermille[i]) continue;
        if (r.oceanMilliK[i]<273150) coldWet+=area;
        if (p.tick && !p.valid[i+32]) unresolved+=area;
    }
    row.set("seaFreezingMilliK",Value::number(r.seaFreezingMilliK));
    row.set("subzeroLiquidCells",Value::number(coldWet));
    row.set("chemistrySampled",Value::number(p.tick>0));
    row.set("unresolvedLiquidCells",Value::number(unresolved));
    auto sites=Value::array();
    for (int j=0;j<p.sea.sources;++j) {
        const int region=p.sea.regions[j], k=region-1;
        auto site=Value::object();
        site.set("region",Value::number(region));
        site.set("localWater",Value::number(p.localLiquid[k]));
        site.set("solutionValid",Value::number(p.valid[k]));
        const auto it=b.ecology.populations.find({region,2});
        site.set("population",Value::number(int(lib::mechanics::ecologyCount(b.ecology,region,2))));
        site.set("carryMilli",Value::number(it==b.ecology.populations.end()?0:int(it->second.carry)));
        sites.arr.push_back(std::move(site));
    }
    row.set("sources",std::move(sites));
    return row;
}

Value marineObservation(const PlanetHistory& h,bool includeMap) {
    auto row=Value::object();
    const auto& s=h.processes.sea;
    row.set("airMmol",Value::number(s.airMmol));
    row.set("aqueousMmol",Value::number(s.aqueousMmol));
    row.set("openingAirMmol",Value::number(s.openingAirMmol));
    row.set("airWeatheredMmol",Value::number(s.airWeatheredMmol));
    row.set("absorbedMmol",Value::number(s.absorbedMmol));
    row.set("outgassedMmol",Value::number(s.outgassedMmol));
    row.set("activeInterfaces",Value::number(s.activeInterfaces));
    if (includeMap) {
        row.set("activity",array(s.activity));
        row.set("airShare",array(s.airShare));
        row.set("freeBefore",array(s.freeBefore));
        row.set("flux",array(s.flux));
        row.set("target",array(s.target));
        row.set("valid",array(s.valid));
    }
    const auto& bank=h.sources;
    auto sites=Value::array();
    for (int j=0;j<s.sources;++j) {
        const auto& r=bank.history[j];
        const int k=s.regions[j]-1;
        auto site=Value::object();
        site.set("region",Value::number(k+1));
        site.set("inputMmol",Value::number(bank.input[j]));
        site.set("workJ",Value::number(h.processes.workJ[k]));
        site.set("assemblyActive",Value::number(bank.active[j]));
        site.set("firstPopulation",Value::number(bank.first[j] ? bank.first[j] : -1));
        site.set("transferredMmol",Value::number(bank.transferred[j]));
        site.set("founderCarbonMmol",Value::number(bank.founderCarbon[j]));
        site.set("quota",Value::number(bank.quota[j]));
        site.set("counts",array(r.counts));
        site.set("firstAssembly",Value::number(r.firstAssembly));
        site.set("firstCopy",Value::number(r.firstCopy));
        site.set("firstExact",Value::number(r.firstExact));
        site.set("depth",Value::number(r.depth));
        site.set("maxDepth",Value::number(r.maxDepth));
        site.set("noAssemblyStreak",Value::number(r.noAssemblyStreak));
        site.set("assembled",Value::number(r.assembled));
        site.set("copied",Value::number(r.copied));
        site.set("exact",Value::number(r.exact));
        site.set("errors",Value::number(r.errors));
        site.set("decayed",Value::number(r.decayed));
        site.set("boundMmol",Value::number(r.boundMmol));
        site.set("releasedMmol",Value::number(r.releasedMmol));
        site.set("workSpentJ",Value::number(r.workSpentJ));
        sites.push(std::move(site));
    }
    row.set("sources",std::move(sites));
    return row;
}

Value processesObservation(const EarthProcesses& p,bool includeMap) {
    auto row=Value::object();
    row.set("tick",Value::number(p.tick));
    row.set("source",Value::number(p.source));
    row.set("chemicalTicks",Value::number(p.chemicalTicks));
    row.set("copyTicks",Value::number(p.copyTicks));
    row.set("usableJ",Value::number(p.usableJ));
    row.set("unavailableJ",Value::number(p.unavailableJ));
    row.set("wetSites",Value::number(p.wetSites));
    row.set("validSites",Value::number(p.validSites));
    row.set("freeMmol",Value::number(p.freeMmol));
    row.set("bicarbonateMmol",Value::number(p.bicarbonateMmol));
    row.set("carbonateMmol",Value::number(p.carbonateMmol));
    row.set("unresolvedMmol",Value::number(p.unresolvedMmol));
    row.set("localWater",Value::number(p.localWater));
    row.set("sourceTemperature",Value::number(p.sourceTemperature));
    row.set("sourceInputMmol",Value::number(p.source ? p.fixedC[p.source-1] : 0));
    row.set("sourceWorkJ",Value::number(p.source ? p.workJ[p.source-1] : 0));
    auto solution=Value::object();
    solution.set("valid",Value::number(p.sourceSolution.valid));
    solution.set("phMilli",Value::number(p.sourceSolution.phMilli));
    solution.set("co2Mmol",Value::number(p.sourceSolution.co2Mmol));
    solution.set("bicarbonateMmol",Value::number(p.sourceSolution.bicarbonateMmol));
    solution.set("carbonateMmol",Value::number(p.sourceSolution.carbonateMmol));
    solution.set("residualNano",Value::number(p.sourceSolution.residualNano));
    row.set("solution",std::move(solution));
    auto energy=Value::object();
    energy.set("valid",Value::number(p.sourceWork.valid));
    energy.set("carbonJ",Value::number(p.sourceWork.carbonJ));
    energy.set("methaneJ",Value::number(p.sourceWork.methaneJ));
    energy.set("carbonDeltaMilliJ",Value::number(p.sourceWork.carbonDeltaMilliJ));
    energy.set("methaneDeltaMilliJ",Value::number(p.sourceWork.methaneDeltaMilliJ));
    row.set("energy",std::move(energy));
    if (includeMap) {
        row.set("openingC",array(p.openingC));
        row.set("openingH2",array(p.openingH2));
        row.set("remainingC",array(p.remainingC));
        row.set("remainingH2",array(p.remainingH2));
        row.set("phMilli",array(p.phMilli));
        row.set("freeC",array(p.freeC));
        row.set("fixedC",array(p.fixedC));
        row.set("methaneC",array(p.methaneC));
        row.set("workJ",array(p.workJ));
        row.set("capacity",array(p.capacity));
        row.set("valid",array(p.valid));
    }
    return row;
}

Value prebioticObservation(const PlanetHistory& h) {
    auto row=Value::object();
    const auto& v=h.replicas;
    row.set("boundMmol",Value::number(v.boundMmol));
    row.set("releasedMmol",Value::number(v.releasedMmol));
    row.set("workSpentJ",Value::number(v.workSpentJ));
    row.set("assembled",Value::number(v.assembled));
    row.set("copied",Value::number(v.copied));
    row.set("exact",Value::number(v.exact));
    row.set("errors",Value::number(v.errors));
    row.set("decayed",Value::number(v.decayed));
    row.set("depth",Value::number(v.depth));
    row.set("maxDepth",Value::number(v.maxDepth));
    row.set("firstAssembly",Value::number(v.firstAssembly));
    row.set("firstCopy",Value::number(v.firstCopy));
    row.set("firstExact",Value::number(v.firstExact));
    row.set("noAssemblyStreak",Value::number(v.noAssemblyStreak));
    row.set("longestNoAssemblyStreak",Value::number(v.longestNoAssemblyStreak));
    row.set("counts",array(v.counts));
    row.set("classDepth",array(v.classDepth));
    row.set("copiesByClass",array(v.copiesByClass));
    row.set("inputMmol",Value::number(h.precursorInput));
    row.set("founderClasses",array(h.founderClasses));
    row.set("assemblyActive",Value::number(h.assemblyActive));
    row.set("transferredMmol",Value::number(h.transferredMmol));
    row.set("founderCarbonMmol",Value::number(h.founderCarbonMmol));
    row.set("firstPopulation",Value::number(h.firstPopulation));
    row.set("foundingDepth",Value::number(h.foundingDepth));
    row.set("foundingRegion",Value::number(h.foundingRegion));
    return row;
}

Value hydrothermalObservation(const Hydrothermal& v) {
    auto row=Value::object();
    row.set("initialReserveMmol",Value::number(v.initialReserveMmol));
    row.set("reserveMmol",Value::number(v.reserveMmol));
    row.set("releasedMmol",Value::number(v.releasedMmol));
    row.set("releasedTotalMmol",Value::number(v.releasedTotalMmol));
    row.set("carry",Value::number(v.carry));
    row.set("activityPermille",Value::number(v.activityPermille));
    row.set("fixationPermille",Value::number(v.fixationPermille));
    return row;
}

Value poolObservation(const NutrientPool& v) {
    auto row=Value::object();
    row.set("mineralMmol",Value::number(v.mineralMmol));
    row.set("boundMmol",Value::number(v.boundMmol));
    row.set("detritusMmol",Value::number(v.detritusMmol));
    row.set("depositedMmol",Value::number(v.depositedMmol));
    row.set("settledMmol",Value::number(v.settledMmol));
    row.set("releasedMmol",Value::number(v.releasedMmol));
    row.set("uptakeMmol",Value::number(v.uptakeMmol));
    row.set("turnoverMmol",Value::number(v.turnoverMmol));
    row.set("recycledMmol",Value::number(v.recycledMmol));
    row.set("availablePermille",Value::number(v.availablePermille));
    row.set("uptakeCarry",Value::number(v.uptakeCarry));
    row.set("recyclingCarry",Value::number(v.recyclingCarry));
    return row;
}

Value nutrientObservation(const NutrientCycles& v) {
    auto row=Value::object();
    row.set("tick",Value::number(v.tick));
    row.set("waterPermille",Value::number(v.waterPermille));
    row.set("oxygenPpm",Value::number(v.oxygenPpm));
    row.set("livingCMmol",Value::number(v.livingCMmol));
    row.set("limitationPermille",Value::number(v.limitationPermille));
    row.set("nitrogen",poolObservation(v.nitrogen));
    row.set("sulfur",poolObservation(v.sulfur));
    return row;
}

Value membraneObservation(const Membranes& v) {
    auto row=Value::object();
    row.set("workJ",Value::number(v.workJ));
    row.set("costJ",Value::number(v.costJ));
    row.set("usefulJ",Value::number(v.usefulJ));
    row.set("usefulPermille",Value::number(v.usefulPermille));
    row.set("stabilityPermille",Value::number(v.stabilityPermille));
    row.set("transportPermille",Value::number(v.transportPermille));
    row.set("waterActivityPermille",Value::number(v.waterActivityPermille));
    row.set("sharesPpm",array(v.sharesPpm));
    row.set("fitnessPermille",array(v.fitnessPermille));
    row.set("costPermille",array(v.costPermille));
    return row;
}

Value oxygenWaterObservation(const OceanOxygen& v) {
    auto row=Value::object();
    row.set("surfaceMmol",Value::number(v.surfaceMmol));
    row.set("deepMmol",Value::number(v.deepMmol));
    row.set("totalMmol",Value::number(v.totalMmol));
    row.set("consumedMmol",Value::number(v.consumedMmol));
    row.set("airToSeaMmol",Value::number(v.airToSeaMmol));
    row.set("surfaceToDeepMmol",Value::number(v.surfaceToDeepMmol));
    row.set("oxygenPa",Value::number(v.oxygenPa));
    row.set("targetMmol",Value::number(v.targetMmol));
    row.set("solubilityPermille",Value::number(v.solubilityPermille));
    return row;
}

Value biomassObservation(const Biomass& v) {
    auto row=Value::object();
    row.set("detritusMmol",Value::number(v.detritusMmol));
    row.set("supportPermille",Value::number(v.supportPermille));
    row.set("uptakeMmol",Value::number(v.uptakeMmol));
    row.set("turnoverMmol",Value::number(v.turnoverMmol));
    row.set("grazedMmol",Value::number(v.grazedMmol));
    row.set("huntedMmol",Value::number(v.huntedMmol));
    row.set("herbivoreGainMmol",Value::number(v.herbivoreGainMmol));
    row.set("predatorGainMmol",Value::number(v.predatorGainMmol));
    row.set("livingMmol",array(v.livingMmol));
    row.set("turnoverCarry",array(v.turnoverCarry));
    row.set("feedingCarry",array(v.feedingCarry));
    row.set("assimilationCarry",array(v.assimilationCarry));
    return row;
}

Value respirationObservation(const Respiration& v) {
    auto row=Value::object();
    row.set("firstAerobicWork",Value::number(v.firstAerobicWork));
    row.set("oxygenPa",Value::number(v.oxygenPa));
    row.set("availabilityPermille",Value::number(v.availabilityPermille));
    row.set("toxicityPermille",Value::number(v.toxicityPermille));
    row.set("carbonPermille",Value::number(v.carbonPermille));
    row.set("chemicalPermille",Value::number(v.chemicalPermille));
    row.set("aerobicPermille",Value::number(v.aerobicPermille));
    row.set("demandPermille",Value::number(v.demandPermille));
    row.set("supportPermille",Value::number(v.supportPermille));
    row.set("sharesPpm",array(v.sharesPpm));
    row.set("fitnessPermille",array(v.fitnessPermille));
    return row;
}

Value volcanicObservation(const VolcanicFlux& v) {
    auto row=Value::object();
    row.set("co2Mmol",Value::number(v.co2Mmol));
    row.set("h2Mmol",Value::number(v.h2Mmol));
    row.set("totalCO2Mmol",Value::number(v.totalCO2Mmol));
    row.set("totalH2Mmol",Value::number(v.totalH2Mmol));
    row.set("remainingCO2Mmol",Value::number(v.remainingCO2Mmol));
    row.set("remainingH2Mmol",Value::number(v.remainingH2Mmol));
    row.set("targetH2Permille",Value::number(v.targetH2Permille));
    row.set("actualH2Permille",Value::number(v.actualH2Permille));
    row.set("carryCO2",Value::number(v.carryCO2));
    row.set("carryH2",Value::number(v.carryH2));
    return row;
}

Value inheritanceObservation(const Inheritance& v) {
    auto row=Value::object();
    row.set("cooperationPermille",Value::number(v.cooperationPermille));
    row.set("specializationPermille",Value::number(v.specializationPermille));
    row.set("defensePermille",Value::number(v.defensePermille));
    row.set("sharesPpm",array(v.sharesPpm));
    row.set("fitnessPermille",array(v.fitnessPermille));
    return row;
}

Value developmentObservation(const Organization& v) {
    auto row=Value::object();
    row.set("firstSpecialization",Value::number(v.firstSpecialization));
    row.set("firstTissue",Value::number(v.firstTissue));
    row.set("firstOrgan",Value::number(v.firstOrgan));
    row.set("budgetPermille",Value::number(v.budgetPermille));
    row.set("spentPermille",Value::number(v.spentPermille));
    row.set("supportPermille",Value::number(v.supportPermille));
    row.set("herbivorePermille",Value::number(v.herbivorePermille));
    row.set("predatorPermille",Value::number(v.predatorPermille));
    row.set("rolesPpm",array(v.rolesPpm));
    row.set("tissuesPermille",array(v.tissuesPermille));
    row.set("organsPermille",array(v.organsPermille));
    return row;
}

Value webObservation(const FoodWeb& v,bool includeMap) {
    auto row=Value::object();
    row.set("herbivores",Value::number(v.herbivores));
    row.set("predators",Value::number(v.predators));
    row.set("firstHerbivore",Value::number(v.firstHerbivore));
    row.set("firstPredator",Value::number(v.firstPredator));
    row.set("foundedHerbivores",Value::number(v.foundedHerbivores));
    row.set("foundedPredators",Value::number(v.foundedPredators));
    row.set("lostHerbivores",Value::number(v.lostHerbivores));
    row.set("lostPredators",Value::number(v.lostPredators));
    row.set("eatenBasalMilli",Value::number(v.eatenBasalMilli));
    row.set("eatenHerbivoreMilli",Value::number(v.eatenHerbivoreMilli));
    row.set("birthsMilli",Value::number(v.birthsMilli));
    row.set("deathsMilli",Value::number(v.deathsMilli));
    row.set("pressurePermille",Value::number(v.pressurePermille));
    row.set("droppedCarryMilli",Value::number(v.droppedCarryMilli));
    row.set("consumerCarryMilli",Value::number(v.consumerCarryMilli));
    row.set("clampedMilli",Value::number(v.clampedMilli));
    if (includeMap) {
        row.set("herbivoresByRegion",array(v.herbivoresByRegion));
        row.set("predatorsByRegion",array(v.predatorsByRegion));
    }
    return row;
}

Value historyObservation(const PlanetHistory& h,bool coupled) {
    auto row=Value::object();
    row.set("coreK",Value::number(h.interior.coreK));
    row.set("mantleK",Value::number(h.interior.mantleK));
    row.set("coreHeatGW",Value::number(h.interior.coreHeatGW));
    row.set("surfaceHeatGW",Value::number(h.interior.surfaceHeatGW));
    if (coupled) {
        row.set("crustK",Value::number(h.interior.crustK));
        row.set("crustHeatGW",Value::number(h.interior.crustHeatGW));
        row.set("crustRadiogenicGW",Value::number(h.interior.crustRadiogenicGW));
        row.set("mantleRadiogenicGW",Value::number(h.interior.mantleRadiogenicGW));
        row.set("coreCarry",Value::number(h.interior.coreCarry));
        row.set("mantleCarry",Value::number(h.interior.mantleCarry));
        row.set("crustCarry",Value::number(h.interior.crustCarry));
        row.set("mantleCapacity",Value::number(h.interior.mantleCapacity));
        row.set("crustCapacity",Value::number(h.interior.crustCapacity));
    }
    row.set("adiabaticGW",Value::number(h.interior.adiabaticGW));
    row.set("radiogenicGW",Value::number(h.interior.radiogenicGW));
    row.set("longitudeA",Value::number(h.interior.longitudeA));
    row.set("longitudeB",Value::number(h.interior.longitudeB));
    row.set("separationMilliDeg",Value::number(h.interior.separationMilliDeg));
    row.set("tectonicPermille",Value::number(h.interior.tectonicPermille));
    row.set("magneticPermille",Value::number(h.interior.magneticPermille));
    row.set("convergencePermille",Value::number(h.interior.convergencePermille));
    row.set("divergencePermille",Value::number(h.interior.divergencePermille));
    row.set("upliftPermille",Value::number(h.interior.upliftPermille));
    row.set("volcanismPermille",Value::number(h.interior.volcanismPermille));
    row.set("ageMilliMa",Value::number(h.star.ageMilliMa));
    row.set("luminosityPermille",Value::number(h.star.luminosityPermille));
    row.set("fluxPermille",Value::number(h.star.fluxPermille));
    row.set("xuvPermille",Value::number(h.star.xuvPermille));
    row.set("pressurePa",Value::number(h.star.pressurePa));
    row.set("backgroundPa",Value::number(h.star.backgroundPa));
    row.set("lostPa",Value::number(h.star.lostPa));
    row.set("lossPa",Value::number(h.star.lossPa));
    row.set("icePermille",Value::number(h.ice.icePermille));
    row.set("albedoPermille",Value::number(h.ice.albedoPermille));
    row.set("glaciations",Value::number(h.ice.glaciations));
    row.set("deglaciations",Value::number(h.ice.deglaciations));
    row.set("impactChancePpm",Value::number(h.events.impactChancePpm));
    row.set("eruptionChancePpm",Value::number(h.events.eruptionChancePpm));
    row.set("impactorsPermille",Value::number(h.events.impactorsPermille));
    row.set("impactCount",Value::number(h.events.impactCount));
    row.set("eruptionCount",Value::number(h.events.eruptionCount));
    row.set("phosphorusTotalMmol",Value::number(h.events.phosphorusTotalMmol));
    row.set("co2TotalMmol",Value::number(h.events.co2TotalMmol));
    row.set("h2TotalMmol",Value::number(h.events.h2TotalMmol));
    row.set("population",Value::number(h.crises.population));
    row.set("livingLines",Value::number(h.crises.livingLines));
    row.set("lostLines",Value::number(h.crises.lostLines));
    row.set("declinePermille",Value::number(h.crises.declinePermille));
    row.set("collapses",Value::number(h.crises.collapses));
    row.set("extinctions",Value::number(h.crises.extinctions));
    row.set("albedoUsed",Value::number(h.albedoUsed));
    row.set("absorbedPermille",Value::number(h.absorbedPermille));
    row.set("emissionMilliK",Value::number(h.emissionMilliK));
    row.set("greenhouseMilliK",Value::number(h.greenhouseMilliK));
    row.set("climateMilliK",Value::number(h.climateMilliK));
    row.set("stressPermille",Value::number(h.stressPermille));
    row.set("weatheringPermille",Value::number(h.weatheringPermille));
    row.set("turnoverPermille",Value::number(h.turnoverPermille));
    row.set("generatedImpacts",Value::number(h.events.impacts));
    row.set("generatedEruptions",Value::number(h.events.eruptions));
    row.set("stellarStressPermille",Value::number(h.star.stressPermille));
    row.set("glaciated",Value::boolean_(h.ice.glaciated));
    row.set("iceTransition",Value::boolean_(h.ice.changed));
    row.set("temperatureClipped",Value::boolean_(h.clipped));
    row.set("collapseNow",Value::boolean_(h.crises.collapseNow));
    row.set("extinctionNow",Value::boolean_(h.crises.extinctionNow));
    return row;
}

Value geologyObservation(World& world,Entity id) {
    const auto& g=world.get<Geochemistry>(id);
    const auto& s=world.get<OxygenSinks>(id);
    const auto& m=world.get<ElementCycle>(id);
    const auto& r=world.get<Redox>(id);
    auto row=Value::object();
    row.set("transportEvaluated",Value::boolean_(m.tick>0));
    const auto& earth=world.get<EarthExperiment>(id);
    if (earth.input.geology.pulseCount || earth.input.history.enabled) {
        const auto& v=earth.effects;
        row.set("impacts",Value::number(v.impacts)).set("eruptions",Value::number(v.eruptions))
           .set("effectiveLightPermille",Value::number(v.lightPermille))
           .set("dimmingPermille",Value::number(v.dimmingPermille))
           .set("impactHeatMilliK",Value::number(v.heatMilliK))
           .set("addedPMmol",Value::number(v.addedPMmol))
           .set("addedCO2Mmol",Value::number(v.addedCO2Mmol))
           .set("addedH2Mmol",Value::number(v.addedH2Mmol))
           .set("externalPMmol",Value::number(v.totalPMmol))
           .set("externalCO2Mmol",Value::number(r.externalCO2Mmol))
           .set("externalH2Mmol",Value::number(s.externalH2Mmol))
           .set("externalPotentialJ",Value::number(externalPotentialJ(r)));
    }
    const auto* h=earth.input.history.enabled ? &world.get<PlanetHistory>(id) : nullptr;
    const int pressure=h ? h->star.pressurePa : earth.input.pressurePa;
    const int open=h ? 1000-h->ice.icePermille : 1000;
    const int water=liquidInventory(earth.temperatureMilliK,pressure,earth.input.inventory)[0];
    const int liquidWater=earth.input.history.regionalClimate ? h->regional.liquidPermille*1000 :
        (water*open/1000 ? earth.partition.solventMmol[0]*open/1000 : 0);
    row.set("liquidWaterMmol",Value::number(liquidWater));
    row.set("totalPMmol",Value::number(g.totalPMmol));
    row.set("rockPMmol",Value::number(g.rockPMmol));
    row.set("dissolvedPMmol",Value::number(g.dissolvedPMmol));
    row.set("organicPMmol",Value::number(g.organicPMmol));
    row.set("sedimentPMmol",Value::number(g.sedimentPMmol));
    row.set("phosphorusPermille",Value::number(g.phosphorusPermille));
    row.set("weatheredPMmol",Value::number(g.weatheredPMmol));
    row.set("uptakePMmol",Value::number(g.uptakePMmol));
    row.set("recycledPMmol",Value::number(g.recycledPMmol));
    row.set("buriedPMmol",Value::number(g.buriedPMmol));
    row.set("upliftPMmol",Value::number(g.upliftPMmol));
    row.set("weatheredCO2Mmol",Value::number(g.weatheredCO2Mmol));
    row.set("returnedCO2Mmol",Value::number(g.returnedCO2Mmol));
    row.set("burialFluxMmol",Value::number(g.buriedCMmol));
    row.set("returnedCMmol",Value::number(g.returnedCMmol));
    row.set("ferrousMmol",Value::number(s.ferrousMmol));
    row.set("ferricMmol",Value::number(s.ferricMmol));
    row.set("reducedHydrogenMmol",Value::number(s.reducedHydrogenMmol));
    row.set("waterMmol",Value::number(s.waterMmol));
    row.set("ironSinkMmol",Value::number(s.ironSinkMmol));
    row.set("hydrogenSinkMmol",Value::number(s.hydrogenSinkMmol));
    row.set("dissipatedMilliJ",Value::number(s.dissipatedMilliJ));
    row.set("dissipatedTotalMilliJ",Value::number(s.dissipatedTotalMilliJ));
    row.set("mobileMmol",Value::number(m.mobileMmol));
    row.set("depositedMmol",Value::number(m.depositedMmol));
    row.set("settledMmol",Value::number(m.settledMmol));
    row.set("releasedMmol",Value::number(m.releasedMmol));
    row.set("soluteMicromol",Value::number(m.soluteMicromol));
    row.set("waterActivityPermille",Value::number(m.waterActivityPermille));
    row.set("rockCO2Mmol",Value::number(r.rockCO2Mmol));
    row.set("buriedCMmol",Value::number(r.buriedCMmol));
    row.set("geologicalOxygenMmol",Value::number(r.geologicalOxygenMmol));
    row.set("sinkPotentialMilliJ",Value::number(sinkPotentialMilliJ(s)));
    return row;
}

Value observation(const EarthExperiment& e,const Redox& r,const Biochemistry& b,const Cognition& c) {
    auto lines=Value::array();
    constexpr const char* names[]={"water-photo","water-chemical","ammonia","methane"};
    for (int i=0;i<4;++i) {
        const auto& l=b.lines[i];
        auto line=Value::object();
        line.set("name",Value::string(names[i])).set("count",Value::number(bioCount(b,i)))
            .set("bornAt",Value::number(l.bornAt)).set("extinctAt",Value::number(l.extinctAt))
            .set("opportunity",Value::number(l.opportunity)).set("toxicity",Value::number(l.toxicity))
            .set("tolerance",Value::number(l.tolerance));
        lines.push(std::move(line));
    }
    const auto& k=c.culture;
    auto plan=Value::array();
    for (int i=0;i<k.steps;++i) plan.push(Value::number(k.plan[i]));
    auto row=Value::object();
    row.set("tick",Value::number(r.tick)).set("temperatureMilliK",Value::number(e.temperatureMilliK))
       .set("liquidPermille",array(e.liquid)).set("lines",std::move(lines))
       .set("oxygenPpm",Value::number(r.oxygenPpm)).set("co2Mmol",Value::number(r.carbonDioxide))
       .set("h2Mmol",Value::number(r.hydrogen)).set("cMmol",Value::number(r.carbon))
       .set("ch4Mmol",Value::number(r.methane)).set("h2oMmol",Value::number(r.water))
       .set("fixedMmol",Value::number(r.fixed)).set("oxidizedMmol",Value::number(r.oxidized))
       .set("reducedMmol",Value::number(r.reduced)).set("lightJ",Value::number(r.lightJ))
       .set("anaerobicJ",Value::number(r.anaerobicJ)).set("aerobicJ",Value::number(r.aerobicJ))
       .set("dissipatedJ",Value::number(r.dissipatedJ)).set("potentialJ",Value::number(redoxPotentialJ(r)))
       .set("support",Value::number(c.support)).set("organization",Value::number(c.organization))
       .set("strategyPpm",array(c.shares)).set("inherited",Value::number(k.inherited))
       .set("repertoire",Value::number(k.repertoire)).set("improvement",Value::number(k.improvement))
       .set("pairCost",Value::number(k.cost)).set("transferCost",Value::number(k.transferCost))
       .set("transferPlan",std::move(plan)).set("streak",Value::number(k.streak));
    return row;
}
} // namespace

enum class ExperimentMode { Standard, Calibrated, Coupled, Circulation, Transitions, Complexity, Carbon, Origins, Prebiotic, Processes, Ocean, CoupledOcean, ColdOcean, OceanBalance };
static std::string experimentReply(const std::string& args,bool table,bool geological,bool evolving,ExperimentMode mode) {
    const bool balance=mode==ExperimentMode::OceanBalance;
    const bool coldOcean=balance || mode==ExperimentMode::ColdOcean;
    const bool coupledOcean=coldOcean || mode==ExperimentMode::CoupledOcean;
    const bool ocean=coupledOcean || mode==ExperimentMode::Ocean;
    const bool processes=ocean || mode==ExperimentMode::Processes;
    const bool prebiotic=processes || mode==ExperimentMode::Prebiotic;
    const bool origins=prebiotic || mode==ExperimentMode::Origins;
    const bool carbon=origins || mode==ExperimentMode::Carbon;
    const bool complexity=carbon || mode==ExperimentMode::Complexity;
    const bool transitions=complexity || mode==ExperimentMode::Transitions;
    const bool circulation=transitions || mode==ExperimentMode::Circulation;
    const bool coupled=circulation || mode==ExperimentMode::Coupled;
    const bool earth=mode!=ExperimentMode::Standard;
    if (evolving && table) throw std::invalid_argument("Planetary history requires a time series");
    geological|=evolving;
    int mapInterval=0;
    auto x=balance ? oceanBalanceEarth() : coldOcean ? coldOceanEarth() : coupledOcean ? coupledOceanEarth() : ocean ? oceanEarth() : processes ? processesEarth() : prebiotic ? prebioticEarth() : origins ? originsEarth() : carbon ? carbonEarth() : complexity ? complexEarth() : transitions ? transitionEarth() : circulation ? circulatingEarth() : coupled ? coupledEarth() : earth ? calibratedEarth() : evolving ? evolvingEarth() : geological ? geologicalEarth() : EarthInputs{};
    int requested=maxGenerations,interval=16,alternatives=0;
    std::map<std::string,int*> fields{
        {"generations",&requested},{"interval",&interval},{"alternatives",&alternatives},
        {"temperatureC",&x.temperatureC},{"pressurePa",&x.pressurePa},{"interiorPermille",&x.interiorPermille},
        {"lightPermille",&x.lightPermille},{"stressPermille",&x.stressPermille},
        {"oxygenPpm",&x.oxygenPpm},{"co2Stock",&x.co2Stock},{"hydrogenStock",&x.hydrogenStock},
        {"waterPermille",&x.inventory[0]},{"ammoniaPermille",&x.inventory[1]},{"methanePermille",&x.inventory[2]},
        {"photoCapacity",&x.photoCapacity},{"chemicalCapacity",&x.chemicalCapacity},
        {"challengePermille",&x.challengePermille},{"transmissionPermille",&x.transmissionPermille},
        {"rockPermille",&x.elements.rockPermille}
    };
    auto& geo=x.geology;
    std::map<std::string,ElementAmounts*> maps{
        {"elements",&x.elements.mmol},{"accessPermille",&x.elements.access}
    };
    if (geological) {
        fields.insert({{"ironRate",&geo.ironRate},{"hydrogenRate",&geo.hydrogenRate},
            {"cycles",&geo.cycles},{"weatheringPermille",&geo.weatheringPermille},
            {"burialPermille",&geo.burialPermille},{"recyclingPermille",&geo.recyclingPermille},
            {"ferrousMmol",&x.elements.ferrousMmol},{"reducedHydrogenMmol",&x.elements.reducedHydrogenMmol}});
        maps.insert({{"settlingPermille",&geo.settling},{"releasePermille",&geo.release},
                     {"solutePermille",&geo.solute}});
    }
    if (evolving) {
        auto& y=x.history;
        fields.insert({{"seed",&y.seed},{"mobilityPermille",&y.mobilityPermille},
            {"dynamoPermille",&y.dynamoPermille},{"orbitMilliAu",&y.orbitMilliAu},
            {"gravityMilliG",&y.gravityMilliG},{"escapePermille",&y.escapePermille},
            {"bombardmentPermille",&y.bombardmentPermille},{"eruptionPermille",&y.eruptionPermille},
            {"iceFeedbackPermille",&y.iceFeedbackPermille}});
    }
    if (earth) {
        auto& y=x.history;
        fields.insert({{"heatTransportPermille",&y.heatTransportPermille},
            {"radiogenicPermille",&y.radiogenicPermille},{"geography",&y.geography},
            {"shortEvents",&y.shortEvents},{"heatDays",&y.heatDays},{"dustDays",&y.dustDays},
            {"stepDays",&y.stepDays},{"acutePermille",&y.acutePermille},{"mapInterval",&mapInterval}});
    }
    if (coupled) {
        auto& y=x.history;
        fields.insert({{"splitCrust",&y.splitCrust},{"crustSharePermille",&y.crustSharePermille},
            {"crustConductivityPermille",&y.crustConductivityPermille},{"mantleNitrogenPa",&y.mantleNitrogenPa},
            {"mantleCO2Mmol",&y.mantleCO2Mmol},{"mantleH2Mmol",&y.mantleH2Mmol},
            {"outgasPermille",&y.outgasPermille},{"regionalClimate",&y.regionalClimate},
            {"transportPermille",&y.transportPermille}});
    }
    if (circulation) {
        auto& y=x.history;
        fields.insert({{"airPermille",&y.airPermille},{"rotationPermille",&y.rotationPermille},
            {"currentPermille",&y.currentPermille},{"migrationPermille",&y.migrationPermille},
            {"regionalLife",&y.regionalLife},{"crustEvolutionPermille",&y.crustEvolutionPermille}});
    }
    if (transitions) {
        auto& y=x.history;
        fields.insert({{"geneticIsolation",&y.geneticIsolation},{"driftPermille",&y.driftPermille},
            {"spatialChemistry",&y.spatialChemistry},{"mixingPermille",&y.mixingPermille},
            {"exposedIronPermille",&y.exposedIronPermille},{"ironReleasePermille",&y.ironReleasePermille},
            {"multicellularity",&y.multicellularity},{"cooperationPermille",&y.cooperationPermille}});
    }
    if (complexity) {
        auto& y=x.history;
        fields.insert({{"inheritance",&y.inheritance},{"variationPermille",&y.variationPermille},
            {"development",&y.development},{"organizationPermille",&y.organizationPermille},
            {"feedingPermille",&y.feedingPermille}});
    }
    if (carbon) {
        auto& y=x.history;
        fields.insert({{"organicBurialPermille",&y.organicBurialPermille},
                       {"biomass",&y.biomass},
                       {"assimilationPermille",&y.assimilationPermille},
                       {"respirationEvolution",&y.respirationEvolution},
                       {"respirationVariationPermille",&y.respirationVariationPermille},
                       {"volcanicCO2Mmol",&y.volcanicCO2Mmol},
                       {"volcanicH2Mmol",&y.volcanicH2Mmol},
                       {"earlyH2Permille",&y.earlyH2Permille},
                       {"lateH2Permille",&y.lateH2Permille}});
    }
    if (origins) {
        auto& y=x.history;
        fields.insert({{"ventReservePermille",&y.ventReservePermille},
                       {"ventRatePermille",&y.ventRatePermille},
                       {"chemosynthesisPermille",&y.chemosynthesisPermille},
                       {"membranes",&y.membranes},
                       {"membraneVariationPermille",&y.membraneVariationPermille},
                       {"oceanOxygen",&y.oceanOxygen},
                       {"nutrientCycles",&y.nutrientCycles},
                       {"nutrientRecyclingPermille",&y.nutrientRecyclingPermille}});
    }
    if (prebiotic) {
        auto& y=x.history;
        fields.insert({{"prebiotic",&y.prebiotic},
                       {"abioticPermille",&y.abioticPermille},
                       {"assemblyPermille",&y.assemblyPermille},
                       {"copyingPermille",&y.copyingPermille},
                       {"fidelityPermille",&y.fidelityPermille},
                       {"decayPermille",&y.decayPermille},
                       {"selectionPermille",&y.selectionPermille},
                       {"assemblySteps",&y.assemblySteps},
                       {"transferToLife",&y.transferToLife}});
    }
    if (processes) {
        auto& y=x.history.process;
        fields.insert({{"processes",&y.processes},
                       {"chemistrySteps",&y.chemistrySteps},
                       {"copySteps",&y.copySteps},
                       {"sourceRegion",&y.sourceRegion},
                       {"outletPermille",&y.outletPermille},
                       {"resourceMixPermille",&y.resourceMixPermille},
                       {"conversionPermille",&y.conversionPermille},
                       {"solutionVolumeL",&y.solutionVolumeL},
                       {"alkalinityMicroEqL",&y.alkalinityMicroEqL},
                       {"carbonateEnabled",&y.carbonateEnabled},
                       {"workLimitEnabled",&y.workLimitEnabled}});
    }
    if (ocean) {
        auto& y=x.history.process.ocean;
        if (balance) fields.insert({"continuousCarbonate",&y.continuousCarbonate});
        if (coldOcean) fields.insert({{"coldChemistry",&y.coldChemistry},{"coldWork",&y.coldWork},
                                      {"coldExchange",&y.coldExchange}});
        if (coupledOcean) fields.insert({{"salineFreezing",&y.salineFreezing},
                                         {"extendedAlkalinity",&y.extendedAlkalinity}});
        fields.insert({{"marine",&y.marine},
                       {"salinityMilli",&y.salinityMilli},
                       {"initialAirPermille",&y.initialAirPermille},
                       {"exchangePermille",&y.exchangePermille},
                       {"sourceRegion2",&y.sourceRegion2},
                       {"sourceRegion3",&y.sourceRegion3},
                       {"sourceRegion4",&y.sourceRegion4}});
    }
    Value object;
    if (args.size()>8192 || !plugins::json::parse(args,object) || !object.isObject())
        throw std::invalid_argument("Expected a JSON object up to 8192 bytes");
    for (const auto& [key,v]:object.obj) {
        if (object.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (geological && key=="pulses") readPulses(v,geo);
        else if (auto it=maps.find(key);it!=maps.end()) {
            if (!v.isObject()) throw std::invalid_argument("Expected element symbol map");
            for (const auto& [symbol,value]:v.obj) {
                if (v.find(symbol)!=&value) throw std::invalid_argument("Duplicate symbol");
                const int i=elementIndex(symbol);
                (*it->second)[i]=integer(value);
            }
        } else if (auto f=fields.find(key);f!=fields.end()) *f->second=integer(v);
        else throw std::invalid_argument("Unknown Earth parameter");
    }
    if (coupledOcean && !x.history.process.ocean.marine)
        throw std::invalid_argument("earthCoupled requires marine processes");
    if (requested<0 || requested>maxGenerations || interval<1 || interval>maxGenerations ||
        alternatives<0 || alternatives>1) throw std::invalid_argument("Invalid sampling or mode");
    for (int i=0;i<geo.pulseCount;++i)
        if (geo.pulses[i].tick>requested) throw std::invalid_argument("Pulse after end of run");
    if (mapInterval<0 || mapInterval>maxGenerations || (mapInterval && !x.history.geography))
        throw std::invalid_argument("Invalid map interval or geography disabled");
    x.alternatives=alternatives;
    World world;
    const auto id=foundEarth(world,x);
    const auto& e=world.get<EarthExperiment>(id);
    const auto& r=world.get<Redox>(id);
    const auto& b=world.get<Biochemistry>(id);
    const auto& c=world.get<Cognition>(id);
    auto result=Value::object(),settings=Value::object();
    for (auto& [key,p]:fields) settings.set(key,Value::number(*p));
    if (geo.pulseCount) settings.set("pulses",object["pulses"]);
    result.set("schema",Value::number(balance ? 25 : coldOcean ? 24 : coupledOcean ? 23 : ocean ? 21 : processes ? 20 : prebiotic ? 19 : origins ? 18 : carbon ? 17 : complexity ? 16 : transitions ? 15 : circulation ? 14 : coupled ? 13 : earth ? 12 : evolving ? 11 : geological ? 10 : 9)).set("settings",std::move(settings))
          .set("experiment",Value::string(balance ? "earthOceanBalance" : coldOcean ? "earthColdOcean" : coupledOcean ? "earthCoupled" : ocean ? "earthOcean" : processes ? "earthProcesses" : prebiotic ? "earthPrebiotic" : origins ? "earthOrigins" : carbon ? "earthCarbon" : complexity ? "earthComplexity" : transitions ? "earthTransitions" : circulation ? "earthCirculation" : coupled ? "earthSystem" : earth ? "earthHistory" : evolving ? "planetHistory" : table ? "elements" : geological ? "geochemistry" : "intelligence"))
          .set("solventMmol",array(e.partition.solventMmol));
    if (!geological) result.set("elements",inventoryReport(e,table));
    if (table) {
        result.set("temperatureMilliK",Value::number(e.temperatureMilliK));
        return plugins::json::dump(result);
    }
    const auto* h=evolving ? &world.get<PlanetHistory>(id) : nullptr;
    bool field=h && h->interior.magneticPermille>0;
    auto history=Value::array();
    for (int t=0;t<=requested;++t) {
        if (t) advanceEarth(world,id);
        bool event=e.effects.impacts || e.effects.eruptions;
        if (h) {
            const bool active=h->interior.magneticPermille>0;
            event|=field!=active || h->ice.changed || h->crises.collapseNow || h->crises.extinctionNow;
            field=active;
        }
        for (auto time:{c.firstLife,c.firstOxygen,c.multicellular,c.mobile,c.learning,c.planning,c.cumulative})
            event|=time==t;
        for (const auto& line:b.lines) event|=line.bornAt==t || line.extinctAt==t;
        if (transitions) {
            const auto& o=h->oxygenation;
            event|=o.firstProduction==t || o.firstCrossing==t || o.runLength==o.persistenceTicks ||
                   h->multicell.firstColony==t || h->multicell.firstDifferentiation==t;
        }
        if (complexity)
            event|=h->development.firstSpecialization==t || h->development.firstTissue==t ||
                   h->development.firstOrgan==t || b.web.firstHerbivore==t || b.web.firstPredator==t;
        if (carbon && x.history.respirationEvolution) event|=h->breathing.firstAerobicWork==t;
        if (origins) event|=h->firstDarkFixation==t;
        if (x.history.prebiotic) {
            const auto& v=h->replicas;
            event|=v.firstAssembly==t || v.firstCopy==t || v.firstExact==t || h->firstPopulation==t ||
                   (v.firstAssembly>=0 && t==v.firstAssembly+x.history.assemblySteps);
        }
        if (x.history.process.ocean.marine)
            for (int j=0;j<h->processes.sea.sources;++j) {
                const auto& r=h->sources.history[j];
                event|=r.firstAssembly==t || r.firstCopy==t || r.firstExact==t || h->sources.first[j]==t;
            }
        const bool includeMap=mapInterval && (t%mapInterval==0 || t==requested);
        if (includeMap || event || c.culture.improvement || t%interval==0 || t==requested) {
            auto row=observation(e,r,b,c);
            if (geological) row.set("geology",geologyObservation(world,id));
            if (h) row.set("planet",historyObservation(*h,coupled));
            if (coupled) row.set("outgassing",gasObservation(h->gases));
            if (coupled && x.history.regionalClimate)
                row.set("regional",regionalObservation(*h,includeMap));
            if (circulation) {
                row.set("crust",crustObservation(h->interior));
                if (x.history.regionalClimate) {
                    row.set("air",airObservation(h->air,includeMap));
                    row.set("ocean",oceanObservation(h->ocean,includeMap));
                }
                if (x.history.regionalLife) row.set("ecosystems",lifeObservation(b,includeMap));
            }
            if (transitions) {
                row.set("oxygenation",oxygenationObservation(h->oxygenation));
                if (x.history.geneticIsolation)
                    row.set("isolation",isolationObservation(h->isolation,b.local,includeMap));
                if (x.history.spatialChemistry)
                    row.set("spatialChemistry",spatialObservation(h->phosphorus,includeMap));
                if (x.history.multicellularity)
                    row.set("multicellularity",multicellObservation(h->multicell));
            }
            if (complexity) {
                if (x.history.inheritance) {
                    auto traits=inheritanceObservation(h->traits);
                    traits.set("energyPermille",Value::number(h->selectionEnergy));
                    traits.set("selectionPressurePermille",Value::number(h->selectionPressure));
                    row.set("inheritance",std::move(traits));
                }
                if (x.history.development) row.set("development",developmentObservation(h->development));
                if (x.history.feedingPermille) row.set("foodWeb",webObservation(b.web,includeMap));
            }
            if (carbon) {
                if (x.history.biomass) {
                    auto m=biomassObservation(h->biomass);
                    m.set("photoPotentialPermille",Value::number(h->photoPotentialPermille));
                    m.set("aerobicCofactorPermille",Value::number(h->aerobicCofactorPermille));
                    m.set("oxidationRequestPermille",Value::number(h->oxidationRequestPermille));
                    row.set("biomass",std::move(m));
                }
                if (x.history.respirationEvolution) row.set("respiration",respirationObservation(h->breathing));
                if (x.history.volcanicCO2Mmol || x.history.volcanicH2Mmol)
                    row.set("volcanicFlux",volcanicObservation(h->volcanic));
            }
            if (origins) {
                const auto& y=x.history;
                if (coldOcean) row.set("coldOcean",coldObservation(*h,y.process.ocean));
                if (coupledOcean) row.set("coupling",coupledObservation(*h,b));
                if (y.process.ocean.marine) row.set("marine",marineObservation(*h,includeMap));
                if (y.process.processes) row.set("processes",processesObservation(h->processes,includeMap));
                if (y.prebiotic) row.set("prebiotic",prebioticObservation(*h));
                if (y.prebiotic || y.ventReservePermille || y.chemosynthesisPermille) {
                    auto vent=hydrothermalObservation(h->vents);
                    vent.set("fixedMmol",Value::number(r.chemoFixed));
                    vent.set("fixationCarry",Value::number(r.fixationCarry));
                    vent.set("firstFixation",Value::number(h->firstDarkFixation));
                    row.set("hydrothermal",std::move(vent));
                }
                if (y.nutrientCycles) row.set("nutrients",nutrientObservation(h->nutrients));
                if (y.membranes) row.set("membranes",membraneObservation(h->membrane));
                if (y.oceanOxygen) row.set("oceanOxygen",oxygenWaterObservation(h->dissolved));
            }
            if (earth && x.history.geography)
                row.set("continents",continentObservation(h->continents,includeMap));
            if (earth && x.history.shortEvents)
                row.set("clock",clockObservation(h->clock,*h));
            history.push(std::move(row));
        }
    }
    if (geological) {
        const auto& s=world.get<OxygenSinks>(id);
        result.set("elements",inventoryReport(e,false,&world.get<ElementCycle>(id)))
              .set("sinkResidualMilliJ",Value::number(sinkPotentialMilliJ(s)+s.dissipatedTotalMilliJ-s.initialPotentialMilliJ));
    }
    auto events=Value::object();
    events.set("firstLife",Value::number(c.firstLife)).set("firstOxygen",Value::number(c.firstOxygen))
          .set("multicellular",Value::number(c.multicellular)).set("mobile",Value::number(c.mobile))
          .set("learning",Value::number(c.learning)).set("planning",Value::number(c.planning))
          .set("cumulativeCulture",Value::number(c.cumulative));
    result.set("events",std::move(events)).set("history",std::move(history))
          .set("criterionNow",Value::boolean_(c.culture.streak>=3))
          .set("elementBalance",Value::boolean_(conserved(e.partition,r)))
          .set("energyResidualJ",Value::number(redoxPotentialJ(r)+r.dissipatedTotalJ+r.workTotalJ-
                                               r.lightTotalJ-r.initialPotentialJ-externalPotentialJ(r)));
    return plugins::json::dump(result);
}

std::string intelligenceReply(const std::string& args,bool table,bool geological,bool evolving) {
    return experimentReply(args,table,geological,evolving,ExperimentMode::Standard);
}

std::string earthHistoryReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Calibrated);
}

std::string earthOceanBalanceReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::OceanBalance);
}
std::string earthColdOceanReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::ColdOcean);
}
std::string earthCoupledReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::CoupledOcean);
}
std::string earthOceanReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Ocean);
}

std::string earthProcessesReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Processes);
}

std::string earthPrebioticReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Prebiotic);
}

std::string earthOriginsReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Origins);
}

std::string earthCarbonReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Carbon);
}

std::string earthComplexityReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Complexity);
}

std::string earthTransitionsReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Transitions);
}

std::string earthCirculationReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Circulation);
}

std::string earthSystemReply(const std::string& args) {
    return experimentReply(args,false,true,true,ExperimentMode::Coupled);
}
} // namespace aiverse::genesis
