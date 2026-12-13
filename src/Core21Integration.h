#pragma once
#include "Core21Types.h"
#include "Core21Forcing.h"
#include "Core21Climate.h"
#include "Core21Environment.h"
#include "Core21Patches.h"
#include "Core21Transport.h"
#include "Core21Damage.h"
#include "Core21Survival.h"
#include "Core21Metabolism.h"
#include "Core21Maintenance.h"
#include "Core21Demand.h"
#include "Core21Allocation.h"
#include "Core21Cost.h"
#include "Core21Reproduction.h"
#include "Core21Inheritance.h"
#include "Core21Ancestry.h"
#include "Core21Ledger.h"
#include "Core21Lifecycle.h"
#include "Core21Bounds.h"
#include "Core21Selection.h"
#include "Core21Turnover.h"
#include "Core21Report.h"
#include "Core21Checkpoint.h"
#include "engine/core/ECS.h"
#include <type_traits>

// GPU-TWIN: exempt — bounded serial admission, owner dispatch and ECS transaction barrier.
namespace aiverse::genesis::core21 {
inline void ensure(bool ok,const char* why) {
    if (!ok) throw std::invalid_argument(why);
}
inline void validateInput(const Config& c) {
    const auto& p=c.pairId;
    ensure(p.size()==6 && p.substr(0,4)=="v19p" && (p[4]=='0'||p[4]=='4') &&
           p[5]>='0' && p[5]<='3',"Core21 pairId");
    bool valid=false;
    for (auto v:{"baseline","metabolism","competition","reproduction","lifecycle","environment","joint"})
        valid|=c.variant==v;
    ensure(valid && c.capacity>=2 && c.capacity<=16 && c.windows>=1 && c.windows<=16384 &&
           (c.step_s==450 || c.step_s==900) && c.solar_J>=0 && c.solar_J<=655360 &&
           c.chemical_J>=0 && c.chemical_J<=960 && c.solar_J%10==0 &&
           c.chemical_J%10==0,"Core21 config");
}
inline I liveDepth(const State& s) {
    I d=-1;
    for (const auto& n:s.nodes) d=std::max(d,n.depth);
    return d;
}
inline void validateState(const State& s) {
    validateInput(s.config);
    const auto cap=s.config.capacity;
    const I total=s.config.solar_J+s.config.chemical_J+100;
    ensure(s.index>=0 && s.index<=s.config.windows && s.lots.size()==std::size_t(cap) &&
        s.nodes.size()==s.life.size() && s.nodes.size()<=s.lots.size() &&
        s.births>=0 && s.births<=cap*s.index && s.deaths>=0 && s.deaths<=s.births+2 &&
        s.births+2-s.deaths==I(s.nodes.size()) && s.maxDepth>=0 && s.maxDepth<=s.index &&
        s.coexist>=0 && s.coexist<=s.index,"Core21 history");
    ensure(s.solar_J>=0 && s.solar_J<=s.config.solar_J && s.chemical_J>=0 &&
        s.chemical_J<=s.config.chemical_J && s.heat_J>=0 && s.heat_J<=total &&
        s.spill_J>=0 && s.spill_J<=total,"Core21 pools");
    I energy=s.solar_J+s.chemical_J+s.heat_J+s.spill_J;
    I bound=0,prev=-1;
    for (I j=0;j<cap;++j) {
        const auto& l=s.lots[j];
        ensure(l.id==j && !l.cause.empty() && (l.pool=="bound" ? l.owner>=0 :
               ((l.pool=="free" || l.pool=="waste") && l.owner==-1)),"Core21 lot");
        bound+=l.pool=="bound";
    }
    ensure(bound==I(s.nodes.size()),"Core21 matter");
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& n=s.nodes[j];
        const auto& a=s.life[j];
        ensure(n.id>prev && n.id<2+cap*s.index && n.energy_J>=0 && n.energy_J<=100 &&
               n.depth>=0 && n.depth<=s.maxDepth && n.born>=-1 && n.born<s.index &&
               n.founder>=0 && n.founder<2 && n.id==a.id && a.age==s.index-n.born-1 &&
               a.damage>=0 && a.damage<=100 && (a.patch==0 || a.patch==1),"Core21 node");
        ensure(n.id<2 ? n.parent==-1 && n.born==-1 && n.depth==0 && n.founder==n.id :
            n.born==(n.id-2)/cap && n.parent>=0 && n.parent<2+cap*n.born &&
            n.depth>0 && n.depth<=n.born+1,"Core21 origin");
        ensure(std::count_if(s.lots.begin(),s.lots.end(),[&](const auto& l){
            return l.owner==n.id;})==1,"Core21 binding");
        prev=n.id;
        energy+=n.energy_J;
    }
    ensure(energy==total,"Core21 balance");
}
inline State opening(const Config& c) {
    validateInput(c);
    State s;
    s.config=c;
    s.solar_J=c.solar_J;
    s.chemical_J=c.chemical_J;
    for (I i=0;i<2;++i) {
        s.nodes.push_back({i,-1,i,0,-1,50,false,{}});
        s.life.push_back({i,0,0,i});
    }
    for (I i=0;i<c.capacity;++i)
        s.lots.push_back({i,i<2?i:-1,i<2?"bound":"free","opening/m"+std::to_string(i)});
    validateState(s);
    return s;
}
inline Step propose(const State& s,I expected) {
    validateState(s);
    ensure(s.index==expected && expected<s.config.windows,"Core21 barrier");
    Step t;
    t.lots=s.lots;
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& a=s.life[j];
        Row r;
        r.id=a.id;
        r.patch=a.patch;
        r.damage=a.damage;
        r.sleep=s.nodes[j].sleep;
        t.rows.push_back(r);
    }
    forcing::apply(s,t);
    I integrated=0;
    for (I begin=0;begin<900;begin+=s.config.step_s)
        integrated+=forcing::slice(t.light_J,begin,begin+s.config.step_s);
    ensure(integrated==t.light_J,"Core21 partial doses");
    climate::apply(s,t);
    environment::apply(s,t);
    patches::apply(s,t);
    transport::apply(s,t);
    damage::apply(s,t);
    survival::apply(s,t);
    metabolism::apply(s,t);
    maintenance::apply(s,t);
    demand::apply(s,t);
    allocation::apply(s,t);
    cost::apply(s,t);
    reproduction::apply(s,t);
    inheritance::apply(s,t);
    ancestry::apply(s,t);
    ledger::apply(s,t);
    lifecycle::apply(s,t);
    bounds::apply(s,t);
    return t;
}
inline State advance(const State& s,const Step& t) {
    ensure(t.rows.size()==s.nodes.size() && t.lots.size()==s.lots.size(),"Core21 coverage");
    const I light=s.index%16<8 ? std::min<I>(80,s.solar_J) : 0;
    ensure(t.light_J==light && t.chemical_J==std::min<I>(20,s.chemical_J) &&
           t.solarUsed_J>=0 && t.solarUsed_J<=light && t.spill_J==light-t.solarUsed_J &&
           t.chemicalUsed_J>=0 && t.chemicalUsed_J<=t.chemical_J,"Core21 sources");
    State next=s;
    next.nodes.clear();
    next.life.clear();
    next.lots=t.lots;
    I lightUsed=0,chemUsed=0,heat=0;
    std::size_t b=0;
    for (std::size_t j=0;j<t.rows.size();++j) {
        auto n=s.nodes[j];
        const auto& r=t.rows[j];
        const bool birth=r.child>=0;
        ensure(r.id==n.id && r.light>=0 && r.light<=4 && r.chemical>=0 && r.chemical<=4 &&
               r.demand>=0 && r.demand<=4 && r.light+r.chemical<=r.demand &&
               (!(r.dead||r.sleep) || (!birth && r.demand==0)) &&
               r.paid_J>=0 && r.paid_J<=n.energy_J && r.child_J>=1 &&
               r.child_J<=r.cost_J && r.cost_J<=r.threshold_J && r.threshold_J<=100,
               "Core21 authorization");
        ensure(r.debit_J==r.paid_J+(birth?r.cost_J:0) && r.debit_J<=n.energy_J &&
            r.credit_J==8*r.light+6*r.chemical && r.close_J==n.energy_J-r.debit_J+r.credit_J &&
            r.heat_J==r.paid_J+2*r.light+4*r.chemical+(birth?r.cost_J-r.child_J:0),
            "Core21 receipt");
        lightUsed+=r.light*10;
        chemUsed+=r.chemical*10;
        heat+=r.heat_J;
        if (birth) {
            ensure(b<t.births.size() && r.lot>=0 && r.lot<s.config.capacity &&
                s.lots[r.lot].pool=="free" && t.lots[r.lot].owner==r.child &&
                r.child==2+s.config.capacity*s.index+I(j) && n.energy_J>=r.threshold_J &&
                key(s,n.id,"birth")[0]<'8',"Core21 unpaid child");
            const auto& child=t.births[b++];
            ensure(child.id==r.child && child.parent==n.id && child.founder==n.founder &&
                child.depth==n.depth+1 && child.born==s.index && child.bits.tag==r.bits.tag &&
                child.bits.share==r.bits.share && child.bits.bias==r.bits.bias,"Core21 ancestry");
        } else ensure(r.child==-1 && r.lot==-1,"Core21 phantom birth");
        if (r.dead) {
            ensure(r.close_J==0,"Core21 dead account");
            ++next.deaths;
        } else {
            n.energy_J=r.close_J;
            n.sleep=r.sleep;
            next.nodes.push_back(n);
            next.life.push_back({n.id,s.life[j].age+1,r.damage,r.patch});
        }
    }
    ensure(b==t.births.size() && lightUsed==t.solarUsed_J && chemUsed==t.chemicalUsed_J &&
           heat==t.heat_J,"Core21 totals");
    for (const auto& n:t.births) {
        const auto& r=t.rows[(n.id-2)%s.config.capacity];
        next.nodes.push_back({n.id,n.parent,n.founder,n.depth,n.born,r.child_J,false,n.bits});
        next.life.push_back({n.id,0,0,r.patch});
    }
    ++next.index;
    next.births+=I(b);
    next.solar_J-=light;
    next.chemical_J-=chemUsed;
    next.spill_J+=t.spill_J;
    next.heat_J+=heat;
    next.maxDepth=std::max(next.maxDepth,liveDepth(next));
    bool line[2]{};
    for (const auto& n:next.nodes) line[n.founder]=true;
    next.coexist+=line[0] && line[1];
    validateState(next);
    ancestry::check(s,t,next);
    selection::check(s,t,next);
    turnover::check(s,t,next);
    report::check(s,t,next);
    return next;
}
template<class Encode>
inline std::string commit(World& w, Entity entity,I expected, Encode encode) {
    ensure(w.has<State>(entity),"Core21 ECS");
    auto& s=w.get<State>(entity);
    const auto t=propose(s,expected);
    auto next=advance(s,t);
    std::string bytes=encode(static_cast<const State&>(s),t,static_cast<const State&>(next));
    static_assert(std::is_nothrow_move_assignable_v<State>);
    s=std::move(next);
    return bytes;
}
} // namespace aiverse::genesis::core21
