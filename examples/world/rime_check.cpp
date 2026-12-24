// Checks of the way through the place on Mann: the camera goes to every stop and back without touching a wall, and a hand cannot push it into one.
#include "Rime.h"
#include <cstdio>
#include <random>
using namespace genesis::world::rime;
static int bad=0;
static void fail(const char* what, double a=0, double b=0) { if (++bad<20) std::printf("%s %.4g %.4g\n",what,a,b); }
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high)) fail(what,is,low); }
int main() {
    Way w; w.enter(); double near=1e9; Vec at{}; for (double s=0;s<w.length();s+=2) { const Vec p=w.track(s); const double d=Way::room(p); if (d<near) { near=d; at=p; } }
    std::printf("way %.0f m, nearest wall %.2f at %.0f %.0f %.0f\n",w.length(),near,at.x,at.y,at.z); within("wall beside the way",near,2,1e3);
    const auto trip=[&](Stop s, double most) {
        w.to(s); double t=0, close=1e9, turn=0; auto head=w.axes(); for (;w.going() && !w.out() && t<200;t+=1/60.) { w.step(1/60.); close=std::min(close,Way::room(w.eye())); const auto a=w.axes(); turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a; }
        std::printf("stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,.5,most); within("wall",close,1,1e3); within("turn a frame",turn,0,.03); if (s!=Away && w.going()) fail("not there");
    };
    trip(Glacier,40); trip(Cloud,40); trip(Pit,50); trip(Hollow,60); trip(Brine,60); trip(Deep,60); trip(Pit,90); trip(Brine,70); trip(Deep,60); trip(Away,170); if (!w.out()) fail("not out");
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (const Stop s:{Glacier,Cloud,Pit,Hollow,Brine,Deep}) {
        w.enter(); w.set(s); within("at the stop",Way::room(w.eye()),2,1e3); std::printf("stop %d at %.0f %.0f %.0f heading %.2f %.2f\n",int(s),w.eye().x,w.eye().y,w.eye().z,w.heading(),w.pitch());
        for (int k=0;k<40;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=Way::room(w.eye()); if (d<.1) fail("in the wall",d,int(s)); } }
    }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
