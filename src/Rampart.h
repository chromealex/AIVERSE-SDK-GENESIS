#pragma once
// GENESIS, the wall round a town: whether one pays, of what, how high, how thick, and whether somebody stands on it. Where it runs is Lay.h's matter; here is what one metre of it is.
// Nobody says palisade or curtain wall: there are those who come to rob, as tall, as heavy and as handy as those who live there, and stuffs that cost hours (docs/rampart.md).
//
//   const auto k=rampart::seek(rampart::besieged(tale,year));      // k.w: the wall, k.w.how None: none pays; k.holds: share of the raids it turns away
//   const auto all=rampart::years(tale);                        // from which year on which wall (RampartWays.h)
//   rampart::told(k,ru);
//
//   over it     two of them on each other's shoulders, and a leap in this gravity; a face that leans is climbed more easily
//   through it  a hole as large as one of them, cut by hands as good as those that built it, before the neighbours have come
//   down        it bears those who push at its top; trunks bend and are held by the ground, a heap stands by its weight
//   upon it     who stands so high that he sees over the edge and is covered up to the breast turns away more than a bare wall does
// Rough: one size of town, no moat (the ground of the scene cannot be dug along a line yet), no towers. What is guessed is marked GIVEN and stands in docs/given.md.
#include "City.h"
#include "LaterTale.h"
#include "Rooms.h"
#include "RampartWays.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace aiverse::genesis::rampart {
using fabric::Kind; using hollows::Moves;
/// Those who live there, and just such others who come to rob.
struct Folk {
    Moves moves=Moves::Walks; bool climbs=false; double kg=65, highM=1.7, wideM=.45, longM=.3, g=9.81, hand=1, patience=20, people=1000, stormPa=600, digHours=2.2, year=0;      // hand: against bare hands; digHours: for a cubic metre of soil
    std::array<double,std::size_t(Kind::count)> hours{}, lasts{};      // hours: for a kilogram brought and put, 0: they have none; lasts: years
    lithos::Walls walls{};
};
struct Kept { Rampart w; double needM=0, holds=0, breach=0, hours=0, net=0, loss=0; const char* why=""; };      // needM: how high they come; breach: hours till they are through; hours: work for a metre; loss: hours a year that raids cost for a metre of it

/// The best metre of wall, or none.
// GIVEN(rampart-raids): as City.h (kGuess.raid, kGuess.loss) has it: .012 raids a year and head, 3400 hours lost by each; a town of a thousand on eighty square metres a head of our weight. By what neighbours of the planet have and lack.
// GIVEN(rampart-breach): bare hands with a stone cut a cubic metre of wood in four hours, pull as much dry stone apart in two and a half and dig as much earth in two; bricks in mortar take six, cut stone eight, what is poured twenty; two work at one hole; neighbours are there in a third of an hour. By hardness, as Tooling.h has it.
// GIVEN(rampart-hold): a wall nobody stands on turns away six tenths of those it would stop, with somebody up there nine and a half. One whose hands do the work of eighteen has what breaks any wall from afar, and walls end.
inline Kept seek(const Folk& p) {
    Kept best; const double H0=p.highM; if (p.moves==Moves::Flies || p.moves==Moves::Floats || p.moves==Moves::Swims) { best.why="over"; return best; } if (p.moves==Moves::Stays) { best.why="rooted"; return best; } if (p.hand>=18) { best.why="afar"; return best; }
    const double body=p.kg/65, leap=.45*std::min(5.,9.81/p.g)*(p.moves==Moves::Crawls ? .2 : p.kg>250 ? .4 : 1), need=1.9*H0*(p.climbs ? 1.5 : 1)+leap, land=80*std::sqrt(body), R=std::sqrt(p.people*land/shelter::kPi), loss=p.people/(2*shelter::kPi*R*1.12)*city::kGuess.raid*city::kGuess.loss; best.needM=need; best.loss=loss;
    const auto has=[&](Kind k) { return p.hours[std::size_t(k)]>0; }; const auto price=[&](Kind k) { return p.hours[std::size_t(k)]; }; const auto of=[&](Kind k) { return lithos::of(p.walls,k); };
    const double push=600*p.g/9.81*body, stand=1.4*std::max(p.wideM,p.longM), hole=.8*H0*std::min(p.wideM,H0)*1.2, up=p.g/(75*dmath::pow(body,.75)*.25*3600)/std::max(1.,p.hand), eye=.55*H0;      // up: hours to lift a kilogram by a metre
    const auto weigh=[&](How how, Kind k, double H, double lean, double base, double top, double buried, double kg, double cuts, double hours, bool walk) {
        const double wide=walk ? how==How::Heap ? std::max(0.,stand-(top-.25*H0)) : stand : 0, at=H-eye; if (walk && at<.4*H0) return; double shelf=0; if (walk && wide>0) { if (how==How::Heap) shelf=wide*at*of(k).dense*(price(k)+at*.5*up); else { if (!has(Kind::Timber)) return; shelf=(wide*.05*H0/1.7+at*.02)*of(Kind::Timber).dense*price(Kind::Timber)*1.5; } }
        const double over=cells::ramp(.45,1.02,H*(1-lean)/need), breach=hole*(base+top)*.5*cuts/2/std::max(1.,p.hand), through=breach/(breach+.33), holds=over*through*(walk ? .95 : .6), build=hours+shelf+kg*H*.5*up, net=loss*holds-build*(1/std::max(5.,p.patience)+1/std::clamp(p.lasts[std::size_t(k)],5.,200.)); if (net<=best.net) return;
        best.net=net; best.holds=holds; best.breach=breach; best.hours=build; best.w={float(p.year),float(H),float(base),float(top),float(buried),float(walk ? at : 0),float(walk ? stand : 0),0,0,0,0,0,std::uint8_t(how),std::uint8_t(k),0,0}; };
    for (double H=.4*need;H<=1.3*need;H+=.06*need) for (bool walk:{false,true}) {
        // Trunks side by side: a metre of them is as strong as their breadth allows, and the ground holds them as deep as it must.
        if (has(Kind::Timber)) { const auto s=of(Kind::Timber); const double M=push*H+p.stormPa*H*H*.5, thin=std::sqrt(32*M*3/(shelter::kPi*std::max(s.pull*1e6,1e6))), in=.15*H+std::sqrt(6*M/1.5e5); for (double d:{.06,.09,.13,.18,.24,.32,.42}) { const double D=d*std::cbrt(body); if (D<thin) continue; const double kg=shelter::kPi/4*D*(H+in)*s.dense; weigh(How::Posts,Kind::Timber,H,0,D,D,in,kg,4,kg*price(Kind::Timber)+in*(D+.4)*p.digHours,walk); } }
        // Laid up: dry stones slide without a lean, earth is washed by the rain, what is bound stands upright.
        struct Laid { Kind kind; double lean, cuts, in; }; for (const Laid& l:{Laid{Kind::Rubble,.08,2.5,.3},{Kind::Turf,.15,2,.1},{Kind::Cob,.05,2,.15},{Kind::Adobe,.05,2.5,.15},{Kind::Rammed,.03,3,.15},{Kind::Fired,0,6,.4},{Kind::Ashlar,0,8,.4},{Kind::Concrete,0,20,.4}}) if (has(l.kind)) { const auto s=of(l.kind); for (double lean:{0.,.03,.05,.08,.15,.25}) { if (lean<l.lean) continue; for (double top:{.25,.4,.6,.9,1.4,2.}) { const double T=top*std::cbrt(body), base=T+2*lean*H, kg=(T+base)*.5*H*s.dense, M=push*H+p.stormPa*H*H*.5; if (kg*p.g*base*.5<2*M || H*s.dense*p.g>s.press*1e6/3) continue; weigh(How::Heap,l.kind,H,lean,base,T,l.in,kg,l.cuts,(kg+l.in*base*s.dense)*price(l.kind)+l.in*base*p.digHours,walk); } } } }
    if (best.w.how==std::uint8_t(How::None)) { best.why="dear"; return best; }
    // Two who carry something pass each other in the gate; what shuts it holds as long as the wall if it can be moved at all.
    // GIVEN(rampart-gate): from two hands' work on they have carts a metre and a half wide for our weight; nobody swings a leaf thicker than a seventh of a metre.
    auto& w=best.w; w.gate=float(std::max(3.2*p.wideM,p.hand>=2 ? 2*std::cbrt(body) : 0.)); w.gateHigh=float(std::min(.85*w.high,1.35*H0)); double cheap=1e300; for (Kind k:{Kind::Timber,Kind::Woven,Kind::Hide}) if (has(k) && price(k)*of(k).dense<cheap) { cheap=price(k)*of(k).dense; w.leafOf=std::uint8_t(k); } w.leaf=float(cheap<1e299 ? std::clamp(best.breach*2*std::max(1.,p.hand)/4/hole,.03,.14*std::cbrt(body)) : 0);
    if (w.walk>0 && w.how==std::uint8_t(How::Heap)) { w.tooth=float(.42*H0); w.gap=float(1.1*p.wideM); } return best; }

inline Folk besieged(const later::Tale& t, double year) {
    Folk p; const auto f=later::folk(t,year); const auto m=means::of(t.home,t.story,t.at.body,year); auto s=t.at; s.time=m.time; s.have=cells::stuffs(m.hands,s.body.heightM/4.5,.1,s.soil,s.place.rainMm); p.moves=f.who.moves; p.climbs=f.who.climbs; p.kg=std::max(1.,f.kg/std::max(1,f.who.minds)); p.highM=f.who.highM; p.wideM=f.who.wideM; p.longM=f.who.longM; p.g=f.place.gravity; p.walls=f.place.walls; p.stormPa=.5*f.place.airDense*f.place.stormMps*f.place.stormMps; p.hand=f.hand; p.patience=f.patience; p.year=year; p.digHours=m.time.digSoil*m.time.byHand(.8)/std::max(1.,m.time.digs);
    for (std::size_t i=0;i<std::size_t(cells::plain(s.have));++i) { const auto& q=s.have[i]; const auto k=std::size_t(q.kind); const double h=std::max(rooms::detail::laid(s,q),1e-5); if (p.hours[k]<=0 || h<p.hours[k]) { p.hours[k]=h; p.lasts[k]=q.lasts; } } return p; }

inline bool same(const Rampart& a, const Rampart& b) { return a.how==b.how && (!a.how || (a.of==b.of && (a.walk>0)==(b.walk>0) && std::fabs(a.high/b.high-1)<.13f && std::fabs(a.base/b.base-1)<.3f && std::fabs(a.top/b.top-1)<.3f)); }
/// A new entry where anything one can see has changed and stays so for another century.
inline std::vector<Rampart> years(const later::Tale& t, double step=100) {
    std::vector<Rampart> all, o; for (double y=-9900;y<=t.until;y+=step) { auto k=seek(besieged(t,y)); k.w.year=float(y); all.push_back(k.w); }
    const Rampart* was=nullptr; for (std::size_t i=0;i<all.size();++i) { const auto& a=all[i]; if (was ? same(*was,a) : !a.how) continue; if (i+1<all.size() && !same(a,all[i+1])) continue; o.push_back(a); was=&a; } if (o.empty() && !all.empty()) o.push_back(all.front()); return o; }      // one entry without a wall says: it was reckoned, and there is none

inline std::string told(const Kept& k, bool ru=false) {
    char o[400]; const auto& w=k.w; if (!w.how) { const std::string y=k.why; return ru ? y=="over" ? "стены нет: через неё перелетают или переплывают" : y=="rooted" ? "стены нет: грабить никто не ходит" : y=="afar" ? "стены нет: её ломают издалека" : "стены нет: она дороже набегов" : y=="over" ? "no wall: they come over it" : y=="rooted" ? "no wall: nobody comes to rob" : y=="afar" ? "no wall: it is broken from afar" : "no wall: raids are cheaper"; }
    std::snprintf(o,sizeof o,ru ? "%s, вещество: %s, %.1f м высотой, внизу %.2f м, наверху %.2f м%s; достают до %.1f м, пробьют за %.1f ч, держит %.0f%% набегов, %.0f ч на метр" : "%s of %s, %.1f m high, %.2f m thick below, %.2f above%s; they reach %.1f m, are through in %.1f hours, it turns away %.0f%%, %.0f hours a metre",w.how==1 ? ru ? "стволы вплотную" : "trunks side by side" : ru ? "кладка" : "laid up",fabric::kNames[w.of],double(w.high),double(w.base),double(w.top),w.walk>0 ? ru ? ", наверху стоят" : ", somebody stands on it" : "",k.needM,k.breach,100*k.holds,k.hours); return o; }
} // namespace aiverse::genesis::rampart
