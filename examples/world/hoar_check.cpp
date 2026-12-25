// The halls under the icefall of Iven: the way goes free of the walls from the mouth to the last hall and back, no hand gets through a wall or into the lake.
#include "Hoar.h"
#include <cstdio>
using namespace genesis::world::hoar; namespace planet=genesis::planet;
static int bad=0; static void hold(bool ok, const char* what) { std::printf("%s %s\n",ok ? "ok  " : "FAIL",what); bad+=!ok; }
int main() {
    Way w; double least=9, at=0; for (double s=0;s<=w.length();s+=.25) { const double r=Way::room(w.track(s)); if (r<least) least=r, at=s; }
    const Vec tight=w.track(at); std::printf("way %.0f m, nearest wall %.2f m at %.1f %.1f %.1f\n",w.length(),least,tight.x,tight.y,tight.z); hold(least>Way::kBody+.15,"the whole way is free of the walls");
    for (const Stop s:{Tunnel,Hall,Lake,Blue}) { w.set(s); hold(w.stop()==s,"a stop is where it is called"); }
    Field f; const auto air=[&](float x, float y, float z) { return f.hoar({x,y,z}); };
    hold(f.bed(6,121)<-4 && air(6,-2,121)>0,"the lake is deep in the middle"); hold(air(-5,28,113)>0 && f.well({-5.5f,30,112})>0,"the well goes up through the ice"); hold(air(60,30,120)<-5,"solid ice between the halls and above");
    const auto t=w.axes(); hold(std::fabs(dot(t.right,planet::cross(t.up,t.back))-1)<1e-6 && t.up.y>0,"the camera stands upright, right-handed");
    w.enter(); w.to(Blue); double steep=0, pitch=0; int n=0; for (;w.going() && n<20000;++n) { pitch=w.pitch(); w.step(1/30.); steep=std::max(steep,std::fabs(w.pitch()-pitch)*30); if (Way::room(w.eye())<Way::kBody*.8) { std::printf("at %.1f %.1f %.1f\n",w.eye().x,w.eye().y,w.eye().z); hold(false,"free on the way"); break; } }
    std::printf("to the last hall in %.0f s\n",n/30.); hold(!w.going() && n<60*90,"it comes to the last hall by itself in under a minute and a half");
    w.to(Away); for (n=0;!w.out() && n<20000;++n) w.step(1/30.); hold(w.out(),"and out again");
    double worst=9; w.enter(); w.set(Lake); for (int i=0;i<4000;++i) { if (i%200==0) { w.look(((i*7919)%1000)-500,((i*104729)%600)-300); w.stroke(1,((i/200)%3)-1,((i/400)%3)-1,i%400<200); } w.step(1/30.); worst=std::min(worst,Way::room(w.eye())); }
    std::printf("by hand nearest %.2f m\n",worst); hold(worst>.2,"no hand gets through a wall or into the water"); std::printf(bad ? "FAILED\n" : "PASSED\n"); return bad!=0;
}
