#pragma once
// GENESIS plant life on the engine's Terra (TerraWeave): wind, seasons and grass of the planet's
// plant plans (PlantLife.h) as the plain structs TerraWeave already draws with.
//
//   forestWind      -> terraweave::ForestWindState   (ForestScene::setWind): planet wind vector,
//                      gusts, sway cycle from the canopy's own frequency, lean at the planet's
//                      wind equal to the plan's lean, branch flex from the stem
//   canopyHabit     -> terraweave::CanopyHabit       (TreeProfile::canopyHabit): deciduous where
//                      the biome has a frost or dry season and the plan has broad leaves
//   canopyPhenology -> terraweave::CanopyPhenology   (ForestScene::setPhenology): cover of
//                      deciduous and evergreen crowns now, foliage tint of the month (autumn
//                      colour, blossom, winter darkening, snow) relative to the plan's colour
//   seasonGrass     -> terraweave::GrassSpecies      (meadow species): straw share, seed heads
//                      while green, wind flex from the planet; call it on the species as
//                      authored for summer (it scales its head share); snow is Terra's snow bridge
//   plantWind, foliageTint, plantState, bare -> one plan's ForestScene: its bend in Terra's units,
//                      the month's leaf colour itself, each plant's size and leaf fall
//   windMps         -> the same wind as metres per second for render::wind::SceneWind
//   windScale...    -> SceneWind::metresPerMps / ForestScene hierarchical wind scale from the swing
//
// Everything stays integer and renderer-free; the TerraWeave headers used here are plain data.
// Terra's tint multiplies 8-bit display colours, so tints are display-space ratios, capped at
// Terra's 2000 permille.
#include "PlantLife.h"
#include "engine/world/TerraWeaveArbor.h"
#include "engine/world/TerraWeaveGrassSpecies.h"
#include "engine/world/TerraWeavePhenology.h"
#include "engine/world/TerraWeaveWind.h"
#include <algorithm>
#include <array>
#include <cstdint>

namespace aiverse::genesis::plantlife::terra {
namespace tw=aiverse::terraweave;

// ---- wind --------------------------------------------------------------------
// The wind blowing toward air.directionTenths (from north, clockwise), with Terra's axes:
// +x east, +z south (north is -z, as in the scenes).
struct Mps { I xMilli=0, zMilli=0, gustPermille=0; };
inline Mps windMps(const Air& a) {
    Mps m;
    m.xMilli=a.speedMms*biome::sinT(a.directionTenths)/biome::unit;
    m.zMilli=-a.speedMms*biome::cosT(a.directionTenths)/biome::unit;
    m.gustPermille=std::clamp<I>(a.gustPermille,0,1000);
    return m;
}

// ticksPerSecond: the host tick that drives forestTreeLean (ForestScene's authoritative tick).
inline tw::ForestWindState forestWind(const Air& a,const Plan& canopy,I ticksPerSecond) {
    tw::ForestWindState w;
    const auto m=windMps(a);
    // Terra caps the wind vector at 50 m/s.
    I x=m.xMilli/10, z=m.zMilli/10;   // cm/s
    const I len=isqrt(x*x+z*z);
    if (len>5000) { x=x*5000/len; z=z*5000/len; }
    w.xCmPerSec=int32_t(x); w.zCmPerSec=int32_t(z);
    w.gustPermille=uint32_t(m.gustPermille);
    const auto s=sway(canopy,a);
    // One sway cycle at the canopy's natural frequency.
    const I tps=std::clamp<I>(ticksPerSecond,1,1000);
    w.cycleTicks=uint32_t(std::clamp<I>(tps*1000000/std::max<I>(s.frequencyMilliHz,1)/1000,8,4096));
    // forestTreeLean is the root lean only: maxLean x speed / 50 m/s at the mean, capped by
    // Terra at 3 degrees for 50 m/s. Ask for the plan's steady lean at the planet's wind; Terra's
    // cap keeps strong-wind planets within its bounds (the swing goes to the GPU rig, below).
    const I leanMilliDeg=s.leanMrad*57296/1000;
    w.maxLeanMilliDegrees=uint32_t(len>0 ? std::clamp<I>(leanMilliDeg*5000/std::max<I>(std::min<I>(len,5000),1),0,3000) : 0);
    // Woody crowns bend in their branches; stiff succulent columns barely; herbs all over.
    switch (canopy.stem) {
        case Stem::woody: w.branchFlexPermille=canopy.leaf==Leaf::needle ? 450 : 600; break;
        case Stem::succulent: w.branchFlexPermille=100; break;
        case Stem::herbaceous: case Stem::flexible: w.branchFlexPermille=1000; break;
    }
    tw::validateForestWind(w);
    return w;
}

// The swing of the GPU wind rig (render::wind::SceneWind::metresPerMps, ForestScene's
// hierarchical wind scale): crown-tip displacement per m/s of wind, from the plan's swing at
// the planet's wind. Earth's 24 m tree: about 0.16 m per m/s; Terra accepts up to 0.5.
inline I windScaleMicroMetresPerMps(const Plan& p,const Air& a) {
    const auto s=sway(p,a);
    const I tip=std::max<I>(p.heightMm,1)*s.swingMrad/1000;          // mm at the mean wind
    return std::clamp<I>(tip*1000/std::max<I>(a.speedMms,1)*1000,0,500000);   // micrometres per m/s
}

// ---- trees -------------------------------------------------------------------
inline tw::CanopyHabit canopyHabit(const Plan& p,const Calendar& c) {
    return deciduous(p,c) ? tw::CanopyHabit::Deciduous : tw::CanopyHabit::Evergreen;
}

namespace detail {
// Display-space ratio of two linear colour channels, (now / base)^(1/2.2), taken as the square
// root (exponent 0.5 for 0.45: within 6 % over Terra's 0..2 range).
inline I ratioPermille(I nowLinear,I baseLinear) {
    if (nowLinear==baseLinear) return 1000;   // dark pigments (red dwarfs) have channels below 10
    return std::clamp<I>(sqrtP(std::clamp<I>(nowLinear,0,1000)*1000/std::max<I>(baseLinear,5)),0,2000);
}
inline std::array<I,3> blend(const std::array<I,3>& a,const std::array<I,3>& b,I t) {
    t=std::clamp<I>(t,0,1000);
    return {a[0]+(b[0]-a[0])*t/1000,a[1]+(b[1]-a[1])*t/1000,a[2]+(b[2]-a[2])*t/1000};
}
}

// The foliage colour a crown shows now (linear thousandths): the month's colour, blossom on
// flowering crowns, then snow.
inline std::array<I,3> crownColor(const Plan& p,const Phase& ph) {
    auto c=ph.color;
    if (ph.bloomPermille>0 && (p.habit==Habit::branched || p.layer==Layer::shrub))
        c=detail::blend(c,detail::blend(ph.bloomColor,{1000,1000,1000},200),ph.bloomPermille*85/100);
    return detail::blend(c,{830,860,900},ph.crownSnowPermille*8/10);
}

// broadleaf: the deciduous (or evergreen broad) canopy plan and its phase; evergreen: the
// evergreen plan (needles etc.) and its phase, or the same as broadleaf when the planet has one
// canopy. Terra has one tint for all crowns, so it follows the broadleaf crowns, which change most.
inline tw::CanopyPhenology canopyPhenology(const Plan& broadleaf,const Phase& broad,const Plan& evergreen,const Phase& ever) {
    tw::CanopyPhenology out;
    out.broadleafCoverPermille=uint32_t(std::clamp<I>(broad.deciduous ? broad.leafPermille : 1000,0,1000));
    out.evergreenCoverPermille=uint32_t(std::clamp<I>(ever.leafPermille,0,1000));
    const auto now=crownColor(broadleaf,broad);
    out.tintRPermille=uint32_t(detail::ratioPermille(now[0],broadleaf.leafColor[0]));
    out.tintGPermille=uint32_t(detail::ratioPermille(now[1],broadleaf.leafColor[1]));
    out.tintBPermille=uint32_t(detail::ratioPermille(now[2],broadleaf.leafColor[2]));
    (void)evergreen;
    tw::validateCanopyPhenology(out);
    return out;
}
inline tw::CanopyPhenology canopyPhenology(const Plan& canopy,const Phase& ph) { return canopyPhenology(canopy,ph,canopy,ph); }

// ---- grass -------------------------------------------------------------------
// Season and wind on one meadow species built from the ground layer: dry blades as growth stops,
// flowering stems for flowering herbs, flex from the planet's wind relative to Earth's.
inline void seasonGrass(tw::GrassSpecies& g,const Plan& ground,const Phase& ph,const Air& a) {
    const I dry=1000-std::clamp<I>(ph.greenPermille,0,1000);
    g.dryPermille=uint32_t(std::clamp<I>(std::max<I>(60,dry),0,1000));
    // Seed heads stand while the grass is green (the species' own share), flowering herbs add
    // their bloom; buried or dormant grass carries none.
    if (g.head!=tw::GrassHead::None) {
        const I heads=I(g.headPermille)*std::clamp<I>(ph.greenPermille,0,1000)/1000*(1000-std::clamp<I>(ph.crownSnowPermille,0,1000))/1000;
        g.headPermille=uint32_t(std::clamp<I>(heads+(flowers(ground) ? ph.bloomPermille*30/100 : 0),0,1000));
    }
    const auto s=sway(ground,a);
    // Earth grass swings 200 mrad: flex 1000.
    g.flexPermille=uint32_t(std::clamp<I>(s.swingMrad*1000/200,100,2000));
    tw::validateGrassMeadow(tw::GrassMeadow{{g}});
}

// ---- a stand of one plan --------------------------------------------------------
// For a ForestScene that holds a single plan (examples/scene/Terra.h keeps one scene per layer, so
// spruces do not turn red with the bushes under them).

// The wind of the moment as Terra's state, with the plan's own bend instead of the wind's speed: Terra
// turns a vector of 50 m/s into 3 degrees of root lean, or into 3.5 m of the wind rig's reach at a
// scale of 0.07 m per m/s, so the vector is the plan's bend in those units.
//   rigged: trees with Terra's hierarchical wind. A twig tip moves with its trunk, branch and twig
//           (flex 0.35 + 0.75 + 1.1 of the default WindProfile), together the plan's lean + swing.
//   else:   whole-plant lean about the root (fronds, columns, rosettes), leaves flutter on top.
inline tw::ForestWindState plantWind(const Air& a,const Plan& p,I ticksPerSecond,bool rigged) {
    auto w=forestWind(a,p,ticksPerSecond);
    const auto s=sway(p,a);
    I v=0;   // cm/s of Terra's vector
    if (rigged) {
        // The rig slides vertices sideways and keeps no branch lengths, so storms saturate toward 90 mrad:
        // beyond that low branches and small bushes stretch instead of bending.
        I bend=s.leanMrad+s.swingMrad;
        if (bend>50) bend=50+(bend-50)*40/(bend-50+40);
        const I tipMm=std::max<I>(p.heightMm,1)*bend/1000;
        v=tipMm*100/154;                                      // tip / 2.2 / 0.07 m per m/s, in cm/s
        w.branchFlexPermille=1000;                            // the profile's own flex, not a second one
        // The trunk's wave runs 0.6 + 1.4 x stiffness 0.85 times the rig's phase.
        w.cycleTicks=uint32_t(std::clamp<I>(I(w.cycleTicks)*1790/1000,8,4096));
    } else v=s.leanMrad*57296/1000*5000/3000;
    w.maxLeanMilliDegrees=3000;
    v=std::clamp<I>(v,1,4990);                                // never 0: Terra swaps shaders when the wind stops
    w.xCmPerSec=int32_t(v*biome::sinT(a.directionTenths)/biome::unit);
    w.zCmPerSec=int32_t(-v*biome::cosT(a.directionTenths)/biome::unit);
    if (w.xCmPerSec==0 && w.zCmPerSec==0) w.xCmPerSec=1;
    tw::validateForestWind(w);
    return w;
}

// The foliage colour itself as Terra's tint, for leaves authored as a neutral grey of `neutral`
// (linear permille). A ratio to the summer colour cannot say autumn: Terra caps tints at 2 and
// materials at 1, while a dark green leaf turning red gains tenfold in red.
inline tw::CanopyPhenology foliageTint(const Plan& p,const Phase& ph,I neutral) {
    tw::CanopyPhenology out;
    const auto now=crownColor(p,ph);
    const auto t=[&](I c) { return uint32_t(std::clamp<I>(c*1000/std::max<I>(neutral,1),1,2000)); };
    out.tintRPermille=t(now[0]); out.tintGPermille=t(now[1]); out.tintBPermille=t(now[2]);
    tw::validateCanopyPhenology(out);
    return out;
}

// One plant of a stand: its size against the drawn full size and whether it has shed its leaves.
// Terra derives size and foliage from age, so the age says the size (250..1000 permille), and a
// bare tree is one at the end of its foliage (aging 1000), which leaves its size alone.
inline tw::PlantEnvironment plantState(I sizePermille,bool bare) {
    tw::PlantEnvironment e;
    e.matureTicks=1000;
    e.ageTicks=uint64_t(std::clamp<I>((sizePermille-250)*1000/750,1,1000));
    if (bare) e.lifespanTicks=e.ageTicks;
    return e;
}
// Leaves fall tree by tree: is this one bare while the stand carries `leafPermille` of its foliage?
inline bool bare(const Phase& ph,std::uint64_t key) {
    return ph.deciduous && I(plantlife::detail::mixBits(key^0x6c656166ULL)%1000)>=ph.leafPermille;
}

} // namespace aiverse::genesis::plantlife::terra
