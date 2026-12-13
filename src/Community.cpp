#include "Community.h"
#include "Origins.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
namespace eco=lib::mechanics;
constexpr int region=1, grazerId=101, predatorId=102, recyclerId=103;

int milli(Real x) {
    return static_cast<int>((std::clamp(x,Real{},Real::fromInt(1))*1000+Real::fromRatio(1,2)).toInt());
}

int producerCount(const Community& c) {
    int total=0;
    for (int i=0;i<c.used;++i) total+=communityCount(c,c.lines[i].id);
    return total;
}

// The same harvest controls the capacities below and the engine transaction.
// Round the cumulative share so the last nonempty line closes the exact sum.
eco::EcologyInput harvest(const Community& c,const Feedback& meal) {
    eco::EcologyInput input;
    if (meal.detritus>c.detritus || meal.recyclers>communityCount(c,recyclerId) ||
        meal.grazers>communityCount(c,grazerId))
        throw std::logic_error("Reserved food depleted between ticks");
    if (meal.producers) {
        const int total=producerCount(c);
        if (meal.producers>total) throw std::logic_error("Reserved producers depleted between ticks");
        int prefix=0, allocated=0;
        for (int i=0;i<c.used;++i) {
            const int id=c.lines[i].id;
            prefix+=communityCount(c,id);
            int next=int(int64_t(meal.producers)*prefix/total);
            if (next>allocated) input.harvests.push_back({region,id,next-allocated});
            allocated=next;
        }
    }
    if (meal.grazers) input.harvests.push_back({region,grazerId,meal.grazers});
    if (meal.recyclers) input.harvests.push_back({region,recyclerId,meal.recyclers});
    return input;
}

void summarize(Community& c) {
    int64_t total=0, photo=0, squares=0;
    c.alive=0;
    for (int i=0;i<c.used;++i) {
        const auto& line=c.lines[i];
        const int64_t n=communityCount(c,line.id);
        c.alive+=(n>0);
        total+=n;
        photo+=n*line.photoPermille;
        squares+=n*n;
    }
    c.extinct=c.used-c.alive;
    c.branches=c.used-1;
    auto relative=[](int64_t n,int64_t scale){return Real::fromRatio(std::min(n,scale),scale);};
    c.producers=relative(total,10000);
    c.grazers=relative(communityCount(c,grazerId),2500);
    c.predators=relative(communityCount(c,predatorId),600);
    c.recyclers=relative(communityCount(c,recyclerId),1500);
    c.photoShare=total ? Real::fromRatio(photo,1000*total) : Real{};
    c.diversity=total ? Real::fromRatio(total*total-squares,total*total) : Real{};
}

// Offshoots inherit the parental allocation with one bounded change. A split
// moves individuals from the parent, so it cannot increase total abundance.
void diverge(Community& c,int generation,int photo,int reserve) {
    if (generation%24 || c.used==int(c.lines.size()) || std::abs(photo-reserve)<30) return;
    const int direction=photo>reserve ? 150 : -150;
    int largest=349, parent=0, allocation=0;
    for (int i=0;i<c.used;++i) {
        const auto& line=c.lines[i];
        int n=communityCount(c,line.id);
        if (n<=largest || generation-line.born<24) continue;
        for (int delta : {direction,-direction}) {
            int candidate=line.photoPermille+delta;
            if (candidate<50 || candidate>950) continue;
            bool occupied=std::any_of(c.lines.begin(),c.lines.begin()+c.used,[&](const auto& other) {
                return other.died<0 && other.photoPermille==candidate;
            });
            if (occupied) continue;
            largest=n;
            parent=line.id;
            allocation=candidate;
            break;
        }
    }
    if (!parent) return;
    const int child=c.used+1;
    c.lines[c.used++]={child,parent,generation,-1,allocation};
    c.ecology.populations.at({region,parent}).count-=largest/4;
    c.ecology.populations[{region,child}]={largest/4,0};
}
} // namespace

int communityCount(const Community& c,int id) {
    return static_cast<int>(eco::ecologyCount(c.ecology,region,id));
}

int availableFood(const Community& c,OriginFeeding feeding) {
    const auto meal=c.pending.value_or(Feedback{});
    switch (feeding) {
        case OriginFeeding::Absorb: return c.detritus-meal.detritus;
        case OriginFeeding::Graze: return producerCount(c)-meal.producers;
        case OriginFeeding::Filter: return communityCount(c,recyclerId)-meal.recyclers;
        case OriginFeeding::Hunt: return communityCount(c,grazerId)-meal.grazers;
    }
    throw std::invalid_argument("Unknown food source");
}

Feedback reserveFood(Community& c,OriginFeeding feeding,int requested) {
    if (!c.ecology.initialized || c.pending || requested<0)
        throw std::invalid_argument("Expected one nonnegative meal after the community tick");
    Feedback meal{};
    meal.requested=requested;
    const int amount=std::min(requested,availableFood(c,feeding));
    switch (feeding) {
        case OriginFeeding::Absorb: meal.detritus=amount; break;
        case OriginFeeding::Graze: meal.producers=amount; break;
        case OriginFeeding::Filter: meal.recyclers=amount; break;
        case OriginFeeding::Hunt: meal.grazers=amount; break;
    }
    meal.returned=amount/3;
    c.pending=meal;
    return meal;
}

Community founders() {
    Community c;
    c.used=1;
    c.lines[0]={1,0,0,-1,500};
    c.ecology.populations[{region,1}]={3500,0};
    c.ecology.populations[{region,grazerId}]={850,0};
    c.ecology.populations[{region,predatorId}]={180,0};
    c.ecology.populations[{region,recyclerId}]={400,0};
    c.detritus=100;
    summarize(c);
    return c;
}

// GPU-TWIN: exempt — one offline region, at most twelve producer records and
// three consumer guilds. The shared engine step owns all population changes.
void advanceCommunity(Community& c,const Habitat& habitat,const Cell& cell,int tick) {
    if (tick<0 || tick>=maxGenerations ||
        tick!=(c.ecology.initialized ? c.ecology.lastTick+1 : 0))
        throw std::invalid_argument("Expected the next community tick");
    int photo=milli(cell.photo), reserve=milli(cell.reserve);
    int stress=milli(habitat.exposure), water=milli(habitat.water);
    eco::EcologyDefs defs;
    defs.periodTicks=1;
    auto& local=defs.regions[region];
    local.id=region;
    auto species=[&](int id,int capacity,int growth,int mortality) -> eco::EcologySpeciesDef& {
        local.capacity[id]=capacity;
        auto& sp=defs.species[id];
        sp.id=id;
        sp.growthMilli=growth;
        sp.mortalityMilli=mortality;
        return sp;
    };
    const auto meal=c.pending.value_or(Feedback{});
    const auto input=harvest(c,meal);
    const int detritus=c.detritus-meal.detritus+meal.returned;
    const int total=producerCount(c)-meal.producers;
    auto remaining=[&](int id) {
        int count=communityCount(c,id);
        for (const auto& h:input.harvests) if (h.species==id) count-=int(h.count);
        return count;
    };
    auto& grazer=species(grazerId,2200,25,35);
    grazer.foodNeedMilli=95;
    grazer.starvationMilli=160;
    for (int i=0;i<c.used;++i) {
        const auto& line=c.lines[i];
        const int n=remaining(line.id);
        // Similar allocations draw more heavily from the same resource pool.
        int64_t load=0;
        for (int j=0;j<c.used;++j) {
            const auto& peer=c.lines[j];
            int overlap=1000-std::abs(line.photoPermille-peer.photoPermille)/2;
            load+=int64_t(remaining(peer.id))*overlap;
        }
        int resource=(photo*line.photoPermille+reserve*(1000-line.photoPermille))/1000;
        int available=resource*12+std::min(1000,remaining(recyclerId));
        int capacity=load ? int(int64_t(available)*n*1000/load) : 0;
        species(line.id,capacity,240,20+stress/25+(1000-water)/25);
        if (n) {
            // Share a single feeding effort across the available plant lines.
            grazer.diet.push_back({line.id,250*n/total,std::max(1,3500*n/total),300});
        }
    }
    if (grazer.diet.empty()) {
        grazer.foodNeedMilli=0;
        grazer.mortalityMilli+=grazer.starvationMilli;
    }
    auto& predator=species(predatorId,500,35,20);
    predator.foodNeedMilli=55;
    predator.starvationMilli=150;
    predator.diet.push_back({grazerId,160,700,350});
    species(recyclerId,std::min(1500,detritus*4),150,25+stress/25);

    Random unused; // Birth noise is disabled. No random state advances.
    auto report=eco::stepEcology(defs,c.ecology,tick,input,unused);
    if (!report) throw std::logic_error("Invalid community ecology input");
    int64_t debris=0;
    for (const auto& change:report->changes) {
        if (change.species!=recyclerId) debris+=change.deaths+change.eaten/3;
    }
    c.detritus=int((detritus*3+debris/1000)/4);
    c.pending.reset();
    for (int i=0;i<c.used;++i) {
        auto& line=c.lines[i];
        if (line.died<0 && !communityCount(c,line.id)) line.died=tick+1;
    }
    diverge(c,tick+1,photo,reserve);
    summarize(c);
}
} // namespace aiverse::genesis
