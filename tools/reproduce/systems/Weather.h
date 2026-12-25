// GPU-TWIN: exempt — optional offline stellar weather reference.
#pragma once
#include "Dynamics.h"
#include "../multiple/Light.h"
#include "../history/Solar.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace systems {
namespace d=dynamics;
namespace optics=multiple::light::detail;
using d::Vec;
using optics::Disc;
using optics::delta;
using optics::scalar;
using optics::scaled;
using optics::product;
using optics::lengthOf;
using optics::pi;
constexpr double au=149597870700., radiusUnit=695700000./au, seconds=86400.;
inline void check(bool valid,const char* why) {
    if(!valid) throw std::invalid_argument(why);
}
inline Vec plus(Vec a,Vec b){ return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec unit(Vec v) {
    const double r=lengthOf(v);
    check(r>0 && std::isfinite(r),"undefined direction");
    return scaled(v,1/r);
}

// Scenario pulse with a normalized finite-energy profile. Cumulative
// integration avoids sampling an arbitrarily sharp peak at a time node.
constexpr double rise=.02, decay=.08, flareJ=1e26;
inline double cumulative(double t) {
    return t<0 ? rise/(rise+decay)*std::exp(t/rise)
               : 1-decay/(rise+decay)*std::exp(-t/decay);
}
inline double fraction(double day,double dt,double peak) {
    return cumulative(day-peak)-cumulative(day-dt-peak);
}
inline double wind(double distanceAU,double day,double peak,bool pulse=true) {
    constexpr double mass=1.67262192369e-27, density=5e6, speed=400000.;
    const double delay=distanceAU*au/speed/seconds;
    const double t=(day-peak-delay)/.15;
    return density*mass*speed*speed*(pulse?1+3*std::exp(-t*t):1)/(distanceAU*distanceAU);
}
inline double magnetopause(double pressure,double field=31e-6) {
    constexpr double mu0=4*pi*1e-7;
    // Equatorial dipole field doubled by magnetopause currents.
    return std::pow(2*field*field/(mu0*pressure),1./6);
}
inline double lifetime(double mass) {
    return std::min(10*std::pow(mass,-2.5),1e4);
}
inline double bright(double mass,double age) {
    const double end=lifetime(mass);
    return (1-.625*std::min(4.57/end,1.))/(1-.625*age/end);
}
struct Star {
    size_t body;
    double power,uv,par,burst,peak;
};
struct Sky {
    std::vector<Star> stars;
    std::vector<size_t> other;
    std::vector<Disc> discs;
    double ram=0,quietRam=0,emitted=0;
    explicit Sky(const d::System& s) {
        for(size_t i=0;i<s.bodies.size();++i) if(i!=s.target) {
            const auto& b=s.bodies[i];
            if(b.star) {
                check(b.tempK>=2600 && b.tempK<=7200,"stellar temperature outside 2600..7200 K");
                const auto k=optics::spectrum(b.tempK);
                const double r=b.radiusSolar*radiusUnit;
                stars.push_back({other.size(),k.emission*r*r,k.uv,k.par,0,0});
            }
            other.push_back(i);
        }
        check(!stars.empty() && !s.bodies[s.target].star,"expected stellar source and dark target");
        for(size_t i=0;i<stars.size();++i) stars[i].peak=20+300*(i+.5)/stars.size();
        discs.resize(other.size());
    }
    void update(const d::System& s,double day,double dt) {
        ram=quietRam=emitted=0;
        for(auto& star:stars) {
            const double r=lengthOf(delta(s.bodies[other[star.body]].position,
                                          s.bodies[s.target].position));
            ram+=wind(r,day,star.peak);
            quietRam+=wind(r,day,star.peak,false);
            const double energy=flareJ*fraction(day,dt,star.peak);
            emitted+=energy;
            star.burst=energy/(4*pi*au*au*dt*seconds);
        }
        check(ram>0 && std::isfinite(ram),"invalid stellar wind");
    }
    void project(const d::System& s,Vec observer) {
        for(size_t j=0;j<other.size();++j) {
            const auto& b=s.bodies[other[j]];
            const auto v=delta(b.position,observer);
            const double r=b.radiusSolar*radiusUnit,dist=lengthOf(v),h=r/dist;
            check(dist>r && h>0 && std::isfinite(dist),"observer inside body");
            const double c=std::sqrt((1-h)*(1+h));
            discs[j]={scaled(v,1/dist),dist,r,h,c,dist*c};
        }
    }
};
} // namespace systems
