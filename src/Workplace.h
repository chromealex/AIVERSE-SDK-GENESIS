#pragma once
// GENESIS, where a people works: which of its machines stand in every house, which are shared, by how many, and what the place asks for where the shared ones stand together. No workshop is given:
// where nobody shares a machine there is none.
//
//   const auto w=workplace::place(people.life.at(year),people.years.at(year),body,time,village);   // Means.h: People
//   w.floorM2, w.workers, w.saves, w.firedW;                                                        // what a building for it has to hold; w.any(): there is something to put into one
//   commons::live(commons_site,workplace::ask(w,commons_site),seed)                                 // its form, by Commons.h
//
//   a machine costs   work to make and to renew, and the floor it stands on; the fewer share it the more of that falls to each
//   the way there     whoever has it not at home goes there with what he can carry, as often as his load is used up; the more share it the farther they live
//   together          one way serves for all the work that is done in one place, so what is shared stands together
// What a machine is, what drives it and what it weighs is found by Devise.h.
#include "Commons.h"
#include "Devise.h"

namespace aiverse::genesis::workplace {
using devise::Need; using shelter::kHours;
struct Village { double people=100, landM2=80, floorHours=5, household=3; };      // landM2: ground for a head, ways and all; floorHours: hours a year that a square metre of a house costs them; household: who live together
struct Bench { Need need=Need::Crush; devise::Device by; double units=0, hours=0, saves=0, floorM2=0, costs=0, trips=0; double shared=0; bool home=true; };      // units, hours, trips: a year for a head, a hole counted as a kilogram; saves: hours a year for a head against bare hands; costs: hours a year for the machine; shared: how many share one where that costs least
struct Place { std::vector<Bench> all; double people=0, floorM2=0, workers=0, hours=0, saves=0, kg=0, watts=0, firedW=0, wayHours=0; bool any() const { return people>0; } };      // people: who share it; workers: at once; hours, saves, wayHours: a year for all of them

// GIVEN(comes): grain, fibre, wood and metal are brought to the machine; ground, rock, loads and water stay where they are, and there the machine goes. By what the work of Devise.h is done on.
inline constexpr std::array<bool,devise::kNeeds> kComes{false,false,false,false,false,true,true,true,true,true,false,false};
// GIVEN(machine-floor): a machine takes half a ton to the cubic metre of the room it fills and is no lower than half of who works at it; about it each of its crew has room to lie down.
inline double floorOf(const devise::Device& d, const shelter::Body& b) { const double m3=d.kg/500; return m3/std::max(.5*b.heightM,std::cbrt(m3))+std::max(1.,d.crew)*b.lie(); }
/// How far those who live on so much ground have it to its middle, metres.
inline double farM(double people, double landM2) { return std::sqrt(people*landM2/shelter::kPi)*2/3; }

inline Place place(const devise::Can& can, const goods::Then& then, const shelter::Body& body, const shelter::Time& time, const Village& v) {
    Place o; const double most=std::max(v.people,v.household), load=std::max(time.carryKg,body.loadKg); const auto way=[&](double g) { return g<=v.household ? 0. : 2*farM(g,v.landM2)/(std::max(body.walkMps,.05)*3600)*time.hand; };
    for (int n=0;n<devise::kNeeds;++n) { const auto N=std::size_t(n); if (!kComes[N]) continue; const auto& d=can.by[N]; if (d.row[0]<0 || d.kg<=0) continue; Bench b; b.need=Need(n); b.by=d; const auto& w=devise::kWant[N]; b.units=w.want*dmath::pow(time.hand,.6); b.hours=b.units*d.hours; b.saves=w.bare>0 ? std::max(0.,(can.bare[N]-d.hours)*w.want) : 0;      // what they have more of by machines nobody would make by hand
        b.floorM2=floorOf(d,body); b.costs=d.cost*(1/std::clamp(then.of(d.frame).lasts,2.,20.)+1/std::max(time.patience,1.))+b.floorM2*v.floorHours; b.trips=std::clamp(b.units/std::max(load,1e-6),1.,365.);
        double least=1e300; for (double g=v.household;;g=std::min(g*1.26,most)) { const double busy=std::max(1.,g*b.hours/(kHours*std::max(d.crew,.5))), each=b.costs*std::ceil(busy-1e-9)/g+b.trips*way(g); if (each<least) { least=each; b.shared=g; } if (g>=most) break; }
        b.home=b.shared<=v.household*1.01; o.all.push_back(b); }
    // What is shared stands in one place, if the way that is saved is worth more than having some of it nearer.
    double cost=0, trips=0; int many=0; for (const auto& b:o.all) if (!b.home) { cost+=b.costs; trips=std::max(trips,b.trips); ++many; } if (!many) return o;
    double least=1e300; for (double g=v.household*1.26;;g=std::min(g*1.26,most)) { const double each=cost/g+trips*way(g); if (each<least) { least=each; o.people=g; } if (g>=most) break; }
    for (const auto& b:o.all) if (!b.home) { const double busy=std::ceil(std::max(1.,o.people*b.hours/(kHours*std::max(b.by.crew,.5)))-1e-9); o.floorM2+=b.floorM2*busy; o.kg+=b.by.kg*busy; o.watts=std::max(o.watts,b.by.watts); o.hours+=b.hours*o.people; o.saves+=b.saves*o.people; } o.wayHours=trips*way(o.people)*o.people; o.workers=std::max(1.,std::ceil(o.hours/kHours));
    // GIVEN(work-fire): where something hard is shaped by those who melt metal, a fire of fifteen kilowatts stands by each who works, as in Commons.h.
    for (const auto& b:o.all) if (!b.home && b.need==Need::Shape && can.hotK>1300) o.firedW=15000*o.workers; return o;
}
/// The same as Commons.h asks of a building. In the open the work is lost as often as the weather spoils it, and the machines with it.
inline commons::Ask ask(const Place& p, const commons::Site& s) {
    commons::Ask q; q.deed=commons::Deed::Forge; if (!p.any()) return q; q.heads=p.workers; q.eachM2=p.floorM2/p.workers; q.worth=p.saves+p.hours; q.openly=std::min(.85,s.base.windLoss+s.base.wetLoss); q.firedW=p.firedW; q.light=1; return q;
}
} // namespace aiverse::genesis::workplace
