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
#include "Build.h"
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>

namespace aiverse::genesis::api {

inline constexpr int sdkMajor=0, sdkMinor=1, sdkPatch=0;
inline constexpr const char* license="Apache-2.0";
// Engine revision the SDK is built and tested against (AGENTS.md).
inline constexpr const char* engineRevision="457c17a8dde1e58f26870d20b3f4fac95cddc85a";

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
inline constexpr std::array<Method,27> methods{{
    {"api",1,1,nullptr,Stability::Stable},
    {"world",30,29,nullptr,Stability::Stable},
    {"bodyplan",2,1,nullptr,Stability::Stable},
    {"plantplan",1,1,nullptr,Stability::Stable},
    {"biomes",1,1,nullptr,Stability::Stable},
    {"exoplanet",1,1,nullptr,Stability::Experimental},
    {"history",1,1,nullptr,Stability::Experimental},
    {"atlas",1,1,nullptr,Stability::Experimental},
    {"voice",1,1,nullptr,Stability::Experimental},
    {"symbiosis",1,1,nullptr,Stability::Experimental},
    {"depths",1,1,nullptr,Stability::Experimental},
    {"microfauna",1,1,nullptr,Stability::Experimental},
    {"sapience",1,1,nullptr,Stability::Experimental},
    {"coat",1,1,nullptr,Stability::Experimental},
    {"wildlife",1,1,nullptr,Stability::Experimental},
    {"wildflora",1,1,nullptr,Stability::Experimental},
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

// Schema migrations (docs/api.md#migrations). A breaking change raises `oldest`; a Step that turns a
// reply of schema `from` into the layout of schema `from - 1` lets callers pinned below `oldest`
// keep working. Steps chain: from the current schema down to the pin, each one applied in turn
// (additive schemas between `oldest` and `schema` need no step and pass through unchanged).
struct Step {
    const char* method;
    int from;
    void (*down)(plugins::json::Value& reply);
};

// Register a step here in the same pull request that raises `oldest`. Keep each step for at least
// one minor release after the change (CHANGELOG.md says until when).
inline constexpr std::array<Step,0> steps{};

// Oldest schema a caller may pin: `oldest`, or lower when steps reach below it without a gap.
template <class Steps=decltype(steps)>
inline int floor(const Method& m,const Steps& table=steps) {
    int f=m.oldest;
    for (bool found=true;found;) {
        found=false;
        for (const auto& s : table)
            if (std::string_view(s.method)==m.name && s.from==f && f>1) { --f; found=true; }
    }
    return f;
}

// Brings a reply down to the pinned schema; replies for pins in [oldest, schema] pass unchanged.
template <class Steps=decltype(steps)>
inline std::string migrate(const Method& m,int target,std::string reply,const Steps& table=steps) {
    if (target<=0 || target>=m.oldest) return reply;
    plugins::json::Value v;
    if (!plugins::json::parse(reply,v) || !v.isObject()) return reply;
    for (int at=m.oldest;at>target;--at) {
        bool applied=false;
        for (const auto& s : table)
            if (std::string_view(s.method)==m.name && s.from==at) { s.down(v); applied=true; break; }
        if (!applied) return reply;   // admit() never lets such a pin through
    }
    if (m.tag) v.set("schema",plugins::json::Value::string(std::string(m.tag).substr(0,std::string(m.tag).rfind('/')+1)+std::to_string(target)));
    else v.set("schema",plugins::json::Value::number(target));
    return plugins::json::dump(v);
}

// Reply of the `api` method: what this build of the plugin offers.
inline std::string reply() {
    using plugins::json::Value;
    auto list=Value::array();
    for (const auto& m : methods) {
        auto row=Value::object();
        row.set("name",Value::string(m.name)).set("schema",Value::number(m.schema))
           .set("oldest",Value::number(m.oldest)).set("floor",Value::number(floor(m)))
           .set("stability",Value::string(name(m.stability)));
        if (m.tag) row.set("tag",Value::string(m.tag));
        list.push(std::move(row));
    }
    auto out=Value::object();
    out.set("schema",Value::number(1)).set("method",Value::string("api"))
       .set("sdk",Value::string(sdkVersion)).set("build",Value::string(save::build())).set("license",Value::string(license))
       .set("engine",Value::string(engineRevision)).set("methods",std::move(list));
    return plugins::json::dump(out);
}

// Optional schema pin: a caller adds "schema": N (or the method's string tag) to its request to
// say which reply layout it was written against. A pin in [floor, schema] is served (below `oldest`
// through migrate()); any other pin fails the call with a message naming both versions, instead of
// returning a reply the caller would misread. The key is removed before the method sees the request;
// requests without it pass unchanged.
struct Admitted {
    std::string args;
    int target=0;        // pinned schema, 0 without a pin
};

template <class Steps=decltype(steps)>
inline Admitted admit(const Method& m,const std::string& args,const Steps& table=steps) {
    if (args.find("\"schema\"")==std::string::npos) return {args,0};
    plugins::json::Value obj;
    if (!plugins::json::parse(args,obj) || !obj.isObject()) return {args,0};  // the method reports it
    const auto* pin=obj.find("schema");
    if (!pin) return {args,0};
    int wanted=-1;
    if (pin->type==plugins::json::Value::Type::Number) wanted=int(pin->i64(-1));
    else if (pin->type==plugins::json::Value::Type::String && m.tag) {
        const std::string tag=m.tag, family=tag.substr(0,tag.rfind('/')+1);
        if (pin->s.rfind(family,0)==0) wanted=std::atoi(pin->s.c_str()+family.size());
    }
    const int lowest=floor(m,table);
    if (wanted<lowest || wanted>m.schema) {
        const std::string current=m.tag ? m.tag : std::to_string(m.schema);
        throw std::invalid_argument("genesis "+std::string(m.name)+": caller pinned schema "+
            (pin->type==plugins::json::Value::Type::String ? pin->s : pin->str())+", this SDK "+sdkVersion+
            " replies with schema "+current+" (compatible from "+std::to_string(lowest)+"); see docs/api.md");
    }
    plugins::json::Value rest=plugins::json::Value::object();
    for (const auto& member : obj.obj) if (member.first!="schema") rest.set(member.first,member.second);
    return {plugins::json::dump(rest),wanted};
}

} // namespace aiverse::genesis::api
