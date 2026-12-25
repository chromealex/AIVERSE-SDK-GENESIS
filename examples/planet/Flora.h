#pragma once
// Which trees stand on a planet that is not the Earth. Part of Wood.h: no renderer, only names of models, shares and sizes.
//
// GENESIS works out the main plant of a world from its numbers (habit, leaf, stem, height, crown: `plants.canopy` of globe.json).
// Here that plant gets a body, and neighbours of other storeys that the same sky allows:
//
//   succulent columns   under dim red stars with a double weight: water kept in ribbed stems, hardly a leaf
//   fronds              the same weight in warm wet air: stout low trunks, a full head
//   needles from 40 m   conifer giants over ferns; low needles: a crooked wood of the cold
//   broad, a third less weight and mild   giants with cushions of leaves on level limbs (.62 g and less)
//   broad, hot and wet  thick air (1.3 bar and more) scatters the light, lower storeys live: trees in tiers with hanging ones between them;
//                       thinner air: a closed roof and a few giants on board roots above it
//   broad, drier        flat roofs and cushions, open under them; with a great weight low and wide
//
// `plants.canopy.flora` names a wood outright, for a world whose look is known (a film): "woven".
// Those are the trees of the planet's warm lands; its cold ones have broad trees that shed their leaves and conifers, by the mean of the year.
// Over them, in groves far apart, giants of a hundred metres (GreatTrees.h) where a tree can lift water so high.
// The trees themselves: tools/plants/otherworld.h. Between them stands the savanna of Wood::of() where a planet is dry.
#include "GreatTrees.h"
#include <algorithm>
#include <string_view>
#include <vector>

namespace genesis::planet {

/// What of a planet its woods ask about. Gravity 0: not known, nothing of this file applies.
struct Realm { double gravityG=0, warmC=15, rainMm=1000, pressurePa=101325; std::string_view stem={}, flora={}; };

/// Models whose crown has a form of its own: it is never stretched down a lone tree's trunk (Forest.h).
inline bool formed(std::string_view model) { for (const std::string_view k:{"terrace","skyroof","veil","cloudtree","redwood","woven","column","frondtree","fern"}) if (k==model) return true; return false; }

/// The kinds (hue: never .1 to .18, Forest.h whitens the bark of such a leaf as a birch's; .31: a green stem), the main tree first; empty: the planet keeps the trees of the nearest build of the Earth. K: WoodKind.
template<class K> std::vector<K> flora(double heightM, std::string_view habit, std::string_view leaf, const Realm& r) {
    std::vector<K> v; if (r.gravityG<=0) return v;
    // Undergrowth has a size of its own, whatever stands above it.
    const auto low=[&](double metres) { return metres/std::max(heightM,1.0); };
    const auto add=[&](K k) { v.push_back(k); };
    const bool wet=r.rainMm>=900, warm=r.warmC>=12;
    if (r.flora=="woven") {
        // A closed roof of round crowns of two heights and cushions, a woven giant here and there and one far above; from afar flat roofs alone look like umbrellas on a lawn.
        // On rocks that float (Isles.h) crooked pines, hanging trees and bushes hold on, no giants.
        add({.model="woven",.share=.12,.tall=1.15,.wide=1.25,.tint=.95,.rocks=.05});
        add({.model="oak",.tall=.85,.wide=1.35,.tint=.80,.hue=-.1,.rocks=.40});
        add({.model="linden",.share=.70,.tall=1,.wide=1.25,.tint=.90,.rocks=.25});
        add({.model="cloudtree",.share=.25,.tall=1.05,.wide=1.5,.tint=.95,.rocks=.20});
        add({.model="oak",.share=.55,.tall=.55,.wide=.95,.tint=1.1,.hue=.08,.rocks=.45});
        add({.model="skyroof",.share=.05,.tall=1.7,.wide=1.5,.tint=.85,.open=-1,.rocks=0});
        add({.model="veil",.share=.22,.tall=.62,.wide=.9,.tint=1.1,.hue=-.2,.rocks=.45});
        add({.model="pine",.share=0,.tall=.52,.wide=1.25,.tint=.85,.rocks=.95});
        add({.model="frondtree",.share=.30,.tall=low(7),.wide=.55,.tint=1.1,.hue=-.1});
        add({.model="fern",.share=.50,.tall=low(2.6),.wide=.3,.tint=1.15,.bush=true});
        add({.model="shrub",.share=.12,.tall=low(3),.wide=.4,.hue=-.2,.bush=true,.rocks=.6});
    } else if (r.stem=="succulent" && habit=="columnar") {
        // Cold: low thick clumps. Warm and wet: tall ones, and fronds in the hollows.
        const bool cold=r.warmC<2; const double weight=std::clamp(1.5/r.gravityG,.7,1.25);
        add({.model="column",.tall=(cold ? .85 : 1.05)*weight,.wide=cold ? 1.5 : 1.15,.hue=.31});
        add({.model="column",.share=.55,.tall=.45*weight,.wide=.8,.tint=1.12,.hue=.31});
        if (warm && wet) add({.model="frondtree",.share=.5,.tall=.75,.wide=1.4,.tint=1.05,.hue=.2,.open=-1});
        if (warm) add({.model="fern",.share=.4,.tall=low(1.2),.wide=.4,.open=-1,.bush=true});
        add({.model="shrub",.share=cold ? .35 : .18,.tall=low(1.1),.wide=.5,.tint=.9,.bush=true});
        if (!cold) add({.model="thorn-bush",.share=.3,.tall=low(1.5),.wide=.5,.open=1,.bush=true});
    } else if (leaf=="frond" || habit=="rosette") {
        add({.model="frondtree",.wide=1.5});
        add({.model="frondtree",.share=.5,.tall=.6,.wide=1.1,.tint=1.12,.hue=.08});
        if (r.gravityG<1.4) add({.model="cocos",.share=.35,.tall=1.4,.wide=1.1});
        if (r.warmC>28) add({.model="column",.share=.5,.tall=.9,.wide=.9,.hue=.31,.from=18,.full=26,.open=1});
        add({.model="fern",.share=.6,.tall=low(1.5),.wide=.5,.tint=1.08,.bush=true});
    } else if (leaf=="needle" || habit=="columnar") {
        if (heightM>=30) {
            add({.model="redwood",.tall=1.35,.wide=1.05});
            add({.model="redwood",.share=.6,.tall=.8,.wide=.8,.tint=1.08});
            add({.model="spruce",.share=.35,.tall=.5,.wide=.7,.tint=.9,.fade=17,.to=24});
            add({.model="fern",.share=.65,.tall=low(1.9),.wide=.35,.tint=1.12,.bush=true});
            add({.model="shrub",.share=.12,.tall=low(3),.wide=.4,.bush=true});
        } else {
            add({.model="pine",.tall=.9,.wide=1.6}); add({.model="spruce",.share=.45,.tall=1.1,.wide=.9,.fade=17,.to=24}); add({.model="shrub",.share=.2,.tall=low(1),.wide=.5,.bush=true});
        }
    } else if (heightM<3.5) {
        add({.model="shrub"}); if (warm) add({.model="fern",.share=.6,.tall=low(1.4),.wide=.6});
    } else if (heightM>=20 && r.gravityG<=.62) {
        add({.model="cloudtree",.tall=1.75,.wide=2.2});
        add({.model="cloudtree",.share=.5,.tall=.95,.wide=1.3,.tint=1.1,.hue=.08});
        add({.model="redwood",.share=.35,.tall=1.45,.wide=.9,.tint=.85,.hue=-.1,.to=30});
        add({.model="veil",.share=.22,.tall=.45,.wide=.75,.tint=1.15,.hue=.2});
        add({.model="fern",.share=.55,.tall=low(2.2),.wide=.3,.tint=1.1,.bush=true});
        add({.model="shrub",.share=.14,.tall=low(3.5),.wide=.4,.bush=true});
    } else if (heightM>=20 && warm && r.warmC>=20 && r.rainMm>=1700) {
        if (r.pressurePa>=130000) {
            add({.model="terrace",.tall=1.05,.wide=1.25});
            add({.model="terrace",.share=.5,.tall=.62,.wide=.8,.tint=1.14,.hue=.08});
            add({.model="veil",.share=.6,.tall=.5,.wide=1.05,.tint=1.12,.hue=-.12});
            add({.model="skyroof",.share=.08,.tall=1.5,.wide=1.9,.tint=.88,.open=-1});
        } else {
            add({.model="skyroof",.tall=.92,.wide=1.5,.tint=.95});
            add({.model="terrace",.share=.75,.tall=.72,.wide=1.45,.tint=.88,.hue=.08});
            add({.model="skyroof",.share=.25,.tall=1.45,.wide=1.7,.tint=.95,.open=-1});
            add({.model="veil",.share=.35,.tall=.5,.wide=.85,.tint=1.1,.hue=.05});
            add({.model="cocos",.share=.35,.tall=.6,.wide=.7,.tint=1.1});
        }
        add({.model="frondtree",.share=.40,.tall=low(6),.wide=.4,.tint=1.08});
        add({.model="fern",.share=.65,.tall=low(2.3),.wide=.3,.tint=1.12,.bush=true});
        add({.model="shrub",.share=.12,.tall=low(3.5),.wide=.4,.bush=true});
    } else {
        if (r.gravityG>=1.4) { add({.model="skyroof",.tall=.9,.wide=1.7}); add({.model="frondtree",.share=.5,.tall=.45,.wide=.7,.tint=1.1}); }
        else { add({.model="cloudtree",.tall=1,.wide=1.35}); add({.model="veil",.share=.35,.tall=.6,.wide=.9,.tint=1.1,.hue=.2}); add({.model="pine",.share=.35,.tall=.85,.wide=.8,.from=-9,.full=-5,.fade=8,.to=13,.yearly=true}); }
        add({.model="fern",.share=.35,.tall=low(1.7),.wide=.35,.open=-1,.bush=true});
        add({.model="shrub",.share=.18,.tall=low(3),.wide=.45,.tint=1.05,.bush=true});
    }
    // The main plant is that of the planet's mean climate, and a planet has cold lands and warm ones. What is made for warmth stays where the year is warm;
    // where it is not stand broad trees that shed their leaves, and needles in the cold. Means of the year, as Climate::yearC; a planet
    // hot as a whole has no lands for the needles, and its mountains keep to ferns and shrubs. The forms of a film are its own.
    if (r.flora!="woven") {
        bool tender=false, pine=false, cloud=false;
        for (auto& k:v) {
            const std::string_view m=k.model; const auto lives=[&](double from, double full) { if (k.from>-200) return; k.from=from; k.full=full; k.yearly=true; };
            if (m=="skyroof" || m=="terrace" || m=="veil" || m=="cocos" || m=="frondtree") lives(10,15), tender=true;
            else if (m=="cloudtree") lives(3,8), tender=cloud=true;
            else if (m=="fern") lives(2,6);
            else if (m=="pine") pine=true;
        }
        if (tender) {
            if (!cloud || r.warmC<28) add({.model="oak",.share=.9,.tall=.8,.wide=1.1,.tint=.95,.from=2,.full=6,.fade=11,.to=15,.yearly=true});
            if (r.warmC<26) add({.model="spruce",.tall=.85,.wide=.75,.tint=.84,.from=-12,.full=-8,.fade=4,.to=8,.yearly=true});
            if (!pine && r.warmC<28) add({.model="pine",.share=.45,.tall=.8,.wide=.8,.tint=.9,.from=-9,.full=-5,.fade=8,.to=13,.yearly=true});
        }
    }
    // Where the sky allows it (GreatTrees.h), groves of giants far above the roof: conifers where conifers rule or little weight lets them, else the main tree grown old.
    if (r.flora!="woven" && heightM>=15) if (const double high=giants::height(r.gravityG,r.warmC,r.rainMm); high>0) {
        double top=0; for (const auto& k:v) top=std::max(top,k.tall*heightM); const std::string_view main=v.front().model;
        if (high>=giants::kAbove*top) add({.model=main=="terrace" || main=="skyroof" ? main : std::string_view("redwood"),.wide=1.1,.tint=.95,.from=2,.full=6,.fade=27,.to=30,.metres=high/1.1,.yearly=true,.great=.3});
    }
    // Dry open country has forms of its own on any world: flat crowns that shade their roots, trunks that store water, thorns.
    if (heightM>=8 && r.rainMm<2200) for (const K& k:{K{.model="umbrella-acacia",.share=.8,.tall=.5,.wide=.95,.from=16,.full=23,.open=1},K{.model="baobab",.share=.12,.tall=.7,.wide=1.05,.tint=1.05,.from=18,.full=25,.open=1},
        K{.model="thorn-bush",.share=.35,.tall=low(2.4),.wide=.5,.tint=.95,.from=16,.full=22,.open=1,.bush=true}}) add(k);
    return v;
}

} // namespace genesis::planet
