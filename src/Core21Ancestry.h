#pragma once
#include "Core21Types.h"
#include <limits>
#include <set>

namespace aiverse::genesis::core21::ancestry {
// GPU-TWIN: exempt — serial journal validation. Only C17 commits the step.
namespace detail {
inline void need(bool ok) {
    if (!ok) throw std::invalid_argument("core21 ancestry");
}
inline bool valid(Bits b) {
    return (b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1);
}
inline std::vector<Birth> candidates(const State& s,const Step& t) {
    const auto cap=s.config.capacity;
    need(cap>=2 && s.index>=0 && s.index<s.config.windows &&
         s.index<=(std::numeric_limits<I>::max()-cap-1)/cap &&
         s.nodes.size()==t.rows.size() && s.nodes.size()<=std::uint64_t(cap) &&
         s.lots.size()==std::uint64_t(cap));
    std::set<I> lots;
    std::vector<Birth> out;
    I prev=-1;
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        need(n.id>prev && r.id==n.id && valid(n.bits) && n.founder>=0 && n.founder<2);
        prev=n.id;
        if (n.id<2) need(n.depth==0 && n.parent==-1 && n.born==-1 && n.founder==n.id);
        else need(n.born>=0 && n.born<s.index && (n.id-2)/cap==n.born &&
                  n.parent>=0 && n.parent<2+cap*n.born && n.depth>0 && n.depth<=n.born+1 &&
                  (n.parent<2 ? n.depth==1 && n.founder==n.parent : n.depth>1));
        if (r.child==-1 && r.lot==-1) continue;
        need(r.child==2+cap*s.index+I(i) && r.lot>=0 && r.lot<cap && lots.insert(r.lot).second);
        const auto& m=s.lots[r.lot];
        need(m.id==r.lot && m.pool=="free" && m.owner==-1 && !m.cause.empty() &&
             !r.dead && !r.sleep && valid(r.bits) && r.child_J>=1 && r.child_J<=r.cost_J &&
             r.cost_J<=r.threshold_J && r.threshold_J<=n.energy_J && n.energy_J<=100 &&
             r.paid_J>0 && r.paid_J<=n.energy_J-r.cost_J && key(s,n.id,"birth")[0]<'8');
        out.push_back({r.child,n.id,n.founder,n.depth+1,s.index,r.bits});
    }
    return out;
}
} // namespace detail

inline void apply(const State& s,Step& t) {
    detail::need(t.births.empty());
    t.births=detail::candidates(s,t);
}

// Optional read-only barrier for C17 after ledger and lifecycle.
// No record may be published until the transaction itself succeeds.
inline void check(const State& s,const Step& t,const State& next) {
    using detail::need;
    auto links=detail::candidates(s,t);
    need(links.size()==t.births.size() && next.index==s.index+1 &&
         next.config.pairId==s.config.pairId && next.config.variant==s.config.variant &&
         next.config.capacity==s.config.capacity && next.config.windows==s.config.windows &&
         next.config.step_s==s.config.step_s && next.config.solar_J==s.config.solar_J &&
         next.config.chemical_J==s.config.chemical_J &&
         next.lots.size()==s.lots.size() && t.lots.size()==s.lots.size());
    auto same=[](const auto& a,const auto& b) {
        return a.id==b.id && a.parent==b.parent && a.born==b.born && a.depth==b.depth &&
               a.founder==b.founder && a.bits.share==b.bits.share &&
               a.bits.bias==b.bits.bias && a.bits.tag==b.bits.tag;
    };
    I deaths=0, peak=s.maxDepth, heat=0;
    std::size_t k=0, j=0;
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& r=t.rows[i];
        const auto& n=s.nodes[i];
        const bool ok=r.child!=-1;
        need(n.depth<=s.maxDepth && n.energy_J>=0 && n.energy_J<=100 &&
             r.paid_J>=0 && r.paid_J<=n.energy_J && r.light>=0 && r.light<=4 &&
             r.chemical>=0 && r.chemical<=4-r.light &&
             r.debit_J==r.paid_J+(ok?r.cost_J:0) && r.credit_J==8*r.light+6*r.chemical &&
             r.heat_J==r.paid_J+2*r.light+4*r.chemical+(ok?r.cost_J-r.child_J:0) &&
             r.close_J==n.energy_J+r.credit_J-r.debit_J && r.close_J>=0 && r.close_J<=100);
        heat+=r.heat_J;
        if (r.dead) { need(!r.close_J); ++deaths; continue; }
        need(j<next.nodes.size() && same(n,next.nodes[j]) &&
             r.close_J==next.nodes[j].energy_J && next.nodes[j].sleep==r.sleep);
        ++j;
        if (!ok) continue;
        const auto& b=links[k];
        const auto& m=next.lots[r.lot];
        const auto& q=t.lots[r.lot];
        need(same(b,t.births[k]) && m.id==r.lot && m.owner==b.id && m.pool=="bound" &&
             m.cause!=s.lots[r.lot].cause && !m.cause.empty() && q.id==m.id &&
             q.pool==m.pool && q.owner==m.owner && q.cause==m.cause);
        peak=std::max(peak,b.depth);
        ++k;
    }
    need(next.nodes.size()==j+k && t.heat_J==heat && next.maxDepth==peak &&
         s.births>=0 && s.births<=s.index*s.config.capacity &&
         s.deaths>=0 && s.deaths<=s.births+2 && next.births==s.births+I(k) &&
         next.deaths==s.deaths+deaths);
    std::size_t childIndex=0;
    for (const auto& r:t.rows) if (r.child!=-1) {
        const auto& c=next.nodes[j++];
        need(same(c,links[childIndex++]) && !c.sleep && c.energy_J==r.child_J);
    }
}
} // namespace aiverse::genesis::core21::ancestry
