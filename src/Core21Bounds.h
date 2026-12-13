#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::bounds {
namespace detail {
inline void need(bool ok, const char* message) {
    if (!ok) throw std::invalid_argument(message);
}
inline bool between(I x, I lo, I hi) { return x >= lo && x <= hi; }
inline bool binary(const Bits& b) {
    return between(b.bias,0,1) && between(b.share,0,1) && between(b.tag,0,1);
}

// Check the final lot transition against a single immutable opening.
inline void lots(const State& s, const Step& t, const std::array<I,16>& children) {
    std::array<bool,16> seen{};
    for (std::size_t k=0; k<s.lots.size(); ++k) {
        const auto& a=s.lots[k];
        const auto& b=t.lots[k];
        need(a.id==I(k) && b.id==a.id && !a.cause.empty() && !b.cause.empty(), "bounds lot id");
        if (a.pool=="bound") {
            std::size_t i=0;
            while (i<s.nodes.size() && s.nodes[i].id!=a.owner) ++i;
            need(i<s.nodes.size() && !seen[i], "bounds lot owner");
            seen[i]=true;
            const bool died=t.rows[i].dead;
            need(b.pool==(died?"waste":"bound") && b.owner==(died?-1:a.owner), "bounds death lot");
        } else {
            need((a.pool=="free" || a.pool=="waste") && a.owner==-1, "bounds opening lot");
            need(b.pool==(children[k]<0?"free":"bound") && b.owner==children[k], "bounds closing lot");
        }
        need((a.pool==b.pool)==(a.cause==b.cause), "bounds lot cause");
    }
    for (std::size_t i=0; i<s.nodes.size(); ++i) need(seen[i], "bounds missing lot");
}

// GPU-TWIN: exempt — bounded, read-only admission checks for one ECS transaction.
inline void validate(const State& s, const Step& t) {
    const auto& c=s.config;
    need(between(c.capacity,2,16) && between(c.windows,1,16384) &&
         between(s.index,0,c.windows-1) && (c.step_s==450 || c.step_s==900), "bounds window");
    need(s.lots.size()==std::size_t(c.capacity) && s.nodes.size()<=s.lots.size() &&
         t.lots.size()==s.lots.size() && t.rows.size()==s.nodes.size() &&
         s.life.size()==s.nodes.size() && t.births.size()<=s.nodes.size(), "bounds coverage");
    need(between(c.solar_J,0,655360) && between(c.chemical_J,0,960) &&
         between(s.solar_J,0,c.solar_J) && between(s.chemical_J,0,c.chemical_J) &&
         c.solar_J%10==0 && c.chemical_J%10==0 && s.solar_J%10==0 && s.chemical_J%10==0 &&
         between(s.heat_J,0,100+c.solar_J+c.chemical_J) && between(s.spill_J,0,c.solar_J),
         "bounds reserves");
    need(t.light_J==(s.index%16<8 ? std::min<I>(80,s.solar_J) : 0) &&
         t.chemical_J==std::min<I>(20,s.chemical_J), "bounds offer");
    const bool competition=enabled(c,"competition"), environment=enabled(c,"environment");
    need(between(t.stress,0,environment?4:0) && between(t.patches_J[0],0,t.light_J) &&
         t.patches_J[0]%10==0 && t.patches_J[1]==t.light_J-t.patches_J[0], "bounds patches");

    std::array<I,16> children;
    children.fill(-1);
    std::array<I,2> sunlight{};
    std::size_t births=0;
    I previous=-1, before=0, after=0, chemical=0, heat=0;
    // All arithmetic below uses checked inputs: <=16 accounts, <=100 J each,
    // <=4 packets per account and <=100 J per birth.
    for (std::size_t i=0; i<s.nodes.size(); ++i) {
        const auto& n=s.nodes[i];
        const auto& r=t.rows[i];
        need(n.id>previous && n.id<2+c.capacity*s.index && r.id==n.id && s.life[i].id==n.id &&
             between(n.energy_J,0,100) && binary(n.bits) && between(r.patch,0,1) &&
             between(r.damage,0,100), "bounds opening");
        previous=n.id;
        const I upkeep=r.sleep ? 1 : 4-(enabled(c,"metabolism") ? n.bits.bias : 0);
        const I due=upkeep+I(n.sleep!=r.sleep);
        need(r.upkeep_J==upkeep && r.paid_J==std::min(n.energy_J,due) &&
             r.dead==(n.energy_J<due), "bounds upkeep");
        const bool active=!r.dead && !r.sleep;
        need(between(r.demand,0,active?4:0) && (competition || r.demand==I(active)) &&
             between(r.light,0,r.demand) && between(r.chemical,0,r.demand-r.light),
             "bounds packets");
        const I gross=10*(r.light+r.chemical);
        const I credit=8*r.light+6*r.chemical;
        const I available=n.energy_J-r.paid_J;
        need(r.credit_J==credit && available+credit<=100, "bounds credit");
        sunlight[r.patch]+=10*r.light;
        chemical+=10*r.chemical;
        need(1<=r.child_J && r.child_J<=r.cost_J && r.cost_J<=r.threshold_J &&
             r.threshold_J<=100 && (enabled(c,"reproduction") ||
             (r.threshold_J==45 && r.cost_J==20 && r.child_J==14)), "bounds price");
        I child=0, cost=0;
        if (r.child!=-1 || r.lot!=-1) {
            need(active && n.energy_J>=r.threshold_J && available>=r.cost_J &&
                 r.child==2+c.capacity*s.index+I(i) && between(r.lot,0,c.capacity-1) &&
                 s.lots[r.lot].pool=="free" && children[r.lot]<0 && births<t.births.size() &&
                 key(s,n.id,"birth")[0]<'8', "bounds birth admission");
            const auto& b=t.births[births++];
            need(b.id==r.child && b.parent==n.id && b.born==s.index &&
                 b.founder==n.founder && between(n.founder,0,1) && between(n.depth,0,s.index) &&
                 b.depth==n.depth+1 && binary(r.bits) && b.bits.bias==r.bits.bias &&
                 b.bits.share==r.bits.share && b.bits.tag==r.bits.tag, "bounds birth receipt");
            children[r.lot]=r.child;
            child=r.child_J;
            cost=r.cost_J;
        }
        need(r.debit_J==r.paid_J+cost && r.close_J==available-cost+credit &&
             r.heat_J==n.energy_J+gross-r.close_J-child, "bounds personal balance");
        before+=n.energy_J;
        after+=r.close_J+child;
        heat+=r.heat_J;
    }
    need(births==t.births.size(), "bounds extra birth");
    if (competition || environment)
        for (int p=0; p<2; ++p) need(sunlight[p]<=t.patches_J[p], "bounds local light");
    const I solar=sunlight[0]+sunlight[1];
    need(solar<=t.light_J && chemical<=t.chemical_J && t.solarUsed_J==solar &&
         t.chemicalUsed_J==chemical && t.spill_J==t.light_J-solar && t.heat_J==heat,
         "bounds source debit");
    need(before+t.light_J+chemical==after+heat+t.spill_J, "bounds energy");
    lots(s,t,children);
}
} // namespace detail

inline void apply(const State& s, Step& t) { detail::validate(s,t); }
} // namespace aiverse::genesis::core21::bounds
