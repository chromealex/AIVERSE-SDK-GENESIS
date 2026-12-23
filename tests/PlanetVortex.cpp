// Tornadoes, hurricanes and lightning on PHYSIS of the engine (examples/world/Vortex.h, Thunder.h): the path, the strength, the wind, what flies, where it strikes.
#include "world/Thunder.h"
#include <cstdio>
#include <cstdlib>
using namespace genesis; using world::Vortex; using world::Thunder;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::fprintf(stderr,"%s: %g\n",what,value); std::exit(1); } }
int main() {
    // The hurricane: calm in the middle, the shape of Holland outside, against the clock on a northern map.
    const double eye=22000; check(world::vortex::hurricane(0,0,eye,true).speed()<1,"calm");
    const auto gale=[&](double r) { return world::vortex::hurricane(r,0,eye,true).speed(); }; check(gale(27500)>58 && gale(27500)<62,"under the wall",gale(27500)); check(gale(7e5)==0,"nothing far away",gale(7e5));
    for (double r:{40000.,60000.,100000.,200000.,400000.}) { const double a=gale(r)/gale(27500), b=std::pow(r/27500,-.62); check(std::fabs(a/b-1)<.05,"shape of a hurricane",a/b); }
    check(world::vortex::hurricane(4e4,0,eye,true).south<-20 && world::vortex::hurricane(4e4,0,eye,false).south>20,"way round");
    // A tornado on land: down in 14 s, wanders within its bounds, tears things up, draws up when told.
    Vortex v; v.begin(300,-1500,70,900,true,77,nullptr); v.step(1); check(v.on() && v.grown()<.2,"comes down slowly",v.grown());
    double far=0; std::size_t most=0; double high=0; for (int i=0;i<60*30;++i) { check(v.step(1/30.),"lives"); far=std::max(far,std::max(std::fabs(v.east()-300),std::fabs(v.south()+1500))); const auto p=v.pieces(); most=std::max(most,p.size()); for (const auto& q:p) high=std::max(high,q.up); }
    check(v.grown()>.99 && !v.waterspout(),"grown",v.grown()); check(far>60 && far<=425,"wanders",far); check(most>8 && most<=Vortex::kPieces && high>30,"pieces in the air",high);
    const double w=v.wind(v.east()+70,10,v.south()).speed(); check(w>55 && w<85,"wind at the wall",w); check(v.wind(v.east()+1500,2,v.south()).speed()<8,"wind far off",v.wind(v.east()+1500,2,v.south()).speed());
    v.end(); int left=0; while (v.step(1/30.) && ++left<30*30) {} check(!v.on() && left>12*30 && left<16*30,"draws up",left/30.);
    // The same seed goes the same way, however the frames fall.
    Vortex a, b; a.begin(0,0,70,900,true,5,nullptr); b.begin(0,0,70,900,true,5,nullptr); for (int i=0;i<300;++i) a.step(.1); for (int i=0;i<600;++i) b.step(.05); check(std::fabs(a.east()-b.east())<1 && std::fabs(a.south()-b.south())<1,"same way",a.east()-b.east());
    // Over the sea it is a waterspout; one from land that runs into the sea dies.
    const auto sea=[](double, double) { return true; }; a.begin(0,0,26,900,true,5,sea); for (int i=0;i<600;++i) a.step(.05); check(a.waterspout() && a.grown()>.95,"waterspout",a.grown());
    bool wet=false; b.begin(0,0,70,900,true,5,[&](double, double) { return wet; }); for (int i=0;i<600;++i) b.step(.05); wet=true; int n=0; while (b.step(.05) && ++n<1000) {} check(n>150 && n<400,"dies over water, s",n/20.);
    // Lightning: none without a storm; under a full one several a minute, of three kinds, the same however the frames fall; what is seen hangs together and reaches the ground.
    Thunder c, d; Thunder::Strike q, r; check(!c.step(60,.1,900,2,7,q),"no storm"); int kinds[3]={}, hits=0; double nearest=1e9, furthest=0;
    for (int i=0;i<20*60*30;++i) if (c.step(1/30.,1,900,2,7,q)) {
        ++hits; ++kinds[q.along ? 2 : q.seen ? 0 : 1]; nearest=std::min(nearest,q.heard); furthest=std::max(furthest,q.heard); check(q.power>=.5 && q.power<=2 && q.flashes>=1 && q.flashes<=5,"a stroke",q.power); check(q.seen==(q.count>33) && q.count<=Thunder::kPoints,"points",q.count);
        double low=1e9, high=0; for (int k=0;k<q.count;++k) { const auto& p=q.points[std::size_t(k)]; if (p.bright<=0) continue; low=std::min(low,p.up); high=std::max(high,p.up); }
        if (q.seen && !q.along) check(low<=0 && high>850 && high<=1300,"from the cloud to the ground",high); if (q.along) check(low>=400 && high<900,"under the lid",low);
    }
    check(hits>110 && hits<210,"strokes in twenty minutes",hits); check(kinds[0]>hits/8 && kinds[1]>hits/3 && kinds[2]>hits/8,"three kinds",kinds[0]); check(nearest<2500 && furthest>5000 && furthest<20000,"how far",furthest);
    Thunder e; int same=0; for (int i=0;i<1200;++i) same+=d.step(.05,1,900,2,7,q); for (int i=0;i<600;++i) same-=e.step(.1,1,900,2,7,r); check(std::abs(same)<=1 && q.east==r.east && q.points[9].up==r.points[9].up,"the same strokes",same);
    const auto s=Thunder::put(300,-2500,900,2,false,12); check(s.east==300 && s.south==-2500 && s.seen && s.count>50,"put",s.east);
    std::puts("vortex: tornado, hurricane and lightning go by PHYSIS");
}
