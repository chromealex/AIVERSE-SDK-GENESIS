#pragma once
// GENESIS, how what a people knows outlives those who know it: from head to head, and set down in marks.
//
// Heads. A level of skill is so many crafts, four times as many as the level below (Choice.h: a hundred who ply each). A craft lives while somebody hands it on. Those who live under one roof
// share one fate, so a hundred keepers are ten lines; when too few are left to ply all crafts, whole lines end, a generation at a time, and the finest go first.
// Marks. Nothing here says that they shall write. Whoever keeps count of what others owe learns it by heart, a tenth of a bit a second; pressing a mark is quicker, but the signs have to be
// learnt first. So marks begin where one place feeds so many that learning the signs pays within their patience. What they are set down on is weighed too: the stuff that is the least work for a
// bit within their patience, to make and to carry about, not the one that lasts. A thing cut once and pressed many times pays when enough of them want the same words.
// After a fall marks stay as long as their stuff does, but they are of use only while somebody can still read them.
//
//   const auto m=lore::marks({kg,wet,warmC,fine,copies,patience});     // the cheapest way to set a bit down: stuff, how it is made, how long it lasts
//   lore::pays(people,m,patience)                                      // do they need marks at all, in a place of so many
//   lore::fades(level,holds,years,generation)                          // levels that end with their keepers
//
// Rates of hand, eye and memory are those of people of the Earth, right to a factor of two or three (docs/lore.md). No engine, no files, no chance.
#include "DetMath.h"
#include "Weigh.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::lore {
using weigh::Stuff; using weigh::kStuffs;
inline double pow(double x, double y) { return x>0 ? dmath::exp(std::clamp(y*dmath::log(x),-600.,600.)) : 0; }
inline double log4(double x) { return dmath::log(std::max(x,1e-300))/dmath::log(4.); }

// GIVEN(memory): how fast one learns by heart and writes, how much a store asks to be kept, years to learn the signs, bits in a craft: people of the Earth; to come out of the head, hand and senses of each people.
inline constexpr double kWorkS=1e7;             // seconds of work in a year
inline constexpr double kByHeart=.1, kByHand=10;       // bits a second: numbers learnt by heart so that they are still right in a year; marks made by hand
inline constexpr double kOwed=100;              // bits a year to be kept for everyone who eats from a common store: who, what, how much, some four times
inline constexpr double kCarry=5e-4;            // work a year to have a kilogram of it where it is wanted: a hundred kilometres on a back
inline constexpr double kSigns=2;               // years to learn the signs
inline constexpr double kBook=5e6;              // bits that hold the core of one craft
inline constexpr double kClerks=1/300.;       // of those who live on what is brought in, so many count, measure and hand out: ten hours a year for each
inline constexpr double kRoof=10, kPly=100;     // those who share one fate; those who ply one craft (Choice.h)

/// kg: work for a kilogram of each stuff, 0: they cannot have it; wet 0..1; fine: level of skill; copies: how many want the same words.
struct Desk { std::array<double,kStuffs> kg{}; double wet=.5, warmC=15, fine=0, copies=1, patience=23; };
struct Marks { int stuff=-1; bool pressed=false; double bitsKg=0, work=1e30, lasts=0; };      // work: for a bit; pressed: cut once, pressed many times; lasts: years until half of it cannot be read
/// Thinnest a sheet can be handled, m, and years it keeps in the dry and cool; what was alive is eaten where it is warm and wet.
// GIVEN(sheets): how thin each stuff is made and how long it keeps; to come out of its strength and of what eats it.
struct Leafed { double thick, keeps; bool eaten; };
inline constexpr std::array<Leafed,kStuffs> kLeafed{{{.012,3000,false},{.0008,900,true},{.00015,700,true},{.001,400,false},{.003,3000,false},{.0005,2000,false},{.0002,2000,false}}};
inline Marks marks(const Desk& d) {
    Marks best; double worst=1e30; const double mm=std::max(5*pow(.7,d.fine),.4), signs=1/(mm*mm*4e-6), bits=signs*6;      // a sign is twice as wide as its finest line can be made; the eye ends at four tenths of a millimetre
    for (int i=0;i<kStuffs;++i) { const double price=d.kg[std::size_t(i)]; if (price<=0) continue; const auto& l=kLeafed[std::size_t(i)]; const auto& m=weigh::kMatter[i]; const double thick=std::max(l.thick,l.thick*pow(1.5,3-d.fine)), bitsKg=bits/(m.dense*thick);
        const double lasts=l.eaten ? l.keeps/(1+12*d.wet*pow(2,(d.warmC-15)/10)) : l.keeps; const double hard=i==int(Stuff::Earth) || m.heatK<=0 ? 1 : 6;      // what is not soft has to be scratched
        const double hand=hard/(kByHand*kWorkS), press=d.fine>=3 ? 100*hand/std::max(d.copies,1.)+hand/30 : 1e30;      // to cut a stamp takes a hundred times as long as to write the same
        const double work=std::min(hand,press)+price/bitsKg, year=work*(1/lasts+1/d.patience)+kCarry/bitsKg; if (year<worst) { worst=year; best={i,press<hand,bitsKg,work,lasts}; } }
    return best;
}
/// Work a year that marks save where so many eat from one store, less the work to learn and to make them.
inline double saves(double people, const Marks& m, double patience) { if (m.stuff<0) return -1; const double bits=people*kOwed, heart=bits/(kByHeart*kWorkS), clerks=std::max(bits*m.work,1.); return heart-bits*m.work-clerks*kSigns/patience; }
inline bool pays(double people, const Marks& m, double patience) { return saves(people,m,patience)>.5; }

/// Levels lost in so many years, when so many crafts are known (level) and there are people enough for fewer (holds).
inline double fades(double level, double holds, double years, double generation) {
    const double over=level-holds; if (over<=0) return 0; const double lines=kPly*pow(4,-over)/kRoof; return over*(1-dmath::exp(-dmath::exp(-lines)*years/generation));
}
/// Share of what they know that can be kept in marks: clerks write in a tenth of their time, and copy as fast as it rots; three copies of each, or one fire ends it.
inline double kept(double level, double clerks, const Marks& m) { if (m.stuff<0) return 0; const double bits=pow(4,level)*kBook*3; return std::clamp(clerks*.1/std::max(m.work,1e-30)*m.lasts/bits,0.,1.); }
} // namespace aiverse::genesis::lore
