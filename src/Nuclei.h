#pragma once
// GENESIS, what the hearts of stuffs do: they fall apart, they split, they merge. No engine and no weapon is named here, only what follows from a few measured numbers.
//
//   nuclei::born(4.57)                          // share of uranium that splits at a touch, in a world so old: .0072, ours
//   nuclei::chain(share,nuclei::Slow::Carbon)   // how many a splitting brings about in the next round, at the best mixture; above 1 it goes on by itself
//   nuclei::wild(age,water,oxygen)              // whether ore lit by itself in the wet ground, as at Oklo
//   nuclei::heap(share,slow,watts)              // the least heap that goes on: metres, kilograms of heavy stuff, of what slows, of the wall that keeps the rays in
//
// How it goes. A nucleus is a drop: it has a skin, its charge tears at it, it wants as many of the one piece as of the other, and pieces like to be in pairs (holds()). So the middle ones hold best: the
// heaviest give force when they split, the lightest when they merge. A heavy drop splits at a touch if the piece it catches brings more than the hill it has to climb: that is so where an odd one finds its
// pair, in uranium 235, and not in uranium 238 or thorium. 235 dies out six times as fast as 238, so a young world has much of it and an old one next to none: at two billion years water and ore make a fire by
// themselves, at our age it takes very pure coal or heavy water, later none of them will do and it has to be sorted out by weight first.
// Half lives and how readily each catches a piece are measured (ENDF/B; Lamarsh and Baratta 2001). No engine, no files, no chance.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::nuclei {
constexpr double kMeVkg=1.602177e-13/1.66054e-27;      // J/kg for an MeV a piece
/// MeV by which a nucleus of `A` pieces, `Z` of them charged, holds.
inline double holds(double A, double Z) { const double r=dmath::exp(dmath::log(A)/3); return 15.75*A-17.8*r*r-.711*Z*(Z-1)/r-23.7*(A-2*Z)*(A-2*Z)/A; }
/// What a pair adds: +1 where both kinds are even, 0 where one is odd, -1 where both are.
inline double paired(int A, int Z) { const int n=(Z%2==0)+((A-Z)%2==0)-1; return n*11.18/std::sqrt(double(A)); }
/// MeV that a nucleus is stirred by when it catches one more piece without a charge.
inline double stirs(int A, int Z) { return holds(A+1,Z)+paired(A+1,Z)-holds(A,Z)-paired(A,Z); }
/// The hill a drop has to climb to split, MeV: 5.8 to 6.2 for all of the heaviest that last, measured.
inline constexpr double kHill=6;
inline bool splitsAtTouch(int A, int Z) { return stirs(A,Z)>kHill; }

/// J/kg. Uranium that falls into two, a little unlike, and lets three go; what is left has too few charges and turns seven of its pieces into them. The lightest are too small to be drops: what they hold is measured, 2.22 and 8.48 against 28.30.
inline double splits() { return (holds(140,58)+holds(93,41)+7*.782-holds(236,92))/236*kMeVkg; }
inline double merges() { return (28.30-2.22-8.48)/5*kMeVkg; }

/// Half of it is gone after so many billion years: uranium 235, 238, thorium 232.
inline constexpr double kHalf235=.704, kHalf238=4.468, kHalf232=14.05;
// GIVEN(born-share): of uranium in the cloud a star comes from, 24 in a hundred is 235, as when the Sun was born; a galaxy makes it all the time, so it is much the same for all its later stars.
inline constexpr double kBorn=.24;
/// Share of 235 in the uranium of a world so old.
inline double born(double gyr) { constexpr double ln2=.6931472; const double a=kBorn*dmath::exp(-ln2*gyr/kHalf235), b=(1-kBorn)*dmath::exp(-ln2*gyr/kHalf238); return a/(a+b); }
/// Heat that a kilogram of uranium with its offspring gives off by itself, W.
inline double warms(double share) { return share*5.7e-4+(1-share)*9.5e-5; }

enum class Slow : std::uint8_t { Water, Heavy, Carbon }; inline constexpr int kSlows=3;
/// scatter, takes: barns for one molecule, how readily it throws a piece back and how readily it swallows it; loses: share of its pace, as a logarithm, that a piece leaves at one blow; walks: cm2 it wanders until it is slow; dense: kg/m3; mass: of a molecule.
struct Slows { double scatter, takes, loses, walks, dense, mass; };
inline constexpr std::array<Slows,kSlows> kSlow{{{44.8,.664,.93,27,1000,18},{10.6,.0013,.51,131,1105,20},{4.75,.0035,.158,368,1700,12}}};
/// How many of the next round one splitting brings about, in an endless heap, at the best mixture. lumped: the heavy stuff in rods, whose skin shades their inside from being swallowed on the way; else stirred together.
struct Round { double k=0, ratio=0, used=0; };      // ratio: molecules of what slows for one heavy nucleus; used: share of slow pieces that the heavy stuff catches
inline Round chain(double share, Slow s, bool lumped=true) {
    const auto& m=kSlow[std::size_t(s)]; const double catches=share*680.8+(1-share)*2.68, eta=2.43*share*582.6/catches; Round best;
    for (double x=.5;x<20000;x*=1.1) { const double per=m.scatter*x+9, stirred=3.9*dmath::exp(.415*dmath::log(per)), swallows=(1-share)*(lumped ? std::min(stirred,11.) : std::min(stirred,240.)), escapes=dmath::exp(-swallows/(m.loses*per)), used=catches/(catches+x*m.takes*(lumped ? 1.8 : 1)); const double k=eta*(lumped ? 1.02 : 1)*escapes*used; if (k>best.k) best={k,x,used}; }
    return best;
}
/// Ore in wet ground lights by itself where a tenth of it is uranium: half of what splits is lost to the rock. Water has to have gathered it, and it goes with water only where there is oxygen.
inline bool wild(double gyr, bool water, double oxygenPa) { return water && oxygenPa>200 && chain(born(gyr),Slow::Water,false).k*.86>1; }

/// Work to sort by weight, in kilograms of the measure they call so: what a kilogram of `to` takes, and how much of `from` goes into it.
struct Sorted { double feed=1, parts=0; };
inline Sorted sorted(double from, double to) { if (to<=from) return {}; const double waste=from*.3; const auto worth=[](double x) { return (2*x-1)*dmath::log(x/(1-x)); }; Sorted o; o.feed=(to-waste)/(from-waste); o.parts=worth(to)+(o.feed-1)*worth(waste)-o.feed*worth(from); return o; }

/// The least heap that goes on by itself and gives so many watts. goes: false, it goes out however great it is.
struct Heap { bool goes=false; double k=0, radiusM=0, heavyKg=0, slowKg=0, wallKg=0; };
inline Heap heap(double share, Slow s, double watts) {
    const auto r=chain(share,s); Heap h; h.k=r.k; if (r.k<1.03) return h; const auto& m=kSlow[std::size_t(s)]; const double n=m.dense/m.mass*6.022e26*1e-28, swallows=n*m.takes/(1-r.used+1e-9)*.01, spread=1/(3*n*m.scatter*.01), wanders=m.walks+spread/std::max(swallows,1e-9);      // cm2: while it slows, and after
    const double least=3.14159*std::sqrt(wanders/(r.k-1.02))*.01*.85, flows=s==Slow::Carbon ? 1.5e6 : s==Slow::Heavy ? 1e7 : 6e7;      // m; W/m3 that can be led away: gas through coal, water through water
    h.goes=true; h.radiusM=std::max(least,dmath::exp(dmath::log(watts/flows/4.18879)/3)); const double V=4.18879*h.radiusM*h.radiusM*h.radiusM; h.slowKg=V*m.dense*.8; h.heavyKg=h.slowKg/m.mass/r.ratio*238; const double out=h.radiusM+2.5; h.wallKg=4.18879*(out*out*out-h.radiusM*h.radiusM*h.radiusM)*2300; return h;      // two and a half metres of stone weaken the rays a million times
}
} // namespace aiverse::genesis::nuclei
