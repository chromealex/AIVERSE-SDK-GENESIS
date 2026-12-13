#pragma once
#include "Core20Types.h"
#include <bit>
#include <limits>
#include "engine/core/Archive.h"
#include <utility>

// GPU-TWIN: exempt — post-commit scalar telemetry and journal I/O, no simulation.
namespace aiverse::genesis::core20::metrics {
inline constexpr I targetDepth = 1000;

struct Summary {
    I windows=0, events=0, births=0, deaths=0, transitions=0, rejected=0;
    I maxDepth=0, liveDepth=0, alive=2, sleeping=0, extinctAt=-1, reachedAt=-1;
    I releases=0, reuses=0, coexist=0, strategyCount=1, strategyCoexist=0;
    I intervalBegin=0, intervalBirths=0, intervalDeaths=0, intervalEvents=0;
    bool operator==(const Summary&) const = default;
};

namespace detail {
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("core20 metrics: invalid committed prefix");
}
inline I add(I a, I b) {
    check(a>=0 && b>=0 && a<=std::numeric_limits<I>::max()-b);
    return a+b;
}
struct Member {
    I id, parent, founder, depth, born;
    unsigned strategy;
    bool sleep;
};
inline unsigned strategy(const Bits& b) {
    check((b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1));
    return unsigned(b.bias*2+b.share);
}
inline bool same(const Config& a,const Config& b) {
    return a.pairId==b.pairId && a.variant==b.variant && a.capacity==b.capacity &&
        a.windows==b.windows && a.step_s==b.step_s && a.solar_J==b.solar_J && a.chemical_J==b.chemical_J;
}
} // namespace detail

// Only lineage witnesses and lot provenance survive a step. No accounts or proposals.
class Stream {
    Config config_;
    I interval_;
    Summary summary_;
    std::vector<detail::Member> live_;
    // >=0 bound to id, -1 untouched free, -2 waste, -3 recycled free.
    std::vector<I> lots_;

    std::size_t position(I id) const {
        auto it=std::lower_bound(live_.begin(),live_.end(),id,
            [](const auto& a,I i){ return a.id<i; });
        detail::check(it!=live_.end() && it->id==id);
        return static_cast<std::size_t>(it-live_.begin());
    }

public:
    using Digest = std::array<std::uint8_t,32>;
    explicit Stream(const Config& config,I interval=16) : config_(config), interval_(interval) {
        detail::check(config.capacity>=2 && config.capacity<=128 && interval>0 &&
            config.windows>0 && config.windows<=16384 && config.windows*config.capacity<=1048576 &&
            (config.step_s==900 || config.step_s==450) && !config.pairId.empty());
        live_={{0,-1,0,0,-1,0,false},{1,-1,1,0,-1,0,false}};
        lots_.assign(static_cast<std::size_t>(config.capacity),-1);
        lots_[0]=0;
        lots_[1]=1;
    }
    const Summary& summary() const noexcept { return summary_; }
    const Config& config() const noexcept { return config_; }
    I interval() const noexcept { return interval_; }
    bool complete() const noexcept { return summary_.windows==config_.windows; }
    bool intervalEnd() const noexcept {
        return summary_.windows && (complete() || summary_.windows%interval_==0);
    }
    std::size_t retainedBytes() const noexcept {
        return sizeof(*this)+live_.capacity()*sizeof(detail::Member)+lots_.capacity()*sizeof(I)
            +config_.pairId.capacity()+config_.variant.capacity();
    }

    // Persist observer state only. The caller retains the digest beside the C17 cursor.
    std::string save() const {
        auto copy=*this;
        std::string bytes;
        Archive ar(&bytes);
        copy.fields(ar);
        detail::check(ar.ok());
        return bytes;
    }
    static Stream resume(const Config& cfg,I interval,I cursor,const std::string& bytes,
                         const Digest& trusted) {
        detail::check(hash(bytes)==trusted);
        Stream result(cfg,interval);
        Archive ar(bytes);
        result.fields(ar);
        detail::check(ar.ok() && ar.remaining()==0 && cursor>=0 && cursor<=cfg.windows &&
                      result.summary_.windows==cursor && result.save()==bytes);
        return result;
    }

    // Call once after C17 commit. The input state is the closing state.
    Summary observe(const State& closed,const Step& step) {
        using detail::add;
        using detail::check;
        const I i=summary_.windows;
        check(!complete() && detail::same(config_,closed.config) && closed.index==i+1 &&
              closed.nodes.size()<=lots_.size() && closed.lots.size()==lots_.size() &&
              step.fees.size()==live_.size() && step.births.size()<=lots_.size() &&
              step.batch.claims.size()<=live_.size());
        auto s=summary_;
        std::vector<unsigned char> status(live_.size()),used(live_.size());
        I dead=0,transitions=0;
        for (const Fee& fee:step.fees) {
            auto k=position(fee.actor);
            check(!status[k]);
            status[k]=fee.dead ? 2 : 1;
            dead+=fee.dead;
        }
        auto lots=lots_;
        for (I& a:lots)
            if (a>=0 && status[position(a)]==2) a=-2;
        std::vector<const Claim*> bind(live_.size());
        std::vector<const Birth*> births(live_.size());
        I binds=0;
        for (const Claim& c:step.batch.claims) {
            auto k=position(c.actor);
            check(status[k]==1 && !used[k]++);
            if (c.kind=="bind" || c.kind=="recycle") {
                check(c.lot>=0 && c.lot<config_.capacity);
                auto m=static_cast<std::size_t>(c.lot);
                check(lots[m]==lots_[m]);
                if (c.kind=="bind") {
                    check((lots[m]==-1 || lots[m]==-3) &&
                          c.to==2+i*config_.capacity+static_cast<I>(k));
                    if (lots[m]==-3) s.reuses=add(s.reuses,1);
                    lots[m]=c.to;
                    bind[k]=&c;
                    ++binds;
                } else {
                    check(lots[m]==-2);
                    lots[m]=-3;
                    s.releases=add(s.releases,1);
                }
            } else check(c.kind=="exchange" || c.kind=="light" || c.kind=="chemical");
        }
        check(static_cast<I>(step.births.size())==binds &&
              static_cast<I>(closed.nodes.size())==static_cast<I>(live_.size())-dead+binds);
        for (const auto& b:step.births) {
            auto k=position(b.parent);
            const auto& p=live_[k];
            check(bind[k] && !births[k] && b.id==bind[k]->to && b.founder==p.founder &&
                  b.depth==p.depth+1 && b.born==i);
            births[k]=&b;
        }
        for (std::size_t j=0;j<lots.size();++j) {
            const Lot& l=closed.lots[j];
            check(l.id==static_cast<I>(j) && l.owner==(lots[j]<0 ? -1 : lots[j]) &&
                  l.pool==(lots[j]>=0 ? "bound" : lots[j]==-2 ? "waste" : "free"));
        }
        std::vector<detail::Member> next;
        next.reserve(closed.nodes.size());
        s.liveDepth=-1;
        s.sleeping=0;
        unsigned strategies=0,roots=0;
        I verified=0;
        for (const auto& n:closed.nodes) {
            check(n.id>=0 && (next.empty() || next.back().id<n.id));
            unsigned code=detail::strategy(n.bits);
            if (n.born==i) {
                auto k=position(n.parent);
                auto b=births[k];
                check(b && b->id==n.id && b->depth==n.depth && n.founder==b->founder &&
                      !n.sleep && code==detail::strategy(b->bits) && n.bits.tag==b->bits.tag);
                ++verified;
            } else {
                auto k=position(n.id);
                const auto& a=live_[k];
                check(status[k]==1 && a.depth==n.depth && a.founder==n.founder &&
                      a.parent==n.parent && a.born==n.born && a.strategy==code);
                transitions+=a.sleep!=n.sleep;
            }
            next.push_back({n.id,n.parent,n.founder,n.depth,n.born,code,n.sleep});
            s.liveDepth=std::max(s.liveDepth,n.depth);
            s.sleeping+=n.sleep;
            strategies|=1u<<code;
            roots|=1u<<n.founder;
        }
        check(verified==binds);
        s.windows=closed.index;
        s.alive=static_cast<I>(next.size());
        s.strategyCount=std::popcount(strategies);
        s.strategyCoexist+=s.strategyCount>1;
        s.coexist+=roots==3;
        s.maxDepth=std::max(s.maxDepth,s.liveDepth);
        if (!s.alive && s.extinctAt<0) s.extinctAt=s.windows;
        if (s.maxDepth>=targetDepth && s.reachedAt<0) s.reachedAt=s.windows;
        s.births=add(s.births,binds);
        s.deaths=add(s.deaths,dead);
        s.transitions=add(s.transitions,transitions);
        const I events=add(add(dead,transitions),static_cast<I>(step.batch.claims.size()));
        s.events=add(s.events,events);
        s.rejected=add(s.rejected,static_cast<I>(step.batch.rejected.size()));
        if (i%interval_==0) {
            s.intervalBegin=i;
            s.intervalBirths=s.intervalDeaths=s.intervalEvents=0;
        }
        s.intervalBirths=add(s.intervalBirths,binds);
        s.intervalDeaths=add(s.intervalDeaths,dead);
        s.intervalEvents=add(s.intervalEvents,events);
        check(s.births==closed.births && s.deaths==closed.deaths &&
              s.maxDepth==closed.maxDepth && s.coexist==closed.coexist);
        live_.swap(next);
        lots_.swap(lots);
        summary_=s;
        return s;
    }

private:
    void fields(Archive& ar) {
        std::uint32_t tag=0x314d3143;
        auto pair=config_.pairId, variant=config_.variant;
        I capacity=config_.capacity, horizon=config_.windows, step=config_.step_s;
        I solar=config_.solar_J, chemical=config_.chemical_J, interval=interval_;
        ar(tag,pair,variant,capacity,horizon,step,solar,chemical,interval);
        detail::check(ar.ok() && tag==0x314d3143 && pair==config_.pairId && variant==config_.variant &&
            capacity==config_.capacity && horizon==config_.windows && step==config_.step_s &&
            solar==config_.solar_J && chemical==config_.chemical_J && interval==interval_);
        auto& s=summary_;
        ar(s.windows,s.events,s.births,s.deaths,s.transitions,s.rejected,s.maxDepth,s.liveDepth,
           s.alive,s.sleeping,s.extinctAt,s.reachedAt,s.releases,s.reuses,s.coexist,s.strategyCount,
           s.strategyCoexist,s.intervalBegin,s.intervalBirths,s.intervalDeaths,s.intervalEvents);
        detail::check(ar.ok() && s.alive>=0 && s.alive<=capacity && s.births>=0 && s.deaths>=0 &&
                      s.deaths<=detail::add(2,s.births) && s.alive==2+s.births-s.deaths &&
                      s.maxDepth>=0 && s.maxDepth<=s.windows);
        live_.resize(static_cast<std::size_t>(s.alive));
        I last=-1,highest=-1,sleeping=0;
        unsigned strategies=0;
        for (auto& m:live_) {
            std::uint8_t code=static_cast<std::uint8_t>(m.strategy);
            ar(m.id,m.parent,m.founder,m.depth,m.born,code,m.sleep);
            detail::check(ar.ok() && m.id>last && m.depth>=0 && m.depth<=s.maxDepth &&
                          (m.founder==0 || m.founder==1) && code<4 && m.born<s.windows);
            m.strategy=code;
            last=m.id;
            highest=std::max(highest,m.depth);
            sleeping+=m.sleep;
            strategies|=1u<<code;
        }
        detail::check(s.liveDepth==highest && s.sleeping==sleeping &&
                      s.strategyCount==std::popcount(strategies));
        std::vector<bool> seen(live_.size());
        I bound=0;
        for (auto& a:lots_) {
            ar(a);
            detail::check(ar.ok() && a>=-3);
            if (a>=0) {
                auto k=position(a);
                detail::check(!seen[k]);
                seen[k]=true;
                ++bound;
            }
        }
        detail::check(bound==s.alive);
    }
};

struct Fraction {
    I reached=0, complete=0, expected=0;
    bool known() const noexcept { return expected>0 && expected==complete; }
};

// Each planned key belongs to one configuration. A duplicate cannot add a vote.
class Panel {
    Config base_;
    std::vector<std::string> keys_;
    std::vector<bool> used_;
    Fraction counts_;
public:
    explicit Panel(const Config& base,const std::vector<std::string>& keys)
        :base_(base),keys_(keys),used_(keys.size(),false) {
        std::sort(keys_.begin(),keys_.end());
        detail::check(!keys_.empty() && !keys_.front().empty() &&
            std::adjacent_find(keys_.begin(),keys_.end())==keys_.end());
        counts_.expected=static_cast<I>(keys_.size());
    }
    void submit(const Stream& stream) {
        auto cfg=stream.config();
        auto it=std::lower_bound(keys_.begin(),keys_.end(),cfg.pairId);
        detail::check(it!=keys_.end() && *it==cfg.pairId && stream.complete());
        auto k=static_cast<std::size_t>(it-keys_.begin());
        cfg.pairId=base_.pairId;
        detail::check(!used_[k] && detail::same(base_,cfg));
        used_[k]=true;
        ++counts_.complete;
        counts_.reached+=stream.summary().reachedAt>=0;
    }
    Fraction fraction() const noexcept { return counts_; }
};
} // namespace aiverse::genesis::core20::metrics
