// GPU-TWIN: exempt — optional offline reference calculation.
// Science S11. See docs/systems-dynamics.md and dynamics-protocol.json.
#pragma once
#include "../multiple/Orbits.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <istream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace systems::dynamics {
using multiple::orbits::Vec;
using multiple::orbits::auM;
using multiple::orbits::solarRadiusM;
using multiple::orbits::gravity;
inline constexpr double pi=3.14159265358979323846,dayS=86400.;
inline constexpr double joules=(1.3271244e20/6.67430e-11)*(auM/dayS)*(auM/dayS);
struct Body {
    bool star=false;
    double massSolar=0,radiusSolar=0,tempK=0;
    Vec position{},velocity{},spin{},prime{1,0,0};
    double inertiaFactor=0,k2=0,lagSeconds=0;
    bool moon=false;
    double heat=0,powerW=0;
};
struct System {
    std::vector<Body> bodies;
    std::size_t target=0;
    double heat=0;
};

namespace detail {
using multiple::orbits::detail::add;
using multiple::orbits::detail::sub;
using multiple::orbits::detail::scale;
using multiple::orbits::detail::dot;
using multiple::orbits::detail::norm;
using multiple::orbits::detail::cross;
inline double radius(const Body& a) { return a.radiusSolar*solarRadiusM/auM; }
inline double inertia(const Body& a) { return a.inertiaFactor*a.massSolar*radius(a)*radius(a); }
inline void check(bool valid,const char* why) {
    if (!valid) throw std::invalid_argument(why);
}
inline Vec unit(Vec v) {
    const double n=norm(v);
    check(n>0 && std::isfinite(n),"dynamics: invalid direction");
    return scale(v,1/n);
}
inline void validate(const System& s) {
    check(s.target<s.bodies.size() && !s.bodies[s.target].star &&
          norm(s.bodies[s.target].spin)>0,"dynamics: select a rotating nonstellar body");
    bool hasStar=false;
    for (const auto& a:s.bodies) {
        hasStar|=a.star;
        check(a.massSolar>0 && a.radiusSolar>0 && a.inertiaFactor>0 && a.inertiaFactor<=1 &&
              a.k2>=0 && a.lagSeconds>=0 && (a.star ? a.tempK>0 && !a.moon : a.tempK==0) &&
              std::isfinite(a.massSolar+a.radiusSolar+a.tempK+a.k2+a.lagSeconds) &&
              inertia(a)>0 && std::isfinite(inertia(a)) &&
              std::isfinite(norm(a.position)+norm(a.velocity)+norm(a.spin)) &&
              std::abs(norm(a.prime)-1)<1e-8 && std::abs(dot(a.spin,a.prime))<=1e-8*norm(a.spin),
              "dynamics: invalid body or orientation");
    }
    check(hasStar,"dynamics: missing star");
}
inline void recenter(System& s) {
    double mass=0;
    Vec p{},v{};
    for (const auto& a:s.bodies) {
        mass+=a.massSolar;
        p=add(p,scale(a.position,a.massSolar));
        v=add(v,scale(a.velocity,a.massSolar));
    }
    for (auto& a:s.bodies) {
        a.position=sub(a.position,scale(p,1/mass));
        a.velocity=sub(a.velocity,scale(v,1/mass));
    }
}
} // namespace detail

inline System setup(int scenario) {
    detail::check(scenario>=0 && scenario<=2,"dynamics: unknown preset");
    const auto reference=multiple::orbits::setup(scenario==1 ? 2 : 0);
    System s;
    for (int i=0;i<reference.stars;++i) {
        const auto& a=reference.bodies[i];
        s.bodies.push_back({true,a.massSolar,a.radiusSolar,a.tempK,a.position,a.velocity,
                            {0,0,2*pi/25},{1,0,0},.07,0,0});
    }
    constexpr double gmSun=1.3271244e11; // km³/s²
    const double earth=398600.4/gmSun,moon=4902.8/gmSun,giant=126686500./gmSun;
    const double tilt=23.44*pi/180,omega=2*pi/.99726968;
    const double r=scenario==1 ? .7048 : 1;
    const double stellar=scenario==1 ? .6897+.20255 : 1;
    const double inner=stellar+earth+(scenario==2 ? moon : 0);
    const double speed=std::sqrt(gravity*inner/r);
    s.target=s.bodies.size();
    s.bodies.push_back({false,earth,6371000./solarRadiusM,0,{r,0,0},{0,speed,0},
                        {0,-omega*std::sin(tilt),omega*std::cos(tilt)},{1,0,0},.3308,.305,698});
    if (scenario==2) {
        // Circular osculating Earth–Moon pair around their joint barycentre.
        const double d=384400000./auM,v=std::sqrt(gravity*(earth+moon)/d);
        auto& e=s.bodies[s.target];
        e.position.x-=d*moon/(earth+moon);
        e.velocity.y-=v*moon/(earth+moon);
        s.bodies.push_back({false,moon,1737400./solarRadiusM,0,
            {r+d*earth/(earth+moon),0,0},{0,speed+v*earth/(earth+moon),0},
            {0,0,v/d},{1,0,0},.393142,.024059,8640,true});
        // The giant orbits the interior subsystem's centre of mass.
        s.bodies.push_back({false,giant,71492000./solarRadiusM,0,
            {5.2+r*(earth+moon)/inner,0,0},{0,std::sqrt(gravity*(inner+giant)/5.2)
            +speed*(earth+moon)/inner,0},{0,0,2*pi/.41354},{1,0,0},.254,.38,.001842});
    }
    detail::recenter(s);
    detail::validate(s);
    return s;
}

namespace detail {
inline void pairCheck(const Body& a,const Body& b,double dt,bool tides) {
    const Vec r=sub(b.position,a.position),v=sub(b.velocity,a.velocity);
    const double d=norm(r),speed=norm(v);
    check(d>radius(a)+radius(b) && std::isfinite(d+speed),"dynamics: contact or invalid separation");
    const double n=std::sqrt(gravity*(a.massSolar+b.massSolar)/(d*d*d));
    check(dt*std::max(n,speed/d)<=.05,"dynamics: refine step for encounter");
    if (tides && a.k2>0)
        check((norm(a.spin)+speed/d)*a.lagSeconds/dayS<=.2,
              "dynamics: lag outside weak-friction approximation");
}

// C/r^6 is twice the magnitude of the conservative potential of the
// bulge on a due to b. Using R/r avoids fifth powers of large distances.
inline double bulge(const Body& a,const Body& b,double d) {
    const double x=radius(a)/d,xx=x*x;
    return gravity*a.k2*b.massSolar*b.massSolar*x*xx*xx/d;
}
inline void impulse(Body& a,Body& b,Vec onB) {
    a.velocity=sub(a.velocity,scale(onB,1/a.massSolar));
    b.velocity=add(b.velocity,scale(onB,1/b.massSolar));
}

// Exact dissipative subflow at frozen separation. Radial relative motion
// and tangential slip decay with different inverse effective masses.
inline void friction(Body& a,Body& b,double h) {
    if (a.k2==0 || a.lagSeconds==0) return;
    const Vec r=sub(b.position,a.position);
    const double rr=dot(r,r),I=inertia(a);
    const Vec slip=sub(sub(b.velocity,a.velocity),cross(a.spin,r));
    const Vec radial=scale(r,dot(slip,r)/rr), tangent=sub(slip,radial);
    const double inv=1/a.massSolar+1/b.massSolar, effective=inv+rr/I;
    const double x=3*bulge(a,b,std::sqrt(rr))*(a.lagSeconds/dayS)*h/rr;
    const double dr=std::expm1(-3*x*inv),dt=std::expm1(-x*effective);
    const Vec jt=scale(tangent,dt/effective);
    impulse(a,b,add(scale(radial,dr/inv),jt));
    a.spin=sub(a.spin,scale(cross(r,jt),1/I));
    // Loss of relative kinetic energy, without subtracting two total energies.
    a.heat-=.5*(dot(radial,radial)*dr*(2+dr)/inv+
                dot(tangent,tangent)*dt*(2+dt)/effective);
}

// Minimal rotation of the equatorial frame under a change in spin axis.
// For a stopped or reversed spin, retain its meridian where possible.
inline void align(Body& a,Vec previous) {
    if (norm(a.spin)==0) return;
    const Vec n=unit(a.spin);
    if (norm(previous)>0) {
        const Vec old=unit(previous);
        const double den=1+dot(n,old);
        if (den>1e-10) a.prime=sub(a.prime,scale(add(old,n),dot(a.prime,n)/den));
    }
    a.prime=sub(a.prime,scale(n,dot(a.prime,n)));
    if (norm(a.prime)<1e-10)
        a.prime=cross(n,std::abs(n.x)<.8 ? Vec{1,0,0}:Vec{0,1,0});
    a.prime=unit(a.prime);
}

inline void halfKick(System& s,double dt,bool tides,bool reverse) {
    const double h=dt/2;
    const std::size_t n=s.bodies.size();
    // In the second kick reverse the order of pairs AND the order of
    // gravity and each directional dissipation impulse within the pair.
    for (std::size_t u=0;u<n;++u) {
        const auto i=reverse ? n-1-u : u;
        for (std::size_t w=0;w<n-i-1;++w) {
            auto& a=s.bodies[i];
            auto& b=s.bodies[reverse ? n-1-w : i+1+w];
            pairCheck(a,b,dt,tides);
            pairCheck(b,a,dt,tides);
            const Vec r=sub(b.position,a.position);
            const double d=norm(r);
            const auto gravityKick=[&] {
                const double force=gravity*a.massSolar*b.massSolar/d+
                    (tides ? 3*(bulge(a,b,d)+bulge(b,a,d)) : 0);
                impulse(a,b,scale(r,-h*force/(d*d)));
            };
            if (!reverse) gravityKick();
            if (tides) {
                const Vec oldA=a.spin,oldB=b.spin;
                if (reverse) { friction(b,a,h); friction(a,b,h); }
                else { friction(a,b,h); friction(b,a,h); }
                align(a,oldA);
                align(b,oldB);
            }
            if (reverse) gravityKick();
        }
    }
}

inline void drift(System& s,double dt) {
    for (std::size_t i=0;i<s.bodies.size();++i) {
        const auto& a=s.bodies[i];
        for (std::size_t j=0;j<i;++j) {
            const auto& b=s.bodies[j];
            const Vec r=sub(a.position,b.position),v=sub(a.velocity,b.velocity);
            const double t=dot(v,v)>0 ? std::clamp(-dot(r,v)/dot(v,v),0.,dt) : 0;
            check(norm(add(r,scale(v,t)))>radius(a)+radius(b),"dynamics: collision during drift");
        }
    }
    for (auto& a:s.bodies) {
        a.position=add(a.position,scale(a.velocity,dt));
        const double speed=norm(a.spin);
        if (speed>0) {
            const double angle=dt*speed;
            const auto side=cross(unit(a.spin),a.prime);
            a.prime=unit(add(scale(a.prime,std::cos(angle)),scale(side,std::sin(angle))));
        }
    }
}
} // namespace detail

inline void step(System& s,double dtDays,bool tides=true) {
    detail::check(dtDays>0 && dtDays<=1,"dynamics: expected 0 < step <= 1 day");
    detail::validate(s);
    System next=s;
    // Keep step heat local: a small later increment must survive even
    // when the cumulative released energy is already large.
    for (auto& a:next.bodies) a.heat=0;
    detail::halfKick(next,dtDays,tides,false);
    detail::drift(next,dtDays);
    detail::halfKick(next,dtDays,tides,true);
    next.heat=0;
    for (std::size_t i=0;i<next.bodies.size();++i) {
        auto& a=next.bodies[i];
        a.powerW=a.heat*joules/(dtDays*dayS);
        a.heat+=s.bodies[i].heat;
        next.heat+=a.heat;
        detail::check(std::isfinite(a.powerW+next.heat),"dynamics: heating overflow");
    }
    detail::validate(next);
    s=std::move(next);
}

inline double energy(const System& s,bool tides=true) {
    detail::validate(s);
    double mass=0,kinetic=0,other=0;
    for (std::size_t i=0;i<s.bodies.size();++i) {
        const auto& a=s.bodies[i];
        mass+=a.massSolar;
        other+=.5*detail::inertia(a)*detail::dot(a.spin,a.spin);
        for (std::size_t j=0;j<i;++j) {
            const auto& b=s.bodies[j];
            const double d=detail::norm(detail::sub(b.position,a.position));
            const Vec v=detail::sub(b.velocity,a.velocity);
            detail::check(d>detail::radius(a)+detail::radius(b),"dynamics: overlap");
            kinetic+=.5*a.massSolar*b.massSolar*detail::dot(v,v);
            other-=gravity*a.massSolar*b.massSolar/d;
            if (tides) other-=.5*(detail::bulge(a,b,d)+detail::bulge(b,a,d));
        }
    }
    return kinetic/mass+other;
}

inline Vec angular(const System& s) {
    detail::validate(s);
    double mass=0;
    Vec orbital{},spin{};
    for (std::size_t i=0;i<s.bodies.size();++i) {
        const auto& a=s.bodies[i];
        mass+=a.massSolar;
        spin=detail::add(spin,detail::scale(a.spin,detail::inertia(a)));
        for (std::size_t j=0;j<i;++j) {
            const auto& b=s.bodies[j];
            const Vec l=detail::cross(detail::sub(b.position,a.position),detail::sub(b.velocity,a.velocity));
            orbital=detail::add(orbital,detail::scale(l,a.massSolar*b.massSolar));
        }
    }
    return detail::add(spin,detail::scale(orbital,1/mass));
}
inline double momentum(const System& s) { return detail::norm(angular(s)); }

inline System load(std::istream& in) {
    System result;
    long long count,target;
    detail::check(bool(in>>count>>target) && count>=2 && target>=0 && target<count,
                  "dynamics: expected count and zero-based target");
    result.target=static_cast<std::size_t>(target);
    for (long long i=0;i<count;++i) {
        std::string kind;
        Body a;
        auto& p=a.position;
        auto& v=a.velocity;
        auto& w=a.spin;
        auto& x=a.prime;
        detail::check(bool(in>>kind>>a.massSolar>>a.radiusSolar>>a.tempK
            >>p.x>>p.y>>p.z>>v.x>>v.y>>v.z>>w.x>>w.y>>w.z>>x.x>>x.y>>x.z
            >>a.inertiaFactor>>a.k2>>a.lagSeconds),"dynamics: incomplete body");
        a.star=kind=="star";
        a.moon=kind=="moon";
        detail::check(a.star || a.moon || kind=="planet","dynamics: unknown body kind");
        result.bodies.push_back(a);
    }
    detail::validate(result);
    for (const auto& a:result.bodies) for (const auto& b:result.bodies)
        if (&a!=&b) detail::pairCheck(a,b,0,true);
    return result;
}

inline void verify() {
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("dynamics: conservation or refinement");
    };
    // Exercise the tidal operator separately: an orbital energy drift in
    // the full step must not mask a spin torque or a missing heat term.
    for (double omega : {4.,8.,12.}) {
        System s;
        s.target=1;
        s.bodies={{true,.001,.1,3000,{},{},{0,0,omega},{1,0,0},.3,.3,100},
                  {false,.001,.1,0,{.002,0,0},{0,.016,0},{0,0,1},{1,0,0},.3,0,0}};
        const double before=energy(s);
        const auto initial=angular(s);
        auto& a=s.bodies[0];
        auto& b=s.bodies[1];
        detail::friction(a,b,.01);
        require(detail::norm(detail::sub(initial,angular(s)))<1e-14*detail::norm(initial));
        require(std::abs(a.velocity.y+b.velocity.y-.016)<1e-17);
        if (omega==8) require(a.heat==0 && a.spin.z==omega);
        else require(a.heat>0 && (a.spin.z-omega)*(8-omega)>0 &&
                     std::abs((before-energy(s))/a.heat-1)<1e-6);
    }
    // A pure radial slip heats the deformed body without exerting torque.
    auto inbound=setup(0);
    auto& a=inbound.bodies[1];
    auto& b=inbound.bodies[0];
    a.spin={};
    b.velocity={.002,0,0};
    a.velocity={};
    detail::friction(a,b,.1);
    require(a.heat>0 && detail::norm(a.spin)==0);
    // Verify full kicks including back reaction beyond the former 3-star limit.
    auto many=setup(2);
    for (int i=0;i<5;++i) {
        auto body=many.bodies[0];
        body.position={10.+5*i,1.,2.};
        body.velocity={0,.004,0};
        many.bodies.push_back(body);
    }
    const auto p0=angular(many);
    const auto velocity=many.bodies[0].velocity;
    step(many,1./96);
    require(detail::norm(detail::sub(p0,angular(many)))<1e-12*detail::norm(p0) &&
            detail::norm(detail::sub(many.bodies[0].velocity,velocity))>0);
    for (int id=0;id<3;++id) {
        auto coarse=setup(id),fine=coarse,off=coarse;
        const double e=energy(coarse);
        const Vec l=angular(coarse);
        for (int i=0;i<96*5;++i) {
            step(coarse,1./96);
            step(fine,1./192);
            step(fine,1./192);
            step(off,1./96,false);
        }
        const auto& c=coarse.bodies[coarse.target];
        const auto& f=fine.bodies[fine.target];
        require(coarse.heat>0 && off.heat==0 && c.powerW>0 &&
                std::abs(coarse.heat/fine.heat-1)<.01 &&
                std::abs((energy(coarse)+coarse.heat)/e-1)<1e-5 &&
                detail::norm(detail::sub(angular(coarse),l))<1e-8*detail::norm(l) &&
                detail::norm(detail::sub(c.position,f.position))<.001 &&
                detail::norm(detail::sub(c.spin,f.spin))<1e-5);
    }
    std::istringstream input("2 1 star 1 1 5772 0 0 0 0 0 0 0 0 .25 1 0 0 .07 0 0 "
                             "planet .000003 .009 0 1 0 0 0 .0172 0 0 0 6 1 0 0 .33 .3 600 42");
    auto parsed=load(input);
    int marker=0;
    require((input>>marker) && marker==42 && parsed.bodies.size()==2);
    parsed.bodies[1].position={};
    bool rejected=false;
    try { step(parsed,.01); } catch (const std::invalid_argument&) { rejected=true; }
    require(rejected);
}
} // namespace systems::dynamics
