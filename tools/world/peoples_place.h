#pragma once
// What the ground, the plants and the light of a people's planet are like, for the colours of what they build of (src/Fabric.h). Nothing is painted: soil and rock come out of
// Mineral.h, leaves out of Pigment.h. What the table does not say, how old the ground is and how much carbon the air has, is as on the Earth.
#include "../../src/Bred.h"
#include "../../src/Fabric.h"
#include "../../src/Pigment.h"
#include "peoples_table.h"

namespace peoples {
inline fabric::Place place(const Row& r, const cells::Site& s, std::uint64_t site) {
    fabric::Place p; namespace M=mineral; const auto& q=s.place; M::Input in; in.temperatureC=M::I(std::lround(r.warmC)); in.pressurePa=M::I(std::lround(101325*r.atm)); in.oxygenPermille=M::I(std::lround(r.oxygen*1000)); in.oceanPermille=M::I(std::lround(r.sea*1000)); in.rainMm=M::I(std::lround(q.rainMm)); in.liquidWater=q.rainMm>0; in.plants=q.rainMm>150;
    const auto g=M::ground(in); const auto rgb=[](const std::array<M::I,3>& c) { return fabric::Rgb{c[0]/1000.,c[1]/1000.,c[2]/1000.}; }; p.soilMix=g.soil; p.rockMix=g.rock; p.soil=rgb(g.soilR); p.rock=rgb(g.rockR); p.sand=rgb(g.sandR);
    pigment::Light l; l.starK=r.starK; l.pressurePa=101325*r.atm; l.gravityG=r.g; l.oxygen=r.oxygen; l.temperatureC=r.warmC; l.ocean=r.sea; if (r.home==Home::Seabed) l.depthM=5; p.leaf=rgb(pigment::compute(l).leaf);
    p.trees=q.trees>.05; p.grass=p.mats=!p.trees && in.plants; p.lifeless=!in.plants; p.gravity=r.g; p.warm=r.warmC+q.seasonC*.7; p.cold=r.warmC-q.seasonC*.7; p.rain=q.rainMm; p.oxygenPa=101325*r.atm*r.oxygen; p.planet=std::uint64_t(r.starK*7+r.g*1000); p.site=site; return p;
}
/// What lives about them, for a people that has tended living things for long but has no machines yet: practice alone brings that skill to four (src/Choice.h, practise). A hard skin and many legs go with silk (bred::ofMinds).
inline bred::Nature nature(const Row& r, const cells::Site& s) { auto n=bred::Nature::of(s); n.living=4; n.light=1; n.sea=r.home==Home::Seabed ? 1 : r.home==Home::Shore ? .5 : 0; if (r.crust && r.legs>=6) n.own=bred::Own::Silk; bred::Nature::beings(n,s.place); if (r.home==Home::Seabed) n.rot=n.spinners=false; return n; }      // under water nothing dries that a fungus has bound, and no caterpillar spins
} // namespace peoples
