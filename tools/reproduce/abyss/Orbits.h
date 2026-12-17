// GPU-TWIN: exempt — optional offline secular reference calculation.
// Science S19. Units and conditional lock assumptions in docs/abyss-orbits.md.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace abyss::orbit {

struct Body {
    // SI. Power fields are instantaneous at setup, interval means after step.
    double radiusM{},massKg{},axisM{},e{},tidalW{},coreW{},mantleW{},oceanW{},iceW{};
    double exchangeW{},energyJ{};
    int index{};
};

namespace detail {
constexpr double G=6.67430e-11, year=31557600, tau=6.283185307179586;
struct Planet {
    double gm,radius,period,factor,k;
    double inertia() const { return factor*(gm/G)*radius*radius; }
};
constexpr Planet planets[]={{126686531.9e9,71492e3,.41354*86400,.26393,1.102e-5},
                            {37931206.23e9,60268e3,10*3600+33*60+34,.2181,1.59e-4}};
struct Initial { double gm,radius,e; };
constexpr Initial initial[]={{5959.91547e9,1821.49e3,.004},{3202.71210e9,1560.80e3,.009},
                             {9887.83275e9,2631.20e3,.001},{7179.28340e9,2410.30e3,.007},
                             {7.21037e9,252.10e3,.005},{73.11607e9,561.40e3,.002}};

inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S19: orbit outside secular domain or ledger mismatch");
}
inline double cube(double x) { return x*x*x; }
inline double fifth(double x) { return cube(x)*x*x; }
struct Member {
    double a0{},n0{},lambda0{},fraction{},tidal{},torque{};
};
struct Point {
    double u{},deficit{};
    Point shifted(Point rate,double seconds) const {
        return {u+seconds*rate.u,deficit+seconds*rate.deficit};
    }
};
struct Chain {
    int first{},count{},host{};
    std::array<Member,3> m{};
    double lambda{},binding{},initialD{},impulse{},work{},heat{},available{};
    Point orbit{};
};
struct Rate {
    Point change{};
    double torque{},work{},available{};
    std::array<double,3> heat{},exchange{};
};

// A single secular mode keeps the relative angular-deficit shares fixed.
// With one member this reduces to ordinary eccentricity damping.
inline Rate derivative(const Chain& c,Point p) {
    Rate a;
    const double z=1+p.u;
    check(z>0 && p.deficit>=0);
    const double f=1/cube(z), nbar=c.binding*f/c.lambda;
    const double migration=f*f*f*f, tide=migration*f;
    double heat=0;
    for (int j=0;j<c.count;++j) {
        const auto& m=c.m[j];
        const double x=p.deficit*m.fraction/(z*m.lambda0);
        const double e2=x*(2-x);
        check(x>=0 && x<1 && e2<.01);
        const double n=m.n0*f, torque=m.torque*migration;
        a.torque+=torque;
        a.work+=n*torque;
        if (c.count>1) a.available+=(n-nbar)*torque;
        a.heat[j]=m.tidal*tide*e2;
        heat+=a.heat[j];
    }
    a.change.u=(a.work-heat)/(c.binding*f);
    a.change.deficit=(a.available-heat)/nbar;
    if (c.count>1) for (int j=0;j<c.count;++j) {
        const auto& m=c.m[j];
        a.exchange[j]=a.heat[j]+m.n0*f*(m.lambda0*a.change.u-m.torque*migration);
    }
    return a;
}
} // namespace detail

struct State {
    std::array<Body,6> bodies{};
    double angularError{},energyError{},partitionError{},spinJupiter{},spinSaturn{};
    double spinLostJ{},planetHeatJ{},moonHeatJ{},orbitalGainJ{},workJ{},availableJ{};
    double elapsedYears{};
    std::array<detail::Chain,6> chains{};
};

// Recompute shares from the undivided input, including a frozen-ocean branch.
inline void repartition(Body& b,bool wet,double rockScale=1) {
    detail::check(rockScale>=.5 && rockScale<=2 && b.tidalW>=0);
    if (b.index==0) {
        b.coreW=.1*b.tidalW;
        b.mantleW=.9*b.tidalW;
        b.oceanW=b.iceW=0;
    } else {
        const double unit=b.tidalW/(.5*rockScale+.5);
        b.coreW=.1*rockScale*unit;
        b.mantleW=.4*rockScale*unit;
        b.oceanW=wet ? .1*unit : 0.;
        b.iceW=(wet ? .4 : .5)*unit;
    }
    const double sum=b.coreW+b.mantleW+b.oceanW+b.iceW;
    detail::check(std::abs(sum-b.tidalW)<=1e-12*std::max(1.,b.tidalW));
}

namespace detail {
inline void update(State& s,Chain& c,double seconds) {
    std::array<double,3> heat{},exchange{};
    const auto collect=[&](const Rate& a,double dt) {
        if (seconds>0) {
            c.impulse+=dt*a.torque;
            c.work+=dt*a.work;
            c.available+=dt*a.available;
        }
        for (int j=0;j<c.count;++j) {
            heat[j]+=dt*a.heat[j];
            exchange[j]+=dt*a.exchange[j];
        }
    };
    if (seconds>0) {
        const double h=seconds/16;
        for (int i=0;i<16;++i) {
            auto& p=c.orbit;
            const auto a=derivative(c,p);
            const auto b=derivative(c,p.shifted(a.change,h/2));
            const auto d=derivative(c,p.shifted(b.change,h/2));
            const auto e=derivative(c,p.shifted(d.change,h));
            const auto add=[&](const Rate& r,double dt) {
                p=p.shifted(r.change,dt);
                collect(r,dt);
            };
            add(a,h/6); add(b,h/3); add(d,h/3); add(e,h/6);
        }
    } else collect(derivative(c,c.orbit),1.);

    const double z=1+c.orbit.u, divisor=seconds>0 ? seconds : 1.;
    for (int j=0;j<c.count;++j) {
        auto& b=s.bodies[c.first+j];
        const auto& m=c.m[j];
        b.axisM=m.a0*z*z;
        const double x=c.orbit.deficit*m.fraction/(m.lambda0*z);
        check(x>=0 && x<1 && x*(2-x)<.01);
        b.e=std::sqrt(x*(2-x));
        b.tidalW=heat[j]/divisor;
        b.exchangeW=exchange[j]/divisor;
        if (seconds>0) {
            b.energyJ+=heat[j];
            c.heat+=heat[j];
        }
        repartition(b,true);
        const double sum=b.coreW+b.mantleW+b.oceanW+b.iceW;
        s.partitionError=std::max(s.partitionError,std::abs(sum-b.tidalW)/std::max(1.,b.tidalW));
    }
}

// Evaluate changes directly from the evolved scale and deficit. Writing
// the differences in factored form avoids subtracting two planetary spins.
inline void ledger(State& s) {
    s.spinLostJ=s.planetHeatJ=s.moonHeatJ=s.orbitalGainJ=s.workJ=s.availableJ=0;
    for (int h=0;h<2;++h) {
        double impulse=0,work=0,fastest=0;
        for (const auto& c:s.chains) if (c.count && c.host==h) {
            const double u=c.orbit.u,z=1+u;
            const double dE=c.binding*u*(1+.5*u)/(z*z);
            const double dL=c.lambda*u-(c.orbit.deficit-c.initialD);
            const double dScale=std::abs(c.lambda*u)+c.initialD+c.impulse;
            s.angularError=std::max(s.angularError,std::abs(dL-c.impulse)/dScale);
            s.energyError=std::max(s.energyError,
                std::abs(dE+c.heat-c.work)/std::max(1.,c.heat+c.work));
            s.orbitalGainJ+=dE;
            s.moonHeatJ+=c.heat;
            s.availableJ+=c.available;
            impulse+=c.impulse;
            work+=c.work;
            fastest=std::max(fastest,c.m[0].n0/cube(z));
        }
        const auto& host=planets[h];
        const double start=tau/host.period, end=start-impulse/host.inertia();
        check(end>fastest);
        (h ? s.spinSaturn : s.spinJupiter)=end;
        const double loss=impulse*(start+end)/2;
        check(loss>=work);
        s.spinLostJ+=loss;
        s.planetHeatJ+=loss-work;
        s.workJ+=work;
    }
    const double imbalance=s.orbitalGainJ+s.moonHeatJ+s.planetHeatJ-s.spinLostJ;
    s.energyError=std::max(s.energyError,std::abs(imbalance)/std::max(1.,s.spinLostJ+s.moonHeatJ));
    check(std::max({s.energyError,s.angularError,s.partitionError})<1e-8);
}
} // namespace detail

inline State setup(bool resonance=true,double scale=1,double torqueScale=1) {
    using namespace detail;
    check(scale>=0 && scale<=10 && torqueScale>=0 && torqueScale<=1);
    State s;
    const double ratio=std::cbrt(4.);
    const double axes[]={421800e3,421800e3*ratio,421800e3*ratio*ratio,
                         1882700e3,238400e3,238400e3*ratio};
    for (int i=0;i<6;) {
        auto& c=s.chains[i];
        c.first=i;
        c.count=resonance ? (i==0 ? 3 : i==4 ? 2 : 1) : 1;
        c.host=i>=4;
        const auto& host=planets[c.host];
        for (int j=0;j<c.count;++j) {
            auto& b=s.bodies[i+j];
            const auto& v=initial[i+j];
            b.index=i+j;
            b.radiusM=v.radius;
            b.massKg=v.gm/G;
            auto& m=c.m[j];
            m.a0=axes[i+j];
            m.n0=std::sqrt(host.gm/cube(m.a0));
            m.lambda0=b.massKg*std::sqrt(host.gm*m.a0);
            m.fraction=m.lambda0*v.e*v.e/(1+std::sqrt(1-v.e*v.e));
            c.lambda+=m.lambda0;
            c.initialD+=m.fraction;
            c.binding+=m.n0*m.lambda0;
            m.tidal=10.5*.01*scale*fifth(m.n0*v.radius)/G;
            m.torque=1.5*host.k*torqueScale*G*b.massKg*b.massKg/m.a0*fifth(host.radius/m.a0);
        }
        c.orbit.deficit=c.initialD;
        for (int j=0;j<c.count;++j) c.m[j].fraction/=c.initialD;
        update(s,c,0);
        i+=c.count;
    }
    ledger(s);
    return s;
}

inline void step(State& s,double years) {
    detail::check(years>0 && years<=50000 && s.elapsedYears+years<=1e8);
    for (auto& c:s.chains) if (c.count) detail::update(s,c,years*detail::year);
    s.elapsedYears+=years;
    detail::ledger(s);
}

inline void verify() {
    using namespace detail;
    // Independent endpoint reconstruction from the published axes and e.
    const auto compare=[](const State& a,const State& b) {
        double energy=0,heat=0;
        for (int host=0;host<2;++host) {
            double change=0,impulse=0,scale=0;
            const double gm=planets[host].gm;
            for (const auto& c:b.chains) if (c.count && c.host==host) impulse+=c.impulse;
            for (int j=host ? 4 : 0;j<(host ? 6 : 4);++j) {
                const auto& x=a.bodies[j];
                const auto& y=b.bodies[j];
                energy+=.5*gm*x.massKg*(y.axisM-x.axisM)/(x.axisM*y.axisM);
                heat+=y.energyJ;
                const double r=x.axisM*(1-x.e*x.e),s=y.axisM*(1-y.e*y.e);
                change+=x.massKg*std::sqrt(gm)*(s-r)/(std::sqrt(s)+std::sqrt(r));
                scale+=x.massKg*std::sqrt(gm*x.axisM)*x.e*x.e;
            }
            check(std::abs(change-impulse)<1e-8*(scale+impulse));
        }
        check(std::abs(energy+heat-b.workJ)<1e-8*(heat+b.workJ));
    };
    for (bool lock:{true,false}) for (double torque:{0.,1.}) for (double k:{.1,1.,10.}) {
        const auto initialState=setup(lock,k,torque);
        auto coarse=initialState,fine=initialState;
        for (int i=0;i<2000;++i) {
            step(coarse,50000);
            step(fine,25000);
            step(fine,25000);
            if (lock) {
                for (int j:{0,1,4}) {
                    const auto& x=coarse.bodies[j];
                    const auto& y=coarse.bodies[j+1];
                    check(std::abs(std::sqrt(cube(y.axisM/x.axisM))-2)<1e-10);
                }
            }
        }
        compare(initialState,coarse);
        for (int i=0;i<6;++i) {
            const auto& x=coarse.bodies[i];
            const auto& y=fine.bodies[i];
            check(std::abs(x.axisM/y.axisM-1)<1e-4 && std::abs(x.e-y.e)<1e-4 &&
                  std::abs(x.energyJ/y.energyJ-1)<1e-4);
        }
        if (!lock) check(coarse.availableJ==0 && coarse.bodies[0].exchangeW==0);
        if (!torque) check(coarse.spinLostJ==0 && coarse.planetHeatJ==0 &&
                           coarse.orbitalGainJ<0 && coarse.bodies[0].e<1e-6);
        if (lock && torque && k==1) {
            check(coarse.availableJ>0 && coarse.spinJupiter<initialState.spinJupiter &&
                  coarse.spinSaturn<initialState.spinSaturn && coarse.planetHeatJ>0);
            auto repeat=initialState;
            for (int i=0;i<2000;++i) step(repeat,50000);
            check(repeat.spinLostJ==coarse.spinLostJ && repeat.moonHeatJ==coarse.moonHeatJ &&
                  repeat.bodies[4].e==coarse.bodies[4].e);
        }
    }

    auto a=setup();
    auto b=a.bodies[1];
    const double rock=b.coreW+b.mantleW,hydro=b.oceanW+b.iceW;
    repartition(b,false);
    check(b.oceanW==0 && std::abs(b.iceW-hydro)<1e-12*b.tidalW);
    repartition(b,true,2);
    check(b.coreW+b.mantleW>rock && b.oceanW>0);
    repartition(b,true,.5);
    check(b.coreW+b.mantleW<rock && b.oceanW>0);
    check(a.bodies[0].oceanW==0 && a.bodies[0].iceW==0);
    auto quiet=setup(true,0,0);
    step(quiet,50000);
    check(quiet.moonHeatJ==0 && quiet.orbitalGainJ==0 && quiet.spinLostJ==0);
    bool rejected=false;
    try { step(quiet,50001); } catch(const std::invalid_argument&) { rejected=true; }
    check(rejected);
}
} // namespace abyss::orbit
