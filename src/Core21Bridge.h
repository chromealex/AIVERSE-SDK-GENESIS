#pragma once
#include "Core21Integration.h"
#include "Core20Bridge.h"

namespace aiverse::genesis::core21::bridge {
using core20::bridge::V;
using core20::bridge::val;
using core20::bridge::bit;
using core20::bridge::bits;
using core20::bridge::relation;
using Stream=core20::bridge::Stream;
inline std::string runId(const Config& c) {
    return "C21-"+c.pairId+"-"+c.variant+"-"+std::to_string(c.capacity)+"-"+
        std::to_string(c.windows)+"-"+std::to_string(c.step_s)+"-"+
        std::to_string(c.solar_J)+"-"+std::to_string(c.chemical_J);
}
inline V common(const State& s,const std::string& type) {
    return V::object().set("schema",val("core21/1")).set("type",val(type))
        .set("runId",val(runId(s.config))).set("pairId",val(s.config.pairId))
        .set("variant",val(s.config.variant)).set("step_s",val(s.config.step_s))
        .set("solarRemaining_J",val(s.solar_J)).set("chemicalRemaining_J",val(s.chemical_J))
        .set("maxDepth",val(s.maxDepth)).set("liveDepth",val(liveDepth(s)))
        .set("coexist",val(s.coexist)).set("extinct",bit(s.nodes.empty()));
}
inline V nodes(const State& s) {
    V a=V::array();
    for (const auto& n:s.nodes)
        a.push(relation(n).set("sleep",bit(n.sleep)).set("energy_J",val(n.energy_J)));
    return a;
}
inline V lots(const State& s) {
    V a=V::array();
    for (const auto& l:s.lots)
        a.push(V::object().set("id",val(l.id)).set("owner",val(l.owner))
              .set("pool",val(l.pool)).set("cause",val(l.cause)));
    return a;
}
inline V life(const State& s) {
    V a=V::array();
    for (const auto& l:s.life)
        a.push(V::object().set("id",val(l.id)).set("age",val(l.age))
              .set("damage",val(l.damage)).set("patch",val(l.patch)));
    return a;
}
inline V row(const State& s,const Step& t,const State& next) {
    V a=common(next,"step");
    a.set("index",val(s.index)).set("begin_s",val(900*s.index)).set("end_s",val(900*next.index))
     .set("nodes",nodes(s)).set("life",life(s)).set("lots",lots(s))
     .set("closing",nodes(next)).set("closingLife",life(next)).set("closingLots",lots(next));
    V rows=V::array(),births=V::array(),patches=V::array();
    for (const auto& r:t.rows) {
        V v=V::object();
        v.set("id",val(r.id));
        v.set("patch",val(r.patch));
        v.set("damage",val(r.damage));
        v.set("upkeep_J",val(r.upkeep_J));
        v.set("paid_J",val(r.paid_J));
        v.set("sleep",bit(r.sleep));
        v.set("dead",bit(r.dead));
        v.set("demand",val(r.demand));
        v.set("light",val(r.light));
        v.set("chemical",val(r.chemical));
        v.set("debit_J",val(r.debit_J));
        v.set("credit_J",val(r.credit_J));
        v.set("heat_J",val(r.heat_J));
        v.set("close_J",val(r.close_J));
        v.set("threshold_J",val(r.threshold_J));
        v.set("cost_J",val(r.cost_J));
        v.set("child_J",val(r.child_J));
        v.set("lot",val(r.lot));
        v.set("child",val(r.child));
        v.set("bits",bits(r.bits));
        rows.push(std::move(v));
    }
    for (const auto& n:t.births) births.push(relation(n));
    for (const auto p:t.patches_J) patches.push(val(p));
    a.set("rows",std::move(rows)).set("births",std::move(births)).set("patches_J",std::move(patches));
    a.set("light_J",val(t.light_J));
    a.set("chemical_J",val(t.chemical_J));
    a.set("stress",val(t.stress));
    a.set("solarUsed_J",val(t.solarUsed_J));
    a.set("chemicalUsed_J",val(t.chemicalUsed_J));
    a.set("heat_J",val(t.heat_J));
    a.set("spill_J",val(t.spill_J));
    return a;
}
inline Config parse(const std::string& args) {
    V obj;
    ensure(args.size()<=1024 && plugins::json::parse(args,obj) && obj.isObject(),"Core21 JSON");
    Config c;
    for (const auto& [key,v]:obj.obj) {
        ensure(obj.find(key)==&v,"Core21 duplicate");
        if ((key=="pairId" || key=="variant") && v.type==V::Type::String) {
            (key=="pairId"?c.pairId:c.variant)=v.s;
            continue;
        }
        I n=0;
        const auto end=v.s.data()+v.s.size();
        const auto [last,error]=std::from_chars(v.s.data(),end,n);
        ensure(v.type==V::Type::Number && error==std::errc{} && last==end,"Core21 integer");
        if (key=="capacity") c.capacity=n;
        else if (key=="windows") c.windows=n;
        else if (key=="step_s") c.step_s=n;
        else if (key=="solar_J") c.solar_J=n;
        else if (key=="chemical_J") c.chemical_J=n;
        else throw std::invalid_argument("Core21 unknown field");
    }
    validateInput(c);
    return c;
}
inline std::string reply(const std::string& args) {
    auto c=parse(args);
    World w;
    auto entity=w.create();
    w.add<State>(entity,opening(c));
    auto* out=Stream::get(args);
    I last=0,firstExtinct=0;
    for (I i=0;i<c.windows;++i) {
        auto line=commit(w,entity,i,[&](const State& before,const Step& t,const State& after) {
            if (!t.births.empty()) last=after.index;
            if (after.nodes.empty() && !firstExtinct) firstExtinct=after.index;
            return out?plugins::json::dump(row(before,t,after)):std::string{};
        });
        if (out && !(*out<<line<<'\n')) throw std::runtime_error("Core21 output");
    }
    const auto& s=w.get<State>(entity);
    I energy=s.solar_J+s.chemical_J+s.heat_J+s.spill_J;
    for (const auto& n:s.nodes) energy+=n.energy_J;
    V result=common(s,"summary");
    result.set("windows",val(s.index)).set("alive",val(I(s.nodes.size())))
          .set("births",val(s.births)).set("deaths",val(s.deaths))
          .set("lastBirth",val(last)).set("firstExtinct",val(firstExtinct))
          .set("heat_J",val(s.heat_J)).set("spill_J",val(s.spill_J))
          .set("energyResidual_J",val(energy-100-c.solar_J-c.chemical_J))
          .set("massResidual_mg",val(I(s.lots.size())-c.capacity));
    return plugins::json::dump(result);
}
} // namespace aiverse::genesis::core21::bridge
