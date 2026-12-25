#pragma once
// The body of a ship that src/Shipwright.h has worked out: every piece stands where its work puts it and is as large as its mass, volume or area says; the
// skin of it all is that of the craft of its people (RocketForm.h). Metres; +z ahead, the middle of its turn at the origin, the turn is about z.
//
//   const Mesh m=rocket::built(taste, ship, folkTall);      rocket::span(ship)      // how far out it reaches
#include "../../src/Shipwright.h"
#include "RocketForm.h"
#include "VesselForm.h"

namespace genesis::world::rocket {
namespace wright=aiverse::genesis::shipwright;

/// kg a cubic metre of what keeps the rays off: slag, living flesh, water in cloth.
inline double shieldDense(const Taste& t) { return t.craft==Craft::Cast || t.craft==Craft::Carved ? 2600 : 1050; }
struct Frame_ { double homeOut=0, homeLong=0, homeWide=0, load=0, hub=0; };      // where the home and the load turn; the home with its shield
inline Frame_ laid(const Taste& t, const wright::Ship& s) {
    using P=wright::Part; Frame_ f; const auto* h=s.find(P::Home); const auto* hold=s.find(P::Hold); if (!h) return f; const double thick=s.is.shield/shieldDense(t); f.homeWide=h->wide+2*thick; f.homeLong=(s.is.weight==wright::Weight::Ring ? h->along : h->along+2*thick);
    if (s.is.weight==wright::Weight::Pair) { const double mh=h->mass+s.part(P::Shield), mc=(hold ? hold->mass : 0)+s.part(P::Lander)+s.part(P::Tank)+s.propellant*.5; f.homeOut=s.spin-f.homeLong*.15; f.load=std::clamp(f.homeOut*mh/std::max(mc,1.),f.homeOut*.8,f.homeOut*2.4); } f.hub=std::max(4.,f.homeWide*.16); return f;
}

namespace built_ {
/// A place on a wing: along it, across it; both in metres. One leaf, cloth or facet with a skin on both sides: bright to the star, plain behind.
struct Wing { V at, along, across; double length, half; };
/// Cells in a hoop: rings of plates on spokes, as a caster of glass and iron does it.
inline void hoop(Mesh& m, const Taste& t, V at, V x, V y, double r, bool mirror, int sectors=24, int rings=7, const Colour* leaf=nullptr) {      // leaf: living panes of that colour
    const V n=cross(x,y); const Colour dark=mirror ? Colour{.62,.66,.72,.98} : mix({.045,.085,.19,.92},t.accent,.05); m.lit(1,0,0,0);
    for (int j=0;j<rings;++j) for (int i=0;i<sectors;++i) { const double r0=r*(.07+.93*j/rings)+r*.004, r1=r*(.07+.93*(j+1)/rings)-r*.004, a0=2*kPi*(i+.03)/sectors, a1=2*kPi*(i+.97)/sectors; const int c=6; for (int g:{1,-1}) { const auto base=std::uint32_t(m.points.size());
        for (int k=0;k<=c;++k) for (int q=0;q<2;++q) { const double a=a0+(a1-a0)*k/c, w=q ? r1 : r0, tip=dice(t.seed*7u+unsigned(j*31+i),3)*.02-.01; const V d=x*std::cos(a)+y*std::sin(a); m.point(at+d*w+n*(r*(mirror ? .16*(w/r)*(w/r) : .015*std::sin(a*3)*(w/r)))+n*(tip*r*.05*(q ? 1 : -1))-n*(r*.0012*(g<0)),unit(n*double(g)-d*(mirror ? .32*w/r*g : tip*2)),leaf ? mix(*leaf,t.accent,.10*dice(t.seed+unsigned(j*31+i),5)+(g<0)*.2) : g>0 ? dark : mix(t.hull,t.second,.4),camp::Stuff(leaf ? kVeil : g>0 && !mirror ? kSail : t.stuff()),a*w,w); }
        for (int k=0;k<c;++k) { const auto q=base+std::uint32_t(k*2); if (g>0) m.face(q,q+1,q+3,q+2); else m.face(q,q+2,q+3,q+1); } } }
    const auto rim=[&](double q, double thick, int cols) { hide(m,cols,8,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k; return at+(x*std::cos(w)+y*std::sin(w))*(q+thick*std::cos(b))+n*(thick*std::sin(b)+r*(mirror ? .16*(q/r)*(q/r) : .015*std::sin(w*3)*(q/r))-thick); },[&](double a, double k) { return paint(t,a*3,k,2); },t.stuff(),2*kPi*q,thick*6); }; rim(r,r*.006,200); rim(r*.53,r*.003,140); rim(r*.075,r*.006,60);
    for (int i=0;i<sectors/2;++i) { const double a=2*kPi*i/(sectors/2); const V d=x*std::cos(a)+y*std::sin(a); V was=at+d*(r*.07)-n*(r*.012); for (int k=1;k<=6;++k) { const double q=k/6.; const V now=at+d*(r*(.07+.93*q))+n*(r*(mirror ? .16*q*q : .015*std::sin(a*3)*q)-r*.012*(1-q*.5)); cord(m,was,now,r*.004*(1.3-q*.6),t.second,t.stuff()); was=now; } }
}
/// A bough with leaves to both sides, all of them together `area` square metres.
inline void bough(Mesh& m, const Taste& t, V at, V out, V across, double area, double foot) {
    const int pairs=7; double sum=0; const auto big=[&](int i) { return .72+.28*std::sin(kPi*(i+1.2)/(pairs+1.4)); }; for (int i=0;i<pairs;++i) sum+=2*big(i)*big(i); sum+=.8; const double l=std::sqrt(area/sum/(.36*.74*2/2)/1.0), pitch=l*.50, all=pitch*(pairs+.2); const V n=cross(out,across);
    const auto way=[&](double k) { return at+out*(all*k+foot*0)+n*(all*.05*std::sin(kPi*k*1.3)); }; limb(m,t,way,[&](double k) { return l*.012*(1.35-k)*(1+.12*std::sin(k*pairs*2*kPi))*(.12+.88*ramp(0,.05,k)); },across,90,14,1.2);
    for (int i=0;i<pairs;++i) for (int s:{-1,1}) { const double k=(i+.55+.22*s)/(pairs+.2), q=l*big(i), roll=(dice(t.seed+unsigned(i*2+(s>0)),41)-.5)*.16; const V a=unit(across*double(s)+out*.34+n*roll), b=unit(cross(n,a)+n*(roll*.6)); const Colour leaf=mix({.050,.135,.062,.6},t.glow,.03+.05*dice(t.seed+unsigned(i*2+(s>0)),43)); m.lit(1,0,0,0); sail(m,t,way(k),a,b,q,q*.18,.05+.03*s*roll,true,&leaf); }
    const V tip=way(1); const Colour leaf=mix({.050,.135,.062,.6},t.glow,.05); sail(m,t,tip,unit(out),across,l*.9,l*.16,.06,true,&leaf);
}
/// A cloth between cords, six fields of it, its edges drawn in.
inline void web(Mesh& m, const Taste& t, V at, V x, V y, double area, bool mirror) {
    const V n=cross(x,y); constexpr int f=6; const double r=std::sqrt(area/(f*.5*std::sin(2*kPi/f)*.82)); const Colour lit=mirror ? Colour{.66,.66,.64,.95} : mix({.085,.080,.17,.8},t.hull,.12); m.lit(1,0,0,0);
    for (int i=0;i<f;++i) { const double a0=2*kPi*i/f, a1=2*kPi*(i+1)/f; const V p=x*std::cos(a0)+y*std::sin(a0), q=x*std::cos(a1)+y*std::sin(a1); constexpr int N=16; const auto P=[&](double u, double v) { const double edge=1-.20*std::sin(kPi*v)*u; return at+(p*(1-v)+q*v)*(r*(.03+.97*u)*edge)+n*(r*(.10*u*u-.035*std::sin(kPi*v)*u+.004*std::sin(v*31+u*17)*u)); };
        for (int g:{1,-1}) { const auto base=std::uint32_t(m.points.size()); for (int j=0;j<=N;++j) for (int k=0;k<=N;++k) { const double u=.02+.98*j/N, v=.012+.976*k/N; const V d=unit(cross(P(u+.01,v)-P(u-.01,v),P(u,v+.01)-P(u,v-.01)))*double(g); m.point(P(u,v)-n*(r*.0012*(g<0)),d,g>0 ? lit : fold(u*5)<.12 ? t.accent : mix(t.hull,t.second,.25*fold(v*3+u)),camp::Stuff(g>0 && !mirror ? kSail : kWeave),u*r,v*r); } for (int j=0;j<N;++j) for (int k=0;k<N;++k) { const auto b=base+std::uint32_t(j*(N+1)+k); if (g>0) m.face(b,b+N+1,b+N+2,b+1); else m.face(b,b+1,b+N+2,b+N+1); } }
        for (int k=0;k<12;++k) { cord(m,P(k/12.,0),P((k+1)/12.,0),r*.0034*(1.4-k*.06),t.second,kWeave); cord(m,P(1,k/12.),P(1,(k+1)/12.),r*.0022,t.accent,kWeave); } for (double v:{.25,.5,.75}) cord(m,P(.02,v),P(1,v),r*.0016,t.second,kWeave);
        // a mast through the middle carries cords to the corners
        cord(m,at-n*(r*.22),P(1,0),r*.0016,t.accent,kWeave); cord(m,at+n*(r*.26),P(1,0),r*.0016,t.accent,kWeave); }
    limb(m,t,[&](double k) { return at+n*(r*(-.22+.48*k)); },[&](double k) { return r*.012*(.5+std::sin(kPi*k)); },x,40,14,1);
}
inline void collect(Mesh& m, const Taste& t, V at, V out, V across, double area, bool mirror) {
    switch (t.craft) { case Craft::Grown: case Craft::Reef: if (!mirror) { bough(m,t,at,out,across,area,0); return; } [[fallthrough]]; case Craft::Spun: { const double r=std::sqrt(area/(6*.5*std::sin(kPi/3)*.82)); web(m,t,at+out*(mirror ? 0 : r*.92),out,across*-1.,area,mirror); return; } default: { const double r=std::sqrt(area/kPi/.97); hoop(m,t,at+out*(mirror ? 0 : r),out,across*-1.,r,mirror); } }
}
/// A round body with doors and small deep windows, as large as those who look out of it. thick: of its shield.
inline void dwelling(Mesh& m, const Taste& t, V at, V axis, double length, double r, double tall, unsigned salt) {
    axis=unit(axis); V x, y; frame(axis,x,y); const Shape s{at-axis*(length/2),axis,length,r,.8,kPod,int(salt),150,110}; m.lit(1,0,.05,0); body(m,t,s);
    // Belts that hold the shield, and what is stowed on them.
    for (int j=0;j<6;++j) { const double k=.16+.68*j/5; hide(m,150,6,0,[&](double a, double q) { const V p=place(t,s,x,y,axis,a,k), d=unit(p-(at+axis*(length*(k-.5)))); const double w=2*kPi*q; return p+d*(r*.012+r*.018*std::cos(w))-axis*(r*.03*std::sin(w)); },[&](double a, double) { return fold(a*t.lobes*2)<.12 ? t.accent : t.second; },t.stuff(),2*kPi*r,r*.1);
        for (int i=0;i<16;++i) { const double a=(i+.5*(j%2)+.5*dice(salt+unsigned(j*16+i),61))/16; if (dice(salt+unsigned(j*16+i),62)<.45) continue; const V p=place(t,s,x,y,axis,a,k), d=unit(p-(at+axis*(length*(k-.5)))), w=unit(cross(axis,d)); m.block(p+d*(r*.03),{r*(.02+.035*dice(salt+unsigned(i),63+j)),r*(.03+.04*dice(salt+unsigned(i),71+j)),r*(.015+.02*dice(salt+unsigned(i),79+j))},dice(salt+unsigned(i+j),65)<.2 ? t.accent : t.second,as(t.stuff()),w,axis,0); } }
    const double pane=tall*.22, gap=tall*2.1; const int rows=std::max(2,int(length*.62/gap)); for (int j=0;j<rows;++j) { const double k=.20+.62*(j+.5)/rows, q=r*outline(t,kPod,k); const int n=std::max(6,int(2*kPi*q/(tall*2.6))); for (int i=0;i<n;++i) { if (dice(salt+unsigned(j*97+i),51)<.55) continue; const double a=(i+.5*(j%2))/n; const V p=place(t,s,x,y,axis,a,k), d=unit(cross(place(t,s,x,y,axis,a+.004,k)-place(t,s,x,y,axis,a-.004,k),place(t,s,x,y,axis,a,k+.004)-place(t,s,x,y,axis,a,k-.004)));
        m.lit(.8,0,0,0); m.turned(p-d*(pane*.5),d,{{pane*1.9,0},{pane*1.9,pane*.75},{pane*1.35,pane*.9},{pane*1.15,pane*.62}},12,t.second,as(t.stuff())); m.lit(1,0,0,0); m.turned(p-d*(pane*.5),d,{{pane*1.16,pane*.55},{0,pane*.62}},12,dice(salt+unsigned(j*97+i),52)<.72 ? t.glow : mix(t.glow,t.hull,.8),as(kLamp)); } }
}
/// A craft that goes down and comes up: a belly for the load, legs, a throat, a door as tall as its folk.
inline void lander(Mesh& m, const Taste& t, V at, V up, double tall, double wide, double folk, unsigned salt) {
    up=unit(up); V x, y; frame(up,x,y); const double r=wide/2; m.lit(1,0,.03,0); body(m,t,{at+up*(tall*.16),up,tall*.80,r,1,kPod,int(salt),60,44}); for (int i=0;i<t.feet;++i) { const double a=2*kPi*(i+.5)/t.feet; const V d=x*std::cos(a)+y*std::sin(a); limb(m,t,[&](double k) { return at+up*(tall*(.42-.42*k))+d*(r*(.75+.75*std::pow(k,.7))); },[&](double k) { return r*(.11-.05*k); },cross(up,d),14,8,.8); m.turned(at+d*(r*1.5)-up*(r*.03),up,{{r*.22,0},{r*.20,r*.06},{0,r*.09}},12,t.second,as(t.stuff())); body(m,t,{at+up*(tall*.20)+d*(r*.88),up,tall*.34,r*.30,1,kPod,int(salt)+i,26,18}); }
    m.lit(.7,0,0,0); m.turned(at+up*(tall*.02),up,{{r*.42,0},{r*.34,tall*.08},{r*.18,tall*.18}},24,t.second,as(kBurnt)); m.turned(at+up*(tall*.03),up*-1.,{{r*.36,0},{0,.02}},24,{.02,.02,.02,.2},as(kDark)); m.lit(1,0,0,0); const V d=x; m.block(at+up*(tall*.42)+d*(r*.98),{folk*.30,.10,folk*.58},t.glow,as(kLamp),unit(cross(up,d)),d,0); for (int i=0;i<7;++i) { const double a=2*kPi*i/7+.4; const V e=x*std::cos(a)+y*std::sin(a); m.turned(at+up*(tall*.72)+e*(r*.80),unit(e+up*.4),{{folk*.17,0},{0,folk*.06}},9,t.glow,as(kLamp)); }
}
} // namespace built_

/// Half of its greatest width, m.
inline double span(const wright::Ship& s) { double r=30; for (const auto& p:s.parts) if (p.kind==wright::Part::Mirror || p.kind==wright::Part::Sail) r=std::max(r,std::sqrt(p.area)*1.5); else if (p.kind==wright::Part::Coil) r=std::max(r,p.wide/2); return std::max(r,s.spin*2.6); }

/// The two skins that drink light stand on booms along +-y and turn about them to the star. How far ahead of the origin their booms are, m; 0 where a ship has none.
inline double booms(const Taste& t, const wright::Ship& s) { const auto* p=s.find(wright::Part::Mirror); return p && p->count==2 ? laid(t,s).hub*2.2+6 : 0; }
/// folk: how tall those aboard are; phase: how far home and load have turned; part: 0 all of it, 1 without the skins on booms, 2 these alone, the booms through the origin, their bright side to +z.
inline Mesh built(const Taste& t, const wright::Ship& s, double folk, double phase=1.25, int part=0) {
    using P=wright::Part; using namespace built_; Mesh m; const auto f=laid(t,s); const auto* home=s.find(P::Home); if (!home) return m;
    const auto wings=[&](const wright::Part& p, double z, V tilt) { const double clear=std::max({f.homeOut+f.homeLong*.6,f.load+12,30.}); for (int e:{-1,1}) { const V out=V{0,double(e),0}, from{0,0,z}; limb(m,t,[&](double k) { return from+out*((clear+4)*k); },[&](double k) { return 1.5*(1.2-.5*k); },{0,0,1},40,14,1); collect(m,t,from+out*clear,out,tilt*double(e),p.area/2,false); } };
    if (part==2) { if (const auto* p=s.find(P::Mirror); p && p->count==2) wings(*p,0,{0,0,1}); return m; }
    const V X{1,0,0}, Y{0,1,0}, Z{0,0,1}, A{std::cos(phase),std::sin(phase),0}, B{-std::sin(phase),std::cos(phase),0}; const double hub=f.hub; const auto* tank=s.find(P::Tank); const auto* engine=s.find(P::Engine); const auto* hold=s.find(P::Hold);
    const double room=tank ? tank->along : 6, tankR=tank ? tank->wide/2 : 0, machine=std::cbrt((engine ? engine->mass : 5e3)/1400)*.8+2; const double nose=hub*2.2+8, foot=-(hub*1.2+room+machine*2+4); double aft=foot;
    // The axle: what does not turn hangs on it before and behind.
    m.lit(1,0,.03,0); limb(m,t,[&](double k) { return Z*(foot+machine+(nose-foot-machine)*k); },[&](double k) { return hub*(.36+.10*std::sin(kPi*k)); },X,80,40,1); body(m,t,{Z*(-hub*.95),Z,hub*1.9,hub*.92,1,kPod,3,90,50}); streets(m,t,{Z*(-hub*.95),Z,hub*1.9,hub*.92,1,kPod,3,90,50},.3,.7,folk*1.8,folk*.2,.5,77,120);
    for (int e:{-1,1}) m.turned(Z*(hub*1.05*e),Z*double(e),{{hub*.62,-hub*.10},{hub*.66,0},{hub*.66,hub*.10},{hub*.5,hub*.14}},48,t.accent,as(t.stuff()));
    if (tank) for (int i=0;i<tank->count;++i) { const double a=2*kPi*(i+.5)/tank->count, q=std::max(hub*.5+tankR*1.05,tankR*1.08/std::sin(kPi/tank->count)); const V d=X*std::cos(a)+Y*std::sin(a); Taste u=t; u.phase=fold(t.phase+.17*i); m.lit(1,0,.03,0); body(m,u,{d*q+Z*(-hub*1.15-room),Z,room,tankR,.7,kPod,i,64,44}); for (double z:{.25,.75}) limb(m,t,[&](double k) { return d*(q*k)+Z*(-hub*1.15-room*z); },[&](double) { return tankR*.09; },Z,8,8,.5); cord(m,d*(q+tankR*1.02)+Z*(-hub*1.15-room*.1),d*(q+tankR*1.02)+Z*(-hub*1.15-room*.9),tankR*.035,t.accent,t.stuff()); }
    // The machine and its throats.
    if (engine) { m.lit(1,0,.05,0); body(m,t,{Z*(foot+machine*.25),Z,machine*1.9,machine*.95,1,kPod,5,90,50}); const double r=std::max(engine->wide/2,.8); for (int i=0;i<engine->count;++i) { const double a=2*kPi*i/engine->count+kPi/2; const V d=engine->count>1 ? X*std::cos(a)+Y*std::sin(a) : V{}; m.lit(1,0,.10,0); throat(m,t,d*(std::max(r*1.3,machine*.5))+Z*(foot-r*.9),r,true); m.lit(1,0,0,0); m.turned(d*(std::max(r*1.3,machine*.5))+Z*(foot+r*.6),Z*-1.,{{r*.42,0},{0,r*.03}},24,s.is.drive==wright::Drive::Ions ? Colour{.55,.75,1,1} : t.glow,as(kLamp)); } aft=foot-r; }
    if (const auto* b=s.find(P::Barrel)) { m.lit(1,0,.03,0); limb(m,t,[&](double k) { return Z*(aft-b->along*k); },[&](double) { return b->wide*.5; },X,60,20,.5); const int n=int(b->along/3); for (int i=0;i<n;++i) m.turned(Z*(aft-3.*i-2),Z,{{b->wide*.5,0},{b->wide*.95,.15},{b->wide*.95,1.3},{b->wide*.5,1.5}},22,i%4 ? t.second : t.accent,as(t.stuff())); aft-=b->along; }
    if (const auto* b=s.find(P::Reactor)) { m.lit(1,0,.05,0); const double z=foot+machine*2; body(m,t,{X*0+Z*(z+1),Z,b->along,b->wide*.5,1,kPod,6,80,50}); coil(m,t,z+b->along*.3,b->wide*.55,b->wide*.06,5,b->wide*.3,b->wide*.1); coil(m,t,z+b->along*.7,b->wide*.55,b->wide*.06,5,b->wide*.3,b->wide*.1); }
    // What it has too much of as warmth goes out through fins behind.
    if (const auto* c=s.find(P::Radiator)) if (c->area>1) for (int i=0;i<c->count;++i) { const double a=kPi/2*i+kPi/4, l=std::sqrt(c->area/c->count*2.4), w=l/2.4; const V d=X*std::cos(a)+Y*std::sin(a), root=d*(machine*.8)+Z*(foot+machine); m.lit(1,0,0,0); if (t.craft!=Craft::Cast && t.craft!=Craft::Carved) { const int n=std::max(2,int(l/14)); for (int j=0;j<n;++j) for (int e:{-1,1}) sail(m,t,root+d*(l*(j+.3)/n),unit(Z*double(e)+d*.35),d*double(e),w*.95,l/n*.42,.05,false); limb(m,t,[&](double k) { return Z*(foot+machine)+d*((l+machine*.8)*k); },[&](double k) { return (w*.035+.25)*(1.3-k); },Z,40,12,.9); continue; } for (int j=0;j<6;++j) { const V p=root+d*(2+(l-2)*(j+.5)/6.); m.block(p,{l/6*.46,w*.5,.05+w*.004},mix({.055,.05,.05,.35},t.hull,.25),as(t.stuff()),d,Z,0); } for (double q:{-.52,0.,.52}) cord(m,root+Z*(w*q),root+d*l+Z*(w*q),.06+w*.012,t.accent,t.stuff()); cord(m,Z*(foot+machine),root+d*2,w*.03+.15,t.second,t.stuff()); }
    // Where they live.
    unsigned salt=t.seed*3u+11; if (s.is.weight==wright::Weight::Ring) { const double R=s.spin, r=f.homeWide/2; m.lit(1,0,.04,0); hide(m,260,28,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=r*(1+.5*(section(t,fold(a*6),k,1)-1)); return V{(R+q*std::cos(b))*std::cos(w),(R+q*std::cos(b))*std::sin(w),q*std::sin(b)}; },[&](double a, double k) { return paint(t,k,fold(a*6),0); },t.stuff(),2*kPi*R,2*kPi*r); for (int i=0;i<6;++i) { const double a=kPi/3*i; const V d=X*std::cos(a)+Y*std::sin(a); limb(m,t,[&](double k) { return d*(hub*.8+(R-r*.9-hub*.8)*k); },[&](double) { return folk*.9; },Z,24,14,.7); m.lit(1,0,0,0); } for (int i=0;i<180;++i) for (int j=0;j<2;++j) { if (dice(salt+unsigned(i),j)<.4) continue; const double a=2*kPi*i/180; const V d=X*std::cos(a)+Y*std::sin(a), n=unit(d*-.35+Z*(j ? 1. : -1.)); m.turned(d*R+n*(r*.97),n,{{folk*.25,0},{0,folk*.06}},9,t.glow,as(kLamp)); } }
    else if (s.is.weight==wright::Weight::None) dwelling(m,t,Z*(nose+f.homeLong*.5),Z,f.homeLong,f.homeWide/2,folk,salt);
    else {
        dwelling(m,t,A*f.homeOut,A,f.homeLong,f.homeWide/2,folk,salt); const double top=f.homeOut-f.homeLong*.44, holdL=hold ? hold->along : 6, holdR=hold ? hold->wide/2 : 3;
        // The cables, and a shaft one can go through.
        const auto rope=[&](double x0, double x1, double r0, double r1) { for (int i=0;i<8;++i) { const double a=2*kPi*(i+.5)/8; const V d=B*std::cos(a)+Z*std::sin(a); cord(m,A*x0+d*r0,A*x1+d*r1,.16,t.second,kWeave); } limb(m,t,[&](double k) { return A*(x0+(x1-x0)*k); },[&](double) { return folk*.62; },Z,40,16,.9); const int n=std::max(3,int(std::fabs(x1-x0)/5)); for (int i=1;i<n;++i) { const double k=double(i)/n, r=r0+(r1-r0)*k; m.turned(A*(x0+(x1-x0)*k),A,{{r*1.03,-.12},{r*1.06,0},{r*1.03,.12},{r*.97,0}},28,t.accent,as(t.stuff())); } }; rope(hub*.7,top,hub*.6,f.homeWide*.30); rope(-hub*.7,-(f.load-holdL*.5),hub*.6,holdR*.9);
        if (hold) { Taste u=t; u.phase=fold(t.phase+.4); const Shape bay{A*(-f.load+holdL*.5),A*-1.,holdL,holdR,1,kPod,9,80,50}; m.lit(1,0,.05,0); body(m,u,bay); // crates in nets round it
            for (int j=0;j<5;++j) for (int i=0;i<10;++i) { const double a=2*kPi*(i+.5*(j%2))/10; const V d=B*std::cos(a)+Z*std::sin(a); const double z=dice(salt+unsigned(j*10+i),81); if (z<.15) continue; m.block(A*(-f.load+holdL*(.34-.17*j))+d*(holdR*(.98+.10*z)),{holdL*.072,holdR*.24,holdR*(.10+.10*z)},z>.85 ? t.accent : z>.5 ? t.second : t.hull,as(t.stuff()),A,unit(cross(A,d)),0); }
            for (int i=0;i<10;++i) { const double a=2*kPi*(i+.25)/10; const V d=B*std::cos(a)+Z*std::sin(a); cord(m,A*(-f.load+holdL*.48)+d*(holdR*.7),A*(-f.load-holdL*.46)+d*(holdR*.8),.07,t.accent,kWeave); } }
        if (const auto* l=s.find(P::Lander)) for (int i=0;i<std::min(l->count,6);++i) { const double a=2*kPi*i/std::max(l->count,2)+kPi/2; const V d=B*std::cos(a)+Z*std::sin(a); const V at=A*(-f.load)+d*(holdR*1.25+l->along*1.02); lander(m,t,at,d*-1.,l->along,l->wide,folk,salt+unsigned(i)*17u); limb(m,t,[&](double k) { return A*(-f.load)+d*(holdR*(.9+.5*k)); },[&](double) { return folk*.5; },A,8,12,.6); }
    }
    if (const auto* b=s.find(P::Brake)) { m.lit(1,0,.15,0); const double r=b->wide/2, z0=nose+r*.35; for (int g:{0,1}) hide(m,120,16,0,[&](double a, double k) { const double w=2*kPi*(g ? -a : a), q=r*k; return V{q*std::cos(w),q*std::sin(w),z0-r*.34*k*k-(g ? r*.03 : 0)}; },[&](double a, double k) { return g ? t.second : mix({.10,.09,.085,.3},paint(t,a,k,1),.35); },g ? t.stuff() : kBurnt,6*r,r); }
    // The great skins. Their boom stands before the turn, so that nothing strikes them.
    const double clear=std::max({f.homeOut+f.homeLong*.6,f.load+12,30.}); int nth=0; for (const auto& p:s.parts) {
        if (p.kind==P::Mirror && p.count==2) { for (int e:{-1,1}) for (int g:{-1,1}) cord(m,Z*(nose-2+g*hub*.8),Z*(nose-2)+Y*(e*clear*.8),.14,t.accent,kWeave); if (!part) wings(p,nose-2,unit(X*.35+Z*.94)); }
        else if (p.kind==P::Mirror) { const double r=std::sqrt(p.area/kPi); const V at=Z*(nose+r*1.05+6); limb(m,t,[&](double k) { return Z*(nose-3)+(at-Z*(nose-3))*k; },[&](double k) { return 1.3*(1.2-.5*k); },X,40,14,1); collect(m,t,at,Z,X,p.area,true); }
        else if (p.kind==P::Sail) skin(m,t,nose+4,p.wide/2,hub); else if (p.kind==P::Coil) coil(m,t,0,p.wide/2,std::max(.4,p.wide*.0008),12,hub,p.wide*.02); ++nth; }
    (void)nth; return m;
}
} // namespace genesis::world::rocket
