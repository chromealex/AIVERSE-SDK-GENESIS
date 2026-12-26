#pragma once
// GENESIS, how many live together in one place, out of food, carrying and walking. There is no size of a camp, a village or a city here, and no step that brings one.
//
// Food grows spread over the land and has to come together where people are. Whoever gathers or tills walks there and back in a day, so a place that feeds itself has as many as the ground
// within that walk feeds. Those who need not till can live anywhere, if food is carried to them: how far that pays follows from what a ton costs to move (Carriage.h) against what one earns.
// That is out and back, against the wind too, and by sea only what grows near a shore.
// Of all who can be fed so, the greatest town gets its part, for there are others beside it, down to the smith of a single village. And a town cannot be wider than one crosses in the time a day leaves for it, on foot or by what they ride.
//
//   const auto all=throng::history(years,body,landKm2,radiusM);      // years: goods::Years; every hundred years
//   const auto t=throng::at(all,year);                               // t.inland, t.port: people of the greatest town away from the sea and by it; t.free: share of those who need not till
//
// No engine, no files, no chance. Estimates: docs/throng.md.
#include "Carriage.h"

#include <algorithm>
#include <vector>

namespace aiverse::genesis::throng {
using goods::Frame; using goods::Then;
// GIVEN(day-out): hours a day that go into walking for food and through a town, measured on the Earth among gatherers, villagers and townsmen alike.
inline constexpr double kGather=4, kAcross=1;
// GIVEN(town-room): square metres of a town for one body of ours, streets and all, where all go on foot (Rome and the walled towns: twenty to a hundred); who can do more takes more.
inline constexpr double kEach=50;

// GIVEN(one-market): a town is held together by what comes within a month of being asked for: the word or the empty hold goes out, the food comes back.
inline constexpr double kDays=30;
// GIVEN(lands): dry land lies in half a dozen pieces, as on the Earth; it tells how much of it is near a shore.
inline constexpr double kLands=6;

// GIVEN(uneven): how unevenly people stand on the land. Rain, warmth, soil, slope and water multiply, so the numbers on a square kilometre scatter as the exponent of a bell; its width is that of the Earth in the year 0:
// Italy 1.1, Egypt 1.6, the plain of the Yellow River 1.8, by the part of all people on their part of the land. To come out of the map of each planet.
inline constexpr double kUneven=1.5;
// GIVEN(bare-spare): with bare hands one in ten need not till; to come out of a harvest less its seed and what spoils.
inline constexpr double kSpare=.1;

struct Size { double year=0, people=0, watts=0, free=0, inland=0, port=0, fedKm=0, seaKm=0, walkKm=0, village=0; };      // people: all on the planet; watts: a head, body and all; fedKm, seaKm: from how far food comes; walkKm: half the width a town can have; village: who live by the ground they can walk to

namespace detail {
using goods::detail::pow; inline constexpr double kPi=3.14159265358979;
/// The greatest of the places where those live who need not till: the second is half of it, the third a third, and so down to the few of them in a single village, for most of what they make is wanted there.
inline double first(double all, double least) { return all/(1+dmath::log(std::max(all/std::max(least,1.),1.))); }
/// Share of a bell below x, and where a share ends; right to a few parts in ten thousand (Abramowitz and Stegun 26.2.17 and 26.2.23).
inline double under(double x) { const double a=std::fabs(x), t=1/(1+.2316419*a), tail=dmath::exp(-a*a/2)*.3989422804*t*(.319381530+t*(-.356563782+t*(1.781477937+t*(-1.821255978+t*1.330274429)))); return x>0 ? 1-tail : tail; }
inline double ends(double p) { if (p>=.5) return p>=1 ? 8 : -ends(1-p); const double t=std::sqrt(-2*dmath::log(std::max(p,1e-15))); return -(t-(2.515517+t*(.802853+t*.010328))/(1+t*(1.432788+t*(.189269+t*.001308)))); }
/// Share of all people who live on the fullest part of the land.
inline double fullest(double part) { return part>=1 ? 1 : part<=0 ? 0 : under(ends(part)+kUneven); }
}
/// way: how they are fed, as in Fare.h.
inline Size size(const Then& t, const Frame& f, double all, double landKm2, double radiusM, int way, bool sea_) {
    using namespace detail; Size o; o.year=t.year; o.people=all; o.watts=t.state.watts+f.foodW; const auto& g=t.state.ground; const double globe=4*kPi*radiusM*radiusM*1e-6, walk=std::max(f.walkMps,.3)*3.6, good=std::clamp(g.grow,.05,1.), D=all/std::max(landKm2,1.)/good;      // D: people on a square kilometre of good ground
    const auto ring=[&](double hours) { const double r=hours*walk*.75; return kPi*r*r; };      // there and back, two thirds of the way out on the average
    const bool fields=way!=0, open=g.abode==nation::Abode::Land || g.abode==nation::Abode::Floor; o.free=std::clamp(1-(1-kSpare)/std::max(t.hand,1-kSpare),0.,.98);
    // Round a place the ground is used as far as it goes, however empty the rest of the planet still is.
    const double holds=std::max(D,fare::field(g,landKm2*1e6,globe*1e6,way,sea_,t.state.art(phenomena::Art::Life),f.foodW).most/std::max(landKm2,1.)/good); o.village=std::max(open ? holds*ring(fields ? kAcross : kGather)*(1-(fields ? o.free : 0)) : g.mostTown>0 ? std::min(all,double(g.mostTown)) : all,8.);
    if (!fields) { o.inland=o.port=o.village; return o; }      // what grows by itself does not wait in a barn
    const double ton=f.foodW*3.156e7/1.4e7/1000; carriage::Route land{{"",""},100,1000}, sea{{"",""},1500,1000,false,true}, town{{"",""},10,1e5,true};
    const auto best=[&](const carriage::Route& r) { const auto w=carriage::ways(t,f,r); return w.empty() || w[0].no!=weigh::No::None ? carriage::Carrier{} : w[0]; };
    const auto by=best(land), ship=best(sea), ride=best(town); const auto month=[&](const carriage::Carrier& c) { // What goes by itself goes on at night.
        const bool sail=c.push==carriage::Push::Sail; const double hours=c.push==carriage::Push::Walk || c.push==carriage::Push::Beasts ? carriage::detail::kHaul : 24, pace=std::max(c.mps,.1)*3.6*(sail ? 2/(1+1/carriage::detail::kBeats) : 1); return kDays/2*pace*hours; };
    // Who brings the food eats of it: from so far that one feeds only himself by carrying nothing comes, and of what grows nearer the part goes to those on the road. Nobody sets what may be paid for it.
    const auto feeds=[&](const carriage::Carrier& c) { return t.hand/(ton*std::max(c.tonKm,1e-12)); }; const double landEnd=feeds(by), seaEnd=feeds(ship); o.fedKm=std::min(landEnd,month(by)); o.seaKm=g.sea>.05 && ship.tonKm<1e29 ? std::min(seaEnd,month(ship)) : 0;
    // The greatest town stands where people stand thickest, and no thicker than their fields bear. By sea only that comes which grows near a shore: as far from it as food is carried by land.
    const double most=holds, across=std::sqrt(landKm2/kLands/kPi), strip=1-pow(1-std::min(1.,o.fedKm/across),2), round=kPi*o.fedKm*o.fedKm;
    const double coast=round+kPi*o.seaKm*o.seaKm*std::min(1.,landKm2/globe)*strip; const auto live=[&](double km2) { return std::min(all*fullest(km2/std::max(landKm2,1.)),most*km2); }; const double reached=live(round)*(1-2*o.fedKm/(3*landEnd)), shore=std::max(reached,live(coast)*std::max(0.,1-2*o.seaKm/(3*seaEnd)-o.fedKm/(2*landEnd)));
    const double pace=ride.mps>f.walkMps*1.2 ? 10/(10/(ride.mps*3.6)+.2) : walk; o.walkKm=kAcross*std::max(pace,walk)*.75; const double each=kEach*pow(f.massKg/66,.67)*pow(std::max(t.hand,1.),.4), room=kPi*o.walkKm*o.walkKm*1e6/each;
    const double few=o.village*o.free; o.inland=std::max(o.village,std::min(first(reached*o.free,few),room)); o.port=std::max(o.inland,std::min(first(shore*o.free,few),room)); return o;
}
inline std::vector<Size> history(const goods::Years& y, const Frame& f, double landKm2, double radiusM, double from=-10000, double to=3000, double step=100) {
    std::vector<Size> o; for (double year=from;year<=to;year+=step) { const choice::Year* q=nullptr; for (const auto& k:y.story.years) if (k.year<=year) q=&k; if (!q) continue; o.push_back(size(y.at(year),f,std::max(q->people-q->away,1.),landKm2,radiusM,q->eats>=0 ? (q->eats>>5)&15 : 0,q->eats>=0 && (q->eats&3)==int(choice::Place::Sea))); } return o;
}
inline Size at(const std::vector<Size>& all, double year) {
    if (all.empty()) return {}; if (year<=all.front().year) return all.front(); for (std::size_t i=1;i<all.size();++i) if (year<all[i].year) { const auto& a=all[i-1]; const auto& b=all[i]; const double u=(year-a.year)/(b.year-a.year); Size o; o.year=year; for (double Size::* p:{&Size::people,&Size::watts,&Size::free,&Size::inland,&Size::port,&Size::fedKm,&Size::seaKm,&Size::walkKm,&Size::village}) o.*p=a.*p+(b.*p-a.*p)*u; return o; } return all.back();
}
} // namespace aiverse::genesis::throng
