#pragma once
// How muddy water is from place to place in one river, lake or shore: silt that runs in, that a current keeps afloat and that sinks where it is still and deep.
//
//   Turbid::at({p,deep,run,soft,mouth,seed,step})     // 0 clear .. 1 as thick as a flood; smooth from place to place, fixed to the planet
//   Turbid::stir(p, deep, step)                       // of the sea: how many times as thick as the measured mean of its square of some kilometres
//   Turbid::sight(clear, m)                           // metres until a diver sees nothing; `clear`: in the same water without any silt
//
// Who writes it: Vistas.h, Regions.h (Cover::murk), Worker.cpp for the lakes of the Earth and for the sea. Who reads it: the ground's shader (Fresh.h), Ground::murk() for a
// diver and for whatever grows or floats there. The order of things is that of rivers and lakes of the Earth; the numbers are chosen by eye and measured nowhere.
#include "Noise.h"

namespace genesis::planet {

struct Turbid {
    struct Place {
        Vec at;                       // metres from the middle of the planet
        double deep=0, run=0;         // metres of water; 0 still .. 1 a torrent
        double soft=.4;               // bed and banks for a kilometre around: 0 rock and gravel .. 1 soil and mud
        double mouth=0;               // how much of a river that has just run in is in it, 0..1
        std::uint32_t seed=0;
        double step=0;                // metres between the points of the mesh
    };
    static double at(const Place& p) {
        // One bank is a marsh and the next one gravel; there and in clouds of half a kilometre down to some metres the water differs. The small ones only where the mesh holds them.
        const double soft=std::clamp(p.soft+.45*wave(p.at,900,p.seed+901u),0.,1.), deep=std::max(p.deep,0.);
        const double cloud=.75*wave(p.at,460,p.seed+902u)+.55*seen(150,p.step)*wave(p.at,150,p.seed+903u)+.40*seen(46,p.step)*wave(p.at,46,p.seed+904u)+.22*seen(14,p.step)*wave(p.at,14,p.seed+905u);
        // Every wave stirs a bank of soil; a current keeps mud afloat and runs clear over gravel; where it is still and deep all of it sinks.
        const double bank=(.05+.60*soft)*std::exp(-deep/.8), swept=p.run*(.03+.50*soft*soft), still=.03+.24*soft;
        return std::clamp(((still+bank+swept)*(1-.85*Lattice::ramp(3,20,deep))+.55*p.mouth*(1-.6*Lattice::ramp(6,30,deep)))*std::max(1+1.5*cloud,.1),0.,1.);
    }
    static double stir(Vec p, double deep, double step) {
        const double cloud=.75*wave(p,1700,911u)*seen(1700,step)+.55*seen(420,step)*wave(p,420,912u)+.38*seen(110,step)*wave(p,110,913u)+.20*seen(28,step)*wave(p,28,914u);
        return std::clamp((1+.9*std::exp(-std::max(deep,0.)/2.5))*(1+1.1*cloud),.35,2.2);      // the surf works on the bed of the shallows
    }
    static double sight(double clear, double m) { return clear<=.5 ? clear : clear*std::pow(.5/clear,.9*std::clamp(m,0.,1.)); }

private:
    static double seen(double l, double step) { return step>0 ? Lattice::ramp(1.9,3.6,l/step) : 1; }
    /// Noise on a lattice of the planet with cells of `l` metres, about -1..1.
    static double wave(Vec p, double l, std::uint32_t s) {
        const double x=p.x/l+.31, y=p.y/l+.57, z=p.z/l+.13, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz;
        const auto ix=std::uint32_t(std::int32_t(fx)), iy=std::uint32_t(std::int32_t(fy)), iz=std::uint32_t(std::int32_t(fz)); const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        double sum=0;
        for (unsigned k=0;k<8;++k) {
            const unsigned i=k&1, j=k>>1&1, q=k>>2; const std::uint32_t h=Lattice::hash(ix+i,iy+j,iz+q,s);
            const double e=((h&1023u)/511.5-1)*(u-i)+((h>>10&1023u)/511.5-1)*(v-j)+((h>>20&1023u)/511.5-1)*(w-q);
            sum+=e*(i ? fade(u) : 1-fade(u))*(j ? fade(v) : 1-fade(v))*(q ? fade(w) : 1-fade(w));
        }
        return sum*1.5;
    }
};

} // namespace genesis::planet
