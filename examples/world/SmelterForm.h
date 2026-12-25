#pragma once
// The forms of an unmanned smelter that stands at a river of molten rock (docs/alien-systems.md, Okalina): a stepped furnace house, cooling chimneys, a casting hall,
// a boom that dips a ladle into the melt, rows of cast blocks, a landing table. Counted from numbers with the tools of CampForm.h, which also draws them; our own design,
// it repeats no building of a film. A mesh goes some metres under the ground, for the rock there is rough.
#include "CampForm.h"

namespace genesis::world::camp::smelter {

inline constexpr Colour kBasalt{.050,.046,.044,.25}, kPlate{.17,.165,.16,.45}, kRust{.20,.085,.040,.2}, kHeat{1,.36,.075,1}, kSignal{.60,.30,.05,.4}, kCast{.075,.068,.064,.5};

/// An upright body of so many sides whose radius changes with the height; line: radius and height. The sides are flat.
inline void drum(Mesh& m, V at, std::vector<std::array<double,2>> line, int sides, Colour k, Stuff s, double turn=0) {
    const auto P=[&](std::size_t i, int q) { const double a=turn+2*planet::kPi*(q+.5)/sides; return at+V{std::cos(a)*line[i][0],std::sin(a)*line[i][0],line[i][1]}; };
    for (std::size_t i=0;i+1<line.size();++i) for (int q=0;q<sides;++q) m.quad(P(i,q),P(i,q+1),P(i+1,q+1),P(i+1,q),k,s);
}
/// A beam of four pipes with a zigzag between them.
inline void truss(Mesh& m, V a, V b, double wide, int cells, Colour k) {
    const V d=unit(b-a), x=unit(cross(std::fabs(d.z)>.9 ? V{1,0,0} : V{0,0,1},d)), y=cross(d,x); const double h=wide/2, r=wide*.045; const V c[4]{x*h+y*h,x*-h+y*h,x*-h-y*h,x*h-y*h};
    for (const V& q:c) m.pipe(a+q,b+q,r*1.5,k,kMetal,6);
    for (int i=0;i<cells;++i) for (int e=0;e<4;++e) { const V p=a+(b-a)*(double(i)/cells), q=a+(b-a)*(double(i+1)/cells); m.pipe(p+c[e],p+c[(e+1)%4],r*.8,k,kMetal,4); m.pipe(p+c[(e+i)%2 ? (e+1)%4 : e],q+c[(e+i)%2 ? e : (e+1)%4],r*.8,k,kMetal,4); }
}
/// Ribs that stand out of a wall round a drum, and a row of slits between them that show the fire.
inline void ribs(Mesh& m, double low, double high, double r0, double r1, int n, Colour k, bool lit, double turn=0) {
    for (int q=0;q<n;++q) { const double a=turn+2*planet::kPi*q/n; const V o{std::cos(a),std::sin(a),0}, side{-o.y,o.x,0}, foot=o*(r0+.35)+V{0,0,low}, top=o*(r1+.35)+V{0,0,high}, d=unit(top-foot); m.block((foot+top)*.5,{.42,.75,std::sqrt(dot(top-foot,top-foot))/2},k,kPaint,side,unit(cross(d,side)),.08);
        if (lit) { const double b=a+planet::kPi/n, r=(r0+r1)/2*std::cos(planet::kPi/n)+.06; const V e{std::cos(b),std::sin(b),0}, f{-e.y,e.x,0}; const V mid=e*r+V{0,0,(low+high)/2}, up=unit(V{e.x*(r1-r0),e.y*(r1-r0),high-low}); m.block(mid,{.34,.10,(high-low)*.30},kHeat,kFire,f,unit(cross(up,f)),.02); m.block(mid,{.62,.05,(high-low)*.34},kGraphite,kMetal,f,unit(cross(up,f)),.02); } }
}
/// The furnace house: three steps of eight sides, 47 m high, fire behind its slits, a crown of ducts and a crane on top.
inline Mesh furnace() {
    Mesh m; const double t=planet::kPi/8; drum(m,{},{{17.5,-9},{17.5,2.2},{15.6,3.4},{15.6,3.4}},8,kBasalt,kPaint,t); drum(m,{},{{14.6,3.4},{12.6,18},{13.3,18.4},{13.3,19.6},{0.01,19.6}},8,kPlate,kPaint,t);
    drum(m,{},{{10.6,19.6},{8.6,32.4},{9.3,32.8},{9.3,33.8},{0.01,33.8}},8,kBasalt,kPaint,t); drum(m,{},{{6.6,33.8},{5.7,42.4},{6.4,42.7},{6.4,43.6},{3.6,43.6},{3.2,41.8}},8,kPlate,kPaint,t); m.turned({0,0,41.9},{0,0,1},{{0,0},{3.3,0}},16,kHeat,kFire);
    ribs(m,3.4,18,14.0,11.9,16,kBasalt,true,t); ribs(m,19.6,32.4,10.0,8.1,16,kPlate,true,t); ribs(m,33.8,42.4,6.2,5.4,8,kBasalt,true,t);
    for (int i=0;i<4;++i) { const double a=planet::kPi/4+i*planet::kPi/2, c=std::cos(a), s=std::sin(a); const V foot{c*19.5,s*19.5,-9}, bend{c*19.5,s*19.5,22}, in{c*10.2,s*10.2,27.5};      // ducts that bring the gas down
        m.turned(foot,{0,0,1},{{1.5,0},{1.5,31}},14,kRust,kMetal); m.turned(bend,{0,0,1},{{1.5,0},{1.75,.1},{1.75,1.2},{1.5,1.3},{0,2.4}},14,kGraphite,kMetal); m.pipe(bend+V{0,0,.6},in,1.15,kRust,kMetal,14); for (double z:{4.,11.,18.}) m.turned({c*19.5,s*19.5,z},{0,0,1},{{1.5,0},{1.85,.05},{1.85,.45},{1.5,.5}},14,kGraphite,kMetal); }
    for (double z:{19.7,33.9}) { const double r=z<30 ? 13.1 : 9.1; for (int q=0;q<8;++q) { const double a=t+2*planet::kPi*(q+.5)/8, b=a+planet::kPi/4; const V p{std::cos(a)*r,std::sin(a)*r,z}, e{std::cos(b)*r,std::sin(b)*r,z}; for (double h:{.55,1.1}) m.pipe(p+V{0,0,h},e+V{0,0,h},.045,kSignal,kMetal,5); for (int i=0;i<5;++i) { const V f=p+(e-p)*(i/5.); m.pipe(f,f+V{0,0,1.1},.05,kSignal,kMetal,5); } } }
    m.block({0,0,2.0},{3.2,18.4,4.2},kBasalt,kPaint,{1,0,0},{0,1,0},.2); for (int g=-1;g<=1;g+=2) { m.block({0,g*18.45,1.7},{2.2,.12,2.6},kGraphite,kMetal); m.block({0,g*18.6,1.5},{1.9,.06,.10},kHeat,kFire); m.block({0,g*18.6,4.9},{1.2,.08,.12},kGlow,kLamp); }
    m.turned({4.6,0,43.6},{0,0,1},{{0,0},{.9,0},{.9,3.4},{0,3.4}},10,kSignal,kPaint); truss(m,{-9,0,47},{17,0,47},1.3,14,kSignal); m.block({-7.6,0,46.2},{1.3,1.0,1.2},kGraphite,kPaint); m.pipe({14,0,46.4},{14,0,35},.05,kSteel,kMetal,5); m.block({14,0,34.6},{.35,.35,.5},kSignal,kPaint); return m;
}
/// A chimney that throws the heat away: narrow in the middle, with fins and a glow in its mouth.
inline Mesh chimney() {
    Mesh m; std::vector<std::array<double,2>> line{{5.4,-9},{5.4,0}}; for (int i=0;i<=16;++i) { const double t=i/16., q=t-.68; line.push_back({3.15+4.2*q*q,1.2+30*t}); } auto in=line; line.push_back({3.75,31.3}); line.push_back({3.0,31.3}); line.push_back({2.75,27}); m.turned({},{0,0,1},line,32,kPlate,kPaint);
    m.turned({0,0,28.2},{0,0,1},{{0,0},{2.9,0}},20,kHeat,kFire); m.turned({},{0,0,1},{{5.4,-9},{6.4,-9},{6.4,1.1},{5.2,1.3}},8,kBasalt,kPaint);
    for (int q=0;q<20;++q) { const double a=2*planet::kPi*q/20; const V o{std::cos(a),std::sin(a),0}; for (int i=2;i<17;i+=2) { const auto &p=in[std::size_t(i)], &e=in[std::size_t(i+2 > 18 ? 18 : i+2)]; const V f=o*(p[0]+.12)+V{0,0,p[1]}, g=o*(e[0]+.12)+V{0,0,e[1]}; m.block((f+g)*.5,{.07,.30,std::sqrt(dot(g-f,g-f))/2},kGraphite,kMetal,V{-o.y,o.x,0},unit(cross(unit(g-f),V{-o.y,o.x,0})),.02); } }
    for (double z:{9.,20.}) m.turned({0,0,z},{0,0,1},{{4.2,0},{4.7,.05},{4.7,.35},{4.2,.4}},28,kRust,kMetal); for (int k=-1;k<=1;k+=2) m.block({k*3.9,0,31.6},{.14,.14,.2},{1,.12,.05,1},kLamp); return m;
}
/// The casting hall, 62 by 20 m: ribs over a round roof, an open mouth at each end with the melt running in a channel down its middle.
inline Mesh foundry() {
    Mesh m; constexpr double L=31, W=10, H=11; constexpr int kRound=20, kBays=12; const auto at=[&](double t, double y, double out) { const V p=hoop(t,W+out,H+out); return V{p.x,y,p.z+.6}; };
    for (int i=0;i<kBays;++i) for (int j=0;j<kRound;++j) { if (i%3==1 && j>=8 && j<12) continue; const double y0=-L+2*L*i/kBays, y1=-L+2*L*(i+1)/kBays, a=double(j)/kRound, b=double(j+1)/kRound; m.quad(at(a,y0,0),at(b,y0,0),at(b,y1,0),at(a,y1,0),i%4==2 ? kRust : kPlate,kPaint); m.quad(at(a,y1,-.25),at(b,y1,-.25),at(b,y0,-.25),at(a,y0,-.25),kGraphite,kPaint); }
    for (int i=0;i<=kBays;++i) { const double y=-L+2*L*i/kBays; for (int j=0;j<kRound;++j) { const V p=at(double(j)/kRound,y,.18), q=at(double(j+1)/kRound,y,.18); m.block((p+q)*.5,{.28,.34,std::sqrt(dot(q-p,q-p))/2+.05},kBasalt,kPaint,{0,1,0},unit(cross(unit(q-p),V{0,1,0})),.04); } }
    for (int i=1;i<kBays;i+=3) m.block({0,-L+2*L*(i+.5)/kBays,H+1.0},{2.6,1.5,.5},kGraphite,kMetal,{1,0,0},{0,1,0},.1);      // hoods over the slots of the roof
    m.block({0,0,-4},{W+1,L+1,4.4},kBasalt,kPaint,{1,0,0},{0,1,0},.25); m.block({0,0,.55},{.9,L+5,.22},kHeat,kFire); for (int g=-1;g<=1;g+=2) m.block({g*1.35,0,.7},{.4,L+5,.45},kBasalt,kPaint);
    for (int i=0;i<9;++i) for (int g=-1;g<=1;g+=2) { const double y=-L+6+i*6.2; m.block({g*5.2,y,1.4},{1.9,1.2,.9},kCast,kMetal,{1,0,0},{0,1,0},.12); if (i<4) m.block({g*5.2,y,2.32},{1.6,.9,.03},kHeat,kFire); }
    for (int g=-1;g<=1;g+=2) for (int k=-1;k<=1;k+=2) m.block({k*4.5,g*(L-.5),9.6},{.5,.12,.18},kGlow,kLamp); return m;
}
/// The boom, 74 m long along +y from its tower: a truss held by stays, a ladle on chains at its end.
inline Mesh boom() {
    Mesh m; drum(m,{},{{6.5,-10},{6.5,1.5},{5.2,2.4},{4.4,13},{4.9,13.3},{4.9,14.4},{.01,14.4}},8,kBasalt,kPaint,planet::kPi/8); ribs(m,2.4,13,5.0,4.2,8,kPlate,true,planet::kPi/8); m.block({0,0,17},{3.0,3.6,2.6},kSignal,kPaint,{1,0,0},{0,1,0},.2); m.block({0,3.65,17.4},{2.2,.08,.9},kPane,kGlass);
    truss(m,{0,-16,17.4},{0,74,20.5},2.6,26,kPlate); truss(m,{0,0,19},{0,0,34},1.8,6,kSignal); m.block({0,-15,17.2},{2.6,2.6,2.2},kBasalt,kPaint,{1,0,0},{0,1,0},.15);
    for (int g=-1;g<=1;g+=2) { m.pipe({g*.8,0,34},{g*1.2,36,20.5},.09,kSteel,kMetal,6); m.pipe({g*.8,0,34},{g*1.2,70,21.8},.09,kSteel,kMetal,6); m.pipe({g*.8,0,34},{g*1.2,-15,19},.09,kSteel,kMetal,6); m.pipe({g*1.1,69,19.4},{g*1.1,69,7.4},.07,kSteel,kMetal,6); }
    m.turned({0,69,1.6},{0,0,1},{{0,0},{1.7,0},{2.5,1.2},{2.8,5.4},{3.1,5.5},{3.1,5.9},{2.5,5.9},{2.2,4.4}},22,kGraphite,kMetal); m.turned({0,69,6.1},{0,0,1},{{0,0},{2.4,0}},20,kHeat,kFire); m.block({0,69,7.5},{1.5,.18,.18},kSteel,kMetal); m.block({0,74.4,20.8},{.2,.2,.25},{1,.12,.05,1},kLamp);
    for (int i=0;i<9;++i) m.block({1.5,4+i*7.8,18.0+i*.27},{.10,.25,.10},kGlow,kLamp); return m;
}
/// Cast blocks in rows, the last ones still red.
inline Mesh blocks() {
    Mesh m; for (int j=0;j<4;++j) for (int i=0;i<7;++i) for (int k=0;k<((i*5+j*3)%4==0 ? 1 : 2);++k) { const double z=.55+k*1.15-.05; const bool hot=j==3 && i>3; m.block({(i-3)*3.3,(j-1.5)*4.6,z},{1.35,1.9,.55},kCast,kMetal,{1,0,0},{0,1,0},.14); if (hot && k==((i*5+j*3)%4==0 ? 0 : 1)) m.block({(i-3)*3.3,(j-1.5)*4.6,z+.54},{1.1,1.6,.03},{.75,.10,.015,1},kFire); }
    m.block({0,0,-3},{12.6,10,3.02},kBasalt,kPaint,{1,0,0},{0,1,0},.1); return m;
}
/// A table for craft that land, 26 m across, on struts.
inline Mesh table() {
    Mesh m; drum(m,{},{{11.5,3.4},{13,4.2},{13,5},{.01,5}},8,kPlate,kPaint,planet::kPi/8); drum(m,{0,0,.02},{{9.2,5},{9.2,5.01},{8.6,5.01},{8.6,5}},8,kSignal,kPaint,planet::kPi/8); m.block({0,0,5.02},{3.2,.45,.02},kSignal,kPaint); m.block({0,0,5.02},{.45,3.2,.02},kSignal,kPaint);
    for (int i=0;i<8;++i) { const double a=planet::kPi*i/4, c=std::cos(a), s=std::sin(a); m.pipe({c*10.4,s*10.4,3.8},{c*7,s*7,-9},.38,kGraphite,kMetal,10); m.pipe({c*10.4,s*10.4,3.6},{std::cos(a+.785)*7.9,std::sin(a+.785)*7.9,-3},.16,kGraphite,kMetal,7); m.block({c*12.3,s*12.3,5.12},{.22,.22,.12},kGlow,kLamp,{c,s,0},{-s,c,0}); }
    m.turned({0,0,-9},{0,0,1},{{2.4,0},{2.4,12.6}},14,kBasalt,kPaint); for (int i=0;i<18;++i) m.block({0,12.4+i*.62,4.6-i*.42},{1.3,.34,.05},kSteel,kMetal); return m;
}
/// Tanks of the gas the smelter lives on, three on one foot.
inline Mesh tanks() {
    Mesh m; m.block({0,0,-3.6},{11,4.6,4.1},kBasalt,kPaint,{1,0,0},{0,1,0},.15); for (int i=-1;i<=1;++i) { m.turned({i*7.,0,.5},{0,0,1},{{0,0},{3.0,0},{3.1,.3},{3.1,8},{2.6,9.2},{1.4,9.9},{0,10.1}},26,i ? kPlate : kRust,kPaint); for (double z:{2.6,5.4}) m.turned({i*7.,0,z},{0,0,1},{{3.1,0},{3.3,.04},{3.3,.3},{3.1,.34}},26,kGraphite,kMetal); m.pipe({i*7.,0,10.4},{i*7.,0,12},.22,kSteel,kMetal,8); }
    m.pipe({-7,0,12},{7,0,12},.24,kSteel,kMetal,8); m.pipe({7,0,12},{12,0,9},.24,kSteel,kMetal,8); m.pipe({12,0,9},{12,0,-6},.24,kSteel,kMetal,8); return m;
}
/// A lattice mast with lamps that look down.
inline Mesh beacon() { Mesh m; truss(m,{0,0,-7},{0,0,27},1.5,16,kSignal); for (int i=0;i<4;++i) { const double a=planet::kPi*i/2; const V o{std::cos(a),std::sin(a),0}; m.block(o*1.5+V{0,0,26.3},{.55,.18,.35},kGlow,kLamp,V{-o.y,o.x,0},o); m.pipe(V{0,0,26.6},o*1.4+V{0,0,26.6},.08,kSteel,kMetal,5); } m.block({0,0,27.4},{.16,.16,.25},{1,.12,.05,1},kLamp); return m; }

/// Its kinds go on where those of the camp end.
enum Kind { kFurnace=kKinds, kChimney, kFoundry, kBoom, kBlocks, kTable, kTanks, kBeacon, kEnd };
inline Mesh form(int k) { switch (k) { case kFurnace: return furnace(); case kChimney: return chimney(); case kFoundry: return foundry(); case kBoom: return boom(); case kBlocks: return blocks(); case kTable: return table(); case kTanks: return tanks(); default: return beacon(); } }
/// Where each stands, as in camp::plan(); at turn 0 the river runs past on the north side. kYard: metres of level rock it needs round its middle.
inline constexpr double kYard=96;
inline std::vector<Stand> plan(double turn) {
    std::vector<Stand> s; const double t=turn*planet::kPi/180, c=std::cos(t), q=std::sin(t); const auto put=[&](int k, double x, double y, double a) { s.push_back({camp::Kind(k),x*c-y*q,x*q+y*c,a+turn}); };
    put(kFurnace,0,8,0); put(kFoundry,0,-47,0); put(kChimney,-36,22,0); put(kChimney,-41,3,40); put(kChimney,-38,-16,80); put(kBoom,42,58,0); put(kBlocks,38,-50,90); put(kTable,52,-4,90); put(kTanks,-44,-52,90);
    put(kBeacon,24,34,20); put(kBeacon,-20,-4,60); put(kBeacon,20,-20,10); put(kBeacon,-62,34,45); put(kBeacon,66,-34,0); return s;
}

} // namespace genesis::world::camp::smelter
