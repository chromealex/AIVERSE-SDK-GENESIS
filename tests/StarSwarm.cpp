// A swarm of collectors round a star (src/StarSwarm.h): against numbers worked out by hand, and its growth in the systems of three peoples.
#include "../src/StarSwarm.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace aiverse::genesis::starswarm; namespace dmath=aiverse::genesis::dmath;
namespace { int bad=0; void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("BROKEN: %s\n",what.c_str()); } } bool near(double a, double b, double part) { return std::fabs(a-b)<=std::fabs(b)*part; } }

int main(int argc, char** argv) {
    const Sun sun;
    check(near(sun.flux(1),1361,.002),"the Sun gives 1361 W/m2 at the Earth"); check(near(sunOf(5772,1,1).watts,kSunW,1e-9),"sunOf of the Sun is the Sun");
    // A black plate with two faces at 1 au that keeps all as heat: 331 K. In a full shell only the outer face sheds: 394 K.
    Sheet plate; plate.dark=1; plate.sheds=1; plate.turns=0; plate.fades=0;
    check(near(orbitAt(sun,plate,1).kelvin,331.2,.005),"a black plate at the Earth has 331 K"); check(near(orbitAt(sun,plate,1,1).kelvin,393.9,.005),"in a full shell it has 394 K");
    // Light holds up 0.77 g/m2 against the pull of the Sun when it is swallowed, at any distance.
    plate.kgM2=.000768; check(near(orbitAt(sun,plate,1).push,1,.01) && near(orbitAt(sun,plate,.2).push,orbitAt(sun,plate,3).push,1e-9),"0.77 g/m2 hangs on the light");
    plate.kgM2=1; check(near(orbitAt(sun,plate,1).days,365.25,.002),"a heavy sheet at the Earth takes a year");
    for (double q:{.001,.2,.7}) check(near(coverOf(m2Of(q,.3),.3),q,1e-9),"cover and area agree");
    const Body moon{1.7374e6,1.62}; check(near(moon.mass(),7.35e22,.01),"the mass of the Moon"); check(near(moon.liftJkg(),2.82e6,.01),"2.8 MJ lift a kilogram off the Moon");

    struct People { const char* name; Sun sun; Sheet sheet; std::vector<Body> bodies; double homeW; };
    // Their systems as examples/site/alien/systems.json has them: moons that nobody lives on. Their own moon and the worlds they may move to are left alone.
    const double G=9.80665; const auto moonOf=[&](double km, double g, double farKm, double earths, bool icy=true) { return Body{km*1000,g*G,icy,earths*3.986004e14/(farKm*1000)/2}; };
    const People all[]{
        {"Vihor",sunOf(5600,.93,.96),sheetOf(Make::Mirror,45/12.,900),{moonOf(958,.0819,534800,210),moonOf(1040,.0889,1075000,210),moonOf(1180,.1009,1717000,210),moonOf(1138,.0973,2743000,210),moonOf(1162,.0994,6096000,210),moonOf(585,.05,229400,19),moonOf(703,.0601,332500,19),moonOf(515,.044,524700,19)},1.8e16},
        {"Aera",sunOf(4900,.81,.78),sheetOf(Make::Leaf,18/12.,420),{moonOf(669,.0572,461400,60),moonOf(663,.0567,781500,60),moonOf(642,.0549,1248000,60),moonOf(1141,.0976,1994000,60),moonOf(558,.0477,208400,14),moonOf(686,.0587,291700,14),moonOf(556,.0476,458200,14),moonOf(272,.0233,2078000,14)},1.5e16},
        {"Lethe",sunOf(5200,.85,.88),sheetOf(Make::Sail,12/12.,800),{moonOf(1277,.1092,466500,95),moonOf(884,.0756,735800,95),moonOf(995,.0851,1173000,95),moonOf(1014,.0867,1875000,95)},9.4e15}};
    const bool tell=argc>1 && !std::strcmp(argv[1],"--tell");
    for (const auto& p:all) {
        const Orbit o=bestOrbit(p.sun,p.sheet,.3); check(o.au>.01 && o.au<2 && o.holds,std::string(p.name)+": an orbit that bears the heat");
        check(o.paysBackDays<30,std::string(p.name)+": a thin sheet by the star soon gives back its work");
        if (tell) std::printf("%s: %.3g W, orbit %.3f au, %.0f K, %.0f W/m2, pays back in %.3f days, push %.2f, year %.1f days, usable %.4f\n",p.name,p.sun.watts,o.au,o.kelvin,o.wattsM2,o.paysBackDays,o.push,o.days,usable(p.bodies.back(),p.sheet));
        Swarm s; s.au=o.au; double was=0, spent=0; bool rises=true;
        for (int y=0;y<1500;++y) { grow(s,p.sun,p.sheet,p.bodies,{1,.02*p.homeW,y<20 ? 1e6 : 0,1e30,coverFor(p.sheet,.7)}); if (s.held!=Held::Done && s.cover<was*(1-1e-6)) rises=false; was=std::max(was,s.cover); check(s.spentJ>=spent,"work only adds up"); spent=s.spentJ;
            if (tell && (y+1)%(y<300 ? 25 : 300)==0) { const auto l=homeLight(p.sheet,s); std::printf("  %4d: cover %.3g, %.3g W, machines %.2g kg, %.0f K, %s, home sees %.2f\n",y+1,s.cover,s.powerW,s.machinesKg,s.kelvin,kHeldNames[int(s.held)],l.sees); } }
        double dug=0, mass=0; for (std::size_t i=0;i<s.dug.size();++i) { dug+=s.dug[i]; mass+=p.bodies[i].mass(); check(s.dug[i]<=p.bodies[i].mass(),"no more is dug than there is"); }
        check(dug>=s.m2*p.sheet.kgM2 && s.spentJ>=s.m2*p.sheet.kgM2*p.sheet.makeJkg,"a sheet costs its matter and its work"); check(s.powerW<p.sun.watts*s.cover,"it gives less than it takes"); check(rises,std::string(p.name)+": it grows while nothing stops it");
        check(s.cover<=coverFor(p.sheet,.7)*1.001,"it stops where it was told to"); check(homeLight(p.sheet,s).sees>=.699,"the home keeps its share of the light");
        Swarm t; t.au=o.au; grow(t,p.sun,p.sheet,p.bodies,{5,0,1e6,1e30}); check(t.m2==0 && t.held!=Held::Done,"without power nothing is made");
        Swarm w; w.au=o.au; for (int y=0;y<400;++y) grow(w,p.sun,p.sheet,p.bodies,{1,.02*p.homeW,1e6,1e17}); check(near(w.powerW,1e17,.05) && w.held==Held::Done,std::string(p.name)+": it stops at the power that was asked for");
        const Look k=swarmLook(p.sun,p.sheet,s,7); check(!k.bands.empty() && k.visible<1 && k.heatW<p.sun.watts,"there is something to draw");
        for (double c:{1e-4,.01,.05,.29,.6,.95}) { Swarm q; q.au=o.au; q.cover=c; q.m2=m2Of(c,o.au); double depth=0; const Look m=swarmLook(p.sun,p.sheet,q,7); for (const auto& b:m.bands) depth+=dmath::sin(b.wide)*b.cover*b.built; check(near(1-dmath::exp(-depth),c,.02) && m.bands.size()<=40,std::string(p.name)+": the bands stop as much light as the swarm, "+std::to_string(c)); }
    }
    // Full: in the dark behind it a planet can have only the heat.
    Swarm full; full.cover=1; check(homeLight(all[0].sheet,full).sees==0 && homeLight(all[0].sheet,full).warmK>20,"a whole sphere takes the day away and still heats the planet");
    Swarm none; grow(none,sun,all[0].sheet,all[0].bodies,{}); check(none.held==Held::Hot,"no orbit, no swarm");
    if (!bad) std::puts("star swarm: ok");
    return bad ? 1 : 0;
}
