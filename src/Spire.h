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
//   const auto a=spire::stand(site,{{0,0,42,loads},{9,0,38,loads}},wish);  // several at places somebody chose: ways from one to the other, ropes, feet grown together, whatever pays; or nothing of it
//   const auto h=spire::heights(site,home,{.landHours=..});                // how many dwellings go over each other where ground costs so much, and how their stems stand
//   const auto g=spire::group(site,loads,42,least,landHours);              // the same in a stand of alike ones: how far apart too
//
// Several are reckoned as one frame: every stem, every tie and the ground under each foot bends and turns with all the others, in a storm from four sides. That a tie helps, how much,
// and which, comes out of that and is not said.
//
// Physical: bending, pressing, bowing out of a thin wall, a ring pressed flat by the wind, leaning under its own weight, wind that grows with the height, shaking, bearing and tilting of the ground
// (Terzaghi, Vesic) with the soils of Dig.h. Hours of bare hands and the stuffs of a year as in Shelter.h. Rough: a beam, not a body of cells; a round one.
// No engine, no files, no chance. Five to twenty thousandths of a second each.
#include "DetMath.h"
#include "Dig.h"
#include "Fabric.h"
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

namespace aiverse::genesis::spire {
using shelter::Fabric; using shelter::kPi; using shelter::kNone; using shelter::kFabrics;
inline constexpr int kLevels=24, kKnots=7;
inline double power(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }

struct Site { const shelter::Place& place; const shelter::Body& body; const shelter::Time& time; };
/// Something that hangs there: metres from the ground, kilograms, square metres against the wind, metres its weight lies to one side, metres it reaches out from the skin of the stem (what stands beside must leave it that room).
struct Load { double z=10, kg=1000, faceM2=10, asideM=0, reachM=0; };
/// n others about it at that distance, tied to it at so many heights: 0, it stands alone.
struct Ties { double apartM=0; int ties=0; int about=4; };
enum class No : std::uint8_t { None, Stuff, Weak, Ground };
struct Level { double z=0, r=0, wall=0; };
/// at: from the ground up, r to the outside; foot: radius of what stands in the ground, deep: how far under it, flare: how high the foot spreads above that; hours: once, all of it; lean: metres the top gives in a storm;
/// presses: Pa on the ground; lasts: years; holds: 0..1, how near to breaking where it is nearest; tieKg: of the ties that are its own share; roomM2: floor within, where there is room to stand; year: hours a year, where stand() has counted them.
struct Spire { No no=No::None; std::array<Level,kLevels+1> at{}; Fabric stuff=Fabric::Stone, footed=Fabric::Stone; double high=0, foot=0, deep=0, flare=0, kg=0, footKg=0, tieKg=0, hours=0, lean=0, presses=0, lasts=0, holds=0, roomM2=0, year=0; bool rock=false; bool stands() const { return no==No::None; }
    double r(double z) const { const double t=std::clamp(z/std::max(high,1e-9),0.,1.)*kLevels; const int i=std::min(int(t),kLevels-1); return at[std::size_t(i)].r+(at[std::size_t(i+1)].r-at[std::size_t(i)].r)*(t-i); } };

namespace detail {
struct Stuff { Fabric f; double press, pull, dense, stiff, hours, least, lasts; };
/// Hours for a kilogram brought there and worked, 1e18: they do not have it. Nothing is free: a price of 0 was never told (means::People leaves them so, dwellPrices() of examples/world/DwellSite.h fills them).
inline double price(const Site& s, Fabric f) { const auto& t=s.time; const double h=t.price[std::size_t(f)]; if (!(h<kNone) || h<=0) return 1e18; return h*1.4+2*t.haulKm*1000/(s.body.walkMps*3600*std::max(s.body.loadKg,1.))*(f==Fabric::Earth ? .15 : f==Fabric::Cast ? .3 : f==Fabric::Grown ? .1 : 1)/std::sqrt(std::max(t.speed,1.)); }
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
/// What gets wider upwards pushes itself apart where it begins to: N newtons on a wall that goes out by `out` m for every m up, more than the wall below it. A ring as high as one level has to hold it.
inline bool hangs(double N, double out, double wall, double dz, double pull) { return out<=0 || N*out/(2*kPi)<=pull*wall*dz; }
/// The least wall of a round one: wind presses it in front and draws at its sides, so a wide thin ring wants to go flat. Its bending is three tenths of pressure times radius squared, a metre of height at a time (ring theory; the same as chimneys are built by).
inline double ring(const Stuff& q, double press, double R) { return std::min(R,std::max(q.least,std::sqrt(1.8*press*R*R/q.pull))); }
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
            double lo=ring(q,blows(p,z),R), hi=R; if (!ok(R,nullptr)) return 1e18; if (ok(lo,nullptr)) hi=lo; else for (int j=0;j<16;++j) { const double w=.5*(lo+hi); (ok(w,nullptr) ? hi : lo)=w; } double near_=0; ok(hi,&near_); o.holds=std::max(o.holds,std::min(near_,1.)); o.at[k]={z,R,hi}; const double in=R-hi; ei[k]=q.stiff*kPi/4*(R*R*R*R-in*in*in*in); M[k]=m; N[k]=down;
            if (i>0 && !detail::hangs(n,(R-r[k-1])/dz,R-in,dz,q.pull)) return 1e18; if (i>0) { const double kg=kPi*(R*R-in*in)*dz*q.dense; o.kg+=kg; mid+=kg*z; down+=kg*g; shakes+=kg*sideways; hours+=kg*(q.hours+up*z); } V=side; W=down; turn=m; }
        // How far it leans in the storm, and how much more what stands on it then turns it over.
        double slope=0, y=0, more=0; std::array<double,kLevels+1> at{}; for (int i=0;i<kLevels;++i) { slope+=M[std::size_t(i)]/ei[std::size_t(i)]*dz*(tied ? .35 : 1); y+=slope*dz; at[std::size_t(i+1)]=y; } for (int i=0;i<kLevels;++i) more+=N[std::size_t(i)]*(at[std::size_t(i+1)]-at[std::size_t(i)]); o.lean=y; const double part=more/std::max(turn,1.); if (part>.4) return 1e18; leans=1/(1-part); }
    if (tied) { const double l=ties.apartM, m=V*bay*.5, deep=l/8; double own=0; for (int go=0;go<4;++go) { const double M2=m+own*g*l/8+100*g*l*l/8; own=2*M2/(deep*std::max(q.pull,1.))*l*q.dense; if (own>1e9) return 1e18; } o.tieKg=own*ties.ties*ties.about*.5; hours+=o.tieKg*(q.hours+up*high*.5); o.kg+=o.tieKg; W+=o.tieKg*g; }       // GIVEN(tied): a tie is an eighth as deep as long, pressed above and pulled below
    const auto f=footing(s,W,V,turn,r[0],mid*g/std::max(W,1.),footPrice,footDense); if (f.hours>=1e17) return 1e18; o.foot=f.r; o.deep=f.deep; o.flare=f.flare; o.footKg=f.kg; o.presses=f.presses; o.rock=f.rock; hours+=f.hours; o.high=high; o.stuff=q.f; o.lasts=q.lasts; return o.hours=hours; }
}

/// What floor within it is worth to them, hours a year for a m2, and how much of it they want: 0, none. Where it pays, the foot gets as wide as rooms are.
struct Rooms { double hours=0, wantM2=0; };
/// Floors one over the other where one can stand and lie down between the walls.
inline double within(const Site& s, const Spire& o) { const double storey=1.35*s.body.heightM, least=.55*s.body.heightM, dz=o.high/kLevels; double m2=0; for (int i=0;i<kLevels;++i) { const auto k=std::size_t(i); const double in=.5*(o.at[k].r-o.at[k].wall+o.at[k+1].r-o.at[k+1].wall); if (in>least) m2+=kPi*in*in*dz/storey; } return m2; }
/// The cheapest that holds all this. inside: metres that have to be free in it, for whoever goes up within; landHours: a year for a m2 of ground it stands on.
inline Spire raise(const Site& s, const std::vector<Load>& hangs, double high, const Ties& ties={}, double inside=0, double landHours=0, const Rooms& rooms={}) {
    Spire best; best.no=No::Stuff; double least=1e18; const auto all=detail::have(s); if (all.empty()) return best; best.no=No::Weak; double footPrice=1e18, footDense=2300; Fabric footed=Fabric::Stone; for (Fabric f:{Fabric::Stone,Fabric::Cast}) if (const double h=detail::price(s,f); h<footPrice) { footPrice=h; footDense=shelter::matter(int(f)).dense; footed=f; }
    for (const auto& q:all) { double price=footPrice, dense=footDense; Fabric below=footed; if (price>1e17) { price=q.hours; dense=q.dense; below=q.f; } const double pays=1/std::max(q.lasts,.5)+1/std::max(std::min(s.time.patience,std::max(s.time.stay,.5)),.1), thin=std::max(inside*.5+q.least,.03);
        const auto told=[&](const std::array<double,kKnots>& k, Spire& o) { o=Spire{}; const double h=detail::weigh(s,hangs,high,k,q,price,dense,ties,o); if (h>=1e17) return 1e18; o.roomM2=rooms.hours>0 ? within(s,o) : 0; return h*pays+landHours*kPi*o.foot*o.foot-rooms.hours*std::min(o.roomM2,rooms.wantM2); };
        // From one that is as wide as high things of any stuff might be, down and up, knot by knot.
        std::array<double,kKnots> k{}; Spire o; double now=1e18; for (double w=high*.004+.04;w<high*.5+1;w*=1.45) for (double t:{1.,.6,.3}) { std::array<double,kKnots> a{}; for (int i=0;i<kKnots;++i) a[std::size_t(i)]=std::max(thin,w*(1-(1-t)*i/(kKnots-1.))); Spire b; if (const double v=told(a,b); v<now) { now=v; k=a; o=b; } } if (now>=1e17) continue;
        for (double step=.35;step>.02;step*=.6) for (int i=-1;i<kKnots;++i) for (double e:{1+step,1/(1+step)}) for (int go=0;go<4;++go) { auto a=k; for (int j=0;j<kKnots;++j) if (i<0 || i==j) a[std::size_t(j)]=std::max(thin,a[std::size_t(j)]*e); Spire b; const double v=told(a,b); if (v>=now) break; now=v; k=a; o=b; }
        if (now<least) { least=now; best=o; best.footed=below; } }
    return best;
}
/// Hours a year such a one costs, with the ground it stands on.
inline double yearly(const Site& s, const Spire& o, double landHours) { return o.stands() ? o.hours*(1/std::max(o.lasts,.5)+1/std::max(std::min(s.time.patience,std::max(s.time.stay,.5)),.1))+landHours*kPi*o.foot*o.foot : 1e18; }

// ---- several -----------------------------------------------------------------------------------------------------------------------------------------------
/// Way: one goes over it, stiff; Rope: from one down to the foot of the other, only pulls, so it is stretched beforehand; Foot: a beam in the ground from foot to foot; Grown: there they are one body.
enum class Tie : std::uint8_t { Way, Rope, Foot, Grown };
struct Bond { int a=0, b=0; double z=0, low=0; Tie how=Tie::Way; Fabric stuff=Fabric::Pole; double deep=0, wide=0, kg=0, hours=0; };      // from a at z to b at low; deep, wide: m of what one sees; of a rope, its thickness
struct Spot { double x=0, y=0, high=20; std::vector<Load> hangs; double heads=0; };
/// calls: ways a day from one stem to the next that everybody goes; climbHoursM: for a metre up and down again, -1: as their body is, 0: they fly.
// GIVEN(calls): one way a day to those next door; by what they do there, once Dwell.h says it.
struct Wish { double inside=0, landHours=0, calls=1, climbHoursM=-1; Rooms rooms{}; };
/// year: hours a year of all, ground with it; alone: the same if every one stood by itself; spared: the difference; saves: of the year, ways they need not climb; grown: feet that met are one.
struct Stand { std::vector<Spire> all; std::vector<Bond> bonds; double hours=0, year=1e18, alone=1e18, spared=0, saves=0, lean=0, joined=0; bool grown=false; int tried=0; bool stands() const { return year<1e17; } };

namespace detail {
struct Vec { double x=0, y=0, z=0; }; inline double dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; } inline Vec cross(Vec a, Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
/// A frame of beams: every node shifts and turns, six ways. Skyline Cholesky.
struct Frame {
    static constexpr int kCases=4; struct Beam { int a, b; double E, A, I, J, L; Vec e, p, q; double I2; };       // I: bent in the plane of e and p, I2: of e and q
    std::vector<Vec> at; std::vector<Beam> beams; std::vector<std::array<double,6>> held; std::vector<std::array<std::array<double,6>,kCases>> u; std::vector<double> K; std::vector<int> first; std::vector<std::size_t> row;
    int node(Vec v) { at.push_back(v); held.push_back({}); return int(at.size())-1; }
    /// b<0: held by a point that does not move, at `far`.
    int beam(int a, int b, double E, double A, double I, double I2, double J, Vec far={}) { const Vec A_=at[std::size_t(a)], B=b<0 ? far : at[std::size_t(b)]; Vec d{B.x-A_.x,B.y-A_.y,B.z-A_.z}; const double L=std::max(std::sqrt(dot(d,d)),1e-6); d={d.x/L,d.y/L,d.z/L}; Vec p=std::fabs(d.z)<.9 ? Vec{-d.x*d.z,-d.y*d.z,1-d.z*d.z} : Vec{1-d.x*d.x,-d.x*d.y,-d.x*d.z}; const double l=std::sqrt(dot(p,p)); p={p.x/l,p.y/l,p.z/l}; beams.push_back({a,b,E,A,I,J,L,d,p,cross(d,p),I2}); return int(beams.size())-1; }
    /// Shifts of both ends in the ways of the beam: along; across and turned in the plane of p; the same of q; twisted.
    static void ways(const Beam& m, double (&w)[12][12]) { std::memset(w,0,sizeof w); const auto put=[&](int r, int c, Vec v) { w[r][c]=v.x; w[r][c+1]=v.y; w[r][c+2]=v.z; }; const Vec n{-m.p.x,-m.p.y,-m.p.z}; for (int k=0;k<2;++k) { put(k,6*k,m.e); put(2+2*k,6*k,m.p); put(3+2*k,6*k+3,m.q); put(6+2*k,6*k,m.q); put(7+2*k,6*k+3,n); put(10+k,6*k+3,m.e); } }
    static void bent(double E, double I, double L, double (&k)[4][4]) { const double a=E*I/(L*L*L); const double t[4][4]{{12,6*L,-12,6*L},{6*L,4*L*L,-6*L,2*L*L},{-12,-6*L,12,-6*L},{6*L,2*L*L,-6*L,4*L*L}}; for (int i=0;i<4;++i) for (int j=0;j<4;++j) k[i][j]=a*t[i][j]; }
    bool solve(const std::vector<std::array<std::array<double,6>,kCases>>& force) {
        const int n=int(at.size())*6; first.assign(std::size_t(n),0); for (int i=0;i<n;++i) first[std::size_t(i)]=i/6*6; for (const auto& m:beams) if (m.b>=0) { const int hi=std::max(m.a,m.b)*6, lo=std::min(m.a,m.b)*6; for (int k=0;k<6;++k) first[std::size_t(hi+k)]=std::min(first[std::size_t(hi+k)],lo); }
        row.assign(std::size_t(n)+1,0); for (int i=0;i<n;++i) row[std::size_t(i)+1]=row[std::size_t(i)]+std::size_t(i-first[std::size_t(i)]+1); K.assign(row[std::size_t(n)],0); const auto at_=[&](int i, int j) -> double& { return K[row[std::size_t(i)]+std::size_t(j-first[std::size_t(i)])]; };
        for (std::size_t i=0;i<held.size();++i) for (int k=0;k<6;++k) at_(int(i)*6+k,int(i)*6+k)+=held[i][std::size_t(k)]+1e-3;
        for (const auto& m:beams) { double w[12][12], k[4][4], g[12][12]{}; ways(m,w); const double a=m.E*m.A/m.L, t=m.E*m.J/2.6/m.L; g[0][0]=g[1][1]=a; g[0][1]=g[1][0]=-a; g[10][10]=g[11][11]=t; g[10][11]=g[11][10]=-t; bent(m.E,m.I,m.L,k); for (int i=0;i<4;++i) for (int j=0;j<4;++j) g[2+i][2+j]=k[i][j]; bent(m.E,m.I2,m.L,k); for (int i=0;i<4;++i) for (int j=0;j<4;++j) g[6+i][6+j]=k[i][j];
            double gw[12][12]{}; for (int i=0;i<12;++i) for (int l=0;l<12;++l) if (g[i][l]!=0) for (int j=0;j<12;++j) gw[i][j]+=g[i][l]*w[l][j]; const int of[2]{m.a*6,m.b*6}; for (int i=0;i<12;++i) { if (i>5 && m.b<0) break; const int I=of[i/6]+i%6; for (int j=0;j<12;++j) { if (j>5 && m.b<0) break; const int J=of[j/6]+j%6; if (J>I) continue; double v=0; for (int l=0;l<12;++l) v+=w[l][i]*gw[l][j]; at_(I,J)+=v; } } }
        std::vector<std::array<double,kCases>> x(static_cast<std::size_t>(n)); for (int i=0;i<n;++i) for (int c=0;c<kCases;++c) x[std::size_t(i)][std::size_t(c)]=force[std::size_t(i/6)][std::size_t(c)][std::size_t(i%6)];
        for (int i=0;i<n;++i) { const int fi=first[std::size_t(i)]; double* a=&K[row[std::size_t(i)]]-fi; for (int j=fi;j<i;++j) { const int fj=first[std::size_t(j)]; const double* b=&K[row[std::size_t(j)]]-fj; double v=a[j]; for (int k=std::max(fi,fj);k<j;++k) v-=a[k]*b[k]; a[j]=v*b[j]; } double d=a[i]; for (int k=fi;k<i;++k) d-=a[k]*a[k]; if (!(d>0)) return false; a[i]=1/std::sqrt(d); for (std::size_t c=0;c<kCases;++c) { double v=x[std::size_t(i)][c]; for (int k=fi;k<i;++k) v-=a[k]*x[std::size_t(k)][c]; x[std::size_t(i)][c]=v*a[i]; } }
        for (int i=n;i-->0;) { const int fi=first[std::size_t(i)]; const double* a=&K[row[std::size_t(i)]]-fi; for (std::size_t c=0;c<kCases;++c) { const double v=x[std::size_t(i)][c]*=a[i]; for (int k=fi;k<i;++k) x[std::size_t(k)][c]-=a[k]*v; } }
        u.assign(at.size(),{}); for (int i=0;i<n;++i) for (int c=0;c<kCases;++c) u[std::size_t(i/6)][std::size_t(c)][std::size_t(i%6)]=x[std::size_t(i)][std::size_t(c)]; return true;
    }
    /// pull: N along it; side: N across; turn: Nm at the ends a and b, of both planes together.
    struct Bears { double pull=0, side=0, turnA=0, turnB=0; };
    Bears bears(int b, std::size_t c) const { const auto& m=beams[std::size_t(b)]; double w[12][12], k[4][4], v[12]; ways(m,w); for (int i=0;i<12;++i) { v[i]=0; for (int j=0;j<6;++j) v[i]+=w[i][j]*u[std::size_t(m.a)][c][std::size_t(j)]+(m.b<0 ? 0 : w[i][j+6]*u[std::size_t(m.b)][c][std::size_t(j)]); } double f[2][4]{}; for (int p=0;p<2;++p) { bent(m.E,p ? m.I2 : m.I,m.L,k); for (int i=0;i<4;++i) for (int j=0;j<4;++j) f[p][i]+=k[i][j]*v[(p ? 6 : 2)+j]; } return {m.E*m.A/m.L*(v[1]-v[0]),std::sqrt(f[0][0]*f[0][0]+f[1][0]*f[1][0]),std::sqrt(f[0][1]*f[0][1]+f[1][1]*f[1][1]),std::sqrt(f[0][3]*f[0][3]+f[1][3]*f[1][3])}; }
};
/// What pulls: threads and hides too, which cannot stand.
inline std::vector<Stuff> pulls(const Site& s) { auto o=have(s); const double wet=nation::Ground::ramp(100,900,s.place.rainMm); for (Fabric f:{Fabric::Hide,Fabric::Woven}) if (const double h=price(s,f);h<1e17) { const auto& m=shelter::matter(int(f)); o.push_back({f,0,m.pull/3,m.dense,(f==Fabric::Woven ? 8. : .05)*1e9,h,m.least,m.dry+(m.wet-m.dry)*wet}); } return o; }
/// A way from one to the other: two chords, a web and what one walks on, as deep as costs least. push: N along it, turn: Nm at its ends, side: N across.
inline Bond way(const Site& s, const std::vector<Stuff>& all, double L, double push, double turn, double side, double z) {
    Bond best; best.hours=1e18; const double g=s.place.gravity, up=lift(s), wide=2.4*s.body.wideM, folk=1.5*s.body.kg; for (const auto& q:all) { if (q.pull<1e5 || q.press<=0) continue; for (double part:{.03,.05,.08,.12,.18,.27}) { const double deep=std::max(L*part,3*q.least); double kg=0; bool ok=true; for (int go=0;go<4;++go) { const double M=turn+(kg*g+folk*g*L)*L/8, V=side+(kg*g+folk*g*L)/2, chords=2*M/(deep*std::min(q.pull,q.press))+push/std::min(q.pull,q.press), web=2.5*V*L/std::min(q.pull,q.press), skin=q.least*L*(wide+.5*deep); const double now=q.dense*(std::max(chords*L,0.)+web+skin); if (now>1e8) { ok=false; break; } kg=now; } if (!ok) continue; const double h=kg*(q.hours+up*z); if (h*(1/std::max(q.lasts,.5)+.05)<best.hours*.9999) { best.hours=h; best.kg=kg; best.deep=deep; best.wide=wide; best.stuff=q.f; } } } return best; }
inline Bond rope(const Site& s, const std::vector<Stuff>& all, double L, double pull, double z) { Bond best; best.hours=1e18; const double up=lift(s); for (const auto& q:all) { if (q.pull<1e6) continue; const double A=std::max(2*pull/q.pull,3e-5), kg=A*L*q.dense, h=kg*(q.hours+up*z*.5)+.5*s.time.byHand(.6); if (h*(1+20/std::max(q.lasts,.5))<best.hours*(1+20/std::max(q.lasts,.5))) { best.hours=h; best.kg=kg; best.deep=best.wide=std::sqrt(A*4/kPi); best.stuff=q.f; } } return best; }      // stretched to as much as the storm pulls: so neither side ever hangs loose
/// From foot to foot in the ground, which bears its weight: it only keeps the feet from turning and from going apart. digging: hours for a m3.
inline Bond grade(const Site& s, const std::vector<Stuff>& all, double L, double push, double turn, double side, double digging) { Bond best; best.hours=1e18; const double wide=.5*s.body.wideM; for (const auto& q:all) { if (q.pull<1e5 || q.press<=0) continue; const double weak=std::min(q.pull,q.press); for (double part:{.03,.05,.08,.12,.18,.27}) { const double deep=std::max(L*part,3*q.least), kg=q.dense*L*(2*turn/(deep*weak)+push/weak+2.5*side/weak+q.least*(wide+.5*deep)), h=kg*q.hours+L*deep*wide*digging; if (kg<1e8 && h*(1/std::max(q.lasts,.5)+.05)<best.hours*.9999) { best.hours=h; best.kg=kg; best.deep=deep; best.wide=wide; best.stuff=q.f; } } } return best; }
inline const Stuff* of(const std::vector<Stuff>& all, Fabric f) { for (const auto& q:all) if (q.f==f) return &q; return nullptr; }

/// Of two that touch: the part of the first that lies in the second.
inline double shares(double a, double b, double d) { if (d>=a+b) return 0; if (d<=std::fabs(a-b)) return a<b ? 1 : b*b/(a*a); const double p=(d*d+a*a-b*b)/(2*d), q=d-p, h=std::sqrt(std::max(0.,a*a-p*p)); return (a*a*dmath::atan2(h,p)-p*h+b*b*dmath::atan2(h,q)-q*h)/(kPi*a*a); }
struct Plan { int ways=0, ropes=0; bool feet=false, rests=false; std::array<double,kKnots> k{}; };      // k: how many times as wide as alone, knot by knot; rests: ways lie on both stems like a plank and turn neither, or are one with them
struct Crowd {
    static constexpr int kSteps=12; const Site& s; const std::vector<Spot>& spots; const Wish& wish; std::vector<Stuff> stand_=have(s), pull_=pulls(s); std::vector<Spire> alone; std::vector<std::pair<int,int>> near; double footPrice=1e18, footDense=2300, climb=0, digging=0, visits=0; int tried=0;
    Crowd(const Site& a, const std::vector<Spot>& b, const Wish& w, bool visits_=false) : s(a), spots(b), wish(w) {
        for (Fabric f:{Fabric::Stone,Fabric::Cast}) if (const double h=price(s,f); h<footPrice) { footPrice=h; footDense=shelter::matter(int(f)).dense; }
        for (const auto& q:spots) if (!visits_) alone.push_back(raise(s,q.hangs,q.high,{},wish.inside,wish.landHours,wish.rooms)); climb=wish.climbHoursM>=0 ? wish.climbHoursM : 1.5*s.body.kg*s.place.gravity/dig::power({s.body.kg,s.body.heightM,s.body.loadKg,s.body.walkMps})/3600;
        // Neighbours: no third stands in the circle between them.
        const int n=int(spots.size()); for (int i=0;i<n;++i) for (int j=i+1;j<n;++j) { const auto &p=spots[std::size_t(i)], &q=spots[std::size_t(j)]; const double x=.5*(p.x+q.x), y=.5*(p.y+q.y), r2=.25*((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)); bool free=true; for (int k=0;k<n && free;++k) if (k!=i && k!=j) { const double dx=spots[std::size_t(k)].x-x, dy=spots[std::size_t(k)].y-y; free=dx*dx+dy*dy>=r2*.999; } if (free) near.push_back({i,j}); }
        digging=dig::hours(dig::soil(dig::Kind::Loam),{s.body.kg,s.body.heightM,s.body.loadKg,s.body.walkMps},s.time.hand>6 ? dig::Tool::Metal : dig::Tool::Stick,{1.5,25,0},s.place.gravity/9.81).all()*s.time.byHand(.8); visits=calls({}); }
    double apart(int i, int j) const { const double x=spots[std::size_t(i)].x-spots[std::size_t(j)].x, y=spots[std::size_t(i)].y-spots[std::size_t(j)].y; return std::sqrt(x*x+y*y); }
    /// Room for what hangs: at its height the neighbour and all that hangs on that one stay clear of it. r: (stem, height).
    template<class R> bool fits(const R& r) const { for (const auto& [i,j]:near) { const double d=apart(i,j); for (int turn=0;turn<2;++turn) { const int a=turn ? j : i, b=turn ? i : j; const auto &p=spots[std::size_t(a)], &q=spots[std::size_t(b)]; for (const auto& h:p.hangs) if (h.reachM>0) { double other=0; for (const auto& o:q.hangs) if (std::fabs(o.z-h.z)<2) other=std::max(other,o.reachM); if (r(a,h.z)+h.reachM+(h.z<=q.high ? r(b,h.z)+other : 0)>d) return false; } } } return true; }
    /// Hours a year that ways high up spare: to those next door one need not go all the way down and up again.
    double spares(const std::vector<Bond>& bonds) const { return visits-calls(bonds); }
    /// Hours a year they go to see each other, by the ground or by what leads across.
    double calls(const std::vector<Bond>& bonds) const { if (climb<=0 || wish.calls<=0) return 0; double all=0; for (const auto& [i,j]:near) { const auto &p=spots[std::size_t(i)], &q=spots[std::size_t(j)]; double kp=0, kq=0, sum=0; for (const auto& a:p.hangs) kp+=a.kg; for (const auto& b:q.hangs) kq+=b.kg; if (kp<=0 || kq<=0) continue; for (const auto& a:p.hangs) for (const auto& b:q.hangs) { double best=a.z+b.z; for (const auto& t:bonds) if (t.a==i && t.b==j && (t.how==Tie::Way || t.how==Tie::Grown)) best=std::min(best,std::fabs(a.z-t.z)+std::fabs(b.z-t.z)); sum+=a.kg*b.kg/(kp*kq)*best; } int about=0; for (const auto& [a,b]:near) about+=a==i || b==i || a==j || b==j; all+=(p.heads+q.heads)*wish.calls*365*sum*climb*.5/std::max(1.,(about+1)*.5); } return all; }
    /// The whole of it by a plan. Walls get as thick as the frame asks, the frame bends as the walls are; three times round, more where one has to get wider.
    double told(const Plan& plan, Stand& o) {
        ++tried; const int S=int(spots.size()); const auto& p=s.place; const double g=p.gravity, up=lift(s); o=Stand{}; o.all=alone; struct Post { double r[kSteps+1], wall[kSteps+1], N[kSteps+1]; const Stuff* q; double foot, dz, kg, hours, W, mid; Footing f; }; std::vector<Post> post(static_cast<std::size_t>(S)); double top=0;
        for (int i=0;i<S;++i) { auto& a=post[std::size_t(i)]; const auto& b=alone[std::size_t(i)]; if (!b.stands() || !(a.q=of(stand_,b.stuff))) return 1e18; top=std::max(top,b.high); a.dz=b.high/kSteps; a.foot=b.foot; a.f=Footing{b.foot,b.deep,b.flare,b.footKg,0,b.presses,b.rock}; for (int l=0;l<=kSteps;++l) { const double t=double(l)/kSteps*(kKnots-1); const int j=std::min(int(t),kKnots-2); const double k=plan.k[std::size_t(j)]+(plan.k[std::size_t(j+1)]-plan.k[std::size_t(j)])*(t-j); const auto& from=b.at[std::size_t(l*(kLevels/kSteps))]; a.r[l]=std::max({from.r*k,wish.inside*.5+a.q->least,.03}); a.wall[l]=std::min(std::max(from.wall/(k*k),a.q->least),a.r[l]); } }
        const auto clear=[&] { return fits([&](int i, double z) { const auto& q=post[std::size_t(i)]; const double t=std::min(z/q.dz,double(kSteps)); const int l=std::min(int(t),kSteps-1); return q.r[l]+(q.r[l+1]-q.r[l])*(t-l); }); }; if (!clear()) return 1e18;
        // Which bonds: at even heights, and wherever they touch by themselves.
        for (const auto& [i,j]:near) { const double d=apart(i,j), low=std::min(spots[std::size_t(i)].high,spots[std::size_t(j)].high); const auto &a=post[std::size_t(i)], &b=post[std::size_t(j)]; const auto ra=[&](const Post& q, double z) { const double t=std::min(z/q.dz,double(kSteps)); const int l=std::min(int(t),kSteps-1); return q.r[l]+(q.r[l+1]-q.r[l])*(t-l); }; double joined=-1; for (int l=1;l<=kSteps;++l) { const double z=l*low/kSteps; if (ra(a,z)+ra(b,z)>=d) { o.bonds.push_back({i,j,z,z,Tie::Grown,a.q->f,low/kSteps,2*std::min(ra(a,z),ra(b,z))*.7,0,0}); joined=z; } } o.joined=std::max(o.joined,joined);
            for (int k=1;k<=plan.ways;++k) { const double z=k*low/plan.ways; if (z>joined) o.bonds.push_back({i,j,z,z,Tie::Way,Fabric::Pole,d*.1,1,0,0}); } for (int k=1;k<=plan.ropes;++k) { const double z=k*low/plan.ropes; if (z>joined) { o.bonds.push_back({i,j,z,0,Tie::Rope,Fabric::Pole,.03,.03,0,0}); o.bonds.push_back({j,i,z,0,Tie::Rope,Fabric::Pole,.03,.03,0,0}); } } if (plan.feet) o.bonds.push_back({i,j,0,0,Tie::Foot,Fabric::Stone,.1*d,1,0,0}); }
        struct Took { double pull=0, turn=0, side=0, cracked=1; }; std::vector<Took> took(o.bonds.size()); double leans=1; int rounds=3;
        for (int go=0;go<rounds;++go) {
            Frame f; const auto id=[&](int i, int l) { return l*S+i; }; for (int l=0;l<=kSteps;++l) for (int i=0;i<S;++i) f.node({spots[std::size_t(i)].x,spots[std::size_t(i)].y,l*post[std::size_t(i)].dz});
            std::vector<std::array<std::array<double,6>,Frame::kCases>> F(f.at.size()); std::vector<int> stem(static_cast<std::size_t>(S*kSteps)); std::vector<double> mass(f.at.size(),0.);
            for (int i=0;i<S;++i) { auto& a=post[std::size_t(i)]; const double E=a.q->stiff, soilE=[&] { const auto soil=a.f.rock ? dig::soil(dig::Kind::Rock) : dig::soil(dig::Kind::Loam); return a.f.rock ? 1e9 : 60*std::max(1.3*soil.cohesion*20,1e5); }(); const double R=std::max(a.foot,a.r[0]), G=soilE/2.6; auto& h=f.held[std::size_t(id(i,0))]; h={8*G*R/1.7,8*G*R/1.7,4*G*R/.7,8*G*R*R*R/2.1,8*G*R*R*R/2.1,8*G*R*R*R/2.1};
                a.kg=a.hours=a.mid=0; double down=0; for (int l=kSteps;l>=0;--l) { const double z=l*a.dz; for (const auto& q:spots[std::size_t(i)].hangs) if (std::min(int(q.z/a.dz+.5),kSteps)==l) { down+=q.kg*g; mass[std::size_t(id(i,l))]+=q.kg; a.mid+=q.kg*z; } a.N[l]=down; if (l && !hangs(down,(a.r[l]-a.r[l-1])/a.dz,a.wall[l],a.dz,a.q->pull)) return 1e18; if (l) { const double R1=.5*(a.r[l]+a.r[l-1]), w=std::min(.5*(a.wall[l]+a.wall[l-1]),R1), A=kPi*(R1*R1-(R1-w)*(R1-w)); double in=0; for (const auto& t:o.bonds) if (t.how==Tie::Grown && (t.a==i || t.b==i) && std::fabs(t.z-z)<.6*a.dz) { const auto& b=post[std::size_t(t.a==i ? t.b : t.a)]; in+=.5*shares(a.r[l],b.r[std::min(l,kSteps)],apart(t.a,t.b)); } const double kg=A*a.dz*a.q->dense*(1-std::min(in,.8)); a.kg+=kg; a.mid+=kg*z; a.hours+=kg*(a.q->hours+up*z); down+=kg*g; mass[std::size_t(id(i,l))]+=kg*.5; mass[std::size_t(id(i,l-1))]+=kg*.5; const double hole=R1-w, I=kPi/4*(R1*R1*R1*R1-hole*hole*hole*hole); stem[std::size_t(i*kSteps+l-1)]=f.beam(id(i,l-1),id(i,l),E,A,I,I,2*I); } } a.W=down; }
            // A stretched rope presses the one it holds, and lifts at the foot of the other.
            std::vector<double> lifts(static_cast<std::size_t>(S),0.); for (std::size_t t=0;t<o.bonds.size();++t) if (o.bonds[t].how==Tie::Rope) { const auto& b=o.bonds[t]; const double d=apart(b.a,b.b), v=took[t].pull*b.z/std::sqrt(d*d+b.z*b.z); auto& a=post[std::size_t(b.a)]; const int l=std::min(int(b.z/a.dz+.5),kSteps); for (int k=0;k<=l;++k) a.N[k]+=v; a.W+=v; lifts[std::size_t(b.b)]+=2*v; }
            // What hangs between two weighs on both.
            for (std::size_t t=0;t<o.bonds.size();++t) { const auto& b=o.bonds[t]; for (int e:{b.a,b.b}) { auto& a=post[std::size_t(e)]; const double z=e==b.a ? b.z : b.low, w=.5*b.kg*g; const int l=std::min(int(z/a.dz+.5),kSteps); for (int k=0;k<=l;++k) a.N[k]+=w; a.W+=w; a.mid+=w/g*z; } }
            // Wind: whoever stands behind another gets less of it.
            // GIVEN(lee): six tenths less close behind, nothing any more twelve breadths farther; by masts and trees in rows.
            const double sideways=p.quake*g; for (int i=0;i<S;++i) { const auto& a=post[std::size_t(i)]; std::array<double,kSteps+1> face{}; for (int l=0;l<=kSteps;++l) face[std::size_t(l)]=1.4*a.r[l]*a.dz*(l && l<kSteps ? 1 : .5); for (const auto& q:spots[std::size_t(i)].hangs) face[std::size_t(std::min(int(q.z/a.dz+.5),kSteps))]+=1.2*q.faceM2;
                for (int c=0;c<Frame::kCases;++c) { const double dx=c==0 ? 1 : c==1 ? -1 : 0, dy=c==2 ? 1 : c==3 ? -1 : 0; for (int l=0;l<=kSteps;++l) { double lee=1; const double wide=face[std::size_t(l)]/(1.4*a.dz); for (int j=0;j<S;++j) if (j!=i) { const auto& b=post[std::size_t(j)]; const double X=spots[std::size_t(i)].x-spots[std::size_t(j)].x, Y=spots[std::size_t(i)].y-spots[std::size_t(j)].y, along=X*dx+Y*dy, off=std::fabs(X*dy-Y*dx); if (along<=0 || l*a.dz>spots[std::size_t(j)].high) continue; const double R=b.r[std::min(int(l*a.dz/b.dz+.5),kSteps)]; lee=std::min(lee,1-.6*std::max(0.,1-along/(24*R))*std::clamp((wide+R-off)/(2*wide),0.,1.)); }
                        const double push=std::max(blows(p,l*a.dz)*face[std::size_t(l)]*lee,mass[std::size_t(id(i,l))]*sideways)*leans; F[std::size_t(id(i,l))][std::size_t(c)][0]=push*dx; F[std::size_t(id(i,l))][std::size_t(c)][1]=push*dy; } } }
            std::vector<int> of_(o.bonds.size()); for (std::size_t t=0;t<o.bonds.size();++t) { const auto& b=o.bonds[t]; const auto l=[&](int i, double z) { return std::min(int(z/post[std::size_t(i)].dz+.5),kSteps); }; const auto* q=of(pull_,b.stuff); const double E=q ? q->stiff : 1e10; if (b.how==Tie::Rope) { const double A=kPi*b.deep*b.deep/4; const int m=f.beam(id(b.a,l(b.a,b.z)),-1,E,A,1e-9,1e-9,1e-9,{spots[std::size_t(b.b)].x,spots[std::size_t(b.b)].y,0}); of_[t]=m; }
                else { const double L=std::max(apart(b.a,b.b),.1); double A, I, I2; if (b.how==Tie::Grown) { const double w=2*post[std::size_t(b.a)].wall[l(b.a,b.z)]; A=w*b.deep; I=w*b.deep*b.deep*b.deep/12; I2=w*b.wide*b.wide*b.deep*.25; } else { A=b.kg>0 && q ? b.kg/L/q->dense : .01*b.deep; I=A*b.deep*b.deep/6; I2=A*b.wide*b.wide/8; if (b.how==Tie::Way && plan.rests) I=I2=1e-7; } of_[t]=f.beam(id(b.a,l(b.a,b.z)),id(b.b,l(b.b,b.low)),E*took[t].cracked,A,I,I2,I2); } }
            if (!f.solve(F)) return 1e18;
            // Weight that has moved aside pushes on: how near all of them together are to falling over by it.
            double part=0; o.lean=0; for (std::size_t c=0;c<Frame::kCases;++c) { double work=0, more=0; for (std::size_t n=0;n<f.at.size();++n) { work+=F[n][c][0]*f.u[n][c][0]+F[n][c][1]*f.u[n][c][1]; o.lean=std::max(o.lean,std::sqrt(f.u[n][c][0]*f.u[n][c][0]+f.u[n][c][1]*f.u[n][c][1])); } for (int i=0;i<S;++i) for (int l=0;l<kSteps;++l) { const auto &A=f.u[std::size_t(id(i,l))][c], &B=f.u[std::size_t(id(i,l+1))][c]; const double x=B[0]-A[0], y=B[1]-A[1]; more+=post[std::size_t(i)].N[l]*(x*x+y*y)/post[std::size_t(i)].dz; } part=std::max(part,more/std::max(work,1e-9)); } if (part>.4) return 1e18; leans=1/(1-part);
            for (std::size_t t=0;t<o.bonds.size();++t) { const double was=took[t].cracked; took[t]={0,0,0,was}; for (std::size_t c=0;c<Frame::kCases;++c) { const auto e=f.bears(of_[t],c); took[t].pull=std::max(took[t].pull,std::fabs(e.pull)); took[t].turn=std::max({took[t].turn,e.turnA,e.turnB}); took[t].side=std::max(took[t].side,e.side); } auto& b=o.bonds[t]; const double d=apart(b.a,b.b); if (b.how==Tie::Grown) { const auto* q=of(pull_,b.stuff); const double w=2*post[std::size_t(b.a)].wall[std::min(int(b.z/post[std::size_t(b.a)].dz+.5),kSteps)]; if (q && took[t].pull/(w*b.deep)+took[t].turn*6/(w*b.deep*b.deep)>(was<1 ? q->pull*was*.5 : q->pull)) took[t].cracked=std::max(1e-3,was*.1); continue; }      // what is pulled apart where two have grown together cracks, and holds no more
                const auto keep=b; if (b.how==Tie::Way) { const auto &A=post[std::size_t(b.a)], &B=post[std::size_t(b.b)]; b=way(s,pull_,std::max(.3,d-A.r[std::min(int(b.z/A.dz+.5),kSteps)]-B.r[std::min(int(b.z/B.dz+.5),kSteps)]),took[t].pull,took[t].turn,took[t].side,b.z); } else if (b.how==Tie::Rope) b=rope(s,pull_,std::sqrt(d*d+b.z*b.z),took[t].pull,b.z);
                else { b=grade(s,pull_,d,took[t].pull,took[t].turn,took[t].side,digging); } if (b.hours>=1e17) return 1e18; b.a=keep.a; b.b=keep.b; b.z=keep.z; b.low=keep.low; b.how=keep.how; }
            for (int i=0;i<S;++i) { auto& a=post[std::size_t(i)]; const auto& q=*a.q; auto& O=o.all[std::size_t(i)]; O.holds=0; std::array<int,kSteps+1> knot{}; knot[0]=1; for (const auto& b:o.bonds) if (b.how!=Tie::Foot) for (int e=0;e<2;++e) if ((e ? b.b : b.a)==i) knot[std::size_t(std::min(int((e ? b.low : b.z)/a.dz+.5),kSteps))]=1;
                for (int l=0;l<=kSteps;++l) { const double R=a.r[l]; bool fine=false; int under=l, over=l+1; while (under>0 && !knot[std::size_t(under)]) --under; while (over<=kSteps && !knot[std::size_t(over)]) ++over; const double free=over<=kSteps ? (over-under)*a.dz : 0;      // between two that hold it a slim one bows out by its load alone (Euler, twice over)
                    double hi=R, near_=0; const auto ok=[&](double w) { const double in=std::max(0.,R-w), A=kPi*(R*R-in*in), I=kPi/4*(R*R*R*R-in*in*in*in), most=std::min(q.press,.2*q.stiff*w/R); near_=0; for (std::size_t c=0;c<Frame::kCases;++c) { double N=0, M=0; for (int e:{l-1,l}) if (e>=0 && e<kSteps) { const auto b=f.bears(stem[std::size_t(i*kSteps+e)],c); N=std::fabs(b.pull)>std::fabs(N) ? b.pull : N; M=std::max(M,e<l ? b.turnB : b.turnA); } for (const auto& x:spots[std::size_t(i)].hangs) if (x.z>=l*a.dz-.5*a.dz) M+=x.kg*g*x.asideM; const double b=M*R/I; near_=std::max({near_,2*a.N[l]*free*free/(kPi*kPi*q.stiff*I),(b+(a.N[l]+std::max(-N,0.))/A)/most,(b-(a.N[l]-std::max(N,0.))/A)/q.pull}); } return near_<=1; };
                    double lo=ring(q,blows(p,l*a.dz),R); if (ok(lo)) { hi=lo; fine=true; } else if (ok(R)) { fine=true; for (int j=0;j<14;++j) { const double w=.5*(lo+hi); (ok(w) ? hi : lo)=w; } } if (!fine) { if (go>=5) return 1e18; rounds=std::max(rounds,go+2); a.r[l]=hi=R*1.12; a.wall[l]=hi; continue; }      // too slim just here: a little wider, and round again
                    ok(hi); O.holds=std::max(O.holds,near_); a.wall[l]=hi; }
                if (go) { double H=0, M=0, N=0; const auto& h=f.held[std::size_t(id(i,0))]; for (std::size_t c=0;c<Frame::kCases;++c) { const auto& x=f.u[std::size_t(id(i,0))][c]; H=std::max(H,std::sqrt(x[0]*x[0]+x[1]*x[1])*h[0]); M=std::max(M,std::sqrt(x[3]*x[3]+x[4]*x[4])*h[3]); N=std::max(N,std::fabs(x[2])*h[2]); } double most=0; for (std::size_t c=0;c<Frame::kCases;++c) { double x=0, y=0; for (int l=0;l<=kSteps;++l) { x+=F[std::size_t(id(i,l))][c][0]*l*a.dz; y+=F[std::size_t(id(i,l))][c][1]*l*a.dz; } most=std::max(most,std::sqrt(x*x+y*y)); }
                    // Whatever would turn it over, storm or its own leaning, ground and neighbours take in the same parts.
                    const double middle=a.mid*g/std::max(a.W,1.)*std::min(1.,M/std::max(most,1e-9)); const auto light=footing(s,std::max(a.W-N-lifts[std::size_t(i)],.05*a.W),H,M,a.r[0],middle,footPrice<1e17 ? footPrice : q.hours,footPrice<1e17 ? footDense : q.dense), full=footing(s,a.W+N,H,M,a.r[0],middle,footPrice<1e17 ? footPrice : q.hours,footPrice<1e17 ? footDense : q.dense); a.f=light.r>full.r ? light : full; if (a.f.hours>=1e17) return 1e18; a.foot=a.f.r; } } }
        if (rounds>3 && !clear()) return 1e18;
        // Feet that meet are one: the ground bears no man twice, so what they lack goes round about all of them.
        double land=0, area=0; for (const auto& a:post) area+=kPi*a.foot*a.foot; double twice=0; for (const auto& [i,j]:near) { const double d=apart(i,j), a=post[std::size_t(i)].foot; twice+=kPi*a*a*shares(a,post[std::size_t(j)].foot,d); } twice=std::min(twice,.75*area); o.grown=twice>0; o.hours=0; double year=0; const double patience=1/std::max(std::min(s.time.patience,std::max(s.time.stay,.5)),.1); land=area*wish.landHours; double more=o.grown ? 1+twice/std::max(area-twice,1.) : 1;
        for (int i=0;i<S;++i) { auto& a=post[std::size_t(i)]; auto& O=o.all[std::size_t(i)]; O.kg=a.kg; O.footKg=a.f.kg; O.foot=a.foot*std::sqrt(more); O.deep=a.f.deep; O.flare=a.f.flare; O.presses=a.f.presses; O.rock=a.f.rock; O.lean=o.lean; O.tieKg=0; O.hours=a.hours+a.f.hours; for (int l=0;l<=kLevels;++l) { const double t=double(l)*kSteps/kLevels; const int j=std::min(int(t),kSteps-1); O.at[std::size_t(l)]={l*O.high/kLevels,a.r[j]+(a.r[j+1]-a.r[j])*(t-j),a.wall[j]+(a.wall[j+1]-a.wall[j])*(t-j)}; } o.hours+=O.hours; year+=O.hours*(1/std::max(O.lasts,.5)+patience); if (wish.rooms.hours>0) { O.roomM2=within(s,O); year-=wish.rooms.hours*std::min(O.roomM2,wish.rooms.wantM2); } }
        for (const auto& b:o.bonds) { if (b.how==Tie::Grown) continue; const auto* q=of(pull_,b.stuff); o.hours+=b.hours; year+=b.hours*(1/std::max(q ? q->lasts : 20,.5)+patience); for (int e:{b.a,b.b}) o.all[std::size_t(e)].tieKg+=.5*b.kg; } o.saves=spares(o.bonds); o.year=year+land+visits-o.saves; return o.year; }
};
}

namespace detail {
struct Seen { double v; Plan p; Stand o; };
/// Wider here and slimmer there, as long as it pays.
inline void trim(Crowd& c, Seen& f) { for (double step=.3;step>.06;step*=.5) for (int i=-1;i<kKnots;i+=i<0 ? 1 : 2) for (double e:{1/(1+step),1+step}) for (int go=0;go<3;++go) { auto p=f.p; for (int j=0;j<kKnots;++j) if (i<0 || std::abs(i-j)<1) p.k[std::size_t(j)]*=e; else if (std::abs(i-j)==1) p.k[std::size_t(j)]*=std::sqrt(e); Stand o; const double v=c.told(p,o); if (v>=f.v*(1-1e-4)) break; f.v=v; f.p=p; f.o=std::move(o); } }
}
/// Several at those places: each as wide as it has to be, and between them whatever leaves most to all: nothing, ways high up, ropes, beams from foot to foot.
/// Tenths of a second for a handful; more than a dozen at once are better cut into parts.
inline Stand stand(const Site& s, const std::vector<Spot>& spots, const Wish& wish={}) {
    Stand best; if (spots.empty()) return best; detail::Crowd c(s,spots,wish); double alone=0; bool all=true; for (const auto& o:c.alone) { all=all && o.stands(); alone+=o.stands() ? yearly(s,o,wish.landHours)-wish.rooms.hours*std::min(o.roomM2,wish.rooms.wantM2) : 0; } best.all=c.alone; best.alone=best.year=all ? alone+c.visits : 1e18; for (const auto& o:c.alone) best.hours+=o.hours; if (!all) return best;
    // Alone they are reckoned by the same frame, or its ways of counting would seem to be what neighbours are good for.
    alone=0; best.hours=0; for (std::size_t i=0;i<spots.size();++i) { const auto same=[&](const Spot& a, const Spot& b) { if (a.high!=b.high || a.hangs.size()!=b.hangs.size()) return false; for (std::size_t k=0;k<a.hangs.size();++k) if (a.hangs[k].z!=b.hangs[k].z || a.hangs[k].kg!=b.hangs[k].kg || a.hangs[k].faceM2!=b.hangs[k].faceM2 || a.hangs[k].asideM!=b.hangs[k].asideM || a.hangs[k].reachM!=b.hangs[k].reachM) return false; return true; }; std::size_t k=0; while (k<i && !same(spots[k],spots[i])) ++k; double v=yearly(s,c.alone[i],wish.landHours)-wish.rooms.hours*std::min(c.alone[i].roomM2,wish.rooms.wantM2);
        if (k<i) { best.all[i]=best.all[k]; v=best.all[i].year; } else { const std::vector<Spot> one{spots[i]}; detail::Crowd mine(s,one,wish); detail::Seen f; f.p.k.fill(1); f.v=mine.told(f.p,f.o); if (f.v<1e17) { detail::trim(mine,f); if (f.v<v) { v=f.v; best.all[i]=f.o.all[0]; } } best.tried+=mine.tried; } best.all[i].year=v; alone+=v; best.hours+=best.all[i].hours; }
    best.alone=best.year=alone+c.visits; if (spots.size()<2) return best;
    using detail::Seen; std::vector<Seen> seen; const auto look=[&](const detail::Plan& p) { Stand o; const double v=c.told(p,o); seen.push_back({v,p,std::move(o)}); };
    for (int feet=0;feet<2;++feet) for (int kind=0;kind<2;++kind) for (int n:{0,1,2,3,5}) for (int rests=0;rests<2;++rests) { if ((!n && kind) || (rests && (kind || !n))) continue; for (double w:{1.,.7}) { detail::Plan p; p.feet=feet; p.rests=rests; (kind ? p.ropes : p.ways)=n; p.k.fill(w); look(p); } }
    std::stable_sort(seen.begin(),seen.end(),[](const Seen& a, const Seen& b) { return a.v<b.v; }); std::vector<Seen> first; for (auto& q:seen) { if (q.v>=1e17 || first.size()>=3) break; bool had=false; for (const auto& f:first) had=had || (f.p.feet==q.p.feet && f.p.ways==q.p.ways && f.p.ropes==q.p.ropes && f.p.rests==q.p.rests); if (!had) first.push_back(std::move(q)); }
    for (auto& f:first) detail::trim(c,f);
    for (auto& f:first) if (f.v<best.year) { const double was=best.alone; const int n=best.tried; best=std::move(f.o); best.alone=was; best.tried=n; } best.tried+=c.tried; if (best.year>=best.alone && !c.fits([&](int i, double z) { return best.all[std::size_t(i)].r(z); })) best.year=1e18; best.spared=best.alone-best.year; return best;
}

/// How another one next to it helps: both reckoned as two. low: how many times as wide as alone it still is at the ground; joined: up to which height they are one body; saves: hours a year of ways between them.
struct Beside { double low=1, hours=0, alone=0, joined=0, saves=0, spared=0; int ways=0, ropes=0; Stand both; };
inline Beside beside(const Site& s, const Spot& one, const Spot& other, const Wish& wish={}) { Beside o; o.both=stand(s,{one,other},wish); if (!o.both.stands()) return o; const auto a=raise(s,one.hangs,one.high,{},wish.inside,wish.landHours,wish.rooms); o.alone=a.hours; const auto& b=o.both; o.hours=b.all[0].hours; o.low=b.all[0].at[0].r/std::max(a.at[0].r,1e-6); o.joined=b.joined; o.saves=b.saves; o.spared=b.spared; for (const auto& t:b.bonds) { o.ways+=t.how==Tie::Way; o.ropes+=t.how==Tie::Rope && t.a==0; } return o; }
/// One of many alike that stand about each other. grown: their feet have met and are one; year: of one, with its ground; spared: hours a year against standing alone.
struct Group { Spire one; Ties ties; bool grown=false; double year=1e18, alone=1e18, spared=0; std::vector<Bond> bonds; };
/// How far apart they stand and whether they hold each other, whatever leaves most: four of them in a square are looked at. least: metres they need between them for what hangs there; landHours: a year for a m2.
inline Group group(const Site& s, const std::vector<Load>& hangs, double high, double least, double landHours, double inside=0, double heads=0) {
    Group g; Wish w; w.inside=inside; const auto by=stand(s,{{0,0,high,hangs,heads}},w); if (!by.stands()) return g; g.one=by.all[0]; const double wide=std::max(least,2*g.one.foot); g.ties.apartM=wide; const std::vector<Spot> far{{0,0,high,hangs,heads},{wide,0,high,hangs,heads},{0,wide,high,hangs,heads},{wide,wide,high,hangs,heads}}; const double visits=detail::Crowd(s,far,w,true).visits/4; g.year=g.alone=by.year+visits+landHours*wide*wide;
    int worse=0; double last=1e18; for (double d=least;d<std::max(least*1.01,std::min(wide,3*least)*1.3);d*=1.2) { const auto o=stand(s,{{0,0,high,hangs,heads},{d,0,high,hangs,heads},{0,d,high,hangs,heads},{d,d,high,hangs,heads}},w); if (!o.stands()) continue; const double v=o.year/4+landHours*d*d; worse=v>last ? worse+1 : 0; last=v; if (worse>1) break; const bool free=o.bonds.empty() && 2*o.all[0].foot<=d; if (v>=g.year && !(free && v<=g.year)) continue; g.year=v; g.one=o.all[0]; g.ties={d,0,4}; for (const auto& b:o.bonds) g.ties.ties+=b.a==0 && b.b==1 && b.how!=Tie::Foot; g.grown=o.grown; g.bonds=o.bonds; }
    g.spared=g.alone-g.year; return g;
}

// ---- how high -------------------------------------------------------------------------------------------------------------------------------------------
/// One dwelling as it hangs there; heads: who lives in it.
struct Home { double kg=6000, faceM2=12, wideM=4, highM=3, heads=4; };
/// clear: m under the lowest; trips: ways a day down to the ground and back; landHours: a year for a m2, as src/Tall.h has it for a town of that size.
struct Ask { double clear=3, trips=2, landHours=0, inside=0; };
/// How they stand: so many one over the other, so many about a stem at one height, and the stems among each other. year: hours a year for each head, all counted; m2: of ground for each head.
struct Heights { Group group; std::vector<Load> hangs; int over=0, about=0; double high=0, year=1e18, m2=0; bool stands() const { return year<1e17; } };
/// How high dwellings go where the ground costs so much: a few and low, or many over each other on thicker stems that hold one another. Every number of them is weighed, the best few as a stand. Some seconds.
inline Heights heights(const Site& s, const Home& h, const Ask& ask) {
    struct Try { double v; int over, about; }; std::vector<Try> all; const double climb=1.5*s.body.kg*s.place.gravity/dig::power({s.body.kg,s.body.heightM,s.body.loadKg,s.body.walkMps})/3600;
    const auto hang=[&](int over, int about) { std::vector<Load> o; for (int i=0;i<over;++i) o.push_back({ask.clear+(i+.5)*h.highM,h.kg*about,h.faceM2*(about>1 ? 2 : 1),0,about>1 ? h.wideM : h.wideM*.5}); return o; }; const auto least=[&](int about, double r) { return about>1 ? 2*std::max(r+h.wideM,h.wideM*.6*about/2)+1 : 2*h.wideM*.5+2*r+1; };
    const auto walks=[&](int over, int) { double z=0; for (int i=0;i<over;++i) z+=ask.clear+i*h.highM; return ask.trips*365*z/over*climb; };
    for (int over:{1,2,3,5,8,12,18,27}) { bool any=false; for (int about:{1,2,3,4,6}) { const double high=ask.clear+over*h.highM; const auto o=raise(s,hang(over,about),high,{},ask.inside,0); if (!o.stands()) continue; any=true; const double d=std::max(least(about,o.at[kLevels/2].r),2*o.foot), heads=h.heads*over*about; all.push_back({(yearly(s,o,0)+ask.landHours*d*d)/heads+walks(over,about),over,about}); } if (!any) break; }
    std::stable_sort(all.begin(),all.end(),[](const Try& a, const Try& b) { return a.v<b.v; }); Heights best; for (std::size_t i=0;i<all.size() && i<4;++i) { const auto [v,over,about]=all[i]; const double heads=h.heads*over*about, high=ask.clear+over*h.highM; const auto on=hang(over,about); auto g=group(s,on,high,least(about,.3),ask.landHours,ask.inside,heads); if (g.year>=1e17) continue; const double year=g.year/heads+walks(over,about); if (year<best.year) { best.year=year; best.m2=g.ties.apartM*g.ties.apartM/heads; best.group=std::move(g); best.hangs=on; best.over=over; best.about=about; best.high=high; } }
    return best;
}
} // namespace aiverse::genesis::spire
