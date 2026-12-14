#pragma once
// JSON bridge for the `ecosystem` plugin method. Runs one ecosystem entity
// for the requested windows and returns a summary plus a sampled series.
#include "Ecosystem.h"
#include "engine/platform/PluginJson.h"
#include <charconv>

namespace aiverse::genesis::ecosystem::bridge {
using V=plugins::json::Value;
inline V val(I x) { return V::number(x); }
inline V bit(bool x) { return V::boolean_(x); }

struct Request {
    Config config;
    I every=64;        // sample the series every N windows (0: no series)
    bool individuals=false; // add the closing population
};

inline I integer(const V& v) {
    I n=0;
    const auto end=v.s.data()+v.s.size();
    const auto [last,error]=std::from_chars(v.s.data(),end,n);
    ensure(v.type==V::Type::Number && error==std::errc{} && last==end,"ecosystem: expected an integer");
    return n;
}
inline bool flag(const V& v) {
    ensure(v.type==V::Type::Bool,"ecosystem: expected true or false");
    return v.b;
}
inline const char* name(Light l) {
    switch (l) {
        case Light::flat: return "flat";
        case Light::pulse: return "pulse";
        case Light::season: return "season";
        case Light::combined: return "combined";
    }
    return "pulse";
}

inline Request parse(const std::string& args) {
    V obj;
    ensure(args.size()<=1024 && plugins::json::parse(args,obj) && obj.isObject(),
           "ecosystem: expected a JSON object up to 1024 bytes");
    Request r;
    auto& c=r.config;
    for (const auto& [key,v]:obj.obj) {
        ensure(obj.find(key)==&v,"ecosystem: duplicate parameter");
        if (key=="seed") { ensure(v.type==V::Type::String,"ecosystem: seed is a string"); c.seed=v.s; }
        else if (key=="capacity") c.capacity=integer(v);
        else if (key=="windows") c.windows=integer(v);
        else if (key=="solar_J") c.solar_J=integer(v);
        else if (key=="peak_J") c.peak_J=integer(v);
        else if (key=="renewable") c.renewable=flag(v);
        else if (key=="light") {
            ensure(v.type==V::Type::String,"ecosystem: light is a string");
            if (v.s=="flat") c.light=Light::flat;
            else if (v.s=="pulse") c.light=Light::pulse;
            else if (v.s=="season") c.light=Light::season;
            else if (v.s=="combined") c.light=Light::combined;
            else throw std::invalid_argument("ecosystem: light is flat, pulse, season or combined");
        }
        else if (key=="metabolism") c.enabled.metabolism=flag(v);
        else if (key=="mutation") c.enabled.mutation=flag(v);
        else if (key=="competition") c.enabled.competition=flag(v);
        else if (key=="reproduction") c.enabled.reproduction=flag(v);
        else if (key=="lifecycle") c.enabled.lifecycle=flag(v);
        else if (key=="every") r.every=integer(v);
        else if (key=="individuals") r.individuals=flag(v);
        else throw std::invalid_argument("ecosystem: unknown parameter "+key);
    }
    validate(c);
    ensure(c.windows<=65536,"ecosystem: at most 65536 windows per call");
    ensure(r.every>=0 && (r.every==0 || c.windows/r.every<=4096),"ecosystem: at most 4096 samples");
    return r;
}

inline V sample(const State& s) {
    I energy=0,bias=0,share=0,tag=0,sleeping=0;
    std::array<I,2> line{},patch{};
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& n=s.nodes[j];
        energy+=n.energy_J;
        bias+=n.bits.bias;
        share+=n.bits.share;
        tag+=n.bits.tag;
        sleeping+=n.sleep;
        ++line[n.founder];
        ++patch[s.life[j].patch];
    }
    return V::object().set("window",val(s.index)).set("alive",val(I(s.nodes.size())))
        .set("energy_J",val(energy)).set("births",val(s.births)).set("deaths",val(s.deaths))
        .set("sleeping",val(sleeping))
        .set("lineage",V::array().push(val(line[0])).push(val(line[1])))
        .set("patch",V::array().push(val(patch[0])).push(val(patch[1])))
        .set("bits",V::object().set("bias",val(bias)).set("share",val(share)).set("tag",val(tag)));
}

inline V run(const Request& r) {
    World w;
    const auto e=w.create();
    w.add<State>(e,opening(r.config));
    V series=V::array();
    I lastBirth=0,extinct=0;
    for (I i=0;i<r.config.windows;++i) {
        const auto t=commit(w,e);
        const auto& s=w.get<State>(e);
        if (!t.births.empty()) lastBirth=s.index;
        if (s.nodes.empty() && !extinct) extinct=s.index;
        if (r.every && s.index%r.every==0) series.push(sample(s));
    }
    const auto& s=w.get<State>(e);
    const auto& c=s.config;
    V config=V::object().set("seed",V::string(c.seed)).set("capacity",val(c.capacity))
        .set("windows",val(c.windows)).set("solar_J",val(c.solar_J)).set("peak_J",val(c.peak_J))
        .set("renewable",bit(c.renewable)).set("light",V::string(name(c.light)))
        .set("metabolism",bit(c.enabled.metabolism)).set("mutation",bit(c.enabled.mutation))
        .set("competition",bit(c.enabled.competition)).set("reproduction",bit(c.enabled.reproduction))
        .set("lifecycle",bit(c.enabled.lifecycle));
    V out=V::object().set("schema",V::string("genesis.ecosystem/1")).set("config",std::move(config))
        .set("windows",val(s.index)).set("alive",val(I(s.nodes.size())))
        .set("births",val(s.births)).set("deaths",val(s.deaths)).set("maxDepth",val(s.maxDepth))
        .set("coexist",val(s.coexist)).set("lastBirth",val(lastBirth)).set("extinct",val(extinct))
        .set("solarRemaining_J",val(s.solar_J)).set("supplied_J",val(s.supplied_J))
        .set("heat_J",val(s.heat_J)).set("spill_J",val(s.spill_J))
        .set("energyResidual_J",val(total(s)-s.supplied_J-100))
        .set("final",sample(s)).set("series",std::move(series));
    if (r.individuals) {
        V a=V::array();
        for (std::size_t j=0;j<s.nodes.size();++j) {
            const auto& n=s.nodes[j];
            const auto& l=s.life[j];
            a.push(V::object().set("id",val(n.id)).set("parent",val(n.parent))
                .set("founder",val(n.founder)).set("depth",val(n.depth)).set("born",val(n.born))
                .set("energy_J",val(n.energy_J)).set("sleep",bit(n.sleep))
                .set("age",val(l.age)).set("damage",val(l.damage)).set("patch",val(l.patch))
                .set("bits",V::object().set("bias",val(n.bits.bias)).set("share",val(n.bits.share))
                    .set("tag",val(n.bits.tag))));
        }
        out.set("individuals",std::move(a));
    }
    return out;
}

inline std::string reply(const std::string& args) { return plugins::json::dump(run(parse(args))); }
} // namespace aiverse::genesis::ecosystem::bridge
