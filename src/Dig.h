#pragma once
// How a people digs: what the ground bears, what the work costs, where the soil goes, and when a house in the ground pays (docs/digging.md). No renderer, no state.
//
//   soil(kind)                       a ground as an engineer sees it: how it holds together, what it weighs, how hard it is to loosen, how it swells once dug
//   stands(soil, g)                  metres a cut wall stands upright for years; slope(soil, g, high): how steep a higher one may be, rise over run
//   vault(soil, g), lintel(soil, g, over)   metres a hollow may be wide under a rounded roof, and under a flat one with `over` metres of the same soil above it
//   deepest(soil, g)                 metres of soil the walls of a hollow bear before they are crushed
//   soaked(soil), seep(soil, ...)    the same ground full of water, and what of it runs into a pit; bail(...): hours of lifting it out
//   hours(soil, folk, means, job, g)     hours of one of them for a cubic metre: loosened, lifted out and carried off
//   warmth(climate, depth)           what is left of the year's and the day's swing so deep down
//   house(...)                       the same rooms built on the ground and cut into it: hours of work in the life of the house, both ways
//
// Everything follows from bodies, tools, soil and gravity, so a light people on a small world cuts higher walls and carries larger loads than a heavy one. The numbers of
// work are those measured on people who dug with sticks and with iron spades and carried in baskets (C. J. Erasmus, 1965: 2.6 and 7.2 m3 in five hours, 1.76 m3 of earth
// a hundred metres in five), taken over to other bodies by their power, mass^3/4. Walls: Coulomb's soil, the height of Culmann, with a margin of a half.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::dig {

inline constexpr double kEarthG=9.81, kPi=3.14159265358979323846;

/// Loess, tuff and weak sandstone are Soft: a tool cuts them and they stand. Frozen is soil whose water is ice, Ice is ice.
enum class Kind : std::uint8_t { Sand, Loam, Clay, Soft, Rock, Frozen, Ice };
inline constexpr int kKinds=7;
struct Soil { double cohesion, friction, density, hard, swell, holds, seeps; };      // Pa; tangent of its angle; kg/m3; how much harder to loosen than loam; volume once dug against that in the ground; W/(m K); m/s of water through it
inline constexpr Soil soil(Kind k) {
    constexpr Soil all[kKinds]{{1.0e3,.70,1600,.6,1.12,.6,1e-4},{1.4e4,.55,1700,1,1.22,1.1,1e-6},{3.2e4,.38,1850,1.7,1.30,1.2,1e-9},{9.0e4,.60,1750,5,1.45,.8,3e-7},{2.5e6,.85,2650,60,1.60,2.6,1e-8},{3.5e5,.60,1850,14,1.35,2.0,0},{4.0e5,.45,917,8,1.50,2.2,0}}; return all[int(k)];
}

/// Height of an upright cut that stands for years, metres: 4c/(w g) tan(45+f/2), two thirds of it.
inline double stands(const Soil& s, double g) { return 4*s.cohesion/(s.density*std::max(g,.05)*kEarthG)*(s.friction+std::sqrt(1+s.friction*s.friction))/1.5; }
/// The steepest even slope for a cut of that height, rise over run; 1e3: it may stand upright. Never flatter than what the loose soil lies at by itself.
inline double slope(const Soil& s, double g, double high) {
    if (high<=stands(s,g)) return 1e3;
    const double cf=1/std::sqrt(1+s.friction*s.friction), sf=s.friction*cf, h0=4*s.cohesion/(s.density*std::max(g,.05)*kEarthG)/1.5;
    double lo=s.friction, hi=1e3; for (int i=0;i<60;++i) { const double t=.5*(lo+hi), cb=1/std::sqrt(1+t*t), sb=t*cb; if (h0*sb*cf/std::max(1-(cb*cf+sb*sf),1e-12)>=high) lo=t; else hi=t; } return lo;
}
/// Loose soil thrown on a heap: rise over run, a little flatter than its inner friction because rain works on it.
inline double heaped(const Soil& s) { return .85*std::clamp(s.friction,.45,.75); }

/// A hollow under a rounded roof: the soil over it hangs on its own walls while its cohesion carries the wedge (Terzaghi's trapdoor, c = w b), two thirds of that. Metres from wall to wall.
inline double vault(const Soil& s, double g) { return 2*s.cohesion/(s.density*std::max(g,.05)*kEarthG)/1.5; }
/// Under a flat roof that thick: a slab held at both ends under its own weight and what lies on it. Soil bears a quarter of its cohesion in tension.
inline double lintel(const Soil& s, double g, double over) { return std::min(vault(s,g),std::sqrt(2*std::max(over,0.)*.25*s.cohesion/(s.density*std::max(g,.05)*kEarthG))/1.5); }
/// Twice the weight of the soil above presses on the wall of a round hollow.
inline double deepest(const Soil& s, double g) { return stands(s,g)*.25; }
/// Full of water: grains float, films between them are gone. Rock and what is frozen do not care, unless it thaws, which is another soil.
inline Soil soaked(Soil s) { if (s.cohesion<2e5) { s.cohesion*=.3; s.density+=250; } return s; }
/// m3 of water an hour into a pit of radius r that goes h metres below the water in the ground (Dupuit, with the reach of Sichardt).
inline double seep(const Soil& s, double r, double h) { if (h<=0 || s.seeps<=0) return 0; r=std::max(r,.3); const double far=r+3000*h*std::sqrt(s.seeps); return 3600*kPi*s.seeps*h*h/dmath::log(far/r); }

struct Folk { double massKg=65, heightM=1.7, loadKg=20, walkMps=1.35; };
/// By what means: numbers of whatever they have come to, never its name. The edge that opens the ground, the force behind it, what bears the load and what moves it. 0 watts: their own body.
/// All of it for one of them at work; upkeep: hours of work of others for an hour with it, for fuel, fodder, mending and making.
struct Means { double edgePa=3e7, watts=0, loadKg=0, mps=0, haulW=0, drag=0, upkeep=0, haulMore=-1, bailW=0; };      // haulMore: upkeep of what carries, below 0: the same; bailW: watts for lifting water when that is done with something else; loadKg, mps: of one trip, 0: on the back at their own pace; drag: pull of a loaded carrier as a share of its weight; edgePa: wood 3e7, bone 5e8, iron 1.6e9
struct Job { double deep=2, far=60, up=0; };                  // metres: how far down the soil lies, the way to where it goes, how far that lies over the rim
struct Hours { double loosen=0, carry=0; double all() const { return loosen+carry; } };
/// Watts one of them keeps up for a day of work.
inline double power(const Folk& f) { return 75*dmath::exp(.75*dmath::log(std::max(f.massKg,1.)/65)); }
/// Share of the work at an edge that goes into the ground. A soft edge has to be thick and grows blunt, so it presses the soil aside; one softer than the ground does nothing to it.
/// Set by Erasmus: with iron a man opens 2.77 times as much loam as with a stick of hard wood.
inline double bites(const Soil& s, double edgePa) { edgePa=std::max(edgePa,1e4); const double breaks=2*s.cohesion*(s.friction+std::sqrt(1+s.friction*s.friction)); return std::min(1.,edgePa/(3*breaks))/(1+std::sqrt(2.4e8*s.hard/edgePa)); }
/// What those have who made nothing for it: a stick, and where wood gives way before the ground does, a stone. A stone chips, so its edge has to be as thick as one of bone and bites no better.
inline Means bare(const Soil& s) { const double breaks=2*s.cohesion*(s.friction+std::sqrt(1+s.friction*s.friction)); return Means{3*breaks>3e7 ? 5e8 : 3e7}; }
/// Joules at a perfect edge for a cubic metre.
inline double toughness(const Soil& s) { return 1.3564e5*s.hard; }
inline Hours hours(const Soil& s, const Folk& f, const Means& m, const Job& j, double g) {
    const double body=power(f), W=std::max(m.watts,body), pull=std::max(m.haulW,body), more=1+m.upkeep; Hours h; h.loosen=toughness(s)/(W*std::max(bites(s,m.edgePa),1e-4))/3600*more;
    // A trip there and back, four starts and stops at half a metre a second each second for what is faster than a walker, the loading, and the climb with the load, whatever bears it and those who walk.
    const double load=m.loadKg>0 ? m.loadKg : f.loadKg, by=1+(m.haulMore<0 ? m.upkeep : m.haulMore), own=m.loadKg>0 ? f.massKg+.4*load : f.massKg, trips=s.density/std::max(load,1.), force=(load+own)*g*kEarthG; double pace=m.mps>0 ? m.mps : f.walkMps; if (m.drag>0) pace=std::min(pace,pull/(force*m.drag));
    h.carry=trips*(2*j.far/std::max(pace,.05)+(m.mps>0 ? 4*pace : 0)+25*std::max(1.,load/f.loadKg*body/W)+force*(j.deep*.5+std::max(j.up,0.))/pull)/3600*by; return h;
}

/// Hours of one of them to lift so many m3 of water that high; half of the force goes into the vessel, the arms and the spill.
inline double bail(const Folk& f, const Means& m, double m3, double high, double g) { return m3*1000*g*kEarthG*std::max(high,0.)/(.5*(m.bailW>0 ? m.bailW : std::max(power(f),m.haulW)))/3600*(1+m.upkeep); }

struct Climate { double meanC=15, seasonK=8, dayK=6, yearDays=365, dayHours=24; };      // seasonK, dayK: half of the way from the coldest to the warmest
/// Metres in which a swing of that many seconds falls to a third.
inline double reach(const Soil& s, double seconds) { return std::sqrt(s.holds/(s.density*1100)*seconds/kPi); }
struct Swing { double season=0, day=0; };
inline Swing warmth(const Climate& c, const Soil& s, double deep) { const double day=c.dayHours*3600; return {c.seasonK*dmath::exp(-deep/reach(s,c.yearDays*day)),c.dayK*dmath::exp(-deep/reach(s,day))}; }
/// Degrees short of `want`, and over `most`, as a mean of the year.
struct Off { double cold=0, hot=0; };
inline Off off(const Climate& c, Swing w, double want, double most) {
    Off o; for (int i=0;i<16;++i) for (int k=0;k<8;++k) { const double t=c.meanC-w.season*dmath::cos(2*kPi*(i+.5)/16)-w.day*dmath::cos(2*kPi*(k+.5)/8); o.cold+=std::max(want-t,0.)/128; o.hot+=std::max(t-most,0.)/128; } return o;
}

/// The same rooms two ways. Hours of one of them: building it, and through its life mending it and gathering what is burnt to keep it warm; hot hours cost them rest.
struct Room { double floorM2=30, highM=2.3, wallM=.45, years=60; double wantC=17, mostC=27, woodNear=.5; };      // woodNear 0..1: how much there is to burn and to roof with
struct Ways { double above=0, below=0, dugM3=0, wallsM3=0; bool pays() const { return below<above; } };
inline Ways house(const Room& r, const Soil& s, const Folk& f, const Means& m, const Climate& c, double g) {
    Ways w; const double side=std::sqrt(r.floorM2), round=4*side*r.highM, roof=1.25*r.floorM2, year=c.yearDays*c.dayHours*3600, strong=power(f)/75; const double fuel=45e6*strong*(.25+r.woodNear);      // J of warmth from an hour of gathering
    // On the ground: soil is dug, brought, wetted and set as walls, the roof wants beams from afar where no trees stand; a third is made new in every thirty years.
    w.wallsM3=round*r.wallM; const auto near=hours(soil(Kind::Loam),f,m,{1,120,0},g); const double shaped=std::max(5.5/strong*std::min(1.,power(f)/std::max(m.watts,1.)),.3), beams=roof*(1.2+2.5*(1-r.woodNear))/strong; const double first=w.wallsM3*(near.all()+shaped)+beams;
    const Off air=off(c,{c.seasonK,c.dayK*.55},r.wantC,r.mostC); const double leaks=1.3*round+1.0*roof; w.above=first*(1+.011*r.years)+r.years*(leaks*air.cold*year/fuel+air.hot*180);
    // In the ground: the rooms and their share of the court. No roof to hold up where the soil stands over a span, and little to mend.
    const double court=1.1*r.floorM2*(r.highM+1.5); w.dugM3=r.floorM2*r.highM+court; const double arch=stands(s,g)>r.highM*1.6 ? 0 : 1; const auto out=hours(s,f,m,{r.highM+1.5,40,.5},g);
    const Off deep=off(c,warmth(c,s,1.5+.5*r.highM),r.wantC,r.mostC); w.below=w.dugM3*out.all()*(1+.002*r.years)+arch*(beams+round*r.wallM*(near.all()+shaped))+r.years*(.45*(round+roof)*deep.cold*year/fuel+deep.hot*180); return w;
}

/// How much is taken for walls: `built` m3 of them want so much ground opened, and the rest of it is thrown aside.
struct Balance { double dug=0, built=0, heap=0; };            // m3: in the ground, set in walls, loose on the heap
inline Balance balance(double built, const Soil& s, double useful) { Balance b; b.built=built; b.dug=built/std::clamp(useful,.05,1.); b.heap=(b.dug-built)*s.swell; return b; }

} // namespace aiverse::genesis::dig
