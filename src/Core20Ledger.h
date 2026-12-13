#pragma once
#include "Core20Types.h"
#include <limits>
#include <unordered_map>

namespace aiverse::genesis::core20::ledger {
namespace detail {
inline void require(bool ok, const char* reason) {
    if (!ok) throw std::invalid_argument(reason);
}
inline I add(I a, I b) {
    require(a >= 0 && b >= 0 && a <= std::numeric_limits<I>::max()-b, "ledger.range");
    return a+b;
}
struct Line {
    I rank, lot=-1, available=0, incoming=0;
    const Choice* choice=nullptr;
    bool dead=false, resolved=false;
};
} // namespace detail

// GPU-TWIN: exempt — scalar transaction validation and receipt construction.
// C17 owns commit. Never spend an incoming credit or a newly released lot.
[[nodiscard]] inline Payment transfer(const State& s, const Step& t) {
    using detail::add;
    using detail::require;
    const I cap=s.config.capacity;
    require(cap>0 && s.lots.size()==static_cast<std::size_t>(cap) &&
            s.nodes.size()<=s.lots.size() && s.index>=0 && s.index<s.config.windows,
            "ledger.opening");
    require(t.offer.light_J>=0 && t.offer.light_J<=s.solar_J &&
            t.offer.chemical_J>=0 && t.offer.chemical_J<=s.chemical_J, "ledger.offer");
    require(t.choices.size()==s.nodes.size() && t.fees.size()==s.nodes.size(),"ledger.coverage");
    Payment out;
    out.lots=s.lots;
    std::unordered_map<I,detail::Line> lines;
    lines.reserve(s.nodes.size());
    auto line=[&](I id)->detail::Line& {
        auto it=lines.find(id);
        require(it!=lines.end(),"ledger.unknown");
        return it->second;
    };
    I opening=0, previous=-1;
    for (const auto& n:s.nodes) {
        require(n.id>previous && n.energy_J>=0 && n.energy_J<=100,"ledger.node");
        lines.emplace(n.id,detail::Line{static_cast<I>(lines.size())});
        previous=n.id;
        opening=add(opening,n.energy_J);
    }
    for (I i=0;i<cap;++i) {
        const auto& m=s.lots[i];
        require(m.id==i && !m.cause.empty(),"ledger.lot");
        if (m.pool=="bound") {
            auto& x=line(m.owner);
            require(x.lot==-1,"ledger.duplicate_owner");
            x.lot=i;
        } else {
            require((m.pool=="free" || m.pool=="waste") && m.owner==-1,"ledger.pool");
        }
    }
    const auto key=prefix(s);
    for (std::size_t i=0;i<t.fees.size();++i) {
        const auto& f=t.fees[i];
        const auto& c=t.choices[i];
        auto& x=line(f.actor);
        require(!x.choice && c.actor==f.actor && x.lot>=0,"ledger.fee");
        x.choice=&c;
        const auto& n=s.nodes[x.rank];
        const I due=(c.sleep?1:4)+(c.sleep!=n.sleep);
        require(f.dead==(n.energy_J<due) && f.paid_J==(f.dead?0:due),"ledger.price");
        x.dead=f.dead;
        if (f.dead) {
            out.heat_J=add(out.heat_J,n.energy_J);
            out.lots[x.lot]={x.lot,-1,"waste",key+"/C4/death/"+name(n.id)};
        } else {
            x.available=n.energy_J-f.paid_J;
            out.heat_J=add(out.heat_J,f.paid_J);
        }
    }
    auto resolve=[&](I id)->detail::Line& {
        auto& x=line(id);
        require(!x.dead && !x.choice->sleep && !x.resolved && x.choice->kind!="none",
                "ledger.duplicate_or_inactive");
        x.resolved=true;
        return x;
    };
    for (const auto& q:t.batch.claims) {
        auto& x=resolve(q.actor);
        const auto& c=*x.choice;
        const bool light=q.kind=="light", chemical=q.kind=="chemical";
        const bool exchange=q.kind=="exchange", bind=q.kind=="bind", recycle=q.kind=="recycle";
        require((light||chemical||exchange||bind||recycle) && q.kind==c.kind &&
                q.operationId==key+"/C20/"+name(q.actor),"ledger.claim");
        const I debit=(light||chemical)?10:exchange?5:recycle?2:0;
        const I credit=(light||chemical)?8:exchange?4:0;
        require(q.debit_J==debit && q.credit_J==credit && q.heat_J==debit-credit,"ledger.units");
        if (light || chemical) {
            require(q.to==q.actor,"ledger.recipient");
            I& used=light?out.solarDebit_J:out.chemicalDebit_J;
            used=add(used,debit);
            require(used<=(light?t.offer.light_J:t.offer.chemical_J),"ledger.source");
        } else {
            require(q.to==c.to && x.available>=debit,"ledger.debit");
            x.available-=debit;
        }
        if (bind || recycle) {
            require(q.lot==c.lot && q.lot>=0 && q.lot<cap,"ledger.lot_id");
            const auto& m=s.lots[q.lot];
            auto& next=out.lots[q.lot];
            require(m.pool==(bind?"free":"waste") && next.pool==m.pool &&
                    m.cause==q.cause,"ledger.provenance");
            if (bind) {
                require(x.available>=20 && s.index<=(std::numeric_limits<I>::max()-2-x.rank)/cap &&
                        q.to==childId(s,x.rank) && !lines.contains(q.to),"ledger.birth");
                x.available-=20;
                out.accounts.push_back({q.to,14});
                out.heat_J=add(out.heat_J,6);
                next={q.lot,q.to,"bound",q.operationId};
            } else {
                require(q.to==-1 && s.config.variant!="no_recycle" && s.config.variant!="base",
                        "ledger.release");
                next={q.lot,-1,"free",q.operationId};
            }
        } else {
            require(q.lot==-1 && q.cause.empty(),"ledger.unexpected_lot");
            if (exchange)
                require(q.to!=q.actor && s.config.variant!="no_exchange" && s.config.variant!="base",
                        "ledger.exchange");
            auto& target=line(q.to);
            require(!target.dead && !target.choice->sleep,"ledger.unavailable");
            target.incoming=add(target.incoming,credit);
        }
        out.heat_J=add(out.heat_J,q.heat_J);
    }
    for (const auto& q:t.batch.rejected) {
        require(!q.reason.empty(),"ledger.reason");
        resolve(q.actor);
    }
    for (const auto& n:s.nodes) {
        const auto& x=line(n.id);
        if (x.dead) continue;
        const auto& c=*x.choice;
        const bool skipped=c.sleep || c.kind=="none" || (c.kind=="bind" && x.available<20) ||
            (s.config.variant=="base" && (c.kind=="recycle" || c.kind=="exchange"));
        require(x.resolved || skipped,"ledger.unresolved");
        const I postFee=n.energy_J-(c.sleep?1:4)-(n.sleep!=c.sleep);
        require(x.incoming<=100-postFee,"ledger.capacity");
        out.accounts.push_back({n.id,add(x.available,x.incoming)});
    }
    std::sort(out.accounts.begin(),out.accounts.end(),[](auto a,auto b){return a.id<b.id;});
    I closing=out.heat_J;
    for (auto a:out.accounts) closing=add(closing,a.energy_J);
    require(closing==add(add(opening,out.solarDebit_J),out.chemicalDebit_J),"ledger.balance");
    // C17 posts these two cumulative fields once, after all candidate checks.
    add(s.heat_J,out.heat_J);
    add(s.spill_J,t.offer.light_J-out.solarDebit_J);
    return out;
}
} // namespace aiverse::genesis::core20::ledger
