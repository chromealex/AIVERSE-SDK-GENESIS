#pragma once
// The craft in which folk go up to their home in orbit and come down again, and the very first thing a people puts up there. Nobody draws them: how blunt a craft
// is that falls through air follows from the heat and the weight its folk can stand, how large it is from what one start lifts; how large the first is from
// the wave it sings on. No engine, no renderer, no chance. docs/spaceflight.md.
//
//   ferry::Task t; t.lot=...; t.folk=14;                            // kg of one start; how many live up there
//   const auto f=ferry::design(yard, t);                            // f.can, f.seats, f.count, f.mass, f.wide, f.round, f.slope, f.tall
//   const auto b=ferry::quay(station, f);                           // where at the station they can wait
//   const auto o=ferry::first(yard, flux, low);                     // o.ball, o.rod, o.mass
//
// Units and prices are those of Shipwright.h; what is assumed stands beside the numbers.
#include "Outpost.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::ferry {
using namespace shipwright;
struct Task { double lot=7e3, flux=1361, days=3, stay=400, hood=5; int folk=14, craft=-1; };      // days: a craft lives by itself so long; stay: days until a head goes home; hood: m, how wide the hood of their rocket is; craft: the hull they know how to make (Hull), -1: any
enum class Skin { Glows, Burns, Wets };                                 // its front sends the heat off by glowing, is eaten by it, or lets water through its pores that takes it along
enum class Land { Cloth, Jets, Wings };                                 // under a cloth, on what is left in its tanks, or gliding
enum class Cabin { Drum, Bubbles };                                     // one room with slanting walls, or balls grown together: a ball holds its air with half the skin, but has more of it
enum class Front { Fixed, Opens, Flat };                                // a blunt end as wide as the craft; one that lies folded and opens far wider before the fall; a long flat body that falls belly first and is borne by the air
enum class Force { Store, Cells, Burns };                               // what lights and works live by: what is stored, light, or the craft's own fuel, burnt cold
/// What is tried. blunt: of the end, its radius over that of the craft; open: how many times wider it opens; around, rows: of the balls.
struct Plan { double wide=1, blunt=1.4, slope=0, open=1; int around=3, rows=1; bool shed=false; Hull hull=Hull::Steel; Land land=Land::Cloth; Cabin cabin=Cabin::Drum; Front front=Front::Fixed; Force force=Force::Store; Skin skin=Skin::Burns; };
/// wide: radius, half the span of a flat one; round: how round the end is, radius; slope: of the walls against its axis, radians; tall: from the edge of the blunt end to its hatch, all its length if it is flat; hatch: radius; shed: length of the part that is thrown away before it falls, 0: it has none; open: radius of the end once it is open; ball: radius of one, around, rows: how many; deep: half as thick as a flat one is. m.
struct Ferry {
    bool can=false; const char* why=""; int seats=0, count=0; double wide=0, round=0, slope=0, tall=0, hatch=0, shed=0, cells=0; Skin skin=Skin::Burns; Land land=Land::Cloth; Hull hull=Hull::Steel;
    Cabin cabin=Cabin::Drum; Front front=Front::Fixed; Force force=Force::Store; double open=0, ball=0, deep=0, feed=0; int around=0, rows=0;      // feed: kg of what is burnt for light and works
    double mass=0, shield=0, cloth=0, fuel=0, press=0, heat=0, glow=0, trip=0; long tried=0;      // kg; m2; kg; m/s2 of the fall; W/m2; K; J for a head there and back
    double cap() const { return front==Front::Flat ? 0 : round-std::sqrt(std::max(round*round-wide*wide,0.)); }      // how far the blunt end stands out
    double length() const { return cap()+tall+shed; }
};
namespace detail {
inline double strong(Hull h, const Stuffs& t) { return h==Hull::Steel ? 9e8/7850 : h==Hull::Fibre ? t.fibre.strong*.5/t.fibre.dense : 1.2e8/1150; }
inline double hottest(Hull h) { return h==Hull::Steel ? 1300 : h==Hull::Fibre ? 1500 : 500; }      // K that a bare skin glows at and lasts
/// The radius of each of n balls side by side in a circle of radius 1; of seven one is in the middle.
inline double share(int n) { return n==1 ? 1 : n==2 ? .5 : n>=7 ? 1./3 : 1/(1+1/std::sin(kPi/n)); }
}
/// One craft: so many seats in one plan.
inline Ferry weigh(const Yard& y, const Task& k, int seats, const Plan& q) {
    Ferry f; const auto no=[&](const char* why) { f.why=why; return f; }; const auto& w=y.home; const auto& p=y.folk; const auto& t=y.stuffs; const double wide=q.wide, slope=q.slope; f.seats=seats; f.wide=wide; f.round=wide*q.blunt; f.slope=slope; f.hull=q.hull; f.land=q.land; f.cabin=q.cabin; f.front=q.front; f.force=q.force; f.skin=q.skin; if (2*wide>k.hood*.94) return no("too wide for the hood of their rocket");
    const bool flat=q.front==Front::Flat, opens=q.front==Front::Opens; const auto hull=q.hull;
    if (k.craft>=0 && int(hull)!=k.craft) return no("not their craft"); if (hull==Hull::Steel && !t.steel) return no("no metal"); if (hull==Hull::Living && !t.living) return no("they grow nothing that large"); if (w.pressure<500) return no("no air to fall through"); if (q.land==Land::Jets && !t.fuel) return no("they have nothing to burn"); if (q.force==Force::Burns && !t.fuel && !t.living) return no("they have nothing to burn"); if (q.skin==Skin::Wets && hull==Hull::Steel) return no("metal has no pores"); if (flat!=(q.land==Land::Wings) && q.land==Land::Wings) return no("no wings to glide on"); if (opens && q.skin==Skin::Burns) return no("a folded skin is too thin to be eaten"); if (q.force==Force::Cells && !q.shed) return no("no room for cells");
    const double small=p.kg/65, H=rocketry::airScale(w), v=std::sqrt(w.gravity*w.radius), air=w.pressure*w.molar/(rocketry::kGas*w.temperature); f.hatch=p.tall*.24+.06;
    // How steep it comes in: under 1.6 degrees it would skip out again; one that is borne by the air sinks as slowly as it likes. What bodies bear lying down is five times their own weight, assumed.
    const double steep=1.6*kPi/180, glide=1.1; f.press=flat ? w.gravity*std::sqrt(1+1/(glide*glide)) : v*v*std::sin(steep)/(2*std::exp(1.)*H); if (f.press>5*p.weight) return no("the fall would crush them");
    const double ve=2900, off=std::exp(320/ve)-1; double mass=1200, room=seats*1.9*small+.5; bool settled=false; const double strong=detail::strong(hull,t);      // 320 m/s: to the station, away from it and down
    if (q.cabin==Cabin::Bubbles) { f.around=flat ? std::min(q.around,3) : q.around; f.rows=q.rows; f.deep=0; f.ball=flat ? wide*.80/f.around : wide*detail::share(f.around); if (2*f.ball<p.tall*.8) return no("the balls are too small for one of them"); }
    for (int i=0;i<60 && !settled;++i) {
        const double fuel=mass*off, power=seats*250*small+300, dark=power*2400/4e5*1.5, days=power*k.days*86400; const bool light=q.force==Force::Cells; f.cells=light ? power/.62*1.25/(k.flux*(t.living ? .16 : .25))*2.2 : 0;      // cells lie round the hull: a third of them sees the star
        // Burnt cold, half of what is in their fuel comes out as force: some 5 MJ a kilogram; what eats sugar gets half of that. A stack for it: 60 W a kilogram.
        const double own=q.force==Force::Burns ? days/(t.fuel ? 5e6 : 2.6e6) : 0; f.feed=own; const double stores=q.force==Force::Store ? days/4e5 : q.force==Force::Burns ? own*1.1+power/60 : 0;
        double inside=room+(q.shed ? 0 : fuel/1000*1.25+stores/1500); f.fuel=fuel; const double tan_=std::tan(slope); double top=wide, side, front, balls=1;
        if (q.cabin==Cabin::Bubbles) {      // balls that share a door are cut a little: 1.7 of their radius from row to row
            const double b=f.ball, holds=f.around*f.rows*4.19*b*b*b*.93; if (holds<inside) return no("too narrow for its folk"); if (holds>inside*2.2) return no("empty rooms"); balls=f.around*f.rows; f.tall=2*b+(f.rows-1)*1.7*b; side=balls*4*kPi*b*b*.86; inside=holds; if (flat) { f.deep=b*1.12; f.tall=f.tall*1.12+wide*.9; }
        } else {      // As tall as its room asks for, a quarter of it lost in the corners.
            if (flat) return no("a flat wall would bulge"); const auto held=[&](double h) { const double r=wide-h*tan_; return kPi*h/3*(wide*wide+wide*r+r*r)*.75; }; const double most=tan_>1e-6 ? (wide-f.hatch)/tan_ : wide*4; if (held(std::min(most,wide*4))<inside) return no("too narrow for its folk"); double lo=0, hi=std::min(most,wide*4); for (int j=0;j<40;++j) (held((lo+hi)/2)<inside ? lo : hi)=(lo+hi)/2; f.tall=hi; top=wide-f.tall*tan_; side=kPi*(wide+top)*f.tall/std::cos(slope); inside/=.75; }
        if (f.tall<p.tall*.8) return no("too low to sit in"); const double S=2*wide*f.tall*.78; f.open=opens ? wide*q.open : wide; front=flat ? S*1.15 : opens ? kPi*f.open*f.open*1.12 : 2*kPi*f.round*f.cap();
        // It falls blunt end first and stays so as long as its middle lies nearer to that end than the middle of the ball the end is cut from.
        if (!flat && f.tall*.42>f.round*(opens ? q.open : 1)-f.cap()+f.open*.35) return no("it would turn over");
        const double fall=(q.shed ? mass-fuel*.75-f.shed*2*kPi*wide*9-(light ? dark : 0) : mass-fuel*.75-own*.9); double lasts, all, wind;
        if (flat) {      // It sinks as fast as the air bears it; hottest at 82 of a hundred of its first speed.
            const double load=fall*w.gravity/(S*.5); f.heat=1.74e-4*std::sqrt(load*2/3./(wide*.45))*v*v*.667; lasts=v/w.gravity*glide*.9; wind=load*.5; f.round=wide*.45; }
        else { const double drag=opens ? 1.5 : .9+.75*std::min(1.,1/q.blunt), beta=fall/(drag*kPi*f.open*f.open), thin=beta*std::sin(steep)/H, eff=opens ? f.open*.75 : 1/std::sqrt(1/(f.round*f.round)+1/(4.8*wide*wide)); f.heat=1.74e-4*std::sqrt(thin/eff)*v*v*v; lasts=2*H/(v*std::sin(steep)); wind=fall*f.press/(kPi*f.open*f.open); }
        all=f.heat*lasts*.6; f.glow=q.skin==Skin::Wets ? 380 : std::pow(f.heat/(.85*kWarm*(opens ? 1.6 : 1)),.25); if (q.skin==Skin::Glows && f.glow>(opens && hull!=Hull::Living ? 1500 : detail::hottest(hull))) return no("it would melt");      // a thin skin glows on both sides
        // What is eaten takes 25 MJ a kilogram with it, water 2.4; behind it, as behind what glows, something keeps the warmth from the folk. The dish bears the wind of the fall; what opens hangs on ribs that bend.
        const double lost=q.skin==Skin::Burns ? 1.6*all/2.5e7 : q.skin==Skin::Wets ? 1.3*all/2.4e6 : 0, keep_=q.skin==Skin::Wets ? 1.5 : 4.5*std::sqrt(lasts/200);
        if (opens) f.shield=front*(1.3+lost)+4*fall*f.press*(f.open-wide*.8)/std::max(strong,t.fibre.strong*.5/t.fibre.dense)+wide*wide*3; else f.shield=front*(lost+keep_+(flat ? 3+wind*wide*1.2/strong : wind*f.round*1.5/strong+3));
        const double lee=opens ? 0 : flat ? .35 : std::clamp((.44-slope)/.44,0.,1.), warm=std::min(f.glow/1800,1.), wall=side*(3+(q.cabin==Cabin::Bubbles && !flat && !opens ? 24 : 18)*lee*warm*(flat ? .5 : 1)), breath=std::max(.5*p.airPa,3e4), shell=(balls>1 || q.cabin==Cabin::Bubbles ? 1.5*1.25 : 3)*1.7*breath*inside*1.2/strong+(side+(opens ? 0 : front*.8))*(hull==Hull::Steel ? 7 : 5)+(flat ? S*1.1*4 : 0);      // walls that stand steep in the stream are heated too, assumed; in the shadow of what has opened nothing is
        double down; if (q.land==Land::Cloth) { f.cloth=std::max(0.,2*fall*w.gravity/(air*.8*49)-(opens ? kPi*f.open*f.open*1.5 : 0)); down=f.cloth*.09+(f.cloth>0 ? fall*.012 : 0); } else if (q.land==Land::Jets) { const double drop=std::sqrt(2*fall*w.gravity/(air*1.3*(flat ? S : kPi*f.open*f.open))); f.cloth=0; if (drop>300) return no("it falls too fast for jets"); down=fall*(std::exp(1.4*drop/ve)-1)*1.12+fall*.02; }      // 7 m/s at the ground
        else { const double fast=std::sqrt(2*fall*w.gravity/(air*S*.9)); f.cloth=0; if (fast>95) return no("it lands too fast"); down=fall*.045+S*1.5; }
        f.shed=q.shed ? std::max(f.cells/(2*kPi*wide),(fuel/1000+stores/1500)*1.3/(kPi*wide*wide*.5)) : 0; const double trunk=(light ? dark : stores)+(q.shed ? 2*kPi*wide*f.shed*9+60+f.cells*(t.film*4+.3) : 0);
        const double next=shell+f.shield+wall+down+trunk+fuel*1.06+seats*(p.kg*1.3+70*small)+190+f.hatch*f.hatch*350; settled=std::fabs(next-mass)<.2; mass=mass*.4+next*.6; if (mass>k.lot*3) return no("too heavy for their rocket");
    }
    if (!settled) return no("it grows without end"); if (mass>k.lot) return no("too heavy for their rocket");
    f.mass=mass; f.count=int(std::ceil(double(k.folk)/seats));      // all who live there can leave at once
    // Glowing skin lasts fifty flights, a folded one ten, one that is eaten is put on anew, a wet one is filled; the rest lasts ten falls into the sea or on the plain, fifty landings on wings; what is thrown away is bought each time.
    const Price of=hull==Hull::Steel ? kSteel : hull==Hull::Fibre ? kWoven : kAlive; const auto cost=[&](double kg, const Price& r) { return kg*(r.joules+joules(p,r.work)); }; const double gone=q.shed ? 2*kPi*wide*f.shed*9+60+f.cells*(t.film*4+.3) : 0, stays=std::max(mass-f.shield-gone-f.fuel-f.feed-seats*p.kg,0.); const double life=q.land==Land::Wings ? 50 : f.skin==Skin::Burns ? 10 : 20;
    // Those who wait at the station wait for its folk; each start fills its seats.
    f.trip=(mass*lift(y)+cost(stays*.5,of)/life+cost(stays*.5,kMachine)/life+cost(f.shield,f.skin==Skin::Burns ? kWoven : of)/(f.skin==Skin::Burns ? 1 : opens ? 10 : 50)+cost(gone,kMachine)+(f.fuel+f.feed)*2e6)/seats; f.can=true; return f;
}
namespace detail {
inline constexpr std::array<int,5> kRound{1,3,4,5,7};
/// Every kind of plan at sparse sizes, the best of each kind, then those that came near made better step by step.
inline std::array<Ferry,3> search(const Yard& y, const Task& k) {
    struct Kept { Plan plan; int seats=0; Ferry ferry; }; std::vector<Kept> kinds; long tried=0; const int most=(k.folk+2)/3; std::array<Ferry,3> won;
    const auto better=[&](Kept& at, int seats, const Plan& q) { if (seats<1 || seats>most) return false; const auto f=weigh(y,k,seats,q); ++tried; if (!f.can) { if (!at.ferry.can) at.ferry.why=f.why; return false; } if (at.ferry.can && f.trip>=at.ferry.trip) return false; at={q,seats,f}; return true; };
    for (int front=0;front<3;++front) for (int form=0;form<16;++form) for (int hull=0;hull<3;++hull) for (int skin=0;skin<3;++skin) for (int land=0;land<3;++land) for (int force=0;force<3;++force) for (int shed=0;shed<2;++shed) {
        Plan q; q.front=Front(front); q.cabin=form ? Cabin::Bubbles : Cabin::Drum; if (form) { q.around=kRound[std::size_t((form-1)%5)]; q.rows=(form-1)/5+1; } q.hull=Hull(hull); q.skin=Skin(skin); q.land=Land(land); q.force=Force(force); q.shed=shed!=0; q.blunt=1.25;
        if ((k.craft>=0 && hull!=k.craft) || (q.force==Force::Cells && !shed) || (hull==0 && !y.stuffs.steel) || (hull==2 && !y.stuffs.living) || (skin==2 && hull==0) || (front==2)!=(land==2) || (front==2 && (!form || shed)) || (front==1 && skin==1)) continue;
        Kept at; for (int seats=1;seats<=most;seats+=1+seats/3) for (double wide=k.hood*.469;wide>.4;wide/=1.17) { q.wide=wide; if (front==1) { for (double open:{1.6,2.6}) { q.open=open; better(at,seats,q); } } else if (front==0) { for (double blunt:{1.05,1.5,2.3}) for (double slope:{0.,.3}) { if (form && slope>0) continue; q.blunt=blunt; q.slope=slope; better(at,seats,q); } } else better(at,seats,q); }
        if (at.ferry.can) kinds.push_back(std::move(at)); else if (!won[std::size_t(front)].can) won[std::size_t(front)].why=at.ferry.why; }
    std::sort(kinds.begin(),kinds.end(),[](const Kept& a, const Kept& b) { return a.ferry.trip<b.ferry.trip; }); std::array<int,3> done{};
    for (auto& at:kinds) { const std::size_t front=std::size_t(at.plan.front); if (++done[front]>12) continue; for (double step=1.1;step>1.01;) { const Kept was=at; bool moved=false; for (double by:{step,1/step}) { Plan q=was.plan; q.wide*=by; moved|=better(at,was.seats,q); q=was.plan; q.blunt=std::max(1.02,q.blunt*by); moved|=better(at,was.seats,q); q=was.plan; q.open=std::max(1.,q.open*by); moved|=better(at,was.seats,q); q=was.plan; q.slope=std::max(0.,q.slope+(by-1)*.6); if (q.cabin==Cabin::Drum) moved|=better(at,was.seats,q); moved|=better(at,was.seats+(by>1 ? 1 : -1),was.plan); q=was.plan; q.wide*=by; moved|=better(at,was.seats+(by>1 ? 1 : -1),q); } if (!moved) step=std::sqrt(step); }
        if (!won[front].can || at.ferry.trip<won[front].trip) won[front]=at.ferry; }
    for (std::size_t i=0;i<3;++i) { won[i].tried=tried; won[i].front=Front(i); } return won;
}
} // namespace detail
/// The best of each front (Front): what does not go says why.
inline std::array<Ferry,3> fronts(const Yard& y, const Task& k) { return detail::search(y,k); }
/// The cheapest for a head there and home. No more than a third of a home is changed at once, or nobody would be left who knows it, assumed.
inline Ferry design(const Yard& y, const Task& k) { const auto all=fronts(y,k); const Ferry* o=&all[0]; for (const auto& f:all) if (f.can && (!o->can || f.trip<o->trip)) o=&f; return *o; }

namespace detail {
/// Points on the rim of a craft that waits, at its roof, its middle and its end: a wide low one reaches farther than the rod with round ends that stands for it.
inline std::array<shipform::V,36> rim(const Ferry& f, shipform::V at, shipform::V out) { using namespace shipform; std::array<V,36> o; const V x=std::fabs(out.z)<.9 ? unit(shipform::cross(out,V{0,0,1})) : unit(shipform::cross(out,V{1,0,0})), y=shipform::cross(out,x); for (int j=0;j<3;++j) for (int i=0;i<12;++i) { const double a=i*shipwright::kPi/6, r=f.wide*(j==0 && f.cabin==Cabin::Drum ? .75 : 1.06); o[std::size_t(j*12+i)]=at+out*(j==0 ? .4 : j==1 ? .3+f.tall*.6 : .3+f.tall)+x*(r*std::cos(a))+y*(r*std::sin(a)); } return o; }
inline bool within(const Ferry& f, shipform::V at, shipform::V out, shipform::V p, double room) { const auto d=p-at; const double h=dot(d,out), r=shipform::length(d-out*h); return h>.3-room && h<f.length()+.3+room && r<f.wide*1.06+room; }
}
/// Where at a home in orbit they can wait: places on what stands still there, with a free way out. at: of its hatch; out: from the wall.
struct Berth { shipform::V at, out; };
/// All of them, and the neck they need where too little of the home stands still: a tube on the axis it turns about. As far as `ring` it turns with the home, there a bearing holds the rest still, out past everything that turns. r: 0, no neck; kg.
struct Quay { std::vector<Berth> berths; shipform::V from, ring, to; double r=0, mass=0; };
inline Quay quay(const shipform::Form& home, const Ferry& f) {
    using namespace shipform; Quay won; auto& o=won.berths; const int most=f.count; const double R=f.wide*1.06+.35, L=f.length()+1; double inner=1e300, outer=0, low=1e300, high=-1e300, sheet=0, begins=home.start; for (const auto& b:home.bodies) if (b.turns) { const V p=shipform::detail::foot(b), q=shipform::detail::head(b); const double r=b.r+b.skin; inner=std::min(inner,std::max(0.,shipform::detail::between(p,q,V{0,0,-1e4},V{0,0,1e4})-r)); outer=std::max(outer,std::max(std::hypot(p.x,p.y),std::hypot(q.x,q.y))+r); low=std::min(low,std::min(p.z,q.z)-r); high=std::max(high,std::max(p.z,q.z)+r); }
    for (const auto& b:home.bars) if (b.group==1) for (const V& p:{b.a,b.b}) { inner=std::min(inner,std::hypot(p.x,p.y)); low=std::min(low,p.z); high=std::max(high,p.z); outer=std::max(outer,std::hypot(p.x,p.y)); } for (const auto& s:home.sheets) for (const V& p:s.rim) { sheet=std::max(sheet,std::hypot(p.x,p.z)); begins=std::min(begins,std::fabs(p.y)); }
    const auto free=[&](V at, V out, const Body* own) {
        for (const V& p:ferry::detail::rim(f,at,out)) { for (const auto& e:home.bodies) if (!e.turns && shipform::detail::between(p,p+out*.01,shipform::detail::foot(e),shipform::detail::head(e))<e.r+e.skin+(&e==own ? 0 : .3)) return false; for (const auto& e:o) if (ferry::detail::within(f,e.at,e.out,p,.4)) return false; for (const auto& e:home.bars) if (e.group!=1 && e.group!=2 && shipform::detail::between(p,p+out*.01,e.a,e.b)<e.r+.15) return false; const double r=std::hypot(p.x,p.y); if (p.z>low-.3 && p.z<high+.3 && r>inner-.3 && r<outer+.3) return false; }
        for (const auto& e:o) for (const V& p:ferry::detail::rim(f,e.at,e.out)) if (ferry::detail::within(f,at,out,p,.4)) return false; const V a=at+out*(R+.05), b=at+out*std::max(L-R,R+.06); for (const auto& e:home.bodies) if (&e!=own && !e.turns && shipform::detail::between(a,b,shipform::detail::foot(e),shipform::detail::head(e))<e.r+e.skin+R) return false;
        for (const auto& e:home.bars) if (e.group!=1 && e.group!=2 && shipform::detail::between(a,b,e.a,e.b)<e.r+R*.98) return false;
        for (int i=0;i<=12;++i) { const V p=a+(b-a)*(i/12.); const double r=std::hypot(p.x,p.y); if (p.z>low-R && p.z<high+R && r>inner-R && r<outer+R) return false; if (sheet>0 && std::fabs(p.y)>begins-R && std::hypot(p.x,p.z-home.boom)<sheet+R) return false; for (const auto& s:home.fins) { V c; double far=0; for (const V& q:s.rim) c=c+q*(1./double(s.rim.size())); for (const V& q:s.rim) far=std::max(far,length(q-c)); const V d=p-c; const double off=std::fabs(dot(d,unit(s.face))); if (off<R && length(d)<far+R) return false; } }
        for (const auto& e:o) if (shipform::detail::between(a,b,e.at+e.out*(R+.05),e.at+e.out*std::max(L-R,R+.06))<2*R) return false; return true; };
    // First the ends, then the sides of the holds, and what stands still besides them.
    for (int pass=0;pass<2;++pass) for (const auto& b:home.bodies) { if (b.turns || (b.kind==P::Hold)!=(pass==0)) continue; const V x=std::fabs(b.axis.z)<.9 ? unit(cross(b.axis,V{0,0,1})) : V{1,0,0}, y=cross(b.axis,x); const double r=b.r+b.skin; if (r<f.hatch*1.1) continue;
        for (double g:{1.,-1.}) if (int(o.size())<most && free(b.at+b.axis*(g*(b.half+r)),b.axis*g,&b)) o.push_back({b.at+b.axis*(g*(b.half+r)),b.axis*g});
        const int rows=std::max(1,int(2*b.half/(2*R))+1); for (int j=0;j<rows;++j) for (int i=0;i<12;++i) { const double a=shipwright::kPi*i/6, h=rows==1 ? 0 : b.half*(2.*j/(rows-1)-1); const V d=x*std::cos(a)+y*std::sin(a), at=b.at+b.axis*h+d*r; if (int(o.size())<most && free(at,d,&b)) o.push_back({at,d}); } }
    if (int(o.size())>=most || !(outer>0)) return won;
    // The rest wait round a neck. Of all that hold enough the lightest: a thin one is long, a thick one short.
    const auto had=o; double least=1e300; auto keep=o; for (double g:{1.,-1.}) for (double thick=f.hatch+.3;thick<4;thick*=1.15) {
        o=had; const double edge=g>0 ? high : -low, gap=.4; double root=0; for (const auto& e:home.bodies) if (!e.turns && std::hypot(e.at.x,e.at.y)<e.r+thick) root=std::max(root,g*(g>0 ? std::max(shipform::detail::foot(e).z,shipform::detail::head(e).z) : std::min(shipform::detail::foot(e).z,shipform::detail::head(e).z))+e.r+e.skin);
        if (root>edge+1) continue;      // something stands there already
        const int round=thick+R>R*1.0001 ? int(shipwright::kPi/std::asin(R/(thick+R))+1e-9) : 0; double end=std::max(edge,root)+gap; bool fits=true;
        for (int row=0;row<12 && int(o.size())+1<most && fits;++row) { const double z=end+R; int got=0; for (int i=0;i<round && int(o.size())<most;++i) { const double a=2*shipwright::kPi*i/round+.3; const V d{std::cos(a),std::sin(a),0}, at=V{0,0,g*z}+d*thick; if (free(at,d,nullptr)) { o.push_back({at,d}); ++got; } } fits=got>0; end=z+R; }
        const V tip{0,0,g*(end+.2)}; if (int(o.size())<most && free(tip,{0,0,g},nullptr)) o.push_back({tip,{0,0,g}}); if (int(o.size())<most) continue; bool open=true; for (const auto& e:home.bodies) if (!e.turns && std::hypot(e.at.x,e.at.y)>=e.r+thick && shipform::detail::between({0,0,g*root},tip,shipform::detail::foot(e),shipform::detail::head(e))<e.r+e.skin+thick) open=false;
        for (const auto& e:home.bars) if (e.group!=1 && !(std::hypot(e.a.x,e.a.y)<.1 && std::hypot(e.b.x,e.b.y)<.1 && thick>e.r+.6) && shipform::detail::between({0,0,g*std::max(edge,root)},tip,e.a,e.b)<e.r+thick) open=false; if (!open) continue;      // it may sit round the arm of the sheets as a sleeve with a way through
        const double kg=2*shipwright::kPi*thick*(end-root)*14+shipwright::kPi*thick*thick*30+400*thick; if (kg<least) { least=kg; keep=o; won.from={0,0,g*root}; won.ring={0,0,g*std::max(edge,root)}; won.to=tip; won.r=thick; won.mass=kg; } }      // 14 kg/m2 with what lies in the wall, and a bearing that must not leak, assumed
    o=keep; return won;
}

/// The first thing they put up. It only has to be heard, whichever way it tumbles: a ball, for that has the least skin round what it holds, and two pairs of rods. wave: m; watts: into the rods; rod: m, a quarter of a wave; shine: how much more light its skin takes in than warmth it gives off.
struct First { double wave=0, watts=0, ball=0, rod=0, thick=0, mass=0, cells=0, store=0, shine=0; bool lives=false; };      // ball: radius; thick: radius of a rod; cells: m2 on its skin; store: kg; lives: by the light, not by what it brought
inline First first(const Yard& y, double flux=1361, double low=5e5, double dark=.38) {
    First best; best.mass=1e300; const auto& t=y.stuffs; const double far=std::sqrt(2*y.home.radius*low+low*low), boltz=1.380649e-23, days=21, perM2=flux*(t.living ? .16 : .25)/4*(1-dark);      // three weeks tell how the air up there brakes it
    const double stiff=t.steel ? 7e10 : t.living ? 1.4e10 : 6e10, dense=t.steel ? 2700 : t.living ? 900 : 1600;
    for (double wave=.2;wave<15;wave*=1.03) for (int light=0;light<2;++light) {      // longer waves do not come through the upper air, assumed as here
        First o; o.wave=wave; o.lives=light!=0; o.rod=wave/4; const double sky=60*std::pow(wave,2.55)+600;      // K: the galaxy, and a plain ear made by hand
        o.watts=std::max(20*boltz*sky*3000*std::pow(4*kPi*far/wave,2)*4,1e-3); const double draws=o.watts/.35+.15;      // twenty times over the noise, four times for how it turns; works drink a little too
        o.cells=light ? draws/perM2 : 0; o.store=light ? draws*2400/4e5*4 : draws*days*86400/4e5; o.thick=std::max(std::pow(4*dense*3*std::pow(o.rod,4)/(stiff*.02)*1.,.5)*.05,.002);      // a rod stiff enough to sway no more than a fiftieth of itself when it tumbles
        const double works=6+o.store, room=works/700/.6+.004; o.ball=std::max(std::cbrt(room*3/(4*kPi)),std::sqrt(o.cells/(4*kPi*.5))); const double skin=4*kPi*o.ball*o.ball; o.mass=works+skin*(t.steel ? 5.4 : 3.6)+4*o.rod*kPi*o.thick*o.thick*dense*2+o.cells*2.5; if (o.mass<best.mass) best=o; }
    best.shine=kWarm*std::pow(290,4.)*4/(flux*(1-dark)); return best;
}
/// The numbers of both as rows, to be kept with the planet.
inline std::vector<double> pack(const Ferry& f) { return {double(f.seats),double(f.count),f.wide,f.round,f.slope,f.tall,f.hatch,f.shed,f.cells,double(f.skin),double(f.land),double(f.hull),f.mass,f.trip,double(f.cabin),double(f.front),double(f.force),f.open,f.ball,f.deep,double(f.around),double(f.rows)}; }
inline Ferry unpack(const std::vector<double>& v) { Ferry f; if (v.size()<22 || !(v[2]>0)) return f; f.can=true; f.seats=int(v[0]); f.count=int(v[1]); f.wide=v[2]; f.round=v[3]; f.slope=v[4]; f.tall=v[5]; f.hatch=v[6]; f.shed=v[7]; f.cells=v[8]; f.skin=Skin(int(v[9])); f.land=Land(int(v[10])); f.hull=Hull(int(v[11])); f.mass=v[12]; f.trip=v[13]; f.cabin=Cabin(int(v[14])); f.front=Front(int(v[15])); f.force=Force(int(v[16])); f.open=v[17]; f.ball=v[18]; f.deep=v[19]; f.around=int(v[20]); f.rows=int(v[21]); return f; }
inline std::vector<double> pack(const First& o) { return {o.ball,o.rod,o.thick,o.cells,o.shine,o.mass,o.watts,o.wave,double(o.lives)}; }
inline First firstOf(const std::vector<double>& v) { First o; if (v.size()<9) return o; o.ball=v[0]; o.rod=v[1]; o.thick=v[2]; o.cells=v[3]; o.shine=v[4]; o.mass=v[5]; o.watts=v[6]; o.wave=v[7]; o.lives=v[8]!=0; return o; }
} // namespace aiverse::genesis::ferry
