#pragma once
// GENESIS, who goes where in a town, with what and at what hour. Nobody is sent round a square to make it look alive: every way has a need behind it, the needs are those of Purpose.h with
// water, fuel, fields and kin beside them, and how often, how heavy and when follow from the body, the distance, the year they live in and the warmth and light of each hour. docs/trips.md
//
//   const auto day=trips::day(town,plan,sky);                  // plan: purpose::plan(town); sky: who is awake and how warm it is, hour by hour
//   trips::Net net; ... trips::Walked w=trips::walked(net,day);  // the streets, who lives at each end, where each need is met; w.feet[e], w.wheels[e]: how many pass there in a day
//   trips::trod(folk,passes,width)                             // what so many feet leave of the green under them
//
// No renderer, no files, no chance. Numbers marked GIVEN stand in docs/given.md.
#include "Purpose.h"
#include "TripKinds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <queue>
#include <string>
#include <vector>

namespace aiverse::genesis::trips {
// GIVEN(trip-drink): a millilitre of water for each kilocalorie burnt, as our own bodies turn over, half as much again where it is hot.
// GIVEN(trip-wash): who has water at the door uses forty litres a day more, for 65 kg of body and as its surface; of that a half is left once a litre costs six seconds of carrying (villages with taps, wells and far springs: 50, 20 and 10 litres, White, Bradley and White 1972, Cairncross and Feachem, from memory).
// GIVEN(trip-pipe): a metre of the net, with its tanks and taps, is forty kilograms of whatever holds water and a cubic metre and a half of digging, it lasts forty years, and a line serves houses for twenty metres on either side; it stays full only where a force that never tires does the pumping, so nobody has it before they have engines.
// GIVEN(trip-hearth): of the heat of an open fire a seventh gets into the pot; dry fuel has sixteen megajoules a kilogram.
// GIVEN(trip-kin): everybody sees kin or a friend at their house sixty times in a year, as City.h has it, and stays an hour and a half.
// GIVEN(trip-choice): one goes to a farther place as readily as to the next while it is no more than five minutes farther: they differ in what they have.
// GIVEN(trip-leaves): of all food and fuel a third has to leave the town again as dung, ash and rubbish.
// GIVEN(trip-build): a tenth of a ton is built with for a head in a year, times the root of what a hand does (as in Errand.h).
// GIVEN(trip-lark): the hours of waking of a people stray by a twenty-fourth of their day from one to another, one deviation (the middle of sleep of humans on days of work, Roenneberg 2007, from memory).
struct Guess { double drink=.239, wash=40, waste=6, pipeKg=40, trench=1.5, pipeYears=40, apart=40, pot=1/7., fuelMJ=16, kin=60, kinH=1.5, choiceS=300, leaves=1/3., build=.1, lark=1; };
inline constexpr Guess kGuess{};

/// The day where they live. awake: share of them that does not sleep; warmC; light: 0..1 of what their eyes need.
struct Sky { Hours awake{}, warmC{}, light{}; double coldC=-10, hotC=36; bool dayFolk=true; };
/// The same out of a few numbers: a star that rises and sets, warmest two hours after noon, and one sleep in the dark half, or in the light one for those of the night.
inline Sky sky(double warmC, double swingC, bool still, bool dayFolk, double coldC, double hotC) {
    Sky s; s.coldC=coldC; s.hotC=hotC; s.dayFolk=dayFolk; for (int h=0;h<kHours;++h) { const auto i=std::size_t(h); const double t=(h+.5)*shelter::kPi/12, up=still ? .6 : -dmath::cos(t); s.warmC[i]=warmC+(still ? 0 : swingC*dmath::cos(t-shelter::kPi*14/12)); s.light[i]=std::clamp(.5+up*2.2,0.,1.); const double own=dayFolk ? std::fabs(h+.5-13.6) : std::fabs(std::remainder(h+.5-1.6,24.)); s.awake[i]=still ? 2/3. : std::clamp(8.5-own,0.,1.); }
    return s; }

/// One need that sends somebody on their way.
struct Trip {
    What what=What::Work; Go go=Go::Foot; std::string ru, en; std::uint32_t needs=0; int place=-1;      // needs, place: of purpose::Plan, bit by bit and in Parted::places
    double aDay=0;                                       // for a head of the town; for carriers: of them
    double thereKg=0, backKg=0;                          // borne on the way there and on the way home
    double stays=0;                                      // hours
    double share=0;                                      // how many have one such place; 0: past the edge of the town
    double young=0, old=0;                               // how many of those who go are children and old ones; the rest are grown
    double paceMps=1.3;
    Hours leave{}, home{};                               // shares of the day's ways that begin in each hour
    bool edge() const { return share<=0; }
};
struct Day { std::vector<Trip> all; double waterKg=0, cartKg=0, cartMps=0, onWayH=0; bool piped=false; int crew=0; Hours work{}; carriage::Carrier carrier; };      // onWayH: hours a day a head is on such ways, if all is as far as Purpose.h says; work: share of the hour that is worked; crew: who walk with one carrier

namespace detail {
/// What an hour out of doors costs beside what is done in it, as a share of an hour: heat that slows work, frost, and the dark in which one does not see, or for those of the night the glare.
inline double hard(const Sky& s, int h) { const auto i=std::size_t(h); const double t=s.warmC[i]+(s.light[i]>.6 ? 4 : 0), hot=cells::ramp(s.hotC-10,s.hotC+6,t), cold=cells::ramp(s.coldC+6,s.coldC-14,t); return 2.2*hot+1.2*cold+1.1*(1-(s.dayFolk ? s.light[i] : .35+.65*(1-s.light[i]))); }
inline void even(Hours& h) { double all=0; for (double v:h) all+=v; if (all>0) { for (double& v:h) v/=all; } else h.fill(1./kHours); }
/// The hours that are worked: the cheapest of those they are awake in, until there are enough; one of them goes on into the next more gladly than it breaks off.
inline Hours working(const Sky& s, double hours) {
    Hours w{}; std::array<bool,kHours> on{}; double left=hours; const auto up=[&](int h) { return s.awake[std::size_t((h+kHours)%kHours)]; };
    // The first hour after a sleep and the last before it are for the house.
    const auto cost=[&](int h) { const bool edge=up(h-1)<.5 || up(h+1)<.5; const bool by=on[std::size_t((h+23)%24)] || on[std::size_t((h+1)%24)]; return hard(s,h)+(edge ? .6 : 0)-(by ? .12 : 0)+(1-up(h))*4; };
    while (left>1e-9) { int best=-1; for (int h=0;h<kHours;++h) if (!on[std::size_t(h)] && up(h)>.05 && (best<0 || cost(h)<cost(best)-1e-12)) best=h; if (best<0) break; on[std::size_t(best)]=true; const double much=std::min(1.,left/std::max(up(best),.05)); w[std::size_t(best)]=much*up(best); left-=w[std::size_t(best)]; }
    return w; }
/// When they set out to stay for `stays` hours, and when they come home: where work begins and where it breaks off.
/// One is up early and another late: the ways of all around the hour that suits most of them.
inline void apart(Hours& a) { Hours o{}; double k[7], all=0; for (int i=0;i<7;++i) all+=k[i]=dmath::exp(-(i-3)*(i-3)/(2*kGuess.lark*kGuess.lark)); for (int h=0;h<kHours;++h) for (int i=0;i<7;++i) o[std::size_t((h+i-3+kHours)%kHours)]+=a[std::size_t(h)]*k[i]/all; a=o; }
inline void shift(const Hours& w, Hours& leave, Hours& home) { leave.fill(0); home.fill(0); for (int h=0;h<kHours;++h) { const double a=w[std::size_t((h+23)%24)], b=w[std::size_t(h)]; (b>a ? leave : home)[std::size_t(b>a ? (h+23)%24 : h)]+=std::fabs(b-a); } even(leave); even(home); apart(leave); apart(home); }
/// What can be done at any hour is done in the pleasant ones, and mostly by whoever is not at work.
inline void whenever(const Sky& s, const Hours& w, double stays, Hours& leave, Hours& home) {
    for (int h=0;h<kHours;++h) { const auto i=std::size_t(h); leave[i]=s.awake[i]*(1-.65*w[i])*dmath::exp(-2*hard(s,h)); } even(leave); home.fill(0); for (int h=0;h<kHours;++h) { const double at=h+stays; const int a=int(at); const double f=at-a; home[std::size_t(a%kHours)]+=leave[std::size_t(h)]*(1-f); home[std::size_t((a+1)%kHours)]+=leave[std::size_t(h)]*f; } }
}

/// Whether engines work for them.
inline bool driven(const purpose::Town& t) { return t.time.lifts && t.time.hand>=2; }
/// Hours of bare hands a year that a head carries water, against what its part of the pipes takes.
struct Water { double kg=0, seconds=0, carries=0, pipes=1e30, share=1; bool piped=false; };
/// drawM: how deep it lies; nearM: open water stands so far off, below nought: none.
inline Water water(const purpose::Town& t, double drawM=6, double nearM=-1) {
    Water o; const auto& b=t.body; const double hand=t.time.hand, load=std::max(b.loadKg,.05), skin=dmath::pow(b.kg/65,.667), food=b.watts*shelter::kYear/1e6/14.5/365, bare=b.watts*86400/1e6*kGuess.drink*(1+.5*cells::ramp(22,38,t.place.warmC))+(b.fire ? 2.5*food : 0), dig=t.time.digSoil;
    // As many share a well as makes digging it and walking to it the cheapest; or they go to the shore.
    const auto far=[&](double g) { return 2*workplace::farM(g,t.landM2)/std::max(b.walkMps,.05); }; const double draws=2*drawM*t.place.gravity*load/std::max(b.watts,1.)/.8; const auto uses=[&](double s) { return bare+kGuess.wash*skin/(1+s/load/kGuess.waste); }; const auto works=[&](double s) { return uses(s)/load*s*365/3600*hand; };
    double least=1e300; for (double g=std::max(1.,t.household);;g*=1.3) { g=std::min(g,std::max(1.,t.people)); const double s=far(g)+draws, v=works(s)+1.5*drawM*dig*hand/30/g; if (v<least) { least=v; o.seconds=s; o.share=g; } if (g>=t.people) break; }
    if (nearM>=0) { const double s=2*(nearM+workplace::farM(t.people,t.landM2))/std::max(b.walkMps,.05); if (works(s)<least) { least=works(s); o.seconds=s; o.share=t.people; } }
    o.kg=uses(o.seconds); o.carries=least+(uses(0)-o.kg)*365*.02; double kgH=1e30; for (const auto& m:t.then.stuff) if (m.price>0 && m.tight && m.pa>5e6 && !m.alive) kgH=std::min(kgH,m.price*shelter::kHours*m.dense/2500);
    if (driven(t) && kgH<1e29) o.pipes=t.landM2/kGuess.apart*(kGuess.pipeKg*kgH*hand+kGuess.trench*dig*hand)/kGuess.pipeYears; if (o.pipes<o.carries) { o.piped=true; o.kg=uses(0); o.seconds=0; } return o; }

/// Everything that sends the people of a town out of their doors on a middling day.
inline Day day(const purpose::Town& t, const purpose::Plan& p, const Sky& s, const goods::Frame& frame, double drawM=6, double nearM=-1, double streetM=3) {
    using namespace detail; Day o; const auto& b=t.body; const double hand=std::max(t.time.hand,.1), load=std::max(b.loadKg,.05), full=shelter::kHours/365, foodKg=b.watts*shelter::kYear/1e6/14.5, townM=1.5*workplace::farM(t.people,t.landM2); double wakes=0; for (double v:s.awake) wakes+=v; const double shiftH=std::min(full,wakes*.6); o.work=working(s,shiftH);
    const auto add=[&](Trip q) { if (q.aDay<=1e-6) return; if (q.go==Go::Foot) { q.paceMps=b.walkMps; if (b.flies) q.go=Go::Wing; else if (t.rideMps>0 && q.stays>0 && std::max(q.thereKg,q.backKg)<=load) { const double m=q.edge() ? townM : workplace::farM(q.share,t.landM2); if (t.waitS+m/t.rideMps<m/std::max(b.walkMps,.05)) q.go=Go::Ride; } } o.all.push_back(std::move(q)); };
    // Water, by whoever has the time: children too.
    const auto w=water(t,drawM,nearM); o.waterKg=w.kg; o.piped=w.piped; if (!w.piped) { Trip q; q.what=What::Water; q.ru="принести воды"; q.en="to fetch water"; q.aDay=w.kg/load; q.backKg=load; q.stays=.05; q.share=w.share; q.young=.3; q.old=.05; whenever(s,o.work,q.stays,q.leave,q.home); add(q); }
    // Fields, or whatever grows wild. Who tills goes out in the morning and comes home with a part of what he took from the ground.
    const double farm=std::clamp(t.time.farm,0.,1.); { Trip q; q.what=What::Field; q.ru=t.gathered>.5 ? "собирать еду" : "работать в поле"; q.en=t.gathered>.5 ? "to gather food" : "to work in the fields"; double turns=0; for (int h=0;h<kHours;++h) turns+=std::max(0.,o.work[std::size_t(h)]-o.work[std::size_t((h+23)%24)]); q.aDay=.62*farm*std::max(1.,std::min(turns,2.)); q.backKg=std::min(load,foodKg/365/std::max(q.aDay,1e-6)*(farm>.3 ? 1 : .3)); q.stays=shiftH/std::max(1.,std::min(turns,2.)); q.young=.12; q.old=.04; shift(o.work,q.leave,q.home); add(q); }
    // Fuel for the pot: gathered while a fire burns what grows, and brought by carriers once they have a force that works for them.
    double fuelKg=0; for (const auto& d:p.needs) if (d.heatMJ>0) fuelKg=d.heatMJ/kGuess.pot/kGuess.fuelMJ; const bool own=!driven(t); if (fuelKg>0 && own) { Trip q; q.what=What::Fuel; q.ru="принести топливо"; q.en="to fetch fuel"; q.aDay=fuelKg/365/load; q.backKg=load; q.stays=1; q.young=.2; whenever(s,o.work,q.stays,q.leave,q.home); add(q); }
    // What is not in the house: one way for all that stands side by side.
    double shared=0; for (std::size_t i=0;i<p.parted.places.size();++i) { const auto& at=p.parted.places[i]; const auto told=[&](std::uint32_t what, Trip& q) { q.ru=purpose::told(p.needs,what,true); q.en=purpose::told(p.needs,what,false); q.needs=what; q.place=int(i); q.share=at.share; }; double busy=0, trips=0, kg=0, sit=0, meets=0, out=0; std::uint32_t works=0, fetch=0, meet=0; 
        for (std::size_t k=0;k<p.needs.size();++k) if (at.what>>k&1) { const auto& d=p.needs[k]; const auto bit=1u<<k; if (d.talks>0) { meet|=bit; meets+=d.trips/365; sit=std::max(sit,t.guess.sit); continue; } if (d.busy>0) { works|=bit; busy+=d.busy; if (d.near<=0) { fetch|=bit; trips=std::max(trips,d.trips); } continue; } if (d.trips>0) { fetch|=bit; if (d.keepM3>0) { trips=std::max(trips,std::max(d.trips,365/std::max(1.,t.household)/4)); kg+=d.keepM3*600/1.35; } else if (d.tradeKg>0) { trips=std::max(trips,d.trips); kg+=d.tradeKg; } else { trips=std::max(trips,d.trips); if (d.heatMJ>0) { kg+=foodKg; out=1; } } } }
        if (works) { Trip q; told(works,q); q.what=What::Work; q.aDay=busy/365/std::max(shiftH,1.); q.stays=shiftH; q.old=.05; shift(o.work,q.leave,q.home); shared+=q.aDay; add(q); }
        if (fetch) { Trip q; told(fetch,q); q.what=What::Fetch; q.aDay=trips/365; q.backKg=std::min(load,kg/std::max(trips,1e-6)); if (out) q.thereKg=q.backKg*.4; q.stays=.2; q.young=.15; q.old=.12; whenever(s,o.work,q.stays,q.leave,q.home); add(q); }
        if (meet) { Trip q; told(meet,q); q.what=What::Meet; q.aDay=meets; q.stays=sit; q.old=.35; for (int h=0;h<kHours;++h) q.leave[std::size_t(h)]=s.awake[std::size_t(h)]*(1-o.work[std::size_t(h)])*s.awake[std::size_t((h+1)%24)]*dmath::exp(-3*hard(s,h)); even(q.leave); for (int h=0;h<kHours;++h) q.home[std::size_t((h+int(std::ceil(sit)))%kHours)]=q.leave[std::size_t(h)]; add(q); } }
    { Trip q; q.what=What::Kin; q.ru="навестить своих"; q.en="to see kin and friends"; q.aDay=kGuess.kin/365; q.stays=kGuess.kinH; q.share=1; q.young=.3; q.old=.2; for (int h=0;h<kHours;++h) q.leave[std::size_t(h)]=s.awake[std::size_t(h)]*(1-.95*o.work[std::size_t(h)])*s.awake[std::size_t((h+2)%24)]*dmath::exp(-2*hard(s,h)); even(q.leave); q.home.fill(0); for (int h=0;h<kHours;++h) { q.home[std::size_t((h+1)%kHours)]+=.5*q.leave[std::size_t(h)]; q.home[std::size_t((h+2)%kHours)]+=.5*q.leave[std::size_t(h)]; } add(q); }
    // What comes from beyond the edge: food that is not carried home by who grew it, fuel, trade, what is built; and what leaves again. On whatever carries a ton the cheapest here.
    double own2=0; for (const auto& q:o.all) if (q.what==What::Field) own2=q.aDay*q.backKg*365; double trade=0; for (const auto& d:p.needs) trade+=d.tradeKg; const double in=std::max(0.,foodKg-own2)+(own ? 0 : std::min(fuelKg,fuelKg*2/hand))+trade+kGuess.build*1000*std::sqrt(hand)*.5, out=kGuess.leaves*(foodKg+fuelKg);
    auto r=carriage::routes(t.then)[0]; r.km=std::max(.05,townM/1000); r.tons=std::max(1.,(in+out)*t.people/1000); { const double w2=.42*streetM; r.mostKg=std::max(load*2,w2*w2*w2*2.2*.9*400); } r.fast=std::sqrt(2*.3*std::max(t.place.gravity,.5)*2*streetM); r.net=std::max(1.,t.people*t.landM2/kGuess.apart/1000/r.km); const auto by=carriage::ways(t.then,frame,r); const bool any=!by.empty() && by[0].no==weigh::No::None && by[0].loadKg>0;
    o.cartKg=any ? by[0].loadKg : load; o.cartMps=any ? std::max(by[0].mps,.2) : b.walkMps; if (any) { o.carrier=by[0]; o.crew=int(std::ceil(by[0].crew-1e-9)); } const bool back=!any || by[0].bear==carriage::Bear::Back;
    const auto haul=[&](What what, const char* ru, const char* en, double kg, bool toTown) { Trip q; q.what=what; q.go=back ? (b.flies ? Go::Wing : Go::Foot) : Go::Cart; q.ru=ru; q.en=en; q.aDay=kg/365/std::max(back ? load : o.cartKg*.7,1e-6); (toTown ? q.thereKg : q.backKg)=back ? load : o.cartKg*.7; q.stays=.3; q.share=0; q.paceMps=back ? b.walkMps : o.cartMps; whenever(s,Hours{},q.stays,q.leave,q.home); if (q.aDay>1e-7) o.all.push_back(q); };      // from the edge to the stores: thereKg goes in
    haul(What::Haul,"подвезти еду, топливо и товар","to bring food, fuel and goods",in,true); haul(What::Leave,"вывезти золу и навоз","to take ash and dung away",out,false);
    for (const auto& q:o.all) o.onWayH+=q.aDay*2*(q.edge() ? townM : workplace::farM(std::max(q.share,2.),t.landM2))/std::max(q.go==Go::Ride ? t.rideMps : q.paceMps,.05)/3600; return o; }

// ---- over the streets of a real town ----------------------------------------------------------------------------------------------------------------------

struct Net {
    struct Node { double x=0, y=0, heads=0; }; struct Edge { int a=0, b=0; double m=0, wide=3; bool wheels=true; };      // heads: who live at this end; wheels: a carrier gets through
    struct Goal { int node=0; int trip=0; double draws=1; };      // where trip `trip` of the day is met, and how much against the others
    std::vector<Node> nodes; std::vector<Edge> edges; std::vector<Goal> goals; std::vector<int> rim;      // rim: nodes from which one leaves the town
};
/// The ways of one trip to one goal, or to the nearest of many: from node i one goes along edge next[i], -1: this is it or nobody gets there; out[i]: ways that begin there in a day.
struct Stream { int trip=0, goal=-1; std::vector<std::int32_t> next; std::vector<float> seconds, out; double all=0; };
struct Walked { std::vector<Stream> streams; std::vector<float> feet, wheels, kg; double onWayH=0, lost=0; };      // feet, wheels: a day, both ways, by edge; kg: goods a day; onWayH: hours a day a head is on these ways; lost: ways a day that lead nowhere

namespace detail {
struct Star { std::vector<int> from, edge; };      // the edges at each node, one after the other
inline Star star(const Net& n) { Star s; s.from.assign(n.nodes.size()+1,0); for (const auto& e:n.edges) { ++s.from[std::size_t(e.a)+1]; ++s.from[std::size_t(e.b)+1]; } for (std::size_t i=1;i<s.from.size();++i) s.from[i]+=s.from[i-1]; s.edge.resize(n.edges.size()*2); auto at=s.from; for (std::size_t k=0;k<n.edges.size();++k) { s.edge[std::size_t(at[std::size_t(n.edges[k].a)]++)]=int(k); s.edge[std::size_t(at[std::size_t(n.edges[k].b)]++)]=int(k); } return s; }
/// From everywhere to the nearest of `to`. order: nodes as they were reached.
inline void reach(const Net& n, const Star& s, const std::vector<int>& to, double mps, bool wheels, std::vector<std::int32_t>& next, std::vector<float>& sec, std::vector<int>& order) {
    using Q=std::pair<float,int>; std::priority_queue<Q,std::vector<Q>,std::greater<>> open; next.assign(n.nodes.size(),-1); sec.assign(n.nodes.size(),1e30f); order.clear(); for (int g:to) { sec[std::size_t(g)]=0; open.push({0.f,g}); }
    while (!open.empty()) { const auto [d,i]=open.top(); open.pop(); if (d>sec[std::size_t(i)]) continue; order.push_back(i); for (int k=s.from[std::size_t(i)];k<s.from[std::size_t(i)+1];++k) { const int e=s.edge[std::size_t(k)]; const auto& q=n.edges[std::size_t(e)]; const int j=q.a==i ? q.b : q.a; const float v=d+float(q.m/mps*(wheels && !q.wheels ? 6 : 1)); if (v<sec[std::size_t(j)]) { sec[std::size_t(j)]=v; next[std::size_t(j)]=e; open.push({v,j}); } } } }
}
/// Everybody goes the quickest way; among a few places of the same use each chooses by how far they are, among many the nearest. Carriers go from the edge to where things are kept (goals of a Fetch), or to every house.
inline Walked walked(const Net& n, const Day& d, double heads=0) {
    using namespace detail; Walked o; const auto N=n.nodes.size(); if (!N) return o; const auto s=star(n); o.feet.assign(n.edges.size(),0); o.wheels=o.kg=o.feet; double people=0; for (const auto& q:n.nodes) people+=q.heads; if (heads<=0) heads=people; if (people<=0) return o; std::vector<int> order; std::vector<float> sum;
    std::vector<int> stores; for (const auto& g:n.goals) if (g.trip>=0 && std::size_t(g.trip)<d.all.size() && d.all[std::size_t(g.trip)].what==What::Fetch) stores.push_back(g.node); std::vector<int> kin; if (N>2) { double run=0, step=people/6, at=step/2; for (std::size_t i=0;i<N;++i) { run+=n.nodes[i].heads; while (run>at && kin.size()<6) { kin.push_back(int(i)); at+=step; } } }
    for (std::size_t k=0;k<d.all.size();++k) { const auto& t=d.all[k]; const bool cart=t.go==Go::Cart, haul=t.what==What::Haul || t.what==What::Leave; const double pace=std::max(t.go==Go::Ride ? t.paceMps*3 : t.paceMps,.05); std::vector<std::pair<int,double>> to; if (haul || t.edge()) for (int r:n.rim) to.push_back({r,1.}); else if (t.what==What::Kin) for (int r:kin) to.push_back({r,1.}); else for (const auto& g:n.goals) if (g.trip==int(k)) to.push_back({g.node,g.draws}); if (to.empty()) { o.lost+=t.aDay*heads; continue; }
        std::vector<Stream> all; const bool few=to.size()<=12 && !t.edge() && !haul; const auto one=[&](std::vector<int> goals, int goal) { Stream q; q.trip=int(k); q.goal=goal; reach(n,s,goals,pace,cart,q.next,q.seconds,order); all.push_back(std::move(q)); }; if (few) for (const auto& g:to) one({g.first},g.first); else { std::vector<int> g; for (const auto& q:to) g.push_back(q.first); one(g,-1); }
        for (auto& q:all) q.out.assign(N,0); const double each=t.aDay*heads/people; double brought=0; if (haul && !stores.empty()) brought=t.aDay*heads/double(stores.size());
        for (std::size_t i=0;i<N;++i) { double gives=brought>0 ? 0 : n.nodes[i].heads*each; if (gives<=0) continue; double sumW=0; std::array<double,12> w{}; for (std::size_t a=0;a<all.size();++a) if (all[a].seconds[i]<1e29f) sumW+=w[a]=few ? to[a].second*dmath::exp(-2*double(all[a].seconds[i])/kGuess.choiceS) : 1; if (sumW<=0) { double best=1e30; int near=-1; for (std::size_t a=0;a<all.size();++a) if (all[a].seconds[i]<best) { best=all[a].seconds[i]; near=int(a); } if (near<0) { o.lost+=gives; continue; } w[std::size_t(near)]=sumW=1; } for (std::size_t a=0;a<all.size();++a) all[a].out[i]=float(gives*w[a]/sumW); }
        if (brought>0) for (int g:stores) if (all[0].seconds[std::size_t(g)]<1e29f) all[0].out[std::size_t(g)]+=float(brought); else o.lost+=brought;
        for (auto& q:all) { order.clear(); for (std::size_t i=0;i<N;++i) if (q.seconds[i]<1e29f) order.push_back(int(i)); std::sort(order.begin(),order.end(),[&](int a, int b) { return q.seconds[std::size_t(a)]>q.seconds[std::size_t(b)] || (q.seconds[std::size_t(a)]==q.seconds[std::size_t(b)] && a<b); }); sum=q.out; auto& on=cart ? o.wheels : o.feet;
            for (int i:order) { const auto at=std::size_t(i); q.all+=q.out[at]; o.onWayH+=q.out[at]*2*q.seconds[at]/3600; const int e=q.next[at]; if (e<0) continue; const auto& g=n.edges[std::size_t(e)]; on[std::size_t(e)]+=2*sum[at]; o.kg[std::size_t(e)]+=float(sum[at]*(t.thereKg+t.backKg)); sum[std::size_t(g.a==i ? g.b : g.a)]+=sum[at]; } o.streams.push_back(std::move(q)); } }
    o.onWayH/=heads; return o; }

// ---- what is left of it on the ground -----------------------------------------------------------------------------------------------------------------------

// GIVEN(trod): two hundred passes of a body of 65 kg in our gravity along one line take away half of what grows there (trampling trials in meadows and heaths: 75 to 700, Cole and Bayfield 1993, from memory); what is left alone for a year has grown again where things grow well, later where they do not.
// GIVEN(trod-room): one who walks wants a metre and a half of way for a metre of shoulders, and never keeps to one line: he strays by a quarter of a metre, and by half of what the crowd of the busiest hour needs.
struct Trod { double bare=0, wide=0, strays=0; };      // bare: 0..1 in the middle of the line; wide: metres within which more than half is gone; strays: metres, of a bell
inline Trod trod(double passesADay, const shelter::Body& b, double gravity, double grow, double busiest=.12) {
    Trod o; if (passesADay<=0) return o; const double perM=busiest*passesADay/3600/std::max(b.walkMps,.05), need=perM*b.wideM*3*1.5*b.heightM; o.strays=.25*b.heightM/1.7+.5*need; const double line=.45*b.heightM/1.7, foot=200*dmath::pow(65/std::max(b.kg,.01),1/3.)*9.81/std::max(gravity,.2), a=passesADay*365/std::max(grow,.03)*line/(o.strays*2.5066)/foot; o.bare=a/(1+a); if (a>1) o.wide=2*o.strays*std::sqrt(2*dmath::log(a)); return o; }
} // namespace aiverse::genesis::trips
