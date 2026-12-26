#pragma once
// GENESIS, when it pays to take, to give way and to join. There is no calendar of wars, no temper of a people and no list of realms.
//
// Two neighbours each have something the other could take. To fight costs both: the work of those who fight, the dead, what is burnt, and the dealings that end. So there is nearly always
// a price on which both would do better than on a fight, and mostly it is paid: the weaker gives, or nobody asks. They fight when they do not agree on who would win, and by more than
// the fight would cost them (Fearon 1995). That is all there is to war here; the rest follows:
//   hunger         makes what the other has worth more, and those who would starve have less to lose.
//   dealings       are lost in a war, and those who come and go tell how strong the other is.
//   distance       whoever carries his food can go no farther than the food lasts.
//   force          the more of it a fighter has in hand, the more is burnt, until no prize is worth it; a mistake then costs a world.
//   joining        two are one when what they save by it, guards and what a third would take, is more than it costs to rule so far.
// No engine, no files; chance is handed in.
#include "Barter.h"

namespace aiverse::genesis::strife {
using barter::pow; using barter::ln;
// GIVEN(fight): a wall and the home ground are worth half as many again; one in seven who fight dies; what share of the force in hand burns what others have built. Counts of old and new wars of the Earth.
inline constexpr double kHome=1.5, kDies=.15, kBurn=.04;
inline constexpr double kHeadJ=1e9;            // to undo what is built for one: a hundred tons of it at ten kilojoules a kilogram
// GIVEN(rule): how many days off a word may still be obeyed: some two weeks, three times as far for those who write.
inline constexpr double kRuleDays=14;
// GIVEN(blind): how wrong they are about the strength of one they never meet, as a power of e.
inline constexpr double kBlind=1;

/// people; idle: share not needed for food; hand: work of one against bare; metal: share of the arms that could be of metal; split: into how many who do not obey one another; watts: a head.
struct Host { double people=0, idle=0, hand=1, metal=0, split=1, watts=0; };
inline double fighters(const Host& h) { return h.people*std::min(.02+.15*h.idle,.12); }
/// Strength: fighters, each worth what he does with his hands and what he holds; those who obey nobody in common come one after another.
inline double strength(const Host& h) { return fighters(h)*std::max(h.hand,1.)*(1+h.metal)/std::sqrt(std::max(h.split,1.)); }
/// Share of a host that is still there when its food has to go along for so long.
inline double arrives(const barter::Way& w, double foodKgDay) { return w.open ? dmath::exp(-2*w.days*foodKgDay/std::max(w.loadKg,1.)) : 0; }
inline double wins(double a, double b) { return a/std::max(a+kHome*b,1e-9); }
/// Share of what the other has built that so many burn.
inline double burns(const Host& by, double there, double people) { return std::min(.7,fighters(by)*there*(150+by.watts)*3.15e7*kBurn/(std::max(people,1.)*kHeadJ)); }

// GIVEN(arsenal): a tenth of the work of all who fight goes into what gives the most at a blow, and it is kept for twenty years; of what a great blast gives a tenth breaks houses, for near by it breaks them many times over; half of those die whose houses go in an instant. Counts of the arsenals and of the two cities of 1945.
inline constexpr double kArms=.1, kKept=20, kBreaks=.1, kUnder=.5;
/// Share of the other's houses that go at one blow. bursts: joules that a year of work lays up in nuclei. It flies over walls and hosts, so who is the stronger does not matter, and both have it.
inline double flash(const Host& by, double bursts, double people) { return bursts>0 ? std::min(.7,fighters(by)*std::max(by.hand,1.)*kArms*kKept*bursts*kBreaks/(std::max(people,1.)*kHeadJ)) : 0; }

enum class Ends : std::uint8_t { Peace, Gives, War };
/// prize: work a year that could be taken, over the years they look ahead; costA, costB: of a fight; thinksA, thinksB: how likely each holds it that A wins.
struct Quarrel { double prize=0, costA=0, costB=0, thinksA=0, thinksB=0; };
struct Verdict { Ends ends=Ends::Peace; double gives=0; };      // gives: share of the prize paid without a fight
inline Verdict judge(const Quarrel& q) {
    Verdict v; if (q.prize<=0 || q.thinksA*q.prize<=q.costA) return v; if ((q.thinksA-q.thinksB)*q.prize>q.costA+q.costB) { v.ends=Ends::War; return v; } v.ends=Ends::Gives; v.gives=std::clamp(q.thinksA-q.costA/q.prize,0.,1.); return v;
}
/// How often two of the same strength fight, a share of all such pairs (who comes by night has no wall before him): where many small ones live side by side nobody needs to draw lots. blind: spread of what they think, as a power of e.
inline double often(double prize, double cost, double blind) { if (prize<=0) return 0; const double p=.5; if (p*prize<=cost*.5) return 0; const double x=cost/prize/std::max(p*(1-p)*blind*1.41421,1e-6); return .5*dmath::exp(-.717*x-.416*x*x); }      // the tail of a bell
/// How far a word is obeyed, km.
inline double rules(double kmDay, bool writes) { return kRuleDays*kmDay*(writes ? 3 : 1); }
} // namespace aiverse::genesis::strife
