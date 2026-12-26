#pragma once
// GENESIS, a people through its own years up to its engines, as Later.h asks for it: out of place, body and home comes a story (Choice.h, Goods.h, Devise.h), and out of the story the year in which
// towns have kilns and the year in which engines drive them. No year is given.
//
//   later::Tale t; t.who=...; t.at=...; t.home=...; t.frame=...;      // the numbers of a planet and of a body
//   later::tell(t,seed);                                              // seconds
//   const double y=later::when(t,3,false);                            // the first kilns; when(t,18,true): engines; 1e9: never
//   const auto s=later::amid(later::site(later::folk(t,y),habit),seed);
#include "Later.h"
#include "Phenomena.h"
#include <memory>

namespace aiverse::genesis::later {
struct Tale {
    Who who; cells::Site at; choice::Home home; goods::Frame frame; double kg=66, light=1, band=30, wingM=0, flyMps=0; bool fire=false; std::uint64_t luck=7;      // band: heads that keep together, one for a mind; luck: of what they are to each other (hollows::lives)
    choice::Story story; std::unique_ptr<goods::Years> years; devise::Life life; double until=12000; bool ripe=true; std::vector<double> bred;      // until: the last year that was thought through; ripe: engines came, else nothing more is learnt by then; bred: every fifty years from -9900 on, how long they have known without a break that like begets like, Living 3, and chosen with aim what to plant again; seed kept without a thought is not counted
};
inline double lamps(const Tale& t) { return devise::numbers(t.life.at(t.until),t.years->at(t.until),t.frame).lumenW; }
/// Nobody is held to the calendar of the Earth: who is few on a poor, cold or heavy world comes to engines ten or twenty thousand years later. The whole of it is told, but tools are thought
/// through only up to the year that is asked for: when one does the work of eighteen, or, if that never comes, when nothing more is learnt.
// GIVEN(later-span): seventy thousand years at most.
inline void lives(Tale& t) { t.story=choice::live(t.home,-10000,60030); }
inline void works(Tale& t, std::uint64_t seed) { t.years=std::make_unique<goods::Years>(t.home,t.story,seed); }
inline void tools(Tale& t) {
    double engines=1e9, done=-10000; { const auto& all=t.story.years; for (const auto& y:all) { if (engines>1e8 && y.hand>=18) engines=y.year; for (std::size_t i=0;i<y.skill.size();++i) if (y.skill[i]<all.back().skill[i]-.1) done=std::max(done,y.year); } }
    t.ripe=engines<1e8; t.until=std::min(60000.,(t.ripe ? engines : done)+400); t.life=devise::unfold(*t.years,t.frame,-10000,t.until+25); if (t.ripe && lamps(t)<14) { t.until=std::min(60000.,engines+3000); t.life=devise::unfold(*t.years,t.frame,-10000,t.until+25); }
    t.bred.clear(); for (double y=-9900;y<t.until+50;y+=50) t.bred.push_back(means::of(t.home,t.story,t.at.body,y).hands.living>=3 ? (t.bred.empty() ? 0 : t.bred.back()+50) : 0); }
/// All three, a second or two each: how they lived, what their wares cost, what tools they had.
inline void tell(Tale& t, std::uint64_t seed) { lives(t); works(t,seed); tools(t); }
inline Folk folk(const Tale& t, double year) {
    Folk f; f.who=t.who; f.place=t.at.place; f.kg=t.kg; f.walkMps=std::max(.2,t.at.body.walkMps); f.watts=t.at.body.watts; f.light=t.light; f.wingM=t.wingM; f.flyMps=t.flyMps; const auto then=t.years->at(year); const auto n=devise::numbers(t.life.at(year),then,t.frame); const auto m=means::of(t.home,t.story,t.at.body,year);
    { const auto l=hollows::lives(f.who,t.at,t.luck); f.shy=l.shy; f.kin=std::max(4.,3.*l.lodge); f.band=t.band; } f.indoor=m.time.indoor; f.loud=std::clamp((.06+.035*m.hands.heat)*(t.fire ? 1 : .6),0.,.6); f.smoky=t.fire ? .035*m.hands.heat/(.06+.035*m.hands.heat) : 0; { double beasts=0, food=0; for (const auto& c:t.story.choices) if (!c.learnt && c.year<=year && c.what.kind==choice::Kind::Food) { food+=c.more>0 ? c.more : c.what.most; if (c.what.form&fare::Beast) beasts+=c.more>0 ? c.more : c.what.most; } f.herd=food>0 ? beasts/food : 0; }      // loud: as in Dwell.h
 f.year=year; f.hand=m.time.hand; f.patience=m.time.patience; f.hotK=n.hotK; f.heatHoursMJ=n.hotK>0 ? n.heatHoursMJ : 0; f.sheetM=n.sheetM; f.liftHoursJ=n.liftHoursJ; f.liftM=n.liftM; f.ropePa=n.ropePa; f.lumenW=n.lumenW; f.rockEase=n.rock; f.living=m.hands.living; f.bred=t.bred[std::size_t(std::clamp(int((year+9900)/50),0,int(t.bred.size())-1))]; f.denseKm2=m.dense;
    for (int i=0;i<goods::kMakes;++i) f.hoursKg[std::size_t(i)]=then.stuff[std::size_t(i)].price*3000; return f; }
/// The first year in which one of them does the work of so many bare hands, and, if they have fire, has a kiln that melts glass. 1e9: never. Who never drives engines, without fire for one, but has
/// come as far as kilns would go, is asked in the year when they have learnt all they will.
// GIVEN(later-years): three hands' work for a town with kilns, eighteen for one with engines. The years themselves come out of the story.
inline double when(const Tale& t, double hands, bool engines) { double three=1e9; for (double y=-9900;y<t.until;y+=50) { const auto f=folk(t,y); if (f.hand>=3) three=std::min(three,y); if (f.hand<hands) continue; if (t.fire && f.sheetM<=0) continue; if (engines && f.lumenW<14 && t.fire) continue; return y; } return engines && three<1e8 ? t.until-25 : 1e9; }
} // namespace aiverse::genesis::later
