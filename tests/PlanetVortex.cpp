// Tornadoes and hurricanes on PHYSIS of the engine (examples/world/Vortex.h): the path, the strength, the wind, what flies.
#include "world/Vortex.h"
#include "planet/Weather.h"
#include <cstdio>
#include <cstdlib>
using namespace genesis; using world::Vortex; using planet::WeatherRules;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::fprintf(stderr,"%s: %g\n",what,value); std::exit(1); } }
int main() {
    // The hurricane: calm in the middle, the shape of Holland outside, against the clock on a northern map.
    const double eye=22000; check(world::vortex::hurricane(0,0,eye,true).speed()<1,"calm");
    for (double r:{27500.,60000.,100000.,200000.,400000.}) { const double a=world::vortex::hurricane(r,0,eye,true).speed(), b=WeatherRules::gale(r,eye); check(a/b>.78 && a/b<1.27,"shape of a hurricane",a/b); }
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
    std::puts("vortex: tornado and hurricane go by PHYSIS");
}
