#pragma once
// GENESIS, the form of a thing that holds itself in the air by throwing it down, found by trying: how many rounds of blades and where each stands, how many blades a round has, how broad they are at the
// root and at the tip and how thick, what holds the rounds and how strong it is at every point, the hull with its nose and its tail, its fins, its legs. Nobody has drawn any of it. What costs the least
// work of a year stays. docs/flyer.md
//
//   const auto f=craft::seek(then, frame, ride::placeOf(then,frame), {.loadKg=300, .mps=55, .airHours=400});      // f.known; metres: x its way, y to the left, z up from the ground
//   craft::seek(then, frame, place, craft::askOf(ride))                                                          // of a ride that was sought already (Ride.h): its rounds, wing and seats are kept
//
// Rough: no flutter, no beat of blades against arms, no gusts but one; weights are good to a third.
#include "Cabin.h"
#include "RideOf.h"
#include "Under.h"
#include <initializer_list>
#include <vector>

namespace aiverse::genesis::craft {
using goods::Make; using V3=std::array<double,3>;
/// loadKg: what it bears, riders and all. rows, abreast: seats, 0: it bears goods, kgM3 as they lie. airHours: of a year in the air, stands: which share of them it hangs or rises. rounds, across, roundM, armM: given or 0. wide: it finds room for so much.
struct Ask { double loadKg=300, mps=55, kgM3=250; int rows=0, abreast=0; double airHours=400, stands=.15, storeS=2400; int rounds=0, across=0; double roundM=0, armM=0, spanM=0, chordM=0, roomM=20; };
/// A beam: thick is half its height at each end, broad: how much broader than high, wall: of the tube. V3 a, b: its ends.
struct Beam { V3 a{}, b{}; double thickA=.01, thickB=.01, broad=1, wallM=.001; };
struct Hull { int make=0; double longM=2, wideM=1, highM=1, bend=2, noseM=.5, tailM=.5, skinM=.001, floorM=.3; V3 eye{}; bool rides=false; };      // longM: with nose and tail; floorM: its belly over the ground; eye: where the foremost looks from
struct Blade { int make=0, count=2; double longM=1, rootM=.1, tipM=.05, thick=.12, skinM=.001, tipMps=100; };                                            // longM: from the middle of the round; rootM, tipM: how broad; thick: against its breadth
struct Fin { double longM=0, rootM=0, tipM=0, lean=0, atX=0; };                                                                                            // two of them; lean: from level, radians; atX: their middle
/// A few of something, in place, so that a form is plain numbers and can be sent as they lie.
template<class T, int N> struct Few { std::array<T,std::size_t(N)> all{}; int many=0; Few()=default; Few(std::initializer_list<T> l) { for (const auto& q:l) push_back(q); } void push_back(const T& q) { if (many<N) all[std::size_t(many++)]=q; } std::size_t size() const { return std::size_t(many); } bool empty() const { return !many; } T* begin() { return all.data(); } T* end() { return all.data()+many; } const T* begin() const { return all.data(); } const T* end() const { return all.data()+many; } T& operator[](std::size_t i) { return all[i]; } const T& operator[](std::size_t i) const { return all[i]; } };
inline constexpr std::array<const char*,3> kHeld{"each by its own arm","a crosspiece for every row","rails on crosspieces"};
struct Form { bool known=false; Hull hull; Blade blade; Few<V3,12> hubs; Few<Beam,32> arms; Few<Beam,6> legs; double soleM=0; Beam boom; Fin fin; double spanM=0, rootM=0, tipM=0, wingThick=.12, wingX=0; int frame=0, turned=0;
    double mps=0, kg=0, bladesKg=0, armsKg=0, hullKg=0, legsKg=0, tailKg=0, enginesKg=0, storeKg=0, hoverW=0, goesW=0, noiseDb=0, hours=1e30; int held=0; };      // turned: so many of its rounds lean forward on the way and pull it; hours: of a year; held: how its rounds are, kHeld; soleM: radius of the foot of a leg

// GIVEN(craft-safe): what flies bears three times its weight in a gust, and its stuff a third of what breaks it; blades that swing all the time a quarter.
inline constexpr double kGusts=3, kSafe=3, kTires=4;
// GIVEN(craft-hub): what turns and tilts a round weighs three hundredths of what it lifts and half a kilogram, and takes four hours to put together; a blade an hour and three for every metre.
inline constexpr double kHubShare=.03, kHubKg=.5, kHubHours=4;
// GIVEN(craft-tube): a tube whose wall is thinner than a fortieth of its breadth folds.
inline constexpr double kFolds=40;
// GIVEN(craft-lands): it comes down with 1.5 m/s, and its legs give by a tenth of a metre.
inline constexpr double kDrops=1.5, kGives=.1;
// GIVEN(craft-sees): whoever rides looks seventy degrees to both sides, twenty-five down and thirty up.
inline constexpr double kAside=1.22, kDown=.44, kUp=.52;

inline Ask askOf(const ride::Ride& r, const ride::Place& p) { Ask a; a.loadKg=r.seats*p.kg*1.12; a.mps=r.mps; a.abreast=r.abreast; a.rows=(r.seats+r.abreast-1)/std::max(r.abreast,1); a.rounds=r.blades; a.across=r.across; a.roundM=r.bladeM; a.armM=r.armM; a.spanM=r.spanM; a.chordM=r.chordM; a.airHours=1500; a.stands=.06; a.storeS=2400; return a; }

namespace detail {
inline constexpr double kPi=3.14159265358979323846;
struct Stuffs { int frame=-1, blade=-1; std::vector<int> skins; };
/// Work of a year for a kilogram of it as a part, and for whatever is carried along.
struct Prices { double kg=0, newton=0, year=.13, handHours=1, joule=0; std::array<double,goods::kMakes> stuff{}; };
struct Rotor { bool can=false; Blade blade; double kg=0, hoverW=0, spareW=0, dB=0, work=1e30; };
struct Load { int n=4; double newton=1000, spare=2, radius=1, blocked=0; };

/// Of blades for a round of this radius that lifts so much, those that cost the least: their breadth, taper and thickness.
inline Rotor rotor(const goods::Then& t, const ride::Place& p, const Prices& c, const Stuffs& s, const Load& l, double stands, double airS) {
    Rotor best; const auto& m=t.stuff[std::size_t(s.blade)]; const double R=l.radius, A=kPi*R*R, rho=p.airDense, T=l.newton*(1+l.blocked), most=T*l.spare, bears=m.pa/kTires, least=std::max(cabin::kWays[std::size_t(s.blade)].least*.6,.0004);
    for (int b=2;b<=6;++b) for (const double solid:{.03,.045,.065,.09,.13,.18}) for (const double taper:{1.,.65,.4}) for (const double tk:{.09,.13,.18}) {
        const double mean=solid*kPi*R/b, root=mean*2/(1+taper), tip=root*taper; if (root>.45*R) continue; const double cl=.55*(1-.12*(1-taper)), turn=std::sqrt(6*T/(rho*A*solid*cl)), fast=std::sqrt(6*most/(rho*A*solid*.95)); if (std::max(turn,fast)>.72*p.sound) continue;
        // At the root it bends under what it lifts, while its own weight pulls it straight; inside it is hollow.
        const double lift=most*kGusts/2/b, bend=.7*R*lift*.6, pulls=m.dense*fast*fast*(1+taper)/6; if (pulls>.8*bears) continue; const double skin=std::max(least,bend/(.56*root*root*tk*(bears-pulls))); if (skin>.35*tk*root) continue;
        const double kg=b*2.1*mean*skin*R*m.dense+l.newton/std::max(p.gravity,.1)*kHubShare+kHubKg, loss=1-1.386/b*std::sqrt(std::max(T/(rho*A*turn*turn),1e-9)/2); if (loss<.5) continue;
        const double drag=.009*(1+1.6*tk+45*tk*tk*tk*tk), hover=(std::pow(T,1.5)/std::sqrt(2*rho*A)*(1.08+.06*std::fabs(taper-.45))/loss+rho*A*solid*drag*turn*turn*turn/8)/.88, spare=hover*std::pow(l.spare,1.5);
        const double noise=1e-4*std::pow(turn/(.63*p.sound),5)*hover*l.n*std::pow(2./b,.35), dB=10*std::log10(std::max(noise/(2*kPi*p.gapM*p.gapM),1e-16)/1e-12); if (dB>p.loudest) continue;      // more blades, and each beats the air the less
        const double work=kg*(c.stuff[std::size_t(s.blade)]*c.year+c.kg)+(kHubHours+b*(1+3*R))*c.handHours*c.year+hover*stands*airS*c.joule+spare*1.2/p.engineW*(c.kg+c.year*1.5); if (work<best.work) best={true,{s.blade,b,R,root,tip,tk,skin,turn},kg,hover,spare,dB,work}; }
    return best;
}
/// Half the height of a tube that bears this moment, `broad` times as broad as high.
struct Tube { double half=.01, wall=.001; };
inline Tube tube(double moment, double bears, double broad, double least) { double a=std::cbrt(4*moment*kFolds/2/(kPi*(1+3*broad)*bears)), w=2*a/kFolds; if (w<least) { w=least; a=std::sqrt(4*moment/(kPi*least*(1+3*broad)*bears)); } return {std::max(a,2.5*w),w}; }
inline double across(double broad) { return .95/std::pow(broad,1.5)+.02; }      // what the wind finds of an egg set along it, for a m2 of its front
struct Arms { bool can=false; std::vector<Beam> beams; double kg=0, drag=0, blocks=0, work=1e30; int held=0; };      // drag: m2; blocks: share of the rounds that they stand under
struct Place3 { std::vector<V3> hubs; bool rows=false; int along=0, side=0; };
/// The three ways to hold them: each by its own arm; a crosspiece a row on the back of the hull; rails along, on as few crosspieces as bear them.
inline Arms arms(const goods::Then& t, const Prices& c, int frame, const Place3& at, double R, double each, double hullL, double hullW, double z) {
    const auto& m=t.stuff[std::size_t(frame)]; const double bears=m.pa/kSafe, least=std::max(cabin::kWays[std::size_t(frame)].least*.5,.0006), up=each*kGusts/2; Arms best;
    for (int way=0;way<(at.rows ? 3 : 1);++way) for (const double e:{1.,1.6,2.4,3.5}) { Arms o; o.can=true; double joints=0; const auto add=[&](V3 a, V3 b, double Ma, double Mb) { const double L=std::sqrt((a[0]-b[0])*(a[0]-b[0])+(a[1]-b[1])*(a[1]-b[1])+(a[2]-b[2])*(a[2]-b[2])); if (L<.02) return; const auto p=tube(Ma,bears,e,least), q=tube(std::max(Mb,.04*std::max(Ma,Mb)),bears,e,least); o.beams.push_back({a,b,p.half,q.half,e,std::max(p.wall,q.wall)}); const double mid=(p.half+q.half)/2; o.kg+=m.dense*kPi*std::max(p.wall,q.wall)*mid*(1+e)*L; const double side=L>0 ? std::fabs(a[1]-b[1])/L : 0; o.drag+=2*mid*L*(across(e)*side+.05); o.blocks+=2*mid*e*L*.7; };
        if (way==0) { o.held=0; for (const auto& h:at.hubs) { const V3 root{std::clamp(h[0],-.36*hullL,.36*hullL),std::clamp(h[1],-.42*hullW,.42*hullW),z}; const double L=std::hypot(h[0]-root[0],h[1]-root[1]); if (L<.05) { o.can=false; break; } add(root,{h[0],h[1],z},up*L,0); ++joints; } }
        else { const auto x=[&](int i) { return at.hubs[std::size_t(i*2*at.side)][0]; }; const double out=std::fabs(at.hubs[0][1]), step=at.side>1 ? std::fabs(at.hubs[0][1]-at.hubs[1][1]) : 0; const auto cross=[&](double cx, double load) { double M=0; for (int j=0;j<at.side;++j) M+=load/at.side*(out-j*step-.3*hullW); for (int g:{-1,1}) add({cx,0,z},{cx,g*out,z},M,0); ++joints; };
            const double reach=.42*hullL;
            if (way==1) { o.held=1; for (int i=0;i<at.along;++i) cross(x(i),up*at.side); for (int g:{-1,1}) { double M=0, far=0; for (int i=0;i<at.along;++i) if (g*x(i)>reach) { M+=2*at.side*up*(g*x(i)-reach); far=std::max(far,g*x(i)); } if (far>0) add({g*reach,0,z},{g*far,0,z},M,.1*M); } }
            else { if (at.along<2) continue; o.held=2; const double end=x(0), q=std::min(end*.55,reach); for (int g:{-1,1}) cross(g*q,up*at.side*at.along/2); for (int s:{-1,1}) for (int j=0;j<at.side;++j) { const double y=s*(out-j*step); for (int g:{-1,1}) { double M=0; for (int i=0;i<at.along;++i) if (g*x(i)>q) M+=up*(g*x(i)-q); add({0,y,z},{g*q,y,z},M*.6,M); add({g*q,y,z},{g*end,y,z},M,0); } } joints+=2*at.side; } }
        if (!o.can) continue; o.blocks/=kPi*R*R*double(at.hubs.size()); o.work=o.kg*(c.stuff[std::size_t(frame)]*c.year+c.kg)+joints*3*c.handHours*c.year+o.drag*c.newton+o.blocks*each*double(at.hubs.size())*c.kg/9.8; if (o.work<best.work) best=o; }
    return best;
}
inline double front(const Hull& h) { return .8*h.wideM*h.highM; }
struct Shell { bool can=false; Hull hull; double kg=0, drag=0, work=1e30; };      // drag: m2
/// The hull: a room for whoever or whatever rides, a skin round it, a nose and a tail as long as they are worth.
inline Shell shell(const goods::Then& t, const goods::Frame& f, const ride::Place& p, const Prices& c, const Stuffs& s, const Ask& a) {
    static const std::array<cabin::detail::Cut,5> cuts{cabin::detail::cut(2),cabin::detail::cut(2.6),cabin::detail::cut(3.5),cabin::detail::cut(5),cabin::detail::cut(9)}; Shell best; struct Room { double l,w,h; }; std::vector<Room> rooms; const double tall=p.tallM;
    // A seat is half as deep as they are tall, a third as broad; who sits is three quarters as high (Ride.h).
    if (a.rows>0) rooms.push_back({a.rows*.5*tall,a.abreast*.33*tall,(a.rows*a.abreast>12 ? 1.15 : .78)*tall}); else for (const double w:{.4,.55,.75,1.,1.3}) for (const double h:{.7,1.,1.4}) { const double l=a.loadKg/a.kgM3/(w*w*h); if (l<w*.7 || l>w*5 || w*h>f.heightM) continue; rooms.push_back({l,w,w*h}); }
    const double q=.5*p.airDense*(a.mps+15)*(a.mps+15);
    for (const auto& r:rooms) for (const auto& u:cuts) { const double k=std::pow(.5,1/u.n), W=r.w/k+.04, H=r.h/k+.04, front=u.fills*W*H, e=std::sqrt(W*H), round=4*std::hypot(W/2,H/2)*(1+.12*(1-2/u.n))*1.05, drop=u.round*std::max(W,H)/2, wide=std::max(W,H), belly=(wide*wide/16+drop*drop)/(2*drop);
        for (const double nose:{.15,.3,.5,.8,1.2}) for (const double tail:{.15,.4,.8,1.3,2.,3.}) { const double L=r.l+(nose+tail)*e, wet=round*(r.l+.75*nose*e+.62*tail*e), fine=L/e, rub=.0035*(1+1.5/std::pow(fine,1.5)+7/(fine*fine*fine));
            const double drag=rub*wet+front*(.55*std::exp(-3.4*nose)*(1+.25*(1-2/u.n))+.28*std::exp(-1.9*tail)*(1+.25*(1-2/u.n)));      // what the wind piles up before a blunt nose, and the hollow behind a short tail
            for (const int i:s.skins) { const auto& m=t.stuff[std::size_t(i)]; const auto& w=cabin::kWays[std::size_t(i)]; const double skin=std::max({q*belly*kSafe/m.pa,a.loadKg*p.gravity*kGusts*L/8*kSafe/(m.pa*W*H),w.least*(w.limp ? 2 : 1)}); if (skin/(.5*std::min(W,H))>w.bends) continue; const double floor=a.loadKg*.10, kg=wet*skin*m.dense*(w.limp ? 1.6 : 1.3)+floor;
                const double work=kg*(c.stuff[std::size_t(i)]*c.year+c.kg)+wet*2*c.handHours*c.year+drag*c.newton; if (work<best.work) { best={true,{i,L,W,H,u.n,nose*e,tail*e,skin,.3,{},a.rows>0},kg,drag,work}; best.hull.eye={L/2-nose*e-.22*tall,0,r.h*.40}; } } } }
    return best;
}
}

/// One wing, given or none.
inline Form one(const goods::Then& t, const goods::Frame& f, const ride::Place& p, const Ask& a) {
    using namespace detail; Form best; if (p.engineW<=0 || p.storeJ<=0 || p.airDense<.02 || p.wet) return best; const double g=p.gravity, rho=p.airDense, v=a.mps, airS=a.airHours*3600, press=.5*rho*v*v, year=3000/std::max(t.hand,1.), life=t.state.art(phenomena::Art::Life);
    Prices c; c.year=p.rate+.06; c.joule=1e-6*p.mjHours/std::max(p.yields,.05); for (int i=0;i<goods::kMakes;++i) c.stuff[std::size_t(i)]=t.stuff[std::size_t(i)].price*year+ride::kMade; c.newton=press*v/.75*(1-a.stands)*airS*c.joule;
    Stuffs s; double fair=1e30, keen=1e30; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const auto& w=cabin::kWays[std::size_t(i)]; if (m.price<=0 || m.pa<3e7 || w.bends<=0 || (Make(i)==Make::Living && life<4) || Make(i)==Make::Earth || Make(i)==Make::Glass || Make(i)==Make::Flint) continue; s.skins.push_back(i); if (w.limp) continue;
        const double kgs=p.kg*.002+c.stuff[std::size_t(i)]*c.year+.4, q=kgs*m.dense/std::pow(m.pa,2/3.), b=kgs*m.dense/m.pa; if (q<fair) { fair=q; s.frame=i; } if (b<keen) { keen=b; s.blade=i; } }
    if (s.frame<0 || s.blade<0 || s.skins.empty()) return best; const auto& bone=t.stuff[std::size_t(s.frame)];
    // A few times round: what a kilogram costs hangs on how heavy all of it is.
    double M=a.loadKg*2.2; c.kg=.02; c.handHours=1; for (int turn=0;turn<2;++turn) { const auto body=shell(t,f,p,c,s,a); if (!body.can) return {}; best=Form{};
        struct Seat { int n, rows, side; bool ring, over; }; std::vector<Seat> seats; if (a.rounds) seats.push_back({a.rounds,a.rounds/std::max(a.across,2),std::max(a.across/2,1),false,false}); else { for (int n=4;n<=12;++n) for (const bool over:{false,true}) { seats.push_back({n,0,0,true,over}); for (int side=1;side<=3;++side) if (n%(2*side)==0 && n/(2*side)>=2) seats.push_back({n,n/(2*side),side,false,over}); } }
        for (const auto& seat:seats) for (const double R:{.25,.35,.45,.6,.75,.95,1.2,1.5,1.9,2.4,3.,3.8,4.8}) { const double r=a.roundM>0 ? a.roundM/2 : R; if (a.roundM>0 && R>.25) break; const double L=body.hull.longM, W=body.hull.wideM, H=body.hull.highM, gap=2.1*r; Place3 at; const int n=seat.n;
            if (seat.ring) { double far=gap/2/std::sin(kPi/n); const double clear=std::hypot(L*.3,W*.5)+r*1.05; if (!seat.over) far=std::max(far,clear); else if (far>=clear) continue; for (int i=0;i<n;++i) { const double w=2*kPi*(i+.5)/n; at.hubs.push_back({far*std::cos(w),far*std::sin(w),0}); } }
            else { at.rows=true; at.along=seat.rows; at.side=seat.side; const double clear=W/2+r*1.05, in=a.armM>0 ? a.armM-(seat.side-1)*gap : seat.over ? gap/2 : std::max(clear,gap/2); if (seat.over && in>=clear) continue; for (int i=0;i<seat.rows;++i) for (int q:{-1,1}) for (int j=0;j<seat.side;++j) at.hubs.push_back({((seat.rows-1)*.5-i)*gap,q*(in+(seat.side-1-j)*gap),0}); }
            double wide=0; for (const auto& h:at.hubs) wide=std::max({wide,2*(std::fabs(h[1])+r),2*(std::fabs(h[0])+r)}); if (wide>a.roomM) continue;
            // What of the rounds blows onto the hull or the wing pushes it down again.
            double under=0; for (const auto& h:at.hubs) for (int i=0;i<24;++i) { const double q=r*std::sqrt((i%3+.5)/3), w=2*kPi*i/24, x=h[0]+q*std::cos(w), y=h[1]+q*std::sin(w); if (x*x/(L*L*.25)+y*y/(W*W*.25)<1 || (std::fabs(x)<a.chordM*.5 && std::fabs(y)<a.spanM*.5)) under+=1./24/n; }
            Form o; double all=M, share=0, tailDrag=0; Rotor blades; Arms held; bool can=true; const double spare=double(n)/(n-2); const double step=under::soil(t).step;
            for (int k=0;k<4 && can;++k) { const double N=all*g/n; blades=rotor(t,p,c,s,{n,N,spare,r,under*1.1+share},a.stands,airS); if (!blades.can) { can=false; break; } held=arms(t,c,s.frame,at,r,N*spare/1.5,L,W,0); if (!held.can) { can=false; break; } share=held.blocks;
                // On the way: thrown down more gently the more air is met, or borne by a wing; its rounds then stand still, and as few as can pull it lean forward.
                const double wing=a.spanM*a.chordM, W0=all*g, disc=n*kPi*r*r, solid=blades.blade.count*(blades.blade.rootM+blades.blade.tipM)/2/(kPi*r); double drag=press*(body.drag+held.drag+tailDrag+n*.0025*r), goes=0; Fin fin; Beam boom; double tailKg=0;
                if (wing>0) { const double cl=W0/(press*wing); if (cl>1.1) { can=false; break; } drag+=press*(.011*2*wing+n*blades.blade.count*blades.blade.longM*(blades.blade.rootM+blades.blade.tipM)/2*.011)+W0*W0/(press*kPi*a.spanM*a.spanM*.8); goes=drag*v/.75;
                    // A wing alone turns over: two fins behind it hold it level and straight, the smaller the farther they stand.
                    double least=1e30; const double level=.5*wing*a.chordM, straight=.035*wing*a.spanM+1.3*front(body.hull)*L*.5; for (const double far:{1.,1.4,1.9,2.6,3.5,4.6}) { const double arm=far*std::max(L*.6,1.2); for (const double slim:{2.,3.,4.5,6.}) { const double need=(slim+2)/slim/1.45, Sh=level/arm*need, Sv=straight/arm*need, S=Sh+Sv, half=std::sqrt(S/2*slim/2), root=S/2/half*2/1.55; if (half>1.2*std::max(H,a.spanM*.3)) continue; const double push=press*.9*S*.5, start=-L/2+.6*body.hull.tailM, len=arm-(-start); if (len<.1) continue;
                            const auto tb=tube(push*len*1.5,bone.pa/kSafe,1,std::max(cabin::kWays[std::size_t(s.frame)].least*.5,.0006)); const auto& sk=t.stuff[std::size_t(s.blade)]; const double skin=std::max(cabin::kWays[std::size_t(s.blade)].least*.5,push/2*half*.45*kSafe/(.56*root*root*.1*sk.pa)), kg=bone.dense*2*kPi*tb.half*.75*tb.wall*len+2.1*S*skin*sk.dense, area=S*.011*2+2*kPi*tb.half*len*.005; const double work=kg*(c.stuff[std::size_t(s.frame)]*c.year+c.kg*2)+area*c.newton; if (work<least) { least=work; tailDrag=area; tailKg=kg; fin={half,root,root*.55,std::atan2(std::sqrt(Sv),std::sqrt(Sh)),-arm}; boom={{start,0,0},{-arm,0,0},tb.half,std::max(tb.half*.5,2.5*tb.wall),1,tb.wall}; } } } if (least>1e29) { can=false; break; } }
                else { if (v>.45*blades.blade.tipMps) { can=false; break; } const double down=W0/(2*rho*disc*std::max(v,4.)); goes=(std::min(W0*down*1.15,blades.hoverW*n*.85)+drag*v)/.8+rho*disc*solid*.011*std::pow(blades.blade.tipMps,3)/8*(1+4.65*v*v/(blades.blade.tipMps*blades.blade.tipMps)); }
                const double hover=blades.hoverW*n, force=std::max(blades.spareW*n,goes*1.25), engines=force/p.engineW*1.2, store=(goes*a.storeS+hover*60)/p.yields/p.storeJ*1.3;
                // Legs: as many and as strong as it needs to stand on after it has dropped, and as far apart that the wind does not turn it over.
                const double z=std::max(step+kGives+.05,.15), hit=all*(g+kDrops*kDrops/(2*kGives)), side=.5*rho*cabin::kGust*cabin::kGust*L*H*.7, stand=std::max(side*(z+H/2)/(all*g)*1.3,.25*H+.1); double legsKg=0, leastLegs=1e30; Few<Beam,6> legs; double sole=0;
                for (int legsN=3;legsN<=6;++legsN) { const double far=stand/std::cos(kPi/legsN), out=std::max(far,W*.4), each=hit/std::min(legsN,3)*1.5, run=std::hypot(std::max(out-W*.3,.05),z+.15*H), M1=each*std::max(out-W*.3,.05)+.3*each*z; const auto tb=tube(M1,bone.pa/kSafe,1,std::max(cabin::kWays[std::size_t(s.frame)].least*.5,.0006)); const double foot=std::sqrt(all*g*1.5/legsN/(kPi*under::soil(t).most)), kg=legsN*(bone.dense*2*kPi*tb.half*.8*tb.wall*run+bone.dense*kPi*foot*foot*.006), area=legsN*2*tb.half*run*.5, work=kg*(c.stuff[std::size_t(s.frame)]*c.year+c.kg)+legsN*2*c.handHours*c.year+area*c.newton; if (work<leastLegs) { leastLegs=work; legsKg=kg; sole=foot; legs={}; for (int i=0;i<legsN;++i) { const double w=2*kPi*(i+.5)/legsN, cx=std::cos(w), cy=std::sin(w), stretch=std::max(1.,L*.32/out); legs.push_back({{cx*std::min(out*.6*stretch,L*.3),cy*W*.32,z+.12*H},{cx*out*stretch,cy*out,.01},tb.half,tb.half*.6,1,tb.wall}); } } }
                const double wingKg=wing>0 ? std::max(2.1*wing*cabin::kWays[std::size_t(s.blade)].least*t.stuff[std::size_t(s.blade)].dense*.6,all*g*kGusts*a.spanM/8*kTires/(t.stuff[std::size_t(s.blade)].pa*.13*a.chordM)*2.2*t.stuff[std::size_t(s.blade)].dense*a.spanM*.5) : 0;
                const double next=a.loadKg+body.kg+blades.kg*n+held.kg+tailKg+legsKg+engines+store+wingKg; if (!(next<a.loadKg*25)) { can=false; break; } const bool still=std::fabs(next-all)<.004*all; all=.35*all+.65*next;
                o.kg=next; o.bladesKg=blades.kg*n; o.armsKg=held.kg; o.hullKg=body.kg; o.legsKg=legsKg; o.tailKg=tailKg+wingKg; o.enginesKg=engines; o.storeKg=store; o.hoverW=hover; o.goesW=goes; o.noiseDb=blades.dB; o.fin=fin; o.boom=boom; o.legs=legs; o.soleM=sole; o.hull=body.hull; o.hull.floorM=z;
                if (wing>0) { const double taper=.55; o.spanM=a.spanM; o.rootM=2*a.chordM/(1+taper); o.tipM=o.rootM*taper; o.wingThick=.14; o.turned=std::min(n,std::max(2,2*int(std::ceil(drag/(all*g/n*.6)/2)))); }
                if (still && k>1) break; }
            if (!can) continue; o.known=true; o.mps=v; o.frame=s.frame; o.blade=blades.blade; o.held=held.held; o.hours=(o.hoverW*a.stands+o.goesW*(1-a.stands))*airS*c.joule+(o.hullKg*c.stuff[std::size_t(body.hull.make)]+(o.armsKg+o.legsKg)*c.stuff[std::size_t(s.frame)]+(o.bladesKg+o.tailKg)*c.stuff[std::size_t(s.blade)]+o.enginesKg*(ride::kEngine+.5)+o.storeKg*.5+(n*(kHubHours+blades.blade.count*(1+3*r))+double(held.beams.size()+o.legs.size())*3)*c.handHours)*c.year+p.deckHours*wide*wide*.3; if (o.hours>=best.hours) continue;
            // The rounds stand as low as they may: over the heads of whoever walks up to it, and clear of the hull where they reach over it.
            const double top=o.hull.floorM+H, high=std::max(under>0 ? top+.1*r+.05 : o.hull.floorM+.8*H,1.12*p.tallM), root=std::min(high,o.hull.floorM+.93*H); o.hubs={}; for (const auto& h:at.hubs) o.hubs.push_back(h); for (auto& h:o.hubs) h[2]=high; o.arms={}; for (const auto& b:held.beams) o.arms.push_back(b); for (auto& b:o.arms) { const auto lift=[&](V3& q) { const double in=std::max(std::fabs(q[0])/(L*.42),std::fabs(q[1])/(W*.5)); q[2]=in<=1.001 && !at.rows ? root : high-.04*r; }; lift(b.a); lift(b.b); } o.boom.a[2]=o.boom.b[2]=o.hull.floorM+.62*H; best=o; }
        if (!best.known) return best; M=best.kg; c.kg=(best.hoverW*1.5*a.stands+best.goesW*(a.spanM>0 ? .3 : .6)*(1-a.stands))*airS*c.joule/best.kg+.001; }
    return best;
}
/// With a wing or without, whichever is cheaper; where nothing goes as fast as it is asked to, it goes slower.
inline Form seek(const goods::Then& t, const goods::Frame& f, const ride::Place& p, Ask a) {
    for (int slower=0;slower<5;++slower, a.mps*=.8) { auto best=one(t,f,p,a); if (a.spanM<=0 && !a.rounds) for (const double span:{2.5,3.5,5.,7.,10.}) for (const double slim:{10.}) { auto b=a; b.spanM=span; b.chordM=span/slim; if (span>a.roomM) continue; const auto o=one(t,f,p,b); if (o.known && (!best.known || o.hours<best.hours)) best=o; } if (best.known || a.rounds) return best; }
    return {};
}
} // namespace aiverse::genesis::craft
