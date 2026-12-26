#pragma once
// GENESIS, what stands on the ground of a town that belongs to no single house. Nobody puts a well, a market or a heap there: people go for water, swap what they made, work where a roof does not pay, let
// stuff lie until it is used and throw away what is left. Each is reckoned in hours a year, how many there are, how large and how far apart; what does not pay is not there (docs/street.md).
//
//   const auto who=things::people(site);                       // src/Things.h
//   street::Crowd c; c.people=400;                             // how many live there, how close, what comes from beyond, what is worked at under the sky (Purpose.h)
//   const auto all=street::street(who,c,seed);                 // all[i]: how many of it, for how many each, where it wants to stand, and the pieces of one of them round 0,0
//   const auto up=street::raised(all[i],who,seed);             // src/StreetCast.h: poles, sheets and a skin, as a house is written
//   street::told(all[i],true), street::because(all[i],true)
//
//   water      a shaft pays when the ways it saves are worth more than the digging; more of them until the next one saves too little; what lifts the water follows from the depth
//   to swap    who grows food brings it to those who do not, as much as he can carry; too few of them come together only every so many days, so that there is a choice; a table where stooping costs more than it does, a roof where weather does
//   to work    whatever Purpose.h leaves under the sky stands on its own ground with what it takes and what it leaves
//   to wait    stuff for the houses that are built anew each year lies until it is dry and until its turn
//   by a fire  whoever has only a wick sits with others round one fire, as many as find room where it does not burn them; with good lamps nobody does
//   to rot     ash, peel and chips: a heap so near that the way to it and the smell of it cost least together; where they plant, what rots goes to the fields
//   the dead   the earth that a body and a loosened pit take up stands over it; where the ground kept for them is less than they need, they lie over each other in walls, as high as one can lift them
//   trodden    round each of them no plant comes up as far as so many feet a year reach
// Rough: one mean year, one size of town. What is guessed is marked GIVEN and stands in docs/given.md. No engine, no files. The same numbers give the same street.
#include "Yard.h"

namespace aiverse::genesis::street {
using fabric::Kind; using hollows::Moves; using things::People; using shelter::kPi; using yard::detail::cube;

enum class What : std::uint8_t { Shaft, Swap, Work, Stack, Heap, Grave, Fire, count };
/// Where it wants to stand. Middle: where most ways meet; Among: spread evenly between the houses; Work: beside those who use it; Rim: past the last house; Dead: on the ground kept for the dead (Lay.h).
enum class Where : std::uint8_t { Middle, Among, Work, Rim, Dead };
/// What is worked at under the sky (purpose::Duty of a building without a roof): hours a year for all, how many at once, kilograms that go in.
struct Job { double hours=0, kg=0; int crew=1; };
/// Those who live side by side. landM2: ground for a head, ways and all; houseM2: floor of a house; lost: share of the work the weather spoils in the open; kinds: of things from beyond; net: water and heat come by pipe; doorM: how wide a way they need between two rows.
struct Crowd { double people=100, household=4, landM2=80, houseM2=40, lost=.25, kinds=0; bool net=false; std::vector<Job> open; };
/// One piece. Ring: a wall round a hole, l across; Bar: two posts and a beam over it; Table: l by w, on `many` legs or, with none, whole down to the ground or a mat; Roof: on `many` posts as thick as `up`; Logs, Mound: what lies there; Pot: a vessel; Grave: earth over one who lies there; Wall: l by w and h high, from half a metre under the ground, with `many` rows of places in it; Blaze: `many` billets that lean on each other, h high.
enum class Look : std::uint8_t { Ring, Bar, Table, Roof, Logs, Mound, Pot, Grave, Wall, Blaze };
struct Piece { Look look=Look::Table; Kind frame=Kind::Timber, skin=Kind::Timber; double l=1, w=1, h=1, thick=.03, up=0; int many=1; double x=0, y=0, yaw=0; };
struct Group { What what=What::Shaft; Where where=Where::Among; int count=1; double each=1, roundM=1, everyDays=1, trodM=0, hours=0, saves=0; std::array<double,4> tell{}; std::vector<Piece> all; };      // each: how many use one; roundM: of the circle it fills; everyDays: 1: day by day; trodM: so far out nothing grows; hours: a year for all of them; saves: what is left of the gain after them

namespace detail {
using things::detail::Shop; using things::detail::dense; using things::detail::leg; using yard::detail::post; using yard::detail::roof; using yard::detail::wears;
/// How far it is to the nearest of so many, spread evenly.
inline double farM(const Crowd& c, double n) { return .38*std::sqrt(c.people*c.landM2/std::max(n,1.)); }
/// Hours of bare hands to go there and back once.
inline double trip(const People& p, double m) { return 2*m/std::max(.1,p.at.body.walkMps)/3600*p.at.time.hand; }
// GIVEN(street-trod): where more than 300 feet a year step on a metre of good ground nothing comes up; on poor ground fewer do it; past three metres they go by ways. To come from the plants of the place.
inline double trod(const People& p, double comes, double round) { return round+std::clamp(comes/(2*kPi*300*std::max(.1,p.at.place.grow)),.3,3.); }
/// Work of a body, watts, over hours.
inline double force(const People& p) { return 75*dmath::pow(p.kg/65,.75); }
}

/// How deep they have to dig for water.
// GIVEN(street-water): where nobody has said, the ground rises ten metres for each km from the stream, water stands half as high under it, and lower where it seldom rains.
inline double depthM(const People& p) { const auto& P=p.at.place; if (P.waterM>=0) return std::max(1.,P.waterM); const double km=P.waterKm>=0 ? P.waterKm : .25*900/std::max(60.,P.rainMm); return 1.5+5*std::min(km,6.)+6*std::max(0.,300/std::max(30.,P.rainMm)-1); }

/// The shafts that pay.
// GIVEN(street-dig): a cubic metre comes out of a narrow hole by rope for twice the work, half again as dear for every five metres of depth; in loose ground it has a wall all the way; one cleans it an hour and a half a year for each metre; a rope over the rim gives a third of the force, over a bar half, over a wheel with a crank seven tenths, and such a wheel is thirty hours of bare hands.
inline Group shafts(const People& p, const Crowd& c) {
    using namespace detail; Group o; o.what=What::Shaft; const auto& t=p.at.time; const auto& P=p.at.place; if (c.net || p.sea || t.stay<1 || P.warmC<-8) return o; const Shop s(p);
    const double km=P.waterKm>=0 ? std::clamp(P.waterKm,.03,8.) : std::clamp(.25*900/std::max(60.,P.rainMm),.05,5.), deep=depthM(p), need=15*dmath::pow(p.kg/65,.75), load=std::max(1.,p.at.body.loadKg*1.2), goes=365*c.people*need/load, wide=std::max(.8,1.5*p.who.wideM+.25);
    // The wall that keeps the earth out goes on as a rim, up to the middle of the body, so that nobody falls in.
    Piece ring; ring.look=Look::Ring; ring.h=std::max(.25,p.limbs.legs==2 ? .45*p.who.highM : .6*std::max(p.limbs.hipM,.4*p.who.highM)); ring.frame=ring.skin=Kind::Rubble; double cheap=1e300; for (Kind k:{Kind::Rubble,Kind::Fired,Kind::Timber,Kind::Cob,Kind::Concrete}) if (s.has(k)) { const double thick=k==Kind::Timber ? .06 : k==Kind::Concrete ? .1 : k==Kind::Fired ? .14 : .28, v=s.year(k,kPi*(wide+thick)*thick*dense(k),wears(p)*(k==Kind::Cob ? 4 : 1),t.patience); if (v<cheap) { cheap=v; ring.frame=ring.skin=k; ring.thick=thick; } } ring.l=ring.w=wide+2*ring.thick;
    const double loose=std::min(deep+1,std::max(P.soilM,1.)), hard=deep+1-loose, dug=kPi/4*(wide+.4)*(wide+.4)*(loose*t.digSoil+hard*t.digRock)*(1+.1*deep)*2, keep=std::clamp(t.stay,1.,40.), year=dug/std::min(keep,std::max(2*t.patience,2.))+1.5*deep*t.byHand(.3)+cheap*(loose+ring.h)*(ring.skin==Kind::Cob ? 3 : 1)/wears(p);
    // What lifts it: J=m g h over the force and what of it gets to the water.
    const double lift=need*c.people*365*p.g*deep/3600/force(p)*t.hand; int how=0; const auto lifts=[&](double n) { double best=lift/.33; how=0; if (lift/.5+n*4*t.byHand(.6)<best) { best=lift/.5+n*4*t.byHand(.6); how=1; } if (lift/.7+n*30*t.byHand(.6)/8<best) { best=lift/.7+n*30*t.byHand(.6)/8; how=2; } return best; };
    const double bare=goes*trip(p,km*1000), busy=need*c.people*365*p.g*deep/3600/force(p)/.5/(365*10); double least=bare; for (int n=std::max(1,int(std::ceil(busy)));n<=400;n=std::max(n+1,int(n*1.12))) { const double sum=goes*trip(p,farM(c,n))+n*year+lifts(n); if (sum<least) { least=sum; o.count=n; } else if (sum>1.5*least && least<bare) break; } if (least>=bare*.95) { o.count=0; return o; }
    (void)lifts(o.count); o.hours=o.count*year; o.saves=bare-least; o.each=c.people/o.count; o.where=o.count>1 ? Where::Among : Where::Middle; o.tell={deep,km,farM(c,o.count),double(how)};
    o.all.push_back(ring); const Kind stick=post(s); if (how>0 && stick!=Kind::count) { Piece bar; bar.look=Look::Bar; bar.frame=bar.skin=stick; bar.l=ring.l+.25; bar.h=std::max(ring.h+.45,std::min(.95*p.who.highM,ring.h+.9*p.limbs.armM)); bar.up=leg(stick,(load*2+.5*p.kg)*p.g/2,bar.h)+.015; bar.thick=how==2 ? .12 : .05; bar.many=how; o.all.push_back(bar); }
    o.roundM=std::max(ring.l*.5,.6)+1.3*p.who.wideM; o.trodM=trod(p,2*goes/o.count,o.roundM); return o;
}

/// Where they swap what they made.
// GIVEN(street-swap): food comes to town half as heavy again as it is when dry; who brings it stays the day, and brings two loads of his back unless wheels or beasts bring more; things from beyond take a quarter of an hour of swapping for each kind four times a year and house. Fewer than a hundred and fifty know without a market what each of them has. Four kinds of sellers at least, or it is not worth the way; more than three with the same thing in one spot gives no more choice.
inline Group swaps(const People& p, const Crowd& c, std::uint64_t seed) {
    using namespace detail; Group o; o.what=What::Swap; o.where=Where::Middle; o.count=0; const auto& t=p.at.time; const double houses=c.people/std::max(1.,c.household), idle=std::clamp(1-t.farm,0.,1.), eats=p.at.body.watts*shelter::kYear/14.5e6*1.5, brings=std::max({1.,2*p.at.body.loadKg,t.carryKg}); if (c.people<150) return o;
    // Days of selling in a year, and how many sell at once if they come every day; if they are too few, they come together every so many days.
    const double food=c.people*idle*eats, days=food/brings+houses*4*c.kinds*.25/8, always=days/365, kinds=std::clamp(2+6*idle+.5*c.kinds,4.,12.), every=std::max(1.,std::ceil(kinds/std::max(always,1e-6))); if (every>30) return o; const int spots=std::max(1,int(always/(3*kinds)+.7)), n=int(std::clamp(always*every/spots,kinds,3*kinds)+.5); const double waits=8*365/every*t.hand, goes=houses*365/std::max(3.,every);      // waits: hours at one place in a year
    const Shop s(p); auto plane=things::plane(p,rooms::Does::Fine,1,-1,std::max(1.,waits*.3)); const double H=p.who.highM, deep=std::max(plane.w,.5*p.limbs.armM), long_=std::max(2*p.who.wideM,1.2*p.limbs.armM); auto over=roof(p,s,long_+.3,deep+1.6*p.who.wideM,1.15*H+.1); const double wet=waits*c.lost*.5; const bool covered=!p.sea && over.hours<wet;
    o.count=spots; o.each=c.people/spots; o.everyDays=every; o.hours=(plane.hours+(covered ? over.hours : 0))*n*spots; o.saves=std::max(1.,goes*(kinds-1)*trip(p,farM(c,1))*.5); o.tell={goes,every,double(n),brings};
    // Two rows look at each other, and as many pairs of rows as make it square; between them two can pass who carry something.
    auto dice=seek::dice(seed^0x5c1eull); const double way=std::max(4.5*p.who.wideM,1.4), step=long_+std::max(.35,.9*p.who.wideM), back=deep+1.6*p.who.wideM; int rows=2; while (rows<8 && double(n)/rows*step>1.5*rows*(way+back)) rows+=2; for (int r=0;r<rows;++r) for (int i=0, in=n/rows+(r<n%rows);i<in;++i) { const double pair=(r/2-(rows/2-1)*.5)*(way+2*back+.6), side=r&1 ? 1 : -1, x=(i-(in-1)*.5)*step+(dice.roll()-.5)*.2, y=pair+side*(way+deep)*.5, yaw=(side>0 ? 0 : kPi)+(dice.roll()-.5)*.08;
        Piece q; q.look=Look::Table; q.frame=q.skin=plane.how==things::How::Ground ? (s.has(Kind::Woven) ? Kind::Woven : s.has(Kind::Hide) ? Kind::Hide : Kind::Reed) : plane.frame; q.l=long_; q.w=deep; q.h=plane.how==things::How::Ground ? .02 : std::max(.1,plane.h); q.many=plane.how==things::How::Legs ? 4 : 0; q.thick=q.many ? std::clamp(plane.thick,.015,.08) : q.h; q.x=x; q.y=y; q.yaw=yaw; o.all.push_back(q);
        if (covered) { Piece a; a.look=Look::Roof; a.frame=over.frame; a.skin=over.skin; a.l=over.l; a.w=over.w; a.h=over.h; a.thick=over.thick; a.many=4; a.up=over.up; a.x=x; a.y=y+side*(back-deep)*.5; a.yaw=yaw; o.all.push_back(a); }
        // What he brought, in vessels as large as he can lift; half of it is gone by noon.
        const double kg=std::min(.5*brings,2*p.at.body.loadKg); const int m=std::clamp(int(kg/std::max(.5,.25*p.at.body.loadKg))+1,1,3); const double wideM=std::min({cube(kg/m/500*1.3),.9*q.l/m,.8*q.w}); for (int k=0;k<m;++k) { Piece b; b.look=dice.roll()<.5 ? Look::Pot : Look::Mound; b.frame=b.skin=b.look==Look::Mound ? Kind::Living : s.has(Kind::Fired) ? Kind::Fired : s.has(Kind::Woven) ? Kind::Woven : Kind::Timber; b.l=b.w=wideM; b.h=wideM*(b.look==Look::Mound ? .45 : .8); b.up=q.h; const double u=((k+.5)/m-.5)*q.l; b.x=x+u*dmath::cos(yaw); b.y=y+u*dmath::sin(yaw); b.yaw=dice.roll()*kPi; o.all.push_back(b); } }
    for (const auto& q:o.all) o.roundM=std::max(o.roundM,std::hypot(q.x,q.y)+.5*std::hypot(q.l,q.w));
    o.trodM=trod(p,2*goes/spots,o.roundM);
    return o;
}

/// The heaps: as many as make the way and the smell cheapest together.
// GIVEN(street-waste): six hundredths of what they eat is left as peel and bone, dry; ash as in Yard.h; three tenths of the stuff that is worked falls off. What rots is halved in seven months at fifteen degrees where it is wet, twice as fast for every ten degrees more; where they plant, as much of it as they plant goes to the fields. Half a heap of dry litter weighs 350 kg a cubic metre, ash and stone 900.
// GIVEN(street-smell): one that lies among the houses costs each of the thirty nearest four hours a year in flies and sickness; past the rim nobody.
inline Group heaps(const People& p, const Crowd& c, double chips) {
    using namespace detail; Group o; o.what=What::Heap; const auto& t=p.at.time; const auto& P=p.at.place; const double eats=p.at.body.watts*shelter::kYear/14.5e6, peel=.06*eats*c.people, fire=p.fire && !c.net ? things::fire(p).tell[3]/16*.012*c.people/std::max(1,p.life.heads)*1.6 : 0, half=.6*dmath::pow(2.,(15-std::clamp(P.warmC,-20.,45.))/10)*(p.wet<.15 ? 3 : 1), years=std::clamp(t.stay,.2,40.);
    const double rots=(peel+.7*chips)*(1-.9*std::min(1.,t.farm)), lies=rots*half/.69*(1-dmath::exp(-.69*years/half)), stone=(fire*(t.farm>.3 ? .5 : 1)+.05*chips)*years, m3=lies/350+stone/900; o.count=0; o.tell={rots,fire,half,m3}; if (m3<.2) return o;
    const double goes=std::max(52.*c.people/std::max(1.,c.household),(peel+fire+chips)/std::max(1.,p.at.body.loadKg)), near=std::min(30.,c.people); double least=goes*trip(p,.75*std::sqrt(c.people*c.landM2/kPi)+20); o.where=Where::Rim; o.count=std::max(1,int(std::sqrt(c.people/150)+.5)); for (int n=1;n<=300;n=std::max(n+1,int(n*1.15))) { const double sum=goes*trip(p,farM(c,n))+n*near*4*t.hand; if (sum<least) { least=sum; o.where=Where::Among; o.count=n; } }
    // It is thrown as high as an arm throws and lies at the slope at which it slides; where more comes there are more of them.
    const double most=.75*p.who.highM+.2; double one=m3/o.count, r=cube(3*one/(kPi*.55)), h=.55*r; if (h>most) { const double full=kPi/3*most*most*most/(.55*.55); if (one>3*full) { o.count=int(std::ceil(m3/(3*full))); one=m3/o.count; } h=most; r=std::sqrt(one/(kPi*h)*2.2); } Piece q; q.look=Look::Mound; q.frame=q.skin=lies/350>stone/900 ? Kind::Turf : Kind::Cob; q.l=2*r; q.w=2*r*.8; q.h=h; o.all.push_back(q); o.each=c.people/o.count; o.hours=least; o.saves=1; o.roundM=r; o.trodM=trod(p,2*goes/o.count,r); return o;
}

/// What lies and waits: stuff for the houses that are built anew.
// GIVEN(street-build): a square metre of floor has 150 kg of walls and roof in it and is built anew when its stuff is worn out; half of it is stuff that the rain does not hurt and that has to dry or to be cut: it waits a year for each five centimetres of its thickness, others three months.
inline Group stacks(const People& p, const Crowd& c, double& kg) {
    using namespace detail; Group o; o.what=What::Stack; o.where=Where::Among; o.count=0; kg=0; const auto& t=p.at.time; if (p.sea || t.stay<2) return o; const Shop s(p); Kind k=post(s); if (k!=Kind::Timber) k=s.has(Kind::Rubble) ? Kind::Rubble : s.has(Kind::Cob) ? Kind::Cob : k; if (k==Kind::count) return o;
    const double floor=c.houseM2*c.people/std::max(1.,c.household), lasts=std::clamp(s.lasts[std::size_t(k)],8.,80.); kg=.5*floor*150/lasts; const double waits=k==Kind::Timber ? 1.5 : .25, m3=kg*waits/dense(k)/.6; if (m3<.3) return o; const double H=p.who.highM, high=std::min(1.6,.6*H), wide=std::max(.4,1.1*p.limbs.armM), one=std::clamp(m3,.3,high*2.2*wide*4); o.count=std::max(1,int(m3/one+.5)); o.each=c.people/o.count; o.tell={kg,waits*12,m3,lasts};
    Piece q; q.frame=q.skin=k; if (k==Kind::Timber) { q.look=Look::Logs; const double each=m3/o.count; q.w=2.2*wide; q.h=std::min(high,std::sqrt(each/q.w/1.6)); q.l=each/(q.w*q.h); } else { q.look=Look::Mound; const double r=cube(3*m3/o.count/(kPi*.6)); q.l=q.w=2*r; q.h=.6*r; if (q.h>high) { q.h=high; q.l=q.w=2*std::sqrt(m3/o.count*2.2/(kPi*high)); } } o.all.push_back(q);
    o.hours=kg/std::max(1.,p.at.body.loadKg)*.1*t.hand; o.saves=1; o.roundM=.5*std::hypot(q.l,q.w); o.trodM=trod(p,2*kg/std::max(1.,p.at.body.loadKg)/o.count,o.roundM); return o;
}

/// What is worked at under the sky, with what goes in on one side and what falls off on the other.
inline Group works(const People& p, const Crowd& c, const Job& j) {
    using namespace detail; Group o; o.what=What::Work; o.where=Where::Work; if (j.hours<=0) { o.count=0; return o; } const int crew=std::max(1,j.crew); o.count=std::max(1,int(std::ceil(j.hours/(crew*2400)))); o.each=c.people/o.count; const auto a=things::plane(p,rooms::Does::Make,crew,-1,std::max(1.,j.hours/o.count*p.at.time.hand)); o.hours=a.hours*o.count; o.saves=std::max(1.,a.saves*o.count); o.tell={j.hours,double(crew),j.kg,0};
    Piece q; q.look=Look::Table; q.frame=q.skin=a.how==things::How::Ground ? Kind::Rubble : a.frame; q.l=std::max(.15,a.l); q.w=std::max(.15,a.w); q.h=a.how==things::How::Ground ? .08 : std::max(.08,a.h); q.many=0; q.thick=q.h; o.all.push_back(q); const double stand=1.5*p.who.wideM+.5*p.limbs.armM+.5*std::max(q.l,q.w), kg=j.kg/o.count/12;
    if (kg>5) { for (int i:{0,1}) { Piece m; m.look=i ? Look::Mound : Look::Logs; const double V=(i ? .3*kg/350 : kg/dense(Kind::Timber)/.6); const bool wood=Shop(p).has(Kind::Timber); if (!i && !wood) m.look=Look::Mound; m.frame=m.skin=i ? Kind::Thatch : wood ? Kind::Timber : Kind::Rubble; if (m.look==Look::Mound) { const double r=std::min(1.5,cube(3*V/(kPi*.5))); m.l=m.w=2*r; m.h=.5*r; } else { m.w=std::min(2.,1.6*p.limbs.armM); m.h=std::min(.5*p.who.highM,std::sqrt(V/m.w)); m.l=std::clamp(V/(m.w*m.h),.2,4.); } m.x=(i ? -1 : 1)*(stand+.5*std::hypot(m.l,m.w)); m.yaw=kPi*.5; o.all.push_back(m); } }
    for (const auto& b:o.all) o.roundM=std::max(o.roundM,std::hypot(b.x,b.y)+.5*std::hypot(b.l,b.w)); 
    o.roundM=std::max(o.roundM,stand); o.trodM=trod(p,j.hours/o.count*20,.5*stand); return o;
}

/// Fires for the evening. One that is seen and felt from where it does not burn has room for so many round it, and they burn no wick at home.
// GIVEN(street-evening): a wick eats eighty watts and burns twelve hundred hours a year, as in Things.h (wicks), in dry and mild evenings nobody needs it; a wood fire gives a sixth of a lumen a watt and three tenths of its heat go out as rays; six watts a square metre of skin for each degree under eighteen; nearer than half a body to the flame nobody sits; two rows.
inline Group fires(const People& p, const Crowd& c) {
    using namespace detail; Group o; o.what=What::Fire; o.where=Where::Among; o.count=0; const auto& t=p.at.time; const auto& P=p.at.place; if (!p.fire || p.sea || c.net || !p.who.eyes || p.at.eyes<=0 || t.fuelHours>=shelter::kNone) return o;
    const double dry=1-std::min(.8,P.rainMm/8/365), warm=P.warmC-.5*P.dayC, mild=cells::ramp(-5,12,warm+.5*P.seasonC), T=1200*dry*mild, lux=rooms::kDoing[std::size_t(rooms::Does::Rest)].lux/p.at.eyes, wick=t.lumen>0 ? 100/t.lumen*t.fuelHours : 80*t.foodHours*.5, side=1.3*p.who.wideM, low=.5*p.who.highM+.3; double most=0, W=0, R=0; if (T<30) return o;
    const auto burns=[&](double n, double& r) { r=std::max(low,n*side/(4*kPi)); return std::max({4*kPi*r*r*lux/2/.16,4*kPi*r*r*std::clamp(6*(18-warm),0.,300.)/.3*.5,300.}); };
    for (int n=std::max(2,int(c.household*2));n<=std::min(200.,c.people);n=std::max(n+1,int(n*1.1))) { double r; const double w=burns(n,r), one=T*3600/1e6*(n/std::max(1.,c.household)*wick-w*t.fuelHours)-6*t.byHand(.3), all=one*c.people/n; if (all>most) { most=all; W=w; R=r; o.each=n; } } if (most<=0) return o;
    o.count=std::max(1,int(c.people/o.each+.5)); o.saves=most; o.hours=o.count*T*3600/1e6*W*t.fuelHours; const double d=std::clamp(.12*dmath::pow(W/1000,.4),.12,2.), high=std::clamp(things::flame(W,d,p.g,P.airDense,P.oxygen),.1,4.); o.tell={W,R,T,high}; o.roundM=R+1.1*side*2; o.trodM=trod(p,2*o.each*T/3,o.roundM);
    Piece ash; ash.look=Look::Mound; ash.frame=ash.skin=Kind::Cob; ash.l=ash.w=1.6*d+.2; ash.h=.06+.05*d; o.all.push_back(ash); Piece wood; wood.look=Look::Blaze; wood.frame=wood.skin=Shop(p).has(Kind::Timber) ? Kind::Timber : Kind::Reed; wood.l=wood.w=1.1*d+.1; wood.h=.45*high+.08; wood.many=5; wood.thick=.05+.04*d; o.all.push_back(wood);
    if (Shop(p).has(Kind::Rubble)) { Piece ring; ring.look=Look::Ring; ring.frame=ring.skin=Kind::Rubble; ring.thick=.12+.05*d; ring.l=ring.w=2*(.8*d+.15)+2*ring.thick; ring.h=.12+.05*d; o.all.push_back(ring); } return o;
}

/// Where the dead lie, a square of side metres of it. Ground for them is what a town keeps (lay-graves in Lay.h).
// GIVEN(street-dead): one of a hundred dies in a year and is left in peace thirty years; a pit as deep as half a body and half a metre; loosened earth takes a quarter more room and never quite settles; between two rows one walks.
inline Group graves(const People& p, const Crowd& c, std::uint64_t seed, double side=20) {
    using namespace detail; Group o; o.what=What::Grave; o.where=Where::Dead; o.count=0; const auto& t=p.at.time; if (p.sea || t.stay<10) return o; const Shop s(p); const double H=p.who.highM, B=std::max(.3,p.who.wideM), lie=std::max(H,p.who.longM)+.3, wide=B+.35, way=1.3*B+.2, dead=.3, has=std::min(1.5,.1*c.landM2), needs=dead*lie*(wide+.25)*(1+way/(2*lie)), over=needs/std::max(has,1e-3); auto dice=seek::dice(seed^0xdeadull);
    Kind stone=Kind::count; double cheap=1e300; for (Kind k:{Kind::Rubble,Kind::Fired,Kind::Concrete,Kind::Cob}) if (s.has(k)) if (const double v=s.year(k,.3*dense(k),1,t.patience)*(k==Kind::Cob ? 4 : 1);v<cheap) { cheap=v; stone=k; } double lies=0;
    if (over<=1.6 || stone==Kind::count) { const double pit=lie*wide*(.5*H*.6+.5), up=(p.kg/1000+.12*pit)/(lie*wide)*1.6; for (double y=-side/2+lie/2;y+lie/2<=side/2+.01;y+=lie+way) for (double x=-side/2+wide;x+wide*.5<=side/2;x+=wide+.35) { ++lies; if (dice.roll()<.12) continue; Piece q; q.look=Look::Grave; q.frame=q.skin=Kind::Turf; q.l=wide*(.9+.2*dice.roll()); q.w=lie*(.9+.15*dice.roll()); q.h=up*(.6+.8*dice.roll()); q.x=x; q.y=y; q.yaw=(dice.roll()-.5)*.12; o.all.push_back(q); if (stone!=Kind::count && stone!=Kind::Cob && dice.roll()<.7) { Piece m; m.look=Look::Wall; m.many=0; m.frame=m.skin=stone; m.l=.6*wide; m.w=.12; m.h=(.25+.35*dice.roll())*H*.6; m.x=x; m.y=y+lie*.5; m.yaw=(dice.roll()-.5)*.16; o.all.push_back(m); } } }
    // In walls they lie with the head inwards, two deep, one row over the other as high as arms bring them.
    else { const double one=B+.3, reach=H+.5*p.limbs.armM; const int rows=std::clamp(int(std::ceil(over*.75)),2,std::max(2,int(reach/one))); const double thick=2*lie; for (double y=-side/2+thick/2;y+thick/2<=side/2+.01;y+=thick+2*way) for (int k=0;k<4;++k) { const double l=side/4-(k==1 ? way+.4 : .02); Piece q; q.look=Look::Wall; q.frame=q.skin=stone; q.l=l; q.w=thick; q.h=std::max(1,rows-(dice.roll()<.25))*one+.12; q.many=int(q.h/one); q.x=-side/2+(k+.5)*side/4; q.y=y; o.all.push_back(q); lies+=2*q.many*std::floor(l/one); } }
    o.each=std::max(1.,lies/dead); o.count=std::max(1,int(c.people/o.each+.5)); o.hours=c.people*.01*8; o.saves=1; o.roundM=side*.5; o.tell={over,lies,double(o.all.empty() ? 0 : o.all.back().many),has}; return o;
}

/// All of it. Who hangs in the air or goes on in a season leaves nothing on the ground.
inline std::vector<Group> street(const People& p, const Crowd& c, std::uint64_t seed) {
    std::vector<Group> o; if (p.who.moves==Moves::Floats || p.at.time.stay<.3 || c.people<2) return o; const auto add=[&](Group g) { if (g.count>0 && !g.all.empty()) o.push_back(std::move(g)); }; add(shafts(p,c)); add(swaps(p,c,seed)); add(fires(p,c)); double chips=0; auto s=stacks(p,c,chips); add(std::move(s)); chips*=.3; for (const auto& j:c.open) { add(works(p,c,j)); chips+=.3*j.kg; } add(heaps(p,c,chips)); if (c.people>=80) add(graves(p,c,seed)); return o;
}

inline std::string told(const Group& g, bool ru=false) {
    static constexpr const char* en[]{"a shaft down to the water","where they swap what they made","work under the sky","stuff that waits for its house","what is left over","where the dead lie","a fire for many"}; static constexpr const char* rs[]{"шахта до воды","где меняются сделанным","работа под небом","материал ждёт стройки","то, что осталось","где лежат мёртвые","общий огонь на вечер"}; char b[200]; std::snprintf(b,sizeof b,ru ? "%s: %d, каждая на %.0f жителей, круг %.1f м" : "%s: %d, each for %.0f, a circle of %.1f m",(ru ? rs : en)[std::size_t(g.what)],g.count,g.each,g.roundM); return b;
}
inline std::string because(const Group& g, bool ru=false) {
    char b[320]; const auto& t=g.tell; b[0]=0; switch (g.what) {
        case What::Shaft: { static constexpr const char* re[]{"верёвкой через край","верёвкой через перекладину","воротом с ручкой"}; static constexpr const char* ee[]{"by rope over the rim","by rope over a bar","by a wheel with a crank"}; const int k=std::clamp(int(t[3]),0,2); std::snprintf(b,sizeof b,ru ? "до воды %.0f м вниз или %.1f км пешком; до ближайшей %.0f м, поднимают %s" : "water is %.0f m down or %.1f km away; %.0f m to the nearest, lifted %s",t[0],t[1],t[2],(ru ? re : ee)[k]); break; }
        case What::Swap: std::snprintf(b,sizeof b,ru ? "%.0f походов в год, продавцов сразу %.0f, раз в %.0f дн., каждый привозит %.0f кг" : "%.0f goings a year, %.0f who sell at once, every %.0f days, each brings %.0f kg",t[0],t[2],t[1],t[3]); break;
        case What::Work: std::snprintf(b,sizeof b,ru ? "%.0f ч в год, вместе %.0f, крыша не окупается" : "%.0f hours a year, %.0f together, a roof does not pay",t[0],t[1]); break;
        case What::Stack: std::snprintf(b,sizeof b,ru ? "%.0f кг в год на новые дома, лежит %.0f мес., дом служит %.0f лет" : "%.0f kg a year for new houses, lies %.0f months, a house lasts %.0f years",t[0],t[1],t[3]); break;
        case What::Heap: std::snprintf(b,sizeof b,ru ? "%.0f кг в год гниёт за %.1f года наполовину, золы %.0f кг, лежит %.1f м³" : "%.0f kg a year, half of it rotten in %.1f years, %.0f kg of ash, %.1f m3 lie there",t[0],t[2],t[1],t[3]); break;
        case What::Grave: std::snprintf(b,sizeof b,ru ? "земли на мёртвых %.1f м² на жителя, а надо в %.1f раза больше, поэтому лежат в %.0f ряд; здесь %.0f" : "%.1f m2 of ground a head for the dead, they need %.1f times that, so %.0f over each other; %.0f lie here",t[3],t[0],std::max(1.,t[2]),t[1]); break;
        case What::Fire: std::snprintf(b,sizeof b,ru ? "%.1f кВт, сидят в %.1f м от огня, %.0f ч в год; дома не жгут светильников" : "%.1f kW, they sit %.1f m from it, %.0f hours a year; no wick burns at home",t[0]/1000,t[1],t[2]); break;
        default: break; } return b;
}
} // namespace aiverse::genesis::street
