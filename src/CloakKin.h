#pragma once
// GENESIS: the cloak (Cloak.h) of the beasts and the peoples of Bestiary.h. Their bodies come from the budgets of their biomes and not from descent, so what descent would have told of a life
// (how fast, how long, how often hunted) is estimated here from the weight. The hide and the colours are then worked out by the very same rules as for any other body.
#include "CloakSky.h"
#include "Creature.h"

namespace aiverse::genesis::cloak {
/// What one has to know of a body and its life. The rest follows from the weight.
struct Life { double kg=10, length=1; bool warm=true, flies=false, crawls=false, hunts=false, digs=false; double night=0, leaves=.2, shore=0, depth=-1, venom=0, hunted=-1; int kin=1; std::uint64_t seed=1, own=0; };
/// W, m/s, m2 by weight.
// GIVEN(lives): what a body of that weight burns [Kleiber 1932; Nagy 2005], how fast it runs [Hirt et al. 2017], its skin [Meeh 1879], and that fewer hunters can take a larger beast; from the living of the Earth. Bodies of descent bring their own.
inline Beast beast(const Life& l, double g=9.81, double C=15) {
    Beast b; b.kg=l.kg; b.length=l.length; b.area=.105*pow_(l.kg,.667)*(l.crawls ? 1.5 : 1); b.round=std::clamp(2*l.kg/1000/b.area,1e-4,.8); b.warm=l.warm ? 1 : 0; b.bodyC=l.warm ? 37 : C+6; b.restW=l.warm ? 3.4*pow_(l.kg,.75) : .22*pow_(l.kg,.8)*e_(.07*(b.bodyC-20)); b.fieldW=b.restW*3; b.fat=.02*b.round*part(l.kg/50);
    b.run=(l.flies ? 14*pow_(l.kg,.12) : 7.1*pow_(l.kg,.26)*(1-e_(-22*pow_(l.kg,-.6))))*(l.crawls ? .25 : 1)*std::sqrt(9.81/std::max(g,.5)); b.rubs=l.crawls ? 1 : l.digs ? .5 : .05; b.flies=l.flies; b.night=l.night; b.leaves=l.leaves; const double big=l.kg/1500;
    b.hunted=l.hunted>=0 ? l.hunted : (l.hunts ? .3 : .6)/(1+big*big); b.seeks=l.hunts ? .9 : 0; b.years=1; b.plants=l.hunts ? .3 : .9; b.venom=l.venom; b.kin=l.kin; b.seed=l.seed; b.own=l.own; return b; }

/// Where a kind lives. day, year: how far noon and summer are above the mean; rainMm: a year, below 0: that of the planet; npp: g of dry plants a m2 and year.
inline Place place(const Sky& s, const bodyplan::Environment& e, double day, double year, double rainMm, double airC, double npp, bool dry, bool woods, bool snow) {
    Place p; p.C=airC; p.day=std::clamp(day,1.,25.); p.year=std::clamp(year,0.,40.); const double rain=rainMm>=0 ? rainMm : double(e.rain_mm); p.dry=dry ? std::max(.75,part(1-rain/2000)) : part(.65*e_(-rain/900)+.10); p.wind=s.wind*(woods ? .3 : 1); p.g=double(e.gravity_mg)/1000*9.80665; p.pressurePa=double(e.pressure_Pa); p.air=1.2*p.pressurePa/101325*288/(273+airC); p.oxygen=p.pressurePa/101325*double(e.oxygen_permille)/1000;
    p.light=std::max(1e-3,double(e.light_permille)/1000); p.uv=s.uv; p.starK=s.starK; p.leaf=s.leaf; p.soil=s.soil; p.sand=s.sand; const double green=part(npp/900); p.trees=woods ? .8 : dry ? .02 : .30*part(npp/1800); p.grass=woods ? .35 : dry ? .12 : .75*green; p.tall=woods ? 14 : 1; p.snow=snow ? 1 : part(.5-airC/(2*std::max(p.year,2.)))*(1-.5*p.dry); return p; }

inline creature::V tone(const RGB& c) { return {std::clamp(c[0],.004,.9),std::clamp(c[1],.004,.9),std::clamp(c[2],.004,.9)}; }
inline creature::Marks told(Marks m) { using M=creature::Marks; static constexpr M all[]{M::plain,M::stripes,M::spots,M::saddle,M::net}; return all[int(m)]; }
inline creature::Cover told(Kind k) { using C=creature::Cover; return k==Kind::fur ? C::fur : k==Kind::feathers ? C::feathers : k==Kind::scales ? C::scales : k==Kind::plates ? C::plates : C::skin; }
/// The least hide that is called so: for bodies whose build has settled what they wear, a skeleton outside, quills, wool.
inline Hide as(Kind k, const Beast& b) { Hide h; if (k==Kind::fur || k==Kind::feathers) { h.hair=std::min(.02,b.round*.4); h.dense=.03; h.branch=k==Kind::feathers ? 1 : 0; } if (k==Kind::scales) { h.horn=std::max(1.2e-4,b.round*1e-3); h.wax=.8; } if (k==Kind::plates) { h.horn=std::max(1.5e-3,b.round*.013); h.wax=.5; } return h; }
/// Lays the colours on the genome of a beast.
inline void wear(creature::Genome& c, const Beast& b, const Hide& h, const Colours& k) {
    c.base=tone(k.back); c.belly=tone(k.belly); c.mark=tone(k.mark); c.accent=tone(k.sign); c.marks=told(k.marks); c.contrast=k.marks==Marks::plain ? 0 : .95; c.grain=std::max(k.grain,.02*b.length); c.sign=k.signShare; c.gloss=k.gloss; (void)h; }
/// A hair with a good measure of the rusty dye and nothing else: how the beasts of one kind differ from one another.
inline creature::V rust() { static const auto c=[] { detail::Paper p; p.scatters=1.6; p.own=.025; p.blood=0; Dyes d; d.rust=.9; return tone(detail::rgb(detail::Curves(p,460,Spectrum{},0).looks(d))); }(); return c; }
} // namespace aiverse::genesis::cloak
