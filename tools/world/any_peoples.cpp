// Peoples nobody has chosen: planets by lot, and on each the one its first visitor would meet (src/Upright.h for one in three, src/Minds.h for the others), as rows for tools/world/later_any.cpp.
//   c++ -std=c++20 -O2 tools/world/any_peoples.cpp -o any_peoples && ./any_peoples COUNT [SEED] > peoples.tsv
#include "../../src/Bestiary.h"
#include "../../src/Kinfolk.h"
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis;
int main(int c, char** v) {
    const int want=c>1 ? std::atoi(v[1]) : 40; const std::uint64_t first=c>2 ? std::strtoull(v[2],nullptr,10) : 1; int got=0, none=0;
    for (std::uint64_t n=first*1000;got<want && n<first*1000+900;++n) {
        creature::Dice d(n*0x9e3779b97f4a7c15ull); bestiary::Input in; in.seed=n; in.who="any"; in.strange=true; in.upright=true; auto& e=in.planet.env; const double g=.25*std::pow(10.,d.in(0,1)), atm=d.luck(.1) ? d.in(6,25) : .4*std::pow(10.,d.in(0,1)), T=d.in(-4,36), sea=d.in(.08,.95), o2=d.in(.12,.33);      // what a surface with liquid water and beasts can be: wide on purpose
        in.starK=d.in(3000,7200); in.ageGyr=5; e.gravity_mg=std::llround(1000*g); e.pressure_Pa=std::llround(101325*atm); e.oxygen_permille=std::llround(1000*std::min(o2,.9/atm+.02)); e.temperature_C=std::llround(T); e.ocean_permille=std::llround(1000*sea); const double rain=1425*sea*std::exp(.045*(std::clamp(T,-10.,32.)-15)); e.rain_mm=std::llround(rain); in.airKg=1.22*atm*288/(273+T);
        const auto seed=own::seed(in.seed,in.who); creature::Dice whose(seed^0x71d5ull); const bool like=whose.luck(.36); kindred::Traits t; double kg, high, lng, wide; const char *home="land", *gait="legs"; int legs=2, minds_=1; bool eyes=true, crust=false, climbs=false;
        if (like) { const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); if (!u.present) { ++none; continue; } t=kinfolk::traits(in,u); kg=u.massKg; high=u.heightM; lng=.18*high*u.girth; wide=.27*high*u.girth; climbs=u.life.climb>.55 || u.wings>0; if (u.wings>0) gait="wing"; }
        else { const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,bestiary::forebears(bestiary::make(in))); if (!m.present || m.home==minds::Home::ice || m.home==minds::Home::clouds) { ++none; continue; } t=kinfolk::traits(in,m); const bool pack=m.wits==minds::Wits::pack; kg=pack ? m.unitKg : m.massKg; minds_=pack ? std::max(1,m.swarm) : 1; high=m.heightM; lng=std::max(m.length*high,.2*high); wide=std::max(m.wide*high,kg/(400*lng*high)); eyes=m.eyes>0; crust=m.rock>0; legs=m.legs*2;
            const auto& w=m.ways; home=m.home==minds::Home::seabed ? "seabed" : m.home==minds::Home::air ? "air" : m.home==minds::Home::shore ? "shore" : "land"; gait=m.still ? "rooted" : m.home==minds::Home::air || w.bag>.99 ? "float" : w.wing>.99 ? "wing" : w.crawl>.99 ? "crawl" : "legs"; climbs=w.wing>.99 || w.bag>.99 || m.suckers || (w.hard>.99 && kg*g<200) || w.swarm>.99; }
        std::printf("p%llu\t%.2f\t%.1f\t%.3f\t%.0f\t%.2f\t%.2f\t%.3f\t%.0f\t%.0f\t%s\t%s\t%d\t%.2f\t%.2f\t%d\t%d\t%d\t%d\t%d\t%s\n",(unsigned long long)n,high,kg,g,T,sea,atm,double(e.oxygen_permille)/1000,in.starK,rain,home,gait,legs,lng,wide,minds_,int(eyes),int(crust),int(climbs),std::max(2,t.band),like ? "upright" : t.forebear.c_str()); std::fflush(stdout); ++got; }
    std::fprintf(stderr,"%d peoples, %d planets with nobody\n",got,none); return 0;
}
