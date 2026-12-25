#pragma once
// Verenitsa, the city that hangs in the clouds of Eola, counted from numbers (docs/eola.md): seven lifting hulls in an arc, terraces under each, houses, bridges,
// moorings, airboats. The same plan as tools/eola/city.py. No model is loaded; name, shape and colours are our own. Skytown.h draws it.
#include "SkytownPlan.h"

namespace genesis::world::skytown {
using camp::Mesh; using camp::Colour;

/// What the shader draws: the number goes into the w of the normal.
enum Stuff : std::uint8_t { kSkin, kRib, kWood, kWall, kRoof, kLeaf, kLamp, kSail, kGoods, kMosaic, kStuffs };
/// Colours are all here, linear.
inline constexpr Colour kGreen{.15,.29,.25,.5}, kPale{.21,.36,.30,.45}, kCopper{.33,.17,.08,.6}, kIron{.10,.075,.05,.5}, kPlank{.20,.115,.06,.3}, kPlaster{.44,.33,.23,.15}, kSlate{.13,.15,.17,.2}, kTile{.11,.22,.21,.5}, kFoliage{.045,.10,.025,.1}, kLight{1,.56,.20,1}, kCloth{.50,.30,.12,.1};

/// The skin: t round it 0..1, u from the lower pole 0 to the upper 1. The cloth swells between the ribs.
inline V skin(const Hull& h, double t, double u) {
    const double p=kPi*u, s=std::sin(p), swell=1+.030*std::pow(std::fabs(std::sin(kPi*t*kGores)),.7)*s, r=h.r*std::pow(std::max(s,0.),.82)*swell;
    return {h.x+r*std::cos(2*kPi*t),h.y+r*std::sin(2*kPi*t),h.z-h.half*(u<.5 ? .80 : 1.08)*std::cos(p)};
}
inline camp::Stuff as(Stuff s) { return camp::Stuff(s); }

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

/// An airboat, its nose along x: a slim bag, an open keel, a tail like that of a ray.
inline void boat(Mesh& m, V at, double turn, double l) {
    const double c=std::cos(turn), s=std::sin(turn); const auto P=[&](double a, double o, double u) { return at+V{a*c-o*s,a*s+o*c,u}; }; std::vector<std::array<double,2>> line; for (int i=0;i<=20;++i) line.push_back({std::pow(std::sin(kPi*i/20),.7)*l*.13,(i/20.-.5)*l}); m.turned(at,{c,s,0},line,20,kCloth,as(kSail));
    m.block(P(0,0,-l*.22),{l*.27,l*.035,l*.022},kPlank,as(kWood),{c,s,0},{-s,c,0}); for (int i=-3;i<4;++i) m.pipe(P(i*l*.07,0,-l*.2),P(i*l*.07,0,-l*.1),.12,kIron,as(kRib),4);
    for (const double o:{-1.,1.}) m.quad(P(-l*.36,0,0),P(-l*.62,o*l*.22,l*.05),P(-l*.60,o*l*.10,l*.02),P(-l*.50,0,0),kCloth,as(kSail));
}
/// A stall of the market: four poles, a sloped cloth, a counter with heaps of fruit, crates and jars; its face looks along q.face.
inline void stall(Mesh& m, V at, const House& q) {
    Luck luck(std::uint32_t(q.t*4000+9000+q.r)); const V X=V{std::cos(q.t),std::sin(q.t),0}*q.face, Y{-std::sin(q.t),std::cos(q.t),0}; const auto P=[&](double a, double o, double u) { return at+X*a+Y*o+V{0,0,u}; }; const double d=q.deep/2, w=q.wide/2;
    static constexpr Colour cloths[]{{.46,.09,.05,.1},{.50,.30,.08,.1},{.07,.22,.20,.1},{.42,.36,.25,.1},{.16,.10,.26,.1}}, fruits[]{{.55,.08,.03,.5},{.62,.30,.03,.5},{.24,.34,.04,.4},{.30,.05,.12,.6},{.58,.46,.14,.35},{.10,.05,.14,.6}};
    const Colour cloth=cloths[int(luck(0,5))], pale{.52,.46,.36,.1}; for (const double a:{-1.,1.}) for (const double o:{-1.,1.}) m.pipe(P(a*(d-.05),o*(w-.05),0),P(a*(d-.05),o*(w-.05),a>0 ? 2.35 : 2.85),.045,kPlank,as(kWood),6);
    const int strips=9; for (int i=0;i<strips;++i) { const double o0=-w-.2+(2*w+.4)*i/strips, o1=-w-.2+(2*w+.4)*(i+1)/strips; const Colour c=i%2 ? pale : cloth; const auto high=[&](double u, double o) { return 2.88-.52*u-.16*std::sin(kPi*u)*std::cos(o*1.7); };      // the cloth hangs through a little between its poles
        for (int j=0;j<4;++j) { const double u=j/4., v=(j+1)/4., a0=-d-.1+(2*d+.7)*u, a1=-d-.1+(2*d+.7)*v; m.quad(P(a0,o0,high(u,o0)),P(a1,o0,high(v,o0)),P(a1,o1,high(v,o1)),P(a0,o1,high(u,o1)),c,as(kSail)); } const double a=d+.6; m.quad(P(a,o0,high(1,o0)),P(a+.02,o0,high(1,o0)-.24),P(a+.02,o1,high(1,o1)-.24),P(a,o1,high(1,o1)),c,as(kSail)); }
    m.block(P(d-.45,0,.42),{.38,w-.12,.42},kPlank,as(kWood),X,Y); m.block(P(d-.40,0,.88),{.50,w-.05,.035},kPlaster,as(kWood),X,Y); m.block(P(-d+.25,0,.95),{.20,w-.2,.02},kPlank,as(kWood),X,Y); m.block(P(-d+.25,0,1.55),{.20,w-.2,.02},kPlank,as(kWood),X,Y);
    const int what=int(luck(0,3)); for (int b=0;b<5;++b) { const double o=-w+.42+b*(2*w-.84)/4; const Colour c=fruits[int(luck(0,6))];
        if ((b+what)%3==0) { for (int i=0;i<4;++i) { const double r=luck(.07,.12), tall=luck(.18,.34); const Colour g=luck()<.5 ? Colour{.12,.25,.22,.9} : Colour{.34,.18,.08,.7}; m.turned(P(d-.62+(i/2)*.32,o-.13+(i%2)*.27,.915),{0,0,1},{{0,0},{r,0},{r*1.15,tall*.5},{r*.55,tall*.85},{r*.6,tall},{0,tall}},10,g,as(kGoods)); } continue; }
        m.turned(P(d-.42,o,.915),{0,0,1},{{0,.02},{.26,.02},{.33,.13},{.31,.13},{.25,.05},{0,.05}},12,kPlank,as(kWood)); for (int i=0;i<16;++i) { const double r=i<9 ? .19 : i<14 ? .10 : .03, t=i*2.4+luck(0,.4), z=i<9 ? .13 : i<14 ? .22 : .30, s=luck(.055,.072); m.turned(P(d-.42+r*std::cos(t),o+r*std::sin(t),.90+z),{0,0,1},{{0,-s},{s*.72,-s*.7},{s,0},{s*.72,s*.7},{0,s*.9}},8,c,as(kGoods)); } }
    for (int i=0;i<9;++i) { const double o=luck(-w+.3,w-.3), z=luck()<.5 ? .97 : 1.57, r=luck(.06,.11), t=luck(.14,.3); m.turned(P(-d+.25,o,z),{0,0,1},{{0,0},{r,0},{r,t*.7},{r*.5,t},{0,t}},9,luck()<.5 ? cloths[int(luck(0,5))] : kCopper,as(kGoods)); }
    for (int i=0;i<2;++i) if (luck()<.7) m.block(P(d+.42,(i ? 1 : -1)*(w-.5),.22),{.26,.34,.22},kPlank,as(kWood),X,Y); m.turned(P(d+.25,0,2.05),{0,0,1},{{0,-.13},{.11,-.07},{.13,0},{.11,.07},{0,.13}},10,kLight,as(kLamp)); m.pipe(P(d+.25,0,2.15),P(d+.25,0,2.5),.012,kIron,as(kRib),4);
}
/// The workshop of a maker of airboats on the upper terrace: one walks in from the street. Holes and furniture are those of the plan, which keep the camera out.
inline void workshop(Mesh& m, V at, double t, bool fine) {
    const V X{std::cos(t),std::sin(t),0}, Y{-std::sin(t),std::cos(t),0}; const auto P=[&](double a, double o, double u) { return at+X*a+Y*o+V{0,0,u}; }; const double D=kShopDeep/2, W=kShopWide/2, H=kShopTall, w=kWallThick/2;
    const auto slab=[&](double a0, double a1, double o0, double o1, double z0, double z1, Colour c, Stuff s, double cut=.02) { if (a1-a0<1e-3 || o1-o0<1e-3 || z1-z0<1e-3) return; m.block(P((a0+a1)/2,(o0+o1)/2,(z0+z1)/2),{(a1-a0)/2,(o1-o0)/2,(z1-z0)/2},c,as(s),X,Y,cut); };
    const Colour lime{.50,.44,.35,.12}, dark{.10,.055,.028,.45};
    // Walls round their holes: under, over and between.
    const Hole d=kDoor, f=kWindow, b=kBack; const double in=D-2*w;
    slab(in,D,-W,d.o0,0,H,lime,kGoods); slab(in,D,d.o1,f.o0,0,H,lime,kGoods); slab(in,D,f.o1,W,0,H,lime,kGoods); slab(in,D,d.o0,d.o1,d.z1,H,lime,kGoods); slab(in,D,f.o0,f.o1,0,f.z0,lime,kGoods); slab(in,D,f.o0,f.o1,f.z1,H,lime,kGoods);
    slab(-D,-in,-W,b.o0,0,H,lime,kGoods); slab(-D,-in,b.o1,W,0,H,lime,kGoods); slab(-D,-in,b.o0,b.o1,0,b.z0,lime,kGoods); slab(-D,-in,b.o0,b.o1,b.z1,H,lime,kGoods); slab(-in,in,-W,-W+2*w,0,H,lime,kGoods); slab(-in,in,W-2*w,W,0,H,lime,kGoods); slab(-D-.5,D+.9,-W-.4,W+.4,H-.25,H,dark,kWood); boatRoof(m,at,t,kShopDeep,kShopWide-.3,H);
    if (!fine) return;
    slab(-in,in,-W+2*w,W-2*w,.005,.03,kPlank,kWood); for (int i=0;i<6;++i) slab(-in,in,-W+.9+i*2.24,-W+1.12+i*2.24,H-.50,H-.25,dark,kWood);
    const auto frame=[&](const Hole& h, double a, int bars, int cross) { slab(a-.07,a+.07,h.o0,h.o0+.09,h.z0,h.z1,dark,kWood,.01); slab(a-.07,a+.07,h.o1-.09,h.o1,h.z0,h.z1,dark,kWood,.01); slab(a-.07,a+.07,h.o0,h.o1,h.z1-.09,h.z1,dark,kWood,.01); if (h.z0>.1) slab(a-.10,a+.10,h.o0-.05,h.o1+.05,h.z0-.03,h.z0+.05,dark,kWood,.01);
        for (int i=1;i<bars;++i) { const double o=h.o0+(h.o1-h.o0)*i/bars; slab(a-.03,a+.03,o-.025,o+.025,h.z0,h.z1,dark,kWood,.006); } for (int i=1;i<cross;++i) { const double z=h.z0+(h.z1-h.z0)*i/cross; slab(a-.03,a+.03,h.o0,h.o1,z-.02,z+.02,dark,kWood,.006); } };
    frame(d,D-w,1,1); frame(f,D-w,6,3); frame(b,-D+w,5,3); { const V hinge=P(D-.05,d.o0+.05,0), out=camp::unit(X*.95-Y*.30), side{-out.y,out.x,0}; m.block(hinge+out*.86+V{0,0,1.22},{.86,.035,1.21},Colour{.09,.20,.18,.35},as(kWood),out,side,.01); }      // the door stands open
    Luck luck(77); const Hole bench=kThings[0], table=kThings[1], shelf=kThings[2];
    slab(bench.a0,bench.a1,bench.o0,bench.o1,.88,.95,kPlank,kWood); for (const double o:{bench.o0+.1,1.6,bench.o1-.1}) for (const double a:{bench.a0+.1,bench.a1-.1}) slab(a-.06,a+.06,o-.06,o+.06,0,.88,dark,kWood,.01); slab(bench.a0+.1,bench.a1-.1,bench.o0+.1,bench.o1-.1,.28,.32,kPlank,kWood);
    for (int i=0;i<14;++i) { const double o=luck(bench.o0+.2,bench.o1-.3), a=luck(bench.a0+.2,bench.a1-.25), r=luck(.03,.07), l=luck(.08,.26); if (i%3) m.turned(P(a,o,.95),{0,0,1},{{0,0},{r,0},{r,l*.7},{r*.6,l},{0,l}},10,i%2 ? kCopper : Colour{.16,.27,.24,.85},as(kGoods)); else slab(a-.16,a+.16,o-.05,o+.05,.95,.95+r,i%2 ? kIron : dark,kWood,.008); }
    for (int i=0;i<5;++i) m.turned(P(4.9,-1.2+i*.36,.36),X,{{0,-.42},{.13,-.42},{.13,.42},{0,.42}},12,i%2 ? kCloth : Colour{.40,.34,.24,.1},as(kGoods));      // rolls of cloth under it
    slab(table.a0,table.a1,table.o0,table.o1,.74,.80,kPlank,kWood); for (const double o:{table.o0+.12,table.o1-.12}) for (const double a:{table.a0+.12,table.a1-.12}) slab(a-.05,a+.05,o-.05,o+.05,0,.74,dark,kWood,.01);
    slab(-1.0,.35,0,1.35,.80,.806,Colour{.56,.50,.38,.15},kGoods,.001); slab(-.7,.45,1.2,2.2,.80,.808,Colour{.50,.45,.35,.15},kGoods,.001); m.turned(P(-.3,2.05,.81),{0,0,1},{{0,0},{.10,0},{.10,.02},{.02,.03},{.02,.30},{0,.30}},12,kCopper,as(kGoods)); m.turned(P(-.3,2.05,1.20),{0,0,1},{{0,-.10},{.08,-.07},{.10,0},{.07,.07},{0,.10}},12,kLight,as(kLamp));      // drawings, and the lamp over them
    for (int i=0;i<2;++i) { const double a=-.4+i*.2, o=i ? 3.0 : -1.0; slab(a-.22,a+.22,o-.22,o+.22,.43,.48,kPlank,kWood,.01); for (const double q:{-.17,.17}) for (const double r:{-.17,.17}) slab(a+q-.025,a+q+.025,o+r-.025,o+r+.025,0,.43,dark,kWood,.005); slab(a-.22,a+.22,o+(i ? .18 : -.22),o+(i ? .22 : -.18),.48,.98,dark,kWood,.01); }
    for (int k=0;k<5;++k) { const double z=.12+k*.70; slab(shelf.a0,shelf.a1,shelf.o0,shelf.o1,z,z+.04,kPlank,kWood,.01); if (k<4) for (double a=shelf.a0+.12;a<shelf.a1-.2;) { const double wide=luck(.03,.09), tall=luck(.20,.42); if (luck()<.25) { const double r=luck(.07,.13); m.turned(P(a+r,shelf.o0+.32,z+.04),{0,0,1},{{0,0},{r*.8,0},{r,tall*.4},{r*.5,tall*.8},{0,tall*.8}},10,luck()<.5 ? kCopper : Colour{.14,.26,.24,.8},as(kGoods)); a+=2*r+.05; } else { slab(a,a+wide,shelf.o0+.14,shelf.o0+.42,z+.04,z+.04+tall,Colour{luck(.05,.35),luck(.05,.18),luck(.03,.12),.2},kGoods,.004); a+=wide+.008; } } }
    for (double a=shelf.a0;a<=shelf.a1+.01;a+=(shelf.a1-shelf.a0)/3) slab(a-.025,a+.025,shelf.o0,shelf.o1,0,3.2,dark,kWood,.01);
    m.turned(P(-5.0,-5.3,0),{0,0,1},{{0,.12},{.40,.12},{.48,.4},{.46,.95},{.30,1.2},{.12,1.3},{.10,1.35},{.10,H-.2},{0,H-.2}},18,Colour{.12,.08,.06,.55},as(kGoods)); m.turned(P(-5.0,-5.3,1.02)+X*.40,{0,0,1},{{0,-.09},{.09,0},{0,.09}},8,kLight,as(kLamp));      // the stove; its little door glows
    const double wall=W-2*w; for (int i=0;i<3;++i) { const double a=.5+i*1.25, z=1.35+(i%2)*.12, l=.46-.06*(i%2); slab(a-l,a+l,wall-.035,wall,z,z+.95,dark,kWood,.006); slab(a-l+.05,a+l-.05,wall-.042,wall-.03,z+.05,z+.90,Colour{.52,.46,.34,.12},kGoods,.001);      // framed drawings of boats, and coils of rope beside them
        std::vector<std::array<double,2>> hull; for (int k=0;k<=10;++k) hull.push_back({std::pow(std::sin(kPi*k/10),.7)*.10,(k/10.-.5)*.62}); m.turned(P(a,wall-.045,z+.58),X,hull,8,i%2 ? kCopper : Colour{.10,.22,.20,.4},as(kGoods)); slab(a-.2,a+.2,wall-.05,wall-.04,z+.34,z+.37,kIron,kWood,.001); }
    for (int i=0;i<3;++i) { const V c=P(-2.0-i*.95,-W+2*w+.12,1.75); V last=c+X*.24; for (int k=1;k<=16;++k) { const double q=2*kPi*k/16; const V n=c+X*(.24*std::cos(q))+V{0,0,.34*std::sin(q)-.1}; m.pipe(last,n,.055,Colour{.40,.30,.16,.1},as(kGoods),6); last=n; } }
    for (int i=0;i<4;++i) { const double o=-5.4+(i%2)*.75, a=-1.6+(i/2)*.8, h=i==3 ? .4 : .62; slab(a-.33,a+.33,o-.32,o+.32,.03,.03+h,i%2 ? kPlank : Colour{.26,.17,.09,.3},kWood); if (i==1) slab(a-.28,a+.28,o-.26,o+.26,.65,1.12,kPlank,kWood); }      // crates by the side wall
    m.pipe(P(2.2,1.4,H-.3),P(2.2,1.4,2.95),.015,kIron,as(kRib),5); m.turned(P(2.2,1.4,2.72),{0,0,1},{{0,.26},{.05,.26},{.30,.06},{.31,0},{0,0}},18,kCopper,as(kGoods)); m.turned(P(2.2,1.4,2.66),{0,0,1},{{0,-.11},{.09,-.06},{.11,0},{.08,.06},{0,.08}},12,kLight,as(kLamp));      // a lamp over the bench
    boat(m,P(-1.6,-1.6,3.15),t+.7,2.3); for (const double q:{-.5,.5}) m.pipe(P(-1.6,-1.6,3.4)+V{std::cos(t+.7),std::sin(t+.7),0}*q,P(-1.6,-1.6,H-.25)+V{std::cos(t+.7),std::sin(t+.7),0}*(q*.4),.006,kIron,as(kRib),4);      // a model of an airboat hangs from the beams
    slab(-2.6,2.0,-2.6,2.9,.03,.045,Colour{.30,.07,.05,.05},kGoods,.002); slab(-2.4,1.8,-2.4,2.7,.045,.049,Colour{.36,.24,.12,.05},kGoods,.001); slab(-2.1,1.5,-2.1,2.4,.049,.053,Colour{.08,.15,.15,.05},kGoods,.001);
}
/// The round hall under the main hull: a floor of three woods with copper let in, columns under the gallery, rings of lamps, cloths, benches, trees in tubs.
inline void hall(Mesh& m, const Hull& h, bool fine) {
    const Deck d=deck(h,3), up=deck(h,2); const double z=d.z; const int sides=fine ? 112 : 56;
    for (int i=0;i<sides;++i) { const double a=2*kPi*i/sides, b=2*kPi*(i+1)/sides, r0=d.inner+.2, r1=d.wide-6; const auto k=m.point(polar(h,a,r0,z+.03),{0,0,1},kPlank,as(kMosaic),r0,a); m.point(polar(h,a,r1,z+.03),{0,0,1},kPlank,as(kMosaic),r1,a); m.point(polar(h,b,r1,z+.03),{0,0,1},kPlank,as(kMosaic),r1,b); m.point(polar(h,b,r0,z+.03),{0,0,1},kPlank,as(kMosaic),r0,b); m.face(k,k+1,k+2,k+3); }
    const double under=up.z-kDeckThick; for (int i=0;i<kColumns;++i) { const double t=2*kPi*(i+.5)/kColumns; const V p=polar(h,t,kColumnR,z), c{std::cos(t),std::sin(t),0}, s{-c.y,c.x,0};
        m.turned(p,{0,0,1},{{0,0},{.85,0},{.85,.5},{.62,.8},{.50,1.2},{.42,under-z-3},{.55,under-z-2.6},{.95,under-z},{0,under-z}},fine ? 20 : 8,kCopper,as(kRib));
        for (const double g:{-1.,1.}) { V last=p+V{0,0,under-z-5}; for (int k=1;k<=6;++k) { const double q=k/6., o=1-std::cos(q*kPi/2), v=std::sin(q*kPi/2); const V n=p+s*(g*o*(kColumnR*std::sin(kPi/kColumns)-.3))+V{0,0,under-z-5+v*4.6}; m.pipe(last,n,.20,kIron,as(kRib),fine ? 7 : 4); last=n; } }
        if (i%2==0) { const double w=1.5, y0=under-.4, y1=under-8.5; V a=polar(h,t,kColumnR-1.2,0); const int n=6; for (int k=0;k<n;++k) { const double u=double(k)/n, v=double(k+1)/n; const auto sway=[&](double q) { return c*(-.35*std::sin(q*3.)*q); }; const V l{0,0,y0+(y1-y0)*u}, e{0,0,y0+(y1-y0)*v}; m.quad(a+s*-w+l+sway(u),a+s*-w+e+sway(v),a+s*w+e+sway(v),a+s*w+l+sway(u),i%4 ? Colour{.42,.12,.05,.1} : Colour{.07,.24,.21,.1},as(kSail)); } } }
    const double roof=skin(h,0,.02).z; for (const auto& r:kRings) { const int n=fine ? 72 : 36, lamps=int(r[0]*1.5); for (int i=0;i<n;++i) m.pipe(polar(h,2*kPi*i/n,r[0],r[1]),polar(h,2*kPi*(i+1)/n,r[0],r[1]),.16,kCopper,as(kRib),fine ? 7 : 4); for (int i=0;i<lamps;++i) m.turned(polar(h,2*kPi*i/lamps,r[0],r[1]-.55),{0,0,1},{{0,-.42},{.30,-.26},{.42,0},{.30,.26},{0,.42}},fine ? 12 : 6,kLight,as(kLamp)); for (int i=0;i<8;++i) m.pipe(polar(h,2*kPi*i/8,r[0],r[1]),polar(h,2*kPi*i/8,4,roof+1.5),.05,kIron,as(kRib),4); }
    if (!fine) return;
    for (int k=0;k<4;++k) { const Deck e=deck(h,k); const int n=int(e.inner*1.4)+8; for (int i=0;i<n;++i) { const V a=polar(h,2*kPi*i/n,e.inner,e.z), b=polar(h,2*kPi*(i+1)/n,e.inner,e.z); if (k==0 && std::fabs(std::remainder(2*kPi*(i+.5)/n-kGate,2*kPi))*e.inner<4) continue; m.pipe(a,a+V{0,0,1.1},.06,kIron,as(kRib),4); m.pipe(a+V{0,0,1.1},b+V{0,0,1.1},.08,kPlank,as(kWood),5); for (const double q:{.25,.55,.85}) m.pipe(a+V{0,0,q},b+V{0,0,q},.025,kIron,as(kRib),3); } }      // rails round the well
    Luck luck(31); for (const auto& [r,n]:{std::pair{22.,9},std::pair{34.,14}}) for (int i=0;i<n;++i) { const double t=2*kPi*(i+.25)/n; const V c{std::cos(t),std::sin(t),0}, s{-c.y,c.x,0}, p=polar(h,t,r,z); if (hyp(p-V{3,-34,z})<3.2) continue; m.block(p+V{0,0,.42},{.28,1.5,.04},kPlank,as(kWood),c,s); m.block(p+c*.26+V{0,0,.78},{.03,1.5,.16},kPlank,as(kWood),c,s); for (const double o:{-1.2,1.2}) m.block(p+s*o+V{0,0,.2},{.24,.04,.2},kIron,as(kRib),c,s); }
    for (int i=0;i<14;++i) { const double t=2*kPi*i/14; const V p=polar(h,t,42,z); m.turned(p,{0,0,1},{{0,0},{.75,0},{1.0,.9},{.9,.9},{.85,.75},{0,.75}},18,kCopper,as(kGoods)); m.pipe(p+V{0,0,.7},p+V{.1,.05,3.4},.10,kPlank,as(kWood),7); for (int k=0;k<4;++k) crown(m,p+V{luck(-.7,.7),luck(-.7,.7),luck(2.9,4.2)},luck(.8,1.2),luck,260); }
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
        for (const auto& q:houses(number,k)) {      // with their backs to the middle; the street runs between them and the rail
            const V at=polar(h,q.t,q.r,d.z); if (q.kind==House::Stall) { if (fine) stall(m,at,q); continue; } if (q.kind==House::Shop) { workshop(m,at,q.t,fine); continue; }
            house(m,at,q.t,q.deep,q.wide,q.tall,q.slate ? kSlate : kPlaster); if (q.boat) boatRoof(m,at,q.t,q.deep,q.wide,q.tall); else if (fine) for (int i=0;i<3;++i) crown(m,at+V{luck(-3,3),luck(-3,3),q.tall+1.1},1.5,luck,60);
        }
        if (number==kMain && k==3) hall(m,h,fine);
        if (!fine) continue;
        for (int i=0;i<120;++i) { const double t=2*kPi*i/120, w=2*kPi*(i+1)/120; const V a=polar(h,t,d.wide,d.z), b=polar(h,w,d.wide,d.z); m.pipe(a,a+V{0,0,1.2},.07,kIron,as(kRib),4); m.pipe(a+V{0,0,1.2},b+V{0,0,1.2},.09,kPlank,as(kWood),5); m.pipe(a+V{0,0,.65},b+V{0,0,.65},.03,kIron,as(kRib),3); m.pipe(a+V{0,0,.3},b+V{0,0,.3},.03,kIron,as(kRib),3);
            if (i%5==0) { m.pipe(a,a+V{0,0,4.2},.10,kIron,as(kRib),5); m.turned(a+V{0,0,4.4},{0,0,1},{{0,-.38},{.33,-.19},{.38,0},{.33,.19},{0,.38}},7,kLight,as(kLamp)); } }
        for (int i=0;i<56;++i) { const double t=2*kPi*i/56; m.pipe(polar(h,t,d.inner+3,d.z-6.2),polar(h,t,d.wide-6,d.z-6.2),.6,kIron,as(kRib),4); if (i%4==0) m.turned(polar(h,t,(d.wide+d.inner)/2,d.z-7),{0,0,1},{{0,-.4},{.4,0},{0,.4}},6,kLight,as(kLamp)); }
        for (int i=0,n=int(d.wide/9);i<n;++i) { const double t=2*kPi*(i+.4)/n; if (number==kMain && ((k==1 && std::fabs(std::remainder(t-kGate,2*kPi))<.8) || k==3)) continue; const V c{std::cos(t),std::sin(t),0}, o{-c.y,c.x,0}, p=polar(h,t,d.wide-7.5,d.z);      // benches that look over the rail, crates and barrels at the houses
            m.block(p+V{0,0,.44},{.26,1.2,.035},kPlank,as(kWood),c,o); m.block(p-c*.25+V{0,0,.80},{.03,1.2,.15},kPlank,as(kWood),c,o); for (const double q:{-.95,.95}) { m.block(p+o*q+V{0,0,.2},{.22,.035,.21},kIron,as(kRib),c,o); m.block(p+o*q-c*.25+V{0,0,.62},{.025,.03,.3},kIron,as(kRib),c,o); }
            const double u=t+.13, r=d.inner+21+luck(0,2.5); const V b=polar(h,u,r,d.z); for (int q=0,e=int(luck(1,4.5));q<e;++q) { const V at=b+V{luck(-1.2,1.2),luck(-1.2,1.2),0}; if (luck()<.5) { const double z=luck(.28,.45); m.block(at+V{0,0,z},{z*1.1,z,z},luck()<.5 ? kPlank : Colour{.28,.19,.10,.2},as(kWood),c,o); } else m.turned(at,{0,0,1},{{0,0},{.27,0},{.36,.45},{.27,.9},{0,.9}},12,Colour{.17,.09,.045,.4},as(kWood)); } }
        for (int i=0;i<int(d.wide*.28);++i) { const double t=luck(-kPi,kPi), tall=luck(2.5,4.5); const V at=polar(h,t,d.wide-luck(3,5),d.z); if (number==kMain && ((k==1 && std::fabs(t-kGate)<.8) || (!k && std::fabs(t-kGate)<.05))) continue; m.block(at+V{0,0,.4},{1.1,1.1,.4},kPlaster,as(kWood),{std::cos(t),std::sin(t),0},{-std::sin(t),std::cos(t),0}); m.pipe(at,at+V{0,0,tall},.13,kPlank,as(kWood),5); crown(m,at+V{0,0,tall+.6},luck(1.4,2.2),luck,220); }
    }
    const Deck d=deck(h,h.decks-1); const double z=d.z-kDeckThick-.5; const V a{h.x-d.wide*.9,h.y,z}, b{h.x+d.wide*.9,h.y,z}, c{h.x+d.wide*.35,h.y,z-h.r*.52};      // a sail turns the string into the wind
    const auto k=m.point(a,{0,-1,0},kCloth,as(kSail),0,0); m.point(c,{0,-1,0},kCloth,as(kSail),d.wide,h.r*.5); m.point(b,{0,-1,0},kCloth,as(kSail),d.wide*1.8,0); m.index.insert(m.index.end(),{k,k+1,k+2}); m.pipe(a,c,.8,kIron,as(kRib),5); m.pipe(b,c,.8,kIron,as(kRib),5);
    if (!number || number==kHulls-1) for (int i=0;i<5;++i) {      // moorings: a fan of long tongues
        const Deck e=deck(h,0); const Tongue g=tongue(number,i); const double t=(number ? 0 : kPi)+(i-2)*.36, l=g.length; const V X=g.along, Y=g.across, at=g.at-V{0,0,.25}; m.block(at,{l/2,3.5,.25},kPlank,as(kWood),X,Y); m.pipe(at+X*(l/2),polar(h,t,e.wide,e.z-26),.5,kIron,as(kRib),5);
        for (int q=0;q<8;++q) for (const double o:{-3.3,3.3}) { const V p=polar(h,t,e.wide+l*(q+.5)/8,e.z)+Y*o; m.pipe(p,p+V{0,0,1.6},.12,kIron,as(kRib),5); } }
    return m;
}

inline Mesh links() {
    Mesh m; for (int n=0;n+1<kHulls;++n) { const Bridge b=bridge(n); const int c=std::max(8,int(b.length/4)); const auto high=[](double u) { return 1.3+15*(2*u-1)*(2*u-1); };
        for (int i=0;i<c;++i) { const double t=double(i)/c, w=double(i+1)/c; m.quad(b.at(t)-b.side*kBridgeHalf,b.at(w)-b.side*kBridgeHalf,b.at(w)+b.side*kBridgeHalf,b.at(t)+b.side*kBridgeHalf,kPlank,as(kWood)); m.quad(b.at(t,-.3)+b.side*kBridgeHalf,b.at(w,-.3)+b.side*kBridgeHalf,b.at(w,-.3)-b.side*kBridgeHalf,b.at(t,-.3)-b.side*kBridgeHalf,kPlank,as(kWood));
            for (const double o:{-kBridgeHalf,kBridgeHalf}) { const V s=b.side*o; m.pipe(b.at(t,high(t))+s,b.at(w,high(w))+s,.22,kIron,as(kRib),5); m.pipe(b.at(t)+s,b.at(t,high(t))+s,.06,kIron,as(kRib),4); m.pipe(b.at(t,1.15)+s,b.at(w,1.15)+s,.07,kPlank,as(kWood),4); if (i%4==0) m.pipe(b.at(t)+s,b.at(t,2.4)+s,.05,kIron,as(kRib),5); m.turned(b.at(t,2.6)+s,{0,0,1},{{0,-.24},{.17,-.17},{.24,0},{.17,.17},{0,.24}},12,kLight,as(kLamp)); } } }
    for (const auto& b:kBoats) boat(m,{b[0],b[1],b[2]},b[3],b[4]); return m;
}
} // namespace genesis::world::skytown
