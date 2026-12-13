#pragma once
#include "Core21Types.h"
#include <map>
#include <set>

// GPU-TWIN: exempt — post-commit scalar telemetry only. No ECS writes.
namespace aiverse::genesis::core21::turnover {
struct Summary {
    I windows=0, births=0, deaths=0, alive=2, peak=0, liveDepth=0;
    I lastBirth=0, extinctAt=0, gap=0, longestGap=0, ageSum=0, maxAge=-1;
    I eligible16=0, survived16=0, reachedAt=0, sustained=-1;
    I tail() const { return windows-lastBirth; }
    I censored16() const { return births-eligible16; }
    bool pause() const { return longestGap>=96; }
};
namespace detail {
inline void need(bool ok) {
    if (!ok) throw std::invalid_argument("core21 turnover");
}
inline bool same(const Config& a,const Config& b) {
    return a.pairId==b.pairId && a.variant==b.variant && a.capacity==b.capacity &&
        a.windows==b.windows && a.step_s==b.step_s && a.solar_J==b.solar_J && a.chemical_J==b.chemical_J;
}
inline void bounds(const Config& c) {
    need(c.capacity>=2 && c.capacity<=1048576 && c.windows>=1 && c.windows<=1048576);
}
struct Witness { I parent,founder,born,depth,branch; };
inline bool matches(const Witness& a,const Node& b) {
    return a.parent==b.parent && a.founder==b.founder && a.born==b.born && a.depth==b.depth;
}
}

inline void check(const State& s,const Step& t,const State& z) {
    using detail::need;
    detail::bounds(s.config);
    const I cap=s.config.capacity;
    need(detail::same(s.config,z.config) && s.index>=0 && s.index<s.config.windows &&
         z.index==s.index+1 && s.nodes.size()==s.life.size() && s.nodes.size()==t.rows.size() &&
         z.nodes.size()==z.life.size() && s.nodes.size()<=std::size_t(cap) &&
         z.nodes.size()<=std::size_t(cap) && s.lots.size()==std::size_t(cap) &&
         z.lots.size()==s.lots.size());
    std::size_t j=0,k=0;
    I prev=-1;
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& p=s.nodes[i];
        const auto& r=t.rows[i];
        need(p.id>prev && p.id==r.id && p.born>=-1 && p.born<s.index && p.depth>=0 &&
             p.depth<=s.index && s.life[i].id==p.id && s.life[i].age==s.index-p.born-1);
        prev=p.id;
        if (!r.dead) {
            need(j<z.nodes.size());
            const auto& n=z.nodes[j];
            need(n.id==p.id && n.born==p.born && n.parent==p.parent && n.depth==p.depth &&
                 n.founder==p.founder && z.life[j].id==p.id && z.life[j].age==s.life[i].age+1);
            ++j;
        }
        if (r.child==-1) { need(r.lot==-1); continue; }
        need(!r.dead && !r.sleep && r.child==2+cap*s.index+I(i) && k<t.births.size() &&
             r.lot>=0 && r.lot<cap && s.lots[r.lot].pool=="free" && s.lots[r.lot].owner==-1 &&
             z.lots[r.lot].owner==r.child && z.lots[r.lot].pool=="bound" &&
             r.child_J>0 && r.child_J<=r.cost_J && r.cost_J<=r.threshold_J &&
             r.threshold_J<=p.energy_J && p.energy_J<=100 && r.paid_J>0 &&
             r.paid_J<=p.energy_J-r.cost_J && r.debit_J==r.paid_J+r.cost_J);
        const auto& b=t.births[k++];
        need(b.id==r.child && b.parent==p.id && b.depth==p.depth+1 && b.born==s.index &&
             b.founder==p.founder && t.births.size()<=z.nodes.size());
        const auto at=z.nodes.size()-t.births.size()+k-1;
        const auto& n=z.nodes[at];
        need(n.id==b.id && n.parent==b.parent && n.depth==b.depth && n.born==b.born &&
             n.founder==b.founder && !n.sleep && n.energy_J==r.child_J &&
             z.life[at].id==n.id && z.life[at].age==0);
    }
    need(k==t.births.size() && j+k==z.nodes.size());
}

class Stream {
    Config cfg;
    Summary x;
    std::array<I,16> cohorts{};
    std::map<I,detail::Witness> live{{0,{-1,0,-1,0,-1}},{1,{-1,1,-1,0,-1}}};
    std::set<I> renewed;
public:
    explicit Stream(const Config& c):cfg(c) { detail::bounds(c); }
    const Summary& summary() const { return x; }
    // Historical adapter: only use after external payment and lineage verification.
    Summary accepted(I index,const std::vector<Node>& closing,I births,I deaths) {
        using detail::need;
        need(index==x.windows && index<cfg.windows && closing.size()<=std::size_t(cfg.capacity) &&
             births>=0 && births<=cfg.capacity && deaths>=0 && deaths<=x.alive &&
             x.alive+births-deaths==I(closing.size()));
        auto y=x;
        auto newBranches=renewed;
        std::map<I,detail::Witness> next;
        std::set<I> parents;
        I prev=-1;
        y.liveDepth=-1;
        ++y.windows;
        bool branchAlive=false,success=false;
        for (const auto& n:closing) {
            need(n.id>prev);
            prev=n.id;
            detail::Witness m{n.parent,n.founder,n.born,n.depth,-1};
            if (n.born==index) {
                auto p=live.find(n.parent);
                need(p!=live.end() && parents.insert(n.parent).second &&
                     n.id>=2+index*cfg.capacity && n.id<2+(index+1)*cfg.capacity &&
                     n.depth==p->second.depth+1 && n.founder==p->second.founder);
                I age=index-p->second.born-1;
                y.ageSum+=age;
                y.maxAge=std::max(y.maxAge,age);
                m.branch=p->second.branch;
                if (m.branch>=0 && x.sustained<0) newBranches.insert(m.branch);
                if (!x.reachedAt && n.depth==1000) {
                    y.reachedAt=y.windows;
                    m.branch=n.id;
                }
            } else {
                auto it=live.find(n.id);
                need(it!=live.end() && detail::matches(it->second,n));
                m=it->second;
                y.survived16+=n.born>=0 && n.born==index-16;
            }
            if (m.branch>=0) {
                branchAlive=true;
                success|=newBranches.count(m.branch)>0;
            }
            next.emplace(n.id,m);
            y.liveDepth=std::max(y.liveDepth,n.depth);
        }
        need(I(parents.size())==births);
        for (auto id:parents) need(next.count(id));
        if (y.reachedAt && y.sustained<0 && (!branchAlive || y.windows-y.reachedAt==96))
            y.sustained=success?1:0;
        y.eligible16+=cohorts[index%16];
        y.peak=std::max(y.peak,y.liveDepth);
        y.alive=I(next.size());
        y.births+=births;
        y.deaths+=deaths;
        if (!y.alive && !y.extinctAt) y.extinctAt=y.windows;
        if (births) y.lastBirth=y.windows;
        y.gap=(!births && y.alive)?x.gap+1:0;
        y.longestGap=std::max(y.longestGap,y.gap);
        cohorts[index%16]=births;
        renewed.swap(newBranches);
        live.swap(next);
        return x=y;
    }
    Summary observe(const State& s,const Step& t,const State& z) {
        check(s,t,z);
        detail::need(detail::same(cfg,s.config) && s.nodes.size()==live.size());
        for (auto& n:s.nodes)
            detail::need(live.count(n.id) && detail::matches(live.at(n.id),n));
        return accepted(s.index,z.nodes,I(t.births.size()),I(s.nodes.size()+t.births.size())-I(z.nodes.size()));
    }
};
} // namespace aiverse::genesis::core21::turnover
