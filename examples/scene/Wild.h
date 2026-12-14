// The demo scene's planet as a game-scale living world (src/Living.h): the five niche plans
// of the world reply become species, the scene's TerraWeave terrain is the ground, and the
// ecosystem's living genomes are the gene lines the herds sample from. Renderer-free.
#pragma once
#include "Herd.h"
#include "Living.h"

namespace aiverse::genesis::scene {

inline living::Ground wildGround(const Spec& s) {
    const auto t=terrainSettings(s);
    living::Ground g;
    g.height=[t](float x,float z) { return float(tw::heightAtCm(t,std::lround(x*100.f),std::lround(z*100.f)))*.01f; };
    g.sea=float(seaLevelCm(s,t))*.01f;
    return g;
}

// World settings from the planet: gravity (mounts) and plant productivity (ecology, Ecology.h).
inline living::Config wildConfig(const Spec& s,living::Config c={}) {
    c.gravityMg=s.gravityMilliG;
    c.productivityPermille=bodyplan::factors(s.environment).productivity;
    return c;
}

// densityPermille: 1000 = the default game density (src/Living.h `density`).
inline std::vector<living::Species> wildSpecies(const Spec& s,const std::vector<eco::Genome>& grazerLines,I densityPermille=1000) {
    const auto b=behaviors(s);
    std::vector<living::Species> out;
    for (auto n:bodyplan::niches) {
        // A tidally locked world has no seasons: its animals breed all year round (Social.h).
        auto sp=living::species(s.plan(n),b[std::size_t(n)],densityPermille,s.gravityMilliG,s.environment.locked ? 0 : 1000);
        if (n==bodyplan::Niche::grazer) {
            sp.lines=grazerLines;
            // The scene draws the deer template for the herd: keep its size for LOD and spacing.
            sp.lengthMm=std::max<I>(s.anatomy.trunkMm,100);
            sp.heightMm=std::max<I>(s.anatomy.legMm+s.anatomy.depthMm+s.anatomy.neckMm/2,100);
            if (!s.grazerLiving) sp.present=false;
        }
        if (n==bodyplan::Niche::predator) {
            sp.lengthMm=std::max<I>(s.predatorAnatomy.trunkMm,100);
            sp.heightMm=std::max<I>(s.predatorAnatomy.legMm+s.predatorAnatomy.depthMm,100);
            if (!s.grazerLiving) sp.present=false;   // no hunters without prey
        }
        out.push_back(std::move(sp));
    }
    return out;
}

} // namespace aiverse::genesis::scene
