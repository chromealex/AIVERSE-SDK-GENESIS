#pragma once
// GENESIS, how many live together in one place, out of food, carrying and walking. There is no size of a camp, a village or a city here, and no step that brings one.
//
// Food grows spread over the land and has to come together where people are. Whoever gathers or tills walks there and back in a day, so a place that feeds itself has as many as the ground
// within that walk feeds. Those who need not till can live anywhere, if food is carried to them: how far that pays follows from what a ton costs to move (Carriage.h) against what one earns.
// Of all who can be fed so, the greatest town gets its part, for there are others beside it. And a town cannot be wider than one crosses in the time a day leaves for it, on foot or by what they ride.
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
// GIVEN(food-share): of what one earns, how much can go into bringing food to him.
inline constexpr double kPays=.25;

// GIVEN(one-market): food and orders that are longer than a month on the way hold no town together (from Rome to the ends of its land it was about that).
inline constexpr double kDays=30;

struct Size { double year=0, people=0, watts=0, free=0, inland=0, port=0, fedKm=0, seaKm=0, walkKm=0, village=0; };      // people: all on the planet; watts: a head, body and all; fedKm, seaKm: from how far food comes; walkKm: half the width a town can have; village: who live by the ground they can walk to

namespace detail {
using goods::detail::pow; inline constexpr double kPi=3.14159265358979;
/// The greatest of the towns that so many townspeople make: the second is half of it, the third a third, down to a thousand heads.
inline double first(double all) { return all/(1+dmath::log(std::max(all/1000,1.))); }
}
/// way: how they are fed, as in Fare.h.
inline Size size(const Then& t, const Frame& f, double all, double landKm2, double radiusM, int way, bool sea_) {
    using namespace detail; Size o; o.year=t.year; o.people=all; o.watts=t.state.watts+f.foodW; const auto& g=t.state.ground; const double globe=4*kPi*radiusM*radiusM*1e-6, walk=std::max(f.walkMps,.3)*3.6, good=std::clamp(g.grow,.05,1.), D=all/std::max(landKm2,1.)/good;      // D: people on a square kilometre of good ground
    const auto ring=[&](double hours) { const double r=hours*walk*.75; return kPi*r*r; };      // there and back, two thirds of the way out on the average
    const bool fields=way!=0, open=g.abode==nation::Abode::Land || g.abode==nation::Abode::Floor; o.free=std::clamp(1-.9/std::max(t.hand,.9),0.,.98);
    // Round a place the ground is used as far as it goes, however empty the rest of the planet still is.
    const double holds=std::max(D,fare::field(g,landKm2*1e6,globe*1e6,way,sea_,t.state.art(phenomena::Art::Life),f.foodW).most/std::max(landKm2,1.)/good); o.village=std::max(open ? holds*ring(fields ? kAcross : kGather)*(1-(fields ? o.free : 0)) : g.mostTown>0 ? std::min(all,double(g.mostTown)) : all,8.);
    if (!fields) { o.inland=o.port=o.village; return o; }      // what grows by itself does not wait in a barn
    const double ton=f.foodW*3.156e7/1.4e7/1000; carriage::Route land{{"",""},100,1000}, sea{{"",""},1500,1000,false,true}, town{{"",""},10,1e5,true};
    const auto best=[&](const carriage::Route& r) { const auto w=carriage::ways(t,f,r); return w.empty() || w[0].no!=weigh::No::None ? carriage::Carrier{} : w[0]; };
    const auto by=best(land), ship=best(sea), ride=best(town); const auto month=[&](const carriage::Carrier& c) { return kDays*std::max(c.mps,.1)*3.6*(c.push==carriage::Push::Walk || c.push==carriage::Push::Beasts ? 10 : 24); }; o.fedKm=std::min(kPays*t.hand/(ton*std::max(by.tonKm,1e-12)),month(by)); o.seaKm=g.sea>.05 && ship.tonKm<1e29 ? std::min(kPays*t.hand/(ton*std::max(ship.tonKm,1e-12)),month(ship)) : 0;
    const double reached=std::min(all,D*kPi*o.fedKm*o.fedKm), shore=std::min(all,std::max(reached,D*kPi*o.seaKm*o.seaKm*std::min(1.,landKm2/globe)));
    const double pace=ride.mps>f.walkMps*1.2 ? 10/(10/(ride.mps*3.6)+.2) : walk; o.walkKm=kAcross*std::max(pace,walk)*.75; const double each=kEach*pow(f.massKg/66,.67)*pow(std::max(t.hand,1.),.4), room=kPi*o.walkKm*o.walkKm*1e6/each;
    o.inland=std::max(o.village,std::min(first(reached*o.free),room)); o.port=std::max(o.inland,std::min(first(shore*o.free),room)); return o;
}
inline std::vector<Size> history(const goods::Years& y, const Frame& f, double landKm2, double radiusM, double from=-10000, double to=3000, double step=100) {
    std::vector<Size> o; for (double year=from;year<=to;year+=step) { const choice::Year* q=nullptr; for (const auto& k:y.story.years) if (k.year<=year) q=&k; if (!q) continue; o.push_back(size(y.at(year),f,std::max(q->people-q->away,1.),landKm2,radiusM,q->eats>=0 ? (q->eats>>5)&15 : 0,q->eats>=0 && (q->eats&3)==int(choice::Place::Sea))); } return o;
}
inline Size at(const std::vector<Size>& all, double year) {
    if (all.empty()) return {}; if (year<=all.front().year) return all.front(); for (std::size_t i=1;i<all.size();++i) if (year<all[i].year) { const auto& a=all[i-1]; const auto& b=all[i]; const double u=(year-a.year)/(b.year-a.year); Size o; o.year=year; for (double Size::* p:{&Size::people,&Size::watts,&Size::free,&Size::inland,&Size::port,&Size::fedKm,&Size::seaKm,&Size::walkKm,&Size::village}) o.*p=a.*p+(b.*p-a.*p)*u; return o; } return all.back();
}
} // namespace aiverse::genesis::throng
