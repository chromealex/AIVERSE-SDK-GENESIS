#pragma once
// GENESIS, how a field is laid out: strewn, in rows or in beds, how far apart, heaped up against the wet or dug down against the drought (docs/tillage.md). What is laid out follows from who works there, with how much help, and from the water of the place.
//
//   const auto k=tillage::seek(tillage::sower(tale,year));      // k.w: the field, k.w.how None: nobody sows
//   const auto all=tillage::years(tale);                         // from which year on it lies how (TillageWays.h)
//   tillage::told(k,ru);
//
//   water      what falls in the time of growth against what leaves drink under this light: where it is too little, plants stand farther apart, where too much, their roots drown
//   to weed    every weed is pulled or cut; between rows a tool does it, drawn by whatever works for them; a bed is weeded from its path, as far as an arm reaches
//   to tread   whoever steps into what is strewn treads it down, the more the heavier
//   to dig     a heaped bed keeps roots out of the water, a sunk one keeps the rain; both cost hours
// What they sow is not known yet: a plant half as tall as who reaps it. What is guessed is marked GIVEN and stands in docs/given.md.
#include "Rampart.h"
#include "TillageWays.h"

namespace aiverse::genesis::tillage {
using hollows::Moves;
struct Sower { Moves moves=Moves::Walks; double kg=65, highM=1.7, wideM=.45, g=9.81, hand=1, digHours=2.2, rainMm=900, warmC=15, seasonC=9, clear=.5, light=1, year=0; bool sows=true; };      // hand: against bare hands, with all that works for them; light: of the star, against the Earth's
struct Kept { Till w; double hours=0, yields=0, drinksMm=0, wetMm=0; const char* why=""; };      // hours: a year for a square metre; yields: against ground where every leaf stands in the light and none is trodden on; drinks: of a full stand in its time; wet: what falls beyond that

// GIVEN(till-high): what is sown stands half as tall as who reaps it: nobody stoops or stretches; heavy pull keeps it lower. By the food plants of the planet.
// GIVEN(till-leaf): the leaves of one plant shade a tenth of the square of its height; six tenths of the year's rain fall while it grows, a fifth of that runs off. By its leaves and by the year of the place.
// GIVEN(till-weed): bare hands weed a square metre in a tenth of an hour a year, dig it in fifteen hundredths; bent over what is strewn it takes half as long again. A square metre of full harvest is worth one hour of bare hands.
inline Kept seek(const Sower& p) {
    Kept best; if (!p.sows) { best.why="gathers"; return best; } if (p.moves==Moves::Swims || p.moves==Moves::Floats) { best.why="nets"; return best; } if (p.moves==Moves::Stays) { best.why="rooted"; return best; } best.why="barren";
    const double g=p.g/9.81, high=std::clamp(.5*p.highM*std::cbrt(1/std::max(g,.05)),.05,2.5*p.highM), leaf=.1*high*high, hand=std::max(1.,p.hand), body=p.kg/65;
    const double drinks=.6*1300*p.light*(.4+.6*p.clear)*std::clamp((p.warmC+.4*p.seasonC+17.8)/45,.05,2.), falls=.6*p.rainMm; best.drinksMm=drinks; if (falls<30 || p.warmC+p.seasonC<2) return best;
    const double foot=.12*std::cbrt(body), pull=foot*1.25*std::cbrt(hand), arm=.42*p.highM, side=std::max(.6*p.wideM,foot*1.2), tread=std::min(.3,3*2*.02*std::pow(body,2./3)/(arm*.45*p.highM)*2);      // pull: how wide what goes between rows is: as wide as what does the work of so many
    for (const How how:{How::Scatter,How::Rows,How::Beds}) for (const double ridge:{-.3,-.2,-.1,0.,.1,.2,.3,.45,.6}) { if (how==How::Scatter && ridge!=0) continue;      // nobody heaps up what has no paths
        const double kept=falls*(1-.2*(ridge<0 ? dmath::exp(ridge/.1) : 1+.5*std::min(ridge/.3,1.))), cover=std::clamp(kept/drinks,.02,1.), wet=std::max(0.,kept-drinks*1.25), drowned=.5*std::min(1.,wet/900)*dmath::exp(-std::max(ridge,0.)/.15), area=leaf/cover;
        double row=std::sqrt(area), apart=row, bed=0, path=0, open=1, trod=0, weeds=.1, strewn=1; if (how==How::Scatter) { trod=tread; weeds=.15; strewn=.88; } else if (how==How::Rows) { row=std::max({std::sqrt(area),pull,.02}); apart=std::max(area/row,.08*high); weeds=.1/hand+.015; const double reach=.75*high; open=std::min(1.,.35+.65*reach/std::max(row*cover,1e-6)); } else { bed=2*.85*arm; path=side; open=(bed+std::min(path,.3*high))/(bed+path); weeds=.075; }
        const double heaped=std::fabs(ridge)*.5*p.digHours/hand/(how==How::Rows ? 1 : 4), dig=.15/hand, yields=cover*open*strewn*(1-trod)*(1-drowned), hours=weeds+dig+heaped, net=yields-hours; if (net>best.yields-best.hours || !best.w.how) { best.why=""; best.yields=yields; best.hours=hours; best.wetMm=wet; best.w={float(p.year),float(high),float(apart),float(row),float(bed),float(path),float(ridge),float(cover),std::uint8_t(how),{}}; } }
    if (best.yields<best.hours) { best.w={}; best.why="barren"; } return best; }

inline Sower sower(const later::Tale& t, double year) { const auto r=rampart::besieged(t,year); const auto f=later::folk(t,year); Sower p; p.moves=r.moves; p.kg=r.kg; p.highM=r.highM; p.wideM=r.wideM; p.g=r.g; p.hand=r.hand; p.digHours=r.digHours; p.rainMm=f.place.rainMm; p.warmC=f.place.warmC; p.seasonC=f.place.seasonC; p.clear=f.place.clear; p.light=f.light; p.year=year; p.sows=f.living>=1 && f.place.grow>.02; return p; }
inline bool same(const Till& a, const Till& b) { return a.how==b.how && (!a.how || (a.ridge==b.ridge && std::fabs(a.row/b.row-1)<.25f && std::fabs(a.apart/b.apart-1)<.35f)); }
/// A new entry where anything one can see has changed and stays so for another century. One entry with nothing sown says: it was reckoned, and there are no fields.
inline std::vector<Till> years(const later::Tale& t, double step=100) {
    std::vector<Till> all, o; for (double y=-9900;y<=t.until;y+=step) { auto k=seek(sower(t,y)); k.w.year=float(y); all.push_back(k.w); }
    const Till* was=nullptr; for (std::size_t i=0;i<all.size();++i) { const auto& a=all[i]; if (was ? same(*was,a) : !a.how) continue; if (i+1<all.size() && !same(a,all[i+1])) continue; o.push_back(a); was=&a; } if (o.empty() && !all.empty()) o.push_back(all.front()); return o; }

inline std::string told(const Kept& k, bool ru=false) {
    char o[400]; const auto& w=k.w; if (!w.how) { const std::string y=k.why; return ru ? y=="gathers" ? "полей нет: ещё собирают дикое" : y=="nets" ? "полей на земле нет: они плавают или летают без ног" : y=="rooted" ? "полей нет: никто не ходит" : "полей нет: земля не вернёт труда" : y=="gathers" ? "no fields: they gather what grows wild" : y=="nets" ? "no fields on the ground: they swim or float" : y=="rooted" ? "no fields: nobody walks" : "no fields: the ground would not pay for the work"; }
    static constexpr const char* R[]{"","посеяно вразброс","ряды","грядки"}; static constexpr const char* E[]{"","strewn","rows","beds"}; char b[120]="", r[90]=""; if (w.bed>0) std::snprintf(b,sizeof b,ru ? ", грядка %.2f м, тропа %.2f м" : ", a bed %.2f m, a path %.2f m",double(w.bed),double(w.path)); if (w.ridge!=0) std::snprintf(r,sizeof r,w.ridge>0 ? ru ? ", насыпано на %.2f м" : ", heaped up %.2f m" : ru ? ", выкопано на %.2f м" : ", dug down %.2f m",std::fabs(double(w.ridge)));
    std::snprintf(o,sizeof o,ru ? "%s: растения %.2f м высотой, %.2f м друг от друга, между рядами %.2f м%s%s; под листом %.0f%% земли, %.2f ч на метр в год" : "%s: plants %.2f m tall, %.2f m apart, rows %.2f m%s%s; leaves over %.0f%% of the ground, %.2f hours a metre and year",(ru ? R : E)[w.how],double(w.high),double(w.apart),double(w.row),b,r,100.*double(w.cover),k.hours); return o; }
} // namespace aiverse::genesis::tillage
