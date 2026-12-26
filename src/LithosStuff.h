#pragma once
// GENESIS, what the rock of a planet (Lithos.h) gives to those who build and smelt: which walls can be made of it, how strong they are and what they cost against the Earth, and how much of
// each metal there is.
//
//   const auto w=lithos::walls(planet);  w[int(fabric::Kind::Ashlar)].press      // times the number of fabric::kPhysics
//   metals::World m; m.rich=lithos::rich(planet);                                // ores out of its own crust
//
// Strength follows the stiffness of the minerals: a stone breaks at its longest crack, at sqrt(stiffness*face/crack) [Griffith], and the price of a new face goes with the stiffness. The Earth comes out as 1
// everywhere, so what was set by the Earth's masonry stays true for it. What grows (wood, bone, thread) is not asked here.
#include "Fabric.h"
#include "Lithos.h"

namespace aiverse::genesis::lithos {
/// All against the same stuff on the Earth. there: it can be had at all; heat: force of its fire; hours: work of hands; clear: of glass, one can look through it.
struct Wall { bool there=true, clear=true; double press=1, pull=1, stiff=1, dense=1, heat=1, hours=1, leads=1; const char* why=""; };
using Walls=std::array<Wall,std::size_t(fabric::Kind::count)>;

/// GPa and kg/m3 of the minerals [handbooks of rock physics, rounded], in the order of Grain.
struct Hard { double stiff, dense; };
inline constexpr std::array<Hard,kGrains> kHard{{{96,2650},{70,2560},{75,2620},{105,2760},{170,3350},{195,3500},{190,4750},{120,3200}}};
/// Between all pressed alike and all bent alike (Hill).
inline Hard hard(const Rock& r) { const auto g=grains(r); double v=0, m=0, up=0, down=0; for (std::size_t i=0;i<g.size();++i) { const double part=g[i]/kHard[i].dense; v+=part; m+=g[i]; up+=part*kHard[i].stiff; down+=part/kHard[i].stiff; } return {.5*(up/v+v/down),m/v}; }
/// How well earth holds together: a fifth of clay is best, less does not bind, more cracks as it dries.
// GIVEN(lithos-clay): a fifth, and the root by which cracks weaken it; by the water its clay takes up.
inline double binds(double clay) { return clay<.2 ? clay/.2 : std::sqrt(.2/clay); }

inline Walls walls(const Planet& p) {
    using fabric::Kind; Walls o{}; const auto& e=earth(); const auto at=[&](Kind k) -> Wall& { return o[std::size_t(k)]; }; const auto rock=hard(p.crust), ours=hard(e.crust), melt=hard(p.basalt), ourMelt=hard(e.basalt);
    for (Kind k:{Kind::Rubble,Kind::Ashlar,Kind::Hewn}) { auto& w=at(k); w.press=w.pull=w.stiff=rock.stiff/ours.stiff; w.dense=rock.dense/ours.dense; w.hours=w.press; }      // harder stone is slower to cut
    { auto& w=at(Kind::Cast); w.press=w.pull=w.stiff=melt.stiff/ourMelt.stiff; w.dense=melt.dense/ourMelt.dense; w.heat=(flowsK(p.basalt)-290)/(flowsK(e.basalt)-290); }
    const bool clay=p.soil.clay>.03; const double bind=binds(p.soil.clay)/binds(e.soil.clay); for (Kind k:{Kind::Cob,Kind::Adobe,Kind::Rammed}) { auto& w=at(k); w.there=clay; w.press=w.pull=w.stiff=std::clamp(bind,.1,1.6); if (!clay) w.why="no clay to hold it together"; }
    // Bricks bake at a share of the heat at which their earth would run.
    for (Kind k:{Kind::Fired,Kind::Glaze}) { auto& w=at(k); w.there=clay; w.heat=(.77*flowsK(p.soil.of)-290)/(.77*flowsK(e.soil.of)-290); if (!clay) w.why="no clay to burn"; }
    const double lime=p.soil.lime; for (Kind k:{Kind::Lime,Kind::Plaster,Kind::Concrete,Kind::Reinforced}) { auto& w=at(k); w.there=lime>.05; w.hours=1/std::clamp(lime,.25,1.); if (!w.there) w.why="no limestone: no water ever laid it down"; }
    { auto& w=at(Kind::Gypsum); w.there=p.soil.sulfate>.05; if (!w.there) w.why="no dried sea left it"; }
    // Window glass wants quartz sand and soda. Without them rock itself is melted; its iron makes the glass dark.
    { auto& w=at(Kind::Glass); if (p.soil.quartz>.05 && p.soil.salt>.02) w.hours=std::clamp(have(e,Na)/std::max(have(p,Na),.05),1.,5.); else { const auto g=hard(p.crust); w.heat=(flowsK(p.crust)-290)/(1391.-290); w.dense=g.dense/2650; w.clear=p.crust[Fe]<1.5; w.why=w.clear ? "melted from bare rock" : "melted from bare rock, dark with iron"; } }
    return o;
}
/// A stuff as the rock of that planet gives it: fabric::kPhysics on the Earth. Where walls[k].there is false nobody has it.
inline fabric::Physics of(const Walls& walls, fabric::Kind k) { auto q=fabric::kPhysics[std::size_t(k)]; const auto& w=walls[std::size_t(k)]; q.press*=w.press; q.pull*=w.pull; q.stiff*=w.stiff; q.dense*=w.dense; q.leads*=w.leads; q.making*=w.heat; q.hours*=w.hours; q.clear=q.clear && w.clear; return q; }
/// Metals.h, World::rich: what this crust holds against the Earth's. Metals that Lithos.h does not follow stay 0 and are reckoned as before.
inline std::array<double,metals::kMetals> rich(const Planet& p) {
    using metals::Metal; std::array<double,metals::kMetals> o{}; constexpr std::pair<Metal,Element> all[]{{Metal::Iron,Fe},{Metal::Aluminium,Al},{Metal::Magnesium,Mg},{Metal::Titanium,Ti},{Metal::Manganese,Mn},{Metal::Chromium,Cr},{Metal::Nickel,Ni},{Metal::Copper,Cu},{Metal::Zinc,Zn}}; for (const auto& [m,e]:all) o[std::size_t(m)]=std::max(have(p,e),1e-6); return o;
}
} // namespace aiverse::genesis::lithos
