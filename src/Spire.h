#pragma once
// GENESIS, a trunk that is built: what has to stand under things that hang high, once no tree bears them any more. Nothing here knows a tower. Asked is only that
// so many kilograms with so much wind on them stay so high; found is, level by level, how far out the matter lies and how thick, of what stuff, and how wide and
// deep it stands in the ground. No breadth is told as a share of the height: that a high one stands on a wide foot comes from the storm that wants to turn it over,
// from the weight that holds it down and from what the ground bears. Two that stand near may hold each other: the storm then presses the one and lifts the
// other, and their feet may become one.
//
//   const spire::Site site{place,body,time};
//   const auto s=spire::raise(site,{{40,9000,30},{28,9000,30}},42);       // what hangs: metres up, kg, m2 against the wind; how high it goes itself
//   s.foot, s.deep, s.at[k].r, s.at[k].wall, s.hours, s.kg, s.stuff;       // s.no: why it cannot be
//   const auto g=spire::group(site,loads,42,landHours);                    // the same in a stand of them: how far apart, tied at how many heights, feet grown together or not
//
// Physical: bending, pressing, bowing out of a thin wall, leaning under its own weight, wind that grows with the height, shaking, bearing and tilting of the ground
// (Terzaghi, Vesic) with the soils of Dig.h. Hours of bare hands and the stuffs of a year as in Shelter.h. Rough: a beam, not a body of cells; a round one.
// No engine, no files, no chance. Five to twenty thousandths of a second each.
#include "DetMath.h"
#include "Dig.h"
#include "Fabric.h"
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::spire {
using shelter::Fabric; using shelter::kPi; using shelter::kNone; using shelter::kFabrics;
inline constexpr int kLevels=24, kKnots=7;
inline double power(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }

struct Site { const shelter::Place& place; const shelter::Body& body; const shelter::Time& time; };
/// Something that hangs there: metres from the ground, kilograms, square metres against the wind, metres its weight lies to one side.
struct Load { double z=10, kg=1000, faceM2=10, asideM=0; };
/// n others about it at that distance, tied to it at so many heights: 0, it stands alone.
struct Ties { double apartM=0; int ties=0; int about=4; };
enum class No : std::uint8_t { None, Stuff, Weak, Ground };
struct Level { double z=0, r=0, wall=0; };
/// at: from the ground up, r to the outside; foot: radius of what stands in the ground, deep: how far under it, flare: how high the foot spreads above that; hours: once, all of it; lean: metres the top gives in a storm;
/// presses: Pa on the ground; lasts: years; holds: 0..1, how near to breaking where it is nearest; tieKg: of the ties that are its own share.
struct Spire { No no=No::None; std::array<Level,kLevels+1> at{}; Fabric stuff=Fabric::Stone, footed=Fabric::Stone; double high=0, foot=0, deep=0, flare=0, kg=0, footKg=0, tieKg=0, hours=0, lean=0, presses=0, lasts=0, holds=0; bool rock=false; bool stands() const { return no==No::None; }
    double r(double z) const { const double t=std::clamp(z/std::max(high,1e-9),0.,1.)*kLevels; const int i=std::min(int(t),kLevels-1); return at[std::size_t(i)].r+(at[std::size_t(i+1)].r-at[std::size_t(i)].r)*(t-i); } };

namespace detail {
struct Stuff { Fabric f; double press, pull, dense, stiff, hours, least, lasts; };
/// Hours for a kilogram brought there and worked, 1e18: they do not have it.
inline double price(const Site& s, Fabric f) { const auto& t=s.time; const double h=t.price[std::size_t(f)]; if (!(h<kNone)) return 1e18; return h*1.4+2*t.haulKm*1000/(s.body.walkMps*3600*std::max(s.body.loadKg,1.))*(f==Fabric::Earth ? .15 : f==Fabric::Cast ? .3 : f==Fabric::Grown ? .1 : 1)/std::sqrt(std::max(t.speed,1.)); }
/// What may stand up high by itself. Poles are bound to each other and give at the bindings: half their strength.
inline std::vector<Stuff> have(const Site& s) { std::vector<Stuff> o; const double wet=nation::Ground::ramp(100,900,s.place.rainMm); for (Fabric f:{Fabric::Pole,Fabric::Earth,Fabric::Stone,Fabric::Ice,Fabric::Cast,Fabric::Grown,Fabric::Iron,Fabric::Carbon}) { const double h=price(s,f); if (h>=1e17) continue; if (f==Fabric::Ice && s.place.warmC+s.place.seasonC>-2) continue; const auto& m=shelter::matter(int(f)); const double bound=f==Fabric::Pole ? .5 : 1, sure=m.pull<m.press*.1 ? 3 : 2;
        o.push_back({f,m.press*bound/sure,m.pull*bound/sure,m.dense,fabric::kPhysics[std::size_t(shelter::kKind[std::size_t(f)])].stiff*1e9*bound,h,m.least,m.dry+(m.wet-m.dry)*wet}); } return o; }
/// Joules a kilogram takes on its way up are paid by arms, a third of it in vain, or by a machine if there is one.
inline double lift(const Site& s) { const double arms=s.time.hand/(75*.3*3600)*s.place.gravity, engine=s.time.lifts && s.time.fuelHours<kNone ? s.place.gravity/.25/1e6*s.time.fuelHours+arms*.05 : 1e18; return std::min(arms,engine); }
inline double blows(const shelter::Place& p, double z) { const double v=p.stormMps*power(std::max(z,3.)/10,.16); return .5*p.airDense*v*v; }

struct Footing { double r=0, deep=0, flare=0, kg=0, hours=1e18, presses=0; bool rock=false; };
/// The least that keeps it: N newtons down, H sideways, M turning it over, at the ground, on a stem of radius r0, its middle so high. together: the turning is taken by those it is tied to.
inline Footing footing(const Site& s, double N, double H, double M, double r0, double middle, double price, double dense) {
    Footing best; const auto& p=s.place; const double g=p.gravity; const auto tool=s.time.hand>6 ? dig::Tool::Metal : dig::Tool::Stick; const double digging=dig::hours(dig::soil(dig::Kind::Loam),{s.body.kg,s.body.heightM,s.body.loadKg,s.body.walkMps},tool,{1.5,25,0},g/9.81).all()*s.time.byHand(.8);
    const double wet=p.waterM>=0 ? p.waterM : 8*(1-nation::Ground::ramp(200,1500,p.rainMm))+1; double was=0;
    for (double d:{.5,1.,1.7,3.,5.,8.,12.}) { bool rock=false; if (d>=p.soilM) { if (was>=p.soilM) break; d=std::max(p.soilM,.2); rock=true; } was=d; const auto soil=rock ? dig::soil(dig::Kind::Rock) : wet<d+2 ? dig::soaked(dig::soil(dig::Kind::Loam)) : dig::soil(dig::Kind::Loam);
        const double f=soil.friction, k=f+std::sqrt(1+f*f), Nq=dmath::exp(kPi*f)*k*k, Nc=(Nq-1)/f, Ng=2*(Nq+1)*f, turning=M+H*d;
        double lo=r0, hi=r0; const auto holds=[&](double R, Footing* out) { const double flare=std::max(.3,(R-r0)*1.2), V=kPi/3*flare*(R*R+R*r0+r0*r0), own=V*dense, all=N+own*g, e=turning/all; if (e>R*.5) return false; const double c=dmath::atan2(std::sqrt(R*R-e*e),e), area=2*(R*R*c-e*std::sqrt(R*R-e*e)), pa=all/area, bears=1.3*soil.cohesion*Nc+(rock ? 0 : 1650*g*d*Nq)+.6*soil.density*g*(R-e)*Ng; if (pa>bears/3) return false;
            if (!rock) { const double shear=60*bears/2.6, stiff=8*shear*R*R*R/(3*.7); if (all*std::max(middle,.1)>.25*stiff) return false; }       // ground gives: what leans must not lean further by itself; its stiffness is sixty times what it bears
            if (out) { out->r=R; out->deep=d; out->flare=flare; out->kg=own; out->presses=pa; out->rock=rock; out->hours=own*price+kPi*R*R*d*digging; } return true; };
        for (int i=0;i<60 && !holds(hi,nullptr);++i) hi*=1.25; if (!holds(hi,nullptr)) continue; for (int i=0;i<18;++i) { const double m=.5*(lo+hi); (holds(m,nullptr) ? hi : lo)=m; } Footing now; holds(hi,&now); if (now.hours<best.hours) best=now; if (rock) break; }
    return best;
}
/// One of a stuff with those radii at its knots: what every level needs, from the top down.
inline double weigh(const Site& s, const std::vector<Load>& hangs, double high, const std::array<double,kKnots>& knots, const Stuff& q, double footPrice, double footDense, const Ties& ties, Spire& o) {
    const auto& p=s.place; const double g=p.gravity, dz=high/kLevels, up=lift(s); std::array<double,kLevels+1> r{}, ei{}, M{}, N{}; for (int i=0;i<=kLevels;++i) { const double t=double(i)/kLevels*(kKnots-1); const int j=std::min(int(t),kKnots-2); r[std::size_t(i)]=knots[std::size_t(j)]+(knots[std::size_t(j+1)]-knots[std::size_t(j)])*(t-j); }
    const bool tied=ties.ties>0 && ties.apartM>0; const double bay=tied ? high/ties.ties : 0, pairs=std::max(1.,ties.about/2.); double leans=1, hours=0, V=0, W=0, turn=0, mid=0;
    for (int go=0;go<3;++go) {
        hours=0; o.kg=0; o.holds=0; mid=0; double push=0, down=0, shakes=0, bend=0, quake=0; std::vector<char> done(hangs.size(),0); const double sideways=p.quake*g*(1+high/60>2 ? .6 : 1);       // what rocks slowly is shaken less
        for (int i=kLevels;i>=0;--i) { const auto k=std::size_t(i); const double z=i*dz, last=i<kLevels ? dz : 0; bend+=push*last; quake+=shakes*last; for (std::size_t h=0;h<hangs.size();++h) if (!done[h] && hangs[h].z>=z-dz*.5) { done[h]=1; const auto& l=hangs[h]; push+=blows(p,l.z)*1.2*l.faceM2; down+=l.kg*g; shakes+=l.kg*sideways; bend+=l.kg*g*l.asideM; mid+=l.kg*l.z; }
            if (i<kLevels) { const double f=blows(p,z+dz/2)*.7*(r[k]+r[k+1])*dz; push+=f; bend+=f*dz/2; }
            const double all=std::max(bend,quake)*leans, side=std::max(push,shakes); double m=all, n=down; if (tied) { m=side*bay*.5; if (m>all) m=all; n=down+(all-m)/(ties.apartM*pairs); }
            const double R=r[k]; const auto ok=[&](double w, double* near_) { const double in=std::max(0.,R-w), A=kPi*(R*R-in*in), I=kPi/4*(R*R*R*R-in*in*in*in), a=n/A, b=m*R/I, thin=.2*q.stiff*w/R, most=std::min(q.press,thin); double pulls=b-(tied ? down-(all-m)/(ties.apartM*pairs) : n)/A; if (near_) *near_=std::max((a+b)/most,pulls/q.pull); return a+b<=most && pulls<=q.pull; };
            double lo=std::min(q.least,R), hi=R; if (!ok(R,nullptr)) return 1e18; if (ok(lo,nullptr)) hi=lo; else for (int j=0;j<16;++j) { const double w=.5*(lo+hi); (ok(w,nullptr) ? hi : lo)=w; } double near_=0; ok(hi,&near_); o.holds=std::max(o.holds,std::min(near_,1.)); o.at[k]={z,R,hi}; const double in=R-hi; ei[k]=q.stiff*kPi/4*(R*R*R*R-in*in*in*in); M[k]=m; N[k]=down;
            if (i>0) { const double kg=kPi*(R*R-in*in)*dz*q.dense; o.kg+=kg; mid+=kg*z; down+=kg*g; shakes+=kg*sideways; hours+=kg*(q.hours+up*z); } V=side; W=down; turn=m; }
        // How far it leans in the storm, and how much more what stands on it then turns it over.
        double slope=0, y=0, more=0; std::array<double,kLevels+1> at{}; for (int i=0;i<kLevels;++i) { slope+=M[std::size_t(i)]/ei[std::size_t(i)]*dz*(tied ? .35 : 1); y+=slope*dz; at[std::size_t(i+1)]=y; } for (int i=0;i<kLevels;++i) more+=N[std::size_t(i)]*(at[std::size_t(i+1)]-at[std::size_t(i)]); o.lean=y; const double part=more/std::max(turn,1.); if (part>.4) return 1e18; leans=1/(1-part); }
    if (tied) { const double l=ties.apartM, m=V*bay*.5, deep=l/8; double own=0; for (int go=0;go<4;++go) { const double M2=m+own*g*l/8+100*g*l*l/8; own=2*M2/(deep*std::max(q.pull,1.))*l*q.dense; if (own>1e9) return 1e18; } o.tieKg=own*ties.ties*ties.about*.5; hours+=o.tieKg*(q.hours+up*high*.5); o.kg+=o.tieKg; W+=o.tieKg*g; }       // GIVEN(tied): a tie is an eighth as deep as long, pressed above and pulled below
    const auto f=footing(s,W,V,turn,r[0],mid*g/std::max(W,1.),footPrice,footDense); if (f.hours>=1e17) return 1e18; o.foot=f.r; o.deep=f.deep; o.flare=f.flare; o.footKg=f.kg; o.presses=f.presses; o.rock=f.rock; hours+=f.hours; o.high=high; o.stuff=q.f; o.lasts=q.lasts; return o.hours=hours; }
}

/// The cheapest that holds all this. inside: metres that have to be free in it, for whoever goes up within; landHours: a year for a m2 of ground it stands on.
inline Spire raise(const Site& s, const std::vector<Load>& hangs, double high, const Ties& ties={}, double inside=0, double landHours=0) {
    Spire best; best.no=No::Stuff; double least=1e18; const auto all=detail::have(s); if (all.empty()) return best; best.no=No::Weak; double footPrice=1e18, footDense=2300; Fabric footed=Fabric::Stone; for (Fabric f:{Fabric::Stone,Fabric::Cast}) if (const double h=detail::price(s,f); h<footPrice) { footPrice=h; footDense=shelter::matter(int(f)).dense; footed=f; }
    for (const auto& q:all) { double price=footPrice, dense=footDense; Fabric below=footed; if (price>1e17) { price=q.hours; dense=q.dense; below=q.f; } const double pays=1/std::max(q.lasts,.5)+1/std::max(std::min(s.time.patience,std::max(s.time.stay,.5)),.1), thin=std::max(inside*.5+q.least,.03);
        const auto told=[&](const std::array<double,kKnots>& k, Spire& o) { o=Spire{}; const double h=detail::weigh(s,hangs,high,k,q,price,dense,ties,o); return h>=1e17 ? 1e18 : h*pays+landHours*kPi*o.foot*o.foot; };
        // From one that is as wide as high things of any stuff might be, down and up, knot by knot.
        std::array<double,kKnots> k{}; Spire o; double now=1e18; for (double w=high*.004+.04;w<high*.5+1;w*=1.45) for (double t:{1.,.6,.3}) { std::array<double,kKnots> a{}; for (int i=0;i<kKnots;++i) a[std::size_t(i)]=std::max(thin,w*(1-(1-t)*i/(kKnots-1.))); Spire b; if (const double v=told(a,b); v<now) { now=v; k=a; o=b; } } if (now>=1e17) continue;
        for (double step=.35;step>.02;step*=.6) for (int i=-1;i<kKnots;++i) for (double e:{1+step,1/(1+step)}) for (int go=0;go<4;++go) { auto a=k; for (int j=0;j<kKnots;++j) if (i<0 || i==j) a[std::size_t(j)]=std::max(thin,a[std::size_t(j)]*e); Spire b; const double v=told(a,b); if (v>=now) break; now=v; k=a; o=b; }
        if (now<least) { least=now; best=o; best.footed=below; } }
    return best;
}
/// Hours a year such a one costs, with the ground it stands on.
inline double yearly(const Site& s, const Spire& o, double landHours) { return o.stands() ? o.hours*(1/std::max(o.lasts,.5)+1/std::max(std::min(s.time.patience,std::max(s.time.stay,.5)),.1))+landHours*kPi*o.foot*o.foot : 1e18; }

/// One of many that stand about each other. grown: their feet have met and are one; spared: hours a year against standing alone.
struct Group { Spire one; Ties ties; bool grown=false; double year=1e18, alone=1e18, spared=0; };
/// How far apart they stand and whether they hold each other, whatever leaves most. least: metres they need between them for what hangs there; landHours: a year for a m2.
inline Group group(const Site& s, const std::vector<Load>& hangs, double high, double least, double landHours, double inside=0) {
    Group g; g.one=raise(s,hangs,high,{},inside,landHours); if (!g.one.stands() && g.one.no==No::Stuff) return g; const auto ground=[&](double apart) { return landHours*apart*apart; }; g.ties.apartM=std::max(least,g.one.stands() ? 2*g.one.foot : least); g.year=g.alone=g.one.stands() ? yearly(s,g.one,0)+ground(g.ties.apartM) : 1e18;
    for (double d=least;d<std::max(3*least,high*.6);d*=1.3) for (int n:{1,2,3,5,8}) { if (high/n<3) break; const Ties t{d,n,4}; auto o=raise(s,hangs,high,t,inside,0); if (!o.stands()) continue; const double v=yearly(s,o,0)+ground(d); if (v<g.year) { g.year=v; g.one=o; g.ties=t; } }
    g.grown=g.one.stands() && 2*g.one.foot>=g.ties.apartM; g.spared=g.alone<1e17 ? g.alone-g.year : 0; return g;
}
} // namespace aiverse::genesis::spire
