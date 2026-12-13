#pragma once
#include "Core20Types.h"
#include <map>
#include <set>

// GPU-TWIN: exempt — bounded read-only diagnostics of accepted receipts.
namespace aiverse::genesis::core20::selection {
inline void require(bool condition) {
    if (!condition) throw std::invalid_argument("core20/1 selection receipt");
}

struct Shift {
    I before{}, after{}, weighted{}, change{};
    // Common denominator N*D, zero means unknown.
    I representation{}, transmission{}, denominator{};
};
struct Observation {
    std::string run;
    I index{}, horizon{}, start{}, alive{}, births{}, deaths{}, reused{}, released{};
    I maxDepth{}, liveDepth{-1}, coexist{};
    std::array<I,2> count{}, active{};
    bool different{}, freeLot{}, ready{};
    std::array<Shift,3> shifts{}; // bias, share, tag
};
struct Summary {
    std::string run;
    I windows{}, horizon{}, maxDepth{}, liveDepth{-1}, alive{}, births{}, deaths{};
    I reused{}, released{}, coexist{}, tail{}, activeTail{}, differentTail{};
    I extinctAt{-1}, lastBirths{}, lastDeaths{}, lastReused{}, opportunities{};
    std::array<I,2> loss{-1,-1};
    std::array<std::array<I,3>,16> recent{};
    bool complete() const { return windows>0 && windows==horizon; }
    bool stable() const { require(complete() && windows>=16); return tail>=16; }
};

inline std::array<int,3> values(const Bits& b) {
    require((b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1));
    return {b.bias,b.share,b.tag};
}

inline Observation observe(const State& before, const Step& step, const State& after) {
    Observation o;
    o.run=runId(before.config);
    o.index=before.index;
    o.horizon=before.config.windows;
    const I cap=before.config.capacity;
    require(cap>=2 && cap<=128 && o.index>=0 && o.index<o.horizon && o.horizon<=16384 &&
            after.index==o.index+1 && runId(after.config)==o.run && before.maxDepth>=0 &&
            before.maxDepth<=o.index && before.coexist>=0 && before.coexist<=o.index);
    using Index=std::map<I,const Node*>;
    auto members=[&](const State& s) {
        Index m;
        require(s.lots.size()==static_cast<size_t>(cap) && s.nodes.size()<=s.lots.size());
        for (const auto& n:s.nodes) {
            require(n.id>=0 && n.founder>=0 && n.founder<2 && n.depth>=0 && n.depth<=s.index &&
                    n.energy_J>=0 && n.energy_J<=100 && m.emplace(n.id,&n).second);
            values(n.bits);
            if (n.id<2) require(n.id==n.founder && n.parent==-1 && n.born==-1 && n.depth==0);
            else require(n.born>=0 && n.born<s.index && n.depth>0 && n.parent>=0);
        }
        std::set<I> owners;
        I i=0;
        for (const auto& l:s.lots) {
            require(l.id==i++);
            if (l.pool=="bound") require(m.contains(l.owner) && owners.insert(l.owner).second);
            else require(l.owner==-1 && (l.pool=="waste" || l.pool=="free"));
        }
        require(m.size()==owners.size());
        return m;
    };
    auto old=members(before), now=members(after);
    o.start=static_cast<I>(old.size());
    o.alive=static_cast<I>(now.size());
    o.maxDepth=before.maxDepth;
    std::map<I,const Birth*> born;
    std::set<I> touched,children;
    for (const auto& b:step.births)
        require(born.emplace(b.id,&b).second && !old.contains(b.id) && now.contains(b.id));
    for (const auto& c:step.batch.claims) {
        if (c.kind!="bind" && c.kind!="recycle") continue;
        require(c.lot>=0 && c.lot<cap && touched.insert(c.lot).second &&
                old.contains(c.actor) && now.contains(c.actor));
        const auto& a=before.lots[c.lot];
        const auto& b=after.lots[c.lot];
        require(c.operationId==prefix(before)+"/C20/"+name(c.actor) && c.cause==a.cause && b.cause==c.operationId && !b.cause.empty());
        if (c.kind=="bind") {
            require(a.pool=="free" && b.pool=="bound" && b.owner==c.to &&
                    born.contains(c.to) && born.at(c.to)->parent==c.actor && children.insert(c.to).second);
            if (a.cause!="opening/m"+std::to_string(c.lot)) {
                require(a.cause.find("/C20/n")!=std::string::npos);
                ++o.reused;
            }
        } else {
            require(a.pool=="waste" && b.pool=="free" && a.cause.find("/C4/death/n")!=std::string::npos);
            ++o.released;
        }
    }
    require(children.size()==born.size());
    for (const auto& a:before.lots) {
        o.freeLot |= a.pool=="free";
        if (touched.contains(a.id)) continue;
        const auto& b=after.lots[a.id];
        if (a.pool=="bound" && !now.contains(a.owner))
            require(b.pool=="waste" && b.cause==prefix(before)+"/C4/death/"+name(a.owner));
        else require(b.pool==a.pool && b.owner==a.owner && b.cause==a.cause);
    }
    for (const auto& n:before.nodes) {
        require(n.depth<=before.maxDepth);
        o.ready |= !n.sleep && n.energy_J>=45;
        for (int j=0;j<3;++j) o.shifts[j].before+=values(n.bits)[j];
        if (!now.contains(n.id)) ++o.deaths;
    }
    std::array<unsigned,2> patterns{};
    for (const auto& n:after.nodes) {
        const bool kid=born.contains(n.id);
        require(old.contains(kid?n.parent:n.id));
        const Node& p=*old.at(kid?n.parent:n.id);
        require(n.founder==p.founder);
        if (kid) {
            const Birth& b=*born.at(n.id);
            const auto rank=std::find_if(before.nodes.begin(),before.nodes.end(),
                [&](const Node& q){return q.id==n.parent;})-before.nodes.begin();
            require(n.id==childId(before,rank) && n.energy_J==14);
            require(b.parent==n.parent && b.founder==n.founder && n.depth==p.depth+1 && b.depth==n.depth &&
                    n.born==o.index && b.born==o.index && !n.sleep && values(b.bits)==values(n.bits));
            ++o.births;
        } else require(n.depth==p.depth && n.born==p.born && n.parent==p.parent && values(n.bits)==values(p.bits));
        ++o.count[n.founder];
        if (!n.sleep) ++o.active[n.founder];
        patterns[n.founder] |= 1u<<(2*n.bits.bias+n.bits.share);
        o.liveDepth=std::max(o.liveDepth,n.depth);
        for (int j=0;j<3;++j) {
            auto& shift=o.shifts[j];
            shift.after+=values(n.bits)[j];
            shift.weighted+=values(p.bits)[j];
        }
    }
    o.maxDepth=std::max(o.maxDepth,o.liveDepth);
    o.coexist=o.count[0]>0 && o.count[1]>0;
    unsigned mask=patterns[0]|patterns[1];
    o.different=o.coexist && (mask&(mask-1));
    require(before.births>=0 && before.births<=o.index*cap && before.deaths>=0 && before.deaths<=2+before.births &&
            after.births==before.births+o.births && after.deaths==before.deaths+o.deaths);
    require(o.maxDepth==after.maxDepth && after.coexist==before.coexist+o.coexist &&
            o.alive==o.start+o.births-o.deaths);
    for (auto& s:o.shifts) {
        s.change=s.after-s.weighted;
        s.representation=o.start*s.weighted-o.alive*s.before;
        s.transmission=o.start*s.change;
        s.denominator=o.start*o.alive;
        require(s.representation+s.transmission==o.start*s.after-o.alive*s.before);
    }
    return o;
}

inline Summary add(const Summary& previous,const Observation& o) {
    Summary s=previous;
    require(o.index==s.windows && o.index>=0 && o.index<o.horizon && o.horizon<=16384);
    if (!s.windows) {
        require(o.start==2);
        s.run=o.run;
        s.horizon=o.horizon;
    } else require(s.run==o.run && s.alive==o.start && s.horizon==o.horizon);
    require(s.maxDepth<=o.maxDepth && o.maxDepth<=s.maxDepth+1);
    auto& last=s.recent[s.windows%16];
    s.lastBirths+=o.births-last[0];
    s.lastDeaths+=o.deaths-last[1];
    s.lastReused+=o.reused-last[2];
    last={o.births,o.deaths,o.reused};
    ++s.windows;
    for (int i=0;i<2;++i) {
        if (s.loss[i]>=0) require(!o.count[i]);
        else if (!o.count[i]) s.loss[i]=s.windows;
    }
    if (!o.alive && s.extinctAt<0) s.extinctAt=s.windows;
    s.alive=o.alive;
    s.liveDepth=o.liveDepth;
    s.maxDepth=o.maxDepth;
    s.births+=o.births;
    s.deaths+=o.deaths;
    s.reused+=o.reused;
    s.released+=o.released;
    s.opportunities+=o.ready && o.freeLot;
    s.coexist+=o.coexist;
    s.tail=o.coexist?s.tail+1:0;
    s.activeTail=o.active[0] && o.active[1]?s.activeTail+1:0;
    s.differentTail=o.different?s.differentTail+1:0;
    return s;
}
} // namespace aiverse::genesis::core20::selection
