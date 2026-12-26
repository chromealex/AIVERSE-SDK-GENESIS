#pragma once
// GENESIS upkeep: why two houses of one plan do not look alike. Each was built in its own year of what was dug, felled or burnt that year, has been mended as often as its people could pay for, and carries what they could not. No
// engine and no pictures here; docs/wear.md tells it in words.
//
//   const auto k=upkeep::keeping(stuff,{age,wealth,who,quarter,year});
//
//   batch    clay comes out of one pit until it is empty, a kiln burns one load, a wood is felled stand by stand: houses of one quarter and a few years share a colour, the next ones have another
//   mended   parts of a wall fail by chance, evenly over its life (Stuff::years). Who has the means makes good what fails, of the stuff of that day; the rest stays open
//   coat     what is only stroked on or laid on goes long before the wall, and is done anew all at once
#include "Fabric.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::upkeep {

/// age: years it stands; wealth: 0..1, of the people in it; who: its own number; quarter: number of the part of the town it stands in; year: when it was built.
struct House { double age=0, wealth=.4; std::uint64_t who=0, quarter=0; double year=0; };
/// tone: its stuff against that of the town, 1 as bright; warm: how much redder, -1..1 of a hand's breadth on the scale of its kiln or pit; mended, ragged: shares of the wall made good since and left open; coat: years since it was last done over, no more than its age; paint: 0 bare, 1 and 2 the first and the second paint of its people.
struct Keeping { double tone=1, warm=0, mended=0, ragged=0, coat=0; int paint=0; };

inline double dice(std::uint64_t a, unsigned b) { a^=b*0x9E3779B97F4A7C15ull; a^=a>>30; a*=0xBF58476D1CE4E5B9ull; a^=a>>27; a*=0x94D049BB133111EBull; a^=a>>31; return double(a>>11)/9007199254740992.; }
/// Even throws made into a bell, as wide as one.
inline double bell(std::uint64_t a, unsigned b) { return (dice(a,b)+dice(a,b+1)+dice(a,b+2)+dice(a,b+3)-2)*1.7320508; }

/// How much two batches of it differ. GIVEN(batch): brightness and redness of one stuff from place to place on the Earth: bricks of one yard burnt between 900 and 1100 degrees, clays of neighbouring pits, sap and heart of one wood.
struct Spread { double tone, warm, years; };      // years: how long one batch lasts
inline Spread spread(fabric::Kind k) {
    using K=fabric::Kind; switch (k) {
        case K::Fired: return {.20,.80,2}; case K::Adobe: case K::Cob: case K::Rammed: case K::Turf: return {.15,.60,4}; case K::Plaster: case K::Gypsum: return {.10,.35,3}; case K::Concrete: case K::Reinforced: return {.12,.25,2};
        case K::Timber: return {.20,.55,3}; case K::Woven: case K::Thatch: case K::Reed: return {.18,.45,1}; case K::Hide: case K::Felt: return {.24,.55,1}; case K::Thread: return {.08,.30,1};
        case K::Living: case K::Grown: return {.16,.45,1}; case K::Rubble: case K::Ashlar: case K::Hewn: return {.10,.25,20}; case K::Glass: case K::Film: case K::Ice: return {.03,.05,1}; default: return {.10,.25,5}; }
}
/// Years a coat lasts that is stroked or laid on, 0 for what has none. GIVEN(coat): a seventh of the life of a wall of earth, a third of that of thatch.
inline double coat(const fabric::Stuff& s) { using K=fabric::Kind; switch (s.kind) { case K::Cob: case K::Adobe: case K::Rammed: case K::Plaster: return std::max(s.years/7,1.); case K::Thatch: case K::Reed: return std::max(s.years/3,1.); default: return 0; } }

/// What does not hold paint, or lives or shines by itself, is left as it is.
inline bool takesPaint(fabric::Kind k) { using K=fabric::Kind; switch (k) { case K::Turf: case K::Living: case K::Grown: case K::Glass: case K::Film: case K::Ice: case K::Thread: case K::Thatch: case K::Reed: case K::Woven: case K::Lime: case K::Glaze: case K::Bone: return false; default: return true; } }
/// Years a paint lasts till two thirds of it are gone: water and star take it. On the Earth some ten.
inline double paintLasts(const fabric::Place& p) { return 14/(.35+.45*std::clamp(p.rain/800,0.,3.)+.4*std::clamp(p.light,0.,4.)); }

inline Keeping keeping(const fabric::Stuff& s, const House& h) {
    Keeping o; const Spread w=spread(s.kind); const double rich=std::clamp(h.wealth,0.,1.), age=std::max(h.age,0.); const auto lot=std::uint64_t(std::int64_t(std::floor(h.year/w.years)))*0x9E3779B97F4A7C15ull^h.quarter*0xD6E8FEB86659FD93ull;
    // Two thirds of the difference are those of the batch, one third its own.
    const double t=.82*bell(lot,1)+.57*bell(h.who,11), r=.82*bell(lot,5)+.57*bell(h.who,15); o.tone=std::clamp(std::exp(w.tone*t),.55,1.6); o.warm=std::clamp(w.warm*r*.6,-1.,1.);
    // GIVEN(mending): in the time a wall is said to last two thirds of it have failed somewhere; the poorest make good three of ten faults, the richest all but one of twenty.
    const double failed=1-std::exp(-age/std::max(s.years,1.)), cares=.30+.65*rich, luck=.6+.8*dice(h.who,21); o.mended=std::min(failed*cares*luck,.6); o.ragged=std::min(failed*(1-cares)*luck,.6);
    // GIVEN(paint-share): one house in five of the poorest is painted and four of the richest; one painted house in three takes the second paint. Paint is done over every ten years by those who can.
    const bool holds=takesPaint(s.kind); o.paint=holds && dice(h.who,31)<.2+.6*rich ? dice(h.who,32)<.34 ? 2 : 1 : 0; const double own=coat(s), each=(own>0 ? own : o.paint ? 10. : 0.)*(1.7-rich); o.coat=age; if (each>0) o.coat=std::fmod(age+each*dice(h.who,23),each); o.coat=std::min(o.coat,age); return o;
}

} // namespace aiverse::genesis::upkeep
