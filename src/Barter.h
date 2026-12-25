#pragma once
// GENESIS, what one land has from another. Nobody is told to trade and no wares are named: every stuff costs more work here and less there, and to carry it takes work as well.
// Whoever gets it cheaper from beyond than by his own hands takes it from beyond; what is taken goes along the cheapest chain of neighbours, so far wares come through many hands.
//
//   Way     work to bring a kilogram over a border: one who walks with a load, one who pulls it on wheels, one who pushes it over water; how far open water can be crossed
//   settle  prices everywhere, what goes over every border, how many walk with it, what both sides have of it
//
// What a cheaper stuff is worth: a people puts a steady share of its free work into each stuff, so work saved is that share times the logarithm of the fall in price (Cobb and Douglas).
// Physics: pull, drag, weight, food on the way. Estimates are marked. No engine, no files, no chance.
#include "DetMath.h"
#include "Reach.h"
#include "Weigh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::barter {
using weigh::kStuffs;
inline double ln(double x) { return dmath::log(std::max(x,1e-300)); }
inline double pow(double x, double y) { return x>0 ? dmath::exp(std::clamp(y*ln(x),-600.,600.)) : 0; }
inline constexpr double kYearDays=300;           // days of work in a year
inline constexpr double kOwnKmDay=25;            // a day on foot
inline constexpr double kPullN=55;               // seventy-five watts at a walk
// GIVEN(drags): what a loaded wheel on a dirt road and a slow hull in water hold back, as a share of their weight; to come out of Carriage.h, which knows the real ones.
inline constexpr double kWheel=.07, kHull=.003;

/// Between two lands. km: from the middle of one to that of the other; gap: of it open water out of sight of land; coast: a shore runs along all of it; folk: share of the way where somebody lives.
struct Border { int a=0, b=0; double km=1000, gap=0; bool coast=false; double folk=1; };
/// load: what one can carry, kg; fine: how truly they make things; hand: work of one against bare hands.
struct Means { double load=20, gravityG=1, fine=0, hand=1; };
struct Way { bool open=false; double work=1e30, loadKg=0, days=1e30; };       // work: years for a kilogram, there and back; loadKg: with one who goes; days: there
/// How far they find their way with no land in sight: as far as an angle read off a thing of theirs leaves them wrong by no more than one can see a coast from.
// GIVEN(sails): a coast is seen from fifty kilometres, a thing to take bearings with is as long as a hand, and a ship that rolls makes it ten times as wrong.
inline double sails(double fine) { return 50/(10*reach::fineOf(fine)/.2+1e-3); }
inline Way way(const Border& b, const Means& m) {
    Way w; const double pull=kPullN/(9.80665*std::max(m.gravityG,.05)), feet=m.load, wheels=m.fine>=reach::fine(1e-3) ? pull/kWheel*.8 : 0, hull=pull/kHull*.5; if (b.gap>0 && b.gap>sails(m.fine)) return w;
    const bool wet=b.coast || b.gap>0; w.open=true; w.loadKg=(wet ? hull : std::max(feet,wheels))*std::max(m.hand,1.); w.days=b.km/(kOwnKmDay*(wet ? 2 : 1)*pow(std::max(m.hand,1.),.4)); w.work=2*b.km/kOwnKmDay/kYearDays/w.loadKg; return w;
}

// GIVEN(wants): half of the free work goes into stuffs, the same share into each they know; to come out of what the things they make are made of (Goods.h).
inline constexpr double kWants=.5;
/// own: work for a kilogram by their own hands, 0: they cannot; free: years of free work a year.
inline constexpr int kGoods=kStuffs+1;           // the stuffs, and what lies only here and there: salt, hard stone, colours
struct Shop { std::array<double,kGoods> own{}; double free=0; };
struct Deal { double gain=0, bought=0; std::array<double,kGoods> price{}; };       // gain: work a year that dealing saves them; bought: share of their stuffs that comes from beyond
struct Road { double kg=0, goers=0, gain=0; };                                      // a year over a border; gain: work both ends would lose if it were shut
struct Settled { std::vector<Deal> deals; std::vector<Road> roads; };
/// risk: how many times dearer a border is than its way, for the danger on it, at least 1.
inline Settled settle(const std::vector<Shop>& shops, const std::vector<Border>& borders, const std::vector<Way>& ways, const std::vector<double>& risk) {
    const int n=int(shops.size()), m=int(borders.size()); Settled o; o.deals.resize(std::size_t(n)); o.roads.resize(std::size_t(m));
    std::vector<double> p(static_cast<std::size_t>(n)); std::vector<int> by(static_cast<std::size_t>(n));
    for (int k=0;k<kGoods;++k) {
        bool any=false; for (int i=0;i<n;++i) { const double own=shops[std::size_t(i)].own[std::size_t(k)]; p[std::size_t(i)]=own>0 ? own : 1e30; by[std::size_t(i)]=-1; any=any || own>0; } if (!any) continue;
        for (bool moved=true;moved;) { moved=false; for (int e=0;e<m;++e) if (ways[std::size_t(e)].open) { const double c=ways[std::size_t(e)].work*risk[std::size_t(e)]; const auto a=std::size_t(borders[std::size_t(e)].a), b=std::size_t(borders[std::size_t(e)].b); if (p[a]+c<p[b]*(1-1e-9)) { p[b]=p[a]+c; by[b]=e; moved=true; } else if (p[b]+c<p[a]*(1-1e-9)) { p[a]=p[b]+c; by[a]=e; moved=true; } } }
        for (int i=0;i<n;++i) { auto& d=o.deals[std::size_t(i)]; const double at=p[std::size_t(i)], own=shops[std::size_t(i)].own[std::size_t(k)]; if (at>1e29) continue; d.price[std::size_t(k)]=at; if (by[std::size_t(i)]<0) continue;
            const double x=own>0 ? own/at : 20, x4=x*x*x*x, part=(x4-1)/(x4+1), spend=kWants/kGoods*shops[std::size_t(i)].free, gain=part*spend*ln(std::min(x,20.)), kg=part*spend/at; d.bought+=part/kGoods; int at_=i, hops=0;      // hardly cheaper: hardly anything goes
            while (by[std::size_t(at_)]>=0 && hops++<n) { const int e=by[std::size_t(at_)]; auto& r=o.roads[std::size_t(e)]; r.kg+=kg; r.goers+=kg/std::max(ways[std::size_t(e)].loadKg,1.); r.gain+=gain; at_=borders[std::size_t(e)].a==at_ ? borders[std::size_t(e)].b : borders[std::size_t(e)].a; }
            d.gain+=gain*.5; o.deals[std::size_t(at_)].gain+=gain*.5; }      // both ends share what is saved: with no force between them neither can ask for all of it
    }
    return o;
}
} // namespace aiverse::genesis::barter
