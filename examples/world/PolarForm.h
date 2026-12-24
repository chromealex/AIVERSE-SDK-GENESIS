#pragma once
// The forms of a station on snow, counted from numbers: bodies like flat pebbles on legs with broad snowshoes, covered ways between them, a round
// hall under a dome, a sledge with fuel. They stand high and in a row across the wind, as stations in Antarctica do, so that it sweeps the snow out
// under them. The design is our own, every size is chosen here. Only CampForm.h includes it, for its mesh and its common things; Camp.h draws it all.

namespace genesis::world::camp {

inline constexpr Colour kShell{.60,.27,.045,.42}, kBelly{.10,.115,.13,.35}, kFrost{.74,.78,.82,.25};
inline constexpr double kClear=3.4;      // metres from the snow to the belly

/// A body lofted along x: half its length, width and height; ends rounded, the belly flatter than the back. A band of panes goes along both sides.
inline void pebble(Mesh& m, V mid, double L, double W, double H, int panes) {
    constexpr int kAlong=56, kRound=40;
    const auto at=[&](double u, double t) {      // u -1..1 along, t 0..2pi round
        const double e=std::pow(std::max(1-std::pow(std::fabs(u),3.4),0.),.42), c=std::cos(t), s=std::sin(t), p=.72;
        return mid+V{u*L,std::copysign(std::pow(std::fabs(c),p),c)*W*e,std::copysign(std::pow(std::fabs(s),p),s)*H*(s<0 ? .78 : 1.)*(.35+.65*e)*(e>0 ? 1 : 0)};
    };
    const auto across=[&](int i) { return -std::cos(planet::kPi*i/kAlong); };
    const auto normal=[&](double u, double t) { const double d=.004; const V a=at(std::min(u+d,.9999),t)-at(std::max(u-d,-.9999),t), b=at(u,t+.02)-at(u,t-.02); V n=unit(cross(a,b)); const V out=at(u,t)-mid; return dot(n,{out.x*.2,out.y,out.z})<0 ? n*-1. : n; };
    for (int i=0;i<kAlong;++i) for (int j=0;j<kRound;++j) {
        const double u0=across(i), u1=across(i+1), t0=2*planet::kPi*j/kRound, t1=2*planet::kPi*(j+1)/kRound, tm=(t0+t1)*.5, s=std::sin(tm);
        const Colour k=s<-.42 ? kBelly : s>.93 ? kFrost : kShell;
        const V p[4]{at(u0,t0),at(u1,t0),at(u1,t1),at(u0,t1)}; const double q[4][2]{{u0,t0},{u1,t0},{u1,t1},{u0,t1}}; std::uint32_t a=0;
        for (int e=0;e<4;++e) { const auto v=m.point(p[e],normal(std::clamp(q[e][0],-.985,.985),q[e][1]),k,kPaint,q[e][0]*L,q[e][1]*W); if (!e) a=v; }
        m.face(a,a+3,a+2,a+1);
    }
    for (int g=-1;g<=1;g+=2) for (int i=0;i<panes;++i) {      // each pane in its own frame, let into the side
        const double u=(i-(panes-1)*.5)*(1.18/panes), t=g>0 ? .30 : planet::kPi-.30; const V c=at(u,t), n=normal(u,t), X{1,0,0}, Y=unit(cross(n,X))*double(g);
        m.block(c+n*.01,{.50,.46,.05},kGraphite,kMetal,X,Y,.03); m.block(c+n*.045,{.42,.38,.03},i%3==1 ? Colour{.95,.66,.36,1} : kPane,i%3==1 ? kLamp : kGlass,X,Y,.02);
    }
    for (double u:{-.62,-.21,.21,.62}) for (int j=2;j<kRound/2-2;++j) { const double a=2*planet::kPi*j/kRound, b=2*planet::kPi*(j+1)/kRound; m.pipe(at(u,a)+normal(u,a)*.01,at(u,b)+normal(u,b)*.01,.035,kGraphite,kMetal,5); }      // seams of the shell
}
/// Two legs from one shoulder to one snowshoe, and the jack between them that lifts the body when the snow has grown.
inline void leg(Mesh& m, V shoulder, V foot) {
    const V d=foot-shoulder; for (int g=-1;g<=1;g+=2) m.pipe(shoulder+V{g*.75,0,0},foot+V{g*.12,0,.32},.12,kGraphite,kMetal,12);
    m.pipe(shoulder+d*.02,shoulder+d*.55,.17,kSteel,kMetal,14); m.pipe(shoulder+d*.5,foot+V{0,0,.3},.10,kFrost,kMetal,12); m.pipe(shoulder+d*.42+V{-.52,0,0},shoulder+d*.42+V{.52,0,0},.06,kGraphite,kMetal);
    m.block(foot+V{0,0,.12},{1.05,.62,.10},kGraphite,kMetal,{1,0,0},{0,1,0},.06); for (int g=-1;g<=1;g+=2) m.block(foot+V{g*1.12,0,.22},{.20,.60,.05},kGraphite,kMetal,unit({1,0,g*.7}),{0,1,0},.03);
    m.turned(foot+V{0,0,.02},{0,0,1},{{1.75,-.5},{1.25,.06},{.8,.13},{.3,.15}},20,kFrost,kCloth);      // snow blown against the shoe
}
/// A place to live or to work, 17 m long. deck: the stair is at its end.
inline Mesh pod(int panes, bool stair, bool lab) {
    Mesh m; constexpr double L=8.6, W=3.7, H=2.35; const V mid{0,0,kClear+H*.78}; pebble(m,mid,L,W,H,panes);
    for (int x=-1;x<=1;x+=2) for (int y=-1;y<=1;y+=2) leg(m,{x*4.6,y*1.9,kClear+.35},{x*5.3,y*3.5,0});
    for (int y=-1;y<=1;y+=2) m.pipe({-4.6,y*1.9,kClear+.25},{4.6,y*1.9,kClear+.25},.10,kGraphite,kMetal);
    if (lab) { m.turned({-2.6,0,mid.z+H-.12},{0,0,1},{{1.25,0},{1.25,.35},{1.12,.80},{.78,1.18},{.38,1.36},{0,1.42}},30,kFrost,kPaint); for (int i=0;i<4;++i) m.pipe({1.4+i*.9,.6,mid.z+H-.3},{1.4+i*.9,.6,mid.z+H+1.2+.4*(i%2)},.03,kSteel,kMetal,6); }
    else for (int i=0;i<3;++i) m.block({-2.4+i*2.4,0,mid.z+H+.02},{.95,.8,.03},kCell,kCells,{1,0,0},{0,1,0},.01);
    if (stair) { const double y=-W+.35, top=kClear+.75; m.block({5.2,y-.65,top-.05},{1.15,.75,.05},kSteel,kMetal); const V a{4.0,y-.65,top}, b{-.6,y-.65,.05}; for (int i=0;i<=14;++i) m.block(a+(b-a)*(i/14.),{.15,.62,.025},kSteel,kMetal,{1,0,0},{0,1,0},.008);
        for (int g=-1;g<=1;g+=2) { m.pipe(a+V{0,g*.64,0},b+V{0,g*.64,0},.05,kGraphite,kMetal); m.pipe(a+V{0,g*.64,1.0},b+V{0,g*.64,1.0},.025,kShell,kMetal,6); for (int i=0;i<=5;++i) { const V p=a+(b-a)*(i/5.)+V{0,g*.64,0}; m.pipe(p,p+V{0,0,1},.02,kSteel,kMetal,6); } }
        m.block({5.2,y+.12,top+1.05},{.55,.10,1.02},kGraphite,kPaint); m.block({5.2,y+.02,top+1.45},{.18,.03,.22},kPane,kGlass); m.block({5.2,y-.02,top+2.25},{.35,.05,.05},kGlow,kLamp); }
    return m;
}
/// The common hall: round, two floors, a belt of glass and a dome of it.
inline Mesh round() {
    Mesh m; const double z=kClear; m.turned({0,0,z},{0,0,1},{{0,0},{3.2,.05},{4.7,.55},{5.4,1.5},{5.55,2.2}},56,kBelly,kPaint); m.turned({0,0,z},{0,0,1},{{5.55,2.2},{5.60,2.9}},56,kShell,kPaint);
    m.turned({0,0,z},{0,0,1},{{5.52,2.9},{5.40,4.0}},56,kPane,kGlass); for (int i=0;i<28;++i) { const double t=2*planet::kPi*i/28; const V r{std::cos(t),std::sin(t),0}; m.pipe(r*5.54+V{0,0,z+2.88},r*5.42+V{0,0,z+4.02},.05,kGraphite,kMetal,6); }
    m.turned({0,0,z},{0,0,1},{{5.40,4.0},{5.50,4.1},{5.30,4.6},{4.5,5.3},{3.0,5.85},{2.7,5.90}},56,kShell,kPaint); m.turned({0,0,z},{0,0,1},{{2.7,5.88},{2.45,6.6},{1.8,7.2},{.9,7.55},{0,7.65}},36,{.05,.07,.085,.95},kGlass);
    for (int i=0;i<12;++i) { const double t=2*planet::kPi*i/12; const V r{std::cos(t),std::sin(t),0}; V a=r*2.71+V{0,0,z+5.88}; for (auto p:{std::array<double,2>{2.46,6.61},{1.81,7.21},{.91,7.56}}) { const V b=r*p[0]+V{0,0,z+p[1]}; m.pipe(a,b,.035,kGraphite,kMetal,5); a=b; } }
    for (int k=0;k<6;++k) { const double t=2*planet::kPi*(k+.5)/6; const V r{std::cos(t),std::sin(t),0}; leg(m,r*3.6+V{0,0,z+.45},r*5.6); } m.pipe({0,0,-.5},{0,0,z+.1},.75,kGraphite,kMetal,24); return m;
}
/// A covered way from one body to the next, 7 m, with folds that let the ends move.
inline Mesh way() {
    Mesh m; const V at{0,0,kClear+1.85}; m.pipe(at-V{2.2,0,0},at+V{2.2,0,0},1.15,kBelly,kPaint,28);
    for (int g=-1;g<=1;g+=2) { std::vector<std::array<double,2>> line; for (int i=0;i<=12;++i) line.push_back({i%2 ? 1.16 : 1.36,i*.11}); m.turned(at+V{g*2.1,0,0},{double(g),0,0},line,28,kGraphite,kRubber); for (double x:{-1.1,1.1}) m.turned(at+V{x,0,0},{0,double(g),0},{{0,1.12},{.33,1.12},{.33,1.18},{0,1.19}},18,kPane,kGlass); }
    return m;
}
/// Fuel on runners, as it is towed over the ice.
inline Mesh sledge() {
    Mesh m; for (int g=-1;g<=1;g+=2) { m.block({g*1.05,0,.06},{.16,3.1,.07},kGraphite,kMetal,{1,0,0},{0,1,0},.03); m.block({g*1.05,3.35,.32},{.16,.36,.05},kGraphite,kMetal,{1,0,0},unit({0,1,.75}),.02); for (double y:{-2.2,0.,2.2}) m.pipe({g*1.05,y,.18},{g*.7,y,.62},.06,kSteel,kMetal); }
    m.block({0,0,.66},{1.15,2.9,.06},kGraphite,kMetal); for (int g=-1;g<=1;g+=2) { m.turned({g*.58,-2.6,1.24},{0,1,0},{{0,0},{.35,.04},{.52,.18},{.54,.35},{.54,4.85},{.52,5.02},{.35,5.16},{0,5.2}},24,g<0 ? kShell : kFrost,kPaint); for (double y:{-1.7,1.7}) m.turned({g*.58,y,1.24},{0,1,0},{{.54,0},{.57,0},{.57,.09},{.54,.09}},24,kSteel,kMetal); }
    m.pipe({-1.0,3.5,.5},{0,5.3,.35},.04,kSteel,kMetal); m.pipe({1.0,3.5,.5},{0,5.3,.35},.04,kSteel,kMetal); return m;
}
/// A line of flags leads home when nothing else is seen.
inline Mesh flag() { Mesh m; m.pipe({0,0,-.6},{0,0,2.5},.022,kGraphite,kMetal,6); for (int i=0;i<4;++i) { const auto y=[](int k) { return .05*std::sin(k*1.9)*k; }; m.quad({i*.17,y(i),2.05},{(i+1)*.17,y(i+1),2.05},{(i+1)*.17,y(i+1),2.42},{i*.17,y(i),2.42},kShell,kCloth); } return m; }
} // namespace genesis::world::camp
