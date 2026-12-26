#pragma once
// GENESIS, what a building is for: nobody names a workshop, a granary or a hall. What a people has to do and to keep is told in numbers, each of them is reckoned at home, in a building of its own,
// together with any of the others, and under the open sky, and what costs least of all is what they have. A building is the set of things that ended up under one roof.
//
//   const auto needs=purpose::needs(town);                                    // what has to be done and kept, by the season, the food, the fire, the machines (Devise.h) and the number of those who share
//   const auto p=purpose::part(town,needs);                                    // p.home: what stays in the house; p.all: what does not, with whom, how many share it, under a roof or not
//   commons::live(site,purpose::ask(town,needs,p.all[i],site),seed)            // the form of it, by Commons.h
//
//   floor        a square metre costs what it costs them in a house, and the skin round it: the larger the less of it falls to each; what is not done at the same hours can use the same floor
//   way          whoever has it not at home goes there, once for all he does there
//   whole things a machine, a fire and a keeper cannot be halved
//   what quarrels fire with whatever burns, beasts with food, an engine with sleep
// Every way of putting the needs together is reckoned, not a part of them: with twelve needs half a million. The same numbers give the same thing.
#include "Workplace.h"
#include <string>

namespace aiverse::genesis::purpose {
using shelter::kHours; using shelter::kYear;
/// All that is not counted here.
// GIVEN(keeps-well): a household's heap of a cubic metre loses six hundredths in a year to what eats it and to rot, from the outside inwards, so one eight times as large loses half of that (what the small farms of Africa lose in store, APHLIS). To be replaced by the vermin and the damp of Commons.h.
// GIVEN(blaze): in one year of three hundred a fire gets out and takes the building and what is in it.
// GIVEN(asks): whatever is shared asks for a word of everybody four times a year; to tell one other takes a quarter of an hour, to sit together an hour.
// GIVEN(robbed): who is robbed loses half of what lies there, behind walls that stand a quarter; such walls are half as much work again. How often, by City.h.
// GIVEN(foul): beasts under one roof with food or beds cost a head as many hours in sickness as Dwell.h says neighbours do; an engine of a kilowatt and more beside a bed costs what noise costs there.
// GIVEN(herds): those who plant keep a fifth of their own weight in beasts, as in Commons.h; to see to them takes half an hour a day and an hour more for every ton; fourteen square metres to the ton.
struct Guess { double eaten=.06, blaze=1/300., asks=4, tell=.25, sit=1, robbed=.5, stout=.5, foul=40, loud=26, herd=.2; };
/// Those who live in one place. household: who live together; homeM2: floor of their house; floorHours: hours a year that a square metre of it costs; landM2: ground for a head; gathered: share of their food that nobody planted; rival: 0..1, as in City.h; lost: share of a year's work that the weather spoils in the open.
struct Town { double people=100, household=3, homeM2=20, floorHours=5, landM2=80, gathered=0, rival=.35, lost=.3; shelter::Place place; shelter::Body body; shelter::Time time; devise::Can can; goods::Then then; Guess guess; };
/// One thing that has to be done or kept, for g who share it. Hours are those of bare hands, a year.
struct Duty {
    std::string ru, en; bool need=true;           // need: life does not go on without it; otherwise it may be left undone, which costs `worth` a head
    double machineHours=0, crew=1, busy=0;        // machineHours: a year for one machine; busy: hours a head a year at it, of their own; one machine more for every crew that has no time left
    double machineM2=0;                           // floor for one with its crew
    double keepM3=0, goods=0;                     // a head: room, and what is kept there is worth
    double beastKg=0;                             // a head
    double sitsM2=0, sits=0, during=0;            // floor for one who comes, share of all that are there at once, hours a year it goes on: then the floor is free for other things
    double heatMJ=0, potM3=0;                     // a head: heat that has to get into the food a year; room of what is heated at once
    double talks=0;                               // times a year that everybody has to come to one mind
    double watts=0, firedW=0;                     // what drives it; fire of the work
    double trips=0;                               // a head a year, if it is not at home
    double worth=0, spoils=0;                     // spoils: hours a head a year that are lost in the open
    bool stout=false;                             // the walls have to stand against those who want to get in
};
struct Building { std::uint32_t what=0; double share=0; int count=0; bool roof=true; double floorM2=0, fireW=0, each=0, saves=0; };      // what: bit by bit, numbers of the needs; share: how many share one; each: hours a head a year, all told; saves: hours a year for everybody against having all of this at home, or undone where that cannot be
struct Parted { std::uint32_t home=0, undone=0; std::vector<Building> all; double each=0, atHome=0; };      // atHome: the hours a head if everything stayed in the house and what cannot be done there were left undone

/// The share of a year in which nothing grows: the year swings round its mean, and what grows stops within five degrees of frost.
inline double lean(const shelter::Place& p) { if (p.seasonC<=0) return p.warmC<5 ? 1 : 0; const double c=std::clamp((p.warmC-5)/p.seasonC,-1.,1.); return dmath::atan2(std::sqrt(1-c*c),c)/shelter::kPi; }

/// What has to be done and kept. shared: how many things they share already, for each of them has to be agreed on.
inline std::vector<Duty> needs(const Town& t, int shared=1) {
    std::vector<Duty> o; const auto& b=t.body; const auto& p=t.place; const double hand=t.time.hand, foodMJ=b.watts*kYear/1e6, foodKg=foodMJ/14.5, load=std::max(b.loadKg,1e-6), stand=1.5*.35*b.heightM*b.wideM+.3*b.wideM*b.wideM;
    // To keep: what is sown comes in once a year, what grows wild fails while nothing grows.
    { const double part=(1-t.gathered)+t.gathered*lean(p); if (part>.02) { Duty d; d.ru="хранить еду"; d.en="to keep food"; d.keepM3=part*foodKg/600*1.35; d.goods=part*foodMJ*std::min(t.time.foodHours,.9); d.trips=part*foodKg/load; d.spoils=.8*d.goods; o.push_back(d); } }
    // To warm: food takes up water, two and a half times its weight, and has to come to the boil once a day.
    if (b.fire && t.time.fuelHours<shelter::kNone*.5) { Duty d; d.ru="греть еду"; d.en="to heat food"; d.potM3=foodKg/365*3.5/1000; d.heatMJ=foodKg*3.5*4186*80/1e6; d.trips=365/std::max(1.,t.household); d.spoils=t.lost*.3*d.heatMJ*t.time.fuelHours+t.lost*20*hand; o.push_back(d); }
    // To work: the machines that Devise.h finds for this people, one by one.
    for (int n=0;n<devise::kNeeds;++n) { const auto N=std::size_t(n); const auto& d0=t.can.by[N]; if (!workplace::kComes[N] || d0.row[0]<0 || d0.kg<=0) continue; const auto& w=devise::kWant[N]; Duty d; d.ru=w.name.ru; d.en=w.name.en; const double units=w.want*dmath::pow(hand,.6); d.crew=std::max(1.,d0.crew); d.busy=units*d0.hours; d.machineM2=workplace::floorOf(d0,b); d.machineHours=d0.cost*(1/std::clamp(t.then.of(d0.frame).lasts,2.,20.)+1/std::max(t.time.patience,1.)); d.watts=d0.watts; d.trips=std::clamp(units/load,1.,365.); d.spoils=t.lost*(d.busy*hand+.1*d.machineHours); if (devise::Need(n)==devise::Need::Shape && t.can.hotK>1300) d.firedW=15000; o.push_back(d); }
    // Beasts. What is kept out of doors in the cold and among those who hunt is lost.
    if (t.gathered<.7) { Duty d; d.ru="держать скот"; d.en="to keep beasts"; d.beastKg=t.guess.herd*b.kg; d.goods=d.beastKg*1.1*hand; d.trips=0; const double cold=.3*cells::ramp(6,-24,p.warmC-.7*p.seasonC); d.spoils=d.goods*std::min(.8,.35*p.beasts+cold); o.push_back(d); }
    // To hide: from others and from their raids; all at once, a few hours a year. By what City.h says a raid costs.
    { Duty d; d.need=false; d.ru="укрыться от набега"; d.en="to hide from a raid"; d.sitsM2=stand; d.sits=1; d.during=10; d.worth=.5*city::kGuess.raid*t.rival*city::kGuess.loss*hand; d.spoils=d.worth; d.stout=true; o.push_back(d); }
    // To agree: one from every house. Whoever has no place for it goes from door to door.
    if (t.people>t.household*1.5 && shared>0) { Duty d; d.need=false; d.ru="сойтись и решить"; d.en="to meet and agree"; d.talks=t.guess.asks*shared; d.sitsM2=1.6*stand; d.sits=1/std::max(1.,t.household); d.during=d.talks*t.guess.sit; d.trips=d.talks/std::max(1.,t.household); d.worth=d.talks*t.guess.tell*hand*(t.people/t.household-1)/std::max(1.,t.household); d.spoils=t.lost*d.talks*t.guess.sit*hand/std::max(1.,t.household); o.push_back(d); }
    return o;
}

namespace detail {
/// Skin of a building for each square metre of its floor: the roof and the wall round it.
inline double skin(double m2, double high) { return 1+4*high/std::sqrt(std::max(m2,.5)); }
struct Cost { double each=1e300, floorM2=0, fireW=0; };
/// Hours a head a year if g share one place for all of `what`.
inline Cost cost(const Town& t, const std::vector<Duty>& n, std::uint32_t what, double g, bool home, bool roof) {
    const auto& b=t.body; const double hand=t.time.hand, high=1.35*b.heightM, own=kHours; Cost o; double fixed=0, freely=0, during=0, hours=0, stock=0, m3=0, trips=0, fires=0, beasts=0, loud=0, food=0, open=0; bool stout=false;
    for (std::size_t i=0;i<n.size();++i) if (what>>i&1) { const auto& d=n[i]; if ((d.stout && !roof) || (d.talks>0 && g<t.people*.99)) return o;       // nobody hides under the sky, and who is not there has not agreed
        if (d.machineM2>0) { const double many=std::max(1.,std::ceil(g*d.busy/(own*d.crew)-1e-9)); fixed+=many*std::max(0.,d.machineM2-(home ? d.crew*b.lie() : 0.)); hours+=many*d.machineHours; loud=std::max(loud,d.watts); if (d.firedW>0) fires+=d.firedW*std::max(1.,std::ceil(g*d.busy/own-1e-9)); }
        if (d.keepM3>0) { const double V=d.keepM3*g; fixed+=V/high; m3+=V; stock+=d.goods*g; hours+=d.goods*g*t.guess.eaten*std::min(1.,std::cbrt(4*d.keepM3/std::max(V,1e-9))); food=1; }
        if (d.beastKg>0) { const double kg=d.beastKg*g; fixed+=kg*.014; hours+=(.5+kg/1000)*365*hand; beasts=1; stock+=d.goods*g; }
        // A fire: what the pot and the oven about it lose while it boils for an hour, six hundred watts to the square metre for every thirty degrees; and somebody sits by it, with half a mind for other work.
        if (d.heatMJ>0) { const double pot=d.potM3*g, m2=6*dmath::pow(pot,2./3)*2; const double loses=365*m2*6000*3600/1e6, warms=home ? lean(t.place) : 0; const double pots=std::max(1.,std::ceil(pot/.5-1e-9)); hours+=(d.heatMJ*g+loses*(1-warms))*t.time.fuelHours+pots*.5*365*hand; fixed+=(home ? 0 : pots*b.lie())+m2; fires+=(d.heatMJ*g+loses)*1e6/(365*3600.); food=1; }
        if (d.sitsM2>0) { const double m2=d.sitsM2*std::max(1.,d.sits*g); freely=std::max(freely,m2); during+=d.during; hours+=d.talks*t.guess.sit*hand*std::max(1.,d.sits*g)*(d.talks>0); }
        trips=std::max(trips,d.trips); stout|=d.stout; open+=d.spoils*g; }
    if (during>own*.5) freely*=during/(own*.5);
    // In the house some of the floor is there already: those who live in it sit and work on it by day.
    const double was=home ? t.homeM2 : 0; if (home) freely=std::max(0.,freely-.5*was); const double F=std::max(fixed+freely,home ? 0. : roof ? .7*b.lie() : 0.), unit=t.floorHours/skin(t.homeM2,high), all=was+F; double built=roof ? unit*(all*skin(all,high)-(was>0 ? was*skin(was,high) : 0)) : F*.1*hand; if (stout) built+=t.guess.stout*unit*all*skin(all,high); hours+=stock*city::kGuess.raid*t.rival*t.guess.robbed*(stout ? .5 : 1);
    if (!roof) hours+=open;
    if (roof && fires>0) hours+=t.guess.blaze*(built*std::max(t.time.patience,1.)+(was>0 ? unit*was*skin(was,high)*t.time.patience : 0)+.5*stock);
    if (beasts>0 && (home || food>0)) hours+=t.guess.foul*hand*g;
    if (home && loud>300) hours+=t.guess.loud*hand*g*std::min(1.,loud/1000);
    if (!home) { const double way=2*workplace::farM(g,t.landM2)/(std::max(b.walkMps,.05)*3600)*hand;      // what is fetched lies at home until it is used: the oftener they go, the less of it
        if (m3>0) { const double lies=m3/g/high*t.floorHours, often=std::sqrt(lies*.5/std::max(way,1e-9)); trips=std::max(trips,often); hours+=g*lies*.5/std::max(trips,1e-9); } hours+=trips*g*way; }
    o.each=(hours+built)/g; o.floorM2=F; o.fireW=fires; return o; }
}

/// Every way of putting the needs into the house, into buildings and under the sky, and the cheapest of them.
inline Parted part(const Town& t, const std::vector<Duty>& n) {
    using detail::cost; Parted o; const int N=int(std::min<std::size_t>(n.size(),14)); if (!N) return o; const std::uint32_t full=(1u<<N)-1; std::vector<double> sizes; for (double g=t.household*1.26;g<t.people*.87;g*=1.26) sizes.push_back(g); sizes.push_back(std::max(t.people,1.));
    struct Best { double each=1e300, g=0, m2=0, fire=0; bool roof=true; }; std::vector<Best> best(full+1); std::vector<double> home(full+1,1e300); home[0]=0;
    for (std::uint32_t s=1;s<=full;++s) { home[s]=cost(t,n,s,t.household,true,true).each; auto& q=best[s]; for (double g:sizes) for (bool roof:{true,false}) { const double many=std::max(1.,std::floor(t.people/g+.5)), G=t.people/many; if (G<=t.household*1.05 && sizes.size()>1) continue; const auto c=cost(t,n,s,G,false,roof); if (c.each<q.each) q={c.each,G,c.floorM2,c.fireW,roof}; } }
    // sum[s]: the least for the needs s without the house. The lowest of them goes into some building, or is left undone.
    std::vector<double> sum(full+1,1e300); std::vector<std::uint32_t> how(full+1,0); sum[0]=0; constexpr std::uint32_t kLeft=1u<<31;
    for (std::uint32_t s=1;s<=full;++s) { const std::uint32_t low=s&(~s+1), rest=s^low; int i=0; while (!(low>>i&1)) ++i; if (!n[std::size_t(i)].need) { sum[s]=sum[rest]+n[std::size_t(i)].worth; how[s]=low|kLeft; } for (std::uint32_t q=rest;;q=(q-1)&rest) { const std::uint32_t a=q|low; const double v=best[a].each+sum[s^a]; if (v<sum[s]) { sum[s]=v; how[s]=a; } if (!q) break; } }
    double least=1e300; for (std::uint32_t h=0;h<=full;++h) { const double v=home[h]+sum[full^h]; if (v<least) { least=v; o.home=h; } } o.each=least; { std::uint32_t can=0; double left=0; for (int i=0;i<N;++i) if (home[1u<<i]<1e299) can|=1u<<i; else left+=n[std::size_t(i)].worth; o.atHome=home[can]+left; }
    for (std::uint32_t s=full^o.home;s;) { const auto a=how[s]; if (a&kLeft) { o.undone|=a&~kLeft; s^=a&~kLeft; continue; } const auto& q=best[a]; Building b; b.what=a; b.share=q.g; b.count=int(t.people/q.g+.5); b.roof=q.roof; b.floorM2=q.m2; b.fireW=q.fire; b.each=q.each; o.all.push_back(b); s^=a; }
    // What a building is worth: without it the same needs go into the house, or stay undone.
    for (auto& b:o.all) { std::uint32_t in=o.home; double left=0; for (int i=0;i<N;++i) if (b.what>>i&1) { if (home[1u<<i]<1e299) in|=1u<<i; else left+=n[std::size_t(i)].worth; } b.saves=(home[in]-home[o.home]+left-b.each)*t.people; }
    std::sort(o.all.begin(),o.all.end(),[](const Building& a, const Building& b) { return a.saves>b.saves; }); return o; }

/// The needs and what they share hang on each other: whatever is shared has to be agreed on. Asked again until it stays the same.
struct Plan { std::vector<Duty> needs; Parted parted; };
inline Plan plan(const Town& t) { Plan o; int shared=1; for (int i=0;i<6;++i) { o.needs=needs(t,shared); o.parted=part(t,o.needs); int now=0; for (const auto& b:o.parted.all) for (std::size_t k=0;k<o.needs.size();++k) if (b.what>>k&1 && o.needs[k].talks<=0) { ++now; break; } if (now==shared) break; shared=now; if (!shared) { o.needs=needs(t,0); o.parted=part(t,o.needs); break; } } return o; }
inline std::string told(const std::vector<Duty>& n, std::uint32_t what, bool ru) { std::string o; for (std::size_t i=0;i<n.size();++i) if (what>>i&1) o+=(o.empty() ? "" : ", ")+(ru ? n[i].ru : n[i].en); return o; }

/// The same as Commons.h asks of a building. What is done in it is worth its hours, and what they save by doing it here: of that as much as falls to the floor it takes.
inline commons::Ask ask(const Town& t, const std::vector<Duty>& n, const Building& b) {
    commons::Ask q; q.deed=commons::Deed::Forge; double hours=0, open=0, heads=0, hear=0; const double g=b.share, hand=t.time.hand; for (std::size_t i=0;i<n.size();++i) if (b.what>>i&1) { const auto& d=n[i]; q.shut|=d.stout; if (d.keepM3>0) { q.cubic+=d.keepM3*g; q.keeps+=d.goods*g; continue; } if (d.beastKg>0) { q.beastKg+=d.beastKg*g; q.keeps+=d.goods*g; continue; }
        const double w=d.worth>0 ? d.worth : d.busy*hand+(d.heatMJ>0 ? d.heatMJ*t.time.fuelHours+.5*365*hand/g : 0); hours+=w*g; open+=d.spoils*g; if (d.talks>0) hear+=w*g; if (d.machineM2>0) heads+=std::max(1.,std::ceil(g*d.busy/kHours-1e-9)); if (d.heatMJ>0) heads+=1; q.heads=std::max(q.heads,d.sits*g); }
    q.heads=std::max(q.heads,heads); if (q.heads<=0) { q.openly=.5; return q; }
    const double free=std::max(b.floorM2-q.cubic/(1.35*t.body.heightM)-q.beastKg*.014,.7*t.body.lie()); q.eachM2=free/q.heads; q.worth=hours+std::max(0.,b.saves)*std::min(1.,free/std::max(b.floorM2,free)); q.openly=std::clamp(open/std::max(hours,1.),0.,.85); if (q.shut) q.openly=.85; q.firedW=b.fireW; q.light=1; q.heed=.85*hear/std::max(hours,1.); return q; }
} // namespace aiverse::genesis::purpose
