#pragma once
#include "libraries/include/aiverselib/mechanics/Ecology.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct FoodWeb {
    int tick=0, herbivores=0, predators=0, firstHerbivore=-1, firstPredator=-1;
    int foundedHerbivores=0, foundedPredators=0, lostHerbivores=0, lostPredators=0;
    int eatenBasalMilli=0, eatenHerbivoreMilli=0, birthsMilli=0, deathsMilli=0, pressurePermille=0;
    int droppedCarryMilli=0, consumerCarryMilli=0, clampedMilli=0;
    std::array<int,64> herbivoresByRegion{}, predatorsByRegion{};
    std::array<bool,64> herbivoreEstablished{}, predatorEstablished{};
    bool pending=false;
};

// GPU-TWIN: exempt — prepare a bounded set of definitions for the host
// Ecology owner. No second solver for births, deaths or feeding.
inline void prepareFoodWeb(FoodWeb& web,lib::mechanics::EcologyDefs& defs,
                           lib::mechanics::EcologyState& ecology,const std::array<int,64>& wet,
                           int tick,int herbivorePermille,int predatorPermille,
                           int defensePermille,int feedingPermille) {
    namespace eco=lib::mechanics;
    if (tick<1 || tick>512 || web.tick!=tick-1 || web.pending)
        throw std::invalid_argument("Invalid food web step");
    for (int v:{herbivorePermille,predatorPermille,defensePermille,feedingPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid food web index");
    std::int64_t total=0;
    for (int k=0;k<64;++k) {
        if (wet[k]<0 || wet[k]>1000) throw std::invalid_argument("Invalid regional water");
        for (int id:{1,2,5,6}) total+=eco::ecologyCount(ecology,k+1,id);
    }
    if (total>1000000) throw std::invalid_argument("Food web population out of range");

    web.tick=tick;
    web.pending=true;
    web.foundedHerbivores=web.foundedPredators=0;
    web.lostHerbivores=web.lostPredators=web.droppedCarryMilli=0;
    web.consumerCarryMilli=0;
    auto consumer=[&](int id,int support) {
        eco::EcologySpeciesDef sp{};
        sp.id=id;
        sp.mortalityMilli=60;
        sp.foodNeedMilli=200;
        sp.starvationMilli=240;
        const int access=support ? std::min(1000,400+2*support)*feedingPermille/1000 : 0;
        if (id==5) {
            const int attack=access*(1000-3*defensePermille/4)/1000;
            for (int prey:{1,2}) sp.diet.push_back({prey,attack,10,350});
        } else {
            sp.diet.push_back({5,access*12/10,5,350});
        }
        defs.species[id]=sp;
    };
    consumer(5,herbivorePermille);
    consumer(6,predatorPermille);

    for (int k=0;k<64;++k) {
        const int region=k+1;
        auto& pop=ecology.populations;
        for (int id:{5,6}) {
            const auto it=pop.find({region,id});
            if (it==pop.end()) continue;
            if (!wet[k]) {
                (id==5 ? web.lostHerbivores : web.lostPredators)+=int(it->second.count);
                web.droppedCarryMilli+=int(it->second.carry);
                pop.erase(it);
            } else {
                web.consumerCarryMilli+=int(it->second.carry);
            }
        }
        if (!wet[k] || !feedingPermille) continue;
        auto count=[&](int id) { return eco::ecologyCount(ecology,region,id); };
        auto transfer=[&](int from,int to) {
            --pop.at({region,from}).count;
            ++pop[{region,to}].count;
        };
        if (!web.herbivoreEstablished[k] && !count(5) && herbivorePermille>=100 &&
            count(1)+count(2)>=8) {
            transfer(count(1)>=count(2) ? 1 : 2,5);
            ++web.foundedHerbivores;
            web.herbivoreEstablished[k]=true;
        }
        if (!web.predatorEstablished[k] && !count(6) && predatorPermille>=100 && count(5)>=4) {
            transfer(5,6);
            ++web.foundedPredators;
            web.predatorEstablished[k]=true;
        }
    }
}

inline void finishFoodWeb(FoodWeb& web,const lib::mechanics::EcologyReport& report,
                          const lib::mechanics::EcologyState& ecology) {
    if (!web.pending || !report.period || ecology.lastTick!=web.tick-1)
        throw std::invalid_argument("Invalid food web report");
    const int openingCarry=web.consumerCarryMilli;
    web.herbivores=web.predators=web.consumerCarryMilli=0;
    web.eatenBasalMilli=web.eatenHerbivoreMilli=web.birthsMilli=web.deathsMilli=0;
    int basal=0, before=0;
    for (const auto& ch:report.changes) {
        if (ch.species==1 || ch.species==2) {
            basal+=int(ch.before);
            web.eatenBasalMilli+=int(ch.eaten);
        }
        if (ch.species==5 || ch.species==6) {
            before+=int(ch.before);
            web.birthsMilli+=int(ch.births);
            web.deathsMilli+=int(ch.deaths);
            if (ch.species==5) web.eatenHerbivoreMilli+=int(ch.eaten);
        }
    }
    for (int k=0;k<64;++k) {
        auto stock=[&](int id) {
            const auto it=ecology.populations.find({k+1,id});
            if (it==ecology.populations.end()) return 0;
            web.consumerCarryMilli+=int(it->second.carry);
            return int(it->second.count);
        };
        web.herbivores+=(web.herbivoresByRegion[k]=stock(5));
        web.predators+=(web.predatorsByRegion[k]=stock(6));
    }
    // Ecology may bound a count at zero when hunger and predation coincide.
    web.clampedMilli=int(1000LL*(web.herbivores+web.predators-before)+web.consumerCarryMilli
                         -openingCarry-web.birthsMilli+web.deathsMilli+web.eatenHerbivoreMilli);
    web.pressurePermille=basal ? web.eatenBasalMilli/basal : 0;
    if (web.herbivores && web.firstHerbivore<0) web.firstHerbivore=web.tick;
    if (web.predators && web.firstPredator<0) web.firstPredator=web.tick;
    web.pending=false;
}

} // namespace aiverse::genesis
