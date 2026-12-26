#pragma once
// GENESIS, trials and errors: a search that knows nothing of what it looks for. Who asks says how a thing is changed a little, what it is worth and how to make sure;
// the search decides what stays. At first much is let pass that is worse, less and less later (annealing).
//
// Three ways to reckon, from cheap to dear, so that most trials never see the dear one:
//   hope    cheap, and never less than what the dear one would say. Too little hope: the trial is dropped at once
//   weigh   the whole, but quick: rough numbers, begun from those of the state before it. It may stop as soon as it is sure to end below `least`
//   prove   as exact as it gets. Only for what would be the best so far, and not even for each of those: they wait on a shelf, and the newest that holds wins
//
//   struct Task {
//       using Shape=...;                                       // enough to go on from, and to prove
//       bool change(seek::Dice&, double at);                   // makes a trial out of the state; at: 0 at the beginning, 1 at the end. false: nothing changed
//       double hope(double at);  double weigh(double at, double least);  double mark(double at);     // of the trial, twice; of the state, as strict as it is by now
//       double heat(double at);                                // how much worse may pass
//       void take();                                           // the trial is the state from now on
//       bool good(double& worth);                              // is the state a thing one could give out, and what is it worth
//       Shape shape();  void back(const Shape&);               // the state, kept; and again
//       bool prove(Shape&, double& worth);                     // does it hold when looked at closely, and what is it worth then
//       double slack();                                        // so far may the state fall behind the best before it goes back to it
//   };
//   seek::Search<Task> s{task,seek::dice(seed),trials}; while (!s.step(200)) {}      // or a few trials between two pictures: s.best(), s.done() at any time
//
// Searches do not know of each other: several seeds may run at once, on as many cores as there are. The same seed gives the same thing whatever the size of the steps.
// No engine, no files.
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace aiverse::genesis::seek {
struct Dice { std::uint64_t r; double roll() { r+=0x9e3779b97f4a7c15ull; std::uint64_t z=r; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; } int pick(int n) { return std::min(n-1,int(roll()*n)); } double bell() { double a=roll(); a+=roll(); a+=roll(); a+=roll(); return (a-2)*1.7; } };      // one after another: in one sum, or as arguments of one call, compilers roll in an order of their own
inline Dice dice(std::uint64_t seed) { Dice d{(seed^0x5851f42d4c957f2dull)*0xd1342543de82ef95ull}; for (int i=0;i<4;++i) d.r^=std::uint64_t(d.roll()*0x1p52)<<11; return d; }

template<class Task> struct Search {
    using Shape=typename Task::Shape; struct Held { Shape shape; double worth=0; };
    Task& task; Dice luck; int trials=0, k=0, tried=0, weighed=0, taken=0, proved=0; double floor=0;      // floor: what is there without any search; only what is worth more is kept
    Search(Task& t, Dice d, int n, double least=0) : task(t), luck(d), trials(n), floor(least) {}
    /// Goes on for n trials; true when all are done.
    bool step(int n) {
        for (;n-->0 && k<trials;++k) {
            const double at=double(k)/trials; if (k%kRound==0) { settle(); if (at>.5 && !held_.empty()) { double now=0; const bool fine=task.good(now); if (!fine || held_.back().worth>now+task.slack()) task.back(held_.back().shape); } }
            if (!task.change(luck,at)) continue; ++tried; const double least=task.mark(at)+task.heat(at)*dmath::log(std::max(luck.roll(),1e-12)); if (task.hope(at)<least) continue; ++weighed; if (task.weigh(at,least)<least) continue;
            task.take(); ++taken; double worth=0; if (task.good(worth) && worth>std::max(floor,waiting_.empty() ? best() : waiting_.back().worth)) { if (waiting_.size()>=kShelf) waiting_.erase(waiting_.begin()); waiting_.push_back({task.shape(),worth}); }
        }
        if (k>=trials) settle(); return k>=trials;
    }
    bool done() const { return k>=trials; } bool any() const { return !held_.empty(); }
    double best() const { return held_.empty() ? floor : held_.back().worth; } const Shape& shape() const { return held_.back().shape; }
    /// The best was looked at once more, from nothing, and does not hold: the one before it.
    void drop() { held_.pop_back(); }
private:
    static constexpr int kRound=97; static constexpr std::size_t kShelf=6; std::vector<Held> waiting_, held_;
    void settle() { while (!waiting_.empty()) { auto h=std::move(waiting_.back()); waiting_.pop_back(); ++proved; if (task.prove(h.shape,h.worth) && h.worth>best()) { if (held_.size()>=kShelf) held_.erase(held_.begin()); held_.push_back(std::move(h)); waiting_.clear(); } } }
};

/// Several begin with luck of their own; after a small part of the way the one that promises most goes on alone. Where a search ends is mostly decided early, while much is
/// still let pass that would not hold: a dozen beginnings cost less than a second search and seldom end where a single one gets stuck. What looks promising then may need
/// the whole long way to be made sound, so one that goes far is worth more than several that go half as far.
template<class Task> struct Race {
    std::vector<Search<Task>> all; int trials, first; std::size_t ahead=0; bool chosen=false;
    /// Tasks at the same start; they must stay where they are as long as this lives. part: how far each goes before one is chosen.
    Race(std::vector<Task>& tasks, std::uint64_t seed, int n, double part, double least=0) : trials(n), first(int(n*part)) { for (std::size_t i=0;i<tasks.size();++i) all.push_back({tasks[i],dice((seed^seed>>31)*0xbf58476d1ce4e5b9ull^(i+1)*0x94d049bb133111ebull),n,least}); }
    /// Goes on for n trials of all together; true at the end. On many cores: every all[i].step(first) by itself, then step() does the choice and the rest.
    bool step(int n) {
        for (std::size_t i=0;i<all.size() && !chosen;++i) { if (all[i].k>=first) continue; const int go=std::min(n,first-all[i].k); if (go<=0) return false; all[i].step(go); n-=go; if (all[i].k<first) return false; }
        if (!chosen) { chosen=true; const double at=double(first)/trials; for (std::size_t i=1;i<all.size();++i) if (all[i].task.mark(at)>all[ahead].task.mark(at)) ahead=i; } return all[ahead].step(n);
    }
    Search<Task>& lead() { return all[ahead]; }
};
} // namespace aiverse::genesis::seek
