// Those who live in the dark of an open sea (src/DarkTown.h): what falls from above and what a spring gives, and that they build of other things than in the light.
#include "DarkTown.h"
#include "ReefTown.h"
#include <cstdio>
using namespace aiverse::genesis; using namespace aiverse::genesis::city;
namespace { int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g %g\n",what,a,b); } } }
int main() {
    Body b; b.home=Body::seabed; b.heightM=2; b.kg=340; b.warmC=10; Folk f; check(folk(b,f),"nobody"); DarkPlace at; at.snowG=1; const auto thin=darkFood(f,at); at.snowG=4; const auto thick=darkFood(f,at); check(thick.snow>2*thin.snow && thin.km2>.5,"what falls",thin.snow,thick.snow); at.snowG=.05; check(darkFood(f,at).snow<20,"lives on nothing",darkFood(f,at).snow);
    // Springs as those under ice have them, and a heavy body eats for many.
    at.springs=1; const auto fed=darkFood(f,at); minds::UnderIce sea; sea.waterKm=3; sea.heatWm2=.087; check(fed.spring==minds::ventLiving({},sea,1,b.kg,true).town && fed.spring>50 && fed.spring<5000,"a spring",fed.spring); auto big=b; big.kg=2000; Folk g; folk(big,g); check(darkFood(g,at).spring<.5*fed.spring,"heavy ones",darkFood(g,at).spring,fed.spring); at.waterC=30; check(darkFood(f,at).spring<fed.spring,"warm ones eat more",darkFood(f,at).spring,fed.spring);
    // Eight hundred metres down: no more than are fed, of glass away from the springs and of their stone beside them.
    const auto floor=ground(300,3,[](double x, double y) { return -800+.01*(x+y); },[](double x, double y) { return 800-.01*(x+y); }); Sea s=city::sea(b); s.light=0; s.windM=s.meanM=1; s.foodG=0; s.current=.03; s.most=200; SeaChem c; c.waterC=10; c.deep=true;
    for (const bool spring:{false,true}) { c.spring=spring; s.stuffs=seaStuffs(c,{2,3,true}); const auto o=reefs(floor,f,s,200,10,{200}); const auto& p=o.plans[0]; double all=0, own=0; for (std::size_t i=0;i<p.storeys.size();++i) { all+=p.storeys[i]; own+=p.made[i]==std::uint8_t(spring ? SeaMade::Spring : SeaMade::Glass) ? p.storeys[i] : 0; check(p.made[i]!=std::uint8_t(SeaMade::Weed) || !p.storeys[i],"weeds in the dark"); } check(p.people<=200 && p.people>100,"heads",p.people); check(own>.8*all,spring ? "not of the spring's stone" : "not of glass",own,all); std::printf("%s: %d heads, %d buildings\n",spring ? "spring" : "snow",p.people,p.wholes); }
    if (bad) return 1; std::puts("ok"); return 0;
}
