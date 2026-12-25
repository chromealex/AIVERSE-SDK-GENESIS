#pragma once
// What rises from open lava, by the air of the place: numbers only, no renderer. For the layer examples/world/Fumes.h; docs/volcanoes.md, "Пар и дым над лавой".
//
//   hold    how far the air keeps a puff together: nothing below 100 Pa, where gas flies apart on the spot, all of it from 20 kPa up. On Mars a third
//   steam   white: there must be water (a wet climate, rain, snow, soaked ground), and an air cold enough for it to turn into drops: over the boiling point of
//           water at that pressure steam stays clear
//   smoke   bluish: sulphur dioxide and its droplets, from every melt, dry or wet
//   shore   steam where lava runs into a sea: there is water enough whatever the climate
//
// Boiling: Clausius and Clapeyron from 373.15 K at 101325 Pa, 40.66 kJ/mol. The shares themselves, heights and speeds are drawn by eye.
#include <algorithm>
#include <cmath>

namespace genesis::planet {

struct FumesAir {
    double pressurePa=0, gravity=9.80665, groundC=15;
    bool water=false;                               // has it weather of water (Clime::Water)
    double rainMm=0;                                // a year
    double fallMmh=0, snow=0, wet=0, wind=4;        // now: what falls, the share of flakes in it, soaked ground 0..1, m/s
};
struct Fumes {
    double hold=0, steam=0, smoke=0, shore=0;       // 0..1
    double rain=0;                                  // how hard it falls on the lava, 0..1: then even the crust steams
    double tall=0, rise=0, lean=0;                  // metres; m/s; metres down the wind for one up
    bool any() const { return hold>0; }

    static double ramp(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }
    static double holds(double pressurePa) { return pressurePa<=100 ? 0 : ramp(2,4.3,std::log10(pressurePa)); }
    static double boilC(double pressurePa) { return 1/std::max(1/373.15-8.314/40660*std::log(std::max(pressurePa,1.)/101325),1/647.)-273.15; }      // no higher than the critical point

    static Fumes of(const FumesAir& a) {
        Fumes f; f.hold=holds(a.pressurePa); if (f.hold<=0) return f;
        const double boil=boilC(a.pressurePa), drops=(.5+.5*ramp(30,-5,a.groundC))*(1-ramp(boil-40,boil,a.groundC));
        const double climate=a.water ? .35*ramp(100,1500,a.rainMm) : 0, lies=a.water ? .6*ramp(1,-4,a.groundC)*ramp(50,400,a.rainMm) : 0;
        f.rain=a.water ? ramp(0,5,a.fallMmh)*(1-.4*a.snow) : 0; const double wet=1-(1-climate)*(1-lies)*(1-.85*f.rain)*(1-.4*std::clamp(a.wet,0.,1.));
        f.steam=f.hold*drops*wet; f.shore=f.hold*drops; f.smoke=f.hold*.42;
        // A light body lets it rise higher, a dense air slows it, a strong wind lays it down.
        const double g=std::clamp(9.80665/std::max(a.gravity,.1),.4,4.), thick=std::clamp(a.pressurePa/101325,.02,100.), wind=std::clamp(a.wind,.4,30.);
        f.tall=std::min(88*std::sqrt(g)*std::pow(thick,-.12)/(1+wind/22),130.); f.rise=3.4*std::pow(thick,-.15); f.lean=std::min(wind/f.rise*.7,3.); return f;
    }
};

} // namespace genesis::planet
