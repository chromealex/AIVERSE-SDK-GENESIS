#pragma once
#include "Core20Activity.h"
#include "Core20Ancestry.h"
#include "Core20Checkpoint.h"
#include "Core20Flows.h"
#include "Core20Forcing.h"
#include "Core20Inheritance.h"
#include "Core20Interior.h"
#include "Core20Ledger.h"
#include "Core20Maintenance.h"
#include "Core20Population.h"
#include "engine/core/ECS.h"
#include <string_view>
#include <type_traits>

// GPU-TWIN: exempt — bounded serial admission, owner dispatch and commit barrier.
namespace aiverse::genesis::core20 {
inline void validateInput(const Config& c) {
    checkpoint_detail::validateConfig(c);
    population::checkCapacity(c);
}

inline I liveDepth(const State& s) {
    I depth=-1;
    for (const auto& n:s.nodes) depth=std::max(depth,n.depth);
    return depth;
}

inline State opening(const Config& c) {
    validateInput(c);
    State s;
    s.config=c;
    s.solar_J=c.solar_J;
    s.chemical_J=c.chemical_J;
    for (I id=0;id<2;++id) s.nodes.push_back({id,-1,id,0,-1,50,false,{}});
    for (I id=0;id<c.capacity;++id)
        s.lots.push_back({id,id<2?id:-1,id<2?"bound":"free","opening/m"+std::to_string(id)});
    checkpoint_detail::validate(s);
    return s;
}

inline const Node& actor(const State& s,I id) {
    auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),id,
                            [](const Node& n,I i){ return n.id<i; });
    if (it==s.nodes.end() || it->id!=id) throw std::invalid_argument("Core20 missing actor");
    return *it;
}

inline Step propose(const State& s,I expected) {
    const auto w=checkpoint::window(s,expected);
    validateInput(s.config);
    checkpoint_detail::validate(s);
    Step t;
    for (I j=0;j<w.parts;++j)
        t.offer.light_J+=forcing::part(s,j*s.config.step_s,(j+1)*s.config.step_s);
    if (t.offer.light_J!=forcing::light(s)) throw std::invalid_argument("Core20 light");
    t.offer.chemical_J=interior::chemical(s);
    I otherHeat=0;
    for (const auto id:population::order(s)) {
        const auto& n=actor(s,id);
        t.choices.push_back(activity::choose(s,t.offer,n,childId(s,&n-s.nodes.data())));
        auto fee=maintenance::authorize(n,t.choices.back());
        t.fees.push_back(fee);
        otherHeat+=fee.dead?n.energy_J:fee.paid_J;
    }
    t.batch=flows::match(s,t);
    t.payment=ledger::transfer(s,t);
    for (const auto& q:t.batch.claims) {
        if (q.kind!="chemical") otherHeat+=q.heat_J;
        if (q.kind!="bind") continue;
        const auto& n=actor(s,q.actor);
        t.births.push_back(ancestry::birth(s,n,q.to,inheritance::inherit(s,n)));
        otherHeat+=6;
    }
    (void)interior::reconcile(s,t,otherHeat);
    return t;
}

// Prepare receipts on the stack. The sole authoritative State belongs to the ECS entity.
template<class Encode>
inline std::string commit(World& world,Entity entity,I expected,Encode encode) {
    if (!world.has<State>(entity)) throw std::invalid_argument("Core20 entity");
    auto& s=world.get<State>(entity);
    const auto t=propose(s,expected);
    State next=s;
    next.nodes=population::advance(s,t);
    next.lots=t.payment.lots;
    ++next.index;
    next.solar_J-=t.offer.light_J;
    next.chemical_J-=t.payment.chemicalDebit_J;
    next.spill_J+=t.offer.light_J-t.payment.solarDebit_J;
    next.heat_J+=t.payment.heat_J;
    next.births+=I(t.births.size());
    for (const auto& f:t.fees) next.deaths+=f.dead;
    next.maxDepth=std::max(next.maxDepth,liveDepth(next));
    bool first=false,second=false;
    for (const auto& n:next.nodes) {
        first|=n.founder==0;
        second|=n.founder==1;
    }
    next.coexist+=first && second;
    checkpoint_detail::validate(next);
    std::string line=encode(static_cast<const State&>(next),t);
    static_assert(std::is_nothrow_move_assignable_v<State>);
    s=std::move(next);
    return line;
}
} // namespace aiverse::genesis::core20
