#pragma once
#include "Core21Types.h"
#include <limits>

namespace aiverse::genesis::core21::ledger {
// GPU-TWIN: exempt — bounded transaction validation and receipt assembly.
// C12 alone changes lots. C17 owns commit. Validate before writing any output.
inline void apply(const State& s,Step& t) {
    auto require=[](bool ok) {
        if (!ok) throw std::invalid_argument("Core21 ledger");
    };
    const I cap=s.config.capacity;
    require(cap>=2 && cap<=16 && s.lots.size()==std::size_t(cap) &&
            s.nodes.size()<=s.lots.size() && t.rows.size()==s.nodes.size() &&
            s.index>=0 && s.index<s.config.windows && s.config.windows<=16384);
    require(t.light_J>=0 && t.light_J<=s.solar_J && t.chemical_J>=0 &&
            t.chemical_J<=s.chemical_J && s.heat_J>=0 && s.spill_J>=0);
    struct Entry { I debit,credit,heat,close; };
    std::array<Entry,16> entries{};
    std::array<bool,16> taken{};
    I solar=0,chemical=0,heat=0,before=0,after=0,previous=-1;
    for (std::size_t i=0;i<t.rows.size();++i) {
        const auto& r=t.rows[i];
        const auto& n=s.nodes[i];
        require(r.id==n.id && n.id>previous && n.id<2+cap*s.index &&
                n.energy_J>=0 && n.energy_J<=100);
        previous=n.id;
        require(r.paid_J>=0 && r.paid_J<=n.energy_J &&
                (r.dead ? r.paid_J==n.energy_J : r.paid_J>0));
        require(r.light>=0 && r.light<=4 && r.chemical>=0 && r.chemical<=4 &&
                r.demand>=0 && r.demand<=4 && r.light+r.chemical<=r.demand);
        const bool birth=r.lot!=-1;
        require((r.dead || r.sleep) ? !birth && !r.demand : true);
        require(birth ? r.child>=0 : r.child==-1);
        I cost=0,child=0;
        if (birth) {
            require(r.lot>=0 && r.lot<cap && !taken[r.lot]);
            const auto& m=s.lots[r.lot];
            require(m.id==r.lot && m.pool=="free" && m.owner==-1 && !m.cause.empty());
            require(r.child==2+cap*s.index+I(i) && key(s,r.id,"birth")[0]<'8');
            require(r.child_J>=1 && r.child_J<=r.cost_J && r.cost_J<=r.threshold_J &&
                    r.threshold_J<=n.energy_J && r.cost_J<=n.energy_J-r.paid_J);
            taken[r.lot]=true;
            cost=r.cost_J;
            child=r.child_J;
        }
        const I credit=8*r.light+6*r.chemical;
        require(n.energy_J-r.paid_J+credit<=100);
        const I debit=r.paid_J+cost;
        const I closed=n.energy_J-debit+credit;
        // Death consumes the opening remainder via paid_J, exactly once.
        const I spent=r.paid_J+2*r.light+4*r.chemical+cost-child;
        entries[i]={debit,credit,spent,closed};
        before+=n.energy_J;
        after+=closed+child;
        solar+=10*r.light;
        chemical+=10*r.chemical;
        heat+=spent;
    }
    require(solar<=t.light_J && chemical<=t.chemical_J && before+solar+chemical==after+heat);
    const I spill=t.light_J-solar;
    require(heat<=std::numeric_limits<I>::max()-s.heat_J &&
            spill<=std::numeric_limits<I>::max()-s.spill_J);
    for (std::size_t i=0;i<t.rows.size();++i) {
        auto& r=t.rows[i];
        const auto& a=entries[i];
        r.debit_J=a.debit;
        r.credit_J=a.credit;
        r.heat_J=a.heat;
        r.close_J=a.close;
    }
    t.solarUsed_J=solar;
    t.chemicalUsed_J=chemical;
    t.heat_J=heat;
    t.spill_J=spill;
}
} // namespace aiverse::genesis::core21::ledger
