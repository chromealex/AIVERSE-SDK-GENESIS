#pragma once
#include "../../src/Flora.h"
#include <cstdlib>
namespace genesis::florist {
/// A trunk for each kind of bark, to judge the picture on.
inline std::vector<aiverse::genesis::flora::Genome> samplesBark() {
    using namespace aiverse::genesis::flora; std::vector<Genome> all; const auto add=[&](Bark k, V base, V deep, V patch, double rough, double tile, double moss=0, double lichen=0) { Genome g; g.seed=all.size()+11; g.wood.height=6; g.wood.radius=.4; g.leaf.present=false; g.rind.kind=k; g.rind.base=base; g.rind.deep=deep; g.rind.patch=patch; g.rind.rough=rough; g.rind.tile=tile; g.rind.moss=moss; g.rind.lichen=lichen; all.push_back(g); };
    add(Bark::fissured,{.17,.125,.09},{.035,.024,.017},{.27,.23,.18},.6,1.2,.25,.2); add(Bark::plates,{.23,.13,.075},{.035,.022,.016},{.36,.24,.16},.6,1.2); add(Bark::smooth,{.27,.27,.245},{.05,.045,.035},{.38,.39,.36},.5,1.0,0,.35); add(Bark::peeling,{.42,.30,.21},{.09,.045,.03},{.62,.57,.48},.5,1.1);
    add(Bark::rings,{.25,.21,.165},{.05,.036,.026},{.34,.30,.24},.5,1.2,.15); add(Bark::scales,{.17,.12,.08},{.03,.02,.014},{.30,.23,.15},.5,1.2); add(Bark::thorny,{.21,.22,.17},{.045,.03,.022},{.36,.32,.25},.5,1.0,.1); add(Bark::corky,{.27,.215,.16},{.05,.032,.022},{.40,.35,.28},.6,1.2);
    add(Bark::plaited,{.20,.155,.11},{.03,.02,.014},{.29,.25,.19},.5,1.2,.4); add(Bark::fleshy,{.11,.20,.10},{.03,.05,.025},{.34,.42,.38},.5,.6); add(Bark::fibrous,{.13,.075,.04},{.022,.013,.009},{.24,.16,.09},.5,1.0,.2); add(Bark::fissured,{.045,.05,.06},{.012,.013,.02},{.1,.5,.45},.7,1.2); all.back().rind.glow=1;
    return all;
}
/// Bodies without wood: each form at least once, some as the Earth has them, some as it never had. BARK=1 in the environment: trunks for the barks instead.
inline std::vector<aiverse::genesis::flora::Genome> samplesFlesh() {
    using namespace aiverse::genesis::flora; if (std::getenv("BARK")) return samplesBark(); std::vector<Genome> all;
    const auto add=[&](Form form, double height, double wide, V skin, V inside, V mark, Bark kind, double tile, auto&& more) { Genome g; g.seed=all.size()*7+101; g.wood.present=false; g.leaf.present=false; auto& f=g.flesh; f.form=form; f.height=height; f.wide=wide; f.skin=skin; f.inside=inside; f.mark=mark; g.rind.kind=kind; g.rind.tile=tile; more(g,g.flesh); all.push_back(g); };
    add(Form::cap,.22,.40,{.42,.045,.02},{.66,.60,.46},{.72,.68,.55},Bark::fibrous,.10,[](auto& g, auto& f) { g.rind.rough=.2; f.count=4; f.ribs=16; f.pattern=Pattern::spotted; f.gloss=.28; f.ragged=.15; });
    add(Form::cap,2.6,.46,{.17,.24,.30},{.30,.55,.50},{.08,.65,.55},Bark::fibrous,.6,[](auto& g, auto& f) { g.rind.patch={.4,.45,.45}; f.count=3; f.joints=3; f.ribs=14; f.curve=.6; f.thin=.7; f.ragged=.4; f.shine=.6; f.pattern=Pattern::striped; f.glow=1; });
    add(Form::column,5.5,.075,{.095,.16,.075},{.5,.35,.25},{.35,.22,.10},Bark::fleshy,.35,[](auto& g, auto& f) { g.rind.patch={.30,.36,.31}; f.ribs=13; f.depth=.30; f.branch=.7; f.spines=.55; f.gloss=.5; f.lean=.03; f.curve=.1; });
    add(Form::pads,1.5,.75,{.13,.22,.10},{.5,.3,.2},{.5,.32,.12},Bark::fleshy,.4,[](auto& g, auto& f) { g.rind.patch={.32,.42,.36}; f.joints=4; f.branch=.55; f.spines=.4; f.count=2; });
    add(Form::barrel,.55,.52,{.10,.17,.07},{.5,.3,.2},{.60,.38,.10},Bark::fleshy,.3,[](auto&, auto& f) { f.ribs=21; f.depth=.28; f.spines=.8; f.count=3; });
    add(Form::bladder,3.2,.20,{.40,.16,.22},{.75,.55,.35},{.35,.05,.12},Bark::fibrous,.4,[](auto&, auto& f) { f.curve=.8; f.branch=.7; f.ribs=8; f.depth=.12; f.shine=.8; f.gloss=.25; f.thin=.6; f.spines=.3; });
    add(Form::bladder,4.0,.18,{.55,.42,.16},{.80,.62,.30},{.42,.12,.03},Bark::fleshy,.3,[](auto&, auto& f) { f.curve=.2; f.count=6; f.joints=3; f.shine=.7; f.gloss=.3; f.thin=.7; f.pattern=Pattern::spotted; });
    add(Form::cup,.42,.24,{.24,.30,.09},{.52,.42,.20},{.36,.03,.035},Bark::fleshy,.15,[](auto& g, auto& f) { g.rind.patch={.35,.12,.08}; f.curve=.55; f.joints=2; f.count=5; f.ribs=6; f.depth=.12; f.pattern=Pattern::veined; f.gloss=.3; f.shine=.6; f.thin=.7; });
    add(Form::tube,1.1,.50,{.38,.20,.42},{.55,.30,.12},{.85,.55,.18},Bark::corky,.35,[](auto& g, auto& f) { g.rind.rough=.4; g.rind.patch={.55,.38,.55}; f.branch=.6; f.lean=.3; f.ragged=.2; f.curve=.3; f.pattern=Pattern::flushed; });
    add(Form::sail,1.9,.42,{.34,.06,.13},{.60,.30,.20},{.55,.24,.10},Bark::fibrous,.3,[](auto&, auto& f) { f.count=3; f.joints=3; f.ribs=9; f.shine=.9; f.ragged=.35; f.pattern=Pattern::veined; f.curve=.3; f.depth=.25; });
    add(Form::coil,2.2,.45,{.13,.20,.06},{.4,.3,.2},{.36,.40,.12},Bark::fibrous,.25,[](auto& g, auto& f) { g.rind.patch={.35,.20,.08}; f.count=5; f.branch=.6; f.spines=.35; f.curve=.3; f.lean=.35; });
    add(Form::coral,.9,.62,{.55,.17,.07},{.6,.4,.3},{.80,.62,.38},Bark::fleshy,.15,[](auto&, auto& f) { f.joints=5; f.branch=.4; f.ragged=.5; f.curve=.5; f.gloss=.5; });
    add(Form::bracket,1.0,.40,{.30,.17,.08},{.70,.62,.48},{.09,.05,.035},Bark::corky,.8,[](auto& g, auto& f) { g.rind.moss=.6; g.rind.deep={.03,.02,.015}; f.branch=.7; f.joints=2; f.ragged=.35; f.thin=.35; });
    add(Form::lattice,.35,.48,{.62,.10,.035},{.45,.05,.03},{.7,.3,.1},Bark::corky,.12,[](auto& g, auto& f) { g.rind.rough=.35; g.rind.patch={.75,.30,.12}; f.ribs=18; f.depth=.30; f.ragged=.3; f.gloss=.3; f.count=2; });
    add(Form::cushion,.35,1.3,{.10,.19,.045},{.3,.3,.2},{.30,.36,.10},Bark::fibrous,.4,[](auto&, auto& f) { f.ragged=.4; f.count=3; f.shine=.4; f.gloss=.55; });
    add(Form::puff,.16,.52,{.55,.47,.35},{.20,.13,.07},{.25,.17,.10},Bark::plates,.12,[](auto& g, auto& f) { g.rind.rough=.35; g.rind.patch={.66,.60,.48}; f.count=6; f.spines=.5; f.ragged=.5; });
    // Not of the Earth.
    add(Form::column,9,.10,{.16,.10,.22},{.5,.3,.4},{.10,.60,.52},Bark::scales,.7,[](auto& g, auto& f) { g.rind.patch={.34,.22,.40}; f.joints=7; f.branch=.35; f.curve=.8; f.lean=.12; f.ribs=6; f.depth=.22; f.count=4; });
    add(Form::lattice,2.6,.42,{.20,.33,.30},{.12,.50,.45},{.10,.75,.60},Bark::fissured,.7,[](auto& g, auto& f) { g.rind.patch={.4,.55,.5}; g.rind.deep={.03,.06,.06}; f.ribs=30; f.depth=.22; f.joints=2; f.curve=.6; f.thin=.3; f.ragged=.5; f.pattern=Pattern::striped; f.glow=.8; });
    add(Form::cap,7.5,.38,{.30,.20,.09},{.62,.40,.18},{.50,.12,.05},Bark::plaited,1.4,[](auto& g, auto& f) { g.rind.moss=.45; g.rind.patch={.38,.30,.2}; f.branch=.8; f.ribs=0; f.pattern=Pattern::flushed; f.ragged=.3; f.count=2; f.curve=.4; f.thin=.2; });
    { Genome g; g.seed=909; g.leaf.present=false; g.wood.height=6; g.wood.radius=.42; g.rind.moss=.45; auto& f=g.flesh; f.form=Form::bracket; f.height=.7; f.wide=.5; f.count=9; f.skin={.52,.24,.05}; f.inside={.70,.55,.30}; f.mark={.62,.40,.14}; f.thin=.5; f.ragged=.4; f.joints=2; all.push_back(g); }
    return all;
}
}
