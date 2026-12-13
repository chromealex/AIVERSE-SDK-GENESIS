#include "Intelligence.h"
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

template<class T>
Value array(const T& values) {
    auto output=Value::array();
    for (auto v:values) output.push(Value::number(v));
    return output;
}

Value inventoryReport(const EarthExperiment& e,bool all) {
    auto result=Value::array();
    for (const auto& k:periodicTable) {
        const int i=k.number-1;
        const auto& x=e.input.elements;
        if (!all && !modeled(i) && !x.mmol[i]) continue;
        auto r=Value::object();
        r.set("Z",Value::number(k.number)).set("symbol",Value::string(std::string(k.symbol)))
         .set("modeled",Value::boolean_(modeled(i))).set("totalMmol",Value::number(x.mmol[i]))
         .set("accessPermille",Value::number(x.access[i]))
         .set("availableMmol",Value::number(e.partition.available[i]))
         .set("mineralMmol",Value::number(e.partition.mineral[i]))
         .set("unallocatedMmol",Value::number(e.partition.residual[i]));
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

std::string intelligenceReply(const std::string& args,bool table) {
    EarthInputs x;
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
    Value object;
    if (args.size()>8192 || !plugins::json::parse(args,object) || !object.isObject())
        throw std::invalid_argument("Expected a JSON object up to 8192 bytes");
    for (const auto& [key,v]:object.obj) {
        if (object.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="elements" || key=="accessPermille") {
            if (!v.isObject()) throw std::invalid_argument("Expected element symbol map");
            for (const auto& [symbol,value]:v.obj) {
                if (v.find(symbol)!=&value) throw std::invalid_argument("Duplicate symbol");
                const int i=elementIndex(symbol);
                (key=="elements" ? x.elements.mmol : x.elements.access)[i]=integer(value);
            }
        } else if (auto f=fields.find(key);f!=fields.end()) *f->second=integer(v);
        else throw std::invalid_argument("Unknown Earth parameter");
    }
    if (requested<0 || requested>maxGenerations || interval<1 || interval>maxGenerations ||
        alternatives<0 || alternatives>1) throw std::invalid_argument("Invalid sampling or mode");
    x.alternatives=alternatives;
    World world;
    const auto id=foundEarth(world,x);
    const auto& e=world.get<EarthExperiment>(id);
    const auto& r=world.get<Redox>(id);
    const auto& b=world.get<Biochemistry>(id);
    const auto& c=world.get<Cognition>(id);
    auto result=Value::object(),settings=Value::object();
    for (auto& [key,p]:fields) settings.set(key,Value::number(*p));
    result.set("schema",Value::number(9)).set("settings",std::move(settings))
          .set("experiment",Value::string(table ? "elements" : "intelligence"))
          .set("elements",inventoryReport(e,table)).set("solventMmol",array(e.partition.solventMmol));
    if (table) {
        result.set("temperatureMilliK",Value::number(e.temperatureMilliK));
        return plugins::json::dump(result);
    }
    auto history=Value::array();
    for (int t=0;t<=requested;++t) {
        if (t) advanceEarth(world,id);
        bool event=false;
        for (auto time:{c.firstLife,c.firstOxygen,c.multicellular,c.mobile,c.learning,c.planning,c.cumulative})
            event|=time==t;
        for (const auto& line:b.lines) event|=line.bornAt==t || line.extinctAt==t;
        if (event || c.culture.improvement || t%interval==0 || t==requested)
            history.push(observation(e,r,b,c));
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
                                               r.lightTotalJ-r.initialPotentialJ));
    return plugins::json::dump(result);
}
} // namespace aiverse::genesis
