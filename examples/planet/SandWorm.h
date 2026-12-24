#pragma once
// The sand worm of Arrakis («песчаный червь»): a giant that swims through the sand of a planet covered by it, after the novel; its size is that of a grown one there.
// Here is where it is: a function of place and time without a renderer. examples/world/SandWormLayer.h draws it. docs/film-planets.md
// Here is where it is: a function of place and time without a renderer. examples/world/SandWormLayer.h draws it. docs/film-planets.md
//
// It keeps to one ring over open sand and goes along it at one speed. Twice a lap it comes out, bends over and goes in again. The whole body follows the way of
// its nose, so nothing slides: a point `back` metres behind the nose is where the nose was back/speed seconds ago.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace genesis::planet {

struct SandWorm {
    static constexpr double kLong=250, kHalf=11;        // metres: mouth to tail, half the width of the trunk. Nothing alive comes near it.
    static constexpr double kRing=400;                  // radius of the ring before it is bent
    static constexpr double kSpeed=24;                  // m/s
    static constexpr double kDeep=14;                   // the middle of the body under the sand while it travels
    static constexpr double kHigh=44, kReach=190;      // of a leap: the middle over the sand at its top; from there to where it is down again, along the ring
    static constexpr int kLeaps=2, kKnots=128;

    struct Point { double x=0, y=0; };                  // metres east and north of the middle of the ring

    SandWorm() { double s=0; Point was=bent(0); way_[0]=0; for (int i=1;i<=kSteps;++i) { const Point p=bent(2*kPi*i/kSteps); s+=std::hypot(p.x-was.x,p.y-was.y); way_[std::size_t(i)]=s; was=p; } }
    /// Metres of one lap.
    double lap() const { return way_[kSteps]; }
    double wrap(double s) const { return s-std::floor(s/lap())*lap(); }
    /// Along the ring, metres from its eastern point, against the clock on a map.
    Point at(double s) const {
        s=wrap(s); const auto i=std::clamp(std::size_t(std::upper_bound(way_.begin(),way_.end(),s)-way_.begin()),std::size_t(1),std::size_t(kSteps));
        return bent(2*kPi*(double(i)-1+(s-way_[i-1])/(way_[i]-way_[i-1]))/kSteps);
    }
    /// The top of a leap, along the ring.
    double leap(int k) const { return lap()*(k+.5)/kLeaps; }
    /// From the nearest top, below zero before it.
    double from(double s) const { const double step=lap()/kLeaps, q=wrap(s)-step*.5; return q-std::round(q/step)*step; }
    /// The middle of the body over the sand, below zero under it.
    double lift(double s) const { const double x=from(s)/kReach; if (std::fabs(x)>=1) return -kDeep; const double c=std::cos(x*kPi/2); return -kDeep+(kDeep+kHigh)*c*c; }
    /// How far from the top of a leap its middle goes through the surface.
    static double gate() { return std::acos(std::sqrt(kDeep/(kDeep+kHigh)))*2/kPi*kReach; }
    /// Is any of it over the sand while the nose is there?
    bool out(double nose) const { const double x=from(nose), g=gate(); return x>-g && x<g+kLong; }
    /// Seconds until the nose comes out next.
    double wait(double nose) const { const double step=lap()/kLeaps, x=from(nose)+gate(); return (x<=0 ? -x : step-x)/kSpeed; }
    /// The swell over it, metres, `back` behind the nose and `side` of the ring: the sand it lifts while it is near below, two banks that sink again behind it.
    double swell(double nose, double back, double side) const {
        const double h=lift(nose-back), under=ease((1.5-h)/6)*ease((back+24)/34)*(1-ease((back-kLong*.55)/(kLong*.45)));
        const double behind=std::max(back-kLong*.6,0.), wake=ease(behind/45)*std::exp(-behind/170)*ease((4-h)/8), a=side/16, b=(std::fabs(side)-16)/7.5;
        return 8*under*std::exp(-a*a)+2.8*wake*std::exp(-b*b)+rim(nose,nose-back,side);
    }
    /// The heap round the place where it comes out or goes in, while it passes and for a while after.
    double rim(double nose, double s, double side) const {
        const double x=from(s), g=gate(); double all=0;
        for (double e:{-g,g}) { const double past=from(nose)-e, since=past<-90 ? past+lap()/kLeaps : past, r=std::hypot((x-e)*.72,side), k=(r-18)/6.8; all+=5.2*ease(since/20)*std::exp(-std::max(since-kLong,0.)/150)*std::exp(-k*k); }
        return all;
    }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }

    /// Is the whole ring open sand? share(dir): of the ground under a deep sea of sand, 0..1.
    template<class F> static bool open(Vec up, double radius, const F& share) {
        const SandWorm r; for (int i=0;i<24;++i) for (double w:{-75.,0.,75.}) { const Point p=r.at(r.lap()*i/24); const double k=1+w/std::hypot(p.x,p.y); if (share(over(up,radius,{p.x*k,p.y*k}))<.9) return false; }
        return true;
    }
    static Vec east(Vec up) { return normalize(cross(std::fabs(up.y)>.999 ? Vec{1,0,0} : Vec{0,1,0},up)); }
    /// The direction of a place so many metres from the middle.
    static Vec over(Vec up, double radius, Point p) { const Vec e=east(up); return normalize(up*radius+e*p.x+cross(up,e)*p.y); }

private:
    static constexpr int kSteps=512;
    static Point bent(double a) { const double r=kRing*(1+.07*std::sin(2*a+.6)+.045*std::sin(3*a+2)); return {r*std::cos(a),r*std::sin(a)}; }
    std::array<double,kSteps+1> way_{};
};

} // namespace genesis::planet
