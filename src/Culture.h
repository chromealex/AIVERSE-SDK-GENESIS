#pragma once
// GENESIS culture: what the villages of a people (Settlement.h) make, build and do to each other.
//
// Settlement.h lets one people found villages that feed, grow, learn and build huts. This header
// gives those villages a material culture and a history between them, in game time:
//
//   tools      a ladder of techniques, each unlocked by a village's knowledge once the planet
//              allows it: knapped stone (or bone, shell, coral), hafted spears and axes (a shaft of
//              wood or bone), weaving (fibre or kelp), throwing weapons and bows (land only),
//              pottery (clay and a fire), masonry (stone, coral or ice blocks; settled villages),
//              metal (fire in air rich enough to smelt, ore in the stone), the wheel (land, a
//              gravity carts can roll in). A sea people never fires pots; a beaked one never draws a
//              bow; a world without stone never builds walls of it. Tools feed (better hunting,
//              storage against drought) and arm the village.
//   building   workshop, kiln, forge, market, watchtower, stone wall, shrine (a stone circle when
//              the village has food to spare), roads to the villages it trades with; huts turn to
//              stone once the village builds in it
//   trade      villages in reach of each other meet; each makes what its land and tools are good
//              for (food, hides, fish, tools, pots, metal) and sends traders to its partners: food
//              to a hungry partner, tools that raise the partner's hunt, knowledge that catches up
//              the less learned. Every trade warms the two; six trades lay a road, two partners make
//              a market
//   conflict   villages whose territories overlap compete for the same cells; a hungry village
//              envies a fed one; an aggressive people quarrels. Cold ties turn to war: warbands
//              raid (numbers times weapons against numbers times walls), kill, loot food and burn
//              huts; the defender builds a watchtower. War weariness brings peace and a truce, or
//              the weaker village is conquered and pays tribute until it grows strong enough to
//              throw it off
//   player     a gift to a village at war cools its enemy towards the player
//   travellers traders with their goods, carts once the wheel is known, warbands on their way: a
//              pure function of the trips and the time, for a renderer
//
// Model limitations, explicit on purpose: one people (no second species to meet), no diplomacy
// beyond pairs, no individual warriors or traders in the simulation (trips only), goods are a
// game abstraction (one speciality per village), numbers are a game density.
//
// Integer arithmetic with a seeded hash, so every village is the same in both numeric modes.
#include "Valid.h"
#include "Fire.h"
#include "Settlement.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::culture {
using I=std::int64_t;
using settlement::Era;
using settlement::Village;
using bodyplan::Niche;
namespace sdetail=settlement::detail;
namespace dmath=aiverse::genesis::dmath;

enum class Tech : std::uint8_t { knapping, hafting, weaving, ranged, pottery, masonry, metal, wheel };
inline constexpr int techCount=8;
inline const char* name(Tech t) {
    static const char* n[]={"knapping","hafting","weaving","ranged","pottery","masonry","metal","wheel"};
    return n[int(t)];
}
enum class Work : std::uint8_t { workshop, kiln, forge, market, watchtower, wall, shrine, road };
inline const char* name(Work w) {
    static const char* n[]={"workshop","kiln","forge","market","watchtower","wall","shrine","road"};
    return n[int(w)];
}
enum class Good : std::uint8_t { food, hides, fish, tools, pots, metal };
inline const char* name(Good g) {
    static const char* n[]={"food","hides","fish","tools","pots","metal"};
    return n[int(g)];
}
enum class EventKind : std::uint8_t { invented, built, contact, trade, road, tension, war, raid, peace, conquered, freed, retreated };
inline const char* name(EventKind k) {
    static const char* n[]={"invented","built","contact","trade","road","tension","war","raid","peace","conquered","freed","retreated"};
    return n[int(k)];
}
struct Event {
    EventKind kind=EventKind::trade;
    int village=-1, other=-1;         // the acting village and the other one (-1: none)
    I xMm=0, zMm=0;
    I value=0;                        // by kind: tech, work, good, relation, raid won (1) or lost (0), people lost
};

// A point of a route on the ground.
struct Point { I xMm=0, zMm=0; };

// One building of the culture (the huts, fields and hearth stay in Settlement.h).
struct Site {
    Work kind=Work::workshop;
    I xMm=0, zMm=0, yawMilliRad=0;
    I widthMm=0, heightMm=0;
    I toXMm=0, toZMm=0;               // road: the far end
    std::vector<Point> path;          // road: the way from here to the far end, around water
    int other=-1;                     // road: the village at the far end
    I builtMs=0;
};

// What one village knows and makes.
struct Folk {
    std::uint32_t techs=0;            // bit per Tech
    Good speciality=Good::food;
    I importMilli=0;                  // food from outside next step (trade, tools, tribute), people x 1000
    I toolsPermille=0;                // traded tools in use, decays
    I tradeMilli=0;                   // food coming in by trade, people x 1000, fades a fifth a step
    int overlord=-1;                  // paying tribute to this village
    I surplusSteps=0;                 // steps in a row with food to spare
    I warLosses=0;                    // people lost in wars
    std::vector<Site> sites;
    bool knows(Tech t) const { return (techs>>int(t))&1u; }
    int count(Work w) const { int n=0; for (const auto& s:sites) n+=s.kind==w; return n; }
};

// What two villages are to each other.
struct Tie {
    int a=0, b=0;                     // a < b
    bool met=false, war=false, road=false;
    I relation=0;                     // -1000..1000
    I trades=0, raids=0;
    I lastTradeMs=-1;
    std::vector<Point> path;          // the land route from a to b (Culture::route), for the ends below
    I pathFrom[2]={0,0}, pathTo[2]={0,0};
    bool pathSet=false;
    I warSinceMs=0, truceUntilMs=0;
    I peopleAtWar[2]={0,0};           // people of a and b when the war began
    int lastWinner=-1;
};

enum class TripKind : std::uint8_t { trader, cart, warband };
inline const char* name(TripKind k) { static const char* n[]={"trader","cart","warband"}; return n[int(k)]; }
struct Trip {
    TripKind kind=TripKind::trader;
    int from=0, to=0;
    I startMs=0, endMs=0;             // there and (traders) back
    int people=1;
    Good goods=Good::food;
    std::vector<Point> path;          // from `from` to `to` on land, around water (empty: no land way)
};
// A traveller now, for a renderer.
struct Traveller {
    std::uint64_t id=0;
    TripKind kind=TripKind::trader;
    int from=0, to=0;
    float x=0, z=0, yaw=0;
    Good goods=Good::food;
    bool loaded=false;                // carrying goods (traders out), loot (warbands home)
};

struct Config {
    I reachTerritories=4;             // villages meet within this many territory radii (x1.5 with the wheel)
    I tradeEvery=10;                  // steps between trades of a pair
    I raidEvery=6;                    // steps between raids of a war
    I warAt=-500;                     // relation that turns to war
    I truceYearsPermille=1000;        // truce after a peace, years x 1000
    I travelMmS=1400;                 // traders walk at 1.4 m/s (carts 2.2)
};

class Culture {
public:
    Culture()=default;
    Culture(const sapience::Mind& mind,const bodyplan::Environment& env,const settlement::Config& folk,Config cfg,std::uint64_t seed)
        : mind_(mind), cfg_(cfg), folkCfg_(folk), seed_(seed) {
        folkCfg_.stepsPerYear=std::clamp<I>(folkCfg_.stepsPerYear,4,10000);
        folkCfg_.yearMs=std::max<I>(folkCfg_.yearMs,1000);
        const auto f=bodyplan::factors(env);
        const auto& cu=mind_.culture;
        auto has=[&](sapience::Material m) { return std::find(cu.materials.begin(),cu.materials.end(),m)!=cu.materials.end(); };
        using M=sapience::Material;
        const bool land=mind_.body.niche!=Niche::swimmer;
        const bool beak=mind_.hands==sapience::Hands::beak;
        // Fire follows the O2 share of the air, not its partial pressure (Fire.h).
        const bool burns=land && fire::lights(env.oxygen_permille,env.pressure_Pa) && f.productivity>=150 && !beak;
        stoneLike_=has(M::stone) ? M::stone : has(M::coral) ? M::coral : has(M::ice) ? M::ice : M::wood;
        possible_[int(Tech::knapping)]=has(M::stone) || has(M::bone) || has(M::shell) || has(M::coral);
        possible_[int(Tech::hafting)]=possible_[int(Tech::knapping)] && (has(M::wood) || has(M::bone) || has(M::kelp));
        possible_[int(Tech::weaving)]=has(M::fibre) || has(M::kelp);
        possible_[int(Tech::ranged)]=land && !beak && possible_[int(Tech::hafting)] && (has(M::wood) || has(M::fibre));
        possible_[int(Tech::pottery)]=burns && has(M::clay);
        possible_[int(Tech::masonry)]=f.productivity>=350 && (has(M::stone) || has(M::coral) || has(M::ice));
        // Smelting wants a hot charcoal fire: richer air than a camp fire, ore in the rock, a crucible.
        possible_[int(Tech::metal)]=burns && fire::smelts(env.oxygen_permille,env.pressure_Pa) && has(M::stone) && possible_[int(Tech::pottery)];
        possible_[int(Tech::wheel)]=land && f.gravity<=2500 && has(M::wood) && possible_[int(Tech::hafting)];
    }

    bool present() const { return mind_.present; }
    const Config& config() const { return cfg_; }
    const std::vector<Folk>& folk() const { return folk_; }
    const std::vector<Tie>& ties() const { return ties_; }
    const std::vector<Trip>& trips() const { return trips_; }
    bool possible(Tech t) const { return possible_[int(t)]; }
    bool knows(int village,Tech t) const { return village>=0 && village<int(folk_.size()) && folk_[std::size_t(village)].knows(t); }
    // The material huts are built of now (stone once the village builds in it).
    sapience::Material hutMaterial(int village) const {
        return knows(village,Tech::masonry) ? stoneLike_ : mind_.culture.shelterMaterial;
    }
    const Tie* tie(int a,int b) const {
        if (a>b) std::swap(a,b);
        for (const auto& t:ties_) if (t.a==a && t.b==b) return &t;
        return nullptr;
    }
    std::vector<Event> takeEvents() { std::vector<Event> e; e.swap(events_); return e; }

    // Food from outside for a village's next step (Settlement.h Context::imports).
    I imports(const Village& v) const {
        if (v.id<0 || v.id>=int(folk_.size())) return 0;
        return folk_[std::size_t(v.id)].importMilli;
    }

    // Weapons and walls (permille over bare numbers).
    I weapons(int village) const {
        const auto& f=folk_.at(std::size_t(village));
        return 1000+(f.knows(Tech::hafting) ? 150 : 0)+(f.knows(Tech::ranged) ? 300 : 0)+(f.knows(Tech::metal) ? 400 : 0)+
               (f.knows(Tech::wheel) ? 100 : 0)+std::min<I>(f.toolsPermille,200)/2;
    }
    I walls(const Village& v) const {
        const auto& f=folk_.at(std::size_t(v.id));
        return 1000+(v.count(settlement::Build::palisade)>0 ? 300 : 0)+(f.count(Work::wall)>0 ? 600 : 0)+(f.count(Work::watchtower)>0 ? 150 : 0);
    }

    // Advance with the villages to a game time (after Settlements::advance, same cadence).
    void advance(settlement::Settlements& s,const settlement::Context& c,I ms) {
        if (!mind_.present) return;
        const I stepMs=folkCfg_.yearMs/folkCfg_.stepsPerYear;
        while (stepAt_+stepMs<=ms) { stepAt_+=stepMs; step(s,c,stepAt_); }
        trips_.erase(std::remove_if(trips_.begin(),trips_.end(),[&](const Trip& t){ return t.endMs<=ms; }),trips_.end());
    }

    // The player gave a gift at a point: villages at war with the village there cool towards the player.
    void gift(settlement::Settlements& s,I xMm,I zMm) {
        const auto& vs=s.villages();
        int near=-1; I best=I(20000)*20000;
        for (const auto& v:vs) {
            if (v.abandoned) continue;
            const I dx=v.xMm-xMm, dz=v.zMm-zMm, d=dx*dx+dz*dz;
            if (d<=best) { best=d; near=v.id; }
        }
        if (near<0) return;
        for (const auto& t:ties_) {
            if (!t.war || (t.a!=near && t.b!=near)) continue;
            if (auto* o=s.village(t.a==near ? t.b : t.a)) o->trust=std::clamp<I>(o->trust-120,-1000,1000);
        }
    }

    // Travellers on the road now (at most `max`).
    void travellers(const settlement::Settlements& s,I ms,int max,std::vector<Traveller>& out) const {
        const auto& vs=s.villages();
        int n=0;
        for (std::size_t k=0;k<trips_.size() && n<max;++k) {
            const auto& t=trips_[k];
            if (ms<t.startMs || ms>=t.endMs) continue;
            if (t.from>=int(vs.size()) || t.to>=int(vs.size())) continue;
            const auto& a=vs[std::size_t(t.from)];
            const auto& b=vs[std::size_t(t.to)];
            // Out and back; a warband lingers a moment at the far village.
            const I span=std::max<I>(t.endMs-t.startMs,1);
            I u=(ms-t.startMs)*2000/span;                   // 0..2000
            bool out_=u<1000;
            I along=out_ ? u : 2000-u;
            if (t.kind==TripKind::warband) along=std::min<I>(along*12/10,1000);
            const float fa=float(along)*.001f;
            if (t.path.size()<2) continue;     // no way on land
            // Where along the route: its length, then the segment at that distance.
            float len=0;
            for (std::size_t q=1;q<t.path.size();++q)
                len+=std::sqrt(float(t.path[q].xMm-t.path[q-1].xMm)*float(t.path[q].xMm-t.path[q-1].xMm)+
                               float(t.path[q].zMm-t.path[q-1].zMm)*float(t.path[q].zMm-t.path[q-1].zMm))*.001f;
            len=std::max(len,1.f);
            // Stop short of the huts at both ends.
            const float edge=std::min(.45f,20.f/len);
            float at=(edge+(1-2*edge)*fa)*len;
            float ax=float(t.path[0].xMm)*.001f, az=float(t.path[0].zMm)*.001f, dx=1, dz=0;
            for (std::size_t q=1;q<t.path.size();++q) {
                const float x0=float(t.path[q-1].xMm)*.001f, z0=float(t.path[q-1].zMm)*.001f;
                const float x1=float(t.path[q].xMm)*.001f, z1=float(t.path[q].zMm)*.001f;
                const float sl=std::max(std::sqrt((x1-x0)*(x1-x0)+(z1-z0)*(z1-z0)),.01f);
                dx=(x1-x0)/sl; dz=(z1-z0)/sl;
                if (at<=sl || q+1==t.path.size()) { const float u=std::min(at,sl); ax=x0+dx*u; az=z0+dz*u; break; }
                at-=sl;
            }
            const float nx=-dz, nz=dx;
            for (int i=0;i<t.people && n<max;++i) {
                Traveller r;
                r.id=(std::uint64_t(k+1)<<20)|std::uint64_t(i);
                r.kind=t.kind; r.from=t.from; r.to=t.to; r.goods=t.goods;
                r.loaded=t.kind==TripKind::warband ? !out_ : out_;
                // In file, two abreast for a warband.
                const float back=float(t.kind==TripKind::warband ? i/2 : i)*1.6f;
                const float side=t.kind==TripKind::warband ? (float(i%2)-.5f)*1.4f : 0.f;
                const float dir=out_ ? 1.f : -1.f;
                r.x=ax-dx*back*dir+nx*side;
                r.z=az-dz*back*dir+nz*side;
                r.yaw=dmath::atan2(dx*dir,dz*dir);
                out.push_back(r);
                ++n;
            }
        }
    }

    std::uint64_t digest() const {
        std::uint64_t h=0xc017u^seed_;
        auto u=[&](std::uint64_t x) { h=sdetail::mix(h^x)+0x9e3779b97f4a7c15ULL; };
        u(std::uint64_t(stepAt_));
        for (const auto& f:folk_) {
            for (I x:{I(f.techs),I(f.speciality),f.importMilli,f.toolsPermille,f.tradeMilli,I(f.overlord),f.surplusSteps,f.warLosses}) u(std::uint64_t(x));
            for (const auto& s:f.sites) for (I x:{I(s.kind),s.xMm,s.zMm,s.toXMm,s.toZMm,s.builtMs}) u(std::uint64_t(x));
            for (const auto& s:f.sites) for (const auto& p:s.path) { u(std::uint64_t(p.xMm)); u(std::uint64_t(p.zMm)); }
        }
        for (const auto& t:ties_) for (I x:{I(t.a),I(t.b),I(t.met),I(t.war),I(t.road),t.relation,t.trades,t.raids,t.warSinceMs,t.truceUntilMs}) u(std::uint64_t(x));
        for (const auto& t:trips_) for (I x:{I(t.kind),I(t.from),I(t.to),t.startMs,t.endMs,I(t.people),I(t.path.size())}) u(std::uint64_t(x));
        return h;
    }

    std::string describe(const settlement::Settlements& s) const {
        std::string out;
        char line[320];
        for (std::size_t i=0;i<folk_.size() && i<s.villages().size();++i) {
            const auto& f=folk_[i];
            const auto& v=s.villages()[i];
            std::string tech;
            for (int t=0;t<techCount;++t) if (f.knows(Tech(t))) { if (!tech.empty()) tech+=","; tech+=name(Tech(t)); }
            std::string works;
            for (const auto& st:f.sites) { if (!works.empty()) works+=","; works+=name(st.kind); }
            std::snprintf(line,sizeof line,"village %zu%s makes %s; knows %s; built %s%s%s\n",i,v.abandoned ? " (abandoned)" : "",name(f.speciality),
                tech.empty() ? "-" : tech.c_str(),works.empty() ? "-" : works.c_str(),f.overlord>=0 ? "; pays tribute to " : "",
                f.overlord>=0 ? std::to_string(f.overlord).c_str() : "");
            out+=line;
        }
        for (const auto& t:ties_) {
            if (!t.met) continue;
            std::snprintf(line,sizeof line,"tie %d-%d relation=%lld trades=%lld raids=%lld%s%s\n",t.a,t.b,(long long)t.relation,(long long)t.trades,
                (long long)t.raids,t.war ? " war" : "",t.road ? " road" : "");
            out+=line;
        }
        return out;
    }
    // A chronicle line for an event.
    static std::string describe(const Event& e) {
        char line[200];
        switch (e.kind) {
            case EventKind::invented: std::snprintf(line,sizeof line,"Village %d learnt %s",e.village,name(Tech(e.value))); break;
            case EventKind::built: std::snprintf(line,sizeof line,"Village %d built a %s",e.village,name(Work(e.value))); break;
            case EventKind::contact: std::snprintf(line,sizeof line,"Villages %d and %d met",e.village,e.other); break;
            case EventKind::trade: std::snprintf(line,sizeof line,"Village %d traded %s to village %d",e.village,name(Good(e.value)),e.other); break;
            case EventKind::road: std::snprintf(line,sizeof line,"A road joins villages %d and %d",e.village,e.other); break;
            case EventKind::tension: std::snprintf(line,sizeof line,"Villages %d and %d quarrel over the land",e.village,e.other); break;
            case EventKind::war: std::snprintf(line,sizeof line,"Village %d went to war with village %d",e.village,e.other); break;
            case EventKind::raid: std::snprintf(line,sizeof line,"Village %d raided village %d and %s",e.village,e.other,e.value ? "won" : "was driven off"); break;
            case EventKind::peace: std::snprintf(line,sizeof line,"Villages %d and %d made peace",e.village,e.other); break;
            case EventKind::conquered: std::snprintf(line,sizeof line,"Village %d conquered village %d: it pays tribute",e.village,e.other); break;
            case EventKind::freed: std::snprintf(line,sizeof line,"Village %d threw off the rule of village %d",e.village,e.other); break;
            case EventKind::retreated: std::snprintf(line,sizeof line,"Village %d left the land it fought village %d over",e.village,e.other); break;
        }
        return line;
    }

    template<class A> void io(A& a) {
        a("stepAt",stepAt_);
        a.list("folk",folk_,[](A& a,Folk& f) {
            a("techs",f.techs); a("speciality",f.speciality); a("importMilli",f.importMilli); a("toolsPermille",f.toolsPermille); a("tradeMilli",f.tradeMilli); a("overlord",f.overlord); a("surplusSteps",f.surplusSteps); a("warLosses",f.warLosses);
            a.list("sites",f.sites,[](A& a,Site& s) { a("kind",s.kind); a("xMm",s.xMm); a("zMm",s.zMm); a("yawMilliRad",s.yawMilliRad); a("widthMm",s.widthMm); a("heightMm",s.heightMm); a("toXMm",s.toXMm); a("toZMm",s.toZMm); a.list("path",s.path,[](A& a,Point& p) { a("xMm",p.xMm); a("zMm",p.zMm); }); a("other",s.other); a("builtMs",s.builtMs); });
        });
        a.list("ties",ties_,[](A& a,Tie& t) {
            a("a",t.a); a("b",t.b); a("met",t.met); a("war",t.war); a("road",t.road); a("relation",t.relation); a("trades",t.trades); a("raids",t.raids); a("lastTradeMs",t.lastTradeMs); a("warSinceMs",t.warSinceMs); a("truceUntilMs",t.truceUntilMs);
            a("peopleAtWar0",t.peopleAtWar[0]); a("peopleAtWar1",t.peopleAtWar[1]); a("lastWinner",t.lastWinner);
            a.list("path",t.path,[](A& a,Point& p) { a("xMm",p.xMm); a("zMm",p.zMm); }); a("pathFrom0",t.pathFrom[0]); a("pathFrom1",t.pathFrom[1]); a("pathTo0",t.pathTo[0]); a("pathTo1",t.pathTo[1]); a("pathSet",t.pathSet);
        });
        a.list("trips",trips_,[](A& a,Trip& t) { a("kind",t.kind); a("from",t.from); a("to",t.to); a("startMs",t.startMs); a("endMs",t.endMs); a("people",t.people); a("goods",t.goods); a.list("path",t.path,[](A& a,Point& p) { a("xMm",p.xMm); a("zMm",p.zMm); }); });
        a.list("events",events_,[](A& a,Event& e) { a("kind",e.kind); a("village",e.village); a("other",e.other); a("xMm",e.xMm); a("zMm",e.zMm); a("value",e.value); });
    }

    // Whether read state can be used (Valid.h); villages: how many the settlements have, ms: the
    // people's clock.
    bool valid(std::size_t villages,I ms) const {
        namespace v=aiverse::genesis::valid;
        auto path=[](const std::vector<Point>& p) { return valid::all(p,[](const Point& q) { return valid::place(q.xMm,q.zMm); }); };
        if (!v::whole(stepAt_,v::kMs) || (mind_.present && ms-stepAt_>v::kBehindMs) || folk_.size()>villages) return false;
        for (const auto& f:folk_) {
            if (!v::known(f.speciality,int(Good::metal)+1) || !v::indexOrNone(f.overlord,folk_.size())) return false;
            for (I x:{f.importMilli,f.toolsPermille,f.tradeMilli,f.surplusSteps,f.warLosses}) if (!v::whole(x)) return false;
            for (const auto& s:f.sites)
                if (!v::known(s.kind,int(Work::road)+1) || !v::place(s.xMm,s.zMm) || !v::place(s.toXMm,s.toZMm) || !v::whole(s.yawMilliRad) || !v::whole(s.widthMm,v::kFarMm) ||
                    !v::whole(s.heightMm,v::kFarMm) || !v::whole(s.builtMs,v::kMs) || !v::indexOrNone(s.other,folk_.size()) || !path(s.path)) return false;
        }
        for (const auto& t:ties_) {
            if (!v::index(t.a,folk_.size()) || !v::index(t.b,folk_.size()) || t.a>=t.b || !v::indexOrNone(t.lastWinner,folk_.size()) || !v::whole(t.relation,1000)) return false;
            for (I x:{t.trades,t.raids,t.peopleAtWar[0],t.peopleAtWar[1]}) if (x<0 || x>v::kCount) return false;
            for (I x:{t.lastTradeMs,t.warSinceMs,t.truceUntilMs}) if (!v::whole(x,v::kMs)) return false;
            if (!path(t.path) || !v::place(t.pathFrom[0],t.pathFrom[1]) || !v::place(t.pathTo[0],t.pathTo[1])) return false;
        }
        for (const auto& t:trips_)
            if (!v::known(t.kind,int(TripKind::warband)+1) || !v::known(t.goods,int(Good::metal)+1) || !v::index(t.from,folk_.size()) || !v::index(t.to,folk_.size()) ||
                !v::whole(t.startMs,v::kMs) || !v::whole(t.endMs,v::kMs) || !v::whole(t.people,1000000) || !path(t.path)) return false;
        for (const auto& e:events_)
            if (!v::known(e.kind,int(EventKind::retreated)+1) || !v::indexOrNone(e.village,folk_.size()) || !v::indexOrNone(e.other,folk_.size()) ||
                !v::place(e.xMm,e.zMm) || !v::whole(e.value)) return false;
        return true;
    }

private:
    static I threshold(Tech t) { static constexpr I k[]={0,800,2000,3500,5500,8000,12000,15000}; return k[int(t)]; }
    static Era era(Tech t) {
        static constexpr Era e[]={Era::forager,Era::forager,Era::forager,Era::forager,Era::fireKeeper,Era::villager,Era::farmer,Era::farmer};
        return e[int(t)];
    }
    // Food a technique adds, permille of the need: hunting tools, storage against bad years.
    static I yield(Tech t) { static constexpr I y[]={20,60,40,60,60,0,80,40}; return y[int(t)]; }
    static bool storage(Tech t) { return t==Tech::weaving || t==Tech::pottery; }

    I territoryMm() const { return std::clamp<I>(mind_.culture.territoryM*1000/4,60000,400000); }
    I hutWidth() const { return std::max<I>(mind_.culture.shelterWidthMm,1500); }
    I hutRing(int k) const { return hutWidth()*(2+(k/8)*2)+hutWidth()/2; }
    static I dist(const Village& a,const Village& b) {
        const I dx=a.xMm-b.xMm, dz=a.zMm-b.zMm;
        return sdetail::isqrt(dx*dx+dz*dz);
    }
    Tie& tieOf(int a,int b) {
        if (a>b) std::swap(a,b);
        for (auto& t:ties_) if (t.a==a && t.b==b) return t;
        Tie t; t.a=a; t.b=b;
        ties_.push_back(t);
        return ties_.back();
    }
    void push(EventKind k,int v,int o,I x,I z,I value) { events_.push_back({k,v,o,x,z,value}); }

    // Strength in the field: fighters (a quarter of the people) times weapons.
    I strength(const Village& v) const { return std::max<I>(v.people(),1)*weapons(v.id)/4; }

    void step(settlement::Settlements& s,const settlement::Context& c,I ms) {
        const auto& vs=s.villages();
        while (folk_.size()<vs.size()) {
            Folk f;
            // A daughter village takes the tools of its mother.
            const auto& v=vs[folk_.size()];
            if (v.parent>=0 && v.parent<int(folk_.size())) f.techs=folk_[std::size_t(v.parent)].techs;
            folk_.push_back(f);
        }
        const I steps=folkCfg_.stepsPerYear;
        for (auto& f:folk_) {
            f.toolsPermille=f.toolsPermille*(steps*4-1)/(steps*4);   // traded tools wear out in about four years
            f.tradeMilli=f.tradeMilli*4/5;
            f.importMilli=f.tradeMilli;
        }
        for (std::size_t i=0;i<vs.size();++i) if (!vs[i].abandoned) village(s,c,int(i),ms);
        between(s,c,ms);
    }

    // ---------------------------------------------------------------- one village
    void village(settlement::Settlements& s,const settlement::Context& c,int id,I ms) {
        auto& v=*s.village(id);
        auto& f=folk_[std::size_t(id)];
        // ---- techniques: at most one new one a step
        for (int t=0;t<techCount;++t) {
            const Tech tech=Tech(t);
            if (f.knows(tech) || !possible_[t]) continue;
            if (v.knowledge<threshold(tech) || v.era<era(tech)) continue;
            if (tech==Tech::ranged && !f.knows(Tech::hafting)) continue;
            if (tech==Tech::metal && !f.knows(Tech::pottery)) continue;
            f.techs|=1u<<t;
            push(EventKind::invented,id,-1,v.xMm,v.zMm,t);
            break;
        }
        // A workshop teaches: knowledge grows a tenth faster.
        if (f.count(Work::workshop)>0) v.knowledge+=sdetail::isqrt(v.people()*100)*4/folkCfg_.stepsPerYear;
        // ---- food from the tools
        I bonus=0;
        for (int t=0;t<techCount;++t) if (f.knows(Tech(t))) bonus+=yield(Tech(t))*(storage(Tech(t)) ? 1000+c.drought : 1000)/1000;
        bonus+=std::min<I>(f.toolsPermille,200)/4;
        f.importMilli+=v.peopleMilli*bonus/1000;
        // ---- what the village makes
        const auto here=c.cell ? c.cell(v.xMm,v.zMm) : ecology::Cell{};
        const bool wet=c.heightMm && c.heightMm(v.xMm+hutRing(16)*3,v.zMm)<c.waterMm;
        // Each village picks one of the goods it can make (its land's, or its craft's), so that
        // neighbours differ and have something to trade.
        Good can[6]; int n=0;
        can[n++]=wet ? Good::fish : here.g>1200000 ? Good::hides : Good::food;
        if (f.knows(Tech::hafting)) can[n++]=Good::tools;
        if (f.knows(Tech::pottery)) can[n++]=Good::pots;
        if (f.knows(Tech::metal)) can[n++]=Good::metal;
        f.speciality=can[std::size_t(sdetail::below(sdetail::mix(seed_^std::uint64_t(id)*0x77ULL),n))];
        if (v.foodPermille>=1000) ++f.surplusSteps; else f.surplusSteps=0;
        // ---- building: at most one site a step
        auto build=[&](Work w,I r,I a,I width,I height) {
            Site st; st.kind=w; st.builtMs=ms; st.widthMm=width; st.heightMm=height;
            I x,z; sdetail::polar(r,a,x,z);
            st.xMm=v.xMm+x; st.zMm=v.zMm+z; st.yawMilliRad=(a+3142)%6283;
            f.sites.push_back(st);
            push(EventKind::built,id,-1,st.xMm,st.zMm,I(w));
        };
        const int huts=std::max(v.count(settlement::Build::hut),1);
        const I outer=hutRing(huts+7)+4000;    // just outside the huts, inside the fields
        const I a0=I(sdetail::below(sdetail::mix(seed_^std::uint64_t(id)*0x5157ULL),6283));
        const I slot=I(f.sites.size())*6283/7;
        const I tall=std::max<I>(mind_.heightMm,1000);
        bool war=false;
        for (const auto& t:ties_) war|=t.war && (t.a==id || t.b==id);
        int partners=0;
        for (const auto& t:ties_) partners+=(t.a==id || t.b==id) && t.trades>=4;
        if (f.knows(Tech::hafting) && f.count(Work::workshop)==0) build(Work::workshop,outer,a0+slot,hutWidth()*2,tall*12/10);
        else if (f.knows(Tech::pottery) && f.count(Work::kiln)==0) build(Work::kiln,outer,a0+slot,2400,2200);
        else if (f.knows(Tech::metal) && f.count(Work::forge)==0) build(Work::forge,outer,a0+slot,3000,tall*14/10);
        else if (partners>=2 && v.era>=Era::villager && f.count(Work::market)==0) build(Work::market,outer/2,a0+slot,8000,tall*13/10);
        else if (war && v.era>=Era::villager && f.count(Work::watchtower)==0) build(Work::watchtower,hutRing(huts)+3000,a0+slot,2500,tall*4);
        else if ((war || v.threatened) && f.knows(Tech::masonry) && f.count(Work::wall)==0) {
            Site st; st.kind=Work::wall; st.builtMs=ms; st.xMm=v.xMm; st.zMm=v.zMm;
            st.widthMm=(hutRing(huts)+5000)*2; st.heightMm=std::max<I>(tall*16/10,2000);
            f.sites.push_back(st);
            push(EventKind::built,id,-1,st.xMm,st.zMm,I(Work::wall));
        }
        else if (f.knows(Tech::masonry) && f.surplusSteps>=folkCfg_.stepsPerYear/2 && f.count(Work::shrine)==0)
            build(Work::shrine,outer+8000,a0+slot,9000,tall*15/10);
    }

    // ---------------------------------------------------------------- between villages
    void between(settlement::Settlements& s,const settlement::Context& c,I ms) {
        const auto& vs=s.villages();
        const I steps=folkCfg_.stepsPerYear;
        const I T=territoryMm();
        const auto& cu=mind_.culture;
        for (std::size_t i=0;i<vs.size();++i) for (std::size_t j=i+1;j<vs.size();++j) {
            const auto& a=vs[i];
            const auto& b=vs[j];
            if (a.abandoned || b.abandoned) {
                // A village gone ends its war and its tribute.
                for (auto& t:ties_) if (t.a==int(i) && t.b==int(j)) t.war=false;
                if (a.abandoned && folk_[j].overlord==int(i)) folk_[j].overlord=-1;
                if (b.abandoned && folk_[i].overlord==int(j)) folk_[i].overlord=-1;
                continue;
            }
            const bool wheel=folk_[i].knows(Tech::wheel) && folk_[j].knows(Tech::wheel);
            const I reach=T*cfg_.reachTerritories*(wheel ? 3 : 2)/2;
            const I d=dist(a,b);
            if (d>reach) continue;
            auto& t=tieOf(int(i),int(j));
            const auto h=sdetail::mix(seed_^std::uint64_t(i)*0x3c6ef372ULL^std::uint64_t(j)*0xa54ff53aULL^std::uint64_t(ms)*0x9e3779b1ULL);
            if (!t.met) {
                t.met=true;
                const bool kin=a.parent==int(j) || b.parent==int(i) || (a.parent>=0 && a.parent==b.parent);
                t.relation=kin ? 400 : std::clamp<I>((cu.curiosity-cu.aggression-cu.fear/2)/3,-300,300);
                push(EventKind::contact,int(i),int(j),(a.xMm+b.xMm)/2,(a.zMm+b.zMm)/2,t.relation);
            }
            // ---- drift: competition for the land, envy, temper; kinship fades towards neutral
            const I before=t.relation;
            I drift=0;
            if (d<T*2) drift-=(T*2-d)*30/(T*2);                  // territories overlap: up to -30 a step
            const bool aHungry=a.foodPermille<800, bHungry=b.foodPermille<800;
            const bool shared=t.lastTradeMs>=0 && ms-t.lastTradeMs<=folkCfg_.yearMs/steps*cfg_.tradeEvery*2;
            if (aHungry!=bHungry && !shared) drift-=8;    // the fed one does not share
            drift-=cu.aggression/400;
            if (t.relation>0) drift-=1;
            if (folk_[i].overlord==int(j) || folk_[j].overlord==int(i)) drift-=3;   // tribute breeds resentment
            if (t.relation<0 && !t.war) drift+=2;                // grudges fade
            t.relation=std::clamp<I>(t.relation+drift,-1000,1000);
            if (before>-250 && t.relation<=-250) push(EventKind::tension,int(i),int(j),(a.xMm+b.xMm)/2,(a.zMm+b.zMm)/2,t.relation);
            // ---- trade
            const bool vassal=folk_[i].overlord==int(j) || folk_[j].overlord==int(i);
            if (!t.war && t.relation>-300 && a.era>=Era::fireKeeper && b.era>=Era::fireKeeper &&
                (ms/(folkCfg_.yearMs/steps))%cfg_.tradeEvery==I(sdetail::below(h,std::uint64_t(cfg_.tradeEvery)))) {
                // The better fed (or more learned) side sends a trader to the other.
                const bool aSends=a.foodPermille!=b.foodPermille ? a.foodPermille>b.foodPermille : a.knowledge>=b.knowledge;
                trade(s,c,t,aSends ? int(i) : int(j),aSends ? int(j) : int(i),d,ms);
            }
            // ---- tribute: the vassal feeds its overlord
            for (int side=0;side<2;++side) {
                const int va=side ? int(j) : int(i), ov=side ? int(i) : int(j);
                if (folk_[std::size_t(va)].overlord!=ov) continue;
                const I share=vs[std::size_t(va)].peopleMilli*8/100;
                folk_[std::size_t(va)].importMilli-=share;
                folk_[std::size_t(ov)].importMilli+=share;
                // Freed once it is nearly as many as the overlord, or the ties have warmed.
                if (vs[std::size_t(va)].peopleMilli*10>=vs[std::size_t(ov)].peopleMilli*8 || t.relation>=300) {
                    folk_[std::size_t(va)].overlord=-1;
                    push(EventKind::freed,va,ov,vs[std::size_t(va)].xMm,vs[std::size_t(va)].zMm,0);
                    t.relation=std::min<I>(t.relation,-200);
                    t.truceUntilMs=ms+folkCfg_.yearMs/2;
                }
            }
            // ---- war
            if (!t.war && !vassal && t.relation<=cfg_.warAt && ms>=t.truceUntilMs && a.era>=Era::fireKeeper && b.era>=Era::fireKeeper) {
                const I sa=strength(a), sb=strength(b);
                const bool aStarts=sa*walls(b)>=sb*walls(a);
                t.war=true; t.warSinceMs=ms; t.raids=0; t.lastWinner=-1;
                t.peopleAtWar[0]=a.people(); t.peopleAtWar[1]=b.people();
                push(EventKind::war,aStarts ? int(i) : int(j),aStarts ? int(j) : int(i),(a.xMm+b.xMm)/2,(a.zMm+b.zMm)/2,t.relation);
            }
            if (t.war && (ms/(folkCfg_.yearMs/steps))%cfg_.raidEvery==I(sdetail::below(h>>16,std::uint64_t(cfg_.raidEvery)))) raid(s,c,t,d,ms,h);
        }
    }

    // The land route between the two villages of a tie, from a to b: straight when it stays dry,
    // else the shortest way on a coarse grid around the water (A*, 8 neighbours, integer costs),
    // straightened where the ground allows; empty when there is no way on land. Kept until a
    // village moves.
    const std::vector<Point>& route(const settlement::Context& c,Tie& t,const Village& a,const Village& b) const {
        if (t.pathSet && t.pathFrom[0]==a.xMm && t.pathFrom[1]==a.zMm && t.pathTo[0]==b.xMm && t.pathTo[1]==b.zMm) return t.path;
        t.pathSet=true; t.pathFrom[0]=a.xMm; t.pathFrom[1]=a.zMm; t.pathTo[0]=b.xMm; t.pathTo[1]=b.zMm;
        t.path.clear();
        if (!c.heightMm || mind_.body.niche==Niche::swimmer) { t.path={{a.xMm,a.zMm},{b.xMm,b.zMm}}; return t.path; }
        auto wet=[&](I x,I z) { return c.heightMm(x,z)<c.waterMm+300; };
        auto dry=[&](I x0,I z0,I x1,I z1) {
            const I n=std::clamp<I>(sdetail::isqrt((x1-x0)*(x1-x0)+(z1-z0)*(z1-z0))/10000,2,200);   // every 10 m
            for (I k=1;k<n;++k) if (wet(x0+(x1-x0)*k/n,z0+(z1-z0)*k/n)) return false;
            return true;
        };
        if (dry(a.xMm,a.zMm,b.xMm,b.zMm)) { t.path={{a.xMm,a.zMm},{b.xMm,b.zMm}}; return t.path; }
        const I d=std::max<I>(sdetail::isqrt((b.xMm-a.xMm)*(b.xMm-a.xMm)+(b.zMm-a.zMm)*(b.zMm-a.zMm)),1000);
        const I cell=std::max<I>(d/40,15000);
        const I x0=std::min(a.xMm,b.xMm)-d/2-cell, z0=std::min(a.zMm,b.zMm)-d/2-cell;
        const int W=int((std::abs(b.xMm-a.xMm)+d+2*cell)/cell)+1, H=int((std::abs(b.zMm-a.zMm)+d+2*cell)/cell)+1;
        auto cx=[&](int i) { return x0+I(i)*cell; };
        auto cz=[&](int j) { return z0+I(j)*cell; };
        const int si=int((a.xMm-x0+cell/2)/cell), sj=int((a.zMm-z0+cell/2)/cell);
        const int ei=int((b.xMm-x0+cell/2)/cell), ej=int((b.zMm-z0+cell/2)/cell);
        std::vector<std::int8_t> open(std::size_t(W*H),-1);       // -1 unknown, 0 water, 1 land
        auto land=[&](int i,int j) {
            auto& o=open[std::size_t(j*W+i)];
            if (o<0) o=((i==si && j==sj) || (i==ei && j==ej) || !wet(cx(i),cz(j))) ? 1 : 0;
            return o==1;
        };
        std::vector<I> g(std::size_t(W*H),-1);
        std::vector<int> from(std::size_t(W*H),-1);
        std::vector<std::pair<I,int>> heap;                         // (cost + estimate, node), smallest first
        auto est=[&](int i,int j) { const I di=std::abs(i-ei), dj=std::abs(j-ej); return 10*std::max(di,dj)+4*std::min(di,dj); };
        auto cmp=[](const std::pair<I,int>& p,const std::pair<I,int>& q) { return p.first!=q.first ? p.first>q.first : p.second>q.second; };
        const int s0=sj*W+si, e0=ej*W+ei;
        g[std::size_t(s0)]=0; heap.push_back({est(si,sj),s0});
        bool found=false;
        while (!heap.empty()) {
            std::pop_heap(heap.begin(),heap.end(),cmp);
            const auto [f,n]=heap.back(); heap.pop_back();
            if (n==e0) { found=true; break; }
            const int i=n%W, j=n/W;
            if (f-est(i,j)>g[std::size_t(n)]) continue;
            for (int dj=-1;dj<=1;++dj) for (int di=-1;di<=1;++di) {
                if (!di && !dj) continue;
                const int ni=i+di, nj=j+dj;
                if (ni<0 || nj<0 || ni>=W || nj>=H || !land(ni,nj)) continue;
                const I ng=g[std::size_t(n)]+(di && dj ? 14 : 10);
                const int m=nj*W+ni;
                if (g[std::size_t(m)]>=0 && g[std::size_t(m)]<=ng) continue;
                g[std::size_t(m)]=ng; from[std::size_t(m)]=n;
                heap.push_back({ng+est(ni,nj),m}); std::push_heap(heap.begin(),heap.end(),cmp);
            }
        }
        if (!found) return t.path;                                  // no way on land
        std::vector<Point> raw;
        for (int n=e0;n>=0;n=from[std::size_t(n)]) raw.push_back({cx(n%W),cz(n/W)});
        std::reverse(raw.begin(),raw.end());
        raw.front()={a.xMm,a.zMm}; raw.back()={b.xMm,b.zMm};
        // Straighten: from each kept point, jump to the farthest one in dry line of sight.
        t.path.push_back(raw.front());
        for (std::size_t k=0;k+1<raw.size();) {
            std::size_t far=k+1;
            for (std::size_t q=raw.size()-1;q>k+1;--q) if (dry(raw[k].xMm,raw[k].zMm,raw[q].xMm,raw[q].zMm)) { far=q; break; }
            t.path.push_back(raw[far]);
            k=far;
        }
        return t.path;
    }
    // The route of a tie oriented from one of its villages.
    std::vector<Point> routeFrom(const settlement::Context& c,Tie& t,const settlement::Settlements& s,int from) const {
        auto p=route(c,t,s.villages()[std::size_t(t.a)],s.villages()[std::size_t(t.b)]);
        if (from!=t.a) std::reverse(p.begin(),p.end());
        return p;
    }

    void trade(settlement::Settlements& s,const settlement::Context& c,Tie& t,int from,int to,I d,I ms) {
        auto& a=*s.village(from);
        auto& b=*s.village(to);
        auto& fa=folk_[std::size_t(from)];
        auto& fb=folk_[std::size_t(to)];
        Good g=fa.speciality;
        // Food first for a hungry partner.
        if (b.foodPermille<900 && a.foodPermille>=950) g=fa.speciality==Good::fish || fa.speciality==Good::hides ? fa.speciality : Good::food;
        switch (g) {
            case Good::food: case Good::fish: case Good::hides: {
                // A flow that lasts until the next trade (it fades a fifth a step): about a sixth of the
                // partner's need for food over the ten steps, half that for fish or hides; the sender
                // spends a third of it.
                const I amount=std::min<I>(a.peopleMilli,b.peopleMilli)*(g==Good::food ? 30 : 15)/100;
                fb.tradeMilli+=amount; fa.tradeMilli-=amount/3;
                break;
            }
            case Good::tools: fb.toolsPermille=std::min<I>(fb.toolsPermille+60,400); break;
            case Good::pots: fb.toolsPermille=std::min<I>(fb.toolsPermille+40,400); fb.tradeMilli+=b.peopleMilli*5/100; break;
            case Good::metal: fb.toolsPermille=std::min<I>(fb.toolsPermille+100,400); break;
        }
        // Ideas travel with the goods: the less learned side catches up a little, both learn.
        const I ka=a.knowledge, kb=b.knowledge;
        if (ka>kb) b.knowledge+=(ka-kb)/16; else a.knowledge+=(kb-ka)/16;
        a.knowledge+=15; b.knowledge+=15;
        ++t.trades;
        t.lastTradeMs=ms;
        t.relation=std::clamp<I>(t.relation+40,-1000,1000);
        push(EventKind::trade,from,to,a.xMm,a.zMm,I(g));
        // The trip: traders (or a cart once both know the wheel) there and back.
        const bool cart=fa.knows(Tech::wheel) && fb.knows(Tech::wheel);
        const I speed=cart ? cfg_.travelMmS*16/10 : cfg_.travelMmS;
        const I span=std::max<I>(d*2*1000/std::max<I>(speed,1),20000);
        Trip trip{cart ? TripKind::cart : TripKind::trader,from,to,ms,ms+span,cart ? 2 : int(1+t.trades%3),g};
        trip.path=routeFrom(c,t,s,from);
        trips_.push_back(trip);
        if (!t.road && t.trades>=6 && a.era>=Era::villager && b.era>=Era::villager) {
            t.road=true;
            const int lo=std::min(from,to), hi=std::max(from,to);
            const auto& l=*s.village(lo);
            const auto& r=*s.village(hi);
            Site st; st.kind=Work::road; st.builtMs=ms; st.xMm=l.xMm; st.zMm=l.zMm; st.toXMm=r.xMm; st.toZMm=r.zMm; st.other=hi;
            st.path=routeFrom(c,t,s,lo);
            st.widthMm=cart ? 3000 : 1800;
            folk_[std::size_t(lo)].sites.push_back(st);
            push(EventKind::road,lo,hi,(l.xMm+r.xMm)/2,(l.zMm+r.zMm)/2,d/1000);
        }
    }

    void raid(settlement::Settlements& s,const settlement::Context& c,Tie& t,I d,I ms,std::uint64_t h) {
        auto& a=*s.village(t.a);
        auto& b=*s.village(t.b);
        // The stronger side (in the field against the other's walls) attacks; turns go back and forth.
        const I sa=strength(a)*1000/walls(b), sb=strength(b)*1000/walls(a);
        const bool aAttacks=t.lastWinner==t.b ? true : t.lastWinner==t.a ? sa>=sb*8/10 : sa>=sb;
        auto& att=aAttacks ? a : b;
        auto& def=aAttacks ? b : a;
        const int ai=aAttacks ? t.a : t.b, di=aAttacks ? t.b : t.a;
        const I sAtt=strength(att), sDef=strength(def)*walls(def)/1000;
        const I chance=sAtt*1000/std::max<I>(sAtt+sDef,1);
        const bool won=I(sdetail::below(h>>24,1000))<chance;
        // Losses: the beaten side loses about a tenth of its fighters' village, the winner a third of that.
        const I loseD=won ? def.peopleMilli*8/100 : def.peopleMilli*2/100;
        const I loseA=won ? att.peopleMilli*3/100 : att.peopleMilli*8/100;
        def.peopleMilli-=loseD; att.peopleMilli-=loseA;
        folk_[std::size_t(di)].warLosses+=loseD/1000; folk_[std::size_t(ai)].warLosses+=loseA/1000;
        if (won) {
            // Loot food, burn a couple of huts (Settlement.h rebuilds them).
            const I loot=def.peopleMilli*10/100;
            folk_[std::size_t(ai)].importMilli+=loot; folk_[std::size_t(di)].importMilli-=loot;
            int burnt=0;
            for (auto& st:def.built) if (st.kind==settlement::Build::hut && !st.burnt && burnt<2 && sdetail::below(h>>(8+burnt*4),3)!=0) { st.burnt=true; ++burnt; }
        }
        ++t.raids;
        t.lastWinner=won ? ai : di;
        t.relation=std::clamp<I>(t.relation-40,-1000,1000);
        push(EventKind::raid,ai,di,def.xMm,def.zMm,won ? 1 : 0);
        const int fighters=int(std::clamp<I>(att.people()/6,3,16));
        Trip trip{TripKind::warband,ai,di,ms,ms+std::max<I>(d*2*1000/std::max<I>(cfg_.travelMmS*2,1),15000),fighters,Good::food};
        trip.path=routeFrom(c,t,s,ai);
        trips_.push_back(trip);
        // ---- the end of a war: conquest of a crushed village, or peace from weariness
        const I pa=std::max<I>(t.peopleAtWar[0],1), pb=std::max<I>(t.peopleAtWar[1],1);
        const I lostA=std::max<I>(pa-a.people(),0)*1000/pa, lostB=std::max<I>(pb-b.people(),0)*1000/pb;
        const bool long_=ms-t.warSinceMs>=folkCfg_.yearMs*3/2;
        if (won && def.people()*3<att.people()) {
            t.war=false;
            folk_[std::size_t(di)].overlord=ai;
            t.relation=-100;
            t.truceUntilMs=ms+folkCfg_.yearMs;
            push(EventKind::conquered,ai,di,def.xMm,def.zMm,def.people());
        } else if (lostA>=250 || lostB>=250 || long_) {
            t.war=false;
            t.relation=-150;
            t.truceUntilMs=ms+folkCfg_.yearMs*cfg_.truceYearsPermille/1000;
            push(EventKind::peace,t.a,t.b,(a.xMm+b.xMm)/2,(a.zMm+b.zMm)/2,t.raids);
            // The side that lost more gives up the contested land: it moves out of the other's reach.
            if (d<territoryMm()*2) {
                const bool aLoses=lostA>=lostB;
                retreat(s,aLoses ? t.a : t.b,aLoses ? t.b : t.a,ms);
            }
        }
    }

    // Move a village away from another to a free spot (huts and fields are rebuilt by Settlement.h,
    // its culture's buildings go with it, roads to it are left behind).
    void retreat(settlement::Settlements& s,int who,int from,I ms) {
        auto& v=*s.village(who);
        const auto& o=*s.village(from);
        const I T=territoryMm();
        I dx=v.xMm-o.xMm, dz=v.zMm-o.zMm;
        const I len=std::max<I>(sdetail::isqrt(dx*dx+dz*dz),1);
        if (len<1000) { dx=1000; dz=0; }
        const I want=T*5/2;
        const I nx=o.xMm+dx*want/std::max<I>(len,1000), nz=o.zMm+dz*want/std::max<I>(len,1000);
        const I mx=nx-v.xMm, mz=nz-v.zMm;
        v.xMm=nx; v.zMm=nz; v.movedMs=ms;
        for (auto& b:v.built) { b.xMm+=mx; b.zMm+=mz; if (b.kind==settlement::Build::hut || b.kind==settlement::Build::field) b.burnt=true; }
        auto& f=folk_[std::size_t(who)];
        f.sites.erase(std::remove_if(f.sites.begin(),f.sites.end(),[](const Site& st){ return st.kind==Work::road || st.kind==Work::wall; }),f.sites.end());
        for (auto& st:f.sites) { st.xMm+=mx; st.zMm+=mz; }
        for (auto& g:folk_) g.sites.erase(std::remove_if(g.sites.begin(),g.sites.end(),[&](const Site& st){ return st.kind==Work::road && st.other==who; }),g.sites.end());
        for (auto& t:ties_) if (t.a==who || t.b==who) t.road=false;
        push(EventKind::retreated,who,from,v.xMm,v.zMm,want/1000);
    }

    sapience::Mind mind_{};
    Config cfg_{};
    settlement::Config folkCfg_{};
    std::uint64_t seed_=0;
    std::array<bool,techCount> possible_{};
    sapience::Material stoneLike_=sapience::Material::stone;
    I stepAt_=0;
    std::vector<Folk> folk_;
    std::vector<Tie> ties_;
    std::vector<Trip> trips_;
    std::vector<Event> events_;
};

} // namespace aiverse::genesis::culture
