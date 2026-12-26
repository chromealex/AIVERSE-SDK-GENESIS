#pragma once
// GENESIS, how unlike the means of the houses of one town are (docs/metro.md). Nobody is made rich or poor by a list: every year luck swells or shrinks what a house has by a share of it, and a part of it goes
// round among those who hold together. Between the two the means settle to one spread, narrow where much goes round, with a long tail where little does (Bouchaud and Mezard 2000, Physica A 282, 536).
//
//   const auto f=fortune::of(folk.bond);            // f.tail: the exponent of the tail; what a house has, the mean of all being 1
//   fortune::mean(f,.85,1)                          // what the richest 15 of 100 have on the whole
//   fortune::upTo(f,.4)                             // what share of everything the poorest 40 of 100 have together
#include "DetMath.h"
#include <algorithm>

namespace aiverse::genesis::fortune {
// GIVEN(fortune-luck): in a year luck moves the means of a house by a fifth, up or down; a fifth of what they have goes round where bond is 1. For a bond of .5 that is a tail of 3.5, as incomes in lands of the Earth that share much; to come out of harvests, trades and kin.
inline constexpr double kLuck=.2, kRound=.2;
struct Fortune { double tail=3; };
inline Fortune of(double bond) { return {1+kRound*std::clamp(bond,.05,1.)/(kLuck*kLuck)}; }
namespace detail {
/// Walks over the houses from the poorest: w what one has, n how many, both as shares of all.
template<class F> void walk(const Fortune& f, F&& each) { constexpr int N=600; double all=0, sum=0; for (int pass=0;pass<2;++pass) for (int i=0;i<N;++i) { const double x=-3.5+(i+.5)*9.5/N, w=dmath::exp(x), n=dmath::exp(-(f.tail-1)/w-f.tail*x); if (!pass) { all+=n; sum+=n*w; } else each(w/(sum/all),n/all); } }
} // namespace detail
/// What the poorest `share` of the houses have together, of everything.
inline double upTo(const Fortune& f, double share) { double had=0, n=0; detail::walk(f,[&](double w, double k) { const double q=std::clamp(share-n,0.,k); had+=q*w; n+=k; }); return std::min(had,1.); }
/// What one house has that stands at `place` from the poorest, 0, to the richest, 1: for whoever builds each house by itself.
inline double at(const Fortune& f, double place) { double n=0, last=0, o=-1; detail::walk(f,[&](double w, double k) { if (o<0 && n+k>=place) o=w; n+=k; if (n<.9999) last=w; }); return o<0 ? last : std::min(o,last); }
/// What a house has on the whole, of those from share a to share b, the mean of all being 1.
inline double mean(const Fortune& f, double a, double b) { return (upTo(f,b)-upTo(f,a))/std::max(b-a,1e-9); }
} // namespace aiverse::genesis::fortune
