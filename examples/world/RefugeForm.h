#pragma once
// A refuge from the dawn that burns (Orthros, docs/alien-systems.md), counted from numbers: a dome of set lava whose inside has run out and left a hall, a gate
// of two leaves before it, a clock over the gate that says how long until the wall of the dawn is here, lamps along the way. Every form is ours. Refuge.h draws it.
#include "CampForm.h"

namespace genesis::world::refuge {
using camp::V; using camp::Mesh; using camp::Colour; using planet::kPi;

/// Beside the stuffs of CampForm.h. kInside is added for what stands in the hall: no sky falls on it, only its lamps and what comes through the gate.
enum Stuff : int { kPaint=0, kGlass=3, kLamp=4, kMetal=5, kRock=8, kClock=9, kFloor=10, kInside=16 };
inline constexpr double kLong=92, kGateY=3.4, kGateHalf=7.6, kGateHigh=8.0, kLeaf=.42;      // metres: the hall from its mouth to its end; the gate
inline constexpr double kLampStep=9, kLampFirst=8, kLampSide=2.6, kLampHigh=7.1; inline constexpr int kLamps=9;
inline constexpr double kShuts=600;                 // seconds before the wall is here the leaves begin to close
inline constexpr double kMoves=24;                  // seconds they take

inline double mild(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double rough(V p, double size, unsigned seed) {      // -1..1
    p=p*(1/size); const double fx=std::floor(p.x), fy=std::floor(p.y), fz=std::floor(p.z), x=p.x-fx, y=p.y-fy, z=p.z-fz; const auto s=[](double t) { return t*t*(3-2*t); };
    const auto h=[&](int i, int j, int k) { std::uint32_t q=std::uint32_t(int(fx)+i)*0x8da6b343u^std::uint32_t(int(fy)+j)*0xd8163841u^std::uint32_t(int(fz)+k)*0xcb1ab31fu^seed*0x9e3779b9u; q^=q>>15; q*=0x85ebca77u; q^=q>>13; q*=0xc2b2ae3du; q^=q>>16; return q/2147483647.5-1; };
    const auto l=[](double a, double b, double t) { return a+(b-a)*t; }; const double u=s(x), v=s(y), w=s(z);
    return l(l(l(h(0,0,0),h(1,0,0),u),l(h(0,1,0),h(1,1,0),u),v),l(l(h(0,0,1),h(1,0,1),u),l(h(0,1,1),h(1,1,1),u),v),w);
}
/// Half the width and the height of the hall so far from its mouth: it swells in the middle.
inline double wide(double y) { return 8.2+4.0*mild(18,40,y)*(1-mild(66,88,y))-1.2*mild(74,kLong,y); }
inline double high(double y) { return 8.6+1.7*mild(18,40,y)*(1-mild(66,88,y))-1.5*mild(74,kLong,y); }
/// The rock of the hall over the floor; a: 0 at the right foot, pi at the left one.
inline V vault(double y, double a) {
    const double c=std::cos(a), s=std::sin(a), w=wide(y), h=high(y); V p{w*c*(1-.10*s),y,h*std::pow(std::max(s,0.),.82)}; const double in=mild(0,4,y), k=in*(.55*rough(p,5,3)+.28*rough(p,1.9,4)+.12*rough(p,.7,5));
    // Shelves along the walls: marks of how high the lava once stood.
    const double shelf=in*(.55*std::exp(-std::pow((p.z-1.5)/.35,2))+.38*std::exp(-std::pow((p.z-3.6)/.28,2)))*(c>0 ? 1 : -1); return {p.x-c*k-shelf,p.y,std::max(p.z-s*k*.8,0.)};
}
/// Its back: a dome of slabs, steep in front.
inline V back(double y, double a) {
    const double c=std::cos(a), s=std::sin(a), k=mild(-16,18,y)*(1-.75*mild(66,126,y)), end=std::sqrt(std::max(1-std::pow(mild(70,132,y),2),0.)); const V p{(23+17*k)*end*c,y,(12.6+6*k)*end*std::pow(std::max(s,0.),.8)-1.6};
    const double n=2.6*rough(p,13,11)+1.5*std::fabs(rough(p,6,12))+.7*rough(p,2.6,13)+.3*rough(p,1.1,14); return {p.x+c*n*end,p.y+(y<1 ? 0 : .5*rough(p,5,15)),p.z+s*n*end};
}
inline constexpr Colour kBasalt{.050,.046,.043,.15}, kIron{.16,.15,.145,.5}, kWarn{.60,.26,.04,.4}, kDark{.035,.036,.038,.4}, kCanvas{.30,.24,.17,.1}, kGlow{1,.74,.42,1}, kRed{1,.10,.03,1};

/// A net of points with normals of their own shape.
template<class F> void net(Mesh& m, int nu, int nv, Colour k, int stuff, F at) {
    std::vector<V> p(std::size_t((nu+1)*(nv+1))); const auto q=[&](int i, int j) -> V& { return p[std::size_t(j*(nu+1)+i)]; };
    for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) q(i,j)=at(double(i)/nu,double(j)/nv); const auto first=std::uint32_t(m.points.size());
    for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) { const V n=camp::cross(q(std::min(i+1,nu),j)-q(std::max(i-1,0),j),q(i,std::min(j+1,nv))-q(i,std::max(j-1,0))); m.point(q(i,j),camp::dot(n,n)>1e-14 ? camp::unit(n) : V{0,0,1},k,camp::Stuff(stuff),i,j); }
    for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) { const auto a=first+std::uint32_t(j*(nu+1)+i); m.face(a,a+1,a+std::uint32_t(nu)+2,a+std::uint32_t(nu)+1); }
}
inline camp::Stuff in(int s) { return camp::Stuff(s+kInside); }

inline Mesh rock() {
    Mesh m; net(m,96,150,kBasalt,kRock,[](double u, double v) { return back(132*v,kPi*u); });
    // The front: from the mouth of the hall out to the edge of the dome, broken slabs that lean out a little.
    net(m,110,26,kBasalt,kRock,[](double u, double v) { const V a=vault(0,kPi*(1-u)), b=back(0,kPi*(1-u)); V p=a+(b-a)*v; const double k=std::sin(kPi*v); p.y-=k*(1.6+1.7*rough(p,4.5,21)+.8*rough(p,1.8,22)+.3*rough(p,.8,23)); return p; });
    net(m,84,170,kBasalt,kRock+kInside,[](double u, double v) { return vault(kLong*v,kPi*(1-u)); });
    net(m,40,12,kBasalt,kRock+kInside,[](double u, double v) { V p=vault(kLong,kPi*u); const double k=1-v; return V{p.x*k,p.y+2.2*std::sin(kPi*.5*v)+.8*v*rough(p*k,2.4,31),p.z*k}; });
    return m;
}
inline Mesh works() {
    Mesh m; const auto box=[&](V at, V half, Colour k, int s, double cut=.02) { m.block(at,half,k,camp::Stuff(s),{1,0,0},{0,1,0},cut); };
    // Floor: plates laid on the lava, a way outside with lamps on both sides.
    net(m,1,46,kDark,kFloor+kInside,[](double u, double v) { const double y=1+(kLong-1)*v; return V{(2*u-1)*(wide(y)+.4),y,.12}; });
    net(m,1,2,kDark,kFloor,[](double u, double v) { return V{(2*u-1)*8.2,-3+4*v,.11}; });
    net(m,4,36,Colour{.075,.066,.058,.2},kFloor,[](double u, double v) { const double y=-3-50*v; return V{(2*u-1)*4.4,y,.10}; });
    for (int i=0;i<7;++i) for (int g=-1;g<=1;g+=2) { const double y=-6-i*7.5, x=g*(5.4+.25*i); m.pipe({x,y,-.4},{x,y,1.15},.075,kIron,camp::kMetal,10); m.turned({x,y,1.15},{0,0,1},{{0,0},{.13,0},{.15,.04},{.15,.24},{0,.24}},12,kGlow,camp::kLamp); m.turned({x,y,1.39},{0,0,1},{{0,0},{.19,0},{.12,.09},{0,.10}},12,kIron,camp::kMetal); }
    // The frame of the gate: a round arch of ribs, bolts between them.
    for (const double y:{.9,1.9,5.0}) { const int n=26; for (int i=0;i<n;++i) { const double a=kPi*i/n, b=kPi*(i+1)/n; const auto P=[&](double t) { return V{(kGateHalf+.55)*std::cos(t),y,(kGateHigh+.45)*std::pow(std::max(std::sin(t),0.),.82)}; }; const V p=P(a), q=P(b), d=camp::unit(q-p); m.block((p+q)*.5,{std::sqrt(camp::dot(q-p,q-p))*.5+.03,.34,.42},kIron,camp::Stuff(kMetal),d,{0,1,0},.05); } }
    for (int i=1;i<12;++i) { const double a=kPi*i/12; m.turned({(kGateHalf+.55)*std::cos(a),.5,(kGateHigh+.45)*std::pow(std::sin(a),.82)},{0,-1,0},{{0,.0},{.13,0},{.13,.10},{0,.10}},6,kWarn,camp::kMetal); }
    box({0,kGateY,.03},{kGateHalf+.6,.75,.06},kIron,kMetal);
    // The clock over the gate: a dark board on two arms, a hood over it.
    box({0,-1.95,10.35},{4.6,.16,1.05},kDark,kPaint,.05); m.quad({-4.3,-2.13,9.5},{4.3,-2.13,9.5},{4.3,-2.13,11.2},{-4.3,-2.13,11.2},{1,.32,.06,1},camp::Stuff(kClock)); box({0,-2.45,11.52},{4.9,.62,.06},kIron,kMetal);
    for (int g=-1;g<=1;g+=2) m.pipe({g*3.6,-1.9,10.4},{g*3.6,1.4,10.0},.12,kIron,camp::kMetal,10);
    // In the hall: lamps under the vault, two pipes along the wall, bunks and lockers on the right, tanks on the left, a table, the clock again at the end.
    for (int i=0;i<kLamps;++i) for (int g=-1;g<=1;g+=2) { const double y=kLampFirst+i*kLampStep; box({g*kLampSide,y,kLampHigh},{.16,.75,.05},kGlow,kLamp+kInside); box({g*kLampSide,y,kLampHigh+.10},{.24,.85,.05},kIron,kMetal+kInside); m.pipe({g*kLampSide,y,kLampHigh+.1},{g*kLampSide,y,high(y)+.3},.025,kIron,in(kMetal),6); }
    for (int k=0;k<2;++k) for (int i=0;i<18;++i) { const double a=6+i*4.7, b=a+4.7; m.pipe({-wide(a)+1.0+k*.05,a,4.7+k*.42},{-wide(b)+1.0+k*.05,b,4.7+k*.42},.13,k ? kWarn : kIron,in(kMetal),10); m.turned({-wide(a)+1.0+k*.05,a-.08,4.7+k*.42},{0,1,0},{{0,0},{.19,0},{.19,.16},{0,.16}},10,kIron,in(kMetal)); }
    for (int i=0;i<9;++i) { const double y=27+i*2.75, x=wide(y)-2.35; for (int h=0;h<2;++h) { box({x,y,.55+h*1.35},{.95,1.05,.05},kIron,kMetal+kInside); box({x,y,.68+h*1.35},{.90,1.0,.08},kCanvas,kPaint+kInside,.06); box({x,y-.78,.80+h*1.35},{.55,.17,.06},{.42,.38,.32,.1},kPaint+kInside,.05); } for (int c=0;c<4;++c) box({x+(c&1 ? .9 : -.9),y+(c&2 ? 1.02 : -1.02),1.25},{.035,.035,1.25},kIron,kMetal+kInside,.005); }
    for (int i=0;i<5;++i) { const double y=30+i*4.6, x=-wide(y)+2.7; m.turned({x,y,.1},{0,0,1},{{0,0},{1.25,0},{1.3,.12},{1.3,2.7},{1.1,3.05},{.35,3.2},{0,3.2}},28,i==2 ? kWarn : Colour{.24,.27,.27,.35},in(kPaint)); m.pipe({x,y,3.2},{-wide(y)+1.0,y,4.7},.07,kIron,in(kMetal),8); }
    for (int i=0;i<3;++i) { const double y=33+i*6.5; box({-.6,y,.82},{.75,2.2,.05},{.30,.27,.23,.3},kPaint+kInside); for (int g=-1;g<=1;g+=2) { box({-.6,y+g*1.7,.42},{.6,.05,.38},kIron,kMetal+kInside); box({-.6+g*1.25,y,.47},{.22,2.0,.04},kIron,kPaint+kInside); for (int c=-1;c<=1;c+=2) box({-.6+g*1.25,y+c*1.6,.23},{.18,.04,.22},kIron,kMetal+kInside); } }
    for (int i=0;i<14;++i) { const double r=rough({i*3.7,1.5,2.5},1,41), y=58+(i%5)*2.1+.5*r, x=(i<7 ? 1 : -1)*(wide(y)-2.0-(i%2)*1.25), h=.45+.12*r; box({x,y,.08+h},{.55,.62,h},i%3 ? Colour{.20,.19,.16,.25} : kWarn,kPaint+kInside,.05); if (i%4==1) box({x+.05,y+.04,.08+3*h},{.5,.5,h},{.22,.23,.21,.25},kPaint+kInside,.05); }
    box({0,84.2,4.6},{3.3,.14,.80},kDark,kPaint+kInside,.05); m.quad({-3.05,84.04,3.97},{3.05,84.04,3.97},{3.05,84.04,5.22},{-3.05,84.04,5.22},{1,.32,.06,1},in(kClock)); for (int g=-1;g<=1;g+=2) box({g*2.6,84.3,2.0},{.08,.08,2.0},kIron,kMetal+kInside,.01);
    return m;
}
/// One leaf, the right one, closed: from the middle to its post. Refuge.h mirrors it and draws it aside into the rock.
inline Mesh leaf(double g) {
    Mesh m; const auto top=[](double x) { return kGateHigh*std::pow(std::max(1-std::pow(x/kGateHalf,2),0.),.41)+.12; }; const int n=9; const double w=kGateHalf/n;
    for (int i=0;i<n;++i) { const double x=(i+.5)*w, h=std::max(top((i+1)*w),.7), t=(h-.1)*.5; m.block({g*x,kGateY,.1+t},{w*.5-.012,kLeaf*.5,t},kIron,camp::Stuff(kPaint),{1,0,0},{0,1,0},.05);
        for (int side=-1;side<=1;side+=2) if (i%2==0) m.block({g*x,kGateY+side*(kLeaf*.5+.10),.1+t*.98},{.13,.12,t*.93},{.11,.105,.10,.5},camp::Stuff(kMetal),{1,0,0},{0,1,0},.03); }
    for (const double z:{1.1,3.4,5.7}) { double x=kGateHalf; while (x>1 && top(x)<z+.4) x-=.1; for (int side=-1;side<=1;side+=2) m.block({g*x*.5,kGateY+side*(kLeaf*.5+.20),z},{x*.5-.05,.09,.20},z>3 && z<4 ? kWarn : Colour{.13,.125,.12,.5},camp::Stuff(kMetal),{1,0,0},{0,1,0},.03); }
    m.block({g*.10,kGateY,3.7},{.10,kLeaf*.5+.24,3.55},kIron,camp::Stuff(kMetal),{1,0,0},{0,1,0},.03);
    return m;
}
/// How far the leaves stand open, 0..1. wait: seconds until the wall is here, below zero: it has passed so long ago; day: is the star, or its glow, over the land.
inline double open(double wait, bool day) { if (day || wait<0) return 0; return mild(0,1,(wait-kShuts)/kMoves+1); }
/// Is a place, metres from the middle of the mouth, inside rock or a closed gate?
inline bool solid(V p, double opened) {
    if (p.z<-1.5 || p.y<-3 || p.y>134) return false; const auto within=[](double x, double z, double w, double h, double e) { return std::fabs(x)<w && z<h*std::pow(std::max(1-std::pow(x/w,2),0.),e); };
    const bool hall=p.y<kLong && within(p.x,p.z,wide(p.y)-.7,high(p.y)-.5,.41); if (hall) return std::fabs(p.y-kGateY)<.6 && std::fabs(p.x)+1e-3>kGateHalf*opened;
    const double k=mild(-16,18,p.y)*(1-.75*mild(66,126,p.y)), end=std::sqrt(std::max(1-std::pow(mild(70,132,p.y),2),0.)); return end>.05 && p.y>-2 && within(p.x,p.z,(24+17*k)*end,(12+6*k)*end,.4);
}
} // namespace genesis::world::refuge
