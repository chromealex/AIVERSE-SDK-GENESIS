#pragma once
// What the hands of a people of peoples_table.h can put into a building that works (src/Burden.h) in one year of their own history: no choice of mine between what is grown and what is forged.
// All stuffs they have that year stand side by side with what an hour of theirs buys, and the search takes the cheapest that holds.
//
//   const auto st=peoples::story(r,7); const double y=peoples::when(r,*st,3,false); const auto c=peoples::craft(r,*st,y);
#include "later_table.h"
#include "../../src/Burden.h"
namespace peoples {
/// folk() tells of hand, heat, what grows and prices; devise::numbers() what their machines lift.
inline burden::Craft craft(const Row& r, const Story& s, double year) {
    const auto f=folk(r,s,year); const auto n=devise::numbers(s.life.at(year),s.years->at(year),s.frame); burden::Craft c; c.hand=std::max(1.,f.hand); c.hotK=std::max(300.,f.hotK); c.heatHoursMJ=f.hotK>0 ? f.heatHoursMJ : 1e3; c.living=f.living; c.liftKg=n.liftM>0 ? n.liftKg : 0;
    const auto price=[&](goods::Make m) { const double h=f.hoursKg[std::size_t(m)]; return h>0 ? h : -1.; }; c.ironHours=price(goods::Make::Iron); c.lightHours=price(goods::Make::Light);
    // They choose with aim from the day they know that like begets like, Living 3; seed kept without a thought before that is not counted.
    if (c.living>3) for (double y=year-50;y>-9900 && means::of(s.home,s.story,s.body,y).hands.living>=3;y-=50) c.bred+=50;
    if (r.minds>1) c.rival=0; return c; }
/// The year in which one of them does the work of so many bare hands; one: the last year before anything helps them. 1e9: never.
inline double year(const Row& r, const Story& s, double hands) { if (hands>1) return when(r,s,hands,hands>=10); for (double y=-9900;y<12000;y+=50) if (folk(r,s,y).hand>1.05) return y-50; return 12000; }
} // namespace peoples
