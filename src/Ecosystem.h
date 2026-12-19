#pragma once
// GENESIS ecosystem runtime: one ECS component per ecosystem, advanced one
// window per call. Ported from the Core 2.1 population owners (C2, C4, C5,
// C10, C12, C14, C15, C17, C19, C20, C24 at 6cfd16a2) without the climate
// stress schedule (C24 climate) and without the chemical energy source.
//
// The model is an exact integer energy and matter ledger:
//   * two founders (ids 0 and 1) start with 50 J each, one body lot each;
//   * every window the sun offers light from a finite reserve, split over
//     two patches; unused light becomes spill, spent energy becomes heat;
//   * individuals pay upkeep, request light packets (10 J gross, 8 J net),
//     may sleep under shortage, accumulate damage, reproduce into a free
//     body lot and pass on three heritable bits (bias, share, tag);
//   * a dead body becomes waste and is released for reuse one window later.
// Invariant after every window:
//   heat + spill + sum(energy) == light supplied + 100, and with a finite
//   reserve also solar reserve + supplied == solar_J.
#include "Genome.h"
#include "engine/core/ECS.h"
#include "engine/data/Sha256.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// GPU-TWIN: exempt — bounded serial admission and one ECS transaction per window.
namespace aiverse::genesis::ecosystem {

// biome: the year of one biome (Config::year), set by the ecosystem method's `biome`.
enum class Light { flat, pulse, season, combined, biome };

struct Mechanisms {
    bool metabolism=true;   // upkeep depends on the bias bit
    bool mutation=true;     // child bits flip with probability 32/256 each
    bool competition=true;  // patch-local light, routing tariff, multi-packet demand
    bool reproduction=true; // birth price depends on bias+share, hashed priority
    bool lifecycle=true;    // damage, sleep under shortage
    // Off by default so Core 2.1 parity holds; the plugin method turns both on.
    bool genome=false;      // eight heritable genes set costs, intake and risks
    bool mortality=false;   // 100 damage points kill (needs lifecycle)
};

struct Config {
    std::string seed="genesis";
    I capacity=16;         // body lots, the hard population limit
    I windows=2048;        // windows a run may take
    I solar_J=81920;       // finite light reserve (ignored when renewable)
    bool renewable=false;  // a steady star: the offer never depletes a reserve
    I peak_J=80;           // light dose of a lit pulse window
    Light light=Light::pulse;
    Mechanisms enabled{};
    Planet planet{};       // gravity and hazard the genome is selected against
    // Ties of the biome (Symbiosis.h), neutral by default so earlier runs stay byte-identical:
    // a body carries parasites for life (its own hashed draw against parasitePermille) and pays
    // parasiteCostPermille more waking upkeep; only pollinationPermille of the light becomes
    // food (the rest is the production that needs pollinators that are gone).
    I parasitePermille=0;
    I parasiteCostPermille=0;
    I pollinationPermille=1000;
    // Fed by another population (FoodWeb.h): the light comes only from what is put in the
    // pantry (State::solar_J, topped up by feed()), never from a star.
    bool fed=false;
    // Light::biome: the light level of each month (80 is the home biome's best month, up to
    // maxLevel for a richer biome visited on migration); the 256-window year is cut into 12 months.
    std::array<I,12> year{};
    // Migration (Light::biome): the windows of the year where the two journeys start (-1: none)
    // and how many windows each takes.
    std::array<I,2> roads{-1,-1};
    I road=0;
    // Waking upkeep against the base 4 J (Biome.h field metabolism per body mass of the niche's
    // plan against the planet's grazer, set by the ecosystem method); 1000 keeps the base.
    I upkeepPermille=1000;
};

struct Bits { int bias=0, share=0, tag=0; };
struct Node {
    I id=-1, parent=-1, founder=-1, depth=0, born=-1, energy_J=0;
    bool sleep=false;
    Bits bits;
    Genome genes{};
};
struct Life { I id=-1, age=0, damage=0, patch=0; };
enum class Pool { free, bound, waste };
struct Lot { I id=-1, owner=-1; Pool pool=Pool::free; };
struct Birth { I id=-1, parent=-1, founder=-1, depth=0, born=-1; Bits bits; Genome genes{}; };

// The ECS component. Nodes and life are parallel and sorted by id.
struct State {
    Config config;
    I index=0, solar_J=0, heat_J=0, spill_J=0, supplied_J=0;
    I births=0, deaths=0, maxDepth=0, coexist=0;
    I eaten=0, eaten_J=0;   // bodies taken by predators (FoodWeb.h) and their energy: out of this ledger
    I fed_J=0;              // fed populations: food put in the pantry so far
    std::vector<Node> nodes;
    std::vector<Life> life;
    std::vector<Lot> lots;
};

struct Row {
    I id=-1, patch=0, damage=0, upkeep_J=4, paid_J=0;
    bool sleep=false, dead=false, moved=false, worn=false;
    I demand=0, light=0, net_J=8, packets=4;
    I debit_J=0, credit_J=0, heat_J=0, close_J=0;
    I threshold_J=45, cost_J=20, child_J=14;
    I lot=-1, child=-1;
    Bits bits;
    Genome genes{};
};

// One proposed window. Nothing here is committed until advance() succeeds.
struct Step {
    I light_J=0;
    std::array<I,2> patches_J{};
    std::vector<Row> rows;
    std::vector<Birth> births;
    std::vector<Lot> lots;
    I solarUsed_J=0, heat_J=0, spill_J=0;
};

inline constexpr I packet_J=10, net_J=8, cap_J=100, maxPackets=4;
inline constexpr I maxLevel=320;   // Light::biome month level, 4x the home's best

inline void ensure(bool ok,const char* why) {
    if (!ok) throw std::invalid_argument(why);
}

// Deterministic per-window, per-actor draw. The seed replaces Core 2.1's
// "C21/<pairId>" prefix, so seed "C21/v19p00" reproduces its draws.
inline std::string key(const State& s,I id,const std::string& label) {
    const std::string text=s.config.seed+"/"+std::to_string(s.index)+"/"+std::to_string(id)+"/"+label;
    const auto digest=data::sha256(text.data(),text.size());
    constexpr char hex[]="0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (auto byte:digest) {
        out.push_back(hex[byte>>4]);
        out.push_back(hex[byte&15]);
    }
    return out;
}
inline int byte(const std::string& h) {
    const auto digit=[](char c) { return c<='9' ? c-'0' : c-'a'+10; };
    return 16*digit(h[0])+digit(h[1]);
}
inline bool binary(const Bits& b) {
    return (b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1);
}
// Byte k (0..31) of a hashed key.
inline int byteAt(const std::string& h,int k) {
    const auto digit=[](char c) { return c<='9' ? c-'0' : c-'a'+10; };
    return 16*digit(h[2*k])+digit(h[2*k+1]);
}
inline bool birthTicket(const State& s,I id) { return key(s,id,"birth")[0]<'8'; }
// Whether a body carries parasites, for its whole life: a draw on the seed and its id alone.
inline bool carrier(const Config& c,I id) {
    if (c.parasitePermille<=0) return false;
    const std::string text=c.seed+"/"+std::to_string(id)+"/parasite";
    const auto d=data::sha256(text.data(),text.size());
    return (I(d[0])*256+I(d[1]))*1000<c.parasitePermille*65536;
}

inline void validate(const Config& c) {
    ensure(!c.seed.empty() && c.seed.size()<=128,"ecosystem seed");
    ensure(c.capacity>=2 && c.capacity<=4096,"ecosystem capacity");
    ensure(c.windows>=1 && c.windows<=1048576,"ecosystem windows");
    ensure(c.peak_J>=packet_J && c.peak_J%packet_J==0 && c.peak_J<=packet_J*maxPackets*c.capacity,
           "ecosystem peak");
    ensure(c.solar_J>=0 && c.solar_J%packet_J==0 &&
           c.solar_J<=std::numeric_limits<I>::max()/4,"ecosystem solar reserve");
    ensure(c.planet.gravity_mg>=100 && c.planet.gravity_mg<=5000,"ecosystem gravity");
    ensure(c.planet.hazard>=0 && c.planet.hazard<=16,"ecosystem hazard");
    ensure(c.parasitePermille>=0 && c.parasitePermille<=1000 && c.parasiteCostPermille>=0 && c.parasiteCostPermille<=1000 &&
           c.pollinationPermille>=0 && c.pollinationPermille<=1000,"ecosystem ties");
    for (I m:c.year) ensure(m>=0 && m<=maxLevel,"ecosystem biome year");
    for (I r:c.roads) ensure(r>=-1 && r<256,"ecosystem roads");
    ensure(c.road>=0 && c.road<=128,"ecosystem road");
    ensure(c.upkeepPermille>=100 && c.upkeepPermille<=10000,"ecosystem upkeep");
    if (c.planet.planned) {
        const auto& e=c.planet.environment;
        ensure(e.temperature_C>=-100 && e.temperature_C<=150 && e.pressure_Pa>=0 && e.pressure_Pa<=10000000 &&
               e.oxygen_permille>=0 && e.oxygen_permille<=1000 && e.light_permille>=0 && e.light_permille<=5000 &&
               e.red_permille>=0 && e.red_permille<=1000 && e.radiation_permille>=0 && e.radiation_permille<=10000 &&
               e.magnetic_permille>=0 && e.magnetic_permille<=2000 && e.ocean_permille>=0 && e.ocean_permille<=1000 &&
               e.rain_mm>=0 && e.rain_mm<=10000 && e.carbon_ppm>=0 && e.carbon_ppm<=1000000 &&
               (e.locked==0 || e.locked==1) && e.edge_nm>=600 && e.edge_nm<=1100,"ecosystem planet");
    }
}

// --- C15 forcing: light offer of one window (scaled by peak_J / 80 J).
inline I dose(const Config& c,I index) {
    const I i=index%256;
    if (c.light==Light::biome) {
        // The year's light is never lost to rounding: whole packets of the running total.
        // Windows on the road find no food.
        auto level=[&](I k) {
            for (I start:c.roads) if (start>=0 && (k-start+256)%256<c.road) return I(0);
            return c.year[std::size_t(k*12/256)];
        };
        I before=0;
        for (I k=0;k<i;++k) before+=level(k);
        const I after=before+level(i);
        return (after*c.peak_J/80/packet_J-before*c.peak_J/80/packet_J)*packet_J;
    }
    constexpr I quarters[]={40,60,40,20};
    const I level=quarters[i/64];
    const bool lit=i%16<8;
    I d=0;
    switch (c.light) {
        case Light::flat: d=40; break;
        case Light::pulse: d=lit ? 80 : 0; break;
        case Light::season: d=level; break;
        case Light::combined: d=lit ? 2*level : 0; break;
        case Light::biome: break;
    }
    return d*c.peak_J/80/packet_J*packet_J;
}

inline State opening(const Config& c) {
    validate(c);
    State s;
    s.config=c;
    s.solar_J=c.solar_J;
    for (I i=0;i<2;++i) {
        s.nodes.push_back({i,-1,i,0,-1,50,false,{},{}});
        s.life.push_back({i,0,0,i});
        if (c.enabled.genome) {
            const auto h=key(s,i,"founder");
            const auto bytes=[&](int k){ return byteAt(h,k); };
            s.nodes.back().genes=c.planet.planned ? plannedFounder(bytes) : founder(bytes);
        }
    }
    for (I i=0;i<c.capacity;++i)
        s.lots.push_back({i,i<2 ? i : -1,i<2 ? Pool::bound : Pool::free});
    return s;
}

inline I total(const State& s) {
    I energy=s.heat_J+s.spill_J+s.eaten_J;
    for (const auto& n:s.nodes) energy+=n.energy_J;
    return energy;
}

inline void check(const State& s) {
    validate(s.config);
    const I cap=s.config.capacity;
    ensure(s.index>=0 && s.index<=s.config.windows && s.lots.size()==std::size_t(cap) &&
           s.nodes.size()==s.life.size() && s.nodes.size()<=s.lots.size() &&
           s.births+2-s.deaths==I(s.nodes.size()) && s.solar_J>=0 &&
           (s.config.fed || s.solar_J<=s.config.solar_J) && s.heat_J>=0 && s.spill_J>=0 && s.supplied_J>=0 &&
           s.eaten>=0 && s.eaten<=s.deaths && s.eaten_J>=0 && s.fed_J>=0 &&
           (s.config.fed ? s.solar_J+s.supplied_J==s.fed_J :
            s.config.renewable || s.solar_J+s.supplied_J==s.config.solar_J),"ecosystem history");
    std::vector<I> owned(s.nodes.size(),0);
    for (I j=0;j<cap;++j) {
        const auto& l=s.lots[j];
        ensure(l.id==j && (l.pool==Pool::bound) == (l.owner>=0),"ecosystem lot");
        if (l.pool!=Pool::bound) continue;
        const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),l.owner,
                                       [](const Node& n,I id){ return n.id<id; });
        ensure(it!=s.nodes.end() && it->id==l.owner,"ecosystem lot owner");
        ++owned[std::size_t(it-s.nodes.begin())];
    }
    I prev=-1;
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& n=s.nodes[j];
        const auto& a=s.life[j];
        ensure(n.id>prev && owned[j]==1 && n.energy_J>=0 && n.energy_J<=cap_J && binary(n.bits) && valid(n.genes) &&
               n.id==a.id && a.age==s.index-n.born-1 && a.damage>=0 && a.damage<=100 &&
               (a.patch==0 || a.patch==1) && n.founder>=0 && n.founder<2 &&
               n.depth<=s.maxDepth,"ecosystem node");
        prev=n.id;
    }
    ensure(total(s)==s.supplied_J+2*50,"ecosystem energy balance");
}

namespace detail {
// C10 demand under competition: light packets an actor asks for.
inline I demand(I reserve,int bias,I localLight) {
    const I budget=2+2*bias+(reserve<25 ? 4 : 0);
    return std::min({localLight/packet_J,maxPackets,(cap_J-reserve)/net_J,
                     budget/(packet_J-net_J)});
}
struct Bid { I patch, demand, room, rank, light=0, net=net_J; };
// C7 allocation: one packet at a time to the least served, then lowest rank.
inline void distribute(std::vector<Bid>& bids,std::array<I,2> light) {
    for (;;) {
        Bid* chosen=nullptr;
        for (auto& b:bids) {
            if (b.light>=b.demand || b.room<b.net || !light[b.patch]) continue;
            if (!chosen || std::pair{b.light,b.rank}<std::pair{chosen->light,chosen->rank})
                chosen=&b;
        }
        if (!chosen) return;
        --light[chosen->patch];
        ++chosen->light;
        chosen->room-=chosen->net;
    }
}
inline std::vector<std::size_t> ranked(const State& s,const Step& t,const char* label,
                                       const std::vector<std::size_t>& who,
                                       const std::vector<I>* bucket=nullptr) {
    std::vector<std::pair<std::string,std::size_t>> tickets;
    tickets.reserve(who.size());
    // An optional priority bucket (keen senses) sorts ahead of the hashed ticket.
    for (auto i:who)
        tickets.emplace_back((bucket ? std::string(1,char('a'+(*bucket)[i])) : std::string())+
                             key(s,t.rows[i].id,label),i);
    std::sort(tickets.begin(),tickets.end());
    std::vector<std::size_t> out;
    out.reserve(who.size());
    for (const auto& [k,i]:tickets) out.push_back(i);
    return out;
}
} // namespace detail

// Build the transaction for window s.index. Pure: reads s only.
inline Step propose(const State& s) {
    const auto& c=s.config;
    const auto& on=c.enabled;
    ensure(s.index<c.windows,"ecosystem windows exhausted");
    Step t;
    t.lots=s.lots;
    const std::size_t count=s.nodes.size();
    for (std::size_t j=0;j<count;++j) {
        Row r;
        r.id=s.life[j].id;
        r.patch=s.life[j].patch;
        r.damage=s.life[j].damage;
        r.sleep=s.nodes[j].sleep;
        t.rows.push_back(r);
    }
    // C15 offer and C14 patch split (no climate stress: an even split).
    // A fed population eats from its pantry, day or night, up to peak_J a window.
    t.light_J=c.fed ? std::min(s.solar_J/packet_J*packet_J,c.peak_J) :
              c.renewable ? dose(c,s.index) : std::min(s.solar_J/packet_J*packet_J,dose(c,s.index));
    // Without its pollinators the land makes less food: whole packets only.
    if (c.pollinationPermille<1000) t.light_J=t.light_J*c.pollinationPermille/1000/packet_J*packet_J;
    const I second=t.light_J/packet_J/2;
    t.patches_J={t.light_J-packet_J*second,packet_J*second};
    // Genome worlds: the bright side alternates every 128 windows (7/8 vs 1/8),
    // so legs pay off by following the light.
    std::vector<Traits> traitsOf;
    std::vector<std::string> fate;
    if (on.genome) {
        const I packets=t.light_J/packet_J, bright=packets-packets/8;
        const bool flip=s.index/128%2;
        t.patches_J={packet_J*(flip ? packets-bright : bright),packet_J*(flip ? bright : packets-bright)};
        for (std::size_t j=0;j<count;++j) {
            traitsOf.push_back(traits(s.nodes[j].genes,c.planet));
            fate.push_back(key(s,t.rows[j].id,"fate"));
        }
        std::array<I,2> occupants{};
        for (const auto& r:t.rows) ++occupants[r.patch];
        for (std::size_t j=0;j<count;++j) {
            auto& r=t.rows[j];
            if (s.nodes[j].sleep || !on.competition) continue; // pooled light: no reason to walk
            const int here=int(r.patch), there=1-here;
            // Walk if the other side offers more light per head, as legs allow.
            if (t.patches_J[there]*occupants[here]>t.patches_J[here]*(occupants[there]+1) &&
                byteAt(fate[j],2)<traitsOf[j].move) {
                --occupants[here];
                ++occupants[there];
                r.patch=there;
                r.moved=true;
            }
        }
    }
    // Transport: under competition light flows to the only occupied patch at a 10 J tariff.
    if (on.competition) {
        unsigned occupied=0;
        for (const auto& r:t.rows) occupied|=1u<<r.patch;
        if (occupied==1 || occupied==2) {
            const int src=occupied==1 ? 1 : 0;
            const I movable=t.patches_J[src]/packet_J*packet_J;
            if (movable>packet_J) {
                t.patches_J[src]-=movable-packet_J;
                t.patches_J[1-src]+=movable-packet_J;
            }
        }
    }
    const bool shortage=on.lifecycle && t.light_J<packet_J;
    for (std::size_t j=0;j<count;++j) {
        const auto& n=s.nodes[j];
        auto& r=t.rows[j];
        // Damage: one point per waking window, no free repair.
        r.damage=on.lifecycle ? std::min<I>(100,r.damage+I(!n.sleep)) : 0;
        if (on.genome && on.lifecycle && !n.sleep)
            r.damage=std::min<I>(100,r.damage+charge(traitsOf[j].hazard_u,byteAt(fate[j],1)));
        // Mortality: a worn-out body dies and its energy becomes heat.
        r.worn=on.mortality && on.lifecycle && r.damage>=100;
        // Survival: sleep when no light comes and the body is weak.
        r.sleep=shortage && (n.energy_J<=8 || r.damage>=50);
        if (on.genome) r.sleep=shortage; // genome bodies go dormant whenever it is dark
        // Metabolism and maintenance: waking or falling asleep costs 1 J extra.
        r.upkeep_J=r.sleep ? 1 : 4-(on.metabolism ? n.bits.bias : 0);
        if (!r.sleep && c.upkeepPermille!=1000) r.upkeep_J=std::max<I>(1,(r.upkeep_J*c.upkeepPermille+500)/1000);
        if (on.genome) {
            const auto& g=traitsOf[j];
            if (!r.sleep) r.upkeep_J+=charge(g.upkeep_u,byteAt(fate[j],0));
            r.net_J=g.net_J;
            r.packets=g.packets;
        }
        // Parasites: an infected waking body feeds them a share of its upkeep (to heat).
        if (!r.sleep && c.parasiteCostPermille>0 && carrier(c,r.id))
            r.upkeep_J+=charge(r.upkeep_J*c.parasiteCostPermille*256/1000,byteAt(key(s,r.id,"parasite"),0));
        const I due=r.upkeep_J+I(n.sleep!=r.sleep)+I(r.moved);
        r.paid_J=r.worn ? n.energy_J : std::min(n.energy_J,due);
        r.dead=r.worn || n.energy_J<due;
        // Demand.
        if (r.dead || r.sleep) r.demand=0;
        else if (!on.competition) r.demand=1;
        else if (on.genome) // the body, not a routing budget, limits intake
            r.demand=std::min({t.patches_J[r.patch]/packet_J,r.packets,
                               (cap_J-n.energy_J+r.paid_J)/r.net_J});
        else r.demand=detail::demand(n.energy_J-r.paid_J,n.bits.bias,t.patches_J[r.patch]);
        // C19 price of one body lot.
        const I complexity=on.reproduction ? n.bits.bias+n.bits.share : 0;
        r.cost_J=20+complexity;
        r.threshold_J=45+complexity;
        r.child_J=14;
        if (on.genome) {
            const auto& g=traitsOf[j];
            r.cost_J=g.cost_J+complexity;
            r.threshold_J=g.threshold_J+complexity;
            r.child_J=g.child_J;
        }
    }
    // Allocation.
    {
        std::array<I,2> light{t.light_J/packet_J,0};
        if (on.competition) light={t.patches_J[0]/packet_J,t.patches_J[1]/packet_J};
        std::vector<detail::Bid> bids;
        bids.reserve(count);
        for (std::size_t j=0;j<count;++j) {
            const auto& r=t.rows[j];
            bids.push_back({on.competition ? r.patch : 0,r.demand,
                            cap_J-s.nodes[j].energy_J+r.paid_J,r.id,0,r.net_J});
        }
        if (on.competition) {
            std::vector<std::size_t> all(count);
            for (std::size_t j=0;j<count;++j) all[j]=j;
            std::vector<I> keen;
            for (const auto& g:traitsOf) keen.push_back(g.rank);
            const auto order=detail::ranked(s,t,"allocation",all,on.genome ? &keen : nullptr);
            for (std::size_t k=0;k<order.size();++k) bids[order[k]].rank=I(k);
        }
        detail::distribute(bids,light);
        for (std::size_t j=0;j<count;++j) t.rows[j].light=bids[j].light;
    }
    // C20 reproduction: the opening balance alone funds a birth.
    {
        std::vector<std::size_t> want;
        for (std::size_t j=0;j<count;++j) {
            const auto& n=s.nodes[j];
            const auto& r=t.rows[j];
            if (r.dead || r.sleep || n.energy_J<r.threshold_J || n.energy_J-r.paid_J<r.cost_J)
                continue;
            if (birthTicket(s,n.id)) want.push_back(j);
        }
        if (on.reproduction) want=detail::ranked(s,t,"birth",want);
        std::vector<I> freeLots;
        for (const auto& l:s.lots) if (l.pool==Pool::free) freeLots.push_back(l.id);
        const I first=2+c.capacity*s.index;
        for (std::size_t k=0;k<std::min(freeLots.size(),want.size());++k) {
            auto& r=t.rows[want[k]];
            r.lot=freeLots[k];
            r.child=first+I(want[k]);
        }
    }
    // C5 inheritance and ancestry.
    for (std::size_t j=0;j<count;++j) {
        auto& r=t.rows[j];
        if (r.child<0) continue;
        const auto& n=s.nodes[j];
        r.bits=n.bits;
        if (on.mutation) {
            r.bits.bias^=byte(key(s,r.id,"bias"))<32;
            r.bits.share^=byte(key(s,r.id,"share"))<32;
            r.bits.tag^=byte(key(s,r.id,"tag"))<32;
        }
        r.genes=n.genes;
        if (on.genome && on.mutation) {
            const auto h=key(s,r.id,"genome");
            r.genes=mutate(n.genes,[&](int k){ return byteAt(h,k); });
        }
        t.births.push_back({r.child,n.id,n.founder,n.depth+1,s.index,r.bits,r.genes});
    }
    // C4 ledger.
    for (std::size_t j=0;j<count;++j) {
        auto& r=t.rows[j];
        const auto& n=s.nodes[j];
        const bool birth=r.child>=0;
        r.credit_J=r.net_J*r.light;
        r.debit_J=r.paid_J+(birth ? r.cost_J : 0);
        r.close_J=n.energy_J-r.debit_J+r.credit_J;
        r.heat_J=r.paid_J+(packet_J-r.net_J)*r.light+(birth ? r.cost_J-r.child_J : 0);
        t.solarUsed_J+=packet_J*r.light;
        t.heat_J+=r.heat_J;
        ensure(r.close_J>=0 && r.close_J<=cap_J && (!r.dead || r.close_J==0),"ecosystem receipt");
    }
    t.spill_J=t.light_J-t.solarUsed_J;
    // C12 lots: deaths become waste, last window's waste is released, births bind.
    for (auto& l:t.lots) {
        if (l.pool==Pool::waste) l={l.id,-1,Pool::free};
        else if (l.pool==Pool::bound) {
            const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),l.owner,
                                           [](const Node& n,I id){ return n.id<id; });
            if (t.rows[std::size_t(it-s.nodes.begin())].dead) l={l.id,-1,Pool::waste};
        }
    }
    for (const auto& r:t.rows)
        if (r.child>=0) {
            ensure(s.lots[r.lot].pool==Pool::free && t.lots[r.lot].pool==Pool::free,"ecosystem lot reuse");
            t.lots[r.lot]={r.lot,r.child,Pool::bound};
        }
    return t;
}

// Apply a proposed step. Returns the closing state; s is unchanged.
inline State advance(const State& s,const Step& t) {
    ensure(t.rows.size()==s.nodes.size() && t.lots.size()==s.lots.size(),"ecosystem coverage");
    State next=s;
    next.nodes.clear();
    next.life.clear();
    next.lots=t.lots;
    I deaths=0;
    for (std::size_t j=0;j<t.rows.size();++j) {
        const auto& r=t.rows[j];
        if (r.dead) { ++deaths; continue; }
        auto n=s.nodes[j];
        n.energy_J=r.close_J;
        n.sleep=r.sleep;
        next.nodes.push_back(n);
        next.life.push_back({n.id,s.life[j].age+1,r.damage,r.patch});
    }
    std::size_t b=0;
    for (const auto& r:t.rows) {
        if (r.child<0) continue;
        const auto& child=t.births[b++];
        next.nodes.push_back({child.id,child.parent,child.founder,child.depth,child.born,
                              r.child_J,false,child.bits,child.genes});
        next.life.push_back({child.id,0,0,r.patch});
        next.maxDepth=std::max(next.maxDepth,child.depth);
    }
    ++next.index;
    next.births+=I(b);
    next.deaths+=deaths;
    if (!s.config.renewable || s.config.fed) next.solar_J-=t.light_J;
    next.supplied_J+=t.light_J;
    next.spill_J+=t.spill_J;
    next.heat_J+=t.heat_J;
    bool line[2]{};
    for (const auto& n:next.nodes) line[n.founder]=true;
    next.coexist+=line[0] && line[1];
    check(next);
    return next;
}

// A predator takes the body `id` (FoodWeb.h): it leaves this ledger with its energy, its lot
// becomes waste like any dead body. Returns the energy taken.
inline I take(State& s,I id) {
    const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),id,[](const Node& n,I x){ return n.id<x; });
    ensure(it!=s.nodes.end() && it->id==id,"ecosystem prey");
    const auto j=std::size_t(it-s.nodes.begin());
    const I e=it->energy_J;
    for (auto& l:s.lots) if (l.pool==Pool::bound && l.owner==id) l={l.id,-1,Pool::waste};
    s.nodes.erase(s.nodes.begin()+std::ptrdiff_t(j));
    s.life.erase(s.life.begin()+std::ptrdiff_t(j));
    ++s.deaths; ++s.eaten;
    s.eaten_J+=e;
    check(s);
    return e;
}
// Food for a fed population: whole packets go to its pantry.
inline void feed(State& s,I joules) {
    ensure(s.config.fed && joules>=0 && joules%packet_J==0,"ecosystem feed");
    s.solar_J+=joules;
    s.fed_J+=joules;
}

// The ECS system: advance one ecosystem entity by one window, atomically.
inline Step commit(World& w,Entity e) {
    ensure(w.has<State>(e),"ecosystem entity");
    auto& s=w.get<State>(e);
    auto t=propose(s);
    auto next=advance(s,t);
    s=std::move(next);
    return t;
}

// Advance every ecosystem entity that has windows left.
inline void tick(World& w) {
    w.each<State>([](Entity,State& s) {
        if (s.index>=s.config.windows) return;
        auto t=propose(s);
        s=advance(s,t);
    });
}
} // namespace aiverse::genesis::ecosystem
