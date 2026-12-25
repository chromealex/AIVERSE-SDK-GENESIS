#pragma once
// The rockets, pads, satellites, stations and ships of invented peoples, counted from numbers (Spaceport.h draws them, docs/spaceflight.md). How large a rocket
// is and how many stages it has follows from the weight and the air of its planet (src/Rocketry.h); how it looks follows from the people: every seed has its
// own colours, noses, fins, bundles of tanks and towers. No model is loaded, no weapon is made. Metres, z up; a rocket stands on z=0 of its own axes.
#include "../../src/Rocketry.h"
#include "HamletKit.h"
#include <string>

namespace genesis::world::rocket {
using hamlet::V; using hamlet::Colour; using hamlet::Mesh; using hamlet::Point; using hamlet::dice; using camp::dot; using camp::cross; using camp::unit; using camp::operator+; using camp::operator-; using camp::operator*; using hamlet::operator*;
namespace flight=aiverse::genesis::rocketry;
inline constexpr double kPi=planet::kPi;
/// The shader of Spaceport.h draws the grain of each. Hull: painted sheets. Burnt: metal a flame has coloured. Cells: they face a star. Foil: crumpled gold.
enum Stuff : std::uint8_t { kHull, kSteel, kBurnt, kStone, kLamp, kGlass, kCells, kFoil, kDark };
constexpr hamlet::Stuff as(Stuff s) { return hamlet::Stuff(std::uint8_t(s)); }

/// What a people likes. The same seed is the same people.
struct Taste {
    unsigned seed=1; Colour hull, second, accent, tower; int nose=0, fins=0, finKind=0, bundle=1, pattern=0, sides=40, towerKind=0, bells=5; bool truss=false;
    flight::Fuel low=flight::Fuel::Oil, high=flight::Fuel::Hydrogen;
    static Taste of(unsigned seed) {
        static constexpr Colour k[][4]{
            {{.74,.73,.70,.55},{.045,.045,.05,.45},{.62,.07,.035,.5},{.38,.075,.035,.35}}, {{.70,.58,.36,.5},{.06,.17,.17,.5},{.65,.23,.04,.5},{.12,.24,.22,.35}},
            {{.47,.21,.10,.75},{.10,.23,.16,.45},{.72,.60,.32,.6},{.20,.10,.05,.4}},   {{.23,.33,.42,.5},{.71,.71,.68,.5},{.76,.30,.03,.5},{.42,.42,.40,.35}},
            {{.075,.06,.055,.6},{.62,.42,.12,.8},{.60,.56,.48,.5},{.28,.20,.09,.4}},   {{.60,.55,.63,.5},{.16,.05,.20,.5},{.08,.40,.42,.5},{.30,.26,.34,.35}},
            {{.44,.52,.24,.45},{.66,.63,.50,.5},{.35,.06,.05,.5},{.19,.23,.12,.35}},   {{.62,.62,.62,.9},{.32,.32,.33,.8},{.05,.16,.45,.5},{.30,.31,.33,.4}}};
        const auto d=[&](unsigned i, int n) { return std::min(int(dice(seed,900+i)*n),n-1); }; Taste t; t.seed=seed; const auto& c=k[d(0,8)]; t.hull=c[0]; t.second=c[1]; t.accent=c[2]; t.tower=c[3];
        t.nose=d(1,5); constexpr int fins[]{0,3,4,6}; t.fins=fins[d(2,4)]; t.finKind=d(3,3); constexpr int bundle[]{1,1,4,7}; t.bundle=bundle[d(4,4)]; t.pattern=d(5,5); constexpr int sides[]{40,40,8,6}; t.sides=t.bundle>1 ? 40 : sides[d(6,4)]; t.towerKind=d(7,3);
        constexpr int bells[]{1,3,5,7}; t.bells=t.bundle>1 ? t.bundle : bells[d(8,4)]; t.truss=dice(seed,909)<.5; constexpr flight::Fuel low[]{flight::Fuel::Oil,flight::Fuel::Methane,flight::Fuel::Powder,flight::Fuel::Oil}; t.low=low[d(10,4)]; t.high=t.low==flight::Fuel::Methane ? t.low : dice(seed,911)<.6 ? flight::Fuel::Hydrogen : flight::Fuel::Oil; return t; }
};

/// A tube of panels, each of its own colour. paint(u 0..1 round, z). rows: along it. frost: how much ice the cold tank behind it wears.
struct Skin { double z0=0, z1=1, r0=1, r1=1; int sides=40, rows=8; Stuff stuff=kHull; V at{}; };
inline void skin(Mesh& m, const Skin& s, const std::function<Colour(double,double)>& paint) {
    const int cols=s.sides<12 ? s.sides : s.sides; const bool flat=s.sides<12; const double slope=(s.r0-s.r1)/std::max(s.z1-s.z0,1e-6);
    for (int j=0;j<s.rows;++j) for (int i=0;i<cols;++i) { const double u0=double(i)/cols, u1=double(i+1)/cols, v0=double(j)/s.rows, v1=double(j+1)/s.rows, mid=2*kPi*(u0+u1)/2; const Colour c=paint((u0+u1)/2,s.z0+(s.z1-s.z0)*(v0+v1)/2); std::uint32_t q[4]; int n=0;
        for (const auto& [u,v]:{std::pair{u0,v0},{u1,v0},{u1,v1},{u0,v1}}) { const double a=2*kPi*u, r=s.r0+(s.r1-s.r0)*v, b=flat ? mid : a; q[n++]=m.point(s.at+V{r*std::cos(a),r*std::sin(a),s.z0+(s.z1-s.z0)*v},unit({std::cos(b),std::sin(b),slope}),c,camp::Stuff(s.stuff),u*2*kPi*s.r0,s.z0+(s.z1-s.z0)*v); } m.face(q[0],q[1],q[2],q[3]); }
}
inline Colour painted(const Taste& t, double u, double z, double length, double foot, int part) {
    const double k=z/std::max(length,1e-6), a=u; const auto odd=[](double x) { return int(std::floor(x))&1; };
    switch (t.pattern) {
        case 0: return k>.90 || (k<.10 && part==0) ? t.second : t.hull;                                         // bands at the joints
        case 1: return k<.26 || k>.86 ? (odd(a*8)^odd((z-foot)/std::max(length*.13,.1)) ? t.second : t.hull) : t.hull;   // squares
        case 2: { const double q=a*2+z/std::max(length,1.)*1.6+part*.6; const double e=q-std::floor(q); return e<.24 ? t.accent : e<.30 ? t.second : t.hull; }      // a ribbon wound round it
        case 3: return odd(a*8) && k>.06 && k<.94 ? t.second : t.hull;                                          // flutes
        default: { const double e=std::fabs(a*4-std::floor(a*4)-.5)*2, q=k*3.2+e*.55; return q-std::floor(q)<.3 && k>.12 ? t.accent : k<.12 ? t.second : t.hull; }     // chevrons
    }
}
/// An engine's bell, its mouth at z=0, opening down.
inline void bell(Mesh& m, V at, double r, bool vacuum) {
    const double h=r*(vacuum ? 2.6 : 2.0); std::vector<std::array<double,2>> l; for (int i=0;i<=10;++i) { const double k=i/10.; l.push_back({r*(1-.78*std::pow(k,1.7)),h*k}); } l.push_back({r*.34,h*1.12}); l.push_back({r*.34,h*1.5}); l.push_back({0,h*1.55}); m.turned(at,{0,0,1},l,28,{.20,.17,.15,.6},as(kBurnt));
    std::vector<std::array<double,2>> in; for (int i=10;i>=0;--i) { const double k=i/10.; in.push_back({r*(1-.78*std::pow(k,1.7))*.94,h*k}); } m.turned(at,{0,0,1},in,28,{.05,.045,.04,.4},as(kDark)); for (double k:{.18,.42}) m.turned(at+V{0,0,h*k},{0,0,1},{{r*(1-.78*std::pow(k,1.7)),0},{r*(1.06-.78*std::pow(k,1.7)),r*.03},{r*(1.06-.78*std::pow(k,1.7)),r*.08},{r*(1-.78*std::pow(k,1.7)),r*.11}},28,{.26,.25,.24,.6},as(kSteel));
    for (int i=0;i<3;++i) { const double a=2*kPi*i/3+.4; m.pipe(at+V{r*.5*std::cos(a),r*.5*std::sin(a),h*.75},at+V{r*.55*std::cos(a+.5),r*.55*std::sin(a+.5),h*1.6},r*.07,{.4,.4,.4,.6},as(kSteel),6); }
}
/// Square metres of all its mouths.
inline double mouths(const flight::Stage& s) { const auto b=flight::burn(s.fuel); const double g=b.gamma, x=std::clamp(s.exit/s.chamber,1e-6,.55), choke=std::sqrt(g)*std::pow(2/(g+1),(g+1)/(2*(g-1))), wide=choke/std::sqrt(2*g/(g-1)*(std::pow(x,2/g)-std::pow(x,(g+1)/g))); return s.flow*std::sqrt(flight::kGas/b.molar*b.hot)/choke/s.chamber*wide; }

struct Part { Mesh mesh; double foot=0, length=0, bell=0, ring=0; int bells=1; };      // foot: where it begins on the rocket; bell: radius of one; ring: how far out the bells stand
struct Rocket { std::vector<Part> stages; Part top; double length=0, width=0; };      // top: the load under its nose
/// The outline of a nose, radius r at 0 and `high` long.
inline std::vector<std::array<double,2>> nose(int kind, double r, double high) {
    std::vector<std::array<double,2>> l; const int n=18; for (int i=0;i<=n;++i) { const double k=double(i)/n; double q=0;
        switch (kind) { case 0: q=1-k; break; case 1: q=std::sqrt(std::max(1-k*k,0.))*.35+(1-k*k)*.65; break; case 2: q=k<.45 ? 1 : std::sqrt(std::max(1-std::pow((k-.45)/.55,2.),0.)); break; case 3: q=k<.5 ? 1-.45*k : (1-k)*1.2+.175*std::max(0.,1-(k-.5)*8); break; default: q=k<.5 ? 1+.22*std::sin(k*2*kPi) : std::pow(1-(k-.5)*2,1.5)*.93+.07*(1-k)*2; }
        l.push_back({i==n ? 0 : r*std::max(q,0.),high*k}); } return l;
}
inline Rocket build(const Taste& t, const flight::Launch& l) {
    Rocket o; o.width=l.width; double z=0; const double R=l.width/2; const int count=int(l.stages.size());
    for (int i=0;i<count;++i) { const auto& s=l.stages[std::size_t(i)]; Part p; p.foot=z; p.length=s.length; Mesh& m=p.mesh; const bool first=i==0; const double L=s.length, gap=first ? R*.55 : R*.9;      // the engines hang in `gap`
        p.bells=first ? t.bells : dice(t.seed,unsigned(930+i))<.6 ? 1 : 4; const double fit=p.bells==1 ? .82 : p.bells<=4 ? .44 : p.bells==5 ? .36 : .31; p.bell=std::min(std::sqrt(mouths(s)/p.bells/kPi),R*fit); p.ring=p.bells==1 ? 0 : p.bells==7 || p.bells==5 ? R*.98-p.bell : R*.94-p.bell;
        const bool cold=s.fuel!=flight::Fuel::Powder; m.lit(1,0,first ? .30 : .12,cold ? .85 : 0); const int rows=std::max(6,int(L/std::max(R*.35,.3)));
        if (first && t.bundle>1) { const int n=t.bundle; const double q=n==4 ? R*.5 : R*.378, out=n==4 ? R*.70 : R*.76; for (int j=0;j<n;++j) { const double a=n==4 ? kPi/4+j*kPi/2 : j*kPi/3, d=n==7 && j==6 ? 0 : out; const V at{d*std::cos(a),d*std::sin(a),0}; m.lit(d>0 ? .9 : .4,0,.3,cold ? .85 : 0); skin(m,{gap,L-q*1.6,q,q,28,rows,kHull,at},[&](double u, double h) { return painted(t,u,h,L,0,j); }); m.turned(at+V{0,0,L-q*1.6},{0,0,1},{{q,0},{q*.86,q*.5},{q*.45,q*1.1},{0,q*1.35}},28,t.second,as(kHull)); }
            m.lit(.8,0,.3,0); for (double h:{gap+L*.04,L*.5,L-R}) m.turned({0,0,h},{0,0,1},{{0,0},{R*1.05,0},{R*1.05,R*.10},{0,R*.10}},t.sides,t.accent*.8,as(kHull)); skin(m,{L-R*.9,L,R*.8,R,36,2,kHull,{}},[&](double, double) { return t.second; }); }
        else { skin(m,{gap,L,R,R,t.sides,rows,kHull,{}},[&](double u, double h) { return painted(t,u,h,L,0,i); });
            m.lit(1,0,.25,0); if (t.sides>12) for (int r=0;r<=int(L/std::max(R*1.6,1.));++r) { const double h=gap+(L-gap)*(r+.5)/(int(L/std::max(R*1.6,1.))+1); m.turned({0,0,h},{0,0,1},{{R,-R*.02},{R*1.012,-R*.012},{R*1.012,R*.012},{R,R*.02}},t.sides,t.hull*.8,as(kHull)); }
            for (int r=0;r<2;++r) { const double a=.6+r*2.4; const V c{std::cos(a)*R*1.03,std::sin(a)*R*1.03,0}; m.block({c.x,c.y,(gap+L)/2},{R*.055,R*.075,(L-gap)*.46},t.hull*.7,as(kHull),{std::cos(a),std::sin(a),0},{-std::sin(a),std::cos(a),0},R*.03); } }
        m.lit(.55,0,.6,0);
        if (first) { if (t.bundle==1) skin(m,{gap*.35,gap,R*1.03,R,t.sides,1,kHull,{}},[&](double, double) { return t.second; }); m.turned({0,0,gap*.8},{0,0,1},{{0,0},{R*.97,0},{R*.97,.05}},36,{.10,.10,.10,.3},as(kDark)); }
        else { m.turned({0,0,gap*.8},{0,0,1},{{0,0},{R*.96,0},{R*.96,.05}},36,{.35,.28,.12,.5},as(kFoil)); }
        const double mouth=first ? 0 : -p.bell*.0; for (int j=0;j<p.bells;++j) { const bool mid=(p.bells==7 && j==6) || (p.bells==5 && j==4) || p.bells==1; const int round=p.bells==7 ? 6 : p.bells==5 ? 4 : p.bells; const double a=2*kPi*j/round+(round==4 ? kPi/4 : 0); bell(m,mid ? V{0,0,mouth} : V{p.ring*std::cos(a),p.ring*std::sin(a),mouth},p.bell,!first); }
        // Fins, at the foot of the first stage.
        if (first && t.fins) { m.lit(1,0,.3,0); const double H=std::min(L*.24,R*3.2), W=R*(t.finKind==1 ? .75 : 1.15), th=R*.05; for (int j=0;j<t.fins;++j) { const double a=2*kPi*j/t.fins+kPi/t.fins; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}; const V a0=x*(R*.98)+V{0,0,gap*.6+H}, b0=x*(R*.98)+V{0,0,gap*.6}, c0=x*(R+W)+V{0,0,t.finKind==0 ? -R*.12 : gap*.6}, d0=x*(R+W)+V{0,0,(t.finKind==0 ? R*.3 : t.finKind==1 ? H*.72 : H*.34)};
                const Colour k=j%2 && t.pattern==1 ? t.second : t.accent; for (int g:{-1,1}) { const V o1=y*(g*th), e=y*(g*th*.25); if (g>0) m.quad(d0+e,a0+o1,b0+o1,c0+e,k,as(kHull)); else m.quad(c0+e,b0+o1,a0+o1,d0+e,k,as(kHull)); } m.quad(a0-y*th,a0+y*th,d0+y*(th*.25),d0-y*(th*.25),k*.8,as(kHull)); m.quad(d0-y*(th*.25),d0+y*(th*.25),c0+y*(th*.25),c0-y*(th*.25),k*.8,as(kHull)); }
            if (t.finKind==1) { m.turned({0,0,gap*.6},{0,0,1},{{R+W*.98,0},{R+W*1.02,0},{R+W*1.02,H*.5},{R+W*.98,H*.5},{R+W*.98,0}},48,t.second,as(kHull)); } }
        // What joins it to the stage above: a skirt, or bars with the sky between them.
        if (i+1<count) { const double up=R*.9; m.lit(.9,0,.2,0); if (t.truss) { const int n=12; for (int j=0;j<n;++j) { const double a=2*kPi*j/n, b=2*kPi*(j+.5)/n, c=2*kPi*(j+1)/n; const auto P=[&](double q, double h) { return V{R*.95*std::cos(q),R*.95*std::sin(q),L+h}; }; m.pipe(P(a,0),P(b,up),R*.035,t.accent,as(kHull),6); m.pipe(P(c,0),P(b,up),R*.035,t.accent,as(kHull),6); } } else skin(m,{L,L+up,R,R,t.sides,2,kHull,{}},[&](double, double) { return t.second; }); }
        z+=L; o.stages.push_back(std::move(p)); }
    // The load: wider than the rocket for a people that likes it so, under a nose.
    { Part p; p.foot=z; Mesh& m=p.mesh; const double wide=R*(t.nose==4 ? 1. : 1+.22*(dice(t.seed,940)<.45)), H=std::max(l.length-z,R*4.); const double body=t.nose==0 ? H*.42 : t.nose==3 ? H*.40 : H*.55; m.lit(1,0,.08,0); skin(m,{0,R*.5,R,wide,t.sides,1,kHull,{}},[&](double, double) { return t.second; }); skin(m,{R*.5,body,wide,wide,t.sides,6,kHull,{}},[&](double u, double h) { return painted(t,u,h,body,0,count); });
        m.turned({0,0,body},{0,0,1},nose(t.nose,wide,H-body),t.sides,t.nose==0 || t.nose==3 ? t.accent : t.hull,as(kHull)); m.pipe({0,0,H-.02*H},{0,0,H+R*.7},R*.022,t.second,as(kSteel),6); if (dice(t.seed,941)<.6) for (int j=0;j<6;++j) { const double a=2*kPi*(j+.5)/6; m.turned(V{wide*.99*std::cos(a),wide*.99*std::sin(a),body*.72},{std::cos(a),std::sin(a),0},{{R*.13,0},{R*.13,R*.03},{R*.10,R*.035},{0,R*.035}},16,{.02,.03,.04,.95},as(kGlass)); } p.length=H; o.length=z+H; o.top=std::move(p); }
    return o;
}

/// The pad and what stands round it. The rocket stands `deck` over the ground at the middle; the flame leaves along +x and -x.
struct Pad { Mesh mesh, arm; double deck=0, reach=0, tower=0; std::vector<double> arms; };      // arm: one of the arms, its hinge at the origin, along -y; arms: how high
inline Pad pad(const Taste& t, const Rocket& r, bool air) {
    Pad o; Mesh& m=o.mesh; const double R=r.width/2, L=r.length, D=std::max(L*.13,R*2.6), W=R*5+5, S=W*1.5; o.deck=D; o.reach=L*1.9+38; const Colour stone{.33,.32,.30,.2}, dark{.11,.11,.11,.2}, steel=t.tower; const auto from=[&](double sky, double dirt) { m.lit(sky,0,dirt,0); };
    // Ground: slabs with a skirt that goes down into uneven land.
    from(1,.5); const double A=o.reach*.52; m.turned({0,0,-9},{0,0,1},{{A*1.10,0},{A*1.02,9.0},{A,9.35},{0,9.35}},t.sides<12 ? t.sides : 64,stone,as(kStone));
    // The stand: two banks with a trench between them, a wedge that parts the flame, a table over it.
    for (int g:{-1,1}) { from(1,.55); const double y0=R*1.7+1, y1=W; const V a{-S,g*y0,.3}, b{S,g*y0,.3}, c{S*.80,g*y0,D*.86}, d{-S*.80,g*y0,D*.86}, e{-S*1.12,g*(y1+D*.8),.3}, f{S*1.12,g*(y1+D*.8),.3}, h{S*.80,g*y1,D*.86}, k{-S*.80,g*y1,D*.86};
        const auto q=[&](V a0, V b0, V c0, V d0, Colour s) { if (g>0) m.quad(a0,b0,c0,d0,s,as(kStone)); else m.quad(d0,c0,b0,a0,s,as(kStone)); }; from(.6,.9); q(a,b,c,d,dark*1.3); from(1,.45); q(f,e,k,h,stone); q(d,c,h,k,stone*1.1); q(b,f,h,c,stone*.95); q(e,a,d,k,stone*.95); }
    from(.35,.9); { const double y=R*1.7+1, w=R*2.6; m.quad({w*1.6,-y,.35},{w*1.6,y,.35},{0,y,D*.62},{0,-y,D*.62},dark,as(kStone)); m.quad({0,-y,D*.62},{0,y,D*.62},{-w*1.6,y,.35},{-w*1.6,-y,.35},dark,as(kStone)); }
    from(.8,.7); m.turned({0,0,D*.74},{0,0,1},{{R*1.35,D*.10},{R*1.35,D*.0},{R*3.1,0},{R*3.1,D*.14},{R*1.35,D*.14},{R*1.35,D*.0}},t.sides<12 ? t.sides : 40,steel*.9,as(kSteel)); for (int i=0;i<4;++i) { const double a=kPi/4+i*kPi/2; const V c{std::cos(a),std::sin(a),0}; m.block(c*(R*1.38)+V{0,0,D*.93},{R*.22,R*.16,D*.08},t.accent,as(kSteel),c,{-c.y,c.x,0},.05); }
    // The tower.
    const double H=D+L*1.04, base=R*1.6+2.2, ty=W*.62+base+R; o.tower=ty; from(1,.35);
    if (t.towerKind==0 || t.towerKind==1) { const int n=std::max(6,int(H/6.5)); const auto at=[&](int i, double h) { const double k=t.towerKind==1 ? 1.25-.80*h/H : 1, a=t.towerKind==1 ? 2*kPi*i/3+kPi/2 : kPi/4+i*kPi/2; return V{base*k*std::cos(a)*1.1,ty+base*k*std::sin(a)*1.1,h}; }; const int legs=t.towerKind==1 ? 3 : 4;
        for (int i=0;i<legs;++i) { for (int j=0;j<n;++j) { const double h0=H*j/n, h1=H*(j+1)/n; m.pipe(at(i,h0),at(i,h1),.28+base*.03,steel,as(kSteel),6); m.pipe(at(i,h1),at((i+1)%legs,h1),.14+base*.015,steel,as(kSteel),5); m.pipe(j&1 ? at(i,h0) : at((i+1)%legs,h0),j&1 ? at((i+1)%legs,h1) : at(i,h1),.11+base*.012,steel*.9,as(kSteel),5); } }
        for (int j=1;j<=n;++j) if (j%2==0 || j==n) { const double h=H*j/n, q=base*(t.towerKind==1 ? 1.25-.80*h/H : 1)*.74; m.block({0,ty,h},{q,q,.12},steel*.7,as(kSteel)); } m.block({0,ty,H*.5},{base*.24,base*.24,H*.5},{.34,.34,.33,.4},as(kSteel)); }
    else for (int g:{-1,1}) { const int n=26; const auto P=[&](double k) { const double a=k*kPi*.52; return V{g*base*1.15,ty+R*.6+(H*.36)*(std::cos(a)-1)*.62+base*.9,H*k*1.01}; }; for (int j=0;j<n;++j) { const double k0=double(j)/n, k1=double(j+1)/n, q=.32+base*.11*(1-k0*.75); m.pipe(P(k0),P(k1),q,steel,as(kSteel),10); if (g>0 && j%2==1) { const V a=P(k0); m.pipe(a,{-a.x,a.y,a.z},.16+base*.02,t.accent*.8,as(kSteel),6); } } }      // two horns that lean over it
    from(1,.2); if (t.towerKind<2) { m.block({0,ty-base*.5,H+1.1},{.9,base*1.7,.7},t.accent,as(kSteel)); m.pipe({0,ty,H},{0,ty,H+L*.13},.16,steel,as(kSteel),6); }
    { const std::size_t n=r.stages.size(); for (std::size_t i=0;i<n;++i) o.arms.push_back(D+r.stages[i].foot+r.stages[i].length*(i ? .55 : .86)); o.arms.push_back(D+r.top.foot+r.top.length*.25); }
    { Mesh& a=o.arm; const double len=ty-base*.95-R*1.06; a.lit(1,0,.3,0); for (int g:{-1,1}) { for (int h:{0,1}) a.pipe({g*.8,0,h*1.9},{g*.8,-len,h*1.9},.10,steel,as(kSteel),5); const int n=std::max(3,int(len/2.2)); for (int i=0;i<n;++i) { const double y0=-len*i/n, y1=-len*(i+1)/n; a.pipe({g*.8,y0,i&1 ? 1.9 : 0},{g*.8,y1,i&1 ? 0 : 1.9},.06,steel,as(kSteel),5); } } a.block({0,-len/2,-.06},{.85,len/2,.06},steel*.6,as(kSteel)); a.block({0,-len+.35,.95},{1.1,.45,1.1},t.accent,as(kSteel)); a.pipe({.5,0,-.35},{.5,-len+.2,-.3},.16,{.55,.55,.53,.3},as(kHull),8); }
    // What the wind and the lightning of a world with air ask for.
    if (air) for (int i=0;i<3;++i) { const double a=kPi/2+2*kPi*(i+.5)/3, q=A*.52; const V p{q*std::cos(a),q*std::sin(a),.3}; const double h=H*1.22; from(1,.2); m.turned(p,{0,0,1},{{.7+L*.006,0},{.5+L*.004,h*.35},{.28,h*.8},{.06,h},{0,h}},10,i%2 ? t.accent : Colour{.55,.55,.53,.35},as(kHull)); }
    // Tanks for the cold and the warm part of the fuel, pipes on low trestles, a bunker, lamps.
    const double ball=std::cbrt(r.width*r.width*L*.10); for (int i=0;i<4;++i) { const int g=i<2 ? 1 : -1; const V c{g*A*.60,(i%2 ? -1 : 1)*ball*1.35-A*.28,ball*1.35}; from(1,.18); if (dice(t.seed,950)<.6) { m.turned(c,{0,0,1},[&] { std::vector<std::array<double,2>> l; for (int j=0;j<=16;++j) { const double a=kPi*(j/16.-.5); l.push_back({ball*std::max(std::cos(a),0.),ball*std::sin(a)}); } return l; }(),36,i<2 ? t.hull : Colour{.66,.66,.64,.5},as(kHull)); for (int j=0;j<8;++j) { const double a=2*kPi*j/8; m.pipe({c.x+ball*.96*std::cos(a),c.y+ball*.96*std::sin(a),.3},{c.x+ball*.96*std::cos(a),c.y+ball*.96*std::sin(a),c.z+ball*.2},ball*.045,steel,as(kSteel),6); } }
            else m.turned({c.x,c.y,.3},{0,0,1},{{ball*.8,0},{ball*.8,ball*2.2},{ball*.55,ball*2.7},{0,ball*2.85}},32,i<2 ? t.hull : Colour{.66,.66,.64,.5},as(kHull)); }
    for (int g:{-1,1}) for (int i=0;i<3;++i) { const double y=-A*.28+(i-1)*.9; from(.8,.4); m.pipe({g*A*.60,y,1.6},{g*S*1.05,y*.4,1.6},.28,i==1 ? t.accent : Colour{.6,.6,.58,.4},as(kHull),8); }
    from(1,.4); m.dome({-A*.55,A*.62,0},ball*1.6,ball*.85,stone,as(kStone),t.sides<12 ? t.sides : 32,8); m.block({-A*.55,A*.62-ball*1.45,ball*.25},{ball*.45,ball*.35,ball*.30},dark,as(kGlass));
    for (int i=0;i<8;++i) { const double a=2*kPi*(i+.5)/8; const V p{A*.86*std::cos(a),A*.86*std::sin(a),.3}; const double h=9+L*.08; from(1,.2); m.pipe(p,p+V{0,0,h},.18,{.35,.35,.34,.4},as(kSteel),6); const V in=unit(V{-p.x,-p.y,0}); m.block(p+V{0,0,h},{.35,1.5,.6},{.3,.3,.3,.4},as(kSteel),in,{-in.y,in.x,0}); m.block(p+V{0,0,h}+in*.32,{.10,1.35,.45},{1.,.93,.80,1},as(kLamp),in,{-in.y,in.x,0}); }
    // The road the rocket came on: two rails out to the workshop.
    for (int g:{-1,1}) { from(1,.6); m.block({0,-(W+A)/2-D*.4,.42},{1.1,(A-W)/2-D*.1,.16},{.16,.16,.16,.5},as(kSteel),{1,0,0},{0,1,0}); m.points.reserve(m.points.size()); (void)g; }
    return o;
}

/// Radius `far` of a wing of cells.
inline void wing(Mesh& m, V at, V along, V across, double length, double half, const Colour& frame) { const V n=unit(cross(along,across)); m.quad(at-across*half,at+along*length-across*half,at+along*length+across*half,at+across*half,{.02,.03,.075,.9},as(kCells)); m.quad(at+across*half-n*.02,at+along*length+across*half-n*.02,at+along*length-across*half-n*.02,at-across*half-n*.02,frame*.5,as(kHull)); m.pipe(at-along*(length*.12),at+along*length,half*.04,frame,as(kSteel),6); }
/// One of a people's satellites, about `size` metres in the body, its aerial towards the planet (-z).
inline Mesh satellite(const Taste& t, int kind, double size) {
    Mesh m; m.lit(1,0,.02,0); const double s=size/2; const Colour gold{.62,.40,.12,.8};
    if (kind==0) { std::vector<std::array<double,2>> l; for (int j=0;j<=16;++j) { const double a=kPi*(j/16.-.5); l.push_back({s*std::max(std::cos(a),0.),s*std::sin(a)}); } m.turned({0,0,0},{0,0,1},l,40,t.hull,as(kHull)); m.turned({0,0,-s*.04},{0,0,1},{{s*1.0,0},{s*1.03,.0},{s*1.03,s*.08},{s*1.0,s*.08}},40,t.accent,as(kHull)); const int n=3+int(dice(t.seed,960)*4); for (int i=0;i<n;++i) { const double a=2*kPi*i/n; m.pipe({s*.6*std::cos(a),s*.6*std::sin(a),s*.75},{s*2.4*std::cos(a),s*2.4*std::sin(a),s*4.2},s*.02,{.7,.7,.7,.8},as(kSteel),5); } }      // the first one: a ball that sings
    else { const int sides=t.sides<12 ? t.sides : 12; m.turned({0,0,-s*1.2},{0,0,1},{{0,0},{s*.8,0},{s*.8,s*2.4},{0,s*2.4}},sides,gold,as(kFoil)); m.block({0,0,s*1.35},{s*.5,s*.5,s*.12},t.hull,as(kHull)); for (int g:{-1,1}) wing(m,{g*s*1.1,0,0},{double(g),0,0},{0,1,0},s*(kind==1 ? 4.5 : 3),s*(kind==1 ? .8 : 1.3),t.accent);
        std::vector<std::array<double,2>> l; const double q=s*(kind==1 ? .9 : 1.5); for (int i=0;i<=8;++i) { const double k=i/8.; l.push_back({q*k,-q*.32*k*k}); } m.turned({0,0,-s*1.45},{0,0,1},l,32,{.6,.6,.58,.5},as(kHull)); m.pipe({0,0,-s*1.2},{0,0,-s*1.45-q*.5},s*.05,t.second,as(kSteel),6); for (int i=0;i<3;++i) { const double a=2*kPi*i/3; m.pipe({q*.9*std::cos(a),q*.9*std::sin(a),-s*1.45-q*.26},{0,0,-s*1.45-q*.62},s*.025,{.5,.5,.5,.6},as(kSteel),5); } }
    return m;
}
/// A ship for the way between worlds: a cabin at its nose (+z), a spine with tanks, engines at -z. It never lands. long: metres.
inline Mesh ship(const Taste& t, double length, bool far) {
    Mesh m; m.lit(1,0,.05,0); const double R=length*.075; const auto cabin=[&](double z, double r, double h) { skin(m,{z,z+h,r,r,t.sides,5,kHull,{}},[&](double u, double q) { return painted(t,u,q-z,h,0,0); }); m.turned({0,0,z+h},{0,0,1},nose(t.nose==0 || t.nose==3 ? 1 : t.nose,r,r*1.3),t.sides,t.hull,as(kHull)); m.turned({0,0,z},{0,0,1},{{0,0},{r,0},{r,.01}},t.sides,t.second,as(kHull)); for (int j=0;j<10;++j) { const double a=2*kPi*j/10; m.turned(V{r*std::cos(a),r*std::sin(a),z+h*.72},{std::cos(a),std::sin(a),0},{{r*.12,0},{r*.12,r*.03},{0,r*.03}},14,{1,.86,.62,1},as(kLamp)); } };
    cabin(length*.62,R*1.25,length*.22); for (int i=0;i<4;++i) { const double a=kPi/4+i*kPi/2, q=R*.32; m.pipe({q*std::cos(a),q*std::sin(a),length*.12},{q*std::cos(a),q*std::sin(a),length*.62},R*.05,t.tower,as(kSteel),6); } for (int j=0;j<9;++j) m.turned({0,0,length*(.14+.054*j)},{0,0,1},{{R*.30,0},{R*.40,0},{R*.40,R*.05},{R*.30,R*.05}},16,t.tower,as(kSteel));
    const int tanks=t.bundle==7 ? 6 : 4; const double q=R*.62; for (int i=0;i<tanks;++i) { const double a=2*kPi*i/tanks; const V c{std::cos(a)*R*1.05,std::sin(a)*R*1.05,0}; for (int j=0;j<(far ? 3 : 2);++j) { const double h=length*(far ? .145 : .21), z=length*.13+j*(h+length*.012); m.turned(c+V{0,0,z},{0,0,1},{{0,0},{q*.6,q*.12},{q,q*.6},{q,h-q*.6},{q*.6,h-q*.12},{0,h}},24,(i+j)%2 ? t.hull : t.accent,as(j%2 ? kFoil : kHull)); } }
    for (int g:{-1,1}) { wing(m,{g*R*1.7,0,length*.56},{double(g),0,0},{0,0,1},length*.42,length*.055,t.accent); if (far) { m.lit(1,0,.05,0); m.quad({0,g*R*1.8,length*.20},{0,g*(R*1.8+length*.20),length*.20},{0,g*(R*1.8+length*.20),length*.42},{0,g*R*1.8,length*.42},{.60,.60,.60,.3},as(kHull)); m.quad({0,g*R*1.8,length*.42},{0,g*(R*1.8+length*.20),length*.42},{0,g*(R*1.8+length*.20),length*.20},{0,g*R*1.8,length*.20},{.60,.60,.60,.3},as(kHull)); } }
    for (int i=0;i<3;++i) { const double a=2*kPi*i/3; bell(m,{R*.62*std::cos(a),R*.62*std::sin(a),0},R*.45,true); } m.turned({0,0,length*.085},{0,0,1},{{0,0},{R*1.2,0},{R*1.05,length*.035},{0,length*.035}},24,t.second,as(kHull)); return m;
}
/// A station that turns once in a while to give its people weight: a wheel, a cross or a string of rooms. radius: metres.
inline Mesh station(const Taste& t, double radius) {
    Mesh m; m.lit(1,0,.03,0); const int kind=int(dice(t.seed,970)*3); const double r=radius*.085; const auto lamp=[&](V p, V n) { m.turned(p,n,{{r*.16,0},{r*.16,r*.04},{0,r*.04}},10,{1,.86,.62,1},as(kLamp)); };
    skin(m,{-radius*.32,radius*.32,r*1.5,r*1.5,t.sides,8,kHull,{}},[&](double u, double z) { return painted(t,u,z+radius*.32,radius*.64,0,0); }); for (int g:{-1,1}) { m.turned({0,0,g*radius*.32},{0,0,double(g)},{{r*1.5,0},{r*1.1,r*.6},{r*.7,r*.7},{r*.7,r*1.4},{0,r*1.4}},t.sides,t.second,as(kHull)); }
    if (kind==0) { const int n=72, k=16; const auto P=[&](double a, double b) { const double q=radius+r*1.25*std::cos(b); return V{q*std::cos(a),q*std::sin(a),r*1.25*std::sin(b)}; }; for (int i=0;i<n;++i) for (int j=0;j<k;++j) { const double a0=2*kPi*i/n, a1=2*kPi*(i+1)/n, b0=2*kPi*j/k, b1=2*kPi*(j+1)/k; const Colour c=i%12==0 ? t.accent : painted(t,double(i)/n,j,k,0,0); std::uint32_t q[4]; int h=0; for (const auto& [a,b]:{std::pair{a0,b0},{a1,b0},{a1,b1},{a0,b1}}) q[h++]=m.point(P(a,b),unit(V{std::cos(b)*std::cos(a),std::cos(b)*std::sin(a),std::sin(b)}),c,camp::Stuff(kHull),a*radius,b*r); m.face(q[0],q[1],q[2],q[3]); }
        for (int i=0;i<48;++i) { const double a=2*kPi*(i+.5)/48; for (int g:{-1,1}) lamp(P(a,g*.9),unit(V{std::cos(g*.9)*std::cos(a),std::cos(g*.9)*std::sin(a),std::sin(g*.9)})); } const int spokes=3+int(dice(t.seed,971)*4); for (int i=0;i<spokes;++i) { const double a=2*kPi*i/spokes; const V x{std::cos(a),std::sin(a),0}; m.turned(x*(r*1.3),x,{{r*.42,0},{r*.42,radius-r*2.4}},18,t.hull*.85,as(kHull)); } }
    else { const int n=kind==1 ? 4 : 3; for (int i=0;i<n;++i) { const double a=2*kPi*i/n; const V x{std::cos(a),std::sin(a),0}; m.pipe(x*(r*1.3),x*(radius*.8),r*.30,t.tower,as(kSteel),10); const V c=x*radius; m.turned(c-V{0,0,r*2.6},{0,0,1},{{0,0},{r*1.1,r*.25},{r*1.5,r},{r*1.5,r*4.2},{r*1.1,r*4.95},{0,r*5.2}},t.sides<12 ? t.sides : 28,i%2 ? t.second : t.hull,as(kHull)); for (int j=0;j<12;++j) { const double b=2*kPi*j/12; for (double z:{-r,0.,r}) lamp(c+V{r*1.5*std::cos(b),r*1.5*std::sin(b),z},{std::cos(b),std::sin(b),0}); } } }
    for (int g:{-1,1}) for (int h:{-1,1}) wing(m,{h*r*1.8,0,g*radius*.42},{double(h),0,0},{0,0,1},radius*.85,radius*.10,t.accent); m.pipe({0,0,-radius*.55},{0,0,radius*.55},r*.35,t.tower,as(kSteel),8); return m;
}
} // namespace genesis::world::rocket
