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
inline std::vector<aiverse::genesis::flora::Genome> samplesFlesh() { if (std::getenv("BARK")) return samplesBark(); return samplesBark(); }
}
