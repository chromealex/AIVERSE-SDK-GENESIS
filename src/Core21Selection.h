#pragma once
#include "Core21Types.h"
#include <map>

// GPU-TWIN: exempt — bounded diagnostic of a committed window, no simulation.
namespace aiverse::genesis::core21::selection {
struct Observation {
    std::array<I,2> demand{}, granted{}, credit{}, alive{}, born{}, lost{};
};
inline Observation measure(const State& s,const Step& t,const State& next) {
    auto need=[](bool ok){ if (!ok) throw std::invalid_argument("selection receipt"); };
    auto bounded=[](I x,I hi){ return x>=0 && x<=hi; };
    need(s.config.capacity>=2 && s.config.capacity<=16 && bounded(s.index,16383) && next.index==s.index+1 && s.nodes.size()<=16 &&
         t.rows.size()==s.nodes.size() && next.nodes.size()<=16 &&
         bounded(t.light_J,80) && bounded(t.chemical_J,20));
    Observation o;
    std::map<I,const Node*> live;
    for (const auto& n:next.nodes) {
        need(n.id>=0 && bounded(n.founder,1) && bounded(n.energy_J,100) && live.emplace(n.id,&n).second);
        ++o.alive[n.founder];
    }
    I solar=0,chemical=0,kids=0;
    std::array<I,2> patch{};
    for (std::size_t j=0;j<t.rows.size();++j) {
        const auto& n=s.nodes[j];
        const auto& r=t.rows[j];
        const I f=n.founder;
        need(n.id>=0 && (!j || s.nodes[j-1].id<n.id) && n.id==r.id && bounded(f,1) &&
             bounded(n.depth,s.index) && bounded(n.energy_J,100) && bounded(r.paid_J,n.energy_J) &&
             bounded(r.patch,1) && bounded(r.demand,4) && bounded(r.light,r.demand) &&
             bounded(r.chemical,r.demand-r.light) && (!(r.dead || r.sleep) || (!r.demand && r.child==-1)));
        I income=8*r.light+6*r.chemical;
        need(r.credit_J==income && n.energy_J-r.paid_J+income<=100);
        o.demand[f]+=r.demand;
        o.granted[f]+=r.light+r.chemical;
        o.credit[f]+=income;
        solar+=10*r.light;
        patch[r.patch]+=10*r.light;
        chemical+=10*r.chemical;
        if (r.dead) {
            need(!live.contains(n.id));
            ++o.lost[f];
            continue;
        }
        need(live.contains(n.id));
        const auto& a=*live.at(n.id);
        need(a.founder==f && a.parent==n.parent && a.depth==n.depth && a.energy_J==r.close_J);
        live.erase(n.id);
        if (r.child==-1) continue;
        need(r.child==2+s.config.capacity*s.index+I(j) && live.contains(r.child) &&
             std::size_t(kids)<t.births.size());
        const auto& c=*live.at(r.child);
        const auto& b=t.births[kids++];
        need(c.parent==n.id && c.founder==f && c.depth==n.depth+1 && c.born==s.index &&
             b.id==c.id && b.parent==c.parent && b.depth==c.depth && b.founder==f && b.born==s.index);
        live.erase(r.child);
        ++o.born[f];
    }
    need(live.empty() && std::size_t(kids)==t.births.size() && solar==t.solarUsed_J &&
         chemical==t.chemicalUsed_J && solar<=t.light_J && chemical<=t.chemical_J);
    if (enabled(s.config,"competition") || enabled(s.config,"environment"))
        for (int j=0;j<2;++j) need(patch[j]<=t.patches_J[j]);
    return o;
}
inline void check(const State& s,const Step& t,const State& next) {
    (void)measure(s,t,next);
}
} // namespace aiverse::genesis::core21::selection
