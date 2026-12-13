#pragma once
#include "Core21Types.h"

// GPU-TWIN: exempt — bounded validation and assignment of up to 16 lot receipts at commit.
namespace aiverse::genesis::core21::lifecycle {

inline void require(bool valid) {
    if (!valid) throw std::invalid_argument("Core21 lifecycle");
}

inline I ageAtOpening(I index, I born) {
    require(index>=0 && index<=16384 && born>=-1 && born<index);
    return index-born-1;
}

struct Repair {
    I paid_J, repair_J, rawDamage, damage;
};

// Optional quote for an explicit experiment after basic maintenance, before requests.
// No commitment here. The registered core21/1 operator does not enable this quote.
[[nodiscard]] inline Repair paidRepair(const Node& n,const Life& life,const Row& base) {
    require(n.id>=0 && n.id==life.id && n.id==base.id && n.energy_J>=0 &&
            n.energy_J<=100 && life.damage>=0 && life.damage<=100 &&
            base.upkeep_J>=1 && base.upkeep_J<=10 && !base.credit_J &&
            !base.debit_J && !base.light && !base.chemical && base.child<0 && base.lot<0);
    const I due=base.upkeep_J+I(n.sleep!=base.sleep);
    require(base.dead==(n.energy_J<due) && base.paid_J==std::min(n.energy_J,due));
    if (base.dead) return {base.paid_J,0,-1,-1}; // no closing damage
    const I repair=life.damage>=2 && n.energy_J-due>=2 ? 2 : 0;
    const I raw=life.damage-repair+I(!n.sleep);
    return {due+repair,repair,raw,std::min<I>(100,raw)};
}

// Verified payment stays in C4. A failed payment already covers the entire balance.
inline void apply(const State& s, Step& t) {
    const auto& c=s.config;
    const auto size=s.nodes.size();
    require(c.capacity>=2 && c.capacity<=16 && c.windows>=1 && c.windows<=16384 &&
            s.index>=0 && s.index<c.windows && (c.step_s==450 || c.step_s==900) &&
            s.lots.size()==std::size_t(c.capacity) && s.life.size()==size &&
            size<=s.lots.size() && t.rows.size()==size);
    for (std::size_t k=0;k<size;++k)
        require(s.nodes[k].id>=0 && (!k || s.nodes[k-1].id<s.nodes[k].id));
    auto lots=s.lots;
    std::array<bool,16> accounted{};
    const auto cause=[&](I lot,const char* event,I actor) {
        return "C12/"+c.pairId+"/"+c.variant+"/"+std::to_string(s.index)+
               "/m"+std::to_string(lot)+"/"+event+"/"+std::to_string(actor);
    };
    for (I j=0;j<c.capacity;++j) {
        auto& m=lots[j];
        require(m.id==j && !m.cause.empty());
        if (m.pool=="bound") {
            const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),m.owner,
                                     [](const Node& n,I owner){return n.id<owner;});
            require(it!=s.nodes.end() && it->id==m.owner);
            const auto rank=std::size_t(it-s.nodes.begin());
            require(!accounted[rank]);
            accounted[rank]=true;
            if (t.rows[rank].dead)
                m={j,-1,"waste",cause(j,"death",m.owner)};
        } else {
            require(m.owner==-1 && (m.pool=="free" || m.pool=="waste"));
            if (m.pool=="waste") m={j,-1,"free",cause(j,"release",-1)};
        }
    }
    std::size_t born=0;
    for (std::size_t k=0;k<size;++k) {
        const auto& n=s.nodes[k];
        const auto& life=s.life[k];
        const auto& r=t.rows[k];
        require(accounted[k] &&
                n.id==life.id && r.id==n.id && (n.id<2)==(n.born==-1) &&
                life.age==ageAtOpening(s.index,n.born) &&
                life.damage>=0 && life.damage<=100 && r.damage>=0 && r.damage<=100);
        require(enabled(c,"lifecycle") || (life.damage==0 && r.damage==0));
        require(n.energy_J>=0 && n.energy_J<=100 && r.paid_J>=0 && r.paid_J<=n.energy_J);
        if (r.damage<life.damage && !r.dead) {
            require(r.upkeep_J>=1 && r.upkeep_J<=10 &&
                    r.paid_J==r.upkeep_J+I(n.sleep!=r.sleep)+2 &&
                    r.heat_J>=r.paid_J && r.debit_J>=r.paid_J &&
                    life.damage>=2 && r.damage==life.damage-2+I(!n.sleep));
        }
        if (r.dead) {
            require(r.paid_J==n.energy_J && r.debit_J==n.energy_J &&
                    r.heat_J==n.energy_J && !r.credit_J && !r.close_J &&
                    !r.light && !r.chemical && r.child==-1 && r.lot==-1);
            continue;
        }
        if (r.lot==-1 && r.child==-1) continue;
        require(!r.sleep && r.lot>=0 && r.lot<c.capacity && r.cost_J>=1 &&
                r.cost_J<=n.energy_J-r.paid_J && r.debit_J==r.paid_J+r.cost_J &&
                r.child==2+c.capacity*s.index+I(k) && born<t.births.size());
        const auto& child=t.births[born++];
        require(child.id==r.child && child.parent==r.id && child.born==s.index);
        // Both tests matter: release this window and a second reservation are unavailable.
        require(s.lots[r.lot].pool=="free" && lots[r.lot].pool=="free");
        lots[r.lot]={r.lot,r.child,"bound",cause(r.lot,"bind",r.child)};
    }
    require(born==t.births.size());
    t.lots.swap(lots);
}
} // namespace aiverse::genesis::core21::lifecycle
