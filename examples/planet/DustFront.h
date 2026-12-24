#pragma once
// A storm of dust as a body with a place on its planet: the cold air that runs along the ground and carries a wall of dust before it (on the Earth: haboob).
// Where it stands, how it moves, where its edge is and how deep inside a place lies. It knows nothing of drawing; examples/world/DustWall.h draws it with the
// same outline, kOutlineGlsl. docs/weather.md
#include "Weather.h"

namespace genesis::planet {

struct DustFront {
    Vec at{0,1,0}, way{0,0,1};      // its middle; where it goes there, along the ground
    double radius=6.371e6;          // of the planet, m
    double wide=2.2e5, deep=1.1e5;  // half of it across its way and along it, m
    double tall=2500;               // of the wall over the ground, m
    double speed=17;                // m/s, that of the wind which carries it
    double age=0, grown=0;          // seconds; 0..1, it rises from the ground and settles again
    bool on=false, ends=false;

    /// Walls of dust on the Earth are one to three kilometres high (Knippertz and Todd 2012, 10.1029/2011RG000362); the same push lifts them higher where things weigh less.
    static double tallOf(double gravity) { return std::clamp(2500*9.81/std::max(gravity,.5),900.,8000.); }
    /// From an eye over `eye` who looks along `look`, the foot of the wall stands `ahead` metres away and comes nearer.
    static DustFront before(Vec eye, Vec look, double ahead, double radius, double tall, double speed) {
        DustFront f; f.radius=radius; f.tall=tall; f.speed=speed; f.on=true; const double part=std::min(1.,radius/3.4e6); f.wide*=part; f.deep*=part;
        const Vec e=normalize(eye), to=normalize(look-e*dot(look,e)); const double a=(ahead+f.deep+bulge(0,f.wide,f.deep))/radius;
        f.at=normalize(e*std::cos(a)+to*std::sin(a)); f.way=normalize(e*std::sin(a)-to*std::cos(a)); return f;
    }
    void end() { ends=true; }
    /// It goes along a great circle. True: something changes.
    bool step(double dt) {
        if (!on) return false; age+=dt; grown=std::clamp(grown+(ends ? -dt/5 : dt/4),0.,1.); if (ends && grown<=0) { on=false; return true; }
        const double a=speed*dt/radius; const Vec from=at; at=normalize(from*std::cos(a)+way*std::sin(a)); way=normalize(way*std::cos(a)-from*std::sin(a)); return true;
    }
    Vec side() const { return cross(at,way); }

    // The edge bulges between narrow clefts, as cold air does that runs under warm (lobes and clefts, Simpson 1972).
    static double lobes(double s) { return 9000*std::sin(s/67000+.4)+5000*std::sin(s/23000+2.6)+2600*std::sin(s/38000+1.1)+2300*std::fabs(std::sin(s/11000+.6*std::sin(s/27000)))+800*std::fabs(std::sin(s/2700+.9*std::sin(s/7100))); }
    static double bulge(double s, double wide, double deep) { (void)wide; (void)deep; return lobes(s); }
    /// Metres inside the edge at the foot, below zero outside. x: across its way, y: along it, from the middle.
    static double inside(double x, double y, double wide, double deep) {
        const double u=x/wide, v=y/deep, k0=std::hypot(u,v), k1=std::hypot(u/wide,v/deep), s=std::atan2(u,v)*(wide+deep)*.5;
        return (k1>1e-12 ? k0*(1-k0)/k1 : deep)+lobes(s)*WeatherRules::ramp(-.5,.3,v);
    }
    static constexpr const char* kOutlineGlsl=R"(
float stormLobes(float s){ return 9000.*sin(s/67000.+.4)+5000.*sin(s/23000.+2.6)+2600.*sin(s/38000.+1.1)+2300.*abs(sin(s/11000.+.6*sin(s/27000.)))+800.*abs(sin(s/2700.+.9*sin(s/7100.))); }
float stormInside(vec2 p,vec2 half_){ vec2 u=p/half_, w=u/half_; float k0=length(u), k1=length(w), s=atan(u.x,u.y)*(half_.x+half_.y)*.5; return (k1>1e-12?k0*(1.-k0)/k1:half_.y)+stormLobes(s)*smoothstep(-.5,.3,u.y); }
)";
    /// The same for a place on the ground; far round the planet it is outside.
    double inside(Vec dir) const {
        const Vec d=normalize(dir); if (!on || dot(d,at)<.2) return -1e7; return inside(dot(d,side())*radius,dot(d,way)*radius,wide,deep);
    }
    /// How far the wall leans back at a share of its height: steep below, round at the top.
    static double back(double s, double tall) { s=std::max(s,0.); return tall*(.16*s+.95*s*s*s*s); }
    /// Share of its full dust round an eye so high over the ground, for the air one stands in: from the first metres behind the wall to full within a kilometre.
    double share(Vec dir, double high) const {
        if (!on) return 0; const double top=std::max(tall*grown,1.); return WeatherRules::ramp(0,1000,inside(dir)-back(high/top,tall))*(1-WeatherRules::ramp(.75,1.05,high/top))*grown;
    }
    /// What it leaves of the star's rays at a place outside: its shadow runs ahead of it when the star stands behind. sun: unit, to the star.
    double lit(Vec dir, double high, Vec sun) const {
        if (!on) return 1; const Vec d=normalize(dir); const double rise=dot(d,sun); if (rise<=.01) return 1;
        const Vec flat=sun-d*rise; double open=1; for (int i=1;i<=10;++i) { const double h=tall*grown*i/10, t=(h-high)/rise; if (t<=0) continue; open=std::min(open,1-WeatherRules::ramp(-200,500,inside(normalize(d+flat*(t/radius)))-back(i/10.,tall))); }
        return open;
    }
};

} // namespace genesis::planet
