// Films of water round the eye (examples/planet/Wetness.h): they dry by the clock, and are worked out anew after a leap of the time, the place, or a hand on the sun.
#include "../examples/planet/Wetness.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::planet;
namespace {
void check(bool good, const char* what, double seen) { if (good) return; std::printf("FAIL %s: %g\n",what,seen); std::exit(1); }
Wetness::Air air(double hour) {      // a clear summer day, dew by night
    Wetness::Air a; const double up=std::cos((hour-12)*kPi/12)*.8; a.airC=14+6*std::cos((hour-15)*kPi/12); a.dewC=9.5; a.windMps=1.5; a.sunWm2=Wetness::light(1,101325,0,up); a.groundC=16; return a;
}
}
int main() {
    Wetness w; const Vec here{0,1,0}; double jd=2461000; const auto go=[&](double hour, double hours) { const auto now=air(hour); return w.step(1,here,6.4e6,{jd,hour,1,90},hours*3600,now,[hour](double ago) { return air(hour-ago); }); };
    go(5.5,0); check(w.leaf()>.8,"dew at dawn, worked out from the night before",w.leaf()); check(w.stone()<.05,"a stone stays dry",w.stone());
    // The clock runs: ten minutes a step.
    double hour=5.5; bool told=false; for (int i=0;i<30;++i) { jd+=1/144.; hour+=1/6.; told|=go(hour,0); } check(told,"it says that it has dried",0); check(w.leaf()<.02,"dry before noon",w.leaf());
    // A hand moves the sun back to the dawn; the date stays.
    go(5,0); check(w.leaf()>.8,"the sun put back to dawn",w.leaf()); go(13,0); check(w.leaf()<.02,"and to noon",w.leaf());
    // Little by little, as a slider does.
    for (double h=13;h<29;h+=.2) go(h>=24 ? h-24 : h,0); check(w.leaf()>.7,"by a slider to the next dawn",w.leaf());
    // Rain wets all, and it takes its time.
    { Wetness r; auto a=air(12); r.step(1,here,6.4e6,{jd,12,1,90},0,a,[](double) { return air(12); }); check(r.leaf()<.02,"dry at noon",r.leaf()); a.rainMmh=4; a.sunWm2=60; for (int i=0;i<60;++i) r.step(1,here,6.4e6,{jd+i/86400.*5,12+i*5/3600.,1,90},5,a,[](double) { return air(12); }); check(r.leaf()>.9 && r.stone()>.9 && r.roof()>.9,"five minutes of rain",r.leaf()); check(r.apart()>2,"large drops",r.apart()); }
    std::puts("films come and go by the clock");
}
