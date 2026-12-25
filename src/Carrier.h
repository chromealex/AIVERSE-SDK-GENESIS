#pragma once
// What carries a rocket up on wings and what throws it off a slope, worked out from the rocket itself: no list of aircraft, no renderer, no chance. docs/spaceflight.md.
//
//   const auto c=carrier::design({g, density, pressure, scale}, {strong, dense}, {kg, length, width}, 13700, 256);      // c.can, c.span, c.pairs, c.hulls, c.engines
//   const auto s=carrier::sledge(g, 105000, 294, 3500, 12);                                                             // a pair of steam tubes along a slope
//
// Every number of wing pairs, hulls and engines is tried at every slenderness and load of the wing; the mass of each is counted until it closes, and the one that costs least stays.
// Units: kg, m, s, N, Pa. Rules of machines (what an engine weighs, how thin a skin may be) are estimates.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::carrier {
inline constexpr double kPi=3.14159265358979323846;
struct Air { double gravity=9.81, dense=1.2, pressure=101325, scale=8400; };      // at the level of the field; scale: m in which it thins e times
struct Matter { double strong=4e8, dense=2700; };                                 // Pa in pull, before the reserve
struct Load { double kg=36000, length=20, width=2; };                             // the rocket, whole
struct Craft {
    bool can=false; const char* why=""; int pairs=1, hulls=1, engines=2;           // pairs of wings one behind the other; hulls side by side, one: the rocket hangs under it, two: between them
    double slender=10, area=0, span=0, chord=0, thick=0, load=0;                   // span over chord; m2 of all wings; m; m, middle of a wing; share of the chord; N/m2
    double hull=0, length=0, apart=0, legs=0, engine=0;                            // m: width and length of a hull, between the middles of two hulls, how high the wing stands over the ground, width of an engine
    double dry=0, fuel=0, mass=0, drag=0, thrust=0, cost=0;                        // kg, mass with the rocket; drag over lift up there; N on the ground
    double leave=0, roll=0, climb=0;                                               // m/s and m of the run to the start; m/s upwards, middle of the way
};
/// Where it is, seconds after its wheels leave the ground; below zero it runs. along, high: m; tilt: of its nose; speed: m/s.
struct Place { double along=0, high=0, speed=0, tilt=0; };

/// One layout, its mass closed on itself.
inline Craft weigh(const Air& a, const Matter& m, const Load& l, double high, double speed, int pairs, int hulls, int engines, double slender, double lift) {
    Craft c; c.pairs=pairs; c.hulls=hulls; c.engines=engines; c.slender=slender; const double thin=std::exp(-high/a.scale), dense=a.dense*thin, rush=.5*dense*speed*speed, sigma=m.strong/2/1.5; constexpr double kThick=.13, kPull=2.5;
    c.thick=kThick; c.load=rush*lift; double all=l.kg*2.2; const double skin=std::max(.0016*m.dense,2.2);      // kg/m2 of a skin that bears a boot
    c.hull=std::max(1.4,l.width*(hulls==1 ? .9 : .7)); c.legs=hulls==1 ? c.hull*.65+l.width+1.3 : l.width*1.1+1.5; c.apart=hulls==2 ? l.width*1.9+c.hull+1.2 : 0;
    for (int i=0;i<200;++i) {
        const double W=all*a.gravity, S=W/c.load, each=S/pairs; c.area=S; c.span=std::sqrt(each*slender); c.chord=c.span/slender; if (c.span>120) { c.why="wider than any field"; return c; }
        // The wing bends under what hangs in its middle; two hulls take that weight out along it. What it is as a beam: two flanges, thinner towards the tips.
        const double arm=std::max(c.span/4-c.apart/4,c.span*.08), M=kPull*W/pairs/2*arm, deep=c.chord*kThick*.8, spar=M/(deep*sigma)*2*m.dense*c.span*.5, web=kPull*W/(sigma*.5)*m.dense*c.span*.25;
        c.length=std::max(l.length*1.05,c.chord*(pairs==2 ? 7.5 : 5.5)); const double body=hulls*(kPi*c.hull*c.length*.85*skin*1.9), tail=pairs==2 ? .10*S*skin*2.6 : .27*S*skin*2.6, legs=.035*all*(1+.10*c.legs);
        const double wet=2.05*S*(1+(pairs==2 ? .10 : .27))+hulls*kPi*c.hull*c.length*.85+kPi*l.width*l.length*.9+engines*4., zero=.0032*wet/S+.0035, round=(pairs==2 ? 1.22 : 1)/(kPi*slender*.82)*(hulls==2 ? .94 : 1);      // wings in the wake of others pay for it; two hulls keep the air from slipping round the middle
        c.drag=(zero+round*lift*lift)/lift; const double up=std::clamp(speed*.035,3.,14.); c.climb=up; const double there=W*(c.drag+up*.35/speed); double T=std::max(there/std::pow(thin,.75),W*.24); T*=double(engines)/(engines-1)*.86;      // it gets away with one of them dead
        c.thrust=T; const double engine=T/9.81/5.2*(1+.03*engines); const double seconds=high/(up*.6)*1.9+900, fuel=W*c.drag*1.15*seconds*speed*.8/(4.3e7*.30); c.fuel=fuel;
        c.dry=(S*skin*2.6+(spar+web)*pairs*1.35+body+tail+legs)*1.18+engine; const double now=l.kg+c.dry+fuel; if (!(now<l.kg*30)) { c.why="it cannot carry itself"; return c; } if (std::fabs(now-all)<1e-4*all) { all=now; break; } all=.5*(all+now); }
    c.mass=all; c.engine=std::sqrt(c.thrust/engines/(a.dense*180*260)*4/kPi)*1.15; if (c.engine>c.legs*.9) { c.why="its engines touch the ground"; return c; }
    if (c.engine*1.7*engines>c.span*pairs*.62-c.apart*.3) { c.why="no room for its engines"; return c; }
    c.leave=1.12*std::sqrt(2*all*a.gravity/(a.dense*c.area*1.9)); c.roll=c.leave*c.leave/(2*(c.thrust/all*.88-.03*a.gravity)); if (c.roll>3500 || c.roll<=0) { c.why="the field is too long"; return c; }
    // The field costs too: ten centimetres of hard ground, as wide as its legs ask.
    c.cost=c.dry*(1+.015*engines+.03*(hulls-1)+.05*(pairs-1))+c.fuel*3+c.roll*2; c.can=true; return c;
}
struct Design : Craft { int tried=0, fit=0; std::array<double,4> times{}; };      // times: how much dearer the best with 1 pair and 1 hull, 1 and 2, 2 and 1, 2 and 2 is; 0: none
inline Design design(const Air& a, const Matter& m, const Load& l, double high, double speed) {
    Design best; std::array<double,4> least{}; for (int pairs:{1,2}) for (int hulls:{1,2}) for (int n:{2,4,6,8}) for (double A=5;A<=20;A+=1) for (double lift:{.35,.45,.55,.65,.75}) { const auto c=weigh(a,m,l,high,speed,pairs,hulls,n,A,lift); ++best.tried; if (!c.can) { if (!best.can) best.why=c.why; continue; } ++best.fit; auto& q=least[std::size_t((pairs-1)*2+hulls-1)]; if (!(q>0) || c.cost<q) q=c.cost; if (!best.can || c.cost<best.cost) { const auto keep=best; static_cast<Craft&>(best)=c; best.tried=keep.tried; best.fit=keep.fit; } }
    for (std::size_t i=0;i<4;++i) best.times[i]=best.can && least[i]>0 ? least[i]/best.cost : 0;
    return best;
}

/// Its way from the end of its run to the height and pace at which it lets go; rows a second apart from the first move on.
struct Climb { double starts=0, ends=0, along=0; std::vector<Place> way;      // s: of the first move, below zero, and of letting go
    Place at(double t) const { if (way.empty()) return {}; const double x=std::clamp(t-starts,0.,double(way.size()-1)-1e-9); const auto i=std::size_t(x); const double k=x-double(i); const auto &p=way[i], &q=way[std::min(i+1,way.size()-1)]; const auto mix=[k](double u, double v) { return u+(v-u)*k; }; return {mix(p.along,q.along),mix(p.high,q.high),mix(p.speed,q.speed),mix(p.tilt,q.tilt)}; } };
inline Climb climb(const Craft& c, double high, double speed, double tilt) {
    Climb o; if (!c.can) return o; const double pull=c.leave*c.leave/(2*c.roll), run=c.leave/pull; o.starts=-std::ceil(run); double x=-c.roll, h=0, v=0, slope=0; for (double t=o.starts;t<-.5;t+=1) { v=pull*std::max(t+run,0.); o.way.push_back({-c.roll+v*v/(2*pull),0,v,0}); } o.way.push_back({0,0,c.leave,.04}); x=0; v=c.leave;
    for (int t=1;t<7200 && h<high;++t) { const double k=h/high, want=c.leave+(speed-c.leave)*std::clamp(k*1.6,0.,1.), sink=c.climb*(1.5-.9*k)*std::clamp((high-h)/400,.08,1.); v+=std::clamp(want-v,-.5,.8); slope+=std::clamp(std::asin(std::clamp(sink/v,0.,.4))-slope,-.006,.012); const double nose=high-h<250 ? (1-(high-h)/250)*tilt : 0; x+=v*std::cos(slope); h+=std::max(v*std::sin(slope),.3); o.way.push_back({x,h,v,std::max(slope+.05*(1-k)*std::clamp(t/6.,0.,1.),nose)}); }
    o.along=x; o.ends=o.starts+double(o.way.size()-1); o.way.back().high=high; o.way.back().tilt=tilt; return o;
}

/// Two tubes with steam behind a piston each, a sledge over them that the pistons pull through a slot. Half of the way it gathers pace, over the other half it stops again.
struct Sledge { double push=0, pull=0, steam=2e6, bore=1, store=0, seconds=0; int tanks=0; double tank=0; };      // N; m/s2; Pa; m across a tube; kg of hot water that gives the steam; s of the run; tanks, m across one
inline Sledge sledge(double gravity, double tilt, double kg, double speed, double length) {
    Sledge s; s.pull=speed*speed/length; s.push=1.3*kg*(s.pull+gravity*std::sin(tilt)); s.bore=std::sqrt(s.push/2/s.steam*4/kPi); s.seconds=speed/s.pull; const double work=s.push*length/2/.25; s.store=work/3.2e5; s.tank=3.2; s.tanks=std::max(4,int(std::ceil(s.store/900/(kPi*s.tank*s.tank/4*14)))); return s;      // water at 220 degrees that boils down to 150 gives 320 kJ a kilogram; tanks 14 m long
}
} // namespace aiverse::genesis::carrier
