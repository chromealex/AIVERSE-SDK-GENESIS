#pragma once
// A dawn that comes as a wall (Orthros, docs/alien-systems.md): where the star is about to rise, the ground that has cooled all night is struck by heat, and a
// front of ash and burning gas runs before the light. It is no storm that somebody calls: it stands where the star stands so many degrees under the horizon and
// goes round the planet with it, once a day. Its place follows from the star alone, nothing is remembered. No drawing; examples/world/Daybreak.h draws it with
// the same outline, kOutlineGlsl. The fire is invented: ground at 380 C does not shine yet.
#include "Tile.h"
#include <algorithm>

namespace genesis::planet {

struct DawnFront {
    double tall=0;                                  // of the wall over the ground, m; 0: this planet has none
    double low=-.6*kPi/180;                         // how high the middle of the star stands at its foot, rad: its upper edge is out, the wall hides it
    double deep=30000;                              // from its foot until most of the ash is behind one, m
    static constexpr double kFar=2.5e6;             // nothing of it farther from the foot than this, m

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// Bulges and clefts of its edge, m; s: metres along it. As DustFront::lobes, smaller.
    static double lobes(double s) { return 2600*std::sin(s/41000+.4)+1500*std::sin(s/13700+2.6)+820*std::sin(s/6100+1.1)+900*std::fabs(std::sin(s/5200+.6*std::sin(s/11900)))+330*std::fabs(std::sin(s/1430+.9*std::sin(s/3700))); }
    static constexpr const char* kOutlineGlsl="float dawnLobes(float s){ return 2600.*sin(s/41000.+.4)+1500.*sin(s/13700.+2.6)+820.*sin(s/6100.+1.1)+900.*abs(sin(s/5200.+.6*sin(s/11900.)))+330.*abs(sin(s/1430.+.9*sin(s/3700.))); }\n";

    /// Axes of a place: the way to the star along the ground, and to the right of who looks there; `s`, metres round the star's axis, `in`, metres behind the smooth foot.
    struct Place { Vec sunward, side; double s=0, in=0, morning=0; };
    /// d, sun: unit, axes of the body, +Y its north pole; radius: metres. morning: 1 where the star comes up, 0 where it goes down.
    Place at(Vec d, Vec sun, double radius) const {
        const double mu=dot(d,sun); Vec a=std::fabs(sun.y)<.9 ? Vec{0,1,0} : Vec{1,0,0}; a=normalize(a-sun*dot(a,sun)); const Vec b=cross(sun,a), flat=d-sun*mu; const double x=dot(flat,b), y=dot(flat,a);
        Place p; p.in=radius*(std::asin(std::clamp(mu,-1.,1.))-low); p.s=radius*std::atan2(x,y); const Vec v=sun-d*mu; const double l=length(v); p.sunward=l>1e-9 ? v*(1/l) : a; p.side=cross(p.sunward,d);
        const Vec east=cross(Vec{0,1,0},d); const double e=length(east); p.morning=e>1e-9 ? ramp(-.05,.30,dot(east,sun)/e) : 0; return p;
    }
    /// Metres behind its ragged foot, below zero before it.
    double inside(Vec d, Vec sun, double radius) const { const Place p=at(d,sun,radius); return p.in+lobes(p.s)*p.morning; }
    /// How far the wall leans back at a share of its height.
    static double back(double h, double tall) { h=std::max(h,0.); return tall*(.10*h+.75*h*h*h*h); }
    /// How thick the ash is behind its foot, 0..1: full in the wall, a tenth of it stays in the morning behind.
    double thick(double in) const { return ramp(0,700,in)*(1-.93*ramp(.25*deep,deep,in))*(1-ramp(4*deep,14*deep,in)); }
    /// The same for the air round an eye so high over the ground.
    double share(Vec d, double high, Vec sun, double radius) const { if (!(tall>0)) return 0; const Place p=at(d,sun,radius); const double h=high/tall; return thick(p.in+lobes(p.s)*p.morning-back(h,tall))*(1-ramp(.75,1.05,h))*p.morning; }
    /// Seconds until its foot is at a place of a planet that turns once in `day` seconds under its star; below zero, down to a tenth of a day: it has passed so
    /// long ago. A place where the star never rises waits for ever.
    double wait(Vec d, Vec sun, double radius, double day) const {
        const double across=std::sqrt(std::max((1-d.y*d.y)*(1-sun.y*sun.y),0.)), c=across>1e-9 ? (std::sin(low)-d.y*sun.y)/across : 2; if (std::fabs(c)>=1) return 1e18;
        const double hour=std::atan2(d.x*-sun.z+d.z*sun.x,d.x*sun.x+d.z*sun.z), rise=std::sqrt(1-c*c)*across;      // hour: how far the place still has to turn before it faces the star, over zero in the morning
        double left=(hour-std::acos(c))/(2*kPi); left-=std::floor(left+.1);
        const double turn=left*2*kPi, k=std::cos(turn), q=std::sin(turn); const Vec then{sun.x*k-sun.z*q,sun.y,sun.z*k+sun.x*q}; const Place p=at(d,then,radius); return (left-lobes(p.s)*p.morning/(radius*rise*2*kPi))*day;
    }
};

} // namespace genesis::planet
