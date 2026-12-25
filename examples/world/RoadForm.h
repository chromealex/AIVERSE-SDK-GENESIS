#pragma once
// What a rocket is given on its way before it burns by itself, as src/Upways.h finds it and src/Carrier.h works it out: a craft with wings and the field it runs along, or two
// tubes full of steam up a mountain with a sledge over them. No set forms: how many wings, how long, how thick a tube is comes from the model; how it is finished
// from the craft of its people. Metres. What stands on the ground is written over a level bed, x along the road, its zero where the rocket is let go (tube) or the
// wheels leave the ground (field); Spaceport.h lays the bed over the real ground. What flies has its nose along +z and its belly to +x, as the rocket.
#include "../../src/Carrier.h"
#include "../../src/Weigh.h"
#include "LiftForm.h"

namespace genesis::world::rocket {
namespace carrier=aiverse::genesis::carrier; namespace weigh=aiverse::genesis::weigh;

/// The same people with what the model tells it to build of: thread and coal thread are wound, metal is bare where nobody paints it.
inline Taste of(const Taste& t, int stuff) {
    Taste o=t; using S=weigh::Stuff; const auto bare=[&](Colour c, double k) { o.hull=mix(t.hull,c,k); o.second=mix(t.second,c*.7,k*.8); }; switch (S(stuff)) {
        case S::Carbon: o.skin=kGlaze; bare({.050,.053,.062,.85},.70); break; case S::Thread: o.skin=kWeave; bare({.55,.50,.40,.25},.5); break;
        case S::Iron: o.skin=kIngot; bare({.34,.33,.32,.55},.62); break; case S::Light: o.skin=kIngot; bare({.62,.63,.65,.65},.62); break; default: break; } return o;
}
inline Taste sameSkin(Taste t) { t.skin=-1; return t; }

/// A wing from tip to tip: its middle at `at`, across +y, its front to +z. chord: in the middle; drop: the tips under the middle, m.
inline void wing(Mesh& m, const Taste& t, V at, double span, double chord, double thick, double sweep, double drop, int part) {
    const auto line=[&](double q) { const double e=std::fabs(q); return t.craft==Craft::Carved ? 1-.45*e : std::sqrt(std::max(1-std::pow(e,2.6)*.86,0.))*(1-.18*e); };
    const auto P=[&](double a, double k) { const double q=std::cos(kPi*std::clamp(k,0.,1.))*-1, e=std::fabs(q), c=chord*line(q)*(e>.999 ? .02 : 1), w=2*kPi*a, z=.5+.5*std::cos(w), h=5*thick*c*(.2969*std::sqrt(std::max(z,0.))-.126*z-.3516*z*z+.2843*z*z*z-.1015*z*z*z*z); return at+V{(std::sin(w)>0 ? -1. : .72)*h+drop*q*q,q*span/2,c*(.30-z)-sweep*e*span/2}; };
    hide(m,30,64,0,P,[&](double a, double k) { const double q=std::fabs(std::cos(kPi*k)), z=.5+.5*std::cos(2*kPi*a); Colour c=mix(t.hull,t.second,ramp(.55,.60,z)*.5); if (fold(q*span/2/std::max(chord*.55,.4))<.03) c=t.second; if (q>.93) c=t.accent; return part%2 && z<.10 ? t.accent : c; },t.stuff(),chord*2,span);
}
/// A fan in a ring: it takes the air in at the front, burns in it and throws it back. Its middle at `at`.
inline void fan(Mesh& m, const Taste& t, V at, double wide) {
    const double r=wide/2, L=wide*1.9; const auto ring=[&](double k) { return r*(1.02+.16*std::sin(kPi*std::pow(k,.75))-.34*k*k); }; m.lit(1,0,.12,0); hide(m,40,18,2,[&](double a, double k) { const double w=2*kPi*a, q=ring(1-k)*(1+.5*(section(t,a,k,.6)-1)); return at+V{q*std::cos(w),q*std::sin(w),-L*.55+L*k}; },[&](double a, double k) { return k>.90 ? t.accent : paint(t,a,k,4); },t.stuff(),2*kPi*r,L);
    m.lit(.45,0,.2,0); hide(m,40,8,0,[&](double a, double k) { const double w=-2*kPi*a, q=r*(1.02-.10*k); return at+V{q*std::cos(w),q*std::sin(w),L*(.45-.28*k)}; },[&](double, double) { return t.second; },t.stuff(),2*kPi*r,L*.3); m.turned(at+V{0,0,L*.17},{0,0,1},{{r*.94,0},{0,.01}},32,{.03,.03,.032,.4},as(kDark)); body(m,t,{at+V{0,0,L*.16},{0,0,1},r*.8,r*.26,1,kTip,2,20,10});
    m.lit(.6,0,.1,0); for (int i=0;i<17;++i) { const double w=2*kPi*i/17; const V x{std::cos(w),std::sin(w),0}, y{-x.y,x.x,0}; hide(m,6,5,0,[&](double a, double k) { const double q=r*(.24+.68*k), u=(std::fabs(a-.5)*2-.5)*r*.34, s=(a<.5 ? 1 : -1)*r*.012; return at+x*q+y*(u*.75+s)+V{0,0,L*.20+u*(.5+.4*k)+s}; },[&](double, double) { return Colour{.20,.20,.21,.7}; },kIngot,r*.6,r*.7); }
    m.lit(.4,0,.8,0); m.turned(at+V{0,0,-L*.50},{0,0,-1},{{r*.70,0},{0,.01}},28,{.04,.03,.026,.3},as(kDark)); body(m,t,{at+V{0,0,-L*.46},{0,0,-1},r*.95,r*.36,1,kTip,1,20,10});
}

/// How far under its wings the middle of the rocket hangs.
inline double hangs(const carrier::Craft& c, double wide) { return c.hulls==1 ? c.hull*.62+wide/2+.35 : c.chord*.08+wide/2+.45; }
/// The craft that carries it. Its zero: in the plane of its wings, over the middle of the rocket.
inline Mesh carried(const Taste& t, const carrier::Craft& c, double wide, double length) {
    Mesh m; const double L=c.length, H=c.hull/2, down=hangs(c,wide); const bool two=c.pairs==2; const double fore=two ? L*.33 : -L*.02, aft=-L*.36;
    for (int j=0;j<c.hulls;++j) { const double y=c.hulls==1 ? 0 : (j ? .5 : -.5)*c.apart; m.lit(1,0,.12,0); const Shape hull{{H*.18,y,-L*.52},{0,0,1},L*1.04,H,.7,kPod,j,56,70}; body(m,t,hull); const Shape look{{H*.18-H*.12,y,L*.22},{0,0,1},L*.27,H*.94,.5,kPod,j,40,24}; body(m,t,look); eyes(m,t,look,t.lobes*2,2,.45,.8,H*.13);
        const double fin=std::max(c.chord*1.3,H*2.6); m.lit(1,0,.1,0); for (int g:{0,1}) hide(m,12,14,0,[&](double a, double k) { const double q=(1-.55*k)*fin, z=a, s=(g ? 1 : -1)*.10*q*std::sin(kPi*std::pow(z,.7)); return V{H*.18-H*.5-fin*1.25*k,y+(g ? s : s),-L*.50+fin*.9-q*(g ? z : 1-z)-fin*.35*k}; },[&](double, double k) { return k>.72 ? t.accent : t.hull; },t.stuff(),fin,fin); }
    const double sweep=t.craft==Craft::Spun || t.craft==Craft::Grown ? .10 : .05; m.lit(1,0,.08,0); wing(m,t,{0,0,fore},c.span,c.chord,c.thick,sweep,-c.span*.022,0); if (two) wing(m,t,{-c.chord*.75,0,aft},c.span,c.chord,c.thick,-sweep*.3,c.span*.012,1); else wing(m,t,{-H*.4,0,-L*.44},c.span*.36,c.chord*.62,.10,sweep,0,1);
    if (two) for (int j=0;j<c.hulls;++j) { const double y=c.hulls==1 ? 0 : (j ? .5 : -.5)*c.apart; limb(m,t,[&](double k) { return V{H*.1-(c.chord*.80+H*.1)*k,y,aft-c.chord*.05}; },[&](double k) { return H*.55*(1-.35*k); },{0,1,0},8,16,.3); }
    // Fans on the front edges, shared out among the wings.
    const int sides=c.engines/2; for (int i=0;i<sides;++i) for (int g:{-1,1}) { const bool rear=two && i%2==1; const int row=two ? i/2 : i, rows=two ? (sides+1)/2 : sides; const double y=(c.hulls==2 ? c.apart/2 : c.hull/2)+c.engine*(1.35+1.5*row)+(rows==1 ? c.span*.10 : 0); const V at{(rear ? -c.chord*.75 : 0)-c.engine*.30,g*y,(rear ? aft : fore)+c.chord*.30+c.engine*.35}; fan(m,t,at,c.engine); }
    // Claws that hold the rocket and let go all at once.
    for (double z:{-.30,.0,.28}) for (int g:{-1,1}) { m.lit(.7,0,.3,0); limb(m,t,[&](double k) { const double w=kPi*(.08+.62*k); return V{down-(wide/2+.16)*std::cos(w)-(1-k)*.10*down,g*(wide/2+.16)*std::sin(w),length*z}; },[&](double k) { return .16*(1.2-.6*k); },{0,0,1},14,10,.3); } for (double z:{-.30,.0,.28}) { limb(m,t,[&](double k) { return V{(down-wide/2)*(1-k),0,length*z+(fore*.9-length*z)*0*k}; },[&](double) { return .24; },{0,1,0},5,12,.3); }
    if (c.hulls==2 || length*.30>std::fabs(aft)*.9) for (int g:{-1,1}) cord(m,{0,g*.25,length*.29},{0,g*.25,-length*.31},.16,t.second,t.stuff());
    m.lit(1,0,0,0); for (int g:{-1,1}) m.turned({-c.chord*.02-c.span*.022,g*c.span*.499,fore-sweep*c.span*.5},{0,double(g),0},{{.09,0},{.07,.1},{0,.15}},8,g>0 ? t.glow : t.accent*1.4,as(kLamp)); return m;
}

/// Its legs, those of one end: they fold back when it flies. Zero: their hinge, in the middle line. hinge(): where that is on the craft.
inline V hinge(const carrier::Craft& c, bool rear) { const double L=c.length; const bool two=c.pairs==2; return {rear && two ? -c.chord*.70 : 0,0,rear ? (two ? -L*.36 : -L*.22) : (two ? L*.33 : -L*.02)+c.chord*.05}; }
inline Mesh legs(const Taste& t, const carrier::Craft& c, double wide, bool rear) {
    Mesh m; const double out=c.hulls==2 ? c.apart/2 : wide/2+c.hull*.5+.6, tyre=std::clamp(std::sqrt(c.mass/8/9000)*.45,.35,.8), down=c.legs-tyre-hinge(c,rear).x; for (int g:{-1,1}) { const V a{0,g*out*.92,0}, b{down,g*out,-.2}; m.lit(.9,0,.4,0); limb(m,t,[&](double k) { return a+(b-a)*k; },[&](double k) { return tyre*(.40-.16*k); },{0,0,1},8,12,.3); cord(m,a+V{b.x*.1,0,-c.chord*.4},a+(b-a)*.6,.05,t.second,kIngot);
        for (int w:{-1,1}) m.turned({b.x,b.y+w*tyre*.55-(w>0 ? 0 : tyre*.42),b.z},{0,1,0},{{0,0},{tyre*.55,.02},{tyre*.9,0},{tyre,tyre*.12},{tyre,tyre*.30},{tyre*.9,tyre*.42},{tyre*.55,tyre*.40},{0,tyre*.42}},26,{.030,.029,.028,.3},as(kDark)); }
    m.lit(.8,0,.3,0); limb(m,t,[&](double k) { return V{0,(k-.5)*out*1.9,0}; },[&](double) { return tyre*.38; },{1,0,0},8,10,.3); return m;
}

/// A shell under which things are made ready, half sunk, open at one end. Its floor's middle at `at`, its mouth towards `dir`.
inline void hall(Lift& o, const Taste& t, V at, V dir, double wide, double high, double length, int part) {
    Mesh& m=o.base; const auto had=m.points.size(), tri=m.index.size(); dir=unit(dir); const V side{-dir.y,dir.x,0}; const auto arch=[&](double a, double k, double in) { const double w=kPi*(1.04*a-.02), q=1-.55*std::pow(1-k,3.), s=(1+.5*(section(t,a*.5,k,1)-1)); return at+dir*(length*(k-.5))+side*((wide/2-in)*q*s*std::cos(w))+V{0,0,(high-in)*q*s*std::sin(w)-.6}; };
    m.lit(1,0,.25,0); hide(m,72,40,0,[&](double a, double k) { return arch(1-a,k,0); },[&](double a, double k) { return paint(t,a*.5,.35+.5*k,part); },t.stuff(),wide*1.6,length); m.lit(.30,.25,.4,0); hide(m,72,40,0,[&](double a, double k) { return arch(a,k,.9); },[&](double, double) { return t.second; },t.stuff(),wide*1.6,length); m.lit(1,0,.3,0); hide(m,72,3,0,[&](double a, double k) { return arch(1-a,1,.9*k)+dir*(.3*std::sin(kPi*k)); },[&](double, double) { return t.accent; },t.stuff(),wide*1.6,1);
    m.lit(.9,0,.2,0); hide(m,40,14,0,[&](double a, double k) { const V e=arch(1-a,0,0), c=at-dir*(length*.5)+V{0,0,0}; V p=c+(e-c)*(1-k)-dir*(high*.22*std::sin(kPi*.5*k)); return p; },[&](double a, double k) { return paint(t,a*.5,.3*(1-k),part); },t.stuff(),wide,high); m.lit(1,0,0,0); for (int i=0;i<7;++i) { const V p=arch((i+.5)/7,.93,1.1); m.turned(p,V{0,0,-1},{{.42,0},{.36,.16},{0,.24}},10,t.glow,as(kLamp)); }
    sit(o,t,at,had,tri,0,{{at.x+dir.x*length*.5,at.y+dir.y*length*.5,wide*.42}},2.2,6,2600);
}
/// A stem with a crown from which the road is watched.
inline void watch(Lift& o, const Taste& t, V at, double high) { Mesh& m=o.base; const auto had=m.points.size(), tri=m.index.size(); m.lit(1,0,.3,0); limb(m,t,[&](double k) { return at+V{high*.10*std::sin(kPi*k),high*.04*std::sin(2*kPi*k)*t.turn,high*k-1.5}; },[&](double k) { return high*.070*(1.7*std::pow(1-k,2.)+.75); },{1,0,0},40,26,1); const Shape crown{at+V{0,0,high*.86},{0,0,1},high*.30,high*.17,1,kPod,4,48,30}; body(m,t,crown); eyes(m,t,crown,t.lobes*2,2,.34,.66,high*.017); sit(o,t,at,had,tri,0,{},1.7,5,1200); }

/// The field from which the craft with wings runs: from `from` to `to` along x, the ground made hard, lamps, a hall, vessels of what is burnt. The slab keeps to its bed, its banks go down to the ground.
inline void field(Lift& o, const Taste& t, const Taste& made, const carrier::Craft& c, double from, double to) {
    Mesh& m=o.base; const double w=std::max(11.,c.span*.62); const auto stripe=[&](double x0, double x1, double half, double y0) { const auto had=m.points.size(); const int n=std::clamp(int((x1-x0)/7),6,420); static constexpr double q[]{1.9,1.35,1.06,1.0,.965,.935,.93,.22,.02,-.02,-.22,-.93,-.935,-.965,-1.0,-1.06,-1.35,-1.9}; constexpr int N=17; const Colour g=mix({.23,.215,.20,.2},t.hull,.18); m.lit(1,0,.1,0);
        const auto edge=[&](double x, double s) { return (1.7*hamlet::noise({x*.06,s,3.},t.seed)+.8*hamlet::noise({x*.23,s,5.},t.seed)); }; hide(m,N,n,0,[&](double a, double k) { const int i=std::clamp(int(std::lround(a*N)),0,N); const double e=q[i], x=x0+(x1-x0)*k, y=e*half+(std::fabs(e)>1.2 ? edge(x,e>0 ? 1 : 2) : 0); return V{x,y0+y,std::fabs(e)>1.8 ? -.9 : std::fabs(e)>1.3 ? .10 : std::fabs(e)>1.05 ? .22 : .30+.10*(1-e*e)}; },[&](double a, double k) { const int i=std::clamp(int(std::lround(a*N)),0,N); const double x=x0+(x1-x0)*k; return i==4 || i==5 || i==12 || i==13 ? mix(g,t.accent,.75) : (i==8 || i==9) && fold(x/60)<.4 ? mix(g,{.6,.58,.54,.2},.6) : g; },kGround,half*3.8,x1-x0);
        soiled(m,had,[&](V p) { const double e=std::fabs(p.y-y0)/half; return ramp(.92,1.5,e+.14*hamlet::noise({p.x*.05,p.y*.09,4.},t.seed))+.22*ramp(.25,0,std::fabs(e-.12))*ramp(to,to*.3,p.x); }); for (auto i=had;i<m.points.size();++i) if (m.points[i].z<.25) o.drapes.push_back({std::uint32_t(i),std::uint32_t(i+1)}); };
    stripe(from,to,w,0); const double park=from+30; stripe(park-c.length*1.6,park+c.length*2.2,c.span*.62,-w-c.span*.80);
    for (double x=from;x<=to;x+=55) for (int g:{-1,1}) { const auto had=m.points.size(); const V at{x,g*(w*1.28),0}; m.lit(1,0,.4,0); m.turned(at-V{0,0,.6},{0,0,1},{{.26,0},{.15,.7},{.12,1.1}},9,t.second,as(t.stuff())); m.lit(1,0,0,0); m.turned(at+V{0,0,.5},{0,0,1},{{.13,0},{.19,.10},{.12,.26},{0,.30}},9,x>to-400 ? t.accent*1.3 : t.glow,as(kLamp)); o.root(at,had); }
    const double side=-w-c.span*1.6-c.span*.8; hall(o,t,{park,side,0},{0,1,0},c.span*1.5,std::max(c.legs*2.6,9.),c.length*1.7,1); hall(o,t,{park+c.span*2.0,side-4,0},{.12,1,0},c.span*.9,std::max(c.legs*1.8,7.),c.length*1.4,2);
    for (int i=0;i<6;++i) { const V at{park-c.span*1.2-9.*(i%3)-3*(i/3),side+24+13.*(i/3),0}; const auto had=m.points.size(), tri=m.index.size(); const double r=i<3 ? 3.4 : 2.7; m.lit(1,0,.25,i<3 ? .5 : 0); body(m,made,{at+V{0,0,-.7},{0,0,1},r*(i<3 ? 2.3 : 3.6),r,1,kPod,i,34,26}); sit(o,t,at,had,tri,0,{},1.0,3,700); }
    watch(o,t,{park+c.span*3.6,-w-34,0},24); watch(o,t,{-90,-w-42,0},19); track(o,t,{park+c.span*.4,side+c.length*.8,0},{park,-w-c.span*.5,0},3.4,4); track(o,t,{park+c.span*3.6,-w-30,0},{park+c.span,side+20,0},2.2,-9); track(o,t,{-90,-w-38,0},{park+c.span*3.6,-w-40,0},1.9,14);
    for (int i=0;i<6;++i) porter(o,t,{park+c.span*(.5+.6*i),side+c.length*.9+7*(i%3),0},i*1.1,i); rubble(o,t,{park,side,0},c.span,c.span*3.2,90,.8,9100); rubble(o,t,{-60,-w-45,0},8,60,50,.7,9500);
}

/// How far over the bed the tubes lie, and the middle of the rocket over them.
inline constexpr double kTubes=2.6; inline double rides(const carrier::Sledge& s, double wide) { return wide*.62+s.bore*.62+.75; }
/// The two tubes, x -length/2..length/2, on legs that reach down to whatever ground there is; hot water at the lower end, horns where the steam goes out.
inline void tubes(Lift& o, const Taste& t, const Taste& made, const carrier::Sledge& s, double length, double wide, double rocket) {
    Mesh& m=o.base; const double A=-length/2, r=s.bore*.62, y0=r+.34; for (int g:{-1,1}) { m.lit(1,0,.12,0); const int n=int(length/6); hide(m,16,n,0,[&](double a, double k) { const double w=-2*kPi*a, q=r*(1+.10*(fold(k*n/4.)<.26 ? 1 : 0)); return V{A+length*k,g*y0+q*std::cos(w),kTubes+q*std::sin(w)}; },[&](double a, double k) { return std::fabs(a-.75)<.035 ? Colour{.03,.03,.03,.5} : fold(k*n/4.)<.26 ? mix(made.second,made.accent,fold(k*n/64.)<.07 ? .8 : 0) : made.hull; },made.stuff(),2*kPi*r,length); }
    // Legs, each pair by itself; what is high over the ground gets long legs.
    const int legs=int(length/21); for (int i=0;i<=legs;++i) { const double x=A+length*i/legs; const auto had=m.points.size(); m.lit(.9,0,.35,0); for (int g:{-1,1}) { limb(m,t,[&](double k) { return V{x,g*(y0+.1+1.9*std::pow(k,1.3)),kTubes-r*.4-(kTubes+1.6)*k}; },[&](double k) { return .34*(1+.55*k*k); },{1,0,0},7,9,.6); } limb(m,t,[&](double k) { return V{x,(k-.5)*2*(y0+r),kTubes-r*.75-.3*std::sin(kPi*k)}; },[&](double) { return .26; },{1,0,0},6,8,.4); o.root({x,0,0},had,kTubes*.72); }
    const auto had0=m.points.size(); hide(m,8,int(length/12),0,[&](double a, double k) { static constexpr double q[]{7,4.5,3.4,1.2,0,-1.2,-3.4,-4.5,-7}; const int i=std::clamp(int(std::lround(a*8)),0,8); const double x=A-30+(length+60)*k; return V{x,q[i]+(std::fabs(q[i])>4 ? 1.6*hamlet::noise({x*.09,double(i),1.},t.seed) : 0),std::fabs(q[i])>6 ? -.5 : .10}; },[&](double, double) { return Colour{.5,0,1,.1}; },kTrack,14,length); o.drape(had0);
    // Horns: over the second half the pistons push the steam out before them.
    for (int i=0;i<9;++i) for (int g:{-1,1}) { const double x=40+(length/2-60)*i/8.; const auto had=m.points.size(); m.lit(1,0,.3,0); limb(m,made,[&](double k) { return V{x+1.2*k,g*(y0+r*.6+2.6*std::sin(kPi*.5*k)),kTubes+3.4*k*k+.3*std::sin(kPi*k)}; },[&](double k) { return r*(.34+.45*k*k*k); },{1,0,0},14,14,.4); m.turned({x+1.2,g*(y0+r*.6+2.6),kTubes+3.3},{0,0,1},{{r*.66,0},{0,.02}},16,{.03,.028,.026,.2},as(kDark)); (void)had; }
    // The store: water kept hot under pressure, and the hearths of mirrors or fire that heat it.
    const int n=s.tanks; for (int i=0;i<n;++i) { const int g=i%2 ? 1 : -1; const double x=A+26+(i/2)*(s.tank+2.6)*1.25; const V at{x,g*(17.+wide),0}; const auto had=m.points.size(), tri=m.index.size(); m.lit(1,0,.3,0); body(m,made,{at+V{0,-7.4*g,2.05},{0,double(g),0},14.8,s.tank/2*1.12,1,kPod,i,34,30}); for (double q:{-4.2,4.2}) limb(m,t,[&](double k) { const double w=kPi*k; return at+V{1.9*std::cos(w),q,2.1-1.9*std::sin(w)-(k<.02 || k>.98 ? 0 : 0)}; },[&](double) { return .34; },{0,1,0},12,8,.4); sit(o,t,at,had,tri,0,{},.9,3,700);
        const auto h2=m.points.size(); m.lit(1,0,.2,0); limb(m,made,[&](double k) { return V{x+4*std::sin(kPi*k)*.3,g*((17.+wide-7.2)*(1-k)+(y0+r*.7)*k),2.1+(kTubes-2.1)*k+1.3*std::sin(kPi*k)}; },[&](double) { return r*.42; },{0,0,1},14,12,.3); (void)h2; }
    hall(o,t,{A-rocket*.75,0,0},{1,0,0},std::max(wide*5.,15.),std::max(kTubes+rides(s,wide)+wide*1.6,10.),rocket*1.9,1); { const auto had=m.points.size(), tri=m.index.size(); m.lit(1,0,.3,0); const V e{length/2+5,0,0}; for (int g:{-1,1}) limb(m,t,[&](double k) { return e+V{-7+9*k,g*(y0+.3),kTubes*1.2*(1-k*k)-.6}; },[&](double k) { return 1.3+.8*k; },{0,1,0},14,16,1); sit(o,t,e,had,tri,0,{},1.5,4,900); }
    watch(o,t,{-60,74,0},22); watch(o,t,{A+70,-58,0},26); for (int i=0;i<4;++i) hall(o,t,{A+20+34.*i,(i%2 ? 1 : -1)*(58.+6*i),0},{0,i%2 ? -1. : 1.,0},11+2.*(i%3),6.5,16,i); track(o,t,{A+60,-54,0},{A-20,-30,0},2.3,9); track(o,t,{-60,70,0},{-30,8,0},1.8,6); for (int i=0;i<5;++i) porter(o,t,{A+12+17.*i,(i%2 ? 1 : -1)*(34.+3*i),0},i*1.3,i); rubble(o,t,{A,0,0},30,130,110,1.1,9100); rubble(o,t,{0,0,0},14,110,120,1.3,9700);
}
/// The sledge. Its zero: the foot of the rocket, in its middle line.
inline Mesh sledge(const Taste& t, const carrier::Sledge& s, double wide, double length) {
    Mesh m; const double down=rides(s,wide), r=s.bore*.62, y0=r+.34; for (int g:{-1,1}) { m.lit(1,0,.2,0); body(m,t,{{down-r-.10,g*y0,length*.02},{0,0,1},length*.74,.42,1,kPod,g+1,20,40}); for (double z:{.10,.38,.66}) limb(m,t,[&](double k) { return V{down-r-.1-(down-r-wide*.30)*k,g*(y0+(wide*.40-y0)*k+.35*std::sin(kPi*k)),length*z}; },[&](double k) { return .24*(1.2-.4*k); },{0,0,1},12,10,.4); }
    for (double z:{.10,.38,.66}) { m.lit(.9,0,.3,0); limb(m,t,[&](double k) { const double w=kPi*(-.40+.80*k); return V{(wide/2+.14)*std::cos(w),(wide/2+.14)*std::sin(w),length*z}; },[&](double k) { return .20+.10*std::sin(kPi*k); },{0,0,1},24,10,.4); limb(m,t,[&](double k) { return V{down-r-.12,(k-.5)*2*y0,length*z}; },[&](double) { return .2; },{0,0,1},6,8,.3); }
    limb(m,t,[&](double k) { return V{down-r*.9-(down-r-.2)*(1-k)*.9,0,-.35-.5*std::sin(kPi*k)}; },[&](double k) { return .34+.2*k; },{0,1,0},12,12,.4); m.lit(1,0,0,0); for (int g:{-1,1}) m.turned({down-r-.12,g*y0,length*.765},{0,0,1},{{.13,0},{.1,.1},{0,.16}},8,t.glow,as(kLamp)); return m;
}
} // namespace genesis::world::rocket
