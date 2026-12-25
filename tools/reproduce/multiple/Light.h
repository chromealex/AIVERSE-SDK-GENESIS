// GPU-TWIN: exempt — optional offline reference calculation.
// Science S10b. Instantaneous stellar beams at a common test particle.
#pragma once
#include "Orbits.h"
#include "Exoplanet.h"
#include "../kerr/Radiation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <stdexcept>
#include <vector>

namespace multiple::light {
struct Beam {
    double distanceAU,visible,bolometricWm2,uvWm2,parPhotonsM2S,inner,outer;
};
struct Result {
    std::vector<Beam> beams;
    double bolometricWm2=0,uvWm2=0,parPhotonsM2S=0,inner=0,outer=0;
};

namespace detail {
using orbits::Vec;
namespace sky=kerr::radiation;
namespace hz=aiverse::genesis::exoplanet::detail;
using sky::pi;
struct Colour {
    double tempK=0,emission=0,uv=0,par=0,inner=0,outer=0;
};

inline Colour spectrum(double t) {
    // Stars retain their temperature across time steps. Cache exact keys only.
    static thread_local std::array<Colour,16> cache{};
    static thread_local size_t next=0;
    for (const auto& k : cache) if (k.tempK==t) return k;
    using sky::detail::tail;
    const double kT=sky::kB*t,nm=sky::h*sky::c*1e9/kT;
    const double uv=(tail<3>(nm/400)-tail<3>(nm/100))/sky::planckNorm;
    const double par=(tail<2>(nm/700)-tail<2>(nm/400))/(sky::planckNorm*kT);
    return cache[next++%cache.size()]={t,sky::sigma*t*t*t*t,uv,par,
        1/(hz::earthFlux*hz::seff(hz::runaway,t)),
        1/(hz::earthFlux*hz::seff(hz::maxGreenhouse,t))};
}

inline double scalar(Vec a,Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec product(Vec a,Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline Vec delta(Vec a,Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec scaled(Vec a,double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double squared(Vec a) { return scalar(a,a); }
inline double lengthOf(Vec a) { return std::sqrt(squared(a)); }

struct Disc {
    Vec n;
    double distance,radius,s,c,depth; // AU, AU, sin and cos of angular radius, AU
};
inline double angle(Vec a,Vec b) {
    return std::atan2(lengthOf(product(a,b)),scalar(a,b));
}

// Project the visible boundary onto the plane normal to the source.
// Arc endpoints give the triangle, then add the projected circular segment.
// The midpoint test is constant on an open arc between successive cuts.
inline double boundary(std::span<const Disc> discs,size_t i) {
    const auto& a=discs[i];
    const Vec axis=std::abs(a.n.z)<.8 ? Vec{0,0,1} : Vec{1,0,0};
    const Vec u=product(axis,a.n),x=scaled(u,1/lengthOf(u)),y=product(a.n,x);
    const auto point=[&](double t) {
        const double l=a.s*std::cos(t),m=a.s*std::sin(t);
        return Vec{a.c*a.n.x+l*x.x+m*y.x,a.c*a.n.y+l*x.y+m*y.y,a.c*a.n.z+l*x.z+m*y.z};
    };
    std::vector<double> cuts{0,2*pi};
    for (size_t j=0;j<discs.size();++j) if (i!=j) {
        const auto& b=discs[j];
        const double separation=lengthOf(product(a.n,b.n));
        if (separation==0) continue;
        // (cos beta - cos alpha cos d)/(sin alpha sin d), without subtracting
        // nearly equal cosines. Include grazing contacts as possible cuts.
        const double z=((a.s-b.s)*(a.s+b.s)/(a.c+b.c)+
                        .5*a.c*squared(delta(a.n,b.n)))/(a.s*separation);
        if (std::abs(z)>1+1e-12) continue;
        const double phi=std::atan2(scalar(y,b.n),scalar(x,b.n));
        const double h=std::acos(std::clamp(z,-1.,1.));
        for (double t : {phi-h,phi+h}) cuts.push_back(t<0 ? t+2*pi : t);
    }
    std::sort(cuts.begin(),cuts.end());
    const Vec n=discs[0].n;
    double area=0;
    for (size_t k=1;k<cuts.size();++k) {
        const double l=cuts[k-1],r=cuts[k],dt=r-l;
        if (dt==0) continue;
        const Vec middle=point((l+r)/2);
        bool exposed=true;
        for (size_t j=0;j<discs.size();++j) if (i!=j) {
            const Disc& b=discs[j];
            const bool inside=squared(delta(middle,b.n))<2*b.s*b.s/(1+b.c);
            if (inside!=(j==0)) { exposed=false; break; }
        }
        if (!exposed) continue;
        const Vec p=delta(point(l),n),q=delta(point(r),n);
        area+=scalar(n,product(p,q))+a.s*a.s*scalar(n,a.n)*(dt-std::sin(dt));
    }
    return area/2;
}

inline double visible(std::span<const Disc> all,const Disc& source) {
    std::vector<Disc> discs;
    for (const Disc& b : all) {
        // Along any common ray the two intersection distances with a star
        // have geometric mean sqrt(d^2 - R^2). Disjoint stars cannot interleave.
        if (b.depth>=source.depth) continue;
        const double sum=source.s+b.s;
        if (squared(delta(source.n,b.n))>2*sum*sum) continue;
        const double d=angle(source.n,b.n),alpha=std::asin(source.s),beta=std::asin(b.s);
        if (d>=alpha+beta) continue;
        if (d+alpha<=beta) return 0;
        if (discs.empty()) discs.push_back(source);
        // Remove contained masks, including coincident apparent discs.
        bool redundant=false;
        for (size_t j=1;j<discs.size();) {
            const double gap=angle(b.n,discs[j].n),gamma=std::asin(discs[j].s);
            if (gap+beta<=gamma) { redundant=true; break; }
            if (gap+gamma<=beta) { discs[j]=discs.back(); discs.pop_back(); }
            else ++j;
        }
        if (!redundant) discs.push_back(b);
    }
    if (discs.empty()) return 1;
    double area=boundary(discs,0);
    for (size_t j=1;j<discs.size();++j) area-=boundary(discs,j);
    return std::clamp(area/(pi*source.s*source.s),0.,1.);
}
} // namespace detail

inline Result evaluate(std::span<const orbits::Body> stars,orbits::Vec target) {
    using namespace detail;
    if (stars.empty()) throw std::invalid_argument("light: no stars");
    std::vector<Disc> discs;
    discs.reserve(stars.size());
    for (const auto& star : stars) {
        const auto offset=delta(star.position,target);
        const double r=star.radiusSolar*(orbits::solarRadiusM/orbits::auM),d=lengthOf(offset);
        if (!(star.tempK>=2600 && star.tempK<=7200 && r>0 && d>r && std::isfinite(d)))
            throw std::invalid_argument("light: expected 2600..7200 K and exterior target");
        for (size_t i=0;i<discs.size();++i)
            if (lengthOf(delta(star.position,stars[i].position))<=r+discs[i].radius)
                throw std::invalid_argument("light: stellar photospheres touch or intersect");
        const double s=r/d,c=std::sqrt((1-s)*(1+s));
        if (c==0 || s*s==0) throw std::invalid_argument("light: unresolved angular radius");
        discs.push_back({scaled(offset,1/d),d,r,s,c,d*c});
    }
    Result result;
    result.beams.reserve(stars.size());
    for (size_t i=0;i<stars.size();++i) {
        const Disc& a=discs[i];
        const auto k=spectrum(stars[i].tempK);
        const double v=visible(discs,a),f=k.emission*a.s*a.s*v;
        const Beam b{a.distance,v,f,f*k.uv,f*k.par,f*k.inner,f*k.outer};
        result.beams.push_back(b);
        result.bolometricWm2+=f;
        result.uvWm2+=b.uvWm2;
        result.parPhotonsM2S+=b.parPhotonsM2S;
        result.inner+=b.inner;
        result.outer+=b.outer;
    }
    return result;
}

inline Result evaluate(const orbits::System& s) {
    if (s.stars<1 || static_cast<size_t>(s.stars)>=s.bodies.size())
        throw std::invalid_argument("light: missing star or target");
    return evaluate({s.bodies.data(),static_cast<size_t>(s.stars)},s.bodies[s.stars].position);
}

inline void verify() {
    using orbits::Body;
    using detail::pi;
    const auto require=[](bool ok,const char* why) { if (!ok) throw std::runtime_error(why); };
    const auto near=[](double a,double b) { return std::abs(a-b)<=1e-10*std::max(1.,std::abs(b)); };
    const auto single=[](const Body& b) { return evaluate({&b,1},{}); };
    Body sun{1,1,5772,{1,0,0},{}};
    const auto solar=single(sun);
    // Independent midpoint wavelength quadrature, 0.01 nm increments.
    require(near(solar.bolometricWm2,1361.16323074) && near(solar.uvWm2,165.748281141) &&
            near(solar.parPhotonsM2S,1.371483102032e21),"light: solar absolute spectral flux");
    sun.position.x=2;
    require(near(single(sun).bolometricWm2*4,solar.bolometricWm2),"light: inverse square");
    sun.tempK=5780;
    const auto solarEdge=single(sun);
    require(near(solarEdge.inner,solarEdge.bolometricWm2/(1361*1.107)) &&
            near(solarEdge.outer,solarEdge.bolometricWm2/(1361*.356)),"light: HZ normalization");
    const std::array<Body,4> separated{{sun,{1,.3,2600,{0,1,0},{}},
                                      {1,.9,7200,{-2,0,0},{}},{1,.6,4000,{0,0,1},{}}}};
    const auto all=evaluate(separated,{});
    double f=0,u=0,p=0,inner=0,outer=0;
    for (const auto& star : separated) {
        const auto one=single(star);
        f+=one.bolometricWm2; u+=one.uvWm2; p+=one.parPhotonsM2S;
        inner+=one.inner; outer+=one.outer;
    }
    require(near(all.bolometricWm2,f) && near(all.uvWm2,u) && near(all.parPhotonsM2S,p) &&
            near(all.inner,inner) && near(all.outer,outer) &&
            !near(inner,f/(1361*1.107)),"light: separate physical and HZ sums");

    // Apparent discs with chosen sine radii, independent of observer distance.
    const auto star=[](double d,double t,double s) {
        return Body{1,d*s*orbits::auM/orbits::solarRadiusM,5772,
                    {d*std::cos(t),d*std::sin(t),0},{}};
    };
    const auto back=star(4,0,.1),front=star(1,0,.05);
    const auto concentric=evaluate(std::array{back,star(2,0,.05),front},{});
    require(near(concentric.beams[0].visible,.75) && concentric.beams[1].visible==0 &&
            concentric.beams[2].visible==1 && near(concentric.bolometricWm2,single(back).bolometricWm2),
            "light: coincident foreground discs");
    const auto total=evaluate(std::array{back,star(1,0,.15)},{});
    require(total.beams[0].bolometricWm2==0 && total.beams[0].parPhotonsM2S==0 &&
            total.beams[0].inner==0 && total.beams[0].uvWm2==0,"light: total eclipse");
    // Two equal projected ellipses inside the source. Rescaling their common
    // horizontal axis yields the independent two-circle lens area formula.
    for (double s : {1e-5,.01,.1}) {
        const double t=.2*s,b=.4*s;
        auto pair=std::array{star(4,0,s),star(2,-t,b),star(1,t,b)};
        const double k=std::sqrt(1-b*b)*std::tan(t)/b;
        const double expected=1-2*.16*std::cos(t)*(1-(std::acos(k)-k*std::sqrt(1-k*k))/pi);
        const auto v=evaluate(pair,{});
        require(near(v.beams[0].visible,expected) && v.beams[1].visible>0 && v.beams[1].visible<1 &&
                v.beams[2].visible==1,"light: overlapping eclipses");
        std::swap(pair[0],pair[2]);
        const auto reversed=evaluate(pair,{});
        require(near(reversed.beams[2].visible,expected) &&
                near(reversed.bolometricWm2,v.bolometricWm2),"light: order dependence");
    }
    auto rejected=[](const auto& stars) {
        try { (void)evaluate(stars,{}); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    sun.tempK=7201;
    require(rejected(std::array{sun}) && rejected(std::array{back,back}) &&
            rejected(std::array{star(1,0,1.1)}) && rejected(std::array<Body,0>{}),
            "light: invalid inputs");
}
} // namespace multiple::light
