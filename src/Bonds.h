#pragma once
// GENESIS, what a stuff can do, out of what holds its atoms together. Weigh.h knows seven stuffs; they are not seven things somebody liked, but the seven ways in which solid matter
// is held that a people meets: loose grains, living tissue, long chains, a heavy metal, a net without order, a light metal, a net of carbon. For each only what a chemist would look up is
// written down (Bond); how strong it is, what heat it bears, what force it costs and from which level of craft it can be had follow by one rule for all.
//
//   chains, tissue   a fortieth of the stiffness: some chains end, some slip
//   metals           a three-hundredth of it: rows of atoms glide long before the bonds break
//   grains, nets     the longest scratch decides (Griffith): sqrt(2*stiffness*face/(pi*flaw)); in pressure three times that
//   heat             a metal creeps at half of its melting heat, a net at 0.55, grains at 0.8; what lives, and chains, fall apart where Bond says
//   force            to part it from what it is bound to and to warm it, over the share that ovens (a quarter) and currents (a seventh) put to use
//
// Right to a factor of two against measured stuffs (tests/Bonds.cpp). No engine, no files, no chance.
#include "Reach.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::bonds {
enum class Held : std::uint8_t { Grains, Tissue, Chain, Metal, Net };
/// stiff: Pa along the bond; face: J to lay open a square metre; flaw: m, the longest crack it is left with; meltK; partK: chains and tissue fall apart, 0: they melt first;
/// boundJ: J/kg to take it out of what it is bound to; winK: the heat at which it lets go or can be shaped, by fire; current: no fire takes it, a current does.
struct Bond { Held held; double stiff, face, flaw, dense, meltK, partK, boundJ, winK; bool current; };
inline constexpr int kBonds=7;
// GIVEN(bonds): seven ways in which matter is held, with measured numbers; to come out of the elements that lie in each ground.
inline constexpr std::array<Bond,kBonds> kBond{{
    {Held::Grains,1e10,1,1.2e-2,2000,1500,0,1e4,0,false},            // earth and broken stone
    {Held::Tissue,1.2e9,0,0,800,0,420,2.5e5,0,false},                 // wood, horn, sinew
    {Held::Chain,2.4e10,0,0,1350,0,420,7.5e5,0,false},                // flax, silk, what is drawn from sap
    {Held::Metal,2.0e11,0,0,7800,1811,0,4.9e6,1430,false},            // iron out of its rust; carbon takes the oxygen at 1430 K
    {Held::Net,7.0e10,1,1.2e-5,2500,1700,0,8e5,1500,false},           // sand and ash that run together
    {Held::Metal,7.0e10,0,0,2700,933,0,3.1e7,1950,true},              // aluminium, magnesium, titanium: held twice as fast as iron, no open fire parts them
    {Held::Chain,2.0e11,0,0,1560,0,800,3.3e7,1200,true}}};            // carbon out of what has burnt or grown, drawn out in the heat; above 800 K it burns in air
inline double strong(const Bond& b) {
    switch (b.held) { case Held::Tissue: case Held::Chain: return b.stiff/40; case Held::Metal: return b.stiff/300; default: return (b.held==Held::Grains ? 3 : 1)*std::sqrt(2*b.stiff*b.face/(3.14159265358979*b.flaw)); }
}
inline double bears(const Bond& b) { return b.partK>0 ? b.partK : b.meltK*(b.held==Held::Metal ? .5 : b.held==Held::Net ? .55 : .8); }
inline double force(const Bond& b) { return (b.boundJ+(b.winK>0 ? 1000*(b.winK-290) : 0))/(b.current ? .15 : .25); }
/// The level of heat, or of thread, from which it can be had.
inline int level(const Bond& b) { return b.held==Held::Chain ? reach::spin(strong(b)/b.dense) : b.winK>0 ? reach::heat(b.winK) : 0; }
} // namespace aiverse::genesis::bonds
