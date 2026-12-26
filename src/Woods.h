#pragma once
// GENESIS, wood and stalks round a settlement: how much grows there, how much of it goes into fires and houses, and how far one has to walk for the next load.
//
// One stand serves for everything. Hearths, ovens and houses cut the nearest first; what is cut grows back in decades, on a planet with little rain or warmth in centuries. So a camp has its
// wood at the door, a village that stays has to walk, and a town on dry land has none: there what burns is dear, and houses come out of something else (Cells.h, stuffs() and judge()).
//
//   auto t=...; woods::settle(t,place,body,{.people=300,.years=60});       // sets how far one goes and what a megajoule costs
//
// Wood is what any planet has that grows, stands and burns; how much, rain and warmth say as measured on the Earth (Lieth 1975, "Miami model"), the light of the star scales it.
// Rough: rings round the houses, flat land, no paths; nobody plants a tree. Marked GIVEN: numbers of the Earth.
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::woods {
using shelter::Body; using shelter::Place; using shelter::Time; using shelter::kPi;
/// Dry kilograms a square metre: wood and stalks that grow in a year, wood of a stand nobody has cut.
struct Growth { double wood=0, stalks=0, old=0; };
inline Growth growth(const Place& p, double light=1) {
    if (p.grow<=0 && p.trees<=0) return {};
    const double warm=3/(1+dmath::exp(1.315-.119*p.warmC)), wet=3*(1-dmath::exp(-.000664*p.rainMm)), all=.55*std::min({warm,wet,3*std::max(light,0.)});       // GIVEN(miami): all but the roots, a little more than half
    const double woody=std::max(p.trees,.08); Growth g; g.wood=.5*all*woody; g.stalks=.6*all*(1-.8*woody); g.old=50*g.wood; return g; }       // half of what a tree makes is leaves; shrubs stand where trees do not; an old stand is the wood of some fifty years
/// The tallest that grows there, m high and m thick at the foot. All who ask how long or thick a piece may be ask here: Hands::stemM for rods of a wattle (Means.h), the trunks and poles of Poles.h.
struct Tallest { double tall=0, foot=0; };
// GIVEN(trees): where nobody says what grows (Place::treeM), a trunk of 26 m at our weight and plenty of rain, a sixtieth as thick; by how fast it grows there.
inline Tallest tallest(const Place& p, double light=1) {
    if (p.treeM>0) return {p.treeM,p.footM>0 ? p.footM : p.treeM/60}; double tall=2*std::clamp(.8*std::sqrt(growth(p,light).old),.05,2.);      // GIVEN(brush): estimate
    if (p.treeM<0 && p.trees>.08) tall=26*(.25+.75*std::clamp((p.rainMm-150)/950,0.,1.))/std::sqrt(std::max(.05,p.gravity/9.81)); return {tall,tall/60}; }
/// Metres of straight stem: half of what stands there. Trees give what one wants; shrubs are as high as what stands of them allows: a kilogram on a square metre is some 0.8 m of brush, dwarf shrubs of cold and dry land reach the knee.
inline double stem(const Place& p, double light=1) { return .5*tallest(p,light).tall; }
/// Metres that a living stem gains across in a year: a centimetre in an oakwood, as rain, warmth and light let it; whoever breeds what grows gets up to three, like the best of planted woods. living: what they know of it (Skill::Living).
inline double thickens(const Place& p, double light=1, double living=0) { const double all=growth(p,light).wood/std::max(p.trees,.08); return all<=0 ? 0 : .01*std::min(all/.31,1.5)/std::max(.05,p.walls[std::size_t(fabric::Kind::Timber)].dense)*std::clamp(1+.25*(living-3),1.,2.); }      // GIVEN(rings): estimate
/// Metres across that a living wall gains in a year. It is watered and fed with cut plants, for its own leaves would not do: a square metre of closed wall a centimetre thicker is five kilograms of wood, and a strip of ground four metres wide under its crown gives a wall three metres high a quarter of that.
/// So neither rain nor light holds it, but warmth, and what breeding has made of it. In every round of choosing they keep the best tenth: of what sets those apart (a quarter from tree to tree) a third is handed on, a seventh a round (breeder's equation, as in Husbandry.h; planted woods gained 10 to 30 in a hundred), and a round is seven years, till a tree shows what it is.
// GIVEN(woods-breeds): a tenth kept, a scatter of a quarter, a third of it handed on, seven years a round, and never more than three times the wild one, as maize, hens and planted poplars came to; by the breeding of the plants of the planet themselves.
inline double grows(const Place& at, double bred) { auto p=at; p.rainMm=3000; return thickens(p,3,0)*std::min(3.,dmath::exp(1.75*.33*.25/7*std::max(0.,bred))); }
// GIVEN(woods-slender): crowded stems stand a hundred times as high as they are thick, so a wall of saplings rises a metre while it gains a centimetre.
inline constexpr double kSlender=100;
/// Sods hold together where the grass is close: some fifty grams a square metre a year at the least.
inline bool sod(const Place& p, double light=1) { return growth(p,light).stalks>.06; }      // GIVEN(sward): estimate
/// Snow and ice to build with: in a cold that lasts as long as they stay. Whoever lives there through a summer above freezing has a puddle.
inline bool snow(const Place& p, const Time& t) { return p.warmC+p.seasonC<0 || (t.stay<.4 && p.warmC<-9); }
/// Who takes it. years: how long they have been and will be there; fire, build: kg a head a year; roomKm2: land that is theirs, the rest is their neighbours'; fields: ha a head without trees; dug: what other fuel costs against wood at the door; stand: share of the woods the land still has (Decline.h); given: kg that came down anyway when the ground for the houses was cleared; keepsKm2: round the houses, of trees nobody fells, for people live on them.
struct Take { double people=100, years=1, fire=525, build=0, straw=0, roomKm2=1e9, fields=0, dug=1e9, stand=1, given=0, keepsKm2=0; };       // GIVEN(hearth): 300 W a head, as in Decline.h, at 18 MJ a kg
/// km: to the place where the next load is cut, the mean over those years; left: share of the wood that still stands within an hour's walk; lacks: share of what they wanted and did not get; dug: share of the fire that burns something else; kgM2: wood that stands there still.
struct Round { double woodKm=0, stalkKm=0, left=1, lacks=0, dug=0, kgM2=0; };

inline Round round(const Growth& g, const Take& t) {
    constexpr int kRings=40; constexpr double kFirst=.05, kStep=1.16; Round o; std::array<double,kRings> area{}, mid{}, has{}; double r=0, far=0; const double room=std::min(std::sqrt(t.roomKm2/kPi),16.), bare=std::sqrt((std::max(t.people*t.fields/100,0.)+t.keepsKm2)/kPi); int n=0;       // nobody goes farther than half a day
    for (double next=kFirst;n<kRings && r<room;++n) { const double to=std::min(next,room); mid[std::size_t(n)]=(r+to)/2; const double from=std::clamp(bare,r,to); area[std::size_t(n)]=kPi*(to*to-from*from)*1e6; r=to; next*=kStep; } far=r;
    for (int k=0;k<n;++k) has[std::size_t(k)]=t.stand;
    // Stalks grow anew each year, on fields too.
    { const double want=t.people*t.straw; o.stalkKm=g.stalks>0 ? std::min(std::sqrt(want/(g.stalks*.5e6*kPi)),far) : far; }
    if (g.old<=0) { o.woodKm=far; o.left=0; o.lacks=t.fire+t.build>0; return o; }
    const double years=std::max(t.years,.02), step=std::max(years/200,std::min(years,.5)); double when=0, given=t.given, want0=0, got0=0, fire0=0, dug0=0;
    while (when<years-1e-9) { const double dt=std::min(step,years-when); when+=dt; double stands=0, all=0; for (int k=0;k<n;++k) { auto& h=has[std::size_t(k)]; h+=dt*g.wood/g.old*(1-h); if (mid[std::size_t(k)]<5) { stands+=h*area[std::size_t(k)]; all+=area[std::size_t(k)]; } }
        const double left=all>0 ? stands/all : 0, wood=1/std::max(left,.02), a=wood*wood*wood*wood, b=t.dug*t.dug*t.dug*t.dug, other=t.dug<1e6 ? a/(a+b) : 0; fire0+=t.fire*dt; dug0+=t.fire*other*dt; double want=t.people*(t.fire*(1-other)+t.build)*dt; want0+=want; { const double free=std::min(given,want); given-=free; want-=free; got0+=free; } double at=n && want>0 ? mid[0] : 0;
        for (int k=0;k<n && want>0;++k) { const std::size_t i=std::size_t(k); const double can=std::max(has[i]-.1,0.)*g.old*area[i]; if (can<=0) continue; const double cut=std::min(can,want); has[i]-=cut/(g.old*area[i]); want-=cut; got0+=cut; at=mid[i]; }       // a tenth is too thin to be worth the search
        if (want>1e-6*t.people) at=far; o.woodKm+=at*dt/years; o.left=left; o.kgM2=left*g.old; }
    o.lacks=want0>0 ? std::max(0.,1-got0/want0) : 0; o.dug=fire0>0 ? dug0/fire0 : 0; return o; }

inline constexpr double kPick=.11, kBurns=2.25;       // GIVEN(pick): hours for a kilogram of firewood with the trees at the door; what a kilogram gives over an open fire, MJ
/// Hours to bring a kilogram so far.
inline double carry(const Time& t, const Body& b, double km) { return t.carryHours>0 ? km/1000*t.carryHours*t.hand : 2*km*1000/(b.walkMps*3600*b.loadKg)*.7; }
/// Puts it all into the year of those who build there. Fire gets dearer with the walk; where they have none or something better, it stays as it was.
inline Round settle(Time& t, const Place& p, const Body& b, const Take& take, double light=1) {
    const auto g=growth(p,light); const Round o=round(g,take); if (g.wood<=0 && g.stalks<=0) return o; constexpr double kMore=100; auto more=take; more.build+=kMore; more.straw+=kMore; const Round q=round(g,more);
    t.woodKm=o.woodKm; t.stalkKm=o.stalkKm; t.woodMore=std::max(0.,q.woodKm-o.woodKm)/kMore; t.stalkMore=std::max(0.,q.stalkKm-o.stalkKm)/kMore;
    if (t.fuelHours>0 && t.fuelHours<1e3 && take.fire>0) { const double walk=(1-o.dug)*carry(t,b,o.woodKm)/kBurns; t.fuelHours=(t.fuelHours+walk)*(1+3*o.lacks); }       // who lacks a third burns dung and twigs, and goes cold: twice as dear
    return o; }
} // namespace aiverse::genesis::woods
