#include "Genesis.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <charconv>
#include <cmath>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
using plugins::json::Value;

struct Request {
    Planet planet;
    Lineage lineage=Lineage::Tree;
    int generations=192;
};

Request read(const std::string& args) {
    Request r;
    Value obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Expected a JSON object up to 1024 bytes");
    for (const auto& [key,v] : obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Duplicate parameter");
        if (key=="lineage") {
            if (v.str()=="human") r.lineage=Lineage::Human;
            else if (v.str()=="deer") r.lineage=Lineage::Deer;
            else if (v.str()!="tree") throw std::invalid_argument("Expected tree, deer or human");
            continue;
        }
        int n=0;
        auto end=v.s.data()+v.s.size();
        auto parsed=std::from_chars(v.s.data(),end,n);
        if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end)
            throw std::invalid_argument("Expected integer parameter");
        if (key=="generations") r.generations=n;
        else if (key=="gravityMilliG") r.planet.gravityMilliG=n;
        else if (key=="temperatureC") r.planet.temperatureC=n;
        else if (key=="oxygenPermille") r.planet.oxygenPermille=n;
        else if (key=="lightPermille") r.planet.lightPermille=n;
        else if (key=="pressurePa") r.planet.pressurePa=n;
        else throw std::invalid_argument("Unknown parameter");
    }
    return r;
}

class GenesisPlugin final : public plugins::NativePlugin {
    void call(const std::string& method,const std::string& args,plugins::Reply reply) override {
        if (method=="init" || method=="lifecycle") return reply.ok();
        if (method!="simulate" && method!="generate") return reply.fail("Unknown GENESIS method");
        try {
            const auto r=read(args);
            const auto p=simulate(r.lineage,r.planet,r.generations);
            auto result=Value::object();
            auto milli=[](Real v){ return Value::number((v*1000+Real::fromRatio(1,2)).toInt()); };
            result.set("schema",Value::number(1)).set("lineage",Value::string(name(p.lineage)))
                  .set("generation",Value::number(p.generation))
                  .set("reachMilli",milli(p.reach.mean())).set("supportMilli",milli(p.support.mean()));
            if (method=="generate") {
                const auto weights=morphs(p);
                auto target=Value::object();
                target.set("GenesisShort",Value::number(weights.shortReach))
                      .set("GenesisTall",Value::number(weights.longReach))
                      .set("GenesisLight",Value::number(weights.lightSupport))
                      .set("GenesisHeavy",Value::number(weights.heavySupport));
                result.set("morphPermille",std::move(target));
                const auto shape=profile(p);
                auto scale=[](float v){return Value::number(std::lround(10000*v));};
                result.set("height10000",scale(shape.height)).set("width10000",scale(shape.width))
                      .set("taper10000",scale(shape.taper));
            }
            reply.ok(plugins::json::dump(result));
        } catch (const std::exception& e) {
            reply.fail(e.what());
        }
    }
};
AIVERSE_PLUGIN("genesis", GenesisPlugin);
} // namespace
} // namespace aiverse::genesis
