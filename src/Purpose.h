#pragma once
// GENESIS, what a building is for: nobody names a workshop, a granary or a hall. What a people has to do and to keep is told in numbers, each of them is reckoned at home, in a building of its own,
// together with any of the others, and under the open sky, and what costs least of all is what they have. A building is the set of things that ended up under one roof, a place is the set of buildings that stand side by side.
//
//   const auto needs=purpose::needs(town);                                    // what has to be done and kept, by the season, the food, the fire, the machines (Devise.h) and the number of those who share
//   const auto p=purpose::part(town,needs);                                    // p.home: what stays in the house; p.all: what does not, with whom, how many share it, under a roof or not, and in which of p.places it stands
//   commons::live(site,purpose::ask(town,needs,p.all[i],site),seed)            // the form of it, by Commons.h
//
//   floor        a square metre costs what it costs them in a house, and the skin round it: the larger the less of it falls to each; what is not done at the same hours can use the same floor
//   way          whoever has it not at home goes there, once for all he does in one place, under however many roofs
//   whole things a machine, a fire and a keeper cannot be halved
//   what quarrels fire with whatever burns, beasts with food, an engine with sleep and with thought
// Every way of putting the needs together is reckoned, not a part of them: with thirteen needs a million and a half. The same numbers give the same thing.
#include "Workplace.h"
#include "Barter.h"
#include <string>

namespace aiverse::genesis::purpose {
using shelter::kHours; using shelter::kYear;
/// All that is not counted here.
// GIVEN(keeps-well): a household's heap of a cubic metre loses six hundredths in a year to what eats it and to rot, from the outside inwards, so one eight times as large loses half of that (what the small farms of Africa lose in store, APHLIS). To be replaced by the vermin and the damp of Commons.h.
// GIVEN(blaze): in one year of three hundred one fire gets out and takes the building and what is in it.
// GIVEN(asks): whatever is shared asks for a word of everybody four times a year; to tell one other takes a quarter of an hour, to sit together an hour.
// GIVEN(ear): five hundred hear one voice; more than that sit apart, each part near its own houses, and send one of them on. To come out of the voice and the ear of the body (Commons.h, judge).
// GIVEN(robbed): who is robbed loses half of what lies there, behind walls that stand a quarter; such walls are half as much work again. How often, by City.h.
// GIVEN(foul): beasts under one roof with food or beds cost a head as many hours in sickness as Dwell.h says neighbours do; an engine of a kilowatt and more that runs all day beside a bed or beside those who think costs what noise costs there.
// GIVEN(herds): those who plant keep a fifth of their own weight in beasts, as in Commons.h; to see to them takes half an hour a day and an hour more for every ton; fourteen square metres to the ton.
struct Guess { double eaten=.06, blaze=1/300., asks=4, tell=.25, sit=1, robbed=.5, stout=.5, foul=40, loud=26, herd=.2, near=.07, ear=500; };
/// What comes from other lands, from the history of the people (Decline.h, Among.h): kinds of things, kilograms and bare hours of work a head a year.
struct Dealing { double kinds=0, kg=0, worth=0; };
/// bought: share of their stuffs from beyond (among::Row). Half of the free work goes into stuffs, as in Barter.h; a kilogram costs what a middling stuff of theirs does.
inline Dealing dealing(double bought, const goods::Then& t) { double all=0; int n=0; for (const auto& q:t.stuff) if (q.price>0) { all+=dmath::log(q.price); ++n; } if (!n || bought<=0) return {}; const double years=bought*barter::kWants*std::max(t.hand-.9,.02); return {std::max(1.,bought*barter::kGoods),years/dmath::exp(all/n),years*kHours}; }
/// Those who live in one place. household: who live together; homeM2: floor of their house; floorHours: hours a year that a square metre of it costs; landM2: ground for a head; gathered: share of their food that nobody planted; rival: 0..1, as in City.h, 0: nobody raids, for whether anybody does Society.h cannot tell better than by chance; lost: share of a year's work that the weather spoils in the open.
struct Town { double people=100, household=3, homeM2=20, floorHours=5, landM2=80, gathered=0, rival=0, lost=.3; shelter::Place place; shelter::Body body; shelter::Time time; devise::Can can; goods::Then then; Guess guess; Dealing deals; double rideMps=0, waitS=60; };      // rideMps, waitS: what carries them through a great town (Ride.h) and how long it is to wait for it; 0: they walk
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
    double tradeKg=0, kinds=0;                    // a head a year from beyond; each kind comes with somebody else
    double deskM2=0, near=0;                      // floor for one at work with others and with no machine; near: share of what they make that each e-fold of others at hand is worth
    double worth=0, spoils=0;                     // spoils: hours a head a year that are lost in the open
    bool stout=false;                             // the walls have to stand against those who want to get in
};
struct Building { std::uint32_t what=0; double share=0; int count=0; bool roof=true; double floorM2=0, fireW=0, each=0, saves=0; int place=0; };      // place: number in Parted::places; what: bit by bit, numbers of the needs; share: how many share one; each: hours a head a year, all told; saves: hours a year for everybody against having all of this at home, or undone where that cannot be
/// Buildings that stand side by side, so that one way does for all of them.
struct Place { std::uint32_t what=0; double share=0; int count=0; double each=0; };
struct Parted { std::uint32_t home=0, undone=0; std::vector<Building> all; std::vector<Place> places; double each=0, atHome=0; };      // atHome: the hours a head if everything stayed in the house and what cannot be done there were left undone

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
    // To deal: what comes from beyond has to be met, kept and handed on.
    if (t.deals.kg>0) { Duty d; d.ru="менять чужое на своё"; d.en="to deal with strangers"; d.tradeKg=t.deals.kg; d.kinds=t.deals.kinds; d.goods=t.deals.worth; d.trips=d.tradeKg/std::max(t.time.carryKg,load); d.spoils=t.lost*.2*d.goods; o.push_back(d); }
    // GIVEN(thinks): how much of the work engines take over, and that the rest is thinking and agreeing, as in Metro.h; to come out of what is left to do in Choice.h.
    // To work with one another: where engines do the making, what is left to do is to think and to agree, and that is worth more side by side (Metro.h: .07, by Ahlfeldt, Redding, Sturm and Wolf 2015).
    { const double part=(1-t.time.farm)*(1-1/std::sqrt(std::max(hand,1.))); if (part>.02) { Duty d; d.ru="думать и решать вместе"; d.en="to think things up together"; d.busy=part*kHours; d.deskM2=10*std::cbrt(b.kg/70); d.near=t.guess.near; d.trips=250*part; d.spoils=t.lost*d.busy*hand; o.push_back(d); } }
    // Beasts. What is kept out of doors in the cold and among those who hunt is lost.
    if (t.gathered<.7) { Duty d; d.ru="держать скот"; d.en="to keep beasts"; d.beastKg=t.guess.herd*b.kg; d.goods=d.beastKg*1.1*hand; d.trips=0; const double cold=.3*cells::ramp(6,-24,p.warmC-.7*p.seasonC); d.spoils=d.goods*std::min(.8,.35*p.beasts+cold); o.push_back(d); }
    // To hide: from others and from their raids; all at once, a few hours a year. By what City.h says a raid costs.
    if (t.rival>0) { Duty d; d.need=false; d.ru="укрыться от набега"; d.en="to hide from a raid"; d.sitsM2=stand; d.sits=1; d.during=10; d.worth=.5*city::kGuess.raid*t.rival*city::kGuess.loss*hand; d.spoils=d.worth; d.stout=true; o.push_back(d); }
    // To agree: one from every house. Whoever has no place for it goes from door to door.
    if (t.people>t.household*1.5 && shared>0) { Duty d; d.need=false; d.ru="сойтись и решить"; d.en="to meet and agree"; d.talks=t.guess.asks*shared; d.sitsM2=1.6*stand; d.sits=1/std::max(1.,t.household); d.during=d.talks*t.guess.sit; d.trips=d.talks/std::max(1.,t.household); d.worth=d.talks*t.guess.tell*hand*(std::min(t.people/t.household,t.guess.ear)-1)/std::max(1.,t.household); d.spoils=t.lost*d.talks*t.guess.sit*hand/std::max(1.,t.household); o.push_back(d); }
    return o;
}

namespace detail {
/// Skin of a building for each square metre of its floor: the roof and the wall round it.
inline double skin(double m2, double high) { return 1+4*high/std::sqrt(std::max(m2,.5)); }
struct Cost { double each=1e300, floorM2=0, fireW=0; };
/// Seconds to the middle of those who share it.
inline double farS(const Town& t, double g) { const double m=workplace::farM(g,t.landM2), walk=m/std::max(t.body.walkMps,.05); return t.rideMps>0 ? std::min(walk,t.waitS+m/t.rideMps) : walk; }
/// Whether so many can agree: all of them, or as many as hear one voice.
inline bool sits(const Town& t, double g) { const double most=t.guess.ear*std::max(1.,t.household); return t.people<=most ? g>=t.people*.99 : g<=most && g>=most*.5; }
/// Hours a head a year of the way there and back, and of what lies at home meanwhile: the oftener they go, the less of it. Who deals speaks once for all kinds, however many loads he then carries.
inline double goes(const Town& t, const std::vector<Duty>& n, std::uint32_t what, double g) {
    const double hand=t.time.hand, high=1.35*t.body.heightM, there=2*farS(t,g)/3600*hand; double trips=0, lies=0; for (std::size_t i=0;i<n.size();++i) if (what>>i&1) { const auto& d=n[i]; double q=d.trips; if (d.keepM3>0) { const double each=d.keepM3/high*t.floorHours; q=std::max(q,std::sqrt(each*.5/std::max(there,1e-9))); lies+=each*.5/std::max(q,1e-9); }
        if (d.tradeKg>0) { const double each=d.tradeKg/1000/high*t.floorHours, hands=2*t.guess.tell*hand; const double deals=std::max(1/std::max(1.,t.household),std::sqrt(each*.5/((there+hands)*std::max(1.,t.household)))); q=std::max(q,deals); lies+=each*.5/std::max(q,1e-9)/std::max(1.,t.household)+deals*hands; } trips=std::max(trips,q); } return trips*there+lies; }
/// Hours a head a year if g share one roof, or one piece of open ground, for all of `what`, without the way there.
inline Cost cost(const Town& t, const std::vector<Duty>& n, std::uint32_t what, double g, bool home, bool roof) {
    const auto& b=t.body; const double hand=t.time.hand, high=1.35*b.heightM, own=kHours; Cost o; double fixed=0, freely=0, during=0, hours=0, stock=0, trips=0, fires=0, sources=0, beasts=0, loud=0, thinks=0, food=0, open=0; bool stout=false;
    for (std::size_t i=0;i<n.size();++i) if (what>>i&1) { const auto& d=n[i]; if ((d.stout && !roof) || (d.talks>0 && !sits(t,g))) return o;       // nobody hides under the sky, and who is not there has not agreed
        if (d.machineM2>0) { const double many=std::max(1.,std::ceil(g*d.busy/(own*d.crew)-1e-9)); fixed+=many*std::max(0.,d.machineM2-(home ? d.crew*b.lie() : 0.)); hours+=many*d.machineHours; loud=std::max(loud,d.watts*std::min(1.,g*d.busy/own)); if (d.firedW>0) { fires+=d.firedW*std::max(1.,std::ceil(g*d.busy/own-1e-9)); sources+=g*d.busy/own; } }
        if (d.keepM3>0) { const double V=d.keepM3*g; fixed+=V/high; stock+=d.goods*g; hours+=d.goods*g*t.guess.eaten*std::min(1.,std::cbrt(4*d.keepM3/std::max(V,1e-9))); food=1; }
        if (d.beastKg>0) { const double kg=d.beastKg*g; fixed+=kg*.014; hours+=(.5+kg/1000)*365*hand; beasts=1; stock+=d.goods*g; }
        // From beyond: he who brings a kind stops where it is handed over, the oftener the less has to lie there; from there each house fetches its own.
        if (d.tradeKg>0) { const double m3a=d.tradeKg*g/1000, lies=m3a/high*t.floorHours, stop=2*t.guess.tell*hand*d.kinds, often=std::max(1.,std::sqrt(lies*.5/stop)); hours+=often*stop; fixed+=m3a/often/high; stock+=d.goods*g/often; }
        // Work with others: by day the floor of the house stands free for those who stay; whoever is not at hand is missed.
        if (d.near>0) { hours+=d.busy*hand*g*d.near*dmath::log(std::max(t.people,g)/g); thinks=d.busy/own*g; fixed+=std::max(0.,d.busy/own*g*d.deskM2-(home ? .5*t.homeM2 : 0.)); }
        // A fire: what the pot and the oven about it lose while it boils for an hour, six hundred watts to the square metre for every thirty degrees; and somebody sits by it, with half a mind for other work.
        if (d.heatMJ>0) { const double pot=d.potM3*g, m2=6*dmath::pow(pot,2./3)*2; const double loses=365*m2*6000*3600/1e6, warms=home ? lean(t.place) : 0; const double pots=std::max(1.,std::ceil(pot/.5-1e-9)); hours+=(d.heatMJ*g+loses*(1-warms))*t.time.fuelHours+pots*.5*365*hand; fixed+=(home ? 0 : pots*b.lie())+m2; fires+=(d.heatMJ*g+loses)*1e6/(365*3600.); sources+=pots; food=1; }
        if (d.sitsM2>0) { const double m2=d.sitsM2*std::max(1.,d.sits*g); freely=std::max(freely,m2); during+=d.during; hours+=d.talks*t.guess.sit*hand*std::max(1.,d.sits*g)*(d.talks>0); }
        trips=std::max(trips,d.trips); stout|=d.stout; open+=d.spoils*g; }
    if (during>own*.5) freely*=during/(own*.5);
    // In the house some of the floor is there already: those who live in it sit and work on it by day.
    const double was=home ? t.homeM2 : 0; if (home) freely=std::max(0.,freely-.5*was); const double F=std::max(fixed+freely,home ? 0. : roof ? .7*b.lie() : 0.), unit=t.floorHours/skin(t.homeM2,high), all=was+F; double built=roof ? unit*(all*skin(all,high)-(was>0 ? was*skin(was,high) : 0)) : F*.1*hand; if (stout) built+=t.guess.stout*unit*all*skin(all,high); hours+=stock*city::kGuess.raid*t.rival*t.guess.robbed*(stout ? .5 : 1);
    if (!roof) hours+=open;
    if (roof && sources>0) hours+=(1-dmath::exp(-t.guess.blaze*sources))*(built*std::max(t.time.patience,1.)+(was>0 ? unit*was*skin(was,high)*t.time.patience : 0)+.5*stock);
    if (beasts>0 && (home || food>0)) hours+=t.guess.foul*hand*g;
    if (beasts>0 && !home) hours+=t.guess.foul*hand*thinks;
    if (loud>0) hours+=t.guess.loud*hand*(home ? g : thinks)*std::min(1.,loud/1000);
    if (!home) hours+=trips*g*std::sqrt(F)/std::max(b.walkMps,.05)/3600*hand;
    o.each=(hours+built)/g; o.floorM2=F; o.fireW=fires; return o; }
}

/// Every way of putting the needs into the house, into buildings and under the sky, and the cheapest of them.
inline Parted part(const Town& t, const std::vector<Duty>& n) {
    using detail::cost; Parted o; const int N=int(std::min<std::size_t>(n.size(),14)); if (!N) return o; const std::uint32_t full=(1u<<N)-1; std::vector<double> sizes; for (double g=t.household*1.26;g<t.people*.87;g*=1.26) sizes.push_back(g); sizes.push_back(std::max(t.people,1.));
    std::vector<double> home(full+1,1e300); home[0]=0; for (std::uint32_t s=1;s<=full;++s) home[s]=cost(t,n,s,t.household,true,true).each;
    // For every number of those who share: what is done under one roof or on one ground, what stands side by side, and the way there. under[s]: which of the needs s share a roof with the lowest of them.
    struct Roof { double each=1e300, m2=0, fire=0; bool roof=true; }; std::vector<double> best(full+1,1e300); std::vector<float> at(full+1,0); const auto roofs=[&](double G, std::vector<Roof>& one, std::vector<double>& side, std::vector<std::uint32_t>& under) { one.assign(full+1,{}); side.assign(full+1,1e300); under.assign(full+1,0); side[0]=0; for (std::uint32_t s=1;s<=full;++s) for (bool roof:{true,false}) { const auto c=cost(t,n,s,G,false,roof); if (c.each<one[s].each) one[s]={c.each,c.floorM2,c.fireW,roof}; }
        for (std::uint32_t s=1;s<=full;++s) { const std::uint32_t low=s&(~s+1), rest=s^low; for (std::uint32_t q=rest;;q=(q-1)&rest) { const double v=one[q|low].each+side[s^low^q]; if (v<side[s]) { side[s]=v; under[s]=q|low; } if (!q) break; } } };
    std::vector<Roof> one; std::vector<double> side; std::vector<std::uint32_t> under; for (double g:sizes) { const double G=t.people/std::max(1.,std::floor(t.people/g+.5)); if (G<=t.household*1.05 && sizes.size()>1) continue; roofs(G,one,side,under); for (std::uint32_t s=1;s<=full;++s) if (side[s]<1e299) { const double v=side[s]+detail::goes(t,n,s,G); if (v<best[s]) { best[s]=v; at[s]=float(std::floor(t.people/G+.5)); } } }
    // sum[s]: the least for the needs s without the house. The lowest of them goes to some place, or is left undone.
    std::vector<double> sum(full+1,1e300); std::vector<std::uint32_t> how(full+1,0); sum[0]=0; constexpr std::uint32_t kLeft=1u<<31;
    for (std::uint32_t s=1;s<=full;++s) { const std::uint32_t low=s&(~s+1), rest=s^low; int i=0; while (!(low>>i&1)) ++i; if (!n[std::size_t(i)].need) { sum[s]=sum[rest]+n[std::size_t(i)].worth; how[s]=low|kLeft; } for (std::uint32_t q=rest;;q=(q-1)&rest) { const std::uint32_t a=q|low; const double v=best[a]+sum[s^a]; if (v<sum[s]) { sum[s]=v; how[s]=a; } if (!q) break; } }
    double least=1e300; for (std::uint32_t h=0;h<=full;++h) { const double v=home[h]+sum[full^h]; if (v<least) { least=v; o.home=h; } } o.each=least; { std::uint32_t can=0; double left=0; for (int i=0;i<N;++i) if (home[1u<<i]<1e299) can|=1u<<i; else left+=n[std::size_t(i)].worth; o.atHome=home[can]+left; }
    for (std::uint32_t s=full^o.home;s;) { const auto a=how[s]; if (a&kLeft) { o.undone|=a&~kLeft; s^=a&~kLeft; continue; } Place p; p.what=a; p.count=int(at[a]); p.share=t.people/p.count; p.each=best[a]; roofs(p.share,one,side,under); const double way=detail::goes(t,n,a,p.share); double all=0; for (std::uint32_t u=a;u;u^=under[u]) all+=detail::goes(t,n,under[u],p.share);
        for (std::uint32_t u=a;u;u^=under[u]) { const auto w=under[u]; const auto& q=one[w]; Building b; b.what=w; b.share=p.share; b.count=p.count; b.roof=q.roof; b.floorM2=q.m2; b.fireW=q.fire; b.each=q.each+(all>0 ? way*detail::goes(t,n,w,p.share)/all : 0); b.place=int(o.places.size()); b.saves=q.each+way-(a^w ? detail::goes(t,n,a^w,p.share) : 0); o.all.push_back(b); } o.places.push_back(p); s^=a; }
    // What a building is worth: without it the same needs go into the house, or stay undone, and of the way only what was made for its sake is spared (till here in b.saves).
    for (auto& b:o.all) { std::uint32_t in=o.home; double left=0; for (int i=0;i<N;++i) if (b.what>>i&1) { if (home[1u<<i]<1e299) in|=1u<<i; else left+=n[std::size_t(i)].worth; } b.saves=(home[in]-home[o.home]+left-b.saves)*t.people; }
    std::sort(o.all.begin(),o.all.end(),[](const Building& a, const Building& b) { return a.saves>b.saves; }); return o; }

/// The needs and what they share hang on each other: whatever is shared has to be agreed on. Asked again until it stays the same.
struct Plan { std::vector<Duty> needs; Parted parted; };
inline Plan plan(const Town& t) { Plan o; int shared=1; for (int i=0;i<6;++i) { o.needs=needs(t,shared); o.parted=part(t,o.needs); int now=0; for (const auto& b:o.parted.all) for (std::size_t k=0;k<o.needs.size();++k) if (b.what>>k&1 && o.needs[k].talks<=0) { ++now; break; } if (now==shared) break; shared=now; if (!shared) { o.needs=needs(t,0); o.parted=part(t,o.needs); break; } } return o; }
inline std::string told(const std::vector<Duty>& n, std::uint32_t what, bool ru) { std::string o; for (std::size_t i=0;i<n.size();++i) if (what>>i&1) o+=(o.empty() ? "" : ", ")+(ru ? n[i].ru : n[i].en); return o; }

/// The same as Commons.h asks of a building. What is done in it is worth its hours, and what they save by doing it here: of that as much as falls to the floor it takes.
inline commons::Ask ask(const Town& t, const std::vector<Duty>& n, const Building& b) {
    commons::Ask q; q.deed=commons::Deed::Forge; double hours=0, open=0, heads=0, hear=0; const double g=b.share, hand=t.time.hand; for (std::size_t i=0;i<n.size();++i) if (b.what>>i&1) { const auto& d=n[i]; q.shut|=d.stout; if (d.keepM3>0) { q.cubic+=d.keepM3*g; q.keeps+=d.goods*g; continue; } if (d.beastKg>0) { q.beastKg+=d.beastKg*g; q.keeps+=d.goods*g; continue; }
        if (d.tradeKg>0) { const double lies=std::min(d.tradeKg*g,std::max(d.tradeKg*g/12,1000.))/1000; q.cubic+=lies; q.keeps+=d.goods*g*std::min(1.,lies*1000/(d.tradeKg*g))*.5; q.flow=std::max(q.flow,std::ceil(g/std::max(1.,t.household)*12*2*t.guess.tell/kHours)); q.heads=std::max(q.heads,1.+q.flow); hours+=2*t.guess.tell*hand*d.kinds*g; continue; }
        if (d.near>0) heads+=std::max(1.,g*d.busy/kHours);
        const double w=d.worth>0 ? d.worth : d.busy*hand+(d.heatMJ>0 ? d.heatMJ*t.time.fuelHours+.5*365*hand/g : 0); hours+=w*g; open+=d.spoils*g; if (d.talks>0) hear+=w*g; if (d.machineM2>0) heads+=std::max(1.,std::ceil(g*d.busy/kHours-1e-9)); if (d.heatMJ>0) heads+=1; q.heads=std::max(q.heads,d.sits*g); }
    q.heads=std::max(q.heads,heads); if (q.heads<=0) { q.openly=.5; return q; }
    const double free=std::max(b.floorM2-q.cubic/(1.35*t.body.heightM)-q.beastKg*.014,.7*t.body.lie()); q.eachM2=free/q.heads; q.worth=hours+std::max(0.,b.saves)*std::min(1.,free/std::max(b.floorM2,free)); q.openly=std::clamp(open/std::max(hours,1.),0.,.85); if (q.shut) q.openly=.85; q.firedW=b.fireW; q.light=1; q.heed=.85*hear/std::max(hours,1.); return q; }
} // namespace aiverse::genesis::purpose
