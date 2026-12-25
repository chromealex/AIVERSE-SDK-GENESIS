// What gives a rocket its first height and pace (src/Carrier.h): that wings bear what they carry, that the choice follows the load and the air, and that the ways end where they should.
#include "../src/Carrier.h"
#include <cstdio>
using namespace aiverse::genesis::carrier;
static int bad=0; static void want(bool ok, const char* what, double q=0) { if (!ok) { std::fprintf(stderr,"carrier: %s (%g)\n",what,q); ++bad; } }
int main() {
    const Air earth{9.81,1.225,101325,8430}, vihor{7.3,.961,80000,11414}; const Matter light{2.33e8,2700}, coal{5e9,1560}; const Load one{23000,17,1.3}, great{200000,40,3.5};
    // Ours carried twenty-three tonnes under one body of 230 t; a craft made for it alone is lighter, but not lighter than its load.
    const auto a=design(earth,light,one,11900,240); want(a.can,"the Earth finds wings"); want(a.mass>one.kg*1.4 && a.mass<one.kg*6,"what it weighs with its load",a.mass/one.kg); want(std::fabs(a.dry+a.fuel+one.kg-a.mass)<a.mass*1e-3,"parts add up",a.mass);
    const double rush=.5*earth.dense*std::exp(-11900/earth.scale)*240*240; want(a.area*rush*.85>=a.mass*9.81*.99,"its wings bear it up there",a.mass*9.81/(a.area*rush)); want(1/a.drag>8 && 1/a.drag<30,"lift over drag",1/a.drag); want(a.roll<3500 && a.leave>40 && a.leave<110,"it gets off the ground",a.leave);
    const auto b=design(earth,light,great,11900,240); want(b.can && b.mass>a.mass*4 && b.span>a.span*1.8,"more to carry, wider wings",b.span); const auto c=design(earth,coal,one,11900,240); want(c.can && c.dry<a.dry && c.slender>=a.slender,"a stronger stuff, lighter and slenderer",c.dry/a.dry);
    want(!design({9.81,.002,200,8430},light,one,11900,240).can,"nothing flies on wings where there is hardly air"); for (double q:a.times) want(q==0 || q>=1,"nothing that was tried is cheaper",q); want(design(earth,light,one,11900,240).cost==a.cost,"the same again");
    const auto d=design(vihor,coal,{36000,25,2},13696,256); want(d.can && d.legs>d.hull*.5+2,"the rocket hangs clear of the ground",d.legs); const auto w=climb(d,13696,256,.05); want(!w.way.empty() && std::fabs(w.at(w.ends).high-13696)<1 && std::fabs(w.at(w.ends).speed-256)<8 && std::fabs(w.at(w.ends).tilt-.05)<.03,"it comes to where it lets go",w.at(w.ends).speed);
    want(std::fabs(w.at(w.starts).along+d.roll)<5 && std::fabs(w.at(0).along)<5 && w.at(0).high==0,"it runs all of its field",w.at(0).along); double was=-1; for (double t=w.starts;t<=w.ends;t+=1) { const auto p=w.at(t); want(p.high>=was-1e-9,"it never sinks on its way up",t); was=p.high; }
    // Steam: force is mass times pull; half of the road is there to stop on.
    const auto s=sledge(5.68,.17,112000,294,3503); want(std::fabs(.5*s.pull*s.seconds*s.seconds-3503/2.)<1,"half of the road to gather pace",s.seconds); want(std::fabs(2*kPi/4*s.bore*s.bore*s.steam/s.push-1)<1e-9,"two pistons bear the push",s.bore); want(s.tanks>=4 && s.store>1e4 && s.store<1e6,"water that gives the steam",s.store); want(sledge(5.68,.5,112000,294,3503).push>s.push,"steeper is harder",s.push);
    if (!bad) std::puts("carrier: all is well");
    return bad!=0;
}
