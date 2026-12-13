#pragma once
#include "Core20Types.h"
#include <limits>
#include <utility>

// GPU-TWIN: exempt — transactional control over owner receipts, no bulk solver.
namespace aiverse::genesis::core20::population {
namespace detail {
inline void require(bool ok) {
    if (!ok) throw std::invalid_argument("core20 population");
}
inline bool valid(Bits b) {
    return (b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1);
}
inline std::size_t rankOf(const std::vector<Node>& nodes, I id) {
    auto it=std::lower_bound(nodes.begin(),nodes.end(),id,
                            [](const Node& n,I value){return n.id<value;});
    require(it!=nodes.end() && it->id==id);
    return static_cast<std::size_t>(it-nodes.begin());
}
} // namespace detail

inline void checkCapacity(const Config& c, std::size_t byteLimit=std::numeric_limits<std::size_t>::max()) {
    using detail::require;
    require(c.capacity>=2 && c.windows>0 && c.windows<=std::numeric_limits<I>::max()/900);
    require(c.capacity<=(std::numeric_limits<I>::max()-2)/c.windows);
    const auto count=static_cast<std::uint64_t>(c.capacity);
    require(count<=byteLimit/(sizeof(Node)+sizeof(Lot)) &&
            count<=std::vector<Node>().max_size() && count<=std::vector<Lot>().max_size());
}

inline std::vector<I> order(const State& s) {
    using detail::require;
    checkCapacity(s.config);
    require(s.index>=0 && s.index<s.config.windows &&
            s.lots.size()==static_cast<std::size_t>(s.config.capacity) && s.nodes.size()<=s.lots.size());
    const auto seed="M19/1|"+s.config.pairId+"|"+std::to_string(s.index)+"|order|";
    using Ticket=std::pair<decltype(hash(seed)),I>;
    std::vector<Ticket> tickets;
    tickets.reserve(s.nodes.size());
    I previous=-1;
    for (const auto& n:s.nodes) {
        require(n.id>previous && n.id<childId(s,0) && n.energy_J>=0 && n.energy_J<=100 &&
                detail::valid(n.bits) && (n.founder==0 || n.founder==1));
        if (n.id<2) {
            require(n.parent==-1 && n.born==-1 && !n.depth && n.founder==n.id);
        } else {
            require(n.born>=0 && n.born<s.index && n.parent>=0 && n.depth>0 &&
                    n.depth<=n.born+1 && (n.id-2)/s.config.capacity==n.born &&
                    n.parent<2+n.born*s.config.capacity);
        }
        tickets.emplace_back(hash(seed+std::to_string(n.id)),n.id);
        previous=n.id;
    }
    std::sort(tickets.begin(),tickets.end());
    std::vector<I> ids;
    ids.reserve(tickets.size());
    for (std::size_t i=0;i<tickets.size();++i) {
        require(!i || tickets[i-1].first!=tickets[i].first);
        ids.push_back(tickets[i].second);
    }
    if (s.config.variant=="reverse") std::reverse(ids.begin(),ids.end());
    return ids;
}

inline std::vector<Node> advance(const State& s,const Step& step) {
    using detail::require;
    const auto ids=order(s);
    const auto count=ids.size();
    const auto& pay=step.payment;
    require(step.choices.size()==count && step.fees.size()==count && step.batch.claims.size()<=count &&
            step.births.size()<=step.batch.claims.size() && pay.lots.size()==s.lots.size() &&
            pay.accounts.size()<=s.lots.size());
    std::vector<Node> next;
    next.reserve(pay.accounts.size());
    std::vector<std::size_t> position(count);
    std::vector<bool> acted(count),held(count),changed(s.lots.size());
    for (std::size_t i=0;i<count;++i) {
        const auto& fee=step.fees[i];
        const auto& choice=step.choices[i];
        require(fee.actor==ids[i] && choice.actor==ids[i]);
        const auto rank=detail::rankOf(s.nodes,ids[i]);
        position[rank]=i;
        auto node=s.nodes[rank];
        require(fee.paid_J>=0 && fee.paid_J<=node.energy_J && (fee.paid_J==0)==fee.dead);
        if (!fee.dead) {
            node.sleep=choice.sleep;
            next.push_back(node);
        }
    }
    const auto key=prefix(s);
    for (std::size_t j=0;j<s.lots.size();++j) {
        const auto& l=s.lots[j];
        const auto& after=pay.lots[j];
        require(l.id==static_cast<I>(j) && after.id==l.id && !l.cause.empty());
        if (l.pool=="bound") {
            const auto rank=detail::rankOf(s.nodes,l.owner);
            require(!held[rank]);
            held[rank]=true;
            if (step.fees[position[rank]].dead) {
                require(after.pool=="waste" && after.owner==-1 &&
                        after.cause==key+"/C4/death/"+name(l.owner));
                changed[j]=true;
            }
        } else require((l.pool=="free" || l.pool=="waste") && l.owner==-1);
    }
    require(std::find(held.begin(),held.end(),false)==held.end());
    std::size_t born=0;
    for (const auto& q:step.batch.claims) {
        const auto rank=detail::rankOf(s.nodes,q.actor);
        const auto i=position[rank];
        const auto& parent=s.nodes[rank];
        const auto& choice=step.choices[i];
        require(!acted[rank] && !step.fees[i].dead && !choice.sleep && choice.kind==q.kind);
        acted[rank]=true;
        if (q.kind!="bind" && q.kind!="recycle") {
            require(q.kind=="light" || q.kind=="chemical" || q.kind=="exchange");
            continue;
        }
        require(q.lot>=0 && q.lot<s.config.capacity && q.lot==choice.lot && !changed[q.lot]);
        const auto& lot=s.lots[q.lot];
        const auto& after=pay.lots[q.lot];
        require(q.cause==lot.cause && q.operationId==key+"/C20/"+name(q.actor) &&
                after.cause==q.operationId);
        changed[q.lot]=true;
        if (q.kind=="recycle") {
            require(lot.pool=="waste" && after.pool=="free" && after.owner==-1);
            continue;
        }
        require(lot.pool=="free" && after.pool=="bound" && after.owner==q.to &&
                q.to==choice.to && q.to==childId(s,static_cast<I>(rank)) &&
                parent.energy_J-step.fees[i].paid_J>=20 && born<step.births.size());
        const auto& b=step.births[born++];
        require(b.id==q.to && b.parent==parent.id && b.founder==parent.founder &&
                b.depth==parent.depth+1 && b.born==s.index && detail::valid(b.bits));
        next.push_back(Node{b.id,b.parent,b.founder,b.depth,b.born,14,false,b.bits});
    }
    require(born==step.births.size() && next.size()==pay.accounts.size());
    for (std::size_t j=0;j<s.lots.size();++j) {
        const auto& a=s.lots[j];
        const auto& z=pay.lots[j];
        require(changed[j] || (a.owner==z.owner && a.pool==z.pool && a.cause==z.cause));
    }
    std::sort(next.begin(),next.end(),[](const Node& a,const Node& b){return a.id<b.id;});
    for (std::size_t j=0;j<next.size();++j) {
        const auto& account=pay.accounts[j];
        require(account.id==next[j].id && account.energy_J>=0 && account.energy_J<=100 &&
                (next[j].born!=s.index || account.energy_J==14));
        next[j].energy_J=account.energy_J;
    }
    return next;
}
} // namespace aiverse::genesis::core20::population
