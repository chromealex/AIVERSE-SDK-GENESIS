// How a people lives its life (src/Lives.h, docs/lives.md): the same planet gives the same life, every number stays within what a body can bear, and each cause works the way it should.
#include "../src/Lives.h"
#include <cstdio>
using namespace aiverse::genesis;
using lives::Place;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { std::printf("FAIL %s %.3f %.3f\n",what,a,b); ++bad; } }
static biome::Planet planet(double au, double tilt, double warm) { biome::Planet p; p.env.gravity_mg=950; p.env.pressure_Pa=101325; p.env.oxygen_permille=210; p.env.temperature_C=warm; p.env.light_permille=1000; p.env.red_permille=500; p.env.ocean_permille=600; p.env.rain_mm=900; p.env.carbon_ppm=420; p.env.locked=0; p.orbitMilliAU=au*1000; p.tiltTenths=tilt*10; p.eccentricityPermille=20; p.dayHours=24; return p; }

int main() {
    int moved=0, long_=0, slept=0, sexes=0; double calm=0, steep=0;
    for (int i=0;i<48;++i) {
        const double tilt=i%4*20+5, au=1+i%3*.5, star=5772*std::pow(au*au,1/(3.5*1.9)); const auto p=planet(au,tilt,4+i%5*5); lives::Grown g; g.massKg=30+i%7*25; g.shore=i%5==0; g.place=i%6==5 ? Place::air : Place::ground;
        const auto map=biome::atlas(p); const auto a=lives::look(p,map,std::uint64_t(i)*7919+1,star,1.2,g), b=lives::look(p,map,std::uint64_t(i)*7919+1,star,1.2,g); const auto& w=a.winter;
        check(a.why.size()==b.why.size() && a.ratio==b.ratio && a.stages.size()==b.stages.size() && w.days==b.winter.days,"the same twice",i);
        check(!a.stages.empty() && a.stages.size()<=3,"one to three bodies",i,double(a.stages.size())); if (a.stages.empty()) continue;
        for (std::size_t k=0;k<a.stages.size();++k) { const auto& s=a.stages[k]; check(s.toKg>s.fromKg && s.years>0,"a stage grows",i,double(k)); if (k) check(s.place!=a.stages[k-1].place,"a new body for a new place",i,double(k)); }
        check(a.stages.back().place==g.place,"it ends where the grown live",i); check(a.twoBodies()==(a.stages.size()>1),"two bodies are told of",i); check(a.grownYears<a.spanYears,"they grow up before they die",i,a.grownYears);
        check(w.days>=0 && w.days<w.yearDays,"a winter is shorter than its year",i,w.days); check(w.fat>=0 && w.fat<=.45,"fat a body can carry",i,w.fat); check(!w.sleep || (w.sleepKg<w.storeKg && w.days>60),"sleep is cheaper than waking",i,w.sleepKg); check(!(w.sleep && w.leaves),"asleep or away",i);
        check(a.ratio>.05 && a.ratio<20,"the weight of the sexes",i,a.ratio); for (const auto& r:a.ranks) check(r.massKg>3 && r.massKg<g.massKg*40,"the weight of a rank",i,r.massKg); for (const auto& r:a.why) check(!r.what.empty() && !r.why.empty(),"every trait has its cause",i);
        moved+=a.twoBodies(); long_+=w.days>300; slept+=w.sleep || w.turns || w.leaves; sexes+=a.ratio>1.8 || a.ratio<1/1.8; if (tilt<10) calm+=w.days; if (tilt>60) steep+=w.days;
    }
    check(steep>calm,"a tilted planet has longer winters",steep,calm);
    std::printf("48 peoples: %d with two bodies, %d with a winter over 300 days, %d who sleep or leave, %d with unlike sexes; winters at 5 degrees %.0f, at 65 %.0f days\n",moved,long_,slept,sexes,calm/12,steep/12);
    return bad ? 1 : 0;
}
