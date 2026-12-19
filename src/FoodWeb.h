#pragma once
// Two ecosystem populations joined by the food web: hunters live on the prey they catch.
//
// Each window the prey population advances on its light, the hunters on the food in their
// pantry (Config::fed), then the hunters hunt:
//   * a hunter that is not sated (energy below cap - 20 J) tries once, even if an empty pantry
//     put it to sleep; it catches with chance attackPermille x N / (N + half), on its own hashed
//     draw: N the prey out in the open, half = prey capacity / 4 (a saturating, Holling type II
//     response);
//   * refugePermille of the prey capacity hides in cover and is never caught. Without a refuge
//     the web is the Lotka-Volterra knife edge: either the hunters starve out or they eat the
//     prey to the last one and then starve (Gause 1934, Huffaker 1958); a refuge is the
//     classic stabiliser (Hassell 1978, Sih 1987);
//   * the catch is the most worn prey (most damage, then a hashed order): old and weak first;
//   * the prey's body energy leaves the prey ledger (State::eaten_J); assimilationPermille of
//     it, in whole packets, goes to the hunters' pantry (Earth's carnivores assimilate ~80 %),
//     the rest is lost as heat of digestion (Web::digestion_J).
// Both ledgers stay exact: prey heat + spill + eaten + energy == supplied + 100, hunters the same
// on what they were fed; eaten == fed + digestion for the web.
#include "Ecosystem.h"
#include <algorithm>
#include <vector>

namespace aiverse::genesis::ecosystem {

struct WebConfig {
    Config prey, hunters;
    I attackPermille=1000;       // catch chance of one hunt when prey is plentiful
    I refugePermille=200;        // of the prey capacity that hides in cover
    I assimilationPermille=800;  // of the prey's body energy that feeds the hunter
};

struct Web {
    WebConfig config;
    State prey, hunters;
    I kills=0, hunts=0, digestion_J=0;
};

inline Web open(const WebConfig& c) {
    ensure(c.hunters.fed,"food web: the hunters are fed");
    ensure(!c.prey.fed,"food web: the prey has its own light");
    ensure(c.attackPermille>=0 && c.attackPermille<=1000 && c.refugePermille>=0 && c.refugePermille<=1000 && c.assimilationPermille>=0 && c.assimilationPermille<=1000,"food web rates");
    Web w;
    w.config=c;
    w.prey=opening(c.prey);
    w.hunters=opening(c.hunters);
    return w;
}

// One window of the web; returns the prey's window (its births and deaths before the hunt).
inline Step step(Web& w) {
    auto t=propose(w.prey);
    w.prey=advance(w.prey,t);
    w.hunters=advance(w.hunters,propose(w.hunters));
    const I half=std::max<I>(w.config.prey.capacity/4,1);
    const I refuge=w.config.prey.capacity*w.config.refugePermille/1000;
    I food=0;
    for (const auto& h:w.hunters.nodes) {
        const I n=I(w.prey.nodes.size())-refuge;
        if (h.energy_J>=cap_J-20 || n<=0) continue;   // hungry ones hunt, dormant or not
        ++w.hunts;
        const I chance=w.config.attackPermille*n/(n+half);
        if (I(byte(key(w.hunters,h.id,"hunt")))*1000>=chance*256) continue;
        // The most worn prey, ties by a hashed order.
        std::size_t pick=0;
        for (std::size_t j=1;j<w.prey.nodes.size();++j) {
            const auto& a=w.prey.life[j];
            const auto& b=w.prey.life[pick];
            if (a.damage>b.damage || (a.damage==b.damage && key(w.prey,a.id,"prey")<key(w.prey,b.id,"prey"))) pick=j;
        }
        food+=take(w.prey,w.prey.nodes[pick].id);
        ++w.kills;
    }
    const I meal=food*w.config.assimilationPermille/1000/packet_J*packet_J;
    feed(w.hunters,meal);
    w.digestion_J+=food-meal;
    return t;
}

// The web's own balance: what the prey lost to the hunters is what the hunters were fed plus
// the heat of digestion; each population's ledger closes on its own.
inline bool balanced(const Web& w) {
    return total(w.prey)==w.prey.supplied_J+100 && total(w.hunters)==w.hunters.supplied_J+100 &&
           w.prey.eaten_J==w.hunters.fed_J+w.digestion_J;
}

} // namespace aiverse::genesis::ecosystem
