#pragma once
// GENESIS, the form of a cabin that hangs from a thread, found by trying: how long, wide and high it is, how round, whether its ends run out, what its skin is of and how thick, how many ribs it needs,
// by how many rods it hangs, on how many sides one gets at the load; then the thread that bears it and the masts under the thread. What costs the least work of a year stays. docs/cart.md
//
//   const auto f=cabin::seek(then, frame, {.loadKg=1000, .mps=5, .wideM=1.4, .yearKm=9000, .tonKm=.02, .rope=goods::Make::Iron});      // f.known; metres, numbers of goods::Make
#include "Goods.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::cabin {
using goods::Make;
struct Ask { double loadKg=300, mps=5, wideM=1.4, streetM=3, yearKm=5000, tonKm=.05, kgM3=400; Make rope=Make::Thread; bool stands=false, shafts=false; int riders=0; };      // wideM: there is room for so much; tonKm: work of a year for a ton over a km, as Carriage.h has it; stands: on what Under.h finds, not on a thread; shafts: whoever pulls it holds it level, so it may stand on one axle; riders: so many sit in it, a seat has six tenths of their height to itself
/// bend: of the section, 2 an ellipse, 12 a box; nose: how much of its length its ends take to close, 0: flat walls; hang: rods; doors: sides one loads from. skinM, ribM: how thick; barM, ropeM, mastM, beamM: radii; gapM: from mast to mast.
struct Form { bool known=false; int hull=0, frame=0, mast=0; double longM=0, wideM=0, highM=0, bend=2, nose=0, doorM=.5, skinM=0, ribM=0, barM=0, ropeM=0, mastM=0, beamM=0, gapM=17, sagM=.6, kg=0, work=1e30; int ribs=0, hang=1, doors=1; };

// GIVEN(cabin-stuffs): what only bears a pull; how far a sheet can be bent before it breaks, 9: it takes any form while it is made; the thinnest there is, m; to come out of the stuffs themselves (Phenomena.h).
struct Way { bool limp; double bends, least; };
inline constexpr std::array<Way,goods::kMakes> kWays{{{false,.006,.008},{false,.03,.008},{false,.004,.005},{true,9,.002},{false,0,.03},{false,9,.02},{false,9,.004},{true,9,.0008},{true,9,.0003},{false,.15,.0008},{false,.25,.0008},{false,.10,.0010},{false,9,.004},{false,9,.0010},{false,0,.01}}};
// GIVEN(cabin-safe): nothing bears more than a quarter of what breaks it, and a load that swings weighs double; a gust of 20 m/s; a load comes in pieces of 25 kg, two fifths of it pour into any corner.
inline constexpr double kSafe=4, kSwing=2, kGust=20, kPiece=25, kPours=.4;
// GIVEN(cabin-work): bare hours for a metre of seam, a rib, a rod with its sheave, a door, a hole for a mast; the more they know the less.
inline constexpr double kHours=3000;
// GIVEN(cabin-turn): streets bend with a radius of 60 m, and a thread stays within a quarter of their width; to come out of the streets themselves.
inline constexpr double kTurn=60;
inline constexpr double kSeam=.6, kRib=1.5, kRod=8, kDoor=4, kHole=12;

namespace detail {
/// Share of its box a section fills, the share of the box that is a square room in it, how round its floor is and its sharpest corner, both in halves of its width; high: over wide.
struct Cut { double n, fills, room, round; };
inline Cut cut(double n) { Cut c{n,0,0,0}; const int all=200; for (int i=0;i<all;++i) { const double x=(i+.5)/all; c.fills+=std::pow(1-std::pow(x,n),1/n)/all; } c.room=std::pow(.5,2/n); c.round=1-std::pow(1-std::pow(.5,n),1/n); return c; }
inline double corner(double n, double a, double b) {      // the smallest radius of |x/a|^n+|z/b|^n=1
    double least=1e9; const auto at=[&](double u) { return std::array<double,2>{a*std::pow(std::cos(u),2/n),b*std::pow(std::sin(u),2/n)}; }; for (int i=2;i<30;++i) { const double u=i*1.5707963/31, h=.03; const auto p=at(u-h), q=at(u), r=at(u+h); const double A=std::hypot(q[0]-p[0],q[1]-p[1]), B=std::hypot(r[0]-q[0],r[1]-q[1]), C=std::hypot(r[0]-p[0],r[1]-p[1]), S=std::fabs((q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0])); if (S>1e-12) least=std::min(least,A*B*C/(2*S)); } return least;
}
}

/// The thread that bears a load and the masts under it, for a metre of a way there and back; year: work of a year. It sags by a twenty-fifth of its span under a cabin in the middle; the farther apart the masts, the thicker it is and the higher they stand.
struct Line { double gapM=0, sagM=0, ropeM=0, mastM=0, beamM=0, ropeKg=0, mastKg=0, year=1e30; };
/// Ribs, rods and masts bend: of what is stiff that which costs least for a given strength; -1: there is nothing. haul: what a kilogram costs a year to be carried along.
inline int stiffest(const goods::Then& t, double haul) {
    const double life=t.state.art(phenomena::Art::Life); int frame=-1; double least=1e30; for (int k=0;k<goods::kMakes;++k) { const auto& m=t.stuff[std::size_t(k)]; const auto& w=kWays[std::size_t(k)]; if (m.price<=0 || m.pa<=0 || w.bends<=0 || w.limp || (Make(k)==Make::Living && life<4) || Make(k)==Make::Glass || Make(k)==Make::Earth) continue;
        const double q=(m.price*(1/std::max(m.lasts,.3)+1/t.patience)+haul)*m.dense/std::pow(m.pa,2/3.); if (q<least) { least=q; frame=k; } } return frame;
}
inline Line line(const goods::Then& t, const goods::Frame& f, Make rope, Make frame, double kg, double highM, double longM, double wideM, double streetM, double mps, double most) {
    const auto& cord=t.stuff[std::size_t(rope)]; const auto& stiff=t.stuff[std::size_t(frame)]; const auto year=[&](const goods::Stuff& m) { return m.price*(1/std::max(m.lasts,.3)+1/t.patience); };
    const double g=std::max(f.gravityG,.03)*9.80665, gust=.5*std::max(t.state.ground.air,0.)*(mps+kGust)*(mps+kGust), bears=stiff.pa/kSafe, ease=std::pow(.8,std::min(t.craft(),12.))/kHours, all=kg*g; Line best;
    for (double gap=5;gap<=most;gap*=1.1) {
        double thick=0; for (int i=0;i<4;++i) thick=(all*1.3*6.25+thick*cord.dense*g*gap*3.1)*kSafe/std::max(cord.pa,1e6); const double sag=gap/25, high=2.2*f.heightM+highM+.6+sag, out=streetM/2+.7*f.heightM, bend=all*1.3*(out+wideM)+gust*(longM*highM*high+.1*high*high), mast=std::cbrt(4*bend/(3.1416*bears)), beam=std::cbrt(4*all*1.3*(out+wideM)/(3.1416*bears));
        const double ropeKg=2*thick*cord.dense, mastKg=3.1416*(mast*mast*high*1.2+beam*beam*(out+wideM))*stiff.dense/gap, cost=ropeKg*year(cord)+mastKg*year(stiff)+kHole*ease*(1/15.+1/t.patience)/gap; if (cost<best.year) best={gap,sag,std::sqrt(thick/3.1416),mast,beam,ropeKg,mastKg,cost}; }
    return best;
}

inline Form seek(const goods::Then& t, const goods::Frame& f, const Ask& a) {
    const double g=std::max(f.gravityG,.03)*9.80665, rho=std::max(t.state.ground.air,0.), ease=std::pow(.8,std::min(t.craft(),12.))/kHours, P=a.loadKg*g*kSwing, V=a.loadKg/a.kgM3, gust=.5*rho*(a.mps+kGust)*(a.mps+kGust), life=t.state.art(phenomena::Art::Life);
    const auto usable=[&](int k) { const auto& m=t.stuff[std::size_t(k)]; return m.price>0 && m.pa>0 && kWays[std::size_t(k)].bends>0 && (Make(k)!=Make::Living || life>=4); }; const auto year=[&](int k) { const auto& m=t.stuff[std::size_t(k)]; return m.price*(1/std::max(m.lasts,.3)+1/t.patience); };
    const int frame=stiffest(t,a.tonKm*a.yearKm/1000); if (frame<0) return {};
    const auto& stiff=t.stuff[std::size_t(frame)]; const double bears=stiff.pa/kSafe, drawn=a.tonKm*a.yearKm/1000*.5, trips=a.yearKm*1000/std::max(400.,a.mps*200), pieces=trips*a.loadKg/kPiece, step=t.hand/kHours/std::max(f.walkMps,.1)/3600, reach=f.arm+.3*f.heightM;
    static const std::array<detail::Cut,6> cuts{detail::cut(2),detail::cut(2.5),detail::cut(3.2),detail::cut(4.5),detail::cut(7),detail::cut(12)}; Form best;
    for (const auto& c:cuts) for (const double tall:{.6,.7,.8,.9,1.,1.15,1.3,1.5,1.7,2.,2.4}) for (const double nose:{0.,.2,.4,.7,1.}) for (const double w:{.35,.45,.55,.65,.75,.85,1.}) {
        const double W=a.wideM*w, H=W*tall; if (H>(a.stands && a.riders<=0 ? 1. : 1.2)*f.heightM) continue;      // nobody stows higher than the arms go
        if (a.riders>0 ? H<.90*f.heightM : tall>1.7) continue;      // who sits is three quarters as high, on a seat of a quarter
        const double area=c.fills*W*H; const double held=(kPours+(1-kPours)*c.room/c.fills)*(1-.55*nose); double L=V/(area*held); if (a.riders>0) L=std::max(L,std::ceil(a.riders/(W>.8*f.heightM ? 2. : 1.))*.6*f.heightM/(1-.45*nose)+.1); if (L<W*.6 || L>W*6 || W/2+L*L/(8*a.streetM)>.5*a.streetM) continue;
        const double around=4*std::hypot(W/2,H/2)*(1+.12*(1-2/c.n))*1.05, drop=c.round*H/2, belly=(W*W/16+drop*drop)/(2*drop), sharp=detail::corner(c.n,W/2,H/2), skinArea=around*L*(1-.3*nose)+2*area*(1-nose), press=std::max(P/(W*std::pow(.5,1/c.n)*2*L*.5),gust), front=.5*rho*a.mps*a.mps*(.25+.65*(1-nose)*(1-nose))*area;
        const double door=std::max(.36*f.heightM,.35); if (door>L*.8) continue;
        for (int k=0;k<goods::kMakes;++k) { if (!usable(k)) continue; const auto& m=t.stuff[std::size_t(k)]; const auto& way=kWays[std::size_t(k)]; const double s=m.pa/kSafe; for (int hang=1;hang<=3;++hang) {
            if (a.stands ? hang==3 || (hang==1 && !a.shafts) : hang==1 && .08*L/(.5+H/2)>.12) continue; const double bow=P*L*(hang==1 ? .125 : hang==2 ? .0215 : .0085);
            for (int ribs=2;ribs<=14;++ribs) { const double far=L/ribs; double skin=press*belly/s; if (!way.limp) skin=std::min(skin,far*std::sqrt(.5*press/s)); double beams=0; if (way.limp) beams=8*std::max(bow/(H*bears),1.5e-4)*L*stiff.dense; else skin=std::max(skin,bow/(s*W*H)); skin=std::max(skin,way.least);
                // A sheet that cannot be bent so far is cut, and its edges are joined: a box. What is neither bent nor a box is not made.
                double seams=2*L; const bool splits=skin/(2*sharp)>way.bends; if (splits && c.n<12) continue; if (splits) seams+=4*L+2*around; if (nose>0 && way.bends<1) { if (skin/(.5*std::min(W,H))>way.bends) continue; seams+=2*around/.25*nose*L*.5; } else if (nose<=0) seams+=2*around;
                const double rib=std::cbrt(6*press*far*W*W*(.02+.063*(1-2/c.n))/bears), bar=a.stands ? 0 : std::sqrt(P/hang*2/(3.1416*bears)), frameKg=ribs*rib*rib*around*stiff.dense+beams+hang*(bar*bar*3.1416*(.6+H)*stiff.dense*2+2), shellKg=skin*skinArea*m.dense;
                for (int doors=1;doors<=2;++doors) { if ((doors==2 ? W/2 : W)>reach && H<1.05*f.heightM) continue;
                    const double work=shellKg*year(k)+frameKg*year(frame)+ease*(kSeam*seams+kRib*ribs+kRod*hang+kDoor*doors)*(1/8.+1/t.patience)+(shellKg+frameKg)*drawn+front*a.yearKm*1000/3.156e7*std::max(t.watt,0.)*1.5+pieces*step*2*(L/4+W/(2*doors));
                    if (work<best.work) { best={true,k,frame,frame,L,W,H,c.n,nose,door,skin,rib,bar,0,0,0,17,.6,shellKg+frameKg,work,ribs,hang,doors}; } } } } } }
    if (!best.known) return best;
    if (a.stands) return best;
    const Line l=line(t,f,a.rope,Make(best.frame),a.loadKg+best.kg,best.highM,best.longM,a.wideM,a.streetM,a.mps,std::sqrt(2*kTurn*a.streetM)); best.gapM=l.gapM; best.sagM=l.sagM; best.ropeM=l.ropeM; best.mastM=l.mastM; best.beamM=l.beamM;
    return best;
}
} // namespace aiverse::genesis::cabin
