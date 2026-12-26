#pragma once
// GENESIS, what a year is like for those who are about to build, taken from the story of Choice.h: how long they stay in one place, what an hour is worth, what
// fire and food cost, what their hands can do. No ages, no steps and no dates: everything follows from how many they are, what feeds them and what they have learnt.
//
//   const means::People people(home,seed,traits);          // home lived with phenomena::with(); once for a people, a second or two
//   const auto m=people.at(-4000);                          // shelter::Time and cells::Hands of that year; ovens, spades, carts and lamps are those they have made (Devise.h)
//
// Rough: a story of a whole people says nothing about one valley, so all live as the mean one does. Reach and the share of work done under a roof are estimates.
#include "Cells.h"
#include "Choice.h"
#include "Devise.h"
#include "Taste.h"
#include "Woods.h"

namespace aiverse::genesis::means {
struct Means { shelter::Time time; cells::Hands hands; double dense=0, reach=0, gathered=1; double liftHoursJ=0, ropePa=0; woods::Round woods{}; };      // dense: people a km2 of land; reach: how many the land within a walk feeds; gathered: share of food that nobody planted; liftHoursJ, ropePa: what raising costs by machine and what their ropes bear, 0 till somebody has them

inline Means of(const choice::Home& home, const choice::Story& s, const shelter::Body& b, double year) {
    Means m; if (s.years.empty()) return m; const choice::Year* y=&s.years.front(); for (const auto& q:s.years) if (q.year<=year) y=&q;
    const auto p=choice::purse(s,year,home.folk); auto& t=m.time; const auto& g=home.ground; const auto skill=[&](weigh::Skill k) { return p.skill[std::size_t(k)]; }; using weigh::Skill; using weigh::Stuff;
    t.year=year; t.hand=std::max(1.,p.hand); t.spare=p.spare; t.patience=p.patience; t.ease=p.ease; t.charm=p.charm; t.watts=p.watts+b.watts; const double home_=std::max(y->people-y->away,1.);
    // Food within an hour's walk. What grows wild there keeps so many; a camp of more eats the place bare and moves, one of fewer may stay as long as it likes.
    const double landKm2=4*shelter::kPi*g.radius*g.radius*home.land/1e6, wild=s.years.front().fed; m.dense=home_/landKm2; m.gathered=std::clamp(wild/std::max(y->fed,wild),0.,1.); const double walk=b.walkMps*3.6; m.reach=std::max(m.dense,1e-4)*shelter::kPi*walk*walk;
    // Who plants stays by the garden until its soil is tired: a few years at first, longer with all they learn about living things.
    const double q=m.reach*m.gathered/std::max(b.band,1), life=2*b.lifeYears, roam=std::clamp(q<1 ? q/(1-q) : life,.02,life), garden=std::min(life,3*dmath::pow(2.,skill(Skill::Living))); t.stay=m.gathered*roam+(1-m.gathered)*garden; t.people=int(std::clamp(m.reach,double(std::max(b.band,8)),2e6));
    // Work: what is left of the year when they have eaten. Of that some two thirds is done by hand in one place, where a roof helps.
    const double free=1-std::min(1.,.9/t.hand); t.farm=1-free; t.indoor=.08+.65*free; t.speed=1; t.foodHours=.9*shelter::kHours/(b.watts*shelter::kYear/1e6); t.haulKm=t.stay<1 ? .4 : .8;
    t.fuelHours=std::min(b.fire && g.tame && g.fuel>.05 ? .05/g.fuel : shelter::kNone,p.jouleWork>0 && p.watts>300 ? p.jouleWork*1e6*shelter::kHours+.01 : shelter::kNone); const double fine=skill(Skill::Fine); const bool power=p.watts>300 && fine>=6 && t.fuelHours<shelter::kNone; t.lamps=t.lifts=power; if (power) { t.lumen=std::min(150.,15*dmath::pow(2.,fine-6)); t.cools=t.fuelHours/3; }
    auto& h=m.hands; h.walls=lithos::walls(shelter::rockOf(g)); h.fire=b.fire && g.tame; h.trees=g.trees>.05; h.plants=std::max({g.trees,g.mats,g.grass})>.05; h.ice=g.warmC<-9; h.stone=g.rock>.02; h.fine=skill(Skill::Fine); h.living=skill(Skill::Living);
    const double heat=skill(Skill::Heat); h.heat=heat<4 || p.has(Stuff::Glass) ? heat : 3.9; h.spin=p.has(Stuff::Thread) ? skill(Skill::Spin) : std::min(4.9,skill(Skill::Spin)); return m;
}
/// A whole people: its story, and what it has found to work with.
struct People {
    choice::Home home; shelter::Body body; goods::Frame frame; choice::Story story; goods::Years years; devise::Life life; double charm=0, curvy=.5;
    People(const choice::Home& h, std::uint64_t seed, const kindred::Traits& f, double to=3000) : home(h), body(shelter::body(f)), frame(goods::frameOf(f)), story(choice::live(home,-10000,std::max(to,-9000.)+30)), years(home,story,seed), life(devise::unfold(years,frame,-10000,std::max(to,-9000.)+25)) { const auto& g=home.ground; taste::World w; w.rainMm=g.rainMm; w.cloud=g.cloud; const auto likes=taste::folk(f,taste::kinOf(f,g.rainMm),w); charm=likes.weight; curvy=double(likes.innate.trait[taste::Curve]); }
    People(const People&)=delete;
    devise::Numbers numbers(double year) const { return devise::numbers(life.at(year),years.at(year),frame); }
    /// A pit for a house is narrow: no beast and no engine on wheels goes down there, only what hands and their own step drive.
    double near(double year) const { const auto can=life.at(year); const auto k=std::size_t(devise::Need::Ground); double q=1; for (auto from:{devise::From::Limb,devise::From::Walk}) { const auto& e=can.each[k][std::size_t(from)]; if (e.row[0]>=0 && e.hours>0) q=std::max(q,can.bare[k]/e.hours); } return q; }
    Means at(double year) const {
        Means m=of(home,story,body,year); const auto n=numbers(year); auto& t=m.time; auto& h=m.hands; const double hand=t.hand;       // Devise.h counts hours of their own, here an hour is one of bare hands
        h.hotK=n.hotK; h.hotHours=n.hotK>0 ? n.heatHoursMJ*hand : 0; h.sheetM=n.sheetM; h.liftKg=n.liftM>3 ? n.liftKg : 0; h.fineM=n.fineM>0 ? n.fineM : 3e-3; { const auto can=life.at(year); const auto k=std::size_t(devise::Need::Shape); h.rock=can.hours[k]>0 ? std::max(1.,can.bare[k]/can.hours[k]) : 1; }       /* a stone wants shaping, which is slower than breaking rock */ t.digs=near(year); t.carryHours=n.carryHoursTkm; t.carryKg=n.carryKg; t.lumen=0; t.cools=n.coolHoursMJ>0 ? n.coolHoursMJ*hand : shelter::kNone; t.lifts=n.liftM>5; t.lamps=n.lumenW>0; if (n.lumenW>0) { t.lumen=n.lumenW; const double watt=years.at(year).watt*1e6/3.156e7*shelter::kHours; if (watt>0) t.fuelHours=std::min(t.fuelHours,watt); }
        // Wood and stalks about the place: hearths and houses take from the same, and the land of a people is not wider than their number leaves it. Who has lamps burns no wood any more; what is dug out gets cheap with what a hand does, as in Decline.h.
        { woods::Take take; const auto& g=home.ground; const auto p=shelter::place(g); take.people=t.people; take.years=t.stay; take.fire=h.fire && !t.lamps && t.fuelHours<1e3 ? 5.25*body.watts : 0; take.build=take.straw=25; take.roomKm2=t.people/std::max(m.dense,1e-6); take.fields=(1-m.gathered)*.4; if (g.coal) take.dug=10/std::max(hand,.5); m.woods=woods::settle(t,p,body,take,g.flux); h.stemM=woods::stem(p,g.flux); h.growsM=woods::thickens(p,g.flux,h.living); h.sod=woods::sod(p,g.flux); h.ice=woods::snow(p,t); }      // GIVEN(fields): 0.4 ha feed a head; 25 kg a head a year: a house of two tons for eight that lasts ten years
        h.limbs=frame.hands; h.tips=frame.tips; h.hold=std::uint8_t(frame.hold); h.armM=frame.arm; h.frames=h.rock>=2; h.charm=charm; h.curvy=curvy; /* a frame is cut and joined: whoever cuts no quicker than with bare hands has none */ m.liftHoursJ=n.liftHoursJ*hand; m.ropePa=n.ropePa; return m;
    }
};
} // namespace aiverse::genesis::means
