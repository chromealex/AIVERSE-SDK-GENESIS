// What planets are made of (src/Lithos.h) against rock that was measured, and what follows from it for the land, the ores and the walls (docs/lithos.md).
// Only the Earth and the oxygen, sodium and potassium of Mars and the Moon were used to set the model; whatever else is asked here it did not know.
#include "../src/LithosStuff.h"
#include <cstdio>
#include <vector>
using namespace aiverse::genesis; using namespace aiverse::genesis::lithos;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s\n",what); } };
    const auto body=[](double mass, double radius, double flux, double heat, double age) { Body b; b.massEarth=mass; b.radiusEarth=radius; b.flux=flux; b.heat=heat; b.ageGyr=age; b.rainMm=b.seaShare=b.oxygenPa=b.carbonPa=b.airPa=0; b.liquidWater=false; return b; };
    Body red=body(.1074,.532,.431,.38,4.5); red.warmC=-60; red.airPa=636; red.carbonPa=600; red.seaShare=.01; Body hot=body(.815,.9499,1.911,.9,.5); hot.warmC=464; hot.airPa=9.2e6; hot.carbonPa=8.9e6;
    const auto earth=planet({},{}), mars=planet({},red), venus=planet({},hot), moon=planet({},body(.0123,.2727,1,.165,4.4)), mercury=planet({},body(.0553,.3829,6.67,.38,4));
    // Measured, % of weight. 0: not compared. off: how far each may be, in shares of the measured or in points of a hundred, whichever is larger.
    struct Case { const char* name; const Rock& of; Rock seen; double off, points; }; const auto rock=[](double si, double ti, double al, double fe, double mg, double ca, double na, double k, double p) { Rock r{}; r[Si]=si; r[Ti]=ti; r[Al]=al; r[Fe]=fe; r[Mg]=mg; r[Ca]=ca; r[Na]=na; r[K]=k; r[P]=p; return r; };
    const std::vector<Case> all{
        {"Earth, mantle",earth.mantle,rock(45,.20,4.45,8.05,37.8,3.55,.36,.029,.021),.35,2.5},             // McDonough, Sun 1995
        {"Earth, sea floor",earth.basalt,rock(50.5,1.68,14.7,10.4,7.6,11.4,2.8,0,.18),.25,3},               // Gale et al. 2013
        {"Earth, upper crust",earth.granite,rock(66.6,.64,15.4,5.0,2.5,3.6,3.3,2.8,.15),.40,3},             // Rudnick, Gao 2003
        {"Mars, mantle",mars.mantle,rock(45.5,.17,3.59,14.7,31.0,2.88,.59,.043,.17),.30,4.2},               // Yoshizaki, McDonough 2020
        {"Mars, crust",mars.crust,rock(49.3,.98,10.5,18.2,9.06,6.92,2.97,.45,.90),1.0,5},                   // Taylor, McLennan 2009
        {"Venus, Venera 14",venus.crust,rock(48.7,1.25,17.9,9.0,8.1,10.3,0,.2,0),.50,8.5},                  // Surkov et al. 1984
        {"Moon, highlands",moon.crust,rock(45,0,28,4.5,5.5,16.5,.35,0,0),.55,3.6}};                          // Korotev et al. 2003
    for (const auto& c:all) { std::printf("%-20s",c.name); for (int i=0;i<kOxides;++i) if (c.seen[std::size_t(i)]>0) { const double a=c.of[std::size_t(i)], b=c.seen[std::size_t(i)]; const bool ok=std::fabs(a-b)<=std::max(c.off*b,b>1 ? c.points : 0.); std::printf(" %s %.3g/%.3g%s",kNames[std::size_t(i)],a,b,ok ? "" : "!"); need(ok,c.name); } std::puts(""); }
    std::printf("core: Earth %.3f, Mars %.3f, Venus %.3f, Moon %.3f, Mercury %.3f\n",earth.core,mars.core,venus.core,moon.core,mercury.core);
    need(std::fabs(earth.core-.325)<.02 && mars.core>.14 && mars.core<.26 && std::fabs(venus.core-.31)<.05 && moon.core<.03 && std::fabs(mercury.core-.70)<.05,"cores"); need(moon.lostIron && !moon.lostRock && mercury.lostRock && !mercury.lostIron && !earth.lostIron && !earth.lostRock && !mars.lostIron && !venus.lostIron,"what was lost in great blows");
    need(std::string(named(earth.basalt))!="granite" && std::string(named(earth.granite))=="granite" && std::string(named(mars.crust))=="basalt" && std::string(named(moon.crust))=="anorthosite","names of rocks");
    // Stars: more iron makes a larger core, old stars rich in magnesium a smaller one.
    Body unknown; unknown.radiusEarth=0; Star rich, old; rich.metals=.3; old.metals=-.8; const auto a=planet(rich,unknown), b=planet({},unknown), c=planet(old,unknown); std::printf("core by the star alone: %.3f, %.3f, %.3f\n",a.core,b.core,c.core); need(a.core>=b.core && b.core>c.core+.02,"the star shows in its planets"); need(std::fabs(b.core-.325)<.05,"the Sun alone tells of the Earth's core");
    { Body puffed; puffed.radiusEarth=1.6; need(std::fabs(planet({},puffed).core-b.core)<1e-12,"a density of water says nothing about rock"); }
    // Planets nobody has measured differ from one another, and the same seed gives the same.
    { double least=1, most=0, mean=0; for (std::uint64_t i=1;i<=200;++i) { Body u; u.radiusEarth=0; const auto p=planet(starOf(i),born(u,i)), q=planet(starOf(i),born(u,i)); need(p.crust==q.crust,"same seed, same planet"); least=std::min(least,p.oxidised); most=std::max(most,p.oxidised); mean+=p.oxidised/200; double sum=0; for (int e=0;e<kElements;++e) sum+=p.crust[std::size_t(e)]*(e<kOxides ? 1 : 1e-4); need(std::fabs(sum-100)<.01,"a crust adds up"); } std::printf("two hundred by lot: iron oxide in the rock %.3f to %.3f, mean %.3f\n",least,most,mean); need(least<.045 && most>.15 && mean>.07 && mean<.12,"spread of the unmeasured"); }
    // Weighed by what it gives: soil and walls.
    using fabric::Kind; const auto at=[](const Walls& w, Kind k) { return w[std::size_t(k)]; }; const auto we=walls(earth), wm=walls(mars), wl=walls(moon), wv=walls(venus);
    for (const auto& w:we) need(w.there && w.clear && std::fabs(w.press-1)<1e-9 && std::fabs(w.dense-1)<1e-9 && std::fabs(w.heat-1)<1e-9 && std::fabs(w.hours-1)<1e-9,"the Earth is the measure");
    need(!at(wl,Kind::Fired).there && !at(wl,Kind::Concrete).there && at(wl,Kind::Cast).there && at(wl,Kind::Ashlar).there,"the Moon has stone and no clay or lime"); need(!at(wv,Kind::Concrete).there && !at(wm,Kind::Concrete).there && at(wm,Kind::Adobe).there && at(wm,Kind::Gypsum).there,"Mars has a little clay and gypsum, no limestone"); need(!at(wm,Kind::Glass).clear && at(wm,Kind::Glass).why[0],"no clear glass out of basalt"); need(at(wm,Kind::Ashlar).press>1.1 && at(wm,Kind::Ashlar).dense>1.03,"basalt is stronger and heavier than the mixed crust of the Earth");
    need(flowsK(earth.granite)>flowsK(earth.basalt)+80,"granite melts are stiffer"); { Rock w{}; w[Si]=74; w[Na]=13; w[Ca]=10.5; w[Al]=1.3; need(std::fabs(flowsK(w)-1450)<120,"window glass"); Rock q{}; q[Si]=100; need(flowsK(q)>2400,"quartz glass"); }
    { using metals::Metal; metals::World e, m; auto r=e; r.rich=lithos::rich(earth); const auto x=metals::lode(e), y=metals::lode(r); need(std::fabs(x[0].crust/y[0].crust-1)<.05 && std::fabs(x[std::size_t(Metal::Aluminium)].crust/y[std::size_t(Metal::Aluminium)].crust-1)<1e-9,"ores of the Earth stay"); m.rich=lithos::rich(mars); need(metals::lode(m)[0].crust>1.8*y[0].crust,"Mars is rich in iron"); }
    // The colour of the land.
    const auto ground=[](const Planet& p, bool air, bool water) { mineral::Input in; in.liquidWater=water; in.plants=water; if (!water) { in.oxygenPermille=0; in.rainMm=0; in.oceanPermille=air ? 10 : 0; in.temperatureC=-60; in.pressurePa=air ? 636 : 0; } tint(p,in); return mineral::ground(in); };
    const auto here=ground(earth,true,true), there=ground(mars,true,false), up=ground(moon,false,false), near=ground(mercury,false,false); mineral::Input plain; need(here.soilR==mineral::ground(plain).soilR && here.rockR==mineral::ground(plain).rockR,"the ground of the Earth stays as it was");
    std::printf("light given back: Earth %lld, Mars %lld, Moon %lld, Mercury %lld of a thousand\n",(long long)here.albedoPermille,(long long)there.albedoPermille,(long long)up.albedoPermille,(long long)near.albedoPermille);
    need(there.soilR[0]>2*there.soilR[2],"Mars is red"); need(up.albedoPermille>120 && up.albedoPermille<260 && up.soilR[0]<1.35*up.soilR[2],"the highlands of the Moon are grey and light"); need(near.albedoPermille>60 && near.albedoPermille<up.albedoPermille,"Mercury is darker than they are");
    std::puts(bad ? "lithos: FAILED" : "lithos: ok"); return bad ? 1 : 0;
}
