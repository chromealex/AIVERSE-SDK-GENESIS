#pragma once
#include "Core20Types.h"
#include <limits>
#include <iterator>
#include <map>
#include <set>
#include <span>

namespace aiverse::genesis::core20::ancestry {

// GPU-TWIN: exempt — scalar validation of one journal reference, no model update.
namespace detail {
inline void require(bool valid, const char* message) {
    if (!valid) throw std::invalid_argument(message);
}
inline bool bitsValid(const Bits& b) {
    return (b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1);
}
inline bool sameBits(const Bits& x, const Bits& y) {
    return x.bias==y.bias && x.share==y.share && x.tag==y.tag;
}
inline I address(I capacity, I index, I rank) {
    require(capacity>=2 && index>=0 && rank>=0 && rank<capacity &&
            index<=(std::numeric_limits<I>::max()-2-rank)/capacity, "birth address");
    return 2+capacity*index+rank;
}
inline bool validOrigin(const Node& n, I index, I capacity) {
    if (n.id<0 || n.founder<0 || n.founder>1 || !bitsValid(n.bits)) return false;
    if (n.id<2) return n.id==n.founder && n.parent==-1 && n.born==-1 && n.depth==0;
    return capacity>=2 && n.parent>=0 && n.parent<n.id && n.born>=0 && n.born<index &&
           (n.parent<2 ? n.parent==n.founder && n.depth==1 : (n.parent-2)/capacity<n.born && n.depth>1) &&
           (n.id-2)/capacity==n.born && n.depth>0 && n.depth<=n.born+1;
}
} // namespace detail

// Candidate only. C17 calls this for accepted bind claims and commits the window.
inline Birth birth(const State& s, const Node& parent, I child, const Bits& bits) {
    using detail::require;
    const auto cap=s.config.capacity;
    require(cap>=2 && s.index>=0 && s.index<s.config.windows &&
            s.nodes.size()<=static_cast<std::uint64_t>(cap), "birth scope");
    require(detail::validOrigin(parent,s.index,cap) && detail::bitsValid(bits), "parent origin or bits");
    const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),parent.id,
        [](const Node& n, I id) { return n.id<id; });
    require(it!=s.nodes.end() && it->id==parent.id && it->founder==parent.founder &&
            it->parent==parent.parent && it->depth==parent.depth && it->born==parent.born &&
            it->energy_J==parent.energy_J && it->sleep==parent.sleep &&
            detail::sameBits(it->bits,parent.bits), "parent absent or changed");
    const auto rank=static_cast<I>(it-s.nodes.begin());
    require(child==detail::address(cap,s.index,rank) && child>parent.id &&
            child>s.nodes.back().id, "invalid child id");
    return Birth{child,parent.id,parent.founder,parent.depth+1,s.index,bits};
}

// C17 is the only committer. These are transient views of accepted journal rows.
struct Link {
    Birth born;
    I lot=-1;
    std::string cause;  // accepted bind operationId
};
struct Window {
    std::string run;
    I index=0;
    std::vector<Link> births;
    std::vector<I> deaths;
};

namespace detail {
inline bool matches(const Node& n, const Birth& b) {
    return n.id==b.id && n.parent==b.parent && n.born==b.born && n.founder==b.founder &&
           n.depth==b.depth && sameBits(n.bits,b.bits);
}
inline std::string bindId(const std::string& run,I i,I parent) {
    return run+"/"+std::to_string(i)+"/C20/"+name(parent);
}
} // namespace detail

// Only publish the returned projection after C17 has committed the same step.
// Payment arithmetic and choice eligibility belong to C4/C2.
inline Window project(const State& s,const Step& t,const std::vector<Node>& closing) {
    using detail::require;
    require(s.index>=0 && s.index<s.config.windows && s.config.capacity>=2 &&
            std::max(s.nodes.size(),closing.size())<=static_cast<std::uint64_t>(s.config.capacity),
            "window bounds");
    Window w{runId(s.config),s.index,{},{}};
    std::map<I,const Node*> live;
    I last=-1;
    for (const auto& n:s.nodes) {
        require(n.id>last && detail::validOrigin(n,s.index,s.config.capacity),"opening node");
        last=n.id;
        live.emplace(n.id,&n);
    }
    std::set<I> paid,dead,awake;
    std::map<I,const Choice*> requested;
    for (const auto& f:t.fees) {
        require(live.count(f.actor) && paid.insert(f.actor).second &&
                (f.dead ? f.paid_J==0 : f.paid_J>0),"fee");
        if (f.dead) dead.insert(f.actor);
    }
    require(paid.size()==live.size(),"fee coverage");
    for (const auto& c:t.choices) {
        require(paid.erase(c.actor)==1,"choice");
        if (!c.sleep && !dead.count(c.actor)) {
            awake.insert(c.actor);
            if (c.kind=="bind") requested.emplace(c.actor,&c);
        }
    }
    require(paid.empty(),"choice coverage");
    w.deaths.assign(dead.begin(),dead.end());
    std::map<I,const Claim*> bind;
    std::set<I> lots;
    for (const auto& c:t.batch.claims) if (c.kind=="bind") {
        require(requested.count(c.actor) && requested.at(c.actor)->to==c.to &&
                requested.at(c.actor)->lot==c.lot && bind.emplace(c.to,&c).second &&
                c.operationId==detail::bindId(w.run,w.index,c.actor) &&
                c.lot>=0 && c.lot<s.config.capacity && lots.insert(c.lot).second &&
                static_cast<std::uint64_t>(c.lot)<s.lots.size() &&
                static_cast<std::uint64_t>(c.lot)<t.payment.lots.size(),"unconfirmed bind");
        const auto& a=s.lots[c.lot];
        const auto& b=t.payment.lots[c.lot];
        require(a.id==c.lot && a.pool=="free" && a.owner==-1 && !a.cause.empty() &&
                a.cause==c.cause && b.id==a.id && b.pool=="bound" && b.owner==c.to &&
                b.cause==c.operationId,"unsettled lot");
    }
    std::map<I,I> accounts;
    for (const auto& a:t.payment.accounts)
        require(accounts.emplace(a.id,a.energy_J).second,"duplicate account");
    std::map<I,const Node*> after;
    last=-1;
    for (const auto& n:closing) {
        require(n.id>last && accounts.count(n.id) && accounts.at(n.id)==n.energy_J &&
                n.energy_J>=0 && n.energy_J<=100,"closing account");
        last=n.id;
        after.emplace(n.id,&n);
    }
    require(accounts.size()==after.size() && after.size()==live.size()-dead.size()+bind.size(),
            "closing size");
    for (const auto& [id,p]:live) {
        if (dead.count(id)) { require(!after.count(id),"resurrection"); continue; }
        require(after.count(id) && detail::matches(*after.at(id),
            Birth{id,p->parent,p->founder,p->depth,p->born,p->bits}) &&
            after.at(id)->sleep==!awake.count(id),"origin changed");
    }
    for (const auto& b:t.births) {
        require(bind.count(b.id) && bind.at(b.id)->actor==b.parent &&
                after.count(b.id) && !after.at(b.id)->sleep,"missing bind");
        const auto& op=*bind.at(b.id);
        const auto expected=birth(s,*live.at(b.parent),b.id,b.bits);
        const auto& child=*after.at(b.id);
        require(detail::matches(child,b) && detail::matches(child,expected) &&
                child.energy_J==14,"unconfirmed child");
        w.births.push_back({b,op.lot,op.operationId});
        bind.erase(b.id);
    }
    require(bind.empty(),"missing birth");
    std::sort(w.births.begin(),w.births.end(),[](const Link& a,const Link& b){
        return a.born.id<b.born.id;
    });
    return w;
}

using Seal=std::array<std::uint8_t,32>;
struct Cursor {
    I next=0;
    Seal seal{};
    bool operator==(const Cursor&) const = default;
};
struct Proof {
    Cursor cursor;
    I peak=0, liveDepth=0, born=0, dead=0, alive=2, coexist=0, extinctAt=-1, reachedAt=-1;
    std::vector<I> chain; // founder through earliest deepest child, ties by ID
    bool operator==(const Proof&) const = default;
};

namespace detail {
// Fixed-width big-endian integers avoid native layout, ABI and endianness dependencies.
inline void append(std::string& text,I v) {
    const auto u=static_cast<std::uint64_t>(v);
    for (int shift=56;shift>=0;shift-=8)
        text.push_back(static_cast<char>((u>>shift)&255));
}
} // namespace detail

// Rebuild only a disposable index over a trusted, complete prefix. No ECS copy.
// A trusted checkpoint is checked at its original boundary before accepting a suffix.
inline Proof prove(const Config& cfg,std::span<const Window> journal,const Cursor* checkpoint=nullptr) {
    using detail::require;
    require(cfg.capacity>=2 && cfg.windows>0 && journal.size()<=static_cast<std::uint64_t>(cfg.windows),
            "journal bounds");
    const auto run=runId(cfg);
    const Birth founders[]={{0,-1,0,0,-1,{}},{1,-1,1,0,-1,{}}};
    std::map<I,const Birth*> index{{0,&founders[0]},{1,&founders[1]}};
    auto live=index;
    Proof out;
    I tip=0;
    out.cursor.seal=hash("core20/1/ancestry/1/"+run);
    if (checkpoint) {
        require(checkpoint->next>=0 && static_cast<std::uint64_t>(checkpoint->next)<=journal.size(),
                "checkpoint outside prefix");
        if (!checkpoint->next) require(*checkpoint==out.cursor,"wrong opening");
    }
    for (const auto& w:journal) {
        require(w.index==out.cursor.next && w.run==run,"wrong scope or journal gap");
        std::string data(reinterpret_cast<const char*>(out.cursor.seal.data()),out.cursor.seal.size());
        detail::append(data,w.index);
        detail::append(data,static_cast<I>(w.deaths.size()));
        std::set<I> dying,used;
        for (I id:w.deaths) {
            require(live.count(id) && (dying.empty() || id>*dying.rbegin()) && dying.insert(id).second,"invalid death");
            detail::append(data,id);
        }
        detail::append(data,static_cast<I>(w.births.size()));
        I prior=-1, rank=0;
        auto it=live.begin();
        for (const auto& link:w.births) {
            const auto& b=link.born;
            require(b.id>prior && b.born==w.index && live.count(b.parent) && !dying.count(b.parent)
                    && !index.count(b.id) && detail::bitsValid(b.bits),"invalid descent");
            const auto& parent=*live.at(b.parent);
            while (it!=live.end() && it->first<b.parent) { ++it; ++rank; }
            require(it!=live.end() && it->first==b.parent,"actor order");
            require(b.id==detail::address(cfg.capacity,w.index,rank) && parent.born<w.index &&
                    b.depth==parent.depth+1 && b.founder==parent.founder &&
                    link.lot>=0 && link.lot<cfg.capacity && used.insert(link.lot).second &&
                    link.cause==detail::bindId(run,w.index,b.parent),"false ancestor or cause");
            prior=b.id;
            index.emplace(b.id,&b);
            if (b.depth>out.peak) { out.peak=b.depth; tip=b.id; }
            if (b.depth>=1000 && out.reachedAt<0) out.reachedAt=w.index+1;
            for (I n:std::array<I,9>{b.id,b.parent,b.founder,b.depth,b.born,link.lot,
                                     b.bits.bias,b.bits.share,b.bits.tag}) detail::append(data,n);
        }
        for (I id:w.deaths) live.erase(id);
        for (const auto& link:w.births) live.emplace(link.born.id,&link.born);
        require(live.size()<=static_cast<std::uint64_t>(cfg.capacity),"capacity");
        out.alive=static_cast<I>(live.size());
        out.born+=static_cast<I>(w.births.size());
        out.dead+=static_cast<I>(w.deaths.size());
        if (!out.alive && out.extinctAt<0) out.extinctAt=w.index+1;
        int roots=0;
        out.liveDepth=-1;
        for (const auto& entry:live) {
            out.liveDepth=std::max(out.liveDepth,entry.second->depth);
            roots|=1<<entry.second->founder;
        }
        out.coexist+=roots==3;
        out.cursor={w.index+1,hash(data)};
        if (checkpoint && checkpoint->next==out.cursor.next)
            require(*checkpoint==out.cursor,"checkpoint mismatch");
    }
    for (I k=tip;k!=-1;k=index.at(k)->parent) out.chain.push_back(k);
    std::reverse(out.chain.begin(),out.chain.end());
    return out;
}

// A prefix anchor alone cannot authenticate a later branch.
inline bool verify(const Config& cfg,std::span<const Window> journal,
                   const Proof& claimed,const Cursor& trustedEnd) {
    if (claimed.cursor!=trustedEnd || trustedEnd.next<0 ||
        static_cast<std::uint64_t>(trustedEnd.next)!=journal.size()) return false;
    return prove(cfg,journal,&trustedEnd)==claimed;
}
} // namespace aiverse::genesis::core20::ancestry
