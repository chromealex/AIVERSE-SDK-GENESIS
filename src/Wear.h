#pragma once
// GENESIS wear: what the pieces of a wall measure and what the years do to them, in numbers a picture can use. No engine and no pictures here; docs/wear.md tells it in words.
//
//   const auto w=wear::wall(place,stuff,sky,bend);      // bend: metres, how tightly the wall goes round
//
//   boards   a board follows a bend only while its outer fibres bear the stretch, half its thickness over the radius; where they would break it is cut so short that the wall leaves it by no more than its own
//            thickness. So a round house wears short boards in rows and a long flat one long ones. Wood gives water up and shrinks across the grain: that is the gap between two of them, and it grows with the dry season
//   earth    a wet wall stands until its own weight outgrows what wet clay holds: a day's lift, higher on a light planet. Drying it shrinks and cracks, a few thicknesses of the dry crust apart
//   splash   a drop falls as fast as the air lets it and as large as its skin holds against that air; a share of its speed comes back up. In thin air on a light planet the earth flies higher up a wall
//   years    the star bleaches what has grown, rain wears the face away until a third of the wall is gone at the end of its life (Stuff::years), water draws lines, crusts of life close over it
//
// The numbers of wood and clay are those of the Earth (GIVEN(wear-stuff)); how long, how high and how fast follows from the planet.
#include "Fabric.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::wear {

/// Weather a wall stands in besides that of fabric::Place. windMs: a usual day; latitude: degrees.
struct Sky { double windMs=4, latitude=0; };
struct Boards { double showM=.45, wideM=.2067, thickM=.025, gap=.02; bool bent=false; };       // showM: how much of its length is not under the next row; gap: share of the width; bent: it goes round with the wall in one length
struct Earth { double liftM=.5, crackM=.2, openM=.003; };                   // crackM: from crack to crack; openM: how wide they stand
struct Wall { Boards boards; Earth earth; double splashM=.35, bleach=.5, wornM=.0002, stain=.05, crust=.02, driven=.3; };      // bleach, stain, crust: share of what is left, every year; wornM: metres a year; driven: how much of the rain comes from the side

/// How much of the year is dry, 0..1: warm air drinks more than falls. After the ratio of rain to what a warm land gives back (Turc).
inline double dry(const fabric::Place& p) { const double warm=std::clamp((p.warm+p.cold)/2,0.,40.), asks=300+25*warm+.05*warm*warm*warm; return 1/(1+std::pow(std::max(p.rain,1.)/asks,1.5)); }

/// The rows a wall of split wood is laid in.
inline Boards boards(const fabric::Place& p, const fabric::Stuff& s, double bend) {
    // GIVEN(wear-stuff): wood shrinks 6 % across between wet and dry; a board is split .012 to .03 m thick and up to .21 m wide; two people carry 3 m of it on the Earth.
    const auto& q=fabric::kPhysics[std::size_t(fabric::Kind::Timber)]; const double g=std::max(p.gravity,.05); (void)s; Boards o; bend=std::max(bend,.3); const double most=std::clamp(3/std::cbrt(g),1.5,6.);
    o.thickM=.025; const double stretch=q.pull/(q.stiff*1000); o.bent=o.thickM/2/bend<=stretch; double length=o.bent ? most : std::min(std::sqrt(8*bend*o.thickM),most);
    // Where rain falls each row lies over half of the one below it, or water would find its way in; in a dry land the ends only cover each other.
    const double wet=std::clamp(p.rain/600,0.,1.); o.showM=std::clamp(length*(.86-.36*wet),.12,most); o.wideM=std::min(.21,std::sqrt(4*bend*o.thickM)); o.gap=.012+.06*dry(p)*.7; return o;
}
/// The same with a whole number of boards on `along` metres, so that rows close round a house.
inline Boards fitted(Boards b, double along) { b.wideM=along/std::max(1.,std::round(along/b.wideM)); return b; }

inline Earth earth(const fabric::Place& p, const fabric::Stuff& s) {
    // GIVEN(wear-stuff): wet clay with straw holds 5 kPa; its crust dries 4 cm deep; it shrinks by 3 %, by half of that where straw holds it.
    const double g=std::max(p.gravity,.05), dense=fabric::kPhysics[std::size_t(fabric::Kind::Cob)].dense; Earth o; (void)s; o.liftM=std::clamp(2*5000/(dense*g*9.80665),.2,1.6); const double d=dry(p); o.crackM=.04*(3+4*(1-d)); o.openM=o.crackM*.015*(.35+.65*d); return o;
}
/// How high the earth flies up a wall, metres: a drop nearly half as wide as the widest its skin holds together, the speed it falls with, a third of which goes back up.
inline double splash(const fabric::Place& p) {
    if (p.rain<=0) return .05; const double g=std::max(p.gravity,.05)*9.80665, air=std::max(p.airKgM3,.01), wide=.45*std::sqrt(6*.072/(1000*g)), fast=std::sqrt(4*1000*wide*g/(3*air*.6)), up=.36*std::min(fast,60.); return std::clamp(up*up/(2*g)*(.6+.4*std::clamp(p.rain/800,0.,1.5)),.06,2.4);
}
inline Wall wall(const fabric::Place& p, const fabric::Stuff& s, const Sky& a, double bend) {
    Wall o; o.boards=boards(p,s,bend); o.earth=earth(p,s); o.splashM=splash(p); const double wet=std::clamp(p.rain/800,0.,2.5), warm=std::clamp((p.warm+p.cold)/2,0.,35.)/12, air=std::clamp(p.oxygenPa/21000,.05,1.5);
    o.bleach=.55*std::clamp(p.light,.05,4.)*(.35+.65*std::min(wet,1.))*std::sqrt(air);      // two or three years on the Earth
    o.wornM=s.thickM*.33/std::max(s.years,1.); o.stain=.045*wet; o.crust=p.lifeless ? 0 : .018*wet*std::min(warm,1.6);
    // Rain leans by the wind against its own fall.
    const double g=std::max(p.gravity,.05)*9.80665, fast=std::sqrt(4*1000*.0018*g/(3*std::max(p.airKgM3,.01)*.6)); o.driven=std::clamp(a.windMs/fast,.05,.9); return o;
}
/// What is done of a thing that goes on by such a share a year.
inline double done(double rate, double years) { return 1-std::exp(-rate*std::max(years,0.)); }
/// Where the wind that brings rain comes from, along the east: the turning of a planet makes it blow from the east near its girdle and from the west beyond it.
inline double rainy(const Sky& a) { return std::fabs(a.latitude)<30 ? 1 : -1; }

} // namespace aiverse::genesis::wear
