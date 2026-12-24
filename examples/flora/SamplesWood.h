#pragma once
// Builds of wood, as far apart as they get. BARE=1 leaves the leaves off.
#include "../../src/Flora.h"
#include <cstdlib>
namespace genesis::florist {
inline std::vector<aiverse::genesis::flora::Genome> samplesWood() {
    using namespace aiverse::genesis::flora; std::vector<Genome> all; const auto add=[&](auto make) { Genome g; g.seed=101+all.size()*7; g.rind.tile=.9; make(g); if (std::getenv("BARE")) g.leaf.present=false; all.push_back(g); };
    // 0: an emergent of the jungle: a tall clear bole on boards, an umbrella above, ropes and guests.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=42; w.radius=.75; w.outline=Outline::umbrella; w.axis[0]={17,.62,1,.40,.7,58,9,0,.22}; w.axis[1]={13,.22,1,.44,.75,50,12,.15,.25}; w.axis[2]={8,.2,1,.42,.7,48,12,.1,.2}; w.root=Root::buttress; w.rootHigh=.13; w.rootWide=.10; w.roots=7; w.lianas=.6; w.guests=.6; w.beard=.3; w.taper=.6; w.crook=.08; g.leaf.length=.14; });
    // 1: a broad old tree with crooked boughs.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=19; w.radius=.62; w.outline=Outline::dome; w.axis[0]={17,.2,1,.55,.7,72,14,.15,.42}; w.axis[1]={14,.2,1,.46,.75,55,16,.1,.42}; w.axis[2]={8,.15,1,.42,.7,50,15,.1,.35}; w.crook=.25; w.flute=.3; w.beard=.5; g.leaf.length=.1; });
    // 2: a spire with drooping boughs.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=30; w.radius=.42; w.outline=Outline::cone; w.axis[0]={70,.08,.99,.20,.8,88,8,-.12,.08}; w.axis[1]={12,.15,1,.34,.7,58,8,-.1,.1,Order::two_rows}; w.axis[2]={6,.2,1,.35,.7,50,8,-.2,.1,Order::two_rows}; w.taper=.95; w.crook=.02; w.flute=.05; g.leaf.length=.07; g.leaf.blade=Blade::needle; });
    // 3: a palm.
    add([](Genome& g) { auto& w=g.wood; w.height=16; w.radius=.17; w.orders=0; w.lean=.28; w.taper=.35; w.crook=.05; w.flute=0; w.swell=.35; w.rootHigh=.03; w.rootWide=.04; w.roots=12; w.root=Root::mound; g.leaf.tuft=true; g.leaf.length=3.5; g.leaf.compound=Compound::pinnate; });
    // 4: a dragon tree: every axis ends in two or three.
    add([](Genome& g) { auto& w=g.wood; w.height=9; w.radius=.55; w.fork=3; w.forkAngle=33; w.orders=5; w.axis[0]={8,.36,1,.36,.5,60,7,.12,.1}; w.axis[1]={8,.3,1,.40,.5,60,7,.15,.12}; w.axis[2]={8,.3,1,.42,.5,60,7,.2,.12}; w.flute=.4; g.leaf.tuft=true; g.leaf.length=.5; });
    // 5: a fig that stands on its own hanging roots.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=21; w.radius=.95; w.trunks=6; w.fused=.9; w.outline=Outline::umbrella; w.axis[0]={18,.22,1,.75,.6,74,10,0,.25}; w.axis[1]={9,.2,1,.32,.7,52,12,.25,.25}; w.axis[2]={6,.2,1,.4,.7,50,12,.1,.2}; w.root=Root::props; w.props=.9; w.lianas=.3; w.guests=.3; g.leaf.length=.12; });
    // 6: a weeping crown.
    add([](Genome& g) { auto& w=g.wood; w.height=13; w.radius=.36; w.outline=Outline::weeping; w.axis[0]={13,.28,1,.48,.7,48,12,-.5,.2}; w.axis[1]={13,.25,1,.55,.8,45,12,-1,.12}; w.orders=2; g.leaf.length=.12; g.leaf.blade=Blade::lance; });
    // 7: a bottle.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=17; w.radius=1.05; w.swell=.75; w.outline=Outline::vase; w.axis[0]={11,.66,1,.38,.75,62,12,.35,.4}; w.axis[1]={6,.3,1,.45,.7,52,14,.2,.45}; w.axis[2]={5,.2,1,.45,.7,48,14,.1,.4}; w.taper=.72; w.crook=.05; w.flute=.25; g.leaf.length=.1; });
    // 8: on stilts, forked, with rosettes.
    add([](Genome& g) { auto& w=g.wood; w.height=8; w.radius=.13; w.fork=2; w.forkAngle=30; w.orders=3; w.axis[0]={8,.5,1,.3,.5,60,8,.2,.1}; w.root=Root::stilts; w.rootHigh=.30; w.rootWide=.17; w.roots=14; g.leaf.tuft=true; g.leaf.length=1.1; });
    // 9: a cypress of the swamp with knees.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=27; w.radius=.62; w.outline=Outline::column; w.axis[0]={42,.35,.99,.26,.8,80,12,-.05,.2}; w.axis[1]={10,.2,1,.4,.7,55,12,0,.15}; w.axis[2]={6,.2,1,.4,.7,50,12,0,.15}; w.root=Root::knees; w.rootHigh=.09; w.rootWide=.16; w.roots=9; w.taper=.85; w.flute=.6; w.beard=.9; w.crook=.05; g.leaf.length=.06; });
    // 10: floors, one over the other.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=16; w.radius=.28; w.outline=Outline::tiers; w.axis[0]={30,.25,1,.42,.7,86,3,.03,.08,Order::whorl,6}; w.axis[1]={12,.2,1,.36,.7,52,6,.1,.08,Order::two_rows}; w.axis[2]={6,.2,1,.4,.7,50,8,.25,.1,Order::two_rows}; w.taper=.88; w.crook=.03; w.root=Root::flare; g.leaf.length=.11; });
    // 11: not of the Earth: a screw of three turns that bears floors of hanging boughs.
    add([](Genome& g) { auto& w=g.wood; w.height=24; w.radius=.5; w.coil=3.2; w.outline=Outline::cone; w.axis[0]={26,.4,1,.30,.7,75,8,-.6,.08}; w.axis[1]={10,.2,1,.35,.7,60,8,-.5,.1}; w.orders=2; w.root=Root::mound; w.rootHigh=.09; w.rootWide=.13; w.roots=9; w.flute=.7; w.twist=2; w.crook=0; g.leaf.length=.16; });
    // 12: a clump of canes with knots.
    add([](Genome& g) { auto& w=g.wood; w.height=14; w.radius=.18; w.trunks=9; w.fused=0; w.joints=22; w.flute=0; w.taper=.8; w.crook=.05; w.root=Root::plain; w.outline=Outline::column; w.orders=2; w.axis[0]={44,.3,1,.15,.7,48,8,-.1,.05,Order::opposite}; w.axis[1]={5,.3,1,.45,.7,45,10,-.2,.1}; g.leaf.length=.16; g.leaf.blade=Blade::lance; });
    // 13: not of the Earth: six stems on boards that lean out and carry one bowl.
    add([](Genome& g) { auto& w=g.wood; w.orders=3; w.height=26; w.radius=1.1; w.trunks=5; w.fused=.35; w.outline=Outline::umbrella; w.axis[0]={24,.7,1,.3,.7,55,8,0,.15}; w.axis[1]={9,.25,1,.42,.7,50,10,.1,.2}; w.axis[2]={6,.2,1,.4,.7,50,10,.1,.2}; w.root=Root::buttress; w.rootHigh=.12; w.rootWide=.14; w.roots=9; w.lianas=1; w.flute=.5; w.twist=1; g.leaf.length=.15; });
    // 14: a cauliflorous dwarf: flowers and fruit on the bark.
    add([](Genome& g) { auto& w=g.wood; w.height=5; w.radius=.11; w.axis[0]={7,.3,1,.5,.7,55,10,.2,.2}; w.axis[1]={6,.3,1,.45,.7,50,10,.1,.2}; w.orders=2; g.leaf.length=.28; g.bloom.onTrunk=true; g.bloom.flower=Corolla::star; g.bloom.fruit=.5; g.rind.tile=.4; });
    // 15: a herb of a hand's height.
    add([](Genome& g) { auto& w=g.wood; w.height=.16; w.radius=.0022; w.outline=Outline::dome; w.axis[0]={8,.15,1,.42,.6,50,8,.4,.1,Order::opposite}; w.orders=1; w.root=Root::plain; w.crook=.08; g.leaf.length=.018; g.rind.tile=.05; });
    return all;
}
}
