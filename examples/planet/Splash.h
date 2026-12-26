#pragma once
// What a drop does where it lands: a thin crown that stands up and falls back, droplets thrown out of its rim, rings on water, a pit in soft ground. No renderer; docs/weather.md, "Брызги".
//   const auto s=Splash::of(clime.air,millimetres,speed,gravity,density,Splash::Pool);   // for one drop of that size
// Out of weight, speed and skin of the drop (its Weber number), the weight of the place and the thickness of the air. Titan's slow heavy drops hardly splash, those of a thick air less than ours.
#include "Weather.h"
#include <algorithm>
#include <cmath>

namespace genesis::planet {

struct Splash {
    enum Onto { Pool, Soil, Stone, kOnto };
    double wide=0, tall=0, lasts=0;         // of the crown: its radius and height, m, and how long it stands, s
    int bits=0; double bit=0, throws=0, up=0, slows=1;       // droplets: how many, their size, m, how fast they leave, m/s, the sine of their way over the ground, s in which the air stops them
    double ring=0, wave=0;                  // rings on water: how fast they run, m/s, and from crest to crest, m
    double pit=0;                           // in wet soil: its radius, m

    /// mm: of the drop; speed: m/s; gravity: m/s2; density: of the air, kg/m3.
    // GIVEN(splash-crown): how wide and high a crown gets for a Weber number and what share of its speed the droplets keep, by drops of water on thin films in the laboratory (Cossali et al. 1997, 2004);
    // on wet sand half of the crown is lost in the pores; replaced by a drop reckoned on the ground of the place.
    static Splash of(const physis::WeatherAir& liquid, double mm, double speed, double gravity, double density, Onto onto) {
        Splash s; const double D=mm*1e-3, rho=std::max(liquid.dropDensity.toDouble(),1.), skin=std::max(liquid.dropSkin.toDouble(),1.)*1e-3, weber=rho*speed*speed*D/skin, thick=rho>900 ? 1e-3 : 2e-4;       // viscosity: water, and thinner liquids of the cold
        const double breaks=weber*std::pow(thick/std::sqrt(rho*skin*D),-.4), k=WeatherRules::ramp(1500,6000,breaks);      // under some 2000 a drop only spreads
        static constexpr double wide[]{.55,.40,.60}, tall[]{.070,.022,.034}, keeps[]{.24,.20,.32}, rises[]{.87,.72,.45}; static constexpr int many[]{7,6,8};
        s.wide=wide[onto]*D*std::pow(weber,.25); s.tall=tall[onto]*D*std::sqrt(weber)*k; s.lasts=2*std::sqrt(2*std::max(s.tall,1e-5)/gravity); s.bits=int(std::lround(many[onto]*k));
        s.bit=.12*D; s.throws=keeps[onto]*speed; s.up=rises[onto]; const double sinks=4000*s.bit*std::pow(gravity/9.80665,.7)*std::pow(1.2/std::max(density,.01),.4)*rho/1000; s.slows=std::clamp(sinks/gravity,.005,5.);
        if (onto==Pool) { s.ring=std::pow(4*gravity*skin/rho,.25); s.wave=2*kPi*std::sqrt(skin/(rho*gravity)); } if (onto==Soil) s.pit=1.6*D;       // the slowest waves of a liquid stay near the drop
        return s;
    }
    /// How high a droplet is after so many seconds, m.
    double height(double t, double gravity) const { return (throws*up+gravity*slows)*slows*(1-std::exp(-t/slows))-gravity*slows*t; }
    /// Drops that land on a square metre in a second, for so many millimetres an hour.
    static double many(double mmh, double mm) { const double D=std::max(mm,.05)*1e-3; return mmh/3.6e6/(kPi/6*D*D*D); }
};

} // namespace genesis::planet
