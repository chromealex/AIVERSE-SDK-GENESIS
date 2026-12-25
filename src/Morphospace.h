#pragma once
#include "engine/core/ECS.h"
#include "engine/platform/PluginJson.h"
#include "engine/data/Sha256.h"
#include <charconv>
#include <cmath>
#include <set>
#include <stdexcept>

namespace aiverse::genesis::morphospace {
using Json=plugins::json::Value;
// GPU-TWIN: exempt — bounded request admission, immutable ECS snapshot and I/O.
struct Snapshot {
    std::uint32_t seed;
    std::string vectorJson;
};
inline void require(bool ok) {
    if (!ok) throw std::invalid_argument("Invalid morphospace request");
}
inline void check(const Json& value,unsigned depth=0) {
    require(depth<=24);
    if (value.isObject()) {
        std::set<std::string> seen;
        for (const auto& [name,child]:value.obj) {
            require(!name.empty() && seen.insert(name).second);
            check(child,depth+1);
        }
    } else if (value.type==Json::Type::Array) {
        for (const auto& child:value.arr) check(child,depth+1);
    } else if (value.type==Json::Type::Number) {
        require(std::isfinite(value.num(NAN)));
    }
}
inline Snapshot parse(const std::string& args) {
    Json obj;
    require(args.size()<=262144 && plugins::json::parse(args,obj) && obj.isObject() &&
            obj.obj.size()==2 && obj["vector"].isObject() && !obj["vector"].obj.empty());
    check(obj);
    const auto& seed=obj["seed"];
    require(seed.type==Json::Type::Number);
    std::uint32_t n=0;
    auto end=seed.s.data()+seed.s.size();
    auto [pos,ec]=std::from_chars(seed.s.data(),end,n);
    require(ec==std::errc{} && pos==end);
    return {n,plugins::json::dump(obj["vector"])};
}
inline std::string reply(const std::string& args) {
    World world;
    const auto entity=world.create();
    world.add<Snapshot>(entity,parse(args));
    const auto& snapshot=world.get<Snapshot>(entity);
    const auto body="{\"seed\":"+std::to_string(snapshot.seed)+",\"vector\":"+snapshot.vectorJson+"}";
    auto digest=data::sha256(body.data(),body.size());
    std::string hex;
    for (auto byte:digest) {
        constexpr char digits[]="0123456789abcdef";
        hex+=digits[byte>>4];
        hex+=digits[byte&15];
    }
    return "{\"schema\":\"morphospace/1\",\"snapshot\":"+body+",\"sha256\":\""+hex+"\"}";
}
} // namespace aiverse::genesis::morphospace
