#pragma once
// The peoples of peoples_table.h through their own years: out of the numbers of planet and body comes a story (Choice.h, Goods.h, Devise.h), and out of the story the year in which towns have
// kilns and the year in which engines drive them. No year is given.
#include "../../src/Later.h"
#include "../../src/Phenomena.h"
#include "peoples_table.h"
#include <memory>

namespace peoples {
struct Story { shelter::Place place; shelter::Body body; choice::Home home; goods::Frame frame; choice::Story story; std::unique_ptr<goods::Years> years; devise::Life life; bool fire=false; double until=12000; bool ripe=true; };      // until: the last year that was thought through; ripe: engines came, else nothing more is learnt by then
inline double lamps(const Story& s) { return devise::numbers(s.life.at(s.until),s.years->at(s.until),s.frame).lumenW; }
inline std::unique_ptr<Story> story(const Row& r, std::uint64_t seed) {
    auto o=std::make_unique<Story>(); const auto m=made(r); o->place=m.site.place; o->body=m.site.body; o->fire=m.fire; nation::Ground g; g.gravityG=r.g; g.radius=6.371e6*std::sqrt(std::max(.2,r.g)); g.airPa=101325*r.atm; g.oxygenPermille=r.oxygen*1000; g.warmC=g.homeC=r.warmC; g.sea=r.sea; g.rainMm=r.rainMm>=0 ? r.rainMm : rains(r.sea,r.warmC); g.cloud=1-o->place.clear; g.flux=r.starK<3600 ? .8 : 1; g.trees=o->place.trees; g.grass=.7*std::min(1.,nation::Ground::spread(150,900,g.rainMm)/nation::Ground::spread(150,900,900)); g.bodyKg=r.kg; g.ember=m.fire; g.of();
    kindred::Traits t; t.present=true; t.gravity=r.g; t.warmC=r.warmC; t.heightM=r.heightM; t.massKg=r.kg; t.fire=m.fire; t.settled=true; t.band=int(r.band); t.walkMps=o->body.walkMps; t.loadKg=o->body.loadKg; t.foodKgDay=1.7*dmath::pow(r.kg/66,.75);
    auto& h=o->home; h.ground=nation::craftwork(g).ground; h.sun=starswarm::sunOf(r.starK,1,1); h.land=std::clamp(r.home==Home::Seabed ? r.sea : 1-r.sea,.05,1.); h.folk=choice::folkOf(t,g.rainMm); choice::ores(h,seed); h=phenomena::with(h,seed);
    auto& f=o->frame; f=goods::frameOf(t); f.wet=r.home==Home::Seabed; f.flies=r.gait==Gait::Wing || r.gait==Gait::Float; 
    // Nobody is held to the calendar of the Earth: who is few on a poor, cold or heavy world comes to engines ten or twenty thousand years later. The whole of it is told, but tools are thought
    // through only up to the year that is asked for: when one does the work of eighteen, or, if that never comes, when nothing more is learnt.
    // GIVEN(later-span): seventy thousand years at most.
    o->story=choice::live(h,-10000,60030); o->years=std::make_unique<goods::Years>(h,o->story,seed); double engines=1e9, done=-10000; { const auto& all=o->story.years; for (const auto& y:all) { if (engines>1e8 && y.hand>=18) engines=y.year; for (std::size_t i=0;i<y.skill.size();++i) if (y.skill[i]<all.back().skill[i]-.1) done=std::max(done,y.year); } }
    o->ripe=engines<1e8; o->until=std::min(60000.,(o->ripe ? engines : done)+400); o->life=devise::unfold(*o->years,f,-10000,o->until+25); if (o->ripe && lamps(*o)<14) { o->until=std::min(60000.,engines+3000); o->life=devise::unfold(*o->years,f,-10000,o->until+25); } return o; }
inline later::Folk folk(const Row& r, const Story& s, double year) {
    later::Folk f; f.who=who(r); f.place=s.place; f.kg=r.kg; f.walkMps=std::max(.2,s.body.walkMps); f.watts=s.body.watts; f.light=(r.starK<3600 ? .35 : r.starK<5000 ? .7 : 1)*(r.atm>10 ? .1 : 1); const auto n=devise::numbers(s.life.at(year),s.years->at(year),s.frame); const auto m=means::of(s.home,s.story,s.body,year); const auto then=s.years->at(year);
    { const auto l=hollows::lives(f.who,made(r).site,7); f.shy=l.shy; f.kin=std::max(4.,3.*l.lodge); f.band=r.band/std::max(1,r.minds); } f.year=year; f.hand=m.time.hand; f.patience=m.time.patience; f.hotK=n.hotK; f.heatHoursMJ=n.hotK>0 ? n.heatHoursMJ : 1e9; f.sheetM=n.sheetM; f.liftHoursJ=n.liftHoursJ; f.liftM=n.liftM; f.ropePa=n.ropePa; f.lumenW=n.lumenW; f.rockEase=n.rock; f.living=m.hands.living; f.denseKm2=m.dense; for (int i=0;i<goods::kMakes;++i) f.hoursKg[std::size_t(i)]=then.stuff[std::size_t(i)].price*3000;
    if (f.hotK<=0) f.heatHoursMJ=0; if (r.gait==Gait::Wing) { const double wing=1.9*std::pow(r.kg/12,.36)*std::sqrt(1.); f.wingM=wing; f.flyMps=std::sqrt(2*r.kg*9.81*r.g/(1.22*r.atm*wing*wing*.35)); } else if (r.gait==Gait::Float) { f.wingM=r.wideM; f.flyMps=3; } else if (r.home==Home::Seabed) { f.wingM=r.wideM; f.flyMps=1.6; } return f; }
/// The first year in which one of them does the work of so many bare hands, and, if they have fire, has a kiln that melts glass. 1e9: never. Who never drives engines, without fire for one, but has
/// come as far as kilns would go, is asked in the year when they have learnt all they will.
// GIVEN(later-years): three hands' work for a town with kilns, eighteen for one with engines. The years themselves come out of the story.
inline double when(const Row& r, const Story& s, double hands, bool engines) { double three=1e9; for (double y=-9900;y<s.until;y+=50) { const auto f=folk(r,s,y); if (f.hand>=3) three=std::min(three,y); if (f.hand<hands) continue; if (s.fire && f.sheetM<=0) continue; if (engines && f.lumenW<14 && s.fire) continue; return y; } return engines && three<1e8 ? s.until-25 : 1e9; }
} // namespace peoples
