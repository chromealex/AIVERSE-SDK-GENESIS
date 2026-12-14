#pragma once
// Public API contract of the `genesis` plugin: SDK version, the reply schema of every method,
// its stability and the oldest schema a caller may still pin. See docs/api.md.
//
// Rule for contributors: when a method's reply changes in a way an existing reader can notice
// (a field removed, renamed, retyped or given a new meaning, or a new required request key),
// bump its schema in the method AND here, and add a line to CHANGELOG.md and docs/api.md.
// Purely additive changes (a new optional field) may keep the schema; if you bump it anyway,
// leave `oldest` where it was so pinned callers keep working. tests/Api.cpp enforces that
// this table, the replies and docs/api.md agree.
#include "engine/platform/PluginJson.h"
#include <array>
#include <stdexcept>
#include <string>
#include <string_view>

namespace aiverse::genesis::api {

inline constexpr int sdkMajor=0, sdkMinor=1, sdkPatch=0;
inline constexpr const char* sdkVersion="0.1.0";
inline constexpr const char* license="Apache-2.0";
// Engine revision the SDK is built and tested against (AGENTS.md).
inline constexpr const char* engineRevision="c5e0fffd57dd87bfadba64f05ce50342fc02ab11";

enum class Stability { Stable, Experimental, Legacy };

inline const char* name(Stability s) {
    return s==Stability::Stable ? "stable" : s==Stability::Experimental ? "experimental" : "legacy";
}

struct Method {
    const char* name;
    int schema;          // current reply schema
    int oldest;          // oldest schema a caller may pin and still read this reply
    const char* tag;     // string form of the schema when the reply carries one ("morphospace/1"), else null
    Stability stability;
};

// Keep in the order of docs/api.md.
inline constexpr std::array<Method,23> methods{{
    {"api",1,1,nullptr,Stability::Stable},
    {"world",30,29,nullptr,Stability::Stable},
    {"bodyplan",2,1,nullptr,Stability::Stable},
    {"plantplan",1,1,nullptr,Stability::Stable},
    {"biomes",1,1,nullptr,Stability::Stable},
    {"history",1,1,nullptr,Stability::Experimental},
    {"voice",1,1,nullptr,Stability::Experimental},
    {"symbiosis",1,1,nullptr,Stability::Experimental},
    {"depths",1,1,nullptr,Stability::Experimental},
    {"microfauna",1,1,nullptr,Stability::Experimental},
    {"sapience",1,1,nullptr,Stability::Experimental},
    {"coat",1,1,nullptr,Stability::Experimental},
    {"ecosystem",2,2,"genesis.ecosystem/2",Stability::Stable},
    {"gait",1,1,nullptr,Stability::Stable},
    {"morphospace",1,1,"morphospace/1",Stability::Experimental},
    {"simulate",1,1,nullptr,Stability::Legacy},
    {"generate",1,1,nullptr,Stability::Legacy},
    {"anatomy",2,2,nullptr,Stability::Legacy},
    {"grow",3,3,nullptr,Stability::Legacy},
    {"biosphere",4,4,nullptr,Stability::Legacy},
    {"fauna",5,5,nullptr,Stability::Legacy},
    {"origins",6,6,nullptr,Stability::Legacy},
    {"physiology",7,7,nullptr,Stability::Legacy},
}};

inline const Method* find(std::string_view method) {
    for (const auto& m : methods) if (method==m.name) return &m;
    return nullptr;
}

// Reply of the `api` method: what this build of the plugin offers.
inline std::string reply() {
    using plugins::json::Value;
    auto list=Value::array();
    for (const auto& m : methods) {
        auto row=Value::object();
        row.set("name",Value::string(m.name)).set("schema",Value::number(m.schema))
           .set("oldest",Value::number(m.oldest)).set("stability",Value::string(name(m.stability)));
        if (m.tag) row.set("tag",Value::string(m.tag));
        list.push(std::move(row));
    }
    auto out=Value::object();
    out.set("schema",Value::number(1)).set("method",Value::string("api"))
       .set("sdk",Value::string(sdkVersion)).set("license",Value::string(license))
       .set("engine",Value::string(engineRevision)).set("methods",std::move(list));
    return plugins::json::dump(out);
}

// Optional schema pin: a caller adds "schema": N (or the method's string tag) to its request to
// say which reply layout it was written against. A pin outside [oldest, schema] fails the call
// with a message naming both versions, instead of returning a reply the caller would misread.
// The key is removed before the method sees the request; requests without it pass unchanged.
inline std::string admit(const Method& m,const std::string& args) {
    if (args.find("\"schema\"")==std::string::npos) return args;
    plugins::json::Value obj;
    if (!plugins::json::parse(args,obj) || !obj.isObject()) return args;  // the method reports it
    const auto* pin=obj.find("schema");
    if (!pin) return args;
    int wanted=-1;
    if (pin->type==plugins::json::Value::Type::Number) wanted=int(pin->i64(-1));
    else if (pin->type==plugins::json::Value::Type::String && m.tag && pin->s==m.tag) wanted=m.schema;
    if (wanted<m.oldest || wanted>m.schema) {
        const std::string current=m.tag ? m.tag : std::to_string(m.schema);
        throw std::invalid_argument("genesis "+std::string(m.name)+": caller pinned schema "+
            (pin->type==plugins::json::Value::Type::String ? pin->s : pin->str())+", this SDK "+sdkVersion+
            " replies with schema "+current+" (compatible from "+std::to_string(m.oldest)+"); see docs/api.md");
    }
    plugins::json::Value rest=plugins::json::Value::object();
    for (const auto& member : obj.obj) if (member.first!="schema") rest.set(member.first,member.second);
    return plugins::json::dump(rest);
}

} // namespace aiverse::genesis::api
