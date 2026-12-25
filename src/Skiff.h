#pragma once
// The craft that people fly in the air of their own town, for one to three of them or for loads: every way to stay up is tried at every size and speed, the mass
// of each is counted until it closes, and the cheapest stays. No engine, no renderer, no chance. docs/spaceflight.md.
//
//   const auto c=skiff::design({g, rho}, {folkKg, watts, living}, {seats, cargo, span});      // c.can, c.span, c.high, c.mass, c.rivals
//
// Units: kg, m, s, W, J. The thrust of discs and of beating wings is that of an ideal disc of air with a loss beside it. Numbers of machines are assumed and named.
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::skiff {
inline constexpr double kPi=3.14159265358979323846;
enum class Lift { Discs, Wings, Bag };                                  // air blown down through rings; two pairs of skins that beat; a bag of hydrogen that carries it
inline constexpr std::array<const char*,3> kLifts{"discs","wings","bag"};
struct Air { double gravity=9.81, dense=1.2, molar=.029; };             // of the place; molar: kg/mol
struct Folk { double kg=65, tall=1.7, watts=3000; bool living=false; }; // watts: all that their people spends, over its heads; living: its craft are grown, with flesh for engines and fat for fuel
struct Task { int seats=3; double cargo=0, way=8000, span=14, hang=120, wash=14, trips=4000; };      // way: m; span: of the berth; hang: s in one place at both ends; wash: m/s of wind that those on the berth stand under; trips: in a year
struct Craft {
    bool can=false; const char* why=""; Lift lift=Lift::Discs; int count=0; double wide=0, span=0, high=0, length=0;      // count, wide: rings, or wings, and how wide each is, or how long; high, length: of all of it, m
    double empty=0, mass=0, store=0, power=0, wash=0, speed=0, trip=0;  // kg without and with its load; kg of cells or fat; W in one place; m/s of wind under it; m/s; J of one trip with its share of the craft
};
struct Design : Craft { struct Rival { bool can=false; double times=0; const char* why=""; }; std::array<Rival,3> rivals; };

/// One layout, its mass closed on itself.
inline Craft weigh(const Air& a, const Folk& f, const Task& t, Lift lift, int count, double wide, double speed) {
    Craft c; c.lift=lift; c.count=count; c.wide=wide; c.speed=speed; const double load=t.seats*f.kg+t.cargo; const double motor=f.living ? 250 : 2500, store=f.living ? 3.9e7*.22 : 7e5, skin=f.living ? 1.2 : 2;      // W/kg of flesh at work and of a motor with its drive; J/kg that come out; kg/m2 of a hull
    const double cabin=std::max(1.,f.tall*(t.seats>1 ? .62 : .5))*1.25, bay=std::cbrt(t.cargo/600/2.2), body=std::max(cabin,bay*1.1), length=std::max(f.tall*(1.35+.45*(t.seats-1)),bay*2.4); const double hull=skin*kPi*body*length*1.35*(1+.15*std::cbrt(t.cargo/1000));
    double disc=0, glide=5, loss=.72; if (lift==Lift::Discs) { disc=count*kPi*wide*wide/4; c.span=count==2 ? body+2*wide*1.12 : std::max(body+2*wide*1.12,wide*1.12*(count/2)); glide=4.5; } else if (lift==Lift::Wings) { c.span=body+2*wide; disc=kPi*c.span*c.span/4*.62; glide=8; loss=.5; }
    double m=load*2; for (int i=0;i<80;++i) {
        const double W=m*a.gravity; double lifter=0, still=0, fly=0;
        if (lift==Lift::Bag) { const double net=a.dense*(1-.002016/a.molar); const double V=m/net, r=std::cbrt(V*3/(4*kPi)/2.2); c.span=2*r; c.length=4.4*r; c.high=2*r+body; const double face=kPi*r*r; fly=.5*a.dense*speed*speed*face*.05*speed/.7; still=.5*a.dense*36*4.4*r*r*2*.5*6/.7*.2; lifter=.18*4*kPi*r*r*1.7; }      // held against a wind of 6 m/s
        else { still=W*std::sqrt(W/(2*a.dense*disc))/loss; fly=std::max(W*speed/glide/.7,still*.25)+.5*a.dense*speed*speed*speed*body*body*.12; lifter=lift==Lift::Discs ? 3.2*disc : (f.living ? 1.1 : 2.6)*disc*.45; c.wash=2*std::sqrt(W/(2*a.dense*disc)); }
        const double peak=std::max(still*1.35,fly), used=still*t.hang+fly*t.way/speed, tank=used*1.6/store; const double now=load+hull+lifter+peak/motor+tank; c.empty=now-load; c.store=tank; c.power=still;
        if (!(now<1e6)) { c.why="it cannot carry its own engines"; return c; } if (std::fabs(now-m)<1e-3*m) { m=now; break; } m=.5*(m+now);
    }
    c.mass=m; if (lift!=Lift::Bag) { c.length=std::max(length*1.25,lift==Lift::Discs ? wide*1.12*(count/2) : 0); c.high=body*1.25+(lift==Lift::Discs ? wide*.12 : 0); }
    if (c.span>t.span) { c.why="wider than the berth"; return c; } if (c.wash>t.wash) { c.why="its wind throws people off the berth"; return c; }
    const double seconds=t.hang+t.way/speed, used=(c.power*t.hang+std::max(0.,c.store*store/1.6-c.power*t.hang))/(f.living ? .22 : .8); const double kilo=f.living ? 3e7+1.5e-4*f.watts*3.15576e7 : 2.5e8+3e-3*f.watts*3.15576e7;      // J of a kilogram of craft, with the work in it
    c.trip=used+c.empty*kilo/(15*t.trips)+seconds*f.watts*std::max(1,t.seats); c.can=true; return c;
}

inline Design design(const Air& a, const Folk& f, const Task& t) {
    Design best; std::array<Craft,3> each; best.trip=1e300; for (int l=0;l<3;++l) { Craft& o=each[std::size_t(l)]; o.trip=1e300; double least=1e300;
        for (int n:{2,4,6}) { if (l && n>(l==1 ? 4 : 2)) continue; for (int i=0;i<(l==2 ? 1 : 24);++i) for (int k=0;k<16;++k) { const double wide=t.span*(.06+.018*i), speed=9*std::pow(1.15,k); if (l==1 && speed>45) continue; const auto c=weigh(a,f,t,Lift(l),n,wide,speed);
            if (c.can ? c.trip<o.trip : !o.can) { const double off=c.can ? 0 : std::max(c.span/t.span,c.wash/t.wash); if (c.can) o=c; else if (off<least) { least=off; o=c; o.trip=1e300; } } } }
        if (o.can && o.trip<best.trip) static_cast<Craft&>(best)=o; }
    if (!best.can) { static_cast<Craft&>(best)=each[0]; } for (std::size_t l=0;l<3;++l) best.rivals[l]={each[l].can,each[l].can && best.can ? each[l].trip/best.trip : 0,each[l].why}; return best;
}
} // namespace aiverse::genesis::skiff
