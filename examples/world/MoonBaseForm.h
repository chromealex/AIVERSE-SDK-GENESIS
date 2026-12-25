#pragma once
// What an invented people builds on the moon of its planet, counted from numbers (src/Lunar.h says what and when, MoonBase.h draws it). Nothing of ours is among it: no
// barrels in rows, no tables of cells, no carts. A people does on the moon what it does well at home (`Manner`), and the moon bends it: where little weight holds, walls
// grow tall and thin; where there is no air, windows are small and round, and whatever caught the wind at home catches light. Metres, x to the right, y forward, z up.
#include "../../src/Lunar.h"
#include "Footing.h"
#include "RocketForm.h"

namespace genesis::world::lunar {

namespace ln=aiverse::genesis::lunar; using ln::Manner; using Kind=aiverse::genesis::nation::Kind;
using hamlet::Mesh; using hamlet::V; using hamlet::Colour; using hamlet::dice; using hamlet::noise; using hamlet::operator*; using camp::operator+; using camp::operator-; using camp::operator*; using camp::cross; using camp::dot; using camp::unit;
inline constexpr double kPi=planet::kPi;
/// The shader of MoonBase.h draws the grain of each. Baked: uv is (metres round, metres up). Skin: lit from within, uv along its veins. Petal: drinks light. Hot: glows by itself.
enum Stuff : std::uint8_t { kBaked, kGlaze, kSkin, kIce, kPetal, kMirror, kMetal, kThread, kLamp, kSuit, kPane, kHot, kWoven, kEarth, kStone, kVisor, kPlate, kCord, kCrust, kStuffs };      // the last four: of suits (Suit.h)
constexpr hamlet::Stuff as(Stuff s) { return hamlet::Stuff(std::uint8_t(s)); }

/// Colours of a base: walls out of its own ground, the rest as the people paints its rockets.
struct Hue { Colour wall, second, accent, light, vein; };
inline Hue hue(Manner m, const rocket::Taste& t, const float soil[3]) {
    const Colour s{soil[0],soil[1],soil[2],.2}; const auto mix=[](Colour a, Colour b, double k, double gloss) { return Colour{a.r+(b.r-a.r)*k,a.g+(b.g-a.g)*k,a.b+(b.b-a.b)*k,gloss}; }; Hue h; h.second=t.second; h.accent=t.accent;
    switch (m) {
        case Manner::Cast: h.wall=mix(s,{.34,.15,.075},.55,.25); h.second=mix(s,{.055,.035,.03},.8,.75); h.light={1,.55,.16,1}; h.vein={.55,.22,.08,.8}; break;
        case Manner::Grown: h.wall=mix(s,{.055,.115,.085},.8,.5); h.second={.125,.040,.075,.55}; h.light={.16,.95,.80,1}; h.vein={.05,.10,.09,.6}; break;
        case Manner::Spun: h.wall=mix(s,{.40,.36,.37},.85,.65); h.second={.13,.075,.19,.5}; h.light={.66,.70,1,1}; h.vein={.75,.72,.78,.7}; break;
        case Manner::Blown: h.wall={.55,.68,.78,.95}; h.light={1,.72,.42,1}; h.vein={.75,.85,.92,.9}; break; }
    return h;
}

/// A skin over (u, v) in 0..1 whose colour, stuff and place in its grain change from point to point.
struct Dab { Colour c; Stuff s=kBaked; double u=0, v=0, sky=1, lamp=0; };
inline void coat(Mesh& m, int nu, int nv, const std::function<V(double,double)>& at, const std::function<Dab(double,double,V)>& paint) {
    m.settle(); const auto base=std::uint32_t(m.points.size()); const double e=2e-3; for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) { const double u=double(i)/nu, v=double(j)/nv; const V p=at(u,v); V n=cross(at(u+e,v)-at(u-e,v),at(u,std::min(v+e,1.))-at(u,std::max(v-e,0.))); if (dot(n,n)<1e-18) n=cross(at(u+.02,std::clamp(v,.03,.97))-at(u-.02,std::clamp(v,.03,.97)),at(u,std::min(v+.03,1.))-at(u,std::max(v-.03,0.))); if (dot(n,n)<1e-18) n={0,0,1};
        const Dab d=paint(u,v,p); m.lit(d.sky,d.lamp,.3,.3); m.point(p,unit(n),d.c,camp::Stuff(d.s),d.u,d.v); m.settle(); } m.lit(1,0,.3,.3);
    for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) { const auto a=base+std::uint32_t(j*(nu+1)+i); m.face(a,a+1,a+std::uint32_t(nu)+2,a+std::uint32_t(nu)+1); }
}
/// A tube along a bent line, `r(t)` thick; closed at its ends when r is 0 there.
inline void tube(Mesh& m, const std::function<V(double)>& line, const std::function<double(double)>& r, int sides, int rows, Colour c, Stuff s, double ribs=0, double rib=0) {
    const auto at=[&](double u, double t) { const V p=line(t), d=unit(line(std::min(t+.01,1.))-line(std::max(t-.01,0.))), x=unit(cross(std::fabs(d.z)>.93 ? V{0,1,0} : V{0,0,1},d)), y=cross(d,x); const double q=r(t)*(1+(ribs>0 ? rib*std::pow(std::fabs(std::sin(kPi*ribs*t)),.6)-rib : 0)); return p+x*(q*std::cos(2*kPi*u))+y*(q*std::sin(2*kPi*u)); };
    double length=0; for (int i=0;i<8;++i) { const V d=line((i+1)/8.)-line(i/8.); length+=std::sqrt(dot(d,d)); } const double round=2*kPi*r(.5); coat(m,sides,rows,at,[&](double u, double v, V) { return Dab{c,s,u*round,v*length}; });
}
inline void ball(Mesh& m, V o, V half, int n, Colour c, Stuff s, double lamp=0) { coat(m,n,n*5/8,[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5); return o+V{half.x*std::cos(b)*std::cos(a),half.y*std::cos(b)*std::sin(a),half.z*std::sin(b)}; },[&](double u, double v, V) { return Dab{c,s,u*2*kPi*half.x,v*kPi*half.z,1,lamp}; }); }
/// A round window in a wall: a glazed rim and the light behind it.
inline void pore(Mesh& m, V p, V n, double r, const Hue& h, int sides, double lamp=1) {
    n=unit(n); if (sides>7) m.turned(p-n*(r*.35),n,{{r*1.55,0},{r*1.42,r*.45},{r*1.16,r*.62},{r*.96,r*.45},{r*.90,r*.05}},sides,h.second,as(kGlaze)); m.lit(1,lamp,.2,.2); m.turned(p-n*(r*.02),n,{{r*.98,0},{r*.55,r*.10},{0,r*.13}},sides,h.light,as(kLamp)); m.lit(1,0,.3,.3);
}
struct Fine { int d=1; int operator()(int near, int least=5) const { return std::max(least,d ? near : near/3); } };       // d 1: near, 0: far

// ----- Cast: mounds of baked ground, hollow inside, a path coiled round them, ears on the top that gather light -----------------------------------------------------------
struct Mound { double r=5.5, high=8, turns=1.5, lean=.4, phase=0; unsigned seed=1; V at{};
    V skin(double u, double v) const { const double a=2*kPi*u, t=v, foot=.16*std::exp(-t*14), bell=std::pow(std::max(1-std::pow(t,2.4),0.),.62)*(.92-.22*t)+foot; const double q=(u+t*turns+phase), f=q-std::floor(q), ledge=(.115*hamlet::ease(.0,.10,f)*(1-hamlet::ease(.10,.62,f)))*std::sin(kPi*std::min(t*1.25,1.))*(1-hamlet::ease(.80,.93,t));
        const V n{2.1*std::cos(a),2.1*std::sin(a),t*high/r*2.2}; const double lump=1+.055*noise(n,seed)+.022*noise(n*2.7,seed+3); const double w=r*(bell+ledge)*lump; return at+V{w*std::cos(a)+lean*r*t*t*std::cos(phase*6),w*std::sin(a)+lean*r*t*t*std::sin(phase*6),high*t-.5*(t<=0)}; }
    V out(double u, double v) const { return unit(cross(skin(u+.01,v)-skin(u-.01,v),skin(u,v+.01)-skin(u,v-.01))); } };
inline void mound(Mesh& m, const Mound& o, const Hue& h, Fine f, int pores, double pore_) {
    coat(m,f(72,18),f(40,9),[&](double u, double v) { return o.skin(u,v); },[&](double u, double v, V) { return Dab{h.wall*(1.06-.22*std::exp(-v*9)),kBaked,u*2*kPi*o.r,v*o.high,.45+.55*hamlet::ease(0,.12,v)}; });
    for (int i=0;i<pores;++i) { const double v=.14+.66*(i+.5)/pores, u=o.phase*-1-v*o.turns+.30+.62*std::fmod(i*.618+dice(o.seed,40)*.3,1.)*.9; m.settle(); pore(m,o.skin(u,v),o.out(u,v)+V{0,0,.05},pore_*(.72+.7*dice(o.seed,unsigned(50+i))),h,f(14),.55+.45*dice(o.seed,unsigned(90+i))); }
}
/// An ear: a scoop open to one side, dark and glazed without, a mirror within.
inline void ear(Mesh& m, V foot, double turn, double tall, double wide, const Hue& h, Fine f) {
    const V X{std::cos(turn),std::sin(turn),0}, Y{-X.y,X.x,0}; const double rim=std::min(.13,wide*.09); const auto at=[&](double u, double v, double in) { const double t=v, a=(u-.5)*2.5, w=wide*(.34+.95*std::sin(kPi*std::pow(t,.8)*.86))*(1-.55*std::pow(t,5)), back=tall*(.10+.42*t*t); return foot+X*(-std::cos(a)*w*.72-back*.35+w*.5+in*std::cos(a)*rim)+Y*(std::sin(a)*w-in*std::sin(a)*rim*.75)+V{0,0,tall*t}; };
    coat(m,f(16,6),f(18,6),[&](double u, double v) { return at(u,v,0); },[&](double u, double v, V) { return Dab{h.second,kGlaze,u*wide*3,v*tall}; }); coat(m,f(16,6),f(18,6),[&](double u, double v) { return at(1-u,v,1); },[&](double u, double v, V) { return Dab{{.86,.80,.66,.95},kMirror,u*wide*3,v*tall}; });
    for (int g:{0,1}) coat(m,2,f(18,6),[&](double u, double v) { return at(g ? 1 : 0,v,g ? u : 1-u); },[&](double, double v, V) { return Dab{h.vein,kGlaze,0,v*tall}; }); coat(m,f(16,6),2,[&](double u, double v) { return at(u,1,v); },[&](double, double, V) { return Dab{h.vein,kGlaze}; });
}
inline double slim(double g) { return std::clamp(1.05*std::pow(9.8/std::max(g,.05),.22),1.,2.6); }      // how much taller than wide a wall may be raised where things weigh less
inline Mesh castPod(const Hue& h, double g, unsigned seed, Fine f, bool garden) {
    Mesh m; m.lit(1,0,.3,.3); const double k=slim(g); Mound o; o.seed=seed; o.phase=dice(seed,1); o.r=4.7+.7*dice(seed,2); o.high=o.r*k*(garden ? .72 : .92+.25*dice(seed,3)); o.turns=1.1+.9*dice(seed,4); o.lean=.10+.2*dice(seed,5);
    Hue q=h; if (garden) q.light={.72,.30,1,1}; mound(m,o,q,f,garden ? 22 : 11+int(6*dice(seed,6)),garden ? .52 : .34);
    { Mound b=o; b.seed=seed+7; b.r=o.r*.52; b.high=o.high*(.42+.2*dice(seed,7)); b.phase=dice(seed,8); const double a=1.9+2.4*dice(seed,9); b.at={std::cos(a)*o.r*.84,std::sin(a)*o.r*.84,0}; mound(m,b,q,f,5,.27); }
    if (!garden) { const V top=o.skin(0,.93); const double t=6.28*dice(seed,10); for (int i=0;i<2;++i) ear(m,top+V{std::cos(t+kPi/2+i*kPi)*o.r*.20,std::sin(t+kPi/2+i*kPi)*o.r*.20,-.05*o.high},t+(i ? .30 : -.30),o.r*(.52+.1*i)*std::sqrt(k),o.r*.20,h,f); }
    // The way in: a glazed mouth, a lid of metal in it, a lamp over it.
    { const V p{0,o.r*1.02,0}; tube(m,[&](double t) { return V{0,o.r*(.70+.52*t),1.18}; },[&](double) { return 1.42; },f(20,8),f(6,2),h.wall,kBaked,3,.05); m.turned(p+V{0,.80,1.18},{0,1,0},{{1.62,-.2},{1.66,.1},{1.5,.25},{1.18,.22},{1.12,0}},f(24,8),h.second,as(kGlaze)); m.turned(p+V{0,.80,1.18},{0,1,0},{{1.12,.02},{.34,.10}},f(20,8),h.vein*.45,as(kMetal)); for (int i=0;i<(f.d ? 7 : 0);++i) { const double a=i*.8976; const V n{std::cos(a),0,std::sin(a)}, y{-n.z,0,n.x}; m.pipe(p+V{0,.93,1.18}+n*1.1,p+V{0,.95,1.18}+n*.30+y*.28,.05,h.second,as(kGlaze),5); } m.lit(1,.8,.2,.2); m.turned(p+V{0,.90,1.18},{0,1,0},{{.34,0},{0,.05}},f(14,6),h.light,as(kLamp)); m.lit(1,0,.3,.3); m.lit(1,1,.2,.2); ball(m,p+V{0,1.0,2.95},{.17,.17,.17},f(8),h.light,kLamp,1); m.lit(1,0,.3,.3); }
    return m;
}
inline Mesh castHeart(const Hue& h, double g, unsigned seed, Fine f) {
    Mesh m; const double k=slim(g); Mound o; o.seed=seed; o.phase=dice(seed,1); o.r=11.5; o.high=o.r*k*1.55; o.turns=2.6; o.lean=.12; mound(m,o,h,{f.d},46,.50);
    for (int i=0;i<4;++i) { Mound b; b.seed=seed+unsigned(11*i+5); b.phase=dice(b.seed,2); b.r=5.6-.5*i; b.high=b.r*k*(1.75-.22*i); b.turns=1.7; b.lean=.15; const double a=1.25+i*1.42; b.at={std::cos(a)*11.6,std::sin(a)*11.6,0}; mound(m,b,h,f,12,.38); const V top=b.skin(0,.94); ear(m,top-V{0,0,.6},a,3.4,1.3,h,f); }
    const V top=o.skin(0,.93); for (int i=0;i<2;++i) ear(m,top+V{0,i ? 2.6 : -2.6,-2.},i ? .35 : -.35,9.5+i,3.1,h,f); return m;
}

// ----- Grown: stalks with swollen chambers, ribbed caps over them, cocoons under the caps ----------------------------------------------------------------------------------------
inline void cap(Mesh& m, V o, double r, double high, int ribs, const Hue& h, Fine f, double droop=.35) {
    coat(m,f(ribs*6,14),f(14,5),[&](double u, double v) { const double a=2*kPi*u, q=1-v, rib=1+.035*std::cos(ribs*a)*q; return o+V{std::cos(a)*r*q*rib,std::sin(a)*r*q*rib,high*(1-q*q)-droop*high*q*q*q*q*(1+.25*std::cos(ribs*a))}; },[&](double u, double v, V) { return Dab{h.second,kSkin,u*ribs,(1-v)*r,1,.10}; });
    coat(m,f(ribs*6,14),f(10,4),[&](double u, double v) { const double a=-2*kPi*u, q=1-v, rib=1+.035*std::cos(ribs*a)*q; return o+V{std::cos(a)*r*q*rib*.995,std::sin(a)*r*q*rib*.995,high*(1-q*q)*.72-droop*high*q*q*q*q*(1+.25*std::cos(ribs*a))-.05}; },[&](double u, double v, V) { return Dab{h.wall,kSkin,u*ribs*2,(1-v)*r,.5,.35}; });
}
inline void chamber(Mesh& m, V o, V half, const Hue& h, Fine f, double lamp, unsigned seed) { coat(m,f(44,12),f(28,8),[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5), c=std::cos(b), w=1+.05*std::cos(9*a+3*std::sin(b)+seed)*c; return o+V{half.x*c*w*std::cos(a),half.y*c*w*std::sin(a),half.z*std::sin(b)*(1-.12*std::sin(b))}; },[&](double u, double v, V) { return Dab{h.wall,kSkin,u*9+.33*std::sin(kPi*(v-.5)),v*kPi*half.z,.4+.6*v,lamp}; }); }
inline Mesh grownPod(const Hue& h, double g, unsigned seed, Fine f, bool garden) {
    Mesh m; m.lit(1,0,.3,.3); const double k=slim(g), R=3.6+.7*dice(seed,2); Hue q=h; if (garden) q.light={.65,.30,1,1}; const V o{0,0,R*.86}; chamber(m,o,{R,R,R*.98},q,f,.9,seed); const double a0=6.28*dice(seed,3), tall=R*(1.5+1.2*k*.6);
    for (int i=0;i<3;++i) { const double t=.34+.26*i, a=a0+i*2.4, s=R*(.42-.07*i); chamber(m,V{std::cos(a)*s*.8,std::sin(a)*s*.8,R*1.2+tall*t},{s,s,s*1.2},q,f,.75,seed+unsigned(i)); }
    tube(m,[&](double t) { return V{std::sin(t*2.2+a0)*R*.18,std::cos(t*1.7+a0)*R*.18,R*1.4+tall*t}; },[&](double t) { return R*(.26-.11*t); },f(16,6),f(16,5),h.wall,kSkin,9,.12); const V top{std::sin(2.2+a0)*R*.18,std::cos(1.7+a0)*R*.18,R*1.4+tall}; cap(m,top,R*(garden ? 1.75 : 1.35),R*.5,11+int(4*dice(seed,4)),q,f);
    for (int i=0;i<5;++i) { const double a=a0+i*1.257, r=R*.92; const V p=top+V{std::cos(a)*r,std::sin(a)*r,-R*.02}; const double drop=R*(.45+.5*dice(seed,unsigned(20+i))); m.pipe(p,p-V{0,0,drop},.035,h.vein,as(kThread),5); chamber(m,p-V{0,0,drop+R*.24},{R*.15,R*.15,R*.27},q,f,1,seed+unsigned(i)); }
    for (int i=0;i<9;++i) { const double a=a0+i*.698+.2*dice(seed,unsigned(30+i)), l=R*(1.35+.7*dice(seed,unsigned(40+i))); tube(m,[&](double t) { return V{std::cos(a+.35*t*t)*(R*.7+(l-R*.3)*t),std::sin(a+.35*t*t)*(R*.7+(l-R*.3)*t),R*.62*(1-t)*(1-t)-.25*t}; },[&](double t) { return R*.13*(1-.8*t); },f(9,5),f(12,4),h.wall*.8,kSkin,0,0); }
    m.lit(1,1,.2,.2); m.turned({0,R*.99,1.1},{0,1,-.05},{{.95,0},{.5,.12},{0,.15}},f(16,7),h.light,as(kLamp)); m.lit(1,0,.3,.3); m.turned({0,R*.86,1.1},{0,1,-.05},{{1.35,0},{1.3,.3},{1.0,.42},{.95,.1}},f(18,7),h.second,as(kSkin)); return m;
}
inline Mesh grownHeart(const Hue& h, double g, unsigned seed, Fine f) {
    Mesh m; const double k=slim(g), tall=17*k; tube(m,[&](double t) { return V{1.6*std::sin(t*4),1.6*std::cos(t*3)-1.6,tall*t}; },[&](double t) { return 4.2*std::pow(1-t,3)+1.7-.5*t; },f(28,8),f(40,8),h.wall,kSkin,16,.14); for (int j=0;j<3;++j) { const double z=tall*(.48+.26*j); const V o{1.6*std::sin(z/tall*4),1.6*std::cos(z/tall*3)-1.6,z}; cap(m,o,13.5-3.2*j,3.6-.5*j,17-3*j,h,f,.5); for (int i=0;i<9-2*j;++i) { const double a=i*6.2832/(9-2*j)+j, r=9.2-2.4*j, drop=1.5+3*dice(seed,unsigned(i+20*j)); const V p=o+V{std::cos(a)*r,std::sin(a)*r,.4}; m.pipe(p,p-V{0,0,drop},.06,h.vein,as(kThread),5); chamber(m,p-V{0,0,drop+1.9},{1.15,1.15,2.1},h,f,1,seed+unsigned(i)); } }
    for (int i=0;i<7;++i) { const double a=i*.8976, s=2.1+1.6*dice(seed,unsigned(60+i)); chamber(m,{std::cos(a)*5.6,std::sin(a)*5.6,s*.8},{s,s,s},h,f,.85,seed+unsigned(i)); } for (int i=0;i<13;++i) { const double a=i*.4833, l=8+7*dice(seed,unsigned(80+i)); tube(m,[&](double t) { return V{std::cos(a+.4*t*t)*(2.5+l*t),std::sin(a+.4*t*t)*(2.5+l*t),3.2*(1-t)*(1-t)-.3*t}; },[&](double t) { return .8*(1-.85*t); },f(10,5),f(16,5),h.wall*.8,kSkin,0,0); } return m;
}

// ----- Spun: needles of pale shell, coiled; nests with feathers at their rims; threads between them -------------------------------------------------------------------------
inline void needle(Mesh& m, V o, double r, double high, const Hue& h, Fine f, unsigned seed) { coat(m,f(40,10),f(60,10),[&](double u, double v) { const double a=2*kPi*u, w=r*std::pow(1-v,.8)*(1+.6*std::exp(-v*22))+.03; const double e=1+.17*std::cos(3*(a-v*high/r*.30)); return o+V{w*e*std::cos(a),w*e*std::sin(a),high*v-.4*(v<=0)}; },[&](double u, double v, V) { const double q=3*(u-v*high/r*.30/(2*kPi)); return Dab{h.wall,kGlaze,q,v*high,1,.0}; });
    for (int i=0;i<int(high/2.6);++i) { const double z=high*(.07+.82*i/std::max(high/2.6,1.)), v=z/high, a=z/r*.30+(i%3)*2.094+.02, w=r*std::pow(1-v,.8)*1.16; if (dice(seed,unsigned(200+i))<.35) continue; const V n{std::cos(a),std::sin(a),0}, y{-n.y,n.x,0}; const V p=o+n*(w+.01)+V{0,0,z}; m.lit(1,.9,.2,.2); m.quad(p-V{0,0,.62},p+y*.13,p+V{0,0,.62},p-y*.13,h.light,as(kLamp)); m.lit(1,0,.3,.3); } }
inline void nest(Mesh& m, V o, double r, const Hue& h, Fine f, unsigned seed) {
    coat(m,f(48,12),f(20,6),[&](double u, double v) { const double a=2*kPi*u, b=kPi*(.5*v-.5), q=std::cos(b); return o+V{r*q*std::cos(a),r*q*std::sin(a),r*.82*std::sin(b)}; },[&](double u, double v, V) { return Dab{h.wall,kWoven,u*2*kPi*r,v*r*1.4,.6,0}; }); m.lit(1,1,.2,.2); m.turned(o+V{0,0,r*.10},{0,0,1},{{r*.86,-.1*r},{r*.70,.12*r},{r*.42,.27*r},{0,.33*r}},f(28,9),h.light,as(kPane)); m.lit(1,0,.3,.3);
    for (int i=0;i<f(22,9);++i) { const double a=i*6.28318/f(22,9)+dice(seed,unsigned(i))*.1, l=r*(.75+.5*dice(seed,unsigned(300+i))); const V n{std::cos(a),std::sin(a),0}, y{-n.y,n.x,0}; coat(m,2,f(8,3),[&](double u, double t) { return o+n*(r*(.98)+l*(.55*t+.25*t*t))+y*((u-.5)*r*.30*std::sin(kPi*std::min(t*.9+.08,1.)))+V{0,0,l*(.95*t-.72*t*t)-.03*std::fabs(u-.5)}; },[&](double u, double t, V) { return Dab{t>.72 ? h.second : h.wall,kWoven,(u-.5)*r*.3,t*l}; }); }
    for (int i=0;i<7;++i) { const double a=i*.8976+.2, b=-.55; const V n{std::cos(a)*std::cos(b),std::sin(a)*std::cos(b),std::sin(b)*.82}, y{-std::sin(a),std::cos(a),0}, z=unit(cross(unit(n),y)); const V p=o+n*(r*1.012); m.lit(1,.95,.2,.2); m.quad(p-z*(r*.20),p+y*(r*.05),p+z*(r*.20),p-y*(r*.05),h.light,as(kLamp)); m.lit(1,0,.3,.3); }
}
inline Mesh spunPod(const Hue& h, double g, unsigned seed, Fine f, bool garden) {
    Mesh m; m.lit(1,0,.3,.3); const double k=slim(g), H=(15+9*dice(seed,1))*std::min(k,2.1); Hue q=h; if (garden) q.light={.62,.40,1,1}; needle(m,{0,0,0},.95,H,q,f,seed); const int n=garden ? 1 : 2; for (int i=0;i<n;++i) { const double a=6.28*dice(seed,unsigned(3+i)), z=H*(.36+.27*i), r=(garden ? 3.4 : 2.7)-.6*i; const V o{std::cos(a)*(r*.72+.4),std::sin(a)*(r*.72+.4),z}; nest(m,o,r,q,f,seed+unsigned(i)); for (int j=0;j<3;++j) { const double b=a+(j-1)*.9; m.pipe(o+V{std::cos(b)*r*.95,std::sin(b)*r*.95,0},{0,0,std::min(z+H*.22,H*.97)},.022,h.vein,as(kThread),4); } }
    for (int i=0;i<3;++i) { const double a=2.094*i+dice(seed,9); m.pipe({0,0,H*.8},{std::cos(a)*6.4,std::sin(a)*6.4,-.2},.028,h.vein,as(kThread),4); m.turned({std::cos(a)*6.4,std::sin(a)*6.4,-.2},{0,0,1},{{.5,0},{.34,.35},{.1,.75},{0,.8}},f(9,5),h.wall,as(kGlaze)); } return m;
}
inline Mesh spunHeart(const Hue& h, double g, unsigned seed, Fine f) { Mesh m; const double k=std::min(slim(g),2.2); std::vector<V> tops; for (int i=0;i<5;++i) { const double a=i*2.4+.5, r=i ? 11. : 0, H=(i ? 26+9*dice(seed,unsigned(i)) : 44)*k; const V o{std::cos(a)*r,std::sin(a)*r,0}; needle(m,o,i ? 1.4 : 2.3,H,h,f,seed+unsigned(i)); tops.push_back(o+V{0,0,H*.72}); for (int j=0;j<(i ? 2 : 4);++j) { const double b=a+j*2.1+1, z=H*(.24+.15*j), q=(i ? 2.9 : 4.4)-.5*j; nest(m,o+V{std::cos(b)*(q*.75+.8),std::sin(b)*(q*.75+.8),z},q,h,f,seed+unsigned(7*i+j)); } }
    for (std::size_t i=1;i<tops.size();++i) for (double q:{1.,.6}) { const V a=tops[0]*1., b=tops[i]; const V a1{a.x,a.y,a.z*q}, b1{b.x,b.y,b.z*q}; tube(m,[&](double t) { V p=a1+(b1-a1)*t; p.z-=1.2*std::sin(kPi*t); return p; },[](double) { return .05; },5,f(14,5),h.vein,kThread); } return m; }

// ----- Blown: lenses of ice, one bubble out of another ------------------------------------------------------------------------------------------------------------------------------------
inline void bubble(Mesh& m, V o, double r, double high, const Hue& h, Fine f, unsigned seed, double lamp) { coat(m,f(56,14),f(22,7),[&](double u, double v) { const double a=2*kPi*u, b=kPi/2*v; const double w=r*std::pow(std::cos(b),.8)*(1+.03*noise({3*std::cos(a),3*std::sin(a),v*3},seed)); return o+V{w*std::cos(a),w*std::sin(a),high*std::sin(b)-.4*(v<=0)}; },[&](double u, double v, V) { return Dab{h.wall,kIce,u*2*kPi*r,v*high,1,lamp}; }); m.turned(o+V{0,0,high*.985},{0,0,1},{{r*.16,0},{r*.15,.22},{r*.09,.34},{0,.36}},f(14,6),h.accent,as(kMetal)); }
inline Mesh blownPod(const Hue& h, double, unsigned seed, Fine f, bool garden) { Mesh m; m.lit(1,0,.3,.3); Hue q=h; const double l=garden ? 1 : .62; bubble(m,{0,0,0},5,3.9+.8*dice(seed,1),q,f,seed,l); for (int i=0;i<3;++i) { const double a=1.9+i*1.35, s=1.7+1.2*dice(seed,unsigned(4+i)); bubble(m,{std::cos(a)*(4.3+s*.4),std::sin(a)*(4.3+s*.4),0},s,s*.95,q,f,seed+unsigned(i),l*.8); } tube(m,[&](double t) { return V{0,3.8+2.4*t,1.1}; },[](double) { return 1.35; },f(18,7),f(8,3),h.wall,kIce,3,.06); m.turned({0,6.2,1.1},{0,1,0},{{1.42,-.1},{1.36,.16},{.6,.24},{0,.26}},f(18,7),h.accent,as(kMetal)); m.lit(1,1,.2,.2); ball(m,{0,6.35,2.75},{.17,.17,.17},f(8),h.light,kLamp,1); m.lit(1,0,.3,.3); return m; }
inline Mesh blownHeart(const Hue& h, double, unsigned seed, Fine f) { Mesh m; bubble(m,{0,0,0},14.5,12.5,h,f,seed,.8); for (int i=0;i<7;++i) { const double a=i*.8976, s=3.6+2*dice(seed,unsigned(i)); bubble(m,{std::cos(a)*14.4,std::sin(a)*14.4,0},s,s*.95,h,f,seed+unsigned(i),.7); } return m; }

inline Mesh pod(Manner k, const Hue& h, double g, unsigned seed, Fine f, bool garden) { return k==Manner::Cast ? castPod(h,g,seed,f,garden) : k==Manner::Grown ? grownPod(h,g,seed,f,garden) : k==Manner::Spun ? spunPod(h,g,seed,f,garden) : blownPod(h,g,seed,f,garden); }
inline Mesh heart(Manner k, const Hue& h, double g, unsigned seed, Fine f) { return k==Manner::Cast ? castHeart(h,g,seed,f) : k==Manner::Grown ? grownHeart(h,g,seed,f) : k==Manner::Spun ? spunHeart(h,g,seed,f) : blownHeart(h,g,seed,f); }

// ----- what every base has, in the colours of its people ---------------------------------------------------------------------------------------------------------------------------------
/// A garden of light: black petals on bent stems, each a golden angle from the one before, so none stands in the shade of another. y: where the star is.
inline Mesh petals(const Hue& h, unsigned seed, Fine f) {
    Mesh m; m.lit(1,0,.3,.3); const int n=f.d ? 34 : 21; for (int i=0;i<n;++i) { const double r=1.5*std::sqrt(i+.6), a=i*2.399963, H=2.2+.36*r+.7*dice(seed,unsigned(i)), s=1.65*(.8+.35*dice(seed,unsigned(60+i))); const V p{std::cos(a)*r,std::sin(a)*r,0}, q=p*1.45+V{0,0,H}; tube(m,[&](double t) { return p+(q-p)*(t*t*.35+.65*t)+V{0,0,H*.35*t*(1-t)}; },[](double t) { return .10-.055*t; },f(7,4),f(7,3),h.wall,kGlaze);
        const V n0=unit(V{std::cos(a)*.10,.96,.42}), x=unit(cross({0,0,1},n0)), y=cross(n0,x); for (int g:{0,1}) coat(m,f(10,4),f(10,4),[&](double u, double v) { const double w=(g ? .5-u : u-.5)*2, l=std::sin(kPi*std::pow(v,.75)); return q+x*(w*s*.62*l)+y*((v-.36)*s*1.9)+n0*(.32*w*w*l*s*.5+.35*std::pow(v-.36,2)*s-(g ? .035 : 0)); },[&](double u, double v, V) { return Dab{g ? h.second : Colour{.010,.011,.018,.85},g ? kGlaze : kPetal,(u-.5)*s*1.2,v*s*1.9}; }); }
    return m;
}
/// A mirror of five leaves throws the light of the star up on a drop of ground, and it runs.
inline Mesh smelter(const Hue& h, Fine f) {
    Mesh m; m.lit(1,0,.3,.3); for (int i=0;i<5;++i) { const double a0=i*1.2566; const auto at=[&](double u, double v, double in) { const double a=a0+(u-.5)*1.12*(1-.45*v*v), r=5+8.2*v, z=.6+.098*r*r*.62*v+1.9*v*v; return V{std::cos(a)*(r-in),std::sin(a)*(r-in),z+in*.6}; }; coat(m,f(16,5),f(16,5),[&](double u, double v) { return at(u,v,0); },[&](double u, double v, V) { return Dab{h.second,kGlaze,u*8,v*9}; }); coat(m,f(16,5),f(16,5),[&](double u, double v) { return at(1-u,v,.16); },[&](double u, double v, V) { return Dab{{.88,.84,.74,.97},kMirror,u*8,v*9}; }); }
    for (int i=0;i<3;++i) { const double a=.63+i*2.0944; tube(m,[&](double t) { const double r=14.5*(1-t)*std::pow(1-t,.1)+.6; return V{std::cos(a)*r,std::sin(a)*r,-.3+13.8*std::sin(kPi/2*std::pow(t,.8))}; },[](double t) { return .42-.2*t; },f(12,5),f(26,8),h.wall,kGlaze,12,.10); }
    ball(m,{0,0,12.2},{1.7,1.7,2.1},f(20,7),{1,.42,.12,1},kHot,1); m.turned({0,0,13.6},{0,0,1},{{1.9,0},{1.5,.5},{.6,.9},{0,1}},f(18,7),h.second,as(kMetal)); tube(m,[](double t) { return V{0,0,10.4-9.6*t}; },[](double t) { return .16+.08*std::sin(t*9); },f(8,4),f(16,4),{1,.36,.08,1},kHot); m.turned({0,0,-.2},{0,0,1},{{4.2,0},{4,.9},{3.4,1.1},{2.9,.55}},f(28,9),h.wall,as(kBaked)); m.lit(1,.8,.3,.3); m.turned({0,0,.32},{0,0,1},{{2.95,0},{0,.06}},f(24,8),{1,.30,.05,.6},as(kHot)); m.lit(1,0,.3,.3); return m;
}
/// Heat has no air to go into: thirteen tall blades give it to the sky, dull red at their roots.
inline Mesh ember(const Hue& h, Fine f) { Mesh m; m.lit(1,0,.3,.3); Mound o; o.r=5.4; o.high=3.4; o.turns=.8; o.seed=77; mound(m,o,h,f,0,.1); for (int i=0;i<13;++i) { const double a=i*.4833; const V n{std::cos(a),std::sin(a),0}, y{-n.y,n.x,0}; for (int g:{-1,1}) coat(m,f(8,3),f(18,6),[&](double u, double v) { const double w=(.9+3.9*std::sin(kPi*std::pow(v,.62)*.93)); return n*(3.2+w*(g>0 ? u : 1-u)+2.2*v*v)+y*(g*.05+1.4*v*v)+V{0,0,.8+11.5*v}; },[&](double u, double v, V) { return Dab{v<.34 ? Colour{.9,.10,.02,.3} : h.second,v<.34 ? kHot : kPetal,u,v*11.5,1,.55*std::max(0.,1-v/.34)}; }); } return m; }
/// A shaft into old ice: a glazed lip, ribs that lean over it, a gut that breathes.
inline Mesh shaft(const Hue& h, Fine f) { Mesh m; m.lit(1,0,.3,.3); m.turned({0,0,-1.2},{0,0,1},{{6.9,0},{6.5,1.5},{5.4,2.1},{4.5,1.8},{4.1,.9},{4,-1.4}},f(44,12),h.wall,as(kBaked)); m.lit(.1,.15,.3,.3); m.turned({0,0,.1},{0,0,1},{{4.1,0},{0,-.02}},f(30,9),{.01,.01,.012,.1},as(kBaked)); m.lit(1,0,.3,.3); for (int i=0;i<7;++i) { const double a=i*.8976; tube(m,[&](double t) { const double r=6.8*std::cos(t*1.35); return V{std::cos(a+.5*t)*r,std::sin(a+.5*t)*r,-.2+10.5*std::sin(t*1.45)}; },[](double t) { return .46-.28*t; },f(12,5),f(22,7),h.second,kGlaze,14,.12); }
    tube(m,[](double t) { return V{2.2*std::sin(t*9.5)*(1-.4*t),2.2*std::cos(t*9.5)*(1-.4*t),9.6-9.2*t}; },[](double t) { return .52+.12*std::sin(t*40); },f(14,6),f(60,16),h.wall,kSkin,24,.2); ball(m,{0,0,10},{1.5,1.5,1.2},f(20,7),h.accent,kMetal); tube(m,[](double t) { return V{1.2+8.5*t,1.5*std::sin(t*3),9.7*(1-t*t)+.7*t}; },[](double t) { return .4+.06*std::sin(t*50); },f(12,5),f(40,10),h.wall,kSkin,20,.2); for (int i=0;i<3;++i) ball(m,{10.2+i*.9,-2.8+2.9*i,1.35},{1.5,1.5,1.55},f(22,7),{.55,.68,.78,.9},kIce,.25); return m; }
/// The comb that draws ore: an arm from the middle of its coil, a wheel of claws at the end. It turns once in a day of its people.
inline Mesh comb(const Hue& h, double reach, Fine f) { Mesh m; m.lit(1,0,.3,.3); m.turned({0,0,-3},{0,0,1},{{2.4,0},{1.6,2.6},{1.1,5.2},{1.3,6.4},{.6,7.4},{0,7.6}},f(24,8),h.wall,as(kBaked)); tube(m,[&](double t) { return V{0,reach*t,3.6+3.4*std::sin(kPi*t)-1.2*t}; },[](double t) { return .55-.25*t; },f(12,5),f(40,10),h.second,kGlaze,22,.12); for (int i=0;i<2;++i) m.pipe({0,0,6.6+i},{0,reach*(.5+.45*i),6.1-2.6*i},.05,h.vein,as(kThread),5);
    const V o{0,reach,1.3}; m.turned(o-V{.9,0,0},{1,0,0},{{1.1,0},{1.7,.3},{1.7,1.5},{1.1,1.8}},f(28,9),h.accent,as(kMetal)); for (int i=0;i<f(22,10);++i) { const double a=i*6.2832/f(22,10), x=((i*7)%5-2)*.32; const V n{0,std::cos(a),std::sin(a)}, y{0,-n.z,n.y}; tube(m,[&](double t) { return o+V{x,0,0}+n*(1.6+1.0*t)+y*(.7*t*t); },[](double t) { return .13*(1-t)+.01; },5,f(5,2),h.vein,kGlaze); } return m; }
/// A stem with beads: the voice of the base; it leans to the planet along y.
inline Mesh stem(const Hue& h, double g, Fine f) { Mesh m; m.lit(1,0,.3,.3); const double H=11*slim(g); tube(m,[&](double t) { return V{0,H*.22*t*t*t,H*t}; },[](double t) { return .34-.27*t; },f(12,5),f(26,8),h.wall,kGlaze,18,.14); for (int i=0;i<4;++i) { const double t=.52+.13*i; ear(m,{i%2 ? .15 : -.15,H*.22*t*t*t,H*t},kPi/2+(i%2 ? -.5 : .5),2.1-.25*i,.85-.1*i,h,f); } m.lit(1,1,.2,.2); ball(m,{0,H*.22,H+.2},{.28,.28,.34},f(10,5),h.light,kLamp,1); m.lit(1,0,.3,.3); return m; }
/// Light round a landing place: nine drops on stems that bow outwards, out of the way of the jet.
inline Mesh ringOfDrops(const Hue& h, double r, Fine f) { Mesh m; for (int i=0;i<9;++i) { const double a=i*.69813; const V n{std::cos(a),std::sin(a),0}; m.lit(1,0,.3,.3); tube(m,[&](double t) { return n*(r+3.4+1.3*t*t)+V{0,0,1.6+2.6*t}; },[](double t) { return .16-.09*t; },f(8,4),f(9,3),h.wall,kGlaze); m.lit(1,1,.2,.2); ball(m,n*(r+4.6)+V{0,0,4.2},{.24,.24,.33},f(9,5),h.light,kLamp,1); } m.lit(1,0,.3,.3); return m; }
/// What it came down in. Its belly takes the light of the first night; later nobody has the heart to melt it.
inline Mesh lander(const Hue& h, const rocket::Taste& t, Fine f) {
    Mesh m; m.lit(1,0,.3,.3); const V o{0,0,5.1}; coat(m,f(56,14),f(30,9),[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5), c=std::cos(b), w=(1+.045*std::cos(8*a))*c; return o+V{3.0*w*std::cos(a),3.0*w*std::sin(a),std::sin(b)*(b<0 ? 2.1 : 3.8)}; },[&](double u, double v, V) { const bool band=v>.42 && v<.5; return Dab{band ? t.accent : v<.42 ? h.second : t.hull,v<.42 ? kGlaze : kMetal,u*18,v*9}; });
    for (int i=0;i<3;++i) { const double a=.5+i*2.0944; const V n{std::cos(a),std::sin(a),0}; tube(m,[&](double s) { return n*(2.3+3.4*std::sin(s*1.75))+V{0,0,5.4+1.5*std::sin(s*kPi)-5.35*s*s}; },[](double s) { return .34-.17*s; },f(10,5),f(24,8),t.second,kGlaze,9,.12); m.turned(n*(2.3+3.4*std::sin(1.75))+V{0,0,-.05},{0,0,1},{{.95,0},{.8,.14},{.25,.3},{0,.32}},f(16,6),t.hull,as(kMetal)); }
    for (int i=0;i<4;++i) { const double a=i*kPi/2+.3; m.turned(V{std::cos(a)*1.05,std::sin(a)*1.05,3.3},{0,0,-1},{{.18,0},{.28,.35},{.46,.95}},f(14,6),{.10,.085,.08,.7},as(kMetal)); } for (int i=0;i<5;++i) { const double a=i*1.2566+.9, b=.42; const V n{std::cos(a)*std::cos(b),std::sin(a)*std::cos(b),std::sin(b)}; pore(m,o+V{n.x*2.99,n.y*2.99,n.z*3.75},V{n.x/3,n.y/3,n.z/3.8},.36,h,f(14)); } return m;
}

// ----- what moves --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
/// One hoop as tall as a house and the cabin that hangs in it: no more than its own weight keeps it to the ground, and it takes a hole where a wheel would stick. The hoop turns about x, its middle at 0.
inline constexpr double kHoop=2.5;
inline Mesh hoop(const Hue& h, Fine f) { Mesh m; m.lit(1,0,.4,.3); const double R=kHoop; coat(m,f(96,24),f(12,6),[&](double u, double v) { const double a=2*kPi*u, b=2*kPi*v, r=R-.17+(.17+.02*std::cos(a*40))*std::cos(b); return V{.42*std::sin(b)*-1,r*std::cos(a),r*std::sin(a)}; },[&](double u, double v, V) { return Dab{h.second,kGlaze,u*2*kPi*R,v}; }); for (int i=0;i<f(24,12);++i) { const double a=i*6.28318/f(24,12); const V n{0,std::cos(a),std::sin(a)}, y{0,-n.z,n.y}; m.block(n*(R-.005),{.20,.05,.045},h.vein,as(kGlaze),{1,0,0},y,.02); } return m; }
inline Mesh cabin(const Hue& h, const rocket::Taste& t, Fine f) { Mesh m; m.lit(1,0,.3,.3); coat(m,f(36,10),f(22,7),[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5), c=std::cos(b); return V{1.0*std::sin(b)*1.05,1.35*c*std::cos(a),-.35+1.15*c*std::sin(a)}; },[&](double u, double v, V p) { const bool glass=p.y>.35 && p.z>-.45; return Dab{glass ? h.light*.8 : t.hull,glass ? kPane : kMetal,u*8,v*3,1,glass ? .6 : 0}; }); for (int g:{-1,1}) { m.turned({g*.62,0,-.35},{double(g),0,0},{{.5,0},{.5,.3},{.2,.42},{0,.44}},f(18,7),t.accent,as(kMetal)); for (int i=0;i<3;++i) { const double a=.6+i*2.094; m.turned({g*.40,(kHoop-.52)*std::cos(a),(kHoop-.52)*std::sin(a)},{1,0,0},{{0,-.1},{.17,-.08},{.17,.08},{0,.1}},f(12,6),h.vein,as(kMetal)); m.pipe({g*.5,.5*std::cos(a),-.35+.5*std::sin(a)},{g*.42,(kHoop-.52)*std::cos(a),(kHoop-.52)*std::sin(a)},.045,t.second,as(kMetal),6); } } m.lit(1,1,.2,.2); ball(m,{0,1.36,-.62},{.20,.12,.14},f(9,5),h.light,kLamp,1); m.lit(1,0,.3,.3); return m; }
/// The body of a carrier that steps over what it cannot go round; six legs are hung on it by MoonBase.h. Its load lies in a net under a back like a shell.
inline Mesh carrier(const Hue& h, const rocket::Taste& t, Fine f) { Mesh m; m.lit(1,0,.3,.3); coat(m,f(40,12),f(24,8),[&](double u, double v) { const double a=2*kPi*u, b=kPi*(v-.5), c=std::cos(b), y=std::sin(b); return V{1.45*c*std::cos(a),3.4*y,(std::sin(a)>0 ? .95 : .42)*c*std::sin(a)*(1+.10*std::cos(18*y))}; },[&](double u, double v, V p) { return Dab{p.z>0 ? t.hull : h.second,kGlaze,u*8,v*10}; }); for (int i=0;i<3;++i) { ball(m,{0,-1.7+1.7*i,-.75},{.82,.72,.62},f(18,7),h.wall*(.8+.2*i),kBaked); } for (int g:{-1,1}) { pore(m,{g*.55,2.95,.36},{g*.5,1,.35},.20,h,f(12)); } m.lit(1,1,.2,.2); ball(m,{0,3.42,.05},{.24,.12,.12},f(10,5),h.light,kLamp,1); m.lit(1,0,.3,.3); return m; }
/// A limb a metre long along z, thick at its root.
inline Mesh limb(Colour c, Stuff s, double r0, double r1, Fine f) { Mesh m; m.lit(1,0,.3,.3); tube(m,[](double t) { return V{0,0,t}; },[=](double t) { return (r0+(r1-r0)*t)*(1+.25*std::sin(kPi*std::min(t*1.6,1.))); },f(10,5),f(10,3),c,s,8,.10); ball(m,{0,0,0},{r0*1.12,r0*1.12,r0*1.12},f(10,5),c,s); ball(m,{0,0,1},{r1*1.05,r1*1.05,.05},f(10,5),c,s); return m; }
/// What was built takes root in the ground (Footing.h): a bank of soil, lumps and shards of the wall, stones; the wall learns where the soil on it ends (the third light).
/// Gives back how many of the last indices are soil and how many of them throw no shadow.
struct Laid { std::size_t soil=0, quiet=0; };
inline Laid rooted(Mesh& m, footing::Ask ask, const Hue& h, Stuff wall) {
    m.settle(); if (ask.feet.empty()) ask.feet=footing::contours(m.index,[&](std::uint32_t i) { const auto& p=m.points[i]; return footing::P{p.x,p.y,p.z}; },.12,.25); if (ask.feet.empty()) return {};
    for (std::size_t i=0;i<m.points.size();++i) { const auto& p=m.points[i]; m.light[i][2]=std::uint8_t(std::lround(255*footing::near(ask,p.x,p.y,p.z))); }
    const auto s=footing::skirt(ask); const auto base=std::uint32_t(m.points.size()); for (const auto& g:s.points) { m.lit(g.open,0,1,g.trod); m.point({g.at.x,g.at.y,g.at.z},{g.n.x,g.n.y,g.n.z},g.what==footing::kWall ? h.wall : Colour{.12f,.11f,.10f,.1f},camp::Stuff(g.what==footing::kSoil ? kEarth : g.what==footing::kStone ? kStone : wall),g.u,g.v); m.settle(); } for (auto i:s.index) m.index.push_back(base+i); m.lit(1,0,.3,.3); return {s.soil,s.quiet};
}

} // namespace genesis::world::lunar
