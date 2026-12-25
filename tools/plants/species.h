// Trees the engine's Terra has no form for, grown by it all the same. The header goes in before a tool of Terra and stands in
// for its list of species, its leaves and its growth; everything else is the engine's.
//
//   clang++ -std=c++20 -O2 -I$AIVERSE_ROOT -include tools/plants/species.h $AIVERSE_ROOT/tools/terrain/plants.cpp -pthread -o plants
//   ./plants --out DIR --species baobab
//
// near.cpp and wood.cpp take it the same way.
#pragma once
#include "engine/world/TerraWeaveArborForms.h"
#include "engine/world/TerraWeaveLeafForm.h"
#include "otherworld.h"
#include <array>
#include <cmath>
#include <string_view>

namespace aiverse::terraweave {

/// The species that was asked for last: a tool that wants fronds of one of ours grows no palm in the same run.
inline std::string_view& genesisAsked() { static std::string_view name; return name; }
inline LeafForm genesisLeaf(std::string_view name) {
    if (LeafForm f; otherworld::leaf(name,genesisAsked(),f)) return f;
    if (name!="baobab") return leafForm(name);
    // Adansonia digitata: five to seven leaflets with whole edges on one stalk, glossy above.
    LeafForm f; f.lengthCm=11.5f; f.widthCm=4.6f; f.petioleCm=0; f.widest=.60f; f.shoulder=.82f; f.veins=12; f.veinRise=.65f; f.gloss=.5f; f.curl=.3f; f.fingers=6;
    return f;
}

} // namespace aiverse::terraweave
#define leafForm genesisLeaf
#include "engine/world/TerraWeaveCardSprig.h"      // draws the leaves above
namespace aiverse::terraweave {

inline const std::array<ArborSpecies,2>& genesisSpecies() {
    static const auto all=[] {
        std::array<ArborSpecies,2> out; ArborGrowthForm f;
        // Adansonia digitata: a bottle of a trunk, few heavy limbs from its top, a flat wide crown with much sky in it.
        f.heightCm=1500; f.crownRadiusCm=820; f.trunkRadiusCm=190; f.crownBasePermille=430; f.bolePermille=440; f.masses=17; f.massPermille=300; f.lights=3400; f.hollowPermille=350;
        f.limbs=7; f.limbLengthPermille=300; f.limbRisePermille=800; f.stepCm=32; f.wanderPermille=260; f.droopPermille=20; f.leanPermille=30; f.twigs=2; f.twigCm=36; f.twigRisePermille=400;
        out[0]={"baobab","baobab","baobab_bark",f,1000};
        f={}; // The one great tree of a field (examples/planet/Vale.h), three hundred years in the open: a short bole on wide roots, limbs that leave it low and
        // go far, a crown of many separate domes with sky between them. Leaves of an oak in their true size, on cards that show a bough each.
        f.heightCm=2550; f.crownRadiusCm=1480; f.trunkRadiusCm=125; f.crownBasePermille=150; f.bolePermille=190; f.masses=34; f.massPermille=235; f.lights=15000; f.hollowPermille=330;
        f.limbs=7; f.limbLengthPermille=400; f.limbRisePermille=420; f.stepCm=36; f.wanderPermille=230; f.droopPermille=30; f.leanPermille=30; f.twigs=2; f.twigCm=40; f.twigRisePermille=260;
        out[1]={"elder","oak","oak_bark",f,370,{1,1,1},14,3300};
        return out;
    }();
    return all;
}
inline const ArborSpecies* genesisFind(std::string_view name) {
    static const auto others=otherworld::species(); genesisAsked()="";
    for (const auto& s:genesisSpecies()) if (s.name==name) return &s;
    for (const auto& s:others) if (s.name==name) { genesisAsked()=s.name; return &s; }
    return findArborSpecies(name);
}
/// A trunk as wide as a room shows its corners: more of them, and fewer cards for its thin crown.
inline GrownTierSettings genesisTier(const ArborSpecies& s, TreeLOD level, float cardCm) {
    auto tier=speciesTier(s,level,cardCm); if (s.name=="baobab") { tier.sides*=2; tier.sprigs=tier.sprigs*82/100; }
    if (s.name=="elder") {      // it stands alone, so it may cost what a grove does
        const bool high=level==TreeLOD::High, medium=level==TreeLOD::Medium; tier.sprigs=high ? 12900 : medium ? 8800 : 1500; tier.grow=high ? .52f : medium ? .62f : .9f; tier.sides=high ? 18 : medium ? 12 : 6; tier.stride=high ? 2 : medium ? 3 : 6; tier.thinnestCm=high ? 5.f : medium ? 3.4f : 9; tier.thinnestShare=1;
    }
    const auto shape=otherworld::shapeOf(s.form); if (s.name=="redwood" || shape==otherworld::Cloud || shape==otherworld::Woven) tier.sides=tier.sides*3/2;
    if (shape==otherworld::Column) { tier.sides*=2; tier.thinnestCm=1; tier.stride=std::max(1u,tier.stride*2/3); } return tier;
}
/// A trunk wider than a twelfth of the height is a store of water: it keeps its width up to the limbs, and they taper fast.
inline ArborGrowth genesisGrow(const ArborGrowthForm& form, std::uint64_t seed) {
    if (otherworld::shapeOf(form)) return otherworld::grow(form,seed);
    ArborGrowth g=growArbor(form,seed); const float fat=float(form.trunkRadiusCm);
    const float bole=float(form.heightCm)*float(form.bolePermille)*.001f;
    if (fat*12<float(form.heightCm)) {
        // An old tree in the open: the bole swells where its limbs leave it, and none is so wide that its foot shows beside the bole.
        if (fat*24>float(form.heightCm)) for (auto& n:g.nodes) {
            const float y=float(n.y)*.1f, own=float(n.radiusUm)*.0001f; const bool trunk=n.chain==0 && y<bole*1.02f;
            n.radiusUm=std::int32_t((trunk ? std::max(own,fat*(1-.18f*std::clamp(y/bole,0.f,1.f))) : std::min(own,fat*.50f))*10000);
        }
        return g;
    }
    const double total=double(g.nodes[0].load);
    for (auto& n:g.nodes) {
        const float y=float(n.y)*.1f, share=float(double(n.load)/total), limb=fat*.95f*std::pow(share,.60f);
        // Widest at a third of its height, a neck under the limbs.
        const float t=std::clamp(y/bole,0.f,1.f), bottle=fat*(.90f+.10f*std::sin(std::min(1.f,t*3)*1.5708f)-.40f*t*t*t);
        const bool trunk=n.chain==0 && y<bole*1.01f && std::hypot(float(n.x),float(n.z))*.1f<fat;
        n.radiusUm=std::int32_t(std::max(.13f,trunk ? std::max(bottle,limb) : std::min(limb,fat*.36f))*10000);
    }
    for (int i:{0,1}) { g.nodes[i].y-=i ? 100 : 300; g.nodes[i].radiusUm=g.nodes[i].radiusUm*72/100; }     // the roots widen the foot by themselves
    g.form.trunkRadiusCm=std::max(20,form.trunkRadiusCm/3);     // how far up they do, and how round the limbs are
    return g;
}
inline ArborMesh genesisMesh(const ArborGrowth& g, const std::vector<std::int32_t>& owner, const std::vector<ArborSprigPlace>& sprigs, GrownTierSettings s) { return otherworld::mesh(g,owner,sprigs,s,genesisAsked().empty()); }

/// Leaves of a flat storey lie flat too, or their cards would fill the air between the storeys.
inline std::vector<ArborSprigPlace> genesisSprigs(const ArborGrowth& g, const std::vector<std::int32_t>& owner, std::uint32_t variants=4) {
    using namespace grown_detail; auto all=growthSprigs(g,owner,variants); const auto shape=otherworld::shapeOf(g.form);
    if (shape==otherworld::Column) for (auto& s:all) s.scale*=.42f;      // a tuft on the cap, not twigs beside it
    const float keep=shape==otherworld::Terrace ? .16f : shape==otherworld::Skyroof || shape==otherworld::Woven ? .30f : shape==otherworld::Cloud ? .5f : 1.f; if (keep==1) return all;
    for (auto& s:all) if (s.at.y>float(g.form.heightCm)*float(g.form.crownBasePermille)*.00092f) { s.along=normalize(V3{s.along.x,s.along.y*keep+.04f,s.along.z}); s.face=flat(normalize(s.face+V3{0,(1-keep)*2.2f,0}),s.along); s.soft=normalize(s.soft+V3{0,.5f,0}); }
    return all;
}

} // namespace aiverse::terraweave
#define growthSprigs genesisSprigs
#define buildGrownMesh genesisMesh
#define speciesTier genesisTier
#define findArborSpecies genesisFind
#define growArbor genesisGrow
