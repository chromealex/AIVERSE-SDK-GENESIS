#pragma once
// GENESIS: the cloak (Cloak.h) of the beasts and the peoples of Bestiary.h. Their bodies come from the budgets of their biomes and not from descent, so what descent would have told of a life
// (how fast, how long, how often hunted) is estimated from the weight (CloakLife.h). The hide and the colours are then worked out by the very same rules as for any other body.
#include "CloakLife.h"
#include "Creature.h"

namespace aiverse::genesis::cloak {
inline creature::V tone(const RGB& c) { return {std::clamp(c[0],.004,.9),std::clamp(c[1],.004,.9),std::clamp(c[2],.004,.9)}; }
inline creature::Marks told(Marks m) { using M=creature::Marks; static constexpr M all[]{M::plain,M::stripes,M::spots,M::saddle,M::net}; return all[int(m)]; }
inline creature::Cover told(Kind k) { using C=creature::Cover; return k==Kind::fur ? C::fur : k==Kind::feathers ? C::feathers : k==Kind::scales ? C::scales : k==Kind::plates ? C::plates : C::skin; }
/// Lays the colours on the genome of a beast.
inline void wear(creature::Genome& c, const Beast& b, const Hide& h, const Colours& k) {
    c.base=tone(k.back); c.belly=tone(k.belly); c.mark=tone(k.mark); c.accent=tone(k.sign); c.marks=told(k.marks); c.contrast=k.marks==Marks::plain ? 0 : .95; c.grain=std::max(k.grain,.02*b.length); c.sign=k.signShare; c.gloss=k.gloss; c.iris=tone(k.iris); c.claw=tone(k.horn); c.lip=tone(k.blood); (void)h; }
/// A hair with a good measure of the rusty dye and nothing else: how the beasts of one kind differ from one another.
inline creature::V rust() { static const auto c=[] { detail::Paper p; p.scatters=1.6; p.own=.025; p.blood=0; Dyes d; d.rust=.9; return tone(detail::rgb(detail::Curves(p,460,Spectrum{},0).looks(d))); }(); return c; }
} // namespace aiverse::genesis::cloak
