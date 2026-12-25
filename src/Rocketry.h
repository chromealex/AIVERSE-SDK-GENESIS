#pragma once
// What rocket takes a load off a planet, and whether any does. Everything follows from the weight, the size and the air of the planet and from what
// is burnt: the exhaust works against the air at the pad, tanks and engines grow with the weight they carry, and the way up is flown in numbers, so the
// losses are counted and not guessed. No engine, no renderer. docs/spaceflight.md.
//
//   const auto l=rocketry::launch({.gravity=9.81,.radius=6.371e6,.pressure=101325}, 7);      // seven tonnes to orbit
//   l.reach, l.need, l.perTonne, l.stages, l.at(t)
//
// Assumptions: chemical fuel, a pad at the level `radius`, one direct climb to a low round orbit along the equator, no wings and no balloons.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::rocketry {

inline constexpr double kPi=3.14159265358979323846, kGas=8.314462618;

/// Pa, K, kg/mol, seconds. pressure 0: no air. day 0: the planet does not turn.
struct World { double gravity=9.81, radius=6.371e6, pressure=101325, temperature=288, molar=.02896, day=86164; };

/// Powder: solid. Oil, Methane, Hydrogen, Spirit: with liquid oxygen.
enum class Fuel { Powder, Oil, Methane, Hydrogen, Spirit };
/// Of the burnt gas: temperature in the chamber, molar mass, ratio of heats, pressure; kg/m3 of what fills the tanks; tank as a share of its load on Earth.
struct Burn { double hot, molar, gamma, chamber, dense, tank; };
inline constexpr Burn burn(Fuel f) {
    constexpr Burn all[]{{3300,.0275,1.18,6e6,1700,.085},{3600,.0232,1.19,10e6,1030,.040},{3550,.0212,1.19,15e6,830,.045},{3400,.0132,1.21,11e6,360,.085},{3150,.0242,1.20,5e6,990,.045}};
    return all[int(f)];
}

/// Metres a second the exhaust is worth at `ambient` Pa, from a nozzle that lets it out at `exit` Pa.
inline double exhaust(Fuel f, double chamber, double exit, double ambient) {
    const Burn b=burn(f); const double g=b.gamma, R=kGas/b.molar, x=std::clamp(exit/chamber,1e-6,.55), e=(g-1)/g;
    const double way=std::sqrt(2*g/(g-1)*R*b.hot*(1-std::pow(x,e))), choke=std::sqrt(g)*std::pow(2/(g+1),(g+1)/(2*(g-1))), star=std::sqrt(R*b.hot)/choke;
    const double wide=choke/std::sqrt(2*g/(g-1)*(std::pow(x,2/g)-std::pow(x,(g+1)/g)));      // of the mouth, in throats
    return .95*way+(x*chamber-ambient)*wide*star/chamber;
}

struct Stage {
    Fuel fuel=Fuel::Oil; double fuelMass=0, dry=0, thrust=0, flow=0, chamber=0, exit=0;      // kg, N in vacuum, kg/s, Pa
    double length=0, width=0;                                                               // m
};
/// One moment of the climb. high: m over the pad; along: radians round the planet from the pad, which turns with it; speed: m/s against the ground.
struct Moment { double t=0, high=0, along=0, speed=0, tilt=kPi/2, mass=0, push=0, ambient=0, rush=0; int stage=0; };      // tilt: of the nose over the horizon; push: 0..1; rush: dynamic pressure, Pa

enum class Reach { Easy, Hard, Barely, Never };

/// Where something else lets the rocket go: wings, a tube on a slope. high: m over the level where the air is World::pressure; speed: over the ground, m/s; tilt: of that way over the horizon.
struct Start { double high=0, speed=0, tilt=0; bool given() const { return speed>0; } };

struct Launch {
    World world; Start start; double load=1000, orbit=0;          // kg; m, height of the round orbit
    double need=0, losses=0, spin=0;                              // m/s: all of it; what weight and air take; what the turning planet gives
    double perTonne=0, mass=0;                                    // tonnes on the pad for a tonne in orbit; kg on the pad
    Reach reach=Reach::Never; std::vector<Stage> stages; std::vector<Moment> way;
    std::vector<double> parted;                                   // s: when each stage but the last falls away
    double length=0, width=0;                                     // m, with the load on top
    bool can() const { return reach!=Reach::Never; }
    /// Between the moments of the way; before 0 on the pad, after the end in its orbit.
    Moment at(double t) const {
        if (way.empty()) return {}; if (t<=0) return way.front();
        if (t>=way.back().t) { Moment m=way.back(); const double r=world.radius+orbit; m.along+=(t-m.t)*(std::sqrt(world.gravity*world.radius*world.radius/(r*r*r))-(world.day>0 ? 2*kPi/world.day : 0)); m.t=t; m.push=0; m.tilt=0; return m; }
        const auto b=std::upper_bound(way.begin(),way.end(),t,[](double q, const Moment& m) { return q<m.t; }), a=b-1; const double k=(t-a->t)/std::max(b->t-a->t,1e-9);
        const auto mix=[&](double Moment::* p) { return (*a).*p+((*b).*p-(*a).*p)*k; }; Moment m=*a; m.t=t;
        for (auto p:{&Moment::high,&Moment::along,&Moment::speed,&Moment::tilt,&Moment::push,&Moment::ambient,&Moment::rush}) m.*p=mix(p); if (a->stage==b->stage) m.mass=mix(&Moment::mass); return m;
    }
};

/// Metres in which the air thins out e times.
inline double airScale(const World& w) { return w.pressure>0 ? kGas*w.temperature/(w.molar*w.gravity) : 1; }
/// Where a craft stays up for months: the air is ten billion times thinner than the air of our ground.
inline double orbitHeight(const World& w) {
    const double low=std::max(15000.,w.radius*.012); if (w.pressure<=0) return low;
    const double dense=w.pressure*w.molar/(kGas*w.temperature); return std::max(low,airScale(w)*std::log(std::max(dense/2.5e-10,1.)));
}

namespace detail {

struct Flown { bool up=false; double used=0, left=0, short_=0; std::vector<Moment> way; std::vector<double> parted; };

/// The climb: straight up, a little push aside, then along its own way through the air; above it the nose is held so that the height comes out right.
inline Flown fly(const World& w, const std::vector<Stage>& s, double load, double goal, double kick, bool keep, const Start& from={}) {
    Flown o; const double mu=w.gravity*w.radius*w.radius, spin=w.day>0 ? 2*kPi/w.day : 0, H=airScale(w), dense=w.pressure*w.molar/(kGas*w.temperature), round=std::sqrt(mu/(w.radius+goal));
    double wide=0; for (const auto& q:s) wide=std::max(wide,q.width); const double face=kPi/4*wide*wide, sound=std::sqrt(1.4*kGas*w.temperature/w.molar);
    double r=w.radius, a=0, vr=0, va=spin*r, t=0, m=load, tilt=kPi/2, next=0; for (const auto& q:s) m+=q.fuelMass+q.dry; double fuel=s[0].fuelMass, coast=0; std::size_t k=0; bool turned=false; const bool helped=from.given(); if (helped) { r+=from.high; va+=from.speed*std::cos(from.tilt); vr=from.speed*std::sin(from.tilt); tilt=kPi/2-kick*3; }
    const double start=std::sqrt(w.gravity/9.81)*45;
    while (t<4000) {
        const double h=r-w.radius, dt=h<goal*.02 ? .1 : .25, thin=w.pressure>0 ? std::exp(-h/H) : 0, air=w.pressure*thin, g=mu/(r*r), u=va-spin*r, v=std::sqrt(u*u+vr*vr);
        if (h<(helped ? from.high*.6 : -1) || h>goal*3+50000) { o.short_=round; return o; }
        const Stage& q=s[k]; double full=exhaust(q.fuel,q.chamber,q.exit,air)*q.flow, part=coast>0 ? 0 : 1; if (part>0 && full/m>std::max(4.5*w.gravity,40.)) part=std::max(4.5*w.gravity,40.)*m/full;
        const double push=part*full/m, rush=.5*dense*thin*v*v, mach=v/sound, cd=.22+.38*std::exp(-(mach-1.15)*(mach-1.15)*4)+.10*std::clamp(mach-1,0.,1.), drag=rush*cd*face/m;
        // Where the nose points.
        const double left=round-va, ve=std::max(exhaust(q.fuel,q.chamber,q.exit,air),1.), T=std::max(m*(1-std::exp(-std::max(left,0.)/ve))/q.flow/std::max(part,.3),1.);
        if (helped && !turned) turned=std::atan2(vr,u)>=tilt || h>goal*.25;      // it pulls its nose up and holds it until its way has come after
        else if (v<start && !turned) tilt=kPi/2; else if (!turned) { turned=true; tilt=kPi/2-kick; }
        else if (rush>600+w.pressure*.002 || (k==0 && h<goal*.25)) { const double way=std::atan2(vr,u); tilt=way>tilt && way>kPi/2-kick && !helped ? tilt : way; }
        else if (T>6 && push>0) { const double ask=6*(goal-h)/(T*T)-4*vr/T+g-va*va/r; const double want=std::asin(std::clamp(ask/std::max(push,.1),-.5,.95)); tilt+=std::clamp(want-tilt,-.05*dt,.05*dt); }
        if (keep && t>=next) { o.way.push_back({t,h,a-spin*t,v,tilt,m,part,air,rush,int(k)}); next=t+(t<40 ? .5 : 2); }
        const double c=std::cos(tilt), n=std::sin(tilt); vr+=(push*n-drag*(v>1 ? vr/v : 0)-g+va*va/r)*dt; va+=(push*c-drag*(v>1 ? u/v : 0)-vr*va/r)*dt; r+=vr*dt; a+=va/r*dt; if (h<=0 && r<w.radius) { r=w.radius; vr=std::max(vr,0.); }
        t+=dt; o.used+=push*dt; if (coast>0) coast-=dt; else { const double b=q.flow*part*dt; m-=b; fuel-=b; }
        if (va>=round && r-w.radius>goal*.7) { o.up=true; o.left=ve*std::log(m/std::max(m-std::max(fuel,0.),1.)); break; }
        if (fuel<=0) { m-=s[k].dry; if (k+1==s.size()) { o.short_=std::max(round-va,1.)+std::fabs(goal-(r-w.radius))*.004; break; } o.parted.push_back(t); ++k; fuel=s[k].fuelMass; coast=3; }
    }
    // The orbit is made round and level by the last breath of the engine.
    if (o.up) { const double off=std::sqrt(vr*vr+std::pow((goal-(r-w.radius))*round/(2*w.radius),2.)); o.left-=off; o.used+=off; if (keep) { const Moment b=o.way.back(); for (int i=1;i<=30;++i) { const double e=i/30., z=e*e*(3-2*e), T=60*e; o.way.push_back({t+T,(r-w.radius)+(goal-(r-w.radius))*z,a-spin*t+(round/(w.radius+goal)-spin)*T,round-spin*w.radius,b.tilt*(1-z),m,i<3 ? .3 : 0,0,0,int(k)}); } } }
    return o;
}

/// Stages from the top down for this many metres a second; empty: no tank is light enough.
inline std::vector<Stage> build(const World& w, double load, double need, int count, Fuel low, Fuel high) {
    std::vector<Stage> s(static_cast<std::size_t>(count)); double above=load, part=need/count, g=w.gravity/9.81;
    for (int i=count;i-->0;) { auto& q=s[std::size_t(i)]; q.fuel=i ? high : low; const Burn b=burn(q.fuel); q.chamber=i ? b.chamber : std::clamp(w.pressure*4,b.chamber,30e6); q.exit=i ? 6000 : std::clamp(w.pressure*.6,6000.,.5*q.chamber);
        const double ve=exhaust(q.fuel,q.chamber,q.exit,i ? 0 : w.pressure*.35); if (ve<400) return {};
        const double R=std::exp(part/ve), lift=(i ? .95 : 1.4)*w.gravity, thrustless=lift/9.81/95, dry=b.tank*(.55+.45*g);      // engines carry 95 times their weight on Earth
        const double k=1-(R-1)*(dry+thrustless*(1+dry)); if (k<.02) return {}; q.fuelMass=(R-1)*above*(1+thrustless)/k; q.dry=q.fuelMass*dry+(above+q.fuelMass*(1+dry))*thrustless; above+=q.fuelMass+q.dry;
        const double here=exhaust(q.fuel,q.chamber,q.exit,i ? 0 : w.pressure); if (here<300) return {}; q.flow=above*lift/here; q.thrust=q.flow*exhaust(q.fuel,q.chamber,q.exit,0); if (above>1e12) return {}; }
    // One width for all, slimmer in thick air, stouter where everything weighs more.
    double room=0; for (const auto& q:s) room+=q.fuelMass/burn(q.fuel).dense*1.12; const double slim=std::clamp(10.5*std::pow(g,-.35)*std::pow(std::max(w.pressure,2e4)/101325,.04),5.,17.), wide=std::cbrt(room*4/(kPi*slim));
    for (auto& q:s) { q.width=wide; q.length=q.fuelMass/burn(q.fuel).dense*1.12/(kPi/4*wide*wide)+wide*.55; }
    return s;
}
}

/// The lightest rocket for `load` tonnes. low, high: what its first and its other stages burn.
inline Launch launch(const World& w, double load=1, Fuel low=Fuel::Oil, Fuel high=Fuel::Hydrogen, const Start& from={}) {
    Launch best; best.world=w; best.start=from; World there=w; if (from.given()) there.pressure*=std::exp(-from.high/airScale(w));      // there: where its engine is lit
    best.load=load*1000; best.orbit=orbitHeight(w); if (!(w.gravity>0 && w.radius>0)) return best;
    const double round=std::sqrt(w.gravity*w.radius*w.radius/(w.radius+best.orbit)), spin=w.day>0 ? 2*kPi/w.day*w.radius : 0; best.spin=spin; best.need=round-spin+best.orbit*w.gravity/round; if (round<=spin) return best;
    double price=1e300;
    for (int n=1;n<=4;++n) { double need=round-spin+std::max(.12*round,1.4*best.orbit*w.gravity/round)-from.speed; bool good=false; std::vector<Stage> s; detail::Flown f; double kick=.05;
        for (int turn=0;turn<9;++turn) { s=detail::build(there,best.load,need,n,low,high); if (s.empty()) break; double mass=best.load; for (const auto& q:s) mass+=q.fuelMass+q.dry; if (mass>best.load*20000) { s.clear(); break; }
            double least=1e300; for (double k:{.008,.015,.025,.04,.06,.085,.12,.17,.24,.33}) { const auto q=detail::fly(w,s,best.load,best.orbit,k,false,from); const double cost=q.up ? -q.left : q.short_; if (cost<least) { least=cost; kick=k; } }
            good=least<=0; if (good && least>-.02*need) break; need+=good ? least*.75 : std::min(least,.35*need)*.6+.01*need; good=false; }
        if (s.empty()) continue; f=detail::fly(w,s,best.load,best.orbit,kick,true,from); if (!f.up) continue;
        double mass=best.load; for (const auto& q:s) mass+=q.fuelMass+q.dry; const double cost=mass*std::pow(1.25,n); if (cost>=price) continue;
        price=cost; best.mass=mass; best.stages=s; best.way=std::move(f.way); best.parted=std::move(f.parted); best.need=f.used; best.losses=f.used-round+spin; }
    if (best.stages.empty()) return best;
    best.perTonne=best.mass/best.load; best.reach=best.perTonne<60 ? Reach::Easy : best.perTonne<300 ? Reach::Hard : best.perTonne<2500 ? Reach::Barely : Reach::Never;
    best.width=best.stages[0].width; for (const auto& q:best.stages) best.length+=q.length; best.length+=std::cbrt(best.load/250)*1.6+best.width*1.2; return best;
}

/// m/s from a low round orbit to a moon of the planet and into a low orbit there; seconds on the way. mu: m3/s2.
struct Trip { double go=0, stay=0, time=0; double all() const { return go+stay; } };
inline Trip toMoon(double mu, double low, double far, double moonMu, double moonLow) {
    const double a=(low+far)/2, v=std::sqrt(mu*(2/low-1/a)), end=std::sqrt(mu*(2/far-1/a)), rest=std::sqrt(mu/far)-end; return {v-std::sqrt(mu/low),std::sqrt(rest*rest+2*moonMu/moonLow)-std::sqrt(moonMu/moonLow),kPi*std::sqrt(a*a*a/mu)};
}
/// The same from planet to planet round their star, orbits taken as round ones.
inline Trip toPlanet(double star, double from, double to, double mu, double low, double toMu, double toLow) {
    const double a=(from+to)/2, out=std::fabs(std::sqrt(star*(2/from-1/a))-std::sqrt(star/from)), in=std::fabs(std::sqrt(star*(2/to-1/a))-std::sqrt(star/to));
    return {std::sqrt(out*out+2*mu/low)-std::sqrt(mu/low),std::sqrt(in*in+2*toMu/toLow)-std::sqrt(toMu/toLow),kPi*std::sqrt(a*a*a/star)};
}

/// Of so many tonnes in the low orbit of a planet, how many are a load in the low orbit at the other end: the fuel is burnt and the tanks and engines that held it do not count. One way.
inline double carried(double tonnes, const Trip& t, Fuel f=Fuel::Hydrogen) { const Burn b=burn(f); const double left=tonnes*std::exp(-t.all()/exhaust(f,b.chamber,6000,0)); return std::max(left-(tonnes-left)*(b.tank+.03),0.); }

} // namespace aiverse::genesis::rocketry
