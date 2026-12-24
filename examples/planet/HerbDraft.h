#pragma once
// TO BE THROWN AWAY: a hand-made herbarium behind the call of src/Herbarium.h, for as long as that one is on its way. Herbs.h is its only reader:
// include the real one there and delete this file.
#include "../../src/Biome.h"
#include "../../src/Flora.h"

namespace aiverse::genesis::herbarium {
using flora::V;
struct Input { biome::Planet planet; std::uint64_t seed=1; double starK=5772, airKg=1.2; V soil{.18,.12,.08}, sand{.3,.24,.16}, cover{.06,.1,.03}; };
enum class Storey { emergent, roof, middle, understorey, shrub, floor, shore, climber, guest };
struct Species { flora::Genome genome; Storey storey=Storey::roof; std::string name, line; double share=1, tallM=10, wideM=5, warmFrom=-60, warmTo=80; int open=0; bool bush=false; };

inline std::vector<Species> make(const Input& in, int most=16) {
    using namespace flora; std::vector<Species> all; const auto seed=[&](int n) { return in.seed*31+std::uint64_t(n)*7919+5; };
    const auto add=[&](Storey storey, double share, double tall, double wide, auto&& shape) { Species s; s.genome.seed=seed(int(all.size())); s.storey=storey; s.share=share; s.tallM=tall; s.wideM=wide; s.bush=tall<4; s.genome.wood.height=tall; shape(s.genome); all.push_back(s); };
    add(Storey::roof,.6,30,14,[](Genome& g) { g.wood.radius=.55; g.wood.root=Root::buttress; g.wood.outline=Outline::umbrella; g.wood.lianas=.5; g.wood.guests=.5; g.leaf.length=.22; g.leaf.top={.035,.10,.025}; g.rind.kind=Bark::plates; g.rind.base={.20,.15,.11}; g.rind.moss=.4; });
    add(Storey::roof,.4,24,10,[](Genome& g) { g.wood.radius=.38; g.wood.root=Root::stilts; g.wood.outline=Outline::tiers; g.leaf.compound=Compound::pinnate; g.leaf.length=.5; g.leaf.top={.10,.045,.07}; g.leaf.under={.16,.06,.09}; g.rind.kind=Bark::smooth; g.rind.base={.30,.24,.19}; });
    add(Storey::emergent,1,44,17,[](Genome& g) { g.wood.radius=.95; g.wood.root=Root::buttress; g.leaf.length=.16; g.leaf.top={.028,.075,.045}; g.rind.kind=Bark::fissured; g.rind.base={.17,.11,.08}; });
    add(Storey::understorey,1,8,5,[](Genome& g) { g.wood.radius=.13; g.wood.axis[0].count=0; g.wood.orders=0; g.leaf.tuft=true; g.leaf.compound=Compound::frond; g.leaf.length=2.6; g.leaf.leaflets=28; g.leaf.top={.06,.13,.025}; g.rind.kind=Bark::fibrous; });
    add(Storey::shrub,.65,2.4,2.2,[](Genome& g) { g.wood.radius=.03; g.wood.trunks=4; g.wood.orders=1; g.leaf.blade=Blade::heart; g.leaf.length=.45; g.leaf.top={.045,.12,.05}; g.leaf.pattern=Pattern::veined; });
    add(Storey::shrub,.35,1.9,1.5,[](Genome& g) { g.wood.present=false; g.leaf.present=false; g.flesh.form=Form::cap; g.flesh.height=1.9; g.flesh.wide=.45; g.flesh.count=3; g.flesh.skin={.42,.20,.10}; g.flesh.glow=.6; g.rind.kind=Bark::fleshy; g.rind.base={.55,.42,.30}; });
    add(Storey::floor,.5,.55,.7,[](Genome& g) { g.wood.present=false; g.leaf.compound=Compound::frond; g.leaf.length=.6; g.leaf.top={.05,.14,.03}; });
    add(Storey::floor,.3,.30,.4,[](Genome& g) { g.wood.present=false; g.leaf.blade=Blade::round; g.leaf.length=.12; g.leaf.top={.11,.05,.09}; });
    add(Storey::floor,.2,.18,.25,[](Genome& g) { g.wood.present=false; g.leaf.present=false; g.flesh.form=Form::puff; g.flesh.height=.18; g.flesh.count=5; g.flesh.skin={.5,.42,.30}; });
    if (int(all.size())>most) all.resize(std::size_t(most)); return all;
}
} // namespace aiverse::genesis::herbarium
