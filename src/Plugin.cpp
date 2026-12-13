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
        if (key=="diet") {
            if (v.str()=="producer") r.planet.diet=Diet::Producer;
            else if (v.str()=="grazer") r.planet.diet=Diet::Grazer;
            else if (v.str()=="predator") r.planet.diet=Diet::Predator;
            else if (v.str()=="omnivore") r.planet.diet=Diet::Omnivore;
            else throw std::invalid_argument("Unknown diet");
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
        else {
            r.planet.useEcology=true;
            if (key=="orbitMilliAU") r.planet.orbitMilliAU=n;
            else if (key=="eccentricityPermille") r.planet.eccentricityPermille=n;
            else if (key=="dayHours") r.planet.dayHours=n;
            else if (key=="tiltTenths") r.planet.tiltTenths=n;
            else if (key=="membranePermille") r.planet.membranePermille=n;
            else if (key=="digestionPermille") r.planet.digestionPermille=n;
            else if (key=="transferPermille") r.planet.transferPermille=n;
            else {
                r.planet.useAtmosphere=true;
                if (key=="carbonDioxidePpm") r.planet.carbonDioxidePpm=n;
                else if (key=="waterVaporPpm") r.planet.waterVaporPpm=n;
                else if (key=="argonPpm") r.planet.argonPpm=n;
                else if (key=="nitrogenPpm" && n>=0) r.planet.nitrogenPpm=n;
                else throw std::invalid_argument("Unknown or invalid gas parameter");
            }
        }
    }
    return r;
}

class GenesisPlugin final : public plugins::NativePlugin {
    void call(const std::string& method,const std::string& args,plugins::Reply reply) override {
        if (method=="init" || method=="lifecycle") return reply.ok();
        if (method!="simulate" && method!="generate" && method!="anatomy" && method!="grow") return reply.fail("Unknown GENESIS method");
        try {
            auto r=read(args);
            if (method=="grow") r.planet.useEcology=true;
            const auto p=simulate(r.lineage,r.planet,r.generations);
            auto result=Value::object();
            auto milli=[](Real v){ return Value::number((v*1000+Real::fromRatio(1,2)).toInt()); };
            result.set("schema",Value::number(1)).set("lineage",Value::string(name(p.lineage)))
                  .set("generation",Value::number(p.generation))
                  .set("reachMilli",milli(p.reach.mean())).set("supportMilli",milli(p.support.mean()));
            if (method=="generate" || method=="anatomy") {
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
                if (method=="anatomy") {
                    auto stations=Value::array();
                    for (const auto& zone : anatomy(p)) {
                        auto station=Value::object();
                        station.set("name",Value::string(zone.name))
                               .set("level",scale(zone.level)).set("stretch",scale(zone.stretch))
                               .set("width",scale(zone.width)).set("depth",scale(zone.depth));
                        stations.push(std::move(station));
                    }
                    result.set("schema",Value::number(2)).set("stations",std::move(stations))
                          .set("allocationMilli",milli(p.allocation.mean()));
                }
            }
            if (method=="grow") {
                const auto tree=growth(p,r.planet);
                auto model=Value::object();
                model.set("leaderMm",Value::number(tree.leaderMm))
                     .set("radiusMm",Value::number(tree.radiusMm))
                     .set("branchCount",Value::number(tree.branchCount))
                     .set("lateralMm",Value::number(tree.lateralMm))
                     .set("shootsPerTwig",Value::number(tree.shootsPerTwig))
                     .set("leafMm",Value::number(tree.leafMm));
                if (r.planet.atmospheric())
                    model.set("spreadingPermille",Value::number(tree.spreadingPermille));
                result.set("schema",Value::number(3)).set("growth",std::move(model))
                      .set("allocationMilli",milli(p.allocation.mean()));
            }
            if (r.planet.atmospheric()) {
                auto air=atmosphere(r.planet);
                auto gas=Value::object();
                gas.set("oxygenPpm",Value::number(air.oxygenPpm))
                   .set("nitrogenPpm",Value::number(air.nitrogenPpm))
                   .set("carbonDioxidePpm",Value::number(r.planet.carbonDioxidePpm))
                   .set("argonPpm",Value::number(r.planet.argonPpm))
                   .set("waterVaporPpm",Value::number(r.planet.waterVaporPpm))
                   .set("oxygenMilliPa",Value::number(air.oxygenMilliPa))
                   .set("carbonDioxideMilliPa",Value::number(air.carbonMilliPa))
                   .set("waterVaporMilliPa",Value::number(air.vaporMilliPa))
                   .set("productivityMilli",milli(air.productivity));
                if (p.lineage==Lineage::Tree) {
                    const auto share=milli(p.spreadingShare);
                    gas.set("spreadingPermille",share)
                       .set("compactPermille",Value::number(1000-share.i64()));
                }
                result.set("atmosphere",std::move(gas));
            }
            if (r.planet.ecology()) {
                auto b=budget(p,r.planet);
                auto flow=Value::object();
                flow.set("diet",Value::string(b.diet==Diet::Producer ? "producer" :
                         b.diet==Diet::Grazer ? "grazer" : b.diet==Diet::Predator ? "predator" : "omnivore"))
                    .set("perihelionMilliAU",milli(b.nearAU)).set("aphelionMilliAU",milli(b.farAU))
                    .set("meanFluxMilli",milli(b.flux)).set("plantMilli",milli(b.plants))
                    .set("herbivoreMilli",milli(b.herbivores)).set("foodMilli",milli(b.food))
                    .set("absorptionMilli",milli(b.absorption)).set("exchangeMilli",milli(b.exchange))
                    .set("energyMilli",milli(b.energy)).set("membraneMilli",milli(p.membrane.mean()))
                    .set("digestionMilli",milli(p.digestion.mean()));
                result.set("ecology",std::move(flow));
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
