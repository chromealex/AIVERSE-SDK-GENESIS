#pragma once
// GENESIS, walls that come about where they stay: grown, frozen, settled out of water, spun, or given off by a body. Src/Cells.h puts matter down lump by lump; here nobody
// brings the wall. Something on the planet makes it, at the pace the planet allows, and hands only give it a place, food and a shape to follow.
//
//   const auto n=bred::Nature::of(site,ground,hands);            // what lives there and could make a wall; Nature::of(site) knows less: no sea, no body
//   for (const auto& w:bred::kinds(site,n)) ...                   // every way with its numbers, and why the others cannot be: w.no
//   const auto all=bred::live(site,n,seed);                      // for each way that can be, the best house of it: seconds, done ahead and kept
//   all[0].house.at(x,y,z)                                        // metres to the skin of it, for a smooth surface; bred::mass(...) as matter in cells
//
// What each way asks of the planet, and what sets its pace:
//   flesh    plants, no hard frost; light, warmth and water, as woods::growth() counts them. What stands in the light feeds what does not
//   bound    stalks and what rots them: a white felt grows through a heap and holds it. Weeks; air reaches a hand's breadth deep, so it goes in layers
//   frozen   a frost that does not end, water, and a tight skin to blow up: water freezes on it as fast as the wind takes the heat away
//   fibred   the same with stalks in it: tougher, not brittle
//   reef     warm sea with beings in it that lay down lime, and a shore to live at
//   cemented sand and microbes that turn urine and dissolved lime into stone; there is no more of it than bodies give
//   cocoon   beasts that spin, set on a skin that is blown up
//   silk, shell   out of their own bodies, paid for with food
// No people is given a way of its own. What a wall is shaped like follows from how it comes about: ice lies on a blown skin, a rim that grows leans only so far, a heap does
// not hang over, and what lives off light spreads towards it (Lay, Way::lean). Within that the shape is searched, and a year of life in it decides (cells::judge).
//
// Rough: how strong such walls are is known from small pieces; that whole houses of them last is known only of ice. Estimates are marked GIVEN, see docs/given.md. No engine, no files.
#include "Cells.h"
#include "Ways.h"
#include "Woods.h"

namespace aiverse::genesis::bred {
using cells::Block; using cells::Hands; using cells::Site; using cells::Stuff; using cells::ramp; using fabric::Kind; using shelter::kHours; using shelter::kPi;

enum class Come : std::uint8_t { Flesh, Bound, Frozen, Fibred, Reef, Cemented, Cocoon, Silk, Shell }; inline constexpr int kComes=9;
inline constexpr std::array<const char*,std::size_t(kComes)> kNames{"flesh","bound","frozen","fibred","reef","cemented","cocoon","silk","shell"};
enum class No : std::uint8_t { None, Plants, Frost, Cold, Thaws, Skin, Sea, Beings, Skill, Body, Air }; inline constexpr std::array<const char*,11> kNo{"","nothing grows","frost kills it","too cold for it","it thaws","no tight skin","no sea by them","no such beings","they do not know how","their bodies give nothing","too little oxygen"};
/// How it takes its shape. Bag: over a skin blown up. Rim: only its edge grows. Heap: over matter that is taken out afterwards.
enum class Lay : std::uint8_t { Bag, Rim, Heap };
enum class Own : std::uint8_t { None, Silk, Shell };

/// What there is that could make a wall. living: what they know of living things (weigh::Skill::Living).
struct Nature {
    bool plants=false, rot=false, spinners=false, limers=false, skin=false; double living=0, light=1, sea=0; Own own=Own::None;      // sea: share of them that lives by it; skin: something tight to blow up
    /// Out of a place alone: whether there is a sea, and what their bodies give, nobody has said, so there is neither.
    static Nature of(const Site& s) { Nature n; n.light=s.light; for (const auto& m:s.have) { n.plants|=m.kind==Kind::Thatch || m.kind==Kind::Woven; n.skin|=m.kind==Kind::Hide || m.kind==Kind::Film; if (m.kind==Kind::Living && !m.own) n.living=3; } beings(n,s.place); return n; }
    static Nature of(const Site& s, const nation::Ground& g, const Hands& h) { auto n=of(s); n.plants=h.plants; n.living=h.living; n.light=g.flux; n.sea=g.sea>.02 ? g.shore : 0; beings(n,s.place); return n; }
    // GIVEN(beings): where there are plants something rots them; where there are beasts some of them spin, and in a sea with oxygen some lay down lime, for on the Earth both came about many times over; by the beasts of the planet.
    static void beings(Nature& n, const shelter::Place& p) { const bool air=p.oxygen*p.airPa>=1e4; n.rot=n.plants && air; n.spinners=n.plants && air && p.beasts>.02; n.limers=n.sea>0 && air; }
};
/// What a body of src/Minds.h gives off. shell: it lays down a shell of its own; hard skin and many legs go with silk.
// GIVEN(glands): that a many-legged body with a hard skin spins; by its forebears.
template<class S> Own ofMinds(const S& b) { return b.shell>0 ? Own::Shell : b.legKind==3 && b.legs>=6 ? Own::Silk : Own::None; }

/// One way to come by a wall. All of matter as it lies, not of a cell: Pa, GPa, W/(m K), kg/m3.
struct Way {
    Come come=Come::Flesh; No no=No::None; Kind kind=Kind::Living; Lay lay=Lay::Rim; double dense=1000, press=1e6, pull=1e5, stiff=1, leads=1, lasts=30, leaks=0; bool brittle=false, lit=false, film=false;      // film: so thin against its bow that it carries as a skin; lit: lives off the light it catches
    double least=.05, most=.3, lean=1;                     // metres of wall; lean: how far its rim goes out for each metre up
    double hoursKg=0, hoursM2=0, paceM=0, kgYear=0, first=0;      // paceM: metres of wall a year; kgYear: no more of it than that; first: years before anything is there
    bool can() const { return no==No::None; }
};

namespace detail {
/// Hours judge() adds for fetching a kilogram, in its own measure: what comes by itself has them taken off again.
inline double fetch(const Site& s) { const auto& t=s.time; const auto& B=s.body; return t.carryHours>0 ? t.haulKm/1000*t.carryHours*t.hand : 2*t.haulKm*1000/(B.walkMps*3600*B.loadKg)*.7; }
inline double unfetched(const Site& s, double hours) { return std::max(0.,hours-fetch(s)/std::max(.1,s.time.byHand(.6))); }
/// Dry matter a square metre of living surface makes in a year where water is brought to it, kg.
inline double makes(const Site& s, double light) { auto p=s.place; p.rainMm=std::max(p.rainMm,1200.); const auto g=woods::growth(p,light); return 2*g.wood/std::max(p.trees,.08); }
}

/// Every way, and what bars it here.
inline std::vector<Way> kinds(const Site& s, const Nature& n) {
    std::vector<Way> all; const auto& p=s.place; const auto& t=s.time; const double coldest=p.warmC-p.seasonC, hottest=p.warmC+p.seasonC, best=p.warmC+.7*p.seasonC, heads=std::max(1,s.people), food=t.foodHours, tall=s.body.heightM;
    const auto way=[&](Come c, Kind k, Lay lay) -> Way& { all.emplace_back(); auto& w=all.back(); w.come=c; w.kind=k; w.lay=lay; return w; };
    // To make and mend the skin that is blown up: hide, sewn, and used for twenty houses.
    // GIVEN(bag): twenty houses, two hours a square metre to spread and hold it; by the skins they make.
    const double bag=.004*950*5/20+.5;
    // GIVEN(tends): a fifth of an hour a square metre a year to bend, cut and wet what grows, as for the living wall of Cells.h.
    constexpr double tends=.2;
    { // GIVEN(flesh): half air, a tenth of the rest is dry matter; strength of a juicy stem as in Grove.h with a margin of three; half of what is made goes into the wall. By the plants of the planet.
      auto& w=way(Come::Flesh,Kind::Living,Lay::Rim); w.dense=550; w.press=8e5; w.pull=4e5; w.stiff=.08; w.leads=.3; w.lasts=90; w.least=.06; w.most=.35; w.lean=1.4; w.lit=true; const double made=detail::makes(s,n.light);
      w.paceM=.5*made/55*std::clamp(1+.25*(n.living-3),1.,2.); w.hoursM2=tends*w.least/std::max(w.paceM,1e-4); w.no=!n.plants || made<.05 ? No::Plants : coldest-p.dayC<-5 ? No::Frost : n.living<3 ? No::Skill : No::None; }
    { // Rape straw bound by a fungus and pressed: 350 kg/m3, breaks at 0.15 to 0.24 MPa of pull, 0.06 to 0.1 GPa (Appels and others, 2019); 0.04 to 0.06 W/(m K) when loose (Elsacker and others, 2019).
      // GIVEN(bound): two thirds of that is trusted, 0.3 MPa of pressure; three weeks at 25 degrees, twice as long for ten degrees less; fifteen years in dry air, four in wet.
      auto& w=way(Come::Bound,Kind::Living,Lay::Heap); w.dense=350; w.press=3e5; w.pull=1.2e5; w.stiff=.07; w.leads=.07; w.least=.08; w.most=.45; w.lean=.15; w.lasts=15-11*ramp(300,1500,p.rainMm); const double weeks=3*dmath::pow(2.,(25-std::min(best,30.))/10); w.paceM=.15/(weeks/52);
      const double straw=std::max(0.,t.stalkKm-t.haulKm); w.hoursKg=.06+.03+2.25*(t.fuelHours<1e3 ? t.fuelHours : 0)+(t.haulKm>0 ? detail::fetch(s)*straw/t.haulKm : 0); w.hoursM2=.5; w.no=!n.plants ? No::Plants : !n.rot ? No::Air : best<8 ? No::Cold : n.living<2 ? No::Skill : No::None; }
    for (const bool fibre:{false,true}) {
      // Water on a cold skin freezes as fast as the air takes its heat, 334 kJ a kg. Measured at Asuka in the Antarctic: ten metres across, 7 cm thick, five hours at -30 C; it sank 0.55 mm a day (Kokawa and others, 1993).
      // Stalks in the ice: twice the pressure, four times the pull (tables of 1943 for pykrete, a tenth of what they give is trusted for ice already in Fabric.h).
      auto& w=way(fibre ? Come::Fibred : Come::Frozen,Kind::Ice,Lay::Bag); const auto& ice=fabric::kPhysics[std::size_t(Kind::Ice)]; w.dense=fibre ? 960 : ice.dense; w.press=ice.press*1e6*(fibre ? 2 : 1); w.pull=ice.pull*1e6*(fibre ? 4 : 1); w.stiff=ice.stiff; w.leads=ice.leads; w.brittle=!fibre; w.least=.05; w.most=.6; w.lean=3;
      const double film=4.7+7*dmath::pow(p.airDense/1.22,.6)*dmath::pow(std::max(p.windMps,.2),.6); w.paceM=film*std::max(0.,-coldest)/(917*334e3)*3.156e7; w.hoursKg=.003+(fibre ? .1*.1 : 0); w.hoursM2=bag;
      // It flows under its own weight, the slower the colder and the lighter: a year and a half till a tenth of its height is gone, for that dome in the mean cold of that place, -18 C. Stress to the third power, 60 kJ/mol, twice that near thawing.
      const double K=273.15+std::min(p.warmC,-1.), q=K>263 ? 115e3 : 60e3, span=5.7/(2*tall); w.lasts=std::clamp(1.5*dmath::pow(span*9.81/p.gravity,3.)*dmath::exp(q/8.314*(1/K-1/255.)),.3,40.);
      const double thaw=hottest+.5*p.dayC; double cold=0; for (int m=0;m<12;++m) cold+=(p.warmC-p.seasonC*dmath::cos(kPi*m/6)<-2)/12.; w.no=coldest>-5 ? No::Cold : thaw>-1 && t.stay>cold ? No::Thaws : !n.skin ? No::Skin : fibre && !n.plants ? No::Plants : No::None; }
    { // What corals of the Earth lay down: 0.33 T - 7.07 g/cm2 a year (Lough and Barnes, in McNeil and others, 2004), on both sides of a wall.
      // GIVEN(reef): two kilograms a square metre a year for beings that need no light nor warmth, a quarter of it pores, half the strength of Fabric.h; it grows under water in a shallow bay, where the sea brings lime (some ten tons of it a kilogram, so no pump would do), and is drawn ashore whole: an hour a square metre and 0.004 a kilogram. By the beings of that sea.
      auto& w=way(Come::Reef,Kind::Lime,Lay::Rim); const auto& lime=fabric::kPhysics[std::size_t(Kind::Lime)]; w.dense=1450; w.press=lime.press*5e5; w.pull=lime.pull*5e5; w.stiff=8; w.leads=.8; w.lasts=400; w.hoursKg=.004; w.least=.06; w.most=.4; w.lean=1; const double T=std::min(p.warmC,29.), kg=std::max(2*ramp(-2,20,T),10*(.33*T-7.07)*std::min(1.,n.light));
      w.paceM=2*kg/w.dense*std::clamp(1+.25*(n.living-3),1.,2.); w.hoursM2=1+tends*w.least/std::max(w.paceM,1e-4); w.no=n.sea<.2 ? No::Sea : !n.limers ? No::Beings : p.warmC<2 ? No::Cold : n.living<3 ? No::Skill : No::None; }
    { // Sand with 7.5 % of lime set by microbes bore 1.2 to 1.7 MPa (Nanyang, with urine and carbide sludge). Six tenths of a kilogram of urea go into one of lime; a body of 66 kg gives 25 g a day.
      // GIVEN(cemented): a third of that strength is trusted, a tenth of it against pull; the heap under it is a square metre by a third of a radius, moved twice. By the soil and what their bodies give off.
      auto& w=way(Come::Cemented,Kind::Lime,Lay::Heap); w.dense=1800; w.press=5e5; w.pull=6e4; w.stiff=1; w.leads=.9; w.lasts=60; w.least=.08; w.most=.4; w.lean=0; w.kgYear=heads*.025*365*dmath::pow(s.body.kg/66,.75)/.6/.075; w.first=.15; w.hoursKg=.006; w.hoursM2=2*tall/3*1.2; w.no=best<10 ? No::Cold : p.soilM<.2 ? No::Beings : n.living<4 ? No::Skill : No::None; }
    // A cocoon wall: 21 MPa, 0.6 GPa, 73 % pores (Guo and others, 2018); a third is trusted, and a tenth against pressure.
    const auto spun=[](Way& w) { w.dense=350; w.press=2e6; w.pull=7e6; w.stiff=.6; w.leads=.05; w.leaks=.03; w.least=.003; w.most=.03; w.film=true; w.lean=3; w.lasts=12; };
    { // GIVEN(cocoon): each spinner eats ninety times its silk in leaves; eight hours of picking and care a kilogram; a brood a season. By the beasts themselves.
      auto& w=way(Come::Cocoon,Kind::Thread,Lay::Bag); spun(w); w.hoursKg=8; w.hoursM2=bag; w.first=.25; w.paceM=.004/.25; w.no=!n.plants ? No::Plants : !n.spinners ? No::Beings : best<14 ? No::Cold : !n.skin ? No::Skin : n.living<3 ? No::Skill : No::None; }
    // Out of themselves: silk costs what protein holds and what it takes to build it, 29 MJ a kg; shell 1.5 MJ and a twentieth of protein (Palmer, 1992). A tenth of what they eat goes into it.
    // GIVEN(gives): a tenth; a third of the strength of shells; by the body.
    const double spare=.1*s.body.watts*heads*3.156e7/1e6; { auto& w=way(Come::Silk,Kind::Thread,Lay::Rim); spun(w); w.hoursKg=29*food; w.kgYear=spare/29; w.no=n.own!=Own::Silk ? No::Body : No::None; }
    { auto& w=way(Come::Shell,Kind::Lime,Lay::Rim); w.dense=2650; w.press=4e7; w.pull=8e6; w.stiff=40; w.leads=2.2; w.lasts=300; w.least=.008; w.most=.08; w.lean=3; w.hoursKg=3*food; w.kgYear=spare/3; w.no=n.own!=Own::Shell ? No::Body : No::None; }
    return all;
}

/// A wall of it so thick, as cells of c metres have it. m2, kg: of the whole house, for what is limited by them; lit: m2 of it that stand in full light.
/// A skin in cells lies in some 1.3 of them for every one it is wide, so each holds that much less.
/// A skin a hundredth of its bow thick carries along itself and hardly bends; in cells it is a stair, and the bending found there is that of the stair. So its strength is not
/// divided by that bending, and what does break such skins, folding, is asked apart (worth()).
inline constexpr double kStairs=1.3;
inline Stuff stuff(const Site& s, const Way& w, double thick, double c, double m2=100, double lit=60) {
    Stuff m; const double in=std::min(thick/kStairs,c), f=in/c, thin=f<.6 ? .5 : 1, kg=thick*w.dense; m.kind=w.kind; m.thick=in; m.fill=f; m.dense=w.dense*f; m.press=w.press*f*thin; m.pull=w.pull*f*thin; m.stiff=std::clamp(w.stiff,.02,10.)*f; m.leads=w.leads; m.lasts=w.lasts; m.brittle=w.brittle; if (w.film) { m.pull*=c/in; m.press*=c/in; } m.leaks=m.airs=m.enters=w.leaks; if (w.kind==Kind::Ice) m.cracks=2e4*f;
    const bool itself=w.come!=Come::Bound && w.kind!=Kind::Ice; m.hours=w.hoursKg+w.hoursM2/kg*(w.lit || w.come==Come::Reef ? thick/w.least : 1); if (itself) m.hours=detail::unfetched(s,m.hours);
    // What lives off light grows by what it catches: the shaded side is fed by the lit one.
    double years=w.first+(w.paceM>0 ? thick/(w.paceM*(w.lit ? std::clamp(lit/std::max(m2,1.),.05,1.) : 1)) : 0); if (w.kgYear>0) years+=m2*kg/w.kgYear; m.ahead=years; return m;
}

// ---- Shapes ----------------------------------------------------------------------------------------------------------------------------------------------------

inline constexpr int kKnots=6;
/// A hollow about an axis that may lean: how wide it is at even steps from its floor to its top.
struct Lobe { double x=0, y=0, deep=0, high=3, leanX=0, leanY=0; std::array<double,kKnots> r{2,2,2,1.6,1,0}; };
/// A tube that winds as a rim does that keeps its proportions while it grows: every turn `less` times as wide as the one before. mouth: radius at its open end.
struct Coil { double mouth=0, turns=1, less=.5, far=1.1, climb=.8, from=0; };
/// A roof that reaches out over the wall towards the light.
struct Brim { double r=0, z=0, drop=0; };
/// A hole that goes through the skin towards `way`.
struct Hole { double way=0, z=1, wide=.5, high=1; bool foot=false; };
enum class Part : std::uint8_t { Air, Inside, Wall, Brim, Rim };      // Rim: the edge of a hole
struct Shape { std::vector<Lobe> lobes; Coil coil; Brim brim; std::vector<Hole> holes; double thick=.15; };

struct House {
    Shape s;
    static double wide(const Lobe& l, double u) { u=std::clamp(u,0.,1.)*(kKnots-1); const int i=std::min(int(u),kKnots-2); const double t=u-i; const auto at=[&](int k) { return l.r[std::size_t(std::clamp(k,0,kKnots-1))]; }; const double a=at(i-1), b=at(i), c=at(i+1), d=at(i+2); return std::max(0.,b+.5*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)))); }
    static double skin(const Lobe& l, double x, double y, double z) {
        const double tall=l.high+l.deep, h=std::clamp(z+l.deep,0.,tall), u=h/tall, r=wide(l,u), e=.02, slope=(wide(l,u+e)-wide(l,u-e))/((std::min(1.,u+e)-std::max(0.,u-e))*tall), far=std::hypot(x-l.x-l.leanX*u*tall,y-l.y-l.leanY*u*tall), side=(far-r)/std::sqrt(1+slope*slope);
        const double over=z>l.high ? z-l.high : z<-l.deep ? -l.deep-z : 0; if (over>0) return std::hypot(over,std::max(0.,far-r)); return std::max(side,z<l.high ? -(l.high-z)*(r>.05 ? 1. : 1e-3)-(r>.05 ? 0 : 1e9) : 0.); }
    /// Metres to the hull of all hollows, less than 0 within.
    double hull(double x, double y, double z) const {
        double d=1e9; const auto join=[&](double e) { const double k=.35, h=std::max(k-std::fabs(d-e),0.)/k; d=std::min(d,e)-h*h*k*.25; }; for (const auto& l:s.lobes) join(skin(l,x,y,z));
        if (s.coil.mouth>0) { const auto& q=s.coil; const int n=int(14*q.turns)+2; for (int i=0;i<=n;++i) { const double a=2*kPi*q.turns*i/n, r=q.mouth*dmath::pow(q.less,a/(2*kPi)), out=q.far*r, X=out*dmath::cos(q.from+a), Y=out*dmath::sin(q.from+a), Z=.75*r+q.climb*(q.mouth-r); d=std::min(d,std::sqrt((x-X)*(x-X)+(y-Y)*(y-Y)+(z-Z)*(z-Z))-r); } }
        return d; }
    double reach(double way) const { double lo=0, hi=14; const double c=dmath::cos(way), q=dmath::sin(way); double last=0; for (double r=lo;r<hi;r+=.2) if (hull(r*c,r*q,.8)<0) last=r; return last; }
    double hole(double x, double y, double z) const { double d=1e9; for (const auto& h:s.holes) { const double c=dmath::cos(h.way), q=dmath::sin(h.way), along=x*c+y*q, aside=-x*q+y*c; if (along<0) continue; const double v=(z-h.z)/(h.high*.5), u=aside/(h.wide*.5); d=std::min(d,(std::sqrt(u*u+v*v)-1)*std::min(h.wide,h.high)*.5); } return d; }
    /// Metres to the matter of it, less than 0 in it.
    double at(double x, double y, double z, Part* part=nullptr) const {
        const double h=hull(x,y,z), t=s.thick, wall=std::max(h,-t-h), cut=hole(x,y,z); double d=z<0 ? 1e3 : std::max(wall,-cut); Part is=h<-t ? Part::Inside : Part::Air; if (d<=0) is=cut<.12 ? Part::Rim : Part::Wall;
        if (s.brim.r>0 && h>-t) { const double far=std::hypot(x,y), u=far/s.brim.r, Z=s.brim.z-s.brim.drop*u*u, tilt=2*s.brim.drop*u/s.brim.r, sheet=std::max(std::fabs(z-Z)/std::sqrt(1+tilt*tilt)-t*.35,far-s.brim.r); if (sheet<d) { d=sheet; if (d<=0) is=Part::Brim; } }
        if (part) *part=is;
        return d; }
    /// Radius of the widest bow in it: a thin shell folds there first.
    double bow() const { double r=s.coil.mouth; for (const auto& l:s.lobes) for (double q:l.r) r=std::max(r,q); return std::max(r,.3); }
};
struct Found { Way way; House house; std::vector<Stuff> more; cells::Verdict verdict; double m2=0, kg=0, years=0, iceC=-99; };      // more: the stuff of the wall, of the cells of `mass`; iceC: how warm the ice gets on the inside of a summer's day

namespace detail {
struct Luck { std::uint64_t s; double operator()() { s+=0x9e3779b97f4a7c15ull; std::uint64_t z=s; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; } double in(double a, double b) { return a+(b-a)*(*this)(); } bool one(double p) { return (*this)()<p; } };
/// Brings a shape back to what this way of coming about allows.
inline void allow(const Way& w, const Site& s, Shape& q) {
    const double H=s.body.heightM; q.thick=std::clamp(q.thick,w.least,w.most); if (w.lay!=Lay::Rim) q.coil.mouth=0; if (!w.lit && w.come!=Come::Reef) q.brim.r=0; if (q.lobes.empty() && q.coil.mouth<=0) q.lobes.push_back({}); if (q.coil.mouth>0) { q.coil.mouth=std::clamp(q.coil.mouth,.6*H,2.2*H); q.coil.turns=std::clamp(q.coil.turns,.6,2.6); q.coil.less=std::clamp(q.coil.less,.3,.85); q.coil.far=std::clamp(q.coil.far,.4,1.8); q.coil.climb=std::clamp(q.coil.climb,0.,2.); }
    for (auto& l:q.lobes) { l.deep=std::clamp(l.deep,0.,1.5*H); if (l.deep<.15*H) l.deep=0; l.high=std::clamp(l.high,.7*H,5*H); const double tall=l.high+l.deep, step=tall/(kKnots-1), most=w.lay==Lay::Bag ? .35 : w.lay==Lay::Heap ? 0 : .5; l.leanX=std::clamp(l.leanX,-most,most); l.leanY=std::clamp(l.leanY,-most,most);
        for (auto& r:l.r) r=std::clamp(r,0.,3.2*H);
        l.r[0]=std::max(l.r[0],.35*H); for (int i=1;i<kKnots;++i) l.r[std::size_t(i)]=std::min(l.r[std::size_t(i)],l.r[std::size_t(i-1)]+w.lean*step);
        if (w.lay==Lay::Bag) { for (int i=kKnots-2;i>0;--i) l.r[std::size_t(i)]=std::max(l.r[std::size_t(i)],.5*(l.r[std::size_t(i-1)]+l.r[std::size_t(i+1)])); l.r[kKnots-1]=0; }      // what is blown up bulges everywhere, and is shut
        if (l.r[kKnots-1]<.12) l.r[kKnots-1]=0; }
    if (q.brim.r>0) { double top=0, r=0; for (const auto& l:q.lobes) if (l.high>top) { top=l.high; r=l.r[kKnots-2]; } if (q.lobes.empty()) q.brim.r=0; else { q.brim.z=std::clamp(q.brim.z,.8*H,top+.2); q.brim.r=std::clamp(q.brim.r,r+.4,3.4*H); q.brim.drop=std::clamp(q.brim.drop,0.,.5*q.brim.r); } }
    for (auto& h:q.holes) { h.wide=std::clamp(h.wide,h.foot ? 1.2*s.body.wideM : .15,1.2*H); h.high=std::clamp(h.high,h.foot ? .6*H : .15,2*H); if (h.foot) h.z=.35*h.high; else h.z=std::clamp(h.z,.4*H,5*H); }
}
inline Shape first(const Way& w, const Site& s, Luck& r) {
    const double H=s.body.heightM; Shape q; q.thick=w.least*dmath::pow(w.most/w.least,r.in(.1,.7)); const auto lobe=[&](double size) { Lobe l; l.high=H*size*r.in(1.1,2.2); if (r.one(.35)) l.deep=H*r.in(.2,1); const double R=H*size*r.in(.9,1.7); double k=1; for (int i=0;i<kKnots;++i) { l.r[std::size_t(i)]=R*k; k=std::max(0.,k+r.in(-.42,.22)); } if (r.one(.6)) l.r[kKnots-1]=0; if (r.one(.4)) { l.leanX=r.in(-.4,.4); l.leanY=r.in(-.4,.4); } return l; };
    if (w.lay==Lay::Rim && r.one(.35)) { q.coil={H*r.in(.8,1.5),r.in(.9,2.2),r.in(.4,.75),r.in(.7,1.4),r.in(.2,1.4),r.in(0,6.28)}; }
    else { q.lobes.push_back(lobe(1)); const int n=r.one(.45) ? 1+int(2*r()) : 0; for (int i=0;i<n;++i) { auto l=lobe(.75); const double a=r.in(0,6.28), far=.75*(q.lobes[0].r[0]+l.r[0]); l.x=far*dmath::cos(a); l.y=far*dmath::sin(a); q.lobes.push_back(l); } }
    if (r.one(.45)) q.brim={H*r.in(1.2,2.8),H*r.in(1,2.2),H*r.in(0,.8)};
    q.holes.push_back({r.in(0,6.28),1,H*r.in(.4,.7),H*r.in(.7,1.2),true}); for (int i=int(4*r());i>0;--i) q.holes.push_back({r.in(0,6.28),H*r.in(.6,1.6),H*r.in(.15,.5),H*r.in(.15,.5),false}); allow(w,s,q); return q;
}
inline Shape change(const Way& w, const Site& s, Shape q, Luck& r) {
    const auto bit=[&](double& v, double least=0) { v=v*r.in(.75,1.3)+least*r.in(-1,1); }; const double H=s.body.heightM; for (int n=1+int(2*r());n>0;--n) switch (int(9*r())) {
        case 0: bit(q.thick); break; case 1: case 2: case 3: if (!q.lobes.empty()) { auto& l=q.lobes[std::size_t(r()*double(q.lobes.size()))]; if (r.one(.25)) for (auto& v:l.r) v*=1.12; else if (r.one(.2)) for (auto& v:l.r) v*=.9; else bit(l.r[std::size_t(r()*kKnots)],.15*H); } else { bit(q.coil.mouth); bit(q.coil.less); } break;
        case 4: if (!q.lobes.empty()) { auto& l=q.lobes[std::size_t(r()*double(q.lobes.size()))]; if (r.one(.5)) bit(l.high); else if (r.one(.5)) l.deep+=H*r.in(-.5,.5); else { l.leanX+=r.in(-.2,.2); l.leanY+=r.in(-.2,.2); } } else { bit(q.coil.turns); bit(q.coil.climb,.1); bit(q.coil.far); } break;
        case 5: if (r.one(.5) && q.lobes.size()>1) q.lobes.pop_back(); else if (!q.lobes.empty() && q.lobes.size()<4) { auto l=q.lobes[0]; const double a=r.in(0,6.28), far=1.5*l.r[0], k=r.in(.6,1); l.x+=far*dmath::cos(a); l.y+=far*dmath::sin(a); for (auto& v:l.r) v*=k; l.high*=k; q.lobes.push_back(l); } break;
        case 6: if (q.brim.r>0 && r.one(.2)) q.brim.r=0; else if (q.brim.r>0) { bit(q.brim.r); bit(q.brim.z); bit(q.brim.drop,.1); } else if (r.one(.4)) q.brim={H*r.in(1.2,2.8),H*r.in(1,2.2),H*r.in(0,.8)}; break;
        case 7: { auto& h=q.holes[std::size_t(r()*double(q.holes.size()))]; bit(h.wide); bit(h.high); h.z+=r.in(-.3,.3); h.way+=r.in(-.8,.8); } break;
        default: if (r.one(.4) && q.holes.size()>1) q.holes.pop_back(); else if (q.holes.size()<9) q.holes.push_back({r.in(0,6.28),H*r.in(.6,2),H*r.in(.15,.5),H*r.in(.15,.5),false}); }
    allow(w,s,q); return q;
}
/// The block of it. area: m2 of skin; lit: what of it the light falls on.
inline Block laid(const Site& s, const House& h, const Block& bare, double& area, double& lit) {
    Block b=bare; const double c=b.c, t=h.s.thick; double wall=0; lit=0; for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { const double X=(x+.5-b.nx*.5)*c, Y=(y+.5-b.ny*.5)*c; bool sky=true; for (int z=b.nz-2;z>0;--z) { const double Z=(z+.5-b.ground)*c; auto& e=b.s[std::size_t(b.at(x,y,z))]; const double hull=h.hull(X,Y,Z);
            if (Z<0) { if (hull<0 && b.born(z)==1) e=0; continue; }
            // A sheet thinner than a cell still has to hang together in them: as wide as the slope of it makes a cell look.
            const double d=.35, gx=h.hull(X+d,Y,Z)-hull, gy=h.hull(X,Y+d,Z)-hull, gz=h.hull(X,Y,Z+d)-hull, L=std::sqrt(gx*gx+gy*gy+gz*gz)+1e-9, half=.5*std::max(t,c*std::clamp((std::fabs(gx)+std::fabs(gy)+std::fabs(gz))/L,1.,1.35)); bool on=std::fabs(hull+t*.5)<half && h.hole(X,Y,Z)>0;
            if (!on && h.s.brim.r>0 && hull>0) { const double far=std::hypot(X,Y), u=far/h.s.brim.r; on=far<h.s.brim.r && std::fabs(Z-h.s.brim.z+h.s.brim.drop*u*u)<c*.6; }
            if (on) { e=3; wall+=1; lit+=sky ? 1 : .15; sky=false; } } }
    const double each=c*c/kStairs*std::max(1.,c/std::max(t,c)); area=wall*c*c*c/std::max(t,c)/kStairs; lit=std::min(area,lit*each); (void)s; return b;
}
/// How it would be to live in it; the worth to climb by comes back, breakage and thaw taken off.
inline double worth(const Site& s, Found& f, const Block& bare, cells::Fields& F, bool bears, Site& own) {
    double lit=0; const Block b=laid(s,f.house,bare,f.m2,lit); f.more.assign(1,stuff(s,f.way,f.house.s.thick,b.c,f.m2,lit)); f.years=f.more[0].ahead; f.kg=f.m2*f.house.s.thick*f.way.dense; own.have.resize(2); own.have.push_back(f.more[0]); f.verdict=cells::judge(own,b,F,bears ? 160 : 60,true); const auto& p=s.place; auto& v=f.verdict; const double dear=60+.02*std::fabs(v.gives); double lost=(std::min(v.over,3.)*4+std::log1p(v.over)*4+std::min(v.loose,20.)*3)*dear;      // what an hour is worth differs a thousandfold between ages
    // A thin shell folds before it is crushed: a fifth of what the theory of a perfect one gives, against its weight, the storm and somebody on it.
    // GIVEN(folds): a fifth; by the flaws of what grew.
    const double R=f.house.bow(), t=f.house.s.thick, holds=.2*f.way.stiff*1e9*(t/R)*(t/R), load=1.5*(t*f.way.dense*p.gravity+.5*p.airDense*p.stormMps*p.stormMps+400*p.gravity/9.81); if (holds<load) { v.over+=load/holds-1; lost+=dear*8*std::min(load/holds-1,5.); }
    if (f.way.kind==Kind::Ice && !F.mean.empty()) { f.iceC=-99; for (int i=0;i<b.size();++i) if (b.s[std::size_t(i)]==3) { const auto I=std::size_t(i); const double swing=std::max(p.dayC,1.)*std::sqrt(double(F.re[I]*F.re[I]+F.im[I]*F.im[I])); f.iceC=std::max(f.iceC,p.warmC+.7*p.seasonC*F.mean[I]+swing+F.warm[I]+F.sun[I]); } if (f.iceC>0) { v.over+=f.iceC; lost+=dear*4*std::min(f.iceC,20.); } }
    if (lost>0) lost+=dear;      // what does not quite stand does not stand
    return v.net-lost;
}
} // namespace detail

/// The best house of one way. tries: shapes looked at. verdict.net is 0 or less where none pays, over is above 0 where none stands.
inline Found live(const Site& s, const Way& w, std::uint64_t seed, int tries=260) {
    using namespace detail; Luck r{seed*0x9e3779b97f4a7c15ull^(std::uint64_t(w.come)+1)*0xd1342543de82ef95ull}; Site own=s; own.have.resize(2); const Block bare=cells::ground(s,22,14,5); cells::Fields F; Found best; best.way=w; double top=-1e18; if (!w.can()) return best;
    // Many beginnings, looked at without asking whether they stand; the best few go on, and there it is asked.
    std::vector<std::pair<double,Shape>> all; const int begin=tries/3; for (int i=0;i<begin;++i) { Found f; f.way=w; f.house.s=first(w,s,r); const double v=worth(s,f,bare,F,false,own); all.push_back({v,f.house.s}); } std::stable_sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first>b.first; });
    const int lines=3; for (int k=0;k<lines && k<int(all.size());++k) { Found now; now.way=w; now.house.s=all[std::size_t(k)].second; cells::Fields G; double v=worth(s,now,bare,G,true,own); const int n=(tries-begin)/lines; for (int i=0;i<n;++i) { Found f; f.way=w; f.house.s=change(w,s,now.house.s,r); const double u=worth(s,f,bare,G,true,own), warm=(1-double(i)/n)*.01*std::fabs(v); if (u>=v-warm*r()) { v=u; now=f; } if (u>top) { top=u; best=f; } } if (v>top) { top=v; best=now; } }
    cells::Fields G; worth(s,best,bare,G,true,own); return best;
}
/// Every way that can be here, the best house of each, best first; those that do not stand or do not pay are left out.
inline std::vector<Found> live(const Site& s, const Nature& n, std::uint64_t seed, int tries=260) { std::vector<Found> o; for (const auto& w:kinds(s,n)) if (w.can()) { auto f=live(s,w,seed,tries); if (f.verdict.net>0 && f.verdict.over<=0 && f.verdict.loose<=0) o.push_back(std::move(f)); } std::stable_sort(o.begin(),o.end(),[](const Found& a, const Found& b) { return a.verdict.net>b.verdict.net; }); return o; }

/// As matter for a scene. size: metres of a cell, 0: as small as a Mass may have. The ground about what was dug is filled with earth; the hollow says what it is (Air).
inline ::genesis::world::mass::Mass mass(const Found& f, std::uint32_t seed, double size=0) {
    using namespace ::genesis::world::mass; const auto& h=f.house; double wide=1, top=1, deep=0; for (const auto& l:h.s.lobes) { double r=0; for (double q:l.r) r=std::max(r,q); wide=std::max(wide,std::max(std::fabs(l.x),std::fabs(l.y))+r+.5*(l.high+l.deep)*std::max(std::fabs(l.leanX),std::fabs(l.leanY))*2); top=std::max(top,l.high); deep=std::max(deep,l.deep); } wide=std::max({wide,h.s.brim.r,h.s.coil.mouth*(h.s.coil.far+1)}); top=std::max({top,h.s.brim.z,h.s.coil.mouth*(1.75+h.s.coil.climb)}); wide+=.4; top+=.4; deep+=deep>0 ? .4 : .2;
    Mass m; m.seed=seed; double c=size>0 ? size : .06; while (4*wide*wide*(top+deep)/(c*c*c)>Mass::kMost*.95) c*=1.05; const int n=int(std::ceil(2*wide/c)), k=int(std::ceil(top/c)), g=int(std::ceil(deep/c)); m.make(c,-n*c*.5,-n*c*.5,-g*c,n,n,k+g); const double t=h.s.thick;
    for (int z=0;z<m.nz;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=m.x(x), Y=m.y(y), Z=m.z(z), hull=h.hull(X,Y,Z); Cell e; if (Z<0) { if (hull<0) e.fill=std::uint8_t(Air::Room); else { e.stuff=std::uint8_t(int(Kind::Cob)+1); e.fill=255; } }
        else { Part part; const double d=h.at(X,Y,Z,&part), full=std::clamp(t/c,0.,1.); const bool thin=t<c*1.2 && std::fabs(hull+t*.5)<c*.62 && h.hole(X,Y,Z)>0; if (d<=0 || thin) { e.stuff=std::uint8_t(int(f.way.kind)+1); e.fill=std::uint8_t(std::clamp(int(255*full),6,255)); e.laid=std::uint16_t(1+std::max(0.,Z)/.1); } else { Air a=hull<-t ? Air::Room : hull<=0 ? Air::Smoke : Air::Outside; if (a==Air::Smoke) for (const auto& q:h.s.holes) { House one=h; one.s.holes={q}; if (one.hole(X,Y,Z)<=0) a=q.foot ? Air::Way : Air::Light; } e.fill=std::uint8_t(a); } }
        m.cells[m.at(x,y,z)]=e; }
    return m;
}
/// For the common reckoning of src/Ways.h: every way that can be here brings its best house. Without a Nature there is neither sea nor what a body gives.
inline std::vector<ways::Built> grown(const Site& s, const Nature& n, std::uint64_t seed, int tries=260) { std::vector<ways::Built> o; for (const auto& f:live(s,n,seed,tries)) o.push_back({std::string("bred ")+kNames[std::size_t(f.way.come)],mass(f,std::uint32_t(seed),.09),f.more}); return o; }
inline std::vector<ways::Built> grown(const Site& s, std::uint64_t seed) { return grown(s,Nature::of(s),seed); }
} // namespace aiverse::genesis::bred
