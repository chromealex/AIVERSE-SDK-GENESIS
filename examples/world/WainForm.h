#pragma once
// What carries the loads of a settlement (Haul.h), counted from numbers: no model is loaded, and nothing is taken from our own carts and ships. Bustle.h draws them.
// Metres for a body of 1.72 m, x forward, y to the left, z up. A wheel, a leg and a rod turn or stretch as a whole, so each is a part of its own.
#include "HamletKit.h"
#include "../../src/Cart.h"
#include "../../src/Nation.h"
#include <array>
#include <map>

namespace genesis::world::wain {
namespace nation=aiverse::genesis::nation;

using hamlet::V; using hamlet::Colour; using hamlet::Mesh; using camp::cross; using camp::dot; using camp::unit; using camp::operator+; using camp::operator-; using camp::operator*; using hamlet::operator*;
/// The shader of Bustle.h draws the grain of each. Shell: what the craft of the people makes; Woven: cloth and mats; Cord: ropes, stalks; Glow: gives light at night; Load: sacks; Inner: the dark inside.
enum Stuff : std::uint8_t { kShell, kWoven, kCord, kGlow, kLoad, kInner, kWing };
struct Any { std::uint8_t v; constexpr operator hamlet::Stuff() const { return hamlet::Stuff(v); } constexpr operator camp::Stuff() const { return camp::Stuff(v); } };
constexpr Any as(Stuff s) { return {std::uint8_t(s)}; }
constexpr double kPi=planet::kPi;

/// Baskets: on the back of a tame beast. Rod: a metre along x, stretched to a thread, a leg, a mast. Mast: the arm over the road, its thread points at y 0. Mouth: of a burrow, its way out along x.
enum Part { kRim, kHoop, kBody, kLeg, kFoot, kBaskets, kPod, kRod, kArm, kGlider, kCapsule, kMouth, kSled, kHull, kSail, kBed, kWheel, kCargo, kPole, kJar, kPack, kSheaf, kParts };      // from kJar on: what people bear; a metre is a metre, they come in the size of who bears them
constexpr double kRimR=1.18;        // of the wheel

/// Colours of what a craft makes: shares of light given back, linear.
struct Hues { Colour shell, trim, woven, cord, glow; };
inline Hues hues(nation::Craft c) {
    using K=nation::Craft; const Colour cord{.23,.17,.11,.1};
    switch (c) { case K::Cast: return {{.085,.070,.075,.75},{.42,.17,.06,.6},{.50,.36,.20,.1},cord,{1,.42,.10,1}}; case K::Grown: return {{.20,.24,.10,.45},{.42,.33,.14,.3},{.34,.40,.16,.15},{.19,.22,.09,.2},{.30,1,.48,1}};
        case K::Spun: return {{.62,.58,.50,.5},{.34,.20,.36,.5},{.70,.66,.60,.3},{.60,.57,.52,.3},{.62,.70,1,1}}; case K::Frozen: return {{.52,.66,.74,.9},{.18,.30,.40,.8},{.44,.40,.36,.1},cord,{.55,.90,1,1}};
        case K::Carved: return {{.40,.33,.26,.2},{.20,.16,.13,.3},{.40,.26,.17,.1},cord,{1,.75,.36,1}}; default: return {{.60,.48,.44,.75},{.24,.42,.42,.7},{.38,.44,.34,.2},{.26,.30,.22,.2},{.25,.85,.95,1}}; }
}
/// Of goods::Make: what each looks like as it is worked, the last its gleam. GIVEN(stuff-hues): to come out of the stuffs of their own planet (Matter.h).
inline Colour hueOf(int make, Colour other) {
    static constexpr Colour all[]{{.34,.23,.12,.2},{.45,.40,.20,.15},{.68,.62,.48,.45},{.36,.22,.13,.2},{.24,.24,.25,.3},{.44,.38,.31,.1},{.22,.33,.13,.45},{.70,.66,.56,.3},{.60,.60,.50,.6},{.20,.20,.21,.85},{.52,.24,.12,.85},{.58,.60,.62,.85},{.34,.48,.50,1},{.045,.047,.05,.8},{.62,.70,.76,1}}; return make>=0 && make<15 ? all[make] : other;
}
/// Of a people and of what its carrier is made of: the skin of the one, the ropes and rails of the other.
inline Hues hues(nation::Craft craft, const aiverse::genesis::cart::Cart& c) { auto h=hues(craft); if (c.known && c.hull>=0) { const auto own=h.shell; h.shell=hueOf(c.hull,h.shell); h.trim=c.way>=0 ? hueOf(c.way,h.trim) : own; } return h; }
inline Colour dim(Colour c, double k) { return c*k; }

/// A ring round the y axis: its section is given by half its width and its thickness.
inline void ring(Mesh& m, double r, double wide, double thick, Colour c, Stuff s, int sides=48, double y=0) {
    std::vector<std::array<double,2>> l; constexpr int n=10; for (int i=0;i<=n;++i) { const double a=2*kPi*i/n; l.push_back({r+thick*std::sin(a),wide*std::cos(a)*-1}); } m.turned({0,y,0},{0,1,0},l,sides,c,as(s));
}
/// An egg: half sizes, `sharp` below 1 draws its ends out.
inline void egg(Mesh& m, V at, V half, Colour c, Stuff s, int nu=22, int nv=12, double sharp=1, double low=1) {
    m.sheet(nu,nv,[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5), q=std::pow(std::max(std::cos(b),0.),sharp); double z=q*std::sin(a)*half.z; if (z<0) z*=low; return V{at.x+half.x*std::sin(b),at.y+half.y*q*std::cos(a),at.z+z}; },c,as(s));
}
inline void lamp(Mesh& m, V at, double r, const Hues& h) { m.lit(1,1,0,0); egg(m,at,{r,r,r*1.25},h.glow,kGlow,10,6); m.lit(1,0,.3,.4); }
/// Sacks and rolls bound with cords, on a bed of 2x by 2y.
inline void bundle(Mesh& m, V at, double x, double y, double high, const Hues& h, unsigned seed) {
    const int n=7; for (int i=0;i<n;++i) { const double a=hamlet::dice(seed,unsigned(i)), b=hamlet::dice(seed,unsigned(i+20)), c=hamlet::dice(seed,unsigned(i+40)); const int row=i/4; const double px=at.x+((i%4)/3.-.5)*1.45*x*(row ? .72 : 1)+.05*(a-.5), py=at.y+((i%2)-.5)*y*(row ? .55 : .95), r=high*(.30+.10*b); const std::size_t from=m.points.size();
        egg(m,{px,py,at.z+r*.86+row*high*.46},{x*(.30+.08*c),y*(.44+.1*a),r},(c<.4 ? h.woven : c<.7 ? h.trim : Colour{.44,.36,.26,.1})*(.75+.4*b),kLoad,14,8,.62,.8); m.uneven(from,.025,.22,seed+unsigned(i)); }
    for (int i:{-1,1}) m.sheet(12,1,[&](double u, double v) { const double a=kPi*u; return V{at.x+i*x*.42+.045*(v-.5),at.y+y*1.03*std::cos(a),at.z+high*1.02*std::sin(a)}; },h.cord,as(kCord));
}

inline Mesh rim(const Hues& h) { Mesh m; m.lit(1,0,.6,.5); ring(m,kRimR-.05,.17,.055,h.shell,kShell,56); for (int s:{-1,1}) ring(m,kRimR-.13,.035,.035,h.trim,kShell,56,s*.13); for (int i=0;i<22;++i) { const double a=2*kPi*i/22; const V d{std::cos(a),0,std::sin(a)}; m.block(d*(kRimR+.005),{.045,.15,.018},h.trim*.7,as(kShell),{-d.z,0,d.x},{0,1,0},.008); } return m; }
/// The load inside the wheel, hung low so that it stays upright: a flat drum on three rollers, bags over both sides, a stalk with a light.
inline Mesh hoop(const Hues& h, bool strong) {
    Mesh m; m.lit(1,0,.4,.4); const double r=.80; m.turned({0,-.40,-.10},{0,1,0},{{0,0},{r*.55,.0},{r*.93,.07},{r,.20},{r,.60},{r*.93,.73},{r*.55,.80},{0,.80}},36,h.shell,as(kShell)); for (int s:{-1,1}) { ring(m,r*.80,.03,.045,h.trim,kShell,36,s*.41); }

    for (int i=0;i<3;++i) { const double a=-kPi/2+(i-1)*.95; const V d{std::cos(a),0,std::sin(a)}; m.pipe(V{0,0,-.10}+d*.78,d*(kRimR-.20),.035,h.trim,as(kShell),7); m.turned(d*(kRimR-.21)+V{0,-.09,0},{0,1,0},{{0,0},{.07,0},{.07,.18},{0,.18}},12,h.shell*.6,as(kShell)); }
    for (int s:{-1,1}) { const std::size_t from=m.points.size(); egg(m,{.02,s*.60,-.26},{.52,.21,.38},h.woven,kLoad,18,10,.6); m.uneven(from,.03,.25,unsigned(9+s)); m.pipe({-.34,s*.44,.40},{-.30,s*.66,.02},.018,h.cord,as(kCord),5); m.pipe({.34,s*.44,.40},{.30,s*.66,.02},.018,h.cord,as(kCord),5); }
    if (strong) { m.lit(1,.9,0,0); for (int s:{-1,1}) m.turned({0,s*.415,-.10},{0,double(s),0},{{.14,0},{.12,.03},{0,.035}},18,h.glow,as(kGlow)); m.lit(1,0,.4,.4); for (int i=0;i<5;++i) { const double x=-.42+.21*i; m.block({x,0,.70-.55*x*x},{.02,.30,.10},h.trim,as(kShell)); } }
    for (int s:{-1,1}) { m.pipe({.62,s*.30,.12},{.92,s*.36,.30},.018,h.trim,as(kShell),6); lamp(m,{.95,s*.37,.31},.055,h); } return m;
}
/// The body of a thing that goes on six legs: a back of overlapping plates, slung low between the hips, loads on it, feelers in front.
inline Mesh body(const Hues& h) {
    Mesh m; m.lit(1,0,.4,.6); for (int i=0;i<6;++i) { const double x=-.95+.38*i, w=.56-.22*std::pow(std::fabs(i-2.3)/3.2,2.), z=.36-.10*std::pow(std::fabs(i-2.5)/2.5,2.); m.sheet(18,5,[&](double u, double v) { const double a=kPi*(1.12*u-.06), q=1+.10*(1-v)-.02*v; return V{x+.46*(v-.35),w*q*std::cos(a),z*q*std::sin(a)*(1-.10*v)}; },i%2 ? h.shell : h.shell*1.25,as(kShell)); }
    egg(m,{0,0,-.05},{1.25,.44,.30},h.shell*.7,kShell,20,12,.7); egg(m,{1.22,0,.02},{.30,.24,.20},h.trim,kShell,16,9,.8); for (int s:{-1,1}) { lamp(m,{1.42,s*.13,.05},.050,h); V p{1.35,s*.10,.14}; for (int i=0;i<4;++i) { const V q=p+V{.17,s*.10,.17-.075*i}; m.pipe(p,q,.016-.003*i,h.trim,as(kCord),5); p=q; } for (int i=0;i<3;++i) { m.lit(1,.6,0,0); egg(m,{-.62+.52*i,s*.485,.12},{.09,.03,.035},h.glow,kGlow,8,5); m.lit(1,0,.4,.6); } } return m;
}
/// A metre of leg along x, thick where it leaves the body.
inline Mesh leg(const Hues& h) { Mesh m; m.lit(1,0,.4,.6); m.turned({0,0,0},{1,0,0},{{0,-.03},{.075,.0},{.098,.10},{.082,.34},{.055,.70},{.048,.94},{.062,1.0},{0,1.05}},9,h.shell,as(kShell)); return m; }
inline Mesh foot(const Hues& h) { Mesh m; m.lit(1,0,.7,.6); m.turned({0,0,0},{0,0,1},{{0,0},{.13,0},{.12,.03},{.05,.08},{0,.12}},10,h.trim*.7,as(kShell)); return m; }
inline Mesh cargo(const Hues& h) { Mesh m; m.lit(1,0,.3,.6); bundle(m,{0,0,0},.72,.40,.42,h,5); return m; }
/// Over the back of a beast whose back is at 0: a mat and two deep baskets.
inline Mesh baskets(const Hues& h) {
    Mesh m; m.lit(1,0,.4,.7); m.sheet(16,4,[&](double u, double v) { const double a=kPi*(1.1*u-.05); return V{.72*(v-.5),.43*std::cos(a),.05+.30*std::sin(a)-.26}; },h.woven,as(kWoven)); for (int s:{-1,1}) { m.turned({0,s*.56,-.62},{0,0,1},{{0,0},{.20,0},{.27,.12},{.31,.40},{.29,.56},{.31,.60},{.27,.60},{.25,.50},{0,.48}},18,h.woven*.75,as(kWoven)); const std::size_t from=m.points.size(); egg(m,{0,s*.56,-.08},{.24,.24,.16},h.trim,kLoad,12,7,.7); m.uneven(from,.03,.2,unsigned(3+s)); m.pipe({-.2,s*.30,.02},{-.2,s*.52,-.04},.018,h.cord,as(kCord),5); m.pipe({.2,s*.30,.02},{.2,s*.52,-.04},.018,h.cord,as(kCord),5); } return m;
}
/// Hangs from a thread at 0: two rollers, a stalk, a drop of woven ribs with an open side.
inline Mesh pod(const Hues& h, bool strong) {
    Mesh m; m.lit(1,0,.3,.5); for (int s:{-1,1}) { m.turned({s*.30,-.05,.075},{0,1,0},{{0,0},{.11,0},{.075,.03},{.075,.07},{.11,.10},{0,.10}},16,h.trim,as(kShell)); m.pipe({s*.30,.07,.075},{s*.06,.07,-.42},.024,h.trim,as(kShell),6); } m.pipe({0,.05,-.38},{0,0,-.78},.034,h.trim,as(kShell),7);
    const double Z=-1.62, H=.90, R=strong ? .74 : .62; const auto skin=[&](double u, double v, double out) { const double a=2*kPi*u, t=kPi*v, w=R*out*std::pow(std::sin(t),.75)*(1-.16*std::cos(t)); return V{w*std::cos(a)*(strong ? 1.45 : 1.15),w*std::sin(a),Z+H*out*std::cos(kPi*(1-v))}; };
    m.sheet(30,14,[&](double u, double v) { return skin(u,v,1); },h.woven,as(kWoven),[](int i, int j) { return j>=6 && j<=10 && ((i>=5 && i<=9) || (i>=20 && i<=24)); }); m.lit(.35,.5,.3,.5); m.sheet(24,10,[&](double u, double v) { return skin(1-u,v,.95); },h.woven*.45,as(kInner),[](int i, int j) { return j>=4 && j<=8 && ((i>=4 && i<=8) || (i>=15 && i<=19)); }); m.lit(1,0,.3,.5);
    for (int i=0;i<8;++i) { V p=skin(i/8.,.02,1.02); for (int k=1;k<=10;++k) { const V q=skin(i/8.,.02+.96*k/10,1.02); m.pipe(p,q,.017,h.cord,as(kCord),5); p=q; } } lamp(m,{0,0,Z-H-.07},.075,h); return m;
}
/// The same as it was found by trying (src/Cabin.h), and nothing on it that was not: skin, ribs, rods with their sheaves, doorways. y across, the thread at 0; floor: it stands, so high over the ground.
inline Mesh pod(const Hues& h, const aiverse::genesis::cart::Cart& c, double floor=0) {
    const auto& f=c.cabin; Mesh m; const double L=f.longM/2, W=f.wideM/2, H=f.highM/2, Z=floor>0 ? floor+H : -.55-H, own=f.nose*L, sheave=std::max(.04,f.ropeM*10); const auto bent=[&](double q) { return std::copysign(std::pow(std::fabs(q),2/f.bend),q); };      // over a sheave smaller than ten of its own a thread breaks its strands
    const auto frame=hueOf(f.frame,h.trim); const auto wide=[&](double x) { const double in=std::fabs(x)-(L-own); return in<=0 || own<=0 ? 1. : std::sqrt(std::max(.0025,1-in*in/(own*own))); };
    const double low=-.92, sill=std::min(H*.92,low*H+std::max(1.05*f.doorM/.36,.4)); const auto gap=[&](V p) { return std::fabs(p.x)<f.doorM/2 && p.z-Z>low*H && p.z-Z<sill && (p.y>0 || f.doors>1); };
    const double far=2*L/f.ribs; const auto rib=[&](int i) { return -L+(i+.5)*far; }; const bool limp=aiverse::genesis::cabin::kWays[std::size_t(f.hull)].limp;
    const auto wall=[&](double x, double a, double out) { double k=wide(x); if (limp) { const double u=std::fmod((x+L)/far+.5,1.); k*=1+.35*far/std::max(W+H,.1)*u*(1-u); } return V{x,W*k*out*bent(std::cos(a)),Z+H*k*out*bent(std::sin(a))}; };      // what only bears a pull bellies out between the ribs
    const auto between=[](const std::vector<double>& v, double at) { const double q=std::clamp(at,0.,double(v.size()-1)); const auto i=std::min(std::size_t(q),v.size()-2); return v[i]+(v[i+1]-v[i])*(q-double(i)); }; std::vector<double> xs; const int cols=std::max(24,f.ribs*8); for (int i=0;i<=cols;++i) { double x=-L+2*L*i/cols; if (own>0 && std::fabs(x)>L-own) x=std::copysign(L-own+own*std::sin(kPi/2*(std::fabs(x)-L+own)/own),x); xs.push_back(x); } for (double x:{-f.doorM/2,f.doorM/2}) { *std::min_element(xs.begin(),xs.end(),[&](double p, double q) { return std::fabs(p-x)<std::fabs(q-x); })=x; }
    constexpr int round=72; std::vector<double> as_; for (int j=0;j<=round;++j) as_.push_back(2*kPi*j/round); for (const double z:{low*H,sill}) { const double q=std::asin(std::copysign(std::pow(std::fabs(z/H),f.bend/2),z)); for (double a:{q<0 ? q+2*kPi : q,kPi-q}) *std::min_element(as_.begin()+1,as_.end()-1,[&](double p, double o) { return std::fabs(p-a)<std::fabs(o-a); })=a; } const auto turn=[&](double v) { return between(as_,v*round); };
    const auto hole=[&](int i, int j) { const auto p=wall((xs[std::size_t(i)]+xs[std::size_t(i)+1])/2,(as_[std::size_t(j)]+as_[std::size_t(j)+1])/2,1); return gap(p) && std::fabs(p.y)>.3*W; };
    m.lit(1,0,.2,.3); m.sheet(cols,round,[&](double u, double v) { return wall(between(xs,u*cols),turn(v),1); },h.shell,as(kShell),hole); m.lit(.35,0,.2,.3); m.sheet(cols,round,[&](double u, double v) { return wall(between(xs,u*cols),turn(1-v),1-std::max(.035,f.skinM/W)); },h.shell*.7,as(kInner),[&](int i, int j) { return hole(i,round-1-j); }); m.lit(1,0,.2,.3);
    for (int s:{-1,1}) { m.sheet(own<=0 ? 6 : 1,round,[&](double u, double v) { auto p=wall(s*L,s*2*kPi*v,std::max(u,1e-3)); p.x=s*L; return p; },h.shell,as(kShell)); }
    const auto ring=[&](double x) { V p=wall(x,0,1); for (int k=1;k<=48;++k) { const double a=2*kPi*k/48; const V n=wall(x,a,1); if (!gap((p+n)*.5)) m.pipe(p,n,f.ribM/2,frame,as(kShell),6); p=n; } }; for (int i=0;i<f.ribs;++i) ring(rib(i));
    for (int s:{-1,1}) if (s>0 || f.doors>1) for (int e:{-1,1}) { V p{}; bool any=false; for (int k=0;k<=12;++k) { const double z=low*H+(sill-low*H)*k/12, a=std::asin(std::copysign(std::pow(std::fabs(z/H),f.bend/2),z)); V n=wall(e*f.doorM/2,a,1); n.y*=s; if (any) m.pipe(p,n,f.ribM/2,frame,as(kShell),5); p=n; any=true; } }
    if (floor<=0) for (int i=0;i<f.hang;++i) { const double x=f.hang==1 ? 0 : f.hang==2 ? (i ? 1 : -1)*.586*L : (i-1)*.71*L, top=wall(x,kPi/2,1).z; m.turned({x,-.05,sheave},{0,1,0},{{0,0},{sheave*1.15,0},{sheave,.03},{sheave,.07},{sheave*1.15,.10},{0,.10}},18,frame,as(kShell)); m.pipe({x,.07,sheave},{x,.07,top-H*.02},std::max(f.barM,.006),frame,as(kShell),6); m.pipe({x,.07,top+f.barM},{x,-.07,top+f.barM},std::max(f.barM*1.3,.008),frame,as(kShell),6); }
    return m;
}
inline Mesh rod(const Hues& h) { Mesh m; m.lit(1,0,.4,.4); m.turned({0,0,0},{1,0,0},{{1,0},{1,1}},7,h.cord,as(kCord)); return m; }      // a metre thick: the drawing gives its width
/// The end of a mast over the road, y to the left of it: a fork that holds both threads .85 to the sides.
inline Mesh arm(const Hues& h) { Mesh m; m.lit(1,0,.4,.5); for (int s:{-1,1}) { V p{0,0,.55}; for (int i=1;i<=5;++i) { const double t=i/5.; const V q{0,s*.85*std::sin(t*kPi/2),.55-.42*t*t}; m.pipe(p,q,.042-.012*t,h.shell,as(kShell),7); p=q; } m.turned({-.09,s*.85,.05},{1,0,0},{{0,0},{.05,.0},{.05,.18},{0,.18}},8,h.trim,as(kShell)); } lamp(m,{0,0,.44},.07,h); return m; }
/// A wing one lies under: broad, bent like a blade of grass in the wind, its ribs drawn out into fingers; the load in a drop below.
inline Mesh glider(const Hues& h, bool strong) {
    Mesh m; m.lit(1,0,.1,.3); const double S=strong ? 4.6 : 4.0; const auto at=[&](double u, double v) { const double y=(u*2-1), a=std::fabs(y), chord=1.75*(1-.72*a*a)+.12, sweep=-.95*a*a, camber=.16*std::sin(kPi*std::clamp(v,0.,1.))*(1-.5*a); return V{sweep+chord*(.42-v),y*S*(1-.03*a),.75+.62*a*(1-.75*a)*1.7+camber}; };
    m.sheet(44,8,at,h.woven,as(kWing)); for (int i=0;i<=10;++i) { const double u=.03+.094*i; V p=at(u,0); for (int k=1;k<=6;++k) { const double v=1.14*k/6; V q=at(u,std::min(v,1.)); if (v>1) q=q+(q-at(u,.9))*((v-1)*8); m.pipe(p+V{0,0,.012},q+V{0,0,.012},.026-.003*k,h.trim,as(kCord),5); p=q; } } { V p=at(0,0); for (int i=1;i<=22;++i) { const V q=at(i/22.,0); m.pipe(p,q,.036,h.shell,as(kShell),6); p=q; } }
    m.sheet(10,5,[&](double u, double v) { const double y=(u*2-1); return V{-2.2-.75*v-.35*y*y,y*(.35+.55*v),.70+.38*std::fabs(y)*v}; },h.trim,as(kWing)); m.pipe({.35,0,.62},{-2.6,0,.70},.045,h.shell,as(kShell),7);
    const std::size_t from=m.points.size(); egg(m,{.05,0,-.02},{.95,.40,.42},h.shell,kShell,22,14,.75); (void)from; for (int s:{-1,1}) for (int i:{-1,1}) m.pipe({i*.45,s*.22,.30},{i*.35-.1,s*.75,.98},.022,h.cord,as(kCord),5); m.lit(1,.6,0,0); egg(m,{.72,0,.10},{.18,.26,.16},h.glow*.8,kGlow,12,7); m.lit(1,0,.2,.3); for (int s:{-1,1}) { lamp(m,at(s>0 ? 1 : 0,.3),.06,h); m.pipe({-.5,s*.28,-.30},{.45,s*.34,-.52},.03,h.trim,as(kShell),6); } return m;
}
/// Comes up out of a burrow nose first.
inline Mesh capsule(const Hues& h) { Mesh m; m.lit(1,0,.5,.5); egg(m,{0,0,.62},{1.35,.62,.62},h.shell,kShell,26,18,.55); for (int i=0;i<5;++i) { const double x=-.95+.45*i, r=.64*std::pow(std::max(0.,1-std::pow(x/1.40,2.)),.30); std::vector<std::array<double,2>> l{{r,-.035},{r+.035,0},{r,.035}}; m.turned({x,0,.62},{1,0,0},l,26,h.trim,as(kShell)); } m.lit(1,.8,0,0); m.turned({1.18,0,.62},{1,0,0},{{.30,-.02},{.22,.10},{0,.16}},18,h.glow,as(kGlow)); return m; }
/// A lip of rock over a shaft that goes down at a slant. Origin where the shaft meets the ground.
inline Mesh mouth(const Hues& h) {
    Mesh m; m.lit(1,0,.6,.9); const double r=.98; const std::size_t from=m.points.size(); m.sheet(28,6,[&](double u, double v) { const double a=kPi*(1.16*u-.08), q=r+1.15*std::pow(v,1.6); return V{-1.9*v*v+.10,q*1.12*std::cos(a),q*std::sin(a)*(1-.62*v*v)-.05}; },h.shell,as(kShell)); m.uneven(from,.07,.6,3); m.sheet(26,2,[&](double u, double v) { const double a=kPi*(1.16*u-.08), q=r+.02-.13*v; return V{.16+.05*std::sin(kPi*v),q*1.10*std::cos(a),q*std::sin(a)-.03}; },h.trim,as(kShell));
    m.lit(.10,.25,.6,.6); m.sheet(22,8,[&](double u, double v) { const double a=2*kPi*u; return V{.2-3.4*v,-.93*std::cos(a)*1.10,.90*std::sin(a)*(1-.1*v)+.05-1.9*v*v}; },h.shell*.5,as(kInner)); m.lit(1,0,.6,.9); m.quad({.10,-1.0,.03},{1.7,-1.2,.02},{1.7,1.2,.02},{.10,1.0,.03},h.shell*.8,as(kShell)); for (int s:{-1,1}) lamp(m,{.24,s*1.18,.62},.075,h); return m;
}
inline Mesh sled(const Hues& h, bool strong) {
    Mesh m; m.lit(1,0,.3,.5); for (int s:{-1,1}) { V p{-1.35,s*.46,.05}; for (int i=1;i<=14;++i) { const double t=i/14., x=-1.35+3.0*t, z=.05+.62*std::pow(std::max(0.,t-.66)/.34,2.2); const V q{x,s*(.46-.16*std::max(0.,t-.7)/.3),z}; m.pipe(p,q,.045,h.shell,as(kShell),7); p=q; } for (int i=0;i<4;++i) { const double x=-1.05+.62*i; m.pipe({x,s*.46,.07},{x+.06,s*.40,.36},.028,h.trim,as(kShell),6); } }
    m.sheet(14,4,[&](double u, double v) { const double x=-1.25+2.35*u; return V{x,(v-.5)*1.02,.36+.10*std::pow(std::fabs(v-.5)*2,2.)}; },h.woven*.8,as(kWoven)); m.pipe({1.62,-.30,.66},{1.62,.30,.66},.034,h.trim,as(kShell),6); if (strong) { egg(m,{-1.35,0,.62},{.42,.36,.34},h.shell,kShell,16,10,.7); m.lit(1,.9,0,0); m.turned({-1.76,0,.62},{-1,0,0},{{.20,0},{.12,.05},{0,.06}},14,h.glow,as(kGlow)); m.lit(1,0,.3,.5); } for (int s:{-1,1}) lamp(m,{1.52,s*.36,.62},.055,h); return m;
}
/// Half a shell on the water, ribbed and nacreous, a keel under it; at 0 the water.
inline Mesh hull(const Hues& h) {
    Mesh m; m.lit(1,0,.3,.5); const double L=3.1, B=1.02; const auto wide=[&](double t) { return B*std::pow(std::max(std::sin(kPi*std::pow(t,.82)),0.),.62); }; const auto skin=[&](double u, double v, double k) { const double t=.015+.97*u, a=kPi*v, w=wide(t)*k, rise=.26+.60*std::pow(std::fabs(t-.42)/.58,2.4), rib=1+.025*std::cos(2*kPi*u*13); return V{-L/2*1.0+L*t,w*std::cos(a)*rib*(k<1 ? 1 : 1),rise-(rise+.34)*std::sin(a)*std::pow(w/B,.35)*(k<1 ? .88 : 1)}; };
    m.sheet(52,14,[&](double u, double v) { return skin(u,1-v,1); },h.shell,as(kShell)); m.lit(.55,0,.4,.5); m.sheet(40,12,[&](double u, double v) { return skin(u,v,.93); },h.woven*.8,as(kInner)); m.lit(1,0,.3,.5); for (int s=0;s<2;++s) { V p=skin(0,s,.97); for (int i=1;i<=26;++i) { const V q=skin(i/26.,s,.97); m.pipe(p,q,.036,h.trim,as(kShell),6); p=q; } } lamp(m,{L/2-.05,0,1.02},.07,h); m.pipe({L/2-.12,0,.72},{L/2-.05,0,.96},.02,h.cord,as(kCord),5); return m;
}
/// A leaf that stands on the hull and catches the wind: along x, its foot at 0.
inline Mesh sail(const Hues& h) { Mesh m; m.lit(1,0,.1,.3); const auto at=[](double u, double v) { const double w=1.15*std::pow(std::sin(kPi*std::clamp(.06+.9*v,0.,1.)),.8); return V{.15-.55*v*v+w*(u-.38),.42*std::sin(kPi*u)*std::sin(kPi*std::min(v*.9+.08,1.)),.35+3.0*v}; }; m.sheet(14,18,at,h.woven,as(kWing)); V p{.12,0,-.05}; for (int i=0;i<=14;++i) { const V q=at(.38,i/14.); m.pipe(p,q,.045-.0022*i,h.trim,as(kShell),7); p=q; } for (int k=1;k<7;++k) { V a=at(0,k/7.); for (int i=1;i<=6;++i) { const V b=at(i/6.,k/7.+.05*std::sin(kPi*i/6)); m.pipe(a,b,.014,h.trim,as(kCord),4); a=b; } } return m; }

/// The numbers of a bed: how high its floor lies, where its axles are, how far aside its wheels.
struct Bed { double floor, axle, side; };
inline Bed bedOf(const aiverse::genesis::cart::Cart& c) {
    const double R=c.wheelM; if (!c.cabin.known) return {c.wheels ? std::max(R*.9,.16)+.05 : .24,c.wheels>2 ? c.longM*.34 : 0,c.wideM/2+.035+.05*R};
    using aiverse::genesis::under::Gear; const auto& u=c.under; if (!u.known) return {.12,0,c.wideM/2}; if (u.gear==Gear::Belt) return {2*u.radiusM+.06,0,c.wideM/2-u.wideM/2}; if (u.gear==Gear::Leg) return {u.longM*.8,0,c.wideM/2}; if (u.gear==Gear::Skin) return {u.thickM*2,0,c.wideM/2};
    return {std::max(R*1.05,.1),c.wheels>2 ? .5*c.longM-std::max(R,.12*c.longM) : 0,c.wideM/2+u.wideM/2+.03};
}
/// What bears the load between the wheels, in the metres the model gives it: a floor on two beams, sides that lean out, ribs over them, and before it a shaft for whoever pulls, or a round brow with lights where a force of its own does.
/// The body that was found, on what was found for it to stand on: axles, belts round their ends, legs, a skin that creeps; the rounds that hold it in the air. Wheels turn, so Bustle.h puts them there.
inline Mesh stood(const Hues& h, const aiverse::genesis::cart::Cart& c) {
    using aiverse::genesis::under::Gear; const auto b=bedOf(c); const auto& u=c.under; const auto& f=c.cabin; Mesh m=pod(h,c,b.floor); const double L=c.longM/2; const auto frame=hueOf(f.frame,h.trim), own=hueOf(u.make,h.trim); m.lit(1,0,.4,.4);
    if (u.known && (u.gear==Gear::Wheel || u.gear==Gear::Log)) for (int k=0;k<std::max(1,c.wheels/2);++k) { const double at=c.wheels>2 ? b.axle*(1-2.*k/(c.wheels/2-1)) : 0; m.pipe({at,-b.side,c.wheelM},{at,b.side,c.wheelM},std::max(u.axleM,.008),frame,as(kShell),8); for (int s:{-1,1}) m.pipe({at,s*c.wideM*.36,c.wheelM},{at,s*c.wideM*.36,b.floor+.06},std::max(u.axleM,.008),frame,as(kShell),6); }
    if (u.known && u.gear==Gear::Belt) for (int s:{-1,1}) { const double half=u.longM/2, r=u.radiusM; std::vector<V> way; const int n=10; for (int i=0;i<=n;++i) { const double a=-kPi/2+kPi*i/n; way.push_back({half-r+r*std::cos(a),0,r+r*std::sin(a)}); } for (int i=0;i<=n;++i) { const double a=kPi/2+kPi*i/n; way.push_back({-half+r+r*std::cos(a),0,r+r*std::sin(a)}); } way.push_back(way.front());
        const auto at=[&](double q) { const auto i=std::min(std::size_t(q*double(way.size()-1)),way.size()-2); return way[i]+(way[i+1]-way[i])*(q*double(way.size()-1)-double(i)); }; m.sheet(int(way.size())-1,1,[&](double p, double v) { auto q=at(p); q.y=s*b.side+(v-.5)*u.wideM; return q; },own,as(kShell)); m.sheet(int(way.size())-1,1,[&](double p, double v) { auto q=at(1-p); q.y=s*b.side+(v-.5)*u.wideM; q.z=r+(q.z-r)*(1-u.thickM/r); return q; },own*.8,as(kInner));
        const int wheels=std::max(2,int(u.longM/(2.4*r))); for (int i=0;i<wheels;++i) { const double x=-half+r+(2*half-2*r)*i/(wheels-1); m.turned({x,s*b.side-u.wideM*.42,r},{0,1,0},{{0,0},{r*.93,0},{r*.93,u.wideM*.84},{0,u.wideM*.84}},18,frame,as(kShell)); } }
    if (u.known && u.gear==Gear::Leg) { const int pairs=u.count/2; for (int k=0;k<pairs;++k) for (int s:{-1,1}) { const double x=L*(.8-1.6*k/std::max(pairs-1,1)), fore=((k+(s>0))%2 ? 1 : -1)*.22*u.longM; const V hip{x,s*c.wideM*.45,b.floor+.08}, knee{x+fore*.3,s*(c.wideM*.5+.28*u.longM),b.floor*.95}, foot{x+fore,s*(c.wideM*.5+.2*u.longM),.03}; m.pipe(hip,knee,u.wideM/2,own,as(kShell),9); m.pipe(knee,foot,u.wideM*.4,own,as(kShell),9); m.turned({foot.x,foot.y,0},{0,0,1},{{0,0},{u.radiusM,0},{u.radiusM,.03},{0,.05}},16,own,as(kShell)); } }
    if (u.known && u.gear==Gear::Skin) m.sheet(40,6,[&](double p, double v) { return V{-u.longM/2+u.longM*p,(v-.5)*u.wideM,u.thickM*(1.2+std::sin(2*kPi*p*4))}; },own,as(kShell));
    if (c.blades>0) { const double high=b.floor+f.highM+.18, R=c.bladeM; for (int i=0;i<c.blades;++i) { const double a=kPi/4+2*kPi*i/c.blades, far=R*1.04*std::sqrt(2.); const V hub{far*std::cos(a),far*std::sin(a),high}; m.pipe({std::cos(a)*L*.6,std::sin(a)*c.wideM*.35,b.floor+f.highM*.96},hub,.02+.01*R,frame,as(kShell),8); for (int k=0;k<2;++k) { const double t=.7*i+kPi*k; const V d{std::cos(t),std::sin(t),0}, w{-d.y,d.x,0}; m.sheet(8,1,[&](double p, double v) { return hub+d*(R*p)+w*((v-.5)*.13*R*(1-.45*p))+V{0,0,.03+(v-.5)*.05*R*(1-p)}; },own,as(kShell)); m.sheet(8,1,[&](double p, double v) { return hub+d*(R*p)+w*((.5-v)*.13*R*(1-.45*p))+V{0,0,.025+(.5-v)*.05*R*(1-p)}; },own,as(kShell)); } } }
    if (!c.driven) { const double far=c.beasts ? 1.7 : .95, z=b.floor+.1; for (int s:{-1,1}) m.pipe({L*.95,s*c.wideM*.36,z},{L+far,s*.34,.86},std::max(u.axleM,.015),frame,as(kShell),6); m.pipe({L+far-.12,-.42,.86},{L+far-.12,.42,.86},std::max(u.axleM,.015),frame,as(kShell),6); }
    return m;
}
inline Mesh bed(const Hues& h, const aiverse::genesis::cart::Cart& c) {
    if (c.cabin.known) return stood(h,c);
    Mesh m; m.lit(1,0,.45,.55); const double L=c.longM/2, W=c.wideM/2, t=std::max(.018,.02*c.wideM+.01), up=.42*c.highM; const auto b=bedOf(c); const double z=b.floor;
    const auto side=[&](double u, double v, double out) { const double x=(2*u-1)*L, a=2*v-1, lean=1+.10*std::pow(std::fabs(a),3.), wall=2.2+7*c.flat, end=1-.16*std::pow(std::fabs(2*u-1),6.); return V{x*(1+.04*std::fabs(a)),a*W*lean*end*out,z+up*std::pow(std::fabs(a),wall)*(1+.22*std::pow(std::fabs(2*u-1),4.))+(out<1 ? t : 0)}; };
    m.sheet(18,16,[&](double u, double v) { return side(u,v,1); },h.shell,as(kShell)); m.lit(.7,0,.5,.6); m.sheet(18,16,[&](double u, double v) { return side(u,1-v,.965); },h.woven*.8,as(kWoven)); m.lit(1,0,.45,.55);
    for (int s:{-1,1}) { V p=side(0,s>0,1); for (int i=1;i<=12;++i) { const V q=side(i/12.,s>0,1); m.pipe(p,q,t*1.5,h.trim,as(kShell),6); p=q; } m.pipe({-L*.96,s*W*.55,z-t*1.6},{L*.98,s*W*.55,z-t*1.6},t*1.7,h.trim,as(kShell),6); }
    const int ribs=std::clamp(int(std::lround(c.longM/c.span)),2,12); for (int i=0;i<ribs;++i) { const double u=(i+.5)/ribs; V p=side(u,0,1.01); for (int k=1;k<=14;++k) { const V q=side(u,k/14.,1.01); m.pipe(p-V{0,0,t*.4},q-V{0,0,t*.4},t*.8,h.trim*.85,as(kShell),5); p=q; } }
    for (int e:{-1,1}) { const std::size_t n=9; for (std::size_t i=0;i+1<n;++i) { const double v0=double(i)/(n-1), v1=double(i+1)/(n-1); const V a=side(e>0,v0,1), d=side(e>0,v1,1), top{0,0,up*.62}; m.quad(a,d,V{d.x,d.y,std::max(d.z,z+top.z)},V{a.x,a.y,std::max(a.z,z+top.z)},h.shell*.9,as(kShell)); } }
    if (c.wheels) for (int k=0;k<(c.wheels>2 ? 2 : 1);++k) { const double x=c.wheels>2 ? (k ? 1 : -1)*b.axle : 0; m.pipe({x,-b.side,c.wheelM},{x,b.side,c.wheelM},std::max(.02,.045*c.wheelM+.01),h.trim*.8,as(kShell),8); for (int s:{-1,1}) m.pipe({x,s*W*.55,c.wheelM},{x,s*W*.55,z},t*1.3,h.trim*.8,as(kShell),6); }
    else for (int s:{-1,1}) for (int e:{-1,1}) m.block({e*L*.6,s*W*.62,z-.09},{L*.24,W*.16,.055},h.trim*.7,as(kShell),{1,0,0},{0,1,0},.02);      // what the field holds
    if (c.driven) { egg(m,{L*1.0,0,z+up*.5},{.20*c.wideM+.05,W*.86,up*.62},h.shell,kShell,18,10,.6); for (int s:{-1,1}) lamp(m,{L+.18*c.wideM,s*W*.5,z+up*.55},.04+.02*c.wideM,h); m.lit(1,.8,0,0); m.block({-L*1.005,0,z+up*.45},{.02,W*.5,.03},h.glow,as(kGlow)); }
    else { const double far=c.beasts ? 1.7 : c.crew>2 ? 1.75 : .95; if (c.beasts==1 || c.crew==1) for (int s:{-1,1}) m.pipe({L*.9,s*W*.55,z-t},{L+far,s*.34,.86},t*1.25,h.trim,as(kShell),6); else m.pipe({L*.9,0,z-t},{L+far,0,.86},t*1.5,h.trim,as(kShell),6); m.pipe({L+far-.12,-.42,.86},{L+far-.12,.42,.86},t*1.2,h.trim,as(kShell),6); lamp(m,{L*.98,W*.8,z+up*1.25},.05,h); } return m;
}
/// Round y, a metre of radius: a tyre, a felly, bent spokes and a hub. The drawing gives its size.
inline Mesh wheel(const Hues& h, const aiverse::genesis::cart::Cart& c) {      // as Under.h found it: a rim and a web, a metre of radius
    const auto& u=c.under; Mesh m; m.lit(1,0,.6,.5); const auto own=hueOf(u.make,h.trim); const double b=u.wideM/u.radiusM/2, t=std::min(u.thickM/u.radiusM,.6), web=std::max(1/60.,.012), hub=std::min(.3,std::max(.08,1.8*u.axleM/u.radiusM)); m.turned({0,0,0},{0,1,0},{{1-t,-b},{1,-b},{1,b},{1-t,b},{1-t,web},{hub,web*1.5},{hub,b*.9},{0,b*.9}},40,own,as(kShell)); m.turned({0,0,0},{0,1,0},{{0,-b*.9},{hub,-b*.9},{hub,-web*1.5},{1-t,-web},{1-t,-b}},40,own,as(kShell)); return m;
}
inline Mesh wheel(const Hues& h) {
    Mesh m; m.lit(1,0,.7,.55); ring(m,.955,.075,.045,h.trim*.6,kShell,36); ring(m,.88,.05,.04,h.shell,kShell,36); m.turned({0,-.13,0},{0,1,0},{{0,0},{.10,.0},{.17,.05},{.17,.21},{.10,.26},{0,.26}},14,h.shell,as(kShell));
    for (int i=0;i<9;++i) { const double a=2*kPi*i/9; V p{.15*std::cos(a),0,.15*std::sin(a)}; for (int k=1;k<=3;++k) { const double r=.15+.72*k/3, b=a+.28*std::sin(kPi*k/3.); const V q{r*std::cos(b),0,r*std::sin(b)}; m.pipe(p,q,.034-.004*k,h.trim,as(kShell),5); p=q; } } return m;
}

/// A jar with a neck and two ears, in the hands: the middle of it at 0.
inline Mesh jar(const Hues& h) { Mesh m; m.lit(1,0,.35,.5); const std::size_t from=m.points.size(); m.turned({0,0,-.17},{0,0,1},{{0,0},{.075,.0},{.135,.07},{.16,.15},{.145,.23},{.085,.29},{.062,.33},{.085,.365},{.07,.365},{.05,.33},{0,.30}},18,h.shell*1.3,as(kShell)); m.uneven(from,.006,.09,3); for (int s:{-1,1}) { V p{0,s*.12,.09}; for (int i=1;i<=6;++i) { const double a=kPi*i/6.; const V q{0,s*(.12+.075*std::sin(a)-.045*i/6.),.09+.07*i/6.}; m.pipe(p,q,.013,h.trim,as(kShell),6); p=q; } } ring(m,.15,.012,.008,h.trim,kShell,24); return m; }
/// A tall basket on the back, its straps before: x forward, the wall that lies on the back at 0.
inline Mesh pack(const Hues& h) {
    Mesh m; m.lit(1,0,.3,.6); const std::size_t from=m.points.size(); m.turned({-.17,0,-.26},{0,0,1},{{0,0},{.10,.0},{.125,.10},{.15,.30},{.165,.46},{.15,.46},{.13,.40},{0,.38}},14,h.woven,as(kWoven)); m.uneven(from,.008,.07,9);
    for (int i=0;i<6;++i) { const double a=2.4*i, r=.075*std::sqrt(i/6.+.1); egg(m,{-.17+r*std::cos(a),r*std::sin(a),.17+.02*(i%3)},{.07,.055,.05},(i%2 ? h.trim : Colour{.40,.30,.16,.1})*(.7+.08*i),kLoad,9,6,.7); } for (int s:{-1,1}) { V p{-.03,s*.10,.18}; for (const V q:{V{.06,s*.098,.205},V{.15,s*.092,.15},V{.185,s*.095,.04},V{.14,s*.13,-.06},V{.0,s*.13,-.12}}) { m.pipe(p,q,.011,Colour{.15,.085,.04,.2},as(kCord),5); p=q; } } return m;
}
/// Poles and long stems over the shoulder, bound twice: along x.
inline Mesh sheaf(const Hues& h) { Mesh m; m.lit(1,0,.3,.5); for (int i=0;i<9;++i) { const double a=2.4*i, r=.018*std::sqrt(double(i)), o=.22*(hamlet::dice(5,unsigned(i))-.5), y=r*std::cos(a), z=r*std::sin(a); m.pipe({-.95+o,y*1.5,z*1.5-.03},{.75+o,y,z},.015+.007*hamlet::dice(6,unsigned(i)),Colour{.26,.17,.09,.1}*(.7+.7*hamlet::dice(7,unsigned(i))),as(kCord),6); } for (double x:{-.45,.35}) { m.turned({x,0,0},{1,0,0},{{.055,-.02},{.068,-.01},{.068,.01},{.055,.02}},10,h.cord,as(kCord)); } return m; }

inline Mesh make(Part p, nation::Craft craft, bool strong, const aiverse::genesis::cart::Cart& cart={}) {
    const auto h=hues(craft,cart); switch (p) { case kRim: return rim(h); case kHoop: return hoop(h,strong); case kBody: return body(h); case kLeg: return leg(h); case kFoot: return foot(h); case kBaskets: return baskets(h); case kPod: return cart.cabin.known && cart.on==aiverse::genesis::cart::On::Thread ? pod(h,cart) : pod(h,strong); case kRod: return rod(h); case kPole: { Mesh m; m.lit(1,0,.4,.4); m.turned({0,0,0},{1,0,0},{{0,0},{1,0},{1,1},{0,1}},12,hueOf(cart.cabin.frame,h.trim),as(kShell)); return m; } case kArm: return arm(h); case kGlider: return glider(h,strong); case kCapsule: return capsule(h); case kMouth: return mouth(h); case kSled: return sled(h,strong); case kHull: return hull(h); case kSail: return sail(h); case kBed: { auto c=cart; if (!c.known) { c.longM=2.2; c.wideM=1; c.highM=.9; c.wheelM=.45; c.wheels=4; c.driven=strong; c.beasts=1; } return bed(h,c); } case kWheel: return cart.under.known ? wheel(h,cart) : wheel(h); case kJar: return jar(h); case kPack: return pack(h); case kSheaf: return sheaf(h); default: return cargo(h); }
}

/// The triangles of a thing seen from afar, by the points it has: of all in one cell of a grid of `cell` metres only the first is left, and what falls together goes.
inline std::vector<std::uint32_t> coarse(const Mesh& m, double cell) {
    std::map<std::array<int,3>,std::uint32_t> first; std::vector<std::uint32_t> to, out; const auto in=[&](double q) { return int(std::floor(q/cell)); };
    for (const auto& p:m.points) to.push_back(first.emplace(std::array<int,3>{in(p.x),in(p.y),in(p.z)},std::uint32_t(to.size())).first->second);
    for (std::size_t i=0;i+2<m.index.size();i+=3) { const auto a=to[m.index[i]], b=to[m.index[i+1]], c=to[m.index[i+2]]; if (a!=b && b!=c && c!=a) out.insert(out.end(),{a,b,c}); }
    return out;
}

} // namespace genesis::world::wain
