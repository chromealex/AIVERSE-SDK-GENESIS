// GPU-TWIN: exempt — optional offline reference calculation.
// Science S10b. Distances in AU, velocities in AU/day, masses in solar units.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace multiple::orbits {
inline constexpr double auM=149597870700.,solarRadiusM=695700000.;
inline constexpr double gravity=1.3271244e20*86400.*86400./(auM*auM*auM);
struct Vec { double x=0,y=0,z=0; };
struct Body { double massSolar=0,radiusSolar=0,tempK=0; Vec position{},velocity{}; };
struct System { std::array<Body,4> bodies{}; int stars=0; };
namespace detail {
inline Vec add(Vec a,Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec sub(Vec a,Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec scale(Vec a,double x) { return {a.x*x,a.y*x,a.z*x}; }
inline double dot(Vec a,Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline double norm(Vec a) { return std::sqrt(dot(a,a)); }
inline Vec cross(Vec a,Vec b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline void validate(const System& s) {
    if (s.stars<1 || s.stars>3) throw std::invalid_argument("orbits: one to three stars required");
    for (int i=0;i<=s.stars;++i) {
        const auto& a=s.bodies[i];
        const bool valid=i<s.stars ? a.massSolar>0 && a.radiusSolar>0 && a.tempK>0 :
                                     a.massSolar==0 && a.radiusSolar==0 && a.tempK==0;
        if (!valid || !std::isfinite(a.massSolar+a.radiusSolar+a.tempK) ||
            !std::isfinite(dot(a.position,a.position)+dot(a.velocity,a.velocity)))
            throw std::invalid_argument("orbits: invalid body");
    }
}
using Accelerations=std::array<Vec,4>;
inline Accelerations forces(const System& s,double dt) {
    Accelerations acc{};
    for (int i=0;i<s.stars;++i) for (int j=i+1;j<=s.stars;++j) {
        const auto& a=s.bodies[i];
        const auto& b=s.bodies[j];
        const Vec dr=sub(b.position,a.position),dv=sub(b.velocity,a.velocity);
        const double rr=dot(dr,dr), r=std::sqrt(rr);
        if (!(r>(a.radiusSolar+b.radiusSolar)*(solarRadiusM/auM) && std::isfinite(r)))
            throw std::domain_error("orbits: overlap or invalid separation");
        const double g=gravity/(r*rr);
        // Limit the step by both local dynamical time and flyby speed.
        if (!(dt*dt*g*(a.massSolar+b.massSolar)<=.0025 &&
              dt*dt*dot(dv,dv)<=.0025*rr))
            throw std::domain_error("orbits: refine integration step");
        acc[i]=add(acc[i],scale(dr,g*b.massSolar));
        acc[j]=sub(acc[j],scale(dr,g*a.massSolar));
    }
    return acc;
}
struct Binary { double m1,m2,a,e; };
inline constexpr Binary synthetic{1,.6,6,.1},kepler{.6897,.20255,.22431,.15944};
inline double periSpeed(const Binary& pair) {
    return std::sqrt(gravity*(pair.m1+pair.m2)*(1+pair.e)/(pair.a*(1-pair.e)));
}
} // namespace detail

// Coplanar prograde examples. Binary at pericentre, initially circular
// particle, no fitted orbital phase. Store the test body after the stars.
inline System setup(int scenario) {
    if (scenario<0 || scenario>3) throw std::invalid_argument("orbits: unknown system");
    System s;
    s.stars=scenario==0 ? 1 : scenario==3 ? 3 : 2;
    auto& b=s.bodies;
    const bool p=scenario==2;
    const auto pair=p ? detail::kepler : detail::synthetic;
    b[0]={pair.m1,p ? .6489 : 1,p ? 4450. : 5772.};
    const double m=pair.m1+pair.m2;
    if (s.stars>=2) {
        b[1]={pair.m2,p ? .22623 : .6,p ? 3311. : 4000.};
        const double r=pair.a*(1-pair.e),v=detail::periSpeed(pair);
        b[0].position.x=-r*pair.m2/m;
        b[0].velocity.y=-v*pair.m2/m;
        b[1].position.x=r*pair.m1/m;
        b[1].velocity.y=v*pair.m1/m;
    }
    if (s.stars==3) {
        // Outer relative orbit is about the inner binary's barycentre.
        const detail::Binary outer{m,.4,60,.1};
        b[2]={outer.m2,.4,3500};
        const double r=outer.a*(1-outer.e),v=detail::periSpeed(outer);
        for (int i=0;i<3;++i) {
            const double f=(i==2 ? m : -outer.m2)/(m+outer.m2);
            b[i].position.x+=r*f;
            b[i].velocity.y+=v*f;
        }
    }
    auto& planet=b[s.stars];
    if (p) {
        planet.position.x=.7048;
        planet.velocity.y=std::sqrt(gravity*m/.7048);
    } else {
        planet.position=detail::add(b[0].position,{1,0,0});
        planet.velocity=detail::add(b[0].velocity,{0,std::sqrt(gravity*b[0].massSolar),0});
    }
    return s;
}

// Kick–drift–kick velocity Verlet. Equal and opposite pair forces among
// stars, with no back reaction from the final massless particle.
inline void step(System& s,double dtDays) {
    if (!(dtDays>0 && dtDays<=1)) throw std::invalid_argument("orbits: invalid dt");
    detail::validate(s);
    const auto start=detail::forces(s,dtDays);
    System next=s;
    for (int i=0;i<=s.stars;++i) {
        auto& b=next.bodies[i];
        b.velocity=detail::add(b.velocity,detail::scale(start[i],.5*dtDays));
        b.position=detail::add(b.position,detail::scale(b.velocity,dtDays));
    }
    const auto finish=detail::forces(next,dtDays);
    for (int i=0;i<=s.stars;++i) {
        auto& v=next.bodies[i].velocity;
        v=detail::add(v,detail::scale(finish[i],.5*dtDays));
    }
    detail::validate(next);
    s=next;
}

// Stellar invariants expressed through pair differences to eliminate
// centre-of-mass motion. A single star has zero internal energy and spin.
inline double energy(const System& s) {
    detail::validate(s);
    double mass=0,kinetic=0,potential=0;
    for (int i=0;i<s.stars;++i) {
        const auto& a=s.bodies[i];
        mass+=a.massSolar;
        for (int j=0;j<i;++j) {
            const auto& b=s.bodies[j];
            const Vec dv=detail::sub(a.velocity,b.velocity);
            const double weight=a.massSolar*b.massSolar,r=detail::norm(detail::sub(a.position,b.position));
            if (!(r>0)) throw std::domain_error("orbits: coincident stars");
            kinetic+=.5*weight*detail::dot(dv,dv);
            potential-=gravity*weight/r;
        }
    }
    return kinetic/mass+potential;
}
inline double momentum(const System& s) {
    detail::validate(s);
    double mass=0;
    Vec angular{};
    for (int i=0;i<s.stars;++i) {
        const auto& a=s.bodies[i];
        mass+=a.massSolar;
        for (int j=0;j<i;++j) {
            const auto& b=s.bodies[j];
            const Vec v=detail::cross(detail::sub(a.position,b.position),detail::sub(a.velocity,b.velocity));
            angular=detail::add(angular,detail::scale(v,a.massSolar*b.massSolar));
        }
    }
    return detail::norm(angular)/mass;
}

// Holman & Wiegert (1999), eqs. 1 and 3. S is an outer limit, P an
// inner limit. Neither the isolated star nor the triple is a binary fit.
inline double criticalAU(int scenario) {
    if (scenario!=1 && scenario!=2) return std::numeric_limits<double>::quiet_NaN();
    const auto pair=scenario==1 ? detail::synthetic : detail::kepler;
    const double mu=pair.m2/(pair.m1+pair.m2), e=pair.e;
    if (scenario==1)
        return pair.a*(.464-.380*mu-.631*e+.586*mu*e+.150*e*e-.198*mu*e*e);
    return pair.a*(1.60+5.10*e-2.22*e*e+4.12*mu-4.27*e*mu-5.09*mu*mu+4.61*e*e*mu*mu);
}
inline void verify() {
    const auto check=[](bool pass) {
        if (!pass) throw std::runtime_error("orbits: reference check failed");
    };
    check(std::abs(criticalAU(1)-1.686795)<1e-12 && std::abs(criticalAU(2)-.6462761222084185)<1e-12 &&
          std::isnan(criticalAU(0)) && std::isnan(criticalAU(3)));
    const auto k=detail::kepler;
    const double period=2*std::acos(-1.)*std::sqrt(k.a*k.a*k.a/(gravity*(k.m1+k.m2)));
    check(std::abs(period-41.08)<.03);
    for (int id=0;id<4;++id) {
        auto coarse=setup(id),fine=coarse;
        const double e=energy(fine),j=momentum(fine);
        for (int i=0;i<365*8;++i) {
            step(coarse,.125);
            step(fine,.0625);
            step(fine,.0625);
            if (id!=0) check(std::abs(energy(fine)/e-1)<2e-5 &&
                             std::abs(momentum(fine)/j-1)<1e-9);
        }
        const int n=fine.stars;
        check(detail::norm(detail::sub(coarse.bodies[n].position,fine.bodies[n].position))<.002);
        if (id==0) {
            const double phase=365*std::sqrt(gravity);
            check(detail::norm(detail::sub(fine.bodies[n].position,
                  {std::cos(phase),std::sin(phase),0}))<3e-6);
        }
    }
    // Translating and boosting all bodies leaves internal invariants intact.
    auto binary=setup(2),shifted=binary;
    for (int i=0;i<=shifted.stars;++i) {
        auto& b=shifted.bodies[i];
        b.position=detail::add(b.position,{3,-2,7});
        b.velocity=detail::add(b.velocity,{.03,.04,-.05});
    }
    check(std::abs(energy(binary)/energy(shifted)-1)<1e-12 &&
          std::abs(momentum(binary)/momentum(shifted)-1)<1e-12);
    // Spatial particle motion must not accelerate the stars.
    shifted=binary;
    shifted.bodies[2].position.z=.3;
    step(binary,.01);
    step(shifted,.01);
    for (int i=0;i<2;++i)
        check(detail::norm(detail::sub(binary.bodies[i].velocity,shifted.bodies[i].velocity))==0);
    check(shifted.bodies[2].velocity.z<0);
    auto collision=setup(0);
    collision.bodies[1].position={};
    bool rejected=false;
    try { step(collision,.125); } catch (const std::domain_error&) { rejected=true; }
    check(rejected);
    auto flyby=setup(0);
    flyby.bodies[1].velocity.x=-1;
    rejected=false;
    try { step(flyby,.125); } catch (const std::domain_error&) { rejected=true; }
    check(rejected && flyby.bodies[1].position.x==1);
}
} // namespace multiple::orbits
