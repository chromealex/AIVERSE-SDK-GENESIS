#pragma once
#include "Core20Integration.h"
#include "engine/platform/PluginJson.h"
#include <charconv>
#include <ostream>

namespace aiverse::genesis::core20::bridge {
using V=plugins::json::Value;
inline V val(const std::string& x) { return V::string(x); }
inline V val(I x) { return V::number(x); }
inline V bit(bool x) { return V::boolean_(x); }
inline V bits(const Bits& b) {
    return V::object().set("bias",val(b.bias)).set("share",val(b.share)).set("tag",val(b.tag));
}
template<class T> V relation(const T& n) {
    return V::object().set("id",val(n.id)).set("parent",val(n.parent)).set("founder",val(n.founder))
        .set("depth",val(n.depth)).set("born",val(n.born)).set("bits",bits(n.bits));
}
inline V config(const Config& c) {
    return V::object().set("pairId",val(c.pairId)).set("variant",val(c.variant))
        .set("capacity",val(c.capacity)).set("windows",val(c.windows))
        .set("step_s",val(c.step_s)).set("solar_J",val(c.solar_J)).set("chemical_J",val(c.chemical_J));
}
inline V common(const State& s,const std::string& type) {
    return V::object().set("schema",val("core20/1")).set("type",val(type))
        .set("runId",val(runId(s.config))).set("config",config(s.config))
        .set("solar_J",val(s.solar_J)).set("chemical_J",val(s.chemical_J))
        .set("heat_J",val(s.heat_J)).set("spill_J",val(s.spill_J))
        .set("maxDepth",val(s.maxDepth)).set("liveDepth",val(liveDepth(s)))
        .set("coexist",val(s.coexist)).set("extinct",bit(s.nodes.empty()));
}
inline V row(const State& s,const Step& t) {
    V a=common(s,"step");
    a.set("index",val(s.index-1)).set("begin_s",val(900*(s.index-1))).set("end_s",val(900*s.index))
     .set("offer",V::object().set("light_J",val(t.offer.light_J)).set("chemical_J",val(t.offer.chemical_J)))
     .set("solarDebit_J",val(t.payment.solarDebit_J)).set("chemicalDebit_J",val(t.payment.chemicalDebit_J))
     .set("windowHeat_J",val(t.payment.heat_J));
    V nodes=V::array(),lots=V::array(),births=V::array(),deaths=V::array(),fees=V::array();
    V claims=V::array(),choices=V::array(),rejected=V::array();
    for (const auto& n:s.nodes)
        nodes.push(relation(n).set("sleep",bit(n.sleep)).set("energy_J",val(n.energy_J)));
    for (const auto& l:s.lots)
        lots.push(V::object().set("id",val(l.id)).set("owner",val(l.owner))
                  .set("pool",val(l.pool)).set("cause",val(l.cause)));
    for (const auto& n:t.births) births.push(relation(n));
    for (const auto& f:t.fees) {
        fees.push(V::object().set("actor",val(f.actor)).set("paid_J",val(f.paid_J)).set("dead",bit(f.dead)));
        if (f.dead) deaths.push(val(f.actor));
    }
    for (const auto& c:t.choices)
        choices.push(V::object().set("actor",val(c.actor)).set("sleep",bit(c.sleep))
                     .set("kind",val(c.kind)).set("to",val(c.to)).set("lot",val(c.lot)));
    for (const auto& c:t.batch.claims)
        claims.push(V::object().set("actor",val(c.actor)).set("kind",val(c.kind))
                    .set("to",val(c.to)).set("lot",val(c.lot)).set("debit_J",val(c.debit_J))
                    .set("credit_J",val(c.credit_J)).set("heat_J",val(c.heat_J))
                    .set("cause",val(c.cause)).set("operationId",val(c.operationId)));
    for (const auto& q:t.batch.rejected)
        rejected.push(V::object().set("actor",val(q.actor)).set("reason",val(q.reason)));
    return a.set("choices",std::move(choices)).set("fees",std::move(fees))
        .set("claims",std::move(claims)).set("rejected",std::move(rejected))
        .set("births",std::move(births)).set("deaths",std::move(deaths))
        .set("nodes",std::move(nodes)).set("lots",std::move(lots));
}

inline Config parse(const std::string& args,bool& trace) {
    V obj;
    if (args.size()>1024 || !plugins::json::parse(args,obj) || !obj.isObject())
        throw std::invalid_argument("Core20 expects JSON object up to 1024 bytes");
    Config c;
    trace=false;
    for (const auto& [key,v]:obj.obj) {
        if (obj.find(key)!=&v) throw std::invalid_argument("Core20 duplicate");
        if ((key=="pairId" || key=="variant") && v.type==V::Type::String) {
            (key=="pairId"?c.pairId:c.variant)=v.s;
            continue;
        }
        I n=0;
        const auto end=v.s.data()+v.s.size();
        const auto [last,error]=std::from_chars(v.s.data(),end,n);
        if (v.type!=V::Type::Number || error!=std::errc{} || last!=end)
            throw std::invalid_argument("Core20 expected integer");
        if (key=="capacity") c.capacity=n;
        else if (key=="windows") c.windows=n;
        else if (key=="step_s") c.step_s=n;
        else if (key=="solar_J") c.solar_J=n;
        else if (key=="chemical_J") c.chemical_J=n;
        else if (key=="trace" && (n==0 || n==1)) trace=n!=0;
        else throw std::invalid_argument("Core20 unknown field or trace flag");
    }
    validateInput(c);
    if (trace && (c.windows>256 || c.windows*c.capacity>4096))
        throw std::invalid_argument("Core20 response too large");
    return c;
}

// A native host may stream only the matching synchronous invocation.
// No path is accepted from a plugin message. No simulation state in the sink.
class Stream {
    inline static thread_local Stream* current=nullptr;
    std::ostream& out;
    std::string input;
public:
    Stream(std::ostream& output,const std::string& args):out(output),input(args) {
        if (current) throw std::invalid_argument("Core20 nested output");
        current=this;
    }
    Stream(const Stream&)=delete;
    Stream& operator=(const Stream&)=delete;
    ~Stream() { current=nullptr; }
    static std::ostream* get(const std::string& args) {
        return current && current->input==args ? &current->out : nullptr;
    }
};

inline std::string reply(const std::string& args) {
    bool trace=false;
    auto c=parse(args,trace);
    World world;
    auto entity=world.create();
    world.add<State>(entity,opening(c));
    auto* out=Stream::get(args);
    V rows=V::array();
    for (I i=0;i<c.windows;++i) {
        auto line=commit(world,entity,i,[&](const State& s,const Step& t) {
            if (!trace && !out) return std::string{};
            auto r=row(s,t);
            auto text=out?plugins::json::dump(r):std::string{};
            if (trace) rows.push(std::move(r));
            return text;
        });
        if (out && !(*out<<line<<'\n')) throw std::runtime_error("Core20 journal output");
    }
    const auto& s=world.get<State>(entity);
    V result=common(s,"summary");
    result.set("windows",val(s.index)).set("alive",val(I(s.nodes.size())))
          .set("births",val(s.births)).set("deaths",val(s.deaths));
    if (trace) result.set("rows",std::move(rows));
    return plugins::json::dump(result);
}
} // namespace aiverse::genesis::core20::bridge
