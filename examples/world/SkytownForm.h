#pragma once
// Verenitsa, the city that hangs in the clouds of Eola, counted from numbers (docs/eola.md): seven lifting hulls in an arc, terraces under each, houses, bridges,
// moorings, airboats. The same plan as tools/eola/city.py. No model is loaded; name, shape and colours are our own. Skytown.h draws it.
#include "CampForm.h"
#include <random>

namespace genesis::world::skytown {
using camp::V; using camp::Mesh; using camp::Colour;

/// Metres: x along the arc, y across it, z up; zero is the height where the air has 1.3 bar.
struct Hull { double x, y, z, r, half; int decks; };
inline constexpr int kHulls=7, kGores=28;
inline constexpr Hull kPlan[kHulls]={{-1130,250,-46,95,44,2},{-830,118,-22,130,58,3},{-452,30,4,170,74,3},{0,0,30,210,92,4},{452,30,8,170,74,3},{830,118,-26,130,58,3},{1130,250,-40,95,44,2}};
/// What the shader draws: the number goes into the w of the normal.
enum Stuff : std::uint8_t { kSkin, kRib, kWood, kWall, kRoof, kLeaf, kLamp, kSail, kStuffs };
/// Colours are all here, linear.
inline constexpr Colour kGreen{.15,.29,.25,.5}, kPale{.21,.36,.30,.45}, kCopper{.33,.17,.08,.6}, kIron{.10,.075,.05,.5}, kPlank{.20,.115,.06,.3}, kPlaster{.44,.33,.23,.15}, kSlate{.13,.15,.17,.2}, kTile{.11,.22,.21,.5}, kFoliage{.045,.10,.025,.1}, kLight{1,.56,.20,1}, kCloth{.50,.30,.12,.1};

struct Deck { double z, wide, inner; };
inline constexpr Deck deck(const Hull& h, int k) { const double w=h.r*(.86-.17*k); return {h.z-h.half*.62-26-k*21,w,w-h.r*.30}; }
inline constexpr double kPi=planet::kPi, kDeckThick=5.5, kHouseTall=20;

/// The skin: t round it 0..1, u from the lower pole 0 to the upper 1. The cloth swells between the ribs.
inline V skin(const Hull& h, double t, double u) {
    const double p=kPi*u, s=std::sin(p), swell=1+.030*std::pow(std::fabs(std::sin(kPi*t*kGores)),.7)*s, r=h.r*std::pow(std::max(s,0.),.82)*swell;
    return {h.x+r*std::cos(2*kPi*t),h.y+r*std::sin(2*kPi*t),h.z-h.half*(u<.5 ? .80 : 1.08)*std::cos(p)};
}
class Luck { std::uint32_t s_; public: explicit Luck(std::uint32_t s) : s_(s*2654435761u+1) {} double operator()(double a=0, double b=1) { s_^=s_<<13; s_^=s_>>17; s_^=s_<<5; return a+(b-a)*double(s_>>8)/16777216.; } };
inline camp::Stuff as(Stuff s) { return camp::Stuff(s); }
inline V polar(const Hull& h, double t, double r, double z) { return {h.x+r*std::cos(t),h.y+r*std::sin(t),z}; }

/// A flat box that stands at `at`, `deep` along the way out from the middle: five sides, the wall's uv in metres for its windows; u<0: no windows there.
inline void house(Mesh& m, V at, double t, double deep, double wide, double tall, Colour c) {
    const V a{std::cos(t),std::sin(t),0}, o{-std::sin(t),std::cos(t),0}; const auto P=[&](double x, double y, double z) { return at+a*(x*deep/2)+o*(y*wide/2)+V{0,0,z}; };
    m.quad(P(1,-1,0),P(1,1,0),P(1,1,tall),P(1,-1,tall),c,as(kWall)); m.quad(P(-1,1,0),P(-1,-1,0),P(-1,-1,tall),P(-1,1,tall),c,as(kWall)); m.quad(P(1,1,0),P(-1,1,0),P(-1,1,tall),P(1,1,tall),c,as(kWall)); m.quad(P(-1,-1,0),P(1,-1,0),P(1,-1,tall),P(-1,-1,tall),c,as(kWall)); m.quad(P(-1,-1,tall),P(1,-1,tall),P(1,1,tall),P(-1,1,tall),kTile,as(kRoof));
}
/// A roof like an upturned boat.
inline void boatRoof(Mesh& m, V at, double t, double deep, double wide, double z) {
    const V a{std::cos(t),std::sin(t),0}, o{-std::sin(t),std::cos(t),0}; V last[2]; const int n=8;
    for (int i=0;i<=n;++i) { const double x=-1+2.*i/n, h=3.4*std::sqrt(std::max(0.,1-x*x)); const V p=at+a*(x*(deep/2+.8))+V{0,0,z+h}; const V q[2]{p-o*(wide*.49),p+o*(wide*.49)}; if (i) { m.quad(q[0],q[1],last[1],last[0],kTile,as(kRoof)); const V b0{last[0].x,last[0].y,at.z+z}, c0{q[0].x,q[0].y,at.z+z}, b1{last[1].x,last[1].y,at.z+z}, c1{q[1].x,q[1].y,at.z+z}; m.quad(b0,c0,q[0],last[0],kSlate,as(kRoof)); m.quad(c1,b1,last[1],q[1],kSlate,as(kRoof)); } last[0]=q[0]; last[1]=q[1]; }
}
inline void crown(Mesh& m, V at, double r, Luck& luck, int leaves) {
    for (int i=0;i<leaves;++i) { const double t=luck(0,2*kPi), z=luck(-1,1), s=std::sqrt(1-z*z), q=r*std::cbrt(luck(.15,1)); const V p=at+V{std::cos(t)*s*q,std::sin(t)*s*q,z*q*.8}, d{luck(-1,1),luck(-1,1),luck(-1,1)}, a=camp::unit(d)*(r*.17), b=camp::unit(camp::cross(d,{luck(-1,1),luck(-1,1),1}))*(r*.11);
        const V n=camp::unit(p-at); const auto k=m.point(p-a,n,kFoliage,as(kLeaf),0,0); m.point(p+b,n,kFoliage,as(kLeaf),1,0); m.point(p+a,n,kFoliage,as(kLeaf),1,1); m.point(p-b,n,kFoliage,as(kLeaf),0,1); m.face(k,k+1,k+2,k+3); }
}
/// A round floor with its rim; the shader lays its planks along uv.
inline void floor_(Mesh& m, const Hull& h, const Deck& d, int sides) {
    m.turned({h.x,h.y,d.z},{0,0,1},{{d.inner,-kDeckThick},{d.inner+3,-kDeckThick},{d.wide-5,-kDeckThick},{d.wide+.8,-2.6},{d.wide+.8,.2},{d.wide,0},{d.inner,0},{d.inner,-kDeckThick}},sides,kPlank,as(kWood));
}

/// One hull with all that hangs under it. fine: rails, beams, trees and lamps too, for those who come near.
inline Mesh hull(int number, bool fine) {
    const Hull& h=kPlan[number]; Mesh m; Luck luck(std::uint32_t(number+7)); const int side=fine ? 6 : 3, up=fine ? 40 : 20;
    for (int g=0;g<kGores;++g) { const Colour c=g%7==number ? kCopper : (g*5+number)%3==0 ? kPale : kGreen; std::uint32_t first=0;
        for (int j=0;j<=up;++j) for (int i=0;i<=side;++i) { const double t=(g+double(i)/side)/kGores, u=std::clamp(double(j)/up,.004,.996), e=1e-3; const V n=camp::unit(camp::cross(skin(h,t+e/4,u)-skin(h,t-e/4,u),skin(h,t,std::min(u+e,1.))-skin(h,t,std::max(u-e,0.)))); const auto k=m.point(skin(h,t,u),n,c,as(kSkin),t*kGores,u*up/4.); if (!i && !j) first=k; }
        for (int j=0;j<up;++j) for (int i=0;i<side;++i) { const auto k=first+std::uint32_t(j*(side+1)+i); m.face(k,k+1,k+std::uint32_t(side)+2,k+std::uint32_t(side)+1); }
        for (int j=2;j<up-2;j+=fine ? 1 : 2) m.pipe(skin(h,double(g)/kGores,double(j)/up),skin(h,double(g)/kGores,double(j+(fine ? 1 : 2))/up),.9,kIron,as(kRib),fine ? 5 : 3); }
    for (const double u:{.30,.5,.68}) { const int n=kGores*(fine ? 4 : 2); for (int i=0;i<n;++i) m.pipe(skin(h,double(i)/n,u),skin(h,double(i+1)/n,u),u==.5 ? 1.8 : .8,kIron,as(kRib),fine ? 5 : 3); }
    const double top=skin(h,0,1).z; m.turned({h.x,h.y,top-1},{0,0,1},{{h.r*.12,0},{h.r*.12,5},{h.r*.09,9},{0,13}},24,kTile,as(kRoof)); m.pipe({h.x,h.y,top+10},{h.x,h.y,top+10+h.r*.22},.7,kIron,as(kRib),5);
    for (int k=0;k<h.decks;++k) {
        const Deck d=deck(h,k); floor_(m,h,d,fine ? 120 : 60);
        for (int i=0;i<kGores;++i) { const double t=2*kPi*(i+.5)/kGores; const V low=polar(h,t,d.wide-1.2,d.z); V high=skin(h,(i+.5)/kGores,.5); if (k) { const Deck e=deck(h,k-1); high=polar(h,t,e.wide-6,e.z-kDeckThick); } m.pipe(low,high,.35,kIron,as(kRib),fine ? 6 : 3); }
        double turn=0; const double back=d.inner+2;      // houses with their backs to the middle; the street runs between them and the rail
        while (turn<2*kPi-.02) {
            const double w=luck(9,17), step=w/(back+8), t=turn+step/2; turn+=step+(luck()<.22 ? luck(5,10)/back : 0); if (turn>2*kPi+.02) break;
            const double deep=luck(9,std::min(15.,std::max(10.,(d.wide-d.inner)*.42))); const int floors=1+int(luck(0,k ? 2.6 : 3.2)); const double tall=std::min(floors*3.6+.6,14.); const V at=polar(h,t,back+deep/2+2,d.z); const Colour c=luck()<.68 ? kPlaster : kSlate; const bool boat=luck()<.55;
            house(m,at,t,deep,w*.93,tall,c); if (boat) boatRoof(m,at,t,deep,w,tall); else if (fine) for (int i=0;i<3;++i) crown(m,at+V{luck(-3,3),luck(-3,3),tall+1.1},1.5,luck,60);
        }
        if (!fine) continue;
        for (int i=0;i<120;++i) { const double t=2*kPi*i/120, w=2*kPi*(i+1)/120; const V a=polar(h,t,d.wide,d.z), b=polar(h,w,d.wide,d.z); m.pipe(a,a+V{0,0,1.2},.07,kIron,as(kRib),4); m.pipe(a+V{0,0,1.2},b+V{0,0,1.2},.09,kPlank,as(kWood),5); m.pipe(a+V{0,0,.65},b+V{0,0,.65},.03,kIron,as(kRib),3); m.pipe(a+V{0,0,.3},b+V{0,0,.3},.03,kIron,as(kRib),3);
            if (i%5==0) { m.pipe(a,a+V{0,0,4.2},.10,kIron,as(kRib),5); m.turned(a+V{0,0,4.4},{0,0,1},{{0,-.38},{.33,-.19},{.38,0},{.33,.19},{0,.38}},7,kLight,as(kLamp)); } }
        for (int i=0;i<56;++i) { const double t=2*kPi*i/56; m.pipe(polar(h,t,d.inner+3,d.z-6.2),polar(h,t,d.wide-6,d.z-6.2),.6,kIron,as(kRib),4); if (i%4==0) m.turned(polar(h,t,(d.wide+d.inner)/2,d.z-7),{0,0,1},{{0,-.4},{.4,0},{0,.4}},6,kLight,as(kLamp)); }
        for (int i=0;i<int(d.wide*.28);++i) { const double t=luck(0,2*kPi), tall=luck(2.5,4.5); const V at=polar(h,t,d.wide-luck(3,5),d.z); m.block(at+V{0,0,.4},{1.1,1.1,.4},kPlaster,as(kWood),{std::cos(t),std::sin(t),0},{-std::sin(t),std::cos(t),0}); m.pipe(at,at+V{0,0,tall},.13,kPlank,as(kWood),5); crown(m,at+V{0,0,tall+.6},luck(1.4,2.2),luck,220); }
    }
    const Deck d=deck(h,h.decks-1); const double z=d.z-kDeckThick-.5; const V a{h.x-d.wide*.9,h.y,z}, b{h.x+d.wide*.9,h.y,z}, c{h.x+d.wide*.35,h.y,z-h.r*.52};      // a sail turns the string into the wind
    const auto k=m.point(a,{0,-1,0},kCloth,as(kSail),0,0); m.point(c,{0,-1,0},kCloth,as(kSail),d.wide,h.r*.5); m.point(b,{0,-1,0},kCloth,as(kSail),d.wide*1.8,0); m.index.insert(m.index.end(),{k,k+1,k+2}); m.pipe(a,c,.8,kIron,as(kRib),5); m.pipe(b,c,.8,kIron,as(kRib),5);
    if (!number || number==kHulls-1) for (int i=0;i<5;++i) {      // moorings: a fan of long tongues
        const Deck e=deck(h,0); const double t=(number ? 0 : kPi)+(i-2)*.36, l=74-9*std::abs(i-2); const V X{std::cos(t),std::sin(t),0}, Y{-std::sin(t),std::cos(t),0}, at=polar(h,t,e.wide+l/2,e.z-.25); m.block(at,{l/2,3.5,.25},kPlank,as(kWood),X,Y); m.pipe(at+X*(l/2),polar(h,t,e.wide,e.z-26),.5,kIron,as(kRib),5);
        for (int q=0;q<8;++q) for (const double o:{-3.3,3.3}) { const V p=polar(h,t,e.wide+l*(q+.5)/8,e.z)+Y*o; m.pipe(p,p+V{0,0,1.6},.12,kIron,as(kRib),5); } }
    return m;
}

/// A bridge between hull n and the next: where it is, t from 0 to 1. It hangs 5 % of its length.
struct Bridge { V a, b, side; double length; V at(double t, double up=0) const { return a+(b-a)*t+V{0,0,up-4*t*(1-t)*length*.05}; } };
inline Bridge bridge(int n) { const Hull &p=kPlan[n], &q=kPlan[n+1]; const Deck d=deck(p,0), e=deck(q,0); const V w=camp::unit({q.x-p.x,q.y-p.y,0}); Bridge b; b.a=V{p.x,p.y,d.z}+w*d.wide; b.b=V{q.x,q.y,e.z}-w*e.wide; b.side={-w.y,w.x,0}; b.length=std::sqrt(camp::dot(b.b-b.a,b.b-b.a)); return b; }
inline constexpr double kBridgeHalf=3;
/// An airboat, its nose along x: a slim bag, an open keel, a tail like that of a ray.
inline void boat(Mesh& m, V at, double turn, double l) {
    const double c=std::cos(turn), s=std::sin(turn); const auto P=[&](double a, double o, double u) { return at+V{a*c-o*s,a*s+o*c,u}; }; std::vector<std::array<double,2>> line; for (int i=0;i<=20;++i) line.push_back({std::pow(std::sin(kPi*i/20),.7)*l*.13,(i/20.-.5)*l}); m.turned(at,{c,s,0},line,20,kCloth,as(kSail));
    m.block(P(0,0,-l*.22),{l*.27,l*.035,l*.022},kPlank,as(kWood),{c,s,0},{-s,c,0}); for (int i=-3;i<4;++i) m.pipe(P(i*l*.07,0,-l*.2),P(i*l*.07,0,-l*.1),.12,kIron,as(kRib),4);
    for (const double o:{-1.,1.}) m.quad(P(-l*.36,0,0),P(-l*.62,o*l*.22,l*.05),P(-l*.60,o*l*.10,l*.02),P(-l*.50,0,0),kCloth,as(kSail));
}
inline Mesh links() {
    Mesh m; for (int n=0;n+1<kHulls;++n) { const Bridge b=bridge(n); const int c=std::max(8,int(b.length/4)); const auto high=[](double u) { return 1.3+15*(2*u-1)*(2*u-1); };
        for (int i=0;i<c;++i) { const double t=double(i)/c, w=double(i+1)/c; m.quad(b.at(t)-b.side*kBridgeHalf,b.at(w)-b.side*kBridgeHalf,b.at(w)+b.side*kBridgeHalf,b.at(t)+b.side*kBridgeHalf,kPlank,as(kWood)); m.quad(b.at(t,-.3)+b.side*kBridgeHalf,b.at(w,-.3)+b.side*kBridgeHalf,b.at(w,-.3)-b.side*kBridgeHalf,b.at(t,-.3)-b.side*kBridgeHalf,kPlank,as(kWood));
            for (const double o:{-kBridgeHalf,kBridgeHalf}) { const V s=b.side*o; m.pipe(b.at(t,high(t))+s,b.at(w,high(w))+s,.22,kIron,as(kRib),5); m.pipe(b.at(t)+s,b.at(t,high(t))+s,.06,kIron,as(kRib),4); m.pipe(b.at(t,1.15)+s,b.at(w,1.15)+s,.07,kPlank,as(kWood),4); if (i%4==0) m.turned(b.at(t,2.6)+s,{0,0,1},{{0,-.3},{.3,0},{0,.3}},6,kLight,as(kLamp)); } } }
    const double boats[][5]{{-1330,-40,-70,.5,46},{-760,-420,-60,.25,38},{-1390,330,-96,3.0,40},{-120,-520,-130,-.2,30},{360,-330,-40,2.7,34},{1390,260,-90,.1,44},{700,-700,60,2.9,42},{-240,-330,150,.4,26}}; for (const auto& b:boats) boat(m,{b[0],b[1],b[2]},b[3],b[4]); return m;
}

/// Metres from a place to the nearest thing one cannot pass: below zero inside. Never more than the true way (houses count as one ring), so the camera may trust it.
inline double solid(V p) {
    double best=1e9;
    for (const auto& h:kPlan) {
        const double x=p.x-h.x, y=p.y-h.y, r=std::hypot(x,y), z=p.z-h.z; if (std::hypot(r,z)>h.r*2.2+best) continue;
        const double half=h.half*(z<0 ? .80 : 1.08)+1, wide=h.r*1.04, k0=std::hypot(r/wide,z/half), k1=std::hypot(r/(wide*wide),z/(half*half)); best=std::min(best,k1>1e-9 ? std::max(k0*(k0-1)/k1*.5,std::hypot(std::max(r-wide,0.),std::max(std::fabs(z)-half,0.))) : -half);
        for (int k=0;k<h.decks;++k) { const Deck d=deck(h,k); const auto ring=[&](double in, double out, double low, double high) { const double a=std::max(in-r,r-out), b=std::max(low-p.z,p.z-high); return std::max(a,b)<0 ? std::max(a,b) : std::hypot(std::max(a,0.),std::max(b,0.)); }; best=std::min({best,ring(d.inner,d.wide+.8,d.z-kDeckThick,d.z)}); if (ring(d.inner,d.inner+20,d.z,d.z+18)<best) {
            // Houses: the same dice as in hull() would be needed; the ring they stand in is closed up to 9 m from its back, the least depth a house has.
            best=std::min(best,ring(d.inner+4,d.inner+13,d.z,d.z+4.2)); } }
    }
    for (int n=0;n+1<kHulls;++n) { const Bridge b=bridge(n); const V d=b.b-b.a; const double t=std::clamp(camp::dot(p-b.a,d)/camp::dot(d,d),0.,1.); const V q=p-b.at(t); const double o=std::fabs(camp::dot(q,b.side)), u=std::max(-.3-q.z,q.z), along=std::fabs(camp::dot(q,camp::unit({d.x,d.y,0}))); best=std::min(best,(std::max(o-kBridgeHalf,u)<0 && along<.5) ? std::max(o-kBridgeHalf,u) : std::hypot(std::hypot(std::max(o-kBridgeHalf,0.),std::max(u,0.)),along)*.9); }
    return best;
}
} // namespace genesis::world::skytown
