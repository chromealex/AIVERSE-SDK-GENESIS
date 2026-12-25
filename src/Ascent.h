#pragma once
// Ways into space that are not a rocket: a thread from the ground to where a satellite stands still, a river of iron that carries itself over the air, a
// bladder that the air lifts and a beam of light pushes on. Whether a planet allows one follows from its weight, size, turn and air and from the strength
// of what is at hand; all of it is counted here. No engine, no renderer. docs/spaceflight.md.
//
//   const auto a=ascent::thread(world);  a.can, a.taper, a.top       ascent::river(world), ascent::beam(world)
//   a.at(t)                                    // where a craft is t seconds after it left the ground
//
// Assumptions: round planet, no moons in the way, everything along the equator.
#include "Rocketry.h"

namespace aiverse::genesis::ascent {
using rocketry::World;
inline constexpr double kPi=rocketry::kPi, kWarm=5.670374e-8;

enum class Way { Rocket, Thread, River, Beam };

/// Of a thread: Pa and kg/m3. The best that is made by the kilometre today is a polymer (PBO): 5.8 GPa at 1560 kg/m3. Silk of a spider: 1.3 GPa, 1300.
struct Fibre { double strong=5.8e9, dense=1560, safety=1.5; double worth() const { return strong/safety/dense; } };

inline double weight(const World& w) { return w.gravity*w.radius*w.radius; }
inline double turn(const World& w) { return w.day>0 ? 2*kPi/w.day : 0; }
/// kg/m3 at a height; the cold upper air is a fifth thinner in height than the air at the ground.
inline double air(const World& w, double high) { return w.pressure*w.molar/(rocketry::kGas*w.temperature)*std::exp(-high/(.85*rocketry::airScale(w))); }

/// One moment of a way up. high: m over the pad; along: radians round the planet; speed: over the ground, m/s; tilt: of the nose over the horizon.
struct Moment { double t=0, high=0, along=0, speed=0, tilt=kPi/2, push=0; int part=0; };

struct Ascent {
    Way way=Way::Rocket; bool can=false; const char* why="";
    double top=0;                       // m: where the thread ends, the height of the river, where the beam takes over
    double taper=1;                     // thread: how many times thicker at the stationary height than at the ground
    double still=0;                     // thread: the stationary height, m
    double mass=0;                      // kg: of the thread that carries one craft of `load`; of the iron in the river; of the water in the bladder
    double load=0;                      // kg, the craft
    double speed=0;                     // m/s: of the iron; of the vapour
    double energy=0;                    // J that must be there before the first craft goes: kept in the iron; 0 where nothing is kept
    double power=0;                     // W while one craft goes up
    double span=0;                      // m along the ground: from foot to foot of the river; how far the beam reaches
    double wide=0;                      // m: of the bladder when it is let go, its greatest width is `full`
    double full=0, orbit=0, orbital=0;
    std::vector<Moment> path; std::vector<double> parts;        // s: when the next part of the way begins

    Moment at(double t) const {
        if (path.empty()) return {}; if (t<=path.front().t) { auto m=path.front(); m.t=t; return m; } if (t>=path.back().t) { auto m=path.back(); m.t=t; return m; }
        std::size_t a=0, b=path.size()-1; while (b-a>1) { const auto c=(a+b)/2; (path[c].t<=t ? a : b)=c; } const auto &p=path[a], &q=path[b]; const double k=(t-p.t)/std::max(q.t-p.t,1e-9), h=q.t-p.t; Moment m; m.t=t; m.part=p.part;
        const auto mix=[&](double x, double y) { return x+(y-x)*k; }; m.along=mix(p.along,q.along); m.speed=mix(p.speed,q.speed); m.tilt=mix(p.tilt,q.tilt); m.push=mix(p.push,q.push); (void)h; m.high=mix(p.high,q.high); return m;
    }
};

/// Work per kg of a thread that hangs from the stationary height down to the ground, less what the turning takes over, J/kg.
inline double hang(const World& w) { const double o=turn(w), mu=weight(w); if (o<=0) return 1e30; const double s=std::cbrt(mu/(o*o)); return s<=w.radius ? 0 : mu*(1/w.radius-1/s)-.5*o*o*(s*s-w.radius*w.radius); }

/// The thread. clear: how far the nearest moon stays, m from the middle.
inline Ascent thread(const World& w, Fibre f={}, double load=2e4, double clear=1e30) {
    Ascent a; a.way=Way::Thread; a.load=load; const double o=turn(w), mu=weight(w); if (o<=0) { a.why="the planet does not turn"; return a; }
    const double s=std::cbrt(mu/(o*o)), c=f.strong/f.safety; a.still=s-w.radius; a.taper=std::exp(std::min(hang(w)/f.worth(),600.)); const double foot=load*w.gravity/c;
    // Beyond the stationary height the thread goes on and pulls outward; a weight at its end keeps it tight.
    const double end=std::min(s*1.9,clear*.8); a.top=end-w.radius; double mass=0; const int n=4000; for (int i=0;i<n;++i) { const double r=w.radius+(end-w.radius)*(i+.5)/n, u=mu*(1/w.radius-1/r)-.5*o*o*(r*r-w.radius*w.radius); mass+=foot*std::exp(std::min(u/f.worth(),600.))*f.dense*(end-w.radius)/n; }
    a.mass=mass; a.orbital=o*end; a.orbit=a.still; a.can=end>s*1.1 && mass<load*3000; a.why=end<=s*1.1 ? "a moon passes through its place" : a.can ? "" : "the thread is heavier than anything it could carry";
    // Up at a steady pace that its motors can keep: they push with a set power, so it goes quicker as it grows lighter.
    const double most=90, power=load*w.gravity*25; a.power=power; double t=0, h=0; int part=0; while (h<a.still && t<4e6) { const double r=w.radius+h, g=mu/(r*r)-o*o*r, v=std::min({most,power/(load*std::max(g,.02)),2+t*.35}); a.path.push_back({t,h,0,v,kPi/2,1,part}); const double dt=std::clamp(h/v*.02,1.,3000.); h+=v*dt; t+=dt; } a.path.push_back({t,a.still,0,0,kPi/2,0,1}); a.parts={t};
    return a;
}

/// How high the belt of a river hangs `x` m from its mouth: up a slope that grows gentle, then level, then down the same way.
struct Belt { double top=0, rise=0, level=0; double high(double x) const { const double all=2*rise+level; x=std::clamp(x,0.,all); const double q=x<rise ? x/rise : x>rise+level ? (all-x)/rise : 1; return top*(1-(1-q)*(1-q)); } double slope(double x) const { return x<rise ? 2*top/rise*(1-x/rise) : x>rise+level ? -2*top/rise*(1-(2*rise+level-x)/rise) : 0; } };

/// The river: a belt of iron inside a sheath, running faster than an orbit, so that it would fly off and is held down by the weight of the sheath. It comes
/// out of the ground at a slope and nothing stands under it. Craft hold on to its field and are carried along. pull: how hard at most, m/s2.
inline Ascent river(const World& w, double load=6e3, double pull=29, Belt* belt=nullptr) {
    Ascent a; a.way=Way::River; a.load=load; const double mu=weight(w);
    // High enough that a craft at the full speed does not glow: under 60 kW/m2 on a nose of one metre.
    double high=20e3; const auto heat=[&](double h) { return 1.74e-4*std::sqrt(air(w,h))*std::pow(std::sqrt(mu/(w.radius+h)),3); }; while (high<6e5 && heat(high)>6e4) high+=1e3; a.top=high; const double r=w.radius+high, vo=std::sqrt(mu/r), spin=turn(w)*r; a.orbital=vo; a.orbit=high+90e3;
    const double kIron=3*load/6e3, kSheath=7*load/6e3;        // kg a metre: what carries six tonnes
    // The belt over the top: what it presses outward carries the sheath. kIron (v^2/r - g) = kSheath g
    const double g=mu/(r*r); a.speed=std::sqrt(r*g*(kIron+kSheath)/kIron*1.25); const double need=vo*1.012-spin; Belt b; b.top=high; b.rise=2*high/.42;
    // Along the belt: in the thick air only as fast as the air may press, 9 kPa.
    const double steep=.42; (void)steep; double t=0, x=0, v=0; while (v<need && t<20000) { const double h=b.high(x), most=std::sqrt(2*9e3/std::max(air(w,h),1e-9)), ease=std::min(1.,.25+t*.05); a.path.push_back({t,h,x/w.radius,v,std::atan(b.slope(x)),std::clamp((most-v)/pull,0.,1.),0}); const double dt=.5; v+=std::clamp((most-v)*.5,-pull,pull)*ease*dt; x+=v*std::cos(std::atan(b.slope(x)))*dt; t+=dt; }
    b.level=std::max(x-b.rise,0.)+2e4; a.span=2*b.rise+b.level; if (belt) *belt=b; a.parts.push_back(t); const double h0=b.high(x), along=x/w.radius; a.path.push_back({t,h0,along,v,0,0,1});
    a.mass=kIron*2*a.span*1.02; a.energy=.5*a.mass*a.speed*a.speed; a.power=load*pull*need*.5/.6;
    a.can=a.speed<2.2e4 && a.span<w.radius*1.4 && v>=need; a.why=a.can ? "" : a.speed>=2.2e4 ? "the iron would have to run faster than magnets can turn it" : "it would reach round half the planet";
    // Free along the ellipse to its far point, half a round away; there a small push makes it round.
    const double half=kPi*std::sqrt(std::pow(r+45e3,3)/mu); for (int i=1;i<=60;++i) { const double k=i/60.; a.path.push_back({t+half*k,h0+(a.orbit-h0)*(.5-.5*std::cos(kPi*k)),along+kPi*k-turn(w)*half*k,need,0,0,1}); }
    return a;
}

/// The bladder: hydrogen lifts it as far as thick air reaches, then light from the ground boils the water it carries and throws it out as vapour.
/// hot: K, what the living boiler stands behind its film of water.
inline Ascent beam(const World& w, double load=4e3, double hot=2800) {
    Ascent a; a.way=Way::Beam; a.load=load; const double mu=weight(w), g=w.gravity; if (w.pressure<2e4) { a.why="the air is too thin to carry a bladder"; return a; }
    a.speed=.93*std::sqrt(2*1.24/.24*rocketry::kGas/.0168*hot*(1-std::pow(2e-4,.24/1.24)));       // steam, a part of it torn into hydrogen and oxygen
    const double M0=w.pressure*w.molar/(rocketry::kGas*w.temperature), lift=1-.00202/w.molar;        // kg/m3; the share of the air's weight that hydrogen leaves
    // As high as the skin can be stretched: forty times the volume it left the ground with.
    const double H=.85*rocketry::airScale(w); a.top=std::min(H*std::log(40.),6e4); const double low=w.radius+a.top*2.6, vo=std::sqrt(mu/low), need=vo-turn(w)*w.radius; a.orbital=vo; a.orbit=low-w.radius;
    const auto fly=[&](double ratio, bool keep) { const double dry=load, start=dry*ratio, thrust=start*g*1.75, flow=thrust/a.speed; double m=start, h=a.top, along=0, vh=0, va=0, t=0; const double base=keep ? a.path.back().t : 0; if (keep) a.parts.push_back(base);
        while (m>dry && t<1500) { const double r=w.radius+h, v=std::sqrt(vh*vh+va*va), acc=std::min(thrust/m,45.), left=std::max(a.orbit-h,0.); const double grav=mu/(r*r)-std::pow(va+turn(w)*r,2)/r, want=std::clamp((grav+std::clamp((left/90-vh)*.05,-2.,5.))/acc,-.3,1.), tilt=std::asin(want); const double drag=.5*air(w,h)*v*v*.12*28/m; if (keep) a.path.push_back({base+t,h,along,v,tilt,acc*m/thrust,1}); vh+=(acc*std::sin(tilt)-grav-(v>1 ? drag*vh/v : 0))*.5; va+=(acc*std::cos(tilt)-(v>1 ? drag*va/v : 0))*.5; h+=vh*.5; along+=va/r*.5; m-=acc*m/a.speed*.5; t+=.5; if (va>=need && h>a.orbit*.93) break; }
        (void)flow; return std::pair{va-need,h}; };
    double ratio=2; while (ratio<14 && fly(ratio,false).first<0) ratio+=.05; a.can=ratio<9; a.why=a.can ? "" : "the water it needs is more than a bladder lifts"; a.taper=ratio; a.mass=load*(ratio-1); const double all=load*ratio; a.power=all*g*1.75*a.speed*.5/.55;
    const double room=all/(M0*lift); a.wide=std::cbrt(room*6/kPi); a.full=std::cbrt(room*std::exp(a.top/H)*6/kPi);
    const double up=11; double t=0, h=0; while (h<a.top) { const double v=std::min(up,.4+t*.6); a.path.push_back({t,h,0,v,kPi/2,0,0}); const double dt=std::max(1.,std::min(h/v*.05,20.)); h+=v*dt; t+=dt; } a.path.push_back({t,a.top,0,0,kPi/2,0,0}); if (a.can) fly(ratio,true); a.span=a.path.back().along*w.radius; a.parts.push_back(a.path.back().t);
    return a;
}
/// What a planet and its living things give those who want to leave it. Whoever counts it (the history of a people) fills it in; nothing here asks who they are.
struct Means {
    Fibre fibre{4e8,1300,1.5};       // the strongest there is: Pa, kg/m3
    double metal=0;                  // iron and copper within reach, 0..1: a river of iron needs tens of thousands of tonnes, a coil its wire
    double film=.012;                // kg/m2 of a tight skin that light and gas do not get through; 0: none
    double power=3e10;               // W that can be gathered in one place
};
/// The way that costs the least of those that the planet and the stuffs allow: a thread carries for the price of the climb, a river gives back what it is not
/// robbed of, a beam lights every start anew. None: Rocket.
inline Ascent choose(const World& w, const Means& m, double load, Belt* belt=nullptr) {
    if (auto a=thread(w,m.fibre,load); a.can) return a; if (m.metal>=.3) { Belt b; if (auto a=river(w,load,29,&b); a.can) { if (belt) *belt=b; return a; } }
    if (m.film>0) if (auto a=beam(w,load); a.can && a.power<=m.power) return a; return {};
}
} // namespace aiverse::genesis::ascent
