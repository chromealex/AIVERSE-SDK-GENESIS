#pragma once
// The craft that takes folk to their home in orbit and back, the neck where it waits there, and the first thing a people ever put up. All sizes are those of
// src/Ferry.h: how blunt its end is, how steep its walls stand, what is thrown away before it falls. The stuff of the craft gives the skin. Metres.
//
//   const Mesh m=rocket::ferried(taste, ferry, folkTall);      // its hatch at the origin, its blunt end at +z
//   const Mesh n=rocket::necked(taste, quay, ferry);           // the neck and a collar for every craft, axes of the home
//   const Mesh o=rocket::firstborn(taste, first);              // its middle at the origin
#include "../../src/Ferry.h"
#include "GrownHull.h"

namespace genesis::world::rocket {
namespace ferry=aiverse::genesis::ferry;
constexpr double kCollar=.3;      // m between the wall of the home and the roof of the craft

namespace ferry_ {
/// A skin that goes round: line(k) gives radius and height, high: of the pieces over their joints, m. Pieces as large as `piece`.
template<class Line, class Tint> void skin(Mesh& m, Line line, double wide, double long_, double piece, double high, bool tied, Tint tint, Stuff s, bool far) {
    const int around=std::max(6,int(std::lround(2*kPi*wide/piece))), along=std::max(1,int(std::lround(long_/piece))); const int cols=std::clamp(around*(far ? 1 : 6),24,260), rows=std::clamp(along*(far ? 2 : 6),far ? 6 : 12,170);
    const auto part=[=](double a, double k, double& u, double& v) { v=std::min(k,.99999)*along; u=a*around+(int(v)%2 ? .5 : 0); };
    hide(m,cols,rows,0,[&](double a, double k) { k=std::clamp(k,0.,1.); double u, v; part(a,k,u,v); const double p=fold(u), q=fold(v), up=tied ? std::sqrt(std::max(0.,std::sin(kPi*p)*std::sin(kPi*q))) : std::min(1.,std::min({p,1-p,q,1-q})*9); const auto here=line(k), a0=line(std::max(k-.004,0.)), a1=line(std::min(k+.004,1.)); double nr=a1[1]-a0[1], nz=a0[0]-a1[0]; const double l=std::sqrt(nr*nr+nz*nz)+1e-12; nr/=l; nz/=l; const double e=high*(up-.5)*std::min(1.,here[0]/(wide*.2)), w=2*kPi*a, r=std::max(here[0]+nr*e,1e-4); return V{r*std::cos(w),r*std::sin(w),here[1]+nz*e}; },
        [&](double a, double k) { double u, v; part(a,k,u,v); return tint(std::min({fold(u),1-fold(u),fold(v),1-fold(v)}),dice(unsigned(int(std::floor(u))%around*131+int(v)*17),7),k); },s,2*kPi*wide,long_);
}
} // namespace ferry_

inline Mesh ferried(const Taste& t, const ferry::Ferry& f, double folk, bool far=false) {
    Mesh m; const double R=f.wide, top=std::max(R-f.tall*std::tan(f.slope),f.hatch*1.05), c=kCollar, foot=c+f.tall, cap=f.cap(); const int n=far ? 24 : 64; const bool tied=!(t.craft==Craft::Cast || t.craft==Craft::Carved || t.craft==Craft::Frozen || t.craft==Craft::Built);
    // From the hatch over a round shoulder down its walls: what is blown tight has no corners.
    const double turn=std::min({(top-f.hatch)*.75,f.tall*.35,R*.45}), roof=top-turn-f.hatch, wall=f.tall-turn, all=roof+turn*1.57+wall;
    const auto line=[&](double k) -> std::array<double,2> { double s=k*all; if (s<roof) return {f.hatch+s,c-.02+s/std::max(roof,1e-6)*.02}; s-=roof; if (s<turn*1.57) { const double a=s/turn; return {top-turn+turn*std::sin(a),c+turn*(1-std::cos(a))}; } s=std::min((s-turn*1.57)/std::max(wall,1e-6),1.); return {top+(R-top)*s,c+turn+wall*s}; };
    m.lit(1,0,.05,0); ferry_::skin(m,line,R,all,std::clamp(R*.42,.35,1.1),tied ? R*.045 : R*.012,tied,[&](double seam, double one, double k) { const Colour q=mix(t.hull,t.second,.08+.22*one+(k>.93 ? .5 : 0)); return seam<.05 ? mix(q,t.accent,.45) : q; },t.stuff(),far);
    // The hatch, and the ring by which it holds on.
    m.lit(1,0,.05,0); m.turned({0,0,0},{0,0,1},{{f.hatch*.92,.02},{f.hatch*1.12,.02},{f.hatch*1.16,c*.5},{f.hatch*1.30,c+.03}},n,t.second,as(t.stuff()));
    // One window for every seat, as many as find room side by side, as high as the eyes of those who sit there.
    const double pane=std::min(folk*.13,R*.16), level=c+turn+wall*.30, across=line((roof+turn*1.57+wall*.30)/all)[0]; const int eyes=std::clamp(std::min(f.seats,int(2*kPi*across/(pane*3.4))),1,24); for (int i=0;i<eyes;++i) { const double a=2*kPi*(i+.5)/eyes; const V d{std::cos(a)*std::cos(f.slope),std::sin(a)*std::cos(f.slope),-std::sin(f.slope)}, p{across*std::cos(a),across*std::sin(a),level}; m.lit(.7,0,0,0); m.turned(p-d*(R*.02),d,{{pane*1.45,0},{pane*1.40,R*.045},{pane*1.12,R*.05},{pane*1.0,R*.02}},far ? 8 : 18,t.second,as(t.stuff())); m.lit(1,0,0,0); m.turned(p,d,{{pane*1.02,0},{0,.012}},far ? 8 : 18,dice(t.seed+unsigned(i),83)<.8 ? t.glow : mix(t.glow,t.hull,.85),as(kLamp)); }
    // Small jets in fours turn it: each looks out of its own pit.
    if (!far) for (int i=0;i<4;++i) { const double a=2*kPi*(i+.25)/4, z=c+turn+wall*.72, r=line((roof+turn*1.57+wall*.72)/all)[0]; const V d{std::cos(a),std::sin(a),0}, s{-d.y,d.x,0}; for (int g=0;g<4;++g) { const V o=s*((g%2 ? 1 : -1)*R*.065)+V{0,0,(g/2 ? 1 : -1)*R*.065}; m.lit(.5,0,.2,0); m.turned(d*(r-R*.02)+V{0,0,z}+o,d,{{R*.02,0},{R*.045,R*.06},{R*.04,R*.06},{R*.015,R*.02}},12,t.second,as(kBurnt)); } }
    // Down it comes under a cloth, that lies folded beneath a lid on its shoulder, or on jets low in its walls.
    m.lit(1,0,.05,0); if (f.land==ferry::Land::Cloth) { const double q=std::min(std::cbrt(f.mass*.05/500)*.5,(top-f.hatch)*.62), a=.6, r=f.hatch+(top-f.hatch)*.55; m.turned({r*std::cos(a),r*std::sin(a),c+turn*.35},{0,0,-1},{{q,-turn*.3},{q*1.02,turn*.18},{q*.85,turn*.30},{0,turn*.34}},far ? 10 : 28,t.accent,as(t.stuff())); }
    else for (int i=0;i<4;++i) { const double a=2*kPi*i/4; const V d{std::cos(a),std::sin(a),0}; m.lit(.6,0,.4,0); m.turned(d*(R*.93)+V{0,0,foot-R*.22},unit(d*.45+V{0,0,1}),{{0,-R*.02},{R*.05,0},{R*.11,R*.20},{R*.10,R*.20},{R*.03,R*.04}},far ? 10 : 24,t.second,as(kBurnt)); }
    if (f.shed<=0) {      // The end it falls on: eaten away and put on anew each time, or tiles that glow and last.
        const bool burns=f.skin==ferry::Skin::Burns; const double edge=R*.05, open=std::asin(std::min(1.,(R-edge*.2)/f.round)), mid=foot+cap-f.round; m.lit(1,0,.25,0); m.turned({0,0,foot},{0,0,1},{{R,-.02},{R*1.03,edge*.4},{R*1.01,edge}},n,t.second,as(kBurnt));
        ferry_::skin(m,[&](double k) -> std::array<double,2> { const double a=open*(1-k); return {std::max(f.round*std::sin(a),1e-3),mid+f.round*std::cos(a)}; },R,f.round*open,burns ? .16 : .30,.012,false,[&](double seam, double one, double k) { const Colour q=burns ? mix(Colour{.17,.095,.05,.3},Colour{.29,.18,.10,.3},one*.7) : mix(Colour{.030,.030,.033,.5},Colour{.085,.080,.078,.5},one*.6); (void)k; return seam<.07 ? q*.45 : q; },kBurnt,far); return m; }
    // What is thrown away: a skirt with cells all round it, the tanks and the bell within.
    const double low=foot+cap*.35, end=foot+cap+f.shed, S=R*.985, strip=std::min(end-low,f.cells/(2*kPi*S)), z0=end-strip; m.lit(1,0,.1,0); m.turned({0,0,0},{0,0,1},{{R*1.01,foot-.01},{R*1.02,foot+R*.04},{S,foot+R*.05},{S,end-.02},{S*1.012,end-.01},{S*1.012,end+.03},{S*.96,end+.03},{S*.94,end-R*.10}},n,mix(t.hull,t.second,.6),as(t.stuff()));
    m.lit(1,1,0,0); const int cols=std::max(8,int(2*kPi*S/.42)), rows=std::max(1,int(std::lround(strip/.42))); for (int i=0;i<(far ? 0 : cols);++i) for (int j=0;j<rows;++j) { const double a=2*kPi*(i+.5)/cols; const V d{std::cos(a),std::sin(a),0}, y{-d.y,d.x,0}; const double h=strip/rows; m.block(d*(S*std::cos(kPi/cols)+.012)+V{0,0,z0+h*(j+.5)},{.012,S*std::sin(kPi/cols)*.95,h*.475},t.craft==Craft::Grown || t.craft==Craft::Reef ? Colour{.050,.135,.062,.6} : t.craft==Craft::Spun ? Colour{.085,.080,.17,.8} : Colour{.035,.065,.15,.92},as(kSail),d,y); }
    if (far) m.turned({0,0,0},{0,0,1},{{S+.02,z0},{S+.02,end-.05}},n,Colour{.035,.065,.15,.92},as(kSail));
    m.lit(.6,0,.3,0); m.turned({0,0,end-R*.10},{0,0,1},{{S*.94,0},{R*.3,R*.02},{0,R*.02}},n,mix(t.second,t.hull,.3),as(t.stuff())); m.turned({0,0,end-R*.10},{0,0,1},{{R*.10,0},{R*.13,R*.10},{R*.27,R*.42},{R*.26,R*.42},{R*.11,R*.12},{0,R*.10}},far ? 12 : 32,t.second,as(kBurnt)); return m;
}

/// The still neck of a home that turns, and a collar wherever a craft can hold on.
inline Mesh necked(const Taste& t, const ferry::Quay& q, const ferry::Ferry& f, double folk, bool far=false) {
    Mesh m; if (q.r>0) { shape::Body b; b.kind=shape::P::Hold; const auto a=grown_::as3(q.from), e=grown_::as3(q.to), d=e-a; const double l=std::sqrt(dot(d,d)); const V z=d*(1/l); const double r=q.r-.12; b.at={(a.x+e.x)/2,(a.y+e.y)/2,(a.z+e.z)/2}; b.axis={z.x,z.y,z.z}; b.r=r; b.skin=.0; b.half=std::max(l/2-r,.05); grown_::body(m,t,b,folk,far); m.lit(1,0,.1,0); m.turned(grown_::as3(q.ring)-z*.25,z,{{q.r*.9,0},{q.r*1.18,.06},{q.r*1.18,.24},{q.r*1.12,.27},{q.r*1.18,.30},{q.r*1.18,.48},{q.r*1.0,.56}},far ? 24 : 72,t.second,as(kIngot)); }
    for (const auto& b:q.berths) { m.lit(1,0,.05,0); m.turned(grown_::as3(b.at),grown_::as3(b.out),{{f.hatch*1.5,-.35},{f.hatch*1.34,-.02},{f.hatch*1.22,.02},{f.hatch*.95,.04}},far ? 12 : 36,t.accent,as(t.stuff())); } return m;
}

/// The first thing they put up: two halves with a belt, cells laid into its skin, and two pairs of rods that sing whichever way it tumbles.
inline Mesh firstborn(const Taste& t, const ferry::First& o) {
    Mesh m; const bool soft=t.craft==Craft::Grown || t.craft==Craft::Reef || t.craft==Craft::Spun; const double R=o.ball; const Colour bright=soft ? mix(t.hull,{.86,.80,.66,.9},.45) : Colour{.80,.78,.74,.95}; const Stuff s=soft ? t.stuff() : kIngot;      // it takes in `shine` times the light a black skin would for the warmth it sends off: only a polished one does
    std::vector<std::array<double,2>> half; for (int i=0;i<=40;++i) { const double a=kPi*(i/40.-.5); half.push_back({std::max(R*std::cos(a),1e-5),R*std::sin(a)}); } m.lit(1,0,0,0); m.turned({},{0,0,1},half,96,bright,as(s));
    const double w=R*.035; m.turned({},{0,0,1},{{R*.98,-w*1.6},{R*1.07,-w*1.4},{R*1.07,-w*.2},{R*1.055,0},{R*1.07,w*.2},{R*1.07,w*1.4},{R*.98,w*1.6}},96,mix(bright,t.accent,.35),as(s)); for (int i=0;i<24;++i) { const double a=2*kPi*(i+.5)/24; const V d{std::cos(a),std::sin(a),0}; m.turned(d*(R*1.035)+V{0,0,w*1.3},{0,0,1},{{R*.016,0},{R*.016,R*.02},{0,R*.024}},6,t.second,as(kIngot)); }
    // The cells lie where a ball has room for flat pieces: in rings on both halves, as much as its rods and works drink.
    const int count=16; const double side=o.cells>0 ? std::sqrt(o.cells/count)*.5 : 0; for (int g:{-1,1}) for (int i=0;i<count/2 && side>0;++i) { const double a=2*kPi*(i+(g>0 ? .25 : .75))/(count/2.), h=.62; const V d{std::cos(h)*std::cos(a),std::cos(h)*std::sin(a),g*std::sin(h)}, y{-std::sin(a),std::cos(a),0}; const double q=std::min(side,R*std::cos(h)*kPi/(count/2.)*.86), flat=std::sqrt(std::max(0.,R*R-q*q)); m.lit(1,0,0,0); m.block(d*(flat+R*.025),{R*.03,q*1.10,q*1.10},mix(bright,t.second,.5),as(s),d,y); m.lit(1,1,0,0); for (int u=0;u<2;++u) for (int v=0;v<2;++v) { const V z=cross(d,y); m.block(d*(flat+R*.058)+y*((u-.5)*q*1.0)+z*((v-.5)*q*1.0),{R*.006,q*.47,q*.47},Colour{.030,.045,.13,.95},as(kSail),d,y); } }
    // Two pairs, each a dipole half a wave long; no pair lies in the shadow of the other.
    for (int i=0;i<4;++i) { const double a=kPi/4+i*kPi/2; const V d=unit(V{std::cos(a),std::sin(a),i%2 ? .55 : -.55}); m.lit(1,0,0,0); m.turned(d*(R*.97),d,{{R*.13,0},{R*.12,R*.06},{R*.06,R*.13},{o.thick*2.2,R*.24},{0,R*.24}},24,t.second,as(kIngot)); m.pipe(d*(R*1.1),d*(R+o.rod),std::max(o.thick,.0035),mix(bright,t.second,.3),as(kIngot),10); m.turned(d*(R+o.rod),d,{{o.thick*2.2,-o.thick*2},{o.thick*2.6,0},{0,o.thick*2.4}},12,t.glow,as(kIngot)); }
    return m;
}
} // namespace genesis::world::rocket
