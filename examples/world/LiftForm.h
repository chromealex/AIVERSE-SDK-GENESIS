#pragma once
// What peoples who do not ride on fire build to reach space (src/Ascent.h counts whether it can be): the foot of a thread that hangs from the sky, the mouth
// of a river of iron that carries itself, a field of flowers that shine on a bladder. The make of each follows from the craft of the people (RocketForm.h).
// No model is loaded. Metres, x along the way up over the ground, z up; a craft has its nose along +z and its belly to +x.
#include "../../src/Ascent.h"
#include "RocketForm.h"
#include "Footing.h"

namespace genesis::world::rocket {
namespace ascent=aiverse::genesis::ascent;

struct Lift {
    /// What stands on the ground goes up and down with it: a place, and the points of `base` that hold on to it with a share of 0..1.
    struct Root { double x=0, y=0; std::uint32_t from=0, to=0; double tall=0; };      // tall: over so many metres its hold grows weak; 0: all of it moves
    std::vector<Root> roots; void root(V at, std::size_t from, double tall=0) { roots.push_back({at.x,at.y,std::uint32_t(from),std::uint32_t(base.points.size()),tall}); }
    /// Points that lie on the ground each by itself: hardened ground, tracks, banks.
    struct Drape { std::uint32_t from=0, to=0; }; std::vector<Drape> drapes; void drape(std::size_t from) { drapes.push_back({std::uint32_t(from),std::uint32_t(base.points.size())}); }
    ascent::Ascent go; ascent::Belt belt; Mesh base, craft, bladder; std::vector<V> lights;      // lights: where the beam leaves the ground
    double deck=0, reach=0, length=0, width=0;      // of the craft; deck: how high its middle stands before it goes
    double rope=0, apart=0, near=0;                 // half the width of a thread or a tube, how far two of them stand apart, how far the mesh reaches along it
};

/// What a craft has at hand while nobody has counted the stuffs of its planet.
inline ascent::Means meansOf(Craft c) { ascent::Means m; if (c==Craft::Spun) m.fibre={}; if (c==Craft::Cast || c==Craft::Carved) { m.metal=1; m.film=0; } return m; }

/// How much of what is seen at a point is loose soil of the place, 0..1: goes to the shader as dirt (kGround).
inline void soiled(Mesh& m, std::size_t from, const std::function<double(V)>& how) { m.settle(); for (auto i=from;i<m.points.size();++i) m.light[i][2]=std::uint8_t(std::clamp(how({m.points[i].x,m.points[i].y,m.points[i].z}),0.,1.)*255); }
/// What was made since `from` and `faces` stands in the ground, not on it: soil lies in a ragged bank round every part that goes in, stones and what broke off about it.
/// gates: ways in. Call it before root(): the bank then lies on the ground point by point, the wall goes up and down with its middle.
inline void sit(Lift& o, const Taste& t, V at, std::size_t from, std::size_t faces, double tall=0, std::vector<footing::Gate> gates={}, double high=1.5, double wide=4.2, int most=1500, std::vector<footing::Edge> feet={}) {
    Mesh& m=o.base; m.settle(); const std::vector<std::uint32_t> own(m.index.begin()+std::ptrdiff_t(faces),m.index.end()); footing::Ask a; a.seed=t.seed*131u+std::uint32_t(from); a.high=high; a.wide=wide; a.step=.8; a.dip=.7; a.most=most; a.gates=std::move(gates); const auto end=m.points.size();
    a.feet=std::move(feet); if (a.feet.empty()) a.feet=footing::contours(own,[&](std::uint32_t i) { const auto& p=m.points[i]; return footing::P{p.x,p.y,p.z}; },.15,.5); o.root(at,from,tall); if (a.feet.empty()) return;
    for (auto i=from;i<end;++i) { const auto& p=m.points[i]; if (p.z>7) continue; const double k=footing::near(a,p.x,p.y,p.z,2.6); if (k>.02) m.light[i][2]=std::uint8_t(std::lround(255*(.62+.38*k))); }
    const auto s=footing::skirt(a); const auto base=std::uint32_t(m.points.size()); for (const auto& g:s.points) { m.lit(g.open,0,1,g.trod); m.point({g.at.x,g.at.y,g.at.z},{g.n.x,g.n.y,g.n.z},g.what==footing::kWall ? t.hull : mix(t.second,{.22,.19,.16,.15},.75),camp::Stuff(g.what==footing::kSoil ? kEarth : g.what==footing::kStone ? kCut : t.stuff()),g.u,g.v); m.settle(); } for (auto i:s.index) m.index.push_back(base+i); o.drape(base); m.lit(1,0,.3,0);
}
/// Ground made hard round the middle. It has no edge: it follows every rise, thins out in tongues and goes under the soil that the wind has laid on it.
inline void floor(Lift& o, const Taste& t, double A, double lumps) {
    Mesh& m=o.base; const auto had=m.points.size(); const Colour g=mix({.30,.27,.24,.2},t.hull,.45); const auto edge=[&](double w) { return 1+lumps*(.9*std::sin(w*3+t.phase*9)+.7*std::sin(w*7+2)+.5*std::sin(w*13+t.phase*31)); };
    m.lit(1,0,0,0); hide(m,176,54,0,[&](double a, double k) { const double w=2*kPi*a, r=(1-k)*A*1.25*edge(w), q=r/(A*edge(w)); return V{r*std::cos(w),-r*std::sin(w),.32-.22*ramp(.55,1.,q)-1.1*ramp(1.,1.25,q)+.10*hamlet::noise({r*std::cos(w)*.21,r*std::sin(w)*.21,1.5},t.seed)}; },[&](double, double k) { return t.craft==Craft::Spun && fold(k*9)<.10 ? t.second : g; },kGround,2*kPi*A,A);
    soiled(m,had,[&](V p) { const double r=std::sqrt(p.x*p.x+p.y*p.y), q=r/(A*edge(std::atan2(-p.y,p.x))); return ramp(.42,1.02,q+.16*hamlet::noise({p.x*.05,p.y*.05,4.},t.seed)+.08*hamlet::noise({p.x*.22,p.y*.22,9.},t.seed)); }); o.drape(had);
}
/// A way worn by those who work here, from a to b: darker soil, two ruts, soft edges.
inline void track(Lift& o, const Taste& t, V a, V b, double half, double bend) {
    Mesh& m=o.base; const auto had=m.points.size(); const V d=b-a; const double L=std::sqrt(d.x*d.x+d.y*d.y); if (L<4) return; const V u{d.x/L,d.y/L,0}, v{-u.y,u.x,0}; const int n=std::clamp(int(L/3),4,160), c=10; m.lit(1,0,1,0);
    hide(m,c,n,0,[&](double q, double k) { const double y=(.5-q)*2*half; const V p=a+u*(L*k)+v*(y+bend*std::sin(kPi*k)+1.1*hamlet::noise({L*k*.05,a.x*.1,2.},t.seed)); return V{p.x,p.y,std::fabs(q-.5)>.49 || k<=0 || k>=1 ? -.25 : .11}; },[&](double q, double) { const double e=std::fabs(q-.5)*2; return Colour{1-e,e>.30 && e<.66 ? 1. : 0.,1,.1}; },kTrack,2*half,L); o.drape(had);
}
/// What work leaves behind: lumps, half sunk, thicker near its middle.
inline void rubble(Lift& o, const Taste& t, V at, double r0, double r1, int n, double size, unsigned salt) {
    Mesh& m=o.base; for (int i=0;i<n;++i) { const auto roll=[&](unsigned k) { return dice(t.seed*7u+salt+unsigned(i)*13u,k); }; const double a=2*kPi*roll(1), q=r0+(r1-r0)*std::pow(roll(2),1.7), s=size*(.25+std::pow(roll(3),4.)*1.6); const V c{at.x+q*std::cos(a),at.y+q*std::sin(a),-s*.35}; const auto had=m.points.size(); m.lit(1,0,.75,0);
        hide(m,9,6,2,[&](double u, double k) { const double w=2*kPi*u, b=kPi*(1-k); const V e{std::sin(b)*std::cos(w),std::sin(b)*std::sin(w),std::cos(b)}; const double f=s*(1+.55*hamlet::noise({e.x*1.7+i*3.1,e.y*1.7,e.z*1.7+i},t.seed)); return c+V{e.x*f*(1+.5*roll(4)),e.y*f,e.z*f*.75}; },[&](double, double) { return mix(mix(t.second,{.24,.20,.17,.2},.6),t.hull,roll(5)*.4); },kCut,s*6,s*3); o.root({c.x,c.y,0},had); }
}
/// A round door with a lit room behind it, as high as those who go through it, and the worn soil before it. dir: outwards.
inline void door(Lift& o, const Taste& t, V at, V dir) {
    Mesh& m=o.base; m.lit(1,0,.5,0); m.turned(at+V{0,0,1.25}-dir*2.4,dir,{{1.9,0},{1.85,2.6},{1.60,2.9},{1.36,2.75},{1.30,2.0}},22,t.second,as(t.stuff())); m.lit(1,0,0,0); m.turned(at+V{0,0,1.25}-dir*.5,dir,{{1.33,0},{0,.02}},18,t.glow*.8,as(kLamp));
}
/// A beast of burden without a head: a low body on six legs, a load on its back, five metres long. Beside it one sees how large all else is.
inline void porter(Lift& o, const Taste& t, V at, double turn, int k) {
    Mesh& m=o.base; const auto had=m.points.size(); const V f{std::cos(turn),std::sin(turn),0}, s{-f.y,f.x,0}; m.lit(1,0,.45,0); body(m,t,{at-f*2.7+V{0,0,1.55},f,5.4,.95,1,kPod,k,26,20}); for (int i=0;i<3;++i) for (int g:{-1,1}) { const V a=at+f*(-1.5+1.5*i)+s*(g*.7)+V{0,0,1.5}; limb(m,t,[&](double q) { return a+s*(g*(1.5*std::sin(kPi*q*.62)))+V{0,0,.55*std::sin(kPi*q)-1.75*q*q}+f*(.35*std::sin(i*2.+g)*q); },[&](double q) { return .17*(1.25-.7*q); },f,10,7); }
    if (k%3) { const Colour c=k%2 ? t.accent : t.second; for (int i=0;i<2;++i) body(m,t,{at+f*(-1.5+1.6*i)+V{0,0,2.35},{0,0,1},1.5,.75,1,kPod,k+i,16,10}); (void)c; } m.lit(1,0,0,0); for (int g:{-1,1}) m.turned(at+f*2.45+s*(g*.38)+V{0,0,1.75},f,{{.16,0},{.12,.10},{0,.14}},8,t.glow,as(kLamp)); o.root({at.x,at.y,0},had);
}

/// The foot of the thread. It pulls upward, so the ground holds it down: cords from a ring in the air to anchors all round, and webs between them.
inline void threadFoot(Lift& o, const Taste& t) {
    Mesh& m=o.base; const auto from=[&](double sky, double dirt) { m.lit(sky,0,dirt,0); }; const auto roll=[&](unsigned i) { return dice(t.seed,1200+i); };
    o.rope=.95; o.near=2600; o.length=34; o.width=17; const double H=330, ring=17, out=300; o.reach=out*1.05; o.deck=30; floor(o,t,74,.09);
    // The rope: seven strands laid round each other.
    from(1,0); for (int j=0;j<7;++j) { const double r=j<6 ? .62 : 0, a0=j*kPi/3; limb(m,t,[&](double k) { const double z=o.near*std::pow(std::max(k,0.),1.8)-1, a=a0+z*.045; return V{r*std::cos(a),r*std::sin(a),z}; },[&](double) { return .34; },{1,0,0},420,7,.1); }
    // The ring, woven of many turns, and those who live in it.
    from(1,.1); hide(m,150,18,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=5.2*(1+.10*std::sin(w*14+b*3)); return V{(ring+4+q*std::cos(b))*std::cos(w),(ring+4+q*std::cos(b))*std::sin(w),H+q*1.5*std::sin(b)}; },[&](double a, double k) { const double q=fold(a*14+k*3); return q<.2 ? t.accent : q<.5 ? t.second : t.hull; },t.stuff(),2*kPi*ring,33);
    const int n=26; const auto foot=[&](int i) { const double a=2*kPi*i/n, q=out*(.86+.28*roll(unsigned(i))); return V{q*std::cos(a),q*std::sin(a),0}; }; const auto along=[&](int i, double k) { const V f=foot((i%n+n)%n); const double a=2*kPi*i/n; const V top{(ring+7)*std::cos(a),(ring+7)*std::sin(a),H-4}; V p=f*(1-k)+top*k; const double sag=std::sin(kPi*k); p.z=H*(k*.80+.20*k*k)-4*k; p=p*1.; p.x*=1-.16*sag; p.y*=1-.16*sag; return p; };
    for (int i=0;i<n;++i) { const auto had=m.points.size(), tri=m.index.size(); from(1,.2); limb(m,t,[&](double k) { return along(i,k); },[&](double k) { return 1.7-.7*k+2.*std::pow(1-k,14.); },{0,0,1},56,10,.6);
        const V f=foot(i), in=unit(f*-1.); from(.9,.6); body(m,t,{f-V{0,0,5},unit(V{0,0,1}+in*.8),26+8*roll(unsigned(60+i)),7+3*roll(unsigned(90+i)),1,kPod,i,34,24});
        // Webs from cord to cord, tighter towards the top; every third gap is left open as a way in.
        from(1,.1); for (int j=1;j<15;++j) { const double k=.10+.88*std::pow(j/15.,.9); if (i%3==0 && k<.42) continue; const V a=along(i,k), b=along(i+1,k); V was=a; for (int s=1;s<=6;++s) { const double q=s/6.; V p=a*(1-q)+b*q; p.z-=std::sqrt(dot(b-a,b-a))*.13*std::sin(kPi*q); cord(m,was,p,.36,j%4==0 ? t.accent : t.second,kWeave); was=p; } if (j<14) { const double k2=.10+.88*std::pow((j+1)/15.,.9); V p=(a+b)*.5; p.z-=std::sqrt(dot(b-a,b-a))*.13; V u=(along(i,k2)+along(i+1,k2))*.5; u.z-=std::sqrt(dot(along(i,k2)-along(i+1,k2),along(i,k2)-along(i+1,k2)))*.13; cord(m,p,u,.26,t.second,kWeave); } }
        sit(o,t,f,had,tri,H*.8,{},2.4,6.5,1900); if (i%3==0) track(o,t,f*1.35,f*.12,2.4,9*(roll(unsigned(150+i))-.5)); if (i%4==0) porter(o,t,f*(.45+.35*roll(unsigned(170+i)))+V{4,3,0},2*kPi*i/n+(i%8 ? 0 : kPi),i); if (i%3!=0) { const V e{std::cos(2*kPi*(i+.5)/n),std::sin(2*kPi*(i+.5)/n),0}; const auto was=m.points.size(), w2=m.index.size(); const V q=e*(out*.90); door(o,t,q,e); sit(o,t,q,was,w2,0,{{q.x+e.x*2,q.y+e.y*2,4}},.8,2.4,900); }
        // Cloth stretched between two cords: roofs of those who live at the foot.
        if (i%3!=0) { const auto c0=m.points.size(), c1=m.index.size(); const double lo=.001, hi=.24+.16*roll(unsigned(120+i)); const auto at=[&](double u, double k) { const double q=lo+(hi-lo)*k, w=.06+.88*u; const V a=along(i,q), b=along(i+1,q); V p=a*(1-w)+b*w; p.z-=std::sqrt(dot(b-a,b-a))*.10*std::sin(kPi*w)-.6-3.4*std::pow(1-k,7.); return p; }; for (int g:{0,1}) hide(m,18,22,0,[&](double a, double k) { V p=at(g ? 1-a : a,k); if (g) p.z-=.22; return p; },[&](double a, double k) { return fold(k*5)<.16 ? t.accent : fold(a*7)<.12 ? t.second : t.hull; },kWeave,26,60); m.lit(1,0,0,0); for (int e=0;e<9;++e) { const double u=.15+.7*roll(unsigned(200+i*9+e)), k=.1+.8*roll(unsigned(500+i*9+e)); const V p=at(u,k), nn=unit(cross(at(u+.02,k)-at(u-.02,k),at(u,k+.02)-at(u,k-.02))); m.turned(p+nn*.2,nn,{{.8,0},{.6,.4},{0,.5}},9,t.glow,as(kLamp)); } std::vector<footing::P> line; for (int e=0;e<=14;++e) { const V p=at(.02+.96*e/14.,.02); line.push_back({p.x,p.y,0}); } sit(o,t,f,c0,c1,H*.8,{},1.7,4.6,1300,footing::along(line,.35)); } }
    rubble(o,t,{},60,330,170,1.1,9000);
    // Lamps up the rope, for those who come down at night.
    m.lit(1,0,0,0); for (int j=1;j<30;++j) { const double z=H+30+j*j*2.6; m.turned({1.2,0,z},{1,0,0},{{.5,0},{.4,.3},{0,.45}},8,t.glow,as(kLamp)); }
    // The craft: three cocoons about the rope, held by hoops, with hands above and below that climb it. Its middle at z=0.
    Mesh& c=o.craft; const double L=o.length; for (int j=0;j<3;++j) { const double a=2*kPi*j/3; const V x{std::cos(a),std::sin(a),0}; c.lit(1,0,.1,0); Taste u=t; u.phase=fold(t.phase+j*.31); const Shape p{x*5.0-V{0,0,L*.40},{0,0,1},L*.80,3.5,1,kPod,j,56,50}; body(c,u,p); eyes(c,u,p,8,4,.25,.8,.42); for (int g:{-1,1}) limb(c,t,[&](double k) { return x*(5.0*(1-k)+1.3*k)+V{0,0,g*(L*.36+L*.14*std::sin(kPi*k*.5))}; },[&](double k) { return .55*(1.2-.5*k); },{-x.y,x.x,0},14,10); }
    for (double z:{-.28,-.10,.08,.26}) { c.lit(1,0,.1,0); hide(c,80,10,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=7.7+.9*std::cos(3*w); return V{(q+.36*std::cos(b))*std::cos(w),(q+.36*std::cos(b))*std::sin(w),z*L+.5*std::sin(b)}; },[&](double a, double) { return fold(a*24)<.3 ? t.accent : t.second; },kWeave,48,2); }
    for (int g:{-1,1}) { c.lit(1,0,.1,0); body(c,t,{{0,0,g*L*.42},{0,0,double(g)},L*.10,2.1,1,kTrunk,3,36,10}); for (int j=0;j<6;++j) { const double a=2*kPi*(j+.5)/6; const V x{std::cos(a),std::sin(a),0}; limb(c,t,[&](double k) { return x*(2.0+1.5*std::sin(kPi*k)-.7*k)+V{0,0,g*(L*.50+4.5*k)}; },[&](double k) { return .34*(1.2-.6*k); },{-x.y,x.x,0},12,8); } }
}

/// The mouth of the river: a throat poured of molten ground, out of which two tubes rise and go on without anything under them.
inline void riverMouth(Lift& o, const Taste& t) {
    Mesh& m=o.base; const auto from=[&](double sky, double dirt) { m.lit(sky,0,dirt,0); }; const auto roll=[&](unsigned i) { return dice(t.seed,1300+i); }; const double s0=o.belt.slope(0), x0=70; o.rope=2.5; o.apart=9.4; o.near=3600; o.length=44; o.width=12; o.reach=260;
    const auto tube=[&](double x, double y) { return V{x,y,o.belt.high(x)+4}; }; const V d=unit(V{1,0,s0}), n{-d.z,0,d.x}; o.deck=tube(0,0).z+9.2;
    floor(o,t,118,.10);
    // The throat: thick lips on a neck that comes out of the ground, open under the way of the craft.
    { from(.95,.5); const V a=V{-34,0,-26}; const double len=112; const auto lip=[&](double k) { return 25*(1.10-.42*std::sin(kPi*std::pow(k,.8)*.86))+7*std::pow(k,9.); }; for (int g:{1,0}) hide(m,150,56,0,[&](double q, double k) { const double w=2*kPi*(g ? q : -q)+kPi/2, r=(lip(k)-(g ? 0 : 3.2+2*(1-k)))*(1+(g ? 1 : .6)*(section(t,q,k,1.6)-1))+(g ? 0 : 1.2*std::pow(k,8.)); return a+d*(len*k+(g ? 0 : std::sin(kPi*k)*.0))+V{0,1,0}*(r*std::cos(w))+n*(r*std::sin(w)); },[&](double q, double k) { return g ? paint(t,q,k,0) : mix({.05,.035,.03,.5},t.glow*.55,.5*std::pow(k,2.)*ramp(.80,1,std::fabs(fold(q*t.lobes)-.5)*2)); },g ? kGlaze : kBurnt,150,len);
        hide(m,150,8,0,[&](double q, double k) { const double w=2*kPi*q+kPi/2, r0=lip(1)*(1+1.6*(section(t,q,1,1)-1)), r1=(lip(1)-3.2)*(1+.6*(section(t,q,1,1.6)-1))+1.2, r=r0+(r1-r0)*k; return a+d*(len+2.2*std::sin(kPi*k))+V{0,1,0}*(r*std::cos(w))+n*(r*std::sin(w)); },[&](double q, double) { return paint(t,q,.9,0); },kGlaze,150,4); }
    // The two tubes with their collars: every collar holds the river and is held by it. Seams glow where the iron runs close behind them.
    for (int g:{-1,1}) { from(1,.05); const double y=g*o.apart/2; hide(m,26,900,0,[&](double q, double k) { const double x=-30+(o.near+30)*std::pow(k,1.55), w=-2*kPi*q; const V c=x<0 ? V{x,y,4+x*s0} : tube(x,y); const double sl=x<0 ? s0 : o.belt.slope(x), l=std::sqrt(1+sl*sl); const V u{-sl/l,0,1/l}; const double ringed=std::exp(-std::pow((fold(x/24.)-.5)*24/1.3,4.)), r=o.rope*(.80+.42*ringed); return c+V{0,1,0}*(r*std::cos(w))+u*(r*std::sin(w)); },[&](double q, double k) { const double x=-30+(o.near+30)*std::pow(k,1.55), ringed=std::exp(-std::pow((fold(x/24.)-.5)*24/1.6,4.)); return mix(mix(t.second,{.32,.22,.15,.85},.6),t.hull,ringed); },kGlaze,2*kPi*o.rope,o.near);
        // glowing seams
        m.lit(1,0,0,0); for (int j=0;j<150;++j) { const double x=x0+j*24+.0; const V c=tube(x,y); const double sl=o.belt.slope(x), l=std::sqrt(1+sl*sl); const V f{1/l,0,sl/l}, u{-sl/l,0,1/l}; for (int e=0;e<8;++e) { const double w=2*kPi*(e+.5)/8; const V p=V{0,1,0}*std::cos(w)+u*std::sin(w); m.block(c+p*(o.rope*.80),{3.6,.10,.07},t.glow*.9,as(kLamp),f,unit(cross(p,f)),0); } } }
    // Yokes from tube to tube.
    from(1,.1); for (int j=0;j<75;++j) { const double x=80+j*48; const V c=tube(x,0); limb(m,t,[&](double k) { return c+V{0,(k-.5)*o.apart,-2.6*std::sin(kPi*k)}; },[&](double) { return .55; },{1,0,0},10,8,.4); }
    // Stays against the wind, only as far as the wind is strong.
    for (int j=0;j<5;++j) for (int g:{-1,1}) { const double x=170+j*135; const auto had=m.points.size(), tri=m.index.size(); const V c=tube(x,g*o.apart/2); cord(m,c,{x-20,g*(70+j*42.),-3},.22,t.second,kGlaze); from(.9,.5); body(m,t,{{x-20,g*(70+j*42.),-7},{0,-.3*g,1},16,4.2,1,kPod,j,26,14}); sit(o,t,{x-20,g*(70+j*42.),0},had,tri,c.z); from(1,.1); }
    // Horns that give off the heat of the river, hot at the root.
    for (int i=0;i<7;++i) for (int g:{-1,1}) { const auto had=m.points.size(), tri=m.index.size(); const double h=(74-7*i)*(.85+.3*roll(unsigned(i*2+g+1))), x=34-i*25., y=g*(40+i*5.); from(1,.3); limb(m,t,[&](double k) { return V{x-h*.30*k*k,y+g*h*(.42*std::sin(kPi*k*.55)-.30*k*k*k),h*k-3}; },[&](double k) { return (5.4-.3*i)*(1.15*std::pow(1-k,.8)+.05); },{1,0,0},40,26,1.4); m.lit(1,0,0,0); for (int e=0;e<4;++e) { const double k=.08+.10*e; const V p{x-h*.30*k*k,y+g*h*(.42*std::sin(kPi*k*.55)),h*k-3}; m.block(p+V{0,-g*(5.4-.3*i)*(1.05*std::pow(1-k,.8)),0},{.25,.22,h*.035},t.glow,as(kLamp)); } sit(o,t,{x,y,0},had,tri,0,{},2.2,6); }
    // The buried way back: a spine of ribs over the turn of the river under the ground.
    for (int i=0;i<13;++i) { const auto had=m.points.size(), tri=m.index.size(); const double x=-58-i*21., r=21-1.15*i; from(.9,.6); limb(m,t,[&](double k) { const double w=kPi*k; return V{x+4*std::sin(w),r*std::cos(w)*1.15,r*std::sin(w)*.95-3}; },[&](double k) { return 1.5+1.6*std::sin(kPi*k); },{1,0,0},40,14,1.2); sit(o,t,{x,0,0},had,tri,0,{},1.9,5); } { const auto had=m.points.size(); from(.7,.6); hide(m,60,60,0,[&](double q, double k) { const double w=kPi*(1.15-1.3*q), r=(18-13.5*k)*(1+.02*std::sin(k*160)); return V{-46-268*k,r*1.1*std::cos(w),r*.86*std::sin(w)-3}; },[&](double q, double k) { return mix(t.hull,t.second,.5+.5*std::sin(k*40+q*3)); },kGlaze,50,270); o.drape(had); }
    // Houses of those who tend it: drops of glass on the flank.
    for (int i=0;i<9;++i) { const double a=1.9+i*.33, q=64+18*roll(unsigned(40+i)); const V c{q*std::cos(a)+18,(i%2 ? 1 : -1)*q*std::sin(a),-2}; const auto had=m.points.size(), tri=m.index.size(); from(1,.4); const Shape h{c,{0,0,1},9+7*roll(unsigned(60+i)),6+3*roll(unsigned(80+i)),1,kPod,i,40,24}; body(m,t,h); eyes(m,t,h,9,2,.42,.75,.55); { const V e=unit(V{c.x-18,c.y,0}*-1.); const V q{c.x+e.x*h.r*.93,c.y+e.y*h.r*.93,0}; door(o,t,q,e); sit(o,t,c,had,tri,0,{{q.x+e.x*2,q.y+e.y*2,4.5}}); } track(o,t,{c.x,c.y,0},{18,(c.y>0 ? 1. : -1.)*30,0},2.2,7*(roll(unsigned(120+i))-.5)); }
    rubble(o,t,{-20,0,0},70,210,190,1.6,9000); rubble(o,t,{-150,0,0},16,60,90,2.2,12000); for (int i=0;i<7;++i) porter(o,t,{60+34.*i*(i%2 ? -1. : .6),(i%2 ? 1. : -1.)*(48+9*i),0},i*.9,i); track(o,t,{-330,60,0},{40,44,0},3.2,18); track(o,t,{260,-90,0},{-30,-46,0},3.2,-14);
    // The craft: a drop with two arms that hold on to the field of the tubes; its middle at z=0, its belly to +x.
    Mesh& c=o.craft; const double L=o.length; c.lit(1,0,.08,0); const Shape nose{{0,0,-L*.10},{0,0,1},L*.60,4.8,1,kTip,0,84,60}; body(c,t,nose); eyes(c,t,nose,t.lobes*2,2,.12,.42,.55); body(c,t,{{0,0,-L*.09},{0,0,-1},L*.41,4.8,1,kTip,1,84,40});
    for (int g:{-1,1}) { for (double z:{-.24,.16}) { c.lit(1,0,.1,0); limb(c,t,[&](double k) { return V{1.8+6.2*k,g*(2.4+(o.apart/2+1.6-2.4)*std::sin(kPi*k*.5)),L*z-1.5*k}; },[&](double k) { return 1.5-.6*k; },{0,0,1},14,12); } c.lit(1,0,.1,0); limb(c,t,[&](double k) { return V{7.4-1.2*std::sin(kPi*k),g*(o.apart/2+1.),L*(-.40+.72*k)}; },[&](double k) { return .4+.9*std::pow(std::sin(kPi*k),.5); },{0,1,0},40,14); limb(c,t,[&](double k) { return V{-3.4-4.6*k*k,g*(2.+1.8*k),L*(-.18-.34*k)}; },[&](double k) { return .1+1.1*(1-k); },{0,1,0},20,12); }
    c.lit(1,0,0,0); for (int j=0;j<14;++j) { const double k=.06+j*.055; for (int g:{-1,1}) c.block({8.7-1.2*std::sin(kPi*k),g*(o.apart/2+1.),L*(-.40+.72*k)},{.05,.22,.42},t.glow,as(kLamp)); }
}

/// A field of flowers that turn what they have drunk by day into a beam, and in the middle a cradle where bladders grow full.
inline void beamField(Lift& o, const Taste& t) {
    Mesh& m=o.base; const auto from=[&](double sky, double dirt) { m.lit(sky,0,dirt,0); }; const auto roll=[&](unsigned i) { return dice(t.seed,1400+i); }; o.length=24; o.width=15; o.deck=15; o.reach=430; floor(o,t,64,.12); const double B=o.go.wide;
    // The cradle: ribs that bend round the bladder and open when it goes.
    for (int i=0;i<9;++i) { const double a=2*kPi*(i+.5)/9; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}; const double h=B*(.85+.35*roll(unsigned(i))); const auto had=m.points.size(), tri=m.index.size(); from(1,.3); limb(m,t,[&](double k) { return x*(20+B*.52*std::sin(kPi*(.10+.62*k)))+y*(4*std::sin(k*3+i))+V{0,0,h*k-2}; },[&](double k) { return (3.0*std::pow(1-k,.7)+.12)*(1+.5*std::pow(1-k,8.)); },y,48,20,1.3); for (int g=0;g<3;++g) { const double k=.25+.2*g; const V p=x*(20+B*.52*std::sin(kPi*(.10+.62*k)))+y*(4*std::sin(k*3+i))+V{0,0,h*k-2}; body(m,t,{p,unit(x*.8+V{0,0,.7}+y*(g%2 ? .5 : -.5)),5.5-g,1.7-.35*g,1,kPod,g,22,16}); } sit(o,t,x*(20+B*.16),had,tri,0,{},1.8,5); }
    rubble(o,t,{},45,330,260,.8,9000);
    { from(1,.2); for (int j=0;j<5;++j) { const double a=2*kPi*j/5+.2; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}; limb(m,t,[&](double k) { return x*(15*(1-k)+4.6*k)+V{0,0,6.5*std::sin(kPi*k*.62)}; },[&](double k) { return 1.5*(1.2-.7*k); },y,18,14); } }
    // Bodies where water is kept and hydrogen is breathed out, and those who tend the field.
    for (int i=0;i<7;++i) { const double a=2*kPi*(i+.15)/7, q=B*.52+38+9*roll(unsigned(20+i)); const V c{q*std::cos(a),q*std::sin(a),-4}; const auto had=m.points.size(), tri=m.index.size(); from(1,.3); const Shape p{c,{0,0,1},24+10*roll(unsigned(30+i)),9+3*roll(unsigned(40+i)),1,kPod,i,56,40}; body(m,t,p); eyes(m,t,p,11,2,.45,.72,.55); limb(m,t,[&](double k) { return c*(1-.62*k)+V{0,0,5+5*std::sin(kPi*k)}; },[&](double k) { return 1.5-.6*k; },{0,0,1},24,12); { const V e=unit(V{c.x,c.y,0}); const V q{c.x+e.x*p.r*.95,c.y+e.y*p.r*.95,0}; door(o,t,q,e); sit(o,t,c,had,tri,0,{{q.x+e.x*2,q.y+e.y*2,4.5}}); } track(o,t,{c.x*3.6,c.y*3.6,0},{c.x*.25,c.y*.25,0},2.2,16*(roll(unsigned(50+i))-.5)); porter(o,t,{c.x*1.55+5,c.y*1.55-4,0},std::atan2(c.y,c.x)+(i%2 ? kPi : 0),i); }
    // The flowers, in the order seeds stand in a head.
    const int n=820; for (int i=0;i<n;++i) { const double q=std::sqrt(double(i)/n)*330+B*.52+60, a=i*2.39996; const V c{q*std::cos(a),q*std::sin(a),-3}; const auto had=m.points.size(); const double h=6+13*roll(unsigned(100+i)), r=(4.2+3.6*std::pow(roll(unsigned(700+i)),1.6)), sway=1.6*(roll(unsigned(1300+i))-.5); from(.8,.5); limb(m,t,[&](double k) { return c+V{sway*std::sin(k*2.6),sway*std::cos(k*2),(h+3)*k}; },[&](double k) { return .85-.45*k+.6*std::pow(k,8.); },{1,0,0},6,6,.6);
        const V z=c+V{sway*std::sin(2.6),sway*std::cos(2.),h+2.6}; const double ph=roll(unsigned(1900+i))*6; const int petals=7+int(roll(unsigned(2500+i))*3); from(1,.05);
        for (int g:{0,1}) hide(m,28,4,0,[&](double u, double k) { const double w=2*kPi*(g ? -u : u), pet=.80+.20*std::pow(std::fabs(std::cos(w*petals/2+ph)),.6), e=r*k*(1+(pet-1)*ramp(.45,1,k)); return z+V{e*std::cos(w),e*std::sin(w),e*e/r*.62-(g ? 0 : .16)+.35*std::sin(w*petals+ph)*ramp(.6,1,k)}; },[&](double u, double k) { return g ? mix(mix(t.glow*.55,t.accent,ramp(.12,.6,k)),mix(t.hull,{.80,.60,.72,.5},.45),ramp(.45,1,k)) : mix(t.second,t.hull,k+.15*std::sin(u*60)); },kVeil,2*kPi*r*.5,r);
        m.lit(1,0,0,0); m.turned(z+V{0,0,.02},{0,0,1},{{r*.24,.10},{r*.20,r*.12},{r*.09,r*.17},{0,r*.18}},11,t.glow,as(kLamp)); if (i%18==0) o.lights.push_back(z+V{0,0,r*.2}); o.root(c,had); }
    // The craft: a seed that carries water, with a wide dark calyx below that drinks the light. Its middle at z=0.
    Mesh& c=o.craft; const double L=o.length; c.lit(1,0,.05,0); const Shape seed{{0,0,-L*.30},{0,0,1},L*.78,4.2,1,kPod,0,84,60}; body(c,t,seed); eyes(c,t,seed,t.lobes*2,2,.62,.86,.40); for (int g:{0,1}) hide(c,96,14,0,[&](double u, double k) { const double w=2*kPi*(g ? u : -u), pet=.82+.18*std::fabs(std::cos(w*4)), e=1.2+7.0*std::pow(k,.8)*(1+(pet-1)*k); return V{e*std::cos(w),e*std::sin(w),-L*.24-7.5*k*k-(g ? .2 : 0)}; },[&](double u, double k) { return g ? mix({.10,.06,.05,.4},{.02,.02,.025,.8},k) : paint(t,u,1-k,1); },g ? kSail : kShell,40,8);
    for (int i=0;i<5;++i) { const double a=2*kPi*i/5; const V x{std::cos(a),std::sin(a),0}; c.lit(1,0,.05,0); limb(c,t,[&](double k) { return x*(3.4+1.4*std::sin(kPi*k)-3.2*k*k)+V{0,0,L*(-.05+.58*k)}; },[&](double k) { return .55*(1-k*.8); },{-x.y,x.x,0},18,10); }
    // The bladder, one metre across at its widest: it is drawn as large as the air lets it grow. Its hook at z=0.
    Mesh& b=o.bladder; b.lit(1,0,0,0); const int lobes=t.lobes+5; hide(b,180,90,2,[&](double u, double k) { const double w=2*kPi*u, neck=.03+.10*ramp(0,.3,k), bulb=std::pow(std::max(std::sin(kPi*std::pow(k,1.55)),0.),.78), r=.5*std::max(bulb*(.93+.07*std::pow(std::fabs(std::sin(w*lobes/2)),.5)),k<.5 ? neck : 0.)*(k>=1 ? 0 : 1); return V{r*std::cos(w),r*std::sin(w),1.28*k}; },[&](double u, double k) { const double q=std::pow(std::fabs(std::cos(kPi*u*lobes)),18.); return mix(mix(mix(t.accent,t.hull,.45),{.86,.74,.70,.6},.55-.25*k),t.second,.65*q+.25*ramp(.30,.05,k)); },kVeil,double(lobes),48);
    for (int i=0;i<lobes;++i) { const double w=2*kPi*(i+.5)/lobes; limb(b,t,[&](double k) { const double q=.42*(1-k), bulb=.5*std::pow(std::max(std::sin(kPi*std::pow(q,1.55)),0.),.78)*1.0; const double r=std::max(bulb,.035)*(1-.0*k); return V{r*std::cos(w),r*std::sin(w),1.28*q-.03*k}; },[&](double k) { return .004+.004*k; },{0,0,1},18,6,.2); }
}

inline Lift lift(const Taste& t, const ascent::World& w, double load, const ascent::Means& m) {
    Lift o; o.go=ascent::choose(w,m,load,&o.belt); switch (o.go.way) { case ascent::Way::Thread: threadFoot(o,t); break; case ascent::Way::River: riverMouth(o,t); break; case ascent::Way::Beam: beamField(o,t); break; default: break; } return o;
}
} // namespace genesis::world::rocket
