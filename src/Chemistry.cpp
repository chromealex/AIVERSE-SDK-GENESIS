#include "Equilibrium.h"
#include "Elements.h"
#include "Ionization.h"
#include "engine/platform/PluginJson.h"
#include <charconv>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
using plugins::json::Value;
template<typename T>
T number(const Value& v) {
    T n{};
    auto end=v.s.data()+v.s.size();
    auto result=std::from_chars(v.s.data(),end,n);
    if (v.type!=Value::Type::Number || result.ec!=std::errc{} || result.ptr!=end)
        throw std::invalid_argument("Invalid integer");
    return n;
}
Value decimal(double value) {
    char buf[64];
    auto result=std::to_chars(buf,buf+sizeof(buf),value);
    if (result.ec!=std::errc{}) throw std::logic_error("Invalid equilibrium constant");
    return Value::number(std::string(buf,result.ptr));
}
} // namespace

std::string chemistryReply(const std::string& args) {
    Value input;
    if (args.size()>8192 || !plugins::json::parse(args,input) || !input.isObject())
        throw std::invalid_argument("Expected a JSON object up to 8192 bytes");
    int atoms=0,recombine=0,estimates=0,t=298150,p=101325;
    std::int64_t budget=0;
    std::vector<Activity> activity;
    std::string symbol,equation;
    for (const auto& [key,v]:input.obj) {
        if (input.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="symbol") symbol=v.str();
        else if (key=="equation") equation=v.str();
        else if (key=="temperatureMilliK") t=number<int>(v);
        else if (key=="pressurePa") p=number<int>(v);
        else if (key=="atoms") atoms=number<int>(v);
        else if (key=="energyMilliEv") budget=number<std::int64_t>(v);
        else if (key=="recombine") recombine=number<int>(v);
        else if (key=="allowEstimates") estimates=number<int>(v);
        else if (key=="logActivitiesMilli" && v.isObject()) {
            for (const auto& [name,a]:v.obj) {
                if (v.find(name)!=&a) throw std::invalid_argument("Duplicate activity");
                activity.push_back({name,number<int>(a)});
            }
        } else throw std::invalid_argument("Unknown chemistry parameter");
    }
    const int z=elementIndex(symbol)+1;
    if (estimates<0 || estimates>1 || t<=0 || p<=0 ||
        (input.find("logActivitiesMilli") && equation.empty()))
        throw std::invalid_argument("Invalid condition or missing equation");
    auto result=Value::object(),data=Value::array();
    const auto ids=equilibriumIndices(symbol);
    for (auto i:ids) {
        const auto& eq=equilibria[i];
        if (!equation.empty() && equation!=eq.equation) continue;
        auto row=Value::object();
        row.set("source",Value::string(std::string(equilibriumSource(i))))
           .set("equation",Value::string(std::string(eq.equation))).set("logK",decimal(eq.logK));
        if (input.find("logActivitiesMilli")) {
            auto offset=equilibriumOffsetMilli(i,activity,t,p);
            if (!offset) throw std::invalid_argument("Expected exact activities at reference T and P");
            row.set("offsetMilli",Value::number(*offset));
        }
        data.push(std::move(row));
    }
    if (!equation.empty() && data.arr.empty()) throw std::invalid_argument("Unknown aqueous reaction for this element");
    const auto balance=ionize(z,atoms,budget,recombine,estimates);
    const auto threshold=firstIonizationMilliEv(z);
    auto gas=Value::object();
    gas.set("quality",Value::string(std::string(ionizationQuality(z))))
       .set("thresholdMilliEv",threshold<0 ? Value{} : Value::number(threshold))
       .set("neutral",Value::number(balance.neutral)).set("ions",Value::number(balance.ions))
       .set("electrons",Value::number(balance.electrons))
       .set("absorbedMilliEv",Value::number(balance.absorbedMilliEv))
       .set("releasedMilliEv",Value::number(balance.releasedMilliEv));
    result.set("symbol",Value::string(symbol)).set("Z",Value::number(z))
          .set("aqueousCount",Value::number(ids.size())).set("aqueous",std::move(data))
          .set("referenceMilliK",Value::number(298150)).set("referencePa",Value::number(101325))
          .set("isolatedAtoms",std::move(gas));
    return plugins::json::dump(result);
}
} // namespace aiverse::genesis
